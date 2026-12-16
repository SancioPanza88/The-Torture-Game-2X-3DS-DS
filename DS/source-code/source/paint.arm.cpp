#include "g.h"
// software painting: three body layers (skin, muscle, bone) in main RAM + the room bitmap in VRAM
alignas(32) u16 LAY[3][AW*AH];alignas(32) u16 COMP[AW*AH];int dirty0=AH,dirty1=0;
alignas(32) u16 SKIN0[AW*AH];alignas(32) u16 ROOM[256*192];alignas(32) u16 MUS0[AW*AH],BON0[AW*AH];bool skinDirty=true;static const u16*ORG[3]={SKIN0,MUS0,BON0};static s32 LMS[17];void paintScale(){for(int i=0;i<17;i++)LMS[i]=(s32)(((s64)LSC[i]<<16)/18432);}
static const s8 STREAK[32]={0,-3,2,-5,1,3,-2,-6,4,0,-4,2,-1,-7,3,1,-2,4,-5,0,2,-3,-8,1,3,-1,-4,5,0,-6,2,-2};
static inline u32 blend(u32 d,u32 c,u32 a){ // a 0..32
	u32 x=(d|d<<16)&0x03E07C1F,y=(c|c<<16)&0x03E07C1F;x=((x*(32-a)+y*a)>>5)&0x03E07C1F;return (x|x>>16)&0x7FFF;}
static inline void comp(int i){u32 c=LAY[0][i];if(!(c&0x8000)){c=LAY[1][i];if(!(c&0x8000))c=LAY[2][i];}COMP[i]=c;}
static inline void dirty(int a,int b){if(a<dirty0)dirty0=a;if(b>dirty1)dirty1=b;}
void paintClear();void paintReset(bool body,bool room){if(body||room)paintClear();
	if(body){static u16 C0[AW*AH];for(int l=0;l<3;l++)memcpy(LAY[l],ORG[l],AW*AH*2);if(skinDirty){skinDirty=false;for(int i=0;i<AW*AH;i++)comp(i);memcpy(C0,COMP,sizeof C0);}else memcpy(COMP,C0,sizeof C0);dirty(0,AH);}
	if(room){DC_FlushRange(ROOM,sizeof ROOM);dmaCopyWords(3,ROOM,CANVAS,sizeof ROOM);}
}
// local limb point -> atlas pixels, Q8
static inline void atl(int limb,V l,s32&x,s32&y){const LimbD&L=LIMB[limb];x=(L.ax<<8)+mq(l.x-(L.bx>>4),LSX[limb]);y=(L.ay<<8)+mq(l.y-(L.by>>4),LSC[limb]);}
struct Aff{s32 ux,vx,uy,vy,u0,v0;int x0,x1,y0,y1;};
// x,y: destination centre (Q8), flip: rows grow upwards (body atlas)
static bool aff(Aff&f,s32 x,s32 y,int w,int h,int px,int py,u16 rot,s32 sc,bool up,int cx0,int cy0,int cx1,int cy1){
	s32 c=fcos(rot),s=fsin(rot);if(up)s=-s;              // both spaces end up y-down for the mask
	s32 inv=sc>0?(s32)(((1ll<<32)/sc)>>8):256;             // Q8
	f.ux=mq(c,inv<<8)>>0;f.uy=mq(-s,inv<<8)>>0;f.vx=mq(s,inv<<8)>>0;f.vy=mq(c,inv<<8)>>0;   // Q16 per pixel
	s32 hx=(mq(ab(c),w*128)+mq(ab(s),h*128)),hy=(mq(ab(s),w*128)+mq(ab(c),h*128));hx=mq(hx,sc);hy=mq(hy,sc);
	s32 ox=w*128-px*256,oy=h*128-py*256;s32 mx=x+mq(mq(c,ox)+mq(s,oy),sc),my=y+mq(mq(-s,ox)+mq(c,oy),sc);
	f.x0=(mx-hx)>>8;f.x1=((mx+hx)>>8)+1;f.y0=(my-hy)>>8;f.y1=((my+hy)>>8)+1;if(f.x0<cx0)f.x0=cx0;if(f.y0<cy0)f.y0=cy0;if(f.x1>cx1)f.x1=cx1;if(f.y1>cy1)f.y1=cy1;if(f.x0>=f.x1||f.y0>=f.y1)return false;
	s32 dx=(f.x0<<8)+128-x,dy=(f.y0<<8)+128-y;f.u0=(px<<16)+(s32)(((s64)f.ux*dx+(s64)f.uy*dy)>>8);f.v0=(py<<16)+(s32)(((s64)f.vx*dx+(s64)f.vy*dy)>>8);return true;
}
ITCM_CODE static void tintBody(const Aff&f,const u8*m,int w,int h,int layers,u32 c,int al){
	s32 u0=f.u0,v0=f.v0;for(int y=f.y0;y<f.y1;y++,u0+=f.uy,v0+=f.vy){s32 u=u0,v=v0;int i=y*AW+f.x0;for(int x=f.x0;x<f.x1;x++,i++,u+=f.ux,v+=f.vx){
		u32 a=u>>16,b=v>>16;if(a>=(u32)w||b>=(u32)h)continue;u32 k=m[b*w+a]*al>>8;if(!k)continue;
		for(int l=0;l<3;l++)if(layers>>l&1){u32 d=LAY[l][i];if(d&0x8000)LAY[l][i]=blend(d,c,k)|0x8000;}comp(i);}}}
