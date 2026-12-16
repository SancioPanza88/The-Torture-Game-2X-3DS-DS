#include "game.h"
#include "data.h"
#include "menu.h"
#include "gen/pack.inc"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
// small fixed heaps: the kernel clears every page it maps, and the default is "all the memory there is"
extern "C"{u32 __stacksize__=0x40000;u32 __ctru_heap_size=8<<20;u32 __ctru_linear_heap_size=24<<20;}
Ptr gPtr;
static char tb[4][160];static int tbi;
static const char*L1(const char*s){ // utf-8 -> latin1 (font tables are indexed by latin1 code)
	char*o=tb[tbi=(tbi+1)&3];int n=0;while(*s&&n<158){u8 c=*s++;if(c==0xC3&&*s)c=(u8)(*s++)+0x40;o[n++]=c;}o[n]=0;return o;}
static const char*TT(const char*en,const char*it){return L1(IT?it:en);}
static Cam cam={0,0,130},bcam={0,0,80};static int zoomI=0;static const float ZOOM[3]={130,180,100};

static float timeNowR;static bool perf,quitReq,infoT=true;static float titleT,palT,nameT=3,beatPh,deadT,cpuAvg,fps=60;int prevTool=T_PISTOL;static bool stereoOK=true;
static bool btn(float x,float y,float w,float h,const Ptr&p){return p.press&&p.sx>=x&&p.sx<x+w&&p.sy>=y&&p.sy<y+h;}
static bool colourTool(int t){return t==T_BRUSHS||t==T_BRUSH||t==T_ROLLER||t==T_SPRAY||t==T_STENCIL;}
static void selTool(int t){if(t>=0&&t<T_COUNT)recentAdd(t);if(t!=T_HAND&&tool!=T_HAND)prevTool=tool;if(tool!=T_HAND)prevTool=tool;toolSelect(t);nameT=3.2f;}
static const int FSPR[ID_COUNT-T_COUNT]={S_PFace,S_PHead,S_IcBody,S_PHair,S_PSkin,S_PShirt,S_PPose,S_PRoom,S_IcHat,S_IcUndo,S_IcReplay,S_IcAlbum,S_PCam,S_PSave,S_PLoad,S_Wrench,S_IcSport,S_IcCup,S_IcDomino,S_IcWheel,S_IcSwap};
static void toolIcon(int t,float cx,float cy,float box,float a=1){
	int s=t>=T_COUNT?FSPR[t-T_COUNT]:toolSpr(t);const SpriteDef&d=gSpr[s];float rot=0,w=d.ww,h=d.wh;if(w/h>2.2f||h/w>2.2f){rot=PI/5;box*=1.28f;}float cs=fabsf(cosf(rot)),sn=fabsf(sinf(rot)),bw=w*cs+h*sn,bh=w*sn+h*cs,k=box/(bw>bh?bw:bh);if(s==S_PaintBrushSmall)k*=.8f;if(s==S_RopeMiddle)k*=.85f;
	float ox=(d.px-.5f)*w*k,oy=(d.py-.5f)*h*k;gSprite(s,cx+ox*cosf(rot)-oy*sinf(rot),cy+ox*sinf(rot)+oy*cosf(rot),rot,1,1,grey(1,a),B_PREMUL,k);
	if(t==T_ROLLER){const SpriteDef&b=gSpr[S_RollerBristlesPaint];const float*c=PCOL[colIdx%9];float lx=(-.188f)*k;gSprite(S_RollerBristlesPaint,cx+(d.px-.5f)*w*k*cosf(rot)-oy*sinf(rot)+lx*cosf(rot),cy+ox*sinf(rot)+oy*cosf(rot)+lx*sinf(rot),rot,1,1,col(c[0]*a,c[1]*a,c[2]*a,a),B_PREMUL,k);(void)b;}
	if(t==T_ADRE||t==T_ANES||t==T_BLOODSYR)gSprite(S_Disc,cx+box*.34f,cy-box*.32f,0,1,1,t==T_ADRE?col(.9f,.1f,.1f,a):t==T_BLOODSYR?col(.4f,.02f,.02f,a):col(.5f,.3f,.9f,a),B_PREMUL,8);
}
// ---------------------------------------------------------------- loading (RomFS, in slices, while the title is already up)
static int ldFd=-1,ldI;static u32 ldPos,ldDone;static bool loaded;static float bootMs,loadMs;
static bool loadSlice(u32 budget){
	if(ldFd<0){if(R_FAILED(romfsInit()))svcBreak(USERBREAK_PANIC);ldFd=open("romfs:/data.bin",O_RDONLY);if(ldFd<0)svcBreak(USERBREAK_PANIC);}
	while(budget&&ldI<NPACK){const PackE&e=PACK[ldI];u8*d=e.id<0?sndBuffer(e.size):gfxTexData(e.id);u32 n=e.size-ldPos;if(n>budget)n=budget;int r=d?read(ldFd,d+ldPos,n):0;if(r<=0){ldPos=0;ldI++;continue;}ldPos+=r;ldDone+=r;budget-=r;if(ldPos>=e.size){if(e.id>=0)gfxTexReady(e.id);ldI++;ldPos=0;}}
	if(ldI>=NPACK){close(ldFd);romfsExit();return true;}return false;
}
static const char*DIR3="sdmc:/3ds/TortureGame2X",*CFG="sdmc:/3ds/TortureGame2X/opzioni.bin",*FCF="sdmc:/3ds/TortureGame2X/faccia.bin";
struct CfgF{u32 magic;Opt o;Stats s;u32 shots;};struct CfgO{u32 magic;u8 o[13];Stats s;u32 shots;};struct CfgP{u32 magic;u8 o[28];Stats s;u32 shots;};struct CfgQ{u32 magic;u8 o[30];Stats s;u32 shots;}; /* CfgO: the options file of the previous version */ static u32 nShots;
static void mkdirs(){mkdir("sdmc:/3ds",0777);mkdir(DIR3,0777);}
static void cfgLoad(){FILE*f=fopen(CFG,"rb");CfgF c;if(f){if(fread(&c,sizeof c,1,f)==1&&c.magic==0x36544754){opt=c.o;stats=c.s;nShots=c.shots;}else if(c.magic==0x35544754){CfgQ o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,30);stats=o.s;nShots=o.shots;}}else if(c.magic==0x34544754){CfgP o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,28);stats=o.s;nShots=o.shots;}}else if(c.magic==0x33544754){CfgO o;rewind(f);if(fread(&o,sizeof o,1,f)==1){memcpy(&opt,o.o,13);stats=o.s;nShots=o.shots;}}fclose(f);}if(!faceLoad(FCF,gFace)){memset(gFace,0,sizeof gFace);opt.face=0;}IT=opt.it;sndMute=opt.mute;zoomI=opt.zoom%3;}
void platCfg(){IT=opt.it;sndMute=opt.mute;opt.zoom=zoomI;mkdirs();FILE*f=fopen(CFG,"wb");if(!f)return;CfgF c={0x36544754,opt,stats,nShots};fwrite(&c,sizeof c,1,f);fclose(f);}
// ---------------------------------------------------------------- text helper
static void wrap(const char*s,float cx,float y,float w,u32 c){char ln[160];int n=0;float cur=0;const char*p=s;float lh=16;char word[64];
	while(1){int k=0;while(*p&&*p!=' '&&k<62)word[k++]=*p++;word[k]=0;float ww=gTextW(0,word);if(n&&cur+ww>w){ln[n]=0;gText(0,cx,y,ln,c,1);y-=lh;n=0;cur=0;}if(n){ln[n++]=' ';cur+=gTextW(0," ");}memcpy(ln+n,word,k);n+=k;cur+=ww;if(!*p)break;p++;}
	if(n){ln[n]=0;gText(0,cx,y,ln,c,1);}}
