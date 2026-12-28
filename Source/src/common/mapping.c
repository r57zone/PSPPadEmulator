/* Profile (.ini) parser and input mapping. */
#include <stdlib.h>
#include <string.h>
#include "mapping.h"

struct name_val { const char *name; int val; };

/* Left side of "KEY=VALUE": the physical PSP input. Xbox names are accepted
 * as aliases (A = Cross, B = Circle, X = Square, Y = Triangle). */
static const struct name_val pkeys[] = {
    {"UP", PK_UP}, {"DOWN", PK_DOWN}, {"LEFT", PK_LEFT}, {"RIGHT", PK_RIGHT},
    {"TRIANGLE", PK_TRIANGLE}, {"Y", PK_TRIANGLE}, {"TRIANGLE-Y", PK_TRIANGLE},
    {"CIRCLE", PK_CIRCLE}, {"B", PK_CIRCLE}, {"CIRCLE-B", PK_CIRCLE},
    {"CROSS", PK_CROSS}, {"A", PK_CROSS}, {"CROSS-A", PK_CROSS},
    {"SQUARE", PK_SQUARE}, {"X", PK_SQUARE}, {"SQUARE-X", PK_SQUARE},
    {"L", PK_L}, {"L1", PK_L}, {"LB", PK_L}, {"L1-LB", PK_L},
    {"R", PK_R}, {"R1", PK_R}, {"RB", PK_R}, {"R1-RB", PK_R},
    {"START", PK_START}, {"PS", PK_HOME}, {"HOME", PK_HOME}, {"NOTE", PK_NOTE},
    {"BRIGHTNESS", PK_SCREEN}, {"SCREEN", PK_SCREEN},
    {"START+PS", PK_STARTHOME}, {"START+HOME", PK_STARTHOME},
    {"PS+START", PK_STARTHOME}, {"HOME+START", PK_STARTHOME},
    {"VOLUME-UP", PK_VOLUP}, {"VOLUME-DOWN", PK_VOLDOWN},
    {"UP-LEFT", PK_UPLEFT}, {"UP-RIGHT", PK_UPRIGHT},
    {"DOWN-LEFT", PK_DOWNLEFT}, {"DOWN-RIGHT", PK_DOWNRIGHT},
    {"LS-UP", PK_LS_UP}, {"LS-DOWN", PK_LS_DOWN}, {"LS-LEFT", PK_LS_LEFT}, {"LS-RIGHT", PK_LS_RIGHT},
    {0, 0}
};

static const struct name_val pad_values[] = {
    {"UP", GP_UP}, {"DOWN", GP_DOWN}, {"LEFT", GP_LEFT}, {"RIGHT", GP_RIGHT},
    {"A", GP_A}, {"CROSS", GP_A}, {"B", GP_B}, {"CIRCLE", GP_B},
    {"X", GP_X}, {"SQUARE", GP_X}, {"Y", GP_Y}, {"TRIANGLE", GP_Y},
    {"LB", GP_LB}, {"L1", GP_LB}, {"L", GP_LB}, {"RB", GP_RB}, {"R1", GP_RB}, {"R", GP_RB},
    {"LT", GP_LT}, {"L2", GP_LT}, {"ZL", GP_LT}, {"RT", GP_RT}, {"R2", GP_RT}, {"ZR", GP_RT},
    {"LS", GP_LS}, {"L3", GP_LS}, {"RS", GP_RS}, {"R3", GP_RS},
    {"BACK", GP_BACK}, {"SHARE", GP_BACK}, {"CREATE", GP_BACK}, {"MINUS", GP_BACK},
    {"START", GP_START}, {"OPTIONS", GP_START}, {"PLUS", GP_START},
    {"PS", GP_GUIDE}, {"XBOX", GP_GUIDE}, {"GUIDE", GP_GUIDE}, {"HOME", GP_GUIDE}, {"TOUCHPAD", GP_TOUCHPAD},
    {"LS-UP", GP_LS_UP}, {"LS-DOWN", GP_LS_DOWN}, {"LS-LEFT", GP_LS_LEFT}, {"LS-RIGHT", GP_LS_RIGHT},
    {"RS-UP", GP_RS_UP}, {"RS-DOWN", GP_RS_DOWN}, {"RS-LEFT", GP_RS_LEFT}, {"RS-RIGHT", GP_RS_RIGHT},
    {0, 0}
};

