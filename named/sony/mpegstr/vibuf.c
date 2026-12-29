/* MPEG stream video input buffer DMA channel helpers (vibuf.c; library directory name is ours). */
#include "libmpeg.h"

/* Writes DMAC channel 3 (fromIPU) CHCR while interrupts are disabled and DMA is suspended. */
void setD3_CHCR(u_int val)
{
    DIntr();
    D_ENABLEW = D_ENABLER | DMA_SUSPEND;
    D3_CHCR = val;
    D_ENABLEW = D_ENABLER & ~DMA_SUSPEND;
    EIntr();
}

/* Writes DMAC channel 4 (toIPU) CHCR while interrupts are disabled and DMA is suspended. */
void setD4_CHCR(u_int val)
{
    DIntr();
    D_ENABLEW = D_ENABLER | DMA_SUSPEND;
    D4_CHCR = val;
    D_ENABLEW = D_ENABLER & ~DMA_SUSPEND;
    EIntr();
}
