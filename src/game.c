/* IC35 Dino: Chrome-Dino-Spiel als eigenstaendige .APP (SDCC, Z80).
   Regeln fuer das Ziel: kein globaler RAM (Zustand liegt auf dem Stack),
   keine Multiplikation/Division mit Variablen, nur Firmware-Aufrufe fw_*. */
#ifdef __SDCC
#define CALL0 __sdcccall(0)
#else
#define CALL0
#endif
void fw_clear(void) CALL0;
void fw_text(const char *s, short x, short y) CALL0;
void fw_char(unsigned short ch, short x, short y) CALL0;
unsigned short fw_key(void) CALL0;
unsigned short fw_poll(void) CALL0;
void fw_fill(unsigned short color, short x, short y, short w, short h) CALL0;

/* Tastenwerte (am IC35 mit TEST001.APP gemessen, siehe ic35-viergewinnt) */
#define KEY_LEFT  0x0001
#define KEY_RIGHT 0x0002
#define KEY_UP    0x0003
#define KEY_DOWN  0x0004

/* Einstellbar: Geschwindigkeit pro Frame und Wartezeit am echten Geraet abstimmen */
#define DELAY_UNIT 2500   /* Schleifendurchlaeufe pro Tempo-Stufe */
#define TEMPO_DEFAULT 4   /* 1 = langsam ... 10 = schnell, im Titel mit Links/Rechts */
#define JUMP_V 112     /* 1/16 px pro Frame */
#define GRAV 10        /* 1/16 px pro Frame^2 */
#define FASTFALL 30
#define DUCK_FRAMES 10

#define SW 240
#define GY 140
#define DX 20
#define DINO_W 20
#define DINO_H 22
#define DUCK_W 28
#define DUCK_H 12
#define BIRD_LIFT 14

enum { ST_RUN, ST_DEAD };
enum { OB_CS, OB_CL, OB_BIRD };

static const unsigned char OBW[3] = { 8, 12, 16 };
static const unsigned char OBH[3] = { 16, 22, 10 };

typedef struct { short x; unsigned char type, active; } Obs;

typedef struct {
    unsigned char state, ground, duck, duck_t, frame;
    short y, vy, speed, gap;
    unsigned short score, hiscore, rng;
    Obs obs[2];
    /* was zuletzt gezeichnet wurde */
    short dy; unsigned char dduck, dleg, dvalid;
    short ox[2]; unsigned char ot[2], oa[2];
    unsigned short dscore;
} Game;

static unsigned short rnd(Game *g)
{
    g->rng ^= (unsigned short)(g->rng << 7);
    g->rng ^= (unsigned short)(g->rng >> 9);
    g->rng ^= (unsigned short)(g->rng << 8);
    return g->rng;
}

static void dino_init(Game *g, unsigned short seed)
{
    unsigned char i;
    unsigned short hi;
    hi = g->hiscore;
    g->state = ST_RUN; g->ground = 1; g->duck = 0; g->duck_t = 0; g->frame = 0;
    g->y = 0; g->vy = 0; g->speed = 2; g->gap = 120;
    g->score = 0; g->hiscore = hi; g->rng = seed ? seed : 0xACE1;
    for(i=0;i<2;++i) {
        g->obs[i].x = 0; g->obs[i].type = 0; g->obs[i].active = 0;
        g->ox[i] = 0; g->ot[i] = 0; g->oa[i] = 0;
    }
    g->dy = 0; g->dduck = 0; g->dleg = 0; g->dvalid = 0; g->dscore = 65535;
}

static short obs_bottom(unsigned char type) { return type==OB_BIRD ? BIRD_LIFT : 0; }

static void spawn(Game *g)
{
    unsigned char i, t;
    unsigned short r;
    Obs *o;
    for(i=0;i<2;++i) if(!g->obs[i].active) break;
    if(i==2) return;
    r = rnd(g);
    t = (unsigned char)((r>>4)&1);
    if(g->score>=100 && ((r>>8)&3)==0) t = OB_BIRD;
    o = &g->obs[i];
    o->type = t; o->x = SW; o->active = 1;
}

static unsigned char hit(const Game *g, const Obs *o)
{
    short dw, dh, dy, ob;
    dw = g->duck ? DUCK_W : DINO_W;
    dh = g->duck ? DUCK_H : DINO_H;
    dy = g->y >> 4;
    ob = obs_bottom(o->type);
    if(o->x + 2 >= DX + dw - 2) return 0;
    if(o->x + OBW[o->type] - 2 <= DX + 2) return 0;
    if(dy + 2 >= ob + OBH[o->type]) return 0;
    if(ob + 2 >= dy + dh) return 0;
    return 1;
}