/* HID keyboard usages for named keys. */
static const struct name_val key_values[] = {
    {"ENTER", 0x28}, {"ESCAPE", 0x29}, {"BACKSPACE", 0x2A}, {"TAB", 0x2B}, {"SPACE", 0x2C},
    {"-", 0x2D}, {"=", 0x2E}, {"[", 0x2F}, {"]", 0x30}, {"\\", 0x31}, {";", 0x33},
    {"APOSTROPHE", 0x34}, {"~", 0x35}, {"<", 0x36}, {">", 0x37}, {"?", 0x38},
    {"CAPS-LOCK", 0x39}, {"PRINTSCREEN", 0x46}, {"SCROLL-LOCK", 0x47}, {"PAUSE", 0x48},
    {"INSERT", 0x49}, {"HOME", 0x4A}, {"PAGE-UP", 0x4B}, {"DELETE", 0x4C}, {"END", 0x4D},
    {"PAGE-DOWN", 0x4E}, {"RIGHT", 0x4F}, {"LEFT", 0x50}, {"DOWN", 0x51}, {"UP", 0x52},
    {"NUM-LOCK", 0x53}, {"NUMPAD-DIVIDE", 0x54}, {"NUMPAD-MULTIPLY", 0x55},
    {"NUMPAD-MINUS", 0x56}, {"NUMPAD-PLUS", 0x57}, {"NUMPAD-ENTER", 0x58},
    {"NUMPAD1", 0x59}, {"NUMPAD2", 0x5A}, {"NUMPAD3", 0x5B}, {"NUMPAD4", 0x5C},
    {"NUMPAD5", 0x5D}, {"NUMPAD6", 0x5E}, {"NUMPAD7", 0x5F}, {"NUMPAD8", 0x60},
    {"NUMPAD9", 0x61}, {"NUMPAD0", 0x62}, {"NUMPAD-DEL", 0x63},
    {0, 0}
};

/* Modifier bits: LCtrl, LShift, LAlt, LWin, RCtrl, RShift, RAlt. */
static const struct name_val mod_values[] = {
    {"CTRL", 0x01}, {"LCTRL", 0x01}, {"SHIFT", 0x02}, {"LSHIFT", 0x02},
    {"ALT", 0x04}, {"LALT", 0x04}, {"WIN", 0x08},
    {"RCTRL", 0x10}, {"RSHIFT", 0x20}, {"RALT", 0x40}, {0, 0}
};

static const struct name_val consumer_values[] = {
    {"VOLUME-UP", 0xE9}, {"VOLUME-DOWN", 0xEA}, {"VOLUME-MUTE", 0xE2},
    {"MEDIA-NEXT-TRACK", 0xB5}, {"MEDIA-PREV-TRACK", 0xB6}, {"MEDIA-STOP", 0xB7},
    {"MEDIA-PLAY-PAUSE", 0xCD}, {"BROWSER-BACK", 0x224}, {"BROWSER-FORWARD", 0x225},
    {"BROWSER-REFRESH", 0x227}, {"BROWSER-STOP", 0x226}, {"BROWSER-SEARCH", 0x221},
    {"BROWSER-FAVORITES", 0x22A}, {"BROWSER-HOME", 0x223}, {0, 0}
};

/* Actions that are shorthand for a key combination. */
static const struct { const char *name, *expand; } macros[] = {
    {"HIDE-APPS", "WIN+D"}, {"SWITCH-APP", "WIN+TAB"}, {"CLOSE-APP", "ALT+F4"},
    {"DISPLAY-KEYBOARD", "WIN+CTRL+O"}, {"GAMEBAR", "WIN+G"},
    {"GAMEBAR-SCREENSHOT", "WIN+ALT+PRINTSCREEN"}, {"GAMEBAR-RECORD", "WIN+ALT+R"},
    {"FULLSCREEN", "ALT+ENTER"}, {"FULLSCREEN-PLUS", "ALT+ENTER+F"},
    {"CHANGE-LANGUAGE", "WIN+SPACE"}, {"CUT", "CTRL+X"}, {"COPY", "CTRL+C"},
    {"PASTE", "CTRL+V"}, {0, 0}
};

