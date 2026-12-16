#include "photo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <new>
#include "img/JPEGDEC.h"
#undef MOTOSHORT
#undef MOTOLONG
#undef INTELSHORT
#undef INTELLONG
#undef REGISTER_WIDTH
#include "img/PNGdec.h"
#ifdef __NDS__
#define phAlloc malloc
#define phFree free
#else
#define phAlloc(n) linearAlloc(n)
#define phFree(p) linearFree(p)
#endif
// full decoder, only for what the streaming ones cannot do well (progressive JPEG, interlaced PNG)
static void*stA(size_t n){u32*p=(u32*)phAlloc(n+16);if(!p)return 0;p[0]=n;return p+4;}
static void stF(void*p){if(p)phFree((u32*)p-4);}
static void*stR(void*p,size_t n){if(!p)return stA(n);u32 o=((u32*)p)[-4];if(o>=n)return p;void*q=stA(n);if(q){memcpy(q,p,o);stF(p);}return q;}
#define STBI_MALLOC stA
#define STBI_FREE stF
#define STBI_REALLOC stR
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_GIF
#define STBI_NO_PSD
#define STBI_NO_PIC
#define STBI_NO_PNM
#define STBI_NO_TGA
#define STBI_NO_BMP
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_NO_FAILURE_STRINGS
#define STBI_NO_THREAD_LOCALS
#define STB_IMAGE_STATIC
#define STBI_ASSERT(x)
#define STB_IMAGE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "img/stb_image.h"
#pragma GCC diagnostic pop
Photo gPh;
void photoFree(){if(gPh.px)phFree(gPh.px);gPh.px=0;gPh.w=gPh.h=0;}
bool photoNew(int w,int h){if(gPh.px&&gPh.w==w&&gPh.h==h)return true;photoFree();if(w<1||h<1)return false;gPh.px=(u16*)phAlloc((u32)w*h*2+64);if(!gPh.px)return false;gPh.w=w;gPh.h=h;memset(gPh.px,0,w*h*2);return true;}
// ---- box-filter sink for sources that arrive line by line ------------------
struct Sink{int w,h,oy,n;u32*acc;u16*cnt;
	bool begin(int W,int H){w=W;h=H;int m=W>H?W:H,ow=W,oh=H;if(m>PHSIDE){ow=(long long)W*PHSIDE/m;oh=(long long)H*PHSIDE/m;if(ow<1)ow=1;if(oh<1)oh=1;}if(!photoNew(ow,oh))return false;acc=(u32*)calloc(ow,12);cnt=(u16*)calloc(ow,2);oy=0;n=0;return acc&&cnt;}
	void flush(){if(!n)return;u16*o=gPh.px+oy*gPh.w;for(int i=0;i<gPh.w;i++){u32 c=cnt[i]?cnt[i]:1;o[i]=(acc[i*3]/c>>3)<<11|(acc[i*3+1]/c>>2)<<5|(acc[i*3+2]/c>>3);}memset(acc,0,gPh.w*12);memset(cnt,0,gPh.w*2);n=0;}
	void row(int y){int t=(long long)y*gPh.h/h;if(t!=oy){flush();oy=t;}n++;}
	inline void add(int x,int r,int g,int b){int t=w==gPh.w?x:(int)((u32)x*gPh.w/w);acc[t*3]+=r;acc[t*3+1]+=g;acc[t*3+2]+=b;cnt[t]++;}
	void end(){flush();free(acc);free(cnt);acc=0;cnt=0;}};
static Sink sk;
// ---- JPEG ------------------------------------------------------------------
static void*fOpen(const char*n,int32_t*sz){FILE*f=fopen(n,"rb");if(!f)return 0;fseek(f,0,SEEK_END);*sz=ftell(f);fseek(f,0,SEEK_SET);return f;}
static void fClose(void*h){if(h)fclose((FILE*)h);}
static int32_t jRead(JPEGFILE*p,uint8_t*b,int32_t n){n=fread(b,1,n,(FILE*)p->fHandle);p->iPos+=n;return n;}
static int32_t jSeek(JPEGFILE*p,int32_t o){fseek((FILE*)p->fHandle,o,SEEK_SET);p->iPos=o;return o;}
static int jStep;
static int jDraw(JPEGDRAW*d){for(int y=0;y<d->iHeight;y++){int Y=d->y+y;if(Y%jStep)continue;Y/=jStep;if(Y>=gPh.h)break;u16*o=gPh.px+Y*gPh.w;const u16*s=d->pPixels+y*d->iWidth;for(int x=0;x<d->iWidthUsed;x++){int X=d->x+x;if(X%jStep)continue;X/=jStep;if(X<gPh.w)o[X]=s[x];}}return 1;}
static int stRd(void*u,char*d,int n){return fread(d,1,n,(FILE*)u);}static void stSk(void*u,int n){fseek((FILE*)u,n,SEEK_CUR);}static int stEo(void*u){return feof((FILE*)u);}
static int fullDecode(const char*path){
	FILE*f=fopen(path,"rb");if(!f)return PH_NOFILE;stbi_io_callbacks cb={stRd,stSk,stEo};int w=0,h=0,c=0;if(!stbi_info_from_callbacks(&cb,f,&w,&h,&c)||w<1||h<1){fclose(f);return PH_BAD;}
	if((long long)w*h>4000000){fclose(f);return PH_MEM;}fseek(f,0,SEEK_SET);photoFree();u8*p=stbi_load_from_callbacks(&cb,f,&w,&h,&c,3);fclose(f);if(!p)return PH_MEM;
	if(!sk.begin(w,h)){stbi_image_free(p);return PH_MEM;}for(int y=0;y<h;y++){sk.row(y);const u8*s=p+(size_t)y*w*3;for(int x=0;x<w;x++,s+=3)sk.add(x,s[0],s[1],s[2]);}sk.end();stbi_image_free(p);return PH_OK;}
