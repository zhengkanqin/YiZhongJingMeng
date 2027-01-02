"""Replacement furniture for the three instanced classroom templates.

Source coordinates are metres, +Y towards the board. Keep the original floor
and table datums. There is only one mesh for each contact surface, including
the printed faces of the notebooks and the holes in the stool seats.
"""
from collections import defaultdict
from functools import lru_cache
from math import cos, sin, pi
from random import Random
import numpy as np
import ClassroomPrint as art
from Dressing import linear

WARM='e8bd87'
OAK='bd8650'
STEEL='809ca4'
RUBBER='303d42'
BOOKS=('386d69','376593','a05246','967341')
ZTOP=.776
FLOOR=.023
WHITE='ffffff'
Z=np.array((0.,0.,1.))
X=np.array((1.,0.,0.))
Y=np.array((0.,1.,0.))
TRIS=np.array(((0,1,2),(0,2,3)))
FACES=np.array(((3,2,1,0),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7),(4,5,6,7)))
CUBE=np.array(((-1,-1,-1),(1,-1,-1),(1,1,-1),(-1,1,-1),
               (-1,-1,1),(1,-1,1),(1,1,1),(-1,1,1)))*.5
NORMALS=np.repeat([-Z,-Y,X,Y,-X,Z],4,axis=0)
QUADS=np.concatenate([TRIS+i*4 for i in range(6)])

@lru_cache(None)
def rim(n):
    # Each corner shares a circular section with the top and bottom bevel.
    a=np.concatenate([np.linspace(t,t+pi/2,n+1) for t in (pi,1.5*pi,0.,pi/2)])
    return np.repeat(CUBE[:4,:2]*2,n+1,axis=0),np.column_stack((np.cos(a),np.sin(a)))

@lru_cache(None)
def fan(n):
    return np.array([(0,j,j+1) for j in range(1,n-1)])

@lru_cache(None)
def loop(n):
    return np.array([tri for i in range(n) for j in [(i+1)%n] for tri in ((i,j,j+n),(i,j+n,i+n))])

def unit(d):
    return d/np.linalg.norm(d,axis=-1,keepdims=True)

