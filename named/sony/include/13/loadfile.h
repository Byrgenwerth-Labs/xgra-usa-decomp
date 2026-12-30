/* LoadFile interface. Header name is ours. */
#ifndef LOADFILE_H
#define LOADFILE_H

#include "ee.h"

enum {
    LF_BUFFER = 6,
    LF_STOP = 7,
    LF_LIMIT = 252,
    LF_MODULE_REPLY = 8,
    LF_BIND_ERROR = -0x10000,
    LF_RPC_ERROR = -0x10001,
    LF_BAD_VERSION = -0x10004
};

/* LoadFile RPC layout and field . */
typedef struct {
    u_int code0;
    u_int code1;
    char data0[LF_LIMIT];
    char data1[LF_LIMIT];
} _sceLoadFileData;

#endif
