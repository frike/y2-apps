#include "orbit.h"
#include <stdio.h>
#include <time.h>
// Keep game logic in a separate translation unit. Render exactly two ticks per frame.
int main(void) {
    volatile uint32_t witness = 0;
    for (int pass = 0; pass < 7; pass++) {
        const int frames = 6000;
        init_game(0);
        render();
        clock_t start = clock();
        for (int i = 0; i < frames; i++) {
            while (state() != PLAY)
                action();
            tick(0);
            tick(0);
            witness ^= render()[(i * 197) % (WIDTH * HEIGHT)];
        }
        printf("%.2f us/frame %08x\n", (double)(clock() - start) * 1e6 / CLOCKS_PER_SEC / frames,
               witness);
    }
}
