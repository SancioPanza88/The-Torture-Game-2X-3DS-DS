#include "game.h"
#include "data.h"
#include "gen/pack.inc"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
// small fixed heaps: the kernel clears every page it maps, and the default is "all the memory there is"
extern "C"{u32 __stacksize__=0x40000;u32 __ctru_heap_size=4<<20;u32 __ctru_linear_heap_size=16<<20;}
Ptr gPtr;
static char tb[4][160];static int tbi;
static const char*L1(const char*s){ // utf-8 -> latin1 (font tables are indexed by latin1 code)
	char*o=tb[tbi=(tbi+1)&3];int n=0;while(*s&&n<158){u8 c=*s++;if(c==0xC3&&*s)c=(u8)(*s++)+0x40;o[n++]=c;}o[n]=0;return o;}
static const char*TT(const char*en,const char*it){return L1(IT?it:en);}
enum{G_TITLE,G_PLAY,G_PALETTE,G_PAUSE};
static int gs=G_TITLE;static Cam cam={0,0,130},bcam={0,0,80};static int zoomI=0;static const float ZOOM[3]={130,180,100};

static bool perf,quitReq,infoT=true;static float titleT,palT,nameT=3,beatPh,deadT,cpuAvg,fps=60;static int prevTool=T_PISTOL;static bool stereoOK=true;
static bool btn(float x,float y,float w,float h,const Ptr&p){return p.press&&p.sx>=x&&p.sx<x+w&&p.sy>=y&&p.sy<y+h;}
static bool colourTool(int t){return t==T_BRUSHS||t==T_BRUSH||t==T_ROLLER||t==T_SPRAY;}
static void selTool(int t){if(t!=T_HAND&&tool!=T_HAND)prevTool=tool;if(tool!=T_HAND)prevTool=tool;toolSelect(t);nameT=3.2f;}
static void toolIcon(int t,float cx,float cy,float box,float a=1){
	int s=toolSpr(t);const SpriteDef&d=gSpr[s];float rot=0,w=d.ww,h=d.wh;if(w/h>2.2f||h/w>2.2f){rot=PI/5;box*=1.28f;}float cs=fabsf(cosf(rot)),sn=fabsf(sinf(rot)),bw=w*cs+h*sn,bh=w*sn+h*cs,k=box/(bw>bh?bw:bh);if(s==S_PaintBrushSmall)k*=.8f;if(s==S_RopeMiddle)k*=.85f;
	float ox=(d.px-.5f)*w*k,oy=(d.py-.5f)*h*k;gSprite(s,cx+ox*cosf(rot)-oy*sinf(rot),cy+ox*sinf(rot)+oy*cosf(rot),rot,1,1,grey(1,a),B_PREMUL,k);
	if(t==T_ROLLER){const SpriteDef&b=gSpr[S_RollerBristlesPaint];const float*c=PCOL[colIdx];float lx=(-.188f)*k;gSprite(S_RollerBristlesPaint,cx+(d.px-.5f)*w*k*cosf(rot)-oy*sinf(rot)+lx*cosf(rot),cy+ox*sinf(rot)+oy*cosf(rot)+lx*sinf(rot),rot,1,1,col(c[0]*a,c[1]*a,c[2]*a,a),B_PREMUL,k);(void)b;}
	if(t==T_ADRE||t==T_ANES)gSprite(S_Disc,cx+box*.34f,cy-box*.32f,0,1,1,t==T_ADRE?col(.9f,.1f,.1f,a):col(.5f,.3f,.9f,a),B_PREMUL,8);
}
// ---------------------------------------------------------------- loading (RomFS, in slices, while the title is already up)
static int ldFd=-1,ldI;static u32 ldPos,ldDone;static bool loaded;static float bootMs,loadMs;
static bool loadSlice(u32 budget){
	if(ldFd<0){if(R_FAILED(romfsInit()))svcBreak(USERBREAK_PANIC);ldFd=open("romfs:/data.bin",O_RDONLY);if(ldFd<0)svcBreak(USERBREAK_PANIC);}
	while(budget&&ldI<NPACK){const PackE&e=PACK[ldI];u8*d=e.id<0?sndBuffer(e.size):gfxTexData(e.id);u32 n=e.size-ldPos;if(n>budget)n=budget;int r=d?read(ldFd,d+ldPos,n):0;if(r<=0){ldPos=0;ldI++;continue;}ldPos+=r;ldDone+=r;budget-=r;if(ldPos>=e.size){if(e.id>=0)gfxTexReady(e.id);ldI++;ldPos=0;}}
	if(ldI>=NPACK){close(ldFd);romfsExit();return true;}return false;
}
static const char*CFG="sdmc:/3ds/TortureGame2X.cfg";
static void cfgLoad(){FILE*f=fopen(CFG,"r");if(!f)return;int a,b,c,d;if(fscanf(f,"%d %d %d %d",&a,&b,&c,&d)==4){(void)a;IT=b&1;sndMute=c&1;zoomI=((unsigned)d)%3;}fclose(f);}
static void cfgSave(){mkdir("sdmc:/3ds",0777);FILE*f=fopen(CFG,"w");if(!f)return;fprintf(f,"%d %d %d %d\n",0,(int)IT,(int)sndMute,zoomI);fclose(f);}
// ---------------------------------------------------------------- text helper
static void wrap(const char*s,float cx,float y,float w,u32 c){char ln[160];int n=0;float cur=0;const char*p=s;float lh=13;char word[64];
	while(1){int k=0;while(*p&&*p!=' '&&k<62)word[k++]=*p++;word[k]=0;float ww=gTextW(0,word);if(n&&cur+ww>w){ln[n]=0;gText(0,cx,y,ln,c,1);y-=lh;n=0;cur=0;}if(n){ln[n++]=' ';cur+=gTextW(0," ");}memcpy(ln+n,word,k);n+=k;cur+=ww;if(!*p)break;p++;}
	if(n){ln[n]=0;gText(0,cx,y,ln,c,1);}}
