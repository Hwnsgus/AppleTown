"""Small lights and sculptural garden ornaments."""
from catalog_parts import *

def tulip_light():
    m=part('TulipLight')
    disc(m,0,0,4,28,8,teal)
    disc(m,0,0,9,24,3,gold)
    bun(m,(0,0,12),(21,21,7),mint,.66)
    for x,y,h,c in [(-26,0,91,melon),(24,6,104,honey),(0,-6,132,pink)]:
        m.tube([(0,0,11),(x*.2,y,49),(x*.78,y,h-28),(x,y,h-16),(x,y,h)],3.4,teal)
        m.ball((x,y,h+9),(13,13,17),cream)
        for j in range(5):
            a=tau*j/5
            m.ball((x+9*sin(a),y-9*cos(a),h+6),(9,6,16),c,(14,0,j*72),n=12,k=8)
        disc(m,x,y,h-8,7,6,gold)
    for i in range(6):
        t=tau*i/6+.2
        m.leaf((0,0,27),(38*cos(t),34*sin(t),58+10*(i%3)),10,mint if i%2 else leaf,.7)
    return m

def floor_light():
    m=part('FloorLight')
    disc(m,0,0,4,35,8,fir)
    disc(m,0,0,8,34,4,teal)
    disc(m,0,0,10,30,3,gold)
    m.ball((0,0,11),(25,25,12),'FFEA83')
    m.hoop((0,0,12),26,2,cream)
    for k in range(8):
        a=tau*k/8
        disc(m,31*cos(a),31*sin(a),10,1.7,1.7,pine,n=10)
    for a in (0,90): m.hoop((0,0,12),(25,11),1.3,gold,(90,0,a))
    return m

def star_lantern():
    m=part('StarLantern')
    disc(m,0,0,4,29,8,navy)
    disc(m,0,0,9,25,4,gold)
    disc(m,0,0,13,23,6,teal)
    m.rings([(14,23,23),(23,25,25),(58,25,25),(70,21,21)],['FFAB31',honey,'FFF39A',cream],24)
    for j in range(6):
        a=j*tau/6
        x,y=26*sin(a),-26*cos(a)
        m.rod((x,y,12),(x,y,72),2.1,fir)
    for z in (19,64): m.hoop((0,0,z),25,2,gold)
    for j in range(5):
        a=tau*j/5
        m.pill((0,-27,42),(15*sin(a),-27,42+15*cos(a)),4.8,cream,ry=2,n=10)
    m.rings([(67,28,28),(71,30,30),(74,29,29),(86,11,11),(90,8,8)],teal)
    disc(m,0,0,91,8,6,gold)
    m.hoop((0,0,99),9,2.5,navy,(90,0,0))
    return m

def rocket():
    m=part('Rocket')
    disc(m,0,0,4,39,8,navy)
    for i in range(3):
        a=tau*(i+.25)/3
        m.rings([(8,7,6,33,0),(15,9,7,33,0),(37,12,7,27,0),(59,6,4,22,0),(62,3,3,21,0)],
                 [gold,melon,coral,coral,berry],14,r=(0,0,math.degrees(a)))
    disc(m,0,0,17,19,21,teal)
    disc(m,0,0,21,21,6,honey)
    m.rings([(23,16,16),(33,23,23),(53,27,27),(78,27,27),(100,23,23),(106,20,20)],milk,28)
    m.hoop((0,0,42),25.5,3,teal)
    m.hoop((0,0,98),23.5,3,teal)
    m.rings([(101,23,23),(112,20,20),(124,14,14),(135,6,6),(140,1,1)],coral,28)
    m.ball((0,0,141),4,honey)
    disc(m,0,-26,74,18,6,gold,True)
    disc(m,0,-29,74,14,5,navy,True)
    m.hoop((0,-31,74),13,1.2,sky,(90,0,0))
    for x,z in [(-6,79),(4,72),(7,81),(-4,67)]:
        m.ball((x,-32,z),1.6,cream,n=8,k=6)
    glint(m,-6,-33,74,7)
    return m

