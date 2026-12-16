#ifdef __NDS__
#include "g.h"
static inline float xr(float a,float b){return rf(a,b);}static inline bool ch(float p){return (int)(rnd()&0xFFFF)<(int)(p*65536);}
#else
#include "game.h"
#include "data.h"
static inline float xr(float a,float b){return rf(a,b);}static inline bool ch(float p){return chance(p);}
#endif
#include "extra.h"
#define PI_ 3.14159265f
#define CLAMP(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
Opt opt={1,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,1,{0},0};float xSlow=1;F2 xPad;u8 recent[8];
#ifdef __NDS__
#define X_FEW_ 1
#else
#define X_FEW_ 0
#endif
const int X_FEW=X_FEW_;Stats stats;float xBlood=100,xAir=100,xShake,xFlash,xStun;bool xVitalGone,xTapUsed;int xLetter;XP xp[MAXP];
static float GY=9.81f;static int cause,lastCause=-1;static float lifeT;
static float pain,spasm,twT,voT,tearT,blinkT=2,blinkN,reT,tickT;static int eyesGone,organs,faceHits;static bool headSeen;
// head landmarks, in head units (before the head size option)
static const F2 EYE[2]={{-.0376f,.0896f},{.0397f,.0896f}},NOSE={-.0083f,.036f},MOUTH={-.0056f,.004f};
static inline F2 hp(F2 a){return{headK()*bodyK()*a.x,headK()*a.y};}
static bool isArm(int l){return l==L_HANDL||l==L_HANDR||l==L_FOREARML||l==L_FOREARMR||l==L_BICEPL||l==L_BICEPR;}
static bool isTorso(int l){return l==L_CHEST||l==L_WAIST||l==L_ABDOMEN;}
static bool isLeg(int l){return !isArm(l)&&!isTorso(l)&&l!=L_HEAD&&l!=L_NECK;}
static int headPiece(F2 l){for(int i=0;i<X_NP;i++)if(pUsed(i)&&pLimb(i)==L_HEAD&&pIn(i,l,.004f))return i;return -1;}
// ---- voice -----------------------------------------------------------------
static bool muteMouth;
AlbR xAlb;static int vicName;static float vicP=1;                                                              // every victim has a slightly different voice
static void bub(int id,bool force);
static void say(int id,int n,float vol,float gap,float pitch=1){if(!alive||voT>0||muteMouth)return;voT=gap;
	{static const u8 SC[6]={0,2,3,4,6,7},GR[4]={0,1,8,5};if(id==SND_Scream1)bub(SC[(int)xr(0,5.9f)],false);else if(id==SND_Grunt1&&ch(.4f))bub(GR[(int)xr(0,3.9f)],false);else if(id==SND_Laugh)bub(9,false);}
	if(!opt.voice)return;static const float BP[BO_N]={1,1,.84f,1.16f,.80f,1,1,1.45f};float pt=vicP*BP[opt.body%BO_N],x=focusF().x;int k=n>1?(int)xr(0,n-.01f):0;
	if(opt.body==BO_WOMAN){if(id==SND_Grunt1){id=SND_FGrunt1;k&=1;}else if(id==SND_Scream1)id=SND_FScream1;else pt*=1.42f;}
	else if(opt.body==BO_ROBOT){if(id==SND_Scream1){sndF(SND_Zap,vol*.7f,.1f,x,1.3f);sndF(SND_Beep,vol,.1f,x,.55f);return;}sndF(SND_Beep,vol,.2f,x,xr(.4f,1.2f));return;}
	else if(opt.body==BO_SKEL){sndF(SND_Bone1+(int)xr(0,3.9f),vol*.8f,.2f,x,1.4f);if(id!=SND_Scream1)return;pt*=.7f;}
	sndF(id+k,vol,.07f,x,pitch*pt);}
// ---- free objects ----------------------------------------------------------
struct Org{bool on,hit;s16 spr;F2 p,v;float a,w,life,s;};static Org O_[14];
struct Stuck{bool on;s8 pc;u8 kind;F2 l;float ang,t;};static Stuck Z[26];enum{ZK_KNIFE,ZK_BOLT,ZK_TRAP,ZK_REV,ZK_REVOPEN,ZK_GLUE,ZK_STUB};
struct Bomb{bool on,rest;u8 kind;F2 p,v;float a,w,t;};static Bomb G_[6];enum{BK_GREN,BK_RC,BK_TRAP};
struct Rocket{bool on;F2 p,d,to;};static Rocket RK[3];
static s16 tearQ[10];static int nTear;
// ---- strips of skin: they come off where you pull, hang from the body, and once torn off can be dragged around ------
#define SN 8
#define SHN 6
struct Sheet{bool on,att,rest,gut;s8 pc,limb,hold;F2 a,u;float L,len,w;F2 p[SN],q[SN],wr;};static Sheet SH[SHN];
struct Peeled{s8 limb;F2 a,u;float len,w;};static Peeled PE[24];static int nPE;static int shHeld=-1;static F2 shTo;static float peelS;
static void organ(int spr,F2 p,F2 v,float s=1,float life=45){int k=-1;float m=1e9;for(int i=0;i<14;i++){if(!O_[i].on){k=i;break;}if(O_[i].life<m){m=O_[i].life;k=i;}}O_[k]={true,false,(s16)spr,p,v,xr(0,6.28f),xr(-4,4),life,s};}
static void stick(int pc,int kind,F2 l,float ang,float t=0){int k=-1;for(int i=0;i<26;i++)if(!Z[i].on){k=i;break;}if(k<0)k=(int)xr(0,25.9f);Z[k]={true,(s8)pc,(u8)kind,l,ang,t};}
static F2 zPos(const Stuck&z){return z.pc<0?z.l:l2w(z.pc,z.l);}
// organs leave the body once each: bit 0-1 lungs, 2 heart, 3 liver, 4 stomach, 5 guts, 6-7 kidneys
static void organOut(int limb,F2 w,int n){static const u8 OF[3][3]={{0,1,2},{3,4,4},{5,6,7}};static const s16 SP_[8]={S_Lung,S_Lung,S_HealthBarHeart,S_Liver,S_Stomach,S_Guts,S_Kidney,S_Kidney};int g=limb==L_CHEST?0:limb==L_ABDOMEN?1:limb==L_WAIST?2:-1;if(g<0)return;
	for(int k=0;k<3&&n>0;k++){int b=OF[g][k];if(organs>>b&1)continue;if(b==2&&alive&&!xVitalGone)continue;organs|=1<<b;organ(SP_[b],w,{xr(-.5f,.5f),xr(.1f,.9f)},b==2?.42f:1);n--;for(int j=0;j<2;j++)dropF(w,{xr(-.5f,.5f),xr(0,.8f)},-.4f,xr(.3f,1.5f),xr(2,6),.009f,0);sndF(SND_Squish1+(int)xr(0,3.9f),1,.1f,w.x);}}
// ---- shared effects --------------------------------------------------------
static void flameP(F2 p,F2 v,float life,float s){float q=xr(0,1);puffF(p,v,life,s*.4f,s,q<.4f?0xff5a10:q<.8f?0xff9a20:0xffd860,.75f,true);}
static void smoke(F2 p,float s,float al=.35f){puffF(p,{xr(-.12f,.12f),xr(.25f,.6f)},xr(.5f,1.1f),s*.5f,s*1.6f,0x2a2826,al,false);}
static void nosebleed(int i,float k){F2 n=hp(NOSE);if(pIn(i,n,.01f))bleedF(i,n-F2{.006f,0},n+F2{.006f,0},xr(4,8),2.2f*k);}
static void bruise(int i,F2 l,float s,float k){stainL(i,1,l,s*1.5f,0x3c2048,.30f*k);stainL(i,1,l+F2{xr(-.01f,.01f),xr(-.01f,.01f)},s,0x701428,.34f*k);}
static int neighbour(int i,int nth){for(int k=0;k<X_NK;k++)if(kUsed(k)&&kType(k)==LK_LIMB&&(kA(k)==i||kB(k)==i)&&nth--==0)return kA(k)==i?kB(k):kA(k);return -1;}
static void crushJoints(int i,F2 w,float r,float amount){for(int k=0;k<X_NK;k++)if(kUsed(k)&&kType(k)==LK_LIMB&&(kA(k)==i||kB(k)==i)){float d=fl(kPos(k)-w);if(d<r){kStr(k)-=amount*(1-.6f*d/r);if(kStr(k)<=0&&nTear<10)tearQ[nTear++]=k;}}}
static void burnPiece(int i,F2 l,float dt){XP&x=xp[i];if(x.burn<3)x.burn+=dt*5;x.chr+=dt;F2 q=l+F2{xr(-.04f,.04f),xr(-.04f,.04f)};stainL(i,7,q,xr(.08f,.15f),ch(.3f)?0x3a1206:0x0c0806,.13f);if(x.chr>.9f&&ch(.16f)){cutL(i,1,q,q,xr(.02f,.045f),.6f);if(x.chr>2&&ch(.5f))cutL(i,2,q,q,xr(.015f,.03f),.5f);}}
static void ceilDrip(F2 p);static bool GD_snow();static void GD_snowHit(F2 c,float R);
void explodeAt(F2 c,float R){
	stats.booms++;xShake=.45f;xFlash=.14f;sndF(SND_Explosion,1,.08f,c.x);ropeHit(c,R*.22f);bool hurt=false;
	for(int i=0;i<X_NP;i++)if(pUsed(i)){F2 d=pPos(i)-c;float l=fl(d);if(l>R+pRad(i))continue;float f=CLAMP(1-l/(R+pRad(i)),0,1);F2 u=l>.02f?(1/l)*d:F2{0,1};u.y+=.35f;pPush(i,pPos(i)+F2{xr(-.03f,.03f),xr(-.03f,.03f)},(pMass(i)*9*f)*u);pSpin(i,xr(-14,14)*f);
		int n=(int)(f*5);for(int j=0;j<n;j++){F2 q=pRnd(i);stainL(i,7,q,xr(.12f,.24f),0x0a0706,.5f);if(f>.35f){cutL(i,1,q,q,xr(.03f,.08f)*f*1.6f,.8f);if(ch(f))cutL(i,2,q,q,xr(.02f,.05f)*f*1.4f,.7f);}if(j<2)sprayL(i,q,xr(.7f,1.1f),7);}
		if(f>.3f&&n)bleedF(i,pRnd(i),pRnd(i),xr(3,8),5*f);xp[i].chr+=f;if(pConn(i)){hurt=true;dmg(i,26*f*f);if(f>.55f)vitalF(i,w2l(i,c),c,R*.10f);}if(f>.6f)organOut(pLimb(i),pPos(i),2);}
	for(int k=0;k<X_NK;k++)if(kUsed(k)){F2 q=kPos(k);float d=fl(q-c);if(kType(k)==LK_LIMB){if(d<R*.5f){kStr(k)-=1.5f*(1-d/(R*.55f));if(kStr(k)<=0&&nTear<10)tearQ[nTear++]=k;}}else if(kType(k)!=LK_ROPE&&d<R*.35f)kDel(k);}
	ceilDrip(c+F2{0,.4f});if(GD_snow())GD_snowHit(c,R);for(int i=0;i<X_NP;i++)if(pUsed(i)&&fl(pPos(i)-c)<R)xStrike(i,9);stainW(c,R*1.1f,0x050403,.75f);stainW(c,R*.6f,0x020202,.8f);for(int i=0;i<(hurt?4:0);i++)splatW(i&1?SK_LARGE:SK_SMALL,c+F2{xr(-.3f,.3f)*R,xr(-.3f,.3f)*R},.8f,1.1f,xr(0,6.28f));
	for(int i=0;i<9;i++){F2 u=xr(.4f,2.4f)*fdir(xr(0,6.28f));puffF(c+.08f*u,u,xr(.25f,.55f),.12f,xr(.35f,.7f)*R,i%3?0xff7a18:0xffd060,.9f,true);}for(int i=0;i<6;i++)smoke(c+F2{xr(-.2f,.2f),xr(-.1f,.2f)},xr(.25f,.5f)*R+.1f,.5f);
	for(auto&s:SH)if(s.on){s.rest=false;for(int j=0;j<SN;j++){F2 d=s.p[j]-c;float l=fl(d);if(l<R)s.q[j]=s.q[j]-(.05f*(1-l/R)/(l+.05f))*d;}}
	for(int i=0;i<14;i++)if(O_[i].on){F2 d=O_[i].p-c;float l=fl(d);if(l<R)O_[i].v=O_[i].v+(2.5f*(1-l/R)/(l+.05f))*d;}
	for(int i=0;i<6;i++)if(G_[i].on&&G_[i].kind!=BK_TRAP&&fl(G_[i].p-c)<R*.7f&&G_[i].t>.12f)G_[i].t=xr(.05f,.15f);       // chain reaction
}
static bool peeled(int limb,F2 l,int skip=-1){for(int i=0;i<nPE&&i<24;i++)if(i!=skip&&PE[i].limb==limb){const Peeled&e=PE[i];F2 d=l-e.a;float s=d.x*e.u.x+d.y*e.u.y,c=fabsf(d.y*e.u.x-d.x*e.u.y);if(s>-.01f&&s<e.len&&c<e.w*.42f)return true;}return false;}
static int sheetAt(F2 w,int&node){int b=-1;float bd=.10f;for(int i=0;i<SHN;i++)if(SH[i].on)for(int j=SH[i].att?2:0;j<SN;j++){float d=fl(SH[i].p[j]-w);if(d<bd){bd=d;b=i;node=j;}}return b;}
static bool sheetGrab(F2 w){int n=0,i=sheetAt(w,n);if(i<0)return false;shHeld=i;SH[i].hold=n;SH[i].rest=false;shTo=w;return true;}
static void sheetDrop(){if(shHeld>=0){SH[shHeld].hold=-1;shHeld=-1;}}
static void sheetStart(int i,F2 l,F2 u){
	int limb=pLimb(i);if(peeled(limb,l)){sndF(SND_Dull1,.4f,.1f,0);return;}F2 q=l;for(int k=0;k<12&&pIn(i,q-.01f*u,-.004f)&&!peeled(limb,q-.01f*u);k++)q=q-.01f*u;                  // back to a natural edge if one is near
	float L=.02f;while(L<.44f&&pIn(i,q+(L+.02f)*u,0)&&!peeled(limb,q+(L+.02f)*u))L+=.02f;if(L<.05f)return;
	int k=-1;for(int j=0;j<SHN;j++)if(!SH[j].on){k=j;break;}if(k<0)for(int j=0;j<SHN&&k<0;j++)if(!SH[j].att)k=j;if(k<0)k=0;Sheet&s=SH[k];s={};s.on=s.att=true;s.pc=i;s.limb=limb;s.a=q;s.u=u;s.L=L;s.len=.012f;s.w=.15f;F2 w=l2w(i,q);for(int j=0;j<SN;j++)s.p[j]=s.q[j]=w;s.wr={-u.y,u.x};s.hold=SN-1;shHeld=k;
	sheetTex(k,limb,q,u,L,s.w);if(nPE>=24){memmove(PE,PE+1,sizeof(Peeled)*23);nPE=23;}PE[nPE++]={s.limb,q,u,s.len,s.w};sndF(SND_Squish1+(int)xr(0,3.9f),.8f,.1f,w.x);pain=CLAMP(pain+.4f,0,1);voT=0;say(SND_Scream1,2,.9f,1.4f);}
