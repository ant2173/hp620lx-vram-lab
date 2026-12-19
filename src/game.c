#include "game.h"
/* Original game: clockwork surveyor, collecting power cells in a ruined aqueduct. */
u8 canvas[GW*GH] __attribute__((aligned(4)));
static u8 scenery[GW*GH] __attribute__((aligned(4)));
typedef struct {short x,y,w,h;} Rect;
typedef struct {short x,y;} Cell;
typedef struct {Rect blocks[9]; Cell cells[3];} Level;
static const Level levels[]={
 {{{0,104,75,16},{98,104,67,16},{188,104,132,16},{43,81,39,6},{112,71,38,6},{170,58,39,6},{233,79,45,6},{0,0,0,0},{0,0,0,0}},{{62,72},{131,62},{190,49}}},
 {{{0,104,58,16},{80,104,57,16},{164,104,50,16},{238,104,82,16},{36,82,35,6},{88,65,41,6},{146,49,42,6},{206,67,39,6},{260,83,40,6}},{{108,56},{167,40},{226,58}}},
 {{{0,104,67,16},{92,104,56,16},{176,104,55,16},{253,104,67,16},{36,79,43,6},{100,61,38,6},{156,44,40,6},{213,58,39,6},{265,77,39,6}},{{119,52},{176,35},{285,68}}}
};
static int stage,x,y,vx,vy,ground,face,got,prev,won,tick,deaths;
static const u8 ink=0x04, stone=0x49, light=0x6d, gold=0xf0, aqua=0x1f, dark=0x29;
static void rect(int x0,int y0,int w,int h,u8 c){
 int x1=x0+w,y1=y0+h;
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>GW)x1=GW;if(y1>GH)y1=GH;
 if(x1<=x0||y1<=y0)return;
 for(int y=y0;y<y1;y++){u8 *p=canvas+y*GW+x0;for(int x=x0;x<x1;x++)*p++=c;}
}
static void copy(u8 *d,const u8 *s){u32 *a=(u32*)d;const u32*b=(const u32*)s;for(int i=0;i<GW*GH/4;i++)a[i]=b[i];}
static const char alphabet[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:!-";
static const u8 glyph[][5]={
 {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,2,2,2},{7,5,7,5,7},{7,5,7,1,7},
 {2,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},{7,4,6,4,7},{7,4,6,4,4},{7,4,5,5,7},{5,5,7,5,5},{7,2,2,2,7},{1,1,1,5,7},{5,5,6,5,5},{4,4,4,4,7},{5,7,7,5,5},{5,7,7,7,5},{7,5,5,5,7},{7,5,7,4,4},{7,5,5,7,1},{6,5,6,5,5},{7,4,7,1,7},{7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},{5,5,2,2,2},{7,1,2,4,7},{0,2,0,2,0},{2,2,2,0,2},{0,0,7,0,0}};
static void text(int x,int y,const char *s,u8 c,int sz){while(*s){int k=0;while(alphabet[k]&&alphabet[k]!=*s)k++;if(alphabet[k])for(int j=0;j<5;j++)for(int i=0;i<3;i++)if(glyph[k][j]&(4>>i))rect(x+i*sz,y+j*sz,sz,sz,c);x+=4*sz;s++;}}
static void digits(int X,int Y,int n){char s[3];s[0]='0'+(n/10)%10;s[1]='0'+n%10;s[2]=0;text(X,Y,s,0xff,1);}
static void block(Rect r){if(!r.w)return;rect(r.x,r.y,r.w,r.h,stone);rect(r.x,r.y,r.w,2,light);rect(r.x,r.y+2,r.w,1,0x92);for(int i=8;i<r.w;i+=12)rect(r.x+i,r.y+3,1,r.h-3,dark);}
static void background(void){
 for(int i=0;i<GH;i++)rect(0,i,GW,1,(i<25?0x25:i<65?0x29:0x2d));
 rect(253,17,15,15,0xd5);rect(250,20,21,9,0xd5);rect(255,14,11,21,0xd5);
 for(int i=0;i<8;i++){int p=i*47-10;rect(p,26,9,80,0x24);rect(p-3,26,15,3,0x49);rect(p-3,89,15,3,0x49);rect(p+9,28,2,76,0x29);}
 rect(0,98,GW,22,0x09);rect(0,113,GW,7,0x0d);
 for(int i=0;i<9;i++)block(levels[stage].blocks[i]);
 rect(302,83,14,21,0x25);rect(300,81,18,4,light);rect(302,85,2,19,light);rect(314,85,2,19,light);
 rect(0,0,GW,12,ink);
 text(5,3,"AQUEDUCT",0xff,1);text(80,3,"ZONE",0xb6,1);
 text(170,3,"CELLS",0xff,1);text(238,3,"FALLS",0xb6,1);
 copy(scenery,canvas);
}
static void spawn(void){x=12*16;y=92*16;vx=0;vy=0;ground=1;face=1;got=0;}
static void start(int n){stage=n;spawn();background();}
void game_init(void){prev=0;won=0;tick=0;deaths=0;start(0);}
static int overlap(int a,int b,int c,int d){return a<d&&b>c;}
void game_tick(unsigned keys){
 if((keys&RESET)&&!(prev&RESET)){game_init();prev=keys;return;}
 if(won){prev=keys;return;}
 tick++;if(keys&LEFT){vx=-32;face=-1;}else if(keys&RIGHT){vx=32;face=1;}else vx=0;
 if((keys&JUMP)&&!(prev&JUMP)&&ground){vy=-90;ground=0;}
 x+=vx;if(x<0)x=0;if(x>308*16)x=308*16;
 int oldfoot=y+12*16;vy+=6;if(vy>100)vy=100;y+=vy;ground=0;
 if(vy>=0)for(int i=0;i<9;i++){Rect r=levels[stage].blocks[i];if(r.w&&overlap(x,x+11*16,r.x*16,(r.x+r.w)*16)&&oldfoot<=r.y*16&&y+12*16>=r.y*16){y=(r.y-12)*16;vy=0;ground=1;break;}}
 if(y>126*16){deaths++;spawn();prev=keys;return;}
 for(int i=0;i<3;i++){Cell c=levels[stage].cells[i];if(overlap(x,x+11*16,(c.x-4)*16,(c.x+4)*16)&&overlap(y,y+12*16,(c.y-4)*16,(c.y+5)*16))got|=1<<i;}
 if(got==7&&x>=298*16&&y>=85*16&&y<=104*16){if(stage==2)won=1;else start(stage+1);}
 prev=keys;
}
void game_draw(void){
 copy(canvas,scenery);digits(105,3,stage+1);digits(207,3,(got&1)+((got>>1)&1)+((got>>2)&1));digits(265,3,deaths<99?deaths:99);
 if(got==7){rect(305,85,9,19,0x16);rect(308,86,3,16,aqua);}
 for(int i=0;i<3;i++)if(!(got&(1<<i))){Cell c=levels[stage].cells[i];int z=((tick>>3)&1);rect(c.x-2,c.y-4+z,4,7,gold);rect(c.x-3,c.y-2+z,6,3,gold);rect(c.x-1,c.y-3+z,2,2,0xff);}
 int a=x>>4,b=y>>4,s=(tick>>2)&1;
 rect(a+2,b,7,4,light);rect(a+(face>0?6:2),b+1,3,2,aqua);
 rect(a+1,b+4,9,5,0xa9);rect(a+3,b+5,4,3,gold);rect(a,b+4,2,4,dark);rect(a+9,b+4,2,4,dark);
 rect(a+2,b+9,3,3,light);rect(a+6,b+9,3,3,light);if(vx&&ground)rect(a+2+4*s,b+11,4,1,0xe7);
 if(won){rect(77,42,166,35,ink);rect(78,43,164,1,gold);text(92,50,"SURVEY COMPLETE",aqua,2);text(103,67,"R TO RESTART",0xff,1);}
}
#ifdef HOST_TEST
int game_test(void){
 game_init();game_draw();if(canvas[0]!=ink||stage||got)return 1;
 int a=x;game_tick(RIGHT);if(x<=a)return 2;
 game_tick(JUMP|RIGHT);if(vy>=0||ground)return 3;
 for(int i=0;i<10;i++)game_tick(RIGHT);
 for(int n=0;n<3;n++){start(n);for(int i=0;i<3;i++){Cell c=levels[n].cells[i];x=(c.x-5)*16;y=(c.y-6)*16;vy=0;game_tick(0);}if(got!=7)return 4;x=299*16;y=92*16;game_tick(0);if(n<2&&stage!=n+1)return 5;}
 if(!won)return 6;game_tick(RESET);if(won||stage||got)return 7;
 y=130*16;game_tick(0);if(deaths!=1)return 8;
 return 0;
}
#endif
