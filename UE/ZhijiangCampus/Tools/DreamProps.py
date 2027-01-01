"""Generate the local first-person props and storm set as centimetre-space meshes.
Run inside CampusEnvironment.ps1. No level data or source photograph is modified.
Coordinates are +X forward, +Y right, +Z up in the camera's local space.
"""
from __future__ import annotations
import os, sys, math, struct, random, collections, argparse
from math import sin,cos,pi,radians,sqrt
from pathlib import Path
import numpy as np
from functools import lru_cache
root=Path(os.environ.get('campus_root',Path(__file__).resolve().parents[3]))
out=Path(os.environ.get('campus_build',root/'.review-build'/'Campus'))/'Export'
out.mkdir(parents=True,exist_ok=True)
rng=random.Random(190704)
a=np.asarray
X,Y,Z=np.eye(3)
O=np.zeros(3)
TAU=pi*2
def norm(v):
    return v/max(1e-10,np.linalg.norm(v))
def vec(p):return np.array(p,'d')
def rot(axis,degrees):
    u=norm(vec(axis));c=cos(radians(degrees));s=sin(radians(degrees))
    return c*np.eye(3)+(1-c)*np.outer(u,u)+s*a([[0,-u[2],u[1]],[u[2],0,-u[0]],[-u[1],u[0],0]])
def angle(yaw=0,pitch=0,roll=0):
    return rot(Z,yaw)@rot(Y,-pitch)@rot(X,roll)
def basis(direction,up=Z):
    x=norm(vec(direction));y=norm(np.cross(up if abs(x@up)<.996 else Y,x))
    return np.stack([x,y,np.cross(x,y)],axis=1)
def rgb(value):
    if isinstance(value,str):
        v=vec(bytes.fromhex(value) if False else list(bytes.fromhex(value)))/255.
        return np.where(v<=.04045,v/12.92,((v+.055)/1.055)**2.4)
    if isinstance(value,(int,float)):return vec([value]*3)
    return vec(value)
models=collections.OrderedDict()
def start(name):
    global geom
    assert name not in models,name
    geom=models[name]=collections.defaultdict(list)
def surface(mat,col,vertices,triangles,normals=None,uv=None):
    pos=vec(vertices); idx=np.array(triangles,np.int32).reshape(-1,3)
    if normals is None:
        normals=np.zeros_like(pos)
        v1,v2,v3=pos[idx.T]
        raw=np.cross(v2-v1,v3-v1)
        for k in idx.T:np.add.at(normals,k,raw)
    normals=vec(normals)
    if normals.ndim==1:normals=np.tile(normals,(len(pos),1))
    normals/=np.maximum(1.e-10,np.linalg.norm(normals,axis=1))[:,None]
    if uv is None:
        if mat in ('Parker','Oxide','SilkSteel'):
            uv=pos@a([[.056,.009],[.013,.083],[-.016,-.105]])
        elif mat=='Bamboo':
            uv=pos@a([[.139,.01],[.15,.006],[.001,.052]])
        elif mat in ('Grip','Glove','Ripstop','Cloth'):
            uv=pos@a([[.135,.058],[.087,.144],[.08,-.137]])
        else:uv=pos@a([[.39,.12],[.17,.34],[.13,-.36]])
    # UE fronts use clockwise vertex order.
    v1,v2,v3=pos[idx.T];ab=np.cross(v2-v1,v3-v1)
    ok=np.linalg.norm(ab,axis=1)>1e-8
    flip=(ab*normals[idx[:,0]]).sum(axis=1)>0
    idx[flip]=idx[flip,::-1]
    idx=idx[ok]
    if len(idx):
        tint=np.broadcast_to(rgb(col),pos.shape).copy()
        geom[mat].append((np.column_stack((pos,normals,uv,tint)),idx))
def grid(w,h,loop=False):
    i=(np.arange(h-1)[:,None]*w+np.arange(w if loop else w-1)[None,:]).flatten()
    j=i+1
    if loop:j=np.where(j%w==0,j-w,j)
    return np.concatenate([np.stack([i,j,i+w],1),np.stack([i+w,j,j+w],1)])
def quad(mat,col,v,n,uv=None):
    surface(mat,col,v,[(0,1,2),(0,2,3)],n,uv if uv is not None else [(0,1),(1,1),(1,0),(0,0)])
def face(mat,col,pts,n):
    t=[[0,k,k+1] for k in range(1,len(pts)-1)]
    surface(mat,col,pts,t,n)
identity=np.eye(3)
def box(p,size,c='353d42',m='Parker',b=.038,r=identity,edge=1.095):
    """Chamfer all 12 edges, independently shaded bevel highlights."""
    p=vec(p);h=vec(size)*.5;b=min(b,min(h)*.84)
    pts=[];nn=[];tt=[];cc=[]
    def f(v,d,q=1.):
        off=len(pts);pts.extend(v);nn.extend([d]*len(v));cc.extend([rgb(c)*q]*len(v))
        tt.extend([[off,off+k,off+k+1] for k in range(1,len(v)-1)])
    for i in range(3):
        j,k=(i+1)%3,(i+2)%3
        for s in (-1,1):
            axis=identity[i]*s
            f([axis*h[i]+identity[j]*a*(h[j]-b)+identity[k]*d*(h[k]-b) for a,d in ((-1,-1),(1,-1),(1,1),(-1,1))],axis)
            if b>0:
                for z in (-1,1):
                    other=identity[j]*z
                    f([axis*(h[i]-b*u)+other*(h[j]-b*(1-u))+identity[k]*q*(h[k]-b) for q,u in ((-1,0),(-1,1),(1,1),(1,0))],norm(axis+other),edge)
    if b>0:
        for i in (-1,1):
            for j in (-1,1):
                for k in (-1,1):
                    s=vec((i,j,k))
                    f([s*(h-b+b*e) for e in identity],norm(s),edge)
    uv=None
    normals=vec(nn)
    if m in ('Parker','Oxide','SilkSteel','Grip'):
        # Project each plane independently so the back plate and the top
        # of the slide both have full texel density. Brush along the part.
        local=vec(pts)
        major=np.argmax(np.abs(normals),axis=1)
        u=np.where(major==0,local[:,1],local[:,0])
        v=np.where(major==2,local[:,1],local[:,2])
        uv=np.stack([u,v],axis=1)/(5.8 if m=='Grip' else 11.5)+p@a([[.031,.012],[.012,.067],[.025,-.107]])
        if b>=.035 and m!='Grip':
            # Roll specular highlights around bevels without rounding the flats.
            rounded=np.sign(local)*np.maximum(np.abs(local)-(h-b),0.)/b
            normals=.23*normals+.77*rounded
            edge_mask=(np.sum(np.abs(vec(nn))>.01,axis=1)>1)[:,None]
            cc=vec(cc)+edge_mask*vec((.028,.031,.034))
    surface(m,cc,vec(pts)@r.T+p,tt,normals@r.T,uv)
