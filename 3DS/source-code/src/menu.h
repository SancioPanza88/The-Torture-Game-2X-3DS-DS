#pragma once
// All menus, shared by 3DS and DS. Coordinates are DS pixels (256x192, y down); the 3DS draws them 1.25x bigger.
#include "extra.h"
enum{M_NONE,M_TITLE,M_PAL,M_PAUSE,M_OPT,M_STATS,M_FACE,M_CAM,M_FILES,M_ADJ,M_MSG,M_ALBUM,M_GAMES,M_CHAL,M_SPORT,M_NET,M_SWAP,M_WHEEL,M_END};
enum{MK_A=1,MK_B=2,MK_X=4,MK_Y=8,MK_L=16,MK_R=32,MK_UP=64,MK_DOWN=128,MK_LEFT=256,MK_RIGHT=512,MK_START=1024,MK_SELECT=2048};
struct MIn{bool down,press,rel;int x,y;u32 kd,kh;};
extern int ms;extern bool mDirty;extern u16 gFace[FACEW*FACEH];extern Crop gCrop;
void menuOpen(int m);void menuTick();void menuRun(const MIn&in);void menuDraw();
enum{GX_=128,GY_=80,GH_=136,GW_=99};                                     // where the face outline sits on the photo screen
static inline float cropK(const Crop&c){return c.s*FACEH/GH_;}           // photo pixels per menu pixel
// ---- platform
enum{UB_BOX,UB_SEL,UB_LIGHT,UB_BAR};
void uiBegin(bool photo);void uiBox(int x,int y,int w,int h,int st);void uiText(int x,int y,const char*s,int font,int al,int c=0);int uiTextW(const char*s,int font);void uiIcon(int id,int cx,int cy,int size);void uiPhoto(const Crop&c);void uiFace(int cx,int cy);
bool platHasCam();bool platCamOpen(int which);void platCamClose();bool platCamFrame();bool platSD();const char*platRoot();
void platCfg();void platVictim(bool room);void platClean();void platFace(bool save);void platRoom();int platShot();bool platScene(bool save);bool platCanQuit();void platQuit();void platClick(float v);void platTool(int t);void platPerf();bool platUndo();int platAlbN();bool platAlbGet(int i,AlbR&r);const char*platShort(int t,bool it);
