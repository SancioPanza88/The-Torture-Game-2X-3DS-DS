#include "game.h"
#include "data.h"
#include "rooms.h"
LimbDef LB[17];float LPPU[17],LPPX[17];static const LimbDef*LIMBS0(){return LIMBS;}
#define LIMBS LB
struct HKs{float x,y;};static inline b2Vec2 operator*(HKs k,b2Vec2 a){return b2Vec2(k.x*a.x,k.y*a.y);}static inline HKs HK(int l){float k=l==L_HEAD?headK():1.f;return{k*BODYW[opt.body%BO_N][l],k};}
Piece P[MAXP];Link K[MAXLINK];Spike SP[MAXSPIKE];b2World*W;b2Body*ground;
static Drop D[MAXDROP];static Bleeder B[MAXBLEED];static Casing C[MAXCASE];static Puff F[MAXPUFF];
float health=100,lowest=100,bpm=70,stressv,timeNow;bool alive=true,everHurt;int nPieces,nLinks,nDrops,physIt=8;
int statShots,statCuts,statTorn,statKills;static int arteries;static u8 wrists;static float vit[NLIMB];
static const b2Vec2 HEART(.037f,.193f),BRAIN0(-.003f,.126f);
#define BRAIN (HK(L_HEAD)*BRAIN0)
u32 bloodCol(float a){float v=rf(.34f,.5f);if(opt.body>=BO_ROBOT){u32 c=bloodMap(opt.body,(u32)(v*255)<<16);return col((c>>16&255)/255.f,(c>>8&255)/255.f,(c&255)/255.f,clampf(rf(.6f,.88f)*a,0,1));}return col(v,v*rf(0,.06f),v*rf(0,.05f),clampf(rf(.6f,.88f)*a,0,1));}
// ---------------------------------------------------------------- geometry helpers
static bool inside(const b2Vec2*p,int n,b2Vec2 q,float tol=0){for(int i=0;i<n;i++){b2Vec2 a=p[i],e=p[(i+1)%n]-a;float l=e.Length();if(b2Cross(e,q-a)<-tol*l)return false;}return true;}
static float area(const b2Vec2*p,int n){float s=0;for(int i=0;i<n;i++)s+=b2Cross(p[i],p[(i+1)%n]);return s*.5f;}
static int clip(const b2Vec2*p,int n,b2Vec2 o,b2Vec2 nr,float off,b2Vec2*out,int mx){ // keeps dot(nr,x-o)>=off
	int m=0;for(int i=0;i<n;i++){b2Vec2 a=p[i],b=p[(i+1)%n];float da=b2Dot(nr,a-o)-off,db=b2Dot(nr,b-o)-off;if(da>=0&&m<mx)out[m++]=a;if((da>=0)!=(db>=0)&&m<mx)out[m++]=a+(da/(da-db))*(b-a);}return m;}