def tube(p,q,rad,c='31363a',m='Parker',n=16,r2=None,lip=.015,cap=True):
    p=vec(p);q=vec(q);d=q-p;le=np.linalg.norm(d)
    if le<1e-4:return
    if r2 is None:r2=rad
    B=basis(d)
    unwrap=m in ('Parker','Oxide','SilkSteel','Grip') and rad>.18
    t=np.arange(n+int(unwrap))*TAU/n
    side=np.column_stack((np.cos(t),np.sin(t)))@B[:,1:].T
    b=min(lip,rad*.45,r2*.45,le*.4)
    u=d/le
    prof=[(0,rad-b),(b,rad),(le-b,r2),(le,r2-b)] if b else [(0,rad),(le,r2)]
    rows=[(p+u*x+side*r) for x,r in prof]
    for j in range(len(rows)-1):
        dx=prof[j+1][0]-prof[j][0];dr=prof[j+1][1]-prof[j][1]
        normal=side*dx-dr*u
        uv=None
        if unwrap:
            pitch=5.8 if m=='Grip' else 11.5
            distance=np.repeat([prof[j][0],prof[j+1][0]],len(t))
            turns=max(1,round(pi*(rad+r2)/pitch))
            uv=np.stack([distance/pitch,np.tile(t*turns/TAU,2)],axis=1)
        surface(m,rgb(c)*(1.12 if dr and b else 1.),np.concatenate(rows[j:j+2]),grid(len(t),2,not unwrap),np.tile(normal,(2,1)),uv)
    if cap:
        face(m,c,rows[0][:n],-u);face(m,c,rows[-1][:n],u)
def segment(p,q,w,d,c,m='Parker',b=.035):
    p,q=vec(p),vec(q)
    box((p+q)*.5,(np.linalg.norm(q-p),w,d),c,m,b,basis(q-p))
def loft(rows,c,m='Cloth',n=18,up=Z,exponent=1.,pleats=0,ringtone=0):
    """Cross sections on a bent centreline for curved glove fingers, straps and sleeves."""
    pts=[];axis=[];uv=[];cl=[];v=0
    for k,(x,y,z,w,h,*rest) in enumerate(rows):
        p=vec((x,y,z));d=vec(rows[min(k+1,len(rows)-1)][:3])-vec(rows[max(k-1,0)][:3])
        bt=basis(d,up) if not axis else basis(d,axis[-1][:,2])
        if rest:bt=bt@rot(X,rest[0])
        axis.append(bt)
        if k:v+=np.linalg.norm(p-vec(rows[k-1][:3]))
        for i in range(n):
            t=i*TAU/n
            def curve(x):return math.copysign(abs(x)**exponent,x)
            a0=1+pleats*(.64*sin(t*5+k*1.5)+.36*cos(7*t-k*1.11))
            b0=ringtone*sin(4.1*k+2*t)
            pts.append(p+bt[:,1]*(w*curve(cos(t))*a0)+bt[:,2]*(h*curve(sin(t))*a0))
            uv.append((t*(w+h)*.19,v*.33))
            cl.append(rgb(c)*(1+b0))
    surface(m,cl,pts,grid(n,len(rows),True),uv=uv)
    face(m,c,pts[:n],-axis[0][:,0]);face(m,c,pts[-n:],axis[-1][:,0])
def oval(p,radii,c,m='Cloth',n=16,h=10,R=identity):
    polar=np.arange(h+1)*pi/h
    ang=np.arange(n)*TAU/n
    x=np.outer(np.sin(polar),np.cos(ang));y=np.outer(np.sin(polar),np.sin(ang));z=np.outer(np.cos(polar),np.ones(n))
    v=np.stack([x,y,z],axis=2).reshape(-1,3)
    surface(m,c,(v*radii)@R.T+p,grid(n,h+1,True),(v/radii)@R.T)
def ring(p,r,t,c,m='Parker',R=identity,n=32,s=6):
    v=[];normals=[]
    for i in range(n+1):
        e=vec((0,cos(i*TAU/n),sin(i*TAU/n)))
        for j in range(s):
            N=e*cos(j*TAU/s)+X*sin(j*TAU/s);v.append(R@(e*r+N*t)+p);normals.append(R@N)
    surface(m,c,v,grid(s,n+1,True),normals)
def emboss(p,chars,k,c='d8d2b5',m='Print',normal=-1,R=identity):
    # Stamped serials, match marks and optical warning labels.
    lines=[(0,2,1,2),(0,2,0,1),(1,2,1,1),(0,1,1,1),(0,1,0,0),(1,1,1,0),(0,0,1,0),
           (0,2,1,0),(0,0,1,2),(0,1,.5,2),(.5,2,1,1),(.5,0,.5,2),(0,2,1,1),(1,1,0,0)]
    gs=['012456','25','02346','02356','1235','01356','013456','025','0123456','012356']
    glyph={str(i):list(map(int,g)) for i,g in enumerate(gs)}
    glyph.update({'-':[3],'Z':[0,8,6],'J':[2,5,6,4],'A':[9,10,3,4,5],'K':[1,4,5,8],'M':[1,2,4,5,12,10],
            'N':[1,4,7,2,5],'R':[0,1,2,3,4,7],'S':[0,1,3,5,6],'F':[0,1,3,4],'V':[7,2,5],'I':[11,0,6],'C':[0,1,4,6],'B':[1,4,0,3,6,2,5],'X':[7,8],'T':[0,11],'L':[1,4,6],'P':[0,1,2,3,4]})
    for j,ch in enumerate(chars):
        for i in glyph.get(ch,[]):
            x,y,u,v=lines[i]
            def pos(a,b):return vec(p)+R@vec((-normal*k*(j*1.53+a),0,k*b))
            segment(pos(x,y),pos(u,v),k*.092,k*.119,c,m,0)
