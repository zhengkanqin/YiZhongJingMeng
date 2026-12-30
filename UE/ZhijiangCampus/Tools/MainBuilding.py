"""Open the two stairs and five upper levels inside the existing tower silhouette.
Keeps the stone-clad piers, fascia, sign and rooftop dome in the artist's axes.
The conference room is documented on floor three. The other allocations are illustrative.
"""
from math import pi, cos, sin
import random
from CampusRevision import (K, A, T, DECK, MAIN_WID, MAIN_H, STAIR_W, box, beam, cyl, ball, group, mesh,
    colors, transform, moveparts, merge, wall_with_openings, glass_light)

colors.update({
    'bluebrick':('tile','587687'), 'towerbelt':('grain','3d475e'),
    'ashwood':('wood','90603f'),'mahogany':('wood','583025'),'varnish':('Enamel','6b3d32'),
    'lacquer':('Enamel','50332c'),'leather':('Paint','303136'),'suede':('grain','181c20'),
    'office':('Paint','d7d5c7'),'equipment':('Paint','c8d6cc'),'rim':('Metal','55716e'),
    'meter':('Paint','37413f'),'monitor':('Enamel','1c2e36'),'softgrey':('grain','d8dfdc'),
    'screenblue':('Enamel','305e6a'),'notice':('Lamps','fa872c'),'atlas':('Paint','335b77'),
    'skyblue':('Paint','36729b'),'ocean':('Enamel','2a4e6a'),'ochre':('Paint','c8a069'),
    'silver':('Metal','e4e6eb'),'copper':('Metal','ad8058'),'greenfelt':('grain','3c635c'),
})
C=15.41
FL=4.1
DEPTH=13.51
ENTRY=186.90
DESK=193.84

def lit(x,y,h,w=1.24,d=.36):
    box('rail',x,y,h+3.737,w+.091,d+.095,.082)
    box('sun',x,y,h+3.689,w,d,.025)
    for i in (-1,1):
        box('chalkmetal',x+i*w*.43,y,h+3.822,.027,.051,.105)

def sign(txt,x,y,z,w=1.74):
    box('t_sign',x,y,z,w,.071,.37)
    box('bronze',x,y-.043,z-.141,w-.095,.015,.012)
    K.sign('t_ivory',txt,x,y-.045,z,w-.16,.222)

def through_door(x,y,z,w=1.91):
    for s in (-1,1):
        u=x+s*w*.5
        box('mahogany',u,y,z+1.319,.09,.319,2.638)
        box('ashwood',u-s*.082,y+.431,z+1.159,.067,.927,2.311)
        box('bronze',u-s*.131,y+.484,z+1.641,.044,.51,.774)
        box('bronze',u-s*.158,y+.824,z+1.061,.061,.037,.26)
        box('mahogany',u-s*.132,y+.441,z+.536,.039,.631,.821)
        box('screened',u-s*.142,y+.484,z+1.641,.042,.474,.732)
    box('mahogany',x,y,z+2.32,w,.261,.081)
    box('mahogany',x,y,z+2.688,w+.19,.326,.102)
    box('c_clear',x,y,z+2.489,w,.027,.325)
    box('mahogany',x,y,z+2.492,.076,.143,.296)
    box('bronze',x,y,z+.009,w-.072,.191,.018)

