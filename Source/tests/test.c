/* Host tests for everything that does not need PSP hardware. */
#include <stdio.h>
#include <string.h>
#include "../src/common/control.h"
#include "../src/common/mapping.h"
#include "../src/common/reports.h"
#include "../src/prx/usbdesc.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static char *slurp(const char *path)
{
    static char b[8192];
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) { printf("missing %s\n", path); fails++; b[0] = 0; return b; }
    n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    return b;
}

/* Walk a HID report descriptor: bytes per report ID and kind. */
static void hid_sizes(const uint8_t *d, int len, int bits[3][256])
{
    int i = 0, size = 0, count = 0, id = 0, depth = 0;
    memset(bits, 0, sizeof(int) * 768);
    while (i < len) {
        int p = d[i], n = p & 3, v = 0, k;
        if (n == 3) n = 4;
        for (k = 0; k < n; k++) v |= d[i + 1 + k] << (8 * k);
        switch (p & 0xFC) {
        case 0x74: size = v; break;
        case 0x94: count = v; break;
        case 0x84: id = v; break;
        case 0x80: bits[0][id] += size * count; break;
        case 0x90: bits[1][id] += size * count; break;
        case 0xB0: bits[2][id] += size * count; break;
        case 0xA0: depth++; break;
        case 0xC0: depth--; break;
        }
        i += 1 + n;
    }
    CHECK(i == len);
    CHECK(depth == 0);
}

