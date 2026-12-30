import motion
import numpy as np,pickle,json,struct,math,gzip,sys,os
from pathlib import Path
os.chdir(Path(__file__).parent)
G,I,M,B,tex,start=pickle.load(open('campus.bin','rb'))
def create(player=False):
    file=Path('../outputs')/('guide.glb' if player else '枝江一中.glb')
    root={'asset':{'version':'2.0','generator':'Zhijiang · campus geometry 1.0'},'scene':0,'scenes':[{'nodes':[]}],'nodes':[],'meshes':[],'buffers':[],'bufferViews':[],'accessors':[],'materials':[]}
    body=bytearray();mats={};maps={}
    def add(k,v):
        a=root.setdefault(k,[]);a.append(v);return len(a)-1
    def buf(data,target=None):
        while len(body)%4:body.append(0)
        view={'buffer':0,'byteOffset':len(body),'byteLength':len(data)}
        if target:view['target']=target
        body.extend(data)
        return add('bufferViews',view)
    def attr(data,ty='VEC3',pos=False):
        comp=5126 if ty!='SCALAR' else 5125 if len(data)>65500 or data.max()>65533 else 5123
        d=np.ascontiguousarray(data,dtype={5126:'<f4',5125:'<u4',5123:'<u2'}[comp])
        a={'bufferView':buf(d.tobytes(),34963 if ty=='SCALAR' else 34962),'componentType':comp,'count':len(d),'type':ty}
        if pos:a.update(min=d.min(axis=0).tolist(),max=d.max(axis=0).tolist())
        return add('accessors',a)
    def material(m):
        if m in mats:return mats[m]
        color,r,metal=M[m];rgb=[int(color[i:i+2],16)/255 for i in (0,2,4)]
        c=[round(((v+.055)/1.055)**2.4 if v>.04045 else v/12.92,6) for v in rgb]+[1]
        p={'baseColorFactor':c,'roughnessFactor':r,'metallicFactor':metal}
        if m in tex:
            key,w=tex[m]
            if key not in maps:
                im=add('images',{'name':key,'mimeType':'image/jpeg','bufferView':buf((Path('maps')/(key+'.jpg')).read_bytes())})
                maps[key]=add('textures',{'source':im})
            p['baseColorTexture']={'index':maps[key]}
        ma={'name':m,'doubleSided':True,'pbrMetallicRoughness':p}
        if m=='c_clear':
            ma['alphaMode']='BLEND';p['baseColorFactor'][3]=.068
        if m.startswith('print_lcd'):
            ma['emissiveFactor']=[.55,.55,.55];ma['emissiveTexture']=p['baseColorTexture']
        if m in ('t_tube','lamp','c_led','d_sun'):ma['emissiveFactor']=[.69,.64,.52]
        mats[m]=add('materials',ma)
        return mats[m]
    anim={'name':'上课 · 讲解与随堂笔记','channels':[],'samplers':[]}
    if not player:
        times=np.array(list(motion.frames),dtype='<f4')/motion.FPS
        timeId=add('accessors',{'bufferView':buf(times.tobytes()),'componentType':5126,'count':len(times),'type':'SCALAR','min':[0],'max':[motion.LENGTH]})
    for name,parts in G.items():
        if name.startswith('@spray') or name.startswith('motoRider') and player:continue
        if player and not name.startswith('guide'):continue
        prim=[]
        for (mat,smooth),(V,F) in parts.items():
            if not F:continue
            v=np.asarray(V,dtype='f')
            fn=np.array([len(f) for f in F],dtype=np.int32)
            ix=np.fromiter((j for f in F for j in f),dtype=np.int32)
            pos=v[ix]
            base=np.cumsum(fn)-fn
            n=np.cross(pos[base+1]-pos[base],pos[base+2]-pos[base])
            ax=np.argmax(abs(n),axis=1).repeat(fn,axis=0)
            if smooth:
                normals=np.zeros_like(v)
                np.add.at(normals,ix,n.repeat(fn,axis=0));n=normals[ix]
            else:n=n.repeat(fn,axis=0)
            norm=np.linalg.norm(n,axis=1);n[norm<1e-10]=[0,0,1];n/=np.linalg.norm(n,axis=1)[:,None]
            def yup(a):return np.stack([a[:,0],a[:,2],-a[:,1]],axis=1)
            a={'POSITION':attr(yup(pos),pos=True),'NORMAL':attr(yup(n))}
            if mat in tex:
                uv=np.stack([np.where(ax==0,pos[:,1],pos[:,0]),-np.where(ax==2,pos[:,1],pos[:,2])],axis=1)/tex[mat][1]
                if mat.startswith('print_'):uv=np.tile([[0,1],[1,1],[1,0],[0,0]],(len(pos)//4,1))
                a['TEXCOORD_0']=attr(uv,'VEC2')
            tri=np.concatenate([np.stack([q,q+j,q+j+1],axis=1) for j in range(1,max(fn)-1) for q in [base[fn>j+1]]]).ravel()
            prim.append({'material':material(mat),'attributes':a,'indices':attr(tri,'SCALAR')})
        mi=add('meshes',{'name':name,'primitives':prim})
        items=I.get(name,[start.get(name.split('_')[0],[0,0,0,0])+[1,1,1]])
        if name=='motoRider':continue
        for x,y,z,a,s,t,u in items:
            node={'name':name.strip('@'),'mesh':mi}
            if not player:node.update(translation=[x,z,-y],rotation=[0,math.sin(a/2),0,math.cos(a/2)],scale=[s,u,t])
            root['scenes'][0]['nodes'].append(add('nodes',node))
            if not player and motion.is_moving(name[1:]):
                # Convert Z-up WXYZ to glTF Y-up XYZW.
                values=np.array([[i,k,-j,w] for w,i,j,k in motion.curve(name[1:],(x,y,z,a))],dtype='<f4')
                rot=add('accessors',{'bufferView':buf(values.tobytes()),'componentType':5126,'count':len(values),'type':'VEC4'})
                node['rotation']=values[0].tolist()
                anim['channels'].append({'sampler':len(anim['samplers']),'target':{'node':len(root['nodes'])-1,'path':'rotation'}})
                anim['samplers'].append({'input':timeId,'output':rot,'interpolation':'LINEAR'})
    if anim['channels']:root['animations']=[anim]
    while len(body)%4:body.append(0)
    root['buffers']=[{'byteLength':len(body)}]
    hdr=json.dumps(root,separators=(',',':'),ensure_ascii=False).encode()
    hdr+=b' '*((-len(hdr))%4)
    res=struct.pack('<4sIIII',b'glTF',2,len(hdr)+len(body)+28,len(hdr),0x4E4F534A)+hdr+struct.pack('<II',len(body),0x004E4942)+body
    file.write_bytes(res)
    if not player:
        Path('model.gz').write_bytes(gzip.compress(res,compresslevel=5))
        Path('data.json').write_text(json.dumps({'colliders':B,'start':start},separators=(',',':')),encoding='utf8')
    print(file,len(res),len(root['meshes']),len(root['nodes']))
create(True);create()