def main_elevation():
    group('CoreMasonry')
    # Facing the square and the lake, the two canopies have different signage.
    for s in (-1,1):
        for z in [4.1,8.2,20.5,24.6]:
            box('white',0,191+s*11.05,DECK+z-.192,22,3.55,.38)
            if z==20.5 or z==8.2:
                for j in range(-10,11):cyl('steel',j,191+s*12.62,DECK+z+.551,.026,1.102,6)
                for h in (.42,1.11):box('steel',0,191+s*12.62,DECK+z+h,21.84,.06,.06)
        for x in [-7.04,-2.52,2.52,7.04]:
            for z in [0,4.1]:
                box('towerbelt',x,191+s*12,DECK+z+2,1.04,1.11,4.)
                box('white',x,191+s*12,DECK+z+3.44,1.14,1.2,.88)
                box('plinth',x,191+s*12,DECK+z+.33,1.13,1.19,.71)
        box('white',0,191+s*12,DECK+8.14,22,1.89,.88)
        for x in [-8,-4,0,4,8]:box('band',x,191+s*13,DECK+8.16,.28,.22,.28)
        for x in [-2.31,2.31]:
            box('steel',x,191+s*9.54,DECK+1.9,1.38,.16,3.8)
            box('glass',x,191+s*9.54,DECK+1.99,1.22,.24,3.14)
            box('steel',x*.79,191+s*9.71,DECK+1.38,.043,.16,.91)
        box('white',0,191+s*9.54,DECK+3.648,5.952,.28,.453)
        box('shade',s*7.97,178.69,12.83+DECK-.12,.13,.11,8.19)
        for f in range(1,6):
            h=DECK+FL*f
            y=191+s*9.534
            if f==1 and s==-1:
                # A recessed balcony under the nameplate faces the flagpole. The photo
                # shows a metal top rail over a tiled parapet, plus two side doors.
                for a in (-1,1):
                    for b in (-1,1):
                        u=a*6.927+b*1.688
                        glass_light(u,y,h+2.204,3.261,1.944,4,0,'c_frame',1)
                    wall_with_openings('bluebrick','y',y,h,h+3.848,[(a*6.927+b*1.688,3.251,h+1.237,1.935) for b in (-1,1)],a*6.927-3.64,a*6.927+3.64,.22)
                    wall_with_openings('towerbelt','y',y,h,h+3.848,[(a*1.61,1.572,h,2.748)],a*1.527-1.661,a*1.527+1.661,.251)
                    for d in (-1,1):box('mahogany',a*1.61+d*.787,y,h+1.393,.107,.339,2.765)
                    box('mahogany',a*1.61,y,h+2.708,1.602,.342,.118)
                    box('mahogany',a*2.318,y+.616,h+1.34,.073,1.388,2.683)
                    box('monitor',a*2.251,y+.614,h+1.879,.069,1.105,.881)
                    box('bronze',a*2.214,y+1.181,h+1.137,.041,.047,.24)
                    box('white',a*3.182,y,h+1.918,.39,.358,3.904)
                    box('white',a*10.734,y,h+1.923,.399,.356,3.871)
                box('body',0,178.369,h+.403,21.747,.176,.818)
                box('white',0,178.362,h+.847,21.754,.227,.099)
                box('rail',0,178.362,h+1.123,21.772,.058,.068)
                for j in range(-13,14):cyl('rail',j*.827,178.362,h+.992,.017,.226,7)
                continue
            box('body',0,y,h+.678,21.795,.223,1.362)
            box('white',0,y,h+3.604,21.815,.248,.503)
            for x,w in [(-6.9,7.21),(0,5.33),(6.9,7.21)]:
                # The lower two tiers behind the front electronic board have interior lining.
                if (s<0 and f in (2,3)) or (s>0 and f==2 and not x):
                    A.window(x,y+s*.123,h+2.36,w,1.996,round(w/.63),pi if s==1 else 0,'frame',2)
                    box('ecru',x,y,h+2.35,w+.21,.216,2.039)
                else:glass_light(x,y,h+2.36,w+.05,2.009,round(w/.63),pi if s==1 else 0,'frame',2)
            for u in [-3,3,-10.712,10.712]:
                box('white',u,y+.073*s,h+1.96,.641 if abs(u)<4 else .394,.407,4.12)
    for f in range(1,7):
        h=DECK+FL*f
        box('white',0,191,h-.142,21.86,19.12,.284)
        if f<6:box('c_terra',0,191,h+.008,21.761,18.829,.022)
    box('white',0,191,DECK+24.737,21.8,22,.359)

