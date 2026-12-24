// Blood's own window code only passes on the left mouse button. The system tells the program about the others too, so this
// stands between the two, passes everything on as it was, and notes the presses that would be left out.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { WAITING = 32, WAKE = 0x4f01 };

struct press {
    // As X counts them: 1 is the left one, which only counts when it's let go, 2 is the middle one, 3 the right one, and 8 and 9 go back and forward.
    int32_t button;
    int32_t x, y;
};

static struct press presses[WAITING];
static uint32_t added, taken;
static uint64_t window;
// How many pixels wide the window is, or 0 if places don't come in pixels.
static int32_t pixels;

// Programs without a window don't have these.
extern uint64_t blood_ui_post_event(uint64_t host, uint64_t kind, uint64_t mods, int64_t a, int64_t b)
    __attribute__((weak));

static void note(int32_t button, int32_t x, int32_t y)
{
    if(added - taken == WAITING) {
        return;
    }
    presses[added++ % WAITING] = (struct press){button, x, y};
    if(window && blood_ui_post_event) {
        blood_ui_post_event(window, WAKE, 0, 0, 0);
    }
}

// Everything here happens on the thread of the window.
void fy_pointer_window(uint64_t handle)
{
    window = handle;
}

// Gives the next press, with its place in 1/16 of a point if `width` is how many points wide the window is.
int32_t fy_pointer_take(float width, int32_t *x, int32_t *y)
{
    if(added == taken) {
        return 0;
    }
    const struct press p = presses[taken++ % WAITING];
    const float scale    = pixels > 0 && width > 0 ? (float)pixels / width : 1.0f;
    *x                   = (int32_t)((float)p.x / scale);
    *y                   = (int32_t)((float)p.y / scale);
    return p.button;
}

// X. The place and size are where the protocol has them.
typedef struct xcb_event xcb_event;

xcb_event *xcb_poll_for_event(void *connection)
{
    static xcb_event *(*real)(void *);
    if(!real) {
        *(void **)&real = dlsym(RTLD_NEXT, "xcb_poll_for_event");
    }
    if(!real) {
        return NULL;
    }
    xcb_event *event = real(connection);
    if(event) {
        const uint8_t *bytes = (const uint8_t *)event;
        const uint8_t type   = bytes[0] & 0x7f;
        const uint8_t button = bytes[1];
        if(type == 4 && (button == 2 || button == 3 || button == 8 || button == 9)) {
            int16_t at[2];
            memcpy(at, bytes + 24, sizeof at);
            note(button, at[0] * 16, at[1] * 16);
        }
        else if(type == 5 && button == 1) {
            int16_t at[2];
            memcpy(at, bytes + 24, sizeof at);
            note(button, at[0] * 16, at[1] * 16);
        }
        else if(type == 22) {
            uint16_t width;
            memcpy(&width, bytes + 20, sizeof width);
            pixels = width;
        }
    }
    return event;
}

// Wayland. What the window does with its pointer stays the same, but goes through here.
struct wl_proxy;
extern const char *wl_proxy_get_class(struct wl_proxy *proxy) __attribute__((weak));

typedef void (*any_function)(void);
typedef void (*enter_function)(void *, void *, uint32_t, void *, int32_t, int32_t);
typedef void (*motion_function)(void *, void *, uint32_t, int32_t, int32_t);
typedef void (*button_function)(void *, void *, uint32_t, uint32_t, uint32_t, uint32_t);

// The last ones only come with a later version than the window asks for.
enum { ENTER, LEAVE, MOTION, BUTTON, KNOWN = 9, ALL = 11 };
static any_function usual[ALL];
static any_function ours[ALL];
static int32_t at_x, at_y;

static void enter(void *data, void *pointer, uint32_t serial, void *surface, int32_t x, int32_t y)
{
    at_x = x;
    at_y = y;
    ((enter_function)usual[ENTER])(data, pointer, serial, surface, x, y);
}

static void motion(void *data, void *pointer, uint32_t time, int32_t x, int32_t y)
{
    at_x = x;
    at_y = y;
    ((motion_function)usual[MOTION])(data, pointer, time, x, y);
}

static void button(void *data, void *pointer, uint32_t serial, uint32_t time, uint32_t which, uint32_t state)
{
    ((button_function)usual[BUTTON])(data, pointer, serial, time, which, state);
    // There can be a second pointer that says the same.
    static uint32_t last;
    static int any;
    if(any && serial == last) {
        return;
    }
    any  = 1;
    last = serial;
    if(state != 1) {
        if(which == 0x110) {
            note(1, at_x / 16, at_y / 16);
        }
        return;
    }
    // Names from linux/input-event-codes.h: right, middle, side, extra, forward and back.
    const int32_t as_x = which == 0x111 ? 3 : which == 0x112 ? 2 : which == 0x113 || which == 0x116 ? 8 : which == 0x114 || which == 0x115 ? 9 : 0;
    if(as_x) {
        // They count in 1/256.
        note(as_x, at_x / 16, at_y / 16);
    }
}

int wl_proxy_add_listener(struct wl_proxy *proxy, any_function *listener, void *data)
{
    static int (*real)(struct wl_proxy *, any_function *, void *);
    if(!real) {
        *(void **)&real = dlsym(RTLD_NEXT, "wl_proxy_add_listener");
    }
    if(!real) {
        return -1;
    }
    if(listener && wl_proxy_get_class && strcmp(wl_proxy_get_class(proxy), "wl_pointer") == 0) {
        memcpy(usual, listener, KNOWN * sizeof *listener);
        memcpy(ours, usual, sizeof ours);
        if(usual[ENTER] && usual[MOTION] && usual[BUTTON]) {
            ours[ENTER]  = (any_function)enter;
            ours[MOTION] = (any_function)motion;
            ours[BUTTON] = (any_function)button;
        }
        return real(proxy, ours, data);
    }
    return real(proxy, listener, data);
}
