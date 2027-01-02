# -*- coding: utf-8 -*-
"""The two stepped teaching blocks and the long block behind the square.

All coordinates are in metres.  The front edge of the compound is at -Y.
The two galleries and each of the accessible rooms are modelled as open
construction, so the geometry also serves the walk-through.
"""
from math import pi, sin, cos
from random import Random
from kit import group, mat, box, cyl, beam, ball, mesh, sign, roof, block

FLOOR = 3.78
BASE = .12
HALF = 6.8
R = Random(35121)


def colors():
    for k, col in {
        'wall': '#eeeae0', 'plinth': '#718891', 'sill': '#c2d0d3',
        'rim': '#dce3e6', 'rails': '#80929b', 'door': '#633735',
        'jamb':'#412f2e', 'transom':'#30454a', 'shadow':'#172f40',
        'gl1':'#344e5e', 'gl2':'#426173', 'gl3':'#547581',
        'insideglass':'#b2d6e0', 'windowlite':'#93bdcc',
        'rooflight':'#4285b3', 'ac':'#e3e2d5', 'acgrille':'#637078',
        'board':'#124b44','board2':'#20524c','board3':'#17413b',
        'desk':'#d69f64','desk2':'#e6bf8b','leg':'#667478',
        'seat':'#b78251', 'linen':'#ede7da','cream':'#ece0bc',
        'student':'#2e6490', 'sign':'#184971','tilefloor':'#d4cec4',
        'book':'#7f9aaf','book2':'#d5a765','book3':'#9e4847',
        'clock':'#403934', 'tube':'#fff8e5', 'trunk':'#675240',
        'lawn':'#75a657', 'leaf1':'#406c3c', 'leaf2':'#537f3e',
        'leaf3':'#618e48', 'wine':'#8f3d47', 'blossom':'#e5a3a1',
        'rose':'#d95760', 'planter':'#a19a8c', 'bin':'#1b706b',
        'banner':'#c71432', 'ivory':'#fff8e5', 'whitewash':'#bdc7b7'
    }.items():
        mat('t_'+k, col, .32 if k in ('gl1', 'gl2', 'gl3','ac') else .73)


def window(x, y, z, width, height, axis='x', cols=5, inner=False, clear=False, hi=False):
    """Metal casements. The opening is split by an upper transom and mullions."""
    def p(m, u, v, h, w, d, t):
        if axis=='x':
            box(m,x+v,y+u,z+h,d,w,t)
        else:
            box(m,x+u,y+v,z+h,w,d,t)
    glass = R.choice(['t_gl1','t_gl2','glass','t_gl3','t_gl1'])
    if clear or inner:
        # Thin clear glazing across the two teaching-room elevations.
        if axis=='x':
            mesh('c_clear',[(x,y+u,z+h) for u,h in [(-width/2,0),(width/2,0),(width/2,height),(-width/2,height)]],[(0,1,2,3)])
        if clear:cols=8
    else:
        p(glass,0,0,.5*height,width,.055,height)
    frame='c_frame' if clear or inner else 'cream'
    for i in range(cols+1):
        p(frame,width*(i/cols-.5),0,.5*height,
          .082 if i in (0,cols) else .048,.136,height)
    p(frame,0,0,.72*height,width,.135,.065)
    if hi:
        p(frame,0,0,.38*height,width,.136,.049)
    p('white',0,0,height,width+.12,.205,.088)
    p('t_sill',0,0,0,width+.24,.36,.117)


def aircon(x, y, z):
    """External split unit on galvanized wall brackets."""
    box('t_ac',x-.21,y,z,.45,.94,.59)
    box('t_acgrille',x-.44,y+.36,z,.035,.015,.51)
    beam('t_acgrille',(x-.432,y-.11,z),(x-.46,y-.11,z),.247,12)
    for dz in (-.148,-.048,.05,.15):
        box('t_ac',x-.469,y-.11,z+dz,.016,.42,.016)
    for s in (-1,1):
        box('t_rails',x-.21,y+s*.37,z-.315,.52,.055,.067)