def stair_towers():
    # The lower four levels span the full building. The top two remain under the original crown.
    group('MainStairs')
    for s in (-1,1):
        c=C*s
        for f in range(6):
            h=DECK+f*FL
            for i in (-1,1):
                y=191+i*12.447
                for a in (-1,1):
                    u=c+a*1.52
                    glass_light(u,y+i*.038,h+2.451,1.17,1.681,2,pi if i==1 else 0,'c_frame')
                    box('monitor',u,y+i*.013,h+3.057,1.128,.031,.409)
                wall_with_openings('bluebrick','y',y,h,h+4.09,
                    [(c+t*1.52,1.172,h+1.612,1.686) for t in (-1,1)],c-3.195,c+3.195,.209)
                for a in (-1,1):box('white',c+a*3.877,y,h+2.027,1.357,.192,4.096)
                box('towerbelt',c,y+i*.118,h+.277,9.19,.111,.558)
                box('white',c,y+i*.161,h+.617,9.22,.141,.106)
            if f%2==0:
                box('white',c,203.65,h+1.081,.92,.45,.68)
                beam('shade',(c,203.84,h+1.08),(c,203.9,h+1.08),.265,12)
            # Lobby on the square side, switchback flights against the rear wall.
            box('white',c,183.486,h-.133,9.12,9.983,.266)
            box('c_terra',c,183.513,h+.005,8.888,9.911,.019)
            if not f:box('white',c,195.947,h-.143,9.114,15.082,.286)
            if f<5:
                group('TowerFlight')
                T.stairs(1.55,0,STAIR_W,0,f)
                moveparts('TowerFlight',(0,0,0),(c-STAIR_W/2,193.16,h),fx=MAIN_WID,fz=MAIN_H,angle=-pi/2)
                merge('TowerFlight','MainStairs')
                box('white',c,201.568,h+1.947,6.023,3.652,.209)
                lit(c,201.374,h+2.05)
                for t in (-1,1):
                    # The side rails stop just short of the half-landing.
                    edge=c+t*2.642
                    for k in range(6):
                        y=188.517+k*1.364
                        z=h+(k*.408 if t==-1 else 4.10-k*.408)
                        cyl('rail',edge,y,z+.532,.022,1.113,8)
                    beam('rail',(edge,188.483,h+(1.087 if t==-1 else 5.187)),
                         (edge,195.397,h+3.137),.038,8)
            else:
                # End the guard at the central stringer, preserving the full width of the return flight.
                box('rail',c-1.382,188.426,h+.993,2.85,.062,.055)
                for k in range(-8,1):cyl('rail',c+k*.345,188.426,h+.495,.021,1.,8)
            # Narrow service cores protect the sides of the flights.
            for t in (-1,1):
                u=c+t*3.636
                box('ecru',u,195.939,h+2.04,1.622,14.922,4.092)
                box('tile',u,188.485,h+.626,1.638,.093,1.249)
                box('band',u,188.439,h+1.269,1.654,.051,.046)
            sign(str(f+1)+' F',c+3.602,188.364,h+2.243,1.089)
            lit(c,185.39,h,1.84,.48)
            lit(c,181.017,h)
            outer=[(185.185,2.448,h,2.875)] if f<4 else [(183.0,2.402,h+1.535,1.87)]
            if f>=4:glass_light(c+s*4.558,183.0,h+2.47,2.41,1.876,3,s*pi*.5,'frame')
            inner=[(185.185,2.448,h,2.875)]
            for side,openings in ((1,outer),(-1,inner)):
                x=c+s*side*4.483
                wall_with_openings('white','x',x,h,h+FL,openings,178.448,203.535,.172)
                if side<0:
                    for y in (180.,201.997):box('white',x-.119*s,y,h+2.017,.228,2.971,4.134)
                elif f>=4:
                    for j in range(1,4):A.window(x+.081*s,183+j*5.3,h+2.47,2.4,1.844,3,s*pi*.5,'frame')
                if side<0 or f<4:
                    for a in (-1,1):box('tile',x,185.185+a*1.222,h+1.443,.227,.121,2.884)
                    box('tile',x,185.185,h+2.814,.231,2.522,.145)
            # Simple benches sit below the two slot windows.
            for u in (-1,1):
                x=c+u*1.515
                for j in range(5):box('teak',x,179.348+.107*j,h+.455,2.065,.088,.051)
                for t in (-1,1):box('iron',x+.862*t,179.557,h+.234,.056,.486,.434)
                for k in (0,1):box('teak',x,179.358,h+.651+.151*k,2.066,.088,.118)
        box('white',c,191,DECK+24.754,9.272,25.114,.752)
        box('white',c,191,DECK+25.192,9.297,25.139,.546)
        box('marble',c,191,DECK+25.504,9.393,25.291,.236)
        box('slate',c,191,DECK+25.618,8.665,24.568,.041)

