"""枝江一中 · 体育区. Coordinates follow the supplied site plan at 0.40 m/px."""
from math import sin, cos, pi, sqrt, acos, ceil, hypot
from kit import group, mat, box, cyl, beam, mesh, sign, block


# The painted lines are geometry. A shared ribbon avoids hundreds of overlapping
# boxes along the curved sections. All flat surfaces face up in the Z-up model.
def rect(m, x, y, z, w, d):
    a, b = w / 2, d / 2
    mesh(m, [(x-a,y-b,z), (x+a,y-b,z), (x+a,y+b,z), (x-a,y+b,z)], [(0,1,2,3)])


def rim(m, x, y, z, w, d, t=.07):
    for s in (-1, 1):
        rect(m, x+s*w/2, y, z, t, d+t)
        rect(m, x, y+s*d/2, z, w-t, t)


def arc(m, x, y, z, r, w, start=0, end=2*pi, n=48):
    verts, faces = [], []
    for i in range(n+1):
        a = start + (end-start)*i/n
        for rad in (r+w/2, r-w/2):
            verts.append((x+rad*cos(a), y+rad*sin(a), z))
        k = 2*i
        if i:
            faces.append((k-2,k,k+1,k-1))
    mesh(m, verts, faces)


def disc(m, x, y, z, r, n=36):
    verts = [(x,y,z)] + [(x+r*cos(2*pi*i/n),y+r*sin(2*pi*i/n),z) for i in range(n)]
    mesh(m, verts, [(0,i+1,(i+1)%n+1) for i in range(n)])


def oval(m, x, y, z, half, r, n=96):
    verts = [(x,y,z)]
    for s in (1,-1):
        for i in range(n+1):
            a = pi*(i/n-.5)
            verts.append((x+s*(half+r*cos(a)),y+s*r*sin(a),z))
    mesh(m, verts, [(0,i+1,(i+1)%(len(verts)-1)+1) for i in range(len(verts)-1)])


def lane(m, x, y, z, half, r, w):
    for a in (0, pi):
        arc(m, x+half*cos(a), y, z, r, w, a-pi/2, a+pi/2, 96)
        rect(m, x, y+r*cos(a), z, 2*half, w)


def net(m, a, b, low, high, step, thick):
    """Woven, lightweight vertical mesh, visible from either side."""
    ax, ay = a[:2]
    dx, dy = b[0]-ax, b[1]-ay
    length = hypot(dx, dy)
    nu, nv = max(1, round(length/step)), max(1, round((high-low)/step))
    verts, faces = [], []
    def ribbon(u, v, w, h):
        k = len(verts)
        for offset, elev in ((u,v), (u+w,v), (u+w,v+h), (u,v+h)):
            verts.append((ax+dx*offset/length,ay+dy*offset/length,low+elev))
        faces.extend(((k,k+1,k+2,k+3),(k+3,k+2,k+1,k)))
    for i in range(nu+1):
        ribbon(length*i/nu-thick/2, 0, thick, high-low)
    for j in range(nv+1):
        ribbon(0, (high-low)*j/nv-thick/2, length, thick)
    mesh(m, verts, faces)


def digit(value, x, y, z):
    # Lane numerals face athletes approaching the common finish from the right.
    segments = ('', 'bc', 'abged', 'abgcd', 'fgbc', 'afgcd', 'afgecd', 'abc', 'abcdefg')
    for s, u, v in (('a',0,.47), ('b',.25,.235), ('c',.25,-.235), ('d',0,-.47),
                    ('e',-.25,-.235), ('f',-.25,.235), ('g',0,0)):
        if s in segments[value]:
            rect('s_chalk', x-v, y+u, z, .1 if s in 'adg' else .41, .59 if s in 'adg' else .1)


