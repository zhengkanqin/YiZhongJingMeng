"""Cosmetic hardware, separate actions and etched markings for the four fictional view models."""
from PropSurface import sweep,cord
from math import cos,sin,pi
import numpy as np

def receiver(g,compact):
    # Tang follows the web of the gloved hand; keep the slide clear.
    sweep(g,[(-5.343,0,-1.727,1.036,.18),(-4.19,0,-1.719,1.593,.519),
             (-3.386,0,-2.015,1.741,.897),(-1.77,0,-2.443,1.817,1.11)],
          '19212b' if compact else '42362d','Grip',20,3,exponent=.691)
    n=12.88 if compact else 16.4
    g.tube((n-.973,0,.515),(n+1.01,0,.515),.853,g.ash,'Parker',32,cap=False)
    g.ring((n+.978,0,.515),.689,.117,g.tin)
    g.tube((n+.579,0,.515),(n+.652,0,.515),.612,'090909','Oxide',24)
    g.tube((n-.851,0,-1.201),(n+.037,0,-1.201),.439,g.iron,'Parker',24)
    g.ring((n+.033,0,-1.201),.306,.049,g.ti)
    guard(g,0)
    if compact:
        g.tube((n+.96,0,.515),(n+2.14,0,.515),.977,g.ash,'Parker',24,cap=False)
        g.ring((n+2.16,0,.515),1.005,.119,g.tin,'Parker',n=28)
        for side in (-1,1):
            g.box((n+1.54,side*.83,.515),(.53,.12,.24),'c58a4e','Print',.018,g.angle(0,8))
    else:
        g.tube((n+.88,0,.515),(n+2.84,0,.515),1.08,'4b5357','Parker',28,cap=False)
        for j in range(4):
            g.ring((n+1.17+j*.39,0,.515),1.12,.06,g.iron,'Parker',n=28)
        g.ring((n+2.81,0,.515),.946,.134,g.ti,'SilkSteel',n=36)
    for side in (-1,1):
        for j in range(3):
            g.box((-1.23+j*.366,1.828*side,-2.081),(.13,.073,.384),
                  'ad4933' if j==2 else '8a957f','Print',.022,g.angle(0,14))
        g.button(-2.91,side*1.665,-2.11,g.Y*side,.272)
        g.box((-.674,side*1.661,-6.518),(7.98,.221,3.57),
              '222933' if compact else '5a3420','Grip',.099,g.angle(0,78))
        for i in range(12):
            x=-1.564+.142*i
            g.box((x,side*1.806,-9.561+.568*i),(3.01,.053,.169),
                  '101519' if compact else '362011','Grip',.021,g.angle(0,-7))
        g.oval((-.602,side*1.87,-6.31),(.739,.073,.792),'b48651','Parker',24,10)
        g.oval((-.602,side*1.904,-6.31),(.541,.082,.608),g.black,'Oxide')
        for j in range(3):
            g.box((-.86+j*.231,side*2.021,-6.284),(.116,.057,.55),'ba9f66','Print',.024,g.angle(0,13))

def guard(g,z):
    g.box((5.99,0,-3.697+z),(3.377,1.574,.498),'1b2328','Grip',.143,g.angle(0,76))
    sweep(g,[(5.99,0,-3.061+z,.82,.596),(5.989,0,-4.173+z,.797,.383),
             (5.458,0,-5.202+z,.741,.311),(4.147,0,-5.367+z,.722,.222),
             (2.315,0,-5.15+z,.696,.269),(1.317,0,-4.87+z,.724,.463)],
             '192023','Grip',12,3,exponent=.64)

def trigger(g,long):
    g.start("LongTrigger" if long else "ShortTrigger")
    z=-1.19 if long else 0
    sweep(g,[(3.637,0,-2.066+z,.395,.296),(3.777,0,-3.516+z,.395,.251),
             (3.972,0,-4.033+z,.426,.226),(4.426,0,-4.655+z,.406,.166)],
             '14171a','Parker',12,3)

