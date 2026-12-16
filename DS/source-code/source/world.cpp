#include "g.h"
#include "rooms.h"
LimbD LIMB[17];s32 LSC[17],LSX[17];static s32 hkQ=65536,HKX[17],HKY[17];void paintScale();s32 cutDepth=65536;
static inline V HK(int l,V a){return V{mq(a.x,HKX[l]),mq(a.y,HKY[l])};}
#define VF(p) V{(p).x>>4,(p).y>>4}
Piece P[MAXP];Link K[MAXK];Spike SP[MAXS];
struct Drop{bool used,att;s8 piece;u8 kind;V pos,vel,loc,prev;s32 z,vz;s16 life,liq,fr,afm,dy;u16 c;u8 al;};
struct Bleeder{bool used;s8 piece;V a,b;float life,max,rate,acc,f0,f1,minr;u16 d0,d1;s32 vz0,vz1;};
struct Casing{bool used;V p,v;u16 a;s16 w,life;u8 spr;bool snd;};
struct Puff{bool used;V p,v;s16 life,max;s32 s0,s1;u16 a;s16 w;u16 c;u8 al,spr;};
static Drop D[MAXD];static Bleeder B[MAXB];static Casing C[MAXC];static Puff F[MAXF];
static u8 thrown[MAXP];
float health=100,bpm=70,stressv,timeNow;static float lowest=100;bool alive=true;int nPieces,nLinks,nDrops;static int arteries;static u8 wrists;static float vit[17];static u32 frame;
static s8 ord[MAXP];static int nOrd;static bool ordDirty;
static const V HEART={FX(.037),FX(.193)},BRAIN0={FX(-.003),FX(.126)};
#define BRAIN HK(L_HEAD,BRAIN0)
static const float DT=1/60.f;
#define DTq 1092
void physSetShape(int i,const V*p,int n);
static u16 bodyBlood(int v){u32 c=bloodMap(opt.body,(u32)v<<16);return (c>>19&31)|(c>>11&31)<<5|(c>>3&31)<<10|0x8000;}
u16 bloodCol(){u32 r=rnd();if(opt.body>=BO_ROBOT)return bodyBlood(80+(r&0xff)*48/256);return (10+(r&0xff)*6/256)|((r>>8&3)==0?1<<5:0)|0x8000;}
static inline bool nearP(int i,V p,s32 tol){if(!P[i].used)return false;s32 R=P[i].rad+tol;return ab(p.x-(BD[i].x>>8))<=R&&ab(p.y-(BD[i].y>>8))<=R;}
static s32 area(const V*p,int n){s64 s=0;for(int i=0;i<n;i++){V a=p[i],b=p[(i+1)%n];s+=(s64)a.x*b.y-(s64)a.y*b.x;}return (s32)(s>>17);}
static int clip(const V*p,int n,V o,V nr,s32 off,V*out,int mx){int m=0;for(int i=0;i<n;i++){V a=p[i],b=p[(i+1)%n];s32 da=dot(nr,a-o)-off,db=dot(nr,b-o)-off;if(da>=0&&m<mx)out[m++]=a;if((da>=0)!=(db>=0)&&m<mx)out[m++]=a+idiv64((s64)da<<16,da-db)*(b-a);}return m;}
static int reduce(V*p,int n,int mx){while(n>mx){int bi=0;s32 ba=1<<30;for(int i=0;i<n;i++){s32 a=ab(crs(p[i]-p[(i+n-1)%n],p[(i+1)%n]-p[(i+n-1)%n]));if(a<ba){ba=a;bi=i;}}for(int i=bi;i<n-1;i++)p[i]=p[i+1];n--;}return n;}
// mass, centre and inertia of the polygon; keeps the piece where it is in the world
static void setShape(int i,bool fresh){
	Piece&q=P[i];float A=0,cx=0,cy=0,I=0;const float S=1/65536.f;float X[8],Y[8];for(int k=0;k<q.np;k++){X[k]=q.p[k].x*S;Y[k]=q.p[k].y*S;}
	for(int k=0;k<q.np;k++){int j=k+1==q.np?0:k+1;float c=X[k]*Y[j]-X[j]*Y[k];A+=c;cx+=c*(X[k]+X[j]);cy+=c*(Y[k]+Y[j]);I+=c*(X[k]*X[k]+X[k]*X[j]+X[j]*X[j]+Y[k]*Y[k]+Y[k]*Y[j]+Y[j]*Y[j]);}
	if(A<1e-5f)A=1e-5f;float r3=1/(3*A);cx*=r3;cy*=r3;float m=LIMB[q.limb].dens*A*.5f,k2=I*r3*.5f-(cx*cx+cy*cy);if(m<.05f)m=.05f;if(k2<.0016f)k2=.0016f;q.mass=m;
	V c={(s32)(cx*65536),(s32)(cy*65536)};Body&b=BD[i];if(!fresh){V w=wptS(i,c);b.x=w.x<<8;b.y=w.y<<8;}q.c=c;
	float iI=1/(m*k2);b.iM=(s32)(65536/m);b.iI=(s32)(iI*256);b.iB=(s32)(iI*10430.4f);
	V rel[8];q.rad=0;for(int k=0;k<q.np;k++){rel[k]=q.p[k]-c;s32 d=vlen(rel[k]);if(d>q.rad)q.rad=d;V e=q.p[(k+1)%q.np]-q.p[k];V u=vnorm(e);q.n[k]={-u.y,u.x};q.nd[k]=dot(q.n[k],q.p[k]);}
	b.rad=(q.rad+64)<<8;physSetShape(i,rel,q.np);b.on=1;
}
static int pieceNew(){for(int i=0;i<MAXP;i++)if(!P[i].used){memset(&P[i],0,sizeof(Piece));memset(&BD[i],0,sizeof(Body));P[i].used=true;nPieces++;ordDirty=true;xPieceNew(i);return i;}return -1;}
// ---- links ----------------------------------------------------------------
static inline s32 bam(s32 r20){return (s32)(((s64)r20*41721)>>6);}
void linkBuild(int i){
	Link&k=K[i];PLink&p=PK[i];p.type=k.type;p.a=k.a;p.b=k.b<0?MAXP:k.b;V a=k.la-P[k.a].c;p.ax=a.x<<8;p.ay=a.y<<8;V b=k.b<0?k.lb:k.lb-P[k.b].c;p.bx=b.x<<8;p.by=b.y<<8;p.len=k.len<<8;
	s64 ia=BD[p.a].iI,ib=BD[p.b].iI;p.fa=k.b<0?65536:(s32)((ia<<16)/(ia+ib));
	if(k.type==LK_LIMB){const JointD&J=JNT[k.def];p.mid=bam((J.lo+J.hi)/2);p.half=bam((J.hi-J.lo)/2);}else if(k.type==LK_SPIKE&&!p.on){p.mid=(s32)(BD[p.a].th-BD[p.b].th);p.half=0;}
	p.on=1;
}
int linkNew(int t,int a,V la,int b,V lb){for(int i=0;i<MAXK-1;i++)if(!K[i].used){memset(&K[i],0,sizeof(Link));Link&k=K[i];k.used=true;k.type=t;k.a=a;k.b=b;k.la=la;k.lb=lb;k.str=1;k.group=-1;PK[i].on=0;nLinks++;return i;}return -1;}
void linkDel(int i){if(!K[i].used)return;PK[i].on=0;K[i].used=false;nLinks--;}
static void pieceDel(int i){for(int k=0;k<MAXK;k++)if(K[k].used&&(K[k].a==i||K[k].b==i))linkDel(k);if(PK[MAXK-1].on&&PK[MAXK-1].a==i)PK[MAXK-1].on=0;
	for(int d=0;d<MAXD;d++)if(D[d].used&&D[d].att&&D[d].piece==i){D[d].used=false;nDrops--;}for(int b=0;b<MAXB;b++)if(B[b].used&&B[b].piece==i)B[b].used=false;BD[i].on=0;P[i].used=false;nPieces--;ordDirty=true;}
