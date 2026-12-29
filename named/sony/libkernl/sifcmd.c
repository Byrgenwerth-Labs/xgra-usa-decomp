/*
 * File name is ours: src/libkernl/sifcmd.c
 * PlayStation 2 libkernl SIF command initialization and DMAC SIF0 interrupt handler.
 */

#include "ee.h"

enum {
    SIF_SYS_CMD_MAX = 32,
    SIF_SREG_MAX = 32,
    SIF_CMD_PKT_QWORDS = 7,
    SIF_REG_SUBADDR = 2,
    SIF_REG_SMFLAG = 4,
    SIF_STAT_CMDINIT = 0x20000,
    D_STAT_CIS5 = 0x20,
    D_CHCR_STR = 0x100
};

#define SIF_REG_CMD_IOPBUF 0x80000000U
#define SIF_REG_CMD_ENV 0x80000001U
#define SIF_CMD_CHANGE_SADDR 0x80000000U
#define SIF_CMD_INIT 0x80000002U

/* Internal SIF command environment table; type and field names are ours (guess). */
typedef struct {
    void *pktbuf;
    void *cmdbuf;
    void *iopbuf;
    sceSifCmdData *sys_cmd;
    int sys_len;
    sceSifCmdData *usr_cmd;
    int usr_len;
    u_int *sreg;
} SifCmdEnv;

extern int _cmd_init_check;
/* Symbol name _recv_buffer is ours (unnamed buffer at -0x5d80 before _send_buffer). */
extern u_long128 _recv_buffer[8];
extern u_long128 _send_buffer[4];
extern sceSifCmdCSData _csdata;
extern int sif0_handleid;
extern SifCmdEnv _data_table;
extern sceSifCmdData _sys_buffer[SIF_SYS_CMD_MAX];
extern u_int soft_reg[SIF_SREG_MAX];

extern void _change_addr(void *pkt, void *data);
/* Function name _set_sreg is ours (guess): system command 1 handler at 0x229418. */
extern void _set_sreg(void *pkt, void *data);

int _sceSifCmdIntrHdlr(int channel);

/* Initialize the EE SIF command subsystem, register the SIF0 DMAC handler, and sync with IOP. */
void sceSifInitCmd(void)
{
    int i;

    DIntr();
    if (_cmd_init_check) {
        EIntr();
        return;
    }

    _cmd_init_check = 1;
    _data_table.pktbuf = UNCACHED(_recv_buffer);
    _data_table.cmdbuf = UNCACHED(_send_buffer);
    _data_table.iopbuf = NULL;
    _data_table.sys_cmd = _sys_buffer;
    _data_table.sys_len = SIF_SYS_CMD_MAX;
    _data_table.usr_cmd = NULL;
    _data_table.usr_len = 0;
    _data_table.sreg = soft_reg;

    for (i = 0; i < SIF_SYS_CMD_MAX; i++) {
        _sys_buffer[i].func = NULL;
        _sys_buffer[i].data = NULL;
    }
    for (i = SIF_SREG_MAX - 1; i >= 0; i--) {
        soft_reg[i] = 0;
    }

    _sys_buffer[0].func = _change_addr;
    _sys_buffer[0].data = &_data_table;
    _sys_buffer[1].func = _set_sreg;
    _sys_buffer[1].data = &_data_table;

    EIntr();
    FlushCache(WRITEBACK_DCACHE);

    if (D_STAT & D_STAT_CIS5) {
        D_STAT = D_STAT_CIS5;
    }
    if (!(D5_CHCR & D_CHCR_STR)) {
        sceSifSetDChain();
    }

    sif0_handleid = AddDmacHandler(DMAC_SIF0, _sceSifCmdIntrHdlr, 0);
    EnableDmac(DMAC_SIF0);

    _data_table.iopbuf = (void *)sceSifGetReg(SIF_REG_CMD_IOPBUF);
    if (_data_table.iopbuf != NULL) {
        _csdata.newaddr = _recv_buffer;
        sceSifSendCmd(SIF_CMD_CHANGE_SADDR, &_csdata, sizeof(_csdata),
                      NULL, NULL, 0);
        return;
    }

    while ((sceSifGetReg(SIF_REG_SMFLAG) & SIF_STAT_CMDINIT) == 0) {
    }
    _data_table.iopbuf = (void *)sceSifGetReg(SIF_REG_SUBADDR);
    sceSifSetReg(SIF_REG_CMD_IOPBUF, (u_int)_data_table.iopbuf);
    sceSifSetReg(SIF_REG_CMD_ENV, (u_int)&_data_table);
    _csdata.newaddr = _recv_buffer;
    _csdata.chdr.opt = 0;
    sceSifSendCmd(SIF_CMD_INIT, &_csdata, sizeof(_csdata),
                  NULL, NULL, 0);
}

/* DMAC SIF0 interrupt handler: copy an incoming SIF command packet and dispatch its handler. */
int _sceSifCmdIntrHdlr(int channel)
{
    u_long128 buf[SIF_CMD_PKT_QWORDS];
    SifCmdEnv *env = &_data_table;
    sceSifCmdHdr *pkt;
    sceSifCmdHdr *hdr;
    u_long128 *src;
    int size;
    int qcnt;
    int cid;
    int i;

    EIntr();
    pkt = (sceSifCmdHdr *)env->pktbuf;
    size = pkt->psize;
    if (size == 0) {
        return 0;
    }

    qcnt = (size + 15) / 16;
    src = (u_long128 *)pkt;
    pkt->psize = 0;
    for (i = 0; i < qcnt; i++) {
        buf[i] = src[i];
    }
    isceSifSetDChain();

    hdr = (sceSifCmdHdr *)buf;
    if (hdr->fcode & 0x80000000) {
        cid = hdr->fcode & 0x7fffffff;
        if (cid < env->sys_len) {
            if (env->sys_cmd[cid].func != NULL) {
                env->sys_cmd[cid].func(buf, env->sys_cmd[cid].data);
            }
        }
    } else {
        cid = hdr->fcode;
        if (cid < env->usr_len) {
            if (env->usr_cmd[cid].func != NULL) {
                env->usr_cmd[cid].func(buf, env->usr_cmd[cid].data);
            }
        }
    }

    ExitHandler();
    return 0;
}
