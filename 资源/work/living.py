"""生活区 · 宿舍、食堂与公寓。建筑位置按总平图，立面以航拍为准。"""
from math import pi, tau, cos, sin
from kit import mat, mesh, group, box, block, beam, cyl, sign, place, roof
from axis import window


def facade(m, x, y, z, w, h, side=1):
    """Thin face detail along a Y-aligned elevation."""
    a, b = w/2, h/2
    mesh(m, [(x,y-a,z-b),(x,y+a,z-b),(x,y+a,z+b),(x,y-a,z+b)],
         [(0,1,2,3) if side>0 else (3,2,1,0)])


def top_roof(side, height):
    # Side-on the roof is a pitched blue apron around a flat service terrace.
    x1, x2 = 7.05*side,11.64*side
    y1,y2 = -22.40,22.40
    z1,z2 = height+1.75,height+.30
    verts=[(x1,y1,z1),(x2,y1,z2),(x2,y2,z2),(x1,y2,z1),
           (x1,y1,z2),(x1,y2,z2)]
    faces=[(0,1,2,3),(4,1,0),(0,3,5,4),(5,3,2),(4,5,2,1)]
    mesh('roof',verts,faces if side>0 else [tuple(reversed(f)) for f in faces])
    box('l_coping',x1,0,z1,.21,44.92,.17)
    box('white',x2,0,z2-.066,.145,44.92,.213)
    for sy in (-1,1):
        y=22.39*sy
        beam('white',(x1,y,z1+.14),(x2,y,z2+.12),.172,6)
        box('white',x1,y,z1-.69,.23,.25,1.83)
    for j in range(51):
        y=-22.12+j*.8848
        beam('l_roofseam',(x1,y,z1+.028),(x2,y,z2+.024),.032,4)


def solar_template():
    # The photograph looking across the playing field shows dark collector
    # arrays on the dorms nearest the courts. They occupy one roof slope only.
    group('@宿舍屋顶光伏阵列')
    for j in range(24):
        y=-21.96+1.83*j
        box('l_collector',-4.993,y+.90,19.35,3.13,1.76,.106)
        for i in (-1,1):
            box('l_silver',-4.993+i*1.58,y+.90,19.36,.046,1.82,.151)
        box('l_silver',-4.993,y+.90,19.412,3.12,.032,.028)
        box('l_silver',-4.993,y+.90,19.414,.035,1.75,.028)
        if j%2==0:
            for k in (-6.30,-3.68):
                box('l_silver',k,y+.15,18.47,.084,.085,1.69)


def entrance(x, y, s, label, wide=3.22, top=2.63, canopy=1.85):
    # s=-1 faces the gate, +1 faces the back of the site.
    box('shade',x,y+s*.071,top/2+.113,wide+.3,.153,top+.247)
    box('l_shadow',x,y+s*.158,top/2+.16,wide,.085,top)
    for i in range(5):
        box('nickel',x+(i-2)*wide/4,y+.229*s,top/2+.15,.066,.081,top)
    for h in (.195,top-.394,top+.163):
        box('nickel',x,y+s*.23,h,wide+.07,.081,.073)
    for side in (-1,1):
        box('l_silver',x+side*.117,y+s*.36,1.19,.041,.061,.65)
    box('white',x,y+s*canopy/2,top+.49,wide+1.78,canopy,.221)
    box('roof',x,y+s*canopy/2,top+.628,wide+1.89,canopy+.09,.078)
    box('l_plate',x,y+s*(canopy+.044),top+.47,wide+.42,.055,.505)
    sign('white',label,x,y+s*(canopy+.085),top+.47,wide-.13,.365,pi if s>0 else 0)
    for j in range(2):
        d=canopy+.24-.33*j
        box('l_step',x,y+s*d/2,.057+j*.089,wide+1.46-.23*j,d,.10)


