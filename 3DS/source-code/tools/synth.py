"""Sounds made for this port: explosion, fire, water, electricity and the victim's voice (formant synthesis)."""
import numpy as np
from scipy.signal import lfilter,butter
R=22050; rs=np.random.RandomState(7)
def env(n,a,d): t=np.arange(n)/R; return np.minimum(t/a,1)*np.exp(-np.maximum(t-a,0)/d)
def bp(x,lo,hi,o=2): b,a=butter(o,[lo/(R/2),min(hi/(R/2),.98)],'band'); return lfilter(b,a,x)
def lp(x,f,o=2): b,a=butter(o,f/(R/2)); return lfilter(b,a,x)
def hp(x,f,o=2): b,a=butter(o,f/(R/2),'high'); return lfilter(b,a,x)
def norm(x,g=.92): return x/np.abs(x).max()*g
N=lambda s:rs.randn(int(R*s))
def explosion():
    n=int(R*1.5); t=np.arange(n)/R; x=lp(N(1.5),900)*env(n,.003,.28)*3+lp(N(1.5),180)*env(n,.01,.5)*9+np.sin(2*np.pi*(62*t-16*t*t))*env(n,.004,.35)*1.6+hp(N(1.5),2500)*env(n,.001,.03)*.8; return norm(np.tanh(x*1.6))
def fire():
    n=int(R*2.2); x=lp(N(2.2),700)*1.6+bp(N(2.2),200,2200)*.35; m=1+.5*lp(N(2.2),9)*18; x*=np.clip(m,.3,2); k=np.zeros(n)
    for i in rs.randint(0,n-400,70): k[i:i+300]+=rs.randn(300)*np.exp(-np.arange(300)/40)*rs.rand()*.5
    return norm(x+hp(k,900))
def water(): n=int(R*2.); x=bp(N(2.),500,4200)*(1+.25*np.clip(lp(N(2.),14)*18,-1,1))+lp(N(2.),400)*.7; return norm(x,.8)
def sizzle(): n=int(R*1.6); x=hp(N(1.6),3800)*np.clip(.6+lp(N(1.6),30)*14,.15,1.6); return norm(x,.7)
def zap():
    n=int(R*.45); t=np.arange(n)/R; ph=np.cumsum(100*(1+.02*rs.randn(n)))/R; x=np.sign(np.sin(2*np.pi*ph))*(.5+.5*(rs.rand(n)>.3))+hp(N(.45),2500)*.9*(np.sin(2*np.pi*50*t)>0); return norm(np.tanh(bp(x,150,8000))*np.minimum(1,(n-np.arange(n))/R/.1))
def beep(): n=int(R*.09); t=np.arange(n)/R; return norm(np.sin(2*np.pi*1900*t)*np.minimum(1,np.minimum(t/.004,(.09-t)/.01)),.6)
def snap():
    n=int(R*.5); t=np.arange(n)/R; x=sum(a*np.sin(2*np.pi*f*t)*np.exp(-t/d) for f,a,d in ((1130,1,.09),(1870,.8,.07),(2960,.6,.05),(4210,.5,.03),(310,1.2,.05)))+hp(N(.5),1200)*np.exp(-t/.012)*1.5; return norm(np.tanh(x))
def magic():
    n=int(R*1.8); t=np.arange(n)/R; x=sum(np.sin(2*np.pi*(f*t+3*np.sin(2*np.pi*.7*k*t)/6))*a for k,(f,a) in enumerate(((110,1),(165,.8),(220,.6),(277,.5),(440,.25)),1)); return norm(x*(.75+.25*np.sin(2*np.pi*5*t))+bp(N(1.8),900,2600)*.3,.7)
