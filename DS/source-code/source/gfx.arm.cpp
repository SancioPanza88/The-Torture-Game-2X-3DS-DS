#include "g.h"
#include "menu.h"
#include "extra.h"
// bottom screen = main engine: BG0 3D, BG2 room bitmap, BG3 overlay. top screen = sub engine: zoomed capture of the bottom + text layer
static s32 zz;static int pid;static u32 curTex=~0u,curPal=~0u,curPoly=~0u;
bool capOn=true,hudIcons=true,fullView=false;int vbMissed,zoomI;V camT;int shakeX,shakeY;static s32 camX=128<<8,camY=96<<8;
#define TF_BODY (u32)(0|(5<<20)|(5<<23)|(7<<26))
#define TOOLO (AW*AH*2)
volatile u32 vblCount;static void onVbl(){vblCount++;}
#define TF_TOOL (u32)((TOOLO>>3)|(5<<20)|(4<<23)|(4<<26)|(1<<29))
#define FXO (TOOLO+(int)sizeof(asTools))
#define TF_FX (u32)((FXO>>3)|(4<<20)|(3<<23)|(6<<26))
#define SHO (FXO+(int)sizeof(asFx))
extern u16 SHT[6][64*24];
// six blocks of 4 KB, shared by the sprite pages (id = page, from 1) and by the strips of skin (id = 100 + strip)
#define NSLOT 6
struct Slot{s16 id,up;u32 use;};static Slot SL[NSLOT];static u32 gFr=9;s32 capX,capY,capP=171;
static int slotFor(int id){int b=0;for(int k=0;k<NSLOT;k++){if(SL[k].id==id){SL[k].use=gFr;return SL[k].up==2?-1:k;}if(SL[k].use<SL[b].use)b=k;}if(SL[b].use>=gFr)return -1;SL[b]={(s16)id,2,gFr};return -1;}
void sheetDirty(int k){for(int i=0;i<NSLOT;i++)if(SL[i].id==100+k&&!SL[i].up)SL[i].up=1;}
#define OVL ((u16*)0x06000000)
alignas(32) static u8 TOP[768*64];static int td0=24,td1=0;
static u16*const SUBT=(u16*)0x06200000,*const SUBM=(u16*)0x0620C000,*const SUBC=(u16*)0x06210000;
void gfxInit(){
	irqSet(IRQ_VBLANK,onVbl);powerOn(POWER_ALL);lcdMainOnBottom();
	vramSetBankA(VRAM_A_MAIN_BG_0x06020000);vramSetBankB(VRAM_B_LCD);vramSetBankC(VRAM_C_SUB_BG_0x06200000);vramSetBankD(VRAM_D_LCD);vramSetBankE(VRAM_E_MAIN_BG);vramSetBankF(VRAM_F_LCD);vramSetBankG(VRAM_G_LCD);vramSetBankH(VRAM_H_LCD);vramSetBankI(VRAM_I_SUB_SPRITE);
	dmaFillWords(0,VRAM_D,256*192*2);dmaFillWords(0,(void*)0x06200000,128*1024);dmaFillWords(0,OVL,65536);dmaFillWords(0,(void*)0x06600000,16384);
	dmaCopyWords(3,asTools,(u8*)VRAM_B+TOOLO,sizeof asTools);dmaCopyWords(3,asFx,(u8*)VRAM_B+FXO,sizeof asFx);dmaCopyHalfWords(3,asToolsPal,VRAM_F,512);for(int i=0;i<8;i++)((u16*)VRAM_F)[256+i]=0x7fff;dmaCopyHalfWords(3,asPagePal,(u8*)VRAM_F+1024,NPAGE*512);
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
	if(ok){int n=0;for(int k=0;k<NSLOT&&n<3;k++)if(SL[k].up){if(!n++)vramSetBankB(VRAM_B_LCD);int id=SL[k].id;if(id>=100)dmaCopyWords(3,SHT[id-100],(u8*)VRAM_B+SHO+k*4096,sizeof SHT[0]);else dmaCopyWords(3,asPage+(id-1)*4096,(u8*)VRAM_B+SHO+k*4096,4096);SL[k].up=0;}if(n){vramSetBankB(VRAM_B_TEXTURE_SLOT0);v=REG_VCOUNT;}}
	static int gl=39;if(ok&&glyphCh!=gl&&glyphCh<39){gl=glyphCh;vramSetBankB(VRAM_B_LCD);const SprD&S=FXS[X_Glyph];const MaskD&M=MSK[M_GLYPH+gl];u16*o=(u16*)((u8*)VRAM_B+FXO);for(int y=0;y<24;y++)for(int x=0;x<24;x+=2){u16 c=0;for(int k=0;k<2;k++){int a=x+k-12,b=y-12,sx=a*2+M.w/2,sy=b*2+M.h/2;int q=sx>=0&&sy>=0&&sx<M.w&&sy<M.h?asMask[M.off+sy*M.w+sx]>>3:0;c|=(q<<3)<<(8*k);}o[((S.y+y)*128+S.x+x)>>1]=c;}vramSetBankB(VRAM_B_TEXTURE_SLOT0);v=REG_VCOUNT;}
	if(ok&&dirty0<dirty1){int n=dirty1-dirty0,m=(211-v)*3;if(n>m)n=m;DC_FlushRange(COMP+dirty0*AW,n*AW*2);vramSetBankB(VRAM_B_LCD);dmaCopyWords(3,COMP+dirty0*AW,VRAM_B+dirty0*AW,n*AW*2);vramSetBankB(VRAM_B_TEXTURE_SLOT0);dirty0+=n;if(dirty0>=dirty1){dirty0=AH;dirty1=0;}}
	static int capAge;capAge=capOn?capAge+1:0;                       // the first capture after a menu is still on its way
	if(capOn&&ok&&capAge>1&&fullView){ // the whole room: two lines out of three
		capX=capY=0;capP=256;const u16*s=VRAM_D;u16*d=SUBC;for(int y=0;y<128;y++,d+=256){DMA3_SRC=(u32)(s+((y*3)>>1)*256);DMA3_DEST=(u32)d;DMA3_CR=DMA_COPY_WORDS|128;while(DMA3_CR&DMA_BUSY);}
		REG_BG2PA_SUB=256;REG_BG2PB_SUB=0;REG_BG2PC_SUB=0;REG_BG2PD_SUB=171;REG_BG2X_SUB=0;REG_BG2Y_SUB=0;REG_BG3PA_SUB=256;REG_BG3PB_SUB=0;REG_BG3PC_SUB=0;REG_BG3PD_SUB=171;REG_BG3X_SUB=0;REG_BG3Y_SUB=85;
	}else if(capOn&&ok&&capAge>1){
		static const s16 PA[3]={171,128,85},WW[3]={172,130,88},HH_[3]={129,97,65};static s32 pa=171;pa+=(PA[zoomI]-pa)/4?(PA[zoomI]-pa)/4:(PA[zoomI]>pa)-(PA[zoomI]<pa);
		int w=((256*pa)>>8)+3,h=((192*pa)>>8)+2;if(w>256)w=256;if(h>128)h=128;(void)WW;(void)HH_;s32 hw=128*pa,hh=96*pa;
		s32 tx=((camT.x+HWq)*9)>>5,ty=((HHq-camT.y)*9)>>5;camX+=(tx-camX)>>3;camY+=(ty-camY)>>3;camX=cl(camX,hw,65536-hw);camY=cl(camY,hh,49152-hh);
		s32 x0=cl(camX+shakeX,hw,65536-hw)-hw,y0=cl(camY+shakeY,hh,49152-hh)-hh;capX=x0;capY=y0;capP=pa;int ix=(x0>>8)&~1,iy=y0>>8;if(ix+w>256)w=256-ix;if(iy+h>192)h=192-iy;w=(w+1)&~1;
		const u16*s=VRAM_D+iy*256+ix;u16*d=SUBC;for(int y=0;y<h;y++,s+=256,d+=256){DMA3_SRC=(u32)s;DMA3_DEST=(u32)d;DMA3_CR=DMA_COPY_WORDS|(w>>1);while(DMA3_CR&DMA_BUSY);}
		s32 ox=x0-(ix<<8),oy=y0-(iy<<8);REG_BG2PA_SUB=pa;REG_BG2PB_SUB=0;REG_BG2PC_SUB=0;REG_BG2PD_SUB=pa;REG_BG2X_SUB=ox;REG_BG2Y_SUB=oy;REG_BG3PA_SUB=pa;REG_BG3PB_SUB=0;REG_BG3PC_SUB=0;REG_BG3PD_SUB=pa;REG_BG3X_SUB=ox+pa/2;REG_BG3Y_SUB=oy+pa/2;
	}
	if(td0<td1){DC_FlushRange(TOP+td0*2048,(td1-td0)*2048);dmaCopyWords(3,TOP+td0*2048,(u8*)SUBT+td0*2048,(td1-td0)*2048);td0=24;td1=0;}
	if(capOn)REG_DISPCAPCNT=DCAP_ENABLE|DCAP_MODE(0)|DCAP_SRC_A(0)|DCAP_SIZE(3)|DCAP_OFFSET(0)|DCAP_BANK(3);
}
// ---- 3D list --------------------------------------------------------------
void gBeginFrame(){gFr++;zz=64;pid=2;curTex=curPal=curPoly=~0u;}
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
	const SprD&S=SPR[id];if(S.pg){int k=slotFor(S.pg);if(k<0)return;state((u32)(((SHO+k*4096)>>3)|(3<<20)|(3<<23)|(4<<26)|(1<<29)),64+(S.pg-1)*32,attr(al));}else state(TF_TOOL,0,attr(al));GFX_COLOR=c;s32 w=S.w*64,h=S.h*64,l=-S.px*4,t=S.py*4;s32 a=mq(w,c0),b=mq(w,c1);if(b<=a)return;s32 x0=mq(l+a,sx),x1=mq(l+b,sx),y0=mq(t,sy),y1=mq(t-h,sy);
	quad(SX(p.x),SY(p.y),rot,x0,x1,y0,y1,(S.x*16)+(a>>2),S.y*16,(S.x*16)+(b>>2),(S.y+S.h)*16);}
