#pragma once
#include "platform.h"
enum { WIDTH = W, HEIGHT = H };
static uint32_t fb[W * H];
#include "pixels.h"
#include "type.h"
enum {
    INK = 0x0b101b,
    PAPER = 0xf6f8ff,
    MUTED = 0xb3bfd5,
    TEAL = 0x6af1d1,
    GOLD = 0xffce71,
    PANEL = 0x192338,
    KEY_BG = 0x25314a
};
static inline void background(void) {
    for (int y = 0; y < H; y++)
        rect(0, y, W, 1, mix(0x11192b, INK, y * 256 / H));
}
static inline void hint(int x, const char *key, const char *verb) {
    x = keycap(x, 314, key, KEY_BG, PAPER);
    label(x + 8, 332, SMALL, verb, MUTED);
}
