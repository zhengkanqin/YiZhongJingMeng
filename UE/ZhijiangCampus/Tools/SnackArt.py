"""Print sheets for the can wraps, noodle cup and two faces of the foil pouch."""
from math import cos, sin, tau
import random
import numpy as np


def uv(panel, u, v):
    # Leave a guard band at each colour boundary for texture filtering.
    x,y,w,h=((0,0,1024,512),(1024,0,1024,512),(0,512,1024,512),(1024,512,1024,512),
             (0,1024,1024,512),(0,1536,1024,512),(1024,1024,512,1024),(1536,1024,512,1024))[panel]
    return ((x+4+(w-8)*u)/2048,(y+4+(h-8)*v)/2048)


def atlas():
    from PIL import Image,ImageDraw,ImageFont
    sheet=Image.new('RGB',(2048,2048))
    rng=random.Random(234)
    white='#fffcf4'
    def type_at(x,y,text,size,col=white,font='simhei.ttf',w=0):
        draw.text((x,y),text,fill=col,anchor='mm',stroke_width=w,font=ImageFont.truetype(font,size))
    def line(points,col,width=2):
        draw.line(points,col,width,joint='curve')
    def barcode(x,y,w,h):
        draw.rectangle((x,y,x+w,y+h),white)
        u=x+9
        while u<x+w-11:
            k=rng.randint(1,4)
            draw.rectangle((u,y+6,u+k,y+h-9),'#1b1929')
            u+=k+rng.randint(2,5)
    def table(x,y,w,col):
        for j in range(7):
            line([(x,y+j*20),(x+w,y+j*20)],col,3 if not j else 1)
        for t in (0,.44,.72,1):
            line([(x+t*w,y),(x+t*w,y+120)],col)
        for i,label in enumerate(('营养成分','能量','蛋白质','脂肪','碳水化合物','钠')):
            type_at(x+.22*w,y+i*20+9,label,13,col)
            for t in (.58,.86):
                line([(x+t*w-12,y+i*20+9),(x+t*w+12,y+i*20+9)],col,1)

    for idx,base in enumerate(('#e61620','#17171b','#114cbd','#071528')):
        im=Image.new('RGB',(1024,512),base)
        draw=ImageDraw.Draw(im)
        zero=idx%2
        red='#f3252b'
        if idx<2:
            if zero:
                draw.ellipse((274,-76,750,374),red)
                draw.rectangle((0,0,1023,48),'#131215')
            # The lower edge of the white ribbon traces a second, tighter bend.
            xs=range(1024)
            ribbon=[(x,289+28*sin(x*.012+2.4)) for x in xs]
            draw.polygon(ribbon+[(x,y+22+15*cos(x*.021)) for x,y in ribbon[::-1]],white)
            line([(x,y+33+15*cos(x*.021)) for x,y in ribbon],'#ff9d97',3)
            type_at(512,92,'Coca-Cola',53,white,'georgiaz.ttf')
            type_at(512,189,'可口可乐',92,white,'simkai.ttf',3)
        else:
            # Blue boundary rings and the curved white sash on the red and blue disc.
            for j in range(6):
                r=147+21*j
                draw.ellipse((512-r,161-r,512+r,161+r),outline='#155bcc' if zero else '#2164dc',width=3)
            draw.ellipse((370,19,654,303),white)
            draw.ellipse((379,28,645,294),'#1153cb')
            cap=[(512+133*cos(t),161+133*sin(t)) for t in np.linspace(-tau*.5,0.,130)]
            draw.polygon(cap+[(645,173),(379,173)],red)
            sash=[(x,130+13*sin((x-379)*tau/266)) for x in range(382,643)]
            draw.polygon(sash+[(x,y+66) for x,y in sash[::-1]],white)
            type_at(512,162,'PEPSI',59,'#06172a','ariblk.ttf')
            type_at(512,336,'百事可乐',48,white,'simhei.ttf',1)
        if zero:
            draw.rounded_rectangle((347,375,677,439),radius=16,fill=red if idx==1 else '#066ced')
            type_at(421,406,'无糖',47,white,'simhei.ttf',1)
            type_at(567,407,'ZERO',48,white,'ariblk.ttf')
        else:
            type_at(512,403,'经 典 原 味',32)
        type_at(512,468,'330 mL',20,white,'arialbd.ttf')
        table(44,63,211,white)
        barcode(804,354,166,71)
        type_at(871,182,'碳酸饮料',23)
        type_at(871,216,'冷藏后饮用',19)
        for i in range(16):
            x,y=rng.choice((295,732))+rng.randrange(-38,36),rng.randint(30,488)
            r=rng.randrange(2,8)
            draw.ellipse((x-r,y-r,x+r,y+r),outline=white,width=1)
        sheet.paste(im,((idx%2)*1024,(idx//2)*512))

    for side in (0,1):
        im=Image.new('RGB',(1024,512),'#fff0c7')
        draw=ImageDraw.Draw(im)
        for y in (24,440):
            draw.rectangle((0,y,1024,y+46),'#b83118')
            for x in range(0,1024,32):
                line([(x,y+32),(x,y+12),(x+22,y+12),(x+22,y+32),(x+12,y+32),(x+12,y+22)],'#ffbe50',4)
        if side:
            table(265,161,242,'#672817')
            type_at(637,188,'拌匀后趁热享用',26,'#672817')
            barcode(556,249,164,77)
        else:
            red='#bf3516'
            type_at(512,127,'一 中   ·   小 食 堂',35,red,'simkai.ttf',1)
            type_at(512,228,'土豆丝面',130,'#472312','simkai.ttf',4)
            draw.rounded_rectangle((332,324,692,386),radius=31,fill=red)
            type_at(512,353,'鲜切土豆丝拌面',39)
            for x in (164,860):
                draw.ellipse((x-62,164,x+62,288),outline=red,width=6)
                type_at(x,222,'鲜' if x<512 else '香',74,red,'simkai.ttf',2)
        sheet.paste(im,(0,1024+side*512))

    for side in (0,1):
        im=Image.new('RGB',(512,1024),'#ffc310')
        draw=ImageDraw.Draw(im)
        for j in range(32):
            t=j*tau/32
            draw.polygon([(256,410)]+[(256+861*cos(a),410+861*sin(a)) for a in (t,t+.081)],'#ffd534')
        if not side:
            draw.ellipse((81,106,431,510),'#fd861b',outline='#fff7bb',width=9)
            draw.ellipse((94,118,422,496),'#ffcf22')
            draw.ellipse((118,132,395,440),'#ffe54d')
            for off,col in ((14,'#9d1c11'),(0,'#e6251e')):
                draw.polygon([(25,267+off),(361,206+off),(489,206+off),(453,284+off),
                              (484,376+off),(133,427+off),(25,413+off),(59,332+off)],col)
            type_at(256,306,'乐事',149,white,'simhei.ttf',2)
            type_at(256,455,"Lay’s",54,'#aa261a','georgiaz.ttf')
            type_at(256,558,'经典原味',55,'#812a17','simhei.ttf',1)
            type_at(256,617,'香 脆 薯 片',34,'#812a17')
            for x,y,a in ((310,706,-.31),(208,773,.46),(278,861,-.26)):
                for dy,col in ((12,'#ce680d'),(0,'#ffdf69'),(-6,'#fff0a7')):
                    draw.polygon([(x+138*cos(t),y+dy+54*sin(t)+a*90*cos(t)-46*cos(t)**2)
                                  for t in np.linspace(0,tau,75)],col)
                for j in range(26):
                    dx=rng.randint(-111,111)
                    v=y+rng.randint(-25,18)+a*dx*.66-46*(dx/138)**2
                    draw.ellipse((x+dx,v,x+dx+3,v+4),'#efb02b')
        else:
            type_at(132,202,'乐事薯片',41,'#941a15','simhei.ttf',1)
            table(25,360,192,'#7a3921')
            barcode(294,600,176,98)
            draw.rectangle((241,0,263,1023),'#e19d15')
            for x in (244,250,256):
                line([(x,0),(x,1023)],'#ffcf4e')
        sheet.paste(im,(1024+512*side,1024))

    pixels=np.asarray(sheet)
    out=np.empty((2048,2048,4),np.uint8)
    out[:,:,:3]=pixels[:,:,::-1]
    out[:,:,3]=255
    return (out,)
