#include "game.h"
#include "hp2d.h"
typedef void *H;typedef unsigned short W;typedef unsigned long D;typedef int B;
#define S(x) ((const W*)L##x)
extern int MessageBoxW(H,const W*,const W*,unsigned);
extern void ExitThread(D) __attribute__((noreturn));
extern H GetDC(H),CreateCompatibleDC(H),CreateDIBSection(H,const void*,unsigned,void**,H,D),SelectObject(H,H);
extern B DeleteObject(H),DeleteDC(H),BitBlt(H,int,int,int,int,H,int,int,D);
extern int ReleaseDC(H,H),GetDeviceCaps(H,int),ClientToScreen(H,void*);
extern short GetAsyncKeyState(int);extern D GetTickCount(void);extern void Sleep(D);
extern unsigned short RegisterClassW(const void*);
extern H CreateWindowExW(D,const W*,const W*,D,int,int,int,int,H,H,H,void*);
extern B ShowWindow(H,int),UpdateWindow(H),DestroyWindow(H),PeekMessageW(void*,H,unsigned,unsigned,unsigned),TranslateMessage(const void*);
extern long DispatchMessageW(const void*),DefWindowProcW(H,unsigned,D,long);
extern H GetForegroundWindow(void);
typedef struct {unsigned style;long(*proc)(H,unsigned,D,long);int cls,extra;H inst,icon,cursor,bg;const W*menu,*name;} WC;
typedef struct {H hwnd;unsigned msg;D wp;long lp;D time;long x,y;} MSG;
typedef struct {D size;long w,h;unsigned short planes,bpp;D compression,image;long xp,yp;D used,important;D color[256];} BMI;
static BMI bmi;static H win,screen,memdc,dib,oldbmp;static u8 *pixels;static int quit,direct,paused,g_old,p_old;static u8 map[256];
static u32 pair[256];
static long wndproc(H h,unsigned m,D w,long l){if(m==0x10||m==2){quit=1;return 0;}return DefWindowProcW(h,m,w,l);}
static int key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static void pump(void){MSG m;while(PeekMessageW(&m,0,0,0,1)){if(m.msg==0x12)quit=1;TranslateMessage(&m);DispatchMessageW(&m);}}
static void fail(const W *s){MessageBoxW(0,s,S("Aqueduct"),0);ExitThread(1);}
static int origin(void){long xy[2]={0,0};return GetForegroundWindow()==win&&ClientToScreen(win,xy)&&xy[0]==0&&xy[1]==0;}
static int idle(void){for(unsigned n=0;n<200000;n++)if(!(LCDREG(GRCFGR)&16))return 1;return 0;}
/* Bus access deliberately opt-in. Confirm layout, GDI-to-VRAM index map, and focus. */
static int calibrate(void){
 if(!origin()||GetDeviceCaps(screen,12)!=8)return 0;
 int old=SetKMode(1),ok=hp_layout()&&idle();SetKMode(old);if(!ok)return 0;
 for(unsigned pass=0;pass<2;pass++){
  if(!origin())return 0;
  for(unsigned i=0;i<256;i++)pixels[(239-i/16)*640+i%16]=(u8)(pass?255-i:i);
  if(!BitBlt(screen,0,0,16,16,memdc,0,0,0xcc0020)||!origin())return 0;
  old=SetKMode(1);if(!hp_layout()||!idle()){SetKMode(old);return 0;}
  unsigned bad=0;for(unsigned i=0;i<256;i++){u8 v=VRAM[(i/16)*640+i%16];if(!pass)map[i]=v;else if(v!=map[255-i])bad++;}
  SetKMode(old);if(bad)return 0;
 }
 unsigned diff=0;for(unsigned i=1;i<256;i++)diff|=map[i]^map[0];return diff!=0;
}
static void table(int raw){for(unsigned i=0;i<256;i++){u32 v=raw?map[i]:i;pair[i]=v|(v<<8);}}
/* 320x120 -> 640x240. Both rows are written using aligned 32-bit words. */
static void rows(volatile u8 *dest,int raw){
 for(unsigned y=0;y<GH;y++){
  const u8*s=canvas+y*GW;
  volatile u32*d=(volatile u32*)(dest+(raw?2*y:239-2*y)*640);
  volatile u32*e=(volatile u32*)(dest+(raw?2*y+1:238-2*y)*640);
  for(unsigned x=0;x<GW/2;x++){u32 v=pair[s[2*x]]|(pair[s[2*x+1]]<<16);d[x]=v;e[x]=v;}
 }
}
/* Return 2 for VRAM, 1 for accepted GDI blit, 0 for failed GDI blit. */
static int present(void){
 if(direct){if(origin()){int old=SetKMode(1);if(hp_layout()&&idle()){rows(VRAM,1);SetKMode(old);return 2;}SetKMode(old);}direct=0;table(0);}
 rows(pixels,0);return BitBlt(screen,0,0,640,240,memdc,0,0,0xcc0020)?1:0;
}
static void number(W **p,unsigned n){W t[10];unsigned i=0;do{t[i++]=(W)('0'+n%10);n/=10;}while(n);while(i)*(*p)++=t[--i];}
static void append(W**p,const W*s){while(*s)*(*p)++=*s++;}
static void stats(unsigned f,unsigned dt){W msg[100],*p=msg;append(&p,S("Renderer: "));append(&p,direct?S("VRAM"):S("GDI"));append(&p,S("\r\nLast measured FPS: "));number(&p,dt?f*1000/dt:0);*p=0;direct=0;table(0);MessageBoxW(win,msg,S("Aqueduct"),0);}
/* Transfer-only test, uncapped. No game simulation/drawing in timed loop.
 * Full 640x240 presentation each iteration; toggle one logical pixel so
 * consecutive frames are distinguishable. Counts accepted calls/stores,
 * not observed LCD refreshes. */
