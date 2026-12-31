"""Melee grips, brush-bound bamboo, a strung racket and a ridged straight sword.
All grips meet at the same palm centre. Local +Z runs along the tool.
"""
from math import sin,cos,sqrt,pi,tau
import random
import numpy as np
from PropSurface import cord,sweep,strip,ribbon
import GloveRig as rig

def grip(g):
    g.start('MeleeGlove')
    rig.hand(g,[(-8.31,4.84,-7.27,2.45,2.65),(-6.78,3.85,-5.98,3.06,3.05),
        (-4.85,3.19,-4.05,2.81,3.58),(-3.39,2.94,-2.2,2.27,4.14),
        (-1.64,2.85,-1.03,1.96,4.06),(.39,2.91,-.44,1.41,3.58),(1.11,2.93,-.48,.96,3.08)],1)
    for j in range(4):
        z=2.34-1.758*j
        r=.925-.042*j
        rig.finger(g,[(-1.644,2.98,z-1.64),(.667,2.82,z-.51),(1.94,1.61,z+.04),
            (2.39,-.29,z+.11),(1.379,-1.99,z-.075),(-.35,-2.29,z-.482),
            (-1.36+.225*j,-1.69,z-.813)],r,(0,1,.121))
    sweep(g,[(-6.22,3.09,-4.48,2.48,2.5),(-5.01,1.88,-2.58,2.23,2.3),
        (-3.96,.74,-.414,1.916,1.947),(-3.36,-.95,.895,1.24,1.416)],rig.BACK,'Glove',23)
    rig.finger(g,[(-5.02,1.156,-2.64),(-3.84,-.57,.123),(-2.775,-1.41,2.042),
        (-1.158,-2.433,2.623),(.61,-2.487,2.38),(1.239,-1.923,1.49)],1.07,(-.714,-.68,.4),True,'46504b')

