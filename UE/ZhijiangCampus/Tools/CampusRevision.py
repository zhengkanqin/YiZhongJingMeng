"""Walkable teaching wings, entrance monument and rear change of level.
The artist's files are read-only. The metre coordinates in this file are east, north, up.
"""
from collections import defaultdict
from functools import lru_cache
from pathlib import Path
from math import pi,sin,cos,sqrt
import os,sys,random
import numpy as np
from Dressing import linear

ROOT=Path(os.getenv('campus_root',Path(__file__).resolve().parents[3]))
TEMP=Path(os.getenv('campus_build',ROOT/'.review-build'/'Campus'))
sys.path[:0]=[str(ROOT/'资源'/'work'),str(TEMP/'Geometry')]
import kit as K
import teaching as T
import axis as A
import shapely as sh
from kit import box,beam,cyl,ball,mesh,roof,group
from fontTools.ttLib import TTFont

# One datum drives the buildings, the approaches, the galleries and the interior props.
RISE=.96
DECK=.12+RISE
BACK=204.60
TREADS=7
TREAD=.455
REAR=.055
FLOOR=3.78
WINGS=[('Ying','文英楼',-99.6,-58.8,69.60,6.08,10),
       ('Hui','文慧楼',58.8,99.6,69.60,6.08,10),
       ('Cui','文萃楼',-100.8,-58.4,208.80,6.10,12)]
templates={n:(e-1.55 if i!=1 else w-1.55,front+2*d,.12,2*d)
           for i,(n,_,w,e,front,d,total) in enumerate(WINGS)}
SURFACE_SIZE={'tile':1.8,'marble':4.6,'pave':6.4,'slab':6.,'roof':4.8,'wood':1.2,
              'grain':3.,'terrazzo':3.07,'leaf':3.,'vein':4.97,'grass':6.,'asphalt':5.}
colors={
 'merlot':('leaf','76424b'),'mulberry':('leaf','503133'),'privet':('leaf','8da43f'),
 'glassrim':('Metal','aacca9'),'glassshade':('Enamel','768d8e'),'amber':('Enamel','75402e'),
 'Lacquer':('grain','973846'),'t_cream':('grain','ead4ad'),'sumi':('Paint','332931'),'漆面':('Enamel','b01c23'),'漆边':('Paint','671d23'),
 'whitecoat':('grain','f3f2ee'),'ecru':('grain','e8e2d2'),'darkedge':('grain','6f7578'),
 'rail':('Metal','9eacad'),'cap':('marble','d3d4ce'),'groove':('Paint','50585a'),
 'stoneface':('pave','aaa8a1'),'graystep':('pave','c7c4bb'),'bronze':('Metal','c29957'),
 'ceramic':('Enamel','ecefeb'),'basin':('Enamel','c5d4d9'),'drain':('Metal','555d62'),
 'counter':('Enamel','3d3434'),'blackedge':('Paint','241e23'),'chalk':('Paint','e6e4d4'),
 'laboratory':('Paint','1b4543'),'oak':('wood','bc8951'),'acrylic':('Clear','8eb2bc'),
 'chalkmetal':('Metal','67727a'),'paintwhite':('Paint','d5dce0'),'stool':('Paint','434950'),
 'pages':('Paint','efe5d1'),'screened':('Paint','778b88'),'umber':('wood','89694d'),
 'mortar':('Paint','9a988d'),'iron':('Metal','485558'),'salt':('grain','c9d1cf'),
 'grassold':('grass','82945a'),'grove':('leaf','4d7342'),'boxwood':('leaf','659047'),
 'flowerwhite':('Paint','f7f0db'),'flowerorange':('Paint','fcb14d'),'rosepink':('Paint','cd4b63'),
 'stonevein':('vein','c5a784'),'wash':('Paint','194568'),'redink':('Paint','bd4150'),
 'sun':('Lamps','fef3cd'),'library':('Paint','486a63'),'teak':('wood','956a4b'),
 'fiberglass':('Paint','e5bd6a'),'bookgreen':('Paint','659289'),'bookblue':('Paint','658cb3'),
 'bookred':('Paint','be5641'),'peach':('Paint','b47c5b')
}
T.colors()
@lru_cache(None)
def font(fontname):
    path=Path(os.environ.get('SystemRoot','C:/Windows'))/'Fonts'/fontname
    face=TTFont(path if path.is_file() else path.parent/'simkai.ttf')
    return face.getBestCmap(),face.getGlyphSet(),face['head'].unitsPerEm

@lru_cache(None)
def outline(char,family):
    from fontTools.pens.basePen import BasePen
    cm,gs,unit=font(family)
    if ord(char) not in cm and family!='simkai.ttf':return outline(char,'simkai.ttf')
    class Collect(BasePen):
        def _moveTo(self,p):self.paths.append([p])
        def _lineTo(self,p):self.paths[-1].append(p)
        def _curveToOne(self,b,c,d):
            a=self.paths[-1][-1]
            for t in (.2,.4,.6,.8,1):self._lineTo(tuple(a[i]*(1-t)**3+3*b[i]*t*(1-t)**2+3*c[i]*t*t*(1-t)+d[i]*t**3 for i in (0,1)))
        def _qCurveToOne(self,b,c):
            a=self.paths[-1][-1]
            for t in (.25,.50,.75,1):self._lineTo(tuple(a[i]*(1-t)**2+2*b[i]*(1-t)*t+c[i]*t*t for i in (0,1)))
        def _closePath(self):pass
    p=Collect(gs);p.paths=[]
    gs[cm[ord(char)]].draw(p)
    shape=sh.Polygon()
    for path in p.paths:
        if len(path)>2:shape=shape.symmetric_difference(sh.Polygon(path).buffer(0))
    shape=sh.orient_polygons(shape.simplify(unit*.0019,preserve_topology=True))
    if shape.is_empty:raise ValueError('No visible outline '+char)
    a,b,c,d=shape.bounds
    uv=lambda q:((q[0]-(a+c)*.5)/(c-a),(q[1]-(b+d)*.5)/(d-b))
    triangles=[list(map(uv,list(sh.orient_polygons(t).exterior.coords)[:3])) for t in sh.constrained_delaunay_triangles(shape).geoms]
    loops=[list(map(uv,line.coords)) for part in sh.get_parts(shape) for line in [part.exterior,*part.interiors]]
    return triangles,loops

def carved(ch,x,y,z,w,h,angle=0,depth=.018,front='漆面',side='漆边',family='SIMLI.TTF'):
    triangles,loops=outline(ch,family)
    u,v=cos(angle),sin(angle)
    def pt(p,t=0):return (x+p[0]*w*u+v*t,y+p[0]*w*v-u*t,z+p[1]*h)
    for tri in triangles:mesh(front,[pt(q,depth) for q in tri],[(0,1,2)])
    if depth:
        for ring in loops:
            for a,b in zip(ring,ring[1:]):
                mesh(side,[pt(a,depth),pt(a),pt(b),pt(b,depth)],[(0,1,2,3)])

def materialize(label,materials,matid,tint,section=None):
    """Use the source model's materials, scale and UV mapping for modular geometry."""
    sec=section if section is not None else defaultdict(list)
    for (m,smooth),(verts,poly) in K.G.pop(label).items():
        if not poly:continue
        if m in colors:
            key,c=colors[m];color=linear(c)
        elif m in materials:
            mat=materials[m];key=matid(mat);color=tint(mat)
            if m=='l_floor':key='DiningTile';color=linear('d3d9d4')
            if m=='c_frame':color=linear('c9a671')
            if m in ('t_gl1','t_gl3'):key='EveningGlass'
        else:raise KeyError(m)
        v=np.asarray(verts,np.float32)
        count=np.fromiter(map(len,poly),dtype=np.int32)
        index=np.fromiter((j for p in poly for j in p),dtype=np.int32)
        pos=v[index]
        base=np.cumsum(count)-count
        n=np.cross(pos[base+1]-pos[base],pos[base+2]-pos[base])
        axis=np.argmax(abs(n),axis=1).repeat(count)
        n=n.repeat(count,axis=0)
        if smooth:
            normals=np.zeros_like(v)
            np.add.at(normals,index,n)
            n=normals[index]
        n[np.linalg.norm(n,axis=1)<1e-10]=[0,0,1]
        n/=np.linalg.norm(n,axis=1)[:,None]
        uv=np.stack([np.where(axis==0,pos[:,1],pos[:,0]),-np.where(axis==2,pos[:,1],pos[:,2])],1)/SURFACE_SIZE.get(key,2.1)
        tris=np.concatenate([np.stack([q,q+j,q+j+1],1) for j in range(1,max(count)-1) for q in [base[count>j+1]]])
        if m=='t_rim' and label.startswith(('Ying_','Hui_','Cui_')):
            # Use the slab itself as the finish. The soffit and fascia retain
            # their painted finish and no second plane can fight the floor.
            floor=n[tris[:,0],2]>.99
            if floor.any():
                ids,idx=np.unique(tris[floor],return_inverse=True)
                sec['terrazzo'].append((pos[ids][:,[1,0,2]],n[ids][:,[1,0,2]],pos[ids,:2]*[.33,-.33],
                                        linear('c6c5be'),idx.reshape(-1,3)))
                tris=tris[~floor]
        if len(tris):sec[key].append((pos[:,[1,0,2]],n[:,[1,0,2]],uv,color,tris))
    return sec

def transform(x=0,y=0,z=0,yaw=0,sx=1,sy=1,sz=1):
    a=-yaw*pi/360
    return dict(translation=[x,z,-y],rotation=[0,sin(a),0,cos(a)],scale=[sx,sz,sy])

def moveparts(label,start,target,fy=1.,fx=1.,fz=1.,angle=0):
    """Transform pieces built in the original artist's coordinates in place."""
    c,s=cos(angle),sin(angle)
    for verts,_ in K.G[label].values():
        for i,(x,y,z) in enumerate(verts):
            a=(x-start[0])*fx;b=(y-start[1])*fy
            verts[i]=(target[0]+a*c-b*s,target[1]+a*s+b*c,target[2]+(z-start[2])*fz)

def merge(src,dst):
    group(dst)
    for (m,s),(v,f) in K.G.pop(src).items():mesh(m,v,f,s)