def door(x,y,z,w=1.32, opened=False):
    for d in (-1,1):
        box('t_jamb',x,y+d*(w*.5+.038),z+1.18,.25,.08,2.36)
    box('t_jamb',x,y,z+2.36,.25,w+.16,.098)
    box('t_transom',x,y,z+2.55,.057,w,.30)
    box('t_jamb',x,y,z+2.71,.24,w+.16,.07)
    if opened:
        for d in (-1,1):
            u=x-w*.25-.1;v=y+d*(w*.5-.05)
            box('c_door',u,v,z+1.16,w*.5,.083,2.32)
            for h,H in [(1.599,1.172),(.493,.648)]:
                box('c_inset',u,v,z+h,w*.367,.103,H)
                box('c_door',u,v,z+h,w*.303,.114,H-.104)
            box('c_paper',u,v,z+1.602,.248,.119,.346)
            box('steel',u-.346,v,z+.934,.072,.162,.186)
            box('steel',u-.274,v,z+.989,.166,.212,.023)
            block(u,v,w*.5,.109)
    else:
        box('t_door',x,y,z+1.15,.1,w,2.33)
        box('t_jamb',x+.058,y+.25*w,z+1.15,.025,.024,2.29)
        box('t_transom',x+.06,y-.12*w,z+1.74,.023,.46*w,.49)
        box('gold',x+.105,y+.17*w,z+1.04,.094,.165,.043)


def room(x,y,L,name):
    import classroom
    classroom.build(x,y,L,name)


def gallery(e,mid,z,length):
    # Pale projecting nosing above a blue-grey masonry panel and tubular rail.
    box('band',e,mid,z+.395,.235,length,.79)
    box('white',e,mid,z+.81,.273,length,.111)
    box('steel',e,mid,z+1.035,.06,length,.061)
    box('steel',e,mid,z+.926,.046,.04,.204)


def classroom_bay(x,y,d,z,i,f,walk,door_width=None):
    """Outward six-light window and inward door, fanlight and slider."""
    back=x-6.615
    front=x+3.48
    mid=y+.5*d
    w=d-1.22
    box('tile',back,mid,z+.474,.294,d,.95)
    box('band',back-.151,mid,z+.419,.065,d,.69)
    box('white',back,mid,z+3.261,.278,d,.732)
    for q in (-1,1):
        box('white',back,mid+q*(.5*d-.304),z+1.929,.27,.61,1.96)
    window(back,mid,z+.943,w,1.963,cols=6,clear=walk,hi=True)
    if i%2 and f>0:
        aircon(x-6.79,y+.63,z+.465)
    side=1 if i%2==0 else -1
    cw=door_width if door_width is not None else (1.8 if walk else 1.31)
    p=mid+side*(1.36-d*.5)
    # run the facade wall between its openings
    box('t_wall',front,mid,z+3.164,.202,d,.88)
    components=[(y, p-cw*.5),(p+cw*.5,y+d)]
    for u,v in components:
        if walk:
            block(front,.5*(u+v),.22,v-u)
        if v-u<1.6:
            box('t_wall',front,.5*(u+v),z+1.365,.21,v-u,2.73)
            if door_width is not None:
                box('t_plinth',front,.5*(u+v),z+.092,.26,v-u,.183)
        else:
            midwin=.5*(u+v)
            box('t_wall',front,midwin,z+.655,.21,v-u,1.31)
            for s in (-1,1):
                box('t_wall',front,midwin+s*((v-u)*.5-.264),z+2.013,.21,.528,1.429)
            window(front,midwin,z+1.31,v-u-1.06,1.426,cols=4,inner=walk)
            box('t_plinth',front,midwin,z+.092,.26,v-u,.183)
    door(front,p,z,cw,walk)
    if walk:
        box('t_sign',front+.153,p,z+2.977,.12,1.028,.351)
        sign('t_ivory','一〇一',front+.219,p,z+2.977,.808,.213,pi*.5)