static int lookup(const struct name_val *t, const char *s)
{
    for (; t->name; t++)
        if (!strcmp(t->name, s)) return t->val;
    return -1;
}

static void add_atom(struct binding *b, int type, int code)
{
    if (b->n < MAX_ATOMS) {
        b->a[b->n].type = (uint8_t)type;
        b->a[b->n].code = (uint16_t)code;
        b->n++;
    }
}

static int parse_value(struct binding *b, int kbm, const char *value);

static int parse_atom(struct binding *b, int kbm, const char *s)
{
    int v, i;
    if (!*s) return -1;
    if (!strcmp(s, "NONE")) return 0;
    if (!kbm) {
        v = lookup(pad_values, s);
        if (v < 0) return -1;
        add_atom(b, AT_PAD, v);
        return 0;
    }
    for (i = 0; macros[i].name; i++)
        if (!strcmp(macros[i].name, s)) return parse_value(b, kbm, macros[i].expand);
    if (!strcmp(s, "MOUSE-LEFT"))   { add_atom(b, AT_MBTN, 1); return 0; }
    if (!strcmp(s, "MOUSE-RIGHT"))  { add_atom(b, AT_MBTN, 2); return 0; }
    if (!strcmp(s, "MOUSE-MIDDLE")) { add_atom(b, AT_MBTN, 4); return 0; }
    if (!strcmp(s, "MOUSE-WHEEL-UP"))   { add_atom(b, AT_WHEEL, 0); return 0; }
    if (!strcmp(s, "MOUSE-WHEEL-DOWN")) { add_atom(b, AT_WHEEL, 1); return 0; }
    if (!strcmp(s, "MOUSE-MOVE-UP"))    { add_atom(b, AT_MOVE, 0); return 0; }
    if (!strcmp(s, "MOUSE-MOVE-DOWN"))  { add_atom(b, AT_MOVE, 1); return 0; }
    if (!strcmp(s, "MOUSE-MOVE-LEFT"))  { add_atom(b, AT_MOVE, 2); return 0; }
    if (!strcmp(s, "MOUSE-MOVE-RIGHT")) { add_atom(b, AT_MOVE, 3); return 0; }
    if ((v = lookup(consumer_values, s)) >= 0) { add_atom(b, AT_CONSUMER, v); return 0; }
    if ((v = lookup(mod_values, s)) >= 0) { add_atom(b, AT_MOD, v); return 0; }
    if ((v = lookup(key_values, s)) >= 0) { add_atom(b, AT_KEY, v); return 0; }
    if (!s[1]) {
        if (s[0] >= 'A' && s[0] <= 'Z') { add_atom(b, AT_KEY, 0x04 + s[0] - 'A'); return 0; }
        if (s[0] >= '1' && s[0] <= '9') { add_atom(b, AT_KEY, 0x1E + s[0] - '1'); return 0; }
        if (s[0] == '0') { add_atom(b, AT_KEY, 0x27); return 0; }
    }
    if (s[0] == 'F' && s[1]) {
        v = atoi(s + 1);
        if (v >= 1 && v <= 12) { add_atom(b, AT_KEY, 0x3A + v - 1); return 0; }
    }
    return -1;
}