static void eraseMask(const Aff&f,const u8*m,int w,int h,int layers){
	s32 u0=f.u0,v0=f.v0;for(int y=f.y0;y<f.y1;y++,u0+=f.uy,v0+=f.vy){s32 u=u0,v=v0;int i=y*AW+f.x0;for(int x=f.x0;x<f.x1;x++,i++,u+=f.ux,v+=f.vx){
		u32 a=u>>16,b=v>>16;if(a>=(u32)w||b>=(u32)h||m[b*w+a]<130)continue;if(layers&1)LAY[0][i]=0;if((layers&2)&&(rnd()&3))LAY[1][i]=0;comp(i);}}}
ITCM_CODE static void tintCan(const Aff&f,const u8*m,int w,int h,u32 c,int al){
	s32 u0=f.u0,v0=f.v0;for(int y=f.y0;y<f.y1;y++,u0+=f.uy,v0+=f.vy){s32 u=u0,v=v0;u16*p=CANVAS+y*256+f.x0;for(int x=f.x0;x<f.x1;x++,p++,u+=f.ux,v+=f.vx){
		u32 a=u>>16,b=v>>16;if(a>=(u32)w||b>=(u32)h)continue;u32 k=m[b*w+a]*al>>8;if(!k)continue;*p=blend(*p,c,k)|0x8000;}}}
