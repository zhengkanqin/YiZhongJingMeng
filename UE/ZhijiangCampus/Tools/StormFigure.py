"""Sculpt of the window visitor. All surfaces are authored geometry, including the face.
Her neutral eye line is Z=0 in the head piece. The portrait is a proportion reference
only: no photograph, pixels, alpha cards, or local files are required for export.
"""
import numpy as np
from math import pi, sin,cos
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
    profile=smooth_path(profile,10)
    # Depth relief is continuous around the face, including the nose, eyelids and mouth.
    def bell(x,c,w):return np.exp(-((x-c)/w)**2)
    def mouth(y):
        # Slightly raised left corner and a narrow dip at the cupid's bow.
        return -7.21-.053*y+.19*bell(y,0,1.67)-.075*bell(y,0,.36)+.29*bell(y,-3.63,.93)
    def shape(y,z):
        a=np.abs(y)
        cheek=bell(a,5.02,2.91)*bell(z,-3.68,3.82)
        chin=bell(y,0,3.66)*bell(z,-11.35,1.54)
        orbit=bell(a,3.69,2.42)*bell(z,.02,1.39)
        brow=bell(a,3.88,2.61)*bell(z,1.56+.25*a/5,.791)
        nose=(1.19*bell(y,0,1.13)*bell(z,-1.48,3.89)
              +1.77*bell(y,0,1.294)*bell(z,-3.48,1.25)
              +.765*bell(a,1.227,.669)*bell(z,-3.968,.682))
        wing=bell(a,1.127,.516)*bell(z,-4.362,.192)
        crease=bell(a,2.79-(z+6.25)*.585,.51)*bell(z,-6.65,1.91)
        arc=mouth(y)
        line=bell(z,arc,.114)*bell(y,0,3.27)
        lip=(.38*bell(z,arc+.296,.263)+.511*bell(z,arc-.366,.387))*bell(y,0,2.714)
        furrow=bell(z,-1.38+.123*(a-3.8)**2,.236)*bell(a,3.96,1.839)
        hollow=bell(a,6.1,1.78)*bell(z,-6.92+.39*(a-5.8),2.71)
        groove=bell(y,0,.32)*bell(z,-5.62,.846)
        browline=bell(z,3.41-.027*y*y,.144)*bell(y,.834,4.7)
        drainage=bell(a,2.92-.092*z+.091*np.sin(2.1*z+.36*y),.175)*bell(z,-2.84,2.47)
        fold=bell(z,-2.29+.084*(a-3.14)**2,.167)*bell(a,4.11,1.94)
        socket=bell(a,4.,2.117)*bell(z,-.86,1.19)
        depth=cheek*.67+chin*.51-orbit*1.06+brow*.53+nose-wing*.26-crease*.193+lip-line*.094
        depth-=.164*furrow+.841*hollow+.14*groove+.045*browline+.081*fold
        val=(.55+.16*cheek+.13*brow+.086*nose-.53*orbit-.44*wing-.283*crease-.135*lip-.45*line
             -.26*bell(z,-9.34,.754)*bell(y,0,3.)-.13*bell(z,-12.,1.)
             -.19*furrow-.21*hollow-.14*groove-.061*browline-.141*drainage-.104*fold-.16*socket)
        return depth,np.maximum(.03,val)
    def frontal(y,z):
        w,f,b=(np.interp(z,profile[:,0],p) for p in profile.T[1:])
        q=np.maximum(0,1-(y/w)**2)**.2
        return (b-f)*.5-(b+f)*.5*np.maximum(0,1-np.abs(y/w)**2.22)**.45-shape(y,z)[0]*q
    # Concentrate the topology on the front half. The back is a closed cranium.
    t=np.concatenate((np.linspace(-1.42,1.42,133),np.linspace(1.42,2*pi-1.42,29)[1:-1]))[None,:]
    z=np.linspace(-13.26,11.67,147)[:,None]
    w,f,b=(np.interp(z,profile[:,0],p) for p in profile.T[1:])
    y=w*np.sin(t)
    x=(b-f)*.5-(b+f)*.5*(np.maximum(0,1-np.abs(np.sin(t))**2.22)**.45)*np.sign(np.cos(t))
    depth,shade=shape(y,z)
    x-=depth*np.maximum(0,np.cos(t))**.4
    scale=.26+.74*np.clip(np.cos(t),0,1)
    # The broad shadow from the wet fringe covers more of the far temple.
    # It softens over the cheek, well before the tips of the individual locks.
    scale=scale*(1.-.42*bell(y,6.29,3.12)*bell(z,1.34,8.3)-.29*bell(z,7.73,2.55))
    points=np.stack([x,y,np.broadcast_to(z,y.shape)],axis=2)
    tint=(shade*scale)[:,:,None]*np.array([1.,.923,.882])
    lips=bell(z,mouth(y)-.061,.495)*bell(y,0,3.42)
    tint+=lips[:,:,None]*np.array([.073,-.106,-.061])
    strip(g,'Umbra',np.clip(tint,.005,1.),points,-g.X,True)
    g.face('Umbra',.041,points[0],-g.Z);g.face('Umbra',.026,points[-1],g.Z)
    def trace(y,z,k=.05):return (frontal(y,z)-k,y,z)
    for s in (-1,1):
        # Curved eyeballs clipped to the eyelid margin. UVs store local distances
        # in cm so the pupils can track the viewer independently of the glasses.
        center=s*3.659
        g.oval((1.43,s*9.16,-2.71),(1.72,.887,3.18),.21,'Umbra',22,15,g.rot(g.Y,12))
        g.oval((.15,s*9.69,-2.533),(.795,.312,1.966),.051,'Umbra',16,11)
        u=np.linspace(-.999,.999,35)
        v=center+1.691*u
        h=-.073+s*.119*u
        aperture=(.667+.043*s)*(1-u*u)**.714
        def eye_surface(factor):
            z=h+aperture*factor
            x=np.minimum(frontal(v,z)-.063,-8.937+.294*s*(v-center)+.17*(v-center)**2+.211*z*z)
            return np.stack([x,v,z],axis=1)
        eye=np.array([eye_surface(f) for f in np.linspace(-.79,1.,13)])
        uv=(eye[:,:,1:3]-[center,-.073]).reshape(-1,2)
        strip(g,'WatcherEye',1.,eye,-g.X,False,uv)
        for f,r,col in [(1.,.105,.021),(-.79,.067,.31)]:
            edge=eye_surface(f)-.05*g.X
            cord(g,edge,r,col,'Umbra',8,1)
            # Fold the lids back onto the orbit, sealing the side of each cornea.
            outer=np.array([trace(yy,zz,.026) for yy,zz in zip(v,h+1.63*aperture*f)])
            strip(g,'Umbra',.119 if f>0 else .213,[edge,(edge+outer)*.5-.084*g.X,outer],-g.X)
        for j in range(3,33,2):
            base=eye[-1,j]-.1*g.X
            extent=.245+.114*sin(pi*j/34)
            sweep(g,[(*base,.042,.041),(*(base+[-.105,.042*s,.101]),.038,.035),
                (*(base+[-.196,.157*s,extent]),.006,.006)],.02,'WetHair',5,2)
        sweep(g,[(*trace(s*y,z),h,h*.86) for y,z,h in [(1.52,1.62,.052),(2.55,2.135,.182),(4.37,2.39,.221),(5.89,2.32,.131),(6.84,2.05,.012)]],.022,'WetHair',8)
        g.oval((frontal(s*1.127,-4.396)-.073,s*1.127,-4.396),(.184,.371,.158),.008,'Umbra',16,9,g.rot(g.X,14*s))
    sweep(g,[(*trace(y,mouth(y),.106),.091,.015+.082*bell(y,-.34,2.387))
             for y in np.linspace(-3.93,3.52,47)],.017,'Umbra',8,1)
    # A damp, broken edge on the lower lip and a single runnel from the brow.
    for y0,y1 in [(-1.81,-.37),(-.23,.54),(.98,1.39)]:
        cord(g,[trace(y,mouth(y)-.341,.047) for y in np.linspace(y0,y1,9)],.041,.29,'Umbra',6,1)
    for y,z,r in [(-3.25,-3.49,.144),(3.39,-5.08,.119),(3.58,-4.54,.069),
                  (-5.83,-6.26,.107),(-2.76,4.142,.084)]:
        g.oval(trace(y,z,.034),(r,r*.86,r*1.628),.197,'Spectacles',10,8)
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
            cord(g,[p-g.X*.161 for p in rim[c-4:c+4]],.036,.291,'Spectacles',7,1)
        grid=np.array([[lens(t,r) for t in np.linspace(0,2*pi,65)[:-1]] for r in np.linspace(.0001,1,10)])
        strip(g,'GlassLens',(.64,.77,.87),grid,-g.X,True)
        # Tiny droplets cling to the lower rims, leaving the sightline clear.
        for a,r,size in [(-1.51,.949,.142),(-1.22,.82,.076),(-.81,.711,.052),(2.37,.791,.095)]:
            p=lens(a+.16*s,r)
            g.oval(p-.07*g.X,(size*.697,size,size*1.28),.256,'Spectacles',10,7)
        p=rim[0]
        cord(g,[p,(-8.07,8.39*s,.91),(-4.302,9.118*s,.53),(.67,9.326*s,.25),(2.58,9.39*s,-1.45)],.143,'592628','Spectacles',9)
        g.box((-8.078,7.599*s,.617),(.361,.857,.574),'723735','Spectacles',.08)
        g.oval((-8.281,7.67*s,.65),(.08,.123,.095),.84,'Spectacles',13,8)
    cord(g,[(-10.493,-.887,1.15),(-10.684,0,1.02),(-10.493,.887,1.15)],.175,'68252d','Spectacles',10)
    wet_hair(g,rng)


