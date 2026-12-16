#include "g.h"
// bottom screen = main engine: BG0 3D, BG2 room bitmap, BG3 overlay. top screen = sub engine: zoomed capture of the bottom + text layer
static s32 zz;static int pid;static u32 curTex=~0u,curPal=~0u,curPoly=~0u;
bool capOn=true,hudIcons=true;int vbMissed,zoomI;V camT;static s32 camX=128<<8,camY=96<<8;
#define TF_BODY (u32)(0|(5<<20)|(5<<23)|(7<<26))
#define TOOLO (AW*AH*2)
volatile u32 vblCount;static void onVbl(){vblCount++;}
#define TF_TOOL (u32)((TOOLO>>3)|(5<<20)|(4<<23)|(4<<26)|(1<<29))
#define TF_FX (u32)(((TOOLO+32768)>>3)|(3<<20)|(3<<23)|(6<<26))
#define OVL ((u16*)0x06000000)
alignas(32) static u8 TOP[768*64];static int td0=24,td1=0;
static u16*const SUBT=(u16*)0x06200000,*const SUBM=(u16*)0x0620C000,*const SUBC=(u16*)0x06210000;
void gfxInit(){
	irqSet(IRQ_VBLANK,onVbl);powerOn(POWER_ALL);lcdMainOnBottom();
	vramSetBankA(VRAM_A_MAIN_BG_0x06020000);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_SUB_BG_0x06200000);vramSetBankD(VRAM_D_LCD);vramSetBankE(VRAM_E_MAIN_BG);vramSetBankF(VRAM_F_LCD);vramSetBankG(VRAM_G_LCD);vramSetBankH(VRAM_H_LCD);vramSetBankI(VRAM_I_SUB_SPRITE);
	dmaFillWords(0,VRAM_D,256*192*2);dmaFillWords(0,(void*)0x06200000,128*1024);dmaFillWords(0,OVL,65536);dmaFillWords(0,(void*)0x06600000,16384);
	dmaCopyWords(3,asTools,(u8*)VRAM_B+TOOLO,32768);dmaCopyWords(3,asFx,(u8*)VRAM_B+TOOLO+32768,4096);dmaCopyHalfWords(3,asToolsPal,VRAM_F,512);for(int i=0;i<8;i++)((u16*)VRAM_F)[256+i]=0x7fff;
	vramSetBankB(VRAM_B_TEXTURE_SLOT0);vramSetBankF(VRAM_F_TEX_PALETTE_SLOT0);
	for(int i=0;i<256;i++){BG_PALETTE[i]=asUiPal[i];BG_PALETTE_SUB[i]=asTopPal[i];SPRITE_PALETTE_SUB[i]=asTopPal[i];}
	videoSetMode(MODE_5_3D|DISPLAY_BG2_ACTIVE|DISPLAY_BG3_ACTIVE);
	REG_BG0CNT=BG_PRIORITY(1);REG_BG2CNT=BG_BMP16_256x256|BG_BMP_BASE(8)|BG_PRIORITY(2);REG_BG3CNT=BG_BMP8_256x256|BG_BMP_BASE(0)|BG_PRIORITY(0);
	REG_BG2PA=256;REG_BG2PB=0;REG_BG2PC=0;REG_BG2PD=256;REG_BG2X=0;REG_BG2Y=0;REG_BG3PA=256;REG_BG3PB=0;REG_BG3PC=0;REG_BG3PD=256;REG_BG3X=0;REG_BG3Y=0;
	REG_BLDCNT=BLEND_ALPHA|BLEND_SRC_BG0|BLEND_DST_BG2|BLEND_DST_BACKDROP;REG_BLDALPHA=0x10;
	videoSetModeSub(MODE_5_2D|DISPLAY_BG1_ACTIVE|DISPLAY_BG2_ACTIVE|DISPLAY_BG3_ACTIVE|DISPLAY_SPR_ACTIVE|DISPLAY_SPR_1D);
	REG_BG1CNT_SUB=BG_32x32|BG_COLOR_256|BG_TILE_BASE(0)|BG_MAP_BASE(24)|BG_PRIORITY(0);REG_BG1HOFS_SUB=0;REG_BG1VOFS_SUB=0;REG_BG2CNT_SUB=BG_BMP16_256x256|BG_BMP_BASE(4)|BG_PRIORITY(1);REG_BG3CNT_SUB=BG_BMP16_256x256|BG_BMP_BASE(4)|BG_PRIORITY(2);
	for(int i=0;i<1024;i++)SUBM[i]=i<768?i:0;REG_BLDCNT_SUB=BLEND_ALPHA|BLEND_SRC_BG2|BLEND_DST_BG3;REG_BLDALPHA_SUB=8|8<<8;
	for(int i=0;i<128;i++){OAM_SUB[i*4]=0x200;OAM_SUB[i*4+1]=0;OAM_SUB[i*4+2]=0;}
	for(int d=0;d<2;d++){u16*o=(u16*)0x06600000+d*512;for(int y=0;y<24;y++)for(int x=0;x<17;x++){u8 v=asHeart[y*17+x];if(v&&d)v=2;if(!v)continue;int X=x+7,Y=y+4,k=((Y>>3)*4+(X>>3))*64+(Y&7)*8+(X&7);u16 h=o[k>>1];o[k>>1]=k&1?(h&0xff)|v<<8:(h&0xff00)|v;}}
	glInit();glEnable(GL_TEXTURE_2D|GL_BLEND|GL_ANTIALIAS);glClearColor(0,0,0,0);glClearPolyID(63);glClearDepth(0x7FFF);glViewport(0,0,255,191);
	MATRIX_CONTROL=GL_PROJECTION;static const m4x4 m={{2048,0,0,0, 0,-2731,0,0, 0,0,-1024,0, -4096,4096,4096,4096}};glLoadMatrix4x4(&m);MATRIX_CONTROL=GL_TEXTURE;glLoadIdentity();MATRIX_CONTROL=GL_MODELVIEW;glLoadIdentity();
	GFX_TOON_TABLE[0]=0;
}
// ---- once per frame, right after vblank starts ----------------------------
ITCM_CODE void vblankWork(){
	int v=REG_VCOUNT;bool ok=v>=192&&v<200;
	if(ok&&dirty0<dirty1){int n=dirty1-dirty0,m=(211-v)*3;if(n>m)n=m;DC_FlushRange(COMP+dirty0*AW,n*AW*2);vramSetBankB(VRAM_B_LCD);dmaCopyWords(3,COMP+dirty0*AW,VRAM_B+dirty0*AW,n*AW*2);vramSetBankB(VRAM_B_TEXTURE_SLOT0);dirty0+=n;if(dirty0>=dirty1){dirty0=AH;dirty1=0;}}
	if(capOn&&ok){
		static const s16 PA[3]={171,128,85},WW[3]={172,130,88},HH_[3]={129,97,65};static s32 pa=171;pa+=(PA[zoomI]-pa)/4?(PA[zoomI]-pa)/4:(PA[zoomI]>pa)-(PA[zoomI]<pa);
		int w=((256*pa)>>8)+3,h=((192*pa)>>8)+2;if(w>256)w=256;if(h>128)h=128;(void)WW;(void)HH_;s32 hw=128*pa,hh=96*pa;
		s32 tx=((camT.x+HWq)*9)>>5,ty=((HHq-camT.y)*9)>>5;camX+=(tx-camX)>>3;camY+=(ty-camY)>>3;camX=cl(camX,hw,65536-hw);camY=cl(camY,hh,49152-hh);
		s32 x0=camX-hw,y0=camY-hh;int ix=(x0>>8)&~1,iy=y0>>8;if(ix+w>256)w=256-ix;if(iy+h>192)h=192-iy;w=(w+1)&~1;
		const u16*s=VRAM_D+iy*256+ix;u16*d=SUBC;for(int y=0;y<h;y++,s+=256,d+=256){DMA3_SRC=(u32)s;DMA3_DEST=(u32)d;DMA3_CR=DMA_COPY_WORDS|(w>>1);while(DMA3_CR&DMA_BUSY);}
		s32 ox=x0-(ix<<8),oy=y0-(iy<<8);REG_BG2PA_SUB=pa;REG_BG2PB_SUB=0;REG_BG2PC_SUB=0;REG_BG2PD_SUB=pa;REG_BG2X_SUB=ox;REG_BG2Y_SUB=oy;REG_BG3PA_SUB=pa;REG_BG3PB_SUB=0;REG_BG3PC_SUB=0;REG_BG3PD_SUB=pa;REG_BG3X_SUB=ox+pa/2;REG_BG3Y_SUB=oy+pa/2;
	}
	if(td0<td1){DC_FlushRange(TOP+td0*2048,(td1-td0)*2048);dmaCopyWords(3,TOP+td0*2048,(u8*)SUBT+td0*2048,(td1-td0)*2048);td0=24;td1=0;}
	if(capOn)REG_DISPCAPCNT=DCAP_ENABLE|DCAP_MODE(0)|DCAP_SRC_A(0)|DCAP_SIZE(3)|DCAP_OFFSET(0)|DCAP_BANK(3);
}
// ---- 3D list --------------------------------------------------------------
void gBeginFrame(){zz=64;pid=2;curTex=curPal=curPoly=~0u;}
void gEndFrame(){GFX_FLUSH=1;}
static inline void state(u32 t,u32 p,u32 a){if(t!=curTex){GFX_TEX_FORMAT=t;curTex=t;}if(p!=curPal){GFX_PAL_FORMAT=p;curPal=p;}if(a!=curPoly){GFX_POLY_FORMAT=a;curPoly=a;}}
static inline void vtx(s32 u,s32 v,s32 x,s32 y){GFX_TEX_COORD=(v<<16)|(u&0xFFFF);GFX_VERTEX16=(y<<16)|(x&0xFFFF);GFX_VERTEX16=zz;}
#define SX(x) ((((x)+HWq)*9)>>7)
#define SY(y) (((HHq-(y))*9)>>7)
static inline u32 attr(int al){if(al>=31)return POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1);if(++pid>62)pid=2;return POLY_ALPHA(al<1?1:al)|POLY_CULL_NONE|POLY_ID(pid);}
ITCM_CODE static void quad(s32 x,s32 y,u16 rot,s32 l,s32 r,s32 t,s32 b,s32 u0,s32 v0,s32 u1,s32 v1){ // offsets in 1/64 px, t/b upwards
	s32 c=fcos(rot),s=fsin(rot);s32 lc=mq(l,c),ls=mq(l,s),rc=mq(r,c),rs=mq(r,s),tc=mq(t,c),ts=mq(t,s),bc=mq(b,c),bs=mq(b,s);
	GFX_BEGIN=GL_QUADS;vtx(u0,v0,x+lc-ts,y-ls-tc);vtx(u0,v1,x+lc-bs,y-ls-bc);vtx(u1,v1,x+rc-bs,y-rs-bc);vtx(u1,v0,x+rc-ts,y-rs-tc);zz+=4;}
