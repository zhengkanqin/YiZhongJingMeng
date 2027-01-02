"""Wisdom Lake. Artist coordinates in metres, north is Unreal +X."""
from math import pi, tau, cos, sin
from random import Random
import numpy as np


def water_maps(n=1024):
    # Periodic wave bands with a prevailing wind. The stochastic spectrum prevents
    # isolated sine crests and the gradient stays continuous across mip edges.
    rand = np.random.default_rng(345)
    k = np.fft.fftfreq(n) * n
    x, y = np.meshgrid(k, k)
    def field(a, b, angle):
        u, v = x*cos(angle)+y*sin(angle), y*cos(angle)-x*sin(angle)
        freq = (u/a)**2 + (v/b)**2
        band = np.fft.fft2(rand.normal(size=(n,n))) * freq * np.exp(-freq)
        f = np.fft.ifft2(band).real
        return f/f.std()
    waves = field(5,15,.46) + .38*field(14,33,.72) + .104*field(44,75,-.32) + .026*field(120,155,.6)
    grad = [np.roll(waves,1,i) - np.roll(waves,-1,i) for i in (1,0)]
    normal = np.stack([grad[0]*.19,grad[1]*.19,np.ones_like(waves)],2)
    normal /= np.linalg.norm(normal,axis=2,keepdims=True)
    # Broad cloud-like patches and short glints, independent of flow direction.
    silt = field(2,3,.2)*.021 + waves*.011
    albedo = np.stack([.66+silt, .716+silt, .742+silt], 2)
    pixels = lambda a: np.round(np.clip(a,0,1)*255).astype('uint8')
    return pixels(albedo), pixels(normal*.5+.5)


def edge(i, r=1.):
    a = tau*i/96
    c,s = cos(a),sin(a)
    k = (abs(s)**3.6+abs(c)**3.6)**(-1/3.6)
    return 81.4+35*r*k*c+1.24*sin(6*a), 248.7+34*r*k*s+1.61*cos(5*a)


def surface():
    # The last ring overlaps the sloping stone bank just below its waterline.
    # Concentric interpolation from the real outline avoids folding at the centre.
    points,colors,faces = [(248.7,81.4,.063)],[(.008,.057,.068)],[]
    for r in (.38,.65,.795,.87,.92,.959,.983,.995,1.006):
        n=len(points)
        for i in range(96):
            x,y=edge(i)
            points.append((248.7+(y-248.7)*r,81.4+(x-81.4)*r,.063))
            shade=1+(.085*sin(i*tau*13/96)+.12*cos(i*tau*7/96))*r
            shallow=np.clip((r-.71)/.28,0,1)**1.7
            colors.append(np.array([.009+.053*shallow,.062+.114*shallow,.078+.043*shallow])*shade)
            a=n+i
            b=n+(i+1)%96
            if n==1: faces.append((0,a,b))
            else: faces.extend(((a-96,a,b),(a-96,b,b-96)))
    p=np.array(points)
    return [(p,np.tile([0.,0.,1.],(len(p),1)),(p[:,[1,0]]-[81.4,248.7])/9.6,np.array(colors),np.array(faces))]