// ---- stains ---------------------------------------------------------------
static inline bool skyAt(s32 y){return (opt.room==6&&y>FLY+1300)||(opt.room==5&&y>FX(-.45));}
void limbSpray(int pc,V l,int m0,int n,s32 s,u16 rot,int layers){limbTint(pc,layers,m0+rnd()%n,l,rot,s,bloodCol(),26);}
void eraseAt(int pc,V l,s32 r,int layers){limbSeg(pc,l,l,r,0,0,0,layers);}
void splat(int m0,int n,V p,s32 a,s32 b,u16 rot,int al){if(skyAt(p.y))return;canTint(m0+rnd()%n,p+V{rx(-3300,3300),rx(-3300,3300)},rot,rx(a,b),bloodCol(),al);}
#define SM M_SplatterSmallSpray01,6
#define LG M_SplatterLargeSpray01,6
#define FN M_SplatterFineSpraySmall01,6
#define DR M_SplatterDirSprayMed01,4
void puff(V p,V v,int life,s32 s0,s32 s1,u16 c,int al,int spr){if(c==13&&opt.body>=BO_ROBOT)c=bodyBlood(110)&0x7fff;for(int i=0;i<MAXF;i++)if(!F[i].used){F[i]={true,p,v,(s16)life,(s16)life,s0,s1,rang(),(s16)rx(-300,300),c,(u8)al,(u8)spr};return;}}
#define PUFF (X_Puff1+rnd()%3)
#define REDP ((u16)13)
void casing(int spr,V p){for(int i=0;i<MAXC;i++)if(!C[i].used){u16 a=rx(9100,23700);C[i]={true,p,rx(FX(1.2),FX(2.2))*dirv(a),rang(),(s16)rx(-1500,1500),180,(u8)spr,false};return;}}
void dropNew(V p,V v,s32 z,s32 vz,float liq,int kind){
	if(nDrops>MAXD*6/10&&(int)(rnd()%(MAXD*4/10))<nDrops-MAXD*6/10)return;
	for(int i=0;i<MAXD;i++)if(!D[i].used){Drop&d=D[i];memset(&d,0,sizeof d);d.used=true;nDrops++;d.piece=-1;d.kind=kind;d.pos=d.prev=p;d.vel=v;d.z=z;d.vz=vz;d.life=rx(48,150);d.liq=(s16)(liq*60);d.fr=kind&&kind<5?rx(300,900):rx(110,520);d.afm=26;d.c=opt.body>=BO_ROBOT&&!kind?bodyBlood(90+rnd()%40):(u16)((10+rnd()%5)|0x8000);d.al=rx(20,28);if(kind>=5){d.life=rx(72,102);d.fr=rx(90,260);d.c=kind==DK_ACID?RGBf(.55f,.85f,.1f):RGBf(.75f,.88f,1);d.al=kind==DK_ACID?26:14;}return;}
}
static int bleedNew(int pc,V a,V b,float life,float rate){int w=-1;for(int i=0;i<MAXB;i++)if(!B[i].used){w=i;break;}if(w<0){w=rnd()%MAXB;if(B[w].f1>0)return -1;}Bleeder&q=B[w];memset(&q,0,sizeof q);q.used=true;q.piece=pc;q.a=a;q.b=b;q.life=q.max=life;q.rate=rate;q.minr=1;return w;}
// ---- health ---------------------------------------------------------------
static void kill(bool vital=false){if(!alive||opt.resist==2)return;if(vital)xVitalGone=true;xOnKill();alive=false;health=0;snd(SND_Death,1,.05f,focusPoint().x);}
void damage(int pi,float am,bool raw){if(pi>=0&&am>0)xStrike(pi,am);if(!alive||am<=0)return;if(pi>=0){Piece&q=P[pi];if(!q.conn)return;if(!raw)am*=LIMB[q.limb].dm*(1/65536.f)*vit[q.limb];if(q.anaesT>0)am*=q.anaes;}xOnDamage(pi,am);am*=resistK();stressv=clf(stressv+am*.035f,0,1);health-=am;if(health<lowest)lowest=health;if(health<=0)kill();}
void heal(float a){if(!alive)return;float mx=lowest+(100-lowest)*.35f;if(mx<health)mx=health;health=clf(health+a,0,mx);}
static void connectivity(){
	s8 st[MAXP];int n=0,bp=-1,hp=-1;for(int i=0;i<MAXP;i++)if(P[i].used){P[i].conn=false;if(P[i].limb==L_HEAD&&inside(P[i],BRAIN,FX(.02)))bp=i;if(P[i].limb==L_CHEST&&inside(P[i],HEART,FX(.02)))hp=i;}
	if(bp>=0){P[bp].conn=true;st[n++]=bp;}while(n){int a=st[--n];for(int k=0;k<MAXK;k++)if(K[k].used&&(K[k].type==LK_LIMB||K[k].group==77)&&(K[k].a==a||K[k].b==a)){int o=K[k].a==a?K[k].b:K[k].a;if(o>=0&&!P[o].conn){P[o].conn=true;st[n++]=o;}}}
	if(alive&&(bp<0||hp<0||!P[hp].conn))kill();}
