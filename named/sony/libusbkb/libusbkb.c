/* USB keyboard SIF RPC client (libusbkb). File name is ours. */
#include "libusbkb.h"

UsbKbState USBKB DMA_ALIGN;
sceSifClientData cdUsbKeybd;
u_char SDATA[16] DMA_ALIGN;
u_char RDATA[USBKB_RSIZE_INFO] DMA_ALIGN;

/* Binds to the IOP USB keyboard RPC server, allocates per-keyboard state, and registers the VBlank handler. */
int sceUsbKbInit(int *max_connect)
{
    USBKBINFO_t info;
    struct SemaParam sema;
    int result;
    u_int i;

    sceSifInitRpc(0);
    while (1) {
        if (sceSifBindRpc(&cdUsbKeybd, USBKB_SERVER, 0) < 0) {
            /* String literal at 0x26e178 is a guess (24-byte aligned slot before CreateSema Error). */
            printf("libusbkb : bind error\n");
            return USBKB_E_INIT;
        }
        if (cdUsbKeybd.serve != NULL) {
            break;
        }
        i = USBKB_BIND_DELAY;
        while (i--) {
        }
    }

    sema.initCount = 1;
    sema.maxCount = 1;
    USBKB.sid = CreateSema(&sema);
    if (USBKB.sid == -1) {
        printf("libusbkb : CreateSema Error\n");
        return USBKB_E_INIT;
    }
    if (sceUsbKbGetInfo(&info) != 0) {
        return USBKB_E_INIT;
    }
    sceUsbKbSync(0, &result);
    if (result != 0) {
        return USBKB_E_INIT;
    }
    if (info.max_connect <= 0) {
        return USBKB_E_INIT;
    }

    USBKB.max_connect = info.max_connect;
    *max_connect = info.max_connect;
    USBKB.dev = malloc(sizeof(UsbKbDev) * (*max_connect));
    if (USBKB.dev == NULL) {
        return USBKB_E_INIT;
    }

    for (i = 0; i < info.max_connect; i++) {
        USBKB.dev[i].rbuf_count = 0;
        USBKB.dev[i].led_mode = 1;
        USBKB.dev[i].code_type = 1;
        USBKB.dev[i].arrange = 1;
        USBKB.dev[i].read_mode = 0;
        USBKB.dev[i].repeat_state = 0;
        USBKB.dev[i].repeat_count = 0;
        USBKB.dev[i].repeat_start = 0;
        USBKB.dev[i].repeat_interval = 0;
        USBKB.dev[i].rbuf_head = 0;
        USBKB.dev[i].rbuf_tail = 0;
        USBKB.dev[i].repeat_key[0] = 0;
    }

    USBKB.vblank_cnt = 0;
    DisableIntc(INTC_VBLANK_E);
    USBKB.hid = AddIntcHandler(INTC_VBLANK_E, vblank_e_handler, -1);
    if (USBKB.hid < 0) {
        return USBKB_E_INIT;
    }
    EnableIntc(INTC_VBLANK_E);
    return USBKB_OK;
}

/* Removes the VBlank handler, frees per-keyboard state, and deletes the USB keyboard semaphore. */
int sceUsbKbEnd(void)
{
    int ret;
    int err = 0;

    DisableIntc(INTC_VBLANK_E);
    ret = RemoveIntcHandler(INTC_VBLANK_E, USBKB.hid);
    if (ret < 0) {
        err++;
        printf("libusbkb.a : RemoveIntcHandler() --> error\n");
    }
    if (ret > 0) {
        EnableIntc(INTC_VBLANK_E);
    }
    free(USBKB.dev);
    if (DeleteSema(USBKB.sid) < 0) {
        err++;
        printf("libusbkb.a : DeleteSema() --> error\n");
    }
    if (err != 0) {
        return USBKB_E_INIT;
    }
    return USBKB_OK;
}

