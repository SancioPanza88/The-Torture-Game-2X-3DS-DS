#include "g.h"
#include <nds/fifomessages.h>
// tiny mixer front-end: fixed channels, fire and forget (never waits for the other CPU)
bool sndMute;static u8 nextCh=LP_N;static u8 gap[SND_N];static struct{int id;float v;int f;}L[LP_N];static int budget;
static void play(int ch,int id,int vol,int pan,int freq){const SndD&s=SNDS[id];FifoMessage m;m.type=SOUND_PLAY_MESSAGE;m.SoundPlay.channel=ch;m.SoundPlay.data=asSound+s.off;m.SoundPlay.freq=freq;m.SoundPlay.volume=vol;m.SoundPlay.pan=pan;m.SoundPlay.loop=s.loop;m.SoundPlay.format=SoundFormat_ADPCM;m.SoundPlay.loopPoint=s.loop?1:0;m.SoundPlay.dataSize=(s.len>>2)-(s.loop?1:0);soundKill(ch);fifoSendDatamsg(FIFO_SOUND,sizeof m,(u8*)&m);}
void sndInit(){soundEnable();for(int i=0;i<LP_N;i++)L[i].id=-1;}
void snd(int id,float v,float pv,s32 x,float pitch){if(sndMute||budget<=0||gap[id])return;budget--;gap[id]=3;const SndD&s=SNDS[id];int vol=(int)(s.vol*(v>1?1.f:v));if(vol<2)return;int f=(int)(s.rate*(pv>0?1+rf(-pv,pv):1.f)*pitch);play(nextCh,id,vol,cl(64+(x>>12),30,98),f);if(++nextCh>=16)nextCh=LP_N;}
void sndLoop(int c,int id,float v,float p){if(sndMute)v=0;auto&l=L[c];int vol=(int)(SNDS[id].vol*(v>1?1.f:v)),f=(int)(SNDS[id].rate*p);if(vol<=1){if(l.id>=0){soundKill(c);l.id=-1;}return;}
	if(l.id!=id){l.id=id;l.v=vol;l.f=f;play(c,id,vol,64,f);return;}if(vol!=(int)l.v){l.v=vol;soundSetVolume(c,vol);}if(ab(f-l.f)>120){l.f=f;soundSetFreq(c,f);}}
void sndTick(){while(fifoCheckValue32(FIFO_SOUND))fifoGetValue32(FIFO_SOUND);budget=3;for(int i=0;i<SND_N;i++)if(gap[i])gap[i]--;}
