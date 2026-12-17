#include <stdio.h>
#include <string.h>
#include "../src/game.h"

/* Testlauf am PC: einfacher Bot spielt, ASCII-Ausgabe.
   Bauen: gcc -Wall -o sim pc/sim.c src/game.c && ./sim */
static void dump(const uint8_t *fb) {
    int x, y, i, j;
    for (y = 0; y < SCREEN_H; y += 4) {
        for (x = 0; x < SCREEN_W; x += 2) {
            int on = 0;
            for (j = 0; j < 4; j++) for (i = 0; i < 2; i++)
                if (fb[(y + j) * FB_STRIDE + ((x + i) >> 3)] & (0x80 >> ((x + i) & 7))) on = 1;
            putchar(on ? '#' : ' ');
        }
        putchar('\n');
    }
}

int main(void) {
    static Game g; static uint8_t fb[FB_SIZE];
    int f, i;
    game_init(&g, 1234);
    for (f = 0; f < 900; f++) {
        uint8_t k = 0;
        for (i = 0; i < MAX_OBS; i++) {
            const Obstacle *o = &g.obs[i];
            if (o->active && o->x > 20 && o->x < 20 + 40 + (g.speed >> 6))
                k = KEY_JUMP;
        }
        game_update(&g, k);
        if (g.state == ST_DEAD && f > 5) break;
    }
    game_render(&g, fb);
    dump(fb);
    printf("Frame %d, Score %u, %s\n", f, g.score, g.state == ST_DEAD ? "tot" : "lebt");
    return 0;
}
