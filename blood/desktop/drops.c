// Dragging files from other programs into the window and out of it, which Blood's own window code doesn't know. What comes in
// is told to the window as if the pointer moved, so everything that can take a drop notices in its usual way.
#define _GNU_SOURCE
#include "drops.h"

#include <dlfcn.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { MOST = 1 << 20 };

static const char wanted[] = "text/uri-list";

// Whether files are held over the window, and what was let go here: the text, once it's all there.
static int over;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static char *dropped;
static size_t dropped_len;
// What's dragged out of here, while that goes on, and whether it came back.
static char *carried;
static int own_over;
static struct wl_proxy *source;
// The same on X.
static int x_carrying;
static int32_t x_carry(const uint8_t *text, uint64_t len);

static void keep(char *text, size_t len)
{
    pthread_mutex_lock(&lock);
    free(dropped);
    dropped     = text;
    dropped_len = len;
    pthread_mutex_unlock(&lock);
    fy_wake();
}

int32_t fy_pointer_over(void)
{
    return over ? (own_over ? 2 : 1) : source || x_carrying ? 3 : 0;
}

// Takes what was dropped, as lines of addresses, and gives how long that is. Without room for it, it stays.
int64_t fy_pointer_dropped(uint8_t *out, uint64_t room)
{
    pthread_mutex_lock(&lock);
    int64_t len = 0;
    if(dropped && room == 0) {
        len = (int64_t)dropped_len;
    }
    else if(dropped) {
        len = (int64_t)(dropped_len < room ? dropped_len : room);
        memcpy(out, dropped, (size_t)len);
        free(dropped);
        dropped = NULL;
    }
    pthread_mutex_unlock(&lock);
    return len;
}

// ---- Wayland ----

struct wl_interface;
extern struct wl_proxy *wl_proxy_marshal_flags(struct wl_proxy *, uint32_t, const struct wl_interface *, uint32_t, uint32_t, ...) __attribute__((weak));
extern uint32_t wl_proxy_get_version(struct wl_proxy *) __attribute__((weak));
extern struct wl_proxy *wl_proxy_get_display(struct wl_proxy *) __attribute__((weak));
extern void *wl_display_create_queue(void *) __attribute__((weak));
extern void wl_event_queue_destroy(void *) __attribute__((weak));
extern void *wl_proxy_create_wrapper(void *) __attribute__((weak));
extern void wl_proxy_wrapper_destroy(void *) __attribute__((weak));
extern void wl_proxy_set_queue(struct wl_proxy *, void *) __attribute__((weak));
extern int wl_display_roundtrip_queue(void *, void *) __attribute__((weak));
extern int wl_display_flush(void *) __attribute__((weak));
extern void wl_proxy_destroy(struct wl_proxy *) __attribute__((weak));

enum { DESTROY = 1 };

// Offers whose kinds have been told so far. There are never more than a few.
static struct { void *offer; int files; char picture[16]; } offers[8];
// The offer that's on the clipboard, if it has a picture, and which kind.
static void *clip_offer;
static char clip_kind[16];
static unsigned next_offer;
static any_function usual_offer[3], our_offer[3];
static any_function usual_device[6], our_device[6];
static struct wl_proxy *device, *manager;
static void *held;
static uint32_t entered;

static int has_files(void *offer)
{
    for(unsigned i = 0; i < 8; ++i) {
        if(offers[i].offer == offer) {
            return offers[i].files;
        }
    }
    return 0;
}

static void offer_kind(void *data, void *offer, const char *kind)
{
    for(unsigned i = 0; i < 8; ++i) {
        if(offers[i].offer == offer && kind && fy_picture_better(kind, offers[i].picture)) {
            strncpy(offers[i].picture, kind, sizeof offers[i].picture - 1);
        }
    }
    if(kind && strcmp(kind, wanted) == 0) {
        for(unsigned i = 0; i < 8; ++i) {
            if(offers[i].offer == offer) {
                offers[i].files = 1;
            }
        }
    }
    if(usual_offer[0]) {
        ((void (*)(void *, void *, const char *))usual_offer[0])(data, offer, kind);
    }
}

