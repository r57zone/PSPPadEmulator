#ifndef MAPPING_H
#define MAPPING_H
#include "pad.h"

/* Parse .ini text on top of an empty profile. Returns the number of lines
 * that could not be understood (they are ignored). */
int profile_parse(struct profile *p, enum device dev, const char *text);

/* raw = PSP buttons, ax/ay = analog nub 0..255. */
void map_gamepad(const struct profile *p, uint32_t raw, int ax, int ay, struct pad_state *out);
void map_kbm(const struct profile *p, uint32_t raw, int ax, int ay, struct kbm_state *out);

/* Built-in text of the "Default" profile, used when Default.ini is missing. */
const char *profile_default_text(enum device dev);

#define DEADZONE_DEFAULT 25
/* Analog stick dead zone in percent (0-100), for both map functions. */
void mapping_set_deadzone(int percent);
/* "Deadzone=NN" from the text of Setup.ini, DEADZONE_DEFAULT if absent. */
int setup_deadzone(const char *text);
#endif
