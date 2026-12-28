#include <string.h>
#include "usbdesc.h"
#include "../common/reports.h"
#include "ds3_tables.h"

/* ---- HID report descriptor building blocks ------------------------- */
#define GAMEPAD_HEAD 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01
/* n bytes of vendor data as input / output / feature report */
#define VENDOR_IN(n)      0x06, 0x00, 0xFF, 0x09, 0x20, 0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, (n), 0x81, 0x02
#define VENDOR_OUT(id, n) 0x85, (id), 0x09, 0x21, 0x95, (n), 0x91, 0x02
#define FEATURE(id, n)    0x85, (id), 0x09, 0x22, 0x95, (n), 0xB1, 0x02

#define HAT \
    0x09, 0x39, 0x15, 0x00, 0x25, 0x07, 0x35, 0x00, 0x46, 0x3B, 0x01, 0x65, 0x14, \
    0x75, 0x04, 0x95, 0x01, 0x81, 0x42, 0x65, 0x00, 0x45, 0x00
#define BUTTONS(n) \
    0x05, 0x09, 0x19, 0x01, 0x29, (n), 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, (n), 0x81, 0x02

/* DualShock 4: input 0x01 (63 bytes), output 0x05 (31 bytes) */
static const uint8_t ds4_report[] = {
    GAMEPAD_HEAD, 0x85, 0x01,
    0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35,          /* X Y Z Rz */
    0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x04, 0x81, 0x02,
    HAT,
    BUTTONS(14),
    0x06, 0x00, 0xFF, 0x09, 0x20, 0x75, 0x06, 0x95, 0x01, 0x81, 0x02, /* counter */
    0x05, 0x01, 0x09, 0x33, 0x09, 0x34,                      /* Rx Ry: triggers */
    0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x02, 0x81, 0x02,
    VENDOR_IN(54),
    VENDOR_OUT(0x05, 31),
    FEATURE(0x02, 36), FEATURE(0x12, 15), FEATURE(0x81, 6), FEATURE(0xA3, 48),
    0xC0
};

/* DualSense: input 0x01 (63 bytes), output 0x02 (47 bytes) */
static const uint8_t ds5_report[] = {
    GAMEPAD_HEAD, 0x85, 0x01,
    0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35, 0x09, 0x33, 0x09, 0x34,
    0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x06, 0x81, 0x02,
    0x06, 0x00, 0xFF, 0x09, 0x20, 0x95, 0x01, 0x81, 0x02,    /* counter */
    0x05, 0x01,
    HAT,
    BUTTONS(15),
    0x06, 0x00, 0xFF, 0x09, 0x21, 0x75, 0x01, 0x95, 0x0D, 0x81, 0x02,
    VENDOR_IN(52),
    VENDOR_OUT(0x02, 47),
    FEATURE(0x05, 40), FEATURE(0x09, 19), FEATURE(0x20, 63),
    0xC0
};

static const uint8_t dinput_report[] = {
    GAMEPAD_HEAD,
    0x09, 0x30, 0x09, 0x31, 0x09, 0x32, 0x09, 0x35,
    0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, 0x04, 0x81, 0x02,
    HAT,
    0x75, 0x04, 0x95, 0x01, 0x81, 0x01,                      /* padding */
    BUTTONS(16),
    0xC0
};

static const uint8_t kbd_report[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
    0xC0
};

/* mouse (report 1) and media keys (report 2) on one interface */
static const uint8_t mouse_report[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x01, 0x09, 0x01, 0xA1, 0x00,
    BUTTONS(3),
    0x75, 0x05, 0x95, 0x01, 0x81, 0x01,
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x09, 0x38,
    0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06,
    0xC0, 0xC0,
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02,
    0x15, 0x00, 0x26, 0xFF, 0x03, 0x19, 0x00, 0x2A, 0xFF, 0x03, 0x75, 0x10, 0x95, 0x01, 0x81, 0x00,
    0xC0
};

#define HID_DESC(r) {9, 0x21, 0x11, 0x01, 0, 1, 0x22, sizeof(r) & 255, sizeof(r) >> 8}
static const uint8_t ds3_hid[9] __attribute__((aligned(4))) = HID_DESC(ds3_report);
static const uint8_t ds4_hid[9] __attribute__((aligned(4))) = HID_DESC(ds4_report);
static const uint8_t ds5_hid[9] __attribute__((aligned(4))) = HID_DESC(ds5_report);
static const uint8_t din_hid[9] __attribute__((aligned(4))) = HID_DESC(dinput_report);
static const uint8_t kbd_hid[9] __attribute__((aligned(4))) = HID_DESC(kbd_report);
static const uint8_t mou_hid[9] __attribute__((aligned(4))) = HID_DESC(mouse_report);