/* Queries connected USB keyboard counts and slot statuses asynchronously. */
int sceUsbKbGetInfo(USBKBINFO_t *info)
{
    int ret;

    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_GET_INFO, SIF_RPC_NOWAIT,
                        SDATA, sizeof(SDATA), RDATA, USBKB_RSIZE_INFO,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbGetInfo: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    USBKB.cmd = USBKB_CMD_GET_INFO;
    USBKB.dst = info;
    return USBKB_OK;
}

/* Reads key state data from USB keyboard slot no asynchronously. */
int sceUsbKbRead(u_int no, USBKBDATA_t *data)
{
    int ret;

    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    SDATA[0] = no;
    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_READ, SIF_RPC_NOWAIT,
                        SDATA, sizeof(SDATA), RDATA, USBKB_RSIZE_READ,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbRead: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    USBKB.cmd = USBKB_CMD_READ;
    USBKB.no = no;
    USBKB.dst = data;
    return USBKB_OK;
}

/* Queries the USB topology location of keyboard slot no asynchronously. */
int sceUsbKbGetLocation(int no, u_char *location)
{
    int ret;

    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    SDATA[0] = no;
    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_GET_LOCATION, SIF_RPC_NOWAIT,
                        SDATA, sizeof(SDATA), RDATA, USBKB_RSIZE_SHORT,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbGetLocation: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    USBKB.cmd = USBKB_CMD_GET_LOCATION;
    USBKB.no = no;
    USBKB.dst = location;
    return USBKB_OK;
}

/* Sets the LED bitmask on USB keyboard slot no asynchronously. */
int sceUsbKbSetLEDStatus(int no, u_char led)
{
    int ret;

    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    SDATA[0] = no;
    SDATA[1] = led;
    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_SET_LED_STATUS, SIF_RPC_NOWAIT,
                        SDATA, sizeof(SDATA), RDATA, USBKB_RSIZE_SHORT,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbSetLEDStatus: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    USBKB.cmd = USBKB_CMD_SET_LED_STATUS;
    USBKB.no = no;
    USBKB.dst = NULL;
    return USBKB_OK;
}

/* Sets the LED control mode (manual/auto1/auto2) on USB keyboard slot no asynchronously. */
int sceUsbKbSetLEDMode(int no, int mode)
{
    int ret;

    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    if (mode < USBKB_LEDMODE_MANUAL || mode > USBKB_LEDMODE_AUTO2) {
        return USBKB_E_MODE;
    }
    USBKB.dev[no].led_mode = mode;
    SDATA[0] = no;
    SDATA[1] = mode;
    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_SET_LED_MODE, SIF_RPC_NOWAIT,
                        SDATA, sizeof(SDATA), RDATA, USBKB_RSIZE_SHORT,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbSetLEDMode: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    USBKB.cmd = USBKB_CMD_SET_LED_MODE;
    USBKB.no = no;
    USBKB.dst = NULL;
    return USBKB_OK;
}

/* Sets the key repeat start delay and interval for USB keyboard slot no. */
int sceUsbKbSetRepeat(int no, int sta_time, int interval)
{
    if (sta_time < 0) {
        return USBKB_E_STA_TIME;
    }
    if (interval < 0) {
        return USBKB_E_INTERVAL;
    }
    USBKB.dev[no].repeat_interval = interval;
    USBKB.dev[no].repeat_start = sta_time;
    USBKB.dev[no].repeat_count = 0;
    return USBKB_OK;
}

/* Sets the keycode output type (0 or 1) for USB keyboard slot no. */
int sceUsbKbSetCodeType(int no, int type)
{
    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    if (type < 0 || type > 1) {
        return USBKB_E_MODE;
    }
    USBKB.dev[no].code_type = type;
    return USBKB_OK;
}

/* Sets the key arrangement layout (0..2) for USB keyboard slot no. */
int sceUsbKbSetArrangement(int no, int arrange)
{
    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    if (arrange < 0 || arrange > 2) {
        return USBKB_E_MODE;
    }
    USBKB.dev[no].arrange = arrange;
    return USBKB_OK;
}
