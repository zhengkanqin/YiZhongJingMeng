"""First-person snack props in centimetres. +X forward, -X the printed front."""
from math import sin,cos,pi,tau
import random
import numpy as np
from PropSurface import cord,strip,sweep
from SnackArt import uv


def shaders():
    # Atlas rows separate the enamel, matte paper and crinkled laminate.
    return {
        'SnackLabel':(0,'return Grain.rgb*Paint.rgb;',
            'return Coord.y<.5?.22:(Coord.x>.5?.13:.013);',
            'return Coord.y<.5?.267:(Coord.x>.5?.32:.62);',
            'return Grain.rgb*Paint.rgb*.084;',None),
        'SnackFood':(0,'return Paint.rgb;',None,'return .45;','return Paint.rgb*.068;',None),
        'Dew':(0,'return Paint.rgb*.59;','return .16;','return .088;',
            '''float rim=pow(1.-saturate(abs(dot(normalize(VNDir),normalize(EyeDir)))),3.);
               return float3(.29,.36,.45)*rim;''',None)
    }


def wrap(g,rows,panel,back=False):
    # The can uses a complete wrap. The cup has separate front and back plates.
    a=np.linspace(-pi,pi,81)
    if panel>=4:a=a[::2]*.5+(pi if back else 0)
    points=[[(-r*cos(t),r*sin(t),z) for t in a] for z,r in rows]
    tex=[uv(panel,x,(rows[-1][0]-z)/(rows[-1][0]-rows[0][0]))
         for z,r in rows for x in np.linspace(0,1,len(a))]
    strip(g,'SnackLabel',1.,points,g.X if back else -g.X,uv=tex)


def can(g,idx,name):
    g.start(name)
    steel='SilkSteel'
    axis=g.rot(g.Y,90)
    silver='ccd0ce'
    wrap(g,[(-5.78,2.82),(-5.66,3.02),(-5.44,3.22),(-5.2,3.294),(-4.78,3.306),
            (-2.5,3.306),(0,3.306),(2.5,3.306),(4.34,3.306),(4.62,3.29),
            (4.85,3.223),(5.05,3.102),(5.39,2.85),(5.61,2.735),(5.78,2.72)],idx)
    # Rolled double seam, recessed well and the concentric beads under the heel.
    for z,r,w,col in ((-5.7,2.8,.11,'9eaaa9'),(-5.91,2.65,.157,silver),(-5.84,2.37,.12,'8e9899'),
                      (5.8,2.712,.101,'b0b9bf'),(5.98,2.724,.115,'f2f4ef'),(5.79,2.48,.064,'667276'),
                      (5.74,2.302,.085,silver),(5.779,2.092,.023,'666f71')):
        g.ring((0,0,z),r,w,col,steel,axis,72,8)
    g.tube((0,0,-5.81),(0,0,-5.63),2.89,'9ca6ab',steel,72,lip=.086)
    g.tube((0,0,5.57),(0,0,5.758),2.722,silver,steel,72,lip=.045)
    # The drinking aperture faces the lip. Bevel the stamped pull tab around a real hole.
    g.oval((-1.216,0,5.758),(.847,1.019,.036),'656967',steel,40,6)
    g.oval((-1.216,0,5.785),(.779,.945,.033),'1f100b','SnackFood',40,6)
    tab=('dfdedb','c11b18','c9d7ea','1d5bb7')[idx]
    rows=[]
    for x,y,z in ((.47,.359,5.874),(.453,.345,5.923),(.501,.39,5.969),(.729,.596,5.969),
                  (.759,.624,5.929),(.739,.609,5.882),(.47,.359,5.874)):
        rows.append([(.938+x*cos(t),y*sin(t),z+.105*cos(t)) for t in np.arange(40)*tau/40])
    strip(g,steel,tab,rows,g.Z,loop=True)
    g.oval((.076,0,5.86),(.553,.545,.078),tab,steel,32,8)
    g.tube((0,0,5.742),(0,0,5.97),.217,'a7acad',steel,28,lip=.056)
    g.tube((0,0,5.951),(0,0,5.99),.156,'e8e8e6',steel,24)
    for s in (-1,1):
        g.oval((.257,s*1.378,5.76),(.61,.123,.046),'afb4b3',steel,16,6)
    # Tiny lens-like drops. Keep the front typography clear.
    rnd=random.Random(312+idx)
    for j in range(103):
        a=rnd.uniform(-2.23,1.63)
        z=rnd.uniform(-4.9,4.41)
        if abs(a)<.99 and -3.6<z<4.2:continue
        r=.035+.107*rnd.random()**3
        p=(-3.292*cos(a),3.292*sin(a),z)
        g.oval(p,(r*.73,r,r*rnd.uniform(1.,1.57)),'9aaaba','Dew',8,5,g.rot(g.Z,-a*180/pi))


