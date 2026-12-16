// 3DS side of extra.h (included at the end of world.cpp, so it can reach the engine's internals)
#include <malloc.h>
float X_REST[17];extern const float X_W=HW-WALL,X_FL=-HH+FLOORH,X_CE=HH-WALL;extern const int X_NP=MAXP,X_NK=MAXLINK;
bool pUsed(int i){return P[i].used;}int pLimb(int i){return P[i].limb;}bool pConn(int i){return P[i].conn;}float pMass(int i){return P[i].b->GetMass();}float pRad(int i){return P[i].rad;}float pAng(int i){return P[i].b->GetAngle();}
F2 pPos(int i){return f2(P[i].b->GetWorldCenter());}F2 pVel(int i){return f2(P[i].b->GetLinearVelocity());}
F2 l2w(int i,F2 l){return f2(wpt(i,bv(l)));}F2 w2l(int i,F2 w){return f2(lpt(i,bv(w)));}
bool pIn(int i,F2 l,float tol){return inside(P[i].p,P[i].np,bv(l),tol);}bool pNear(int i,F2 w,float r){return P[i].used&&(lpt(i,bv(w))-P[i].c).Length()<P[i].rad+r;}
F2 pRnd(int i){const Piece&q=P[i];int a=rand()%q.np;float s=rf(0,1),u=rf(0,1);b2Vec2 v=q.c+(sqrtf(u)*.92f)*((1-s)*q.p[a]+s*q.p[(a+1)%q.np]-q.c);return f2(v);}
int pickF(F2 w,float tol){return pick(bv(w),tol);}void pDel(int i){pieceDel(i);}
void pPush(int i,F2 w,F2 j){P[i].b->ApplyLinearImpulse(bv(j),bv(w),true);}void pSpin(int i,float d){P[i].b->SetAngularVelocity(P[i].b->GetAngularVelocity()+d);}void pAdd(int i,F2 d){P[i].b->SetLinearVelocity(P[i].b->GetLinearVelocity()+bv(d));}
void dmg(int i,float a,bool raw){damage(i,a,raw);}void killF(bool v){kill(v);}void healF(float a){if(!alive)return;lowest=b2Min(100.f,lowest+a);health=b2Min(health+a,lowest);}
void reviveF(float h){alive=true;health=lowest=h;arteries=0;stressv=.7f;bpm=130;connectivity();}void reconnect(){connectivity();}
void stainL(int i,int L,F2 l,float d,u32 c,float a){c=bloodMap(opt.body,c);limbStamp(i,L,S_SoftDot,bv(l),0,d,rgbA(c,a),B_ATOP);}
static V2f lp2(int i,F2 a){return apx(P[i].limb,bv(a));}
void segL(int i,int L,F2 a,F2 b,float w,u32 c,float al){c=bloodMap(opt.body,c);V2f p=lp2(i,a),q=lp2(i,b);float k=LPPU[P[i].limb];for(int s=0;s<3;s++)if(L>>s&1){gList(LS_SKIN+s);gScissor(P[i].limb);gLine(p.x,p.y,q.x,q.y,w*k,rgbA(c,al),B_ATOP);}gList(LS_WORLD);}
void cutL(int i,int L,F2 a,F2 b,float w,float pr){float k=LPPU[P[i].limb];if(fl(b-a)<.004f){if(pr<1&&!chance(pr))return;float s=w/(SPRITES[S_StencilSmallRound].ww);limbStamp(i,L,S_StencilSmallRound,bv(a),rf(0,6.28f),s*1.5f,0xffffffff,B_ERASE);return;}
	V2f p=lp2(i,a),q=lp2(i,b);for(int s=0;s<3;s++)if(L>>s&1){gList(LS_SKIN+s);gScissor(P[i].limb);gLine(p.x,p.y,q.x,q.y,w*k*1.15f,col(1,1,1,pr),B_ERASE);}gList(LS_WORLD);}
