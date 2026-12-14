// Only called by the unprivileged launcher, after checking the host socket.
// Verify exact snapshots. A later MTP edit cannot change this session.
#include "media.h"
#include "owner.h"
extern int app_verify(const unsigned char *, const unsigned char *, size_t, const unsigned char *);
extern int app_icon(unsigned char *, size_t, unsigned char *, size_t);
typedef struct {
    App entry;
    char slug[SLUG + 1], name[20], hint[22];
    unsigned char *image, digest[32];
    size_t len;
} Imported;
static Imported library[USB_LIMIT];
static int imported;
static unsigned char *snapshot(const char *arg, size_t limit, size_t *size) {
    char *end;
    long id = strtol(arg, &end, 10);
    if (*end || id < 3 || id > INT_MAX)
        return NULL;
    int fd = (int)id;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 || (uint64_t)st.st_size > limit ||
        (fcntl(fd, F_GETFL) & O_ACCMODE) != O_RDONLY)
        return NULL;
    size_t n = (size_t)st.st_size;
    unsigned char *p = calloc(n + 1, 1);
    if (!p)
        return NULL;
    for (size_t pos = 0; pos < n;) {
        ssize_t got = read(fd, p + pos, n - pos);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0) {
            free(p);
            return NULL;
        }
        pos += got;
    }
    *size = n;
    return p;
}
static bool property(char *data, const char *prefix, char *dst, size_t cap) {
    size_t n = strlen(prefix);
    for (char *p = data; p && *p;) {
        char *end = strchr(p, '\n');
        if (!strncmp(p, prefix, n)) {
            p += n;
            size_t len = end ? (size_t)(end - p) : strlen(p);
            if (!len || len >= cap ||
                strspn(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -") !=
                    len)
                return false;
            memcpy(dst, p, len);
            dst[len] = 0;
            return true;
        }
        p = end ? end + 1 : NULL;
    }
    return false;
}
static bool metadata(Imported *m, char *text) {
    char icon[SLUG + 1], exec[16], type[16];
    return !strncmp(text, "[Desktop Entry]\n", 16) && property(text, "Icon=", icon, sizeof icon) &&
           !strcmp(icon, m->slug) && property(text, "Type=", type, sizeof type) &&
           !strcmp(type, "Application") && property(text, "Exec=", exec, sizeof exec) &&
           !strcmp(exec, "AppRun") && property(text, "Name=", m->name, sizeof m->name) &&
           property(text, "Comment=", m->hint, sizeof m->hint) && strcmp(m->name, "Orbit Break") &&
           strcmp(m->name, "Wheel Check");
}
static unsigned le32(const unsigned char *p) {
    return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24;
}
static bool artwork(App *a, unsigned char *png, size_t bytes, const unsigned char *bmp,
                    size_t len) {
    // Exactly the uncompressed 8-bit BMP layout emitted by tools/sign.py.
    if (len != 1078 + 440 * 106 || memcmp(bmp, "BM", 2) || le32(bmp + 2) != len ||
        le32(bmp + 10) != 1078 || le32(bmp + 14) != 40 || le32(bmp + 18) != 440 ||
        le32(bmp + 22) != 106 || le32(bmp + 26) != 0x00080001 || le32(bmp + 30) != 0)
        return false;
    if (app_icon(png, bytes, a->pixels, sizeof a->pixels))
        return true;
    // Older signed packages can contain palette or interlaced PNGs. Fall back
    // to the illustrated end of their verified banner, without a new format.
    for (int y = 0; y < ICON; y++)
        for (int x = 0; x < ICON; x++) {
            int k = bmp[1078 + (105 - y * 106 / ICON) * 440 + 290 + x * 106 / ICON];
            unsigned char *target = a->pixels + 4 * (y * ICON + x);
            for (int c = 0; c < 3; c++)
                target[c] = bmp[54 + k * 4 + 2 - c];
            target[3] = 255;
        }
    return true;
}
static bool accept(Imported *m, char **args) {
    unsigned char *p[USB_FILES] = {0};
    size_t len[USB_FILES] = {0};
    const int limit[] = {1048576, 2048, 131072, 1078 + 440 * 106, 512, 64};
    bool ok = false;
    char names[USB_FILES][48], manifest[512];
    int used = 0;
    file_names(m->slug, names);
    for (int i = 5; i >= 4; i--) {
        p[i] = snapshot(args[i], limit[i], len + i);
        if (!p[i])
            goto done;
    }
    if (len[5] != 64 || !app_verify(owner, p[4], len[4], p[5]))
        goto done;
    for (int i = 0; i < 4; i++) {
        p[i] = snapshot(args[i], limit[i], len + i);
        if (!p[i])
            goto done;
        unsigned char digest[32];
        app_hash(p[i], len[i], digest);
        if (!i)
            memcpy(m->digest, digest, 32);
        for (int j = 0; j < 32; j++) {
            static const char hex[] = "0123456789abcdef";
            manifest[used++] = hex[digest[j] >> 4];
            manifest[used++] = hex[digest[j] & 15];
        }
        // Each name is at most 47 bytes. Four lines fit within 512 chars.
        used += snprintf(manifest + used, sizeof manifest - used, "  %s\n", names[i]);
    }
    if ((size_t)used != len[4] || memcmp(manifest, p[4], len[4]) || len[0] < 52 ||
        memcmp(p[0], "\177ELF\1\1", 6) || le32(p[0] + 16) != 0x00280002 ||
        memchr(p[1], 0, len[1]) || !metadata(m, (char *)p[1]) ||
        !artwork(&m->entry, p[2], len[2], p[3], len[3]))
        goto done;
    for (int i = 0; i < imported; i++)
        if (!strcmp(library[i].name, m->name))
            goto done;
    m->image = p[0];
    p[0] = NULL;
    m->len = len[0];
    ok = true;
done:
    for (int i = 0; i < USB_FILES; i++)
        free(p[i]);
    return ok;
}
int usb_load(int argc, char **argv) {
    if (getuid() != 65534 || geteuid() != 65534 || getgid() != 65534 || getegid() != 65534 ||
        argc < 2 || strcmp(argv[1], "--media") || (argc - 2) % (USB_FILES + 1) ||
        (argc - 2) / (USB_FILES + 1) > USB_LIMIT)
        return -1;
    for (int at = 2; at < argc; at += USB_FILES + 1) {
        const char *id = argv[at];
        if (!valid_slug(id))
            continue;
        int pos = 0;
        while (pos < imported && strcmp(library[pos].slug, id) < 0)
            pos++;
        if (pos < imported && !strcmp(library[pos].slug, id))
            continue;
        Imported *m = library + imported;
        strcpy(m->slug, id);
        if (!accept(m, argv + at + 1))
            continue;
        if (pos < imported) {
            static Imported temp;
            temp = *m;
            memmove(library + pos + 1, library + pos, (imported - pos) * sizeof *m);
            library[pos] = temp;
        }
        imported++;
    }
    for (int i = 0; i < imported; i++) {
        Imported *m = library + i;
        m->entry.title = m->name;
        m->entry.category = m->hint;
    }
    return 0;
}
static int usb_entry(int index) {
    Imported *m = library + index;
    // Install this signed snapshot only for the selected run in temporary RAM.
    // Unlink before writing and close the writer before fexecve.
    char path[] = "/tmp/y2-run-XXXXXX";
    int out = mkstemp(path);
    if (out < 0)
        return -1;
    int in = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    struct stat a, b;
    bool ok = !unlink(path) && in >= 0 && !fstat(in, &a) && !fstat(out, &b) &&
              a.st_dev == b.st_dev && a.st_ino == b.st_ino && !a.st_nlink;
    for (size_t i = 0; ok && i < m->len;) {
        ssize_t n = write(out, m->image + i, m->len - i);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            ok = false;
            break;
        }
        i += n;
    }
    if (ok && fchmod(out, 0500))
        ok = false;
    if (close(out))
        ok = false;
    if (ok) {
        unsigned char digest[32];
        app_hash(m->image, m->len, digest);
        if (!memcmp(digest, m->digest, 32))
            return in;
    }
    if (in >= 0)
        close(in);
    return -1;
}
