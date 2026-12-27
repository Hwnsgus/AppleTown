"""The open-air cafe, its drinks and ingredients. +Z is up and -Y faces the customers."""
from meshkit import *
from market import daisy,ivory,honey,oak,walnut,gold,spruce,mint,coral

cocoa='5b3524'
espresso='4a2618'
milk='fff8ea'
amber='c96a2c'
apple='f3b34a'
glass='c6e6e4'

def bean(b,p,r=(0,0,0),s=1.):
    b.ball(p,(5.4*s,3.9*s,3*s),'6d3c25',r,n=12,k=7)
    q=rot(r)
    b.pill(Vector(p)+q@Vector((-3.6*s,0,2.7*s)),Vector(p)+q@Vector((3.6*s,0,2.7*s)),.7*s,'3a1d14',n=6)

def apple_slice(b,p,r=(0,0,0),s=1.):
    q=rot(r)
    b.rings([(-1.1*s,6.4*s,6.4*s),(1.1*s,6.4*s,6.4*s)],'e8433c',18,p,r)
    b.rings([(-1.4*s,5.4*s,5.4*s),(1.4*s,5.4*s,5.4*s)],'fff0bd',18,p,r)
    for i in range(5):
        a=tau*i/5
        b.ball(Vector(p)+q@Vector((cos(a)*2.3*s,sin(a)*2.3*s,1.2*s)),(1.1*s,.7*s,.6*s),cocoa,n=8,k=5)

# ---- Cups. The base stands on z=0.

def mug(b,body='fffaf0',band='2f9385'):
    b.rings([(0,6.6,6.6),(1.4,8.4,8.4),(9,9.6,9.6),(17,9.9,9.9),(18.2,9.6,9.6),(18.2,8.4,8.4),(15.6,8.1,8.1)],
            [tint(body,.86),tint(body,.93),body,body,'ffffff',body,tint(body,.8)],24)
    b.rings([(5.6,9.45,9.45),(9.2,9.95,9.95)],band,24)
    b.hoop((12,0,9.4),(5.2,5.6),1.5,body,(90,0,0),20,8)

def tumbler(b):
    b.rings([(0,6.2,6.2),(1.3,7.1,7.1),(2.6,7.2,7.2)],['9ccbc9',glass,glass],22)
    b.hoop((0,0,22.6),8.7,.6,'f0ffff',n=26,k=6)

def straw(b,c):
    b.rod((2.4,1,10),(6.6,2.6,31),1.05,c,9)
    b.rod((6.6,2.6,31),(11,1.4,33),1.05,c,9)

def hot(name,liquid,band):
    b=Shape(name)
    mug(b,band=band)
    b.rings([(14.8,8.4,8.4),(16.4,8.5,8.5)],[liquid,tint(liquid,1.12)],24)
    return b

def cold(name,rows):
    b=Shape(name)
    tumbler(b)
    b.rings(rows and [(z,7.2+.075*(z-2.6),7.2+.075*(z-2.6)) for z,_ in rows],[c for _,c in rows],24)
    return b

def coffee():
    b=hot('SM_DrinkCoffee',espresso,'d95739')
    b.hoop((0,0,16.5),6.9,.65,'b0713f',n=24,k=6)
    bean(b,(-2.4,-1,17.1),(0,0,28),.62)
    return b

def latte():
    b=hot('SM_DrinkLatte','b9784a','2f9385')
    b.hoop((0,0,16.5),7.1,.6,'8a4f2d',n=24,k=6)
    for s in (-1,1): b.ball((s*1.9,-.2,16.7),(2.8,3.3,.6),milk,(0,0,s*32),n=14,k=6)
    b.ball((0,-3.1,16.7),(1.7,2.3,.55),milk,n=12,k=6)
    return b

def honeytea():
    b=hot('SM_DrinkHoneyTea',amber,'ffc54c')
    b.rod((3,3,15),(8,8,31),.8,honey,9)
    b.ball((2.4,2.4,17.6),(2.6,2.6,3.4),'e59a2f',(-20,20,0),n=14,k=9)
    b.ball((-2.6,-2,16.7),(2.7,2.1,.6),'ffd66b',n=12,k=6)
    return b

def flowertea():
    b=cold('SM_DrinkFlowerTea',[(2.6,'d98a52'),(11,'e9a870'),(18.6,'f6cfa0'),(19.2,'fbdcb4')])
    straw(b,'ef8f9a')
    daisy(b,(-2.6,-3.2,20.4),4.6,'ffb1b6',(26,-8,0))
    b.leaf((1,-3,20),(6.4,-6.4,21.5),1.7,'69ad43',.4)
    return b

