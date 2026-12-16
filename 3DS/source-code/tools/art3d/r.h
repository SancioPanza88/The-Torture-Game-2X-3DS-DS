// small software ray marcher used to make the sprites: shapes are distance fields, colours come from noise
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
typedef float f;struct v3{f x,y,z;v3(f a=0,f b=0,f c=0):x(a),y(b),z(c){}};
static inline v3 operator+(v3 a,v3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}static inline v3 operator-(v3 a,v3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}static inline v3 operator*(f k,v3 a){return{k*a.x,k*a.y,k*a.z};}static inline v3 operator*(v3 a,v3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
static inline f dot(v3 a,v3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}static inline f len(v3 a){return sqrtf(dot(a,a));}static inline v3 nrm(v3 a){f l=len(a);return l>0?(1/l)*a:a;}static inline f cl(f v,f a=0,f b=1){return v<a?a:v>b?b:v;}static inline f mix(f a,f b,f t){return a+(b-a)*t;}static inline v3 mix(v3 a,v3 b,f t){return a+t*(b-a);}static inline f smooth(f a,f b,f x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static inline v3 rz(v3 p,f a){f c=cosf(a),s=sinf(a);return{c*p.x+s*p.y,c*p.y-s*p.x,p.z};}static inline v3 ry(v3 p,f a){f c=cosf(a),s=sinf(a);return{c*p.x+s*p.z,p.y,c*p.z-s*p.x};}static inline v3 rx(v3 p,f a){f c=cosf(a),s=sinf(a);return{p.x,c*p.y+s*p.z,c*p.z-s*p.y};}   // rotate the object by +a
static inline f hs(int x,int y,int z){uint32_t h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;return((h^(h>>16))&0xffff)/65535.f;}
static f vn(v3 p){int X=floorf(p.x),Y=floorf(p.y),Z=floorf(p.z);f x=p.x-X,y=p.y-Y,z=p.z-Z;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);f r=0;for(int k=0;k<2;k++)for(int j=0;j<2;j++)for(int i=0;i<2;i++)r+=hs(X+i,Y+j,Z+k)*(i?x:1-x)*(j?y:1-y)*(k?z:1-z);return r;}
static f fbm(v3 p,int o=4){f a=.5f,s=0;while(o--){s+=a*vn(p);p=2.03f*p+v3(7.1f,3.3f,1.7f);a*=.5f;}return s;}
// distances
static inline f sph(v3 p,v3 c,f r){return len(p-c)-r;}static inline f ell(v3 p,v3 c,v3 r){p=p-c;f k=len({p.x/r.x,p.y/r.y,p.z/r.z}),q=len({p.x/(r.x*r.x),p.y/(r.y*r.y),p.z/(r.z*r.z)});return q>1e-6f?k*(k-1)/q:-r.x;}
static inline f cap(v3 p,v3 a,v3 b,f r,f r2=-1){v3 pa=p-a,ba=b-a;f h=cl(dot(pa,ba)/dot(ba,ba));return len(pa-h*ba)-(r2<0?r:mix(r,r2,h));}
static inline f box(v3 p,v3 c,v3 h,f r=0){p=p-c;v3 q(fabsf(p.x)-h.x+r,fabsf(p.y)-h.y+r,fabsf(p.z)-h.z+r);return len({fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0)})+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static inline f cylX(v3 p,v3 c,f r,f h,f e=0){p=p-c;f a=hypotf(p.y,p.z)-r+e,b=fabsf(p.x)-h+e;return fminf(fmaxf(a,b),0)+hypotf(fmaxf(a,0),fmaxf(b,0))-e;}static inline f cylY(v3 p,v3 c,f r,f h,f e=0){return cylX({p.y,p.x,p.z},{c.y,c.x,c.z},r,h,e);}static inline f cylZ(v3 p,v3 c,f r,f h,f e=0){return cylX({p.z,p.y,p.x},{c.z,c.y,c.x},r,h,e);}
static inline f coneX(v3 p,f x0,f r0,f x1,f r1,v3 c={0,0,0}){p=p-c;f t=cl((p.x-x0)/(x1-x0)),r=mix(r0,r1,t);f a=(hypotf(p.y,p.z)-r)*cosf(atanf((r1-r0)/(x1-x0))),b=fmaxf(fminf(x0,x1)-p.x,p.x-fmaxf(x0,x1));return fmaxf(a,b);}
static inline f tor(v3 p,v3 c,f R,f r){p=p-c;f q=hypotf(p.x,p.y)-R;return hypotf(q,p.z)-r;}   // ring facing the viewer
static inline f smin(f a,f b,f k){f h=cl(.5f+.5f*(b-a)/k);return mix(b,a,h)-k*h*(1-h);}static inline f smax(f a,f b,f k){return -smin(-a,-b,k);}
// materials
enum{NONE,STEEL,IRON,RUST,GOLD,WOOD,BLACK,PAINT,RUBBER,FUR,TAN,FLESH,TOOTH,SKIN,BONE,GLASS,SNOW,CLOTH,STONE,FEATH,FISH,FISHB,EYE,EYER,ICE,LEATHER,BURLAP,MEAT,TONGUE,CARROT,BELLY,GLOW,WHITEP};
struct Hit{f d;int m;v3 c;};                                             // c: base colour of PAINT, CLOTH, GLOW
struct Sc{v3 p;f d=1e9;int m=0;v3 c;void add(f k,int mm,v3 cc={1,1,1}){if(k<d){d=k;m=mm;c=cc;}}};
struct Spr{const char*name;f w,h,px,py;std::function<void(Sc&)>fn;f tilt=0;f yaw=0;bool ao=true;};   // world size and pivot (0..1 from bottom left); origin = pivot
struct Mat{v3 c;f sp,gl,bump,bs;f soft=0;};
static v3 hexc(uint32_t h){return{(h>>16&255)/255.f,(h>>8&255)/255.f,(h&255)/255.f};}
static Mat mat(int m,v3 c,v3 p,v3 n){
	f a=fbm(14*p),b=fbm(60*p,3),g=fbm(v3(8,130,130)*p,3),s=vn(v3(40,220,9)*rz(p,.5f));Mat r{{.5f,.5f,.5f},.2f,20,.0f,60};
	switch(m){
	case STEEL:r={mix(v3(.42f,.43f,.45f),v3(.74f,.75f,.78f),a*.8f+g*.35f),.9f,42,.02f,90};if(s>.86f)r.c=1.25f*r.c;r.c=mix(r.c,v3(.34f,.24f,.17f),smooth(.60f,.75f,fbm(9*p+v3(4,1,2)))*.7f);break;
	case IRON:r={mix(v3(.09f,.09f,.10f),v3(.24f,.24f,.25f),a),.5f,18,.05f,70};r.c=mix(r.c,v3(.30f,.16f,.08f),smooth(.52f,.72f,fbm(11*p+v3(1,9,2)))*.75f);break;
	case RUST:r={mix(v3(.22f,.10f,.05f),v3(.48f,.25f,.12f),a*.7f+b*.5f),.15f,8,.10f,80};r.c=mix(r.c,v3(.30f,.29f,.28f),smooth(.55f,.7f,fbm(8*p+v3(7,7,1)))*.8f);break;
	case GOLD:r={mix(v3(.45f,.29f,.08f),v3(.84f,.62f,.24f),a),.8f,30,.02f,80};break;
	case WOOD:{f w=fbm(v3(5,55,55)*p,4);r={mix(v3(.20f,.11f,.05f),v3(.52f,.33f,.17f),w*1.25f-.1f),.12f,12,.06f,90};break;}
	case BLACK:r={mix(v3(.035f,.035f,.04f),v3(.11f,.11f,.12f),a),.4f,22,.02f,80};break;
	case PAINT:r={(.72f+.45f*a)*c,.45f,24,.015f,80};{f k=fbm(17*p+v3(3,8,1))+.12f*b;if(k>.66f)r.c=mix(v3(.20f,.15f,.12f),v3(.42f,.40f,.38f),b);else if(k>.62f)r.c=.55f*r.c;r.c=(.72f+.4f*fbm(4*p+v3(2,2,2)))*r.c;}break;
	case RUBBER:r={mix(v3(.05f,.05f,.05f),v3(.12f,.115f,.11f),a),.12f,8,.05f,100};break;
	case FUR:{f h=fbm(v3(38,150,60)*rz(p,.25f),3);h=smooth(.28f,.78f,h);r={mix(v3(.030f,.024f,.021f),v3(.235f,.185f,.145f),h*.85f+.2f*a-.08f),.10f,9,.20f,95};break;}
	case TAN:{f h=fbm(v3(38,150,60)*rz(p,.25f),3);h=smooth(.25f,.8f,h);r={mix(v3(.22f,.115f,.05f),v3(.60f,.38f,.20f),h*.9f+.15f*a-.05f),.07f,8,.18f,95};break;}
	case FLESH:r={mix(v3(.36f,.05f,.05f),v3(.70f,.22f,.18f),a*.8f+b*.4f),.55f,30,.10f,70};break;
	case MEAT:r={mix(v3(.30f,.03f,.03f),v3(.74f,.30f,.25f),b*1.2f),.6f,34,.16f,90};break;
	case TONGUE:r={mix(v3(.55f,.14f,.16f),v3(.80f,.34f,.36f),a),.5f,30,.05f,120};break;
	case TOOTH:r={mix(v3(.66f,.60f,.44f),v3(.93f,.90f,.78f),a),.5f,40,.0f,60};break;
	case BONE:r={mix(v3(.60f,.52f,.38f),v3(.92f,.87f,.74f),a*.7f+b*.4f),.25f,16,.06f,80};r.c=mix(r.c,v3(.45f,.06f,.05f),smooth(.56f,.7f,fbm(10*p))*.6f);break;
	case SKIN:r={mix(v3(.66f,.55f,.42f),v3(.84f,.76f,.62f),a),.15f,12,.03f,60};break;
	case GLASS:r={c,.9f,60,0,60};break;
	case ICE:r={mix(v3(.55f,.72f,.86f),v3(.93f,.98f,1.f),a*.8f+b*.4f),.9f,40,.12f,50};break;
	case SNOW:r={mix(v3(.74f,.80f,.90f),v3(.98f,.99f,1.f),a*.6f+b*.5f),.12f,10,.10f,60};r.soft=.35f;break;
	case CLOTH:{f t=.5f+.25f*sinf(p.x*420)+.25f*sinf(p.y*420);r={(.55f+.35f*a+.22f*t)*c,.05f,6,.08f,130};break;}
	case BURLAP:{f t=.5f+.25f*sinf(p.x*300+b*3)+.25f*sinf(p.y*300+a*3);r={mix(v3(.28f,.19f,.10f),v3(.66f,.50f,.31f),t*.6f+a*.4f),.04f,5,.14f,110};break;}
	case LEATHER:r={mix(v3(.14f,.07f,.04f),v3(.36f,.20f,.11f),a*.6f+b*.5f),.3f,16,.08f,90};break;
	case STONE:r={mix(v3(.18f,.17f,.16f),v3(.44f,.42f,.40f),a*.7f+b*.4f),.06f,6,.15f,60};break;
	case FEATH:{f h=vn(v3(34,120,20)*rz(p,.35f));r={mix(v3(.02f,.02f,.03f),v3(.11f,.115f,.15f),h*.8f+a*.3f),.65f,16,.14f,90};break;}
	case FISH:{f h=vn(v3(95,95,30)*p);r={mix(v3(.16f,.20f,.22f),v3(.50f,.56f,.56f),h*.6f+a*.5f),.8f,26,.08f,110};break;}
	case FISHB:r={mix(v3(.52f,.10f,.04f),v3(.86f,.34f,.14f),a),.6f,24,.06f,110};break;
	case EYE:r={{.02f,.02f,.02f},1.2f,60,0,1};break;case EYER:r={{.75f,.35f,.05f},1.2f,60,0,1};break;
	case CARROT:r={mix(v3(.66f,.26f,.05f),v3(.93f,.46f,.12f),a),.15f,10,.08f,60};break;
	case BELLY:r={mix(v3(.55f,.45f,.30f),v3(.86f,.76f,.58f),a),.4f,20,.08f,90};break;
	case GLOW:r={c,0,1,0,1,1};break;case WHITEP:r={mix(v3(.62f,.62f,.60f),v3(.92f,.92f,.90f),a),.4f,24,.03f,80};break;}
	return r;}
static void render(const Spr&S,int ppu,const char*dir){
	const int AA=3,W=(int)ceilf(S.w*ppu),H=(int)ceilf(S.h*ppu);std::vector<uint8_t>o(W*H*4);auto map=[&](v3 q)->Sc{Sc s;v3 p=q;if(S.tilt)p=rx(p,S.tilt);if(S.yaw)p=ry(p,S.yaw);s.p=p;S.fn(s);return s;};
	const v3 L=nrm({-.45f,.75f,.65f}),L2=nrm({.8f,.1f,.5f}),V(0,0,1),Hv=nrm(L+V);const f E=.0012f;
	#pragma omp parallel for schedule(dynamic,2)
	for(int y=0;y<H;y++)for(int x=0;x<W;x++){v3 C;f A=0;for(int j=0;j<AA;j++)for(int i=0;i<AA;i++){v3 p((x+(i+.5f)/AA)/ppu-S.px*S.w,(H-y-(j+.5f)/AA)/ppu-S.py*S.h,.8f);f t=0;Sc h;bool hit=false;for(int k=0;k<110&&t<1.7f;k++){h=map(p-t*V);if(h.d<.0008f){hit=true;break;}t+=h.d*.85f;}if(!hit)continue;
			v3 q=p-t*V;auto D=[&](v3 a){return map(a).d;};v3 n=nrm({D(q+v3(E,0,0))-D(q-v3(E,0,0)),D(q+v3(0,E,0))-D(q-v3(0,E,0)),D(q+v3(0,0,E))-D(q-v3(0,0,E))});v3 tp=q;if(S.tilt)tp=rx(tp,S.tilt);if(S.yaw)tp=ry(tp,S.yaw);Mat m=mat(h.m,h.c,tp,n);
			if(m.bump>0){v3 e=m.bs*tp;f b0=vn(e);v3 g(vn(e+v3(.4f,0,0))-b0,vn(e+v3(0,.4f,0))-b0,vn(e+v3(0,0,.4f))-b0);n=nrm(n-(m.bump*3.2f)*g);}
			f ao=1;if(S.ao){ao=0;for(int k=1;k<=4;k++){f s=.014f*k;ao+=(s-D(q+s*n))/(1<<k)/s;}ao=cl(1-1.25f*ao);}f sh=1;for(f s=.01f;s<.5f;){f d=D(q+s*L);if(d<.0007f){sh=0;break;}sh=fminf(sh,9*d/s);s+=fmaxf(d,.008f);}sh=cl(sh);
			f nl=cl(dot(n,L)*(1-m.soft)+m.soft),n2=cl(dot(n,L2)),rim=powf(1-cl(dot(n,V)),3);f spc=powf(cl(dot(n,Hv)),m.gl)*m.sp*sh;v3 c=(.24f*ao+.95f*nl*(.25f+.75f*sh)+.16f*n2)*m.c+spc*v3(1,.97f,.9f)+(.10f*rim*ao)*v3(.8f,.85f,1.f);if(h.m==GLOW)c=m.c;
			c={powf(cl(c.x),.86f),powf(cl(c.y),.86f),powf(cl(c.z),.86f)};C=C+c;A+=1;}
		uint8_t*d=&o[(y*W+x)*4];if(A>0){C=(255.f/A)*C;f gr=(hs(x,y,5)-.5f)*9;d[0]=cl(C.x+gr,0,255);d[1]=cl(C.y+gr,0,255);d[2]=cl(C.z+gr,0,255);}d[3]=(int)(A*255/(AA*AA)+.5f);}
	std::string fn=std::string(dir)+"/"+S.name+".rgba";FILE*F=fopen(fn.c_str(),"wb");int hd[2]={W,H};fwrite(hd,4,2,F);fwrite(o.data(),1,o.size(),F);fclose(F);printf("%s %g %g %g %g\n",S.name,S.w,S.h,S.px,S.py);}