static int reduce(b2Vec2*p,int n,int mx){while(n>mx){int bi=0;float ba=1e9;for(int i=0;i<n;i++){float a=fabsf(b2Cross(p[i]-p[(i+n-1)%n],p[(i+1)%n]-p[(i+n-1)%n]));if(a<ba){ba=a;bi=i;}}for(int i=bi;i<n-1;i++)p[i]=p[i+1];n--;}return n;}
static inline b2Vec2 bv(F2 a){return V(a.x,a.y);}static inline F2 f2(b2Vec2 a){return{a.x,a.y};}
static inline u32 rgbA(u32 c,float a){return col((c>>16&255)/255.f,(c>>8&255)/255.f,(c&255)/255.f,a);}
static b2Body*wallB[2];static b2Body*floorB;static float pitX,pitW,pitD;static bool pitQ;static void floorBuild();
static inline b2Vec2 wpt(int i,b2Vec2 l){return i<0?l:b2Mul(P[i].b->GetTransform(),l);}
static inline b2Vec2 lpt(int i,b2Vec2 w){return i<0?w:b2MulT(P[i].b->GetTransform(),w);}
static void setShape(Piece&q){
	while(q.b->GetFixtureList())q.b->DestroyFixture(q.b->GetFixtureList());
	b2PolygonShape s;s.Set(q.p,q.np);b2FixtureDef f;f.shape=&s;f.density=LIMBS[q.limb].density;f.friction=.45f;f.restitution=.05f;f.filter.categoryBits=2;f.filter.maskBits=1;q.b->CreateFixture(&f);
	q.c=s.m_centroid;q.rad=0;for(int i=0;i<q.np;i++){float d=(q.p[i]-q.c).Length();if(d>q.rad)q.rad=d;}
}
static int pieceNew(){for(int i=0;i<MAXP;i++)if(!P[i].used){memset(&P[i],0,sizeof(Piece));P[i].used=true;nPieces++;xPieceNew(i);return i;}return -1;}
// ---------------------------------------------------------------- links (all constraints)
void linkBuild(Link&k){
	if(k.j){W->DestroyJoint(k.j);k.j=0;}
	b2Body*a=P[k.a].b,*b=k.b<0?ground:P[k.b].b;
	if(k.type==LK_LIMB){const JointDef&J=JOINTS[k.def];b2RevoluteJointDef d;d.bodyA=b;d.bodyB=a;d.localAnchorA=k.lb;d.localAnchorB=k.la;d.referenceAngle=0;d.enableLimit=true;d.lowerAngle=J.lo;d.upperAngle=J.hi;d.enableMotor=true;d.motorSpeed=0;d.maxMotorTorque=.035f;k.j=W->CreateJoint(&d);}
	else if(k.type==LK_ROPE){b2DistanceJointDef d;d.bodyA=b;d.bodyB=a;d.localAnchorA=k.lb;d.localAnchorB=k.la;d.length=k.len;d.minLength=0;d.maxLength=k.len;d.collideConnected=true;k.j=W->CreateJoint(&d);}
	else if(k.type==LK_NAIL||k.type==LK_STAPLE){b2RevoluteJointDef d;d.bodyA=b;d.bodyB=a;d.localAnchorA=k.lb;d.localAnchorB=k.la;d.enableMotor=true;d.maxMotorTorque=k.type==LK_NAIL?.12f:.05f;d.collideConnected=true;k.j=W->CreateJoint(&d);}
	else{b2WeldJointDef d;d.bodyA=b;d.bodyB=a;d.localAnchorA=k.lb;d.localAnchorB=k.la;d.referenceAngle=a->GetAngle()-b->GetAngle();d.collideConnected=true;k.j=W->CreateJoint(&d);}
	a->SetAwake(true);b->SetAwake(true);
}
int linkNew(int t,int a,b2Vec2 la,int b,b2Vec2 lb){for(int i=0;i<MAXLINK;i++)if(!K[i].used){memset(&K[i],0,sizeof(Link));Link&k=K[i];k.used=true;k.type=t;k.a=a;k.b=b;k.la=la;k.lb=lb;k.str=1;k.group=-1;nLinks++;return i;}return -1;}
void linkDel(int i){Link&k=K[i];if(!k.used)return;if(k.j)W->DestroyJoint(k.j);if(P[k.a].used&&P[k.a].b)P[k.a].b->SetAwake(true);if(k.b>=0&&P[k.b].used&&P[k.b].b)P[k.b].b->SetAwake(true);k.used=false;k.j=0;nLinks--;}
static void pieceDel(int i){for(int k=0;k<MAXLINK;k++)if(K[k].used&&(K[k].a==i||K[k].b==i))linkDel(k);for(int d=0;d<MAXDROP;d++)if(D[d].used&&D[d].att&&D[d].piece==i){D[d].used=false;nDrops--;}for(int b=0;b<MAXBLEED;b++)if(B[b].used&&B[b].piece==i)B[b].used=false;W->DestroyBody(P[i].b);P[i].used=false;P[i].b=0;nPieces--;}
// ---------------------------------------------------------------- surfaces
static inline V2f apx(int limb,b2Vec2 l){const LimbDef&L=LIMBS[limb];return{L.ax+(l.x-L.bx)*LPPX[limb],L.ay+(l.y-L.by)*LPPU[limb]};}
static inline V2f cpx(b2Vec2 w){return{(w.x+HW)*ROOM_PPU,(w.y+HH)*ROOM_PPU};}
static void limbStamp(int pi,int layers,int spr,b2Vec2 l,float rot,float sc,u32 c,int blend,int mode=M_ALPHA){V2f q=apx(P[pi].limb,l);for(int i=0;i<3;i++)if(layers>>i&1){gList(LS_SKIN+i);gScissor(P[pi].limb);gSpriteMode(spr,mode,q.x,q.y,rot,sc,sc,c,blend,LPPU[P[pi].limb]);}gList(LS_WORLD);}
static void limbStroke(int pi,int layers,int spr,b2Vec2 a,b2Vec2 b,float w,float f0,float f1,u32 c,int blend,int mode=M_ALPHA){V2f p=apx(P[pi].limb,a),q=apx(P[pi].limb,b);V2f sa=gNa,sb=gNb;if(gRibbon){const b2Rot&r=P[pi].b->GetTransform().q;b2Vec2 u=b2MulT(r,V(sa.x,sa.y)),v=b2MulT(r,V(sb.x,sb.y));gNa={u.x,u.y};gNb={v.x,v.y};}for(int i=0;i<3;i++)if(layers>>i&1){gList(LS_SKIN+i);gScissor(P[pi].limb);gStroke(spr,mode,p.x,p.y,q.x,q.y,w*LPPU[P[pi].limb],f0,f1,c,blend);}gList(LS_WORLD);gNa=sa;gNb=sb;}
static inline bool skyAt(float y){return (opt.room==6&&y>-HH+FLOORH+.02f)||(opt.room==5&&y>-.45f);}
static void canvasStamp(int spr,b2Vec2 w,float rot,float sx,float sy,u32 c,int blend=B_PREMUL,int mode=M_ALPHA){if(skyAt(w.y))return;V2f q=cpx(w);gList(LS_CANVAS);gSpriteMode(spr,mode,q.x,q.y,rot,sx,sy,c,blend,ROOM_PPU);gList(LS_WORLD);}
void limbSpray(int pc,b2Vec2 l,int s0,int n,float s,float rot,int layers){limbStamp(pc,layers,s0+rand()%n,l,rot,s,bloodCol(),B_ATOP);}
void eraseAt(int pc,b2Vec2 l,float s,int layers,int spr){limbStamp(pc,layers,spr,l,rf(0,6.28f),s,0xffffffff,B_ERASE);}
void splat(int s0,int n,b2Vec2 p,float a,float b,float rot,float al){float s=rf(a,b);canvasStamp(s0+rand()%n,p+V(rf(-.05f,.05f),rf(-.05f,.05f)),rot,s,s,bloodCol(al));}
// ---------------------------------------------------------------- particles
void puff(b2Vec2 p,b2Vec2 v,float life,float s0,float s1,float r,float g,float b,float a,int spr,float gr){if(opt.body>=BO_ROBOT&&r>.3f&&g<.1f){u32 c=bloodMap(opt.body,(u32)(r*255)<<16);r=(c>>16&255)/255.f;g=(c>>8&255)/255.f;b=(c&255)/255.f;}for(int i=0;i<MAXPUFF;i++)if(!F[i].used){Puff&f=F[i];f.used=true;f.add=false;f.p=p;f.v=v;f.life=f.max=life;f.s0=s0;f.s1=s1;f.r=r;f.g=g;f.b=b;f.al=a;f.a=rf(0,6.28f);f.w=rf(-2,2);f.spr=spr;f.grav=gr;return;}}
void casing(int spr,b2Vec2 p){for(int i=0;i<MAXCASE;i++)if(!C[i].used){Casing&c=C[i];c.used=true;c.p=p;float a=rf(50,130)*PI/180,s=rf(1.2f,2.2f);c.v=V(cosf(a)*s,sinf(a)*s);c.a=rf(0,6.28f);c.w=rf(-9,9);c.life=3;c.spr=spr;c.snd=false;return;}}
void dropNew(b2Vec2 p,b2Vec2 v,float z,float vz,float liq,float lw,int kind){
	if(nDrops>MAXDROP*.6f&&chance((nDrops-MAXDROP*.6f)/(MAXDROP*.4f)))return;
	for(int i=0;i<MAXDROP;i++)if(!D[i].used){Drop&d=D[i];memset(&d,0,sizeof d);d.used=true;nDrops++;d.piece=-1;d.kind=kind;d.pos=p;d.vel=v;d.z=z;d.vz=vz;d.life=rf(.8f,2.5f);d.liq=liq;d.fr=kind&&kind<5?rf(300,900):rf(125,600);d.air=rf(1,2);d.lw=lw;d.sc=.33f+rf(-.05f,.05f);d.afm=.1f;
		float q=rf(.33f,.48f);d.r=q;d.g=0;d.bl=0;d.al=rf(.62f,.85f);if(kind==0&&opt.body>=BO_ROBOT)d.c=bloodCol();else d.c=kind==DK_ACID?col(.55f,.85f,.1f,.8f):kind==DK_TEAR?col(.75f,.88f,1.f,.45f):col(q,0,0,d.al);if(kind>=5){d.life=rf(1.2f,1.7f);d.fr=rf(90,260);}return;}
}
static int bleedNew(int pc,b2Vec2 a,b2Vec2 b,float life,float rate,float lw){for(int i=0;i<MAXBLEED;i++)if(!B[i].used){Bleeder&q=B[i];memset(&q,0,sizeof q);q.used=true;q.piece=pc;q.a=a;q.b=b;q.life=q.max=life;q.rate=rate;q.lw=lw;q.minr=1;return i;}return -1;}
// ---------------------------------------------------------------- health
static void kill(bool vital=false){if(!alive)return;if(opt.resist==2)return;if(vital)xVitalGone=true;xOnKill();alive=false;health=0;statKills++;b2Vec2 h=focusPoint();snd(SND_Death,1,.05f,h.x);}
void damage(int pi,float am,bool raw){
	if(pi>=0&&am>0)xStrike(pi,am);
	if(!alive||am<=0)return;if(pi>=0){Piece&q=P[pi];if(!q.conn)return;if(!raw)am*=LIMBS[q.limb].dm*vit[q.limb];am*=q.anaesT>0?q.anaes:1;}
	xOnDamage(pi,am);am*=resistK();everHurt=true;health-=am;stressv=clampf(stressv+am*.035f,0,1);if(health<lowest)lowest=health;if(health<=0)kill();
}
void heal(float a){if(!alive)return;float mx=lowest+(100-lowest)*.35f;if(mx<health)mx=health;health=clampf(health+a,0,mx);}
static void connectivity(){
	static s8 st[MAXP];int n=0;int brainP=-1,heartP=-1;
	for(int i=0;i<MAXP;i++)if(P[i].used){P[i].conn=false;if(P[i].limb==L_HEAD&&inside(P[i].p,P[i].np,BRAIN,.02f))brainP=i;if(P[i].limb==L_CHEST&&inside(P[i].p,P[i].np,HEART,.02f))heartP=i;}
	if(brainP>=0){P[brainP].conn=true;st[n++]=brainP;}
	while(n){int a=st[--n];for(int k=0;k<MAXLINK;k++)if(K[k].used&&(K[k].type==LK_LIMB||K[k].group==77)&&(K[k].a==a||K[k].b==a)){int o=K[k].a==a?K[k].b:K[k].a;if(o>=0&&!P[o].conn){P[o].conn=true;st[n++]=o;}}}
	if(alive&&(brainP<0||heartP<0||!P[heartP].conn))kill();
}
static float capD(b2Vec2 p,b2Vec2 c,float hx,float hy){b2Vec2 d=p-c;d.x=d.x>hx?d.x-hx:d.x<-hx?d.x+hx:0;d.y=d.y>hy?d.y-hy:d.y<-hy?d.y+hy:0;return d.Length();}
static void gore(b2Vec2 p,int pi,b2Vec2 l){ // brain / heart: big one-off burst
	splat(S_SplatterLargeSpray01,6,p,.8f,1.05f,rf(0,6.28f));int n=8+rand()%5;for(int i=0;i<n;i++){float a=rf(0,6.28f),r=rf(.05f,.45f);splat(chance(.7f)?S_SplatterFineSpraySmall01:S_SplatterSmallSpray01,6,p+V(cosf(a)*r,sinf(a)*r),.8f,1.1f,rf(0,6.28f));}
	for(int i=0;i<2;i++)limbSpray(pi,l,S_SplatterSmallSpray01,6,rf(.8f,1),rf(0,6.28f),7);for(int i=0;i<5;i++)dropNew(p,V(rf(-1,1),rf(-.2f,1.6f)),-.3f,rf(.5f,2),rf(3,8),rf(.008f,.011f));
	for(int i=0;i<5;i++)puff(p,V(rf(-.6f,.6f),rf(-.4f,.7f)),rf(.25f,.5f),.05f,.28f,.42f,0,0,.55f,S_Puff01+rand()%3);
	sndR(SND_Squish1,4,1,.1f,p.x);
}
static bool vitalAt(int pi,b2Vec2 l,b2Vec2 w,float r){
	Piece&q=P[pi];if(!q.conn||!alive)return false;
	if(q.limb==L_HEAD&&capD(l,BRAIN,.012f*headK(),0)<.045f*headK()+r){gore(w,pi,l);for(int i=0;i<4;i++)dropNew(w,V(rf(-.8f,.8f),rf(0,1.4f)),-.2f,rf(.6f,2),rf(6,12),.018f,1+rand()%4);kill(true);return true;}
	if(q.limb==L_CHEST&&capD(l,HEART,0,.023f)<.0446f+r){gore(w,pi,l);int b=bleedNew(pi,l,l,rf(6,9),rf(4,7),.009f);if(b>=0)B[b].minr=.2f;if(opt.bleed&&r<.02f&&opt.resist<2){xBlood=b2Min(xBlood,42.f);damage(pi,24,true);if(b>=0){B[b].life=B[b].max=14;B[b].rate=9;}}else kill(true);return true;}
	if((q.limb==L_FOREARML||q.limb==L_FOREARMR)&&r>-.05f&&l.y<-.19f&&l.y>-.29f){u8 bit=q.limb==L_FOREARML?1:2;if(!(wrists&bit)){wrists|=bit;damage(pi,3,true);int b=bleedNew(pi,l-V(.008f,0),l+V(.008f,0),rf(9,13),9,.006f);if(b>=0){B[b].f0=.2f;B[b].f1=1.1f;B[b].d0=0;B[b].d1=PI;B[b].vz0=.6f;B[b].vz1=2.2f;B[b].minr=.3f;}}return false;}
	if(q.limb==L_NECK&&arteries<5&&fabsf(l.x)<.045f+r&&l.y>-.02f&&l.y<.1f){arteries++;damage(pi,13,true);int b=bleedNew(pi,l-V(.008f,0),l+V(.008f,0),rf(8,13),alive?16:7,.006f);
		if(b>=0&&alive){B[b].f0=.3f;B[b].f1=2.6f;B[b].d0=70*PI/180;B[b].d1=110*PI/180;B[b].vz0=.8f;B[b].vz1=3.2f;B[b].minr=.3f;}return true;}
	return false;
}
// ---------------------------------------------------------------- picking
int pick(b2Vec2 p,float tol){int best=-1,bo=-1;float bd=1e9;for(int i=0;i<MAXP;i++)if(P[i].used){b2Vec2 l=lpt(i,p);float d=(l-P[i].c).Length();if(d>P[i].rad+tol+.01f)continue;if(inside(P[i].p,P[i].np,l)){if(P[i].limb>bo||bd>0){bo=P[i].limb;best=i;bd=0;}}else if(tol>0&&bd>0&&inside(P[i].p,P[i].np,l,tol)&&d<bd){bd=d;best=i;bo=-1;}}return best;}
bool hurtVital(b2Vec2 p){int i=pick(p);return i>=0&&vitalAt(i,lpt(i,p),p,0);}
// ---------------------------------------------------------------- damage tools
static void hole(int pi,b2Vec2 l,float s){limbStamp(pi,7,S_SplatSmall01+rand()%3,l,rf(0,6.28f),s,bloodCol(1.1f),B_ATOP);limbStamp(pi,1,S_StencilSmallRound,l,rf(0,6.28f),s,0xffffffff,B_ERASE);limbStamp(pi,2,S_StencilSmallRound,l,rf(0,6.28f),.9f*s,0xffffffff,B_ERASE);}
void bulletAt(b2Vec2 p,float kick,bool nail){
	int pi=pick(p);
	if(pi<0){if(nail)return;
		float d=clampf(rf(.8f,1.1f),0,2);canvasStamp(S_Concrete,p,rf(0,6.28f),d,d,col(.02f,.02f,.02f,.95f));canvasStamp(S_SoftDot,p,0,.07f,.07f,col(0,0,0,.7f));for(int i=0;i<3;i++)puff(p,V(rf(-.4f,.4f),rf(0,.7f)),rf(.2f,.45f),.03f,.16f,.42f,.4f,.38f,.4f,S_Puff01+rand()%3);return;}
	b2Vec2 l=lpt(pi,p);hole(pi,l,1);xOnBullet(pi);
	for(int i=0;i<MAXP;i++)if(P[i].used&&i!=pi&&(lpt(i,p)-P[i].c).Length()<P[i].rad+.02f&&inside(P[i].p,P[i].np,lpt(i,p),.01f))hole(i,lpt(i,p),1);   // overlapping joint area: hit both
	if(!nail)splat(S_SplatterSmallSpray01,6,p,.9f,1.1f,rf(0,6.28f));else if(chance(.6f))splat(S_SplatterSmallSpray01,6,p,.5f,.8f,rf(0,6.28f));
	int n=(int)rf(-4,3.9f);for(int i=0;i<n;i++)dropNew(p+V(rf(-.015f,.015f),0),V(rf(-.7f,.7f),rf(0,1)),-.4f,rf(.4f,2),rf(3,7),rf(.006f,.01f));
	bleedNew(pi,l,l,rf(.75f,4),rf(.8f,1.8f),.007f);P[pi].blood=clampf(P[pi].blood+.5f,0,4);
	for(int i=0;i<2;i++)puff(p,V(rf(-.5f,.5f),rf(-.2f,.6f)),rf(.15f,.3f),.03f,.16f,.45f,.02f,.02f,.6f,S_Puff01+rand()%3);puff(p,V(0,0),.12f,.5f,1.f,.45f,0,0,.8f,S_BloodSplatterHorizontal0+rand()%3);
	float a=rf(0,6.28f);P[pi].b->ApplyLinearImpulse(V(cosf(a)*kick,sinf(a)*kick),p,true);
	if(!vitalAt(pi,l,p,.006f))damage(pi,rf(1.8f,2.2f));
}
void stabAt(b2Vec2 p,float ang,float w,float dmg,bool big){
	int pi=pick(p,.01f);if(pi<0)return;b2Vec2 d=V(cosf(ang)*w,sinf(ang)*w);
	for(int i=0;i<MAXP;i++)if(P[i].used&&(i==pi||inside(P[i].p,P[i].np,lpt(i,p),.005f))){b2Vec2 a=lpt(i,p-d),b=lpt(i,p+d);limbStroke(i,7,S_KnifeBloodStroke,a,b,.07f,0,1,bloodCol(1.2f),B_ATOP);limbStroke(i,1,S_JointBreakStroke,a,b,.034f,0,1,0xffffffff,B_ERASE);limbStroke(i,2,S_JointBreakStroke,a,b,.02f,0,1,0xffffffff,B_ERASE);limbSpray(i,lpt(i,p),S_SplatterFineSpraySmall01,6,rf(.6f,.9f),rf(0,6.28f),3);}
	b2Vec2 l=lpt(pi,p);int b=bleedNew(pi,lpt(pi,p-d),lpt(pi,p+d),rf(3,9),big?4:2.6f,.006f);if(b>=0)B[b].minr=.2f;P[pi].blood+=.8f;splat(S_SplatterSmallSpray01,6,p,.5f,.9f,rf(0,6.28f));
	P[pi].b->ApplyLinearImpulse(V(rf(-.1f,.1f),-.12f),p,true);sndR(SND_Impact1,3,.6f,.1f,p.x);if(!vitalAt(pi,l,p,.012f))damage(pi,dmg);
}
static void nextU(float&u,float len,float L,float&f0,float&f1){float d=len/L;if(d>.74f)d=.74f;if(u+d>.75f)u=rf(0,.1f);f0=.12f+u;f1=f0+d;u+=d;}
template<class T>static void eachUnder(b2Vec2 a,b2Vec2 b,float tol,T fn){b2Vec2 m=.5f*(a+b);float h=.5f*(b-a).Length()+tol;for(int i=0;i<MAXP;i++)if(P[i].used){b2Vec2 l=lpt(i,m);if((l-P[i].c).Length()>P[i].rad+h)continue;b2Vec2 la=lpt(i,a),lb=lpt(i,b);if(inside(P[i].p,P[i].np,la,tol)||inside(P[i].p,P[i].np,lb,tol)||inside(P[i].p,P[i].np,l,tol))fn(i,la,lb,l);}}
float cutDepth=1; // the speed of the hand decides how deep a cut goes
void strokeCut(b2Vec2 a,b2Vec2 b,float w,float mw,float dmg,float&u){
	mw*=cutDepth;dmg*=.7f+.3f*cutDepth;float len=(b-a).Length(),f0,f1;nextU(u,len,SPRITES[S_KnifeStroke].ww,f0,f1);u32 c=bloodCol(.9f);b2Vec2 ext=len>0?(.004f/len)*(b-a):b2Vec2_zero;a-=ext;b+=ext;bool any=false;int top=pick(b,.005f);
	eachUnder(a,b,.004f,[&](int i,b2Vec2 la,b2Vec2 lb,b2Vec2 lm){any=true;
		limbStroke(i,3,S_KnifeBloodStroke,la,lb,w*1.7f,f0,f1,c,B_ATOP);limbStroke(i,1,S_KnifeStroke,la,lb,w,f0,f1,0xffffffff,B_ERASE);limbStroke(i,2,S_KnifeStroke,la,lb,mw,f0,f1,col(1,1,1,.8f),B_ERASE);limbStroke(i,4,S_KnifeBloodStroke,la,lb,w,f0,f1,col(.4f,0,0,.3f),B_ATOP);
		if(chance(.35f))limbSpray(i,lm,S_SplatterFineSpraySmall01,6,rf(.35f,.55f),rf(0,6.28f),1);
		if(chance(len*9))bleedNew(i,la,lb,rf(.8f,3.5f),rf(1,2.2f),.005f);P[i].blood=clampf(P[i].blood+len*2,0,4);xOnStroke(i,len,{b.x,b.y});if(i==top){damage(i,dmg*len);vitalAt(i,lm,.5f*(a+b),P[i].limb==L_NECK?0.f:-.04f);}});
	if(any&&chance(len*4))splat(S_SplatterFineSpraySmall01,6,b,.5f,1,rf(0,6.28f));
}
void strokeRazor(b2Vec2 a,b2Vec2 b,float&u){float len=(b-a).Length(),f0,f1;nextU(u,len,SPRITES[S_RazorStroke].ww,f0,f1);
	eachUnder(a,b,.05f,[&](int i,b2Vec2 la,b2Vec2 lb,b2Vec2 lm){limbStroke(i,3,S_RazorBloodStroke,la,lb,.17f,f0,f1,bloodCol(.5f),B_ATOP);limbStroke(i,1,S_RazorStroke,la,lb,.17f,f0,f1,0xffffffff,B_ERASE);limbStroke(i,1,S_RazorBloodStroke,la,lb,.15f,f0,f1,col(1,1,1,.16f),B_ERASE);limbStroke(i,2,S_RazorStroke,la,lb,.15f,f0,f1,col(1,1,1,.3f),B_ERASE);
		if(chance(.12f))bleedNew(i,la,lb,rf(.5f,2),2,.004f);if(chance(.3f))limbSpray(i,lm,S_SplatterFineSpraySmall01,6,rf(.6f,.9f),rf(0,6.28f),1);damage(i,len*4.5f);P[i].blood=clampf(P[i].blood+len,0,3);});}
