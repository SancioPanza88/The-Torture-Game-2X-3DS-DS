#include "g.h"
int tool=T_HAND,colIdx=0,prevTool=T_PISTOL;bool IT=true;
const u16 PCOL[10]={RGBf(1,.79f,0),RGBf(.85f,.08f,.06f),RGBf(.1f,.55f,.95f),RGBf(.15f,.75f,.25f),RGBf(.6f,.2f,.8f),RGBf(.95f,.95f,.95f),RGBf(.06f,.06f,.07f),RGBf(.95f,.45f,.65f),RGBf(.43f,.02f,.02f),RGBf(.8f,.85f,.9f)};
static const char*NM[2][T_SPONGE+1]={{"Hand","Rope","Pistol","Shotgun","AK-47","Razor","Knife","Scalpel","Chainsaw","Sword","Spikes","Staple Gun","Adrenaline","Anesthetic","Small brush","Paint brush","Roller","Spray paint","Sponge"},
	{"Mano","Corda","Pistola","Fucile a pompa","AK-47","Lametta","Coltello","Bisturi","Motosega","Spada","Spuntoni","Sparapunti","Adrenalina","Anestetico","Pennellino","Pennello","Rullo","Bomboletta","Spugna"}};
static const char*HP[2][T_SPONGE+1]={{"Drag, or tap to punch. A or R while dragging: nail.","Draw a line between two points to tie. D-pad up/down: length.","Touch to shoot.","Touch to shoot.","Hold to shoot.","Hold and move to shave.","Hold and move to cut. Tap twice: stab.","Hold and move to cut. Tap twice: stab.","Touch, move to set the angle, release to cut.","Draw a line across, release to slash.","Touch, move to aim, release. On a spike: removes it.","Drag from one part to another to join them.","Hold on the body to inject. Too much is harmful.","Hold on a limb to numb it for a while.","Hold and move to paint.","Hold and move to paint.","Hold and move to paint.","Hold to spray.","Hold and move to clean."},
	{"Trascina, o tocca: pugno. A o R mentre trascini: pianta un chiodo.","Traccia una linea tra due punti per legare. Croce su/giù: lunghezza.","Tocca per sparare.","Tocca per sparare.","Tieni premuto per sparare.","Tieni premuto e muovi per radere.","Tieni premuto e muovi per tagliare. Due tocchi: pugnalata.","Tieni premuto e muovi per tagliare. Due tocchi: affondo.","Tocca, muovi per inclinare, rilascia per tagliare.","Traccia una linea, rilascia per colpire.","Tocca, muovi per mirare, rilascia. Su uno spuntone: lo toglie.","Trascina da una parte all'altra per unirle.","Tieni premuto sul corpo. Troppa fa male.","Tieni premuto su un arto per addormentarlo.","Tieni premuto e muovi per dipingere.","Tieni premuto e muovi per dipingere.","Tieni premuto e muovi per dipingere.","Tieni premuto per spruzzare.","Tieni premuto e muovi per pulire."}};
