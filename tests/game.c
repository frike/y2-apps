#ifdef NDEBUG
#undef NDEBUG
#endif
#include <stdio.h>
#include <assert.h>
#include "../apps/orbit/game.c"

int main(void) {
    init_game(123);
    assert(state() == READY && level() == 1 && record() == 123 && g.life == 3);
    aim(-999);
    for (int i = 0; i < 60; i++)
        tick(0);
    assert(g.x == LEFT + 41);
    aim(999);
    for (int i = 0; i < 90; i++)
        tick(0);
    assert(g.x == RIGHT - 41);
    init_game(0);
    action();
    for (int i = 0; i < 140; i++)
        tick(0);
    assert(score() > 0 && state() == PLAY);
    action();
    float x = g.x, y = g.y;
    for (int i = 0; i < 300; i++)
        tick(1);
    assert(state() == PAUSED && g.x == x && g.y == y);
    action();
    g.drops[0] = (Drop){g.pad, PADDLE - 6, 1};
    tick(0);
    assert(g.batWidth == 124);
    g.drops[0] = (Drop){g.pad, PADDLE - 6, 2};
    tick(0);
    assert(g.life == 4);
    while (g.life) {
        if (state() == READY)
            action();
        g.y = HEIGHT + 8;
        tick(0);
    }
    assert(state() == LOST);
    int best = record();
    action();
    assert(state() == READY && record() == best);
    int frames = 0;
    for (int stage = 0; stage < LEVELS; stage++) {
        assert(state() == READY && g.stage == stage);
        action();
        int start = g.remaining;
        for (int i = 0; i < 120 * 360 && state() == PLAY; i++) {
            // Follow the ball, alternate contact points to check different rebounds.
            aim((int)g.x + ((i / 220) % 3 - 1) * 25);
            tick(0);
            assert(g.x > 0 && g.x < 480 && g.y >= TOP);
            if (i % 11 == 0)
                render();
            frames++;
        }
        printf("Stage %d, cleared %d/%d, points %d, frames %d\n", stage + 1, start - g.remaining,
               start, score(), frames);
        fflush(stdout);
        assert(state() == (stage == LEVELS - 1 ? WON : CLEAR));
        action();
    }
    assert(state() == READY && score() == 0 && record() > best);
    puts("OK");
}
