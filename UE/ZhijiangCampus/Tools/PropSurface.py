"""Centimetre modelling utilities shared by the figure and the first-person rigs."""
from math import pi
import numpy as np

def smooth_path(points, divisions=4):
    """Centripetal tangents, including any width/height columns of a section."""
    p = np.asarray(points, dtype=float)
    if len(p)<3 or divisions<=1: return p
    d = np.sqrt(np.maximum(np.linalg.norm(np.diff(p[:,:3],axis=0),axis=1),.00001))[:,None]
    v = np.diff(p,axis=0)/d
    t = np.vstack((v[0],(d[1:]*v[:-1]+d[:-1]*v[1:])/(d[1:]+d[:-1]),v[-1]))
    s = np.arange(divisions)[None,:,None]/divisions
    q = (p[:-1,None,:]*(1-s)**2*(1+2*s)+p[1:,None,:]*s*s*(3-2*s)
         +d[:,None,:]*s*(1-s)*((1-s)*t[:-1,None,:]-s*t[1:,None,:]))
    return np.vstack((q.reshape(-1,p.shape[1]),p[-1]))

def unit(x):
    return x/np.maximum(1.e-10,np.linalg.norm(x,axis=-1,keepdims=True))

def strip(g, mat, col, points, face=None, loop=False, uv=None):
    """Use finite differences for smooth normals, even at chamfers and the UV seam."""
    v = np.asarray(points,dtype=float)
    h,w,_=v.shape
    ds = np.roll(v,-1,axis=1)-np.roll(v,1,axis=1) if loop else np.gradient(v,axis=1)
    dt = np.gradient(v,axis=0)
    n = unit(np.cross(ds,dt))
    if face is not None and n[h//2,w//2]@face<0:n=-n
    c=np.asarray(col).reshape(-1,3) if np.ndim(col)==3 else col
    g.surface(mat,c,v.reshape(-1,3),g.grid(w,h,loop),n.reshape(-1,3),uv)

def sweep(g,path,c,m='Cloth',n=12,steps=4,up=(0,0,1),exponent=1.,twist=0,wrinkle=0):
    """Parallel transported elliptic cross sections. The second radius follows 'up'."""
    rows=smooth_path(path,steps)
    center=rows[:,:3]
    t=unit(np.gradient(center,axis=0))
    b=np.zeros_like(t)
    b[0]=g.basis(t[0],np.array(up,dtype=float))[:,1]
    for i in range(1,len(t)):
        v=b[i-1]-t[i]*(t[i]@b[i-1])
        b[i]=g.norm(v)
    a=np.cross(t,b)
    j=np.arange(len(t))[:,None]
    q=np.arange(n)[None,:]*2*pi/n+twist*np.pi/180*j/(len(t)-1)
    def shape(x):return np.sign(x)*np.abs(x)**exponent
    perturb=1+wrinkle*(.55*np.sin(5*q-.83*j)+.31*np.cos(q*7+j*.4)+.2*np.sin(3*q+j*.135))
    v=(center[:,None,:]+(np.maximum(rows[:,3:4],.005)*shape(np.cos(q))*perturb)[:,:,None]*b[:,None,:]
        +(np.maximum(rows[:,4:5],.005)*shape(np.sin(q))*perturb)[:,:,None]*a[:,None,:])
    shade=(1+wrinkle*(1.6*np.sin(q*3+j*.92)+.7*np.sin(q*9-j*.5)))
    col=g.rgb(c)*shade[:,:,None]
    strip(g,m,col,v,loop=True)
    g.face(m,c,v[0],-t[0]);g.face(m,c,v[-1],t[-1])

def cord(g,points,r,c,m='Cloth',n=7,steps=3):
    sweep(g,[(*p,r,r) for p in points],c,m,n,steps)

def ribbon(g,path,c,m='Cloth',fold=.09,steps=4,style=0.):
    """Sewn cloth on the front (-X) of a model. Rows are paired left and right edges."""
    rows=smooth_path(np.asarray(path).reshape(-1,6),steps)
    u=np.linspace(0.,1.,19)[None,:,None]
    v=np.linspace(0.,1.,len(rows))[:,None,None]
    grid=rows[:,None,:3]*(1-u)+rows[:,None,3:]*u
    relief=np.sin(u*np.pi)*(.62+.38*np.sin(3*np.pi*u+1.6*v)+style*np.sin(9*np.pi*u-4*v))
    grid[:,:,0]-=fold*relief[:,:,0]
    shade=1.+.2*relief-.38*(np.abs(u-.5)>.47)
    strip(g,m,shade*g.rgb(c),grid,-g.X)
    return grid
