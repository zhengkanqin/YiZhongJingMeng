"""The nocturnal reading room. One static mesh, local centimetres, origin at floor centre."""
from math import cos, sin, pi, sqrt
from random import Random
import numpy as np


def build(g):
    g.start('BookArchive')
    rng=Random(9413)
    wood='ArchiveWood'
    brass='ArchiveBrass'
    walnut='513730'
    lacquer='341e21'
    ink='14141d'
    gilt='b2844b'
    aged='735133'
    bays=16
    width=622.*np.tan(pi/bays)
    # p and box use radial, circumferential and vertical coordinates within
    # the current bay. All four galleries stay outside the playable square.
    def p(r,y,z):return axes@np.array((r,y,z))
    def box(r,y,z,d,w,h,c,m=wood,b=0):
        g.box(p(r,y,z),(d,w,h),c,m,b,axes)
    def bar(a,b,w,c,m=wood):
        g.segment(p(*a),p(*b),w,w,c,m,0.)
    def panel(m,c,x,y0,y1,z0,z1,uv=None):
        g.quad(m,c,[p(x,y0,z0),p(x,y1,z0),p(x,y1,z1),p(x,y0,z1)],-axes[:,0],uv)

    def shelves(base):
        # Each run has a different amount of missing stock. Ground-level
        # volumes have exposed shoulders and page blocks. Higher shelves
        # only need a facing, since they are seen from across the rotunda.
        palette=('535866','804139','855137','26454b','333955','665048','3d4246',
                 '425261','6b633c','433f42','442936','313848','5e3d2f')
        for j in range(6):
            z=base+45.+j*42.
            box(634,0,z-2.31,42.,2*width-11.,4.4,walnut)
            if not base:box(612.,0,z-1.8,2.,2*width-11.,.84,aged,brass)
            for side in (-1,1):
                end=-4. if side<0 else width-10.
                y=-width+10. if side<0 else 4.
                stack=rng.random()<.32
                if stack:
                    y+=31.
                    top=z
                    for k in range(rng.randint(2,5)):
                        h=rng.uniform(3.,5.4)
                        box(630,y-16.,top+h*.5,19.,rng.uniform(23.,29.),h,rng.choice(palette))
                        if not base:
                            panel(wood,'968267',620.42,y-28.,y-4.,top+.52,top+h-.52)
                        top+=h
                while y<end-4.:
                    group=rng.randint(2,7)
                    col=g.rgb(rng.choice(palette))
                    height=rng.uniform(22.,36.)
                    for k in range(group):
                        span=min(end-y,rng.uniform(3.7,8.9))
                        if span<2.:break
                        x=rng.uniform(614.,620.)
                        h=height+rng.uniform(-1.6,1.6)
                        color=col*rng.uniform(.69,1.21)
                        shift=rng.uniform(0.,.88) if end-y>span+1. else 0.
                        top=y+shift
                        offset=rng.randint(1,311)
                        uv=[(offset,0),(offset+1.,0),(offset+1.,1.),(offset,1.)]
                        a=p(x,y,z);b=p(x,y+span-.16,z)
                        c=p(x,top+span-.16,z+h);d=p(x,top,z+h)
                        g.quad('ArchiveSpine',color,[a,b,c,d],-axes[:,0],uv)
                        if not base:
                            # Side covers are dark in the narrow gaps.
                            e=axes[:,0]*19.
                            g.quad(wood,color*.32,[a,d,d+e,a+e],-axes[:,1])
                            g.quad(wood,color*.32,[b,c,c+e,b+e],axes[:,1])
                            g.quad(wood,'7b6c59',[c,d,d+e,c+e],g.Z)
                        y+=span
                    y+=rng.uniform(.28,3.4)

    def moon_window(base,main):
        # A dark screen behind a circular timber reveal, with the narrow
        # fretwork confined to the perimeter. Keep the book's outline clear.
        mid=base+164.
        half=124.
        panel('ArchiveWindow',1. if main else .37,642.,-half,half,mid-half,mid+half,
              [(-1.,-1.),(1.,-1.),(1.,1.),(-1.,1.)])
        for x,r,t,c,m in [(636.,111.,5.8,lacquer,wood),(629.,111.,1.31,gilt,brass),
                          (635.,104.,1.14,aged,brass)]:
            g.ring(p(x,0,mid),r,t,c,m,axes,76 if main else 44,6)
        for s in (-1,1):
            for y in (74.,88.,96.):
                dz=sqrt(104.**2-y*y)
                box(633.,s*y,mid,3.2,2.14,2.*dz,lacquer)
            for v in (-1,1):
                for y,z,w,h in ((86,42,24,2.6),(74,55,2.4,26.),(66,68,18.,2.4),
                                (58,77,2.4,20.),(43,86,32.,2.4),(27,92,2.4,14.)):
                    box(632.,y*s,mid+v*z,3.,w,h,lacquer)
                for j in range(3):
                    start=44.+j*17.
                    box(634.,s*(start+117.)*.5,mid+v*(119.-j*10.),3.,117.-start,2.3,aged,brass)
                    box(634.,s*(119.-j*10.),mid+v*(start+117.)*.5,3.,2.3,117.-start,aged,brass)
            box(620.,0.,mid+129.*s,30.,231.,6.,walnut)
            box(603.,0.,mid+129.*s,4.,224.,1.3,aged,brass)
        if not main:return
        # A bamboo spray on the outer side of the window. Each leaf is a
        # tapered, slightly folded pair of triangles seen against the sky.
        for sign,n in [(-1,5),(1,3)]:
            for j in range(n):
                start=np.array([640.,sign*(96.-j*6.),mid-49.-j*5.])
                tip=np.array([640.,sign*rng.uniform(34.,68.),mid+rng.uniform(-48.,17.)])
                bar(start,tip,.64,'13202b')
                for k in range(8):
                    t=.28+.72*k/8.
                    foot=start+(tip-start)*t
                    end=foot+np.array([0.,-sign*rng.uniform(4.,14.),rng.uniform(-15.,8.)])
                    axis=end-foot
                    normal=g.norm(np.cross(g.X,axis))*rng.uniform(.67,1.4)
                    knee=foot+.41*axis+g.Z*1.9
                    g.quad(wood,'0b131e',[p(*foot),p(*(knee+normal)),p(*end),p(*(knee-normal))],-axes[:,0])

    def lantern(x,y,z):
        # Hexagonal silk light, capped with a flared tile roof and an
        # oxidised brass finial. The silk filter is warmest near its foot.
        bar((x,y,z+23),(x,y,302.),1.21,aged,brass)
        g.tube(p(x,y,z-16),p(x,y,z+16),10.6,'f5bd71','ArchiveLamp',6,lip=0.)
        for dz,r,r2,c in [(-18,11.,12.,aged),(15,13.,12.,aged),(17,14.,6.,lacquer),(22,6.,2.,gilt)]:
            g.tube(p(x,y,z+dz),p(x,y,z+dz+(5. if dz==17 else 2.)),r,c,
                   wood if c==lacquer else brass,8,r2=r2,lip=.31)
        for k in range(6):
            t=k*pi/3
            box(x+10.75*cos(t),y+10.75*sin(t),z,.91,.91,32.,lacquer)
        for dz in (-12.,11.):
            g.tube(p(x,y,z+dz),p(x,y,z+dz+1.2),11.2,lacquer,wood,6,lip=.17)
        g.oval(p(x,y,z-21.),(3.,3.,4.),aged,brass,10,5)
        g.tube(p(x,y,z-24.),p(x,y,z-38.),.82,'70252a',wood,7,r2=2.2)

    for bay in range(bays):
        axes=g.rot(g.Z,360.*bay/bays)
        # Recessed backing, pillars on the bay joints and gallery edges.
        box(658.,0.,660.,9.,268.,1320.,ink)
        for level in range(4):
            base=330.*level
            front=not level and bay==0
            box(620.,width,base+164.,30.,17.,330.,lacquer)
            for dz in (40.,277.):
                box(618.,width,base+dz,34.,23.,6.,aged,brass)
            box(628.,0,base+22.,38.,2*width,40.,lacquer)
            box(604.,0,base+9.,14.,2*width,14.,walnut)
            box(613.,0,base+40.,12.,2*width,2.4,aged,brass)
            if bay%4==0:
                moon_window(base,front)
            else:
                shelves(base)
                box(630.,0,base+167.,37.,6.,246.,walnut)
                box(610.,0,base+167.,2.,1.,246.,aged,brass)
            box(600.,0,base+310.,109.,2*width+5.,38.,lacquer)
            box(550.,0,base+293.,17.,221.,8.,walnut)
            box(541.,0,base+296.,3.,217.,1.6,gilt,brass)
            for sign in (-1,1):
                bar((607.,sign*width,base+243.),(555.,sign*110.,base+293.),9.3,walnut)
            if level:
                # A low balustrade around the open well.
                for k in range(-4,5):
                    box(551.,k*24.,base+29.,6.,5.,58.,lacquer)
                box(551.,0.,base+59.,11.,220.,7.,walnut)
                box(545.,0.,base+61.,2.,220.,1.7,aged,brass)
        if bay%4==0:
            lantern(515.,-202.,226.)
            lantern(515.,202.,205.)
            # The bracket supporting each pendant is visible from below.
            for s in (-1,1):
                bar((515.,202.*s,300.),(570.,202.*s,300.),5.,walnut)

    # Floor and coffered ceiling. Their concentric inlays remain clear from
    # every direction when a player moves across the combat space.
    axes=np.eye(3)
    corners=[(x,y,0.) for x,y in [(-700,-700),(700,-700),(700,700),(-700,700)]]
    g.quad('ArchiveFloor',1.,corners,g.Z,[(-700,-700),(700,-700),(700,700),(-700,700)])
    g.quad(wood,ink,np.array(corners)+g.Z*1318.,-g.Z)
    for k in range(bays):
        axes=g.rot(g.Z,360.*k/bays)
        box(346.,0.,1301.,607.,13.,18.,walnut)
    axes=np.eye(3)
    for r in (61.,178.,410.):
        g.ring((0,0,1289.),r,4.7,aged,brass,g.basis(g.Z),64,6)
    # Camera-independent motes suspended between the preview and the cases.
    # Local shader motion is seeded separately for every particle.
    for i in range(656):
        t=rng.random()*2*pi
        r=rng.uniform(208.,501.)
        z=rng.uniform(29.,315.) if i<456 else rng.uniform(316.,1260.)
        at=np.array([r*cos(t),r*sin(t),z])
        x=np.array([-sin(t),cos(t),0.])*rng.uniform(3.,6.)
        y=g.Z*rng.uniform(6.,11.)
        g.quad('ArchiveDust',(rng.random(),rng.random(),rng.random()),
               [at-x-y,at+x-y,at+x+y,at-x+y],[-cos(t),-sin(t),0.],
               [(-1.,-1.),(1.,-1.),(1.,1.),(-1.,1.)])


