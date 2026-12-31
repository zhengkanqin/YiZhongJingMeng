"""Four hand-inscribed charms. Ink follows the curved paper, in centimetres."""
from math import sin,cos,pi,tau
import random
import numpy as np
from PropSurface import strip,cord,sweep,smooth_path,unit

# Brush runs (x, y, pressure) on a 10 by 10 grid. Seal forms of 御/疾/跃/隐.
GLYPHS=(
    [[(2.61,.3,1.05),(1.7,1.39,.98),(.03,2.59,.08)],
     [(2.72,2.51,1.3),(1.81,3.92,.7),(-.14,5.96,.19)],
     [(1.876,4.11,.51),(1.67,6.25,.77),(1.38,9.63,.16)],
     [(4.512,.07,1.12),(3.89,1.7,.79),(3.05,2.62,.09)],
     [(3.8,1.85,.55),(6.62,1.33,.95)],[(3.08,3.67,.32),(6.58,3.08,.76)],
     [(5.24,1.86,.57),(4.95,4.1,.89),(4.89,7.43,.56)],
     [(5.1,5.42,.72),(6.32,5.11,.54)],[(3.51,5.1,.43),(3.31,7.68,.91)],
     [(2.59,8.29,.87),(4.86,7.54,.84),(6.61,6.77,.23)],
     [(7.12,1.53,.32),(9.51,1.1,1.05),(9.43,4.73,.74),(9,6.36,.88),(8.14,5.61,.05)],
     [(7.32,1.23,.59),(7.26,5.44,.85),(7.03,10.33,.05)]],
    [[(5,.04,.28),(6.04,1.13,1.3)],[(2.41,2.01,.49),(6.76,1.64,.74),(9.57,1.44,1.07)],
     [(2.44,1.55,.51),(2.27,5.81,1.02),(.57,9.4,.02)],
     [(-.07,2.21,.17),(1.12,3.58,1.28)],[(-.19,6.02,.87),(2.34,4.22,.23)],
     [(5.26,2.71,1.03),(4.51,4.17,.84),(3.05,5.4,.05)],[(4.61,4.18,.43),(8.87,3.57,.92)],
     [(3.05,6.48,.43),(6.48,5.87,.87),(9.93,5.65,.91)],
     [(6.45,3.84,.74),(5.83,7.33,1.14),(2.72,9.94,.021)],
     [(6.37,6.13,.23),(8.23,8.36,1.121),(10.46,9.17,.07)]],
    [[(.5,1.37,.51),(.85,4.57,1.12)],[(.43,1.44,.41),(3.96,.85,1.16),(3.53,3.68,.83),(.8,4.19,.42)],
     [(2.54,4.18,.79),(2.23,8.12,.66)],[(2.33,6.01,.43),(4.22,5.42,.92)],
     [(.48,5.54,.62),(.87,8.46,.75)],[(-.18,9.11,1.04),(2.12,8.25,.72),(4.11,7.1,.08)],
     [(8.51,.03,1.09),(7,1.13,.74),(4.64,1.94,.04)],
     [(4.32,4.76,.41),(6.63,4.11,.71),(9.84,3.76,1.05)],
     [(6.59,1.39,.69),(6.09,6.54,1.09),(3.31,9.86,.021)],
     [(6.84,4.42,.27),(8.13,7.4,1.198),(10.37,9.29,.03)]],
    [[(.73,.98,.62),(.67,5.36,.92),(.46,10,.21)],
     [(.49,1.14,.36),(3.11,.63,1.05),(1.83,3.28,.54),(2.94,5.46,.78),(1.54,6.12,.12)],
     [(5.72,0,1.09),(4.92,1.19,.88),(3.34,2.69,.05)],
     [(4.91,1.44,.36),(8.02,.85,.97),(6.5,2.88,.29)],
     [(3.95,3.17,.33),(9.11,2.59,1.12),(8.74,5.83,.86),(3.46,6.24,.47)],
     [(4.29,4.64,.59),(8.82,4.18,.46)],
     [(3.59,7.01,.12),(2.53,8.68,.98)],
     [(4.44,6.96,.51),(5.14,8.85,.86),(8.2,9.07,1.21),(8.16,7.67,.03)],
     [(5.9,6.44,.23),(6.99,7.44,1.07)],[(8.62,6.5,.17),(10,7.97,1.09)]]
)