ITCM_CODE void fxs(int id,V p,u16 rot,s32 w,s32 h,u32 c,int al){const SprD&S=FXS[id];state(TF_FX,32,attr(al>30?30:al));GFX_COLOR=c;s32 a=(w*9)>>8,b=(h*9)>>8;quad(SX(p.x),SY(p.y),rot,-a,a,b,-b,S.x*16,S.y*16,(S.x+S.w)*16,(S.y+S.h)*16);}
void line(V a,V b,s32 w,u32 c,int al){V d=b-a;s32 l=vlen(d);if(l<60)return;fxs(X_White,V{(a.x+b.x)/2,(a.y+b.y)/2},iatan2(d.y,d.x),l,w,c,al);}
ITCM_CODE void ropeQuad(V a,V b,V na,V nb,s32 u0,s32 u1,int al){
	const SprD&S=SPR[S_RopeMiddle];const s32 L=14563;state(TF_TOOL,0,attr(al));GFX_COLOR=0x7fff;s32 t=u0;while(t>=L){t-=L;}s32 len=u1-u0,done=0;if(len<30)return; // L = texture length in world units
	for(int g=0;g<24&&done<len;g++){s32 n=L-t;if(n>len-done)n=len-done;s32 f0=idiv64((s64)done<<16,len),f1=idiv64((s64)(done+n)<<16,len);V p=a+f0*(b-a),q=a+f1*(b-a),m0=na+f0*(nb-na),m1=na+f1*(nb-na);s32 ua=S.x*16+t*256/L,ub=S.x*16+(t+n)*256/L,v0=S.y*16,v1=(S.y+S.h)*16;
		GFX_BEGIN=GL_QUADS;vtx(ua,v0,SX(p.x+m0.x),SY(p.y+m0.y));vtx(ua,v1,SX(p.x-m0.x),SY(p.y-m0.y));vtx(ub,v1,SX(q.x-m1.x),SY(q.y-m1.y));vtx(ub,v0,SX(q.x+m1.x),SY(q.y+m1.y));done+=n;t+=n;if(t>=L)t=0;}
	zz+=4;}
