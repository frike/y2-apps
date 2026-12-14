// Exercise the actual launcher without starting any AppRuns or opening a window.
#include <assert.h>
#include "menu.c"

int main(void) {
    catalog();
    assert(COUNT >= PAGE);
    for (int i = 0; i < COUNT; i++)
        ready[i] = 1;

    // Test the first six items and any following pages from the extra app test.
    for (int i = 0; i < COUNT; i++) {
        assert(selected == i);
        int x = center_x(i % PAGE), y = center_y(i % PAGE);
        assert(tile_at(x, y) == i && tile_at(x, y + 65) == i);
        if (i + 1 == COUNT && i % PAGE != PAGE - 1) {
            int unused = (i + 1) % PAGE;
            assert(tile_at(center_x(unused), center_y(unused)) == -1);
        }
        assert(app_pixels()[(y - ICON / 2 - 6) * W + x] == rgb(FOCUS));
        app_event((Event){TAP, x, y});
        assert(pending == i);
        pending = -1;
        app_event((Event){TURN, 1, 0});
    }
    assert(selected == COUNT - 1 && !app_animating());
    for (int i = COUNT - 1; i >= PAGE; i--) {
        app_event((Event){PREV, 1, 0});
        assert(selected == i - 1);
    }
    app_event((Event){TURN, 0, -1});
    assert(selected == 2);
    app_event((Event){TURN, 0, 1});
    assert(selected == 5);
    if (COUNT == PAGE + 1) {
        app_event((Event){TURN, 0, 1});
        assert(selected == PAGE);
        app_event((Event){TURN, 0, -1});
        assert(selected == COLUMNS);
    }
    app_event((Event){TAP, 4, 345});
    assert(pending == -1 && !close_requested);
    app_event((Event){TAP, 15, 21});
    assert(close_requested);
    close_requested = 0;

    // Two built-in apps remain usable with no signed folders on the player.
    COUNT = 2;
    selected = 0;
    for (int i = 0; i < COUNT; i++) {
        assert(tile_at(center_x(i), center_y(i)) == i);
        assert(app_pixels());
    }
    ready[1] = 0;
    app_event((Event){TAP, center_x(1), center_y(1)});
    assert(selected == 1 && pending == -1 && status == 1);
    app_event((Event){TURN, -1, 0});
    assert(selected == 0 && status == 0);
    puts("Grid focus, hit targets, navigation, Back and unavailable app OK");
}
