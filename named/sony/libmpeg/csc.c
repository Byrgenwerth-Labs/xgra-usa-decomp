/* IPU color space conversion and DMA interrupt handlers. */
#include "libmpeg.h"

/* Runs a single IPU color-space conversion into dst for up to 1023 macroblocks. */
static void _doCSC(MpegSys *sys, void *dst, int mbc)
{
    sceMpegCbData cb;

    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }
    DIntr();
    D3_MADR = PHYS(dst);
    D3_QWC = mbc * MB_RGB_QWC;
    eeWrite32(&D3_CHCR, DMA_START);
    EIntr();
    _sendIpuCommand(sys, IPU_CSC | mbc);
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(sys->owner, &cb);
    while (DMA_ACTIVE(eeRead32(&D3_CHCR))) {
    }
    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }
}

/* Chain CSC transfers in the channel 3 interrupt. ExitHandler emits the original sync and ei. */
static int _ch3dmaCSC(int ch, void *arg, void *addr)
{
    CscDmaState *state = arg;

    eeWrite32(&D_STAT, 1 << DMA_IPU_FROM);
    state->count++;
    if (D3_QWC || (D3_CHCR & DMA_START)) {
        state->error = 1;
        return 0;
    }
    if (state->count < state->total - 1) {
        DIntr();
        D3_MADR = state->madr;
        D3_QWC = CSC_MAX_MB * MB_RGB_QWC;
        eeWrite32(&D3_CHCR, DMA_START);
        EIntr();
        IPU_CMD = IPU_CSC | CSC_MAX_MB;
        state->madr = PHYS(state->madr + CSC_MAX_MB * sizeof(sceIpuRGB32));
    } else if (state->count == state->total - 1) {
        state->mbc -= state->count * CSC_MAX_MB;
        DIntr();
        D3_MADR = state->madr;
        D3_QWC = state->mbc * MB_RGB_QWC;
        eeWrite32(&D3_CHCR, DMA_START);
        EIntr();
        IPU_CMD = IPU_CSC | state->mbc;
    }
    ExitHandler();
    return 0;
}

/* Sample the channel 3 interrupt count on each poll. Helper name is ours. */
static int cscPending(const CscDmaState *state)
{
    return state->count < state->total;
}

/* Runs an interrupt-chained IPU color-space conversion into dst for more than 1023 macroblocks. */
static void _doCSC2(MpegSys *sys, void *dst, int mbc)
{
    sceMpegCbData cb;
    CscDmaState state;
    int handlerId;

    state.mbc = mbc;
    state.madr = PHYS((u_int)dst + CSC_MAX_MB * sizeof(sceIpuRGB32));
    state.error = 0;
    state.count = 0;
    state.total = mbc / CSC_MAX_MB + 1;

    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }
    handlerId = AddDmacHandler2(DMA_IPU_FROM, _ch3dmaCSC, 0, &state);
    eeWrite32(&D_STAT, 1 << DMA_IPU_FROM);
    EnableDmac(DMA_IPU_FROM);
    DIntr();
    D3_MADR = PHYS(dst);
    D3_QWC = CSC_MAX_MB * MB_RGB_QWC;
    eeWrite32(&D3_CHCR, DMA_START);
    EIntr();
    IPU_CMD = IPU_CSC | CSC_MAX_MB;
    cb.type = sceMpegCbBackground;
    _dispatchMpegCallback(sys->owner, &cb);
    while (cscPending(&state)) {
    }
    if (state.error) {
        _Error(sys, "CSC handler error\n");
    }
    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }
    DisableDmac(DMA_IPU_FROM);
    RemoveDmacHandler(DMA_IPU_FROM, handlerId);
}

/* DMAC channel-4 interrupt handler that feeds large buffers to the IPU in 65535-quadword chunks. */
static int _ch4dma(int ch, void *arg, void *addr)
{
    Ch4DmaState *state = arg;

    eeWrite32(&D_STAT, 1 << DMA_IPU_TO);
    if (state->qwc == 0) {
        return 1;
    }
    if (state->qwc > MAX_DMA_QWC) {
        DIntr();
        D4_MADR = state->madr;
        D4_QWC = MAX_DMA_QWC;
        eeWrite32(&D4_CHCR, DMA_START | DMA_TO_DEVICE);
        EIntr();
        state->qwc -= MAX_DMA_QWC;
        state->madr = PHYS(state->madr + MAX_DMA_QWC * 16);
    } else {
        DIntr();
        D4_MADR = state->madr;
        D4_QWC = state->qwc;
        eeWrite32(&D4_CHCR, DMA_START | DMA_TO_DEVICE);
        EIntr();
        state->qwc = 0;
    }
    return 0;
}

/* Converts a RAW8 reference image to RGB32 via IPU CSC, using channel-4 DMA chaining for large frames. */
void _csc_storeRefImage(MpegSys *sys, RefImage *image)
{
    sceMpegCbData cb;
    Ch4DmaState state;
    int mbc;

    mbc = image->widthMB * image->heightMB;
    cb.type = sceMpegCbStopDMA;
    _dispatchMpegCallback(sys->owner, &cb);
    if (IPU_CTRL & IPU_ECD) {
        IPU_CTRL = IPU_RESET;
    }
    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }
    _sendIpuCommand(sys, IPU_BCLR);
    while (eeRead32(&IPU_CTRL) & IPU_BUSY) {
    }

    state.madr = PHYS(image->data);
    state.qwc = mbc * MB_QWC;
    if (state.qwc > MAX_DMA_QWC) {
        int handlerId = AddDmacHandler2(DMA_IPU_TO, _ch4dma, 0, &state);

        eeWrite32(&D_STAT, 1 << DMA_IPU_TO);
        EnableDmac(DMA_IPU_TO);
        DIntr();
        D4_MADR = state.madr;
        D4_QWC = MAX_DMA_QWC;
        eeWrite32(&D4_CHCR, DMA_START | DMA_TO_DEVICE);
        EIntr();
        state.madr = PHYS(state.madr + MAX_DMA_QWC * 16);
        state.qwc -= MAX_DMA_QWC;
        if (mbc <= CSC_MAX_MB) {
            _doCSC(sys, sys->image, mbc);
        } else {
            _doCSC2(sys, sys->image, mbc);
        }
        DisableDmac(DMA_IPU_TO);
        RemoveDmacHandler(DMA_IPU_TO, handlerId);
    } else {
        DIntr();
        D4_MADR = PHYS(image->data);
        D4_QWC = state.qwc;
        eeWrite32(&D4_CHCR, DMA_START | DMA_TO_DEVICE);
        EIntr();
        state.qwc = 0;
        if (mbc <= CSC_MAX_MB) {
            _doCSC(sys, sys->image, mbc);
        } else {
            _doCSC2(sys, sys->image, mbc);
        }
    }
    cb.type = sceMpegCbRestartDMA;
    _dispatchMpegCallback(sys->owner, &cb);
}
