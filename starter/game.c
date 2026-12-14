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
        shout(x(target), 235, "Miss", RED);
        if (!--lives) stop("Out of stars");
    }
    // Pick a different lane every time.
    target = (target + 1 + roll(LANES - 1)) % LANES;
    age = 0;
}

static void skyline(int base) {
    rect(0, 0, W, H, 0x103742);
    field_sky(0x103742, 0x247377, 130);
    disk(410, 106, 20, PAPER);
    disk(402, 99, 19, 0x164449);
    for (int i = 0; i < 82; i++) {
        int h = 16 + (int)(hash32(i) % 40);
        rect(i * 6, base - h, 6, h, INK);
        if (i % 3) rect(i * 6 + 2, base + 7 - h, 2, 3, GOLD);
    }
}

#define TITLE_SCENE
static void title_scene(void) {
    skyline(264);
    wordmark(240, 49, &game_title, PAPER);
    for (int i = 0; i < 3; i++) {
        int x = 132 + i * 108, y = i == 1 ? 175 : 145;
        rect(x - 2, y - 51, 4, 45, 0xd69537);
        jewel(x, y, 23, GOLD);
        star(x, y, 13, PAPER);
    }
    rect(181, 218, 118, 12, TEAL);
    rect(195, 230, 90, 11, PRINT);
    rect(223, 218, 34, 12, PAPER);
}

static void draw_game(void) {
    skyline(339);
    for (int i = 0; i < LANES; i++) {
        int cx = x(i);
        for (int j = 63; j < 242; j += 12)
            rect(cx - 1, j, 2, 3, i == target ? GOLD : 0x50898a);
        box(cx - 31, 267, 62, 4, 2, i == ship ? TEAL : 0x578582);
    }
    int sx = x(ship), tx = x(target), ty = 66 + age * 181 / fall_time();
    if (magnet) box(sx - 110, 233, 220, 7, 3, GOLD);
    rect(sx - 26, 247, 52, 14, PRINT);
    rect(sx - 32, 242, 64, 10, TEAL);
    rect(sx - 8, 242, 16, 10, PAPER);
    for (int i = 3; i > 0; i--)
        circle(tx, ty - 8 * i, 6 - i, mix(GOLD, INK, 68 * i));
    jewel(tx, ty, 15, GOLD);
    star(tx, ty, 8, PAPER);

    if (mode == PLAYING) {
        rect(146, 295, 188, 28, INK);
        label(160, 314, SMALL, "Magnet", cooldown ? MUTED : TEAL);
        rect(225, 306, 92, 6, 0x38524d);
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
