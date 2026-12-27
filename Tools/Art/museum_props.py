"""Fossils to collect, plush toys and displays to place, and the great skeleton. +Z is up, -Y faces the viewer."""
from catalog_parts import *

bone='FFF3D8'; bone2='E9D3A6'; rock='B99A78'; rock2='8F7156'; amber='F2A33A'
pair=(-1,1)

# ---------------------------------------------------------------- fossils. The ground is 12 cm below the origin.
def slab(name,c=rock,w=18,h=14):
    """A split stone leaning back a little, so its face reads from above and in the bag."""
    m=part(name); rng=random.Random(name)
    k=[rng.uniform(.86,1.1) for _ in range(12)]
    s=Shape('s'); q=lambda v,a,j:(v.x*k[int(round(a/tau*12))%12],v.y*k[int(round(a/tau*12))%12],v.z)
    s.rings([(-3.4,w*.86,h*.86),(-2.6,w,h),(1.4,w,h),(2.6,w*.88,h*.88)],[tint(c,.7),tint(c,.85),c,tint(c,1.12)],12,detail=q,smooth=False)
    return m,s
def seat(m,s): m.place(s,(0,1,-3.5),(52,0,0)); return m
def ammonite():
    m,s=slab('FossilAmmonite')
    path=[];rad=[];cols=[]
    for i in range(46):
        t=i/45; a=-2.6+t*tau*2.1; r=1+10*t**1.1; path.append((r*cos(a),r*sin(a),3+1.6*t)); rad.append(.6+2.6*t); cols.append(mix('A5642F','F6CF8C',.3 if i%4==0 else 1))
    s.tube(path,rad,cols,8); return seat(m,s)
def trilobite():
    m,s=slab('FossilTrilobite','A8A08C')
    s.ball((0,7,3),(8.4,4.8,3.2),'8A5C3C',n=16,k=8); 
    for i in range(7):
        y=3.4-i*2.1; w=7.8-.75*i
        s.pill((-w,y-.8,2.8),(w,y-.8,2.8),1.5,('A06C45','B87E52')[i%2],1.4,n=8,k=6); s.ball((0,y,4.2),(2.2,1.2,1.5),'C99160',n=8,k=5)
    s.ball((0,-11,3),(2.6,2,1.4),'8A5C3C',n=10,k=6)
    for t in pair: s.ball((t*4.6,8,5.4),(1.5,1.5,1.3),ink,n=9,k=6)
    return seat(m,s)
def fossil_fish():
    m,s=slab('FossilFish','D8BC8C',20,13)
    s.tube([(-6,0,3.6),(2,.6,4),(11,0,3.6)],[1,1.1,.7],bone,8); s.ball((-10,0,3.6),(4.8,4,2),bone,n=14,k=8); s.ball((-11,1,5.4),(1.2,1.2,.6),'7A5236',n=8,k=5)
    for i in range(6):
        x=-4+i*2.4; g=6.4-.7*i
        for t in pair: s.tube([(x,0,3.8),(x+1.6,t*g*.6,3.8),(x+2.8,t*g,3.4)],[.8,.7,.5],bone,6)
    for t in pair: s.pill((11,0,3.4),(15,t*5,3.4),1.2,bone,.8,n=8,k=5)
    return seat(m,s)
def fossil_leaf():
    m,s=slab('FossilLeaf','C9B48E',16,15)
    s.tube([(-2,-11,3.2),(0,0,3.6),(1,10.5,3.4)],[.9,.8,.5],'4F6B45',7)
    for i in range(7):
        y=-7+i*2.6; l=9.4-abs(i-2)*1.3
        for t in pair: s.leaf((0,y,3.3),(t*l,y+4.6,3.6),1.7,('6F9466','82A873')[i%2],.25)
    return seat(m,s)
