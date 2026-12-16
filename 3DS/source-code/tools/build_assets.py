#!/usr/bin/env python3
"""Builds 3DS-ready assets from sprites/scene data extracted from the PC game."""
import json,sys,os,math,glob,subprocess
import numpy as np
from PIL import Image,ImageFilter
sys.path.insert(0,'/home/claude/work')
W='/home/claude/work/'; OUT='/home/claude/port/assets/'; GEN='/home/claude/port/src/gen/'
os.makedirs(GEN,exist_ok=True); os.makedirs(OUT,exist_ok=True); os.chdir(W)
from hier import O,ref
SM=json.load(open('sprmeta.json'))
byname={}
for k,v in SM.items(): byname.setdefault(v['name'],[]).append(v)

# ---------- morton swizzle -------------------------------------------------
def morton(a):
    """a: H,W[,C] uint8, top row first -> tiled array of shape (H*W[,C])"""
    H,Wd=a.shape[:2]; t=a.reshape(H//8,8,Wd//8,8,-1).transpose(0,2,1,3,4).reshape(H//8*(Wd//8),64,-1)
    idx=np.zeros(64,int)
    for y in range(8):
        for x in range(8):
            m=0
            for b in range(3): m|=((x>>b)&1)<<(2*b)|((y>>b)&1)<<(2*b+1)
            idx[m]=y*8+x
    return t[:,idx].reshape(-1,t.shape[-1])
def save_rgba8(im,fn,premul=True):
    a=np.array(im.convert('RGBA')).astype(np.uint16)
    if premul: a[...,:3]=(a[...,:3]*a[...,3:4]+127)//255
    a=morton(a.astype(np.uint8)); a[:,::-1].tofile(OUT+fn)   # ABGR in memory
def save_a8(arr,fn): morton(arr[...,None]).tofile(OUT+fn)
def save_rgb565(im,fn):
    a=np.array(im.convert('RGB')).astype(np.float32)
    H,Wd=a.shape[:2]; rng=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16-.47
    d=np.tile(rng,(H//4,Wd//4))[...,None]
    r=np.clip(np.round(a[...,0]/255*31+d[...,0]*.6),0,31).astype(np.uint16); g=np.clip(np.round(a[...,1]/255*63+d[...,0]*.6),0,63).astype(np.uint16); b=np.clip(np.round(a[...,2]/255*31+d[...,0]*.6),0,31).astype(np.uint16)
    v=(r<<11|g<<5|b); morton(v[...,None].view(np.uint8).reshape(H,Wd,2)).tofile(OUT+fn)
def full(v):
    """sprite image re-expanded to its full rect"""
    if 'im' in v: return v['im']
    im=Image.open(v['file']).convert('RGBA'); w,h=int(round(v['w'])),int(round(v['h']))
    f=Image.new('RGBA',(w,h)); f.paste(im,(int(round(v['ox'])),h-int(round(v['oy']))-im.size[1])); return f
def rez(im,w,h):
    """premultiplied high quality resize"""
    a=np.array(im).astype(np.float32); a[...,:3]*=a[...,3:4]/255
    ch=[np.array(Image.fromarray(a[...,i]).resize((w,h),Image.LANCZOS if w<im.size[0] else Image.BICUBIC)) for i in range(4)]
    o=np.clip(np.stack(ch,-1),0,255); al=np.maximum(o[...,3:4],1e-3); o[...,:3]=np.where(o[...,3:4]>.5,np.clip(o[...,:3]*255/al,0,255),0)
    return Image.fromarray(o.astype(np.uint8),'RGBA')
def pack(rects,Wd,H,pad=2):
    """shelf/skyline packer. rects: {key:(w,h)} -> {key:(x,ytop)}"""
    sky=[(0,0,Wd)]; pos={}
    for k,(w,h) in sorted(rects.items(),key=lambda t:(-t[1][1],-t[1][0])):
        w+=pad;h+=pad; best=None
        for i in range(len(sky)):
            x=sky[i][0]
            if x+w>Wd: continue
            y=0;j=i;rem=w
            while rem>0: y=max(y,sky[j][1]); rem-=sky[j][2] if j!=i else sky[j][2]; j+=1
            if y+h<=H and (best is None or (y+h,x)<best[:2]): best=(y+h,x,y)
        if best is None: raise SystemExit(f'pack fail {k} {w}x{h} in {Wd}x{H}')
        _,x,y=best; pos[k]=(x,y); ns=[]
        for sx,sy,sw in sky:
            a,b=sx,sx+sw
            if b<=x or a>=x+w: ns.append((sx,sy,sw)); continue
            if a<x: ns.append((a,sy,x-a))
            if b>x+w: ns.append((x+w,sy,b-x-w))
        ns.append((x,y+h,w)); ns.sort(); sky=ns
    return pos
def ceil(v): return int(math.ceil(v-1e-6))

H=[]  # generated header lines
def emit(s): H.append(s)

# ---------- limbs ----------------------------------------------------------
AF='level1'
BODY=256; BPPU=187.5; HTS=1.5   # the head is stored 1.5x finer: it can carry a photo and be drawn bigger
lppu=lambda l:BPPU*(HTS if l['name']=='Head' else 1)
limbs=[]
for k,o in O.items():
    if o['script']=='Victims.Limb':
        d=o['data']; g=O[ref(AF,d['m_GameObject'])]['data']; t=O[ref(AF,d['skin'])]['data']
        comps=[ref(AF,c['component']) for c in g['m_Component']]
        def sr(goT):
            go=O[ref(AF,goT['m_GameObject'])]['data']
            for c in go['m_Component']:
                r=ref(AF,c['component'])
                if O.get(r,{}).get('type')=='SpriteRenderer': return O[r]['data']
        rb=[O[c]['data'] for c in comps if O[c]['type']=='Rigidbody2D'][0]
        pc=[O[c]['data'] for c in comps if O[c]['type']=='PolygonCollider2D'][0]
        hj=[O[c]['data'] for c in comps if O[c]['type']=='HingeJoint2D']
        L=dict(key=k,name=g['m_Name'],nice=d['limbName'],order=sr(t)['m_SortingOrder'],pos=(t['m_LocalPosition']['x'],t['m_LocalPosition']['y']),
               rot=(lambda a:(a+math.pi)%(2*math.pi)-math.pi)(2*math.atan2(t['m_LocalRotation']['z'],t['m_LocalRotation']['w'])),dm=d['damageMultiplier'],brk=d['breakDamage'],mass=rb['m_Mass'],
               poly=[(p['x'],p['y']) if isinstance(p,dict) else tuple(p) for p in pc['m_Points']['m_Paths'][0]],rbk=[c for c in comps if O[c]['type']=='Rigidbody2D'][0],
               hinge=hj[0] if hj else None,defs=d['limbJointDefs'],layers=[],data=d)
        for part in ('skin','muscle','bone'):
            tk=ref(AF,d[part]); tt=O[tk]['data']; s=sr(tt); sp=SM[ref(AF,s['m_Sprite'])]
            lo=(0,0) if part=='skin' else (tt['m_LocalPosition']['x'],tt['m_LocalPosition']['y'])
            x0=lo[0]-sp['px']*sp['w']/sp['ppu']; y0=lo[1]-sp['py']*sp['h']/sp['ppu']
            L['layers'].append((sp,x0,y0))
        limbs.append(L)
limbs.sort(key=lambda l:l['order'])
idx={l['rbk']:i for i,l in enumerate(limbs)}; idl={l['key']:i for i,l in enumerate(limbs)}
rects={}
for i,l in enumerate(limbs):
    x0=min(x for s,x,y in l['layers']); y0=min(y for s,x,y in l['layers'])
    x1=max(x+s['w']/s['ppu'] for s,x,y in l['layers']); y1=max(y+s['h']/s['ppu'] for s,x,y in l['layers'])
    l['box']=(x0,y0,x1,y1); rects[i]=(ceil((x1-x0)*lppu(l))+1,ceil((y1-y0)*lppu(l))+1)
pos=pack(rects,BODY,BODY,3)
SS=4
for li,layer in enumerate(('skin','muscle','bone')):
    at=Image.new('RGBA',(BODY,BODY))
    for i,l in enumerate(limbs):
        sp,x0,y0=l['layers'][li]; w,h=rects[i]; bx0,by0,_,_=l['box']
        # paste at high-res aligned grid (375*2 ppu = SS*BPPU) then downsample
        big=Image.new('RGBA',(w*SS,h*SS)); q=lppu(l)*SS; im=full(sp).resize((round(sp['w']*q/sp['ppu']),round(sp['h']*q/sp['ppu'])),Image.BICUBIC)
        px=round((x0-bx0)*q); py=round((y0-by0)*q); big.paste(im,(px,h*SS-py-im.size[1]))
        sm=rez(big,w,h); X,Y=pos[i]; at.paste(sm,(X,Y))
    at.save(W+f'at_{layer}.png'); save_rgba8(at,f'body_{layer}.bin')
def hull(pts,n=8):
    pts=sorted(set((round(a,5),round(b,5)) for a,b in pts))
    def half(p):
        s=[]
        for q in p:
            while len(s)>1 and (s[-1][0]-s[-2][0])*(q[1]-s[-2][1])-(s[-1][1]-s[-2][1])*(q[0]-s[-2][0])<=0: s.pop()
            s.append(q)
        return s[:-1]
    h=half(pts)+half(pts[::-1])
    while len(h)>n:
        ar=[abs((h[i][0]-h[i-1][0])*(h[(i+1)%len(h)][1]-h[i-1][1])-(h[i][1]-h[i-1][1])*(h[(i+1)%len(h)][0]-h[i-1][0])) for i in range(len(h))]
        h.pop(ar.index(min(ar)))
    return h
def area(h): return abs(sum(h[i-1][0]*h[i][1]-h[i][0]*h[i-1][1] for i in range(len(h))))/2
f=lambda v:f'{v:.5f}f'
# where a photo goes: head silhouette without the ears, soft edge. Row 0 = bottom
from scipy import ndimage as NDI
HI=[i for i,l in enumerate(limbs) if l['name']=='Head'][0]
def face_mask(w,h,pp,l):
    sp,x0,y0=l['layers'][0]; bx0,by0=l['box'][:2]; SW,SH=sp['w'],sp['h']; hi=np.array(full(sp).resize((int(SW*4),int(SH*4)),Image.BICUBIC))[...,3]>128
    X=(np.arange(hi.shape[1])+.5)/4; hi=hi&((X>6.2)&(X<69.5))[None]; hi=NDI.binary_opening(hi,iterations=10); d=NDI.distance_transform_edt(np.pad(hi,2))[2:-2,2:-2]/4
    m=np.clip((d-.5)/3.4,0,1); yy,xx=np.mgrid[0:h,0:w]; sx=((xx+.5)/pp+bx0-x0)*sp['ppu']; sy=SH-((yy+.5)/pp+by0-y0)*sp['ppu']
    ix=np.clip((sx*4).astype(int),0,m.shape[1]-1); iy=np.clip((sy*4).astype(int),0,m.shape[0]-1); ok=(sx>=0)&(sx<SW)&(sy>=0)&(sy<SH)
    return np.where(ok,m[iy,ix],0),((x0-bx0)*pp,(y0-by0)*pp,SW/sp['ppu']*pp,SH/sp['ppu']*pp),hi
fm,fr_,fhi=face_mask(*rects[HI],lppu(limbs[HI]),limbs[HI])
emit('#define HEAD_TS %s\n#define FACE_X0 %s\n#define FACE_Y0 %s\n#define FACE_W %s\n#define FACE_H %s'%tuple(f(v) for v in (HTS,)+fr_))
emit('static const u8 FACEM[%d]={\n%s\n};'%(fm.size,','.join(map(str,np.round(fm*255).astype(int).ravel().tolist()))))
ol=[]
for k in range(40):
    a=2*math.pi*k/40; cx,cy=fhi.shape[1]*.5,fhi.shape[0]*.5; t=0
    while 0<=cy-t*math.sin(a)<fhi.shape[0] and 0<=cx+t*math.cos(a)<fhi.shape[1] and fhi[int(cy-t*math.sin(a)),int(cx+t*math.cos(a))]: t+=1
    ol.append(((cx+t*math.cos(a))/fhi.shape[1],(cy-t*math.sin(a))/fhi.shape[0]))
emit('static const V2f FACEO[40]={\n%s\n};'%','.join('{%s,%s}'%(f(a),f(b)) for a,b in ol))
emit('#define NLIMB %d\n#define BODY_TEX %d\n#define BODY_PPU %s'%(len(limbs),BODY,f(BPPU)))
emit('static const LimbDef LIMBS[NLIMB]={')
for i,l in enumerate(limbs):
    h=hull(l['poly']); X,Y=pos[i]; w,hh=rects[i]
    emit(' {"%s","%s",%s,%s,%s,%s,%s,%s,%s, %d,%d,%d,%d,%s,%s, %d,{%s}},'%(l['name'],l['nice'],f(l['pos'][0]),f(l['pos'][1]),f(l['rot']),f(l['dm']),f(l['brk']),f(l['mass']),f(l['mass']/area(h)),
       X,BODY-Y-hh,w,hh,f(l['box'][0]),f(l['box'][1]),len(h),','.join('{%s,%s}'%(f(a),f(b)) for a,b in h)))
emit('};')
js=[]
for i,l in enumerate(limbs):
    hj=l['hinge']
    if not hj: continue
    p=idx[ref(AF,hj['m_ConnectedRigidBody'])]; a=hj['m_Anchor']; a=(a['x'],a['y'])
    # connected anchor is auto-configured: recompute from pose
    def w2(l,pt): c,s=math.cos(l['rot']),math.sin(l['rot']); return (l['pos'][0]+c*pt[0]-s*pt[1],l['pos'][1]+s*pt[0]+c*pt[1])
    P=limbs[p]; wx,wy=w2(l,a); c,s=math.cos(P['rot']),math.sin(P['rot']); dx,dy=wx-P['pos'][0],wy-P['pos'][1]; ca=(c*dx+s*dy,-s*dx+c*dy)
    lim=hj['m_AngleLimits']; js.append((i,p,a,ca,lim['m_LowerAngle'],lim['m_UpperAngle'],hj['m_BreakForce']))
    print(l['name'],'->',P['name'],[round(v,3) for v in ca],{k:round(v,3) for k,v in hj['m_ConnectedAnchor'].items()},lim)
emit('#define NJOINT %d\nstatic const JointDef JOINTS[NJOINT]={'%len(js))
for i,p,a,ca,lo,up,bf in js: emit(' {%d,%d,%s,%s,%s,%s,%s,%s,%s},'%(i,p,f(a[0]),f(a[1]),f(ca[0]),f(ca[1]),f(-math.radians(max(up,lo))),f(-math.radians(min(up,lo))),f(bf)))
emit('};')
# break paths (where limbs tear)
bp=[]
for i,l in enumerate(limbs):
    for d in l['defs']:
        o=idl[ref(AF,d['connectedLimb'])]; pts=[p['point'] for p in d['path']]; pts=[(p['x'],p['y']) if isinstance(p,dict) else tuple(p) for p in pts]
        bp.append((i,o,pts,d['bleedDuration']['max'],[(p['innerRadius'],p['outerRadius']) for p in d['path']]))
emit('#define NBREAK %d\nstatic const BreakDef BREAKS[NBREAK]={'%len(bp))
for i,o,pts,dur,rr in bp: emit(' {%d,%d,%d,{%s},%s},'%(i,o,len(pts),','.join('{%s,%s,%s}'%(f(a),f(b),f(max(r))) for (a,b),r in zip(pts,rr)),f(dur)))
emit('};')
names=[l['name'] for l in limbs]
for n in ('Head','Neck','Chest','Waist','Abdomen','ForearmL','ForearmR','BicepL','BicepR','HandL','HandR','ThighL','ThighR','CalfL','CalfR','FootL','FootR'): emit('#define L_%s %d'%(n.upper(),names.index(n)))

# ---------- sprites --------------------------------------------------------
SPR=[]  # (cname, atlas, x,y,w,h, worldw, worldh, pivotx, pivoty)
def atlas_color(lst,Wd,Hh,ppu,fn,atlasid):
    r={};ims={}
    for cn,sp,scale in lst:
        im=full(sp) if isinstance(sp,dict) else sp['im']; q=ppu*scale/sp['ppu']; w,h=max(2,round(im.size[0]*q)),max(2,round(im.size[1]*q))
        ims[cn]=rez(im,w,h) if q!=1 else im; r[cn]=(w,h)
    p=pack(r,Wd,Hh,2); at=Image.new('RGBA',(Wd,Hh))
    for cn,sp,scale in lst:
        x,y=p[cn]; w,h=r[cn]; at.paste(ims[cn],(x,y)); SPR.append((cn,atlasid,x,Hh-y-h,w,h,sp['w']/sp['ppu'],sp['h']/sp['ppu'],sp['px'],sp['py']))
    at.save(W+f'at_{fn}.png'); save_rgba8(at,f'{fn}.bin'); return at
def one(n,i=0): return byname[n][i]
tools=['Hand','Pistol','Shotgun','AK47','Razor','Knife','Scalpel','ChainsawBody','ChainsawBar','Sword','Spike','StapleGun','StapleGunHandle','SyringeBody','SyringePlunger','PaintBrushSmall','PaintBrush','PaintRoller','Sponge','SprayCan','Nail01','Nail02','Nail03','ShellCasingsPistol','ShellCasingsAK47','ShellCasingsShotgun','Staple','BrainMatter01','BrainMatter02','BrainMatter03','BrainMatter04','RopeStart','RopeMiddle','RopeEnd','HealthBarHeart','ChainsawChain']
sc={'HealthBarHeart':.28,'SprayCan':.6,'Hand':.7,'RopeMiddle':1,'RopeStart':1,'RopeEnd':1,'Nail01':1,'Nail02':1,'Nail03':1,'Staple':1}
sys.path.insert(0,'/home/claude/port/tools')
import newart
NA=newart.sprites()
import art3d
RE,A3,I3=art3d.load()
for n_ in RE: RE[n_]['name']=n_; NA[n_]=RE[n_]
atlas_color([(n,one(n),sc.get(n,.74) if n!='HealthBarHeart' else .28) for n in tools]+[(n,v,1 if n in('Bolt','Acid','Grenade','Flame','Needle') else .85) for n,v in NA.items()],512,512,250,'tools',0)
atlas_color([(n,v,1) for n,v in A3.items()]+[(n,v,.95) for n,v in I3.items() if n not in ('IcHook','IcChair','IcShovel','IcParts','IcUndo','IcAlbum','IcSport','IcCup','IcDomino','IcWheel','IcSwap')],512,512,160,'art',13)
P3=art3d.props(); atlas_color([(n,v,1) for n,v in P3.items()]+[(n,I3[n],1) for n in ('IcHook','IcChair','IcShovel','IcParts','IcUndo','IcAlbum','IcSport','IcCup','IcDomino','IcWheel','IcSwap')],512,512,150,'art2',14)
for k,n in enumerate(art3d.ROOMS):
    a_=art3d.room(n,512,384).astype(np.uint16); ((a_[...,0]>>3)<<11|(a_[...,1]>>2)<<5|a_[...,2]>>3).astype('<u2').tofile(f'/home/claude/port/romfs/room{k+3}.bin')

# alpha atlas: brushes at native-ish resolution, masks come from alpha (splats) or G channel (strokes)
A=512; amask={}; ar={}
def addmask(cn,sp,scale,ch):
    im=full(sp); a=np.array(im).astype(np.float32)
    m=a[...,3] if ch=='a' else a[...,1]*a[...,3]/255
    w,h=max(2,round(im.size[0]*scale)),max(2,round(im.size[1]*scale))
    M=Image.fromarray(m).resize((w,h),Image.LANCZOS if scale<1 else Image.BICUBIC); amask[cn]=(np.clip(np.array(M),0,255).astype(np.uint8),sp); ar[cn]=(w,h)
for i in range(1,4): addmask(f'SplatSmall0{i}',one(f'SplatSmall0{i}'),1,'a'); addmask(f'SplatTiny0{i}',one(f'SplatTiny0{i}'),1,'a')
for i in range(1,7):
    addmask(f'SplatterSmallSpray0{i}',one(f'SplatterSmallSpray0{i}'),.6,'a'); addmask(f'SplatterLargeSpray0{i}',one(f'SplatterLargeSpray0{i}'),.45,'a')
    addmask(f'SplatterFineSpraySmall0{i}',one(f'SplatterFineSpraySmall0{i}'),.9,'a'); addmask(f'SprayPaintBrushes0{i}',one(f'SprayPaintBrushes0{i}'),.6,'a')
for i in (5,6): addmask(f'SplatterMedSpray0{i}',one(f'SplatterMedSpray0{i}'),.5,'a')
for i in range(1,5): addmask(f'SplatterDirSprayMed0{i}',one(f'SplatterDirSprayMed0{i}'),.5,'a')
addmask('SplatterFineSparse',one('SplatterFineSparse'),1,'a')
for i in (0,2,4): addmask(f'BloodSplatterHorizontal{i}',one(f'BloodSplatterHorizontal{i}'),.8,'a')
addmask('StencilSmallRound',one('StencilSmallRound'),1,'a'); addmask('Droplet',one('Droplet'),1,'a')
for i in (1,2,3): addmask(f'Puff0{i}',one(f'Puff0{i}'),.8,'a')
for n in ('SwordStroke','KnifeStroke','KnifeBloodStroke','KnifeStabSmearStroke','JointBreakStroke','RazorStroke','RazorBloodStroke','PaintSmallStroke','PaintMedStroke','PaintRollerStroke','SpongeStroke'): addmask(n,one(n),1 if 'Roller' not in n else .7,'g')
# gauze: woven threads
gy,gx=np.mgrid[0:40,0:200]; gz=(.62+.2*np.sin(gx*2*math.pi/3.4)+.2*np.sin(gy*2*math.pi/3.4)+.1*np.random.RandomState(4).rand(40,200))*np.clip(np.minimum(gy+.5,39.5-gy)/1.5,0,1); gz[(gy==5)|(gy==34)]*=.6
amask['GauzeStroke']=((np.clip(gz,0,1)*255).astype(np.uint8),dict(w=200,h=40,ppu=250,px=.5,py=.5)); ar['GauzeStroke']=(200,40)
for n in ('BristlesPaint','SmallBristlesPaint','RollerBristlesPaint','SyringeLiquid'): addmask(n,one(n),.8,'a')
y,x=np.mgrid[0:32,0:32]; r=np.hypot(x-15.5,y-15.5)/15.5
dummy=lambda w,h,ppu:dict(w=w,h=h,ppu=ppu,px=.5,py=.5)
amask['SoftDot']=((np.clip(1-r,0,1)**1.5*255).astype(np.uint8),dummy(32,32,32)); ar['SoftDot']=(32,32)
amask['Disc']=((np.clip((1-r)*15.5+.5,0,1)*255).astype(np.uint8),dummy(32,32,32)); ar['Disc']=(32,32)
ring=np.clip((1-np.abs(r-.86)*9),0,1); amask['Ring']=((ring*255).astype(np.uint8),dummy(32,32,32)); ar['Ring']=(32,32)
amask['White']=(np.full((8,8),255,np.uint8),dummy(8,8,8)); ar['White']=(8,8)
amask['Concrete']=(np.array(Image.fromarray(np.array(full(one('ConcreteBulletHole')))[...,3]).resize((20,20),Image.LANCZOS)),one('ConcreteBulletHole')); ar['Concrete']=(20,20)
lt=np.array(Image.open(glob.glob('spr/sharedassets1_241_*')[0]).convert('RGBA'))[...,3][:,16:17].repeat(8,1); amask['Line']=(lt,dummy(8,32,32)); ar['Line']=(8,32)
p=pack(ar,A,A,2); at=np.zeros((A,A),np.uint8)
for n,(m,sp) in amask.items():
    X,Y=p[n]; hh,ww=m.shape; at[Y:Y+hh,X:X+ww]=m
    SPR.append((n,1,X,A-Y-hh,ww,hh,sp['w']/sp['ppu'],sp['h']/sp['ppu'],sp['px'],sp['py']))
Image.fromarray(at).save(W+'at_brush.png'); save_a8(at,'brush.bin')

# ---------- UI atlas (A8): icons + font -----------------------------------
U=256; um={}; ur={}
icons=[('IcHand','ToolIconHand'),('IcRope','ToolIconRope'),('IcPistol','ToolIconPistol'),('IcRazor','ToolIconsRazor'),('IcKnife','ToolIconsKnife'),('IcChainsaw','ToolIconChainsaw'),('IcSword','ToolIconSword'),('IcSpike','ToolIconsSpike'),('IcStaple','ToolIconsStapleGun'),('IcAdrenaline','ToolIconsAdrenaline'),('IcAnesthetic','ToolIconsAnesthetic'),('IcBrush','ToolIconPaintBrush'),('IcSpray','ToolIconsSprayPaint'),('IcSponge','ToolIconSponge')]
for cn,n in icons:
    im=full(one(n)); a=np.array(im)[...,3]; um[cn]=np.array(Image.fromarray(a).resize((32,32),Image.LANCZOS)); ur[cn]=(32,32)
for cn,n in (('CrossPistol','CrossHairPistol'),('CrossShotgun','CrossHairShotgun'),('CrossAK','CrossHairAK47')):
    sp=one(n); a=np.array(full(sp))[...,3]; w,h=round(sp['w']*.62),round(sp['h']*.62); um[cn]=np.array(Image.fromarray(a).resize((w,h),Image.LANCZOS)); ur[cn]=(w,h)
def icon(cn,n,s): 
    sp=one(n); a=np.array(full(sp))[...,3]; w,h=round(sp['w']*s),round(sp['h']*s); um[cn]=np.array(Image.fromarray(a).resize((w,h),Image.LANCZOS)); ur[cn]=(w,h)
icon('IcCross','BtnCross',.5); icon('IcTick','BtnTick',.5); icon('IcOutline','ToolIconOutline',.5)
# font from the game's SDF atlas
FA=[o for k,o in O.items() if k=='sharedassets0.assets:1571'][0]['data']
sdf=Image.open(glob.glob('tex/91_*')[0]); sdf=np.array(sdf.convert('RGBA'))[...,3].astype(np.float32)/255
PAD=FA['m_AtlasPadding']; PT=FA['m_FaceInfo']['m_PointSize']; gl={g['m_Index']:g for g in FA['m_GlyphTable']}
chars={chr(c['m_Unicode']):gl[c['m_GlyphIndex']] for c in FA['m_CharacterTable']}
def synth(c,size):
    # the source face has shapeless commas/apostrophes; draw clean ones
    OS=8; t=size*.125; h={',':t*2.5,"'":t*2.4,';':size*.47}.get(c,t); w=t*1.15; W3,H3=math.ceil(w+.3),math.ceil(h+.2); a=np.zeros((H3*OS,W3*OS),np.float32)
    for yy in range(H3*OS):
        for xx in range(W3*OS):
            x,y=xx/OS,yy/OS
            if c=="'": ok=x<w-.15 and y<h and x>y*.12
            else:
                y2=y-(h-t*2.5) if c==';' else y
                ok=(0<=y2<t and x<w) or (t<=y2<t*2.4 and w*.45-(y2-t)*.35<x<w-(y2-t)*.6) or (c==';' and y<t and x<w)
            a[yy,xx]=ok
    im=a.reshape(H3,OS,W3,OS).mean((1,3)); top={',':t,"'":size*.80,';':size*.47}[c]; return im,0,round(top-(size*.2 if c!="'" else 0)),0   # letters of this face sit ~0.2em below its nominal baseline
def glyph(c,size):
    r=synth(c,size) if c in ",;'" else glyph0(c,size)
    if r[0] is None: return r
    return r[0],1,r[2],r[0].shape[1]+size*(.115 if c not in 'fr' else .07)   # even spacing from the cleaned shapes
def glyph0(c,size):
    g=chars[c]; m=g['m_Metrics']; r=g['m_GlyphRect']; s=size/PT
    if r['m_Width']==0: return None,0,0,m['m_HorizontalAdvance']*s
    P2=8; x0,y0=r['m_X']-P2,r['m_Y']-P2; w,h=r['m_Width']+2*P2,r['m_Height']+2*P2
    crop=sdf[1024-y0-h:1024-y0,x0:x0+w]; OS=8
    W2,H2=max(1,round(w*s*OS)),max(1,round(h*s*OS)); big=np.array(Image.fromarray(crop).resize((W2,H2),Image.BICUBIC))
    # the original face is deliberately dirty: drop the specks, they only read as noise at 13-22 px
    from scipy import ndimage as ND
    lab,n=ND.label(big>.5); 
    if n: pk=ND.maximum(big,lab,range(1,n+1)); ok=np.zeros(n+1,bool); ok[1:]=np.array(pk)>.6; big=np.where(ok[lab]|(big<=.5)&ND.binary_dilation(ok[lab],iterations=OS),big,0)
    d=(big-.5)*2*(PAD+1)*s*OS; cov=np.clip(d+.5+.15*OS*.5,0,1)
    # place on pixel grid: bearing
    bx=(m['m_HorizontalBearingX']-P2)*s; by=(m['m_HorizontalBearingY']+P2)*s
    X0=math.floor(bx); Y1=math.ceil(by); gw=math.ceil(bx+w*s)-X0; gh=Y1-math.floor(by-h*s)
    can=np.zeros((gh*OS,gw*OS),np.float32); ox=round((bx-X0)*OS); oy=round((Y1-by)*OS); hh,ww=min(H2,can.shape[0]-oy),min(W2,can.shape[1]-ox); can[oy:oy+hh,ox:ox+ww]=cov[:hh,:ww]
    im=can.reshape(gh,OS,gw,OS).mean((1,3)); ys=np.where(im.max(1)>.02)[0]; xs=np.where(im.max(0)>.02)[0]
    if len(ys)==0: return None,0,0,m['m_HorizontalAdvance']*s
    im2=im[ys[0]:ys[-1]+1,xs[0]:xs[-1]+1]; return im2,X0+xs[0],Y1-ys[0],m['m_HorizontalAdvance']*s   # top y above baseline
acc={'à':'a`','è':'e`','ì':'i`','ò':'o`','ù':'u`','é':'e´','È':'E`','À':'A`'}
GL={}
for fi,size in enumerate((13,22)):
    cs=[c for c in map(chr,range(33,127)) if c in chars]+list(acc) if fi==0 else list(" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!'.-:?%/")
    for c in cs:
        if c in acc:
            b,bx,bt,adv=glyph(acc[c][0] if acc[c][0]!='i' else 'i',size); a,ax,att,_=glyph(acc[c][1],size)
            if acc[c][0]=='i': b=b.copy(); k=int(b.shape[0]*.28); b[:k]=0
            x0=min(bx,round(bx+b.shape[1]/2-a.shape[1]/2)); top=bt+a.shape[0]+(0 if acc[c][0]!='i' else -k); W3=max(bx+b.shape[1],round(bx+b.shape[1]/2+a.shape[1]/2)+1)-x0; can=np.zeros((top-(bt-b.shape[0]),W3),np.float32)
            can[-b.shape[0]:,bx-x0:bx-x0+b.shape[1]]=b; axp=round(bx+b.shape[1]/2-a.shape[1]/2)-x0; can[:a.shape[0],axp:axp+a.shape[1]]=np.maximum(can[:a.shape[0],axp:axp+a.shape[1]],a); r=(can,x0,top,adv)
        elif c==' ': r=(None,0,0,glyph(' ',size)[3])
        else: r=glyph(c,size)
        GL[(fi,c)]=r
        if r[0] is not None: um[('g',fi,c)]=(np.clip(r[0],0,1)*255).astype(np.uint8); ur[('g',fi,c)]=(r[0].shape[1],r[0].shape[0])
um['UWhite']=np.full((8,8),255,np.uint8); ur['UWhite']=(8,8)
# rounded box 9-slice source
bx=np.zeros((24,24),np.float32); yy,xx=np.mgrid[0:24,0:24]; q=np.maximum(np.abs(xx-11.5)-5.5,0),np.maximum(np.abs(yy-11.5)-5.5,0); um['Round']=(np.clip(6.5-np.hypot(*q),0,1)*255).astype(np.uint8); ur['Round']=(24,24)
pu=pack({str(i):ur[k] for i,k in enumerate(ur)},U,U,1); pu={k:pu[str(i)] for i,k in enumerate(ur)}
at=np.zeros((U,U),np.uint8)
for k,m in um.items(): X,Y=pu[k]; hh,ww=m.shape; at[Y:Y+hh,X:X+ww]=m
Image.fromarray(at).save(W+'at_ui.png'); save_a8(at,'ui.bin')
for k,m in um.items():
    if isinstance(k,str): X,Y=pu[k]; hh,ww=m.shape; SPR.append((k,2,X,U-Y-hh,ww,hh,ww,hh,.5,.5))
emit('enum {'+','.join('S_'+s[0] for s in SPR)+',S_COUNT};')
emit('static const SpriteDef SPRITES[S_COUNT]={')
for s in SPR: emit(' {%d,%d,%d,%d,%d,%s,%s,%s,%s}, // %s'%(s[1],s[2],s[3],s[4],s[5],f(s[6]),f(s[7]),f(s[8]),f(s[9]),s[0]))
emit('};')
for fi in (0,1):
    emit('static const GlyphDef FONT%d[256]={'%fi)
    for c in range(256):
        ch=bytes([c]).decode('latin1'); r=GL.get((fi,ch))
        if fi==0 and ch==' ': r=(None,0,0,glyph(' ',13)[3])
        if r is None: emit(' {0,0,0,0,0,0,0},')
        elif r[0] is None: emit(' {0,0,0,0,0,0,%s},'%f(r[3]))
        else: X,Y=pu[('g',fi,ch)]; hh,ww=r[0].shape; emit(' {%d,%d,%d,%d,%d,%d,%s},'%(X,U-Y-hh,ww,hh,r[1],r[2]-hh,f(r[3])))
    emit('};')

# ---------- room canvas ----------------------------------------------------
RP=128; RW,RH=512,384
tile=Image.open(glob.glob('tex/27_*')[0]).convert('RGB'); s=RP/250
tw=round(512*s); t=tile.resize((tw,tw),Image.LANCZOS); bg=Image.new('RGB',(RW,RH))
for y in range(0,RH,tw):
    for x in range(-(tw-(RW//2)%tw)%tw-tw,RW,tw): bg.paste(t,(x,y))
B=np.array(bg).astype(np.float32)*.902
gr=np.array(Image.open(glob.glob('tex/84_*')[0]).convert('RGBA').resize((RW,128),Image.LANCZOS))[...,3].astype(np.float32)/255
m=np.zeros((RH,RW),np.float32); m[:128]=gr; B*= (1-.64*m[...,None]*np.array([.35,1,1]))     # rust red multiply, top
m=np.zeros((RH,RW),np.float32); m[-128:]=gr[::-1]; B*=1-.5*m[...,None]
fl=[full(one(f'ConcreteFloor0{i}')).convert('RGB') for i in (1,2,3,4)]
WALL,FLOOR=round(.1*RP),round(.25*RP)
def strip(ims,length,thick):
    h=thick; w=round(ims[0].size[0]*thick/ims[0].size[1]*1.0); out=Image.new('RGB',(length,thick)); x=0;i=0
    while x<length: out.paste(ims[i%4].resize((w,h),Image.LANCZOS),(x,0)); x+=w; i+=1
    return np.array(out).astype(np.float32)*.92
def shade(a,b,n): return 1-.502*(1-np.arange(n)/n)**1.3
sh=round(.1*RP)
in_x0,in_x1,in_y0,in_y1=WALL,RW-WALL,WALL,RH-FLOOR
for k in range(sh):
    q=1-.6*(1-k/sh)**1.5; B[in_y0+k,in_x0:in_x1]*=q; B[in_y1-1-k,in_x0:in_x1]*=q; B[in_y0:in_y1,in_x0+k]*=q; B[in_y0:in_y1,in_x1-1-k]*=q
B[:WALL]=strip(fl,RW,WALL)*.62; B[:, :WALL][WALL:]=np.rot90(strip(fl,RH-WALL,WALL),1)*.62; B[:,RW-WALL:][WALL:]=np.rot90(strip(fl[::-1],RH-WALL,WALL),3)*.62
B[RH-FLOOR:]=strip(fl[1:]+fl[:1],RW,FLOOR)*.78
GAIN=1.9   # handheld LCDs crush the very dark original tiles; lift mids a little
B=255*np.clip(B/255*GAIN,0,1)**.92
room=Image.fromarray(np.clip(B,0,255).astype(np.uint8)); room.save(W+'room.png')
R=Image.new('RGB',(512,512)); R.paste(room,(0,128)); save_rgb565(R,'room.bin')      # occupies lower 384 rows: y in [0,384)
emit('#define ROOM_PPU 128.0f')
# logo
lg=full([v for v in [dict(name='Logo',w=502,h=449,ox=0,oy=0,px=.5,py=.5,ppu=100,file=glob.glob('spr/globalgamemanagers_*Logo.png')[0])]][0]); lw=round(502*228/449)
L2=Image.new('RGBA',(256,256)); l2=rez(lg,lw,228); L2.paste(l2,(0,256-228)); save_rgba8(L2,'logo.bin'); emit('#define LOGO_W %d\n#define LOGO_H 228'%lw); l2.save(W+'logo_small.png')

# ---------- audio ----------------------------------------------------------
snd={'Pistol':('Glock01',.5),'Shotgun':('Shotgun',.6),'AK':('AK47',1),'Impact1':('FleshImpact01',.7),'Impact2':('FleshImpact02',.7),'Impact3':('FleshImpact03',.7),'Sharp1':('FleshImpactSharp01',1),'Sharp2':('FleshImpactSharp02',1),'Sharp3':('FleshImpactSharp03',1),
'Thud1':('FleshThud01',1),'Thud2':('FleshThud02',1),'Thud3':('FleshThud03',1),'Break1':('FleshBreak01',.65),'Break2':('FleshBreak02',.65),'Break3':('FleshBreak03',.65),'Bone1':('BoneBreak01',1),'Bone2':('BoneBreak02',1),'Bone3':('BoneBreak03',1),'Bone4':('BoneBreak04',1),
'Squish1':('Squish01',1),'Squish2':('Squish02',1),'Squish3':('Squish03',1),'Squish4':('Squish04',1),'Dull1':('DullSquish01',1),'Dull2':('DullSquish02',1),'Dull3':('DullSquish03',1),'Death':('Death',1),
'Shell1':('Shell01',.6),'Shell2':('Shell02',.6),'Shell3':('Shell03',.6),'ShellSG':('ShotgunShell',1),'StapleGun':('StapleGun',.75),'Staple1':('Staple01',.5),'Staple2':('Staple02',.5),'Hammer1':('Hammer01',.6),'Hammer2':('Hammer02',.6),'Hammer3':('Hammer03',.6),
'Swing':('Swing',1),'SwordHit':('SwordConcreteImpact02',.7),'SawOn':('ChainsawIdleOn',.8),'SawIdle':('ChainsawIdle',.7),'SawRev':('ChainsawRev',.9),'SawOff':('ChainsawRevOff',.8),'Shave1':('Shave01',1),'Shave2':('Shave02',1),'Spray':('Spray',.8),'Shake1':('SprayCanShake01',.8),'Shake2':('SprayCanShake03',.8),'Click':('SoftClick',1),'Wind':('WindAmbience',.9)}
import synth as synthS
SY=synthS.sounds(); SYV={'Explosion':1,'Fire':.8,'Water':.7,'Sizzle':.6,'Zap':.8,'Beep':.45,'Snap':.9,'Magic':.6,'Grunt1':.8,'Grunt2':.8,'Grunt3':.8,'Scream1':.85,'Scream2':.85,'Whimper':.75,'Laugh':.8,'Choke':.8,'Bark':.9,'Growl':.6,'Shatter':.9,'Engine':.7,'DrillL':.7,'DroneL':.4,'Caw':.8,'Splash':.8,'ChainS':.6,'Thunk':1,'Grind':.8,'Bells':.5,'FGrunt1':.8,'FGrunt2':.8,'FScream1':.85,'FScream2':.85}
snd.update({k:(None,v) for k,v in SYV.items()}); LOOPN=('Wind','SawRev','SawIdle','Spray','Shave1','Shave2')+synthS.LOOPS
RATE=22050; blob=b''; rows=[]
for n,(src,vol) in snd.items():
    rate=RATE; extra=[]
    if n=='Wind': rate=11025; extra=['-t','14']
    if n=='SawRev': extra=['-ss','2','-t','3.5']
    if n=='Spray': extra=['-t','2.4']
    raw=(SY[n]*30000).astype(np.int16).tobytes() if src is None else subprocess.run(['ffmpeg','-v','error','-i',f'aud/{src}.wav',*extra,'-ac','1','-ar',str(rate),'-f','s16le','-'],capture_output=True).stdout
    a=np.frombuffer(raw,np.int16).astype(np.float32)
    if n in LOOPN:   # crossfade for seamless loops
        x=min(len(a)//5,rate//2); w=np.linspace(0,1,x); a[:x]=a[:x]*np.sqrt(w)+a[-x:]*np.sqrt(1-w); a=a[:-x]
    pk=np.abs(a).max(); a=a*min(1,30000/pk) if pk else a
    b=np.clip(a,-32768,32767).astype(np.int16).tobytes(); b=b[:len(b)&~3]; rows.append((n,len(blob),len(b)//2,rate,vol)); blob+=b+b'\0'*(-len(b)%32)
open(OUT+'sound.bin','wb').write(blob)
emit('enum {'+','.join('SND_'+r[0] for r in rows)+',SND_COUNT};'); emit('static const SoundDef SOUNDS[SND_COUNT]={')
for r in rows: emit(' {%d,%d,%d,%s}, // %s'%(r[1],r[2],r[3],f(r[4]),r[0]))
emit('};')
import re
hd=[];im=[];txt='\n'.join(H)+'\n'
def rep(m): hd.append('extern const '+m.group(1)+';'); im.append('extern const '+m.group(1)+m.group(2)); return ''
rest=re.sub(r'static const (\w+ \w+\[\w+\])(=\{.*?\n\};)',rep,txt,flags=re.S)
open(GEN+'data.inc','w').write(rest+'\n'+'\n'.join(hd)+'\n'); open(GEN+'data_impl.inc','w').write('\n'.join(im)+'\n')
print('sound',len(blob),'sprites',len(SPR)); print(subprocess.run('ls -la '+OUT,shell=True,capture_output=True,text=True).stdout)
