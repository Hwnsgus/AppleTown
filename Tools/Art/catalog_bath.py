"""Fresh laundry, ceramic motifs and warm oak frames."""
from catalog_parts import *

def washstand():
    m=part('Washstand')
    legs(m,29,25,16,4,oak,2)
    box(m,(0,0,43),(74,58,61),teal,4)
    for x in (-17,17):
        box(m,(x,-29,43),(33,5,52),mint,1.5)
        knob(m,x/2,-32,57,2.6)
    box(m,(0,0,77),(83,66,10),cream,3)
    m.rings([(82,27,18),(88,32,21),(93,33,22),(95,32,21)],milk,24,(0,-6,0))
    disc(m,0,-6,95,7,1,steel)
    m.hoop((0,-6,95),(28,19),2.6,cream)
    faucet(m,0,17,83)
    box(m,(0,29,117),(72,7,97),maple,3)
    bun(m,(0,24,131),(30,3,30),sky,.52)
    glint(m,-9,20,137,17)
    disc(m,32,7,89,6,14,coral)
    for a in (-1,1):
        m.rod((32,7,96),(32+4*a,6,109),1.4,aqua if a<0 else honey)
        box(m,(32+4*a,6,110),(3,4,5),cream,.6)
    return m

def bathtub():
    m=part('Bathtub')
    legs(m,57,25,19,7,gold,3,5)
    m.rings([(14,64,33),(17,72,37),(47,83,43),(59,84,43),(64,83,42)],
            [teal,mint,mint,aqua,cream],40,power=.66)
    m.rings([(61,85,44),(67,86,45),(71,84,43)],milk,40,power=.66)
    m.rings([(70,78,38),(71.6,78,38)],sky,40,power=.66)
    for i in range(16):
        t=2*pi*i/16
        m.ball((59*cos(t),28*sin(t),72),(13,9,6+3*(i%3)),milk if i%3 else 'DDF5FD',n=12,k=6)
    faucet(m,-64,10,71)
    for x,y,z,r in [(-15,0,76,9),(-29,9,84,7),(-31,-11,80,6),(48,2,81,5)]:
        droplet(m,x,y,z,r,aqua)
    m.ball((12,-8,80),(15,10,9),honey)
    m.ball((20,-13,90),9.5,'FFD543')
    for x in (16,24): m.ball((x,-21,92),1.5,ink,n=8,k=6)
    m.ball((20,-23,87),(5,4,2),coral)
    m.ball((7,-16,81),(7,4,5),pine)
    return m

def washer():
    m=part('Washer')
    legs(m,31,29,11,5,navy)
    bun(m,(0,0,53),(40,35,48),cream,.24)
    box(m,(0,-35,87),(75,6,17),aqua,2)
    for x in (-26,-13): disc(m,x,-39,87,4.8,5,milk,True)
    box(m,(16,-39,87),(29,2,11),fir,.8)
    for x in (9,16,23): disc(m,x,-41,87,1.8,1.3,sky,True,10)
    disc(m,0,-35,44,30,8,teal,True)
    disc(m,0,-39,44,26,6,steel,True)
    disc(m,0,-41,44,22,5,sea,True)
    for x,z,r in [(-9,37,7),(4,35,6),(9,43,3),(3,51,4),(11,55,2)]:
        droplet(m,x,-43,z,r*.78,'A4E8EE')
    glint(m,-6,-44,54,10)
    for i,c in enumerate([pink,sky,melon]):
        bun(m,(12,0,105+i*7),(20,19,4.1),c,.44)
    bun(m,(-20,5,112),(8,8,12),aqua,.5)
    disc(m,-20,5,126,5,7,honey)
    blossom(m,-20,-3,111,5)
    return m

def laundry():
    m=part('Laundry')
    for a in (-1,1):
        x=74*a
        box(m,(x,0,5),(16,62,10),wood,3)
        m.rod((x,0,9),(x,0,140),5.5,maple)
        m.ball((x,0,143),7.5,honey)
        for b in (-1,1): m.rod((x,27*b,10),(x,0,38),3.6,oak)
    m.tube([(-74,0,132),(0,0,125),(74,0,132)],1.9,walnut)
    for x,c,h in [(-46,sky,61),(0,coral,73)]:
        z=125+abs(x)*.09
        bun(m,(x,0,z-h/2),(19,2.6,h*.51),c,.32)
        for i in (0,6): box(m,(x,-2.7,z-h+9+i),(36,1.3,3),cream,.4)
        blossom(m,x,-3,z-h*.42,10,milk)
        for a in (-1,1): box(m,(x+13*a,0,z+1),(4,6,12),pine,1)
    for x,c in ((37,mint),(57,honey)):
        bun(m,(x,0,113),(6,3,17),c,.54)
        bun(m,(x-4,0,96),(10,3,6),c,.6)
        box(m,(x,-1,125),(13,6,6),cream)
        box(m,(x,0,130),(4,6,12),oak)
    return m

def mirror():
    m=part('Mirror')
    for a in (-1,1):
        box(m,(a*34,0,4),(12,58,8),oak,3)
        m.rod((a*34,0,7),(a*34,0,116),4.4,maple)
        m.ball((a*34,0,118),5,honey)
        m.rod((a*30,0,100),(a*42,0,100),4,wood)
    m.rod((-34,0,19),(34,0,19),3.7,oak)
    m.ball((0,0,99),(33,5,72),pine,n=28,k=20)
    m.hoop((0,0,99),(31,70),3,oak,(90,0,0),44)
    m.ball((0,-3,99),(28,4.3,66),'92D9E8',n=28,k=20)
    glint(m,-4,-7,117,27)
    glint(m,6,-7,78,12)
    blossom(m,0,-5,169,9,pink)
    return m

def hamper():
    m=part('Hamper')
    disc(m,0,0,3,28,6,wood)
    m.rings([(3,28,28),(58,35,35)],oak)
    for i in range(13):
        m.hoop((0,0,5+4.3*i),28+.56*i,2.7,pine if i%4 else maple,n=32)
    for j in range(16):
        a=tau*j/16
        m.rod((30*cos(a),30*sin(a),4),(37*cos(a),37*sin(a),56),1.6,maple)
    for a in (-1,1):
        m.hoop((a*34,0,57),12,3,oak,(90,0,90))
    m.hoop((0,0,59),33,5,cream,n=36)
    for i,c in enumerate([mint,cream,sky]):
        bun(m,(0,2,61+i*7),(25,21,5.6),c,.53,(0,0,i*8))
    bun(m,(4,-33,51),(12,7,18),pink,.46)
    for z in (40,45): box(m,(4,-40,z),(23,1,2),cream,.3)
    return m
