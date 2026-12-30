import sys,os,math,pickle,json,time
from pathlib import Path
home=Path(__file__).resolve().parent
os.chdir(home)
sys.path.insert(0,str(home/'blender'))
import bpy,mathutils,numpy as np
import motion
from mathutils import Vector
from math import *
out=home.parent/'outputs';file=out/'枝江一中.blend'
G,I,M,B,appearance,starts=pickle.load(open('campus.bin','rb'))
bpy.ops.wm.read_factory_settings(use_empty=True)
D=bpy.data;S=bpy.context.scene
S.unit_settings.system='METRIC'
S.render.engine='CYCLES';S.cycles.samples=28;S.cycles.use_denoising=True;S.cycles.max_bounces=5;S.cycles.diffuse_bounces=2;S.cycles.glossy_bounces=2
S.render.resolution_x=3840;S.render.resolution_y=2160;S.render.resolution_percentage=100
S.render.image_settings.file_format='PNG'
S.render.image_settings.color_mode='RGB'
S.render.image_settings.compression=18
S.render.film_transparent=False
S.view_settings.view_transform='AgX'
S.view_settings.look='AgX - Medium High Contrast'
S.view_settings.exposure=.19
def col(key):
    rgb=[int(key[i:i+2],16)/255 for i in (0,2,4)]
    return tuple((v/12.92 if v<.04045 else ((v+.055)/1.055)**2.4) for v in rgb)+(1,)
def image(key):
    return D.images.load(str(home/'maps'/(key+'.jpg')),check_existing=True)
def material(k):
    ma=D.materials.new(k)
    ma.use_nodes=True;ns=ma.node_tree.nodes;link=ma.node_tree.links.new;pr=ns['Principled BSDF'];p=pr.inputs
    c,r,metal=M[k];cc=col(c)
    ma.diffuse_color=cc;p['Base Color'].default_value=cc;p['Roughness'].default_value=r;p['Metallic'].default_value=metal
    if k in ('t_tube','lamp','t_windowlite','t_insideglass'):
        p['Emission Color'].default_value=cc;p['Emission Strength'].default_value=23 if k=='t_tube' else .65
    if k=='c_clear':
        trans=ns.new('ShaderNodeBsdfTransparent')
        trans.inputs[0].default_value=(.948,.978,.988,1.)
        link(trans.outputs[0],ns['Material Output'].inputs[0])
    if k=='d_sun':
        p['Emission Color'].default_value=cc;p['Emission Strength'].default_value=20
    if k=='c_led':
        p['Emission Color'].default_value=cc;p['Emission Strength'].default_value=10.5
    if k in appearance:
        tex,w=appearance[k]
        im=ns.new('ShaderNodeTexImage');im.location=(-870,260);im.image=image(tex)
        if k.startswith('print_lcd'):
            p['Specular IOR Level'].default_value=.046;p['Roughness'].default_value=.62
            link(im.outputs[0],p['Emission Color']);p['Emission Strength'].default_value=.49
        mix=ns.new('ShaderNodeMixRGB');mix.location=(-535,278);mix.blend_type='MULTIPLY';mix.inputs[0].default_value=1
        mix.inputs[1].default_value=cc;link(im.outputs[0],mix.inputs[2]);link(mix.outputs[0],p['Base Color'])
        if tex in ('vein','terrazzo','roof','tile','pave','marble','leaf','lake','asphalt','slab','grass','wood'):
            b=ns.new('ShaderNodeBump');b.location=(-459,-175)
            b.inputs['Strength'].default_value=.32 if tex!='leaf' else .63;b.inputs['Distance'].default_value={'lake':.098,'leaf':.09,'pave':.012,'roof':.042,'grass':.022}.get(tex,.009)
            link(im.outputs[0],b.inputs['Height']);link(b.outputs[0],p['Normal'])
    if k.startswith('leaf'):
        p['Specular IOR Level'].default_value=.175
    if 'glass' in k or k in ['t_gl1','t_gl2','t_gl3']:
        p['Metallic'].default_value=.41;p['Roughness'].default_value=.209
    return ma
materials={k:material(k) for k in M}
def collection(name):
    if name not in D.collections:S.collection.children.link(D.collections.new(name))
    return D.collections[name]
