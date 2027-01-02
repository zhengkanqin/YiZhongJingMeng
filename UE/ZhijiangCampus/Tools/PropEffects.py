"""Three-dimensional pulse, flame and granular impact geometry."""
import numpy as np
from math import sin,cos,pi,sqrt
from PropSurface import sweep,strip
import random

def scars(g):
    """Surface-local marks, with the X axis pointing out of the struck face."""
    rng=random.Random(7342)
    def fissure(y,z,heading,length,width,steps=7,depth=.028):
        edge=[]
        for i in range(steps+1):
            r=width*(1-i/(steps+.15))**.65
            dy,dz=cos(heading),sin(heading)
            edge.append([(depth,y+dz*r,z-dy*r),(depth+.008,y-dz*r,z+dy*r)])
            heading+=rng.uniform(-.58,.58)
            y+=dy*length/steps
            z+=dz*length/steps
        strip(g,'Fracture','191717',edge,g.X)

    g.start('Slash')
    # Fine bright lip displaced from the shadow in a curved, tapering groove.
    for j,shift in enumerate((0.,-.53,.78)):
        edge=[];tone=[]
        for i in range(23):
            t=i/22.
            y=(t-.5)*(29 if not j else 18)
            z=shift-.0046*y*y+rng.uniform(-.092,.092)
            r=(.41 if not j else .107)*sin(t*pi)**.55*rng.uniform(.66,1.23)+.002
            edge.append([(.021,y,z-r),(.054,y,z+.31*r),(.102,y,z+r)])
            tone.append([g.rgb('302723'),g.rgb('191714'),g.rgb('c5b399')*rng.uniform(.66,1.12)])
        strip(g,'Fracture',tone,edge,g.X)
    for i in range(7):
        y=rng.uniform(-10,10)
        fissure(y,-.0046*y*y,rng.choice((-1,1))*1.06,rng.uniform(.71,2.43),.094,4)

    g.start('BlastScar')
    # Soft perimeter underneath independent chipped rings and branching cracks.
    g.quad('Soot','ffffff',[(0,-64,-64),(0,64,-64),(0,64,64),(0,-64,64)],g.X)
    n=64
    t=np.arange(n)*2*pi/n
    profile=1.+.14*np.cos(3*t)+.08*np.sin(7*t)+np.array([rng.uniform(-.14,.14) for _ in t])
    rows=[];cols=[]
    for rad,x,tone in [(19,.02,'171514'),(15,.13,'26221e'),(12,.27,'141211'),(8,.19,'110e0c'),(.01,.08,'090909')]:
        height=np.array([x*rng.uniform(.65,1.35) for _ in t])
        rows.append(np.stack((height,rad*profile*np.cos(t),rad*profile*np.sin(t)),axis=1))
        cols.append([g.rgb(tone)*rng.uniform(.39,1.42) for _ in range(n)])
    strip(g,'Fracture',cols,rows,g.X,loop=True)
    for j in range(19):
        angle=rng.uniform(0,2*pi)
        dy,dz=cos(angle),sin(angle)
        length=rng.uniform(15,47)
        fissure(11*dy,11*dz,angle,length,rng.uniform(.38,1.25),10,.15)
        fissure(18*dy,18*dz,angle+rng.choice((-1,1))*.58,length*.49,.45,6,.12)
    for j in range(56):
        angle=rng.uniform(0.,2*pi)
        r=rng.uniform(13.,42.)
        g.oval((.034,r*cos(angle),r*sin(angle)),(.072,rng.uniform(.26,1.26),rng.uniform(.24,.92)),
               rng.choice(('181712','322b26','51473d')),'Fracture',7,4)

