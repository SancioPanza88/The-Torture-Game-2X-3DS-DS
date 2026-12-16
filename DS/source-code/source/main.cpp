#include "g.h"
#include "menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <sys/stat.h>
#include <fat.h>
#include <nds/camera.h>
#include <nds/arm9/camera.h>
Ptr gPtr;
// read by the test bench (fixed layout): frames, missed vblanks, worst and last load (1/1000 of a frame), state, tool, pieces, links, health
extern "C"{volatile u32 DBG[32] __attribute__((used,aligned(32)))={0x44534254,0x58325854};}
static int nameT;static bool perf,sdOK,fresh,worldDirty;static u32 nShots;void qsinSet(int i,s32 v);void skinCompose(const u16*face);void roomApply(int kind);bool sceneIO(const char*path,bool save);
extern int shakeX,shakeY;extern u32 tPh;extern bool hudIcons;static const u32 FR=560190;
static void selTool(int t){if(t>=0&&t<T_COUNT&&t!=tool)recentAdd(t);toolSelect(t);nameT=190;topText(toolName(tool),toolHelp(tool));if(tool!=T_STENCIL&&colIdx>8)colIdx=0;if(!ms)ovIcons();}
// ---- SD card --------------------------------------------------------------
static char root[16],path_[64];static const char*pth(const char*f){snprintf(path_,sizeof path_,"%sTortureGame2X/%s",root,f);return path_;}
struct CfgF{u32 magic;Opt o;Stats s;u32 shots;};struct CfgO{u32 magic;u8 o[13];Stats s;u32 shots;};struct CfgP{u32 magic;u8 o[28];Stats s;u32 shots;};struct CfgQ{u32 magic;u8 o[30];Stats s;u32 shots;};
static void mkdirs(){char p[40];snprintf(p,40,"%sTortureGame2X",root);mkdir(p,0777);}
static void cfgLoad(){opt.face=0;if(!sdOK)return;FILE*f=fopen(pth("opzioni.bin"),"rb");CfgF c;if(f){if(fread(&c,sizeof c,1,f)==1&&c.magic==0x36544754){opt=c.o;stats=c.s;nShots=c.shots;}else if(c.magic==0x35544754){CfgQ o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,30);stats=o.s;nShots=o.shots;}}else if(c.magic==0x34544754){CfgP o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,28);stats=o.s;nShots=o.shots;}}else if(c.magic==0x33544754){CfgO o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,13);stats=o.s;nShots=o.shots;}}fclose(f);}if(!faceLoad(pth("faccia.bin"),gFace)){memset(gFace,0,sizeof gFace);opt.face=0;}}
void platCfg(){IT=opt.it;sndMute=opt.mute;opt.zoom=zoomI;if(!sdOK)return;mkdirs();FILE*f=fopen(pth("opzioni.bin"),"wb");if(!f)return;CfgF c={0x36544754,opt,stats,nShots};fwrite(&c,sizeof c,1,f);fclose(f);}
bool platSD(){return sdOK;}const char*platRoot(){return root;}bool platCanQuit(){return false;}void platQuit(){}void platClick(float v){snd(SND_Click,v);}
static void albFlush();
void platVictim(bool room){albFlush();toolCancel();toolsReset();worldReset(room);fresh=true;static u32 last;if(stats.secs-last>90){last=stats.secs;platCfg();}}void platClean(){xClean();paintReset(false,true);}
void platFace(bool save){if(save&&sdOK){mkdirs();faceSave(pth("faccia.bin"),gFace);}skinCompose(gFace);platVictim(false);}void platRoom(){roomApply(opt.room);paintReset(false,true);}
void platTool(int t){selTool(t);}void platPerf(){perf=!perf;if(!perf)topPerf(0);}
static const char*SHORT[2][T_SPONGE+1]={{"Hand","Rope","Pistol","Shotgun","AK-47","Razor","Knife","Scalpel","Saw","Sword","Spikes","Stapler","Adrenal.","Anesth.","S. brush","Brush","Roller","Spray","Sponge"},{"Mano","Corda","Pistola","Fucile","AK-47","Lametta","Coltello","Bisturi","Sega","Spada","Spuntoni","Punti","Adrenal.","Anest.","Pennell.","Pennello","Rullo","Spray","Spugna"}};
const char*platShort(int t,bool it){return t>T_SPONGE?xShort(t,it):SHORT[it][t];}
static void drawWorld(){gBeginFrame();worldDraw();gEndFrame();}
static void shotRow(int y,u8*o,void*u){const u16*s=(const u16*)u+y*256;for(int x=0;x<256;x++){u32 v=s[x];o[x*3]=(v>>10&31)*263>>5;o[x*3+1]=(v>>5&31)*263>>5;o[x*3+2]=(v&31)*263>>5;}}
int platShot(){ // one frame without the overlay, captured and written as a BMP
	if(!sdOK)return -1;mkdirs();u16*b=(u16*)malloc(256*192*2);if(!b)return -1;u32 m=REG_DISPCNT;REG_DISPCNT=m&~DISPLAY_BG3_ACTIVE;drawWorld();swiWaitForVBlank();swiWaitForVBlank();REG_DISPCAPCNT=DCAP_ENABLE|DCAP_MODE(0)|DCAP_SRC_A(0)|DCAP_SIZE(3)|DCAP_OFFSET(0)|DCAP_BANK(3);swiWaitForVBlank();swiWaitForVBlank();dmaCopyWords(3,VRAM_D,b,256*192*2);DC_InvalidateRange(b,256*192*2);REG_DISPCNT=m;
	char n[24];snprintf(n,24,"foto_%03lu.bmp",(unsigned long)nShots+1);bool ok=bmpSave(pth(n),256,192,shotRow,b);free(b);if(!ok)return -1;nShots++;platCfg();return nShots;}
