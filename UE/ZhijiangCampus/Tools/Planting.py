"""Fit whole planted instances to the final UE campus. Coordinates are north/east metres."""
import json
import math
import numpy as np
import shapely as sh
from Canopy import clusters

# Independent bounding boxes for the individual wings, covered passages, and
# dormitory instances. Do not merge a courtyard with its surrounding buildings.
SHELLS = {'Gate','Gatehouse','Culture','CoreMasonry','MainStairs','CultureEast','CultureWest',
          'Arts','Gym','Auditorium','Residence','Dining','CanteenUpper','Kitchen',
          'Stand','Streetlight','Lantern','GardenStone','Hall','GardenLion'}
WINGS = ('_West','_East','_FrontWest','_FrontEast','_Bridge','_Walk')
# Includes 2.5 cm branch movement, float quantisation, plus a visible air gap.
AIR = .24

def vertices(sec):
    return np.concatenate([v for batches in sec.values() for v,*_ in batches])

def world_xy(xy, pose):
    e,_,s=pose.get('translation',(0,0,0))
    sx,_,sy=pose.get('scale',(1,1,1))
    q=pose.get('rotation',(0,0,0,1))
    a=-2*math.atan2(q[1],q[3])
    c,d=math.cos(a),math.sin(a)
    return (xy*[sy,sx]) @ np.array([[c,d],[-d,c]])+[-s,e]

def top(v,indices):
    t=v[np.asarray(indices).reshape(-1,3)]
    return t[(np.ptp(t[:,:,2],axis=1)<.0001)&(t[:,:,2].max(1)>-.01),:,:2]

def box(xy):
    return sh.box(*xy.min(0),*xy.max(0))

def projected(tris):
    # Exclude panels and gables seen edge-on, which project to a line.
    a,b,c=tris.transpose(1,0,2)
    ab,ac=b-a,c-a
    return sh.polygons(tris[np.abs(ab[:,0]*ac[:,1]-ab[:,1]*ac[:,0])>.00001])

def place_lamps(poses):
    for p in poses:
        e,h,s=p['translation']
        if abs(e)==131 and s==-145:e=math.copysign(126,e)
        if abs(e)==33.64 and s==-28.7:s=-22.2
        p['translation']=[e,h,s]