void sprayL(int i,F2 l,float s,int L){limbSpray(i,bv(l),S_SplatterSmallSpray01,6,s*.8f,rf(0,6.28f),L);}
static float uG;
void gauzeL(int i,F2 a,F2 b,float w){float f0,f1;nextU(uG,fl(b-a),SPRITES[S_GauzeStroke].ww,f0,f1);limbStroke(i,7,S_GauzeStroke,bv(a),bv(b),w*1.05f,f0,f1,col(.50f,.47f,.40f,.75f),B_ATOP);limbStroke(i,7,S_GauzeStroke,bv(a),bv(b),w,f0,f1,col(.93f,.90f,.82f,1),B_ATOP);}
void washL(int i,F2 a,F2 b,float w){float f0,f1;nextU(uG,fl(b-a),SPRITES[S_SpongeStroke].ww,f0,f1);limbStroke(i,7,S_SpongeStroke,bv(a),bv(b),w,f0,f1,0xffffffff,B_ATOP,M_CLEAN);}
void stainW(F2 w,float d,u32 c,float a){c=bloodMap(opt.body,c);canvasStamp(S_SoftDot,bv(w),0,d,d,rgbA(c,a));}
void segW(F2 a,F2 b,float w,u32 c,float al){V2f p=cpx(bv(a)),q=cpx(bv(b));gList(LS_CANVAS);gLine(p.x,p.y,q.x,q.y,w*ROOM_PPU,rgbA(c,al));gList(LS_WORLD);}
void washW(F2 a,F2 b,float w){float f0,f1;nextU(uG,fl(b-a),SPRITES[S_SpongeStroke].ww,f0,f1);V2f p=cpx(bv(a)),q=cpx(bv(b));gList(LS_CANVAS);gStroke(S_SpongeStroke,M_CLEAN,p.x,p.y,q.x,q.y,w*ROOM_PPU,f0,f1,0xffffffff,B_ATOP);gList(LS_WORLD);}
void splatW(int k,F2 w,float a,float b,float rot){static const int S[4]={S_SplatterSmallSpray01,S_SplatterLargeSpray01,S_SplatterFineSpraySmall01,S_SplatterDirSprayMed01},N[4]={6,6,6,4};splat(S[k],N[k],bv(w),a,b,rot);}
static void glyphQuad(V2f c,float ux,float uy,float px,char ch,u32 color,int mode,int blend){const GlyphDef&g=FONT1[(u8)ch];if(!g.w)return;float s=px/18.f,hw=g.w*s/2,hh=g.h*s/2;V2f p[4]={{c.x-ux*hw+uy*hh,c.y-uy*hw-ux*hh},{c.x+ux*hw+uy*hh,c.y+uy*hw-ux*hh},{c.x+ux*hw-uy*hh,c.y+uy*hw+ux*hh},{c.x-ux*hw-uy*hh,c.y-uy*hw+ux*hh}};gQuad(TX_UI,mode,blend,p,g.x/256.f,g.y/256.f,(g.x+g.w)/256.f,(g.y+g.h)/256.f,color);}
void glyphAt(F2 w,float size,char ch,int mode,u32 c){bool on=false;for(int i=0;i<MAXP;i++)if(pNear(i,w,size*.5f)){const b2Rot&r=P[i].b->GetTransform().q;V2f a=lp2(i,w2l(i,w));float k=LPPU[P[i].limb];if(pIn(i,w2l(i,w),.01f))on=true;
		for(int s=0;s<3;s++){if(mode==1&&s==2)break;gList(LS_SKIN+s);gScissor(P[i].limb);if(mode==1&&s==0)glyphQuad(a,r.c,-r.s,size*k*1.12f,ch,col(.4f,.02f,.02f,.5f),M_ALPHA,B_ATOP);glyphQuad(a,r.c,-r.s,size*k,ch,mode==1?(s?col(1,1,1,.55f):0xffffffff):rgbA(c,.92f),M_ALPHA,mode==1?B_ERASE:B_ATOP);}gList(LS_WORLD);}
	if(!on){V2f a=cpx(bv(w));gList(LS_CANVAS);glyphQuad(a,1,0,size*ROOM_PPU,ch,mode==1?col(.02f,.02f,.02f,.8f):rgbA(c,.92f),M_ALPHA,B_PREMUL);gList(LS_WORLD);}}
