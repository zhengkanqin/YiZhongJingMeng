"""One mipmapped print sheet for the classrooms, using the GLB's print_notes slot."""
from functools import lru_cache
from pathlib import Path
from math import pi, cos, sin
import io, os
from PIL import Image, ImageDraw, ImageFont

SIZE=2048
# Inset the UVs from each edge. Extend the background into the mip gutters.
CELLS={i:(i%4*512+10,i//4*680+10,492,660) for i in range(8)}
CELLS.update(sign=(12,1372,1552,382),controls=(12,1778,1000,252),
             index=(1036,1778,528,252),journal=(1588,1372,448,658))

def uv(cell,u,v):
    x,y,w,h=CELLS[cell]
    return ((x+u*w)/SIZE,(y+v*h)/SIZE)

@lru_cache(None)
def font(size,style):
    folder=Path(os.getenv('SystemRoot','C:/Windows'))/'Fonts'
    path=folder/('msyh.ttc','msyhbd.ttc','simkai.ttf','STXINGKA.TTF')[style]
    return ImageFont.truetype(str(path if path.is_file() else folder/'simkai.ttf'),size)

def texture():
    canvas=Image.new('RGB',(SIZE,SIZE),'#eae2d4')
    d=ImageDraw.Draw(canvas)
    navy,ink,red,paper='#204c63','#324964','#ae443b','#fcf9ef'
    def start(cell,color):
        nonlocal x,y
        x,y,w,h=CELLS[cell]
        d.rectangle((x-9,y-9,x+w+9,y+h+9),color)
    def text(u,v,s,size,col=ink,style=0,anchor='lm'):
        d.text((x+u,y+v),s,font=font(size,style),fill=col,anchor=anchor)
    def line(points,c,t=2):
        d.line([(x+u,y+v) for u,v in points],c,width=t,joint='curve')
    def rect(u,v,w,h,c):
        d.rectangle((x+u,y+v,x+u+w,y+v+h),c)
    def disc(u,v,r,c):
        d.ellipse((x+u-r,y+v-r,x+u+r,y+v+r),fill=c)
    def hill(u,v,width,height,c,f):
        d.polygon([(x+u+i*width/100,y+v-height*(.55+.25*sin(i*.11+f)+.16*cos(i*.26+f))) for i in range(101)]
                  +[(x+u+width,y+v),(x+u,y+v)],c)
    x=y=0
    # Small changes of ink and handwritten annotations stay visible in first person.
    subjects=[
        ('地理','地球上的大气',('一、大气的垂直分层','按温度变化可分为三层。',
        '对流层　下热上冷，对流旺盛。','平流层　下冷上热，水平运动为主。','高层大气　空气十分稀薄。')),
        ('数学','函数的图象',('二、二次函数','例　y = x²－2x＋1',
        '配方得　y = (x－1)²','顶点为 (1, 0)，对称轴为 x = 1。','开口向上，最小值为 0。')),
        ('语文','古诗文摘录',('《劝学》　荀子','君子曰：学不可以已。',
        '青，取之于蓝，而青于蓝；','冰，水为之，而寒于水。','用比喻引出学习的重要性。')),
        ('物理','运动的描述',('三、匀速直线运动','速度的大小和方向保持不变。',
        '位移与时间成正比。','如果从原点出发，x = vt。','图象中直线的斜率表示速度。'))]
    for i,(sub,topic,rows) in enumerate(subjects):
        start(i,paper)
        text(29,42,sub+'   /   随堂笔记',23,navy,1)
        text(458,42,topic,22,navy,2,'rm')
        rect(27,73,438,4,'#658f9d')
        for j in range(12):
            h=119+j*44
            line([(26,h),(465,h)],'#aac0ca',1)
            if j<len(rows):
                face=0 if '²' in rows[j] else 3
                text(38+(j>0)*12,h-15,rows[j],24,red if not j else ink,face)
        if i==0:
            line([(122,563),(122,351),(114,365)],navy)
            line([(122,563),(407,563)],navy)
            line([(348,563),(183,487),(289,401),(249,359)],red,4)
            for v in (405,489):line([(125,v),(396,v)],'#7b989e')
            for j,s in enumerate(('高层大气','平流层','对流层')):text(31,379+j*74,s,19)
            text(333,591,'气温',20,navy,2)
        elif i==2:
            for j,s in enumerate(('积土成山，风雨兴焉；','积水成渊，蛟龙生焉。','故不积跬步，无以至千里；','不积小流，无以成江海。')):
                text(61,367+j*44,s,27,ink,3)
            line([(49,478),(365,478)],red)
            text(381,550,'积累！',27,red,3)
        else:
            line([(100,544),(413,544),(401,538)],navy)
            line([(159,576),(159,344),(153,355)],navy)
            text(425,544,'x' if i==1 else 't',20)
            text(140,344,'y' if i==1 else 'x',20)
            if i==1:
                line([(251+k,544-k*k/127) for k in range(-150,151)],'#225f92',4)
                text(251,570,'1',18)
                for v in range(350,544,14):rect(250,v,1,8,red)
            else:line([(159,544),(386,367)],'#225f92',4)
        text(245,631,str(14+3*i),16,navy,0,'mm')
    for i,(sub,tone,shade) in enumerate((('地 理','#477a79','#235258'),('数 学','#3e79ad','#294f7d'),
            ('语 文','#ab5344','#763641'),('物 理','#92723c','#594d38'))):
        start(i+4,'#f4efdc')
        rect(-9,-9,39,678,shade)
        rect(40,0,3,660,tone)
        text(72,53,'普 通 高 中   /   学 习 手 册',19,shade)
        rect(72,85,368,3,tone)
        text(78,178,sub,92,shade,2)
        text(77,264,'必修   第 一 册',24,shade)
        disc(369,335,63,'#e3b569')
        hill(31,512,470,135,tone,i)
        hill(31,546,470,100,shade,i+3)
        rect(31,544,470,125,shade)
        text(261,603,'枝 江 一 中   ·   校 本 课 程',19,paper,1,'mm')
    start('journal','#844132')
    rect(19,0,9,658,'#67372b')
    for a in (56,63):
        line([(a,a),(477-a,a),(477-a,658-a),(a,658-a),(a,a)],'#e0bd76',3)
    text(236,229,'备 课 簿',71,'#ffe0a0',2,'mm')
    text(236,503,'枝 江 一 中',29,'#f7d593',2,'mm')
    start('sign','#e5e9e6')
    # A landscape vignette, separate from the school's typography.
    disc(191,191,149,'#235768')
    disc(191,191,137,'#e5e9e6')
    disc(191,191,129,'#235768')
    disc(191,148,41,'#f0bb72')
    line([(93,178),(183,218),(183,277),(103,242),(93,178)],paper,9)
    line([(286,178),(199,218),(199,277),(276,242),(286,178)],paper,9)
    text(925,146,'枝   江   一   中',129,navy,3,'mm')
    rect(435,229,990,4,'#bf975d')
    text(926,285,'人 本        和 谐        至 善        日 新',45,'#466675',2,'mm')
    start('controls','#232d35')
    text(35,46,'多媒体中控',31,'#d0dddd',1)
    for j,s in enumerate(('电脑','展台','白板','音量－','音量＋','静音','电源')):
        x0=64+131*j
        rect(x0-29,95,120,111,'#3c4953' if j!=6 else '#854c45')
        rect(x0-8,117,24,6,'#99dfbf' if j in (0,6) else '#9da9ad')
        text(x0+30,166,s,26,'#e3e9e6',0,'mm')
    start('index','#faf4de')
    text(264,86,'班 级 图 书 角',58,navy,1,'mm')
    rect(54,142,420,3,'#c79254')
    text(264,192,'爱护图书   阅后归位',33,ink,2,'mm')
    out=io.BytesIO()
    canvas.save(out,format='PNG',compress_level=1)
    return out.getvalue()
