"""Shared five-storey residence. Ground-floor circulation is modelled, not a cutaway."""
from kit import *
from random import Random
H=3.5
Y=15.54
def palette():
    for k,v in dict(blue='a3bad2',end='94abc0',white='f1f4fc',plinth='565363',jamb='6a7688',frame='dfab50',trim='fae0a8',cool='869bb4',glass='708697',glass2='647886',glass3='81919d',steel='edeef4',shiny='bcc1cf',ladder='668cd7',door='407788',board='e5ddd2',stripe='c24350',frost='dde3ec',navy='465797',timber='ebd0ac',light='f6f7fc',slate='7b7981',wall='f6f3f5',half='767582',floor='d6d3d9',seat='808996',base='333342',sun='fffdfa',rail='383749',ink='324b6a').items():
        mat('d_'+k,v,.31 if k in ['glass','glass2','glass3','frame','steel','shiny','board','door'] else .68,.38 if k in ['frame','shiny','glass','glass2','glass3'] else .03)
def bay(s,m,k,j):
    z=.12+k*H
    def b(t,x,r,h,w,d,u):box('d_'+t,s*x,m+r,z+h,w,d,u)
    # Between the wide transom light and the two slender side casements
    b('blue',11.09,0,.51,.26,4.44,1.02)
    b('blue',11.09,0,3.054,.26,4.44,.728)
    prev=-2.22
    for n,(r,width) in enumerate([(-1.63,.56),(-.28,.992),(1.43,.696)]):
        start=r-width/2
        b('blue',11.09,(start+prev)/2,1.855,.26,start-prev,1.67)
        prev=r+width/2
        clear=s==1 and k==0 and j==8
        if clear:
            mesh('c_clear',[(11.079,m+r+t,z+h) for t,h in [(-width/2,1.02),(width/2,1.02),(width/2,2.69),(-width/2,2.69)]],[(0,1,2,3)])
        else:b(['glass','glass2','glass3'][(j*7+k+n)%3],11.065,r,1.855,.037,width,1.672)
        for t in [-1,1]:b('frame',11.09,r+t*(width/2-.025),1.855,.095,.057,1.67)
        for h in [1.044,2.208,2.663]:b('frame',11.09,r,h,.095,width,.056)
        if n==1:b('frame',11.092,r,1.63,.095,.048,1.163)
        b('cool',11.152,r,1.009,.216,width+.052,.032)
    b('blue',11.09,(prev+2.22)/2,1.855,.26,2.22-prev,1.67)
    # Brackets, compressor casing, grille, service line
    if k or j%2==0:
        h=.645 if k else 3.014
        if not k:return
        b('white',11.465,-.25,h,.424,.888,.561)
        b('jamb',11.684,-.13,h,.017,.515,.465)
        for i in range(7):b('steel',11.699,-.13,h-.192+i*.064,.015,.525,.023)
        b('door',11.68,-.561,h+.152,.021,.111,.058)
        for e in [-.584,.061]:
            b('rail',11.46,e,h-.311,.54,.041,.044)
            beam('d_rail',(11.22*s,m+e,z+h-.545),(11.65*s,m+e,z+h-.317),.019,5)
        beam('d_white',(11.361*s,m-.61,z+h-.151),(11.369*s,m-.951,z+.208),.025,6)
        beam('d_white',(11.369*s,m-.951,z+.208),(11.226*s,m-.958,z+.188),.025,6)
