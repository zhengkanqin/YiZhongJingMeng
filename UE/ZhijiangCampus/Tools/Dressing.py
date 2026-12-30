"""Small, non-interactive set dressing. Coordinates use the source artist's X/Y metres."""
import numpy as np
from collections import defaultdict
from math import sin,cos,pi
from functools import lru_cache

def linear(color):
    if not isinstance(color,str):return np.asarray(color)
    c=np.array([int(color[i:i+2],16) for i in (0,2,4)])/255.
    return np.maximum(c**2.2,.004)

@lru_cache(None)
def patches(n):
    pts=[];faces=[];uv=[];norm=[]
    steps=np.linspace(-1,1,n+1)
    for axis in [0,1,2]:
        right=(axis+1)%3;up=(axis+2)%3
        for side in [-1,1]:
            for j,s in enumerate(steps):
                for i,t in enumerate(steps):
                    p=[0.,0.,0.]
                    p[axis]=side;p[right]=t;p[up]=s*side
                    a=len(pts);pts.append(p);norm.append(np.eye(3)[axis]*side)
                    uv.append([t*.5+.5,.5+s*.5])
                    if i<n and j<n:faces.extend([[a,a+1,a+n+1],[a+1,a+n+2,a+n+1]])
    return np.asarray(pts),np.array(faces),np.asarray(uv),np.asarray(norm)

class Dressing:
    def __init__(self):
        self.parts=defaultdict(list)
    def add(self,key,color,p,no,uv,tri):
        # Swapping X and Y converts the source winding to Unreal's front-face winding.
        self.parts[key].append((p[:,[1,0,2]],no[:,[1,0,2]],uv,linear(color),tri))
    def box(self,key,color,centre,size,radius=0,wrinkle=0):
        s=np.array(size)*.5
        p,tri,uv,no=patches(1 if not radius else (5 if wrinkle else 3))
        v=p*s
        if radius:
            half=np.maximum(.0001,s-radius)
            q=np.maximum(-half,np.minimum(half,v))
            d=v-q
            no=d/np.maximum(.0001,np.linalg.norm(d,axis=1,keepdims=True))
            v=q+radius*no
        if wrinkle:
            x,y,z=p.T
            ripple=.38*np.sin(13*x+4*y)+.26*np.sin(8*y-7*x)+.2*np.cos(x*27-y*3)+.12*np.cos(33*y+x*2)
            v[:,2]+=wrinkle*(ripple+.87*(1-x*x)*(1-y*y))*z
            v[:,0]+=wrinkle*.33*ripple
            v[:,1]+=wrinkle*.31*ripple
        self.add(key,color,v+np.asarray(centre),no,uv,tri)
    def can(self,key,color,x,y,z,r,h,r2=None,n=12):
        if r2 is None:r2=r
        a=np.arange(n)*2*pi/n
        side=np.column_stack([np.cos(a),np.sin(a),np.zeros(n)])
        p=np.vstack((side*r,side*r2+[0,0,h],side*r2+[0,0,h],[[0,0,h]]))+[x,y,z]
        top=np.tile([0.,0.,1.],(n+1,1));no=np.vstack((side,side,top))
        tri=[]
        for i in range(n):
            j=(i+1)%n;tri.extend([[i,j,n+i],[j,n+j,n+i],[3*n,i+2*n,j+2*n]])
        self.add(key,color,p,no,p[:,[0,2]],tri)

def sleeping():
    d=Dressing()
    colors=['9fb9ce','d7c5ac','c7d3c4','93aec0','c9cec2','a9c0c7','e0ccb6','c1cdd5']
    for j,side in enumerate((-1,1)):
        y=15.54+1.598*side
        for i,x in enumerate((4.018,6.193)):
            end=(-1 if i==0 else 1)
            for k,z in enumerate((.411,1.807)):
                tone=colors[j*4+i*2+k]
                d.box('Linen',tone,(x,y,z+.10),(1.986,.855,.075),.034,.006)
                d.box('Paint','f3f1e5',(x+end*.741,y,z+.202),(.396,.667,.115),.056,.014)
                for m in (0,1,2):
                    d.box('Linen',tone if m!=1 else 'e1e4da',(x-end*(.579-.013*m),y,z+.18+.062*m),(.588,.766,.068),.032,.009)
                d.box('Paint','8ca6bc',(x-end*.595,y,z+.337),(.502,.074,.007))
                # The narrow piping at the ends helps the sheets read from the doorway.
                for q in (-1,1):
                    d.box('Paint','f1f2e8',(x+.356*end,y+.405*q,z+.128),(.97,.013,.008))
    return d.parts

