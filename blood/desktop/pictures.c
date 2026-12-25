// Pictures on the clipboard, which Blood's own only has text for. On Wayland this goes through the window's connection, and on
// X through one of its own, with a thread that answers whoever wants the picture.
#define _GNU_SOURCE
#include "drops.h"

#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { MOST = 100 << 20, KINDS = 5 };
// The first of these that there is gets taken.
static const char *const kinds[KINDS] = {"image/png", "image/jpeg", "image/webp", "image/bmp", "image/gif"};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
// What was copied here: as it is, with its kind, and as a PNG if that's another one.
struct piece { uint8_t *data; size_t len; int kind; };
static struct piece ours[2];
// What was pasted, once it's all there. `came` is 2 if there's no picture.
static uint8_t *pasted;
static size_t pasted_len;
static int came;

static int kind_of(const uint8_t *d, size_t len)
{
    if(len > 12 && !memcmp(d, "\x89PNG", 4)) return 0;
    if(len > 12 && d[0] == 0xff && d[1] == 0xd8) return 1;
    if(len > 12 && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WEBP", 4)) return 2;
    if(len > 12 && !memcmp(d, "BM", 2)) return 3;
    return 4;
}

static void give(uint8_t *data, size_t len)
{
    pthread_mutex_lock(&lock);
    free(pasted);
    pasted     = data;
    pasted_len = len;
    came       = data && len ? 1 : 2;
    pthread_mutex_unlock(&lock);
    fy_wake();
}

// A copy of what's ours of a kind, or nothing.
static uint8_t *piece_of(int kind, size_t *len)
{
    uint8_t *out = NULL;
    pthread_mutex_lock(&lock);
    for(int i = 0; i < 2 && !out; ++i) {
        if(ours[i].data && ours[i].kind == kind && (out = malloc(ours[i].len))) {
            memcpy(out, ours[i].data, ours[i].len);
            *len = ours[i].len;
        }
    }
    pthread_mutex_unlock(&lock);
    return out;
}

static int kind_named(const char *name)
{
    for(int i = 0; i < KINDS; ++i) {
        if(!strcmp(name, kinds[i])) {
            return i;
        }
    }
    return -1;
}

// ---- Wayland ----

struct pipe_end { int fd; uint8_t *data; size_t len; };

static void *write_all(void *arg)
{
    struct pipe_end *p = arg;
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &set, NULL);
    for(size_t at = 0; at < p->len;) {
        const ssize_t n = write(p->fd, p->data + at, p->len - at);
        if(n <= 0) {
            break;
        }
        at += (size_t)n;
    }
    close(p->fd);
    free(p->data);
    free(p);
    return NULL;
}

void fy_picture_send(const char *kind, int32_t fd)
{
    struct pipe_end *p = malloc(sizeof *p);
    pthread_t thread;
    const int k = kind ? kind_named(kind) : -1;
    if(p) {
        p->fd   = fd;
        p->len  = 0;
        p->data = k >= 0 ? piece_of(k, &p->len) : NULL;
        if(pthread_create(&thread, NULL, write_all, p) == 0) {
            pthread_detach(thread);
            return;
        }
        free(p->data);
        free(p);
    }
    close(fd);
}

static void *read_all(void *arg)
{
    const int fd  = (int)(intptr_t)arg;
    uint8_t *data = NULL;
    size_t len = 0, room = 0;
    for(;;) {
        if(len == room) {
            room          = room ? room * 2 : 1 << 16;
            uint8_t *more = room > MOST ? NULL : realloc(data, room);
            if(!more) {
                len = 0;
                break;
            }
            data = more;
        }
        const ssize_t n = read(fd, data + len, room - len);
        if(n <= 0) {
            break;
        }
        len += (size_t)n;
    }
    close(fd);
    give(data, len);
    return NULL;
}

// Which of two kinds there are is better, by their names. The second can be nothing.
int fy_picture_better(const char *kind, const char *than)
{
    const int k = kind ? kind_named(kind) : -1;
    return k >= 0 && (!than || !*than || k < kind_named(than));
}

void fy_picture_read(int fd)
{
    pthread_t thread;
    if(pthread_create(&thread, NULL, read_all, (void *)(intptr_t)fd) == 0) {
        pthread_detach(thread);
    }
    else {
        close(fd);
        give(NULL, 0);
    }
}

// ---- X ----

