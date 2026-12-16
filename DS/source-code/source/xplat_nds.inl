// DS side of extra.h (included at the end of world.cpp, so it can reach the engine's internals)
static const float Q1=1/65536.f;
static inline s32 qf(float a){return (s32)(a*65536.f);}static inline V fv(F2 a){return{qf(a.x),qf(a.y)};}static inline F2 vf(V a){return{a.x*Q1,a.y*Q1};}
static inline u16 ra(float a){return (u16)(s32)(a*10430.378f);}static inline u16 c15(u32 c){return (c>>19&31)|(c>>11&31)<<5|(c>>3&31)<<10;}
static inline int al32(float a){int v=(int)(a*32+.5f);return v<1?1:v>32?32:v;}static inline int al31(float a){int v=(int)(a*31+.5f);return v<1?1:v>31?31:v;}
float X_REST[17];extern const float X_W=WLX/65536.f,X_FL=FLY/65536.f,X_CE=CEY/65536.f;extern const int X_NP=MAXP,X_NK=MAXK-1;
bool pUsed(int i){return P[i].used;}int pLimb(int i){return P[i].limb;}bool pConn(int i){return P[i].conn;}float pMass(int i){return P[i].mass;}float pRad(int i){return P[i].rad*Q1;}float pAng(int i){return (s32)BD[i].th*(3.14159265f/2147483648.f);}
F2 pPos(int i){return vf(bpos(i));}F2 pVel(int i){const float k=480/16777216.f;return{BD[i].vx*k,BD[i].vy*k};}
F2 l2w(int i,F2 l){return vf(wptS(i,fv(l)));}F2 w2l(int i,F2 w){return vf(lptS(i,fv(w)));}
bool pIn(int i,F2 l,float tol){return inside(P[i],fv(l),qf(tol));}
bool pNear(int i,F2 w,float r){return P[i].used&&nearP(i,fv(w),qf(r))&&vlen(fv(w)-bpos(i))<P[i].rad+qf(r);}
F2 pRnd(int i){const Piece&q=P[i];int a=rnd()%q.np;s32 s=rnd()&0xFFFF,u=isq64((s64)(rnd()&0xFFFF)<<16)*15/16;V e=q.p[a]+s*(q.p[(a+1)%q.np]-q.p[a]);return vf(q.c+u*(e-q.c));}
int pickF(F2 w,float tol){return pick(fv(w),qf(tol));}void pDel(int i){pieceDel(i);}
void pPush(int i,F2 w,F2 j){impulse(i,fv(w),fv(j));}void pSpin(int i,float d){BD[i].w+=(s32)(d*1424099.f);}void pAdd(int i,F2 d){BD[i].vx+=(s32)(d.x*34952.5f);BD[i].vy+=(s32)(d.y*34952.5f);}
void dmg(int i,float a,bool raw){damage(i,a,raw);}void killF(bool v){kill(v);}void healF(float a){if(!alive)return;lowest=lowest+a>100?100:lowest+a;health=health+a>lowest?lowest:health+a;}
void reviveF(float h){alive=true;health=lowest=h;arteries=0;stressv=.7f;bpm=130;connectivity();}void reconnect(){connectivity();}
static const float XBK=1/65536.f;void stainL(int i,int L,F2 l,float d,u32 c,float a){c=bloodMap(opt.body,c);limbTint(i,L,M_Soft,fv(l),0,qf(d*4.f),c15(c),al32(a));}
void segL(int i,int L,F2 a,F2 b,float w,u32 c,float al){c=bloodMap(opt.body,c);limbSeg(i,fv(a),fv(b),qf(w*.5f),L,c15(c),al32(al),0);}
void cutL(int i,int L,F2 a,F2 b,float w,float pr){if(fl2(b-a)<1.6e-5f&&pr<1){if(!CH(pr))return;pr=1;}limbSeg(i,fv(a),fv(b),qf(w*.55f),0,0,0,L&3,(int)(pr*256));}
void sprayL(int i,F2 l,float s,int L){limbSpray(i,fv(l),M_SplatterSmallSpray01,6,qf(s*.8f),rang(),L);}
void gauzeL(int i,F2 a,F2 b,float w){limbSeg(i,fv(a),fv(b),qf(w*.55f),7,RGBf(.5f,.47f,.4f),26,0);limbSeg(i,fv(a),fv(b),qf(w*.47f),7,RGBf(.93f,.9f,.82f),30,0,190);}
void washL(int i,F2 a,F2 b,float w){limbClean(i,fv(a),fv(b),qf(w*.5f));}
void stainW(F2 w,float d,u32 c,float a){if(skyAt(qf(w.y)))return;c=bloodMap(opt.body,c);canTint(M_Soft,fv(w),0,qf(d*4.f),c15(c),al32(a));}
void segW(F2 a,F2 b,float w,u32 c,float al){if(skyAt(qf(a.y)))return;canSeg(fv(a),fv(b),qf(w*.5f),c15(c),al32(al));}void washW(F2 a,F2 b,float w){canClean(fv(a),fv(b),qf(w*.5f));}
void splatW(int k,F2 w,float a,float b,float rot){static const u8 S[4]={M_SplatterSmallSpray01,M_SplatterLargeSpray01,M_SplatterFineSpraySmall01,M_SplatterDirSprayMed01},N[4]={6,6,6,4};splat(S[k],N[k],fv(w),qf(a),qf(b),ra(rot));}
static int glyphI(char c){return c>='A'&&c<='Z'?c-'A':c>='0'&&c<='9'?26+c-'0':c=='!'?36:c=='?'?37:38;}
void glyphAt(F2 w,float size,char c,int mode,u32 col){int m=M_GLYPH+glyphI(c);s32 sc=qf(size*1.7f);V W=fv(w);bool on=false;for(int i=0;i<MAXP;i++)if(nearP(i,W,qf(size*.5f))){V l=lptS(i,W);if(inside(P[i],l,FX(.01)))on=true;if(mode==1){limbTint(i,3,m,l,-bang(i),sc*9/8,RGBf(.4f,.02f,.02f),16);limbErase(i,3,m,l,-bang(i),sc);}else limbTint(i,7,m,l,-bang(i),sc,c15(col),30);}
	if(!on)canTint(m,W,0,sc,mode==1?0x8421:c15(col),mode==1?26:30);}
