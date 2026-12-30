/* DECI2 TTY interface. Header name is ours. */
#ifndef TTY_H
#define TTY_H
#include "ee.h"

/* DECI2 header fields . */
typedef struct {
    u_short len;
    u_short rsvd;
    u_short proto;
    char src;
    char dest;
} sceDeci2Hdr;

#define TTY_CAPACITY 256

/* Queue and channel state from the tty.c types in tty.h. */
typedef struct {
    int num, count;
    void *rp, *wp;
    char buf[TTY_CAPACITY];
} CHQUEUE;

typedef struct {
    int s;
    u_int wlen, rlen, isSending;
    char *wptr, *rptr;
    CHQUEUE *rq;
} TTYINFO;

/* TtyHeader and TtyPacket are our names. The channel field is a guess. */
typedef struct {
    sceDeci2Hdr deci;
    u_int channel;
} TtyHeader;

typedef struct {
    TtyHeader hdr;
    char data[TTY_CAPACITY];
} TtyPacket;

/* Shared with the tty.c initialization and callback code outside this slice. */
extern TTYINFO tinfo;
extern TtyPacket wbuf DMA_ALIGN;

int sceDeci2ReqSend(int s, char dest);
int sceDeci2Poll(int s);

int sceTtyWrite(char *buf, int len);

#endif
