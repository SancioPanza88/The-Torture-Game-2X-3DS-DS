#include "g.h"
// position based dynamics, 8 substeps per frame, fixed point: no drift, no explosions and a constant cost
DTCM_BSS Body BD[MAXP+1];DTCM_BSS PLink PK[MAXK];s8 PH[MAXP][8][2];
DTCM_BSS static s32 QS[257];u32 seed=12345;
static V CP[MAXP][8];static u8 CN[MAXP];
void physSetShape(int i,const V*p,int n){CN[i]=n;for(int k=0;k<n;k++)CP[i][k]={p[k].x<<8,p[k].y<<8};}
void qsinSet(int i,s32 v){QS[i]=v;}
ITCM_CODE s32 qsin(u32 th){
	u32 i=th>>22,f=(th>>6)&0xFFFF,k=i&255;s32 a,b;if(i&256){a=QS[256-k];b=QS[255-k];}else{a=QS[k];b=QS[k+1];}
	s32 v=a+(((b-a)*(s32)(f>>1))>>15);return i&512?-v:v;}
static inline s32 hdiv(s64 n,s32 d){REG_DIVCNT=DIV_64_32;REG_DIV_NUMER=n;REG_DIV_DENOM=(u32)d;while(REG_DIVCNT&DIV_BUSY);return REG_DIV_RESULT_L;}
static inline s32 hsq(s64 v){REG_SQRTCNT=SQRT_64;REG_SQRT_PARAM=v;while(REG_SQRTCNT&SQRT_BUSY);return REG_SQRT_RESULT;}
ITCM_CODE s32 isq64(s64 v){return hsq(v);}
ITCM_CODE s32 idiv64(s64 n,s32 d){if(!d)return 0;bool g=d<0;if(g){d=-d;n=-n;}return hdiv(n,d);}
ITCM_CODE s32 vlen(V a){return hsq((s64)a.x*a.x+(s64)a.y*a.y);}
ITCM_CODE V vnorm(V a){s32 l=vlen(a);if(l<2)return{65536,0};return{hdiv((s64)a.x<<16,l),hdiv((s64)a.y<<16,l)};}
ITCM_CODE u16 iatan2(s32 y,s32 x){s32 ax=ab(x),ay=ab(y);if(!(ax|ay))return 0;bool sw=ay>ax;s32 z=sw?hdiv((s64)ax<<16,ay):hdiv((s64)ay<<16,ax);s32 a=(z>>3)+(s32)(((((s64)z*(65536-z))>>16)*2847)>>16);if(sw)a=16384-a;if(x<0)a=32768-a;return y<0?-a:a;}
static inline void sc(Body&b){b.s=qsin(b.th);b.c=qsin(b.th+0x40000000u);}
static inline void rot(const Body&b,s32 lx,s32 ly,s32&x,s32&y){x=(s32)(((s64)lx*b.c-(s64)ly*b.s)>>20);y=(s32)(((s64)lx*b.s+(s64)ly*b.c)>>20);}
static inline void app(Body&b,s32 rx,s32 ry,s32 px,s32 py){
	b.x+=(s32)(((s64)px*b.iM)>>16);b.y+=(s32)(((s64)py*b.iM)>>16);s32 cr=(s32)(((s64)rx*py-(s64)ry*px)>>24);b.th+=(s32)(((s64)cr*b.iB)>>8);
	s32 d=(s32)(((s64)cr*b.iI)>>8),c=b.c;b.c-=(s32)(((s64)b.s*d)>>24);b.s+=(s32)(((s64)c*d)>>24);}