def serrate(x0,step,num,side,width,z0,z1,c='161d23',slope=.12):
    for i in range(num):
        x=x0+step*i
        segment((x,side*width,z0),(x+slope,side*width,z1),.038,abs(step)*.53,c,'Oxide',.006)


iron='454c50';black='202529';deep='13171b';ash='333b41';ti='92999b';tin='626d72';brass='b38753'
rubber='2b3032';palm='383b39';cloth='303638';fold='51524d';thread='96866a';cuff='403f36'
def wire(points,r,c,m='Cloth',n=6):
    for p,q in zip(points,points[1:]):tube(p,q,r,c,m,n=n,lip=0,cap=False)
def button(x,y,z,direction=Y,r=.24,c=iron):
    p=vec((x,y,z));d=vec(direction)
    tube(p-d*.04,p+d*.052,r,c,'Parker',14)
    tube(p+d*.049,p+d*.065,r*.49,deep,'Oxide',6)
    tube(p+d*.065,p+d*.067,r*.28,'545961','Oxide',6)
def hands():
    import GloveRig
    GloveRig.build(sys.modules[__name__])

def pistol(id):
    compact=id==0
    top='34465b' if compact else 'c5c9cf'
    bottom='2c3032' if compact else '4b3b2a'
    n=-4.18 if compact else -4.86
    f=12.88 if compact else 16.4
    w=1.557 if compact else 1.67
    # Receiver, undercut, raised beavertail, palm swell.
    start('Kite' if compact else 'Rook')
    box(((n+f)/2+.26,0,-1.57),(f-n-.71,3.09,1.45),bottom,'Grip',.22)
    box((-1.19,0,-1.99),(5.83,3.55,1.81),bottom,'Grip',.36)
    box((-.612,0,-6.663),(10.41,3.08,4.126),bottom,'Grip',.384,angle(0,78))
    box((-1.633,0,-10.81),(4.89,3.494,.755),black,'Grip',.219,angle(0,-4))
    import WeaponDetail as hard
    hard.receiver(sys.modules[__name__],compact)
    for s in (-1,1):
        box((-.7,s*1.57,-6.42),(8.57,.235,2.92),rubber,'Grip',.083,angle(0,77))
        for j in range(9):
            box((.028-.211*j,s*1.7,-3.47-j*.74),(.26,.135,2.59),'232323','Grip',.045,angle(0,77))
        box((.535,s*1.641,-1.52),(3.46,.257,.62),tin,'Parker',.081)
        for j in range(5):
            box((-.729+j*.43,s*1.807,-1.479),(.165,.041,.44),black,'Oxide',.02)
        for u in (-2.1,3.17):button(u,s*1.53,-1.64,Y*s)
        box((8.23,s*1.426,-1.95),(5.67,.346,.793),black,'Grip',.07)
        for j in range(5):box((6.59+j*1.21,0,-2.55),(.716,3.11,.44),iron,'Parker',.066)
    # Distinct magazine animated during the reload.
    start('KiteMag' if compact else 'RookMag')
    box((-.986,0,-7.32),(9.72,2.316,3.01),'3a4042','Parker',.123,angle(0,78))
    box((-1.91,0,-11.743),(5.33,3.537,1.233),'1a2022','Grip',.145,angle(0,-4))
    box((-2,0,-12.262),(5.49,3.632,.455),'5a6060' if compact else '9e734c','Oxide',.094,angle(0,-4))
    hard.magazine(sys.modules[__name__],False,compact)
    # Upper housing, extractor, venting, sights, front brake.
    start('KiteSlide' if compact else 'RookSlide')
    if compact:
        box(((n+f)/2,0,.27),(f-n,2*w,2.673),top,'Parker',.261)
        box(((n+f)/2,0,1.455),(f-n-.35,2*w-.58,.608),top,'Parker',.18)
    else:
        # Deep polished shoulders step down to the lightened front half.
        box(((n+f)/2,0,.227),(f-n,2*w,2.51),top,'SilkSteel',.42)
        box(((n+f)/2,0,1.363),(f-n-.41,2.26,.79),'969fa2','SilkSteel',.207)
        for side in (-1,1):
            box((.54,side*1.63,.18),(10.58,.27,1.82),'7d888c','SilkSteel',.132)
            box((.47,side*1.775,-.502),(10.31,.047,.084),'d6ad65','Parker',.018)
            for j in range(5):
                box((7.33+1.39*j,side*1.665,.438),(.928,.112,.789),deep,'Oxide',.047,angle(0,-21))
                box((7.33+1.39*j,side*1.724,.44),(.47,.046,.493),brass,'Parker',.015,angle(0,-21))
    box(((n+f)*.5,0,-.831),(f-n+.016,2*w+.024,.198),deep,'Oxide',.045)
    for s in (-1,1):
        serrate(n+.92,.46,9,s,w if compact else 1.766,-.43,1.073,deep,.41 if compact else -.056)
        serrate(f-3.46,.432,6,s,w,-.519,1.29,tin if not compact else '232931',.32 if compact else -.056)
        box((6.845,s*w,.114),(5.334,.074,.873),black if compact else '727578','Oxide',.035)
        emboss((4.565 if s==-1 else 8.955,s*(w+.043),-.072),'K-17' if compact else 'R-45',.172,'bcc1bc' if compact else '363939','Print',s)
        if compact:
            box((n+1.367,s*.81,2.137),(1.438,.878,.849),black,'Oxide',.078)
            tube((n+.62,s*.84,2.159),(n+.595,s*.84,2.159),.108,'9cd9a7','Glow',12,lip=.003)
            for j in range(3):box((n+.62,s*(.52+.21*j),1.921),(.024,.11,.058),tin,'Parker',.007)
        else:
            for j in range(6):box((f-7+j*.49,s*.634,1.76),(.287,.819,.06),black,'Oxide',.023,angle(15*s))
    # Rear plate inset with serrations and two fasteners.
    box((n-.046,0,.326),(.22,2.263,2.023),'292e32','Oxide',.11)
    for k in range(6):box((n-.164,0,-.387+k*.259),(.039,1.786,.119),'4d5152','Parker',.013)
    button(n-.2,0,.53,-X,.224)
    box((f-.991,0,2.055),(.936,.56,.771),deep,'Parker',.061)
    tube((f-1.46,0,2.189),(f-1.53,0,2.189),.127,'ef5e27','Glow',16,lip=.006)
    box((3.25,.421,1.749),(4.86,2.058,.104),'161b1c','Oxide',.041)
    box((3.263,.43,1.795),(4.298,1.805,.088),tin,'Parker',.033)
    for s in (-1,1):
        box((3.183,s*1.152,1.775),(4.97,.133,.087),iron,'Parker',.034)
        if compact:box((8.241,s*.787,1.754),(3.39,.259,.061),ash,'Parker',.022)
    for i in range(3):
        box((n+2.58+i*.638,0,1.764),(.299,1.337,.049),black,'Parker',.019)
    hard.slide(sys.modules[__name__],n,f,w,compact)
    if not compact:
        box((n-.323,0,-.426),(.985,.548,1.268),black,'Parker',.108,angle(0,-28))
        tube((n-.816,-.39,-.036),(n-.816,.39,-.036),.459,iron,'Parker',12)