def lettering():
    group('GateType')
    for i,ch in enumerate('楚才斯盛'):
        carved(ch,2.37-i*1.58,.645,11.66,1.03,1.02,pi,.018,'sumi','sumi','STXINGKA.TTF')
    group('Motto')
    # Snow photo from the school archive: four vertical pairs, read from the right.
    for j,(x,col) in enumerate([(2.39,'人本'),(.62,'和谐'),(-.94,'至善'),(-2.47,'日新')]):
        for i,ch in enumerate(col):
            carved(ch,x,29.038,1.89-i*.771,[.957,1.027,.931,.746][j],(.49 if i==0 else .558),depth=.017)
    # Deliberately omit the illegible signature; no speculative personal names.
    group('Bed')
    # Two lengths of clipped edging and a continuous evergreen strip in front.
    # Use equal-distance samples so the planting stays dense on the straight runs.
    gen=random.Random(618)
    for j,(size,separation) in enumerate(((.933,.149),(.833,.184))):
        radial=lambda t:(1 if t>=0 else -1)*abs(t)**.58
        pts=np.asarray([(4.857*size*radial(cos(a)),30.+3.259*size*radial(sin(a))) for a in np.linspace(0,2*pi,1201)])
        d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1))]
        for i,t in enumerate(np.linspace(0,d[-1],int(d[-1]/separation),endpoint=False)):
            x,y=(np.interp(t,d,p)+gen.uniform(-.025,.025) for p in pts.T)
            if j==1 and abs(y-30)<1.25:continue
            if j==1 and abs(x)<3.12 and y<30: continue
            z=(.314 if j==0 else .443)+gen.uniform(-.038,.022)
            h=gen.uniform(.151,.198) if j==0 else gen.uniform(.162,.221)
            shade=(('merlot','mulberry') if j==0 else ('boxwood','grove'))
            ball(gen.choice(shade),x,y,z,.215,.203,h,7)
            # Broadleaf tips lift the silhouette and catch the light.
            for k in range(6):
                a=gen.random()*2*pi
                u=x+.153*cos(a);v=y+.153*sin(a);l=gen.uniform(.045,.126)
                R=z+.099+gen.uniform(-.03,.046)
                b=.037*cos(a);c=.037*sin(a)
                mesh(gen.choice(shade),[(u,v,R),(u+b-c,v+c+b,R+l*.58),(u+2*b,v+2*c,R+l),
                                         (u+b+c,v+c-b,R+l*.58),(u+b,v+c,R+l*.45)],[(1,0,4),(2,1,4),(3,2,4),(0,3,4)])
            if not j or gen.random()<.27:continue
            for k in range(2):
                u=x+gen.uniform(-.13,.13);v=y+gen.uniform(-.11,.11);hue=gen.choice(['flowerwhite','rosepink','rosepink'])
                for c,s in K.circle(5):
                    ball(hue,u+c*.036,v+s*.036,z+h,.035,.032,.026,5)
                ball('flowerorange',u,v,z+h+.019,.024,.024,.024,5)
    # A lower yellow-green band leaves the small light panels exposed.
    for s in (-1,1):
        for i in range(25):
            x=s*(i+.5)*.128
            y=27.317+.194*(abs(x)/3.2)**5
            ball(gen.choice(('privet','boxwood','privet')),x,y,.393+gen.uniform(-.026,.015),.182,.18,.148,7)

def shared_edits(ident,m,vv,no,faces,color):
    if ident.endswith('_Walls'):
        # The source classroom is a stand-alone sample. Each of its end walls
        # occupies both halves of a partition. Keep only the room's own half so
        # that the next instance can meet it without duplicating exposed faces.
        cx,cy,_,length=templates[ident.split('_')[0]]
        if m=='t_wall':
            vv=vv.copy()
            vv[:,0]=np.clip(vv[:,0],cy,cy+length)
        if m in ('c_panel','c_grout'):
            # The new doorway has a fixed width even when this room is scaled.
            # Fit this side of the dado to the actual jambs in panel_bay().
            faces=faces[~(vv[faces,1]>cx+4.8).all(1)]
    if ident=='Windows' and m=='d_wall':
        # A dorm bay has a 4.44 m pitch. Split the shared wall on its grid
        # line and take the top course into the underside of the next slab.
        vv=vv.copy()
        vv[:,0]=np.clip(vv[:,0],15.54-2.22,15.54+2.22)
        vv[vv[:,2]>3.43,2]=3.462
    if ident=='Gate' and m=='ink':
        old=(np.abs(vv[faces,0]-.65)<.0003).all(1)&(np.abs(vv[faces,1])<3.61).all(1)&(vv[faces,2]>10.7).all(1)
        assert old.sum()>20
        faces=faces[~old]
    if ident=='Stone' and m=='云纹白石':
        vv=vv.copy();no=no.copy()
        # Broader, nearly planar back for the original relief, with an asymmetric top edge.
        u=vv[:,1].copy();d=vv[:,0].copy()
        f=np.clip((d-29.24)/1.67,0,1)
        vv[:,2]=.15+(vv[:,2]-.14)*(1.279+.271*f-.031*u)
        vv[d>30.84,0]=30.92
        vv[:,1]+=(vv[:,2]-1.31)*.038
        # Archive photographs show a gently weathered, slanting, much flatter crest.
        weight=np.clip((vv[:,2]-2.07)*1.61,0,1)
        vv[:,2]+=weight*(np.interp(u,[-4.35,-3.98,-3.56,-2.85,-1.51,-.8,.11,.99,1.83,2.99,3.82,4.28],
            [2.26,2.94,3.1,3.133,3.117,3.106,3.101,3.061,3.053,2.919,2.772,2.661])
            +.046*np.sin(d*5.6+u*.645)-vv[:,2])*.81
        color=linear('ecd9bb')
    if ident=='Inscription':
        vv=vv.copy();no=no.copy()
        vv[:,0]=30.92+(29.043-vv[:,0])*.65
        vv[:,1]*=-1.094
        vv[:,2]=.07+vv[:,2]*1.128
        no[:,0:2]*=-1
    if ident=='Cui_Garden' and m in ('t_trunk','t_whitewash','t_leaf1','t_leaf2','t_leaf3'):
        vv=vv.copy()
        # Move the complete pair of trees (bark, branches, crowns and lime wash)
        # south of the back gallery. Preserve the low hedges.
        move=(vv[:,0]>254.6)&(vv[:,0]<262.3)
        if m.startswith('t_leaf'):move&=vv[:,2]>1.41
        vv[move,0]-=4.18
    # The original screen, inscription and floor remain. The new layers replace the solid cores.
    if ident in ('Culture','Dome'):
        vv=vv.copy();vv[:,2]+=RISE
    return vv,no,faces,color


def roomdata(zone,number,x,y,z,length,yaw=0,lab=False):
    # Rear wall centre + classroom depth. Positive yaw rotates north towards east.
    return dict(zone=zone,number=number,x=x,y=y,z=z,length=length,yaw=yaw,lab=lab)

def world(r,u,v,h):
    a=r['yaw']*pi/180
    return (r['x']+u*cos(a)+v*sin(a),r['y']-u*sin(a)+v*cos(a),r['z']+h)

def roomsort(r):
    # Keep the original three interactive classrooms first for save/test compatibility.
    for i,(x,y,z,l) in enumerate(templates.values()):
        if abs(r['x']-x)+abs(r['y']-y)+abs(r['z']-z)<.01:return i
    return 3

def roomnumber(number):
    return ''.join('〇一二三四五六七八九'[int(q)] for q in str(number))

def plaque(x,y,z,txt):
    w=max(1.06,len(txt)*.248+.165)
    box('t_sign',x+.153,y,z+2.977,.115,w,.351)
    box('bronze',x+.212,y,z+2.835,.012,w-.058,.011)
    K.sign('t_ivory',txt,x+.22,y,z+2.977,w-.196,.216,pi*.5)

DOOR_CLEAR=1.14
DOOR_JAMB=.075
DOOR_ROUGH=DOOR_CLEAR+2*DOOR_JAMB

def school_frame(x,y,z,core=False):
    """Fixed steel lining and rebated stop. CampusDoors owns the moving leaf."""
    head=2.2795 if core else 2.31
    top=2.737 if core else 2.756
    depth=.318 if core else .302
    def part(mat,u,v,h,w,d,t):
        # u runs across the opening, positive v faces the corridor.
        if core:box(mat,x+u,y-v,z+h,w,d,t)
        else:box(mat,x+v,y+u,z+h,d,w,t)
    for s in (-1,1):
        part('iron',s*(DOOR_CLEAR+DOOR_JAMB)/2,0,top/2,DOOR_JAMB,depth,top)
        part('rail',s*(DOOR_CLEAR+.102)/2,depth/2,top/2,.019,.012,top)
        part('blackedge',s*(DOOR_CLEAR-.045)/2,.055,head/2,.045,.03,head)
    part('blackedge',0,.055,head-.01,DOOR_CLEAR-.09,.03,.02)
    part('iron',0,0,head+.043,DOOR_CLEAR,depth-.012,.086)
    part('iron',0,0,top-.042,DOOR_CLEAR,depth-.016,.084)
    part('c_clear',0,0,(head+top)/2,DOOR_CLEAR,.017,top-head-.15)
    part('rail',0,0,(head+top)/2,.044,.096,top-head-.15)

def panel_bay(x,y,d,z,side,f,text):
    oldsign=T.sign;oldbox=T.box;olddoor=T.door
    def walls(m,*args):
        if m!='t_sign':oldbox(m,*args)
    def frame(x,y,z,w=1.32,opened=False):
        if not opened:return olddoor(x,y,z,w,False)
        school_frame(x,y,z)
        if text in ('阅览','化学实验室'):return
        # Line both returns all the way to the frame. The long panel follows
        # the sill, while the short one dies into the transverse partition.
        for s in (-1,1):
            span=(1.36-.107 if s==(1 if side else -1) else d-1.36)-w/2
            centre=y+s*(w+span)/2
            oldbox('c_panel',x-.138,centre,z+.722,.074,span,1.17)
            oldbox('t_plinth',x-.153,centre,z+.092,.065,span,.144)
            for j in (1,2,3):
                oldbox('c_grout',x-.176,centre,z+.32*j,.008,span,.006)
            count=max(1,round(span/.61))
            for j in range(1,count):
                oldbox('c_grout',x-.175,centre+span*(j/count-.5),z+.72,.008,.006,1.15)
    try:
        T.sign=lambda *a:None;T.box=walls;T.door=frame
        _facade(x,y,d,z,2+side,f,True,door_width=DOOR_ROUGH)
    finally:T.sign=oldsign;T.box=oldbox;T.door=olddoor
    plaque(x+3.48,y+(d-1.36 if side else 1.36),z,text)

_facade=T.classroom_bay
def recess(x,v,d,z,f):
    # A real passage, including the head beam, between the sky bridge and the gallery.
    for edge in [v,v+d]:
        box('t_wall',x-1.55,edge,z+1.768,10.06,.202,3.536)
        box('t_plinth',x-1.55,edge,z+.146,10.08,.233,.286)
    for i in (x-6.59,x+3.48):
        box('tile',i,v+d/2,z+3.19,.258,d,.757)
        for t in (-1,1):box('tile',i,v+d/2+t*(d*.5-.53),z+1.413,.259,1.061,2.826)
    for j in (-3,1):box('t_tube',x+j,v+d*.5,z+3.457,1.269,.223,.051)

def short_room(x,v,d,z,f):
    # A spare half bay gets a small reading alcove, leaving the south end of the corridor free.
    panel_bay(x,v,d,z,0,f,'阅览')
    for t in (-1,1):
        box('t_wall',x-1.55,v+d*.5+t*(d*.5-.051),z+1.774,10.082,.102,3.548)
        box('t_plinth',x-1.55,v+d*.5+t*(d*.5-.11),z+.086,10.082,.013,.169)
    for u in (-4.65,-1.73,1.26):box('t_tube',x+u,v+d*.5,z+3.416,.271,1.28,.055)

def read_furniture():
    group('Reading')
    gen=random.Random(240)
    for i in range(5):
        x=(i-2)*1.62
        box('umber',x,5.765,1.112,1.6,.061,2.2)
        for s in (-1,1):box('oak',x+s*.787,5.578,1.112,.036,.386,2.214)
        for k in range(7):
            box('oak',x,5.578,.109+.348*k,1.59,.39,.039)
            if k==6:break
            u=-.737
            for j in range(gen.randint(8,14)):
                w=gen.uniform(.045,.115);h=gen.uniform(.206,.313)
                box(gen.choice(['bookgreen','bookred','bookblue','peach','pages','library']),
                    x+u+w/2,5.532,.131+.348*k+h/2,w,.262,h)
                u+=w+.005
    for x in (-2.59,.61):
        box('oak',x,2.817,.789,2.18,1.096,.068)
        for t in (-1,1):
            for s in (-1,1):
                box('iron',x+t*.968,2.817+s*.449,.391,.05,.05,.723)
                u=x+t*.564;v=2.817+s*.902
                box('umber',u,v,.446,.44,.432,.049)
                box('oak',u,v+s*.191,.778,.44,.055,.33)
                for a in (-1,1):
                    box('iron',u+a*.17,v,.237,.032,.36,.433)
                box('pages',u-.045,2.817+s*.267,.844,.341,.234,.039,t*.14)
    box('c_board',-1.42,.146,1.827,4.18,.074,1.384)
    box('c_frame',-1.42,.205,1.142,4.322,.11,.056)
    K.sign('chalk','静  读',-1.42,.191,1.825,1.652,.285,pi)