void puffF(F2 p,F2 v,float life,float s0,float s1,u32 c,float al,bool add){if(!add)c=bloodMap(opt.body,c);for(int i=0;i<MAXPUFF;i++)if(!F[i].used){puff(bv(p),bv(v),life,s0,s1,(c>>16&255)/255.f,(c>>8&255)/255.f,(c&255)/255.f,al,S_Puff01+rand()%3);F[i].add=add;return;}}
void dropF(F2 p,F2 v,float z,float vz,float liq,float w,int kind){dropNew(bv(p),bv(v),z,vz,liq,w,kind);}void junkF(int s,F2 p){casing(s,bv(p));}
int bleedF(int i,F2 a,F2 b,float life,float rate){return bleedNew(i,bv(a),bv(b),life,rate,.007f);}
void arteryF(int i,F2 l,float a0,float a1,float life,float rate){int b=bleedF(i,l-F2{.008f,0},l+F2{.008f,0},life,rate);if(b>=0){B[b].f0=.3f;B[b].f1=2.2f;B[b].d0=a0;B[b].d1=a1;B[b].vz0=.8f;B[b].vz1=3;B[b].minr=.3f;}}
float bleedRateF(){float s=0;for(int i=0;i<MAXBLEED;i++)if(B[i].used&&P[B[i].piece].conn){float k=B[i].life/B[i].max;s+=B[i].rate*(B[i].minr+(1-B[i].minr)*k);}return s;}
int bleedStop(int i,F2 l,float r){int n=0;for(int b=0;b<MAXBLEED;b++)if(B[b].used&&B[b].piece==i&&(.5f*(B[b].a+B[b].b)-bv(l)).Length()<r+.5f*(B[b].a-B[b].b).Length()){B[b].used=false;n++;}return n;}
bool vitalF(int i,F2 l,F2 w,float r){return vitalAt(i,bv(l),bv(w),r);}void stabF(F2 p,float a,float w,float d,bool big){stabAt(bv(p),a,w,d,big);}void bulletF(F2 p,float k){bulletAt(bv(p),k);}int slashF(F2 a,F2 b,float th,float f){return cutLine(bv(a),bv(b),th,f,true);}
bool kUsed(int k){return K[k].used;}int kType(int k){return K[k].type;}F2 kPos(int k){return f2(wpt(K[k].a,K[k].la));}int kA(int k){return K[k].a;}int kB(int k){return K[k].b;}float&kStr(int k){return K[k].str;}void kDel(int k){linkDel(k);}void tearF(int k){tear(k);}
int kNail(int i,F2 w,int def){if(!P[i].used)return -1;int k=linkNew(LK_NAIL,i,lpt(i,bv(w)),-1,bv(w));if(k<0)return k;K[k].def=def;K[k].ang=rf(-.12f,.12f);linkBuild(K[k]);return k;}
void ropeHit(F2 p,float r){for(int i=0;i<MAXLINK;i++)if(K[i].used&&K[i].type==LK_ROPE)for(int j=0;j<12;j++)if((K[i].v[j]-bv(p)).Length()<r){linkDel(i);break;}}
void pXform(int i,F2 pv,float dt,F2 d){b2Body*q=P[i].b;b2Vec2 c=bv(pv),r=q->GetPosition()-c;float cs=cosf(dt),sn=sinf(dt);q->SetTransform(c+V(r.x*cs-r.y*sn,r.x*sn+r.y*cs)+bv(d),q->GetAngle()+dt);q->SetAwake(true);}
bool sewF(int a,F2 la,int b,F2 lb,bool glue){ // same limb: back in place. neighbouring limbs: the old joint. anything else: a strong thread
	int la_=P[a].limb,lb_=P[b].limb;for(int k=0;k<MAXLINK;k++)if(K[k].used&&(K[k].type==LK_LIMB||K[k].group==77)&&((K[k].a==a&&K[k].b==b)||(K[k].a==b&&K[k].b==a)))return false;
	if(la_==lb_){b2Vec2 m=.5f*(P[a].c+P[b].c);joinAt(a,f2(m),b,f2(m),true,0);int k=linkNew(LK_SPIKE,a,m,b,m);if(k<0)return false;K[k].group=77;linkBuild(K[k]);return true;}
	for(int j=0;j<NJOINT;j++){const JointDef&J=JOINTS[j];int c=-1,p=-1;if(J.child==la_&&J.parent==lb_){c=a;p=b;}else if(J.child==lb_&&J.parent==la_){c=b;p=a;}if(c<0)continue;b2Vec2 jc=HK(J.child)*V(J.ax,J.ay),jp=HK(J.parent)*V(J.bx,J.by);if(!inside(P[c].p,P[c].np,jc,.06f)||!inside(P[p].p,P[p].np,jp,.06f))break;
		joinAt(c,f2(jc),p,f2(jp),true,(J.lo+J.hi)*.5f);int k=linkNew(LK_LIMB,c,jc,p,jp);if(k<0)return false;K[k].def=j;linkBuild(K[k]);return true;}
	joinAt(a,la,b,lb,false,0);int k=linkNew(LK_STAPLE,a,bv(la),b,bv(lb));if(k<0)return false;K[k].group=77;if(glue)K[k].def=9;linkBuild(K[k]);return true;}