def structure():
    from living import top_roof
    group('@生活区学生公寓')
    for k in range(6):
        b=k*H+.12
        box('d_white',0,0,b-.084,22.31,44.8,.168)
        for s in (-1,1):
            if k:
                box('d_white',s*11.162,0,b-.043,.162,44.8,.264)
                for t in (-1,1):
                    box('d_white',s*6.307,22.321*t,b-.043,9.73,.19,.264)
            if k==5:continue
            for j in range(10):bay(s,(j-4.5)*4.44,k,j)
    for s in (-1,1):
        box('d_plinth',11.16*s,0,.558,.19,44.8,1.087)
        box('sidewalk',11.95*s,0,.045,1.421,45.06,.083)
        for j in [-21.94,-13.32,-4.44,4.44,13.32,21.94]:
            cyl('d_cool',s*11.32,j,8.873,.075,17.421,9)
            for k in range(5):cyl('d_shiny',s*11.32,j,1.39+k*H,.093,.068,8)
        # End wall, central open galleries and west/east stair windows
        for t in (-1,1):
            box('d_end',6.264*t,22.242*s,8.85,9.48,.274,17.534)
            box('d_plinth',6.264*t,22.331*s,.563,9.49,.116,1.101)
            for k in range(5):
                x=9.822*t
                box('d_jamb',x,22.389*s,2+k*H,.62,.025,1.63)
                box('d_glass2',x,22.417*s,2+k*H,.489,.035,1.48)
                for u in [-1,1]:
                    box('d_frame',x+u*.247,22.448*s,2+k*H,.041,.043,1.516)
                for v in [-.748,.271,.748]:box('d_frame',x,22.448*s,2+k*H+v,.53,.044,.048)
            box('d_blue',t*11.087,22.296*s,8.859,.263,.209,17.5)
        for k in range(1,5):
            z=k*H+.12
            box('d_rail',0,22.264*s,z+1.108,3.17,.064,.064)
            for u in range(-6,7):
                box('d_rail',u*.223,22.268*s,z+.55,.029,.039,1.10)
            for v in [.133,.878]:box('d_rail',0,22.268*s,z+v,3.157,.041,.034)
            box('d_jamb',0,s*19.32,z+1.62,3.12,.14,3.35)
            box('brown',0,s*19.418,z+1.13,1.311,.08,2.26)
        # Local entrance canopy. Room behind is open at both ends.
        box('d_base',0,23.19*s,3.147,3.766,2.06,.097)
        box('d_shiny',0,23.165*s,3.215,3.824,2.115,.07)
        for u in [-1.44,1.44]:
            beam('steel',(u,22.381*s,3.857),(u,24.098*s,3.258),.025,7)
        for i in range(2):
            box('d_floor',0,(22.52+i*.241)*s,.066-.024*i,3.45,.27,.104-.007*i)
        box('d_ink',-2.33*s,22.413*s,1.801,1.19,.075,.783)
        box('d_white',-2.33*s,22.468*s,1.791,1.107,.047,.651)
        sign('d_ink','文明寝室',-2.33*s,22.511*s,1.923,1,.159,pi if s>0 else 0)
        for j in range(3):box('d_cool',-2.33*s,22.508*s,1.57+j*.063,.903,.023,.014)
        top_roof(s,17.564)
        box('white',0,s*22.35,18.102,14.21,.24,1.081)
        box('d_blue',0,s*9.02,18.9,11.52,4.45,2.64)
        box('d_white',0,s*9.02,20.281,11.74,4.69,.179)
        for t in (-1,1):
            box('brown',5.793*t,s*9.02,18.832,.101,1.38,2.334)
            box('white',6.127*t,s*9.02,20.027,.988,1.873,.12)
        # Hallway facing the ground-floor rooms
        box('d_wall',s*1.52,0,10.527,.216,44.688,13.853)
        for j in range(10):
            m=(j-4.5)*4.44
            if not (j==8 and s==1):
                box('d_cool',6.196*s,m,1.788,9.241,4.44,3.305)
                box('d_door',1.442*s,m,1.286,.071,1.22,2.325)
                box('d_ink',1.396*s,m,1.784,.024,.274,.152)
                box('steel',1.374*s,m+.44,1.15,.087,.143,.039)
            for a in [-1,1]:
                y=m+a*1.435
                box('d_wall',1.519*s,y,1.788,.212,1.57,3.321)
                box('d_half',1.487*s,y,.659,.183,1.576,1.111)
                box('d_base',1.464*s,y,.193,.159,1.578,.133)
                box('d_frame',1.52*s,m+.63*a,1.31,.221,.056,2.4)
            box('d_wall',1.522*s,m,2.946,.219,1.316,.991)
            box('d_frame',1.519*s,m,2.431,.225,1.316,.09)
        for y in [-19,-13,-7,-1,5,11,17]:
            box('d_light',0,y,3.409,1.293,.329,.095)
            box('d_sun',0,y,3.352,1.198,.273,.035)
    box('l_terrace',0,0,17.71,13.99,44.51,.157)
    box('d_floor',0,0,.127,2.834,44.775,.026)
    for i in range(61):box('d_seat',0,-22.2+.74*i,.142,2.834,.007,.003)
    for i in [-1,0,1]:box('d_seat',i*.728,0,.142,.007,44.77,.003)
    for i in [-1,1]:
        box('d_white',1.35,Y+i*.698,2.159,.074,.124,.238)
    sign('d_ink','１０９',1.387,Y,2.754,.741,.188,-pi/2)
    # Door leaf against the return wall
    box('d_door',2.174,Y+.595,1.266,1.132,.068,2.282)
    box('d_glass',2.209,Y+.594,1.816,.767,.091,.466)
    box('steel',2.578,Y+.499,1.147,.179,.159,.043)
