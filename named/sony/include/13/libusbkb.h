#ifndef LIBUSBKB_H
#define LIBUSBKB_H

#include "ee.h"

/* libusbkb.h is our header name. Public types from the game's types.h. */
enum {
    USBKB_MAX_CONNECT = 127,
    USBKB_MAX_KEYS = 62
};

typedef struct {
    int max_connect;
    int now_connect;
    u_char status[USBKB_MAX_CONNECT];
} USBKBINFO_t;

typedef struct {
    u_int led;
    u_int mkey;
    int len;
    u_short keycode[USBKB_MAX_KEYS];
} USBKBDATA_t;

/* Constants and RPC command IDs; names are ours. */
#define USBKB_SERVER 0x80000211

enum {
    USBKB_BIND_DELAY = 0x10000,
    USBKB_OK = 0,
    USBKB_E_INIT = -1,
    USBKB_E_SYNC_MODE = -11,
    USBKB_E_CALLRPC = -2,
    USBKB_E_NO = -11,
    USBKB_E_MODE = -12,
    USBKB_E_STA_TIME = -11,
    USBKB_E_INTERVAL = -12
};

enum {
    USBKB_WAIT = 0,
    USBKB_NO_WAIT = 1,
    USBKB_EXEC = 1
};

enum {
    USBKB_RMODE_INPUTCHAR = 0,
    USBKB_RMODE_PACKET = 1
};

enum {
    USBKB_REP_IDLE = 0,
    USBKB_REP_WAIT = 1,
    USBKB_REP_ACTIVE = 2,
    USBKB_REPBUF_MAX = 4
};

enum {
    USBKB_CMD_GET_INFO = 1,
    USBKB_CMD_READ = 2,
    USBKB_CMD_GET_LOCATION = 3,
    USBKB_CMD_SET_LED_STATUS = 4,
    USBKB_CMD_SET_LED_MODE = 5,
    USBKB_CMD_CLEAR_RBUF = 6
};

enum {
    USBKB_CODETYPE_RAW = 0,
    USBKB_CODETYPE_ASCII = 1
};

enum {
    USBKB_ARRANGEMENT_101 = 0,
    USBKB_ARRANGEMENT_106 = 1,
    USBKB_ARRANGEMENT_106_KANA = 2
};

enum {
    USBKB_KEY_KEYPAD = 0x4000,
    USBKB_KEY_RAW = 0x8000,
    USBKB_MKEY_SHIFT = 0x22,
    USBKB_LED_NUMLOCK = 0x01,
    USBKB_LED_CAPSLOCK = 0x02,
    USBKB_KEYPAD_NUM = 21,
    USBKB_RAW_CODES = 256,
    USBKB_READ_ERROR = 0xff,
    USBKB_ROLLOVER = 1,
    USBKB_LOCATION_SIZE = 7
};

enum {
    USBKB_RSIZE_SHORT = 0x10,
    USBKB_RSIZE_READ = 0x50,
    USBKB_RSIZE_INFO = 0x90
};

enum {
    USBKB_LEDMODE_MANUAL = 0,
    USBKB_LEDMODE_AUTO1 = 1,
    USBKB_LEDMODE_AUTO2 = 2
};

/* Our names for byte offsets in the USB keyboard RPC packets. */
enum {
    USBKB_DEVICE_NO = 0,
    USBKB_LED_VALUE = 1,
    USBKB_INFO_MAX_CONNECT = 0,
    USBKB_INFO_NOW_CONNECT = 1,
    USBKB_INFO_STATUS = 2,
    USBKB_READ_LED = 0,
    USBKB_READ_LEN = 1,
    USBKB_READ_MKEY = 2,
    USBKB_READ_KEYS = 4
};

/* Internal key-repeat and repeat-ring-buffer state; type and field names are ours (guess). */
typedef struct {
    int state;
    int count;
    int start;
    int interval;
    u_short key;
    u_short rbuf[USBKB_REPBUF_MAX];
    int rbuf_head;
    int rbuf_tail;
    int rbuf_count;
} UsbKbRepeat;

/* Internal per-keyboard state; type and field names are ours. */
typedef struct {
    int led_mode;
    int code_type;
    int arrange;
    int read_mode;
    UsbKbRepeat rep;
} UsbKbDev;

/* Internal library state; type and field names are ours. */
typedef struct {
    int max_connect;
    UsbKbDev *dev;
    USBKBDATA_t prev_data;
    int cmd;
    int no;
    void *dst;
    int hid;
    int sid;
    int reserved2;
} UsbKbState;

/* Keypad raw-to-code mapping entry; type and field names are ours. */
typedef struct {
    u_char raw;
    u_short code;
} UsbKbKeypad;

extern u_short Keycode_table_101[2][USBKB_RAW_CODES];
extern u_short Keycode_table_106[2][USBKB_RAW_CODES];
extern u_short Keycode_table_106_KANA[2][USBKB_RAW_CODES];
extern UsbKbKeypad Keypad_table[2][USBKB_KEYPAD_NUM];

int vblank_e_handler(int cause);
u_short sceUsbKbCnvRawCode(int arrange, u_int mkey, u_int led, u_short rawcode);
int sceUsbKbSetReadMode(int no, int mode);
int sceUsbKbClearRbuf(u_int no);

int sceUsbKbInit(int *max_connect);
int sceUsbKbEnd(void);
int sceUsbKbGetInfo(USBKBINFO_t *info);
int sceUsbKbRead(u_int no, USBKBDATA_t *data);
int sceUsbKbGetLocation(int no, u_char *location);
int sceUsbKbSetLEDStatus(int no, u_char led);
int sceUsbKbSetLEDMode(int no, int mode);
int sceUsbKbSetRepeat(int no, int sta_time, int interval);
int sceUsbKbSetCodeType(int no, int type);
int sceUsbKbSetArrangement(int no, int arrange);
int sceUsbKbSync(int mode, int *result);

#endif
