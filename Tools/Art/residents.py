"""Original residents for the orchard. Each articulated piece has its own pivot."""
from meshkit import *

ink='312b3b'
cocoa='683629'
espresso='422537'
cream='fff0cc'
petal='ff9d94'
citrus='ffbd42'
yolk='ffcf4c'
moss='297660'
mint='87d6af'
teal='257e87'
berry='d9474b'
clay='ae5331'
denim='2c5c78'
sky='83dce3'
milk='fff9e3'
peach='ffc48f'
blush='f37f72'
brass='e69532'
green='72b450'
skin='ffc393'
hair='693a35'
sides=(-1,1)

def pos(x,y,z): return Vector((x,y,z))
def smirk(head,y,z,width=6,r=.95):
    head.tube([(i*width/5,y+i*i*.023,z+2.75*(i/5)**2) for i in range(-5,6)],r,espresso,9)
    for side in sides: head.ball((side*width,y+.58,z+2.75),r,espresso,n=8,k=6)

def flower(obj,p,w,col=cream,center=citrus,angle=0,rotX=0):
    petals=Shape('flower')
    for i in range(5):
        t=tau*i/5+angle
        petals.ball((w*.52*sin(t),0,w*.52*cos(t)),(w*.39,w*.195,w*.5),col,
                    (0,math.degrees(t),0),n=9,k=6)
    petals.ball((0,-w*.17,0),(.37*w,.26*w,.37*w),center,n=12,k=7)
    obj.place(petals,p,(rotX,0,0))

def eyes(obj,dx,y,z,rx=6.2,rz=9,iris='502e38',lashes=False,robot=False):
    for i in sides:
        e=Shape('eye')
        if not robot:
            e.ball((0,0,0),(rx*1.1,2.2,rz*1.04),ink,n=20,k=11)
            e.ball((0,-.58,-.25),(rx,2.3,rz*.94),iris,n=18,k=10)
            e.ball((0,-1.8,-rz*.49),(rx*.7,1.,rz*.35),tint(iris,1.8),n=14,k=8)
            e.ball((-.3,-2,rz*.08),(rx*.73,1.53,rz*.8),'251d30',n=16,k=10)
            e.ball((-.28*rx,-3.15,.37*rz),(rx*.33,.87,rx*.345),'ffffff',n=12,k=8)
            e.ball((.34*rx,-3.22,-.34*rz),(rx*.148,.53,rx*.16),'fff6da',n=9,k=6)
            if lashes:
                e.pill((i*rx*.66,0,rz*.59),(i*(rx+2),.4,rz*.82),1.22,ink,n=9,k=6)
        else:
            e.ball((0,0,0),(rx*.68,2.,rz),'a3fff1',power=.62)
            e.ball((0,-1.24,.62*rz),(rx*.46,1,rz*.33),'faffda')
        obj.place(e,(i*dx,y,z),(0,0,i*21))

def cheeks(head,dx,y,z,c=blush):
    for i in sides:
        head.ball((i*dx,y,z),(6.65,1.4,3.63),c,(-14,0,i*36),n=14,k=8)
        for h in [0,1]:
            head.ball((i*(dx-1+h*2.1),y-1.9+h*1.4,z+.6),(.6,.53,.95),'ffceb0',(0,15,0),n=8,k=5)

def scarf(body,c,alt):
    body.rings([(72,23,20),(74,26,22),(79,25,22),(82,23,22),(83,21,19)],
               [tint(c,.68),c,tint(c,1.03),c,alt],24)
    body.ball((10,-21,74),(8,5,6),c,(9,5,12))
    body.leaf((10,-22,74),(18,-22,53),6.8,c,.27,(0,-1,0))
    body.leaf((10,-23,73),(25,-20,62),5,c,.1,(0,-1,0))
    body.ball((10,-26,74),3.6,alt)