void sprF(int id,F2 p,float rot,float sx,float sy,u32 c,float al){if(al>1)al=1;gSprite(id,p.x,p.y,rot,sx,sy,rgbA(c,al));}
void discF(F2 p,float dx,float dy,float rot,u32 c,float al){gSprite(S_Disc,p.x,p.y,rot,dx,dy,rgbA(c,al));}
void softF(F2 p,float d,u32 c,float al,bool add){u32 q=rgbA(c,al);if(add)q&=0xffffff;gSprite(S_SoftDot,p.x,p.y,0,d,d,q);}
void ringF(F2 p,float d,u32 c,float al){gSprite(S_Ring,p.x,p.y,0,d,d,rgbA(c,al));}void lineF(F2 a,F2 b,float w,u32 c,float al){gLine(a.x,a.y,b.x,b.y,w,rgbA(c,al));}
void glyphF(F2 p,float size,char ch,u32 c,float al){glyphQuad({p.x,p.y},1,0,size,ch,rgbA(c,al),M_ALPHA,B_PREMUL);}
void sndF(int id,float v,float pv,float x,float pitch){sndP(id,v,pv,x,pitch);}void loopF(int ch,int id,float v,float pitch){sndLoop(LP_X0+ch,id,v,pitch);}
static struct{u8 l;F2 a,u;float w;}shT[8];
void sheetTex(int k,int l,F2 a,F2 u,float,float w){shT[k]={(u8)l,a,u,w};}
void sheetQuad(int k,F2 a0,F2 b0,F2 a1,F2 b1,float s0,float s1,u32 c){auto&t=shT[k];F2 n={-t.u.y*t.w*.5f,t.u.x*t.w*.5f};F2 q0=t.a+s0*t.u,q1=t.a+s1*t.u;F2 L[4]={q0+n,q0-n,q1-n,q1+n};V2f p[4]={{a0.x,a0.y},{b0.x,b0.y},{b1.x,b1.y},{a1.x,a1.y}},v[4];for(int i=0;i<4;i++){V2f e=apx(t.l,bv(L[i]));v[i]={e.x/BODY_TEX,e.y/BODY_TEX};}gQuadUV(TX_SKIN0,M_TEX,B_PREMUL,p,v,rgbA(c,1));}
void wallsF(float d){for(int e=0;e<2;e++)if(wallB[e]){float x=(e?1:-1)*(HW-WALL+1-d);if(d<=0)x=(e?1:-1)*(HW-WALL+1.01f);b2Vec2 p=wallB[e]->GetPosition();if(fabsf(p.x-x)>.2f)wallB[e]->SetTransform(V(x,0),0);else wallB[e]->SetLinearVelocity(V((x-p.x)*60,0));}if(d>0)for(int i=0;i<MAXP;i++)if(P[i].used)P[i].b->SetAwake(true);}
void rectF(F2 a,F2 b,u32 c,float al){gRect(a.x,a.y,b.x-a.x,b.y-a.y,rgbA(c,al));}
void restF(int l,F2&p,float&r){const LimbDef&L=LIMBS0()[l];p={L.x,L.y};r=L.rot;}
void limbF(int l,F2 p,float rot,float kx,float ky,u32 c){const LimbDef&L=LIMBS[l];float x0=L.bx*kx,y0=L.by*ky,x1=x0+L.aw/LPPX[l]*kx,y1=y0+L.ah/LPPU[l]*ky,cs=cosf(rot),sn=sinf(rot);V2f q[4],u[4]={{(float)L.ax,(float)L.ay},{(float)L.ax+L.aw,(float)L.ay},{(float)L.ax+L.aw,(float)L.ay+L.ah},{(float)L.ax,(float)L.ay+L.ah}};float X[4]={x0,x1,x1,x0},Y[4]={y0,y0,y1,y1};for(int i=0;i<4;i++){q[i]={p.x+X[i]*cs-Y[i]*sn,p.y+X[i]*sn+Y[i]*cs};u[i].x/=BODY_TEX;u[i].y/=BODY_TEX;}u32 k=rgbA(c,1);gQuadUV(TX_BONE,M_TEX,B_PREMUL,q,u,k);gQuadUV(TX_MUSCLE,M_TEX,B_PREMUL,q,u,k);gQuadUV(TX_SKIN,M_TEX,B_PREMUL,q,u,k);}
extern const char*const XBUB[2][26];
void bubbleF(F2 p,int id,float al){const char*s=XBUB[opt.it?1:0][id];const float H=.13f;float w=0;u8 t[24];int n=0;for(;*s&&n<23;s++){u8 c=*s;if(c==0xC3){s++;c=(u8)*s+0x40;}t[n++]=c;}auto adv=[&](u8 c){const GlyphDef&g=FONT1[c];return (g.w?g.w+1.2f:5)*H/18.f;};for(int i=0;i<n;i++)w+=adv(t[i]);bool pt=id>=14&&id<18;float hw=w*.5f+.06f,hh=.105f;
	if(!pt){for(int e=0;e<2;e++){u32 c=e?0xffffff:0x101010;float g=e?0:.010f;discF({p.x-hw+.05f,p.y},.21f+2*g,.21f+2*g,0,c,al);discF({p.x+hw-.05f,p.y},.21f+2*g,.21f+2*g,0,c,al);rectF({p.x-hw+.05f,p.y-hh-g},{p.x+hw-.05f,p.y+hh+g},c,al);for(int k=0;k<4;k++)discF({p.x-.08f-k*.022f,p.y-hh-.004f-k*.022f},.07f-k*.014f+2*g,.06f-k*.010f+2*g,0,c,al);}}
	float x=p.x-w*.5f;for(int i=0;i<n;i++){float a=adv(t[i]);if(pt)for(int d=0;d<4;d++)glyphQuad({x+a*.5f+(d&1?.008f:-.008f),p.y+(d&2?.008f:-.008f)},1,0,H*1.15f,t[i],rgbA(0x101010,al),M_ALPHA,B_PREMUL);glyphQuad({x+a*.5f,p.y},1,0,pt?H*1.15f:H,t[i],rgbA(pt?0xffd020:0x181818,al),M_ALPHA,B_PREMUL);x+=a;}}
