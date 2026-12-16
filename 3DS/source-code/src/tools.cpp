#include "game.h"
#include "data.h"
int tool=T_HAND,colIdx=0;bool IT=true;
const float PCOL[10][3]={{1,.79f,0},{.85f,.08f,.06f},{.1f,.55f,.95f},{.15f,.75f,.25f},{.6f,.2f,.8f},{.95f,.95f,.95f},{.06f,.06f,.07f},{.95f,.45f,.65f},{.43f,.02f,.02f},{.8f,.85f,.9f}};
static const int TSPR[T_COUNT]={S_Hand,S_RopeMiddle,S_Pistol,S_Shotgun,S_AK47,S_Razor,S_Knife,S_Scalpel,S_ChainsawBody,S_Sword,S_Spike,S_StapleGun,S_SyringeBody,S_SyringeBody,S_PaintBrushSmall,S_PaintBrush,S_PaintRoller,S_SprayCan,S_Sponge,S_Hammer,S_Wrench,S_Crowbar,S_HandSaw,S_Fork,S_Spoon,S_Feather,S_TKnife,S_Crossbow,S_Torch,S_Acid,S_Hose,S_Grenade,S_RCBomb,S_RPG,S_TrapOpen,S_Paddle,S_Bandage,S_Needle,S_SyringeBody,S_Orb,S_StencilIc,S_Peeler,S_Trash,S_IcDogs,S_Nitro,S_IcPool,S_IcSaw,S_IcWalls,S_IcTurret,S_IcCannon,S_IcGrind,S_IcGuill,S_IcSteam,S_IcHarp,S_IcPend,S_IcDrone,S_IcDoll,S_Parasite,S_Magnet,S_Glue,S_Drill,S_IcFan,S_IcXmas,S_IcHook,S_IcChair,S_IcShovel,S_IcParts};
static const char*NM[2][T_SPONGE+1]={{"Hand","Rope","Pistol","Shotgun","AK-47","Razor","Knife","Scalpel","Chainsaw","Sword","Spikes","Staple Gun","Adrenaline","Anesthetic","Small brush","Paint brush","Roller","Spray paint","Sponge"},
	{"Mano","Corda","Pistola","Fucile a pompa","AK-47","Lametta","Coltello","Bisturi","Motosega","Spada","Spuntoni","Sparapunti","Adrenalina","Anestetico","Pennellino","Pennello","Rullo","Bomboletta","Spugna"}};
// plain 7-bit text + latin1 accents (file is UTF-8, converted at draw time)
static const char*HP[2][T_SPONGE+1]={{"Drag, or tap to punch. A or R while dragging: nail. Tap a nail to pull it out.","Drag between two points to tie. Tap a rope to remove it. D-pad up/down: length.","Tap to shoot.","Tap to shoot.","Hold to shoot.","Drag to shave.","Drag to cut. Double tap to stab.","Drag to cut. Double tap to stab.","Press, drag to aim, release to cut.","Drag a line across, release to slash.","Press, drag to aim, release. Tap a spike to remove.","Drag from one part to another to join them.","Hold on the body to inject. Too much is harmful.","Hold on a limb to numb it for a while.","Drag to paint.","Drag to paint.","Drag to paint.","Hold to spray.","Drag to clean."},
	{"Trascina, o tocca per un pugno. A o R mentre trascini: chiodo. Tocca un chiodo per toglierlo.","Trascina tra due punti per legare. Tocca una corda: la toglie. Croce su/giù: lunghezza.","Tocca per sparare.","Tocca per sparare.","Tieni premuto per sparare.","Trascina per radere.","Trascina per tagliare. Doppio tocco: pugnalata.","Trascina per tagliare. Doppio tocco: affondo.","Premi, trascina per mirare, rilascia per tagliare.","Traccia una linea e rilascia per colpire.","Premi, trascina per mirare, rilascia. Tocca uno spuntone per toglierlo.","Trascina da una parte all'altra per unirle.","Tieni premuto sul corpo. Troppa fa male.","Tieni premuto su un arto per addormentarlo.","Trascina per dipingere.","Trascina per dipingere.","Trascina per dipingere.","Tieni premuto per spruzzare.","Trascina per pulire."}};
