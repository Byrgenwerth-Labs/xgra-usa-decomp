/*
 * File name is ours: src/libkernl/loadfile.c
 * PlayStation 2 libkernl SIF IOP module load-from-buffer and stop RPC wrappers.
 */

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

/* SIF loadfile RPC request/reply packet; type and field names are ours (guess). */
typedef struct {
    u_int code0;
    int code1;
    char data0[LF_LIMIT];
    char data1[LF_LIMIT];
} LfSendData;

extern LfSendData _senddata;
extern sceSifClientData cd;

/* Without a name in this program (gcc2_compiled. at 0x22e458); this one isn't the program's. */
extern int _lf_bind(void);
extern int _lf_version(void);

/* Load and start an IOP module from an IOP memory buffer via the LOADFILE RPC service. */
int _sceSifLoadModuleBuffer(void *ptr, int args, const char *argp, int *result)
{
    int ret;

    if (_lf_bind() < 0) {
        return LF_BIND_ERROR;
    }
    if (_lf_version()) {
        return LF_BAD_VERSION;
    }

    _senddata.code0 = (u_int)ptr;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code1 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code1 = args;
        }
    } else {
        _senddata.code1 = 0;
    }

    if (sceSifCallRpc(&cd, LF_BUFFER, 0, &_senddata, sizeof(_senddata),
                      &_senddata, LF_MODULE_REPLY, NULL, NULL) < 0) {
        return LF_RPC_ERROR;
    }

    ret = _senddata.code0;
    *result = _senddata.code1;
    return ret;
}

/* Stop a running IOP module by module ID via the LOADFILE RPC service. */
int sceSifStopModule(int id, int args, const char *argp, int *result)
{
    int ret;

    if (_lf_bind() < 0) {
        return LF_BIND_ERROR;
    }
    if (_lf_version()) {
        return LF_BAD_VERSION;
    }

    _senddata.code0 = id;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code1 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code1 = args;
        }
    } else {
        _senddata.code1 = 0;
    }

    if (sceSifCallRpc(&cd, LF_STOP, 0, &_senddata, sizeof(_senddata),
                      &_senddata, LF_MODULE_REPLY, NULL, NULL) < 0) {
        return LF_RPC_ERROR;
    }

    ret = _senddata.code0;
    *result = _senddata.code1;
    return ret;
}
