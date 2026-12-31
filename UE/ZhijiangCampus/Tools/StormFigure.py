"""Sculpt of the window visitor. All surfaces are authored geometry, including the face.
Her neutral eye line is Z=0 in the head piece. The portrait is a proportion reference
only: no photograph, pixels, alpha cards, or local files are required for export.
"""
import numpy as np
from math import pi, sin,cos,exp
import random
from PropSurface import sweep,cord,ribbon,strip,smooth_path

def portrait(g):
    g.start('WatcherHead')
    rng=random.Random(374)
    # Profile is chin, jaw line, cheek pads, zygoma, temples and crown. Front is -X.
    profile=np.array([
        (-13.26,.18,6.03,-5.51),(-12.94,2.63,7.84,-3.63),(-12.12,4.64,8.47,.35),
        (-10.47,6.77,8.86,4.24),(-8.3,8.21,8.98,6.57),(-5.14,9.11,9.28,8.75),
        (-2.46,9.27,9.4,9.76),(.37,9.01,9.36,10.09),(3.98,8.74,9.24,9.92),
        (6.57,8.11,8.61,9.24),(8.73,6.81,7.36,7.94),(10.69,4.31,4.66,5.4),
        (11.52,1.36,1.83,2.2),(11.67,.05,.08,.08)])
    # Depth relief is continuous around the face, including the nose, eyelids and mouth.
    def bell(x,c,w):return np.exp(-((x-c)/w)**2)
    def shape(y,z):
        a=np.abs(y)
        cheek=bell(a,5.02,2.91)*bell(z,-3.68,3.82)
        chin=bell(y,0,3.66)*bell(z,-11.35,1.54)
        orbit=bell(a,3.69,2.327)*bell(z,.02,1.19)
        brow=bell(a,3.88,2.61)*bell(z,1.56+.25*a/5,.791)
        nose=(1.19*bell(y,0,1.13)*bell(z,-1.48,3.89)
              +1.77*bell(y,0,1.294)*bell(z,-3.48,1.25)
              +.765*bell(a,1.227,.669)*bell(z,-3.968,.682))
        wing=bell(a,1.127,.516)*bell(z,-4.362,.192)
        crease=bell(a,2.79-(z+6.25)*.585,.51)*bell(z,-6.65,1.91)
        arc=-7.2-.035*y+.22*bell(y,0,1.89)-.11*bell(a,3.1,1.0)
        line=bell(z,arc,.108)*bell(y,0,3.04)
        lip=(.38*bell(z,arc+.296,.263)+.511*bell(z,arc-.366,.387))*bell(y,0,2.714)
        depth=cheek*.76+chin*.58-orbit*.83+brow*.46+nose-wing*.26-crease*.153+lip-line*.083
        val=(.55+.16*cheek+.13*brow+.086*nose-.53*orbit-.44*wing-.283*crease-.135*lip-.45*line
             -.26*bell(z,-9.34,.754)*bell(y,0,3.)-.13*bell(z,-12.,1.))
        return depth,np.maximum(.03,val)
    def frontal(y,z):
        w,f,b=(np.interp(z,profile[:,0],p) for p in profile.T[1:])
        return (b-f)*.5-(b+f)*.5*np.maximum(0,1-np.abs(y/w)**2.22)**.45-shape(y,z)[0]
    # Concentrate the topology on the front half. The back is a closed cranium.
    t=np.concatenate((np.linspace(-1.42,1.42,133),np.linspace(1.42,2*pi-1.42,29)[1:-1]))[None,:]
    z=np.linspace(-13.26,11.67,147)[:,None]
    w,f,b=(np.interp(z,profile[:,0],p) for p in profile.T[1:])
    y=w*np.sin(t)
    x=(b-f)*.5-(b+f)*.5*(np.maximum(0,1-np.abs(np.sin(t))**2.22)**.45)*np.sign(np.cos(t))
    depth,shade=shape(y,z)
    x-=depth*np.maximum(0,np.cos(t))**.4
    scale=.26+.74*np.clip(np.cos(t),0,1)
    points=np.stack([x,y,np.broadcast_to(z,y.shape)],axis=2)
    strip(g,'Umbra',(shade*scale)[:,:,None]*np.array([.78,.85,.92]),points,-g.X,True)
    g.face('Umbra',.041,points[0],-g.Z);g.face('Umbra',.026,points[-1],g.Z)
    def trace(y,z,k=.05):return (frontal(y,z)-k,y,z)
    for s in (-1,1):
        # Eyes and folds remain in occlusion, with just a cold, moving pinpoint on the lens.
        center=s*3.659
        g.oval((1.43,s*9.16,-2.71),(1.72,.887,3.18),.21,'Umbra',22,15,g.rot(g.Y,12))
        g.oval((.15,s*9.69,-2.533),(.795,.312,1.966),.051,'Umbra',16,11)
        arcs=[]
        for u in np.linspace(-1,1,23):
            yy=center+1.684*u
            arcs.append((yy,-.044+s*.101*u,.513*max(0,1-u*u)**.73))
        eye=[ [trace(v,h+f*r,.048+.199*r) for v,h,r in arcs] for f in np.linspace(-.71,1.,11)]
        strip(g,'Umbra',.021,eye,-g.X)
        for f,r,col in [(1.,.09,.027),(-.74,.049,.161),(1.63,.057,.186)]:
            cord(g,[trace(v,h+f*r,.047+.17*r) for v,h,r in arcs],r,col,'Umbra',6,1)
        sweep(g,[(*trace(s*y,z),h,h*.86) for y,z,h in [(1.52,1.62,.052),(2.55,2.135,.182),(4.37,2.39,.221),(5.89,2.32,.131),(6.84,2.05,.012)]],.022,'WetHair',8)
        g.oval((frontal(s*1.127,-4.396)-.073,s*1.127,-4.396),(.184,.371,.158),.008,'Umbra',16,9,g.rot(g.X,14*s))
    cord(g,[trace(y,-7.2-.035*y+.22*bell(y,0,1.89)-.11*bell(abs(y),3.1,1.0),.089)
            for y in np.linspace(-3.45,3.45,39)],.069,.027,'Umbra',7,1)
    # Low rectangular oxblood frames with separately bevelled rims, temple hinges, curved lenses.
    for s in (-1,1):
        def lens(theta,r):
            a,b=cos(theta),sin(theta)
            yy=s*(3.81+r*3.554*np.sign(a)*abs(a)**.695)
            z=.26+.073*abs(yy)-.57+r*1.861*np.sign(b)*abs(b)**.764
            return np.array([-10.619+.0387*yy**2+.223*r*r+.071*z,yy,z])
        steps=64
        rim=[lens(2*pi*i/steps,1.) for i in range(steps+1)]
        sweep(g,[(*p,.114+.049*max(0,p[2]),.125+.031*max(0,p[2])) for p in rim],'943835','Spectacles',10,1)
        for j in (0,1):
            c=12+j*12
            cord(g,[p-g.X*.161 for p in rim[c-4:c+4]],.039,.613,'Spectacles',7,1)
        grid=np.array([[lens(t,r) for t in np.linspace(0,2*pi,65)[:-1]] for r in np.linspace(.0001,1,10)])
        strip(g,'GlassLens',(.64,.77,.87),grid,-g.X,True)
        g.oval((-10.732,s*3.55,-.19),(.063,.126,.097),.413,'Spectacles',15,9)
        p=rim[0]
        cord(g,[p,(-8.07,8.39*s,.91),(-4.302,9.118*s,.53),(.67,9.326*s,.25),(2.58,9.39*s,-1.45)],.143,'592628','Spectacles',9)
        g.box((-8.078,7.599*s,.617),(.361,.857,.574),'723735','Spectacles',.08)
        g.oval((-8.281,7.67*s,.65),(.08,.123,.095),.84,'Spectacles',13,8)
    cord(g,[(-10.493,-.887,1.15),(-10.684,0,1.02),(-10.493,.887,1.15)],.175,'68252d','Spectacles',10)
    # The distinctive off-centre part, full crown and long stepped side locks.
    cap=[]
    for v in np.linspace(0,1,51):
        row=[]
        for t0 in np.linspace(-pi,pi,88,endpoint=False):
            # The crown sits left of the glasses bridge, sweeping across the temples.
            edge=abs(t0+.145)
            stop=.816+.325*(1.-cos(t0))+.608*min(1.85,edge**2.155)+.114*(t0<0)*min(edge,1.)
            stop+=.013*sin(9*t0)-.007*sin(17*t0)
            a=.001+v*min(2.85,stop)
            row.append((-11.921*sin(a)*cos(t0)+.348,
                        10.991*sin(a)*sin(t0)-.81*(1-v),13.23*cos(a)-.166+.286*sin(1.5*t0)*sin(a)))
        cap.append(row)
    strip(g,'WetHair',.083,cap,-g.X,True)
    # Fine break-up along the hairline. Vary the crown arcs and lock lengths so
    # the silhouette stays legible through rain at small pixel sizes.
    for s in (-1,1):
        for j in range(18):
            k=j/17
            u=rng.uniform(-.273,.331)
            width=rng.uniform(.037,.137) if j<8 else rng.uniform(.146,.362)
            points=[
                (-8.611+4.283*k,-1.717+.441*k,9.51+2.693*k,width*.37,width*.61),
                (-8.969+3.677*k,s*(2.58+u)-1.157,9.032+2.789*k,width*1.41,width),
                (-8.025+2.453*k,s*(6.077+u)-.738,7.347+3.24*k,width*1.33,width*.91),
                (-6.767+2.343*k,s*(8.438+u),3.57+3.171*k,width*1.6,width),
                (-5.64+2.479*k,s*(9.875+u),.635+k*1.009,width*1.24,width*.821),
                (-6.157+2.971*k,s*(10.354+u),-5.602-4.62*k,width*.886,width*.729),
                (-7.559+3.342*k,s*(10.467+rng.uniform(-.17,.75)),-13.84-rng.uniform(.5,9.047),.008,.005)]
            sweep(g,points,rng.uniform(.074,.212),'WetHair',7,4,g.Y)
    for i in range(7):
        off=(i-3.)*.086
        cord(g,[(-8.96,-1.51+off,9.53),(-9.91,-3.46+off,8.53),
            (-9.933,-4.562+off,7.38),(-9.54,-5.42+off,5.576+i*.167)],
            .034 if i%2 else .064,.103,'WetHair',5)
    for s in [-1,1]:
        sweep(g,[(1.41,s*4.82,10.41,2.58,1.44),(.33,s*8.93,5.29,4.64,2.007),
            (1.94,10.37*s,-2.,5.67,1.791),(2.1,10.96*s,-9.37,6.67,1.79),
            (1.88,s*11.991,-15.47,6.91,1.799),(-1.72,s*(14.58-.91*s),-21.87-s*1.588,6.49,1.07),
            (-3.55,s*15.17,-24.72,1.981,.057)],.062,'WetHair',23,4,g.Y,.91,wrinkle=.045)
        for j in range(28):
            f=j/27
            # Vary each lock along the curve rather than a repeated straight fringe.
            d=rng.uniform(-.62,.61)
            thick=rng.uniform(.327,.741) if j%3 else rng.uniform(.081,.213)
            length=-18.8-6.6*sin(2.13+f*2.95)-rng.uniform(0,3.44)
            data=[(-8.76+f*16.4,-1.83+f*1.37,7.96+5.15*sin(.344+2.444*f),.416,.132),
                (-8.48+f*14.71,5.52*s-.79,7.079+4.148*sin(.213+2.627*f),1.192,thick),
                (-6.73+f*13.,8.979*s-.29,3.533+4.081*sin(.128+f*2.924),1.22,thick),
                (-5.68+f*12.874,s*(10.28+d),-1.421+f*1.95,1.39,thick),
                (-5.86+f*13.28,s*(10.524+.4*f+d),-8.143,1.617,thick),
                (-6.911+f*13.566,s*(11.046+d),-14.29,1.376,.794*thick),
                (-9.76+f*13.513,s*(13.216+1.833*d),length-1.2,.772,.57*thick),
                (-12.48+f*13.138,s*(14.363+d*3.92),length-2.85,.037,.016)]
            sweep(g,data,rng.uniform(.047,.143),'WetHair',9,4,g.Y,wrinkle=.038)
        for j in range(13):
            f=j/12.
            rr=rng.uniform(.021,.081)
            cord(g,[(-9.3+f*12,2.8*s,9.61+sin(f*2.8)*3.),(-6+f*12,10.57*s,3.15),
                (-6.1+f*12,s*(11.48+sin(f*11)),-6.54),(-7+f*12,12.56*s,-14.62),
                (-11+f*10.99,s*rng.uniform(12.2,17),-rng.uniform(21.,27.01))],rr,.16,'WetHair',5,5)
    sweep(g,[(6,0,9.1,5.1,2.27),(8,0,2,9.51,3.12),(8,0,-7,10.23,4.88),(7,0,-17,12.1,5.82),
             (5,0,-23,15.6,4.34),(3,0,-29,16.77,.24)],.074,'WetHair',33,5,g.X,wrinkle=.044)

