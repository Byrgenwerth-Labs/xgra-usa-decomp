#ifndef LIBGRAPH_H
#define LIBGRAPH_H

#include "libdma.h"

/* Type names are ours: EE GIF and VIF1 hardware register layouts. */
typedef struct {
    u_int ctrl;
    u_int pad0[3];
    u_int mode;
    u_int pad1[3];
    u_int stat;
} EeGifRegs;

typedef struct {
    u_int stat;
    u_int pad0[3];
    u_int fbrst;
    u_int pad1[3];
    u_int err;
} EeVif1Regs;

typedef struct {
    u_long128 data;
} EeVif1Fifo;

#define GIF_REGS  ((EeGifRegs *)0x10003000)
#define VIF1_REGS ((EeVif1Regs *)0x10003c00)
#define VIF1_FIFO ((EeVif1Fifo *)0x10005000)

/* Type name is ours: 128-bit VIF1 FIFO packet quadword. */
typedef union {
    u_int word[4];
    u_long128 quad;
} GsVifPacket;

/* Reading EE COP2 VPU-STAT ($29) special register requires assembly. */
#define READ_VPU_STAT(stat) __asm__("cfc2 %0, $29" : "=r"(stat) : : "memory")

/* Public libgraph prototypes from the game's library.h. */
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);

#endif
