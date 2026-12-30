import bpy,sys
from pathlib import Path
source=Path(r'D:\Project\game\一中\资源\outputs\枝江一中.blend')
target=Path(r'D:\Project\game\一中\资源\outputs\枝江一中_无人场景.blend')
bpy.ops.wm.open_mainfile(filepath=str(source),load_ui=False,use_scripts=False)
remove=[]
for o in bpy.data.objects:
    if o.name.startswith(('课堂·','guide','moto','car')) or any(c.name.startswith('13 课堂') for c in o.users_collection):
        remove.append(o)
bpy.data.batch_remove(ids=remove)
bpy.context.scene['说明']='无人场景版本：已移除课堂师生、导览人物、骑手和车辆。保留建筑、植被、室内陈设、灯光与镜头。'
bpy.context.scene['统计_移除对象']=len(remove)
bpy.context.scene['统计_剩余对象']=len(bpy.data.objects)
bpy.ops.wm.save_as_mainfile(filepath=str(target),compress=True)
print('saved',target,len(remove),len(bpy.data.objects),flush=True)