// ---------------------------------------------------------------- menu drawing (DS coordinates, 1.25x)
#define U(v) ((v)*1.25f)
#define UY(y) (240-(y)*1.25f)
void uiBegin(bool photo){if(!photo)gRect(0,0,320,240,col(.03f,.028f,.03f,ms==M_PAL||ms==M_TITLE?.80f:.88f));}
void uiBox(int x,int y,int w,int h,int st){gRound(U(x),UY(y+h),U(w),U(h),st==UB_SEL?col(.60f,.06f,.05f,1):st==UB_LIGHT?col(1,1,1,.22f):st==UB_BAR?col(.10f,.10f,.11f,.97f):ms==M_CAM||ms==M_ADJ||ms==M_ALBUM?col(.08f,.08f,.09f,.85f):col(1,1,1,.12f),7);}
static u32 uc(int c){return c==1?grey(.82f,.9f):c==2?col(.9f,.15f,.1f,1):c==3?col(1,.82f,.35f,1):0xffffffff;}
void uiText(int x,int y,const char*s,int f,int al,int c){const char*q=L1(s);if(f==0){float w=gTextW(0,q);gTextK=w*.88f>57?57/w:.88f;gText(0,U(x),UY(y),q,uc(c),al);gTextK=1;return;}if(f==1&&(ms==M_CAM||ms==M_ADJ||ms==M_ALBUM)&&y<20)gRect(0,UY(16),320,20,col(0,0,0,.55f));gText(f==2?1:0,U(x),UY(y),q,uc(c),al);}
int uiTextW(const char*s,int f){return (int)(gTextW(f==2?1:0,L1(s))*.8f);}
void uiIcon(int id,int cx,int cy,int size){toolIcon(id,U(cx),UY(cy),U(size));}
static const void*phShown;static bool phNew=true;static float phS=1;
static void photoTex(){if(!phNew||!gPh.px)return;phNew=false;int m=gPh.w>gPh.h?gPh.w:gPh.h;phS=m>512?512.f/m:1;int w=(int)(gPh.w*phS),h=(int)(gPh.h*phS);u16*d=(u16*)gfxTexData(TX_PHOTO);int st=(int)(65536/phS);for(int y=0;y<h;y++){const u16*s=gPh.px+((y*st)>>16)*gPh.w;int yb=h-1-y,Y=511-yb,by=(Y>>3)*64,my=0;for(int b=0;b<3;b++)my|=((Y>>b)&1)<<(2*b+1);static u8 mx[8]={0,1,4,5,16,17,20,21};for(int x=0;x<w;x++)d[(by+(x>>3))*64+(my|mx[x&7])]=s[(x*st)>>16];}gfxTexReady(TX_PHOTO);}
void uiPhoto(const Crop&c){gRect(0,0,320,240,grey(.06f));if(!gPh.px)return;photoTex();float k=cropK(c)/1.25f,x0=U(GX_)-c.cx/k,x1=U(GX_)+(gPh.w-c.cx)/k,y1=UY(GY_)+c.cy/k,y0=UY(GY_)-(gPh.h-c.cy)/k;V2f p[4]={{x0,y0},{x1,y0},{x1,y1},{x0,y1}};gQuad(TX_PHOTO,M_TEX,B_PREMUL,p,0,0,gPh.w*phS/512,gPh.h*phS/512,0xffffffff);if(ms==M_ALBUM)return;
	for(int i=0;i<40;i++){const V2f&a=FACEO[i],&b=FACEO[(i+1)%40];float ax=U(GX_)+(a.x-.5f)*U(GW_),ay=UY(GY_)-(a.y-.5f)*U(GH_),bx=U(GX_)+(b.x-.5f)*U(GW_),by=UY(GY_)-(b.y-.5f)*U(GH_);gLine(ax,ay,bx,by,4.5f,col(0,0,0,.6f));gLine(ax,ay,bx,by,2.2f,col(1,.85f,.3f,1));}}