def sole(foot,i,boot,top):
    x=i*12
    foot.rod((x,0,15),(x,0,37),8.4,top,16)
    foot.rod((x,0,21),(x,0,24),9,cream,16)
    foot.rod((x,0,24),(x,0,25.5),9,yolk,16)
    foot.rings([(0,10,14,0,-4),(2,11.8,16,0,-4),(5,11.9,16.2,0,-4),
                (7,11.6,15.8,0,-4),(13,11.15,14.2,0,-3),(16,9.9,11.4,0,-.5),
                (19.5,10.5,10.4),(21,9,9)],['563544',cream,cream,boot,boot,boot,boot,tint(boot,.6)],
               n=18,p=(x,0,0),power=.86)
    for j in range(2):
        foot.tube([(x+u,-14+j*2+u*u*.07,13.4+j*2.3) for u in range(-5,6,2)],.85,cream,7)

def sleeve(arm,i,c,cuff,hand,glove=False):
    shoulder=(i*19,0,67)
    elbow=(i*30,-1,50)
    arm.pill(shoulder,elbow,10.45,c,power=.79)
    arm.rod((i*28,-1,54),(i*31,-2,49),10.65,cuff,16)
    arm.pill((i*31,-1,51),(i*34,-5,41),7.65,hand)
    arm.ball((i*34,-5,40),(8.7,9,9.45),hand)
    arm.ball((i*30,-11,43),4.45,hand)
    if glove: arm.rod((i*31,-1,48),(i*32,-2,45),9.5,cream,16)

def top(body,c,alt):
    body.rings([(29,20,16),(34,24,19),(43,25,20),(59,23,19),(69,24,18),(75,17,15),(78,13,12)],
               [tint(c,.65),c,c,c,c,c,alt],n=24)
    body.hoop((0,0,35),(23.8,19.3),1.9,alt)
    for h in [46,56,66]:
        body.ball((0,-19.55,h),(1.65,1.1,1.65),alt,n=10,k=6)

def coat_player(body):
    top(body,teal,'80d8c2')
    # Rounded bib, suspender tabs, copper snaps and a crossbody pouch.
    body.ball((0,0,36),(23,17,9),denim,power=.7)
    body.ball((0,-18.3,51),(15.5,2.8,12.5),denim,power=.49)
    for i in sides:
        body.tube([(i*13,-17.4,57),(i*14,-16.9,67),(i*14,-10,74),(i*13,13,71)],3.1,denim)
        body.ball((i*12,-20,59),2.15,yolk,n=12,k=7)
    body.box((0,-21,49),(16,2.6,9),'407c91',bevel=1)
    body.tube([(-5,-22.7,49),(0,-23,46),(5,-22.7,49)],.67,'81d1bc',6)
    # Backpack remains legible from the gameplay camera.
    body.ball((0,22,54),(21,11,19),'9e4e2e',power=.45)
    body.ball((0,28,52),(18,7,17),'db8135',power=.5)
    body.ball((0,33,61),(19,3.8,9),citrus,power=.5)
    body.box((0,36.6,54),(8,3,8),cocoa,bevel=1.2)
    body.box((0,38,54),(5,2,4),cream,bevel=.9)
    for i in sides:
        body.ball((19*i,23,49),(5.6,7,9),clay,power=.57)
        body.hoop((19*i,23,55),(4.7,6),1.4,brass)
    scarf(body,yolk,berry)

