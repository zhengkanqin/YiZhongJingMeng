"""Deterministic metre-scale procedural marble, aggregate floor and classroom graphics."""
import numpy as np, cv2, math
from pathlib import Path
dest=Path('maps')
def materials():
    rng=np.random.default_rng(1473)
    N=1536
    x=np.arange(N,dtype='f')/N;y=x[:,None]
    def noise(w,h=None):
        if h==None:h=w
        return cv2.remap(rng.normal(size=(h,w)).astype('f'),np.broadcast_to(x*w,(N,N)),np.broadcast_to(y*h,(N,N)),cv2.INTER_CUBIC,borderMode=cv2.BORDER_WRAP)
    warp=noise(6,3)*.036+noise(13,6)*.014+noise(25,15)*.008+noise(55,37)*.0029+noise(124,97)*.0017+noise(391)*.00061
    phi=(x+warp)*math.tau
    cloud=noise(8,3)*7+noise(16,9)*5+noise(72,48)*3+noise(250,190)*4
    a=np.sin(9*phi+noise(6,2)*.95)
    val=220+cloud*1.33+22*a+10*np.sin(24*phi)+4*np.cos(phi*55)+noise(768)*4+noise(N)*4
    val-=37*np.exp(-np.square(8*(a-.42)))+12*np.exp(-np.square(5*np.cos(23*phi)))
    cv2.imwrite(str(dest/'vein.jpg'),np.clip(val,129,255).astype('uint8'),[1,96])
    ar=noise(11)*3+noise(150)*7+noise(678)*13+noise(N)*13+168
    f=noise(329);ar+=np.where(f>1.17,62,np.where(f<-1.1,-53,0))
    cv2.imwrite(str(dest/'terrazzo.jpg'),np.clip(ar,32,255).astype('uint8'),[1,95])
if __name__=='__main__':materials()

