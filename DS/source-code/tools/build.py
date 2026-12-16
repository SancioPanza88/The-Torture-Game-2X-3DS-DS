import io,contextlib,os,struct
from scipy import ndimage as ND_
with contextlib.redirect_stdout(io.StringIO()): exec(open('/home/claude/port/tools/build_assets.py').read())   # sprites, limbs, joints, font from the PC game
N='/home/claude/nds/game/'; OUTS=N+'source/'; PP=72.0; BP=144.0; AW,AH=256,144; bpp_=lambda l:BP*(HTS if l['name']=='Head' else 1)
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
for i,l in enumerate(limbs): x0,y0,x1,y1=l['box']; rc[i]=(math.ceil((x1-x0)*bpp_(l))+1,math.ceil((y1-y0)*bpp_(l))+1)
def tight(rc,W_,H_,pad):
    # maximal rectangles, many random orders
    rng=np.random.RandomState(1); ks=list(rc)
    for it in range(4000):
        o=sorted(ks,key=lambda k:-(rc[k][1]*(1+rng.rand()*.6*(it>0))+rc[k][0]*.3*rng.rand()*(it>0))); fr=[(0,0,W_+pad,H_+pad)]; pos={}
        for k in o:
            w,h=rc[k][0]+pad,rc[k][1]+pad; b=None
            for x,y,a,c in fr:
                if w<=a and h<=c:
                    s=(min(a-w,c-h),y) if it%2 else (y+h,x)
                    if b is None or s<b[0]: b=(s,x,y)
            if b is None: break
            _,X,Y=b; pos[k]=(X,Y); n=[]
            for x,y,a,c in fr:
                if X>=x+a or X+w<=x or Y>=y+c or Y+h<=y: n.append((x,y,a,c)); continue
                if X>x: n.append((x,y,X-x,c))
                if X+w<x+a: n.append((X+w,y,x+a-X-w,c))
                if Y>y: n.append((x,y,a,Y-y))
                if Y+h<y+c: n.append((x,Y+h,a,y+c-Y-h))
            n=list(set(n)); fr=[q for q in n if not any(q!=p and p[0]<=q[0] and p[1]<=q[1] and p[0]+p[2]>=q[0]+q[2] and p[1]+p[3]>=q[1]+q[3] for p in n)]
        if len(pos)==len(ks): return pos
    raise SystemExit('does not fit')
bpos=tight(rc,AW,AH,1)
for li,layer in enumerate(('Skin','Muscle','Bone')):
    at=np.zeros((AH,AW),np.uint16)
    for i,l in enumerate(limbs):
        sp,x0,y0=l['layers'][li]; w,h=rc[i]; bx,by,_,_=l['box']; SSx=4; hq=bpp_(l)/BP; K=BP*hq*SSx/sp['ppu']
        big=Image.new('RGBA',(w*SSx,h*SSx)); im=full(sp).resize((round(sp['w']*K),round(sp['h']*K)),Image.LANCZOS); big.paste(im,(round((x0-bx)*BP*hq*SSx),h*SSx-round((y0-by)*BP*hq*SSx)-im.size[1]))
        a=np.array(big).astype(np.float32); al=a[...,3:4]/255; pm=a[...,:3]*al; f2=lambda z:z.reshape(h,SSx,w,SSx,-1).mean((1,3)); A_=f2(al); C0=f2(pm)
        # fine outline, but colours band-limited to the screen resolution: rotated nearest sampling then looks smooth
        bl=lambda z,r:np.stack([np.array(Image.fromarray(z[...,k].astype(np.float32),'F').resize((w*4,h*4),Image.BICUBIC).resize((w,h),Image.BOX)) if r==0 else ND_.gaussian_filter(z[...,k],r) for k in range(z.shape[-1])],-1)
        C1=bl(C0,.75*hq)/np.maximum(bl(A_,.75*hq),1e-3); C2=bl(C0,2.2*hq)/np.maximum(bl(A_,2.2*hq),1e-3)
        C_=C1+(C1-C2)*((1.15 if i==names.index('Head') else .45) if layer=='Skin' else .2); C_*=1.04 if layer=='Skin' else 1.08
        v=c15(np.clip(C_,0,255)); v=np.where(A_[...,0]>(.5 if layer!='Bone' else .42),v,0)
        X,Y=bpos[i]; at[Y:Y+h,X:X+w]=v[::-1]     # stored y-up
    arr('as'+layer,at,'u16')