def track(x, y):
    # IAAF standard layout. Measurement line 0.30 m from the kerb:
    # 2*84.39 + 2*pi*(36.50 + 0.30) = 400.001 m.
    group('田径场 · 八道塑胶跑道')
    l, r, w = 84.39/2, 36.5, 1.22
    rect('s_lawn', x, y, .028, 188.8, 94.4)
    oval('s_walk', x, y, .041, l, r+w*8+1.0)
    oval('s_cinder', x, y, .052, l, r+w*8+.29)
    # Straight sprint extension adjacent to the tribune.
    rect('s_cinder', x+14, y+r+4*w, .054, 2*l+29, 8*w+.58)
    for i in range(1,8,2):
        lane('s_rubber', x, y, .061, l, r+(i+.5)*w, w)
        rect('s_rubber', x+l+14.2, y+r+(i+.5)*w, .061, 28.4, w)
    for i in range(9):
        lane('s_chalk', x, y, .076, l, r+i*w, .070 if i else .11)
        rect('s_chalk', x+l+14.2, y+r+i*w, .076, 28.4, .07)
    for d in (0,100,110):
        rect('s_chalk', x-l+d, y+r+4*w, .076, .095, 8*w)
    for i in range(8):
        rr = r + i*w
        digit(i+1, x-l+1.5, y+rr+w/2, .076)
        # Individual 400-m start lines along the first bend.
        angle = pi/2 + 2*pi*(i*w-.1)/(rr+.2) if i else pi/2
        if i:
            arc('s_chalk', x-l, y, .076, rr+w/2, w, angle-.00135, angle+.00135, 1)
        for j in range(1,10):
            rect('s_relay', x-l+10*j, y+rr+.175, .077, .09, .27)
            rect('s_relay', x-l+10*j, y-rr-.175, .077, .09, .27)
    # Outer drains and pale inner kerb along both sideline runs.
    for side in (-1,1):
        rect('s_steel', x, y+side*(r+w*8+.42), .068, 2*l, .16)
        box('s_chalk', x, y+side*(r-.075), .093, 2*l, .13, .086)
    group('足球场 · 草坪与球门')
    for j in range(20):
        rect(('s_pitch','s_pitch2')[j%2], x-52.5+(j+.5)*5.25, y, .067, 5.25,68)
    rim('s_pitchline', x, y, .082, 105, 68, .122)
    rect('s_pitchline', x, y, .082, .122, 68)
    arc('s_pitchline', x, y, .082, 9.15, .122, n=80)
    disc('s_pitchline', x, y, .082, .19)
    for s in (-1,1):
        gx = x + s*52.5
        for a,b in ((16.5,40.32),(5.5,18.32)):
            for t in (-1,1):
                rect('s_pitchline', gx-s*a/2, y+t*b/2, .082, a,.122)
            rect('s_pitchline', gx-s*a, y,.082,.122,b)
        angle = pi if s > 0 else 0
        da = acos(5.5/9.15)
        arc('s_pitchline', gx-s*11,y,.082,9.15,.122,angle-da,angle+da,36)
        disc('s_pitchline', gx-s*11,y,.082,.17)
        goal(gx,y,s,0,7.32,2.44,1.95)
        for t in (-1,1):
            a = pi if s > 0 else 0
            if s*t < 0:
                a -= pi/2
            arc('s_pitchline', gx, y+34*t, .082, 1, .122, a, a+pi/2, 12)
            goal(x+t*22,y+33.4*s,0,s,3.2,1.88,1.1)
    # Additional court visible inside the bend nearest to the school gate.
    rim('s_faded',x+63,y,.071,10.97,23.77,.082)
    rim('s_faded',x+63,y,.071,8.23,23.77,.071)
    for side in (-1,1):
        rect('s_faded',x+63,y+side*6.4,.071,8.23,.073)
    rect('s_faded',x+63,y,.071,.07,12.8)


def goal(x, y, sx, sy, w, h, depth):
    def p(a,b,z):
        return (x+a*sx-b*sy,y+a*sy+b*sx,.072+z)
    for side in (-1,1):
        b = w*side/2
        beam('s_chalk',p(0,b,0),p(0,b,h),.06,8)
        beam('s_chalk',p(0,b,h),p(depth,b,h*.68),.041,6)
        beam('s_chalk',p(depth,b,0),p(depth,b,h*.68),.039,6)
        beam('s_chalk',p(0,b,.04),p(depth,b,.04),.037,6)
        if sx:
            block(x+depth*sx/2,y+b*sx,depth,.14)
        else:
            block(x-b*sy,y+depth*sy/2,.14,depth)
    beam('s_chalk',p(0,-w/2,h),p(0,w/2,h),.06,10)
    for ht in (.04,h*.68):
        beam('s_chalk',p(depth,-w/2,ht),p(depth,w/2,ht),.042,6)
    net('s_cord',p(depth,-w/2,0),p(depth,w/2,0),.1,h*.68+.071,.18,.009)
    if sx:
        block(x+depth*sx,y,.09,w)
    else:
        block(x,y+depth*sy,w,.09)


