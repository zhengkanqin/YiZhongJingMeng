"""Desk in centimetres. Local +X is up the page, +Y is right; nib at origin."""
from math import sin,cos,pi
import random
import numpy as np
from PropSurface import cord,sweep,strip
import GloveRig as rig

def handwriting(g):
    # A lacquered rollerball with a stepped steel tip and spring clip.
    g.start('Pen')
    axis=g.norm(g.vec((-.36,.58,.736)))
    def body(l,r,w,c,mat='Parker',end=None):
        g.tube(axis*l,axis*r,w,c,mat,24,r2=end,lip=min(.023,w*.24))
    body(0,.41,.043,'202934','SilkSteel',.098)
    body(.32,1.67,.105,'b4c4cc','SilkSteel',.432)
    body(1.61,1.84,.45,'bf8846')
    body(1.83,5.411,.47,'1b2726','Grip',.492)
    for i in range(12):
        body(1.97+i*.25,2.05+i*.25,.479+i*.002,'334543','Grip')
    body(5.34,5.64,.512,'c8a968')
    body(5.64,13.1,.528,'174c49','Oxide',.466)
    for t in (5.81,6.,12.79,12.87):
        body(t,t+.063,.53-(t-5.7)*.008,'dfbd77')
    body(13.1,13.37,.474,'dfb470')
    body(13.32,14.09,.401,'18332d','Grip',.354)
    body(14.08,14.23,.349,'d6b889','SilkSteel',.279)
    n=g.norm(g.Z-axis[2]*axis)
    cord(g,[axis*t+n*w for t,w in ((13.21,.376),(13.09,.618),(11.81,.71),(10.71,.762),(9.9,.64))],
         .105,'ebc986','Parker',12,5)
    g.oval(axis*9.91+n*.584,(.154,.162,.175),'b69157','Parker')
    for i in range(6):
        body(12.15+i*.095,12.19+i*.095,.481,'a7915a','Parker')
    # Pinstripe along the clip and a small enamel button on the push cap.
    cord(g,[axis*t+n*w for t,w in ((13.1,.718),(11.81,.814),(10.71,.867),(10.06,.778))],
         .034,'36525a','Oxide',7,4)
    body(14.225,14.27,.193,'15636a','Oxide',.155)
    g.start('ExamGlove')
    rig.hand(g,[(-10.12,12.71,4.27,2.72,2.87),(-9.7,11.26,4.2,3.1,3.21),
        (-8.34,9.37,3.86,3.073,3.16),(-6.95,7.91,3.72,3.16,3.08),
        (-5.43,6.65,3.52,3.15,2.983),(-3.79,5.92,3.56,2.69,2.6),(-3.16,5.7,3.78,2.292,2.34)],1)
    # Thumb and forefinger oppose across the rubber grip, other fingers curl under it.
    sweep(g,[(-8.92,9.26,3.62,2.33,2.55),(-7.87,6.56,3.16,2.04,2.02),
             (-6.15,4.48,2.87,1.48,1.66),(-4.97,3.07,2.92,1.17,1.22)],rig.BACK,'Glove',20)
    rig.finger(g,[(-6.29,4.73,3.26),(-5.24,3.08,3.26),(-4.11,2.27,3.21),
                  (-3.31,1.45,3.04),(-2.34,1.21,2.49),(-1.799,.998,1.946)],
                  1.019,(-.24,-.7,1),True,'324245')
    rig.finger(g,[(-5.11,6.51,4.97),(-3.38,5.38,5.11),(-1.58,4.41,4.973),
                  (-.03,3.56,4.54),(.46,2.549,3.59),(.222,2.034,2.596),(-.224,1.918,2.162)],
                  .861,(.61,.17,1),False,'304046')
    for j in range(3):
        r=.821-j*.054
        rig.finger(g,[(-5.08-j*.736,7.69+j*.579,4.03-j*.721),(-3.71-j*.62,6.54+j*.61,3.56-j*.61),
           (-2.75-j*.79,5.21+j*.68,2.73-j*.46),(-1.89-j*.72,4.28+j*.71,1.71-j*.174),
           (-1.63-j*.73,3.39+j*.77,1.13),(-2.54-j*.81,2.65+j*.739,1.12),
           (-3.39-j*.886,3.056+j*.829,1.32)],r,(.78,.54,.64))
    sweep(g,[(-9.84,11.68,4.43,3.46,3.65),(-11.01,13.37,4.51,3.83,3.88),
          (-12.97,15.83,4.86,4.12,4.22),(-18.9,20.19,5.22,4.88,4.74),
          (-23.,28.,5.34,5.14,5.21)],rig.OLIVE,'Ripstop',32,5,g.Z,.931,wrinkle=.04)
    sweep(g,[(-9.47,11.31,4.26,3.65,3.65),(-9.73,11.69,4.39,3.85,3.77),
         (-10.78,13.19,4.57,4.07,4.045),(-11.39,13.56,4.59,4.,4.031)],rig.TAPE,'Grip',32,3,g.Z,.941)