#define LIMC (1<<22)
ITCM_CODE static void point(PLink&k,Body&a,Body&b,bool mouse){
	s32 rx,ry,qx,qy;rot(a,k.ax,k.ay,rx,ry);if(k.b==MAXP){qx=k.bx;qy=k.by;}else rot(b,k.bx,k.by,qx,qy);
	s32 cx=b.x+qx-a.x-rx,cy=b.y+qy-a.y-ry;s32 r1=rx>>8,r2=ry>>8,q1=qx>>8,q2=qy>>8;
	s32 kx=a.iM+b.iM,ky=kx,kc=0;kx+=(s32)(((s64)a.iI*(s32)((u32)(r2*r2)>>16))>>8);ky+=(s32)(((s64)a.iI*(s32)((u32)(r1*r1)>>16))>>8);kc-=(s32)(((s64)a.iI*((r1*r2)>>16))>>8);
	if(k.b!=MAXP){kx+=(s32)(((s64)b.iI*(s32)((u32)(q2*q2)>>16))>>8);ky+=(s32)(((s64)b.iI*(s32)((u32)(q1*q1)>>16))>>8);kc-=(s32)(((s64)b.iI*((q1*q2)>>16))>>8);}
	if(mouse){ // soft, critically damped pull towards the stylus with a force limit
		s32 wr=a.w==0?0:(s32)(((s64)a.w*1608)>>16);s32 ux=a.vx-(s32)(((s64)ry*wr)>>24),uy=a.vy+(s32)(((s64)rx*wr)>>24);cx=cl(cx,-(3<<24),3<<24)-31*ux;cy=cl(cy,-(3<<24),3<<24)-31*uy;kx=kx*31+k.len;ky=ky*31+k.len;kc*=31;kx>>=4;ky>>=4;kc>>=4;
		s32 det=(s32)(((s64)kx*ky-(s64)kc*kc)>>20);if(det<16)return;s32 px=hdiv((((s64)ky*cx-(s64)kc*cy)>>8),det),py=hdiv((((s64)kx*cy-(s64)kc*cx)>>8),det);
		s32 m=hsq((s64)px*px+(s64)py*py);if(m>k.half){px=hdiv((s64)px*k.half,m);py=hdiv((s64)py*k.half,m);}app(a,rx,ry,px,py);k.jx+=px;k.jy+=py;return;}
	cx=cl(cx,-LIMC,LIMC);cy=cl(cy,-LIMC,LIMC);
	s32 det=(s32)(((s64)kx*ky-(s64)kc*kc)>>18);if(det<16)return;s32 px=hdiv((((s64)ky*cx-(s64)kc*cy)>>2),det),py=hdiv((((s64)kx*cy-(s64)kc*cx)>>2),det);
	app(a,rx,ry,px,py);if(k.b!=MAXP)app(b,qx,qy,-px,-py);k.jx+=px;k.jy+=py;
}
ITCM_CODE static void ropeC(PLink&k,Body&a,Body&b){
	s32 rx,ry,qx,qy;rot(a,k.ax,k.ay,rx,ry);if(k.b==MAXP){qx=k.bx;qy=k.by;}else rot(b,k.bx,k.by,qx,qy);
	s32 cx=b.x+qx-a.x-rx,cy=b.y+qy-a.y-ry;s32 l=hsq((s64)cx*cx+(s64)cy*cy);s32 e=l-k.len;if(e<=0)return;if(e>LIMC)e=LIMC;
	s32 nx=hdiv((s64)cx<<16,l),ny=hdiv((s64)cy<<16,l);s32 ra=(s32)(((s64)(rx>>8)*ny-(s64)(ry>>8)*nx)>>16),rb=k.b==MAXP?0:(s32)(((s64)(qx>>8)*ny-(s64)(qy>>8)*nx)>>16);
	s32 w=a.iM+b.iM+(s32)(((s64)a.iI*(s32)((u32)(ra*ra)>>16))>>8)+(s32)(((s64)b.iI*(s32)((u32)(rb*rb)>>16))>>8);s32 p=hdiv((s64)e<<16,w);s32 px=(s32)(((s64)p*nx)>>16),py=(s32)(((s64)p*ny)>>16);
	app(a,rx,ry,px,py);if(k.b!=MAXP)app(b,qx,qy,-px,-py);k.jx+=px;k.jy+=py;
}
ITCM_CODE static void turn(Body&b,s32 d){b.th+=d;s32 r=(s32)(((s64)d*1608)>>16),c=b.c;b.c-=(s32)(((s64)b.s*r)>>24);b.s+=(s32)(((s64)c*r)>>24);}
// floor, ceiling and side walls against the corners of each piece
#define B24(q) ((q)<<8)
extern s32 wallIn,pitXq,pitWq,pitDq;
ITCM_CODE static void contact(int i,Body&b){
	const s32 X=B24(WLX-wallIn),Y0=B24(FLY),Y1=B24(CEY);s32 r=b.rad;bool fl=b.y-r<Y0,ce=b.y+r>Y1,le=b.x-r<-X,ri=b.x+r>X;if(!(fl|ce|le|ri))return;
	const V*p=CP[i];int n=CN[i];
	for(int k=0;k<n;k++){s32 rx,ry;rot(b,p[k].x,p[k].y,rx,ry);
		for(int ax=0;ax<2;ax++){
			s32 pen,nrm;if(pitDq&&(ax?true:fl)){ // the grave: lower floor between two walls of earth
				s32 y=b.y+ry,dx=b.x+rx-B24(pitXq),W=B24(pitWq);bool in=ab(b.x-B24(pitXq))<W;if(y<Y0){if(ax==0){if(in&&(ab(dx)<W||ab(dx)-W<Y0-y)){if(y<Y0-B24(pitDq)){pen=Y0-B24(pitDq)-y;nrm=1;goto hitc;}continue;}}else if(in&&ab(dx)>W&&ab(dx)-W<Y0-y){pen=ab(dx)-W;nrm=dx>0?-1:1;goto hitc;}}}
			if(ax==0){s32 y=b.y+ry;if(fl&&y<Y0){pen=Y0-y;nrm=1;}else if(ce&&y>Y1){pen=y-Y1;nrm=-1;}else continue;}else{s32 x=b.x+rx;if(le&&x<-X){pen=-X-x;nrm=1;}else if(ri&&x>X){pen=x-X;nrm=-1;}else continue;}
			hitc:s32 wr=(s32)(((s64)(s32)(b.th-b.pth)*1608)>>16);s32 mvx=b.x-b.px-(s32)(((s64)ry*wr)>>24),mvy=b.y-b.py+(s32)(((s64)rx*wr)>>24);
			s32 vn=ax?-mvx*nrm:-mvy*nrm;if((vn>>4)>b.hit){b.hit=(vn>>4)>32767?32767:vn>>4;b.hitn=k|(ax?(nrm>0?16:32):(nrm>0?0:48));}
			if(pen>LIMC/2)pen=LIMC/2;s32 a=ax?ry>>8:rx>>8,t=ax?rx>>8:ry>>8;s32 w=b.iM+(s32)(((s64)b.iI*(s32)((u32)(a*a)>>16))>>8);s32 l=hdiv((s64)pen<<16,w);
			s32 wt=b.iM+(s32)(((s64)b.iI*(s32)((u32)(t*t)>>16))>>8),mt=ax?mvy:mvx;s32 f=hdiv(-((s64)mt<<16),wt),lm=l>>1;f=cl(f,-lm,lm);
			if(ax)app(b,rx,ry,l*nrm,f);else app(b,rx,ry,f,l*nrm);
		}}
}
int nSubs=NSUB;s32 wallIn,gravQ=714,pitXq,pitWq,pitDq;
ITCM_CODE void physStep(){
	for(int k=0;k<MAXK;k++)PK[k].jx=PK[k].jy=0;for(int i=0;i<MAXP;i++)BD[i].hit=0;
	const s32 g0=gravQ;for(int s=0,ns=nSubs;s<ns;s++){
		for(int i=0;i<MAXP;i++)if(BD[i].on){Body&b=BD[i];b.vy-=g0;b.vx-=b.vx>>11;b.vy-=b.vy>>11;b.w-=b.w>>10;b.vx=cl(b.vx,-440000,440000);b.vy=cl(b.vy,-440000,440000);b.w=cl(b.w,-90000000,90000000);b.px=b.x;b.py=b.y;b.pth=b.th;b.x+=b.vx;b.y+=b.vy;b.th+=b.w;sc(b);}
		for(int k=0;k<MAXK;k++)if(PK[k].on){PLink&l=PK[k];Body&a=BD[l.a],&b=BD[l.b];
			if(l.type==LK_ROPE){ropeC(l,a,b);continue;}
			if(l.type==LK_LIMB||l.type==LK_SPIKE){s32 d=(s32)(a.th-b.th-(u32)l.mid);s32 e=d>l.half?d-l.half:d<-l.half?d+l.half:0;if(e){e=cl(e,-60000000,60000000);s32 ea=(s32)(((s64)e*l.fa)>>16);turn(a,-ea);if(l.b!=MAXP)turn(b,e-ea);}}
			point(l,a,b,l.type==LK_MOUSE);}
		for(int i=0;i<MAXP;i++)if(BD[i].on)contact(i,BD[i]);
		for(int i=0;i<MAXP;i++)if(BD[i].on){Body&b=BD[i];b.vx=b.x-b.px;b.vy=b.y-b.py;b.w=(s32)(b.th-b.pth);}
		for(int k=0;k<MAXK;k++)if(PK[k].on&&PK[k].type!=LK_ROPE){PLink&l=PK[k];Body&a=BD[l.a],&b=BD[l.b];if(l.type==LK_MOUSE){a.w-=a.w>>7;continue;}s32 d=(a.w-b.w)>>(l.type==LK_LIMB?6:4);s32 ea=(s32)(((s64)d*l.fa)>>16);a.w-=ea;if(l.b!=MAXP)b.w+=d-ea;}
	}
	for(int i=0;i<MAXP;i++)if(BD[i].on)sc(BD[i]);
}
// ---- queries --------------------------------------------------------------
ITCM_CODE V wptS(int i,V l){const Body&b=BD[i];const Piece&q=P[i];s32 x=l.x-q.c.x,y=l.y-q.c.y;return{(b.x>>8)+(s32)(((s64)x*b.c-(s64)y*b.s)>>20),(b.y>>8)+(s32)(((s64)x*b.s+(s64)y*b.c)>>20)};}
ITCM_CODE V lptS(int i,V w){const Body&b=BD[i];const Piece&q=P[i];s32 x=w.x-(b.x>>8),y=w.y-(b.y>>8);return{q.c.x+(s32)(((s64)x*b.c+(s64)y*b.s)>>20),q.c.y+(s32)(((s64)y*b.c-(s64)x*b.s)>>20)};}
ITCM_CODE V dirW(int i,V d){const Body&b=BD[i];return{(s32)(((s64)d.x*b.c-(s64)d.y*b.s)>>20),(s32)(((s64)d.x*b.s+(s64)d.y*b.c)>>20)};}
ITCM_CODE V dirL(int i,V d){const Body&b=BD[i];return{(s32)(((s64)d.x*b.c+(s64)d.y*b.s)>>20),(s32)(((s64)d.y*b.c-(s64)d.x*b.s)>>20)};}
ITCM_CODE bool inside(const Piece&q,V l,s32 tol){s32 R=q.rad+tol;if(ab(l.x-q.c.x)>R||ab(l.y-q.c.y)>R)return false;for(int i=0;i<q.np;i++)if(dot(q.n[i],l)-q.nd[i]<-tol)return false;return true;}
ITCM_CODE int pick(V p,s32 tol){int best=-1,bo=-1;bool ex=false;s32 bd=1<<30;for(int i=0;i<MAXP;i++)if(BD[i].on){s32 dx=ab(p.x-(BD[i].x>>8)),dy=ab(p.y-(BD[i].y>>8)),R=P[i].rad+tol;if(dx>R||dy>R)continue;V l=lptS(i,p);
	if(inside(P[i],l,0)){if(!ex||P[i].limb>bo){bo=P[i].limb;best=i;ex=true;}}else if(tol&&!ex&&inside(P[i],l,tol)){s32 d=dx+dy;if(d<bd){bd=d;best=i;}}}return best;}
ITCM_CODE void impulse(int i,V p,V j){Body&b=BD[i];b.vx+=(s32)(((s64)mq(j.x,b.iM)*34953)>>16);b.vy+=(s32)(((s64)mq(j.y,b.iM)*34953)>>16);V r=p-bpos(i);s32 c=crs(r,j);b.w+=(s32)(((s64)c*b.iB)>>16)*137;}
