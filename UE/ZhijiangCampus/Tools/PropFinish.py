"""Tileable relief, reflectance and wear fields for the close-up props.
R stores lightness, G is the roughness control and B selects worn material.
The normal field is differentiated from the same height samples across tile seams.
"""
from math import tau
import numpy as np


def maps(name):
    if name=='SnackLabel':
        import SnackArt
        return SnackArt.atlas()
    if name=='BookPlate':
        import BookSpirits
        return BookSpirits.print_atlas()
    if name not in ('Parker','Oxide','Grip','Glove','Ripstop','Bamboo','Paper','SilkSteel','Talisman',
                    'BroomCane','BroomStraw','BroomCord'):
        return ()
    rng=np.random.default_rng(1172+sum(ord(c)*(j+1) for j,c in enumerate(name)))
    metal=name in ('Parker','Oxide','SilkSteel')
    n=1024 if metal else 512
    v,u=np.mgrid[:n,:n]/n
    def noise(x,y):
        field=rng.standard_normal((y,x))
        ix=(u*x).astype(int)
        iy=(v*y).astype(int)
        def fade(a):return a*a*(3-2*a)
        a,b=fade(u*x-ix),fade(v*y-iy)
        row0=field[iy,ix]*(1-a)+field[iy,(ix+1)%x]*a
        row1=field[(iy+1)%y,ix]*(1-a)+field[(iy+1)%y,(ix+1)%x]*a
        return row0*(1-b)+row1*b
    fine=noise(318,318)
    fleck=noise(134,117)
    broad=noise(7,8)+.57*noise(23,19)+.32*noise(41,42)
    if metal:
        satin=name=='SilkSteel'
        parker=name=='Parker'
        horizontal=noise(6,654)+.5*noise(24,396)
        polish=noise(17,73)
        cut=np.zeros((n,n))
        for j in range(185 if not satin else 98):
            # Short intersecting hairline marks, random orientations, periodic in both axes.
            length=rng.uniform(15,162)
            angle=rng.normal(.1,.19 if j%4 else .89)
            q=np.linspace(-.5,.5,int(length*2))
            x=np.rint(rng.uniform(0,n)+q*length*np.cos(angle)).astype(int)%n
            y=np.rint(rng.uniform(0,n)+q*length*np.sin(angle)).astype(int)%n
            cut[y,x]=np.maximum(cut[y,x],rng.uniform(.38,.97)*(1.-4*q*q))
        scar=cut+.55*np.roll(cut,1,0)+.42*np.roll(cut,-1,0)
        rub=np.clip((.64*polish+.53*fine+broad*.62-1.51)*1.86,0,1)
        tooth=.065*horizontal+.032*fine+.023*fleck+.023*polish
        h=tooth*(.35 if satin else .53 if parker else .91)-.31*scar-.026*rub
        l=.54+tooth+.028*broad+.38*scar+.085*rub
        r=(.172 if satin else .227 if parker else .389)+.027*broad+.04*polish+.027*fine-.066*rub-.137*scar
        w=.87*scar+.083*rub
        strength=.65
    elif name in ('Bamboo','BroomCane','BroomStraw'):
        cut=u*33+.46*noise(10,2)+.43*np.sin(tau*v*2)
        fibers=.65*noise(192,8)+.35*noise(310,6)
        rings=np.sin(tau*cut)
        h=.08*rings+.11*fibers+.039*fine
        l=.56+.082*rings+.13*fibers+.069*broad+.024*fine
        r=.5+.061*broad+.09*fibers
        w=np.maximum(0,fibers-1.2)
        strength=.37
        if name=='BroomStraw':
            reed=np.sin(tau*(u*18.+.19*noise(36,2)))
            h=.18*reed+.22*fibers+.036*fine
            l=.55+.12*reed+.137*fibers+.06*broad
            r=.78+.071*fibers+.026*fine
            strength=.63
    elif name in ('Paper','Talisman'):
        fibers=noise(24,344)+noise(269,23)
        h=.054*fibers+.05*fine+.086*broad
        l=.612+.022*fibers+.04*broad+.023*fine
        r=.819+.06*fine
        w=np.maximum(0,fibers-1.9)
        strength=.44
    elif name=='Grip':
        tooth=np.sin(tau*26*(u+v))*np.sin(tau*26*(u-v))
        bevel=np.clip(tooth*1.7,-.53,.53)
        h=.42*bevel+.07*fleck+.1*fine
        l=.53+.17*bevel+.041*broad+.037*fleck+.054*fine
        r=.671-.114*bevel+.052*fleck
        w=np.maximum(0,2*fine-3.8)
        strength=.92
    else:
        pitch=36 if name=='Ripstop' else 54
        x=round(pitch*.4)*v+u*pitch
        y=v*pitch-round(pitch*.4)*u
        thread=np.cos(tau*x)*np.sin(tau*y*.5)**2+np.cos(tau*y)*np.cos(tau*x*.5)**2
        seam=np.maximum(np.cos(tau*(u*6+v*2)),np.cos(tau*(v*6-u*2)))
        bands=np.clip((seam-.955)*22,0,1) if name=='Ripstop' else 0
        h=.193*thread+.137*bands+.034*fine
        l=.53+.11*thread+.16*bands+.048*fleck+.07*fine+.038*broad
        r=.73-.085*thread+.042*fleck
        w=np.clip((fine-1.91)*.33,0,1)
        strength=.72
    normal=np.dstack(((np.roll(h,1,1)-np.roll(h,-1,1))*strength,
                      (np.roll(h,1,0)-np.roll(h,-1,0))*strength,np.ones_like(h)))
    normal/=np.linalg.norm(normal,axis=2,keepdims=True)
    def bgra(p):
        return np.round(np.clip(np.dstack((p[:,:,::-1],np.ones_like(u))),0,1)*255).astype(np.uint8)
    # The colour sampler converts the coating map back to linear values.
    return (bgra(np.clip(np.dstack((l,r,w)),0,1)**(1/2.2)),bgra(.5+.5*normal))