// the front moves on as long as the held end is further away than the loose skin can reach
static void sheetPull(Sheet&s,F2 to){
	if(s.gut){F2 w=l2w(s.pc,s.a);float d=fl(w-to);while(d>s.len+.01f&&s.len<s.L){s.len+=.012f;if(ch(.10f)){dropF(w,{xr(-.3f,.3f),xr(0,.3f)},-.4f,xr(.2f,.8f),3,.008f,0);if(pConn(s.pc))dmg(s.pc,.5f);}if(ch(.06f))sndF(SND_Squish1+(int)xr(0,3.9f),.5f,.2f,to.x);}if(d>s.L*1.10f){s.att=false;sndF(SND_Squish4,1,.1f,w.x);if(pConn(s.pc))dmg(s.pc,6);for(int j=0;j<5;j++)dropF(w,{xr(-.6f,.6f),xr(0,.8f)},-.4f,xr(.3f,1.4f),4,.009f,0);}return;}
	F2 n={-s.u.y,s.u.x};for(int k=0;k<6;k++){F2 f=s.a+s.len*s.u;float d=fl(l2w(s.pc,f)-to);if(d<=s.len+.008f)return;
		if(s.len>=s.L){if(d>s.len*1.12f+.03f){s.att=false;s.wr=-1.f*s.wr;F2 w=l2w(s.pc,f);sndF(SND_Squish1+(int)xr(0,3.9f),1,.1f,w.x);sndF(SND_Break1,.4f,.1f,w.x,1.5f);for(int j=0;j<4;j++)dropF(w+F2{xr(-.05f,.05f),xr(-.05f,.05f)},{xr(-.4f,.4f),xr(0,.6f)},-.4f,xr(.3f,1.2f),xr(2,5),.008f,0);if(pConn(s.pc))dmg(s.pc,2.5f);}return;}
		float o=s.len;s.len+=.012f;if(s.len>s.L)s.len=s.L;f=s.a+s.len*s.u;float h=s.w*.5f*xr(.92f,1.03f);F2 m=s.a+.5f*(o+s.len)*s.u;segL(s.pc,1,f-h*n,f+h*n,.022f,0x5a0a0a,.6f);cutL(s.pc,1,m-h*n,m+h*n,.019f);segL(s.pc,2,m-h*n,m+h*n,.018f,0x7a1010,.16f);
		for(int i=0;i<nPE;i++)if(PE[i].limb==s.limb&&fl2(PE[i].a-s.a)<1e-6f)PE[i].len=s.len;
		P[s.pc].blood+=.02f;peelS=.14f;dmg(s.pc,.28f);if(ch(.13f))bleedF(s.pc,m-h*n,m+h*n,xr(2,4),1.4f);if(ch(.12f))dropF(l2w(s.pc,f+xr(-h,h)*n),{xr(-.3f,.3f),xr(0,.3f)},-.4f,xr(.2f,.8f),xr(2,4),.007f,0);if(ch(.08f))sndF(SND_Squish1+(int)xr(0,3.9f),.45f,.2f,to.x);}}
static void sheets(float dt){
	if(peelS>0)peelS-=dt;for(int k=0;k<SHN;k++)if(SH[k].on){Sheet&s=SH[k];
		if(s.att){F2 f=s.a+s.len*s.u;if(!pUsed(s.pc)||pLimb(s.pc)!=s.limb||!pIn(s.pc,f,.03f)){int o=-1;for(int i=0;i<X_NP;i++)if(pUsed(i)&&pLimb(i)==s.limb&&pIn(i,f,.03f))o=i;if(o>=0)s.pc=o;else s.att=false;}}
		if(s.att&&s.hold>=0)sheetPull(s,shTo);if(s.rest&&s.hold<0&&!s.att)continue;
		const float seg=s.len/(SN-1),g=GY*dt*dt,fy=X_FL+.028f,xw=X_W-.02f;F2 an=s.att?l2w(s.pc,s.a+s.len*s.u):F2{0,0};float mv=0;
		for(int j=0;j<SN;j++){F2 v=.975f*(s.p[j]-s.q[j]);float m=fl2(v);if(m>mv)mv=m;if(m>.0144f)v=(.12f/sqrtf(m))*v;s.q[j]=s.p[j];s.p[j]=s.p[j]+v;s.p[j].y-=g;}
		if(s.hold>=0){F2 d=shTo-s.p[s.hold];float l=fl(d);if(s.att||l<.35f)s.p[s.hold]=shTo;else s.p[s.hold]=s.p[s.hold]+(.35f/l)*d;}
		for(int it=0;it<3;it++){if(s.att)s.p[0]=an;for(int j=0;j<SN-1;j++){F2 d=s.p[j+1]-s.p[j];float l=fl(d);if(l<1e-5f)continue;float e=l-seg;if(e<0&&(e>-seg*.15f||s.p[j].y>fy+.12f))continue;bool a=(j==0&&s.att)||j==s.hold,b=j+1==s.hold;if(a&&b)continue;F2 c=(e/l)*d;if(a)s.p[j+1]=s.p[j+1]-c;else if(b)s.p[j]=s.p[j]+c;else{s.p[j]=s.p[j]+.5f*c;s.p[j+1]=s.p[j+1]-.5f*c;}}}
		for(int j=0;j<SN;j++){F2&p=s.p[j];if(p.y<fy){p.y=fy;s.q[j].x+=(p.x-s.q[j].x)*.5f;s.q[j].y=p.y;if(mv>1e-6f)p.x+=(j-(SN-1)*.5f)*(s.p[SN-1].x>=s.p[0].x?.0012f:-.0012f);}if(fabsf(p.x)>xw)p.x=p.x>0?xw:-xw;}
		if(!s.att&&s.hold<0&&mv<1.5e-6f&&s.p[0].y<fy+.2f)s.rest=true;}}
static void sheetDraw(){
	for(int k=0;k<SHN;k++)if(SH[k].on&&SH[k].gut){Sheet&s=SH[k];u32 c=bloodMap(opt.body,0xffffff);for(int j=0;j<SN-1;j++){F2 a=s.p[j],b=s.p[j+1],d=b-a;float l=fl(d);int n=1+(int)(l/.13f);for(int i=0;i<n;i++)sprF(S_Gut,a+((i+.5f)/n)*d,atan2f(d.y,d.x),(l/n+.03f)/.185f,.95f,c);}}
	for(int k=0;k<SHN;k++)if(SH[k].on&&!SH[k].gut){Sheet&s=SH[k];F2 w[SN];float side[SN];F2 pr=s.wr;if(s.att){F2 n={-s.u.y,s.u.x},b=l2w(s.pc,s.a);pr=l2w(s.pc,s.a+n)-b;}
		for(int j=0;j<SN;j++){F2 t=s.p[j<SN-1?j+1:j]-s.p[j?j-1:0];float l=fl(t);t=l>1e-4f?(1/l)*t:F2{1,0};F2 n={-t.y,t.x};float sg=n.x*pr.x+n.y*pr.y;if(sg<0)n=-1.f*n;side[j]=sg<0?-1:1;pr=n;float h=s.w*.5f,y=s.p[j].y-X_FL;if(fabsf(n.y)>.5f&&y<.09f){float q=.42f+y*6.4f;if(q<1)h*=q;}w[j]=h*n;if(!j)s.wr=n;}
		for(int ps=0;ps<2;ps++)for(int j=0;j<SN-1;j++){bool in=side[j]+side[j+1]>0;float s0=s.len-s.len*j/(SN-1),s1=s.len-s.len*(j+1)/(SN-1);F2 a=s.p[j],b=s.p[j+1],u=w[j],v=w[j+1];if(!ps){u=1.14f*u;v=1.14f*v;}   // a darker, slightly wider copy gives it an edge
#ifdef __NDS__
			if(!ps)continue;
#endif
			sheetQuad(k,a+u,a-u,b+v,b-v,s0,s1,!ps?0x7a1010:in?0xd85a50:0xf2d8d0);}}}
