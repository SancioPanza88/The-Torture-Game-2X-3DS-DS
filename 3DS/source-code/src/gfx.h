#pragma once
#include "defs.h"
// ---- textures ----
enum{TX_TOOLS,TX_BRUSH,TX_UI,TX_LOGO,TX_ROOM,TX_SKIN,TX_MUSCLE,TX_BONE,TX_CANVAS,TX_SKIN0,TX_MUSCLE0,TX_BONE0,TX_PHOTO,TX_ART,TX_ART2,TX_COUNT};
enum{M_TEX,M_ALPHA,M_CLEAN};            // colour texture / A8 mask tinted / mask * pristine base texture
enum{B_PREMUL,B_ATOP,B_ERASE,B_REPLACE};
enum{LS_SKIN,LS_MUSCLE,LS_BONE,LS_CANVAS,LS_WORLD,LS_HUDT,LS_HUDB,LS_COUNT};
struct Vtx{float x,y,u,v;u32 c;};
#define RGBA8(r,g,b,a) ((u32)(u8)(r)|((u32)(u8)(g)<<8)|((u32)(u8)(b)<<16)|((u32)(u8)(a)<<24))
static inline u32 col(float r,float g,float b,float a){return RGBA8(r*a*255.f,g*a*255.f,b*a*255.f,a*255.f);} // premultiplied
static inline u32 grey(float v,float a=1){return col(v,v,v,a);}
void gfxSetup();
void gfxResetSurfaces(bool body,bool room);void gfxKeepSurfaces();void gfxCopy(int tex,u32*mem,u32 size,bool back);   // painted surface <-> memory, done by the GPU at the start of the next frame
void gBegin();                                 // start recording
void gList(int list,int layer=0);              // choose list (and stereo layer)
void gScissor(int limb);                       // atlas rectangle to clip to, -1 = none
Vtx* gAlloc(int tex,int mode,int blend,int n); // n vertices, triangles
void gQuadUV(int tex,int mode,int blend,const V2f p[4],const V2f uv[4],u32 c);
void gQuad(int tex,int mode,int blend,const V2f p[4],float u0,float v0,float u1,float v1,u32 c); // p: bl,br,tr,tl
void gSprite(int spr,float x,float y,float rot,float sx,float sy,u32 c,int blend=B_PREMUL,float scale=1.f);
void gSpriteMode(int spr,int mode,float x,float y,float rot,float sx,float sy,u32 c,int blend,float scale);
void gSpriteClip(int spr,float x,float y,float rot,float sx,float sy,u32 c,float u0,float u1); // draws only part u0..u1 of the width
void gLine(float x0,float y0,float x1,float y1,float w,u32 c,int blend=B_PREMUL);
void gRect(float x,float y,float w,float h,u32 c);
void gRound(float x,float y,float w,float h,u32 c,float r=7);
void gStroke(int spr,int mode,float x0,float y0,float x1,float y1,float width,float u0,float u1,u32 c,int blend);
extern bool gRibbon;extern V2f gNa,gNb; // when set, strokes use these unit normals at their two ends
float gText(int font,float x,float y,const char*s,u32 c,int align=0); // y = baseline
float gTextW(int font,const char*s);extern float gTextK;
struct Cam{float x,y,ppu;};
void gPresent(const Cam&top,const Cam&bot,float slider,bool botWorld);
u8*gfxTexData(int id);static inline int morton8(int x,int y){int m=0;for(int b=0;b<3;b++)m|=((x>>b)&1)<<(2*b)|((y>>b)&1)<<(2*b+1);return m;}
// index of texel x, y (y from the bottom) in a tiled w x h texture
static inline int texel(int x,int y,int w,int h){y=h-1-y;return ((y>>3)*(w>>3)+(x>>3))*64+morton8(x&7,y&7);}
void gfxTexReady(int id);
extern float gCpuMs,gGpuMs; extern int gVerts,gCmds;
extern const SpriteDef* gSpr;