def stairs(x,y,d,z,f,aisle=0.):
    # Split flights with a daylight landing beneath the stairwell windows.
    a=x+2.0
    b=x-3.23
    h=FLOOR*.5
    # Align both flights with the landing, even in the short entrance block.
    # The east tower reserves a narrow, level route beside the flights.
    box('white',x-4.91,y+.5*(d+aisle),z+h-.099,3.37,d-aisle-.12,.2)
    for t in (0,1):
        lo,hi=(aisle+.06,d*.5-.077) if t==0 else (d*.5+.077,d-.06)
        v=y+.5*(lo+hi)
        start=a if t==0 else b
        end=b if t==0 else a
        base=z+h*t
        for j in range(12):
            u=start+(end-start)*(j+.5)/12
            box('t_sill',u,v,base+h*(j+1)/12-.114,abs(a-b)/12,hi-lo,.227)
        q=y+(hi-.047 if t==0 else lo+.047)
        beam('steel',(start,q,base+.987),(end,q,base+h+.987),.036,6)
        for i in range(13):
            j=i/12
            cyl('t_rails',start+(end-start)*j,q,base+h*j+.493,.026,1.018,8)
        beam('steel',(start,q,base+.57),(end,q,base+h+.57),.02,6)
    # Structural slab over the entry in the top storey is left to the roof.
    if f==0:
        block(x-2.31,y+.5*d,8.79,d)