bool platScene(bool save){if(!sdOK)return false;mkdirs();if(save)return sceneIO(pth("scena.bin"),true);char p[64];strcpy(p,pth("scena.bin"));FILE*f=fopen(p,"rb");if(!f)return false;fclose(f);Opt o=opt;if(!sceneIO(p,false))return false;if(o.room!=opt.room)roomApply(opt.room);if(o.skin!=opt.skin||o.clothes!=opt.clothes||o.face!=opt.face||o.body!=opt.body)skinCompose(gFace);IT=opt.it;fresh=true;return true;}
// ---- album of the victims: a ring of 60 pages on the SD card ----
struct AlbE{u32 magic;s32 cause,secs,body,name;u16 pic[48*80];};static u32 albN;static bool albRd;static AlbE*albE;
static void albHead(){if(albRd)return;albRd=true;FILE*f=fopen(pth("album.bin"),"rb");u32 h[2];if(f){if(fread(h,8,1,f)==1&&h[0]==0x31424c41)albN=h[1];fclose(f);}}
static void albShot(){if(!sdOK)return;if(!albE)albE=(AlbE*)malloc(sizeof(AlbE));if(!albE)return;extern s32 capX,capY,capP;for(int y=0;y<48;y++){int sy=(capY+(y*192/48*capP))>>8;if(sy>191)sy=191;for(int x=0;x<80;x++){int sx=(capX+(x*256/80*capP))>>8;if(sx>254)sx=254;u32 v=VRAM_D[sy*256+sx],w=VRAM_D[sy*256+sx+1];int r=((v&31)+(w&31))>>1,g=((v>>5&31)+(w>>5&31)),b=((v>>10&31)+(w>>10&31))>>1;albE->pic[y*80+x]=r<<11|g<<5|b;}}
	albE->magic=0x45424c41;albE->cause=xAlb.cause;albE->secs=xAlb.secs;albE->body=xAlb.body;albE->name=xAlb.name;xAlb.ready=true;}