def voice(dur,f0,form,breath=.05,rough=.02,amp=None,tremor=0):
    """f0, form: lists of (time 0..1, value or 4 formants); parallel formant filter, updated every 5 ms"""
    n=int(R*dur); u=np.linspace(0,1,n); F0=np.interp(u,[a for a,_ in f0],[b for _,b in f0]); t=np.arange(n)/R
    F0=F0*(1+rough*lp(rs.randn(n),40)*6)*(1+tremor*np.sin(2*np.pi*6.2*t)); ph=np.cumsum(F0)/R%1
    op=.62; g=np.where(ph<op*.7,.5*(1-np.cos(np.pi*ph/(op*.7))),np.where(ph<op,np.cos(np.pi/2*(ph-op*.7)/(op*.3)),0)); s=np.diff(g,prepend=0)*8
    s*=1+rough*3*lp(rs.randn(n),60)*4; s+=rs.randn(n)*breath*(.3+g)
    fm=np.array([[np.interp(x,[a for a,_ in form],[b[k] for _,b in form]) for k in range(4)] for x in np.linspace(0,1,n//110+1)])
    out=np.zeros(n)
    for k,(bw,gn) in enumerate(((90,1.),(110,.75),(160,.42),(230,.2))):
        y1=y2=0.; y=np.empty(n)
        for i in range(n//110+1):
            a,b=i*110,min(n,(i+1)*110)
            if a>=b: break
            r=np.exp(-np.pi*bw/R); w=2*np.pi*fm[min(i,len(fm)-1),k]/R; A1=2*r*np.cos(w); A2=-r*r; G=(1-r)*np.sqrt(1-2*r*np.cos(2*w)+r*r)
            z,zf=lfilter([G],[1,-A1,-A2],s[a:b],zi=[A1*y1+A2*y2,A2*y1]); y[a:b]=z; y2=z[-2] if len(z)>1 else y1; y1=z[-1]
        out+=y*gn*(1 if k%2==0 else -1)*(1+k*.9)
    e=np.interp(u,[a for a,_ in amp],[b for _,b in amp]) if amp else 1; return norm(np.tanh(norm(out)*1.5)*e,.9)
AA=(780,1180,2500,3500); UH=(620,1120,2400,3400); OO=(420,860,2300,3300); MM=(280,1000,2200,3200); EE=(330,2100,2800,3600); AE=(690,1650,2500,3500)
def voices():
    v={}
    v['Grunt1']=voice(.34,[(0,150),(.25,185),(1,105)],[(0,UH),(1,MM)],.10,.05,[(0,0),(.08,1),(.5,.7),(1,0)])
    v['Grunt2']=voice(.42,[(0,170),(.2,215),(1,120)],[(0,AA),(.5,UH),(1,MM)],.10,.06,[(0,0),(.06,1),(.55,.6),(1,0)])
    v['Grunt3']=voice(.30,[(0,135),(.3,160),(1,98)],[(0,MM),(.3,UH),(1,OO)],.12,.06,[(0,0),(.1,1),(.6,.6),(1,0)])
    v['Scream1']=voice(1.05,[(0,210),(.14,400),(.6,430),(1,250)],[(0,UH),(.12,AA),(.8,AA),(1,UH)],.09,.10,[(0,0),(.06,.9),(.7,1),(1,0)],.02)
    v['Scream2']=voice(1.35,[(0,240),(.1,455),(.5,520),(.75,440),(1,230)],[(0,AE),(.1,AA),(.7,AE),(1,UH)],.10,.13,[(0,0),(.05,1),(.75,1),(1,0)],.03)
    sob=[voice(.30,[(0,255-18*i),(.4,290-18*i),(1,200-14*i)],[(0,MM),(.4,UH),(1,MM)],.16,.05,[(0,0),(.2,.8),(1,0)]) for i in range(3)]; gap=np.zeros(int(R*.10)); v['Whimper']=np.concatenate([x for s_ in sob for x in (s_,gap)])*.8
    ha=[voice(.15,[(0,235-9*i),(.4,285-12*i),(1,205-9*i)],[(0,AE),(1,UH)],.22,.04,[(0,0),(.15,1),(.6,.7),(1,0)]) for i in range(5)]; v['Laugh']=np.concatenate([x for s_ in ha for x in (s_,np.zeros(int(R*.055)))])
    v['Choke']=np.concatenate([x for i in range(3) for x in (voice(.2,[(0,120),(1,90)],[(0,OO),(1,MM)],.5,.2,[(0,0),(.2,1),(1,0)]),np.zeros(int(R*.07)))])*.85
    return v
def fem(f): return tuple(int(x*1.17) for x in f)
def voices2():
    v={}; A,U,M,E=fem(AA),fem(UH),fem(MM),fem(AE)
    v['FGrunt1']=voice(.32,[(0,270),(.25,330),(1,205)],[(0,U),(1,M)],.12,.03,[(0,0),(.08,1),(.5,.7),(1,0)])
    v['FGrunt2']=voice(.38,[(0,300),(.2,395),(1,225)],[(0,A),(.5,U),(1,M)],.12,.04,[(0,0),(.06,1),(.55,.6),(1,0)])
    v['FScream1']=voice(1.0,[(0,400),(.12,760),(.65,800),(1,480)],[(0,U),(.12,A),(.8,A),(1,U)],.10,.06,[(0,0),(.05,.9),(.7,1),(1,0)],.025)
    v['FScream2']=voice(1.3,[(0,450),(.1,860),(.5,960),(.78,820),(1,420)],[(0,E),(.1,A),(.7,E),(1,U)],.11,.08,[(0,0),(.05,1),(.78,1),(1,0)],.035)
    return v
def bark():
    n=int(R*.30); t=np.arange(n)/R; f=np.interp(t/.3,[0,.12,.5,1],[260,420,300,170]); ph=np.cumsum(f*(1+.05*lp(rs.randn(n),90)*5))/R%1; s=(ph<.4)*1.-.4+rs.randn(n)*.55; x=bp(s,350,1500)*1.2+bp(s,1700,2900)*.6; return norm(np.tanh(norm(x)*3)*np.interp(t/.3,[0,.05,.35,1],[0,1,.8,0]))
def growl():
    n=int(R*1.5); t=np.arange(n)/R; ph=np.cumsum(62*(1+.12*lp(rs.randn(n),25)*8))/R%1; s=np.exp(-ph*7)+rs.randn(n)*.18; return norm(np.tanh(norm(bp(s,130,900)+bp(s,900,2200)*.35)*2.4),.8)
def shatter():
    n=int(R*.9); x=hp(N(.9),3000)*env(n,.001,.04)*1.2; t=np.arange(n)/R
    for i in range(46): k=int(rs.rand()**1.7*n*.75); f=rs.uniform(2300,8200); m=n-k; x[k:]+=np.sin(2*np.pi*f*t[:m])*np.exp(-t[:m]/rs.uniform(.01,.05))*rs.rand()*.6
    return norm(np.tanh(x*1.3))
def motor(f0,dur,rough,top):
    n=int(R*dur); t=np.arange(n)/R; ph=np.cumsum(f0*(1+rough*lp(rs.randn(n),12)*8))/R; s=sum(np.sign(np.sin(2*np.pi*ph*k))*a for k,a in ((1,1),(2,.5),(3.01,.35)))+rs.randn(n)*.35; return norm(np.tanh(norm(bp(s,60,top))*1.8),.8)
def caw():
    n=int(R*.42); t=np.arange(n)/R; ph=np.cumsum(np.interp(t/.42,[0,.2,1],[520,640,430])*(1+.08*lp(rs.randn(n),160)*5))/R%1; s=(ph<.3)*1.-.3+rs.randn(n)*.45; return norm(np.tanh(norm(bp(s,900,2600)+bp(s,3000,5200)*.5)*2.6)*np.interp(t/.42,[0,.08,.7,1],[0,1,.8,0]))
def splash():
    n=int(R*.8); x=bp(N(.8),400,3800)*env(n,.02,.16)*1.5+hp(N(.8),2500)*env(n,.05,.1)*.5; t=np.arange(n)/R
    for i in range(16): k=int((.1+.85*rs.rand())*n*.8); m=n-k; f=rs.uniform(420,1300); x[k:]+=np.sin(2*np.pi*(f*t[:m]+f*3*t[:m]**2))*np.exp(-t[:m]/.03)*.25
    return norm(x)
def chain():
    n=int(R*.7); t=np.arange(n)/R; x=np.zeros(n)
    for i in range(13): k=int(i*.048*R+rs.rand()*300); m=n-k; x[k:]+=sum(np.sin(2*np.pi*f*rs.uniform(.95,1.05)*t[:m]) for f in (2100,3350,4900))*np.exp(-t[:m]/.018)*rs.uniform(.4,1)
    return norm(x)
def thunk():
    n=int(R*.8); t=np.arange(n)/R; x=np.zeros(n); w=int(.16*R); x[:w]+=hp(N(.16)[:w],2200)*np.linspace(0,1,w)**2*.5; m=n-w; x[w:]+=np.sin(2*np.pi*(95*t[:m]-40*t[:m]**2))*np.exp(-t[:m]/.07)*1.8+lp(N(.8)[:m],700)*np.exp(-t[:m]/.03)*4+sum(np.sin(2*np.pi*f*t[:m])*a for f,a in ((1420,.5),(2630,.35),(3900,.2)))*np.exp(-t[:m]/.12); return norm(np.tanh(x))
def grind():
    n=int(R*1.2); t=np.arange(n)/R; m=motor(48,1.2,.1,1500); c=bp(N(1.2),500,3200)*np.clip(lp(N(1.2),22)*18,0,2); return norm(m+norm(c)*.9,.85)
def bells():
    n=int(R*1.1); t=np.arange(n)/R; x=np.zeros(n)
    for i,k0 in enumerate((0,.18,.36,.72)): k=int(k0*R); m=n-k; x[k:]+=sum(np.sin(2*np.pi*f*t[:m]+i)*a for f,a in ((3250,1),(4480,.7),(5900,.5),(7300,.3)))*np.exp(-t[:m]/.07)
    return norm(x,.7)
def sounds():
    v=dict(Explosion=explosion(),Fire=fire(),Water=water(),Sizzle=sizzle(),Zap=zap(),Beep=beep(),Snap=snap(),Magic=magic()); v.update(voices()); v.update(Bark=bark(),Growl=growl(),Shatter=shatter(),Engine=motor(34,1.2,.12,700),DrillL=motor(128,.9,.03,5200),DroneL=motor(205,.9,.05,3800),Caw=caw(),Splash=splash(),ChainS=chain(),Thunk=thunk(),Grind=grind(),Bells=bells()); v.update(voices2()); return v
LOOPS=('Fire','Water','Sizzle','Magic','Growl','Engine','DrillL','DroneL','Grind')
if __name__=='__main__':
    for k,x in sounds().items():
        f=np.abs(np.fft.rfft(x*np.hanning(len(x)))); fr=np.fft.rfftfreq(len(x),1/R); c=(f*fr).sum()/f.sum(); print(k,round(len(x)/R,2),'s rms',round(float(np.sqrt((x**2).mean())),3),'centroid',int(c),'nan',np.isnan(x).any())
