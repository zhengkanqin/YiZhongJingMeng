"""First-floor model classrooms. Local +Y points from the rear board towards the screen."""
from kit import *
import people
from random import Random
def colors():
    mat('c_clear','d9f0fc',.13,.27)
    for k,v in dict(frame='d1a24d',door='7c292f',inset='651e25',brass='ecbc68',panel='e4dddd',grout='c4c0bc',terra='d2c5bd',board='17181c',shadow='323638',case='efebe1',face='b2c3c6',frame2='798885',feet='343d41',wood='b87644',desk='fbe1ac',seat='d4ad73',led='fff8ea',rail='b2a281',cloth='939797',lcd='a0ddf5',bag='27364d',flask='7095a8',cup='de9991',paper='fcfcf3',pink='e7a4a1',blue='559cbd',olive='85a98a',navy='34496a',orange='e1a663',flag='d81023',star='ffdc26').items():
        mat('c_'+k,v,.33 if k in ['frame','frame2','terra','case','desk','brass','door','inset'] else .73,.39 if k in ['frame','frame2','brass'] else 0)
    for k in ['chalk0','chalk1','chalk2','chalk3','lcd_geo','lcd_lit','motto0','motto1','rear','memo','notes']:
        mat('print_'+k,'ffffff',.37 if k.startswith('lcd') else .89)