def appleade():
    b=cold('SM_DrinkAppleAde',[(2.6,'f0952f'),(9,apple),(18.4,'ffe08a'),(19.2,'fff0b8')])
    straw(b,'2f9385')
    apple_slice(b,(-7.4,-4,23),(78,0,-28),1.05)
    for x,y in ((-1,2),(3,-3)): b.box((x,y,19.4),(4.6,4.6,3.6),'eafcfb',(12,9,x*14),.8)
    return b

def honeymilk():
    b=hot('SM_DrinkHoneyMilk',milk,'ef8f9a')
    b.tube([(cos(i*.55)*(1.2+i*.32),sin(i*.55)*(1.2+i*.32),16.7) for i in range(15)],.6,'e9a13a',7)
    return b

def odd():
    """Whatever nobody has a name for yet."""
    b=cold('SM_DrinkOdd',[(2.6,'7e6bb0'),(9,'a58ad0'),(18.4,'87d5bc'),(19.2,'c0f0da')])
    straw(b,'ffd66b')
    for x,y,s,c in ((-4,-2,2.8,'c0f0da'),(1,-4,2.2,'e3dcff'),(3.4,1,2.5,'c0f0da')): b.ball((x,y,20.4),s,c,n=12,k=7)
    return b

# ---- Ingredients, for icons only.

def mug_empty():
    b=Shape('SM_CafeMug'); mug(b)
    return b

def glass_empty():
    b=Shape('SM_CafeGlass')
    tumbler(b)
    b.rings([(2.6,7.2,7.2),(12,7.95,7.95),(22,8.7,8.7)],['b9dedd','cdebea','e6fbfa'],24)
    b.box((-3.6,-8,12),(1.5,.7,12),'ffffff',(0,4,0),.2)
    return b

def beans():
    b=Shape('SM_CafeCoffee')
    b.rings([(0,9,7),(1.5,11,8.5),(12,11.6,9),(19,10.4,8),(21.5,11.6,9)],['8c5a38','a56d44','b77d50','a56d44','c98f5e'],20,(3,4,0))
    b.ball((3,4,20.6),(10,7.6,2.6),'4a281a',n=18,k=7)
    b.box((3,-4.7,9.5),(12,1.4,10),ivory,bevel=.6)
    bean(b,(3,-5.8,9.5),(90,24,0),.8)
    for x,y,a in ((-9,-6,20),(-2,-10,-35),(8,-9,60),(-12,1,80)): bean(b,(x,y,2.6),(0,0,a),.9)
    return b

def tea():
    b=Shape('SM_CafeTea')
    c='2f9385'
    b.ball((0,0,10),(11.6,11.6,9.6),c,n=24,k=12)
    b.rings([(0,6,6),(2.4,7.4,7.4)],tint(c,.8),20)
    b.rings([(17.4,6.6,6.6),(19,5.6,5.6),(20.6,2.4,2.4)],[ivory,ivory,gold],20)
    b.ball((0,0,22),(2,2,2),gold,n=12,k=7)
    b.tube([(-10,0,8),(-15,0,11),(-17.6,0,17.4)],[2.9,2.3,1.7],c,12)
    b.hoop((12.4,0,11),(5.4,6),1.35,gold,(90,0,0),20,8)
    b.leaf((-3,-11,8),(4,-10.6,15),3.2,'c0e7cb',.3,(0,-1,0))
    return b

def juice():
    b=Shape('SM_CafeApple')
    b.ball((0,0,10.4),(11.6,11.2,10.6),'e8433c',n=24,k=13)
    b.rod((0,0,19),(1.6,0,25),.9,walnut,8)
    b.leaf((1,0,22),(11,-2,27),3.6,'78b93e',.4)
    apple_slice(b,(-9.4,-9,6.6),(72,0,-18),1.12)
    b.ball((-5,-8.6,15.6),(2.2,1,2.8),'ff9c86',n=10,k=6)
    return b

