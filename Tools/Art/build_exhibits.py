"""Blender background builder for placeable museum pieces."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import residents as R
import keepers as K

IDS="BonesBrachio BonesRex BonesMammoth BonesTricera BonesStego BonesRaptor RiverTrout RiverCatfish RiverPerch RiverPike RiverGoldfish RiverGuppy RiverBluegill RiverLoach DollRabbit DollMiso DollNari DollToto DollBomi DollLumi DollDuri DollBeodeul DollBogeul DollSyami CuratorDesk RockCase ReadingSeat SpecimenRack".split()
ivory,shadow,ink,gold,wood,green='FFE2AC','B87E52','343042','EFAE48','905035','24645E'

def base(m,w):
    for z,d,h,c in [(4,0,8,wood),(9,4,3,gold),(14,7,8,green)]:
        m.box((0,0,z),(w-d,63-d,h),c,bevel=2)
    m.box((0,-30,12),(28,3,9),gold,bevel=1)
    for x in (-11,11):
        m.ball((x,-32,12),(1,1,1),wood)
    for z in (11,14):
        m.box((0,-32,z),(15,1,.9),wood)

def bones(m,i):
    base(m,186)
    upright=i in (1,5)
    h=[78,88,81,69,72,75][i]
    neck=[(-58,152),(-49,101),(-45,77),(-51,67),(-60,48),(-51,92)][i]
    def chain(path,r):
        path=[(x,0,z) for x,z in path]
        m.tube(path,r,shadow)
        for a,b in zip(path,path[1:]):
            steps=max(1,round((Vector(b)-Vector(a)).length/5))
            for k in range(steps):
                m.ball(Vector(a).lerp(Vector(b),k/steps),(r*1.35,r*1.25,r*1.45),ivory,n=9,k=6)
    chain([neck,(-32, h+8),(-12,h+11),(16,h+5),(34,h)],3)
    if i!=2:
        chain([(34,h),(55,h-12),(83,h-9 if upright else 35)],2)
    for j in range(10):
        x=j*6-28
        r=12+7*sin(j*pi/9)
        z=h+9-j*.87
        for s in (-1,1):
            m.tube([(x,0,z),(x+1,s*r*.78,z-5),(x+3,s*r,z-16),(x+5,s*r*.75,z-29),(x+6,s*3,z-34)], [2.2,2,1.7,1.4,1],ivory)
    m.rod((-23,0,h-25),(29,0,h-33),2,ivory)
    for s in (-1,1):
        for x in (-23,24):
            arm=upright and x<0
            y=s*15
            knee=x+(-16 if upright else 6)*s
            path=[(x,0,h+4),(x,y,h-6),(knee,y,h-26),(x+s*6,y,28),(x+s*6-4,y,22)]
            if arm: path=[(x,0,h+6),(x,y,h-12),(x+5,y,h-27),(x-12,y,h-31)]
            for a,b in zip(path,path[1:]):
                r=2 if arm else (5 if i==2 else 3.5)
                m.pill(a,b,r,ivory)
                m.ball(b,(r*1.45,)*3,ivory)
            a,b,c=path[-1]
            for t in (-1,0,1):
                m.rod((a,b,c),(a-9,b+t*4,c-3),[2.4,.8],ivory)
    x,z=neck
    r=[8,16,15,14,7,10][i]
    m.ball((x,0,z),(r,r*.83,r),ivory)
    m.box((x-r,0,z-2),(r*1.8,r*1.16,r*.85),ivory,bevel=3)
    m.pill((x,0,z-r*.4),(x-r*1.7,0,z-r),r*.22,ivory,r*.4)
    for s in (-1,1):
        m.ball((x-r*.35,s*r*.74,z+2),(r*.35,2,r*.39),ink)
        m.ball((x-r*1.65,s*r*.57,z),(r*.14,1,r*.14),shadow)
        if upright:
            for j in range(6):
                a=x-r*(.65+j*.21)
                m.rod((a,s*r*.48,z-r*.48),(a-1,s*r*.48,z-r*.79),[1.45,.2],'FFF9DA')
        if i==2:
            m.tube([(x-13,s*6,z-6),(-65,s*10,50),(-78,s*15,49),(-89,s*17,61),(-90,s*17,72)],[5,4,3,2,.2],'FFF7DC')
        if i==3:
            m.rod((x,s*7,z+8),(x-24,s*11,z+27),[5,.2],ivory)
        if i==4:
            for a in (66,74):
                m.rod((a,0,46),(a+8,s*13,60),[3,.2],ivory)
    if i==3:
        m.ball((x+11,0,z+10),(5,23,24),ivory,(0,20,0))
        m.rod((x-21,0,z+2),(x-30,0,z+14),[4,.1],ivory)
    if i==4:
        for j in range(10):
            m.ball((-30+j*9,(-1)**j*4,h+12-j),(6,3,7+12*sin(j*pi/10)),ivory,(0,22,0),n=7,k=5)

def river(m,i):
    base(m,90)
    body,fin,mark="69A692:F59079:E97C91 495C74:988586:272940 9BA44B:EC782E:374A34 64834A:B2AD50:F8DE83 FF8A21:FF5026:FFFFBE 32B6C2:EE5755:24448B 478BA1:EDB052:17294B B38954:CC9F58:56403A".split()[i].split(':')
    for s in (-1,1):
        for j in range(4):
            m.ball((s*(24+j*3),j*6-10,19),(7,6,4),'95AD9E' if j%2 else 'CDB791')
            m.leaf((s*29,9,19),(s*(13+8*j),13,35+9*j),6,'55AD79',normal=(0,-1,0))
    m.rod((0,0,18),(0,0,48),1.6,gold)
    a=[11,10,15,7,17,9,18,6][i]
    l=[29,29,25,33,21,21,22,33][i]
    m.ball((-6,0,49),(l,10,a),body,n=32,k=16)
    m.ball((-6,0,49-a*.5),(l*.8,8,a*.53),'FFE9C0')
    if i in (1,3): m.ball((-31,0,48),(11,9,4),body)
    for s in (-1,1):
        for j in (-1,0,1):
            fan=18 if i in (4,5) else 10
            m.pill((l-10,0,49),(39,s*(4 if i==4 else 1),49+fan*j),fan*.37,fin,1.6)
        m.pill((-10,s*8,49),(1,s*13,42),4,fin,2)
        x=-6-l*.64
        m.ball((x,s*7,51),(4,2,4),'FFEBC1')
        m.ball((x,s*8.6,51),(2.8,1.4,3),ink)
        m.ball((x-1,s*9.7,52),(1,1,1),'FFFFFF')
        if i in (1,7):
            for j in (0,1):
                m.tube([(-36,s*3,48),(-41,s*10,47),(-29,s*19,38+j*8),(-14,s*23,38+j*6)],[1,.85,.65,.2],ink)
        if i==0: m.pill((-21,s*8,49),(14,s*7,49),2,mark)
        for j in range(6):
            t=(j-2.5)*.185
            m.ball((-5+l*t,s*9.5*sqrt(1-t*t),49+a*.32),(1.6,1,a*(.56 if i==2 else .14)),mark,(0,-14,0))
        if i==6: m.ball((-14,s*9.6,50),(3,1,4),mark)
    for j in range(5):
        x=-9+j*4
        m.rod((x,0,49+a*.62),(x+6,0,49+a+(8-j if i in (2,6) else 4)),[3,.6],fin)

def doll(m,i):
    if i:
        name,make=([('Miso',R.cat),('Nari',R.rabbit),('Toto',R.robot),('Bomi',R.bee),('Lumi',R.butterfly)]+K.CAST)[i-1]
        ch=R.Character(name)
        make(ch)
        for part,_ in ch.parts: m.place(part)
        # Squat stuffed proportions, full-sized ears and embroidered foot pads.
        m.vertices=[Vector((x,y,z*.67+max(0,z-80)*.26)) for x,y,z in m.vertices]
        for s in (-1,1):
            m.ball((s*19,-15,13),(19,22,15),'FFDDAB')
            m.ball((s*19,-35,13),(10,3,8),'F39888')
    else:
        for s in (-1,1):
            m.ball((s*13,0,77),(10,8,27),ivory,(0,s*14,0))
            m.ball((s*13,-5,77),(6,4,22),'FF9999',(0,s*14,0))
            m.ball((s*19,-9,23),(9,10,14),ivory)
            m.ball((s*13,-14,10),(12,14,10),ivory)
        m.ball((0,0,23),(21,18,22),ivory)
        m.ball((0,0,55),(29,24,25),'FFF1D3')
        for s in (-1,1):
            m.ball((s*10,-22,55),(3,3,4),ink)
            m.ball((s*10-1,-24,56),(1,1,1),'FFFFFF')
            m.ball((s*16,-20,49),(5,2,3),'FFA095')
            m.ball((s*9,-20,32),(10,5,7),'E85173')
        m.ball((0,-25,51),(3,2,2),wood)
        m.ball((0,-24,32),(5,4,5),gold)

def furniture(m,i):
    for x in (-69,69):
        for y in (-24,24): m.rod((x,y,0),(x,y,45),[5,7],wood)
    m.box((0,0,43),(164,66,10),wood,bevel=4)
    m.box((0,0,47),(160,64,4),gold,bevel=2)
    if i==2:
        for x in (-53,0,53): m.box((x,0,54),(52,62,12),green,bevel=5)
        for x in (-70,70): m.rod((x,26,43),(x,32,85),4,wood)
        m.box((0,29,78),(160,10,26),green,bevel=4)
    elif i==0:
        for x in (-19,19): m.box((x,-8,51),(37,32,4),ivory,bevel=1)
        m.rod((-56,0,48),(-56,0,93),3,gold)
        m.rod((-56,0,80),(-56,0,99),[21,10],green)
        m.ball((-56,0,78),(9,9,8),'FFF4AB')
        for j in range(4): m.box((56,0,52+j*7),(29,39,7),[green,wood][j%2],(0,0,j*7),2)
    else:
        for x in (-77,77): m.box((x,0,85),(7,60,79),wood,bevel=2)
        for z in (85,124): m.box((0,0,z),(163,64,5),wood,bevel=2)
        for j in range(8):
            x=-54+36*(j%4)
            z=49+39*(j//4)
            c=['55CDB2','FC9752','B389DD','649ADC','ED879C'][j%5]
            if i==1 or j%3==0:
                for t in (-1,0,1):
                    m.rod((x+t*7,0,z),(x+t*11,0,z+18-abs(t)*7),8,c,6,False)
                    m.rod((x+t*11,0,z+18-abs(t)*7),(x+t*13,0,z+30-abs(t)*7),[8,.1],c,6,False)
            else:
                for t in (-1,0,1):
                    m.box((x+t*11,0,z+13),(10,40,26),[green,c,wood][t+1],bevel=1)
                    m.box((x+t*11,-20,z+18),(9,2,3),gold)

def make(i):
    m=Shape('SM_'+IDS[i])
    if i<6: bones(m,i)
    elif i<14: river(m,i-6)
    elif i<24: doll(m,i-14)
    else: furniture(m,i-24)
    lo,hi=[Vector([f(p[j] for p in m.vertices) for j in range(3)]) for f in (min,max)]
    size=hi-lo
    scale=min(1,94/size.y,(94 if 6<=i<24 else 192)/size.x,93/size.z if 14<=i<24 else 1)
    m.vertices=[(Vector(p)-Vector(((lo.x+hi.x)/2,(lo.y+hi.y)/2,lo.z)))*scale for p in m.vertices]
    return m

reset()
for i in range(len(IDS)):
    export(make(i),'Object/Furniture',((i%6-2.5)*215,(2-i//6)*223,0))
save('Exhibits')
for i in range(len(IDS)):
    reset()
    m=make(i)
    m.object(bpy.context.scene.collection)
    offset=Vector((.24,-1,.39))
    q=(-offset).to_track_quat('-Z','Y')
    pts=[q.inverted()@v for v in m.vertices]
    lo,hi=[Vector([f(v[j] for v in pts) for j in range(3)]) for f in (min,max)]
    studio(q@((hi+lo)*.5),max((hi-lo).x,(hi-lo).y)*1.14,offset,(256,256),8,True)
    render(OUT/'Icons'/('T_'+IDS[i]+'.png'))
