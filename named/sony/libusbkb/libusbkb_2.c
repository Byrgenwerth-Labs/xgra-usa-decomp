/*
 * libusbkb.c (original name from .mdebug)
 * PlayStation 2 libusbkb EE client library (sync, result handlers, vblank repeat
 * handler, and repeat ring buffer helpers).
 */

#include "libusbkb.h"

static UsbKbState USBKB DMA_ALIGN;
static sceSifClientData cdUsbKeybd;
static u_char SDATA[USBKB_RSIZE_SHORT] DMA_ALIGN;
static u_char RDATA[USBKB_RSIZE_INFO] DMA_ALIGN;

static int SetResult(void);
static int SetResult_GetInfo(void);
static int SetResult_Read(void);
static int SetResult_GetLocation(void);
static int SetResult_SetLEDStatus(void);
static int SetResult_SetLEDMode(void);
static int clear_repbuf(int no);
static int push_repbuf(int no, u_short key);
static int pop_repbuf(int no, u_short *key);
static int cnv_keycode(int no, u_char mkey, u_char led, int len, u_short *src, u_short *dst);
static u_short cnv_keypad(u_char led, u_char key);

/* Result handler dispatch table indexed by USBKB.cmd (1..5). */
static int (*RESULT_FUNC[USBKB_CMD_SET_LED_MODE + 1])(void) = {
    NULL,
    SetResult_GetInfo,
    SetResult_Read,
    SetResult_GetLocation,
    SetResult_SetLEDStatus,
    SetResult_SetLEDMode
};

/* Wait for or poll completion of the pending USB keyboard RPC and store its result. */
int sceUsbKbSync(int mode, int *result)
{
    switch (mode) {
    case USBKB_WAIT:
        WaitSema(USBKB.sid);
        *result = SetResult();
        SignalSema(USBKB.sid);
        return USBKB_OK;
    case USBKB_NO_WAIT:
        if (sceSifCheckStatRpc(&cdUsbKeybd) == 0) {
            *result = SetResult();
            return USBKB_OK;
        }
        return USBKB_EXEC;
    default:
        return USBKB_E_SYNC_MODE;
    }
}

/* SIF RPC completion callback: signal the library semaphore from interrupt context. */
static void rpccall_end(void *arg)
{
    iSignalSema(USBKB.sid);
}

/* Dispatch the result parser for the completed RPC command and clear pending state. */
static int SetResult(void)
{
    int ret = 0;

    if (USBKB.cmd >= USBKB_CMD_GET_INFO && USBKB.cmd <= USBKB_CMD_SET_LED_MODE) {
        ret = RESULT_FUNC[USBKB.cmd]();
    }
    USBKB.cmd = 0;
    USBKB.dst = NULL;
    return ret;
}

/* Unpack the GetInfo RPC reply into the caller's USBKBINFO_t buffer. */
static int SetResult_GetInfo(void)
{
    USBKBINFO_t *info = USBKB.dst;
    u_char *rdata = RDATA;
    int i;

    info->max_connect = rdata[USBKB_INFO_MAX_CONNECT];
    info->now_connect = rdata[USBKB_INFO_NOW_CONNECT];
    for (i = 0; i < info->max_connect; i++) {
        info->status[i] = rdata[USBKB_INFO_STATUS + i];
    }
    return USBKB_OK;
}

