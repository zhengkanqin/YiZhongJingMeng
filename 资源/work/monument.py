"""Entrance stone and 3D brush lettering, traced from the second reference."""
from kit import *
from pathlib import Path
import json, random
def script():
    import shapely as sh
    outlines=json.loads(Path(__file__).with_name('inscription.json').read_text())
    geo=sh.Polygon()
    for path in outlines:
        p=[((x-133)*.01555,1.335+(44-z)*.01555) for x,z in path]
        for _ in range(2):
            p=[(x*(1-t)+a*t,z*(1-t)+b*t) for (x,z),(a,b) in zip(p,p[1:]+p[:1]) for t in (.205,.795)]
        geo=geo.symmetric_difference(sh.Polygon(p).buffer(0))
    geo=sh.orient_polygons(geo.simplify(.0028))
    for tri in sh.constrained_delaunay_triangles(geo).geoms:
        pts=list(sh.orient_polygons(tri).exterior.coords)[:3]
        mesh('朱漆',[(x,29.006,z) for x,z in pts],[(0,1,2)])
    for poly in sh.get_parts(geo):
        for line in [poly.exterior,*poly.interiors]:
            c=list(line.coords)
            for (x,z),(a,b) in zip(c,c[1:]):
                mesh('朱漆侧',[(x,29.006,z),(x,29.043,z),(a,29.043,b),(a,29.006,b)],[(0,1,2,3)])
def build():
    group('03 唤醒石 · 云纹石与草坡')
    mat('云纹白石','eef2ff',.46)
    mat('朱漆','c4062c',.39,.04);mat('朱漆侧','8a1023',.61)
    mat('碑前草坪','649738',.85);mat('光伏蓝','263858',.32,.18)
    mat('灰边','9eaaa9');mat('芽','83ab40');mat('草叶','4c802a')
    block(0,30,9.84,6.45)
    profile=[(-4.34,.14),(4.34,.14),(4.33,.75),(4.29,1.54),(4.23,1.8),(4.11,1.94),(3.78,2.064),(3.29,2.114),(2.85,2.111),(2.55,2.09),(1.9,2.21),(1.22,2.273),(.81,2.26),(.55,2.305),(.36,2.33),(-.6,2.179),(-1.39,2.274),(-1.75,2.17),(-2.73,2.204),(-3.24,2.14),(-3.73,2.032),(-4.02,1.921),(-4.18,1.73),(-4.29,1.47),(-4.33,.99)]
    vs=[];fs=[];n=len(profile)
    for k,(Y,scale,h) in enumerate([(29.04,.976,.966),(29.075,.995,.994),(29.205,1,1),(29.72,1.006,1.015),(30.52,.997,.954),(30.79,.966,.866),(30.92,.911,.803)]):
        for i,(x,z) in enumerate(profile):
            vs.append((x*scale,Y+(.035*sin(3*x+k) if k>1 else 0),z*h+(sin(7*x-k)*.029 if k>1 else 0)))
            j=i+k*n;u=(i+1)%n+k*n
            if k:fs.append((j-n,j,u,u-n))
    # Use a common centre to triangulate the irregular but star-shaped end faces.
    for k in (0,6):
        mid=len(vs);vs.append((0,vs[k*n][1],1.16))
        for i in range(n):
            tri=(mid,k*n+i,k*n+(i+1)%n)
            fs.append(tri if not k else tri[::-1])
    mesh('云纹白石',vs,fs)
    def rx(v,e):return (1 if v>=0 else -1)*abs(v)**e
    def rim(m,W,D,levels):
        pts=[];faces=[];N=84
        for k,(s,h) in enumerate(levels):
            for i,(x,y) in enumerate(circle(N)):
                pts.append((W*s*rx(x,.58),30+D*s*rx(y,.58),h))
                j=k*N+i;l=k*N+(i+1)%N
                if k:faces.append((j-N,l-N,l,j))
        faces.append(tuple(range(len(pts)-N,len(pts))))
        mesh(m,pts,faces,True)
    rim('灰边',4.96,3.36,[(1,.045),(1,.111),(.995,.13),(.976,.13)])
    rim('碑前草坪',4.857,3.259,[(1,.128),(.982,.192),(.94,.272),(.87,.344),(.66,.41),(.45,.451)])
    rnd=random.Random(422)
    for i in range(3700):
        t=rnd.uniform(0,tau);q=rnd.uniform(.54,.999)
        x=4.857*q*rx(cos(t),.58);y=30+3.259*q*rx(sin(t),.58)
        h=.454-.246*q**5-.083*q**17
        m=rnd.choice(('草叶','芽','碑前草坪'))
        dx=rnd.uniform(-.025,.025)
        mesh(m,[(x-.009,y,h-.036),(x+.009,y,h-.036),(x+dx,y+.016,h+rnd.uniform(0,.06))],[(0,1,2)])
    for s in [-1,1]:
        for i in range(8):
            ball('trim',s*(4.39-i*.06),29.68+i*.262,.5,.36,.34,.26+rnd.uniform(0,.18),9)
    for x in (-2.83,-.93,.93,2.83):
        y=28.02+.037*x*x
        cyl('dark',x,y,.468,.025,.245,8)
        def p(u,v,h):return (x+u,y+v+.345*h,.559+.939*h)
        def tile(m,w,h,v):
            mesh(m,[p(u,v,z) for u,z in [(-w,-h),(w,-h),(w,h),(-w,h)]],[(0,1,2,3)])
        tile('steel',.156,.164,0);tile('光伏蓝',.14,.146,-.006)
        for i in range(-2,3):
            beam('band',p(i*.047,-.009,-.146),p(i*.047,-.009,.146),.0023,4)
            beam('band',p(-.14,-.009,i*.048),p(.14,-.009,i*.048),.0023,4)
        box('dark',x,y+.093,.58,.224,.088,.122)
    group('03 唤醒石 · 唤醒题字')
    script()