void puffF(F2 p,F2 v,float life,float s0,float s1,u32 c,float al,bool add){if(!add)c=bloodMap(opt.body,c);puff(fv(p),fv(v),(int)(life*60)+1,qf(s0),qf(s1),c15(c),al31(al),PUFF);}
void dropF(F2 p,F2 v,float z,float vz,float liq,float,int kind){dropNew(fv(p),fv(v),qf(z),qf(vz),liq,kind);}void junkF(int s,F2 p){casing(s,fv(p));}
int bleedF(int i,F2 a,F2 b,float life,float rate){return bleedNew(i,fv(a),fv(b),life,rate);}
void arteryF(int i,F2 l,float a0,float a1,float life,float rate){int b=bleedF(i,l-F2{.008f,0},l+F2{.008f,0},life,rate);if(b>=0){Bleeder&q=B[b];q.f0=.3f;q.f1=2.2f;q.d0=ra(a0);q.d1=ra(a1);q.vz0=FX(.8);q.vz1=FX(3);q.minr=.3f;}}
float bleedRateF(){static float s;static u32 f=~0u;if(f==frame)return s;f=frame;if(frame&3)return s;s=0;for(int i=0;i<MAXB;i++)if(B[i].used&&P[B[i].piece].conn){float k=B[i].life/B[i].max;s+=B[i].rate*(B[i].minr+(1-B[i].minr)*k);}return s;}
int bleedStop(int i,F2 l,float r){int n=0;V c=fv(l);for(int b=0;b<MAXB;b++)if(B[b].used&&B[b].piece==i&&vlen(V{(B[b].a.x+B[b].b.x)/2,(B[b].a.y+B[b].b.y)/2}-c)<qf(r)+vlen(B[b].a-B[b].b)/2){B[b].used=false;n++;}return n;}
bool vitalF(int i,F2 l,F2 w,float r){return vitalAt(i,fv(l),fv(w),qf(r));}void stabF(F2 p,float a,float w,float d,bool big){stabAt(fv(p),ra(a),qf(w),d,big);}void bulletF(F2 p,float k){bulletAt(fv(p),qf(k));}int slashF(F2 a,F2 b,float th,float f){return cutLine(fv(a),fv(b),qf(th),qf(f),true);}
bool kUsed(int k){return K[k].used;}int kType(int k){return K[k].type;}F2 kPos(int k){return vf(wpt(K[k].a,K[k].la));}int kA(int k){return K[k].a;}int kB(int k){return K[k].b;}float&kStr(int k){return K[k].str;}void kDel(int k){linkDel(k);}void tearF(int k){tear(k);}
int kNail(int i,F2 w,int def){if(!P[i].used)return -1;V W=fv(w);int k=linkNew(LK_NAIL,i,lpt(i,W),-1,W);if(k<0)return k;K[k].def=def;K[k].ang=rx(-1250,1250);linkBuild(k);return k;}
void ropeHit(F2 p,float r){V c=fv(p);for(int i=0;i<MAXK-1;i++)if(K[i].used&&K[i].type==LK_ROPE)for(int j=0;j<8;j++)if(vlen(K[i].v[j]-c)<qf(r)){linkDel(i);break;}}
void pXform(int i,F2 pv,float dt,F2 d){Body&q=BD[i];V c=fv(pv),r=bpos(i)-c,e=fv(d);q.th+=(u32)(s32)(dt*683565275.6f);q.s=qsin(q.th);q.c=qsin(q.th+0x40000000u);u16 A=ra(dt);s32 cs=fcos(A),sn=fsin(A);q.x=(c.x+mq(r.x,cs)-mq(r.y,sn)+e.x)<<8;q.y=(c.y+mq(r.x,sn)+mq(r.y,cs)+e.y)<<8;}
bool sewF(int a,F2 la,int b,F2 lb,bool glue){ // same limb: back in place. neighbouring limbs: the old joint. anything else: a strong thread
	int la_=P[a].limb,lb_=P[b].limb;for(int k=0;k<MAXK-1;k++)if(K[k].used&&(K[k].type==LK_LIMB||K[k].group==77)&&((K[k].a==a&&K[k].b==b)||(K[k].a==b&&K[k].b==a)))return false;
	if(la_==lb_){V m={(P[a].c.x+P[b].c.x)/2,(P[a].c.y+P[b].c.y)/2};joinAt(a,vf(m),b,vf(m),true,0);int k=linkNew(LK_SPIKE,a,m,b,m);if(k<0)return false;K[k].group=77;linkBuild(k);return true;}
	for(int j=0;j<16;j++){const JointD&J=JNT[j];int c=-1,p=-1;if(J.child==la_&&J.parent==lb_){c=a;p=b;}else if(J.child==lb_&&J.parent==la_){c=b;p=a;}if(c<0)continue;V jc=HK(J.child,VF(J.a)),jp=HK(J.parent,VF(J.b));if(!inside(P[c],jc,FX(.06))||!inside(P[p],jp,FX(.06)))break;
		joinAt(c,vf(jc),p,vf(jp),true,(J.lo+J.hi)*.5f/1048576.f);int k=linkNew(LK_LIMB,c,jc,p,jp);if(k<0)return false;K[k].def=j;linkBuild(k);return true;}
	V A=fv(la),Bv=fv(lb);joinAt(a,la,b,lb,false,0);int k=linkNew(LK_STAPLE,a,A,b,Bv);if(k<0)return false;K[k].group=77;if(glue)K[k].def=9;linkBuild(k);return true;}