class Model:
    def __init__(self,parts=None,origin=(0,0,0),angle=0):
        self.parts=parts if parts is not None else defaultdict(list)
        self.p=np.asarray(origin)
        self.angle=angle
        c,s=cos(angle),sin(angle)
        self.R=np.array(((c,s,0),(-s,c,0),(0,0,1)))

    def at(self,x,y,z=0,yaw=0):
        return Model(self.parts,self.p+np.array([x,y,z])@self.R,self.angle+yaw)

    def add(self,key,color,pos,no,ix,uv=None):
        pos=pos@self.R+self.p
        no=np.broadcast_to(no,pos.shape)@self.R
        if uv is None:
            # The fine wood grain runs along V. Use a different cut for each board.
            uv=np.column_stack((np.where(abs(no[:,2])>.7,pos[:,1],pos[:,2]),
                                np.where(abs(no[:,0])>.7,pos[:,1],pos[:,0])))/.87
        self.parts[key].append((pos[:,[1,0,2]],no[:,[1,0,2]],uv,linear(color),ix))

    def quad(self,pos,key='Paint',color=WHITE,cell=None,u=0,v=1):
        p=np.asarray(pos)
        no=unit(np.cross(p[1]-p[0],p[3]-p[0]))
        if cell is None:self.add(key,color,p,no,TRIS)
        else:
            uv=np.array([art.uv(cell,i,j) for i,j in ((u,1),(v,1),(v,0),(u,0))])
            self.add('print_notes',WHITE,p,no,TRIS,uv)

    def box(self,key,col,x,y,z,w,d,h,cap=None):
        # Print directly on the chosen face. No coplanar decal or hidden backing quad.
        p=(CUBE*(w,d,h)+(x,y,z))[FACES].reshape(-1,3)
        if cap is None:self.add(key,col,p,NORMALS,QUADS)
        else:
            face,cell=cap
            self.quad(p[4*face:4*face+4],cell=cell)
            self.add(key,col,p,NORMALS,np.delete(QUADS,[2*face,2*face+1],axis=0))

    def profile(self,x,y,w,d,r,steps,n=2,hole=False):
        """A closed stepped edge. Each step supplies the finish below its height."""
        signs,normals=rim(n)
        outer=signs*(np.array([w,d])*.5-r)+[x,y]
        def edge(xy,z,rad):
            return np.column_stack((xy+normals*rad,np.full(len(xy),z)))
        layers=[edge(outer,z,r-inset) for z,inset,_,_ in steps]
        if hole:
            # Slot for lifting the laminated stool top. Join both faces to
            # the cut wall with continuous rings instead of a dark sticker.
            inner=signs*(.046,.002)+[x,y]
            lo=edge(inner,steps[0][0],.016)
            hi=edge(inner,steps[-1][0],.016)
            self.band(hi,lo,normals,'wood',OAK)
            self.band(lo,layers[0],normals,'wood',OAK)
            self.band(layers[-1],hi,normals,'wood',steps[-1][-1])
        else:
            self.add(*steps[0][2:],layers[0],-Z,fan(len(outer))[:,::-1])
            self.add(*steps[-1][2:],layers[-1],Z,fan(len(outer)))
        for a,b,step in zip(layers,layers[1:],steps[1:]):
            self.band(a,b,normals,*step[2:])

    def band(self,a,b,normal,key,col):
        delta=b-a
        no=unit(np.column_stack((normal*delta[:,2,None],-(normal*delta[:,:2]).sum(1))))
        self.add(key,col,np.vstack((a,b)),np.vstack((no,no)),loop(len(a)))

    def tube(self,key,col,a,b,r,n=8,end=None,caps=False):
        axis=unit(np.subtract(b,a))
        i=unit(np.cross(axis,Y if abs(axis[1])<.9 else X))
        j=np.cross(axis,i)
        phi=np.arange(n)[:,None]*2*pi/n
        sides=np.cos(phi)*i+np.sin(phi)*j
        end=r if end is None else end
        bot=a+sides*r;top=b+sides*end
        no=unit(sides+axis*((r-end)/np.linalg.norm(np.subtract(b,a))))
        self.add(key,col,np.vstack((bot,top)),np.vstack((no,no)),loop(n))
        if caps:
            self.add(key,col,bot,-axis,fan(n)[:,::-1])
            self.add(key,col,top,axis,fan(n))

    def spun(self,x,y,steps,n):
        a=np.arange(n)*2*pi/n
        normals=np.column_stack((np.cos(a),np.sin(a)))
        last=None
        for z,r,key,col in steps:
            p=np.column_stack((normals*r+(x,y),np.full(n,z)))
            if last is None:self.add(key,col,p,-Z,fan(n)[:,::-1])
            else:self.band(last,p,normals,key,col)
            last=p
        self.add(key,col,p,Z,fan(n))

def book(m,z,idx,w=.171,d=.234,h=.021,cell=None):
    """Slightly overhanging covers, exposed page block and a coloured binding."""
    c=BOOKS[idx]
    m.box('Paint',c,0,0,z+.001,w,d,.002)
    m.box('Paint','ede3ca',.002,0,z+h*.5,w-.01,d-.006,h-.003)
    m.box('Paint',c,-w*.5+.002,0,z+h*.5,.006,d-.001,h-.002)
    m.box('Paint',c,0,0,z+h-.001,w,d,.002,cap=(5,idx+4 if cell is None else cell))
    return z+h

def notebook(m,sub):
    # A sewn centre fold. Both sets of pages share one hinge, with the two
    # curved printed surfaces replacing the top of the paper block.
    m.box('Paint',BOOKS[sub],0,0,.0015,.301,.222,.003)
    for side in (-1,1):
        xs=np.array([.0,.014,.05,.115,.147])*side
        heights=(.006,.012,.014,.011,.009)
        pts=list(zip(xs,heights))
        if side<0:pts.reverse()
        for (x,h),(xx,hh) in zip(pts,pts[1:]):
            for sign in (-1,1):
                p=[(x,.108*sign,.0025),(xx,.108*sign,.0025),(xx,.108*sign,hh),(x,.108*sign,h)]
                m.quad(p if sign<0 else p[::-1],'Paint','ece1c5')
            m.quad([(x,-.108,h),(xx,-.108,hh),(xx,.108,hh),(x,.108,h)],
                   cell=(sub+(side>0)*2)%4,u=(x/.147+(side<0)),v=(xx/.147+(side<0)))
        x=.147*side
        m.quad([(x,-.108*side,.0025),(x,.108*side,.0025),(x,.108*side,.009),(x,-.108*side,.009)],'Paint','e2d1aa')

