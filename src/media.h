#pragma once
#include <stdio.h>
#include <string.h>
enum { USB_LIMIT = 12, USB_FILES = 6, SLUG = 32 };
static inline int valid_slug(const char *id) {
    size_t n = strlen(id);
    return n && n <= SLUG && strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-") == n &&
           strcmp(id, "orbit-break") && strcmp(id, "wheel-check");
}
static inline void file_names(const char *id, char names[USB_FILES][48]) {
    strcpy(names[0], "AppRun");
    snprintf(names[1], 48, "%s.desktop", id);
    snprintf(names[2], 48, "%s.png", id);
    strcpy(names[3], "banner.bmp");
    strcpy(names[4], "SHA256SUMS");
    strcpy(names[5], "SHA256SUMS.sig");
}