/* "X+Y+B" style combinations. */
static int parse_value(struct binding *b, int kbm, const char *value)
{
    char part[48];
    int bad = 0;
    for (;;) {
        const char *plus = strchr(value, '+');
        size_t len = plus ? (size_t)(plus - value) : strlen(value);
        if (len >= sizeof part) return -1;
        memcpy(part, value, len);
        part[len] = 0;
        if (parse_atom(b, kbm, part) < 0) bad = -1;
        if (!plus) return bad;
        value = plus + 1;
    }
}

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int parse_line(struct profile *p, enum device dev, char *key, char *val)
{
    int kbm = dev == DEV_KBM, k;
    if (!strcmp(key, "SWAP-STICKS")) { p->swap_sticks = atoi(val) != 0; return 0; }
    if (!strcmp(key, "SWAP-TRIGGERS")) { p->swap_triggers = atoi(val) != 0; return 0; }
    if (!strcmp(key, "SENSITIVITYX")) { p->sens_x = clamp(atoi(val), 1, 300); return 0; }
    if (!strcmp(key, "SENSITIVITYY")) { p->sens_y = clamp(atoi(val), 1, 300); return 0; }
    if (!strcmp(key, "DPAD-MODE")) { p->dpad_simple = !strcmp(val, "SIMPLE"); return 0; }
    if (!strcmp(key, "LS-MODE")) {
        static const struct name_val m[] = {
            {"STICK", LS_STICK}, {"WASD", LS_WASD}, {"ARROWS", LS_ARROWS},
            {"NUMPAD-ARROWS", LS_NUMPAD}, {"CUSTOM-BUTTONS", LS_CUSTOM},
            {"MOUSE-LOOK", LS_MOUSE}, {"MOUSE-WHEEL", LS_WHEEL}, {0, 0}};
        int v = lookup(m, val);
        if (v < 0) return -1;
        p->ls_mode = v;
        return 0;
    }
    /* Gamepad files may write "LS=VOLUME-UP": the PSP has no stick click, so
     * this means "the volume button presses that stick". */
    if (!kbm && (!strcmp(val, "VOLUME-UP") || !strcmp(val, "VOLUME-DOWN"))) {
        int gp = lookup(pad_values, key);
        if (gp < 0) return -1;
        k = !strcmp(val, "VOLUME-UP") ? PK_VOLUP : PK_VOLDOWN;
        p->b[k].n = 0;
        add_atom(&p->b[k], AT_PAD, gp);
        return 0;
    }
    k = lookup(pkeys, key);
    if (k < 0) return -1;
    p->b[k].n = 0;
    return parse_value(&p->b[k], kbm, val);
}

int profile_parse(struct profile *p, enum device dev, const char *text)
{
    int bad = 0;
    memset(p, 0, sizeof *p);
    p->sens_x = p->sens_y = 100;
    p->ls_mode = dev == DEV_KBM ? LS_WASD : LS_STICK;
    if (dev == DEV_KBM) {       /* volume keys work unless a profile says otherwise */
        add_atom(&p->b[PK_VOLUP], AT_CONSUMER, 0xE9);
        add_atom(&p->b[PK_VOLDOWN], AT_CONSUMER, 0xEA);
        add_atom(&p->b[PK_SCREEN], AT_MBTN, 4);                 /* middle click */
    } else {
        add_atom(&p->b[PK_SCREEN], AT_PAD,
                 dev == DEV_DS4 || dev == DEV_DUALSENSE ? GP_TOUCHPAD : GP_GUIDE);
        add_atom(&p->b[PK_STARTHOME], AT_PAD, GP_GUIDE);
    }
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    while (*text) {
        char line[128], *eq, *s, *d;
        size_t len = strcspn(text, "\n");
        size_t n = len < sizeof line - 1 ? len : sizeof line - 1;
        memcpy(line, text, n);
        line[n] = 0;
        text += len + (text[len] == '\n');
        for (s = d = line; *s; s++) {   /* drop whitespace, upper-case */
            if (*s == ' ' || *s == '\t' || *s == '\r') continue;
            *d++ = (*s >= 'a' && *s <= 'z') ? *s - 32 : *s;
        }
        *d = 0;
        if (!line[0] || line[0] == '#') continue;
        if (line[0] == '[' && !strchr(line, '=')) continue;     /* section */
        eq = strchr(line, '=');
        if (!eq) { bad++; continue; }
        /* the key "=" itself as a value ("L=="): split at the first '=' */
        *eq = 0;
        if (parse_line(p, dev, line, eq + 1) < 0) bad++;
    }
    return bad;
}

/* ------------------------------------------------------------------ */

static const uint32_t raw_of[PK_SCREEN + 1] = {
    RAW_UP, RAW_DOWN, RAW_LEFT, RAW_RIGHT, RAW_TRIANGLE, RAW_CIRCLE, RAW_CROSS, RAW_SQUARE,
    RAW_L, RAW_R, RAW_START, RAW_HOME, RAW_VOLUP, RAW_VOLDOWN, RAW_NOTE, RAW_STARTHOME, RAW_SCREEN
};

/* Analog nub 0..255 -> -127..127 with dead zone; the nub rarely reaches the
 * full range, so the outer part is stretched. */