def canteen_steps(x):
    # Exterior side stair beside the recessed ground-floor colonnade.
    base, rise, run, y = .065, .17, .301, 244.27
    for i in range(25):
        z=base+rise*(i+1)
        box('l_cool',x,y+run*i,z/2,2.47,run,z)
        box('l_step',x,y+run*i,z,2.5,run+.013,.05)
    box('tile',x,252.67,2.14,2.58,2.13,4.28)
    box('white',x,252.67,4.295,2.58,2.13,.091)
    for side in (-1,1):
        px = x+side*1.205
        verts = [(px+dx,py,pz) for dx in (-.092,.092) for py,pz in (
            (244.14,.06),(251.72,.06),(251.72,5.28),(244.14,1.01))]
        mesh('tile',verts,[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)])
        beam('white',(px,244.10,1.025),(px,251.78,5.32),.129,6)
    block(x,248.92,2.58,9.72)


def dining_table(x,y):
    box('l_table',x,y,.822,2.52,.81,.096)
    for side in (-1,1):
        box('l_silver',x+.87*side,y,.421,.107,.64,.789)
        box('l_silver',x+.87*side,y,.204,.098,1.56,.094)
        box('l_silver',x,y+.723*side,.463,1.91,.099,.085)
        for j in (-1,1):
            box('l_silver',x+.87*j,y+.721*side,.324,.088,.088,.31)
        for i in range(4):
            box('l_seat',x+.613*(i-1.5),y+.723*side,.524,.49,.399,.092)
    block(x,y,2.52,1.79)


def dining_room():
    group('10 食堂 · 一层餐厅')
    box('l_floor',-169.5,258.11,.01,31.15,22.52,.134)
    for i in range(4):
        for j in range(6):
            x,y=(-181.63,-175.91,-163.09,-157.37)[i],249.80+2.92*j
            dining_table(x,y)
            if j%2==0:
                box('white',x,y,3.852,1.98,.46,.126)
                box('lamp',x,y,3.773,1.76,.377,.04)
    # A clear central aisle leads to the service line.
    box('l_silver',-169.5,268.48,.566,29.53,1.27,1.03)
    box('l_table',-169.5,268.48,1.114,29.89,1.57,.116)
    block(-169.5,268.48,29.89,1.59)
    box('l_reveal',-169.5,269.12,1.96,29.14,.11,1.65)
    box('white',-169.5,268.75,3.46,30.31,1.11,1.32)
    for i in range(8):
        xx=-169.5+(i-3.5)*3.64
        box('l_plate',xx,268.15,3.24,3.47,.118,.71)
        sign('white',str(i+1).zfill(2),xx,268.073,3.24,.91,.425)
        for u in (-1.71,1.71):
            box('l_silver',xx+u,268.42,2.03,.083,.22,1.75)
        for j in range(4):
            box('shade',xx+(j-1.5)*.62,268.53,1.199,.539,.55,.066)
            box('l_step',xx+(j-1.5)*.62,268.53,1.229,.465,.47,.029)
    # A pair of open doors. Glass sidelights flank the threshold.
    for s in (-1,1):
        x=-169.5+s*9.042
        box('tile',x,247.05,2.1,12.97,.33,4.2)
        block(x,247.05,12.97,.33)
        for j in range(3):
            window(x+4.24*(j-1),246.86,2.13,3.65,2.39,5,0,'cream',2)
            window(x+4.24*(j-1),247.245,2.13,3.65,2.39,5,pi,'cream',2)
        box('l_silver',-169.5+s*2.42,247.03,1.64,.171,.39,3.25)
        box('l_silver',-169.5+s*2.42,247.812,1.64,.149,1.56,3.24)
        box('glass',-169.5+s*2.42,247.82,1.82,.181,1.39,2.50)
        block(-169.5+s*2.42,247.812,.175,1.56)
    box('white',-169.5,247.05,3.683,5.19,.34,1.06)
    window(-169.5,246.867,3.724,4.93,.731,8,0,'frame',0)
    for px in (-185.09,-153.91):
        box('tile',px,258.01,2.09,.17,22.17,4.18)
        block(px,258.01,.17,22.17)
    for x in (-182.41,-156.59):
        box('l_plate',x,253.24,3.33,1.81,.121,.56)
        box('l_silver',x,253.24,3.86,.045,.045,.53)
        sign('white','就餐区',x,253.163,3.33,1.53,.338)


