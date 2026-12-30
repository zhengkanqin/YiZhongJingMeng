# -*- coding: utf-8 -*-
"""Street-front buildings. The western gym follows the planning drawing."""
from math import pi, sin, cos
from kit import group, mat, box, cyl, beam, mesh, sign, roof, block
from axis import window


def panel_door(x, y, w, h, angle=0, pairs=2):
    c,s=cos(angle),sin(angle)
    def detail(m,u,v,z,W,D,H):
        box(m,x+c*u-s*v,y+s*u+c*v,z,W,D,H,angle)
    detail('a_shadow',0,0,h/2,w,.191,h)
    detail('a_glass',0,-.107,h/2,w-.14,.06,h-.144)
    for j in range(2*pairs+1):
        detail('a_alu',w*(j/(2*pairs)-.5),-.173,h*.5,.089,.087,h+.015)
    for z in (.21,2.57,h-.08):
        detail('a_alu',0,-.176,z,w+.024,.092,.119)
    for i in range(pairs):
        for side in (-1,1):
            detail('steel',((i+.5)/pairs-.5)*w+.156*side,-.26,1.428,.037,.073,.797)
    detail('a_floor',0,-.323,.095,w+.533,.915,.189)


def parapet(x,y,w,d,z):
    box('a_flat',x,y,z,w,d,.17)
    for s in (-1,1):
        for dz,h,g,m in ((.299,.519,.221,'white'),(.588,.076,.292,'a_alu')):
            box(m,x+s*(w*.5-.094),y,z+dz,g,d,h)
            box(m,x,y+s*(d*.5-.094),z+dz,w,g,h)


