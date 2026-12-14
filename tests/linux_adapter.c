#ifdef NDEBUG
#undef NDEBUG
#endif
/* Exercise the ARM fbdev packing and Y2 key handling without any real devices. */
#define fb fb_handle
#define main player_entry
#include "../src/linux.c"
#undef main
#undef fb
#include "../apps/orbit/game.c"
#include "../apps/orbit/app.c"
#include <assert.h>

static void send_key(int tx, int rx, int code, int val, int us) {
    struct input_event e = {0};
    e.type = EV_KEY;
    e.code = code;
    e.value = val;
    e.input_event_usec = us;
    assert(write(tx, &e, sizeof e) == sizeof e);
    events(rx);
}
int main(void) {
    int a[2], b[2];
    assert(!pipe(a) && !pipe(b));
    nav = a[0];
    wheel = b[0];
    assert(fcntl(nav, F_SETFL, O_NONBLOCK) != -1);
    assert(fcntl(wheel, F_SETFL, O_NONBLOCK) != -1);
    init_game(0);
    send_key(b[1], wheel, 108, 1, 10000);
    assert(g.target == 254);
    send_key(b[1], wheel, 108, 0, 11000);
    assert(g.target == 254);
    send_key(b[1], wheel, 109, 1, 13500);
    assert(g.target == 254);
    send_key(b[1], wheel, 108, 1, 30000);
    assert(g.target == 268);
    send_key(b[1], wheel, 104, 1, 32000);
    assert(g.target == 254);
    send_key(a[1], nav, 28, 1, 34000);
    assert(state() == PLAY);
    send_key(a[1], nav, 164, 1, 35000);
    assert(state() == PAUSED);
    send_key(a[1], nav, 105, 1, 37000);
    assert(left);
    send_key(a[1], nav, 105, 0, 39000);
    assert(!left);
    send_key(a[1], nav, 106, 1, 41000);
    assert(right);
    send_key(a[1], nav, 106, 0, 43000);
    assert(!right);
    send_key(a[1], nav, 158, 1, 45000);
    assert(close_requested);
    init_game(0);
    for (int bits = 16; bits <= 32; bits += 16) {
        vi.bits_per_pixel = bits;
        vi.yoffset = 1;
        vi.xoffset = 2;
        vi.red.length = vi.blue.length = bits == 16 ? 5 : 8;
        vi.green.length = bits == 16 ? 6 : 8;
        vi.red.offset = bits == 16 ? 11 : 16;
        vi.green.offset = bits == 16 ? 5 : 8;
        fi.line_length = WIDTH * (bits / 8) + 16;
        base = calloc(HEIGHT + 2, fi.line_length);
        assert(base);
        display();
        uint8_t *first = base + fi.line_length + 2 * (bits / 8);
        assert(!base[0] && !first[-1] && !base[(HEIGHT + 1) * fi.line_length]);
        assert(fb[0] == rgb(INK));
        for (int y = 0; y < HEIGHT; y++) {
            const uint8_t *line = first + y * fi.line_length;
            for (int x = 0; x < WIDTH; x++) {
                const uint8_t *rgba = (const uint8_t *)&fb[y * WIDTH + x];
                unsigned r = rgba[0], g = rgba[1], b = rgba[2];
                if (bits == 16)
                    assert(((const uint16_t *)line)[x] == ((r / 8 << 11) | (g / 4 << 5) | b / 8));
                else
                    assert(((const uint32_t *)line)[x] == (0xff000000u | r << 16 | g << 8 | b));
            }
        }
        action();
        display();
        for (int frame = 0; frame < 160; frame++) {
            tick(0);
            tick(0);
            display();
        }
        size_t size = (HEIGHT + 2) * fi.line_length;
        uint8_t *incremental = base;
        base = calloc(1, size);
        assert(base);
        cached = 0;
        display();
        assert(!memcmp(incremental, base, size));
        free(incremental);
        free(base);
        init_game(0);
    }
    puts("Y2 input and 16/32-bit framebuffer simulation passed");
}