pts8=lambda h:','.join('{%d,%d}'%(Q(a),Q(b)) for a,b in h)
h_i=names.index('Head'); fm9,fr9,_=face_mask(*rc[h_i],bpp_(limbs[h_i]),limbs[h_i]); arr('FACEM',np.round(fm9*255).astype(int))
hh.append('#define HEAD_TSq %d\n'%int(HTS*65536)+'#define FACE_X0 %s\n#define FACE_Y0 %s\n#define FACE_W %s\n#define FACE_H %s'%tuple(f(v) for v in fr9)); hh.append('struct P2f{float x,y;};static const P2f FACEO[40]={'+','.join('{%s,%s}'%(f(a),f(b)) for a,b in ol)+'};')
cc.append('const LimbD LIMB0[17]={')
for i,l in enumerate(limbs):
    h=hull(l['poly']); X,Y=bpos[i]; w,hgt=rc[i]; ar_=area(h)
    cc.append(' {%d,%d,%d,%d,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,{%s}},'%(Q(l['pos'][0]),Q(l['pos'][1]),Q(l['rot']),int(l['dm']*65536),f(l['brk']),f(l['mass']),f(l['mass']/ar_),X,Y,w,hgt,Q(l['box'][0]),Q(l['box'][1]),len(h),0,pts8(h)))
cc.append('};'); hh.append('struct P2{s32 x,y;};struct LimbD{s32 x,y,rot,dm;float brk,mass,dens;u8 ax,ay,aw,ah;s32 bx,by;int n,pad;P2 p[8];};extern const LimbD LIMB0[17];struct JointD{u8 child,parent;P2 a,b;s32 lo,hi;float brk;};extern const JointD JNT[16];struct BreakD{u8 limb,other,n;P2 p[4];};extern const BreakD BRK[32];')
cc.append('const JointD JNT[16]={'+','.join('{%d,%d,{%d,%d},{%d,%d},%d,%d,%s}'%(i,p,Q(a[0]),Q(a[1]),Q(c[0]),Q(c[1]),Q(-math.radians(max(u,lo))),Q(-math.radians(min(u,lo))),f(bf)) for i,p,a,c,lo,u,bf in js)+'};')
cc.append('const BreakD BRK[32]={'+','.join('{%d,%d,%d,{%s}}'%(i,o,len(pt),','.join('{%d,%d}'%(Q(a),Q(b)) for a,b in pt)) for i,o,pt,d,r in bp)+'};')
for n in ('Head','Neck','Chest','Waist','Abdomen','ForearmL','ForearmR','BicepL','BicepR','HandL','HandR','ThighL','ThighR','CalfL','CalfR','FootL','FootR'): hh.append('#define L_%s %d'%(n.upper(),names.index(n)))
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
TS=[('Hand',.62),('RopeMiddle',.34),('Razor',.75),('Knife',.62),('Scalpel',.72),('ChainsawBody',.9),('ChainsawBar',.9),('Sword',1),('Spike',.62),('StapleGun',.62),('StapleGunHandle',.62),('SyringeBody',.64),('SyringePlunger',.64),('PaintBrushSmall',1),('PaintBrush',1),('PaintRoller',1),('Sponge',1),('SprayCan',.36),('Nail01',.95),('Nail02',.95),('Nail03',.95),('ShellCasingsPistol',1.5),('ShellCasingsAK47',1.4),('ShellCasingsShotgun',1.3),('Staple',1),('BrainMatter01',.9),('BrainMatter02',.9),('BrainMatter03',.9),('BrainMatter04',.9),('HealthBarHeart',.42),('RollerBristlesPaint',1),('BristlesPaint',1),('SmallBristlesPaint',1)]+[(n,1) for n in NA if n not in('PFace','PShirt','PRoom','PCam','PHead','PHair','PSkin','PPose','PSave','PLoad','RPG','StencilIc')]
one_=one
def one(n,i=0): return NA[n] if n in NA else one_(n,i)
ims={};rr={}
for n,s in TS:
    sp=one(n); q=PP*s/sp['ppu']; w,h=max(2,round(sp['w']*q)),max(2,round(sp['h']*q)); im=rez(full(sp),w,h)
    if n=='RopeMiddle': im=rez(full(sp),16,4)
    ims[n]=im; rr[n]=im.size
