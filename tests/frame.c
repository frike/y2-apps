#include "platform.h"
int main(int argc, char **argv) {
    if (argc == 1)
        return app_test();
    app_init();
    int n = atoi(argv[1]);
    if (n >= 0)
        app_event((Event){SELECT, 1, 0});
    for (int i = 0; i < n; i++)
        app_step();
    printf("P6\n%d %d\n255\n", W, H);
    uint32_t *p = app_pixels();
    for (int i = 0; i < W * H; i++)
        fwrite(p + i, 1, 3, stdout);
}