def build(g):
    rng=random.Random(36109)
    scars(g)
    g.start('Spark')
    # Six corrugated flame shells fading along the barrel, spinning around the bore.
    for i in range(6):
        t=i*pi/6
        coords=[];uv=[]
        for j in range(14):
            f=j/13.
            w=(.13+.63*sin(pi*f)**.71)*(1.-.58*f)
            rot=t+f*.27
            for k in range(11):
                a=k/5.-1.
                coords.append((f,w*a*cos(rot)-.234*w*(1-a*a)*sin(rot),w*a*sin(rot)+.234*w*(1-a*a)*cos(rot)))
                uv.append((f,.5+.5*a))
        g.surface('MuzzleFlame','ffffff',coords,g.grid(11,14),uv=uv)
    # Small, tapering ejecta provide specular accents. Their tips are short enough
    # to stay inside the diffuse flame cone except for two side sparks.
    for j in range(9):
        t=j*np.pi/4.5+rng.uniform(-.15,.15)
        r=rng.uniform(.288,.639) if j%5 else rng.uniform(.791,.98)
        p=np.array([rng.uniform(.456,1.36),r*cos(t),r*sin(t)])
        sweep(g,[(.13,0,0,.006,.006),(*(.35*p),.012,.012),(*p,.002,.002)],
            'ffce69' if j%3==0 else 'ff730e','Streak',6,3)
    g.start('Casing')
    for lo,hi,r,R,c in [(-1.31,-1.19,.474,.48,'b27a31'),(-1.19,-1.06,.411,.433,'8a5831'),
                        (-1.06,.713,.461,.44,'d9a449'),(.713,.899,.44,.326,'e5b966'),
                        (.899,1.277,.329,.313,'ce9549')]:
        g.tube((lo,0,0),(hi,0,0),r,c,'Parker',17,r2=R,lip=.016,cap=hi<1)
    g.ring((1.267,0,0),.311,.024,'ffcd75','Parker',n=20)
    g.tube((1.208,0,0),(1.226,0,0),.299,'372317','Oxide',17)
    g.tube((-1.362,0,0),(-1.309,0,0),.222,'dbbc79','Parker',15)
    g.start('Speck')
    sweep(g,[(-1.31,0,0,.008,.006),(-.11,0,0,.056,.043),(.483,0,0,.116,.09),(.761,0,0,.007,.006)],
          'ffeac1','Streak',7,2)
    g.start('Impact')
    n=29
    radius=np.array([rng.uniform(.867,1.216) for i in range(n)])
    t=np.arange(n)*2*pi/n
    v=[];c=[]
    for x,w,col in ((.012,1.349,'393737'),(.096,1.0,'776d5b'),(.192,.73,'9a8a74'),(.171,.624,'241f1a'),(.095,.291,'100f0e'),(.11,.006,'0b0c0e')):
        v.append(np.stack([np.ones(n)*x,w*radius*np.cos(t),w*radius*np.sin(t)],axis=1))
        c.append([g.rgb(col)*rng.uniform(.63,1.33) for i in range(n)])
    strip(g,'Fracture',c,v,g.X,loop=True)
    for i in range(7):
        a=rng.random()*2*pi
        d=np.array((0,cos(a),sin(a)))
        sweep(g,[(*(g.X*.077+d*.96),.064,.062),(*(g.X*.066+d*1.283),.042,.038),
               (*(g.X*.035+d*rng.uniform(1.47,3.51)),.005,.005)],'211914','Fracture',5,1)
    g.start('Shell')
    g.oval(g.O,(1.,1.,1.),'ffffff','Aura',44,29)
    g.start('ShockRing')
    for j in range(3):
        g.ring((0,0,.032*j),.81+.076*j,.009+.003*j,'ffd3a1','Streak',g.rot(g.Y,-90),63,6)
    g.start('Smoke')
    # Continuous spherical bilobed envelope. Radius and density fade independently.
    u,v=np.meshgrid(np.linspace(0,2*pi,37),np.linspace(.001,pi-.001,23))
    r=1.+.083*np.sin(4*u+np.cos(v*5))*np.sin(v)+.072*np.cos(v*6+u*3)*np.sin(v)
    points=np.stack([np.cos(u)*np.sin(v)*r,np.sin(u)*np.sin(v)*r,np.cos(v)*r],axis=2)
    strip(g,'Vapour',1.,points,-g.X,False,np.stack([u,v],axis=2).reshape(-1,2))
    g.start('Barrier')
    # Projected hexagonal cells with quiet gaps at the centre of the view.
    def p(t,z):return np.array([cos(t)*cos(z),sin(t)*cos(z),sin(z)])
    for j in range(-4,5):
        for i in range(18):
            t=(i+.5*(j%2))*pi/9
            for k in range(3):
                def corner(s):
                    a=pi/6+s*pi/3
                    return p(t+.202*cos(a),j*.302+.202*sin(a))
                start=corner(k);end=corner(k+1)
                g.tube(start,end,.00162,'9cf9e4','Shield',5,lip=0,cap=False)
                g.tube(start,start*.879+end*.121,.00314,'e9ffff','Shield',5,lip=0,cap=False)
    g.start('Halo')
    for r in (.836,1.):
        g.ring(g.O,r,.009,'ffffff','Streak',n=56,s=5)
    for k in range(24):
        d=np.array((0,cos(k*pi/12),sin(k*pi/12)))
        g.tube(d*.738,d*(.977 if k%3==0 else .85),.012,'ffffff','Streak',6,lip=0,cap=False)

