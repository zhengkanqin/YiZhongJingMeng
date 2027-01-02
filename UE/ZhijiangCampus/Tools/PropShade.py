"""Bake local contact shading for near-camera components without a runtime shadow map.

Sample the meshes in common bind coordinates. Occluders are rasterized as a point
cloud against a deterministic sequence of directions. Keep emissive markings clear.
"""
from math import pi,cos,sin,sqrt
import numpy as np

def near_shade(parts,step=.16,rays=42,materials=('Parker','Glove','Ripstop','Grip','Oxide','Cloth','SilkSteel')):
    keep=[]
    for part in parts:
        for mat,chunks in part.items():
            if mat in materials:
                keep.extend(chunks)
    if not keep:return
    base=np.concatenate([a[:,:6] for a,i in keep])
    pos,nrm=base[:,:3],base[:,3:]
    # The contact map uses only a short radius. Sample larger triangles more densely
    # so undersides of grips and webs between fingers stay continuous.
    rng=np.random.default_rng(713)
    tri=np.concatenate([a[t,:3] for a,t in keep])
    area=np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1)*.5
    count=np.clip(np.ceil(area/(step*step*.48)),1,4096).astype(int)
    idx=np.repeat(np.arange(len(tri)),count)
    bary=rng.random((len(idx),2))
    bary[bary.sum(axis=1)>1]=1.-bary[bary.sum(axis=1)>1]
    samples=(tri[idx,0]+(tri[idx,1]-tri[idx,0])*bary[:,:1]+(tri[idx,2]-tri[idx,0])*bary[:,1:])
    cloud=np.vstack([pos,samples])
    weight=np.zeros(len(pos))
    total=np.zeros(len(pos))
    for j in range(rays):
        v=(j+.5)/rays*2.-1.
        u=(1.+sqrt(5.))*pi*j
        r=sqrt(1.-v*v)
        axis=np.array([r*cos(u),r*sin(u),v])
        right=np.array([-sin(u),cos(u),0.])
        cam=np.stack([right,np.cross(axis,right),axis])
        # einsum avoids spinning up a threaded BLAS pool for a 3x3 matrix.
        xyz=np.einsum('ij,kj->ki',cam,cloud)
        ij=np.floor((xyz[:,:2]-xyz[:,:2].min(axis=0))/step).astype(np.int32)
        nx,ny=ij.max(axis=0)+1
        bins=ij[:,1]*nx+ij[:,0]
        depth=np.full(nx*ny,-1e6)
        np.maximum.at(depth,bins,xyz[:,2])
        diff=depth[bins[:len(pos)]]-xyz[:len(pos),2]
        dot=np.maximum(0,np.einsum('ij,j->i',nrm,axis))
        bias=step*(.48+.50*(1-dot))
        total+=dot
        weight+=dot*np.clip((diff-bias)/step,0,1)*np.clip((11.-diff)*.139,.123,1.)
    unoccluded=1.-np.clip(weight/np.maximum(.01,total),0,1)
    # Smooth within a connected region only. Do not bleed across edges, markings
    # or independent fingers. Clamp the floor to retain the leather's blue tint.
    offset=0
    for a,t in keep:
        light=unoccluded[offset:offset+len(a)]
        offset+=len(a)
        idx=t.ravel()
        joined=np.repeat(light[t].mean(axis=1),3)
        count=np.bincount(idx,minlength=len(a))
        soft=(np.bincount(idx,joined,minlength=len(a))+light*2)/(count+2)
        brightness=.227+.773*(.66*light+.34*soft)**1.593
        a[:,8:11]*=brightness[:,None]

def bake(models,selected):
    if 'Broom' in selected:
        near_shade([models['Broom']],.139,38,('BroomCane','BroomStraw','BroomCord'))
    if 'WatcherHead' in selected or 'Watcher' in selected:
        # Bake the moving parts independently. Cast short contact shadows
        # from the frames and the fringe, leaving the lenses and eyes clear.
        # A neutral, translated head shades the cowl under the chin only.
        head=models['WatcherHead']
        if 'Watcher' in selected:
            skull=head['Umbra'][0]
            neutral=skull[0].copy()
            neutral[:,:3]+=(-7.4,0.,155.3)
            near_shade([models['Watcher'],{'Umbra':[(neutral,skull[1])]}],.35,36,
                       ('Umbra','UmbralCloth','Spectacles'))
        if 'WatcherHead' in selected:
            near_shade([head],.191,52,('Umbra','WetHair','Spectacles'))
    groups=[
        ('Kite','KiteSlide'),('Rook','RookSlide'),('Dusk','DuskBolt'),('Reed','ReedBolt'),
        ('PistolGlove','PistolThumb','PistolIndex','SupportGlove'),
        ('RifleGlove','RifleThumb','RifleIndex'),('FrontGlove',),
        ('LoadPistol',),('LoadRifle',),('CastGlove',),('ReleaseGlove',),('CharmGlove',),
        ('SleeveL',),('SleeveR',),('KiteMag',),('RookMag',),('DuskMag',),('ReedMag',),('Mist',),('Pulse',),
        ('Torch',),('MeleeGlove',),('ExamGlove','Pen'),
        ('CanGlove',),('CupGlove',),('BagGlove',),('ChopstickGlove',),('PinchGlove',)]
    for name in ('Noodles','Chips','NoodleBite','ChipBite','Coke','CokeZero','Pepsi','PepsiZero'):
        if name in selected:
            near_shade([models[name]],.128,28,('SnackLabel','SnackFood','Paper','SilkSteel'))
    for group in groups:
        if any(x in selected for x in group):
            small='Glove' in group[0] or group[0].startswith('Load')
            near_shade([models[k] for k in group],.139 if small else .221,48 if small else 32)