def edition(x,y,d,total,high,name,inner,idx,second,connected=False):
    """Long building, stair tower, continuous covered gallery and roof."""
    label=name+(' · 东翼' if second else ' · 西翼')
    group(label)
    long=idx==2
    highbay=total if long else 5
    def count(i):
        return high if i<highbay else 3
    breaks=(0,8 if long else 9)
    aisle=1.16 if connected and second else 0.
    half=HALF if connected else 6.79
    # Primary structural frame and roofs. A shared edge joins the two heights.
    for l,r,n in ([(0,highbay,high)] if long else [(0,highbay,high),(highbay,total,3)]):
        L=d*(r-l)
        m=y+.5*(r+l)*d
        for j in range(n+1):
            z=BASE+j*FLOOR
            if j in (0,n) or l!=0:
                box('t_rim',x,m,z-.113,2*half,L,.227)
            else:
                box('t_rim',x,m+.5*d,z-.113,2*half,L-d,.227)
                box('t_rim',x+(1.97+half)/2,y+.5*d,z-.113,half-1.97,d,.227)
                if aisle:
                    box('t_rim',x+(1.97-half)/2,y+.5*aisle,z-.113,half+1.97,aisle,.227)
            if j>0:
                for a in (-6.64,6.64):
                    box('white',x+a,m,z-.164,.45,L,.52)
        top=BASE+n*FLOOR
        box('white',x,m,top+.106,14.04,L+.261,.327)
        box('t_rails',x,m,top+.306,14.089,L+.27,.104)
        roof('roof',x,m,top+.354,14.14,L+.335,1.741)
        # Galvanized vent stacks beside the raised hip tiles.
        for s in (-1,1):
            for k in range(int(L/9)):
                cyl('t_sill',x+s*5.8,m-L/2+4.5+k*9,top+.701,.066,.82,8)
    for k in range(total+1):
        v=y+d*k
        h=count(max(0,k-1))*FLOOR
        for t in (-1,1):
            u=x+t*6.56
            box('white',u,v,BASE+.5*h,.536,.455,h)
            block(u,v,.53,.46)
            if k%4==0:
                cyl('t_sill',x+6.91*t,v,BASE+.5*h,.075,h,7)
        box('white',x+3.465,v,BASE+.5*h,.354,.297,h)
    for k in ([0,total,highbay] if not long else [0,total]):
        # End elevations have the same blue infill and white frame.
        low=3 if k==highbay and not long else 0
        n=count(max(0,k-1))
        v=y+d*k
        for j in range(low,n):
            z=BASE+j*FLOOR
            box('tile',x-1.52,v,z+1.78,10.08,.236,3.56)
            box('white',x-1.52,v,z+FLOOR-.12,10.137,.328,.359)
            box('white',x+5.08,v,z+FLOOR-.199,3.17,.335,.464)
            if j>0 and not (connected and k==0 and not long and j==1):
                box('band',x+5.08,v,z+.404,3.15,.222,.808)
                box('white',x+5.08,v,z+.809,3.202,.274,.113)
                box('steel',x+5.08,v,z+1.032,3.214,.059,.058)
        if low==0:
            block(x-1.52,v,10.12,.242)
    for i in range(total):
        v=y+d*i
        mid=v+d/2
        n=count(i)
        for f in range(n):
            z=BASE+f*FLOOR
            link=i in breaks and f<3
            crossing=(i in (1,6) and f==0)
            sample=inner and f==0 and i in (2,3)
            if not crossing:
                box('white',x-1.55,v,z+FLOOR-.275,10.08,.3,.541)
            if i==0:
                if f<n-1:
                    stairs(x,v,d,z,f,aisle)
                if connected and f==n-1:
                    # Return flight ends at the top level. Close the unused
                    # edge of the stair opening beside it.
                    span=d/2-aisle
                    gallery(x+2.018,v+aisle+.5*span,z,span)
                if connected and link and f and not second:
                    # The bridge meets the west gallery at finished floor level.
                    for s in (-1,1):
                        span=d/2-1.68
                        box('tile',x+6.593,mid+s*(d-span)/2,z+1.78,.226,span,3.59)
                    box('tile',x+6.593,mid,z+3.225,.226,3.36,.73)
                else:
                    box('tile',x+6.593,mid,z+1.78,.226,d,.19+3.4)
                box('white',x+6.695,mid,z+FLOOR-.171,.226,d,.496)
                if f==0:
                    block(x+6.593,mid,.242,d)
                if aisle:
                    # The stair landing is half a floor away from either
                    # bridge. A side passage keeps both bridges level.
                    box('white',x-2.283,v+aisle,z+1.791,8.646,.154,3.592)
                    pier=x-6.591
                    width=d-aisle
                    centre=mid+aisle/2
                    box('tile',pier,centre,z+.531,.239,width,1.062)
                    box('tile',pier,centre,z+3.19,.239,width,.876)
                    for s in (-1,1):
                        box('tile',pier,centre+s*(width/2-.26),z+1.903,.239,.52,1.724)
                    window(pier,centre,z+1.055,width-1.04,1.701,cols=4)
                    if link and f:
                        box('tile',pier,v+aisle/2,z+3.211,.239,aisle,.833)
                    else:
                        box('tile',pier,v+aisle/2,z+1.793,.239,aisle,3.586)
                elif inner and idx==1 and f==n-1:
                    box('tile',x-6.63,mid,z+1.78,.236,d,3.59)
                elif (link and second and f>0):
                    box('tile',x-6.59,mid,z+3.203,.228,d,.804)
                else:
                    box('tile',x-6.591,mid,z+.528,.239,d,1.056)
                    box('tile',x-6.591,mid,z+3.191,.239,d,.871)
                    for s in (-1,1):
                        box('tile',x-6.591,mid+s*(.5*d-.509),z+1.915,.239,1.022,1.741)
                    window(x-6.591,mid,z+1.055,d-2.03,1.701,cols=4)
            elif crossing:
                for s in (-1,1):
                    # End wall of an adjacent room, visible from the passage.
                    if connected:
                        # The room supplies its own half of the partition.
                        edge=mid+s*(d/2-.056)
                        box('t_wall',x-1.55,edge,z+1.79,10.043,.112,3.58)
                        box('t_plinth',x-1.55,edge-s*.058,z+.18,10.043,.022,.361)
                    elif not (inner and i==1 and s==1):
                        box('t_wall',x-1.55,mid+s*d*.5,z+1.78,10.043,.24,3.56)
                        box('t_plinth',x-1.55,mid+s*d*.5,z+.18,10.043,.264,.361)
                    u=x+s*2.36
                    box('t_rails',u,mid,z+3.491,1.32,.29,.066)
                    box('t_tube',u,mid,z+3.431,1.23,.224,.058)
            else:
                classroom_bay(x,v,d,z,i,f,sample)
                if f==0 and not sample:
                    block(x-1.55,mid,10.271,d)
            if i!=0 and f>0 and not (link and not second):
                gallery(x+6.62,mid,z,d)
            elif connected and i and f and link and not second:
                # The 4.103 m bridge is narrower than the 6.08/6.10 m bay.
                # Return the parapet up to both posts, leaving the route clear.
                span=d/2-1.83
                for s in (-1,1):
                    gallery(x+6.62,mid+s*(d-span)/2,z,span)
            if i>0:
                box('t_rim',x+5.136,v,z+FLOOR-.305,3.03,.32,.482)
                if f==0:
                    box('t_tube',x+5.06,mid,z+3.479,.243,1.24,.067)
    if inner and idx<2:
        # Grade department lettering, above the one-storey-high front opening.
        txt=['高二年级管理部','高一年级管理部'][idx]
        e=1 if second else -1
        for j,ch in enumerate(txt):
            sign('t_jamb',ch,x+e*6.831,y+d*.5,14.695-j*.432,.451,.408,e*pi*.5)
    if inner:
        room(x,y+2*d,2*d,name)