def basket(x, y, side):
    # x indicates the baseline. Towers are outside the painted area.
    post, board = x+1.17*side, x-1.2*side
    front = board-side*.053
    ring = x-side*1.575
    box('s_green',post,y,.115,.43,.44,.12)
    box('s_green',post,y,2.02,.21,.21,3.88)
    block(post,y,.39,.39)
    for dz, m in ((.96,'s_relay'),(1.135,'s_red'),(1.32,'s_relay')):
        box(m,post,y,dz,.217,.217,.085)
    box('s_green',(post+board)/2,y,3.91,abs(post-board),.135,.13)
    for t in (-1,1):
        beam('s_green',(post,y,3.02),(board,y+t*.62,3.84),.04,6)
        beam('s_green',(post,y,3.9),(board,y+t*.62,3.15),.032,6)
    # Grey-green toughened board, target square, edge rubber and support.
    box('s_board',board,y,3.54,.065,1.8,1.05)
    for s in (-1,1):
        box('s_green',board,y+s*.89,3.54,.083,.05,1.07)
        box('s_green',board,y,3.54+s*.522,.085,1.82,.05)
        box('s_chalk',front,y+s*.29,3.36,.025,.044,.46)
        box('s_chalk',front,y,3.36+s*.21,.027,.62,.04)
    box('s_orange',board-side*.09,y,3.095,.17,.16,.04)
    verts, faces = [], []
    segments = 18
    for i in range(segments):
        a = 2*pi*i/segments
        for j in range(5):
            b = j*2*pi/5
            rad = .225+.016*cos(b)
            verts.append((ring+rad*cos(a), y+rad*sin(a), 3.12+.016*sin(b)))
            k = i*5
            l = (i+1)%segments*5
            faces.append((k+j,l+j,l+(j+1)%5,k+(j+1)%5))
    mesh('s_orange', verts, faces, True)
    # Interlaced loose net, narrowing to a small outlet.
    verts, faces = [], []
    for i in range(9):
        a = 2*pi*i/9
        for t in (-1,1):
            k = len(verts)
            for r, z, u in ((.22,3.12,0),(.132,2.76,0),(.132,2.76,.066),(.22,3.12,.046)):
                b = a+u+(t*.82 if z<3 else 0)
                verts.append((ring+r*cos(b),y+r*sin(b),z))
            faces.extend(((k,k+1,k+2,k+3),(k+3,k+2,k+1,k)))
    mesh('s_chalk',verts,faces)


def basketball(x, y):
    z = .088
    rect('s_court',x,y,.063,30.65,16.52)
    rim('s_chalk',x,y,z,28,15)
    rect('s_chalk',x,y,z,.067,15.3)
    disc('s_red',x,y,.074,1.8)
    arc('s_chalk',x,y,z,1.8,.066,n=40)
    for s in (-1,1):
        bx, angle = x+s*14, pi if s>0 else 0
        basket(bx,y,s)
        rect('s_red',bx-s*2.9,y,.074,5.8,4.9)
        rect('s_chalk',bx-s*5.8,y,z,.066,4.94)
        arc('s_chalk',bx-s*5.8,y,z,1.8,.066,n=40)
        da = acos(sqrt(6.75**2-6.6**2)/6.75)
        arc('s_chalk',bx-s*1.575,y,z,6.75,.07,angle-da,angle+da,44)
        arc('s_chalk',bx-s*1.575,y,z,1.25,.06,angle-pi/2,angle+pi/2,18)
        for t in (-1,1):
            rect('s_chalk',bx-s*2.9,y+t*2.45,z,5.8,.066)
            line = 1.575+sqrt(6.75**2-6.6**2)
            rect('s_chalk',bx-s*line/2,y+t*6.6,z,line,.066)
            for d in (1.75,2.6,3.0,3.9,4.8):
                rect('s_chalk',bx-s*d,y+t*2.55,z,.058,.18)