static void offer_other(void *data, void *offer, uint32_t what)
{
    (void)data; (void)offer; (void)what;
}

static void device_offer(void *data, void *dev, void *offer)
{
    offers[next_offer % 8].offer      = offer;
    offers[next_offer % 8].picture[0] = 0;
    offers[next_offer++ % 8].files = 0;
    if(usual_device[0]) {
        ((void (*)(void *, void *, void *))usual_device[0])(data, dev, offer);
    }
}

static void device_enter(void *data, void *dev, uint32_t serial, void *surface, int32_t x, int32_t y, void *offer)
{
    if(offer && has_files(offer) && wl_proxy_marshal_flags) {
        held     = offer;
        entered  = serial;
        over     = 1;
        own_over = source != NULL;
        const uint32_t version = wl_proxy_get_version(offer);
        wl_proxy_marshal_flags(offer, 0, NULL, version, 0, serial, wanted);
        if(version >= 3) {
            wl_proxy_marshal_flags(offer, 4, NULL, version, 0, 3u, 1u);
        }
        fy_pointer_enter_as(surface, x, y);
        fy_wake();
        return;
    }
    if(usual_device[1]) {
        ((void (*)(void *, void *, uint32_t, void *, int32_t, int32_t, void *))usual_device[1])(data, dev, serial, surface, x, y, offer);
    }
}

static void end_offer(int done)
{
    if(!held) {
        return;
    }
    const uint32_t version = wl_proxy_get_version(held);
    if(done && version >= 3) {
        wl_proxy_marshal_flags(held, 3, NULL, version, 0);
    }
    wl_proxy_marshal_flags(held, 2, NULL, version, DESTROY);
    for(unsigned i = 0; i < 8; ++i) {
        if(offers[i].offer == held) {
            offers[i].offer = NULL;
        }
    }
    held = NULL;
}

static void device_leave(void *data, void *dev)
{
    if(held) {
        end_offer(0);
        over = 0;
        fy_pointer_leave_as();
        fy_wake();
        return;
    }
    if(usual_device[2]) {
        ((void (*)(void *, void *))usual_device[2])(data, dev);
    }
}

static void device_motion(void *data, void *dev, uint32_t time, int32_t x, int32_t y)
{
    if(held) {
        fy_pointer_move_as(time, x, y);
        return;
    }
    if(usual_device[3]) {
        ((void (*)(void *, void *, uint32_t, int32_t, int32_t))usual_device[3])(data, dev, time, x, y);
    }
}

// Reads what the other program writes, however long that takes.
static void *read_all(void *arg)
{
    const int fd = (int)(intptr_t)arg;
    char *text   = NULL;
    size_t len = 0, room = 0;
    for(;;) {
        if(len == room) {
            room       = room ? room * 2 : 4096;
            char *more = room > MOST ? NULL : realloc(text, room);
            if(!more) {
                break;
            }
            text = more;
        }
        const ssize_t n = read(fd, text + len, room - len);
        if(n <= 0) {
            break;
        }
        len += (size_t)n;
    }
    close(fd);
    if(len > 0) {
        keep(text, len);
    }
    else {
        free(text);
        fy_wake();
    }
    return NULL;
}

static void start_reading(int fd)
{
    pthread_t thread;
    if(pthread_create(&thread, NULL, read_all, (void *)(intptr_t)fd) == 0) {
        pthread_detach(thread);
    }
    else {
        close(fd);
    }
}

static void device_drop(void *data, void *dev)
{
    if(held) {
        over = 0;
        if(carried) {
            // It's from here, so there's nothing to ask for.
            keep(strdup(carried), strlen(carried));
        }
        else {
            int ends[2];
            if(pipe2(ends, O_CLOEXEC) == 0) {
                wl_proxy_marshal_flags(held, 1, NULL, wl_proxy_get_version(held), 0, wanted, ends[1]);
                if(wl_display_flush && wl_proxy_get_display) {
                    wl_display_flush(wl_proxy_get_display(dev));
                }
                close(ends[1]);
                start_reading(ends[0]);
            }
        }
        // The files are named by their places, so the other side has nothing left to do.
        end_offer(1);
        fy_wake();
        return;
    }
    if(usual_device[4]) {
        ((void (*)(void *, void *))usual_device[4])(data, dev);
    }
}

