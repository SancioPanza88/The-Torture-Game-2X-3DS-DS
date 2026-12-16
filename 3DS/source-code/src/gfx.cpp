#include "gfx.h"
#include "data.h"
#include "shader_shbin.h"
#define MAXV 12288
#define MAXC 700
struct Cmd{u8 tex,mode,blend,layer;s16 sc;u16 first,count;};
static Vtx*vb[2];static int vbi,nv;static Cmd cmds[LS_COUNT][MAXC];static int nc[LS_COUNT];
static int curL,curLayer,curSc=-1;
static C3D_Tex tex[TX_COUNT];
static C3D_RenderTarget*tgTop[2],*tgBot,*tgSurf[4];
static DVLB_s*dvlb;static shaderProgram_s prog;static int uProj,uUv;
bool gRibbon;V2f gNa,gNb;float gCpuMs,gGpuMs;int gVerts,gCmds;const SpriteDef*gSpr=SPRITES;
static const int TW[TX_COUNT]={512,512,256,256,512,BODY_TEX,BODY_TEX,BODY_TEX,512,BODY_TEX,BODY_TEX,BODY_TEX,512,512,512},TH[TX_COUNT]={512,512,256,256,512,BODY_TEX,BODY_TEX,BODY_TEX,512,BODY_TEX,BODY_TEX,BODY_TEX,512,512,512};
static void loadTex(int id,GPU_TEXCOLOR f){C3D_TexInit(&tex[id],TW[id],TH[id],f);C3D_TexSetFilter(&tex[id],GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&tex[id],GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);}
u8*gfxTexData(int id){return(u8*)tex[id].data;}
void gfxTexReady(int id){C3D_TexFlush(&tex[id]);}
void gfxSetup(){
	gfxInitDefault();gfxSet3D(true);C3D_Init(C3D_DEFAULT_CMDBUF_SIZE*2);
	const u32 TOPF=GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);
	tgTop[0]=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,-1);tgTop[1]=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,-1);tgBot=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,-1);
	C3D_RenderTargetSetOutput(tgTop[0],GFX_TOP,GFX_LEFT,TOPF);C3D_RenderTargetSetOutput(tgTop[1],GFX_TOP,GFX_RIGHT,TOPF);C3D_RenderTargetSetOutput(tgBot,GFX_BOTTOM,GFX_LEFT,TOPF);
	loadTex(TX_UI,GPU_A8);loadTex(TX_LOGO,GPU_RGBA8);loadTex(TX_TOOLS,GPU_RGBA8);loadTex(TX_ART,GPU_RGBA8);loadTex(TX_ART2,GPU_RGBA8);loadTex(TX_BRUSH,GPU_A8);loadTex(TX_ROOM,GPU_RGB565);loadTex(TX_SKIN0,GPU_RGBA8);loadTex(TX_MUSCLE0,GPU_RGBA8);loadTex(TX_BONE0,GPU_RGBA8);loadTex(TX_PHOTO,GPU_RGB565);
	static const int ids[4]={TX_SKIN,TX_MUSCLE,TX_BONE,TX_CANVAS};
	for(int i=0;i<4;i++){int t=ids[i];C3D_TexInitVRAM(&tex[t],TW[t],TH[t],GPU_RGBA8);C3D_TexSetFilter(&tex[t],GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&tex[t],GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);tgSurf[i]=C3D_RenderTargetCreateFromTex(&tex[t],GPU_TEXFACE_2D,0,-1);}
	dvlb=DVLB_ParseFile((u32*)shader_shbin,shader_shbin_size);shaderProgramInit(&prog);shaderProgramSetVsh(&prog,&dvlb->DVLE[0]);C3D_BindProgram(&prog);
	uProj=shaderInstanceGetUniformLocation(prog.vertexShader,"projection");uUv=shaderInstanceGetUniformLocation(prog.vertexShader,"uvpos");
	C3D_AttrInfo*ai=C3D_GetAttrInfo();AttrInfo_Init(ai);AttrInfo_AddLoader(ai,0,GPU_FLOAT,2);AttrInfo_AddLoader(ai,1,GPU_FLOAT,2);AttrInfo_AddLoader(ai,2,GPU_UNSIGNED_BYTE,4);
	C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_CullFace(GPU_CULL_NONE);
	for(int i=0;i<2;i++)vb[i]=(Vtx*)linearAlloc(MAXV*sizeof(Vtx));
	gBegin();
}
void gBegin(){nv=0;for(int i=0;i<LS_COUNT;i++)nc[i]=0;curL=LS_WORLD;curLayer=0;curSc=-1;}
void gList(int l,int layer){curL=l;curLayer=layer;curSc=-1;}
void gScissor(int s){curSc=s;}
Vtx*gAlloc(int t,int mode,int blend,int n){
	static Vtx dump[64];
	if(nv+n>MAXV)return dump;
	Cmd*c=nc[curL]?&cmds[curL][nc[curL]-1]:0;
	if(c&&c->tex==t&&c->mode==mode&&c->blend==blend&&c->layer==curLayer&&c->sc==curSc&&c->first+c->count==nv)c->count+=n;
	else{if(nc[curL]>=MAXC)return dump;c=&cmds[curL][nc[curL]++];c->tex=t;c->mode=mode;c->blend=blend;c->layer=curLayer;c->sc=curSc;c->first=nv;c->count=n;}
	Vtx*v=vb[vbi]+nv;nv+=n;return v;
}
void gQuad(int t,int mode,int blend,const V2f p[4],float u0,float v0,float u1,float v1,u32 c){
	Vtx*v=gAlloc(t,mode,blend,6);
	v[0]={p[0].x,p[0].y,u0,v0,c};v[1]={p[1].x,p[1].y,u1,v0,c};v[2]={p[2].x,p[2].y,u1,v1,c};
	v[3]=v[0];v[4]=v[2];v[5]={p[3].x,p[3].y,u0,v1,c};
}
void gQuadUV(int t,int mode,int blend,const V2f p[4],const V2f q[4],u32 c){Vtx*v=gAlloc(t,mode,blend,6);static const u8 O[6]={0,1,2,0,2,3};for(int i=0;i<6;i++)v[i]={p[O[i]].x,p[O[i]].y,q[O[i]].x,q[O[i]].y,c};}
static const float IW[15]={1/512.f,1/512.f,1/256.f,0,0,0,0,0,0,0,0,0,0,1/512.f,1/512.f},IH[15]={1/512.f,1/512.f,1/256.f,0,0,0,0,0,0,0,0,0,0,1/512.f,1/512.f};
static void sprQuad(int spr,int mode,float x,float y,float rot,float sx,float sy,u32 c,int blend,float scale,float f0,float f1){
	const SpriteDef&s=SPRITES[spr];float w=s.ww*sx*scale,h=s.wh*sy*scale,x0=(f0-s.px)*w,x1=(f1-s.px)*w,y0=-s.py*h,y1=(1-s.py)*h;
	float cs=1,sn=0;if(rot!=0){cs=cosf(rot);sn=sinf(rot);}
	V2f p[4]={{x+x0*cs-y0*sn,y+x0*sn+y0*cs},{x+x1*cs-y0*sn,y+x1*sn+y0*cs},{x+x1*cs-y1*sn,y+x1*sn+y1*cs},{x+x0*cs-y1*sn,y+x0*sn+y1*cs}};
	float iw=IW[s.atlas],ih=IH[s.atlas];
	gQuad(s.atlas,mode,blend,p,(s.x+s.w*f0)*iw,s.y*ih,(s.x+s.w*f1)*iw,(s.y+s.h)*ih,c);
}
void gSprite(int spr,float x,float y,float rot,float sx,float sy,u32 c,int blend,float scale){sprQuad(spr,SPRITES[spr].atlas&&SPRITES[spr].atlas<TX_ART?M_ALPHA:M_TEX,x,y,rot,sx,sy,c,blend,scale,0,1);}
void gSpriteMode(int spr,int mode,float x,float y,float rot,float sx,float sy,u32 c,int blend,float scale){sprQuad(spr,mode,x,y,rot,sx,sy,c,blend,scale,0,1);}
void gSpriteClip(int spr,float x,float y,float rot,float sx,float sy,u32 c,float a,float b){if(b>a)sprQuad(spr,SPRITES[spr].atlas&&SPRITES[spr].atlas<TX_ART?M_ALPHA:M_TEX,x,y,rot,sx,sy,c,B_PREMUL,1,a,b);}
void gStroke(int spr,int mode,float x0,float y0,float x1,float y1,float width,float f0,float f1,u32 c,int blend){
	const SpriteDef&s=SPRITES[spr];float dx=x1-x0,dy=y1-y0,l=sqrtf(dx*dx+dy*dy);if(l<1e-6f)return;float nx=-dy/l*width*.5f,ny=dx/l*width*.5f,mx=nx,my=ny;if(gRibbon){nx=gNa.x*width*.5f;ny=gNa.y*width*.5f;mx=gNb.x*width*.5f;my=gNb.y*width*.5f;}
	V2f p[4]={{x0-nx,y0-ny},{x1-mx,y1-my},{x1+mx,y1+my},{x0+nx,y0+ny}};float iw=IW[s.atlas],ih=IH[s.atlas];
	gQuad(s.atlas,mode,blend,p,(s.x+s.w*f0)*iw,s.y*ih,(s.x+s.w*f1)*iw,(s.y+s.h)*ih,c);
}
void gLine(float x0,float y0,float x1,float y1,float w,u32 c,int blend){
	float dx=x1-x0,dy=y1-y0,l=sqrtf(dx*dx+dy*dy);if(l<1e-6f){dx=1;dy=0;l=1;}dx/=l;dy/=l;float e=w*.35f;
	gStroke(S_Line,M_ALPHA,x0-dx*e,y0-dy*e,x1+dx*e,y1+dy*e,w*1.35f,.2f,.8f,c,blend);
}
static void uiQuad(const SpriteDef&s,float x,float y,float w,float h,float a,float b,float cc,float d,u32 c){
	V2f p[4]={{x,y},{x+w,y},{x+w,y+h},{x,y+h}};gQuad(s.atlas,M_ALPHA,B_PREMUL,p,(s.x+a)*IW[s.atlas],(s.y+b)*IH[s.atlas],(s.x+cc)*IW[s.atlas],(s.y+d)*IH[s.atlas],c);
}
void gRect(float x,float y,float w,float h,u32 c){const SpriteDef&s=SPRITES[S_UWhite];uiQuad(s,x,y,w,h,3,3,5,5,c);}
void gRound(float x,float y,float w,float h,u32 c,float r){
	const SpriteDef&s=SPRITES[S_Round];const float q=7,S=24;if(r*2>h)r=h/2;if(r*2>w)r=w/2;
	float X[4]={x,x+r,x+w-r,x+w},Y[4]={y,y+r,y+h-r,y+h},U[4]={0,q,S-q,S};
	for(int j=0;j<3;j++)for(int i=0;i<3;i++)uiQuad(s,X[i],Y[j],X[i+1]-X[i],Y[j+1]-Y[j],U[i],U[j],U[i+1],U[j+1],c);
}
float gTextW(int f,const char*s){const GlyphDef*F=f?FONT1:FONT0;float w=0;for(;*s;s++)w+=F[(u8)*s].adv;return w;}
float gTextK=1;   // glyph scale, for labels that must fit a cell
float gText(int f,float x,float y,const char*s,u32 c,int al){
	if(gTextK!=1){const GlyphDef*F=f?FONT1:FONT0;float k=gTextK;if(al)x-=gTextW(f,s)*k*(al==1?.5f:1.f);for(;*s;s++){const GlyphDef&g=F[(u8)*s];if(g.w){float gx=x+g.ox*k,gy=y+g.oy*k;V2f p[4]={{gx,gy},{gx+g.w*k,gy},{gx+g.w*k,gy+g.h*k},{gx,gy+g.h*k}};gQuad(TX_UI,M_ALPHA,B_PREMUL,p,g.x/256.f,g.y/256.f,(g.x+g.w)/256.f,(g.y+g.h)/256.f,c);}x+=g.adv*k;}return x;}
	const GlyphDef*F=f?FONT1:FONT0;if(al)x-=gTextW(f,s)*(al==1?.5f:1.f);x=floorf(x+.5f);y=floorf(y+.5f);
	for(;*s;s++){const GlyphDef&g=F[(u8)*s];if(g.w){float gx=floorf(x+.5f)+g.ox,gy=y+g.oy;V2f p[4]={{gx,gy},{gx+g.w,gy},{gx+g.w,gy+g.h},{gx,gy+g.h}};
		gQuad(TX_UI,M_ALPHA,B_PREMUL,p,g.x/256.f,g.y/256.f,(g.x+g.w)/256.f,(g.y+g.h)/256.f,c);}x+=g.adv;}
	return x;
}
static void setMode(int m){
	C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvInit(e);
	if(m==M_TEX){C3D_TexEnvSrc(e,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,(GPU_TEVSRC)0);C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);}
	else if(m==M_ALPHA){C3D_TexEnvSrc(e,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,(GPU_TEVSRC)0);C3D_TexEnvOpRgb(e,GPU_TEVOP_RGB_SRC_ALPHA,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR);C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);}
	else{C3D_TexEnvSrc(e,C3D_RGB,GPU_TEXTURE1,GPU_TEXTURE0,(GPU_TEVSRC)0);C3D_TexEnvOpRgb(e,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA,GPU_TEVOP_RGB_SRC_COLOR);C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,(GPU_TEVSRC)0);C3D_TexEnvFunc(e,C3D_Both,GPU_MODULATE);}
}
static void setBlend(int b){
	if(b==B_PREMUL)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE_MINUS_SRC_ALPHA);
	else if(b==B_ATOP)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_DST_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ZERO,GPU_ONE);
	else if(b==B_ERASE)C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ZERO,GPU_ONE_MINUS_SRC_ALPHA,GPU_ZERO,GPU_ONE_MINUS_SRC_ALPHA);
	else C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
}
static void replay(int l,const C3D_Mtx*mt,int base){
	int lt=-1,lm=-1,lb=-1,ll=-1,ls=-2;
	for(int i=0;i<nc[l];i++){const Cmd&c=cmds[l][i];
		if(c.layer!=ll){C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uProj,&mt[c.layer]);ll=c.layer;}
		if(c.tex!=lt){C3D_TexBind(0,&tex[c.tex]);lt=c.tex;}
		if(c.mode!=lm){setMode(c.mode);lm=c.mode;if(lm==M_CLEAN)C3D_TexBind(1,&tex[base]);}
		if(c.blend!=lb){setBlend(c.blend);lb=c.blend;}
		if(c.sc!=ls){ls=c.sc;if(ls<0)C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);else{const LimbDef&L=LIMBS[ls];C3D_SetScissor(GPU_SCISSOR_NORMAL,L.ax,L.ay,L.ax+L.aw,L.ay+L.ah);}}
		C3D_DrawArrays(GPU_TRIANGLES,c.first,c.count);
	}
	if(ls>=0)C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);
}
static int resetMask=0;
void gfxKeepSurfaces(){resetMask=0;for(int i=0;i<4;i++)nc[LS_SKIN+i]=0;}
void gfxResetSurfaces(bool b,bool r){if(b)resetMask|=7;if(r)resetMask|=8;}
// stereo depth of each world layer: 0 room, 1 body, 2 tools
static const float DEPTH[4]={-.032f,0.f,.022f,0.f};
static struct{int t;u32*m;u32 n;bool back;}cpy[4];static int ncpy;void gfxCopy(int t,u32*m,u32 n,bool b){if(ncpy<4)cpy[ncpy++]={t,m,n,b};}
void gPresent(const Cam&top,const Cam&bot,float slider,bool botWorld){
	if(resetMask){static const int src[4]={TX_SKIN0,TX_MUSCLE0,TX_BONE0,TX_ROOM};int sl=curL,sy=curLayer;
		for(int i=0;i<4;i++)if(resetMask>>i&1){nc[LS_SKIN+i]=0;gList(LS_SKIN+i);float W=TW[src[i]],H=TH[src[i]];V2f p[4]={{0,0},{W,0},{W,H},{0,H}};gQuad(src[i],M_TEX,B_REPLACE,p,0,0,1,1,0xffffffff);}
		resetMask=0;gList(sl,sy);}
	GSPGPU_FlushDataCache(vb[vbi],nv*sizeof(Vtx));
	gVerts=nv;gCmds=0;for(int i=0;i<LS_COUNT;i++)gCmds+=nc[i];
	C3D_FrameBegin(C3D_FRAME_SYNCDRAW);u64 t0=svcGetSystemTick();
	for(int i=0;i<ncpy;i++){u32*a=(u32*)tex[cpy[i].t].data;C3D_SyncTextureCopy(cpy[i].back?cpy[i].m:a,0,cpy[i].back?a:cpy[i].m,0,cpy[i].n,8);}ncpy=0;
	C3D_BufInfo*bi=C3D_GetBufInfo();BufInfo_Init(bi);BufInfo_Add(bi,vb[vbi],sizeof(Vtx),3,0x210);
	C3D_Mtx m[4];static const int base[4]={TX_SKIN0,TX_MUSCLE0,TX_BONE0,TX_ROOM},dst[4]={TX_SKIN,TX_MUSCLE,TX_BONE,TX_CANVAS};
	for(int i=0;i<4;i++)if(nc[LS_SKIN+i]){int W=TW[dst[i]],H=TH[dst[i]];C3D_FrameDrawOn(tgSurf[i]);Mtx_Ortho(&m[0],0,W,0,H,0,1,true);C3D_FVUnifSet(GPU_VERTEX_SHADER,uUv,1.f/W,1.f/H,0,0);replay(LS_SKIN+i,m,base[i]);}
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uUv,0,0,0,0);
	for(int e=0;e<(slider>0.01f?2:1);e++){
		C3D_RenderTargetClear(tgTop[e],C3D_CLEAR_COLOR,0x000000ff,0);C3D_FrameDrawOn(tgTop[e]);float hw=200/top.ppu,hh=120/top.ppu,s=slider>0.01f?(e?-1.f:1.f)*slider:0;
		for(int i=0;i<4;i++)Mtx_OrthoTilt(&m[i],top.x-hw-s*DEPTH[i],top.x+hw-s*DEPTH[i],top.y-hh,top.y+hh,0,1,true);
		replay(LS_WORLD,m,0);
		for(int i=0;i<4;i++)Mtx_OrthoTilt(&m[i],0-s*2*i,400-s*2*i,0,240,0,1,true);
		replay(LS_HUDT,m,0);
	}
	C3D_RenderTargetClear(tgBot,C3D_CLEAR_COLOR,0x000000ff,0);C3D_FrameDrawOn(tgBot);
	for(int i=0;i<4;i++)Mtx_OrthoTilt(&m[i],bot.x-160/bot.ppu,bot.x+160/bot.ppu,bot.y-120/bot.ppu,bot.y+120/bot.ppu,0,1,true);
	if(botWorld)replay(LS_WORLD,m,0);
	for(int i=0;i<4;i++)Mtx_OrthoTilt(&m[i],0,320,0,240,0,1,true);
	replay(LS_HUDB,m,0);
	C3D_FrameEnd(0);gCpuMs=(float)((svcGetSystemTick()-t0)*(1000.0/SYSCLOCK_ARM11));gGpuMs=C3D_GetDrawingTime();vbi^=1;
}