def wings(rooms,reading):
    T.R.seed(35121)
    oldroom=T.room
    try:
        T.room=lambda *a:None
        for idx,(zone,name,west,east,front,d,total) in enumerate(WINGS):
            for j,x in enumerate((west,east)):
                label=name+(' · 东翼' if j else ' · 西翼')
                target=zone+('_East' if j else '_West')
                plan={};gaps=set()
                for f in range(4):
                    if f==0:firsts=[2,4,7,9] if total==12 else [2,4,8]
                    elif f==3 and total!=12:firsts=[1,3]
                    else:firsts=[1,3,5,7,9] if total==12 else [1,3,5,7]
                    if j and f in (1,2):
                        bridge=8 if total==12 else 9
                        gaps.add((f,bridge))
                        firsts=[k for k in firsts if bridge not in (k,k+1)]
                    for ordinal,k in enumerate(firsts):
                        number=(f+1)*100+(0 if j==int(idx!=1) else 10)+ordinal+1
                        rooms.append(roomdata(zone,number,x-1.55,front+k*d,.12+f*FLOOR,2*d))
                        for l in (0,1):plan[f,k+l]=(l,roomnumber(number))
                def fill(u,y,p,z,i,f,sample):
                    if (f,i) in gaps:recess(u,y,p,z,f)
                    elif (f,i) in plan:
                        side,num=plan[f,i]
                        panel_bay(u,y,p,z,side,f,num)
                    else:
                        short_room(u,y,p,z,f)
                        reading.append(transform(u-1.55,y,z,sy=p/6.08))
                T.classroom_bay=fill
                T.edition(x,front,d,total,4,name,j==int(idx!=1),idx,bool(j),connected=True)
                group(label)
                for f in range(4):
                    h=.12+FLOOR*f
                    bridge=f in (1,2)
                    if j and bridge:
                        box('t_tube',x-1.83,front+.603,h+3.405,1.263,.209,.063)
                    for s in (-1,1):
                        if bridge and ((s<0)==bool(j)):continue
                        box('t_plinth',x+s*6.48,front+d*.5,h+.088,.061,d,.147)
                    side_portal=bridge and not j
                    K.sign('t_sign',str(f+1)+'F',x+6.469,front+(.78 if side_portal else .5*d),
                           h+2.37,1.01 if side_portal else 1.19,.51,-pi*.5)
                K.G[target]=K.G.pop(label)
            T.crosswalk(west+T.HALF,east-T.HALF,front+.5*d,4.103,3,name,idx,False,front_edge=front)
            K.G[zone+'_Bridge']=K.G.pop(name+' · 前连廊')
    finally:
        T.room=oldroom;T.classroom_bay=_facade

def open_annex(label,x,a,b,width,stories,zone,offset,rooms):
    # Lower projecting blocks. Use the original outlines and roof silhouette.
    group(label)
    doorbay=5.89 if b-a>25 else 5.44
    n=2 if b-a>25 else 1
    d=(b-a-doorbay)/(2*n)
    joint=next(front for key,_,_,_,front,_,_ in WINGS if key==zone)-b
    for f in range(stories):
        z=.12+f*FLOOR
        # The front block is inset from the tall wing. A supported threshold
        # closes the construction joint without moving the classrooms.
        box('t_rim',x,b+joint/2,z-.108,width,joint,.217)
        if not f:box('t_rim',x,(a+b)/2,z-.108,width,b-a,.217)
        else:
            box('t_rim',x,(a+b+doorbay)/2,z-.108,width,b-a-doorbay,.217)
            box('t_rim',x+4.38,a+doorbay*.5,z-.108,4.82,doorbay,.217)
        if f<stories-1:T.stairs(x,a,doorbay,z,f)
        elif f:T.gallery(x+2.018,a+doorbay/4,z,doorbay/2)
        for j in range(n):
            y=a+doorbay+2*j*d;num=(f+1)*100+offset+j
            rooms.append(roomdata(zone,num,x-1.55,y,z,2*d))
            for k in (0,1):
                panel_bay(x,y+k*d,d,z,k,f,roomnumber(num))
                T.gallery(x+6.61,y+(k+.5)*d,z,d) if f else None
        for edge in [-6.61,6.61]:
            box('tile',x+edge,a+doorbay*.5,z+.468,.238,doorbay,.936)
            box('tile',x+edge,a+doorbay*.5,z+3.255,.238,doorbay,.84)
            box('white',x+edge,a+doorbay*.5,z+FLOOR-.162,.383,doorbay,.362)
            T.window(x+edge,a+doorbay*.5,z+.926,doorbay-.57,1.91,cols=6,clear=True)
            for k in (-1,1):box('white',x+edge,a+doorbay*.5+k*(doorbay*.5-.146),z+1.839,.38,.319,3.678)
        for sign in (-1,1):
            for i in range(2*n+1):
                box('white',x+sign*6.565,a+doorbay+d*i,z+1.89,.474,.434,3.78)
        for i in range(2*n+1):
            edge=a+doorbay+d*i
            box('white',x+3.465,edge,z+1.89,.354,.297,3.78)
            box('t_rim',x+5.136,edge,z+3.458,3.03,.307,.448)
            box('white',x-1.55,edge,z+3.507,10.084,.304,.504)
        box('white',x,a,z+3.187,13.6,.28,1.168)
        box('tile',x-1.63,a,z+1.387,10.27,.22,2.774)
        for i in (-4.55,0):A.window(x+i,a-.137,z+1.918,3.44,1.773,4)
        if f:
            box('tile',x+5.093,a,z+1.384,3.253,.226,2.768)
            A.window(x+5.1,a-.133,z+1.926,2.29,1.716,4)
        else:
            # The facade stops at +3.505 but the entrance jamb starts at
            # +3.642. Return the brickwork behind the jamb and canopy.
            box('white',x+3.568,a,z+1.326,.2,.258,2.652)
            for i in (3.69,6.54):box('t_jamb',x+i,a,z+1.323,.096,.198,2.647)
            box('t_jamb',x+5.114,a,z+2.574,2.963,.206,.138)
            box('t_sill',x+5.11,a-.625,z-.055,3.09,1.334,.104)
            box('white',x+5.11,a-.789,z+2.828,3.528,2.102,.21)
            roof('roof',x+5.11,a-.789,z+2.931,3.571,2.157,.498)
        if width>14:
            for sign in (-1,1):
                plane=x+sign*(width/2-.1)
                lights=[(a+(k+.5)*(b-a)/3,(b-a)/3-1.213,z+.979,1.96) for k in range(3)]
                wall_with_openings('tile','x',plane,z,z+FLOOR,lights,a,b,.209)
                for mid,w,sill,height in lights:
                    T.window(plane,mid,sill,w,height,cols=6,clear=True)
                for y in (a,b):box('white',x+sign*8.044,y,z+1.865,2.708,.233,3.735)
    top=.12+stories*FLOOR
    box('white',x,(a+b)/2,top-.023,width+.501,b-a+.26,.339)
    if stories==2:roof('roof',x,(a+b)/2,top+.144,width+.725,b-a+.429,1.561)
    else:
        for s in (-1,1):
            box('roof',x+s*(width/2-.646),(a+b)/2,top+.211,1.815,b-a+.238,.163)
            box('roof',x,(a+b)/2+s*((b-a)/2-.852),top+.224,width+.574,1.902,.176)

def additions(rooms):
    for idx,(zone,_,west,east,front,_,_) in enumerate(WINGS):
        if idx==2:
            open_annex('Cui_FrontWest',-98.2,186.8,front-.13,18.8,1,zone,21,rooms)
            continue
        for j,x in enumerate((west,east)):
            open_annex(zone+('_FrontEast' if j else '_FrontWest'),x,49.8 if idx==1 and j else 38.,front-.15,
                       13.6,2,zone,21+j*4,rooms)


# Model geometry. The public archive confirms the fixtures, not their count or handedness.
MAIN_W=39.6
STAIR_W=6.11
MAIN_D=(MAIN_W-STAIR_W)/6
MAIN_N=193.16
MAIN_WID=1.319
MAIN_H=4.1/3.78

def centre_wings(rooms):
    for s in (-1,1):
        target='CultureEast' if s>0 else 'CultureWest'
        left=s*39.8-MAIN_W/2
        stair=left+MAIN_W-STAIR_W if s>0 else left
        origin=left if s>0 else left+STAIR_W
        group(target)
        for f in range(4):
            h=DECK+f*4.1
            if not f:box('white',s*39.8,192.01,h-.131,39.671,16.38,.262)
            else:
                box('white',origin+3*MAIN_D,192.01,h-.131,6*MAIN_D,16.38,.262)
                box('white',stair+.5*STAIR_W,186.143,h-.131,STAIR_W,4.76,.262)
                # Bridge the last 30 mm from the tower landing to the slab.
                box('white',s*19.985,192.01,h-.131,.03,16.38,.262)
            box('white',s*19.965,193.159,h+2.05,.14,13.536,4.1)
            if f<3:
                group('Turn')
                T.stairs(1.55,0,STAIR_W,0,f)
                moveparts('Turn',(0,0,0),(stair,MAIN_N,h),fx=MAIN_WID,fz=MAIN_H,angle=-pi/2)
                merge('Turn',target)
            else:
                # Cap the empty half of the final stair opening.
                u=stair+STAIR_W*.25
                box('band',u,188.416,h+.464,STAIR_W/2,.171,.928)
                box('white',u,188.416,h+.956,STAIR_W/2,.222,.087)
                box('rail',u,188.416,h+1.114,STAIR_W/2,.066,.058)
                for k in range(5):
                    cyl('rail',stair+.071+k*.73,188.416,h+1.036,.023,.164,8)
            for room in range(3):
                x=origin+room*2*MAIN_D
                number=(f+1)*100+(room+1 if s==1 else 6-room)
                lab=(s==1 and f==0 and room==0)
                rooms.append(roomdata('Culture',number,x,MAIN_N,h,MAIN_D*2,90,lab))
                for j in (0,1):
                    group('Module')
                    panel_bay(1.55,j*MAIN_D,MAIN_D,0,j,f,'化学实验室' if lab else roomnumber(number))
                    moveparts('Module',(0,0,0),(x,MAIN_N,h),fx=MAIN_WID,fz=MAIN_H,angle=-pi/2)
                    merge('Module',target)
                for k in (0,1):
                    u=x+k*MAIN_D
                    box('white',u,193.16,h+3.774,.321,13.345,.623)
                    box('t_tube',u+MAIN_D*.5,185.146,h+3.716,1.251,.258,.061)
            # Stairwell exterior walls. Full glass on the north-facing mid landing.
            for y in (199.866,):
                box('tile',stair+.5*STAIR_W,y,h+.59,STAIR_W,.271,1.18)
                box('tile',stair+.5*STAIR_W,y,h+3.509,STAIR_W,.271,1.182)
                for u in (stair+.38,stair+STAIR_W-.38):
                    box('tile',u,y,h+2.112,.76,.271,1.946)
                group('StairFrame')
                T.window(0,0,0,STAIR_W-1.46,1.801,cols=5,clear=True)
                moveparts('StairFrame',(0,0,0),(stair+.5*STAIR_W,y,h+1.165),angle=-pi/2)
                merge('StairFrame',target)
            end=s*59.56
            # The stair void has no intermediate floor against the end
            # elevation. Continue the wall across the full storey height.
            box('tile',end,193.948,h+2.05,.258,12.21,4.1)
            for j in (0,1):
                A.window(end+s*.158,191.064+5.827*j,h+2.252,3.39,1.755,4,s*pi*.5)
            if f==3:box('white',stair+.5*STAIR_W,193.99,h+3.804,STAIR_W,12.17,.412)
            box('white',stair+.5*STAIR_W,199.806,h+3.936,STAIR_W,.508,.328)
            box('t_sign',end-s*.15,189.675,h+2.134,.068,1.081,.751)
            K.sign('t_ivory',str(f+1)+'F',end-s*.188,189.675,h+2.134,.829,.426,-s*pi*.5)
            if f:
                box('band',s*39.8,183.79,h+.469,MAIN_W,.223,.935)
                box('white',s*39.8,183.79,h+.977,MAIN_W,.303,.128)
                box('rail',s*39.8,183.79,h+1.17,MAIN_W,.058,.061)
                for k in range(8):
                    cyl('rail',left+(k+.5)*4.95,183.79,h+1.093,.022,.164,8)
                box('band',s*59.54,185.827,h+.488,.236,3.97,.975)
                box('white',s*59.54,185.827,h+1.008,.287,3.97,.128)
            box('white',s*39.8,183.79,h+3.641,39.76,.478,.681)
        for j in range(9):
            x=left+4.95*j
            box('white',x,183.79,DECK+8.19,.457,.481,16.38)
            box('plinth',x,183.794,DECK+.264,.513,.517,.536)
        for j in range(7):
            # Door-side returns run from the apron into the roof slab. Use
            # the classroom grid here, not the wider arcade column pitch.
            box('white',origin+j*MAIN_D,MAIN_N-5.03*MAIN_WID,DECK+8.19,.321,.396,16.38)
        for x in [origin+j*MAIN_D for j in range(7)]+[s*59.56]:
            box('white',x,199.941,DECK+8.174,.428,.513,16.348)
            cyl('rail',x+.06,200.251,DECK+8.172,.062,16.34,8)
            for f in range(4):cyl('chalkmetal',x+.06,200.251,DECK+f*4.1+.671,.073,.071,8)
        box('white',s*39.8,192.01,DECK+16.323,40.48,17.221,.48)
        roof('roof',s*39.8,192.01,DECK+16.563,40.74,17.45,2.05)
    group('Hall')
    for sign in (-1,1):
        for y in (183.,187.,195.,199.):
            box('c_frame',sign*2.842,y,DECK+1.933,.086,3.204,2.325)
            box('library',sign*2.781,y,DECK+1.933,.052,3.154,2.276)
            box('bronze',sign*2.747,y,DECK+1.01,.018,2.724,.019)
        for j,txt in enumerate(('人本','和谐','','至善','日新') if sign==1 else ('文英楼','文慧楼','文萃楼','文华楼','枝江一中')):
            if j!=2:K.sign('t_ivory',txt,sign*2.747,183.+4*j,DECK+1.976,2.13,.582,-sign*pi*.5)
    for y in (182.,186.,190.,194.,198.,202.):
        box('chalkmetal',0,y,DECK+3.813,1.933,.449,.089)
        box('t_tube',0,y,DECK+3.762,1.794,.413,.04)
    # Original rear script had no physical backing and floated 3.5 m from the exterior.
    box('white',0,203.803,DECK+10.486,20.876,.334,3.886)
    box('tile',0,204.007,DECK+10.486,20.41,.082,3.548)
    for z in (8.545,12.441):
        box('cap',0,203.839,DECK+z,21.21,.638,.143)
    for x in (-9.739,-4.9,0,4.9,9.739):
        for z in (8.598,12.405):
            box('iron',x,202.138,DECK+z,.105,3.247,.134)

