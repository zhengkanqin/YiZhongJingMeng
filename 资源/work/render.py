import sys,os,math,time
from pathlib import Path
home=Path(__file__).resolve().parent;os.chdir(home);sys.path.insert(0,str(home/'blender'))
import bpy
from mathutils import Vector
out=home.parent/'outputs';file=out/'枝江一中.blend'
bpy.ops.wm.open_mainfile(filepath=str(file))
S=bpy.context.scene
prefs=bpy.context.preferences.addons['cycles'].preferences
prefs.compute_device_type='OPTIX';prefs.refresh_devices()
for d in prefs.devices:d.use=d.type=='OPTIX'
S.cycles.device='GPU';S.cycles.use_denoising=True
small=sys.argv[1]=='test'
S.render.resolution_percentage=25 if small else 100
S.render.use_persistent_data=True
for n in sys.argv[2:]:
    t=time.time()
    cam=sorted(x for x in bpy.data.cameras.keys() if x[0].isdigit())[int(n)-1]
    S.camera=bpy.data.objects[cam]
    for node in S.compositing_node_group.nodes:
        if node.bl_idname=='ShaderNodeMath':node.inputs[1].default_value=.042 if int(n)==2 else .29
    S.cycles.samples=(4 if small else 18) if int(n) not in (6,10,11,13) else (9 if small else 48)
    S.view_settings.exposure=.54 if int(n) in (6,10,11,13) else .69 if int(n)==12 else .19
    S.render.filepath=str((home if small else out)/(cam+'.png'))
    bpy.ops.render.render(write_still=True)
    print('FINISHED',n,time.time()-t,flush=True)
