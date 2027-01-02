"""A set of original bindings for the night archive. Units are centimetres.
The covers share an atlas. Every leaf is sewn to the spine in its own local
frame, so the two sets can fold through one another during the attack."""
from math import cos, sin, pi, tau, sqrt
import random
import numpy as np

def print_atlas():
    from PIL import Image, ImageDraw, ImageFont
    rnd=random.Random(13079)
    atlas=Image.new("RGB",(2048,2048))
    ivory="#f6daa0"
    for i,(subject,colour) in enumerate(zip(
            ("语文","数学","英语","物理","化学","生物","历史","地理","政治"),
            ("942a2c","115684","614484","175f70","77712b","1a634c","924a21","2d538f","813456"))):
        page=Image.new("RGB",(512,512),"#"+colour)
        d=ImageDraw.Draw(page,'RGBA')
        def text(x,y,s,t,c=ivory,face="simkai.ttf"):
            d.text((x,y),t,c,anchor="mm",font=ImageFont.truetype(face,s))
        def line(p,w=2,c=ivory):
            d.line(p,c,width=w,joint='curve')
        def circ(x,y,r,c=ivory,w=2):
            d.ellipse((x-r,y-r*.73,x+r,y+r*.73),outline=c,width=w)
        # An embossed frame and a different scientific plate behind each eye.
        for n in (11,17,27):
            d.rounded_rectangle((n,n,511-n,511-n),12,outline=ivory,width=2 if n==17 else 1)
        for j in range(4):
            x,y,a,b=(39 if j&1 else 473),(39 if j&2 else 473),(1 if j&1 else -1),(1 if j&2 else -1)
            for k in (0,7,15):
                line([(x+a*k,y+b*39),(x+a*k,y+b*k),(x+a*56,y+b*k)],1)
            circ(x+31*a,y+25*b,6)
        for r in (104,110,126,178):
            circ(256,295,r,'#e4c79281')
        for j in range(96):
            t=tau*j/96
            line([(256+q*cos(t),295+.73*q*sin(t)) for q in (130,150 if j%6==0 else 139)],2,'#f9cd875d')
        ink='#f6d69fb2'
        if i==0:
            for j in range(5):
                line([(45+k,390+8*j-abs(50*sin(.029*k+j*.53))-30*cos(k*.037)) for k in range(420)],2,ink)
            for k in range(16):
                x,y=rnd.randint(50,458),rnd.randint(185,239)
                line([(x-7,y-3),(x,y),(x+6,y-4)],2,ink)
        elif i==1:
            for j in range(3):
                line([(256+190*cos(t),295+145*sin(t)) for t in (j*.43+pi*.5+tau*k/3 for k in range(4))],3,ink)
        elif i==2:
            for n,k in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
                t=tau*n/26
                text(256+180*sin(t),295-126*cos(t),21,k,ink,"times.ttf")
        elif i==3:
            for j in range(3):
                a=pi*j/3
                line([(256+202*cos(t)*cos(a)-67*sin(t)*sin(a),295+.72*(202*cos(t)*sin(a)+67*sin(t)*cos(a))) for t in np.linspace(0,tau,101)],3,ink)
        elif i==4:
            for x in range(-2,3):
                for y in (-1,0,1):
                    line([(256+75*x+50*cos(t),285+64*y+32*(x%2)+36*sin(t)) for t in (k*pi/3 for k in range(7))],2,ink)
        elif i==5:
            for x in (-1,1):
                for j in range(13):
                    a=402-j*16
                    line([(256+116*x,a+15),(256+(148+29*sin(j*.26))*x,a-3),(256+(161+27*sin(j*.26))*x,a-16),(256+116*x,a+15)],2,ink)
        elif i==6:
            for x in (-1,1):
                for j in range(6):
                    y=175+39*j
                    line([(256+x*(195-5*j),y),(256+x*(126-6*j),y+8),(256+x*(126-6*j),y+27),(256+x*(190-5*j),y+22)],3,ink)
        elif i==7:
            for j in range(-4,5):
                for v in (True,False):
                    line([(256+185*cos(t)*(j/5 if v else 1),295+135*sin(t)*(1 if v else j/5)) for t in np.linspace(0,tau,91)],2,ink)
        else:
            for x in (-1,1):
                a=256+150*x
                line([(256,233),(a,212),(a+50,341),(a-50,341),(a,212)],3,ink)
                line([(a-50,341),(a,363),(a+50,341)],4,ink)
        text(256,58,22,"普 通 高 中 教 科 书")
        text(258,125,91,subject,"#20151c")
        text(256,121,91,subject,"#fff2ca")
        text(256,457,21,"一 中 藏 书     ·     第 "+'一二三四五六七八九'[i]+" 卷")
        for _ in range(2100):
            x=rnd.randrange(512);y=rnd.randrange(512)
            if min(x,y,511-x,511-y)<rnd.randrange(90):
                line([(x,y),(x+rnd.randrange(6),y-rnd.randrange(5))],1,'#efc68f54')
        atlas.paste(page,((i%4)*512,(i//4)*512))
    for i in range(9,13):
        page=Image.new("RGB",(512,512),"#fff1d4")
        d=ImageDraw.Draw(page)
        for x in (24,34):
            d.rectangle((x,x,511-x,511-x),outline="#a67a50",width=2)
        for x in range(65,465,34):
            line([(x-9,56),(x-9,458)],1,"#d8b895")
            for y in range(62,rnd.randint(316,454),19):
                for k in range(3):
                    x0=x+rnd.randint(-3,14);y0=y+rnd.randint(0,12)
                    line([(x0,y0),(x+rnd.randrange(17),y+rnd.randrange(15))],2,"#4f382b")
        d.rectangle((383,387,466,469),fill="#aa301f")
        text(424,423,49,"藏","#f7d591")
        atlas.paste(page,((i%4)*512,(i//4)*512))
    rgb=np.array(atlas,dtype=np.float32)
    rng=np.random.default_rng(641)
    fine=rng.normal(size=rgb.shape[:2])
    rgb+=((fine*8+np.roll(fine,1,0)*4+np.roll(fine,1,1)*3)[:,:,None])
    bgra=np.full((2048,2048,4),255,dtype=np.uint8)
    bgra[:,:,:3]=np.clip(rgb[:,:,::-1],0,255).astype('uint8')
    return (bgra,)

def shaders():
    return {
        'BookPlate':(0,'return Grain.rgb*Paint.rgb;', 'return .16+.38*Grain.g;', 'return .57-.18*Grain.g;', 'return Grain.rgb*Paint.rgb*.32;',None),
        'BookBrass':(0,'return Paint.rgb*(.79+.16*sin(Coord.x*97.)+.05*cos(Coord.y*358.));','return .77;','return .34+.07*sin(Coord.x*29.);','return Paint.rgb*.17;',None),
        'BookThread':(0,'return Paint.rgb*DyeColor*(.85+.12*sin(Coord.y*137.));',None,'return .47;', 'return Paint.rgb*DyeColor*.34;',None),
        'BookLamp':(1,None,None,None,'return (DyeColor*Paint.rgb+.10*Paint.rgb*Paint.rgb)*PowerVal;',None),
        'BookGlass':(0,'return Paint.rgb;', 'return .24;', 'return .114;', 'return Paint.rgb*.084;',None),
        'BookDust':(5,None,None,None,'return DyeColor*PowerVal*Paint.rgb;', 'return pow(saturate(1.-length(Coord-.5)*2.),2.3);')
    }

def build(g):
    brass='BookBrass';tint='BookThread';hot='BookLamp';black='BookGlass'
    gold='d6a45a';light='ffda93';deep='3b1e18'
    def plate(k,uv):
        return [((k%4+.008+u*.984)*.25,(k//4+.008+v*.984)*.25) for u,v in uv]
    def print_face(k,x,y,w,h):
        v=[(x,y+w*u,h*z) for u,z in ((-.5,-.5),(.5,-.5),(.5,.5),(-.5,.5))]
        g.quad('BookPlate',1,v,-g.X,plate(k,[(0,1),(1,1),(1,0),(0,0)]))
    # Recessed signatures in a rounded spine. The page edges are brighter in front.
    g.start('Folio')
    for j in range(21):
        g.box((-2.1+.21*j,.06,0),(.208,21.42+.08*sin(5*j),30.75+.14*cos(3*j)),('bca075','e7c994','e2c992')[j%3],brass,.044)
    for s in (-1,1):
        g.box((s*2.55,0,0),(.69,22.76,32),'af9f8a',tint,.22)
    g.tube((0,-10.84,-15.96),(0,-10.84,15.96),2.89,'7a6257',tint,36)
    for z in (-15.35,-12.1,-8.8,8.8,12.1,15.35):
        g.tube((0,-10.84,z-.29),(0,-10.84,z+.29),3.063,gold,brass,32,lip=.10)
    for s in (-1,1):
        for j in (-1,1):
            g.box((0,10.81*s,15.47*j),(6.02,1.45,1.32),gold,brass,.21)
            for x in (-3.1,3.1):
                g.box((x,9.16*s,15.54*j),(.24,3.95,.54),light,brass,.10)
                g.box((x,10.81*s,14.11*j),(.24,.58,3.39),light,brass,.10)
                g.oval((x,10.81*s,15.36*j),(.34,.42,.42),light,brass)
    # Brass astrolabe and two cusped lids. The glass iris swivels separately.
    for r,t,c in ((5.94,.26,deep),(5.67,.18,gold),(4.51,.21,light)):
        g.ring((-3.17,0,-2.4),r,t,c,brass,n=64)
    for j in range(28):
        t=tau*j/28
        g.oval((-3.26,5.11*cos(t),-2.4+5.11*sin(t)),(.21,.19,.19),'ffe4a9',hot if j%7==0 else brass,10,6)
    g.oval((-3.52,0,-2.4),(1.1,4.63,3.04),'200f12',black,40,18)
    for s in (-1,1):
        pts=[(-4.02,y,-2.4+s*3.22*(1-abs(y/7.8)**1.5)) for y in np.linspace(-7.8,7.8,33)]
        g.wire(pts,.31,gold,brass,9)
        for j in range(4):
            a=4.05+j*.96
            g.tube((-3.72,a*s,-.31-.43*j),(-3.31,(a+1.65)*s,1.4-j*.36),.34,light,brass,9,.042)
    for i in range(9):
        g.start('Binding'+str(i))
        print_face(i,-2.944,.06,22.01,31.46)
        g.quad('BookPlate',.66,[(2.95,11,-15.7),(2.95,-11,-15.7),(2.95,-11,15.7),(2.95,11,15.7)],g.X,plate(i,[(0,1),(1,1),(1,0),(0,0)]))
    g.start('Iris')
    g.oval((0,0,0),(.88,2.71,2.71),'fff9d2',hot,48,22)
    for k in range(44):
        t=k*tau/44
        r=1.55+.51*sin(k*7)
        g.tube((-.88*sqrt(1-(r/2.71)**2),r*cos(t),r*sin(t)),(-.33,2.55*cos(t),2.55*sin(t)),.048,'924725',brass,6)
    g.oval((-.84,0,0),(.43,.74,2.36),'070409',black,32,14)
    g.oval((-1.18,-.6,1.41),(.23,.45,.46),'ffffff',hot)
    # Several offset, curling sheets fan out like primary feathers. Mirror the
    # strip winding explicitly so the writing reads correctly on both sides.
    for s in (-1,1):
        g.start('QuireL' if s<0 else 'QuireR')
        for j in range(6):
            v=[];uv=[];cl=[]
            for t in np.linspace(0,1,23):
                for u in np.linspace(0,1,9):
                    a=(1-u)*1.35
                    y=1+t*(28-j*2.65)+a*t*(1-t)*7
                    z=7-2.8*j+t*(18-j*4.78)-u*(8+4*t)+4*sin(t*pi+u*.5)+t**4*(5-4*u)
                    x=.73-j*.62+3.14*sin(t*pi*1.6)-.78*sin(pi*u)-t*t*3.35*u
                    v.append((x,y*s,z));uv.append((t if s>0 else 1-t,u))
                    cl.append(g.rgb('fff4d4')*(.24+.75*t**.63)*(.74+.25*u))
            idx=g.grid(9,23)
            g.surface('BookPlate',cl,v,idx if s<0 else idx[:,::-1],uv=plate(9+j%4,uv))
            g.wire(v[::9],.105,light,brass)
            g.wire(v[8::9],.077,gold,brass)
            if j%2==0:
                g.wire(v[1::9],.104,'cfbea0',hot)
                g.oval(v[-9],(.41,.38,.52),light,hot)
        # Gold quill roots.
        for j in range(4):
            p=(-2.9,0,5.9-j*2.6)
            q=(-2.83,s*(11-j*1.18),10-j*4.45)
            g.tube(p,q,.63,gold,brass,14,.053)
            g.oval(p,(.67,.75,.75),'fce2a8',brass)
    g.start('Bookmark')
    for j in (-1,1):
        v=[]
        for t in np.linspace(0,1,30):
            for u in (-1,1):
                v.append((2.4*sin(t*7)+u*t,j*(.7+4*t+2.1*sin(6*t))+1.1*u,-t*(22-j*u*2)))
        g.surface(tint,'ede3ca',v,g.grid(2,30))
        g.wire(v[::2],.084,gold,brass)
        g.wire(v[1::2],.074,light,brass)
    g.ring((0,0,-4),1.85,.31,gold,brass)
    g.oval((0,0,-4),(.86,1.16,1.6),light,hot)
    g.start('Flyleaf')
    p=[(sin(pi*t)*1.4+u*.58*t,2.46*u,6.4*(.5-t)) for t in np.linspace(0,1,11) for u in (-1,1)]
    g.surface('BookPlate','efe4ca',p,g.grid(2,11),uv=plate(12,[(u,t) for t in np.linspace(0,1,11) for u in (0,1)]))
    g.wire(p[::2],.101,'e4c4a1',hot)
    # Casting dial, concentric notches and rotating escapement. Its native
    # radius is 32 cm so the attack code can scale it to the exact hazard size.
    g.start('BookDial')
    for r,t in [(32,.086),(30.7,.16),(24,.069)]:
        g.ring((0,0,0),r,t,'ffe5bb',hot,n=144,s=5)
    for i in range(72):
        a=tau*i/72
        axis=g.Y*cos(a)+g.Z*sin(a)
        g.tube(axis*30.66,axis*(24 if i%9==0 else 27.1 if i%3==0 else 29.6),.11,light,hot,6)
        if i%9==0:
            g.ring(axis*26,1.98,.16,'fff3ce',hot)
            g.tube(axis*32,axis*36.7,.72,'fff6d0',hot,4,.04)
    g.start('Nib')
    for j in (-1,1):
        g.tube((0,0,0),(j*(9 if j<0 else 4),0,0),2.32,light,hot,5,.03)
    g.ring((0,0,0),3.17,.22,'fff1d0',hot)
    g.start('BookAura')
    g.quad('BookDust',1,[(0,-1,-1),(0,1,-1),(0,1,1),(0,-1,1)],-g.X)
    g.start('BookRay')
    g.tube((0,0,0),(1,0,0),.5,'fff6dd',hot,8,lip=0)
