#ifndef GAME_H
#define GAME_H
#define GW 320
#define GH 120
#define LEFT 1
#define RIGHT 2
#define JUMP 4
#define RESET 8
typedef unsigned char u8;
typedef unsigned int u32;
void game_init(void);
void game_tick(unsigned keys);
void game_draw(void);
extern u8 canvas[GW*GH];
#ifdef HOST_TEST
int game_test(void);
#endif
#endif