enum{O_TINT,O_CTINT,O_SEG,O_CSEG,O_CLEAN,O_CCLEAN,O_TEX,O_CTEX};
struct Op{u8 type,limb,m,al;s32 ax,ay,bx,by,r;u16 rot,c,prob;u8 tint,er;};
#define NQ 320
static Op Q[NQ];static u16 qh,qt;
static inline Op*push(int type){int n=qt+1==NQ?0:qt+1;if(n==qh)return 0;Op*o=&Q[qt];qt=n;o->type=type;return o;}
void paintClear(){qh=qt=0;}
void limbTint(int pi,int layers,int mask,V l,u16 rot,s32 sc,u16 c,int al){Op*o=push(O_TINT);if(!o)return;o->limb=P[pi].limb;o->m=mask;o->al=al>32?32:al;atl(o->limb,l,o->ax,o->ay);o->r=mq(sc,LMS[o->limb]);o->rot=rot;o->c=c;o->tint=layers;o->er=0;}
void limbErase(int pi,int layers,int mask,V l,u16 rot,s32 sc){Op*o=push(O_TINT);if(!o)return;o->limb=P[pi].limb;o->m=mask;atl(o->limb,l,o->ax,o->ay);o->r=mq(sc,LMS[o->limb]);o->rot=rot;o->er=layers;}
void canTint(int mask,V w,u16 rot,s32 sc,u16 c,int al){Op*o=push(O_CTINT);if(!o)return;o->m=mask;o->al=al>32?32:al;o->ax=((w.x+HWq)*9)>>5;o->ay=((HHq-w.y)*9)>>5;o->r=sc;o->rot=rot;o->c=c;}
void limbTex(int pi,V l,int s){Op*o=push(O_TEX);if(!o)return;o->limb=P[pi].limb;o->m=s;atl(o->limb,l,o->ax,o->ay);}
void canTex(V w,int s){Op*o=push(O_CTEX);if(!o)return;o->m=s;o->ax=((w.x+HWq)*9)>>5;o->ay=((HHq-w.y)*9)>>5;}
static void doTex(int limb,s32 x,s32 y,int s){const SprD&S=SPR[s];const LimbD&L=LIMB[limb];int X=(x>>8)-S.w/2,Y=(y>>8)-S.h/2;for(int j=0;j<S.h;j++)for(int i=0;i<S.w;i++){int a=X+i,b=Y+j;if(a<L.ax||a>=L.ax+L.aw||b<L.ay||b>=L.ay+L.ah)continue;u8 c=asTools[(S.y+j)*256+S.x+i];if(!c)continue;int k=b*AW+a;if(LAY[0][k]&0x8000){LAY[0][k]=asToolsPal[c]|0x8000;comp(k);}}dirty(Y<0?0:Y,Y+S.h>AH?AH:Y+S.h);}
static void doCTex(s32 x,s32 y,int s){const SprD&S=SPR[s];int X=(x>>8)-S.w/2,Y=(y>>8)-S.h/2;for(int j=0;j<S.h;j++)for(int i=0;i<S.w;i++){int a=X+i,b=Y+j;if(a<0||a>255||b<0||b>191)continue;u8 c=asTools[(S.y+j)*256+S.x+i];if(c)CANVAS[b*256+a]=asToolsPal[c]|0x8000;}}
// ---- capsules: everything that is a stroke -------------------------------
struct Cap{int x0,x1,y0,y1;s32 s0,n0,ux,uy,len,r2,ri2;};
static bool capsule(Cap&k,s32 ax,s32 ay,s32 bx,s32 by,s32 r,int cx0,int cy0,int cx1,int cy1){ // Q8 px in, Q4 inside
	s32 m=(ax<bx?ax:bx)-r,M=(ax>bx?ax:bx)+r;k.x0=m>>8;k.x1=(M>>8)+1;m=(ay<by?ay:by)-r;M=(ay>by?ay:by)+r;k.y0=m>>8;k.y1=(M>>8)+1;if(k.x0<cx0)k.x0=cx0;if(k.y0<cy0)k.y0=cy0;if(k.x1>cx1)k.x1=cx1;if(k.y1>cy1)k.y1=cy1;if(k.x0>=k.x1||k.y0>=k.y1)return false;
	V d={bx-ax,by-ay};s32 l=vlen(d);if(l<8){k.ux=4096;k.uy=0;l=0;}else{k.ux=idiv64((s64)d.x<<12,l);k.uy=idiv64((s64)d.y<<12,l);}k.len=l>>4;
	s32 px=((k.x0<<8)+128-ax),py=((k.y0<<8)+128-ay);k.s0=px*k.ux+py*k.uy;k.n0=px*k.uy-py*k.ux;       // Q20
	s32 q=r>>4;k.r2=q*q;q-=10;k.ri2=q>0?q*q:0;return true;}
#define CAPLOOP(BODY) {s32 sr=k.s0,nr=k.n0;u32 z=rnd()|1;for(int y=k.y0;y<k.y1;y++,sr+=k.uy<<8,nr-=k.ux<<8){s32 s=sr,n=nr;for(int x=k.x0;x<k.x1;x++,s+=k.ux<<8,n+=k.uy<<8){\
	s32 N=n>>16,e=s>>16;e=e<0?e:e>k.len?e-k.len:0;s32 d2=N*N+e*e;if(d2>k.r2)continue;z^=z<<13;z^=z>>17;z^=z<<5;if(d2>k.ri2&&(z&0x300)==0)continue;BODY}}}
ITCM_CODE static void capBody(const Cap&k,int tint,u32 c,int al,int erase,u32 prob){
	CAPLOOP({if((z>>24)>=prob)continue;int i=y*AW+x;if(tint&1){u32 d=LAY[0][i];if(d&0x8000)LAY[0][i]=blend(d,c,al)|0x8000;}if(tint&2){u32 d=LAY[1][i];if(d&0x8000)LAY[1][i]=blend(d,c,al)|0x8000;}if(tint&4){u32 d=LAY[2][i];if(d&0x8000)LAY[2][i]=blend(d,c,al)|0x8000;}
		if(erase&1)LAY[0][i]=0;if(erase&2)LAY[1][i]=0;comp(i);})}