def low_wing(x,a,b,name,side,recess=False):
    """Two-storey annexes project towards the main gate."""
    n=2 if not recess else 1
    length=b-a
    width=13.6 if not recess else 18.8
    bays=round(length/5.7)
    d=length/bays
    mid=(a+b)*.5
    group(name+' · 前楼'+side)
    block(x,mid,width,length)
    top=n*FLOOR+BASE
    box('tile',x,mid,top*.5,width-.64,length-.6,top)
    for j in range(n+1):
        h=BASE+FLOOR*j
        box('white',x,mid,h-.11,width+.061,length,.319)
        if j==n:
            break
        box('band',x,mid,h+.401,width-.49,length-.455,.671)
        for s in (-1,1):
            u=x+s*(width/2-.129)
            for i in range(bays):
                v=a+d*(i+.5)
                window(u,v,h+.905,d-1.245,2.07,cols=5,hi=True)
            for k in range(bays+1):
                box('white',u,a+d*k,h+1.762,.345,.417,3.528)
        for k in range(3):
            dist=width/3
            u=x+dist*(k-1)
            if k==1 and j==0:
                box('t_jamb',u,a+.049,h+1.344,2.387,.219,2.694)
                for s in (-1,1):
                    box('t_door',u+s*.536,a-.087,h+1.305,1.02,.125,2.533)
                    box('t_gl1',u+s*.536,a-.182,h+1.735,.804,.093,1.42)
                    box('steel',u+s*.14,a-.257,h+1.158,.045,.084,.431)
                box('white',u,a-.79,h+2.82,3.253,2.07,.19)
                roof('roof',u,a-.79,h+2.95,3.379,2.11,.487)
                box('t_sill',u,a-.623,h-.036,3.05,1.558,.147)
            else:
                window(u,a+.133,h+.902,dist-1.089,2.077,axis='y',cols=4,hi=True)
            box('white',u-dist*.5,a+.148,h+1.763,.389,.373,3.533)
    box('white',x,mid,top+.09,width+.54,length+.24,.321)
    if recess:
        # Flat roof with a raised tiled perimeter over the low entrance hall.
        box('band',x,mid,top+.255,width-.59,length-.8,.069)
        for s in (-1,1):
            box('roof',x+s*(width/2-.646),mid,top+.334,1.815,length+.238,.163)
            box('roof',x,mid+s*(length/2-.852),top+.346,width+.574,1.902,.158)
    else:
        roof('roof',x,mid,top+.26,width+.73,length+.432,1.563)