def ramp(m,x0,x1,y0,y1,z0,z1,bottom=-.17):
    mesh(m,[(x0,y0,bottom),(x1,y0,bottom),(x1,y1,bottom),(x0,y1,bottom),
            (x0,y0,z0),(x1,y0,z0),(x1,y1,z1),(x0,y1,z1)],
         [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])

def swath(m,x0,x1,y0,y1,z0,z1):
    mesh(m,[(x0,y0,-.264),(x1,y0,-.264),(x1,y1,-.264),(x0,y1,-.264),
            (x0,y0,z0),(x1,y0,z1),(x1,y1,z1),(x0,y1,z0)],
         [(0,3,2,1),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])

def terrain():
    # Back of the main building: total fall and widths are assumptions, expressed once.
    group('Terrace')
    base=DECK-.009
    def plinth(x0,x1,y0,y1,top,m='pave',bottom=-.128):
        box(m,.5*(x0+x1),.5*(y0+y1),.5*(top+bottom),x1-x0,y1-y0,top-bottom)
    # The front court climbs very gently, preserving the level manhole and flag platform.
    ramp('pave',-27,27,163.,178.,.052,base)
    for x in (-16.55,-11.595,11.595,16.55):
        ramp('darkedge',x-.088,x+.088,163,178,.057,base+.005)
    for j in range(1,10):
        y=163.+1.5*j
        z=.052+(base-.052)*j/10
        ramp('mortar',-26.91,26.91,y-.005,y+.005,z+.003,z+.0037)
    # Edge transitions and separate front approaches to the laboratory arcades.
    for s in (-1,1):
        l,h=sorted((s*27.,s*60.248))
        ramp('pave',l,h,166.,178.,.053,base)
        for j in range(3):
            u=s*(28.+15.28*j)
            ramp('cap',u-.11,u+.11,166.,178.,.061,base+.008)
        a,b=sorted((s*26.77,s*27.18))
        ramp('cap',a,b,163,178,.093,base+.046)
        # Outer sidewalk returns to existing road level beside both teaching wings.
        a,b=sorted((s*60.248,s*65.736))
        swath('stoneface',a,b,178.,201.24,base if s==1 else .068,.068 if s==1 else base)
        for y in (178.084,201.138):
            swath('cap',a,b,y-.08,y+.08,base+.057 if s==1 else .125,.125 if s==1 else base+.057)
        a,b=sorted((s*20.181,s*60.248))
        plinth(a,b,179.,199.417,base-.037,'tile')
        a,b=sorted((s*5.677,s*60.248))
        plinth(a,b,201.18,BACK,base-.003)
        ramp('stoneface',a,b,BACK,211.07,base-.003,REAR)
        # Inlaid joints are parallel to the short ramp. No submerged flat collision at the last riser.
        for j in range(10):
            u=s*(6.25+5.76*j)
            ramp('cap',u-.028,u+.028,BACK,211.07,base+.002,REAR+.005)
    plinth(-60.248,60.248,178.,201.2,base-.014)
    plinth(-20.187,20.187,201.19,BACK,base+.001)
    end=BACK+TREAD*TREADS
    plinth(-5.677,5.677,end,211.07,REAR)
    # Broad stone treads, granite nosings, shallow grooves and inset channels.
    for k in range(TREADS):
        h=base+(REAR-base)*k/TREADS
        start=BACK+TREAD*k
        plinth(-5.712,5.712,start-.004,start+TREAD,h,'graystep')
        plinth(-5.711,5.711,start+TREAD-.087,start+TREAD+.013,h+.004,'darkedge',h-.045)
        for off in (.13,.162):
            box('groove',0,start+TREAD-off,h+.002,11.416,.013,.005)
        for j in range(-4,5):
            x=(j+(k%2)*.5)*1.209
            box('mortar',x,start+TREAD*.5,h+.001,.009,TREAD-.008,.004)
    for s in (-1,1):
        a,b=sorted((s*5.51,s*5.877))
        ramp('darkedge',a,b,BACK-.22,end+.28,base+.206,REAR+.143)
        ramp('cap',a-.026,b+.026,BACK-.22,end+.28,base+.267,REAR+.204)
        for x in [s*5.669]:
            for k in range(5):
                y=BACK-.12+(end-BACK+.328)*k/4
                h=base+.274+(REAR-base-.061)*k/4
                cyl('rail',x,y,h+.347,.036,.742,10)
                cyl('chalkmetal',x,y,h+.024,.087,.084,12)
            for h in (.39,.728):
                beam('rail',(x,BACK-.333,base+h+.349),(x,end+.349,REAR+h+.155),.046,12)
            for y,h in [(BACK-.315,base+1.074),(end+.322,REAR+.892)]:
                ball('rail',x,y,h,.061,.068,.063,8)
        # Sloping cheeks beside the stair return into the sidewalk.
        l,h=sorted((s*5.878,s*6.254))
        ramp('tile',l,h,BACK-.07,211.115,base+.08,REAR+.045)
        ramp('cap',l-.028,h+.028,BACK-.07,211.115,base+.153,REAR+.118)
        for x in (s*7.225,s*13.115,s*19.63):
            box('darkedge',x,202.474,base+.032,.789,1.223,.061)
    # Rainwater grates. Keep these flush to avoid snagging a walking capsule.
    box('iron',0,end+.417,REAR+.003,10.816,.221,.017)
    for i in range(109):box('rail',i*.0986-5.31,end+.417,REAR+.013,.03,.205,.012)
    for y in (BACK-.219,BACK-1.072):
        box('darkedge',0,y,base+.003,10.943,.055,.012)
    group('TerracePlants')
    gen=random.Random(287)
    for s in (-1,1):
        for x in [8.84,14.16,24.,32.81,42.46,51.72]:
            x*=s
            box('plinth',x,202.656,base+.272,2.672,1.332,.537)
            box('cap',x,202.656,base+.562,2.771,1.431,.085)
            box('iron',x,202.656,base+.602,2.602,1.282,.018)
            for j in range(15):
                u=x+gen.uniform(-1.115,1.115);y=202.656+gen.uniform(-.416,.416)
                ball(gen.choice(['grove','boxwood']),u,y,base+.725,.319,.264,.216+gen.random()*.205,7)
                if j%3==0:ball('flowerwhite',u,y,base+1.071,.101,.084,.073,6)
    # Large leaves and a warm limestone school stone seen in the archive.
    group('GardenStone')
    ball('stonevein',0,0,1.107,.681,.448,1.271,12)
    for j,ch in enumerate('天道酬勤'):
        z=1.898-.398*j
        y=-.448*sqrt(max(0,1-((z-1.107)/1.271)**2))-.014
        carved(ch,0,y,z,.302,.308,depth=.016,family='STXINGKA.TTF')
    for k in range(17):
        a=pi*2*k/17
        ball('boxwood',.691*cos(a),.481*sin(a),.164,.244,.204,.177,6)


