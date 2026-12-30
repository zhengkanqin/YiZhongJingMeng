"""Original stylised pupils and teachers, in metres. Student faces local +Y.
All moving joints have local origins so Blender and glTF use the same curves.
"""
from kit import *
import math, random
def palette():
    for k,co in dict(skin='e9aa85',skin2='f8c6a4',skin3='dea483',lip='a4504b',ear='d78162',hair='231e25',hair2='332930',hair3='1a1b26',black='151622',eye='382629',eyeWhite='f7f0e8',white='f9faff',blue='2052c6',trim='17409d',pant='204497',sole='ced3e0',zip='bcc9e3',rim='363141',hood='31384b',olive='917d48',sand='ab9257',blouse='f8edda',scarf='b06652',shirt='405271',chalk='efeddb',jade='69b79e',cuff='384259').items():
        mat('h_'+k,co,.33 if k in ['eye','rim'] else .74,.28 if k=='rim' else 0)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def scale(a,t):return tuple(x*t for x in a)
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(v):return scale(v,1/max(1.e-9,math.sqrt(sum(x*x for x in v))))
def link(m,points,r=.006,n=6):
    for p,q in zip(points,points[1:]):beam(m,p,q,r,n)
def loft(m,sections,n=16,style=None):
    # Section at x,y,z, elliptical half-width and depth. Optional centre-front diagonal band.
    vs=[];fs={}
    for j,(x,y,z,w,h) in enumerate(sections):
        for i,(a,b) in enumerate(circle(n)):
            p=(x+a*w,y+b*h,z)
            if style:p=style(j,a,b,p)
            vs.append(p)
            if j:
                k=j*n+i;q=j*n+(i+1)%n
                tag=m[j-1] if type(m)==list else m
                fs.setdefault(tag,[]).append((k-n,q-n,q,k))
    keys=list(fs)
    fs[keys[0]].append(tuple(reversed(range(n))))
    fs[keys[-1]].append(tuple(range(len(vs)-n,len(vs))))
    for name,faces in fs.items():
        ids=sorted(set(i for f in faces for i in f));conv={a:i for i,a in enumerate(ids)}
        mesh('h_'+name,[vs[i] for i in ids],[tuple(conv[i] for i in f) for f in faces],True)
def tube(m,nodes,n=10,out=None,stripes=False):
    vs=[];fs=[];rims=[[],[]]
    for j,(x,y,z,r) in enumerate(nodes):
        p=x,y,z;axis=unit(sub(nodes[min(j+1,len(nodes)-1)][:3],nodes[max(j-1,0)][:3]))
        hint=out if out else ((1,0,0) if abs(axis[0])<.81 else (0,1,0))
        v=unit(cross(axis,hint));u=unit(cross(v,axis))
        for i,(a,b) in enumerate(circle(n)):
            vs.append(add(p,add(scale(u,r*a),scale(v,r*b))))
            if j:
                k=j*n+i;q=j*n+(i+1)%n
                fs.append((k-n,q-n,q,k))
        if stripes:
            for i in [0,1]:
                for t in [.100,.243]:rims[i].append(add(p,add(scale(u,(r+.0017)*cos(t)),scale(v,(r+.0017)*sin(t)*(2*i-1)))))
    fs.extend([tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))])
    mesh('h_'+m,vs,fs,True)
    if stripes:
        for rim in rims:mesh('h_white',rim,[(i,i+1,i+3,i+2) for i in range(0,len(rim)-2,2)],True)
def eye(s,glasses):
    u=.039*s
    ball('h_eyeWhite',u,.098,.139,.023,.009,.011,12)
    ball('h_eye',u,.106,.138,.0104,.004,.0118,12)
    ball('h_black',u,.109,.138,.006,.002,.008,9)
    ball('h_white',u-.003,.111,.142,.0024,.0017,.0026,6)
    link('h_hair',[(.017*s,.108,.141),(.037*s,.111,.149),(.056*s,.104,.146),(.064*s,.098,.143)],.0023)
    link('h_hair2',[(.017*s,.11,.165),(.043*s,.104,.17),(.062*s,.094,.166)],.0036)
    if not glasses:return
    loop=[]
    for x,z in circle(20):
        w=.042*s+math.copysign(abs(x)**.72*.034,x)
        loop.append((w,.124-.009*abs(x),.139+math.copysign(abs(z)**.8*.024,z)))
    link('h_rim',loop+[loop[0]],.00245)
    link('h_rim',[(.076*s,.116,.149),(.102*s,.015,.141),(.102*s,-.009,.115)],.0025)