void pGet(int i,float&x,float&y,float&a){b2Vec2 p=P[i].b->GetPosition();x=p.x;y=p.y;a=P[i].b->GetAngle();}void pPut(int i,float x,float y,float a){P[i].b->SetTransform(V(x,y),a);}
F2 focusF(){return f2(focusPoint());}
// ---- gravity, moving nails, the grave, spare limbs
void gravF(float k){if(W){W->SetGravity(V(0,-9.81f*k));for(int i=0;i<MAXP;i++)if(P[i].used)P[i].b->SetAwake(true);}}
void kMove(int k,F2 w){Link&q=K[k];if(!q.used||q.b>=0||!q.j)return;q.lb=bv(w);const_cast<b2Vec2&>(((b2RevoluteJoint*)q.j)->GetLocalAnchorA())=q.lb;P[q.a].b->SetAwake(true);}
static void floorBuild(){if(floorB)W->DestroyBody(floorB);b2BodyDef gd;floorB=W->CreateBody(&gd);const float F=-HH+FLOORH;auto bx=[&](float x0,float x1,float top){b2PolygonShape s;s.SetAsBox((x1-x0)*.5f,1,V((x0+x1)*.5f,top-1),0);b2FixtureDef f;f.shape=&s;f.friction=.6f;f.filter.categoryBits=1;f.filter.maskBits=2;floorB->CreateFixture(&f);};
	if(pitD<=.001f)bx(-6,6,F);else{bx(-6,pitX-pitW,F);bx(pitX+pitW,6,F);bx(pitX-pitW-.5f,pitX+pitW+.5f,F-pitD);}for(int i=0;i<MAXP;i++)if(P[i].used&&P[i].b)P[i].b->SetAwake(true);}
void pitF(float x,float w,float d){if(x==pitX&&w==pitW&&d==pitD)return;pitX=x;pitW=w;pitD=d;if(W)floorBuild();}
int spawnF(int l,F2 p,float rot,float sc){if(nPieces>=MAXP-2)return -1;int k=pieceNew();if(k<0)return k;const LimbDef&L=LIMBS[l];Piece&q=P[k];q.limb=l;q.conn=false;q.np=L.n;for(int j=0;j<L.n;j++)q.p[j]=sc*V(L.p[j].x,L.p[j].y);float x1=L.bx+L.aw/LPPX[l],y1=L.by+L.ah/LPPU[l];q.nr=4;q.r[0]=V(L.bx,L.by);q.r[1]=V(x1,L.by);q.r[2]=V(x1,y1);q.r[3]=V(L.bx,y1);
	b2BodyDef bd;bd.type=b2_dynamicBody;bd.position=bv(p);bd.angle=rot;bd.angularDamping=.5f;q.b=W->CreateBody(&bd);q.b->GetUserData().pointer=k+1;setShape(q);q.b->SetTransform(bv(p)-(q.b->GetWorldCenter()-q.b->GetPosition()),rot);return k;}
bool jointF(int c,int p,F2&a,F2&b){for(int j=0;j<NJOINT;j++){const JointDef&J=JOINTS[j];if(J.child==c&&J.parent==p){a=f2(HK(c)*V(J.ax,J.ay));b=f2(HK(p)*V(J.bx,J.by));return true;}if(J.child==p&&J.parent==c){a=f2(HK(c)*V(J.bx,J.by));b=f2(HK(p)*V(J.ax,J.ay));return true;}}return false;}
// ---- microphone: loudness of the last tenth of a second
static u8*micB;static bool micUp;static const u32 MICN=0x30000;
bool micOpen(bool on){if(on==micUp)return true;if(!on){MICU_StopSampling();micExit();micUp=false;return true;}if(!micB)micB=(u8*)memalign(0x1000,MICN);if(!micB||R_FAILED(micInit(micB,MICN)))return false;micUp=true;MICU_SetGain(50);if(R_FAILED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_8180,0,micGetSampleDataSize(),true))){micOpen(false);return false;}return true;}
float micF(){if(!micUp)return 0;u32 n=micGetSampleDataSize()/2,e=micGetLastSampleOffset()/2;const s16*b=(const s16*)micB;s64 s=0;s32 m=0;for(u32 i=0;i<400;i+=4)m+=b[(e+n-1-i)%n];m/=100;for(u32 i=0;i<400;i+=4){s32 v=b[(e+n-1-i)%n]-m;s+=v*v;}float r=sqrtf(s/100.f)/9000.f;return r>1?1:r;}
// ---- undo: snapshots in memory
struct PSave;struct Snap{u32*tx[4];void*ps;Link k[MAXLINK];Spike sp[MAXSPIKE];Drop d[MAXDROP];Bleeder b[MAXBLEED];float g[8];u8 xb[20000];int xn;Opt o;};static Snap*SNP[3];
// ---- skin: original texture + tone + clothes + photo, written straight into the pristine texture
static u8*base0[3];static u16*room0;
void skinCompose(const u16*face){
	u32*d[3]={(u32*)gfxTexData(TX_SKIN0),(u32*)gfxTexData(TX_MUSCLE0),(u32*)gfxTexData(TX_BONE0)};const u32 SZ=BODY_TEX*BODY_TEX*4;for(int k=0;k<3;k++)if(!base0[k]){base0[k]=(u8*)malloc(SZ);if(!base0[k])return;memcpy(base0[k],d[k],SZ);}
	unsigned h=1;static BPix row[3*128];const int body=opt.body%BO_N;
	for(int l=0;l<NLIMB;l++){const LimbDef&L=LIMBS0()[l];bool hd=l==L_HEAD;float pp=BODY_PPU*(hd?HEAD_TS:1);auto src=[&](int k,int x,int y){u32 v=((const u32*)base0[k])[texel(L.ax+x,L.ay+y,BODY_TEX,BODY_TEX)];int a=v&255;if(!a)return BPix{0,0,0,0};float q=255.f/a;return BPix{(v>>24)*q,(v>>16&255)*q,(v>>8&255)*q,a/255.f};};
		for(int y=0;y<L.ah;y++){bodyRow(body,l,L.aw,L.ah,L.bx,L.by,pp,L.y,y,src,row);for(int x=0;x<L.aw;x++){int k=texel(L.ax+x,L.ay+y,BODY_TEX,BODY_TEX);
			for(int e=0;e<3;e++){if(e&&body==BO_MAN){d[e][k]=((const u32*)base0[e])[k];continue;}const BPix&c=row[e*L.aw+x];int a=(int)(c.a*255+.5f);if(a<=0){d[e][k]=0;continue;}int r=(int)c.r,g=(int)c.g,b=(int)c.b;
				if(!e){h=h*1103515245+12345;if(!clothPix(l,L.bx+(x+.5f)/pp,L.by+(y+.5f)/pp,r,g,b,h>>16)){skinTone(r,g,b);if(hd&&face&&opt.face)faceMix(face,(x+.5f-FACE_X0)/FACE_W,1-(y+.5f-FACE_Y0)/FACE_H,1/FACE_W,FACEM[y*L.aw+x],r,g,b);}}
				auto q=[&](int c){c=c*a/255;return(u32)(c<0?0:c>a?a:c);};d[e][k]=q(r)<<24|q(g)<<16|q(b)<<8|a;}}}}
	gfxTexReady(TX_SKIN0);gfxTexReady(TX_MUSCLE0);gfxTexReady(TX_BONE0);}