def slide(g,n,f,w,compact):
    if compact:
        g.box((n-.178,0,.409),(.186,2.173,1.774),'151e23','Parker',.073)
        g.box((n-.289,0,.39),(.101,1.961,1.483),'232d37','Oxide',.042)
        for i in range(4):
            g.box((n-.349,0,-.102+i*.286),(.051,1.67,.086),'090e13','Grip',.016)
    else:
        # A circular aperture moves with the long slide, with bronze witness
        # inserts and an exposed spur against a recessed breech.
        eye=(n+.81,0,2.189)
        g.ring(eye,.823,.191,'151c23','Oxide',n=48,s=12)
        g.ring(g.vec(eye)-g.X*.183,.836,.032,'dfb065','SilkSteel',n=48,s=8)
        g.box((n-.094,0,.12),(.29,1.74,1.86),'13181c','Oxide',.12)
        for side in (-1,1):
            g.box((n+.82,side*.97,1.918),(1.254,.536,.863),g.ash,'Parker',.106,g.rot(g.X,side*14))
            g.tube((n+.18,.99*side,2.076),(n+.126,.99*side,2.076),.083,'f19740','Glow',12)
            g.segment((n-.285,.39*side,-.316),(n-1.28,.39*side,1.05),.281,.518,g.tin,'SilkSteel',.072)
        g.tube((n-1.229,-.51,1.024),(n-1.229,.51,1.024),.397,'5c5146','Parker',24)
        for k in range(6):
            g.box((n-1.62,-.405+.161*k,1.027),(.08,.067,.454),'c6a572','Parker',.012)
    for side in (-1,1):
        g.box((n-.117,side*(w-.27),.133),(.147,.156,1.584),'78817f','Parker',.064)
        g.box((n+.209,side*.798,1.799),(.443,.81,.113),'171b20','Oxide',.044)
        g.button(n-.364,.677*side,1.024,-g.X,.132)
        for i in range(4):
            g.box((n+1.41+i*.512,w*side*.773,1.63),(.16,.324,.178),'171f26','Parker',.025,g.rot(g.X,42*side))
        g.box((f-4.395,side*(w-.078),1.278),(7.21,.211,.151),'848e87' if compact else '433f36','Oxide',.046)
    g.box((3.24,.419,1.864),(3.453,1.189,.067),'293239' if compact else '777978','Parker',.031)
    for u in range(4):
        g.box((1.976+u*.341,.39,1.909),(.129,.706,.041),g.brass if u==0 else g.deep,'Print',.009)
    if compact:
        for j in range(9):
            g.box((6.46+j*.588,0,1.794),(.331,1.451,.09),g.ash,'Parker',.034)
    else:
        g.box((10.27,0,1.78),(8.37,.7,.173),'283137','Oxide',.047)
        g.box((10.27,0,1.87),(8.19,.083,.052),'d7a467','SilkSteel',.015)
    # Warm inserts are recessed against a cooler plate so the top post stays visible.
    g.box((f-1.551,0,2.175),(.038,.256,.325),'f86e31','Glow',.012)

def sight(g,x,h,scope):
    if not scope:
        # The physical ring's dot lies on the lens axis. No second cross glued to the glass.
        for k in range(4):
            a=k*pi/2
            g.tube((x+.219,.349*cos(a),h+.349*sin(a)),(x+.219,.454*cos(a),h+.454*sin(a)),
                   .016,'ff4826','Glow',8,lip=0)
        g.ring((x+.217,0,h),.229,.017,'fc4122','Glow',n=36)
        g.tube((x+.223,0,h),(x+.233,0,h),.047,'ff4027','Glow',16,lip=0)
        for side in (-1,1):
            g.box((x-1.547,2.387*side,h+.233),(.201,.177,3.646),'55616a','Parker',.05,g.rot(g.X,side*4))
            g.box((x-1.383,2.553*side,h+.343),(.221,.51,1.648),'263337','Grip',.038)
            g.button(x-1.691,side*2.434,h+1.468,-g.X,.144)
            g.box((x-1.424,side*1.225,h+2.546),(.238,.69,.108),g.tin,'Parker',.037)
            for j in range(7):
                g.box((x+.824-j*.252,side*2.814,h+1.13),(.095,.075,1.048),'141818','Oxide',.017)
        # Shielded battery housing, knurled brightness knob and a tiny ring of amber paint.
        g.tube((x,2.549,h-.428),(x,3.923,h-.428),.953,g.deep,'Parker',26)
        for i in range(18):
            e=g.rot(g.Y,i*20)@g.X
            g.tube((x,3.212,h-.428)+e*.937,(x,3.822,h-.428)+e*.937,.082,g.iron,'Grip',6)
        g.ring((x,3.994,h-.428),.713,.068,g.brass,'Parker',g.rot(g.Z,90))
    else:
        # Ocular sleeve and stepped baffling. Leave the optical bore entirely open.
        for j in range(3):
            g.ring((x-5.59+j*.369,0,h),2.023,.051,'0d1418','Grip',n=52,s=8)
        for k in range(24):
            a=k*pi/12
            t=(.219 if k%3==0 else .116)
            g.segment((x-6.14,2.224*cos(a),h+2.224*sin(a)),
                      (x-6.14,(2.224+t)*cos(a),h+(2.224+t)*sin(a)),.034,.051,
                      'c08b43' if k%6==0 else '717c7d','Print',.005)
        g.ring((x-3.63,0,h),2.397,.091,'a67741','Parker',n=49,s=9)
        for k in range(9):
            g.ring((x-2.941+.401*k,0,h),2.237,.044,'192125','Grip',n=42,s=5)
        # A proper rubber eyecup and glare hood frame the optic without
        # occluding the lens, so the high-magnification view reads as a scope.
        g.ring((x-6.36,0,h),2.35,.19,'151b20','Grip',n=52,s=7)
        g.ring((x+6.26,0,h),2.46,.12,'b1844e','Parker',n=52,s=8)
        for side in (-1,1):
            g.box((x-4.94,side*2.28,h),(1.02,.11,1.02),'c58b48','Print',.012,g.rot(g.X,side*18))

