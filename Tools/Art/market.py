"""Craft materials, handmade furniture and the market stall. +Z is up and -Y faces the viewer."""
from meshkit import *

honey='d68b48'
oak='ae6036'
walnut='814332'
gold='f9b73d'
ivory='fff3ce'
spruce='20746f'
mint='87d5bc'
coral='f0735a'

def daisy(b,p,radius,petals=ivory,r=(0,0,0),heart=gold):
    q=rot(r)
    for i in range(7):
        a=tau*i/7
        b.ball(Vector(p)+q@Vector((cos(a),sin(a),0))*radius*.62,(radius*.45,radius*.25,radius*.14),petals,
               q@Quaternion((0,0,1),a),n=10,k=6)
    b.ball(Vector(p)+q@Vector((0,0,radius*.12)),(radius*.35,radius*.35,radius*.22),heart,n=10,k=6)

# ---- Materials. The ground is 12 cm below the origin, as for the other small pickups.

def branch():
    b=Shape('SM_Branch')
    b.tube([(-24,3,-7),(-9,-1,-7),(6,1,-6.4),(23,-4,-7.4)],[3.7,3.5,3,2.2],['7b4a34','96603f','8f5a3b','7b4a34'],10)
    b.rod((-24.2,3,-7),(-25,3.2,-7),3.1,'e9bf86',10)
    b.tube([(-6,-1,-6),(1,-10,-3),(7,-14,-4)],[2.4,1.9,1.4],'8f5a3b',8)
    b.tube([(5,1,-6),(12,9,-3),(14,14,-3)],[2.1,1.7,1.2],'96603f',8)
    b.leaf((6,-13.5,-4),(17,-19,-1),4.7,'7fc24c',.5)
    b.leaf((13,13,-3),(25,16,0),4.8,'69ad43',.5)
    b.leaf((22,-4,-7),(32,2,-3),4,'8fcf58',.5)
    return b

def stone():
    b=Shape('SM_Stone')
    b.ball((-5,2,-2.6),(13.5,11,9.6),'a9b3b6',(4,8,14),n=14,k=8,power=.8,gradient=.2)
    b.ball((10,-5,-6),(8.6,7.6,6.2),'c4cbca',(-6,4,40),n=12,k=7,power=.8,gradient=.2)
    b.ball((-13,-9,-8.6),(4.7,4.2,3.4),'909da3',(0,0,20),n=10,k=6,power=.85)
    b.ball((-8,-2,5.3),(5,3.7,1.7),'86bc62',(9,-8,0),n=10,k=6)
    return b

def flower():
    b=Shape('SM_Flower')
    for x,z,lean,color,size in ((-8,10,-16,ivory,8.6),(9,8,17,'ffb1b6',7.8),(0,17,1,'ffd66b',8.8)):
        b.tube([(0,0,-11),(x*.35,-1,z*.2),(x,-3,z)],[1.2,1.1,1],'4f9a4d',8)
        daisy(b,(x,-4.4,z+1),size,color,(68,lean,0),'e9893a' if color!=ivory else gold)
    b.leaf((-1,0,-9),(-14,-3,-1),3.7,'65b256',.4,(0,-1,1))
    b.leaf((1,0,-9),(14,-3,-3),3.7,'78c163',.4,(0,-1,1))
    b.box((0,-1,-6),(7,5,4),'e4564b',bevel=1.4)
    return b

def shell():
    b=Shape('SM_Shell')
    # A scallop leaning on its hinge, with seven raised ribs.
    q=rot((24,0,0))
    for i in range(7):
        a=(i-3)*.33
        end=Vector((sin(a)*17,0,cos(a)*18-4))
        base=Vector((sin(a)*2.5,0,-9))
        b.pill(q@base,q@end,4.05,'ffc9b3' if i%2 else 'fff0dc',2.9,n=12)
    b.ball(q@Vector((0,0,-9)),(7.4,3.7,3.1),'f79f8b',n=12,k=7)
    b.ball(q@Vector((0,-3.4,1)),(5.4,1,4.6),'ffe0cd',(24,0,0),n=12,k=6)
    return b

def plank():
    b=Shape('SM_Plank')
    for x,y,z,turn,color in ((0,4,-9,3,'d99a5a'),(1,-6,-9,-2,'e6ad6c'),(0,-1,-4.6,5,'f0bf80')):
        b.box((x,y,z),(49,9.4,4),color,(0,0,turn),1.1)
        b.box((x+7,y,z+2.02),(18,.8,.2),'c17f46',(0,0,turn))
    for x in (-13,13):
        b.box((x,-1,-6.3),(3.4,22,10.4),'2d8980',(0,0,2),1)
    return b

