"""Garden assets for the orchard. The canopy uses layered, colour-graded leaf clusters."""
from meshkit import *

dark='315a47'
bark='965b3c'
bark2='b57848'
butter='ffda63'
light='f5f0c7'

def bloom(ob,p,r,c,turn=(0,0,0),inner='ffbd34'):
    sh=Shape('flower')
    for j in range(5):
        t=tau*j/5
        sh.ball((sin(t)*.54*r,cos(t)*.54*r,0),(.38*r,.55*r,.19*r),c,
                (10,0,-math.degrees(t)),n=7,k=4)
    sh.ball((0,0,r*.22),(.35*r,.35*r,.22*r),inner,n=8,k=4)
    ob.place(sh,p,turn)

def trunk(tree,scale=1):
    ob=Shape('trunk')
    def ripple(v,t,j):
        d=1+(.14 if j<3 else .055)*cos(5*t)+.026*cos(9*t+.6*j)
        return (d*v.x,d*v.y,v.z)
    ob.rings([(-7,51,50),(5,48,49),(19,36,34),(51,31,29,-3,0),(95,28,26,-1,4),(116,25,25,3,0),
              (144,23,20,5,0),(180,12,13,16,2)],['62382e','834834','af663c','ba7043','a55b39','935132','744331','57372d'],22,detail=ripple)
    for side in [-1,1]:
        ob.tube([(0,0,93),(side*34,3,129),(side*49,9,145),(side*65,10,182)],[15,14,11,8],
                [bark,'ae6c44',bark,'72472f'],12)
    for j in range(11):
        t=tau*j/11
        x,y=cos(t),sin(t)
        ob.tube([(x*28,y*28,8),(x*42,y*40,7),(x*60,y*54,-1)],[9,6,2],bark,8)
    for j in range(9):
        t=tau*(j+.31)/9
        x,y=cos(t),sin(t)
        ob.tube([(x*38,y*38,14),(x*31-2,y*29,39),(x*29-4,y*28,56),(x*28-3,26*y+2,82+j%4*4)],
                [.4,1.6,1.6,.36],'995535',7)
    for i in [-1,1]:
        ob.hoop((7*i,27*i,80),(8,11),2,'81452f',(90,0,-11),n=14,k=6)
        ob.ball((7*i,27*i,80),(5,2,8.7),'6a382b',n=10,k=6)
    tree.place(ob,scale=(scale,)*3)

def leafy(name,colors,sakura=False):
    rng=random.Random(23 if sakura else 14)
    tree=Shape('SM_'+name)
    trunk(tree,.9 if sakura else 1.)
    base=136 if sakura else 150
    canopy=Shape('canopy')
    def lobes(v,t,j):
        wave=1+.055*sin(6*t+.32*j)+.019*sin(11*t-1)
        return (v.x*wave,v.y*wave,v.z+3.5*cos(5*t+.8*j))
    rows=[(0,26,25),(4,78,74),(27,108,103),(56,115,111),(91,104,96),(117,80,78),(141,48,43),(149,8,10)]
    canopy.rings(rows,[colors[i] for i in [0,0,1,1,2,3,4,4]],36,detail=lobes)
    for j,(z,r,num) in enumerate([(20,106,32),(49,118,32),(81,110,29),(109,92,24),(132,65,18),(148,35,11)]):
        for i in range(num):
            t=tau*(i+.48*(j%2))/num
            wave=r*(1+.049*sin(6*t+.3*j))+4.8
            zoom=rng.uniform(.86,1.16)
            length=rng.uniform(39,52)*zoom
            width=14.8*zoom
            h=z+3.7*cos(5*t)+rng.uniform(-5,5)
            col=tint(colors[min(4,j)],rng.uniform(.83,1.14))
            # A folded, rounded blade with a centre crease and a slightly pointed tip.
            blade=Shape('blade')
            blade.rings([(0,1.5,1.4,0,4),(.14*length,.57*width,4,0,1),(.43*length,width,7,0,-2),
                         (.69*length,.93*width,7,0,-1),(.93*length,.52*width,4,0,3),(length,2,1.4,0,5)],
                        [tint(col,k) for k in [1.12,1.15,1.08,1,.84,.72]],7)
            tilt=[-5,-13,-23,-35,-48,-62][j]
            # Y negative is outward before rotating about Z.
            a=math.degrees(t)+90
            bladeRot=Euler((radians(tilt),radians(rng.uniform(-17,17)),radians(a)),'XYZ').to_quaternion()
            canopy.place(blade,(cos(t)*wave,sin(t)*wave,h-length*.48*cos(radians(tilt))+5),bladeRot)
    canopy.ball((0,0,142),(41,40,19),colors[-1],n=15,k=8)
    for i in range(7):
        t=tau*i/7
        canopy.leaf((0,0,165),(50*cos(t),50*sin(t),144),12,colors[-1],.6)
    if sakura:
        for j in range(13):
            t=tau*j/13
            z=36+53*(j%2)
            bloom(canopy,(130*sin(t),-130*cos(t),z),13,'ffefdf',(76,0,math.degrees(t)),inner='f6928a')
    tree.place(canopy,(0,0,base),scale=((.94,1.04,.9) if sakura else (1,1,1)))
    return tree