def doubles_court(x, y, volley):
    l, w, top, h = (18,9,2.49,1.0) if volley else (13.4,6.1,1.61,.76)
    rect('s_netplay',x,y,.067,l+3.4,w+3.5)
    rim('s_chalk',x,y,.081,l,w,.067)
    rect('s_chalk',x,y,.081,.06,w)
    for s in (-1,1):
        rect('s_chalk',x+s*(3 if volley else 1.98),y,.081,.062,w)
        if not volley:
            rect('s_chalk',x+s*(l/2-.76),y,.081,.06,w)
            rect('s_chalk',x,y+s*(w/2-.46),.081,l,.06)
            rect('s_chalk',x+s*(l/2+1.98)/2,y,.081,l/2-1.98,.06)
        py = y+s*(w/2+.65)
        cyl('s_rail', x,py,top/2+.07,.057,top+.035,8)
        cyl('s_rail', x,py,.158,.13,.18,8)
        block(x,py,.17,.17)
    net('s_net', (x,y-w/2-.35),(x,y+w/2+.35),top-h,top,.125,.011)
    box('s_chalk',x,y,top,.035,w+1.32,.069)
    box('s_net',x,y,top-h,.02,w+.71,.035)
    block(x,y,.12,w+1.25)


def table(x, y):
    for s in (-1,1):
        box('s_rail',x+s*.89,y,.427,.115,1.04,.695)
        box('s_blue',x+s*.89,y,.127,.28,1.32,.105)
        box('s_chalk',x+s*1.36,y,.841,.024,1.52,.007)
        box('s_chalk',x,y+s*.75,.841,2.74,.025,.007)
    box('s_blue',x,y,.788,2.74,1.525,.102)
    box('s_chalk',x,y,.841,2.74,.014,.007)
    box('s_net',x,y,.915,.028,1.79,.155)
    box('s_chalk',x,y,.99,.031,1.8,.013)
    block(x,y,2.74,1.54)


def guardrail(x, y, base, length):
    for z in (.52,.98):
        box('s_steel',x,y,base+z,length,.063,.064)
    n = ceil(length/2.3)
    for i in range(n+1):
        box('white',x+length*(i/n-.5),y,base+.51,.12,.12,1.02)


