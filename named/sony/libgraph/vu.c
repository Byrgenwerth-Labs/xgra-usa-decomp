/* Graphics Synthesizer path control routines. */
#include "libgraph.h"

/* Send a complete VIF1 FIFO packet with one quadword store. Helper name is ours. */
static void sendVifPacket(const GsVifPacket *packet)
{
    VIF1_FIFO = packet->quad;
}

/* Reset VIF1, VU1 and GIF. The original uses COP2 assembly for VU1 control. */
void sceGsResetPath(void)
{
    static GsVifPacket q1 = {{ VIF_STCYCL(4, 4), VIF_STMASK, 0, VIF_STMOD }};
    static GsVifPacket q2 = {{ VIF_MSKPATH3, VIF_BASE, VIF_OFFSET, VIF_ITOP }};

    eeWrite32(&VIF1_FBRST, VIF_RESET);
    VIF1_ERR = VIF_MASK_DE;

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

    sendVifPacket(&q1);
    sendVifPacket(&q2);
    GIF_CTRL = GIF_RESET;
}

/* Read COP2 VPU-STAT with its pipeline delay. This assembly helper's name
 * is ours. Keeping the read separate makes the compiler resample it. */
static u_int readVpuStat(void)
{
    u_int status;

    __asm__("cfc2 %0, $29\n\tnop" : "=r"(status) : : "memory");
    return status;
}

/* Busy-waits until VIF1/GIF DMA channels, VIF1, VU1, and GIF paths are all idle. */
int sceGsSyncPath(int mode, unsigned short timeout)
{
    int busy;
    u_int vpu_stat;

    do {
        busy = (D_CHCR(DMAC_VIF1) & DMA_START) ? PATH_VIF1_DMA : 0;
        if (D_CHCR(DMAC_GIF) & DMA_START) {
            busy |= PATH_GIF_DMA;
        }
        if (VIF1_STAT & VIF_VPS) {
            busy |= PATH_VIF1;
        }
        vpu_stat = readVpuStat();
        if (vpu_stat & VU1_BUSY) {
            busy |= PATH_VU1;
        }
        if (GIF_STAT & GIF_APATH) {
            busy |= PATH_GIF;
        }
    } while (busy);
    return 0;
}