def player(char):
    body=char.part('Body')
    coat_player(body)
    for i,side in zip(sides,'LR'):
        sole(char.part('Leg'+side,(i*12,0,34)),i,'bd513d',denim)
        sleeve(char.part('Arm'+side,(i*19,0,67)),i,teal,mint,skin)
    head=char.part('Head',(0,0,79))
    head.ball((0,0,118),(47,42.5,43),skin,n=32,k=23,power=.924)
    for i in sides:
        head.ball((i*45,-1,113),(7,7,9.5),skin)
        head.ball((i*47,-7.2,113),(2.6,2,5),blush)
        head.tube([(i*13,-40,129),(i*18,-38.5,131),(i*24,-35,130)],1.45,cocoa,10)
    eyes(char.part('Eyes',(0,0,115)),17.7,-39.5,115,6.35,9.35,'824427')
    cheeks(head,27,-33.5,104)
    head.ball((0,-42.7,106),(3,2.45,2.2),'ee9168',n=14,k=8)
    smirk(head,-39.7,99,6.3,1.05)
    # Carved hairline, scalloped fringe and a low tied tuft.
    head.ball((0,14,121),(50,38,44),hair,n=24,k=17)
    head.ball((0,3,141),(49,43,26),hair,n=24,k=16)
    for i in range(9):
        t=i*pi/8
        x=41*cos(t); y=34*sin(t)+6
        head.ball((x,y,110+(i%2)*4),(11,12,21),hair,(6,7*cos(t),0),n=13,k=8)
    for i,(x,z,w,angle) in enumerate([(-37,132,10,-11),(-24,142,13,29),(-8,146,13,28),(7,144,11,25),(21,145,12,-18),(34,133,11,-22)]):
        head.ball((x,-39+abs(x)**2*.014,z),(w,9,16 if i in [0,5] else 15),
                  ['643132','6d3631','713632','773a32','6a322e','62312d'][i],(8,angle,x*.7),n=18,k=12)
    for i in sides:
        head.pill((38*i,-22,137),(43*i,-18,109),8.5,hair)
    cap=Shape('cap')
    cap.rings([(0,44,41),(3,48,43),(7,51,46),(14,52,46),(20,47,41),(26,34,32),(29,18,17),(30,3,3)],
              ['8e3438','c93d39','e15442','ed6043','f46546','f77750','f57953','eb6243'],n=32)
    cap.hoop((0,0,4),(48,43),1.45,'ac3436',n=38)
    cap.ball((0,0,31),(5.4,5.4,3.5),'993d32')
    cap.leaf((0,0,31),(15,-3,40),6.2,'7fb842',.6,(0,-1,1),7)
    cap.leaf((0,0,32),(-12,1,37),5.7,moss,.53,(0,-1,1),7)
    flower(cap,(31,-40,15),9.2,milk,yolk,-.12,-12)
    head.place(cap,(1,4,140),(-7,-7,-5))

class Character:
    def __init__(self,name):
        self.name=name
        self.parts=[]
    def part(self,tag,pivot=(0,0,0)):
        obj=Shape('SM_'+self.name+'_'+tag)
        self.parts.append((obj,pivot))
        return obj
    def make(self,at,fbx):
        folder=('Player' if self.name=='Pip' else 'NPC')+'/Character/'+self.name
        return [export(o,folder,at,pivot,fbx) for o,pivot in self.parts]

def cat(char):
    fur='ffedcb'
    orange='e57534'
    grey='46415a'
    body=char.part('Body')
    top(body,'49689b',sky)
    body.ball((0,-14,47),(20,7.5,16),cream,power=.56)
    body.ball((0,-21,45),(11,2,6),brass,power=.6)
    for i in sides:
        body.tube([(i*14,-15,72),(i*14,-18,51)],2.9,cream)
        body.ball((i*14,-20,59),2.1,citrus,n=12,k=6)
    scarf(body,berry,milk)
    for i,side in zip(sides,'LR'):
        leg=char.part('Leg'+side,(i*12,0,33))
        leg.pill((i*12,0,34),(i*12,0,8),8.4,grey if i==1 else orange)
        leg.ball((i*12,-3,9),(11.4,15,9),fur,power=.77)
        sleeve(char.part('Arm'+side,(i*19,0,67)),i,'49689b',sky,fur)
    head=char.part('Head',(0,0,77))
    head.ball((0,0,117),(50,40,42),fur,n=48,k=29,power=.88)
    for idx,v in enumerate(head.vertices):
        dist=((abs(v.x)-32)/19)**2+((v.z-137)/23)**2
        head.colors[idx]=mix(head.colors[idx],orange if v.x<0 else grey,min(1,max(0,2.5-2.1*dist)))
    for i in sides:
        patch=orange if i==-1 else grey
        ear=Shape('ear')
        ear.rings([(0,20,12),(16,15,10),(32,7,6),(38,3.5,3),(39,1.25,1.25)],patch,16)
        ear.rings([(4,12,2),(16,8,2),(28,3,1),(31,1,1)],'ff9689',14,p=(0,-9.7,0),r=(-9,0,0))
        head.place(ear,(i*29,0,139),(-1,i*18,0))
        head.pill((i*13,-37,129),(i*21,-35,130),1.55,grey)
        head.ball((i*29,-32.3,106),(7,2,4),petal,(-18,0,i*31))
        for j in range(2):
            head.tube([(i*29,-32,103-j*5),(i*43,-27,104-j*6),(i*55,-22,107-j*10)],
                      [1.2,1.,.52],ink,7)
        head.ball((i*6.5,-37.2,103),(10,5,7),'fff5dc')
        head.tube([(0,-42,104),(i*2.8,-42.7,101),(i*6,-42.6,100),(i*9,-41.8,102)],.96,espresso,8)
    head.ball((0,-42,107),(4.4,2.5,2.85),cocoa)
    eyes(char.part('Eyes',(0,0,116)),19,-38,116,6.8,8.4,'47725a')
    tail=char.part('Tail',(0,15,37))
    tail.tube([(0,16,37),(10,32,37),(26,39,42),(39,39,54),(45,37,65),(48,33,76),(47,30,83)],
              [7,7.4,7,8,9,8,6],[grey,grey,orange,orange,grey,grey,fur],14)
    tail.ball((47,30,83),6.4,fur)