static s32 capD(V p,V c,s32 hx,s32 hy){V d=p-c;d.x=d.x>hx?d.x-hx:d.x<-hx?d.x+hx:0;d.y=d.y>hy?d.y-hy:d.y<-hy?d.y+hy:0;return vlen(d);}
static void gore(V p,int pi,V l){
	splat(LG,p,FX(.8),FX(1.05),rang());int n=6+rnd()%4;for(int i=0;i<n;i++){V o=rx(FX(.05),FX(.45))*dirv(rang());if(CH(.7))splat(FN,p+o,FX(.8),FX(1.1),rang());else splat(SM,p+o,FX(.8),FX(1.1),rang());}
	for(int i=0;i<2;i++)limbSpray(pi,l,SM,rx(FX(.8),FX(1)),rang(),7);for(int i=0;i<5;i++)dropNew(p,{rx(-65536,65536),rx(FX(-.2),FX(1.6))},FX(-.3),rx(FX(.5),FX(2)),rf(3,8));
	for(int i=0;i<4;i++)puff(p,{rx(FX(-.6),FX(.6)),rx(FX(-.4),FX(.7))},rx(15,30),FX(.05),FX(.28),REDP,17,PUFF);sndR(SND_Squish1,4,1,.1f,p.x);
}
static bool vitalAt(int pi,V l,V w,s32 r){
	Piece&q=P[pi];if(!q.conn||!alive)return false;
	if(q.limb==L_HEAD&&capD(l,BRAIN,mq(FX(.012),hkQ),0)<mq(FX(.045),hkQ)+r){gore(w,pi,l);for(int i=0;i<4;i++)dropNew(w,{rx(FX(-.8),FX(.8)),rx(0,FX(1.4))},FX(-.2),rx(FX(.6),FX(2)),rf(4,8),1+rnd()%4);kill(true);return true;}
	if(q.limb==L_CHEST&&capD(l,HEART,0,FX(.023))<FX(.0446)+r){gore(w,pi,l);int b=bleedNew(pi,l,l,rf(6,9),rf(4,7));if(b>=0)B[b].minr=.2f;if(opt.bleed&&r<FX(.02)&&opt.resist<2){if(xBlood>42)xBlood=42;damage(pi,24,true);if(b>=0){B[b].life=B[b].max=14;B[b].rate=9;}}else kill(true);return true;}
	if((q.limb==L_FOREARML||q.limb==L_FOREARMR)&&r>FX(-.05)&&l.y<FX(-.19)&&l.y>FX(-.29)){u8 bit=q.limb==L_FOREARML?1:2;if(!(wrists&bit)){wrists|=bit;damage(pi,3,true);int b=bleedNew(pi,l-V{524,0},l+V{524,0},rf(9,13),9);if(b>=0){Bleeder&q=B[b];q.f0=.2f;q.f1=1.1f;q.d0=0;q.d1=32768;q.vz0=FX(.6);q.vz1=FX(2.2);q.minr=.3f;}}return false;}
	if(q.limb==L_NECK&&arteries<5&&ab(l.x)<FX(.045)+r&&l.y>FX(-.02)&&l.y<FX(.1)){arteries++;damage(pi,13,true);int b=bleedNew(pi,l-V{524,0},l+V{524,0},rf(8,13),alive?14:7);
		if(b>=0&&alive){Bleeder&q=B[b];q.f0=.3f;q.f1=2.6f;q.d0=12743;q.d1=20025;q.vz0=FX(.8);q.vz1=FX(3.2);q.minr=.3f;}return true;}
	return false;
}
bool hurtVital(V p){int i=pick(p);return i>=0&&vitalAt(i,lpt(i,p),p,0);}
// ---- weapons --------------------------------------------------------------
static void hole(int pi,V l){limbTint(pi,7,M_SplatSmall01+rnd()%3,l,rang(),65536,bloodCol(),32);limbSeg(pi,l,l,FX(.029),0,0,0,1);limbSeg(pi,l,l,FX(.021),0,0,0,2);}
void bulletAt(V p,s32 kick,bool nail){
	int pi=pick(p);
	if(pi<0){if(nail||skyAt(p.y))return;canSeg(p,p,FX(.026),0x8C63,24);canSeg(p,p,FX(.015),0x8000,30);for(int i=0;i<2;i++)puff(p,{rx(FX(-.4),FX(.4)),rx(0,FX(.7))},rx(12,27),FX(.03),FX(.16),RGBf(.42f,.4f,.38f),12,PUFF);return;}
	V l=lpt(pi,p);hole(pi,l);xOnBullet(pi);for(int i=0;i<MAXP;i++)if(i!=pi&&nearP(i,p,FX(.02))){V m=lpt(i,p);if(inside(P[i],m,FX(.01)))hole(i,m);}
	if(!nail)splat(SM,p,FX(.9),FX(1.1),rang());else if(CH(.6))splat(SM,p,FX(.5),FX(.8),rang());
	int n=(int)rx(-4,4);for(int i=0;i<n;i++)dropNew(p+V{rx(-980,980),0},{rx(FX(-.7),FX(.7)),rx(0,65536)},FX(-.4),rx(FX(.4),FX(2)),rf(3,7));
	bleedNew(pi,l,l,rf(.75f,4),rf(.8f,1.8f));P[pi].blood=clf(P[pi].blood+.5f,0,4);
	for(int i=0;i<2;i++)puff(p,{rx(FX(-.5),FX(.5)),rx(FX(-.2),FX(.6))},rx(9,18),FX(.03),FX(.16),REDP,19,PUFF);
	impulse(pi,p,kick*dirv(rang()));if(!vitalAt(pi,l,p,FX(.006)))damage(pi,rf(1.8f,2.2f));
}
void stabAt(V p,u16 ang,s32 w,float dmg,bool big){
	int pi=pick(p,FX(.01));if(pi<0)return;V d=w*dirv(ang);
	for(int i=0;i<MAXP;i++)if(i==pi||(nearP(i,p,FX(.02))&&inside(P[i],lpt(i,p),FX(.005)))){V a=lpt(i,p-d),b=lpt(i,p+d);limbSeg(i,a,b,FX(.034),7,bloodCol(),22,0,170);limbSeg(i,a,b,FX(.018),0,0,0,1);limbSeg(i,a,b,FX(.011),0,0,0,2);limbSpray(i,lpt(i,p),FN,rx(FX(.6),FX(.9)),rang(),3);}
	V l=lpt(pi,p);int b=bleedNew(pi,lpt(pi,p-d),lpt(pi,p+d),rf(3,9),big?4:2.6f);if(b>=0)B[b].minr=.2f;P[pi].blood+=.8f;splat(SM,p,FX(.5),FX(.9),rang());
	impulse(pi,p,{rx(FX(-.1),FX(.1)),FX(-.12)});sndR(SND_Impact1,3,.6f,.1f,p.x);if(!vitalAt(pi,l,p,FX(.012)))damage(pi,dmg);
}
#define UNDER(a,b,tol) V m_=V{(a.x+b.x)/2,(a.y+b.y)/2};s32 h_=vlen(b-a)/2+tol;for(int i=0;i<MAXP;i++)if(nearP(i,m_,h_)){V la=lpt(i,a),lb=lpt(i,b),lm=lpt(i,m_);if(!(inside(P[i],lb,tol)||inside(P[i],la,tol)||inside(P[i],lm,tol)))continue;
void strokeCut(V a,V b,s32 r,s32 mr,float dmg){
	mr=mq(mr,cutDepth);dmg*=.7f+.3f/65536*cutDepth;s32 lenq=vlen(b-a);float len=lenq*(1/65536.f);bool any=false;int top=pick(b,FX(.005));u16 c=bloodCol();
	{UNDER(a,b,FX(.004)) any=true;limbSeg(i,la,lb,r*2,3,c,18,0,130);limbSeg(i,la,lb,r,4,c,10,1);limbSeg(i,la,lb,mr,0,0,0,2,215);
		if(CH(.35))limbSpray(i,lm,FN,rx(FX(.35),FX(.55)),rang(),1);if(rnd()%65536<(u32)(lenq*9))bleedNew(i,la,lb,rf(.8f,3.5f),rf(1,2.2f));P[i].blood=clf(P[i].blood+len*2,0,4);xOnStroke(i,len,{b.x*(1/65536.f),b.y*(1/65536.f)});if(i==top){damage(i,dmg*len);vitalAt(i,lm,m_,P[i].limb==L_NECK?0:FX(-.04));}}}
	if(any&&rnd()%65536<(u32)(lenq*4))splat(FN,b,FX(.5),FX(1),rang());
}
void strokeRazor(V a,V b){float len=vlen(b-a)*(1/65536.f);{UNDER(a,b,FX(.05)) limbSeg(i,la,lb,FX(.075),1,bloodCol(),9,0,90);limbSeg(i,la,lb,FX(.07),0,0,0,1,34);limbSeg(i,la,lb,FX(.06),0,0,0,2,2);
		if(CH(.12))bleedNew(i,la,lb,rf(.5f,2),2);if(CH(.3))limbSpray(i,lm,FN,rx(FX(.6),FX(.9)),rang(),1);damage(i,len*4.5f);P[i].blood=clf(P[i].blood+len,0,3);}}}
