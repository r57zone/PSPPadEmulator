/*
 * padusb.prx - kernel module: turns the PSP's USB port into the selected
 * device. Mapping and report building happen in the application.
 */
#include <pspctrl.h>
#include <pspdisplay_kernel.h>
#include <pspkernel.h>
#include <pspsdk.h>
#include <pspusb.h>
#include <pspusbbus.h>
#include <string.h>

#include "../common/reports.h"
#include "padusb.h"
#include "usbdesc.h"

PSP_MODULE_INFO("PadUsb", PSP_MODULE_KERNEL, 1, 0);

#define DRIVER_NAME "PadUsbDriver"
#define BUS_NAME "USBBusDriver"

/* ---- descriptor tree for the bus driver (libusb 0.1 style) ----------- */
struct endp_desc { unsigned char desc[8]; const void *extra; int extralen; };
struct intf_desc { unsigned char desc[12]; struct endp_desc *endp; const void *extra; int extralen; };
struct intf { struct intf_desc *alt; unsigned int cur_alt, num_alt; };
struct conf_desc { unsigned char desc[12]; struct intf *interfaces; const void *extra; int extralen; };
struct configuration { struct conf_desc *conf; struct intf *interfaces; struct intf_desc *intfd; struct endp_desc *endp; };

struct usbdata {
    unsigned char devdesc[20];
    struct configuration config;
    struct conf_desc conf;
    struct intf interfaces[MAX_IF + 1];          /* + zero terminator */
    struct intf_desc intfd[MAX_IF + 1];
    struct endp_desc endp[MAX_EP + 1] __attribute__((aligned(16)));
};

static struct usbdata data[2] __attribute__((aligned(64)));  /* hi, full */
static struct UsbEndpoint endps[1 + MAX_EP];
static struct UsbInterface intp;
static struct UsbDriver driver;
static struct StringDescriptor strdesc = {
    .bLength = 2 + 2 * 16, .bDescriptorType = 3,
    .bString = {'P','S','P',' ','P','a','d',' ','E','m','u','l','a','t','o','r'}};

static enum device cur_dev;
static const struct dev_info *info;

#define EV_ATTACH 1
#define EV_DETACH 2
#define EV_OUT    4
#define EV_QUIT   8

static SceUID event = -1, thread = -1;
static volatile int configured, ready, light = -1;
static int registered, bus_started, drv_started, activated;

struct in_ep {
    struct UsbdDeviceReq req;
    unsigned char buf[64] __attribute__((aligned(64)));
    volatile int busy;
};
static struct in_ep in_eps[MAX_EP];
static int in_count;

static struct UsbdDeviceReq out_req, ep0_req[4];
static unsigned char out_buf[64] __attribute__((aligned(64)));
static unsigned char ep0_buf[4][576] __attribute__((aligned(64)));
static int ep0_slot;
static struct UsbdDeviceReq set_req[4];         /* control OUT data */
static unsigned char set_buf[4][64] __attribute__((aligned(64)));
static int set_value[4], set_slot;
static int out_index;                            /* endpoint number, 0 = none */
static volatile int out_armed;

/* ---- callbacks ------------------------------------------------------- */
static int ep0_done(struct UsbdDeviceReq *req, int a, int b) { return 0; }

static int set_done(struct UsbdDeviceReq *req, int a, int b)
{
    int slot = (int)(req - set_req);
    if (req->retcode == 0) {
        sceKernelDcacheInvalidateRange(set_buf[slot], sizeof set_buf[0]);
        usbdesc_set(cur_dev, set_value[slot], set_buf[slot], req->recvsize);
    }
    return 0;
}

/* Data lengths are below the 64 byte packet size, so the single short packet
 * completes the transfer. */
static int recv_data(const struct DeviceRequest *r)
{
    struct UsbdDeviceReq *q = &set_req[set_slot];
    if (!usbdesc_accepts(cur_dev, r->bmRequestType, r->bRequest, r->wLength)) return -1;
    if (!r->wLength) return 0;
    sceKernelDcacheWritebackInvalidateRange(set_buf[set_slot], sizeof set_buf[0]);
    memset(q, 0, sizeof *q);
    q->endp = &endps[0];
    q->data = set_buf[set_slot];
    q->size = r->wLength;
    q->func = set_done;
    set_value[set_slot] = r->wValue;
    set_slot = (set_slot + 1) & 3;
    return sceUsbbdReqRecv(q) < 0 ? -1 : 0;
}