def pen(m,col):
    # Barrel runs along local Y. The cap and grip rest on the writing surface.
    for l,r,a,b,finish,c in [(-.075,-.059,.0009,.005,'Metal','afb6b4'),(-.059,-.026,.0055,.0055,'Paint',RUBBER),
              (-.026,.025,.005,.005,'Enamel',col),(.025,.031,.0057,.0057,'Metal','dcbb7c'),
              (.031,.067,.0057,.0057,'Enamel',col),(.067,.074,.004,.0037,'Metal','acb8c2')]:
        m.tube(finish,c,(0,l,.0056),(0,r,.0056),a,7,b,caps=r==.074)
    m.box('Metal','d0b478',0,.044,.012,.003,.039,.0024)

def flask(m,col):
    m.spun(0,0,[(0,.03,'Paint',RUBBER),(.009,.036,'Paint',RUBBER),(.021,.036,'Metal','bdc8c8'),
                (.024,.037,'Enamel',col),(.158,.037,'Enamel',col),(.17,.032,'Enamel',col),
                (.18,.032,'Metal','dbe3dc'),(.182,.036,'Metal','9ca7ab'),(.211,.036,'Enamel',col),
                (.216,.03,'Enamel',col),(.216,.025,'Metal','d8dcd0'),(.215,.021,'Enamel',col)],14)
    m.box('Metal','ced9d6',0,-.035,.194,.016,.005,.018)

def satchel(m,tone):
    # The whole satchel stays on the outside of the pair. No straps in the seat.
    m.profile(0,0,.105,.241,.037,[(.193,.028,'Paint',RUBBER),(.216,0,'Paint',tone),
              (.474,0,'Paint',tone),(.529,.024,'Paint',tone),(.543,.035,'Paint',tone)])
    m.profile(.058,0,.057,.189,.022,[(.236,.014,'Paint',RUBBER),(.251,0,'Paint',tone),
              (.351,0,'Paint',tone),(.356,0,'Metal','949d91'),(.376,.013,'Paint',tone)])
    m.box('Paint','dfc3a2',.087,0,.312,.003,.056,.023)
    m.box('Metal','baa170',.088,-.046,.337,.003,.009,.039)
    for e in (-1,1):
        m.tube('Paint',RUBBER,(0,e*.061,.52),(-.042,e*.015,.675),.008,7)
    m.tube('Metal',STEEL,(-.08,0,.67),(-.03,0,.67),.008,8,caps=True)

def writing_surface(m,rng,style):
    # Non-intersecting footprints. A .301 x .222 spread and a stack occupy
    # opposite sides of the .634 x .46 top. Keep the back strip free for drinks.
    flip=rng.choice((-1,1))
    sub=rng.randrange(4)
    centre=.103*flip
    a=m.at(centre,-.047,0,rng.uniform(-.095,.095))
    if style!=2:notebook(a,sub)
    else:
        book(a,0,sub,.19,.25,.016)
        a.box('Paint','cf7855',.059,-.132,.002,.014,.026,.002)
    if style in (0,1,2,4):
        h=0
        for i in range((2,1,3,0,2)[style]):
            b=m.at(-flip*.172,-.041,0,rng.uniform(-.09,.09))
            h=book(b,h,(i+sub+1)%4,h=rng.uniform(.016,.028))
    pen(m.at(flip*.284,-.074,0,rng.uniform(-.14,.14)),rng.choice(('a03a2a','215154','1d324e')))
    if style in (0,2,3):
        flask(m.at(-flip*.221,.154),rng.choice(('8b4140','335368','759699','e2dcca')))
    if style in (1,2,3):
        case=m.at(.033*flip,.149,0,rng.uniform(-.08,.08))
        tone=rng.choice(('534755','a57356','31566a','3e624a'))
        case.profile(0,0,.209,.072,.025,[(0,.011,'Paint',tone),(.01,0,'Paint',tone),
                     (.047,0,'Paint',tone),(.054,.013,'Paint',tone)])
        case.box('Metal','9fa495',0,0,.054,.18,.004,.002)
        case.box('Metal','c8aa77',-.078,.008,.056,.008,.019,.003)
    elif style==4:
        pen(m.at(.051,.146,0,pi*.52),'9f4137')
        m.box('Paint','f4ebd3',-.084,.142,.008,.047,.025,.016)
        m.box('Paint','537899',-.086,.142,.008,.025,.0257,.0167)