void strokePaint(V a,V b,s32 r,u16 c,bool clean){
	int top=pick(b);{UNDER(a,b,(r*4/5)) (void)lm;if(clean){limbClean(i,la,lb,r);P[i].blood*=.95f;}else limbSeg(i,la,lb,r,7,c,27,0,225);}}
	if(top<0){if(clean)canClean(a,b,r);else canSeg(a,b,r,c,25,2);}
	if(clean)for(int i=0;i<MAXD;i++)if(D[i].used&&D[i].att&&ab(D[i].pos.x-b.x)<r&&ab(D[i].pos.y-b.y)<r){D[i].used=false;nDrops--;}
}
void sprayAt(V p,u16 c){int m=M_SprayPaintBrushes01+(rnd()&1);u16 rot=rang();bool hit=pick(p)>=0;for(int i=0;i<MAXP;i++)if(nearP(i,p,FX(.08)))limbTint(i,7,m,lpt(i,p),rot,65536,c,14);if(!hit)canTint(m,p,rot,65536,c,14);}
// ---- dismemberment --------------------------------------------------------
static bool cutPiece(int pi,V a,V b,s32 th,s32 force){
	if(nPieces>=MAXP-1)return false;Piece&q=P[pi];V A=lpt(pi,a),d=vnorm(lpt(pi,b)-A),n={-d.y,d.x},m={d.y,-d.x};
	V p1[20],p2[20],r1[20],r2[20];int n1=clip(q.p,q.np,A,n,th/2,p1,18),n2=clip(q.p,q.np,A,m,th/2,p2,18);s32 a1=n1>2?area(p1,n1):0,a2=n2>2?area(p2,n2):0;const s32 MINA=46;
	if(a1<MINA&&a2<MINA){pieceDel(pi);return true;}
	int m1=clip(q.r,q.nr,A,n,th/2,r1,12),m2=clip(q.r,q.nr,A,m,th/2,r2,12);q.cut=true;V wn=dirW(pi,n),wd=dirW(pi,d);
	auto side=[&](V l){return dot(n,l-A)>=0;};int other=-1;
	if(a1>=MINA&&a2>=MINA){other=pieceNew();Piece&o=P[other];o.limb=q.limb;o.conn=q.conn;o.cut=true;o.anaes=q.anaes;o.anaesT=q.anaesT;o.blood=q.blood+2;xPieceCopy(pi,other);o.np=reduce(p2,n2,8);memcpy(o.p,p2,sizeof(V)*o.np);o.nr=m2;memcpy(o.r,r2,sizeof(V)*m2);
		BD[other]=BD[pi];o.c=q.c;setShape(other,false);}
	else if(a1<MINA){memcpy(p1,p2,sizeof p1);n1=n2;memcpy(r1,r2,sizeof r1);m1=m2;n=m;}
	for(int k=0;k<MAXK-1;k++)if(K[k].used&&(K[k].a==pi||K[k].b==pi)){Link&l=K[k];l.mark=1;bool isA=l.a==pi;if(side(isA?l.la:l.lb))continue;if(other<0){linkDel(k);continue;}if(isA)l.a=other;else l.b=other;}
	q.np=reduce(p1,n1,8);memcpy(q.p,p1,sizeof(V)*q.np);q.nr=m1;memcpy(q.r,r1,sizeof(V)*m1);q.blood+=2;setShape(pi,false);
	for(int k=0;k<MAXK-1;k++)if(K[k].used&&K[k].mark){K[k].mark=0;linkBuild(k);}
	for(int i=0;i<MAXD;i++)if(D[i].used&&D[i].att&&D[i].piece==pi&&!side(D[i].loc)){if(other<0){D[i].used=false;nDrops--;}else D[i].piece=other;}
	for(int i=0;i<MAXB;i++)if(B[i].used&&B[i].piece==pi&&!side(V{(B[i].a.x+B[i].b.x)/2,(B[i].a.y+B[i].b.y)/2})){if(other<0)B[i].used=false;else B[i].piece=other;}
	s32 t0=1<<30,t1=-t0;for(int i=0;i<2;i++){if(i&&other<0)break;Piece&z=P[i?other:pi];for(int j=0;j<z.np;j++)if(ab(dot(n,z.p[j]-A))<th/2+FX(.004)){s32 t=dot(d,z.p[j]-A);if(t<t0)t0=t;if(t>t1)t1=t;}}
	if(t1>t0){V s=A+(t0-FX(.02))*d,e=A+(t1+FX(.02))*d;limbSeg(pi,s,e,FX(.065),7,bloodCol(),24,0,140);limbSeg(pi,s,e,FX(.026)+th/2,2,bloodCol(),18,1);limbSeg(pi,s,e,FX(.010)+th/2,0,0,0,2);
		for(int i=0;i<2;i++)limbSpray(pi,A+rx(t0,t1)*d,FN,rx(FX(.7),FX(1.1)),rang(),3);V o=(th+400)*n;
		int b1=bleedNew(pi,A+t0*d+o,A+t1*d+o,rf(4,9),rf(6,10));if(b1>=0)B[b1].minr=.15f;if(q.limb==L_NECK||q.limb==L_HEAD){V m0=A+((t0+t1)/2)*d;int b3=bleedNew(side(V{0,q.limb==L_NECK?0:FX(-.04)})?pi:other>=0?other:pi,m0,m0,rf(5,8),16);if(b3>=0){Bleeder&z=B[b3];z.f0=.6f;z.f1=2.9f;z.d0=11833;z.d1=20935;z.vz0=FX(.6);z.vz1=FX(2.6);z.minr=.2f;}}if(other>=0){int b2=bleedNew(other,A+t0*d-o,A+t1*d-o,rf(4,9),rf(5,9));if(b2>=0)B[b2].minr=.15f;}}
	V c=wpt(pi,A+((t0+t1)/2)*d);s32 j=mq((s32)(q.mass*65536),force);impulse(pi,c,mq(j,FX(.35))*wn+mq(j,FX(.4))*wd);if(other>=0){j=mq((s32)(P[other].mass*65536),force);impulse(other,c,mq(j,FX(-.35))*wn+mq(j,FX(.4))*wd);}
	return true;
}
// a slash is resolved at once, but the pieces are actually cut one per frame: constant load, and the blade visibly travels through
struct Job{s8 pi;bool full,vit2;V A,B2;s32 th,force,o0,o1,L,w;u16 dir;};static Job J_[24];static int jh,jt;
int cutLine(V a,V b,s32 th,s32 force,bool shallow){
	int res=0;V ab_=b-a;u16 dir=iatan2(ab_.y,ab_.x);s32 L=vlen(ab_);V mid={(a.x+b.x)/2,(a.y+b.y)/2};
	for(int i=0;i<MAXP;i++)if(P[i].used&&nearP(i,mid,L/2)){
		Piece&q=P[i];V A=lpt(i,a),B2=lpt(i,b),d=B2-A;s32 t0=-(1<<30),t1=1<<30;bool hit=true;
		for(int k=0;k<q.np&&hit;k++){s32 den=dot(q.n[k],d),num=q.nd[k]-dot(q.n[k],A);if(ab(den)<16){if(num>0)hit=false;}else{s32 t=idiv64((s64)num<<16,den);if(den>0){if(t>t0)t0=t;}else if(t<t1)t1=t;}}
		if(!hit||t1-t0<40)continue;s32 o0=t0>0?t0:0,o1=t1<65536?t1:65536;if(o1<=o0)continue;bool full=(s64)(o1-o0)*10>=(s64)(t1-t0)*7;if(!full&&!shallow)continue;if(full)res++;
		V lc=A+((o0+o1)/2)*d;bool vit2=full&&q.conn&&alive&&((q.limb==L_HEAD&&capD(lc,BRAIN,mq(FX(.03),hkQ),0)<mq(FX(.05),hkQ))||(q.limb==L_CHEST&&capD(lc,HEART,FX(.06),FX(.03))<FX(.05)));
		int n=(jt+1)%24;if(n==jh)break;J_[jt]={(s8)i,full,vit2,A,B2,th,force,o0,o1,L,mq(t1-t0,L),dir};jt=n;}
	return res;
}
static void cutJob(){
	if(jh==jt)return;Job j=J_[jh];jh=(jh+1)%24;int i=j.pi;if(!P[i].used)return;Piece&q=P[i];V a=wpt(i,j.A),b=wpt(i,j.B2),ab_=b-a,dv=dirv(j.dir),wc=a+((j.o0+j.o1)/2)*ab_;int limb=q.limb;
	if(!j.full){strokeCut(a+j.o0*ab_,a+j.o1*ab_,FX(.026),FX(.018),14);impulse(i,wc,mq((s32)(q.mass*6553),j.force)*dv);return;}
	damage(i,(LIMB[limb].brk>90?40:LIMB[limb].brk)*(q.cut?.65f:1)+5);if(!cutPiece(i,a,b,j.th,j.force))return;xOnSever(limb,{wc.x*(1/65536.f),wc.y*(1/65536.f)});
	splat(DR,wc,FX(.8),FX(1.05),j.dir+rx(-3600,3600)+(CH(.3)?32768:0));splat(SM,wc,FX(.9),FX(1.2),rang());
	int n=2+(j.w*8>>16);for(int k=0;k<n;k++){s32 v=rx(FX(.2),FX(2));dropNew(a+rx(j.o0,j.o1)*ab_,v*dv+V{rx(FX(-.5),FX(.5)),rx(FX(-.2),FX(.9))},FX(-.4),rx(FX(.3),FX(2)),rf(3,7));}
	for(int k=0;k<2;k++)puff(a+rx(j.o0,j.o1)*ab_,rx(0,FX(.8))*dv,rx(12,24),FX(.05),FX(.26),REDP,16,PUFF);if(j.vit2)kill(true);else if(limb==L_NECK)kill();connectivity();
}
static void tear(int k){
	Link l=K[k];int a=l.a,b=l.b;V w=wpt(a,l.la);bool conn=P[a].conn||P[b].conn;int la=P[a].limb,lb=P[b].limb;linkDel(k);
	for(int e=0;e<2;e++){int pi=e?b:a,ot=e?la:lb;for(int i=0;i<32;i++)if(BRK[i].limb==P[pi].limb&&BRK[i].other==ot){const BreakD&d=BRK[i];
		for(int s=0;s<d.n-1;s++){V p=HK(P[pi].limb,VF(d.p[s])),q=HK(P[pi].limb,VF(d.p[s+1]));limbSeg(pi,p,q,FX(.06),7,bloodCol(),24,0,150);limbSeg(pi,p,q,FX(.034),0,0,0,1);limbSeg(pi,p,q,FX(.017),0,0,0,2);}
		V c=HK(P[pi].limb,VF(d.p[d.n/2]));limbSpray(pi,c,SM,rx(FX(.8),FX(1)),rang(),7);int bl=bleedNew(pi,HK(P[pi].limb,VF(d.p[0])),HK(P[pi].limb,VF(d.p[d.n-1])),rf(6,10),rf(6,10));if(bl>=0)B[bl].minr=.1f;}P[pi].blood+=2.5f;P[pi].cut=true;}
	splat(M_SplatterMedSpray05,2,w,FX(.9),FX(1.1),rang());for(int i=0;i<3;i++)splat(SM,w+V{rx(-7800,7800),rx(-7800,7800)},FX(.9),FX(1.1),rang());for(int i=0;i<6;i++)dropNew(w,{rx(FX(-1.2),FX(1.2)),rx(FX(-.3),FX(1.6))},FX(-.4),rx(FX(.4),FX(2.2)),rf(3,7));
	for(int i=0;i<4;i++)puff(w,{rx(FX(-.6),FX(.6)),rx(FX(-.5),FX(.6))},rx(15,27),FX(.06),FX(.3),REDP,17,PUFF);
	xOnTorn(a,{l.la.x*(1/65536.f),l.la.y*(1/65536.f)},b,{l.lb.x*(1/65536.f),l.lb.y*(1/65536.f)});stats.torn++;sndR(SND_Break1,3,1,.05f,w.x);sndR(SND_Bone1,4,1,.1f,w.x);float m=LIMB[la].brk>LIMB[lb].brk?LIMB[la].brk:LIMB[lb].brk;if(conn)damage(a,m*1.6f,true);connectivity();
}
// ---- reset ----------------------------------------------------------------
static void limbScale(){hkQ=opt.head==2?131072:opt.head==1?98304:65536;for(int i=0;i<17;i++){LIMB[i]=LIMB0[i];LimbD&L=LIMB[i];s32 ky=i==L_HEAD?hkQ:65536,kx=(s32)(ky*BODYW[opt.body%BO_N][i]),pp=i==L_HEAD?mq(144<<8,HEAD_TSq):144<<8;HKX[i]=kx;HKY[i]=ky;LSC[i]=idiv64((s64)pp<<16,ky);LSX[i]=idiv64((s64)pp<<16,kx);L.dens/=kx*(1/65536.f)*(ky*(1/65536.f));L.bx=mq(L.bx,kx);L.by=mq(L.by,ky);for(int j=0;j<L.n;j++){L.p[j].x=mq(L.p[j].x,kx);L.p[j].y=mq(L.p[j].y,ky);}}paintScale();}
void worldReset(bool room){
	memset(P,0,sizeof P);memset(K,0,sizeof K);memset(D,0,sizeof D);memset(B,0,sizeof B);memset(C,0,sizeof C);memset(F,0,sizeof F);memset(SP,0,sizeof SP);memset(BD,0,sizeof(BD));memset(PK,0,sizeof(PK));nPieces=nLinks=nDrops=0;arteries=0;wrists=0;jh=jt=0;limbScale();BD[MAXP].c=1<<20;
	for(int i=0;i<17;i++){const LimbD&L=LIMB[i];int k=pieceNew();Piece&q=P[k];q.limb=i;q.conn=true;q.np=L.n;for(int j=0;j<L.n;j++)q.p[j]={L.p[j].x>>4,L.p[j].y>>4};s32 x0=L.bx>>4,y0=L.by>>4,x1=x0+idiv64((s64)L.aw<<24,LSX[i]),y1=y0+idiv64((s64)L.ah<<24,LSC[i]);q.nr=4;q.r[0]={x0,y0};q.r[1]={x1,y0};q.r[2]={x1,y1};q.r[3]={x0,y1};
		BD[k].th=(u32)bam(L.rot);setShape(k,true);V p={L.x>>4,L.y>>4},c=q.c;s32 cs=qsin(BD[k].th+0x40000000u)>>4,sn=qsin(BD[k].th)>>4;p=p+V{mq(c.x,cs)-mq(c.y,sn),mq(c.x,sn)+mq(c.y,cs)};BD[k].x=p.x<<8;BD[k].y=p.y<<8;BD[k].c=cs<<4;BD[k].s=sn<<4;}
	float dist[17];for(int i=0;i<17;i++)dist[i]=-1;dist[L_HEAD]=0;float mx=0;for(int it=0;it<17;it++)for(int i=0;i<16;i++){const JointD&J=JNT[i];int c=J.child,p=J.parent;float l=vlen({J.b.x>>4,J.b.y>>4})*(1/65536.f);if(dist[c]>=0&&dist[p]<0)dist[p]=dist[c]+l;else if(dist[p]>=0&&dist[c]<0)dist[c]=dist[p]+l;}
	for(int i=0;i<17;i++)if(dist[i]>mx)mx=dist[i];for(int i=0;i<17;i++)vit[i]=.35f+(1-dist[i]/mx)*.65f;
	static const struct{s32 wx;V c;u8 a,arm[3];}RP[2]={{-65536,{FX(-.7849),FX(.3703)},L_FOREARMR,{L_BICEPR,L_FOREARMR,L_HANDR}},{65536,{FX(.7862),FX(.3761)},L_FOREARML,{L_BICEPL,L_FOREARML,L_HANDL}}};
	for(int i=0;i<(opt.pose>=1?0:2);i++){V w={RP[i].wx,CEY},c=RP[i].c;int a=RP[i].a;const LimbD&pv=LIMB[RP[i].arm[0]];V piv={pv.x>>4,pv.y>>4},lc=lpt(a,c);u16 d=iatan2(w.y-piv.y,w.x-piv.x)-iatan2(c.y-piv.y,c.x-piv.x);
		for(int j=0;j<3;j++){Body&q=BD[RP[i].arm[j]];V o={(q.x>>8)-piv.x,(q.y>>8)-piv.y};s32 cs=fcos(d),sn=fsin(d);q.x=(piv.x+mq(o.x,cs)-mq(o.y,sn))<<8;q.y=(piv.y+mq(o.x,sn)+mq(o.y,cs))<<8;q.th+=(u32)d<<16;q.s=qsin(q.th);q.c=qsin(q.th+0x40000000u);}
		V e=wpt(a,lc);int k=linkNew(LK_ROPE,a,lc,-1,w);K[k].len=vlen(w-e)+262;linkBuild(k);for(int j=0;j<8;j++)K[k].v[j]=K[k].pv[j]=w+(j*9362)*(e-w);}
	for(int i=0;i<16;i++){const JointD&J=JNT[i];int k=linkNew(LK_LIMB,J.child,HK(J.child,VF(J.a)),J.parent,HK(J.parent,VF(J.b)));K[k].def=i;linkBuild(k);}
	for(int i=0;i<MAXP;i++)if(P[i].used)X_REST[P[i].limb]=BD[i].y*(1/16777216.f);if(opt.pose>=1){s32 dy=(FLY+FX(1.119))<<8;for(int i=0;i<MAXP;i++)if(P[i].used)BD[i].y+=dy;}
	health=lowest=100;alive=true;stressv=0;bpm=70;xReset();paintReset(true,room);
}
V focusPoint(){s32 x=0,y=0,n=0;for(int i=0;i<MAXP;i++)if(P[i].used&&(P[i].limb==L_CHEST||P[i].limb==L_HEAD||P[i].limb==L_ABDOMEN)){s32 w=(s32)(P[i].mass*256)+1;x+=(BD[i].x>>14)*w;y+=(BD[i].y>>14)*w;n+=w;}return n?V{(x/n)<<6,(y/n)<<6}:V{0,0};}
// ---- step -----------------------------------------------------------------
static void ropeSim(Link&k){
	const int N=8;V a=wpt(k.b,k.lb),b=wpt(k.a,k.la);s32 seg=k.len/(N-1);
	for(int i=1;i<N-1;i++){V v={k.v[i].x-k.pv[i].x,k.v[i].y-k.pv[i].y};v.x-=v.x>>6;v.y-=v.y>>6;k.pv[i]=k.v[i];k.v[i]=k.v[i]+v+V{0,-gravQ/4};}
	for(int it=0;it<2;it++){k.v[0]=a;k.v[N-1]=b;for(int i=0;i<N-1;i++){V d=k.v[i+1]-k.v[i];s32 l=vlen(d);if(l>seg&&l>2){V c=idiv64((s64)(l-seg)<<15,l)*d;if(i)k.v[i]=k.v[i]+(i==N-2?V{c.x*2,c.y*2}:c);if(i<N-2)k.v[i+1]=k.v[i+1]-(i==0?V{c.x*2,c.y*2}:c);}}}
	for(int i=1;i<N-1;i++)for(int e=0;e<2;e++){V o=e?b:a,d=k.v[i]-o;s32 m=seg*(e?N-1-i:i),l=vlen(d);if(l>m&&l>2)k.v[i]=o+idiv64((s64)m<<16,l)*d;}   // never further from either end than the rope allows
	{s32 d=vlen(b-a),s=k.len-d,m=k.len/24;if(s<m){s32 f=s<=0?65536:idiv64((s64)(m-s)<<16,m);for(int i=1;i<N-1;i++){V q=a+(i*9362)*(b-a);k.v[i]=k.v[i]+f*(q-k.v[i]);k.pv[i]=k.pv[i]+f*(q-k.pv[i]);}}}   // taut: straight line
	k.v[0]=a;k.v[N-1]=b;for(int i=1;i<N-1;i++)if(k.v[i].y<FLY+900)k.v[i].y=FLY+900;
}
static void dropDraw(Drop&d){if(d.kind==DK_TEAR){d.prev=d.piece>=0?d.loc:d.pos;return;}
	if(d.kind==DK_ACID&&d.piece>=0){int i=d.piece;limbSeg(i,d.prev,d.loc,FX(.022),3,RGBf(.42f,.42f,.06f),10,0);limbSeg(i,d.prev,d.loc,FX(.012),0,0,0,1,230);limbSeg(i,d.prev,d.loc,FX(.009),0,0,0,2,100);limbSeg(i,d.prev,d.loc,FX(.010),4,RGBf(.42f,.48f,.12f),8,0);if(CH(.3))puff(wpt(i,d.loc),{rx(FX(-.05),FX(.05)),rx(FX(.15),FX(.4))},rx(18,30),FX(.03),FX(.11),RGBf(.72f,.8f,.45f),9,X_Puff1+rnd()%3);damage(i,.22f);d.prev=d.loc;return;}
	if(d.piece>=0){limbSeg(d.piece,d.prev,d.loc,FX(.0095),7,d.c,d.al,0);d.prev=d.loc;}else{if(!skyAt(d.pos.y))canSeg(d.prev,d.pos,FX(.0095),d.c,d.al);d.prev=d.pos;}}