def rail(start,end,height,wide=2.15,step=.962):
    box(((start+end)*.5,0,height-.14),(end-start,wide*.71,.648),ash,'Parker',.091)
    for x in np.arange(start+.25,end-.128,step):
        box((x,0,height+.17),(step*.608,wide,.422),iron,'Parker',.079)
def optical(x,h,scope):
    # Open aperture and front and rear lens rings. View moves into the etched reticle.
    body='353a3c' if scope else '35393a'
    box((x,0,3.649),(6.522,4.836,1.02),body,'Oxide',.124)
    box((x,0,4.247),(4.836,3.97,1.12),ash,'Parker',.166)
    for side in (-1,1):
        for d in (-2.1,2.1):button(x+d,side*2.43,3.78,Y*side,.386)
    if scope:
        # The saddle, throw lever and turret feet must stay outside the clear aperture.
        box((x,0,4.986),(4.971,3.313,1.074),black,'Parker',.165)
        for s in (-1,1):
            box((x,1.544*s,5.286),(3.28,.62,1.534),iron,'Oxide',.122,rot(X,s*-21))
            for j in range(4):box((x-.961+.63*j,1.729*s,4.939),(.146,.278,.658),deep,'Grip',.035)
        for u,r,l in ((-5.876,2.491,.446),(-5.563,2.557,1.839),(-3.71,2.316,.56),(-3.21,2.22,5.1),(2.04,2.45,.71),(2.7,2.61,2.7),(5.29,2.735,1.036)):
            tube((x+u,0,h),(x+u+l,0,h),r,body,'Parker',44,lip=.08,cap=False)
        tube((x-5.867,0,h),(x+6.3,0,h),2.029,deep,'Oxide',44,lip=0,cap=False)
        for j in range(2):
            ring((x-5.846+j*.334,0,h),2.258,.253,black,'Grip',n=44,s=10)
        for i in range(42):
            t=i*TAU/42
            box((x-4.632,cos(t)*2.562,h+sin(t)*2.562),(1.451,.183,.212),iron,'Parker',.038,rot(X,math.degrees(t)))
        ring((x+6.23,0,h),2.362,.319,iron,'Parker',n=42,s=8)
        for side in (-1,1):
            tube((x,side*2.113,h),(x,side*3.437,h),1.12,ash,'Parker',24)
            tube((x,side*2.903,h),(x,side*3.479,h),1.246,tin,'Parker',20)
            button(x,side*3.503,h,Y*side,.647)
        tube((x,0,h+2.113),(x,0,h+3.04),1.12,iron,'Parker',22)
        tube((x,0,h+2.432),(x,0,h+2.992),1.241,black,'Grip',22)
        for i in range(18):
            t=i*TAU/18
            tube((x+1.247*cos(t),1.247*sin(t),h+2.48),(x+1.247*cos(t),1.247*sin(t),h+2.911),.064,iron,'Parker',6)
        lens=x+2.84;rad=2.02
    else:
        h1=h-2.07
        box((x,0,h1),(4.714,5.567,.653),body,'Parker',.121)
        for s in (-1,1):
            box((x,s*2.49,h+.12),(2.832,.557,4.704),body,'Parker',.127,rot(X,s*4))
            box((x-1.172,s*2.563,h-.053),(.609,.484,4.151),black,'Oxide',.071,rot(X,s*4))
            button(x-.11,s*2.826,h-.378,Y*s,.536)
            segment((x,s*2.32,h+2.207),(x,s*1.714,h+2.822),2.954,.531,body,'Parker',.088)
        box((x,0,h+2.749),(2.983,3.826,.566),body,'Parker',.13)
        box((x-1.311,0,h+2.631),(.307,3.859,.221),black,'Oxide',.055)
        box((x-2.387,0,h1-.104),(.273,4.754,1.024),black,'Grip',.084)
        for j in (-1,0,1):
            tube((x-2.424,j*.956,h1-.12),(x-2.63,j*.956,h1-.12),.292,iron,'Grip',14)
            box((x-2.653,j*.956,h1-.12),(.012,.306,.057),'c8c6aa','Print',.002)
        box((x-2.654,.956,h1-.12),(.013,.057,.306),'c8c6aa','Print',.002)
        lens=x;rad=2.214
    if scope:
        pts=[(lens,rad*cos(i*TAU/42),h+rad*sin(i*TAU/42)) for i in range(42)]
        face('Optic','457da4',pts,-X)
    else:quad('Optic','378883',[(lens,-2.236,h-1.756),(lens,2.236,h-1.756),(lens,2.132,h+2.463),(lens,-2.132,h+2.463)],-X)
    import WeaponDetail as hard
    hard.sight(sys.modules[__name__],x,h,scope)
