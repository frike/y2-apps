// Userspace adapter for a developer Y2Linux installation. No writes in probe mode.
#include "platform.h"
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <poll.h>
#ifdef ORBIT
#include "orbit.h"
#endif

static volatile sig_atomic_t quit;
static void finish(int sig) {
    (void)sig;
    quit = 1;
    close_requested = 1;
}
static int64_t nanos(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}
static struct fb_fix_screeninfo fi;
static struct fb_var_screeninfo vi;
static uint8_t *base;
static int fb = -1, wheel = -1, nav = -1;
static int screen(int play) {
    fb = open("/dev/fb0", (play ? O_RDWR : O_RDONLY) | O_CLOEXEC);
    if (fb < 0 || ioctl(fb, FBIOGET_FSCREENINFO, &fi) || ioctl(fb, FBIOGET_VSCREENINFO, &vi)) {
        perror("fb0");
        return 0;
    }
    printf("fb0: %ux%u %u bpp, stride %u\n", vi.xres, vi.yres, vi.bits_per_pixel, fi.line_length);
    int rgb565 = vi.bits_per_pixel == 16 && vi.red.length == 5 && vi.green.length == 6 &&
                 vi.blue.length == 5;
    int xrgb = vi.bits_per_pixel == 32 && vi.red.length == 8 && vi.green.length == 8 &&
               vi.blue.length == 8;
    if (vi.xres != W || vi.yres != H || (!rgb565 && !xrgb) || vi.rotate ||
        fi.type != FB_TYPE_PACKED_PIXELS || fi.visual != FB_VISUAL_TRUECOLOR ||
        vi.red.offset > vi.bits_per_pixel - vi.red.length ||
        vi.blue.offset > vi.bits_per_pixel - vi.blue.length ||
        vi.green.offset > vi.bits_per_pixel - vi.green.length || vi.red.msb_right ||
        vi.green.msb_right || vi.blue.msb_right ||
        (vi.xoffset + (uint64_t)W) * (vi.bits_per_pixel / 8) > fi.line_length ||
        (vi.yoffset + (uint64_t)H) * fi.line_length > fi.smem_len ||
        fi.smem_len > 32u * 1024 * 1024 || fi.line_length % (vi.bits_per_pixel / 8)) {
        fprintf(stderr, "Unsupported framebuffer. No changes.\n");
        return 0;
    }
    return 1;
}
static int inputs(void) {
    for (int i = 0; i < 32; i++) {
        char path[64], name[128] = {0};
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        if (ioctl(fd, EVIOCGNAME(sizeof name - 1), name) < 0) {
            close(fd);
            continue;
        }
        if (!strcmp(name, "APT32F click-wheel") && wheel < 0)
            wheel = fd;
        else if (!strcmp(name, "Y2 navigation buttons") && nav < 0)
            nav = fd;
        else {
            close(fd);
            continue;
        }
        printf("%s: %s\n", path, name);
    }
    if (wheel < 0 || nav < 0) {
        fprintf(stderr, "Expected Y2 inputs missing.\n");
        return 0;
    }
    return 1;
}
static void events(int fd) {
    static int64_t last;
    static int direction, drop[2];
    int index = fd == wheel;
    struct input_event ev[64];
    for (int pass = 0; pass < 4; pass++) {
        ssize_t bytes = read(fd, ev, sizeof ev);
        if (bytes < 0 && (errno == EAGAIN || errno == EINTR))
            return;
        if (bytes <= 0 || bytes % sizeof *ev) {
            quit = 1;
            return;
        }
        for (size_t i = 0; i < (size_t)bytes / sizeof *ev; i++) {
            int t = ev[i].type, c = ev[i].code, v = ev[i].value;
            if (t == EV_SYN && c == SYN_DROPPED) {
                drop[index] = 1;
                app_event((Event){BLUR, 0, 0});
                continue;
            }
            if (drop[index]) {
                if (t == EV_SYN && c == SYN_REPORT)
                    drop[index] = 0;
                continue;
            }
            if (fd == wheel) {
                int d = 0;
                if (t == EV_KEY && v == 1)
                    d = (c == KEY_DOWN || c == KEY_PAGEDOWN) ? 1
                        : (c == KEY_UP || c == KEY_PAGEUP)   ? -1
                                                             : 0;
                else if (t == EV_REL && c == REL_WHEEL)
                    d = (v > 0) - (v < 0);
                if (d) {
                    int64_t now = (int64_t)ev[i].input_event_sec * 1000000 + ev[i].input_event_usec;
                    int64_t dt = now - last;
                    if (direction == d && dt >= 0 && dt < 8000)
                        continue;
                    app_event((Event){TURN, d, 0});
                    last = now;
                    direction = d;
                }
            } else if (t == EV_KEY && v != 2) {
                if (c == KEY_LEFT || c == KEY_PREVIOUSSONG)
                    app_event((Event){PREV, !!v, 0});
                else if (c == KEY_RIGHT || c == KEY_NEXTSONG)
                    app_event((Event){NEXT, !!v, 0});
                else if (c == KEY_ENTER)
                    app_event((Event){SELECT, !!v, 0});
                else if (c == KEY_PLAYPAUSE || c == KEY_SPACE)
                    app_event((Event){PLAY_KEY, !!v, 0});
                else if (c == KEY_BACK)
                    app_event((Event){BACK, !!v, 0});
            }
            if (pending >= 0 || close_requested)
                return;
        }
    }
}
static void display(void) {
    uint32_t *p = app_pixels();
    for (unsigned y = 0; y < H; y++) {
        uint8_t *line =
            base + (vi.yoffset + y) * fi.line_length + vi.xoffset * (vi.bits_per_pixel / 8);
        int lo = 0, hi = W;
#ifdef ORBIT
        frame_span(y, &lo, &hi);
#endif
        for (int x = lo; x < hi; x++) {
            unsigned s = p[y * W + x];
            unsigned value = (((s & 255) >> (8 - vi.red.length)) << vi.red.offset) |
                             ((((s >> 8) & 255) >> (8 - vi.green.length)) << vi.green.offset) |
                             ((((s >> 16) & 255) >> (8 - vi.blue.length)) << vi.blue.offset);
            if (vi.bits_per_pixel == 16)
                ((uint16_t *)line)[x] = value;
            else
                ((uint32_t *)line)[x] = value | 0xff000000u;
        }
    }
}
static void release_devices(void) {
    if (base && base != MAP_FAILED)
        munmap(base, fi.smem_len);
    base = NULL;
    if (fb >= 0)
        close(fb);
    if (wheel >= 0)
        close(wheel);
    if (nav >= 0)
        close(nav);
    fb = wheel = nav = -1;
}
static int absent(const char *p) { return access(p, F_OK) < 0 && errno == ENOENT; }
static int acquire(void) {
    if (!absent("/run/reborn/supervisor.pid") || !absent("/run/reborn/process.pid")) {
        fprintf(stderr, "Cannot confirm Reborn has released the screen.\n");
        return 0;
    }
    if (!screen(1) || !inputs())
        return 0;
    base = mmap(NULL, fi.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
    if (base == MAP_FAILED) {
        perror("mmap");
        return 0;
    }
    return 1;
}
int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "--probe")) {
        int ok = screen(0) && inputs();
        release_devices();
        return !ok;
    }
    int result = cli(argc, argv);
    if (result >= 0)
        return result;
    if (geteuid() == 0) {
        fprintf(stderr, "Use an unprivileged developer session.\n");
        return 1;
    }
    if (!acquire()) {
        release_devices();
        return 1;
    }
    signal(SIGINT, finish);
    signal(SIGTERM, finish);
    signal(SIGHUP, finish);
    app_init();
    int64_t last = nanos(), acc = 0, frame = last;
    bool dirty = true;
    while (!quit && !close_requested) {
        if (pending >= 0) {
            release_devices();
            run_selected(pending, false);
            if (quit || close_requested)
                break;
            session_reset();
            if (!acquire()) {
                release_devices();
                return 1;
            }
            frame = last = nanos();
            acc = 0;
            dirty = true;
        }
        int64_t now = nanos();
        if (dirty && now >= frame) {
            display();
            dirty = false;
            frame = now + 16666667;
        }
        bool animate = app_animating();
        // Wait for input on still screens. Bound the wait to notice a late shutdown signal.
        int64_t until = frame - nanos();
        int delay = !dirty && !animate ? 5000 : until > 0 ? (until + 999999) / 1000000 : 0;
        struct pollfd fds[] = {{wheel, POLLIN, 0}, {nav, POLLIN, 0}};
        int rc = poll(fds, 2, delay);
        if (rc < 0) {
            if (errno == EINTR)
                continue;
            perror("poll");
            release_devices();
            return 1;
        }
        now = nanos();
        if (animate) {
            int64_t delta = now - last;
            if (delta > 200000000) {
                app_event((Event){BLUR, 0, 0});
                delta = 0;
                dirty = true;
            }
            acc += delta * 120;
            while (acc >= 1000000000) {
                app_step();
                acc -= 1000000000;
                dirty = true;
            }
        } else
            acc = 0;
        last = now;
        if (rc) {
            if ((fds[0].revents | fds[1].revents) & (POLLERR | POLLNVAL | POLLHUP)) {
                release_devices();
                return 1;
            }
            if (fds[0].revents & POLLIN)
                events(wheel);
            if (pending < 0 && (fds[1].revents & POLLIN))
                events(nav);
            dirty = true;
        }
    }
    release_devices();
    return 0;
}