def cloth():
    b=Shape('SM_Cloth')
    for z,color,w in ((-9,'4fb3a5',38),(-3.6,ivory,37),(1.8,'f6a46c',36)):
        b.ball((0,0,z),(w*.5,14,3.1),color,n=24,k=8,power=.3)
        b.ball((0,-12.6,z),(w*.48,2.4,2.8),tint(color,.93),n=20,k=8,power=.4)
    b.box((0,-.6,-3.6),(4.2,30,17.6),'e4564b',bevel=1.7)
    for s in (-1,1):
        b.ball((s*5,-1,7.1),(5.4,3.4,2.3),'f0735a',(0,-s*20,s*14),n=12,k=7)
    b.ball((0,-1,7),(2.5,2.5,2.2),'c9433b',n=10,k=6)
    return b

# ---- Handmade furniture. Every footprint is a whole number of 100 cm cells.

def workbench():
    b=Shape('SM_Workbench')
    for x in (-78,78):
        for y in (-26,26):
            b.box((x,y,34),(13,13,68),oak,bevel=2.2)
            b.box((x,y,5),(15,15,10),spruce,bevel=2.2)
        b.box((x,0,20),(9,50,9),honey,bevel=2)
    b.box((0,24,20),(150,8,9),honey,bevel=2)
    b.box((0,0,26),(146,56,5),'c67d43',bevel=1.6)
    for i,color in enumerate((honey,'e39b56',honey,'dc9350')):
        b.box((0,-30+i*20,74),(186,19.4,13),color,bevel=2.4)
    b.box((0,-41,70),(178,4,15),walnut,bevel=1.5)
    # Spare boards and a basket of offcuts below. A vice, a hammer, a saw and a half-built stool above.
    for i in range(3):
        b.box((-38,3-i*3,31.5+i*5),(66-i*6,30,4.4),('f0bf80','e6ad6c','d99a5a')[i],(0,0,i*3),1.1)
    b.rings([(28,14,14),(31,17,17),(44,19,19),(46,18,18)],['a8693d','c98a4c','dda35e','a8693d'],16,(42,0,0))
    for i in range(5):
        a=i*tau/5
        b.rod((42+7*cos(a),7*sin(a),38),(42+12*cos(a),12*sin(a),58+i*2),2.4,'8f5a3b',8)
    # Top-mounted vice. The handle used to protrude into the tile in front of the bench.
    b.box((-74,-22,88),(25,12,16),'5d7f86',bevel=2)
    b.box((-74,-34,88),(25,7,16),'7ea1a5',bevel=2)
    b.rod((-74,-36,86),(-74,-47,86),2.4,'c4d0ce',10)
    b.rod((-83,-46,86),(-65,-46,86),1.9,gold,10)
    b.rod((-28,-18,82.5),(4,-10,82.5),2.4,'f0bf80',10)
    b.box((6,-9.5,84),(9,21,8),'62777d',(0,0,14),2)
    b.box((44,-20,81.4),(52,14,1.2),'d8e2df',(0,0,-9),.4)
    b.box((74,-25,82.6),(15,17,4),coral,(0,0,-9),1.6)
    for i in range(3):
        a=i*tau/3+.4
        b.rod((37+9*cos(a),18+9*sin(a),80),(37+6*cos(a),18+6*sin(a),99),2.1,'e6ad6c',8)
    b.rod((37,18,98),(37,18,103),12,'f0bf80',18)
    b.rings([(80,6,6),(94,7,7),(95,6.4,6.4)],['2d8980','3fa796','20746f'],14,(-46,20,0))
    for i,c in enumerate((gold,coral,ivory)):
        b.rod((-48+i*2,20,92),(-52+i*6,19+i,108-i*3),1.5,c,8)
    return b

