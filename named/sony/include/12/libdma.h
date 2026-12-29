#ifndef LIBDMA_H
#define LIBDMA_H

#include "ee.h"

/* Public libdma . */
typedef struct {
    unsigned int DIR : 1;
    unsigned int p0 : 1;
    unsigned int MOD : 2;
    unsigned int ASP : 2;
    unsigned int TTE : 1;
    unsigned int TIE : 1;
    unsigned int STR : 1;
    unsigned int p1 : 7;
    unsigned int TAG : 16;
} tD_CHCR;

struct _sceDmaTag {
    u_short qwc;
    u_char mark;
    u_char id;
    struct _sceDmaTag *next;
    u_int p[2];
};
typedef struct _sceDmaTag sceDmaTag;

typedef struct {
    u_char sts;
    u_char std;
    u_char mfd;
    u_char rcycle;
    u_short express;
    u_short notify;
    u_short sqwc;
    u_short tqwc;
    void *rbadr;
    u_int rbmsk;
} sceDmaEnv;

typedef struct {
    tD_CHCR chcr;
    u_int p0[3];
    void *madr;
    u_int p1[3];
    u_int qwc;
    u_int p2[3];
    sceDmaTag *tadr;
    u_int p3[3];
    void *as0;
    u_int p4[3];
    void *as1;
    u_int p5[3];
    u_int p6[4];
    u_int p7[4];
    void *sadr;
    u_int p8[3];
} sceDmaChan;

/* Type name is ours: EE DMAC enable/hold registers (D_ENABLER at 0x1000f520, D_ENABLEW at 0x1000f590). */
typedef struct {
    u_int enabler;
    u_int pad0[27];
    u_int enablew;
} EeDmacEnable;

#define DMAC_ENABLE ((EeDmacEnable *)0x1000f520)
#define DMAC_VIF1   ((sceDmaChan *)0x10009000)
#define DMAC_GIF    ((sceDmaChan *)0x1000a000)
#define DMA_START   0x100
#define DMA_HOLD    0x1000 /* guess: suspend bit written to D_ENABLEW */
#define D_CHCR(chan) (*(u_int *)&(chan)->chcr)

int sceDmaPause(sceDmaChan *chan);

#endif