static void attach(Drop&d,int pc){d.att=true;d.piece=pc;if(pc>=0){d.loc=lpt(pc,d.pos);d.prev=d.loc;}else d.prev=d.pos;}
static void drops(){
	for(int i=0;i<MAXD;i++)if(D[i].used){Drop&d=D[i];
		if(!d.att){d.vel.y-=GDROP;d.vel.x-=d.vel.x>>6;d.pos=d.pos+DTq*d.vel;d.z+=mq(d.vz,DTq);d.life--;bool hit=false;if(d.pos.y<FLY){d.pos.y=FLY-260;hit=true;}if(ab(d.pos.x)>WLX)hit=true;if(d.z>=0){if(skyAt(d.pos.y)){if(d.z>FX(1.5)){d.used=false;nDrops--;continue;}}else hit=true;}
			if(hit){if(d.pos.y<FLY)xOnLand({d.pos.x*(1/65536.f),FLY/65536.f},d.liq*(1/60.f),d.kind);if(d.kind==DK_TEAR){d.used=false;nDrops--;continue;}attach(d,-1);if(!skyAt(d.pos.y))canTint(M_SplatSmall01+rnd()%3,d.pos,rang(),d.kind?FX(.6):rx(FX(.4),FX(.8)),d.c,d.al);}else if((frame+i)%3==0&&d.life<114){int pc=pick(d.pos);if(pc>=0)attach(d,pc);}
			if(d.pos.y<-HHq||d.life<-120){d.used=false;nDrops--;}}
		else{d.liq--;if(((frame+i)&3)==0||!d.dy){if(d.afm<256)d.afm+=19;d.dy=-(GDROP*256)/(d.fr*d.afm);if(!gravQ)d.liq-=2;}
			if(d.piece>=0){Piece&q=P[d.piece];d.loc=d.loc+dirL(d.piece,{0,d.dy});V o=d.loc-d.prev;if(ab(o.x)+ab(o.y)>1200||d.liq<=0)dropDraw(d);
				if(((frame+i)&3)==1){d.pos=wpt(d.piece,d.loc);if(!inside(q,d.loc,FX(.004))){dropDraw(d);int p=pick(d.pos);if(p>=0)attach(d,p);else{Body&b=BD[d.piece];d.vel={(b.vx*15>>3)+rx(-3000,3000),b.vy*15>>3};d.att=false;d.piece=-1;d.z=FX(-.5);d.vz=rx(FX(.05),FX(.5));d.life=108;}}}}
			else{if(d.pos.y>=FLY&&d.pos.y+d.dy<FLY)xOnLand({d.pos.x*(1/65536.f),FLY/65536.f},d.liq*(1/60.f),d.kind);d.pos.y+=d.dy;if(d.prev.y-d.pos.y>1200||d.liq<=0)dropDraw(d);if(d.pos.y<-HHq)d.liq=0;}
			if(d.liq<=0){if(d.kind&&d.kind<5){if(d.piece>=0)limbTex(d.piece,d.loc,S_BrainMatter01+d.kind-1);else if(d.att)canTex(d.pos,S_BrainMatter01+d.kind-1);}d.used=false;nDrops--;}}
	}
}
static void bleeders(){for(int i=0;i<MAXB;i++)if(B[i].used){Bleeder&b=B[i];float k=b.life/b.max;b.acc+=b.rate*(b.minr+(1-b.minr)*k)*DT;
	if(b.acc>=1){b.acc-=1;s32 t=rnd()&0xFFFF;V l=b.a+t*(b.b-b.a),w=wpt(b.piece,l);
		if(b.f1>0){s32 f=(s32)(rf(b.f0,b.f1)*(.3f+.7f*k)*65536);f=mq(f,42600+(fsin((u16)(frame*1560))*22936>>16));V dv=dirW(b.piece,f*dirv(rx(b.d0,b.d1)));dropNew(w,dv,FX(-.4),gravQ?rx(b.vz0,b.vz1):rx(b.vz0,b.vz1)/7,rf(1.75f,6));if(!gravQ)xBleedPush(b.piece,{w.x*(1/65536.f),w.y*(1/65536.f)},{dv.x*(1/65536.f),dv.y*(1/65536.f)});}
		else{if(!gravQ)xBleedPush(b.piece,{w.x*(1/65536.f),w.y*(1/65536.f)},{0,0});int n0=nDrops;dropNew(w,{0,0},FX(-.4),1300,rf(2,6));if(nDrops>n0)for(int j=0;j<MAXD;j++)if(D[j].used&&!D[j].att&&D[j].pos.x==w.x&&D[j].pos.y==w.y){attach(D[j],b.piece);D[j].loc=D[j].prev=l;break;}}}
	b.life-=DT;if(b.life<=0)b.used=false;}}
