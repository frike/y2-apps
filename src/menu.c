#include "ui.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#include <mach-o/dyld.h>
#include <spawn.h>
#include <sys/event.h>
#else
#include <poll.h>
#include <sys/syscall.h>
extern void app_hash(const unsigned char *, size_t, unsigned char *);
#endif

typedef struct {
    const char *name;
    unsigned char hash[32];
} Asset;
typedef struct {
    unsigned char palette[768], image[440 * 106];
} Banner;
typedef struct {
    const char *folder, *title, *category;
    Asset files[4];
    unsigned char pixels[66 * 66 * 4];
    const Banner *art;
} App;
#include "catalog.h"
enum { BUILT_IN = sizeof builtin / sizeof *builtin };
#ifdef USB_APPS
#include "usb.inc"
#else
enum { USB_LIMIT = 0 };
#endif
static const App *apps[BUILT_IN + USB_LIMIT];
static int COUNT;
static void catalog(void) {
    COUNT = 0;
    for (int i = 0; i < BUILT_IN; i++) {
#ifdef USB_APPS
        if (i == 1)
            for (int k = 0; k < imported; k++)
                apps[COUNT++] = &library[k].entry;
#endif
        apps[COUNT++] = builtin + i;
    }
}
static int rows(void) { return COUNT <= 2 ? 2 : 3; }
static int row_height(void) { return rows() == 2 ? 106 : 70; }
static int pitch(void) { return rows() == 2 ? 118 : 79; }
const char *app_title = "Y2 Apps";
static char home[PATH_MAX];
static int selected, ready[BUILT_IN + USB_LIMIT], status;

int setup_paths(void) {
    char tmp[PATH_MAX];
#ifdef __APPLE__
    uint32_t size = sizeof tmp;
    if (_NSGetExecutablePath(tmp, &size))
        return 1;
#else
    ssize_t n = readlink("/proc/self/exe", tmp, sizeof tmp - 1);
    if (n < 1 || n >= (ssize_t)sizeof(tmp) - 1)
        return 1;
    tmp[n] = 0;
#endif
    if (!realpath(tmp, home))
        return 1;
    char *end = strrchr(home, '/');
    if (!end)
        return 1;
    *end = 0;
#ifdef __APPLE__
    end = strrchr(home, '/');
    if (!end || strcmp(end, "/MacOS") || end - home + sizeof "/Resources" > sizeof home)
        return 1;
    strcpy(end, "/Resources");
#endif
    return 0;
}
static int checked_file(int parent, const Asset *asset) {
    int fd = openat(parent, asset->name, O_CLOEXEC | O_NOFOLLOW | O_RDONLY | O_NONBLOCK);
    if (fd < 0)
        return -1;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > 8388608 ||
        (st.st_mode & (S_ISUID | S_ISGID | 0022)) ||
        (!strcmp(asset->name, "AppRun") && !(st.st_mode & 0111))) {
        close(fd);
        return -1;
    }
    size_t len = (size_t)st.st_size, total = 0;
    unsigned char *data = malloc(len), digest[32];
    if (!data) {
        close(fd);
        return -1;
    }
    while (total < len) {
        ssize_t r = read(fd, data + total, len - total);
        if (r <= 0)
            break;
        total += r;
    }
#ifdef __APPLE__
    CC_SHA256(data, (CC_LONG)total, digest);
#else
    app_hash(data, total, digest);