void roomApply(int kind){ // rows 0..383 of the texture are the room
	if(kind>=3){u16*d=(u16*)gfxTexData(TX_ROOM);if(!room0){room0=(u16*)linearAlloc(512*512*2);if(!room0)return;memcpy(room0,d,512*512*2);}if(R_FAILED(romfsInit()))return;char n[32];snprintf(n,32,"romfs:/room%d.bin",kind);FILE*f=fopen(n,"rb");static u16 ln[512];if(f){for(int y=383;y>=0;y--){if(fread(ln,2,512,f)!=512)break;for(int x=0;x<512;x++)d[texel(x,y,512,512)]=ln[x];}fclose(f);}romfsExit();gfxTexReady(TX_ROOM);return;}
	u16*d=(u16*)gfxTexData(TX_ROOM);if(!room0){if(!kind)return;room0=(u16*)linearAlloc(512*512*2);if(!room0)return;memcpy(room0,d,512*512*2);}const int W=(int)(WALL*ROOM_PPU),FL=(int)(FLOORH*ROOM_PPU);
	for(int y=0;y<384;y++)for(int x=0;x<512;x++){int k=texel(x,y,512,512);u16 v=room0[k];if(kind&&x>=W&&x<512-W&&y>=FL&&y<384-W){int r=(v>>11)*255/31,g=(v>>5&63)*255/63,b=(v&31)*255/31;roomPix(kind,x,383-y,128,r,g,b);v=(r>>3)<<11|(g>>2)<<5|b>>3;}d[k]=v;}gfxTexReady(TX_ROOM);}
// ---- saved scene: pieces, links, stains and the painted surfaces
struct PSave{u8 used,conn,cut,limb;int nr,np;b2Vec2 r[16],p[10];float anaes,anaesT,drug,blood,x,y,a,vx,vy,w;};
static const char*SCN="sdmc:/3ds/TortureGame2X/scena.bin";static u8*keep2;
static const int TXL[3]={TX_SKIN,TX_MUSCLE,TX_BONE},TX0[3]={TX_SKIN0,TX_MUSCLE0,TX_BONE0};
bool sceneSave(){
	FILE*f=fopen(SCN,"wb");if(!f)return false;static u8 xb[20000];int xn=xState(xb,sizeof xb,true);u32 hd[6]={0x33544754,(u32)sizeof(PSave),(u32)sizeof(Link),(u32)sizeof(Drop),(u32)sizeof(Bleeder),(u32)xn};bool ok=xn>0&&fwrite(hd,4,6,f)==6&&fwrite(&opt,sizeof opt,1,f)==1;
	float g[8]={health,lowest,bpm,stressv,timeNow,(float)alive,(float)arteries,(float)wrists};ok=ok&&fwrite(g,4,8,f)==8;
	for(int i=0;i<MAXP&&ok;i++){PSave s;memset(&s,0,sizeof s);const Piece&q=P[i];if(q.used){s={1,q.conn,q.cut,q.limb,q.nr,q.np};memcpy(s.r,q.r,sizeof s.r);memcpy(s.p,q.p,sizeof s.p);s.anaes=q.anaes;s.anaesT=q.anaesT;s.drug=q.drug;s.blood=q.blood;b2Vec2 x=q.b->GetPosition(),v=q.b->GetLinearVelocity();s.x=x.x;s.y=x.y;s.a=q.b->GetAngle();s.vx=v.x;s.vy=v.y;s.w=q.b->GetAngularVelocity();}ok=fwrite(&s,sizeof s,1,f)==1;}
	ok=ok&&fwrite(K,sizeof K,1,f)==1&&fwrite(SP,sizeof SP,1,f)==1&&fwrite(D,sizeof D,1,f)==1&&fwrite(B,sizeof B,1,f)==1&&fwrite(xb,1,xn,f)==(size_t)xn;
	C3D_FrameSync();for(int l=0;l<3&&ok;l++)ok=fwrite(gfxTexData(TXL[l]),1,BODY_TEX*BODY_TEX*4,f)==(size_t)BODY_TEX*BODY_TEX*4;
	u16*ln=(u16*)malloc(4096*2);const u32*c=(const u32*)gfxTexData(TX_CANVAS);for(int o=0;o<512*512&&ok&&ln;o+=4096){for(int i=0;i<4096;i++){u32 v=c[o+i];ln[i]=(v>>27)<<11|(v>>18&63)<<5|(v>>11&31);}ok=fwrite(ln,2,4096,f)==4096;}free(ln);
	return fclose(f)==0&&ok;}
