"""A small matching furniture set, with one shared mesh and icon per item."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *

honey='d68b48'
oak='ae6036'
walnut='814332'
gold='f9b73d'
ivory='fff3ce'
spruce='20746f'
mint='87d5bc'

def flower(b,pos,radius,angle,petals=ivory):
    # The inlay is modelled in the local XY plane, so it also fits tilted pillows.
    q=rot(angle)
    for i in range(7):
        a=tau*i/7
        p=Vector(pos)+q@Vector((cos(a),sin(a),0))*(radius*.62)
        b.ball(p,(radius*.45,radius*.24,radius*.122),petals,
               q@Quaternion((0,0,1),a),n=10,k=6)
    b.ball(Vector(pos)+q@Vector((0,0,radius*.1)),(radius*.35,radius*.35,radius*.21),gold,n=12,k=7)

def feet(b,x,y,height):
    for i in (-1,1):
        for j in (-1,1):
            b.rings([(0,4,4),(2,5,5),(5,5,5),(6,4,4),(height-3,6.3,6.3),(height,6.3,6.3)],
                    [walnut,oak,honey,oak,oak,walnut],12,(i*x,j*y,0))

def bed():
    b=Shape('SM_Bed')
    feet(b,38,82,24)
    b.box((0,0,24),(92,182,15),oak,bevel=4)
    b.box((0,0,30),(94,184,8),honey,bevel=3)
    # Arched, painted headboard with turned posts and a daisy rosette.
    b.box((0,85,58),(80,9,69),honey,bevel=3)
    b.ball((0,85,86),(41,5,22),honey,power=.76)
    b.ball((0,80.4,85),(36,2.4,17),spruce,power=.76)
    flower(b,(0,78,88),11,(90,0,0))
    for side in (-1,1):
        b.rod((side*40,85,19),(side*40,85,94),5.3,oak)
        b.rod((side*40,85,84),(side*40,85,93),6.1,honey)
        b.ball((side*40,85,97),6.5,gold,n=12,k=7)
    b.ball((0,-2,43),(44,82,14),ivory,n=28,power=.24)
    b.ball((0,56,61),(34,21,10),'eec899',(-6,0,1),power=.48)
    b.ball((0,56,64),(34,21,10),'fff8e7',(-6,0,1),power=.48)
    # Turned-back blanket, nine squares of patchwork and top stitching.
    b.ball((0,-26,50),(45,61,14),'2c8997',n=32,power=.215)
    for row in range(3):
        for col in range(3):
            x=(col-1)*27
            y=-61+row*29
            light=(row+col)%2==0
            b.ball((x,y,62),(13.35,14.35,4),'70cfbf' if light else '44a5b1',
                   n=16,k=8,power=.38)
            if light:
                flower(b,(x,y,66),9 if row==col==1 else 7,(0,0,0))
            else:
                for sign in (-1,1):
                    b.leaf((x,y-6,66),(x+8*sign,y+5,66.2),3.7,'b0e7c0')
    b.ball((0,23,62),(46,11,7),ivory,n=24,k=8,power=.36)
    b.ball((0,18,68),(44,1.45,1.5),gold,power=.34)
    b.box((0,-85,35),(93,11,26),honey,bevel=4.5)
    b.box((0,-85,46),(95,12,7),oak,bevel=3)
    for side in (-1,1):
        b.ball((side*37,-91,34),(2.3,1,2.3),gold,n=10,k=6)
    return b

def desk():
    b=Shape('SM_Desk')
    for x in (-69,69):
        for y in (-24,24):
            b.box((x,y,35),(10,10,70),oak,bevel=2)
            b.box((x,y,5),(11,11,10),spruce,bevel=2)
        b.box((x,0,26),(9,54,8),honey,bevel=2)
    b.box((0,24,46),(140,8,22),oak,bevel=2)
    b.box((0,0,66),(152,61,14),walnut,bevel=2)
    b.box((49,0,47),(50,60,47),oak,bevel=3)
    for x,z,w,h,color in [(-25,66,92,12,honey),(49,60,44,20,spruce),(49,37,44,20,'419f8f')]:
        b.box((x,-31,z),(w,7,h),color,bevel=2.6)
        b.rod((x,-34,z),(x,-39,z),2.5,walnut)
        b.ball((x,-39,z),(4.1,2.5,4.1),gold,n=12,k=7)
    b.box((0,0,75),(168,75,11),honey,bevel=4)
    b.box((0,0,80),(165,73,4),'edaf62',bevel=1.7)
    # Green writing pad with a letter and a pencil. Staggered hardback books.
    b.box((-11,-5,82.65),(75,47,1.4),spruce,bevel=.65)
    b.box((-14,-4,83.65),(35,29,.7),ivory,(0,0,9))
    for i in range(3):
        b.box((-15-i*.8,-10+i*6,84.1),(18+i*3,1.25,.3),'c58e6c',(0,0,9))
    b.rod((5,-17,85),(13,6,85),1.6,gold,8)
    b.rod((13,6,85),(14,9,85),1,walnut,8)
    for i,color in enumerate(('d45b48','fed04b','32868d')):
        r=(0,0,(-4,6,-9)[i])
        x,y,z=52-i*2,13,85+i*6
        b.box((x,y,z),(41,28,6),color,r,1.3)
        b.box((x,y-1,z),(39,28,3),ivory,r,.5)
    # Pencil cup and a brass reading lamp with a green enamel shade.
    b.rings([(0,7,7),(2,8,8),(15,9,9),(16,8.5,8.5)],['b55342','f28c5a','ffb760','863f35'],14,(59,-17,82))
    for i,c in enumerate(('c80342',spruce,gold)):
        b.rod((57+(i-1)*3,-17,94),(57+(i-1)*8,-17+i,111-i*3),1.8,c,8)
    b.rings([(0,14,14),(2,15,15),(5,12,12),(7,6,6)],[spruce,spruce,'55b4a1',spruce],18,(-61,16,82))
    b.tube([(-61,16,89),(-67,16,112),(-48,13,135)],2.6,'e69b43')
    for p in [(-61,16,89),(-67,16,112),(-48,13,135)]:
        b.ball(p,4.6,spruce,n=12,k=6)
    q=rot((-14,-24,0))
    pos=Vector((-48,13,135))
    b.rings([(-18,18,18),(-16,18,18),(-6,12,12),(0,6,6),(2,4,4)],
            [gold,'24786f','499f87','287762',spruce],20,pos,q)
    b.ball(pos+q@Vector((0,0,-17)),(15,15,4),'ffe89d',q)
    return b

def sofa():
    b=Shape('SM_Sofa')
    feet(b,73,31,19)
    b.box((0,0,18),(169,77,12),oak,bevel=4.5)
    b.ball((0,0,29),(87,41,15),'c65441',power=.265,n=28)
    b.ball((0,30,59),(86,13,41),'c95646',(-6,0,0),power=.35,n=24)
    for s in (-1,1):
        x=s*34
        # Piped seat, softly rounded back cushion and button tufting.
        b.ball((x,-8,44),(34.7,34,11),'ff936b',power=.34,n=20)
        b.ball((x,-41,44),(32,1.4,1.3),'ffd197',power=.44)
        b.ball((x,23,75),(35.6,14,30),'ef745b',(-10,0,0),power=.45,n=22)
        for dx in (-13,13):
            b.ball((x+dx,9,78),(2.7,1.7,2.7),'bb4839',n=10,k=6)
        b.ball((s*78,-2,47),(12.5,41,25),'e86a50',power=.46,n=20)
        b.ball((s*78,-3,65),(13,41,10),'ff9269',power=.45,n=20)
        p=Vector((s*49,-7,70))
        r=(-16,-s*13,s*17)
        q=rot(r)
        b.ball(p,(19,9,19),mint if s<0 else 'ffe5a0',r,power=.53,n=20)
        if s<0:
            flower(b,p+q@Vector((0,-9,0)),12,q@rot((90,0,0)))
        else:
            for x in (-6,0,6):
                b.ball(p+q@Vector((x,-8.2,0)),(1.8,1.5,15.5),'f6ad3c',q,n=10,k=8,power=.72)
    return b

reset()
items=[(bed(),-208,48,224,(.92,-1,.91)),(desk(),-22,65,211,(.5,-1,.5)),
       (sofa(),192,50,218,(.56,-1,.52))]
for model,x,*_ in items:
    export(model,'Object/Furniture',(x,0,0))
save('Furniture')
for model,_,z,span,angle in items:
    reset()
    model.object(bpy.context.scene.collection)
    studio((0,0,z),span,angle,(256,256),24,True)
    render(OUT/'Icons'/('T_'+model.name[3:]+'.png'))
