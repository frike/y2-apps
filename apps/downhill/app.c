#define LEVELS 5
#include "arcade.h"
const char *app_title = "Downhill";
static char mission[48];
static const char *steer_hint = "Carve", *action_hint = "Jump";
enum { MAX_GATES = 18, GAP = 400, HORIZON = 101, SKI = 270 };
static int gates[MAX_GATES], pine[MAX_GATES], logs[MAX_GATES], total, passed, hits, streak;
static int x, target, dist, lives, flight, rest, stun, lean, height;
static uint32_t mountain[W * H];
static void ridge(int x0, int y0, int half, int h, unsigned a, unsigned b) {
    for (int y = 0; y < h; y++) {
        int w = half * y / h, split = y / 5 + (int)(hash32(y / 5) % 6);
        rect(x0 - w, y0 + y, w + split, 1, a);
        rect(x0 + split, y0 + y, w - split, 1, b);
        if (y < h / 3) {
            for (int j = -w; j <= w; j++) {
                int edge = h / 6 + abs(j * 3 + 12) % 12 + (int)(hash32((j + 150) / 4) % 4);
                if (y < edge)
                    rect(x0 + j, y0 + y, 1, 1, j < split ? 0xffebfa : 0xbab8fc);
            }
        }
    }
}
static void scenery(void) {
    field_sky(level % 2 ? 0x433885 : 0x26366e, 0xff89a7, 35);
    for (int y = 35; y < 116; y++)
        rect(0, y, 480, 1, mix(level % 2 ? 0x65439e : 0x284482, 0xffac99, 3 * (y - 35)));
    for (int i = 0; i < 30; i++)
        star(hash32(i) % 480, 36 + hash32(i + 73) % 46, i % 7 ? 0 : 2, 0xffddda);
    disk(318, 75, 24, 0xffd69a);
    disk(318, 75, 20, 0xffefb4);
    for (int i = 0; i < 4; i++)
        rect(296, 76 + i * 5, 44, 1, 0xffb498);
    ridge(101, 39, 100, 80, 0x9484dd, 0x645aa9);
    ridge(215, 60, 77, 64, 0x927cce, 0x65549b);
    ridge(440, 44, 140, 80, 0xa98bdb, 0x6960b7);
    ridge(19, 63, 80, 67, 0x7569bc, 0x554b94);
    ridge(365, 73, 72, 48, 0x7f76cf, 0x5c54ac);
    for (int i = 0; i < 480; i += 4) {
        int h = 3 + abs(i - 240) / 14 + hash32(i) % 7;
        for (int j = 0; j < h; j++)
            rect(i - j / 4, 110 - h + j, j / 2 + 1, 1, 0x4c519c);
    }
    for (int y = 109; y < 339; y++) {
        int w = (y - HORIZON) * 11 / 6;
        rect(0, y, 480, 1, mix(0x909fee, 0xc0d5ff, y - 109));
        rect(240 - w, y, 2 * w, 1, mix(0xd0ceff, 0xfbfbff, y - 109));
    }
    memcpy(mountain, fb, sizeof fb);
}
static void start_level(void) {
    x = target = passed = hits = streak = flight = rest = stun = lean = height = 0;
    dist = -380 * 120;
    lives = 3;
    total = 8 + 2 * level;
    snprintf(mission, sizeof mission, "Pass %d gates. Jump the logs.", total * 2 / 3);
    int a = 0;
    for (int i = 0; i < total; i++) {
        if (i)
            a = clamp(a + (roll(2) ? 1 : -1) * (65 + roll(55)), -145, 145);
        gates[i] = a;
        pine[i] = clamp(a + (a > 0 ? -1 : 1) * (102 + roll(66)), -198, 198);
        logs[i] = i % 4 == 2 || (level > 2 && i % 4 == 0 && i);
    }
    scenery();
}
static void steer(int delta, bool wheel) {
    target = clamp(target + delta * (wheel ? 26 : 34), -206, 206);
}
static void special(void) {
    if (!rest && !stun) {
        flight = 78;
        rest = 118;
    }
}
static void crash(void) {
    if (stun)
        return;
    streak = 0;
    stun = 98;
    burst(240 + x, SKI, PINK);
    shout(240 + x, SKI - 39, "Ouch!", PINK);
    if (!--lives)
        stop("Wipeout!");
}
static void advance(void) {
    if (rest)
        rest--;
    if (stun)
        stun--;
    if (flight)
        flight--;
    height = flight * (78 - flight) / 34;
    target = clamp(target + 3 * (right - left), -206, 206);
    x += clamp(target - x, -3, 3);
    int angle = clamp(target - x, -12, 12);
    lean += clamp(angle - lean, -1, 1);
    int before = dist;
    dist += 184 + level * 21 + streak * 3;
    int marker = passed * GAP * 120, log = marker - GAP * 60;
    if (logs[passed] && before < log && dist >= log) {
        if (height < 10) {
            crash();
            if (mode == FAILED)
                return;
        } else {
            earn(80);
            burst(240 + x, SKI - height, GOLD);
            shout(240 + x, SKI - 60 - height, "Air +80", GOLD);
        }
    }
    if (dist < marker)
        return;
    if (abs(x - pine[passed]) <= 22)
        crash();
    if (mode == FAILED)
        return;
    int d = abs(x - gates[passed]);
    if (d <= 59 - 3 * level) {
        hits++;
        streak = clamp(streak + 1, 1, 6);
        earn(streak * 10 + (d <= 15 ? 25 : 0));
        burst(240 + x, SKI - 15, d <= 15 ? GOLD : TEAL);
        char reward[32];
        snprintf(reward, sizeof reward, "%s +%d", d <= 15 ? "Perfect" : "Gate",
                 streak * 10 + (d <= 15 ? 25 : 0));
        shout(240 + x, SKI - 60 - height, reward, d <= 15 ? GOLD : TEAL);
    } else {
        streak = 0;
        if (!stun)
            shout(240 + x, SKI - 60 - height, "Miss", 0xffadbc);
    }
    if (++passed == total) {
        if (hits >= total * 2 / 3) {
            earn(lives * 100);
            finish();
        } else
            stop("Missed gates");
    }
}
static void tree(int a, int y, int h) {
    if (a < -h || a >= 480 + h || h < 4)
        return;
    int w = h / 4;
    rect(a - w, y - 1, w * 2 + 5, 3, 0x909ed9);
    rect(a - h / 14, y - h / 4, h / 7 + 1, h / 4, 0x623962);
    for (int j = 2; j >= 0; j--) {
        int top = y - h + j * h / 5;
        for (int k = 0; k < h * 4 / 10; k++) {
            int r = k * (5 + j) / 10;
            rect(a - r, top + k, 2 * r + 1, 1, k < h / 6 ? 0xe9fdff : 0x1d5267);
            rect(a - r, top + k, r, 1, k < h / 6 ? PAPER : 0x288888);
        }
    }
}
static int scale(int z) { return 256 * 220 / (220 + z); }
static void skier(int a, int y) {
    int t = lean / 2;
    if (stun && (stun / 10) % 2)
        return;
    for (int i = -1; i <= 1; i += 2) {
        int u = a + i * 8;
        rounded(u - 3, y - 17, 7, 23, 3, 0x333367);
        rounded(u - 2, y - 14, 4, 19, 2, 0x8795f8);
        rect(u - 2, y - 4, 5, 4, TEAL);
        rounded(a + i * 6 - 4, y - 15, 9, 13, 3, 0x22234d);
        rect(a + t + 15 * i, y - 20, 2, 19, 0x464678);
        rounded(a + t + 13 * i - 3, y - 26, 8, 11, 3, 0xee3860);
        disk(a + t + 15 * i, y - 16, 4, 0x27254d);
    }
    rounded(a - 12 + t, y - 34, 25, 24, 7, 0xb32653);
    rounded(a - 12 + t, y - 34, 25, 18, 6, 0xff4a5d);
    rect(a - 10 + t, y - 18, 21, 3, 0xffb055);
    rounded(a - 8 + t, y - 29, 16, 16, 4, 0x553281);
    rect(a - 5 + t, y - 24, 10, 3, GOLD);
    int u = a + 2 * t;
    for (int i = 0; i < 24; i++)
        rect(u - 8 - i, y - 32 + i / 4 + ((i + frames / 6) % 12 < 6 ? 1 : 0), 2, 5, 0xff933e);
    rounded(u - 14, y - 50, 28, 21, 8, 0x292750);
    rounded(u - 13, y - 52, 26, 17, 7, PINK);
    rect(u - 12, y - 43, 25, 4, 0xffd892);
    rect(u - 8, y - 50, 10, 2, 0xffb3bc);
    disk(u, y - 54, 5, GOLD);
    disk(u - 1, y - 55, 3, 0xfff0cc);
    rounded(u - 12, y - 38, 25, 5, 2, 0x674778);
}
static void draw_game(void) {
    memcpy(fb, mountain, sizeof fb);
    int travel = dist / 120;
    for (int i = 0; i < 145; i++) {
        int z = ((int)(hash32(i + 17) % 1250) + 12500 - travel) % 1250;
        int s = scale(z), center = 240 + ((int)(hash32(i) % 1100) - 550) * s / 256;
        rect(center, HORIZON + 169 * s / 256, 2, 1 + s / 39, i % 3 ? 0xffffff : 0xb1b5ed);
    }
    for (int i = 0; i < 12; i++) {
        int z = (11000 - travel + 91 * (11 - i)) % 1092 - 55, s = scale(z);
        for (int j = -1; j <= 1; j += 2)
            tree(240 + j * 320 * s / 256, HORIZON + 169 * s / 256, 110 * s / 256);
    }
    for (int i = clamp(passed + 4, 0, total - 1); i >= 0; i--) {
        int z = i * GAP - travel;
        if (z < -69 || z > 1610)
            continue;
        int s = scale(z), y = HORIZON + 169 * s / 256, a = 240 + gates[i] * s / 256;
        tree(240 + pine[i] * s / 256, y, 76 * s / 256);
        unsigned color = i % 2 ? 0x146bef : 0xf32e61;
        for (int j = -1; j <= 1; j += 2) {
            int b = a + j * (59 - level * 3) * s / 256, h = 60 * s / 256, w = 22 * s / 256;
            rect(b - 1, y - h, 3, h, color);
            rect(b, y - h / 2, 1, h / 3, PAPER);
            rect(b - 5, y - 1, 12, 2, 0x909ed9);
            for (int k = 0; k < w; k++)
                rect(b + k * j, y - h + k / 4, 1, w - 2 * k / 3, color);
            rect(b - 1, y - h, 3, h / 8, PAPER);
        }
        if (i >= passed)
            jewel(a, y - 16 * s / 256, clamp(9 * s / 256, 3, 10), GOLD);
        if (logs[i] && z - GAP / 2 >= -60) {
            int q = scale(z - GAP / 2), b = HORIZON + 169 * q / 256, w = 230 * q / 256;
            int h = clamp(13 * q / 256, 3, 17);
            rounded(240 - w, b - h, 2 * w, h, 2, 0x73384f);
            rect(240 - w + 2, b - h, 2 * w - 4, h / 3, 0xe68c53);
            for (int j = -3; j <= 3; j++)
                rect(238 + j * w / 4, b - h, 4, h, GOLD);
            int ahead = z - GAP / 2;
            if (ahead > 0 && ahead < 245 && !flight) {
                bool now = ahead < (184 + level * 21 + streak * 3) * 68 / 120;
                box(196, b - h - 25, 88, 21, 6, now ? 0x173052 : 0x52214a);
                middle(240, b - h - 9, SMALL, now ? "JUMP!" : "Log", now ? TEAL : GOLD);
            }
        }
    }
    for (int j = -1; j <= 1; j += 2)
        for (int i = 0; i < 70; i++)
            rect(240 + x + j * 8 - i * lean / 16, SKI + 6 + i, 3, 1, 0xb2bde9);
    rounded(217 + x, SKI - 2, 46, 8, 4, 0x828fd5);
    skier(240 + x, SKI - height);
    char text[48];
    snprintf(text, sizeof text, "Gates  %d / %d", hits, total);
    hud(text, lives);
    if (mode == PLAYING) {
        int start = 240 - total * 4;
        for (int i = 0; i < total; i++)
            rect(start + i * 8, 29, 6, 2,
                 i < hits            ? TEAL
                 : i < total * 2 / 3 ? 0xa9aedb
                                     : 0x444972);
        if (hits >= total * 2 / 3)
            star(start + total * 8 + 5, 28, 3, TEAL);
        if (rest) {
            rect(6, 43, 60, 4, 0x414466);
            rect(6, 43, 60 * (118 - rest) / 118, 4, TEAL);
        }
    }
    rect(0, 335, 480, 3, 0x787db2);
    rect(0, 335, (travel + 380) * 480 / ((total - 1) * GAP + 380), 3, TEAL);
    if (streak > 1) {
        snprintf(text, sizeof text, "x%d", streak);
        label(105, 24, BODY, text, TEAL);
    }
}
static bool rules_test(void) {
    special();
    for (int i = 0; i < 39; i++)
        advance();
    if (height < 40)
        return false;
    while (!passed)
        advance();
    return hits == 1 && streak == 1 && lives == 3;
}
#include "arcade.inc"