ITCM_CODE static void capCan(const Cap&k,u32 c,int al,int br){
	CAPLOOP({int a=al;if(br){a+=STREAK[(N>>3)&31]*br>>1;if(a<=0)continue;if(a>32)a=32;}u16*p=CANVAS+y*256+x;*p=blend(*p,c,a)|0x8000;})}
ITCM_CODE static void capClean(const Cap&k){CAPLOOP({int i=y*256+x;CANVAS[i]=blend(CANVAS[i],ROOM[i],14)|0x8000;})}
ITCM_CODE static void capCleanB(const Cap&k){CAPLOOP({int i=y*AW+x;for(int l=0;l<3;l++){u32 d=LAY[l][i];if(d&0x8000)LAY[l][i]=blend(d,ORG[l][i],14)|0x8000;}comp(i);})}
static Op*segOp(int type,int pi,V a,V b,s32 r){Op*o=push(type);if(!o)return 0;if(pi>=0){o->limb=P[pi].limb;atl(o->limb,a,o->ax,o->ay);atl(o->limb,b,o->bx,o->by);o->r=mq(r,LSC[o->limb]);}else{o->ax=((a.x+HWq)*9)>>5;o->ay=((HHq-a.y)*9)>>5;o->bx=((b.x+HWq)*9)>>5;o->by=((HHq-b.y)*9)>>5;o->r=(r*9)>>5;}return o;}
void limbSeg(int pi,V a,V b,s32 r,int tint,u16 c,int al,int erase,int prob){Op*o=segOp(O_SEG,pi,a,b,r);if(!o)return;o->tint=tint;o->c=c;o->al=al>32?32:al;o->er=erase;o->prob=prob;}
void limbClean(int pi,V a,V b,s32 r){segOp(O_CLEAN,pi,a,b,r);}
void canSeg(V a,V b,s32 r,u16 c,int al,int br){Op*o=segOp(O_CSEG,-1,a,b,r);if(!o)return;o->c=c;o->al=al>32?32:al;o->m=br;}
void canClean(V a,V b,s32 r){segOp(O_CCLEAN,-1,a,b,r);}
static void run(const Op&o){
	const LimbD&L=LIMB[o.limb];Aff f;Cap k;
	switch(o.type){
	case O_TINT:{const MaskD&M=MSK[o.m];if(aff(f,o.ax,o.ay,M.w,M.h,M.px,M.py,o.rot,o.r,true,L.ax,L.ay,L.ax+L.aw,L.ay+L.ah)){if(o.er)eraseMask(f,asMask+M.off,M.w,M.h,o.er);else tintBody(f,asMask+M.off,M.w,M.h,o.tint,o.c,o.al);dirty(f.y0,f.y1);}break;}
	case O_CTINT:{const MaskD&M=MSK[o.m];if(aff(f,o.ax,o.ay,M.w,M.h,M.px,M.py,o.rot,o.r,false,0,0,256,192))tintCan(f,asMask+M.off,M.w,M.h,o.c,o.al);break;}
	case O_SEG:case O_CLEAN:if(capsule(k,o.ax,o.ay,o.bx,o.by,o.r,L.ax,L.ay,L.ax+L.aw,L.ay+L.ah)){dirty(k.y0,k.y1);if(o.type==O_SEG)capBody(k,o.tint,o.c,o.al,o.er,o.prob);else capCleanB(k);}break;
	case O_CSEG:case O_CCLEAN:if(capsule(k,o.ax,o.ay,o.bx,o.by,o.r,0,0,256,192)){if(o.type==O_CSEG)capCan(k,o.c,o.al,o.m);else capClean(k);}break;
	case O_TEX:doTex(o.limb,o.ax,o.ay,o.m);break;case O_CTEX:doCTex(o.ax,o.ay,o.m);break;}
}
// the clock decides how much is painted now; whatever is left waits for the next frames, so the frame rate never pays for it
int paintLeft(){return qt>=qh?qt-qh:qt+NQ-qh;}
void paintFlush(u32 start,u32 limit){while(qh!=qt&&cpuGetTiming()-start<limit){run(Q[qh]);qh=qh+1==NQ?0:qh+1;}}
