"""Sculpted entrance ornaments for the two pedestals, plus cycad beds.
Only used when regenerating the Unreal map. All positions in metres.
"""
from math import sin,cos,pi
import numpy as np
import random
from CampusRevision import K,DECK,box,cyl,ball,mesh,beam,group,carved,colors,transform
colors.update({
    'lion':('marble','8e9090'),'lionDeep':('marble','838c8a'),'shadowcut':('grain','565b5a'),
    'lionLight':('marble','a9aaa4'),'vine':('leaf','285435'),'frond':('leaf','477b45'),
    'barkdark':('grain','664a37'),'redhedge':('leaf','462233'),'buxus':('leaf','341b28'),'shoot':('leaf','733b39'),
    'brassplate':('Metal','dbc08e'),'letter':('Enamel','ebdfac'),'plaque':('Paint','242b36'),
    'towerdark':('grain','576174')
})

def sculpt():
    # Smooth union of the central volume, head, jaw, haunches, shanks and paws.
    # Dual contour vertices are averaged across each crossed cell for a continuous silhouette.
    step=.023
    x,y,z=np.ogrid[-.685:.685:step,-.809:.76:step,.57:2.54:step]
    D=np.full((x.size,y.size,z.size),9.)
    def vol(a,b,c,r,s,t,k=.05,angle=0):
        u=(y-b)*cos(angle)+(z-c)*sin(angle);v=-(y-b)*sin(angle)+(z-c)*cos(angle)
        new=(np.sqrt(((x-a)/r)**2+(u/s)**2+(v/t)**2)-1.)*min(r,s,t)
        weight=np.maximum(0,k-np.abs(D-new))
        D[:]=np.minimum(D,new)-weight**2/(k*4)
    vol(0,.106,1.297,.341,.389,.545,.101,.43)
    vol(0,-.096,1.599,.355,.323,.384,.109)
    vol(0,-.108,1.956,.413,.358,.387,.086)
    vol(0,-.041,2.091,.39,.368,.293,.044)
    vol(0,-.411,1.787,.265,.156,.096,.034)
    vol(0,-.429,1.923,.248,.172,.092,.033)
    vol(0,-.464,2.045,.139,.098,.143,.033)
    vol(0,-.591,2.001,.148,.074,.072,.029)
    for s in (-1,1):
        vol(.232*s,.273,1.044,.231,.273,.315,.064)
        vol(.258*s,.022,.841,.159,.221,.103,.039)
        vol(.244*s,-.196,1.262,.135,.144,.373,.06,-.33)
        vol(.282*s,-.339,1.011,.117,.119,.239,.064,-.156)
        vol(.27*s,-.451,.849,.168,.167,.089,.049)
        vol(.278*s,-.291,1.87,.133,.181,.161,.036)
        vol(.157*s,-.461,1.924,.134,.122,.109,.034)
        vol(.228*s,-.417,2.128,.157,.087,.077,.049)
        vol(.351*s,-.128,2.231,.166,.122,.153,.032)
        vol(.387*s,-.084,1.932,.104,.118,.284,.023)
        vol(.332*s,.248,1.91,.158,.177,.362,.05,-.6)
        for j in range(3):
            vol(s*(.168+j*.097),-.56,.821,.058,.09,.072,.014)
    # A face spans the four incident cells at every sign-changing edge.
    ids=np.zeros_like(D); count=np.zeros(D.shape,np.int32)
    sums=np.zeros(D.shape+(3,),float)
    quads=[]
    for dim in range(3):
        n=np.roll(D,-1,axis=dim)
        cross=(D<0)!=(n<0)
        pts=np.argwhere(cross)
        fx=pts.astype(float);fx[:,dim]+=D[cross]/(D[cross]-n[cross])
        tangent=np.eye(3,dtype=int)[(dim+1)%3]
        other=np.eye(3,dtype=int)[(dim+2)%3]
        corners=np.stack((pts,pts-tangent,pts-tangent-other,pts-other),1)
        corners[D[cross]>0]=corners[D[cross]>0,::-1]
        for k in range(4):
            pos=tuple(corners[:,k,:].T)
            np.add.at(count,pos,1);np.add.at(sums,pos,fx)
        quads.append(corners)
    valid=count>0
    ids[valid]=np.arange(valid.sum())
    vertices=sums[valid]/count[valid,None]*step+[-.685,-.809,.57]
    faces=ids[tuple(np.vstack(quads).transpose(2,0,1))].astype(int)
    mesh('lion',vertices.tolist(),faces.tolist(),True)

