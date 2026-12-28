/* Functions the kernel module exports to the application. */
#ifndef PADUSB_H
#define PADUSB_H

#define PADUSB_CABLE   1     /* cable plugged in */
#define PADUSB_READY   2     /* the PC has configured the device */

struct padusb_input { unsigned int buttons; unsigned char lx, ly; };

/* 0 = ok, 1 = started but the vendor ID could not be changed, < 0 = error */
int padusbStart(int device);                    /* enum device */
int padusbStop(void);
int padusbState(void);
/* endpoint 0/1 = first/second IN endpoint. 1 = queued, 0 = busy, <0 = error */
int padusbSend(int endpoint, const void *data, int len);
/* Last lightbar colour 0xRRGGBB, or -1 if the PC has not sent one. */
int padusbLight(void);
int padusbReadInput(struct padusb_input *in);   /* includes HOME, VOL, NOTE */
/* level 0..100 sets the backlight; -1 only returns the current level */
int padusbBacklight(int level);
#endif