static void snapTrap(int i,F2 w){F2 l=w2l(i,w);sndF(SND_Snap,1,.06f,w.x);sndF(SND_Bone1+(int)xr(0,3.9f),1,.1f,w.x);for(int k=-2;k<=2;k++){F2 q=l+F2{k*.018f,xr(-.012f,.012f)};cutL(i,3,q,q,.016f);}sprayL(i,l,.9f,7);bleedF(i,l-F2{.03f,0},l+F2{.03f,0},xr(4,7),3.2f);splatW(SK_SMALL,w,.7f,1,xr(0,6.28f));dmg(i,9);crushJoints(i,w,.3f,.6f);stick(i,ZK_TRAP,l,-pAng(i)+xr(-.2f,.2f));}
static void revTrap(int i){F2 l=hp({-.004f,.03f});stick(i,ZK_REV,l,0,6.5f);sndF(SND_Snap,.8f,.06f,l2w(i,l).x);say(SND_Whimper,1,.8f,1.5f);}
static F2 last,p0,hitL,vis,dirv_={1,0};static int st,hitP=-1,zaps;static float anim,acc,hold_,moved,charge,syrBlood;static float loop0,loop1,drillP=1;static int lid0,lid1;
static float cluster(int a,u32*m);static float b2m(float a,float b);static void xScore(int n);
static float restY(int limb);
#include "gad.inl"
#include "gad2.inl"
#include "gad3.inl"
// ---- life cycle -------------------------------------------------------------
void xPieceNew(int i){xp[i]={};}void xOnBullet(int i){xp[i].lead+=1;}
void xPieceCopy(int a,int b){xp[b]=xp[a];xp[a].sawn=xp[b].sawn=0;recCopy(a,b);}
void xReset(){for(auto&o:O_)o.on=false;for(auto&z:Z)z.on=false;for(auto&g:G_)g.on=false;for(auto&r:RK)r.on=false;for(auto&s:SH)s.on=false;nPE=0;shHeld=-1;for(int i=0;i<MAXP;i++)xp[i]={};xBlood=xAir=100;pain=spasm=xStun=0;eyesGone=organs=0;faceHits=0;nTear=0;xVitalGone=false;tearT=4;reT=0;stats.victims++;vicP=xr(.91f,1.11f);lifeT=0;xAlb.t=0;vicName=(int)xr(0,15.9f);lastCause=-1;gadReset();recReset();}
static void xScore(int n){if(n>CN.score)CN.score=n;chPts+=n;}static void say2(){voT=0;static float l;if(timeNow-l<.5f&&timeNow>l)return;l=timeNow;say(SND_Grunt1,3,.9f,.4f);}
void xOnDamage(int pi,float am){if(am>.2f){CN.hit=true;if(cause>=0&&cause<96)CN.by[cause>>5]|=1u<<(cause&31);}chPts+=am*1.5f;if(pi>=0)lastCause=cause;else if(xBlood<=0)lastCause=-2;else if(xAir<=1)lastCause=-3;pain=CLAMP(pain+am*.07f,0,1);xStun=CLAMP(xStun+am*.09f,0,1.6f);if(am>9||(pain>.85f&&ch(.2f)))say(SND_Scream1,2,.9f,1.6f);else if(am>1)say(SND_Grunt1,3,.8f,.55f);if(opt.gore&&am>2&&pi>=0)splash(pPos(pi),opt.gore,1);if(opt.body==BO_ROBOT&&am>1.5f&&pi>=0)for(int k=0;k<4;k++)puffF(pPos(pi)+F2{xr(-.06f,.06f),xr(-.06f,.06f)},1.6f*fdir(xr(0,6.28f)),xr(.08f,.22f),.015f,.05f,k&1?0xffe080:0xa8d8ff,.95f,true);if(pi>=0&&pLimb(pi)==L_HEAD&&am>2)faceHits++;}
void xOnKill(){spasm=3.2f;rFrz=1.3f;if(xBlood<=0)lastCause=-2;xAlb.t=1.25f;xAlb.cause=lastCause;xAlb.secs=(int)lifeT;xAlb.body=opt.body;xAlb.name=vicName;CN.died=true;chPts+=150;stats.kills++;pain=0;xStun=9;}
void xOnStroke(int pi,float len,F2 w){int l=pLimb(pi);if(!isTorso(l))return;xp[pi].open+=len;if(xp[pi].open>(l==L_CHEST?2.2f:1.1f)){xp[pi].open=0;organOut(l,w,1);}}
void xOnSever(int limb,F2 w){stats.cuts++;CN.cut++;chPts+=25;organOut(limb,w,3);ceilDrip(w);if(opt.body==BO_JELLY)return;if(opt.gore)splash(w,4*opt.gore,1.3f);int b=-1;for(int i=0;i<X_NP;i++)if(pUsed(i)&&pLimb(i)==limb&&pIn(i,w2l(i,w),.03f)&&(b<0||ch(.5f)))b=i;if(b>=0){boneStub(b,w2l(b,w));if((limb==L_ABDOMEN||limb==L_WAIST)&&opt.body<BO_ROBOT)gutsHang(b,w2l(b,w));}}
static float restY(int limb);
// the standing pose: every part is pulled towards its place over the feet, as long as at least one leg holds
static void stand(float dt){
	if(!alive||opt.pose!=1||xGrav<.5f)return;if(xStun>0){xStun-=dt*(health>25?1.f:.25f);return;}
	int foot=0,n=0;float fx=0;bool knee[2]={false,false};for(int i=0;i<X_NP;i++)if(pUsed(i)&&pConn(i)&&isLeg(pLimb(i))){F2 q=pPos(i);if(q.y<X_FL+.17f){foot++;fx+=q.x;n++;}}(void)knee;if(!n)return;fx/=n;
	float sway=.02f*sinf(timeNow*1.7f);
	for(int i=0;i<X_NP;i++)if(pUsed(i)&&pConn(i)){int l=pLimb(i);if(isArm(l))continue;F2 q=pPos(i),v=pVel(i);float ty=restY(l),tx=fx+sway*(ty-X_FL)+(isLeg(l)?(l==L_THIGHL||l==L_CALFL||l==L_FOOTL?.1f:-.1f):0);
		float k=foot>1?1.f:.75f;F2 a={(tx-q.x)*60-v.x*9,(ty-q.y)*70-v.y*9+GY*k};a.x=CLAMP(a.x,-14,14);a.y=CLAMP(a.y,-4,17);pAdd(i,dt*a);}
}
static float restY(int l){return X_REST[l]+(X_FL+1.119f);}
static void struggle(float dt){
	if(spasm>0&&!alive)spasm-=dt;pain-=dt*(alive?.28f:1);if(pain<0)pain=0;twT-=dt;if(twT>0)return;twT=xr(.05f,.16f);float amp=alive?pain*.85f+(stressv>.35f?stressv*.10f:0)+tickT*.5f:(spasm>0?.16f*spasm:0);if(amp<.05f)return;if(!alive)twT=xr(.1f,.5f);
	for(int t=0,n=0;t<10&&n<2;t++){int i=(int)xr(0,X_NP-.01f);if(!pUsed(i)||isTorso(pLimb(i)))continue;if(alive&&!pConn(i))continue;n++;pSpin(i,xr(-1,1)*13*amp);pAdd(i,{xr(-1,1)*.6f*amp,xr(-.3f,1)*.6f*amp});}}