# A row in each direction, counted from the ground floor.
USES=[('阅览室','阅览室'),('自习室','物理实验室'),('图书室','会议室'),('物理实验室','自习室'),
      ('图书室','电子阅览室'),('电子阅览室','天文角')]

def upper_rooms(tables,stacks):
    main_elevation()
    stair_towers()
    group('CoreRooms')
    for f in range(1,6):
        h=DECK+f*FL
        for x in (-8.28,-2.857,2.857,8.28):lit(x,183.882,h,1.54)
        box('ecru',0,193.658,h+1.947,.219,13.548,3.894)
        wall_with_openings('ecru','y',ENTRY,h,h+3.916,[(s*5.428,1.922,h,2.714) for s in (-1,1)],-10.89,10.89)
        for j in (-1,1):
            c=5.428*j
            use=USES[f][int(j>0)]
            through_door(c,ENTRY,h)
            sign(use,c,ENTRY-.167,h+3.168)
            box('whitecoat',c,DESK,h+3.786,10.6,.236,.255)
            for x in (c-2.642,c+2.642):
                for y in (189.366,193.556,197.827):
                    lit(x,y,h,1.517,.388)
                box('t_plinth',x,186.761,h+.097,3.284,.073,.195)
                box('c_panel',x,186.766,h+.678,3.284,.051,1.024)
                box('band',x,186.727,h+1.203,3.304,.046,.048)
            x=c-2.694
            # A glass-fronted notice board with a plain paper margin, no personal information.
            box('bronze',x,186.712,h+2.169,2.23,.12,1.325)
            box('greenfelt',x,186.644,h+2.169,2.152,.032,1.258)
            K.sign('pages','人本   和谐   至善   日新',x,186.621,h+2.421,1.935,.151)
            for k in range(4):
                u=x-.716+.48*k
                box('pages',u,186.621,h+1.999,.371,.019,.514)
                for b in range(7):box('library',u,186.608,h+2.189-b*.05,.247 if b else .143,.013,.006)
            if use=='图书室':
                # Full stacks set perpendicular to the window line. Keep a clear centre aisle.
                for dx in (-3.697,-1.581,1.581,3.697):
                    for k in range(4):
                        stacks.append(transform(c+dx,189.066+k*1.963,h+.02,90))
                for dx in (-2.647,2.647):tables.append(transform(c+dx,198.133,h+.02))
            if use=='自习室':
                for dx in (-2.704,2.704):
                    for k in range(4):tables.append(transform(c+dx,189.27+2.819*k,h+.021))
                for u in (-3.121,3.121):
                    for k in (-1,1):stacks.append(transform(c+u+k*.984,187.488,h+.021))
                box('chalkmetal',c-5.231,DESK,h+2.,.127,5.158,1.764)
                box('library',c-5.157,DESK,h+2.,.031,5.075,1.698)
                box('rail',c-5.136,DESK,h+1.129,.184,5.255,.055)
                K.sign('pages','静   思',c-5.129,DESK,h+2.,1.485,.318,pi/2)
    # Recessed transom panels over the corridor pinboards.
    for j in (-1,1):
        for f in range(1,6):
            h=DECK+f*FL
            for t in (-1,1):
                x=j*5.428+t*2.76
                box('oak',x,186.766,h+3.118,3.021,.13,.722)
                box('screened',x,186.678,h+3.118,2.972,.058,.649)
                for k in (-1,0,1):box('ecru',x+.791*k,186.628,h+3.117,.056,.041,.656)
    group('Desktops')
    study_desk()
    group('PhysicsBench')
    instrument_table()
    pcs=[];power=[]
    for f in range(1,6):
        for j in (-1,1):
            c=5.428*j
            use=USES[f][int(j>0)]
            if use not in ('电子阅览室','物理实验室'):continue
            places=pcs if use=='电子阅览室' else power
            for k in range(4):
                for side in (-1,1):
                    for col in (0,1):
                        places.append(transform(c+j*(3.558-k*2.012),194.82+side*(1.636+col*2.253),DECK+FL*f+.021,-90*j))
            group('CoreRooms')
            u=c-j*5.174
            h=DECK+FL*f
            box('chalkmetal',u,194.82,h+2.117,.144,6.804,1.989)
            box('laboratory' if use=='物理实验室' else 'office',u+j*.089,194.82,h+2.117,.044,6.726,1.919)
            box('rail',u+j*.167,194.82,h+1.179,.26,6.922,.057)
            box('paintwhite',u+j*1.076,194.82,h+.549,.723,2.697,1.085)
            box('counter',u+j*1.076,194.82,h+1.118,.883,2.86,.071)
            for side in (-1,1):
                box('oak',c+.824*side,200.158,h+.471,1.599,.414,.911)
                v=194.82+side*4.433
                box('peach',u+j*.076,v,h+1.174,.085,1.39,2.31)
                box('bronze',u+j*.142,v+.536,h+1.115,.122,.306,.046)
    meeting()
    astronomy()
    return pcs,power

