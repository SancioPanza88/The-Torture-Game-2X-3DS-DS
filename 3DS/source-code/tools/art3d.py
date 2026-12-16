"""Loads the sprites rendered by art3d/*.cpp (400 px per unit) and builds the composite icons."""
import numpy as np, os, subprocess
from PIL import Image
D=os.path.dirname(os.path.abspath(__file__))+'/art3d/'
def raw(n):
    b=open(D+'out/'+n+'.rgba','rb').read(); w,h=np.frombuffer(b[:8],np.int32); return Image.frombytes('RGBA',(int(w),int(h)),b[8:])
def table(f): return {l.split()[0]:tuple(map(float,l.split()[1:])) for l in open(D+'out/'+f)}
def build():
    for s in ('s','s2','s3','s4'):
        if not os.path.exists(D+s) or os.path.getmtime(D+s)<max(os.path.getmtime(D+s+'.cpp'),os.path.getmtime(D+'r.h')): subprocess.check_call(['g++','-O3','-march=native','-ffast-math','-fopenmp','-w',D+s+'.cpp','-o',D+s]); open(D+'out/'+({'s':'list.txt','s2':'list2.txt','s3':'list3.txt','s4':'list4.txt'}[s]),'w').write(subprocess.check_output([D+s,'400',D+'out']).decode())
def sprite(n,t,crop=True):
    im=raw(n); W,H=im.size; w,h,px,py=t; X,Y=px*w*400,H-py*h*400
    if crop: b=im.getchannel('A').point(lambda v:255 if v>20 else 0).getbbox(); b=(max(0,b[0]-2),max(0,b[1]-2),min(W,b[2]+2),min(H,b[3]+2)); im=im.crop(b); X-=b[0]; Y-=b[1]; W,H=im.size
    return dict(name=n,im=im,w=float(W),h=float(H),ppu=400.,px=X/W,py=1-Y/H,ox=0,oy=0)
