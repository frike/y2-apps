#include "platform.h"
#include <assert.h>

static uint32_t first[W * H], running[W * H];

static void check_smooth_text(const uint32_t *p, int x, int y, int w, int h) {
    bool seen[256] = {false};
    int shades = 0;
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++) {
            unsigned red = p[j * W + i] & 255;
            if (!seen[red]) {
                seen[red] = true;
                shades++;
            }
        }
    assert(shades > 16);
}

static void check_score(const uint32_t *p) {
    for (int digit = 0; digit < 6; digit++) {
        int x = 41 + digit * 11, edges = 0, solid = 0;
        for (int j = 6; j < 31; j++)
            for (int i = x; i < x + 11; i++) {
                unsigned red = p[j * W + i] & 255;
                edges += red > 17 && red < 255;
                solid += red == 255;
            }
        assert(edges >= 12 && solid > 0);
    }
}

static void check_byline(void) {
    static const struct {
        const char *name;
        int x, y;
    } titles[] = {
        {"Snake", 240, 101}, {"Downhill", 240, 85}, {"Maze Escape", 240, 80},
        {"Space Courier", 140, 170}, {"Orbit Break", 240, 232}
    };
    for (size_t i = 0; i < sizeof titles / sizeof *titles; i++) {
        if (!strcmp(app_title, titles[i].name))
            check_smooth_text(first, titles[i].x - 43, titles[i].y - 12, 86, 15);
    }
}

static uint32_t *frame(void) {
    uint32_t *p = app_pixels();
    for (int i = 0; i < W * H; i++) {
        int r = p[i] & 255, g = (p[i] >> 8) & 255, b = (p[i] >> 16) & 255;
        assert(p[i] >> 24 == 255);
        assert(r <= g + 16 || b <= g + 16);
    }
    return p;
}

static void press(Key k) {
    app_event((Event){k, 1, 0});
    app_event((Event){k, 0, 0});
}

int main(void) {
    app_init();
    memcpy(first, frame(), sizeof first);
    assert(memcmp(first, frame(), sizeof first) == 0);
    if (!strcmp(app_title, "Wheel Check")) {
        check_smooth_text(first, 17, 7, 180, 34);
        check_smooth_text(first, 102, 158, 48, 34);
        app_event((Event){TURN, 5, 0});
        press(SELECT);
        assert(memcmp(first, frame(), sizeof first));
        press(RESET);
        assert(!memcmp(first, frame(), sizeof first));
    } else {
        check_byline();
        if (!strcmp(app_title, "Snake") || !strcmp(app_title, "Downhill"))
            check_smooth_text(first, 48, 10, 384, 68);
        if (!strcmp(app_title, "Orbit Break"))
            check_smooth_text(first, 192, 239, 96, 24);
        else
            check_smooth_text(first, 175, 318, 161, 35);
        press(SELECT);
        for (int i = 0; i < 96; i++)
            app_step();
        memcpy(running, frame(), sizeof running);
        check_score(running);
        assert(memcmp(first, running, sizeof first));
        press(PLAY_KEY);
        uint32_t *paused = frame();
        check_smooth_text(paused, 135, 143, 205, 47);
        assert(!app_animating());
        assert(!memcmp(paused, running, W * 35 * sizeof *paused));
        assert(memcmp(paused + W * 103, running + W * 103, W * 166 * sizeof *paused));
        press(SELECT);
        assert(!memcmp(frame(), running, sizeof running));
    }
    printf("%s screen checks passed\n", app_title);
    return 0;
}