static void device_selection(void *data, void *dev, void *offer)
{
    clip_offer = NULL;
    for(unsigned i = 0; i < 8; ++i) {
        if(offer && offers[i].offer == offer && offers[i].picture[0]) {
            clip_offer = offer;
            memcpy(clip_kind, offers[i].picture, sizeof clip_kind);
        }
    }
    if(usual_device[5]) {
        ((void (*)(void *, void *, void *))usual_device[5])(data, dev, offer);
    }
}

// Gives what listens instead, for those that matter here.
any_function *fy_drops_listen(struct wl_proxy *proxy, const char *kind, any_function *listener)
{
    if(!listener) {
        return listener;
    }
    if(strcmp(kind, "wl_data_offer") == 0) {
        // Before version 3 there's only the first.
        memcpy(usual_offer, listener, sizeof *listener);
        our_offer[0] = (any_function)offer_kind;
        our_offer[1] = our_offer[2] = (any_function)offer_other;
        return our_offer;
    }
    if(strcmp(kind, "wl_data_device") == 0) {
        device = proxy;
        memcpy(usual_device, listener, sizeof usual_device);
        our_device[0] = (any_function)device_offer;
        our_device[1] = (any_function)device_enter;
        our_device[2] = (any_function)device_leave;
        our_device[3] = (any_function)device_motion;
        our_device[4] = (any_function)device_drop;
        our_device[5] = (any_function)device_selection;
        return our_device;
    }
    return listener;
}

static void source_target(void *data, void *src, const char *kind)
{
    (void)data; (void)src; (void)kind;
}

// Writes on a thread, since the other side may be slow to read.
struct sending { int fd; char *text; };
static void *write_all(void *arg)
{
    struct sending *s = arg;
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &set, NULL);
    size_t at = 0, len = strlen(s->text);
    while(at < len) {
        const ssize_t n = write(s->fd, s->text + at, len - at);
        if(n <= 0) {
            break;
        }
        at += (size_t)n;
    }
    close(s->fd);
    free(s->text);
    free(s);
    return NULL;
}

static void source_send(void *data, void *src, const char *kind, int32_t fd)
{
    (void)data; (void)src; (void)kind;
    struct sending *s = carried ? malloc(sizeof *s) : NULL;
    pthread_t thread;
    if(!s) {
        close(fd);
        return;
    }
    s->fd   = fd;
    s->text = strdup(carried);
    if(pthread_create(&thread, NULL, write_all, s) == 0) {
        pthread_detach(thread);
    }
    else {
        close(fd);
        free(s->text);
        free(s);
    }
}

static void source_end(void *data, void *src)
{
    (void)data;
    if(src == source) {
        wl_proxy_marshal_flags(source, 1, NULL, wl_proxy_get_version(source), DESTROY);
        source = NULL;
        free(carried);
        carried  = NULL;
        own_over = 0;
        fy_wake();
    }
}

static void source_performed(void *data, void *src)
{
    (void)data; (void)src;
}

static void source_action(void *data, void *src, uint32_t action)
{
    (void)data; (void)src; (void)action;
}

static any_function source_listener[6] = {(any_function)source_target, (any_function)source_send, (any_function)source_end,
                                          (any_function)source_performed, (any_function)source_end, (any_function)source_action};

static void found_global(void *data, void *registry, uint32_t name, const char *kind, uint32_t version)
{
    (void)data;
    if(!manager && strcmp(kind, "wl_data_device_manager") == 0) {
        const struct wl_interface *face = dlsym(RTLD_DEFAULT, "wl_data_device_manager_interface");
        if(face) {
            const uint32_t use = version < 3 ? version : 3;
            manager            = wl_proxy_marshal_flags(registry, 0, face, use, 0, name, kind, use, NULL);
        }
    }
}