def tooth():
    m=part('FossilTooth')
    m.tube([(0,1,-11),(0,0,-4),(1,-1,4),(4,-2,12),(8.5,-3,18)],[8.6,8.2,6.6,4,.7],['A9764B','D9AE77',bone,'FFFAEA','FFFFF4'],16)
    m.rings([(-12,10,8.4),(-7,10.6,9),(-3.6,8.8,7.6)],['8A5C3C','A9764B','B98A5C'],16,(0,1,0))
    for i in range(5): m.pill((-6+i*3,-7.2+abs(i-2)*.9,-4),(-5+i*2.4,-6.4+abs(i-2)*.9,1),.8,'C08F5C',n=7,k=5)
    m.ball((-1,-6.4,5),(1,.6,4.4),'FFFFFF',(0,14,0),n=8,k=6); return m
def track():
    m,s=slab('FossilFootprint','C98F62',19,17)
    s.ball((0,-4.6,2.4),(5.6,5,1.3),'7C4B32',n=16,k=7)
    for a in (-34,0,34):
        u,v=sin(radians(a)),cos(radians(a)); s.pill((u*3,-2+v*3,2.6),(u*12,-3+v*13,2.6),2.3,'7C4B32',1.2,n=10,k=6); s.ball((u*14.6,-3+v*15,2.8),(1.1,1.1,.9),'633C38',n=7,k=5)
    return seat(m,s)
def egg():
    m=part('FossilEgg')
    m.rings([(-12,15,13),(-10,17,15),(-6,16,14),(-3,10,9)],['8F7156','A98662',rock,'7E6148'],16)
    m.ball((0,-.5,3),(10.5,10.5,14),'F3E2BC',n=20,k=13)
    rng=random.Random(4)
    for i in range(15):
        a=i*2.4; z=rng.uniform(-.55,.9); q=sqrt(1-z*z); m.ball((10.2*q*cos(a),-.5+10.2*q*sin(a),3+13.7*z),(2.2,2.2,2),('8FB59A','C98F62')[i%2],n=8,k=5)
    return m
def amber_stone():
    m=part('FossilAmber')
    m.ball((0,0,0),(13,9.5,12.6),amber,n=18,k=12,power=.86,gradient=.3)
    m.ball((-1,-3.6,1),(9.6,6.9,9.2),'FFC65C',n=16,k=10,gradient=.25)
    # A leafhopper sealed near the face.
    m.ball((-.6,-10.6,1.2),(1.7,.7,3.6),'5A3524',(0,24,0),n=10,k=7); m.ball((-2.3,-10.7,4.8),(1.5,.7,1.4),'5A3524',n=9,k=6)
    for t in pair: m.leaf((-.6,-10.9,2.4),(-.6+t*5.4,-11,-1.2),1.6,'FFE9B0',.1,(0,-1,0)); 
    for i in range(3):
        for t in pair: m.rod((-.6,-10.6,2-i*1.5),(-.6+t*3.8,-10.9,3.4-i*2.6),.25,'5A3524',5)
    m.ball((-5.6,-8.2,7),(1.4,.8,3),'FFF6D8',(0,30,0),n=8,k=6)
    m.rings([(-12.5,11,9),(-10,13,10),(-7.6,9,7)],['7E6148',rock2,rock],12,smooth=False); return m

# ---------------------------------------------------------------- plush toys and displays on the finished floor
def eyes(m,x,y,z,s):
    for t in pair:
        m.ball((t*x,y,z),(s,s*.5,s*1.2),ink,n=12,k=8); m.ball((t*x-s*.3,y-s*.42,z+s*.45),(s*.32,s*.2,s*.36),milk,n=7,k=5)
        m.ball((t*x*1.6,y+s*.3,z-s*1.5),(s*1.05,s*.4,s*.6),pink,n=10,k=6)
def smile(m,z,y,w=3.4): m.tube([(-w,y+.3,z+1.2),(-w*.5,y,z),(0,y-.1,z-.4),(w*.5,y,z),(w,y+.3,z+1.2)],.62,ink,6)
def stitch(m,pts,c=cream):
    for a,b in zip(pts[::2],pts[1::2]): m.rod(a,b,.6,c,5)