def head(k):
    female=k in [1,3,4,7,8,9]
    skin=['skin2','skin','skin3'][k%3]
    hair=['hair2','hair3','hair'][k%3]
    glasses=k in [0,3,5,8]
    loft(skin,[(0,.061,.014,.021,.025),(0,.044,.027,.051,.054),(0,.026,.063,.075,.078),(0,.011,.113,.093,.096),(0,.004,.151,.094,.101),(0,-.007,.203,.093,.104),(0,-.015,.242,.07,.084),(0,-.02,.267,.021,.028)],24)
    for s in [-1,1]:
        eye(s,glasses)
        ball('h_'+skin,s*.093,.004,.116,.018,.019,.034)
        ball('h_ear',s*.105,.009,.116,.005,.01,.019,8)
    if glasses:beam('h_rim',(-.011,.116,.145),(.011,.116,.145),.0028)
    loft(skin,[(0,.104,.093,.014,.006),(0,.11,.099,.014,.014),(0,.102,.113,.01,.014),(0,.098,.148,.007,.009)],10)
    link('h_lip',[(-.025,.101,.073),(-.012,.105,.069),(0,.107,.068),(.012,.105,.069),(.025,.101,.073)],.0025)
    if k==8:ball('h_lip',0,.1055,.067,.018,.004,.005)
    # Vary the hairline across temples, back of neck and forehead.
    def cap(j,x,y,p):
        a,b,z=p;drop=max(0,min(1,(.68-y)*1.18))
        if j<3:z-=drop*[.122,.077,.049][j]+.005*sin(7*x+k)
        return (a,b,z)
    loft(hair,[(0,-.013,.198,.101,.119),(0,-.014,.218,.106,.124),(0,-.016,.249,.098,.116),(.003,-.018,.272,.079,.094),(.006,-.022,.29,.051,.068),(.006,-.025,.299,.012,.016)],24,cap)
    for s in [-1,1]:
        ball('h_'+hair,s*.087,.034,.184,.015,.043,.047,9)
    if female:
        for s in [-1,1]:
            tube(hair,[(.008*s,.082,.248,.023),(.042*s,.09,.225,.024),(.081*s,.067,.189,.017),(.089*s,.055,.124,.006)],10)
        if k in [1,3,7]:
            z=.235 if k!=7 else .163
            ball('h_'+hair,0,-.125,z,.051,.055,.045)
            ball('h_'+('trim' if k==1 else 'scarf'),0,-.154,z,.032,.024,.033)
            tube(hair,[(0,-.15,z,.027),(.018,-.189,z+.012,.044),(.022,-.22,z-.069,.05),(.011,-.222,z-.178,.034),(.026,-.202,z-.264,.012)],12)
        elif k==8:
            ball('h_'+hair,0,-.123,.182,.082,.065,.074,14)
            ball('gold',.05,-.146,.186,.016,.012,.018)
        else:
            for i in range(9):
                t=i*pi/8
                tube(hair,[(.078*cos(t),-.019-.076*sin(t),.19,.036),(.088*cos(t),-.024-.093*sin(t),.091,.032),(.091*cos(t),-.008-.119*sin(t),.003,.027),(.074*cos(t),-.004-.119*sin(t),-.029,.011)],8)
    else:
        gen=random.Random(315+k)
        for i in range(9):
            x=-.082+i*.020;dz=gen.uniform(-.017,.017)
            tube(hair,[(x*.7-.018,.025,.269,.022),(x,.085-.029*abs(x/.086),.241,.026),(x+.009,.096-.034*abs(x/.086),.184+dz,.003)],8)
