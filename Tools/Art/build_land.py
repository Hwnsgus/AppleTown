"""The walking plane stays flat. Only the rendered vertices follow the horizon material."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from meshkit import *
from garden import bloom
rng=random.Random(72)

def pt(x,y,z):
    # Inputs are world north, east, elevation in centimetres.
    return (-y,-x,z)

data=json.loads((OUT/'Layout/Spaces.json').read_text(encoding='utf8'))
spec=data['island']
unit=data['tile_cm']
gx,gy=[v*unit/2 for v in reversed(spec['editable'])]
bx,by=gx+spec['beach']*unit,gy+spec['beach']*unit
sx,sy=[v*unit/2 for v in reversed(spec['total'])]
assert gx<bx<sx and gy<by<sy

def sheet(ob,dx,dy,z,spacing,color,edge=None):
    vs=[]; fs=[]; cs=[]
    rows,cols=math.ceil(2*dx/spacing)+1,math.ceil(2*dy/spacing)+1
    for i in range(rows):
        for j in range(cols):
            x=dx*(2*i/(rows-1)-1)
            y=dy*(2*j/(cols-1)-1)
            cs.append(color(x,y))
            if edge:
                # Ripple only the shoreline art. All buildable cells are covered.
                if not i or i==rows-1: x+=math.copysign(edge(y),x)
                if not j or j==cols-1: y+=math.copysign(edge(x),y)
            vs.append(pt(x,y,z))
            a=i*cols+j
            if i and j: fs.append((a-cols-1,a-cols,a,a-1))
    ob.mesh(vs,fs,cs)

def grass(x,y):
    field=sin(.0045*x+.0029*y)*.19+.16*cos(.008*y-.0047*x)+.10*sin(x*.013)
    t=max(0,min(1,field+.56+rng.uniform(-.10,.10)))
    return mix('6ebb59','abd96b',t)

def contour(ob,layers,half_extents):
    # Continuous rounded loops avoid four intersections where the shore foam used to end.
    # A layer is (half north, half east, corner radius, height, noise, colour).
    vs=[]; fs=[]; cs=[]
    steps=[round(2*h/26) for h in half_extents]
    count=4*9+2*sum(steps)
    for row,(dx,dy,r,z,amount,shade) in enumerate(layers):
        corners=[(dx-r,dy-r),(-dx+r,dy-r),(-dx+r,-dy+r),(dx-r,-dy+r)]
        def vertex(x,y,a,weight):
            # Fade noise near round joins so the four extreme walkable corners remain dry.
            q=x*.011+y*.014
            offset=amount*weight*(.63*sin(q)+.37*cos(2.9*q))
            x+=offset*cos(a)
            y+=offset*sin(a)
            vs.append(pt(x,y,z))
            cs.append(shade(x,y) if callable(shade) else shade)
        for side in range(4):
            x0,y0=corners[side]; x1,y1=corners[(side+1)%4]
            for i in range(10):
                a=(side+i/9)*pi*.5
                vertex(x0+r*cos(a),y0+r*sin(a),a,0)
            n=steps[side%2]
            for i in range(1,n):
                t=i/n
                vertex(x0+(x1-x0)*t+r*cos(a),y0+(y1-y0)*t+r*sin(a),a,min(1,i/5,(n-i)/5))
        if row:
            for i in range(count):
                a=(row-1)*count+i; b=(row-1)*count+(i+1)%count
                fs.append((a,b,b+count,a+count))
    assert len(vs)==count*len(layers)
    ob.mesh(vs,fs,cs)

def field():
    ob=Shape('SM_Island')
    sheet(ob,gx-55,gy-55,0,65,grass)
    contour(ob,[
        (gx-80,gy-80,40,-.45,0,grass),
        (gx-37,gy-37,55,.06,11,grass),
        (gx+21,gy+21,70,.11,20,'a4d66a'),
        (gx+33,gy+33,82,-.45,20,'96c855'),
        (gx+36,gy+36,85,-1.77,20,'76a04e')],(gx,gy))
    for _ in range(5100):
        x,y=rng.uniform(-gx+10,gx-10),rng.uniform(-gy+10,gy-10)
        a=rng.uniform(0,tau)
        size=rng.uniform(4,13)
        c=rng.choice(['81bb53','c5da76','9dcd5b','b5d85a','78b855'])
        p=Vector(pt(x,y,.37))
        for t in [a,a+.81]:
            v=Vector((cos(t),sin(t),0))
            side=Vector((-v.y,v.x,0))*size*.32
            ob.mesh([p,p+v*.52*size-side,p+v*size,p+v*.55*size+side],[(0,1,2,3)],c)
    ob.top_faces=len(ob.faces)
    return ob

def shore():
    ob=Shape('SM_Coast')
    def sand(x,y):
        inland=min(bx-abs(x),by-abs(y))
        return mix('ffdc95','f2c37c',min(1,max(0,inland/430+rng.uniform(-.1,.15))))
    def water(x,y):
        dist=max(abs(x)-bx,abs(y)-by,0)
        t=min(1,dist/985+.04*sin(x*.02+y*.01)+rng.uniform(0,.12))
        return mix('78ded5','2889bb',max(t,0))
    sheet(ob,sx,sy,-9,92,water)
    contour(ob,[
        (gx-80,gy-80,45,-1.7,0,sand),
        (gx+70,gy+70,128,-1.7,12,sand),
        (bx-148,by-148,130,-1.7,15,sand),
        (bx-31,by-31,92,-1.7,17,sand),
        (bx+21,by+21,75,-1.45,16,'ffe0a3'),
        (bx+29,by+29,83,-2.1,16,'fff7dd'),
        (bx+42,by+42,96,-3.2,17,'e7fbe4'),
        (bx+54,by+54,108,-5,19,'90e2d7'),
        (bx+97,by+97,151,-9.3,21,'6cdbd3')],(bx,by))
    ob.top_faces=len(ob.faces)
    for i in range(2700):
        x,y=rng.uniform(-sx+60,sx-60),rng.uniform(-sy+60,sy-60)
        dist=max(abs(x)-bx,abs(y)-by)
        if dist<114:
            if -325<dist<-54:
                k=rng.uniform(1.2,4.1)
                ob.ball(pt(x,y,-1.7),(k,k*.78,.7),rng.choice(['ffe4a2','eab375']),n=6,k=3)
            continue
        w=rng.uniform(9,51)
        for j in range(1+int(rng.random()>.68)):
            ob.ball(pt(x+15*j,y+14*j,-7.9),(w*(1-.5*j),rng.uniform(1.6,4),.8),
                    mix(water(x,y),'d3fff8',rng.uniform(.18,.74)),n=8,k=3)
    return ob

def pond():
    ob=Shape('SM_Pond')
    n=72
    def wave(v,t,j):
        delta=1+.042*sin(3*t+.7)+.039*sin(5*t)
        return (v.x*delta,v.y*delta,v.z)
    ob.rings([(-4,234,249),(2,233,246),(6,225,239),(6.2,215,225),
              (5.5,207,221),(5.6,194,202),(5.7,160,166),(5.8,112,126),(5.9,48,60)],
             ['956641','ce9448','ffda8d','97debd','73dcca','54c9cb','37b1c8','309ec0','3096bc'],n,detail=wave)
    for x,y in [(-99,-99),(44,120),(-38,102),(123,-67),(-111,6),(127,49)]:
        for j in range(3):
            tip=13-j*3
            ob.ball((x-8*j,y+j*9,6.6),(tip,1.65,.55),'bfebe1',n=10,k=4)
    for x,y,angle in [(32,-48,31),(-46,55,170),(71,77,-28)]:
        shoal=Shape('fish')
        shoal.ball((0,0,0),(18,6,.62),'2288a9',n=12,k=4)
        for side in [-1,1]:
            shoal.ball((18,side*3,0),(8,3,.45),'2288a9',(0,0,side*30),n=8,k=4)
        ob.place(shoal,(x,y,6.5),(0,0,angle))
    for j in range(24):
        a=tau*(j+.25)/24
        if j in [0,5,6,7,11,12,13,16,17,18,19,23]: continue
        x,y=cos(a)*230,sin(a)*243
        for h in range(rng.randint(1,3)):
            stone=rng.randint(11,28)
            ob.ball((x+rng.uniform(-12,12),y+rng.uniform(-14,14),5),(stone,stone*.86,stone*.69),
                    rng.choice(['bab08b','acb497','a4a583']),(0,rng.randrange(22),rng.randrange(70)),n=9,k=5,power=.76)
    for x,y in [(163,-165),(-62,-216),(-184,139),(151,184)]:
        for j in range(11):
            a=tau*j/11
            ob.leaf((x,y,3),(x+cos(a)*35,y+sin(a)*32,rng.randrange(20,72)),6,
                    rng.choice(['6ba541','558e45','7ab749']),.55,(cos(a),sin(a),.4),4)
        for i in [-1,1]:
            xx=x+i*10
            ob.rod((xx,y,3),(xx,y+i*5,86+i*9),1.5,'769441',7)
            ob.pill((xx,y+i*5,69+i*9),(xx,y+i*5,89+i*9),4.6,'94492c',n=8,k=5)
    for x,y,r in [(-124,-114,24),(-101,-140,13),(132,92,27),(86,111,17),(-132,93,22)]:
        ob.ball((x,y,8),(r,r*.87,2.1),'68ae5c',n=14,k=5)
        if r>20: bloom(ob,(x,y,13),14,'ffafc6',(7,0,0))
    return ob

def sea_backdrop():
    # Visual continuation beyond the finite 120 x 96 map, like the gradient sky.
    ob=Shape('SM_SeaBackdrop')
    contour(ob,[(sx-120,sy-120,60,-13,0,'298cbb'),
                (sx+80,sy+80,100,-13,0,'2889bb'),
                (sx+1200,sy+1200,100,-13,0,'3898c3'),
                (sx+4000,sy+4000,100,-13,0,'5ea8c9')],(sx,sy))
    ob.top_faces=len(ob.faces)
    return ob

def sky():
    # Continuous painted sky beyond the finite ocean, never a walkable extension.
    ob=Shape('SM_IslandSky')
    far=sx+3300
    bands=[(-14800,'ecf3de'),(-3900,'fff8dd'),(-1610,'cdf1f7'),(-500,'92dfef'),
           (-80,'6ecfee'),(510,'50bfed'),(6700,'548fd3')]
    vs=[]; fs=[]; cs=[]
    for j,(z,color) in enumerate(bands):
        for sign in [-1,1]:
            vs.append(pt(far,sign*(sy+18000),z))
            cs.append(color)
        if j: fs.append((j*2-2,j*2-1,j*2+1,j*2))
    ob.mesh(vs,fs,cs)
    for j in range(-14,15):
        y=j*1416+213+rng.uniform(-240,240)
        x=far-420+rng.uniform(-120,90)
        z=rng.uniform(-685,38)
        r=rng.uniform(.82,1.56)
        for a,h,w,k in [(-211,20,142,46),(-87,68,123,98),(58,93,123,120),(184,41,109,64),(294,14,95,36),(0,2,276,37)]:
            ob.ball(pt(x,y+r*a,z+r*h),(r*w,73,r*k),'fffcdd',n=16,k=9,gradient=.08)
    return ob

reset()
for o in [field(),shore(),sky(),sea_backdrop()]:
    export(o,'Town/Orchard/Scenery')
# Preserve the original pond seed so a level rebuild need not change its collision asset.
rng.seed(72)
export(pond(),'Town/Orchard/Scenery',at=pt(-130,535,0))
save('Landscape')
