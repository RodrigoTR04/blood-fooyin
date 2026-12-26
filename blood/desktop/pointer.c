// Blood's own window code only passes on the left mouse button. The system tells the program about the others too, so this
// stands between the two, passes everything on as it was, and notes the presses that would be left out.
#define _GNU_SOURCE
#include "drops.h"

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

void fy_wake(void)
{
    if(window && blood_ui_post_event) {
        blood_ui_post_event(window, WAKE, 0, 0, 0);
    }
}

static void note(int32_t button, int32_t x, int32_t y)
{
    if(added - taken == WAITING) {
        return;
    }
    presses[added++ % WAITING] = (struct press){button, x, y};
    fy_wake();
}

// Wayland. The window calls itself what its title is, but the desktop finds its icon and its entry by another name.
struct wl_proxy;
struct wl_interface;
extern struct wl_proxy *wl_proxy_marshal_flags(struct wl_proxy *proxy, uint32_t opcode, const struct wl_interface *interface,
                                               uint32_t version, uint32_t flags, ...) __attribute__((weak));
extern uint32_t wl_proxy_get_version(struct wl_proxy *proxy) __attribute__((weak));
enum { SET_APP_ID = 3, SET_MAXIMIZED = 9 };
static struct wl_proxy *unnamed;
// Whether the window should be as large as it can be when it comes.
static int starts_large;

// Before there is a window.
void fy_pointer_maximise(void)
{
    starts_large = 1;
}

static void name_window(void)
{
    if(unnamed && wl_proxy_marshal_flags && wl_proxy_get_version) {
        wl_proxy_marshal_flags(unnamed, SET_APP_ID, NULL, wl_proxy_get_version(unnamed), 0, "org.fooyin.fooyin");
        if(starts_large) {
            wl_proxy_marshal_flags(unnamed, SET_MAXIMIZED, NULL, wl_proxy_get_version(unnamed), 0);
            starts_large = 0;
        }
        unnamed = NULL;
    }
}