def dining():
    d=Dressing()
    for side in (-1,1):
        for j in range(9):
            x=-169.5+15.28*side
            d.box('Enamel','789e9f',(x,248.47+j*2.31,.754),(.085,2.274,1.343))
        d.box('Metal','678383',(x,257.91,1.46),(.092,21.07,.073))
    for i in range(8):
        x=-169.5+(i-3.5)*3.64
        for z in (1.876,2.60):
            d.box('Metal','bbc3c4',(x,268.306,z),(3.394,.09,.065))
        d.box('Clear','ccede4',(x,268.314,2.293),(3.355,.02,.719))
        d.box('Lamps','fff4d2',(x,268.67,2.675),(2.36,.28,.052))
        d.box('Metal','cfd8d8',(x,267.601,1.148),(3.54,.077,.096))
        for s in (-1,1):
            u=x+s*1.353
            d.box('Metal','b4b8b4',(u,268.13,1.348),(.043,.043,.37))
            d.box('Enamel','224244',(u,268.10,1.553),(.261,.109,.235),.025)
            d.box('Paint','acd89c',(u,268.037,1.565),(.197,.012,.121))
            for w in range(4):
                d.can('Enamel','f8f3de',u,268.675,1.179+w*.049,.081,.082,.137)
        for j in range(4):
            u=x+(j-1.5)*.62
            d.box('Metal','c2c8ca',(u,268.53,1.253),(.50,.50,.022))
            d.box('Metal','7f898d',(u,268.53,1.285),(.15,.047,.055))
        # Enamel panels, trims, and recessed doors under each counter.
        for k in (-1,0,1):
            d.box('Enamel','86a8a4',(x+1.15*k,267.837,.606),(1.137,.047,.914))
        d.box('Metal','496c6d',(x,267.80,.176),(3.61,.067,.107))
    for i,x in enumerate((-181.63,-175.91,-163.09,-157.37)):
        for j in range(6):
            y=249.8+2.92*j
            if (i+j)%3!=0:
                d.box('Enamel','cde7db',(x,y,.94),(.204,.16,.134),.012)
                d.box('Paint','557a7c',(x,y,1.011),(.11,.031,.003))
                d.box('Paint','fffffa',(x,y,1.036),(.085,.011,.051))
        for j in (1,3,5):
            y=249.8+2.92*j
            d.box('Paint','e2e8e5',(x,y,3.91),(1.19,.594,.102))
            for v in range(10):d.box('Metal','577076',(x,y+(v-4.5)*.047,3.838),(.996,.02,.035))
    for j in range(8):
        y=248+j*2.711
        d.box('Enamel','e0dfcf',(-169.5,y,3.96),(30.86,.088,.104))
    return d.parts

def courtyard():
    d=Dressing()
    rand=np.random.default_rng(61520)
    # Wind-blown small leaves on the paving below the benches.
    for x,y,length in [(-79.20,82,41),(79.20,82,41),(-79.60,223,39)]:
        for i in range(128):
            side=rand.choice([-1.,1.])
            u=x+side*rand.uniform(.55,2.86);v=y+rand.uniform(0,length)
            z=.108 if abs(u-x)<2.30 else .122
            rad=rand.uniform(.035,.082);a=rand.uniform(0,2*pi)
            f=np.array([cos(a),sin(a),0])*rad
            h=np.array([-sin(a),cos(a),0])*rad*.41
            p=np.asarray([-f,h,f,-h,[0,0,.014]])+[u,v,z]
            c=rand.choice(['805434','b97639','c79743','bd974c','9d6035','99a24a'])
            d.add('Paint',c,p,np.tile([0.,0.,1.],(5,1)),p[:,:2],np.array([[0,4,1],[1,4,2],[2,4,3],[3,4,0]]))
    return d.parts