def canteen():
    group('10 食堂 · 蓝砖门廊')
    cx = -169.5
    box('l_floor',cx,244.88,-.035,53.45,4.37,.189)
    # Storage and kitchen wings surround the furnished front hall.
    for px,py,w,d in ((cx,275.67,47.15,12.99),(-189.09,258.06,8.02,22.15),
                      (-149.91,258.06,8.02,22.15)):
        box('tile',px,py,2.143,w,d,4.272)
        block(px,py,w,d)
    for x in (-189.09,-149.91):
        window(x,246.94,2.17,6.36,2.63,8,0,'cream',2)
    for i in range(10):
        window(cx+4.62*(i-4.5),282.19,2.13,3.57,1.86,5,pi)
    for s in (-1,1):
        canteen_steps(cx+s*25.13)
        for i in range(6):
            window(cx+s*23.601,256.16+i*4.24,2.2,3.1,1.68,4,s*pi/2)
    for i in range(11):
        px = cx+(i-5)*5.212
        if i!=5:
            box('white',px,243.29,2.116,.602,.602,4.23)
            box('plinth',px,243.29,.32,.64,.64,.64)
            block(px,243.29,.6,.6)
    # Deep green glazed entrance shelter with ribbed steel transoms.
    for x in (-191.9,-177.56):
        for y in (240.19,245.99):
            cyl('l_cool',x,y,1.86,.229,3.72,12)
            cyl('plinth',x,y,.345,.31,.69,12)
            block(x,y,.46,.46)
    box('l_canopy',-184.72,243.11,3.91,16.67,8.00,.164)
    for j in range(12):
        box('l_silver',-192.85+j*1.48,243.11,3.77,.121,8.13,.29)
    for i in (-1,1):
        box('l_silver',-184.72,243.11+i*3.95,3.82,16.72,.191,.316)
    for x in (-174.72,-164.28):
        box('white',x,241.44,.103,.29,3.86,.206)
        block(x,241.44,.24,3.86)
        for j in range(7):
            cyl('l_silver',x,239.61+.61*j,.531,.037,.909,6)
        box('l_silver',x,241.44,.952,.076,3.73,.082)
    group('10 食堂 · 二层排窗')
    box('body',cx,262.5,6.514,53,39,4.63)
    for z,h,m in ((4.17,.55,'white'),(4.94,1.10,'tile'),(8.792,.51,'white'),(9.11,.19,'frame')):
        box(m,cx,262.5,z,53.59,39.52,h)
    for px in (-195.57,-190.36,-185.14,-179.93,-174.72,-169.5,-164.28,-159.07,-153.86,-148.64,-143.43):
        for py in (242.86,282.14):
            box('white',px,py,6.56,.54,.44,4.41)
    for j in range(10):
        x=cx+5.21*(j-4.5)
        for face in (-1,1):
            window(x,262.5+19.56*face,6.979,4.62,2.595,6,0 if face<0 else pi,'cream',2)
    for side in (-1,1):
        for i in range(7):
            window(cx+26.57*side,245.77+5.57*i,6.979,4.91,2.595,7,side*pi/2,'cream',2)
            box('white',cx+26.63*side,248.55+5.57*i,6.59,.44,.49,4.42)
    # A small LED board and the simple central entrance sign.
    box('ink',-158.98,242.49,4.23,7.93,.298,2.34)
    sign('flag','文明用餐',-158.98,242.311,4.62,5.3,.572)
    sign('yellow','爱惜粮食',-158.98,242.311,3.803,5.3,.572)
    box('l_plate',cx,242.612,4.78,6.23,.117,.871)
    sign('white','学生食堂',cx,242.531,4.78,4.08,.649)
    # Low parapet with a raised daylight monitor and ventilator heads.
    box('l_terrace',cx,262.5,9.208,52.68,38.66,.051)
    box('white',cx,254.4,9.649,36.2,10.88,.89)
    box('l_canopy',cx,254.4,10.14,36.52,11.17,.137)
    for j in range(18):
        box('l_silver',cx+(j-8.5)*2.1,254.4,10.258,.095,11.27,.131)
    for j in range(6):
        px=cx+7.44*(j-2.5)
        box('l_silver',px,276.79,9.75,2.32,2.03,1.19)
        cyl('shade',px,276.79,10.384,.726,.115,12)
        cyl('l_silver',px,276.79,10.47,.184,.141,8)
    group('10 食堂 · 后勤附楼')
    box('tile',-203.76,275.88,4.067,16.28,21.86,8.134)
    block(-203.76,275.88,16.28,21.86)
    for z in (.22,4.06,8.084):
        box('white',-203.76,275.88,z,16.62,22.19,.369)
    for z in (2.21,6.29):
        for i in range(3):
            for s in (-1,1):
                if z<3 and i==1 and s<0:
                    continue
                window(-208.84+i*5.08,275.88+s*10.96,z,3.64,1.82,5,pi if s>0 else 0)
        for i in range(4):
            window(-211.96,268.02+5.24*i,z,3.75,1.82,5,-pi/2)
    entrance(-203.76,264.94,-1,'食堂',3.05)
    box('l_terrace',-203.76,275.88,8.295,16.17,21.79,.079)
    dining_room()


