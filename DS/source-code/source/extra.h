#pragma once
// Everything added on top of the original game (tools, reactions, options). One source for 3DS and DS:
// extra.cpp and menu.cpp only talk to the functions declared in the "platform" part.
#include <math.h>
#include "photo.h"
#include "bodies.h"
struct F2{float x,y;};
static inline F2 operator+(F2 a,F2 b){return{a.x+b.x,a.y+b.y};}static inline F2 operator-(F2 a,F2 b){return{a.x-b.x,a.y-b.y};}static inline F2 operator*(float k,F2 a){return{k*a.x,k*a.y};}
static inline float fl2(F2 a){return a.x*a.x+a.y*a.y;}static inline float fl(F2 a){return sqrtf(fl2(a));}static inline F2 fdir(float a){return{cosf(a),sinf(a)};}static inline F2 fnrm(F2 a){float l=fl(a);return l>1e-5f?(1/l)*a:F2{1,0};}
enum{T_HAND,T_ROPE,T_PISTOL,T_SHOTGUN,T_AK,T_RAZOR,T_KNIFE,T_SCALPEL,T_SAW,T_SWORD,T_SPIKE,T_STAPLE,T_ADRE,T_ANES,T_BRUSHS,T_BRUSH,T_ROLLER,T_SPRAY,T_SPONGE,
	T_HAMMER,T_WRENCH,T_CROWBAR,T_HSAW,T_FORK,T_SPOON,T_FEATHER,T_TKNIFE,T_XBOW,T_TORCH,T_ACID,T_WATER,T_GRENADE,T_RCBOMB,T_RPG,T_TRAP,T_SHOCK,T_BANDAGE,T_SEW,T_BLOODSYR,T_MAGIC,T_STENCIL,T_PEEL,T_TRASH,
	T_DOGS,T_NITRO,T_POOL,T_WSAW,T_WALLS,T_TURRET,T_CANNON,T_GRIND,T_GUILL,T_STEAM,T_HARP,T_PEND,T_DRONE,T_VOODOO,T_PARA,T_MAGNET,T_GLUE,T_DRILL,T_FAN,T_SNOW,T_HOOK,T_CHAIR,T_SHOVEL,T_PARTS,T_COUNT};