#define NUB_FULL 110

static int deadzone = DEADZONE_DEFAULT;      /* percent of the nub's travel */

void mapping_set_deadzone(int percent)
{
    deadzone = percent < 0 ? 0 : percent > 100 ? 100 : percent;
}

int setup_deadzone(const char *text)
{
    static const char key[] = "DEADZONE=";
    int result = DEADZONE_DEFAULT;
    if (!strncmp(text, "\xEF\xBB\xBF", 3)) text += 3;
    while (*text) {
        char line[32];
        int n = 0, i, v = 0;
        for (; *text && *text != '\n'; text++) {      /* no blanks, upper case */
            char c = *text;
            if (c == ' ' || c == '\t' || c == '\r' || n >= (int)sizeof line - 1) continue;
            line[n++] = c >= 'a' && c <= 'z' ? c - 32 : c;
        }
        if (*text) text++;
        line[n] = 0;
        if (strncmp(line, key, sizeof key - 1)) continue;
        for (i = sizeof key - 1; line[i] >= '0' && line[i] <= '9'; i++)
            if (v <= 100) v = v * 10 + line[i] - '0';
        if (i > (int)sizeof key - 1 && (!line[i] || !strcmp(line + i, "%")))
            result = v > 100 ? 100 : v;
    }
    return result;
}

static int axis(int v)
{
    const int full = NUB_FULL, dead = deadzone * NUB_FULL / 100;
    int d = v - 128, m = d < 0 ? -d : d;
    if (m <= dead || dead >= full) return 0;
    m = (m - dead) * 127 / (full - dead);
    if (m > 127) m = 127;
    return d < 0 ? -m : m;
}

/* Which bindings are active for this input. */
static uint32_t active_keys(const struct profile *p, uint32_t raw)
{
    static const struct { int k, v, h; } diag[] = {
        {PK_UPLEFT, PK_UP, PK_LEFT}, {PK_UPRIGHT, PK_UP, PK_RIGHT},
        {PK_DOWNLEFT, PK_DOWN, PK_LEFT}, {PK_DOWNRIGHT, PK_DOWN, PK_RIGHT}};
    uint32_t act = 0;
    int i;
    for (i = 0; i <= PK_SCREEN; i++)
        if (raw & raw_of[i]) act |= 1u << i;
    if (!p->dpad_simple)
        for (i = 0; i < 4; i++) {
            uint32_t both = (1u << diag[i].v) | (1u << diag[i].h);
            if ((act & both) == both && p->b[diag[i].k].n)
                act = (act & ~both) | (1u << diag[i].k);
        }
    return act;
}

void map_gamepad(const struct profile *p, uint32_t raw, int ax, int ay, struct pad_state *out)
{
    uint32_t act = active_keys(p, raw), gp = 0;
    int i, j, x = axis(ax), y = axis(ay);
    memset(out, 0, sizeof *out);
    if (p->swap_sticks) { out->rx = x; out->ry = y; }
    else { out->lx = x; out->ly = y; }
    for (i = 0; i < PK_COUNT; i++)
        if (act & (1u << i))
            for (j = 0; j < p->b[i].n; j++)
                if (p->b[i].a[j].type == AT_PAD) gp |= GPB(p->b[i].a[j].code);
    if (p->swap_triggers) {             /* bumpers <-> triggers */
        uint32_t s = gp & ~(GPB(GP_LB) | GPB(GP_RB) | GPB(GP_LT) | GPB(GP_RT));
        if (gp & GPB(GP_LB)) s |= GPB(GP_LT);
        if (gp & GPB(GP_LT)) s |= GPB(GP_LB);
        if (gp & GPB(GP_RB)) s |= GPB(GP_RT);
        if (gp & GPB(GP_RT)) s |= GPB(GP_RB);
        gp = s;
    }
    if (gp & GPB(GP_LS_UP)) out->ly = -127;
    if (gp & GPB(GP_LS_DOWN)) out->ly = 127;
    if (gp & GPB(GP_LS_LEFT)) out->lx = -127;
    if (gp & GPB(GP_LS_RIGHT)) out->lx = 127;
    if (gp & GPB(GP_RS_UP)) out->ry = -127;
    if (gp & GPB(GP_RS_DOWN)) out->ry = 127;
    if (gp & GPB(GP_RS_LEFT)) out->rx = -127;
    if (gp & GPB(GP_RS_RIGHT)) out->rx = 127;
    out->buttons = gp & (GPB(GP_LS_UP) - 1);
}

