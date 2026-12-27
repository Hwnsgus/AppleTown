"""Rounded oak-framed cottages, a coffee window and furniture for the village lanes."""
from meshkit import *
from garden import bloom

timber='80422d'
wood='a45f3e'
edge='6c3a2d'
light='fff1cb'
honey='f0af41'
sun='ffdc80'
glow='ffed9e'
glass='6bc5cb'
teal='25807a'
sage='65ac84'
navy='335477'
coral='e3654a'
rock='908376'
cream='ffe4b8'
pair=(-1,1)

def gable(b,y,depth,width,low,peak,c):
    pts=[(-width,low),(width,low),(0,peak)]
    b.mesh([(x,y+i*depth/2,z) for i in pair for x,z in pts],
           [(0,1,2),(3,4,5),(0,1,4,3),(1,2,5,4),(2,0,3,5)],c,False)

def arch(b,x,y,z,w,h,depth,clr):
    r=w/2
    pts=[(-r,0),(r,0)]+[(r*cos(pi*i/16),h-r+r*sin(pi*i/16)) for i in range(17)]
    n=len(pts)
    vs=[(x+xx,y+i*depth/2,z+zz) for i in pair for xx,zz in pts]
    fs=[tuple(range(n)),tuple(reversed(range(n,n*2)))]
    for j in range(n): fs.append((j,(j+1)%n,(j+1)%n+n,j+n))
    b.mesh(vs,fs,clr,False)

def porthole(b,p,r):
    x,y,z=p
    b.rod((x,y,z),(x,y-10,z),r,timber,28)
    b.rod((x,y-11,z),(x,y-15,z),r-5,glass,26)
    b.hoop((x,y-15,z),r-4,3.5,light,(90,0,0))
    for i in pair:
        b.box((x,y-17,z),(r*1.78 if i==1 else 5,5,r*1.78 if i==-1 else 5),light,bevel=1.5)

def door(b,x,y,z,c,large=False):
    w=107 if large else 96
    h=181
    arch(b,x,y,z,w+26,h+14,14,edge)
    arch(b,x,y-9,z,w+14,h+8,12,light)
    arch(b,x,y-16,z,w,h,11,c)
    for i in range(-3,4):
        dx=i*w/8
        height=h-w/2+sqrt((w/2)**2-dx*dx)-3
        b.box((x+dx,y-22,z+height/2),(1.6,1.7,height),tint(c,.68))
    b.box((x,y-23,z+24),(w-4,5,10),tint(c,1.14),bevel=2)
    b.box((x,y-23,z+95),(w-4,5,8),tint(c,1.14),bevel=2)
    porthole(b,(x,y-20,z+134),29)
    b.rod((x+w*.31,y-20,z+75),(x+w*.31,y-31,z+75),8,edge)
    b.ball((x+w*.31,y-33,z+75),7.1,honey,n=12,k=7)
    b.box((x,y-27,z+65),(34,5,14),edge,bevel=2)
    b.box((x,y-30,z+67),(33,4,6),honey,bevel=1)
    b.box((x,y-21,z*.5),(w+55,58,z),rock,bevel=6)
    b.box((x,y-51,z*.21),(w+72,58,z*.5),'c5b395',bevel=3)

def window(b,x,y,z,w=75,h=90,box=True):
    b.box((x,y,z),(w+14,12,h+14),edge,bevel=4)
    b.box((x,y-8,z),(w+4,8,h+4),light,bevel=3)
    b.box((x,y-13,z),(w-9,5,h-10),glass,bevel=2)
    b.box((x,y-16,z+3),(w,4.5,5),light,bevel=1)
    b.box((x,y-16,z),(5,4.5,h),light,bevel=1)
    for i in pair:
        b.box((x+i*w*.22,y-16,z+h*.19),(4,2,h*.24),'bae4da',(0,26,0))
    b.box((x,y-9,z-h/2-9),(w+24,30,10),wood,bevel=3)
    if box:
        b.box((x,y-22,z-h/2+1),(w+13,27,23),wood,bevel=3)
        b.box((x,y-24,z-h/2+9),(w+18,29,6),honey,bevel=2)
        for i in range(5):
            u=x+(i-2)*w*.197
            b.ball((u,y-23,z-h/2+16),(12,11,9),'54a557',n=8,k=5)
            bloom(b,(u,y-32,z-h/2+23+i%2*5),8.4,light if i%2 else coral,(60,0,11*i))