def bunks():
    group('@寝室 · 上下铺与储物')
    for s in [-1,1]:
        y=Y+1.598*s
        for x in [4.018,6.193]:
            for t in [-1,1]:
                for e in [-1,1]:
                    xx=x+t*1.035;yy=y+.468*e
                    box('d_shiny',xx,yy,1.161,.059,.059,2.073)
                    box('d_steel',xx,yy,1.225,.054,.064,2.115)
                    cyl('d_seat',xx,yy,2.274,.038,.027,10)
                    for z in [.391,1.813]:box('d_steel',xx,yy,z,.075,.077,.082)
            for z in [.411,1.807]:
                for t in [-1,1]:
                    box('d_steel',x,y+t*.463,z,2.078,.061,.114)
                    box('d_shiny',x,y+t*.496,z-.013,2.045,.009,.017)
                    box('d_steel',x+t*1.035,y,z,.052,.958,.113)
                    box('d_steel',x+t*1.035,y,z+.227,.06,.89,.044)
                    for r in [-.22,.22]:box('d_steel',x+t*1.035,y+r,z+.12,.041,.044,.22)
                for i in range(9):
                    box(['d_timber','d_timber','d_board'][i%3],x,y-.4+.1*i,z+.042,2.01,.098,.039)
            # Raised safety guard with rounded ends
            a=x-.42;d=x+.963;yy=y-s*.456
            for t in [a,d]:
                rod=(t,yy,2.204)
                beam('d_steel',(t,yy,1.846),rod,.023)
                ball('d_steel',*rod,.024,.024,.024)
            beam('d_steel',(a,yy,2.204),(d,yy,2.204),.023)
            for t in [x+.062,x+.523]:
                box('d_steel',t,yy,2.039,.033,.04,.334)
            box('d_board',x+.27,yy,1.961,1.353,.036,.18)
            for t in [a-.468,a-.045]:
                beam('d_steel',(t,yy-.047*s,.376),(t,yy-.047*s,1.887),.023)
            for h in [.54,.853,1.166,1.479]:
                box('d_steel',a-.259,yy-.049*s,h,.448,.096,.046)
                box('d_ladder',a-.259,yy-.052*s,h+.026,.373,.083,.009)
            for dx in [-.54,.54]:
                box('d_board',x+dx,y,.246,.857,.84,.212)
                box('d_door',x+dx,y-s*.432,.246,.811,.032,.179)
                box('steel',x+dx,y-s*.462,.289,.131,.035,.019)