def stool(m,wood):
    m.profile(0,0,.365,.342,.045,[(.454,.006,'wood',OAK),(.46,0,'wood','a97544'),
              (.481,0,'wood',OAK),(.49,.009,'wood',wood)],3,hole=True)
    for s in (-1,1):
        # Splayed steel legs, powder-coated stretchers and rubber ferrules.
        for t in (-1,1):
            m.tube('Paint',RUBBER,(s*.159,t*.153,FLOOR),(s*.157,t*.148,.067),.021,8,.02,True)
            m.tube('Metal',STEEL,(s*.157,t*.148,.061),(s*.126,t*.108,.449),.014,8)
        m.tube('Metal',STEEL,(s*.145,-.134,.204),(s*.145,.134,.204),.011)
        m.box('Metal',STEEL,s*.125,0,.438,.034,.265,.034)
    m.tube('Metal',STEEL,(-.142,.127,.267),(.142,.127,.267),.011)

def student_desk(m,rng,side,style,can_hang):
    tint=rng.choice(('efca94','f2d29d','e8c389','ebc999'))
    m.profile(0,0,.634,.46,.024,[(.741,.006,'wood','b3814f'),(.747,0,'wood','aa7949'),
              (.765,0,'wood',OAK),(.769,0,'wood','dba665'),(ZTOP,.007,'wood',tint)],2)
    # Folded sheet-steel tray. The rolled front lip hides the shelf edge.
    m.box('Enamel','a6b9bd',0,.016,.553,.529,.382,.014)
    m.box('Enamel','c1ced1',0,-.176,.556,.537,.012,.021)
    m.box('Enamel','a5b7bb',0,.208,.646,.54,.013,.186)
    m.box('Metal',STEEL,0,.199,.541,.535,.034,.024)
    for q in (-1,1):
        x=q*.268
        m.box('Enamel','b4c6c9',x,.017,.647,.017,.381,.19)
        m.box('Metal',STEEL,x,0,.071,.042,.419,.041)
        m.box('Metal','739299',x,0,.216,.043,.075,.252)
        m.box('Paint',RUBBER,x,0,.342,.047,.079,.021)
        m.box('Metal','98acb4',x,0,.447,.035,.058,.201)
        for e in (-1,1):
            m.box('Paint',RUBBER,x,e*.209,.055,.051,.067,.064)
            m.tube('Metal',STEEL,(x+q*.012,0,.433),(x+q*(.013+e*.001),.17*e,.742),.009,7)
            m.tube('Metal','ac9c73',(x,.184*e,.775),(x,.184*e,.7774),.0055,8,caps=True)
        for h in (.378,.41,.442,.474):
            m.tube('Metal' if h==.442 else 'Paint','a4b1b8' if h==.442 else '495861',
                   (x,-.028,h),(x,-.035,h),.007 if h==.442 else .004,6,caps=True)
    for side_in_tray in (-1,1):
        if side_in_tray>0 and rng.random()<.38:continue
        h=.56
        for i in range(rng.randrange(1,4)):
            a=m.at(.112*side_in_tray,-.03,0,pi*.5+rng.uniform(-.05,.05))
            h=book(a,h,rng.randrange(4),.20,.184,.028)
    stool(m.at(0,-.514,0,rng.uniform(-.043,.043)),tint)
    writing_surface(m.at(0,0,ZTOP),rng,style)
    if can_hang and rng.random()<.24:
        satchel(m.at(.349*side,-.015,0,pi if side<0 else 0),rng.choice(('303b56','547582','983f43')))

def classroom(m,rng,length):
    # CampusGuide::NearestDesk measures longitudinal spacing against a 12.16 m room.
    for row in range(5):
        for bank,x in enumerate((-3.38,-1.35,1.35,3.38)):
            for side in (-1,1):
                style=(bank+2*row+side)%5
                # Leave the two narrow aisles clear on at least one side.
                student_desk(m.at(x+.32275*side,(3.03+1.389*row)*length/12.16),
                             rng,side,style,bank in (0,3) or x*side<0)

