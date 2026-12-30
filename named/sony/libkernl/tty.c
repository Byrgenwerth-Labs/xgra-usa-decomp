/*
 * tty.c (original name from .mdebug)
 * PlayStation 2 libkernl DECI2 TTY output routine.
 */

#include "tty.h"

/* Write up to len bytes to the DECI2 TTY channel, expanding LF to CRLF and polling until sent. */
int sceTtyWrite(char *buf, int len)
{
    TtyPacket *pkt;
    char *dst;
    int written = 0;
    int wlen = 0;
    int result = -1;

    if (!tinfo.isSending) {
        DIntr();
        pkt = UNCACHED(&wbuf);
        tinfo.isSending = 1;
        tinfo.wptr = (char *)pkt;
        dst = pkt->data;

        while (len--) {
            if (*buf == '\n') {
                *dst++ = '\r';
                if (++wlen >= TTY_CAPACITY) {
                    break;
                }
            }
            *dst++ = *buf++;
            written++;
            if (++wlen >= TTY_CAPACITY) {
                break;
            }
        }

        tinfo.wlen = wlen + sizeof(pkt->hdr);
        pkt->hdr.deci.len = tinfo.wlen;
        if (sceDeci2ReqSend(tinfo.s, pkt->hdr.deci.dest) < 0) {
            tinfo.isSending = 0;
            EIntr();
            return -1;
        }

        /* The DECI2 completion callback clears isSending. */
        while (tinfo.isSending) {
            sceDeci2Poll(tinfo.s);
        }

        EIntr();
        result = written;
    }
    return result;
}
