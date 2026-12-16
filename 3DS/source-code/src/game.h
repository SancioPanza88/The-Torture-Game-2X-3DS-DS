#pragma once
#include "gfx.h"
#include "audio.h"
#include "box2d/box2d.h"
#include "extra.h"
#define HW 2.0f            // room half size (world units, as in the original: camera height = 3)
#define HH 1.5f
#define WALL .1f
#define FLOORH .25f
#define MAXP 44
#define MAXLINK 96
#define MAXDROP 110
#define MAXBLEED 40
#define MAXCASE 28
#define MAXPUFF 48
#define PI 3.14159265f
static inline float rf(float a,float b){return a+(b-a)*(rand()&0x7fff)*(1/32767.f);}
static inline bool chance(float p){return (rand()&0x7fff)<p*32768;}
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline b2Vec2 V(float x,float y){return b2Vec2(x,y);}
struct Piece{bool used,conn,cut;u8 limb;b2Body*b;int nr,np;b2Vec2 r[16],p[10];float rad;b2Vec2 c;float anaes,anaesT,drug,blood;};
enum{LK_LIMB,LK_ROPE,LK_NAIL,LK_SPIKE,LK_STAPLE};
struct Link{bool used;u8 type;s8 a,b;b2Vec2 la,lb;b2Joint*j;float str,len,ang,maxlen;int def;b2Vec2 v[12],pv[12];int group;float ageT;};
#define MAXSPIKE 12
#define SPKS .62f
struct Spike{bool used;b2Vec2 p;float ang,f0,f1,t;};extern Spike SP[MAXSPIKE];
struct Drop{bool used,att;s8 piece;u8 kind;b2Vec2 pos,vel,loc,prev;float z,vz,life,liq,fr,air,lw,sc,afm,ang;u32 c;float r,g,bl,al;};
struct Bleeder{bool used;s8 piece;b2Vec2 a,b;float life,max,rate,acc,f0,f1,d0,d1,vz0,vz1,lw,minr;};
struct Casing{bool used;b2Vec2 p,v;float a,w,life;u8 spr;bool snd;};
struct Puff{bool used,add;b2Vec2 p,v;float life,max,s0,s1,a,w;u32 c;float r,g,b,al;u8 spr;float grav;};
extern Piece P[MAXP];extern Link K[MAXLINK];extern float health,bpm;extern bool alive,everHurt;extern float stressv;extern b2World*W;extern b2Body*ground;extern int physIt;
extern int nPieces,nLinks,nDrops;extern float timeNow;extern int statShots,statCuts,statTorn,statKills;
void worldReset(bool room);void worldStep(float dt);void worldDraw();
int pick(b2Vec2 p,float tol=0.f);int linkNew(int type,int a,b2Vec2 la,int b,b2Vec2 lb);void linkBuild(Link&k);void linkDel(int i);
b2Vec2 focusPoint();
void damage(int piece,float amount,bool vitalDeep=false);void heal(float a);
void bulletAt(b2Vec2 p,float kick,bool nail=false);
void stabAt(b2Vec2 p,float ang,float w,float dmg,bool big);
int  cutLine(b2Vec2 a,b2Vec2 b,float th,float force,bool shallowOk);
void strokeCut(b2Vec2 a,b2Vec2 b,float w,float mw,float dmg,float &u);
void strokeRazor(b2Vec2 a,b2Vec2 b,float &u);
void strokePaint(int spr,b2Vec2 a,b2Vec2 b,float w,u32 c,float &u,bool clean);
void stampAny(int spr,b2Vec2 p,float rot,float s,u32 c,bool clean=false);
void splat(int spr0,int n,b2Vec2 p,float s0,float s1,float rot,float alpha=1);
void dropNew(b2Vec2 p,b2Vec2 v,float z,float vz,float liq,float lw,int kind=0);
void casing(int spr,b2Vec2 p);void puff(b2Vec2 p,b2Vec2 v,float life,float s0,float s1,float r,float g,float b,float a,int spr,float grav=0);
bool hurtVital(b2Vec2 p);u32 bloodCol(float a=1);
void limbSpray(int pc,b2Vec2 local,int spr0,int n,float s,float rot,int layers);
void eraseAt(int pc,b2Vec2 local,float s,int layers,int spr);
// tools
struct Ptr{bool down,press,rel;b2Vec2 w;float sx,sy;bool mod;};
extern int tool,colIdx;extern const float PCOL[10][3];
void ropeAdjust(float d);void toolsReset();void toolSelect(int t);void toolStep(const Ptr&p,float dt);void toolDraw();void toolCancel();
const char*toolName(int t);const char*toolHelp(int t);int toolSpr(int t);
extern bool IT;
extern LimbDef LB[17];extern float LPPU[17];  // limbs as they are in this run: the head can be bigger
void skinCompose(const u16*face);void roomApply(int k);