static void lost_global(void *data, void *registry, uint32_t name)
{
    (void)data; (void)registry; (void)name;
}

static void find_manager(struct wl_proxy *display)
{
    static any_function listener[2] = {(any_function)found_global, (any_function)lost_global};
    const struct wl_interface *face = dlsym(RTLD_DEFAULT, "wl_registry_interface");
    if(manager || !face || !wl_display_create_queue || !wl_proxy_create_wrapper || !wl_display_roundtrip_queue) {
        return;
    }
    // On a queue of its own, so that nothing else is told anything in the middle of this.
    void *queue             = wl_display_create_queue(display);
    struct wl_proxy *around = wl_proxy_create_wrapper(display);
    wl_proxy_set_queue(around, queue);
    struct wl_proxy *registry = wl_proxy_marshal_flags(around, 1, face, 1, 0, NULL);
    wl_proxy_wrapper_destroy(around);
    fy_add_listener(registry, listener, NULL);
    wl_display_roundtrip_queue(display, queue);
    wl_proxy_destroy(registry);
    if(manager) {
        wl_proxy_set_queue(manager, NULL);
    }
    wl_event_queue_destroy(queue);
}

// Starts dragging files out of the window, named by lines of addresses. Gives whether that worked.
int32_t fy_pointer_carry(const uint8_t *text, uint64_t len)
{
    uint32_t serial = 0;
    void *surface   = NULL;
    if(!device && len <= MOST && fy_pressed_x()) {
        return x_carry(text, len);
    }
    if(!device || !wl_proxy_marshal_flags || !wl_proxy_get_display || source || len > MOST || !fy_pressed(&serial, &surface)) {
        return 0;
    }
    fy_let_go();
    struct wl_proxy *display = wl_proxy_get_display(device);
    find_manager(display);
    const struct wl_interface *face = dlsym(RTLD_DEFAULT, "wl_data_source_interface");
    if(!manager || !face) {
        return 0;
    }
    const uint32_t version = wl_proxy_get_version(manager);
    source                 = wl_proxy_marshal_flags(manager, 0, face, version, 0, NULL);
    if(!source) {
        return 0;
    }
    free(carried);
    carried = strndup((const char *)text, len);
    fy_add_listener(source, source_listener, NULL);
    wl_proxy_marshal_flags(source, 0, NULL, version, 0, wanted);
    if(version >= 3) {
        wl_proxy_marshal_flags(source, 2, NULL, version, 0, 1u);
    }
    wl_proxy_marshal_flags(device, 0, NULL, wl_proxy_get_version(device), 0, source, surface, NULL, serial);
    wl_display_flush(display);
    return 1;
}

static struct wl_proxy *clip_source;

static void clip_send(void *data, void *src, const char *kind, int32_t fd)
{
    (void)data; (void)src;
    fy_picture_send(kind, fd);
}

static void clip_end(void *data, void *src)
{
    (void)data;
    if(src == clip_source) {
        wl_proxy_marshal_flags(clip_source, 1, NULL, wl_proxy_get_version(clip_source), DESTROY);
        clip_source = NULL;
    }
}

static any_function clip_listener[6] = {(any_function)source_target, (any_function)clip_send, (any_function)clip_end,
                                        (any_function)source_performed, (any_function)source_performed, (any_function)source_action};

int fy_offer_pictures(const char *const *names, int count)
{
    const uint32_t serial = fy_last_serial();
    if(!device || !serial || !wl_proxy_marshal_flags || !wl_proxy_get_display) {
        return 0;
    }
    struct wl_proxy *display = wl_proxy_get_display(device);
    find_manager(display);
    const struct wl_interface *face = dlsym(RTLD_DEFAULT, "wl_data_source_interface");
    if(!manager || !face) {
        return 0;
    }
    struct wl_proxy *new = wl_proxy_marshal_flags(manager, 0, face, wl_proxy_get_version(manager), 0, NULL);
    if(!new) {
        return 0;
    }
    fy_add_listener(new, clip_listener, NULL);
    for(int i = 0; i < count; ++i) {
        wl_proxy_marshal_flags(new, 0, NULL, wl_proxy_get_version(new), 0, names[i]);
    }
    // The one before is told that it's over.
    struct wl_proxy *old = clip_source;
    clip_source          = new;
    wl_proxy_marshal_flags(device, 1, NULL, wl_proxy_get_version(device), 0, new, serial);
    if(old) {
        wl_proxy_marshal_flags(old, 1, NULL, wl_proxy_get_version(old), DESTROY);
    }
    wl_display_flush(display);
    return 1;
}

