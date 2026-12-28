/* Shared types: PSP input, profiles, emulated state. Portable C, no SDK. */
#ifndef PAD_H
#define PAD_H
#include <stdint.h>

/* Raw PSP button bits (same values as PSPSDK's PspCtrlButtons). */
#define RAW_SELECT   0x000001u
#define RAW_START    0x000008u
#define RAW_UP       0x000010u
#define RAW_RIGHT    0x000020u
#define RAW_DOWN     0x000040u
#define RAW_LEFT     0x000080u
#define RAW_L        0x000100u
#define RAW_R        0x000200u
#define RAW_TRIANGLE 0x001000u
#define RAW_CIRCLE   0x002000u
#define RAW_CROSS    0x004000u
#define RAW_SQUARE   0x008000u
#define RAW_HOME     0x010000u
#define RAW_VOLUP    0x100000u
#define RAW_VOLDOWN  0x200000u
#define RAW_SCREEN   0x400000u     /* brightness button */
#define RAW_NOTE     0x800000u
#define RAW_STARTHOME 0x40000000u  /* virtual: START + PS pressed together */

enum device { DEV_DUALSENSE, DEV_DS4, DEV_X360, DEV_XONE, DEV_DINPUT, DEV_KBM, DEV_DS3, DEV_COUNT };

/* Bindable PSP inputs. */
enum pkey {
    PK_UP, PK_DOWN, PK_LEFT, PK_RIGHT, PK_TRIANGLE, PK_CIRCLE, PK_CROSS, PK_SQUARE,
    PK_L, PK_R, PK_START, PK_HOME, PK_VOLUP, PK_VOLDOWN, PK_NOTE, PK_STARTHOME, PK_SCREEN,
    PK_UPLEFT, PK_UPRIGHT, PK_DOWNLEFT, PK_DOWNRIGHT,
    PK_LS_UP, PK_LS_DOWN, PK_LS_LEFT, PK_LS_RIGHT,
    PK_COUNT
};

/* Emulated gamepad controls. */
enum gp {
    GP_UP, GP_DOWN, GP_LEFT, GP_RIGHT, GP_A, GP_B, GP_X, GP_Y, GP_LB, GP_RB, GP_LT, GP_RT,
    GP_LS, GP_RS, GP_BACK, GP_START, GP_GUIDE, GP_TOUCHPAD,
    GP_LS_UP, GP_LS_DOWN, GP_LS_LEFT, GP_LS_RIGHT,
    GP_RS_UP, GP_RS_DOWN, GP_RS_LEFT, GP_RS_RIGHT, GP_COUNT
};
#define GPB(x) (1u << (x))

enum atom_type { AT_NONE, AT_PAD, AT_KEY, AT_MOD, AT_MBTN, AT_WHEEL, AT_MOVE, AT_CONSUMER };
#define MAX_ATOMS 6
struct atom { uint8_t type; uint16_t code; };
struct binding { uint8_t n; struct atom a[MAX_ATOMS]; };

enum ls_mode { LS_STICK, LS_WASD, LS_ARROWS, LS_NUMPAD, LS_CUSTOM, LS_MOUSE, LS_WHEEL };

struct profile {
    struct binding b[PK_COUNT];
    int ls_mode;
    int dpad_simple;          /* 1: ignore the diagonal bindings */
    int sens_x, sens_y;       /* 1..300, percent */
    int swap_sticks, swap_triggers;
};

struct pad_state {            /* emulated gamepad */
    uint32_t buttons;         /* GPB() bits, only GP_UP..GP_TOUCHPAD */
    int lx, ly, rx, ry;       /* -127..127, y positive = down */
};

struct kbm_state {
    uint8_t mods;
    uint8_t keys[6];
    uint8_t mbuttons;
    int move_x, move_y, wheel;    /* requested rate in percent, -100..100 */
    uint16_t consumer;
};
#endif
