"""Turn the supplied static GLB into deterministic per-mesh UE build data.
The source is never written. Coordinates in the scene helper are in metres.
Requires CPython, numpy, Pillow, fontTools and Shapely 2.1+. Run via BuildCampus.ps1 -Regenerate.
"""
from pathlib import Path
import collections,io,json,math,os,struct,sys
import numpy as np
from PIL import Image
import WisdomLake
here=Path(__file__).resolve()
root=Path(os.environ.get('campus_root',here.parents[3]))
work=root/'资源'/'work'
out=Path(os.environ.get('campus_build',root/'.review-build'/'Campus'))/'Export'
out.mkdir(parents=True,exist_ok=True)
src=root/'资源'/'outputs'/'枝江一中_无人场景.glb'
buf=src.read_bytes()
magic,ver,length,jlen,kind=struct.unpack_from('<4sIIII',buf)
assert (magic,ver,length,kind)==(b'glTF',2,len(buf),0x4e4f534a)
data=json.loads(buf[20:20+jlen])
assert 'animations' not in data and not any(m['name'].startswith(('@课堂','moto','car','guide')) for m in data['meshes'])
offset=28+jlen
def view(i):
    v=data['bufferViews'][i]; o=offset+v.get('byteOffset',0)
    return memoryview(buf)[o:o+v['byteLength']]
def attr(i):
    a=data['accessors'][i];assert not a.get('byteOffset',0)
    return np.frombuffer(view(a['bufferView']),{5126:'<f4',5125:'<u4',5123:'<u2'}[a['componentType']]).reshape(a['count'],-1)
def ue(a):
    a=np.asarray(a)
    return np.stack((-a[...,2],a[...,0],a[...,1]),axis=-1)
def xyz(a):
    return np.asarray(a)[...,[1,0,2]]
rng=np.random.default_rng(6208)
images={a['name']:bytes(view(a['bufferView'])) for a in data['images']}
# Texture-to-tangent conversion for the asset cooker. The original texture files stay embedded.
normals={'marble':1.,'grain':.55,'tile':1.45,'roof':1.8,'pave':2.15,'wood':.95,'vein':1.4,'grass':1.65,'terrazzo':.62,'asphalt':1.25,'lake':2.0,'slab':1.2,'leaf':.7}
def encode_maps(key):
    if not key:return b''
    if key=='lake':
        return b''.join(rgba(m) for m in WisdomLake.water_maps())
    im=Image.open(io.BytesIO(images[key])).convert('RGB')
    if not key.startswith('print_'):
        sz=1024 if im.width<=1024 else 2048
        im=im.resize((sz,sz),Image.Resampling.LANCZOS)
    px=np.asarray(im)
    b=rgba(px)
    if key in normals:
        lum=px.astype('f').mean(2)/255
        grad=lambda axis: (np.roll(lum,1,axis)-np.roll(lum,-1,axis))*normals[key]
        nx,ny=grad(1),grad(0)
        n=np.stack([nx,ny,np.ones_like(nx)],2)
        b+=rgba(np.clip(np.round(127.5+127.5*n/np.linalg.norm(n,axis=2,keepdims=True)),0,255).astype('uint8'))
    return b
def rgba(px):
    h,w=px.shape[:2]
    bgra=np.empty((h,w,4),'u1');bgra[:,:,:3]=px[:,:,::-1];bgra[:,:,3]=255
    return struct.pack('<ii',w,h)+bgra.tobytes()
def rough(m):
    return m['pbrMetallicRoughness'].get('roughnessFactor',.6)
def matid(m):
    k=m['name'];p=m['pbrMetallicRoughness'];texture=''
    if 'baseColorTexture' in p:
        texture=data['images'][data['textures'][p['baseColorTexture']['index']]['source']]['name']
    if k=='c_clear':return 'Clear'
    if k in ('c_led','t_tube','d_light','d_sun','lamp'):return 'Lamps'
    if k in ('glass','a_glass','d_glass','d_glass2','d_glass3','t_gl1','t_gl2','t_gl3','t_insideglass','t_windowlite','l_collector'):return 'Glazing'
    if texture:return texture
    if p.get('metallicFactor',0)>.2 or k in ('steel','nickel','a_alu','d_steel','c_frame2','c_frame','gold','c_brass'):return 'Metal'
    if rough(m)<.4:return 'Enamel'
    return 'Paint'
