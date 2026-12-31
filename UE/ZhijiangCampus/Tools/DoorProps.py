"""Hinged doors and recessed rocker switch. Units in cm. Leaf pivot along Z."""
import struct, os
from pathlib import Path
import numpy as np
import DreamProps as g

def leaf(name,glass=False,single=False):
    g.start(name)
    wood='8b4133' if not single else '79523d'
    frame='a6b0aa' if glass else wood
    trim='465250' if glass else '4d2820'
    mat='Metal' if glass else 'wood'
    sill=13 if glass else 116
    top=219 if glass else 196
    stile=4.4 if glass else 10
    def timber(x,z,w,h):
        g.box((x,0,z),(w,5.2,h),frame,mat,.34)
    for x in (stile*.5,90-stile*.5):timber(x,114,stile,228)
    span=90-stile*2
    timber(45,sill*.5,span,sill)
    timber(45,(228+top)*.5,span,228-top)
    g.box((45,0,(sill+top)*.5),(span,.83,top-sill),'aec5c9','Clear',.13)
    for x in (stile,90-stile):
        g.box((x,0,(sill+top)*.5),(1.81,3.6,top-sill),trim,mat,.17)
    for z in (sill,top):
        g.box((45,0,z),(span,3.8,2.55),trim,mat,.24)
    if glass:
        timber(45,92,span,4.2)
        g.box((45,0,121),(span,1.07,7.23),'677e78','Paint',.15)
    else:
        g.box((45,0,54),(66,5.85,83),trim,mat,.35)
        g.box((45,0,54),(60,6.42,76),'854b39',mat,.49)
        g.box((45,0,54),(55.61,6.75,71.18),wood,mat,.55)
    for z in (14,111,199):g.tube((.62,0,z),(.62,0,z+11),1.55,'bd9364','Metal',10)
    for side in (-1,1):
        if glass:
            for z in (94,145):
                g.box((81,side*2.8,z),(6,2,6),'879185','Metal',.22)
                g.tube((81,0,z),(81,side*8,z),1.12,'cfccaf','Metal',10)
            g.tube((81,side*8,91),(81,side*8,148),1.48,'ddd3b9','Metal',14)
        else:
            g.box((84,side*2.67,99),(6.3,1.31,17.3),'ccb07a','Metal',.44)
            g.tube((84,side*3,96),(84,side*3.73,96),1.13,'302723','Metal',12)
            g.tube((84,side*3,103),(84,side*9,103),1.28,'c6a566','Metal',14)
            g.box((78,side*9,103),(14.6,2.18,2.44),'e7c685','Metal',.47)

leaf('DoorLeaf')
leaf('DormDoor',single=True)
leaf('GlassDoor',True)
g.start('Rocker')
# Local +X faces into the room. Pivot of the rocker is separate.
g.box((.35,0,0),(1.62,12.42,13.1),'524c46','Paint',.34)
g.box((.87,0,0),(1.61,11.98,12.45),'d6d2c3','Paint',.42)
g.box((1.48,0,0),(.69,8.82,10.27),'353837','Paint',.23)
for s in (-1,1):
    g.tube((1.68,5.1*s,0),(1.86,5.1*s,0),.31,'95866d','Metal',8)
g.start('RockerKey')
g.box((0,0,0),(1.52,8.,9.68),'e8e4d6','Paint',.21)
g.box((.79,0,2.92),(.32,3.93,.63),'b8f8ca','Lamps',.091)
g.box((.8,0,-2.92),(.23,3.92,.31),'928875','Paint',.062)

out=Path(os.environ.get('campus_build',g.out.parent))/'Export'
materials=['wood','Metal','Clear','Paint','Lamps']
with (out/'RoomDoors.bin').open('wb') as f:
    def put(i):f.write(struct.pack('<i',i))
    def text(s):
        b=s.encode('utf-8');put(len(b));f.write(b)
    put(0x524f4f44);put(len(materials))
    for name in materials:text(name);put(0)
    put(len(g.models))
    for name,model in g.models.items():
        text(name);text(name);put(0 if 'Rocker' in name else 3);put(8);put(0)
        put(len(model))
        for mat,parts in model.items():
            v=[];i=[];n=0
            for points,faces in parts:
                v.append(points);i.append(faces+n);n+=len(points)
            v=np.concatenate(v);i=np.concatenate(i)
            if mat=='wood':
                v[:,6]=(v[:,0]+v[:,1])*.014
                v[:,7]=v[:,2]*.007
            put(materials.index(mat));put(len(v));put(len(i))
            f.write(v.astype('<f4').tobytes());f.write(i.astype('<i4').tobytes())
        print(name,len(model),'sections')

