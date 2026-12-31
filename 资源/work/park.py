from kit import *
from math import *
from random import Random
R=Random(221);rand=R.uniform
mat('asphalt','6b6e75');mat('goldline','f3cf87');mat('soil','554732');mat('trunk','625346');mat('lake','538d91',.19,.33)
mat('sidewalk','cfc9bd');mat('flower2','cb6887');mat('wineleaf','852d47');mat('wave','75a7a3');mat('cliff','817966')
def foliage():
    # Branching trees with irregularly lobed crowns and extra leaf sprays for the stills
    for j,col in enumerate([('294d28','49732e','729642'),('2b553a','417346','59853d'),('3b5d25','688933','94aa43'),('214939','315f49','50703d'),('544e21','997630','bc9441')]):
        group('@tree'+str(j))
        mm=[mat('leaf'+str(j)+str(k),c) for k,c in enumerate(col)]
        cyl('trunk',0,0,1.98,.275,3.98,9,.123);cyl('marble',0,0,.636,.298,1.27,9,.231)
        cl=[]
        for i in range(8):
            a=tau*(i+rand(-.3,.3))/8
            px,py,pz=1.47*cos(a),1.47*sin(a),rand(3.37,4.76)
            beam('trunk',(0,0,rand(1.95,3.05)),(px,py,pz),.117,7,.079)
            for k in [-1,1]:
                u,v=a+.47*k,rand(2.05,3.05)
                x,y,z=v*cos(u),v*sin(u),pz+rand(.15,1.64)
                beam('trunk',(px,py,pz),(x,y,z),.063,5,.024)
                cl.append((x,y,z,rand(1.02,1.8),0 if k==-1 else 1))
            cl.append((px,py,pz+rand(1.95,3.25),rand(1.45,2.28),1 if i%3 else 2))
        cl.append((0,0,7.72,2.13,1))
        ex=[]
        for x,y,z,r,k in cl:
            a,b=sphere(8)
            v=[]
            for X,Y,Z in a:
                e=r*rand(.79,1.06)
                v.append((x+X*e,y+Y*e,z+Z*e*.927))
            mesh(mm[k],v,b,True)
            # angular leaf groups breaking up the silhouette
            for _ in range(221):
                a=rand(0,tau);t=rand(-1,1);u=sqrt(1-t*t);d=r*rand(.79,1.125)
                X,Y,Z=x+cos(a)*u*d,y+sin(a)*u*d,z+t*d
                c=mm[min(2,max(0,k+R.choice([0,1,0,0,-1,1])))]
                for i in range(4):
                    s=rand(0,tau);cs=cos(s);sn=sin(s);w=rand(.06,.137);l=rand(.162,.364);h=rand(-.19,.19)
                    pts=[(X,Y,Z),(X+.55*l*cs-w*sn,Y+.55*l*sn+w*cs,Z+.63*h),(X+l*cs,Y+l*sn,Z+h),(X+.55*l*cs+w*sn,Y+.55*l*sn-w*cs,Z+.43*h)]
                    ex.append((c,pts))
        group('@spray'+str(j))
        for m,pts in ex:mesh(m,pts,[(0,1,2,3)])
    group('@道路灯')
    cyl('frame',0,0,3.56,.108,7.12,10,.054)
    cyl('steel',0,0,.39,.164,.78)
    for s in [-1,1]:
        beam('white',(0,0,6.72),(s*.95,0,7.27),.051)
        box('frame',s*1.04,0,7.31,.69,.28,.118)
        box('lamp',s*1.04,0,7.246,.6,.232,.064)
def tree(x,y,S=1):
    if abs(x+169.5)<3.9 and 221<y<249:return
    j=R.choices([0,1,2,3,4],[38,31,16,12,3])[0];s=S*rand(.88,1.21);h=s*rand(.9,1.23);a=rand(0,tau)
    if abs(x+262.56)<.2 and 161<y<219:
        if y>187:return
        s*=.655;h*=.8
    if abs(x+133)<4.8 and 15<y<24:return
    place('@tree'+str(j),x,y,-.055,a,s*1.16,s*1.16,h)
    block(x,y,.45*s,.45*s)
def row(x,y,X,Y,d=7.9,S=1):
    n=max(1,round(hypot(X-x,Y-y)/d))
    for i in range(n+1): tree(x+(X-x)*i/n,y+(Y-y)*i/n,S)
def grove(x,y,X,Y,d=8.3,S=1):
    for i in range(round((X-x)/d)+1):
        for j in range(round((Y-y)/d)+1):
            tree(x+i*d+rand(-1.3,1.3),y+j*d+rand(-1.3,1.3),S*rand(.8,1.22))