def ornament():
    group('GardenLion')
    # A four-course square plinth and carved frieze.
    for m,w,d,h,z in [('lionDeep',1.328,1.462,.198,.086),('lionLight',1.255,1.407,.068,.207),
        ('lion',1.101,1.262,.264,.367),('lionDeep',1.181,1.327,.091,.498),
        ('lionLight',1.301,1.472,.097,.582),('lion',1.228,1.414,.142,.681)]:
        box(m,0,0,z,w,d,h)
    for j in range(14):
        x=(j-6.5)*.082
        for s in (-1,1):
            cyl('lion',x,s*.626,.372,.038,.223,7,.025)
            cyl('lion',s*.546,x,.363,.038,.212,7,.026)
            box('lionLight',x,s*.718,.695,.055,.028,.064,pi/5)
    sculpt()
    def arc(m,pts,r=.019,n=6):
        for a,b in zip(pts,pts[1:]):beam(m,a,b,r,n)
    # Circle eyes, curled brows, undercut ears and opposing paws.
    ball('shadowcut',0,-.478,1.848,.211,.09,.057,13)
    for s in (-1,1):
        ball('lionDeep',s*.441,-.218,2.239,.071,.034,.094,11)
        ball('shadowcut',s*.189,-.469,2.042,.089,.063,.084,12)
        ball('lionLight',s*.181,-.512,2.043,.067,.041,.063,14)
        ball('lionDeep',s*.18,-.551,2.041,.032,.013,.032,11)
        ball('shadowcut',s*.076,-.654,1.988,.032,.017,.021,10)
        arc('lionLight',[(s*(.074+.031*t),-.508+.00135*t*t,2.085+.061*sin(t*.421)+.005*t) for t in range(10)],.028,9)
        arc('lionDeep',[(s*(.075+.031*t),-.546+.0015*t*t,2.004-.056*sin(t*.35)) for t in range(8)],.014)
        cyl('lionLight',s*.146,-.549,1.858,.013,.075,8,.027)
        for j in range(3):
            ball('lionLight',s*(.166+j*.097),-.625,.815,.028,.035,.038,9)
        for j in range(4):
            arc('lionLight',[(s*(.19+.046*k),-.553+.031*k+.014*j,1.921-.032*j-.012*k+.011*k*k) for k in range(5)],.017)
    # Small curls arranged in rings around the temples and nape.
    for j in range(5):
        count=[11,14,13,13,11][j]
        for k in range(count):
            a=2*pi*(k+.5*(j%2))/count
            if (cos(a)>.52 and j<4) or (cos(a)>.34 and j<2):continue
            r=[.323,.402,.443,.432,.32][j]
            u=r*sin(a);v=-.051-r*cos(a);w=1.616+.168*j+.024*cos(7*a)
            ball('lion',u,v,w,.117,.113,.116,10)
            dots=[]
            for h in range(17):
                theta=h*pi/6;d=.069-h*.0039
                dots.append((u+.106*sin(a)+d*cos(a)*sin(theta),v-.106*cos(a)+d*sin(a)*sin(theta),w+d*cos(theta)))
            arc('lionLight',dots,.014,5)
    ball('lion',0,-.181,2.342,.146,.123,.091,11)
    for k in range(13):
        t=k*pi/12
        ball('lionDeep',.342*cos(t),-.118-.293*sin(t),1.548-.097*sin(t),.043,.045,.047,8)
    ball('lionLight',0,-.419,1.366,.122,.095,.121,14)
    cyl('lionDeep',0,-.422,1.328,.116,.021,13)
    ball('lion',-.228,-.462,.899,.166,.158,.162,14)
    for j in range(3):
        arc('lionLight',[(-.226+.166*cos(t*pi/10)*cos(j*pi/3),-.464+.162*cos(t*pi/10)*sin(j*pi/3),.899+.167*sin(t*pi/10)) for t in range(21)],.009)
    for s in (-1,1):
        arc('lionLight',[(s*(.314+.114*sin(j*.32)),.412+.122*cos(j*.32),1.105+.064*j) for j in range(14)],.036)

