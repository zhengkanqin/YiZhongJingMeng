"""Right-angle torch for the closed vertical grip. Units are centimetres."""
from math import cos, sin, tau
from PropSurface import cord


def build(g):
    g.start('Torch')
    case, edge, rubber, brass = '475652', '91a19a', '1f2929', 'cba76a'
    axis = g.rot(g.Y,90)

    # Battery tube, rubber flutes, knurled tail cap and a folded steel pocket clip.
    g.tube((0,0,-6.1),(0,0,5.34),1.41,case,'Parker',36)
    for i in range(16):
        a = tau*i/16
        p = g.vec((1.35*cos(a),1.35*sin(a),0))
        g.tube(p-5.5*g.Z,p+4.24*g.Z,.125,rubber,'Grip',9)
    for z in (-5.97,4.06,4.58):
        g.ring((0,0,z),1.51,.114,rubber,'Grip',axis,40)
    g.tube((0,0,-7.22),(0,0,-6.04),1.61,rubber,'Grip',32,lip=.11)
    for i in range(24):
        g.box(g.rot(g.Z,i*15)@g.vec((1.61,0,-6.59)),(.087,.162,.65),case,
              'Oxide',.032,g.rot(g.Z,i*15))
    g.ring((0,0,-6.18),1.58,.047,brass,'Parker',axis)
    g.box((0,0,7.01),(3.78,3.92,5.15),case,'Parker',.43)
    g.box((-1.89,0,7.02),(.29,2.98,3.94),rubber,'Oxide',.134)
    g.box((-2.13,0,7.04),(.28,1.32,3.64),edge,'SilkSteel',.082)
    for z in (5.67,8.39):
        g.button(-2.294,0,z,-g.X,.199,brass)
    for y in (-.93,.93):
        for i in range(7):
            g.box((-2.042,y,6.47+i*.203),(.048,.394,.111),case,'Grip',.018)
    # Inset rubber power key and light-pipe indicator share the lamp's on/off state.
    g.tube((0,0,9.45),(0,0,9.81),1.21,rubber,'Grip',32,lip=.09)
    g.ring((0,0,9.76),.998,.075,brass,'Parker',axis)
    g.tube((0,0,9.76),(0,0,9.95),.824,'cc5532','Grip',32,lip=.06)
    g.ring((0,0,9.946),.441,.033,'fedab2','Print',axis)
    g.box((.37,0,9.99),(.543,.099,.047),'fedab2','Print',.015)
    g.box((-2.072,0,8.909),(.089,.95,.15),'7fefbf','Glow',.04)

    # Finned heat sink, polished bezel and recessed glass over a conical reflector.
    c = g.Z*7.34
    def barrel(lo, hi, r, col, mat='Parker', r2=None, cap=True):
        g.tube(c+g.X*lo,c+g.X*hi,r,col,mat,48,r2=r2,lip=.039,cap=cap)
    barrel(.68,2.89,2.12,case,r2=2.53)
    for i in range(4):
        barrel(1.47+.321*i,1.623+.321*i,2.48+i*.097,rubber,'Oxide')
    barrel(2.7,4.54,2.79,rubber,'Parker',cap=False)
    for x,r,t,col in ((2.815,2.763,.093,brass),(3.09,2.79,.052,edge),
                      (4.249,2.791,.079,brass),(4.522,2.523,.258,edge)):
        g.ring(c+g.X*x,r,t,col,'SilkSteel',n=48,s=10)
    for i in range(36):
        a = i*tau/36
        p = g.vec((3.672,2.793*cos(a),7.34+2.793*sin(a)))
        g.box(p,(.849,.114,.197),case,'Grip',.04,g.rot(g.X,i*10))
    barrel(2.94,4.409,.39,'d8e2e0','SilkSteel',2.43,False)
    barrel(2.9,3.17,.43,'fff1b9','Glow')
    barrel(4.37,4.394,2.29,'b5d8f0','Optic')
    g.ring(c+g.X*4.403,2.26,.051,'ffd898','Glow',n=48)
    # Matching brass rail and an eyelet with a braided wrist loop.
    for side in (-1,1):
        g.box((-.64,1.987*side,6.83),(1.872,.147,3.55),rubber,'Grip',.059)
        g.box((-.64,2.082*side,6.83),(1.672,.073,2.93),case,'Parker',.034)
        for z in (5.364,8.28):
            g.button(-.64,2.111*side,z,g.Y*side,.153,brass)
        g.emboss((.44*side-.68,side*2.14,6.73),'L-7',.211,brass,'Print',side)
    g.ring((0,-.68,-7.46),.548,.098,brass,'Parker',n=26)
    cord(g,[(0,-.68,-7.51),(-.65,-1.61,-8.67),(-1.76,-2.77,-9.37),
            (-4.1,-2.61,-10.41),(-6.64,-1.3,-9.21),(-6.04,.66,-8.54),
            (-2.87,-.98,-8.93),(-.32,-1.31,-8.36),(0,-.76,-7.39)],
         .104,'a17645','Cloth',7,6)