def chemistry():
    # References show an uninterrupted green chalkboard, dark counters,
    # single bowls, curved white swan necks, cream curtains, and light cabinets.
    group('Laboratory')
    x0=20.
    y0=MAIN_N
    h=DECK
    length=2*MAIN_D
    # Coordinates local to the room. X is across the desks, Y points to the board.
    for y,s in ((.11,1),(length-.107,-1)):
        box('ecru',0,y,1.947,13.28,.214,3.894)
        box('c_panel',0,y+s*.124,.616,13.193,.034,1.231)
        box('plinth',0,y+s*.137,.097,13.176,.056,.194)
        box('whitecoat',0,y+s*.142,1.222,13.196,.072,.038)
    box('c_terra',0,length*.5,.014,13.154,length-.197,.031)
    for i in range(-9,10):
        box('mortar',i*.652,length*.5,.031,.007,length-.21,.003)
    for j in range(17):
        box('mortar',0,.293+.652*j,.031,13.014,.007,.003)
    box('c_panel',-6.472,length*.5,.471,.094,length-.4,.882)
    box('c_panel',6.472,length*.5,.664,.094,length-2*(1.36+DOOR_ROUGH/2),1.191)
    # pleated, softly gathered curtains
    beam('rail',(-6.178,.27,3.34),(-6.178,length-.27,3.34),.027,12)
    for i,(v,w) in enumerate(((.801,1.01),(2.063,1.35),(5.44,1.304),(9.427,1.13),(10.341,.704))):
        vs=[];fs=[]
        for j in range(12):
            for k in range(39):
                t=k/38;b=j/11
                vs.append((-6.127+.074*cos(t*42.32+b*.42)+.032*b,v+w*(t-.5)*(1.07-.217*b),
                           .413+.048*cos(t*42.32)*(1-b)+2.886*b))
                q=len(vs)-1
                if k*j:fs.append((q-40,q-39,q,q-1))
        mesh('t_cream',vs,fs,True)
        for j in range(7):cyl('bronze',-6.129,v+.85*w*(j/6-.5),3.321,.019,.092,8)
    # smooth green board and chalk trough
    box('chalkmetal',0,length-.255,1.999,6.519,.112,1.988)
    box('laboratory',0,length-.318,2.,6.421,.045,1.884)
    box('rail',0,length-.378,1.017,6.64,.176,.039)
    box('chalkmetal',0,length-.466,1.036,6.642,.021,.061)
    for v in (-1,1):
        box('paintwhite',3.371*v,length-.366,1.995,.064,.079,2.016)

    for k in range(3):
        box('chalk',1.314+.162*k,length-.404,1.047,.119,.019,.021,-.15*k)
    box('oak',-1.863,length-.401,1.089,.213,.103,.089)
    for y in (2.05,4.484,6.921,9.185):
        for x in (-4.214,0,4.214):
            for s in (-1,1):
                cyl('rail',x,y+s*.503,3.667,.009,.371,6)
            box('ceramic',x,y,3.49,.41,1.332,.066)
            for s in (-1,1):box('sun',x+s*.077,y,3.446,.082,1.271,.041)
    # pale cabinets with storage behind glazed upper doors
    for i in range(6):
        u=(i-2.5)*1.881
        box('ceramic',u,.457,1.37,1.855,.465,2.68)
        box('library',u,.711,1.782,1.712,.018,1.485)
        for j in range(5):box('rail',u,.864,1.021+j*.38,1.753,.361,.036)
        for s in (-1,1):
            box('paintwhite',u+s*.447,.729,.542,.883,.052,.903)
            box('iron',u+s*.105,.776,.811,.025,.036,.176)
            box('ceramic',u+s*.844,.894,1.787,.059,.329,1.561)
            box('acrylic',u+s*.418,1.038,1.79,.812,.019,1.467)
            box('rail',u+s*.026,1.055,1.79,.019,.019,1.481)
        for k in range(5):
            for j in (0,2):
                cyl('ceramic',u-.638+k*.288,.914,1.154+j*.38,.074,.202,10)
                cyl('laboratory',u-.638+k*.288,.914,1.272+j*.38,.063,.036,10)
    # Work surfaces are built around the openings. A sink is a recessed bowl, not a decal.
    def station(x,y,tutor=False):
        H=.892 if not tutor else .988
        W=2.641 if not tutor else 3.658
        D=.864
        box('stool',x,y,.091,W-.122,D-.17,.126)
        box('paintwhite',x,y,(H-.215)*.5,W-.092,D-.102,H-.292)
        # The cabinet frame runs under the two counter sections but leaves the bowl hollow.
        for s in (-1,1):
            u=x+s*(W*.25+.1895)
            box('paintwhite',x+s*(W*.25+.155),y,H-.154,W*.5-.402,D-.102,.209)
            box('paintwhite',x,y+s*.307,H-.154,.762,.145,.209)
            box('ceramic',x,y+s*(D/2-.033),H*.499,.765,.04,H-.192)
            for q in (-1,1):
                box('chalkmetal',x+q*.289,y+s*(D/2-.002),H*.771,.019,.038,.157)
            box('blackedge',u,y,H-.048,W*.5-.379,D+.011,.048)
            box('counter',u,y,H-.011,W*.5-.379,D+.018,.044)
            for j in (-1,1):
                v=y+j*(D/2-.033)
                box('ceramic',u,v,H*.499,W*.5-.428,.04,H-.192)
                box('chalkmetal',u,v+j*.039,H*.799,.217,.039,.031)
            v=y+s*.327
            box('counter',x,v,H-.032,.772,.236,.078)
            box('ceramic',x+s*.354,y,H+.016,.073,.49,.042)
            box('ceramic',x,y+s*.227,H+.016,.725,.054,.042)
            box('basin',x+s*.311,y,H-.108,.026,.421,.26)
            box('ceramic',x,y+s*.197,H-.108,.617,.026,.268)
        box('basin',x,y,H-.235,.654,.424,.048)
        cyl('drain',x,y,H-.206,.056,.013,12)
        cyl('ceramic',x,y+.317,H+.231,.024,.451,10)
        cyl('rail',x,y+.317,H+.042,.047,.086,12)
        for j in range(10):
            def pt(k):return (x,y+.177+.14*cos(k*pi/10),H+.444+.152*sin(k*pi/10))
            beam('ceramic',pt(j),pt(j+1),.024,9)
        cyl('ceramic',x,y+.037,H+.416,.026,.086,10)
        cyl('rail',x,y+.037,H+.368,.024,.029,10)
        for s in (-1,1):
            beam('ceramic',(x,y+.317,H+.083),(x+s*.126,y+.317,H+.089),.019,9)
            cyl('bookred' if s==1 else 'bookblue',x+s*.119,y+.317,H+.109,.032,.033,10)
            u=x+s*(W*.313)
            # Notebook, wooden racks, empty glass, and a simple stand.
            v=y+.134
            box('oak',u,v,H+.028,.427,.133,.032)
            # Two rails and spacers form openings so the glass continues through the rack.
            for j in (-1,1):
                box('oak',u,v+j*.045,H+.132,.422,.034,.024)
                box('umber',u+j*.194,v,H+.088,.026,.119,.109)
            for j in range(6):
                box('oak',u+(j-2.5)*.072,v,H+.132,.014,.058,.024)
            for k in range(5):
                a=u+(k-2)*.072
                cyl('acrylic',a,v,H+.145,.024,.165,11)
                ball('acrylic',a,v,H+.064,.024,.024,.022,9)
                # The side catches and lip are much brighter than a nearly transparent tube.
                for j in (-1,1):
                    cyl('glassrim',a+j*.021,v-.007,H+.147,.0028,.162,5)
                for j in range(9):
                    def rim(q):return (a+.024*cos(2*pi*q/9),v+.024*sin(2*pi*q/9),H+.228)
                    beam('glassrim',rim(j),rim(j+1),.0034,5)
                cyl('glassshade',a,v,H+.062,.022,.007,10)
            # Empty stoppered glassware, its white label left blank.
            if s<0 or tutor:
                a,b=u+.308*s,y+.146
                cyl('amber',a,b,H+.093,.067,.162,14)
                cyl('amber',a,b,H+.193,.067,.038,14,.032)
                cyl('amber',a,b,H+.223,.033,.032,14)
                cyl('ceramic',a,b,H+.254,.036,.038,14)
                cyl('pages',a,b,H+.094,.068,.063,14)
            if s>0 or tutor:
                a,b=u+.312*s,y+.143
                cyl('acrylic',a,b,H+.104,.075,.182,14)
                cyl('glassshade',a,b,H+.021,.075,.018,14)
                for j in range(11):
                    def rim(q):return (a+.075*cos(2*pi*q/11),b+.075*sin(2*pi*q/11),H+.195)
                    beam('glassrim',rim(j),rim(j+1),.004,5)
                for j in range(4):
                    box('ceramic',a,b-.075,H+.059+.033*j,.021+j%2*.018,.004,.004)
            if s==1 or tutor:
                box('pages',u,y-.186,H+.021,.362,.263,.023,.099)
                box('bookgreen',u-.013,y-.183,H+.038,.331,.199,.01,.096)
            if not tutor:
                cyl('chalkmetal',u,y-.796,.257,.038,.461,9)
                cyl('stool',u,y-.796,.066,.209,.048,12)
                cyl('chalkmetal',u,y-.796,.166,.163,.018,12)
                cyl('stool',u,y-.796,.491,.224,.062,18)
                cyl('counter',u,y-.796,.527,.209,.022,18)
        u=x-.397
        box('iron',u,y+.267,H+.026,.221,.196,.033)
        cyl('rail',u,y+.269,H+.373,.017,.679,8)
        beam('rail',(u-.032,y+.262,H+.566),(u+.138,y+.247,H+.566),.014,8)
        cyl('stool',u,y+.268,H+.569,.028,.055,8)
    for y in (2.718,4.691,6.664,8.637):
        for x in (-3.871,0,3.871):station(x,y)
    station(0,length-1.154,True)
    moveparts('Laboratory',(0,0,0),(x0,y0,h),angle=-pi/2)

def layout_header(rooms,reading):
    # Emit a single source of truth for labels, proximity audio, lighting and collision QA.
    # Regenerate it before compiling the editor, and only touch it if something changed.
    def row(r):
        x,y,z=r['x'],r['y'],r['z']
        cx,cy,cz=world(r,0,r['length']*.5,0)
        w=MAIN_WID if r['zone']=='Culture' else 1.
        return '    {%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%d,%s},'%(
            ('Ying','Hui','Cui','Culture').index(r['zone']),r['number'],cx,cy,cz,2*4.96*w,r['length'],r['yaw'],'true' if r['lab'] else 'false')
    path=ROOT/'UE/ZhijiangCampus/Source/ZhijiangCampus/CampusLayout.inl'
    aux=['    {%.4f,%.4f,%.4f,%.4f},'%(x,-y+scale[2]*3.04,z,scale[2]*6.08)
        for a in reading for x,z,y in [a['translation']] for scale in [a['scale']]]
    out='// Generated by Tools/CampusRevision.py. Units in metres, floor contact heights.\n'
    out+='inline constexpr FTeachingRoom Rooms[] = {\n'+'\n'.join(map(row,rooms))+'\n};\n'
    out+='inline constexpr FReadingRoom Readings[] = {\n'+'\n'.join(aux)+'\n};\n'
    out+='inline constexpr double MainFloor = %.5f;\n'%DECK
    out+='inline constexpr double RearBase = %.5f;\n'%REAR
    out+='inline constexpr FPublicDoor Portals[] = {\n'
    for x,y,w,c,s in sorted(public_entries):out+='    {%.5f,%.5f,%.5f,%.5f,%.5f},\n'%(x,y,w,c,s)
    out+='};\n'
    if not path.is_file() or path.read_text(encoding='utf8')!=out:path.write_text(out,encoding='utf8',newline='\n')