ITCM_CODE void spr(int id,V p,u16 rot,s32 sx,s32 sy,u32 c,int al,s32 c0,s32 c1){
	const SprD&S=SPR[id];state(TF_TOOL,0,attr(al));GFX_COLOR=c;s32 w=S.w*64,h=S.h*64,l=-S.px*4,t=S.py*4;s32 a=mq(w,c0),b=mq(w,c1);if(b<=a)return;s32 x0=mq(l+a,sx),x1=mq(l+b,sx),y0=mq(t,sy),y1=mq(t-h,sy);
	quad(SX(p.x),SY(p.y),rot,x0,x1,y0,y1,(S.x*16)+(a>>2),S.y*16,(S.x*16)+(b>>2),(S.y+S.h)*16);}
ITCM_CODE void fxs(int id,V p,u16 rot,s32 w,s32 h,u32 c,int al){const SprD&S=FXS[id];state(TF_FX,32,attr(al>30?30:al));GFX_COLOR=c;s32 a=(w*9)>>8,b=(h*9)>>8;quad(SX(p.x),SY(p.y),rot,-a,a,b,-b,S.x*16,S.y*16,(S.x+S.w)*16,(S.y+S.h)*16);}
void line(V a,V b,s32 w,u32 c,int al){V d=b-a;s32 l=vlen(d);if(l<60)return;fxs(X_White,V{(a.x+b.x)/2,(a.y+b.y)/2},iatan2(d.y,d.x),l,w,c,al);}
ITCM_CODE void ropeQuad(V a,V b,V na,V nb,s32 u0,s32 u1,int al){
	const SprD&S=SPR[S_RopeMiddle];const s32 L=14563;state(TF_TOOL,0,attr(al));GFX_COLOR=0x7fff;s32 t=u0;while(t>=L){t-=L;}s32 len=u1-u0,done=0;if(len<30)return; // L = texture length in world units
	for(int g=0;g<24&&done<len;g++){s32 n=L-t;if(n>len-done)n=len-done;s32 f0=idiv64((s64)done<<16,len),f1=idiv64((s64)(done+n)<<16,len);V p=a+f0*(b-a),q=a+f1*(b-a),m0=na+f0*(nb-na),m1=na+f1*(nb-na);s32 ua=S.x*16+t*256/L,ub=S.x*16+(t+n)*256/L,v0=S.y*16,v1=(S.y+S.h)*16;
		GFX_BEGIN=GL_QUADS;vtx(ua,v0,SX(p.x+m0.x),SY(p.y+m0.y));vtx(ua,v1,SX(p.x-m0.x),SY(p.y-m0.y));vtx(ub,v1,SX(q.x-m1.x),SY(q.y-m1.y));vtx(ub,v0,SX(q.x+m1.x),SY(q.y+m1.y));done+=n;t+=n;if(t>=L)t=0;}
	zz+=4;}