def tribune(x):
    # At 16 s in the supplied film the back elevation has two runs of narrow
    # service windows around the raised central backdrop. At 32 s its front
    # is an open deck flanked by concrete risers, without a continuous roof.
    group('运动场 · 主席台和阶梯看台')
    y, deck = 63.47, 2.98
    rect('s_walk',x,y,.042,154,10.54)
    for side in (-1,1):
        center = x+side*47.25
        box('s_concrete',center,y,1.48,55.8,9.34,2.96)
        box('white',center,y,2.88,56.04,9.52,.2)
        box('s_band',center,58.769,.25,55.8,.111,.5)
        block(center,y,55.8,9.34)
        for j in range(14):
            bx = center+(j-6.5)*3.95
            for f in (-1,1):
                by=y+f*4.685
                box('white',bx-1.90,by,1.41,.18,.135,2.79)
                box('white',bx,by,2.16,2.56,.096,1.09)
                box('glass',bx,by+.064*f,2.16,2.41,.058,.89)
                for dist in (-.62,0,.62):
                    box('cream',bx+dist,by+.104*f,2.16,.059,.049,.89)
                box('cream',bx,by+.105*f,2.32,2.41,.05,.057)
                if j in (1,6,11):
                    box('white',bx-1.93,by+.067*f,1.14,1.25,.097,2.24)
                    box('s_door',bx-1.93,by+.132*f,1.117,1.093,.06,2.108)
                    box('steel',bx-1.59,by+.178*f,1.1,.054,.046,.29)
        for row in range(10):
            cy = 60.44+row*.765
            h = .33*(row+1)
            # Four seating blocks divided by narrow intermediate half-risers.
            for j in range(4):
                cx = center+(j-1.5)*13.9
                box('s_concrete',cx,cy,deck+h/2,12.56,.764,h)
                box('s_step' if (row+j)%3 else 's_step2',cx,cy,deck+h-.025,12.59,.789,.063)
            for j in range(5):
                cx = center+(j-2)*13.9
                if j in (0,4):
                    cx += .32 if j==0 else -.32
                for k in (-1,1):
                    hh = h-(.165 if k<0 else 0)
                    box('s_step2',cx,cy+k*.19125,deck+hh/2,.65 if j in (0,4) else 1.34,.3825,hh)
        guardrail(center,67.99,deck+3.3,55.8)
        guardrail(center,58.87,deck,55.8)
        for sign_x in (-1,1):
            cx = center+27.76*sign_x
            for dz in (.55,1.0):
                beam('s_steel',(cx,59.55,deck+dz),(cx,68,deck+3.3+dz),.043,7)
            for i in range(6):
                box('white',cx,59.55+i*1.69,deck+i*.66+.511,.126,.126,1.055)
        # Stairs rise from the track side to the central gallery.
        for k in range(18):
            h = deck*(k+1)/18
            box('s_step2',x+side*18.42,58.87+k*.328,h/2,1.73,.328,h)
        box('s_concrete',x+side*18.42,66.368,deck/2,1.73,3.54,deck)
        block(x+side*18.42,63.47,1.73,9.36)
        for xx in (17.6,19.22):
            px=x+side*xx
            beam('s_steel',(px,58.87,1.07),(px,64.44,deck+.9),.046,8)
            for j in range(5):
                box('s_steel',px,58.87+j*1.39,.613+j*.702,.074,.074,.9)
    box('s_band',x,y,1.43,35.08,9.44,2.86)
    box('white',x,y,2.86,35.35,9.78,.24)
    box('s_step2',x,y,2.99,35.11,9.59,.043)
    block(x,y,35.08,9.44)
    # Light facade, contrasting red service doors and inset brick panels.
    box('tile',x,67.80,6.57,35.08,.69,7.34)
    for i in range(9):
        px = x+(i-4)*4.35
        box('white',px,67.77,5.15,.37,1.04,10.30)
        box('white',px,58.743,1.4,.33,.27,2.8)
    for i in range(8):
        px = x+(i-3.5)*4.35
        box('wood',px,68.21,1.22,1.62,.10,2.39)
        box('s_door',px,68.269,1.21,1.45,.044,2.33)
        box('steel',px,68.31,1.21,.04,.073,2.33)
        box('glass',px,58.728,1.48,3.37,.079,1.66)
        box('steel',px,58.68,1.48,.079,.074,1.66)
        box('glass',px,68.173,3.58,2.76,.08,.86)
        box('cream',px,68.222,3.58,.082,.09,.89)
        if i in (2,3,4,5):
            box('roof',px,68.79,2.59,2.41,1.43,.133)
            for side in (-1,1):
                beam('steel',(px+side,68.2,2.06),(px+side,69.31,2.53),.035,6)
    for h in (4.22,7.21,10.21):
        box('white',x,67.79,h,35.41,.95,.24)
    guardrail(x,58.87,deck,35.08)


def fence(a, b):
    dx, dy = b[0]-a[0], b[1]-a[1]
    cx, cy = a[0]+dx/2, a[1]+dy/2
    width, depth = abs(dx)+.09, abs(dy)+.09
    count = ceil(hypot(dx,dy)/3.5)
    for i in range(count+1):
        box('s_rail',a[0]+dx*i/count,a[1]+dy*i/count,1.97,.093,.093,3.94)
    for z in (.21,3.9):
        box('s_rail',cx,cy,z,width,depth,.083)
    net('s_net',a,b,.22,3.88,.27,.009)
    block(cx,cy,width,depth)


