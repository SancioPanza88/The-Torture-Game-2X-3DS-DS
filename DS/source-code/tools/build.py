import io,contextlib,os,struct
from scipy import ndimage as ND_
with contextlib.redirect_stdout(io.StringIO()): exec(open('/home/claude/port/tools/build_assets.py').read())   # sprites, limbs, joints, font from the PC game
N='/home/claude/nds/game/'; OUTS=N+'source/'; PP=72.0; BP=144.0; AW,AH=256,160
hh=[];cc=['#include <nds.h>','#include "assets.h"']
def arr(name,a,t='u8',align=4):
    a=np.asarray(a).ravel(); hh.append(f'extern const {t} {name}[{len(a)}];'); cc.append(f'ALIGN({align}) const {t} {name}[{len(a)}]={{'+','.join(map(str,a.tolist()))+'};')
def c15(a): # HxWx3 float 0..255 -> BGR15 | alpha bit
    v=np.clip(np.round(a/255*31),0,31).astype(np.uint16); return v[...,0]|v[...,1]<<5|v[...,2]<<10|0x8000
def dith(a,k=.8):
    H_,W_=a.shape[:2]; b=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47; return a+np.tile(b,(H_//4+1,W_//4+1))[:H_,:W_,None]*8*k
Q=lambda v:int(round(v*1048576))
# ---- body -----------------------------------------------------------------
rc={}
for i,l in enumerate(limbs): x0,y0,x1,y1=l['box']; rc[i]=(math.ceil((x1-x0)*BP)+1,math.ceil((y1-y0)*BP)+1)
bpos=pack(rc,AW,AH,1)
for li,layer in enumerate(('Skin','Muscle','Bone')):
    at=np.zeros((AH,AW),np.uint16)
    for i,l in enumerate(limbs):
        sp,x0,y0=l['layers'][li]; w,h=rc[i]; bx,by,_,_=l['box']; SSx=4; K=BP*SSx/sp['ppu']
        big=Image.new('RGBA',(w*SSx,h*SSx)); im=full(sp).resize((round(sp['w']*K),round(sp['h']*K)),Image.LANCZOS); big.paste(im,(round((x0-bx)*BP*SSx),h*SSx-round((y0-by)*BP*SSx)-im.size[1]))
        a=np.array(big).astype(np.float32); al=a[...,3:4]/255; pm=a[...,:3]*al; f2=lambda z:z.reshape(h,SSx,w,SSx,-1).mean((1,3)); A_=f2(al); C0=f2(pm)
        # fine outline, but colours band-limited to the screen resolution: rotated nearest sampling then looks smooth
        bl=lambda z,r:np.stack([np.array(Image.fromarray(z[...,k].astype(np.float32),'F').resize((w*4,h*4),Image.BICUBIC).resize((w,h),Image.BOX)) if r==0 else ND_.gaussian_filter(z[...,k],r) for k in range(z.shape[-1])],-1)
        C1=bl(C0,.75)/np.maximum(bl(A_,.75),1e-3); C2=bl(C0,2.2)/np.maximum(bl(A_,2.2),1e-3)
        C_=C1+(C1-C2)*((1.15 if i==names.index('Head') else .45) if layer=='Skin' else .2); C_*=1.04 if layer=='Skin' else 1.08
        v=c15(np.clip(C_,0,255)); v=np.where(A_[...,0]>(.5 if layer!='Bone' else .42),v,0)
        X,Y=bpos[i]; at[Y:Y+h,X:X+w]=v[::-1]     # stored y-up
    arr('as'+layer,at,'u16')
pts8=lambda h:','.join('{%d,%d}'%(Q(a),Q(b)) for a,b in h)
cc.append('const LimbD LIMB[17]={')
for i,l in enumerate(limbs):
    h=hull(l['poly']); X,Y=bpos[i]; w,hgt=rc[i]; ar_=area(h)
    cc.append(' {%d,%d,%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,{%s}},'%(Q(l['pos'][0]),Q(l['pos'][1]),Q(l['rot']),int(l['dm']*65536),f(l['brk']),f(l['mass']),f(l['mass']/ar_),X,Y,w,hgt,Q(l['box'][0]),Q(l['box'][1]),len(h),0,pts8(h)))
cc.append('};'); hh.append('struct P2{s32 x,y;};struct LimbD{s32 x,y,rot,dm;float brk,mass,dens;u8 ax,ay,aw,ah;s32 bx,by;int n,pad;P2 p[8];};extern const LimbD LIMB[17];struct JointD{u8 child,parent;P2 a,b;s32 lo,hi;float brk;};extern const JointD JNT[16];struct BreakD{u8 limb,other,n;P2 p[4];};extern const BreakD BRK[32];')
cc.append('const JointD JNT[16]={'+','.join('{%d,%d,{%d,%d},{%d,%d},%d,%d,%s}'%(i,p,Q(a[0]),Q(a[1]),Q(c[0]),Q(c[1]),Q(-math.radians(max(u,lo))),Q(-math.radians(min(u,lo))),f(bf)) for i,p,a,c,lo,u,bf in js)+'};')
cc.append('const BreakD BRK[32]={'+','.join('{%d,%d,%d,{%s}}'%(i,o,len(pt),','.join('{%d,%d}'%(Q(a),Q(b)) for a,b in pt)) for i,o,pt,d,r in bp)+'};')
for n in ('Head','Neck','Chest','Waist','Abdomen','ForearmL','ForearmR','BicepL','BicepR','HandL','HandR'): hh.append('#define L_%s %d'%(n.upper(),names.index(n)))
# ---- room 256x192 ---------------------------------------------------------
RW,RH=256,192; t=tile.resize((147,147),Image.LANCZOS); bg=Image.new('RGB',(RW,RH))
for y in range(0,RH,147):
    for x in (-19,128): bg.paste(t,(x,y))
R_=np.array(bg).astype(np.float32)*.9; g_=np.array(Image.open(glob.glob('/home/claude/work/tex/84_*')[0]).convert('RGBA').resize((RW,64),Image.LANCZOS))[...,3].astype(np.float32)/255
m=np.zeros((RH,RW),np.float32); m[:64]=g_; R_*=1-.64*m[...,None]*np.array([.3,1,1]); m=np.zeros((RH,RW),np.float32); m[-64:]=g_[::-1]; R_*=1-.45*m[...,None]
WL,FL=6,9
for k in range(8):
    q=1-.6*(1-k/8)**1.5; R_[WL+k,WL:RW-WL]*=q; R_[RH-FL-1-k,WL:RW-WL]*=q; R_[WL:RH-FL,WL+k]*=q; R_[WL:RH-FL,RW-WL-1-k]*=q
R_[:WL]=strip(fl,RW,WL)*.62; R_[WL:,:WL]=np.rot90(strip(fl,RH-WL,WL),1)*.62; R_[WL:,RW-WL:]=np.rot90(strip(fl[::-1],RH-WL,WL),3)*.62; R_[RH-FL:]=strip(fl[1:]+fl[:1],RW,FL)*.78
R_=255*np.clip(R_/255*2.5,0,1)**.92; arr('asRoom',c15(np.clip(dith(R_),0,255)),'u16')
# ---- tool sprites, 8bpp + palette -----------------------------------------
TS=[('Hand',.62),('RopeMiddle',.34),('Razor',.75),('Knife',.62),('Scalpel',.72),('ChainsawBody',.9),('ChainsawBar',.9),('Sword',1),('Spike',.62),('StapleGun',.62),('StapleGunHandle',.62),('SyringeBody',.64),('SyringePlunger',.64),('PaintBrushSmall',1),('PaintBrush',1),('PaintRoller',1),('Sponge',1),('SprayCan',.36),('Nail01',.95),('Nail02',.95),('Nail03',.95),('ShellCasingsPistol',1.5),('ShellCasingsAK47',1.4),('ShellCasingsShotgun',1.3),('Staple',1),('BrainMatter01',.9),('BrainMatter02',.9),('BrainMatter03',.9),('BrainMatter04',.9),('HealthBarHeart',.9),('RollerBristlesPaint',1),('BristlesPaint',1),('SmallBristlesPaint',1)]
ims={};rr={}
for n,s in TS:
    sp=one(n); q=PP*s/sp['ppu']; w,h=max(2,round(sp['w']*q)),max(2,round(sp['h']*q)); im=rez(full(sp),w,h)
    if n=='RopeMiddle': im=rez(full(sp),16,4)
    ims[n]=im; rr[n]=im.size
tp=pack(rr,256,128,1); sheet=Image.new('RGBA',(256,128))
for n in ims: sheet.paste(ims[n],tp[n])
def quant(rgba_list,ncol,bri=1.0):
    """common palette; index 0 = transparent"""
    px=[]
    for im in rgba_list: a=np.array(im).astype(np.float32); px.append(a[a[...,3]>110][:,:3]*bri)
    px=np.clip(np.concatenate(px),0,255).astype(np.uint8); n=int(np.ceil(np.sqrt(len(px)))); sq=np.zeros((n*n,3),np.uint8); sq[:len(px)]=px; sq[len(px):]=px[0]
    pal=np.array(Image.fromarray(sq.reshape(n,n,3)).quantize(ncol-1,Image.MEDIANCUT,dither=0).getpalette()[:3*(ncol-1)]).reshape(-1,3); return pal.astype(np.float32)
def index(im,pal,base=1,bri=1.0):
    a=np.array(im.convert('RGBA')).astype(np.float32); p=np.clip(a[...,:3]*bri,0,255).reshape(-1,3); out=np.zeros(len(p),np.uint8)
    for i in range(0,len(p),4096): d=((p[i:i+4096,None]-pal[None])**2).sum(-1); out[i:i+4096]=d.argmin(1)+base
    out[(a[...,3]<=110).ravel()]=0; return out.reshape(a.shape[:2])
tpal=quant([sheet],256,1.15); arr('asTools',index(sheet,tpal,1,1.15)); arr('asToolsPal',np.concatenate([[0],c15(tpal[:,None])[:,0]&0x7fff]).astype(np.uint16),'u16')
hh.append('struct SprD{u8 x,y,w,h;s16 px,py;};enum{'+','.join('S_'+n for n,_ in TS)+',S_N};extern const SprD SPR[S_N];')
cc.append('const SprD SPR[S_N]={'+','.join('{%d,%d,%d,%d,%d,%d}'%(*tp[n],*rr[n],round(one(n)['px']*rr[n][0]*16),round((1-one(n)['py'])*rr[n][1]*16)) for n,_ in TS)+'};')
# ---- fx atlas A5I3 64x64 (white, alpha only) ------------------------------
fx={}
def msk(n,w,h): return np.array(Image.fromarray(np.array(full(one(n)))[...,3]).resize((w,h),Image.LANCZOS))
yy,xx=np.mgrid[0:16,0:16]; d=np.hypot(xx-7.5,yy-7.5)
fx['Soft']=(np.clip(1-d/7.8,0,1)**1.4*255); fx['Disc']=np.clip(7.8-d,0,1)*255; fx['Ring']=np.clip(1.4-np.abs(d-6.4),0,1)*255
for i in (1,2,3): fx[f'Puff{i}']=np.array(Image.fromarray(msk(f'Puff0{i}',16,16)))
fx['Drop']=msk('Droplet',8,6); fx['White']=np.full((4,4),255.)
for n,k in (('CrossPistol','CrossHairPistol'),('CrossShotgun','CrossHairShotgun'),('CrossAK','CrossHairAK47')):
    sp=one(k); fx[n]=np.array(Image.fromarray(np.array(full(sp))[...,3]).resize((round(sp['w']*.36),round(sp['h']*.36)),Image.LANCZOS))*1.5
fp=pack({n:a.shape[::-1] for n,a in fx.items()},64,64,1); fa=np.zeros((64,64),np.uint8)
for n,a in fx.items(): X,Y=fp[n]; fa[Y:Y+a.shape[0],X:X+a.shape[1]]=(np.clip(np.round(np.clip(a,0,255)/255*31),0,31).astype(np.uint8)<<3)
arr('asFx',fa); hh.append('enum{'+','.join('X_'+n for n in fx)+',X_N};extern const SprD FXS[X_N];'); cc.append('const SprD FXS[X_N]={'+','.join('{%d,%d,%d,%d,0,0}'%(*fp[n],a.shape[1],a.shape[0]) for n,a in fx.items())+'};')
# ---- brush masks ----------------------------------------------------------
ML=[('SplatSmall01',1.1),('SplatSmall02',1.1),('SplatSmall03',1.1)]+[(f'SplatterSmallSpray0{i}',1) for i in range(1,7)]+[(f'SplatterLargeSpray0{i}',1) for i in range(1,7)]+[(f'SplatterDirSprayMed0{i}',1) for i in range(1,5)]+[(f'SplatterFineSpraySmall0{i}',1.1) for i in range(1,7)]+[('SplatterMedSpray05',1),('SplatterMedSpray06',1),('SprayPaintBrushes01',.8),('SprayPaintBrushes03',.8),('BrainMatter01',1)]
blob=[];rows=[];off=0
for n,s in ML:
    sp=one(n); q=PP*s/sp['ppu']; w,h=max(3,round(sp['w']*q)),max(3,round(sp['h']*q)); m_=np.array(Image.fromarray(np.array(full(sp))[...,3]).resize((w,h),Image.LANCZOS)).astype(np.float32); m_=np.clip(m_*1.35,0,255).astype(np.uint8)
    rows.append((off,w,h,round(sp['px']*w),round((1-sp['py'])*h))); blob.append(m_.ravel()); off+=w*h
arr('asMask',np.concatenate(blob)); hh.append('struct MaskD{u32 off;u8 w,h,px,py;};enum{'+','.join('M_'+n for n,_ in ML)+',M_N};extern const MaskD MSK[M_N];'); cc.append('const MaskD MSK[M_N]={'+','.join('{%d,%d,%d,%d,%d}'%r for r in rows)+'};')
# ---- fonts ----------------------------------------------------------------
FS=[11,18]; G={}
for fi,size in enumerate(FS):
    cs=[c for c in map(chr,range(33,127)) if c in chars]+list(acc) if fi==0 else list("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-")
    for c in cs:
        if c in acc:
            ac=glyph0(acc[c][1],size); b=glyph(acc[c][0],size); bi=b[0].copy()
            if acc[c][0]=='i': bi[:int(bi.shape[0]*.28)]=0
            aw=ac[0].shape; W9=max(bi.shape[1],aw[1]); top=b[2]+aw[0]-(0 if acc[c][0]!='i' else 2); can=np.zeros((top-(b[2]-bi.shape[0]),W9)); can[-bi.shape[0]:,:bi.shape[1]]=bi; xo=(bi.shape[1]-aw[1]+1)//2; xo=max(0,xo); can[:aw[0],xo:xo+aw[1]]=np.maximum(can[:aw[0],xo:xo+aw[1]],ac[0]); G[fi,c]=(can,top,can.shape[1]+1+fi)
        else: g_2=glyph(c,size); G[fi,c]=(g_2[0],g_2[2],g_2[0].shape[1]+1+fi) if g_2[0] is not None else None
def textw(s,fi=0): return sum((G[fi,c][2] if (fi,c) in G and G[fi,c] else FS[fi]*.42) for c in s)
def text(a,x,y,s,fi=0,col=(255,255,255),al=0):
    """draw onto float RGB array; y = baseline"""
    if al: x-=textw(s,fi)*(.5 if al==1 else 1)
    for c in s:
        g=G.get((fi,c))
        if g:
            im,top,adv=g; hg,wg=im.shape; X=int(x+.5)+1; Y=y-top; y0,x0=max(0,-Y),max(0,-X); y1,x1=min(hg,a.shape[0]-Y),min(wg,a.shape[1]-X)
            if y1>y0 and x1>x0: k=np.clip(im[y0:y1,x0:x1,None]*1.15,0,1); a[Y+y0:Y+y1,X+x0:X+x1]=a[Y+y0:Y+y1,X+x0:X+x1]*(1-k)+np.array(col)*k
            x+=adv
        else: x+=FS[fi]*.42
GS={c:glyph(c,9) for c in map(chr,range(33,127)) if c in chars}
def small(a,cx,y,s):
    w=sum(GS[c][0].shape[1]+1 if c in GS else 3 for c in s)-1; x=int(cx-w/2+.5)
    for c in s:
        if c not in GS: x+=3; continue
        im,_,top,_=GS[c]; hg,wg=im.shape; Y=int(y-top); k=np.clip(im[...,None]*1.25,0,1); x0=max(0,-x); a[Y:Y+hg,x+x0:x+wg]=a[Y:Y+hg,x+x0:x+wg]*(1-k[:,x0:])+255*k[:,x0:]; x+=wg+1
def ink(im): c=np.where(im.max(0)>.3)[0]; return im[:,c[0]:c[-1]+1]
for k,g in list(G.items()):
    if g: i_=ink(g[0]); G[k]=(i_,g[1],i_.shape[1]+1+k[0])
GS={c:(ink(g[0]),)+tuple(g[1:]) for c,g in GS.items() if g[0] is not None}
# runtime font 0 (2-bit coverage stored one byte per pixel)
fb=[];fr=[];fo=0
for c in range(256):
    g=G.get((0,bytes([c]).decode('latin1')))
    if g: im,top,adv=g; v=np.clip(np.round(im*3.4),0,3).astype(np.uint8); fb.append(v.ravel()); fr.append((fo,v.shape[1],v.shape[0],top,round(adv*16))); fo+=v.size
    else: fr.append((0,0,0,0,5*16))
arr('asFont',np.concatenate(fb)); hh.append('struct GlyD{u16 off;u8 w,h;s8 top;u8 adv;};extern const GlyD GLY[256];'); cc.append('const GlyD GLY[256]={'+','.join('{%d,%d,%d,%d,%d}'%r for r in fr)+'};')
# ---- bottom screen images -------------------------------------------------
TN=[['Hand','Rope','Pistol','Shotgun','AK-47','Razor','Knife','Scalpel','Saw','Sword','Spikes','Stapler','Adrenal.','Anesth.','S. brush','Brush','Roller','Spray','Sponge'],['Mano','Corda','Pistola','Fucile','AK-47','Rasoio','Coltello','Bisturi','Sega','Spada','Spunton.','Punti','Adrenal.','Anest.','Pennell.','Pennello','Rullo','Spray','Spugna']]
IC=['Hand','RopeMiddle','Pistol','Shotgun','AK47','Razor','Knife','Scalpel','ChainsawBody','Sword','Spike','StapleGun','SyringeBody','SyringeBody','PaintBrushSmall','PaintBrush','PaintRoller','SprayCan','Sponge']
def icon_im(i,box):
    im=full(one(IC[i])); w,h=im.size; S_=4
    if w/h>2.2 or h/w>2.2: im=im.resize((w*2,h*2),Image.LANCZOS).rotate(35,expand=True,resample=Image.BICUBIC); box=box*1.2
    im=im.crop(im.getbbox()); k=box/max(im.size); return rez(im,max(1,round(im.size[0]*k)),max(1,round(im.size[1]*k)))
def paste(a,im,cx,cy,bri=1.25):
    b=np.array(im).astype(np.float32); hg,wg=b.shape[:2]; X,Y=int(cx-wg/2),int(cy-hg/2); y0,x0=max(0,-Y),max(0,-X); y1,x1=min(hg,a.shape[0]-Y),min(wg,a.shape[1]-X); k=b[y0:y1,x0:x1,3:4]/255; a[Y+y0:Y+y1,X+x0:X+x1]=a[Y+y0:Y+y1,X+x0:X+x1]*(1-k)+np.clip(b[y0:y1,x0:x1,:3]*bri,0,255)*k
def rbox(a,x,y,w,h,c,r=5):
    yy,xx=np.mgrid[0:h,0:w]; q=np.hypot(np.maximum(np.abs(xx-(w-1)/2)-((w-1)/2-r),0),np.maximum(np.abs(yy-(h-1)/2)-((h-1)/2-r),0)); k=np.clip(r+.5-q,0,1)[...,None]; a[y:y+h,x:x+w]=a[y:y+h,x:x+w]*(1-k)+np.array(c)*k
def extra(a,i,cx,cy,s=1):
    if i in(12,13): rbox(a,int(cx+7*s),int(cy+5*s),7,7,(230,30,30) if i==12 else (135,80,235),3)
    if i==16: a[int(cy-9*s):int(cy+9*s),int(cx-14*s):int(cx-9*s)]=(255,200,0)
bgd=np.zeros((192,256,3),np.float32)+np.array([12,11,12]); scr={}
for L_ in (0,1):
    for sel in (0,1):
        a=bgd.copy()
        for i in range(20):
            x,y=1+(i%5)*51,1+(i//5)*48; rbox(a,x,y,49,46,(165,16,14) if sel else (44,42,46))
            if i<19: paste(a,icon_im(i,27),x+24,y+17); extra(a,i,x+24,y+17); small(a,x+24.5,y+42,TN[L_][i])
            else: paste(a,full(one('BtnCross')).resize((22,22),Image.LANCZOS),x+24,y+17,1); small(a,x+24.5,y+42,['Close','Chiudi'][L_])
        scr[f'Grid{L_}{sel}']=a
    a=bgd.copy(); rbox(a,58,14,140,38,(160,16,14),9); text(a,128,40,['PLAY','GIOCA'][L_],1,(255,255,255),1)
    for k,s in enumerate([['Touch: use the weapon on the room','L / R or D-pad: change weapon','X: all weapons    B: hand','A, L or R while dragging: nail','Y: zoom    START: pause'],['Tocca la stanza: usa l\'arma','L / R o croce: cambia arma','X: tutte le armi    B: mano','A, L o R mentre trascini: chiodo','Y: zoom    START: pausa']][L_]): text(a,128,78+k*21,s,0,(225,225,225),1)
    scr[f'Title{L_}']=a
    for sd in (0,1):
        a=bgd.copy(); text(a,128,22,['PAUSE','PAUSA'][L_],1,(255,255,255),1)
        for k,s in enumerate([['Resume','New victim','New victim + clean room','Clean room','Sound: '+['ON','OFF'][sd],'Language: English'],['Riprendi','Nuova vittima','Nuova vittima + stanza pulita','Pulisci la stanza','Audio: '+['ON','OFF'][sd],'Lingua: Italiano']][L_]): rbox(a,28,32+k*26,200,22,(160,16,14) if k==0 else (44,42,46)); text(a,128,47+k*26,s,0,(255,255,255),1)
        scr[f'Pause{L_}{sd}']=a
ico=np.zeros((20*32,32,3),np.float32)
for i in range(19): b=ico[i*32:i*32+32]; b[:]=(20,19,20); paste(b,icon_im(i,27),16,16); extra(b,i,16,16)
SW=[(255,201,0),(217,20,15),(26,140,242),(38,191,64),(153,51,204),(242,242,242),(15,15,18),(242,115,166)]
def toim(a): return Image.fromarray(np.clip(a,0,255).astype(np.uint8)).convert('RGBA')
up=quant([toim(scr['Grid10']),toim(scr['Grid11']),toim(ico),toim(scr['Title1'])],240); up=np.concatenate([up,np.array(SW,np.float32),[[255,255,255],[0,0,0],[90,90,90]]])[:255]; nsw=240
for k,a in scr.items(): arr('as'+k,index(toim(a),up[:239]))
arr('asIco',index(toim(ico),up[:239])); pal=np.zeros(256,np.uint16); pal[1:1+len(up)]=c15(up[:,None])[:,0]&0x7fff; arr('asUiPal',pal,'u16'); hh.append(f'#define UI_SW {nsw}\n#define UI_WHITE {nsw+8}\n#define UI_BLACK {nsw+9}\n#define UI_GREY {nsw+10}')
# ---- top screen: logo + heart ---------------------------------------------
lg2=full(dict(name='Logo',w=502,h=449,ox=0,oy=0,px=.5,py=.5,ppu=100,file=glob.glob('/home/claude/work/spr/globalgamemanagers_*Logo.png')[0])); L3=Image.new('RGBA',(256,192),(0,0,0,255)); q=rez(lg2,203,182); L3.alpha_composite(q,(26,5)); ht=rez(full(one('HealthBarHeart')),17,24)
hp=quant([L3,ht],224,1.0); arr('asLogo',index(L3,hp,32)); hi=index(ht,hp,32); arr('asHeart',hi); tpl=np.zeros(256,np.uint16); fixed={1:(0,0,0),2:(85,85,85),3:(170,170,170),4:(255,255,255),5:(60,8,8),6:(205,24,20),7:(245,210,160),8:(28,26,28),9:(255,70,60),10:(120,20,16)}
for k,v in fixed.items(): tpl[k]=c15(np.array([[v]],np.float32))[0,0]&0x7fff
tpl[32:32+len(hp)]=c15(hp[:,None])[:,0]&0x7fff; arr('asTopPal',tpl,'u16')
# ---- sounds: IMA ADPCM ----------------------------------------------------
ST=[7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IX=[-1,-1,-1,-1,2,4,6,8]
def ima(pcm):
    p=int(pcm[0]); ix=0; out=bytearray(struct.pack('<hH',p,0)); nib=[]
    for s in pcm.tolist():
        st=ST[ix]; d=s-p; n=8 if d<0 else 0; d=abs(d); v=st>>3
        if d>=st: n|=4; d-=st; v+=st
        if d>=st>>1: n|=2; d-=st>>1; v+=st>>1
        if d>=st>>2: n|=1; v+=st>>2
        p=max(-32767,min(32767,p-v if n&8 else p+v)); ix=max(0,min(88,ix+IX[n&7])); nib.append(n)
    while len(nib)%8: nib.append(0)
    return bytes(out)+bytes(nib[i]|nib[i+1]<<4 for i in range(0,len(nib),2))
blob=b'';rows=[]; RT=16000
for n,(src,vol) in snd.items():
    ex=[]; rt=RT; loop=n in('Wind','SawRev','SawIdle','Spray','Shave1','Shave2')
    if n=='Wind': rt=8000; ex=['-t','9']
    if n=='SawRev': ex=['-ss','2','-t','2.6']
    if n=='SawIdle': ex=['-t','2.2']
    if n in('Spray','Shave1','Shave2'): ex=['-t','1.8']
    a=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f'/home/claude/work/aud/{src}.wav',*ex,'-ac','1','-ar',str(rt),'-f','s16le','-'],capture_output=True).stdout,np.int16).astype(np.float32)
    if loop: x=min(len(a)//5,rt//2); w=np.linspace(0,1,x); a[:x]=a[:x]*np.sqrt(w)+a[-x:]*np.sqrt(1-w); a=a[:-x]
    else: e=min(len(a),80); a[-e:]*=np.linspace(1,0,e)
    pk=np.abs(a).max(); a=np.clip(a*min(2.5,30000/pk),-32767,32767).astype(np.int16); b=ima(a); rows.append((len(blob),len(b),rt,int(127*min(1,vol)),int(loop))); blob+=b
open(N+'sound.bin','wb').write(blob); hh.append('extern "C"{extern const u8 asSound[];}struct SndD{u32 off,len;u16 rate;u8 vol,loop;};enum{'+','.join('SND_'+n for n in snd)+',SND_N};extern const SndD SNDS[SND_N];'); cc.append('const SndD SNDS[SND_N]={'+','.join('{%d,%d,%d,%d,%d}'%r for r in rows)+'};')
open(OUTS+'assets.h','w').write('#pragma once\n#include <nds.h>\n'+'\n'.join(hh)+'\n'); open(OUTS+'assets.cpp','w').write('\n'.join(cc)+'\n')
open(OUTS+'snd.s','w').write('\t.section .rodata\n\t.balign 4\n\t.global asSound\nasSound:\n\t.incbin "sound.bin"\n\t.balign 4\n')
print('sound',len(blob),'mask',off,'font',fo)
S=Image.new('RGB',(1040,800),(60,60,70)); 
for k,n in enumerate(('Grid10','Grid11','Title1','Pause10')): S.paste(toim(scr[n]).convert('RGB'),((k%4)*260,0))
def im15(v): v=np.asarray(v,np.uint16); return Image.fromarray(np.stack([(v&31)*8,(v>>5&31)*8,(v>>10&31)*8],-1).astype(np.uint8))
S.paste(im15(c15(np.clip(dith(R_),0,255))).resize((512,384),0),(0,200)); S.paste(sheet.resize((512,256),0),(520,200),sheet.resize((512,256),0)); S.paste(L3.convert('RGB'),(520,460)); S.save('/tmp/nds_assets.png')