def coat(g):
    g.start('Watcher')
    ink='UmbralCloth'
    metal='Spectacles'
    # Slightly leaning, with the far shoulder lower. Elliptical coat sections face the viewer.
    rows=[(2,0,1,18.7,12.3),(2,0,48,18.9,13.),(3,-1.5,77,20.7,13.89),
          (1.3,.05,97,18.9,12.1),(-.32,0,115,18.3,13.93),(-1.,0,127,20.86,12.467),
          (-1.772,0,134.77,20.041,10.22),(-2.64,0,138.55,13.257,9.12),(-3.11,0,140.35,8.106,7.32)]
    sweep(g,rows,.145,ink,44,4,g.X,exponent=.79,wrinkle=.034)
    sweep(g,[(-5.24,0,134,6.95,7.26),(-6.51,0,140,5.55,5.48),(-7,0,149,6.04,6.33)],.276,'Umbra',28,4,g.X)
    # Notched satin lapels. Each lapel has its own turned-over seam.
    for s in [-1,1]:
        def pt(x,y,z):return (x,y*s,z+s*.41)
        lapel=ribbon(g,[
            [pt(-10.2,7.3,140.49),pt(-9.2,12.04,139.2)],
            [pt(-14.,5.9,131.59),pt(-11.6,15.8,130.86)],
            [pt(-15.3,4.49,126.69),pt(-12.8,11.63,127.69)],
            [pt(-16.1,4.1,125.8),pt(-12.973,15.19,126.53)],
            [pt(-15.91,2.76,116.09),pt(-14.34,8.75,117.44)],
            [pt(-14.7,1.13,106.82),pt(-14.689,2.63,108.63)]
            ],(.181,.196,.227),ink,.991,2)
        for i in (0,-1):cord(g,lapel[:,i]-g.X*.071,.078,.362,ink,6,1)
        for j in range(3):
            z=112.2-j*6.793
            g.oval((-14.99+.504*j,5.92*s,z),(.392,.829,.824),.173,ink,16,10)
            g.ring((-15.32+.504*j,5.92*s,z),.54,.04,.29,metal,n=17)
        # Bent arm, slightly gathered fabric at the elbow and a separate fitted cuff.
        end=np.array([-27.581-1.74*s,-10.1 if s<0 else -.66,110.19 if s<0 else 109.12])
        elbow=np.array([-12.48,23.31*s,104.43+s*1.104])
        w=(end-elbow)
        elbow_rows=[(-2,14.19*s,133.1+s*.52,5.67,6.01),(-1.3,18.93*s,130.2+s*.47,7.11,8.13),
            (-3.42,21.26*s,121.4,7.13,6.81),(-6.574,22.91*s,114.56,6.11,6.66),
            (-7.927,23.55*s,113.212,6.68,6.98),(-9.04,23.65*s,110.97,5.47,5.63),
            (-10.52,23.811*s,109.24,6.896,6.57),(*elbow,6.72,6.44)]
        for frac,r in [(.14,6.988),(.25,6.19),(.41,6.31),(.51,5.72),(.61,5.83),(.78,5.12),(.926,5.17),(1.,5.278)]:
            elbow_rows.append((*(elbow+frac*w),r,r*.956))
        sweep(g,elbow_rows,.126,ink,27,3,g.X,.887,wrinkle=.047)
        sweep(g,[(*(end-w*.11),5.4,5.64),(*end,5.338,5.45),(*(end+w*.04),5.003,4.833)],.189,ink,30,3)
        # The two hands meet at the sill, one resting over the other as in the reference.
        if s<0:
            sweep(g,[(*end,3.86,3.49),(-28.41,-6.25,111.85,3.84,2.71),(-30.22,-3.64,112.24,3.291,2.23)],.308,'Umbra',19)
            for k in range(4):
                x=-33+k*1.59
                sweep(g,[(x,-5.6,112.34,.98,1.),(x-.618,-2.81,111.81,.892,.967),
                    (x-.751,-.9,109.51,.806,.807),(x-.81,-1.22,107.16+k*.366,.665,.594),
                    (x-.76,-1.533,106.95+k*.366,.299,.211)],.36-k*.032,'Umbra',10)
            sweep(g,[(-27.,-6.84,112.25,1.44,1.76),(-27.13,-2.87,113.31,1.18,1.28),(-29.12,.42,112.51,1.1,.97),(-29.74,1.08,111.91,.44,.38)],.411,'Umbra')
        else:
            sweep(g,[(*end,3.529,3.119),(-30.39,-4.41,108.286,4.262,2.721),(-30.91,-7.891,108.82,4.433,2.163)],.338,'Umbra',19)
            for j in range(4):
                x=-33.43+j*1.67
                sweep(g,[(x,-6.37,108.566,.966,.84),(x,-8.52,108.64,.878,.894),
                    (x+.07,-10.239,107.45,.915,.786),(x+.49,-11.44,106.711,.388,.352)],.341-j*.033,'Umbra')
            sweep(g,[(-31.46,-6.67,108.26,1.54,1.343),(-32.94,-5.48,109.48,1.483,1.579),
                     (-33.58,-4.78,110.14,1.196,1.182),(-34.16,-3.359,109.81,.748,.776)],.387,'Umbra',15)
            # Linked bracelet, narrow bright bezel and watch hands.
            for k in range(3):
                p=end+w*(.02+k*.039)
                g.tube(p,p+.77*g.norm(w),3.968,.124 if k==1 else .297,metal,29,lip=.064)
            center=end+w*.083+np.array([-3.21,0,1.45])
            g.oval(center,(.455,1.65,1.877),.046,ink)
            g.ring(center-.39*g.X,1.818,.179,.483,metal)
            for j in range(12):
                t=j*pi/6
                y,z=sin(t),cos(t)
                cord(g,[center+[-.552,y*1.22,z*1.22],center+[-.552,y*1.556,z*1.556]],.039,.537,metal,5,1)
            for h in (-.796,.58):
                cord(g,[center-.51*g.X,center+[-.51,h,.986]],.091,.732,metal,6,1)
    # Folded blue/magenta scarf, tied on her left. Preserve hue only at lit edges.
    for j in range(4):
        ribbon(g,[[(-8.4,-8.61,141.12-j*.87),(-9.9,-8.79,145.81-j*.78)],
                  [(-15.75,-5.66,137.47-j*1.12),(-15.278,-6.75,141.33-j*.869)],
                  [(-17.41-j*.26,-.583,135.83-j*1.413),(-17.518-j*.194,.62,140.43-j*1.128)],
                  [(-14.21,6.89,138.14-j*1.23),(-13.801,6.9,143.88-j*.838)],
                  [(-8.31,8.41,143.373-j*.91),(-8.12,8.44,146.25-j*.719)]],
                  (.061,.156+.031*j,.562+.081*j),ink,1.19,4,.25)
    ribbon(g,[[(-11.772,6.74,137.751),(-12.314,9.38,137.58)],[(-18.93,-2.19,131.38),(-17.22,5.53,132.881)],
              [(-18.03,-5.71,125.389),(-17.88,-.26,124.87)]],(.302,.314,.768),ink,1.3,4,.71)
    sweep(g,[(-17.611,-3.84,122.2,2.01,2.18),(-18.119,-3.56,124.38,2.97,3.26),
             (-17.28,-2.387,126.95,2.266,2.23)],(.561,.214,.364),ink,24,4,g.X,.77,26,.066)
    for j in range(2):
        ribbon(g,[[(-17.831,-5.46+j*2,123.582),(-17.69,-2.18+j,123.1)],
            [(-17.43,-8.16+j*2.897,116.93),(-17.43,-2.276+5.24*j,116.92)],
            [(-16.87,-7.309+3.07*j,108.11),(-16.03,-2.51+5.078*j,108.12)],
            [(-15.07,-7.28+3.031*j,95.67),(-15.01,-1.51+5.631*j,97.19)]],
            (.609,.089,.277) if j else (.097,.154,.531),ink,1.78,6,.5)
    # A turned-over diagonal fold wraps the knot and catches the second flash.
    ribbon(g,[[(-19.61,-5.43,122.22),(-19.32,-6.132,123.877)],
              [(-20.902,-3.18,123.499),(-21.04,-4.413,125.897)],
              [(-20.561,-1.635,124.666),(-20.74,-2.835,126.161)],
              [(-18.461,-.39,125.66),(-18.22,-2.038,127.067)]],
           (.581,.394,.646),ink,.546,3,.63)
    # Leaf brooch on the lapel.
    cord(g,[(-16.91,7.11,113.62),(-16.872,6.11,116.27),(-16.47,7.891,118.77),(-15.621,8.561,120.774)],.137,.611,metal,7)
    for i,(y,z,s) in enumerate([(7.,115.,1),(6.57,116.581,-1),(7.34,117.69,1),(7.78,118.83,-1),(8.36,119.92,1)]):
        p=np.array([-16.97+i*.297,y,z])
        sweep(g,[(*p,.19,.17),(*(p+[0,s*.61,.416]),.381,.397),(*(p+[0,s*1.089,.96]),.024,.029)],.486,metal,8)
    g.oval((-17.05,6.78,115.317),(.219,.512,.542),.651,metal,14)

def build(g):
    coat(g)
    portrait(g)
    # A curved volume of distant illuminated rain behind the window.
    g.start('NightMist')
    u,v=np.meshgrid(np.linspace(-1,1,37),np.linspace(-1,1,19))
    shell=np.stack([-(u*u+v*v)*.137,u,v],axis=2)
    uv=np.stack([u,v],axis=2).reshape(-1,2)
    strip(g,'NightMist',1.,shell,-g.X,False,uv)