/* class descriptor of a wired Xbox 360 pad (IN 0x81, OUT 0x02) */
static const uint8_t x360_extra[17] __attribute__((aligned(4))) = {
    0x11, 0x21, 0x00, 0x01, 0x01, 0x25, 0x81, 0x14, 0x00, 0x00, 0x00, 0x00,
    0x13, 0x02, 0x08, 0x00, 0x00
};

#define HID_IF(sub_, proto_, eps_, hid_, rep_) \
    {0x03, sub_, proto_, eps_, hid_, 9, rep_, sizeof(rep_)}
#define EP_IN1  {0x81, 64, 4, 1}   /* polled every 1 ms */
#define EP_OUT2 {0x02, 64, 6, 4}
#define XUSB_DEV { 0x045E, 0x028E, 0x0114, 1, 2, \
    {{0xFF, 0x5D, 0x01, 2, x360_extra, sizeof(x360_extra), 0, 0}}, \
    {{0x81, 32, 4, 1}, {0x02, 32, 7, 8}} }

static const struct dev_info devices[DEV_COUNT] = {
    [DEV_DUALSENSE] = {0x054C, 0x0CE6, 0x0100, 1, 2, {HID_IF(0, 0, 2, ds5_hid, ds5_report)}, {EP_IN1, EP_OUT2}},
    [DEV_DS4]       = {0x054C, 0x09CC, 0x0100, 1, 2, {HID_IF(0, 0, 2, ds4_hid, ds4_report)}, {EP_IN1, EP_OUT2}},
    [DEV_DS3]       = {0x054C, 0x0268, 0x0100, 1, 2, {HID_IF(0, 0, 2, ds3_hid, ds3_report)}, {EP_IN1, EP_OUT2}},
    [DEV_X360]      = XUSB_DEV,
    /* Xbox One: same identity as the 360 pad. Windows would load its GIP
     * driver for an Xbox One product ID, and GIP is not implemented. */
    [DEV_XONE]      = XUSB_DEV,
    [DEV_DINPUT]    = {0x054C, 0x1D50, 0x0100, 1, 1, {HID_IF(0, 0, 1, din_hid, dinput_report)}, {EP_IN1}},
    [DEV_KBM]       = {0x054C, 0x1D51, 0x0100, 2, 2,
                       {HID_IF(1, 1, 1, kbd_hid, kbd_report), HID_IF(0, 0, 1, mou_hid, mouse_report)},
                       {{0x81, 8, 4, 1}, {0x82, 8, 4, 1}}},
};

const struct dev_info *usbdesc_get(enum device dev) { return &devices[dev]; }

/* ---- feature reports ------------------------------------------------ */
static void le16(uint8_t *p, int v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }

/* Motion sensor calibration: neutral values, so hosts never divide by 0.
 * DS4 over USB stores gyro plus/minus per axis, the DualSense likewise. */
static void calibration(uint8_t *o)
{
    int i;
    for (i = 0; i < 3; i++) {
        le16(o + 7 + 4 * i, 8839);          /* gyro plus */
        le16(o + 9 + 4 * i, -8839);         /* gyro minus */
        le16(o + 23 + 4 * i, 8192);         /* accel plus */
        le16(o + 25 + 4 * i, -8192);        /* accel minus */
    }
    le16(o + 19, 540);
    le16(o + 21, 540);
}

static const uint8_t mac[6] = {0x01, 0x50, 0x53, 0x50, 0x00, 0x02};

static int feature(enum device dev, int id, uint8_t *o)
{
    int len = 0;
    memset(o, 0, 64);
    o[0] = (uint8_t)id;
    if (dev == DEV_DS4) {
        if (id == 0x02) { calibration(o); len = 37; }
        if (id == 0x12) { memcpy(o + 1, mac, 6); o[7] = 0x08; o[8] = 0x25; len = 16; }
        if (id == 0x81) { memcpy(o + 1, mac, 6); len = 7; }
        if (id == 0xA3) {
            memcpy(o + 1, "Aug  3 2016", 11); memcpy(o + 17, "07:01:12", 8);
            le16(o + 35, 0x0100); le16(o + 41, 0x7D00); len = 49;
        }
    } else if (dev == DEV_DUALSENSE) {
        if (id == 0x05) { calibration(o); len = 41; }
        if (id == 0x09) { memcpy(o + 1, mac, 6); o[7] = 0x08; o[8] = 0x25; len = 20; }
        if (id == 0x20) {
            memcpy(o + 1, "Jun 19 2023", 11); memcpy(o + 12, "14:47:34", 8);
            le16(o + 24, 0x0004); le16(o + 28, 0x0224); le16(o + 44, 0x0224); len = 64;
        }
    }
    return len ? len : -1;
}

