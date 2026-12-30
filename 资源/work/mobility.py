"""Local metre-scale model groups for the walkable campus. Right-handed, front +Y."""
from math import pi,sin,cos,sqrt,atan2
from kit import group, mat, box, cyl, beam, ball, mesh, sign
T=2*pi
def _palette():
    for n,c,r,m in [
        ('body','111820',.23,.71),('gap','070a10',.46,.24),('alloy','818b97',.28,.8),
        ('bright','c4d3da',.19,.78),('silver','e7edef',.32,.58),('dark','252e3a',.27,.61),
        ('glass','263c50',.13,.45),('glow','435c70',.18,.43),('led','efffff',.12,.08),
        ('amber','f39836',.19,.1),('red','ad112a',.21,.23),('tail','ff3746',.18,.15),
        ('tyre','161b20',.9,.01),('belt','272a30',.6,.1),('grain','473934',.68,.02),
        ('aqua','46baba',.24,.34),('ivory','f3e4be',.32,.31),('peach','da6441',.25,.36),
        ('ice','e1f2ef',.19,.37),('plate','2666a2',.34,.27),('green','7fd58a',.42,.17),
        ('skin','e9b696',.7,0),('cheek','cb836e',.73,0),('hair','231c21',.67,0),
        ('navy','1a3051',.75,0),('blue','2165ad',.63,0),('trim','579bee',.72,0),
        ('white','edf3ed',.74,0),('bag','374258',.67,.03),('ochre','e8a152',.72,.04),
        ('shoe','455570',.78,0),('black','1e222e',.73,.01),('wash','657892',.61,.04)
    ]: mat('v_'+n,'#'+c,r,m)
def B(m,x,y,z,w,d,h,a=0):box('v_'+m,x,y,z,w,d,h,a)
def E(m,x,y,z,a,b,c,n=10):ball('v_'+m,x,y,z,a,b,c,n)
def rod(m,a,b,r,n=8):beam('v_'+m,a,b,r,n)
def line(m,pts,r,n=6):
    for a,b in zip(pts,pts[1:]):rod(m,a,b,r,n)
def _sheet(m,rows,flip=False,smooth=True,wrap=False,caps=False):
    w=len(rows[0]); v=[p for row in rows for p in row]; fs=[]
    for j in range(len(rows)-1):
        for i in range(w if wrap else w-1):
            a=j*w+i;b=j*w+(i+1)%w
            fs.append((a,b,b+w,a+w))
    if caps:
        for row,i,ccw in [(rows[0],0,False),(rows[-1],(len(rows)-1)*w,True)]:
            k=len(v); v.append(tuple(sum(p[d] for p in row)/w for d in range(3)))
            for t in range(w):
                a=i+t;b=i+(t+1)%w
                fs.append((k,a,b) if ccw else (k,b,a))
    mesh('v_'+m,v,[tuple(reversed(f)) for f in fs] if flip else fs,smooth)
def _sq(x,e):return (1 if x>=0 else -1)*abs(x)**e
def loft(m,prof,n=16,e=.82):
    # rows z, y-center, half-width, depth-radius, optional x-center
    rows=[]
    for z,y,rx,ry,*x in prof:
        rows.append([((x[0] if x else 0)+rx*_sq(cos(T*i/n),e),y+ry*_sq(sin(T*i/n),e),z) for i in range(n)])
    _sheet(m,rows,wrap=True,caps=True)
def disc(m,x,y,z,prof,n=32):
    _sheet(m,[[(x+a,y+r*cos(T*i/n),z+r*sin(T*i/n)) for i in range(n)] for a,r in prof],wrap=True)
