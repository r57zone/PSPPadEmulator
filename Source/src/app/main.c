/* PSP Pad Emulator: menus and the emulation loop. */
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspimpose.h>
#include <pspiofilemgr.h>
#include <pspkernel.h>
#include <psppower.h>
#include <pspsdk.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "../common/control.h"
#include "../common/mapping.h"
#include "../common/reports.h"
#include "../prx/padusb.h"
#include "ui.h"

PSP_MODULE_INFO("PSPPadEmulator", PSP_MODULE_USER, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(2048);

#define VERSION "1.0"
#define MAX_PROFILES 32
#define NAME_LEN 40

static const struct {
    const char *name, *folder;
    uint32_t accent;
} devices[DEV_COUNT] = {
    [DEV_DUALSENSE] = {"DualSense", "dualsense", 0x6FA8FF},
    [DEV_DS4]       = {"DualShock 4", "ds4", 0x4D8DFF},
    [DEV_DS3]       = {"DualShock 3", "ds3", 0x8FA0C8},
    [DEV_X360]      = {"Xbox 360", "xbox360", 0x6FD36F},
    [DEV_XONE]      = {"Xbox One", "xboxone", 0x3FBF7F},
    [DEV_DINPUT]    = {"DInput", "dinput", 0xB58CFF},
    [DEV_KBM]       = {"Keyboard & Mouse", "kbm", 0xFFB45C},
};
/* menu order as requested */
static const enum device order[DEV_COUNT] = {
    DEV_KBM, DEV_X360, DEV_DUALSENSE, DEV_DS4, DEV_DS3, DEV_XONE, DEV_DINPUT};

static char base_dir[256];
static char names[MAX_PROFILES][NAME_LEN];
static int name_count;
static struct profile profile;
static volatile int quit;
static int last_device = DEV_KBM;
static char last_profile[DEV_COUNT][NAME_LEN];

/* ---- system ---------------------------------------------------------- */
static int exit_cb(int a, int b, void *c) { quit = 1; return 0; }

static int callback_thread(SceSize args, void *argp)
{
    sceKernelRegisterExitCallback(sceKernelCreateCallback("exit", exit_cb, NULL));
    sceKernelSleepThreadCB();
    return 0;
}

static uint32_t *vram_page(int i)
{
    return (uint32_t *)(0x44000000 + i * 512 * SCR_H * 4);
}
static int page;
/* Screens are painted here, in cached RAM, and copied to video memory only
 * when they are complete. */
static uint32_t canvas[512 * SCR_H] __attribute__((aligned(16)));

/* Show the canvas. The wait comes after the switch: only then is the other
 * page off screen and safe to overwrite next time. */
static void present(void)
{
    memcpy(vram_page(page), canvas, sizeof canvas);
    sceDisplaySetFrameBuf(vram_page(page), 512, PSP_DISPLAY_PIXEL_FORMAT_8888,
                          PSP_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();
    page ^= 1;
}

static unsigned now_ms(void) { return sceKernelGetSystemTimeLow() / 1000; }

/* ---- profiles -------------------------------------------------------- */
static void profile_path(char *out, size_t n, enum device dev, const char *name)
{
    snprintf(out, n, "%sprofiles/%s/%s.ini", base_dir, devices[dev].folder, name);
}

/* "Default" first, the rest alphabetically. */
static void scan_profiles(enum device dev)
{
    char dir[320];
    SceIoDirent e;
    SceUID d;
    int i;

    strcpy(names[0], "Default");
    name_count = 1;
    snprintf(dir, sizeof dir, "%sprofiles/%s", base_dir, devices[dev].folder);
    if ((d = sceIoDopen(dir)) < 0) return;
    for (;;) {
        char name[NAME_LEN];
        char *dot;
        memset(&e, 0, sizeof e);
        if (sceIoDread(d, &e) <= 0) break;
        dot = strrchr(e.d_name, '.');
        if (!dot || strcasecmp(dot, ".ini") || dot == e.d_name || dot - e.d_name >= NAME_LEN)
            continue;
        memcpy(name, e.d_name, dot - e.d_name);
        name[dot - e.d_name] = 0;
        if (!strcasecmp(name, "Default") || name_count >= MAX_PROFILES) continue;
        for (i = name_count; i > 1 && strcasecmp(names[i - 1], name) > 0; i--)
            strcpy(names[i], names[i - 1]);
        strcpy(names[i], name);
        name_count++;
    }
    sceIoDclose(d);
}

static int load_profile(enum device dev, int index)
{
    static char text[4096];
    char path[384];
    SceUID fd;
    int n = -1;

    profile_path(path, sizeof path, dev, names[index]);
    if ((fd = sceIoOpen(path, PSP_O_RDONLY, 0)) >= 0) {
        n = sceIoRead(fd, text, sizeof text - 1);
        sceIoClose(fd);
    }
    if (n < 0) return profile_parse(&profile, dev, profile_default_text(dev));
    text[n] = 0;
    return profile_parse(&profile, dev, text);
}

/* ---- Setup.ini: global settings, only read ---------------------------- */
static void load_setup(void)
{
    static char text[4096];
    char path[320];
    SceUID fd;
    int n;

    snprintf(path, sizeof path, "%sSetup.ini", base_dir);
    if ((fd = sceIoOpen(path, PSP_O_RDONLY, 0)) < 0) return;
    n = sceIoRead(fd, text, sizeof text - 1);
    sceIoClose(fd);
    if (n <= 0) return;
    text[n] = 0;
    mapping_set_deadzone(setup_deadzone(text));
}

/* ---- remembered choices (settings.ini) ------------------------------ */
static void load_settings(void)
{
    static char text[1024];
    char path[320], *line, *next, *eq;
    SceUID fd;
    int n, i;

    snprintf(path, sizeof path, "%ssettings.ini", base_dir);
    if ((fd = sceIoOpen(path, PSP_O_RDONLY, 0)) < 0) return;
    n = sceIoRead(fd, text, sizeof text - 1);
    sceIoClose(fd);
    if (n <= 0) return;
    text[n] = 0;
    for (line = text; line; line = next) {
        if ((next = strchr(line, '\n'))) *next++ = 0;
        line[strcspn(line, "\r")] = 0;
        if (!(eq = strchr(line, '='))) continue;
        *eq++ = 0;
        for (i = 0; i < DEV_COUNT; i++) {
            if (!strcmp(line, "device") && !strcmp(eq, devices[i].folder)) last_device = i;
            if (!strcmp(line, devices[i].folder))
                snprintf(last_profile[i], NAME_LEN, "%.39s", eq);
        }
    }
}

static void save_settings(void)
{
    static char text[1024];
    char path[320];
    SceUID fd;
    int i, n;

    n = snprintf(text, sizeof text, "device=%s\n", devices[last_device].folder);
    for (i = 0; i < DEV_COUNT; i++)
        if (last_profile[i][0])
            n += snprintf(text + n, sizeof text - n, "%s=%s\n", devices[i].folder, last_profile[i]);
    snprintf(path, sizeof path, "%ssettings.ini", base_dir);
    if ((fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777)) < 0) return;
    sceIoWrite(fd, text, n);
    sceIoClose(fd);
}

static void remember(enum device dev, int index)
{
    if (last_device == (int)dev && !strcmp(last_profile[dev], names[index])) return;
    last_device = dev;
    snprintf(last_profile[dev], NAME_LEN, "%.39s", names[index]);
    save_settings();
}

/* ---- drawing while emulating ----------------------------------------- */
/* Painting a whole frame takes far longer than one input cycle, so it runs
 * in its own thread below the priority of the emulation loop. */
struct screen_state {
    struct ui_run view;
    char title[96];
};
static struct screen_state posted;
static SceUID draw_sema = -1, draw_lock = -1, draw_thread = -1;
static volatile int draw_stop;

static int draw_main(SceSize args, void *argp)
{
    static struct screen_state s;
    for (;;) {
        sceKernelWaitSema(draw_sema, 1, NULL);
        if (draw_stop) break;
        sceKernelWaitSema(draw_lock, 1, NULL);
        s = posted;
        sceKernelSignalSema(draw_lock, 1);
        s.view.profile = s.title;
        ui_draw_run(canvas, 512, &s.view);
        present();
    }
    return 0;
}

static void draw_start(void)
{
    draw_stop = 0;
    draw_sema = sceKernelCreateSema("draw", 0, 0, 1, NULL);
    draw_lock = sceKernelCreateSema("drawlock", 0, 1, 1, NULL);
    draw_thread = sceKernelCreateThread("draw", draw_main, 0x30, 0x2000,
                                        PSP_THREAD_ATTR_USER, NULL);
    if (draw_thread >= 0) sceKernelStartThread(draw_thread, 0, NULL);
}

static void draw_post(const struct screen_state *s)
{
    sceKernelWaitSema(draw_lock, 1, NULL);
    posted = *s;
    sceKernelSignalSema(draw_lock, 1);
    sceKernelSignalSema(draw_sema, 1);
}

static void draw_end(void)
{
    draw_stop = 1;
    sceKernelSignalSema(draw_sema, 1);
    if (draw_thread >= 0) {
        sceKernelWaitThreadEnd(draw_thread, NULL);
        sceKernelDeleteThread(draw_thread);
    }
    sceKernelDeleteSema(draw_sema);
    sceKernelDeleteSema(draw_lock);
}

/* ---- menus ----------------------------------------------------------- */
/* Returns the chosen row, or -1 for back / quit. */
static int menu(struct ui_list *l)
{
    SceCtrlData pad;
    uint32_t prev = ~0u;        /* wait for keys to be released first */
    unsigned repeat = 0;
    int shown = -1;             /* row that is on screen */
    while (!quit) {
        uint32_t hit, held;
        sceCtrlReadBufferPositive(&pad, 1);
        held = pad.Buttons;
        hit = held & ~prev;
        if ((held & (PSP_CTRL_UP | PSP_CTRL_DOWN)) && hit == 0 && (int)(now_ms() - repeat) > 0) {
            hit = held & (PSP_CTRL_UP | PSP_CTRL_DOWN);
            repeat = now_ms() + 110;
        } else if (hit)
            repeat = now_ms() + 400;
        prev = held;
        if (hit & PSP_CTRL_UP) l->selected = (l->selected + l->count - 1) % l->count;
        if (hit & PSP_CTRL_DOWN) l->selected = (l->selected + 1) % l->count;
        if (hit & PSP_CTRL_CROSS) return l->selected;
        if (hit & PSP_CTRL_CIRCLE) return -1;
        if (l->selected != shown) {
            shown = l->selected;
            ui_draw_list(canvas, 512, l);
            present();
        }
    }
    return -1;
}

static void message(const char *title, const char *line)
{
    const char *items[] = {"OK"};
    struct ui_list l = {title, line, "X  Continue", items, 0, 1, 0, 0xE0A852};
    menu(&l);
}

/* ---- emulation ------------------------------------------------------- */
struct sender { uint8_t last[2][16]; int len[2]; float mx, my, wheel; };

static void send_changed(int ep, const uint8_t *r, int len, struct sender *s, int slot, int force)
{
    if (!force && s->len[slot] == len && !memcmp(s->last[slot], r, len)) return;
    if (padusbSend(ep, r, len) == 1) {
        memcpy(s->last[slot], r, len);
        s->len[slot] = len;
    }
}

/* Keyboard, mouse and media keys. */
static void send_kbm(const struct kbm_state *k, unsigned dt_us, struct sender *s)
{
    static uint8_t kb[64], ms[64];
    static uint8_t last_keys[8], last_buttons;
    static uint16_t last_consumer;
    static unsigned last_wheel_dir;
    float dt = dt_us / 1000000.0f;
    int dx, dy, wheel;

    if (dt > 0.05f) dt = 0.05f;
    if (!s->len[0]) { memset(last_keys, 0xFF, sizeof last_keys); last_buttons = 0xFF; last_consumer = 0xFFFF; s->len[0] = 1; }

    report_keyboard(k, kb);
    if (memcmp(kb, last_keys, 8) && padusbSend(0, kb, 8) == 1) memcpy(last_keys, kb, 8);

    /* 100 % speed: 900 pixels and 12 wheel steps per second */
    s->mx += k->move_x * profile.sens_x * 0.09f * dt;
    s->my += k->move_y * profile.sens_y * 0.09f * dt;
    s->wheel += k->wheel * 0.12f * dt;
    if (!k->move_x) s->mx = 0;
    if (!k->move_y) s->my = 0;
    if (!k->wheel) { s->wheel = 0; last_wheel_dir = 0; }
    else if (!last_wheel_dir) {             /* first step immediately */
        last_wheel_dir = 1;
        s->wheel = k->wheel > 0 ? 1.0f : -1.0f;
    }
    dx = (int)s->mx; dy = (int)s->my; wheel = (int)s->wheel;
    if (dx > 127) dx = 127;
    if (dx < -127) dx = -127;
    if (dy > 127) dy = 127;
    if (dy < -127) dy = -127;

    if (k->consumer != last_consumer) {
        report_consumer(k->consumer, ms);
        if (padusbSend(1, ms, 3) == 1) last_consumer = k->consumer;
        return;
    }
    if (dx || dy || wheel || k->mbuttons != last_buttons) {
        report_mouse(k->mbuttons, dx, dy, wheel, ms);
        if (padusbSend(1, ms, 5) == 1) {
            last_buttons = k->mbuttons;
            s->mx -= dx; s->my -= dy; s->wheel -= wheel;
        }
    }
}

static void emulate(enum device dev, int index, int show_light)
{
    static uint8_t out[64] __attribute__((aligned(64)));
    struct control ctl;
    struct bright_gate bright = {0, 0};
    struct sender snd;
    static struct screen_state shown, next;
    struct pad_state sent_pad;
    char notice[64];
    int screen_on = 0, show_info = 0, brightness, dark = 0, mute_until_release = 0;
    unsigned counter = 0, last_us, peek_until, sent_at = 0;
    int bad, r, id_failed, redraw = 1;

    bad = load_profile(dev, index);
    if ((r = padusbStart(dev)) < 0) {
        snprintf(notice, sizeof notice, "USB could not be started (%08X)", r);
        message("USB error", notice);
        return;
    }
    id_failed = r == 1;
    memset(&sent_pad, 0, sizeof sent_pad);
    memset(&ctl, 0, sizeof ctl);
    memset(&snd, 0, sizeof snd);
    brightness = padusbBacklight(-1);
    if (brightness <= 0) brightness = 70;
    sceImposeSetHomePopup(0);          /* HOME is a button now */
    peek_until = now_ms() + 3000;      /* show the status before going dark */
    last_us = sceKernelGetSystemTimeLow();
    draw_start();

    while (!quit) {
        struct padusb_input in;
        uint32_t keys;
        unsigned now = now_ms(), us = sceKernelGetSystemTimeLow(), dt = us - last_us;
        int state, level;
        enum ctl_event ev;

        last_us = us;
        if (padusbReadInput(&in) < 0) break;
        ev = control_step(&ctl, in.buttons, now, &keys);
        if (ev == CTL_LEAVE) break;
        if (ev == CTL_SCREEN) {
            /* with lighting the screen stays on and SELECT shows the details */
            if (show_light) show_info = !show_info;
            else { screen_on = !screen_on; peek_until = now; }
        }
        if (ev == CTL_PROFILE_PREV || ev == CTL_PROFILE_NEXT) {
            index = (index + name_count + (ev == CTL_PROFILE_NEXT ? 1 : -1)) % name_count;
            bad = load_profile(dev, index);
            peek_until = now + 1500;   /* show the new name briefly */
            mute_until_release = 1;
        }
        if (mute_until_release) {
            if (keys & ~RAW_START) keys = 0;
            else mute_until_release = 0;
        }

        /* dark is never set while the lighting is shown */
        keys = bright_step(&bright, keys, dark, profile.b[PK_SCREEN].n > 0);

        state = padusbState();
        if (state & PADUSB_READY) {
            if (dev == DEV_KBM) {
                struct kbm_state k;
                map_kbm(&profile, keys, in.lx, in.ly, &k);
                send_kbm(&k, dt, &snd);
            } else {
                struct pad_state p;
                int len;
                map_gamepad(&profile, keys, in.lx, in.ly, &p);
                if (dev == DEV_DS4 || dev == DEV_DUALSENSE) {
                    /* these pads stream continuously; a change goes out at once */
                    if (memcmp(&p, &sent_pad, sizeof p) || us - sent_at >= 4000) {
                        len = dev == DEV_DS4 ? report_ds4(&p, counter, us, out)
                                             : report_dualsense(&p, counter, us, out);
                        if (padusbSend(0, out, len) == 1) { counter++; sent_at = us; sent_pad = p; }
                    }
                } else if (dev == DEV_DS3) {
                    /* streams continuously, like the other Sony pads */
                    if (memcmp(&p, &sent_pad, sizeof p) || us - sent_at >= 4000) {
                        len = report_ds3(&p, out);
                        if (padusbSend(0, out, len) == 1) { sent_at = us; sent_pad = p; }
                    }
                } else {
                    len = dev == DEV_DINPUT ? report_dinput(&p, out) : report_x360(&p, out);
                    send_changed(0, out, len, &snd, 0, us - sent_at >= 100000);
                    if (us - sent_at >= 100000) sent_at = us;
                }
            }
        } else {
            memset(&snd, 0, sizeof snd);
        }

        /* Backlight: only switched on and off. The level belongs to the
         * system, so the brightness button keeps working as usual. */
        level = padusbBacklight(-1);
        if (dark && level > 0 && profile.b[PK_SCREEN].n) {
            padusbBacklight(0);         /* the button is an input now: stay dark */
        } else if (dark && level > 0) { /* unbound: it wakes the screen */
            dark = 0;
            screen_on = 1;
        } else if (show_light || screen_on || (int)(peek_until - now) > 0) {
            if (dark) { padusbBacklight(brightness); dark = 0; }
        } else if (!dark) {
            if (level > 0) brightness = level;
            padusbBacklight(0);
            dark = 1;
        }

        if (!dark) {                    /* redraw only when something changed */
            memset(&next, 0, sizeof next);
            snprintf(next.title, sizeof next.title, "Profile: %s  (%d/%d)",
                     names[index], index + 1, name_count);
            next.view.device = devices[dev].name;
            next.view.connected = (state & PADUSB_READY) != 0;
            next.view.status = next.view.connected ? (dev == DEV_DS3 ? "Connected" : "Connected to PC")
                             : (state & PADUSB_CABLE) ? (dev == DEV_DS3 ? "Waiting for PS3..." : "Waiting for PC...") : "Plug in USB cable";
            next.view.show_light = show_light;
            next.view.show_info = show_info;
            next.view.light = padusbLight();
            next.view.accent = devices[dev].accent;
            next.view.notice = id_failed ? "Xbox USB ID could not be set on this firmware"
                             : bad ? "Some lines in this profile were not understood" : NULL;
            next.view.hint = show_light ? "SELECT details   START+Up/Down profile   SELECT+PS menu"
                                        : "SELECT screen   START+Up/Down profile   SELECT+PS menu";
            if (redraw || memcmp(&next, &shown, sizeof next)) {
                shown = next;
                redraw = 0;
                draw_post(&shown);
            }
        } else
            redraw = 1;
        scePowerTick(PSP_POWER_TICK_SUSPEND);   /* no auto standby */
        sceKernelDelayThread(1000);
    }

    draw_end();
    padusbStop();
    if (dark) padusbBacklight(brightness);
    remember(dev, index);
    /* PS must be released before the system gets it back, or the PSP's own
     * exit dialog appears */
    while (!quit) {
        struct padusb_input in;
        if (padusbReadInput(&in) < 0 || !(in.buttons & (PSP_CTRL_HOME | PSP_CTRL_SELECT))) break;
        sceKernelDelayThread(20000);
    }
    sceKernelDelayThread(300000);
    sceImposeSetHomePopup(1);
}

/* ---- start ----------------------------------------------------------- */
static void device_flow(enum device dev)
{
    int chosen = 0, i;

    scan_profiles(dev);
    for (i = 0; i < name_count; i++)
        if (!strcasecmp(names[i], last_profile[dev])) chosen = i;
    remember(dev, chosen);
    while (!quit) {
        const char *items[] = {"Start", "Profile"};
        const char *values[] = {NULL, NULL};
        struct ui_list l = {devices[dev].name, "Emulated device",
                            "X  Select    O  Back", items, values, 2, 0, devices[dev].accent};
        int row, light = 0;

        scan_profiles(dev);
        if (chosen >= name_count) chosen = 0;
        values[1] = names[chosen];
        if ((row = menu(&l)) < 0) return;
        if (row == 1) {
            const char *list[MAX_PROFILES];
            struct ui_list p = {"Profile", devices[dev].name, "X  Use profile    O  Back",
                                list, NULL, name_count, chosen, devices[dev].accent};
            for (i = 0; i < name_count; i++) list[i] = names[i];
            if ((row = menu(&p)) < 0) continue;
            chosen = row;
            remember(dev, chosen);
        }
        if (dev == DEV_DS4 || dev == DEV_DUALSENSE) {
            const char *yn[] = {"Yes", "No"};
            struct ui_list q = {"Show lighting?", "Show the lightbar colour as an arc on screen",
                                "X  Select    O  Back", yn, NULL, 2, 0, devices[dev].accent};
            if ((row = menu(&q)) < 0) continue;
            light = row == 0;
        }
        emulate(dev, chosen, light);
        for (i = 0; i < name_count; i++)
            if (!strcasecmp(names[i], last_profile[dev])) chosen = i;
    }
}

int main(int argc, char *argv[])
{
    const char *items[DEV_COUNT];
    char path[320];
    SceUID mod, th;
    int i, row = 0, status = 0;

    th = sceKernelCreateThread("callbacks", callback_thread, 0x11, 0x1000, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);

    strncpy(base_dir, argc > 0 ? argv[0] : "", sizeof base_dir - 1);
    {
        char *slash = strrchr(base_dir, '/');
        if (slash) slash[1] = 0;
        else base_dir[0] = 0;
    }

    sceDisplaySetMode(0, SCR_W, SCR_H);
    sceCtrlSetSamplingCycle(0);                 /* menus: once per frame */
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    snprintf(path, sizeof path, "%spadusb.prx", base_dir);
    mod = pspSdkLoadStartModule(path, PSP_MEMORY_PARTITION_KERNEL);
    if (mod < 0) {
        snprintf(path, sizeof path, "padusb.prx failed to load (%08X). Custom firmware required.", mod);
        message("Error", path);
        sceKernelExitGame();
        return 0;
    }

    load_setup();
    load_settings();
    for (i = 0; i < DEV_COUNT; i++) {
        items[i] = devices[order[i]].name;
        if ((int)order[i] == last_device) row = i;
    }
    while (!quit) {
        struct ui_list l = {"PSP Pad Emulator", "Choose a device   -   v" VERSION,
                            "X  Select    O  Exit", items, NULL, DEV_COUNT, row, 0x52C7E0};
        int r = menu(&l);
        if (r < 0) break;
        row = r;
        device_flow(order[r]);
    }

    padusbStop();
    sceKernelStopModule(mod, 0, NULL, &status, NULL);
    sceKernelUnloadModule(mod);
    sceKernelExitGame();
    return 0;
}
