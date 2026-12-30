from kit import *
from math import *
import random
for k,c in dict(marble='ede7dd',cool='d4d6d8',joint='a6a397',body='c7d4d7',rubble='c6beb1',ink='211e22',lamp='ffedc9',silk='e32221',wine='922533',frame='e4e5e2',shade='485156',screen='292a2f',slate='555e68',plinth='778085',brown='693e2a',pine='3e692f',trim='597739',hedge='38572a',flower='952243',yellow='e3bf4a',warm='cfc3af',ash='a4a5a4',plate='35465e',flag='ee1b1d').items():mat(k,c)
mat('dome','e2e5e3',.33,.45)
mat('nickel','aeb6b9',.3,.36)
def window(x,y,z,w,h,n=4,a=0,trim='cream',bars=1):
    c,s=cos(a),sin(a)
    def q(m,u,v,t,W,D,H):
        box(m,x+c*u-s*v,y+s*u+c*v,z+t,W,D,H,a)
    q('shade',0,0,0,w+.18,.08,h+.16)
    q('glass',0,-.05,0,w,.04,h)
    q('white',0,-.085,-h/2-.047,w+.24,.25,.105)
    for i in range(n+1):q(trim,(i/n-.5)*w,-.093,0,.05 if i%2 else .068,.077,h+.06)
    for v in [-.5,.5]+([.175] if bars else [])+([-.16] if bars>1 else []):q(trim,0,-.095,h*v,w+.07,.065,.055)