def table():
    b=Shape('SM_Table')
    b.rings([(0,27,27),(3,29,29),(6,24,24),(9,11,11),(16,7,7),(40,6,6),(57,8,8),(63,19,19)],
            [spruce,spruce,'2d8980',walnut,oak,honey,oak,walnut],20)
    b.rings([(61,44,44),(63,47,47),(68,47,47),(70,45,45)],[walnut,oak,honey,'e8a862'],32)
    b.rings([(70,27,27),(70.8,28,28),(71,26,26)],[ivory,'fff8e7',ivory],28)
    for i in range(12):
        a=tau*i/12
        b.ball((28*cos(a),28*sin(a),70.4),(5,5,.7),ivory,n=10,k=5)
    # Two cups and a small pot for company.
    for x,y,c in ((-15,-9,mint),(15,-11,'ffc0a8')):
        b.rings([(71,8,8),(72,9,9),(72.6,7,7)],[ivory,ivory,'ecd9ae'],16,(x,y,0))
        b.rings([(72,4,4),(75,5.7,5.7),(80,6.4,6.4),(80.4,5.4,5.4)],[c,c,tint(c,1.08),'a8643f'],16,(x,y,0))
        b.hoop((x+7,y,76.3),2.8,.9,c,(90,0,0),14,6)
    b.ball((0,10,80),(10.5,10.5,8.6),coral,n=18,k=9)
    b.ball((0,10,88),(5.5,5.5,2.4),'ffa184',n=14,k=6)
    b.ball((0,10,91),2.1,gold,n=10,k=6)
    b.tube([(8,10,78),(15,9,82),(18,9,87)],[3,2.3,1.7],coral,9)
    b.hoop((-11,10,80),5,1.4,coral,(90,0,0),16,6)
    return b

def planter():
    b=Shape('SM_Planter')
    for x,y,w,d,c in ((0,-36,84,14,'b9c2c1'),(0,36,84,14,'aab5b6'),(-36,0,14,60,'c4cbca'),(36,0,14,60,'b3bdbd')):
        b.box((x,y,17),(w,d,33),c,bevel=4)
    for i in range(4):
        b.box((-31+i*21,-43.4,12+(i%2)*10),(15,1.6,8),'d2d8d4' if i%2 else 'a1adaf',bevel=.7)
    b.box((0,0,26),(64,64,8),'6e4634',bevel=2)
    spots=[(-22,-20,ivory,49),(3,-24,'ffb1b6',45),(24,-19,'ffd66b',50),(-24,5,'ff8f7c',58),(0,2,ivory,64),
           (23,6,'c5a5ee',57),(-14,24,'ffd66b',65),(13,25,'ffb1b6',68)]
    for i,(x,y,c,z) in enumerate(spots):
        b.tube([(x*.9,y*.9,28),(x,y,z)],[1.6,1.3],'4f9a4d',7)
        daisy(b,(x,y-2,z),10.5,c,(43,(i%3-1)*13,0),'e9893a' if c!=ivory else gold)
        for s in (-1,1):
            b.leaf((x*.9,y*.9,30),(x+s*13,y-5,40+i%3*3),5,'65b256' if s>0 else '7cc566',.45)
    return b

def shelf():
    b=Shape('SM_Shelf')
    b.box((0,24,72),(172,6,140),'8f4d38',bevel=2)
    for x in (-86,86):
        b.box((x,2,71),(12,50,142),oak,bevel=3)
        b.ball((x,2,146),7,gold,n=12,k=7)
    b.box((0,2,71),(7,44,130),oak,bevel=2)
    for z in (8,54,100,140):
        b.box((0,0,z),(178,54,9),honey,bevel=3)
    colors=['d45b48','fed04b','32868d','f6a46c','87bf6a','5c6fae','ef8f9a',ivory]
    r=random.Random(5)
    for z in (13,59):
        for side in (-1,1):
            x=side*43-34
            i=0
            while x<side*43+22:
                w=r.uniform(6,10)
                h=r.uniform(24,34)
                b.box((x+w*.5,-6,z+h*.5),(w-.7,27,h),colors[(i*3+int(z)+side)%8],bevel=1)
                b.box((x+w*.5,-19.9,z+h*.72),(w-3,.6,2.4),gold)
                x+=w
                i+=1
    b.box((29,-6,109),(41,28,7),'5c6fae',(0,0,3),1.3)
    b.box((29,-6,116),(36,26,6),'fed04b',(0,0,-5),1.3)
    b.rings([(105,9,9),(107,11,11),(118,13,13),(120,12,12)],['b55342','d8694c','f28c5a','8a4633'],16,(-43,-4,0))
    for i in range(7):
        a=i*tau/7
        b.leaf((-43,-4,119),(-43+17*cos(a),-4+13*sin(a),130),6,'65b256' if i%2 else '83cb6b',.4)
    b.ball((66,-5,113),(8.5,8.5,8.5),mint,n=16,k=9)
    b.rings([(105,6,6),(107,5,5)],[walnut,oak],12,(66,-5,0))
    return b

