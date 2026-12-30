/*
 * eeloadfile.c (original name from .mdebug)
 * PlayStation 2 libkernl SIF IOP module load-from-buffer and stop RPC wrappers.
 */

#include "loadfile.h"

static _sceLoadFileData _senddata DMA_ALIGN;
static sceSifClientData cd DMA_ALIGN;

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