def build(x,y,L,name):
    colors()
    a=x-1.55;z0=.12
    geo='文慧' not in name;banner='文英' in name
    rng=Random(round(x*128))
    def p(u,v,z):return (a+u,y+v,z0+z)
    def b(m,u,v,z,w,d,h,t=0):box(m,*p(u,v,z),w,d,h,t)
    def c(m,u,v,z,r,h,n=12):cyl(m,*p(u,v,z),r,h,n)
    def rod(m,A,B,r,n=8):beam(m,p(*A),p(*B),r,n)
    def obs(u,v,w,d):block(a+u,y+v,w,d)
    def art(m,u,v,z,w,h,normal=-1):
        i=w*normal*.5
        mesh('print_'+m,[p(u+i,v,z-h*.5),p(u-i,v,z-h*.5),p(u-i,v,z+h*.5),p(u+i,v,z+h*.5)],[(0,1,2,3)])
    def section(t):group(name+' · 首层教室 / '+t)
    section('墙面与遮阳')
    b('c_terra',0,L/2,.011,9.98,L-.15,.024)
    for i in range(-4,5):b('c_rail',i,L/2,.024,.008,L-.22,.003)
    for i in range(1,12):b('c_rail',0,i*L/12,.024,9.84,.008,.003)
    for v,s in [(0,1),(L,-1)]:
        b('t_wall',0,v,1.84,10,.21,3.68);obs(0,v,10,.22)
        b('c_panel',0,v+.121*s,.675,9.86,.027,1.31)
        b('t_plinth',0,v+.137*s,.082,9.86,.024,.135)
        b('white',0,v+.132*s,1.325,9.86,.019,.028)
        for i in range(3):b('c_grout',0,v+.138*s,.325*(i+1),9.83,.01,.005)
        for i in range(-8,9):b('c_grout',i*.59,v+.137*s,.67,.004,.009,1.3)
    obs(-5.04,L/2,.28,L)
    b('c_panel',-4.895,L/2,.48,.06,L-.245,.903)
    b('t_plinth',-4.86,L/2,.093,.065,L-.25,.14)
    b('c_panel',4.892,L/2,.72,.074,L-4.52,1.17)
    for i in range(1,4):
        b('c_grout',4.853,L/2,.32*i,.009,L-4.55,.006)
        if i<3:b('c_grout',-4.864,L/2,.314*i,.01,L-.25,.006)
    for i in range(1,20):
        v=i*L/20
        b('c_grout',-4.864,v,.503,.01,.006,.80)
        if 2.32<v<L-2.32:b('c_grout',4.85,v,.706,.01,.006,1.133)
    # Full-height folded curtains and brass curtain rings
    rod('steel',(-4.701,.33,3.096),(-4.701,L-.33,3.096),.024)
    for v,w in [(.65,.65),(L/2-.32,.59),(L/2+.32,.59),(L-.67,.67)]:
        pts=[];faces=[]
        for j in range(8):
            for i in range(37):
                T=i/36;h=j/7
                u=-4.691+(.056+.02*h)*cos(T*tau*6+.54*h)+.056*h
                t=v+(T-.5)*w*(1+.23*h+.04*sin(h*10))
                pts.append(p(u,t,3.054-2.422*h+.021*h*cos(T*tau*6)))
                if j*i:
                    q=len(pts)-1;faces.append((q-38,q-37,q,q-1))
        mesh('c_cloth',pts,faces,True)
        for i in range(7):
            rod('c_brass',(-4.71,v+(i/6-.5)*w,3.119),(-4.66,v+(i/6-.5)*w,3.016),.014)
    for s in (-1,1):
        u=s*4.83
        b('c_paper',u,L/2,2.169,.03,.766,1.935)
        for k in (-1,1):b('t_banner',u-.021*s,L/2+k*.36,2.169,.013,.009,1.91)
        for j,ch in enumerate('静下心来做人潜下心来做事'):
            sign('t_banner',ch,a+u-.024*s,y+L/2,z0+3.011-.144*j-(.066 if j>5 else 0),.166,.155,-s*pi*.5)
    section('前墙与多媒体讲台')
    b('c_terra',0,L-1.073,.105,7.58,1.887,.166)
    b('t_rails',0,L-2.022,.17,7.60,.028,.037)
    b('c_shadow',0,L-.192,1.682,6.46,.11,1.778)
    for s in [-1,1]:
        b('steel',0,L-.265,1.682+s*.899,6.5,.085,.043)
        b('steel',s*3.216,L-.257,1.682,.024,.064,1.807)
        b('c_board',s*2.361,L-.262,1.682,1.663,.07,1.751)
        art('chalk'+str((s+1)//2+(0 if geo else 2)),s*2.36,L-.299,1.68,1.64,1.73)
        b('c_shadow',s*1.533,L-.316,1.682,.015,.044,1.741)
        b('c_board',s*1.646,L-.34,1.682,.023,.061,.224)
    b('c_board',0,L-.261,1.682,3.052,.068,1.75)
    art('lcd_geo' if geo else 'lcd_lit',0,L-.3,1.675,2.85,1.602)
    b('steel',0,L-.311,.775,6.55,.209,.042)
    b('c_frame2',0,L-.412,.8,6.54,.017,.038)
    for i,col in enumerate(['c_paper','c_pink','cream','c_blue']):b(col,-2.73+.168*i,L-.354,.807,.123,.021,.02)
    b('t_book',1.9,L-.348,.835,.224,.093,.08)
    b('c_paper',0,L-.143,2.913,6.38,.044,.561)
    art('motto0' if banner else 'motto1',0,L-.169,2.913,6.37,.544)
    rod('c_shadow',(0,L-.16,2.935),(0,L-.24,2.935),.241,52)
    rod('c_paper',(0,L-.239,2.935),(0,L-.256,2.935),.216,52)
    for i in range(60):
        phi=tau*i/60;rx=sin(phi);rz=cos(phi)
        r=.178 if i%5==0 else .195
        rod('c_board',(.208*rx,L-.262,2.935+.208*rz),(r*rx,L-.262,2.935+r*rz),.0047 if i%5==0 else .002,5)
        if i%5==0:sign('c_board',str(i//5 or 12),a+.144*rx,y+L-.264,z0+2.935+.144*rz,.061,.05)
    for i,r,col,h in [(49,.103,'c_board',.009),(9,.169,'c_board',.006),(28,.177,'c_flag',.003)]:
        rx=sin(tau*i/60);rz=cos(tau*i/60)
        rod(col,(-.017*rx,L-.269,2.935-.017*rz),(rx*r,L-.269,2.935+rz*r),h)
    rod('c_flag',(0,L-.274,2.935),(0,L-.28,2.935),.013)
    if banner:
        # Five-star flag above the clock on the beam face
        b('c_flag',0,L-.194,3.334,.59,.028,.393)
        for j,(xx,yy,r) in enumerate([(5,5,3),(10,2,1),(12,4,1),(12,7,1),(10,9,1)]):
            t=pi*.5 if j==0 else __import__('math').atan2(yy-5,5-xx)
            vs=[p((xx-15)*.01965,L-.216,3.531-yy*.01965)]
            for k in range(10):
                q=t+k*pi/5;ra=.01965*r*(.382 if k%2 else 1)
                vs.append(p((xx-15)*.01965+ra*cos(q),L-.216,3.531-yy*.01965+ra*sin(q)))
            mesh('c_star',vs,[(0,i+1,(i+1)%10+1) for i in range(10)])
        for s,tx in [(-1,'富强  民主  文明  和谐'),(1,'爱国  敬业  诚信  友善')]:
            b('t_banner',1.79*s,L-.184,3.363,2.94,.015,.334)
            sign('c_star',tx,a+1.79*s,y+L-.202,3.354+z0,2.601,.18)
    for s in [-1,1]:
        xx=s*3.95
        b('c_shadow',xx,L-.27,2.91,.34,.27,.495)
        b('t_leg',xx,L-.411,2.91,.301,.028,.421)
        for i in range(9):b('c_shadow',xx,L-.43,2.746+.04*i,.25,.009,.009)
        b('white',xx,L-.185,1.01,.417,.073,.11)
        for i in range(3):b('t_wall',xx-.125+.125*i,L-.235,1.015,.093,.036,.067)
    b('c_rail',3.72,L-.155,1.928,.912,.049,1.355)
    art('memo',3.72,L-.185,1.928,.892,1.329)
    # Freestanding air conditioner and conference lectern
    b('c_case',-4.195,L-.443,1.036,.829,.553,2.01);obs(-4.195,L-.443,.83,.56)
    b('c_shadow',-4.195,L-.729,1.77,.741,.039,.365)
    for j in range(7):b('white',-4.195,L-.753,1.61+j*.053,.76,.035,.032)
    b('c_face',-4.195,L-.725,1.297,.267,.017,.165)
    b('c_shadow',-4.195,L-.74,1.297,.2,.017,.075)
    for j in range(6):b('t_sill',-4.195,L-.731,.22+j*.037,.702,.025,.015)
    # offset leaves a clear central route
    u=-.942;v=L-1.487
    obs(u,v,1.787,.76)
    b('t_plinth',u,v,.249,1.68,.673,.118)
    b('c_case',u,v,.671,1.68,.65,.817)
    b('white',u,v,1.113,1.794,.774,.089)
    b('c_frame2',u,v-.322,.71,1.362,.038,.542)
    b('t_wall',u,v-.352,.713,1.331,.032,.52)
    for i in range(17):b('t_sill',u+.049*i-.394,v-.37,.63+.021*sin(i*.56),.031,.009,.012)
    b('t_book2',u+.147,v,1.186,.423,.306,.053)
    b('white',u+.147,v,1.216,.409,.302,.015)
    c('c_cup',u-.552,v-.114,1.255,.068,.176)
    for i in range(5):rod(rng.choice(['red','t_sign','gold']), (u-.553,v-.112,1.27),(u-.602+.03*i,v-.11+rng.uniform(-.051,.04),1.439+rng.uniform(0,.081)),.009,6)
    section('后墙与书柜')
    b('t_sign',0,.168,2.194,6.316,.062,2.00)
    art('rear',0,.204,2.194,6.276,1.964,1)
    for s in [-1,1]:
        rod('t_banner',(s*3.512,.125,2.74),(s*3.512,.168,2.74),.205,28)
        sign('white','静',a+s*3.512,y+.172,z0+2.74,.33,.311,pi)
    u=-3.961
    obs(u,.38,1.516,.559)
    b('wood',u,.179,1.087,1.49,.072,2.109)
    for i in range(5):b('c_wood',u+.485*i-.727,.414,1.094,.039,.475,2.113)
    for j in range(6):
        b('c_wood',u,.423,.068+.416*j,1.501,.488,.042)
        if j==5:continue
        for i in range(3):
            for k in range(rng.choice([0,0,4,7,9])):
                h=rng.uniform(.195,.331)
                b(rng.choice(['c_paper','c_pink','c_olive','t_book','c_navy','c_orange']),u-.67+.485*i+.044*k,.412,.09+.416*j+.5*h,.041,.24,h)
    for j in range(2):
        for k in range(7):
            b('c_case',-1.942+k*.601,.364,.314+.551*j,.586,.45,.538)
            b('c_face',-1.942+k*.601,.596,.314+.551*j,.557,.021,.51)
            b('c_shadow',-1.942+k*.601,.613,.452+.551*j,.109,.022,.021)
    obs(-.133,.363,4.19,.481)
    people.teacher(a,y,L)
    furniture(p,b,c,rod,obs,section,L,rng)

def furniture(p,b,c,rod,obs,section,L,rng):
    section('铝框课桌椅与书本')
    colors=['c_pink','c_blue','c_navy','c_olive','c_orange','t_book','t_book3']
    def book(u,v,z,w,d,th,col,t=0):
        b(col,u,v,z+th/2,w,d,th,t)
        b('c_paper',u-.004*sin(t),v+.004*cos(t),z+th/2,w-.008,d-.005,th-.005,t)
    def note(u,v,z,t):
        b('c_paper',u,v,z+.003,.181,.249,.006,t)
        mesh('print_notes',[p(u+i*cos(t)-j*sin(t),v+i*sin(t)+j*cos(t),z+.007) for i,j in [(-.089,-.123),(.089,-.123),(.089,.123),(-.089,.123)]],[(0,1,2,3)])
    for j in range(5):
        v=3.03+j*1.389
        for k,center in enumerate((-3.38,-1.35,1.35,3.38)):
            obs(center,v-.216,1.291,1.067)
            for s in [-1,1]:
                u=center+s*.322
                b('c_wood',u,v,.75,.634,.46,.035)
                b('c_desk',u,v,.769,.634,.46,.014)
                b('c_face',u,v+.014,.559,.552,.39,.019)
                b('c_face',u,v+.201,.644,.556,.022,.181)
                for q in [-1,1]:
                    x=u+q*.265
                    b('c_face',x,v+.019,.645,.023,.402,.184)
                    b('c_frame2',x,v,.068,.036,.469,.051)
                    for e in (-1,1):
                        b('c_feet',x,v+e*.202,.049,.052,.079,.052)
                        rod('c_frame2',(x,v,.393),(x,v+.176*e,.713),.016,6)
                    b('c_frame2',x,v,.337,.036,.059,.526)
                    b('steel',x,v-.033,.481,.022,.012,.071)
                    for e in [-1,1]:c('steel',u+.277*q,v+.181*e,.776,.006,.002,6)
                for t in range(rng.randrange(1,5)):
                    book(u-.09,v-.035,.57+t*.031,.251,.268,.031,rng.choice(colors),rng.uniform(-.06,.06))
                # Individual seats on tubular legs
                U=u+rng.uniform(-.026,.026);V=v-rng.uniform(.482,.546)
                b('c_seat',U,V,.462,.361,.345,.037)
                b('c_desk',U,V,.484,.364,.344,.013)
                for q in [-1,1]:
                    x=U+q*.141
                    for e in (-1,1):
                        rod('c_frame2',(x,V+.16*e,.048),(x,V+.105*e,.446),.017,6)
                        b('c_feet',x,V+.16*e,.046,.041,.046,.045)
                    rod('c_frame2',(x,V-.128,.24),(x,V+.128,.24),.012,6)
                rod('c_frame2',(U-.149,V+.121,.29),(U+.149,V+.121,.29),.013,6)
                occupied=(j,k,s) not in [(0,1,1),(0,2,-1),(2,0,-1),(3,2,1),(1,3,-1),(4,1,-1)]
                if occupied:
                    people.pupil(U,V,k,j,s,p)
                    note(u+.077,v-.023,.779,rng.uniform(-.09,.09))
                    note(u-.099,v-.023,.779,rng.uniform(-.06,.06))
                    for q in range(rng.randrange(1,5)):
                        book(u-.105,v+.164,.778+.023*q,.245,.116,.023,rng.choice(colors),rng.uniform(-.05,.05))
                elif rng.random()<.87:
                    z=.778
                    for h in range(rng.randrange(1,5)):
                        book(u+.151*s,v+.021,z,.212,.278,.023,rng.choice(colors),rng.uniform(-.15,.15))
                        z+=.023
                    if rng.random()>.51:note(u+.146*s,v+.018,z,rng.uniform(-.1,.1))
                if not occupied and rng.random()<.83:
                    t=rng.uniform(-.23,.23)
                    note(u-.119*s,v-.048,.779,t)
                    rod(rng.choice(['t_sign','c_board','red','t_rails']),(u-.146*s,v+.058,.794),(u-.07*s,v-.07,.794),.0056,6)
                if rng.random()<.31:
                    m=rng.choice(['c_case','c_flask','c_cup','t_shadow'])
                    c(m,u-.221*s,v+.161,.876,.039,.20)
                    c('steel',u-.221*s,v+.161,.969,.04,.016)
                    c(m,u-.221*s,v+.161,.994,.041,.035)
                if rng.random()<.17:
                    x=u+s*.335
                    b(rng.choice(['c_bag','c_cup','c_navy','c_flask']),x,v-.036,.353,.141,.282,.356)
                    for t in (-1,1):rod('c_bag',(x,v-.04+.09*t,.517),(x-.041*s,v-.04,.68),.014,6)
                    b('c_bag',x+.067*s,v-.032,.296,.035,.256,.15)
                    b('c_rail',x+.092*s,v-.032,.367,.006,.207,.012)
    section('吊扇与护眼灯')
    for v in [2.294,5.072,7.892,10.412]:
        for u in [-3.06,0,3.06]:
            if v>10 and u==0:continue
            for e in (-1,1):
                rod('c_frame2',(u,v+e*.47,3.137),(u,v+e*.47,3.56),.006,6)
            b('c_rail',u,v,3.163,.362,1.347,.056)
            b('c_brass',u,v,3.145,.379,1.36,.035)
            b('c_led',u,v,3.12,.338,1.315,.024)
    for u in [-1.72,1.72]:
        for v in [3.99,8.671]:
            c('c_case',u,v,3.455,.086,.106)
            c('c_rail',u,v,3.249,.022,.391)
            c('c_rail',u,v,3.016,.152,.133,18)
            c('c_case',u,v,2.966,.147,.061,18)
            off=rng.random()*tau
            for j in range(3):
                t=off+tau*j/3
                b('c_case',u+.426*cos(t),v+.426*sin(t),3.007,.657,.115,.023,t)
    for xx in [-1.96,1.96]:
        for dx in [-.892,.892]:rod('t_leg',(xx+dx,L-1.08,3.53),(xx+dx,L-1.08,3.453),.006)
        b('c_case',xx,L-1.08,3.423,2.146,.085,.089)
        b('c_led',xx,L-1.031,3.405,2.103,.021,.045)