def gate():
    group('01 校门 · 石牌坊')
    for s in [-1,1]:
        for x,H in [(s*4.35,14.05),(s*11.45,10.84)]:
            block(x,0,1.4,3.4)
            box('marble',x,0,H/2,1.08,1.46,H)
            for k in [-1,1]:
                box('cool',x,.742*k,H*.52,.89,.046,H*.927)
                box('marble',x,.772*k,H*.52,.8,.065,H*.927-.12)
                for i in range(1,int(H/1.15)):box('joint',x,.806*k,i*1.15,.8,.009,.016)
                box('marble',x,k*.96,.59,1.16,1.38,1.18)
                for i in range(5):
                    z=.24+.44*i;y=k*(1.87-.246*i)
                    box('marble',x,y,z,1.12,.53,.44)
                    beam('marble',(x-.56,y+.13*k,z+.025),(x+.56,y+.13*k,z+.025),.248,20)
                    for j in [-1,1]:
                        beam('cool',(x+.56*j,y,z),(x+.587*j,y,z),.162,20)
                box('marble',x,k*1.16,.125,1.29,2.35,.25)
            for z in (2.62,H-3.91,H-.13):box('marble',x,0,z,1.155,1.65,.18)
            box('cool',x,0,H+.03,1.125,1.56,.1)
            cyl('marble',x,0,H+.45,.345,.85,24)
            for z in (.08,.24,.74,.87):cyl('marble',x,0,H+z,.383,.07,24)
            for i in range(12):
                t=tau*i/12
                for j in range(3):ball('marble',x+.344*cos(t+j*.19),.344*sin(t+j*.19),H+.33+j*.15,.066,.066,.11,7)
        for x in [6.64*s,9.24*s]:
            cyl('gold',x,0,7.95,.032,.5);ball('silk',x,0,7.37,.73,.73,.555,26)
            for i in range(12):
                t=tau*i/12
                for j in range(9):
                    p=pi*(j+.5)/10;q=pi*(j+1.5)/10
                    beam('red',(x+.73*sin(p)*cos(t),.73*sin(p)*sin(t),7.37+.555*cos(p)),(x+.73*sin(q)*cos(t),.73*sin(q)*sin(t),7.37+.555*cos(q)),.012,5)
            for j in (-1,1):cyl('gold',x,0,7.37+.535*j,.188,.113,16)
            for j in [-1,0,1]:cyl('gold',x+j*.069,0,6.639,.024,.28,6,.012)
        x=s*9.45
        box('dark',x,0,10.39,.1,.14,.53);box('ink',x,0,10.69,.69,.18,.48);box('glass',x,-.105,10.69,.57,.08,.35)
    for x,w,z,h in [(0,7.65,10,3.33),(-7.9,6.07,8.15,2.07),(7.9,6.07,8.15,2.07)]:
        box('marble',x,0,z+h/2,w,1.14,h)
        for j in [-1,1]:
            box('joint',x,j*.577,z+h/2,w-.28,.048,h-1.19)
            box('white',x,j*.612,z+h/2,w-.47,.05,h-1.36)
            for q in [-1,1]:
                box('marble',x,j*.627,z+h/2+q*(h/2-.32),w,.174,.46)
                box('cool',x,j*.65,z+h/2+q*(h/2-.065),w,.158,.09)
        for j in [-1,1]:
            for n in range(4):
                a=x+j*(w/2-.2-.36*n)
                beam('marble',(a,-.42,z-.10),(a,.42,z-.1),.55-n*.125,20)
    sign('ink','枝江中学',0,-.65,11.66,6.32,1.08)
    sign('ink','厚德博学',0,.65,11.66,6.32,1,pi)
    group('02 门房与伸缩门')
    for s in [-1,1]:
        x=28*s
        block(x,4.75,9.7,6.2);box('white',x,4.75,1.75,9.7,6.2,3.5)
        box('tile',x,4.75,.72,9.8,6.27,.94)
        box('band',x,4.75,.15,9.9,6.38,.3)
        box('white',x,4.75,3.53,10.3,6.84,.36)
        roof('roof',x,4.75,3.72,10.44,6.98,1.28)
        for i,a in [(1,0),(-1,pi)]:window(x+s*1.55,4.75-i*3.11,1.94,4.86,1.73,6,a)
        for i in [-1,1]:window(x+i*4.87,4.75,1.94,3.86,1.73,5,pi*i/2)
        box('shade',x-s*2.0,1.6,1.29,1.42,.18,2.58);box('brown',x-s*2,1.476,1.255,1.25,.09,2.51)
        box('glass',x-s*2,1.409,1.9,.9,.075,.74);cyl('steel',x-s*1.54,1.38,1,.05,.36)
        box('white',18*s,5.2,3.29,11.1,3.6,.34);roof('roof',18*s,5.2,3.46,11.1,3.6,.43)
        block(s*12.87,5.2,3.68,3.6);box('white',s*12.87,5.2,1.705,3.68,3.6,3.41)
        box('band',s*12.87,5.2,.27,3.72,3.63,.54)
        window(s*12.87,3.37,1.9,2.64,1.51,3)
        for i in range(14):
            xx=s*(10.99-i*.185)
            box('shade',xx,5.06,.75,.064,.38,1.42)
            for j in [-1,1]:beam('steel',(xx,4.83,.17+.50*(1-j)),(xx-.19*s,4.83,.17+.50*(1+j)),.027,5)
            if i%2==0:beam('ink',(xx,4.85,.12),(xx,5.23,.12),.12,8)
        block(9.67*s,5.08,2.9,.6)
        for i in range(32):
            x=s*(14.78+i*.26)
            box('dark',x,5.1,.77,.055,.1,1.47)
            if not i%4:box('steel',x,5.1,.78,.12,.19,1.51)
        for h in [.22,1.24]:box('shade',19*s,5.1,h,8.44,.1,.065)
        block(19*s,5.1,8.44,.17)
        for u in [5.79,7.93,10.07,13.77,15.91,18.05,20.19,22.33,24.47]:
            cyl('cool',u*s,-.55,.12,.315,.20);ball('marble',u*s,-.55,.465,.314,.314,.314,16);block(u*s,-.55,.52,.52)