def sample():
    group('@寝室 · 门窗与阳台')
    for s in [-1,1]:
        box('d_wall',6.271,Y+2.174*s,1.778,9.425,.118,3.338)
        box('d_half',6.271,Y+2.123*s,.67,9.425,.058,1.073)
        box('d_base',6.271,Y+2.095*s,.206,9.425,.045,.137)
        box('d_wall',7.76,Y+1.581*s,1.78,.181,1.077,3.38)
        box('d_half',7.699,Y+1.581*s,.678,.092,1.077,1.073)
        box('d_frame',7.76,Y+1.017*s,1.509,.149,.074,2.758)
    box('d_floor',4.704,Y,.132,6.174,4.28,.024)
    for i in range(8):box('d_seat',2.021+.74*i,Y,.145,.005,4.192,.003)
    for i in range(-2,3):box('d_seat',4.648,Y+i*.719,.145,6.061,.005,.003)
    box('t_tilefloor',9.382,Y,.131,3.178,4.245,.021)
    box('d_wall',7.745,Y,3.165,.189,2.095,.606)
    for z in [.163,2.301,2.859]:box('d_frame',7.76,Y,z,.125,2.061,.06)
    box('d_frame',7.761,Y,2.575,.09,.057,.548)
    # Internal sliding door with one open leaf and a fixed frosted panel.
    box('d_frost',7.713,Y-.536,1.22,.042,.927,2.084)
    for s in [-1,1]:
        box('d_frame',7.71,Y-.52+s*.474,1.216,.095,.063,2.109)
        box('d_frame',7.71,Y-.52,1.216+s*1.024,.095,1,.067)
    for h,m in [(1.14,'d_stripe'),(1.189,'d_navy'),(1.253,'d_stripe')]:
        box(m,7.709,Y-.527,h,.054,.874,.029)
    box('steel',7.655,Y-.136,1.019,.045,.026,.193)
    box('d_steel',7.432,Y,3.146,.357,1.045,.317)
    box('d_light',7.241,Y,3.178,.079,1.013,.228)
    for j in range(3):box('d_seat',7.217,Y,3.009+.021*j,.077,.938,.013)
    box('d_steel',9.553,Y-1.805,.577,1.746,.596,.847)
    box('d_light',9.553,Y-1.746,1.007,1.803,.725,.089)
    for x in [9.113,9.985]:
        ball('d_shiny',x,Y-1.672,1.051,.336,.238,.018)
        cyl('steel',x,Y-2.017,1.157,.019,.266)
        beam('steel',(x,Y-2.017,1.286),(x,Y-1.801,1.286),.022)
    box('d_shiny',9.549,Y-2.068,1.797,1.684,.041,.769)
    box('d_glass',9.549,Y-2.041,1.797,1.644,.033,.718)
    for x in [3.481,6.302,9.349]:
        box('d_steel',x,Y,3.386,1.179,.254,.085)
        box('d_sun',x,Y,3.332,1.145,.217,.031)
def build():
    from living import solar_template
    palette();structure();sample();bunks();solar_template()
    group('09 学生公寓 · 入口与楼号')
    for i,x in enumerate((-236,-278,-322)):
        for j,y in enumerate((190.4,260.8)):
            for key in ['@生活区学生公寓','@寝室 · 门窗与阳台','@寝室 · 上下铺与储物']:place(key,x,y)
            if not j:place('@宿舍屋顶光伏阵列',x-3.97,y)
            block(x-6.4,y,10.02,44.8)
            block(x+6.4,y-4.47,10.02,35.86)
            block(x+6.4,y+20.01,10.02,4.79)
            for s in [-1,1]:
                block(x+1.507,y+Y+1.429*s,.242,1.579)
                block(x+7.761,y+Y+1.529*s,.199,1.119)
                block(x+5.101,y+Y+1.614*s,4.372,1.106)
                beam('d_white',(x+s*2.076,y+22.4*s,5.72),(x+s*2.076,y+22.553*s,5.72),.537,24)
                sign('d_ink',str(1+i+3*j),x+s*2.076,y+s*22.565,5.805,.463,.59,pi if s>0 else 0)
                sign('d_ink','学生公寓',x+s*2.076,y+s*22.568,5.423,.573,.142,pi if s>0 else 0)
            block(x+11.104,y+Y,.414,4.481)
            block(x+2.161,y+Y+.594,1.143,.102)
            block(x+7.723,y+Y-.527,.139,1.057)
            block(x+9.55,y+Y-1.789,1.827,.813)
    for j in range(9):box('l_silver',-225.39,260.8+(j-4)*4.44,18.81,.074,.059,1.56)
    sign('gold','让学生体验幸福教育',-225.31,260.8,18.924,39.92,1.77,pi/2)