def desk(g):
    g.start('Sheet')
    rng=random.Random(131)
    g.box((0,0,-2.44),(46.2,79.7,3.61),'654334','Bamboo',.56)
    g.box((0,0,-.96),(46,79.49,.75),'9c6642','Bamboo',.27)
    # Fine longitudinal growth lines and scratches on the glazed beech.
    for _ in range(232):
        x,y=rng.uniform(-22.2,22.2),rng.uniform(-39.,35.)
        l=min(38.91-y,rng.uniform(1.26,17.1))
        if abs(x)<14 and y>-21 and y+l<21:continue
        h=rng.uniform(.014,.046)
        strip(g,'Bamboo',rng.choice(['9f6641','835633','bc8254','ad7045']),[
             [(x+h*a+.037*sin(i+1),y+i*l/6,-.579) for a in (-1,1)] for i in range(7)],g.Z)
    g.box((0,0,-.48),(28.99,42.92,.18),'6a4731','Bamboo',.056)
    for j in range(5):
        g.box((-.21+j*.059,.14-.03*j,-.394+j*.082),(28.02,42,.079),
              ('988b72','c1b097','e4d6b7','cfc2a9','efead8')[j],'Paper',.022,g.angle(1.53-j*.441))
    g.quad('ExamPage','ffffff',[(-14,-21,0),(-14,21,0),(14,21,0),(14,-21,0)],g.Z)
    # Steel clips physically bridge the binding, away from the printed field.
    for x in (-9.86,9.86):
        cord(g,[(x-.97,-20.23,-.18),(x-.954,-20.22,.072),(x-.742,-20.22,.123),
           (x+.748,-20.22,.121),(x+.951,-20.22,.072),(x+.964,-20.22,-.161)],.059,'8b8264','Parker',8,3)
    # A cloth-bound exercise book, cloth bookmark and an unpainted pencil.
    c=g.vec((2.62,-29.06,-.23))
    R=g.angle(4.82)
    def cover(u,v,z,l,w,h,col,mat='Paper'):
        g.box(c+R@g.vec((u,v,z)),(l,w,h),col,mat,.075,R)
    cover(0,0,0,22.74,13.21,.637,'d7ccb1')
    cover(0,0,.37,22.98,13.54,.17,'254c48','Ripstop')
    cover(0,6.34,.48,22.93,.612,.193,'193535','Cloth')
    cover(4.98,.46,.494,5.23,9.17,.067,'e1dac6')
    for i in range(3):
        cover(3.67+i*1.21,.48,.538,.032,7.62,.031,'977456','Print')
    # Visible waxed stitches and gilded rules, all registered to the tilted book.
    for side in (-1,1):
        cover(4.98,.46+4.311*side,.541,4.81,.053,.026,'977456','Print')
        cover(4.98+2.39*side,.46,.541,.053,8.62,.026,'977456','Print')
        cover(0,side*5.77,.471,21.47,.086,.055,'b29c69','Print')
        cover(10.69*side,0,.471,.085,11.58,.055,'b29c69','Print')
    for i in range(18):
        a=-10.48+i*1.207
        cord(g,[c+R@g.vec((a+x,6.324,z)) for x,z in [(0,.47),(.095,.621),(.561,.619),(.702,.47)]],
             .037,'baa77b','Cloth',5,2)
    # Ginkgo leaf pressed onto the cloth in gold foil, echoing the HUD.
    def foil(x,y):
        return c+R@g.vec((x,y,.473))
    cord(g,[foil(-8.02,-1.76),foil(-6.69,-.42),foil(-5.21,.08)],.061,'d1ad6b','Print')
    for sign in (-1,1):
        def blade(t):
            r=4.02-.771*t**2-.206*cos(14*pi*t)-.32*cos(4*pi*t)
            return (-5.29+r*cos(t*1.068),.076+sign*r*sin(t*1.068))
        strip(g,'Print','b19656',[[foil(-5.28*(1-f)+x*f,.076*(1-f)+y*f)
              for x,y in (blade(t) for t in np.linspace(.024,1,46))] for f in (.025,1.)],g.Z)
        for t in np.linspace(.052,.956,7):
            x,y=blade(t)
            g.segment(foil(-5.29,.076)+g.Z*.022,foil(x,y)+g.Z*.022,.042,.026,'d9c190','Print',0)
    cover(-12.5,.26,-.21,3.18,.689,.077,'b8321e','Cloth')
    def pencil(t):
        return g.vec((t,-22.72+.128*t,.677))
    g.tube(pencil(-9.18),pencil(5.13),.404,'d39d46','Bamboo',6,lip=0)
    g.tube(pencil(5.13),pencil(6.73),.404,'d4b984','Bamboo',6,r2=.086,lip=0)
    g.tube(pencil(6.73),pencil(7.11),.094,'323635','Grip',8,r2=.012,lip=0)
    g.tube(pencil(-9.99),pencil(-9.18),.425,'a88961','Parker',16,lip=.061)
    g.tube(pencil(-10.51),pencil(-9.99),.397,'af5340','Grip',16,lip=.096)
    for t in (-9.94,-9.79,-9.46,-9.31):
        g.tube(pencil(t),pencil(t+.068),.442,'d0ab6d','Parker',16,lip=.016)
    for side in (-1,1):
        offset=g.vec((-.128*side*.18,side*.18,.346))
        g.segment(pencil(-9.169)+offset,pencil(5.116)+offset,.062,.023,'8a4d2d','Print',0)
    g.emboss(pencil(-8.43)+g.vec((0,.119,.374)),'2B  ZJ-07',.112,'453426','Print',-1,
             g.angle(7.294)@g.rot(g.X,90))
    g.box((9.19,26.24,-.14),(2.52,5.21,.963),'c0c3b8','Grip',.198,g.angle(-12))
    g.box((9.16,26.21,-.11),(2.64,3.21,1.018),'273c45','Paper',.115,g.angle(-12))
    sleeve=g.vec((9.16,26.21,.42))
    for side in (-1,1):
        for offset,width in ((1.39,.103),(1.21,.048)):
            g.box(sleeve+g.angle(-12)@g.vec((0,side*offset,0)),(2.563,width,.04),
                  'dcc17e','Print',0,g.angle(-12))
    g.emboss(sleeve+g.angle(-12)@g.vec((-.19,-.94,.016)),'ZJ-01',.245,'e0d9c2',
             'Print',-1,g.angle(78)@g.rot(g.X,90))
    # Graduations follow the bevel of a slim 15 cm wooden ruler.
    ruler=g.vec((18.82,8.29,-.394))
    pose=g.angle(-3.04)
    g.box(ruler,(2.77,16.31,.369),'bf945c','Bamboo',.117,pose)
    for i in range(151):
        length=.917 if not i%10 else .609 if not i%5 else .337
        y=-7.5+i*.1
        g.box(ruler+pose@g.vec((1.29-.5*length,y,.192)),(length,.041,.024),'593e29','Print',0,pose)
        if not i%10:
            label=str(i//10)
            g.emboss(ruler+pose@g.vec((-.396,y-(.103 if len(label)==1 else .228),.197)),
                     label,.197,'4a3025','Print',-1,pose@g.angle(90)@g.rot(g.X,90))
    g.box(ruler+pose@g.vec((-.849,0,.192)),(.049,15.996,.024),'854a36','Print',0,pose)
    # Marker cap with its own gilt clip on the far side of the desk.
    for x,l,r,col in [(0,5.,.69,'203d3e'),(5.,.25,.721,'b99556'),(5.25,.28,.68,'254e4c')]:
        g.tube((14.96,-14.+x,.141),(14.96,-14.+x+l,.141),r,col,'Parker',22,lip=.051)
    g.box((14.91,-11.092,.872),(.27,4.34,.136),'b39553','Parker',.061)

def build(g):
    desk(g)
    handwriting(g)
