"""Musical instruments and props for a painting, stargazing or beach corner."""
from catalog_parts import *

def keyboard():
    m=part('Keyboard')
    for a in (-1,1):
        box(m,(a*49,0,4),(13,58,8),navy,3)
        m.rod((a*49,0,6),(-a*47,0,78),4.7,fir)
    disc(m,0,-5,42,8,7,honey,True)
    box(m,(0,0,80),(152,55,14),berry,4)
    box(m,(0,1,86),(145,51,8),navy,2.3)
    for i in range(21):
        x=(i-10)*5.6
        box(m,(x,-12,91),(5.35,25,4),cream,.8)
        if (i%7) in (0,1,3,4,5):
            box(m,(x+2.8,-6,94),(3,14,4.7),ink,.6)
    for a in (-1,1):
        box(m,(a*65,0,90),(10,43,3),wood)
        for j in range(8): box(m,(a*65,j*4.7-17,92),(8,2,1),ink,.45)
    box(m,(0,13,91),(118,22,6),coral,2)
    box(m,(0,13,94),(34,11,2),teal)
    for a in (-1,1):
        for j in range(6): disc(m,(24+6*j)*a,13,95,2.1,4,[honey,aqua,cream][j%3],n=10)
    return m

def gramophone():
    m=part('Gramophone')
    legs(m,26,22,12,5,wood)
    box(m,(0,0,25),(73,62,33),wood,4)
    box(m,(0,0,27),(75,64,22),oak,2)
    box(m,(0,0,44),(78,67,7),maple,2)
    box(m,(0,-32,27),(34,2,13),gold,.9)
    for a in (-1,1): disc(m,25*a,-33,27,4,5,honey,True)
    disc(m,-5,-3,50,24,4,ink)
    for r in (14,17,20): m.hoop((-5,-3,52),r,.51,navy)
    disc(m,-5,-3,52.5,8,2,coral)
    m.rod((-5,-3,53),(-5,-3,56),1.2,steel)
    m.tube([(26,19,49),(26,18,62),(23,16,63),(8,-6,58)],1.8,gold)
    m.tube([(21,21,46),(22,26,67),(18,29,81),(8,25,90),(-3,16,94)],[5,6,7,8,9],gold)
    # An open double-walled fluted horn.
    s=Shape('Horn')
    rows=[(0,9,9),(12,11,11),(22,17,17),(32,29,29),(35,33,33),
          (36,33.5,33.5),(37,32,32),(33,27,27),(24,16,16),(13,9,9),(1,7,7)]
    s.rings(rows,[gold,honey,honey,pine,honey,cream,honey,'F6BD56',gold,oak,walnut],48,
            detail=lambda v,a,j:(v.x*(1+.053*cos(a*8)),v.y*(1+.053*cos(a*8)),v.z))
    m.place(s,(-3,16,94),(54,-14,0))
    return m

def telescope():
    m=part('Telescope')
    for i in range(3):
        t=tau*i/3+.15
        x,y=39*sin(t),-39*cos(t)
        disc(m,x,y,3,5.3,6,navy)
        m.rod((x,y,4),(0,0,83),3.9,maple)
        m.rod((x*.6,y*.6,34),(0,0,41),2.1,gold)
    disc(m,0,0,82,13,10,teal)
    m.rod((0,0,83),(0,0,106),6,navy)
    t=Shape('Scope')
    t.rings([(-43,6,6),(-28,6,6),(-26,12,12),(26,15,15),(35,17,17)],navy)
    for z,r in ((-39,7),(-23,13),(0,15),(29,17)):
        disc(t,0,0,z,r,5,honey)
    disc(t,0,0,36,15,4,teal)
    t.ball((0,0,38),(13,13,4),sky)
    t.rod((-16,0,-12),(-16,0,9),4,gold)
    t.rod((-10,0,0),(-16,0,0),2.5,gold)
    m.place(t,(0,0,108),(0,58,-30))
    return m

def easel():
    m=part('Easel')
    for a in (-1,1):
        box(m,(32*a,-8,3),(9,11,6),oak)
        m.rod((32*a,-8,3),(a*4,-6,147),3.7,maple)
    m.rod((0,34,3),(0,-3,136),3.6,oak)
    box(m,(0,34,3),(9,10,6),wood)
    box(m,(0,-13,87),(75,6,86),cream,2)
    box(m,(0,-16,86),(65,2,73),sky,.6)
    disc(m,13,-17,106,10,2,honey,True)
    for x,z in [(-19,108),(0,114)]: m.ball((x,-18,z),(10,1.6,3.6),milk)
    for x,z,c in [(-10,72,teal),(14,64,leaf),(-15,61,lime)]:
        m.ball((x,-19-(74-z)*.2,z),(19,1.5,12),c)
    box(m,(0,-24,55),(64,1,12),mint,.5)
    box(m,(0,-24,44),(86,24,7),pine,2)
    for j,c in enumerate([coral,honey,mint,plum]):
        disc(m,-25+j*16,-31,49,5,3,c)
    box(m,(0,-14,129),(24,12,7),oak)
    knob(m,0,-21,129,2)
    return m

def surfboard():
    m=part('Surfboard')
    box(m,(0,0,6),(61,45,12),oak,4)
    for x in (-21,21):
        box(m,(x,6,35),(7,7,50),pine)
        box(m,(x,-6,15),(7,12,11),maple)
    # Compound curved nose and tail with narrow inlaid stripes.
    profile=[(10,13,3),(16,19,4),(46,24,5),(98,26,5),(125,24,4),(146,18,4),(165,7,3),(169,1,2)]
    m.rings(profile,[coral,melon,coral,sky,mint,aqua,cream,cream],28)
    for a in (-1,1): m.rod((5*a,-4,14),(5*a,-4,163),1.7,cream)
    disc(m,0,-5,115,17,2,honey,True)
    for j in range(3):
        m.tube([(x,-7,95+sin(x*.16+j*.4)*4-j*7) for x in range(-22,23,2)],2.4,(milk,teal,sea)[j])
    blossom(m,0,-6,42,10,cream)
    return m

def barbell():
    m=part('Barbell')
    for a in (-1,1):
        box(m,(51*a,7,6),(16,63,12),navy,3)
        box(m,(51*a,20,55),(9,10,99),teal,2.5)
        box(m,(51*a,14,96),(11,22,10),honey)
    m.rod((-85,12,105),(85,12,105),4,steel)
    for a in (-1,1):
        for i in range(2):
            x=a*(63+i*11)
            m.rod((x-5,12,105),(x+5,12,105),22-5*i,[navy,coral][i],n=24)
        m.rod((a*20,12,105),(a*38,12,105),4.5,navy)
    legs(m,33,10,39,4,navy)
    box(m,(0,0,38),(89,32,6),teal,2)
    pillow(m,(0,-2,46),(48,19,8),coral)
    return m
