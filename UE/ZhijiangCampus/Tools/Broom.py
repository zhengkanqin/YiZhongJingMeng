"""Hand-bound sorghum broom for the common melee grip, lengths in cm."""
from math import cos, sin, tau, sqrt
from random import Random
import numpy as np
from PropSurface import cord, smooth_path, strip, sweep


def shaders():
    # The same scene lighting and handheld torch illuminate the three
    # surfaces. No emissive floor on the straw or the dyed cord at night.
    return {
        'BroomCane':(0,'return Paint.rgb*(.31+1.29*Grain.r);',None,
                     'return clamp(Grain.g-.068,.34,.66);',None,None),
        'BroomStraw':(0,'return Paint.rgb*(.31+1.26*Grain.r);',None,
                      'return clamp(Grain.g,.58,.97);',None,None),
        'BroomCord':(0,'return Paint.rgb*(.28+1.3*Grain.r);',None,
                     'return clamp(.063+Grain.g,.69,.98);',None,None),
    }


def shaft(g):
    # Irregular culm nodes, with a shadowed collar and a polished rim.
    # Cylindrical UVs run down the length of the grain, including the nodes.
    profile=[(-24.,1.182,'825931'),(-23.91,1.29,'b17e45')]
    for z in (-18.4,-7.1,8.4,21.95,36.51):
        r=1.28-.003*(z+24)
        profile.extend([(z+d,r+dr,color) for d,dr,color in [
            (-1.36,0,'b39256'),(-.43,.033,'a67d40'),(-.22,.077,'84622d'),
            (-.11,.073,'654020'),(-.04,.121,'98642b'),(.06,.147,'d7b66c'),
            (.21,.102,'af864e'),(.34,.024,'816134'),(.81,.01,'b19657'),
            (1.63,-.006,'bea064')]])
    profile.append((43.1,1.073,'987438'))
    t=np.arange(40)[None,:]*tau/40
    z,r,_=zip(*profile)
    h=np.asarray(z)[:,None]+.046*np.sin(t*3.1+.71)+.049*np.cos(t)
    width=np.asarray(r)[:,None]*(1.+.012*np.sin(t*5.+h*.021)+.008*np.cos(t*9.))
    x=width*np.cos(t)+.049*np.sin(h*.21)
    y=width*np.sin(t)+.045*np.sin(h*.194)
    points=np.stack([x,y,h],axis=2)
    tone=np.asarray([g.rgb(c) for _,_,c in profile])[:,None,:]
    tone=tone*(.922+.065*np.sin(t*7.+h*.056)+.047*np.cos(t*3.))[:,:,None]
    uv=np.stack([np.broadcast_to(t/tau,h.shape),h*.057],axis=2).reshape(-1,2)
    strip(g,'BroomCane',tone,points,loop=True,uv=uv)
    g.face('BroomCane','957341',points[0],-g.Z)
    g.face('BroomCane','87643c',points[-1],g.Z)

    # A spiral grip with thin exposed edges and two whipping bands.
    g.tube((0,0,-6.11),(0,0,5.94),1.327,'2d3830','BroomCord',32,lip=.061)
    for start,end,r,n,col,d in [(-6.,5.81,1.334,17,'415548',.146),
                                 (-5.76,5.91,1.359,17,'8e7345',.041),
                                 (-6.34,-5.61,1.385,4,'75302a',.106),
                                 (5.59,6.28,1.385,4,'75302a',.106)]:
        t=np.linspace(0.,1.,n*22+1)
        line=np.stack([r*np.cos(t*tau*n),r*np.sin(t*tau*n),start+t*(end-start)],axis=1)
        cord(g,line,d,col,'BroomCord',7,1)