# Compound visuals from the input: tinted albedo x vertex colour. The two-sided flag preserves thin signs and curtain folds.
matkeys=list(dict.fromkeys(matid(m) for m in data['materials']))
assert 'leaf' in matkeys
from Canopy import canopy,bark,whitewash
import Lawn
images['grass']=Lawn.texture()
import ClassroomPrint
images['print_notes']=ClassroomPrint.texture()
import Dressing
matkeys.extend(['Spray','Board','FlagCloth','Linen','Bark','DiningTile','Lanterns','EveningGlass','OutsideBulbs','GrassTips'])
matkeys.extend(['LakeDepth','LakeLight','LakeFish'])
def tint(m):
    n=m['name'];p=m['pbrMetallicRoughness']
    c=np.array(p['baseColorFactor'][:3],'f')
    if n.startswith('leaf'):c=np.minimum(c*np.array([1.27,1.29,1.14]),.94)
    if n in ('glass','t_gl1','t_gl2','t_gl3','a_glass','d_glass','d_glass2','d_glass3'): c=c*np.array([.93,.99,1.12])
    return np.clip(c,.0039,1)
def vec(v):return np.asarray(v,dtype='<f4')
class Writer:
    def __init__(self,path):self.fh=open(path,'wb')
    def i(self,x):self.fh.write(struct.pack('<i',int(x)))
    def s(self,s):
        a=s.encode('utf-8');self.i(len(a));self.fh.write(a)
    def f(self,x):self.fh.write(vec(x).tobytes())
    def indices(self,x):self.fh.write(np.asarray(x,dtype='<i4').tobytes())
    def close(self):self.fh.close()
dst=Writer(out/'campus.bin')
dst.i(0x4a5a4303);dst.i(len(matkeys))
for k in matkeys:
    dst.s(k)
    if k in ['Board','Spray','Linen','Bark','DiningTile']:
        dst.i(1);dst.fh.write((out/(k+'.bin')).read_bytes());continue
    dst.i(0 if k not in images else 2 if k in normals else 1)
    if k in images: dst.fh.write(encode_maps(k))
print('surface types',matkeys,flush=True)
byid=collections.defaultdict(list)
for node in data['nodes']:byid[node['mesh']].append(node)
labels=['Gate','Gatehouse','Culture','Dome','CultureWest','CultureEast','Lantern','Pine','Plaza','Stone','Inscription','Flag']
for key in ('Ying','Hui','Cui'):
    chunks=['West','FrontWest','East','Walls','Board','Shelf','Desks','Lamps','FrontEast','Bridge','Walk','Garden']
    if key=='Hui':chunks=['West','Walls','Board','Shelf','Desks','Lamps','FrontWest','East','FrontEast','Bridge','Walk','Garden']
    if key=='Cui':chunks.remove('FrontEast')
    labels.extend([key+'_'+x for x in chunks])