def admin():
    group('04 文化楼 · 主楼')
    for s in [-1,1]:
        x=s*15.41
        box('white',x,191,12.8,9.1,24.8,25.6);block(x,191,9.14,24.8)
        box('tile',x,191,12.2,6.39,24.94,24.4)
        for n in range(6):
            z=n*4.1
            box('band',x,191,z+.29,9.19,25.12,.58)
            box('white',x,191,z+.627,9.22,25.15,.10)
            for i in [-1,1]:
                for j in [-1,1]:
                    window(x+i*1.52,191+j*12.5,z+2.53,1.17,1.68,2,pi if j==1 else 0,'frame')
                if n>=4:
                    for k in range(4):window(x+4.55*s,183+k*5.3,z+2.51,2.4,1.84,3,s*pi/2,'frame')
            if n%2==0:
                box('white',x,203.65,z+1.08,.92,.45,.68);beam('shade',(x,203.84,z+1.08),(x,203.9,z+1.08),.265,12)
        box('white',x,191,24.98,9.27,25.19,.47);box('marble',x,191,25.6,9.39,25.29,.2)
        box('slate',x,191,25.713,8.67,24.57,.05)
        if s==1:continue
        for j in [-1,1]:
            x1=j*6.94
            box('tile',x1,191,2,7.94,19,4);block(x1,191,7.94,19)
            for k in [1,-1]:window(x1,191+k*9.53,2.01,6.65,2.27,7,pi if k==1 else 0,'frame')
            box('shade',j*2.984,191,2,.05,19,4)
            for k in range(5):box('tile',j*2.915,183+k*4,1.91,.069,3.48,3.67)
    box('pave',0,191,.03,22,26,.18)
    box('white',0,191,14.42,21.8,19,20.84)
    for i in [-1,1]:
        for j in range(1,6):
            z=4.1*j
            box('body',0,191+i*9.54,z+.64,21.79,.17,1.28)
            for x,w in [(-6.9,7.21),(0,5.33),(6.9,7.21)]:
                window(x,191+i*9.66,z+2.39,w,1.95,round(w/.63),pi if i==1 else 0,'frame',2)
            for x in [-3,3]:
                box('white',x,191+i*9.73,z+2,.5,.47,4.1)
        for z in [4.1,8.2,20.5,24.6]:
            box('white',0,191+i*11.05,z,22,3.55,.38)
            if z==20.5 or z==8.2:
                for j in range(-10,11):cyl('steel',j,191+i*12.62,z+.625,.026,.95,6)
                for h in (.42,1.11):box('steel',0,191+i*12.62,z+h,21.84,.06,.06)
        for x in [-7.04,-2.52,2.52,7.04]:
            for z in [.21,4.2]:
                box('shade',x,191+i*12,z+1.98,1.04,1.11,3.96)
                box('white',x,191+i*12,z+3.44,1.14,1.2,.88)
                box('plinth',x,191+i*12,z+.33,1.13,1.19,.71)
            block(x,191+i*12,1.13,1.19)
        box('white',0,191+i*12,8.27,22,1.89,.88)
        for x in [-8,-4,0,4,8]:box('band',x,191+i*13,8.28,.28,.22,.28)
        for x in [-2.31,2.31]:
            box('steel',x,191+i*9.54,1.9,1.38,.16,3.58)
            box('glass',x,191+i*9.54,1.99,1.22,.24,3.14)
            block(x,191+i*9.54,1.31,.2)
            box('steel',x*.79,191+i*9.71,1.38,.043,.16,.91)
    box('ink',0,179.63,12.83,16.32,1.5,8.36)
    box('screen',0,178.806,12.83,15.83,.18,7.94)
    for x in [-7.97,7.97]:box('shade',x,178.69,12.83,.13,.11,8.19)
    sign('red','枝江一中',0,204.06,10.73,18.9,2.67,pi)
    box('white',0,191,24.82,21.8,22,.35)
    group('04 文化楼 · 天文观测台')
    for z,r,h,m in [(27.12,4.56,4.44,'white'),(26.08,4.83,.39,'band'),(29.31,4.9,.38,'band'),(30.03,4.19,1.09,'dark'),(30.65,4.84,.22,'nickel'),(30.85,4.6,.22,'dark')]:
        cyl(m,0,185.39,z,r,h,72)
    for i in range(22):
        a=tau*i/22
        box('steel',4.19*sin(a),185.39-4.19*cos(a),30.05,.07,.12,.99,a)
    ball('dome',0,185.39,30.8,3.65,3.65,3.45,56)
    for i in range(24):
        a=tau*i/24
        def p(j):return(3.661*cos(a)*cos(j*pi/20),185.39+3.661*sin(a)*cos(j*pi/20),30.815+3.471*sin(j*pi/20))
        for j in range(10):beam('nickel',p(j),p(j+1),.033,6)
    for s in [-1,1]:
        group('04 文化楼 · 两翼'+str(s))
        x=39.8*s
        box('tile',x,192.82,8.21,39.61,14.34,16.42);block(x,192.82,39.61,14.34)
        for i in range(4):
            z=4.1*i
            box('band',x,192.75,z+.57,39.81,14.69,1.14)
            box('white',x,192,z,39.87,16.34,.26)
            for j in range(8):
                xx=x-17.35+j*4.95
                window(xx,200,z+2.51,4.12,1.85,6,pi,'cream',2)
                window(xx,185.62,z+2.31,3.5,1.68,4,0,'cream')
                if i:box('band',xx,183.79,z+.51,4.93,.23,.85)
            if i:box('white',x,183.79,z+.99,39.87,.3,.17)
            for j in range(3):window(x+19.82*s,187.55+j*5,z+2.3,3.57,1.86,5,pi/2*s)
        for j in range(9):
            xx=x-19.8+j*4.95
            for yy in [183.79,200.12]:box('white',xx,yy,8.2,.47,.49,16.4)
            block(xx,183.79,.5,.5)
        box('white',x,192,16.38,40.48,17.21,.5)
        roof('roof',x,192,16.63,40.74,17.45,2.05)