def bottle():
    b=Shape('SM_CafeMilk')
    b.rings([(0,7,7),(1.6,8.4,8.4),(15,8.4,8.4),(20,4.6,4.6),(24,4.4,4.4),(25,5,5)],['d9ebee',milk,milk,milk,'e7f5f6','ffffff'],22)
    b.rings([(24.8,5.4,5.4),(27.2,5.2,5.2)],'5aa9c9',20)
    b.rings([(5,8.6,8.6),(12.6,8.6,8.6)],'5aa9c9',22)
    b.ball((0,-8.6,8.8),(3,.6,3),milk,n=12,k=6)
    return b

def jar():
    b=Shape('SM_CafeHoney')
    b.rings([(0,8,8),(2,10.4,10.4),(9,11,11),(15,9.8,9.8),(17,8.6,8.6)],['c97d1d','e99a25','ffb83d','ffc95f','ffe19b'],22)
    b.rings([(17,9.2,9.2),(20,9.2,9.2)],honey,22)
    b.box((0,-10.6,8.6),(11,1.4,8.4),ivory,bevel=.6)
    b.ball((0,-11.6,8.6),(2.8,.7,2.2),gold,n=12,k=6)
    b.rod((3,1,19),(8,2,31),1,oak,9)
    for i in range(4): b.rings([(0,2.7,2.7),(1.2,2.7,2.7)],'d68b48',12,(8.2+i*.62,2.05+i*.1,30+i*1.7),(0,22,0))
    return b

def petals():
    b=Shape('SM_CafePetal')
    daisy(b,(-4,-2,9),10,'ffb1b6',(52,-14,0))
    daisy(b,(8,2,15),7.6,ivory,(48,16,0))
    daisy(b,(7,-7,4.5),6,'ffd66b',(56,18,0),'e9893a')
    b.leaf((-2,0,4),(-15,-3,1),3.4,'69ad43',.4)
    b.leaf((8,2,9),(18,0,7),3,'78c163',.4)
    return b

# ---- The building. Five by three cells: counter, a lane for the person at work, and the back shelf.

def machine(b,x,y,z):
    b.box((x,y,z+3),(66,36,6),spruce,bevel=2)
    b.box((x,y+7,z+25),(62,22,40),'e4564b',bevel=5)
    b.box((x,y,z+45),(66,36,9),'fff1d1',bevel=3)
    b.box((x,y-7,z+36),(56,12,9),'dfe6e2',bevel=2)
    for s in (-1,1):
        b.rings([(26,4.6,4.6),(33,5.4,5.4)],'9fb0ae',14,(x+s*15,y-9,z))
        b.rod((x+s*15,y-12,z+30),(x+s*15,y-25,z+28),1.9,walnut,9)
        m=Shape('cup'); mug(m,band=('2f9385','ffc54c')[s>0])
        b.place(m,(x+s*15,y-9,z+6.4),(0,0,-30),(.72,.72,.72))
    for i in range(4): b.ball((x-18+i*12,y+1,z+49.4),(3.4,3.4,1.2),(gold,mint,ivory,coral)[i],n=12,k=6)

