"""Small props used both in the world and in the bag. +Z is up and -Y faces the viewer."""
from meshkit import *

def apple():
    a=Shape('SM_Apple')
    rows=[(-13,1,1),(-14,5,5),(-12.5,9,9),(-9,12,12),(-4,14,14),(2,15.4,15.4),
          (7,15.6,15.6),(11,13.7,13.7),(13.6,10.6,10.6),(14.4,7,7),(13.3,4,4),(11.8,1.6,1.6)]
    def lobe(v,t,j):
        d = 1+.028*cos(5*t)
        return (v.x*d, v.y*d, v.z+.66*cos(5*t)*min(1.,abs(v.z)/12))
    a.rings(rows,['a42145','b02543','c0253a','dd263a','ee3640','f54037','ff513a','ff5d43',
                  'ff7549','ff8b47','e7482b','a83522'],24,detail=lobe)
    a.tube([(0,0,11),(0,0,15),(1,0,18),(3.4,.5,21.3)],[1.35,1.3,1.25,1.03],'643624',9)
    a.leaf((1,0,16),(-14,-1,20.5),4.9,'78b93e',.66,(0,-1,1),7)
    a.ball((-7,-13.7,8.1),(1.25,.44,2.95),'ffe2b6',(26,23,-28),n=10,k=7)
    a.ball((-9.9,-12,3.9),(.85,.3,.89),'ffe1a0',(8,0,-41),n=9,k=6)
    return a

def fish(kind):
    top,belly,dark,fin={'Minnow':('2c87ab','d5f8df','17597e','61cccb'),
                        'Carp':('e99d39','ffeac3','bc5a27','fa763e'),
                        'Koi':('f8efdb','ffefcd','de4b33','ff9a53')}[kind]
    f=Shape('SM_'+kind)
    fat=kind=='Carp'
    a=9.7 if fat else (7.9 if kind=='Koi' else 6.7)
    body=Shape('body')
    rows=[(-15,1,1),(-14,3.9,4),(-11,5.9,a*.8),(-6,6.6,a),(1,6.1,a*.95),(7,4.55,a*.7),(13,2.5,3),(15,2,2.4)]
    body.rings([(z,y,x) for z,x,y in rows],top,24)
    for i,v in enumerate(body.vertices):
        color=mix(belly,top,min(1,max(0,.68-v.x*.12)))
        if kind=='Koi' and ((v.z+9)**2+(v.x+4)**2<21 or (v.z-3)**2+(v.x+2)**2<23 or (v.z-10)**2+(v.x-3)**2<16):
            color=lin('f25637')
        body.colors[i]=color
    f.place(body,r=(0,90,0))
    for i in [-1,1]:
        f.ball((-10.4,i*5.5,1.9),(2.85,1.15,2.85),'fff4c5',n=14,k=7)
        f.ball((-10.6,i*6.45,2.15),(2.1,.81,2.16),'28203b',n=14,k=8)
        f.ball((-11.2,i*7.16,2.84),(.6,.24,.6),'ffffee',n=8,k=5)
        f.pill((14,0,0),(22,0,6*i),3.4,fin,1.65)
        f.pill((-3,i*6,-1),(3,i*7,-4),2.7,fin,1.3)
        f.tube([(-7.9,i*5.6,4),(-6.6,i*6.6,1),(-7.1,i*6.6,-1),(-8.3,i*5,-3.5)],.43,dark,7)
        for x in (1,5,9):
            f.ball((x,i*(6.55-.3*x),1.65),(1.,.58,1.05),'fffbce',n=8,k=5)
    f.pill((-6,0,a*.52),(5,0,a+2),2.35,fin,1.15)
    f.pill((-2,0,-a*.51),(6,0,-a-1),1.9,fin,1.1)
    return f

def rod(icon=False):
    r=Shape('SM_Rod')
    p=[(0,0,-29),(0,0,8),(0,0,50),(0,-2,89),(0,-7,115),(0,-12,135)]
    r.tube(p,[2.75,2.5,1.8,1.5,1.2,.85],['5c3d32','9a5841','dfa051','ffcc71','e7883c','fb6751'])
    r.rod((0,0,-28),(0,0,4),3.6,'24545b')
    for z in [-28,-24,3,6,44,86,117,132]:
        y=-max(0,(z-72)*.195)
        r.rod((0,y,z),(0,y,z+2),3.9 if z<=6 else (2.6 if z<90 else 1.85),'ffe597')
    r.rod((-6,-6,13),(6,-6,13),7.1,'1c585f',20)
    for i in [-1,1]:
        r.rod((6*i,-6,13),(7*i,-6,13),5.1,'ffc955',16)
        r.rod((7*i,-6,13),(8*i,-6,13),2.3,'d55a32',12)
    if not icon: return r
    r.tube([(0,-12,135),(0,-21,117),(0,-25,91),(0,-25,70)],.5,'efdbb0',6)
    r.ball((0,-25,66),5.9,'ff4a43')
    r.rod((0,-25,64),(0,-25,67),5.97,'fff1cc',16)
    return r

def bobber():
    b=Shape('SM_Bobber')
    b.rings([(-6,2,2),(-4,5,5),(0,7,7),(3,7,7),(6,6,6),(8,3,3)],
            ['ffeebf','fff7e1','fff7e1','ec3832','fb4a27','ff8151'],16)
    b.rod((0,0,7),(0,0,17),1.45,'ffda4e')
    b.ball((0,0,17),2.8,'ff5036')
    return b

def build(icons=False):
    result=[apple(),fish('Carp'),fish('Koi'),fish('Minnow'),rod(icons)]
    if icons: return result
    line=Shape('SM_Line')
    line.rod((0,0,-50),(0,0,50),.68,'fff3d2',7)
    ripple=Shape('SM_Ripple')
    ripple.hoop((0,0,0),34,1.44,'c8fff0',n=40,k=6)
    return result+[bobber(),line,ripple]