def roof(b,c,ridge=424):
    run=254; fall=ridge-222
    length=sqrt(run**2+fall**2)
    angle=math.degrees(math.atan2(fall,run))
    for i in pair:
        r=(0,i*angle,0)
        b.box((i*run/2,0,222+fall/2),(length+12,393,27),tint(c,.66),r,7)
        for j in range(7):
            t=(j+.52)/7
            center=Vector((i*run*t,0,ridge-fall*t))
            for k in range(9):
                dx=(-1)**j*1.8
                p=center+rot(r)@Vector((0,(k-4)*43+dx,16))
                b.box(p,(length/7+6,43.8,17),tint(c,1.06-((k*k+j*3)%7)*.042),(0,i*(angle-5),0),5)
        for y in pair:
            b.box((i*run/2,y*197,221+fall/2),(length+24,19,26),timber,r,6)
            b.box((i*run/2,y*206,228+fall/2),(length+23,8,16),light,r,3)
        b.box((i*254,0,222),(22,410,28),timber,bevel=7)
    b.rod((0,-198,435),(0,-217,435),13,timber,12)
    b.rod((0,-216,435),(0,-221,435),8,honey,8)
    for j in range(10):
        b.rod((0,-207+j*41,442),(0,-164+j*41,442),17,tint(c,1.17-j%2*.16),12)
    b.box((118,74,393),(53,59,143),wood,bevel=5)
    b.box((118,74,459),(68,75,21),timber,bevel=5)
    b.box((118,74,472),(64,74,15),coral,bevel=4)
    b.box((118,74,480),(43,55,4),edge,bevel=1)
    for z in [360,388,416,444]:
        b.box((118+9*(1 if z%8 else -1),44,z),(24,3,9),timber,bevel=1)

def house(cafe, colors=None):
    b=Shape('SM_Cafe' if cafe else 'SM_Cottage')
    base='ffdc98' if cafe else 'fff2c8'
    roofcolor='d95739' if cafe else '288c94'
    doorcolor,awning=coral,teal
    if colors:
        base,roofcolor,doorcolor,awning=colors
    b.box((0,0,120),(430,322,244),base,bevel=10)
    gable(b,0,322,215,226,417,base)
    b.box((0,0,23),(437,330,45),rock,bevel=6)
    for i in pair:
        b.box((i*207,0,123),(21,335,245),wood,bevel=5)
        b.box((0,i*163,230),(434,18,20),timber,bevel=4)
        b.box((0,i*163,47),(427,15,13),wood,bevel=3)
        b.box((i*140,-167,291),(168,15,16),wood,(0,i*41,0),4)
        b.box((i*87,-168,275),(14,15,81),wood,bevel=4)
        panel=Shape('side')
        window(panel,0,0,0,100,98,False)
        b.place(panel,(i*215,0,135),(0,0,i*90))
    roof(b,roofcolor)
    if cafe:
        door(b,113,-162,15,'357971')
        window(b,-81,-161,144,181,99,False)
        b.box((-81,-164,213),(202,22,20),timber,bevel=5)
        for j in range(9):
            x=-81+(j-4)*23
            c=coral if j%2==0 else light
            b.box((x,-202,196),(23.7,82,10),c,(18,0,0),bevel=2)
            b.box((x,-240,177),(23,9,20),c,bevel=3)
            b.rod((x,-236,169),(x,-246,169),11.5,c,14)
        b.box((-81,-191,86),(218,70,13),wood,bevel=5)
        for i in pair:
            b.box((-81+i*84,-212,41),(13,14,86),timber,bevel=4)
        b.rod((0,-162,304),(0,-177,304),62,teal,32)
        b.hoop((0,-178,304),60,4,honey,(90,0,0),n=36)
        b.hoop((26,-185,303),13,5,cream,(90,0,0))
        b.rings([(277,8,6),(280,18,9),(298,26,10),(315,26,11)],light,20,p=(0,-183,0))
        b.box((0,-185,277),(67,13,5),light,bevel=2)
        for i in [-12,5]:
            b.tube([(i,-181,320),(i+5,-181,327),(i-2,-181,334),(i+2,-181,344)],2.6,light,8)
        for x in [-148,-100,-52]:
            b.rod((x,-203,92),(x,-203,112),10,cream,14)
            b.hoop((x+10,-203,103),6,2,cream,(90,0,0),n=12)
            b.rod((x,-203,111),(x,-203,113),8,edge,14)
    else:
        door(b,0,-162,18,doorcolor)
        porthole(b,(0,-164,305),47)
        for i in pair:
            window(b,128*i,-161,138)
            b.box((i*150,-165,56),(51,6,17),wood,bevel=2)
        b.box((0,-190,218),(158,62,18),awning,(12,0,0),bevel=6)
    return b