def wet_hair(g,rng):
    """An offset parting, a tucked temple and a long, ragged wet curtain."""
    from PropSurface import unit

    def lock(path,width,depth,pigment,sections=9):
        # Transport each ribbon of hair along its own comb line. A lenticular
        # section turns into a flat blade at the tip, not a bundle of tubes.
        rows=smooth_path(path,5)
        tangent=unit(np.gradient(rows,axis=0))
        across=unit(g.X-tangent[:,:1]*tangent)
        thick=np.cross(tangent,across)
        phase=rng.uniform(0,2*pi)
        t=np.linspace(0.,1.,len(rows))[:,None]
        theta=np.linspace(0.,2*pi,sections,endpoint=False)[None,:]
        taper=(.53+.47*np.sin(np.minimum(1.,t*2.6)*pi*.5))*(1.-.988*t**4)
        twist=.26*np.sin(phase+t*6.)*t
        u=np.cos(theta)*taper*width
        v=np.sin(theta)*taper*depth
        points=(rows[:,None,:]+across[:,None,:]*(u*np.cos(twist)-v*np.sin(twist))[:,:,None]
               +thick[:,None,:]*(v*np.cos(twist)+u*np.sin(twist))[:,:,None])
        uv=np.stack([u+phase,np.broadcast_to(t,u.shape)],axis=2).reshape(-1,2)
        strip(g,'WetHair',pigment,points,loop=True,uv=uv)

    # The underlayer follows the skull, with an irregular diagonal hairline.
    t=np.linspace(-pi,pi,84,endpoint=False)[None,:]
    v=np.linspace(.001,1.,29)[:,None]
    angle=t+.28
    edge=.914+.26*(1.-np.cos(angle))+.68*np.minimum(1.8,angle*angle)
    a=v*(edge+.024*np.sin(13.*t)-.011*np.sin(19.*t))
    shell=np.stack([.31-11.74*np.sin(a)*np.cos(t),
                   10.64*np.sin(a)*np.sin(t)-.86*(1-v),
                   12.56*np.cos(a)+.217*np.sin(2*t)*np.sin(a)],axis=2)
    strip(g,'WetHair',.046,shell,-g.X,True)
    sweep(g,[(6,0,8.71,5.1,2.27),(8,0,2,9.6,3.12),(8,0,-7,10.6,4.88),
             (6.4,0,-17,11.6,5.82),(4.31,.97,-24,15.24,4.34),(3,1,-30,15.7,.24)],
             .046,'WetHair',33,5,g.X,wrinkle=.044)
    for s in (-1,1):
        # The right side sweeps further forward and hangs well past the
        # collar. The shorter left side breaks against the backlit sky.
        for j in range(26):
            k=(j+rng.uniform(-.17,.17))/25.
            crown=sin(.066+2.93*k)
            root=-2.31+1.72*k
            fall=rng.uniform(-.58,.51)
            lift=rng.uniform(-.19,.33)
            tip=-22.-(6 if s>0 else 0)-3.2*sin(8*k)-rng.uniform(.1,6.9)
            part=-1.44 if s>0 else .73
            path=np.array([
                (-9.36+17.62*k,root,8.29+4.47*crown+lift),
                (-9.84+17.78*k,root+s*(3.7+.87*s),8.51+4.28*crown+lift-.26*s),
                (-9.32+17.82*k,s*(6.26+1.75*crown)-.58,6.29+4.05*crown+lift),
                (-8.31+16.17*k,s*(8.08+2.73*crown+fall),2.39+3.27*crown+lift),
                (-7.39+16.42*k,s*(9.34+2.03*crown+fall),-3.53+1.45*k),
                (-7.95+16.24*k,s*(9.62+2.24*crown+fall*.83),-10.6+1.39*k),
                (-9.01+15.76*k,s*(10.39+1.64*crown+fall*1.11),-16.98+1.6*k),
                (-10.57+14.77*k+part,s*(11.73+1.92*crown+fall*1.88),tip*.83),
                (-13.7+16.16*k+part,s*(12.61+2.77*crown+fall*3.94),tip)])
            lock(path,rng.uniform(.82,1.64),rng.uniform(.35,.74),rng.uniform(.057,.129),11)
            if j%2==0:
                # Broken clumps and loose strands with independent tips.
                path[:,0]-=.37
                path[1:4,2]+=.44
                path[3:,1]+=s*rng.uniform(.55,1.31)
                path[-1]+=np.array([-.81,s*rng.uniform(-2.,3.),rng.uniform(-4.,3.)])
                lock(path,.12,.067,.158,6)
        for j in range(6):
            k=j/5
            lock([(-8.13+11.2*k,-1.6,10.23+2.61*sin(k*3.1)),
                  (-8.63+10.64*k,s*6.61,8.61+3.48*sin(k*2.77)),
                  (-6.58+10.53*k,s*(10.7+1.37*k),4.46+1.17*k),
                  (-5.77+9.62*k,s*(12.91+.74*sin(j)),-4.21-j),
                  (-7.87+9.18*k,s*(13.34+.37*j),-14.26-.91*j),
                  (-9.14+8.83*k,s*(14.16+.69*j),-22.1-.61*j)],
                 .089,.055,.186,6)

    # Several rain-plastered wisps pass in front of one lens. The other eye
    # remains readable through the gaps as the head turns.
    bangs=[
        [(-9.21,-2.34,8.92),(-10.18,-4.47,7.43),(-9.53,-5.51,4.89),
         (-8.81,-5.84,3.04),(-9.31,-5.71,1.85)],
        [(-9.74,-1.88,8.46),(-10.05,-.72,7.19),(-9.71,.48,5.42),
         (-9.81,.93,3.31),(-10.19,1.53,2.36)],
        [(-9.48,-2.18,8.31),(-10.03,.96,7.24),(-9.67,3.71,5.01),
         (-10.73,4.42,1.81),(-10.81,4.84,-1.16),(-9.35,5.6,-4.91),
         (-8.68,5.41,-7.41)],
        [(-8.77,-3.22,9.56),(-8.62,-6.81,7.46),(-8.16,-8.36,3.69),
         (-8.97,-8.61,-1.23),(-8.09,-8.63,-5.91),(-9.46,-9.37,-10.78),
         (-8.65,-9.67,-15.83),(-9.03,-8.69,-19.07)],
        [(-8.92,-.92,9.81),(-9.83,3.41,7.19),(-9.48,5.81,4.41),
         (-9.76,6.81,.56),(-9.61,6.36,-3.82),(-9.36,7.16,-8.43),
         (-10.34,7.93,-15.88),(-13.14,9.51,-22.03),(-16.21,9.27,-25.66)]]
    for i,path in enumerate(bangs):
        width=(.201,.085,.12,.34,.71)[i]
        for j in range(-2,3):
            t=np.linspace(0.,1.,len(path))
            p=np.array(path)
            p[:,0]-=.075*abs(j)
            p[:,1]+=j*width*(.61+.39*np.sin(t*6.+j))
            p[:,2]+=t*t*j*.77
            r=width*(.92 if j==0 else .21)+.012
            lock(p,r*.78,r,.102+.027*j,8)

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
            ],(.209,.225,.265),ink,.991,4)
        for i in (0,-1):cord(g,lapel[:,i]-g.X*.071,.078,.362,ink,6,1)
        # Recessed line of pick stitching inside the folded satin edge.
        seam=lapel[:,-2]-g.X*.055
        for p,q in zip(seam,seam[1:]):
            cord(g,[p,p+(q-p)*.64],.058,.42,ink,5,1)
        for k in range(3):
            z=133.-k*2.82
            sweep(g,[(*pt(-10.33,13.01,z+1.6),.011,.026),
                     (*pt(-10.24,15.51,z),.239,.324),
                     (*pt(-9.33,17.82,z-1.31),.204,.283),
                     (*pt(-8.67,19.48,z-2.04),.012,.017)],.201,ink,9,4,g.X)
        for j in range(3):
            z=112.2-j*6.793
            g.oval((-14.99+.504*j,5.92*s,z),(.392,.829,.824),.173,ink,16,10)
            g.ring((-15.32+.504*j,5.92*s,z),.54,.04,.29,metal,n=17)
        # Bent arm, slightly gathered fabric at the elbow and a separate fitted cuff.
        end=np.array([-25.84,-10.1,110.19] if s<0 else [-26.51,3.32,108.83])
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
        # Rolled cuff, thin lining and a double seam following the wrist angle.
        for t,r,trim in [(-.104,5.47,.331),(-.076,5.42,.258),(.035,5.11,.316)]:
            g.ring(end+t*w,r,.107,trim,ink,g.basis(w),28,6)
        g.tube(end+w*.01,end+w*.067,4.816,.4,ink,30,r2=4.56,lip=.117)
    clasp(g)
    scarf(g)
    # Leaf brooch on the lapel.
    cord(g,[(-16.91,7.11,113.62),(-16.872,6.11,116.27),(-16.47,7.891,118.77),(-15.621,8.561,120.774)],.137,.611,metal,7)
    for i,(y,z,s) in enumerate([(7.,115.,1),(6.57,116.581,-1),(7.34,117.69,1),(7.78,118.83,-1),(8.36,119.92,1)]):
        p=np.array([-16.97+i*.297,y,z])
        sweep(g,[(*p,.19,.17),(*(p+[0,s*.61,.416]),.381,.397),(*(p+[0,s*1.089,.96]),.024,.029)],.486,metal,8)
    g.oval((-17.05,6.78,115.317),(.219,.512,.542),.651,metal,14)