def plush_apple():
    m=part('PlushApple')
    m.rings([(0,14,13),(2,24,22),(12,36,33),(28,41.5,38),(44,39,35),(56,29,27),(61,17,16),(58,6,6)],['BF2F3C','CF3843','E24A4A','EC5650','F0625A','F47466','E8584F','A93338'],32,detail=lambda v,a,j:(v.x*(1+.03*cos(5*a)),v.y*(1+.03*cos(5*a)),v.z))
    m.tube([(0,0,56),(1,0,68),(5,0,77)],[4.4,4,4.6],wood,10); m.leaf((2,0,67),(31,-3,76),9.5,'7DBE55',.35,(0,-1,.7),8); m.leaf((1,0,67),(-22,2,75),7.4,'65A848',.35,(0,-1,.7),8)
    eyes(m,11.5,-36,34,4.2); smile(m,25,-37.6)
    for t in pair: m.pill((t*13,-24,4),(t*15,-37,5),7.4,'D9434A',n=14,k=9); m.pill((t*37,-9,29),(t*46,-13,23),6.2,'D9434A',n=12,k=8)
    m.ball((-21,-25,48),(5,2.4,7.5),'FFC9B4',(0,28,0),n=10,k=7); return m
def apple_shape(m,p,s=1,c='EC4B3F'):
    x,y,z=p; m.rings([(-12*s,4*s,4*s),(-9*s,11*s,11*s),(1*s,14.6*s,14.6*s),(9*s,12*s,12*s),(12*s,6*s,6*s),(10*s,1.5*s,1.5*s)],[tint(c,.72),tint(c,.9),c,tint(c,1.12),tint(c,1.2),wood],14,p)
    m.rod((x,y,z+9*s),(x+2*s,y,z+18*s),1.1*s,wood,6); m.leaf((x,y,z+13*s),(x+12*s,y-3*s,z+17*s),3.6*s,'78B93E',.3)
def apple_basket():
    m=part('AppleBasket')
    m.rings([(0,27,25),(4,29,27),(34,38,35),(38,40,37),(41,40,37),(41,35,32),(34,34,31)],[walnut,oak,maple,maple,pine,oak,walnut],32)
    for j in range(4):
        z=7+j*8; r=29.6+j*2.4
        for i in range(24): a=tau*(i+.5*(j%2))/24; m.ball((r*cos(a),r*.925*sin(a),z),(4.4,4.4,3.8),(maple,pine)[(i+j)%2],n=8,k=6)
    m.hoop((0,0,40),(39,36),2.6,oak,n=36,k=8)
    for i,(x,y,z,c) in enumerate([(-18,-12,44,'EC4B3F'),(10,-17,44,'F26F45'),(22,7,44,'EC4B3F'),(-5,14,44,'EC4B3F'),(-24,11,43,'B7D05A'),(1,-2,57,'EC4B3F')]): apple_shape(m,(x,y,z),1.02,c)
    m.tube([(39*cos(pi*i/14),0,38+45*sin(pi*i/14)) for i in range(15)],[2.7]*15,[(maple,oak)[i%2] for i in range(15)],10)
    for t in pair: m.ball((32+t*8,-7,62+t),(8,3.4,5.6),berry,(0,t*20,0),n=12,k=8)
    m.ball((32,-9,62),3.6,honey,n=10,k=7); return m