def crosswalk(left,right,y,d,stories,name,idx,rear,front_edge=None):
    group(name+(' · 后连廊' if rear else ' · 前连廊'))
    xc=(left+right)*.5
    L=right-left
    w=L/6
    pier_bays=(0,1,2.35,3.65,5,6)
    # At the east tower the front gallery doglegs into a passage on the
    # south side of the stair. Move its last pier and rail to the return.
    turn=2.54 if front_edge is not None else 0.
    if turn:
        south=front_edge
        inside=y-d*.5+.2
        box('white',right-turn,south,BASE+.5*stories*FLOOR,.443,.453,stories*FLOOR)
    for k in pier_bays:
        u=left+w*k
        for s in (-1,1):
            v=y+s*(d*.5-.241)
            if turn and k==6 and s<0:v=south
            box('white',u,v,BASE+.5*stories*FLOOR,.441,.466,stories*FLOOR)
            block(u,v,.444,.469)
        box('white',u,y,BASE+FLOOR-.397,.435,d,.49)
    for j in range(1,stories+1):
        z=BASE+j*FLOOR
        box('t_sill' if j==stories else 't_rim',xc,y,z-.084,L,d,.193)
        if turn:
            span=y-d*.5-front_edge
            box('t_sill' if j==stories else 't_rim',right-turn/2,front_edge+span/2,z-.084,turn,span,.193)
            box('white',right-turn/2,south,z-.215,turn+.441,.478,.492)
            box('white',right-turn,(south+inside)/2,z-.215,.465,inside-south,.492)
            for m,h,t,depth in ([('band',.393,.786,.239),('white',.826,.139,.259),('steel',1.039,.061,.063)]
                                if j<stories else [('white',.16,.31,.458),('steel',.602,.051,.068)]):
                box(m,right-turn/2,south,z+h,turn,depth,t)
                box(m,right-turn,(south+inside)/2,z+h,depth,inside-south,t)
        for s in (-1,1):
            v=y+s*(d*.5-.2)
            cut=turn if s<0 else 0.
            u=xc-cut/2
            box('white',u,v,z-.215,L-cut+.465,.478,.492)
            if j<stories:
                box('band',u,v,z+.393,L-cut,.239,.786)
                box('white',u,v,z+.826,L-cut,.259,.139)
                box('steel',u,v,z+1.039,L-cut,.063,.061)
            else:
                box('white',u,v,z+.16,L-cut+.477,.458,.31)
                box('steel',u,v,z+.602,L-cut+.417,.068,.051)
            for k in pier_bays:
                box('steel',left+w*k,south if cut and k==6 else v,z+(.521 if j==stories else .937),
                    .047,.049,.44 if j==stories else .204)
    v=y-d*.5-.059
    box('t_jamb',xc,v,BASE+FLOOR-.526,2.378,.078,.576)
    sign('gold',name,xc,v-.045,BASE+FLOOR-.53,1.91,.395)
    if idx==2:
        if not rear:
            h=BASE+stories*FLOOR-.042
            box('t_banner',xc,v-.022,h,L-1.54,.066,1.124)
            sign('t_ivory','坚持你所相信  相信你所坚持',xc,v-.062,h,L-3.4,.775)
            sign('t_jamb','高三年级管理部',left-8.32,208.645,13.75,6.78,.791)
        else:
            h=BASE+2*FLOOR+.313
            box('t_banner',xc+4.6,v-.022,h,16.75,.066,.831)
            sign('t_ivory','不问终点多高远 但求今日尽全力',xc+4.6,v-.062,h,15.4,.568)
            # The enclosed staircase forms the opaque half of the rear link.
            for j in range(3):
                p=BASE+FLOOR*j
                u=left+4.532
                box('tile',u,y,p+1.774,8.863,d-.17,3.562)
                for s in (-1,1):
                    window(u+s*3.431,v+.033,p+1.51,1.237,1.483,axis='y',cols=2)
            block(left+4.532,y,8.87,d-.18)
            roof('roof',left+4.532,y,BASE+3*FLOOR+.23,9.235,d+.633,.937)
            for dx in (-10.48,0,10.48):
                cyl('steel',xc+dx,y-.574,BASE+3*FLOOR+1.663,.037,3.328,8)
                box('red',xc+dx+.846,y-.574,BASE+3*FLOOR+2.674,1.659,.028,1.047)