/* Unpack the Read RPC reply into USBKBDATA_t, handling packet and repeat input modes. */
static int SetResult_Read(void)
{
    USBKBDATA_t raw;
    u_short keycode[USBKB_MAX_KEYS];
    u_short rep_key;
    u_char *rdata = RDATA;
    USBKBDATA_t *data = USBKB.dst;
    UsbKbDev *dev = &USBKB.dev[USBKB.no];
    UsbKbRepeat *rep = &dev->rep;
    int i;
    int j;
    int n;

    if (rdata[USBKB_READ_LEN] == USBKB_READ_ERROR) {
        return -1;
    }

    if (dev->read_mode == USBKB_RMODE_PACKET) {
        data->led = rdata[USBKB_READ_LED];
        data->len = rdata[USBKB_READ_LEN];
        data->mkey = rdata[USBKB_READ_MKEY];
        if (data->len == 0) {
            return USBKB_OK;
        }
        for (i = 0, j = 0; i < data->len; i++) {
            if (rdata[USBKB_READ_KEYS + i] != 0) {
                data->keycode[j++] = rdata[USBKB_READ_KEYS + i];
            }
        }
        data->len = j;
        if (data->len == 0) {
            data->keycode[0] = 0;
            data->len = 1;
        }
        cnv_keycode(USBKB.no, data->mkey, data->led, data->len,
                    data->keycode, data->keycode);
        return USBKB_OK;
    }

    switch (rep->state) {
    case USBKB_REP_IDLE:
        break;
    case USBKB_REP_WAIT:
        if (rep->count >= rep->start) {
            rep->count = 0;
            clear_repbuf(USBKB.no);
            if (rep->start > 1) {
                push_repbuf(USBKB.no, 0);
            }
            push_repbuf(USBKB.no, rep->key);
            if (rep->interval > 1) {
                push_repbuf(USBKB.no, 0);
            }
            rep->state = USBKB_REP_ACTIVE;
        }
        break;
    case USBKB_REP_ACTIVE:
        if (rep->count >= rep->interval) {
            rep->count = 0;
            push_repbuf(USBKB.no, rep->key);
            if (rep->interval > 1) {
                push_repbuf(USBKB.no, 0);
            }
        }
        break;
    }

    if (rdata[USBKB_READ_LEN] == 0) {
        if (pop_repbuf(USBKB.no, &rep_key) == 0) {
            data->len = 1;
            data->keycode[0] = rep_key;
            data->led = USBKB.prev_data.led;
            data->mkey = USBKB.prev_data.mkey;
        } else {
            data->len = 0;
        }
        return USBKB_OK;
    }

    if (rdata[USBKB_READ_KEYS] == USBKB_ROLLOVER) {
        rep->state = USBKB_REP_IDLE;
        data->len = 0;
        return USBKB_OK;
    }

    raw.led = rdata[USBKB_READ_LED];
    raw.len = rdata[USBKB_READ_LEN];
    raw.mkey = rdata[USBKB_READ_MKEY];
    for (i = 0, j = 0; i < raw.len; i++) {
        if (rdata[USBKB_READ_KEYS + i] != 0) {
            raw.keycode[j++] = rdata[USBKB_READ_KEYS + i];
        }
    }
    raw.len = j;

    clear_repbuf(USBKB.no);

    if (raw.keycode[0] == 0 || raw.mkey != USBKB.prev_data.mkey) {
        data->keycode[0] = 0;
        data->len = 1;
        rep->key = 0;
        data->led = raw.led;
        data->mkey = raw.mkey;
        rep->state = USBKB_REP_IDLE;
    } else {
        if (USBKB.prev_data.keycode[0] != 0) {
            for (i = 0, n = 0; i < raw.len; i++) {
                for (j = 0; j < USBKB.prev_data.len; j++) {
                    if (raw.keycode[i] == USBKB.prev_data.keycode[j]) {
                        break;
                    }
                }
                if (j == USBKB.prev_data.len) {
                    data->keycode[n++] = raw.keycode[i];
                }
            }
            data->len = n;
        } else {
            for (i = 0; i < raw.len; i++) {
                data->keycode[i] = raw.keycode[i];
            }
            data->len = i;
        }

        data->led = raw.led;
        data->mkey = raw.mkey;
        cnv_keycode(USBKB.no, data->mkey, data->led, data->len,
                    data->keycode, data->keycode);

        if (data->len > 0) {
            rep->key = data->keycode[data->len - 1];
            if (rep->start > 0 && rep->interval > 0) {
                rep->state = USBKB_REP_WAIT;
            }
        } else {
            cnv_keycode(USBKB.no, raw.mkey, raw.led, raw.len,
                        raw.keycode, keycode);
            for (i = 0; i < raw.len; i++) {
                if (keycode[i] == rep->key) {
                    break;
                }
            }
            if (i == raw.len) {
                rep->state = USBKB_REP_IDLE;
                data->len = 1;
                data->keycode[0] = 0;
                data->led = raw.led;
                data->mkey = raw.mkey;
            }
        }
    }

    {
        u_char *dst = (u_char *)&USBKB.prev_data;
        u_char *src = (u_char *)&raw;

        for (i = 0; i < sizeof(USBKBDATA_t); i++) {
            *dst++ = *src++;
        }
    }

    return USBKB_OK;
}

