"""Cherry and mint enamel appliances, teaware, bread displays and wheeled carts."""
from catalog_parts import *

def oven():
    m=part('Oven')
    legs(m,30,26,12,6,navy)
    bun(m,(0,0,49),(39,34,41),coral,.29)
    box(m,(0,0,90),(81,72,7),cream,3)
    for x in (-19,19):
        for y in (-18,18):
            disc(m,x,y,94,13,2,steel)
            m.hoop((x,y,96),10,2,navy)
            disc(m,x,y,96,6,3,navy)
    box(m,(0,-34,45),(70,6,54),berry,3)
    box(m,(0,-38,41),(59,5,34),navy,2)
    box(m,(0,-41,41),(52,2,28),walnut,.9)
    for x in (-15,0,15):
        m.ball((x,-42,38),(7.8,2.5,6),maple)
        m.pill((x-2,-44,40),(x+2,-44,43),1,pine)
    for x in (-22,22): m.rod((x,-37,64),(x,-44,64),2,navy)
    m.rod((-26,-44,64),(26,-44,64),2.5,cream)
    for x in (-24,-8,8,24):
        disc(m,x,-36,81,5.2,7,cream,True)
        box(m,(x,-40,83),(1.3,1.5,4),wood,.4)
    m.rod((-24,-34,16),(24,-34,16),1.7,honey)
    return m

def fridge():
    m=part('Fridge')
    legs(m,29,26,11,5,fir)
    bun(m,(0,2,85),(38,33,78),teal,.28)
    for z,h in ((57,48),(137,29)):
        bun(m,(0,-30,z),(38,10,h),mint,.29)
        for j in (-1,1):
            m.rod((-26,-38,z+10*j),(-26,-44,z+10*j),2,steel)
        m.rod((-26,-44,z-13),(-26,-44,z+13),3.2,cream)
    box(m,(16,-40,141),(21,2,6),teal,1)
    for x in (11,16,21): disc(m,x,-41,141,1.4,2,honey,True,n=8)
    box(m,(9,-40.4,72),(25,1,29),cream,.3,(0,-9,0))
    for i in range(3):
        box(m,(8+i,-41.2,65+i*5),(10+i*2,.6,1.5),oak,.2,(0,-9,0))
    blossom(m,8,-42,85,6,coral)
    blossom(m,22,-40,47,8,pink)
    return m

def cart_base(m,c):
    for x in (-59,59):
        for y in (-31,31):
            wheel(m,x,y,17,17)
            box(m,(x,y,30),(8,6,22),wood)
    box(m,(0,0,37),(151,68,8),oak,3)
    box(m,(0,0,58),(145,64,42),c,4)
    box(m,(0,0,79),(157,73,7),pine,2.7)
    for x in (-60,-50,-40,40,50,60): box(m,(x,-32,58),(2,1.5,32),tint(c,.74),.4)
    m.tube([(72,-20,71),(87,-20,85),(87,20,85),(72,20,71)],3,wood)

def coffee_cart():
    m=part('CoffeeCart')
    cart_base(m,teal)
    disc(m,0,-34,57,18,4,cream,True)
    m.ball((0,-37,57),(8,2,13),wood,(0,32,0))
    m.tube([(-6,-39,48),(0,-39,54),(-1,-39,60),(5,-39,67)],1.2,pine)
    # Brass group heads and portafilters.
    box(m,(-23,5,103),(75,32,39),coral,4)
    box(m,(-23,-14,103),(63,9,32),navy)
    box(m,(-23,-1,126),(80,48,19),coral,4)
    box(m,(-23,-9,86),(78,45,6),steel,2)
    for x in (-40,-7):
        disc(m,x,-25,127,7.3,4,cream,True)
        m.rod((x,-28,127),(x+3,-28,131),.9,navy)
        disc(m,x,-22,114,6,8,steel)
        m.rod((x,-22,114),(x+12,-34,114),2.1,walnut)
        cup(m,x,-22,89,.86,milk)
    for x in (-46,-23,0): cup(m,x,0,136,.93,aqua)
    for x,y,h in [(34,0,24),(54,6,30)]:
        disc(m,x,y,83+h/2,10,h,wood)
        disc(m,x,y,84+h,11,4,honey)
        box(m,(x,y-10,84+h/2),(12,1,11),cream)
    return m

