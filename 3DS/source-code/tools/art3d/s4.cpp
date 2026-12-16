// icons of the games: cup, dominoes, wheel of fortune, exchange, GO button
#include "r_mat.h"
#include "r_render.h"
#define P v3 p=s.p
static f arrow(v3 p){ // a thick half ring with its head, around the origin
	f a=atan2f(p.y,p.x);v3 q=p;f d=fmaxf(hypotf(p.x,p.y)-.235f,.165f-hypotf(p.x,p.y));d=fmaxf(d,fabsf(p.z)-.030f);d=fmaxf(d,-(p.y+.02f));f cut=.30f;d=fmaxf(d,-(cosf(cut)*p.y+sinf(cut)*-(p.x)-0)*(p.x>0?1:0)-(p.x>0?0:1));(void)a;
	v3 h=rz(p-v3(.205f,.02f,0),0);f tri=fmaxf(fabsf(h.x)*.78f+(-h.y)*.62f-.062f,h.y-.055f);tri=fmaxf(tri,fabsf(p.z)-.036f);(void)q;return fminf(d,tri);}
static const Spr L[]={
{"Trophy",.70f,.80f,.5f,.5f,[](Sc&s){P;f y=p.y;f r=y>.30f?.205f:y>-.06f?mix(.052f,.205f,sqrtf(cl((y+.06f)/.36f))):.052f;f c=hypotf(p.x,p.z)-r;c=fmaxf(c,y-.32f);c=fmaxf(c,-.08f-y);c=fmaxf(c,-ell(p,{0,.34f,0},{.18f,.24f,.18f}));s.add(c*.7f,GOLD);s.add(tor({p.x,p.z,p.y-.315f},{0,0,0},.200f,.014f),GOLD);for(int k=-1;k<2;k+=2)s.add(fmaxf(tor(p,{.20f*k,.17f,0},.10f,.017f),-(p.x*k-.17f)),GOLD);s.add(sph(p,{0,-.10f,0},.045f),GOLD);f st=hypotf(p.x,p.z)-mix(.12f,.035f,smooth(-.24f,-.12f,y));st=fmaxf(st,y+.10f);st=fmaxf(st,-.23f-y);s.add(st*.7f,GOLD);s.add(box(p,{0,-.275f,0},{.15f,.050f,.11f},.010f),WOOD);s.add(box(p,{0,-.275f,.11f},{.07f,.022f,.005f},.003f),GOLD);}},
{"Domino",.86f,.62f,.5f,.5f,[](Sc&s){P;for(int i=0;i<4;i++){f a[4]={0,-.16f,-.42f,-.86f},x[4]={-.30f,-.14f,.04f,.22f};v3 q=p-v3(x[i],-.24f,0);q=rz(q,a[i]);s.add(box(q,{0,.19f,0},{.036f,.19f,.11f},.012f),WHITEP);s.add(box(q,{0,.19f,0},{.0375f,.006f,.111f},.002f),BLACK);}s.add(box(p,{0,-.268f,0},{.40f,.018f,.16f},.006f),WOOD);},.30f,-.75f},
{"WheelF",.84f,.90f,.5f,.47f,[](Sc&s){P;static const v3 C[6]={{.80f,.06f,.05f},{.90f,.70f,.08f},{.10f,.42f,.75f},{.85f,.85f,.82f},{.14f,.52f,.18f},{.45f,.12f,.55f}};f a=atan2f(p.y,p.x)+3.14159f+.10f;int k=(int)(a/6.28319f*12)%12;f d=fmaxf(hypotf(p.x,p.y)-.34f,fabsf(p.z)-.022f);s.add(d,PAINT,C[k%6]);s.add(tor(p,{0,0,.01f},.350f,.026f),GOLD);f ra=.5236f;for(int i=0;i<12;i++){f t=i*ra-.10f;s.add(sph(p,{.350f*cosf(t),.350f*sinf(t),.030f},.015f),WHITEP);}s.add(ell(p,{0,0,.025f},{.065f,.065f,.040f}),GOLD);v3 h=p-v3(0,.385f,.04f);f tri=fmaxf(fabsf(h.x)*.90f-(h.y)*.42f-.030f,h.y-.055f);s.add(fmaxf(tri,fabsf(h.z)-.022f),PAINT,{.82f,.05f,.04f});}},
{"Swap",.70f,.66f,.5f,.5f,[](Sc&s){P;s.add(arrow(p-v3(0,.035f,0))*.8f,PAINT,{.80f,.09f,.06f});s.add(arrow(rz(p+v3(0,.035f,0),3.14159f))*.8f,GOLD);}},
{"BtnGo",.50f,.50f,.5f,.5f,[](Sc&s){P;f r=hypotf(p.x,p.y);s.add(fmaxf(r-.22f,fabsf(p.z)-.03f)-.008f,STEEL);s.add(ell(p,{0,0,.02f},{.185f,.185f,.055f}),PAINT,{.08f,.55f,.14f});v3 h=p-v3(-.01f,0,.06f);f tri=fmaxf(fabsf(h.y)*.866f+h.x*.5f-.048f,-h.x-.055f);s.add(fmaxf(tri,fabsf(h.z)-.022f)-.006f,WHITEP);}},
};
int main(int c,char**v){int ppu=atoi(v[1]);for(auto&s:L)render(s,ppu,v[2]);}
