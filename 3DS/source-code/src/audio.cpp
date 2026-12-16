#include "audio.h"
static u8*mem;static int mode;static ndspWaveBuf wb[24];static int nextCh;static u64 busyUntil[24];static int loopId[LP_N]={-1,-1,-1,-1,-1,-1,-1};static float loopVol[LP_N];
bool sndMute;const char*sndBackend="-";
#define SFXCH 16
static u32 memN;
u8*sndBuffer(u32 n){if(!mem){mem=(u8*)linearAlloc(n);memN=n;}return mem;}
void sndInit(){
	if(!mem)return;GSPGPU_FlushDataCache(mem,memN);
	if(R_SUCCEEDED(ndspInit())){mode=1;sndBackend="ndsp";ndspSetOutputMode(NDSP_OUTPUT_STEREO);for(int i=0;i<SFXCH+LP_N;i++){ndspChnReset(i);ndspChnSetInterp(i,NDSP_INTERP_LINEAR);ndspChnSetFormat(i,NDSP_FORMAT_MONO_PCM16);}}
	else if(R_SUCCEEDED(csndInit())){mode=2;sndBackend="csnd";}          // works without a dumped DSP firmware
}
void sndExit(){if(mode==1)ndspExit();else if(mode==2){CSND_SetPlayState(8,0);csndExecCmds(true);csndExit();}}
static void play(int ch,int id,float vol,float pitch,float pan,bool loop){
	const SoundDef&s=SOUNDS[id];float L=vol*(pan>0?1-pan:1),R=vol*(pan<0?1+pan:1);
	if(mode==1){ndspChnWaveBufClear(ch);float mix[12]={L,R};ndspChnSetMix(ch,mix);ndspChnSetRate(ch,s.rate*pitch);
		memset(&wb[ch],0,sizeof(ndspWaveBuf));wb[ch].data_vaddr=mem+s.off;wb[ch].nsamples=s.n;wb[ch].looping=loop;ndspChnWaveBufAdd(ch,&wb[ch]);}
	else if(mode==2)csndPlaySound(8+ch%22,(loop?SOUND_REPEAT:SOUND_ONE_SHOT)|SOUND_FORMAT_16BIT,(u32)(s.rate*pitch),vol>1?1:vol,pan,mem+s.off,mem+s.off,s.n*2);
}
static float rnd1(){return (rand()&0x7fff)/32768.f*2-1;}
void snd(int id,float vol,float pv,float x){sndP(id,vol,pv,x,1);}
void sndP(int id,float vol,float pv,float x,float pitch){
	if(!mode||sndMute)return;u64 t=osGetTime();int ch=-1;for(int i=0;i<SFXCH;i++){int c=(nextCh+i)%SFXCH;if(busyUntil[c]<=t){ch=c;break;}}if(ch<0)ch=nextCh;nextCh=(ch+1)%SFXCH;
	const SoundDef&s=SOUNDS[id];float p=(1+rnd1()*pv)*pitch;busyUntil[ch]=t+(u64)(1000.f*s.n/(s.rate*p));float pan=x*.35f;if(pan>.8f)pan=.8f;if(pan<-.8f)pan=-.8f;
	play(ch,id,s.vol*vol,p,pan,false);
}
void sndR(int id,int n,float vol,float pv,float x){snd(id+rand()%n,vol,pv,x);}
void sndLoop(int ch,int id,float vol,float pitch){
	if(!mode)return;if(sndMute)vol=0;int c=SFXCH+ch;
	if(vol<=0.004f){if(loopId[ch]>=0){if(mode==1)ndspChnWaveBufClear(c);else{CSND_SetPlayState(8+c%22,0);csndExecCmds(false);}loopId[ch]=-1;}return;}
	float v=SOUNDS[id].vol*vol;
	if(loopId[ch]!=id){play(c,id,v,pitch,0,true);loopId[ch]=id;loopVol[ch]=v;return;}
	if(mode==1){float mix[12]={v,v};ndspChnSetMix(c,mix);ndspChnSetRate(c,SOUNDS[id].rate*pitch);}
	else if(fabsf(v-loopVol[ch])>.05f){CSND_SetVol(8+c%22,CSND_VOL(v>1?1:v,0),0);csndExecCmds(false);loopVol[ch]=v;}
}