static void albFlush(){if(!xAlb.ready||!albE||!sdOK)return;xAlb.ready=false;albHead();mkdirs();FILE*f=fopen(pth("album.bin"),"r+b");if(!f)f=fopen(pth("album.bin"),"w+b");if(!f)return;u32 h[2]={0x31424c41,albN+1};if(fwrite(h,8,1,f)==1&&!fseek(f,8+(albN%60)*sizeof(AlbE),SEEK_SET)&&fwrite(albE,sizeof(AlbE),1,f)==1)albN++;fclose(f);}
int platAlbN(){if(!sdOK)return 0;albFlush();albHead();return albN>60?60:albN;}
bool platAlbGet(int i,AlbR&r){AlbE*e=(AlbE*)malloc(sizeof(AlbE));if(!e)return false;u32 k=(albN>60?albN-60:0)+i;FILE*f=fopen(pth("album.bin"),"rb");bool ok=f&&!fseek(f,8+(k%60)*sizeof(AlbE),SEEK_SET)&&fread(e,sizeof(AlbE),1,f)==1&&e->magic==0x45424c41;if(f)fclose(f);if(ok&&photoNew(80,48)){memcpy(gPh.px,e->pic,sizeof e->pic);r.cause=e->cause;r.secs=e->secs;r.body=e->body;r.name=e->name;}else ok=false;free(e);return ok;}
const char*platName(int t){return toolName(t);}
// ---- undo ----
bool undoSave(int k);bool undoLoad(int k);void undoSlice();bool undoBusy();void undoFree();static int undoAge[2]={-1,-1};static int undoT;
static void undoTick(){for(int&a:undoAge)if(a>=0)a++;undoSlice();if(++undoT<210||undoBusy())return;undoT=0;int b=undoAge[0]<0?0:undoAge[1]<0?1:undoAge[1]>undoAge[0];if(undoSave(b))undoAge[b]=0;else undoT=-600;}
bool platUndo(){int b=-1;for(int k=0;k<2;k++)if(undoAge[k]>90&&(b<0||undoAge[k]<undoAge[b]))b=k;if(b<0)return false;int a=undoAge[b];if(!undoLoad(b))return false;for(int&q:undoAge)if(q>=0&&q<=a)q=-1;undoT=0;xAlb.t=0;xAlb.ready=false;fresh=true;return true;}
int swapStep(int&pct);int platSwap(int&pct){if(pct<0){undoFree();undoAge[0]=undoAge[1]=-1;}int r=swapStep(pct);if(r==1)fresh=true;return r;}
// ---- DSi camera -----------------------------------------------------------
static bool camOn,camMir;static u16*camBuf;
#ifdef FAKECAM
static int fk;bool platHasCam(){return true;}bool platCamOpen(int){camOn=true;return photoNew(256,192);}void platCamClose(){camOn=false;}bool platCamFrame(){fk++;for(int y=0;y<192;y++)for(int x=0;x<256;x++)gPh.px[y*256+x]=((x+fk)&31)<<11|((y&63)<<5);return true;}
#else
bool platHasCam(){return isDSiMode();}
bool platCamOpen(int which){static bool inited;if(!photoNew(256,192))return false;if(!camBuf)camBuf=(u16*)memalign(32,256*192*2);if(!camBuf)return false;if(!inited){if(!cameraInit()){cameraDeinit();return false;}inited=true;}
	if(!cameraSelect(which?CAMERA_OUTER:CAMERA_INNER))return false;camMir=!which;DC_FlushRange(camBuf,256*192*2);if(!cameraStartTransfer(camBuf,MCUREG_APT_SEQ_CMD_PREVIEW,1))return false;camOn=true;return true;}
void platCamClose(){if(!camOn)return;camOn=false;for(int i=0;i<30&&ndmaBusy(1);i++)swiWaitForVBlank();cameraStopTransfer();cameraSelect(CAMERA_NONE);}
bool platCamFrame(){if(!camOn||ndmaBusy(1))return false;DC_InvalidateRange(camBuf,256*192*2);for(int y=0;y<192;y++){const u16*s=camBuf+y*256;u16*d=gPh.px+y*256;if(camMir){for(int x=0;x<256;x++){u32 v=s[255-x];d[x]=(v&31)<<11|(v&0x3E0)<<1|(v>>10&31);}}else for(int x=0;x<256;x++){u32 v=s[x];d[x]=(v&31)<<11|(v&0x3E0)<<1|(v>>10&31);}}
	cameraStopTransfer();cameraStartTransfer(camBuf,MCUREG_APT_SEQ_CMD_PREVIEW,1);return true;}