void uiFace(int cx,int cy){const LimbDef&L=LIMBS[L_HEAD];float w=U(78),h=w*L.ah/L.aw,x=U(cx)-w/2,y=UY(cy)-h/2;V2f p[4]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};gRound(x-10,y-10,w+20,h+20,col(0,0,0,.5f),8);gQuad(TX_SKIN0,M_TEX,B_PREMUL,p,L.ax/(float)BODY_TEX,L.ay/(float)BODY_TEX,(L.ax+L.aw)/(float)BODY_TEX,(L.ay+L.ah)/(float)BODY_TEX,0xffffffff);}
// ---------------------------------------------------------------- camera
static Handle camEv[2];static u32 camPart;static u16*camBuf;static bool camOn;
static const int CW=320,CH_=240;
bool platHasCam(){return true;}
static void camArm(){CAMU_SetReceiving(&camEv[0],camBuf,PORT_CAM1,CW*CH_*2,(s16)camPart);}
bool platCamOpen(int which){
	platCamClose();if(R_FAILED(camInit()))return false;camOn=true;if(!photoNew(CW,CH_))return false;if(!camBuf)camBuf=(u16*)linearAlloc(CW*CH_*2);if(!camBuf)return false;memset(camBuf,0,CW*CH_*2);
	u32 s=which?SELECT_OUT1:SELECT_IN1;Result r=CAMU_SetSize(s,SIZE_QVGA,CONTEXT_A);if(R_FAILED(r))return false;CAMU_SetOutputFormat(s,OUTPUT_RGB_565,CONTEXT_A);CAMU_FlipImage(s,which?FLIP_NONE:FLIP_HORIZONTAL,CONTEXT_A);CAMU_SetFrameRate(s,FRAME_RATE_30);CAMU_SetNoiseFilter(s,true);CAMU_SetAutoExposure(s,true);CAMU_SetAutoWhiteBalance(s,true);CAMU_SetTrimming(PORT_CAM1,false);
	if(R_FAILED(CAMU_GetMaxBytes(&camPart,CW,CH_)))return false;CAMU_SetTransferBytes(PORT_CAM1,camPart,CW,CH_);if(R_FAILED(CAMU_Activate(s)))return false;CAMU_GetBufferErrorInterruptEvent(&camEv[1],PORT_CAM1);CAMU_ClearBuffer(PORT_CAM1);CAMU_PlayShutterSound(SHUTTER_SOUND_TYPE_MOVIE);camArm();return R_SUCCEEDED(CAMU_StartCapture(PORT_CAM1));}
void platCamClose(){if(!camOn)return;camOn=false;CAMU_StopCapture(PORT_CAM1);bool busy=false;for(int i=0;i<20;i++){CAMU_IsBusy(&busy,PORT_CAM1);if(!busy)break;svcSleepThread(5000000);}CAMU_ClearBuffer(PORT_CAM1);CAMU_Activate(SELECT_NONE);for(Handle&h:camEv)if(h){svcCloseHandle(h);h=0;}camExit();}
bool platCamFrame(){ // polled once per frame, never waits
	if(!camOn)return false;if(camEv[1]&&svcWaitSynchronization(camEv[1],0)==0){if(camEv[0]){svcCloseHandle(camEv[0]);camEv[0]=0;}CAMU_ClearBuffer(PORT_CAM1);camArm();CAMU_StartCapture(PORT_CAM1);return false;}
	if(!camEv[0]||svcWaitSynchronization(camEv[0],0)!=0)return false;svcCloseHandle(camEv[0]);camEv[0]=0;GSPGPU_InvalidateDataCache(camBuf,CW*CH_*2);memcpy(gPh.px,camBuf,CW*CH_*2);phNew=true;camArm();return true;}
