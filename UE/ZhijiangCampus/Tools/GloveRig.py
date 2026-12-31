"""Bespoke glove poses and articulating forearms. Centimetre coordinates in weapon bind space.
The wrist pivots below are also the constraints used in DreamView.cpp. +X points forward.
"""
import numpy as np
from math import sin,cos,pi
from PropSurface import sweep,cord,strip,smooth_path,unit

# Dark blue woven back, graphite suede, ecru saddle stitching and moss ripstop.
BACK='25323f'
SUEDE='172129'
DARK='0d1216'
PAD='344454'
WELT='5a625f'
STITCH='928974'
OLIVE='333e37'
TAPE='222c2d'
OCHRE='b99054'
PALM='313b3b'

def panel(g,grid,c,mat='Glove',rim=.039,stitches=False,face=None):
    v=np.asarray(grid)
    strip(g,mat,c,v,face)
    border=np.concatenate((v[0,:-1],v[:-1,-1],v[-1,1:][::-1],v[1:,0][::-1],v[:1,0]))
    if rim:cord(g,border,rim,'151a1c','Grip',6,1)
    if stitches:
        for i in range(0,len(border)-1,2):
            a=border[i];b=border[i+1]
            g.tube(a,b,.046,STITCH,'Cloth',5,lip=0,cap=False)