static int loadJpeg(const char*path){
	JPEGDEC*j=new(std::nothrow)JPEGDEC;if(!j)return PH_MEM;int res=PH_BAD;
	if(j->open(path,fOpen,fClose,jRead,jSeek,jDraw)){
		int w=j->getWidth(),h=j->getHeight(),o=j->getOrientation(),m=w>h?w:h;bool prog=j->getJPEGType()==JPEG_MODE_PROGRESSIVE;
		if(prog&&m/8<400){j->close();delete j;int r=fullDecode(path);if(r==PH_OK){if(o==3)photoRotate(2);else if(o==6)photoRotate(1);else if(o==8)photoRotate(3);return r;}
			j=new(std::nothrow)JPEGDEC;if(!j)return PH_MEM;if(!j->open(path,fOpen,fClose,jRead,jSeek,jDraw)){delete j;return PH_BAD;}}
		int s=1;if(prog)s=8;else while(s<8&&m/s>PHSIDE)s*=2;jStep=1;while(m/s/jStep>PHSIDE)jStep++;
		if(!photoNew(((w+s-1)/s+jStep-1)/jStep,((h+s-1)/s+jStep-1)/jStep))res=PH_MEM;
		else{j->setPixelType(RGB565_LITTLE_ENDIAN);int opt=s==2?JPEG_SCALE_HALF:s==4?JPEG_SCALE_QUARTER:s==8?JPEG_SCALE_EIGHTH:0;res=j->decode(0,0,opt)||j->getLastError()==JPEG_SUCCESS?PH_OK:PH_BAD;if(res==PH_OK){if(o==3)photoRotate(2);else if(o==6)photoRotate(1);else if(o==8)photoRotate(3);}}
		j->close();}
	delete j;return res;}
// ---- PNG -------------------------------------------------------------------
static int32_t pRead(PNGFILE*p,uint8_t*b,int32_t n){n=fread(b,1,n,(FILE*)p->fHandle);p->iPos+=n;return n;}
static int32_t pSeek(PNGFILE*p,int32_t o){fseek((FILE*)p->fHandle,o,SEEK_SET);p->iPos=o;return o;}
static int pDraw(PNGDRAW*d){ // transparent areas become white
	sk.row(d->y);const u8*s=d->pPixels;int w=d->iWidth,bpp=d->iBpp;
	for(int x=0;x<w;x++){int r,g,b,a=255;switch(d->iPixelType){
		case PNG_PIXEL_TRUECOLOR:r=s[x*3];g=s[x*3+1];b=s[x*3+2];break;case PNG_PIXEL_TRUECOLOR_ALPHA:r=s[x*4];g=s[x*4+1];b=s[x*4+2];a=s[x*4+3];break;
		case PNG_PIXEL_GRAY_ALPHA:r=g=b=s[x*2];a=s[x*2+1];break;
		default:{int v;if(bpp==8)v=s[x];else{int per=8/bpp;v=(s[x/per]>>((per-1-x%per)*bpp))&((1<<bpp)-1);}if(d->iPixelType==PNG_PIXEL_INDEXED){r=d->pPalette[v*3];g=d->pPalette[v*3+1];b=d->pPalette[v*3+2];if(d->iHasAlpha)a=d->pPalette[768+v];}else r=g=b=bpp==8?v:v*255/((1<<bpp)-1);}}
		if(a<255){r=255+(r-255)*a/255;g=255+(g-255)*a/255;b=255+(b-255)*a/255;}sk.add(x,r,g,b);}
	return 1;}
