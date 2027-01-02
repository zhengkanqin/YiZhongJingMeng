"""Window visitor, rain and backscatter for the laboratory sequence.

These are the five-channel DreamProps custom expressions. VNDir and EyeDir
are world-space vectors. The key rakes across the cheek from the same side
as the bright cloud bank. The vertex pigments include local mesh occlusion.
"""

def shaders():
    light=r"""
        float3 n=normalize(VNDir);
        float3 v=normalize(EyeDir);
        float3 refl=reflect(-v,n);
        float key=saturate(dot(n,normalize(float3(.31,-.85,.47))));
        float skylight=saturate(dot(n,normalize(float3(.78,-.54,.35))));
        float rim=skylight*pow(1.-saturate(abs(dot(n,v))),1.72);
        float mirror=saturate(dot(refl,normalize(float3(.48,-.77,.46))));
        float3 silver=float3(.48,.75,.88);
    """
    # Smooth value noise locked to each object's surface rather than the camera.
    noise=r"""
        float2 cell=floor(st);
        float2 f=frac(st); f=f*f*(3.-2.*f);
        float4 h=frac(dot(cell,float2(.06711,.11369))+float4(0.,.06711,.11369,.1808));
        h=frac((h+19.19)*h*61.29);
        float2 row=lerp(h.xz,h.yw,f.x);
        float mottle=lerp(row.x,row.y,f.y);
    """
    skin=light+"float2 st=Coord*4.2;"+noise+r"""
        float3 tone=Paint.rgb;
        float relief=saturate(tone.g*2.1);
        float bounce=saturate(dot(n,normalize(float3(-.92,.18,-.19))));
        float3 form=float3(.003,.004,.005)+float3(.061,.081,.086)*key*key;
        form+=float3(.006,.004,.003)*bounce;
        float wet=.019*pow(mirror,32.)+.034*pow(mirror,91.);
        float3 skin=tone*(.32+.68*relief)*form*(.80+.34*mottle);
        return (skin+silver*relief*(.034*rim+wet*(.2+mottle)))*PowerVal;
    """
    eye=r"""
        // Saccade before the head moves. The reflected window stays on the
        // cornea while the iris tracks the viewer underneath it.
        float2 gaze=lerp(float2(-.52,-.19),float2(.12,.07),smoothstep(7.73,7.82,Phase));
        gaze+=float2(-.14,-.08)*smoothstep(8.82,8.90,Phase);
        float2 uv=Coord-gaze;
        float r=length(uv);
        float pupil=.35-.09*smoothstep(.56,1.3,PowerVal);
        float iris=smoothstep(pupil-.05,pupil+.04,r)*(1.-smoothstep(.53,.65,r));
        float white=smoothstep(.64,.79,r)*(1.-smoothstep(.76,1.66,abs(Coord.x)));
        float shade=1.-.88*smoothstep(.06,.64,Coord.y);
        float2 q=(Coord-float2(-.24,.103))*float2(.8,1.38);
        float spark=exp(-dot(q,q)*46.)*(.105+.23*smoothstep(7.68,7.83,Phase));
        float3 tint=float3(.55,.81,.89);
        return (tint*(.00038+.011*white*shade+spark)+float3(.015,.018,.018)*iris*shade)*PowerVal;
    """
    cloth=light+"float2 st=Coord*1.93;"+noise+r"""
        float silk=saturate(abs(Paint.r-Paint.b)*3.);
        float2 thread=Coord*float2(3.3,4.8);
        float weave=sin(thread.x*6.28)*cos(thread.y*6.28);
        float nap=.82+.31*mottle+.084*weave*saturate(1.-length(fwidth(thread)));
        float3 diffuse=Paint.rgb*float3(.89,.97,.98)*(.006+.046*key*key);
        float lustre=.009*pow(mirror,8.)+.015*pow(mirror,32.);
        float scatter=saturate((Paint.r+Paint.b)*2.9);
        return (diffuse*(1.+.22*silk)+silver*(.024*rim+lustre*(.18+silk))*scatter)*nap*PowerVal;
    """
    hair=light+r"""
        // Longitudinal variation in each lock. Keep fine silvery strands
        // concentrated on the edge facing the sky, leaving a dark solid mass.
        float strand=Coord.x*19.+.24*sin(Coord.y*8.);
        float breakup=.74+.24*cos(strand)*saturate(1.-fwidth(strand)*.18);
        float lobes=.031*pow(mirror,20.)+.091*pow(mirror,68.);
        float damp=saturate(Paint.r*7.4);
        float fringe=(.041*rim+.012*skylight*skylight)*(.23+.77*damp);
        return silver*((.003+.024*key)*Paint.r+breakup*(fringe+damp*lobes))*PowerVal;
    """
    metal=light+r"""
        float spec=.17*pow(mirror,40.)+.24*pow(mirror,132.);
        float rail=exp(-pow(abs(refl.z-.16),2.)*310.)*smoothstep(.1,.85,-refl.y);
        float amount=saturate(.35+Paint.r+Paint.g);
        return (Paint.rgb*(.018+.091*key*key)+silver*amount*(spec+.04*rim+.049*rail))*PowerVal;
    """
    lens=light+r"""
        // Two thin crossbars reflected by the curved lens. The reflected
        // patch leaves the pupil as the visitor changes her head angle.
        float x=refl.x+.67-.18*Phase;
        float y=refl.z+.14-.41*Phase;
        float patch=exp(-x*x*8.-y*y*18.);
        float crossbar=exp(-x*x*1320.)+.55*exp(-y*y*1820.);
        return silver*(.003+patch*(.077+.33*crossbar)+.009*rim)*PowerVal;
    """
    mist=r"""
        float2 p=Coord;
        float2 st=p*float2(12.,6.)+float2(ClockNow*.042,.26*sin(p.x*9.));
    """+noise+r"""
        float2 d=(p-float2(-.087,.087))*float2(5.7,3.3);
        float glow=exp(-dot(d,d));
        float2 w=(p-float2(.231,-.153))*float2(1.63,1.);
        float fall=dot(w,w);
        float lamps=.013*exp(-fall*230.)+.067*exp(-fall*9900.);
        float haze=(.092+.144*smoothstep(-.32,.27,p.y)+.79*glow)*(.71+.48*mottle);
        return DyeColor*PowerVal*haze+float3(1.,.47,.21)*lamps;
    """
    rain=r"""
        float2 uv=Coord+float2(.157,.083)*Phase;
        float2 edge=abs(Coord*2.-1.);
        float pane=1.-smoothstep(.953,1.,max(edge.x,edge.y));
        if (Phase>1.5) {
            // Separate the wind-driven curtain in the yard from beads
            // clinging to the glass, including their speeds and depths.
            float rain=0.;
            [unroll] for (int j=0;j<2;++j) {
                float2 p=float2(uv.x-(.086+.018*j)*uv.y,uv.y)*float2(182.+83.*j,12.+4.*j);
                float col=floor(p.x);
                float id=frac(sin(col*15.18+3.4*j)*8712.4);
                p.y-=ClockNow*(4.3+id*3.+1.6*j);
                float flash=frac(sin(col*47.13+floor(p.y)*9.3)*871.71);
                float2 delta=frac(p)-float2(.15+.69*id,.5);
                rain+=(1.-smoothstep(.01,.13,abs(delta.x)))*(1.-smoothstep(.04,.4,abs(delta.y)))
                      *smoothstep(.51,.96,flash);
            }
            return pane*rain*.61;
        }
        // Break the reflection around each meniscus. Let individual
        // droplets stall and accelerate down a wavering capillary track.
        float2 p=uv*float2(71.,12.);
        float seed=frac(sin(dot(floor(p),float2(15.13,39.72)))*9482.26);
        float cycle=frac(ClockNow*(.062+.133*seed)+3.48*seed);
        float down=.18*cycle+.52*smoothstep(.32,.67,cycle)+.30*smoothstep(.78,1.,cycle);
        float y=frac(p.y)-down*.79-.112;
        float x=frac(p.x)-.153-.68*seed+.021*sin(p.y*11.+seed*8.)+.012*cos(p.y*17.);
        float k=length(float2(x,y*1.67));
        float lip=(1.-smoothstep(.009,.034,abs(k-.059)))*saturate(.38-x*6.+y*8.);
        float trail=(1.-smoothstep(.002,.024,abs(x)))*smoothstep(-.57,-.08,y)*step(y,-.029);
        float stream=(lip+.23*trail)*smoothstep(.68,.91,seed)*sin(cycle*3.14159);
        float2 c=uv*float2(193.,84.);
        float id=frac(sin(dot(floor(c),float2(31.1,73.852)))*9517.24);
        float2 q=frac(c)-.5+.26*float2(sin(id*41.),cos(id*17.));
        float speck=(1.-smoothstep(.05,.154,length(q*float2(1.,.76))))*smoothstep(.67,.96,id);
        float clear=.36+.64*smoothstep(.024,.213,length((Coord-float2(.28,.721))*float2(1.,.59)));
        return pane*clear*(stream+.27*speck);
    """
    return {
        'WatcherEye':(1,None,None,None,eye,None),
        'Umbra':(1,None,None,None,skin,None),
        'UmbralCloth':(1,None,None,None,cloth,None),
        'WetHair':(1,None,None,None,hair,None),
        'Spectacles':(1,None,None,None,metal,None),
        'GlassLens':(3,None,None,None,lens,'return .235;'),
        'NightMist':(3,None,None,None,mist,'return .58*(1.-smoothstep(.63,.99,max(abs(Coord.x),abs(Coord.y))));'),
        'RainFilm':(5,None,None,None,'return DyeColor*PowerVal;',rain)
    }