def build(g):
    for idx,name in enumerate(('Ward','Swift','Vault','Veil')):
        rng=random.Random(37282+idx)
        g.start(name)
        glint=('62ede4','ffbc54','b8f76e','db9aff')[idx]
        jade=('19716e','ae5224','3e6541','503364')[idx]
        ink=('47241c','692118','422519','421f26')[idx]
        vermilion='952816'
        foil='d09949'
        base=('efcd80','efb958','decf85','ebcb96')[idx]
        # A pinched lower corner, two fold lines and a loose rolled top edge.
        def pos(y,z,h=0.):
            a=.19*sin(z*.62)+.028*y*y+.005*z*y-.201*cos(y*.78)*sin(z*.35)
            a+=.167*max(0.,z-12.82)**2+.054*max(0.,-z-1.21)**2
            return g.vec((a-h,y+.13*sin(z*.51),z+.052*sin(y*1.62+.31*z)))
        def border(amplitude,seed):
            return amplitude*(sin(41*seed)+.56*sin(141*seed)+.22*cos(177*seed))
        def edge(y,z):
            v=(z+3.72)/18.4
            cut=max(0.,abs(y)-2.87)*max(0.,abs(v-.5)-.44)/.06
            return pos(y+border(.026,v)*abs(y/3.42)**9,
                       z+border(.039,y/7)*abs(v*2-1)**9+cut*(1.-2*v))
        rows=np.linspace(-3.72,14.68,103); cols=np.linspace(-3.42,3.42,43)
        pts=[[edge(y,z) for y in cols] for z in rows]
        tone=np.asarray([[g.rgb(base)*(1-.29*(abs(y)/3.42)**9-.22*abs((z-5.48)/9.2)**9+
            .028*sin(y*2+z)+.021*cos(z*5+y)+rng.uniform(-.033,.033)) for y in cols] for z in rows])
        uv=np.asarray([[(y/6.84+.5),1.-(z+3.72)/18.4] for z in rows for y in cols])
        strip(g,'Talisman',tone,pts,-g.X,uv=uv)
        for k in (0,-1):
            for line in ([p[k] for p in pts],pts[k]):
                strip(g,'Paper','aa6335',[[p,p+.043*g.X] for p in line])
        def run(path,col=vermilion,width=.038,depth=.036,mat='Print',smooth=1):
            arc=smooth_path([(p[0],p[1],p[2] if len(p)>2 else 1.) for p in path],smooth)
            body=[]
            for p,q in zip(arc,arc[1:]):
                count=max(1,int(np.linalg.norm(q[:2]-p[:2])/.19))
                body.extend([p+(q-p)*(s/count) for s in range(count)])
            body=np.asarray(body+[arc[-1]])
            n=unit(np.gradient(body[:,:2],axis=0))
            for k in range(2):
                n[:,k]*=width*np.maximum(body[:,2],.018)
            strip(g,mat,col,[[pos(y-b,z+a,depth),pos(y+b,z-a,depth)]
                for (y,z,_),(a,b) in zip(body,n)],-g.X)
        def circ(y,z,r,w,col,material='Print',depth=.052,a=0,b=tau):
            run([(y+r*cos(t),z+r*sin(t)) for t in np.linspace(a,b,93)],col,w,depth,material)
        for s in (-1,1):
            run([(s*3.16,-3.49),(s*3.16,14.39)],'ae5f25',.057)
            run([(s*3.01,-3.32),(s*3.01,14.26)],foil,.029,.043,'Parker')
            run([(s*2.83,-3.14),(s*2.83,14.08)],vermilion,.017)
            for t in (1,-1):
                z0=5.47+t*8.61
                run([(s*(2.83-y),z0-t*z) for y,z in
                    [(0,1.7),(.49,1.7),(.49,1.36),(1.22,1.36),(1.22,.55),(.49,.55),(.49,.98),(.85,.98)]],width=.051)
                run([(s*1.54,z0),(0,z0)],width=.058)
                run([(s*3.15,z0+.27*t),(0,z0+.27*t)],'ae5f25',.045)
            for t in np.arange(-2.3,13.2,1.17):
                run([(s*2.93,t),(s*2.93,t+.46)],'853415',.018)
            # Folded clouds in the margins.
            run([(s*2.8,8.93),(s*2.3,8.91),(s*1.83,9.15),(s*1.74,9.55),(s*2.07,9.67),
                 (s*2.43,9.29),(s*2.68,9.55),(s*2.23,10.21),(s*1.25,10.03)],'9c451c',.051,.058,smooth=5)
        for rad,w in [(2.61,.023),(2.46,.044),(2.34,.016)]:
            circ(0,6.47,rad,w,foil,'Parker',.042)
        for a in np.linspace(0,tau,33)[:-1]:
            run([(r*cos(a),6.47+r*sin(a)) for r in (2.57,2.41)],'9e431e',.027,.056)
        circ(0,6.47,2.54,.018,glint,'Glow',.063,.21,.98)
        circ(0,6.47,2.54,.012,glint,'Glow',.063,3.6,4.95)
        # Talismans have three sweeping upper hooks and a fading lower zigzag.
        for j in range(3):
            z=13.52-j*.681
            run([(-1.34+j*.19,z-.31,.13),(.74,z+.06,.91),(1.41-j*.06,z-.01,1.16),
                (.32,z-.32,.57),(-.37,z-.72,.06)],vermilion,.175,.08,smooth=7)
        for s in (-1,1):
            run([(s*2.46,10.33,.061),(s*1.03,10.77,.69),(0,11.55,1.),
                (s*.13,10.23,.61),(s*1.44,9.33,.03)],vermilion,.156,.083,smooth=7)
        for j,path in enumerate(GLYPHS[idx]):
            line=[((x-5)*.407,8.42-y*.406,w) for x,y,w in path]
            run(line,ink,.175,.091+j*.002,smooth=6)
            if j%3==0:
                run([(x+.17*w,y+.061*w,w) for x,y,w in line],ink,.016,.089,smooth=7)
        run([(-2.03,3.85,.05),(-.36,3.66,.978),(1.75,3.82,.581),(.53,3.08,.23),(-1.5,2.41,1.13),
             (.91,2.62,.54),(-.7,1.61,.823),(-.29,-.94,.028)],vermilion,.182,.099,smooth=7)
        # A small carved seal below the writing.
        sy,sz=-1.74,.36
        run([(sy+a,sz+b) for a,b in [(-.64,-.66),(-.67,.63),(.67,.68),(.63,-.66),(-.64,-.66)]],width=.08)
        for s in (-1,1):
            run([(sy+s*.42,sz+.41),(sy+s*.16,sz+.41),(sy+s*.16,sz-.43),(sy+s*.42,sz-.43),(sy+s*.42,sz+.11)],width=.075)
        for i in range(58):
            y,z=rng.uniform(-3.1,3.1),rng.uniform(-3.22,13.91)
            run([(y,z),(y+.026,z+rng.uniform(.02,.094))],rng.choice([foil,'bd7e31','bd6329']),rng.uniform(.009,.033),.057)

        # Rolled paper rim, punched eyelet and double-strand silk lanyard.
        hole=pos(-.09,14.06,.11)
        g.ring(hole,.332,.106,'ae7633','Parker',n=28)
        g.oval(hole+g.X*.031,(.044,.288,.288),'4e261a','Cloth')
        for s in (-1,1):
            knots=[hole,(-.53,.26*s,14.78),(-.24,.28*s,15.18),(-.27,-.36*s,15.52),
                   (-.35,-.83,15.53),(-.47,-2.54+.08*s,15.03),(-.54,-3.48+.06*s,14.27),
                   (-.57,-3.84+.045*s,13.13)]
            cord(g,knots,.082,'a72112' if s==1 else '652012','Cloth',9,6)
        g.oval((-.57,-3.84,13.15),(.31,.34,.412),jade,'SilkSteel')
        g.ring((-.58,-3.84,13.14),.336,.048,'e4b766','Parker',g.rot(g.Y,90))
        g.oval((-.59,-3.95,12.61),(.17,.161,.18),glint,'Glow')
        for j in range(13):
            r=rng.uniform(-.29,.24)
            sweep(g,[(-.57,-3.92,12.56,.042,.047),(-.67,-3.91+r,12.09,.066,.071),
                     (-.87+r,-4.02+1.21*r,11.52,.065,.064),
                     (-.83+r,-4.21+1.46*r,10.12+rng.uniform(-.319,.22),.016,.025)],
                     rng.choice(['9d2116','6e2015','96271c','c15322']),'Cloth',6,3)
        g.tube((-.55,-3.92,12.43),(-.63,-3.94,12.22),.225,foil,'Parker',16,lip=.032)

