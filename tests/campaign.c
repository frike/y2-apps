// Run real levels with simulated controls. Fail on any unfinishable course.
#include <assert.h>
#if defined(MAZE)
#include "../apps/maze/app.c"
static void solve(void) {
    assert(search(start) != start && distances[key] > 0 && distances[exitway] > 0);
    for (int k = 0; k < CELLS; k++)
        assert(!open_tile[k] || distances[k] >= 0);
    assert(rules_test());
}
#elif defined(DOWNHILL)
#include "../apps/downhill/app.c"
static void solve(void) {
    for (int i = 0; i < 8000 && mode == PLAYING; i++) {
        int d = gates[passed] - target;
        if (abs(d) > 13)
            steer(d > 0 ? 1 : -1, true);
        int z = passed * GAP - dist / 120 - GAP / 2;
        if (logs[passed] && z >= 45 && z <= 85)
            special();
        app_step();
        if (run == 0 && i % 10 == 0)
            app_pixels();
    }
    assert(hits == total && lives == 3);
}
#elif defined(COURIER)
#include "../apps/courier/app.c"
static void solve(void) {
    // Look ahead for crossing traffic. Leave the ring to let it pass.
    for (int i = 0; i < 16000 && mode == PLAYING; i++) {
        int d = delta(cargo ? dock : parcel, angle);
        int want = cargo ? !pickup : pickup;
        int next = delta(cargo ? dock : parcel, target);
        if (abs(next) > 28)
            steer(next > 0 ? 1 : -1, true);
        if (!grace)
            for (int j = 0; j < rocks; j++) {
                Rock r = hazards[j];
                if (r.lane == want &&
                    abs(delta(r.angle + 10 * r.step, angle + clamp(d, -80, 80))) < 100) {
                    want ^= 1;
                    break;
                }
            }
        if (lane != want)
            special();
        app_step();
        if (run == 0 && i % 10 == 0)
            app_pixels();
    }
    assert(packages == goal || mode == FAILED);
}
#else
#include "../apps/snake/app.c"
static Pt step_to(Pt p, int d) {
    return (Pt){(p.x + dx[d] + COLS) % COLS, (p.y + dy[d] + ROWS) % ROWS};
}
static int path(void) {
    int dist[ROWS][COLS];
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            dist[i][j] = 9999;
    Pt q[ROWS * COLS];
    int n = 0;
    q[n++] = fruit;
    dist[fruit.y][fruit.x] = 0;
    for (int j = 0; j < n; j++)
        for (int d = 0; d < 4; d++) {
            Pt k = step_to(q[j], d);
            if (rock(k.x, k.y) || occupied(k, length - 1) || dist[k.y][k.x] < 9999)
                continue;
            dist[k.y][k.x] = dist[q[j].y][q[j].x] + 1;
            q[n++] = k;
        }
    int value = 10001, turn = 0;
    for (int i = -1; i <= 1; i++) {
        Pt k = step_to(body[0], (dir + i + 4) % 4);
        if (rock(k.x, k.y) || occupied(k, length - 1))
            continue;
        if (dist[k.y][k.x] < value) {
            value = dist[k.y][k.x];
            turn = i;
        }
    }
    return turn;
}
static void solve(void) {
    for (int i = 0; i < length; i++)
        assert(!rock(body[i].x, body[i].y));
    for (int j = 0; j < 600 && mode == PLAYING; j++) {
        int turn = path();
        if (turn)
            steer(turn, false);
        for (int i = interval; i > 0; i--)
            app_step();
        if (run == 0)
            app_pixels();
    }
}
#endif
int main(void) {
    app_init();
    int attempts = 0, wins = 0;
    for (int r = 0; r < 100; r++) {
        run = r;
        level = 1;
        points = checkpoint = 0;
        mode = PLAYING;
        stage();
        while (1) {
            attempts++;
            solve();
            if (mode == FAILED)
                break;
            assert(mode == CLEARED || mode == COMPLETE);
            wins++;
            int was = level;
            app_event((Event){SELECT, 1, 0});
            assert(mode == PLAYING && level == was % LEVELS + 1);
            if (was == LEVELS)
                break;
        }
    }
    printf("%s: %d / %d simulated levels cleared\n", app_title, wins, attempts);
    assert(wins > attempts * 95 / 100);
}