def noodles(g):
    g.start('Noodles')
    rnd=random.Random(743)
    rows=[(z,4.53+(z+5.38)*.167) for z in np.linspace(-5.38,5.47,13)]
    wrap(g,rows,4)
    wrap(g,rows,5,True)
    for h,r,w in ((5.32,6.32,.12),(5.51,6.32,.176),(-5.38,4.54,.112)):
        g.ring((0,0,h),r,w,'fff6db','Paper',g.rot(g.Y,90),80,9)
    g.tube((0,0,-5.34),(0,0,-5.19),4.53,'e1c49a','Paper',64)
    inside=[[(r*cos(t),r*sin(t),z) for t in np.arange(80)*tau/80]
            for r,z in ((5.891,3.7),(6.04,4.85),(6.19,5.51))]
    strip(g,'Paper','fff4d8',inside,g.X,True)
    g.tube((0,0,3.79),(0,0,4.09),5.95,'964317','SnackFood',64)
    # Winding strands under the criss-crossed matchsticks of sautéed potato.
    for i in range(28):
        a=rnd.uniform(0,tau)
        r=rnd.uniform(1.8,5.12)
        p=[]
        for t in np.linspace(0,3.6,18):
            d=r+.55*sin(4*t+i)+.18*cos(7*t)
            p.append((d*cos(a+t),d*sin(a+t),4.48-.06*r+.16*sin(t*6+a)))
        cord(g,p,rnd.uniform(.117,.164),rnd.choice(('edb14c','ffca69','ed9743')),'SnackFood',7,2)
    for i in range(43):
        a=rnd.uniform(0,tau)
        p=np.array((rnd.uniform(-3.,3.),rnd.uniform(-2.9,2.9),4.85+.18*sin(i)))
        l=rnd.uniform(1.44,2.65)
        if np.linalg.norm(p[:2])+l>5.48:l=5.48-np.linalg.norm(p[:2])
        path=[(*(p+g.vec((t*l*cos(a),t*l*sin(a),-.25*t*t+.094*sin(5*t+i)))),.11,.094)
              for t in np.linspace(-1,1,6)]
        sweep(g,path,rnd.choice(('ffc965','ffe99c','ffdb80','ffeba9')),'SnackFood',8,2,exponent=.44)
    for i in range(39):
        a=rnd.uniform(0,tau)
        r=rnd.uniform(.5,4.87)
        p=(r*cos(a),r*sin(a),5.04-.013*r*r)
        if i%3==0:
            g.ring(p,.174,.069,'729a2b','SnackFood',g.angle(a*59,71+18*sin(i)),12,5)
        else:
            g.box(p,(.38,.21,.129),rnd.choice(('7bb345','c73210','458632','eb5728')),'SnackFood',.049,g.angle(a*60,12,19))
    g.start('NoodleBite')
    for j in range(6):
        p=[]
        for t in np.linspace(0,1,22):
            p.append((.164*j-.4+.173*sin(14*t+j),.52*cos(pi*t)+.21*cos(t*17+j),.37-(3.1+.14*j)*(2*t-1)**2))
        cord(g,p,.125,'ffcf65' if j%2 else 'e8993a','SnackFood',8,2)
    for j in (-1,1):
        g.box((.22*j,.12,-.56),(.21,.2,2.65),'ffe695','SnackFood',.046,g.angle(27,22*j,15*j))
    g.box((-.52,-.16,-.16),(.17,.49,.207),'628e31','SnackFood',.055,g.angle(-45,13,18))


