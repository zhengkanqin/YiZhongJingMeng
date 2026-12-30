"""Local joint curves. Radians, intrinsic XYZ in the Z-up model, emitted as WXYZ."""
from math import *
def is_moving(key):
    return key.startswith('课堂·') and '校服' not in key and '讲师' not in key
LENGTH=16
FPS=24
STRIDE=3
frames=range(0,FPS*LENGTH+1,STRIDE)
def quat(u,v,w):
    a,b,c=cos(u/2),cos(v/2),cos(w/2)
    d,e,f=sin(u/2),sin(v/2),sin(w/2)
    return (a*b*c+d*e*f,d*b*c-a*e*f,a*e*c+d*b*f,a*b*f-d*e*c)
def curve(key,loc):
    X,Y,Z,A=loc[:4]
    phase=tau*((.851*X+.183*Y+.016*X*Y)%1)
    level=round(X-Y)%3
    for frame in frames:
        t=tau*frame/(FPS*LENGTH)
        k=t+phase
        u=v=0.;w=A
        write=(.5+.5*tanh(3.8*(cos((level+1)*t+phase)-.42)))
        if '学生面部' in key:
            u=.017+.029*sin(4*k)-(.332+.07*level)*write-.028*(sin(6*k)**8)
            v=.034*sin(k*3+.85)
            w+=.065*sin(2*k)+.049*cos(3*k+.18)+.07*write
        elif '举手' in key:
            u=-.135+.087*sin(2*k)
            v=.087*sin(5*t)+.04*cos(6*t)
            w+=.282+.199*sin(k)
        elif '落笔' in key:
            u=.017+.021*sin(28*t+phase)+.042*(1-write)
            w+=.045*sin(9*t+phase)+.032*sin(35*t+phase)*(.46+write*.54)
        elif '听讲' in key:
            w+=.032*sin(k*3)+.024*sin(k*2)
            u=.011+.017*cos(2*k)
        elif '教师面部' in key:
            w+=.237*sin(t*2+.5)-.565*(.5+.5*tanh(3.8*(sin(3*t-.93)-.494)))
            v=.035*sin(t*3-.28)
            u=-.046+.036*sin(5*t)+.043*sin(2*t)
        elif '指示' in key:
            v=-.121+.895*(.5+.5*tanh(3.1*(sin(3*t+2.94)-.28)))+.114*sin(4*t)+.043*sin(9*t)
            w+=.103*sin(t*3+.46)
            u=.172*sin(2*t)
        yield quat(u,v,w)
