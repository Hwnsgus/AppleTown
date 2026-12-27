"""The coast, the midnight garden set and the letter writer's workshop."""
from catalog_parts import *

def deckchair():
    m=part('Deckchair')
    for a in (-1,1):
        x=34*a
        for b in (-1,1):
            box(m,(x,50*b,3),(9,42,6),maple,2)
            m.rod((x,65*b,4),(x,-16*b,36),3.6,oak)
            m.ball((x+2*a,0,30),3.8,honey)
        m.tube([(x,-85,29),(x,-80,34),(x,22,34),(x,27,37),(x,72,90)],3.5,maple,12)
        m.tube([(x,-38,34),(x,-35,49),(x,-29,53),(x,32,53),(x,40,46)],3,oak,12)
        box(m,(x,0,54),(9,71,4),pine,2)
    for y,z in ((-84,30),(24,34),(72,90)):
        m.rod((-34,y,z),(34,y,z),3,oak)
    for j in range(9):
        c=(teal,cream,sky,cream)[j%4]
        x=(j-4)*7.35
        box(m,(x,-29,35),(7.5,108,4),c,.6)
        box(m,(x,48,62.6),(7.5,74,4),c,.55,(50,0,0))
    pillow(m,(0,50,78),(24,10,5.2),melon,(50,0,0))
    return m

def shell_seat():
    m=part('ShellSeat')
    disc(m,0,0,4,33,8,wood)
    disc(m,0,0,8,35,4,honey)
    bun(m,(0,0,24),(41,36,17),berry,.62)
    for j in range(-3,4):
        a=radians(18*j)
        y=26-abs(j)**2*3.2
        m.pill((6*j,16,25),(39*sin(a),y,42+41*cos(a)),11,[coral,pink,melon,pink][abs(j)],ry=10)
        m.ball((39*sin(a),y,42+41*cos(a)),(10.8,9.7,9),peach)
    for a in (-1,1):
        bun(m,(36*a,-6,43),(9.5,30,16),pink,.66)
        m.ball((a*36,-30,46),7,cream)
    pillow(m,(0,-7,39),(33,31,9),peach)
    m.ball((0,9,62),(16,14,16),milk)
    return m

def moon_bed():
    m=part('MoonBed')
    legs(m,76,82,22,7,wood,2,6)
    box(m,(0,0,24),(179,191,23),navy,6)
    box(m,(0,0,31),(180,191,4),gold,1.6)
    bun(m,(0,87,61),(90,9,47),plum,.45)
    for j in range(-3,4):
        h=87-abs(j)*12
        bun(m,(j*24,84,34+h*.5),(13,11,h*.5),[sea,'597DBD','658ECB','7CA5D9'][abs(j)],.42)
        m.ball((j*24,76,27+h),3,honey)
    # Turned crescent on the headboard.
    path=[(20*cos(t),68,115+20*sin(t)) for t in [1+4.4*k/16 for k in range(17)]]
    m.tube(path,[1.+7*sin(pi*k/16)**.85 for k in range(17)],honey,14)
    for x in (-30,11,33):
        m.ball((x,70,109+x%13),3.2,cream,n=10)
    bun(m,(0,-4,46),(85,88,16),milk,.36)
    for a in (-1,1): pillow(m,(41*a,51,67),(37,20,10),lilac,(12,0,0))
    bun(m,(0,-32,55),(90,64,17),'375587',.32)
    bun(m,(0,23,62),(91,12,11),sky,.42)
    for x in range(-3,4):
        for y in range(-1,2):
            d=3+((x*7+y*5)%3)
            pos=(x*21+6*(y%2),-36+y*30,72)
            m.ball(pos,(d,1.7,.9),honey,n=8,k=6,power=1.5)
            m.ball(pos,(1.8,d*1.5,1),cream,n=8,k=6,power=1.55)
    return m

def picnic():
    m=part('Picnic')
    for a in (-1,1):
        for b in (-1,1):
            box(m,(a*61,b*34,3),(16,15,6),wood)
            box(m,(a*61,0,36),(12,10,92),oak,1.3,(44*b,0,0))
        m.rod((a*61,-40,65),(a*61,40,65),5,maple)
        m.rod((a*61-7,0,36),(a*61+7,0,36),4,honey)
    box(m,(0,0,28),(132,9,8),wood)
    for i in range(-2,3): box(m,(0,i*18,73),(180,17.6,9),maple if i%2 else pine,1.5)
    for i in range(6):
        for j in range(8):
            c=(coral,'FFAE93',cream)[i%2+j%2]
            box(m,(-61+i*11,-39.55+11.3*j,78.2),(11.02,11.32,1.5),c,.13)
        for a in (-1,1): box(m,(-61+i*11,45.6*a,69),(11,1.8,20),(coral,peach)[i%2],.5)
    disc(m,-29,1,81,22,5,cream)
    for x,y in ((-37,-7),(-20,-5),(-30,9)):
        m.ball((x,y,91),(9,9,9),coral if x==-37 else berry)
        m.rod((x,y,98),(x+1,y,103),1,wood)
        m.leaf((x,y,101),(x+7,y-3,105),3,lime)
    cup(m,20,-9,77.5,1.3,teal)
    cup(m,52,9,77.5,1.3,teal)
    return m