const char*toolName(int t){return t>T_SPONGE?xName(t,IT):NM[IT][t];}const char*toolHelp(int t){return t>T_SPONGE?xHelp(t,IT):HP[IT][t];}
#define MJ PK[MAXK-1]
#define MAXF_ 65536
static int mjP=-1;static V mjL,mjT;
static V p0,last,tail,cur,vis,hitL,tapP,s0,s1,kick;static u16 ang;static int cool,tapT,anim,casT,casSpr,trailT,st,hitP=-1,lastRope=-1;static s32 kickAmt;static float loopV,inj,dv;static int pel;static V pelP;
static void mouseOff(){MJ.on=0;mjP=-1;}
static void mouseAnchor(){V a=mjL-P[mjP].c;MJ.ax=a.x<<8;MJ.ay=a.y<<8;}
static bool mouseOn(V p,s32 tol,s32 maxF){mouseOff();int i=pick(p,tol);if(i<0)return false;V w=p;if(pick(p)<0)w=bpos(i);mjP=i;mjL=lpt(i,w);PLink&m=MJ;memset(&m,0,sizeof m);m.type=LK_MOUSE;m.a=i;m.b=MAXP;float ms=P[i].mass<.9f?.9f:P[i].mass;m.len=(s32)(230400.f/(ms*987)*65536);m.half=maxF;m.fa=65536;mouseAnchor();mjT=p;m.bx=p.x<<8;m.by=p.y<<8;m.on=1;return true;}
static void mouseTo(V p){mjT=p;MJ.bx=p.x<<8;MJ.by=p.y<<8;mouseAnchor();}
void toolsReset(){mouseOff();pel=0;st=0;lastRope=-1;cool=0;loopV=0;trailT=0;anim=0;casT=0;hitP=-1;}
void toolCancel(){xToolCancel();mouseOff();st=0;sndLoop(LP_SAW,0,0);sndLoop(LP_DRAG,0,0);sndLoop(LP_SPRAY,0,0);loopV=dv=0;}
void toolSelect(int t){toolCancel();int o=tool;tool=(t%T_COUNT+T_COUNT)%T_COUNT;if(o!=T_HAND)prevTool=o;cool=0;if(tool==T_SAW)snd(SND_SawOn,.7f,0);else if(tool==T_SPRAY)snd(SND_Shake1+(rnd()&1),.8f);}
static V wp(const Link&k,bool b){return wpt(b?k.b:k.a,b?k.lb:k.la);}
static s32 segD(V p,V a,V b){V d=b-a;s32 l=dot(d,d),t=l>4?cl(idiv64((s64)dot(p-a,d)<<16,l),0,65536):0;return vlen(p-a-t*d);}
static int nailAt(V p){int best=-1;s32 bd=FX(.06);for(int i=0;i<MAXK-1;i++)if(K[i].used&&K[i].type==LK_NAIL){s32 d=vlen(wp(K[i],false)-p);if(d<bd){bd=d;best=i;}}return best;}
static void nail(V p){int i=pick(p,FX(.01));if(i<0)return;V l=lpt(i,p);bulletAt(p,FX(.02),true);int k=linkNew(LK_NAIL,i,l,-1,p);if(k<0)return;K[k].def=rnd()%3;linkBuild(k);sndR(SND_Hammer1,3,1,.02f,p.x);sndR(SND_Dull1,3,.8f,.1f,p.x);}
static bool inRoom(V p){return ab(p.x)<HWq-1300&&ab(p.y)<HHq-1300;}
#define SPL FX(.74)
static void spikePlace(V p,u16 a){
	int s=-1;for(int i=0;i<MAXS;i++)if(!SP[i].used){s=i;break;}if(s<0)return;Spike&q=SP[s];q={true,p,a,0,0,0};V d=dirv(a),A=p-(SPL/2)*d;bool ex[MAXP];for(int i=0;i<MAXP;i++)ex[i]=P[i].used;s32 e0=1<<30,e1=-e0;bool any=false;
	for(int i=0;i<MAXP;i++)if(ex[i]&&P[i].used){V la=lpt(i,A),ld=dirL(i,d);s32 t0=0,t1=SPL;bool hit=true;for(int k=0;k<P[i].np&&hit;k++){s32 den=dot(P[i].n[k],ld),num=P[i].nd[k]-dot(P[i].n[k],la);if(ab(den)<16){if(num>0)hit=false;}else{s32 t=idiv64((s64)num<<16,den);if(den>0){if(t>t0)t0=t;}else if(t<t1)t1=t;}}
		if(!hit||t1-t0<FX(.012))continue;any=true;if(t0<e0)e0=t0;if(t1>e1)e1=t1;V m=A+((t0+t1)/2)*d;int k=linkNew(LK_SPIKE,i,lpt(i,m),-1,m);if(k>=0){K[k].group=s;linkBuild(k);}
		for(int e=0;e<2;e++){V w=A+(e?t1-260:t0+260)*d,l=lpt(i,w);limbSpray(i,l,M_SplatSmall01,3,65536,rang(),3);eraseAt(i,l,FX(.022),1);splat(M_SplatterSmallSpray01,6,w,FX(.5),FX(.8),rang());int n=1+rnd()%2;for(int j=0;j<n;j++)dropNew(w,(e?1:-1)*rx(FX(.2),FX(.9))*d+V{0,rx(0,FX(.5))},FX(-.4),rx(FX(.3),FX(1.5)),rf(2,5));}
		P[i].blood+=.6f;bool v=false;for(s32 t=t0+655;t<t1&&!v;t+=1966)v=hurtVital(A+t*d);if(!v)damage(i,rf(3,4));}
	if(any){q.f0=cl(idiv64((s64)e0<<16,SPL),0,65536);q.f1=cl(idiv64((s64)e1<<16,SPL),0,65536);sndR(SND_Sharp1,3,1,.1f,p.x);}else snd(SND_Hammer2,.6f,.1f,p.x);
}
static int spikeAt(V p){for(int i=0;i<MAXS;i++)if(SP[i].used){V h=(SPL/2)*dirv(SP[i].ang);if(segD(p,SP[i].p-h,SP[i].p+h)<FX(.045))return i;}return -1;}
static void follow(const Ptr&p,s32 tl){if(p.press){last=cur=p.w;tail=p.w+V{FX(.15),FX(.02)};}V d=p.w-tail;s32 l=vlen(d);if(l>tl){V u=vnorm(d);tail=p.w-tl*u;d=tl*u;}ang=iatan2(d.y,d.x);cur=p.w;}
#define BARL FX(.46)
void toolStep(const Ptr&p){
	XPtr xpt={p.down,p.press,p.rel,p.mod,{p.w.x*(1/65536.f),p.w.y*(1/65536.f)}};if(tool>T_SPONGE){xToolStep(xpt,1/60.f);if(tool==T_STENCIL)glyphCh=xLetter;return;}
	if(cool>0)cool--;if(tapT<999)tapT++;if(trailT>0)trailT--;for(int i=0;i<MAXS;i++)if(SP[i].used&&SP[i].t<65536)SP[i].t=cl(SP[i].t+13107,0,65536);
	if(casT>0&&--casT==0)casing(casSpr,vis);if(p.down)vis=p.w;float drag=0,saw=0,sawP=1,spray=0;int dragId=SND_Shave2;if(MJ.on&&!P[MJ.a].used)mouseOff();if(hitP>=0&&!P[hitP].used){hitP=-1;if(tool!=T_ROPE)st=0;}
	for(int i=0;i<3&&pel>0;i++,pel--)bulletAt(pelP+rx(0,FX(.08))*dirv(rang()),rx(FX(.05),FX(.1)));   // pellets land over 4 frames: same look, constant load
	switch(tool){
	case T_HAND:{
		if(p.press)xTapUsed=nailAt(p.w)>=0;xHandStep(xpt,1/60.f);
		if(p.press&&!(xTapUsed&&nailAt(p.w)<0)){int n=nailAt(p.w);if(n>=0){V w=wp(K[n],false);int pc=K[n].a;V l=K[n].la;linkDel(n);sndR(SND_Squish1,4,.8f,.1f,w.x);limbSpray(pc,l,M_SplatSmall01,3,65536,0,3);for(int i=0;i<2;i++)dropNew(w,{rx(FX(-.3),FX(.3)),rx(0,FX(.4))},FX(-.4),FX(.1),rf(2,5));}mouseOn(p.w,FX(.08),MAXF_);}
		else if(p.down){if(!MJ.on&&st==0&&!xTapUsed)mouseOn(p.w,0,MAXF_);if(MJ.on){mouseTo(p.w);if(p.mod){V w=wpt(mjP,mjL);nail(w);mouseOff();st=1;xTapUsed=true;}}}
		if(p.rel){mouseOff();st=0;}break;}
	case T_ROPE:{
		if(p.press){p0=p.w;hitP=pick(p.w,FX(.05));if(hitP>=0)hitL=lpt(hitP,p.w);st=1;
			if(hitP<0)for(int i=0;i<MAXK-1;i++)if(K[i].used&&K[i].type==LK_ROPE){s32 d=65536;for(int j=0;j<7;j++){s32 e=segD(p.w,K[i].v[j],K[i].v[j+1]);if(e<d)d=e;}if(d<FX(.055)){linkDel(i);snd(SND_Swing,.5f,.1f,p.w.x);st=0;if(lastRope==i)lastRope=-1;break;}}}
		if(p.rel&&st==1){st=0;V a=hitP>=0?wpt(hitP,hitL):p0,b=p.w;s32 l=vlen(b-a);int e=pick(b,FX(.05));if(l>FX(.08)&&(hitP>=0||e>=0)&&inRoom(b)&&hitP!=e){int pa=hitP,pb=e;V la=hitL,lb=b;if(pb>=0)lb=lpt(pb,b);if(pa<0){pa=pb;la=lb;pb=-1;lb=p0;}
			int k=linkNew(LK_ROPE,pa,la,pb,lb);if(k>=0){K[k].len=l+655;linkBuild(k);V s=wp(K[k],true),t=wp(K[k],false);for(int j=0;j<8;j++)K[k].v[j]=K[k].pv[j]=s+(j*9362)*(t-s);lastRope=k;snd(SND_Swing,.4f,.2f,b.x);}}}
		break;}
	case T_PISTOL:case T_SHOTGUN:case T_AK:{
		bool fire=tool==T_AK?p.down:p.press;if(!(tool==T_AK&&p.down)){kick.x-=kick.x>>4;kick.y-=kick.y>>4;kickAmt-=kickAmt>>4;}V c=p.w+kick;if(p.down)vis=c;
		if(fire&&cool<=0&&inRoom(p.w)){
			stats.shots++;if(tool==T_SHOTGUN){pel=10+rnd()%3;pelP=c;cool=42;snd(SND_Shotgun,.9f,.1f);casT=30;casSpr=S_ShellCasingsShotgun;kickAmt=FX(.1);}
			else{bool pi=tool==T_PISTOL;snd(pi?SND_Pistol:SND_AK,.9f,.1f);bulletAt(c,rx(FX(.12),FX(.24)));cool=pi?3:5;casing(pi?S_ShellCasingsPistol:S_ShellCasingsAK47,c);kickAmt=cl(kickAmt+FX(.03),0,FX(.12));}
			kick=rx(kickAmt/2,kickAmt)*dirv(16384+rx(-9100,9100));}
		break;}
	case T_KNIFE:case T_SCALPEL:case T_RAZOR:case T_BRUSHS:case T_BRUSH:case T_ROLLER:case T_SPONGE:{
		bool kn=tool==T_KNIFE||tool==T_SCALPEL;
		if(p.press&&kn){if(tapT<22&&vlen(tapP-p.w)<FX(.13)){st=2;anim=0;s0=p.w;tapT=999;}else{tapT=0;tapP=p.w;st=1;}}
		if(p.down&&st!=2){follow(p,kn?FX(.22):FX(.14));V d=p.w-last;s32 l=vlen(d);
			if(l>FX(.012)){V a=last,b=p.w;
				cutDepth=cl(mq(l,FX(27)),FX(.45),FX(1.35));if(tool==T_KNIFE)strokeCut(a,b,FX(.026),FX(.016),11);else if(tool==T_SCALPEL)strokeCut(a,b,FX(.017),FX(.010),6);else if(tool==T_RAZOR)strokeRazor(a,b);
				else if(tool==T_SPONGE)strokePaint(a,b,FX(.13),0,true);else strokePaint(a,b,tool==T_BRUSHS?FX(.026):tool==T_BRUSH?FX(.065):FX(.15),PCOL[colIdx%9],false);
				last=p.w;loopV=clf(l*(36.f/65536),.2f,1);cutDepth=65536;}
			else loopV*=.86f;
			int o=pick(p.w,FX(.03));if(kn||tool==T_RAZOR)drag=o>=0?loopV:0;else drag=loopV*.45f;if(tool==T_RAZOR)dragId=SND_Shave1;}
		if(st==2){anim++;if(anim==10)stabAt(s0,ang,tool==T_KNIFE?FX(.026):FX(.013),tool==T_KNIFE?rf(2.7f,3.3f)*1.6f:rf(2.2f,2.8f)*1.4f,tool==T_KNIFE);if(anim>24)st=0;vis=s0;}
		if(p.rel&&st!=2)st=0;break;}
	case T_SAW:{
		if(p.press&&st!=2){if(tapT<22&&vlen(tapP-p.w)<FX(.13)){st=3;anim=0;s0=s1=p.w;ang=57344;tapT=999;}else{tapT=0;tapP=p.w;p0=p.w;st=1;ang=0;anim=0;}}
		if(st==3){anim++;saw=1;sawP=1.05f;s32 k=cl(anim*65536/11,0,65536);V d=dirv(ang);s1=s0-(mq(65536-k,FX(.2))+FX(.2))*d;vis=s0;int pc=pick(s0,FX(.01));   // double tap: stab with the tip
			if(pc>=0&&k>=65536){V l=lpt(pc,s0);limbSpray(pc,l,M_SplatSmall01,3,rx(65536,FX(1.5)),rang(),7);eraseAt(pc,l,rx(FX(.028),FX(.045)),3);damage(pc,22/60.f);P[pc].blood=3;if(CH(.6))dropNew(s0,{rx(FX(-1.6),FX(1.6)),rx(FX(.2),FX(2))},FX(-.4),rx(FX(.5),FX(2)),rf(1.5f,4));if(CH(.2))splat(M_SplatterSmallSpray01,6,s0,FX(.7),FX(1),rang());if(anim<15)hurtVital(s0);}
			if(!p.down&&anim>27){st=0;snd(SND_SawOff,.7f,0);}}
		if(p.down&&st==1&&++anim>24){V q=p0+mq(rx(-32768,32768),BARL)*dirv(ang);int pc=pick(q);                                                  // held still: it already grinds
			if(pc>=0&&CH(.5)){V l=lpt(pc,q);limbSpray(pc,l,M_SplatSmall01,3,rx(65536,FX(1.6)),rang(),7);eraseAt(pc,l,rx(FX(.025),FX(.04)),1);damage(pc,9/60.f);P[pc].blood=2;if(CH(.4))dropNew(q,rx(FX(.8),FX(2.4))*dirv(ang),FX(-.4),rx(FX(.5),FX(2)),rf(1.5f,4));}}
		if(p.down&&st==1){V d=p.w-p0;if(vlen(d)>FX(.05))ang=iatan2(d.y,d.x);saw=.55f;}
		if(p.rel&&st==1){st=2;anim=0;s0=s1=p0;}
		if(st==2){anim++;saw=1;sawP=.95f+(fsin(anim*7000)>>10)*(.1f/64);const int T=37;V d=dirv(ang),n={-d.y,d.x};bool on=false;s32 f=cl(anim*65536/T,0,65536);V c=s0+mq(FX(.055),65536-2*f)*n;s1=c;
			if(anim<T){for(int i=0;i<2;i++){V q=c+mq(rx(-32768,32768),BARL)*d;int pc=pick(q);if(pc>=0){on=true;V l=lpt(pc,q);limbSpray(pc,l,M_SplatSmall01,3,rx(FX(1.3),FX(1.8)),rang(),7);eraseAt(pc,l,rx(FX(.035),FX(.055)),1);if(f>23000)eraseAt(pc,l,rx(FX(.028),FX(.04)),2);
					damage(pc,24/60.f/2*2.2f);P[pc].blood=3;u16 r=ang+rx(-3600,3600);if(CH(.5)){if(CH(.3))splat(M_SplatterDirSprayMed01,4,q,FX(.7),FX(1),r);else splat(M_SplatterSmallSpray01,6,q,FX(.7),FX(1),r);}if(CH(.6))dropNew(q,rx(FX(1),FX(3.2))*dirv(ang+rx(-2600,2600))+V{0,rx(0,FX(.6))},FX(-.4),rx(FX(.5),FX(2.5)),rf(1.5f,4));if(CH(.35))puff(q,{rx(FX(-.8),FX(.8)),rx(FX(-.4),FX(.8))},rx(12,24),FX(.05),FX(.26),13,15,X_Puff1+rnd()%3);s32 m=(s32)(P[pc].mass*2300);impulse(pc,q,{rx(-m,m),rx(-m,m)});}}
				if(on)stressv=clf(stressv+.02f,0,1);}
			else{V h=(BARL/2+655)*d;int n2=cutLine(s0-h,s0+h,FX(.012),FX(1.3),true);if(n2)sndR(SND_Break1,3,.8f,.1f,s0.x);st=0;snd(SND_SawOff,.7f,0);}
			vis=c;}
		break;}
	case T_SWORD:{
		if(p.press){p0=p.w;st=1;}if(p.rel&&st==1){st=0;if(vlen(p.w-p0)>FX(.15)){s0=p0;s1=p.w;trailT=21;int n=cutLine(s0,s1,FX(.007),FX(1.6),true);snd(SND_Swing,1,.1f,p.w.x);ang=iatan2(s1.y-s0.y,s1.x-s0.x);if(n)sndR(SND_Impact1,3,1,.1f,p.w.x);else{snd(SND_SwordHit,.8f,.1f,p.w.x);for(int i=0;i<4;i++)puff(s0+rx(0,65536)*(s1-s0),{rx(FX(-.3),FX(.3)),rx(0,FX(.6))},rx(9,21),FX(.02),FX(.1),RGBf(.6f,.55f,.45f),16,X_Puff1);}
				for(int i=0;i<6;i++){V a=s0+(i*10923)*(s1-s0),b=s0+((i+1)*10923)*(s1-s0);if(pick(a)<0&&pick(b)<0)canSeg(a,b,FX(.011),0x8000,22);}}}
		break;}
	case T_SPIKE:{
		if(p.press){int s=spikeAt(p.w);if(s>=0){for(int i=0;i<MAXK-1;i++)if(K[i].used&&K[i].type==LK_SPIKE&&K[i].group==s){V w=wp(K[i],false);for(int j=0;j<2;j++)dropNew(w,{rx(FX(-.4),FX(.4)),rx(0,FX(.3))},FX(-.4),rx(FX(.1),FX(1)),rf(2,6));linkDel(i);}SP[s].used=false;sndR(SND_Squish1,4,.9f,.1f,p.w.x);st=0;}else{st=1;p0=p.w;ang=16384;}}
		if(p.down&&st==1){V d=p.w-p0;if(vlen(d)>FX(.04))ang=iatan2(d.y,d.x);}if(p.rel&&st==1){st=0;spikePlace(p0,ang);}break;}
	case T_STAPLE:{
		if(p.press){hitP=pick(p.w,FX(.03));st=hitP>=0?1:0;anim=15;if(hitP>=0){hitL=lpt(hitP,p.w);mouseOn(p.w,FX(.03),MAXF_/30);}else{casing(S_Staple,p.w);snd(SND_StapleGun,.8f,.065f,p.w.x);}}
		if(p.down&&MJ.on)mouseTo(p.w);
		if(p.rel&&st==1){st=0;mouseOff();anim=15;snd(SND_StapleGun,1,.065f,p.w.x);V w=p.w;int o=-1;for(int i=0;i<MAXP;i++)if(P[i].used&&i!=hitP&&inside(P[i],lpt(i,w),FX(.05))&&(o<0||P[i].limb>P[o].limb))o=i;
			V g=wpt(hitP,hitL);int k;if(o>=0)k=linkNew(LK_STAPLE,hitP,hitL,o,lpt(o,w));else k=linkNew(LK_STAPLE,hitP,hitL,-1,vlen(g-w)<FX(.4)?w:g);
			if(k>=0){K[k].ang=rx(-2000,2600);linkBuild(k);limbSpray(hitP,hitL,M_SplatSmall01,3,FX(.5),0,1);damage(hitP,rf(.4f,.8f));}}
		if(anim>0&&!p.down)anim--;break;}
	case T_ADRE:case T_ANES:{
		if(p.press){hitP=pick(p.w,FX(.03));st=hitP>=0?1:3;inj=0;anim=0;if(hitP>=0){hitL=lpt(hitP,p.w);limbSpray(hitP,hitL,M_SplatSmall01,3,FX(.5),0,1);sndR(SND_Sharp1,3,.4f,.1f,p.w.x);damage(hitP,.1f);}}
		if(p.down&&st==1){if(anim<7)anim++;else inj+=1/45.f;if(inj>=1){st=2;Piece&q=P[hitP];q.drug+=rf(45,50);if(tool==T_ADRE){heal(rf(5,10));stressv=clf(stressv+.35f,0,1);}else{q.anaes=rf(.3f,.5f);q.anaesT=rf(12,15);}if(q.drug>100){damage(hitP,rf(7,13)*clf((q.drug-100)/60+.3f,.3f,1.5f),true);stressv=1;}snd(SND_Dull1,.4f);}}
		if(st>=1&&st<3&&hitP>=0)vis=wpt(hitP,hitL);if(p.rel)st=0;break;}
	case T_SPRAY:{
		if(p.down){spray=1;if(cool<=0){cool=2;sprayAt(p.w+V{rx(-520,520),rx(-520,520)},PCOL[colIdx%9]);}if(CH(.3))puff(p.w,{rx(FX(-.15),FX(.15)),rx(FX(-.1),FX(.15))},15,FX(.08),FX(.2),PCOL[colIdx%9],5,X_Puff1+rnd()%3);}break;}
	}
	if(tool==T_SAW&&!saw)saw=.16f;
	sndLoop(LP_SAW,saw>.2f?SND_SawRev:SND_SawIdle,saw>.2f?saw:(tool==T_SAW?.45f:0),saw>.2f?sawP*(st==2?1.f:.82f):1);
	dv+=(drag-dv)*.35f;sndLoop(LP_DRAG,dragId,dv>.02f?dv:0,clf(.75f+dv*.3f,.7f,1.05f));sndLoop(LP_SPRAY,SND_Spray,spray);
}
void ropeAdjust(s32 d){if(lastRope>=0&&!(K[lastRope].used&&K[lastRope].type==LK_ROPE))lastRope=-1;for(int i=0;i<MAXK-1;i++)if(K[i].used&&K[i].type==LK_ROPE&&(lastRope<0||i==lastRope)){Link&k=K[i];if(d<0&&isq64((s64)PK[i].jx*PK[i].jx+(s64)PK[i].jy*PK[i].jy)>125*583)continue;k.len=cl(k.len+d,FX(.08),FX(3.2));PK[i].len=k.len<<8;}}
static void spr2(int s,V p,u16 a,s32 sy=65536){spr(s,p,a,65536,sy);}
void toolDraw(){
	const Ptr&g=gPtr;bool held=g.down;if(tool>T_SPONGE){XPtr x={g.down,g.press,g.rel,false,{g.w.x*(1/65536.f),g.w.y*(1/65536.f)}};xToolDraw(x);return;}const u32 LN=0x7fff;u16 col=PCOL[colIdx%9]&0x7fff;
	auto ring=[&](V p,s32 d,u32 c=0x7fff){fxs(X_Ring,p,0,d,d,c,26);};auto seg=[&](V a,V b){line(a,b,FX(.030),0,14);line(a,b,FX(.015),LN,26);};
	switch(tool){
	case T_HAND:if(MJ.on&&held){V a=wpt(mjP,mjL);line(a,mjT,FX(.014),LN,10);ring(a,FX(.1));spr2(S_Hand,mjT+V{FX(.06),FX(-.1)},1565);}break;
	case T_ROPE:if(st==1&&held){V a=hitP>=0?wpt(hitP,hitL):p0;V d=vnorm(g.w-a),n={-mq(d.y,1400),mq(d.x,1400)};s32 l=vlen(g.w-a);if(l>655)ropeQuad(a,g.w,n,n,0,l,24);ring(g.w,FX(.09));}break;
	case T_PISTOL:case T_SHOTGUN:case T_AK:if(held||cool>0){int s=tool==T_PISTOL?X_CrossPistol:tool==T_SHOTGUN?X_CrossShotgun:X_CrossAK;if(cool>(tool==T_SHOTGUN?38:0))fxs(X_Soft,vis,0,FX(.34),FX(.34),RGBf(1,.8f,.4f)&0x7fff,22);fxs(s,vis,0,(FXS[s].w<<16)/PPU,(FXS[s].h<<16)/PPU,LN,30);}break;
	case T_KNIFE:case T_SCALPEL:{int s=tool==T_KNIFE?S_Knife:S_Scalpel;
		if(st==2){V d=dirv(9900);s32 o=anim<6?FX(.04)+anim*FX(.033):anim<10?FX(.24)-(anim-6)*FX(.085):FX(-.1)+cl((anim-12)*FX(.016),0,FX(.2));s32 L=(SPR[s].w<<16)/PPU;spr(s,s0+o*d,9900,65536,65536,0x7fff,31,o<0?idiv64((s64)-o<<16,L):0);}
		else if(held){u16 a=ang+32768;spr2(s,cur,a,fcos(a)<0?-65536:65536);}break;}
	case T_RAZOR:if(held)spr2(S_Razor,cur,ang);break;
	case T_SPONGE:if(held)spr2(S_Sponge,cur,ang);break;
	case T_BRUSHS:case T_BRUSH:case T_ROLLER:if(held){V d=dirv(7823);
		if(tool==T_ROLLER){spr2(S_PaintRoller,cur+FX(.188)*dirv(ang),ang);spr(S_RollerBristlesPaint,cur,ang,65536,65536,col);}
		else{bool sm=tool==T_BRUSHS;V b=cur+(sm?FX(.1):FX(.14))*d;spr2(sm?S_PaintBrushSmall:S_PaintBrush,b,7823);spr(sm?S_SmallBristlesPaint:S_BristlesPaint,b-(sm?FX(.072):FX(.085))*d,7823,65536,65536,col);}}break;
	case T_SPRAY:if(held){spr2(S_SprayCan,g.w+V{FX(.16),FX(-.15)},3650);ring(g.w,FX(.24),col);}break;
	case T_SAW:if(st){V c=st>=2?s1:p0,d=dirv(ang);if(st==1&&held)seg(p0-(BARL/2)*d,p0+(BARL/2)*d);s32 j=st==2?600:200;V q=c+V{rx(-j,j),rx(-j,j)};bool fl=d.x<0;u16 a=ang+32768;s32 sy=fl?65536:-65536;spr(S_ChainsawBar,q-FX(.06)*d,a,65536,sy);
		s32 wb=(SPR[S_ChainsawBody].w<<16)/PPU;V h=q-(BARL/2+FX(.16))*d;s32 off=mq(32768-(SPR[S_ChainsawBody].px<<12)/SPR[S_ChainsawBody].w,wb);spr(S_ChainsawBody,h-off*dirv(a),a,65536,sy);}break;
	case T_SWORD:if(st==1&&held){seg(p0,g.w);V d=g.w-p0;if(vlen(d)>FX(.05)){u16 a=iatan2(d.y,d.x);spr2(S_Sword,p0-FX(.5)*dirv(a),a,fcos(a)<0?-65536:65536);}}
		if(trailT>0){s32 t=trailT*65536/21,f=cl((65536-t)*3,0,65536);V d=s1-s0,e=s0+f*d;line(s0,e,mq(FX(.06),t),LN,1+mq(16,t));line(s0,e,mq(FX(.022),t),LN,1+mq(29,t));u16 a=iatan2(d.y,d.x);spr(S_Sword,e-FX(.3)*dirv(a),a,65536,fcos(a)<0?-65536:65536,0x7fff,cl(1+mq(60,t),1,31));}break;
	case T_SPIKE:if(st==1&&held)spr2(S_Spike,p0,ang);break;
	case T_STAPLE:if(held||anim>0){V b=vis;if(st==1&&hitP>=0){V a=wpt(hitP,hitL);ring(a,FX(.07));if(vlen(a-b)>FX(.03))seg(a,b);}u16 hr=held?-520:-mq(4500,fsin(anim*2184));spr2(S_StapleGunHandle,b+V{FX(.113),FX(-.08)},hr);spr2(S_StapleGun,b,0);}break;
	case T_ADRE:case T_ANES:if(held){const u16 a=9387;s32 in=st==3?0:anim*9362;V d=dirv(a),t=vis+(FX(.05)-mq(FX(.1),in))*d;s32 pl=FX(.3013)-(s32)(clf(inj,0,1)*3198);fxs(X_White,t+(FX(.2164)+(pl-FX(.2164))/2-FX(.03))*d,a,pl-FX(.2164)+FX(.02),FX(.032),tool==T_ADRE?31:RGBf(.5f,.3f,.9f)&0x7fff,24);spr2(S_SyringePlunger,t+pl*d,a);spr(S_SyringeBody,t,a,65536,65536,0x7fff,31,st==3?0:mq(7864,in));}break;
	}
}