def rifle(id):
    marks=id==1
    metal='73634a' if marks else '393f42'
    grip='464537' if marks else '292e2e'
    end=49.6 if marks else 40.74
    stock='Dusk' if marks else 'Reed'
    start(stock)
    # Butt pad, stock and cheek comb, hidden beneath the camera when aiming.
    tube((-20.05,0,-.26),(-4,0,-.26),1.74,ash,'Parker',24)
    box((-13.671,0,-1.625),(14.7,4.31,4.71),grip,'Grip',.612,angle(0,3))
    box((-18.531,0,-4.94),(4.173,4.04,12.26),grip,'Grip',.53,angle(0,10))
    box((-20.741,0,-4.561),(1.49,4.649,12.91),deep,'Grip',.312,angle(0,10))
    segment((-17.21,0,-9.61),(-7.575,0,-2.5),3,1.242,grip,'Grip',.142)
    for s in (-1,1):
        box((-13.461,2.14*s,-1.37),(10.267,.457,2.803),'323734','Grip',.22)
        for i in range(6):box((-17.486+i*.753,2.397*s,-1.626),(.403,.124,1.42),deep,'Grip',.049,angle(0,19))
    # Receiver and steel handguard. Three distinct finishes.
    box((6.173,0,.277),(22.22,4.99,4.65),metal,'Parker',.402)
    box((5.66,0,1.98),(21.15,4.6,1.48),metal,'Parker',.348)
    box((6.478,0,-2.595),(21.11,4.548,2.237),grip,'Grip',.249)
    box((11.65,0,-4.373),(9.322,5.102,2.649),metal,'Parker',.243,angle(0,4))
    box((-.73,0,-8.84),(10.49,3.37,4.07),black,'Grip',.455,angle(0,72))
    box((-2.358,0,-13.597),(4.657,3.392,1.131),grip,'Grip',.167,angle(0,-8))
    # Ribbed side inlays and a softly chamfered rubber heel on the rear grip.
    for side in (-1,1):
        box((-.736,side*1.712,-8.982),(8.47,.274,3.493),'242729','Grip',.123,angle(0,72))
        box((-.724,side*1.86,-8.87),(7.613,.154,2.781),'1b2225','Oxide',.068,angle(0,72))
        for j in range(13):
            box((-1.83+.171*j,side*1.947,-12.12+.523*j),(.198,.113,2.64),'333d3d','Grip',.055,angle(0,70))
        button(-1.99,side*1.822,-12.755,Y*side,.271)
    box((-2.413,0,-14.136),(4.604,3.38,.456),deep,'Grip',.184,angle(0,-8))
    tube((-5.42,0,.716),(-3.95,0,.716),1.861,ash,'Parker',24)
    box((-5.027,0,1.912),(1.229,6.747,1.01),black,'Parker',.131)
    for s in (-1,1):
        for i in range(5):
            box((-5.66,(1.566+.37*i)*s,1.924),(.126,.189,.63),'434643','Parker',.041)
        button(-5.452,s*1.196,-.019,-X,.337)
        box((10.468,s*2.521,.623),(9.354,.336,1.776),'222627','Oxide',.145)
        box((10.4,s*2.683,.722),(8.393,.156,1.306),'5f696d','Parker',.071)
        box((9.693,s*2.784,.691),(5.443,.072,1.024),'282d2e','Parker',.029)
        tube((5.81,s*2.86,-.29),(14.436,s*2.86,-.29),.142,iron,'Parker',10)
        for i in (-2.56,2.343,15.29):button(i,s*2.532,.162,Y*s,.331)
        button(1.149,s*2.367,-2.227,Y*s,.646)
        segment((1.28,s*2.761,-2.25),(-.368,s*2.761,-1.526),.56,.5,black,'Parker',.088)
        for i in range(3):box((.03+i*.421,2.567*s,-1.22),(.15,.054,.273),'c64c36' if i else 'ceb985','Print',.015)
        emboss((7.883 if s==-1 else 14.98,s*2.58,-4.989),'ZJ M-41' if marks else 'ZJ R-16',.238,'ccb488' if marks else 'cdd1c8','Print',s)
        emboss((-3.092 if s==-1 else 4.652,s*2.529,1.356),'ZJ-1907',.151,'cbc5a5','Print',s)
    # Slotted handguards with recessed lips and underlying forend.
    tube((15.2,0,.21),(end+2.9,0,.21),1.56,black,'Parker',22)
    e=end-5.7
    box(((e+16.)*.5,0,-.312),(e-16.,5.431,5.621),metal,'Parker',.589)
    for s in (-1,1):
        for z in (-1.394,.567):
            for i in range(7 if marks else 5):
                x=18.26+i*3.249
                box((x,2.73*s,z),(2.552,.102,1.184),tin if marks else '545b59','Parker',.048)
                box((x,2.791*s,z),(2.263,.076,.901),deep,'Oxide',.034)
        for i in range(3):button(e-.713,s*2.74,-1.62+i*1.43,s*Y,.261)
        box(((e+16)*.5,2.208*s,1.978),(e-16,.836,.85),grip,'Parker',.159,rot(X,45))
    for v in (16.587,e-1.628):
        box((v,0,-.32),(.677,5.91,5.98),ash,'Parker',.295)
    box((23.23,0,-3.485),(9.726,3.416,1.326),grip,'Grip',.212)
    for i in range(11):box((19.132+i*.854,0,-4.079),(.422,2.727,.26),black,'Grip',.08)
    rail(-3.72,e,2.803)
    for u,l,rad in ((e,.92,1.982),(e+1.1,.466,1.751),(end-1.19,1.474,1.82),(end+.45,1.91,1.446)):
        tube((u,0,.24),(u+l,0,.24),rad,ash,'Parker',22)
    if marks:
        tube((end+1.39,0,.24),(end+14.616,0,.24),2.351,iron,'Parker',36,lip=.139)
        for j in range(9):
            ring((end+1.992+j*.594,0,.24),2.341,.083,black,'Parker')
        for j in range(4):ring((end+12.789+j*.443,0,.24),2.307,.081,black,'Parker')
        end+=14.6
    else:
        tube((end,0,.24),(end+4.328,0,.24),1.477,black,'Parker',24)
        for s in (-1,1):
            for i in range(3):box((end+.721+i*1.154,1.458*s,.239),(.657,.171,1.151),'0b0c0c','Oxide',.084)
        end+=4.34
    tube((end-.26,0,.24),(end+.11,0,.24),1.03,deep,'Oxide',24)
    optical(5.96 if marks else 6.787,7.781 if marks else 6.46,marks)
    import WeaponDetail as hard
    hard.long_body(sys.modules[__name__],marks)
    start(stock+'Mag')
    box((12.352,0,-8.472),(8.,3.781,7.164),grip,'Grip',.36,angle(0,7))
    box((13.993,0,-14.563),(8.015,3.753,8.435),grip,'Grip',.359,angle(0,18))
    for s in (-1,1):
        for j in range(5):
            box((11.884+1.217*j,s*1.897,-14.964+.395*j),(5.84,.174,.884),
                '242a2a' if j%2 else '202628','Grip',.062,angle(0,-72))
        for i in range(3):
            segment((10.05+i*2.32,s*1.89,-6.21),(10.735+i*2.32,s*1.89,-10.82),.161,.594,ash,'Parker',.073)
            segment((10.735+i*2.32,s*1.89,-10.82),(12.874+i*2.32,s*1.89,-17.47),.161,.591,ash,'Parker',.073)
    box((15.128,0,-18.27),(8.59,4.076,1.031),deep,'Grip',.161,angle(0,18))
    for j in range(6):
        box((9.423+.326*j,0,-13.45-.967*j),(.148,3.61,.46),'1a2227','Grip',.046,angle(0,18))
    for j in range(3):
        box((8.543+.195*j,0,-7.31-1.096*j),(.128,3.36,.27),'242830','Grip',.046,angle(0,7))


    hard.magazine(sys.modules[__name__],True,not marks)
    hard.action(sys.modules[__name__],stock)

