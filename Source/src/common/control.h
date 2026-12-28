/* SELECT / START / PS combinations while the emulator is running. */
#ifndef CONTROL_H
#define CONTROL_H
#include "pad.h"

enum ctl_event { CTL_NONE, CTL_SCREEN, CTL_PROFILE_PREV, CTL_PROFILE_NEXT, CTL_LEAVE };

struct held_key {               /* a key that is held back for a moment */
    unsigned at, pulse_until;
    int pending, pulsing;
};

struct control {
    int inited;
    uint32_t prev;
    int select_used;
    struct held_key start, home;
    int combo;                  /* START + PS is active */
    unsigned combo_until;
    uint32_t swallow;           /* keys ignored until released */
};

/* raw: current buttons, now_ms: time. *out gets the buttons to be mapped.
 * Returns one event. */
enum ctl_event control_step(struct control *c, uint32_t raw, unsigned now_ms, uint32_t *out);
/* The brightness button is an input only for a press that starts while the
 * screen is dark and the profile binds it. Otherwise it is removed from the
 * keys, so it only does what the system does with it. */
struct bright_gate { int was_down, active; };
uint32_t bright_step(struct bright_gate *g, uint32_t keys, int dark, int bound);
#endif
