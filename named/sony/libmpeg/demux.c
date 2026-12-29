/* MPEG-2 program stream (PSS) ring-buffer demultiplexer. File name is ours. */
#include "libmpeg.h"

/* Shared PSS demultiplexing loop over an initialized bitstream reader (guess). */
static __inline__ int _demuxPss(sceMpeg *mp, MpegSysBit *sbp, MpegPack *pack, int size)
{
    sceMpegCbData cbData;
    MpegSys *sys = mp->sys;
    MpegStream *streams = sys->streams;
    sceMpegCallback defaultCb = NULL;
    void *defaultArg = NULL;
    int proceed = 0;
    int ret = 1;
    int i;

    for (i = 0; defaultCb == NULL && i < sys->nstreams; i++) {
        if (streams[i].id == PSS_DEFAULT_STREAM_ID) {
            defaultArg = streams[i].arg;
            defaultCb = streams[i].func;
        }
    }

    for (;;) {
        if (_sysbitNext(sbp, 32) == PSS_PACK_CODE) {
            _pack_header(sbp, pack);
        }
        while (_sysbitNext(sbp, 24) == PSS_START_PREFIX
               && _sysbitNext(sbp, 32) != PSS_PACK_CODE
               && _sysbitNext(sbp, 32) != PSS_END_CODE
               && sbp->bits < size * 8
               && ret) {
            _PES_packet(sys, sbp, &pack->pes);
            if (sbp->bits <= size * 8) {
                for (i = 0; i < sys->nstreams; i++) {
                    if (streams[i].id == (pack->pes.id & streams[i].mask)) {
                        cbData.str.type = sceMpegCbStr;
                        cbData.str.header = _sysbitPtr(sbp, pack->pes.headerOff);
                        cbData.str.data = _sysbitPtr(sbp, pack->pes.dataOff);
                        cbData.str.len = pack->pes.len;
                        cbData.str.pts = pack->pes.pts;
                        cbData.str.dts = pack->pes.dts;
                        ret = streams[i].func(mp, &cbData, streams[i].arg);
                        break;
                    }
                }
                if (i == sys->nstreams && defaultCb != NULL) {
                    cbData.str.type = sceMpegCbStr;
                    cbData.str.header = _sysbitPtr(sbp, pack->pes.headerOff);
                    cbData.str.data = _sysbitPtr(sbp, pack->pes.dataOff);
                    cbData.str.len = pack->pes.len;
                    cbData.str.pts = pack->pes.pts;
                    cbData.str.dts = pack->pes.dts;
                    ret = defaultCb(mp, &cbData, defaultArg);
                }
                if (ret) {
                    proceed = sbp->bits >> 3;
                }
            }
        }
        if (sbp->bits > size * 8 || _sysbitNext(sbp, 32) != PSS_PACK_CODE) {
            break;
        }
    }

    return proceed;
}

/* Demultiplexes PSS packs/PES packets from a ring buffer and dispatches stream callbacks; returns bytes consumed. */
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *pss, int size, u_char *base, int bsize)
{
    MpegSysBit sb;
    MpegPack pack;

    _sysbitInit(&sb, pss, base, bsize);
    return _demuxPss(mp, &sb, &pack, size);
}