bool sceneLoad(const u16*face){
	FILE*f=fopen(SCN,"rb");if(!f)return false;u32 hd[6];Opt o;float g[8];static u8 xb[20000];if(fread(hd,4,6,f)!=6||hd[0]!=0x33544754||hd[1]!=sizeof(PSave)||hd[2]!=sizeof(Link)||hd[3]!=sizeof(Drop)||hd[4]!=sizeof(Bleeder)||hd[5]>sizeof xb||fread(&o,sizeof o,1,f)!=1||fread(g,4,8,f)!=8){fclose(f);return false;}
	if(!keep2)keep2=(u8*)malloc(BODY_TEX*BODY_TEX*8);if(!keep2){fclose(f);return false;}PSave*ps=(PSave*)malloc(sizeof(PSave)*MAXP);if(!ps||fread(ps,sizeof(PSave),MAXP,f)!=MAXP){free(ps);fclose(f);return false;}
	Opt now=opt;opt=o;opt.it=now.it;opt.mute=now.mute;opt.voice=now.voice;opt.zoom=now.zoom;opt.nocrow=now.nocrow;toolCancel();toolsReset();worldReset(false);for(int k=0;k<MAXLINK;k++)if(K[k].used)linkDel(k);for(int i=0;i<MAXP;i++)if(P[i].used)pieceDel(i);
	bool ok=fread(K,sizeof K,1,f)==1;ok&=fread(SP,sizeof SP,1,f)==1;ok&=fread(D,sizeof D,1,f)==1;ok&=fread(B,sizeof B,1,f)==1;ok&=fread(xb,1,hd[5],f)==hd[5];nLinks=nDrops=nPieces=0;
	for(int i=0;i<MAXP;i++){PSave&s=ps[i];memset(&P[i],0,sizeof(Piece));if(!s.used)continue;Piece&q=P[i];q.used=true;nPieces++;q.conn=s.conn;q.cut=s.cut;q.limb=s.limb;q.nr=s.nr;q.np=s.np;memcpy(q.r,s.r,sizeof s.r);memcpy(q.p,s.p,sizeof s.p);q.anaes=s.anaes;q.anaesT=s.anaesT;q.drug=s.drug;q.blood=s.blood;b2BodyDef bd;bd.type=b2_dynamicBody;bd.position=V(s.x,s.y);bd.angle=s.a;bd.angularDamping=.5f;q.b=W->CreateBody(&bd);q.b->GetUserData().pointer=i+1;q.b->SetLinearVelocity(V(s.vx,s.vy));q.b->SetAngularVelocity(s.w);setShape(q);}free(ps);
	for(int k=0;k<MAXLINK;k++)if(K[k].used){K[k].j=0;nLinks++;linkBuild(K[k]);}for(int i=0;i<MAXDROP;i++)if(D[i].used)nDrops++;xState(xb,hd[5],false);health=g[0];lowest=g[1];bpm=g[2];stressv=g[3];timeNow=g[4];alive=g[5]>0;arteries=(int)g[6];wrists=(u8)g[7];
	skinCompose(face);for(int l=1;l<3;l++)memcpy(keep2+(l-1)*BODY_TEX*BODY_TEX*4,gfxTexData(TX0[l]),BODY_TEX*BODY_TEX*4);for(int l=0;l<3;l++){ok&=fread(gfxTexData(TX0[l]),1,BODY_TEX*BODY_TEX*4,f)==(size_t)BODY_TEX*BODY_TEX*4;gfxTexReady(TX0[l]);}
	roomApply(opt.room);if(!room0){room0=(u16*)linearAlloc(512*512*2);memcpy(room0,gfxTexData(TX_ROOM),512*512*2);}ok&=fread(gfxTexData(TX_ROOM),2,512*512,f)==512*512;gfxTexReady(TX_ROOM);fclose(f);gfxResetSurfaces(true,true);return ok;}