def orb(variant):
    pulse=variant==0
    light='ff944e' if pulse else '5cdedd'
    steel='444e3d' if pulse else '475867'
    start('Pulse' if pulse else 'Mist')
    tube((0,0,-4.26),(0,0,4.557),3.37,steel,'Parker',36,lip=.24)
    tube((0,0,4.47),(0,0,5.02),3.22,tin,'Parker',32,r2=2.13,lip=.089)
    for i in (-3.946,-2.913,2.932,4.26):
        tube((0,0,i-.172),(0,0,i+.172),3.473,black,'Grip',32,lip=.075)
    for i in (-3.451,3.455):
        tube((0,0,i-.121),(0,0,i+.121),3.453,light,'Glow',36,lip=.026)
    for j in range(16):
        r=rot(Z,22.5*j)
        for k in range(3):
            box(r@vec((3.371,0,1.74-1.785*k)),(.484,1.16,1.536),'303838' if pulse else '889396','Grip',.128,r)
    tube((0,0,5.03),(0,0,5.752),1.991,'22272b','Parker',24,lip=.111)
    tube((0,0,5.704),(0,0,6.287),1.667,ti,'Parker',24,lip=.059)
    tube((0,0,6.259),(0,0,6.393),1.43,light,'Glow',24,lip=.056)
    for s in (-1,1):
        box((0,s*1.957,5.816),(4.33,.528,1.378),ash,'Oxide',.162)
        button(0,s*2.26,5.766,s*Y,.431)
    ring((-2.86,.2,5.315),1.181,.114,ti,'Parker',rot(Z,90),32,8)
    box((-3.545,0,.211),(.32,2.759,4.355),steel,'Parker',.113)
    for i in (-1,1):box((-3.729,0,.228+1.54*i),(.068,2.276,.076),light,'Glow',.014)
    for j in range(5 if pulse else 3):
        box((-3.73,-.785+j*(.39 if pulse else .78),.238),(.055,.152,2.019),light,'Print',.013,rot(X,-18 if pulse else 21))
def charms():
    import Talismans
    Talismans.build(sys.modules[__name__])
    import PocketTorch
    PocketTorch.build(sys.modules[__name__])

def melee():
    import CloseProps
    CloseProps.build(sys.modules[__name__])

def extras():
    import PropEffects
    PropEffects.build(sys.modules[__name__])
    import StudyProps
    StudyProps.build(sys.modules[__name__])
    start('Target')
    # Same 1.84 cm spacing as the scoring function in DreamGear. Coloured bands and
    # fine rules distinguish all ten values, with a brass rim and a luminous centre.
    tube((0,0,0),(.91,0,0),18.73,'25232a','Grip',56)
    for i in range(10):
        r0=18.4-i*1.84
        col=('efe1b7','eddfb7','313840','2d3541','396778','375e71','942e21','a23724','e7ae3a','efd566')[i]
        x=-.026-.049*i
        tube((x,0,0),(x-.046,0,0),r0,col,'Paper',60,lip=0)
        ink='393322' if i<2 or i>=8 else 'e7d596'
        ring((x-.05,0,0),r0-.027,.056,ink,'Print',identity,56,6)
        if i<9:
            # The number follows the actual scoring band at the 45 degree marks.
            for side in (-1,1):
                d=side*(r0-.92)*.707107
                emboss((x-.108,d-.22,d-.44),str(i+1),.44,ink,'Print',-1,angle(90))
    ring((0,0,0),18.68,.739,'6c5842','Parker',identity,56,8)
    for radius,col in ((18.31,'c3a36b'),(19.03,'b49366')):
        ring((-.644,0,0),radius,.098,col,'Parker',identity,72,6)
    for j in range(48):
        t=TAU*j/48
        p=vec((-.737,18.681*cos(t),18.681*sin(t)))
        if j%6==3:
            tube(p,p-.133*X,.247,'bd9562','Parker',14,lip=.035)
            box(p-.136*X,(.03,.319,.061),'393630','Grip',.009,rot(X,j*13))
        else:
            box(p,(.069,.478 if j%3==0 else .249,.093),'d8b478','Print',.012,rot(X,7.5*j))
    for j in range(4):
        t=j*pi*.5
        tube((-.632,2.36*cos(t),2.36*sin(t)),(-.632,17.83*cos(t),17.83*sin(t)),.073,'f8f3de','Print',6)
    tube((-.531,0,0),(-.657,0,0),.711,'eaae59','Glow',18)
    start('Rain')
    # A single inexpensive weather layer, placed on the outside of the lab windows.
    quad('RainFilm','ffffff',[(0,-1,-1),(0,1,-1),(0,1,1),(0,-1,1)],-X)
    start('Bolt')
    def fork(p,L,n,rad,depth=0):
        for i in range(n):
            q=p+vec((rng.uniform(-.025,.025),rng.uniform(-.49,.49)*L,-L*rng.uniform(.277,1.04)))
            tube(p,q,rad,'cce4ff','Glow',5,r2=rad*.87,lip=0)
            if depth==0 and i in (3,8,13,14,21):
                fork(q,.7*L,rng.randint(3,9),rad*.53,1)
            rad*=.966;p=q
    fork(O,.041,29,.00273)
