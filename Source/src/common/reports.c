/* Wire formats of the emulated devices. */
#include <string.h>
#include "reports.h"

#define ON(b) ((s->buttons & GPB(b)) != 0)

static uint8_t u8_axis(int v) { return (uint8_t)(v + 128 > 255 ? 255 : v + 128 < 0 ? 0 : v + 128); }

static int hat(const struct pad_state *s)     /* 0 = up, clockwise, 8 = none */
{
    int y = ON(GP_DOWN) - ON(GP_UP), x = ON(GP_RIGHT) - ON(GP_LEFT);
    static const uint8_t h[3][3] = {{7, 0, 1}, {6, 8, 2}, {5, 4, 3}};
    return h[y + 1][x + 1];
}

static uint8_t face(const struct pad_state *s)
{
    return (uint8_t)(hat(s) | ON(GP_X) << 4 | ON(GP_A) << 5 | ON(GP_B) << 6 | ON(GP_Y) << 7);
}

static uint8_t shoulders(const struct pad_state *s)
{
    return (uint8_t)(ON(GP_LB) | ON(GP_RB) << 1 | ON(GP_LT) << 2 | ON(GP_RT) << 3 |
                     ON(GP_BACK) << 4 | ON(GP_START) << 5 | ON(GP_LS) << 6 | ON(GP_RS) << 7);
}

int report_ds4(const struct pad_state *s, unsigned counter, unsigned time_us, uint8_t *o)
{
    unsigned t = (unsigned)((unsigned long long)time_us * 3 / 16);
    memset(o, 0, 64);
    o[0] = 0x01;
    o[1] = u8_axis(s->lx); o[2] = u8_axis(s->ly); o[3] = u8_axis(s->rx); o[4] = u8_axis(s->ry);
    o[5] = face(s);
    o[6] = shoulders(s);
    o[7] = (uint8_t)(ON(GP_GUIDE) | ON(GP_TOUCHPAD) << 1 | (counter & 63) << 2);
    o[8] = ON(GP_LT) ? 255 : 0;
    o[9] = ON(GP_RT) ? 255 : 0;
    o[10] = t & 255; o[11] = (t >> 8) & 255;
    o[30] = 0x1B;               /* cable connected, battery full */
    o[35] = 0x80; o[39] = 0x80; /* no finger on the touchpad */
    return 64;
}

int report_dualsense(const struct pad_state *s, unsigned counter, unsigned time_us, uint8_t *o)
{
    unsigned t = time_us * 3;
    memset(o, 0, 64);
    o[0] = 0x01;
    o[1] = u8_axis(s->lx); o[2] = u8_axis(s->ly); o[3] = u8_axis(s->rx); o[4] = u8_axis(s->ry);
    o[5] = ON(GP_LT) ? 255 : 0;
    o[6] = ON(GP_RT) ? 255 : 0;
    o[7] = counter & 255;
    o[8] = face(s);
    o[9] = shoulders(s);
    o[10] = (uint8_t)(ON(GP_GUIDE) | ON(GP_TOUCHPAD) << 1);
    o[28] = t & 255; o[29] = (t >> 8) & 255; o[30] = (t >> 16) & 255; o[31] = t >> 24;
    o[33] = 0x80; o[37] = 0x80; /* no finger on the touchpad */
    o[53] = 0x2A;               /* battery full */
    return 64;
}

static void put16(uint8_t *p, int v) { p[0] = v & 255; p[1] = (v >> 8) & 255; }
static int s16_axis(int v) { return v * 32767 / 127; }