def apple_cart():
    m=part('AppleCart')
    box(m,(6,0,36),(136,58,7),oak,2)
    for t in pair:
        box(m,(6,t*29,48),(136,5,22),maple,1.6); box(m,(6,t*32,48),(128,2,4),cream,.7); box(m,(6+t*67,0,48),(5,60,22),maple,1.6)
        for x in (-44,50): box(m,(x,t*32,46),(6,3,28),oak,1)
    for t in pair:
        m.hoop((-28,t*38,24),21.5,3,wood,(90,0,0),30,8); m.hoop((-28,t*38,24),17,1.3,honey,(90,0,0),26,6)
        for i in range(4): a=pi*i/4; m.rod((-28-20*cos(a),t*38,24-20*sin(a)),(-28+20*cos(a),t*38,24+20*sin(a)),1.6,maple,8)
        m.ball((-28,t*41,24),(5,3,5),honey,n=12,k=7); box(m,(58,t*22,16),(7,7,33),oak,1.4)
        m.tube([(70,t*20,38),(82,t*20,47),(93,t*20,53)],[3,2.8,3],oak,9)
    m.rod((93,-22,53),(93,22,53),2.7,wood,10); m.rod((-28,-38,24),(-28,38,24),2.4,wood,8)
    k=0
    for j,(n,z) in enumerate(((5,57),(4,72),(2,86))):
        for r in ((-14,14) if j<2 else (0,)):
            for i in range(n): apple_shape(m,(6+(i-(n-1)/2)*25.5,r*(1-.3*j),z),1,('EC4B3F','F26F45','EC4B3F','B7D05A')[k%4]); k+=1
    m.rod((-50,24,45),(-50,24,120),2.6,wood,9); box(m,(-50,21,118),(38,4,24),cream,2); apple_shape(m,(-50,17,116),.62)
    return m
def plush_koi():
    m=part('PlushKoi')
    b=Shape('b'); rows=[(-34,5,7),(-31,16,17),(-20,24,25),(-4,27,28),(14,22,24),(28,13,16),(36,7,9)]
    b.rings([(z,y,x) for z,x,y in rows],milk,30)
    for i,v in enumerate(b.vertices):
        for cx,cy,cz,r in ((-14,-9,-12,15),(-17,10,10,13),(-8,20,-20,9)):
            if (v.x-cx)**2+(v.y-cy)**2+(v.z-cz)**2<r*r: b.colors[i]=lin('F2683C')
        if v.x>14: b.colors[i]=lin('FFF9EE')
    turn=(0,90,62); m.place(b,(0,0,28),turn); q=rot((0,0,62))
    at=lambda x,y,z:tuple(q@Vector((x,y,z))+Vector((0,0,28)))
    for t in pair:
        m.ball(at(-26,t*17,5),(4.2,4.2,5),ink,n=12,k=8); m.ball(at(-28.4,t*19.4,7),(1.4,1.4,1.7),milk,n=7,k=5); m.ball(at(-24,t*21,-3),(3.6,3.6,2.4),pink,n=9,k=6)
        m.pill(at(-6,t*24,-12),at(10,t*36,-21),7,'FF9A5E',4,n=12,k=8); m.pill(at(33,0,2),at(46,t*4,2+t*16),7,'FF9A5E',4.4,n=12,k=8)
        m.tube([at(-34,t*6,-6),at(-37,t*9,-8),at(-37,t*10,-11)],1.3,'FF9A5E',7)
    m.pill(at(-8,0,27),at(12,0,31),7,'FF9A5E',3.6,n=12,k=8); m.ball(at(-36,0,-1),(3.4,3.4,2.6),pink,n=10,k=7); return m
def plush_whale():
    m=part('PlushWhale'); blue='5FA9D6'
    b=Shape('b'); b.rings([(-60,8,8),(-56,24,22),(-42,36,34),(-18,40,37),(10,33,31),(34,20,20),(52,11,12),(62,7,8)][::1],blue,34)
    for i,v in enumerate(b.vertices):
        if v.x>9+max(0,(v.z-10)*.12): b.colors[i]=lin('F6F1E2')
        elif v.x<-24: b.colors[i]=lin('75B9E0')
    # local z runs from the nose at the left to the tail, local x points down
    for i,v in enumerate(b.vertices):
        if v.z>10: v.x-=(v.z-10)**2*.0085
    m.place(b,(-10,0,37),(0,90,0))
    for t in pair:
        m.pill((50,0,58),(66,t*24,66),9,blue,6,n=14,k=9); m.pill((-20,t*34,22),(2,t*42,7),8.4,'4F97C6',5,n=14,k=9)
        m.ball((-47,t*34,42),(4.4,3.4,5.4),ink,n=12,k=8); m.ball((-48.6,t*37,44.6),(1.5,1,1.8),milk,n=7,k=5); m.ball((-40,t*37.2,33),(4.8,2.4,3.2),pink,n=9,k=6)
    for y in range(-3,4): m.tube([(-66+abs(y)*1.6,y*6.4,28),(-58,y*7.2,13),(-42,y*7,4.6)],.8,'CFE0E4',6)
    m.tube([(-16,0,74),(-16,0,84),(-22,0,92),(-30,0,91)],[3,3,3.2,3.6],'BDEBF5',9); m.tube([(-16,0,80),(-11,0,92),(-3,0,92)],[3,3.2,3.6],'BDEBF5',9); return m
