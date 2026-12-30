from pathlib import Path
import numpy as np, cv2, math
T=Path('maps');T.mkdir(exist_ok=True)
R=np.random.default_rng(903)
def noise(a,b=None,n=768):
    if b is None:b=a
    z=R.normal(size=(b,a)).astype('f')
    coord=np.arange(n,dtype=np.float32)/n
    return cv2.remap(z,np.broadcast_to(coord*a,(n,n)),np.broadcast_to(coord[:,None]*b,(n,n)),cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
def save(name,arr,q=94):
    cv2.imwrite(str(T/(name+'.jpg')),np.clip(arr,0,255).astype('uint8'),[cv2.IMWRITE_JPEG_QUALITY,q])
v,u=np.mgrid[0:768,0:768]/768
dust=noise(11)*4+noise(30)*2+noise(75)*2+noise(256)*4+noise(768)*7
for name,w,h in [('pave',8,8),('tile',6,12),('marble',4,4),('slab',6,4)]:
    i,j=u*w,v*h
    if name=='tile':i+=np.floor(j)*.5
    base=239+dust*(.61 if name=='tile' else 1)+R.normal(0,6,(h,w))[j.astype(int),i.astype(int)%w]
    a,b=i%1,j%1
    base[np.minimum(a,b)<.019]-=67 if name=='pave' else 37
    base[np.maximum(a,b)>.987]+=15
    save(name,base)
a=u*24;b=v*14
save('roof',221+dust*.56+17*np.sin(a*math.tau)+12*np.sin(a*math.tau*2)-40*((b%1)<.064)+12*(b%1))
save('asphalt',237+dust*1.41+noise(5)*4)
save('grass',212+dust*1.9+noise(224)*11+noise(32)*11+noise(4)*10)
save('leaf',207+dust*2.3+noise(34)*22+noise(113)*20)
save('lake',212+noise(6,57)*14+noise(23,152)*22+noise(13,134)*13)
save('grain',243+dust*.56)
save('wood',232+noise(23,9)*6+noise(134,8)*8+noise(371,23)*4+dust*.6)
def sky():
    W,H=4096,2048
    px=np.arange(W,dtype='f')*np.float32(math.tau/W);sn=np.sin(px);cs=np.cos(px)
    img=np.zeros((H,W,3),np.uint8)
    ns=R.normal(size=(1024,1024)).astype('f')
    for k in range(0,H,64):
        el=(.5-np.arange(k,k+64,dtype='f')[:,None]/H)*math.pi
        al=np.sin(el)
        dist=1/np.maximum(al,.018)
        X=cs*np.cos(el)*dist;Y=sn*np.cos(el)*dist
        f=0
        for j in range(8):
            scale=2.8*(2.07**j)
            f=f+(.57**j)*cv2.remap(ns,X*scale+333,Y*scale+275,cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
        a=np.minimum(np.maximum(al,0)**.62*1.19,1)
        cloud=np.clip((f-.34)*.81,0,1)*np.clip((al-.011)*9,0,1)
        grad=np.clip((np.roll(f,4,axis=1)-f)*28,-33,29)
        for i,(lo,hi) in enumerate(zip((245,231,211),(205,134,59))):
            base=lo+(hi-lo)*a
            img[k:k+64,:,i]=np.clip(base*(1-cloud)+cloud*(248-6*i+grad-12*f),0,255)
    save('sky',img,95)
sky()

import detail_maps
detail_maps.materials()
detail_maps.panels()
