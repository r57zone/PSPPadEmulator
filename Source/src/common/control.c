/*
 * SELECT              toggle the screen (acts on release)
 * START + D-pad U/D   previous / next profile
 * START + PS          its own binding (RAW_STARTHOME)
 * SELECT + PS         back to the menu
 *
 * START and PS are held back until it is clear that they are not part of a
 * combination: a short press is sent as a pulse on release, a longer one is
 * passed through as held (PS after 100 ms, START after 400 ms).
 */
#include <string.h>
#include "control.h"

#define START_HOLD_MS 400
#define HOME_HOLD_MS  100
#define PULSE_MS      60

static void drop(struct held_key *k) { k->pending = k->pulsing = 0; }

/* Returns bit if the key should currently be reported as pressed. */
static uint32_t held(struct held_key *k, uint32_t bit, uint32_t raw, uint32_t pressed,
                     uint32_t released, unsigned now, unsigned hold)
{
    uint32_t out = 0;
    if (pressed & bit) { k->at = now; k->pending = 1; k->pulsing = 0; }
    if ((released & bit) && k->pending) {
        k->pending = 0;
        if (now - k->at < hold) { k->pulsing = 1; k->pulse_until = now + PULSE_MS; }
    }
    if ((raw & bit) && k->pending && now - k->at >= hold) out = bit;
    if (k->pulsing) {
        if ((int)(k->pulse_until - now) > 0) out = bit;
        else k->pulsing = 0;
    }
    return out;
}

enum ctl_event control_step(struct control *c, uint32_t raw, unsigned now, uint32_t *out)
{
    enum ctl_event ev = CTL_NONE;
    uint32_t pressed, released, live, start, home;

    if (!c->inited) {           /* keys held while starting do nothing */
        memset(c, 0, sizeof *c);
        c->inited = 1;
        c->prev = raw;
        c->swallow = raw;
    }
    pressed = raw & ~c->prev;
    released = c->prev & ~raw;
    c->swallow &= raw;
    live = raw & ~c->swallow;
    c->prev = raw;

    if (pressed & RAW_SELECT) c->select_used = 0;
    start = held(&c->start, RAW_START, live, pressed, released, now, START_HOLD_MS);
    home = held(&c->home, RAW_HOME, live, pressed, released, now, HOME_HOLD_MS);

    if ((raw & RAW_SELECT) && (pressed & (RAW_SELECT | RAW_HOME)) && (raw & RAW_HOME)) {
        ev = CTL_LEAVE;
        c->select_used = 1;
        c->swallow |= raw;
        drop(&c->start); drop(&c->home);
        start = home = 0;
    } else if ((live & RAW_START) && (live & RAW_HOME) && (pressed & (RAW_START | RAW_HOME))) {
        c->combo = 1;
        c->combo_until = now + PULSE_MS;
        c->swallow |= RAW_START | RAW_HOME;
        drop(&c->start); drop(&c->home);
        start = home = 0;
    } else if ((live & RAW_START) && (pressed & (RAW_UP | RAW_DOWN))) {
        ev = (pressed & RAW_UP) ? CTL_PROFILE_PREV : CTL_PROFILE_NEXT;
        c->swallow |= raw & (RAW_START | RAW_UP | RAW_DOWN);
        drop(&c->start);
        start = 0;
    }
    if ((raw & RAW_SELECT) && (raw & (RAW_START | RAW_HOME | RAW_UP | RAW_DOWN)))
        c->select_used = 1;

    if ((released & RAW_SELECT) && !c->select_used && ev == CTL_NONE)
        ev = CTL_SCREEN;

    *out = (raw & ~(c->swallow | RAW_SELECT | RAW_START | RAW_HOME)) | start | home;
    if (c->combo) {
        int both = (raw & RAW_START) && (raw & RAW_HOME);
        if (both || (int)(c->combo_until - now) > 0) *out |= RAW_STARTHOME;
        else c->combo = 0;
    }
    return ev;
}

uint32_t bright_step(struct bright_gate *g, uint32_t keys, int dark, int bound)
{
    int down = (keys & RAW_SCREEN) != 0;
    if (down && !g->was_down) g->active = dark && bound;
    if (!down || !dark) g->active = 0;
    g->was_down = down;
    return g->active ? keys : keys & ~RAW_SCREEN;
}