def fish_bowl():
    m=part('FishBowl')
    disc(m,0,0,3,33,6,wood); disc(m,0,0,38,34,6,maple); 
    for i in range(3): a=tau*i/3+.5; m.rod((25*cos(a),25*sin(a),4),(19*cos(a),19*sin(a),36),4,oak,10)
    # Painted water with an open top; the koi swims at the surface.
    m.rings([(41,18,18),(44,27,27),(56,36,36),(68,37,37),(78,33,33)],['2C87AB','3A9EBE','58BCD2','7DD5DE','9DE6E6'],36)
    m.rings([(78,33,33),(84,30,30),(88,32,32),(90,32,32),(90,29.5,29.5),(84,28,28),(80,29,29)],['CFF5F2','E6FFFA',milk,milk,milk,'CFF5F2','6CCBD8'],36)
    for i,(a,z,s) in enumerate([(-2.2,58,2.6),(-2,64,1.8),(-.9,55,2.2),(-1,70,2.8),(-1.6,72,1.6)]): r=36.6; m.ball((r*cos(a),r*sin(a),z),(s,s*.6,s),'E6FFFA',n=8,k=6)
    for a,h,c in ((-2.5,20,mint),(-.55,17,'3FA56F'),(-2.75,14,'3FA56F')): m.tube([(35*cos(a+.05*sin(t)),35*sin(a+.05*sin(t)),50+t*h/5) for t in range(6)],[1.8,1.8,1.7,1.4,1,.4],c,7)
    f=Shape('f'); f.ball((0,0,0),(9,3.4,6),'FF8443',n=16,k=9); f.ball((-5,-3,1),(1.5,.8,1.6),ink,n=8,k=6); f.ball((-1,-2.8,-2),(4,1,2.4),'FFD9A0',n=10,k=6)
    for t in pair: f.pill((8,0,0),(14,0,t*5),2.4,'FFAE5E',1.4,n=9,k=6)
    f.pill((-1,0,5),(4,0,8),2,'FFAE5E',1.2,n=8,k=6); m.place(f,(2,-37,62),(0,-6,3))
    for i in range(7): a=i*2.4; m.ball((24*cos(a),24*sin(a),43),(5,4.6,3.6),(pink,cream,aqua)[i%3],n=8,k=6)
    glint(m,-19,-29.6,70,9,milk); return m
def dino_body(m,c,belly):
    m.ball((0,2,27),(23,21,26),c,n=26,k=16); m.ball((0,-6,25),(17,15,21),belly,n=22,k=13)
def plush_rex():
    m=part('PlushRex'); c='7DBB5E'; d='5A9A4B'
    dino_body(m,c,'FFF0C4')
    for t in pair: m.pill((t*15,-8,6),(t*17,-25,7),8.2,d,n=16,k=10); m.pill((t*19,-9,34),(t*22,-20,31),4.4,c,n=12,k=8)
    for t in pair:
        for j in pair: m.ball((t*17+j*3.4,-33.5,6),(1.8,1.4,2),cream,n=7,k=5)
    m.tube([(0,14,16),(4,28,10),(12,38,9),(20,42,13)],[15,10,6,2.6],c,14)
    m.ball((0,-3,63),(25,23,21),c,n=28,k=16); m.ball((0,-19,57),(18,12,12),tint(c,1.14),n=22,k=12)
    eyes(m,14.4,-22.4,67,3.8); smile(m,54,-31,6)
    for t in pair: m.ball((t*4,-30,61),(1.1,.7,1.1),d,n=7,k=5); m.rings([(0,2,1.6),(4.6,.4,.4)],milk,8,(t*5,-30.4,53.4),(180,0,0))
    for y,z,s in ((-10,86,5),(4,85,6),(17,76,6.4),(21,60,6),(23,44,5.4)): m.ball((0,y,z),(2.6,s,s),'F2A33A',n=12,k=8)
    return m