def finger(g,path,radius=.89,back=(0,0,1),thumb=False,c=PALM):
    """A continuous tapered glove finger. Shallow joint folds are formed in the skin itself."""
    path=np.asarray(path,dtype=float)
    control=smooth_path(path,5)
    length=np.r_[0,np.cumsum(np.linalg.norm(np.diff(control,axis=0),axis=1))]
    length/=length[-1]
    end=control[-1]+g.norm(control[-1]-control[-2])*.71*radius
    tip=.71*radius/np.linalg.norm(np.diff(control,axis=0),axis=1).sum()
    t=np.r_[np.linspace(0,1,25),[1+tip*x for x in (.38,.71,.942,1.)]]
    ctrl=np.vstack((control,end));l=np.r_[length,1+tip]
    p=np.stack([np.interp(t,l,q) for q in ctrl.T],axis=1)
    direction=unit(np.gradient(p,axis=0))
    b=np.zeros_like(p)
    first=np.cross(np.asarray(back),direction[0])
    b[0]=g.norm(first) if np.linalg.norm(first)>.01 else g.basis(direction[0])[:,1]
    for i in range(1,len(p)):
        b[i]=g.norm(b[i-1]-direction[i]*(direction[i]@b[i-1]))
    normal=np.cross(direction,b)
    def bell(c,s):return np.exp(-((t-c)/s)**2)
    width=np.interp(t,[0,.202,.433,.639,.811,.94,1,1+tip*.38,1+tip*.71,1+tip*.942,1+tip],
                    [1.14,1.049,1.02,.94,.894,.83,.779,.704,.534,.306,.047])
    # Two flex lines, one at the thumb interphalangeal joint.
    folds=bell(.67,.039) if thumb else bell(.393,.042)+bell(.729,.042)
    width*=radius*(1.-folds*.113)
    if thumb:
        # Pad of the thumb narrows into the joint and the textured fingertip.
        width*=1.+.45*bell(.134,.195)+.087*bell(.52,.074)+.066*bell(.786,.072)
    def position(theta,off):
        theta=np.atleast_1d(theta)[None,:]
        def pow_s(x):return np.sign(x)*np.abs(x)**.877
        return p[:,None,:]+(width+off)[:,None,None]*(
            b[:,None,:]*pow_s(np.sin(theta))[:,:,None]+normal[:,None,:]*pow_s(np.cos(theta))[:,:,None]*.935)
    k=16
    points=position(np.arange(k)*2*pi/k,0)
    shade=(.69+.236*np.cos(np.arange(k)*2*pi/k)-.23*folds[:,None])[:,:,None]
    strip(g,'Glove',g.rgb(c)*shade,points,points[len(points)//2,k//2]-p[len(p)//2],loop=True)
    g.face('Glove',c,points[0],-direction[0]);g.face('Glove',c,points[-1],direction[-1])
    # Separate suede fingertip, articulated protective patches and continuous side piping.
    for beg,finish,mat in ([(.098,.311,BACK),(.363,.579,PAD),(.742,.995,SUEDE)] if thumb else
                           [(.113,.32,PAD),(.473,.659,BACK),(.807,.995,SUEDE)]):
        idx=np.where((t>=beg)&(t<=finish))[0]
        patch=position(np.linspace(-.974,.974,9),.044)[idx]
        if len(idx)>1:
            mid=idx[len(idx)//2]
            panel(g,patch,mat,'Glove',.029,thumb and beg<.38,normal[mid])
    if thumb:
        for u in (.312,.351,.586,.618,.659,.697):
            j=int(np.argmin(abs(t-u)))
            q=position(np.linspace(-1.495,1.495,14),.032)[j]
            cord(g,q,.048,DARK,'Grip',6,1)
        for a in (-1,1):
            w=position(np.linspace(a*1.013,a*1.364,6),.042)[6:-4]
            panel(g,w,'17232d','Ripstop',.026,False,w[len(w)//2,3]-p[6+len(w)//2])
    for sign in (-1,1):
        cord(g,position(sign*1.572,.021)[1:-3,0],.034,WELT,'Cloth',5,1)

def forearm(g,side):
    """Wrist at origin, arm extending along -X. The sleeve ends behind the camera."""
    g.start('SleeveR' if side>0 else 'SleeveL')
    sections=[(-43,7.96,7.82),(-37,7.5,7.34),(-33.727,7.12,6.76),(-29.67,7.31,6.881),
        (-27.,6.96,6.48),(-24.99,7.464,6.981),(-22.31,6.09,6.14),(-18.992,6.68,6.322),
        (-15.31,5.807,5.6),(-13.886,6.34,6.315),(-12.51,5.41,5.4),(-10.11,5.77,5.8),
        (-8.019,5.672,5.659),(-6.81,5.341,5.154),(-5.41,5.62,5.27),(-4.763,4.21,4.23)]
    sweep(g,[(x,.29*side*sin(.278*x),.29*cos(.64*x),w,h) for x,w,h in sections],
          OLIVE,'Ripstop',44,4,g.Z,.891,wrinkle=.053)
    sweep(g,[(-7.46,0,0,5.,5.),(-6.96,0,0,5.79,5.79),(-6.11,0,0,5.699,5.417),
             (-4.72,0,0,5.317,4.961),(-4.55,0,0,4.11,3.986)],TAPE,'Ripstop',40,3,wrinkle=.018)
    for x,r in [(-6.678,5.658),(-5.166,5.238)]:
        g.ring((x,0,0),r,.089,WELT,'Cloth',n=48)
    # Ribbed knit under the strap joins a rounded, weighted wrist. No flat wrist cut.
    sweep(g,[(-5.7,0,0,4.072,4.133),(-3.884,0,0,4.05,4.181),(-1.09,0,0,3.683,3.719),
             (.197,0,0,3.41,3.375),(1.697,0,0,2.598,2.674),(2.216,0,0,1.261,1.44)],BACK,'Glove',36,3)
    for x,r in [(-4.32,4.178),(-3.937,4.151),(-.68,3.849),(-.385,3.657)]:
        g.ring((x,0,0),r,.111,DARK,'Grip',n=40)
    g.tube((-3.746,0,0),(-.778,0,0),4.431,DARK,'Glove',40,r2=4.065,lip=.099)
    def arc(a,b,theta0,theta1,h):
        u,t=np.meshgrid(np.linspace(a,b,13),np.linspace(theta0,theta1,23))
        r=(4.065+(-.778-u)*.1235)+h
        return np.stack([u,side*r*np.sin(t),r*np.cos(t)],axis=2)
    panel(g,arc(-3.56,-.899,-1.89,.864,.093),TAPE,'Glove',.064,True)
    panel(g,arc(-3.47,-1.,-.22,.638,.172),SUEDE,'Grip',.044)
    for j in range(3):
        g.box((-2.291,(j*.576+.284)*side,4.655-j*.113),(1.496,.261,.09),OCHRE if j!=1 else 'e4d5af','Print',.023,
              g.rot(g.X,-side*(4+7*j))@g.rot(g.Z,side*25))
    # Raised fastener and adjuster on the inner wrist.
    for j in [-1,1]:
        g.box((-2.27+j*1.34,-4.391*side,.23),(.219,.363,2.71),'525a58','Parker',.085)
        g.box((-2.27,-4.335*side,.24+j*1.32),(2.887,.36,.259),'525a58','Parker',.09)
    for j in range(8):panel(g,arc(-3.31,-1.21,-1.76+j*.083,-1.72+j*.083,.201),WELT,'Grip',0)

def hand(g,rows,side):
    sweep(g,rows,BACK,'Glove',36,4,g.Z,.831,wrinkle=.019)
    p=np.array(rows[1][:3])
    g.oval(p,(3.42,3.261,3.221),BACK,'Glove',28,16)
    # Dorsal pad follows the hand, then separates into the four metacarpal channels.
    data=smooth_path(rows,4)
    u=unit(np.gradient(data[:,:3],axis=0))
    b=unit(np.cross(g.Z,u))
    z=np.cross(u,b)
    def make(a0,a1,h,lo,hi):
        t=np.linspace(a0,a1,12)[None,:]
        def curve(k):return np.sign(k)*np.abs(k)**.831
        vel=curve(np.cos(t))[:,:,None]*b[:,None,:]*side
        up=curve(np.sin(t))[:,:,None]*z[:,None,:]
        mesh=data[:,None,:3]+vel*(data[:,3,None,None]+h)+up*(data[:,4,None,None]+h)
        return mesh[lo:hi]
    panel(g,make(-.888,1.306,.124,2,-2),SUEDE,'Grip',.047,True,g.Y*side)
    panel(g,make(.948,2.517,.139,3,-4),PALM,'Glove',.068,True,g.Z)
    # Pleated gusset and contrasting thumb-side trim above the wrist.
    for j in range(3):
        k=4+j*2
        folds=make(1.223,2.548,.196,k,k+2)
        panel(g,folds,'1d2a32','Glove',.04,False,g.Z)
    for j in range(4):
        q=-.63+.408*j
        panel(g,make(q,q+.319,.231,5,-3),PAD,'Glove',.043,False,g.Y*side)
    panel(g,make(.955,1.369,.232,3,-5),BACK,'Ripstop',.037,True)
    for j in range(3):
        path=make(.789+.053*j,.825+.053*j,.301,5,11)
        cord(g,path[:,0],.049,OCHRE if j==0 else WELT,'Cloth',6,1)

def trigger(g,long):
    z=-6.52 if long else -5.41
    g.start('RifleGlove' if long else 'PistolGlove')
    hand(g,[(-8.75,4.98,z-4.068,2.81,2.74),(-7.45,4.28,z-3.39,3.29,3.23),
        (-5.39,3.52,z-2.267,3.297,3.42),(-3.39,3.104,z-1.67,2.845,3.826),
        (-1.19,3.15,z-1.31,1.971,3.96),(.85,3.174,z-1.156,1.274,3.44),
        (1.63,3.04,z-1.327,.776,2.97)],1)
    # The thumb originates below the tang, traverses the web, and rests along the frame.
    # The palm web bridges two contact surfaces. The movable thumb overlaps its socket.
    sweep(g,[(-7.73,3.27,z-3.15,1.98,1.98),(-6.42,2.45,z-1.94,2.48,2.28),
             (-5.15,1.194,z-.82,2.24,2.036),(-4.73,-.34,z+.207,1.764,1.597),
             (-3.82,-1.393,z+1.38,1.368,1.277)],'25303b','Glove',28,4,wrinkle=.033)
    for j in range(3):
        cord(g,[(-6.23-.241*j,3.92,z+.81-.24*j),(-6.356-.263*j,2.03,z+.548-.238*j),
                (-6.48-.21*j,.634,z+.51-.226*j),(-6.174-.272*j,-.421,z+.969-.31*j)],
             .061,'19232c' if j!=0 else WELT,'Cloth',6)
    # Three fingers curl across the front strap, not through the magazine.
    for i in range(3):
        h=z+.019-i*1.846;dx=(-.563 if long else -.363)*i
        xx=.27 if long else 0.
        finger(g,[(-.787+dx,3.437,h-.502),(.994+dx,3.31,h-.227),(2.518+dx+xx,2.113,h+.02),
            (2.932+dx+xx,.419,h+.08),(2.622+dx+xx,-1.586,h+.07),
            (1.577+dx+xx,-2.464,h-.079),(.377+dx+xx,-2.662,h-.091),(-.565+dx+xx,-2.411,h-.183)],
            .933-.049*i,(0,1,0),c='374353')
    g.start('RifleThumb' if long else 'PistolThumb')
    finger(g,[(-6.37,2.887,z-1.735),(-5.926,.914,z-.207),(-5.167,-.884,z+1.091),
              (-3.333,-2.257,z+1.864),(-1.097,-2.681,z+2.213),(.951,-2.393,z+2.621)],
              1.169,(-.84,-.744,.86),True,'313e49')
    # Index and trigger are separate moving pieces with pivots at the knuckle and receiver.
    g.start('RifleIndex' if long else 'PistolIndex')
    finger(g,[(-.549,3.213,z+1.054),(1.077,3.26,z+1.336),(3.41,2.576,z+1.59),
        (4.42,1.339,z+1.704),(4.239,.148,z+1.693),(3.69,-.693,z+1.36)],.854,(0,1,.3))

def support(g,long):
    g.start('FrontGlove' if long else 'SupportGlove')
    if long:
        x=25.21
        hand(g,[(x-9.34,-7.827,-9.122,2.611,2.635),(x-7.586,-6.722,-8.013,3.368,3.376),
            (x-5.32,-5.07,-6.24,3.525,3.376),(x-3.292,-4.442,-5.474,2.924,3.166),
            (x-.37,-3.737,-4.889,2.478,2.517),(x+1.84,-3.067,-4.747,2.622,2.032),
            (x+3.641,-2.56,-4.91,2.307,1.824)],-1)
        for i in range(4):
            u=x+3.845-i*1.919
            finger(g,[(u,-4.251,-4.07),(u+.076,-2.86,-5.374),(u+.161,-.96,-5.985),
                      (u+.22,1.599,-5.696),(u+.27,3.36,-4.103),(u+.34,3.687,-2.06+i*.117)],
                      .996-.044*i,(0,-1,-1),c='354042')
        sweep(g,[(x-7.2,-6.57,-7.34,2.24,2.63),(x-4.84,-5.84,-4.542,2.181,2.11),
                 (x-3.874,-4.624,-2.26,1.863,1.784),(x-1.464,-4.134,-1.377,.97,1.144)],'23343f','Glove',24,3)
        finger(g,[(x-6.355,-6.041,-6.753),(x-5.16,-5.767,-4.237),(x-3.585,-5.224,-1.714),
              (x-.215,-4.284,-.151),(x+2.86,-3.984,.417),(x+4.495,-3.684,.901)],
              1.182,(0,-1,.7),True,'45504c')
    else:
        hand(g,[(-8.967,-8.051,-11.415,2.622,2.955),(-7.506,-7.157,-10.723,3.28,3.12),
            (-5.26,-5.881,-9.14,3.023,3.511),(-3.234,-5.191,-8.441,2.391,3.735),
            (-1.575,-4.344,-7.863,1.868,3.962),(.967,-4.317,-7.188,1.497,3.314),
            (1.869,-4.242,-6.71,1.289,2.917)],-1)
        for i in range(4):
            h=-5.27-1.616*i
            finger(g,[(-.712,-4.667,h-.572),(.97,-4.361,h-.18),(2.684,-3.31,h),
               (3.793,-1.72,h+.074),(3.965,.364,h-.109),(3.29,1.942,h-.266)],.842-.052*i,(0,-1,-.2))
        sweep(g,[(-6.81,-6.231,-9.17,2.465,2.71),(-4.977,-4.897,-6.949,2.245,2.147),
                 (-4.027,-4.721,-5.03,1.625,1.719),(-1.12,-4.033,-3.613,1.133,1.43)],'223341','Glove',24,3)
        finger(g,[(-5.43,-5.504,-8.21),(-4.17,-5.257,-5.33),(-2.433,-4.68,-3.314),
               (.726,-3.992,-2.797),(2.714,-3.362,-2.452),(4.77,-2.851,-2.321)],
               1.101,(-.5,-1,.81),True,'394850')

def load_hand(g,long):
    # Relative to the magazine's grasp point. Its root travels with the magazine only
    # between catch and seat, allowing the palm to withdraw in a different direction.
    g.start('LoadRifle' if long else 'LoadPistol')
    hand(g,[(-6.677,-7.288,-7.116,2.472,2.791),(-5.226,-6.103,-6.137,3.282,3.165),
        (-3.79,-5.23,-4.367,3.059,3.739),(-2.009,-4.235,-3.12,2.507,3.791),
        (.6,-3.921,-2.491,1.952,3.568),(2.728,-3.291,-1.93,1.718,3.369),
        (3.276,-3.051,-1.572,1.049,2.82)],-1)
    w=4.576 if long else 2.846
    for j in range(4):
        z=.824-1.612*j
        dx=-j*.042 if not long else -z*.277
        finger(g,[(-.1,-4.281,z-.971),(w*.59+dx,-3.718,z-.132),(w+dx,-2.803,z+.197),
            (w+.837+dx,-1.01,z+.162),(w+.754+dx,1.064,z+.058),(w-.086+dx,2.293,z-.077),
            (w-1.653+dx,2.541,z-.144)],.89-j*.045,(0,-1,0))
    sweep(g,[(-5.61,-5.742,-5.9,2.53,2.61),(-4.014,-4.627,-3.362,2.18,2.209),
             (-3.442,-4.241,-1.069,2.01,1.73),(-2.137,-3.599,1.38,1.057,1.235)],BACK,'Glove',26,4)
    finger(g,[(-4.01,-5.597,-4.635),(-4.531,-4.666,-2.1),(-3.724,-3.88,-.16),
        (-2.459,-3.251,1.683),(-1.465,-2.882,3.248),(-.634,-2.542,4.18)],1.188,(0,-1,1),True,'48534d')

def throwing(g):
    g.start('CastGlove')
    hand(g,[(-8.079,5.342,-6.12,2.661,2.796),(-6.573,4.45,-4.895,3.41,3.123),
        (-4.635,3.592,-3.252,3.271,4.258),(-2.028,3.805,-1.811,2.613,4.211),
        (-.28,4.142,-1.021,1.731,3.836),(.98,4.385,-.416,1.29,3.331),
        (1.819,4.052,-.288,.906,2.684)],1)
    for j in range(4):
        h=2.31-1.717*j
        finger(g,[(-1.21,4.736,h-.791),(.941,4.51,h-.117),(2.773,3.683,h+.06),
            (4.181,1.983,h+.205),(4.416,-.344,h+.072),(3.617,-2.29,h-.383)],.931-.048*j,(0,1,.164))
    sweep(g,[(-6.09,3.328,-4.31,2.497,2.093),(-5.944,2.317,-1.813,2.696,2.32),
          (-5.339,.481,-.239,2.26,1.916),(-4.329,-1.713,.773,1.314,1.449)],BACK,'Glove',24,3)
    finger(g,[(-6.77,2.021,-2.45),(-5.783,-1.267,-.061),(-4.482,-3.39,1.822),
        (-1.566,-4.112,2.692),(1.149,-4.189,2.733),(2.444,-3.474,2.62)],1.141,(0,-.64,1),True,'4d5653')
    # Open follow-through pose. Digit lengths taper toward the little finger.
    g.start('ReleaseGlove')
    hand(g,[(-8.079,5.342,-6.12,2.661,2.796),(-6.573,4.45,-4.895,3.41,3.123),
        (-4.367,3.777,-2.723,2.754,3.986),(-2.326,3.417,-1.373,2.263,4.276),
        (-.22,3.02,.016,1.85,4.085),(1.57,2.803,.85,1.387,3.693),
        (2.23,2.819,1.27,1.122,3.266)],1)
    for j in range(4):
        z=3.748-j*1.822
        l=[8.06,8.733,7.493,5.9][j]
        finger(g,[(.181,3.481,z-.511),(2.511,3.061,z+.34),(l*.583,2.52,z+.89-.31*j),
             (l*.89,1.937,z+1.532-.653*j),(l+1.411,1.004,z+1.27-.882*j)],.917-.052*j,(0,1,.144))
    sweep(g,[(-5.848,3.127,-3.928,2.896,2.614),(-4.671,2.111,-1.717,2.412,2.037),
             (-3.72,.47,.102,1.873,1.761),(-2.163,-2.217,2.467,1.264,1.314)],BACK,'Glove',24,3)
    finger(g,[(-5.17,1.46,-2.41),(-4.38,-.63,.636),(-2.01,-2.31,2.417),(.081,-3.486,3.147),(2.328,-3.684,3.628)],
           1.123,(0,-.74,1),True)

def charm(g):
    g.start('CharmGlove')
    hand(g,[(-6.872,5.916,-5.981,2.655,2.758),(-5.117,4.665,-4.694,3.271,3.219),
        (-3.687,4.014,-3.596,3.264,3.626),(-1.89,3.55,-2.014,2.981,3.431),
        (-.365,3.674,-1.053,2.368,3.232),(1.278,3.313,-.262,1.781,3.14),
        (1.921,3.007,.061,1.622,2.738)],1)
    finger(g,[(-4.18,3.058,-2.786),(-3.044,2.34,-.475),(-2.428,1.441,1.203),
           (-1.737,.873,2.276),(-1.268,.468,3.042)],1.112,(-1,0,0),True,'46534d')
    for j in range(4):
        h=2.597-1.636*j
        finger(g,[(2.29,4.47,h-1.884),(2.667,2.397,h-.66),(2.326,.58,h+.16),
               (1.781,-1.279,h+.081),(1.214,-2.54+.22*j,h-.214)],.875-.048*j,(1,0,0))

def build(g):
    for s in (-1,1):forearm(g,s)
    for long in (False,True):
        trigger(g,long)
        support(g,long)
        load_hand(g,long)
    throwing(g)
    charm(g)