#endif
// ---------------------------------------------------------------------------
static u32 mk(u32 k){static const u16 M[12][2]={{KEY_A,MK_A},{KEY_B,MK_B},{KEY_X,MK_X},{KEY_Y,MK_Y},{KEY_L,MK_L},{KEY_R,MK_R},{KEY_UP,MK_UP},{KEY_DOWN,MK_DOWN},{KEY_LEFT,MK_LEFT},{KEY_RIGHT,MK_RIGHT},{KEY_START,MK_START},{KEY_SELECT,MK_SELECT}};u32 m=0;for(auto&q:M)if(k&q[0])m|=q[1];return m;}
int main(int,char**){
	if(isDSiMode())setCpuClock(true);defaultExceptionHandler();irqEnable(IRQ_VBLANK);
	for(int i=0;i<=256;i++)qsinSet(i,(s32)(sinf(i*(3.14159265f/512))*1048576.f+.5f));
	opt.it=IT=PersonalData->language==4;seed=(u32)PersonalData->rtcOffset*31+REG_VCOUNT+12345;
	gfxInit();cpuStartTiming(0);roomApply(0);skinCompose(0);worldReset(true);toolsReset();heartSet(256,false);topTitle();menuDraw();ovMenu();mDirty=false;capOn=false;sndInit();vblankWork();
	sdOK=fatInitDefault();{const char*d=sdOK?fatGetDefaultDrive():0;snprintf(root,16,"%s",d&&*d?d:"fat:/");int n=strlen(root);if(n&&root[n-1]!='/'&&n<14){root[n]='/';root[n+1]=0;}}
	cfgLoad();IT=opt.it;sndMute=opt.mute;zoomI=opt.zoom%3;if(opt.room)roomApply(opt.room);xRoom();if(opt.mic&&!micOpen(true))opt.mic=0;if(opt.skin||opt.clothes||opt.face||opt.body)skinCompose(gFace);worldReset(true);mDirty=true;
	u32 prev=0,load=0,worst=0,avg=0;bool wasT=false,wasTitle=true,ldrip=false;int lhp=-1,llag=-1,lbl=-9,lair=-9;bool ldead=false;float sh=96,lag=96,bl=96,beat=0;int dead=0;bool armed=false;u32 fcount=0;s32 sx=0,sy=0;int ms0=ms;
	REG_IME=1;prev=cpuGetTiming();static char hb[64];static int hm=0;
	while(1){
		u32 t1=cpuGetTiming();load=t1-prev;
		if(netState())cothread_yield_irq(IRQ_VBLANK);else swiWaitForVBlank();prev=cpuGetTiming();vblankWork();   // the wireless library works in a thread of its own
		u32 pm=load/(FR/1000);avg+=((s32)(pm*16)-(s32)avg)>>4;static int calm;calm=ms||fresh?0:calm+1;if(pm>worst&&calm>3)worst=pm;fcount++;DBG[2]=fcount;DBG[3]=vbMissed;DBG[4]=worst;DBG[5]=pm;DBG[6]=ms;DBG[7]=tool;DBG[8]=nPieces;DBG[9]=nLinks;DBG[10]=(u32)health;DBG[11]=nDrops;DBG[12]=avg>>4;{static u32 lastV;u32 n=vblCount;if(calm>3&&n-lastV>1)vbMissed+=n-lastV-1;lastV=n;}if(DBG[13]){worst=0;vbMissed=0;DBG[13]=0;}
		seed+=REG_VCOUNT;scanKeys();u32 kd=keysDown(),kh=keysHeld();touchPosition tp;touchRead(&tp);bool t=(kh&KEY_TOUCH)&&tp.px<256&&(tp.rawx||tp.rawy||tp.px||tp.py),press=t&&!wasT,rel=!t&&wasT;wasT=t;if(t){sx=tp.px;sy=tp.py;}
		sndTick();u32 tA=cpuGetTiming();Ptr&p=gPtr;p.sx=sx;p.sy=sy;p.press=p.rel=p.mod=false;ms0=ms;
		if(!t)armed=!ms;                                        // a touch that closed a menu never reaches the room
		if(ms){p.down=false;MIn in={t,press,rel,sx,sy,mk(kd),mk(kh)};menuRun(in);}
		else{
			{static bool rp;if(xReplaying!=rp){rp=xReplaying;topText(rp?"REPLAY":0,rp?(IT?"Tocca per uscire":"Tap to stop"):0);nameT=rp?100000:0;}}if(xReplaying){if(kd||press)xReplayStep(true);kd=0;press=false;armed=false;}
			if(kd&KEY_START){toolCancel();p.down=false;snd(SND_Click);menuOpen(M_PAUSE);}
			else if(sportOn()){bool dn=t&&armed;p.press=dn&&!p.down;p.rel=!dn&&p.down;p.down=dn;p.w={(((s32)sx*2+1)<<15)/PPU-HWq,HHq-(((s32)sy*2+1)<<15)/PPU};
				xPad={(kh&(KEY_RIGHT|KEY_A))?1.f:(kh&(KEY_LEFT|KEY_Y))?-1.f:0,(kh&(KEY_UP|KEY_X))?1.f:(kh&(KEY_DOWN|KEY_B))?-1.f:0};XPtr q={p.down,p.press,p.rel,false,{p.w.x*(1/65536.f),p.w.y*(1/65536.f)}};sportInput(q);}
			else if((kd&KEY_X)||(press&&sy>=164&&sx<28)){toolCancel();p.down=false;armed=false;snd(SND_Click,.6f);menuOpen(M_PAL);}
			else{
				if(kd&KEY_SELECT){xSlow=xSlow<1?1:.35f;snd(SND_Click,.6f);topText(IT?"Rallentatore":"Slow motion",xSlow<1?"ON":"OFF");nameT=90;}if(kd&KEY_Y){zoomI=(zoomI+1)%3;opt.zoom=zoomI;}
				if(press){int hit=0;if(sy>=164&&sx>=228){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);hit=1;}
					if(colourTool(tool)&&sy>=173){int n=nSw(),st=n>9?19:21,x0=128-n*st/2;if(sx>=x0&&sx<x0+n*st){colIdx=(sx-x0)/st;ovIcons();snd(SND_Click,.6f);hit=1;}}if(hit)armed=false;}
				bool dn=t&&armed;p.press=dn&&!p.down;p.rel=!dn&&p.down;p.down=dn;
				if(dn&&tool==T_HAND&&(kd&(KEY_A|KEY_L|KEY_R)))p.mod=true;
				if(!dn){if(tool==T_RCBOMB&&(kd&KEY_A))p.mod=true;if(kd&KEY_B){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);}bool dr=tool==T_DRONE||tool==T_HOOK;if(dr&&(kd&KEY_A))p.mod=true;if(kd&KEY_R){selTool(favNext(tool,1));snd(SND_Click,.6f);}if(kd&KEY_L){selTool(favNext(tool,-1));snd(SND_Click,.6f);}if(!dr&&(kd&KEY_RIGHT)){selTool(tool+1);snd(SND_Click,.6f);}if(!dr&&(kd&KEY_LEFT)){selTool(tool-1);snd(SND_Click,.6f);}}
				xPad={(kh&KEY_RIGHT)?1.f:(kh&KEY_LEFT)?-1.f:0,(kh&KEY_UP)?1.f:(kh&KEY_DOWN)?-1.f:0};
				if(tool==T_ROPE){if(kh&(KEY_UP|KEY_DOWN))ropeAdjust((kh&KEY_DOWN)?FX(.5/60):-FX(.4/60));}else if(tool==T_PARTS){if(kd&KEY_UP)xSpare(1);if(kd&KEY_DOWN)xSpare(-1);}else if(tool==T_STENCIL){if(kd&KEY_UP)xStencil(1);if(kd&KEY_DOWN)xStencil(-1);}else if(colourTool(tool)&&(kd&(KEY_UP|KEY_DOWN))){colIdx=(colIdx+((kd&KEY_UP)?1:8))%9;ovIcons();}
				p.w={(((s32)sx*2+1)<<15)/PPU-HWq,HHq-(((s32)sy*2+1)<<15)/PPU};if(p.down||p.rel){F2 q=xDollMap({p.w.x*(1/65536.f),p.w.y*(1/65536.f)},p.press,p.down);p.w={(s32)(q.x*65536),(s32)(q.y*65536)};}if(xPaused){F2 q={p.w.x*(1/65536.f),p.w.y*(1/65536.f)};if((kd&KEY_A)||(p.press&&xTap(q))){if(xPaused)chainGo();armed=false;p.down=p.press=p.rel=false;}else if(chainTool(tool))toolStep(p);else if(p.press)snd(SND_Dull1,.5f);}else if(!xReplaying)toolStep(p);
			}
		}
		// what is on the two screens
		if(ms==M_FACE&&ms0!=M_FACE){undoFree();undoAge[0]=undoAge[1]=-1;}if(ms){capOn=false;if(mDirty){mDirty=false;bool ph=ms==M_CAM||ms==M_ADJ||ms==M_ALBUM;if(ph)photoMode(true);menuDraw();ovMenu();if(!ph)photoMode(false);}if(ms==M_TITLE&&!wasTitle){wasTitle=true;topTitle();}}
		else if(ms0){photoMode(false);faceOn=false;if(wasTitle){wasTitle=false;topGame();lhp=-1;lbl=lair=-9;}ovGame();capOn=true;if(sportOn())topGame(),hm=0;else selTool(tool);mDirty=false;armed=false;}
		if(fresh){fresh=false;dead=alive?0:400;}else if((!ms||ms==M_TITLE||(ms==M_PAUSE&&sportNet()))&&!xPaused){if(xReplaying)xReplayStep(false);else{worldStep(xSlow<1);if(!ms&&xGame()!=1)undoTick();if(xAlb.want){xAlb.want=false;albShot();}}sndLoop(LP_WIND,SND_Wind,.55f);}
		if(xShake>0&&!ms){s32 a=(s32)(xShake*1900);shakeX=rx(-a,a);shakeY=rx(-a,a);}else shakeX=shakeY=0;
		V f=focusPoint();if(!ms&&gPtr.down){static const s32 W2[3]={FX(1.19),FX(.89),FX(.59)};s32 ex=W2[zoomI]*7/10,ey=W2[zoomI]*53/100;f.x=cl(f.x,p.w.x-ex,p.w.x+ex);f.y=cl(f.y,p.w.y-ey,p.w.y+ey);}camT=f;
		u32 tB=cpuGetTiming();paintFlush(prev,FR*56/100);u32 tC=cpuGetTiming();
		gBeginFrame();if(ms==M_FACE){if(faceOn)faceDraw();}else if(ms!=M_CAM&&ms!=M_ADJ&&ms!=M_ALBUM)worldDraw();if(!ms&&!xReplaying&&!sportOn())toolDraw();gEndFrame();if(!ms&&!fresh)menuTick();
		{u32 tD=cpuGetTiming();DBG[16]=(tA-prev)/560;DBG[17]=(tB-tA)/560;DBG[18]=(tC-tB)/560;DBG[19]=(tD-tC)/560;DBG[20]=tPh/560;DBG[21]=paintLeft();}
		// top screen: the score or the challenge
		{const char*h=ms||xReplaying?0:xHud();int m=!h?0:xGame()==3||(xGame()==2&&!xPaused)?2:1;fullView=!ms&&(sportOn()||xPaused);if(m!=hm||(h&&strcmp(h,hb))){if(m!=hm&&!ms){if(hm)topHud(0,hm==1);if(m==1||hm==1){topGame();lhp=-1;lbl=lair=-9;if(m==1&&!sportOn())selTool(tool);}}if(h){strcpy(hb,h);topHud(h,m==1);}if(!ms)hm=m;}}
		if(sportOn())OAM_SUB[0]=0x200;
		if(!wasTitle&&!ms&&!sportOn()&&!xPaused){
			beat+=bpm*(1/3600.f);if(beat>=1)beat-=1;int b=beat<.35f&&alive?(int)((.35f-beat)*120):0;heartSet(256-b,!alive);
			sh+=(health*.96f-sh)*.13f;if(lag<sh)lag=sh;else lag+=(sh-lag)*.027f;bl+=(xBlood*.96f-bl)*.1f;int a=(int)(sh+.5f),l=(int)(lag+.5f);if(!alive&&dead<400)dead++;if(alive)dead=0;bool dm=dead>30;if(dead==31){topText(IT?"MORTO":"DEAD",IT?"START: nuova vittima":"START: new victim");nameT=300;}
			bool sb=opt.bleed&&opt.resist<2,drip=sb&&alive&&bleedRateF()>.6f&&(fcount&31)<20;int bq=sb?(int)(bl+.5f):-1,aq=xAir<99?(int)(xAir*.96f):-1;
			if(a!=lhp||l!=llag||dm!=ldead||bq!=lbl||aq!=lair||drip!=ldrip){topBar(a,l,!alive,dm,bq,aq,drip);lhp=a;llag=l;ldead=dm;lbl=bq;lair=aq;ldrip=drip;}
			if(nameT>0&&--nameT==0)topText(0,0);
			if(fcount%30==0){static u32 v0;u32 n=vblCount-v0;v0+=n;if(perf){char s[64];sprintf(s,"%d fps  cpu %d%%  max %d%%  %s",(int)((30*60+n/2)/(n?n:1)),(int)(avg/160),(int)(worst/10),isDSiMode()?"DSi":"DS");if(!hm)topPerf(s);worst=0;}}
		}
	}
}