void sprF(int id,F2 p,float rot,float sx,float sy,u32 c,float al){s32 k=SPRK[id]<<8;spr(id,fv(p),ra(rot),(s32)(sx*k),(s32)(sy*k),c==0xffffff?0x7fff:c15(c),al31(al));}
void discF(F2 p,float dx,float dy,float rot,u32 c,float al){fxs(X_Disc,fv(p),ra(rot),qf(dx),qf(dy),c15(c),al31(al));}
void softF(F2 p,float d,u32 c,float al,bool){fxs(X_Soft,fv(p),0,qf(d),qf(d),c15(c),al31(al));}
void ringF(F2 p,float d,u32 c,float al){fxs(X_Ring,fv(p),0,qf(d),qf(d),c15(c),al31(al));}void lineF(F2 a,F2 b,float w,u32 c,float al){line(fv(a),fv(b),qf(w),c15(c),al31(al));}
void glyphF(F2 p,float size,char c,u32 col,float al){(void)c;fxs(X_Glyph,fv(p),0,qf(size*1.11f),qf(size*1.11f),c15(col),al31(al));}
void sndF(int id,float v,float pv,float x,float pitch){snd(id,v,pv,qf(x),pitch);}void loopF(int ch,int id,float v,float pitch){sndLoop(LP_X0+ch,id,v,pitch);}
// strips of skin: a 64x24 picture each, uploaded behind the fx sheet during vblank
u16 SHT[6][64*24];static float shL[6];void sheetPoly(int k,const V*p,s32 u0,s32 u1,u16 c);
void sheetTex(int k,int l,F2 a,F2 u,float L,float w){const LimbD&D=LIMB[l];shL[k]=L;V A=fv(a),U=fv(u),N={-U.y,U.x};s32 sl=qf(L/64),sw=qf(w/24);for(int y=0;y<24;y++){s32 c=sw*(12-y)-sw/2;V q=A+c*N+(sl/2)*U,d=sl*U;for(int x=0;x<64;x++,q=q+d){int X=D.ax+(mq(q.x-(D.bx>>4),LSX[l])>>8),Y=D.ay+(mq(q.y-(D.by>>4),LSC[l])>>8);u32 v=X<D.ax||Y<D.ay||X>=D.ax+D.aw||Y>=D.ay+D.ah?0:SKIN0[Y*AW+X];if(v&0x8000){bool e=y<1||y>22||x<1||x>62;if(e)v=0x8000|11|1<<5|1<<10;}SHT[k][y*64+x]=v;}}
	DC_FlushRange(SHT[k],sizeof SHT[k]);sheetDirty(k);}