def loaf(m,p,c,turn=0):
    f=Shape('Boule')
    bun(f,(0,0,6),(17,12,9),c,.7)
    for x in (-7,0,7):
        f.pill((x-2,-7,13),(x+2,6,14),1.6,pine,n=8,k=6)
    m.place(f,p,(0,0,turn))

def bakery_case():
    m=part('BakeryCase')
    legs(m,67,26,20,6,wood)
    box(m,(0,0,36),(161,70,43),oak,4)
    for x in (-38,38): drawer(m,x,-35,36,72,29,maple,True)
    box(m,(0,0,58),(168,75,7),pine,2)
    box(m,(0,33,96),(155,6,76),walnut)
    for x in (-77,77):
        box(m,(x,0,94),(7,67,81),oak)
        box(m,(x,-34,94),(8,7,81),pine)
    for i,z in enumerate([62,97]):
        box(m,(0,0,z),(154,74,5),maple)
        for j in range(4):
            x=j*36-54
            if i==1:
                loaf(m,(x,8,z+6),oak,64)
                loaf(m,(x,-15,z+6),maple,26)
            else:
                for y in (-14,12):
                    m.hoop((x,y,z+9),9,5,oak,k=10)
                    m.hoop((x,y,z+11),9,4.6,(pink,cream,honey,wood)[j],k=10)
            box(m,(x,-38,z+4),(16,2,10),milk,.6)
            box(m,(x,-39,z+4),(8,1,2),wood,.2)
    box(m,(0,0,135),(171,77,10),oak,3)
    for i in range(11):
        x=(i-5)*15.5
        bun(m,(x,-34,132),(7.85,6,10),coral if i%2 else cream,.55)
    return m

def tea_shelf():
    m=part('TeaShelf')
    legs(m,31,20,15,4,teal)
    box(m,(0,0,32),(77,48,42),teal,3)
    drawer(m,0,-24,32,67,31,mint,True)
    box(m,(0,20,86),(74,7,89),pine)
    for a in (-1,1): box(m,(35*a,0,88),(5,41,78),maple)
    for z in (55,90,128): box(m,(0,0,z),(79,50,6),maple,2)
    for x in (-22,0,22): cup(m,x,-7,93,.94,[pink,aqua,coral][(x//22)+1])
    for j in range(3):
        disc(m,21,0,62+6*j,9,7,cream)
        m.hoop((21,0,65+6*j),9,.8,teal)
    m.ball((-11,0,70),(14,13,13),aqua)
    m.hoop((-24,0,70),8,2.8,teal,(90,0,0))
    m.tube([(-3,0,67),(5,0,71),(10,0,80)],[6,4,3],teal)
    disc(m,-11,0,82,8,3,teal)
    m.ball((-11,0,85),3,coral)
    blossom(m,-11,-13,70,6)
    for j,x in enumerate((-22,0,22)):
        disc(m,x,0,142,9,22,[coral,mint,berry][j])
        disc(m,x,0,154,10,4,honey)
        blossom(m,x,-9,142,4)
    return m

def gelato():
    m=part('Gelato')
    cart_base(m,pink)
    for x in (-67,67): m.rod((x,10,82),(x,10,156),3.6,teal)
    for i in range(11):
        x=(i-5)*15.6
        c=(milk,coral)[i%2]
        box(m,(x,0,158),(15.8,79,10),c,2.2,(8,0,0))
        bun(m,(x,-38,148),(7.9,6,12),c,.6)
    for i,c in enumerate([pink,mint,honey,wood,cream]):
        x=(i-2)*24
        box(m,(x,-4,86),(24,49,6),steel)
        bun(m,(x,-4,90),(10,22,6),c,.54)
        for j in range(3): m.ball((x,-20+j*15,95),7,c,n=10,k=7)
    m.rings([(39,2,2),(63,12,6)],maple,p=(0,-35,0))
    for x in (-6,6): m.ball((x,-35,65),8,cream if x<0 else coral)
    m.ball((0,-35,73),7,aqua)
    return m
