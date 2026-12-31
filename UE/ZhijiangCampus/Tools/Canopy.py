"""Offline tree detailing. Metres in UE axes, one reusable mesh per grove variant."""
import numpy as np


def clusters(verts, faces):
    # The GLB splits the seam vertices. Weld for the connected-component query only.
    unique, group=np.unique(np.round(verts,4),axis=0,return_inverse=True)
    group=group.reshape(-1)
    links=list(range(len(unique)))
    def find(a):
        while links[a]!=a:
            links[a]=links[links[a]]
            a=links[a]
        return a
    for a,b,c in group[faces]:
        a=find(a); links[find(b)]=a; links[find(c)]=a
    labels=np.asarray([find(i) for i in group])
    for k in np.unique(labels):
        yield np.flatnonzero(labels==k)


def unit(v):
    return v/np.maximum(np.linalg.norm(v,axis=-1,keepdims=True),.00001)


def bark(v,n,faces):
    """Wrap the grain down each tapered limb using its own two end rings."""
    normals=n.copy()
    uv=np.zeros((len(v),2),'f')
    colors=np.broadcast_to([.30,.249,.197],v.shape).copy()
    for ids in clusters(v,faces):
        p=v[ids].astype('d')
        cloud=np.unique(p.round(5),axis=0)
        if len(cloud)<6: continue
        axis=np.linalg.eigh(np.cov(cloud.T))[1][:,-1]
        across=(cloud-cloud.mean(0))@axis>0.
        base,top=cloud[~across].mean(0),cloud[across].mean(0)
        if top[2]<base[2]:
            base,top=top,base
        axis=unit(top-base)
        up=(p-base)@axis
        radial=p-base-up[:,None]*axis
        outward=unit(radial)
        tangent=unit(np.cross(axis,[1.,0.,0.] if abs(axis[0])<.9 else [0.,1.,0.]))
        side=np.cross(axis,tangent)
        turn=np.arctan2(radial@side,radial@tangent)/np.pi*.5
        # Each face already has its own vertices. Unwrap to the closest copy
        # of the U coordinate at that face's normal, preserving a clean seam.
        src=n[ids]
        facing=np.arctan2(src@side,src@tangent)/np.pi*.5
        u=turn+np.round(facing-turn)
        span=np.linalg.norm(top-base)
        repeats=max(1,round(np.linalg.norm(radial,axis=1).mean()*2*np.pi/.78))
        uv[ids,0]=u*repeats+.131*base[0]
        uv[ids,1]=(up+base[2])*.61+.074*base[1]
        caps=np.abs(src@axis)>.92
        uv[ids[caps]]=np.column_stack((radial[caps]@tangent,radial[caps]@side))*1.5
        normals[ids[~caps]]=unit(.82*outward[~caps]+.18*src[~caps])
        colors[ids]*=(.83+.14*np.clip(up/span,0.,1.)+.055*np.sin(turn*18.85))[:,None]
    return normals,uv,colors


def shell(d,phase):
    # Evaluate on direction rather than on index, so a split vertex at a
    # normal or UV seam has exactly the same displacement on either face.
    x,y,z=np.moveaxis(d,-1,0)
    waves=np.sin(5.5*x+2.4*z+phase)*np.sin(5.8*y-3.3*z-phase)
    return .752+.100*waves+.048*np.sin(6.7*z+3.1*x-2.8*y)