def plush_longneck():
    m=part('PlushLongneck'); c='6CB7B5'; d='4B9896'
    m.ball((8,0,34),(40,27,25),c,n=28,k=16); m.ball((6,0,27),(33,24,19),'E9F3D6',n=24,k=13)
    for t in pair:
        for x in (-16,32): m.pill((x,t*16,8),(x,t*15,26),10.4,d,n=16,k=10); 
        for x in (-16,32):
            for j in range(3): m.ball((x-7+0*j,t*16+(j-1)*5,5),(3,2,2.8),cream,n=7,k=5)
    m.tube([(-18,0,42),(-34,0,58),(-43,0,78),(-46,0,98)],[18,13.5,10.5,10],c,20)
    m.ball((-52,0,110),(20,16,14.6),c,n=24,k=14); m.ball((-64,0,106),(11,12.6,9.6),tint(c,1.16),n=18,k=11)
    for t in pair:
        m.ball((-57,t*14.4,113),(3.4,2.2,4),ink,n=11,k=8); m.ball((-59,t*15.9,115),(1.2,.8,1.3),milk,n=7,k=5); m.ball((-54,t*15,106),(3.6,1.8,2.3),pink,n=9,k=6); m.ball((-73,t*4,109),(1,1,1.1),d,n=6,k=5)
    m.tube([(38,0,34),(58,0,26),(74,3,22),(87,10,26)],[17,10,6,2.6],c,16)
    for x,y,z,s in ((0,-22,46,5),(18,-20,50,6.5),(30,-22,40,4),(4,21,48,6),(24,20,47,5)): m.ball((x,y,z),(s,2.4,s*.9),'F6C65B',(24 if y<0 else -24,0,0),n=12,k=7)
    m.hoop((-41,0,74),(12.4,12.4),2.6,berry,(0,-22,0),24,8); m.ball((-51,-7,69),(6,3,4.6),berry,(0,0,60),n=10,k=7); m.ball((-51,7,69),(6,3,4.6),berry,(0,0,-60),n=10,k=7); return m
def horn_skull():
    m=part('HornSkull')
    m.rings([(0,86,74),(4,90,78),(14,90,78),(18,84,72)],[walnut,oak,maple,pine],8,r=(0,0,22.5),smooth=False); m.rings([(17,76,64),(20,74,62)],['E3C58C','F0D9A6'],28)
    for x,y in ((-14,-4),(14,-4)): m.rod((x,y+20,18),(x*.8,y+22,58),3.4,ink,9)
    z=66
    # Frill, brow, beak and jaw.
    f=Shape('f'); f.rings([(-4,42,30),(-2,50,38),(2,51,39),(5,44,32),(6,24,18)],[bone2,bone2,bone,bone,bone],36,detail=lambda v,a,j:(v.x*(1+.035*cos(a*12)),v.y*(1+.035*cos(a*12)),v.z))
    m.place(f,(0,30,z+26),(68,0,0))
    for i in range(11): a=pi*(i/10*1.24-.12); m.ball((53*cos(a),32-13*sin(a),z+26+38*sin(a)),(5.4,4.6,5.4),bone2,n=9,k=6)
    for t in pair: m.ball((t*23,23,z+39),(10,4.4,12),'C7A06D',(-20,t*16,0),n=14,k=9)
    m.ball((0,2,z+8),(25,27,22),bone,n=26,k=15); m.ball((0,-24,z-2),(16,24,16),bone,n=22,k=13); m.ball((0,-43,z-8),(8.6,11,12.6),bone2,(24,0,0),n=16,k=10)
    for t in pair:
        m.ball((t*18.6,-11,z+9),(7.6,8.6,9.4),'5A3B32',n=16,k=10); m.ball((t*12.6,-34,z-4),(2.6,5,3),'C7A06D',n=12,k=8)
        m.tube([(t*15,-6,z+22),(t*25,-20,z+40),(t*33,-36,z+58),(t*36,-46,z+78)],[8.6,7,4.4,.8],['C79A62','D9B27C','F0D9A6','FFFAEA'],14)
        m.pill((t*17,8,z-20),(t*7,-34,z-24),5.4,bone2,6,n=12,k=8); m.ball((t*26,10,z-4),(7,9,10),bone2,n=12,k=8)
        for i in range(5): m.rings([(0,1.8,2.2),(6,1.2,1.4)],milk,8,(t*(15-i*1.4),-4-i*6,z-17),(180,0,0))
    m.tube([(0,-33,z+9),(0,-42,z+20),(0,-50,z+31)],[7,4.6,.8],['C79A62','E3C58C','FFFAEA'],12)
    box(m,(0,-68,24),(44,4,14),honey,1.5,(-28,0,0)); return m