def badge():
    for m,r,y in [('h_hood',.028,.19),('h_jade',.023,.193),('h_blue',.017,.196)]:
        beam(m,(-.104,y, .949),(-.104,y+.004,.949),r,16)
    beam('red',(-.112,.201,.937),(-.095,.201,.96),.004)
    beam('gold',(-.117,.203,.95),(-.091,.203,.957),.002)
lengths=[.028,-.028,.008,-.007]
leans=[.009,.053,-.014,.043]
def seated(k):
    # Uniform jacket, ribbed waist, blue diagonal yoke, tracksuit bottoms.
    w=[1,.932,1.032,.97][k]
    skin=['skin','skin2','skin3','skin'][k]
    def chevron(j,x,y,p):
        a,b,z=p
        if j in (8,9):z+=abs(x)*.063-.026
        return (a,b,z)
    sections=[(.528,.154,.109,.004),(.544,.177,.128,.004),(.553,.177,.129,.004),(.563,.177,.129,.004),(.57,.177,.129,.004),(.578,.177,.128,.005),(.598,.188,.131,.008),(.661,.175,.123,.019),(.764,.184,.128,.045),(.892,.199,.133,.066),(.984,.204,.117,.081),(1.031,.193,.101,.087),(1.056,.134,.079,.088),(1.07,.072,.061,.089)]
    loft(['blue','white','blue','white','blue','white','white','white','blue','white','white','white','white'],[(0,y,z,W*w,d) for z,W,d,y in sections],20,chevron)
    link('h_zip',[(0,y+d+.002,z-(.026 if j in (8,9) else 0)) for j,(z,W,d,y) in enumerate(sections)],.005)
    loft(skin,[(0,.085,1.017,.065,.059),(0,.094,1.108,.057,.059),(0,.101,1.154,.053,.057)],14)
    loft('blue',[(0,.089,1.048,.096,.084),(0,.089,1.073,.09,.081),(0,.09,1.115,.077,.074)],16)
    for s in [-1,1]:
        tube('blue',[(.067*s,.117,1.076,.024),(.076*s,.156,1.043,.021),(.03*s,.186,1.014,.008)],10)
        beam('h_zip',(0,.196,1.009),(0,.196,.985),.0075)
        ball('h_pant',s*.089,.031,.523,.096,.136,.068,10)
        tube('pant',[(s*.085,.034,.54,.082),(s*.094,.116,.549,.09),(s*.1,.242,.521,.079),(s*.109,.365,.467,.065),(s*.107,.373,.414,.069),(s*.112,.363,.268,.057),(s*.12,.344,.128,.048)],10,(s,0,0),True)
        ball('h_sole',s*.12,.407,.061,.063,.126,.033,10)
        ball('h_white',s*.12,.4,.088,.06,.12,.055,12)
        for i in range(3):box('h_trim',s*.12,.424+i*.019,.132-i*.003,.073,.009,.006)
        # Blue strips along sleeve seams, turning out at the elbow
        x=.192*s*w
        ball('h_white',x,.093,.995,.076,.079,.072,12)
        tube('white',[(x,.081,1.025,.063),(x+.02*s,.121,.969,.08),(.232*s,.193,.884,.066),(.219*s,.258,.832,.062)],12)
        tube('blue',[(.074*s,.094,1.051,.034),(.151*s,.084,1.047,.033),(.209*s*w,.103,1.029,.046),(.253*s*w,.141,.976,.04),(.282*s,.204,.89,.032),(.269*s,.26,.828,.028)],10,(s,0,0),True)
    badge()
    resting(-1,skin)
    import kit
    for vs,fs in kit.G['@课堂·校服'+str(k)].values():
        for i,(x,y,z) in enumerate(vs):
            f=max(0,min(1,(z-.845)/.235))
            vs[i]=(x,y+f*leans[k],z+f*lengths[k])

