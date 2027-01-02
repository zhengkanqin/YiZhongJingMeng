"""Hinged doors and recessed rocker switch. Units in cm. Leaf pivot along Z."""
import struct, os
from pathlib import Path
import numpy as np
import DreamProps as g

def steel_door():
    """One folded steel leaf, drawn at the importer's 90 x 228 cm proxy size."""
    g.start('DoorLeaf')
    enamel='Oxide'
    steel='SilkSteel'
    blue='93a9b0'
    edge='586e76'
    seal='27343a'
    satin='ccd2d0'

    # Join the contours directly. The sight glass has a real cut-out, a
    # pressed reveal and a rubber bead, with no overlapping sheet faces.
    def contour(w,h,y,x=45,z=114):
        return np.array([(x+u*w*.5,y,z+v*h*.5) for u,v in
                         ((-1,-1),(1,-1),(1,1),(-1,1))])
    for side in (-1,1):
        prev=contour(90,228,0)
        def fold(col,mat,w,h,y,x=45,z=114):
            nonlocal prev
            nxt=contour(w,h,side*y,x,z)
            for j in range(4):
                pts=np.array([prev[j-1],prev[j],nxt[j],nxt[j-1]])
                normal=-side*g.norm(np.cross(pts[1]-pts[0],pts[3]-pts[0]))
                axis=np.argmax(np.abs(normal))
                uv=pts[:,[1 if axis==0 else 0,1 if axis==2 else 2]]/[27.,32.]
                g.quad(mat,col,pts,normal,uv)
            prev=nxt
        fold(edge,enamel,90,228,2.04)
        fold('778e98',enamel,89.78,227.78,2.39)
        fold('b4c3c7',enamel,89.18,227.18,2.53)
        fold(blue,enamel,34.8,68.8,2.53,49,157)
        fold(edge,enamel,34.2,68.2,2.74,49,157)
        fold(satin,steel,33.4,67.4,3.07,49,157)
        fold('a9b7b9',steel,29.6,63.6,3.07,49,157)
        fold('84949b',steel,28.4,62.4,2.48,49,157)
        fold(edge,enamel,28.4,62.4,1.08,49,157)
        fold(seal,enamel,27,61,.61,49,157)
        fold(seal,enamel,27,61,0,49,157)
    g.quad('Clear','bed6d8',contour(27,61,0,49,157),(0,1,0))

    # Three knuckle hinges, separated by dark bearing rings.
    for z in (18,108,198):
        g.tube((0,0,z),(0,0,z+12),1.04,seal,enamel,12,lip=0)
        for k in range(3):
            h=z+k*4
            g.tube((0,0,h+.08),(0,0,h+3.91),1.21,satin,steel,12,lip=.12)
    # Mortise lock faceplate and bevelled latch on the closing edge.
    g.box((89.99,0,99),(.29,3.17,19.6),satin,steel,.09)
    g.box((90.18,0,102),(.32,1.41,3.22),'9a9582',steel,.11)
    for side in (-1,1):
        def stud(x,y,z,r):
            g.tube((x,side*(y-.07),z),(x,side*(y+.09),z),r,'89959a',steel,8,lip=.055)
        for x in (33.4,64.6):
            for z in (125,157,189):stud(x,3.07,z,.28)
        # Recessed ventilation grille with downturned louvres.
        g.box((45,side*2.57,40),(47,.42,17.8),edge,enamel,.16)
        g.box((45,side*2.79,40),(44,.18,15.46),seal,enamel,.055)
        for j in range(5):
            g.box((45,side*3.07,34.42+j*3),(44.6,.49,2.41),blue,enamel,
                  .17,g.rot(g.X,side*19))
        g.box((45,side*2.62,10),(84.8,.39,15.9),'adbcbf',steel,.15)
        for x in (4.1,45,85.9):
            for z in (3.61,16.4):stud(x,2.815,z,.28)
        # Brushed lever on a gasket-backed escutcheon, keyway below.
        g.box((83.4,side*2.62,99),(5.87,.63,21.4),seal,enamel,.23)
        g.box((83.4,side*3.12,99),(5.57,.89,21.09),satin,steel,.37)
        for z in (90.38,107.61):stud(83.4,3.565,z,.33)
        def boss(z,a,b,r,col):
            g.tube((83.4,side*a,z),(83.4,side*b,z),r,col,steel,16,lip=.11)
        boss(95,3.42,4.01,1.61,'6d7c80')
        boss(95,3.89,4.23,1.14,satin)
        g.box((83.4,side*4.25,95),(.27,.15,1.57),seal,enamel,.055)
        boss(102,3.42,4.3,2.09,'8d9da0')
        boss(102,4.16,8.93,1.31,satin)
        g.box((78.25,side*8.82,102),(12.83,2.42,2.54),'dce2e2',steel,.74)
        g.box((72.68,side*7.85,102),(1.74,2.25,2.35),satin,steel,.66)

def leaf(name,glass=False):
    g.start(name)
    wood='79523d'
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

steel_door()
leaf('DormDoor')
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
materials=['wood','Metal','Clear','Paint','Lamps','Oxide','SilkSteel']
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

