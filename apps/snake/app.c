#define LEVELS 6
#include "arcade.h"
const char *app_title = "Snake";
static const char *mission = "Eat the fruit. Wrap through the edges.";
static const char *steer_hint = "Turn", *action_hint = "Slow";
enum { COLS = 25, ROWS = 16, STEP = 18 };
typedef struct {
    int x, y;
} Pt;
static Pt body[48], fruit, gold;
static const int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
static int length, dir, queued, cool, phase, interval, slow, energy, eaten, goal, bonus, chain,
    timer;
static uint32_t backdrop[W * H];
static bool same(Pt a, Pt b) { return a.x == b.x && a.y == b.y; }
static int px(int x) { return 24 + x * STEP; }
static int py(int y) { return 52 + y * STEP; }
static bool rock(int x, int y) {
    int u = abs(x - 12), v = abs(2 * y - 15);
    switch (level) {
    case 2:
        return u <= 3 && v == 9;
    case 3:
        return u == 7 && v <= 7;
    case 4:
        return (u == 8 && v >= 7 && v <= 11) || (u <= 1 && v == 7);
    case 5:
        return (u == 6 && v <= 7) || (v == 11 && u <= 4);
    case 6:
        return ((v == 9 && u >= 3 && u <= 8) || (u == 8 && v >= 5 && v <= 9) ||
                (u == 0 && v >= 5 && v <= 9));
    default:
        return false;
    }
}
static bool occupied(Pt p, int n) {
    for (int i = 0; i < n; i++)
        if (same(p, body[i]))
            return true;
    return false;
}
static Pt free_cell(void) {
    int offset = roll(ROWS * COLS);
    for (int i = 0; i < ROWS * COLS; i++) {
        int k = (i + offset) % (ROWS * COLS);
        Pt p = {k % COLS, k / COLS};
        if (!rock(p.x, p.y) && !occupied(p, length) && !same(p, fruit) &&
            (!bonus || !same(p, gold)) && abs(body[0].x - p.x) + abs(body[0].y - p.y) > 3)
            return p;
    }
    return (Pt){0, 0};
}
static void garden(void) {
    field_sky(0x0d1f39, 0x261d51, 180);
    for (int y = 0; y < ROWS; y++)
        for (int x = 0; x < COLS; x++) {
            int a = px(x), b = py(y);
            unsigned c = mix(0x103044, 0x28204c, 16 * y);
            rect(a - 9, b - 9, 17, 17, (x + y) % 2 ? c : mix(c, 0x397db1, 16));
            rect(a, b, 1, 1, 0x42517b);
            if (rock(x, y)) {
                rounded(a - 8, b - 8, 17, 17, 4, 0x6357b8);
                rounded(a - 8, b - 8, 17, 13, 4, 0x9792ed);
                rect(a - 5, b - 7, 9, 2, 0xd1d4ff);
                rect(a - 4, b + 1, 3, 2, 0x7774d9);
            }
        }
    for (int y = 0; y < ROWS; y += 3)
        for (int x = 0; x < 2; x++)
            triangle(x ? 469 : 10, py(y), 6, x ? 1 : -1, 0x519bbb);
    memcpy(backdrop, fb, sizeof fb);
}
static void start_level(void) {
    length = 5;
    dir = queued = cool = phase = slow = eaten = bonus = timer = chain = 0;
    energy = 240;
    interval = 25 - 2 * level;
    goal = 4 + level;
    for (int i = 0; i < length; i++)
        body[i] = (Pt){(level == 5 ? 11 : level == 3 ? 10 : 9) - i, 8};
    fruit = (Pt){14, 8};
    garden();
}
static void steer(int delta, bool wheel) {
    // One quarter-turn per cell. A long wheel swipe must not reverse the snake.
    if (!queued && (!wheel || !cool)) {
        queued = delta > 0 ? 1 : -1;
        if (wheel)
            cool = 16;
    }
}
static void special(void) {
    if (energy > 0)
        slow = 32;
}
static void advance(void) {
    if (cool)
        cool--;
    if (timer && !--timer)
        chain = 0;
    if (bonus)
        bonus--;
    bool brake = energy && (held || slow);
    if (brake)
        energy--;
    if (slow)
        slow--;
    phase += brake ? 1 : 2;
    if (phase < 2 * interval)
        return;
    phase -= 2 * interval;
    dir = (dir + queued + 4) % 4;
    queued = 0;
    Pt p = {(body[0].x + dx[dir] + COLS) % COLS, (body[0].y + dy[dir] + ROWS) % ROWS};
    bool eat = same(p, fruit);
    if (rock(p.x, p.y)) {
        stop("Rocky landing");
        return;
    }
    if (occupied(p, length - !eat)) {
        stop("Tangled up!");
        return;
    }
    if (eat)
        length++;
    memmove(body + 1, body, (length - 1) * sizeof *body);
    body[0] = p;
    if (bonus && same(p, gold)) {
        earn(100);
        bonus = 0;
        energy = 240;
        shout(px(p.x), py(p.y), "+100  Full slow", GOLD);
        burst(px(p.x), py(p.y), GOLD);
    }
    if (eat) {
        chain = clamp(chain + 1, 1, 5);
        timer = 420;
        earn(20 * chain);
        char reward[24];
        snprintf(reward, sizeof reward, "+%d", 20 * chain);
        shout(px(p.x), py(p.y), reward, TEAL);
        energy = clamp(energy + 64, 0, 240);
        burst(px(p.x), py(p.y), PINK);
        if (++eaten == goal) {
            earn(100 * level);
            finish();
            return;
        }
        if (eaten % 3 == 0)
            interval--;
        fruit = free_cell();
        if (eaten % 2 == 0) {
            gold = free_cell();
            bonus = 480;
        }
    }
}
static void apple(int x, int y, unsigned c) {
    circle(x, y + 3, 9, 0x10213e);
    disk(x - 3, y, 6, c);
    disk(x + 3, y, 6, c);
    rounded(x - 6, y + 1, 13, 7, 3, mix(c, 0xaf195c, 65));
    rect(x - 5, y - 3, 4, 2, PAPER);
    rect(x - 1, y - 9, 2, 5, 0xe29b63);
    rounded(x + 1, y - 10, 6, 4, 2, TEAL);
}
static void draw_game(void) {
    memcpy(fb, backdrop, sizeof fb);
    apple(px(fruit.x), py(fruit.y), PINK);
    if (bonus) {
        int x = px(gold.x), y = py(gold.y);
        apple(x, y, GOLD);
        star(x + 9, y - 7, 2 + (frames / 16) % 3, PAPER);
        rect(x - 9, y + 10, bonus * 18 / 480, 2, GOLD);
    }
    if (queued) {
        int next = (dir + queued + 4) % 4;
        star(px(body[0].x) + 12 * dx[next], py(body[0].y) + 12 * dy[next], 2, GOLD);
    }
    for (int i = length - 1; i >= 0; i--) {
        Pt p = body[i];
        int x = px(p.x), y = py(p.y);
        int r = i == length - 1 ? 6 : i ? 8 : 9;
        unsigned c = i ? mix(TEAL, 0x278ce5, i * 208 / length) : 0xc1ff87;
        if (i && abs(body[i - 1].x - p.x) + abs(body[i - 1].y - p.y) == 1)
            rect(x - 6 + (body[i - 1].x - p.x) * 9, y - 6 + (body[i - 1].y - p.y) * 9, 13, 13, c);
        rounded(x - r, y - r + 2, r * 2 + 1, r * 2 + 1, 5, 0x10233b);
        rounded(x - r, y - r, r * 2 + 1, r * 2 + 1, 5, mix(c, 0x007589, 110));
        rounded(x - r, y - r, r * 2 + 1, r * 2 - 2, 5, c);
        rect(x - 4, y - r + 2, 7, 1, mix(c, PAPER, 145));
        if (!i) {
            for (int j = -1; j <= 1; j += 2) {
                int a = x + dx[dir] * 4 + dy[dir] * 5 * j, b = y + dy[dir] * 4 + dx[dir] * 5 * j;
                disk(a, b, 3, PAPER);
                disk(a + dx[dir], b + dy[dir], 2, INK);
            }
            if (frames % 90 < 28)
                rect(x + dx[dir] * 11 - 1, y + dy[dir] * 11 - 1, 3 + abs(dx[dir]) * 2,
                     3 + abs(dy[dir]) * 2, PINK);
        } else if (i % 2 == 0)
            rect(x - 2, y - 2, 4, 3, mix(c, PAPER, 90));
    }
    char info[32];
    snprintf(info, sizeof info, "%d / %d fruit", eaten, goal);
    hud(info, -1);
    rect(15, 333, 450, 3, 0x323d64);
    rect(15, 333, 450 * energy / 240, 3, TEAL);
    if (chain > 1) {
        snprintf(info, sizeof info, "x%d", chain);
        label(99, 24, BODY, info, PINK);
        rect(99, 28, timer * 25 / 420, 2, PINK);
    }
}
static bool rules_test(void) {
    for (int i = 0; i < 20; i++)
        advance();
    if (eaten != 1 || length != 6 || points != 20)
        return false;
    steer(5, true);
    steer(1, true);
    for (int i = 0; i < interval; i++)
        advance();
    return dir == 1 && body[0].y == 9;
}
#include "arcade.inc"