ITCM_CODE void bodyPass(V off,bool sh,const s8*ord,int n){
	state(TF_BODY,0,sh?POLY_ALPHA(11)|POLY_CULL_NONE|POLY_ID(1):POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));GFX_COLOR=sh?0:0x7fff;
	for(int k=0;k<n;k++){const Piece&q=P[ord[k]];if(q.nr<3)continue;const LimbD&L=LIMB[q.limb];s32 x[12],y[12],u[12],v[12];
		for(int j=0;j<q.nr;j++){V w=wptS(ord[k],q.r[j]);x[j]=SX(w.x+off.x);y[j]=SY(w.y+off.y);u[j]=L.ax*16+(((q.r[j].x-(L.bx>>4))*9)>>8);v[j]=L.ay*16+(((q.r[j].y-(L.by>>4))*9)>>8);}
		if(q.nr==4){GFX_BEGIN=GL_QUADS;for(int j=0;j<4;j++)vtx(u[j],v[j],x[j],y[j]);}
		else{GFX_BEGIN=GL_TRIANGLES;for(int j=1;j<q.nr-1;j++){vtx(u[0],v[0],x[0],y[0]);vtx(u[j],v[j],x[j],y[j]);vtx(u[j+1],v[j+1],x[j+1],y[j+1]);}}
		if(!sh)zz+=4;}
	zz+=4;}