def cafe():
    b=Shape('SM_CafeStand')
    posts=((-236,-122),(236,-122),(-236,138),(236,138))
    for x,y in posts:
        b.box((x,y,7),(20,20,14),'8f4d38',bevel=2.5)
        b.rod((x,y,6),(x,y,256 if y<0 else 288),6,honey,12)
    # Counter with a tiled front and a rounded top.
    b.box((0,-92,45),(470,64,84),'c97a49',bevel=4)
    for i in range(15):
        x=-217+i*31
        b.box((x,-125,46),(28.8,4,76),(ivory,'f6ddb0')[i%2],bevel=1.6)
        b.ball((x,-127.6,46),(5.2,1.2,5.2),('2f9385',coral,gold)[i%3],n=12,k=6)
    b.box((0,-94,90),(490,80,10),'eab06c',bevel=4)
    b.box((0,-134,90),(486,4,13),walnut,bevel=1.5)
    # Back shelf.
    b.box((0,110,44),(462,62,84),'2f7f77',bevel=4)
    for i in range(6):
        x=-190+i*76
        b.box((x,78,43),(66,3.4,66),'3d998e',bevel=2)
        b.ball((x+22,75.4,46),(2.8,2.2,2.8),gold,n=10,k=6)
    b.box((0,108,89),(476,70,8),'eab06c',bevel=3)
    b.box((0,143,150),(470,5,220),'fbe6bd',bevel=2)
    for i in range(12): b.box((-214+i*39,139.6,150),(2,2,214),'eccd97')
    b.box((92,126,152),(250,30,7),honey,bevel=2)
    b.box((92,126,200),(250,30,7),honey,bevel=2)
    machine(b,-128,104,93)
    for i,(x,c) in enumerate(((-16,'6d3c25'),(16,'8a5a38'),(48,'c96a2c'),(80,'78b93e'),(112,'ef8f9a'),(144,'ffc54c'),(176,'5aa9c9'),(204,ivory))):
        b.rings([(0,10,10),(2,12,12),(22,12,12),(25,9,9)],[tint(c,.8),c,c,tint(c,1.1)],16,(x,126,155.5))
        b.rings([(25,10.5,10.5),(29,10.5,10.5)],oak,16,(x,126,155.5))
    for i in range(9):
        cup=Shape('cup'); mug(cup,(ivory,'c0e7cb','ffd9c4')[i%3],('d95739','ffc54c','2f9385')[i%3])
        b.place(cup,(-14+i*27,124,203.5),(0,0,-50))
    kettle=tea(); b.place(kettle,(20,100,93),(0,0,20),(1.35,1.35,1.35))
    pot=bottle(); b.place(pot,(72,98,93),scale=(1.15,1.15,1.15))
    pot=bottle(); b.place(pot,(94,106,93),scale=(1.15,1.15,1.15))
    pot=jar(); b.place(pot,(132,98,93),scale=(1.2,1.2,1.2))
    pot=beans(); b.place(pot,(182,100,93),scale=(1.3,1.3,1.3))
    # Counter dressing stays at the ends. The middle is where cups are handed over.
    b.rings([(95,13,13),(97,17,17),(99,17.5,17.5)],[ivory,'ffffff',ivory],22,(-180,-96,0))
    for i in range(5):
        a=tau*i/5
        b.ball((-180+cos(a)*8,-96+sin(a)*8,103),(6.6,6.6,4.2),('d99a5a','c98345')[i%2],n=14,k=8)
    b.ball((-180,-96,108),(6.6,6.6,4.2),'e6ad6c',n=14,k=8)
    b.rings([(95,8,8),(97,9.6,9.6),(112,7.4,7.4),(116,8.6,8.6)],['5aa9c9','6fbad6','8fcfe4','d8f3fa'],18,(196,-98,0))
    for i in range(5):
        a=i*tau/5
        tip=(196+9*cos(a),-99+6*sin(a),131+(i%2)*6)
        b.rod((196,-98,113),tip,.9,'5aa14e',7)
        daisy(b,tip,6.6,(ivory,'ffb1b6','ffd66b')[i%3],(30-20*sin(a),24*cos(a),0),'e9893a')
    b.box((146,-100,102),(30,22,15),'e4564b',bevel=3)
    b.box((146,-104,112),(26,12,6),ivory,(18,0,0),1)
    # Awning. Its front edge is high enough to see the person behind the counter.
    n=14
    for i in range(n):
        x=-259+i*37
        c=ivory if i%2 else 'e0664d'
        v=[(x,152,298),(x+37,152,298),(x+37,-152,260),(x,-152,260),(x,152,293),(x+37,152,293),(x+37,-152,255),(x,-152,255)]
        f=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
        b.mesh(v,f,c,False)
        b.ball((x+18.5,-152.6,254),(18.3,2.8,13),c,n=16,k=8)
    b.rod((-261,-152,260),(261,-152,260),3.6,'dba04c',10)
    b.rod((-261,152,298),(261,152,298),3.6,'dba04c',10)
    # A large cup on the roof tells everybody what this place is.
    b.box((0,-60,284),(104,44,16),walnut,bevel=3)
    sign=latte(); b.place(sign,(0,-62,290),(0,0,-24),(3.1,3.1,3.1))
    for x,h in ((-10,366),(8,374)):
        b.tube([(x,-62,h-14),(x+5,-62,h-4),(x-3,-62,h+7),(x+3,-62,h+18)],[1.6,2.8,2.5,1.1],'fffaf0',10)
    for x in (-150,150):
        b.rod((x,-140,257),(x,-140,236),1.1,walnut,8)
        b.rings([(212,6,6),(214,9.6,9.6),(232,9.6,9.6),(236,4,4)],[spruce,'ffe89d','ffd66b',spruce],12,(x,-140,0))
    return b

DRINKS=(coffee,latte,honeytea,flowertea,appleade,honeymilk,odd)
PARTS=(mug_empty,glass_empty,beans,tea,juice,bottle,jar,petals)