tp=tight(rr,256,96,1); sheet=Image.new('RGBA',(256,96))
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
# ---- pages: 64x64, each with its own palette, brought into video memory only while they are used ----
PG=[[('DogBody',.88),('DogHead',.88),('DogHeadO',.88),('DogLegF',.88),('DogLegB',.88),('DogTail',.88)],
[('CrowBody',1),('CrowWing',1),('Piranha',1),('Parasite',1),('Gut',1),('Stub',1),('Mince',1),('Shard1',1),('Shard2',1),('VPin',1),('Button',1.2),('Chain',1),('Harpoon',1),('Ball',1),('DroneGun',1)],
[('SawDisc',1),('SawBox',1),('Glue',1),('Winch',1)],[('Press',1),('Turret',1),('TurretGun',.9),('Whistle',1)],[('CannonBarrel',.88),('CannonWheel',.88),('CannonBase',.86)],[('Grinder',.79),('GrindRoll',.79)],
[('GuillBlade',1),('Beam',1),('Lunette',1)],[('SteamBody',.93)],[('SteamDrum',1),('Drone',1)],[('FanFrame',.98)],[('FanBlade',.66),('FanGrill',.66),('Magnet',1),('Target',.9)],[('Axe',1),('Drill',1)],[('ChairT',.84)],[('ChairB',.84)],[('MoundL',.74),('MoundR',.74)],[('Shovel',.82),('Hook',1),('Helmet',1),('Lever',1),('LeverArm',1),('Clod',1)],[('Goal',.8),('NetPole',.8),('BowlPin',1),('BtnGo',.5)],[('Snowman',.96),('SantaHat',.9),('Nitro',.84)]]
A3={**A3,**P3}; PGS=[];PGP=[];PE={}
def maxrect(rc,W_,H_,tries=3000):
    rng=np.random.RandomState(3); ks=list(rc)
    for it in range(tries):
        fr=[(0,0,W_,H_)]; pos={}
        for k in sorted(ks,key=lambda k:-(max(rc[k])+rng.rand()*(0 if it==0 else 30))):
            w,h=rc[k]; b=None
            for (x,y,a,c) in fr:
                if w<=a and h<=c:
                    sc_=min(a-w,c-h) if it&1 else (y+h)*100+x
                    if b is None or sc_<b[0]: b=(sc_,x,y)
            if b is None: break
            _,X,Y=b; pos[k]=(X,Y); n=[]
            for x,y,a,c in fr:
                if X>=x+a or X+w<=x or Y>=y+c or Y+h<=y: n.append((x,y,a,c)); continue
                if X>x: n.append((x,y,X-x,c))
                if X+w<x+a: n.append((X+w,y,x+a-X-w,c))
                if Y>y: n.append((x,y,a,Y-y))
                if Y+h<y+c: n.append((x,Y+h,a,y+c-Y-h))
            fr=[f for i,f in enumerate(n) if not any(j!=i and g[0]<=f[0] and g[1]<=f[1] and g[0]+g[2]>=f[0]+f[2] and g[1]+g[3]>=f[1]+f[3] and (g!=f or j<i) for j,g in enumerate(n))]
        else: return pos
    raise SystemExit('page full '+str(ks)+str(rc))
def addpage(ims_):
    pos=maxrect({k:(im.size[0]+(im.size[0]<64),im.size[1]+(im.size[1]<64)) for k,im in ims_.items()},64,64); I_=Image.new('RGBA',(64,64))
    for k,im in ims_.items(): I_.paste(im,pos[k])
    pl=quant([I_],256,1.08); PGS.append(index(I_,pl,1,1.08)); pp_=np.concatenate([[0],c15(pl[:,None])[:,0]&0x7fff]).astype(np.uint16); PGP.append(np.pad(pp_,(0,256-len(pp_)))); return pos
for g in PG:
    d_={}
    for n,sc_ in g: sp=A3[n]; q=PP*sc_/sp['ppu']; d_[n]=rez(full(sp) if 'im' not in sp else sp['im'],max(2,round(sp['w']*q)),max(2,round(sp['h']*q)))
    ps=addpage(d_)
    for n,sc_ in g: sp=A3[n]; w,h=d_[n].size; PE[n]=(*ps[n],w,h,round(sp['px']*w*16),round((1-sp['py'])*h*16),len(PGS),round(256/sc_))
