"""Leaf sprays fitted to the tree crowns in the supplied mesh, without changing trunk placement."""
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

def canopy(v,n,f,color,local,rnd):
    """Build layered leaf cards with a denser, recessed core. Return compact geometry for one HISM variant."""
    v=v.copy()
    n=n.copy()
    colors=np.broadcast_to(color,v.shape).copy()
    batches=[]
    for ids in clusters(v,f):
        p=v[ids]
        low,high=p.min(0),p.max(0)
        extent=(high-low)*.5
        bush=bool(local and .31<max(extent[:2])<.64 and .21<high[2]<1.4)
        if not bush and (len(ids)<12 or extent.min()<.5 or high[2]<1.65): continue
        center=(high+low)*.5
        delta=p-center
        # The close-range canopy and the far mesh share shape and tint.
        fac=(.77 if local else .79)+rnd.uniform(-.055,.04,(len(ids),1))
        v[ids]=center+delta*fac
        n[ids]=unit(delta+np.array([0.,0.,.31]))
        colors[ids]=color*rnd.uniform(.51,.93,(len(ids),1))
        count=13 if bush else 152 if local else 85
        phi=rnd.random()*6.28+np.arange(count)*2.399963
        z=(np.arange(count)+rnd.random(count))*2/count-1
        r=np.sqrt(1-z*z)
        D=np.asarray([np.cos(phi)*r,np.sin(phi)*r,z]).T
        D=unit(D+rnd.normal(0,.085,D.shape))
        reach=D*extent
        side=unit(np.cross(D,unit(rnd.normal(0,1,D.shape))))
        bend=unit(np.cross(side,D))
        length=np.mean(extent)*rnd.uniform(.34,.66,(count,1))
        width=length*rnd.uniform(.68,1.28,(count,1))
        anchor=center+reach*rnd.uniform(.57,.81,(count,1))
        top=anchor+unit(D+.24*bend+np.array([0.,0.,-.12]))*length
        tip=top+reach*rnd.uniform(.02,.16,(count,1))
        def span(a): return np.stack([a-.5*width*side,a+.5*width*side],axis=1)
        middle=.48*anchor+.52*tip+length*bend*rnd.uniform(-.18,.22,(count,1))
        points=np.concatenate((span(anchor),span(middle),span(tip)),axis=1)
        normals=unit(.65*D+np.array([0.,0.,.6]))
        normals=unit(normals[:,None,:]+rnd.normal(0,.113,points.shape))
        # Four independent spray shapes with space between their edges for mip filtering.
        uv=np.array([[.012,.986],[.986,.986],[.012,.5],[.986,.5],[.012,.012],[.986,.012]])
        uv=(uv[None,:,:]+rnd.integers(0,2,(count,1,2)))*.5
        base=color[None,None,:]*rnd.uniform(.76,1.18,(count,1,1))
        base*=np.array([1.07,1.04,.99])[None,None,:]
        base*=1.+.12*D[:,2,None,None]
        tint=np.clip(base*np.array([.51,.54,.9,.93,1.18,1.1])[None,:,None],0,1)
        ix=(np.arange(count)[:,None]*6+np.array([[0,1,2,2,1,3,2,3,4,4,3,5]])).reshape(-1,3)
        batches.append((points.reshape(-1,3),normals.reshape(-1,3),uv.reshape(-1,2),tint.reshape(-1,3),ix))
    return v,n,colors,batches