def shaders():
    # A cool skylight contribution keeps the bay structure legible at low
    # GI quality. Wood, metal and bindings also receive the local lamp lights.
    timber=r"""
        float2 p=Coord*float2(1.7,.17);
        float grain=sin(p.x*2.8+sin(p.y*3.1)+.5*cos(p.y*1.4));
        float fleck=frac(52.982*frac(dot(floor(Coord*4.),float2(.06711,.005837))));
        float strength=saturate(1.-fwidth(p.x)*.42);
        return Paint.rgb*(.88+.14*strength*grain+.08*fleck);
    """
    spine=r"""
        float id=floor(Coord.x);
        float r=frac(sin(id*61.14)*4276.11);
        float x=frac(Coord.x);
        float y=Coord.y;
        float spine=.33+.67*smoothstep(0.,.21,min(x,1.-x));
        float gilt=min(abs(y-.09),abs(y-.87));
        gilt=min(gilt,abs(y-.77)+.13*step(.62,r));
        float band=1.-smoothstep(.006,.019,gilt);
        float ticket=(1.-smoothstep(.217,.265,abs(x-.5)))*
                     (1.-smoothstep(.114,.133,abs(y-.562)))*step(.75,r);
        float3 gold=float3(.42,.261,.119);
        float3 page=float3(.391,.343,.252);
        float3 color=lerp(Paint.rgb,gold,band*(.28+.69*r));
        color=lerp(color,page,ticket*(.56+.37*sin(87.*y)));
        return color*spine*(.31+.69*smoothstep(.01,.27,y))*(1.-.29*smoothstep(.87,1.,y));
    """
    window=r"""
        float2 p=Coord;
        float r=length(p);
        // Wind shears the lower cloud layer across the crescent.
        float2 uv=p*float2(3.1,6.3)+float2(.034*ClockNow,.33*sin(p.x*5.));
        float cloud=0.;
        [unroll] for (int i=0;i<3;++i) {
            float2 a=floor(uv);
            float2 b=frac(uv); b=b*b*(3.-2.*b);
            float4 k=dot(a,float2(12.481,43.41))+float4(0.,12.481,43.41,55.891);
            float4 h=frac(sin(k)*9175.7);
            float2 row=lerp(h.xz,h.yw,b.x);
            cloud+=lerp(row.x,row.y,b.y)/(1.+i*1.35);
            uv=uv*2.14+float2(1.113,-2.37);
        }
        float2 q=p-float2(-.301,.548);
        float radius=length(q);
        float2 cut=q-float2(.061,.051);
        float crescent=(1.-smoothstep(.147,.153,radius))*smoothstep(.132,.139,length(cut));
        float moon=step(.89,Paint.r);
        float3 sky=lerp(float3(.046,.091,.146),float3(.006,.022,.049),
                        smoothstep(-.44,.81,p.y));
        sky*=.49+.42*cloud;
        sky+=float3(.038,.078,.112)*exp(-radius*radius*6.)*moon;
        sky+=float3(.69,.87,1.)*crescent*(1.07-.33*cloud)*moon;
        float farHill=-.27+.102*sin(p.x*5.2)+.034*sin(13.*p.x)+.026*cloud;
        float nearHill=-.42+.092*cos(p.x*7.8)+.046*sin(p.x*12.6)+.061*cloud;
        sky=lerp(sky,float3(.014,.034,.058),1.-smoothstep(-.01,.016,p.y-farHill));
        sky=lerp(sky,float3(.006,.017,.034),1.-smoothstep(-.01,.016,p.y-nearHill));
        return lerp(sky*Paint.r,float3(.004,.003,.005),smoothstep(.871,.893,r));
    """
    floor=r"""
        float2 p=Coord;
        float r=length(p);
        float2 board=p/float2(157.,17.);
        board.x+=.47*floor(board.y);
        float seed=frac(sin(dot(floor(board),float2(31.23,15.38)))*7521.);
        float2 edge=abs(frac(board)-.5)*float2(157.,17.);
        float grooves=(1.-smoothstep(77.7,78.5,edge.x))*(1.-smoothstep(8.07,8.48,edge.y));
        float grain=sin(p.y*3.1+sin(p.x*.074+seed*13.5)+sin(p.y*.51)+seed*4.71);
        float3 ground=float3(.037,.032,.039)*(.69+.146*grain+.53*seed)*(.54+.46*grooves);
        // A nine-point marquetry star sits inside two flush brass tracks.
        float a=atan2(p.y,p.x+.0001)*1.43239449;
        float angle=(frac(a+.5)-.5)*.6981317;
        float2 leaf=float2(r*cos(angle),abs(r*sin(angle)));
        float needle=abs(leaf.y-19.*saturate(1.-abs(leaf.x-137.)/71.));
        float inlay=(1.-smoothstep(.33,1.42,needle))*step(66.,leaf.x)*step(leaf.x,208.);
        float circle=min(min(abs(r-65.),abs(r-219.)),min(abs(r-226.),abs(r-474.)));
        inlay=max(inlay,1.-smoothstep(.48,1.52,circle));
        return lerp(ground,float3(.31,.19,.083),inlay*(.79+.15*grain));
    """
    dust=r"""
        float t=ClockNow*(.36+.33*Paint.r)+Paint.g*47.;
        float2 q=Coord-float2(.58*sin(t),.76*cos(t*.73));
        float d=dot(q*float2(1.,1.61),q*float2(1.,1.61));
        return (.23+.77*Paint.b)*(.54+.46*cos(t*1.42))*(exp(-d*102.)+.061*exp(-d*12.));
    """
    lamp=r"""
        float flame=.893+.049*sin(ClockNow*4.1)+.058*sin(ClockNow*6.9+.93*cos(ClockNow*2.5));
        float rib=.85+.15*abs(dot(normalize(VNDir),normalize(EyeDir)));
        return Paint.rgb*flame*rib*1.45;
    """
    return {
        'ArchiveWood':(0,timber,'return .035;','return .57;',
                       'return Paint.rgb*float3(.054,.081,.126);',None),
        'ArchiveBrass':(0,'return Paint.rgb;','return .78;','return .36;',
                        'return Paint.rgb*.123;',None),
        'ArchiveSpine':(0,spine,None,'return .76;',
                        'return Paint.rgb*float3(.063,.079,.106);',None),
        'ArchiveLamp':(1,None,None,None,lamp,None),
        'ArchiveWindow':(1,None,None,None,window,None),
        'ArchiveFloor':(0,floor,'return .19;','return .39;',
                        'return float3(.0023,.0032,.0051);',None),
        'ArchiveDust':(5,None,None,None,'return float3(.61,.45,.24);',dust)
    }