def bank(sections):
    from kit import group, mesh, sphere
    import CampusRevision as rev
    group('LakeBank')
    rng=Random(6187)
    rev.colors.update({'bank':('slab','8c8476'),'quartz':('vein','bdb099'),
                       'shale':('slab','746e67'),'mica':('grain','999587'),
                       'river':('vein','868583'),'moss':('grain','6e704f')})
    def rock(i,r,w,d,h,n):
        x,y=edge(i,r)
        a=i*tau/96+rng.uniform(-.36,.36)
        points,faces=sphere(n)
        q=[]
        def shaped(v):return np.sign(v)*abs(v)**.816
        for u,v,t in points:
            b=1.+.105*sin(3*u+8*v+2*t)+.045*cos(8*u+2*v-3*t)
            l=w*shaped(u)*b
            f=d*shaped(v)*b
            z=.041+max(0,r-1.)*8.12 + h*(shaped(t)*b+.15*u-.13*v)
            q.append((x+l*cos(a)-f*sin(a),y+l*sin(a)+f*cos(a),z))
        mesh(rng.choice(('shale','quartz','river','mica','river','moss')),q,faces,True)
    for i in range(96):
        p=[(*edge(j,r),z) for j in (i,i+1) for r,z in ((1.,.047),(1.04,.39),(1.04,.12))]
        mesh('bank',p,[(0,1,4,3),(1,2,5,4)])
        # Keep the walk open and leave a clear sightline to the boat.
        if i!=13:
            rock(i,1.015,rng.uniform(.415,.78),rng.uniform(.51,1.18),rng.uniform(.256,.568),16)
        for _ in range(8):
            a=i+rng.random()
            r=rng.uniform(1.002,1.035)
            w=rng.uniform(.09,.284)
            rock(a,r,w,w*rng.uniform(.8,1.65),w*rng.uniform(.52,1.06),9)
    rev.materialize('LakeBank',{},None,None,sections)


def boat(x,y,z,length,angle):
    from kit import mesh
    def tip(u,v,h):
        return x+length*(u*cos(angle)-v*sin(angle)),y+length*(u*sin(angle)+v*cos(angle)),z+length*h
    for s in (-1,1):
        a,b=tip(-.5,0,.2),tip(.5,0,.2)
        c,d=tip(.26,.088*s,0),tip(-.26,.088*s,0)
        e=tip(0,.146*s,.147)
        mesh('vermillion',[a,d,e,c,b],[(0,1,2),(1,3,2),(2,3,4)])
        mesh('paperfold',[a,e,b,tip(0,.015*s,.114)],[(0,1,3),(1,2,3)])
        mesh('redink',[tip(-.227,.08*s,.122),tip(.227,.08*s,.122),tip(0,0,.373)],[(0,1,2)])
    mesh('vermillion',[tip(i*.227,.08*j,.122) for i,j in ((1,1),(-1,1),(-1,-1),(1,-1))]+[tip(0,0,.373)],[(0,1,4),(2,3,4)])


def garden():
    from kit import group,mesh,beam,ball
    group('LakeGarden')
    rng=Random(129)
    # A single folded paper boat just beyond the rocks at the map arrival point.
    boat(107.35,276.35,.057,.58,-.55)
    for i in (2,6,10,11.6,13.9,15,22,23,26,33,35,40,44,48,49,52,60,64,65,72,77,79,85,90):
        for j in range(rng.randint(6,16)):
            x,y=edge(i+rng.uniform(-.55,.55),rng.uniform(.925,.993))
            r=rng.uniform(.103,.234)
            a=rng.uniform(0,tau)
            z=.079+rng.random()*.017
            rim=[(x+r*cos(a+b),y+r*sin(a+b),z+.007*cos(b*4)+.006*sin(b*3)) for b in np.linspace(.16,tau-.16,18)]
            mesh(rng.choice(('privet','boxwood','grove')),[(x,y,z-.011)]+rim,[(0,k,k+1) for k in range(1,18)],True)
            if j%7:continue
            # Two whorls of pointed petals cupping the seed head.
            for h in (0,1):
                for k in range(7):
                    a=(k+h*.5)*tau/7
                    u,v=.067*cos(a),.067*sin(a)
                    mesh('flowerwhite' if h else 'petal',[(x,y,z+.01),(x+.52*u-.26*v,y+.52*v+.26*u,z+.029),
                        (x+u*(1.25-h*.47),y+v*(1.25-h*.47),z+.056+h*.039),
                        (x+.52*u+.26*v,y+.52*v-.26*u,z+.029),(x+u*.6,y+v*.6,z+.018+h*.011)],
                        [(0,4,1),(1,4,2),(2,4,3),(3,4,0)],True)
            ball('flowerorange',x,y,z+.036,.03,.03,.031,8)
        for _ in range(8):
            x,y=edge(i+rng.uniform(-.53,.53),rng.uniform(.985,1.008))
            h=rng.uniform(.31,.91)
            for j in range(9):
                a=rng.uniform(0,tau)
                u,v=cos(a),sin(a)
                t=rng.uniform(.2,.55)
                blade=[]
                for q in [0,.37,.68,.91,1]:
                    for w in [-.021,.021]:
                        blade.append((x+u*t*q*q-v*w*(1-q),y+v*t*q*q+u*w*(1-q),.055+h*(q-.83*q**3*t)))
                mesh(rng.choice(('reed','privet','boxwood')),blade,[(0,1,3,2),(2,3,5,4),(4,5,7,6),(6,7,8)],True)
            if rng.random()>.52:
                beam('reed',(x,y,.05),(x+.052,y,h+.26),.006,6)
                beam('umber',(x+.044,y,h+.1),(x+.052,y,h+.25),.017,8)


