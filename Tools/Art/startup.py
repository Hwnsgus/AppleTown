"""Bread for the player's bakery and the counter of the player's shop. +Z is up and -Y faces the customers."""
from meshkit import *
from market import daisy,ivory,honey,oak,walnut,gold,spruce,mint,coral

crust='c9803c'
crumb='f2c884'
cream='fff6dd'

def loaf():
    b=Shape('SM_BreadLoaf')
    b.box((0,0,8),(38,18,16),'d9934a',bevel=3)
    for i in (-1,0,1): b.ball((i*11.6,0,17),(7.6,9.6,7),('c9803c','d38b45')[i%2],n=20,k=11)
    b.box((-23,-3,9.5),(3.4,17,17),crumb,(0,-14,0),1.6)
    b.box((-23.6,-3,9.6),(3,14,14),'ffe9bd',(0,-14,0),1.4)
    return b

def pie():
    b=Shape('SM_BreadPie')
    b.rings([(0,15,15),(2,17,17),(8,20,20),(9.6,20.6,20.6)],['b9732f',crust,'dc9a50','e8ab60'],32)
    b.rings([(8.6,17.4,17.4),(10.6,16.6,16.6)],['c8452f','e4633a'],30)
    for i in range(-2,3):
        w=sqrt(17.5**2-(i*6.4)**2)
        b.box((i*6.4,0,11.6),(3.4,w*2,1.8),'eeb56a',bevel=.8)
        b.box((0,i*6.4,12.8),(w*2,3.4,1.8),'f6c47c',bevel=.8)
    b.hoop((0,0,10.4),18.6,2.3,'dc9a50',n=36,k=9)
    b.leaf((1,-1,14.4),(9,-5,17),3,'78b93e',.4)
    b.ball((-1,0,15.6),(3.6,3.6,3.2),'e8433c',n=14,k=8)
    return b

def creambun():
    b=Shape('SM_BreadCream')
    b.ball((0,0,7),(17,15,7),crust,n=26,k=12)
    b.ball((0,0,12.6),(17.6,15.8,4.6),cream,n=26,k=10)
    for i in range(7):
        a=pi+pi*i/6
        b.ball((15.4*cos(a),13.6*sin(a),12.6),(4,4,3.8),'ffffff',n=12,k=8)
    b.ball((0,1,18.4),(16.4,14.6,8.2),'dc9a50',n=26,k=13)
    for x,y in ((-5,-6),(3,-8),(7,0),(-2,1),(-9,1)): b.ball((x,y,25-.022*(x*x+y*y)),(1.4,.9,.7),ivory,n=8,k=5)
    return b

def saltbread():
    b=Shape('SM_BreadSalt')
    for i in range(9):
        t=(i-4)/4
        r=9.4*(1-abs(t)**1.7*.72)
        b.ball((t*21,-4*t*t,r*.86),(4.6,r,r*.9),('c9803c','e0a056')[i%2],(0,0,-t*22),n=18,k=10)
    for x,y in ((-6,-3),(-1,-5),(4,-2),(1,1),(8,-4)): b.box((x,y,16.4-.02*x*x-.05*abs(y)),(2,2,1.6),'ffffff',(12,20,x*9),.4)
    return b

def donut():
    b=Shape('SM_BreadDonut')
    b.hoop((0,0,7),12,7,crust,n=34,k=16)
    b.hoop((0,0,9.4),12,6.3,'f49aa8',n=34,k=16)
    r=random.Random(4)
    for i in range(20):
        a=tau*i/20; q=12+r.uniform(-3.6,3.6)
        b.box((q*cos(a),q*sin(a),15.4-.09*(q-12)**2),(3,.9,.9),('fff3ce','ffd66b','87d5bc','6fbad6')[i%4],(0,0,r.uniform(0,180)),.3)
    return b

def muffin():
    b=Shape('SM_BreadMuffin')
    def pleat(u,a,j):
        k=1+.05*(1 if int(round(a/tau*32))%2 else -1)
        return (u.x*k,u.y*k,u.z)
    b.rings([(0,9,9),(14,13,13)],['2f8f86','6cc3b4'],32,detail=pleat,smooth=False)
    b.ball((0,0,16),(16,16,9.6),'dd9a4c',n=26,k=12)
    b.ball((-2,1,21.6),(9.4,9.4,4.8),'eeb56a',n=20,k=9)
    for x,y,z in ((-7,-9,20),(4,-11,18.6),(9,-3,20.8),(-1,-3,26),(-10,1,20.4),(5,5,24)): b.ball((x,y,z),2.9,'4d5fa5',n=12,k=7)
    return b

def counter():
    """Three cells wide. The till stands at one end, so three people fit on either side."""
    b=Shape('SM_ShopCounter')
    b.box((0,2,40),(278,54,74),'2f7f77',bevel=4)
    b.box((0,2,5),(284,58,10),spruce,bevel=2)
    for i in range(9):
        x=-124+i*31
        b.box((x,-27,42),(28.4,4,62),(ivory,'f6ddb0')[i%2],bevel=1.6)
        b.ball((x,-29.6,44),(4.6,1.2,4.6),(coral,gold,'2f9385')[i%3],n=12,k=6)
    b.box((0,0,81),(292,70,9),'eab06c',bevel=4)
    b.box((0,-34,81),(288,4,11),walnut,bevel=1.5)
    # The till.
    b.box((112,3,94),(38,32,18),'e4564b',bevel=4)
    b.box((112,12,109),(34,13,18),'f0735a',(-14,0,0),3)
    b.box((112,5.2,111),(25,2.4,9),'dff2e4',(-14,0,0),1)
    for i in range(3):
        for j in range(2): b.ball((103+i*9,-6+j*7,104),(2.7,2.4,1.4),(ivory,gold)[(i+j)%2],n=10,k=6)
    b.box((112,-13.4,91),(28,2,8),'c43f39',bevel=.8)
    b.ball((112,-15,91),1.8,gold,n=10,k=6)
    # A bell, a tray of coins and flowers.
    b.rings([(85,8,8),(87,8,8)],walnut,18,(74,-14,0))
    b.ball((74,-14,90),(6.6,6.6,5.6),gold,n=18,k=10)
    b.ball((74,-14,96.6),1.7,'fff0b0',n=10,k=6)
    b.rings([(85,8,8),(87,9.6,9.6),(100,7.4,7.4),(104,8.6,8.6)],['5aa9c9','6fbad6','8fcfe4','d8f3fa'],18,(-122,2,0))
    for i in range(5):
        a=i*tau/5
        tip=(-122+9*cos(a),1+6*sin(a),119+(i%2)*6)
        b.rod((-122,2,102),tip,.9,'5aa14e',7)
        daisy(b,tip,6.6,(ivory,'ffb1b6','ffd66b')[i%3],(30-20*sin(a),24*cos(a),0),'e9893a')
    return b

BREAD=(loaf,pie,creambun,saltbread,donut,muffin)
