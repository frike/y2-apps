#include "platform.h"
enum { WIDTH = W, HEIGHT = H };
static uint32_t fb[W * H];
#include "pocket.h"
#include "positions.h"
const char *app_title = "Wheel Check";
enum { CX = 126, CY = 175 };
static int point, cw, ccw, down[4], seen[4], pulse[4], direction;
static const char *names[] = {"Previous", "Next", "Center", "Play"};
void app_init(void) {
    point = cw = ccw = direction = 0;
    memset(seen, 0, sizeof seen);
    memset(down, 0, sizeof down);
    memset(pulse, 0, sizeof pulse);
}
static int hit(int x, int y) {
    x -= CX;
    y -= CY;
    if (x * x + y * y > 106 * 106)
        return -1;
    if (x * x + y * y <= 40 * 40)
        return SELECT;
    if (abs(x) > abs(y))
        return x < 0 ? PREV : NEXT;
    return y > 0 ? PLAY_KEY : BACK;
}
void app_event(Event e) {
    int k = e.key;
    if (k == TAP) {
        if (e.y >= 306) {
            if (e.x < 150)
                k = RESET;
            else if (e.x > 322)
                k = BACK;
            else
                return;
        } else
            k = hit(e.x, e.y);
        e.x = 1;
    }
    if (k == RESET && e.x) {
        app_init();
        return;
    }
    if (k == BACK && e.x) {
        close_requested = 1;
        return;
    }
    if (k == BLUR) {
        memset(down, 0, sizeof down);
        memset(pulse, 0, sizeof pulse);
        return;
    }
    if (k == TURN && e.x) {
        point = (point + 48 + (e.x % 48)) % 48;
        direction = e.x > 0 ? 1 : -1;
        if (e.x > 0)
            cw = (cw + e.x) % 10000;
        else
            ccw = (ccw - e.x) % 10000;
    }
    if (k >= PREV && k <= PLAY_KEY) {
        if (e.x && !down[k]) {
            seen[k] = (seen[k] + 1) % 1000;
            pulse[k] = 15;
        }
        down[k] = e.key != TAP && e.x;
    }
}
void app_step(void) {
    for (int i = 0; i < 4; i++)
        if (pulse[i])
            pulse[i]--;
}
bool app_animating(void) { return pulse[0] || pulse[1] || pulse[2] || pulse[3]; }
static bool active(int k) { return down[k] || pulse[k]; }
static void transport(int x, int y, int sign, unsigned c) {
    triangle(x - 8 * sign, y, 8, sign, c);
    triangle(x, y, 8, sign, c);
    rect(x + 9 * sign - 1, y - 6, 2, 13, c);
}
static void dial(void) {
    circle(CX, CY, 108, INK);
    circle(CX, CY, 104, PAPER);
    for (int i = 0; i < 48; i++) {
        int x = pos[i][0], y = pos[i][1];
        int dist = ((point - i) * direction + 48) % 48;
        unsigned c = direction && dist < 8 ? mix(RED, INK, dist * 28) : INK;
        for (int r = i % 4 ? 95 : 90; r <= 101; r++)
            rect(CX + x * r / 100 - 1, CY + y * r / 100 - 1, 3, 3, c);
    }
    circle(CX, CY, 85, INK);
    circle(CX, CY, 42, PRINT);
    circle(CX, CY, 38, active(SELECT) ? GOLD : PAPER);
    int x = CX + pos[point][0], y = CY + pos[point][1];
    circle(x, y, 9, INK);
    circle(x, y, 7, RED);
    char n[12];
    snprintf(n, sizeof n, "%02d", point);
    counter(CX, CY + 11, LARGE, n, INK);
    middle(CX, CY - 56, BODY, "Back", PAPER);
    transport(CX - 64, CY, -1, active(PREV) ? GOLD : PAPER);
    transport(CX + 64, CY, 1, active(NEXT) ? GOLD : PAPER);
    unsigned c = active(PLAY_KEY) ? GOLD : PAPER;
    triangle(CX - 10, CY + 65, 10, 1, c);
    rect(CX + 3, CY + 59, 3, 13, c);
    rect(CX + 9, CY + 59, 3, 13, c);
}
uint32_t *app_pixels(void) {
    rect(0, 0, W, H, PAPER);
    rect(0, 0, W, 48, INK);
    rect(0, 48, 160, 4, RED);
    rect(160, 48, 160, 4, GOLD);
    rect(320, 48, 160, 4, TEAL);
    label(17, 33, TITLE, app_title, PAPER);
    int tested = 0;
    for (int i = 0; i < 4; i++)
        if (seen[i])
            tested++;
    char progress[32];
    snprintf(progress, sizeof progress, "%d / 4 buttons", tested);
    end_label(460, 31, BODY, progress, tested == 4 ? TEAL : PAPER);
    dial();
    rect(252, 70, 209, 66, INK);
    rect(356, 80, 1, 46, 0x48615a);
    for (int i = 0; i < 2; i++) {
        int x = 304 + i * 104;
        middle(x, 92, SMALL, i ? "Right" : "Left", MUTED);
        char n[8];
        snprintf(n, sizeof n, "%04d", i ? cw : ccw);
        counter(x, 123, TITLE, n, direction == (i ? 1 : -1) ? GOLD : PAPER);
    }
    for (int i = 0; i < 4; i++) {
        int y = 164 + i * 36;
        if (active(i))
            rect(252, y - 22, 209, 34, GOLD);
        circle(265, y - 6, 6, INK);
        circle(265, y - 6, 4, active(i) ? RED : seen[i] ? PRINT : PAPER);
        label(283, y, BODY, names[i], INK);
        char n[8];
        snprintf(n, sizeof n, "%03d", seen[i]);
        counter(430, y, BODY, n, seen[i] ? PRINT : 0x726f56);
        rect(252, y + 11, 209, 1, 0xb9ad8c);
    }
    rect(0, 304, W, 56, INK);
#if defined(__APPLE__) || defined(Y2_DESKTOP)
    label(22, 338, BODY, "R   Reset", GOLD);
    middle(240, 338, BODY, "Scroll to turn", PAPER);
#else
    label(22, 338, BODY, "Turn the wheel or press a button", PAPER);
#endif
    end_label(458, 338, BODY, BACK_NAME "   Exit", GOLD);
    return fb;
}
int app_test(void) {
    app_init();
    app_event((Event){TURN, -3, 0});
    app_event((Event){TURN, 4, 0});
    for (int j = PREV; j <= PLAY_KEY; j++) {
        app_event((Event){j, 1, 0});
        app_event((Event){j, 0, 0});
        if (seen[j] != 1 || down[j])
            return 1;
    }
    if (point != 1 || cw != 4 || ccw != 3 || !app_pixels() || !app_animating())
        return 1;
    for (int i = 0; i < 16; i++)
        app_step();
    if (app_animating())
        return 1;
    app_event((Event){RESET, 1, 0});
    app_event((Event){TAP, CX, CY});
    if (seen[SELECT] != 1 || point || cw || ccw)
        return 1;
    app_event((Event){BACK, 1, 0});
    puts("Wheel Check: both directions, buttons, idle and reset OK");
    return !close_requested;
}
