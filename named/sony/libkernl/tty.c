/*
 * File name is ours: src/libkernl/tty.c
 * PlayStation 2 libkernl DECI2 TTY output routine.
 */

#include "ee.h"

#define TTY_WBUF_DATA_SIZE 0x100

/* DECI2 TTY write packet layout; type and field names are ours (guess). */
typedef struct {
    sceDeci2Hdr hdr;
    u_int req;
    char data[TTY_WBUF_DATA_SIZE];
} TtyPacket;

/* DECI2 TTY driver state; type and field names are ours (guess). */
typedef struct {
    int s;
    int wsize;
    int rsize;
    int writing;
    TtyPacket *wbuf;
} TtyInfo;

extern TtyInfo tinfo;
extern TtyPacket wbuf;

/* Write up to len bytes to the DECI2 TTY channel, expanding LF to CRLF and polling until sent. */
int sceTtyWrite(const char *buf, int len)
{
    TtyPacket *pkt;
    char *p;
    int wlen = 0;
    int n = 0;

    if (tinfo.writing != 0) {
        return -1;
    }

    DIntr();
    pkt = (TtyPacket *)UNCACHED(&wbuf);
    tinfo.writing = 1;
    tinfo.wbuf = pkt;
    p = pkt->data;

    while (len--) {
        if (*buf == '\n') {
            *p++ = '\r';
            if (++wlen >= TTY_WBUF_DATA_SIZE) {
                break;
            }
        }
        *p++ = *buf++;
        n++;
        if (++wlen >= TTY_WBUF_DATA_SIZE) {
            break;
        }
    }

    tinfo.wsize = wlen + sizeof(sceDeci2Hdr) + sizeof(u_int);
    pkt->hdr.length = tinfo.wsize;
    if (sceDeci2ReqSend(tinfo.s, pkt->hdr.destination) < 0) {
        tinfo.writing = 0;
        EIntr();
        return -1;
    }

    while (tinfo.writing) {
        sceDeci2Poll(tinfo.s);
    }

    EIntr();
    return n;
}