// Everything here happens on the thread of the window.
void fy_pointer_window(uint64_t handle)
{
    window = handle;
    name_window();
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

// The time of the press of the left button that's held, on X. There, places are in pixels.
static uint32_t x_pressed;
static int32_t at_x, at_y;
static int is_outside(int32_t x, int32_t y);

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
    // Those about dragging aren't for the window.
    int about = 0;
    while(event && (about = fy_drops_event(connection, (uint8_t *)event)) == 1) {
        free(event);
        event = real(connection);
    }
    if(event && about != 2) {
        const uint8_t *bytes = (const uint8_t *)event;
        const uint8_t type   = bytes[0] & 0x7f;
        const uint8_t button = bytes[1];
        if(type == 4 && button == 1) {
            memcpy(&x_pressed, bytes + 4, sizeof x_pressed);
        }
        if((type == 6 || type == 5) && x_pressed) {
            int16_t at[2];
            memcpy(at, bytes + 24, sizeof at);
            at_x = at[0];
            at_y = at[1];
            if(type == 5 && button == 1) {
                x_pressed = 0;
            }
            else if(is_outside(at_x, at_y)) {
                fy_wake();
            }
        }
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

struct xcb_cookie { unsigned int sequence; };

// Before a window is shown, it's marked as one that takes files.
struct xcb_cookie xcb_map_window(void *connection, uint32_t id)
{
    static struct xcb_cookie (*real)(void *, uint32_t);
    if(!real) {
        *(void **)&real = dlsym(RTLD_NEXT, "xcb_map_window");
    }
    fy_drops_window(connection, id);
    if(starts_large) {
        fy_drops_maximise(connection, id);
        starts_large = 0;
    }
    // It's only told about its size once that changes.
    if(pixels == 0) {
        pixels = fy_drops_width();
    }
    return real ? real(connection, id) : (struct xcb_cookie){0};
}

// Wayland. What the window does with its pointer stays the same, but goes through here.
extern const char *wl_proxy_get_class(struct wl_proxy *proxy) __attribute__((weak));

typedef void (*enter_function)(void *, void *, uint32_t, void *, int32_t, int32_t);
typedef void (*motion_function)(void *, void *, uint32_t, int32_t, int32_t);
typedef void (*button_function)(void *, void *, uint32_t, uint32_t, uint32_t, uint32_t);

// The last ones only come with a later version than the window asks for.
enum { ENTER, LEAVE, MOTION, BUTTON, KNOWN = 9, ALL = 11 };
static any_function usual[ALL];
static any_function ours[ALL];
static void *usual_data, *usual_pointer, *on_surface;
static uint32_t pressed_with;

static void enter(void *data, void *pointer, uint32_t serial, void *surface, int32_t x, int32_t y)
{
    at_x          = x;
    at_y          = y;
    usual_data    = data;
    usual_pointer = pointer;
    on_surface    = surface;
    ((enter_function)usual[ENTER])(data, pointer, serial, surface, x, y);
}

// How big the window was when it was last asked whether the pointer has left it, in points.
static float wide, high;

static int is_outside(int32_t x, int32_t y)
{
    if(pixels > 0) {
        return wide > 0 && (x < 0 || y < 0 || x >= pixels || (float)y >= high * (float)pixels / wide);
    }
    return wide > 0 && (x < 0 || y < 0 || (float)x > wide * 256 || (float)y > high * 256);
}

// Whether the left button is held outside of the window, for one that can drag files out.
int32_t fy_pointer_outside(float width, float height)
{
    wide = width;
    high = height;
    name_window();
    return (pressed_with || x_pressed) && is_outside(at_x, at_y);
}

static void motion(void *data, void *pointer, uint32_t time, int32_t x, int32_t y)
{
    at_x = x;
    at_y = y;
    if(pressed_with && is_outside(x, y)) {
        fy_wake();
    }
    ((motion_function)usual[MOTION])(data, pointer, time, x, y);
}

static uint32_t last;

uint32_t fy_last_serial(void)
{
    return last;
}

static void button(void *data, void *pointer, uint32_t serial, uint32_t time, uint32_t which, uint32_t state)
{
    ((button_function)usual[BUTTON])(data, pointer, serial, time, which, state);
    // There can be a second pointer that says the same.
    static int any;
    if(any && serial == last) {
        return;
    }
    any  = 1;
    last = serial;
    if(which == 0x110) {
        pressed_with = state == 1 ? serial : 0;
    }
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

int wl_proxy_add_listener(struct wl_proxy *proxy, any_function *listener, void *data);

// While something's dragged, the pointer isn't told about, but what's dragged is. The window hears of that as of the pointer.
void fy_pointer_enter_as(void *surface, int32_t x, int32_t y)
{
    if(usual[ENTER] && usual_pointer) {
        enter(usual_data, usual_pointer, 0, surface, x, y);
    }
}

void fy_pointer_move_as(uint32_t time, int32_t x, int32_t y)
{
    if(usual[MOTION] && usual_pointer) {
        motion(usual_data, usual_pointer, time, x, y);
        // The version with frames only counts what's in one.
        if(usual[5]) {
            ((void (*)(void *, void *))usual[5])(usual_data, usual_pointer);
        }
    }
}

void fy_pointer_leave_as(void)
{
    if(usual[LEAVE] && usual_pointer) {
        ((void (*)(void *, void *, uint32_t, void *))usual[LEAVE])(usual_data, usual_pointer, 0, on_surface);
    }
}

// The system doesn't tell when the button that files are dragged out with is let go.
void fy_let_go(void)
{
    pressed_with = 0;
    x_pressed    = 0;
}

uint32_t fy_pressed_x(void)
{
    return x_pressed;
}

// The last press of the left button, which a drag has to name.
int fy_pressed(uint32_t *serial, void **surface)
{
    *serial  = pressed_with;
    *surface = on_surface;
    return pressed_with != 0 && on_surface;
}

int fy_add_listener(struct wl_proxy *proxy, any_function *listener, void *data)
{
    return wl_proxy_add_listener(proxy, listener, data);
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
            // Files can come before the pointer has ever been here.
            usual_data    = data;
            usual_pointer = proxy;
            ours[ENTER]  = (any_function)enter;
            ours[MOTION] = (any_function)motion;
            ours[BUTTON] = (any_function)button;
        }
        return real(proxy, ours, data);
    }
    if(listener && wl_proxy_get_class && strcmp(wl_proxy_get_class(proxy), "xdg_toplevel") == 0) {
        unnamed = proxy;
    }
    if(listener && wl_proxy_get_class) {
        listener = fy_drops_listen(proxy, wl_proxy_get_class(proxy), listener);
    }
    return real(proxy, listener, data);
}