def courts():
    group('运动场 · 红绿塑胶篮球场')
    rect('s_red',-282,105,.043,127.8,73.2)
    for i in range(4):
        for j in range(4):
            cx, cy = -329.75+i*31.5, 79.35+j*17.56
            basketball(cx,cy)
            if i == 0:
                # Shared badminton markings visible on the far end courts.
                for s in (-1,1):
                    x = cx+s*4.22
                    rim('s_yellow',x,cy,.097,6.1,13.4,.05)
                    rim('s_yellow',x,cy,.097,5.18,11.88,.05)
                    for t in (-1,1):
                        rect('s_yellow',x,cy+t*1.98,.097,6.1,.05)
                        rect('s_yellow',x,cy+t*4.34,.097,.05,4.72)
    group('运动场 · 排球 羽毛球 乒乓球')
    rect('s_multicourt',-184.38,105,.052,68.97,72.91)
    for x in (-202.84,-172.95):
        for y in (114.56,131.8):
            doubles_court(x,y,True)
    for x in (-205.87,-182.14):
        for y in (79.23,96.3):
            doubles_court(x,y,False)
    for x in (-164.37,-155.88):
        for j in range(8):
            table(x,73.04+j*4.13)
    group('运动场 · 护网与器材室')
    for x0,x1 in ((-345.73,-315.76),(-311.99,-284.14),(-279.88,-253.06),
                  (-248.36,-220.98),(-215.71,-189.26),(-185.02,-153.99)):
        fence((x0,141.22),(x1,141.22))
    for y0,y1 in ((69.17,74.18),(77.66,103.4),(107.02,137.43)):
        fence((-218.86,y0),(-218.86,y1))
    for y0,y1 in ((69.22,74.65),(78.72,103.42),(125.9,137.38)):
        fence((-150.67,y0),(-150.67,y1))
    fence((-218.86,105.13),(-189.25,105.13))
    fence((-185.03,105.13),(-153.96,105.13))
    # West perimeter wall, school motto facing into the playing area.
    box('white',-346.0,105.04,1.69,.34,72.62,3.38)
    box('roof',-346.0,105.04,3.38,.48,72.7,.124)
    box('s_band',-345.79,105.04,.24,.12,72.62,.47)
    for j in range(13):
        box('white',-345.81,69.28+5.96*j,1.67,.085,.26,3.34)
    sign('red','每天锻炼一小时',-345.74,87.35,1.93,28.0,1.82,pi/2)
    sign('red','健康生活一辈子',-345.74,122.48,1.93,28.0,1.82,pi/2)
    block(-346,105.04,.46,72.62)
    box('s_concrete',-152.61,116.25,2.66,4.68,18.52,5.32)
    box('white',-152.61,116.25,5.36,4.93,18.78,.21)
    box('s_step2',-152.61,116.25,5.49,4.75,18.53,.07)
    block(-152.61,116.25,4.68,18.52)
    for i in range(6):
        box('white',-154.99,107.16+3.62*i,2.63,.19,.19,5.26)
    for i in range(5):
        y = 108.95+3.62*i
        box('glass',-154.977,y,4.41,.10,1.14,.38)
        box('roof',-155.14,y,4.64,.46,1.34,.086)
        box('dark',-154.982,y,.82,.1,.93,1.05 if i!=4 else 1.60)
    box('s_door',-152.61,106.941,1.32,1.64,.14,2.6)


def build():
    for m, color in {
        'lawn':'#93a764', 'pitch':'#8eae54', 'pitch2':'#92b45c', 'pitchline':'#d6dbac',
        'chalk':'#f9f7e9', 'faded':'#c6928d', 'relay':'#f9cd59', 'yellow':'#f6e49f',
        'walk':'#a9b1a3', 'cinder':'#973744', 'rubber':'#a13d48',
        'red':'#c95152', 'court':'#56a374', 'multicourt':'#699f80', 'netplay':'#ce6366',
        'concrete':'#c1c7cc', 'band':'#839198', 'step':'#b2b4b1', 'step2':'#aaadae',
        'cord':'#e1e3d6', 'net':'#27423b', 'door':'#84413e'
    }.items():
        mat('s_'+m,color,.84)
    for m, color in {
        'green':'#18724a', 'rail':'#2b6352', 'orange':'#f47a29', 'steel':'#a0acb8',
        'board':'#a1bcc1', 'blue':'#377db1'
    }.items():
        mat('s_'+m,color,.36,.23)
    track(-250.4,11.0)
    tribune(-250.4)
    courts()