def panels():
    from PIL import Image,ImageDraw,ImageFont
    from functools import lru_cache
    from math import cos,sin,pi
    import random
    rng=random.Random(729)
    @lru_cache(None)
    def font(s,f):
        return ImageFont.truetype('C:/Windows/Fonts/'+['msyh.ttc','msyhbd.ttc','simkai.ttf'][f],s)
    def new(w,h,col):
        nonlocal im,d
        im=Image.new('RGB',(w,h),col);d=ImageDraw.Draw(im)
    im=d=None
    def out(name):im.save(dest/('print_'+name+'.jpg'),quality=95,subsampling=0)
    def text(x,y,content,size,color,f=0,anchor='mm'):
        d.text((x,y),content,fill=color,font=font(size,f),anchor=anchor)
    def ln(x,y,w,h,c,t=2):d.line((x,y,w,h),fill=c,width=t)
    def rect(x,y,w,h,c,ol=None,t=1):d.rectangle((x,y,x+w,y+h),fill=c,outline=ol,width=t)
    R='#ae172b';navy='#224367';cobalt='#1653a3'
    for num,s in enumerate(['学之染人甚于丹青','心无旁骛全力以赴']):
        new(2560,210,'#fffbfa')
        for delta in [4,14]:rect(delta,delta,2559-delta*2,209-delta*2,None,R,4 if delta==4 else 2)
        for x in (9,2507):
            for y in (9,154):rect(x,y,44,44,None,R,3);rect(x+9,y+9,26,26,None,R,3)
        for i,ch in enumerate(s):text(209+262*i+(312 if i>3 else 0),99,ch,156,R,1)
        out('motto'+str(num))
    new(1920,1080,'#edfaff')
    sky=['#103a97','#227ad1','#4eaff4','#bfe4fb']
    for i in range(4):rect(0,i*245,736,245,sky[i])
    for x,y in [(66,84),(489,179),(608,53),(190,102),(367,198),(213,408),(114,309),(250,318),(475,75)]:
        d.ellipse((x-4,y-4,x+4,y+4),fill='white')
    for y in [245,490,735]:
        for x in range(0,735,26):ln(x,y,x+14,y,'white')
    d.polygon([(0,910),(120,813),(235,884),(436,760),(610,888),(736,847),(736,980),(0,980)],fill='#488bbc')
    d.polygon([(353,811),(436,760),(504,810),(438,790),(395,813)],fill='white')
    for y,s in [(123,'高层大气'),(384,'平流层'),(630,'对流层')]:text(185,y,s,43,'white',1)
    d.line([(290,907),(400,735),(400,656),(578,490),(260,245),(405,0)],fill='#fff8a3',width=9)
    for x,y in [(400,735),(578,490),(260,245)]:d.ellipse((x-13,y-13,x+13,y+13),fill='white')
    text(605,410,'气温',30,'white')
    rect(736,0,1184,134,'#167bc8')
    text(788,63,'归纳总结    /    大气的垂直分层',54,'white',1,'lm')
    cols=[770,1060,1485,1894];rows=[172,293,517,741,960]
    for i in range(4):
        for j in range(3):
            rect(cols[j],rows[i],cols[j+1]-cols[j],rows[i+1]-rows[i],['#b1e2ff','#f8feff','#def4ff','#f7ffff'][i],'#6cb7d9',3)
    for i,row in enumerate([['垂直分层','气温变化','大气运动'],['高层大气','先降低后升高','空气稀薄'],['平流层','随高度升高而升高','水平运动为主'],['对流层','随高度升高而降低','对流运动显著']]):
        for j,t in enumerate(row):text((cols[j]+cols[j+1])/2,(rows[i]+rows[i+1])/2,t,41 if i==0 else 38,navy,int(i==0))
    rect(0,980,1920,100,'white')
    text(51,1026,'地理   /   自然环境中的物质运动',31,navy,0,'lm');text(1712,1025,'◀    19 / 27    ▶',29,navy)
    out('lcd_geo')
    new(1920,1080,'#fbfefa')
    rect(0,0,1920,143,'#228758')
    d.polygon([(1400,0),(1920,0),(1920,143),(1538,143)],fill='#4ea05a')
    text(83,68,'语文   /   沁园春 · 长沙',58,'white',1,'lm');text(1703,68,'学习任务',43,'white',1)
    text(115,248,'我们的目标',63,'#1b674d',1,'lm')
    for i,line in enumerate(('朗读诗词，感受节奏变化与意象之美。','圈画写景的动词，体会炼字的妙处。','选择你喜欢的一句，和同桌分享阅读感受。')):
        y=415+i*204;ln(98,y-93,1822,y-93,'#a7c8bc',2)
        text(166,y,str(i+1).zfill(2),70,'#257b5e',1)
        text(315,y,line,56,'#32454d',0,'lm')
    out('lcd_lit')
    for k in range(4):
        new(940,985,'#23262b')
        for j in range(1800):
            x=rng.randrange(942);y=rng.randrange(986);c=rng.randrange(35,45)
            ln(x,y,x+rng.randrange(55),y+rng.randrange(-4,5),(c,c+3,c+8),rng.randrange(1,5))
        chalk='#dfe2de';ochre='#fadb92';blue='#addae2'
        if k==1:
            text(423,90,'3. 大气的垂直分层',62,chalk,2)
            ln(150,197,150,854,chalk,4);ln(150,854,793,854,chalk,4)
            for u,v in [(150,197),(793,854)]:d.ellipse((u-7,v-7,u+7,v+7),fill=chalk)
            for j,num in enumerate(['85','55','12']):
                y=304+207*j;text(87,y,num,44,chalk,2)
                for x in range(165,816,29):ln(x,y,x+12,y,chalk)
            d.line([(475,842),(387,718),(401,657),(578,511),(281,304),(403,195)],fill=ochre,width=5)
            for j,s in enumerate(['高层大气','平流层','对流层']):text(688,380+204*j,s,52,ochre,2)
            text(397,918,'气温随高度变化',48,blue,2)
        else:
            lines=[['第二章   地球上的大气','一、大气的组成','干洁空气 与 水汽','二、大气的受热过程','地面辐射 ↑','大气逆辐射 ↓'],[],['沁园春 · 长沙','意象  →  意境','远眺   群山','近观   江水','仰视   天空','俯瞰   水底'],['写景与抒情','景中有情','情景交融','朗读提示','节奏  ·  重音','停顿  ·  语气']][k]
            for i,s in enumerate(lines):
                text(46+(i%3)*46,111+137*i,s,66 if i else 70,[chalk,chalk,ochre,chalk,blue,blue][i],2,'lm')
            ln(55,169,656,157,chalk,4)
        out('chalk'+str(k))
    new(2400,800,'#f7f5eb')
    for i,title in enumerate(['班级公约','作息时间','学习园地','值日安排','读书计划','成长记录']):
        x=11+i*397;rect(x,8,391,354,'#fcfaf7','#224f85',6)
        text(x+196,48,title,46,R,1)
        for y in range(113,337,30):
            for j in range(rng.randrange(14,21)):
                rect(x+26+17*j,y,rng.randrange(8,15),rng.randrange(8,14),'#9cacab')
    rect(10,370,2380,419,'#dfedee','#224f85',6)
    text(1200,415,'今 日 事     今 日 毕　　　　　　我 的 习 惯     由 我 自 己 书 写',44,R,1)
    for i in range(9):ln(70,465+i*35,2329,465+i*35,'#77a0ab',2)
    for i in range(29):ln(70+i*80,466,70+i*80,745,'#77a0ab',2)
    for j in range(8):
        for i in range(28):
            if rng.random()<.71:
                text(111+i*80,483+j*35,rng.choice(['语文','自习','数学','外语','历史','体育','物理','地理','美术','劳动']),20,navy,0)
    out('rear')
    new(660,940,'#fbf4c7')
    rect(0,0,660,129,'#bbdc8d');text(330,64,'班务公告栏',87,R,1)
    for i,ti in enumerate(['课 程 表','值 日 表']):
        rect(40,160+389*i,577,343,'#fffefc')
        text(330,209+389*i,ti,44,navy,1)
        for j in range(8):
            ln(69,256+389*i+j*31,586,256+389*i+j*31,navy)
            ln(69+74*j,256+389*i,69+74*j,473+389*i,navy)
    out('memo')
    new(896,1248,'#f9f7ed')
    text(451,96,'随 堂 笔 记',53,navy,1)
    ln(70,173,824,173,cobalt,6)
    for j in range(15):
        y=257+j*65
        ln(56,y,840,y,'#93b6cc',3)
        if j in [4,10,14]:continue
        for k in range(rng.randrange(8,27)):
            u=62+k*29
            pts=[(u+t*3,y-rng.randrange(6,33)) for t in range(8)]
            d.line(pts,fill='#637283',width=2)
    out('notes')
if __name__=='__main__':panels()