/* Copy the 7-byte USB hub location from the RPC reply if valid (guess: byte 6 status). */
static int SetResult_GetLocation(void)
{
    u_char *location = USBKB.dst;
    u_char *rdata = RDATA;
    int i;

    if (rdata[USBKB_LOCATION_SIZE - 1] != 0) {
        return -1;
    }
    for (i = 0; i < USBKB_LOCATION_SIZE; i++) {
        *location++ = *rdata++;
    }
    return USBKB_OK;
}

/* Verify that the SetLEDStatus RPC reply echoes the requested LED status byte. */
static int SetResult_SetLEDStatus(void)
{
    if (RDATA[USBKB_LED_VALUE] == SDATA[USBKB_LED_VALUE]) {
        return USBKB_OK;
    }
    return -1;
}

/* Verify that the SetLEDMode RPC reply echoes the requested LED mode byte. */
static int SetResult_SetLEDMode(void)
{
    if (RDATA[USBKB_LED_VALUE] == SDATA[USBKB_LED_VALUE]) {
        return USBKB_OK;
    }
    return -1;
}

/* Advance repeat counters at VBlank end. SYNC and EI are EE assembly. */
int vblank_e_handler(int cause)
{
    int i;
    UsbKbRepeat *rep;

    for (i = 0; i < USBKB.max_connect; i++) {
        rep = &USBKB.dev[i].rep;
        if (rep->start > 0 && rep->interval > 0) {
            switch (rep->state) {
            case USBKB_REP_IDLE:
                break;
            case USBKB_REP_WAIT:
            case USBKB_REP_ACTIVE:
                rep->count++;
                break;
            }
        }
    }
    ExitHandler();
    return 0;
}

/* Reset the key-repeat counter and ring buffer indices for keyboard no. */
static int clear_repbuf(int no)
{
    UsbKbRepeat *rep = &USBKB.dev[no].rep;

    rep->rbuf_count = 0;
    rep->rbuf_head = 0;
    rep->rbuf_tail = 0;
    rep->count = 0;
    return USBKB_OK;
}

/* Push a repeated keycode onto keyboard no's 4-entry repeat ring buffer. */
static int push_repbuf(int no, u_short key)
{
    UsbKbRepeat *rep = &USBKB.dev[no].rep;

    if (rep->rbuf_count >= USBKB_REPBUF_MAX) {
        return -1;
    }
    rep->rbuf[rep->rbuf_head++] = key;
    if (rep->rbuf_head >= USBKB_REPBUF_MAX) {
        rep->rbuf_head = 0;
    }
    rep->rbuf_count++;
    return USBKB_OK;
}

/* Pop the next repeated keycode from keyboard no's 4-entry repeat ring buffer. */
static int pop_repbuf(int no, u_short *key)
{
    UsbKbRepeat *rep = &USBKB.dev[no].rep;

    if (rep->rbuf_count <= 0) {
        return -1;
    }
    *key = rep->rbuf[rep->rbuf_tail++];
    if (rep->rbuf_tail >= USBKB_REPBUF_MAX) {
        rep->rbuf_tail = 0;
    }
    rep->rbuf_count--;
    return USBKB_OK;
}

/* Convert up to len raw keycodes for keyboard no according to its configured code type. */
static int cnv_keycode(int no, u_char mkey, u_char led, int len, u_short *src, u_short *dst)
{
    UsbKbDev *dev = &USBKB.dev[no];
    int i;
    int cnt = 0;

    switch (dev->code_type) {
    case USBKB_CODETYPE_RAW:
        for (i = 0; i < len && src[i] != 0; i++) {
            dst[i] = src[i];
        }
        cnt = i;
        break;
    case USBKB_CODETYPE_ASCII:
        for (i = 0; i < len && src[i] != 0; i++) {
            dst[i] = sceUsbKbCnvRawCode(dev->arrange, mkey, led, src[i]);
        }
        cnt = i;
        break;
    }
    return cnt;
}