def crisp(g,p,rot,seed):
    # A thin cooked saddle. Scorched speckles are baked into both surfaces.
    u,v=np.meshgrid(np.linspace(-1,1,19),np.linspace(-1,1,17))
    x=u*np.sqrt(1.-v*v*.5)*1.94
    y=v*np.sqrt(1.-u*u*.5)*2.37
    z=.143*x*x-.107*y*y+.06*np.sin(6*x+3*y+seed)
    rng=np.random.default_rng(13225+seed)
    tone=1.-.30*np.maximum(abs(u),abs(v))**6+rng.uniform(-.09,.1,u.shape)
    tone[rng.random(u.shape)<.038]*=.49
    tone=tone[:,:,None]*g.rgb('ffdb6a')
    top=np.stack([x,y,z],axis=2)@rot.T+p
    base=top-.088*rot[:,2]
    strip(g,'SnackFood',tone,top,rot[:,2])
    strip(g,'SnackFood',tone*.84,base,-rot[:,2])
    for a,b in ((top,base),(top.transpose(1,0,2),base.transpose(1,0,2))):
        for k in (0,-1):
            strip(g,'SnackFood','dc8e28',[a[k],b[k]],a[k,len(a[k])//2]-p)


def chips(g):
    g.start('Chips')
    rnd=random.Random(241)
    for s in (-1,1):
        rows=[]
        tex=[]
        for z in np.linspace(-8,7.67,51):
            row=[]
            for t in np.linspace(-1,1,69):
                # Pinched side seams, a folded gusset and an uneven torn edge.
                pinch=min(1.,(z+8)/2.3)
                edge=abs(t)**5
                fold=.17*sin(25*t+.34*z)+.068*sin(56*t-.16*z)
                d=3.62+.44*cos(z*.38)+fold*(.5+edge)+.27*sin(z+6*t)*edge
                x=s*(.026+pinch*(1.-t*t)**.47*d)
                y=t*(7.13-.46*cos(z*.34))+.058*sin(1.38*z)
                h=z+max(0,z-6.67)*(.34*sin(7*t+s)+.24*sin(15*t)+.108*cos(107*t))+.16*cos(t*7+z*.4)*pinch
                row.append((x,y,h))
                tex.append(uv(6 if s<0 else 7,.5-s*t*.5,(7.67-z)/15.67))
            rows.append(row)
        strip(g,'SnackLabel',1.,rows,s*g.X,uv=tex)
        liner=np.array(rows[-16:])-s*g.X*.056
        strip(g,'SilkSteel','d9d8cf',liner,-s*g.X)
        strip(g,'SilkSteel','fff6da',[rows[-1],liner[-1]],g.Z)
        for j in range(5):
            g.box((s*(.057+.154*j),0,-7.94+.108*j),(.076,14.74,.065),
                  'f4bc33','SnackFood',.019)
    for j in range(13):
        p=(rnd.uniform(-1.,1.),(j%6-2.5)*1.63,rnd.uniform(4.89,5.82))
        crisp(g,p,g.angle(rnd.uniform(-28,28),rnd.uniform(-33,33),rnd.uniform(-66,66)),j)
    g.start('ChipBite')
    crisp(g,(0,0,0),g.angle(-8,42,9),16)


def grips(g):
    from GloveRig import hand,finger
    # The second palm section of each hand is the sleeve pivot in DreamView.
    g.start('CanGlove')
    hand(g,[(-8.,5.8,-6.6,2.71,2.75),(-6.43,4.95,-5.31,3.21,3.06),
            (-4.56,4.2,-3.69,2.78,3.84),(-2.68,4.58,-2.48,2.32,4.06),
            (-.75,4.79,-1.87,1.54,3.97),(.89,4.34,-1.57,1.13,3.68),
            (1.74,3.95,-1.49,.91,3.01)],1)
    for i in range(4):
        z=1.21-1.71*i
        path=[(4.11*cos(a),4.11*sin(a),z-.26*sin(a)+.17*sin(2*a))
              for a in np.linspace(1.67,-.86+.145*i,8)]
        finger(g,path,.93-.047*i,(0,1,.24))
    finger(g,[(-6.08,3.91,-4.81),(-5.31,2.68,-4.18),(-4.57,1.23,-3.87),
              (-4.32,-.72,-3.85),(-3.39,-2.72,-3.16),(-2.16,-3.71,-2.63)],
           1.114,(-1,0,.72),True,'414c4c')

    for cup in (True,False):
        g.start('CupGlove' if cup else 'BagGlove')
        hand(g,[(-7.56,-8.29,-7.91,2.64,2.78),(-5.55,-7.35,-6.33,3.22,3.12),
                (-3.44,-6.82,-4.85,2.36,3.67),(-1.63,-6.87,-3.58,1.83,3.83),
                (.24,-6.79,-2.87,1.44,3.75),(1.71,-6.47,-2.61,1.27,3.45),
                (2.89,-5.99,-2.52,.97,2.87)],-1)
        for i in range(4):
            z=.04-1.69*i
            if cup:
                r=6.39-.247*i
                path=[(r*cos(a),r*sin(a),z+.27*sin(a*2))
                      for a in np.linspace(-1.36,.226-.09*i,8)]
            else:
                path=[(.84,-6.72,z-.4),(2.73,-6.13,z-.24),(3.87,-4.64,z),
                      (4.61,-2.76,z-.12),(4.84,-.63-.31*i,z-.45)]
            finger(g,path,.941-.045*i,(0,-1,.21))
        x=-5.42 if cup else -3.89
        finger(g,[(-6.03,-6.26,-5.17),(-5.76,-5.51,-3.08),(x-.32,-4.64,-1.42),
                  (x,-4.1,.03),(x-.32,-3.38,1.33)],1.136,(-1,-.41,.27),True,'414c4c')

    # Independent right hands. Local origin is the food contact point so the
    # utensil and morsel follow the same trajectory even when the wrist rolls.
    g.start('ChopstickGlove')
    hand(g,[(-9.4,18.65,-2.82,2.62,2.55),(-7.67,17.34,-1.82,3.35,3.18),
            (-5.44,16.51,-.57,2.93,3.82),(-3.61,15.23,.42,2.31,3.89),
            (-2.3,13.79,.85,1.96,3.66),(-1.43,12.47,.92,1.49,3.12),
            (-1.16,11.41,.94,1.1,2.81)],1)
    for i in range(4):
        z=3.27-1.56*i
        finger(g,[(-2.1,14.02,z-.35),(-.81,12.31,z),(-.46,10.32,z+.67),
                  (-1.29,8.96+i*.38,z+.51),(-2.64,8.59+i*.56,z-.12),
                  (-3.53,9.2+i*.57,z-.65)],.872-.034*i,(.53,.79,.34))
    finger(g,[(-6.1,15.9,-.44),(-6.37,14.71,1.28),(-5.83,12.93,2.26),
              (-4.92,11.21,2.74),(-4.51,9.57,2.81)],1.046,(-1.,.1,.61),True)
    for i in (-1,1):
        start=g.vec((.28*i,-.82,.083*i-.077))
        end=g.vec((-6.78+i*.39,19.03,5.06+i*1.56))
        g.tube(start,end,.146,'e0b573','Bamboo',12,r2=.277,lip=.026)
        axis=g.norm(start-end)
        for d in (.61,.93,1.1):
            g.tube(end+d*axis,end+(d+.097)*axis,.284,'8b331c','SnackFood',12)

    g.start('PinchGlove')
    hand(g,[(-7.47,14.39,-4.08,2.71,2.69),(-5.61,13.14,-2.91,3.08,3.22),
            (-3.37,11.76,-1.49,2.91,3.93),(-1.48,10.33,-.86,2.37,3.96),
            (-.27,8.42,-.36,1.98,3.65),(.26,7.57,-.29,1.27,3.13),
            (.35,6.79,-.34,1.04,2.62)],1)
    finger(g,[(-1.07,9.31,2.08),(.42,7.25,2.61),(1.15,5.15,2.77),
              (1.2,3.33,1.75),(.77,1.78,.53)],.912,(0,0,1))
    for i in range(3):
        z=.75-1.61*i
        finger(g,[(-.37,8.79,z-.37),(.86,6.97,z),(.98,5.33+i*.39,z+.04),
                  (.07,4.16+i*.39,z-.45),(-1.43,4.71+i*.46,z-.61),
                  (-1.79,5.67+i*.44,z-.63)],.879-i*.061,(1,0,.24))
    finger(g,[(-4.71,10.33,-2.34),(-4.56,7.91,-1.87),(-3.32,5.87,-1.32),
              (-2.72,3.49,-1.04),(-1.22,1.92,-.86)],1.119,(-1.,.5,-.42),True)


def build(g):
    for idx,name in enumerate(('Coke','CokeZero','Pepsi','PepsiZero')):
        can(g,idx,name)
    noodles(g)
    chips(g)
    grips(g)