def study_desk():
    box('office',0,0,.761,2.223,.861,.063)
    box('bookgreen',0,0,.725,2.218,.853,.043)
    box('softgrey',0,.36,.484,2.156,.042,.488)
    for i in (-1,0,1):
        box('office',i*1.083,0,.38,.052,.768,.748)
        box('iron',i*1.083,0,.044,.086,.783,.069)
    for s in (-1,1):
        u=s*.53
        # Small LCD screen with plinth, cable channel, keyboard, mouse and tower.
        box('iron',u,.126,.817,.348,.215,.043)
        box('stool',u,.214,.923,.115,.094,.252)
        box('stool',u,.128,1.144,.688,.095,.417)
        box('monitor',u,.075,1.144,.637,.015,.359)
        box('bookgreen',u+.266,.06,.953,.011,.01,.009)
        box('stool',u-.043,-.218,.815,.467,.185,.033)
        for j in range(5):box('iron',u-.043,-.285+j*.035,.838,.436,.023,.013)
        box('stool',u+.321,-.19,.796,.19,.217,.012)
        ball('suede',u+.319,-.182,.833,.041,.066,.035,9)
        box('stool',u+.372,.071,.331,.226,.453,.478)
        box('iron',u+.369,-.172,.452,.173,.042,.031)
        box('library',u,-.849,.471,.484,.46,.066)
        box('library',u,-1.023,.738,.483,.084,.274)
        for j in (-1,1):
            box('rail',u+j*.19,-.84,.256,.041,.385,.442)
            cyl('rail',u+j*.19,-1.015,.592,.019,.392,9)

def instrument_table():
    # Blank scales reproduce the visual rhythm of the archived physics benches.
    box('whitecoat',0,0,.794,2.188,.819,.067)
    box('paintwhite',0,.231,.482,2.161,.08,.57)
    for i in (-1,1):
        box('paintwhite',i*1.032,0,.407,.11,.749,.791)
        box('rail',i*1.032,0,.064,.133,.794,.085)
    box('ceramic',0,.267,1.033,2.148,.294,.42)
    box('equipment',0,.114,1.019,2.091,.043,.369)
    for i in (-1,1):
        u=i*.524
        for j in range(3):
            x=u-.317+j*.295
            box('meter',x,.083,1.108,.191,.035,.113)
            box('ceramic',x,.06,1.109,.163,.019,.092)
            box('iron',x,.047,1.103,.007,.006,.069)
            for k in (-1,1):beam('iron',(x+k*.047,.083,.941),(x+k*.047,.026,.941),.024,8)
        box('office',u,-.826,.495,.437,.416,.077)
        for j in (-1,1):box('rail',u+j*.179,-.829,.254,.039,.352,.467)
        box('iron',u,-.118,.848,.71,.164,.029)
        box('copper',u,-.118,.881,.694,.021,.021)

