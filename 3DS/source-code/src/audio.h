#pragma once
#include "data.h"
u8*sndBuffer(u32 n);               // fill this, then call sndInit
void sndInit(); void sndExit();
void snd(int id,float vol=1,float pitchVar=.1f,float x=0);      // one-shot, x = world position for panning
void sndR(int id,int n,float vol=1,float pitchVar=.1f,float x=0); // random among n consecutive ids
enum{LP_WIND,LP_SAW,LP_DRAG,LP_SPRAY,LP_X0,LP_X1,LP_X2,LP_N};
void sndP(int id,float vol,float pv,float x,float pitch);
void sndLoop(int ch,int id,float vol,float pitch=1);             // call every frame; vol 0 stops
extern bool sndMute; extern const char*sndBackend;