static void veins(float dt);
void xStep(float dt){
	static float secs;secs+=dt;if(secs>=1){secs-=1;stats.secs++;}if(voT>0)voT-=dt;if(xShake>0)xShake-=dt;if(xFlash>0)xFlash-=dt;if(tickT>0)tickT-=dt*1.5f;
	struggle(dt);if(!runStep(dt))stand(dt);veins(dt);gadStep(dt);recStep();
	if(alive)lifeT+=dt;else if(xAlb.t>0&&(xAlb.t-=dt)<=0)xAlb.want=true;
	if(nTear){int k=tearQ[--nTear];if(kUsed(k)&&kType(k)==LK_LIMB)tearF(k);}                                 // one joint per frame
	// blood: wounds empty the body, then health goes
	if(alive){float r=bleedRateF();if(opt.bleed&&opt.resist<2){xBlood-=r*.5f*resistK()*dt;if(r<.5f&&xBlood<100)xBlood+=.35f*dt;if(xBlood<45){dmg(-1,(45-xBlood)*.13f*dt,true);stressv=CLAMP(stressv+dt*.1f,0,1);}if(xBlood<=0){xBlood=0;killF(false);}}else if(xBlood<100)xBlood+=dt*2;if(xBlood>100)xBlood=100;
		if(xAir<100)xAir+=30*dt;if(xAir<=1)dmg(-1,11*dt,true);
		tearT-=dt;if(tearT<=0){tearT=xr(4,8);if(stressv>.35f||health<45){int h=headPiece(hp(EYE[0]));if(h>=0&&pConn(h)){for(int e=0;e<2;e++)if(!(eyesGone>>e&1))dropF(l2w(h,hp(EYE[e]-F2{0,.016f})),{0,0},-.4f,.02f,xr(2,4),.006f,DK_TEAR);if(pain<.3f)say(SND_Whimper,1,.65f,2.5f);}}}}
	blinkT-=dt;if(blinkT<0){blinkT=xr(2,5);blinkN=.12f;}if(blinkN>0)blinkN-=dt;
	for(int i=0;i<X_NP;i++)if(pUsed(i)&&xp[i].burn>0){XP&x=xp[i];x.burn-=dt*.8f;if(ch(.16f)){F2 q=pRnd(i);stainL(i,7,q,xr(.08f,.14f),0x0c0806,.15f);if(x.chr>.8f&&ch(.1f))cutL(i,1,q,q,xr(.02f,.04f),.5f);x.chr+=.02f;}if(pConn(i))dmg(i,1.9f*dt);if(ch(.10f))smoke(l2w(i,pRnd(i)),.12f,.25f);if(ch(.01f)){int n=neighbour(i,(int)xr(0,2.9f));if(n>=0&&xp[n].burn<.5f)xp[n].burn=1.4f;}}
	sheets(dt);
	for(auto&o:O_)if(o.on){o.v.y-=GY*dt;o.p=o.p+dt*o.v;o.a+=o.w*dt;float f=X_FL+.022f;if(o.p.y<f){o.p.y=f;if(!o.hit){o.hit=true;splatW(SK_SMALL,{o.p.x,f},.6f,.9f,xr(0,6.28f));sndF(SND_Dull1+(int)xr(0,2.9f),.8f,.1f,o.p.x);}o.v.y*=-.22f;o.v.x*=.55f;o.w*=.4f;if(fabsf(o.v.y)<.25f){o.v={0,0};o.w=0;}}if(fabsf(o.p.x)>X_W-.02f){o.p.x=o.p.x>0?X_W-.02f:.02f-X_W;o.v.x*=-.4f;}if(!o.hit&&ch(.12f))dropF(o.p,{xr(-.1f,.1f),0},-.4f,.5f,2,.007f,0);o.life-=dt;if(o.life<=0)o.on=false;}
	for(auto&z:Z)if(z.on){if(z.pc>=0&&!pUsed(z.pc)){z.on=false;continue;}if(z.kind==ZK_REV){float o=z.t;z.t-=dt;if((int)(o*(z.t<2?4:1.5f))!=(int)(z.t*(z.t<2?4:1.5f)))sndF(SND_Beep,.7f,0,0,z.t<2?1.3f:1);if(z.t<=0){z.kind=ZK_REVOPEN;F2 w=zPos(z);int h=z.pc;sndF(SND_Snap,1,.05f,w.x);sndF(SND_Break1,1,.05f,w.x);F2 m=hp(MOUTH);cutL(h,3,m-hp({.05f,0}),m+hp({.05f,0}),.05f*headK());segL(h,4,m-hp({.05f,0}),m+hp({.05f,0}),.05f*headK(),0x5a0808,.7f);sprayL(h,m,1,7);splatW(SK_LARGE,w,.8f,1,xr(0,6.28f));for(int k=0;k<6;k++)dropF(w,{xr(-1,1),xr(0,1.4f)},-.3f,xr(.4f,2),xr(3,7),.009f,0);bleedF(h,m-hp({.04f,0}),m+hp({.04f,0}),8,6);if(pConn(h))killF(true);}}}
	for(auto&g:G_)if(g.on){if(!g.rest){g.v.y-=GY*dt;g.p=g.p+dt*g.v;g.a+=g.w*dt;float f=X_FL+(g.kind==BK_GREN?.055f:.06f);if(g.p.y<f){g.p.y=f;if(g.v.y<-.6f)sndF(SND_Hammer1,.35f,.2f,g.p.x,1.6f);g.v.y*=-.3f;g.v.x*=.5f;g.w*=.4f;if(fabsf(g.v.y)<.3f){g.rest=true;if(g.kind!=BK_GREN)g.a=0;}}if(fabsf(g.p.x)>X_W-.06f){g.p.x=g.p.x>0?X_W-.06f:.06f-X_W;g.v.x*=-.4f;}}
		if(g.kind==BK_TRAP){if(g.rest)for(int i=0;i<X_NP;i++)if(pUsed(i)&&pNear(i,g.p,.05f)&&pIn(i,w2l(i,g.p+F2{0,.03f}),.02f)){g.on=false;snapTrap(i,g.p+F2{0,.02f});break;}continue;}
		if(g.kind==BK_RC&&g.t>50)continue;float o=g.t;g.t-=dt;if((int)(o*5)!=(int)(g.t*5))sndF(SND_Beep,.5f,0,g.p.x,.8f);if(g.t<=0){g.on=false;explodeAt(g.p,g.kind==BK_RC?.95f:.75f);break;}}
	for(auto&r:RK)if(r.on){float s=5.5f*dt;F2 q=r.to-r.p;smoke(r.p-.1f*r.d,.10f,.4f);flameP(r.p-.12f*r.d,-1.2f*r.d,.12f,.14f);if(fl(q)<=s*1.1f){r.on=false;explodeAt(r.to,1.05f);break;}r.p=r.p+s*r.d;}
}
// the anesthetic travels to the limbs next to the injected one
static void veins(float dt){static float t;t+=dt;if(t<.5f)return;t=0;for(int i=0;i<MAXP;i++)if(P[i].used&&P[i].anaesT>6){int n=neighbour(i,(int)xr(0,3.9f));if(n>=0&&P[n].anaesT<P[i].anaesT*.5f){P[n].anaes=P[i].anaes*.5f+.5f;if(P[n].anaes>.9f)continue;P[n].anaesT=P[i].anaesT*.55f;}}}
// ---- face, hair, skin, clothes -------------------------------------------------
static const u8 TONE[4][3]={{255,255,255},{214,172,136},{138,98,72},{150,200,128}};
void skinTone(int&r,int&g,int&b){const u8*t=TONE[opt.skin&3];r=r*t[0]>>8;g=g*t[1]>>8;b=b*t[2]>>8;}
static inline int lum0(int r,int g,int b){return (r*77+g*150+b*29)>>8;}
bool clothPix(int l,float x,float y,int&r,int&g,int&b,int rn){
	if(!opt.clothes)return false;if(opt.body==BO_SKEL&&lum0(r,g,b)<40)return false;bool top=l==L_CHEST||l==L_ABDOMEN||((l==L_BICEPL||l==L_BICEPR)&&(opt.clothes>1||y>-.19f))||((l==L_FOREARML||l==L_FOREARMR)&&opt.clothes>1&&y>-.23f),bot=l==L_WAIST||l==L_THIGHL||l==L_THIGHR||((l==L_CALFL||l==L_CALFR)&&y>-.34f);if(!top&&!bot)return false;if(l==L_CHEST&&y>.245f+.5f*x*x/.12f)return false;
	int lum=(r*77+g*150+b*29)>>8,c[3];if(opt.clothes==4){bool w=(l==L_CHEST&&fabsf(x)<.026f)||(l==L_WAIST&&y>.085f)||((l==L_FOREARML||l==L_FOREARMR)&&y<-.17f)||((l==L_CALFL||l==L_CALFR)&&y<-.27f);bool k=l==L_WAIST&&y<=.085f&&y>.035f;c[0]=w?236:k?34:196;c[1]=w?232:k?32:22;c[2]=w?226:k?34:24;}else if(opt.clothes==1){if(top){c[0]=70;c[1]=128;c[2]=196;}else{c[0]=46;c[1]=62;c[2]=104;}}else if(opt.clothes==2){c[0]=232;c[1]=112;c[2]=26;}else{bool s=((int)((y+2)*26))&1;c[0]=s?226:44;c[1]=s?222:44;c[2]=s?208:52;}
	int k=lum*320/200+(rn&15)-8;if(k>300)k=300;r=c[0]*k>>8;g=c[1]*k>>8;b=c[2]*k>>8;if(r>255)r=255;if(g>255)g=255;if(b>255)b=255;return true;}
void faceMix(const u16*f,float u,float v,float du,int m,int&r,int&g,int&b){
	if(m<=0||u<0||v<0||u>=1||v>=1)return;int n=2,R=0,G=0,B=0,k=0;for(int j=0;j<n;j++)for(int i=0;i<n;i++){int x=(int)((u+du*(i-.5f)*.5f)*FACEW),y=(int)((v+du*(j-.5f)*.5f*FACEW/FACEH)*FACEH);if(x<0)x=0;if(y<0)y=0;if(x>=FACEW)x=FACEW-1;if(y>=FACEH)y=FACEH-1;int c=f[y*FACEW+x];if(c==FACE_NONE)continue;R+=(c>>11)*255/31;G+=(c>>5&63)*255/63;B+=(c&31)*255/31;k++;}
	if(!k)return;int s=188+m*68/255;R=R/k*s>>8;G=G/k*s>>8;B=B/k*s>>8;r+=(R-r)*m/255;g+=(G-g)*m/255;b+=(B-b)*m/255;}
static void drawFace(){
	int h=headPiece(hp({0,.1f}));headSeen=h>=0;if(h<0)return;float a=pAng(h),k=headK();F2 o=l2w(h,{0,0});
	{float kx=k*bodyK();if(opt.hair==1)sprF(S_HairS,o,a,kx,k);else if(opt.hair==2)sprF(S_HairLF,o,a,kx,k);else if(opt.hair==3&&opt.clothes!=4)sprF(S_HairP,o,a,kx,k);}if(opt.body>=BO_ROBOT&&opt.body!=BO_JELLY)return;
	if(opt.face||faceHits>2||xp[h].chr>.4f||xp[h].open>.05f)return;                                                                 // only on the original face, and only while it is intact
	int tr=226,tg=204,tb=178;if(opt.body==BO_WOMAN){tr=236;tg=206;tb=184;}else if(opt.body==BO_STRONG){tr=220;tg=176;tb=132;}else if(opt.body==BO_JELLY){tr=70;tg=190;tb=90;}skinTone(tr,tg,tb);u32 sk=tr<<16|tg<<8|tb;bool conn=pConn(h);float shut=!alive||!conn||P[h].anaesT>0?1:blinkN>0?1:pain>.55f?.8f:health<30?.55f:0;
	if(shut>0)for(int e=0;e<2;e++)if(!(eyesGone>>e&1)){F2 q=hp(EYE[e]+F2{0,(1-shut)*.010f});F2 w=l2w(h,q);discF(w,.056f*k,.034f*k*shut+.004f,a,sk,1);lineF(l2w(h,hp(EYE[e]+F2{-.022f,-.004f*shut})),l2w(h,hp(EYE[e]+F2{.022f,-.004f*shut})),.007f*k,0x4a3024,.8f);}
	float mo=alive&&conn?CLAMP(pain*1.4f,0,1)+(tickT>.1f?.5f:0):.35f;if(mo>.18f){if(mo>1)mo=1;F2 w=l2w(h,hp(MOUTH));discF(w,.052f*k,(.012f+.036f*mo)*k,a,0x3a0c0c,1);if(mo>.5f)discF(l2w(h,hp(MOUTH-F2{0,.010f*mo})),.030f*k,.012f*k,a,0xb04a48,.9f);}
}
void xDrawBack(){gadBack();if(opt.hair==2){int h=headPiece(hp({0,.1f}));if(h>=0)sprF(S_HairLB,l2w(h,{0,0}),pAng(h),headK()*bodyK(),headK());}
	for(auto&g:G_)if(g.on&&g.kind==BK_TRAP)sprF(S_TrapOpen,g.p-F2{0,.03f},g.a,1,1);}