def canopy(v,n,f,color,local,rnd):
    """Crinkled distant silhouette plus a sparse overlapping mantle of twig fans."""
    v=v.copy()
    n=n.copy()
    colors=np.broadcast_to(color,v.shape).copy()
    batches=[]
    radial_budget=np.linalg.norm(v[:,:2],axis=1).max()*1.08
    # Keep species colour, with a cooler shaded side and warmer new growth.
    # The GLB already provides brighter yellow-green on the upper lobes.
    tone=color*np.array([.645,.748,1.04])/(1.+.87*max(0.,max(color)-.13))
    up=np.array([0.,0.,1.])
    for ids in clusters(v,f):
        p=v[ids]
        low,high=p.min(0),p.max(0)
        extent=(high-low)*.5
        bush=bool(local and .31<max(extent[:2])<.64 and .21<high[2]<1.4)
        if not bush and (len(ids)<12 or extent.min()<.5 or high[2]<1.65): continue
        center=(high+low)*.5
        phase=rnd.uniform(0.,np.pi*2.)
        d=unit((p-center)/extent)
        shape=shell(d,phase)
        scale=extent.copy()
        scale[2]*=.94 if bush else .91
        # Eliminate spikes on the original faceted lobes without adding to
        # their vertex budget. Tuck the lower side into the branch shadow.
        v[ids]=center+d*shape[:,None]*scale
        n[ids]=unit(d+.20*up)
        ambient=.64+.15*d[:,2]+.54*(shape-.75)
        colors[ids]=tone*ambient[:,None]
        count=10 if bush else 79 if local else 48
        # Fibonacci coverage, with each card lying across the outside of the
        # lobe rather than aimed straight at the viewer through its edge.
        phi=phase+np.arange(count)*2.39996323
        z=(np.arange(count)+rnd.random(count))*2/count-1
        r=np.sqrt(1-z*z)
        D=np.stack([np.cos(phi)*r,np.sin(phi)*r,z],axis=1)
        D=unit(D+rnd.normal(0,.093,D.shape))
        tangent=unit(np.cross(D,rnd.normal(0,1,D.shape)))
        downhill=D*D[:,2,None]-up
        flow=unit(tangent+.64*downhill)
        side=unit(np.cross(D,flow))
        radius=shell(D,phase)[:,None]
        spread=rnd.uniform(.46,.78,(count,1))*(1.11 if bush else .87 if local else 1.)
        width=spread*rnd.uniform(.79,1.05,(count,1))
        # A recessed stem, an arched middle, and a descending outer branch.
        # Keep the silhouette open at the tips. Shorten the lower edge to
        # match transparent parts of the twig texture and reduce overdraw.
        twist=rnd.uniform(-.14,.14,(count,1))
        stem=D*(radius-.145)-flow*(.47*spread)
        middle=D*(radius+.084)+side*twist
        tip=D*(radius+rnd.uniform(.074,.285,(count,1)))+flow*(.61*spread)+side*twist*.41
        def span(a,w):return np.stack((a-side*width*w,a+side*width*w),axis=1)
        points=np.concatenate((span(stem,.38),span(middle,.50),span(tip,.42)),axis=1)
        points=center+points*scale
        # Uniformly shorten a complete branch if it exceeds the clearance.
        extent_ratio=np.abs((points-center)/extent).max(axis=(1,2))
        points=center+(points-center)*np.minimum(1.,1.11/extent_ratio)[:,None,None]
        if not local:
            xy=points[:,:,:2]
            xy*=np.minimum(1.,radial_budget/np.maximum(np.linalg.norm(xy,axis=-1,keepdims=True),.0001))
        normals=unit(.57*D[:,None,:]+.43*unit(points-center)+.37*up+.084*flow[:,None,:])
        # Four distinct leaf fans, each with a safe inset for texture mips.
        uv=np.array([[.008,.992],[.992,.992],[.008,.5],[.992,.5],[.008,.008],[.992,.008]])
        uv=(uv[None,:,:]+rnd.integers(0,2,(count,1,2)))*.5
        base=tone*rnd.uniform(.83,1.11,(count,1))
        base*=(.94+.21*D[:,2,None])
        base*=np.column_stack((rnd.uniform(.86,1.13,count),np.ones(count),rnd.uniform(.91,1.15,count)))
        tint=np.clip(base[:,None,:]*np.array([[.54,.59,.66],[.56,.60,.67],[.89,.92,.9],
                                             [.92,.95,.91],[1.26,1.15,.94],[1.19,1.12,.96]]),0,1)
        ix=(np.arange(count)[:,None]*6+np.array([[0,1,2,2,1,3,2,3,4,4,3,5]])).reshape(-1,3)
        batches.append((points.reshape(-1,3),normals.reshape(-1,3),uv.reshape(-1,2),tint.reshape(-1,3),ix))
    return v,n,colors,batches

def whitewash(v,n,faces):
    """A fluted root collar and weathered lime coating on the existing trunk."""
    batches=[]
    for ids in clusters(v,faces):
        p=v[ids]
        low,high=p.min(0),p.max(0)
        centre=(high[:2]+low[:2])*.5
        radius=(high[:2]-low[:2]).mean()*.5
        # The trunk already tapers inside the original whitewash. Model this as
        # a continuous sleeve with a chipped edge instead of intersecting roots.
        sides=14
        a=np.linspace(0,np.pi*2,sides+1)
        phase=centre[0]*1.7+centre[1]*.63
        lobes=(.5+.5*np.cos(5*a+phase))**2
        flank=np.cos(3*a+phase*.58)*.41+np.cos(7*a+phase)*.20
        chip=.033*np.sin(3*a+phase)+.015*np.sin(6*a+phase)
        h=high[2]-low[2]
        axis=np.column_stack((np.cos(a),np.sin(a)))
        vertices=[];tints=[];normals=[];tex=[];ix=[]
        rings=[(-.049,1.10,.47,[.116,.079,.058]),(.061,1.057,.32,[.22,.177,.135]),
               (.192,1.017,.10,[.54,.522,.451]),(.41,.966,.021,[.71,.715,.673]),
               (.965,.845,0.,[.779,.776,.728]),(.996,.84,0.,[.72,.709,.68]),
               (1.004,.834,0.,[.281,.235,.18]),(1.017,.72,0.,[.29,.239,.18])]
        for i,(t,r,flare,tone) in enumerate(rings):
            size=radius*(r+lobes*flare+.032*flank)
            z=low[2]+t*h+(chip if i>=4 else .34*chip)
            xyz=np.column_stack((centre+axis*size[:,None],z))
            vertices.extend(xyz)
            normals.extend(unit(np.column_stack((axis,np.full(len(a),.056+flare*.86)))))
            tex.extend(np.column_stack((a/np.pi+phase*.76,z*.68)))
            tints.extend(np.asarray(tone)*(.91+.125*flank+.073*np.sin(5*a+t*4))[:,None])
            if i:
                for j in range(sides):
                    k=(i-1)*(sides+1)+j
                    ix.extend(((k,k+sides+1,k+1),(k+1,k+sides+1,k+sides+2)))
        batches.append(tuple(np.asarray(x) for x in (vertices,normals,tex,tints,ix)))
    return batches
