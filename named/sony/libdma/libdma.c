/* EE DMAC channel control routines. File name is ours. */
#include "libdma.h"

/* Suspends DMAC if needed, clears the channel STR bit, resumes DMAC, and returns old CHCR. */
int sceDmaPause(sceDmaChan *chan)
{
    u_int chcr;

    if (DMAC_ENABLE->enabler == 0) {
        DMAC_ENABLE->enablew = DMA_HOLD;
    }
    chcr = D_CHCR(chan);
    D_CHCR(chan) = chcr & ~DMA_START;
    DMAC_ENABLE->enablew = 0;
    return chcr;
}