ITCM_CODE void bodyPass(V off,bool sh,const s8*ord,int n){
	state(TF_BODY,0,sh?POLY_ALPHA(11)|POLY_CULL_NONE|POLY_ID(1):POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));GFX_COLOR=sh?0:0x7fff;bool tn=false;
	for(int k=0;k<n;k++){const Piece&q=P[ord[k]];if(q.nr<3)continue;const LimbD&L=LIMB[q.limb];s32 x[12],y[12],u[12],v[12];
		if(!sh){u32 tc;if(xTinted(ord[k],tc)){GFX_COLOR=(tc>>19&31)|(tc>>11&31)<<5|(tc>>3&31)<<10;tn=true;}else if(tn){GFX_COLOR=0x7fff;tn=false;}}const bool fl=xFlat(ord[k]);
		for(int j=0;j<q.nr;j++){V lr=q.r[j];if(fl){F2 e=xSquash(ord[k],{lr.x*(1/65536.f),lr.y*(1/65536.f)});lr={(s32)(e.x*65536),(s32)(e.y*65536)};}V w=wptS(ord[k],lr);x[j]=SX(w.x+off.x);y[j]=SY(w.y+off.y);u[j]=L.ax*16+(mq(q.r[j].x-(L.bx>>4),LSX[q.limb])>>4);v[j]=L.ay*16+(mq(q.r[j].y-(L.by>>4),LSC[q.limb])>>4);}
		if(q.nr==4){GFX_BEGIN=GL_QUADS;for(int j=0;j<4;j++)vtx(u[j],v[j],x[j],y[j]);}
		else{GFX_BEGIN=GL_TRIANGLES;for(int j=1;j<q.nr-1;j++){vtx(u[0],v[0],x[0],y[0]);vtx(u[j],v[j],x[j],y[j]);vtx(u[j+1],v[j+1],x[j+1],y[j+1]);}}
		if(!sh)zz+=4;}
	zz+=4;}