void sheetQuad(int k,F2 a0,F2 b0,F2 a1,F2 b1,float s0,float s1,u32 c){V p[4]={fv(a0),fv(b0),fv(b1),fv(a1)};float f=1023.f/shL[k];sheetPoly(k,p,(s32)(s0*f),(s32)(s1*f),c15(c));}
void wallsF(float d){wallIn=qf(d);}
void rectF(F2 a,F2 b,u32 c,float al){fxs(X_White,fv(.5f*(a+b)),0,qf(b.x-a.x),qf(b.y-a.y),c15(c),al31(al));}
void restF(int l,F2&p,float&r){const LimbD&L=LIMB0[l];const float k=1/1048576.f;p={L.x*k,L.y*k};r=L.rot*k;}
void limbF(int l,F2 p,float rot,float kx,float ky,u32 c){const LimbD&L=LIMB[l];const float q=1/1048576.f;float x0=L.bx*q*kx,y0=L.by*q*ky,x1=x0+L.aw*256.f/LSX[l]*kx,y1=y0+L.ah*256.f/LSC[l]*ky;u16 A=ra(rot);float cs=fcos(A)*Q1,sn=fsin(A)*Q1,X[4]={x0,x1,x1,x0},Y[4]={y0,y0,y1,y1};V v[4];for(int i=0;i<4;i++)v[i]=fv({p.x+X[i]*cs-Y[i]*sn,p.y+X[i]*sn+Y[i]*cs});bodyQuad(l,v,c==0xffffff?0x7fff:c15(c));}
void bubbleF(F2 p,int id,float al){int n=(opt.it?BUB_N:0)+id;pageQuad(BUB_PG+(n>>2),0,(n&3)*16,64,15,fv(p),al31(al));}
void pGet(int i,float&x,float&y,float&a){F2 p=pPos(i);x=p.x;y=p.y;a=pAng(i);}void pPut(int i,float x,float y,float a){Body&q=BD[i];q.x=qf(x)<<8;q.y=qf(y)<<8;q.th=(u32)ra(a)<<16;q.s=qsin(q.th);q.c=qsin(q.th+0x40000000u);}
// ---- gravity, moving nails, the grave, spare limbs
void gravF(float k){gravQ=k>.5f?714:0;}void kMove(int k,F2 w){if(!K[k].used||K[k].b>=0)return;V W=fv(w);K[k].lb=W;PK[k].bx=W.x<<8;PK[k].by=W.y<<8;}
void pitF(float x,float w,float d){pitXq=qf(x);pitWq=qf(w);pitDq=d>.001f?qf(d):0;}
int spawnF(int l,F2 p,float rot,float sc){if(nPieces>=MAXP-2)return -1;int k=pieceNew();if(k<0)return k;const LimbD&L=LIMB[l];Piece&q=P[k];s32 sq=qf(sc);q.limb=l;q.conn=false;q.np=L.n;for(int j=0;j<L.n;j++)q.p[j]={mq(L.p[j].x>>4,sq),mq(L.p[j].y>>4,sq)};s32 x0=L.bx>>4,y0=L.by>>4,x1=x0+idiv64((s64)L.aw<<24,LSX[l]),y1=y0+idiv64((s64)L.ah<<24,LSC[l]);q.nr=4;q.r[0]={x0,y0};q.r[1]={x1,y0};q.r[2]={x1,y1};q.r[3]={x0,y1};
	Body&b=BD[k];b.th=(u32)ra(rot)<<16;b.s=qsin(b.th);b.c=qsin(b.th+0x40000000u);setShape(k,true);b.x=qf(p.x)<<8;b.y=qf(p.y)<<8;return k;}