def pine():
    tree=Shape('SM_Fir')
    trunk(tree,.76)
    for j,(z,r,hue) in enumerate([(95,107,'176853'),(149,94,'248466'),(205,77,'3d9e6e'),(257,57,'63b572')]):
        def curl(v,t,i):
            a=1+.035*cos(t*11)
            return (v.x*a,v.y*a,v.z+(.5-.5*cos(t*15))*8*(1-i/6))
        tree.rings([(0,r*.36,r*.36),(1,r*.87,r*.87),(9,r,r),(33,r*.84,r*.84),
                    (75,r*.55,r*.55),(120,r*.15,r*.15),(130,1,1)],
                   [tint(hue,k) for k in [.6,.82,1.14,1.06,1,.95,.9]],60,p=(0,0,z),detail=curl)
        for i in range(15):
            t=(i+j*.37)*tau/15
            x,y=cos(t),sin(t)
            tree.leaf((x*r*.59,y*r*.59,z+68),(x*r*1.05,y*r*1.05,z+2),(r/6.7),tint(hue,.9+i%3*.1),.63,(x,y,.45),4)
    return tree

def flowers(idx,c):
    ob=Shape('SM_Flowers'+str(idx))
    for i,(x,y,z) in enumerate([(0,0,22),(16,-9,15),(-16,-6,18)]):
        ob.tube([(x,y,0),(x-1,y+3,z*.65),(x,y,z)],.97,'549a40',6)
        for s in [-1,1]:
            ob.leaf((x,y,2),(x+11*s,y-5*s,z*.7),4.5,'62b044',.73)
        bloom(ob,(x,y,z),10 if i==0 else 7.9,c,(26+4*i,12*(-1)**i,14+i*9))
    return ob

def shrub():
    b=Shape('SM_Hedge')
    for i,(x,y,z,r) in enumerate([(-32,0,16,28),(0,6,21,37),(29,0,17,30),(-15,-17,11,24),(16,-16,10,22)]):
        b.ball((x,y,z),(r,r*.85,r*.96),'4d9a55',n=13,k=7,gradient=.39)
    for i in range(35):
        a=i*2.4
        z=12+((i*11)%34)
        x=52*cos(a)*(1-z/140)
        y=28*sin(a)*(1-z/140)
        b.leaf((x*.96,y*.99,z+7),(x*1.32,y*1.55,z-8),8,'78b64a',.34,(x*.6,y,.26),4)
    return b

def grass():
    g=Shape('SM_Sprigs')
    r=random.Random(303)
    for _ in range(17):
        x=r.uniform(-28,28); y=r.uniform(-19,19)
        g.leaf((x,y,-1),(x+r.uniform(-9,9),y+5,r.uniform(7,16)),2.4,r.choice(['86bd45','c3db54','7ab13f']),.64,(0,-1,0),3)
    return g

def build():
    return [leafy('OrchardTree',['297947','36964b','5cb949','87ce54','acd858']),
            leafy('Blossom',['c95976','dc7285','f8989d','ffb7ae','ffd4bd'],True),
            pine(),flowers(1,'fff1db'),flowers(2,'fb735c'),flowers(3,'baa2ff'),shrub(),grass()]
