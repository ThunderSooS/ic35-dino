#include "game.h"
#include <string.h>

#define JUMP_V 1792   /* 7.0 px/Frame */
#define GRAV 154      /* 0.6 px/Frame^2 */
#define START_SPEED 1024
#define MAX_SPEED 2560
#define DINO_X 20
#define DINO_W 20
#define DINO_H 22
#define DUCK_W 28
#define DUCK_H 12

static const uint8_t ob_w[OB_TYPES] = { 8, 12, 16 };
static const uint8_t ob_h[OB_TYPES] = { 16, 22, 10 };

static uint16_t rnd(Game *g) {
    g->rng ^= g->rng << 7; g->rng ^= g->rng >> 9; g->rng ^= g->rng << 8;
    return g->rng;
}

void game_init(Game *g, uint16_t seed) {
    uint16_t hi = g->hiscore;
    memset(g, 0, sizeof *g);
    g->hiscore = hi;
    g->rng = seed ? seed : 0xACE1;
    g->on_ground = 1;
    g->speed = START_SPEED;
    g->gap = (int32_t)120 << 8;
}

static int16_t ob_bottom(const Obstacle *o) { return o->type == OB_BIRD ? 14 : 0; }

static void spawn(Game *g) {
    uint8_t i, t;
    for (i = 0; i < MAX_OBS; i++) if (!g->obs[i].active) break;
    if (i == MAX_OBS) return;
    t = rnd(g) % (g->score > 300 ? 3 : 2);
    g->obs[i].type = t; g->obs[i].x = SCREEN_W; g->obs[i].active = 1;
}

static uint8_t hit(const Game *g, const Obstacle *o) {
    int16_t dw = g->ducking ? DUCK_W : DINO_W, dh = g->ducking ? DUCK_H : DINO_H;
    int16_t dy = g->y >> 8, ob = ob_bottom(o);
    if (o->x + 2 >= DINO_X + dw - 2) return 0;
    if (o->x + ob_w[o->type] - 2 <= DINO_X + 2) return 0;
    if (dy + 2 >= ob + ob_h[o->type]) return 0;
    if (ob + 2 >= dy + dh) return 0;
    return 1;
}

void game_update(Game *g, uint8_t keys) {
    uint8_t i;
    g->frame++;
    if (g->state == ST_DEAD) {
        if (keys & KEY_JUMP) game_init(g, g->rng ^ g->frame);
        return;
    }
    g->ducking = (keys & KEY_DUCK) && g->on_ground;
    if ((keys & KEY_JUMP) && g->on_ground) { g->vy = JUMP_V; g->on_ground = 0; }
    if (!g->on_ground) {
        g->y += g->vy;
        g->vy -= (keys & KEY_DUCK) ? GRAV * 3 : GRAV;
        if (g->y <= 0) { g->y = 0; g->vy = 0; g->on_ground = 1; }
    }
    if (g->speed < MAX_SPEED) g->speed += 2;
    g->dist += g->speed;
    g->score = (uint16_t)(g->dist >> 11);
    g->gap -= g->speed;
    if (g->gap <= 0) {
        spawn(g);
        g->gap = ((int32_t)(90 + (g->speed >> 8) * 12 + rnd(g) % 90)) << 8;
    }
    for (i = 0; i < MAX_OBS; i++) {
        Obstacle *o = &g->obs[i];
        if (!o->active) continue;
        o->x -= g->speed >> 8;
        if (o->x < -20) o->active = 0;
        else if (hit(g, o)) {
            g->state = ST_DEAD;
            if (g->score > g->hiscore) g->hiscore = g->score;
        }
    }
}

static void px(uint8_t *fb, int x, int y) {
    if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H) return;
    fb[y * FB_STRIDE + (x >> 3)] |= 0x80 >> (x & 7);
}
static void rect(uint8_t *fb, int x, int y, int w, int h) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) px(fb, x + i, y + j);
}
static void clr(uint8_t *fb, int x, int y, int w, int h) {
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++)
        if (x + i >= 0 && y + j >= 0 && x + i < SCREEN_W && y + j < SCREEN_H)
            fb[(y + j) * FB_STRIDE + ((x + i) >> 3)] &= ~(0x80 >> ((x + i) & 7));
}

/* 3x5-Ziffern, je 5 Zeilen a 3 Bit */
static const uint8_t font[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
};
static void number(uint8_t *fb, int x, int y, uint16_t v) {
    int d, r, c;
    for (d = 4; d >= 0; d--, v /= 10)
        for (r = 0; r < 5; r++) for (c = 0; c < 3; c++)
            if (font[v % 10][r] & (4 >> c)) rect(fb, x + d * 8 + c * 2, y + r * 2, 2, 2);
}

void game_render(const Game *g, uint8_t *fb) {
    uint8_t i;
    int dh = g->ducking ? DUCK_H : DINO_H, dw = g->ducking ? DUCK_W : DINO_W;
    int top = GROUND_Y - (g->y >> 8) - dh;
    memset(fb, 0, FB_SIZE);
    rect(fb, 0, GROUND_Y, SCREEN_W, 1);
    for (i = 0; i < 12; i++) px(fb, (i * 23 + 240 - (g->dist >> 8) % 240) % 240, GROUND_Y + 3 + (i & 3));
    rect(fb, DINO_X, top, dw, dh);                 /* Platzhalter-Sprite */
    clr(fb, DINO_X + dw - 6, top + 3, 2, 2);       /* Auge */
    if (g->on_ground && !g->ducking && (g->frame & 4)) clr(fb, DINO_X + 4, top + dh - 5, 3, 5);
    for (i = 0; i < MAX_OBS; i++) {
        const Obstacle *o = &g->obs[i];
        if (o->active)
            rect(fb, o->x, GROUND_Y - ob_bottom(o) - ob_h[o->type], ob_w[o->type], ob_h[o->type]);
    }
    number(fb, SCREEN_W - 46, 6, g->score);
    if (g->hiscore) number(fb, SCREEN_W - 96, 6, g->hiscore);
    if (g->state == ST_DEAD) { rect(fb, 90, 60, 60, 2); rect(fb, 90, 80, 60, 2); }
}