/* ---- DualShock 3 ---------------------------------------------------- */
/* The console asks for these reports before it uses the pad, and tells the pad
 * its Bluetooth address (0xF5) and a calibration page (0xEF). */
static uint8_t ds3_host[6];
static uint8_t ds3_page = 0xA0;

static int ds3_feature(int id, uint8_t *o)
{
    static const uint8_t own[7] = {0x00, 0x00, 0x20, 0x40, 'P', 'S', 'P'};
    memset(o, 0, 64);
    switch (id) {
    case 0x01:
        memcpy(o + 1, ds3_f01, sizeof ds3_f01);
        o[3] = 0x01; o[4] = 0x03;
        break;
    case 0xF2:
        o[0] = 0xF2; o[1] = o[2] = 0xFF;
        memcpy(o + 3, own, 7);
        memcpy(o + 11, ds3_host, 6);
        break;
    case 0xF5:
        memcpy(o + 2, ds3_host, 6);
        break;
    case 0xEF:
    case 0xF8:
        memcpy(o + 1, ds3_fef, sizeof ds3_fef);
        o[3] = 0x01; o[4] = 0x03; o[7] = ds3_page;
        if (id == 0xF8) { o[1] = 0x02; o[2] = o[3] = 0; }
        break;
    case 0xF7:
        o[0] = 0x01;
        memcpy(o + 2, ds3_ff7, sizeof ds3_ff7 < 62 ? sizeof ds3_ff7 : 62);
        break;
    default:
        return -1;
    }
    return 64;
}

int usbdesc_accepts(enum device dev, int bm, int req, int length)
{
    if (dev != DEV_DS3 || bm != 0x21) return 0;
    if (req == 0x0A) return length == 0;                     /* SET_IDLE */
    return req == 0x09 && length > 0 && length < 64;         /* SET_REPORT */
}

void usbdesc_set(enum device dev, int value, const uint8_t *d, int len)
{
    if (dev != DEV_DS3 || (value >> 8) != 3) return;
    /* the report ID may or may not lead the data */
    if (len > 0 && d[0] == (value & 255)) { d++; len--; }
    if ((value & 255) == 0xF5 && len >= 6) memcpy(ds3_host, d + len - 6, 6);   /* last 6 bytes */
    if ((value & 255) == 0xEF && len >= 7) ds3_page = d[6];
}

/* ---- control requests ------------------------------------------------ */
static int reply(uint8_t *out, const void *data, int len, int wlength)
{
    if (out != data) memcpy(out, data, len);
    return len > wlength ? wlength : len;
}

int usbdesc_request(enum device dev, int bm, int req, int value, int index, int length, uint8_t *out)
{
    const struct dev_info *d = &devices[dev];
    int intf = index & 255;

    if (bm == 0x81 && req == 0x06 && intf < d->num_if) {     /* GET_DESCRIPTOR */
        const struct if_info *f = &d->ifs[intf];
        if ((value >> 8) == 0x22 && f->report) return reply(out, f->report, f->report_len, length);
        if ((value >> 8) == 0x21 && f->report) return reply(out, f->extra, f->extra_len, length);
        return -1;
    }
    if (bm == 0xA1 && req == 0x01 && dev == DEV_DS3 && value == 0x0101) {
        static const struct pad_state idle;                  /* GET_REPORT input */
        return reply(out, out, report_ds3(&idle, out), length);
    }
    if (bm == 0xA1 && req == 0x01 && (value >> 8) == 3) {    /* GET_REPORT feature */
        int n = dev == DEV_DS3 ? ds3_feature(value & 255, out) : feature(dev, value & 255, out);
        return n < 0 ? -1 : reply(out, out, n, length);
    }
    if (dev == DEV_X360 || dev == DEV_XONE) {
        /* Microsoft OS descriptors: makes Windows load its XInput driver
         * although the vendor ID is not Microsoft's. */
        if (bm == 0x80 && req == 0x06 && value == 0x03EE) {
            static const uint8_t msft[18] = {18, 3, 'M', 0, 'S', 0, 'F', 0, 'T', 0,
                                             '1', 0, '0', 0, '0', 0, 0x20, 0};
            return reply(out, msft, sizeof msft, length);
        }
        if (bm == 0xC0 && req == 0x20 && index == 4) {
            static const uint8_t compat[40] = {
                40, 0, 0, 0, 0x00, 0x01, 0x04, 0x00, 1, 0, 0, 0, 0, 0, 0, 0,
                0, 1, 'X', 'U', 'S', 'B', '1', '0'};
            return reply(out, compat, sizeof compat, length);
        }
        if (bm == 0xC0 && req == 0x01 && length == 4) {
            static const uint8_t id[4] = {0x31, 0x3F, 0xCF, 0xDC};
            return reply(out, id, 4, length);
        }
    }
    return -1;
}