/* Convert a single raw USB HID keycode using the given keyboard layout, shift state, and LEDs. */
u_short sceUsbKbCnvRawCode(int arrange, u_int mkey, u_int led, u_short rawcode)
{
    u_short *tbl = NULL;
    u_short code;
    int shift;

    shift = (mkey & USBKB_MKEY_SHIFT) ? 1 : 0;
    switch (arrange) {
    case USBKB_ARRANGEMENT_101:
        tbl = Keycode_table_101[shift];
        break;
    case USBKB_ARRANGEMENT_106:
        tbl = Keycode_table_106[shift];
        break;
    case USBKB_ARRANGEMENT_106_KANA:
        tbl = Keycode_table_106_KANA[shift];
        break;
    default:
        printf("Arrangement error!\n");
        break;
    }

    if (rawcode == 0) {
        return 0;
    }
    if (rawcode >= USBKB_RAW_CODES) {
        return rawcode;
    }

    code = tbl[rawcode];
    if (code == USBKB_KEY_KEYPAD) {
        code = cnv_keypad(led, rawcode);
    }
    if (code == USBKB_KEY_RAW) {
        code = rawcode | USBKB_KEY_RAW;
    }
    if (code >= 'a' && code <= 'z') {
        if (led & USBKB_LED_CAPSLOCK) {
            code -= 'a' - 'A';
        }
    }
    return code;
}

/* Look up a keypad raw keycode in the NumLock-indexed keypad table and tag it as a keypad key. */
static u_short cnv_keypad(u_char led, u_char key)
{
    u_short ret = key;
    u_int numlock = led & USBKB_LED_NUMLOCK;
    u_int i;

    for (i = 0; i < USBKB_KEYPAD_NUM; i++) {
        if (key == Keypad_table[numlock][i].raw) {
            ret = Keypad_table[numlock][i].code | USBKB_KEY_KEYPAD;
            break;
        }
    }
    return ret;
}

/* Set the read mode (input-character or packet) for keyboard no, resetting repeat state on change. */
int sceUsbKbSetReadMode(int no, int mode)
{
    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    if (mode != USBKB_RMODE_INPUTCHAR && mode != USBKB_RMODE_PACKET) {
        return USBKB_E_MODE;
    }
    if (mode != USBKB.dev[no].read_mode) {
        USBKB.dev[no].rep.count = 0;
        USBKB.dev[no].rep.rbuf_head = 0;
        USBKB.dev[no].rep.rbuf_tail = 0;
        USBKB.prev_data.len = 0;
        USBKB.dev[no].rep.key = 0;
    }
    USBKB.dev[no].read_mode = mode;
    return USBKB_OK;
}

/* Clear the IOP receive ring buffer and local key-repeat state for keyboard no. */
int sceUsbKbClearRbuf(u_int no)
{
    UsbKbDev *dev;
    int ret;

    if (no >= USBKB.max_connect) {
        return USBKB_E_NO;
    }
    SDATA[USBKB_DEVICE_NO] = no;
    WaitSema(USBKB.sid);
    ret = sceSifCallRpc(&cdUsbKeybd, USBKB_CMD_CLEAR_RBUF, SIF_RPC_NOWAIT,
                        SDATA, USBKB_RSIZE_SHORT, RDATA, 0,
                        rpccall_end, NULL);
    if (ret != 0) {
        printf("sceUsbKbRead: sceSifCallRpc -> %d\n", ret);
        return USBKB_E_CALLRPC;
    }
    dev = &USBKB.dev[no];
    dev->rep.state = USBKB_REP_IDLE;
    dev->rep.count = 0;
    dev->rep.key = 0;
    dev->rep.rbuf_head = 0;
    dev->rep.rbuf_tail = 0;
    dev->rep.rbuf_count = 0;
    return USBKB_OK;
}