int fy_take_picture(void)
{
    int ends[2];
    if(!clip_offer || !device || pipe2(ends, O_CLOEXEC) != 0) {
        return 0;
    }
    wl_proxy_marshal_flags(clip_offer, 1, NULL, wl_proxy_get_version(clip_offer), 0, clip_kind, ends[1]);
    wl_display_flush(wl_proxy_get_display(device));
    close(ends[1]);
    fy_picture_read(ends[0]);
    return 1;
}

// ---- X ----

struct xcb_cookie { unsigned int sequence; };
struct atom_reply { uint8_t type, pad; uint16_t sequence; uint32_t length, atom; };
extern struct xcb_cookie xcb_intern_atom(void *, uint8_t, uint16_t, const char *) __attribute__((weak));
extern struct atom_reply *xcb_intern_atom_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern struct xcb_cookie xcb_change_property(void *, uint8_t, uint32_t, uint32_t, uint32_t, uint8_t, uint32_t, const void *) __attribute__((weak));
extern struct xcb_cookie xcb_send_event(void *, uint8_t, uint32_t, uint32_t, const char *) __attribute__((weak));
extern struct xcb_cookie xcb_convert_selection(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern struct xcb_cookie xcb_get_property(void *, uint8_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern void *xcb_get_property_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern void *xcb_get_property_value(const void *) __attribute__((weak));
extern int xcb_get_property_value_length(const void *) __attribute__((weak));
extern int xcb_flush(void *) __attribute__((weak));
extern struct xcb_cookie xcb_set_selection_owner(void *, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern struct xcb_cookie xcb_get_geometry(void *, uint32_t) __attribute__((weak));
extern void *xcb_get_geometry_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern struct xcb_cookie xcb_translate_coordinates(void *, uint32_t, uint32_t, int16_t, int16_t) __attribute__((weak));
extern void *xcb_translate_coordinates_reply(void *, struct xcb_cookie, void **) __attribute__((weak));

enum { AWARE, ENTER, POSITION, STATUS, LEAVE, DROP, FINISHED, SELECTION, COPY, LIST, KINDS, HERE, TARGETS, ATOMS };
static const char *const names[ATOMS] = {"XdndAware", "XdndEnter", "XdndPosition", "XdndStatus", "XdndLeave", "XdndDrop", "XdndFinished",
                                         "XdndSelection", "XdndActionCopy", "text/uri-list", "XdndTypeList", "FOOYIN_DROPPED", "TARGETS"};
static uint32_t atoms[ATOMS];
static uint32_t our_window, root, other;
static int16_t root_x, root_y;
static int fits;
static void *x_connection;

static uint32_t read32(const uint8_t *at)
{
    uint32_t x;
    memcpy(&x, at, sizeof x);
    return x;
}

static void tell_other(void *connection, uint32_t type, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    uint8_t event[32] = {33, 32};
    const uint32_t rest[7] = {other, type, our_window, a, b, c, d};
    memcpy(event + 4, rest, sizeof rest);
    xcb_send_event(connection, 0, other, 0, (const char *)event);
    xcb_flush(connection);
}

void fy_drops_window(void *connection, uint32_t id)
{
    if(our_window == id || !xcb_intern_atom || !xcb_change_property) {
        return;
    }
    our_window   = id;
    x_connection = connection;
    for(int i = 0; i < ATOMS; ++i) {
        struct atom_reply *r = xcb_intern_atom_reply(connection, xcb_intern_atom(connection, 0, (uint16_t)strlen(names[i]), names[i]), NULL);
        atoms[i]             = r ? r->atom : 0;
        free(r);
    }
    const uint32_t version = 5;
    xcb_change_property(connection, 0, id, atoms[AWARE], 4, 32, 1, &version);
    xcb_flush(connection);
}

// Has a window that isn't there yet come as large as it can be.
void fy_drops_maximise(void *connection, uint32_t id)
{
    if(!xcb_intern_atom || !xcb_change_property) {
        return;
    }
    static const char *const wanted[] = {"_NET_WM_STATE", "_NET_WM_STATE_MAXIMIZED_VERT", "_NET_WM_STATE_MAXIMIZED_HORZ"};
    uint32_t found[3] = {0};
    for(int i = 0; i < 3; ++i) {
        struct atom_reply *r = xcb_intern_atom_reply(connection, xcb_intern_atom(connection, 0, (uint16_t)strlen(wanted[i]), wanted[i]), NULL);
        found[i]             = r ? r->atom : 0;
        free(r);
    }
    if(found[0]) {
        xcb_change_property(connection, 0, id, found[0], 4, 32, 2, found + 1);
    }
}

int fy_on_x(void)
{
    return our_window != 0;
}

// Finds where the window is on the screen.
static void find_place(void *connection)
{
    uint8_t *shape = xcb_get_geometry_reply(connection, xcb_get_geometry(connection, our_window), NULL);
    if(!shape) {
        return;
    }
    root = read32(shape + 8);
    free(shape);
    uint8_t *place = xcb_translate_coordinates_reply(connection, xcb_translate_coordinates(connection, our_window, root, 0, 0), NULL);
    if(place) {
        memcpy(&root_x, place + 12, sizeof root_x);
        memcpy(&root_y, place + 14, sizeof root_y);
        free(place);
    }
}

// How many pixels wide the window is.
int32_t fy_drops_width(void)
{
    uint16_t width = 0;
    uint8_t *shape = our_window && xcb_get_geometry_reply ? xcb_get_geometry_reply(x_connection, xcb_get_geometry(x_connection, our_window), NULL) : NULL;
    if(shape) {
        memcpy(&width, shape + 16, sizeof width);
        free(shape);
    }
    return width;
}

static int lists_files(void *connection, const uint8_t *event)
{
    if(!(read32(event + 16) & 1)) {
        return read32(event + 20) == atoms[LIST] || read32(event + 24) == atoms[LIST] || read32(event + 28) == atoms[LIST];
    }
    void *r = xcb_get_property_reply(connection, xcb_get_property(connection, 0, other, atoms[KINDS], 0, 0, 1024), NULL);
    int any = 0;
    if(r) {
        const uint8_t *all = xcb_get_property_value(r);
        for(int i = 0; i + 4 <= xcb_get_property_value_length(r); i += 4) {
            any |= read32(all + i) == atoms[LIST];
        }
        free(r);
    }
    return any;
}

// Dragging out. The window the pointer is on and which version of this it speaks, whether it wants the files, and whether it
// still has to answer about the last place, with a newer one if there's one by now.
static uint32_t target, target_version, x_time;
static int accepts, unanswered, x_let_go;
static uint32_t next_place;
static int has_next;

static void tell_window(void *connection, uint32_t to, uint32_t type, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const uint32_t before = other;
    other                 = to;
    tell_other(connection, type, a, b, c, d);
    other = before;
}

// Which version of dragging a window speaks, or 0.
static uint32_t speaks(void *connection, uint32_t id)
{
    uint32_t version = 0;
    void *r          = xcb_get_property_reply(connection, xcb_get_property(connection, 0, id, atoms[AWARE], 0, 0, 1), NULL);
    if(r) {
        if(xcb_get_property_value_length(r) >= 4) {
            version = read32(xcb_get_property_value(r));
        }
        free(r);
    }
    return version > 5 ? 5 : version;
}

// The window at a place on the screen that things can be dropped on.
static uint32_t window_at(void *connection, int16_t x, int16_t y, uint32_t *version)
{
    uint32_t at = root;
    for(int depth = 0; depth < 32; ++depth) {
        uint8_t *r = xcb_translate_coordinates_reply(connection, xcb_translate_coordinates(connection, root, at, x, y), NULL);
        if(!r) {
            return 0;
        }
        const uint32_t child = read32(r + 8);
        free(r);
        if(!child || child == at) {
            return 0;
        }
        at       = child;
        *version = speaks(connection, at);
        if(*version >= 3) {
            return at;
        }
    }
    return 0;
}

static void end_carry(void)
{
    if(x_carrying) {
        x_carrying = 0;
        target     = 0;
        own_over   = 0;
        fy_wake();
    }
}

static void tell_place(void *connection)
{
    tell_window(connection, target, atoms[POSITION], 0, next_place, x_time, atoms[COPY]);
    unanswered = 1;
    has_next   = 0;
}

static int32_t x_carry(const uint8_t *text, uint64_t len)
{
    if(!x_connection || !atoms[SELECTION] || !xcb_set_selection_owner || x_carrying) {
        return 0;
    }
    x_time = fy_pressed_x();
    find_place(x_connection);
    free(carried);
    carried = strndup((const char *)text, len);
    if(!carried) {
        return 0;
    }
    xcb_set_selection_owner(x_connection, our_window, atoms[SELECTION], x_time);
    xcb_flush(x_connection);
    fy_let_go();
    x_carrying = 1;
    target = target_version = 0;
    accepts = unanswered = has_next = x_let_go = 0;
    return 1;
}

static void drop_or_leave(void *connection)
{
    if(target && accepts) {
        tell_window(connection, target, atoms[DROP], 0, x_time, 0, 0);
    }
    else if(target) {
        tell_window(connection, target, atoms[LEAVE], 0, 0, 0, 0);
    }
    end_carry();
}

// The pointer moves while files are dragged out of here. Gives 1 if the window shouldn't hear of it.
static int carry_moves(void *connection, const uint8_t *event)
{
    x_time = read32(event + 4);
    int16_t at[2];
    memcpy(at, event + 20, sizeof at);
    uint32_t version   = 0;
    const uint32_t now = window_at(connection, at[0], at[1], &version);
    if(now != target) {
        if(target && target != our_window) {
            tell_window(connection, target, atoms[LEAVE], 0, 0, 0, 0);
        }
        target         = now;
        target_version = version;
        accepts = unanswered = has_next = 0;
        if(target && target != our_window) {
            tell_window(connection, target, atoms[ENTER], version << 24, atoms[LIST], 0, 0);
        }
        const int own = target == our_window;
        if(own != own_over) {
            over = own_over = own;
            fy_wake();
        }
    }
    if(target == our_window) {
        return 0;
    }
    if(target) {
        next_place = (uint32_t)(uint16_t)at[0] << 16 | (uint16_t)at[1];
        if(unanswered) {
            has_next = 1;
        }
        else {
            tell_place(connection);
        }
    }
    return 1;
}

// Gives what's dragged to who asks for it.
static void give_selection(void *connection, const uint8_t *event)
{
    const uint32_t who = read32(event + 12), kind = read32(event + 20);
    uint32_t where = read32(event + 24);
    if(!where) {
        where = kind;
    }
    if(kind == atoms[TARGETS]) {
        xcb_change_property(connection, 0, who, where, 4, 32, 1, &atoms[LIST]);
    }
    else if(kind == atoms[LIST] && carried) {
        const size_t len = strlen(carried);
        // One request only holds so much.
        for(size_t at = 0; at < len || at == 0; at += 1 << 16) {
            const size_t part = len - at < 1 << 16 ? len - at : 1 << 16;
            xcb_change_property(connection, at ? 2 : 0, who, where, kind, 8, (uint32_t)part, carried + at);
        }
    }
    else {
        where = 0;
    }
    uint8_t answer[32]     = {31};
    const uint32_t rest[5] = {read32(event + 4), who, read32(event + 16), kind, where};
    memcpy(answer + 4, rest, sizeof rest);
    xcb_send_event(connection, 0, who, 0, (const char *)answer);
    xcb_flush(connection);
}

// What matters while files are dragged out. Gives 1 if the window shouldn't hear of it.
static int carry_event(void *connection, const uint8_t *event)
{
    const uint8_t type = event[0] & 0x7f;
    if(type == 30 && read32(event + 16) == atoms[SELECTION]) {
        give_selection(connection, event);
        return 1;
    }
    if(!x_carrying) {
        return 0;
    }
    if(type == 6) {
        return x_let_go || carry_moves(connection, event);
    }
    if(type == 5 && event[1] == 1) {
        x_time = read32(event + 4);
        if(target == our_window) {
            // It's from here, so there's nothing to ask for.
            keep(strdup(carried), strlen(carried));
            over = 0;
            end_carry();
        }
        else if(unanswered) {
            x_let_go = 1;
        }
        else {
            drop_or_leave(connection);
        }
        return 0;
    }
    if(type == 33 && event[1] == 32 && read32(event + 8) == atoms[STATUS]) {
        if(read32(event + 12) == target) {
            accepts    = read32(event + 16) & 1;
            unanswered = 0;
            if(x_let_go) {
                drop_or_leave(connection);
            }
            else if(has_next) {
                tell_place(connection);
            }
        }
        return 1;
    }
    return 0;
}

// Looks at an event before the window does. Gives 1 if it's not for that, and 2 if it was made into a move of the pointer.
int fy_drops_event(void *connection, uint8_t *event)
{
    const uint8_t type = event[0] & 0x7f;
    if(!our_window || !atoms[ENTER]) {
        return 0;
    }
    if(carry_event(connection, event)) {
        return 1;
    }
    if(type == 33 && event[1] == 32 && (read32(event + 8) == atoms[FINISHED] || read32(event + 8) == atoms[STATUS])) {
        return 1;
    }
    if(type == 31 && read32(event + 12) == atoms[SELECTION]) {
        void *r = xcb_get_property_reply(connection, xcb_get_property(connection, 1, our_window, atoms[HERE], 0, 0, MOST / 4), NULL);
        if(r) {
            const int len = xcb_get_property_value_length(r);
            char *text    = len > 0 ? malloc((size_t)len) : NULL;
            if(text) {
                memcpy(text, xcb_get_property_value(r), (size_t)len);
                keep(text, (size_t)len);
            }
            free(r);
        }
        tell_other(connection, atoms[FINISHED], 1, atoms[COPY], 0, 0);
        return 1;
    }
    if(type != 33 || event[1] != 32) {
        return 0;
    }
    const uint32_t what = read32(event + 8);
    if(what == atoms[ENTER]) {
        other = read32(event + 12);
        fits  = lists_files(connection, event);
        find_place(connection);
        return 1;
    }
    if(what == atoms[POSITION]) {
        other              = read32(event + 12);
        const uint32_t at  = read32(event + 20);
        const uint32_t now = read32(event + 24);
        tell_other(connection, atoms[STATUS], fits ? 3 : 2, 0, 0, fits ? atoms[COPY] : 0);
        if(!fits) {
            return 1;
        }
        over = 1;
        fy_wake();
        // The same event with the place of the pointer in it.
        const int16_t x = (int16_t)(at >> 16), y = (int16_t)(at & 0xffff);
        const int16_t places[4] = {x, y, (int16_t)(x - root_x), (int16_t)(y - root_y)};
        memset(event, 0, 32);
        event[0]             = 6;
        const uint32_t ids[4] = {now, root, our_window, 0};
        memcpy(event + 4, ids, sizeof ids);
        memcpy(event + 20, places, sizeof places);
        event[30] = 1;
        return 2;
    }
    if(what == atoms[LEAVE]) {
        over = 0;
        fy_wake();
        return 1;
    }
    if(what == atoms[DROP]) {
        over = 0;
        if(fits) {
            xcb_convert_selection(connection, our_window, atoms[SELECTION], atoms[LIST], atoms[HERE], read32(event + 20));
            xcb_flush(connection);
        }
        else {
            tell_other(connection, atoms[FINISHED], 0, 0, 0, 0);
        }
        fy_wake();
        return 1;
    }
    return 0;
}