def teachers():
    group('09 教师公寓')
    # The tree canopy hides the teacher apartments. Their footprints follow
    # the plan. The window bays and height are approximate.
    for x,y,w,d,bays in ((-185,313.50,60,16.39,13),(-234.5,298.5,31,18.61,7)):
        box('body',x,y,5.33,w,d,10.66)
        box('plinth',x,y,.264,w+.19,d+.19,.531)
        block(x,y,w,d)
        step=w/bays
        for i in range(3):
            z=3.48*i
            box('white',x,y,z+3.44,w+.42,d+.42,.251)
            for j in range(bays):
                xx = x+step*(j-(bays-1)/2)
                for side in (-1,1):
                    if i==0 and j==bays//2 and side==-1:
                        continue
                    yy=y+side*(d/2+.028)
                    window(xx,yy,z+1.987,2.62 if j!=bays//2 else 1.47,1.78,3,
                           pi if side>0 else 0,'frame')
                    if j%3==1 and j!=bays//2:
                        box('white',xx,yy+side*.51,z+.15,3.53,1.11,.201)
                        box('l_cool',xx,yy+side*1.04,z+.64,3.46,.149,.891)
                        box('l_silver',xx,yy+side*1.04,z+1.13,3.5,.123,.107)
                        for s in (-1,1):
                            box('white',xx+s*1.667,yy+side*.539,z+.635,.13,1.07,.91)
            for side in (-1,1):
                for j in (-1,1):
                    window(x+side*(w*.5+.05),y+4.126*j,z+1.987,1.59,1.78,2,side*pi/2,'frame')
        box('white',x,y,10.724,w+.77,d+.73,.28)
        roof('roof',x,y,10.876,w+.94,d+.9,1.938)
        entrance(x,y-d/2,-1,'教师公寓',2.94)


def build():
    for key,color in {
        'cool':'#96b8c5','plaster':'#e2e8e7','reveal':'#778991','open':'#a28668',
        'brick':'#f0d7aa','ac':'#e0e2e1','coping':'#c7d9e2','terrace':'#839097',
        'roofseam':'#2f7ab1','shadow':'#253746','plate':'#326c91','step':'#aaadae',
        'floor':'#c6c4b5','table':'#dde6df','seat':'#2e8492','canopy':'#679497',
        'silver':'#afbcbc','collector':'#20364e'
    }.items():
        mat('l_'+key,color,.73 if key not in ('silver','collector','canopy') else .32,
            .38 if key in ('silver','collector') else 0)
    import residence
    residence.build()
    canteen()
    teachers()