// ---- bottom overlay (8 bit bitmap) ----------------------------------------
static inline void ovPix(int x,int y,u8 c){u16*p=OVL+((y*256+x)>>1);*p=x&1?(*p&0xff)|c<<8:(*p&0xff00)|c;}
static void ovRect(int x,int y,int w,int h,u8 c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)ovPix(i,j,c);}
static void ovBlit(const u8*s,int st,int x,int y,int w,int h){for(int j=0;j<h;j++)for(int i=0;i<w;i++)ovPix(x+i,y+j,s[j*st+i]);}
static void ovClear(){static u32 z;z=0;DC_FlushRange(&z,4);dmaFillWords(0,OVL,49152);}
void ovIcons(){
	if(!hudIcons)return;int t[2]={tool,tool==T_HAND?prevTool:T_HAND};for(int k=0;k<2;k++){int x=k?228:0;ovRect(x,164,28,28,UI_GREY);ovBlit(asIco+t[k]*1024+3*32+3,32,x+1,165,26,26);}
	ovRect(30,172,196,20,0);if(colourTool(tool))for(int i=0;i<8;i++){int x=33+i*24;ovRect(x,173,22,18,i==colIdx?UI_WHITE:UI_BLACK);ovRect(x+2,175,18,14,UI_SW+i);}
}
static const u8*gridImg(int s){return IT?(s?asGrid11:asGrid10):(s?asGrid01:asGrid00);}
void gridHi(int i){int x=1+(i%5)*51,y=1+(i/5)*48;const u8*s=gridImg(1)+y*256+x;ovBlit(s,256,x,y,49,46);}
void overlay(int k){
	const u8*s=k==OV_GRID?gridImg(0):k==OV_TITLE?(IT?asTitle1:asTitle0):k==OV_PAUSE?(IT?(sndMute?asPause11:asPause10):(sndMute?asPause01:asPause00)):0;
	if(s){dmaCopyWords(3,s,OVL,49152);if(k==OV_GRID)gridHi(tool);}else{ovClear();ovIcons();}
}
// ---- top text layer (tiles used as an 8 bit canvas in main RAM) -----------
static inline void tp(int x,int y,u8 c){TOP[((y>>3)*32+(x>>3))*64+(y&7)*8+(x&7)]=c;}
static void tr(int x,int y,int w,int h,u8 c){int e=x+w;for(int j=y;j<y+h;j++){u8*p=TOP+(j>>3)*2048+(j&7)*8;for(int i=x;i<e;){int n=8-(i&7);if(n>e-i)n=e-i;u8*q=p+(i>>3)*64+(i&7);i+=n;if(n==8){((u32*)q)[0]=((u32*)q)[1]=c*0x01010101u;}else while(n--)*q++=c;}}int a=y>>3,b=(y+h+7)>>3;if(a<td0)td0=a;if(b>td1)td1=b;}
static const u8 COV[4]={0,2,3,4};
static int tw(const char*s){int w=0;while(*s)w+=GLY[(u8)*s++].adv;return w>>4;}
static void text(int x,int y,const char*s){int X=x<<4;while(*s){const GlyD&g=GLY[(u8)*s++];const u8*d=asFont+g.off;int gx=X>>4,gy=y-g.top;for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++,d++)if(*d&&gx+i>=0&&gx+i<256&&gy+j>=0&&gy+j<192)tp(gx+i,gy+j,COV[*d]);X+=g.adv;}}
void topTitle(){for(int y=0;y<192;y++)for(int x=0;x<256;x++)tp(x,y,asLogo[y*256+x]);td0=0;td1=24;OAM_SUB[0]=0x200;}
void topGame(){memset(TOP,0,sizeof TOP);td0=0;td1=24;}
void topBar(int hp,int lag,bool dead,bool msg){ // hp, lag: 0..96
	tr(30,9,100,12,1);if(lag>0)tr(32,11,lag,8,7);if(hp>0){tr(32,11,hp,8,6);tr(32,11,hp,2,9);}
	tr(134,6,122,18,0);if(dead&&msg){const char*m=IT?"MORTO":"DEAD";tr(134,6,tw(m)+8,17,1);text(137,18,m);}}