void bodyQuad(int l,const V*p,u32 c){const LimbD&L=LIMB[l];state(TF_BODY,0,POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));GFX_COLOR=c;GFX_BEGIN=GL_QUADS;s32 u0=L.ax*16,v0=L.ay*16,u1=(L.ax+L.aw)*16,v1=(L.ay+L.ah)*16;vtx(u0,v0,SX(p[0].x),SY(p[0].y));vtx(u1,v0,SX(p[1].x),SY(p[1].y));vtx(u1,v1,SX(p[2].x),SY(p[2].y));vtx(u0,v1,SX(p[3].x),SY(p[3].y));zz+=4;}
void pageQuad(int pg,int x,int y,int w,int h,V p,int al){int k=slotFor(pg);if(k<0)return;state((u32)(((SHO+k*4096)>>3)|(3<<20)|(3<<23)|(4<<26)|(1<<29)),64+(pg-1)*32,attr(al));GFX_COLOR=0x7fff;quad(SX(p.x),SY(p.y),0,-w*32,w*32,h*32,-h*32,x*16,y*16,(x+w)*16,(y+h)*16);}
// the head alone, for the face menu (seen through a hole in the overlay)
void faceDraw(){const LimbD&L=LIMB[L_HEAD];state(TF_BODY,0,POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));GFX_COLOR=0x7fff;const s32 w=38*64,h=w*L.ah/L.aw,X=210*64,Y=96*64;GFX_BEGIN=GL_QUADS;s32 u0=L.ax*16,v0=L.ay*16,u1=(L.ax+L.aw)*16,v1=(L.ay+L.ah)*16;vtx(u0,v0,X-w,Y+h);vtx(u1,v0,X+w,Y+h);vtx(u1,v1,X+w,Y-h);vtx(u0,v1,X-w,Y-h);zz+=4;}
// ---- bottom overlay (8 bit bitmap) ----------------------------------------
void sheetPoly(int k,const V*p,s32 u0,s32 u1,u16 c){k=slotFor(100+k);if(k<0)return;state((u32)(((SHO+k*4096)>>3)|(3<<20)|(2<<23)|(7<<26)),0,POLY_ALPHA(31)|POLY_CULL_NONE|POLY_ID(1));GFX_COLOR=c;GFX_BEGIN=GL_QUADS;vtx(u0,0,SX(p[0].x),SY(p[0].y));vtx(u0,24*16-1,SX(p[1].x),SY(p[1].y));vtx(u1,24*16-1,SX(p[2].x),SY(p[2].y));vtx(u1,0,SX(p[3].x),SY(p[3].y));zz+=4;}
bool faceOn,noOv;int glyphCh=39;
static inline void ovPix(int x,int y,u8 c){u16*p=OVL+((y*256+x)>>1);*p=x&1?(*p&0xff)|c<<8:(*p&0xff00)|c;}
static void ovRect(int x,int y,int w,int h,u8 c){for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)ovPix(i,j,c);}
static void ovIco(int id,int x,int y){const u8*s=asIco+id*784;for(int j=0;j<28;j++)for(int i=0;i<28;i++)ovPix(x+i,y+j,s[j*28+i]?s[j*28+i]:1);}
void ovIcons(){
	if(!hudIcons||sportOn())return;int t[2]={tool,tool==T_HAND?prevTool:T_HAND};for(int k=0;k<2;k++)ovIco(t[k],k?228:0,164);
	ovRect(29,171,198,21,0);if(colourTool(tool))for(int i=0,n=nSw(),st=n>9?19:21,x0=128-n*st/2;i<n;i++){int x=x0+i*st;ovRect(x,173,st-2,18,i==colIdx?UI_WHITE:UI_BLACK);ovRect(x+2,175,st-6,14,UI_SW+i);if(i==9)for(int k=0;k<11;k++){ovPix(x+3+k,187-k,UI_BLACK);ovPix(x+4+k,187-k,UI_GREY);}}
}
void ovGame(){static u32 z;z=0;DC_FlushRange(&z,4);dmaFillWords(0,OVL,49152);ovIcons();}
// ---- menus: drawn in main RAM, then copied
alignas(32) static u8 UIB[256*192];
void ovMenu(){DC_FlushRange(UIB,sizeof UIB);dmaCopyWords(3,UIB,OVL,sizeof UIB);}
enum{C_BG=1,C_BOX,C_SEL,C_LIGHT,C_BAR,C_BLACK};
static bool phMode;void uiBegin(bool photo){memset(UIB,photo?0:C_BG,sizeof UIB);faceOn=false;}
void uiBox(int x,int y,int w,int h,int st){u8 c=st==1?C_SEL:st==2?C_LIGHT:st==3?C_BAR:C_BOX;static const u8 IN[5]={4,2,1,1,0};for(int j=0;j<h;j++){int k=j<h-1-j?j:h-1-j,in=k<5?IN[k]:0;if(y+j<0||y+j>=192)continue;int a=x+in,b=x+w-in;if(a<0)a=0;if(b>256)b=256;if(b>a)memset(UIB+(y+j)*256+a,c,b-a);}}
int uiTextW(const char*s,int f){int w=0;while(*s)w+=GLY[f][(u8)*s++].adv;return w>>3;}
void uiText(int x,int y,const char*s,int f,int al,int c){int w=uiTextW(s,f);if(al==1)x-=w/2;else if(al==2)x-=w;if(phMode&&f==1&&y<20)memset(UIB,C_BLACK,256*17);int X=x<<3;
	for(;*s;s++){const GlyD&g=GLY[f][(u8)*s];const u8*d=asFont+g.off;int gx=X>>3,gy=y-g.top;for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++,d++)if(*d){int a=gx+i,b=gy+j;if(a<0||a>255||b<0||b>191)continue;u8&p=UIB[b*256+a];p=*d==3?8+c:16+((p>0&&p<7?p-1:p>=80?C_BOX-1:5)*8)+c*2+*d-1;}X+=g.adv;}}