struct xcb_cookie { unsigned int sequence; };
struct atom_reply { uint8_t type, pad; uint16_t sequence; uint32_t length, atom; };
extern void *xcb_connect(const char *, int *) __attribute__((weak));
extern int xcb_connection_has_error(void *) __attribute__((weak));
extern int xcb_get_file_descriptor(void *) __attribute__((weak));
extern const uint8_t *xcb_get_setup(void *) __attribute__((weak));
extern uint32_t xcb_generate_id(void *) __attribute__((weak));
extern struct xcb_cookie xcb_create_window(void *, uint8_t, uint32_t, uint32_t, int16_t, int16_t, uint16_t, uint16_t, uint16_t, uint16_t, uint32_t, uint32_t, const void *) __attribute__((weak));
extern struct xcb_cookie xcb_intern_atom(void *, uint8_t, uint16_t, const char *) __attribute__((weak));
extern struct atom_reply *xcb_intern_atom_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern uint8_t *xcb_wait_for_event(void *) __attribute__((weak));
extern uint8_t *xcb_poll_for_queued_event(void *) __attribute__((weak));
extern struct xcb_cookie xcb_change_property(void *, uint8_t, uint32_t, uint32_t, uint32_t, uint8_t, uint32_t, const void *) __attribute__((weak));
extern struct xcb_cookie xcb_delete_property(void *, uint32_t, uint32_t) __attribute__((weak));
extern struct xcb_cookie xcb_send_event(void *, uint8_t, uint32_t, uint32_t, const char *) __attribute__((weak));
extern struct xcb_cookie xcb_convert_selection(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern struct xcb_cookie xcb_set_selection_owner(void *, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern struct xcb_cookie xcb_get_property(void *, uint8_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) __attribute__((weak));
extern uint8_t *xcb_get_property_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern void *xcb_get_property_value(const void *) __attribute__((weak));
extern int xcb_get_property_value_length(const void *) __attribute__((weak));
extern int xcb_flush(void *) __attribute__((weak));

enum { CLIPBOARD = KINDS, TARGETS, INCR, HERE, ATOMS };
static uint32_t atoms[ATOMS], window;
static void *connection;
// What comes in pieces.
static uint8_t *coming;
static size_t coming_len;
static int in_pieces;

static uint32_t read32(const uint8_t *at)
{
    uint32_t x;
    memcpy(&x, at, sizeof x);
    return x;
}

static void answer(const uint8_t *event)
{
    const uint32_t who = read32(event + 12), kind = read32(event + 20);
    uint32_t where = read32(event + 24) ? read32(event + 24) : kind;
    if(kind == atoms[TARGETS]) {
        uint32_t all[3] = {atoms[TARGETS]};
        int count       = 1;
        pthread_mutex_lock(&lock);
        for(int i = 0; i < 2; ++i) {
            if(ours[i].data) {
                all[count++] = atoms[ours[i].kind];
            }
        }
        pthread_mutex_unlock(&lock);
        xcb_change_property(connection, 0, who, where, 4, 32, (uint32_t)count, all);
    }
    else {
        size_t len    = 0;
        uint8_t *data = NULL;
        for(int k = 0; k < KINDS && !data; ++k) {
            if(kind == atoms[k]) {
                data = piece_of(k, &len);
            }
        }
        // One request only holds so much.
        for(size_t at = 0; data && at < len; at += 1 << 16) {
            const size_t part = len - at < 1 << 16 ? len - at : 1 << 16;
            xcb_change_property(connection, at ? 2 : 0, who, where, kind, 8, (uint32_t)part, data + at);
        }
        if(!data) {
            where = 0;
        }
        free(data);
    }
    uint8_t reply[32]      = {31};
    const uint32_t rest[5] = {read32(event + 4), who, read32(event + 16), kind, where};
    memcpy(reply + 4, rest, sizeof rest);
    xcb_send_event(connection, 0, who, 0, (const char *)reply);
    xcb_flush(connection);
}

// Takes the next piece. Gives how long it was, or -1 if it's one of many.
static int64_t take_piece(void)
{
    uint8_t *r = xcb_get_property_reply(connection, xcb_get_property(connection, 1, window, atoms[HERE], 0, 0, MOST / 4), NULL);
    if(!r) {
        return 0;
    }
    int64_t len = xcb_get_property_value_length(r);
    if(read32(r + 8) == atoms[INCR]) {
        free(r);
        return -1;
    }
    uint8_t *more = len > 0 && coming_len + (size_t)len < MOST ? realloc(coming, coming_len + (size_t)len) : NULL;
    if(more) {
        coming = more;
        memcpy(coming + coming_len, xcb_get_property_value(r), (size_t)len);
        coming_len += (size_t)len;
    }
    free(r);
    return len;
}

static void hand_over(void)
{
    give(coming, coming_len);
    coming     = NULL;
    coming_len = 0;
    in_pieces  = 0;
}

static void arrived(const uint8_t *event)
{
    const uint32_t kind = read32(event + 16), where = read32(event + 20);
    if(!where) {
        give(NULL, 0);
        return;
    }
    if(kind != atoms[TARGETS]) {
        if(take_piece() < 0) {
            in_pieces = 1;
            xcb_flush(connection);
            return;
        }
        hand_over();
        return;
    }
    uint8_t *r = xcb_get_property_reply(connection, xcb_get_property(connection, 1, window, atoms[HERE], 0, 0, 1024), NULL);
    int best   = KINDS;
    if(r) {
        const uint8_t *all = xcb_get_property_value(r);
        for(int i = 0; i + 4 <= xcb_get_property_value_length(r); i += 4) {
            for(int k = 0; k < best; ++k) {
                if(read32(all + i) == atoms[k]) {
                    best = k;
                }
            }
        }
        free(r);
    }
    if(best == KINDS) {
        give(NULL, 0);
        return;
    }
    xcb_convert_selection(connection, window, atoms[CLIPBOARD], atoms[best], atoms[HERE], 0);
    xcb_flush(connection);
}

static void *follow(void *arg)
{
    (void)arg;
    for(uint8_t *e; (e = xcb_wait_for_event(connection)); free(e)) {
        const uint8_t type = e[0] & 0x7f;
        if(type == 30 && read32(e + 16) == atoms[CLIPBOARD]) {
            answer(e);
        }
        else if(type == 31) {
            arrived(e);
        }
        else if(type == 28 && in_pieces && e[16] == 0 && read32(e + 8) == atoms[HERE]) {
            if(take_piece() == 0) {
                hand_over();
            }
            xcb_flush(connection);
        }
    }
    return NULL;
}

static int start(void)
{
    if(connection) {
        return 1;
    }
    void *c = xcb_connect ? xcb_connect(NULL, NULL) : NULL;
    if(!c || xcb_connection_has_error(c)) {
        return 0;
    }
    const uint8_t *setup = xcb_get_setup(c);
    uint16_t maker;
    memcpy(&maker, setup + 24, sizeof maker);
    const uint32_t root                  = read32(setup + 40 + ((maker + 3) & ~3) + setup[29] * 8);
    static const char *const others[4] = {"CLIPBOARD", "TARGETS", "INCR", "FOOYIN_PICTURE"};
    for(int i = 0; i < ATOMS; ++i) {
        const char *name     = i < KINDS ? kinds[i] : others[i - KINDS];
        struct atom_reply *r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, (uint16_t)strlen(name), name), NULL);
        atoms[i]             = r ? r->atom : 0;
        free(r);
    }
    window              = xcb_generate_id(c);
    const uint32_t mask = 0x400000;
    // Never shown, and only told when its properties change.
    xcb_create_window(c, 0, window, root, 0, 0, 1, 1, 0, 2, 0, 0x800, &mask);
    xcb_flush(c);
    connection = c;
    pthread_t thread;
    if(pthread_create(&thread, NULL, follow, NULL) != 0) {
        connection = NULL;
        return 0;
    }
    pthread_detach(thread);
    return 1;
}