# ---------------------------------------------------------------- the great skeleton, origin at the centre of the platform top
def longneck():
    m=part('FossilLongneck'); c=bone
    P=[(-405,0,262),(-385,0,276),(-345,0,284),(-300,0,274),(-255,0,250),(-205,0,222),(-150,0,206),(-90,0,212),(-30,0,220),(30,0,216),(85,0,204),(140,0,184),(200,0,156),(260,0,130),(320,14,112),(375,36,104),(418,62,108)]
    pts=[]
    for a,b,d,e in zip([P[0]]+P,P,P[1:],P[2:]+[P[-1]]):
        a,b,d,e=map(Vector,(a,b,d,e))
        for i in range(4):
            t=i/4; pts.append(.5*((2*b)+(d-a)*t+(2*a-5*b+4*d-e)*t*t+(3*b-a-3*d+e)*t**3))
    n=len(pts)
    size=lambda x:6+11*max(0,1-abs(x+20)/330)
    m.tube(pts,[size(p.x)*.6 for p in pts],bone2,8)
    for i,p in enumerate(pts):
        s=size(p.x); d=(pts[min(i+1,n-1)]-pts[max(i-1,0)]).normalized(); q=d.to_track_quat('X','Z')
        m.ball(p,(s*.72,s,s*.95),c,q,n=10,k=7)
        if i%1==0: m.pill(p+Vector((0,0,s*.6)),p+q@Vector((s*.5,0,s*1.9)),s*.34,c,s*.2,n=7,k=5)
        if s>9 and i%2==0:
            for t in pair: m.pill(p,p+q@Vector((0,t*s*1.7,s*.3)),s*.3,bone2,n=7,k=5)
    for i in range(11):       # ribs
        x=-150+i*17.5; j=min(range(n),key=lambda k:abs(pts[k].x-x)); z=pts[j].z; g=1-.55*abs(i-4.4)/6
        for t in pair: m.tube([(x,0,z-2),(x+3,t*34*g,z-10),(x+8,t*52*g,z-48*g),(x+13,t*45*g,z-88*g),(x+16,t*22*g,z-112*g)],[4.4,5,4.8,4,2.8],c,8)
    m.tube([(-140,0,112),(-90,0,102),(-30,0,108)],[5,6.4,4],bone2,8)
    def leg(x,z,t,w,front):
        a=(x,t*w,z); k=(x+(-14 if front else -20),t*(w+7),z*.5); h=(x+(4 if front else 10),t*(w+7),17); 
        m.tube([a,k],[10,8],c,10); 
        for p,r in ((a,14),(k,12.4),(h,10.6)): m.ball(p,r,c,n=14,k=9)
        for o in pair: m.tube([Vector(k)+Vector((o*3.4,0,0)),Vector(h)+Vector((o*3.4,0,0))],[5.2,5],bone2,8)
        for u in range(4): v=-26+u*17; m.pill((h[0]-6,h[1]+v*.4,11),(h[0]-26,h[1]+v*.62,5),4.6,c,n=9,k=6); m.ball((h[0]-32,h[1]+v*.7,4.4),(4.6,3,3.6),bone2,n=8,k=5)
    for t in pair:
        leg(-128,150,t,46,True); leg(72,168,t,40,False)
        m.pill((-150,t*40,196),(-122,t*48,150),9,c,14,n=14,k=9); m.pill((40,t*20,202),(104,t*30,192),10,c,15,n=14,k=9); m.pill((78,t*30,170),(118,t*18,134),6,bone2,n=10,k=7)
    # Skull with a gentle grin, facing left.
    z=262; x=-420
    m.ball((x+6,0,z+7),(27,17,19),c,n=20,k=12); m.ball((x-20,0,z-1),(24,14,12.6),c,n=18,k=11); m.pill((x+14,0,z-14),(x-34,0,z-17),6,bone2,10,n=12,k=8)
    for t in pair:
        m.ball((x+2,t*14.6,z+10),(8,4.6,8.6),'5A3B32',n=14,k=9); m.ball((x-12,t*8,z+12),(4,3.6,3),'5A3B32',n=10,k=7)
        for i in range(6): m.rings([(0,1.9,1.9),(6.4,1.1,1.1)],milk,7,(x-38+i*7,t*(8+i*.7),z-6),(180,0,0))
    # Museum supports.
    for px,pz in ((-300,262),(-60,205),(230,134)):
        m.rod((px,0,0),(px,0,pz),3.4,ink,10); m.rings([(0,18,18),(4,16,16),(7,5,5)],ink,20,(px,0,0))
    return m