void xDrawFront(){
	drawFace();for(int i=0;i<X_NP;i++)if(pUsed(i)&&xp[i].burn>0){int n=1+(int)(xp[i].burn*.8f);for(int j=0;j<n;j++){F2 w=l2w(i,pRnd(i));float s=xr(.6f,1.2f);sprF(S_Flame,w,xr(-.15f,.15f),s,s*xr(.9f,1.3f),0xffffff,.9f);}}
	for(auto&z:Z)if(z.on){F2 w=zPos(z);float a=z.ang+(z.pc>=0?pAng(z.pc):0);if(z.kind==ZK_STUB){u32 c=opt.body==BO_ROBOT?0x9098a8:0xffffff;sprF(S_Stub,w,a,z.t,z.t,c);}else if(z.kind==ZK_GLUE){discF(w,.085f,.060f,a,0xd8d0a0,.8f);discF(w+F2{-.010f,.010f},.030f,.016f,a,0xffffff,.8f);}else if(z.kind==ZK_KNIFE)sprF(S_TKnife,w,a,1,1);else if(z.kind==ZK_BOLT)sprF(S_Bolt,w,a,1,1);else if(z.kind==ZK_TRAP)sprF(S_TrapShut,w,a,.8f,.8f);else{float k=headK()*.62f;sprF(z.kind==ZK_REV?S_TrapShut:S_TrapOpen,w,a,k,k*(z.kind==ZK_REV?1:1.5f));if(z.kind==ZK_REV)discF(w+F2{0,.0f},.022f*k+.01f,.022f*k+.01f,0,fmodf(z.t,.5f)<.25f?0xff2010:0x501010,1);}}
	if(!xReplaying)sheetDraw();for(auto&o:O_)if(o.on)sprF(o.spr,o.p,o.a,o.s,o.s,0xffffff,o.life<1?o.life:1);
	for(auto&g:G_)if(g.on&&g.kind!=BK_TRAP){sprF(g.kind==BK_RC?S_RCBomb:S_Grenade,g.p,g.a,1,1);if(g.kind==BK_GREN&&fmodf(g.t,.2f)<.1f)softF(g.p,.14f,0xff3010,.7f,true);}
	for(auto&r:RK)if(r.on)sprF(S_Rocket,r.p+.02f*r.d,atan2f(r.d.y,r.d.x)+PI_,1,1);
	gadFront();
	if(xFlash>0){float k=xFlash/.14f;F2 c=focusF();softF(c,3.4f,0xffd890,.7f*k,true);}
}
// ---- tools ----------------------------------------------------------------------
void xToolCancel(){gHeld=-1;dollI=-1;dollPull={0,0};GD[G_DRONE].i=0;sheetDrop();st=0;anim=0;hitP=-1;loopF(0,0,0);loopF(1,0,0);loop0=loop1=0;}
struct Blunt{float d,imp,bru,joint;};static const Blunt BL[3]={{6.5f,1.5f,.085f,.45f},{4.5f,1.1f,.07f,.3f},{8.5f,2.2f,.095f,.6f}};
static void blunt(F2 p,const Blunt&b,bool fist){
	int i=pickF(p,.02f);if(i<0){sndF(SND_Hammer1+(int)xr(0,2.9f),fist?.25f:.8f,.1f,p.x);if(!fist){stainW(p,.05f,0x101010,.6f);for(int k=0;k<3;k++)puffF(p,{xr(-.4f,.4f),xr(0,.6f)},xr(.2f,.4f),.03f,.14f,0x6a665e,.4f,false);}return;}
	F2 l=w2l(i,p);bruise(i,l,b.bru*(pLimb(i)==L_HEAD?1.1f:1),fist?.8f:1.2f);pPush(i,p,(b.imp*.5f)*F2{xr(-1,-.4f),xr(-.7f,.2f)});sndF(SND_Impact1+(int)xr(0,2.9f),fist?.6f:1,.1f,p.x);xp[i].open+=b.d*.004f;
	if(!fist){crushJoints(i,p,.26f,b.joint*xr(.7f,1.2f));if(ch(.5f))sndF(SND_Bone1+(int)xr(0,3.9f),.8f,.1f,p.x);xp[i].sp.x+=b.d;if(xp[i].sp.x>14){cutL(i,1,l+F2{-.02f,xr(-.01f,.01f)},l+F2{.02f,xr(-.01f,.01f)},.018f,.8f);sprayL(i,l,.8f,3);bleedF(i,l,l,xr(2,4),1.6f);splatW(SK_FINE,p,.6f,1,xr(0,6.28f));P[i].blood+=.4f;}}
	if(pLimb(i)==L_HEAD){nosebleed(i,fist?.8f:1.6f);if(ch(fist?.15f:.4f))for(int k=0;k<2;k++)dropF(p,{xr(-.6f,.2f),xr(0,.6f)},-.4f,xr(.4f,1.4f),xr(2,4),.007f,0);}dmg(i,b.d*(pLimb(i)==L_HEAD?.6f:1));}
static bool takeBack(F2 p){ // the bare hand pulls out whatever is stuck in the body
	for(auto&z:Z)if(z.on&&z.kind!=ZK_STUB&&fl(zPos(z)-p)<(z.kind>=ZK_TRAP?.09f:.07f)){F2 w=zPos(z);z.on=false;if(z.kind==ZK_GLUE){if(z.pc>=0&&pUsed(z.pc))for(int k=0;k<X_NK;k++)if(kUsed(k)&&kType(k)!=LK_LIMB&&kType(k)!=LK_ROPE&&(kA(k)==z.pc||kB(k)==z.pc)&&fl((kA(k)==z.pc?kPos(k):w)-w)<.12f){kDel(k);break;}sndF(SND_Squish2,.8f,.1f,w.x,1.2f);reconnect();return true;}if(z.pc>=0){F2 l=w2l(z.pc,w);sprayL(z.pc,l,.6f,3);bleedF(z.pc,l,l,xr(2,5),2.4f);}sndF(SND_Squish1+(int)xr(0,3.9f),.8f,.1f,w.x);organ(z.kind==ZK_KNIFE?S_TKnife:z.kind==ZK_BOLT?S_Bolt:S_TrapShut,w,{xr(-.5f,.5f),.5f},z.kind>=ZK_TRAP?.8f:1,6);return true;}
	for(auto&g:G_)if(g.on&&fl(g.p-p)<.09f){g.on=false;organ(g.kind==BK_TRAP?S_TrapShut:g.kind==BK_RC?S_RCBomb:S_Grenade,g.p,{0,.6f},1,1.5f);return true;}return false;}
static Org*held;
void xHandStep(const XPtr&p,float dt){
	if(p.press){hold_=0;moved=0;p0=p.w;held=0;if(!xTapUsed&&(sheetGrab(p.w)||takeBack(p.w)))xTapUsed=true;if(!xTapUsed&&pickF(p.w,0)<0)for(auto&o:O_)if(o.on&&fl(o.p-p.w)<.09f)held=&o;}
	if(p.down){shTo=p.w;hold_+=dt;float d=fl(p.w-p0);if(d>moved)moved=d;if(held&&held->on){held->v=12*(p.w-held->p);held->v.y+=GY*dt;held->life=45;held->hit=true;}}
	if(p.rel){sheetDrop();if(!xTapUsed&&hold_<.22f&&moved<.05f&&pickF(p0,.02f)>=0){static const Blunt F={1.6f,.9f,.055f,0};blunt(p0,F,true);}xTapUsed=false;held=0;}}
static void syringeHit(F2 p){hitP=pickF(p,.02f);if(hitP>=0){hitL=w2l(hitP,p);sndF(SND_Sharp1,.4f,.1f,p.x);}}
static bool reviveOK(){if(xVitalGone)return false;int b=-1,h=-1;for(int i=0;i<X_NP;i++)if(pUsed(i)){if(pLimb(i)==L_HEAD&&pIn(i,hp({-.003f,.126f}),.02f))b=i;if(pLimb(i)==L_CHEST&&pIn(i,{.037f,.193f},.02f))h=i;}return b>=0&&h>=0&&pConn(h);}
static void revive(float hpv){pain=0;spasm=0;xStun=1;reviveF(hpv);xVitalGone=false;if(xBlood<55)xBlood=55;xAir=100;stats.revived++;CN.rev++;CN.died=false;sndF(SND_Choke,.9f,.05f,focusF().x);}
static F2 snapDir(F2 d){if(fl(d)>.008f)dirv_=fnrm(.6f*dirv_+.4f*fnrm(d));return dirv_;}
// brings the lighter side (with everything that hangs from it) next to the other; rel = wanted angle of a minus angle of b
static float cluster(int a,u32*m){s8 st[MAXP];int n=0;for(int i=0;i<(MAXP+31)/32;i++)m[i]=0;st[n++]=a;m[a>>5]|=1u<<(a&31);float s=0;while(n){int i=st[--n];s+=pMass(i);for(int k=0;k<X_NK;k++)if(kUsed(k)&&kType(k)!=LK_ROPE&&kB(k)>=0&&(kA(k)==i||kB(k)==i)){int o=kA(k)==i?kB(k):kA(k);if(!(m[o>>5]>>(o&31)&1)){m[o>>5]|=1u<<(o&31);st[n++]=o;}}}return s;}
void joinAt(int a,F2 la,int b,F2 lb,bool turn,float rel){u32 ma[(MAXP+31)/32],mb[(MAXP+31)/32];float wa=cluster(a,ma),wb=cluster(b,mb);if(ma[b>>5]>>(b&31)&1)return;bool A=wa<wb;int m=A?a:b,o=A?b:a;u32*mm=A?ma:mb;F2 pv=pPos(m);
	if(turn){float d=(A?pAng(b)+rel:pAng(a)-rel)-pAng(m);for(int i=0;i<MAXP;i++)if(mm[i>>5]>>(i&31)&1)pXform(i,pv,d,{0,0});}F2 d=l2w(o,A?lb:la)-l2w(m,A?la:lb),v=pVel(o);for(int i=0;i<MAXP;i++)if(mm[i>>5]>>(i&31)&1){pXform(i,pv,0,d);pAdd(i,v-pVel(i));}}