// ---- Both ----

static void keep(int at, const uint8_t *data, uint64_t len)
{
    free(ours[at].data);
    ours[at] = (struct piece){0};
    if(len && len < MOST && (ours[at].data = malloc(len))) {
        memcpy(ours[at].data, data, len);
        ours[at].len  = len;
        ours[at].kind = kind_of(data, len);
    }
}

// Puts a picture on the clipboard. `png` is the same as one, for programs that take nothing else, if it isn't one. Gives
// whether that worked.
int32_t fy_pointer_copy(const uint8_t *data, uint64_t len, const uint8_t *png, uint64_t png_len)
{
    pthread_mutex_lock(&lock);
    keep(0, data, len);
    keep(1, png, png_len);
    const char *names[2];
    int count = 0;
    for(int i = 0; i < 2; ++i) {
        if(ours[i].data) {
            names[count++] = kinds[ours[i].kind];
        }
    }
    pthread_mutex_unlock(&lock);
    if(!count) {
        return 0;
    }
    if(!fy_on_x()) {
        return fy_offer_pictures(names, count);
    }
    if(!start()) {
        return 0;
    }
    xcb_set_selection_owner(connection, window, atoms[CLIPBOARD], 0);
    xcb_flush(connection);
    return 1;
}

// Asks for the picture on the clipboard. It comes later.
void fy_pointer_paste(void)
{
    if(!fy_on_x()) {
        if(!fy_take_picture()) {
            give(NULL, 0);
        }
        return;
    }
    if(!start()) {
        give(NULL, 0);
        return;
    }
    xcb_convert_selection(connection, window, atoms[CLIPBOARD], atoms[TARGETS], atoms[HERE], 0);
    xcb_flush(connection);
}

// How long the pasted picture is once it's there, 0 before that, and -1 if there's none. With room for it, it's put there.
int64_t fy_pointer_pasted(uint8_t *out, uint64_t room)
{
    pthread_mutex_lock(&lock);
    int64_t len = came == 2 ? -1 : came == 1 ? (int64_t)pasted_len : 0;
    if(came == 2) {
        came = 0;
    }
    else if(came == 1 && room >= pasted_len) {
        memcpy(out, pasted, pasted_len);
        free(pasted);
        pasted = NULL;
        came   = 0;
    }
    pthread_mutex_unlock(&lock);
    return len;
}