class Plan:
    def __init__(self,paths):
        self.structures=[]
        self.walk=[]
        self.beds=[]
        self.gardens=[]
        for runs in json.loads(paths.read_text(encoding='utf8')).values():
            for _,e,n,E,N,w,_ in runs:
                self.walk.append(sh.buffer(sh.LineString([(n,e),(N,E)]),w/2,cap_style='flat'))

    def observe(self,name,sections,poses):
        if name in SHELLS or name.endswith(WINGS):
            v=vertices(sections)
            # Ignore the approach paving and foundations beyond the eaves.
            above=v[v[:,2]>.78]
            xy=(above if len(above) else v)[:,:2]
            self.structures.extend(box(world_xy(xy,p)) for p in poses)
            if name=='Residence':
                self.walk.extend(box(world_xy(v[:,:2],p)) for p in poses)
        elif name=='Apartment':
            # Individual roofs of the staff apartments leave two planted courts.
            for v,_,_,_,ix in sections['roof']:
                self.structures.extend(projected(v[np.asarray(ix).reshape(-1,3),:2]))
        elif name in ('Ground','Lake','Perimeter','Plaza','Terrace'):
            for surface,batches in sections.items():
                for v,_,_,_,ix in batches:
                    if name=='Ground' and surface=='roof':
                        self.structures.extend(sh.polygons(top(v,ix)))
                    elif name=='Perimeter' and surface=='roof':
                        self.walk.extend(sh.polygons(top(v,ix)))
                    elif name=='Terrace':
                        hi=v[np.asarray(ix).reshape(-1,3)]
                        self.walk.extend(projected(hi[hi[:,:,2].min(axis=1)>.02,:,:2]))
                    elif surface in ('pave','asphalt','lake') or name=='Plaza':
                        self.walk.extend(sh.polygons(top(v,ix)))
        elif name in ('Track','Courts','Basketball','Fence'):
            self.walk.append(box(vertices(sections)[:,:2]))
        elif name.endswith('_Garden'):
            self.walk.append(box(vertices(sections)[:,:2]))
            self.gardens.append((name,sections))

    def settle(self,groves,crowns,out):
        # Handle near and far geometry in a single pass. All testing is off-line:
        # the runtime loads the corrected HISM transforms directly from the map.
        E=sh.STRtree(self.structures)
        P=sh.STRtree(self.walk+self.beds)
        def clearance(tree,xy):
            points=sh.points(xy)
            return sh.distance(points,tree.geometries[tree.nearest(points)])
        items=[]
        for i,(sec,poses) in enumerate(groves):
            cloud=np.vstack([vertices(sec),vertices({'Spray':crowns[i]})])
            radius=np.linalg.norm(cloud[:,:2],axis=1).max()
            for pose in poses:
                e,z,s=pose['translation']
                # Distant skyline trees are outside all of the playable buildings.
                if -361<e<195 and -76<-s<338:
                    items.append((i,pose,[-s,e],radius))
        xy=np.array([p for _,_,p,_ in items])
        scale=np.array([max(p['scale'][0],p['scale'][2]) for _,p,_,_ in items])
        radii=np.array([r for *_,r in items])*scale
        room=clearance(E,xy)
        lane=clearance(P,xy)
        root=.487*scale+.13
        hit=room<radii+AIR
        blocked=hit|(lane<root)
        active=np.ones(len(xy),dtype=bool)
        moved=slim=0
        # Do not move a complete tree across a wide road. Prefer a nearby
        # point on its row, then a slightly narrower crown, finally another
        # location within the same lawn. Never leave just a floating crown.
        t=np.arange(24)*math.pi/12
        directions=np.stack([np.cos(t),np.sin(t)],axis=1)
        delta=np.vstack([np.zeros((1,2))]+[r*directions for r in (.32,.68,1.08,1.56,2.12,2.83,3.65,4.7,5.9,7.25)])
        travel=np.linalg.norm(delta,axis=1)
        cost=travel+.41*np.min(np.abs(delta),axis=1)
        for j in np.flatnonzero(blocked):
            i,pose,_,_=items[j]
            candidates=xy[j]+delta
            depth=clearance(E,candidates)
            foot=clearance(P,candidates)
            factor=np.minimum(1.,(depth-AIR-.01)/radii[j])
            ok=(factor>=.64)&(foot>=root[j])
            around=np.linalg.norm(xy-xy[j],axis=1)<11.
            around[j]=False
            others=xy[around & active]
            if len(others):
                gap=np.linalg.norm(candidates[:,None,:]-others,axis=2).min(axis=1)
                ok&=(gap>=2.65)|(travel<.001)
            # Lines through the source road edge are fine for a tree mistakenly
            # placed on a sidewalk. Other roots must stay on the same side.
            if lane[j]>=root[j] and np.any(ok[1:]):
                eligible=np.flatnonzero(ok&(travel>1.))
                if len(eligible):
                    lines=sh.linestrings(np.stack([np.broadcast_to(xy[j],(len(eligible),2)),candidates[eligible]],1))
                    rows,_=P.query(lines,predicate='intersects')
                    ok[eligible[rows]]=False
            if not ok.any():
                active[j]=False
                continue
            k=np.argmin(np.where(ok,cost+(1.-factor)*9.,np.inf))
            xy[j]=candidates[k]
            moved+=int(k>0)
            pose['translation']=[float(xy[j,1]),pose['translation'][1],float(-xy[j,0])]
            if factor[k]<1.:
                sx,h,sy=pose['scale']
                q=float(factor[k])
                pose['scale']=[sx*q,h*(.62+.38*q),sy*q]
                radii[j]*=q
                slim+=1
        removed={id(items[j][1]) for j in np.flatnonzero(~active)}
        locations=[]
        for _,poses in groves:
            poses[:]=[p for p in poses if id(p) not in removed]
            for p in poses:
                e,h,s=p['translation']
                locations.append([round(e,3),round(-s,3),round(p['scale'][0],4)])
        assert np.all(clearance(E,xy[active])>=radii[active]+AIR-.001)
        assert np.all(clearance(P,xy[active])>=root[active]-.001)
        (out/'Planting.json').write_text(json.dumps(locations,separators=(',',':')),encoding='utf8')
        print(f'Tree fit: {len(items)} local, {hit.sum()} canopy and {np.sum(lane<root)} root conflicts, {moved} moved, {slim} narrowed, {len(removed)} omitted, remaining conflicts 0',flush=True)
        for name,sec in self.gardens:
            # Check every branch and spray vertex on the embedded courtyard trees.
            v=np.vstack([b[0] for m in ('Bark','leaf','Spray') for b in sec[m]])
            tips=v[v[:,2]>1.35,:2]
            d=clearance(E,tips)
            if d.min()<AIR:raise ValueError(f'{name} canopy near structure at {tips[d.argmin()]} ({d.min():.3f} m)')
            print(f'{name}: clearance {d.min():.2f} m',flush=True)


    def hedge(self,v,n,uv,col,ix):
        # Preserve the city median, but grow the campus rows in clipped sections.
        rng=np.random.default_rng(376)
        sections=[]
        for ids in clusters(v,ix):
            a,b=v[ids].min(0),v[ids].max(0)
            if b[2]<.4:
                subset=np.isin(ix[:,0],ids)
                sections.append((v,n,uv,col,ix[subset]))
                continue
            # Open up the east-west footpath through both rows at the entrance.
            start=33.82 if abs(a[0]-24.5)<.01 else a[0]
            end=b[0]
            centre=(a[1]+b[1])*.5
            self.beds.append(sh.box(start,a[1],end,b[1]))
            # Rounded top, shadowed sides, and breaks in the line of new growth.
            profile=np.array([[-.48,-.065],[-.554,.246],[-.523,.595],[-.391,.777],
                              [-.095,.825],[.27,.81],[.475,.711],[.552,.492],[.502,-.065]])
            grad=np.gradient(profile,axis=0)
            outward=np.column_stack((np.zeros(len(profile)),-grad[:,1],grad[:,0]))
            outward/=np.linalg.norm(outward,axis=1)[:,None]
            w=len(profile)
            rows=np.linspace(start,end,round((end-start)/.31)+1)
            vertices=[];tex=[];colors=[];faces=[]
            for i,x in enumerate(rows):
                jitter=rng.uniform(-.047,.047,(w,2))
                jitter[:,1]+=math.sin(x*3.)*.018
                yz=profile+jitter+[centre,0.]
                vertices.extend(np.column_stack((np.full(w,x),yz)))
                tex.extend(np.column_stack((np.full(w,x*.78),np.arange(w)*.1666)))
                brightness=(.52+.58*profile[:,1])*rng.uniform(.85,1.19,w)
                colors.extend(brightness[:,None]*np.array([.049,.147,.033]))
                if i:
                    for k in range(w-1):
                        j=i*w+k
                        faces.extend(((j-w,j,j+1),(j-w,j+1,j+1-w)))
            for j in range(1,w-1):
                faces.append((0,j,j+1))
                k=(len(rows)-1)*w
                faces.append((k,k+j+1,k+j))
            sections.append((np.asarray(vertices),np.tile(outward,(len(rows),1)),np.asarray(tex),
                             np.asarray(colors),np.asarray(faces)))
        return sections