def mill():
    b=Shape('SM_Acorn')
    b.rings([(0,206,181),(25,210,187),(40,206,184),(208,181,167),(228,189,169)],
            [rock,rock,'f8c589','ffdfac',cream],32)
    b.rings([(212,227,201),(224,239,217),(235,232,209),(304,155,153),(371,81,80),(417,22,22)],
            [edge,'a55337','de813f','fcbf4f','eb963c','bb5a36'],36)
    for i,(h,r) in enumerate([(216,233),(264,191),(309,146),(355,98)]):
        b.hoop((0,0,h),(r,.93*r),10,'c96532' if i==0 else 'e68a34',n=36)
    for j in range(16):
        a=tau*j/16
        b.tube([(235*cos(a),214*sin(a),228),(153*cos(a),145*sin(a),313),(20*cos(a),20*sin(a),412)],
               [6.5,6,4.4],'f3a043',8)
    b.rod((0,0,403),(0,0,458),12,wood)
    b.ball((0,0,425),22,teal)
    b.leaf((0,0,451),(84,-3,463),26,'76b948',.8,(0,-1,.25))
    b.leaf((0,0,452),(-57,-5,481),19,'489d59',.64,(0,-1,.25))
    door(b,0,-179,15,teal)
    for j in [-2,-1,1,2]:
        a=j*.91
        panel=Shape('panel')
        window(panel,0,0,0,76,87)
        b.place(panel,(193*sin(a),-178*cos(a),130),(0,0,math.degrees(a)))
    return b

def fence():
    b=Shape('SM_Fence')
    for i in range(5):
        x=i*28-56
        b.box((x,0,35),(19,9,75),'ffe6ac',bevel=3)
        b.rod((x,-4,72),(x,4,72),9.5,light,10)
        for z in [20,58]:
            b.ball((x,-5.4,z),1.4,wood,n=8,k=4)
    for z in [20,58]:
        b.box((0,6,z),(140,9,14),'d9a461',bevel=2)
    return b

def bench():
    b=Shape('SM_Bench')
    for i in pair:
        x=i*67
        for s in pair:
            b.box((x,s*23,23),(9,10,49),teal,bevel=2)
        b.box((x,29,70),(9,10,61),teal,(-12,0,0),bevel=3)
        b.box((x,0,40),(12,66,9),timber,bevel=3)
    for j in range(4):
        b.box((0,-22.5+j*15,47),(174,14,6),['c37e49','dc9757'][j%2],bevel=2)
    for j in range(2):
        b.box((0,24+j*4,69+j*18),(171,7,16),['c37e49','dc9757'][j%2],(-12,0,0),bevel=2.5)
    return b

def mail():
    b=Shape('SM_Post')
    b.rod((0,0,0),(0,0,100),8,wood)
    b.box((0,0,90),(46,67,9),edge,bevel=3)
    arch(b,0,0,94,46,49,61,coral)
    arch(b,0,-31,96,40,44,4,'b94339')
    b.box((0,-34,123),(29,4,6),edge,bevel=1.5)
    b.box((0,-35,128),(33,6,4),sun,bevel=1.5)
    b.box((25,5,140),(5,5,49),teal,bevel=2)
    b.box((25,-3,160),(6,17,12),honey,bevel=1.5)
    b.rod((22,5,116),(28,5,116),4.7,honey)
    return b

def lantern():
    b=Shape('SM_Lamp')
    b.rings([(0,21,21),(8,21,21),(11,15,15),(35,14,14),(48,7,7),(173,6,6),(184,10,10),
             (188,23,23),(193,25,25)],['255253','245557',teal,teal,'2d6266','2d6266',honey,'295451',teal],12)
    b.rings([(193,17,17),(241,25,25)],[honey,glow],8)
    for i in range(4):
        t=i*pi/2+pi/4
        b.rod((cos(t)*18,sin(t)*18,192),(cos(t)*26,sin(t)*26,243),2.3,'285250',8)
    b.rings([(239,32,32),(244,33,33),(265,7,7),(276,3,3)],['234945',teal,'267065',teal],8)
    b.ball((0,0,276),6.8,honey)
    return b

def sign():
    b=Shape('SM_Sign')
    b.box((0,0,51),(12,13,109),timber,bevel=3)
    b.box((0,-8,86),(91,11,34),wood,bevel=4)
    b.box((-10,-14,86),(40,3,6),light,bevel=1)
    for j in pair: b.box((13,-14,86+j*5),(20,3,6),light,(0,j*33,0),bevel=1.4)
    for i in pair: b.ball((i*37,-13,87),2.8,edge,n=8,k=5)
    b.leaf((0,0,103),(26,-1,119),8,'63af4a',.8,(0,-1,1))
    return b

def build():
    return [house(False),house(True),mill(),bench(),fence(),mail(),lantern(),sign()]