def long_body(g,marks):
    guard(g,-1.19)
    for s in (-1,1):
        # Hinged action cover frames a separate moving carriage.
        g.box((10.454,2.811*s,.687),(8.984,.088,1.561),'111619','Oxide',.035)
        for z in (-.041,1.43):
            g.box((10.481,s*2.902,z),(8.589,.143,.124),g.iron,'Parker',.036)
        g.box((4.281,2.511*s,-.468),(2.614,.28,1.738),'252b2e','Parker',.103)
        for j in range(6):
            g.box((3.343+j*.36,2.684*s,-.414),(.146,.126,1.292),g.iron,'Grip',.027,g.angle(0,12))
        g.box((14.046,2.492*s,-3.86),(3.583,.47,.532),g.deep,'Parker',.126)
        g.box((14.046,2.72*s,-3.846),(2.476,.095,.083),g.brass,'Print',.023)
        for j in range(5):
            g.box((-.991+j*.581,s*2.294,2.37),(.256,.121,.495),g.deep,'Oxide',.036)
        g.box((-.529,s*2.575,.33),(2.299,.106,.427),g.deep,'Parker',.036)
        g.box((-.813,s*2.653,.335),(1.131,.054,.104),g.brass,'Print',.019)
        g.box((10.181,s*1.724,2.714),(6.13,.403,.22),'565f60','Parker',.051)
        for j in range(14 if marks else 10):
            x=17.878+j*1.61
            g.box((x,s*2.187,2.277),(1.03,.566,.222),'0e161b','Oxide',.047,g.rot(g.X,-s*37))
        for j in range(8):
            g.box((-1.526+j*.465,2.443*s,-2.527),(.177,.179,.548),'1b2022','Grip',.031)
    # Raised latches on the back plate, grooved cheek piece and sight witness markings.
    for j in range(9):
        g.box((-15.89+1.184*j,0,.924),(.717,3.933,.328),'181d1e','Grip',.089)
    for s in (-1,1):
        g.box((-5.51,2.537*s,1.957),(1.919,1.807,.814),'1b2228','Parker',.137)
        for u in range(4):
            g.box((-6.51,(2.034+.331*u)*s,1.92),(.199,.181,.601),'465359','Parker',.054)
    g.box((-6.433,0,1.693),(1.249,2.676,.642),'222829','Parker',.12)
    g.box((-6.977,0,1.79),(.213,1.837,.156),g.brass,'Print',.022)
    for j in [0,13,16,19]:
        g.box((-3.57+j*.962,0,3.229),(.356,1.435,.105),g.tin,'Parker',.032)

def action(g,stock):
    g.start(stock+'Bolt')
    for s in (-1,1):
        g.box((10.211,2.899*s,.674),(6.774,.121,1.211),g.iron,'Parker',.055)
        g.box((9.251,2.968*s,.638),(2.61,.093,.8),g.deep,'Oxide',.038)
        g.tube((8.251,3.032*s,.63),(10.33,3.032*s,.63),.134,g.tin,'Parker',10)
        g.box((6.837,s*3.59,.76),(.713,1.833,.749),g.deep,'Parker',.094)
        for k in range(4):g.box((6.83,(3.397+.257*k)*s,.77),(.853,.11,.864),g.ash,'Grip',.033)

def magazine(g,long,compact):
    # Formed lips and brass feed insert are exposed only while the magazine is out.
    w=3.818 if long else 1.496
    p=np.array((11.817,0,-4.43) if long else (-.028,0,-2.356))
    for side in (-1,1):
        g.box(p+np.array([0,side*(1.46 if long else 1.007),-.085]),(w*1.756,.267,1.031),
              g.tin,'Parker',.074)
        if long:
            for j in range(5):
                g.button(14.3+.448*j,side*1.944,-6.715-j*2.23,side*g.Y,.229,'141d21')
            for j in range(3):
                g.box((14.513+.174*j,side*1.942,-15.892-j*.451),(6.403,.267,.183),g.black,'Grip',.032,g.angle(0,18))
        else:
            for j in range(5):
                g.button(.342-j*.326,side*1.162,-3.053-j*1.598,side*g.Y,.201,'181c22')
            g.box((-1.671,side*1.809,-11.888),(2.447,.094,.321),g.deep,'Grip',.034)
    if not compact:return
    g.start("LongFeed" if long else "ShortFeed")
    g.tube(p-g.X*w*.85,p+g.X*w*.476,.489,g.brass,'Parker',19)
    g.tube(p+g.X*w*.476,p+g.X*w*.86,.426,'8d643e','Parker',19,r2=.083)
    g.tube(p-g.X*w*.877,p-g.X*w*.733,.54,'bdae89','Parker',19)
    g.ring(p-g.X*w*.886,.311,.031,g.ash,'Parker',n=17)