def nightstand():
    m=part('Nightstand')
    legs(m,24,20,21,4,oak,4)
    box(m,(0,0,18),(61,50,6),maple)
    for x in (-28,28): box(m,(x,0,33),(5,48,29),oak)
    box(m,(0,23,32),(54,5,28),wood)
    box(m,(0,0,52),(61,50,19),wood)
    drawer(m,0,-25,52,58,16,aqua)
    box(m,(0,0,64),(68,56,7),maple,2.8)
    book(m,(0,-3,25),(37,30,7),teal,(0,0,-5))
    book(m,(3,-3,32),(39,31,6),coral,(0,0,4))
    book(m,(8,-6,71),(27,22,5),berry,(0,0,10))
    box(m,(7,-18,72),(4,10,1),honey)
    pot(m,-17,8,67.5,.86,teal)
    return m

def dresser():
    m=part('Dresser')
    legs(m,30,23,17,5.2,wood,2,4)
    box(m,(0,0,51),(80,59,78),oak,4)
    box(m,(0,-30,51),(74,3,73),walnut)
    for i,c in enumerate([teal,mint,honey,melon]):
        drawer(m,0,-32,24+i*18,72,16.9,c,True)
    box(m,(0,0,92),(85,64,8),pine,3)
    for i,c in enumerate((mint,sky,lilac,pink)): bun(m,(13,3,99+i*6),(21,17,3.8),c,.43)
    return m

def wardrobe():
    m=part('Wardrobe')
    legs(m,59,28,16,6,wood)
    box(m,(0,0,87),(142,71,149),oak,5)
    box(m,(0,0,18),(148,76,12),maple,4)
    box(m,(0,0,158),(152,79,11),maple,4)
    for a in (-1,1):
        box(m,(a*34,-36,89),(66,6,126),maple,3)
        box(m,(a*34,-40,91),(52,3,108),pine,1.4)
        knob(m,12*a,-43,86,4)
        m.ball((a*34,-43,119),(8,2,10),oak)
        bun(m,(a*34,-44,126),(10,2.5,4.8),wood,.6)
        m.leaf((a*34,-44,129),(a*43,-45,136),3,lime,normal=(0,-1,0))
    bun(m,(0,0,163),(71,35,14),oak,.44)
    blossom(m,0,-37,162,11,cream)
    return m

def cubby():
    m=part('Cubby')
    legs(m,60,23,18,5,teal,2)
    box(m,(0,0,61),(151,60,95),teal,4)
    box(m,(0,-30,61),(144,3,86),walnut)
    for x in (-72,-36,0,36,72): box(m,(x,-15,62),(3,36,88),mint)
    for z in (18,47,76,105): box(m,(0,0,z),(149,67,3.6),pine)
    for i in range(4):
        x=i*36-54
        for j in range(3):
            z=j*29+31.5
            if (j+2*i)%3!=1:
                c=(aqua,melon,cream,mint)[(i+j)%4]
                box(m,(x,-12,z),(31,39,22),c,1.7)
                box(m,(x,-32,z+3),(15,1.8,7),gold,.7)
                box(m,(x,-33,z+3),(12,.6,5.1),milk,.2)
                box(m,(x,-34,z-5),(8,2,2),wood,.4)
            else:
                for k in range(3): book(m,(x,-17,z-9+k*6),(26,30,3),[cream,sky,coral][k],(0,0,(i+k)%3*6-5))
    box(m,(0,0,111),(158,68,7),maple,3)
    box(m,(-36,-4,128),(46,37,27),pine,2)
    box(m,(-36,-4,128),(8,38,28),berry,.8)
    box(m,(-36,-4,128),(47,38,5),berry,.6)
    pot(m,45,-2,114.5,1.2)
    return m

def sewing():
    m=part('Sewing')
    legs(m,66,29,70,4.4,teal)
    box(m,(0,16,20),(137,6,6),teal)
    box(m,(0,0,72),(154,76,9),maple,3)
    for j in range(2):
        drawer(m,48,-30,42+18*j,42,17,oak)
        box(m,(48,0,42+18*j),(43,57,18),wood)
    box(m,(-12,0,81),(78,36,9),fir,3)
    box(m,(-34,-15,87),(31,46,2),coral,.8)
    box(m,(-34,-39,66),(31,2,43),coral,.8)
    for i in range(3): blossom(m,-43+i*9,-40,56+(i%2)*10,3)
    bun(m,(12,0,100),(13,14,21),teal,.42)
    bun(m,(-9,0,118),(39,13,12),teal,.44)
    bun(m,(-40,0,107),(8,12,14),mint,.45)
    m.rod((-40,0,87),(-40,0,99),1.2,steel)
    m.rod((23,0,116),(31,0,116),11,navy)
    blossom(m,10,-14,116,9)
    for x,y,z,c in [(0,0,130,coral),(51,11,77,sky),(59,-11,77,berry),(-62,10,77,mint)]:
        disc(m,x,y,z+8,5,16,c)
        for a in (1,15): disc(m,x,y,z+a,6.5,2,pine)
    return m