def lamp():
    group('@华灯')
    cyl('gold',0,0,.44,.22,.88,12,.116)
    cyl('white',0,0,3.18,.093,4.64,12,.071)
    for z,r,h,rt in [(5.47,.187,.12,.187),(5.86,.122,.76,.253),(6.32,.334,.21,.123),(.11,.237,.125,.237),(.92,.15,.16,.14)]:cyl('gold',0,0,z,r,h,12,rt)
    ball('lamp',0,0,6.61,.18,.18,.2,12)
    for i in range(8):
        a=tau*i/8
        def p(r,h):return (r*cos(a),r*sin(a),h)
        for b,c in zip([(.19,6.13),(.34,5.9),(.55,5.81),(.71,5.89)],[(.34,5.9),(.55,5.81),(.71,5.89),(.78,6.1)]):beam('gold',p(*b),p(*c),.029,6)
        cyl('gold',*p(.78,6.14),.06,.12,8,.1)
        ball('lamp',*p(.78,6.31),.13,.13,.144,10)
    for s in [-1,1]:
        box('frame',s*.38,0,3.99,.48,.072,1.06)
        box('plate',s*.38,0,3.99,.451,.09,1.019)
        for j in range(5):box('band',s*.38,0,3.99+.18*(j-2),.451,.1,.014)
    group('@云松')
    box('plinth',0,0,.122,1.85,1.85,.21)
    box('hedge',0,0,.24,1.68,1.68,.1)
    cyl('white',0,0,.5,.12,.59,7,.085);beam('wood',(0,0,.72),(-.19,.01,1.94),.083);beam('wood',(-.19,.01,1.94),(.08,0,2.98),.083,8,.05)
    for i in range(7):
        x=(.49-.034*i)*(-1)**i;y=.27*sin(i*1.53);z=.96+i*.303
        beam('wood',(-.11,0,z-.38),(x,y,z),.062,7,.039)
        ball('pine' if i%2 else 'trim',x,y,z,.485,.496,.241,12)
    ball('pine',.07,0,3.08,.63,.62,.33,16)
    for s in [-1,1]:
        for n in range(9):
            x=s*20;y=37+n*13.84-(2.9 if n==3 else 0)
            place('@华灯',x,y);block(x,y,.39,.39)
            if n<8:place('@云松',s*18.7,y+6.92);block(s*18.7,y+6.92,1.66,1.66)
