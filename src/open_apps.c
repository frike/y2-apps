// Fixed first stage started only via Reborn. No setuid bit. MTP folders are
// private (0700). Open only the named regular files without reading their content.
// The launcher receives read-only handles, never directory handles or privileges.
#define _GNU_SOURCE
#include "media.h"
#include <dirent.h>
#include <fcntl.h>
#include <grp.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#define ROOT "/usr/libexec/y2-apps/y2-apps"
enum { DIR_FLAGS = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC };
static int count;
static char labels[USB_LIMIT][SLUG + 1], channels[USB_LIMIT][USB_FILES][16];
static char *args[3 + (USB_FILES + 1) * USB_LIMIT] = {ROOT, "--media"};

static int candidate(int parent, const char *name) {
    size_t n = strlen(name);
    if (n <= 7 || n > SLUG + 7 || strcmp(name + n - 7, ".AppDir"))
        return 0;
    char *id = labels[count];
    memcpy(id, name, n - 7);
    id[n - 7] = 0;
    if (!valid_slug(id))
        return 0;
    int dir = openat(parent, name, DIR_FLAGS);
    if (dir < 0)
        return 0;
    int handles[USB_FILES], i = 0;
    char names[USB_FILES][48];
    file_names(id, names);
    for (; i < USB_FILES; i++) {
        struct stat st;
        // Media volumes are nodev. Refuse links, device nodes and named pipes.
        if (fstatat(dir, names[i], &st, AT_SYMLINK_NOFOLLOW) || !S_ISREG(st.st_mode) ||
            st.st_nlink != 1 || st.st_size <= 0 || st.st_size > 1048576)
            break;
        int fd = openat(dir, names[i], O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_NOCTTY);
        if (fd < 0)
            break;
        if (fd <= 2 || fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_nlink != 1) {
            close(fd);
            break;
        }
        handles[i] = fd;
    }
    close(dir);
    if (i != USB_FILES) {
        while (i)
            close(handles[--i]);
        return 0;
    }
    int base = 2 + count * (USB_FILES + 1);
    args[base] = id;
    for (i = 0; i < USB_FILES; i++) {
        snprintf(channels[count][i], 16, "%d", handles[i]);
        args[base + 1 + i] = channels[count][i];
    }
    count++;
    return 1;
}
static void scan(const char *volume, int internal) {
    int a = open(volume, DIR_FLAGS);
    if (a < 0)
        return;
    if (internal) {
        int sub = openat(a, "music", DIR_FLAGS);
        close(a);
        a = sub;
        if (a < 0)
            return;
    }
    int d = openat(a, "Apps", DIR_FLAGS);
    close(a);
    if (d < 0)
        return;
    DIR *dir = fdopendir(d);
    if (!dir) {
        close(d);
        return;
    }
    for (int i = 0; i < 128 && count < USB_LIMIT; i++) {
        struct dirent *entry = readdir(dir);
        if (!entry)
            break;
        candidate(d, entry->d_name);
    }
    closedir(dir);
}
int main(int argc, char **argv) {
    (void)argv;
    pid_t parent = getppid();
    struct sockaddr_storage peer;
    socklen_t len = sizeof peer;
    if (argc != 1 || getuid() != 0 || geteuid() != 0 || parent <= 1 ||
        getpeername(0, (void *)&peer, &len) || peer.ss_family != AF_UNIX ||
        prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0))
        return 2;
    DIR *dir = opendir("/proc/self/fd");
    if (!dir)
        return 3;
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        int fd = atoi(entry->d_name);
        if (fd > 2 && fd != dirfd(dir))
            close(fd);
    }
    closedir(dir);
    scan("/media/internal", 1);
    scan("/media/sd", 0);
    if (setgroups(0, NULL) || setgid(65534) || setuid(65534) || getgroups(0, NULL) != 0 ||
        getuid() != 65534 || geteuid() != 65534 || getgid() != 65534 || getegid() != 65534 ||
        prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent)
        return 4;
    char *env[] = {"LANG=C", NULL};
    execve(ROOT, args, env);
    return 5;
}
