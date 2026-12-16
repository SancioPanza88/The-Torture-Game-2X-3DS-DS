#pragma once
// the eight bodies. One drawing is stored (the original man); the others are computed from it when they are chosen: each texel
// of the new body looks up a place in the original picture and changes its colour. Coordinates are limb units, as in the limb table.
#ifdef __NDS__
#define TSTEP 4
#else
#define TSTEP 2
#endif
enum{BO_MAN,BO_WOMAN,BO_FAT,BO_THIN,BO_STRONG,BO_ROBOT,BO_SKEL,BO_JELLY,BO_N};
// width of every limb: hand, forearm, bicep (L, R), waist, abdomen, chest, neck, head, foot, calf, thigh (L, R)
static const float BODYW[BO_N][17]={{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{.86f,.80f,.80f,.86f,.80f,.80f,.98f,.96f,.90f,.80f,.95f,.86f,.90f,.96f,.86f,.90f,.96f},{1.06f,1.30f,1.36f,1.06f,1.30f,1.36f,1.36f,1.46f,1.30f,1.45f,1.16f,1.05f,1.26f,1.34f,1.05f,1.26f,1.34f},
	{.90f,.70f,.64f,.90f,.70f,.64f,.82f,.74f,.82f,.74f,.92f,.92f,.72f,.68f,.92f,.72f,.68f},{1.12f,1.30f,1.55f,1.12f,1.30f,1.55f,1.04f,1.06f,1.20f,1.42f,1.02f,1.06f,1.26f,1.24f,1.06f,1.26f,1.24f},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{1,1.1f,1.1f,1,1.1f,1.1f,1.1f,1.1f,1.05f,1.1f,1.05f,1,1.1f,1.1f,1,1.1f,1.1f}};
static inline int bhash(int a,int b){unsigned h=a*374761393u+b*668265263u;h=(h^(h>>13))*1274126177u;return (h>>16)&255;}
static inline float bsm(float a,float b,float v){v=(v-a)/(b-a);if(v<0)v=0;if(v>1)v=1;return v*v*(3-2*v);}
struct BPix{float r,g,b,a;};
// S: gives BPix(layer, column, row) of the original picture of this limb (row 0 at the bottom)
template<class S>static BPix bodyBil(const S&s,int l,float x,float y,int w,int h){
#ifdef __NDS__
	{int X=(int)x,Y=(int)y;return X<0||Y<0||X>=w||Y>=h?BPix{0,0,0,0}:s(l,X,Y);}                                        // no FPU there: the nearest texel is enough
#endif
	x-=.5f;y-=.5f;int X=(int)floorf(x),Y=(int)floorf(y);float u=x-X,v=y-Y;BPix o={0,0,0,0};for(int j=0;j<2;j++)for(int i=0;i<2;i++){int a=X+i,b=Y+j;if(a<0||b<0||a>=w||b>=h)continue;BPix p=s(l,a,b);float k=(i?u:1-u)*(j?v:1-v)*p.a;o.r+=p.r*k;o.g+=p.g*k;o.b+=p.b*k;o.a+=k;}if(o.a>0){float q=1/o.a;o.r*=q;o.g*=q;o.b*=q;}return o;}
// one row of limb l. ext: first and last column of the original silhouette in this row (ext[0]>ext[1]: empty). out: 3 layers, w texels each
template<class S>static void bodyRow(int body,int l,int w,int h,float bx,float by,float ppu,float y0w,int row,const S&s,BPix*out){
	const bool torso=l==6||l==7||l==8,head=l==10,arm=l<6;float ly=by+(row+.5f)/ppu,wy=ly+y0w;int e0=w,e1=-1;for(int x=0;x<w;x++)if(s(0,x,row).a>.4f){if(x<e0)e0=x;e1=x;}
	float cx=(e0+e1+1)*.5f,hw=(e1-e0+1)*.5f;if(hw<1)hw=1;float k=1;
	if(body==BO_WOMAN){if(torso)k=1-.19f*bsm(-.12f,.05f,wy)*(1-.62f*bsm(.07f,.30f,wy));else if(head)k=1-.13f*(1-bsm(-.03f,.07f,ly));}
	else if(body==BO_STRONG&&torso)k=1-.10f*bsm(-.2f,.0f,wy)*(1-bsm(.03f,.16f,wy));else if(body==BO_THIN&&head)k=1-.08f*(1-bsm(-.02f,.08f,ly));
	const float ik=1/k,iu=1/(hw*k),ip=1/ppu;if(e1<0&&body!=BO_SKEL){for(int L=0;L<3;L++)for(int x=0;x<w;x++)out[L*w+x]={0,0,0,0};return;}
	for(int x=0;x<w;x++){float X=x+.5f,sx=k==1?X:cx+(X-cx)*ik;if(sx<e0-2||sx>e1+3){for(int L=0;L<3;L++)out[L*w+x]={0,0,0,0};continue;}float u=(X-cx)*iu,lx=bx+X*ip;BPix o[3];for(int L=0;L<3;L++)o[L]=k==1?s(L,x,row):bodyBil(s,L,sx,row+.5f,w,h);BPix&c=o[0];
		if(body==BO_MAN||(c.a<=0&&o[1].a<=0&&o[2].a<=0)){for(int L=0;L<3;L++)out[L*w+x]=o[L];continue;}
		float lum=c.r*(.3f/255)+c.g*(.59f/255)+c.b*(.11f/255);int rn=bhash(x+l*64,row);float t=0;if((!torso&&l!=13&&l!=16)||l==8){}else if(c.a>0){float d=0,n=0;if(!arm&&l!=9&&l!=10&&l<13+4)for(int j=-2;j<=2;j+=TSTEP)for(int i=-2;i<=2;i+=TSTEP){int a=(int)sx+i,b=row+j;if(a<0||b<0||a>=w||b>=h)continue;BPix p=s(0,a,b);d+=(p.g-p.r)*p.a;n+=p.a;}if(n>0)t=bsm(-7,1.5f,d/n);}   // the briefs are the only greenish part
		const BPix c0=c;bool brief=t>.98f;
		switch(body){
		case BO_WOMAN:{if(c.a<=0)break;
			#ifdef __NDS__
#define BSTEP 6
#else
#define BSTEP 3
#endif
			if(!brief&&!(head&&ly>.16f)){BPix m={0,0,0,0};if(!head)for(int j=-3;j<=3;j+=BSTEP)for(int i=-3;i<=3;i+=BSTEP){int a=(int)sx+i,b=row+j;if(a<0||b<0||a>=w||b>=h)continue;BPix p=s(0,a,b);m.r+=p.r*p.a;m.g+=p.g*p.a;m.b+=p.b*p.a;m.a+=p.a;}if(m.a>0&&!head){float q=.65f/m.a;c.r=c.r*.35f+m.r*q;c.g=c.g*.35f+m.g*q;c.b=c.b*.35f+m.b*q;}c.r=c.r*1.07f+8;c.g=c.g*1.02f+3;c.b=c.b*1.01f+3;}
			if(head){float mx=(lx+.0056f)/.030f,my=(ly-.004f)/.0125f,d=mx*mx+my*my;if(d<1){float q=(1-d)*1.5f;if(q>1)q=1;c.r+=(172-c.r)*q*.75f;c.g+=(62-c.g)*q*.7f;c.b+=(66-c.b)*q*.7f;}
				for(int e=0;e<2;e++){float ex=lx-(e?.0397f:-.0376f),a=ex/.029f,yy=ly-(.0896f+.0135f*(1-a*a)+(e?a:-a)*.004f);if(a*a<1.25f&&yy>-.0035f&&yy<.0045f){c.r*=.22f;c.g*=.18f;c.b*=.18f;}}for(int e=0;e<2;e++){float d2=(lx-(e?.062f:-.062f))/.022f,d3=(ly-.045f)/.018f,d=d2*d2+d3*d3;if(d<1){c.r+=14*(1-d);c.g-=9*(1-d);c.b-=7*(1-d);}}}
			if(l==8){float lit=0,in=0;for(int e=0;e<2;e++){float dx=(lx-(e?.082f:-.082f))/.084f,dy=(ly-.140f)/.084f,d=dx*dx+dy*dy;if(d<1){lit+=(1-d)*.14f+(-dx*.14f+dy*.22f)*(d<.8f?1:(1-d)*5);if(dy<.50f+.30f*(e?dx:-dx)&&d<.97f)in=1;}float sh=dx*dx+(dy+.12f)*(dy+.12f);if(d>=1&&dy<0&&sh<1.06f)lit-=.22f*(1.06f-sh)*6*.3f;
					float st=lx-(e?1:-1)*(.092f+.10f*(ly-.2f));if(ly>.185f&&st*st<.0115f*.0115f)in=1;}
				if(ly<.092f&&ly>.056f)in=1;float q=1+lit;c.r*=q;c.g*=q;c.b*=q;if(in>0){float v=lum*(1+lit)*1.18f;v=.26f+.72f*v;c.r=176*v+((rn&15)-7)*.6f;c.g=192*v+((rn&15)-7)*.6f;c.b=170*v+((rn&15)-7)*.6f;if((ly<.092f&&ly>.086f)||(ly<.062f&&ly>.056f)){c.r*=.86f;c.g*=.86f;c.b*=.86f;}}}
			if(l==7){float dx=(lx+.004f)/.010f,dy=(ly-.045f)/.014f,d=dx*dx+dy*dy;if(d<1){float q=1-.45f*(1-d);c.r*=q;c.g*=q;c.b*=q;}}
			break;}
		case BO_FAT:{if(c.a<=0||brief)break;float q=1;if(l==7||l==8||l==6){float dy=(wy-.03f)/.26f,d=u*u*.8f+dy*dy;q=1+.16f*(1-d)-.12f*dy*(dy<0?-1.5f:.1f);if(l==8){for(int e=0;e<2;e++){float dx=(lx-(e?.085f:-.085f))/.085f,ey=(ly-.13f)/.075f,r=dx*dx+ey*ey;if(r<1)q+=.12f*(1-r);else if(ey<0&&r<1.4f)q-=.22f*(1.4f-r);}}if(l==7){float dx=lx/.016f,ey=(ly-.02f)/.012f,r=dx*dx+ey*ey;if(r<1)q-=.5f*(1-r);}}else q=1.06f-.22f*u*u*u*u;
			if(!(head&&(ly>.15f||lum<.45f))){c.r=c.r*q*1.04f+6;c.g=c.g*q;c.b=c.b*q*.98f;}break;}
		case BO_THIN:{if(c.a<=0)break;float q=.97f,bl=(o[2].r+o[2].g+o[2].b)/765;if(!brief&&!(head&&ly>.15f)){BPix m={0,0,0,0};for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){int a=(int)sx+i,b=row+j;if(a>=0&&b>=0&&a<w&&b<h)m.a+=s(2,a,b).a;}m.a/=25;q+=(m.a-.6f)*(l==8?.30f:torso?.16f:.12f)+(bl-.35f)*.05f;q-=.12f*u*u;}if(head&&ly<.07f&&u*u>.28f&&u*u<.8f&&ly>-.01f)q-=.18f;c.r*=q;c.g*=q;c.b*=q*1.02f;break;}
		case BO_STRONG:{if(c.a<=0||brief)break;if(head&&(ly>.15f||lum<.4f))break;float ml=o[1].a>.3f?(o[1].r*.2f+o[1].g*.5f+o[1].b*.3f)/255:.3f,q=head?1:.80f+.62f*ml;if(q>1.22f)q=1.22f;float t=head?1.f:.6f;c.r=c.r*q*(1-.0f*t)*1.02f;c.g=c.g*q*.90f;c.b=c.b*q*.80f;break;}
		case BO_ROBOT:{float sh=1.12f-.62f*(u+.35f)*(u+.35f);if(sh<.35f)sh=.35f;float px=lx*26,py=ly*(arm?18:14);int ix=(int)floorf(px),iy=(int)floorf(py);float fx=px-ix,fy=py-iy;(void)fx;
			if(c.a>0){float v=sh*(.80f+.35f*lum)+((rn&15)-7)*.004f;float R=150,G=160,B=172;if(fy<.10f){v*=.55f;}else if(fy<.2f)v*=1.15f;float ex=fabsf(u);if(ex>.60f&&ex<.80f&&fy>.40f&&fy<.66f)v*=((fy>.53f)?1.35f:.6f);if(bhash(iy*7+l,3)<42){R=168;G=120;B=44;}if(bhash(iy*5+l,(int)(u*3+9))<14){R=136;G=84;B=58;v*=.9f;}
				if(head){R=158;G=166;B=178;v=sh*1.02f+((rn&15)-7)*.004f;if(ly>.165f&&ly<.175f)v*=.5f;for(int e=0;e<2;e++){float dx=(lx-(e?.0397f:-.0376f))/.026f,dy=(ly-.0896f)/.022f,d=dx*dx+dy*dy;if(d<1){float g=1.25f-d;R=255;G=60*g;B=30*g;v=g*.95f;if(d<.12f){G=200;B=150;v=1;}}else if(d<1.7f){v*=.4f;}}
					if(fabsf(lx+.004f)<.046f&&ly>-.016f&&ly<.026f){int t=(int)floorf((lx+.5f)*110);v*=(t&1)?.28f:.85f;}if(fabsf(lx+.006f)<.012f&&ly>.035f&&ly<.07f)v*=.72f;}
				if(l==8){float dx=(lx-.03f)/.036f,dy=(ly-.19f)/.036f,d=dx*dx+dy*dy;if(d<1){R=90;G=190;B=255;v=1.2f-.6f*d;}else if(d<1.6f)v*=.45f;}
				c={R*v,G*v,B*v,c.a};}
			if(o[1].a>0){int t=((int)floorf((u+1)*(torso?9:4)+sinf(ly*22+l)*.9f))%5;if(t<0)t+=5;static const unsigned char W[5][3]={{186,40,34},{40,44,52},{206,168,40},{46,92,170},{120,126,134}};float f=(u+1)*(torso?9:4)+sinf(ly*22+l)*.9f;f-=floorf(f);float v=.45f+1.1f*f*(1-f)*2;o[1]={W[t][0]*v,W[t][1]*v,W[t][2]*v,o[1].a};}
			if(o[2].a>0){float v=(o[2].r+o[2].g+o[2].b)/765;v=v*1.25f+.05f;o[2].r=150*v;o[2].g=160*v;o[2].b=176*v;}break;}
		case BO_SKEL:{if(o[2].a>0){float v=1.06f;o[2].r*=v;o[2].g*=v;o[2].b*=v;}c=o[2];if(o[2].a<.35f)c.a=0;o[1]={0,0,0,0};break;}
		case BO_JELLY:{if(c.a<=0)break;float v=.62f+.62f*lum,ed=u*u;BPix b=o[2];float R=44+60*(1-ed),G=196+30*(1-ed),B=70+40*(1-ed);float q=.42f*b.a*(1-ed*.5f);R=R*v*(1-q)+b.r*q;G=G*v*(1-q)+b.g*q;B=B*v*(1-q)+b.b*q;float hl=(u+.38f)*(u+.38f);if(hl<.05f){float g=(.05f-hl)*20*.55f;R+=(225-R)*g;G+=(255-G)*g;B+=(225-B)*g;}if((bhash((int)(lx*70),(int)(ly*70))&63)==5){R+=50;G+=40;B+=50;}if(head&&lum<.45f&&ly<.16f){R*=.4f;G*=.5f;B*=.4f;}c={R,G,B,c.a};
			if(o[1].a>0){float m=(o[1].r+o[1].g+o[1].b)/765;o[1]={40*m*2,190*m*1.6f,60*m*2,o[1].a};}break;}
		}
		if(t>0&&body<BO_ROBOT){BPix q=c0;if(body==BO_WOMAN){float v=.26f+.72f*lum*1.18f;q.r=176*v+((rn&15)-7)*.6f;q.g=192*v+((rn&15)-7)*.6f;q.b=170*v+((rn&15)-7)*.6f;}c.r+=(q.r-c.r)*t;c.g+=(q.g-c.g)*t;c.b+=(q.b-c.b)*t;}
		for(int L=0;L<3;L++){BPix&p=o[L];if(L&&c.a<=0&&body!=BO_SKEL)p.a=0;p.r=p.r<0?0:p.r>255?255:p.r;p.g=p.g<0?0:p.g>255?255:p.g;p.b=p.b<0?0:p.b>255?255:p.b;out[L*w+x]=p;}}}
// blood of the body: oil for the robot, dust for the skeleton, green for the jelly. Only colours that look like blood are changed
static inline unsigned bloodMap(int body,unsigned c){if(body<BO_ROBOT)return c;int r=c>>16&255,g=c>>8&255,b=c&255;if(r<g*2+8||r<b*2+8)return c;int v=r;if(body==BO_ROBOT){v=v/5;return v<<16|v<<8|(v+4);}if(body==BO_SKEL){v=110+v/2;if(v>235)v=235;return v<<16|(v*94/100)<<8|(v*80/100);}return (v/4)<<16|(v+40>255?255:v+40)<<8|(v/3);}
