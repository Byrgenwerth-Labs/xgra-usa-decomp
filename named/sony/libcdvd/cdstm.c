/* CD/DVD streaming read client routine. File name is ours. */
#include "libcdvd.h"

extern int SCE_CD_debug;
extern int stm_status;
extern sceCdRMode dum_mode;

/* Reads sectors from the CD/DVD stream buffer in blocking (mode != 0) or non-blocking mode. */
int sceCdStRead(u_int sectors, u_int *buf, u_int mode, u_int *err)
{
    u_int total, count, status, lastError;
    int reply;

    if (SCE_CD_debug > 0) {
        scePrintf("sceCdStRead call read size= %d mode= %d\n", sectors, mode);
    }
    lastError = 0;
    if (!stm_status) {
        return 0;
    }
    total = 0;
    sceSifWriteBackDCache(buf, sectors * CD_SECTOR_SIZE);
    if (mode) {
        do {
            reply = sceCdStream(0, sectors - total,
                                (u_char *)buf + total * CD_SECTOR_SIZE,
                                CD_STREAM_READ, &dum_mode);
            count = reply & 0xffff;
            status = (u_int)reply >> 16;
            total += count;
            if (status) {
                lastError = status;
                if (SCE_CD_debug > 0) {
                    scePrintf("sceCdStRead BLK Read cur_size= %d read_size= %d req_size= %d err 0x%x\n",
                              total, count, sectors, status);
                }
            } else if (!count) {
                sceCdDelayThread(CD_ST_WAIT);
            }
        } while (total != sectors && (!status || count));
        if (SCE_CD_debug > 0) {
            scePrintf("sceCdStRead BLK Read Ended\n");
        }
        *err = lastError;
    } else {
        reply = sceCdStream(0, sectors, buf, CD_STREAM_READ, &dum_mode);
        total = reply & 0xffff;
        status = (u_int)reply >> 16;
        *err = status;
    }
    return total;
}