def court():
    group('03 下沉广场 · 石材铺装')
    # edge steps around the subtly sunken court
    box('pave',0,92,-.49,53.2,110,.22)
    for i in range(4):
        w=15.96-i*.9;y1=38+i*.9;y2=145-i*.9
        for s in [-1,1]:
            z=.052-i*.114
            box('ash',s*(w-.45),(y1+y2)/2,z-.3,.91,y2-y1,.6)
            box('slate',s*(w-.826),(y1+y2)/2,z-.001,.134,y2-y1,.024)
        for y in [y1+.44,y2-.44]:
            box('ash',0,y,z-.32,2*w-1.79,.9,.64)
            box('slate',0,y+(.36 if y<90 else -.36),z-.001,2*w-1.81,.128,.024)
    for s in [-1,1]:
        box('pave',s*22.68,91.5,-.139,13.43,107,.38)
        for x in (16.41,24.13):box('plinth',x*s,91.5,.055,.19,107,.021)
    for y,d,w in [(27,22,57),(161.49,33,113)]:
        box('pave',0,y,-.14,w,d,.38)
    for x in [-1,1]:
        for i in range(4):
            box('warm',x*7.04,55+24.4*i,-.372,9.61,18,.016)
            box('ash',x*7.04,55+24.4*i,-.361,9.18,17.59,.012)
    box('warm',0,91.4,-.37,1.86,97,.023)
    for i,m in enumerate(('slate','warm','pave','plinth','warm')):
        w=[11,10.7,8.62,5.42,5.12][i]
        box(m,0,91.45,-.353+i*.008,w,w,.015)
    group('03 校石 · 升旗台')
    import monument
    monument.build()
    group('03 校石 · 升旗台')
    for i in range(4):box('white',0,159,.135+.158*i,5.7-i*.54,4-i*.54,.166)
    block(0,159,5.7,4)
    for x in [-2.46,2.46]:
        for i in range(5):cyl('marble',x,157.29+.855*i,.88,.097,.98,8)
        box('white',x,159,1.29,.17,3.7,.12)
    cyl('nickel',0,159,9.26,.124,17.59,16,.064)
    ball('gold',0,159,18.121,.091,.091,.112,10)
    def pt(x,z):return (.064+x,159+.224*sin(x*2.22+z*.33),17.92-z-.148*x+.063*cos(x*3.8+z*.2))
    for i in range(30):
        for j in range(16):
            mesh('flag',[pt((i+a)*.122,(j+b)*.1525) for a,b in [(0,0),(0,1),(1,1),(1,0)]],[(0,1,2,3)])
    for x,z,r,t in [(.61,.61,.366,0),(1.22,.244,.122,.39),(1.464,.488,.122,.21),(1.464,.854,.122,-.26),(1.22,1.098,.122,-.54)]:
        for s in [-1,1]:
            ps=[pt(x,z)]+[pt(x+sin(t+i*pi/5)*r*(.382 if i%2 else 1),z-cos(t+i*pi/5)*r*(.382 if i%2 else 1)) for i in range(10)]
            mesh('yellow',[(a,b+s*(.1 if r>.2 else .025),c) for a,b,c in ps],[(0,j+1,(j+1)%10+1) for j in range(10)])
def build():
    gate();admin();lamp();court()
