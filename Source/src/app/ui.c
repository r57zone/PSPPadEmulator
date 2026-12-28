#include <string.h>
#include "ui.h"
#include "font.h"

#define BG    0x081013
#define CARD  0x111D22
#define TEXT  0xE8F0F2
#define MUTED 0x7F949B

static uint32_t *fb_;
static int stride_;

static void blend(int x, int y, uint32_t rgb, int a)
{
    uint32_t *p, d;
    int r, g, b;
    if (x < 0 || y < 0 || x >= SCR_W || y >= SCR_H || a <= 0) return;
    if (a > 255) a = 255;
    p = fb_ + y * stride_ + x;
    d = *p;
    r = d & 255; g = (d >> 8) & 255; b = (d >> 16) & 255;
    r += ((int)((rgb >> 16) & 255) - r) * a / 255;
    g += ((int)((rgb >> 8) & 255) - g) * a / 255;
    b += ((int)(rgb & 255) - b) * a / 255;
    *p = 0xFF000000u | (uint32_t)b << 16 | (uint32_t)g << 8 | (uint32_t)r;
}

static void rect(int x, int y, int w, int h, uint32_t rgb)
{
    uint32_t c = 0xFF000000u | (rgb & 0xFF) << 16 | (rgb & 0xFF00) | (rgb >> 16 & 0xFF);
    int i, j;                       /* opaque and inside the screen */
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) fb_[j * stride_ + i] = c;
}

static int isqrt(int v)
{
    int r = 0, b = 1 << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

static void round_rect(int x, int y, int w, int h, int r, uint32_t rgb)
{
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            int cx = i < r ? r - i : i >= w - r ? i - (w - r - 1) : 0;
            int cy = j < r ? r - j : j >= h - r ? j - (h - r - 1) : 0;
            int a = 255;
            if (cx && cy) a = (r * 16 + 8 - isqrt((cx * cx + cy * cy) * 256)) * 255 / 16;
            blend(x + i, y + j, rgb, a);
        }
}

static int text_width(const struct font *f, const char *s)
{
    int w = 0;
    for (; *s; s++)
        if (*s >= 32 && *s < 127) w += f->g[*s - 32].w;
    return w;
}

/* Draws at most max pixels wide. */
static void text(const struct font *f, int x, int y, const char *s, uint32_t rgb, int max)
{
    int used = 0, i, j;
    if (!s) return;
    for (; *s; s++) {
        const struct glyph *g;
        if (*s < 32 || *s >= 127) continue;
        g = &f->g[*s - 32];
        if (used + g->w > max) break;
        for (j = 0; j < f->h; j++)
            for (i = 0; i < g->w; i++)
                blend(x + used + i, y + j, rgb, f->a[g->off + j * g->w + i]);
        used += g->w;
    }
}

static void centered(const struct font *f, int y, const char *s, uint32_t rgb)
{
    if (s) text(f, (SCR_W - text_width(f, s)) / 2, y, s, rgb, SCR_W);
}

static void begin(uint32_t *fb, int stride)
{
    fb_ = fb;
    stride_ = stride;
    rect(0, 0, SCR_W, SCR_H, BG);
}

void ui_draw_list(uint32_t *fb, int stride, const struct ui_list *l)
{
    int first = 0, i, y;
    begin(fb, stride);
    centered(&font_title, 8, l->title, TEXT);
    centered(&font_small, 33, l->subtitle, MUTED);
    if (l->selected >= LIST_ROWS) first = l->selected - LIST_ROWS + 1;
    for (i = first, y = 52; i < l->count && i < first + LIST_ROWS; i++, y += 28) {
        int sel = i == l->selected;
        round_rect(40, y, 400, 25, 8, sel ? l->accent : CARD);
        text(&font_body, 54, y + 4, l->items[i], sel ? BG : TEXT, 280);
        if (l->values && l->values[i])
            text(&font_body, 426 - text_width(&font_body, l->values[i]), y + 4,
                 l->values[i], sel ? BG : MUTED, 250);
    }
    if (first > 0) text(&font_small, 452, 52, "...", MUTED, 24);
    if (first + LIST_ROWS < l->count) text(&font_small, 452, 224, "...", MUTED, 24);
    centered(&font_small, 253, l->footer, MUTED);
}

/* Glowing arc across the top of the screen, in the host's lightbar colour. */
static void arc(uint32_t rgb)
{
    const int cx = 240, cy = 330, radius = 300;
    int x, y;
    for (y = 0; y < 185; y++)
        for (x = 0; x < SCR_W; x++) {
            int dx = x - cx, dy = y - cy;
            int d = isqrt((dx * dx + dy * dy) * 16) - radius * 4;   /* 1/4 px */
            int m = d < 0 ? -d : d;
            int edge = dx < 0 ? -dx : dx;
            int fade = edge < 170 ? 256 : edge > 232 ? 0 : (232 - edge) * 256 / 62;
            int a = 0;
            if (m < 14) a = 255;
            else if (m < 150) a = (150 - m) * (150 - m) * 190 / (136 * 136);
            blend(x, y, rgb, a * fade / 256);
            if (m < 5) blend(x, y, 0xFFFFFF, 110 * fade / 256);
        }
}

void ui_draw_run(uint32_t *fb, int stride, const struct ui_run *r)
{
    begin(fb, stride);
    if (r->show_light && !r->show_info) {
        /* nothing but the arc, on black, like a screen that is off */
        rect(0, 0, SCR_W, SCR_H, 0);
        if (r->light > 0) arc((uint32_t)r->light);
        else if (r->light < 0) arc(0x1C2A31);    /* no colour from the PC yet */
        return;
    }
    if (r->show_light && r->light > 0) arc((uint32_t)r->light);
    else if (r->show_light) arc(0x1C2A31);
    centered(&font_title, 104, r->device, TEXT);
    centered(&font_body, 134, r->profile, r->accent);
    round_rect(130, 166, 220, 28, 14, CARD);
    round_rect(144, 176, 8, 8, 4, r->connected ? 0x52E08A : 0xE0A852);
    text(&font_body, 162, 171, r->status, TEXT, 180);
    centered(&font_small, 208, r->notice, MUTED);
    centered(&font_small, 253, r->hint, MUTED);
}