class Remodel:
    def __init__(self,data,matid,tint,byid):
        self.materials={m['name']:m for m in data['materials']}
        self.matid=matid;self.tint=tint
        rooms=[];reading=[]
        lettering();wings(rooms,reading);read_furniture();additions(rooms)
        centre_wings(rooms);terrain();chemistry()
        self.dormitories=[]
        residence(self.dormitories)
        dining=upper_dining()
        link_passage()
        public_entries.clear()
        seats,tables,stacks=public_halls()
        gym()
        tables.extend(hall_entries())
        for s in (-1,1):
            for j in range(9):
                if j!=1:stacks.append(transform(s*10.172,183.07+j*1.97,DECK,90))
        from MainBuilding import upper_rooms
        pcs,power=upper_rooms(tables,stacks)
        rooms.sort(key=roomsort)
        assert [roomsort(r) for r in rooms[:3]]==[0,1,2]
        assert len({(r['zone'],r['number']) for r in rooms})==len(rooms)
        self.rooms=rooms
        layout_header(rooms,reading)
        self.extra=[
            ('CoreMasonry','文华楼 · 中部外墙与排窗',[{}],1,0),
            ('MainStairs','文华楼 · 两侧六层楼梯厅',[{}],1,0),
            ('CoreRooms','文华楼 · 横廊与分室',[{}],1,3),
            ('Desktops','文华楼 · 电子阅览桌',pcs,1,6),
            ('PhysicsBench','文华楼 · 物理实验桌',power,1,6),
            ('Meeting','文华楼 · 三层会议室',[{}],1,3),
            ('SkyRoom','文华楼 · 六层天文角',[{}],1,3),
            ('Seat','综合楼 · 报告厅座椅',seats,1,6),
            ('Stack','阅览室 · 书架',stacks,1,6),
            ('LibraryTable','阅览室 · 桌椅',tables,1,6),
            ('LobbyRooms','文华楼 · 中厅阅览室',[{}],1,3),
            ('DiningSet','食堂 · 二层餐桌与托盘',dining,1,6),
            ('Reading','教学楼 · 阅览角',reading,1,6),
            ('Laboratory','文华楼 · 一层化学实验室',[{}],1,3),
            ('Hall','文华楼 · 门厅与背面校名衬板',[{}],1,3),
            ('Terrace','文华楼 · 后阶和坡道',[{}],1,0),
            ('TerracePlants','文华楼 · 后廊花池',[{}],1,0),
            ('GardenStone','庭院 · 天道酬勤',[transform(34.55,119.58,.025,-18)],1,0)]
        import Porch
        Porch.ornament()
        self.extra.extend(Porch.plant())
        self.pieces={}
        for s in list(K.G):
            self.pieces[s]=materialize(s,self.materials,self.matid,self.tint)
        self.replace=set(self.pieces)-set(['GateType','Bed','Motto']+[t[0] for t in self.extra])
        self.blend={'Gate':'GateType','Stone':'Bed','Inscription':'Motto'}
        self.instances=defaultdict(list)
        self.fans=[]
        for i,r in enumerate(rooms):
            if r['lab']:continue
            main=r['zone']=='Culture'
            template=(('Ying','Hui','Cui')[r['number']%3] if main else r['zone'])
            sx,sy,sz,length=templates[template]
            w=MAIN_WID if main else 1.
            h=MAIN_H if main else 1.
            l=r['length']/length
            pose=transform(r['x'],r['y'],r['z'],r['yaw'],w,l,h)
            self.instances[template].append(pose)
            for u in [-1.72,1.72]:
                for v in [3.99,8.671]:
                    pos=world(r,u*w,v*l,3.007*h)
                    self.fans.append(transform(*pos,yaw=(i*79+v*18+u*75)%360))
        self.extras=len(self.extra)
        print('Teaching rooms',len(rooms)-1,'chemistry lab',1,'reading',len(reading),'rotors',len(self.fans),flush=True)

    def finish(self,label,sec,places,phys,vis):
        if label in self.replace:sec=self.pieces.pop(label)
        elif label in self.blend:
            for key,items in self.pieces.pop(self.blend[label]).items():sec[key].extend(items)
        parts=label.split('_')
        if len(parts)==2 and parts[1] in ('Walls','Board','Shelf','Desks','Lamps'):
            # Recenter the original artist's classroom at its local rear wall.
            # Protect world-space UVs. This keeps the three original classes exactly in place.
            x,y,z,L=templates[parts[0]]
            for key,items in sec.items():
                for n,(v,no,uv,c,f) in enumerate(items):
                    items[n]=(v-np.array([y,x,z],'f'),no,uv,c,f)
            places=self.instances[parts[0]]
            import ClassroomFurniture
            ClassroomFurniture.rebuild(parts[0],parts[1],sec,L)
            vis=3 if parts[1]=='Walls' else 6
        if label in ('Windows','Dorm','Quilts'):
            for items in sec.values():
                for n,(v,no,uv,c,f) in enumerate(items):
                    items[n]=(v-np.array([15.54,0,0],'f'),no,uv,c,f)
            places=self.dormitories
            vis=3 if label=='Windows' else 7
        return sec,places,phys,vis

    def append(self,chunk):
        for name,title,placements,phys,vis in self.extra:
            chunk(name,title,self.pieces.pop(name),placements,phys,vis)
        assert not self.pieces,self.pieces.keys()


# Open the regular dormitory bays with instancing. Each storey keeps its corridor
# and uses the south-west bay for the stair instead of a duplicate bedroom.
def residence(placements):
    import residence as D
    D.palette()
    side=-1
    source=D.box
    sgn=D.sign
    bay=D.bay
    def casement(s,m,k,j):
        def replace_box(mat,x,y,z,w,d,h,*rest):
            if mat in ('d_glass','d_glass2','d_glass3'):
                mesh('c_clear',[(x,y-d/2,z-h/2),(x,y+d/2,z-h/2),(x,y+d/2,z+h/2),(x,y-d/2,z+h/2)],[(0,1,2,3)])
            else:source(mat,x,y,z,w,d,h,*rest)
        D.box=replace_box
        try:bay(s,m,k,j)
        finally:D.box=base
    def base(mat,x,y,z,w,d,h,*rest):
        # Remove only the old infill, corridor walls, example door and horizontal slabs.
        if mat=='d_white' and w==22.31 and d==44.8:
            if z<.1 or z>17.:source(mat,x,y,z,w,d,h,*rest)
            else:
                source(mat,0,2.22,z,22.31,40.36,h)
                source(mat,4.845,-20.18,z,12.62,4.44,h)
            return
        if mat in ('brown','d_jamb') and abs(x)<.1:return
        if mat=='d_door' and x==2.174:return
        if mat=='d_glass' and x==2.209:return
        if mat=='steel' and x==2.578:return
        if mat=='d_white' and x==1.35:return
        if mat in ('d_cool','d_wall','d_half','d_door','d_ink','d_frame','d_base','steel') and (abs(x)<1.56 or abs(x)==6.196) and y<22.4:return
        source(mat,x,y,z,w,d,h,*rest)
    D.box=base;D.sign=lambda m,txt,*a:None if txt=='１０９' else sgn(m,txt,*a)
    D.bay=casement
    try:D.structure()
    finally:D.box=source;D.sign=sgn;D.bay=bay
    group('@生活区学生公寓')
    for f in range(5):
        z=3.5*f
        if f:
            box('d_floor',0,0,z+.127,2.834,44.775,.026)
            for j in range(61):box('d_seat',0,-22.2+.74*j,z+.142,2.834,.007,.003)
            for i in (-1,0,1):box('d_seat',i*.728,0,z+.142,.007,44.77,.003)
            for y in [-19,-13,-7,-1,5,11,17]:
                box('d_light',0,y,z+3.409,1.293,.329,.095)
                box('d_sun',0,y,z+3.352,1.198,.273,.035)
        # Stairs: one landing and two flights, access from the corridor at the near end.
        if f<4:
            box('d_white',-9.054,-20.018,z+1.766,3.925,4.218,.219)
            for j in range(2):
                u,v=(-1.46,-7.16) if j==0 else (-7.16,-1.46)
                start=z+.12+j*1.75
                y=-20.967+j*1.98
                for k in range(12):
                    x=u+(v-u)*(k+.5)/12
                    h=start+1.75*(k+1)/12
                    box('d_cool',x,y,h-.111,.475,1.857,.223)
                    box('d_floor',x,y,h,.474,1.853,.014)
                y+=.87 if j==0 else -.87
                beam('d_rail',(u,y,start+1.056),(v,y,start+2.806),.037,9)
                for k in range(5):
                    cyl('d_ladder',u+(v-u)*k/4,y,start+.523+1.75*k/4,.024,1.044,8)
        # The stairwell is cut out of the upper slab. Its returns have to
        # reach the end facade and the first room, including at the header.
        box('d_white',-1.549,-20.026,z+3.138,.228,4.394,.668)
        box('d_wall',-6.28,-17.867,z+1.781,9.481,.218,3.36)
        box('d_white',-1.522,-22.126,z+1.782,.225,.261,3.36)
        box('d_ink',-1.392,-20.026,z+3.074,.112,1.043,.37)
        K.sign('d_white',str(f+1)+'F',-1.329,-20.026,z+3.061,.721,.258,pi*.5)
        if f==4:
            box('d_rail',-1.49,-21.004,z+1.186,.055,1.89,.053)
            for jj in range(6):cyl('d_ladder',-1.49,-21.81+jj*.32,z+.641,.021,1.057,8)
        for s in (1,-1):
            for j in range(10):
                m=(j-4.5)*4.44
                if s<0 and j==0:continue
                for a in (-1,1):
                    y=m+a*1.435
                    box('d_wall',1.519*s,y,z+1.788,.212,1.57,3.344)
                    box('d_half',1.487*s,y,z+.659,.183,1.576,1.111)
                    box('d_base',1.464*s,y,z+.193,.159,1.578,.133)
                    box('d_frame',1.52*s,m+.63*a,z+1.31,.221,.056,2.4)
                box('d_wall',1.522*s,m,z+2.957,.219,1.316,1.012)
                box('d_frame',1.519*s,m,z+2.431,.225,1.316,.09)
                # The room entry is fitted with a single swing leaf at runtime.
                num=100*(f+1)+j+(1 if s==1 else 10)
                box('d_ink',1.394*s,m,z+2.754,.049,.831,.256)
                K.sign('d_white',str(num),1.363*s,m,z+2.754,.607,.178,-s*pi/2)
    K.G['Residence']=K.G.pop('@生活区学生公寓')
    for x in (-236,-278,-322):
        for y in (190.4,260.8):
            for f in range(5):
                for j in range(10):
                    for s in (-1,1):
                        if s==-1 and j==0:continue
                        placements.append(transform(x,y+(j-4.5)*4.44,f*3.5,180 if s==-1 else 0))
    print('Open dormitories',len(placements),flush=True)


