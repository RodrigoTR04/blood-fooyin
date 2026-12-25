// Counts what libcdio's paranoia says while it reads a CD carefully. Each thread that reads one has counts of its own.
#include <stdint.h>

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