def tire(kind,x,y,r):
    car=kind=='car'; w=.108 if car else .047; rim=.231 if car else .143
    prof=[(-1,rim),(-1.05,r*.87),(-.96,r*.96),(-.76,r),(.76,r),(.96,r*.96),(1.05,r*.87),(1,rim),(-1,rim)]
    disc('tyre',x,y,r,[(a*w,b) for a,b in prof],40)
    for i in [-.49,.49]:
        disc('gap',x,y,r,[((i-.045)*w,r+.001),((i+.045)*w,r+.001)],40)
    rod('belt',(x-.51*w,y,r),(x+.51*w,y,r),rim,24)
    for s in ([1 if x>0 else -1] if car else [-1,1]):
        def ring(m,a,d,rr,r2=None):
            x1=x+s*w*a;x2=x+s*w*(a+d)
            rod(m,(x1,y,r),(x2,y,r),rr,24)
            if r2: rod('belt',(x2-.003,y,r),(x2+.003,y,r),r2,24)
        ring('bright',.52,.51,rim,rim-.019)
        ring('alloy',1.056,.014,rim*.69,rim*.41)
        ring('bright',1.09,.045,rim*.24)
        if car:
            B('red',x+s*.116,y-.128,r,.009,.045,.129)
        for j in range(5):
            a=T*j/5
            for k in [-1,1] if car else [1]:
                p=[(rim*.17,a-.16),(rim*.17,a+.16),(rim*.954,a+.056+k*.205),(rim*.954,a-.062+k*.205)]
                verts=[(x+s*w*t,y+rad*cos(ang),r+rad*sin(ang)) for t in [1.08,1.123] for rad,ang in p]
                fs=[(0,1,2,3),(7,6,5,4),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)]
                mesh('v_'+('bright' if (k==1 or not car) else 'alloy'),verts,fs if s>0 else [f[::-1] for f in fs],False)
        ring('dark',1.14,.028,rim*.141)
def interp(A,y):
    for a,b in zip(A,A[1:]):
        if y<=b[0]:
            t=max(0,(y-a[0])/(b[0]-a[0]))
            return tuple(u+(v-u)*t for u,v in zip(a[1:],b[1:]))
    return A[-1][1:]