# speech bubbles, one picture per phrase
import re, cairocffi as ca
BT=re.search(r'XBUB\[2\]\[26\]=\{\{(.*?)\},\s*\{(.*?)\}\};',open('/home/claude/port/src/gad.inl').read(),re.S); BT=[re.findall(r'"([^"]*)"',x) for x in BT.groups()]; BN=len(BT[0]); NB0=len(PGS)+1
def bubble(t,pt):
    W_,H_=64,15; S=ca.ImageSurface(ca.FORMAT_ARGB32,W_*4,H_*4); c=ca.Context(S); c.scale(4,4); c.select_font_face('Comic Neue' if False else 'DejaVu Sans',0,1); fs=10.5
    while True:
        c.set_font_size(fs); e=c.text_extents(t)
        if e[4]<W_-9 or fs<6: break
        fs-=.5
    w=e[4]+8; x0=(W_-w)/2
    if not pt:
        r=H_/2-.6; c.arc(x0+r+.3,H_/2,r,1.5708,4.7124); c.arc(x0+w-r-.3,H_/2,r,-1.5708,1.5708); c.close_path(); c.set_source_rgb(1,1,1); c.fill_preserve(); c.set_source_rgb(.08,.08,.08); c.set_line_width(1); c.stroke()
    c.move_to(x0+4-e[0]*0,H_/2+fs*.35)
    if pt: c.text_path(t); c.set_source_rgb(.1,.08,.04); c.set_line_width(2.6); c.set_line_join(1); c.stroke_preserve(); c.set_source_rgb(1,.82,.15); c.fill()
    else: c.set_source_rgb(.08,.08,.08); c.show_text(t)
    b=np.ndarray((H_*4,W_*4,4),np.uint8,bytes(S.get_data()))[...,[2,1,0,3]]; im=np.array(Image.fromarray(b.copy()).resize((W_,H_),Image.BOX)).astype(np.float32); a=np.maximum(im[...,3:],1)/255; im[...,:3]=np.clip(im[...,:3]/a,0,255); return Image.fromarray(im.astype(np.uint8))
BL=[(l,i) for l in range(2) for i in range(BN)]
for k in range(0,len(BL),4):
    I_=Image.new('RGBA',(64,64))
    for j,(l,i) in enumerate(BL[k:k+4]): I_.paste(bubble(BT[l][i],14<=i<18),(0,j*16))
    pl=quant([I_],256,1); PGS.append(index(I_,pl,1,1)); pp_=np.concatenate([[0],c15(pl[:,None])[:,0]&0x7fff]).astype(np.uint16); PGP.append(np.pad(pp_,(0,256-len(pp_))))
print('pages',len(PGS),'bubbles from',NB0); assert len(PGS)<=30
rb_=b''
for n in art3d.ROOMS:
    im_=Image.fromarray(art3d.room(n,256,192)); p_=im_.quantize(255,Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); pl=np.array(p_.getpalette()[:765]).reshape(-1,3); pl=np.vstack([np.zeros((256-len(pl),3)),pl]) if len(pl)<256 else pl; ix=np.array(p_)+(256-255); rb_+=c15(pl[:,None].astype(np.float32))[:,0].astype('<u2').tobytes()+ix.astype(np.uint8).tobytes()
open(N+'rooms.bin','wb').write(rb_); hh.append('extern "C"{extern const u8 asRooms[];}')
arr('asPage',np.stack(PGS),align=32); arr('asPagePal',np.stack(PGP),'u16',align=32); hh.append('#define NPAGE %d\n#define BUB_PG %d\n#define BUB_N %d'%(len(PGS),NB0,BN))
hh.append('struct SprD{u8 x,y,w,h;s16 px,py;u8 pg;};enum{'+','.join('S_'+n for n,_ in TS)+','+','.join('S_'+n for n in PE)+',S_N};extern const SprD SPR[S_N];')
hh.append('extern const u16 SPRK[S_N];'); cc.append('const u16 SPRK[S_N]={'+','.join([str(round(256/s)) for _,s in TS]+[str(v[7]) for v in PE.values()])+'};')
cc.append('const SprD SPR[S_N]={'+','.join(['{%d,%d,%d,%d,%d,%d,0}'%(*tp[n],*rr[n],round(one(n)['px']*rr[n][0]*16),round((1-one(n)['py'])*rr[n][1]*16)) for n,_ in TS]+['{%d,%d,%d,%d,%d,%d,%d}'%v[:7] for v in PE.values()])+'};')
# ---- fx atlas A5I3 128x64 (white, alpha only) ------------------------------
fx={}
def msk(n,w,h): return np.array(Image.fromarray(np.array(full(one(n)))[...,3]).resize((w,h),Image.LANCZOS))
yy,xx=np.mgrid[0:16,0:16]; d=np.hypot(xx-7.5,yy-7.5)
fx['Soft']=(np.clip(1-d/7.8,0,1)**1.4*255); fx['Disc']=np.clip(7.8-d,0,1)*255; fx['Ring']=np.clip(1.4-np.abs(d-6.4),0,1)*255
for i in (1,2,3): fx[f'Puff{i}']=np.array(Image.fromarray(msk(f'Puff0{i}',16,16)))
fx['Drop']=msk('Droplet',8,6); fx['White']=np.full((4,4),255.)
for n,k in (('CrossPistol','CrossHairPistol'),('CrossShotgun','CrossHairShotgun'),('CrossAK','CrossHairAK47')):
    sp=one(k); fx[n]=np.array(Image.fromarray(np.array(full(sp))[...,3]).resize((round(sp['w']*.36),round(sp['h']*.36)),Image.LANCZOS))*1.5