#endif
    free(data);
    if (total != len || memcmp(digest, asset->hash, 32)) {
        close(fd);
        return -1;
    }
    return fd;
}
static int checked_entry(int i) {
#ifdef USB_APPS
    if (i > 0 && i <= imported)
        return usb_entry(i - 1);
#endif
    int flags = O_DIRECTORY | O_RDONLY | O_NOFOLLOW | O_CLOEXEC;
    int root = open(home, flags);
    if (root < 0)
        return -1;
    int a = openat(root, "Apps", flags);
    close(root);
    if (a < 0)
        return -1;
    int d = openat(a, apps[i]->folder, flags);
    close(a);
    if (d < 0)
        return -1;
    int executable = -1;
    for (int k = 3; k >= 0; k--) {
        int fd = checked_file(d, apps[i]->files + k);
        if (fd < 0)
            break;
        if (k == 0)
            executable = fd;
        else
            close(fd);
    }
    close(d);
    return executable;
}
static void refresh(void) {
    for (int i = 0; i < COUNT; i++) {
#ifdef USB_APPS
        if (i > 0 && i <= imported) {
            ready[i] = 1;
            continue;
        }
#endif
        int fd = checked_entry(i);
        ready[i] = fd >= 0;
        if (fd >= 0)
            close(fd);
    }
}
// Sleep until the child exits. Use the original waitpid path if the host lacks a watcher.
static int child_watch(pid_t pid) {
#ifdef __APPLE__
    int fd = kqueue();
    if (fd < 0)
        return -1;
    struct kevent ev;
    EV_SET(&ev, pid, EVFILT_PROC, EV_ADD | EV_ONESHOT, NOTE_EXIT, 0, NULL);
    if (kevent(fd, &ev, 1, NULL, 0, NULL) == 0)
        return fd;
    close(fd);
    return -1;
#elif defined(SYS_pidfd_open)
    return syscall(SYS_pidfd_open, pid, 0);
#else
    return -1;
#endif
}
static int wait_for_child(pid_t pid, int seconds) {
    int watcher = child_watch(pid);
    struct timespec begin, now, delay = {0, 20000000};
    clock_gettime(CLOCK_MONOTONIC, &begin);
    int outcome = 2;
    for (;;) {
        int result = 0;
        pid_t p = waitpid(pid, &result, WNOHANG);
        if (p == pid) {
            if (WIFEXITED(result) && WEXITSTATUS(result) == 0)
                outcome = 0;
            break;
        }
        if (p < 0 && errno != EINTR)
            break;
        clock_gettime(CLOCK_MONOTONIC, &now);
        int ms =
            (seconds + begin.tv_sec - now.tv_sec) * 1000 + (begin.tv_nsec - now.tv_nsec) / 1000000;
        if (ms <= 0 || close_requested) {
            kill(pid, SIGTERM);
            for (int n = 0; n < 40; n++) {
                p = waitpid(pid, &result, WNOHANG);
                if (p == pid || (p < 0 && errno == ECHILD))
                    break;
                nanosleep(&delay, NULL);
            }
            if (p == 0 || (p < 0 && errno == EINTR)) {
                kill(pid, SIGKILL);
                while (waitpid(pid, &result, 0) < 0 && errno == EINTR) {
                }
            }
            outcome = 3;
            break;
        }
        if (watcher < 0) {
            nanosleep(&delay, NULL);
            continue;
        }
#ifdef __APPLE__
        struct kevent ev;
        struct timespec timeout = {ms / 1000, (ms % 1000) * 1000000};
        int rc = kevent(watcher, NULL, 0, &ev, 1, &timeout);
#else
        struct pollfd notify = {watcher, POLLIN, 0};
        int rc = poll(&notify, 1, ms > 2000 ? 2000 : ms);
#endif
        if (rc < 0 && errno != EINTR) {
            close(watcher);
            watcher = -1;
        }
    }
    if (watcher >= 0)
        close(watcher);
    return outcome;
}
int run_selected(int i, bool test) {
    if (i < 0 || i >= COUNT || geteuid() == 0 || getuid() != geteuid() || getgid() != getegid())
        return status = 1;
    int fd = checked_entry(i);
    if (fd < 0)
        return status = 1;
    char *args[] = {"AppRun", test ? "--self-test" : NULL, NULL};
    char *env[] = {"PATH=/usr/bin:/bin", "LANG=C", NULL};
    pid_t p = -1;
#ifdef __APPLE__
    // Private, immutable demo bundle only. macOS posix_spawn takes a path.
    char full[PATH_MAX];
    int len = snprintf(full, sizeof full, "%s/Apps/%s/AppRun", home, apps[i]->folder);
    args[0] = full;
    if (len > 0 && len < (int)sizeof full && posix_spawn(&p, full, NULL, NULL, args, env) != 0)
        p = -1;
#else
    p = fork();
    if (!p) {
        fexecve(fd, args, env);
        // binfmt_misc under ARM emulation can need the original FD past exec.
        // Hosted clients close every extra descriptor on entry. Only these
        // clients and headless tests may inherit the verified executable.
#ifdef Y2_HOSTED
        bool retry = true;
#else
        bool retry = test;
#endif
        if (retry && errno == ENOENT && fcntl(fd, F_SETFD, 0) == 0)
            fexecve(fd, args, env);
        perror("fexecve");
        _exit(127);
    }
#endif
    close(fd);
    if (p < 0)
        return status = 2;

    status = wait_for_child(p, test ? 10 : 900);

    return status;
}
void app_init(void) {
    catalog();
    refresh();
}
void session_reset(void) {
    pending = -1;
    refresh();
}
static void activate(void) {
    if (ready[selected])
        pending = selected;
    else
        status = 1;
}
void app_event(Event e) {
    if (e.key == BACK && e.x) {
        close_requested = 1;
        return;
    }
    if ((e.key == SELECT || e.key == PLAY_KEY) && e.x)
        activate();
    if (!status && e.key == TAP && e.y >= 310 && e.x >= 355) {
        close_requested = 1;
        return;
    }
    if (!status && e.key == TAP && e.y >= 310 && e.x >= 175 && e.x < 315) {
        activate();
        return;
    }
    if (e.key == TAP && e.x >= 20 && e.x < 460 && e.y >= 68 && e.y < 296 &&
        (e.y - 68) % pitch() < row_height()) {
        int i = (selected / rows()) * rows() + (e.y - 68) / pitch();
        if (i < COUNT) {
            selected = i;
            activate();
        }
    }
    if (e.key == TURN || ((e.key == PREV || e.key == NEXT) && e.x)) {
        int d = e.key == TURN ? (e.x > 0 ? 1 : -1) : e.key == PREV ? -1 : 1;
        if (selected + d >= 0 && selected + d < COUNT)
            selected += d;
        status = 0;
    }
}
void app_step(void) {}
bool app_animating(void) { return false; }
static void row(int i, int y) {
    const App *a = apps[i];
    int h = row_height(), mid = h / 2;
    bool on = selected == i;
    if (on)
        box(17, y - 3, 446, h + 6, 19, PAPER);
    unsigned bg = on ? 0x2a4268 : PANEL;
    if (a->art) {
        const Banner *art = a->art;
        unsigned palette[256];
        for (int p = 0; p < 256; p++) {
            const unsigned char *v = art->palette + p * 3;
            unsigned color = (v[0] << 16) | (v[1] << 8) | v[2];
            palette[p] = on ? color : mix(color, INK, 72);
        }
        for (int j = 0; j < h; j++) {
            for (int k = 0; k < 440; k++) {
                int dx = k < 16 ? 16 - k : k > 423 ? k - 423 : 0;
                int dy = j < 16 ? 16 - j : j > h - 17 ? j - (h - 17) : 0;
                unsigned c = palette[art->image[(j + (106 - h) / 2) * 440 + k]];
                if (dx && dy)
                    blend(k + 20, j + y, c, coverage(dx, dy, 16));
                else
                    fb[(j + y) * W + k + 20] = rgb(c);
            }
        }
    } else {
        box(20, y, 440, h, 16, bg);
        for (int k = 0; k < 66 * 66; k++) {
            const unsigned char *p = a->pixels + 4 * k;
            blend(327 + k % 66, y + mid - 33 + k / 66, (p[0] << 16) | (p[1] << 8) | p[2], p[3]);
        }
    }
    Face f = measure(TITLE, a->title) > 246 ? BODY : TITLE;
    if (measure(f, a->title) > 252)
        f = SMALL;
    label(42, y + mid - 4, f, a->title, PAPER);
    label(43, y + mid + 21, BODY, ready[i] ? a->category : "Unavailable",
          !ready[i] ? 0xffb3a5
          : on      ? 0xe2e1ff
                    : MUTED);
    if (on && ready[i]) {
        circle(429, y + mid, 15, PAPER);
        triangle(425, y + mid, 11, 1, INK);
    }
}
uint32_t *app_pixels(void) {
    background();
    box(21, 22, 10, 10, 3, TEAL);
    box(34, 22, 10, 10, 3, 0xffb07a);
    box(21, 35, 10, 10, 3, 0x998fff);
    box(34, 35, 10, 10, 3, PAPER);
    label(56, 44, LARGE, "Apps", PAPER);
    char n[32];
    snprintf(n, sizeof n, "%d / %d", selected + 1, COUNT);
    end_label(458, 41, BODY, n, MUTED);
    if (COUNT > rows()) {
        int pages = (COUNT + rows() - 1) / rows();
        for (int p = 0; p < pages; p++)
            circle(240 + 14 * p - 7 * (pages - 1), 34, 4, p == selected / rows() ? TEAL : 0x394767);
    }
    for (int j = 0; j < rows(); j++) {
        int i = rows() * (selected / rows()) + j;
        if (i < COUNT)
            row(i, 68 + j * pitch());
    }
    if (status)
        middle(W / 2, 333, BODY,
               status == 1   ? "Files changed. App blocked."
               : status == 2 ? "App stopped."
                             : "Session timed out.",
               GOLD);
    else {
#ifdef __APPLE__
        hint(20, "Arrows", "Choose");
        hint(193, "Enter", "Open");
        hint(365, "Esc", "Exit");
#else
        hint(20, "Wheel", "Choose");
        hint(180, "Center", "Open");
        hint(345, "Back", "Exit");
#endif
    }
    return fb;
}
int app_test(void) {
    app_init();
    int failed = 0;
    for (int i = 0; i < COUNT; i++) {
        if (i)
            app_event((Event){TURN, 1, 0});
        app_event((Event){SELECT, 1, 0});
        int ok = pending == i && run_selected(i, true) == 0;
        if (!ok)
            failed++;
        session_reset();
        if (pending != -1 || selected != i || !app_pixels())
            failed++;
        printf("%s %s\n", apps[i]->title, !ready[i] ? "blocked" : ok ? "verified" : "failed");
    }
    return failed != 0;
}