void strokePaint(int spr,b2Vec2 a,b2Vec2 b,float w,u32 c,float&u,bool clean){
	float len=(b-a).Length(),f0,f1;nextU(u,len,SPRITES[spr].ww,f0,f1);b2Vec2 ext=len>0?(.004f/len)*(b-a):b2Vec2_zero;a-=ext;b+=ext;int top=pick(b,.0f);int mode=clean?M_CLEAN:M_ALPHA;
	eachUnder(a,b,w*.4f,[&](int i,b2Vec2 la,b2Vec2 lb,b2Vec2){limbStroke(i,7,spr,la,lb,w,f0,f1,c,B_ATOP,mode);if(clean)P[i].blood*=.95f;});
	if(top<0){V2f p=cpx(a),q=cpx(b);gList(LS_CANVAS);gStroke(spr,mode,p.x,p.y,q.x,q.y,w*ROOM_PPU,f0,f1,c,clean?B_ATOP:B_PREMUL);gList(LS_WORLD);}
	if(clean)for(int i=0;i<MAXDROP;i++)if(D[i].used&&D[i].att&&(D[i].pos-b).Length()<w*.5f){D[i].used=false;nDrops--;}
}
void stampAny(int spr,b2Vec2 p,float rot,float s,u32 c,bool clean){int t=-1;eachUnder(p,p,.06f*s,[&](int i,b2Vec2 l,b2Vec2,b2Vec2){limbStamp(i,7,spr,l,rot,s,c,B_ATOP,clean?M_CLEAN:M_ALPHA);t=i;});if(pick(p)<0)canvasStamp(spr,p,rot,s,s,c,clean?B_ATOP:B_PREMUL,clean?M_CLEAN:M_ALPHA);}
// ---------------------------------------------------------------- dismemberment
static bool cutPiece(int pi,b2Vec2 a,b2Vec2 b,float th,float force){
	if(nPieces>=MAXP-1)return false;Piece&q=P[pi];b2Vec2 A=lpt(pi,a),B2=lpt(pi,b),d=B2-A;d.Normalize();b2Vec2 n=V(-d.y,d.x);
	b2Vec2 p1[20],p2[20],r1[20],r2[20];int n1=clip(q.p,q.np,A,n,th*.5f,p1,18),n2=clip(q.p,q.np,A,-n,th*.5f,p2,18);float a1=n1>2?area(p1,n1):0,a2=n2>2?area(p2,n2):0;const float MINA=.0007f;
	if(a1<MINA&&a2<MINA){pieceDel(pi);return true;}
	int m1=clip(q.r,q.nr,A,n,th*.5f,r1,15),m2=clip(q.r,q.nr,A,-n,th*.5f,r2,15);q.cut=true;
	auto side=[&](b2Vec2 l){return b2Dot(n,l-A)>=0;};
	int other=-1;b2Vec2 vel=q.b->GetLinearVelocity();float av=q.b->GetAngularVelocity();b2Transform xf=q.b->GetTransform();
	if(a1>=MINA&&a2>=MINA){other=pieceNew();Piece&o=P[other];o.limb=q.limb;o.cut=true;o.anaes=q.anaes;o.anaesT=q.anaesT;o.blood=q.blood+2;xPieceCopy(pi,other);o.np=reduce(p2,n2,8);memcpy(o.p,p2,sizeof(b2Vec2)*o.np);o.nr=m2;memcpy(o.r,r2,sizeof(b2Vec2)*m2);
		b2BodyDef bd;bd.type=b2_dynamicBody;bd.position=xf.p;bd.angle=q.b->GetAngle();bd.angularDamping=.5f;o.b=W->CreateBody(&bd);o.b->GetUserData().pointer=other+1;o.b->SetLinearVelocity(vel);o.b->SetAngularVelocity(av);setShape(o);}
	else if(a1<MINA){memcpy(p1,p2,sizeof p1);n1=n2;memcpy(r1,r2,sizeof r1);m1=m2;n=-n;}   // only the second half survives
	for(int k=0;k<MAXLINK;k++)if(K[k].used&&(K[k].a==pi||K[k].b==pi)){Link&l=K[k];bool isA=l.a==pi;b2Vec2 lp=isA?l.la:l.lb;if(side(lp)){l.ageT=-1;continue;}   // stays, rebuilt below
		if(other<0){linkDel(k);continue;}if(l.j){W->DestroyJoint(l.j);l.j=0;}if(isA)l.a=other;else l.b=other;l.ageT=-1;}
	q.np=reduce(p1,n1,8);memcpy(q.p,p1,sizeof(b2Vec2)*q.np);q.nr=m1;memcpy(q.r,r1,sizeof(b2Vec2)*m1);q.blood+=2;setShape(q);q.b->SetLinearVelocity(vel);q.b->SetAngularVelocity(av);
	for(int k=0;k<MAXLINK;k++)if(K[k].used&&K[k].ageT<0){K[k].ageT=0;linkBuild(K[k]);}
	for(int i=0;i<MAXDROP;i++)if(D[i].used&&D[i].att&&D[i].piece==pi&&!side(D[i].loc)){if(other<0){D[i].att=false;D[i].piece=-1;}else D[i].piece=other;}
	for(int i=0;i<MAXBLEED;i++)if(B[i].used&&B[i].piece==pi&&!side(.5f*(B[i].a+B[i].b))){if(other<0)B[i].used=false;else B[i].piece=other;}
	// wet edge on every layer, skin pulled back a little
	float t0=1e9,t1=-1e9;for(int i=0;i<2;i++){Piece&z=P[i?other:pi];if(i&&other<0)break;for(int j=0;j<z.np;j++){if(fabsf(b2Dot(n,z.p[j]-A))<th*.5f+.003f){float t=b2Dot(d,z.p[j]-A);t0=b2Min(t0,t);t1=b2Max(t1,t);}}}
	if(t1>t0){b2Vec2 s=A+(t0-.02f)*d,e=A+(t1+.02f)*d;limbStroke(pi,7,S_KnifeBloodStroke,s,e,.13f,.02f,.98f,bloodCol(1.1f),B_ATOP);limbStroke(pi,3,S_SwordStroke,s,e,.07f,.02f,.98f,bloodCol(1),B_ATOP);limbStroke(pi,1,S_JointBreakStroke,s,e,.04f+th,.02f,.98f,0xffffffff,B_ERASE);limbStroke(pi,2,S_JointBreakStroke,s,e,.014f+th,.02f,.98f,0xffffffff,B_ERASE);
		for(int i=0;i<3;i++)limbSpray(pi,A+rf(t0,t1)*d,S_SplatterFineSpraySmall01,6,rf(.7f,1.1f),rf(0,6.28f),3);
		int b1=bleedNew(pi,A+t0*d+(th+.006f)*n,A+t1*d+(th+.006f)*n,rf(4,9),rf(6,10),.008f);if(b1>=0)B[b1].minr=.15f;if(q.limb==L_NECK||q.limb==L_HEAD){int b3=bleedNew(side(V(0,q.limb==L_NECK?0.f:-.04f))?pi:other>=0?other:pi,A+.45f*(t0+t1)*d,A+.55f*(t0+t1)*d,rf(5,8),16,.007f);if(b3>=0){B[b3].f0=.6f;B[b3].f1=2.9f;B[b3].d0=65*PI/180;B[b3].d1=115*PI/180;B[b3].vz0=.6f;B[b3].vz1=2.6f;B[b3].minr=.2f;}}if(other>=0){int b2=bleedNew(other,A+t0*d-(th+.006f)*n,A+t1*d-(th+.006f)*n,rf(4,9),rf(5,9),.008f);if(b2>=0)B[b2].minr=.15f;}}
	b2Vec2 wn=b2Mul(xf.q,n),wd=b2Mul(xf.q,d);b2Vec2 c=b2Mul(xf,A+.5f*(t0+t1)*d);q.b->ApplyLinearImpulse(q.b->GetMass()*force*(.35f*wn+.4f*wd),c,true);if(other>=0)P[other].b->ApplyLinearImpulse(P[other].b->GetMass()*force*(-.35f*wn+.4f*wd),c,true);
	statCuts++;return true;
}
int cutLine(b2Vec2 a,b2Vec2 b,float th,float force,bool shallowOk){
	int res=0;bool ex[MAXP];for(int i=0;i<MAXP;i++)ex[i]=P[i].used;float dir=atan2f(b.y-a.y,b.x-a.x);bool neck=false;
	for(int i=0;i<MAXP;i++)if(ex[i]){
		Piece&q=P[i];b2Vec2 A=lpt(i,a),B2=lpt(i,b),d=B2-A;float t0=-1e9,t1=1e9;bool hit=true;
		for(int k=0;k<q.np&&hit;k++){b2Vec2 e=q.p[(k+1)%q.np]-q.p[k],n=V(e.y,-e.x);float den=b2Dot(n,d),num=b2Dot(n,q.p[k]-A);if(fabsf(den)<1e-9f){if(num<0)hit=false;}else{float t=num/den;if(den>0)t1=b2Min(t1,t);else t0=b2Max(t0,t);}}
		if(!hit||t1-t0<1e-4f)continue;float o0=b2Max(t0,0.f),o1=b2Min(t1,1.f);if(o1<=o0)continue;
		float cov=(o1-o0)/(t1-t0);b2Vec2 wc=a+.5f*(o0+o1)*(b-a);int limb=q.limb;bool conn=q.conn;
		if(cov>=.7f){b2Vec2 lc=lpt(i,wc);bool vit2=conn&&alive&&((limb==L_HEAD&&capD(lc,BRAIN,.03f*headK(),0)<.05f*headK())||(limb==L_CHEST&&capD(lc,HEART,.06f,.03f)<.05f));float w=(t1-t0)*(b-a).Length();
			damage(i,LIMBS[limb].brk*(q.cut?.65f:1)+5);if(cutPiece(i,a,b,th,force)){res++;xOnSever(limb,{wc.x,wc.y});if(limb==L_NECK)neck=true;
				for(int k=0;k<2;k++)splat(S_SplatterDirSprayMed01,4,wc,.8f,1.05f,dir+rf(-.35f,.35f)+(chance(.3f)?PI:0));splat(S_SplatterSmallSpray01,6,wc,.9f,1.2f,rf(0,6.28f));int n=2+(int)(w*12);for(int k=0;k<n;k++){b2Vec2 v=V(cosf(dir)*rf(.2f,2)+rf(-.5f,.5f),sinf(dir)*rf(.2f,2)+rf(-.2f,.9f));dropNew(a+rf(o0,o1)*(b-a),v,-.4f,rf(.3f,2),rf(3,7),rf(.007f,.01f));}
				for(int k=0;k<3;k++)puff(a+rf(o0,o1)*(b-a),V(cosf(dir)*rf(0,.8f),sinf(dir)*rf(0,.8f)),rf(.2f,.4f),.05f,.26f,.42f,0,0,.5f,S_Puff01+rand()%3);if(vit2)kill(true);}}
		else if(shallowOk){float u=0;b2Vec2 s=a+o0*(b-a),e=a+o1*(b-a);for(int k=0;k<4;k++)strokeCut(s+(k/4.f)*(e-s),s+((k+1)/4.f)*(e-s),.05f,.035f,14,u);q.b->ApplyLinearImpulse(.1f*q.b->GetMass()*force*V(cosf(dir),sinf(dir)),wc,true);}
	}
	if(neck)kill();if(res)connectivity();return res;
}
static void tear(int k){
	Link l=K[k];int a=l.a,b=l.b;b2Vec2 w=wpt(a,l.la);bool conn=P[a].conn||P[b].conn;int la=P[a].limb,lb=P[b].limb;linkDel(k);
	for(int e=0;e<2;e++){int pi=e?b:a,ot=e?la:lb;for(int i=0;i<NBREAK;i++)if(BREAKS[i].limb==P[pi].limb&&BREAKS[i].other==ot){const BreakDef&d=BREAKS[i];
		for(int s=0;s<d.n-1;s++){HKs hk=HK(P[pi].limb);b2Vec2 p=hk*V(d.p[s].x,d.p[s].y),q=hk*V(d.p[s+1].x,d.p[s+1].y),x=q-p;x.Normalize();p-=.012f*x;q+=.012f*x;float r=.5f*hk.x*(d.p[s].r+d.p[s+1].r);
			limbStroke(pi,7,S_KnifeBloodStroke,p,q,r*3.4f,.1f,.9f,bloodCol(1.1f),B_ATOP);limbStroke(pi,1,S_JointBreakStroke,p,q,r*2.1f,.05f,.95f,0xffffffff,B_ERASE);limbStroke(pi,2,S_JointBreakStroke,p,q,r*1.05f,.05f,.95f,0xffffffff,B_ERASE);}
		HKs hk=HK(P[pi].limb);limbSpray(pi,hk*V(d.p[d.n/2].x,d.p[d.n/2].y),S_SplatterSmallSpray01,6,rf(.8f,1),rf(0,6.28f),7);int bl=bleedNew(pi,hk*V(d.p[0].x,d.p[0].y),hk*V(d.p[d.n-1].x,d.p[d.n-1].y),d.dur,rf(6,10),.009f);if(bl>=0)B[bl].minr=.1f;}P[pi].blood+=2.5f;P[pi].cut=true;}
	splat(S_SplatterMedSpray05,2,w,.9f,1.1f,rf(0,6.28f));for(int i=0;i<3;i++)splat(S_SplatterSmallSpray01,6,w+V(rf(-.12f,.12f),rf(-.12f,.12f)),.9f,1.1f,rf(0,6.28f));for(int i=0;i<6;i++)dropNew(w,V(rf(-1.2f,1.2f),rf(-.3f,1.6f)),-.4f,rf(.4f,2.2f),rf(3,7),rf(.008f,.01f));
	for(int i=0;i<4;i++)puff(w,V(rf(-.6f,.6f),rf(-.5f,.6f)),rf(.25f,.45f),.06f,.3f,.42f,0,0,.55f,S_Puff01+rand()%3);
	xOnTorn(a,f2(l.la),b,f2(l.lb));sndR(SND_Break1,3,1,.05f,w.x);sndR(SND_Bone1,4,1,.1f,w.x);statTorn++;stats.torn++;if(conn)damage(a,b2Max(LIMBS[la].brk,LIMBS[lb].brk)*1.6f,true);connectivity();
}
// ---------------------------------------------------------------- contacts
struct Hit{s8 pc;b2Vec2 p,n;float v;};static Hit hits[24];static int nHits;
struct Listen:b2ContactListener{void BeginContact(b2Contact*c)override{
	b2Body*a=c->GetFixtureA()->GetBody(),*b=c->GetFixtureB()->GetBody();if(nHits>=24)return;if(a==floorB)a=ground;if(b==floorB)b=ground;b2Body*l=a==ground?b:a;int pc=(int)l->GetUserData().pointer-1;if(a!=ground&&b!=ground&&a->GetType()!=b2_dynamicBody)l=b,pc=(int)l->GetUserData().pointer-1;if(pc<0)return;b2WorldManifold m;c->GetWorldManifold(&m);b2Vec2 p=m.points[0];b2Vec2 v=l->GetLinearVelocityFromWorldPoint(p);float vn=fabsf(b2Dot(v,m.normal));hits[nHits++]={(s8)pc,p,a==ground?m.normal:-m.normal,vn};}};