def meeting():
    group('Meeting')
    # The old and new photos agree on the long glossy table, paired gold strips,
    # cream panels, dark wooden flanks, coffered ceiling, and the window on the right.
    h=DECK+FL*2
    c=195.598
    box('lacquer',5.496,c,h+.876,6.551,2.974,.144)
    box('ashwood',5.496,c,h+.707,6.383,2.763,.213)
    box('varnish',5.496,c,h+.954,6.395,1.348,.021)
    for t in (-1,1):
        box('bronze',5.496,c+.692*t,h+.96,6.422,.012,.015)
        box('mahogany',5.494+t*2.112,c,h+.414,.44,2.371,.802)
        box('mahogany',5.494,c+.911*t,h+.471,5.633,.09,.534)
        for k in range(7):
            x=2.755+k*.915
            y=c+t*1.887
            box('suede',x,y,h+.492,.612,.587,.119)
            box('leather',x,y+t*.231,h+.814,.617,.152,.659)
            ball('leather',x,y+t*.223,h+1.129,.313,.086,.157,12)
            box('suede',x,y+t*.166,h+.854,.536,.091,.434)
            cyl('iron',x,y,h+.266,.067,.437,9)
            for p,q in K.circle(5):
                beam('iron',(x,y,h+.166),(x+p*.317,y+q*.317,h+.064),.021,7)
                ball('suede',x+p*.317,y+q*.317,h+.055,.046,.046,.048,7)
            for s in (-1,1):
                box('mahogany',x+s*.306,y,h+.718,.057,.55,.053)
                cyl('mahogany',x+s*.306,y-.175*t,h+.611,.027,.223,7)
            if k%3!=0:
                box('greenfelt',x,c+1.161*t,h+.966,.385,.465,.021,t*.057)
                box('pages',x,c+1.142*t,h+.993,.328,.386,.032,t*.057)
            if k%2:
                cyl('ceramic',x+.317,c+.934*t,h+1.028,.041,.163,13,.054)
                cyl('ecru',x+.317,c+.934*t,h+1.112,.056,.018,14)
    box('ecru',.219,c,h+1.928,.177,7.702,3.801)
    box('mahogany',.206,188.876,h+1.928,.142,3.354,3.801)
    for t in (-1,1):
        y=c+t*3.907
        box('mahogany',.248,y,h+1.934,.202,1.733,3.783)
        for z in (.912,1.011,2.26,2.34):box('bronze',.363,y,h+z,.026,1.737,.021)
    for j in range(5):box('bronze',.319,c,h+.401+.59*j,.03,6.11,.02)
    box('stool',.405,c,h+1.827,.138,2.446,1.419)
    box('monitor',.483,c,h+1.836,.027,2.37,1.359)
    box('silver',.361,c,h+3.167,.11,5.959,.657)
    box('suede',.427,c,h+3.167,.044,5.87,.564)
    K.sign('notice','人 本     和 谐     至 善     日 新',.461,c,h+3.164,5.224,.256,pi/2)
    # Coffee cabinet, air conditioner and gathered curtains.
    box('mahogany',2.513,187.491,h+.53,3.64,.561,1.041)
    box('ashwood',2.513,187.491,h+1.063,3.784,.603,.093)
    box('office',.821,199.68,h+1.238,.524,.578,2.431)
    for i in range(10):box('blackedge',1.093,199.68,h+2.07+.031*i,.037,.427,.021)
    for x in (1.,3.15,6.544,10.097):
        for i in range(11):
            box('t_cream',x+.061*i-.311,200.142+.057*sin(i*2.11),h+1.972,.136,.103,3.471,.735*cos(i*2.174))
    for y in [188.317,191.443,194.613,197.842,199.65]:
        box('whitecoat',5.42,y,h+3.709,10.516,.203,.264)
        for x in (1.934,5.315,8.775):
            box('sun',x,y+.36,h+3.783,.432,.424,.033)
            box('rail',x,y+.36,h+3.813,.484,.473,.043)
    for x in (1.144,3.511,7.567,9.834):box('whitecoat',x,193.806,h+3.71,.201,13.06,.257)