static void step(Game *g, unsigned short key)
{
    unsigned char i;
    Obs *o;
    ++g->frame;
    if(key==KEY_UP||key==' '||key==13||key==10) {
        if(g->ground) { g->vy = JUMP_V; g->ground = 0; g->duck_t = 0; }
    }
    if(key==KEY_DOWN) {
        if(g->ground) g->duck_t = DUCK_FRAMES; else g->vy -= FASTFALL;
    }
    if(g->ground && g->duck_t) { g->duck = 1; --g->duck_t; } else g->duck = 0;
    if(!g->ground) {
        g->y += g->vy; g->vy -= GRAV;
        if(g->y <= 0) { g->y = 0; g->vy = 0; g->ground = 1; }
    }
    if((g->frame & 3) == 0) ++g->score;
    g->speed = 2 + (short)(g->score >> 7);
    if(g->speed > 5) g->speed = 5;
    g->gap -= g->speed;
    if(g->gap <= 0) {
        spawn(g);
        g->gap = 70 + (g->speed << 4) + (short)(rnd(g) & 63);
    }
    for(i=0;i<2;++i) {
        o = &g->obs[i];
        if(!o->active) continue;
        o->x -= g->speed;
        if(o->x < -20) o->active = 0;
        else if(hit(g, o)) {
            g->state = ST_DEAD;
            if(g->score > g->hiscore) g->hiscore = g->score;
        }
    }
}

/* ---------- Zeichnen ---------- */

static void fillc(unsigned short color, short x, short y, short w, short h)
{
    if(x < 0) { w += x; x = 0; }
    if(x + w > SW) w = SW - x;
    if(w <= 0 || h <= 0) return;
    fw_fill(color, x, y, w, h);
}

static void draw_dino(const Game *g)
{
    short t;
    if(g->duck) {
        t = GY - DUCK_H - (g->y >> 4);
        fillc(1, DX+2, t+3, 20, 7);
        fillc(1, DX+18, t, 10, 6);
        fillc(0, DX+23, t+1, 2, 2);
        fillc(1, DX, t+4, 3, 3);
        fillc(1, DX+4, t+10, 3, 2);
        if(g->frame & 4) fillc(1, DX+12, t+10, 3, 2);
    } else {
        t = GY - DINO_H - (g->y >> 4);
        fillc(1, DX+8, t, 12, 9);
        fillc(0, DX+15, t+2, 2, 2);
        fillc(1, DX+2, t+9, 13, 9);
        fillc(1, DX, t+10, 3, 4);
        fillc(1, DX+4, t+18, 3, 4);
        if(g->frame & 4) fillc(1, DX+10, t+18, 3, 4); else fillc(1, DX+10, t+18, 3, 2);
    }
}

static void erase_dino(const Game *g)
{
    short h;
    h = g->dduck ? DUCK_H : DINO_H;
    fillc(0, DX, GY - h - (g->dy >> 4), DUCK_W, h);
}

static void draw_obs(short x, unsigned char type, unsigned char flap)
{
    short t;
    t = GY - obs_bottom(type) - OBH[type];
    if(type==OB_CS) {
        fillc(1, x+2, t, 4, 16);
        fillc(1, x, t+4, 3, 6);
        fillc(1, x+5, t+6, 3, 6);
    } else if(type==OB_CL) {
        fillc(1, x+3, t, 6, 22);
        fillc(1, x, t+6, 4, 8);
        fillc(1, x+8, t+4, 4, 8);
    } else {
        fillc(1, x+3, t+3, 10, 5);
        fillc(1, x, t+4, 4, 3);
        if(flap) fillc(1, x+5, t, 6, 4); else fillc(1, x+5, t+6, 6, 4);
    }
}

static void erase_obs(short x, unsigned char type)
{
    fillc(0, x, GY - obs_bottom(type) - OBH[type], OBW[type], OBH[type]);
}

static void draw_score(const Game *g)
{
    static const unsigned short pw[4] = { 10000, 1000, 100, 10 };
    char b[6];
    unsigned short v;
    unsigned char i, d;
    v = g->score;
    for(i=0;i<4;++i) {
        d = 0;
        while(v >= pw[i]) { v -= pw[i]; ++d; }
        b[i] = (char)('0' + d);
    }
    b[4] = (char)('0' + (unsigned char)v);
    b[5] = 0;
    fillc(0, 184, 2, 54, 16);
    fw_text(b, 190, 4);
}