void topText(const char*name,const char*help){
	tr(0,144,256,48,0);if(!name)return;const char*ln[3];int n=0;static char buf[128];char*o=buf;const char*s=help;while(*s&&n<2){ln[n]=o;int w=0;const char*sp=0;char*os=0;while(*s){w+=GLY[(u8)*s].adv;if(w>(248<<4)&&sp){s=sp+1;o=os;break;}if(*s==' '){sp=s;os=o;}*o++=*s++;}*o++=0;n++;}
	int h=17+n*14,y=190-h;tr(0,y,256,h+2,1);tr(0,y,256,1,10);text(128-tw(name)/2,y+13,name);for(int i=0;i<n;i++)text(128-tw(ln[i])/2,y+27+i*14,ln[i]);}
void topPerf(const char*s){tr(0,24,256,19,s?1:0);if(s)text(3,36,s);}
void heartSet(int sc,bool dead){OAM_SUB[0]=(u16)(0)|ATTR0_COLOR_256|ATTR0_ROTSCALE_DOUBLE|((240)&0xFF);OAM_SUB[1]=ATTR1_SIZE_32|((512-16)&0x1FF);OAM_SUB[2]=(dead?32:0)|ATTR2_PRIORITY(0);s16*m=(s16*)OAM_SUB;m[3]=sc;m[7]=0;m[11]=0;m[15]=sc;}