static void add_key(struct kbm_state *o, int code)
{
    int i;
    for (i = 0; i < 6; i++) {
        if (o->keys[i] == code) return;
        if (!o->keys[i]) { o->keys[i] = (uint8_t)code; return; }
    }
}

void map_kbm(const struct profile *p, uint32_t raw, int ax, int ay, struct kbm_state *o)
{
    uint32_t act = active_keys(p, raw);
    int i, j, x = axis(ax), y = axis(ay);
    int up = y < -48, down = y > 48, left = x < -48, right = x > 48;
    memset(o, 0, sizeof *o);
    switch (p->ls_mode) {
    case LS_WASD:
    case LS_ARROWS:
    case LS_NUMPAD: {
        static const uint8_t k[3][4] = {
            {0x1A, 0x16, 0x04, 0x07}, {0x52, 0x51, 0x50, 0x4F}, {0x60, 0x5A, 0x5C, 0x5E}};
        const uint8_t *s = k[p->ls_mode - LS_WASD];
        if (up) add_key(o, s[0]);
        if (down) add_key(o, s[1]);
        if (left) add_key(o, s[2]);
        if (right) add_key(o, s[3]);
        break;
    }
    case LS_CUSTOM:
        if (up) act |= 1u << PK_LS_UP;
        if (down) act |= 1u << PK_LS_DOWN;
        if (left) act |= 1u << PK_LS_LEFT;
        if (right) act |= 1u << PK_LS_RIGHT;
        break;
    case LS_MOUSE:
        o->move_x = x * 100 / 127;
        o->move_y = y * 100 / 127;
        break;
    case LS_WHEEL:
        o->wheel = -y * 100 / 127;
        break;
    }
    for (i = 0; i < PK_COUNT; i++) {
        if (!(act & (1u << i))) continue;
        for (j = 0; j < p->b[i].n; j++) {
            int c = p->b[i].a[j].code;
            switch (p->b[i].a[j].type) {
            case AT_KEY: add_key(o, c); break;
            case AT_MOD: o->mods |= c; break;
            case AT_MBTN: o->mbuttons |= c; break;
            case AT_WHEEL: o->wheel = c ? -100 : 100; break;
            case AT_MOVE:
                if (c == 0) o->move_y = -100;
                if (c == 1) o->move_y = 100;
                if (c == 2) o->move_x = -100;
                if (c == 3) o->move_x = 100;
                break;
            case AT_CONSUMER: o->consumer = (uint16_t)c; break;
            }
        }
    }
}

const char *profile_default_text(enum device dev)
{
    if (dev == DEV_KBM)
        return "LS-MODE=WASD\nDPAD-MODE=ADVANCED\n"
               "UP=1\nUP-RIGHT=2\nRIGHT=3\nDOWN-RIGHT=4\nDOWN=5\nDOWN-LEFT=6\nLEFT=7\nUP-LEFT=8\n"
               "L=MOUSE-RIGHT\nR=MOUSE-LEFT\n"
               "TRIANGLE=MOUSE-MOVE-UP\nCROSS=MOUSE-MOVE-DOWN\nSQUARE=MOUSE-MOVE-LEFT\nCIRCLE=MOUSE-MOVE-RIGHT\n"
               "HOME=ESCAPE\nSTART=ENTER\nVOLUME-UP=VOLUME-UP\nVOLUME-DOWN=VOLUME-DOWN\n"
               "SensitivityX=100\nSensitivityY=100\n";
    return "L=LT\nR=RT\nUP=UP\nDOWN=DOWN\nLEFT=LEFT\nRIGHT=RIGHT\n"
           "TRIANGLE=TRIANGLE\nCIRCLE=CIRCLE\nCROSS=CROSS\nSQUARE=SQUARE\n"
           "HOME=BACK\nSTART=START\nSTART+PS=GUIDE\nLS=VOLUME-DOWN\nRS=VOLUME-UP\n";
}