def watcher():
    import StormFigure
    StormFigure.build(sys.modules[__name__])


def mats():
    # PowerVal, Phase and DyeColor are runtime material instance parameters.
    speck='''float2 q=floor(Coord*112.0); float grain=frac(52.982*frac(dot(q,float2(.06711056,.00583715))));'''
    cloth='''float2 F=abs(frac(float2(Coord.x+Coord.y*.52,Coord.y-Coord.x*.54)*27.)-.5)*2.;
        float thread=saturate(.37+.42*F.x+.37*F.y);'''
    ink=speck+'''return Paint.rgb*(.83+.24*grain+.07*sin(Coord.y*311.))*DyeColor;'''
    rain=r'''
    float2 uv=Coord+float2(.0761*Phase,.137*Phase);
    float sum=0;
    [unroll] for(int j=0; j<3; ++j) {
      float scale=1.+.73*j;
      float2 P=float2((uv.x-uv.y*.057)*98.,uv.y*5.6)*scale;
      float x=floor(P.x);
      float r=frac(sin(x*31.321+j*9.389)*1876.321);
      P.y-=ClockNow*(8.+r*5.)*scale;
      float k=frac(sin(x*9.1+floor(P.y)*13.2)*627.224);
      float2 s=frac(P)-.5;
      sum+=smoothstep(.082,.0,abs(s.x-r*.65+.32))*smoothstep(.32,.0,abs(s.y))*(.26+.74*k)*step(.38,k);
    }
    float2 c=uv*float2(134.,66.);
    float2 idx=floor(c);
    float id=frac(sin(dot(idx,float2(13.2,75.85)))*1947.241);
    float2 u=frac(c)-.5+float2(.13*sin(id*31.),.18*cos(id*51.));
    float travel=frac(ClockNow*(.09+.112*id)+id*4.);
    u.y-=travel*.53-.17;
    float R=length(u*float2(1.,.76));
    float beads=step(.727,id)*smoothstep(.167,.03,R)*(.48+u.y*3.)*sin(travel*3.1415);
    float2 edge=abs(Coord-.5)*2.;
    float pane=1.-smoothstep(.96,1.,max(edge.x,edge.y));
    float clear=.47+.53*smoothstep(0.,.355,length((Coord-float2(.403,.618))*float2(1.,.66)));
    // Reflected droplets and much thinner, uneven rivulets cling to the near pane.
    float2 r=uv*float2(47.,11.);
    float seed=frac(sin(dot(floor(r),float2(16.12,39.735)))*4678.26);
    float flow=frac(ClockNow*(.132+.15*seed)+2.24*seed);
    float dy=frac(r.y)-flow*.74-.056;
    float dx=frac(r.x)-.12-.76*seed+.016*sin(r.y*16.+seed);
    float body=length(float2(dx,dy*2.247));
    float rim=smoothstep(.048,.018,abs(body-.066))*(.48-dx*4.);
    float trail=smoothstep(.026,.001,abs(dx))*.54*smoothstep(-.665,-.09,dy)*step(dy,-.023);
    float stream=(rim+trail)*step(.731,seed)*sin(flow*3.1415)*step(Phase,1.5);
    return min(1.,sum*.384+beads*.739+stream*.76)*clear*pane;
    '''
    # Backlit 3D silhouette. Calculate the edge from actual geometry, never a projected photo.
    shadow=r"""
        float3 n=normalize(VNDir);
        float3 v=normalize(EyeDir);
        float edge=pow(saturate(1.-abs(dot(n,v))),2.31);
        float key=saturate(dot(n,normalize(float3(.03,-.88,.87))));
        float rim=pow(saturate(1.-abs(dot(n,v))),1.31)*(.27+.73*key);
        float glint=pow(saturate(dot(reflect(-v,n),normalize(float3(-.12,-.46,.92)))),13.);
        float3 ice=float3(.43,.78,1.);
    """
    mist=r"""
        float2 p=Coord;
        float a=saturate(1.-dot(p,p));
        float f=.67+.22*sin(p.x*13.+p.y*2.2+ClockNow*.23+sin(p.y*5.))+.115*cos(p.x*27.-p.y*4.1+ClockNow*.12);
        float haze=a*a*(.57+f*f*.4);
        return DyeColor*haze*PowerVal;
    """
    return {
        'Glove':(0,'return Paint.rgb*float3(.86,.88,.85)*(.31+1.12*Grain.r);','return .018;','return Grain.g;',None,None),
        'Ripstop':(0,'return Paint.rgb*(.24+1.32*Grain.r);',None,'return .21+.83*Grain.g;',None,None),
        # Use the scene's lights and reflections only. Worn areas expose brighter steel.
        'Parker':(0,'''float3 finish=Paint.rgb*(.56+.81*Grain.r);
            return saturate(lerp(finish,float3(.54,.58,.61),Grain.b*.76));''',
            'return .88+.11*Grain.b;','return clamp(Grain.g,.125,.41);',None,None),
        'Oxide':(0,'return lerp(Paint.rgb*(.51+.86*Grain.r)*DyeColor,float3(.32,.34,.36),Grain.b*.54);',
            'return .59+.38*Grain.b;','return clamp(Grain.g,.24,.62);',None,None),
        'Grip':(0,'return Paint.rgb*(.24+1.24*Grain.r);','return .012;','return Grain.g;',None,None),
        'Cloth':(0,cloth+'return Paint.rgb*(.62+.434*thread);',None,cloth+'return .9-.117*thread;','return Paint.rgb*.14*PowerVal;',None),
        'Paper':(0,'return Paint.rgb*(.33+Grain.r)*DyeColor;',None,'return Grain.g;','return Paint.rgb*.108*PowerVal;',None),
        'Bamboo':(0,'return Paint.rgb*(.24+1.29*Grain.r);',None,'return Grain.g;','return Paint.rgb*.069;',None),
        'SilkSteel':(0,'return saturate(Paint.rgb*(.66+.71*Grain.r)+.167*Grain.b);','return .97;',
            'return clamp(Grain.g,.115,.31);',None,None),
        'Talisman':(0,'return Paint.rgb*(.21+1.28*Grain.r);',None,'return Grain.g;','return Paint.rgb*.105;',None),
        'ExamPage':(0,'return Grain.rgb*Paint.rgb*.40;',None,'return .917;','return Grain.rgb*Paint.rgb*.632*PowerVal;',None),
        'Print':(0,ink,'return .18;','return .44;','return Paint.rgb*.21*PowerVal;',None),
        'Glow':(1,None,None,None,'return Paint.rgb*DyeColor*(5.9*PowerVal);',None),
        'Optic':(3,None,None,None,'''float3 n=normalize(VNDir);
            float3 v=normalize(EyeDir);
            float3 r=reflect(-v,n);
            float sky=smoothstep(-.14,.25,r.z);
            float edge=pow(1.-saturate(abs(dot(n,v))),2.);
            return lerp(Paint.rgb*.25,float3(.17,.37,.52),sky)+edge*float3(.26,.14,.31);''',
            'return .074+.42*pow(1.-saturate(abs(dot(normalize(VNDir),normalize(EyeDir)))),2.);'),
        'WatcherEye':(1,None,None,None,shadow+"""
            // Corneal moisture and the catchlight remain fixed as the iris
            // darts, then makes a small correction during the head tilt.
            float2 gaze=lerp(float2(-.47,.19),float2(.079,-.101),smoothstep(7.67,7.789,Phase));
            gaze+=float2(-.147,.084)*smoothstep(8.387,8.471,Phase);
            float2 uv=Coord-gaze;
            float r=length(uv);
            float pupil=.244-.064*smoothstep(.55,1.39,PowerVal);
            float radial=sin(27.*atan2(uv.y,uv.x+.00001)+r*8.);
            float iris=smoothstep(pupil-.047,pupil+.048,r)*(1.-smoothstep(.46,.58,r));
            float sclera=smoothstep(.58,.72,r)*(1.-smoothstep(.67,1.71,abs(Coord.x)));
            float shade=1.-.8*smoothstep(.14,.68,Coord.y);
            float2 q=Coord-float2(-.203,.124);
            float spark=.183*exp(-dot(q,q)*57.)+.049*glint;
            return (ice*((.0007+.019*sclera+.037*iris*(.93+.17*radial))*shade+spark)
                +float3(.041,.033,.016)*iris)*PowerVal;
        """,None),
        'Umbra':(1,None,None,None,shadow+"""
            float form=.018+.068*key+.052*rim;
            float bounce=saturate(dot(n,normalize(float3(-.57,.61,-.37))));
            float3 albedo=lerp(Paint.rgb*Paint.rgb,Paint.rgb,.16);
            return (albedo*(float3(.63,.79,.94)*form+float3(.019,.013,.009)*bounce)
                +ice*(.013*rim+.0048*glint))*PowerVal;
        """,None),
        'UmbralCloth':(1,None,None,None,shadow+"""
            float accent=saturate(abs(Paint.r-Paint.b)*2.);
            float fold=.91+.09*sin(Coord.y*11.+sin(Coord.x*17.));
            return (Paint.rgb*(.006+.031*key+.021*edge)*float3(.85,.93,1.09)*(1.+accent*.85)*fold
                +ice*(rim*.024+.0043*glint))*PowerVal;
        """,None),
        'WetHair':(1,None,None,None,shadow+"""
            float sheen=.67+.33*pow(saturate(.5+.5*sin(Coord.x*9.+Coord.y*3.)),3.);
            float wet=pow(saturate(dot(reflect(-v,n),normalize(float3(-.59,-.13,.84)))),35.);
            return ice*((.003+.019*key)*Paint.r+rim*.021*sheen+
                (.094*glint+.18*wet)*Paint.r*sheen)*PowerVal;
        """,None),
        'Spectacles':(1,None,None,None,shadow+"""
            return (Paint.rgb*(.021+key*.097)+ice*(.026*rim+.203*glint+.024*key))*PowerVal;
        """,None),
        'GlassLens':(3,None,None,None,shadow+"""
            float band=dot(n,normalize(float3(.68,-.56,.48)))+.49-.48*Phase;
            float p=band+.041;
            return ice*(.004+.268*exp(-band*band*254.)+.129*exp(-p*p*2091.)+.05*edge)*PowerVal;
        """,'return .28;'),
        'NightMist':(5,None,None,None,mist,'return .93;'),
        'RainFilm':(5,None,None,None,'return DyeColor*PowerVal;',rain)
    }
