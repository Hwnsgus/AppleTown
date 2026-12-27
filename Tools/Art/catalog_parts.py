"""Shared lathed, upholstered and turned parts for the Orchard furniture collection."""
from meshkit import *

oak='BA7044'
maple='E6A259'
pine='FFCF83'
wood='87473A'
walnut='633C38'
honey='FFB735'
gold='D88927'
cream='FFF2CD'
milk='FFFAEA'
berry='B53A4B'
coral='F26459'
melon='FF966D'
pink='FFA4B2'
peach='FFD0B7'
sky='6AC7DD'
aqua='9AE6D3'
mint='52C8A7'
teal='197E82'
fir='145662'
leaf='539844'
lime='9ED665'
sea='4184B3'
navy='243D57'
lilac='B0A3EB'
plum='684979'
ink='312C40'
steel='9CB5BE'

def part(name):
    return Shape('SM_'+name)

def box(m,p,d,c,b=1.4,r=(0,0,0)):
    m.box(p,d,c,r,bevel=b)

def bun(m,p,d,c,power=.45,r=(0,0,0),n=16):
    m.ball(p,d,c,r,n,10,power=power)

def disc(m,x,y,z,r,h,c,face=False,n=24):
    a=(x,y,z)
    m.rings([(-h*.5,r*.94,r*.94),(-h*.34,r,r),(h*.34,r,r),(h*.5,r*.94,r*.94)],
            c,n,a,(90,0,0) if face else (0,0,0))

def legs(m,x,y,h,w=4,c=oak,splay=0,cap=0):
    for a in (-1,1):
        for b in (-1,1):
            m.rings([(0,w*.75,w*.75,a*splay,b*splay),(2,w*.85,w*.85,a*splay,b*splay),
                     (h*.9,w,w),(h,w*1.03,w*1.03)],c,12,(a*x,b*y,0))
            if cap: disc(m,a*(x+splay),b*(y+splay),cap*.5,w*.9,cap,gold,False,12)

def knob(m,x,y,z,r=3):
    disc(m,x,y,z,r*1.18,2,wood,True,14)
    m.ball((x,y-1.8,z),(r,2.6,r),honey,n=12,k=7)

def drawer(m,x,y,z,w,h,c,dual=False):
    box(m,(x,y,z),(w,4,h),c,1.9)
    for dx in ([-.3*w,.3*w] if dual else [0]):
        knob(m,x+dx,y-2.2,z,min(3.2,h*.23))

def glint(m,x,y,z,s,c=cream):
    m.pill((x-s*.45,y,z-s*.42),(x+s*.33,y,z+s*.55),s*.13,c,n=8,k=6)
    m.pill((x+.06*s,y,z-s*.46),(x+s*.47,y,z+s*.05),s*.08,c,n=8,k=6)

def blossom(m,x,y,z,w,c=milk,front=True):
    for k in range(5):
        a=tau*k/5
        m.ball((x+.59*w*sin(a),y if front else y+.59*w*cos(a),z+.59*w*cos(a) if front else z),
               (.39*w,.19*w if front else .39*w,.39*w if front else .16*w),c,n=9,k=6)
    m.ball((x,y-w*.14 if front else y,z if front else z+w*.14),.38*w,honey,n=10,k=6)

def book(m,p,size,c,r=(0,0,0)):
    w,d,h=size
    s=Shape('Book')
    box(s,(0,0,0),(w*1.02,d,h),cream,1)
    for a in (-1,1): box(s,(0,0,a*h/2),(w+2,d+1,1.3),c,.5)
    box(s,(0,-d/2,0),(w+2,2.8,h+1.4),c,1)
    for a in (-1,1): box(s,(a*w*.36,-d/2-1.4,0),(2,.8,h),honey,.2)
    m.place(s,p,r)

def cup(m,x,y,z,s=1.,c=milk):
    u=Shape('Cup')
    disc(u,0,0,1,11,2,cream)
    u.rings([(1,5,5),(2,6,6),(5,7.6,7.6),(12,8,8),(13,7.5,7.5)],c,20)
    u.hoop((0,0,12.9),7.6,.8,cream)
    u.hoop((8,0,8),3.6,1.4,c,(90,0,0),14)
    disc(u,0,0,13.05,6.9,.3,walnut)
    blossom(u,0,-7.4,7,3,cream)
    m.place(u,(x,y,z),scale=(s,s,s))

def pot(m,x,y,z,s=1.,c=coral,flowers=True):
    u=Shape('Pot')
    u.rings([(0,6,6),(1,7,7),(13,10,10),(16,9,9)],c)
    u.hoop((0,0,14),9.8,1.6,cream)
    disc(u,0,0,16,8,.9,wood)
    for j in range(6):
        t=tau*j/6
        u.leaf((0,0,15),(14*cos(t),14*sin(t),23+j%2*6),4.6,[mint,leaf,lime][j%3])
    if flowers:
        for i in (-1,1):
            u.rod((0,0,16),(i*5,0,33+i*3),.9,leaf,8)
            blossom(u,i*5,-1,33+i*3,6,cream if i==1 else pink)
    m.place(u,(x,y,z),scale=(s,s,s))

def wheel(m,x,y,z,r):
    disc(m,x,y,z,r,r*.37,navy,True)
    disc(m,x,y-1,z,r*.77,r*.4,cream,True)
    disc(m,x,y-2,z,r*.59,r*.44,teal,True)
    disc(m,x,y-4,z,r*.27,r*.5,honey,True)

def pillow(m,p,d,c,r=(0,0,0)):
    u=Shape('Cushion')
    bun(u,(0,0,0),d,c,.54)
    x,y,z=d
    path=[]
    for i in range(37):
        t=tau*i/36
        path.append((x*math.copysign(abs(cos(t))**.54,cos(t)),y*math.copysign(abs(sin(t))**.54,sin(t)),0))
    u.tube(path,.85,mix(cream,c,.23),7)
    m.place(u,p,r)

def faucet(m,x,y,z):
    m.tube([(x,y,z),(x,y,z+20),(x,y-1,z+25),(x,y-4,z+28),(x,y-15,z+28),
            (x,y-19,z+26),(x,y-20,z+20)],2.5,steel,14)
    disc(m,x,y,z+2,4.6,5,cream)
    disc(m,x,y-20,z+19,3.2,3,cream)
    for a in (-1,1):
        disc(m,x+11*a,y,z+4,3.8,8,steel)
        disc(m,x+11*a,y,z+8,3.2,1.6,sky if a==1 else coral)

def droplet(m,x,y,z,r,c=sky):
    m.ball((x,y,z),r,c,n=12,k=8)
    m.ball((x-r*.34,y-r*.82,z+r*.42),r*.22,milk,n=8,k=5)
