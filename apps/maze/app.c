#define TURN_BASED
#define LEVELS 6
#include "arcade.h"
const char *app_title = "Maze Escape";
static const char *mission = "Find the key. Escape through the portal.";
static const char *steer_hint = "Aim", *action_hint = "Go";
enum { STRIDE = 24, CELLS = STRIDE * 16 };
static const int dir4[4] = {1, STRIDE, -1, -STRIDE};
static int w, h, unit, ox, oy, start, exitway, key, player, aim, travel, moves, got, gemcount,
    treasure, lockout;
static unsigned char open_tile[CELLS], visited[CELLS], gems[CELLS];
static int distances[CELLS];
static uint32_t dungeon[W * H];
static int px(int k) { return ox + (k % STRIDE) * unit; }
static int py(int k) { return oy + (k / STRIDE) * unit; }
static int search(int from) {
    int q[CELLS], n = 0;
    for (int i = 0; i < CELLS; i++)
        distances[i] = -1;
    q[n++] = from;
    distances[from] = 0;
    for (int j = 0; j < n; j++)
        for (int d = 0; d < 4; d++) {
            int p = q[j] + dir4[d];
            if (open_tile[p] && distances[p] < 0) {
                distances[p] = distances[q[j]] + 1;
                q[n++] = p;
            }
        }
    return q[n - 1];
}
static void generate(void) {
    memset(open_tile, 0, sizeof open_tile);
    int stack[CELLS], n = 0;
    stack[n++] = start;
    open_tile[start] = 1;
    // Carve a connected tree, then open a few shortcuts between corridors.
    while (n) {
        int p = stack[n - 1], opts[4], count = 0;
        for (int d = 0; d < 4; d++) {
            int k = p + 2 * dir4[d];
            if (k > 0 && k / STRIDE < h - 1 && k % STRIDE > 0 && k % STRIDE < w - 1 &&
                !open_tile[k])
                opts[count++] = dir4[d];
        }
        if (!count) {
            n--;
            continue;
        }
        int step = opts[roll(count)];
        open_tile[p + step] = open_tile[p + 2 * step] = 1;
        stack[n++] = p + 2 * step;
    }
    int shortcuts = level + 1;
    for (int i = 0; i < 220 && shortcuts; i++) {
        int x = 1 + roll(w - 2), y = 1 + roll(h - 2), k = y * STRIDE + x;
        if (!open_tile[k] && (x + y) % 2) {
            open_tile[k] = 1;
            shortcuts--;
        }
    }
    key = search(start);
    search(key);
    exitway = start;
    for (int k = 0; k < CELLS; k++) {
        if (!open_tile[k] || k == key || k % STRIDE + k / STRIDE < 8)
            continue;
        if (exitway == start || distances[k] > distances[exitway])
            exitway = k;
    }
    memset(gems, 0, sizeof gems);
    gemcount = 0;
    for (int tries = 0; tries < 500 && gemcount < 2 + level; tries++) {
        int k = (1 + roll(h - 2)) * STRIDE + 1 + roll(w - 2);
        if (k != start && k != key && k != exitway && open_tile[k] && !gems[k]) {
            gems[k] = 1;
            gemcount++;
        }
    }
}
static void paint_maze(void) {
    field_sky(0x0b1535, 0x151139, 100);
    int r = unit / 2;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int k = j * STRIDE + i, x = px(k) - r, y = py(k) - r;
            unsigned n = hash32(k + level * 13);
            if (open_tile[k]) {
                rect(x, y, unit, unit, 0x10142e);
                rect(x + 1, y + 1, unit - 2, unit - 2, 0x141935);
                if (n % 2)
                    rect(x + 4, y + 6, 3, 2, 0x272d51);
                continue;
            }
            unsigned c = mix(0x343b75, 0x34678f, n % 165);
            if (level % 2 == 0)
                c = mix(c, 0x824197, 110);
            rounded(x, y, unit, unit, 4, 0x22284b);
            rounded(x, y, unit - 1, unit - 5, 4, c);
            rect(x + 3, y + 1, unit - 7, 2, mix(c, 0xa9d7fd, 99));
            rect(x + 4, y + unit - 4, unit - 8, 2, 0x292f5b);
            if (n % 4 == 0) {
                rect(x + 4, y + 6, 4, 3, mix(c, INK, 81));
                rect(x + 7, y + 9, 4, 2, mix(c, INK, 81));
            }
            if (n % 7 == 0) {
                rounded(x + r, y + unit - 8, 5, 8, 2, 0x258184);
                rounded(x + r - 5, y + unit - 9, 6, 5, 2, 0x35b68f);
            }
            if (n % 13 == 0) {
                rounded(x + r - 4, y + r - 4, 9, 10, 3, 0x302043);
                disk(x + r, y + r - 5, 5, 0xfd7560);
                disk(x + r, y + r - 6, 3, GOLD);
                star(x + r, y + r - 7, 2, PAPER);
            }
        }
    memcpy(dungeon, fb, sizeof fb);
}
static int choose(int k, int a, int sign) {
    for (int i = 0; i < 4; i++) {
        a = (a + sign + 4) % 4;
        if (open_tile[k + dir4[a]])
            return a;
    }
    return a;
}
static void start_level(void) {
    w = 11 + level * 2;
    h = 9 + 2 * ((level - 1) / 2);
    unit = 2 * clamp(230 / w, 1, 147 / h);
    ox = (W - w * unit) / 2 + unit / 2;
    oy = 187 - (h / 2) * unit;
    start = player = STRIDE + 1;
    generate();
    paint_maze();
    memset(visited, 0, sizeof visited);
    visited[player] = 1;
    moves = got = treasure = lockout = travel = 0;
    aim = choose(player, 3, 1);
}
static void steer(int turns, bool wheel) {
    if (!travel && (!wheel || !lockout)) {
        aim = choose(player, aim, turns > 0 ? 1 : -1);
        if (wheel)
            lockout = 14;
    }
}
static void special(void) {
    if (!travel) {
        travel = 1;
        moves++;
        lockout = 0;
    }
}
// Glide through bends. Stop at forks, treasures that change the goal, and dead ends.
static int continuation(int k, int heading) {
    int next = -1;
    for (int i = 0; i < 4; i++)
        if (i != (heading ^ 2) && open_tile[k + dir4[i]]) {
            if (next >= 0)
                return -1;
            next = i;
        }
    return next;
}
static void advance(void) {
    if (lockout)
        lockout--;
    if (!travel || ++travel <= 14)
        return;
    player += dir4[aim];
    visited[player] = 1;
    travel = 0;
    if (gems[player]) {
        treasure++;
        gems[player] = 0;
        earn(40);
        burst(px(player), py(player), ICE);
        shout(px(player), py(player), treasure == gemcount ? "Full set!" : "+40", ICE);
    }
    bool pause = false;
    if (player == key && !got) {
        got = 1;
        earn(100);
        burst(px(player), py(player), GOLD);
        shout(px(player), py(player), "Key found!", GOLD);
        pause = true;
    }
    if (player == exitway && got) {
        earn(150 + clamp(150 - 4 * moves, 0, 150) + (treasure == gemcount ? 250 : 0));
        finish();
        return;
    }
    int next = continuation(player, aim);
    if (next >= 0 && !pause) {
        aim = next;
        travel = 1;
        return;
    }
    if (!open_tile[player + dir4[aim]]) {
        int a = choose(player, aim, 1);
        if (a == (aim ^ 2))
            a = choose(player, aim, -1);
        aim = a;
    }
}
static void draw_game(void) {
    memcpy(fb, dungeon, sizeof fb);
    for (int k = 0; k < CELLS; k++) {
        if (visited[k])
            disk(px(k), py(k), 2, 0x6860a6);
        if (gems[k])
            jewel(px(k), py(k), 6, ICE);
    }
    int x = px(exitway), y = py(exitway);
    unsigned c = got ? TEAL : VIOLET;
    rounded(x - 10, y - 11, 21, 22, 6, c);
    rounded(x - 7, y - 8, 15, 20, 5, 0x322359);
    if (got) {
        for (int i = 0; i < 3; i++)
            rect(x - 5, y - 6 + (i * 5 + frames / 8) % 15, 11, 2, TEAL);
    } else {
        circle(x, y - 2, 4, GOLD);
        disk(x, y - 2, 2, HUD);
        rect(x - 5, y - 1, 11, 7, GOLD);
        rect(x, y + 1, 2, 3, HUD);
    }
    if (!got) {
        x = px(key);
        y = py(key);
        circle(x - 4, y - 4, 6, GOLD);
        disk(x - 4, y - 4, 3, HUD);
        for (int i = 0; i < 9; i++)
            rect(x + i - 1, y + i - 1, 4, 4, GOLD);
        rect(x + 2, y + 7, 4, 3, GOLD);
        star(x - 8, y - 7, 3, PAPER);
    }
    x = px(player);
    y = py(player);
    int a = px(player + dir4[aim]) - x, b = py(player + dir4[aim]) - y;
    if (!travel && mode != COMPLETE) {
        int k = player, d = aim;
        for (int i = 0; i < 8; i++) {
            int p = k + dir4[d];
            disk((px(k) + px(p)) / 2, (py(k) + py(p)) / 2, 1, 0x69bead);
            if (p == exitway || (p == key && !got))
                break;
            if (!gems[p])
                disk(px(p), py(p), 2, 0x69bead);
            d = continuation(p, d);
            if (d < 0)
                break;
            k = p;
        }
        int u = a / unit, v = b / unit;
        for (int j = -5; j <= 5; j++)
            rect(x + u * (16 - abs(j)) + v * j - 1, y + v * (16 - abs(j)) + u * j - 1, 3, 3, TEAL);
    }
    x += a * travel / 14;
    y += b * travel / 14;
    rounded(x - 9, y + 6, 19, 6, 3, 0x090d20);
    rect(x - 6, y + 5, 4, 5, 0xee7247);
    rect(x + 3, y + 5, 4, 5, 0xee7247);
    rounded(x - 9, y - 10, 19, 17, 6, 0xff784d);
    rounded(x - 8, y - 10, 17, 13, 5, 0xffbd5e);
    rounded(x - 7, y - 5, 15, 10, 4, 0x35223f);
    rect(x - 4, y - 2, 2, 4, PAPER);
    rect(x + 3, y - 2, 2, 4, PAPER);
    rect(x - 5, y - 9, 7, 2, 0xffebad);
    rect(x - 5, y + 5, 11, 2, got ? TEAL : PINK);
    char info[32];
    snprintf(info, sizeof info, "%s      %d/%d", got ? "Exit" : "Key", treasure, gemcount);
    hud(info, -1);
    jewel(418, 17, 6, ICE);
}
static bool rules_test(void) {
    for (int goal = 0; goal < 2; goal++) {
        int dest = goal ? exitway : key;
        search(dest);
        for (int steps = 0; steps < CELLS && player != dest; steps++) {
            if (distances[player] < 1)
                return false;
            for (int j = 0; j < 4 && distances[player + dir4[aim]] != distances[player] - 1; j++)
                steer(1, false);
            special();
            for (int j = 0; j < CELLS * 15 && travel; j++)
                advance();
            if (travel)
                return false;
        }
        if (player != dest)
            return false;
    }
    return got && (mode == CLEARED || mode == COMPLETE);
}
#include "arcade.inc"