def build(g):
    grip(g)
    rng=random.Random(1887)
    def pole(a,b,r,col,mat='Parker',r2=None,n=24):
        g.tube((0,0,a),(0,0,b),r,col,mat,n,r2=r2,lip=min(.04,r*.057))
    def wrap(a,b,r,turns,c,m='Cloth',width=.046,sign=1):
        t=np.linspace(0,1,turns*20+1)
        cord(g,[(r*cos(tau*k*turns),sign*r*sin(tau*k*turns),a+k*(b-a)) for k in t],width,c,m,6,1)
    g.start('Broom')
    pole(-24,45,1.27,'ab8048','Bamboo',1.064)
    for z in [-17,-4.3,8.6,21.7,36.3]:
        r=1.27-(z+24)*.003
        pole(z-.38,z+.33,r+.068,'856034','Bamboo',r+.096)
        pole(z,z+.135,r+.117,'59472c','Bamboo')
        pole(z+.16,z+.23,r+.122,'d6ae64','Bamboo')
    pole(-6.14,5.9,1.36,'55412b','Cloth')
    wrap(-6.14,5.93,1.354,15,'9e7741')
    for i in range(16):
        a=i*tau/16
        r=1.19
        cord(g,[(r*cos(a),r*sin(a),9.32),((r-.076)*cos(a+.077),(r-.076)*sin(a+.077),21.4)],
             .022,rng.choice(['88643f','ae884f','c39550']),'Bamboo',5,1)
    # Layered sorghum heads, grouped by sheaf; a red binding crosses both faces.
    for j in range(13):
        f=(j-6)/6
        end=75.5-4.7*f*f+rng.uniform(-1,1)
        y=12.54*f
        base=rng.choice(['88703d','ab8443','987742','ba9550'])
        sweep(g,[(0,f,40,.65,.76),(0,f*3.85,45,1.36,.86),
            (0,f*7.58,51,1.32,1.017),(.51,y*.82,62,1.45,1.13),
            (1.46,y,end,.68,.86)],base,'Bamboo',10,3)
        for i in range(14):
            d=rng.uniform(-1.04,1.04)
            x=rng.choice([-1,1])*rng.uniform(.85,1.91)
            tip=(x+1.76+rng.uniform(-.83,.29),y+d+rng.uniform(-.47,.47),end+rng.uniform(-1.4,2.16))
            cord(g,[(x*.44,f*2.25+d*.36,42),(x,f*6.43+d*.57,49.3),
                (x+.32,f*9.51+d,60),(x+1.01,y*.94+d,68),tip],
                rng.uniform(.055,.117),rng.choice(['d2b064','e5c778','c49348','aa7e42','846537']),'Bamboo',5,2)
    for z,r in [(40,2.1),(44,4.35),(49.5,7.94),(55,9.6)]:
        for i in range(4):
            a=np.linspace(0,tau,41)
            cord(g,[(2.025*cos(t),r*sin(t),z+i*.31+.07*sin(t*2)) for t in a],.204,
                '793b28' if i in (0,3) else 'b76a34','Cloth',6,1)
    for j in range(-4,5):
        cord(g,[(-1.96,j*1.69,49.8),(-2.091,(j+.46)*1.91,55.49),(-1.94,(j+1)*1.69,49.8)],.117,'79452d','Cloth',6,1)

    g.start('Racket')
    pole(-10.94,8.9,1.416,'1a2831','Grip')
    wrap(-10.78,8.77,1.403,16,'40515a','Grip',.064)
    pole(-11.42,-10.33,1.646,'17212a','Grip',1.469)
    pole(7.66,8.41,1.461,'ca914e','Parker')
    pole(8.43,11.58,1.421,'18484d','Oxide',.502)
    pole(11.42,34,.416,'253542','SilkSteel',.339)
    for z,l,c in [(11.25,2.7,'249998'),(14.06,.64,'e9d8ae'),(15,.29,'e49744'),(23,6.81,'1f646d'),(30,.84,'f1b051')]:
        pole(z,z+l,.433,c,'Oxide')
    # Carbon frame has a raised outside ridge, recessed grommets and two string planes.
    rx,rz,mid=10.46,13.65,46.84
    palette=['142735','207281','1a6174','1a2432','ca7441','f4dec1','194659','16333e']
    ts=np.linspace(0,tau,161)
    def outer(t,rad=0):
        return (rx+rad)*cos(t)*(1+.047*sin(t)),mid+(rz+rad)*sin(t)
    arc=[]
    for t in ts:
        y,z=outer(t)
        arc.append((0,y,z,.48+.087*cos(t*2),.65))
    sweep(g,arc,'112b3b','Parker',14,1,g.X)
    for k in range(32):
        a=k*tau/32
        col=palette[(k if k<8 or 16<=k<24 else -k-1)%8]
        span=[(0,*outer(t),.546+.076*cos(t*2),.673) for t in np.linspace(a+.002,a+tau/32,6)]
        sweep(g,span,col,'Oxide',16,1,g.X)
    for s in (-1,1):
        cord(g,[(s*.582,*outer(t,.238)) for t in ts],.054,'d7c39b','Parker',6,1)
        g.tube((0,0,31.87),(0,s*2.36,33.6),.466,'154752','Parker',14,r2=.686)
    for i in range(-10,11):
        y=i*.925;h=rz*sqrt(1-(y/rx)**2)
        g.tube((-.056,y,mid-h),(-.056,y,mid+h),.061,'f7e7c9','Cloth',6,lip=0)
        for s in (-1,1):
            g.tube((0,y,mid+(h-.78)*s),(0,y,mid+(h+.26)*s),.133,'212326','Grip',8)
    for i in range(-11,12):
        z=i*1.09;w=rx*sqrt(1-(z/rz)**2)*(1+.047*z/rz)
        g.tube((.056,-w,mid+z),(.056,w,mid+z),.062,'edc997' if i%6==0 else 'e9e8d7','Cloth',6,lip=0)
        for s in (-1,1):
            g.tube((0,s*(w-.75),mid+z),(0,s*(w+.17),mid+z),.134,'242a30','Grip',8)

    g.start('Sword')
    pole(-14.3,8.75,1.37,'19343a','Grip')
    for s in (1,-1):wrap(-13.31,7.86,1.38,7,'31504c','Cloth',.104,s)
    for z,h,r,c in [(-14,1.46,1.65,'a77737'),(-12.63,.25,1.58,'e0bd74'),(6.12,1.26,1.58,'a57231'),
        (7.19,.38,1.75,'dcb564'),(7.57,.82,1.82,'76512e'),(9,.68,1.67,'67422a')]:
        pole(z,z+h,r,c)
    g.oval((0,0,-15.54),(2.06,2.06,2.12),'ab8248','Parker',26,16)
    g.ring((0,0,-17.62),1.21,.196,'bd994b',n=27)
    for s in (-1,1):
        sweep(g,[(0,.01*s,8.4,1.61,1.12),(0,2*s,8.68,1.42,1.2),(0,4.31*s,8.22,.932,.81),
            (0,5.33*s,7.73,.76,.628),(0,6.38*s,7.84,.276,.34)],'c09855','Parker',20,4)
        cord(g,[(-1.59,.5*s,8.22),(-1.535,2.2*s,8.24),(-.956,4.02*s,7.91),(-.797,5.38*s,7.61)],.092,'573724','Oxide')
        g.oval((0,5.37*s,7.88),(.866,.986,.84),'ac7d3a','Parker')
    g.ring((-1.73,0,8.49),.941,.149,'e6c687',n=24)
    g.oval((-1.726,0,8.49),(.47,.86,.86),'28736b','SilkSteel')
    # Six ground facets converge at the tip. Independent normals keep the edge sharp.
    profile=[(9.23,1.94,.475),(11.37,1.94,.47),(15.8,1.83,.429),(48.4,1.503,.391),
             (67.,1.273,.32),(72.3,1.038,.26),(75.8,.623,.116),(79.42,.018,.015)]
    for s in (-1,1):
        for b in (-1,1):
            for u0,u1,h0,h1,col in [(0,.16,1,.73,'648494'),(.16,.734,.73,.425,'96b1b7'),(.734,1,.425,0,'e5e6d8')]:
                strip(g,'SilkSteel',col,[[(s*h*h0,b*w*u0,z),(s*h*h1,b*w*u1,z)] for z,w,h in profile],(s,0,0))
            cord(g,[(s*(.76*h+.021),b*w*.153,z) for z,w,h in profile[:-2]],.027,'375265','Oxide',6,1)
        for j in range(3):
            z=11.8+2.49*j
            for b in (-1,1):
                cord(g,[(s*.45,0,z-1),(s*.371,b*.63,z),(s*.45,0,z+1)],.078,'bb8d43','Parker')
        for j in range(5):
            cord(g,[(s*.08,.06*j,-17.4),(-.46,s*.732,-19.2),(-.86,s*.317,-21.9),
                (-.73+j*.171,s*(.37+j*.16),-28.43+rng.uniform(-1,.8))],.161,'812c20' if j%2 else 'ab3b21','Cloth')