def export(argv=None):
    opt=argparse.ArgumentParser()
    opt.add_argument('--reuse',action='store_true')
    opt.add_argument('--only',default='')
    args=opt.parse_args(argv)
    import WeaponDetail
    for i in range(2):pistol(i);rifle(i);orb(i);WeaponDetail.trigger(sys.modules[__name__],bool(i))
    hands()
    charms();melee();extras();watcher()
    import PropEffects
    materials=mats()
    materials.update(PropEffects.shaders())
    keys=list(materials)
    selected=args.only.split(',') if args.only else list(models)
    import PropShade
    PropShade.bake(models,selected)
    with (out/'DreamProps.bin').open('wb') as f:
        def put(i):f.write(struct.pack('<i',i))
        def string(v):
            b=(v or '').encode('utf8');put(len(b));f.write(b)
        put(0x5a4a0501);put(len(keys));put(int(args.reuse))
        import PropFinish
        for key,data in materials.items():
            string(key)
            if not args.reuse:
                put(data[0])
                maps=PropFinish.maps(key)
                put(len(maps))
                for pixels in maps:
                    put(pixels.shape[1]);put(pixels.shape[0]);f.write(pixels.tobytes())
                for channel in data[1:]:string(channel)
        put(len(selected))
        for name in selected:
            model=models[name]
            string(name);string(name);put(0);put(6);put(0)
            put(len(model))
            total=0
            for mat,shapes in model.items():
                n=0;sh=[];idx=[]
                for v,i in shapes:
                    sh.append(v);idx.append(i+n);n+=len(v)
                V=np.concatenate(sh);I=np.concatenate(idx)
                assert len(V)<1000000 and np.isfinite(V).all() and V.shape[1]==11 and I.min()>=0 and I.max()<len(V)
                put(keys.index(mat));put(len(V));put(len(I));f.write(V.astype('<f4').tobytes());f.write(I.astype('<i4').tobytes())
                total+=len(I)
            print(name,len(model),total,flush=True)
    print('Finished',len(selected),'props.',flush=True)
if __name__=='__main__':export()