def clasp(g):
    """One wrist lies on the sill. Four uneven knuckles fold over it."""
    skin='Umbra'
    metal='Spectacles'
    sweep(g,[(-26.51,3.32,108.83,3.69,3.5),(-28.74,.34,109.31,3.27,3.16),
             (-30.22,-3.41,109.43,3.18,2.64),(-30.14,-7.19,109.21,3.86,2.12),
             (-29.36,-9.69,108.83,3.41,1.83)],.373,skin,26,6)
    for j in range(4):
        x=-32.17+j*1.66
        sweep(g,[(x,-8.32,108.64,.93,1.01),(x,-10.61,108.17,.78,.91),
                 (x+.13,-11.42,107.18,.774,.75),(x+.24,-11.09,106.31,.29,.21)],.314,skin)
    sweep(g,[(-31.69,-4.11,109.66,1.46,1.38),(-32.86,-6.17,109.81,1.27,1.19),
             (-33.36,-8.54,108.77,.98,.85),(-32.89,-9.03,108.01,.54,.45)],.343,skin)
    sweep(g,[(-25.84,-10.1,110.19,3.6,3.25),(-28.68,-8.18,112.73,3.89,2.39),
             (-30.86,-7.85,113.16,3.99,1.86),(-32.13,-7.43,112.83,3.43,1.55)],
             .427,skin,26,6)
    for j in range(4):
        y=-10.17+j*1.76
        z=108.17+(.65,-.23,-.63,.18)[j]
        x=-34.68+(.77,.16,-.23,.32)[j]
        sweep(g,[(-30.82,y,113.45,1.13,.98),(-32.67,y+.14,112.83,.93,1.06),
                 (x+.1,y+.28,111.13,.87,.84),(x-.31,y+.19,z+1.02,.73,.78),
                 (x+.07,y+.08,z,.68,.67),(x+.27,y,z-.44,.39,.32)],
                 .378+.021*j,skin,14,5,g.Y)
        g.oval((x-.791,y+.12,z+.41),(.112,.481,.644),(.476,.404,.368),skin,16,9,g.rot(g.Y,-21))
        sweep(g,[(-28.56,y-.49,114.01,.051,.034),(-30.38,y,114.91,.17,.135),
                 (-31.91,y+.107,114.27,.169,.132),(-32.71,y+.126,113.69,.021,.017)],
                 .466,skin,8,4)
    sweep(g,[(-28.04,-6.42,113.11,1.38,1.63),(-29.66,-4.13,113.29,1.36,1.17),
             (-31.06,-3.06,112.62,1.11,1.14),(-32.27,-3.21,111.51,.79,.76),
             (-32.57,-3.48,110.81,.43,.49)],.402,skin,15,5)
    # Mount the watch flush on the actual wrist axis. The strap disappears
    # below the case and does not protrude through its face.
    p=np.array([-29.19,-.63,109.26])
    axis=g.norm(np.array([-.43,-.91,.061]))
    for k in (-1,0,1):
        c=p+axis*k*.66
        g.tube(c-.32*axis,c+.32*axis,3.36 if k else 3.42,.127 if k else .214,metal,36,lip=.065)
    normal=g.norm(np.cross(axis,g.Z)+.249*g.Z)
    basis=g.basis(normal)
    center=p+normal*3.81
    g.tube(center-.71*normal,center,1.71,.261,metal,32,lip=.113)
    g.tube(center,center+.061*normal,1.56,.034,'UmbralCloth',32)
    g.ring(center+.064*normal,1.61,.131,.39,metal,basis,32)
    face=center+.107*normal
    for j in range(12):
        t=j*pi/6
        d=basis[:,1]*sin(t)+basis[:,2]*cos(t)
        cord(g,[face+d*1.13,face+d*1.377],.039,.32,metal,5,1)
    for h in (-.796,.58):
        cord(g,[face,face+h*basis[:,1]+.87*basis[:,2]],.067,.44,metal,6,1)


