/*
 * Measures how long a GUI program takes to start, from outside the process.
 *
 *   startupprobe <settle ms> <screenshot.ppm or -> <command> [args...]
 *
 * Runs the command on $DISPLAY and reports, in milliseconds since just before exec:
 *   mapped   the first large top-level window was mapped
 *   content  that window showed more than a flat colour
 *   stable   the last change of any pixel on the screen, once nothing changed for <settle ms>
 *
 * Nothing in the program under test takes part in the measurement, so any two builds can be compared. The final screen
 * is saved, so it's also possible to check that both builds ended up showing the same thing.
 *
 * Use a private X server without a window manager or other clients (see startup.py).
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/resource.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum
{
    MinWindowSize = 200,
    TimeoutMs     = 60000,
    ShutdownMs    = 1500
};

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static int ignoreError(Display* d, XErrorEvent* e)
{
    (void)d;
    (void)e;
    return 0;
}

static int isFlat(const uint32_t* pixels, int stride, int x, int y, int w, int h)
{
    const uint32_t first = pixels[y * stride + x] & 0xffffff;
    int different        = 0;
    for(int row = y; row < y + h; ++row) {
        for(int col = x; col < x + w; ++col) {
            different += (pixels[row * stride + col] & 0xffffff) != first;
        }
    }
    /* Ignores a lone separator or border */
    return different < w * h / 200;
}

int main(int argc, char** argv)
{
    if(argc < 4) {
        fprintf(stderr, "usage: startupprobe <settle ms> <screenshot.ppm or -> <command> [args...]\n");
        return 2;
    }
    const double settle = atof(argv[1]);

    Display* display = XOpenDisplay(NULL);
    if(!display) {
        fprintf(stderr, "cannot open display\n");
        return 2;
    }
    XSetErrorHandler(ignoreError);

    const Window root = DefaultRootWindow(display);
    const int width   = DisplayWidth(display, DefaultScreen(display));
    const int height  = DisplayHeight(display, DefaultScreen(display));

    XShmSegmentInfo shm;
    XImage* image = XShmCreateImage(display, DefaultVisual(display, DefaultScreen(display)),
                                    DefaultDepth(display, DefaultScreen(display)), ZPixmap, NULL, &shm, width, height);
    if(!image || image->bits_per_pixel != 32) {
        fprintf(stderr, "a 24 bit display with MIT-SHM is required\n");
        return 2;
    }
    const size_t size = (size_t)image->bytes_per_line * height;
    shm.shmid         = shmget(IPC_PRIVATE, size, IPC_CREAT | 0600);
    shm.shmaddr = image->data = shmat(shm.shmid, NULL, 0);
    shm.readOnly              = False;
    XShmAttach(display, &shm);
    XSync(display, False);
    shmctl(shm.shmid, IPC_RMID, NULL);

    uint32_t* previous = malloc(size);
    XShmGetImage(display, root, image, 0, 0, AllPlanes);
    memcpy(previous, image->data, size);

    XSelectInput(display, root, SubstructureNotifyMask);
    XSync(display, False);

    const double start = now();
    const pid_t child  = fork();
    if(child == 0) {
        setpgid(0, 0);
        /* The daemon that mounts an AppImage outlives it for a while, and would keep the pipe for the result open */
        dup2(STDERR_FILENO, STDOUT_FILENO);
        execvp(argv[3], argv + 3);
        perror("exec");
        _exit(127);
    }

    double mapped  = -1;
    double content = -1;
    double stable  = -1;
    Window window  = 0;
    int exited     = 0;
    int status     = 0;

    while(1) {
        while(XPending(display)) {
            XEvent event;
            XNextEvent(display, &event);
            XWindowAttributes attrs;
            if(event.type == MapNotify && mapped < 0 && XGetWindowAttributes(display, event.xmap.window, &attrs)
               && attrs.width >= MinWindowSize && attrs.height >= MinWindowSize) {
                mapped = now() - start;
                window = event.xmap.window;
            }
        }

        if(mapped >= 0) {
            XShmGetImage(display, root, image, 0, 0, AllPlanes);
            const double time = now() - start;
            if(memcmp(previous, image->data, size) != 0) {
                memcpy(previous, image->data, size);
                stable = time;

                XWindowAttributes attrs;
                if(content < 0 && XGetWindowAttributes(display, window, &attrs)) {
                    const int x = attrs.x < 0 ? 0 : attrs.x;
                    const int y = attrs.y < 0 ? 0 : attrs.y;
                    const int w = attrs.x + attrs.width > width ? width - x : attrs.width;
                    const int h = attrs.y + attrs.height > height ? height - y : attrs.height;
                    if(!isFlat((const uint32_t*)image->data, image->bytes_per_line / 4, x, y, w, h)) {
                        content = time;
                    }
                }
            }
            if(stable >= 0 && time - stable > settle) {
                break;
            }
        }

        if(waitpid(child, &status, WNOHANG) == child) {
            exited = 1;
            break;
        }
        if(now() - start > TimeoutMs) {
            break;
        }
        usleep(1000);
    }

    if(strcmp(argv[2], "-") != 0) {
        FILE* file = fopen(argv[2], "wb");
        if(file) {
            fprintf(file, "P6\n%d %d\n255\n", width, height);
            for(int y = 0; y < height; ++y) {
                const uint32_t* row = (const uint32_t*)((const char*)previous + (size_t)y * image->bytes_per_line);
                for(int x = 0; x < width; ++x) {
                    const unsigned char rgb[3] = {row[x] >> 16 & 0xff, row[x] >> 8 & 0xff, row[x] & 0xff};
                    fwrite(rgb, 1, 3, file);
                }
            }
            fclose(file);
        }
    }

    long rss = 0;
    if(!exited) {
        char path[64];
        char line[256];
        snprintf(path, sizeof(path), "/proc/%d/status", child);
        FILE* file = fopen(path, "r");
        while(file && fgets(line, sizeof(line), file)) {
            sscanf(line, "VmRSS: %ld", &rss);
        }
        if(file) {
            fclose(file);
        }

        /* Unix signals aren't handled by the program, so nothing is saved and every run starts from the same profile */
        kill(-child, SIGTERM);
        const double stopping = now();
        while(waitpid(child, &status, WNOHANG) != child) {
            if(now() - stopping > ShutdownMs) {
                kill(-child, SIGKILL);
            }
            usleep(1000);
        }
    }

    struct rusage usage;
    getrusage(RUSAGE_CHILDREN, &usage);
    const double cpu = (usage.ru_utime.tv_sec + usage.ru_stime.tv_sec) * 1000.0
                     + (usage.ru_utime.tv_usec + usage.ru_stime.tv_usec) / 1000.0;

    printf("{\"mapped\": %.1f, \"content\": %.1f, \"stable\": %.1f, \"cpu\": %.1f, \"rss_kb\": %ld, \"exited\": %s}\n",
           mapped, content, stable, cpu, rss, exited ? "true" : "false");
    return exited || mapped < 0 ? 1 : 0;
}