def rabbit(char):
    fur='ffddcf'
    rose='d57078'
    body=char.part('Body')
    body.rings([(29,29,21),(30,31,22),(34,31,22),(43,28,20),(70,22,18),(74,20,18),(78,15,14)],
               [cream,'f3b538',cream,yolk,'eda934',yolk,cream],24)
    for i,side in zip(sides,'LR'):
        sole(char.part('Leg'+side,(i*12,0,34)),i,moss,fur)
        sleeve(char.part('Arm'+side,(i*19,0,67)),i,yolk,cream,fur)
        body.ball((i*11,-16.6,69),(12,3.2,7),milk,(0,i*-21,i*14))
    for i in range(5):
        angle=pi*(i+1)/6
        flower(body,(26*cos(angle),-20.2*sin(angle),46),4.3,milk,clay)
    body.ball((0,20,39),(13,13,12),cream)
    body.ball((0,-20,65),3.7,moss)
    head=char.part('Head',(0,0,75))
    head.ball((0,0,111),(46,40.5,38.7),fur,n=30,k=18,power=.91)
    for i in sides:
        ear=Shape('ear')
        ear.ball((0,0,28),(12.8,11,39),fur,power=.86)
        ear.ball((0,-7.3,30),(8.7,4.55,30),'ff99a0',power=.86)
        head.place(ear,(i*20,1,135),(-3,i*11,0))
        head.ball((i*8,-37.5,102),(10,4.3,7.6),'fff2db')
        head.tube([(i*12,-38,123),(i*16,-37,125),(i*20,-35.1,124)],1.15,rose,8)
    flower(head,(26,-21,144),13,moss,yolk,.23,-22)
    flower(head,(36,-20,136),7,cream,berry,.18,-18)
    eyes(char.part('Eyes',(0,0,112)),17.4,-38.35,112,5.85,8.8,'a74448',True)
    cheeks(head,27,-32.25,101,'ff9685')
    head.ball((0,-41,103),(3.65,2,2.65),rose)
    smirk(head,-41.1,96.5,4.9)