enum{F_FACE=T_COUNT,F_HEAD,F_BODY,F_HAIR,F_SKIN,F_CLOTHES,F_POSE,F_ROOM,F_XMAS,F_UNDO,F_REPLAY,F_ALBUM,F_PHOTO,F_SAVE,F_LOAD,F_OPT,F_SPORT,F_CHAL,F_CHAIN,F_WHEEL,F_SWAP,ID_COUNT};          // palette entries that are not tools
enum{DK_BLOOD=0,DK_ACID=5,DK_TEAR=6};                                                                             // 1-4: brain matter
// ---- options and state ----------------------------------------------------
#define NFAV 10
struct Opt{u8 it,mute,zoom,bleed,voice,resist,head,hair,skin,clothes,pose,room,face,body,gore,xmas,bub,fav[NFAV],nfav,mic,live:1,nocrow:1,won[2];u16 rec;};extern Opt opt;   // saved on SD; fav: tool number + 1
int favNext(int t,int d);bool favToggle(int t);bool isFav(int t);extern u8 recent[8];void recentAdd(int t);
struct Stats{u32 victims,kills,shots,cuts,torn,booms,revived,secs;};extern Stats stats;
extern float xBlood,xAir,xShake,xFlash,xStun;extern bool xVitalGone;extern bool xTapUsed;extern int xLetter;
static const float HEADK[3]={1.f,1.5f,2.f};static inline float headK(){return HEADK[opt.head%3];}
static inline float resistK(){return opt.resist==0?1.f:opt.resist==1?.4f:0.f;}
struct XP{float burn,chr,sawn,open;F2 sp;float frost,lead,flat,fang,bite;F2 fpt;float rot;u8 dog;};extern XP xp[];
void xReset();void xStep(float dt);void xDrawBack();void xDrawFront();
void xPieceNew(int i);void xPieceCopy(int from,int to);
void xOnDamage(int pi,float am);void xOnKill();void xOnStroke(int pi,float len,F2 w);void xOnSever(int limb,F2 w);
struct XPtr{bool down,press,rel,mod;F2 w;};
void xToolStep(const XPtr&p,float dt);void xToolDraw(const XPtr&p);void xToolCancel();void xHandStep(const XPtr&p,float dt);
void xStencil(int d);
void xStrike(int pi,float am);void xOnTorn(int a,F2 la,int b,F2 lb);void xOnLand(F2 p,float liq,int kind);void xOnBullet(int pi);void xClean();   // called by the engine
bool xTinted(int i,u32&rgb);static inline bool xFlat(int i){return xp[i].flat>.01f;}F2 xSquash(int i,F2 l);                  // how a piece is drawn
struct AlbR{float t;bool want,ready;int cause,secs,body,name;};extern AlbR xAlb;                                          // the next page of the album: want = take the picture now
const char*xVictim(int body,int n);const char*xCause(int c,bool it);
// games: challenges, chain reaction, sports with the head (g: 1 football 2 volleyball 3 bowling, opp: 0 computer 1 two players 2 host 3 guest)
#define NCHAL 16
bool chalWon(int i);const char*chalName(int i,bool it);const char*chalText(int i,bool it);void chalStart(int i);int chalResult(int&i);
void chainStart();bool chainGo();int chainResult();extern bool xPaused;bool chainTool(int t);bool xTap(F2 w);   // xTap: the GO button, true when it took the touch
int sportOn();bool sportNet();void sportBeat();void sportStart(int g,int opp);int sportResult(char*s);struct XPtr;void sportInput(const XPtr&p);const char*xHud();int xGame();void xGameQuit();void xGameEnd();   // xGame: 1 sport 2 chain reaction 3 challenge
// the other console: state 0 off 1 waiting 2 connected 3 lost. Packets: the last one received wins
void platVictim(bool room);bool netHas();void netOpen(bool host);void netClose();int netState();bool netHost();void netSend(const void*d,int n);bool netRecv(void*d,int n);int platSwap(int&pct);   // platSwap: one step of the exchange, 0 going on 1 finished 2 failed
extern float xGrav;void xRoom();void xBleedPush(int i,F2 w,F2 v);void xSpare(int d);bool xHidden(int i);                           // gravity 0 or 1; xRoom: after the room has changed
extern float xSlow;extern F2 xPad;bool xReplay();extern bool xReplaying;void xReplayStep(bool stop);F2 xDollMap(F2 w,bool press,bool down);
static inline float bodyK(){return BODYW[opt.body%BO_N][10];}
const char*xName(int id,bool it);const char*xHelp(int id,bool it);const char*xShort(int id,bool it);const char*xOptVal(int id,bool it);
void skinTone(int&r,int&g,int&b);                                        // applies the chosen tone to one skin colour
bool clothPix(int limb,float lx,float ly,int&r,int&g,int&b,int rnd);              // true when that point is covered by clothes
void faceMix(const u16*face,float u,float v,float du,int m,int&r,int&g,int&b); // u,v 0..1 from the top left, m 0..255
// ---- platform -------------------------------------------------------------
extern float X_REST[17];extern const float X_W,X_FL,X_CE;extern const int X_NP,X_NK;
bool pUsed(int i);int pLimb(int i);bool pConn(int i);float pMass(int i);float pRad(int i);float pAng(int i);F2 pPos(int i);F2 pVel(int i);
F2 l2w(int i,F2 l);F2 w2l(int i,F2 w);bool pIn(int i,F2 l,float tol);F2 pRnd(int i);bool pNear(int i,F2 w,float r);int pickF(F2 w,float tol);void pDel(int i);
void pPush(int i,F2 w,F2 j);void pSpin(int i,float dw);void pAdd(int i,F2 dv);
void dmg(int i,float a,bool raw=false);void killF(bool vital);void reviveF(float hp);void reconnect();void healF(float a);
void stainL(int i,int layers,F2 l,float d,u32 rgb,float al);void segL(int i,int layers,F2 a,F2 b,float w,u32 rgb,float al);void cutL(int i,int layers,F2 a,F2 b,float w,float prob=1);
void sprayL(int i,F2 l,float s,int layers);void gauzeL(int i,F2 a,F2 b,float w);void washL(int i,F2 a,F2 b,float w);
void stainW(F2 w,float d,u32 rgb,float al);void segW(F2 a,F2 b,float w,u32 rgb,float al);void washW(F2 a,F2 b,float w);
enum{SK_SMALL,SK_LARGE,SK_FINE,SK_DIR};void splatW(int kind,F2 w,float s0,float s1,float rot);
void glyphAt(F2 w,float size,char c,int mode,u32 rgb);                   // mode 0 paint, 1 carve
float glyphW_();
void puffF(F2 p,F2 v,float life,float s0,float s1,u32 rgb,float al,bool add);void dropF(F2 p,F2 v,float z,float vz,float liq,float w,int kind);void junkF(int spr,F2 p);
int bleedF(int i,F2 a,F2 b,float life,float rate);void arteryF(int i,F2 l,float a0,float a1,float life,float rate);float bleedRateF();int bleedStop(int i,F2 l,float r);
bool vitalF(int i,F2 l,F2 w,float r);void stabF(F2 p,float ang,float w,float d,bool big);void bulletF(F2 p,float kick);int slashF(F2 a,F2 b,float th,float force);
bool kUsed(int k);int kType(int k);F2 kPos(int k);int kA(int k);int kB(int k);float&kStr(int k);void kDel(int k);void tearF(int k);int kNail(int i,F2 w,int def);
bool sewF(int a,F2 la,int b,F2 lb,bool glue=false);void pXform(int i,F2 pivot,float dth,F2 d);void joinAt(int a,F2 la,int b,F2 lb,bool turn,float rel);void ropeHit(F2 p,float r);bool unnailF(F2 p);
void sprF(int id,F2 p,float rot,float sx,float sy,u32 rgb=0xffffff,float al=1);void discF(F2 p,float dx,float dy,float rot,u32 rgb,float al);void softF(F2 p,float d,u32 rgb,float al,bool add=false);void ringF(F2 p,float d,u32 rgb,float al);void lineF(F2 a,F2 b,float w,u32 rgb,float al);void glyphF(F2 p,float size,char c,u32 rgb,float al);
void sndF(int id,float v=1,float pv=0,float x=0,float pitch=1);void loopF(int ch,int id,float v,float pitch=1); // ch 0..2: loops of the extra tools and of the machines
void gravF(float k);void kMove(int k,F2 w);void pitF(float x,float w,float d);int spawnF(int limb,F2 p,float rot,float k=1);bool jointF(int child,int parent,F2&a,F2&b);float micF();bool micOpen(bool on);
void wallsF(float inset);void rectF(F2 a,F2 b,u32 rgb,float al);void limbF(int limb,F2 p,float rot,float kx,float ky,u32 rgb);void restF(int limb,F2&p,float&rot);void bubbleF(F2 p,int id,float al);void pGet(int i,float&x,float&y,float&a);void pPut(int i,float x,float y,float a);extern const int X_FEW;  // X_FEW: 1 on the DS, fewer animals
// a strip of skin: picture taken from limb l along a -> a+L*u, w wide; then drawn as quads, s along the strip, sides at +w/2 and -w/2
void sheetTex(int slot,int limb,F2 a,F2 u,float L,float w);void sheetQuad(int slot,F2 a0,F2 b0,F2 a1,F2 b1,float s0,float s1,u32 rgb);
const char*platName(int t);F2 focusF();void roomSet(int k);void skinRebuild();
extern float health,bpm,stressv;extern bool alive;extern int tool,colIdx;
u32 palRGB(int i);                                                       // paint colours, 8 = blood
int xState(u8*buf,int max,int save);                                    // the extra state as one block, for the saved scene