static void sewMarks(int i,F2 a,F2 b){F2 d=b-a;float l=fl(d);F2 u=fnrm(d),n={-u.y,u.x};segL(i,7,a,b,.006f,0x181018,.95f);for(float t=.01f;t<l;t+=.02f){F2 q=a+t*u;segL(i,7,q-.012f*n,q+.012f*n,.005f,0x181018,.95f);}}
u32 palRGB(int i){static const u32 C[9]={0xffc900,0xd9140f,0x1a8cf2,0x26bf40,0x9933cc,0xf2f2f2,0x0f0f12,0xf273a6,0x6e0606};return C[i%9];}
void xStencil(int d){static const int N=39;xLetter=(xLetter+d+N)%N;}
static char letterC(){return "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?%"[xLetter];}
void xToolStep(const XPtr&p,float dt){
	loop0=loop1=0;if(anim>0)anim-=dt;if(acc>0)acc-=dt;if(p.down)vis=p.w;if(p.press){p0=last=p.w;moved=0;hold_=0;}if(p.down)hold_+=dt;F2 d=p.w-last;float l=fl(d);int hit=p.down?pickF(p.w,.015f):-1;if(hitP>=0&&!pUsed(hitP)){hitP=-1;st=0;}
	switch(tool){
	case T_HAMMER:case T_WRENCH:case T_CROWBAR:if(p.press&&anim<=0){anim=.30f;st=1;p0=p.w;}if(st==1&&anim<.19f){st=0;blunt(p0,BL[tool-T_HAMMER],false);xShake=.06f;}break;
	case T_FORK:if(p.press&&anim<=0){anim=.28f;st=1;p0=p.w;}if(st==1&&anim<.18f){st=0;int i=pickF(p0,.01f);if(i>=0){for(int k=0;k<4;k++){F2 w=p0+F2{0,(k-1.5f)*.017f};int j=pickF(w,0);if(j<0)continue;F2 q=w2l(j,w);stainL(j,7,q,.03f,0x5a0606,.8f);cutL(j,3,q,q,.013f);bleedF(j,q,q,xr(1.5f,4),.9f);}sprayL(i,w2l(i,p0),.6f,3);P[i].blood+=.5f;sndF(SND_Sharp1+(int)xr(0,2.9f),.8f,.1f,p0.x);F2 q=w2l(i,p0);if(!vitalF(i,q,p0,-.02f))dmg(i,3.2f);}else sndF(SND_SwordHit,.4f,.1f,p0.x,1.5f);}break;
	case T_SPOON:if(p.press&&anim<=0){anim=.45f;st=1;p0=p.w;}if(st==1&&anim<.22f){st=0;int i=pickF(p0,.015f);if(i>=0){F2 q=w2l(i,p0);bool e=false;if(pLimb(i)==L_HEAD)for(int k=0;k<2;k++)if(!(eyesGone>>k&1)&&fl(q-hp(EYE[k]))<.034f*headK()){e=true;eyesGone|=1<<k;F2 c=hp(EYE[k]);cutL(i,3,c-hp({.008f,0}),c+hp({.008f,0}),.026f*headK());stainL(i,7,c,.075f*headK(),0x3a0404,.9f);stainL(i,4,c,.05f*headK(),0x120202,.95f);organ(S_Eye,p0,{xr(-.6f,.6f),xr(.5f,1.1f)},headK()*.8f);sprayL(i,c,.5f,3);bleedF(i,c,c,xr(5,9),3);for(int j=0;j<4;j++)dropF(p0,{xr(-.5f,.5f),xr(0,.7f)},-.4f,xr(.4f,1.2f),xr(2,5),.007f,0);sndF(SND_Squish1+(int)xr(0,3.9f),1,.1f,p0.x);dmg(i,7,true);voT=0;say(SND_Scream1,2,1,1.6f);}if(!e){bruise(i,q,.04f,.5f);dmg(i,.4f);sndF(SND_Dull1,.5f,.1f,p0.x);}}}break;
	case T_FEATHER:if(p.down&&hit>=0&&alive&&pConn(hit)){moved+=l;if(moved>.03f){moved=0;tickT=CLAMP(tickT+.22f,0,1);stressv=CLAMP(stressv+.02f,0,.6f);if(tickT>.5f)say(SND_Laugh,1,.85f,1.15f);}}last=p.w;break;
	case T_TKNIFE:if(p.press&&anim<=0){anim=.18f;float a=xr(-.25f,.25f);int i=pickF(p.w,.005f);sndF(SND_Swing,.6f,.2f,p.w.x,1.4f);if(i>=0){stabF(p.w,PI_/2+a,.016f,4.6f,false);stick(i,ZK_KNIFE,w2l(i,p.w),a-pAng(i));pPush(i,p.w,{-.35f,0});}else{stick(-1,ZK_KNIFE,p.w,a);sndF(SND_SwordHit,.6f,.1f,p.w.x);stainW(p.w,.03f,0x080808,.7f);}}break;
	case T_XBOW:if(p.press&&anim<=0){anim=.55f;st=2;float a=xr(-.12f,.12f);int i=pickF(p.w,.005f);sndF(SND_Swing,.9f,.1f,p.w.x,.8f);if(i>=0){stabF(p.w,PI_/2,.012f,6,true);pPush(i,p.w,{-.9f,.1f});int k=kNail(i,p.w,3);if(k<0)stick(i,ZK_BOLT,w2l(i,p.w),a-pAng(i));}else{stick(-1,ZK_BOLT,p.w,a);sndF(SND_Hammer2,.8f,.1f,p.w.x);stainW(p.w,.03f,0x080808,.7f);}}break;
	case T_TORCH:if(p.down){loop0=.9f;lid0=SND_Fire;for(int k=0;k<2;k++)flameP(p.w+F2{.10f,0}+F2{xr(-.02f,.02f),xr(-.02f,.02f)},{xr(-1.5f,-.9f),xr(-.15f,.35f)},xr(.16f,.30f),xr(.12f,.24f));for(int i=0;i<X_NP;i++)if(pUsed(i)&&pNear(i,p.w,.07f)){F2 q=w2l(i,p.w);if(pIn(i,q,.07f)){burnPiece(i,q,dt);if(pConn(i))dmg(i,6*dt);}}if(hit<0&&acc<=0){acc=.05f;stainW(p.w+F2{xr(-.05f,.05f),xr(-.04f,.06f)},.22f,0x060504,.16f);}if(ch(.2f))smoke(p.w+F2{0,.06f},.14f);}break;
	case T_ACID:if(p.down){if(acc<=0){acc=.055f;dropF(p.w+F2{xr(-.02f,.02f),0},{xr(-.05f,.05f),-.2f},-.4f,.32f,xr(1.5f,3.2f),.013f,DK_ACID);}if(hit>=0){loop0=.5f;lid0=SND_Sizzle;if(ch(.3f))puffF(p.w+F2{xr(-.04f,.04f),0},{xr(-.1f,.1f),xr(.2f,.5f)},xr(.3f,.6f),.04f,.16f,0xb8d070,.25f,false);}}break;
	case T_WATER:if(p.down){loop0=.8f;lid0=SND_Water;for(int k=0;k<2;k++)puffF(p.w+F2{.10f,.0f}+F2{xr(-.015f,.015f),xr(-.015f,.015f)},{xr(-1.4f,-.8f),xr(-.5f,.2f)},xr(.14f,.26f),.05f,.15f,ch(.5f)?0x9cc8f0:0xd8ecff,.45f,false);
			for(int i=0;i<X_NP;i++)if(pUsed(i)&&pNear(i,p.w,.07f)&&pIn(i,w2l(i,p.w),.07f)){xp[i].burn=0;P[i].blood*=.97f;F2 q=w2l(i,p.w);if(acc<=0)washL(i,q-F2{.03f,0},q+F2{.03f,0},.13f);pPush(i,p.w,{-.012f,0});if(pLimb(i)==L_HEAD&&alive&&pConn(i)){xAir-=62*dt;stressv=CLAMP(stressv+dt*.5f,0,1);pain=CLAMP(pain+dt*.7f,0,.8f);muteMouth=false;if(ch(.02f))say(SND_Choke,1,.9f,.9f);if(xAir<0)xAir=0;}}
			if(acc<=0){acc=.06f;if(hit<0)washW(p.w-F2{.05f,0},p.w+F2{.05f,0},.16f);}}break;
	case T_GRENADE:case T_RCBOMB:case T_TRAP:
		if(tool==T_RCBOMB&&(p.mod||p.press)){bool any=false;for(auto&g:G_)if(g.on&&g.kind==BK_RC&&(p.mod||fl(g.p-p.w)<.11f))any=true;if(any){float t=.04f;for(auto&g:G_)if(g.on&&g.kind==BK_RC){g.t=t;t+=.12f;}sndF(SND_Beep,1,0,0,1.4f);break;}}
		if(p.press){if(tool==T_TRAP){int i=pickF(p.w,.02f);if(i>=0){bool has=false;for(auto&z:Z)if(z.on&&z.kind>=ZK_REV&&z.pc>=0&&pUsed(z.pc)&&pLimb(z.pc)==L_HEAD)has=true;if(pLimb(i)==L_HEAD&&pIn(i,hp({0,.06f}),.03f)){if(!has)revTrap(i);}else snapTrap(i,p.w);break;}}
			for(auto&g:G_)if(!g.on){g={true,false,(u8)(tool==T_GRENADE?BK_GREN:tool==T_RCBOMB?BK_RC:BK_TRAP),p.w,{0,0},0,tool==T_GRENADE?xr(-3,3):0,tool==T_GRENADE?1.5f:99};sndF(SND_Staple1,.7f,.1f,p.w.x);break;}}break;
	case T_RPG:if(p.press&&anim<=0)for(auto&r:RK)if(!r.on){anim=.9f;F2 s={X_W-.05f,CLAMP(p.w.y+.25f,X_FL+.2f,X_CE-.1f)};if(p.w.x>X_W*.45f)s.x=-s.x;r={true,s,fnrm(p.w-s),p.w};sndF(SND_Shotgun,.7f,.05f,s.x,.6f);sndF(SND_Swing,1,.05f,s.x,.5f);break;}break;
	case T_SHOCK:{if(p.press){charge=.05f;zaps=0;}if(p.down&&hit>=0){charge-=dt;if(charge<=0){charge=.55f;zaps++;sndF(SND_Zap,.95f,.08f,p.w.x);xFlash=.05f;bool c=pConn(hit)||!alive;for(int i=0;i<X_NP;i++)if(pUsed(i)&&(c?(pConn(i)||!alive):i==hit)){pSpin(i,xr(-9,9));pAdd(i,{xr(-.5f,.5f),xr(.1f,1.1f)});}for(int k=0;k<6;k++)puffF(p.w,1.2f*fdir(xr(0,6.28f)),xr(.08f,.2f),.03f,.10f,ch(.5f)?0xa8d8ff:0xffffff,.9f,true);stainL(hit,1,w2l(hit,p.w),.07f,0x30140c,.2f);
				if(alive){if(pConn(hit)){dmg(hit,2.6f,true);stressv=1;pain=1;voT-=.4f;say(SND_Scream1,2,.9f,1.5f);}}else if(zaps>=2&&reviveOK())revive(40);}}break;}
	case T_BANDAGE:if(p.down&&l>.02f){for(int i=0;i<X_NP;i++)if(pUsed(i)&&pNear(i,p.w,.08f)){F2 a=w2l(i,last),b=w2l(i,p.w);if(!pIn(i,b,.03f)&&!pIn(i,a,.03f))continue;gauzeL(i,a,b,.075f);int n=bleedStop(i,b,.10f);if(n){healF(1.2f*n);for(int k=0;k<n&&k<3;k++)puffF(l2w(i,b),{0,.2f},.4f,.03f,.10f,0xffffff,.35f,false);}P[i].blood*=.8f;xp[i].burn=0;}last=p.w;loop1=.4f;lid1=SND_Shave2;}break;
	case T_SEW:if(p.press){hitP=pickF(p.w,.07f);if(hitP>=0){hitL=w2l(hitP,p.w);st=1;}}if(p.rel&&st==1){st=0;if(hitP<0)break;int o=-1;for(int i=0;i<X_NP;i++)if(i!=hitP&&pUsed(i)&&pNear(i,p.w,.06f)&&pIn(i,w2l(i,p.w),.05f)&&(o<0||pLimb(i)>pLimb(o)))o=i;if(o>=0&&joinSoft(hitP,hitL,o,w2l(o,p.w),false)){sndF(SND_Sharp2,.6f,.1f,p.w.x);sndF(SND_Squish2,.6f,.1f,p.w.x);F2 a=hitL,b=w2l(o,p.w);sewMarks(hitP,a-F2{.03f,0},a+F2{.03f,0});sewMarks(o,b-F2{.03f,0},b+F2{.03f,0});bleedStop(hitP,a,.12f);bleedStop(o,b,.12f);dmg(hitP,.5f);reconnect();}}break;
	case T_BLOODSYR:if(p.press){syringeHit(p.w);charge=0;}if(p.down&&hitP>=0&&charge<1){charge+=dt/.7f;if(charge>=1){if(syrBlood<1){syrBlood=1;if(alive&&pConn(hitP)){xBlood-=9;dmg(hitP,.6f);}sndF(SND_Squish3,.5f,.1f,p.w.x);}else{syrBlood=0;if(alive){xBlood=CLAMP(xBlood+14,0,100);healF(3);}else if(pLimb(hitP)==L_CHEST&&fl(hitL-F2{.037f,.193f})<.12f&&reviveOK())revive(35);sndF(SND_Dull1,.5f,.1f,p.w.x);}}}if(p.rel)hitP=-1;break;
	case T_MAGIC:if(p.down){loop0=.7f;lid0=SND_Magic;for(int i=0;i<X_NP;i++)if(pUsed(i)){F2 q=p.w-pPos(i);float r=fl(q);if(r>1.1f)continue;float k=1-r/1.1f;F2 v=pVel(i),t={-q.y,q.x};pAdd(i,dt*((46*k)*q+(6*k)*t+F2{0,9.3f*CLAMP(k*1.8f,0,1)}-(3.2f*k)*v));}
			for(auto&o:O_)if(o.on){F2 q=p.w-o.p;float r=fl(q);if(r<1.f)o.v=o.v+dt*(22*q+F2{0,9.5f}-2*o.v);}
			for(int k=0;k<2;k++){float a=xr(0,6.28f),r=xr(.1f,.34f);F2 u=fdir(a);puffF(p.w+r*u,-1.3f*u+.9f*F2{-u.y,u.x},xr(.2f,.4f),.02f,.09f,ch(.6f)?0xa040ff:0x50ffb0,.8f,true);}
			if(!alive&&hit>=0&&hold_>1.f){bool ok=false;for(int i=0;i<X_NP;i++)if(pUsed(i)&&pLimb(i)==L_HEAD)ok=true;if(ok){hold_=-99;xFlash=.14f;revive(65);for(int k=0;k<10;k++)puffF(p.w,1.5f*fdir(xr(0,6.28f)),xr(.3f,.6f),.04f,.2f,0x50ffb0,.9f,true);}}}break;
	case T_STENCIL:if(p.rel){glyphAt(p.w,.30f,letterC(),colIdx==9?1:0,palRGB(colIdx%9));sndF(colIdx==9?SND_Sharp1:SND_Spray,.6f,.1f,p.w.x);if(colIdx==9){int i=pickF(p.w,0);if(i>=0){dmg(i,2.4f);bleedF(i,w2l(i,p.w-F2{.05f,0}),w2l(i,p.w+F2{.05f,0}),xr(2,5),2);}}}break;
	case T_HSAW:if(p.down){if(l>.012f){F2 u=snapDir(d);bool on=false;for(int i=0;i<X_NP;i++)if(pUsed(i)&&pNear(i,p.w,.03f)){F2 a=w2l(i,last),b=w2l(i,p.w);if(!pIn(i,a,.004f)&&!pIn(i,b,.004f))continue;on=true;segL(i,7,a,b,.05f,0x5c0808,.5f);cutL(i,1,a,b,.030f);cutL(i,2,a,b,.024f,.85f);segL(i,4,a,b,.02f,0x3c0606,.5f);if(ch(l*9))bleedF(i,a,b,xr(2,5),2.2f);P[i].blood+=l;if(i==pickF(p.w,.004f)){dmg(i,l*9);XP&x=xp[i];if(fl(x.sp-b)>.16f)x.sawn=0;x.sp=.8f*x.sp+.2f*b;if(x.sawn==0)x.sp=b;x.sawn+=l;F2 m=.5f*(a+b);xOnStroke(i,l*.5f,l2w(i,m));vitalF(i,m,p.w,-.02f);if(x.sawn>1.5f){x.sawn=0;F2 c=l2w(i,x.sp);if(slashF(c-.26f*u,c+.26f*u,.010f,.6f))sndF(SND_Break1+(int)xr(0,2.9f),.9f,.1f,c.x);}}if(ch(.25f))dropF(p.w,{u.x*xr(-.8f,.8f),xr(0,.4f)},-.4f,xr(.3f,1.2f),xr(2,4),.007f,0);}
			last=p.w;acc=on?.12f:0;}if(acc>0){loop1=1;lid1=SND_Shave1;}}break;
	case T_PEEL:if(p.down)shTo=p.w;if(p.press){st=0;if(!sheetGrab(p.w)){hitP=pickF(p.w,.02f);if(hitP>=0){hitL=w2l(hitP,p.w);st=1;sndF(SND_Sharp1,.35f,.1f,p.w.x);}}}
		if(p.down&&st==1&&hitP>=0){F2 q=w2l(hitP,p.w)-hitL;if(fl(q)>.025f){st=2;sheetStart(hitP,hitL,fnrm(q));}}if(p.down&&peelS>0){loop1=.9f;lid1=SND_Shave2;}if(p.rel){sheetDrop();st=0;hitP=-1;}break;
	case T_TRASH:if(p.press){if(gadTrash(p.w))break;{int n=0,k=sheetAt(p.w,n);if(k>=0){SH[k].on=false;break;}}if(takeBack(p.w))break;int i=pickF(p.w,.02f);if(i>=0){F2 w=pPos(i);for(int k=0;k<6;k++)puffF(w+F2{xr(-.08f,.08f),xr(-.08f,.08f)},{xr(-.3f,.3f),xr(0,.5f)},xr(.3f,.6f),.06f,.24f,0x9a968e,.5f,false);sndF(SND_Swing,.6f,.1f,w.x);pDel(i);reconnect();}else for(auto&o:O_)if(o.on&&fl(o.p-p.w)<.09f){o.on=false;break;}}break;
	default:if(tool>=T_DOGS)gadToolStep(p,dt);}
	if(p.press&&tool<T_DOGS)crowsScare(p.w);if(tool==T_TORCH&&p.down)snowHeat(p.w,dt);
	loopF(0,lid0,loop0,tool==T_DRILL?drillP:tool==T_NITRO?1.5f:1.f);loopF(1,lid1,loop1,tool==T_HSAW?.62f:.8f);
}
void xToolDraw(const XPtr&p){
	const F2 w=p.down?p.w:vis;bool hl=p.down;float t;
	switch(tool){
	case T_HAMMER:case T_WRENCH:case T_CROWBAR:if(anim>0||hl){t=anim>.19f?(.30f-anim)/.11f:anim>0?1-(.19f-anim)/.19f*.6f:.4f;float a=1.15f*(1-t);static const int S[3]={S_Hammer,S_Wrench,S_Crowbar};sprF(S[tool-T_HAMMER],(anim>0?p0:w)+F2{0,.0f},a,1,1);}break;
	case T_FORK:case T_SPOON:if(anim>0||hl){float k=tool==T_FORK?.28f:.45f;t=anim>0?sinf(anim/k*PI_):0;sprF(tool==T_FORK?S_Fork:S_Spoon,(anim>0?p0:w)+F2{.07f*(1-t)-.02f*t,.03f*(1-t)},.25f,1,1);}break;
	case T_FEATHER:if(hl)sprF(S_Feather,w,.4f+.3f*sinf(timeNow*22),1,1);break;
	case T_TKNIFE:if(hl&&anim>0)ringF(w,.08f,0xffffff,.7f);break;
	case T_XBOW:if(hl||anim>.3f){sprF(S_Crossbow,w+F2{.14f+(anim>.4f?.04f:0),-.02f},-.08f,1,1);ringF(w,.07f,0xffffff,.8f);}break;
	case T_TORCH:if(hl)sprF(S_Torch,w+F2{.12f,0},0,1,1);break;
	case T_WATER:if(hl){sprF(S_Hose,w+F2{.12f,0},0,1,1);}break;
	case T_ACID:if(hl)sprF(S_Acid,w+F2{.02f,.015f},2.2f,1,1);break;
	case T_RCBOMB:if(hl)ringF(w,.09f,0xff6040,.8f);break;
	case T_RPG:if(anim>.6f||hl){F2 s={X_W-.05f,CLAMP(w.y+.25f,X_FL+.2f,X_CE-.1f)};ringF(w,.14f,0xffffff,.8f);ringF(w,.06f,0xff4030,.9f);}break;
	case T_SHOCK:if(hl){float j=charge>.45f?.012f:0;for(int s=-1;s<=1;s+=2)sprF(S_Paddle,w+F2{s*.10f+xr(-j,j),.005f+xr(-j,j)},-s*.15f,.75f,.75f);if(charge>.36f)for(int n=0;n<4;n++){F2 a=w-F2{.10f,.02f};if(n>1)a=w+F2{n==2?-.10f:.10f,-.03f};F2 u=n>1?.05f*fdir(xr(0,6.28f)):F2{.04f,0};for(int k=1;k<=5;k++){F2 b=a+u+F2{xr(-.02f,.02f),xr(-.04f,.04f)};lineF(a,b,.020f,0x58a0ff,.5f);lineF(a,b,.008f,0xe8f6ff,1);a=b;}}}break;
	case T_BANDAGE:if(hl)sprF(S_Bandage,w+F2{0,0},-.1f,1,1);break;
	case T_SEW:if(hl){if(st==1&&hitP>=0){F2 a=l2w(hitP,hitL);lineF(a,w,.008f,0x181018,.9f);ringF(a,.06f,0xffffff,.8f);}sprF(S_Needle,w,.35f,.85f,.85f);}break;
	case T_BLOODSYR:if(hl){float a=.9f;F2 u=fdir(a),q=hitP>=0?l2w(hitP,hitL):w,tt=q-(hitP>=0?.03f:-.03f)*u;float f=hitP>=0?(syrBlood<1?charge:charge<1&&st!=9?1-charge:1):syrBlood;f=CLAMP(f,0,1);if(charge>=1)f=syrBlood;F2 m=tt+.225f*u;if(f>.05f)lineF(m,m+(.075f*f)*u,.03f,0x8a0808,.95f);sprF(S_SyringePlunger,tt+(.21f+.085f*f)*u,a,.62f,.62f);sprF(S_SyringeBody,tt,a,.62f,.62f);}break;
	case T_MAGIC:if(hl){softF(w,.55f,0x7020d0,.55f,true);sprF(S_Orb,w,0,1+.06f*sinf(timeNow*9),1+.06f*sinf(timeNow*9));ringF(w,.34f+.04f*sinf(timeNow*7),0x9050ff,.6f);}break;
	case T_STENCIL:if(hl){ringF(w,.36f,0xffffff,.5f);glyphF(w,.30f,letterC(),colIdx==9?0xffffff:palRGB(colIdx),.8f);}break;
	case T_HSAW:if(hl){float a=atan2f(dirv_.y,dirv_.x);if(a>PI_/2)a-=PI_;if(a<-PI_/2)a+=PI_;sprF(S_HandSaw,w,a,1,1);}break;
	case T_PEEL:if(hl)sprF(S_Peeler,w,.35f,1,1);break;
	case T_TRASH:if(hl)sprF(S_Trash,w+F2{.10f,-.08f},0,.6f,.6f);break;
	default:if(tool>=T_DOGS)gadToolDraw(w,hl);}
}
// ---- texts ------------------------------------------------------------------------
static const char*XN[2][ID_COUNT-T_SPONGE-1]={{"Hammer","Wrench","Crowbar","Hand saw","Fork","Spoon","Feather","Throwing knives","Crossbow","Flamethrower","Acid","Water","Grenade","Remote bomb","Rocket launcher","Bear trap","Defibrillator","Bandages","Sewing kit","Empty syringe","Dark magic","Stencil","Skin peeler","Trash bin","Dogs","Liquid nitrogen","Piranha tank","Circular saw","Closing walls","Turret","Cannon","Meat grinder","Guillotine","Steamroller","Harpoon","Pendulum","Drone","Voodoo doll","Parasite","Magnet","Glue","Drill","Giant fan","Snowman","Hook","Electric chair","Shovel","Spare parts","Your face","Head size","Body","Hair","Skin tone","Clothes","Pose","Room","Christmas","Undo","Replay","Album","Photo","Save scene","Load scene","Options","Sports with the head","Challenges","Chain reaction","Wheel of fortune","Swap victims"},
	{"Martello","Chiave inglese","Piede di porco","Sega a mano","Forchetta","Cucchiaio","Piuma","Coltelli da lancio","Balestra","Lanciafiamme","Acido","Acqua","Granata","Bomba telecomandata","Lanciarazzi","Tagliola","Defibrillatore","Bende","Ago e filo","Siringa vuota","Magia oscura","Stencil","Scuoiatore","Cestino","Cani","Azoto liquido","Vasca di piranha","Sega circolare","Muri che si chiudono","Torretta","Cannone","Tritacarne","Ghigliottina","Rullo compressore","Arpione","Pendolo","Drone","Bambola vudù","Parassita","Calamita","Colla","Trapano","Ventilatore gigante","Pupazzo di neve","Gancio","Sedia elettrica","Pala","Pezzi di ricambio","La tua faccia","Testa","Corpo","Capelli","Pelle","Vestiti","Posa","Stanza","Natale","Torna indietro","Rivedi la morte","Album","Foto","Salva scena","Carica scena","Opzioni","Sport con la testa","Sfide","Reazione a catena","Ruota della fortuna","Scambia vittima"}};
