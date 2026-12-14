// Edit this file. The two includes provide the score, screens and event loop.
#define LEVELS 3
#include "arcade.h"

const char *app_title = GAME_NAME; // From the .desktop file
static const char *mission = "Catch the stars. A magnet helps.";
static const char *steer_hint = "Move", *action_hint = "Magnet";

enum { LANES = 5, RECHARGE = 300 };
static int ship, target, age, lives, caught, streak, magnet, cooldown;
static int x(int lane) { return 64 + lane * 88; }
static int fall_time(void) { return 198 - 30 * level; } // 120 ticks per second
static int goal(void) { return 4 + level; }

static void start_level(void) {
    ship = 2;
    target = 3;
    lives = 3;
    age = caught = streak = magnet = cooldown = 0;
}

static void steer(int delta, bool wheel) {
    // One lane per button. A quick wheel flick can cross two lanes.
    ship = clamp(ship + (wheel ? clamp(delta, -2, 2) : delta), 0, LANES - 1);
}

static void special(void) {
    if (!cooldown) {
        magnet = 70;
        cooldown = RECHARGE;
    }
}

static void advance(void) {
    if (magnet) magnet--;
    if (cooldown) cooldown--;
    if (++age < fall_time()) return;

    if (target == ship || (magnet && abs(target - ship) == 1)) {
        int reward = 10 * clamp(++streak, 1, 5);
        earn(reward);
        burst(x(ship), 246, GOLD);
        char text[16];
        snprintf(text, sizeof text, "+%d", reward);
        shout(x(ship), 235, text, GOLD);
        if (++caught == goal()) finish();
    } else {
        streak = 0;
        shout(x(target), 235, "Miss", PINK);
        if (!--lives) stop("Out of stars");
    }
    // Pick a different lane every time.
    target = (target + 1 + roll(LANES - 1)) % LANES;
    age = 0;
}

static void draw_game(void) {
    field_sky(0x10183a, 0x48266f, 130);
    circle(410, 78, 20, 0xffedc4);
    circle(402, 71, 19, 0x191b43);
    for (int i = 0; i < 82; i++) {
        int h = 16 + (int)(hash32(i) % 40);
        rect(i * 6, 339 - h, 6, h, 0x1b1c42);
        if (i % 3) rect(i * 6 + 2, 346 - h, 2, 3, 0x67509a);
    }
    for (int i = 0; i < LANES; i++) {
        int cx = x(i);
        for (int j = 63; j < 242; j += 12)
            rect(cx - 1, j, 2, 3, i == target ? 0xb798a4 : 0x47436b);
        box(cx - 31, 267, 62, 4, 2, i == ship ? TEAL : 0x645188);
    }
    int sx = x(ship), tx = x(target), ty = 66 + age * 181 / fall_time();
    if (magnet) box(sx - 110, 233, 220, 7, 3, VIOLET);
    box(sx - 26, 247, 52, 14, 7, 0x268eaa);
    box(sx - 32, 242, 64, 10, 5, TEAL);
    circle(sx, 250, 6, PAPER);
    for (int i = 3; i > 0; i--)
        circle(tx, ty - 8 * i, 6 - i, mix(GOLD, 0x302459, 68 * i));
    jewel(tx, ty, 15, GOLD);
    star(tx, ty, 8, PAPER);

    if (mode == PLAYING) {
        box(146, 295, 188, 28, 12, HUD);
        label(160, 314, SMALL, "Magnet", cooldown ? MUTED : TEAL);
        rect(225, 306, 92, 6, 0x394467);
        rect(225, 306, 92 * (RECHARGE - cooldown) / RECHARGE, 6, TEAL);
    }
    char progress[32];
    snprintf(progress, sizeof progress, "Level %d    %d / %d", level, caught, goal());
    hud(progress, lives);
}

// The shared self-test also checks pause, resume and Back.
static bool rules_test(void) {
    start_level();
    steer(1, false);
    int before = points;
    for (int i = 0; i < fall_time(); i++) advance();
    return caught == 1 && lives == 3 && points == before + 10;
}

#include "arcade.inc"