static int recvctl(int a, int b, struct DeviceRequest *r)
{
    unsigned char *buf = ep0_buf[ep0_slot];
    struct UsbdDeviceReq *q = &ep0_req[ep0_slot];
    int n;

    if (!(r->bmRequestType & 0x80)) return recv_data(r);
    n = usbdesc_request(cur_dev, r->bmRequestType, r->bRequest, r->wValue,
                        r->wIndex, r->wLength, buf);
    if (n < 0) return -1;
    /* a short reply that fills whole packets needs a terminating byte */
    if (n < r->wLength && !(n & 7)) buf[n++] = 0;
    sceKernelDcacheWritebackRange(buf, sizeof(ep0_buf[0]));
    memset(q, 0, sizeof *q);
    q->endp = &endps[0];
    q->data = buf;
    q->size = n;
    q->func = ep0_done;
    ep0_slot = (ep0_slot + 1) & 3;
    return sceUsbbdReqSend(q) < 0 ? -1 : 0;
}

static int func28(int a, int b, int c) { return 0; }

static int attach(int speed, void *a, void *b)
{
    configured = 1;
    sceKernelSetEventFlag(event, EV_ATTACH);
    return 0;
}

static int detach(int a, int b, int c)
{
    configured = ready = 0;
    sceKernelSetEventFlag(event, EV_DETACH);
    return 0;
}

static int drv_start(int size, void *args) { return 0; }
static int drv_stop(int size, void *args) { configured = ready = 0; return 0; }

static int in_done(struct UsbdDeviceReq *req, int a, int b)
{
    ((struct in_ep *)req->arg)->busy = 0;
    return 0;
}

static int out_done(struct UsbdDeviceReq *req, int a, int b)
{
    out_armed = 0;
    sceKernelSetEventFlag(event, EV_OUT);
    return 0;
}

/* ---- sending and receiving ------------------------------------------- */
static int queue_in(int i, const void *src, int len)
{
    struct in_ep *e = &in_eps[i];
    if (!configured) return -1;
    if (e->busy) return 0;
    memcpy(e->buf, src, len);
    sceKernelDcacheWritebackRange(e->buf, sizeof e->buf);
    memset(&e->req, 0, sizeof e->req);
    /* IN endpoints come first except for gamepads, where [1] is OUT */
    e->req.endp = &endps[1 + i];
    e->req.data = e->buf;
    e->req.size = len;
    e->req.func = in_done;
    e->req.arg = e;
    e->busy = 1;
    if (sceUsbbdReqSend(&e->req) < 0) { e->busy = 0; return -1; }
    return 1;
}

static void arm_out(void)
{
    if (!out_index || out_armed || !configured) return;
    memset(out_buf, 0, sizeof out_buf);
    sceKernelDcacheWritebackInvalidateRange(out_buf, sizeof out_buf);
    memset(&out_req, 0, sizeof out_req);
    out_req.endp = &endps[out_index];
    out_req.data = out_buf;
    out_req.size = info->eps[out_index - 1].max_packet;
    out_req.func = out_done;
    out_armed = 1;
    if (sceUsbbdReqRecv(&out_req) < 0) out_armed = 0;
}

/* A wired Xbox 360 pad sends these after being configured. */
static void x360_hello(void)
{
    static const unsigned char msg[4][3] = {{1, 3, 0x0E}, {2, 3, 0}, {3, 3, 3}, {8, 3, 0}};
    int i, tries;
    for (i = 0; i < 4 && configured; i++) {
        for (tries = 0; tries < 50 && queue_in(0, msg[i], 3) == 0; tries++)
            sceKernelDelayThread(2000);
    }
}

static int usb_thread(SceSize args, void *argp)
{
    for (;;) {
        u32 bits = 0;
        if (sceKernelWaitEventFlag(event, EV_ATTACH | EV_DETACH | EV_OUT | EV_QUIT,
                                   PSP_EVENT_WAITOR | PSP_EVENT_WAITCLEAR, &bits, NULL) < 0)
            break;
        if (bits & EV_QUIT) break;
        if (bits & (EV_ATTACH | EV_DETACH)) {
            int i;
            for (i = 0; i <= info->num_ep; i++) sceUsbbdReqCancelAll(&endps[i]);
            for (i = 0; i < MAX_EP; i++) in_eps[i].busy = 0;
            out_armed = 0;
            light = -1;
            ready = 0;
        }
        if ((bits & EV_OUT) && !out_armed) {
            if (out_req.retcode == 0) {
                uint32_t rgb;
                sceKernelDcacheInvalidateRange(out_buf, sizeof out_buf);
                if (parse_lightbar(cur_dev, out_buf, out_req.recvsize, &rgb)) light = (int)rgb;
            } else
                sceKernelDelayThread(20000);
        }
        if ((bits & EV_ATTACH) && configured && (cur_dev == DEV_X360 || cur_dev == DEV_XONE))
            x360_hello();
        ready = configured;     /* the application may send from now on */
        arm_out();
    }
    return 0;
}