FOSSILS=[ammonite,trilobite,fossil_fish,fossil_leaf,tooth,track,egg,amber_stone]
TOYS=[plush_apple,apple_basket,apple_cart,plush_koi,plush_whale,fish_bowl,plush_rex,plush_longneck,horn_skull]
TILES=dict(SM_AppleCart=(2,1),SM_PlushWhale=(2,1),SM_PlushLongneck=(2,1),SM_HornSkull=(2,2))
def floored(f):
    def go():
        m=f(); v=[Vector(p) for p in m.vertices]; low=min(p.z for p in v); assert abs(low)<6,(m.name,low)
        for p in v: p.z-=low
        m.vertices=v; w,h=TILES.get(m.name,(1,1))
        hi=[max(abs(p[i]) for p in v) for i in (0,1)]; assert hi[0]<=50*w and hi[1]<=50*h,(m.name,hi)
        assert max(p.z for p in v)<209; return m
    return go
PROPS=[(f,'Object/Collectible') for f in FOSSILS]+[(floored(f),'Object/Furniture') for f in TOYS]+[(longneck,'Object/Building/Interiors')]
def bounds(m): return [(round(min(p[i] for p in m.vertices),1),round(max(p[i] for p in m.vertices),1)) for i in range(3)]

def sheet(folder,fast,gpu):
    from studio import studio,render
    for name,made,span,z in (('Fossils',[f() for f in FOSSILS],210,0),('Plush',[floored(f)() for f in TOYS],620,55),('Longneck',[longneck()],1000,150)):
        reset(); n=len(made); 
        for i,m in enumerate(made):
            print(m.name,bounds(m),len(m.faces))
            o=m.object(bpy.context.scene.collection)
            if name=='Fossils': o.location=((i%4-1.5)*48,(.5-i//4)*62,12)
            elif name=='Plush':
                x,y=[(-240,150),(-110,150),(60,150),(230,150),(-190,-20),(-20,-20),(260,-20),(-150,-215),(110,-215)][i]; o.location=(x,y,0)
        g=Shape('g'); g.box((0,0,-8),(9000,9000,16),{'Fossils':'B8D8C6','Plush':'F3D9B2','Longneck':'E9CFA0'}[name]); g.object(bpy.context.scene.collection)
        studio((0,0,z),span,(.14,-1,.62) if name!='Longneck' else (.2,-1,.3),(960,640) if fast else (1920,1280),16 if fast else 64); gpu(); render(folder/(name+'.png'))