bool jointF(int c,int p,F2&a,F2&b){for(int j=0;j<16;j++){const JointD&J=JNT[j];if(J.child==c&&J.parent==p){a=vf(HK(c,VF(J.a)));b=vf(HK(p,VF(J.b)));return true;}if(J.child==p&&J.parent==c){a=vf(HK(c,VF(J.b)));b=vf(HK(p,VF(J.a)));return true;}}return false;}
// ---- microphone
alignas(32) static s16 micB[1024];static bool micUp;bool micOpen(bool on){if(on==micUp)return true;if(!on){soundMicOff();micUp=false;return true;}memset(micB,0,sizeof micB);DC_FlushRange(micB,sizeof micB);if(soundMicRecord(micB,sizeof micB,MicFormat_12Bit,8000,0)<0)return false;micUp=true;return true;}
float micF(){static float r;static u8 t;if(!micUp)return 0;if(++t&3)return r;DC_InvalidateRange(micB,sizeof micB);s32 m=0;for(int i=0;i<1024;i+=8)m+=micB[i];m>>=7;u32 s=0;for(int i=0;i<1024;i+=8)s+=ab(micB[i]-m)>>2;r=(s>>7)*(4/7000.f);if(r>1)r=1;return r;}
// ---- undo: two snapshots in memory, the painted layers are copied a slice per frame
struct Snap{Piece p[MAXP];Link k[MAXK];Spike sp[MAXS];Drop d[MAXD];Bleeder b[MAXB];Body bd[MAXP+1];PLink pk[MAXK];float g[8];u8 xb[15000];int xn;Opt o;int left;u16 lay[3][AW*AH];u16 can[256*192];};static Snap*SNP[2];static int snC=-1;
bool undoSave(int n){Snap*&S=SNP[n];if(!S)S=(Snap*)malloc(sizeof(Snap));if(!S)return false;S->xn=xState(S->xb,sizeof S->xb,true);if(S->xn<=0)return false;S->o=opt;float g[8]={health,lowest,bpm,stressv,timeNow,(float)alive,(float)arteries,(float)wrists};memcpy(S->g,g,sizeof g);memcpy(S->p,P,sizeof P);memcpy(S->k,K,sizeof K);memcpy(S->sp,SP,sizeof SP);memcpy(S->d,D,sizeof D);memcpy(S->b,B,sizeof B);memcpy(S->bd,BD,sizeof BD);memcpy(S->pk,PK,sizeof PK);S->left=20;snC=n;return true;}
bool undoBusy(){return snC>=0;}void undoSlice(){if(snC<0)return;Snap*S=SNP[snC];int i=--S->left;if(i>=8){i-=8;int l=i>>2,q=i&3;memcpy(S->lay[l]+q*AW*(AH/4),LAY[l]+q*AW*(AH/4),AW*(AH/4)*2);}else memcpy(S->can+i*256*24,CANVAS+i*256*24,256*24*2);if(!S->left)snC=-1;}
void undoFree(){for(auto&s:SNP){free(s);s=0;}snC=-1;}
bool undoLoad(int n){Snap*S=SNP[n];if(!S||S->left)return false;if(S->o.body!=opt.body||S->o.head!=opt.head||S->o.room!=opt.room||S->o.clothes!=opt.clothes||S->o.skin!=opt.skin)return false;snC=-1;toolCancel();toolsReset();worldReset(false);paintClear();memcpy(P,S->p,sizeof P);memcpy(K,S->k,sizeof K);memcpy(SP,S->sp,sizeof SP);memcpy(D,S->d,sizeof D);memcpy(B,S->b,sizeof B);memcpy(BD,S->bd,sizeof BD);memcpy(PK,S->pk,sizeof PK);
	for(int l=0;l<3;l++)memcpy(LAY[l],S->lay[l],sizeof LAY[l]);DC_FlushRange(S->can,sizeof S->can);dmaCopyWords(3,S->can,CANVAS,sizeof S->can);const float*g=S->g;health=g[0];lowest=g[1];bpm=g[2];stressv=g[3];timeNow=g[4];alive=g[5]>0;arteries=(int)g[6];wrists=(u8)g[7];nPieces=nLinks=nDrops=0;for(int i=0;i<MAXP;i++)if(P[i].used){nPieces++;setShape(i,false);}for(int i=0;i<MAXK;i++)if(K[i].used)nLinks++;for(int i=0;i<MAXD;i++)if(D[i].used)nDrops++;PK[MAXK-1].on=0;xState(S->xb,S->xn,false);ordDirty=true;
	for(int i=0;i<AW*AH;i++){u32 c=LAY[0][i];if(!(c&0x8000)){c=LAY[1][i];if(!(c&0x8000))c=LAY[2][i];}COMP[i]=c;}dirty0=0;dirty1=AH;return true;}