void uiIcon(int id,int cx,int cy,int){const u8*s=asIco+id*784;for(int j=0;j<28;j++)for(int i=0;i<28;i++){u8 v=s[j*28+i];int a=cx-14+i,b=cy-14+j;if(v&&a>=0&&a<256&&b>=0&&b<192)UIB[b*256+a]=v;}}
void uiFace(int,int){for(int y=32;y<160;y++)memset(UIB+y*256+170,0,81);faceOn=true;}
#define PHV ((u16*)0x06040000)
void photoMode(bool on){if(on==phMode)return;phMode=on;if(on){vramSetBankD(VRAM_D_MAIN_BG_0x06040000);dmaFillWords(0,PHV,256*192*2);REG_BG2CNT=BG_BMP16_256x256|BG_BMP_BASE(16)|BG_PRIORITY(2);}else{REG_BG2CNT=BG_BMP16_256x256|BG_BMP_BASE(8)|BG_PRIORITY(2);vramSetBankD(VRAM_D_LCD);}}
ITCM_CODE static void phLine(u16*o,const u16*s,s32 u,s32 du,int w){for(int x=0;x<256;x+=2){u32 p=0;for(int k=0;k<2;k++,u+=du){u32 i=u>>12;u32 c=0x8842;if((int)i>=0&&(int)i<w){u32 v=s[i];c=(v>>11)|(v>>1&0x3E0)|(v&31)<<10|0x8000;}p|=c<<(16*k);}*(u32*)(o+x)=p;}}
static void uLine(int x0,int y0,int x1,int y1,int r,u8 c){int dx=x1-x0,dy=y1-y0,n=ab(dx)>ab(dy)?ab(dx):ab(dy);if(!n)n=1;for(int i=0;i<=n;i++){int x=x0+dx*i/n,y=y0+dy*i/n;for(int b=-r;b<=r;b++)for(int a=-r;a<=r;a++)if(a*a+b*b<=r*r+1&&x+a>=0&&x+a<256&&y+b>=0&&y+b<192)UIB[(y+b)*256+x+a]=c;}}
void uiPhoto(const Crop&c){photoMode(true);if(gPh.px){float k=cropK(c);s32 du=(s32)(k*4096),u0=(s32)((c.cx-(GX_-.5f)*k)*4096),v0=(s32)((c.cy-(GY_-.5f)*k)*4096);for(int y=0;y<192;y++){int v=(v0+y*du)>>12;if(v>=0&&v<gPh.h)phLine(PHV+y*256,gPh.px+v*gPh.w,u0,du,gPh.w);else for(int x=0;x<128;x++)((u32*)(PHV+y*256))[x]=0x88428842;}}
	if(ms==M_ALBUM)return;for(int p=0;p<2;p++)for(int i=0;i<40;i++){const P2f&a=FACEO[i],&b=FACEO[(i+1)%40];uLine(GX_+(int)((a.x-.5f)*GW_),GY_+(int)((a.y-.5f)*GH_),GX_+(int)((b.x-.5f)*GW_),GY_+(int)((b.y-.5f)*GH_),p?0:1,p?11:C_BLACK);}}