static Listen listener;
// ---------------------------------------------------------------- reset
void worldReset(bool room){
	if(W)delete W;W=new b2World(V(0,-9.81f));W->SetContactListener(&listener);W->SetGravity(V(0,-9.81f*xGrav));floorB=0;W->SetAllowSleeping(true);memset(P,0,sizeof P);memset(K,0,sizeof K);memset(D,0,sizeof D);memset(B,0,sizeof B);memset(C,0,sizeof C);memset(F,0,sizeof F);memset(SP,0,sizeof SP);nPieces=nLinks=nDrops=0;arteries=0;
	for(int i=0;i<NLIMB;i++){LB[i]=LIMBS0()[i];HKs k=HK(i);LimbDef&L=LB[i];float pp=BODY_PPU*(i==L_HEAD?HEAD_TS:1);LPPU[i]=pp/k.y;LPPX[i]=pp/k.x;L.density/=k.x*k.y;L.bx*=k.x;L.by*=k.y;for(int j=0;j<L.n;j++){L.p[j].x*=k.x;L.p[j].y*=k.y;}}
	b2BodyDef gd;ground=W->CreateBody(&gd);auto box=[&](float cx,float cy,float hx,float hy){b2PolygonShape s;s.SetAsBox(hx,hy,V(cx,cy),0);b2FixtureDef f;f.shape=&s;f.friction=.6f;f.filter.categoryBits=1;f.filter.maskBits=2;ground->CreateFixture(&f);};
	pitQ=false;floorBuild();box(0,HH-WALL+1,6,1);box(-HW+WALL-1,0,1,6);box(HW-WALL+1,0,1,6);for(int e=0;e<2;e++){b2BodyDef wd;wd.type=b2_kinematicBody;wd.position=V((e?1:-1)*(HW-WALL+1.01f),0);wallB[e]=W->CreateBody(&wd);b2PolygonShape s;s.SetAsBox(1,6);b2FixtureDef f;f.shape=&s;f.friction=.6f;f.filter.categoryBits=1;f.filter.maskBits=2;wallB[e]->CreateFixture(&f);}
	for(int i=0;i<NLIMB;i++){const LimbDef&L=LIMBS[i];int k=pieceNew();Piece&q=P[k];q.limb=i;q.conn=true;q.np=L.n;for(int j=0;j<L.n;j++)q.p[j]=V(L.p[j].x,L.p[j].y);
		float x1=L.bx+L.aw/LPPX[i],y1=L.by+L.ah/LPPU[i];q.nr=4;q.r[0]=V(L.bx,L.by);q.r[1]=V(x1,L.by);q.r[2]=V(x1,y1);q.r[3]=V(L.bx,y1);
		b2BodyDef bd;bd.type=b2_dynamicBody;bd.position=V(L.x,L.y);bd.angle=L.rot;bd.angularDamping=.5f;q.b=W->CreateBody(&bd);q.b->GetUserData().pointer=k+1;setShape(q);}
	for(int i=0;i<NJOINT;i++){const JointDef&J=JOINTS[i];int k=linkNew(LK_LIMB,J.child,HK(J.child)*V(J.ax,J.ay),J.parent,HK(J.parent)*V(J.bx,J.by));K[k].def=i;linkBuild(K[k]);}
	// vital multiplier falls off with distance from the head along the skeleton
	float dist[NLIMB];for(int i=0;i<NLIMB;i++)dist[i]=-1;dist[L_HEAD]=0;float mx=0;for(int it=0;it<NLIMB;it++)for(int i=0;i<NJOINT;i++){const JointDef&J=JOINTS[i];int c=J.child,p=J.parent;if(dist[c]>=0&&dist[p]<0)dist[p]=dist[c]+hypotf(J.bx,J.by);else if(dist[p]>=0&&dist[c]<0)dist[c]=dist[p]+hypotf(J.bx,J.by);}
	for(int i=0;i<NLIMB;i++)if(dist[i]>mx)mx=dist[i];for(int i=0;i<NLIMB;i++)vit[i]=.35f+(1-dist[i]/mx)*.65f;
	static const float RP[2][5]={{-1.f,HH-WALL,-.7849f,.3703f,(float)L_FOREARMR},{1.f,HH-WALL,.7862f,.3761f,(float)L_FOREARML}};
	for(int i=0;i<2;i++){b2Vec2 w=V(RP[i][0],RP[i][1]),c=V(RP[i][2],RP[i][3]);int a=(int)RP[i][4],k;
		if(opt.pose>=1)break;
		// start already hanging: swing the whole arm about the shoulder until it points at its anchor
		static const int ARM[2][3]={{L_BICEPR,L_FOREARMR,L_HANDR},{L_BICEPL,L_FOREARML,L_HANDL}};const LimbDef&pv=LIMBS[ARM[i][0]];b2Vec2 piv=V(pv.x,pv.y),lc=lpt(a,c);float d=atan2f(w.y-piv.y,w.x-piv.x)-atan2f(c.y-piv.y,c.x-piv.x);if(d>PI)d-=2*PI;if(d<-PI)d+=2*PI;b2Rot R(d);
		for(int j=0;j<3;j++){b2Body*q=P[ARM[i][j]].b;q->SetTransform(piv+b2Mul(R,q->GetPosition()-piv),q->GetAngle()+d);}
		b2Vec2 e=wpt(a,lc);k=linkNew(LK_ROPE,a,lc,-1,w);K[k].len=(w-e).Length()+.004f;linkBuild(K[k]);for(int j=0;j<12;j++)K[k].v[j]=K[k].pv[j]=w+(j/11.f)*(e-w);}
	health=lowest=100;alive=true;everHurt=false;stressv=0;bpm=70;nHits=0;wrists=0;for(int i=0;i<MAXP;i++)if(P[i].used)X_REST[P[i].limb]=LIMBS[P[i].limb].y+P[i].c.y;if(opt.pose>=1){float dy=X_FL+1.119f;for(int i=0;i<MAXP;i++)if(P[i].used)P[i].b->SetTransform(P[i].b->GetPosition()+V(0,dy),P[i].b->GetAngle());}xReset();gfxResetSurfaces(true,room);
}
b2Vec2 focusPoint(){b2Vec2 s(0,0);float m=0;for(int i=0;i<MAXP;i++)if(P[i].used&&(P[i].limb==L_CHEST||P[i].limb==L_HEAD||P[i].limb==L_ABDOMEN)){float w=P[i].b->GetMass();s+=w*P[i].b->GetWorldCenter();m+=w;}return m>0?(1/m)*s:V(0,0);}
// ---------------------------------------------------------------- step
static void ropeSim(Link&k,float dt){
	const int N=12;b2Vec2 a=k.type==LK_ROPE?wpt(k.b,k.lb):b2Vec2_zero,b=wpt(k.a,k.la);float seg=k.len/(N-1);
	for(int i=1;i<N-1;i++){b2Vec2 v=.985f*(k.v[i]-k.pv[i]);k.pv[i]=k.v[i];k.v[i]+=v+V(0,-9.81f*xGrav*dt*dt);}
	for(int it=0;it<3;it++){k.v[0]=a;k.v[N-1]=b;for(int i=0;i<N-1;i++){b2Vec2 d=k.v[i+1]-k.v[i];float l=d.Length();if(l>seg&&l>1e-5f){b2Vec2 c=(.5f*(l-seg)/l)*d;if(i)k.v[i]+=(i==N-2?2.f:1.f)*c;if(i<N-2)k.v[i+1]-=(i==0?2.f:1.f)*c;}}}
	k.v[0]=a;k.v[N-1]=b;float fl=-HH+FLOORH+.012f;for(int i=1;i<N-1;i++)if(k.v[i].y<fl)k.v[i].y=fl;
}
static void dropDraw(Drop&d){ // trail between the last drawn point and the current one
	if(d.kind==DK_TEAR){d.prev=d.piece>=0?d.loc:d.pos;return;}
	if(d.kind==DK_ACID&&d.piece>=0){F2 a={d.prev.x,d.prev.y},b={d.loc.x,d.loc.y};segL(d.piece,3,a,b,.045f,0x6a6a10,.30f);cutL(d.piece,1,a,b,.024f,.9f);cutL(d.piece,2,a,b,.018f,.4f);segL(d.piece,4,a,b,.02f,0x6a7a20,.25f);if(chance(.3f)){b2Vec2 w=wpt(d.piece,d.loc);puff(w,V(rf(-.05f,.05f),rf(.15f,.4f)),rf(.3f,.5f),.03f,.11f,.72f,.80f,.45f,.28f,S_Puff01+rand()%3);}damage(d.piece,.22f);d.prev=d.loc;return;}
	if(d.piece>=0){b2Vec2 l=d.loc;V2f a=apx(P[d.piece].limb,d.prev),b=apx(P[d.piece].limb,l);for(int i=0;i<3;i++){gList(LS_SKIN+i);gScissor(P[d.piece].limb);gLine(a.x,a.y,b.x,b.y,d.lw*LPPU[P[d.piece].limb]*1.5f,d.c,B_ATOP);}gList(LS_WORLD);d.prev=l;}
	else if(skyAt(d.pos.y))d.prev=d.pos;else{V2f a=cpx(d.prev),b=cpx(d.pos);gList(LS_CANVAS);gLine(a.x,a.y,b.x,b.y,d.lw*ROOM_PPU*1.6f,d.c);gList(LS_WORLD);d.prev=d.pos;}
}
static void dropAttach(Drop&d,int pc){d.att=true;d.piece=pc;if(pc>=0)d.loc=lpt(pc,d.pos);d.prev=pc>=0?d.loc:d.pos;d.vel.x*=.3f;}
static void drops(float dt){
	static int fr;fr++;const float g=-9.81f*xGrav;float fl=-HH+FLOORH;
	for(int i=0;i<MAXDROP;i++)if(D[i].used){Drop&d=D[i];
		d.vel.y+=g*dt;
		if(!d.att){
			float f=1-d.air*dt;d.vel*=f;d.pos+=dt*d.vel;d.z+=d.vz*dt;d.life-=dt;
			bool hit=false;if(d.pos.y<fl){d.pos.y=fl-.004f;hit=true;sndR(SND_Dull1,3,.0f);}if(d.pos.x<-HW+WALL||d.pos.x>HW-WALL)hit=true;if(d.z>=0){if(opt.room==6||(opt.room==5&&d.pos.y>-.45f)){if(d.z>1.5f){d.used=false;nDrops--;continue;}}else hit=true;}
			if(hit){if(d.pos.y<fl+.01f)xOnLand({d.pos.x,fl},d.liq,d.kind);dropAttach(d,-1);float s=d.kind?.8f:rf(.5f,1);if(d.kind==DK_TEAR){d.used=false;nDrops--;continue;}canvasStamp(S_SplatSmall01+rand()%3,d.pos,rf(0,6.28f),s*.6f,s*.6f,d.c);}
			else if((fr+i)%3==0&&d.life<1.9f){int pc=pick(d.pos);if(pc>=0)dropAttach(d,pc);}
			if(d.pos.y<-HH||d.life<-2){D[i].used=false;nDrops--;continue;}
		}else{
			if(xGrav<.5f){d.liq-=dt*2;d.vel*=.9f;}float k=d.fr*d.afm*dt;d.vel*=1/(1+k);if(d.afm<1)d.afm+=dt;d.liq-=dt;
			if(d.piece>=0){Piece&q=P[d.piece];b2Vec2 w=b2Mul(q.b->GetTransform(),d.loc)+dt*d.vel;d.loc=lpt(d.piece,w);d.pos=w;
				if((d.loc-d.prev).LengthSquared()>.0006f||d.liq<=0)dropDraw(d);
				if((fr+i)%2==0&&!inside(q.p,q.np,d.loc,.004f)){dropDraw(d);int o=pick(w);if(o>=0)dropAttach(d,o);else{d.vel=q.b->GetLinearVelocityFromWorldPoint(w);d.vel.x+=rf(-.05f,.05f);d.att=false;d.piece=-1;d.z=-.5f;d.vz=rf(.05f,.5f);d.life=1.8f;}}}
			else{d.pos+=dt*d.vel;if((d.pos-d.prev).LengthSquared()>.0006f||d.liq<=0)dropDraw(d);if(d.pos.y<-HH)d.liq=0;else if(d.pos.y<fl&&d.prev.y>=fl)xOnLand({d.pos.x,fl},d.liq,d.kind);}
			if(d.liq<=0){if(d.kind&&d.kind<5){if(d.piece>=0)limbStamp(d.piece,1,S_BrainMatter01+d.kind-1,d.loc,0,.6f,0xffffffff,B_PREMUL,M_TEX);else canvasStamp(S_BrainMatter01+d.kind-1,d.pos,0,.6f,.6f,0xffffffff,B_PREMUL,M_TEX);}d.used=false;nDrops--;}
		}}
}
static void bleeders(float dt){for(int i=0;i<MAXBLEED;i++)if(B[i].used){Bleeder&b=B[i];float k=b.life/b.max,r=b.rate*(b.minr+(1-b.minr)*k);b.acc+=r*dt;
	if(xGrav<.5f&&b.acc>=1)xBleedPush(b.piece,f2(wpt(b.piece,.5f*(b.a+b.b))),{0,0});while(b.acc>=1){b.acc-=rf(.7f,1.3f);float t=rf(0,1);b2Vec2 l=b.a+t*(b.b-b.a),w=wpt(b.piece,l);
		if(b.f1>0){float a=rf(b.d0,b.d1),f=rf(b.f0,b.f1)*(.3f+.7f*k)*(.65f+.35f*sinf(timeNow*9));b2Vec2 v=b2Mul(P[b.piece].b->GetTransform().q,V(cosf(a)*f,sinf(a)*f));dropNew(w,v,-.4f,rf(b.vz0,b.vz1)*(xGrav<.5f?.15f:1),rf(1.75f,6),b.lw);xBleedPush(b.piece,f2(w),f2(v));}
		else{dropNew(w,b2Vec2_zero,-.4f,.02f,rf(2,6),b.lw);for(int j=MAXDROP-1;j>=0;j--)if(D[j].used&&!D[j].att&&D[j].pos==w&&D[j].vel.LengthSquared()==0){dropAttach(D[j],b.piece);D[j].loc=D[j].prev=l;break;}}}
	b.life-=dt;if(b.life<=0)b.used=false;}}
