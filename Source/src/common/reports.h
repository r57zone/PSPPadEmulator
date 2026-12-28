#ifndef REPORTS_H
#define REPORTS_H
#include "pad.h"

/* Each returns the report length. out must hold 64 bytes. */
int report_ds4(const struct pad_state *s, unsigned counter, unsigned time_us, uint8_t *out);
int report_dualsense(const struct pad_state *s, unsigned counter, unsigned time_us, uint8_t *out);
int report_ds3(const struct pad_state *s, uint8_t *out);
int report_x360(const struct pad_state *s, uint8_t *out);
int report_dinput(const struct pad_state *s, uint8_t *out);
int report_keyboard(const struct kbm_state *k, uint8_t *out);
int report_mouse(uint8_t buttons, int dx, int dy, int wheel, uint8_t *out);
int report_consumer(uint16_t usage, uint8_t *out);

/* Lightbar colour from a host output report. Returns 1 and sets rgb
 * (0xRRGGBB) if the report carries a colour. */
int parse_lightbar(enum device dev, const uint8_t *d, int len, uint32_t *rgb);
#endif