def sedan():
    group('car')
    spec=[(-2.36,.722,.837),(-2.32,.817,.876),(-2.21,.887,.912),(-1.98,.912,.946),(-1.47,.928,.974),(-.75,.919,.938),(.22,.912,.909),(1.05,.925,.882),(1.46,.929,.853),(1.82,.915,.814),(2.12,.894,.77),(2.28,.842,.705),(2.34,.78,.665),(2.36,.712,.648)]
    cabs=[(-1.81,.707,.977),(-1.66,.679,1.036),(-1.27,.648,1.236),(-.96,.639,1.373),(-.78,.64,1.428),(-.57,.642,1.446),(-.18,.645,1.455),(.21,.633,1.441),(.37,.628,1.403),(.525,.622,1.326),(.898,.672,1.086),(1.17,.728,.928),(1.229,.732,.868)]
    Y=sorted(set([round(p[0],6) for p in spec+cabs]+[round(s*1.405+.375*cos(pi*i/18),6) for s in [-1,1] for i in range(19)]+[round(s*1.405+.405*t,6) for s in [-1,1] for t in [-1,1]]))
    def car_section(y):
        w,z=interp(spec,y)
        dy=abs(abs(y)-1.405)
        low=.333+sqrt(max(0,.375**2-dy**2)) if dy<=.37501 else .153
        return [(w*frac,y,h) for frac,h in [(0,z+.036),(.526,z+.026),(.77,z+.019),(.855,z),(.907,z-.022),(.967,z-.048),(1,z-.109),(.995,max(z-.168,low+.012)),(.993,low+(z-.165-low)*.37),(.982,low+.014),(.953,low),(.77,low)]]
    # Monocoque shoulders and real wheel-arch cutouts
    B('gap',0,0,.277,1.388,4.57,.251)
    for s in [-1,1]:
        rows=[[(s*x,y,z) for x,y,z in car_section(y)] for y in Y]
        _sheet('body',rows,s<0)
        for j,t in [(0,-1),(-1,1)]:
            pts=rows[j]+[(0,rows[j][0][1],.153)]
            verts=pts+[(s*.369,pts[0][1],.412)]
            faces=[(len(pts),i,(i+1)%len(pts)) for i in range(len(pts))]
            mesh('v_body',verts,faces if s*t>0 else [f[::-1] for f in faces])
        for a in [-1,1]:
            pts=[]
            for i in range(19):
                ang=i*pi/18; y=1.405*a+.375*cos(ang)
                pts.append((s*interp(spec,y)[0]*.98,y,.337+.375*sin(ang)))
            line('dark',pts,.013)
            group('car_'+('F' if a>0 else 'R')+('R' if s>0 else 'L'))
            tire('car',s*.804,1.405*a,.333)
            group('car')
        # Belt crease, sill, door seams, inset pulls
        line('alloy',[(s*.89,-1.02,.191),(s*.905,0,.171),(s*.89,1.02,.191)],.012)
        line('dark',[(s*.901,-1.03,.151),(s*.91,.02,.145),(s*.90,1.03,.151)],.024)
        for y,low in [(-1.335,-.938),(-.176,-.208),(1.017,.974)]:
            w,z=interp(spec,y)
            path=[(s*.957*w,y,z-.048),(s*1.002*w,y,z-.117)]
            if y<-1:
                path.append((s*w,-1.198,.698))
            path+=[(s*interp(spec,low)[0]*.995,low,.376),(s*interp(spec,low)[0]*.987,low,.203)]
            line('gap',path,.005)
        for y in [-1.047,.03]:
            w,z=interp(spec,y)
            E('gap',s*w,y,z-.133,.011,.108,.024)
            E('alloy',s*(w+.006),y,z-.132,.013,.092,.012)
        # Glasshouse, black pillars and polished perimeter
        def side(y,t):
            w,z=interp(spec,y);c,h=interp(cabs,y)
            return (s*((.916*w)*(1-t)+c*t+.015*sin(t*pi)),y,(z-.028)*(1-t)+(h-.012)*t)
        breaks=sorted(set([p[0] for p in cabs]+[-1.382,-1.335,-.202,-.122,.866,1.008]))
        for a,b in zip(breaks,breaks[1:]):
            opaque=a<-1.382 or a>=.866 or (-1.382<=a< -1.335) or (-.202<=a<-.122)
            _sheet('body' if opaque else 'glass',[[side(y,t) for t in [0,.48,1]] for y in [a,b]],s>0)
        line('bright',[side(y,0) for y in breaks],.012)
        line('alloy',[side(y,1) for y in breaks[2:-2]],.013)
        line('dark',[side(.864,0),side(.854,.49),side(.84,1)],.023)
        line('body',[side(-1.369,0),side(-1.359,.48),side(-1.353,1)],.039)
        p=side(.74,.08)
        rod('dark',p,(s*.993,.664,.962),.029)
        E('body',s*1.002,.655,.987,.125,.074,.062,14)
        E('glow',s*1.007,.605,.988,.101,.024,.044)
        rod('led',(s*1.066,.713,.99),(s*1.113,.677,.989),.007)
        # Thin stamped ridges on hood
        line('dark',[(s*.695*w,y,z+.024) for y,w,z in spec if 1.45<=y<=2.28],.008)
    for i,(a,b) in enumerate(zip(cabs,cabs[1:])):
        rows=[[(w*t/6,y,h+.043-.055*(t/6)**2) for t in range(-6,7)] for y,w,h in [a,b]]
        _sheet('glow' if i in [1,2,3,8,9,10] else 'body',rows)
    for s in [-1,1]:
        line('body',[(s*w,y,h-.01) for y,w,h in cabs],.024)
    # Nose, fine grille and wrap-around light signatures
    for s in [-1,1]:
        E('gap',s*.534,2.35,.591,.229,.033,.067)
        line('led',[(s*.323,2.382,.607),(s*.592,2.386,.619),(s*.73,2.376,.623),(s*.865,2.225,.66),(s*.895,2.12,.682)],.014,8)
        for j in range(3):
            B('glow',s*(.45+.072*j),2.382,.575,.061,.011,.039)
            B('led',s*(.45+.072*j),2.39,.58,.045,.008,.025)
        B('gap',s*.64,2.361,.32,.156,.023,.215)
        for j in range(4): B('dark',s*.639,2.376,.252+.039*j,.149,.009,.013)
        line('alloy',[(s*.032,2.379,.18),(s*.455,2.38,.18),(s*.711,2.378,.211),(s*.81,2.31,.223)],.012)
        line('dark',[(s*.432,2.368,.467),(s*.716,2.37,.45),(s*.842,2.291,.431)],.01)
        line('led',[(s*.63,2.382,.411),(s*.706,2.382,.411),(s*.705,2.382,.373)],.009)
        line('red',[(s*.2,-2.367,.732),(s*.527,-2.369,.73),(s*.727,-2.364,.746),(s*.877,-2.22,.769),(s*.914,-1.962,.823)],.048,8)
        line('tail',[(0,-2.383,.756),(s*.533,-2.406,.754),(s*.723,-2.4,.764),(s*.887,-2.242,.799),(s*.927,-1.966,.841)],.014,8)
        B('tail',s*.602,-2.369,.346,.171,.021,.026)
        E('alloy',s*.53,-2.353,.224,.133,.028,.039)
        E('gap',s*.53,-2.369,.224,.117,.027,.031)
    B('gap',0,2.36,.344,1.002,.04,.217)
    for j in range(5):B('dark',0,2.382,.261+j*.04,.975,.008,.019)
    for d,h in [(1,.367),(-1,.503)]:
        B('dark',0,2.381*d,h,.487,.032,.163)
        B('plate',0,2.401*d,h,.446,.011,.135)
        sign('v_white','枝江中学',0,2.411*d,h,.392,.089,pi if d>0 else 0)
        for x in [-.204,.204]:E('silver',x,2.411*d,h,.006,.004,.006,6)
        E('bright',0,2.373*d,h+.221,.061,.014,.023)
