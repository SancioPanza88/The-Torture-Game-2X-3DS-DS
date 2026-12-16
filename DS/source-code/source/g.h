#pragma once
#include <nds.h>
#include <string.h>
#include "assets.h"
#include "extra.h"
extern LimbD LIMB[17];extern s32 LSC[17],LSX[17];   // limbs with the head size applied, texels per unit (Q8 in Q16 units)
#define FX(v) ((s32)((v)*65536.0+((v)<0?-.5:.5)))
#define PPU 72
#define HWq 116508          // room half size in Q16 (256x192 px at 72 px per unit)
#define HHq 87381
#define WALLq FX(6/72.)
#define FLOORq FX(9/72.)
#define FLY (-HHq+FLOORq)
#define CEY (HHq-WALLq)
#define WLX (HWq-WALLq)
#define MAXP 32
#define MAXK 44
#define MAXD 44
#define MAXB 24
#define MAXC 14
#define MAXF 44
#define GDROP (gravQ*15)
#define MAXS 8
#define NSUB 8
struct V{s32 x,y;};
static inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y};}static inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y};}
static inline s32 mq(s32 a,s32 b){return (s32)(((s64)a*b)>>16);}
static inline V operator*(s32 k,V a){return{mq(k,a.x),mq(k,a.y)};}
static inline s32 dot(V a,V b){return (s32)(((s64)a.x*b.x+(s64)a.y*b.y)>>16);}static inline s32 crs(V a,V b){return (s32)(((s64)a.x*b.y-(s64)a.y*b.x)>>16);}
static inline s32 cl(s32 v,s32 a,s32 b){return v<a?a:v>b?b:v;}static inline float clf(float v,float a,float b){return v<a?a:v>b?b:v;}static inline s32 ab(s32 a){return a<0?-a:a;}
extern u32 seed;static inline u32 rnd(){seed=seed*1664525u+1013904223u;return seed>>8;}
static inline s32 rx(s32 a,s32 b){return a+(s32)(((s64)(b-a)*(s32)(rnd()&0xFFFF))>>16);}
static inline float rf(float a,float b){return a+(b-a)*(float)(rnd()&0xFFFF)*(1/65536.f);}
#define CH(p) ((s32)(rnd()&0xFFFF)<(s32)((p)*65536))
static inline u16 rang(){return rnd();}
// ---- physics -------------------------------------------------------------
struct Body{s32 x,y;u32 th;s32 vx,vy,w;s32 c,s;s32 px,py;u32 pth;s32 iM,iI,iB;s32 rad;u8 on,hitn;s16 hit;}; // pos Q24, angle 2^32=turn, velocity per substep
enum{LK_LIMB,LK_ROPE,LK_NAIL,LK_SPIKE,LK_STAPLE,LK_MOUSE};
struct PLink{u8 on,type,a,b;s32 ax,ay,bx,by;s32 mid,half;s32 len;s32 fa;s32 jx,jy;};                         // b==MAXP: the room
extern Body BD[MAXP+1];extern PLink PK[MAXK];extern s8 PH[MAXP][8][2];
s32 qsin(u32 th);                                                                                             // Q20
static inline s32 fsin(u16 a){return qsin((u32)a<<16)>>4;}static inline s32 fcos(u16 a){return qsin(((u32)a<<16)+0x40000000u)>>4;}
static inline V dirv(u16 a){return{fcos(a),fsin(a)};}
u16 iatan2(s32 y,s32 x);s32 vlen(V a);s32 isq64(s64 v);s32 idiv64(s64 n,s32 d);V vnorm(V a);
void physStep();extern int nSubs;extern s32 wallIn,gravQ,pitXq,pitWq,pitDq;
// ---- pieces ---------------------------------------------------------------
struct Piece{bool used,conn,cut;u8 limb;u8 np,nr;V p[8];V n[8];s32 nd[8];V r[12];V c;s32 rad;float anaes,anaesT,drug,blood;float mass;};
struct Link{bool used;u8 type;s8 a,b;V la,lb;float str;s16 ang;s32 len;u8 def;s8 group;V v[8],pv[8];u8 mark;};
struct Spike{bool used;V p;u16 ang;s32 f0,f1,t;};
extern Piece P[MAXP];extern Link K[MAXK];extern Spike SP[MAXS];extern int nPieces,nLinks,nDrops;extern float health,bpm,stressv;extern bool alive;
extern float timeNow;
V wptS(int i,V l);V lptS(int i,V w);
static inline V wpt(int i,V l){return i<0?l:wptS(i,l);}static inline V lpt(int i,V w){return i<0?w:lptS(i,w);}
V dirW(int i,V d);V dirL(int i,V d);
bool inside(const Piece&q,V l,s32 tol);
int pick(V p,s32 tol=0);
static inline V bpos(int i){return{BD[i].x>>8,BD[i].y>>8};}
static inline u16 bang(int i){return BD[i].th>>16;}
void impulse(int i,V p,V j);                                                                                  // j in N*s, Q16
int linkNew(int type,int a,V la,int b,V lb);void linkBuild(int i);void linkDel(int i);
void worldReset(bool room);void worldStep(bool slow=false);void worldDraw();V focusPoint();
void damage(int pi,float a,bool raw=false);void heal(float a);
void bulletAt(V p,s32 kick,bool nail=false);void stabAt(V p,u16 ang,s32 w,float dmg,bool big);
int cutLine(V a,V b,s32 th,s32 force,bool shallow);
void strokeCut(V a,V b,s32 r,s32 mr,float dmg);void strokeRazor(V a,V b);void strokePaint(V a,V b,s32 r,u16 c,bool clean);
void sprayAt(V p,u16 c);void splat(int m0,int n,V p,s32 s0,s32 s1,u16 rot,int al=24);
void dropNew(V p,V v,s32 z,s32 vz,float liq,int kind=0);void casing(int spr,V p);void puff(V p,V v,int life,s32 s0,s32 s1,u16 c,int al,int spr);
bool hurtVital(V p);void limbSpray(int pi,V l,int m0,int n,s32 s,u16 rot,int layers);void eraseAt(int pi,V l,s32 r,int layers);
u16 bloodCol();
// ---- painting -------------------------------------------------------------
#define AW 256
#define AH 144
extern u16 LAY[3][AW*AH],COMP[AW*AH],SKIN0[AW*AH],MUS0[AW*AH],BON0[AW*AH],ROOM[256*192];extern bool skinDirty;extern int dirty0,dirty1;
#define CANVAS ((u16*)0x06020000)
#define RGBf(r,g,b) ((u16)((int)((r)*31+.5f)|(int)((g)*31+.5f)<<5|(int)((b)*31+.5f)<<10|0x8000))
void paintReset(bool body,bool room);
void limbTint(int pi,int layers,int mask,V l,u16 rot,s32 sc,u16 c,int al);
void limbSeg(int pi,V a,V b,s32 r,int tint,u16 c,int al,int erase,int prob=256);  // prob: share of pixels that are touched
void limbErase(int pi,int layers,int mask,V l,u16 rot,s32 sc);void limbClean(int pi,V a,V b,s32 r);
void limbTex(int pi,V l,int spr);
void canTint(int mask,V w,u16 rot,s32 sc,u16 c,int al);                                                       // queued
void canSeg(V a,V b,s32 r,u16 c,int al,int bristle=0);void canClean(V a,V b,s32 r);void canTex(V w,int spr);
void paintFlush(u32 start,u32 limit);int paintLeft();void paintClear();
// ---- drawing --------------------------------------------------------------
void gfxInit();void vblankWork();void gBeginFrame();void gEndFrame();
void spr(int id,V p,u16 rot,s32 sx,s32 sy,u32 c=0x7fff,int al=31,s32 u0=0,s32 u1=65536);
void fxs(int id,V p,u16 rot,s32 w,s32 h,u32 c,int al);
void line(V a,V b,s32 w,u32 c,int al);void bodyQuad(int l,const V*p,u32 c);void pageQuad(int pg,int x,int y,int w,int h,V p,int al);void sheetDirty(int k);
void ropeQuad(V a,V b,V na,V nb,s32 u0,s32 u1,int al);
void bodyPass(V off,bool shadow,const s8*ord,int n);
extern volatile u32 vblCount;extern bool capOn,hudIcons;extern int vbMissed;extern int zoomI;extern V camT;
void ovGame();void ovIcons();void ovMenu();void photoMode(bool on);extern bool faceOn;void faceDraw();extern int glyphCh;extern bool noOv;
void topTitle();void topGame();void topText(const char*name,const char*help);void topBar(int hp,int lag,bool dead,bool msg,int blood,int air,bool drip);void topPerf(const char*s);void topHud(const char*s,bool top);extern bool fullView;void heartSet(int scale,bool dead);
// ---- tools ----------------------------------------------------------------
struct Ptr{bool down,press,rel,mod;V w;int sx,sy;};
extern int tool,colIdx,prevTool;extern bool IT;extern Ptr gPtr;extern const u16 PCOL[10];extern s32 cutDepth;
void ropeAdjust(s32 d);void toolsReset();void toolSelect(int t);void toolStep(const Ptr&p);void toolDraw();void toolCancel();
const char*toolName(int t);const char*toolHelp(int t);
static inline bool colourTool(int t){return t==T_BRUSHS||t==T_BRUSH||t==T_ROLLER||t==T_SPRAY||t==T_STENCIL;}static inline int nSw(){return tool==T_STENCIL?10:9;}
// ---- audio ----------------------------------------------------------------
extern bool sndMute;enum{LP_WIND,LP_SAW,LP_DRAG,LP_SPRAY,LP_X0,LP_X1,LP_X2,LP_N};
void sndInit();void snd(int id,float v=1,float pv=0,s32 x=0,float pitch=1);static inline void sndR(int id,int n,float v=1,float pv=0,s32 x=0){snd(id+rnd()%n,v,pv,x);}
void sndLoop(int ch,int id,float v,float pitch=1);void sndTick();