def campfire():
    b=Shape('SM_Campfire')
    b.rings([(0,37,37),(2,36,36),(3,31,31)],['8a6b52','6f5445','5a4640'],24)
    for i in range(10):
        a=tau*i/10
        b.ball((37*cos(a),37*sin(a),6),(11.5,9,9.4),('a9b3b6','c4cbca','929ea2')[i%3],(0,0,math.degrees(a)+90),n=12,k=7,power=.8)
    for i in range(5):
        a=tau*i/5+.3
        b.rod((25*cos(a),25*sin(a),6),(3*cos(a),3*sin(a),29),5,'8f5a3b',10)
        b.rod((25.5*cos(a),25.5*sin(a),5.6),(24.5*cos(a),24.5*sin(a),6.6),4.2,'e9bf86',10)
    def flame(p,r,h,c):
        b.rings([(0,r*.5,r*.5),(h*.14,r*.95,r*.95),(h*.3,r,r),(h*.52,r*.72,r*.72,r*.1),(h*.78,r*.32,r*.32,r*.26),(h,.4,.4,r*.12)],
                c,12,p)
    flame((0,2,18),17,54,['ff7a35','ff7a35','ff8b3b','ff9a45','ffac50','ffc266'])
    flame((-9,-6,18),10,34,['ff9440','ff9d45','ffad4c','ffbb58','ffcf72','ffdf90'])
    flame((9,-8,18),9,29,['ff9440','ff9d45','ffad4c','ffbb58','ffcf72','ffdf90'])
    flame((0,-12,18),7,24,['ffd262','ffd86d','ffe07f','ffe996','fff0ae','fff6c6'])
    return b

def stool():
    b=Shape('SM_Stool')
    def bark(v,t,j):
        d=1+(.045*cos(7*t)+.025*cos(11*t+1))*(1 if j<5 else .3)
        return (v.x*d,v.y*d,v.z)
    b.rings([(0,33,33),(4,29,29),(12,25,25),(30,24,24),(38,25,25),(40,24,24)],
            ['7b4a34','85513a','96603f','a16a46','96603f','7b4a34'],22,detail=bark)
    b.rings([(39.6,22,22),(41,22,22),(41.4,21,21)],['e9bf86','f3cf9a','f0c78e'],22)
    for r in (6,12,17):
        b.hoop((0,0,41.3),r,.55,'cf9a62',n=22,k=5)
    b.ball((0,0,44.2),(21,21,4.6),mint,n=22,k=8,power=.5)
    b.hoop((0,0,44),20.6,1.3,ivory,n=24,k=6)
    daisy(b,(0,0,48.6),9)
    b.tube([(20,-12,16),(29,-17,21)],[4.2,3.2],'96603f',9)
    b.leaf((28,-17,21),(39,-19,28),4.6,'7fc24c',.4)
    b.ball((-17,-18,10),(6.5,3,4),'86bc62',(0,0,-42),n=10,k=6)
    return b

# ---- Market stall, 300 x 200 cm.

def crate(b,x,y,z,w,d,h):
    b.box((x,y,z+1.5),(w,d,3),'a8693d',bevel=.8)
    for s in (-1,1):
        for k in range(2):
            b.box((x,y+s*(d*.5-1),z+h*(.27+.46*k)),(w,2.4,h*.4),'dfa460',bevel=.8)
            b.box((x+s*(w*.5-1),y,z+h*(.27+.46*k)),(2.4,d-3,h*.4),'d29552',bevel=.8)

