#ifndef GAME_H
#define GAME_H
/* Portabler Spielkern: nur Integer, kein malloc, 1-Bit-Framebuffer.
   Positionen in Pixeln, Geschwindigkeiten in 8.8-Festkomma. */
#include <stdint.h>

#define SCREEN_W 240
#define SCREEN_H 160
#define FB_STRIDE (SCREEN_W / 8)
#define FB_SIZE (FB_STRIDE * SCREEN_H)
#define GROUND_Y 140
#define MAX_OBS 3

#define KEY_JUMP 1
#define KEY_DUCK 2

enum { ST_RUNNING, ST_DEAD };
enum { OB_CACTUS_S, OB_CACTUS_L, OB_BIRD, OB_TYPES };

typedef struct { int16_t x; uint8_t type; uint8_t active; } Obstacle;

typedef struct {
    uint8_t state;
    int16_t y, vy;          /* Hoehe ueber Boden, 8.8 */
    uint8_t ducking, on_ground;
    int16_t speed;          /* px/Frame, 8.8 */
    int32_t gap;            /* Restweg bis zum naechsten Hindernis, 8.8 */
    uint32_t dist;          /* zurueckgelegte Strecke, 8.8 */
    uint16_t score, hiscore;
    uint16_t rng;
    uint8_t frame;
    Obstacle obs[MAX_OBS];
} Game;

void game_init(Game *g, uint16_t seed);
void game_update(Game *g, uint8_t keys);   /* ein Frame */
void game_render(const Game *g, uint8_t *fb); /* fb: FB_SIZE Bytes, Bit 7 = links */

#endif