def upper_dining():
    import living
    # Only the second-floor box is replaced. Preserve both original exterior flights,
    # the kitchen wings, the white piers, signage, parapet and skylights.
    group('CanteenUpper')
    cx=-169.5
    floor=4.446
    def slab(x0,x1,y0,y1):
        x=(x0+x1)*.5;y=(y0+y1)*.5
        box('white',x,y,4.17,x1-x0,y1-y0,.55)
        box('l_floor',x,y,4.448,x1-x0,y1-y0,.011)
    slab(cx-23.71,cx+23.71,242.74,282.26)
    for s in [-1,1]:
        a,b=sorted((cx+23.71*s,cx+26.794*s))
        slab(a,b,242.74,243.982)
        slab(a,b,253.703,282.26)
        # Return the floor around the 2.58 m stair landing and continue the
        # perimeter beam under the upper glazing. Keep the treads uncovered.
        for lo,hi in ((23.71,23.84),(26.42,26.794)):
            slab(*sorted((cx+s*lo,cx+s*hi)),243.982,253.703)
        for j in (1,2):
            x=cx+s*26.57
            y=243.004+5.57*j
            box('white',x,y,1.978,.412,.601,3.964)
            box('plinth',x,y,.309,.472,.657,.637)
        box('white',cx+s*25.13,243.951,4.92,2.636,.173,.958)
        box('darkedge',cx+s*25.13,243.951,5.43,2.695,.199,.072)
        xlo=cx+s*23.711
        for k in range(11):cyl('rail',xlo,244.121+.763*k,4.987,.034,1.087,8)
        for h in (.47,1.068):box('iron',xlo,247.927,floor+h,.08,7.724,.064)
        # Short landing wraps behind the handrail for turning.
        for j in (0,1):
            x=xlo+s*(.06+2.623*j)
            box('white',x,243.971,4.911,.089,1.96,.86)
            box('darkedge',x,243.971,5.392,.121,1.975,.081)
    # Keep a light-filled open hall. Each window is real clear glass with two transoms.
    for s in (-1,1):
        y=262.5+s*19.56
        box('tile',cx,y,4.97,53.596,.259,1.087)
        box('body',cx,y,8.396,53.592,.267,.327)
        for j in range(11):
            x=cx+(j-5)*5.21
            box('white',x,y,6.56,.59,.462,4.41)
        for j in range(10):
            x=cx+5.21*(j-4.5)
            group('Pane')
            T.window(0,0,0,4.637,2.781,cols=7,clear=True,hi=True)
            moveparts('Pane',(0,0,0),(x,y,5.478),angle=pi*.5)
            merge('Pane','CanteenUpper')
        x=cx+s*26.57
        box('tile',x,262.5,4.941,.267,39.039,1.119)
        box('body',x,262.5,8.392,.268,39.009,.336)
        for j in range(8):
            box('white',x,243.004+5.57*j,6.59,.712,.662,4.42)
        for j in range(7):
            T.window(x,245.77+5.57*j,5.492,4.961,2.764,cols=7,clear=True,hi=True)
    box('white',cx,262.5,8.792,53.59,39.52,.51)
    box('frame',cx,262.5,9.11,53.59,39.52,.19)
    for x in (-161.68,-158.98,-156.28,cx-2.21,cx+2.21):
        box('iron',x,242.742,4.697,.091,.39,.284)
    box('ink',-158.98,242.49,4.23,7.93,.298,2.34)
    K.sign('flag','文明用餐',-158.98,242.311,4.62,5.3,.572)
    K.sign('yellow','爱惜粮食',-158.98,242.311,3.803,5.3,.572)
    box('l_plate',cx,242.612,4.78,6.23,.117,.871)
    K.sign('white','学生食堂',cx,242.531,4.78,4.08,.649)
    box('l_terrace',cx,262.5,9.208,52.68,38.66,.051)
    box('white',cx,254.4,9.649,36.2,10.88,.89)
    box('l_canopy',cx,254.4,10.14,36.52,11.17,.137)
    for j in range(18):
        box('l_silver',cx+(j-8.5)*2.1,254.4,10.258,.095,11.27,.131)
    for j in range(6):
        px=cx+7.44*(j-2.5)
        box('l_silver',px,276.79,9.75,2.32,2.03,1.19)
        cyl('shade',px,276.79,10.384,.726,.115,12)
    for side in (-1,1):
        for n in (5.1,15.652):
            for y in (248.541,259.468,270.395,277.543):
                x=cx+side*n
                box('white',x,y,6.474,.561,.561,4.162)
                box('plinth',x,y,4.911,.595,.595,.932)
                box('l_silver',x,y,8.197,.864,.864,.682)
        for d in (5.1,15.652):
            box('white',cx+side*d,262.5,8.305,.462,39.01,.521)
        for j in range(4):
            for k in range(4):
                x=cx+side*(2.648+5.185*j)
                y=247.231+8.31*k
                box('l_silver',x,y,8.057,1.803,.325,.061)
                box('lamp',x,y,8.016,1.744,.281,.029)
                for e in (-.812,.812):cyl('iron',x+e,y,8.299,.016,.471,6)
    box('l_silver',cx,276.812,5.007,34.94,1.392,1.08)
    box('l_table',cx,276.812,5.585,35.144,1.472,.131)
    box('white',cx,277.287,6.56,35.236,.228,1.866)
    box('l_reveal',cx,277.091,6.544,34.896,.11,1.721)
    box('l_silver',cx,276.943,7.344,35.212,1.362,.683)
    for j in range(9):
        x=cx+(j-4)*3.798
        box('l_plate',x,276.216,7.32,3.651,.105,.627)
        K.sign('white','%02d'%(9+j),x,276.151,7.321,.86,.392)
        for u in (-1.739,1.739):box('l_silver',x+u,276.392,6.339,.051,.179,1.401)
        for k in range(5):
            box('drain',x+(k-2)*.578,276.55,5.661,.481,.523,.043)
            box('l_step',x+(k-2)*.578,276.55,5.685,.421,.453,.024)
    group('DiningSet')
    living.dining_table(0,0)
    for s in (-1,1):
        box('l_silver',s*.772,.016,.893,.346,.429,.022)
        cyl('ceramic',s*.769,.047,.936,.107,.061,10,.123)
        cyl('basin',s*.769,.047,.967,.098,.008,10)
        for n in (0,1):
            box('oak',s*.786,.182+n*.019,.915,.231,.011,.012)
    return [transform(cx+side*(2.648+j*5.185),246.253+3.323*k,4.391)
            for side in (-1,1) for j in range(5) for k in range(9)
            if not (j>=4 and k<4)]


def link_passage():
    # East-west passage through the closed part of the rear gallery. Preserve roof, banner and columns.
    original=T.box
    def hollow(m,x,y,z,w,d,h,*rest):
        if m=='tile' and w==8.863 and abs(y-260.65)<.1:
            for sign in (-1,1):
                original(m,x,y+sign*(d/2-.068),z,w,.136,h)
                original('t_plinth',x,y+sign*(d/2-.157),z-1.61,w,.071,.322)
            for j in range(3):
                original('t_tube',x+(j-1)*2.804,y,z+1.629,1.667,.293,.068)
            return
        original(m,x,y,z,w,d,h,*rest)
    T.box=hollow
    try:T.crosswalk(-94.,-65.2,260.65,4.103,3,'文萃楼',2,1)
    finally:T.box=original
    box('white',-94.+4.532,260.65,.12+3*FLOOR+.112,9.068,4.165,.244)
    K.G['Cui_Walk']=K.G.pop('文萃楼 · 后连廊')

def casework():
    # Furniture used in the public foyer. Spines form repeating banks, each shelf has its own rhythm.
    group('Stack')
    r=random.Random(1954)
    box('umber',0,0,1.16,1.882,.06,2.32)
    for i in (-1,1):box('oak',i*.934,0,1.16,.046,.604,2.32)
    for j in range(7):
        box('oak',0,0,.081+.364*j,1.841,.606,.047)
        if j==6:break
        for s in (-1,1):
            u=-.841
            for k in range(r.randint(11,19)):
                w=r.uniform(.057,.093);h=r.uniform(.194,.321)
                box(r.choice(['library','bookred','bookblue','bookgreen','pages','peach']),u+w/2,.149*s,.105+.364*j+h/2,w,.231,h)
                u+=w+.004
    group('Seat')
    box('iron',0,0,.244,.099,.351,.436)
    box('iron',0,0,.035,.304,.42,.058)
    box('umber',0,.123,.401,.479,.462,.062)
    box('Lacquer',0,.115,.465,.467,.452,.092)
    box('umber',0,-.108,.792,.489,.105,.812)
    box('Lacquer',0,-.035,.794,.463,.099,.781)
    box('Lacquer',0,-.076,1.191,.456,.085,.042)
    box('d_ink',0,-.166,.914,.113,.013,.061)
    for i in range(2):
        x=i*.277
        box('iron',x,-.174,.591,.015,.044,.083)
    box('oak',0,-.19,.611,.376,.049,.041)
    box('umber',.267,.095,.557,.064,.444,.367)
    box('oak',.267,.086,.757,.071,.485,.058)
    group('LibraryTable')
    box('oak',0,0,.798,2.4,1.211,.076)
    for i in (-1,1):
        box('umber',i*1.079,0,.424,.09,1.121,.762)
        box('iron',i*1.079,0,.072,.141,1.164,.09)
        for j in (-1,1):
            x=.592*i
            y=.982*j
            box('iron',x,y,.252,.053,.044,.504)
            box('iron',x,y,.029,.422,.336,.041)
            box('bookgreen',x,y,.463,.454,.432,.074)
            box('teak',x,y+.186*j,.772,.451,.051,.251)
            for s in (-1,1):cyl('iron',x+s*.182,y+.185*j,.635,.015,.371,7)
    box('bookgreen',-.535,.309,.871,.354,.278,.046,.176)
    box('pages',-.532,.304,.904,.352,.274,.025,.176)
    box('bookred',.416,-.311,.868,.359,.228,.054,-.115)
    box('pages',.417,-.309,.903,.354,.224,.018,-.115)
    box('iron',0,0,.853,.914,.182,.042)
    for x in (-.397,.397):cyl('bronze',x,0,1.011,.015,.284,9)
    box('library',0,0,1.171,1.141,.206,.112)
    box('sun',0,0,1.121,1.068,.18,.028)

public_entries=[]
def portal(x,y,w,h,angle=0,pairs=2):
    c,s=cos(angle),sin(angle)
    def part(m,u,v,z,W,D,H):box(m,x+c*u-s*v,y+s*u+c*v,z,W,D,H,angle)
    opening=min(3.221,w-.193)
    public_entries.append((x,y,opening,c,s))
    part('a_alu',0,0,h-.072,w,.156,.144)
    for sign in (-1,1):
        part('a_alu',sign*w*.5,0,h/2,.103,.19,h)
        part('a_alu',sign*opening*.5,0,h/2,.087,.164,h)
        if w-opening>.29:part('c_clear',sign*(w+opening)*.25,0,h/2,(w-opening)*.5,.057,h)
        # The paired glass doors and brass pulls are interactive instances.
    part('a_alu',0,0,2.684,w,.183,.131)
    part('c_clear',0,0,(2.73+h)*.5,w,.059,h-2.73)
    part('a_floor',0,-.193,.069,w+.221,1.081,.139)

def wall_with_openings(m,axis,plane,lower,upper,doors,start,end,t=.216):
    def segment(a,b,low,high):
        if b-a<.007 or high-low<.007:return
        if axis=='x':box(m,plane,(a+b)/2,(low+high)/2,t,b-a,high-low)
        else:box(m,(a+b)/2,plane,(low+high)/2,b-a,t,high-low)
    last=start
    for centre,width,z,h in sorted(doors):
        lo,hi=centre-width/2,centre+width/2
        segment(last,lo,lower,upper)
        segment(lo,hi,lower,z)
        segment(lo,hi,z+h,upper)
        last=hi
    segment(last,end,lower,upper)

def glass_light(x,y,z,w,h,n=4,a=0,trim='cream',bars=1):
    # A through-window with a narrow casement and a fixed upper transom.
    c,s=cos(a),sin(a)
    def q(m,u,v,t,W,D,H):box(m,x+c*u-s*v,y+s*u+c*v,z+t,W,D,H,a)
    mesh('c_clear',[(x+c*u,y+s*u,z+v) for u,v in [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]],[(0,1,2,3)])
    q('white',0,0,-h/2-.049,w+.139,.254,.123)
    for j in range(n+1):q(trim,w*(j/n-.5),0,0,.062,.141,h+.073)
    for v in [-.5,.5]+([.174] if bars else [])+([-.16] if bars>1 else []):q(trim,0,0,h*v,w+.06,.143,.051)