static void benchmark(void){
 unsigned n=0,dt,t0;int mode=direct?2:1,complete=1;
 u8 saved=canvas[0];
 /* Warm up current path, then run fixed frame count. */
 if(!origin()||present()!=mode)complete=0;
 t0=GetTickCount();
 while(complete&&n<120){
  pump();
  if(quit||key(0x1b)||!origin()){complete=0;break;}
  canvas[0]=(n&1)?saved:(u8)(saved^255);
  if(present()!=mode){complete=0;break;}
  n++;
 }
 dt=GetTickCount()-t0;canvas[0]=saved;
 direct=0;table(0);
 if(quit||key(0x1b))return;
 W msg[160],*p=msg;
 append(&p,mode==2?S("VRAM"):S("GDI"));
 append(&p,complete?S(" - COMPLETE"):S(" - ABORTED (not comparable)"));
 append(&p,S("\r\nFrames: "));number(&p,n);
 append(&p,S("\r\nElapsed ms: "));number(&p,dt);
 append(&p,S("\r\nPresent calls/s: "));
 if(dt)number(&p,n*1000/dt);else append(&p,S("N/A"));
 append(&p,S("\r\nReturns to GDI"));*p=0;
 MessageBoxW(win,msg,S("Aqueduct benchmark"),0);
}
void ce_entry(H inst){
 WC wc={0,wndproc,0,0,inst,0,0,0,0,S("AqueductVRAMWindow")};
 if(!RegisterClassW(&wc))fail(S("RegisterClass failed"));
 win=CreateWindowExW(8,wc.name,S("Aqueduct"),0x90000000u,0,0,640,240,0,0,inst,0);
 if(!win)fail(S("CreateWindow failed"));
 ShowWindow(win,5);UpdateWindow(win);screen=GetDC(win);if(!screen)fail(S("GetDC failed"));
 memdc=CreateCompatibleDC(screen);if(!memdc)fail(S("CreateCompatibleDC failed"));
 bmi.size=40;bmi.w=640;bmi.h=240;bmi.planes=1;bmi.bpp=8;bmi.image=640*240;bmi.used=256;bmi.important=256;
 for(unsigned i=0;i<256;i++)bmi.color[i]=(((i>>5)*255/7)<<16)|((((i>>2)&7)*255/7)<<8)|((i&3)*255/3);
 dib=CreateDIBSection(screen,&bmi,0,(void**)&pixels,0,0);if(!dib||!pixels)fail(S("8-bit DIB failed"));oldbmp=SelectObject(memdc,dib);if(!oldbmp||oldbmp==(H)-1)fail(S("SelectObject failed"));
 table(0);game_init();game_draw();present();
 unsigned last=GetTickCount(),begin=last,frames=0,rf=0,rt=0,acc=0;
 while(!quit){
  pump();if(key(0x1b))break;
  if(GetForegroundWindow()!=win){if(direct){direct=0;table(0);}last=GetTickCount();acc=0;Sleep(30);continue;}
  int g=key('D');if(g&&!g_old){if(direct){direct=0;table(0);}else if(MessageBoxW(win,S("HP 620LX only! Experimental direct VRAM. Back up files first. Enable?"),S("Aqueduct"),4)==6){pump();Sleep(100);direct=calibrate();table(direct);if(!direct)MessageBoxW(win,S("Calibration failed; GDI retained."),S("Aqueduct"),0);}last=GetTickCount();acc=0;}g_old=g;
  int p=key('P');if(p&&!p_old)paused=!paused;p_old=p;
  static int b_old;int b=key('B');if(b&&!b_old){benchmark();last=GetTickCount();acc=0;begin=last;frames=0;rf=0;rt=0;}b_old=b;
  static int f_old;int f=key('F');if(f&&!f_old){stats(rf,rt);last=GetTickCount();acc=0;}f_old=f;
  unsigned now=GetTickCount(),dt=now-last;last=now;if(dt>150)dt=150;
  unsigned k=(key(0x25)?LEFT:0)|(key(0x27)?RIGHT:0)|((key(0x20)||key(0x26))?JUMP:0)|(key('R')?RESET:0);
  acc+=dt;
  if(acc>=33){
   do{if(!paused)game_tick(k);acc-=33;}while(acc>=33);
   game_draw();present();frames++;
  }else Sleep(1);
  if(now-begin>=1000){rf=frames;rt=now-begin;frames=0;begin=now;}
 }
 SelectObject(memdc,oldbmp);DeleteObject(dib);DeleteDC(memdc);ReleaseDC(win,screen);DestroyWindow(win);ExitThread(0);
}