def geom(key,group):
    vs=[];fs=[];mat=[];smooth=[];scales=[];mesh=D.meshes.new(key)
    for j,((m,sm),(v,f)) in enumerate(group.items()):
        count=len(vs);vs.extend(v)
        fs.extend(tuple(i+count for i in face) for face in f)
        mesh.materials.append(materials[m]);mat.extend([j]*len(f));smooth.extend([sm]*len(f));scales.append(appearance.get(m,('',1))[1])
    mesh.from_pydata(vs,[],fs)
    mesh.polygons.foreach_set('material_index',np.array(mat,dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.array(smooth,dtype=bool))
    mesh.update()
    nm=np.empty(len(fs)*3,dtype='f');mesh.polygons.foreach_get('normal',nm)
    axis=np.abs(nm.reshape(-1,3)).argmax(axis=1)
    idx=np.empty(len(mesh.loops),dtype=np.int32);mesh.loops.foreach_get('vertex_index',idx)
    tots=np.fromiter((len(face) for face in fs),dtype=np.int32)
    axis=np.repeat(axis,tots);coords=np.array(vs,dtype='f')[idx]
    uv=np.stack([np.where(axis==0,coords[:,1],coords[:,0]),np.where(axis==2,coords[:,1],coords[:,2])],axis=1)
    uv/=np.repeat(np.array(scales)[mat],tots)[:,None]
    mask=np.repeat(np.array([m.name.startswith('print_') for m in mesh.materials])[mat],tots)
    if mask.any():uv[mask]=np.tile([[0.,0.],[1.,0.],[1.,1.],[0.,1.]],(mask.sum()//4,1))
    layer=mesh.uv_layers.new(name='米制投影')
    layer.data.foreach_set('uv',uv.astype('f').ravel());mesh.update()
    return mesh
def instantiate(key,mesh,loc,cn,hide=False):
    x,y,z,a,u,v,w=loc
    ob=D.objects.new(key,mesh);collection(cn).objects.link(ob)
    ob.location=(x,y,z);ob.rotation_euler[2]=a;ob.scale=(u,v,w)
    if hide:ob.hide_render=True;ob.hide_set(True)
    if key.startswith('spray'):ob.hide_set(True)
    if motion.is_moving(key):
        ob.rotation_mode='QUATERNION'
        for frame,q in zip(motion.frames,motion.curve(key,loc)):
            ob.rotation_quaternion=q
            ob.keyframe_insert(data_path='rotation_quaternion',frame=frame+1,group='课堂动作')
    return ob
S.frame_start=1;S.frame_end=motion.LENGTH*motion.FPS;S.render.fps=motion.FPS
for key,data in G.items():
    mesh=geom(key,data)
    if key.startswith('@'):
        locs=I.get(key.replace('@spray','@tree'),[])
        for loc in locs:
            if key.startswith('@spray') and (loc[0]<-350 or loc[0]>182 or loc[1]>328 or loc[1]<-66):continue
            instantiate(key[1:],mesh,loc,'13 课堂 · 老师和学生' if key.startswith('@课堂') else '10 绿化 · 树叶细节' if key.startswith('@spray') else '09 林木与街具' if key in ('@云松','@华灯','@道路灯') or key.startswith('@tree') else '07 生活区 · 组团')
    else:
        root=key.split('_')[0]
        cn=('11 漫游 · '+root) if root in starts else (key.split(' · ')[0] if ' · ' in key else key[:32])
        instantiate(key,mesh,starts.get(root,[0,0,0,0])+[1,1,1],cn,root=='motoRider')
S.frame_set(1)
print('geometry ready',len(D.objects),flush=True)
W=S.world=D.worlds.new('江汉平原 · 晴空')
W.use_nodes=True;ns=W.node_tree.nodes;link=W.node_tree.links.new
env=ns.new('ShaderNodeTexEnvironment');env.image=image('sky');env.location=(-880,120)
sky=ns['Background'];link(env.outputs[0],sky.inputs[0]);sky.inputs[1].default_value=1.02
bg=ns.new('ShaderNodeBackground');link(env.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=1.51;bg.location=(-235,-206)
ray=ns.new('ShaderNodeLightPath');ray.location=(-540,-362)
mix=ns.new('ShaderNodeMixShader');mix.location=(256,0);link(ray.outputs[0],mix.inputs[0]);link(sky.outputs[0],mix.inputs[1]);link(bg.outputs[0],mix.inputs[2]);ns['World Output'].location=(503,25);link(mix.outputs[0],ns['World Output'].inputs[0])
sun=D.lights.new('初夏 · 上午','SUN');sun.energy=3.26;sun.color=(1,.902,.764);sun.angle=radians(4.2)
ob=D.objects.new('日光',sun);collection('12 镜头与日光').objects.link(ob);ob.rotation_euler=Vector((-.53,.75,-1.09)).to_track_quat('-Z','Y').to_euler();ob.location=(50,25,90)
for wing,xx,yy in [('文英',-60.35,81.76),('文慧',57.25,81.76),('文萃',-59.95,221)]:
    for row in [3.04,9.12]:
        key=wing+' · 窗侧漫射光'
        lamp=D.lights.new(key,'AREA');lamp.shape='RECTANGLE';lamp.size=1.72;lamp.size_y=4.5
        lamp.energy=164;lamp.color=(.83,.916,1.0)
        fill=D.objects.new(key,lamp);collection('12 镜头与日光').objects.link(fill)
        fill.location=(xx-4.69,yy+row,2.18);fill.rotation_euler=(0,-pi/2,0)
for xx in [-236,-278,-322]:
    for yy in [190.4,260.8]:
        l=D.lights.new('宿舍 · 阳台窗光','AREA');l.shape='RECTANGLE';l.size=1.73;l.size_y=3.804
        l.energy=343;l.color=(.87,.913,1)
        obj=D.objects.new('宿舍 · 阳台窗光',l);collection('12 镜头与日光').objects.link(obj)
        obj.location=(xx+10.63,yy+15.54,2.04);obj.rotation_euler=(0,pi/2,0)
W.mist_settings.start=60;W.mist_settings.depth=750;W.mist_settings.falloff='QUADRATIC'
S.view_layers[0].use_pass_mist=True
nt=D.node_groups.new('远景空气透视','CompositorNodeTree');S.compositing_node_group=nt
nt.interface.new_socket(name='Image',in_out='OUTPUT',socket_type='NodeSocketColor')
nd=nt.nodes.new;lk=nt.links.new
rl=nd('CompositorNodeRLayers');rl.location=(-520,170)
mul=nd('ShaderNodeMath');mul.operation='MULTIPLY';mul.inputs[1].default_value=.27;mul.location=(-226,0)
lk(rl.outputs['Mist'],mul.inputs[0])
mx=nd('ShaderNodeMix');mx.data_type='RGBA';mx.inputs[7].default_value=(.46,.62,.77,1);mx.location=(18,232)
lk(rl.outputs['Image'],mx.inputs[6]);lk(mul.outputs[0],mx.inputs[0])
output=nd('NodeGroupOutput');output.location=(312,232);lk(mx.outputs[2],output.inputs[0])
cameras=[
 ('01_石牌坊',(0,-35.8,3.05),(0,2,6.37),33),
 ('02_校园鸟瞰',(88,-371,401),(-89,110,2),28.5),
 ('03_文化楼',(12.9,77,6.4),(0,184,14.82),46),
 ('04_文英楼',(-5,43,31),(-78,98,6.4),36),
 ('05_田径场',(-331,-25,52),(-215,49,1),31),
 ('06_教室',(-60.35,83.09,1.988),(-60.35,95,1.436),24),
 ('07_中轴',(0,-98,72),(0,69,0),30),
 ('08_湖岸',(105,277,3),(8,189,9),40),
 ('09_唤醒石',(0,5.5,1.50),(0,29,2.65),53),
 ('10_教室后墙',(-57.35,91.71,1.83),(-60.9,83.33,1.52),21),
 ('11_文慧教室',(55.03,87.29,1.803),(57.47,93.66,1.682),24),
 ('12_学生公寓',(-256.7,226.8,2.39),(-268.9,201.4,8.69),22),
 ('13_八人寝室',(-275.28,205.94,1.48),(-270.1,205.94,1.51),19.5)]
for name,loc,aim,lens in cameras:
    c=D.cameras.new(name);ob=D.objects.new(name,c);collection('12 镜头与日光').objects.link(ob)
    c.clip_end=2200;c.clip_start=.05;c.lens=lens;ob.location=loc;ob.rotation_euler=(Vector(aim)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
S.camera=D.objects[cameras[8][0]]
for screen in D.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active;v.clip_end=2000;v.region_3d.view_distance=305;v.region_3d.view_location=(-65,103,0);v.region_3d.view_rotation=(Vector((-65,100,0))-Vector((75,-340,322))).to_track_quat('-Z','Y')
            v.shading.color_type='MATERIAL';v.overlay.show_overlays=False
S['说明']='场景以米为单位，按总平图、航拍和照片近似重建。选择 12 镜头与日光 中的十三个机位查看。10 绿化组的细叶仅渲染时显示。'
S.render.filepath='//校园_'
S.render.use_file_extension=True
bpy.ops.file.pack_all();bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(file),compress=True)