def lectern(m):
    metal,slate,ivory='9caeb1','405459','e7e7d9'
    b=m.box
    # The existing terrazzo riser ends at .188 m. Keep the left offset and
    # the 1.79 x .774 m footprint, leaving the route past the lectern clear.
    m.profile(0,0,1.639,.649,.046,[(.187,0,'Paint',RUBBER),(.201,0,'Paint',RUBBER),
                 (.207,.008,'Metal',metal),(.271,.008,'Metal',slate),(.292,.02,'Metal',metal)])
    m.profile(0,0,1.61,.612,.04,[(.286,.018,'Enamel',slate),(.308,0,'Enamel',ivory),
                 (1.046,0,'Enamel',ivory),(1.067,.011,'Metal',metal)],4)
    m.profile(0,0,1.79,.774,.057,[(1.05,.015,'Metal',slate),(1.065,0,'Metal',slate),
                 (1.076,0,'Metal','c5cdc8'),(1.126,0,'wood','ae7747'),(1.14,.012,'wood','dfb07d')],5)
    # Framed school nameplate flanked by ventilation slots and corner extrusions.
    b('Metal',slate,0,-.307,.687,1.192,.028,.508)
    b('Enamel','bac8c4',0,-.32,.687,1.167,.02,.485)
    b('Metal','b69661',0,-.332,.695,1.062,.015,.269)
    b('Enamel',ivory,0,-.342,.695,1.046,.011,.254,cap=(1,'sign'))
    for s in (-1,1):
        b('Metal',metal,s*.746,-.303,.677,.039,.045,.752)
        for j in range(14):
            b('Paint',slate,s*.662,-.307,.506+j*.029,.084,.004,.008)
        for e in (-1,1):
            x=s*.563;z=.687+e*.214
            m.tube('Metal',slate,(x,-.327,z),(x,-.338,z),.008,10,caps=True)
        # Side access ports and ventilation.
        b('Metal',metal,s*.804,.015,.64,.012,.447,.491)
        b('Enamel',ivory,s*.811,.015,.64,.009,.435,.475)
        for j in range(8):b('Paint',slate,s*.816,.016,.484+.022*j,.004,.26,.008)
        b('Paint',RUBBER,s*.816,.094,.812,.007,.176,.055)
        for j in range(3):
            b('Metal',metal,s*.821,.046+.046*j,.812,.005,.034,.021)
            b('Paint','222f37',s*.824,.046+.046*j,.812,.003,.028,.014)
    # Teacher side with locking rack, keyboard pull-out and paired cupboards.
    b('Paint',slate,0,.309,.669,1.48,.013,.703)
    for x,w in ((-.532,.391),(-.008,.637),(.519,.396)):
        b('Enamel',ivory,x,.323,.607,w,.022,.558)
        b('Enamel','b9c5c4',x,.324,.955,w,.02,.121)
        for k in (-1,1):b('Metal',slate,x+k*.082,.345,.807,.014,.033,.013)
        b('Metal',metal,x,.365,.807,.181,.015,.019)
        m.tube('Metal',slate,(x,.33,.953),(x,.34,.953),.013,12,caps=True)
    # Physical control pad, pen pot and teacher's book, all facing +Y.
    pad=m.at(-.56,.142,1.14,pi)
    pad.box('Metal',slate,0,0,.014,.461,.152,.03)
    pad.box('Paint',RUBBER,0,0,.029,.44,.112,.013,cap=(5,'controls'))
    book(m.at(.394,.056,1.14,pi+.071),0,2,.253,.36,.034,'journal')
    pen(m.at(.589,.081,1.14,.078),'80342b')
    pot=m.at(-.667,-.189,1.139)
    pot.spun(0,0,[(0,.061,'Paint',slate),(.012,.067,'Metal',metal),(.143,.071,'Enamel','945644'),
                (.148,.071,'Metal','ccb084'),(.148,.064,'Metal','c8b693'),(.103,.062,'Paint',RUBBER)],24)
    for i,c in enumerate(('9c3c2b','345e54','bd8846','36425e','e1c387')):
        t=2*pi*i/5
        u,v=cos(t),sin(t)
        a=np.array([.019*u,.019*v,.099]);b0=np.array([.059*u,.059*v,.259+.021*sin(3*t)])
        pot.tube('Paint',c,a,b0,.006,8,caps=True)
        pot.tube('Metal',metal,b0-(b0-a)*.106,b0-(b0-a)*.066,.0066)
    # Curved gooseneck and a profiled foam windscreen above the front edge.
    mic=m.at(-.348,-.231,1.139)
    mic.spun(0,0,[(0,.065,'Paint',RUBBER),(.014,.064,'Paint',slate),(.034,.053,'Metal',RUBBER),
             (.04,.016,'Metal',slate),(.068,.012,'Metal','9facab')],24)
    path=[(0,.018*t*t,.066+.151*t-.016*t*t) for t in np.linspace(0,1,7)]
    path.extend([(0,.018+.036*t+.261*t*t,.201+.119*t+.048*t*t) for t in np.linspace(.1,1,10)])
    for a,b0 in zip(path,path[1:]):mic.tube('Metal',RUBBER,a,b0,.007,10,.0069)
    p=np.asarray(path[-1]);axis=unit(p-np.asarray(path[-2]))
    for length,r,r2,col in ((.022,.009,.011,metal),(.009,.012,.012,'a84135'),
                    (.014,.013,.024,RUBBER),(.051,.024,.022,'26343a'),(.012,.022,.012,RUBBER),
                    (.003,.012,.002,RUBBER)):
        q=p+axis*length
        mic.tube('Paint',col,p,q,r,14,r2,caps=length==.003)
        p=q