static const char*XS[2][ID_COUNT-T_SPONGE-1]={{"Hammer","Wrench","Crowbar","Handsaw","Fork","Spoon","Feather","T.knife","Crossb.","Flames","Acid","Water","Grenade","R.bomb","Rocket","Trap","Defib.","Bandage","Sew","Syringe","Magic","Stencil","Peeler","Trash","Dogs","Nitrogen","Piranha","Circ.saw","Walls","Turret","Cannon","Grinder","Guillot.","S.roller","Harpoon","Pendulum","Drone","Voodoo","Parasite","Magnet","Glue","Drill","Fan","Snowman","Hook","E.chair","Shovel","Parts","Face","Head","Body","Hair","Skin","Clothes","Pose","Room","Xmas","Undo","Replay","Album","Photo","Save","Load","Options","Sports","Challeng.","Chain","Wheel","Swap"},
	{"Martello","Chiave","P.porco","Sega m.","Forch.","Cucch.","Piuma","C.lancio","Balestra","Fiamme","Acido","Acqua","Granata","Bomba","Razzi","Tagliola","Scossa","Bende","Cuci","Siringa","Magia","Stencil","Scuoia","Cestino","Cani","Azoto","Piranha","S.circol.","Muri","Torretta","Cannone","Tritac.","Ghigliot.","Rullo c.","Arpione","Pendolo","Drone","Vudù","Parass.","Calamita","Colla","Trapano","Ventil.","Pupazzo","Gancio","Sedia el.","Pala","Ricambi","Faccia","Testa","Corpo","Capelli","Pelle","Vestiti","Posa","Stanza","Natale","Indietro","Replay","Album","Foto","Salva","Carica","Opzioni","Sport","Sfide","Catena","Ruota","Scambio"}};