fx['Glyph']=np.zeros((24,24)); fp=pack({n:a.shape[::-1] for n,a in fx.items()},128,64,1); fa=np.zeros((64,128),np.uint8)
for n,a in fx.items(): X,Y=fp[n]; fa[Y:Y+a.shape[0],X:X+a.shape[1]]=(np.clip(np.round(np.clip(a,0,255)/255*31),0,31).astype(np.uint8)<<3)
arr('asFx',fa); hh.append('enum{'+','.join('X_'+n for n in fx)+',X_N};extern const SprD FXS[X_N];'); cc.append('const SprD FXS[X_N]={'+','.join('{%d,%d,%d,%d,0,0}'%(*fp[n],a.shape[1],a.shape[0]) for n,a in fx.items())+'};')
# ---- brush masks ----------------------------------------------------------
ML=[('SplatSmall01',1.1),('SplatSmall02',1.1),('SplatSmall03',1.1)]+[(f'SplatterSmallSpray0{i}',1) for i in range(1,7)]+[(f'SplatterLargeSpray0{i}',1) for i in range(1,7)]+[(f'SplatterDirSprayMed0{i}',1) for i in range(1,5)]+[(f'SplatterFineSpraySmall0{i}',1.1) for i in range(1,7)]+[('SplatterMedSpray05',1),('SplatterMedSpray06',1),('SprayPaintBrushes01',.8),('SprayPaintBrushes03',.8),('BrainMatter01',1)]
blob=[];rows=[];off=0
for n,s in ML:
    sp=one(n); q=PP*s/sp['ppu']; w,h=max(3,round(sp['w']*q)),max(3,round(sp['h']*q)); m_=np.array(Image.fromarray(np.array(full(sp))[...,3]).resize((w,h),Image.LANCZOS)).astype(np.float32); m_=np.clip(m_*1.35,0,255).astype(np.uint8)
    rows.append((off,w,h,round(sp['px']*w),round((1-sp['py'])*h))); blob.append(m_.ravel()); off+=w*h