// ---- top text layer (tiles used as an 8 bit canvas in main RAM) -----------
static inline void tp(int x,int y,u8 c){TOP[((y>>3)*32+(x>>3))*64+(y&7)*8+(x&7)]=c;}
static void tr(int x,int y,int w,int h,u8 c){int e=x+w;for(int j=y;j<y+h;j++){u8*p=TOP+(j>>3)*2048+(j&7)*8;for(int i=x;i<e;){int n=8-(i&7);if(n>e-i)n=e-i;u8*q=p+(i>>3)*64+(i&7);i+=n;if(n==8){((u32*)q)[0]=((u32*)q)[1]=c*0x01010101u;}else while(n--)*q++=c;}}int a=y>>3,b=(y+h+7)>>3;if(a<td0)td0=a;if(b>td1)td1=b;}
static const u8 COV[4]={0,2,3,4};
static int tw(const char*s){return uiTextW(s,1);}
static void text(int x,int y,const char*s){int X=x<<3;while(*s){const GlyD&g=GLY[1][(u8)*s++];const u8*d=asFont+g.off;int gx=X>>3,gy=y-g.top;for(int j=0;j<g.h;j++)for(int i=0;i<g.w;i++,d++)if(*d&&gx+i>=0&&gx+i<256&&gy+j>=0&&gy+j<192)tp(gx+i,gy+j,COV[*d]);X+=g.adv;}}
void topTitle(){for(int y=0;y<192;y++)for(int x=0;x<256;x++)tp(x,y,asLogo[y*256+x]);td0=0;td1=24;OAM_SUB[0]=0x200;}
void topGame(){memset(TOP,0,sizeof TOP);td0=0;td1=24;}
void topBar(int hp,int lag,bool dead,bool msg,int bl,int air,bool drip){ // all 0..96, bl and air <0: hidden
	{bool b=bl>=0,a=air>=0;tr(30,21,90,8,b?1:0);if(b&&bl>0)tr(32,22,bl*86/96,5,bl<43?13:11);tr(122,20,8,9,0);if(b&&drip){tr(124,21,2,1,6);tr(123,22,4,2,6);tr(122,24,6,3,6);tr(123,27,4,1,6);}tr(30,30,90,8,a?1:0);if(a&&air>0)tr(32,31,air*86/96,5,12);}
	tr(30,9,100,12,1);if(lag>0)tr(32,11,lag,8,7);if(hp>0){tr(32,11,hp,8,6);tr(32,11,hp,2,9);}
	tr(134,6,122,18,0);if(dead&&msg){const char*m=IT?"MORTO":"DEAD";tr(134,6,tw(m)+8,17,1);text(137,18,m);}}
