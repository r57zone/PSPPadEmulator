/* Descriptors and control requests of every emulated device. Portable C. */
#ifndef USBDESC_H
#define USBDESC_H
#include <stdint.h>
#include "../common/pad.h"

#define MAX_IF 2
#define MAX_EP 2

struct ep_info { uint8_t addr, max_packet, interval_hs, interval_fs; };
struct if_info {
    uint8_t cls, sub, proto, num_ep;
    const uint8_t *extra; int extra_len;         /* class descriptor */
    const uint8_t *report; int report_len;       /* HID report descriptor */
};
struct dev_info {
    uint16_t vid;            /* the PSP sets Sony's ID; other values are patched in */
    uint16_t pid, bcd;
    int num_if, num_ep;
    struct if_info ifs[MAX_IF];
    struct ep_info eps[MAX_EP];                  /* in interface order */
};

const struct dev_info *usbdesc_get(enum device dev);

/* Answer a control request. Returns the number of bytes written to out
 * (at most 512), or -1 to stall. */
int usbdesc_request(enum device dev, int bm_type, int request, int value, int index,
                    int length, uint8_t *out);

/* Host-to-device class requests. usbdesc_accepts: should the request (and its
 * data stage) be taken? usbdesc_set: the received data. */
int usbdesc_accepts(enum device dev, int bm_type, int request, int length);
void usbdesc_set(enum device dev, int value, const uint8_t *data, int len);
#endif
