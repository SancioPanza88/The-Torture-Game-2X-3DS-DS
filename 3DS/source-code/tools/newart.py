"""Original art for the tools added by this port (drawn here, not taken from the PC game)."""
import cairocffi as C, math
import numpy as np
from PIL import Image, ImageFilter
K=4
def canvas(w,h):
    s=C.ImageSurface(C.FORMAT_ARGB32,w*K,h*K); c=C.Context(s); c.scale(K,K); c.set_line_join(C.LINE_JOIN_ROUND); c.set_line_cap(C.LINE_CAP_ROUND); return s,c
def done(s,noise=10,seed=1,wear=0):
    s.flush(); a=np.frombuffer(s.get_data(),np.uint8).reshape(s.get_height(),s.get_width(),4).astype(np.float32)[...,[2,1,0,3]]
    al=a[...,3:4]/255; rgb=np.where(al>0,a[...,:3]/np.maximum(al,1e-3),0); r=np.random.RandomState(seed)
    H,W=rgb.shape[:2]; n=np.array(Image.fromarray((r.rand(H//3+1,W//3+1)*255).astype(np.uint8)).resize((W,H),Image.BICUBIC)).astype(np.float32)/255-.5
    m=np.array(Image.fromarray((r.rand(H//14+2,W//14+2)*255).astype(np.uint8)).resize((W,H),Image.BICUBIC)).astype(np.float32)/255-.5
    rgb=rgb+n[...,None]*noise*2+m[...,None]*(noise*2.2+wear); o=np.concatenate([np.clip(rgb,0,255),a[...,3:4]],-1).astype(np.uint8)
    im=Image.fromarray(o,'RGBA'); pm=np.array(im).astype(np.float32); pm[...,:3]*=pm[...,3:4]/255
    sm=np.stack([np.array(Image.fromarray(pm[...,i]).resize((W//2,H//2),Image.BOX)) for i in range(4)],-1); sm[...,:3]=np.where(sm[...,3:4]>.5,sm[...,:3]*255/np.maximum(sm[...,3:4],1e-3),0)
    return Image.fromarray(np.clip(sm,0,255).astype(np.uint8),'RGBA')       # 2x oversampled
def lg(c,x0,y0,x1,y1,st):
    g=C.LinearGradient(x0,y0,x1,y1)
    for p,(r,gg,b) in st: g.add_color_stop_rgb(p,r/255,gg/255,b/255)
    c.set_source(g)
def rg(c,x,y,r0,r1,st):
    g=C.RadialGradient(x,y,r0,x,y,r1)
    for p,(r,gg,b) in st: g.add_color_stop_rgb(p,r/255,gg/255,b/255)
    c.set_source(g)
def rr(c,x,y,w,h,r):
    c.new_sub_path(); c.arc(x+w-r,y+r,r,-math.pi/2,0); c.arc(x+w-r,y+h-r,r,0,math.pi/2); c.arc(x+r,y+h-r,r,math.pi/2,math.pi); c.arc(x+r,y+r,r,math.pi,1.5*math.pi); c.close_path()
def out(c,w=1.2,a=.75): c.set_source_rgba(.05,.04,.04,a); c.set_line_width(w); c.stroke()
def poly(c,p):
    c.move_to(*p[0]); [c.line_to(*q) for q in p[1:]]; c.close_path()
STEEL=[(0,(225,228,232)),(.25,(150,154,160)),(.55,(96,99,105)),(.8,(140,143,150)),(1,(60,62,67))]
WOOD=[(0,(176,124,74)),(.4,(140,92,50)),(1,(78,48,26))]
def hammer():
    s,c=canvas(150,64)                                        # head on the left, handle to the right
    rr(c,34,27,112,12,5); lg(c,0,27,0,39,WOOD); c.fill_preserve(); out(c)
    for i in range(5): c.move_to(60+i*17,30+i%3*2); c.line_to(74+i*17,30+i%3*2.2); c.set_source_rgba(.25,.14,.06,.45); c.set_line_width(.8); c.stroke()
    rr(c,18,8,20,48,3); lg(c,18,0,38,0,STEEL); c.fill_preserve(); out(c)
    rr(c,14,2,28,12,3); lg(c,14,0,42,0,STEEL); c.fill_preserve(); out(c)
    poly(c,[(20,54),(36,54),(33,62),(23,62)]); lg(c,18,0,38,0,STEEL); c.fill_preserve(); out(c)
    return done(s,7,2,10)
def torch():
    s,c=canvas(130,84)                                        # nozzle on the left
    rr(c,66,30,34,52,9); lg(c,66,0,100,0,[(0,(230,90,40)),(.35,(200,52,20)),(1,(92,18,8))]); c.fill_preserve(); out(c)
    c.rectangle(66,48,34,12); c.set_source_rgba(.95,.9,.8,.9); c.fill(); poly(c,[(83,49.5),(89,59),(77,59)]); c.set_source_rgb(.12,.1,.1); c.fill()
    rr(c,72,18,22,14,3); lg(c,72,0,94,0,STEEL); c.fill_preserve(); out(c)
    rr(c,96,20,24,8,4); lg(c,0,20,0,28,[(0,(70,70,74)),(1,(24,24,26))]); c.fill_preserve(); out(c)
    c.move_to(78,22); c.curve_to(60,20,52,14,34,14); c.set_source_rgb(.10,.09,.08); c.set_line_width(9); c.stroke_preserve(); lg(c,0,8,0,22,[(0,(240,200,120)),(.5,(176,124,50)),(1,(96,62,20))]); c.set_line_width(7); c.stroke()
    poly(c,[(36,6),(36,22),(10,24),(10,4)]); lg(c,0,4,0,24,STEEL); c.fill_preserve(); out(c)
    for x in (16,22,28): c.move_to(x,6); c.line_to(x,22); c.set_source_rgba(0,0,0,.45); c.set_line_width(1.4); c.stroke()
    return done(s,7,3,12)
def acid():
    s,c=canvas(62,100)
    rr(c,21,4,20,12,3); lg(c,21,0,41,0,[(0,(70,70,74)),(.4,(44,44,48)),(1,(16,16,18))]); c.fill_preserve(); out(c)
    c.move_to(24,16); c.line_to(38,16); c.line_to(38,30); c.curve_to(40,38,56,40,56,54); c.line_to(56,88); c.curve_to(56,94,52,96,48,96); c.line_to(14,96); c.curve_to(10,96,6,94,6,88); c.line_to(6,54); c.curve_to(6,40,22,38,24,30); c.close_path()
    lg(c,6,0,56,0,[(0,(196,222,206)),(.15,(232,246,238)),(.5,(150,180,164)),(1,(84,108,96))]); c.fill_preserve(); out(c,1.6)
    c.rectangle(8.5,52,45,41.5); lg(c,8,0,54,0,[(0,(150,220,30)),(.2,(206,250,90)),(.6,(128,196,20)),(1,(62,108,6))]); c.fill()
    rr(c,13,60,36,26,2); c.set_source_rgb(.95,.78,.1); c.fill_preserve(); out(c,1.4)
    poly(c,[(31,63),(41,82),(21,82)]); c.set_source_rgb(.08,.07,.05); c.set_line_width(2.4); c.stroke(); c.rectangle(30,69,2.4,6); c.fill(); c.rectangle(30,77,2.4,2.4); c.fill()
    c.move_to(12,54); c.line_to(12,90); c.set_source_rgba(1,1,1,.55); c.set_line_width(2); c.stroke()
    return done(s,4,4)
def grenade():
    s,c=canvas(60,84)
    c.save(); c.translate(29,52); c.scale(1,1.14); c.arc(0,0,25,0,6.29); c.restore(); rg(c,20,42,2,36,[(0,(128,140,84)),(.45,(82,94,48)),(1,(30,36,16))]); c.fill_preserve(); out(c,1.6)
    c.save(); c.translate(29,52); c.scale(1,1.14); c.arc(0,0,25,0,6.29); c.restore(); c.clip()
    c.set_source_rgba(.06,.08,.02,.75); c.set_line_width(2.4)
    for x in (12,23,35,46): c.move_to(x,20); c.line_to(x,84); c.stroke()
    for y in (36,48,60,72): c.move_to(2,y); c.line_to(58,y); c.stroke()
    c.reset_clip(); rr(c,20,12,18,14,2); lg(c,20,0,38,0,STEEL); c.fill_preserve(); out(c)
    c.move_to(34,12); c.curve_to(50,14,56,28,56,46); c.set_source_rgb(.08,.08,.08); c.set_line_width(6); c.stroke_preserve(); lg(c,34,0,58,0,STEEL); c.set_line_width(4); c.stroke()
    c.arc(13,12,8,0,6.29); c.set_source_rgb(.08,.08,.08); c.set_line_width(4); c.stroke_preserve(); lg(c,5,4,21,20,STEEL); c.set_line_width(2.4); c.stroke()
    return done(s,8,5,10)
def crossbow():
    s,c=canvas(160,86)                                        # shoots to the left
    poly(c,[(24,40),(104,38),(122,32),(152,36),(154,58),(128,54),(112,50),(100,66),(90,64),(96,49),(24,48)]); lg(c,0,34,0,62,WOOD); c.fill_preserve(); out(c,1.5)
    c.move_to(36,4); c.curve_to(14,18,14,68,36,82); c.set_source_rgb(.07,.07,.07); c.set_line_width(8); c.stroke_preserve(); lg(c,14,0,36,0,STEEL); c.set_line_width(5.6); c.stroke()
    c.move_to(36,4); c.line_to(82,42); c.line_to(36,82); c.set_source_rgba(.88,.86,.78,.95); c.set_line_width(1.3); c.stroke()
    c.rectangle(8,41,78,2.6); lg(c,0,41,0,44,[(0,(230,230,234)),(1,(110,112,118))]); c.fill(); poly(c,[(2,42.3),(12,38.5),(12,46)]); c.set_source_rgb(.75,.76,.8); c.fill_preserve(); out(c,.8)
    rr(c,78,35,12,10,2); lg(c,0,35,0,45,STEEL); c.fill_preserve(); out(c)
    return done(s,7,6,12)
def bolt():
    s,c=canvas(66,14)                                         # tip (in the body) on the left, feathers on the right
    c.rectangle(6,5.6,52,2.8); lg(c,0,5.6,0,8.4,[(0,(214,176,120)),(1,(110,76,40))]); c.fill_preserve(); out(c,.9)
    rr(c,1,4.4,9,5.2,2.2); lg(c,0,4,0,10,STEEL); c.fill_preserve(); out(c,.8)
    for d in (-1,1): poly(c,[(46,7),(52,7+6*d),(64,7+6*d),(60,7)]); c.set_source_rgb(.78,.12,.1); c.fill_preserve(); out(c,.8)
    return done(s,6,7)
def paddle():
    s,c=canvas(84,60)
    rr(c,14,30,60,24,6); lg(c,0,30,0,54,[(0,(236,238,240)),(.3,(206,208,212)),(1,(120,122,128))]); c.fill_preserve(); out(c,1.4)
    rr(c,10,50,68,8,2); lg(c,10,0,78,0,STEEL); c.fill_preserve(); out(c)
    rr(c,24,6,40,18,8); lg(c,0,6,0,24,[(0,(240,70,50)),(.5,(204,30,20)),(1,(110,10,8))]); c.fill_preserve(); out(c,1.4)
    c.rectangle(34,22,20,10); lg(c,34,0,54,0,[(0,(90,90,94)),(1,(40,40,44))]); c.fill_preserve(); out(c)
    poly(c,[(46,33),(38,43),(43,43),(40,51),(50,40),(45,40),(49,33)]); c.set_source_rgb(.95,.7,.05); c.fill_preserve(); out(c,.8)
    return done(s,5,8)
def bandage():
    s,c=canvas(86,60)
    poly(c,[(30,44),(84,50),(84,58),(26,55)]); lg(c,0,44,0,58,[(0,(244,240,226)),(1,(188,180,160))]); c.fill_preserve(); out(c,1)
    c.arc(30,30,26,0,6.29); rg(c,24,22,2,34,[(0,(252,250,240)),(.6,(228,222,204)),(1,(170,162,142))]); c.fill_preserve(); out(c,1.4)
    for r in range(8,25,3): c.arc(30,30,r,0,6.29); c.set_source_rgba(.45,.4,.32,.5); c.set_line_width(.9); c.stroke()
    c.arc(30,30,5,0,6.29); c.set_source_rgb(.25,.22,.18); c.fill()
    c.rectangle(64,48.5,9,3); c.rectangle(67,45.5,3,9); c.set_source_rgb(.85,.1,.1); c.fill()
    return done(s,5,9)
def needle():
    s,c=canvas(112,44)                                        # tip on the left
    c.move_to(2,30); c.curve_to(34,40,66,36,88,14); c.set_source_rgb(.06,.06,.06); c.set_line_width(5); c.stroke_preserve(); lg(c,0,10,0,38,[(0,(240,242,246)),(1,(130,134,142))]); c.set_line_width(3.2); c.stroke()
    c.arc(90,12,4.2,0,6.29); c.set_source_rgb(.5,.52,.56); c.set_line_width(2.2); c.stroke()
    c.move_to(90,12); c.curve_to(104,4,112,20,98,24); c.curve_to(84,30,96,42,108,38); c.set_source_rgb(.12,.12,.14); c.set_line_width(2.2); c.stroke()
    return done(s,3,10)
def flame():
    s,c=canvas(40,56)
    for r,cc in ((1,(1,.36,.02)),(.72,(1,.66,.1)),(.42,(1,.95,.6))):
        c.save(); c.translate(20,50); c.scale(r,r); c.move_to(0,3); c.curve_to(-26,0,-18,-24,-6,-34); c.curve_to(-6,-24,0,-24,0,-30); c.curve_to(2,-38,-2,-44,4,-48); c.curve_to(4,-34,26,-16,12,-2); c.curve_to(8,2,4,3,0,3); c.close_path(); c.set_source_rgba(*cc,.95); c.fill(); c.restore()
    return done(s,2,11).filter(ImageFilter.GaussianBlur(1.6))
def icface():
    s,c=canvas(64,64)
    c.arc(32,32,27,0,6.29); rg(c,24,22,2,42,[(0,(255,226,190)),(.7,(236,186,140)),(1,(170,112,76))]); c.fill_preserve(); out(c,2)
    for x in (22,42): c.arc(x,27,4,0,6.29); c.set_source_rgb(.1,.08,.07); c.fill()
    c.arc(32,36,13,.35,2.79); c.set_source_rgb(.45,.08,.06); c.set_line_width(3.4); c.stroke(); return done(s,2,12)
def icshirt():
    s,c=canvas(64,64)
    poly(c,[(22,8),(42,8),(60,20),(53,32),(46,28),(46,58),(18,58),(18,28),(11,32),(4,20)]); lg(c,4,0,60,0,[(0,(60,120,196)),(.4,(84,150,226)),(1,(30,66,120))]); c.fill_preserve(); out(c,2)
    c.arc(32,7,8,.1,3.04); c.set_source_rgb(.08,.16,.3); c.fill(); return done(s,4,13)
def icroom():
    s,c=canvas(64,64)
    rr(c,5,5,54,54,4); c.set_source_rgb(.42,.44,.46); c.fill_preserve(); out(c,2)
    for j in range(3):
        for i in range(3): c.rectangle(8+i*17,8+j*17,14,14); g=.8+.05*((i+j)%2); c.set_source_rgb(g,g*1.02,g*1.03); c.fill()
    return done(s,5,14,16)
def iccam():
    s,c=canvas(64,64)
    rr(c,4,16,56,40,6); lg(c,0,16,0,56,[(0,(96,98,104)),(1,(34,35,38))]); c.fill_preserve(); out(c,2); rr(c,20,8,22,10,3); c.set_source_rgb(.25,.25,.27); c.fill()
    c.arc(32,36,14,0,6.29); c.set_source_rgb(.82,.84,.88); c.fill_preserve(); out(c,1.5); c.arc(32,36,10,0,6.29); rg(c,28,32,1,13,[(0,(150,190,240)),(.5,(40,70,130)),(1,(8,12,30))]); c.fill(); c.rectangle(47,21,8,5); c.set_source_rgb(1,.9,.5); c.fill(); return done(s,3,15)
def ichead():
    s,c=canvas(64,64)
    c.save(); c.translate(25,34); c.scale(.8,1); c.arc(0,0,25,0,6.29); c.restore(); c.set_source_rgb(.88,.74,.6); c.fill_preserve(); out(c,2)
    for x in (18,32): c.arc(x,30,3,0,6.29); c.set_source_rgb(.1,.08,.07); c.fill()
    c.move_to(19,46); c.line_to(31,46); c.set_source_rgb(.4,.1,.08); c.set_line_width(2.6); c.stroke()
    c.set_source_rgb(.95,.75,.1); c.set_line_width(4)
    c.move_to(54,14); c.line_to(54,54); c.stroke(); poly(c,[(54,4),(62,16),(46,16)]); c.fill(); poly(c,[(54,62),(62,50),(46,50)]); c.fill(); return done(s,2,16)

def wrench():
    s,c=canvas(150,46)
    rr(c,38,17,84,12,5); lg(c,0,17,0,29,STEEL); c.fill_preserve(); out(c)
    c.arc(130,23,15,0,6.29); lg(c,0,8,0,38,STEEL); c.fill_preserve(); out(c); c.save(); c.set_operator(C.OPERATOR_CLEAR); c.arc(130,23,7.5,0,6.29); c.fill(); c.restore(); c.arc(130,23,7.5,0,6.29); out(c)
    c.arc(25,23,20,0,6.29); lg(c,0,3,0,43,STEEL); c.fill_preserve(); out(c); c.save(); c.set_operator(C.OPERATOR_CLEAR); poly(c,[(-4,12),(20,14),(28,23),(20,32),(-4,34)]); c.fill(); c.restore(); c.move_to(6,13); c.line_to(20,14); c.line_to(28,23); c.line_to(20,32); c.line_to(6,33); out(c)
    return done(s,7,21,12)
def crowbar():
    s,c=canvas(170,56)
    c.move_to(12,44); c.curve_to(4,18,18,8,36,16); c.curve_to(44,20,52,22,60,22); c.line_to(150,22); c.line_to(166,16)
    c.set_source_rgb(.06,.05,.05); c.set_line_width(13); c.stroke_preserve(); lg(c,0,10,0,32,[(0,(206,56,40)),(.45,(160,30,22)),(1,(80,12,10))]); c.set_line_width(10.4); c.stroke()
    c.move_to(14,40); c.line_to(11,52); c.set_source_rgb(.7,.7,.72); c.set_line_width(6); c.stroke(); return done(s,7,22,16)
def handsaw():
    s,c=canvas(176,56)
    p=[(4,20),(124,12),(124,44),(8,32)]; t=[]
    for i in range(29): x=8+i*4; y=32+(x-8)*12/116; t+=[(x,y),(x+2,y+4)]
    poly(c,[(4,20),(124,12),(124,44)]+t[::-1]); lg(c,0,12,0,46,[(0,(232,234,238)),(.5,(176,180,186)),(1,(120,124,132))]); c.fill_preserve(); out(c,1)
    poly(c,[(118,8),(150,4),(170,14),(172,40),(158,52),(120,48)]); lg(c,0,4,0,52,WOOD); c.fill_preserve(); out(c,1.6); c.save(); c.set_operator(C.OPERATOR_CLEAR); rr(c,132,16,26,22,9); c.fill(); c.restore(); rr(c,132,16,26,22,9); out(c,1.4)
    return done(s,6,23,8)
def fork():
    s,c=canvas(140,30)
    for y in (5,11.5,18,24.5): rr(c,2,y-1.6,40,3.2,1.5); lg(c,0,2,0,28,STEEL); c.fill_preserve(); out(c,.8)
    c.move_to(38,3); c.curve_to(56,4,58,12,74,12.5); c.line_to(132,10); c.curve_to(140,12,140,18,132,20); c.line_to(74,17.5); c.curve_to(58,18,56,26,38,27); c.close_path(); lg(c,0,3,0,27,STEEL); c.fill_preserve(); out(c); return done(s,4,24,6)
def spoon():
    s,c=canvas(140,36)
    c.move_to(44,15); c.line_to(130,12); c.curve_to(140,14,140,22,130,24); c.line_to(44,21); c.close_path(); lg(c,0,12,0,24,STEEL); c.fill_preserve(); out(c)
    c.save(); c.translate(26,18); c.scale(1.5,1); c.arc(0,0,15.5,0,6.29); c.restore(); rg(c,32,24,2,30,[(0,(250,250,252)),(.5,(160,164,170)),(1,(70,72,78))]); c.fill_preserve(); out(c); return done(s,3,25,5)
def feather():
    s,c=canvas(130,44)
    c.move_to(6,26); c.curve_to(30,2,76,0,104,18); c.curve_to(80,40,36,44,6,26); c.close_path(); lg(c,0,2,0,40,[(0,(252,250,255)),(1,(190,190,214))]); c.fill_preserve(); out(c,1,.5)
    c.set_source_rgba(.45,.45,.6,.55); c.set_line_width(.9)
    for i in range(16): x=14+i*5.4; c.move_to(x+6,23.5-i*.25); c.line_to(x-3,12+abs(i-8)*.7); c.move_to(x+6,23.5-i*.25); c.line_to(x-2,34-abs(i-8)*.6); c.stroke()
    c.move_to(6,26); c.curve_to(50,22,90,20,128,12); c.set_source_rgb(.82,.76,.6); c.set_line_width(2.4); c.stroke(); return done(s,2,26)
def tknife():
    s,c=canvas(96,22)
    poly(c,[(1,11),(22,3),(54,5),(54,17),(22,19)]); lg(c,0,3,0,19,STEEL); c.fill_preserve(); out(c,1); c.move_to(4,11); c.line_to(54,11); c.set_source_rgba(1,1,1,.6); c.set_line_width(1); c.stroke()
    rr(c,54,6.5,32,9,3); c.set_source_rgb(.13,.12,.13); c.fill_preserve(); out(c); c.arc(89,11,5,0,6.29); c.set_source_rgb(.5,.52,.55); c.set_line_width(2.4); c.stroke()
    for x in (60,67,74,81): c.move_to(x,7); c.line_to(x,15); c.set_source_rgba(.6,.1,.1,.9); c.set_line_width(2); c.stroke()
    return done(s,4,27)
def hose():
    s,c=canvas(120,60)
    c.move_to(58,22); c.curve_to(90,22,100,34,116,56); c.set_source_rgb(.04,.12,.06); c.set_line_width(15); c.stroke_preserve(); lg(c,60,10,110,60,[(0,(80,190,96)),(1,(20,84,36))]); c.set_line_width(12); c.stroke()
    poly(c,[(6,15),(34,11),(60,13),(60,31),(34,33),(6,29)]); lg(c,0,11,0,33,[(0,(250,206,90)),(.5,(200,146,40)),(1,(110,72,12))]); c.fill_preserve(); out(c,1.4)
    for x in (38,44,50): c.move_to(x,12); c.line_to(x,32); c.set_source_rgba(.2,.1,0,.6); c.set_line_width(1.6); c.stroke()
    return done(s,5,28,6)
def rcbomb():
    s,c=canvas(74,70)
    for i,x in enumerate((8,26,44)): rr(c,x,20,19,46,4); lg(c,x,0,x+19,0,[(0,(232,70,50)),(.4,(200,36,26)),(1,(96,10,8))]); c.fill_preserve(); out(c,1.3)
    c.rectangle(4,36,64,8); c.set_source_rgb(.1,.1,.1); c.fill(); rr(c,18,12,36,20,3); c.set_source_rgb(.2,.22,.2); c.fill_preserve(); out(c); c.rectangle(22,16,20,11); c.set_source_rgb(.05,.12,.05); c.fill(); c.set_source_rgb(.3,1,.3); c.rectangle(24,20,4,3); c.rectangle(30,20,4,3); c.rectangle(36,20,4,3); c.fill(); c.arc(48,21,3,0,6.29); c.set_source_rgb(1,.2,.1); c.fill()
    c.move_to(50,12); c.line_to(62,1); c.set_source_rgb(.7,.7,.74); c.set_line_width(1.8); c.stroke(); return done(s,5,29)
def rpg():
    s,c=canvas(200,62)
    rr(c,30,18,140,16,5); lg(c,0,18,0,34,[(0,(124,132,90)),(.5,(86,94,58)),(1,(40,44,24))]); c.fill_preserve(); out(c,1.5); poly(c,[(166,20),(196,10),(196,42),(166,32)]); lg(c,0,10,0,42,STEEL); c.fill_preserve(); out(c); rr(c,84,15,44,22,6); lg(c,0,15,0,37,WOOD); c.fill_preserve(); out(c,1.3)
    poly(c,[(72,34),(84,34),(80,56),(68,54)]); c.set_source_rgb(.14,.12,.11); c.fill_preserve(); out(c); poly(c,[(112,36),(122,36),(120,56),(110,56)]); lg(c,0,36,0,56,WOOD); c.fill_preserve(); out(c); c.rectangle(58,10,4,8); c.rectangle(92,8,4,8); c.set_source_rgb(.1,.1,.1); c.fill()
    poly(c,[(32,16),(32,36),(14,36),(2,26),(14,16)]); lg(c,0,16,0,36,[(0,(120,140,80)),(1,(40,54,20))]); c.fill_preserve(); out(c); return done(s,6,30,8)
def rocket():
    s,c=canvas(84,28)
    poly(c,[(60,14),(80,2),(80,26)]); c.set_source_rgb(.3,.3,.32); c.fill_preserve(); out(c); rr(c,24,9,44,10,3); lg(c,0,9,0,19,STEEL); c.fill_preserve(); out(c); poly(c,[(2,14),(16,4),(32,4),(32,24),(16,24)]); lg(c,0,4,0,24,[(0,(124,146,80)),(1,(40,54,20))]); c.fill_preserve(); out(c); return done(s,5,31)
def trap(open_):
    s,c=canvas(116,64)
    c.save(); c.translate(58,50)
    def jaw(sg):
        c.save(); c.scale(1,sg)
        c.move_to(-46,0); c.curve_to(-46,-34 if not open_ else -14,46,-34 if not open_ else -14,46,0); c.set_source_rgb(.06,.05,.05); c.set_line_width(8); c.stroke_preserve(); lg(c,0,-30,0,2,[(0,(170,150,130)),(.5,(120,96,78)),(1,(60,44,36))]); c.set_line_width(5.4); c.stroke()
        for i in range(-4,5):
            x=i*9.4; y=-(25 if not open_ else 10)*(1-(x/46)**2); poly(c,[(x-3.6,y),(x+3.6,y),(x,y+(11 if not open_ else -13))]); lg(c,0,-40,0,0,STEEL); c.fill_preserve(); out(c,.8)
        c.restore()
    jaw(1)
    if open_: c.save(); c.translate(0,2); jaw(-.55); c.restore()
    c.restore(); rr(c,36,46,44,10,4); lg(c,0,46,0,56,[(0,(140,118,100)),(1,(54,40,32))]); c.fill_preserve(); out(c,1.4); c.arc(58,50,6,0,6.29); lg(c,0,44,0,56,STEEL); c.fill_preserve(); out(c); return done(s,9,32,26)
def orb():
    s,c=canvas(70,70)
    c.arc(35,35,31,0,6.29); rg(c,30,28,1,33,[(0,(250,220,255)),(.25,(190,90,250)),(.7,(90,20,170)),(1,(24,4,54))]); c.fill_preserve(); out(c,1.6)
    c.set_line_width(2.2)
    for k in range(5):
        a=k*1.257; c.move_to(35,35); c.curve_to(35+14*math.cos(a),35+14*math.sin(a),35+26*math.cos(a+.6),35+26*math.sin(a+.6),35+18*math.cos(a+1.5),35+18*math.sin(a+1.5)); c.set_source_rgba(.4,1,.75,.75); c.stroke()
    c.save(); c.translate(35,35); c.scale(1.5,.8); c.arc(0,0,8,0,6.29); c.restore(); c.set_source_rgb(.95,.95,.5); c.fill_preserve(); out(c,1); c.save(); c.translate(35,35); c.scale(.28,.9); c.arc(0,0,8,0,6.29); c.restore(); c.set_source_rgb(.05,0,.08); c.fill(); return done(s,3,33)
def stencil():
    s,c=canvas(64,64); rr(c,5,5,54,54,3); lg(c,5,5,59,59,[(0,(206,178,124)),(1,(160,128,80))]); c.fill_preserve(); out(c,1.6)
    c.save(); c.set_operator(C.OPERATOR_CLEAR); c.set_line_width(7); c.move_to(18,50); c.line_to(32,14); c.line_to(46,50); c.stroke(); c.move_to(26,38); c.line_to(38,38); c.stroke(); c.restore(); c.set_source_rgba(.1,.08,.05,.9); c.set_line_width(5); c.move_to(18,50); c.line_to(32,14); c.line_to(46,50); c.stroke(); c.move_to(26,38); c.line_to(38,38); c.stroke(); return done(s,6,34)
def trash():
    s,c=canvas(60,72); poly(c,[(8,18),(52,18),(47,68),(13,68)]); lg(c,8,0,52,0,STEEL); c.fill_preserve(); out(c,1.6); rr(c,4,10,52,8,3); lg(c,4,0,56,0,STEEL); c.fill_preserve(); out(c,1.6); rr(c,23,4,14,7,3); out(c,2.6)
    for x in (20,30,40): c.move_to(x,25); c.line_to(x*.9+3,61); c.set_source_rgba(.1,.1,.1,.6); c.set_line_width(2.6); c.stroke()
    return done(s,5,35,8)
FLESH=[(0,(236,140,130)),(.5,(196,84,80)),(1,(110,30,34))]
def guts():
    s,c=canvas(96,60); pts=[(8,30),(16,8),(34,10),(34,32),(22,50),(44,56),(52,34),(48,14),(66,6),(74,24),(64,40),(72,54),(88,46),(90,22)]
    def path():
        c.move_to(*pts[0])
        for i in range(1,len(pts)-1): q=pts[i]; n=pts[i+1]; c.curve_to(*q,*q,(q[0]+n[0])/2,(q[1]+n[1])/2)
    path(); c.set_source_rgb(.2,.03,.04); c.set_line_width(13); c.stroke(); path(); lg(c,0,0,0,60,[(0,(242,158,140)),(1,(184,84,78))]); c.set_line_width(10); c.stroke(); path(); c.set_source_rgba(1,.86,.8,.5); c.set_line_width(2.4); c.stroke(); return done(s,9,36,14)
def blob(w,h,p,st,seed,extra=None):
    s,c=canvas(w,h); c.move_to(*p[0]); [c.curve_to(*p[i],*p[i+1],*p[i+2]) for i in range(1,len(p)-2,3)]; c.close_path(); rg(c,w*.35,h*.3,1,w*.8,st); c.fill_preserve(); out(c,1.5); extra and extra(c); return done(s,8,seed,12)
def liver(): return blob(84,52,[(4,24),(8,2),(40,2),(60,6),(84,10),(84,24),(70,28),(50,32),(44,50),(24,48),(8,46),(2,40),(4,24)],[(0,(176,70,56)),(.5,(120,30,26)),(1,(60,10,12))],37)
def stomach(): return blob(64,56,[(14,2),(24,2),(22,12),(26,18),(44,4),(64,20),(58,38),(50,58),(24,56),(16,44),(6,30),(10,16),(14,2)],[(0,(240,160,140)),(.6,(206,100,92)),(1,(120,40,40))],38)
def lung():
    def v(c):
        c.set_source_rgba(.45,.1,.12,.6); c.set_line_width(1.4)
        for a,b,d in ((28,18,52),(28,30,62),(28,42,50)): c.move_to(a,b-6); c.curve_to(a-6,b,18,b+4,12,b+12); c.stroke()
    return blob(48,78,[(34,2),(42,10),(44,40),(40,70),(36,78),(22,64),(10,72),(0,74),(2,40),(14,18),(20,4),(28,-2),(34,2)],[(0,(246,178,172)),(.6,(214,120,120)),(1,(130,50,56))],39,v)
def kidney(): return blob(36,50,[(20,2),(38,2),(38,30),(30,44),(22,54),(6,50),(8,40),(10,32),(18,32),(14,24),(6,16),(6,4),(20,2)],[(0,(190,80,66)),(.6,(140,40,36)),(1,(70,14,16))],40)
def eye():
    s,c=canvas(40,30); c.move_to(26,15); c.curve_to(32,20,34,12,39,18); c.set_source_rgb(.8,.2,.2); c.set_line_width(3); c.stroke(); c.arc(15,15,13,0,6.29); rg(c,11,10,1,16,[(0,(255,255,255)),(.7,(236,226,214)),(1,(170,130,120))]); c.fill_preserve(); out(c,1); c.arc(9,15,6,0,6.29); c.set_source_rgb(.3,.46,.3); c.fill(); c.arc(8,15,3,0,6.29); c.set_source_rgb(.04,.04,.04); c.fill(); return done(s,2,41)
def flap(): return blob(56,28,[(2,14),(8,0),(26,6),(40,2),(56,0),(56,18),(44,22),(30,20),(22,30),(10,26),(2,24),(0,20),(2,14)],[(0,(236,206,176)),(.7,(206,166,134)),(1,(150,60,50))],42)
def ichair():
    s,c=canvas(64,64); c.arc(32,36,20,0,6.29); c.set_source_rgb(.9,.76,.62); c.fill_preserve(); out(c,1.6); c.move_to(6,58); c.curve_to(2,0,62,0,58,58); c.line_to(48,56); c.curve_to(52,30,40,22,20,28); c.curve_to(14,36,16,48,16,56); c.close_path(); lg(c,0,4,0,60,[(0,(150,84,36)),(1,(70,34,12))]); c.fill_preserve(); out(c,1.6); return done(s,4,43,10)
def icskin():
    s,c=canvas(64,64)
    for x,y,k in ((22,24,(250,214,180)),(42,28,(190,130,88)),(30,44,(104,64,42))): c.arc(x,y,16,0,6.29); c.set_source_rgb(*[q/255 for q in k]); c.fill_preserve(); out(c,1.8)
    return done(s,2,44)
def icpose():
    s,c=canvas(64,64); c.set_source_rgb(.92,.86,.76); c.arc(32,12,8,0,6.29); c.fill(); c.set_line_width(7); c.move_to(32,22); c.line_to(32,40); c.move_to(14,28); c.line_to(50,28); c.move_to(32,40); c.line_to(22,60); c.move_to(32,40); c.line_to(42,60); c.stroke(); return done(s,2,45)
def icsave(load=False):
    s,c=canvas(64,64); rr(c,6,6,52,52,4); lg(c,6,6,58,58,[(0,(90,120,190)),(1,(30,44,90))]); c.fill_preserve(); out(c,2); c.rectangle(18,6,28,18); c.set_source_rgb(.8,.82,.86); c.fill(); c.rectangle(36,9,6,12); c.set_source_rgb(.15,.2,.35); c.fill(); c.rectangle(14,32,36,26); c.set_source_rgb(.93,.93,.9); c.fill()
    c.set_source_rgb(.1,.6,.2) if load else c.set_source_rgb(.8,.12,.1); poly(c,[(32,34),(42,45),(22,45)] if load else [(32,56),(42,45),(22,45)]); c.fill(); c.rectangle(28.5,44 if load else 36,7,11); c.fill(); return done(s,2,46)

def peeler():
    s,c=canvas(136,40)
    rr(c,58,12,74,16,7); lg(c,0,12,0,28,[(0,(74,74,80)),(.5,(44,44,48)),(1,(18,18,20))]); c.fill_preserve(); out(c,1.3); c.rectangle(52,15,10,10); lg(c,0,15,0,25,STEEL); c.fill_preserve(); out(c)
    c.move_to(54,20); c.curve_to(34,2,14,2,5,10); c.curve_to(16,12,22,20,20,36); c.curve_to(36,36,48,28,54,20); c.close_path(); lg(c,0,2,0,36,STEEL); c.fill_preserve(); out(c); return done(s,4,50,6)
# hair: same frame as the head sprite (75x103 px at 375 per unit), 15 px wider on the sides, 14 above, 27 below
def hairbase(): s,c=canvas(105,144); c.translate(15,14); return s,c
def strands(c,n,seed,x0,x1,y0,y1,col):
    r=np.random.RandomState(seed); c.set_line_width(1)
    for i in range(n): x=x0+(x1-x0)*r.rand(); y=y0+(y1-y0)*r.rand()*.5; c.move_to(x,y); c.curve_to(x+r.rand()*8-4,y+12,x+r.rand()*10-5,y+20,x+r.rand()*10-5,y+18+r.rand()*16); c.set_source_rgba(*col,.35); c.stroke()
def hair_short():
    s,c=hairbase(); c.move_to(1,48); c.curve_to(-8,10,18,-8,38,-8); c.curve_to(62,-8,82,12,74,48); c.curve_to(72,40,70,34,68,30); c.curve_to(58,34,50,24,44,22); c.curve_to(34,32,18,28,8,30); c.curve_to(5,36,4,42,1,48); c.close_path()
    lg(c,0,-8,0,48,[(0,(120,74,38)),(.5,(84,48,22)),(1,(44,24,10))]); c.fill_preserve(); out(c,1.2); c.save(); c.clip() ; c.restore(); strands(c,26,3,8,68,-6,24,(.75,.5,.28)); return done(s,5,51,8)
def hair_longb():
    s,c=hairbase(); c.move_to(37,-10); c.curve_to(92,-10,92,40,84,78); c.curve_to(82,104,88,118,80,126); c.curve_to(60,132,14,132,-6,126); c.curve_to(-13,118,-8,104,-10,78); c.curve_to(-18,40,-18,-10,37,-10); c.close_path(); lg(c,0,-10,0,128,[(0,(112,56,24)),(.6,(76,34,14)),(1,(40,18,8))]); c.fill_preserve(); out(c,1.4); strands(c,60,4,-6,82,0,200,(.7,.4,.2)); return done(s,5,52,8)
def hair_longf():
    s,c=hairbase(); c.move_to(-6,64); c.curve_to(-16,10,10,-11,38,-11); c.curve_to(68,-11,92,12,82,64); c.curve_to(78,60,74,52,72,42); c.curve_to(64,30,54,20,46,8); c.curve_to(38,24,16,32,6,42); c.curve_to(4,52,0,60,-6,64); c.close_path(); lg(c,0,-11,0,64,[(0,(150,82,40)),(.5,(108,54,24)),(1,(66,30,12))]); c.fill_preserve(); out(c,1.2); strands(c,30,5,4,74,-6,30,(.85,.55,.3)); return done(s,5,53,8)
def hair_punk():
    s,c=hairbase(); p=[(22,18)]
    for i in range(7): x=16+i*7.2; p+=[(x,4),(x+2.5,-13+abs(i-3)*2.2),(x+7,4)]
    p+=[(56,18),(50,24),(38,26),(27,24)]; poly(c,p); lg(c,16,0,66,0,[(0,(40,220,120)),(.5,(30,170,90)),(1,(14,90,50))]); c.fill_preserve(); out(c,1.3); return done(s,6,54,8)
# name: (image, world width in units, pivot x, pivot y from bottom)
ART={'Hammer':(hammer,.50,.18,.04),'Torch':(torch,.42,.09,.83),'Acid':(acid,.15,.5,.98),'Grenade':(grenade,.13,.48,.42),'Crossbow':(crossbow,.52,.02,.5),'Bolt':(bolt,.20,.03,.5),'Paddle':(paddle,.26,.5,.03),'Bandage':(bandage,.24,.95,.08),'Needle':(needle,.30,.02,.3),
 'Flame':(flame,.11,.5,.08),'PFace':(icface,.2,.5,.5),'PShirt':(icshirt,.2,.5,.5),'PRoom':(icroom,.2,.5,.5),'PCam':(iccam,.2,.5,.5),'PHead':(ichead,.2,.5,.5),
 'Wrench':(wrench,.48,.14,.5),'Crowbar':(crowbar,.56,.07,.12),'HandSaw':(handsaw,.58,.36,.18),'Fork':(fork,.34,.02,.5),'Spoon':(spoon,.34,.16,.5),'Feather':(feather,.36,.05,.4),'TKnife':(tknife,.26,.02,.5),'Hose':(hose,.34,.05,.64),
 'RCBomb':(rcbomb,.19,.5,.4),'RPG':(rpg,.72,.02,.58),'Rocket':(rocket,.24,.05,.5),'TrapOpen':(lambda:trap(True),.34,.5,.22),'TrapShut':(lambda:trap(False),.30,.5,.3),'Orb':(orb,.17,.5,.5),'StencilIc':(stencil,.2,.5,.5),'Trash':(trash,.2,.5,.5),
 'Guts':(guts,.26,.5,.5),'Liver':(liver,.17,.5,.5),'Stomach':(stomach,.13,.5,.5),'Lung':(lung,.11,.5,.5),'Kidney':(kidney,.065,.5,.5),'Eye':(eye,.055,.4,.5),'Flap':(flap,.11,.5,.5),
 'Peeler':(peeler,.34,.06,.5),'HairS':(hair_short,105/375,.5153,.3222),'HairLB':(hair_longb,105/375,.5153,.3222),'HairLF':(hair_longf,105/375,.5153,.3222),'HairP':(hair_punk,105/375,.5153,.3222),
 'PHair':(ichair,.2,.5,.5),'PSkin':(icskin,.2,.5,.5),'PPose':(icpose,.2,.5,.5),'PSave':(icsave,.2,.5,.5),'PLoad':(lambda:icsave(True),.2,.5,.5)}
def sprites():
    r={}
    for n,(f,ww,px,py) in ART.items(): im=f(); r[n]=dict(name=n,im=im,w=float(im.size[0]),h=float(im.size[1]),ppu=im.size[0]/ww,px=px,py=py,ox=0,oy=0)
    return r
if __name__=='__main__':
    S=Image.new('RGB',(1300,900),(70,66,72)); x=y=8; mh=0
    for n,s in sprites().items():
        im=s['im']
        if x+im.size[0]>1290: x=8; y+=mh+10; mh=0
        S.paste(im,(x,y),im); x+=im.size[0]+12; mh=max(mh,im.size[1])
    S.save('/tmp/newart.png')