def split(s,vert):
    # a big picture in two halves with the same pivot: the DS cannot hold it in one page
    im=s['im']; W,H=im.size; px,py=s['px']*W,(1-s['py'])*H; o=[]
    for b in (((0,0,W,H//2+3),(0,H//2,W,H)) if vert else ((0,0,W//2+3,H),(W//2,0,W,H))):
        q=im.crop(b); w,h=q.size; o.append(dict(name='',im=q,w=float(w),h=float(h),ppu=400.,px=(px-b[0])/w,py=1-(py-b[1])/h,ox=0,oy=0))
    return o
def props():
    P={n:sprite(n,t) for n,t in table('list3.txt').items() if not n.startswith('Room')}; P['ChairT'],P['ChairB']=split(P.pop('Chair'),True); P['MoundL'],P['MoundR']=split(P.pop('Mound'),False); P['BtnGo']=sprite('BtnGo',table('list4.txt')['BtnGo']); return P
def room(n,w,h):
    import cv2
    im=np.array(raw(n))[...,:3].astype(np.float32); H,W=im.shape[:2]; y,x=np.mgrid[0:H,0:W]; e=np.minimum(np.minimum(x,W-1-x)/90.,np.minimum(y,H-1-y)/70.); v=.62+.38*np.clip(e,0,1)**.7; k={'RoomButcher':.60,'RoomLab':.72,'RoomGrave':1.0,'RoomSpace':1.0}[n]; im*=(v*k if k<1 else .85+.15*v)[...,None]
    return cv2.resize(np.clip(im,0,255).astype(np.uint8),(w,h),interpolation=cv2.INTER_AREA) if (w,h)!=(W,H) else np.clip(im,0,255).astype(np.uint8)
ROOMS=['RoomButcher','RoomLab','RoomGrave','RoomSpace']
def comp(S,parts,size=.62):
    n=int(size*400); c=Image.new('RGBA',(n*2,n*2))
    for nm,dx,dy,rot,sx,k in parts:
        s=S[nm]; im=s['im']; px,py=s['px']*s['w'],(1-s['py'])*s['h']
        if sx<0: im=im.transpose(Image.FLIP_LEFT_RIGHT); px=s['w']-px
        im=im.resize((max(1,int(im.size[0]*k)),max(1,int(im.size[1]*k))),Image.LANCZOS); px*=k; py*=k; L=Image.new('RGBA',c.size); L.paste(im,(int(n+dx*400-px),int(n-dy*400-py))); L=L.rotate(rot,center=(n+dx*400,n-dy*400),resample=Image.BICUBIC); c=Image.alpha_composite(c,L)
    c=c.crop(c.getbbox()); m=max(c.size); o=Image.new('RGBA',(m,m)); o.paste(c,((m-c.size[0])//2,(m-c.size[1])//2)); return dict(name='',im=o,w=float(m),h=float(m),ppu=m/.2,px=.5,py=.5,ox=0,oy=0)
def icon(im): im=im.crop(im.getbbox()); m=max(im.size); o=Image.new('RGBA',(m,m)); o.paste(im,((m-im.size[0])//2,(m-im.size[1])//2)); return dict(name='',im=o,w=float(m),h=float(m),ppu=m/.2,px=.5,py=.5,ox=0,oy=0)
def load():
    """returns (replacements for the first set, new sprites, icons)"""
    build(); A={n:sprite(n,t) for n,t in table('list.txt').items()}; O={n:sprite(n,t) for n,t in table('list2.txt').items()}; I={}
    I['IcDogs']=comp(A,[('DogHeadO',0,0,12,1,1)]); I['IcPool']=comp(A,[('Piranha',0,0,10,1,1)]); I['IcWalls']=comp(A,[('Press',-.28,0,0,1,1),('Press',.28,0,0,-1,1)])
    I['IcTurret']=comp(A,[('Turret',0,0,0,1,1),('TurretGun',0,.03,10,1,.9)]); I['IcCannon']=comp(A,[('CannonBase',0,-.02,0,1,1),('CannonBarrel',0,.02,18,1,1),('CannonWheel',.04,-.10,0,1,.8)])
    I['IcGrind']=comp(A,[('Grinder',0,0,0,1,1)]); I['IcGuill']=comp(A,[('Beam',-.30,.28,0,1,1),('Beam',.30,.28,0,1,1),('Beam',-.30,-.28,0,1,1),('Beam',.30,-.28,0,1,1),('GuillBlade',0,-.02,0,1,1),('Lunette',0,-.34,0,1,1)],.8); I['IcSteam']=comp(A,[('SteamBody',0,0,0,1,1),('SteamDrum',.46,-.04,0,1,.72)],.9)
    I['IcHarp']=comp(A,[('Harpoon',0,0,-35,1,1)]); I['IcPend']=comp(A,[('Axe',0,0,0,1,1)]); I['IcDrone']=comp(A,[('Drone',0,0,8,1,1)]); I['IcFan']=comp(A,[('FanFrame',0,0,0,1,1),('FanBlade',0,0,0,1,1),('FanGrill',0,0,0,1,1)]); I['IcSaw']=comp(A,[('SawDisc',0,0,0,1,1)]); I['IcXmas']=comp(A,[('Snowman',0,0,0,1,1)]); I['IcHat']=comp(A,[('SantaHat',0,0,0,1,1)])
    Q=props(); I['IcHook']=comp(Q,[('Hook',0,0,0,1,1)]); I['IcChair']=comp(Q,[('ChairT',0,0,0,1,1),('ChairB',0,0,0,1,1)],1.7); I['IcShovel']=comp(Q,[('Shovel',0,0,-35,1,1)],1.2); I['IcParts']=icon(Image.open(D+'icons/IcParts.png').convert('RGBA'))
    G={n:sprite(n,t) for n,t in table('list4.txt').items()}; I['IcCup']=comp(G,[('Trophy',0,0,0,1,1)],1); I['IcDomino']=comp(G,[('Domino',0,0,0,1,1)],1); I['IcWheel']=comp(G,[('WheelF',0,0,0,1,1)],1); I['IcSwap']=comp(G,[('Swap',0,0,0,1,1)],1); Q['Ball']=Q.get('Ball') or A['Ball']; I['IcSport']=comp(Q,[('BowlPin',.05,-.17,-12,1,1),('Ball',-.035,-.08,0,1,1.7)])
    for n in ('IcBody','IcDoll','IcReplay','IcUndo','IcAlbum'): I[n]=icon(Image.open(D+'icons/'+n+'.png').convert('RGBA'))
    return O,A,I
if __name__=='__main__':
    O,A,I=load(); S=Image.new('RGB',(1500,160),(70,66,72)); x=4
    for n,s in I.items(): im=s['im'].resize((94,94),Image.LANCZOS); S.paste(im,(x,30),im); x+=99
    S.save('/tmp/q.png')
