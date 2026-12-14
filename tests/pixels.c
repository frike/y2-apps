#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include "../apps/orbit/game.c"
// Compare an incremental frame, a simulated scanout and a forced full redraw.
static uint32_t partial[WIDTH * HEIGHT], panel_copy[WIDTH * HEIGHT];
int main(void) {
    int frames = 0;
    int64_t written = 0;
    init_game(0);
    for (int i = 0; i < 3200; i++) {
        if (i % 700 == 200)
            pause_game();
        else if (g.mode != PLAY)
            action();
        if (i == 145) {
            g.drops[0] = (Drop){g.pad, PADDLE - 6, 1};
        }
        if (i == 464) {
            g.drops[1] = (Drop){g.pad, PADDLE - 6, 2};
        }
        if (i % 211 == 0)
            aim(36 + i % 390);
        tick(0);
        tick(0);
        memcpy(partial, render(), sizeof partial);
        for (int y = 0; y < HEIGHT; y++) {
            int a, b;
            frame_span(y, &a, &b);
            if (a >= b)
                continue;
            assert(a >= 0 && b <= WIDTH);
            memcpy(panel_copy + y * WIDTH + a, partial + y * WIDTH + a, (b - a) * sizeof *partial);
            written += b - a;
        }
        assert(!memcmp(partial, panel_copy, sizeof partial));
        cached = 0;
        assert(!memcmp(partial, render(), sizeof partial));
        frames++;
    }
    printf("%d frames match full redraw. Panel updates %.2f%% of pixels.\n", frames,
           100.0 * written / frames / WIDTH / HEIGHT);
    assert(written < ((int64_t)frames * WIDTH * HEIGHT) / 4);
}