def robot(char):
    aqua='67c9bc'
    metal='355467'
    mintblue='98ead4'
    body=char.part('Body')
    body.ball((0,0,53),(29,20,26),teal,power=.47,n=24,k=14)
    body.ball((0,-12,52),(24,11,20),aqua,power=.41,n=20,k=12)
    body.tube([(0,0,66),(0,0,95)],14,metal,16)
    body.rod((0,0,75),(0,0,82),19,brass,20)
    body.box((0,-23,53),(30,3.5,18),cream,bevel=1.5)
    body.tube([(-13,-25,60),(0,-25,51),(13,-25,60)],1.15,brass,9)
    body.ball((0,-25.7,51),(3.7,1.6,3.7),berry)
    for i,side in zip(sides,'LR'):
        x=i*15
        leg=char.part('Leg'+side,(x,0,35))
        leg.rod((x,0,12),(x,0,43),8.2,metal)
        leg.rod((x,0,20),(x,0,24),10,citrus)
        leg.ball((x,-4,11),(13.5,16,11),brass,power=.63)
        leg.rod((x,-4,1),(x,-4,4),13.5,metal)
        arm=char.part('Arm'+side,(i*27,0,65))
        arm.ball((i*30,-1,65),10,metal)
        arm.pill((i*30,0,63),(i*39,-1,46),8.5,metal)
        arm.ball((i*38,-2,49),(10.4,11.5,14),aqua,(0,-i*18,0),power=.68)
        arm.rod((i*38,-2,39),(i*39,-2,34),10.2,brass)
        arm.ball((i*40,-3,31),8.7,metal)
        arm.ball((i*35,-9,32),4.2,teal)
    head=char.part('Head',(0,0,80))
    head.ball((0,0,117),(47,37,36),aqua,power=.54,n=32,k=18)
    head.ball((0,-21,116),(43.3,19.5,29),mintblue,power=.62,n=32,k=19)
    head.ball((0,-26,116),(41,17.6,26.5),'213547',power=.62,n=32,k=18)
    eyes(char.part('Eyes',(0,0,117)),17.2,-42.9,117,6.75,9.,robot=True)
    head.tube([(-6,-43.4,108),(-3,-43.4,105),(2,-43.4,105),(6,-43.4,109)],1.3,'acfff2')
    for i in sides:
        head.ball((i*47,0,116),(10,15,18),metal,power=.68)
        head.ball((i*53,0,116),(7,12,14),citrus,power=.71)
        head.ball((i*25,-41,105),(5,1.28,2.85),'fd9a6d')
        head.box((i*16,36,118),(9,5,16),metal,bevel=1)
    head.rod((14,1,148),(14,1,158),7,teal)
    head.rod((14,1,155),(20,0,173),2.1,metal)
    head.ball((20,0,174),8.85,'ff6854')
    head.ball((16,-7,178),2.2,cream)
    head.ball((-16,0,152),(9,11,3),metal)
    head.ball((-16,0,154),(6,8,3.6),yolk)

def insect_limbs(char,body,offset,shoe,band):
    # Three pairs of rounded limbs. A second small pair cradles the satchel.
    for i,side in zip(sides,'LR'):
        a=char.part('Arm'+side,(i*24,-4,76+offset))
        a.tube([(i*23,0,77+offset),(i*34,-3,75+offset),(i*43,-12,65+offset)],[5,4,3.5],ink,12)
        a.ball((i*43,-12,65+offset),(6.8,7.6,7.25),shoe)
        body.pill((i*25,-6,61+offset),(i*20,-21,53+offset),3.8,ink)
        body.ball((i*19,-21,52+offset),(5.7,6.2,6),shoe)
        leg=char.part('Leg'+side,(i*13,0,45+offset))
        leg.tube([(i*11,4,49+offset),(i*13,1,39+offset),(i*14,-3,30+offset)],[5,4.1,4],ink,12)
        leg.ball((i*14,-5,28+offset),(7.5,10,7.85),shoe)
        leg.hoop((i*14,-3,33+offset),6,1.4,band,n=14)
    body.ball((0,-21,55+offset),(16.5,6,11.5),clay,power=.67)
    body.ball((0,-25,59+offset),(16.5,4.5,6.6),band,power=.66)
    body.ball((0,-30,55+offset),3.1,cream)

def bee(char):
    brown='522f38'
    gold='ffbd34'
    body=char.part('Body')
    body.ball((0,7,65),(31,32,34),gold,n=24,k=20)
    for idx,v in enumerate(body.vertices):
        if 43<v.z<55 or 65<v.z<74: body.colors[idx]=lin(brown)
    body.rings([(71,29,27),(78,34,30),(88,29,29),(95,25,25)],
               [h for h in ['e9a032',gold,'ffe180','fff2a5']],22)
    for j in range(13):
        t=j*tau/13
        body.ball((27*cos(t),25*sin(t),83),(8.4,7.6,8.5),'ffdb6e',n=11,k=6)
    insect_limbs(char,body,0,brown,citrus)
    head=char.part('Head',(0,0,83))
    head.ball((0,1,121),(46,39,42),gold,n=30,k=19,power=.9)
    head.ball((0,-16,114),(41,28,33),'ffe8a9',n=28,k=17)
    eyes(char.part('Eyes',(0,0,116)),17,-41.4,116,6.95,9.35,'87452d')
    cheeks(head,27,-35.8,106,'f78b65')
    smirk(head,-41.9,101,5.6,1.09)
    for i,side in zip(sides,'LR'):
        head.tube([(i*13,-2,154),(i*20,-3,171),(i*31,-6,176),(i*39,-9,171)],
                  [2.5,2.4,2.,2.],brown,12)
        head.ball((i*39,-9,171),5.6,brown)
        head.ball((i*39-1,-14.1,173),1.45,cream,n=8,k=6)
        head.tube([(i*41,4,134),(i*43,3,121),(i*42,9,108)],5.8,brown)
        head.ball((i*11,-35,142),(10.5,6.7,9.2),gold,(0,i*43,0))
        wing=char.part('Wing'+side,(i*16,22,79))
        for x,z,w,angle in [(61,104,36,51),(56,71,29,103)]:
            direction=(0,i*angle,0)
            wing.ball((i*x,26,z),(15,4,w),'8ed8e6',direction,n=18,k=9)
            wing.ball((i*x,24.9,z),(12.8,3.9,w-3),'cef3eb',direction,n=16,k=8)
            wing.ball((i*x,23,z),(5.6,2.9,w-8),'f7ffe4',direction,n=13,k=6)
    flower(head,(-23,-32,143),11.5,cream,'f1893b',.31,-17)
    flower(head,(-34,-27,139),7,teal,cream,-.1,-13)