def garden(x,y0,y1,name,cross,link,idx):
    group(name+' · 庭院')
    width=27.19 if idx<2 else 28.79
    h=(y1-y0)
    box('pave',x,.5*(y0+y1),.038,width,h,.124)
    for s in (-1,1):
        box('t_sill',x+s*2.495,.5*(y0+y1),.105,.319,h,.016)
    for a,b in ((cross+3.08,link-3.08),(link+3.08,y1-8 if idx!=2 else y1-5)):
        if b-a<6:
            continue
        mid=.5*(a+b)
        for s in (-1,1):
            u=x+s*6.61
            box('t_planter',u,mid,.197,7.23,b-a,.237)
            box('t_lawn',u,mid,.314,6.94,b-a-.3,.078)
            for v in (a+.671,b-.671):
                box('t_leaf1',u,v,.546,6.77,.832,.428)
                for j in range(12):
                    ball(R.choice(('t_leaf2','t_leaf3','t_wine')),
                         u-2.934+j*.531,v,.767,.407,.402,R.uniform(.178,.35),6)
            for v in ([mid] if b-a<16 else [mid-5.97,mid+5.97]):
                H=R.uniform(3.61,4.73)
                cyl('t_trunk',u,v,H*.5,.221,H,8,.127)
                cyl('t_whitewash',u,v,.907,.232,1.285,8,.209)
                for j in range(5):
                    t=R.uniform(-.4,.4)+j*2*pi/5
                    p,q=u+1.227*cos(t),v+1.227*sin(t)
                    k=H+R.uniform(-.03,.603)
                    beam('t_trunk',(u,v,H*.536),(p,q,k),.091,7)
                    ball('t_leaf1' if j%2 else 't_leaf2',p,q,k,1.431,1.523,1.517,8)
                ball('t_leaf3',u,v,H+1.276,1.901,1.922,1.484,8)
                block(u,v,.513,.513)
            # Slatted benches along the central walkway.
            for v in ((mid,) if b-a<16 else (mid-4.436,mid+4.436)):
                t=x+2.483*s
                for i in range(4):
                    box('wood',t+(i-1.5)*.136,v,.565,.121,2.78,.093)
                for q in (-1,1):
                    box('t_planter',t,v+q*1.006,.324,.431,.249,.433)
                block(t,v,.57,2.814)
    # A small paired bin at the inner corner.
    for j in (-1,1):
        p=x-9.05+j*.327
        q=cross+2.692
        box('t_bin' if j==-1 else 't_student',p,q,.622,.627,.494,.991)
        box('steel',p,q,1.149,.632,.535,.09)
        box('dark',p,q-.254,.923,.412,.057,.174)
        block(p,q,.63,.529)


def build():
    R.seed(35121)
    colors()
    for idx,(name,west,east,front,d,n) in enumerate([
        ('文英楼',-99.6,-58.8,69.60,6.08,10),
        ('文慧楼',58.8,99.6,69.60,6.08,10),
        ('文萃楼',-100.8,-58.4,208.80,6.10,12)
    ]):
        for j,x in enumerate((west,east)):
            edition(x,front,d,n,4,name,j==int(idx!=1),idx,bool(j))
            if idx<2:
                low_wing(x,49.8 if idx==1 and j==1 else 38.,front-.15,
                         name,'东' if j==1 else '西')
            elif j==0:
                low_wing(-98.2,186.8,front-.13,name,'西',True)
        for k in (0,1):
            v=front+(.5 if k==0 else (8.5 if idx==2 else 9.5))*d
            crosswalk(west+HALF,east-HALF,v,4.103,3,name,idx,k)
        garden(.5*(west+east),front,front+d*n,name,front+1.5*d,front+6.5*d,idx)