def fountain():
    m=part('Fountain')
    disc(m,0,0,6,85,12,steel)
    disc(m,0,0,14,80,10,sea)
    disc(m,0,0,20,82,11,cream)
    disc(m,0,0,25,76,4,teal)
    disc(m,0,0,27,72,3,sky)
    m.hoop((0,0,27),79,5.5,pine,n=48)
    for k in range(12):
        a=k*tau/12
        disc(m,79*cos(a),79*sin(a),31,3.8,5,coral,n=12)
    m.rings([(26,23,23),(35,26,26),(39,25,25),(52,12,12),(66,11,11),(76,26,26)],milk,24)
    m.hoop((0,0,43),19,3,gold)
    for j in range(8):
        a=tau*j/8
        m.ball((23*sin(a),-23*cos(a),74),(14,20,6),pink if j%2==0 else peach,(23,0,j*45),n=14)
        if j%2: continue
        f=lambda radius,h:(radius*sin(a),-radius*cos(a),h)
        m.tube([f(18,84),f(28,89),f(38,88),f(45,80),f(49,66),f(51,52),f(51,33)],
               [5,4,4,4,3,2,2],aqua)
        droplet(m,*f(51,32),6,aqua)
        m.hoop(f(51,29),12,1.4,cream)
    disc(m,0,0,82,22,6,aqua)
    m.tube([(0,0,83),(0,0,93),(0,0,106)],[7,4,6],sky)
    droplet(m,0,0,111,8,aqua)
    for k in range(4):
        a=tau*(k+.5)/4
        disc(m,53*cos(a),53*sin(a),30,13,3,mint,n=15)
        blossom(m,53*cos(a),53*sin(a),33,9,pink,False)
    return m

def birdhouse():
    m=part('Birdhouse')
    disc(m,0,0,6,26,12,oak)
    disc(m,0,0,13,22,6,pine)
    m.rod((0,0,15),(0,0,89),8,maple)
    for a in (-1,1):
        m.rod((0,0,57),(22*a,0,81),3.7,oak)
        m.leaf((5*a,0,31),(27*a,2,48),7,lime,normal=(0,-1,0))
    box(m,(0,0,82),(66,58,7),pine,2)
    for j in range(-2,3):
        h=58-abs(j)*7
        box(m,(j*10,4,85+h/2),(10,39,h),aqua if j%2 else mint,1)
    disc(m,0,-17,112,12,5,pine,True)
    disc(m,0,-20,112,9,2.5,walnut,True)
    m.rod((0,-16,94),(0,-35,94),3.2,oak)
    for a in (-1,1):
        box(m,(a*17,2,136),(44,55,9),berry,2,(0,a*32,0))
        for j in range(-2,3):
            box(m,(a*18,2+j*11,140),(43,10.8,6),coral,2,(0,a*32,0))
    m.rod((0,-27,151),(0,30,151),4.5,melon)
    blossom(m,0,-20,134,6)
    return m

def citrus():
    m=part('Citrus')
    m.rings([(0,20,20),(5,22,22),(35,29,29),(42,28,28)],coral)
    m.hoop((0,0,35),28,3.7,cream)
    m.hoop((0,0,13),24,2,melon)
    disc(m,0,0,42,26,3,wood)
    m.tube([(0,0,42),(4,0,63),(-2,1,86),(0,0,113)],[6,5,4,2],oak)
    for j in range(9):
        a=tau*j/9
        z=80+5*(j%4)+j*2
        x,y=28*sin(a),-28*cos(a)
        m.rod((0,0,z-17),(x,y,z),2.6,oak)
        m.ball((x*.86,y*.86,z+7),(19,19,20),[leaf,'76BC50',lime][j%3],n=14,k=8)
        m.leaf((x,y,z),(x*.86+12,y-9,z+20),7,leaf,.35)
        droplet(m,x*1.32,y*1.32,z-1,7.5,honey)
        if j%2==1: blossom(m,x*1.38,y*1.27,z+10,4)
    m.ball((0,0,119),(26,27,23),'93C84F')
    droplet(m,0,-23,126,8,honey)
    blossom(m,-8,-23,130,4)
    return m
