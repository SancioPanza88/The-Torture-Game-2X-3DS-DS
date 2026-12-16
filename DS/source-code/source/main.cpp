#include "g.h"
#include <stdio.h>
#include <math.h>
Ptr gPtr;enum{G_TITLE,G_PLAY,G_GRID,G_PAUSE};static int gs=G_TITLE;
// read by the test bench (fixed layout): frames, missed vblanks, worst and last load (1/1000 of a frame), state, tool, pieces, links, health
extern "C"{volatile u32 DBG[32] __attribute__((used,aligned(32)))={0x44534254,0x58325854};}
static int nameT;static bool perf;void qsinSet(int i,s32 v);
static void selTool(int t){toolSelect(t);nameT=190;topText(toolName(tool),toolHelp(tool));if(gs==G_PLAY){ovIcons();}}
static void uiText(){if(nameT>0)topText(toolName(tool),toolHelp(tool));}
extern u32 tPh;
int main(){
	if(isDSiMode())setCpuClock(true);defaultExceptionHandler();irqEnable(IRQ_VBLANK);
	for(int i=0;i<=256;i++)qsinSet(i,(s32)(sinf(i*(3.14159265f/512))*1048576.f+.5f));
	IT=PersonalData->language==4;seed=(u32)PersonalData->rtcOffset*31+REG_VCOUNT+12345;
	gfxInit();worldReset(true);toolsReset();heartSet(256,false);topTitle();overlay(OV_TITLE);capOn=false;sndInit();
	cpuStartTiming(0);u32 prev=0,load=0,worst=0,avg=0;int vbl=0;bool wasT=false;int lhp=-1,llag=-1;bool ldead=false;float sh=96,lag=96,beat=0;int dead=0;bool armed=false,fresh=false;const u32 FR=560190;u32 fcount=0;s32 sx=0,sy=0;
	REG_IME=1;
	while(1){
		u32 t1=cpuGetTiming();load=t1-prev;
		swiWaitForVBlank();prev=cpuGetTiming();vblankWork();
		u32 pm=load/(FR/1000);avg+=((s32)(pm*16)-(s32)avg)>>4;if(pm>worst&&fcount>30)worst=pm;fcount++;DBG[2]=fcount;DBG[3]=vbMissed;DBG[4]=worst;DBG[5]=pm;DBG[6]=gs;DBG[7]=tool;DBG[8]=nPieces;DBG[9]=nLinks;DBG[10]=(u32)health;DBG[11]=nDrops;DBG[12]=avg>>4;{static u32 lastV;u32 n=vblCount;if(fcount>2&&n-lastV>1)vbMissed+=n-lastV-1;lastV=n;}if(DBG[13]){worst=0;vbMissed=0;DBG[13]=0;}(void)vbl;
		seed+=REG_VCOUNT;scanKeys();u32 kd=keysDown(),kh=keysHeld();touchPosition tp;touchRead(&tp);bool t=(kh&KEY_TOUCH)&&tp.px<256&&(tp.rawx||tp.rawy||tp.px||tp.py),press=t&&!wasT,rel=!t&&wasT;wasT=t;if(t){sx=tp.px;sy=tp.py;}
		sndTick();u32 tA=cpuGetTiming();Ptr&p=gPtr;p.sx=sx;p.sy=sy;p.press=p.rel=p.mod=false;
		if(!t)armed=gs==G_PLAY;                                 // a touch that closed a menu never reaches the room
		switch(gs){
		case G_TITLE:if((kd&(KEY_A|KEY_START))||press){gs=G_PLAY;snd(SND_Click,1,0);topGame();lhp=-1;overlay(OV_GAME);capOn=true;selTool(tool);}p.down=false;break;
		case G_PLAY:{
			if(kd&KEY_START){gs=G_PAUSE;toolCancel();p.down=false;snd(SND_Click);capOn=false;overlay(OV_PAUSE);break;}
			if(kd&KEY_X){gs=G_GRID;toolCancel();p.down=false;snd(SND_Click,.6f);capOn=false;overlay(OV_GRID);break;}
			if(kd&KEY_SELECT){perf=!perf;if(!perf)topPerf(0);}if(kd&KEY_Y)zoomI=(zoomI+1)%3;
			if(press){int hit=0;if(sy>=164&&sx<28){gs=G_GRID;toolCancel();p.down=false;armed=false;snd(SND_Click,.6f);capOn=false;overlay(OV_GRID);break;}if(sy>=164&&sx>=228){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);hit=1;}
				if(colourTool(tool)&&sy>=173&&sy<192&&sx>=33&&sx<225){colIdx=(sx-33)/24;ovIcons();snd(SND_Click,.6f);hit=1;}if(hit)armed=false;}
			bool dn=t&&armed;p.press=dn&&!p.down;p.rel=!dn&&p.down;p.down=dn;
			bool drag=dn&&tool==T_HAND;if(drag&&(kd&(KEY_A|KEY_L|KEY_R|KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT)))p.mod=true;
			if(!dn){if(kd&KEY_B){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);}if(kd&(KEY_R|KEY_RIGHT)){selTool(tool+1);snd(SND_Click,.6f);}if(kd&(KEY_L|KEY_LEFT)){selTool(tool-1);snd(SND_Click,.6f);}}
			if(tool==T_ROPE){if(kh&(KEY_UP|KEY_DOWN))ropeAdjust((kh&KEY_DOWN)?FX(.5/60):-FX(.4/60));}else if(colourTool(tool)&&(kd&(KEY_UP|KEY_DOWN))){colIdx=(colIdx+((kd&KEY_UP)?1:7))&7;ovIcons();}
			p.w={(((s32)sx*2+1)<<15)/PPU-HWq,HHq-(((s32)sy*2+1)<<15)/PPU};toolStep(p);break;}
		case G_GRID:{int s=-1;if(press)s=sx/51<5?(sy/48)*5+sx/51:-1;if(kd&(KEY_X|KEY_B|KEY_A))s=19;
			int n=tool;if(kd&KEY_RIGHT)n++;if(kd&KEY_LEFT)n--;if(kd&KEY_DOWN)n+=5;if(kd&KEY_UP)n-=5;if(n!=tool&&n>=0&&n<T_COUNT){selTool(n);snd(SND_Click,.6f);overlay(OV_GRID);}
			if(s>=0){snd(SND_Click);if(s<T_COUNT)selTool(s);gs=G_PLAY;overlay(OV_GAME);capOn=true;}break;}
		case G_PAUSE:{int s=-1;if(press&&sx>=28&&sx<228&&sy>=32)s=(sy-32)/26;if(kd&(KEY_START|KEY_B|KEY_A))s=0;
			if(s>=0&&s<6){snd(SND_Click);if(s==1||s==2){toolsReset();worldReset(s==2);dead=0;fresh=true;}if(s==3)paintReset(false,true);if(s==4){sndMute=!sndMute;if(sndMute)toolCancel();overlay(OV_PAUSE);}if(s==5){IT=!IT;uiText();overlay(OV_PAUSE);}if(s<4){gs=G_PLAY;overlay(OV_GAME);capOn=true;}}break;}
		}
		if(fresh)fresh=false;else if(gs==G_PLAY||gs==G_TITLE){worldStep();sndLoop(LP_WIND,SND_Wind,.55f);}
		V f=focusPoint();if(gs==G_PLAY&&gPtr.down){static const s32 W2[3]={FX(1.19),FX(.89),FX(.59)};s32 ex=W2[zoomI]*7/10,ey=W2[zoomI]*53/100;f.x=cl(f.x,p.w.x-ex,p.w.x+ex);f.y=cl(f.y,p.w.y-ey,p.w.y+ey);}camT=f;
		u32 tB=cpuGetTiming();paintFlush(prev,FR*56/100);u32 tC=cpuGetTiming();
		gBeginFrame();worldDraw();if(gs==G_PLAY)toolDraw();gEndFrame();
		{u32 tD=cpuGetTiming();DBG[16]=(tA-prev)/560;DBG[17]=(tB-tA)/560;DBG[18]=(tC-tB)/560;DBG[19]=(tD-tC)/560;DBG[20]=tPh/560;DBG[21]=paintLeft();}
		// top screen
		if(gs!=G_TITLE){
			beat+=bpm*(1/3600.f);if(beat>=1)beat-=1;int b=beat<.35f&&alive?(int)((.35f-beat)*120):0;heartSet(256-b,!alive);
			sh+=(health*.96f-sh)*.13f;if(lag<sh)lag=sh;else lag+=(sh-lag)*.027f;int a=(int)(sh+.5f),l=(int)(lag+.5f);if(!alive&&dead<400)dead++;if(alive)dead=0;bool dm=dead>30;if(dead==31){topText(IT?"MORTO":"DEAD",IT?"START: nuova vittima":"START: new victim");nameT=300;}if(a!=lhp||l!=llag||dm!=ldead){topBar(a,l,!alive,dm);lhp=a;llag=l;ldead=dm;}
			if(nameT>0&&--nameT==0)topText(0,0);
			if(fcount%30==0){static u32 v0;u32 n=vblCount-v0;v0+=n;if(perf){char s[64];sprintf(s,"%d fps  cpu %d%%  max %d%%  %s",(int)((30*60+n/2)/(n?n:1)),(int)(avg/160),(int)(worst/10),isDSiMode()?"DSi":"DS");topPerf(s);worst=0;}}
		}
	}
}
