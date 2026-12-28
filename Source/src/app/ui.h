/* Drawing into a 480x272 ABGR8888 buffer. Portable C. */
#ifndef UI_H
#define UI_H
#include <stdint.h>

#define SCR_W 480
#define SCR_H 272
#define LIST_ROWS 7

struct ui_list {
    const char *title, *subtitle, *footer;
    const char *const *items;
    const char *const *values;      /* right column, may be NULL */
    int count, selected;
    uint32_t accent;                /* 0xRRGGBB */
};

struct ui_run {
    const char *device, *profile, *status, *hint, *notice;
    int connected, show_light;
    int show_info;              /* lighting mode: 0 = arc only */
    int light;                      /* 0xRRGGBB, -1 = none yet */
    uint32_t accent;
};

void ui_draw_list(uint32_t *fb, int stride, const struct ui_list *l);
void ui_draw_run(uint32_t *fb, int stride, const struct ui_run *r);
#endif