def plant():
    colors['porchlamp']=('OutsideBulbs','fff3de')
    group('Cycad')
    cyl('barkdark',0,0,.528,.16,1.063,13,.211)
    for j in range(11):
        cyl('umber',0,0,.164+.084*j,.144+j*.0048,.087,11,.182+j*.0048)
    rnd=random.Random(123)
    for k in range(19):
        angle=k*2.399
        height=.523+(k/18.)**2*.956
        extent=1.261-.722*(k/18.)**3
        c=cos(angle);s=sin(angle)
        def pt(t):
            r=extent*t
            return r*c,r*s,.989+height*t+.356*sin(t*pi)
        for m in range(6):beam('barkdark',pt(m/6),pt((m+1)/6),.023-m*.002,6)
        for j in range(15):
            t=.109+.058*j
            m=rnd.choice(['vine','frond','vine'])
            for sign in (-1,1):
                a=pt(t)
                u=.214*sign*(1.214-t)**.47
                t2=t+.16
                b=pt(t2)
                p=(b[0]+s*u,b[1]-c*u,b[2]+.067)
                q=(b[0]+s*u*.632,b[1]-c*u*.632,b[2]+.092)
                d=pt(t+.078)
                mesh(m,[a,p,d,q],[(0,1,3),(1,2,3),(2,0,3)])
    group('PorchGarden')
    for sign in (-1,1):
        # Flower bed just in front of the two narrow windows. Passage behind and beside it.
        x=15.42*sign;y=177.18
        box('plinth',x,y,DECK-.015,5.353,1.012,.291)
        box('grove',x,y,DECK+.131,5.253,.961,.122)
        for i in range(24):
            for j in range(3):
                u=x-2.473+i*.215;v=y-.29+.284*j
                w=DECK+.328+rnd.uniform(-.037,.037)
                m=rnd.choice(['redhedge','buxus'])
                u+=rnd.uniform(-.04,.041);v+=rnd.uniform(-.041,.044)
                ball(m,u,v,w,.217,.217,.232,8)
                # Fine clipped tips soften the rectangular bed in low sun.
                for k in range(12):
                    a=rnd.random()*2*pi
                    pos=u+.18*cos(a);row=v+.186*sin(a)
                    top=w+.165+rnd.uniform(-.061,.061) if k>4 else w-.101+rnd.uniform(-.071,.108)
                    x2=pos+.036*cos(a);y2=row+.043*sin(a)
                    leaf=rnd.choice(['shoot','redhedge','buxus'])
                    mesh(leaf,[(pos,row,top-.033),(pos+.046,row-.033,top+.061),
                         (x2,y2,top+.128),(pos-.04,row+.047,top+.066)],[(0,1,2),(0,2,3)])
                    if k%4==0:ball(leaf,u+rnd.uniform(-.14,.14),v-.114,w+.184,.113,.129,.098,6)
        for u in (9.434,5.244):
            x=sign*u
            box('towerdark',x,180.48,DECK+.088,1.656,1.274,.192)
            box('plinth',x,180.48,DECK+.223,1.477,1.113,.141)
            box('cap',x,180.48,DECK+.312,1.632,1.243,.066)
            box('grove',x,180.48,DECK+.356,1.545,1.106,.052)
        for u in [9.06]:
            x=sign*u
            cyl('gold',x,169.96,.944,.248,.765,11,.137)
            cyl('white',x,169.96,3.963,.104,5.346,12,.083)
            for j in range(7):
                a=2*pi*j/7
                def point(r,z):return x+r*cos(a),169.96+r*sin(a),z
                beam('gold',point(.11,6.519),point(.473,6.306),.029,7)
                beam('gold',point(.473,6.306),point(.641,6.463),.027,7)
                ball('porchlamp',*point(.652,6.648),.142,.142,.168,9)
            cyl('gold',x,169.96,6.715,.216,.852,9,.291)
            ball('porchlamp',x,169.96,7.28,.176,.176,.201,11)
    box('brassplate',0,177.882,DECK+7.961,2.649,.087,.811)
    box('plaque',0,177.818,DECK+7.961,2.58,.053,.745)
    for k,ch in enumerate('文华楼'):
        carved(ch,.798*(1-k),177.779,DECK+7.961,.556,.521,0,.012,'letter','letter','STXINGKA.TTF')
    # Above the doorway the characters are traditionally read right-to-left.
    return [('GardenLion','文华楼 · 入口石狮',[transform(s*11.133,177.31,DECK-.032,-3.3*s) for s in (-1,1)],1,0),
        ('Cycad','文华楼 · 门廊苏铁',[transform(s*x,180.48,DECK+.36,x*30,.772,.772,.812) for s in (-1,1) for x in (9.434,5.244)],0,0),
        ('PorchGarden','文华楼 · 楼牌与花池',[{}],1,0)]