def storage(m,rng):
    # Rear bookcase. Partitions fit between rails instead of sharing their
    # front plane, and the trim is wider than the shelf it finishes.
    b=m.box
    b('wood','895936',-3.961,.194,1.092,1.479,.039,2.104)
    for k in range(4):b('wood',OAK,-4.6885+.485*k,.419,1.087,.038,.471,2.128)
    for col in range(3):
        x=-4.446+col*.485
        for row in range(6):
            z=.065+.416*row
            b('wood','c79460',x,.416,z,.45,.472,.036)
            b('wood','ad733f',x,.652,z,.444,.022,.042)
            if row==5:continue
            u=x-.203
            for j in range(rng.randint(4,9)):
                w=rng.uniform(.026,.052)
                if u+w>x+.207:break
                h=rng.uniform(.215,.331)
                y=.581+rng.uniform(-.027,.033)
                color=rng.choice((*BOOKS,'d4b677','34536d','718879'))
                b('Paint',color,u+w/2,y-.127,z+.017+h/2,w,.254,h)
                b('Paint','e3d6ba',u+w/2,y+.0005,z+.068,w-.004,.003,.028)
                b('Paint','ccb07e',u+w/2,y+.0005,z+h-.018,w-.002,.003,.006)
                u+=w+.002
    b('wood','bf8850',-3.961,.424,2.162,1.536,.515,.045)
    b('Metal','aa8c59',-3.961,.667,1.766,.252,.026,.128)
    b('Paint','e5ded2',-3.961,.682,1.766,.237,.008,.113,cap=(3,'index'))
    # Locker bank below the notice board.
    b('Metal','829397',-.139,.366,.585,4.202,.435,1.124)
    b('Enamel','ece8db',-.139,.377,1.146,4.213,.469,.031)
    for row in range(2):
        for col in range(7):
            x=-1.942+col*.601;z=.336+.531*row
            b('Enamel','dce3df',x,.59,z,.59,.034,.52)
            for j in range(3):
                b('Paint','65797c',x,.607,z-.194+.026*j,.218,.008,.009)
                b('Metal','c5d0ce',x,.613,z-.188+.026*j,.223,.009,.006)
            b('Paint','506367',x-.198,.608,z+.083,.073,.011,.117)
            b('Metal','b2bebb',x-.207,.62,z+.084,.016,.024,.104)
            m.tube('Metal','788a8b',(x-.16,.606,z+.179),(x-.16,.618,z+.179),.016,10,caps=True)

def rebuild(template,part,sec,length):
    """Filter only old furniture, retaining the original board, clocks and posters."""
    rng=Random({'Ying':403,'Hui':569,'Cui':811}[template])
    if part=='Desks':
        sec.clear()
        classroom(Model(sec),rng,length)
        return
    if part not in ('Board','Shelf'):return
    for key,items in list(sec.items()):
        keep=[]
        for v,no,uv,c,f in items:
            y,x,z=v.T
            if part=='Board':
                old=(x>-1.844)&(x<-.04)&(y>length-1.88)&(y<length-1.09)&(z>.189)&(z<1.56)
            else:
                old=(z<1.151)|((x<-2.7)&(z<2.19)&((key=='wood')|(y>.26)))
            inside=old[f]
            assert np.all(inside.any(1)==inside.all(1)),(template,part,key)
            f=f[~inside.all(1)]
            if len(f):keep.append((v,no,uv,c,f))
        if keep:sec[key]=keep
        else:del sec[key]
    if part=='Board':lectern(Model(sec).at(-.942,length-1.487))
    else:storage(Model(sec),rng)