void worldStep(float dt){
	timeNow+=dt;nHits=0;W->Step(dt,physIt,physIt>6?4:3);for(int e=0;e<2;e++)wallB[e]->SetLinearVelocity(b2Vec2_zero);
	// joint damage: anchors pulled apart tear the limb off
	const float md=.03f,md2=md*md;int torn=-1;float inv=1/dt;
	for(int i=0;i<MAXLINK;i++)if(K[i].used){Link&k=K[i];
		if(k.type==LK_LIMB){b2Vec2 d=wpt(k.a,k.la)-wpt(k.b,k.lb);float s=d.LengthSquared(),f=k.j->GetReactionForce(inv).Length(),lim=JOINTS[k.def].brk*.42f;float q=0;if(s>md2)q+=(s/md2-1);if(f>lim)q+=(f/lim-1)*6;if(q>0){k.str-=q*dt;if(alive)stressv=clampf(stressv+dt*q*.3f,0,1);if(k.str<=0&&torn<0)torn=i;}else if(k.str<1)k.str+=dt*.25f;}
		else if(k.type==LK_ROPE)ropeSim(k,dt);
		else if(k.type==LK_STAPLE){if(k.j->GetReactionForce(inv).Length()>(k.group==77?620:260)){b2Vec2 w=wpt(k.a,k.la);bool sewn=k.group==77;linkDel(i);if(sewn)connectivity();else casing(S_Staple,w);snd(SND_Staple1,1,.1f,w.x);}}
	}
	if(torn>=0)tear(torn);
	float lastV=0;for(int i=0;i<nHits;i++){Hit&h=hits[i];if(h.v>1.2f&&h.v>lastV){lastV=h.v;}Piece&q=P[h.pc];if(!q.used)continue;
		if(q.blood>.2f&&h.v>.25f){float s=clampf(.3f+h.v*.12f,.3f,.9f)*1.2f;splat(S_SplatterSmallSpray01,6,h.p,s*.8f,s*1.1f,rf(0,6.28f));if(h.v>3.5f)splat(S_SplatterDirSprayMed01,4,h.p,.5f,.8f,atan2f(h.n.y,h.n.x)+rf(-.2f,.2f));q.blood-=.12f;}
		if(h.v>6&&alive&&q.conn)damage(h.pc,(h.v-5)*.5f);}
	static float thud;thud-=dt;if(lastV>1.2f&&thud<=0&&nHits){sndR(SND_Thud1,3,clampf(lastV/7,.12f,1),.1f,hits[0].p.x);thud=.05f;}
	xStep(dt);drops(dt);bleeders(dt);
	for(int i=0;i<MAXCASE;i++)if(C[i].used){Casing&c=C[i];c.v.y-=9.81f*xGrav*dt;c.p+=dt*c.v;c.a+=c.w*dt;float fl=-HH+FLOORH+.015f;if(c.p.y<fl){c.p.y=fl;if(!c.snd){c.snd=true;if(c.spr==S_ShellCasingsShotgun)snd(SND_ShellSG,.8f,.2f,c.p.x);else if(c.spr==S_Staple)sndR(SND_Staple1,2,.6f,.1f,c.p.x);else sndR(SND_Shell1,3,.7f,.2f,c.p.x);}c.v.y=-c.v.y*.4f;c.v.x*=.6f;c.w*=.5f;if(fabsf(c.v.y)<.3f){c.v=b2Vec2_zero;c.w=0;}}c.life-=dt;if(c.life<=0)c.used=false;}
	for(int i=0;i<MAXPUFF;i++)if(F[i].used){Puff&f=F[i];f.v.y+=f.grav*dt;f.v*=1-2.5f*dt;f.p+=dt*f.v;f.a+=f.w*dt;f.life-=dt;if(f.life<=0)f.used=false;}
	for(int i=0;i<MAXP;i++)if(P[i].used){if(P[i].anaesT>0)P[i].anaesT-=dt;if(P[i].drug>0)P[i].drug-=6*dt;}
	stressv=clampf(stressv-dt*.06f,0,1);float tb=alive?62+stressv*95+(1-health/100)*25:0;bpm+=(tb-bpm)*dt*1.5f;
}
// ---------------------------------------------------------------- draw
static const float SPRROPE=.04f;
void worldDraw(){
	gList(LS_WORLD,0);{V2f p[4]={{-HW,-HH},{HW,-HH},{HW,HH},{-HW,HH}};gQuad(TX_CANVAS,M_TEX,B_REPLACE,p,0,0,1,384/512.f,0xffffffff);}
	for(int i=0;i<MAXDROP;i++)if(D[i].used&&D[i].att&&D[i].piece<0){Drop&d=D[i];if(d.kind&&d.kind<5)gSprite(S_BrainMatter01+d.kind-1,d.pos.x,d.pos.y,0,.6f,.6f,0xffffffff);else gSprite(S_Droplet,d.pos.x,d.pos.y,-PI/2,d.sc,d.sc*.65f,d.c);}
	static u32 tint[MAXP];static V2f wv[MAXP][16],uv[MAXP][16];static s8 ord[MAXP];int n=0;
	for(int l=0;l<NLIMB;l++)for(int i=0;i<MAXP;i++)if(P[i].used&&P[i].limb==l&&!xHidden(i))ord[n++]=i;
	for(int k=0;k<n;k++){Piece&q=P[ord[k]];u32 tc;tint[k]=xTinted(ord[k],tc)?rgbA(tc,1):0xffffffff;const b2Transform&x=q.b->GetTransform();for(int j=0;j<q.nr;j++){b2Vec2 w=xFlat(ord[k])?bv(xSquash(ord[k],f2(q.r[j]))):q.r[j];w=b2Mul(x,w);wv[k][j]={w.x,w.y};V2f a=apx(q.limb,q.r[j]);uv[k][j]={a.x/BODY_TEX,a.y/BODY_TEX};}}
	auto pass=[&](int tex,float ox,float oy,u32 c){for(int k=0;k<n;k++){int m=P[ord[k]].nr;if(m<3)continue;Vtx*v=gAlloc(tex,M_TEX,B_PREMUL,(m-2)*3);for(int j=1;j<m-1;j++){int t[3]={0,j,j+1};for(int z=0;z<3;z++){*v++={wv[k][t[z]].x+ox,wv[k][t[z]].y+oy,uv[k][t[z]].x,uv[k][t[z]].y,c==0xffffffff?tint[k]:c};}}}};
	pass(TX_SKIN,.018f,-.03f,col(0,0,0,.38f));
	gList(LS_WORLD,1);
	for(int i=0;i<MAXSPIKE;i++)if(SP[i].used){const Spike&s=SP[i];float o=(1-s.t)*.3f;b2Vec2 a=s.p-o*V(cosf(s.ang),sinf(s.ang));gSprite(S_Spike,a.x+.012f,a.y-.022f,s.ang,SPKS,.75f,col(0,0,0,.35f));gSprite(S_Spike,a.x,a.y,s.ang,SPKS,.75f,0xffffffff);}
	xDrawBack();pass(TX_BONE,0,0,0xffffffff);pass(TX_MUSCLE,0,0,0xffffffff);pass(TX_SKIN,0,0,0xffffffff);xDrawFront();
	for(int i=0;i<MAXSPIKE;i++)if(SP[i].used&&SP[i].f0>0){const Spike&s=SP[i];float o=(1-s.t)*.3f;b2Vec2 a=s.p-o*V(cosf(s.ang),sinf(s.ang));gSpriteClip(S_Spike,a.x,a.y,s.ang,SPKS,.75f,0xffffffff,0,s.f0);}
	for(int i=0;i<MAXLINK;i++)if(K[i].used){Link&k=K[i];
		if(k.type==LK_NAIL&&k.def==4)continue;else if(k.type==LK_NAIL){b2Vec2 w=wpt(k.a,k.la);if(k.def>=3)gSprite(S_Bolt,w.x,w.y,k.ang,1,1,0xffffffff);else gSprite(S_Nail01+k.def,w.x,w.y,0,.8f,.8f,0xffffffff);}
		else if(k.type==LK_STAPLE&&k.group==77&&k.def==9)continue;else if(k.type==LK_STAPLE&&k.group==77){b2Vec2 a=wpt(k.a,k.la),b=wpt(k.b,k.lb);gLine(a.x,a.y,b.x,b.y,.008f,col(.1f,.06f,.1f,.95f));}
		else if(k.type==LK_STAPLE){b2Vec2 w=wpt(k.a,k.la);gSprite(S_Staple,w.x,w.y,P[k.a].b->GetAngle()+k.ang,.7f,.8f,0xffffffff);}
		else if(k.type==LK_ROPE){const float L=SPRITES[S_RopeMiddle].ww*(SPRROPE/SPRITES[S_RopeMiddle].wh);b2Vec2 pr(0,0);float u=0;const SpriteDef&s=SPRITES[S_RopeMiddle];
			b2Vec2 nl[12];for(int j=0;j<12;j++){b2Vec2 d=k.v[j<11?j+1:11]-k.v[j?j-1:0];float q=d.Length();if(q>1e-5f)d*=1/q;else d=V(1,0);nl[j]=SPRROPE*.5f*V(-d.y,d.x);}
			float u0=s.x/512.f,uw=s.w/512.f,v0=s.y/512.f,v1=(s.y+s.h)/512.f;
			for(int j=0;j<11;j++){b2Vec2 a=k.v[j],b=k.v[j+1];float l=(b-a).Length()/L;int parts=1+(int)(l*.99f);for(int h=0;h<parts;h++){float f0=h/(float)parts,f1=(h+1)/(float)parts;b2Vec2 p=a+f0*(b-a),q=a+f1*(b-a),na=nl[j]+f0*(nl[j+1]-nl[j]),nb=nl[j]+f1*(nl[j+1]-nl[j]);float du=l/parts;if(u+du>1.001f)u=0;V2f c[4]={{p.x-na.x,p.y-na.y},{q.x-nb.x,q.y-nb.y},{q.x+nb.x,q.y+nb.y},{p.x+na.x,p.y+na.y}};gQuad(TX_TOOLS,M_TEX,B_PREMUL,c,u0+uw*u,v0,u0+uw*(u+du),v1,0xffffffff);u+=du;}}
			for(int e=0;e<2;e++){b2Vec2 c=k.v[e?11:0],d=k.v[e?10:1]-c;gSprite(S_RopeStart,c.x,c.y,atan2f(d.y,d.x),SPRROPE/s.wh*1.15f,SPRROPE/s.wh*1.15f,0xffffffff);}}}
	for(int i=0;i<MAXDROP;i++)if(D[i].used&&!(D[i].att&&D[i].piece<0)){Drop&d=D[i];if(d.kind&&d.kind<5)gSprite(S_BrainMatter01+d.kind-1,d.pos.x,d.pos.y,d.ang,.6f,.6f,0xffffffff);else{float a=-PI/2,st=1;if(!d.att){a=atan2f(d.vel.y,d.vel.x);st=clampf(.8f+d.vel.Length()*.25f,.8f,1.8f);}gSprite(S_Droplet,d.pos.x,d.pos.y,a,d.sc*st,d.sc*.65f,d.c);}}
	for(int i=0;i<MAXCASE;i++)if(C[i].used)gSprite(C[i].spr,C[i].p.x,C[i].p.y,C[i].a,1,1,grey(1,clampf(C[i].life*2,0,1)));
	for(int i=0;i<MAXPUFF;i++)if(F[i].used){Puff&f=F[i];float t=1-f.life/f.max,s=f.s0+(f.s1-f.s0)*t;if(f.spr>=S_Puff01&&f.spr<=S_Puff03)s/=SPRITES[f.spr].ww;u32 c=col(f.r,f.g,f.b,f.al*(1-t));if(f.add)c=(c&0xffffff)|((c>>24)/5)<<24;gSprite(f.spr,f.p.x,f.p.y,f.a,s,s,c);}
}

#include "xplat_3ds.inl"
