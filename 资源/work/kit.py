from math import sin,cos,pi,sqrt,tau,hypot
import sys, os
from functools import lru_cache
sys.path.insert(0,os.path.join(os.path.dirname(__file__),'lib'))
M={};G={};B=[];I={};current='default'
def group(name):
    global current
    current=name
def mat(name,hex,rough=.7,metal=0):
    M[name]=[hex.strip('#'),rough,metal]
    return name
for k,c in dict(white='f3f3ed',tile='acc9cf',roof='1768a9',glass='3d596c',cream='ecd9b4',band='75818c',steel='adb6bb',red='bc2431',wood='996641',grass='709754',pave='b3b4b3',dark='263242',gold='ca9041').items():
    mat(k,c)
mat('glass','3c5765',.22,.38);mat('steel','b1b8bd',.33,.62);mat('gold','dfa74a',.3,.56)
def block(x,y,w,d):
    B.append([round(float(a),3) for a in (x-w*.5,y-d*.5,x+w*.5,y+d*.5)])
def place(template,x,y,z=0,ang=0,sx=1,sy=1,sz=1):
    I.setdefault(template,[]).append([round(a,4) for a in (x,y,z,ang,sx,sy,sz)])
def mesh(m,verts,faces,smooth=False):
    a,b=G.setdefault(current,{}).setdefault((m,bool(smooth)),([],[]))
    off=len(a)
    a.extend(verts)
    for f in faces:
        if len(f)>=3:b.append(tuple(v+off for v in f))
_cube=[(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
def box(m,x,y,z,w,d,h,ang=0):
    a,b,c=abs(w)*.5,abs(d)*.5,abs(h)*.5
    u,v=cos(ang),sin(ang)
    p=[(x+i*u-j*v,y+i*v+j*u) for i,j in [(-a,-b),(a,-b),(a,b),(-a,b)]]
    mesh(m,[(i,j,k) for k in (z-c,z+c) for i,j in p],_cube)
@lru_cache(None)
def circle(n):
    return [(cos(tau*i/n),sin(tau*i/n)) for i in range(n)]
def cyl(m,x,y,z,r,h,n=12,rt=None):
    beam(m,(x,y,z-h*.5),(x,y,z+h*.5),r,n,rt)
def beam(m,a,b,r,n=8,rt=None):
    x,y,z=[q-p for p,q in zip(a,b)]
    d=hypot(x,y);l=hypot(d,z)
    if l<.00001:return
    u,v=(-y/d,x/d) if d>.000001 else (1,0)
    p,q,t=-v*z/l,u*z/l,d/l
    top=r if rt==None else max(.0001,rt)
    verts=[(X+R*(i*u+j*p),Y+R*(i*v+j*q),Z+R*j*t) for (X,Y,Z),R in [(a,r),(b,top)] for i,j in circle(n)]
    faces=[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
    mesh(m,verts,faces+[tuple(reversed(range(n))),tuple(range(n,2*n))])
@lru_cache(None)
def sphere(n):
    k=max(3,n//2);verts=[(0,0,-1)]
    for a in range(1,k):
        z=-cos(pi*a/k);r=sin(pi*a/k)
        verts.extend((r*i,r*j,z) for i,j in circle(n))
    verts.append((0,0,1));f=[]
    for i in range(n):
        p=i+1;q=(i+1)%n+1
        f.append((0,q,p))
        for j in range(k-2):
            f.append((p,q,q+n,p+n));p+=n;q+=n
        f.append((p,q,len(verts)-1))
    return verts,f
def ball(m,x,y,z,rx,ry,rz,n=10):
    a,b=sphere(n)
    mesh(m,[(x+i*rx,y+j*ry,z+k*rz) for i,j,k in a],b,True)
def roof(m,x,y,z,w,d,h):
    a,b=w/2,d/2
    if d>w:
        p=[(x-j,y+i,z) for i,j in [(-b,-a),(b,-a),(b,a),(-b,a)]]+[(x,y+i,z+h) for i in (a-b,b-a)]
    else:p=[(x+i,y+j,z) for i,j in [(-a,-b),(a,-b),(a,b),(-a,b)]]+[(x+i,y,z+h) for i in (b-a,a-b)]
    f=[(0,1,5,4),(1,2,5),(2,3,4,5),(3,0,4),(0,3,2,1)]
    if abs(w-d)<.0001:f=[(0,1,4),(1,2,4),(2,3,4),(3,0,4),(0,3,2,1)];p=p[:5]
    mesh(m,p,f)
    for i,j in ((0,4),(1,5),(2,5),(3,4),(4,5)):
        if max(i,j)<len(p):beam(m,p[i],p[j],.08,6)
@lru_cache(None)
def font():
    from fontTools.ttLib import TTFont
    a=TTFont('C:/Windows/Fonts/simkai.ttf')
    return a.getBestCmap(),a.getGlyphSet(),a['head'].unitsPerEm
@lru_cache(None)
def glyph(ch):
    import shapely as sh
    from fontTools.pens.basePen import BasePen
    cm,gs,size=font()
    if ord(ch) not in cm:return []
    class Pen(BasePen):
        def _moveTo(self,p):self.polys.append([p])
        def _lineTo(self,p):self.polys[-1].append(p)
        def _qCurveToOne(self,b,c):
            a=self.polys[-1][-1]
            for t in (.33,.66,1):
                self._lineTo(tuple(a[i]*(1-t)**2+2*b[i]*(1-t)*t+c[i]*t*t for i in (0,1)))
        def _closePath(self):pass
    p=Pen(gs);p.polys=[];gs[cm[ord(ch)]].draw(p)
    g=sh.Polygon()
    for pts in p.polys:
        if len(pts)>2:g=g.symmetric_difference(sh.Polygon(pts).buffer(0))
    if g.is_empty:return []
    g=g.simplify(size*.003,preserve_topology=True)
    x,y,X,Y=g.bounds
    return [[((i-(x+X)/2)/size,(j-(y+Y)/2)/size) for i,j in list(t.exterior.coords)[:3]] for t in sh.constrained_delaunay_triangles(g).geoms]
def sign(m,txt,x,y,z,w,h,ang=0):
    u,v=cos(ang),sin(ang)
    space=w/max(1,len(txt));sc=min(h*1.08,space*1.15)
    for k,ch in enumerate(txt):
        if ch.isspace(): continue
        for pts in glyph(ch):
            a,b,c=pts
            if (b[0]-a[0])*(c[1]-a[1])<(b[1]-a[1])*(c[0]-a[0]):pts=pts[::-1]
            mesh(m,[(x+u*t,y+v*t,z+j*sc) for i,j in pts for t in [(k-(len(txt)-1)/2)*space+i*sc]],[(0,1,2)])