def road(x,y,X,Y,w=8,marks=True,t=.018,m='asphalt'):
    a=atan2(Y-y,X-x);l=hypot(X-x,Y-y)
    def bar(u,v,z,L,W,H,M):
        box(M,(x+X)/2+u*cos(a)-v*sin(a),(y+Y)/2+u*sin(a)+v*cos(a),z,L,W,H,a)
    bar(0,0,t-.078,l,w,.156,m)
    if marks:
        for s in [-1,1]:bar(0,(w/2-.25)*s,t+.009,l,.076,.012,'white')
        for i in range(0,int(l-2),6):bar(i-l*.5+1.7,0,t+.013,2,.074,.014,'goldline')
def base():
    group('00 地表 · 车道')
    box('grass',-303,152,-.64,574,892,1.18);box('grass',305,152,-.64,578,892,1.18)
    box('grass',0,-128,-.64,32,332,1.18);box('grass',0,371,-.64,32,452,1.18)
    road(-590,-95,575,-95,32,True);road(-590,-95,575,-95,3,False,.054,'hedge')
    road(0,-85,0,17,36,False,.024)
    road(-32,-12,32,-12,27,False,.033)
    road(-34,11,34,11,14,False,.028)
    for x in [-1,1]:
        for i in range(10):
            box('white',x*14.69,-25.9-i*3.18,.042,6.01,.10,.023)
        for i in range(5):box('white',x*28.69,-19.54+i*3.37,.048,6,.091,.019)
        for m,r in [('grass',38.8),('flower2',34.5),('yellow',29.3),('wineleaf',23.88)]:
            pts=[(x*18,-60,.069+(38.8-r)*.021)]+[(x*(18+r*cos(i*pi/48)),-60+r*sin(i*pi/48),.069+(38.8-r)*.021) for i in range(25)]
            mesh(m,pts,[(0,i+1,i+2) if x>0 else (0,i+2,i+1) for i in range(24)])
        for i in range(20):
            a=pi*i/40
            for j in range(4):
                u,v=(18+(21+j*4.8)*cos(a)),-60+(21+j*4.8)*sin(a)
                ball(['wineleaf','yellow','flower2','trim'][j],x*u,v,.39,*([rand(1.22,2.15)]*2),rand(.23,.49),7)
        for i in range(28):
            a=i*pi/56;b=(i+1)*pi/56
            road(x*(18+43*cos(a)),-60+43*sin(a),x*(18+43*cos(b)),-60+43*sin(b),8,False,.011+i*.0003)
        road(x*61,-60,x*61,-81,8,False,.018)
        for j in range(7):tree(x*(26+4.8*j),-67,.6)
        for i in range(12):
            if i not in [0,11]:box('white',x*(2.41+i*1.08),-78,.045,.52,5,.015)
    for x in [-1,1]:
        road(29.22*x,18,29.22*x,151,7,False,.02)
        for y in [78.72,109.12]:
            road(x*30,y,x*53.5,y,5.5,False,.046,'pave');road(x*106,y,x*132,y,5,False,.05,'pave')
        road(x*79,29,x*79,72,5.6,False,.052,'pave')
        for a in [48.4,110.6]:road(a*x,28,a*x,148,3.72,False,.019,'sidewalk')
        road(30*x,31,128*x,31,5,False,.031,'sidewalk')
        for y in [28.7,82.6,139.8]:
            place('@道路灯',x*33.64,y)
        for y,Y in [(26,72.7),(84.4,103.2),(114.9,137.4)]:
            row(35.8*x,y,35.8*x,Y,7.75,1.16);row(44*x,y,44*x,Y,7.7,1)
            for u in [33.4,45.4]:
                box('hedge',u*x,(y+Y)*.5,.39,1.15,Y-y+3,.83)
        row(x*51,135,x*105,135,7.48,1.1)
        row(x*116,37,x*116,71)
        row(x*116,85,x*116,102)
        row(x*116,115,x*116,138)
        for a in (55,65,73,85,97,106):
            tree(x*a,35,.84)
        for a in (67,91):row(x*a,41,x*a,64,7,.86)
    road(-338,151,166,151,10,True,.023)
    road(-133,9,-133,304,9.3,True,.027)
    road(132,14,132,189,8.7,True,.029)
    road(153,-60,153,151,8,True,.023)
    road(34,16,157,16,8.5,True,.021)
    road(-165,11,-34,11,8.84,True,.018)
    road(-138,-53,-57,-53,8,False)
    road(-134,-57,-134,11,7,False)
    road(-52,-53,-52,11,7,False)
    road(62,-56,151,-56,7,True)
    road(-152,76.67,-133,76.67,5,False,.033,'pave')
    road(-152,105,-133,105,5,False,.034,'pave')
    for s in [-1,1]:
        for x in range(41,132,18):
            place('@道路灯',x*s,145)
    for i in range(9):
        for x in [-127,126]:place('@道路灯',x,22+i*27)
    road(-337,226,-125,226,10,True)
    for x in [-300,-257,-214]:
        road(x,150,x,285,7,True,.031)
    for x in [-322,-278,-236]:
        road(x,212,x,239,5,False,.042,'pave')
        road(x,154,x,169,4,False,.039,'pave')
        for s in [-1,1]:
            for y,Y in [(162,218),(234,282)]:row(x+15.44*s,y,x+15.44*s,Y,7.9,.94)
    road(-169.5,226,-169.5,247,7,False,.041,'pave')
    road(-298,286,-144,286,5,False,.021)
    road(-185,286,-185,305,5,False,.041,'pave')
    road(-129,178,-50,178,6,False,.02)
    road(-79.6,152,-79.6,209,6.3,False,.036,'pave')
    road(-113,180,-113,291,5.26,False,.034,'pave')
    road(-45,176,-45,296,7.8,False,.03)
    road(-134,295,40,295,7.6,False,.028)
    for y in [217.95,248.45]:
        road(-134,y,-106,y,5.5,False,.039,'pave');road(-53,y,-38,y,5.5,False,.04,'pave')
    road(45,153,45,298,6,False,.039,'pave')
    road(-45,213,56,213,7,True,.033)
    # Shared metre coordinates for the map, GLB and UE's incremental walkway mesh.
    # Each segment is [surface, east, north, east2, north2, width, top].
    import json
    from pathlib import Path
    links=json.loads(Path(__file__).with_name('path_links.json').read_text(encoding='utf8'))
    for sector in links.values():
        for surf,x,y,X,Y,w,z in sector:
            road(x,y,X,Y,w,False,z,surf)
    road(63,165,63,209,5,False,.039,'sidewalk')
    road(-14,214,-14,293,26,False,.014,'sidewalk');road(12,214,12,293,25.99,False,.014,'sidewalk')
    for x in [-21,21]:
        for j in range(29):box('white',x,219+2.5*j,.023,6.11,.12,.017)
        for j in range(15):
            cyl('steel',x,219+5*j,1.53,.089,3.07)
            block(x,219+5*j,.2,.2)
        box('roof',x,254,3.21,9,72,.34)
    for x in [-9.98,9.98]:road(x,213,x,294,9,True,.038)
    for x in [-1,1]:
        row(x*17,175,x*37,175,6.97,.82)
        row(x*34,165,x*56,165,7.6,1.11)
        for a in range(7):
            box('white',x*(49+a*2.85),160,.072,.09,6,.015)
    group('00 林荫道与围墙')
    for y1,y2 in [(20,71),(82,99),(112,141)]:
        for x in [-144,-122,123]:row(x,y1,x,y2,7.35,1.02)
    grove(-124,19,-44,23,6.9,1.04);grove(44,23,123,25,6.9,1)
    grove(-158,-61,-147,1,7.9,1.14);grove(-341,-61,-165,-44,8.2,1.16)
    grove(-348,311,-259,323,7.6,1.19);grove(-129,302,168,322,8,1.22)
    grove(164,-54,177,298,7.1,1.21)
    grove(139,28,145,141,7,1.05)
    grove(-124,162,-87,172,7.5,.97)
    grove(-70,162,-51,172,7.5,1.06)
    grove(73,163,125,202,8.4,.98)
    grove(-204,161,-144,165,7.62,1.17);grove(-205,211,-143,217,7.6,1.22)
    for x in (-205,-146,-122,-38,35):
        if x in (-122,-38,35):row(x,184 if x==-122 else 220,x,288,7.6,1.12)
        else:row(x,175,x,203,7,1.04)
    for y in [235,292,300]:
        row(-205,y,-150,y,7.66,.79)
    for x,y,w,d in [(182,132,1,393),(-348,132,1,393),(-83,328,530,.56),(-196,-64,304,.53),(113,-64,139,.55),(-45,-27,.5,65),(46,-27,.5,65),(-39,5.2,14,.5),(39,5.2,14,.5)]:
        if abs(x)==45 or x==46:continue
        box('white',x,y,1.18,w,d,2.36);box('roof',x,y,2.44,w+.14,d+.14,.16);block(x,y,w,d)
        for i in range(int(max(w,d)/5.1)):
            box('tile',x+(5.1*i-w/2 if w>d else 0),y+(5.1*i-d/2 if w<d else 0),1.26,1.12,1.12,2.56)
    # trees and city massing beyond the site
    for y in [-122,348]:
        row(-388,y,205,y,9.4,1.25);row(-388,y+11,205,y+11,11,1.35)
    for x in [-369,209]:row(x,-103,x,343,9.47,1.34)
    box('grass',-100,100,-2.23,2600,2600,1.0)
    for x in [-1,1]:
        row(x*38,-12,x*38,3,7.4,1.35)
        row(x*47,-9,x*47,3,7.4,1.2)
        row(x*51,-21,x*64,-21,6.2,.92)
        row(x*35,2,x*35,9,6,.89)
    row(-37,19,-139,19,7.35,1.25)
    row(67,-49,67,6,7.9,1.03)
    row(143,-50,143,2,8.1,1.12)
    row(-125,-49,-70,-49,8.35,.81)
    row(-45,-31,-45,-46,7,.88)
    for x in [-411,-398,-388]:row(x,-148,x,390,10.8,1.42)
    for y in [374,386,405,422,436]:row(-415,y,196,y,11.6,1.32)
    for i in range(110):
        a=rand(0,tau);r=rand(435,565);x=-80+1.14*r*cos(a);y=118+r*sin(a)
        h=rand(5,21) if x<200 else rand(16,43);w=rand(11,35);d=rand(12,24)
        box('body',x,y,h/2,w,d,h);box('band',x,y,h,w+.51,d+.51,.57)
        for n in range(int(h/3.58)):box('band',x,y,2.51+3.54*n,w+.33,d+.33,1.31)
    group('00 远景 · 田埂与水面')
    mat('fieldA','8f9b61');mat('fieldB','91a957');mat('fieldC','67874e')
    for n in range(17):
        x=-577+n*66
        for y in [465,528,-181,-244]:
            if rand(0,1)<.84:box(R.choice(['fieldA','fieldB','fieldC']),x,y,-.063,64.7,61,.03)
    for y in range(-103,467,51):
        for x in (-458,-531,256,329):
            box(R.choice(['fieldA','fieldB','fieldC']),x,y,-.064,70,48,.03)
    for x in range(-380,220,3):
        for j in [-1,1]:box('white',x,-95+j*9,.035,1.4,.159,.011)
    for i in range(106):
        x=i*8-530;y=393+22*cos(x/77)+3*sin(x/16)
        u=x+8;v=393+22*cos(u/77)+3*sin(u/16)
        mesh('lake',[(x,y-12,-.023),(u,v-12,-.023),(u,v+12,-.023),(x,y+12,-.023)],[(0,1,2,3)])
    group('@background')
    for i in range(14):
        x=rand(-11,11);y=rand(-10,10)
        ball(R.choice(['leaf11','leaf20','leaf02','leaf01']),x,y,4.22,rand(3.8,6.3),rand(4.3,6),rand(5,10),6)
    for i in range(295):
        x,y=R.choice([(rand(-517,-386),rand(-157,462)),(rand(209,320),rand(-148,462)),(rand(-500,335),rand(354,481))])
        if abs(y-393-22*cos(x/77)-3*sin(x/16))<20:continue
        place('@background',x,y,0,rand(0,tau))
