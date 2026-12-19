/* Compile separately; use actual physics and search finite reachable states. */
#include <stdio.h>
#include <stdlib.h>
#include "game.c"
typedef struct {short x,y,vy;unsigned char ground,got,jump; int depth;} Node;
#define CAP 2000000
#define HASH (1u<<22)
static Node q[CAP];static unsigned h[HASH];
static unsigned hash(Node a){unsigned v=(unsigned)a.x*7919u^(unsigned)a.y*12799u^(unsigned)a.vy*88967u^(unsigned)a.got*321491u^(unsigned)a.ground*333667u^(unsigned)a.jump*159733u;return (v^(v>>16))&(HASH-1);}
static int same(Node a,Node b){return a.x==b.x&&a.y==b.y&&a.vy==b.vy&&a.ground==b.ground&&a.got==b.got&&a.jump==b.jump;}
static Node current(int d){Node n={(short)x,(short)y,(short)vy,(unsigned char)ground,(unsigned char)got,(unsigned char)((prev&JUMP)!=0),d};return n;}
static int solve(int s){
 for(unsigned i=0;i<HASH;i++)h[i]=0;game_init();start(s);q[0]=current(0);h[hash(q[0])]=1;unsigned tail=1;
 for(unsigned head=0;head<tail;head++){
  Node a=q[head];if(a.depth>=500)continue;
  for(unsigned i=0;i<6;i++){
   stage=s;won=0;deaths=0;x=a.x;y=a.y;vy=a.vy;ground=a.ground;got=a.got;prev=a.jump?JUMP:0;
   unsigned k=(i%3==1?LEFT:i%3==2?RIGHT:0)|(i>=3?JUMP:0);game_tick(k);
   if(won||stage!=s){printf("Zone %d: reachable in %d ticks, explored %u states\n",s+1,a.depth+1,tail);return 1;}
   if(deaths)continue;Node b=current(a.depth+1);unsigned j=hash(b);
   while(h[j]&&!same(q[h[j]-1],b))j=(j+1)&(HASH-1);
   if(!h[j]){if(tail==CAP)return 0;h[j]=tail+1;q[tail++]=b;}
  }
 }
 return 0;
}
int main(void){for(int i=0;i<3;i++)if(!solve(i)){printf("Zone %d not solved\n",i+1);return 1;}return 0;}
