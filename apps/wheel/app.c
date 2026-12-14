#include "ui.h"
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
    circle(CX, CY, 91, 0x293d53);
    circle(CX, CY, 89, 0x1b2c40);
    for (int i = 0; i < 48; i++) {
        int x = CX + pos[i][0], y = CY + pos[i][1];
        int dist = ((point - i) * direction + 48) % 48;
        unsigned c =
            direction && dist < 9 ? mix(TEAL, 0x43536c, dist * 28) : (i % 4 ? 0x465b73 : 0x9eaec8);
        circle(x, y, i == point ? 6 : i % 4 ? 1 : 2, i == point ? GOLD : c);
    }
    circle(CX, CY, 41, INK);
    circle(CX, CY, 37, active(SELECT) ? PAPER : TEAL);
    char n[12];
    snprintf(n, sizeof n, "%d", point);
    middle(CX, CY + 10, LARGE, n, INK);
    middle(CX, CY - 58, SMALL, "Back", MUTED);
    transport(CX - 65, CY, -1, active(PREV) ? TEAL : PAPER);
    transport(CX + 65, CY, 1, active(NEXT) ? TEAL : PAPER);
    unsigned c = active(PLAY_KEY) ? TEAL : PAPER;
    triangle(CX - 10, CY + 65, 10, 1, c);
    rect(CX + 3, CY + 59, 3, 13, c);
    rect(CX + 9, CY + 59, 3, 13, c);
}
uint32_t *app_pixels(void) {
    background();
    label(20, 43, LARGE, "Wheel Check", PAPER);
    int tested = 0;
    for (int i = 0; i < 4; i++)
        if (seen[i])
            tested++;
    char progress[32];
    snprintf(progress, sizeof progress, "%d / 4 buttons", tested);
    end_label(459, 39, BODY, progress, tested == 4 ? TEAL : MUTED);
    dial();
    box(250, 70, 210, 210, 16, PANEL);
    for (int i = 0; i < 2; i++) {
        int x = 267 + i * 94;
        label(x, 96, SMALL, i ? "Right" : "Left", MUTED);
        char n[8];
        snprintf(n, sizeof n, "%d", i ? cw : ccw);
        label(x, 125, TITLE, n, direction == (i ? 1 : -1) ? GOLD : PAPER);
    }
    rect(267, 139, 176, 1, 0x384259);
    for (int i = 0; i < 4; i++) {
        int y = 167 + i * 31;
        circle(272, y - 6, 5, active(i) ? GOLD : seen[i] ? TEAL : 0x49546c);
        label(288, y, BODY, names[i], active(i) ? TEAL : PAPER);
        char n[8];
        snprintf(n, sizeof n, "%d", seen[i]);
        end_label(442, y, BODY, n, seen[i] ? TEAL : MUTED);
    }
#ifdef __APPLE__
    hint(21, "R", "Reset");
    hint(350, "Esc", "Apps");
    middle(235, 332, SMALL, "Scroll to turn", MUTED);
#else
    hint(327, "Back", "Apps");
    label(22, 332, SMALL, "Turn the wheel or press a button", MUTED);
#endif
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