// ---------------------------------------------------------------- platform side of the menus
bool platSD(){return true;}const char*platRoot(){return "sdmc:/";}bool platCanQuit(){return true;}void platQuit(){quitReq=true;}void platClick(float v){snd(SND_Click,v);}
static bool sceneBack;bool sceneSave();bool sceneLoad(const u16*);void sceneAfter(const u16*);
static void albFlush();
void platVictim(bool room){albFlush();toolCancel();toolsReset();worldReset(room);static u32 last;if(stats.secs-last>90){last=stats.secs;platCfg();}}void platClean(){xClean();gfxResetSurfaces(false,true);}
void platFace(bool save){if(save){mkdirs();faceSave(FCF,gFace);}skinCompose(gFace);platVictim(false);}void platRoom(){roomApply(opt.room);gfxResetSurfaces(false,true);}
void platTool(int t){selTool(t);}void platPerf(){perf=!perf;}
static const char*SHORT[2][T_SPONGE+1]={{"Hand","Rope","Pistol","Shotgun","AK-47","Razor","Knife","Scalpel","Saw","Sword","Spikes","Stapler","Adrenal.","Anesth.","S. brush","Brush","Roller","Spray","Sponge"},{"Mano","Corda","Pistola","Fucile","AK-47","Lametta","Coltello","Bisturi","Sega","Spada","Spunton.","Punti","Adrenal.","Anest.","Pennell.","Pennello","Rullo","Spray","Spugna"}};
const char*platShort(int t,bool it){return t>T_SPONGE?xShort(t,it):SHORT[it][t];}
static u8*shotB;static void shotRow(int y,u8*o,void*){for(int x=0;x<400;x++){const u8*s=shotB+(x*240+(239-y))*3;o[x*3]=s[0];o[x*3+1]=s[1];o[x*3+2]=s[2];}}
int platShot(){mkdirs();char n[80];C3D_FrameSync();u16 w,h;u8*fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);shotB=(u8*)malloc(400*240*3);if(!shotB)return -1;GSPGPU_InvalidateDataCache(fb,400*240*3);memcpy(shotB,fb,400*240*3);snprintf(n,80,"%s/foto_%03lu.bmp",DIR3,(unsigned long)nShots+1);bool ok=bmpSave(n,400,240,shotRow,0);free(shotB);if(!ok)return -1;nShots++;platCfg();return nShots;}
bool platScene(bool save){mkdirs();if(save)return sceneSave();if(!sceneLoad(gFace))return false;IT=opt.it;sceneBack=true;return true;}
// ---------------------------------------------------------------- top screen: close-up of the victim
static void hudTop(float dt){
	gList(LS_HUDT,1);
	if(ms==M_TITLE){if(loaded)gRect(0,0,400,240,col(0,0,0,.72f));V2f p[4]={{200-LOGO_W/2.f,8},{200+LOGO_W/2.f,8},{200+LOGO_W/2.f,8+LOGO_H},{200-LOGO_W/2.f,8+LOGO_H}};gQuad(TX_LOGO,M_TEX,B_PREMUL,p,0,0,LOGO_W/256.f,LOGO_H/256.f,0xffffffff);gText(0,390,8,"3DS",grey(1,.45f),2);return;}
	const char*hud=xReplaying?0:xHud();if(hud&&ms!=M_PAUSE){const char*h=L1(hud);if(sportOn()||xPaused){bool b=gTextW(1,h)<300;float w=gTextW(b,h);gRound(200-w/2-10,b?204:212,w+20,b?30:22,col(0,0,0,.62f),8);gText(b,200,b?212:218,h,col(1,.86f,.4f,1),1);}else{float w=gTextW(0,h);gRound(392-w-12,208,w+12,20,col(0,0,0,.62f),6);gText(0,386,213,h,col(1,.86f,.4f,1),2);}}
	if(sportOn()||xPaused){if(nameT>0&&xPaused&&!ms){nameT-=dt;gText(1,200,24,L1(toolName(tool)),grey(1,clampf(nameT*2.5f,0,1)),1);gText(0,200,7,L1(toolHelp(tool)),grey(1,.9f*clampf(nameT*2.5f,0,1)),1);}if(perf){char s[64];snprintf(s,64,"%.0f fps  cpu %.1f  gpu %.1f",fps,cpuAvg,gGpuMs);gText(0,4,228,s,col(.6f,1,.6f,1));}return;}
	beatPh+=dt*bpm/60;float b=alive?expf(-6*fmodf(beatPh,1)):0,hs=.30f*(1+.16f*b);float hx=24,hy=216;
	gSprite(S_HealthBarHeart,hx+1,hy-2,0,hs,hs,col(0,0,0,.5f),B_PREMUL,100);gSprite(S_HealthBarHeart,hx,hy,0,hs,hs,alive?0xffffffff:grey(.3f,.9f),B_PREMUL,100);
	static float sh=100;sh+=(health-sh)*clampf(dt*8,0,1);static float lag=100;if(lag<sh)lag=sh;else lag+=(sh-lag)*clampf(dt*1.6f,0,1);const float W0=132;gRound(42,210,W0+4,13,col(0,0,0,.65f),5);if(lag>.5f)gRound(44,212,W0*lag/100,9,col(.95f,.8f,.6f,.6f),3);if(sh>.5f)gRound(44,212,b2Max(W0*sh/100,3.f),9,col(.62f+.2f*b,.03f,.03f,1),3);
	if(opt.bleed&&opt.resist<2){static float bl=100;bl+=(xBlood-bl)*clampf(dt*6,0,1);gRound(42,199,W0*.72f+4,9,col(0,0,0,.65f),4);if(bl>1)gRound(44,201,b2Max(W0*.72f*bl/100,3.f),5,bl<45?col(.75f,.12f+.2f*b,.05f,1):col(.42f,.02f,.05f,1),2);if(alive&&bleedRateF()>.6f&&fmodf(timeNow,.6f)<.4f)gSprite(S_Droplet,150,203,-PI/2,1,1,col(.75f,.03f,.03f,1),B_PREMUL,120);}   // blood left; the drop blinks while bleeding
	if(xAir<99){gRound(42,188,W0*.72f+4,9,col(0,0,0,.65f),4);if(xAir>1)gRound(44,190,W0*.72f*xAir/100,5,col(.35f,.65f,.95f,1),2);}
	if(nameT>0&&ms!=M_PAUSE){ // weapon name + how to use it, for a few seconds
		nameT-=dt;float a=clampf(nameT*2.5f,0,1);const char*nm=L1(toolName(tool)),*hp=L1(toolHelp(tool));bool two=gTextW(0,hp)>380;float y0=two?38:21,w=gTextW(1,nm),bw=w+58;
		gRect(0,0,400,y0,col(0,0,0,.62f*a));gRound(200-bw/2,y0+6,bw,28,col(0,0,0,.62f*a),8);toolIcon(tool,200-bw/2+21,y0+20,24,a);gText(1,200-bw/2+42+w/2,y0+13,nm,grey(1,a),1);wrap(hp,200,two?23:7,380,grey(1,.9f*a));}
	if(!alive){deadT+=dt;float a=clampf(deadT*1.5f,0,1);if(!xReplaying)gText(1,200,70,TT("DEAD","MORTO"),col(.8f,.05f,.05f,a*clampf(4.5f-deadT,0,1)),1);if(!hud)gText(0,44+W0+12,212,TT("START: new victim","START: nuova vittima"),grey(1,.75f*a));}else deadT=0;
	if(xReplaying&&fmodf(timeNowR+=dt,.8f)<.5f)gText(1,200,14,TT("REPLAY","REPLAY"),col(1,.25f,.2f,1),1);else if(xSlow<1&&!ms)gText(0,392,200,TT("slow motion","rallentatore"),grey(1,.8f),2);
	if(perf){char s[128];snprintf(s,128,"%.0f fps  cpu %.1f  gpu %.1f  box %d/%d  v%d c%d  %s  %.0f+%.0f ms",fps,cpuAvg,gGpuMs,nPieces,nLinks,gVerts,gCmds,sndBackend,bootMs,loadMs);gText(0,4,228,s,col(.6f,1,.6f,1));}
}
// ---------------------------------------------------------------- bottom screen: the whole room, touched directly
static const float IC=40;                                                  // corner icons
static int nSw(){return tool==T_STENCIL?10:9;}static void swatch(int i,float&x,float&y){int n=nSw();x=160+(i-(n-1)*.5f)*(n>9?23.f:25.f);y=22;}
static void hudBot(float prog){
	gList(LS_HUDB,0);
	if(!loaded){gRound(70,133,180,43,col(1,1,1,.10f),12);gText(0,160,155,TT("Loading...","Caricamento..."),grey(1,.8f),1);gRound(90,141,140,7,col(1,1,1,.15f),3);gRound(90,141,b2Max(7.f,140*prog),7,col(.75f,.08f,.06f,1),3);return;}
	if(ms){menuDraw();return;}
	if(sportOn()){gText(0,160,4,TT("START: pause","START: pausa"),grey(1,.55f),1);return;}
	gRound(2,2,IC,IC,col(0,0,0,.55f),8);toolIcon(tool,22,22,30);gRound(318-IC,2,IC,IC,col(0,0,0,.55f),8);toolIcon(tool==T_HAND?prevTool:T_HAND,298,22,28,.9f);
	if(colourTool(tool))for(int i=0;i<nSw();i++){float x,y;swatch(i,x,y);const float*c=PCOL[i];if(i==colIdx)gSprite(S_Disc,x,y,0,1,1,0xffffffff,B_PREMUL,23);gSprite(S_Disc,x,y,0,1,1,col(0,0,0,.7f),B_PREMUL,20);gSprite(S_Disc,x,y,0,1,1,col(c[0],c[1],c[2],1),B_PREMUL,18);if(i==9)toolIcon(T_SCALPEL,x,y,18);}
}
// ---------------------------------------------------------------- album of the victims: a ring of 60 pages on the SD card
struct AlbE{u32 magic;s32 cause,secs,body,name;u16 pic[48*80];};static const char*ALB="sdmc:/3ds/TortureGame2X/album.bin";static u32 albN;static bool albRd;static AlbE*albE;
static void albHead(){if(albRd)return;albRd=true;FILE*f=fopen(ALB,"rb");u32 h[2];if(f){if(fread(h,8,1,f)==1&&h[0]==0x31424c41)albN=h[1];fclose(f);}}
static void albShot(){if(!albE)albE=(AlbE*)malloc(sizeof(AlbE));if(!albE)return;u16 w,h;u8*fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);GSPGPU_InvalidateDataCache(fb,400*240*3);for(int y=0;y<48;y++)for(int x=0;x<80;x++){int r=0,g=0,b=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){const u8*s=fb+((x*5+i)*240+(239-(y*5+j)))*3;b+=s[0];g+=s[1];r+=s[2];}albE->pic[y*80+x]=(r>>7)<<11|(g>>6)<<5|b>>7;}
	albE->magic=0x45424c41;albE->cause=xAlb.cause;albE->secs=xAlb.secs;albE->body=xAlb.body;albE->name=xAlb.name;xAlb.ready=true;}