def scooter(i):
    name='moto'+str(i)
    p,q,saddle=('aqua','ice','belt') if i==1 else ('ivory','peach','grain')
    group(name)
    # Running boards and belly pan
    loft('dark',[(.115,.043,.107,.303),(.14,.046,.153,.378),(.188,.045,.18,.405)],18,.45)
    loft(p,[(.173,.042,.175,.405),(.194,.041,.185,.412),(.242,.035,.18,.42),(.249,.03,.174,.422)],20,.4)
    B('belt',0,.136,.251,.298,.40,.013)
    for j in range(-4,5):B('tyre',j*.031,.135,.26,.013,.359,.007)
    # Swept rear side panels, piping and saddle
    loft(p,[(.182,-.221,.133,.156),(.261,-.278,.179,.188),(.429,-.303,.198,.238),(.51,-.419,.218,.354),(.585,-.427,.219,.39),(.637,-.40,.208,.402),(.669,-.335,.175,.358)],22,.74)
    loft(q,[(.512,-.421,.218,.356),(.536,-.424,.225,.379),(.55,-.425,.225,.387)],22,.7)
    loft('dark',[(.634,-.318,.163,.35),(.662,-.319,.183,.371),(.678,-.316,.18,.372)],20,.73)
    loft(saddle,[(.672,-.313,.185,.369),(.703,-.315,.19,.376),(.738,-.317,.178,.36),(.755,-.318,.148,.323)],24,.75)
    E(saddle,0,-.53,.747,.176,.187,.047,16)
    E('red',0,-.809,.589,.158,.026,.049,16)
    E('tail',0,-.83,.595,.121,.012,.021,12)
    B('dark',0,-.923,.37,.193,.018,.145)
    B('green',0,-.936,.37,.171,.011,.104)
    sign('v_dark','ZJ-0'+str(i),0,-.944,.37,.154,.057)
    for s in [-1,1]:
        rod('dark',(s*.066,-.813,.437),(s*.066,-.924,.387),.01,8)
    for a in [-1,1]:
        group(name+('_F' if a==1 else '_R'))
        tire(name,0,.635*a,.243)
        group(name)
        # Curved mudguard
        phis=[(-.12+1.01*k/22)*pi for k in range(23)] if a>0 else [(0.126+.81*k/22)*pi for k in range(23)]
        rows=[[ (x,.635*a+rad*cos(t),.243+rad*sin(t)) for x,rad in [(-.075,.257),(-.064,.272),(-.034,.281),(.034,.281),(.064,.272),(.075,.257)]] for t in phis]
        _sheet(p if a>0 else 'dark',rows,flip=True)
        for s in [-1,1]:
            if a<0:
                rod('dark',(s*.082,-.654,.243),(s*.082,-.24,.229),.048)
                rod('alloy',(s*.104,-.658,.25),(s*.157,-.56,.515),.022,10)
                rod('belt',(s*.107,-.623,.328),(s*.152,-.563,.491),.031,10)
                for j in range(6):
                    rod('bright',(s*(.113+j*.006),-.625+j*.01,.332+.024*j),(s*(.115+j*.006),-.62+j*.01,.34+.024*j),.034)
            else:
                rod('bright',(s*.08,.635,.243),(s*.08,.501,.73),.019,12)
                rod('dark',(s*.08,.643,.217),(s*.08,.584,.445),.028,12)
                E('amber',s*.105,.605,.354,.008,.014,.046)
            rod('alloy',(s*.058,a*.635,.243),(s*.117,a*.635,.243),.021,12)
    # Curved front fairing and apron
    loft(p,[(.17,.313,.154,.074),(.225,.372,.187,.102),(.322,.414,.19,.073),(.524,.464,.196,.103),(.723,.47,.19,.127),(.838,.47,.168,.108),(.87,.463,.113,.064)],22,.72 if i==1 else .48)
    loft('dark',[(.291,.35,.152,.028),(.38,.373,.164,.033),(.732,.371,.172,.049),(.835,.384,.143,.042)],18,.68)
    E(q,0,.591,.704,.043,.008,.054)
    E('bright',0,.597,.704,.026,.006,.029)
    rod('alloy',(0,.474,.827),(0,.443,1.033),.057,16)
    loft(p,[(.934,.44,.084,.052),(.995,.453,.209,.084),(1.052,.455,.238,.108),(1.099,.451,.197,.093),(1.128,.43,.109,.064)],20,.74)
    E('belt',0,.391,1.104,.097,.067,.034)
    E('glass',0,.376,1.118,.089,.06,.022)
    B('ice',0,.357,1.139,.061,.012,.003)
    if i==1:
        for material,ya,yb,r in [('dark',.461,.551,.107),('bright',.548,.577,.105),('led',.577,.581,.087)]:
            rod(material,(0,ya,1.056),(0,yb,1.056),r,24)
        E('ice',0,.575,1.056,.086,.024,.086,18)
    else:
        B('dark',0,.55,1.039,.327,.042,.1)
        B('led',0,.571,1.043,.29,.016,.067)
        B('silver',0,.583,1.041,.288,.01,.01)
        for s in [-1,1]:B(q,s*.138,.584,1.042,.019,.012,.065)
        E('grain',0,-.766,.845,.167,.056,.115,16)
        E('peach',0,-.805,.848,.171,.046,.113,16)
    for s in [-1,1]:
        # Floor panel details, signals and handlebars
        rod('bright',(s*.222,-.516,.59),(s*.213,-.288,.59),.006)
        line('bright',[(s*.169,-.555,.588),(s*.222,-.658,.735),(s*.205,-.758,.75),(s*.04,-.801,.754)],.015,8)
        E('amber',s*.148,-.788,.592,.045,.022,.023)
        E('amber',s*.128,.562,.74,.023,.018,.07)
        rod('alloy',(s*.164,.452,1.041),(s*.368,.38,1.059),.014,10)
        rod('tyre',(s*.239,.429,1.05),(s*.376,.376,1.058),.024,14)
        E('alloy',s*.379,.375,1.058,.013,.024,.024)
        line('bright',[(s*.221,.444,1.044),(s*.252,.488,1.042),(s*.368,.449,1.043)],.008)
        line('dark',[(s*.188,.48,1.05),(s*.216,.491,1.151),(s*.309,.474,1.236)],.009,8)
        E(p,s*.321,.466,1.239,.076,.034,.054,14)
        E('bright',s*.321,.444,1.239,.07,.021,.05,14)
    rod('bright',(-.191,-.762,.753),(.191,-.762,.753),.013,10)