void topText(const char*name,const char*help){
	tr(0,144,256,48,0);if(!name)return;const char*ln[3];int n=0;static char buf[128];char*o=buf;const char*s=help;while(*s&&n<2){ln[n]=o;int w=0;const char*sp=0;char*os=0;while(*s){w+=GLY[1][(u8)*s].adv;if(w>(248<<3)&&sp){s=sp+1;o=os;break;}if(*s==' '){sp=s;os=o;}*o++=*s++;}*o++=0;n++;}
	int h=17+n*14,y=190-h;tr(0,y,256,h+2,1);tr(0,y,256,1,10);text(128-tw(name)/2,y+13,name);for(int i=0;i<n;i++)text(128-tw(ln[i])/2,y+27+i*14,ln[i]);}
void topHud(const char*s,bool top){int y=top?0:40;tr(0,y,256,19,0);if(!s)return;int w=tw(s)+12;if(w>256)w=256;tr(128-w/2,y,w,18,1);text(128-tw(s)/2,y+13,s);}
void topPerf(const char*s){tr(0,40,256,19,s?1:0);if(s)text(3,52,s);}
void heartSet(int sc,bool dead){OAM_SUB[0]=(u16)(0)|ATTR0_COLOR_256|ATTR0_ROTSCALE_DOUBLE|((240)&0xFF);OAM_SUB[1]=ATTR1_SIZE_32|((512-16)&0x1FF);OAM_SUB[2]=(dead?32:0)|ATTR2_PRIORITY(0);s16*m=(s16*)OAM_SUB;m[3]=sc;m[7]=0;m[11]=0;m[15]=sc;}