def butterfly(char):
    violet='54447b'
    periwinkle='9c91f3'
    body=char.part('Body')
    body.ball((0,4,66),(27,27,35),violet,n=20,k=15)
    body.hoop((0,3,60),(26.5,26.5),2.7,periwinkle)
    insect_limbs(char,body,4,violet,'ef859c')
    for i in range(11):
        t=i*tau/11
        body.ball((26*cos(t),23*sin(t),85),(8,8,13),'c387c1',(0,24*cos(t),0),n=12,k=7)
    head=char.part('Head',(0,0,85))
    head.ball((0,0,119),(40,38,38),'9983d9',n=29,k=19)
    head.ball((0,-16,116),(37.5,26,33),'f2d8ff',n=30,k=20,power=.94)
    eyes(char.part('Eyes',(0,0,118)),16,-39.3,118,7,9.65,'427885',True)
    cheeks(head,25,-33,107,'f084ab')
    smirk(head,-39.6,102,6.1,1.09)
    for i,side in zip(sides,'LR'):
        path=[(i*9,0,151),(i*13,-1,168),(i*22,-1,180)]
        for j in range(17):
            a=pi*.66-j*.32
            path.append((i*(32+(10-j*.35)*cos(a)),-2,174+(9-j*.34)*sin(a)))
        head.tube(path,1.84,violet,9)
        head.ball(path[-1],3.5,citrus)
        wing=char.part('Wing'+side,(i*16,16,85))
        # Large swallowtail wings with a wave-shaped edge, colourful bands and eye spots.
        for a,w,h,cx,cz in [(36,32,55,55,128),(137,27,41,56,66)]:
            panel=Shape('panel')
            panel.ball((0,0,0),(w,5,h),violet,n=26,k=17,power=.79)
            for s in sides:
                panel.ball((0,s*1.7,0),(w*.86,4.6,h*.9),'367eaf',n=23,k=15,power=.84)
                panel.ball((-1,s*3.2,-h*.13),(w*.76,4.5,h*.68),sky,n=21,k=13,power=.86)
                panel.ball((0,s*5,-h*.24),(w*.54,4,h*.48),'99efd1',n=16,k=11)
                panel.ball((1,s*7,h*.22),(w*.36,2.4,w*.4),violet,n=16,k=9)
                panel.ball((1,s*8,h*.22),(w*.25,2.5,w*.28),'ff9d8d',n=14,k=9)
                panel.ball((1,s*9,h*.22),(w*.13,2.35,w*.14),cream,n=10,k=7)
                for j in range(3):
                    panel.ball(((j-1)*w*.38,s*5.35,h*(.64+.12*(j==1))),(2.7,1.7,3.7),cream,n=10,k=6)
            wing.place(panel,(i*cx,23,cz),(0,i*a,0))
        wing.pill((i*70,25,47),(i*84,25,33),4.34,violet)
        wing.ball((i*85,25,31),5,citrus)
    flower(head,(10,-31,144),9,'f187a5',yolk,.1,-21)
    flower(head,(22,-29,138),6,cream,yolk,-.4,-15)