def person(ride=False):
    group('motoRider' if ride else 'guide')
    dz=-.028 if ride else 0
    def y0(z): return (-.183+.153*(z-.85)) if ride else 0
    def pt(x,y,z): return (x,y0(z)+y,z+dz)
    def blob(m,x,y,z,*args): E(m,*pt(x,y,z),*args)
    def curve(m,pts,r,n=8): line(m,[pt(*p) for p in pts],r,n)
    def panel(m,rows,n=16,e=.79):
        loft(m,[(z+dz,y+y0(z),a,b,x[0] if x else 0) for z,y,a,b,*x in rows],n,e)
    # Jacket, navy ribbing and stand collar
    panel('navy',[(.789,0,.117,.081),(.834,0,.171,.122),(.919,0,.161,.111),(.973,0,.154,.103)],20)
    panel('blue',[(.9,0,.172,.124),(.964,0,.176,.125),(.993,0,.178,.124)],20)
    panel('white',[(.97,0,.177,.128),(1.018,0,.183,.125),(1.157,0,.168,.114),(1.307,.003,.202,.13),(1.385,.006,.206,.119),(1.433,0,.178,.098),(1.47,0,.101,.077)],24)
    panel('blue',[(1.342,.003,.204,.132),(1.391,.005,.229,.122),(1.43,0,.195,.111),(1.467,0,.12,.097)],20)
    panel('skin',[(1.426,.004,.068,.068),(1.56,.004,.069,.068)],16,1)
    panel('navy',[(1.439,0,.114,.091),(1.458,0,.107,.091),(1.509,0,.091,.084)],18)
    curve('blue',[(0,.125,.92),(0,.131,1.015),(0,.116,1.151),(0,.133,1.31),(0,.134,1.36),(0,.105,1.43),(0,.087,1.505)],.006)
    blob('silver',.003,.135,1.392,.009,.007,.021)
    blob('blue',-.105,.126,1.302,.03,.009,.03)
    blob('white',-.105,.133,1.302,.021,.006,.021)
    blob('blue',-.105,.138,1.302,.01,.004,.013)
    for s in [-1,1]:
        curve('blue',[(s*.146,.094,1.14),(s*.096,.123,1.026)],.006)
        curve('navy',[(s*.149,-.217,.971),(s*.177,-.054,1.022),(s*.168,.075,1.074),(s*.153,.115,1.24),(s*.147,.122,1.395),(s*.149,.048,1.461),(s*.149,-.071,1.457),(s*.131,-.179,1.391)],.022)
        curve('wash',[(s*.17,.095,1.122),(s*.155,.134,1.24),(s*.151,.143,1.39),(s*.152,.074,1.456)],.008)
    # Multi-pocket backpack
    panel('bag',[(.929,-.175,.114,.067),(.968,-.201,.153,.092),(1.081,-.194,.17,.105),(1.29,-.181,.159,.091),(1.377,-.16,.144,.079),(1.429,-.149,.091,.046)],24,.59)
    panel('black',[(.945,-.18,.132,.076),(.975,-.205,.154,.092),(1.019,-.195,.169,.106)],24,.6)
    panel('navy',[(.976,-.269,.114,.048),(1.017,-.291,.133,.058),(1.126,-.289,.136,.053),(1.179,-.274,.131,.045),(1.202,-.265,.106,.042)],20,.46)
    curve('black',[(-.136,-.309,1.128),(-.112,-.349,1.13),(.108,-.349,1.13),(.137,-.303,1.129)],.006)
    curve('ochre',[(.085,-.354,1.13),(.09,-.359,1.092)],.006)
    curve('black',[(-.067,-.153,1.408),(-.051,-.152,1.464),(.051,-.152,1.464),(.067,-.153,1.408)],.011)
    blob('ochre',0,-.274,1.289,.044,.009,.026)
    curve('bag',[(-.025,-.283,1.289),(.023,-.283,1.289)],.004)
    for s in [-1,1]:
        curve('wash',[(s*.148,-.281,1.012),(s*.157,-.249,1.16),(s*.139,-.247,1.315),(s*.081,-.224,1.398),(0,-.216,1.414)],.006)
    # Face topology, ears, dark tapered haircut
    panel('skin',[(1.5,.058,.041,.049),(1.528,.045,.08,.08),(1.594,.018,.11,.114),(1.68,.006,.112,.124),(1.739,0,.092,.112),(1.778,0,.043,.054)],22,.91)
    blob('hair',0,-.036,1.671,.126,.115,.135,20)
    blob('hair',0,.023,1.731,.129,.136,.094,20)
    for s in [-1,1]:
        blob('skin',s*.11,.003,1.597,.022,.019,.037)
        blob('hair',s*.108,.012,1.674,.015,.069,.055)
        blob('hair',s*.11,.039,1.648,.011,.023,.035)
        blob('cheek',s*.071,.118,1.591,.015,.008,.007)
        blob('hair',s*.046,.127,1.626,.01,.008,.015)
        blob('white',s*.049,.134,1.631,.003,.003,.004,8)
        curve('hair',[(s*.023,.13,1.654),(s*.052,.124,1.66),(s*.073,.103,1.653)],.005)
    for j in range(6):
        x=.036*(j-2.5)
        blob('hair',x,.12-.27*abs(x),1.714+.008*cos(j*2),.034,.039,.047+.011*cos(j*3),12)
    blob('skin',0,.13,1.596,.013,.015,.016)
    curve('cheek',[(-.024,.124,1.554),(0,.127,1.551),(.024,.124,1.554)],.003)
    if ride:
        panel('ice',[(1.611,-.036,.141,.121),(1.72,-.014,.149,.166),(1.791,-.019,.134,.154),(1.846,-.021,.09,.093),(1.859,-.023,.037,.052)],24,1)
        panel('blue',[(1.615,-.036,.142,.125),(1.636,-.031,.146,.128)],24,1)
        blob('navy',0,.13,1.707,.122,.081,.015,18)
        curve('blue',[(0,-.163,1.618),(0,-.183,1.719),(0,-.173,1.79),(0,-.116,1.85),(0,-.038,1.864),(0,.034,1.859),(0,.119,1.8),(0,.15,1.728)],.012)
        for s in [-1,1]:curve('dark',[(s*.116,.023,1.644),(s*.097,.049,1.55),(s*.058,.07,1.51),(0,.071,1.504)],.007)
    # Locally hinged sleeves
    for s,side in [(-1,'L'),(1,'R')]:
        if not ride:
            group('guide_arm'+side)
            prof=[(.879,.032,.043,.046,.239),(.951,.022,.057,.057,.242),(1.105,-.014,.063,.062,.247),(1.168,-.02,.068,.066,.246),(1.297,-.009,.07,.075,.232),(1.39,.001,.074,.079,.213),(1.438,.003,.056,.059,.207),(1.454,0,.032,.035,.201)]
            loft('blue',[(z,y,a,b,s*x) for z,y,a,b,x in prof],16,.97)
            for delta,m,r in [(-.012,'white',.009),(.015,'trim',.005)]:
                line(m,[(s*(x+a*.97),y+delta,z) for z,y,a,b,x in prof[:-1]],r)
            rod('navy',(s*.239,.037,.863),(s*.24,.028,.916),.046,14)
            E('skin',s*.239,.043,.813,.038,.049,.078,14)
            E('skin',s*.22,.081,.815,.018,.025,.042)
            group('guide_leg'+side)
            pants=[(.094,.001,.062,.064,.123),(.188,.003,.073,.075,.121),(.356,.0,.075,.078,.118),(.468,.008,.079,.083,.114),(.511,.008,.076,.081,.112),(.691,.002,.088,.098,.099),(.831,.0,.091,.106,.086),(.918,0,.079,.097,.085)]
            loft('navy',[(z,y,a,b,s*x) for z,y,a,b,x in pants],16,.83)
            line('blue',[(s*(x+a*.97),y,z) for z,y,a,b,x in pants],.012)
            line('white',[(s*(x+a*.976),y+.014,z) for z,y,a,b,x in pants],.005)
            footx,footy,footz=s*.123,0,.003
        else:
            shoulder=pt(s*.204,0,1.381)
            elbow=(s*.273,.065,1.102)
            wrist=(s*.305,.348,1.06)
            hand=(s*.31,.39,1.055)
            E('blue',*shoulder,.079,.084,.077,14)
            beam('v_blue',shoulder,elbow,.077,14,.061)
            E('blue',*elbow,.062,.063,.065,14)
            beam('v_blue',elbow,wrist,.063,14,.049)
            line('white',[(shoulder[0]+s*.072,shoulder[1],shoulder[2]),(s*.327,.062,1.113),(s*.354,.344,1.062)],.009)
            rod('navy',wrist,hand,.045,12)
            E('skin',*hand,.052,.054,.047,16)
            hip=(s*.094,-.179,.825)
            knee=(s*.151,.173,.737)
            ankle=(s*.118,.083,.359)
            beam('v_navy',hip,knee,.098,16,.077)
            E('navy',*knee,.079,.079,.08,14)
            beam('v_navy',knee,ankle,.076,16,.062)
            line('blue',[(s*.182,-.165,.822),(s*.224,.17,.738),(s*.18,.08,.361)],.012)
            footx,footy,footz=s*.118,.081,.264
        # Contrast runners, stacked sole and three laces
        loft('white',[(footz+.002,footy+.043,.069,.13,footx),(footz+.021,footy+.045,.079,.146,footx),(footz+.041,footy+.05,.081,.145,footx)],16,.7)
        loft('shoe',[(footz+.036,footy+.046,.08,.145,footx),(footz+.075,footy+.043,.076,.138,footx),(footz+.106,footy+.01,.065,.086,footx),(footz+.135,footy,.06,.067,footx)],16,.76)
        for j in range(3):
            rod('white',(footx-.034,footy+.06+j*.024,footz+.117-j*.009),(footx+.034,footy+.06+j*.024,footz+.117-j*.009),.005)
        line('white',[(footx+s*.075,footy-.019,footz+.072),(footx+s*.079,footy+.051,footz+.062),(footx+s*.075,footy+.12,footz+.077)],.009)
def build():
    _palette()
    sedan()
    scooter(1)
    scooter(2)
    person()
    person(True)