// ---------------------------------------------------------------- top screen: close-up of the victim
static const char*SHORT[2][T_COUNT]={{"Hand","Rope","Pistol","Shotgun","AK-47","Razor","Knife","Scalpel","Saw","Sword","Spikes","Stapler","Adrenal.","Anesth.","S. brush","Brush","Roller","Spray","Sponge"},{"Mano","Corda","Pistola","Fucile","AK-47","Lametta","Coltello","Bisturi","Sega","Spada","Spunton.","Punti","Adrenal.","Anest.","Pennell.","Pennello","Rullo","Spray","Spugna"}};
static void hudTop(float dt){
	gList(LS_HUDT,1);
	if(gs==G_TITLE){if(loaded)gRect(0,0,400,240,col(0,0,0,.72f));V2f p[4]={{200-LOGO_W/2.f,8},{200+LOGO_W/2.f,8},{200+LOGO_W/2.f,8+LOGO_H},{200-LOGO_W/2.f,8+LOGO_H}};gQuad(TX_LOGO,M_TEX,B_PREMUL,p,0,0,LOGO_W/256.f,LOGO_H/256.f,0xffffffff);gText(0,390,8,"3DS",grey(1,.45f),2);return;}
	beatPh+=dt*bpm/60;float b=alive?expf(-6*fmodf(beatPh,1)):0,hs=.30f*(1+.16f*b);float hx=24,hy=216;
	gSprite(S_HealthBarHeart,hx+1,hy-2,0,hs,hs,col(0,0,0,.5f),B_PREMUL,100);gSprite(S_HealthBarHeart,hx,hy,0,hs,hs,alive?0xffffffff:grey(.3f,.9f),B_PREMUL,100);
	static float sh=100;sh+=(health-sh)*clampf(dt*8,0,1);static float lag=100;if(lag<sh)lag=sh;else lag+=(sh-lag)*clampf(dt*1.6f,0,1);const float W0=132;gRound(42,210,W0+4,13,col(0,0,0,.65f),5);if(lag>.5f)gRound(44,212,W0*lag/100,9,col(.95f,.8f,.6f,.6f),3);if(sh>.5f)gRound(44,212,b2Max(W0*sh/100,3.f),9,col(.62f+.2f*b,.03f,.03f,1),3);
	if(nameT>0&&gs!=G_PAUSE){ // weapon name + how to use it, for a few seconds
		nameT-=dt;float a=clampf(nameT*2.5f,0,1);const char*nm=L1(toolName(tool)),*hp=L1(toolHelp(tool));bool two=gTextW(0,hp)>380;float y0=two?33:20,w=gTextW(1,nm),bw=w+58;
		gRect(0,0,400,y0,col(0,0,0,.62f*a));gRound(200-bw/2,y0+6,bw,28,col(0,0,0,.62f*a),8);toolIcon(tool,200-bw/2+21,y0+20,24,a);gText(1,200-bw/2+42+w/2,y0+13,nm,grey(1,a),1);wrap(hp,200,two?20:7,380,grey(1,.9f*a));}
	if(!alive){deadT+=dt;float a=clampf(deadT*1.5f,0,1);gText(1,200,148,TT("DEAD","MORTO"),col(.8f,.05f,.05f,a*clampf(4.5f-deadT,0,1)),1);gText(0,44+W0+12,212,TT("START: new victim","START: nuova vittima"),grey(1,.75f*a));}else deadT=0;
	if(perf){char s[128];snprintf(s,128,"%.0f fps  cpu %.1f  gpu %.1f  box %d/%d  v%d c%d  %s  %.0f+%.0f ms",fps,cpuAvg,gGpuMs,nPieces,nLinks,gVerts,gCmds,sndBackend,bootMs,loadMs);gText(0,4,228,s,col(.6f,1,.6f,1));}
}
// ---------------------------------------------------------------- bottom screen: the whole room, touched directly
static void cell(int i,float&x,float&y,float&w,float&h){w=60;h=55;x=2+(i%5)*63.6f;y=2+(3-i/5)*59.3f;}
static int cellAt(float sx,float sy){for(int i=0;i<20;i++){float x,y,w,h;cell(i,x,y,w,h);if(sx>=x-1&&sx<x+w+2&&sy>=y-2&&sy<y+h+2)return i;}return -1;}
static const float IC=40;                                                  // corner icons
static void swatch(int i,float&x,float&y){x=64+i*25.f;y=22;}
static void hudBot(const Ptr&p,float prog){
	gList(LS_HUDB,0);
	if(gs==G_PLAY){
		gRound(2,2,IC,IC,col(0,0,0,.55f),8);toolIcon(tool,22,22,30);gRound(318-IC,2,IC,IC,col(0,0,0,.55f),8);toolIcon(tool==T_HAND?prevTool:T_HAND,298,22,28,.9f);
		if(colourTool(tool))for(int i=0;i<8;i++){float x,y;swatch(i,x,y);const float*c=PCOL[i];if(i==colIdx)gSprite(S_Disc,x,y,0,1,1,0xffffffff,B_PREMUL,23);gSprite(S_Disc,x,y,0,1,1,col(0,0,0,.7f),B_PREMUL,20);gSprite(S_Disc,x,y,0,1,1,col(c[0],c[1],c[2],1),B_PREMUL,18);}
	}else if(gs==G_PALETTE){
		gRect(0,0,320,240,col(0,0,0,.80f));
		for(int i=0;i<20;i++){float x,y,w,h;cell(i,x,y,w,h);bool s=i==tool;gRound(x,y,w,h,s?col(.62f,.06f,.05f,1):col(1,1,1,i==19?.22f:.10f),8);
			if(i<T_COUNT){toolIcon(i,x+w/2,y+h/2+6,33);gText(0,x+w/2,y+5,L1(SHORT[IT][i]),grey(1,s?1:.9f),1);}else{gSprite(S_IcCross,x+w/2,y+h/2+6,0,1,1,0xffffffff,B_PREMUL,.85f);gText(0,x+w/2,y+5,TT("Close","Chiudi"),0xffffffff,1);}}
	}else if(gs==G_PAUSE){
		gRect(0,0,320,240,col(0,0,0,.82f));gText(1,160,211,TT("PAUSE","PAUSA"),0xffffffff,1);
		static const char*EN[7]={"Resume","New victim","New victim + clean room","Clean room","Sound","Language: English","Quit"},*ITL[7]={"Riprendi","Nuova vittima","Nuova vittima + stanza pulita","Pulisci la stanza","Audio","Lingua: Italiano","Esci"};
		for(int i=0;i<7;i++){float y=172-i*28;gRound(40,y,240,25,i==0?col(.55f,.06f,.05f,.95f):col(1,1,1,.13f),8);char s[80];snprintf(s,80,"%s%s",L1(IT?ITL[i]:EN[i]),i==4?(sndMute?": OFF":": ON"):"");gText(0,160,y+8,s,0xffffffff,1);}
	}else if(gs==G_TITLE){
		if(loaded)gRect(0,0,320,240,col(0,0,0,.72f));gRound(70,133,180,43,loaded?col(.55f,.06f,.05f,.8f+.2f*sinf(titleT*3)):col(1,1,1,.10f),12);
		if(loaded)gText(1,160,147,TT("PLAY","GIOCA"),0xffffffff,1);else{gText(0,160,155,TT("Loading...","Caricamento..."),grey(1,.8f),1);gRound(90,141,140,7,col(1,1,1,.15f),3);gRound(90,141,b2Max(7.f,140*prog),7,col(.75f,.08f,.06f,1),3);}
		static const char*HE[5]={"L / R, D-pad: change tool   X: all tools","Touch: use tool   B: hand / last tool","Y: zoom (top screen)   SELECT: fps","A or R while dragging: hammer a nail","START: pause, new victim"},*HI[5]={"L / R, croce: cambia   X: tutte le armi","Tocco: usa strumento   B: mano / ultimo","Y: zoom (schermo alto)   SELECT: fps","A o R mentre trascini: pianta un chiodo","START: pausa, nuova vittima"};
		for(int i=0;i<5;i++)gText(0,160,102-i*17,L1(IT?HI[i]:HE[i]),grey(1,.88f),1);
	}
}
int main(){
	u64 tb0=svcGetSystemTick();osSetSpeedupEnable(true);gfxSetup();const double TK=1000.0/SYSCLOCK_ARM11;
	cfguInit();u8 lang=1;CFGU_GetSystemLanguage(&lang);cfguExit();IT=lang==CFG_LANGUAGE_IT;cfgLoad();srand((u32)svcGetSystemTick());
	loadSlice(PACK[0].size+PACK[1].size);                                     // font + logo only, then straight to the screen
	worldReset(true);toolsReset();cam.ppu=ZOOM[zoomI];u64 tprev=svcGetSystemTick();bool wasTouch=false,wasDown=false,armed=false;float sx=0,sy=0;int nf=0;u64 tf=tprev;float acc=0;
	while(aptMainLoop()&&!quitReq){
		u64 tn=svcGetSystemTick();float real=(float)((tn-tprev)*TK);tprev=tn;nf++;if(tn-tf>SYSCLOCK_ARM11/2){fps=nf*(float)SYSCLOCK_ARM11/(float)(tn-tf);nf=0;tf=tn;}
		if(!loaded&&bootMs>0&&loadSlice(192*1024)){loaded=true;gfxResetSurfaces(true,true);sndInit();loadMs=(float)((svcGetSystemTick()-tb0)*TK)-bootMs;tprev=svcGetSystemTick();}
		hidScanInput();u32 kd=hidKeysDown(),kh=hidKeysHeld();touchPosition tp;hidTouchRead(&tp);bool t=(kh&KEY_TOUCH)!=0,tPress=t&&!wasTouch;wasTouch=t;if(t){sx=tp.px;sy=239-tp.py;}
		const float dt=1/60.f;gBegin();Ptr&p=gPtr;p.sx=sx;p.sy=sy;p.press=p.rel=p.mod=false;Ptr tchp=p;tchp.press=tPress;if(!t)armed=gs==G_PLAY;   // a touch that closed a menu never reaches the room
		if(gs==G_TITLE){titleT+=dt;p.down=false;if(loaded&&((kd&(KEY_A|KEY_START))||btn(70,133,180,43,tchp))){gs=G_PLAY;nameT=3.2f;snd(SND_Click,1,0);}}
		else if(gs==G_PLAY){
			if(kd&KEY_SELECT)perf=!perf;if(kd&KEY_Y){zoomI=(zoomI+1)%3;cfgSave();}
			if(kd&KEY_START){gs=G_PAUSE;toolCancel();snd(SND_Click);}
			else if((kd&KEY_X)||btn(0,0,IC+4,IC+4,tchp)){gs=G_PALETTE;toolCancel();snd(SND_Click,.6f);}
			if(gs!=G_PLAY){armed=false;p.down=false;}
			else{
				if(btn(316-IC,0,IC+4,IC+4,tchp)){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);armed=false;}
				else if(tPress&&colourTool(tool))for(int i=0;i<8;i++){float x,y;swatch(i,x,y);if(fabsf(sx-x)<12.5f&&fabsf(sy-y)<16){colIdx=i;snd(SND_Click,.6f);armed=false;}}
				bool dn=t&&armed;p.press=dn&&!wasDown;p.rel=!dn&&wasDown;p.down=dn;wasDown=dn;
				if(dn){if(tool==T_HAND&&(kd&(KEY_A|KEY_L|KEY_R|KEY_ZL|KEY_ZR)))p.mod=true;}
				else{if(kd&KEY_B){selTool(tool==T_HAND?prevTool:T_HAND);snd(SND_Click,.6f);}if(kd&(KEY_DRIGHT|KEY_R)){selTool(tool+1);snd(SND_Click,.6f);}if(kd&(KEY_DLEFT|KEY_L)){selTool(tool-1);snd(SND_Click,.6f);}}
				if(tool==T_ROPE){if(kh&(KEY_DUP|KEY_DDOWN))ropeAdjust(((kh&KEY_DDOWN)?.5f:-.4f)*dt);}else if(colourTool(tool)){if(kd&KEY_DUP)colIdx=(colIdx+1)&7;if(kd&KEY_DDOWN)colIdx=(colIdx+7)&7;}
				p.w=V(bcam.x+(sx-159.5f)/bcam.ppu,bcam.y+(sy-119.5f)/bcam.ppu);toolStep(p,dt);
			}
		}
		else if(gs==G_PALETTE){p.down=false;wasDown=false;int s=-1;if(tPress)s=cellAt(sx,sy);if(kd&(KEY_X|KEY_B|KEY_A))s=19;
			int n=tool;if(kd&KEY_DRIGHT)n++;if(kd&KEY_DLEFT)n--;if(kd&KEY_DDOWN)n+=5;if(kd&KEY_DUP)n-=5;if(n!=tool&&n>=0&&n<T_COUNT){selTool(n);snd(SND_Click,.6f);}
			if(kd&KEY_START){gs=G_PAUSE;snd(SND_Click);}else if(s>=0){if(s<T_COUNT)selTool(s);snd(SND_Click);gs=G_PLAY;}}
		else{p.down=false;wasDown=false;int s=-1;if(tPress)for(int i=0;i<7;i++)if(btn(40,172-i*28,240,25,tchp))s=i;if(kd&(KEY_START|KEY_B))s=0;
			if(s>=0){snd(SND_Click);if(s<4)gs=G_PLAY;if(s==1||s==2){toolsReset();worldReset(s==2);}if(s==3)gfxResetSurfaces(false,true);if(s==4)sndMute=!sndMute;if(s==5)IT=!IT;if(s==6)quitReq=true;if(s==4||s==5)cfgSave();}}
		// fixed 60 Hz simulation; if a frame was missed, catch up with a second step so speed stays right
		if(loaded&&gs!=G_PAUSE){acc+=real/1000.f;if(acc>3*dt)acc=3*dt;int n=0;if(acc>=dt*.5f){n=1;acc-=dt;if(acc>=dt){n=2;acc-=dt;}}for(int i=0;i<n;i++)worldStep(dt);if(acc<-dt)acc=-dt;}
		physIt=cpuAvg>10?5:8;if(loaded)sndLoop(LP_WIND,SND_Wind,.55f);
		// top camera: stays on the victim, moves just enough to keep the stylus in view
		float z=ZOOM[zoomI];cam.ppu+=(z-cam.ppu)*.12f;float hw=200/cam.ppu,hh=120/cam.ppu,mx=b2Max(HW-hw,0.f),my=b2Max(HH-hh,0.f);b2Vec2 f=focusPoint();if(gs==G_PLAY&&p.down){float ex=hw*.72f,ey=hh*.72f;f.x=clampf(f.x,p.w.x-ex,p.w.x+ex);f.y=clampf(f.y,p.w.y-ey,p.w.y+ey);}
		cam.x+=(clampf(f.x,-mx,mx)-cam.x)*.08f;cam.y+=(clampf(f.y,-my,my)-cam.y)*.08f;cam.x=clampf(cam.x,-mx,mx);cam.y=clampf(cam.y,-my,my);
		if(loaded)worldDraw();if(gs==G_PLAY)toolDraw();hudTop(dt);hudBot(p,ldDone/(float)PACK_TOTAL);
		float cpu=(float)((svcGetSystemTick()-tn)*TK)+gCpuMs;cpuAvg+=(cpu-cpuAvg)*.1f;   // includes last frame's command list building
		gPresent(cam,bcam,osGet3DSliderState(),loaded);
		if(bootMs==0)bootMs=(float)((svcGetSystemTick()-tb0)*TK);
	}
	toolCancel();sndExit();C3D_Fini();gfxExit();return 0;
}
