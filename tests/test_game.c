#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/game.c"

static unsigned char fb[160][240];
static int bad, fills;
void fw_clear(void) { memset(fb,0,sizeof fb); }
void fw_text(const char *s, short x, short y) { (void)s;(void)x;(void)y; }
void fw_char(unsigned short c, short x, short y) { (void)c;(void)x;(void)y; }
unsigned short fw_key(void) { return 0; }
unsigned short fw_poll(void) { return 0; }
void fw_fill(unsigned short c, short x, short y, short w, short h)
{
    int i,j; ++fills;
    if(x<0||y<0||w<=0||h<=0||x+w>240||y+h>160) { ++bad; return; }
    for(j=0;j<h;++j) for(i=0;i<w;++i) fb[y+j][x+i]=(unsigned char)c;
}

int main(void)
{
    static Game g; unsigned short key; int f,i,j,maxscore=0,deaths=0,diff=0;
    static unsigned char snap[160][240];
    dino_init(&g,1234); draw_start(&g);
    for(f=0; f<20000; ++f) {
        key=0;
        for(i=0;i<2;++i) {
            Obs *o=&g.obs[i];
            if(o->active && o->x>DX+10 && o->x < DX+30+g.speed*6) {
                if(o->type==OB_BIRD) key=KEY_DOWN; else key=KEY_UP;
            }
        }
        step(&g,key); draw(&g);
        if(g.score>maxscore) maxscore=g.score;
        if(g.state==ST_DEAD) { ++deaths; dino_init(&g,(unsigned short)(f+7)); draw_start(&g); }
        if(f%997==0) {
            memcpy(snap,fb,sizeof fb);
            fw_clear(); fillc(1,0,GY,SW,1);
            for(i=0;i<2;++i) if(g.obs[i].active) draw_obs(g.obs[i].x,g.obs[i].type,(unsigned char)((g.frame>>2)&1));
            draw_dino(&g);
            for(j=24;j<160;++j) for(i=0;i<240;++i) if(fb[j][i]!=snap[j][i]) ++diff;
            memcpy(fb,snap,sizeof fb);
        }
    }
    dino_init(&g,99); draw_start(&g);
    for(f=0; f<3000 && g.state==ST_RUN; ++f) { step(&g,0); draw(&g); }
    if(g.state!=ST_DEAD) { printf("Ohne Eingabe nie gestorben\n"); return 1; }
    printf("Ohne Eingabe tot nach %d Frames\n",f);
    printf("ungueltige Fills: %d, Fills gesamt: %d, Tode: %d, max Score: %d, Abweichungen Inkrementell/Voll: %d\n",bad,fills,deaths,maxscore,diff);
    return (bad||diff) ? 1 : 0;
}
