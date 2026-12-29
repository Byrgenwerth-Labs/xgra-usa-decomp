#ifndef LIBUSBKB_H
#define LIBUSBKB_H

#include "ee.h"

/* Public types from the game's types.h. */
typedef struct {
    int max_connect;
    int now_connect;
    u_char status[127];
} USBKBINFO_t;

typedef struct {
    u_int led;
    u_int mkey;
    int len;
    u_short keycode[62];
} USBKBDATA_t;

/* Constants and RPC command IDs; names are ours. */
#define USBKB_SERVER 0x80000211

enum {
    USBKB_BIND_DELAY = 0x10000,
    USBKB_OK = 0,
    USBKB_E_INIT = -1,
    USBKB_E_CALLRPC = -2,
    USBKB_E_NO = -11,
    USBKB_E_MODE = -12,
    USBKB_E_STA_TIME = -11,
    USBKB_E_INTERVAL = -12
};

enum {
    USBKB_CMD_GET_INFO = 1,
    USBKB_CMD_READ = 2,
    USBKB_CMD_GET_LOCATION = 3,
    USBKB_CMD_SET_LED_STATUS = 4,
    USBKB_CMD_SET_LED_MODE = 5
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

/* Internal per-keyboard state; type and field names are ours (guess). */
typedef struct {
    int led_mode;
    int code_type;
    int arrange;
    int read_mode;
    int repeat_state;
    int repeat_count;
    int repeat_start;
    int repeat_interval;
    u_short repeat_key[6];
    int rbuf_head;
    int rbuf_tail;
    int rbuf_count;
} UsbKbDev;

/* Internal library state; type and field names are ours (guess). */
typedef struct {
    int max_connect;
    UsbKbDev *dev;
    int reserved0[2];
    int vblank_cnt;
    int reserved1[31];
    int cmd;
    int no;
    void *dst;
    int hid;
    int sid;
    int reserved2;
} UsbKbState;

void rpccall_end(void *arg);
int vblank_e_handler(int cause);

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