static void draw_hi(const Game *g)
{
    static const unsigned short pw[4] = { 10000, 1000, 100, 10 };
    char b[6];
    unsigned short v;
    unsigned char i, d;
    if(!g->hiscore) return;
    v = g->hiscore;
    for(i=0;i<4;++i) {
        d = 0;
        while(v >= pw[i]) { v -= pw[i]; ++d; }
        b[i] = (char)('0' + d);
    }
    b[4] = (char)('0' + (unsigned char)v);
    b[5] = 0;
    fw_text("HI", 100, 4);
    fw_text(b, 124, 4);
}

static void draw_start(Game *g)
{
    fw_clear();
    fillc(1, 0, GY, SW, 1);
    draw_hi(g);
    g->dscore = 65535;
}

/* Nur Geaendertes neu zeichnen */
static void draw(Game *g)
{
    unsigned char i, dirty, leg;
    short xo, xn;
    leg = (unsigned char)((g->frame >> 2) & 1);
    dirty = !g->dvalid || g->dy != g->y || g->dduck != g->duck || g->dleg != leg;
    for(i=0;i<2;++i) {
        xo = g->ox[i]; xn = g->obs[i].x;
        if(g->oa[i] && xo < DX + DUCK_W + 8 && xo + 16 > DX) dirty = 1;
        if(g->obs[i].active && xn < DX + DUCK_W + 8 && xn + 16 > DX) dirty = 1;
    }
    if(dirty && g->dvalid) erase_dino(g);
    for(i=0;i<2;++i) {
        if(g->oa[i]) erase_obs(g->ox[i], g->ot[i]);
    }
    for(i=0;i<2;++i) {
        if(g->obs[i].active) draw_obs(g->obs[i].x, g->obs[i].type, (unsigned char)((g->frame >> 2) & 1));
        g->oa[i] = g->obs[i].active; g->ox[i] = g->obs[i].x; g->ot[i] = g->obs[i].type;
    }
    if(dirty) {
        draw_dino(g);
        g->dy = g->y; g->dduck = g->duck; g->dleg = leg; g->dvalid = 1;
    }
    if(g->dscore != g->score) { draw_score(g); g->dscore = g->score; }
}

static void delay(unsigned char tempo)
{
    volatile unsigned short i;
    unsigned char n;
    for(n=(unsigned char)(11 - tempo); n; --n)
        for(i=0;i<DELAY_UNIT;++i) { }
}

static void draw_tempo(unsigned char tempo)
{
    char b[3];
    b[0] = (char)(tempo >= 10 ? '1' : ' ');
    b[1] = (char)('0' + (tempo >= 10 ? 0 : tempo));
    b[2] = 0;
    fw_fill(0, 120, 142, 30, 16);
    fw_text(b, 124, 144);
}

static unsigned char tempo_key(unsigned char tempo, unsigned short key)
{
    if(key==KEY_RIGHT && tempo<10) ++tempo;
    if(key==KEY_LEFT && tempo>1) --tempo;
    return tempo;
}

#ifndef DINO_TEST
void game_main(void)
{
    Game g;
    unsigned short key, seed;
    unsigned char tempo;
    g.hiscore = 0;
    tempo = TEMPO_DEFAULT;
    fw_clear();
    fw_text("IC35 Dino", 80, 40);
    fw_text("Hoch/Leer: Sprung", 40, 70);
    fw_text("Runter: Ducken", 40, 90);
    fw_text("Enter: Start  Q: Ende", 20, 110);
    fw_text("Links/Rechts: Tempo", 30, 126);
    fw_text("Tempo", 60, 144);
    draw_tempo(tempo);
    seed = 1;
    for(;;) {
        key = fw_poll();
        ++seed;
        if(key==KEY_LEFT||key==KEY_RIGHT) { tempo = tempo_key(tempo, key); draw_tempo(tempo); }
        if(key=='q'||key=='Q') return;
        if(key==13||key==10||key==' '||key==KEY_UP) break;
    }
    for(;;) {
        dino_init(&g, seed);
        draw_start(&g);
        while(g.state == ST_RUN) {
            key = fw_poll();
            if(key=='q'||key=='Q') return;
            tempo = tempo_key(tempo, key);
            step(&g, key);
            draw(&g);
            delay(tempo);
        }
        draw(&g);
        fw_text("GAME OVER", 85, 50);
        fw_text("Enter: neu  Q: Ende", 50, 70);
        for(;;) {
            key = fw_key();
            if(key=='q'||key=='Q') return;
            if(key==13||key==10||key==' '||key==KEY_UP) break;
        }
        seed += g.frame;
    }
}
#endif