static int loadPng(const char*path){
	PNG*p=new(std::nothrow)PNG;if(!p)return PH_MEM;int res=PH_BAD;bool full=false;
	if(p->open(path,fOpen,fClose,pRead,pSeek,pDraw)==PNG_SUCCESS){if(p->isInterlaced()||p->getBpp()==16)full=true;else if(!sk.begin(p->getWidth(),p->getHeight()))res=PH_MEM;else{int r=p->decode(0,0);sk.end();if(r==PNG_SUCCESS)res=PH_OK;else full=r==PNG_TOO_BIG||r==PNG_UNSUPPORTED_FEATURE;}p->close();}else full=true;
	delete p;return full?fullDecode(path):res;}
// ---- BMP -------------------------------------------------------------------
static int loadBmp(const char*path){
	FILE*f=fopen(path,"rb");if(!f)return PH_NOFILE;u8 h[54];int res=PH_BAD;auto L=[&](int o){return(int)(h[o]|h[o+1]<<8|h[o+2]<<16|(u32)h[o+3]<<24);};u8*ln=0,*pal=0;
	if(fread(h,1,54,f)==54&&h[0]=='B'&&h[1]=='M'){int off=L(10),hs=L(14),w=L(18),hh=L(22),bpp=h[28]|h[29]<<8,cmp=L(30);bool up=hh>0;if(!up)hh=-hh;int st=(w*bpp+31)/32*4;
		if(w>0&&hh>0&&w<16384&&hh<16384&&(cmp==0||cmp==3)&&(bpp==24||bpp==32||bpp==16||bpp==8)){
			ln=(u8*)malloc(st);pal=(u8*)calloc(256,4);if(bpp==8){fseek(f,14+hs,SEEK_SET);fread(pal,4,256,f);}
			if(!ln||!pal||!sk.begin(w,hh))res=PH_MEM;else{res=PH_OK;for(int y=0;y<hh;y++){fseek(f,off+(long)(up?hh-1-y:y)*st,SEEK_SET);if(fread(ln,1,st,f)!=(size_t)st){if(!y)res=PH_BAD;break;}sk.row(y);
				for(int x=0;x<w;x++){if(bpp==24)sk.add(x,ln[x*3+2],ln[x*3+1],ln[x*3]);else if(bpp==32)sk.add(x,ln[x*4+2],ln[x*4+1],ln[x*4]);else if(bpp==8){u8*q=pal+ln[x]*4;sk.add(x,q[2],q[1],q[0]);}else{int v=ln[x*2]|ln[x*2+1]<<8;if(cmp==3)sk.add(x,(v>>11)<<3,(v>>5&63)<<2,(v&31)<<3);else sk.add(x,(v>>10&31)<<3,(v>>5&31)<<3,(v&31)<<3);}}}sk.end();}}}
	free(ln);free(pal);fclose(f);return res;}
int photoLoad(const char*path){ // the content decides, not the extension
	FILE*f=fopen(path,"rb");if(!f)return PH_NOFILE;u8 m[4]={0};fread(m,1,4,f);fclose(f);int r=PH_BAD;
	if(m[0]==0xFF&&m[1]==0xD8)r=loadJpeg(path);else if(m[0]==0x89&&m[1]=='P')r=loadPng(path);else if(m[0]=='B'&&m[1]=='M')r=loadBmp(path);
	if(r!=PH_OK)photoFree();return r;}
void photoRotate(int q){q&=3;if(!q||!gPh.px)return;int w=gPh.w,h=gPh.h;if(q==2){for(int i=0,j=w*h-1;i<j;i++,j--){u16 t=gPh.px[i];gPh.px[i]=gPh.px[j];gPh.px[j]=t;}return;}
	u16*n=(u16*)phAlloc((u32)w*h*2+64);if(!n)return;for(int y=0;y<h;y++)for(int x=0;x<w;x++){if(q==1)n[x*h+(h-1-y)]=gPh.px[y*w+x];else n[(w-1-x)*h+y]=gPh.px[y*w+x];}phFree(gPh.px);gPh.px=n;gPh.w=h;gPh.h=w;}
