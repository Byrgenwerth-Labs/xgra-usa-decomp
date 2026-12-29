/* Graphics Synthesizer path control routines. File name is ours. */
#include "libgraph.h"

/* Resets VIF1, VU1, and GIF paths and sends two reset quadwords to VIF1 FIFO. */
void sceGsResetPath(void)
{
    static GsVifPacket q1 = {{ 0x06000000, 0, 0, 0 }}; /* guess: VIF1 reset packet 1 */
    static GsVifPacket q2 = {{ 0x06000000, 0, 0, 0 }}; /* guess: VIF1 reset packet 2 */

    VIF1_REGS->fbrst = 1;
    VIF1_REGS->err = 2;

    /* Assembly for COP2 special registers: reset VU1 via FBRST ($28) and wait for VPU-STAT ($29) VBS1. */
    __asm__(
        ".set push\n\t"
        ".set noreorder\n\t"
        "daddu $4, $0, $0\n\t"
        "sync\n\t"
        "cfc2 $4, $28\n\t"
        "nop\n\t"
        "ori $4, $4, 0x200\n\t"
        "ctc2 $4, $28\n\t"
        "sync.p\n"
        "1:\n\t"
        "cfc2 $4, $29\n\t"
        "nop\n\t"
        "nop\n\t"
        "nop\n\t"
        "andi $4, $4, 0x100\n\t"
        "bnez $4, 1b\n\t"
        "nop\n\t"
        "addiu $4, $0, 0x404\n\t"
        "ctc2 $4, $28\n\t"
        "nop\n\t"
        ".set pop"
        :
        :
        : "$4", "memory"
    );

    VIF1_FIFO->data = q1.quad;
    VIF1_FIFO->data = q2.quad;
    GIF_REGS->ctrl = 1;
}

/* Busy-waits until VIF1/GIF DMA channels, VIF1, VU1, and GIF paths are all idle. */
int sceGsSyncPath(int mode, unsigned short timeout)
{
    int busy;
    u_int vpu_stat;

    do {
        busy = 0;
        if (D_CHCR(DMAC_VIF1) & DMA_START) {
            busy |= 1;
        }
        if (D_CHCR(DMAC_GIF) & DMA_START) {
            busy |= 2;
        }
        if (VIF1_REGS->stat & 3) {
            busy |= 4;
        }
        READ_VPU_STAT(vpu_stat);
        if (vpu_stat & 0x100) {
            busy |= 8;
        }
        if (GIF_REGS->stat & 0xc00) {
            busy |= 0x10;
        }
    } while (busy);
    return 0;
}