int main(void)
{
    struct profile p;
    struct pad_state s;
    struct kbm_state k;
    uint8_t r[64], e[600];
    static int bits[3][256];
    char path[256];
    int dev, n;

    /* the author's example files must load without a single unknown line */
    CHECK(profile_parse(&p, DEV_KBM, slurp("profiles/kbm/FPS.ini")) == 0);
    map_kbm(&p, RAW_UP, 128, 128, &k); CHECK(k.keys[0] == 0x20);               /* 3 */
    map_kbm(&p, RAW_UP | RAW_LEFT, 128, 128, &k); CHECK(k.keys[0] == 0x1F && !k.keys[1]); /* 2 */
    map_kbm(&p, 0, 128, 0, &k); CHECK(k.keys[0] == 0x1A);                      /* W */
    map_kbm(&p, RAW_CIRCLE | RAW_R, 128, 128, &k); CHECK(k.mods == 0x01 && k.mbuttons == 1);
    map_kbm(&p, RAW_VOLUP, 128, 128, &k); CHECK(k.consumer == 0);

    CHECK(profile_parse(&p, DEV_KBM, slurp("profiles/kbm/Desktop.ini")) == 0);
    map_kbm(&p, RAW_UP | RAW_LEFT, 128, 128, &k); CHECK(k.keys[0] == 0x52 && k.keys[1] == 0x50);
    map_kbm(&p, RAW_TRIANGLE, 128, 128, &k); CHECK(k.mods == 0x09 && k.keys[0] == 0x12); /* Win+Ctrl+O */
    map_kbm(&p, RAW_START, 255, 128, &k); CHECK(k.mods == 0x08 && k.move_x == 100);
    map_kbm(&p, RAW_VOLUP, 128, 128, &k); CHECK(k.consumer == 0xE9);
    CHECK(p.sens_x == 80 && p.sens_y == 80);

    CHECK(profile_parse(&p, DEV_KBM, slurp("profiles/kbm/Default.ini")) == 0);
    map_kbm(&p, RAW_DOWN | RAW_RIGHT, 128, 128, &k); CHECK(k.keys[0] == 0x21); /* 4 */

    /* the author's gamepad example */
    CHECK(profile_parse(&p, DEV_X360,
        "[XBOX]\n# c\nL=LB\nR=RB\nPS=SHARE\nSTART=OPTIONS\nUP=UP\nLEFT=LEFT\nRIGHT=RIGHT\n"
        "DOWN=DOWN\nY=TRIANGLE\nX=SQUARE\nA=CROSS\nB=CIRCLE\nLS=VOLUME-UP\nRS=VOLUME-DOWN\n"
        "[SETTINGS]\nSWAP-STICKS=0\nSWAP-TRIGGERS=0\n") == 0);
    map_gamepad(&p, RAW_HOME | RAW_VOLUP | RAW_SQUARE | RAW_L, 128, 128, &s);
    CHECK(s.buttons == (GPB(GP_BACK) | GPB(GP_LS) | GPB(GP_X) | GPB(GP_LB)));

    for (dev = 0; dev < DEV_COUNT; dev++) {
        if (dev == DEV_KBM) continue;
        static const char *f[] = {"dualsense", "ds4", "xbox360", "xboxone", "dinput", "kbm", "ds3"};
        static const char *nm[] = {"Default", "Bumpers", "RightStick"};
        int i;
        for (i = 0; i < 3; i++) {
            snprintf(path, sizeof path, "profiles/%s/%s.ini", f[dev], nm[i]);
            CHECK(profile_parse(&p, dev, slurp(path)) == 0);
            map_gamepad(&p, RAW_L | RAW_TRIANGLE, 128, 128, &s);
            if (i == 0) CHECK(s.buttons == (GPB(GP_LT) | GPB(GP_Y)));
            if (i == 1) CHECK(s.buttons == (GPB(GP_LB) | GPB(GP_Y)));
            if (i == 2) CHECK(s.buttons == GPB(GP_B) && s.ry == -127);
        }
        CHECK(profile_parse(&p, dev, profile_default_text(dev)) == 0);
    }
    CHECK(profile_parse(&p, DEV_KBM, profile_default_text(DEV_KBM)) == 0);
    CHECK(profile_parse(&p, DEV_KBM, "A=BOGUS\nnonsense\n") == 2);
    CHECK(profile_parse(&p, DEV_KBM, "L=F12\nR==\nUP=NUMPAD-PLUS\n") == 0);

    /* reports */
    profile_parse(&p, DEV_X360, profile_default_text(DEV_X360));
    map_gamepad(&p, RAW_UP | RAW_RIGHT | RAW_CROSS, 128, 0, &s);
    CHECK(s.ly == -127);
    CHECK(report_x360(&s, r) == 20 && r[1] == 0x14 && r[2] == 0x09 && r[3] == 0x10 && r[9] == 0x7F);
    CHECK(report_ds4(&s, 1, 0, r) == 64 && r[5] == (0x20 | 1) && r[2] == 1 && r[7] == 4);
    CHECK(report_dualsense(&s, 1, 0, r) == 64 && r[8] == (0x20 | 1));
    CHECK(report_dinput(&s, r) == 7 && r[4] == 1 && r[5] == 0x02);

    {
        uint8_t o[64] = {5, 0x07};
        uint32_t c = 0;
        o[6] = 1; o[7] = 2; o[8] = 3;
        CHECK(parse_lightbar(DEV_DS4, o, 32, &c) && c == 0x010203);
        memset(o, 0, sizeof o); o[0] = 2; o[2] = 0x04; o[45] = 9;
        CHECK(parse_lightbar(DEV_DUALSENSE, o, 48, &c) && c == 0x090000);
        CHECK(!parse_lightbar(DEV_X360, o, 48, &c));
    }

    /* START / SELECT / PS handling */
    {
        struct control c = {0};
        uint32_t out;
        control_step(&c, 0, 0, &out);
        CHECK(control_step(&c, RAW_SELECT, 10, &out) == CTL_NONE);
        CHECK(control_step(&c, 0, 20, &out) == CTL_SCREEN);
        control_step(&c, RAW_START, 100, &out); CHECK(!out);
        control_step(&c, 0, 200, &out); CHECK(out == RAW_START);        /* tap */
        control_step(&c, 0, 300, &out); CHECK(!out);
        control_step(&c, RAW_START, 400, &out);
        CHECK(control_step(&c, RAW_START | RAW_UP, 450, &out) == CTL_PROFILE_PREV && !out);
        control_step(&c, RAW_UP, 500, &out); CHECK(!out);
        control_step(&c, 0, 510, &out); CHECK(!out);
        control_step(&c, RAW_START, 600, &out);
        CHECK(control_step(&c, RAW_START | RAW_DOWN, 650, &out) == CTL_PROFILE_NEXT);
        control_step(&c, 0, 700, &out);
        control_step(&c, RAW_START, 1000, &out);
        control_step(&c, RAW_START, 1500, &out); CHECK(out == RAW_START); /* held */
        control_step(&c, 0, 1600, &out); CHECK(!out);
        /* PS alone */
        control_step(&c, RAW_HOME, 2000, &out); CHECK(!out);
        control_step(&c, RAW_HOME, 2101, &out); CHECK(out == RAW_HOME);
        control_step(&c, 0, 2200, &out); CHECK(!out);
        control_step(&c, RAW_HOME, 2300, &out);
        control_step(&c, 0, 2350, &out); CHECK(out == RAW_HOME);
        control_step(&c, 0, 2500, &out); CHECK(!out);
        /* START + PS, in either order */
        control_step(&c, RAW_START, 3000, &out);
        control_step(&c, RAW_START | RAW_HOME, 3020, &out); CHECK(out == RAW_STARTHOME);
        control_step(&c, RAW_HOME, 3200, &out); CHECK(!out);
        control_step(&c, 0, 3300, &out); CHECK(!out);
        control_step(&c, RAW_HOME, 3400, &out);
        control_step(&c, RAW_HOME | RAW_START, 3420, &out); CHECK(out == RAW_STARTHOME);
        control_step(&c, 0, 3430, &out); CHECK(out == RAW_STARTHOME);   /* pulse */
        control_step(&c, 0, 3600, &out); CHECK(!out);
        /* SELECT + PS leaves, in either order, without sending PS */
        control_step(&c, RAW_SELECT, 4000, &out);
        CHECK(control_step(&c, RAW_SELECT | RAW_HOME, 4050, &out) == CTL_LEAVE && !out);
        CHECK(control_step(&c, 0, 4100, &out) == CTL_NONE && !out);
        control_step(&c, RAW_HOME, 5000, &out);
        CHECK(control_step(&c, RAW_SELECT | RAW_HOME, 5050, &out) == CTL_LEAVE && !out);
        control_step(&c, 0, 5100, &out); CHECK(!out);
    }

    /* volume - = left stick button, volume + = right stick button */
    {
        static const char *f[] = {"dualsense", "ds4", "xbox360", "xboxone", "dinput", "kbm", "ds3"};
        static const char *nm[] = {"Default", "Bumpers", "RightStick"};
        char path2[256];
        int d, i;
        for (d = 0; d < DEV_COUNT; d++)
            for (i = 0; i < 4 && d != DEV_KBM; i++) {
                if (i < 3) snprintf(path2, sizeof path2, "profiles/%s/%s.ini", f[d], nm[i]);
                CHECK(profile_parse(&p, d, i < 3 ? slurp(path2) : profile_default_text(d)) == 0);
                map_gamepad(&p, RAW_VOLDOWN, 128, 128, &s); CHECK(s.buttons == GPB(GP_LS));
                map_gamepad(&p, RAW_VOLUP, 128, 128, &s); CHECK(s.buttons == GPB(GP_RS));
            }
    }

    /* brightness button */
    {
        struct bright_gate g = {0, 0};
        CHECK(bright_step(&g, RAW_SCREEN | RAW_L, 0, 1) == RAW_L);   /* screen on */
        CHECK(bright_step(&g, RAW_SCREEN, 1, 1) == 0);    /* held since screen was on */
        bright_step(&g, 0, 1, 1);
        CHECK(bright_step(&g, RAW_SCREEN, 1, 1) == RAW_SCREEN);
        CHECK(bright_step(&g, RAW_SCREEN, 1, 1) == RAW_SCREEN);
        CHECK(bright_step(&g, RAW_SCREEN, 0, 1) == 0);    /* screen came on */
        bright_step(&g, 0, 1, 0);
        CHECK(bright_step(&g, RAW_SCREEN, 1, 0) == 0);    /* not bound */
        CHECK(profile_parse(&p, DEV_DS4, "") == 0);
        map_gamepad(&p, RAW_SCREEN, 128, 128, &s); CHECK(s.buttons == GPB(GP_TOUCHPAD));
        CHECK(profile_parse(&p, DEV_X360, slurp("profiles/xbox360/Default.ini")) == 0);
        map_gamepad(&p, RAW_SCREEN, 128, 128, &s); CHECK(s.buttons == GPB(GP_GUIDE));
        CHECK(profile_parse(&p, DEV_X360, "BRIGHTNESS=NONE\n") == 0 && !p.b[PK_SCREEN].n);
        CHECK(profile_parse(&p, DEV_KBM, slurp("profiles/kbm/FPS.ini")) == 0);
        map_kbm(&p, RAW_SCREEN, 128, 128, &k); CHECK(k.mbuttons == 4);
        CHECK(profile_parse(&p, DEV_KBM, "BRIGHTNESS=F5\n") == 0);
        map_kbm(&p, RAW_SCREEN, 128, 128, &k); CHECK(k.keys[0] == 0x3E);
    }

    /* DualShock 3 */
    {
        const struct dev_info *d = usbdesc_get(DEV_DS3);
        uint8_t set[8] = {0x01, 0x00, 1, 2, 3, 4, 5, 6};
        CHECK(d->vid == 0x054C && d->pid == 0x0268 && d->ifs[0].report_len == 148);
        CHECK(profile_parse(&p, DEV_DS3, slurp("profiles/ds3/Default.ini")) == 0);
        map_gamepad(&p, RAW_STARTHOME, 128, 128, &s);
        CHECK(report_ds3(&s, r) == 49 && r[0] == 1 && r[4] == 1 && r[6] == 128);
        map_gamepad(&p, RAW_UP | RAW_CROSS | RAW_L, 128, 128, &s);
        report_ds3(&s, r);
        CHECK(r[2] == 0x10 && r[3] == 0x41 && r[14] == 255 && r[24] == 255 && r[18] == 255);
        CHECK(usbdesc_request(DEV_DS3, 0xA1, 1, 0x0101, 0, 64, e) == 49 && e[0] == 1);
        CHECK(usbdesc_request(DEV_DS3, 0xA1, 1, 0x0301, 0, 64, e) == 64 && e[1] == 1 && e[3] == 1);
        CHECK(usbdesc_accepts(DEV_DS3, 0x21, 0x09, 4) && usbdesc_accepts(DEV_DS3, 0x21, 0x0A, 0));
        CHECK(!usbdesc_accepts(DEV_DS3, 0x21, 0x09, 64) && !usbdesc_accepts(DEV_DS4, 0x21, 0x09, 4));
        usbdesc_set(DEV_DS3, 0x03F5, set, 8);
        CHECK(usbdesc_request(DEV_DS3, 0xA1, 1, 0x03F2, 0, 64, e) == 64 && e[0] == 0xF2 &&
              !memcmp(e + 11, set + 2, 6));
        CHECK(usbdesc_request(DEV_DS3, 0xA1, 1, 0x03F5, 0, 64, e) == 64 && !memcmp(e + 2, set + 2, 6));
        CHECK(usbdesc_request(DEV_DS3, 0xA1, 1, 0x0333, 0, 64, e) == -1);
    }

    /* Setup.ini */
    CHECK(setup_deadzone("") == DEADZONE_DEFAULT && setup_deadzone(slurp("Setup.ini")) == 25);
    CHECK(setup_deadzone("\xEF\xBB\xBF[STICK]\r\n deadzone = 40 %\r\n") == 40);
    CHECK(setup_deadzone("Deadzone=0") == 0 && setup_deadzone("Deadzone=999999999999") == 100);
    CHECK(setup_deadzone("Deadzone=abc\n#Deadzone=7\nDeadzone=-5\nDeadzone=\n") == DEADZONE_DEFAULT);
    CHECK(profile_parse(&p, DEV_X360, "") == 0);
    mapping_set_deadzone(0);
    map_gamepad(&p, 0, 129, 128, &s); CHECK(s.lx == 1 && s.ly == 0);
    mapping_set_deadzone(50);
    map_gamepad(&p, 0, 128 + 55, 128, &s); CHECK(s.lx == 0);
    map_gamepad(&p, 0, 128 + 56, 128, &s); CHECK(s.lx == 2);
    map_gamepad(&p, 0, 255, 0, &s); CHECK(s.lx == 127 && s.ly == -127);
    mapping_set_deadzone(100);
    map_gamepad(&p, 0, 255, 0, &s); CHECK(s.lx == 0 && s.ly == 0);
    mapping_set_deadzone(DEADZONE_DEFAULT);

    /* START+PS binding */
    CHECK(profile_parse(&p, DEV_DS4, "L=LT\n") == 0);
    map_gamepad(&p, RAW_STARTHOME, 128, 128, &s); CHECK(s.buttons == GPB(GP_GUIDE));
    CHECK(profile_parse(&p, DEV_X360, "START+PS = TOUCHPAD\n") == 0);
    map_gamepad(&p, RAW_STARTHOME, 128, 128, &s); CHECK(s.buttons == GPB(GP_TOUCHPAD));
    CHECK(profile_parse(&p, DEV_X360, slurp("profiles/xbox360/Default.ini")) == 0);
    map_gamepad(&p, RAW_STARTHOME, 128, 128, &s); CHECK(s.buttons == GPB(GP_GUIDE));
    CHECK(profile_parse(&p, DEV_KBM, "START+PS=WIN\n") == 0);
    map_kbm(&p, RAW_STARTHOME, 128, 128, &k); CHECK(k.mods == 0x08);
    CHECK(usbdesc_get(DEV_X360)->vid == 0x045E && usbdesc_get(DEV_XONE)->pid == 0x028E);
    CHECK(usbdesc_get(DEV_DS4)->vid == 0x054C && usbdesc_get(DEV_KBM)->pid == 0x1D51);

    /* descriptors: declared report sizes must match what is sent */
    for (dev = 0; dev < DEV_COUNT; dev++) {
        const struct dev_info *d = usbdesc_get(dev);
        int i, eps = 0;
        for (i = 0; i < d->num_if; i++) {
            const struct if_info *f = &d->ifs[i];
            eps += f->num_ep;
            if (!f->report) continue;
            CHECK(f->report_len <= 512);
            CHECK(f->extra[7] + 256 * f->extra[8] == f->report_len);
            n = usbdesc_request(dev, 0x81, 6, 0x2200, i, 4096, e);
            CHECK(n == f->report_len);
            hid_sizes(e, n, bits);
            if (dev == DEV_DS4) CHECK(bits[0][1] == 63 * 8 && bits[1][5] == 31 * 8);
            if (dev == DEV_DUALSENSE) CHECK(bits[0][1] == 63 * 8 && bits[1][2] == 47 * 8);
            if (dev == DEV_DINPUT) CHECK(bits[0][0] == 7 * 8);
            if (dev == DEV_KBM && i == 0) CHECK(bits[0][0] == 8 * 8);
            if (dev == DEV_KBM && i == 1) CHECK(bits[0][1] == 4 * 8 && bits[0][2] == 2 * 8);
            if (dev == DEV_DS4 || dev == DEV_DUALSENSE) {
                int id;
                for (id = 0; id < 256; id++)
                    if (bits[2][id]) {
                        int got = usbdesc_request(dev, 0xA1, 1, 0x300 | id, i, 4096, e);
                        CHECK(got == bits[2][id] / 8 + 1 && e[0] == id);
                    }
            }
        }
        CHECK(eps == d->num_ep);
    }
    CHECK(usbdesc_request(DEV_X360, 0x80, 6, 0x03EE, 0, 255, e) == 18);
    CHECK(usbdesc_request(DEV_X360, 0xC0, 0x20, 0, 4, 40, e) == 40 && !memcmp(e + 18, "XUSB10", 6));
    CHECK(usbdesc_request(DEV_DS4, 0x80, 6, 0x03EE, 0, 255, e) == -1);
    CHECK(usbdesc_request(DEV_KBM, 0x21, 0x0A, 0, 0, 0, e) == -1);

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