u32 tPh;
void worldStep(bool slow){
	frame++;timeNow+=slow?DT*.35f:DT;nSubs=slow?3:NSUB;{u32 t=cpuGetTiming();physStep();tPh=cpuGetTiming()-t;}cutJob();xStep(slow?DT*.35f:DT);static u8 sk;if(slow&&++sk%3)return;int torn=-1;
	for(int i=0;i<MAXK-1;i++)if(K[i].used){Link&k=K[i];PLink&p=PK[i];
		if(k.type==LK_LIMB){s32 j=isq64((s64)p.jx*p.jx+(s64)p.jy*p.jy),lim=(s32)JNT[k.def].brk*245;V d=wpt(k.a,k.la)-wpt(k.b,k.lb);s32 s=ab(d.x)+ab(d.y);float q=0;if(s>FX(.03)){float z=vlen(d)*(1/1966.f);if(z>1)q+=z*z-1;}if(j>lim)q+=((float)j/lim-1)*6;if(q>0){if(q>20)q=20;k.str-=q*DT;if(alive)stressv=clf(stressv+DT*q*.3f,0,1);if(k.str<=0&&torn<0)torn=i;}else if(k.str<1)k.str+=DT*.25f;}
		else if(k.type==LK_ROPE)ropeSim(k);
		else if(k.type==LK_STAPLE&&isq64((s64)p.jx*p.jx+(s64)p.jy*p.jy)>(k.group==77?620:260)*583){V w=wpt(k.a,k.la);bool sewn=k.group==77;linkDel(i);if(sewn)connectivity();else casing(S_Staple,w);snd(SND_Staple1,1,.1f,w.x);}
	}
	if(torn>=0)tear(torn);
	s32 lastV=0,lx=0;int nsp=0;for(int i=0;i<MAXP;i++)if(BD[i].on&&BD[i].hit>546){Body&b=BD[i];Piece&q=P[i];s32 v=b.hit*30;if(v>lastV){lastV=v;lx=b.x>>8;}V p=wpt(i,q.p[(b.hitn&7)%q.np]);
		if(q.blood>.2f&&nsp<4&&!thrown[i]){nsp++;thrown[i]=8;s32 s=cl(FX(.36)+v/7,FX(.36),FX(1.05));splat(SM,p,mq(s,FX(.8)),mq(s,FX(1.1)),rang());if(v>FX(3.5))splat(DR,p,FX(.5),FX(.8),(b.hitn&48)==0?16384:(b.hitn&48)==16?0:(b.hitn&48)==32?32768:49152);q.blood-=.12f;}
		if(v>FX(6)&&alive&&q.conn)damage(i,(v*(1/65536.f)-5)*.5f);}
	for(int i=0;i<MAXP;i++)if(thrown[i])thrown[i]--;
	static int thud;if(thud)thud--;if(lastV>FX(1.2)&&!thud){sndR(SND_Thud1,3,clf(lastV*(1/458752.f),.12f,1),.1f,lx);thud=5;}
	drops();bleeders();
	for(int i=0;i<MAXC;i++)if(C[i].used){Casing&c=C[i];c.v.y-=GDROP;c.p=c.p+DTq*c.v;c.a+=c.w;if(c.p.y<FLY+980){c.p.y=FLY+980;if(!c.snd){c.snd=true;if(c.spr==S_ShellCasingsShotgun)snd(SND_ShellSG,.8f,.2f,c.p.x);else if(c.spr==S_Staple)sndR(SND_Staple1,2,.6f,.1f,c.p.x);else sndR(SND_Shell1,3,.7f,.2f,c.p.x);}c.v.y=-c.v.y*2/5;c.v.x=c.v.x*3/5;c.w/=2;if(ab(c.v.y)<FX(.3)){c.v={0,0};c.w=0;}}if(ab(c.p.x)>WLX)c.v.x=-c.v.x/2;if(--c.life<=0)c.used=false;}
	for(int i=0;i<MAXF;i++)if(F[i].used){Puff&f=F[i];f.v.x-=f.v.x*5>>7;f.v.y-=f.v.y*5>>7;f.p=f.p+DTq*f.v;f.a+=f.w;if(--f.life<=0)f.used=false;}
	for(int i=0;i<MAXP;i++)if(P[i].used){if(P[i].anaesT>0)P[i].anaesT-=DT;if(P[i].drug>0)P[i].drug-=.1f;}
	stressv=clf(stressv-DT*.06f,0,1);float tb=alive?62+stressv*95+(1-health*.01f)*25:0;bpm+=(tb-bpm)*DT*1.5f;
}
// ---- draw -----------------------------------------------------------------
static void spike(const Spike&s,s32 u1){V a=s.p-((65536-s.t)*3/10)*dirv(s.ang);if(u1==65536)fxs(X_White,a+V{800,-1400},s.ang,FX(.74),FX(.02),0,9);spr(S_Spike,a,s.ang,65536,65536,0x7fff,31,0,u1);}
void worldDraw(){
	if(ordDirty){ordDirty=false;nOrd=0;for(int l=0;l<17;l++)for(int i=0;i<MAXP;i++)if(P[i].used&&P[i].limb==l&&!xHidden(i))ord[nOrd++]=i;}
	bodyPass({FX(.018),FX(-.03)},true,ord,nOrd);
	for(int i=0;i<MAXS;i++)if(SP[i].used)spike(SP[i],65536);
	xDrawBack();bodyPass({0,0},false,ord,nOrd);xDrawFront();
	for(int i=0;i<MAXS;i++)if(SP[i].used&&SP[i].f0>0)spike(SP[i],SP[i].f0);
	for(int i=0;i<MAXK-1;i++)if(K[i].used){Link&k=K[i];if(k.type==LK_NAIL&&k.def==4)continue;else if(k.type==LK_STAPLE&&k.group==77&&k.def==9)continue;else if(k.type==LK_NAIL)spr(k.def>=3?S_Bolt:S_Nail01+k.def,wpt(k.a,k.la),k.def>=3?k.ang:0,65536,65536);else if(k.type==LK_STAPLE&&k.group==77)line(wpt(k.a,k.la),wpt(k.b,k.lb),FX(.016),RGBf(.1f,.06f,.1f)&0x7fff,28);else if(k.type==LK_STAPLE)spr(S_Staple,wpt(k.a,k.la),bang(k.a)+k.ang,65536,65536);
		else if(k.type==LK_ROPE){V nl[8];for(int j=0;j<8;j++){V d=vnorm(k.v[j<7?j+1:7]-k.v[j?j-1:0]);nl[j]={-mq(d.y,1400),mq(d.x,1400)};}s32 u=0;for(int j=0;j<7;j++){s32 l=vlen(k.v[j+1]-k.v[j]);ropeQuad(k.v[j],k.v[j+1],nl[j],nl[j+1],u,u+l,31);u=(u+l)%14563;}}}
	for(int i=0;i<MAXD;i++)if(D[i].used){Drop&d=D[i];V p=d.att&&d.piece>=0?wpt(d.piece,d.loc):d.pos;if(d.kind&&d.kind<5)spr(S_BrainMatter01+d.kind-1,p,(u16)(d.life*900),65536,65536);else if(!d.att){s32 v=vlen(d.vel);fxs(X_Drop,p,iatan2(d.vel.y,d.vel.x),cl(FX(.045)+v/60,FX(.045),FX(.1)),FX(.032),d.c&0x7fff,d.al+3);}else fxs(X_Disc,p,0,FX(.03),FX(.036),d.c&0x7fff,d.al+2);}
	for(int i=0;i<MAXC;i++)if(C[i].used)spr(C[i].spr,C[i].p,C[i].a,65536,65536,0x7fff,C[i].life>30?31:C[i].life+1);
	for(int i=0;i<MAXF;i++)if(F[i].used){Puff&f=F[i];s32 t=((f.max-f.life)<<16)/f.max,s=f.s0+mq(f.s1-f.s0,t);fxs(f.spr,f.p,f.a,s,s,f.c&0x7fff,1+mq(f.al,65536-t));}
}

#include "xplat_nds.inl"
