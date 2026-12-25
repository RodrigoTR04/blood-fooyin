// Keys that work everywhere on X, where the desktop has no portal for them: the player asks the X server for those keys
// itself. This has a connection and a thread of its own, since other keys aren't its business.
#define _GNU_SOURCE
#include "drops.h"

#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct xcb_cookie { unsigned int sequence; };
extern void *xcb_connect(const char *, int *) __attribute__((weak));
extern int xcb_connection_has_error(void *) __attribute__((weak));
extern int xcb_get_file_descriptor(void *) __attribute__((weak));
extern const uint8_t *xcb_get_setup(void *) __attribute__((weak));
extern void *xcb_poll_for_event(void *) __attribute__((weak));
extern struct xcb_cookie xcb_get_keyboard_mapping(void *, uint8_t, uint8_t) __attribute__((weak));
extern uint8_t *xcb_get_keyboard_mapping_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern struct xcb_cookie xcb_get_modifier_mapping(void *) __attribute__((weak));
extern uint8_t *xcb_get_modifier_mapping_reply(void *, struct xcb_cookie, void **) __attribute__((weak));
extern struct xcb_cookie xcb_grab_key_checked(void *, uint8_t, uint32_t, uint16_t, uint8_t, uint8_t, uint8_t) __attribute__((weak));
extern void *xcb_request_check(void *, struct xcb_cookie) __attribute__((weak));
extern struct xcb_cookie xcb_ungrab_key(void *, uint8_t, uint32_t, uint16_t) __attribute__((weak));
extern int xcb_flush(void *) __attribute__((weak));
extern uint32_t xkb_keysym_from_name(const char *, int) __attribute__((weak));

enum { MOST = 64, NAME = 48, SHIFT = 1, LOCK = 2, CONTROL = 4, ALT = 8, SUPER = 64 };

struct key {
    char id[NAME];
    char keys[NAME];
    int repeats;
    uint8_t code;
    uint16_t mods;
};

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static char *wanted, *said;
static int is_new, running, tells = -1;

static void say(const char *line)
{
    pthread_mutex_lock(&lock);
    const size_t had = said ? strlen(said) : 0;
    char *more       = had > 1 << 16 ? NULL : realloc(said, had + strlen(line) + 2);
    if(more) {
        said = more;
        memcpy(said + had, line, strlen(line));
        strcpy(said + had + strlen(line), "\n");
    }
    pthread_mutex_unlock(&lock);
    fy_wake();
}

static uint32_t read32(const uint8_t *at)
{
    uint32_t x;
    memcpy(&x, at, sizeof x);
    return x;
}

// The first screen's root window, after the maker's name and the kinds of pictures.
static uint32_t root_of(const uint8_t *setup)
{
    uint16_t maker;
    memcpy(&maker, setup + 24, sizeof maker);
    return read32(setup + 40 + ((maker + 3) & ~3) + setup[29] * 8);
}

// The modifier that Num Lock is, since keys have to work with it on as well.
static uint16_t num_lock(void *c, const uint8_t *symbols, uint8_t first, uint8_t each, int codes)
{
    uint8_t *r = xcb_get_modifier_mapping_reply(c, xcb_get_modifier_mapping(c), NULL);
    uint16_t out = 0;
    if(!r) {
        return 0;
    }
    const int per = r[1];
    for(int m = 0; m < 8; ++m) {
        for(int i = 0; i < per; ++i) {
            const int code = r[32 + m * per + i];
            if(code < first || code >= first + codes) {
                continue;
            }
            for(int k = 0; k < each; ++k) {
                if(read32(symbols + ((code - first) * each + k) * 4) == 0xff7f) {
                    out = (uint16_t)(1 << m);
                }
            }
        }
    }
    free(r);
    return out;
}

static int read_line(const char *line, struct key *k)
{
    char text[256];
    snprintf(text, sizeof text, "%s", line);
    char *keys = strchr(text, '\t');
    if(!keys) {
        return 0;
    }
    *keys++       = 0;
    char *repeats = strchr(keys, '\t');
    if(repeats) {
        *repeats++ = 0;
    }
    snprintf(k->id, sizeof k->id, "%s", text);
    snprintf(k->keys, sizeof k->keys, "%s", keys);
    k->repeats = repeats && *repeats == '1';
    k->code    = 0;
    k->mods    = 0;
    return 1;
}