def pond():
    group('08 湖岸')
    n=96;vs=[]
    def p(a,r=1,z=.04):
        s,c=sin(a),cos(a);f=(abs(s)**3.6+abs(c)**3.6)**(-1/3.6)
        return 81.4+35*r*f*c+1.24*sin(6*a),248.7+34*r*f*s+1.61*cos(5*a),z
    for i in range(n):
        a=tau*i/n;b=tau*(i+1)/n;vs.append(p(a))
        mesh('cliff',[p(a,1.0,.047),p(a,1.04,.39),p(b,1.04,.39),p(b,1.0,.047)],[(0,1,2,3)])
        mesh('sidewalk',[p(a,1.04,.22),p(a,1.16,.22),p(b,1.16,.22),p(b,1.04,.22)],[(0,1,2,3)])
        X,Y,Z=p(a,1.015,.27)
        ball('rubble' if i%4==0 else 'cliff',X,Y,Z,rand(.42,1.21),rand(.46,1.24),rand(.22,.56),7)
        if i%3==0:
            X,Y,Z=p(a,1.245)
            if X>49 and Y>205:tree(X,Y,.94)
    mesh('lake',[(81.4,248.7,.037)]+vs,[(0,i+1,(i+1)%n+1) for i in range(n)])
    for y in range(216,282,2):
        xs=[x+(u-x)*(y-v)/(w-v) for (x,v,z),(u,w,t) in zip(vs,vs[1:]+vs[:1]) if (v<=y<w or w<=y<v)]
        if len(xs)>1:block((max(xs)+min(xs))/2,y,max(xs)-min(xs),2.2)
    for j in range(140):
        x=rand(52,111);y=rand(224,274)
        mesh('wave',[(x,y,.053),(x+rand(.31,1.8),y+.029,.054),(x+.26,y+.09,.054)],[(0,1,2)])
def build():
    foliage();base();pond()