yy,xx=np.mgrid[0:18,0:18]; sm=np.clip(1-np.hypot(xx-8.5,yy-8.5)/9,0,1)**1.3*255; rows.append((off,18,18,9,9)); blob.append(sm.astype(np.uint8).ravel()); off+=sm.size
LET="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!?%"; fx0=len(rows)
for c in LET:
    g=glyph(c,40); im=g[0]; hg,wg=im.shape; rows.append((off,wg,hg,wg//2,hg//2)); blob.append(np.clip(im*280,0,255).astype(np.uint8).ravel()); off+=hg*wg
hh.append('#define M_GLYPH %d'%fx0)
ML+=[('Soft',1)]+[('Gl%d'%i,1) for i in range(len(LET))]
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
# runtime fonts: 0 labels, 1 text, 2 titles (2-bit coverage stored one byte per pixel)
def full_font(size,ad):
    R={}
    for c in [c for c in map(chr,range(33,127)) if c in chars]+list(acc):
        if c in acc:
            ac=glyph0(acc[c][1],size); b=glyph(acc[c][0],size); bi=b[0].copy()
            if acc[c][0]=='i': bi[:int(bi.shape[0]*.28)]=0
            aw=ac[0].shape; W9=max(bi.shape[1],aw[1]); top=b[2]+aw[0]-(0 if acc[c][0]!='i' else 2); can=np.zeros((top-(b[2]-bi.shape[0]),W9)); can[-bi.shape[0]:,:bi.shape[1]]=bi; xo=max(0,(bi.shape[1]-aw[1]+1)//2); can[:aw[0],xo:xo+aw[1]]=np.maximum(can[:aw[0],xo:xo+aw[1]],ac[0])
            g=(can,top)
        else:
            q=glyph(c,size)
            if q[0] is None: continue
            g=(q[0],q[2])
        i_=ink(g[0]); R[c]=(i_,g[1],i_.shape[1]+ad)
    return R
fb=[];fr=[];fo=0
for size,ad,sp in ((9,1,3),(11,1,5),(18,2,8)):
    F_=full_font(size,ad)
    for c in range(256):
        g=F_.get(bytes([c]).decode('latin1'))
        if g: im,top,adv=g; v=np.clip(np.round(im*3.4),0,3).astype(np.uint8); fb.append(v.ravel()); fr.append((fo,v.shape[1],v.shape[0],top,round(adv*8))); fo+=v.size
        else: fr.append((0,0,0,0,sp*8))
arr('asFont',np.concatenate(fb)); hh.append('struct GlyD{u16 off;u8 w,h;s8 top;u8 adv;};extern const GlyD GLY[3][256];'); cc.append('const GlyD GLY[3][256]={'+','.join('{'+','.join('{%d,%d,%d,%d,%d}'%r for r in fr[k*256:k*256+256])+'}' for k in range(3))+'};')
# ---- icons ------------------------------------------------------------
IC=[x.strip()[2:] for k,f in (('TSPR[T_COUNT]','tools.cpp'),('FSPR[ID_COUNT-T_COUNT]','main.cpp')) for x in re.search(re.escape(k)+r'=\{(.*?)\}',open('/home/claude/port/src/'+f).read()).group(1).split(',')]
_ic=one
def one(n,i=0): return I3[n] if n in I3 else A3[n] if n in A3 else _ic(n,i)
NTL=IC.index('PFace')
SMALL=tuple(range(NTL+1,NTL+9))
def icon_im(i,box):
    im=full(one(IC[i])); w,h=im.size
    if w/h>2.2 or h/w>2.2: im=im.resize((w*2,h*2),Image.LANCZOS).rotate(35,expand=True,resample=Image.BICUBIC); box=box*1.15
    im=im.crop(im.getbbox()); k=box/max(im.size); return rez(im,max(1,round(im.size[0]*k)),max(1,round(im.size[1]*k)))
NI=len(IC); ico=np.zeros((NI*28,28,4),np.float32)
for i in range(NI):
    im=icon_im(i,21 if i in SMALL else 25); b=np.array(im).astype(np.float32)[:28,:28]; hg,wg=b.shape[:2]; Y,X=i*28+(28-hg)//2,(28-wg)//2; b[...,:3]=np.clip(b[...,:3]*(1.25 if i<43 else 1.12 if i<NTL else 1),0,255); ico[Y:Y+hg,X:X+wg]=b
    if i in(12,13,38): yy,xx=np.mgrid[0:7,0:7]; k=np.hypot(xx-3,yy-3)<3.4; ico[i*28+18:i*28+25,18:25][k]=(*{12:(230,30,30),13:(135,80,235),38:(110,8,8)}[i],255)
    if i==16: ico[i*28+5:i*28+23,2:6]=(255,200,0,255)
icoI=Image.fromarray(np.clip(ico,0,255).astype(np.uint8),'RGBA'); ip=quant([icoI],177); ix_=index(icoI,ip[:176],80); arr('asIco',ix_)
pal=np.zeros((256,3)); BGC=[(12,11,12),(44,42,46),(165,16,14),(72,70,76),(28,27,31),(0,0,0)]; TXC=[(255,255,255),(212,210,206),(232,40,28),(255,210,90)]
for i,c in enumerate(BGC): pal[1+i]=c
for i,c in enumerate(TXC): pal[8+i]=c
for b in range(6):
    for c in range(4):
        for k in range(2): w=(.36,.72)[k]; pal[16+b*8+c*2+k]=np.array(BGC[b])*(1-w)+np.array(TXC[c])*w
SW=[(255,201,0),(217,20,15),(26,140,242),(38,191,64),(153,51,204),(242,242,242),(15,15,18),(242,115,166),(110,6,6),(200,214,230),(90,90,90)]
for i,c in enumerate(SW): pal[64+i]=c
pal[80:80+len(ip[:176])]=ip[:176]; arr('asUiPal',c15(pal[:,None])[:,0]&0x7fff,'u16'); hh.append('#define UI_SW 64\n#define UI_WHITE 8\n#define UI_BLACK 6\n#define UI_GREY 74')
# ---- top screen: logo + heart ---------------------------------------------
lg2=full(dict(name='Logo',w=502,h=449,ox=0,oy=0,px=.5,py=.5,ppu=100,file=glob.glob('/home/claude/work/spr/globalgamemanagers_*Logo.png')[0])); L3=Image.new('RGBA',(256,192),(0,0,0,255)); q=rez(lg2,203,182); L3.alpha_composite(q,(26,5)); ht=rez(full(one('HealthBarHeart')),17,24)
hp=quant([L3,ht],224,1.0); arr('asLogo',index(L3,hp,32)); hi=index(ht,hp,32); arr('asHeart',hi); tpl=np.zeros(256,np.uint16); fixed={1:(0,0,0),2:(85,85,85),3:(170,170,170),4:(255,255,255),5:(60,8,8),6:(205,24,20),7:(245,210,160),8:(28,26,28),9:(255,70,60),10:(120,20,16),11:(118,10,26),12:(88,166,242),13:(205,40,14)}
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
    ex=[]; rt=RT; loop=n in LOOPN
    if n=='Wind': rt=8000; ex=['-t','9']
    if n=='SawRev': ex=['-ss','2','-t','2.6']
    if n=='SawIdle': ex=['-t','2.2']
    if n in('Spray','Shave1','Shave2'): ex=['-t','1.8']
    if src is None: q_=SY[n]; a=np.interp(np.arange(int(len(q_)*rt/22050))*22050/rt,np.arange(len(q_)),q_).astype(np.float32)*30000
    else: a=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',f'/home/claude/work/aud/{src}.wav',*ex,'-ac','1','-ar',str(rt),'-f','s16le','-'],capture_output=True).stdout,np.int16).astype(np.float32)
    if loop: x=min(len(a)//5,rt//2); w=np.linspace(0,1,x); a[:x]=a[:x]*np.sqrt(w)+a[-x:]*np.sqrt(1-w); a=a[:-x]
    else: e=min(len(a),80); a[-e:]*=np.linspace(1,0,e)
    pk=np.abs(a).max(); a=np.clip(a*min(2.5,30000/pk),-32767,32767).astype(np.int16); b=ima(a); rows.append((len(blob),len(b),rt,int(127*min(1,vol)),int(loop))); blob+=b
open(N+'sound.bin','wb').write(blob); hh.append('extern "C"{extern const u8 asSound[];}struct SndD{u32 off,len;u16 rate;u8 vol,loop;};enum{'+','.join('SND_'+n for n in snd)+',SND_N};extern const SndD SNDS[SND_N];'); cc.append('const SndD SNDS[SND_N]={'+','.join('{%d,%d,%d,%d,%d}'%r for r in rows)+'};')
open(OUTS+'assets.h','w').write('#pragma once\n#include <nds.h>\n'+'\n'.join(hh)+'\n'); open(OUTS+'assets.cpp','w').write('\n'.join(cc)+'\n')
open(OUTS+'snd.s','w').write('\t.section .rodata\n\t.balign 4\n\t.global asSound\nasSound:\n\t.incbin "sound.bin"\n\t.balign 4\n\t.global asRooms\nasRooms:\n\t.incbin "rooms.bin"\n\t.balign 4\n')
print('sound',len(blob),'mask',off,'font',fo)
S=Image.new('RGB',(1060,820),(60,60,70)); im15=lambda v:Image.fromarray(np.stack([(v&31)*8,(v>>5&31)*8,(v>>10&31)*8],-1).astype(np.uint8))
S.paste(sheet.resize((768,576),0),(0,0),sheet.resize((768,576),0)); n_=14; I=Image.new('RGB',(n_*30,((NI+n_-1)//n_)*30),(44,42,46))
for i in range(NI): I.paste(icoI.crop((0,i*28,28,i*28+28)),((i%n_)*30,(i//n_)*30),icoI.crop((0,i*28,28,i*28+28)))
S.paste(I.resize((I.size[0]*2,I.size[1]*2),0),(0,580)); S.save('/tmp/nds_assets.png')