labels.extend(['Track','Pitch','Stand','Basketball','Courts','Fence','Grove0','Grove1','Grove2','Grove3','Grove4','Streetlight','Ground','Perimeter','Horizon','Woodland','Lake','Arts','Auditorium','Gym','Residence','Windows','Dorm','Solar','Numbers','Dining','CanteenUpper','Kitchen','Tables','Apartment'])
assert len(labels)==len(data['meshes'])==77
info=[]
import CampusRevision as Rev
import Planting
paths=work/'path_links.json'
planting=Planting.Plan(paths)
lawn=Lawn.Layout(paths)
def chunk(name,title,sec,places,phys,vis):
    sections={key:l for key,l in sec.items() if l}
    if not sections:raise RuntimeError(name)
    planting.observe(name,sections,places)
    lawn.observe(name,sections,places)
    poses=np.concatenate([a[0] for b in sections.values() for a in b])
    mid=(poses.max(0)+poses.min(0))*.5;mid[2]=poses[:,2].min()
    if len(places)>1:mid[:]=0
    mid=vec(np.round(mid,3))
    dst.s(name);dst.s(title);dst.i(phys);dst.i(vis)
    dst.i(len(places))
    for p in places:
        sc=ue(p.get('scale',[1,1,1]));sc[0]*=-1
        pos=ue(p.get('translation',[0,0,0]))
        r=p.get('rotation',[0,0,0,1])
        assert abs(r[0])+abs(r[2])<1e-5
        ang=-2*math.atan2(r[1],r[3])
        x,y,z=mid*sc
        pos=pos+np.array([x*math.cos(ang)-y*math.sin(ang),x*math.sin(ang)+y*math.cos(ang),z])
        dst.f([*(pos*100),math.degrees(ang),*sc])
    dst.i(len(sections));nt=0
    for key,ls in sections.items():
        dst.i(matkeys.index(key)); verts=[];ix=[];nv=0
        for vv,no,uv,col,faces in ls:
            faces=np.asarray(faces,dtype='int32').reshape(-1,3)
            a,b,c=vv[faces.T];valid=np.linalg.norm(np.cross(b-a,c-a),axis=1)>1e-9
            ix.append(faces[valid]+nv)
            verts.append(np.column_stack([(vv-mid)*100,no,uv,np.broadcast_to(col,(len(vv),3))]))
            nv+=len(vv)
        verts=np.concatenate(verts);ix=np.concatenate(ix)
        assert np.isfinite(verts).all() and ix.max()<len(verts) and ix.min()>=0
        dst.i(len(verts));dst.i(len(ix));dst.f(verts);dst.indices(ix);nt+=len(ix)
    info.append(dict(key=name,title=title,triangles=nt,sections=len(sections),instances=len(places),collision=phys))
revision=Rev.Remodel(data,matid,tint,byid)
dst.i(len(labels)+9+revision.extras+Lawn.EXTRAS+2)
Planting.place_lamps(byid[58])
groves=[]
crown_groups=collections.defaultdict(list)
rotors=[]
rotor_geo=None
for mi,mesh in enumerate(data['meshes']):
    name=mesh['name'];sec=collections.defaultdict(list)
    for p in ([] if labels[mi] in revision.replace else mesh['primitives']):
        m=data['materials'][p['material']];k=matid(m);at=p['attributes']
        vv=ue(attr(at['POSITION']));no=ue(attr(at['NORMAL']));faces=attr(p['indices']).reshape(-1,3)
        if mi==63:
            if m['name'] in ('wave','rubble','cliff','lake'):continue
            if m['name']=='sidewalk':
                k='pave'
                uv=vv[:,[1,0]]/4.2
                color=np.array([.59,.56,.49])
        if mi==2 and m['name'] not in ('ink','screen','red','pave'):continue
        uv=attr(at['TEXCOORD_0']) if 'TEXCOORD_0' in at else vv[:,[0,2]]*.38
        color=tint(m)
        ident=labels[mi]
        vv,no,faces,color=Rev.shared_edits(ident,m['name'],vv,no,faces,color)
        if ident in ('Ying_Walk','Hui_Walk') and m['name']=='t_rim':
            floor=no[faces[:,0],2]>.99
            if floor.any():
                sec['terrazzo'].append((vv,no,vv[:,[1,0]]*[.33,-.33],Rev.linear('c6c5be'),faces[floor]))
                faces=faces[~floor]
                if not len(faces):continue
        if ident=='Stone' and m['name']=='云纹白石':
            uv=np.stack([vv[:,2]/3.1+(vv[:,0]-29.)*.117, vv[:,1]/7.26],1)
        # Build one rotating three-bladed fan, centred on the original spindle.
        if mi in [19,29,43] and m['name']=='c_case':
            z=vv[faces,2]
            select=(z.min(1)>3.11)&(z.max(1)<3.148)
            pieces=faces[select]; faces=faces[~select]
            centres=vv[pieces].mean(1)
            pivot=centres.mean(0)
            for sy in (1,-1):
                for sx in (1,-1):
                    take=((centres[:,0]-pivot[0])*sy>0)&((centres[:,1]-pivot[1])*sx>0)
                    subset=pieces[take]
                    vertices,reverse=np.unique(subset,return_inverse=True)
                    origin=vv[vertices].mean(0)
                    origin[2]=3.127
                    if rotor_geo is None:
                        rotor_geo=(vv[vertices]-origin,no[vertices],uv[vertices],color,reverse.reshape(-1,3))
                    a=rng.uniform(0,math.tau)
                    rotors.append(dict(translation=[origin[1],origin[2],-origin[0]],rotation=[0,math.sin(.5*a),0,math.cos(.5*a)]))
        if mi==0 and m['name']=='silk':k='Lanterns'
        if mi in (6,58) and m['name']=='lamp':k='OutsideBulbs'
        if (ident.startswith('Grove') and m['name']=='marble') or m['name']=='t_whitewash':
            sec['Bark'].extend(whitewash(vv,no,faces))
            continue
        if m['name'] in ('trunk','t_trunk'):
            k='Bark'
            no,uv,color=bark(vv,no,faces)
        if ident=='Ground' and m['name']=='hedge':
            sec[k].extend(planting.hedge(vv,no,uv,color,faces))
            continue
        if mi in (72,75) and m['name']=='l_floor':
            k='DiningTile'
            uv=vv[:,:2]/3.2
            color=np.array([.69,.74,.705])
        if k=='Glazing' and m['name'] in ('t_gl1','d_glass2','t_gl3','a_glass'):
            k='EveningGlass'
        if mi==11 and m['name'] in ('flag','yellow'): k='FlagCloth'
        if mi==2 and m['name']=='screen':
            front=(vv[faces,0].max(1)<178.73)
            assert front.sum()==2
            puv=np.stack([vv[:,1]/15.83+.5,.5-(vv[:,2]-12.83-Rev.RISE)/7.94],1)
            sec['Board'].append((vv,no,puv,np.ones(3),faces[front]))
            faces=faces[~front]
        if (k=='leaf' or m['name']=='t_wine') and (ident.startswith('Grove') or ident.endswith('_Garden')):
            garden=ident.endswith('_Garden')
            vv,no,color,detail=canopy(vv,no,faces,color,garden,rng)
            if garden:
                sec['Spray'].extend(detail)
            else:
                crown_groups[mi].extend(detail)
        sec[k].append((vv,no,uv,color,faces))
    phys=0 if mi in [3,10,19,29,43,61,62,70,71] else (2 if 53<=mi<=57 else 1)
    vis=4 if mi in [61,62] else (1 if 53<=mi<=57 else (3 if '首层教室' in name else 0))
    sec,placements,phys,vis=revision.finish(labels[mi],sec,byid[mi],phys,vis)
    if labels[mi]=='Lake':
        WisdomLake.bank(sec)
        sec['lake']=WisdomLake.surface()
        name='智慧湖 · 湖岸'
    if 53<=mi<=57:
        groves.append((sec,placements))
        continue
    chunk(labels[mi],name.lstrip('@').replace('文化楼','文华楼').replace('首层教室','教室').replace('唤醒题字','双面题字'),sec,placements,phys,vis)