const char*toolName(int t){return t>T_SPONGE?xName(t,IT):NM[IT][t];}const char*toolHelp(int t){return t>T_SPONGE?xHelp(t,IT):HP[IT][t];}int toolSpr(int t){return TSPR[t];}
extern float cutDepth;static b2MouseJoint*mj;static int mjPiece;static b2Vec2 mjLocal;
static b2Vec2 p0,last,tail,cur,vis;static float ang,u,cool,kickx,kicky,kickAmt,shown,tapT,loopV,anim,phase;static int st,hitP,lastRope=-1;static b2Vec2 hitL;static b2Vec2 tapP,s0,s1;static float casT;static int casSpr;static float inj;static bool trailOn;static float trailT;static float shake;
static void mouseOff(){if(mj){W->DestroyJoint(mj);mj=0;}mjPiece=-1;}
static bool mouseOn(b2Vec2 p,float tol,float maxF){mouseOff();int i=pick(p,tol);if(i<0)return false;b2Vec2 w=p;if(pick(p)<0)w=P[i].b->GetWorldCenter();b2MouseJointDef d;d.bodyA=ground;d.bodyB=P[i].b;d.target=w;d.maxForce=maxF;float mass=b2Max(P[i].b->GetMass(),.9f),om=2*PI*5;d.stiffness=mass*om*om;d.damping=2*mass*om;mj=(b2MouseJoint*)W->CreateJoint(&d);P[i].b->SetAwake(true);mjPiece=i;mjLocal=b2MulT(P[i].b->GetTransform(),w);return true;}
void toolsReset(){mj=0;mjPiece=-1;st=0;shown=0;lastRope=-1;cool=0;loopV=0;trailT=0;anim=0;casT=0;}
void toolCancel(){xToolCancel();mouseOff();st=0;sndLoop(LP_SAW,0,0);sndLoop(LP_DRAG,0,0);sndLoop(LP_SPRAY,0,0);loopV=0;}
void toolSelect(int t){toolCancel();tool=(t%T_COUNT+T_COUNT)%T_COUNT;shown=0;cool=0;if(tool==T_SAW)snd(SND_SawOn,.7f,0);else if(tool==T_SPRAY)snd(SND_Shake1+(rand()&1),.8f);}
static b2Vec2 wp(const Link&k,bool b){int i=b?k.b:k.a;b2Vec2 l=b?k.lb:k.la;return i<0?l:b2Mul(P[i].b->GetTransform(),l);}
static float segD(b2Vec2 p,b2Vec2 a,b2Vec2 b){b2Vec2 d=b-a;float l=d.LengthSquared(),t=l>1e-9f?clampf(b2Dot(p-a,d)/l,0,1):0;return(p-a-t*d).Length();}
static int nailAt(b2Vec2 p){int best=-1;float bd=.055f;for(int i=0;i<MAXLINK;i++)if(K[i].used&&K[i].type==LK_NAIL){float d=(wp(K[i],false)-p).Length();if(d<bd){bd=d;best=i;}}return best;}
static void nail(b2Vec2 p){int i=pick(p,.01f);if(i<0)return;b2Vec2 l=b2MulT(P[i].b->GetTransform(),p);bulletAt(p,.02f,true);int k=linkNew(LK_NAIL,i,l,-1,p);if(k<0)return;K[k].def=rand()%3;linkBuild(K[k]);sndR(SND_Hammer1,3,1,.02f,p.x);sndR(SND_Dull1,3,.8f,.1f,p.x);}
static bool inRoom(b2Vec2 p){return fabsf(p.x)<HW-.02f&&fabsf(p.y)<HH-.02f;}
static void spikePlace(b2Vec2 p,float a){
	int s=-1;for(int i=0;i<MAXSPIKE;i++)if(!SP[i].used){s=i;break;}if(s<0)return;Spike&q=SP[s];q.used=true;q.p=p;q.ang=a;q.f0=0;q.f1=0;q.t=0;
	float L=SPRITES[S_Spike].ww*SPKS;b2Vec2 d=V(cosf(a),sinf(a)),A=p-.5f*L*d;bool ex[MAXP];for(int i=0;i<MAXP;i++)ex[i]=P[i].used;float e0=1e9,e1=-1e9;bool any=false;
	for(int i=0;i<MAXP;i++)if(ex[i]){b2Vec2 la=b2MulT(P[i].b->GetTransform(),A),ld=b2MulT(P[i].b->GetTransform().q,d);float t0=0,t1=L;bool hit=true;for(int k=0;k<P[i].np&&hit;k++){b2Vec2 e=P[i].p[(k+1)%P[i].np]-P[i].p[k],n=V(e.y,-e.x);float den=b2Dot(n,ld),num=b2Dot(n,P[i].p[k]-la);if(fabsf(den)<1e-9f){if(num<0)hit=false;}else{float t=num/den;if(den>0)t1=b2Min(t1,t);else t0=b2Max(t0,t);}}
		if(!hit||t1-t0<.012f)continue;any=true;e0=b2Min(e0,t0);e1=b2Max(e1,t1);b2Vec2 m=.5f*(t0+t1)*d+A;int k=linkNew(LK_SPIKE,i,b2MulT(P[i].b->GetTransform(),m),-1,m);if(k>=0){K[k].group=s;linkBuild(K[k]);}
		for(int e=0;e<2;e++){b2Vec2 w=A+(e?t1-.004f:t0+.004f)*d,l=b2MulT(P[i].b->GetTransform(),w);limbSpray(i,l,S_SplatSmall01,3,1,rf(0,6.28f),3);eraseAt(i,l,.8f,1,S_StencilSmallRound);splat(S_SplatterSmallSpray01,6,w,.5f,.8f,rf(0,6.28f));int n=1+rand()%3;for(int j=0;j<n;j++)dropNew(w,(e?1.f:-1.f)*rf(.2f,.9f)*d+V(0,rf(0,.5f)),-.4f,rf(.3f,1.5f),rf(2,5),.008f);}
		P[i].blood+=.6f;bool v=false;for(float t=t0+.01f;t<t1&&!v;t+=.03f)v=hurtVital(A+t*d);if(!v)damage(i,rf(3,4));}
	if(any){q.f0=clampf(e0/L,0,1);q.f1=clampf(e1/L,0,1);sndR(SND_Sharp1,3,1,.1f,p.x);}else snd(SND_Hammer2,.6f,.1f,p.x);
}
static int spikeAt(b2Vec2 p){for(int i=0;i<MAXSPIKE;i++)if(SP[i].used){b2Vec2 h=(.5f*SPRITES[S_Spike].ww*SPKS)*V(cosf(SP[i].ang),sinf(SP[i].ang));if(segD(p,SP[i].p-h,SP[i].p+h)<.04f)return i;}return -1;}
static bool nrmOk;static b2Vec2 nrm;
static void follow(const Ptr&p,float tl){ // base + trailing point give a smooth orientation, like the original drag tools
	if(p.press){last=cur=p.w;tail=p.w+V(.15f,.02f);u=rf(0,.3f);nrmOk=false;}b2Vec2 d=p.w-tail;float l=d.Length();if(l>tl){tail=p.w-(tl/l)*d;d=p.w-tail;}ang=atan2f(d.y,d.x);cur=p.w;
}
static const float BARL=.46f;
void toolStep(const Ptr&p,float dt){
	XPtr xpt={p.down,p.press,p.rel,p.mod,{p.w.x,p.w.y}};if(tool>T_SPONGE){xToolStep(xpt,dt);return;}
	if(cool>0)cool-=dt;shown+=dt;tapT+=dt;if(trailT>0)trailT-=dt;for(int i=0;i<MAXSPIKE;i++)if(SP[i].used&&SP[i].t<1)SP[i].t=clampf(SP[i].t+dt*12,0,1);
	if(casT>0){casT-=dt;if(casT<=0)casing(casSpr,vis);}if(p.down)vis=p.w;float drag=0,saw=0,sawP=1,spray=0;int dragId=SND_Shave2;
	switch(tool){
	case T_HAND:{
		if(p.press)xTapUsed=nailAt(p.w)>=0;xHandStep(xpt,dt);if(p.press){int n=nailAt(p.w);if(n>=0){b2Vec2 w=wp(K[n],false);int pc=K[n].a;b2Vec2 l=K[n].la;linkDel(n);sndR(SND_Squish1,4,.8f,.1f,w.x);limbSpray(pc,l,S_SplatSmall01,3,1,0,3);for(int i=0;i<2;i++)dropNew(w,V(rf(-.3f,.3f),rf(0,.4f)),-.4f,.1f,rf(2,5),.008f);}else if(!xTapUsed)mouseOn(p.w,.07f,900);}
		else if(p.down){if(!mj&&!xTapUsed)mouseOn(p.w,0,900);if(mj){mj->SetTarget(p.w);if(p.mod){b2Vec2 w=mj->GetAnchorB();int pc=mjPiece;(void)pc;nail(w);mouseOff();st=1;xTapUsed=true;}}}
		if(p.rel){mouseOff();st=0;}break;}
	case T_ROPE:{
		if(p.press){p0=p.w;hitP=pick(p.w,.04f);if(hitP>=0)hitL=b2MulT(P[hitP].b->GetTransform(),p.w);st=1;
			for(int i=0;i<MAXLINK;i++)if(K[i].used&&K[i].type==LK_ROPE){float d=1;for(int j=0;j<11;j++)d=b2Min(d,segD(p.w,K[i].v[j],K[i].v[j+1]));if(d<.05f&&hitP<0){linkDel(i);snd(SND_Swing,.5f,.1f,p.w.x);st=0;if(lastRope==i)lastRope=-1;break;}}}
		if(p.rel&&st==1){st=0;b2Vec2 a=hitP>=0&&P[hitP].used?b2Mul(P[hitP].b->GetTransform(),hitL):p0,b=p.w;float l=(b-a).Length();int e=pick(b,.04f);if(l>.08f&&(hitP>=0||e>=0)&&inRoom(b)&&!(hitP==e)){int pa=hitP,pb=e;b2Vec2 la=hitL,lb=b;if(pb>=0)lb=b2MulT(P[pb].b->GetTransform(),b);if(pa<0){pa=pb;la=lb;pb=-1;lb=p0;}
			int k=linkNew(LK_ROPE,pa,la,pb,lb);if(k>=0){K[k].len=l+.01f;linkBuild(K[k]);b2Vec2 s=wp(K[k],true),t=wp(K[k],false);for(int j=0;j<12;j++)K[k].v[j]=K[k].pv[j]=s+(j/11.f)*(t-s);lastRope=k;snd(SND_Swing,.4f,.2f,b.x);}}}
		break;}
	case T_PISTOL:case T_SHOTGUN:case T_AK:{
		bool fire=tool==T_AK?p.down:p.press;float fr=tool==T_AK&&p.down?1:expf(-4*dt);kickx*=fr;kicky*=fr;kickAmt*=fr;b2Vec2 c=p.w+V(kickx,kicky);if(p.down)vis=c;
		if(fire&&cool<=0&&inRoom(p.w)){
			if(tool==T_SHOTGUN){int n=10+rand()%3;for(int i=0;i<n;i++){float a=rf(0,6.28f),r=rf(0,1)*.08f;bulletAt(c+r*V(cosf(a),sinf(a)),rf(.05f,.1f));}cool=.7f;snd(SND_Shotgun,.9f,.1f);casT=.5f;casSpr=S_ShellCasingsShotgun;kickAmt=.1f;}
			else{bulletAt(c,rf(.12f,.24f));bool pi=tool==T_PISTOL;snd(pi?SND_Pistol:SND_AK,.9f,.1f);cool=pi?.05f:.075f;casing(pi?S_ShellCasingsPistol:S_ShellCasingsAK47,c);kickAmt=b2Min(kickAmt+.03f,.12f);}
			statShots++;stats.shots++;float a=(90+rf(-50,50))*PI/180,k=rf(kickAmt*.5f,kickAmt);kickx=cosf(a)*k;kicky=sinf(a)*k;}
		break;}
	case T_KNIFE:case T_SCALPEL:case T_RAZOR:case T_BRUSHS:case T_BRUSH:case T_ROLLER:case T_SPONGE:{
		bool kn=tool==T_KNIFE||tool==T_SCALPEL;
		if(p.press&&kn){if(tapT<.35f&&(tapP-p.w).Length()<.12f){st=2;anim=0;s0=p.w;tapT=9;}else{tapT=0;tapP=p.w;st=1;}}
		if(p.down&&st!=2){follow(p,kn?.22f:.14f);b2Vec2 d=p.w-last;float l=d.Length(),sp=l/dt;
			if(l>.012f){int n=1+(int)(l/.12f);if(n>6)n=6;b2Vec2 a=last;b2Vec2 nn=V(-sinf(ang),cosf(ang));if(!nrmOk){nrm=(1/l)*V(-d.y,d.x);nrmOk=true;}if(b2Dot(nn,V(-d.y,d.x))<0)nn=(1/l)*V(-d.y,d.x);nn=.55f*nrm+.45f*nn;if(nn.Normalize()<.2f||b2Dot(nn,V(-d.y,d.x))<.25f*l)nn=(1/l)*V(-d.y,d.x);gRibbon=true;b2Vec2 n0=nrm;if(b2Dot(n0,nn)<.1f)n0=nn;for(int i=1;i<=n;i++){b2Vec2 b=last+(i/(float)n)*d;float f0=(i-1)/(float)n,f1=i/(float)n;b2Vec2 q0=n0+f0*(nn-n0),q1=n0+f1*(nn-n0);q0.Normalize();q1.Normalize();gNa={q0.x,q0.y};gNb={q1.x,q1.y};
				cutDepth=clampf(sp*.45f,.45f,1.35f);if(tool==T_KNIFE)strokeCut(a,b,.052f,.03f,11,u);else if(tool==T_SCALPEL)strokeCut(a,b,.036f,.016f,6,u);else if(tool==T_RAZOR)strokeRazor(a,b,u);
				else if(tool==T_SPONGE)strokePaint(S_SpongeStroke,a,b,.26f,grey(1,1),u,true);else{const float*c=PCOL[colIdx%9];float v=colIdx==8?rf(.7f,1.2f):rf(.92f,1);strokePaint(tool==T_BRUSHS?S_PaintSmallStroke:tool==T_BRUSH?S_PaintMedStroke:S_PaintRollerStroke,a,b,tool==T_BRUSHS?.05f:tool==T_BRUSH?.13f:.3f,col(c[0]*v,c[1]*v,c[2]*v,1),u,false);}
				a=b;}gRibbon=false;nrm=nn;last=p.w;loopV=clampf(sp*.6f,.2f,1);}
			else loopV*=.86f;
			int o=pick(p.w,.03f);if(kn||tool==T_RAZOR)drag=o>=0?loopV:0;else drag=loopV*.45f;if(tool==T_RAZOR)dragId=SND_Shave1;}
		if(st==2){anim+=dt;if(anim>=.16f&&anim-dt<.16f)stabAt(s0,ang,tool==T_KNIFE?.026f:.013f,tool==T_KNIFE?rf(2.7f,3.3f)*1.6f:rf(2.2f,2.8f)*1.4f,tool==T_KNIFE);if(anim>.4f)st=0;vis=s0;}
		if(p.rel&&st!=2)st=0;break;}
	case T_SAW:{
		if(p.press&&st!=2){if(tapT<.35f&&(tapP-p.w).Length()<.12f){st=3;anim=0;s0=s1=p.w;ang=PI*1.75f;tapT=9;}else{tapT=0;tapP=p.w;p0=p.w;st=1;ang=0;anim=0;}}
		if(st==3){anim+=dt;saw=1;sawP=1.05f;float k=clampf(anim/.18f,0,1);b2Vec2 d=V(cosf(ang),sinf(ang));s1=s0-((1-k)*.2f+.2f)*d;vis=s0;int pc=pick(s0,.01f);   // double tap: stab with the tip
			if(pc>=0&&k>=1){b2Vec2 l=b2MulT(P[pc].b->GetTransform(),s0);limbSpray(pc,l,S_SplatSmall01,3,rf(1,1.5f),rf(0,6.28f),7);eraseAt(pc,l,rf(.9f,1.5f),3,S_StencilSmallRound);damage(pc,22*dt);P[pc].blood=3;if(chance(.6f))dropNew(s0,V(rf(-1.6f,1.6f),rf(.2f,2)),-.4f,rf(.5f,2),rf(1.5f,4),.008f);if(chance(.2f))splat(S_SplatterSmallSpray01,6,s0,.7f,1,rf(0,6.28f));if(anim<.25f)hurtVital(s0);}
			if(!p.down&&anim>.45f){st=0;snd(SND_SawOff,.7f,0);}}
		if(p.down&&st==1&&(anim+=dt)>.4f){b2Vec2 q=p0+rf(-.5f,.5f)*BARL*V(cosf(ang),sinf(ang));int pc=pick(q);                                        // held still: it already grinds
			if(pc>=0&&chance(.5f)){b2Vec2 l=b2MulT(P[pc].b->GetTransform(),q);limbSpray(pc,l,S_SplatSmall01,3,rf(1,1.6f),rf(0,6.28f),7);eraseAt(pc,l,rf(.8f,1.3f),1,S_StencilSmallRound);damage(pc,9*dt);P[pc].blood=2;if(chance(.4f))dropNew(q,rf(.8f,2.4f)*V(cosf(ang),sinf(ang)),-.4f,rf(.5f,2),rf(1.5f,4),.008f);}}
		if(p.down&&st==1){b2Vec2 d=p.w-p0;if(d.Length()>.05f)ang=atan2f(d.y,d.x);saw=.55f;}
		if(p.rel&&st==1){st=2;anim=0;s0=p0;b2Vec2 d=V(cosf(ang),sinf(ang));s1=p0;(void)d;}
		if(st==2){anim+=dt;saw=1;sawP=.95f+.1f*sinf(anim*40);const float T=.62f;b2Vec2 d=V(cosf(ang),sinf(ang)),n=V(-d.y,d.x);float f=clampf(anim/T,0,1);shake=.008f;bool on=false;
			b2Vec2 c=s0+(.055f*(1-f*2))*n;s1=c;
			if(anim<T){for(int i=0;i<3;i++){float t=rf(-.5f,.5f);b2Vec2 q=c+(t*BARL)*d;int pc=pick(q);if(pc>=0){on=true;b2Vec2 l=b2MulT(P[pc].b->GetTransform(),q);limbSpray(pc,l,S_SplatSmall01,3,rf(1.6f,2.2f),rf(0,6.28f),7);eraseAt(pc,l,rf(1.3f,1.9f),1,S_StencilSmallRound);if(f>.35f)eraseAt(pc,l,rf(1,1.4f),2,S_StencilSmallRound);
					damage(pc,24*dt/3*2.2f);P[pc].blood=3;if(chance(.5f))splat(chance(.4f)?S_SplatterDirSprayMed01:S_SplatterSmallSpray01,4,q,.7f,1,ang+rf(-.35f,.35f));if(chance(.6f))dropNew(q,rf(1,3.2f)*V(cosf(ang+rf(-.25f,.25f)),sinf(ang+rf(-.25f,.25f)))+V(0,rf(0,.6f)),-.4f,rf(.5f,2.5f),rf(1.5f,4),.008f);if(chance(.35f))puff(q,V(rf(-.8f,.8f),rf(-.4f,.8f)),rf(.2f,.4f),.05f,.26f,.42f,0,0,.5f,S_Puff01+rand()%3);P[pc].b->ApplyLinearImpulse(.035f*P[pc].b->GetMass()*V(rf(-1,1),rf(-1,1)),q,true);}
				else if(chance(.05f))stampAny(S_SoftDot,q,0,.05f,col(0,0,0,.4f));}if(on)stressv=clampf(stressv+dt*1.2f,0,1);}
			else{b2Vec2 a=s0-(.5f*BARL+.01f)*d,b=s0+(.5f*BARL+.01f)*d;int n=cutLine(a,b,.012f,1.3f,true);if(n)sndR(SND_Break1,3,.8f,.1f,s0.x);st=0;snd(SND_SawOff,.7f,0);shake=0;}
			vis=c;}
		break;}
	case T_SWORD:{
		if(p.press){p0=p.w;st=1;}if(p.rel&&st==1){st=0;if((p.w-p0).Length()>.15f){s0=p0;s1=p.w;trailT=.35f;int n=cutLine(s0,s1,.007f,1.6f,true);snd(SND_Swing,1,.1f,p.w.x);ang=atan2f(s1.y-s0.y,s1.x-s0.x);if(n)sndR(SND_Impact1,3,1,.1f,p.w.x);else{snd(SND_SwordHit,.8f,.1f,p.w.x);for(int i=0;i<5;i++)puff(s0+rf(0,1)*(s1-s0),V(rf(-.3f,.3f),rf(0,.6f)),rf(.15f,.35f),.02f,.1f,.6f,.55f,.45f,.5f,S_Puff01);}
				float uu=.2f;V2f c;(void)c;for(int i=0;i<6;i++){b2Vec2 a=s0+(i/6.f)*(s1-s0),b=s0+((i+1)/6.f)*(s1-s0);if(pick(a)<0&&pick(b)<0)strokePaint(S_KnifeStroke,a,b,.03f,col(.02f,.02f,.02f,.75f),uu,false);}}}
		break;}
	case T_SPIKE:{
		if(p.press){int s=spikeAt(p.w);if(s>=0){for(int i=0;i<MAXLINK;i++)if(K[i].used&&K[i].type==LK_SPIKE&&K[i].group==s){b2Vec2 w=wp(K[i],false);for(int j=0;j<3;j++)dropNew(w,V(rf(-.4f,.4f),rf(0,.3f)),-.4f,rf(.1f,1),rf(2,6),.009f);linkDel(i);}SP[s].used=false;sndR(SND_Squish1,4,.9f,.1f,p.w.x);st=0;}else{st=1;p0=p.w;ang=PI/2;}}
		if(p.down&&st==1){b2Vec2 d=p.w-p0;if(d.Length()>.04f)ang=atan2f(d.y,d.x);}if(p.rel&&st==1){st=0;spikePlace(p0,ang);}break;}
	case T_STAPLE:{
		if(p.press){hitP=pick(p.w,.02f);st=hitP>=0?1:0;anim=.25f;if(hitP>=0){hitL=b2MulT(P[hitP].b->GetTransform(),p.w);mouseOn(p.w,.02f,30);}else{casing(S_Staple,p.w);snd(SND_StapleGun,.8f,.065f,p.w.x);}}
		if(p.down&&mj)mj->SetTarget(p.w);
		if(p.rel&&st==1){st=0;mouseOff();anim=.25f;snd(SND_StapleGun,1,.065f,p.w.x);if(!P[hitP].used)break;
			b2Vec2 w=p.w;int o=-1;for(int i=0;i<MAXP;i++)if(P[i].used&&i!=hitP){b2Vec2 l=b2MulT(P[i].b->GetTransform(),w);if((l-P[i].c).Length()>P[i].rad+.06f)continue;bool in=true;for(int k=0;k<P[i].np&&in;k++){b2Vec2 e=P[i].p[(k+1)%P[i].np]-P[i].p[k];if(b2Cross(e,l-P[i].p[k])<-.05f*e.Length())in=false;}if(in&&(o<0||P[i].limb>P[o].limb))o=i;}
			b2Vec2 g=b2Mul(P[hitP].b->GetTransform(),hitL);int k=-1;if(o>=0)k=linkNew(LK_STAPLE,hitP,hitL,o,b2MulT(P[o].b->GetTransform(),w));else k=linkNew(LK_STAPLE,hitP,hitL,-1,(g-w).Length()<.4f?w:g);
			if(k>=0){K[k].ang=rf(-.2f,.25f);linkBuild(K[k]);limbSpray(hitP,hitL,S_SplatTiny01,3,1,0,1);damage(hitP,rf(.4f,.8f));}}
		if(anim>0)anim-=dt;break;}
	case T_ADRE:case T_ANES:{
		if(p.press){hitP=pick(p.w,.02f);st=hitP>=0?1:3;inj=0;anim=0;if(hitP>=0){hitL=b2MulT(P[hitP].b->GetTransform(),p.w);limbSpray(hitP,hitL,S_SplatTiny01,3,1,0,1);sndR(SND_Sharp1,3,.4f,.1f,p.w.x);damage(hitP,.1f);}}
		if(p.down&&st==1){anim=clampf(anim+dt*9,0,1);if(anim>=1)inj+=dt/.75f;if(inj>=1){st=2;Piece&q=P[hitP];if(q.used){q.drug+=rf(45,50);if(tool==T_ADRE){heal(rf(5,10));stressv=clampf(stressv+.35f,0,1);}else{q.anaes=rf(.3f,.5f);q.anaesT=rf(12,15);}if(q.drug>100){damage(hitP,rf(7,13)*clampf((q.drug-100)/60+.3f,.3f,1.5f),true);stressv=1;}}snd(SND_Dull1,.4f);}}
		if(st>=1&&st<3&&hitP>=0&&P[hitP].used)vis=b2Mul(P[hitP].b->GetTransform(),hitL);if(p.rel)st=0;break;}
	case T_SPRAY:{
		if(p.down){spray=1;cool-=0;if(cool<=0){cool=.033f;const float*c=PCOL[colIdx%9];float v=rf(.9f,1);stampAny(S_SprayPaintBrushes01+rand()%6,p.w+V(rf(-.008f,.008f),rf(-.008f,.008f)),rf(0,6.28f),.75f,col(c[0]*v,c[1]*v,c[2]*v,.6f));}if(chance(.3f)){const float*c=PCOL[colIdx%9];puff(p.w,V(rf(-.15f,.15f),rf(-.1f,.15f)),.25f,.08f,.2f,c[0],c[1],c[2],.16f,S_Puff01+rand()%3);}}break;}
	}
	if(tool==T_SAW&&!saw)saw=.16f;
	sndLoop(LP_SAW,saw>.2f?SND_SawRev:SND_SawIdle,saw>.2f?saw:(tool==T_SAW?.45f:0),saw>.2f?sawP*(st==2?1.f:.82f):1);
	static float dv;dv+=(drag-dv)*.35f;sndLoop(LP_DRAG,dragId,dv>.02f?dv:0,clampf(.75f+dv*.3f,.7f,1.05f));sndLoop(LP_SPRAY,SND_Spray,spray);phase+=dt;
	if(mj&&mjPiece>=0&&!P[mjPiece].used){mj=0;mjPiece=-1;}
}
void ropeAdjust(float d){if(lastRope>=0&&!(K[lastRope].used&&K[lastRope].type==LK_ROPE))lastRope=-1;for(int i=0;i<MAXLINK;i++)if(K[i].used&&K[i].type==LK_ROPE&&(lastRope<0||i==lastRope)){Link&k=K[i];b2DistanceJoint*j=(b2DistanceJoint*)k.j;if(d<0&&j->GetReactionForce(60).Length()>125)continue;k.len=clampf(k.len+d,.08f,3.2f);j->SetMinLength(0);j->SetMaxLength(k.len);P[k.a].b->SetAwake(true);}}
// the mouse joint dies with its body (box2d destroys it) - called by worldStep users after a cut
static void spr2(int s,b2Vec2 p,float a,float k,float off=.024f){gSprite(s,p.x+off*.4f,p.y-off,a,k,k,col(0,0,0,.35f));gSprite(s,p.x,p.y,a,k,k,0xffffffff);}
void toolDraw(){
	gList(LS_WORLD,2);bool dn=st!=0;const u32 LN=col(1,1,1,.85f),DK=col(0,0,0,.55f);
	auto seg=[&](b2Vec2 a,b2Vec2 b){gLine(a.x,a.y,b.x,b.y,.022f,DK);gLine(a.x,a.y,b.x,b.y,.011f,LN);};
	extern Ptr gPtr;bool held=gPtr.down;if(tool>T_SPONGE){XPtr x={gPtr.down,gPtr.press,gPtr.rel,false,{gPtr.w.x,gPtr.w.y}};xToolDraw(x);return;}
	switch(tool){
	case T_HAND:if(mj){b2Vec2 a=mj->GetAnchorB(),b=mj->GetTarget();if((a-b).Length()>.02f)gLine(a.x,a.y,b.x,b.y,.012f,col(1,1,1,.35f));gSprite(S_Ring,a.x,a.y,0,.1f,.1f,col(1,1,1,.8f));spr2(S_Hand,b+V(.06f,-.1f),.15f,.6f);}break;
	case T_ROPE:if(st==1&&held){b2Vec2 a=hitP>=0&&P[hitP].used?b2Mul(P[hitP].b->GetTransform(),hitL):p0;const SpriteDef&s=SPRITES[S_RopeMiddle];float L=s.ww*.04f/s.wh;b2Vec2 d=gPtr.w-a;float l=d.Length();if(l>.01f){d*=1/l;for(float t=0;t<l;t+=L){float e=b2Min(t+L,l);b2Vec2 n=.02f*V(-d.y,d.x),q0=a+t*d,q1=a+e*d;V2f c[4]={{q0.x-n.x,q0.y-n.y},{q1.x-n.x,q1.y-n.y},{q1.x+n.x,q1.y+n.y},{q0.x+n.x,q0.y+n.y}};gQuad(TX_TOOLS,M_TEX,B_PREMUL,c,s.x/512.f,s.y/512.f,(s.x+s.w*(e-t)/L)/512.f,(s.y+s.h)/512.f,grey(1,.8f));}}gSprite(S_Ring,gPtr.w.x,gPtr.w.y,0,.09f,.09f,LN);}break;
	case T_PISTOL:case T_SHOTGUN:case T_AK:if(held||cool>0){int s=tool==T_PISTOL?S_CrossPistol:tool==T_SHOTGUN?S_CrossShotgun:S_CrossAK;gSprite(s,vis.x,vis.y,0,1,1,col(1,1,1,.95f),B_PREMUL,1/95.f);if(cool>0&&(tool!=T_SHOTGUN||cool>.64f))gSprite(S_SoftDot,vis.x,vis.y,0,.3f,.3f,col(1,.8f,.4f,.5f));}break;
	case T_KNIFE:case T_SCALPEL:{int s=tool==T_KNIFE?S_Knife:S_Scalpel;float k=tool==T_KNIFE?.6f:.7f,L=SPRITES[s].ww*k;
		if(st==2){const float a=.95f;b2Vec2 d=V(cosf(a),sinf(a));float o=anim<.1f?.04f+.2f*(anim/.1f):anim<.16f?.24f-.34f*((anim-.1f)/.06f):-.1f+.2f*clampf((anim-.2f)/.2f,0,1);b2Vec2 q=s0+o*d;gSpriteClip(s,q.x+.01f,q.y-.024f,a,k,k,col(0,0,0,.3f),o<0?clampf(-o/L,0,1):0,1);gSpriteClip(s,q.x,q.y,a,k,k,0xffffffff,o<0?clampf(-o/L,0,1):0,1);}
		else if(held){float a=ang+PI,f=cosf(a)<0?-1:1;gSprite(s,cur.x+.01f,cur.y-.024f,a,k,k*f,col(0,0,0,.35f));gSprite(s,cur.x,cur.y,a,k,k*f,0xffffffff);}break;}
	case T_RAZOR:if(held)spr2(S_Razor,cur,ang,.75f);break;
	case T_SPONGE:if(held)spr2(S_Sponge,cur,ang,1);break;
	case T_BRUSHS:case T_BRUSH:case T_ROLLER:if(held){const float*c=PCOL[colIdx%9];u32 q=col(c[0],c[1],c[2],1);int s=tool==T_BRUSHS?S_PaintBrushSmall:tool==T_BRUSH?S_PaintBrush:S_PaintRoller;float a=.75f;b2Vec2 d=V(cosf(a),sinf(a));
		if(tool==T_ROLLER){b2Vec2 b=cur+V(.0f,0);gSprite(S_RollerBristlesPaint,b.x+.01f,b.y-.024f,ang,1,1,col(0,0,0,.35f));b2Vec2 h=cur+.188f*V(cosf(ang),sinf(ang));(void)h;gSprite(S_PaintRoller,h.x,h.y,ang,1,1,0xffffffff);gSprite(S_RollerBristlesPaint,cur.x,cur.y,ang,1,1,q);}
		else{b2Vec2 b=cur+(tool==T_BRUSHS?.1f:.14f)*d;spr2(s,b,a,1);b2Vec2 t=b-(tool==T_BRUSHS?.072f:.085f)*d;gSprite(tool==T_BRUSHS?S_SmallBristlesPaint:S_BristlesPaint,t.x,t.y,a,1,1,q);}}break;
	case T_SPRAY:if(held){const float*c=PCOL[colIdx%9];b2Vec2 b=gPtr.w+V(.16f,-.15f);spr2(S_SprayCan,b,.35f,.3f);gSprite(S_Ring,gPtr.w.x,gPtr.w.y,0,.24f,.24f,col(c[0],c[1],c[2],.6f));}break;
	case T_SAW:if(dn){b2Vec2 c=st>=2?s1:p0,d=V(cosf(ang),sinf(ang)),n=V(-d.y,d.x);if(st==1&&held){seg(p0-.5f*BARL*d,p0+.5f*BARL*d);}float j=st==2?.008f:.003f;b2Vec2 q=c+V(rf(-j,j),rf(-j,j));bool fl=d.x<0;float a=ang+PI;float sy=fl?1.f:-1.f;
		for(int e=0;e<2;e++){u32 cc=e?0xffffffff:col(0,0,0,.35f);b2Vec2 o=q+(e?V(0,0):V(.01f,-.024f));b2Vec2 bp=o-.06f*d;gSprite(S_ChainsawBar,bp.x,bp.y,a,.9f,.9f*sy,cc);const SpriteDef&b=SPRITES[S_ChainsawBody];b2Vec2 h=o-(.5f*BARL+.16f)*d+(.03f*-sy*0)*n;gSprite(S_ChainsawBody,h.x-cosf(a)*(0.5f-b.px)*b.ww*.9f*1.f,h.y-sinf(a)*(0.5f-b.px)*b.ww*.9f,a,.9f,.9f*sy,cc);}
		if(st==2)for(int i=0;i<6;i++){float t=fmodf(phase*6+i/6.f,1)-.5f;b2Vec2 k=q+(t*BARL*.9f)*d+.035f*n,k2=q-(t*BARL*.9f)*d-.035f*n;gSprite(S_SoftDot,k.x,k.y,0,.025f,.025f,grey(.1f,.8f));gSprite(S_SoftDot,k2.x,k2.y,0,.025f,.025f,grey(.1f,.8f));}}break;
	case T_SWORD:if(st==1&&held){seg(p0,gPtr.w);b2Vec2 d=gPtr.w-p0;float a=atan2f(d.y,d.x);if(d.Length()>.05f){b2Vec2 c=p0-.5f*V(cosf(a),sinf(a));gSprite(S_Sword,c.x,c.y,a,1,cosf(a)<0?-1:1,0xffffffff);}}
		if(trailT>0){float t=trailT/.35f,f=clampf((1-t)*3,0,1);b2Vec2 d=s1-s0,e=s0+f*d;float l=d.Length();b2Vec2 k=(1/l)*d;gLine(s0.x,s0.y,e.x,e.y,.05f*t,col(1,1,1,.5f*t));gLine(s0.x,s0.y,e.x,e.y,.018f*t,col(1,1,1,t));float a=atan2f(d.y,d.x);b2Vec2 c=e-.3f*k;gSprite(S_Sword,c.x,c.y,a,1,cosf(a)<0?-1:1,grey(1,clampf(t*2,0,1)));}break;
	case T_SPIKE:if(st==1&&held){float L=SPRITES[S_Spike].ww*SPKS*.5f;b2Vec2 d=L*V(cosf(ang),sinf(ang));(void)d;gSprite(S_Spike,p0.x+.012f,p0.y-.022f,ang,SPKS,.75f,col(0,0,0,.35f));gSprite(S_Spike,p0.x,p0.y,ang,SPKS,.75f,grey(1,.9f));}break;
	case T_STAPLE:if(held||anim>0){b2Vec2 b=vis;if(st==1&&P[hitP].used){b2Vec2 a=b2Mul(P[hitP].b->GetTransform(),hitL);gSprite(S_Ring,a.x,a.y,0,.07f,.07f,LN);if((a-b).Length()>.03f)seg(a,b);}float hr=anim>0?-.43f*sinf(anim/.25f*PI):-.05f;b2Vec2 h=b+V(.188f*.6f,-.133f*.6f);gSprite(S_StapleGunHandle,h.x+.01f,h.y-.024f,hr,.6f,.6f,col(0,0,0,.35f));gSprite(S_StapleGun,b.x+.01f,b.y-.024f,0,.6f,.6f,col(0,0,0,.35f));gSprite(S_StapleGunHandle,h.x,h.y,hr,.6f,.6f,0xffffffff);gSprite(S_StapleGun,b.x,b.y,0,.6f,.6f,0xffffffff);}break;
	case T_ADRE:case T_ANES:if(held){float a=.9f,k=.62f;float in=st==3?0:anim;b2Vec2 d=V(cosf(a),sinf(a)),t=vis+(.05f*(1-in)-.05f*in)*d;float pl=.29175f+(.213f-.29175f)*clampf(inj,0,1);pl=.486f+(pl-.29175f);float cut=st==3?0:.12f*in;
		float LL=clampf((pl-.349f)/.137f,.02f,1);b2Vec2 q=t+(.349f*k)*d;gSprite(S_SyringeLiquid,q.x,q.y,a,k*LL,k,tool==T_ADRE?col(1,0,0,.65f):col(.44f,.26f,.81f,.75f));b2Vec2 z=t+(pl*k)*d;gSprite(S_SyringePlunger,z.x,z.y,a,k,k,0xffffffff);gSpriteClip(S_SyringeBody,t.x,t.y,a,k,k,0xffffffff,cut,1);}break;
	}
}