def astronomy():
    # A small educational display, informed by the visible dome. No entry onto the roof.
    group('SkyRoom')
    h=DECK+5*FL
    x,y=5.67,194.064
    for r,z,m in [(2.258,.052,'teak'),(2.164,.106,'bronze'),(2.132,.133,'ocean')]:
        cyl(m,x,y,h+z,r,.052,54)
    for i in range(18):
        a=pi*i/9
        beam('bronze',(x+2.048*cos(a),y+2.048*sin(a),h+.162),
             (x+1.914*cos(a),y+1.914*sin(a),h+.162),.011,6)
    for p,q in K.circle(3):
        beam('silver',(x+1.18*p,y+1.18*q,h+.191),(x+.173*p,y+.173*q,h+1.549),.053,10,.114)
        ball('iron',x+1.18*p,y+1.18*q,h+.213,.128,.128,.057,10)
        beam('rail',(x+.773*p,y+.773*q,h+.644),(x,y,h+.644),.026,7)
    cyl('stool',x,y,h+.642,.316,.076,18)
    cyl('iron',x,y,h+1.532,.265,.289,16)
    beam('rail',(x,y-.369,h+1.905),(x,y+.369,h+1.905),.127,16)
    for t in (-1,1):
        box('atlas',x,y+t*.272,h+1.818,.218,.108,.618)
        cyl('silver',x,y+t*.277,h+1.555,.087,.129,12)
    def pt(k):return (x+.865*k,y,h+1.906+.492*k)
    for a,b,m,w in [(-.812,1.08,'whitecoat',.216),(.848,1.162,'atlas',.232),(1.153,1.204,'iron',.22),
                    (1.201,1.211,'ocean',.199),(-.821,-.744,'iron',.226),(-1.075,-.808,'iron',.107),
                    (-1.121,-1.076,'rail',.095),(-1.204,-1.119,'blackedge',.073),(-.32,-.27,'atlas',.222),
                    (.351,.414,'atlas',.222)]:
        beam(m,pt(a),pt(b),w,20)
    ball('iron',x-.021,y-.434,h+1.901,.109,.109,.109,10)
    r=random.Random(1996)
    # A graphic display of the eight planets, with simple scaled spheres.
    box('copper',.237,193.708,h+2.043,.124,9.968,3.271)
    box('ocean',.306,193.708,h+2.043,.034,9.881,3.186)
    K.sign('pages','太 阳 系',.329,193.708,h+3.093,2.328,.325,pi/2)
    for j in range(148):
        u=r.uniform(189.021,198.4);z=r.uniform(.692,3.441)
        if abs(u-193.7)<1.3 and abs(z-3.093)<.32:continue
        ball('pages',.339,u,h+z,.013,.014,.014,5)
    for j,(name,rad,m) in enumerate(zip('水金地火木土天海',[.084,.14,.153,.106,.393,.332,.245,.218],
            ['iron','ochre','skyblue','peach','oak','t_cream','bookblue','atlas'])):
        u=189.65+j*1.174
        ball(m,.404,u,h+2.046,rad,rad,rad,16)
        if j==5:
            def ring(i):return (.444+.38*cos(i*pi/12),u+.536*sin(i*pi/12),h+2.046+.171*cos(i*pi/12))
            for i in range(24):beam('bronze',ring(i),ring(i+1),.021,7)
        K.sign('pages',name+('球' if j==2 else '王星' if j>=6 else '星'),.341,u,h+1.127,.665,.167,pi/2)
    for i in range(4):
        u=190.019+2.51*i
        box('teak',10.151,u,h+.717,.811,2.422,1.394)
        box('office',10.143,u,h+1.429,.92,2.481,.055)
        ball('ocean',10.127,u,h+1.974,.317,.317,.317,16)
        box('rail',10.128,u,h+1.544,.214,.37,.173)
        cyl('copper',10.127,u,h+1.629,.057,.116,11)
