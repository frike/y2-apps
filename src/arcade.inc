// Included after each game's rules so the compiler can inline the tick path.
static void stage(void) {
    clear_keys();
    memset(sparks, 0, sizeof sparks);
    frames = cursor = feedback_ticks = 0;
    seed = hash32(9149 * level + run * 197u);
    start_level();
}
void app_init(void) {
    points = checkpoint = best = run = 0;
    level = 1;
    mode = READY;
    stage();
}
static void start_or_resume(void) {
    if (mode == CLEARED) {
        level++;
        checkpoint = points;
        stage();
    } else if (mode == FAILED) {
        points = checkpoint;
        stage();
    } else if (mode == COMPLETE) {
        run++;
        level = 1;
        points = checkpoint = 0;
        stage();
    }
    mode = PLAYING;
}
void app_event(Event e) {
    if ((e.key == BACK && e.x) || (e.key == TAP && e.y >= 339 && e.x >= 366)) {
        close_requested = 1;
        return;
    }
    if (e.key == BLUR || (e.key == PLAY_KEY && e.x)) {
        if (mode == PLAYING) {
            mode = PAUSED;
            clear_keys();
        } else if (e.key == PLAY_KEY)
            start_or_resume();
        return;
    }
    if (e.key == SELECT || e.key == TAP) {
        if (e.key == SELECT && !e.x) {
            held = 0;
            return;
        }
        if (mode != PLAYING)
            start_or_resume();
        else {
            held = (e.key == SELECT);
            special();
        }
        return;
    }
    if (mode != PLAYING)
        return;
    if (e.key == PREV)
        left = e.x;
    if (e.key == NEXT)
        right = e.x;
    if (e.key == TURN && e.x)
        steer(clamp(e.x, -8, 8), true);
    if ((e.key == PREV || e.key == NEXT) && e.x)
        steer(e.key == PREV ? -1 : 1, false);
}
bool app_animating(void) {
    if (mode != PLAYING)
        return false;
#ifdef TURN_BASED
    // Stop presenting duplicate frames while the player studies the next fork.
    if (!travel && !lockout && !feedback_ticks)
        return false;
#endif
    return true;
}
void app_step(void) {
    if (mode != PLAYING)
        return;
    frames++;
    if (feedback_ticks)
        feedback_ticks--;
    for (int i = 0; i < 48; i++) {
        Glint *p = &sparks[i];
        if (p->ttl) {
            p->x += p->dx;
            p->y += p->dy++;
            p->ttl--;
        }
    }
    advance();
}
static void footer(int x, const char *key, const char *verb) {
    int a = label(x, 355, SMALL, key, 0xbec9eb);
    label(a + 7, 355, SMALL, verb, PAPER);
}
uint32_t *app_pixels(void) {
    draw_game();
    for (int i = 0; i < 48; i++) {
        Glint p = sparks[i];
        if (p.ttl && p.y > 37 * 32 && p.y < 336 * 32)
            star(p.x / 32, p.y / 32, p.ttl > 25 ? 1 : 0, p.color);
    }
    if (mode == PLAYING && feedback_ticks) {
        int span = measure(SMALL, feedback) + 16, y = fy - (84 - feedback_ticks) / 6;
        box(fx - span / 2, y - 14, span, 21, 6, HUD);
        middle(fx, y + 2, SMALL, feedback, tint);
    }
    if (mode == READY) {
        int w = measure(BODY, mission) + 40;
        box((480 - w) / 2, 287, w, 37, 12, 0x3c4778);
        box((480 - w) / 2 + 1, 288, w - 2, 35, 11, HUD);
        middle(240, 312, BODY, mission, PAPER);
    } else if (mode != PLAYING) {
        for (int i = 35 * 480; i < 339 * 480; i++)
            fb[i] = rgb(mix(rgb(fb[i]), HUD, 124));
        box(70, 102, 340, 160, 20, 0x495680);
        box(72, 104, 336, 156, 18, 0x151d3a);
        const char *title = mode == PAUSED     ? "Paused"
                            : mode == FAILED   ? reason
                            : mode == COMPLETE ? "All clear!"
                                               : "Level clear!";
        char buf[64];
        snprintf(buf, sizeof buf, "%s    /    %d of %d", app_title, level, LEVELS);
        middle(240, 135, SMALL, buf, MUTED);
        middle(240, 178, LARGE, title, mode == FAILED ? 0xff8e99 : mode == PAUSED ? PAPER : TEAL);
        snprintf(buf, sizeof buf, "Score %d     Best %d", points, best);
        middle(240, 207, BODY, buf, GOLD);
        middle(240, 239, SMALL,
               mode == PAUSED     ? mission
               : mode == FAILED   ? "Try this level again"
               : mode == COMPLETE ? "Play a fresh run"
                                  : "Keep your score and continue",
               PAPER);
    }
    rect(0, 338, W, 22, HUD);
    rect(0, 338, W, 1, 0x3e4264);
#if defined(__APPLE__) || defined(Y2_DESKTOP)
    const char *wheel = "Arrows", *center = "Enter", *back = "Esc", *pause = "Space";
#else
    const char *wheel = "Wheel", *center = "Center", *back = "Back", *pause = "Play";
#endif
    footer(12, wheel, steer_hint);
    const char *action = mode == READY      ? "Start"
                         : mode == PAUSED   ? "Resume"
                         : mode == CLEARED  ? "Next"
                         : mode == FAILED   ? "Retry"
                         : mode == COMPLETE ? "Replay"
                                            : action_hint;
    footer(160, center, action);
    if (mode == PLAYING)
        footer(345, pause, "Pause");
    else
#ifdef Y2_DESKTOP
        footer(385, back, "Quit");
#else
        footer(385, back, "Apps");
#endif
    return fb;
}
int app_test(void) {
    app_init();
    if (app_animating() || !app_pixels())
        return 1;
    app_event((Event){SELECT, 1, 0});
    for (int i = 0; i < 96; i++)
        app_step();
    if (mode != PLAYING || !app_pixels())
        return 1;
    app_event((Event){BLUR, 0, 0});
    app_step();
    if (frames != 96 || mode != PAUSED)
        return 1;
    app_event((Event){PLAY_KEY, 1, 0});
    if (mode != PLAYING || !rules_test())
        return 1;
    app_event((Event){BACK, 1, 0});
    printf("%s: rules, input, pause and exit OK\n", app_title);
    return !close_requested;
}
