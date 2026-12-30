/* IPU DMA channel control. */
#include "libipu.h"

/* Writes DMAC channel 3 (fromIPU) CHCR while interrupts are disabled and DMA is suspended. */
static void setD3_CHCR(u_int val)
{
    DIntr();
    D_ENABLEW = D_ENABLER | DMA_SUSPEND;
    eeWrite32(&D3_CHCR, val);
    D_ENABLEW = D_ENABLER & ~DMA_SUSPEND;
    EIntr();
}

/* Writes DMAC channel 4 (toIPU) CHCR while interrupts are disabled and DMA is suspended. */
static void setD4_CHCR(u_int val)
{
    DIntr();
    D_ENABLEW = D_ENABLER | DMA_SUSPEND;
    eeWrite32(&D4_CHCR, val);
    D_ENABLEW = D_ENABLER & ~DMA_SUSPEND;
    EIntr();
}