/* ---- vendor ID ------------------------------------------------------- */
/* sceUsbActivate() builds the bus driver's own copy of the device descriptor
 * in kernel memory and always writes Sony's vendor ID into it. The host asks
 * for it only later, so it can be corrected right after activation. The
 * pattern is specific enough to match nothing but our own descriptors. */
static int patch_vendor_id(void)
{
    unsigned char *p = (unsigned char *)0x88000000, *end = (unsigned char *)0x88400000 - 20;
    int found = 0;                      /* copies other than our own */
    /* the bus driver packs its copies, so they can be 2-byte aligned */
    for (; p < end; p += 2) {
        if (*(volatile unsigned short *)(p + 8) != 0x054C) continue;
        if (p[0] != 18 || p[1] != 1 || p[4] != 0 || p[17] != 1 ||
            (p[10] | p[11] << 8) != info->pid || (p[12] | p[13] << 8) != info->bcd) continue;
        p[8] = info->vid & 255;
        p[9] = info->vid >> 8;
        sceKernelDcacheWritebackRange(p, 20);
        if (p < (unsigned char *)data || p >= (unsigned char *)(data + 2)) found++;
    }
    return found;
}

/* ---- setup ----------------------------------------------------------- */
static void fill(struct usbdata *d, int hi)
{
    struct DeviceDescriptor dev = {
        18, 1, hi ? 0x0200 : 0x0110, 0, 0, 0, 64, 0x054C, info->pid, info->bcd, 0, 0, 0, 1};
    struct ConfigDescriptor conf = {9, 2, 9, info->num_if, 1, 0, 0xC0, 0};
    int i, j, ep = 0;

    memset(d, 0, sizeof *d);
    memcpy(d->devdesc, &dev, sizeof dev);
    d->config.conf = &d->conf;
    d->config.interfaces = d->interfaces;
    d->config.intfd = d->intfd;
    d->config.endp = d->endp;
    d->conf.interfaces = d->interfaces;

    for (i = 0; i < info->num_if; i++) {
        const struct if_info *f = &info->ifs[i];
        struct InterfaceDescriptor id = {9, 4, i, 0, f->num_ep, f->cls, f->sub, f->proto, 0};
        d->interfaces[i].alt = &d->intfd[i];
        d->interfaces[i].num_alt = 1;
        memcpy(d->intfd[i].desc, &id, sizeof id);
        d->intfd[i].endp = &d->endp[ep];
        d->intfd[i].extra = f->extra;
        d->intfd[i].extralen = f->extra_len;
        conf.wTotalLength += 9 + f->extra_len + 7 * f->num_ep;
        for (j = 0; j < f->num_ep; j++, ep++) {
            const struct ep_info *e = &info->eps[ep];
            struct EndpointDescriptor ed = {7, 5, e->addr, 3, e->max_packet,
                                            hi ? e->interval_hs : e->interval_fs};
            memcpy(d->endp[ep].desc, &ed, sizeof ed);
        }
    }
    memcpy(d->conf.desc, &conf, sizeof conf);
}

static void stop_all(void)
{
    int i;
    configured = ready = 0;
    if (activated) { sceUsbDeactivate(info->pid); activated = 0; }
    if (thread >= 0) {
        SceUInt timeout = 1000000;
        sceKernelSetEventFlag(event, EV_QUIT);
        if (sceKernelWaitThreadEnd(thread, &timeout) < 0) sceKernelTerminateThread(thread);
        sceKernelDeleteThread(thread);
        thread = -1;
    }
    if (registered)
        for (i = 0; i <= info->num_ep; i++) sceUsbbdReqCancelAll(&endps[i]);
    if (drv_started) { sceUsbStop(DRIVER_NAME, 0, 0); drv_started = 0; }
    if (bus_started) { sceUsbStop(BUS_NAME, 0, 0); bus_started = 0; }
    if (registered) { sceUsbbdUnregister(&driver); registered = 0; }
    if (event >= 0) { sceKernelDeleteEventFlag(event); event = -1; }
}

