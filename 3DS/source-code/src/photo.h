#pragma once
// Photos for the face: loading from SD (JPEG/PNG/BMP), cropping, storing. Shared by the 3DS and DS versions.
#ifdef __NDS__
#include <nds.h>
#else
#include <3ds.h>
#endif
struct Photo{u16*px;int w,h;};              // RGB565, top row first
extern Photo gPh;
#ifdef __NDS__
#define PHSIDE 400                         // longest side kept in memory
#else
#define PHSIDE 640
#endif
#define FACEW 96
#define FACEH 132
#define FACE_NONE 0xF81F                   // "outside the photo"
struct Crop{float cx,cy,s;};               // photo point at the centre of the face, photo pixels per face pixel
bool photoNew(int w,int h);void photoFree();
enum{PH_OK,PH_NOFILE,PH_BAD,PH_MEM};
int photoLoad(const char*path);
void photoRotate(int quarter);             // clockwise
void photoFit(Crop&c);void photoClamp(Crop&c);
void photoToFace(const Crop&c,u16*face);
bool faceSave(const char*path,const u16*f);bool faceLoad(const char*path,u16*f);
struct DirE{char name[60];bool dir;};
int dirList(const char*path,DirE*e,int mx); // folders first, then pictures
bool bmpSave(const char*path,int w,int h,void(*row)(int y,u8*bgr,void*u),void*u);