def brush(g,rng):
    straw='BroomStraw'
    cordage='BroomCord'
    # Width and depth are independent. Fanning and compression below each
    # band give the body a flattened oval section and splayed working edge.
    section=np.array([[39.45,1.64,1.56],[40.32,2.26,1.97],[41.97,2.32,1.92],
                      [43.04,3.47,2.38],[45.02,4.94,2.19],[48.14,7.62,2.45],
                      [49.7,8.16,2.29],[53.21,9.48,2.34],[55.41,9.96,2.12],
                      [59.63,11.28,2.38],[65.49,12.93,2.33],[72.03,14.11,2.04],
                      [76.,14.46,1.89]])
    def shape(z):
        return (np.interp(z,section[:,0],q) for q in section.T[1:])
    def bend(z):return .0044*max(0.,z-55.)**2
    # A dozen dense, individually tied sheaves. The coarse underlayer
    # ends sooner than the loose stalks, so there is no flat solid tip.
    tones=('cb9956','c59652','b88640','ceaa65','a87736','dab570')
    for j in range(13):
        f=(j-6)/6.5
        edge=75.1-4.43*f*f-.97*f+rng.uniform(-.65,.87)
        stations=[39.91,42.,45.,48.1,49.7,53.2,55.4,59.6,65.5,edge-2.4,edge]
        path=[]
        for z in stations:
            width,depth=shape(z)
            tuck=np.sqrt(1.-.89*f*f)
            taper=.54 if z==edge else .86
            path.append((bend(z),f*width,z,width*.09,depth*tuck*taper))
        sweep(g,path,rng.choice(('866233','9b713c','ad8344')),straw,12,2,g.X,.81,wrinkle=.039)
        # The front and back have separate coloured stalks. Sideways kinks
        # appear only after the last lashing. Vary split length and angle.
        for face in (-1,1):
            for k in range(9):
                u=f+(k-4)/59.+rng.uniform(-.007,.007)
                v=np.sqrt(max(.055,1.-.92*u*u))
                anvil=rng.uniform(.83,1.01)*face*v
                colour=rng.choice(tones)
                spread=rng.uniform(-.36,.4)
                depth=rng.uniform(-.59,.62)
                end=edge+rng.uniform(-1.16,2.43)
                radius=rng.uniform(.081,.144)
                stem=[]
                for z in (40.26,43.51,45.19,49.44,52.4,55.38,60.84,66.19,end-1.48,end):
                    w,d=shape(z)
                    a=max(0.,(z-55.)/(end-55.))
                    x=bend(z)+d*anvil+depth*a*a+.064*sin(z*.62+k)
                    y=w*u+spread*a*a+.045*cos(z*.53+j)
                    r=radius*(.93+.19*sin(z*.42+k))*(1.-.62*a**6)
                    stem.append((x,y,z,r,r*.83))
                sweep(g,stem,colour,straw,6,1,g.X)
                if k%3==0:
                    x,y,z=stem[-3][:3]
                    tip=np.array(stem[-1][:3])
                    tip+=np.array([rng.uniform(-.49,.58),rng.uniform(-.89,.91),rng.uniform(.16,1.94)])
                    q=np.array([x,y,z])*.43+tip*.57
                    q[0]-=.28
                    sweep(g,[(x,y,z,.059,.046),(*q,.052,.038),(*tip,.014,.011)],
                          rng.choice(tones),straw,5,2)

    # Dyed cotton whipcord compresses the brush into a fan. Trace each
    # course on the brush profile, then tie each sheaf to the next one.
    red='87312a'
    light='c88343'
    for z0,n in ((40.46,6),(44.24,5),(48.84,4),(54.58,5)):
        for k in range(n):
            z=z0+k*.271
            w,d=shape(z)
            path=[]
            for t in np.linspace(0.,tau,59):
                path.append(((d+.113)*cos(t),(w+.105)*sin(t),
                             z+.097*sin(2.*t+.63)+.083*sin(3.*t+k*.26)))
            color=light if k==1 else red if k%2==0 else 'a4422a'
            cord(g,path,.156,color,cordage,7,1)
    for s in (-1,1):
        for k in range(-5,5):
            # A second, finer thread borders the dark diagonal stitch.
            for offset,size,c in ((0.,.134,'512620'),(.19,.074,'c48946')):
                path=[]
                for f,z in [(k/6.,49.54),((k+.24)/6.,52.42),((k+.46)/6.,55.31),
                            ((k+.74)/6.,52.37),((k+1.)/6.,49.54)]:
                    w,d=shape(z)
                    x=s*((d+.19)*sqrt(1.-f*f)+.136)
                    path.append((x,f*w+offset,z))
                cord(g,path,size,c,cordage,6,3)
    # A small tucked knot against the camera-facing side of the socket.
    for j in range(3):
        g.oval((-2.3,-.69+j*.37,41.26+j*.18),(.31,.29,.61),
               red if j!=1 else light,cordage,12,8,g.rot(g.X,-31))
    for i in (-1,1):
        cord(g,[(-2.37,-.39,41.25),(-1.97,i*.67,40.21),(-1.71,i*.71,38.86),
                (-1.58,i*.76,37.81+.33*i)],.125,red,cordage,7,4)


def build(g):
    g.start('Broom')
    shaft(g)
    brush(g,Random(1887))
    # Project the straw fibres along the stalks. Preserve the cylindrical
    # handle UVs and the stock fabric UV density on small knot details.
    for points,_ in g.models['Broom']['BroomStraw']:
        x,y,z=points[:,:3].T
        points[:,6]=(y*.86+x*.27)/3.6
        points[:,7]=z/17.