static int start_all(int device)
{
    int i, ret;

    if (device < 0 || device >= DEV_COUNT) return -1;
    stop_all();
    sceCtrlSetSamplingCycle(5555);                  /* 180 Hz, not once per frame */
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);   /* kernel context */
    cur_dev = (enum device)device;
    info = usbdesc_get(cur_dev);

    memset(endps, 0, sizeof endps);
    for (i = 0; i <= info->num_ep; i++) endps[i].endpnum = i;
    fill(&data[0], 1);
    fill(&data[1], 0);
    intp.expect_interface = -1;
    intp.unk8 = 0;
    intp.num_interface = info->num_if;

    out_index = 0;
    in_count = 0;
    for (i = 0; i < info->num_ep; i++) {
        if (info->eps[i].addr & 0x80) in_count++;
        else out_index = i + 1;
        in_eps[i].busy = 0;
    }
    out_armed = 0;
    configured = ready = 0;
    light = -1;

    memset(&driver, 0, sizeof driver);
    driver.name = DRIVER_NAME;
    driver.endpoints = 1 + info->num_ep;
    driver.endp = endps;
    driver.intp = &intp;
    driver.devp_hi = data[0].devdesc;
    driver.confp_hi = &data[0].config;
    driver.devp = data[1].devdesc;
    driver.confp = &data[1].config;
    driver.str = &strdesc;
    driver.recvctl = recvctl;
    driver.func28 = func28;
    driver.attach = attach;
    driver.detach = detach;
    driver.start_func = drv_start;
    driver.stop_func = drv_stop;

    if ((event = sceKernelCreateEventFlag("PadUsbEvent", 0, 0, NULL)) < 0) return event;
    if ((ret = sceUsbbdRegister(&driver)) < 0) goto fail;
    registered = 1;
    if ((ret = thread = sceKernelCreateThread("PadUsbThread", usb_thread, 0x20, 0x2000, 0, NULL)) < 0) goto fail;
    sceKernelStartThread(thread, 0, NULL);
    if ((ret = sceUsbStart(BUS_NAME, 0, 0)) < 0) goto fail;
    bus_started = 1;
    if ((ret = sceUsbStart(DRIVER_NAME, 0, 0)) < 0) goto fail;
    drv_started = 1;
    if ((ret = sceUsbActivate(info->pid)) < 0) goto fail;
    activated = 1;
    if (info->vid != 0x054C && patch_vendor_id() < 1) return 1;
    return 0;
fail:
    stop_all();
    return ret;
}

/* ---- exports (called from user mode: k1 must be cleared) -------------- */
static int user_ok(const void *p, unsigned len)
{
    unsigned a = (unsigned)p;
    return a && a < 0x80000000u && len < 0x80000000u - a;
}

int padusbStart(int device)
{
    unsigned k1 = pspSdkSetK1(0);
    int ret = start_all(device);
    pspSdkSetK1(k1);
    return ret;
}

int padusbStop(void)
{
    unsigned k1 = pspSdkSetK1(0);
    stop_all();
    pspSdkSetK1(k1);
    return 0;
}

int padusbState(void)
{
    unsigned k1 = pspSdkSetK1(0);
    int s = (sceUsbGetState() & PSP_USB_CABLE_CONNECTED ? PADUSB_CABLE : 0) |
            (ready ? PADUSB_READY : 0);
    pspSdkSetK1(k1);
    return s;
}

int padusbSend(int endpoint, const void *src, int len)
{
    unsigned k1;
    int ret;
    if (endpoint < 0 || endpoint >= in_count || len <= 0 || len > 64 || !user_ok(src, len))
        return -1;
    if (!ready) return 0;
    k1 = pspSdkSetK1(0);
    ret = queue_in(endpoint, src, len);
    pspSdkSetK1(k1);
    return ret;
}

int padusbLight(void) { return light; }

int padusbReadInput(struct padusb_input *in)
{
    unsigned k1;
    SceCtrlData pad;
    int ret;
    if (!user_ok(in, sizeof *in)) return -1;
    k1 = pspSdkSetK1(0);
    ret = sceCtrlPeekBufferPositive(&pad, 1);
    pspSdkSetK1(k1);
    if (ret < 0) return ret;
    in->buttons = pad.Buttons;
    in->lx = pad.Lx;
    in->ly = pad.Ly;
    return 0;
}

int padusbBacklight(int level)
{
    unsigned k1 = pspSdkSetK1(0);
    int cur = 0, unused = 0;
    if (level >= 0 && level <= 100) sceDisplaySetBrightness(level, 0);
    sceDisplayGetBrightness(&cur, &unused);
    pspSdkSetK1(k1);
    return cur;
}

int module_start(SceSize args, void *argp) { return 0; }
int module_stop(SceSize args, void *argp) { stop_all(); return 0; }