// Takes hold of the keys. What can't be had is said.
static int take_keys(void *c, uint32_t root, const char *text, struct key *all, uint16_t *ignored)
{
    const uint8_t *setup = xcb_get_setup(c);
    const uint8_t first = setup[34], last = setup[35];
    uint8_t *map = xcb_get_keyboard_mapping_reply(c, xcb_get_keyboard_mapping(c, first, (uint8_t)(last - first + 1)), NULL);
    xcb_ungrab_key(c, 0, root, 0x8000);
    if(!map) {
        return 0;
    }
    const uint8_t each     = map[1];
    const uint8_t *symbols = map + 32;
    const int codes        = last - first + 1;
    const uint16_t num     = num_lock(c, symbols, first, each, codes);
    *ignored               = LOCK | num;
    int count              = 0;
    char *copy = strdup(text), *rest = copy;
    for(char *line = strsep(&rest, "\n"); line && count < MOST; line = strsep(&rest, "\n")) {
        struct key *k = &all[count];
        if(!read_line(line, k)) {
            continue;
        }
        char parts[NAME], *left = parts, *name = parts;
        snprintf(parts, sizeof parts, "%s", k->keys);
        for(char *part = strsep(&left, "+"); part; part = strsep(&left, "+")) {
            name = part;
            k->mods |= !strcmp(part, "CTRL") ? CONTROL : !strcmp(part, "SHIFT") ? SHIFT : !strcmp(part, "ALT") ? ALT : !strcmp(part, "LOGO") ? SUPER : 0;
        }
        char why[NAME * 2 + 16];
        if(!k->keys[0]) {
            snprintf(why, sizeof why, "none\t%s", k->id);
            say(why);
            continue;
        }
        const uint32_t symbol = xkb_keysym_from_name(name, 0);
        for(int at = 0; at < codes * each && !k->code && symbol; ++at) {
            if(read32(symbols + at * 4) == symbol) {
                k->code = (uint8_t)(first + at / each);
                // Some are only there with Shift.
                k->mods |= at % each == 1 ? SHIFT : 0;
            }
        }
        int fails = !k->code;
        const uint16_t locks[4] = {0, LOCK, num, (uint16_t)(LOCK | num)};
        for(int i = 0; i < (num ? 4 : 2) && !fails; ++i) {
            void *error = xcb_request_check(c, xcb_grab_key_checked(c, 0, root, k->mods | locks[i], k->code, 1, 1));
            if(error) {
                free(error);
                fails = 1;
            }
        }
        if(fails) {
            snprintf(why, sizeof why, "taken\t%s\t%s", k->id, k->keys);
            say(why);
            continue;
        }
        snprintf(why, sizeof why, "has\t%s\t%s", k->id, k->keys);
        say(why);
        ++count;
    }
    free(copy);
    free(map);
    xcb_flush(c);
    say("done");
    return count;
}

static void *follow(void *arg)
{
    void *c             = arg;
    const uint32_t root = root_of(xcb_get_setup(c));
    struct key all[MOST];
    int count        = 0;
    uint16_t ignored = LOCK;
    // The key that's held, and when it was said to be let go, since a key that repeats is let go and pressed at once.
    int held          = 0;
    uint32_t let_go   = 0;
    for(;;) {
        pthread_mutex_lock(&lock);
        char *text = is_new ? strdup(wanted) : NULL;
        is_new     = 0;
        const int bell = tells;
        pthread_mutex_unlock(&lock);
        if(text) {
            count = take_keys(c, root, text, all, &ignored);
            free(text);
        }
        for(uint8_t *e; (e = xcb_poll_for_event(c)); free(e)) {
            const uint8_t type = e[0] & 0x7f;
            const uint32_t now = read32(e + 4);
            if(type == 34) {
                // Another keyboard, or other letters on it.
                pthread_mutex_lock(&lock);
                is_new = e[4] < 2 && wanted ? 1 : is_new;
                pthread_mutex_unlock(&lock);
            }
            if(type == 3 && e[1] == held) {
                let_go = now;
            }
            if(type != 2) {
                continue;
            }
            uint16_t state;
            memcpy(&state, e + 28, sizeof state);
            const int again = held == e[1] && (!let_go || now - let_go < 3);
            for(int i = 0; i < count; ++i) {
                if(all[i].code == e[1] && all[i].mods == (state & 0xff & ~ignored) && (!again || all[i].repeats)) {
                    char line[NAME + 8];
                    snprintf(line, sizeof line, "do\t%s", all[i].id);
                    say(line);
                    break;
                }
            }
            held   = e[1];
            let_go = 0;
        }
        if(xcb_connection_has_error(c)) {
            return NULL;
        }
        pthread_mutex_lock(&lock);
        const int waits = is_new;
        pthread_mutex_unlock(&lock);
        if(waits) {
            continue;
        }
        struct pollfd on[2] = {{xcb_get_file_descriptor(c), POLLIN, 0}, {bell, POLLIN, 0}};
        poll(on, 2, -1);
        if(on[1].revents) {
            char some[16];
            (void)!read(bell, some, sizeof some);
        }
    }
}

static int ring = -1;

// Has these keys work everywhere from now on: a line for each, with its name, the keys and whether holding them repeats it.
// Gives 0 if this isn't X.
int32_t fy_pointer_keys(const uint8_t *text, uint64_t len)
{
    if(!fy_on_x() || !xcb_connect || !xkb_keysym_from_name) {
        return 0;
    }
    if(len > 0 && !running) {
        void *c = xcb_connect(NULL, NULL);
        int ends[2];
        if(!c || xcb_connection_has_error(c) || pipe(ends) != 0) {
            return 0;
        }
        tells = ends[0];
        ring  = ends[1];
        pthread_t thread;
        if(pthread_create(&thread, NULL, follow, c) != 0) {
            return 0;
        }
        pthread_detach(thread);
        running = 1;
    }
    pthread_mutex_lock(&lock);
    free(wanted);
    wanted = strndup((const char *)text, len);
    is_new = wanted != NULL;
    pthread_mutex_unlock(&lock);
    if(running) {
        (void)!write(ring, "x", 1);
    }
    return 1;
}

// What came of that and which were pressed since, as lines. Without room, it only says how long that is.
int64_t fy_pointer_keys_said(uint8_t *out, uint64_t room)
{
    pthread_mutex_lock(&lock);
    const size_t len = said ? strlen(said) : 0;
    if(len > 0 && room >= len) {
        memcpy(out, said, len);
        free(said);
        said = NULL;
    }
    pthread_mutex_unlock(&lock);
    return (int64_t)len;
}