void sceneAfter(const u16*face){for(int l=1;l<3;l++){memcpy(gfxTexData(TX0[l]),keep2+(l-1)*BODY_TEX*BODY_TEX*4,BODY_TEX*BODY_TEX*4);gfxTexReady(TX0[l]);}skinCompose(face);memcpy(gfxTexData(TX_ROOM),room0,512*512*2);roomApply(opt.room);}   // once the saved surfaces are on screen, put the pristine ones back

static const int UTX[4]={TX_SKIN,TX_MUSCLE,TX_BONE,TX_CANVAS};static const u32 USZ[4]={BODY_TEX*BODY_TEX*4,BODY_TEX*BODY_TEX*4,BODY_TEX*BODY_TEX*4,512*512*4};
static void pcSave(PSave&s,const Piece&q){memset(&s,0,sizeof s);if(!q.used)return;s={1,q.conn,q.cut,q.limb,q.nr,q.np};memcpy(s.r,q.r,sizeof s.r);memcpy(s.p,q.p,sizeof s.p);s.anaes=q.anaes;s.anaesT=q.anaesT;s.drug=q.drug;s.blood=q.blood;b2Vec2 x=q.b->GetPosition(),v=q.b->GetLinearVelocity();s.x=x.x;s.y=x.y;s.a=q.b->GetAngle();s.vx=v.x;s.vy=v.y;s.w=q.b->GetAngularVelocity();}
static void pcLoad(Piece&q,const PSave&s,int i){memset(&q,0,sizeof q);if(!s.used)return;q.used=true;nPieces++;q.conn=s.conn;q.cut=s.cut;q.limb=s.limb;q.nr=s.nr;q.np=s.np;memcpy(q.r,s.r,sizeof s.r);memcpy(q.p,s.p,sizeof s.p);q.anaes=s.anaes;q.anaesT=s.anaesT;q.drug=s.drug;q.blood=s.blood;b2BodyDef bd;bd.type=b2_dynamicBody;bd.position=V(s.x,s.y);bd.angle=s.a;bd.angularDamping=.5f;q.b=W->CreateBody(&bd);q.b->GetUserData().pointer=i+1;q.b->SetLinearVelocity(V(s.vx,s.vy));q.b->SetAngularVelocity(s.w);setShape(q);}
bool undoSave(int n){Snap*&S=SNP[n];if(!S){S=(Snap*)calloc(1,sizeof(Snap));if(!S)return false;S->ps=malloc(sizeof(PSave)*MAXP);for(int i=0;i<4;i++)S->tx[i]=(u32*)linearAlloc(USZ[i]);}if(!S->ps||!S->tx[0]||!S->tx[1]||!S->tx[2]||!S->tx[3])return false;
	S->xn=xState(S->xb,sizeof S->xb,true);if(S->xn<=0)return false;S->o=opt;float g[8]={health,lowest,bpm,stressv,timeNow,(float)alive,(float)arteries,(float)wrists};memcpy(S->g,g,sizeof g);for(int i=0;i<MAXP;i++)pcSave(((PSave*)S->ps)[i],P[i]);memcpy(S->k,K,sizeof K);memcpy(S->sp,SP,sizeof SP);memcpy(S->d,D,sizeof D);memcpy(S->b,B,sizeof B);
	for(int i=0;i<4;i++)gfxCopy(UTX[i],S->tx[i],USZ[i],false);return true;}
bool undoLoad(int n){Snap*S=SNP[n];if(!S||!S->xn)return false;Opt now=opt;if(S->o.body!=opt.body||S->o.head!=opt.head||S->o.room!=opt.room||S->o.clothes!=opt.clothes||S->o.skin!=opt.skin)return false;toolCancel();toolsReset();worldReset(false);for(int k=0;k<MAXLINK;k++)if(K[k].used)linkDel(k);for(int i=0;i<MAXP;i++)if(P[i].used)pieceDel(i);opt=now;nLinks=nDrops=nPieces=0;
	memcpy(K,S->k,sizeof K);memcpy(SP,S->sp,sizeof SP);memcpy(D,S->d,sizeof D);memcpy(B,S->b,sizeof B);for(int i=0;i<MAXP;i++)pcLoad(P[i],((PSave*)S->ps)[i],i);for(int k=0;k<MAXLINK;k++)if(K[k].used){K[k].j=0;nLinks++;linkBuild(K[k]);}for(int i=0;i<MAXDROP;i++)if(D[i].used)nDrops++;
	xState(S->xb,S->xn,false);health=S->g[0];lowest=S->g[1];bpm=S->g[2];stressv=S->g[3];timeNow=S->g[4];alive=S->g[5]>0;arteries=(int)S->g[6];wrists=(u8)S->g[7];
	gfxKeepSurfaces();for(int i=0;i<4;i++)gfxCopy(UTX[i],S->tx[i],USZ[i],true);return true;}

// ---- the link between two consoles exists only on the DSi
bool netHas(){return false;}void netOpen(bool){}void netClose(){}int netState(){return 0;}bool netHost(){return false;}void netSend(const void*,int){}bool netRecv(void*,int){return false;}int platSwap(int&){return 2;}
