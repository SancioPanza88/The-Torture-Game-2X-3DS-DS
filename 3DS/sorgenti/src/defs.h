#pragma once
#include <3ds.h>
#include <citro3d.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
struct V2f{float x,y;};
struct LimbDef{const char*name,*nice;float x,y,rot,dm,brk,mass,density;s16 ax,ay,aw,ah;float bx,by;int n;V2f p[8];};
struct JointDef{u8 child,parent;float ax,ay,bx,by,lo,hi,brk;};
struct PathPt{float x,y,r;};
struct BreakDef{u8 limb,other,n;PathPt p[4];float dur;};
struct SpriteDef{s16 atlas,x,y,w,h;float ww,wh,px,py;};
struct GlyphDef{s16 x,y,w,h,ox,oy;float adv;};
struct SoundDef{int off,n,rate;float vol;};