def lantern_roof():
    # Four blue roof skirts frame a long open rectangle over the high hall.
    x,y=100.8,-36.37
    def ring(w,d,z):
        return [(x+i*w,y+j*d,z) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
    base=ring(23.81,9.03,19.711)
    top=ring(15.24,3.045,21.197)
    for i in range(4):
        j=(i+1)%4
        mesh('roof',[base[i],base[j],top[j],top[i]],[(0,1,2,3)])
        beam('a_cap',base[i],top[i],.088,7)
        beam('a_cap',base[i],base[j],.089,7)
        beam('a_cap',top[i],top[j],.103,7)
        n=58 if i%2==0 else 24
        for k in range(1,n):
            t=k/n
            def interp(pts):
                return tuple(a*(1-t)+b*t for a,b in zip(pts[i],pts[j]))
            beam('a_cap',interp(base),interp(top),.024,5)
    box('a_shadow',x,y,18.806,45.15,16.27,1.816)
    for s in (-1,1):
        for k in range(101):
            box('a_burgundy',x-22.50+k*.45,y+s*8.143,18.815,.183,.311,1.689)
        for k in range(33):
            box('a_burgundy',x+s*22.641,y-7.85+k*.491,18.815,.313,.188,1.689)
        box('a_shadow',x,y+s*3.043,20.42,30.52,.16,1.544)
        box('a_shadow',x+s*15.241,y,20.42,.147,6.09,1.541)
    # Skylight mullions are visible only from above.
    box('a_glass',x,y,19.789,30.48,6.02,.114)
    for k in range(21):
        box('a_alu',x-15.225+k*1.5225,y,19.864,.077,6.062,.088)
    box('a_cap',x,y,19.887,30.49,.087,.101)


def comprehensive():
    group('综合楼 · 城市立面')
    # The street facade has a deep colonnade and a recessed two-level lobby.
    x,y=100.8,-36.37
    box('a_floor',x,-45.285,.046,50.4,4.47,.156)
    box('a_sand',x,-34.731,4.305,45.70,16.535,8.61)
    block(x,-34.731,45.7,16.535)
    for i in range(10):
        u=80.343+i*4.546
        if i in (6,7,8):
            panel_door(u,-43.031,4.375,3.763)
        else:
            window(u,-43.037,2.005,3.479,3.202,3,0,'a_alu')
        window(u,-43.041,6.485,3.441,3.366,3,0,'a_alu')
        for j in range(4):
            box('a_mullion',u,-43.156,4.015+j*.123,3.523,.314,.068)
    for i in range(13):
        u=76.48+i*4.035
        if i in (7,8,9,10):
            continue
        box('a_sand',u,-46.081,4.269,.719,1.367,8.535)
        box('a_dark',u,-46.081,.342,.773,1.405,.679)
        block(u,-46.081,.744,1.386)
    # Behind the western cantilever is a basalt shaft with small square lights.
    box('a_dark',83,-34.751,4.221,10.6,16.402,8.442)
    block(83,-34.751,10.6,16.402)
    for j in range(5):
        for i in range(3):
            if (i+j)%4!=1:
                box('a_shadow',77.657,-41.733+i*1.181,2.504+j*1.176,.102,.529,.533)
    panel_door(77.636,-33.927,1.959,2.808,-pi/2,1)
    for k in range(2):
        cyl('white',76.742,-29.62-k*9.41,4.241,.429,8.482,12)
        block(76.742,-29.62-k*9.41,.866,.866)
    # Thick upper frame and recessed curtain wall.
    box('a_sand',x,y,8.55,50.4,20.86,.78)
    box('a_sand',x,y,17.414,50.40,20.86,.981)
    box('a_dark',x,y,12.94,47.68,18.655,8.143)
    for side in (-1,1):
        e=y+side*9.493
        angle=pi if side==1 else 0
        for i in range(22):
            u=x+(i-10.5)*2.167
            for v in (10.751,15.01):
                window(u,e,v,1.981,3.763,2,angle,'a_mullion',0)
            for k in range(4):
                box('a_alu',u,e+side*.067,12.669+k*.113,2.023,.217,.061)
        for i in range(23):
            u=x+(i-11)*2.167
            box('a_sand',u,y+side*9.929,12.917,.445,1.002,8.111)
        for s in (-1,1):
            box('a_sand',x+s*24.414,y+side*9.93,12.927,1.577,.994,8.104)
        # White perimeter around the dark red recessed end wall.
        wall=x+side*24.057
        box('a_burgundy',wall,y,12.934,.552,19.231,8.136)
        for s in (-1,1):
            box('a_sand',x+side*24.924,y+s*9.746,12.914,.553,1.372,8.123)
        for k in range(5):
            p=y+(k-2)*3.267
            for v in (11.198,14.718):
                window(x+side*24.43,p,v,2.327,3.238,3,side*pi/2,'a_mullion',1)
            box('a_sand',x+side*24.65,p+1.351,12.91,.619,.43,7.074)
            box('a_alu',x+side*24.709,p,12.098,.667,2.747,.108)
    for j in range(5):
        box('a_joint',x,y-10.446,17.041+j*.184,50.328,.019,.012)
    # A dark sign blade, then the smaller roof and ribbed canopy on the right.
    box('a_dark',100.57,-46.078,4.286,3.073,1.446,8.516)
    block(100.57,-46.078,3.079,1.452)
    for j,ch in enumerate('综合楼'):
        sign('a_sand',ch,100.57,-46.834,6.86-j*1.398,1.097,1.025)
    box('a_dark',131.565,-39.278,2.146,10.825,14.007,4.329)
    block(131.565,-39.278,10.825,14.007)
    for u in (128.76,131.55,134.34):
        window(u,-46.301,2.138,1.266,3.31,2,0,'a_alu',0)
    for j in range(4):
        window(137.003,-44.475+j*3.334,2.222,1.809,3.01,2,pi/2,'a_alu')
    roof('roof',131.455,-39.285,4.341,11.53,14.716,.881)
    box('a_alu',116.298,-46.774,4.198,25.938,7.445,.277)
    for j in range(34):
        box('a_alu',103.672+j*.761,-46.753,4.028,.086,7.426,.139)
    roof('roof',116.298,-46.833,4.352,26.207,7.812,.968)
    for u in (104.591,126.042):
        box('a_alu',u,-49.923,2.049,.276,.284,4.098)
        block(u,-49.923,.296,.301)
    lantern_roof()
    # Lower rear performance hall with scattered square windows.
    group('综合楼 · 后厅')
    box('a_cloud',114.75,-8.507,4.925,29.861,36.162,9.85)
    block(114.75,-8.507,29.861,36.162)
    parapet(114.75,-8.507,29.895,36.174,9.87)
    for side in (-1,1):
        u=114.75+side*14.953
        for j in range(7):
            box('a_joint',u,-8.5,.94+j*1.305,.042,35.951,.028)
        for j in range(15):
            box('a_joint',u,-25.413+j*2.418,4.905,.046,.031,9.79)
        for i,j,w in ((1,2,2.366),(3,3,1.133),(4,1,1.315),(5,2,1.983),(6,0,1.121),
                      (7,3,.91),(9,2,1.492),(10,3,1.226),(11,0,2.199),(12,1,1.43),(13,3,.99)):
            v=-25.387+i*2.442
            window(u+side*.063,v,1.639+j*1.988,w,w,1,side*pi/2,'a_alu',0)
        panel_door(u+side*.059,-5.851,2.587,3.094,side*pi/2,1)
    for i in range(6):
        window(103.06+i*4.576,9.576,6.843,3.353,2.739,3,pi,'a_alu')
    panel_door(114.75,9.631,5.14,3.524,pi)
    box('a_sand',114.75,10.239,3.929,7.173,2.012,.347)


def projected_gym():
    group('艺体楼 · 规划推拟')
    # Single-volume hall with blue-grey hipped roof and a ring of high windows.
    x,y=-101.8,-25.61
    w,d=52.8,36.6
    box('tile',x,y,4.755,w,d,9.51)
    block(x,y,w,d)
    box('a_dark',x,y,.237,w+.32,d+.32,.475)
    for z,h in ((3.683,.351),(5.183,.281),(8.649,.447),(9.484,.431)):
        box('white',x,y,z,w+.568,d+.564,h)
    for side in (-1,1):
        e=y+side*(.5*d+.079)
        for i in range(10):
            u=x+(i-4.5)*w/10
            window(u,e,6.924,4.183,2.88,5,pi if side==1 else 0,'cream',2)
            if side==-1 and i in (4,5):
                panel_door(u,e,4.339,3.286)
            elif side==-1 or i<5:
                window(u,e,2.081,3.095,2.294,4,pi if side==1 else 0,'cream')
        for i in range(11):
            u=x+(i-5)*w/10
            box('white',u,e,4.708,.599,.589,9.42)
        g=x+side*(w*.5+.054)
        for i in range(7):
            v=y+(i-3)*d/7
            window(g,v,6.922,4.119,2.883,5,side*pi/2,'cream',2)
            if i==2:
                panel_door(g,v,3.229,3.154,side*pi/2)
            elif i%2:
                window(g,v,2.193,2.923,1.995,3,side*pi/2,'cream')
        for i in range(8):
            box('white',g,y+(i-3.5)*d/7,4.703,.591,.55,9.416)
    roof('a_gym',x,y,9.74,w+1.053,d+1.059,3.711)
    box('a_alu',x,y,9.722,w+1.101,d+1.108,.188)
    # The annex has a flat roof in the user's site drawing.
    box('a_cloud',-77.72,-1.281,2.661,41.078,12.137,5.322)
    box('a_cloud',-66.2,-16.556,2.658,18.241,18.595,5.317)
    block(-77.72,-1.281,41.078,12.137)
    block(-66.2,-16.556,18.241,18.595)
    parapet(-77.72,-1.281,41.12,12.185,5.36)
    parapet(-66.2,-16.548,18.28,18.623,5.349)
    for i in range(9):
        window(-95.868+i*4.533,4.812,2.604,3.168,2.94,4,pi,'a_alu')
    for i in range(7):
        v=-23.767+i*4.313
        if i==3:
            panel_door(-57.039,v,3.91,3.43,pi/2)
            box('white',-56.133,v,3.818,2.396,5.317,.331)
        else:
            window(-57.057,v,2.428,3.181,2.742,4,pi/2,'a_alu')
    for i in range(4):
        window(-72.979+i*4.484,-25.897,2.454,3.287,2.803,3,0,'a_alu')


def build():
    for k,v in dict(sand='efe9db',burgundy='632f33',dark='4b525a',alu='a3a9ad',
                    mullion='454a51',shadow='202530',glass='36515e',floor='b5b3ad',
                    cloud='d6dcdf',flat='a4a6a2',joint='a1a6a8',cap='2b709d',gym='598baa').items():
        mat('a_'+k,v,.41 if k in ('glass','alu','cap') else .72)
    comprehensive()
    projected_gym()
