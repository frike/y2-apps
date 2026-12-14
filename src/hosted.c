// Foreground client. Reborn owns the display and input devices throughout.
#define _GNU_SOURCE
#include "platform.h"
#include <dirent.h>
#include <errno.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static int prepare(int argc, char **argv) {
    // Limit this adapter to unprivileged sessions with a connected host.
    struct sockaddr_storage peer;
    socklen_t len = sizeof peer;
    pid_t parent = getppid();
    if (getuid() == 0 || geteuid() != getuid() || getgid() != getegid() ||
        getpeername(0, (void *)&peer, &len) || peer.ss_family != AF_UNIX ||
        prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent)
        return -1;
#ifdef USB_APPS
    extern int usb_load(int, char **);
    if (argc > 1 && usb_load(argc, argv))
        return -1;
#endif
    DIR *dir = opendir("/proc/self/fd");
    if (!dir)
        return -1;
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        int fd = atoi(entry->d_name);
        if (fd > 2 && fd != dirfd(dir))
            close(fd);
    }
    closedir(dir);
    return 0;
}

static int64_t nanos(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static int display(void) {
    const unsigned char *p = (const unsigned char *)app_pixels();
    size_t left = W * H * 4;
    while (left) {
        ssize_t n = write(1, p, left);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            return -1;
        p += n;
        left -= n;
    }
    return 0;
}

static int receive(void) {
    // One event at a time, so a change of foreground never swallows the next input.
    struct input_event ev;
    _Static_assert(sizeof ev == 16, "ARM Linux evdev ABI");
    if (recv(0, &ev, sizeof ev, MSG_WAITALL) != sizeof ev)
        return -1;
    if (ev.type == EV_REL && ev.code == REL_WHEEL && ev.value >= -255 && ev.value <= 255)
        app_event((Event){TURN, ev.value, 0});
    if (ev.type == EV_KEY) {
        Key key;
        switch (ev.code) {
        case KEY_PREVIOUSSONG:
            key = PREV;
            break;
        case KEY_NEXTSONG:
            key = NEXT;
            break;
        case KEY_ENTER:
            key = SELECT;
            break;
        case KEY_PLAYPAUSE:
            key = PLAY_KEY;
            break;
        case KEY_BACK:
            key = BACK;
            break;
        default:
            return -1;
        }
        app_event((Event){key, !!ev.value, 0});
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1
#ifdef USB_APPS
        && strcmp(argv[1], "--media")
#endif
    )
        return cli(argc, argv);
    if (prepare(argc, argv) || setup_paths())
        return 2;
    app_init();
    int64_t last = nanos(), next = last, acc = 0;
    bool dirty = true;
    while (!close_requested) {
        if (pending >= 0) {
            // A crashed child may have left an incomplete raw frame. End the whole session.
            if (run_selected(pending, false) != 0)
                return 3;
            session_reset();
            next = last = nanos();
            acc = 0;
            dirty = true;
        }
        int64_t now = nanos();
        if (dirty && now >= next) {
            if (display())
                return 4;
            next = now + 33333333;
            dirty = false;
        }
        bool animate = app_animating();
        int64_t until = next - nanos();
        int delay = !animate && !dirty ? -1 : until > 0 ? (int)((until + 999999) / 1000000) : 0;
        struct pollfd fd = {0, POLLIN, 0};
        int rc = poll(&fd, 1, delay);
        if (rc < 0 && errno == EINTR)
            continue;
        if (rc < 0 || (fd.revents & (POLLERR | POLLHUP | POLLNVAL)))
            return 5;
        now = nanos();
        if (animate) {
            int64_t dt = now - last;
            if (dt > 200000000) {
                app_event((Event){BLUR, 0, 0});
                dt = 0;
                dirty = true;
            }
            acc += dt * 120;
            while (acc >= 1000000000) {
                app_step();
                acc -= 1000000000;
                dirty = true;
            }
        } else
            acc = 0;
        last = now;
        if (rc) {
            if (receive())
                return 6;
            dirty = true;
        }
    }
    return 0;
}