F2 focusF(){return vf(focusPoint());}
// ---- skin: original texture + tone + clothes + photo
void skinCompose(const u16*face){
	u32 h=1;float du=3.f/headK()/FACE_W;static BPix row[3*100];const int body=opt.body%BO_N;static const u16*const S0[3]={asSkin,asMuscle,asBone};u16*const DS_[3]={SKIN0,MUS0,BON0};
	if(body==BO_MAN){memcpy(MUS0,asMuscle,sizeof MUS0);memcpy(BON0,asBone,sizeof BON0);}
	for(int l=0;l<17;l++){const LimbD&L=LIMB0[l];bool hd=l==L_HEAD;const float ip=hd?1/(144*(HEAD_TSq/65536.f)):1/144.f;const float bx=L.bx/1048576.f,by=L.by/1048576.f;
		static float C5[32];if(!C5[31])for(int i=0;i<32;i++)C5[i]=(float)(i*263>>5);auto src=[&](int k,int x,int y){u32 v=S0[k][(L.ay+y)*AW+L.ax+x];if(!(v&0x8000))return BPix{0,0,0,0};return BPix{C5[v&31],C5[v>>5&31],C5[v>>10&31],1.f};};
		for(int y=0;y<L.ah;y++){float ly=by+(y+.5f)*ip;if(body!=BO_MAN)bodyRow(body,l,L.aw,L.ah,bx,by,1/ip,L.y/1048576.f,y,src,row);for(int x=0;x<L.aw;x++){int k=(L.ay+y)*AW+L.ax+x,r,g,b;h=h*1103515245+12345;
			if(body==BO_MAN){u32 v=asSkin[k];if(!(v&0x8000)){SKIN0[k]=0;continue;}r=(v&31)*263>>5;g=(v>>5&31)*263>>5;b=(v>>10&31)*263>>5;}
			else{for(int e=1;e<3;e++){const BPix&c=row[e*L.aw+x];DS_[e][k]=c.a<.5f?0:((int)c.r>>3)|((int)c.g>>3)<<5|((int)c.b>>3)<<10|0x8000;}const BPix&c=row[x];if(c.a<.5f){SKIN0[k]=0;continue;}r=(int)c.r;g=(int)c.g;b=(int)c.b;}
			if(!opt.clothes||!clothPix(l,bx+(x+.5f)*ip,ly,r,g,b,h>>16)){if(opt.skin)skinTone(r,g,b);if(hd&&face&&opt.face)faceMix(face,(x+.5f-FACE_X0)/FACE_W,1-(y+.5f-FACE_Y0)/FACE_H,du,FACEM[y*L.aw+x],r,g,b);}
			int dt=body==BO_MAN?0:(int)((h>>18)&7)-3;r+=dt;g+=dt;b+=dt;if(r<0)r=0;if(g<0)g=0;if(b<0)b=0;if(r>255)r=255;if(g>255)g=255;if(b>255)b=255;SKIN0[k]=(r>>3)|(g>>3)<<5|(b>>3)<<10|0x8000;}}}
	skinDirty=true;}