void photoFit(Crop&c){c.cx=gPh.w*.5f;c.cy=gPh.h*.5f;float a=(float)gPh.w/FACEW,b=(float)gPh.h/FACEH;c.s=(a<b?a:b)*.78f;}
void photoClamp(Crop&c){float lo=.25f,hi=1.6f*(gPh.w>gPh.h?gPh.w:gPh.h)/FACEW;if(hi<.6f)hi=.6f;if(c.s<lo)c.s=lo;if(c.s>hi)c.s=hi;if(c.cx<0)c.cx=0;if(c.cy<0)c.cy=0;if(c.cx>gPh.w)c.cx=gPh.w;if(c.cy>gPh.h)c.cy=gPh.h;}
void photoToFace(const Crop&c,u16*out){
	int st=(int)(c.s*65536),n=(int)(c.s+.5f);if(n<1)n=1;if(n>8)n=8;int X0=(int)((c.cx-FACEW*.5f*c.s)*65536.f),Y0=(int)((c.cy-FACEH*.5f*c.s)*65536.f);static u8 rgb[FACEW*FACEH][3];long long sum=0;int cnt=0;
	for(int y=0;y<FACEH;y++)for(int x=0;x<FACEW;x++){u32 r=0,g=0,b=0,k=0;for(int j=0;j<n;j++)for(int i=0;i<n;i++){int px=(X0+x*st+(int)((long long)st*(2*i+1)/(2*n)))>>16,py=(Y0+y*st+(int)((long long)st*(2*j+1)/(2*n)))>>16;if(px<0||py<0||px>=gPh.w||py>=gPh.h)continue;u32 v=gPh.px[py*gPh.w+px];r+=v>>11;g+=v>>5&63;b+=v&31;k++;}
		u8*q=rgb[y*FACEW+x];if(!k){out[y*FACEW+x]=FACE_NONE;continue;}out[y*FACEW+x]=0;q[0]=r*255/(31*k);q[1]=g*255/(63*k);q[2]=b*255/(31*k);int dx=(2*x-FACEW)*100/FACEW,dy=(2*y-FACEH)*100/FACEH;if(dx*dx+dy*dy<6400){sum+=(q[0]*77+q[1]*150+q[2]*29)>>8;cnt++;}}
	// indoor selfies are dark and the game is darker: bring the face to a readable level
	int mean=cnt?(int)(sum/cnt):128;if(mean<8)mean=8;int gain=142*256/mean;if(gain<220)gain=220;if(gain>520)gain=520;
	for(int i=0;i<FACEW*FACEH;i++)if(out[i]!=FACE_NONE){int v[3];for(int k=0;k<3;k++){v[k]=rgb[i][k]*gain>>8;if(v[k]>200)v[k]=200+(v[k]-200)/3;if(v[k]>255)v[k]=255;}out[i]=(v[0]>>3)<<11|(v[1]>>2)<<5|v[2]>>3;if(out[i]==FACE_NONE)out[i]^=1;}
}
bool faceSave(const char*path,const u16*f){FILE*o=fopen(path,"wb");if(!o)return false;u16 h[4]={0x4754,0x3146,FACEW,FACEH};bool ok=fwrite(h,1,8,o)==8&&fwrite(f,2,FACEW*FACEH,o)==FACEW*FACEH;fclose(o);return ok;}
bool faceLoad(const char*path,u16*f){FILE*i=fopen(path,"rb");if(!i)return false;u16 h[4]={0};bool ok=fread(h,1,8,i)==8&&h[0]==0x4754&&h[1]==0x3146&&h[2]==FACEW&&h[3]==FACEH&&fread(f,2,FACEW*FACEH,i)==FACEW*FACEH;fclose(i);return ok;}
static bool isPic(const char*n){const char*e=strrchr(n,'.');if(!e)return false;static const char*X[]={".jpg",".jpeg",".png",".bmp",".mpo"};for(const char*x:X)if(!strcasecmp(e,x))return true;return false;}
int dirList(const char*path,DirE*e,int mx){
	DIR*d=opendir(path);if(!d)return -1;int n=0;struct dirent*x;while((x=readdir(d))&&n<mx){if(x->d_name[0]=='.')continue;bool dir=x->d_type==DT_DIR;if(!dir&&!isPic(x->d_name))continue;if(strlen(x->d_name)>=sizeof e->name)continue;strcpy(e[n].name,x->d_name);e[n].dir=dir;n++;}closedir(d);
	for(int i=1;i<n;i++){DirE t=e[i];int j=i;while(j>0&&(e[j-1].dir<t.dir||(e[j-1].dir==t.dir&&strcasecmp(e[j-1].name,t.name)>0))){e[j]=e[j-1];j--;}e[j]=t;}return n;}
bool bmpSave(const char*path,int w,int h,void(*row)(int,u8*,void*),void*u){
	FILE*f=fopen(path,"wb");if(!f)return false;int st=(w*3+3)&~3,sz=54+st*h;u8 hd[54]={'B','M'};auto P4=[&](int o,int v){for(int i=0;i<4;i++)hd[o+i]=v>>(8*i);};P4(2,sz);P4(10,54);P4(14,40);P4(18,w);P4(22,h);hd[26]=1;hd[28]=24;P4(34,st*h);bool ok=fwrite(hd,1,54,f)==54;u8*ln=(u8*)calloc(st,1);if(!ln)ok=false;
	for(int y=h-1;y>=0&&ok;y--){row(y,ln,u);ok=fwrite(ln,1,st,f)==(size_t)st;}free(ln);return fclose(f)==0&&ok;}