def ring(key,x,y,z,r,thickness,depth,n=96):
    """Turn a rectangular profile around the axis of the viewing window."""
    from kit import mesh,circle
    p=[(x+u*d,y+v,z+w*d) for u,w in circle(n)
       for d,v in ((r,-depth/2),(r+thickness,-depth/2),(r+thickness,depth/2),(r,depth/2))]
    faces=[]
    for i in range(n):
        for j in range(4):
            a,b=4*i+j,4*i+(j+1)%4
            faces.append((a,b,(b+4)%(4*n),(a+4)%(4*n)))
    mesh(key,p,faces)


def study():
    from kit import box,cyl,beam,mesh,ball,group,circle
    from CampusRevision import carved
    group('LakeStudy')
    rng=Random(99113)
    # Sealed foundations. The closed back of the porthole is a moving, luminous
    # deep-water view. An annular reveals wall meets the round aperture exactly.
    box('night',0,0,-.134,10.48,12.46,.24)
    box('night',0,0,5.78,10.48,12.46,.36)
    box('night',0,-6.11,2.8,10.42,.22,5.64)
    for s in (-1,1):
        box('night',5.1*s,0,2.8,.2,12.31,5.62)
        box('jade',s*3.90,5.72,2.8,2.24,.24,5.61)
    for x in range(-5,5):
        for y in range(-6,6):
            box(rng.choice(('lakefloor','lakefloor','lakegrey')),x+.5,y+.5,-.01,.996,.996,.02)
    for s in (-1,1):
        for offset,width in ((1.57,.021),(1.66,.045),(4.09,.035)):
            box('bronze',s*offset,-.04,.003,width,11.85,.006)
        for y in (-5.54,-3.12,-.37,2.38,5.24):
            box('deepwood',4.69*s,y,2.8,.61,.39,5.616)
            for z,w,h in ((.24,.78,.48),(.548,.74,.08),(4.59,.73,.085),(4.84,.85,.38)):
                box('bronze' if h<.1 else 'teak',4.68*s,y,z,w,w*.71,h)
            box('goldlight',4.37*s,y,2.56,.037,.035,3.69)
            for k in range(3):
                box('darkedge',s*(4.16-k*.33),y,4.98+.18*k,.55,.33-.016*k,.24)
            if s>0:
                box('deepwood',0,y,5.39,9.56,.37,.42)
                box('bronze',0,y,5.166,8.64,.278,.041)
                box('goldlight',0,y,5.139,8.16,.029,.016)
        for idx,y in enumerate((-4.32,-1.745,1.005,3.81)):
            width=(1.93,2.3,2.3,2.4)[idx]
            box('deepwood',s*4.92,y,2.04,.095,width,4.094)
            for side in (-1,1):
                box('teak',s*4.693,y+side*(width-.045)*.5,2.05,.416,.057,4.09)
            for row in range(9):
                z=.384+row*.45
                box('umber',s*4.65,y,z,.461,width-.023,.061)
                box('bronze',s*4.415,y,z,.018,width-.06,.018)
                if row==8:break
                # Clothbound books with foil bands and occasional gaps.
                b=-width*.5+.09
                while b<width*.5-.2:
                    w=rng.uniform(.053,.119)
                    h=rng.uniform(.24,.36)
                    col=rng.choice(('library','bookred','bookblue','bookgreen','wash','peach','umber','chalk'))
                    dx=rng.uniform(4.607,4.677)
                    box(col,s*dx,y+b+w/2,z+.032+h/2,.296,w,h)
                    if rng.random()<.42:
                        for t in (.15,.77):
                            box('bronze',s*(dx-.151),y+b+w/2,z+.032+h*t,.008,w*.88,.014)
                    b+=w+.007+(.135 if rng.random()<.081 else 0)
            box('goldlight',s*4.413,y,3.95,.013,width-.085,.025)
        # Ribbed pendant lanterns, warm pools against the cooler water.
        for y in (-4.26,-1.69,1.025,3.88):
            x=s*3.172
            cyl('bronze',x,y,4.77,.017,1.65)
            cyl('bronze',x,y,3.89,.22,.154,24,.105)
            cyl('goldlight',x,y,3.517,.176,.598,24)
            for u,v in circle(8):
                cyl('bronze',x+u*.177,y+v*.177,3.523,.0095,.636,6)
            cyl('bronze',x,y,3.178,.151,.091,24,.211)
            ball('bronze',x,y,3.101,.065,.065,.062,12)

    # Cast-brass clock. Rays and caustics move behind the physical hour marks.
    z=2.8
    p=[]
    for u,v in circle(128):
        d=2.801/max(abs(u),abs(v))
        p.extend(((2.3*u,5.59,z+2.3*v),(u*d,5.59,z+v*d)))
    mesh('jade',p,[(i,i+1,(i+3)%256,(i+2)%256) for i in range(0,256,2)])
    box('depth',0,6.077,z,10.3,.152,5.69)
    for key,y,r,t,d in (('deepwood',5.682,2.243,.231,.63),('bronze',5.334,2.36,.068,.085),
                       ('goldlight',5.31,2.302,.021,.033),('bronze',5.39,2.17,.094,.15),
                       ('pearl',5.54,2.106,.024,.038),('bronze',5.525,1.792,.02,.031)):
        ring(key,0,y,z,r,t,d,128)
    for i in range(60):
        a=i*tau/60
        for key,r,w,l,y in (('bronze',2.027,.045,.149,5.383),('goldlight',1.94,.066,.285,5.313)):
            if key=='goldlight' and i%5:continue
            box(key,r*sin(a),y,z+r*cos(a),w,.07,l,-a)
        if i%3==0:ball('bronze',2.33*sin(a),5.322,z+2.33*cos(a),.035,.042,.035,10)
    # The last bell, frozen at 17:40.
    for minutes,length,width in ((40,1.625,.035),(28.333,1.045,.059)):
        a=tau*minutes/60
        p=lambda r:(r*sin(a),5.229,z+r*cos(a))
        beam('bronze',p(-.283),p(length),width*1.65,12,width*.57)
        beam('goldlight',(0,5.155,z),(length*sin(a),5.201,z+length*cos(a)),width*.57,9,.008)
    beam('bronze',(0,5.1,z),(0,5.34,z),.135,32)
    ball('goldlight',0,5.086,z,.079,.051,.079,20)
    # Fish silhouettes at different depths between glass and dial.
    for i in range(29):
        x=rng.uniform(-1.73,1.62)
        h=z+.413*sin(x*2.1)+rng.uniform(-.47,.42)+.42
        y=rng.uniform(5.71,5.92)
        r=rng.uniform(.046,.159)
        tone=rng.choice(('koi','koi','carp','fry'))
        ball(tone,x,y,h,r,.18*r,.35*r,12)
        mesh(tone,[(x-.73*r,y,h),(x-1.37*r,y,h+.56*r),(x-1.33*r,y,h-.48*r)],[(0,1,2)])
        mesh(tone,[(x-.42*r,y,h+.14*r),(x-.55*r,y,h+.58*r),(x+.22*r,y,h+.21*r)],[(0,1,2)])
        ball('fry',x+.62*r,y-.163*r,h+.095*r,.064*r,.036*r,.062*r,8)
    # Writing table with bevelled skirt, brass pulls, an open letter and a lamp.
    for s in (-1,1):
        for t in (-1,1):
            x,y=s*.99,1.04+t*.407
            cyl('deepwood',x,y,.42,.051,.836,12,.078)
            for h in (.086,.6,.74):cyl('bronze',x,y,h,.083,.036,16)
        box('deepwood',s*.756,1.04,.704,.59,.827,.246)
        box('teak',s*.756,.613,.704,.548,.044,.194)
        ball('bronze',s*.756,.571,.704,.037,.04,.037,12)
        beam('bronze',(s*.99,.649,.276),(s*.99,1.429,.276),.022,10)
    box('deepwood',0,1.04,.798,2.254,.989,.097)
    box('bronze',0,1.04,.849,2.373,1.101,.025)
    box('teak',0,1.04,.888,2.42,1.139,.058)
    box('library',0,.983,.921,1.195,.744,.011)
    for i in range(5):
        box(('bookred','library','wash','teak','bookblue')[i],.861,1.19,.954+i*.075,.354,.469,.073,i*.069)
        box('pages',.861,1.18,.954+i*.075,.32,.47,.052,i*.069)
    for i in range(2):
        box('pages',.029*i,1.121,.931+i*.006,.54,.478,.005,.024*i)
    boat(0,1.056,.94,.449,.092)
    cyl('bronze',-.828,1.207,.94,.157,.044,32,.127)
    cyl('bronze',-.828,1.207,1.178,.022,.446,16)
    cyl('goldlight',-.828,1.207,1.49,.224,.257,32,.129)
    for h,r in ((1.357,.231),(1.624,.136)):cyl('bronze',-.828,1.207,h,r,.023,32)
    box('bronze',0,.56,.745,.889,.061,.198)
    box('deepwood',0,.524,.745,.849,.027,.173)
    for i,ch in enumerate('致未来的你'):
        carved(ch,(i-2)*.149,.509,.745,.102,.117,depth=.009,front='goldlight',side='bronze',family='simkai.ttf')
    # Corresponding portal on the inside, readily visible upon turning around.
    box('deepwood',0,-5.84,1.647,2.594,.29,3.308)
    box('jade',0,-5.67,1.618,2.228,.071,3.106)
    for s in (-1,1):
        box('bronze',s*1.189,-5.635,1.62,.089,.135,3.24)
        box('goldlight',s*1.074,-5.602,1.62,.023,.038,3.135)
    for key,r,t,y in (('bronze',.771,.083,-5.598),('goldlight',.712,.031,-5.571),('bronze',.652,.025,-5.58)):
        ring(key,0,y,1.585,r,t,.092)
    for i,ch in enumerate('返回湖畔'):
        carved(ch,(1.5-i)*.277,-5.616,1.59,.204,.233,pi,.038,'goldlight','bronze','simkai.ttf')


def append(chunk):
    import CampusRevision as rev
    rev.colors.update({
        'night':('Paint','1b292c'),'lakefloor':('marble','537276'),'lakegrey':('marble','455e63'),
        'jade':('grain','214650'),'deepwood':('wood','623826'),'goldlight':('LakeLight','ffbd68'),
        'pearl':('LakeLight','a7e5dc'),'depth':('LakeDepth','ffffff'),'koi':('LakeFish','ff7737'),
        'carp':('LakeFish','fff6c1'),'fry':('LakeFish','12364b'),
        'paperfold':('Paint','fde4b2'),'vermillion':('Paint','f03b22'),'reed':('Paint','838d38'),
        'petal':('Paint','f7afb9')})
    garden()
    chunk('LakeGarden','智慧湖 · 芦苇与睡莲',rev.materialize('LakeGarden',{},None,None),[{}],0,0)
    study()
    chunk('LakeStudy','智慧湖 · 停在放学时的钟',rev.materialize('LakeStudy',{},None,None),
          [rev.transform(81.4,248.7,-9.)],1,3)