void roomApply(int kind){if(kind>=3){const u8*b=asRooms+(kind-3)*(512+49152);const u16*pl=(const u16*)b;for(int i=0;i<49152;i++)ROOM[i]=pl[b[512+i]]|0x8000;return;}for(int y=0,k=0;y<192;y++)for(int x=0;x<256;x++,k++){u32 v=asRoom[k];if(kind&&x>=6&&x<250&&y>=6&&y<183){int r=(v&31)*263>>5,g=(v>>5&31)*263>>5,b=(v>>10&31)*263>>5;roomPix(kind,x,y,72,r,g,b);v=(r>>3)|(g>>3)<<5|(b>>3)<<10|0x8000;}ROOM[k]=v;}}
// ---- saved scene: raw state of the engine and the painted surfaces
#include <stdio.h>
static bool blk(FILE*f,void*p,u32 n,bool w){return (w?fwrite(p,1,n,f):fread(p,1,n,f))==n;}
bool sceneIO(const char*path,bool sv){
	FILE*f=fopen(path,sv?"wb":"rb");if(!f)return false;static u8 xb[15000];int xn=0;if(sv){paintFlush(cpuGetTiming(),0x7fffffff);xn=xState(xb,sizeof xb,true);}
	u32 hd[8]={0x33534754,(u32)sizeof P,(u32)sizeof K,(u32)sizeof D,(u32)sizeof B,(u32)sizeof BD,(u32)sizeof PK,(u32)xn},h2[8];memcpy(h2,hd,sizeof hd);Opt o=opt;float g[8]={health,lowest,bpm,stressv,timeNow,(float)alive,(float)arteries,(float)wrists};
	bool ok=blk(f,h2,sizeof h2,sv);if(!sv&&ok)ok=!memcmp(h2,hd,28)&&h2[7]>0&&h2[7]<=sizeof xb;if(!ok){fclose(f);return false;}ok=blk(f,&o,sizeof o,sv)&&blk(f,g,sizeof g,sv);if(!ok){fclose(f);return false;}
	if(!sv){Opt n=opt;opt=o;opt.it=n.it;opt.mute=n.mute;opt.voice=n.voice;opt.zoom=n.zoom;opt.nocrow=n.nocrow;toolCancel();toolsReset();worldReset(false);paintClear();xn=h2[7];}
	ok&=blk(f,P,sizeof P,sv)&&blk(f,K,sizeof K,sv)&&blk(f,SP,sizeof SP,sv)&&blk(f,D,sizeof D,sv)&&blk(f,B,sizeof B,sv)&&blk(f,BD,sizeof BD,sv)&&blk(f,PK,sizeof PK,sv)&&blk(f,xb,xn,sv);
	for(int l=0;l<3;l++)ok&=blk(f,LAY[l],sizeof LAY[l],sv);static u16 ln[2048];for(int i=0;i<24;i++){if(sv)memcpy(ln,CANVAS+i*2048,4096);ok&=blk(f,ln,4096,sv);if(!sv){DC_FlushRange(ln,4096);dmaCopyWords(3,ln,CANVAS+i*2048,4096);}}
	if(!sv){health=g[0];lowest=g[1];bpm=g[2];stressv=g[3];timeNow=g[4];alive=g[5]>0;arteries=(int)g[6];wrists=(u8)g[7];nPieces=nLinks=nDrops=0;for(int i=0;i<MAXP;i++)if(P[i].used){nPieces++;setShape(i,false);}for(int i=0;i<MAXK;i++)if(K[i].used)nLinks++;for(int i=0;i<MAXD;i++)if(D[i].used)nDrops++;PK[MAXK-1].on=0;xState(xb,xn,false);ordDirty=true;
		for(int i=0;i<AW*AH;i++){u32 c=LAY[0][i];if(!(c&0x8000)){c=LAY[1][i];if(!(c&0x8000))c=LAY[2][i];}COMP[i]=c;}dirty0=0;dirty1=AH;}
	return fclose(f)==0&&ok;}

#include "net_nds.inl"
