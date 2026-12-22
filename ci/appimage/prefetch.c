/*
 * Reads the parts of the AppImage that starting fooyin needs before it asks for them.
 *
 *   prefetch LIST         reads the ranges in LIST in the background, relative to the directory LIST is in
 *   prefetch -r DIR PID   prints the ranges of files below DIR that were used by the process, for making a LIST
 *
 * Files in an AppImage come from a FUSE mount, where every read has a round trip to another process. Starting fooyin
 * takes thousands of small reads that each have to be waited for. Here, many of them are made at once, so most are in
 * the page cache by the time they're needed. It doesn't matter to fooyin if this is slow, fails or isn't run at all.
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum
{
    Threads   = 16,
    ChunkSize = 256 * 1024,
    MaxRanges = 65536,
    /* Reading a few pages which aren't needed is faster than another round trip */
    MaxGap = 16
};

struct Range
{
    const char* path;
    off_t offset;
    size_t length;
};

static struct Range* ranges;
static int rangeCount;
static atomic_int nextRange;

static void* readRanges(void* arg)
{
    char* buffer        = malloc(ChunkSize);
    const char* current = NULL;
    int fd              = -1;
    (void)arg;

    for(int i; buffer && (i = atomic_fetch_add(&nextRange, 1)) < rangeCount;) {
        if(current != ranges[i].path) {
            if(fd >= 0) {
                close(fd);
            }
            current = ranges[i].path;
            fd      = open(current, O_RDONLY | O_CLOEXEC);
        }
        if(fd >= 0 && pread(fd, buffer, ranges[i].length, ranges[i].offset) < 0) {
            continue;
        }
    }
    return NULL;
}

static int prefetch(const char* list)
{
    FILE* file = fopen(list, "r");
    ranges     = malloc(MaxRanges * sizeof(*ranges));
    if(!file || !ranges) {
        return 1;
    }

    char* directory = strdup(list);
    char* slash     = strrchr(directory, '/');
    if(slash) {
        *slash = '\0';
        if(chdir(directory) != 0) {
            return 1;
        }
    }

    char line[4096];
    char* path = NULL;
    while(fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = '\0';
        if(line[0] != ' ') {
            path = strdup(line);
            continue;
        }
        long long offset;
        long long length;
        if(!path || sscanf(line, "%lld %lld", &offset, &length) != 2) {
            continue;
        }
        while(length > 0 && rangeCount < MaxRanges) {
            const size_t chunk   = length < ChunkSize ? (size_t)length : (size_t)ChunkSize;
            ranges[rangeCount++] = (struct Range){path, offset, chunk};
            offset += (long long)chunk;
            length -= (long long)chunk;
        }
    }

    pthread_t threads[Threads];
    int started = 0;
    while(started < Threads && pthread_create(&threads[started], NULL, readRanges, NULL) == 0) {
        ++started;
    }
    while(started > 0) {
        pthread_join(threads[--started], NULL);
    }
    return 0;
}

static void printRange(const char* path, long start, long end)
{
    static char previous[4096];
    if(strcmp(previous, path) != 0) {
        snprintf(previous, sizeof(previous), "%s", path);
        printf("%s\n", path);
    }
    printf(" %ld %ld\n", start, end - start);
}

/* Libraries are mapped, so only some of their pages are used. The page tables tell which */
static int recordMappings(const char* root, const char* pid)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%s/maps", pid);
    FILE* maps = fopen(path, "r");
    snprintf(path, sizeof(path), "/proc/%s/pagemap", pid);
    const int pagemap = open(path, O_RDONLY);
    if(!maps || pagemap < 0) {
        perror(path);
        return 1;
    }

    const long page       = sysconf(_SC_PAGESIZE);
    const size_t rootSize = strlen(root);
    char line[4096 + 128];
    while(fgets(line, sizeof(line), maps)) {
        unsigned long begin;
        unsigned long end;
        long offset;
        int nameStart = 0;
        if(sscanf(line, "%lx-%lx %*s %lx %*s %*s %n", &begin, &end, (unsigned long*)&offset, &nameStart) < 3) {
            continue;
        }
        line[strcspn(line, "\n")] = '\0';
        const char* name          = line + nameStart;
        if(strncmp(name, root, rootSize) != 0 || name[rootSize] != '/') {
            continue;
        }

        const long pages  = (long)(end - begin) / page;
        uint64_t* entries = malloc((size_t)pages * sizeof(*entries));
        if(entries
           && pread(pagemap, entries, (size_t)pages * sizeof(*entries), (off_t)(begin / (unsigned long)page * sizeof(*entries)))
                  == (ssize_t)((size_t)pages * sizeof(*entries))) {
            for(long start = 0; start < pages;) {
                const uint64_t present = 1ULL << 63;
                if(!(entries[start] & present)) {
                    ++start;
                    continue;
                }
                long last = start + 1;
                for(long i = last; i < pages && i - last <= MaxGap; ++i) {
                    if(entries[i] & present) {
                        last = i + 1;
                    }
                }
                printRange(name + rootSize + 1, offset + start * page, offset + last * page);
                start = last;
            }
        }
        free(entries);
    }
    return 0;
}

int main(int argc, char** argv)
{
    if(argc == 4 && strcmp(argv[1], "-r") == 0) {
        return recordMappings(argv[2], argv[3]);
    }
    if(argc != 2) {
        fprintf(stderr, "usage: prefetch LIST | prefetch -r DIR PID\n");
        return 2;
    }

    /* Detached, so that fooyin, which replaces the calling shell, doesn't end up with a child it knows nothing about */
    const pid_t child = fork();
    if(child != 0) {
        return child < 0;
    }
    setsid();
    return prefetch(argv[1]);
}