def shaders():
    return {
        'Fracture':(0,'return Paint.rgb;',None,'return .92;',None,None),
        'Soot':(3,None,None,None,'return float3(.004,.003,.002);',"""
            float2 q=Coord*2.-1.;
            float noise=frac(52.982*frac(dot(floor(q*81.),float2(.06711056,.00583715))));
            float edge=length(q)+.061*sin(23.*q.x+sin(21.*q.y))+.092*cos(17.*q.y+sin(11.*q.x));
            return (.58+.36*noise)*(1.-smoothstep(.16,.82,edge));
            """),
        'Streak':(5,None,None,None,'return Paint.rgb*DyeColor*PowerVal*3.6;','return .849;'),
        'MuzzleFlame':(5,None,None,None,"""
            float d=abs(Coord.y-.5)*2.;
            float edge=.18*sin(26.*Coord.x+7.*Coord.y+217.*ClockNow)+.071*sin(53.*Coord.x-9.*Coord.y);
            float core=pow(saturate(1.-d+edge*.41),1.067)*saturate(1.-Coord.x*.782);
            float3 ramp=lerp(float3(1.,.094,.005),float3(1.,.861,.386),core*core);
            return core*ramp*PowerVal*3.36;
            """,'''
            float flick=.71+.29*sin(37.*Coord.x+11.*Coord.y+317.*ClockNow);
            float f=sin(Coord.x*54.+cos(19.*Coord.y)+150.*ClockNow);
            return flick*saturate(1.-abs(Coord.y-.5)*1.975+.14*f)*smoothstep(0.,.24,1.-Coord.x);
            '''),
        'Aura':(5,None,None,None,"""
            float rim=pow(1.-abs(dot(normalize(VNDir),normalize(EyeDir))),2.);
            return DyeColor*PowerVal*(.021+rim*1.514+.005*cos(Coord.y*21.-5.*ClockNow));
            """,'return .56;'),
        'Shield':(5,None,None,None,"""
            float f=pow(max(.01,abs(sin(Coord.y*.43-ClockNow*1.9))),4.);
            return Paint.rgb*DyeColor*PowerVal*(.31+.87*f);
            """,'return .65;'),
        # The smoke grenade, broom and muzzle all use non-emitting pigment.
        # Only the first hot fragments of a pulse exceed unit radiance.
        'Vapour':(2,"""
            float3 p=normalize(VNDir)*6.1;
            float w=.97+.09*sin(p.z+Phase+sin(p.x*1.2+ClockNow*.56));
            return saturate(DyeColor*w);
            """,None,'return 1.;','return max(0.,DyeColor-1.);',"""
            float3 q=normalize(VNDir);
            float edge=abs(dot(q,normalize(EyeDir)));
            float a=ClockNow*.653+Phase;
            float3 p=q*3.+a*float3(.44,.38,-.66);
            float f=.53+.23*sin(p.y*2.4+cos(3.82*p.z+a)+sin(2.77*p.x+a*.31));
            f+=.13*cos(5.*p.z+3.45*p.x+sin(7.*p.y-a))+.062*sin(p.x*11.+p.y*9.+p.z*7.);
            return saturate(f*PowerVal*smoothstep(.04,.86,edge)*.67);
            """)
    }