assert len(rotors)==12 and rotor_geo is not None
rotors=revision.fans
chunk('FanRotor','吊扇 · 可转动扇叶',{'Enamel':[rotor_geo]},rotors,0,5)
chunk('Quilts','宿舍 · 床品与折被',*revision.finish('Quilts',Dressing.sleeping(),byid[69],0,3))
chunk('MealService','食堂 · 取餐台与餐具',Dressing.dining(),[{}],0,3)
chunk('PathLeaves','庭院 · 石径零落叶',Dressing.courtyard(),[{}],0,0)
revision.append(chunk)
WisdomLake.append(chunk)
planting.settle(groves,[crown_groups[i] for i in range(53,58)],out)
for j,(sec,places) in enumerate(groves):
    chunk('Grove'+str(j),'林荫 · 行道树 '+str(j+1),sec,places,2,1)
    near=[p for p in places if -372<p['translation'][0]<216 and -356<p['translation'][2]<86]
    assert len(crown_groups[53+j])>=12
    chunk('Leaves'+str(j),'林荫 · 细叶 '+str(j+1),{'Spray':crown_groups[53+j]},near,0,2)
lawn.append(chunk)
dst.close()
(out/'mesh-index.json').write_text(json.dumps(info,indent=2,ensure_ascii=False),encoding='utf8')
print('Static assets:',len(info),'triangles:',sum(e['triangles'] for e in info),'surface slots:',sum(e['sections'] for e in info),'instances:',sum(e['instances'] for e in info),flush=True)