static const char*XH[2][T_COUNT-T_SPONGE-1]={{"Tap to hit. Breaks bones and joints.","Tap to hit.","Tap to hit hard.","Saw back and forth on the same spot to cut through.","Tap to stab.","Tap an eye to scoop it out.","Rub the body to tickle.","Tap to throw. Pull them out with the hand.","Tap to shoot: pins the body to the wall.","Hold to burn. Water puts the fire out.","Hold to pour: eats skin and flesh.","Hold to wash. Aimed at the head it drowns.","Tap to drop: explodes after a moment.","Tap to place. A, or tap the bomb: detonate.","Tap the target.","Tap a limb or the floor. On the head: timed reverse trap.","Hold on the body. Restarts the heart of the dead.","Rub the wounds to stop the bleeding.","Drag from one part to another to sew them together.","Hold to draw blood, again to give it back. In the heart it revives.","Hold to lift. Hold on the dead to raise them.","D-pad up/down: letter. Release to stamp. Last colour: blade.","Pull the skin: it comes off. Then drag it, with the hand too.","Tap a part to remove it.","Tap the body: they bite and carry it off. Tap the floor: come.","Hold to freeze, then hit: it shatters. Fire thaws.","Tap to place it. Lower the victim with the rope.","Tap: place. Tap it: on/off. Drag it to cut.","Tap: they close. Tap again: they open.","Tap to place it, tap it to fire.","Drag: aim. Tap the wheel: loads the victim and fires.","Tap it to switch on, then drop the victim in.","Place it on the neck and tap: the blade falls. Tap: up.","Tap it to start. Flattens what lies on the floor.","Tap the body: the winch pulls. Tap again: out.","Tap it to start. Drag: position and length.","D-pad or stylus: fly. The blades cut. A: grenade.","Tap: pin. Drag: pull. The other tools work on it too.","Tap the body: it goes in, crawls under the skin and bursts out.","Hold it near nails, knives, bullets: it rips them out.","Tap: sticks to the wall. Drag: joins two parts.","Hold it still on the body. In the brain: crazy limbs.","Tap it: blows, sucks in, off.","Tap to place it. Melt it with the flamethrower.","Tap the body to hook it, then drag. A: conveyor to the grinder.","Tap the chair: the victim sits. Tap the lever: current.","Tap the ground: dig. Tap the heap: fill the grave.","D-pad up/down: which. Tap: it drops. Then sew it on."},
	{"Tocca per colpire. Rompe ossa e giunture.","Tocca per colpire.","Tocca per colpire forte.","Sega avanti e indietro nello stesso punto per tagliare.","Tocca per infilzare.","Tocca un occhio per cavarlo.","Strofina il corpo per fare il solletico.","Tocca per lanciare. Si tolgono con la mano.","Tocca per tirare: inchioda al muro.","Tieni premuto per bruciare. L'acqua spegne.","Tieni premuto per versare: corrode pelle e carne.","Tieni premuto per lavare. Sulla testa fa affogare.","Tocca per lasciarla cadere: esplode dopo un attimo.","Tocca per piazzarla. A, o tocca la bomba: esplode.","Tocca il bersaglio.","Tocca un arto o il pavimento. Sulla testa: trappola a tempo.","Tieni premuto sul corpo. Fa ripartire il cuore dei morti.","Strofina le ferite per fermare il sangue.","Trascina da una parte all'altra per cucirle.","Tieni premuto: preleva sangue, poi lo ridà. Nel cuore rianima.","Tieni premuto per sollevare. Sui morti li resuscita.","Croce su/giù: lettera. Rilascia per stampare. Ultimo colore: lama.","Tira la pelle: si stacca. Poi la trascini, anche con la mano.","Tocca una parte per toglierla.","Tocca il corpo: mordono e se lo portano via. Pavimento: vengono.","Tieni premuto: congela. Poi colpisci: va in pezzi.","Tocca per metterla. Cala la vittima con la corda.","Tocca: la metti. Toccala: accende. Trascinala: taglia.","Tocca: si chiudono. Tocca ancora: si aprono.","Tocca per metterla, toccala per farla sparare.","Trascina: miri. Tocca la ruota: carica la vittima e spara.","Toccalo per accenderlo, poi buttaci la vittima.","Mettila sul collo e toccala: cade la lama. Ancora: risale.","Toccalo: parte e appiattisce quello che è a terra.","Tocca il corpo: l'argano tira. Tocca ancora: lo togli.","Toccalo per farlo partire. Trascina: posto e lunghezza.","Croce o pennino: vola. Le eliche tagliano. A: granata.","Tocca: spillo. Trascina: tira. Vanno anche gli altri strumenti.","Tocca il corpo: entra, si muove sotto la pelle ed esce.","Tienila vicino a chiodi, coltelli, proiettili: li strappa.","Tocca: attacca al muro. Trascina: unisce due parti.","Tienilo fermo sul corpo. Nel cervello: arti impazziti.","Toccalo: soffia, aspira, spento.","Tocca per metterlo. Scioglilo col lanciafiamme.","Tocca il corpo e trascina. A: nastro fino al tritacarne.","Tocca la sedia: si siede. Tocca la leva: corrente.","Tocca la terra: scavi. Tocca il mucchio: la ricopri.","Croce su/giù: quale. Tocca: cade. Poi la cuci addosso."}};
const char*xName(int t,bool it){return XN[it][t-T_SPONGE-1];}const char*xShort(int t,bool it){return XS[it][t-T_SPONGE-1];}const char*xHelp(int t,bool it){return XH[it][t-T_SPONGE-1];}
const char*xOptVal(int id,bool it){static const char*H[2][3]={{"normal","big","huge"},{"normale","grande","enorme"}},*A[2][4]={{"shaved","short","long","punk"},{"rasato","corti","lunghi","punk"}},*S[2][4]={{"light","tan","dark","zombie"},{"chiara","olivastra","scura","zombi"}},*C[2][5]={{"none","t-shirt","orange","stripes","Santa"},{"nessuno","maglietta","tuta","a righe","Babbo N."}},*Y[2][BO_N]={{"man","woman","fat","thin","strong","robot","skeleton","jelly"},{"uomo","donna","grasso","magro","muscoloso","robot","scheletro","gelatina"}},*O[2][3]={{"hanging","standing","runs away"},{"appesa","in piedi","scappa"}},*R[2][7]={{"stone","hospital","bricks","butcher","lab","cemetery","space"},{"pietra","ospedale","mattoni","macelleria","laborat.","cimitero","spazio"}};
	switch(id){case F_HEAD:return H[it][opt.head%3];case F_HAIR:return A[it][opt.hair&3];case F_SKIN:return S[it][opt.skin&3];case F_CLOTHES:return C[it][opt.clothes%5];case F_BODY:return Y[it][opt.body%BO_N];case F_XMAS:return opt.xmas?"ON":"OFF";case F_POSE:return O[it][opt.pose%3];case F_ROOM:return R[it][opt.room%7];}return "";}
// ---- saved scene ------------------------------------------------------------------
int xState(u8*b,int mx,int save){ // 0 load 1 save 2 load the victim only, not what stands in the room
	const u32 ROOM_=0x3FFC00A|(1u<<1);
	struct R{void*p;int n;}L[]={{xp,(int)sizeof(XP)*MAXP},{O_,sizeof O_},{Z,sizeof Z},{G_,sizeof G_},{&xBlood,4},{&xAir,4},{&xVitalGone,sizeof xVitalGone},{&eyesGone,4},{&organs,4},{&faceHits,4},{&syrBlood,4},{SH,sizeof SH},{PE,sizeof PE},{&nPE,4},{PL,sizeof PL},{GD,sizeof GD},{DP,sizeof DP},{&PA,sizeof PA},{HR,sizeof HR},{PN,sizeof PN},{&nPin,4},{FI,sizeof FI},{&poolRed,4},{HK_,sizeof HK_},{&EC,sizeof EC},{&GV,sizeof GV}};int n=0;
	int bi=0;for(auto&r:L){if(n+r.n>mx)return -1;if(save==1)memcpy(b+n,r.p,r.n);else if(save==0||!(ROOM_>>bi&1))memcpy(r.p,b+n,r.n);n+=r.n;bi++;}if(save==2){PA.st=0;save=0;}if(!save){shHeld=-1;for(int i=0;i<SHN;i++)if(SH[i].on){SH[i].hold=-1;if(!SH[i].gut)sheetTex(i,SH[i].limb,SH[i].a,SH[i].u,SH[i].L,SH[i].w);}nTear=0;pain=spasm=0;held=0;wallsF(GD[G_WALLS].on?GD[G_WALLS].v:0);pitF(graveX(),PTW,GD[G_PIT].on?GV.d*PTD:0);GD[G_CANNON].run=false;GD[G_CANNON].i=0;gHeld=-1;for(auto&r:RK)r.on=false;}return n;}

const char*xVictim(int body,int n){static const char*M[16]={"Mario","Gino","Ugo","Piero","Carlo","Franco","Bruno","Dino","Walter","Otto","Igor","Boris","Oscar","Ivan","Hugo","Max"},*W_[16]={"Gina","Carla","Rosa","Ada","Berta","Olga","Wanda","Irma","Elsa","Zoe","Mara","Dora","Greta","Ines","Vera","Ursula"},*R_[16]={"XR-7","B-12","K-9","TZ-3","RX-40","Z-80","C-64","M-5","HAL","T-101","V-2","R-9","Q-8","D-20","N-7","P-3"};n&=15;return body==BO_WOMAN?W_[n]:body==BO_ROBOT?R_[n]:M[n];}
const char*xCause(int c,bool it){return c==-2?(it?"dissanguamento":"blood loss"):c==-3?(it?"soffocamento":"suffocation"):c<0?"?":platName(c);}