def resting(s,skin):
    tube('white',[(s*.221,.237,.836,.059),(s*.219,.288,.83,.06),(s*.185,.366,.826,.054),(s*.132,.441,.831,.044)],12)
    tube('blue',[(s*.224,.244,.832,.061),(s*.222,.286,.831,.063),(s*.183,.368,.824,.056),(s*.132,.444,.832,.046)],12,(0,0,1),True)
    tube('white',[(s*.14,.427,.832,.049),(s*.124,.451,.831,.046)],12)
    ball('h_'+skin,s*.104,.474,.82,.043,.056,.025,10)
    for q in range(4):
        beam('h_'+skin,(s*(.084+q*.011),.492,.818),(s*(.069+q*.013),.548-abs(q-1)*.009,.809),.007,6)
def writing():
    # Relative to the right elbow
    tube('blue',[(.006,-.018,.01,.061),(0,.023,.005,.063),(-.04,.113,.005,.055),(-.074,.169,.015,.044)],12,(0,0,1),True)
    tube('white',[(-.072,.163,.014,.045),(-.081,.179,.018,.042)],10)
    ball('h_skin2',-.102,.203,.015,.047,.048,.032,12)
    beam('h_skin2',(-.11,.222,.017),(-.148,.247,.008),.014,8)
    beam('h_skin2',(-.119,.204,.032),(-.146,.222,.002),.013,8)
    beam('h_hood',(-.151,.254,-.044),(-.113,.197,.092),.0058)
    beam('h_zip',(-.122,.21,.061),(-.113,.197,.095),.006)

def instructor():
    # Teacher in an olive jacket, shirt, dark trousers, flats and hand microphone
    group('@课堂·讲师')
    for s in (-1,1):
        h=.115*s
        tube('hood',[(h,.036*s,.078,.055),(h,.02*s,.34,.061),(s*.098,.018,.452,.074),(.091*s,-.016,.672,.086),(s*.082,-.022,.881,.094)],14)
        ball('h_black',h,.084*s,.055,.066,.135,.051,14)
        box('h_black',h,.084*s-.073,.022,.117,.082,.044)
    loft('olive',[(0,-.012,.71,.232,.155),(0,-.014,.748,.227,.15),(0,-.01,.916,.19,.129),(0,0,1.066,.152,.102),(0,0,1.137,.152,.109),(0,.01,1.258,.174,.127),(0,0,1.33,.197,.107),(0,-.003,1.367,.173,.094),(0,-.004,1.398,.072,.069)],24)
    tube('skin3',[(0,0,1.36,.067),(0,.004,1.452,.057),(0,.011,1.487,.06)],12)
    mesh('h_blouse',[(-.082,.079,1.392),(0,.149,1.188),(.082,.079,1.392),(0,.106,1.478)],[(0,2,1),(0,3,2),(1,2,0),(2,3,0)])
    for s in [-1,1]:
        panels=[(.065*s,.066,1.403),(.114*s,.095,1.358),(.078*s,.119,1.326),(.116*s,.136,1.316),(.009*s,.147,1.163)]
        mesh('h_sand',panels,[(0,1,2),(2,3,4),(0,2,4),(2,1,0),(4,3,2),(4,2,0)])
        beam('h_sand',(.112*s,.103,.922),(.189*s,.052,.982),.009)
    for j in range(4):ball('h_rim',.002,.12-.006*j,1.143-j*.067,.009,.007,.009,8)
    # Left forearm bends toward a handheld microphone
    tube('olive',[(-.161,0,1.329,.069),(-.21,.021,1.28,.075),(-.24,.076,1.153,.065),(-.245,.142,1.063,.067),(-.196,.183,1.101,.057),(-.117,.235,1.206,.045)],12)
    tube('blouse',[(-.125,.233,1.202,.046),(-.105,.237,1.222,.043)])
    ball('h_skin3',-.083,.239,1.254,.04,.034,.061)
    for k in range(4):beam('h_skin3',(-.081,.268,1.224+.014*k),(-.038,.254,1.241+.014*k),.009)
    beam('h_hood',(-.108,.274,1.156),(-.013,.166,1.443),.017,12,.026)
    ball('h_rim',-.011,.161,1.457,.033,.034,.041,12)
    ball('h_olive',.176,.005,1.332,.076,.086,.073,14)
    group('@课堂·指示')
    tube('olive',[(-.031,0,-.002,.058),(.044,.001,.003,.077),(.197,.006,.043,.062),(.297,.037,-.012,.063),(.381,.026,.056,.059),(.526,.013,.206,.046)],14)
    tube('blouse',[(.51,.014,.196,.048),(.543,.013,.212,.043)],12)
    tube('skin3',[(.524,.013,.201,.031),(.587,.009,.239,.039),(.638,.015,.26,.033)],12)
    for j in range(3):
        beam('h_skin3',(.617,.014,.239+j*.013),(.656,.02,.241+j*.017),.009,8)
    beam('h_skin3',(.603,.025,.263),(.721,.019,.326),.012,9,.008)
    beam('h_skin3',(.589,.031,.259),(.638,.049,.295),.012,8,.007)
