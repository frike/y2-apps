// Original pixel graphics. Internal pixels use 0xAABBGGRR for direct Canvas ImageData.
static uint32_t fb[WIDTH * HEIGHT], sky[WIDTH * HEIGHT];
static int skyReady;
static const unsigned palette[] = {0xff5178, 0xff884e, 0xffc857, 0x57e6b2,
                                   0x36c8ff, 0x738bff, 0xb477ff};
#include "pixels.h"
#include "type.h"
#include <stdbool.h>
#include <string.h>
static unsigned noise(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
static void planet(int cx, int cy, int radius) {
    // A banded planet, tilted rings behind and in front of its disc.
    for (int y = -radius * 2; y <= radius * 2; y++)
        for (int x = -radius * 2; x <= radius * 2; x++) {
            int r2 = radius * radius, u = x - y / 3, v = y + x / 3, d = x * x + y * y,
                band = u * u + v * v * 15;
            int ring =
                (band > r2 * 2 && band < r2 * 3) || (band > r2 * 33 / 10 && band < r2 * 36 / 10);
            if (d <= r2) {
                unsigned tint = mix(0xffaf83, 0x592c9a, (v + radius) * 115 / radius);
                if ((v + radius * 2) % 12 < 3)
                    tint = mix(tint, 0xff80a4, 74);
                if ((x - radius / 3) * (x - radius / 3) + (y - radius / 4) * (y - radius / 4) < r2)
                    tint = mix(tint, 0x391c7c, 125);
                rect(cx + x, cy + y, 1, 1, tint);
            }
            if (ring && (d > r2 || v >= 0))
                rect(cx + x, cy + y, 1, 1, v >= 0 ? 0xf9a8b8 : 0x9a6ab8);
        }
}
static void backdrop(void) {
    for (int y = 0; y < 360; y++) {
        unsigned color = y < 196 ? mix(0x090d29, 0x241854, y * 256 / 196)
                                 : mix(0x241854, 0x933f79, (y - 196) * 222 / 164);
        rect(0, y, 480, 1, color);
    }
    for (int i = 0; i < 345; i++) {
        int x = 9 + noise(17 * i) % 462, y = 36 + noise(i * 31) % 287;
        star(x, y, i % 23 ? 0 : 1, i % 7 ? 0x635599 : 0xd9cff8);
    }
    planet(386, 228, 27);
    disk(61, 205, 10, 0x7e72df);
    disk(65, 207, 9, 0x453783);
    rect(53, 201, 4, 2, 0xcbc8ff);
    for (int layer = 0; layer < 3; layer++) {
        int amp = layer == 0 ? 42 : layer == 1 ? 31 : 20;
        for (int x = 0; x < 480; x++) {
            unsigned n = x / 34 + layer * 70;
            int y =
                305 + layer * 17 -
                ((int)(noise(n) % amp) * (34 - x % 34) + (int)(noise(n + 1) % amp) * (x % 34)) / 34;
            y -= (int)absf(x - 240) / 14;
            y += noise(x / 3) % 3;
            rect(x, y, 1, 360 - y, layer == 0 ? 0x432563 : layer == 1 ? 0x281a51 : 0x100e2e);
            if (layer == 0 && noise(n) % amp < noise(n + 1) % amp)
                rect(x, y, 1, 2, 0xb65892);
        }
    }
    for (int y = 338; y < 360; y += 6)
        rect(0, y, 480, 1, 0x31204d);
    for (int i = 0; i < WIDTH * HEIGHT; i++)
        sky[i] = fb[i];
    skyReady = 1;
}
static void draw_brick(int x, int y, int c) {
    unsigned p = palette[c - 1];
    rounded(x, y + 2, BW, BH, 3, 0x0a0a24);
    rounded(x, y, BW, BH, 3, mix(p, 0x111337, 106));
    rounded(x, y, BW, BH - 3, 3, p);
    rect(x + 3, y + 1, BW - 6, 1, mix(p, 0xffffff, 127));
    rect(x + 2, y + 2, 2, 3, mix(p, 0xffffff, 86));
    rect(x + 3, y + 10, BW - 6, 2, mix(p, 0x000023, 24));
    rect(x + 6, y + 3, 4, 1, mix(p, 0xffffff, 70));
}
static void hud(void) {
    rect(0, 0, WIDTH, 35, 0x0b1026);
    rect(0, 34, WIDTH, 1, 0x403568);
    char n[32];
    snprintf(n, sizeof n, "%d", g.points);
    star(21, 17, 6, 0xffcf6e);
    label(35, 24, BODY, n, 0xffe29b);
    snprintf(n, sizeof n, "Level %d", g.stage + 1);
    label(169, 24, BODY, n, 0xf6f7ff);
    for (int i = 0; i < LEVELS; i++)
        box(246 + i * 11, 14, 8, 7, 2, i <= g.stage ? 0x72f4d0 : 0x394467);
    for (int i = 0; i < g.life; i++) {
        int x = 452 - i * 21;
        static const int heart[] = {54, 127, 127, 127, 62, 28, 8};
        for (int j = 0; j < 7; j++)
            for (int k = 0; k < 7; k++)
                if (heart[j] & (64 >> k))
                    rect(x + 2 * k, 10 + 2 * j, 2, 2, j < 3 ? 0xff7185 : 0xff4773);
        rect(x + 3, 12, 3, 2, 0xffc7cf);
    }
}
static void controls(void) {
    rect(0, 340, WIDTH, 20, 0x0b1026);
#ifdef __APPLE__
    label(14, 355, SMALL, "Arrows  Move", 0xc6ceec);
    middle(240, 355, SMALL, g.mode == PLAY ? "Space  Pause" : "Space  Select", 0xf6f7ff);
    end_label(466, 355, SMALL, "Esc  Apps", 0xc6ceec);
#else
    label(14, 355, SMALL, "Wheel  Move", 0xc6ceec);
    middle(240, 355, SMALL, g.mode == PLAY ? "Center  Pause" : "Center  Select", 0xf6f7ff);
    end_label(466, 355, SMALL, "Back  Apps", 0xc6ceec);
#endif
}
static void action_button(int y, const char *label_text) {
    int w = measure(BODY, label_text) + 72, x = WIDTH / 2 - w / 2;
    box(x, y + 3, w, 36, 16, 0xbe692c);
    box(x, y, w, 36, 16, 0xffda73);
    triangle(x + 22, y + 18, 11, 1, 0x24172f);
    label(x + 44, y + 24, BODY, label_text, 0x24172f);
}
static void panel(void) {
    if (g.mode == READY) {
        if (!g.points && !g.stage) {
            middle(240, 210, LARGE, "Orbit Break", 0x161030);
            middle(240, 208, LARGE, "Orbit Break", 0xfff9f1);
        }
        action_button(222, "Launch");
        // Project the first few pixels of the serve, including a possible wall bounce.
        for (int i = 1; i <= 5; i++) {
            int x = g.x + i * 4 * g.launchSide;
            if (x > RIGHT - R)
                x = 2 * (RIGHT - R) - x;
            if (x < LEFT + R)
                x = 2 * (LEFT + R) - x;
            circle(x, g.y - i * 9, 2, mix(0xffe78c, 0x553276, i * 32));
        }
    } else if (g.mode != PLAY) {
        for (int i = 0; i < WIDTH * HEIGHT; i++)
            fb[i] = 0xff000000 | ((fb[i] >> 1) & 0x7f7f7f);
        box(91, 94, 298, 173, 20, 0x8c86bc);
        box(93, 96, 294, 169, 18, 0x14162e);
        const char *title = g.mode == PAUSED  ? "Paused"
                            : g.mode == CLEAR ? "Level clear"
                            : g.mode == LOST  ? "Game over"
                                              : "You win!";
        middle(240, 141, LARGE, title, 0xffffff);
        char s[56];
        snprintf(s, sizeof s, "Score  %d     Best  %d", g.points, g.best);
        middle(240, 177, BODY, s, 0xc0cbed);
        action_button(201, g.mode == PAUSED  ? "Resume"
                           : g.mode == CLEAR ? "Next level"
                                             : "Play again");
    }
    if (g.mode != PLAY)
        controls();
}

// Each scanline records the previous and current areas occupied by moving objects.
// Never read the physical framebuffer. Redraw it from our own memory after a full refresh.
typedef struct {
    int16_t lo, hi;
} Span;
static Span changed[HEIGHT], moving[HEIGHT];
static uint32_t field[WIDTH * HEIGHT];
static int cached, stage, hits, points, lives;
static inline void cover(Span *s, int a, int b) {
    if (a < s->lo)
        s->lo = a;
    if (b > s->hi)
        s->hi = b;
}
static void damage(int x, int y, int w, int h) {
    int end = x + w > WIDTH ? WIDTH : x + w;
    if (x < 0)
        x = 0;
    if (x >= end)
        return;
    for (int j = y < 0 ? 0 : y; j < y + h && j < HEIGHT; j++) {
        cover(&moving[j], x, end);
        cover(&changed[j], x, end);
    }
}
void frame_span(int y, int *lo, int *hi) {
    *lo = changed[y].lo;
    *hi = changed[y].hi;
}
static void scene(void) {
    if (!skyReady)
        backdrop();
    bool redraw = !cached || stage != g.stage || hits != g.hits || points != g.points ||
                  lives != g.life || g.mode != PLAY;
    if (redraw) {
        memcpy(fb, sky, sizeof sky);
        for (int i = 0; i < 13; i++) {
            int x = 23 + noise(53 * i + 3) % 429, y = 47 + noise(132 * i + 8) % 224;
            star(x, y, i % 3 ? 1 : 3, 0xbaafea);
        }
        for (int i = 0; i < 2; i++) {
            int x = i ? 471 : 4;
            rect(x, 36, 5, 304, 0x201e4a);
            for (int j = 43; j < 330; j += 32)
                rect(x + 1, j, 3, 19, j % 3 ? 0x6c62c2 : 0x453980);
        }
        for (int j = 0; j < ROWS; j++)
            for (int i = 0; i < COLS; i++)
                if (g.bricks[j][i])
                    draw_brick(BX + i * DX, BY + j * DY, g.bricks[j][i]);
        hud();
        cached = g.mode == PLAY;
        if (cached) {
            controls();
            memcpy(field, fb, sizeof fb);
            stage = g.stage;
            hits = g.hits;
            points = g.points;
            lives = g.life;
        }
    }
    for (int y = 0; y < HEIGHT; y++) {
        Span old = moving[y];
        if (!redraw && old.hi > old.lo) {
            int offset = y * WIDTH + old.lo;
            memcpy(fb + offset, field + offset, (old.hi - old.lo) * sizeof *fb);
        }
        changed[y] = redraw ? (Span){0, WIDTH} : old;
        moving[y] = (Span){WIDTH, 0};
    }
}
uint32_t *render(void) {
    scene();
    for (int i = 0; i < 64; i++) {
        Particle *p = &g.sparks[i];
        if (p->age && p->y >= 35 && p->y < 339) {
            damage(p->x, p->y, 3, 2);
            rect(p->x, p->y, p->age > 15 ? 3 : 2, 2, palette[p->color]);
        }
    }
    for (int i = 0; i < 6; i++) {
        Drop *p = &g.drops[i];
        if (!p->kind)
            continue;
        int x = p->x, y = p->y;
        damage(x - 11, y - 7, 22, 14);
        rounded(x - 11, y - 7, 22, 14, 6, p->kind == 2 ? 0xff5476 : 0x67f4dc);
        if (p->kind == 2) {
            disk(x - 2, y - 2, 2, 0xffffff);
            disk(x + 2, y - 2, 2, 0xffffff);
            for (int j = 0; j < 5; j++)
                rect(x - 4 + j, y + j - 1, 9 - 2 * j, 1, 0xffffff);
        } else {
            rect(x - 7, y, 15, 1, 0x172046);
            for (int k = -1; k <= 1; k += 2)
                for (int j = 0; j < 4; j++)
                    rect(x + (7 - j) * k, y - j, 1, j * 2 + 1, 0x172046);
        }
    }
    int w = g.batWidth, x = (int)g.pad - w / 2;
    damage(x, PADDLE, w, 16);
    rounded(x, PADDLE, w, 12, 5, 0x6265bf);
    rounded(x, PADDLE, w, 9, 4, 0x9eecff);
    rect(x + 4, PADDLE, w - 8, 3, 0xffffff);
    for (int j = 0; j < 2; j++) {
        int a = x + (w - 13) * j;
        rounded(a, PADDLE, 13, 11, 4, g.wide ? 0x37edab : 0x23abea);
        rect(a + 3, PADDLE, 7, 2, 0xbeffff);
    }
    if (g.wide)
        rect(x, PADDLE + 14, w * g.wide / 1200, 2, 0x5dfad0);
    for (int i = g.dust - 1; i >= 0; i--) {
        damage((int)g.trailX[i] - 4, (int)g.trailY[i] - 4, 9, 9);
        disk(g.trailX[i], g.trailY[i], 4 - i / 3, mix(0xffb449, 0x35205d, i * 29));
    }
    damage((int)g.x - 6, (int)g.y - 6, 13, 13);
    disk(g.x, g.y, 6, 0xffb560);
    disk(g.x, g.y, 4, 0xffffef);
    if (g.combo > 1 && g.flash) {
        damage(216, 35, 48, 21);
        char s[8];
        snprintf(s, sizeof s, "x%d", g.combo);
        middle(240, 51, SMALL, s, 0xfff0a5);
    }
    // A missed ball may cross the footer for a few ticks.
    if (g.mode == PLAY && g.y >= 333) {
        memcpy(fb + 340 * WIDTH, field + 340 * WIDTH, 20 * WIDTH * sizeof *fb);
    }
    panel();
    return fb;
}