def public_halls():
    import annex
    casework()
    K.mat('Lacquer','993435',.77)
    group('Seat')
    # 4 banks of plain upholstered chairs, broken by two cross aisles.
    seats=[];stacks=[];tables=[]
    draw=annex.box
    origdoor=annex.panel_door;origwindow=annex.window
    def door(x,y,w,h,angle=0,pairs=2):
        if abs(x-77.636)<.01 or abs(x+57.039)<.02:origdoor(x,y,w,h,angle,pairs)
        else:portal(x,y,w,h,angle,pairs)
    def view(x,y,z,w,h,n=4,a=0,trim='cream',bars=1):
        if (abs(y+43.037)<.008 and x>88.31) or (abs(y-9.576)<.02 and z>4) or (
            x<0 and abs(y+43.989)<.2 and z>4):
            glass_light(x,y,z,w,h,n,a,trim,bars)
        else:origwindow(x,y,z,w,h,n,a,trim,bars)
    def shape(m,x,y,z,w,d,h,*rest):
        if m=='a_joint' and x>98 and y> -27. and z<3.5 and d>32.:
            for a,b in ((y-d*.5,-7.159),(-4.543,y+d*.5)):draw(m,x,(a+b)*.5,z,w,b-a,h)
            return
        if m=='a_joint' and x>98 and abs(y+5.851)<1.361 and h>9.:
            draw(m,x,y,6.466,w,d,6.601)
            return
        if m=='a_sand' and abs(w-45.7)<.01:
            # Keep the west shaft. The main foyer and the second storey are continuous.
            doors=[(80.343+i*4.546,4.375,0.,3.763) for i in range(6,9)]
            for i in (2,3,4,5,9):doors.append((80.343+i*4.546,3.46,.405,3.2))
            wall_with_openings('a_sand','y',-42.978,0.,4.299,doors,88.1,123.65)
            wall_with_openings('a_sand','y',-42.978,4.28,8.565,[(80.343+i*4.546,3.44,4.8,3.36) for i in range(2,10)],88.1,123.65)
            wall_with_openings('a_sand','y',-26.532,0.,8.556,[(114.75,6.31,0,3.758)],88.13,123.65)
            draw('a_sand',123.55,-34.732,4.16,.206,16.576,8.321)
            draw('a_floor',106.,-34.747,.057,35.12,16.347,.135)
            return
        if m=='a_cloud' and abs(w-29.861)<.01:
            draw('a_floor',114.75,-8.507,.064,29.857,36.185,.163)
            for s in (-1,1):
                wall_with_openings('a_cloud','x',114.75+14.855*s,0.,9.85,[(-5.851,2.589,0.,3.094)],-26.588,9.572)
            wall_with_openings('a_cloud','y',-26.587,0.,9.841,[(114.75,6.31,0.,3.758)],99.82,129.684)
            wall_with_openings('a_cloud','y',9.53,0.,5.19,[(114.75,5.139,0.,3.523)],99.82,129.684)
            wall_with_openings('a_cloud','y',9.53,5.19,9.852,[(103.06+i*4.576,3.347,5.471,2.74) for i in range(6)],99.82,129.684)
            return
        draw(m,x,y,z,w,d,h,*rest)
    annex.box=shape;annex.panel_door=door;annex.window=view
    try:annex.comprehensive()
    finally:annex.box=draw;annex.window=origwindow;annex.panel_door=origdoor
    K.G['Arts']=K.G.pop('综合楼 · 城市立面')
    K.G['Auditorium']=K.G.pop('综合楼 · 后厅')
    group('Arts')
    # Reading tables on the west side. A quiet foyer connects the two public volumes.
    for n in range(5):
        x=90.22+3.36*n
        for j in (0,1,2):tables.append(transform(x,-40.61+3.132*j,.125))
        for j in (0,1):stacks.append(transform(x+(.959-j*1.922),-29.019,.125))
    for n in range(3):
        for j in range(5):
            x=91.87+n*11.529
            y=-41.015+j*3.192
            box('white',x,y,7.84,5.686,.353,.177)
            box('sun',x,y,7.719,5.544,.253,.073)
    for x in (105.13,120.98):
        for y in (-39.43,-31.41):
            box('white',x,y,4.128,.914,.913,8.176)
            box('a_joint',x,y,.498,1.013,1.018,.812)
    for x in (106.668,120.902):
        box('teak',x,-33.856,.348,1.022,3.925,.417)
        box('library',x,-33.856,.591,1.042,3.995,.154)
        box('oak',x+.351,-33.856,.862,.225,3.941,.689)
    for j in range(10):
        x=89.51+j*3.512
        box('a_alu',x,-41.47,5.143,.077,.069,1.726)
        box('a_alu',x,-28.161,5.143,.077,.069,1.726)
    # Slim gallery edges occupy the double-height lobby.
    for y in (-41.473,-28.168):
        box('iron',105.34,y,5.972,31.881,.072,.082)
        box('a_floor',105.34,y,4.3,31.881,2.926,.195)
        box('bronze',105.34,y,4.157,31.881,.122,.114)
    box('teak',114.75,-26.897,4.593,8.257,.652,1.268)
    K.sign('t_ivory','报告厅',114.75,-27.236,4.621,3.171,.657)
    group('Auditorium')
    # Raised wooden stage, fabric wings, fixed screen, sconces and acoustic panels.
    box('teak',114.75,5.213,.581,25.917,4.918,.914)
    box('oak',114.75,5.213,1.057,25.927,4.934,.057)
    box('teak',114.75,7.518,4.541,26.115,.21,7.027)
    box('ceramic',114.75,7.369,4.526,14.371,.118,5.553)
    for h in (1.791,7.244):box('ink',114.75,7.271,h,14.564,.177,.119)
    for u in (107.525,121.975):box('ink',u,7.271,4.501,.127,.141,5.532)
    for j in range(2):
        s=1 if j else -1
        for i in range(6):box('oak',114.75+s*9.77,1.234+.262*i,.195+.074*i,2.43,.27,.114+.158*i)
        for i in range(28):
            u=114.75+s*(7.49+.212*i)
            cyl('Lacquer',u,7.071+.077*cos(i*.732),4.879,.156,7.611,8)
        for i in range(12):
            y=-24.984+2.411*i
            if abs(y+5.851)<2.52:continue
            box('teak',114.75+s*14.615,y,3.617,.23,2.211,4.863)
            for k in range(6):box('oak',114.75+s*14.47,y+.283*(k-2.5),3.597,.073,.052,4.531)
            box('sun',114.75+s*14.37,y,3.278,.055,.488,.094)
    box('Lacquer',114.75,7.014,8.327,26.651,.415,1.543)
    box('oak',114.75,6.791,8.24,25.126,.128,.109)
    for x in (109.74,119.76):
        for k in range(6):
            y=-23.883+5.268*k
            box('iron',x,y,8.616,7.571,.728,.111)
            box('sun',x,y,8.537,7.411,.624,.061)
            for a in (-3.45,3.45):cyl('rail',x+a,y,9.149,.023,1.089,6)
    for j in range(15):
        v=1.045-j*1.394
        if j>4:v-=1.58
        if j>9:v-=1.32
        if -7.0<v<-4.66 or v>-.14:continue
        for i in range(4):
            for k in range(8):seats.append(transform(114.75+(i-1.5)*6.48+(k-3.5)*.58,v,.146))
    return seats,tables,stacks


def gym():
    import annex,sports
    x,y=-101.8,-25.61
    draw=annex.box
    window=annex.window
    olddoor=annex.panel_door
    def frame(m,u,v,z,w,d,h,*rest):
        if (m=='tile' or m=='a_dark' or m=='white') and w>=52.799 and d>=36.59:
            if m=='tile':
                for s in (-1,1):
                    k=y+s*18.34
                    entries=[(x+(i-4.5)*5.28,4.339,0.,3.286) for i in (4,5)] if s<0 else []
                    windowbands=[(x+(i-4.5)*5.28,4.181,5.484,2.88) for i in range(10)]
                    wall_with_openings('tile','y',k,0.,5.25,entries,x-26.4,x+26.4)
                    wall_with_openings('tile','y',k,5.25,9.51,windowbands,x-26.4,x+26.4)
                    wall_with_openings('tile','x',x+s*26.411,0.,9.51,[(y-36.6/7,3.229,0.,3.154)],y-18.3,y+18.3)
                    for z1,h1 in [(3.683,.351),(5.183,.281),(8.649,.447),(9.484,.431)]:
                        draw('white',x,y+18.327*s,z1,53.37,.482,h1)
                        draw('white',x+26.44*s,y,z1,.49,36.61,h1)
            return
        draw(m,u,v,z,w,d,h,*rest)
    def windows(u,v,z,w,h,n=4,a=0,trim='cream',bars=1):
        if abs(abs(v-y)-18.38)<.25 and z>5:glass_light(u,v,z,w,h,n,a,trim,bars)
        else:window(u,v,z,w,h,n,a,trim,bars)
    def doors(u,v,w,h,angle=0,pairs=2):
        if u>-65:olddoor(u,v,w,h,angle,pairs)
        else:portal(u,v,w,h,angle,pairs)
    annex.box=frame;annex.window=windows;annex.panel_door=doors
    try:annex.projected_gym()
    finally:annex.box=draw;annex.window=window;annex.panel_door=olddoor
    K.G['Gym']=K.G.pop('艺体楼 · 规划推拟')
    group('Gym')
    box('oak',x,y,.051,52.66,36.623,.153)
    for j in range(67):
        box('teak',x,y+(j-33)*.533,.127,52.635,.007,.004)
    for i in (-1,1):
        for j in range(8):
            u=x+(j-3.5)*6.439
            box('iron',u,y,8.934,.175,36.228,.167)
            beam('chalkmetal',(u,y+18.035*i,8.934),(u,y,9.564),.087,7)
            for k in range(4):
                v=y+(k+.5)*4.453*i
                box('chalkmetal',u,v,8.732,.071,.067,.483)
                box('iron',u,v,8.527,2.127,.33,.107)
                box('sun',u,v,8.463,2.068,.292,.04)
        for j in range(4):
            u=x+i*(18.093+j*1.716)
            for k in (0,1,2):
                v=y+5.11+k*.674
                box('chalkmetal',u,v,.319+k*.224,1.693,.68,.399+k*.448)
                box('s_blue',u,v,.547+k*.449,1.715,.678,.065)
        K.sign('t_ivory','健 康  快 乐',x+i*26.219,y-3.95,5.072,12.245,.616,-i*pi*.5)
    group('GymCourt')
    sports.basketball(0,0)
    # White lines over the warm timber floor. Retain the artist's hoops, backboards and nets.
    K.G['GymCourt'].pop(('s_court',False))
    moveparts('GymCourt',(0,0,0),(x,y-5.561,.067))
    merge('GymCourt','Gym')
    group('GymTraining')
    for s in (-1,1):
        sports.doubles_court(s*9.12,11.764,False)
        for t in (-1,1):sports.table(s*21.72,11.725+t*1.906)
    moveparts('GymTraining',(0,0,0),(x,y,.069))
    merge('GymTraining','Gym')

def hall_entries():
    # Small rooms on either side of the entrance lobby, behind the original two rows of windows.
    # The new side passages connect to the two tower stairs on either side.
    group('LobbyRooms')
    places=[]
    for s in (-1,1):
        c=s*6.94
        for t in (-1,1):
            y=191+t*9.5
            glass_light(c,y,DECK+1.934,6.651,2.267,7,pi if t==1 else 0,'frame')
            # Carry the upper window piers down over the two lobby returns.
            for x in (s*3.036,s*10.741):
                box('white',x,y,DECK+1.933,.318,.364,3.866)
            box('tile',c,y,DECK+.405,7.816,.244,.82)
            box('tile',c,y,DECK+3.497,7.816,.244,.872)
            for p in (-1,1):box('tile',c+p*3.685,y,DECK+1.907,.718,.244,2.283)
        for t in (-1,1):
            y=191+4.69*t
            box('sun',c,y,DECK+3.679,.394,2.241,.063)
            box('t_rails',c,y,DECK+3.739,.427,2.266,.079)
        for y in (183.16,188.781,193.222,197.163):
            places.append(transform(c+s*.692,y,DECK,90 if s==1 else -90))
        wall_with_openings('tile','x',s*2.986,DECK,DECK+3.884,[(191,2.381,DECK,2.744)],181.49,200.51,.198)
        group('LobbyDoor')
        portal(s*2.986,191,2.366,2.738,-s*pi/2,1)
        moveparts('LobbyDoor',(0,0,0),(0,0,DECK))
        merge('LobbyDoor','LobbyRooms')
        box('t_sign',s*2.85,191,DECK+3.168,.079,1.39,.328)
        K.sign('t_ivory','阅览室',s*2.794,191,DECK+3.178,1.155,.221,-s*pi/2)
        box('c_terra',c,191,DECK+.006,7.837,18.754,.024)
        wall_with_openings('white','x',s*10.742,DECK,DECK+3.872,[(185.185,2.394,DECK,2.841)],181.52,200.48,.235)
        box('t_sign',s*10.58,185.184,DECK+3.17,.079,1.381,.318)
        K.sign('t_ivory','楼梯',s*10.521,185.184,DECK+3.177,1.002,.219,-s*pi/2)
    return places