static void albFlush(){if(!xAlb.ready||!albE)return;xAlb.ready=false;albHead();mkdirs();FILE*f=fopen(ALB,"r+b");if(!f)f=fopen(ALB,"w+b");if(!f)return;u32 h[2]={0x31424c41,albN+1};if(fwrite(h,8,1,f)==1&&!fseek(f,8+(albN%60)*sizeof(AlbE),SEEK_SET)&&fwrite(albE,sizeof(AlbE),1,f)==1)albN++;fclose(f);}
int platAlbN(){albFlush();albHead();return albN>60?60:albN;}
bool platAlbGet(int i,AlbR&r){AlbE*e=(AlbE*)malloc(sizeof(AlbE));if(!e)return false;u32 k=(albN>60?albN-60:0)+i;FILE*f=fopen(ALB,"rb");bool ok=f&&!fseek(f,8+(k%60)*sizeof(AlbE),SEEK_SET)&&fread(e,sizeof(AlbE),1,f)==1&&e->magic==0x45424c41;if(f)fclose(f);if(ok&&photoNew(80,48)){memcpy(gPh.px,e->pic,sizeof e->pic);phNew=true;r.cause=e->cause;r.secs=e->secs;r.body=e->body;r.name=e->name;}else ok=false;free(e);return ok;}
const char*platName(int t){return toolName(t);}
// ---------------------------------------------------------------- undo: every few seconds the state goes to memory; the three painted layers are copied by the GPU
bool undoSave(int k);bool undoLoad(int k);static float undoAge[3]={-1,-1,-1};static float undoT;
static void undoTick(bool run){if(!run)return;for(float&a:undoAge)if(a>=0)a+=1/60.f;undoT+=1/60.f;if(undoT<3)return;undoT=0;int b=0;for(int k=0;k<3;k++)if(undoAge[k]<0){b=k;break;}else if(undoAge[k]>undoAge[b])b=k;if(undoSave(b))undoAge[b]=0;}
bool platUndo(){int b=-1;for(int k=0;k<3;k++)if(undoAge[k]>1.5f&&(b<0||undoAge[k]<undoAge[b]))b=k;if(b<0)return false;float a=undoAge[b];if(!undoLoad(b))return false;for(int k=0;k<3;k++)if(undoAge[k]>=0&&undoAge[k]<=a)undoAge[k]=-1;undoT=0;xAlb.t=0;xAlb.ready=false;return true;}
int main(){
	u64 tb0=svcGetSystemTick();osSetSpeedupEnable(true);gfxSetup();const double TK=1000.0/SYSCLOCK_ARM11;
	cfguInit();u8 lang=1;CFGU_GetSystemLanguage(&lang);cfguExit();opt.it=lang==CFG_LANGUAGE_IT;cfgLoad();srand((u32)svcGetSystemTick());
	loadSlice(PACK[0].size+PACK[1].size);                                     // font + logo only, then straight to the screen
	worldReset(true);toolsReset();cam.ppu=ZOOM[zoomI];u64 tprev=svcGetSystemTick();bool wasTouch=false,wasDown=false,armed=false;float sx=0,sy=0;int nf=0;u64 tf=tprev;float acc=0;
	while(aptMainLoop()&&!quitReq){
		u64 tn=svcGetSystemTick();float real=(float)((tn-tprev)*TK);tprev=tn;nf++;if(tn-tf>SYSCLOCK_ARM11/2){fps=nf*(float)SYSCLOCK_ARM11/(float)(tn-tf);nf=0;tf=tn;}
		if(!loaded&&bootMs>0&&loadSlice(192*1024)){loaded=true;skinCompose(gFace);if(opt.room)roomApply(opt.room);xRoom();gfxResetSurfaces(true,true);if(opt.mic&&!micOpen(true))opt.mic=0;sndInit();loadMs=(float)((svcGetSystemTick()-tb0)*TK)-bootMs;tprev=svcGetSystemTick();}
		hidScanInput();u32 kd=hidKeysDown(),kh=hidKeysHeld();touchPosition tp;hidTouchRead(&tp);bool t=(kh&KEY_TOUCH)!=0,tPress=t&&!wasTouch,tRel=!t&&wasTouch;wasTouch=t;if(t){sx=tp.px;sy=239-tp.py;}
		const float dt=1/60.f;gBegin();Ptr&p=gPtr;p.sx=sx;p.sy=sy;p.press=p.rel=p.mod=false;Ptr tchp=p;tchp.press=tPress;if(!t)armed=ms==M_NONE;   // a touch that closed a menu never reaches the room
		const int ms0=ms;
		if(ms){titleT+=dt;p.down=false;wasDown=false;if(loaded){auto mk=[](u32 k){u32 m=0;static const u32 M[13][2]={{KEY_A,MK_A},{KEY_B,MK_B},{KEY_X,MK_X},{KEY_Y,MK_Y},{KEY_L|KEY_ZL,MK_L},{KEY_R|KEY_ZR,MK_R},{KEY_DUP,MK_UP},{KEY_DDOWN,MK_DOWN},{KEY_DLEFT,MK_LEFT},{KEY_DRIGHT,MK_RIGHT},{KEY_START,MK_START},{KEY_SELECT,MK_SELECT},{0,0}};for(auto&q:M)if(k&q[0])m|=q[1];return m;};
				MIn in={t,tPress,tRel,(int)(sx*.8f),(int)((239-sy)*.8f),mk(kd),mk(kh)};menuRun(in);if(!ms){armed=false;nameT=b2Max(nameT,ms0==M_TITLE?3.2f:0.f);}if(ms==M_ADJ&&ms0!=M_ADJ)phNew=true;static float w0;if(gPh.w!=w0){w0=gPh.w;phNew=true;}}}
		else{
			if(xReplaying){if(kd&(KEY_A|KEY_B|KEY_START|KEY_TOUCH))xReplayStep(true);kd=0;tPress=false;tchp.press=false;armed=false;}if(!sportOn()&&(kd&KEY_SELECT)){xSlow=xSlow<1?1:.35f;snd(SND_Click,.6f);}if(!sportOn()&&(kd&KEY_Y)){zoomI=(zoomI+1)%3;platCfg();}
			if(kd&KEY_START){toolCancel();snd(SND_Click);menuOpen(M_PAUSE);}
			else if(!sportOn()&&((kd&KEY_X)||btn(0,0,IC+4,IC+4,tchp))){toolCancel();snd(SND_Click,.6f);menuOpen(M_PAL);}
			if(ms){armed=false;p.down=false;}
			else if(sportOn()){bool dn=t&&armed;p.press=dn&&!wasDown;p.rel=!dn&&wasDown;p.down=dn;wasDown=dn;p.w=V(bcam.x+(sx-159.5f)/bcam.ppu,bcam.y+(sy-119.5f)/bcam.ppu);circlePosition cp;hidCircleRead(&cp);
				xPad={(kh&(KEY_DRIGHT|KEY_A))?1.f:(kh&(KEY_DLEFT|KEY_Y))?-1.f:0,(kh&(KEY_DUP|KEY_X))?1.f:(kh&(KEY_DDOWN|KEY_B))?-1.f:0};if(abs(cp.dx)>30||abs(cp.dy)>30)xPad={cp.dx/150.f,cp.dy/150.f};XPtr q={p.down,p.press,p.rel,false,{p.w.x,p.w.y}};sportInput(q);}
			else{
				if(btn(316-IC,0,IC+4,IC+4,tchp)){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);armed=false;}
				else if(tPress&&colourTool(tool))for(int i=0;i<nSw();i++){float x,y;swatch(i,x,y);if(fabsf(sx-x)<12&&fabsf(sy-y)<16){colIdx=i;snd(SND_Click,.6f);armed=false;}}
				if(tool!=T_STENCIL&&colIdx>8)colIdx=0;
				bool dn=t&&armed;p.press=dn&&!wasDown;p.rel=!dn&&wasDown;p.down=dn;wasDown=dn;
				if(dn){if(tool==T_HAND&&(kd&(KEY_A|KEY_L|KEY_R|KEY_ZL|KEY_ZR)))p.mod=true;}
				else{if(tool==T_RCBOMB&&(kd&KEY_A))p.mod=true;if(kd&KEY_B){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);}bool dr=tool==T_DRONE||tool==T_HOOK;if(dr&&(kd&KEY_A))p.mod=true;if(kd&(KEY_R|KEY_ZR)){selTool(favNext(tool,1));snd(SND_Click,.6f);}if(kd&(KEY_L|KEY_ZL)){selTool(favNext(tool,-1));snd(SND_Click,.6f);}if(!dr&&(kd&KEY_DRIGHT)){selTool(tool+1);snd(SND_Click,.6f);}if(!dr&&(kd&KEY_DLEFT)){selTool(tool-1);snd(SND_Click,.6f);}}
				xPad={(kh&KEY_DRIGHT)?1.f:(kh&KEY_DLEFT)?-1.f:0,(kh&KEY_DUP)?1.f:(kh&KEY_DDOWN)?-1.f:0};{circlePosition cp;hidCircleRead(&cp);if(abs(cp.dx)>30||abs(cp.dy)>30)xPad={cp.dx/150.f,cp.dy/150.f};}
				if(tool==T_ROPE){if(kh&(KEY_DUP|KEY_DDOWN))ropeAdjust(((kh&KEY_DDOWN)?.5f:-.4f)*dt);}else if(tool==T_PARTS){if(kd&KEY_DUP)xSpare(1);if(kd&KEY_DDOWN)xSpare(-1);}else if(tool==T_STENCIL){if(kd&KEY_DUP)xStencil(1);if(kd&KEY_DDOWN)xStencil(-1);}else if(colourTool(tool)){if(kd&KEY_DUP)colIdx=(colIdx+1)%9;if(kd&KEY_DDOWN)colIdx=(colIdx+8)%9;}
				p.w=V(bcam.x+(sx-159.5f)/bcam.ppu,bcam.y+(sy-119.5f)/bcam.ppu);{F2 q=xDollMap({p.w.x,p.w.y},p.press,p.down);p.w=V(q.x,q.y);}if(xPaused){if((kd&KEY_A)||(p.press&&xTap({p.w.x,p.w.y}))){if(xPaused)chainGo();armed=false;wasDown=false;p.down=p.press=p.rel=false;}else if(chainTool(tool))toolStep(p,dt);else if(p.press){nameT=3.2f;snd(SND_Dull1,.5f);}}else if(!xReplaying)toolStep(p,dt);
			}
		}
		// fixed 60 Hz simulation; if a frame was missed, catch up with a second step so speed stays right
		bool run=!xPaused&&(ms==M_NONE||ms==M_PAL||ms==M_TITLE);if(loaded&&run){acc+=real/1000.f;if(acc>3*dt)acc=3*dt;int n=0;if(acc>=dt*.5f){n=1;acc-=dt;if(acc>=dt){n=2;acc-=dt;}}if(xReplaying){if(n)xReplayStep(false);}else for(int i=0;i<n;i++)worldStep(dt*xSlow);if(acc<-dt)acc=-dt;}
		physIt=cpuAvg>10?5:8;if(loaded)sndLoop(LP_WIND,SND_Wind,.55f);
		// top camera: stays on the victim, moves just enough to keep the stylus in view
		float z=sportOn()||xPaused?80:ZOOM[zoomI];cam.ppu+=(z-cam.ppu)*.12f;float hw=200/cam.ppu,hh=120/cam.ppu,mx=b2Max(HW-hw,0.f),my=b2Max(HH-hh,0.f);b2Vec2 f=focusPoint();if(!ms&&p.down){float ex=hw*.72f,ey=hh*.72f;f.x=clampf(f.x,p.w.x-ex,p.w.x+ex);f.y=clampf(f.y,p.w.y-ey,p.w.y+ey);}
		cam.x+=(clampf(f.x,-mx,mx)-cam.x)*.08f;cam.y+=(clampf(f.y,-my,my)-cam.y)*.08f;cam.x=clampf(cam.x,-mx,mx);cam.y=clampf(cam.y,-my,my);
		if(loaded)worldDraw();if(!ms&&!xReplaying&&!sportOn())toolDraw();menuTick();hudTop(dt);hudBot(ldDone/(float)PACK_TOTAL);
		Cam c1=cam,c2=bcam;if(xShake>0){float a=xShake*.09f;c1.x+=rf(-a,a);c1.y+=rf(-a,a);c2.x+=rf(-a,a);c2.y+=rf(-a,a);}
		float cpu=(float)((svcGetSystemTick()-tn)*TK)+gCpuMs;cpuAvg+=(cpu-cpuAvg)*.1f;   // includes last frame's command list building
		gPresent(c1,c2,osGet3DSliderState(),loaded&&ms!=M_CAM&&ms!=M_ADJ&&ms!=M_ALBUM);
		undoTick(ms==M_NONE&&loaded&&!xReplaying&&xGame()!=1&&!xPaused);if(xAlb.want){xAlb.want=false;albShot();}if(sceneBack){static int n;if(++n>=2){n=0;sceneBack=false;C3D_FrameSync();sceneAfter(gFace);}}
		if(bootMs==0)bootMs=(float)((svcGetSystemTick()-tb0)*TK);
	}
	albFlush();platCfg();toolCancel();micOpen(false);platCamClose();sndExit();C3D_Fini();gfxExit();return 0;
}