def scarf(g):
    """Drape a single loose cowl with biased folds running into the knot."""
    ink='UmbralCloth'
    blue=np.array([.053,.139,.432])
    plum=np.array([.459,.096,.212])
    silver=np.array([.421,.386,.478])
    def silk(rows,a,b,depth):
        r=smooth_path(np.asarray(rows).reshape(-1,6),6)
        u=np.linspace(0.,1.,35)[None,:,None]
        v=np.linspace(0.,1.,len(r))[:,None,None]
        p=r[:,None,:3]*(1.-u)+r[:,None,3:]*u
        fold=np.sin(u*pi)*(.85+.46*np.sin(3.6*pi*u+3.*v)+.24*np.sin(7.48*pi*u-3.7*v))
        p[:,:,0]-=depth*fold[:,:,0]
        t=np.clip(.58*u+.69*v+.18*np.sin(v*7.+u*4.)-.16,0.,1.)
        color=((1.-t)*a+t*b)*(.67+.36*fold)
        strip(g,ink,color,p,-g.X)
        cord(g,p[:,0],.071,a,ink,6,1)
    silk([[(-8.53,-9.31,137.81),(-9.34,-8.62,145.86)],
          [(-14.32,-7.11,131.69),(-14.18,-6.43,142.21)],
          [(-17.63,-3.43,126.47),(-16.26,-1.14,140.88)],
          [(-17.93,2.57,131.84),(-15.89,4.72,141.48)],
          [(-13.04,7.64,136.19),(-12.96,6.92,143.76)],
          [(-7.54,9.39,139.16),(-8.81,8.46,146.69)]],
          blue,np.array([.072,.256,.343]),1.76)
    silk([[(-11.98,7.54,136.21),(-10.92,8.39,142.76)],
          [(-17.72,.21,128.68),(-17.51,5.84,134.91)],
          [(-18.48,-5.84,125.37),(-18.25,-.23,125.79)]],blue,silver,1.48)
    silk([[(-17.96,-5.17,124.1),(-17.87,-2.24,123.8)],
          [(-17.76,-8.39,117.02),(-17.72,-3.24,116.31)],
          [(-15.89,-10.49,107.77),(-16.42,-4.92,109.12)],
          [(-13.93,-9.48,96.43),(-14.29,-3.47,98.28)]],blue,plum,1.59)
    silk([[(-18.47,-4.92,123.76),(-17.94,-1.54,123.87)],
          [(-18.19,-5.82,116.69),(-17.47,1.68,116.84)],
          [(-17.22,-5.29,108.47),(-15.86,4.24,107.36)],
          [(-15.82,-4.84,96.66),(-14.9,5.41,95.11)]],plum,silver,2.36)
    sweep(g,[(-17.71,-3.69,122.14,2.15,1.79),(-18.19,-3.37,124.63,3.04,2.81),
             (-17.38,-2.54,126.74,2.32,2.21)],(.373,.148,.235),ink,28,5,g.X,.74,36,.089)
    silk([[(-19.41,-5.16,122.14),(-19.49,-6.08,124.36)],
          [(-20.82,-3.18,123.55),(-20.29,-4.13,126.06)],
          [(-19.96,-1.46,124.61),(-19.97,-2.54,126.61)],
          [(-18.12,-.63,125.58),(-17.95,-1.87,127.14)]],plum,silver,.71)


def build(g):
    coat(g)
    portrait(g)
    # A curved volume of distant illuminated rain behind the window.
    g.start('NightMist')
    u,v=np.meshgrid(np.linspace(-1,1,37),np.linspace(-1,1,19))
    shell=np.stack([-(u*u+v*v)*.137,u,v],axis=2)
    uv=np.stack([u,v],axis=2).reshape(-1,2)
    strip(g,'NightMist',1.,shell,-g.X,False,uv)