int report_ds3(const struct pad_state *s, uint8_t *o)
{
    /* analog pressure values, bytes 14..25 */
    static const uint8_t pressure[12] = {GP_UP, GP_RIGHT, GP_DOWN, GP_LEFT, GP_LT, GP_RT,
                                         GP_LB, GP_RB, GP_Y, GP_B, GP_A, GP_X};
    int i;
    memset(o, 0, 49);
    o[0] = 0x01;
    o[2] = (uint8_t)(ON(GP_BACK) | ON(GP_LS) << 1 | ON(GP_RS) << 2 | ON(GP_START) << 3 |
                     ON(GP_UP) << 4 | ON(GP_RIGHT) << 5 | ON(GP_DOWN) << 6 | ON(GP_LEFT) << 7);
    o[3] = (uint8_t)(ON(GP_LT) | ON(GP_RT) << 1 | ON(GP_LB) << 2 | ON(GP_RB) << 3 |
                     ON(GP_Y) << 4 | ON(GP_B) << 5 | ON(GP_A) << 6 | ON(GP_X) << 7);
    o[4] = ON(GP_GUIDE);
    o[6] = u8_axis(s->lx); o[7] = u8_axis(s->ly); o[8] = u8_axis(s->rx); o[9] = u8_axis(s->ry);
    for (i = 0; i < 12; i++) o[14 + i] = ON(pressure[i]) ? 255 : 0;
    o[29] = 0x02;               /* plugged in */
    o[30] = 0x05;               /* battery full */
    o[31] = 0x10;               /* wired */
    for (i = 41; i < 49; i += 2) put16(o + i, 0xFF01);  /* motion sensors at rest */
    return 49;
}

int report_x360(const struct pad_state *s, uint8_t *o)
{
    memset(o, 0, 20);
    o[1] = 0x14;
    o[2] = (uint8_t)(ON(GP_UP) | ON(GP_DOWN) << 1 | ON(GP_LEFT) << 2 | ON(GP_RIGHT) << 3 |
                     ON(GP_START) << 4 | ON(GP_BACK) << 5 | ON(GP_LS) << 6 | ON(GP_RS) << 7);
    o[3] = (uint8_t)(ON(GP_LB) | ON(GP_RB) << 1 | ON(GP_GUIDE) << 2 |
                     ON(GP_A) << 4 | ON(GP_B) << 5 | ON(GP_X) << 6 | ON(GP_Y) << 7);
    o[4] = ON(GP_LT) ? 255 : 0;
    o[5] = ON(GP_RT) ? 255 : 0;
    put16(o + 6, s16_axis(s->lx));
    put16(o + 8, s16_axis(-s->ly));      /* XInput: up is positive */
    put16(o + 10, s16_axis(s->rx));
    put16(o + 12, s16_axis(-s->ry));
    return 20;
}

int report_dinput(const struct pad_state *s, uint8_t *o)
{
    /* buttons 1-13: square cross circle triangle L1 R1 L2 R2 share options L3 R3 PS */
    o[0] = u8_axis(s->lx); o[1] = u8_axis(s->ly); o[2] = u8_axis(s->rx); o[3] = u8_axis(s->ry);
    o[4] = (uint8_t)hat(s);
    o[5] = (uint8_t)(face(s) >> 4 | (shoulders(s) & 0x0F) << 4);
    o[6] = (uint8_t)(shoulders(s) >> 4 | ON(GP_GUIDE) << 4 | ON(GP_TOUCHPAD) << 5);
    return 7;
}

int report_keyboard(const struct kbm_state *k, uint8_t *o)
{
    o[0] = k->mods;
    o[1] = 0;
    memcpy(o + 2, k->keys, 6);
    return 8;
}

int report_mouse(uint8_t buttons, int dx, int dy, int wheel, uint8_t *o)
{
    o[0] = 1;                   /* report ID */
    o[1] = buttons;
    o[2] = (uint8_t)(int8_t)dx;
    o[3] = (uint8_t)(int8_t)dy;
    o[4] = (uint8_t)(int8_t)wheel;
    return 5;
}

int report_consumer(uint16_t usage, uint8_t *o)
{
    o[0] = 2;                   /* report ID */
    put16(o + 1, usage);
    return 3;
}

int parse_lightbar(enum device dev, const uint8_t *d, int len, uint32_t *rgb)
{
    if (dev == DEV_DS4 && len >= 9 && d[0] == 0x05 && (d[1] & 0x02)) {
        *rgb = (uint32_t)d[6] << 16 | (uint32_t)d[7] << 8 | d[8];
        return 1;
    }
    if (dev == DEV_DUALSENSE && len >= 48 && d[0] == 0x02 && (d[2] & 0x04)) {
        *rgb = (uint32_t)d[45] << 16 | (uint32_t)d[46] << 8 | d[47];
        return 1;
    }
    return 0;
}