def vote():
    # Open palm and separate fingers, forearm rotates about the planted elbow.
    tube('blue',[(0,.0,-.006,.061),(.004,.024,.046,.058),(.012,.036,.18,.05),(.017,.042,.277,.038)],14,(1,0,0),True)
    for i in [0,1]:
        cyl('h_white',.017,.042,.25+i*.02,.041,.008,12)
    loft('skin2',[(.017,.042,.267,.028,.028),(.017,.042,.304,.041,.023),(.017,.042,.35,.041,.019),(.017,.042,.358,.035,.015)],12)
    for j in range(4):
        x=.017+.019*(j-1.5)
        tube('skin2',[(x,.042,.342,.0095),(x+.003*(j-1.5),.044,.387,.009),(x+.006*(j-1.5),.046,[.423,.433,.427,.409][j],.006)],8)
    tube('skin2',[(-.012,.042,.305,.014),(-.036,.047,.325,.013),(-.055,.05,.353,.008)],8)
def create_people():
    palette()
    for k in range(9):
        group('@课堂·'+('教师面部' if k==8 else '学生面部'+str(k)))
        head(k)
    for k in range(4):
        group('@课堂·校服'+str(k));seated(k)
    group('@课堂·举手');vote()
    group('@课堂·落笔');writing()
    group('@课堂·听讲')
    # Local offset moves elbow to origin.
    import kit
    resting(1,'skin')
    for vs,fs in kit.G['@课堂·听讲'].values():vs[:]=[sub(v,(.219,.258,.832)) for v in vs]
    instructor()
def pupil(u,V,k,j,s,p):
    xx,yy,zz=p(u,V,0)
    seed=int(abs((xx+52.1*yy)*875))
    rng=random.Random(seed)
    head_id=rng.randrange(8)
    typ=(head_id*3+j+int(xx))%4
    w=rng.uniform(.925,1.015)
    angle=rng.uniform(-.044,.044);x,y=cos(angle),sin(angle)
    place('@课堂·校服'+str(typ),xx,yy,zz,angle,w,1,1)
    # Horizontal placement follows seat yaw. Head reference aims towards the teacher.
    yaw=max(-.46,min(.46,math.atan2(u-1.45,11.17-V)))
    place('@课堂·学生面部'+str(head_id),xx-(.101+leans[typ])*y,yy+(.101+leans[typ])*x,zz+1.108+lengths[typ],yaw+rng.uniform(-.117,.106),w,w,rng.uniform(.95,1.043))
    arm='落笔' if rng.random()<.68 else '听讲'
    if (j,k,s)==(2,1,-1):arm='举手'
    place('@课堂·'+arm,xx+.219*w*x-.258*y,yy+.219*w*y+.258*x,zz+.832,angle,w,1,1)
def teacher(a,y,L):
    xx=a+1.925;yy=y+L-1.085;zz=.308;ang=pi-.483
    place('@课堂·讲师',xx,yy,zz,ang)
    place('@课堂·教师面部',xx,yy,zz+1.424,ang+.152)
    place('@课堂·指示',xx+.177*cos(ang),yy+.177*sin(ang),zz+1.332,ang)
    block(xx,yy,.563,.577)
