// The few things that need C: counts of what libcdio's paranoia says while it reads a CD
// carefully, for which each thread that reads one has its own, and a limit that all threads share.
#include <iconv.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/prctl.h>

enum { FIXUP_EDGE = 2, FIXUP_ATOM = 3, SKIP = 6, FIXUP_DROPPED = 10, FIXUP_DUPED = 11, READERR = 12, CACHEERR = 13 };

static _Thread_local uint64_t corrected, failed, skipped;

void fy_careful_note(long place, int what)
{
    (void)place;
    switch(what) {
        case FIXUP_EDGE: case FIXUP_ATOM: case FIXUP_DROPPED: case FIXUP_DUPED:
            ++corrected;
            break;
        case READERR: case CACHEERR:
            ++failed;
            break;
        case SKIP:
            ++skipped;
            break;
        default:
            break;
    }
}

uint64_t fy_careful_teller(void)
{
    return (uint64_t)(uintptr_t)fy_careful_note;
}

// Gives how often it was corrected for 0, failed for 1, and given up for 2, and starts counting that anew.
uint64_t fy_careful_count(int32_t which)
{
    uint64_t *n        = which == 0 ? &corrected : which == 1 ? &failed : &skipped;
    const uint64_t was = *n;
    *n                 = 0;
    return was;
}

// How many pixels a picture may have. Every thread that opens some goes by it, as with Qt's limit.
static _Atomic uint64_t most_pixels = 67108864;

uint64_t fy_careful_pixels(uint64_t most)
{
    if(most > 0) {
        most_pixels = most;
    }
    return most_pixels;
}

// An AppImage brings its own tables for old encodings, since those of the system may be for another C library. Where they
// are is only read once, so programs that are started later aren't told.
__attribute__((constructor)) static void fy_own_tables(void)
{
    // It may have been started by the loader, and would be called that in lists of programs.
    if(getenv("FOOYIN_HOME")) {
        prctl(PR_SET_NAME, "fooyin");
    }
    const char *place = getenv("FOOYIN_ENCODINGS");
    if(!place) {
        return;
    }
    setenv("GCONV_PATH", place, 1);
    iconv_t one = iconv_open("UTF-8", "SHIFT_JIS");
    if(one != (iconv_t)-1) {
        iconv_close(one);
    }
    unsetenv("GCONV_PATH");
    unsetenv("FOOYIN_ENCODINGS");
}