def stall():
    b=Shape('SM_Stall')
    for x in (-136,136):
        for y in (-76,76):
            b.box((x,y,6),(17,17,12),spruce,bevel=2.5)
            top=214 if y<0 else 244
            b.rod((x,y,4),(x,y,top),5.4,honey,12)
    b.box((0,-62,46),(278,46,84),oak,bevel=3)
    for i in range(9):
        b.box((-122+i*30.5,-86,45),(28.6,4,78),honey if i%2 else 'e2a05c',bevel=1.6)
    b.box((0,-62,92),(292,62,9),'eab06c',bevel=3)
    b.box((0,-93,92),(292,4,12),walnut,bevel=1.5)
    # Back shelf.
    b.box((0,70,70),(262,28,8),honey,bevel=2)
    b.box((0,70,126),(262,28,8),honey,bevel=2)
    b.box((0,84,82),(268,5,150),'9b5a3b',bevel=2)
    # Striped awning with a scalloped edge, sloping toward the customer.
    n=10
    for i in range(n):
        x=-153+i*34
        c=ivory if i%2 else '2f9385'
        v=[(x,88,250),(x+34,88,250),(x+34,-104,206),(x,-104,206),(x,88,245),(x+34,88,245),(x+34,-104,201),(x,-104,201)]
        f=[(3,2,1,0),(4,5,6,7),(0,1,5,4),(1,2,6,5),(2,3,7,6),(3,0,4,7)]
        b.mesh(v,f,c,False)
        b.ball((x+17,-104.6,199),(16.8,2.7,14),c,n=16,k=8)
    b.rod((-155,-104,206),(155,-104,206),3.4,'dba04c',10)
    b.rod((-155,88,250),(155,88,250),3.4,'dba04c',10)
    # Hanging apple sign.
    b.rod((0,-104,192),(0,-104,186),1.4,walnut,8)
    b.box((0,-106,166),(84,6,38),'8f4d38',bevel=3)
    b.box((0,-109.4,166),(76,2,31),ivory,bevel=.9)
    b.ball((0,-112,165),(10,3.4,10.5),'e8433c',n=18,k=9)
    b.leaf((0,-113,174),(10,-113,180),3.6,'78b93e',.4,(0,-1,0))
    for s in (-1,1):
        daisy(b,(s*25,-111.6,166),8.4,'ffd66b' if s>0 else 'ffb1b6',(90,0,0),'e9893a')
    # Goods. Apples, folded cloth, a flower pot, boards and a small coin box.
    crate(b,-101,-66,97,64,40,21)
    r=random.Random(12)
    for i in range(14):
        b.ball((-123+(i%5)*11+r.uniform(-1,1),-78+(i//5)*12,112+r.uniform(0,5)),6.7,('e8433c','f5573f','d8342f')[i%3],n=12,k=7)
    for i,c in enumerate(('4fb3a5',ivory,'f6a46c','ef8f9a')):
        b.ball((-39,-66,101+i*6),(21,15,3.5),c,n=22,k=8,power=.32)
    b.rings([(97,9,9),(99,11,11),(113,14,14),(116,15,15),(117,13,13)],['b55342','d8694c','f28c5a','ffb07a','6e4634'],18,(9,-66,0))
    for i in range(6):
        a=i*tau/6
        daisy(b,(9+10*cos(a),-67+8*sin(a),130+(i%2)*6),7.4,(ivory,'ffb1b6','ffd66b')[i%3],(38*-sin(a)+20,38*cos(a),0),'e9893a')
        b.leaf((9,-66,116),(9+18*cos(a),-66+14*sin(a),126),4,'65b256',.4)
    crate(b,58,-66,97,46,38,14)
    for i in range(5):
        b.rod((44+i*7,-80,113+i%2*3),(47+i*6,-49,114),3.2,('8f5a3b','96603f')[i%2],9)
    b.box((112,-68,106),(36,28,19),'2d8980',bevel=3)
    b.box((112,-68,117),(38,30,5),gold,bevel=2)
    b.rod((112,-68,119),(112,-68,121),7.4,'ffd66b',18)
    for i,(x,c) in enumerate(((-104,'5c6fae'),(-72,coral),(-40,mint),(4,gold),(40,'ef8f9a'),(76,'87bf6a'),(106,ivory))):
        for z in (74,130):
            h=15+((i*7+z)%4)*4
            b.rings([(0,8,8),(2,10,10),(h-4,10,10),(h,6,6),(h+4,6.6,6.6)],[tint(c,.86),c,c,tint(c,1.05),oak],14,(x+(z-74)*.12,68,z))
    # A lantern under the awning corner.
    b.rod((128,-92,204),(128,-92,184),1.1,walnut,8)
    b.rings([(160,6,6),(162,9,9),(180,9,9),(184,4,4)],[spruce,'ffe89d','ffd66b',spruce],12,(128,-92,0))
    return b

MATERIALS=(branch,stone,flower,shell,plank,cloth)
FURNITURE=(workbench,table,planter,shelf,campfire,stool)
