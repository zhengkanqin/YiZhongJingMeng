import os,sys,pickle,json,time
from pathlib import Path
from kit import G,I,M,B
import people
people.create_people()
import axis,teaching,sports,park,mobility,annex,living
for mod in [axis,teaching,sports,park,mobility,annex,living]:
    if not hasattr(mod,'build'):continue
    mod.build()
    print(mod.__name__,len(G),len(I),len(B))
for k in G:
    for m,s in G[k]:
        assert m in M,(k,m)
appear={}
for name in M:
    tex=''
    for t,w,names in [('pave',6.4,'pave ash t_tilefloor warm sidewalk s_concrete'),('marble',4.6,'marble rubble'),('slab',6,'a_wall a_panel'),('roof',4.8,'roof a_gym l_roof'),('tile',1.8,'tile body'),('lake',13,'lake'),('asphalt',5,'asphalt'),('grass',6,'grass t_lawn s_pitch s_pitch2 s_lawn'),('wood',1.2,'wood t_desk t_desk2 t_seat t_door'),('grain',3,'white s_rubber s_cinder s_red s_court s_multicourt s_netplay s_step s_step2 band plinth'),('leaf',3,'trim pine hedge flower yellow wineleaf flower2 t_leaf1 t_leaf2 t_leaf3')]:
        if name in names.split() or (t=='leaf' and name.startswith('leaf')):
            tex=t;appear[name]=[tex,w]
for n in ('a_sand','a_cloud','l_plaster'):appear[n]=['slab',5]
for k,tx,w in [('d_end','tile',1.47),('d_blue','grain',1.46),('d_timber','wood',1.19),('d_board','wood',1.394),('d_floor','terrazzo',3.07)]:
    appear[k]=[tx,w]
appear['l_cool']=['tile',1.8]
appear['云纹白石']=['vein',4.97]
appear['碑前草坪']=['grass',1.4]
for m in M:
    if m.startswith('print_'):appear[m]=[m,1]
    if m=='c_terra':appear[m]=['terrazzo',2.47]
    if m in ['c_wood','c_desk','c_door']:appear[m]=['wood',1.24]
print('vertices',sum(len(p) for g in G.values() for p,f in g.values()),'instances',sum(len(i) for i in I.values()))
starts=dict(car=[7.5,-13.5,.038,.51],moto1=[-4.55,-9,.037,-.34],moto2=[-25,29,.055,-1.14],guide=[0,-16,.045,0],motoRider=[0,0,0,0])
pickle.dump((G,I,M,B,appear,starts),open('campus.bin','wb'),5)
json.dump(B,open('colliders.json','w'))
