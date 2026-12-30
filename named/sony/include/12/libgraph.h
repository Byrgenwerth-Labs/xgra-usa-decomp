#ifndef LIBGRAPH_H
#define LIBGRAPH_H

#include "libdma.h"

/* Names are ours. The control and status ports are 16 bytes apart. */
#define GIF_CTRL    EE_REG32(0x10003000)
#define GIF_STAT    EE_REG32(0x10003020)
#define VIF1_STAT   EE_REG32(0x10003c00)
#define VIF1_FBRST  EE_REG32(0x10003c10)
#define VIF1_ERR    EE_REG32(0x10003c20)
#define VIF1_FIFO   (*(u_long128 *)0x10005000)

#define VIF_RESET   1
#define VIF_MASK_DE 2
#define GIF_RESET   1
#define VIF_VPS     3
#define VU1_BUSY    0x100
#define GIF_APATH   0xc00

/* Sources contributing to the graphics path busy mask. Names are ours. */
#define PATH_VIF1_DMA  0x01
#define PATH_GIF_DMA   0x02
#define PATH_VIF1      0x04
#define PATH_VU1       0x08
#define PATH_GIF       0x10

/* VIF commands in the two initialization packets. */
#define VIF_STCYCL(wl, cl) (0x01000000 | ((wl) << 8) | (cl))
#define VIF_STMASK   0x20000000
#define VIF_STMOD    0x05000000
#define VIF_MSKPATH3 0x06000000
#define VIF_BASE     0x03000000
#define VIF_OFFSET   0x02000000
#define VIF_ITOP     0x04000000

/* Type name is ours: 128-bit VIF1 FIFO packet quadword. */
typedef union {
    u_int word[4];
    u_long128 quad;
} GsVifPacket;

/* Public libgraph prototypes from the game's library.h. */
void sceGsResetPath(void);
int sceGsSyncPath(int mode, unsigned short timeout);

#endif
