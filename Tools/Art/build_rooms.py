"""Empty dollhouse shells. The inside wall faces match the island cell metric."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from meshkit import *
from houses import arch

spec=json.loads((OUT/'Layout/Spaces.json').read_text(encoding='utf8'))
rng=random.Random(701)
edge='643a31'
oak='a95d35'
rim='d18a50'
cream='ffedc8'

def window(b,x,y,z,w,h,accent):
    # Recessed arched frame. The scene behind the panes uses only vertex colours.
    arch(b,x,y,z-10,w+24,h+21,9,oak)
    arch(b,x,y-5,z-5,w+12,h+11,7,cream)
    start=len(b.colors)
    arch(b,x,y-10,z,w,h,3,'a3e4f1')
    for i in range(start,len(b.colors)):
        t=(b.vertices[i][2]-z)/h
        b.colors[i]=mix('fff6c2','74ceed',t)
    for dx,dz,r,c in [(-.17,.13,.27,'b5da95'),(.17,.095,.32,'80c69a')]:
        b.ball((x+w*dx,y-12,z+dz*h),(r*w,1.3,h*.102),c,n=18,k=8)
    b.box((x,y-14,z+h*.084),(w,3,h*.169),'8dc796')
    for j in [-1,1]:
        b.box((x+j*w*.24,y-14,z+h*.49),(4,2,h*.21),'eefef4',(0,31,0),1)
        b.box((x+j*w*.24+8,y-14,z+h*.46),(2,2,h*.14),'ecfff3',(0,31,0),.7)
    b.box((x,y-18,z+h*.5),(6,6,h+4),cream,bevel=1.5)
    for t in [.36,.69]:
        b.box((x,y-18,z+h*t),(w+1,6,5),cream,bevel=1)
    b.box((x,y-14,z-9),(w+33,34,10),oak,bevel=3)
    b.box((x,y-16,z-4),(w+36,37,6),rim,bevel=2)
    for s in [-1,1]:
        b.box((x+s*w*.4,y-10,z-19),(9,15,19),accent,bevel=2)

def timber_floor(b,w,d,boards):
    b.box((0,0,-28),(2*w+57,2*d+55,39),edge,bevel=12)
    b.box((0,0,-12),(2*w+64,2*d+60,17),oak,bevel=7)
    b.box((0,0,-5),(2*w,2*d,8),'be804f',bevel=2)
    rows=round(2*d/41)
    depth=2*d/rows
    # Staggered planks do not represent game tiles.
    for j in range(rows):
        y=-d+(j+.5)*depth
        x=-w
        while x < w-1:
            length=rng.uniform(156,262) if x!=-w else [84,164,232,130][j%4]
            if x+length>w-72: length=w-x
            col=rng.choice(boards)
            b.box((x+length/2,y,-3.55),(length-.7,depth-.55,7.1),col,bevel=1.2)
            for k in range(2):
                xx=x+length*rng.uniform(.13,.87)
                yy=y+depth*rng.uniform(-.34,.34)
                span=rng.uniform(.03,.12)*length
                b.mesh([(xx-span,yy,.04),(xx,yy+.72,.04),(xx+span,yy+.3,.04),
                        (xx,yy-.8,.04)],[(0,1,2,3)],tint(col,rng.uniform(.87,.94)))
            x+=length
    # Recessed front opening, with a continuous sill on either side.
    for s in (-1,1):
        p=s*(w+83)*.5
        b.box((p,-d-11,-3),(w-83,22,18),rim,bevel=4)
        b.box((p,-d-20,-13),(w-83,8,15),oak,bevel=2)

def room(name,size):
    w,d=[n*spec['tile_cm']*.5 for n in size]
    hall=name=='Hall'
    h={'Home':252,'Resident':264,'Hall':305}[name]
    plaster,paint,trim,boards={
        'Home':('fff0ce','89b5a0','437970',['efbd7f','f7cc92','f3c68c','f6c991','f2bf81']),
        'Resident':('ffefce','a9c6b6','6b9085',['eac491','f4d1a2','f0cea1','fad6a5','f6d3a7']),
        'Hall':('fff1d1','598e89','356963',['d99c67','ebaf73','efba7c','e9ad70','ecb373'])
    }[name]
    b=Shape('SM_Room'+name)
    timber_floor(b,w,d,boards)
    # The back and side walls start at the edge of the clear floor, not on the last cell.
    b.box((0,d+13,h*.5-4),(2*w+50,26,h+9),plaster,bevel=5)
    b.box((0,d+1,33),(2*w,6,66),paint,bevel=1.5)
    count=round(2*w/43)
    for i in range(count):
        x=-w+(i+.5)*2*w/count
        b.box((x,d-3,32),(2*w/count-1.6,3.5,58),tint(paint,1.07 if i%3 else .99),bevel=1)
    b.box((0,d-3,67),(2*w,10,9),rim,bevel=2)
    b.box((0,d-3,7),(2*w,10,14),trim,bevel=2)
    b.box((0,d+4,h-12),(2*w,28,17),oak,bevel=3)
    b.box((0,d+11,h+3),(2*w+68,40,17),rim,bevel=5)
    for s in [-1,1]:
        # Foreground halves are cut down for an unobstructed view of the whole footprint.
        b.box((s*(w+12),0,31),(24,2*d+15,71),paint,bevel=4)
        b.box((s*(w-3),0,6),(9,2*d,13),trim,bevel=2)
        b.box((s*(w+10),0,67),(31,2*d+15,10),rim,bevel=3)
        for j in range(round(2*d/44)):
            b.box((s*(w-1),-d+22+j*44,34),(4,4,56),tint(paint,.78),bevel=1)
        b.box((s*(w+12),d*.54,(h+66)*.5),(24,d*.925,h-66),plaster,bevel=5)
        b.box((s*(w+9),d*.54,h-9),(28,d*.94,21),oak,bevel=3)
        b.box((s*(w+12),d*.54,h+3),(39,d*.96,16),rim,bevel=5)
        for t in [d,d*.08]:
            b.box((s*(w+9),t,h*.5),(32,32,h+9),oak,bevel=4)
            b.box((s*(w+9),t,h-24),(38,38,10),rim,bevel=3)
            b.box((s*(w+9),t,38),(36,36,76),trim,bevel=4)
        b.box((s*(w+10),-d,36),(36,37,84),trim,bevel=5)
        b.box((s*(w+10),-d,78),(40,41,13),rim,bevel=4)
    locations={'Home':[-.44,.44],'Resident':[-.52,.52],'Hall':[-.71,-.24,.24,.71]}[name]
    for x in locations:
        window(b,x*w,d-2,97,122 if not hall else 135,h-138,trim)
    if hall:
        for v in [-.475,0,.475]:
            b.box((v*w,d,151),(23,26,303),oak,bevel=4)
            b.box((v*w,d-6,275),(35,29,22),rim,bevel=3)
            b.box((v*w,d-6,41),(36,29,82),trim,bevel=4)
    return b

def sill():
    # Positive Y faces the camera when the exit uses zero Unreal yaw.
    b=Shape('SM_RoomExit')
    for i in range(3):
        b.box((0,12+23*i,-10-11*i),(168+i*13,26,15),oak,bevel=4)
        b.box((0,12+23*i,-3-11*i),(170+i*13,26,7),['fac485','e4ab69','d29658'][i],bevel=3)
    for s in [-1,1]:
        b.box((s*11,-14,.58),(27,5,1.1),'8b522f',(0,0,-s*30),1)
    return b

def backdrop():
    b=Shape('SM_RoomStudio')
    rows=[(1,'233e3e'),(340,'365358'),(720,'34565a'),(1250,'244349'),(2300,'193441'),(12000,'17303a')]
    # Place in the separate studio collection. The in-game backdrop is unlit and shadow-free.
    vs=[]; fs=[]; cs=[]
    for r,c in rows:
        for i in range(64):
            t=tau*i/64
            vs.append((r*1.36*cos(t),r*sin(t),-88))
            cs.append(c)
            if len(vs)>64:
                a=len(vs)-1; k=a-63 if i==63 else a+1
                fs.append((a-64,a,k,k-64))
    b.mesh(vs,fs+[tuple(range(64))],cs)
    return b

reset()
for i,(name,size) in enumerate(spec['rooms'].items()):
    export(room(name,size),'Object/Building/Interiors',([-882,-99,912][i],0,0))
export(sill(),'Object/Building/Interiors',(0,-530,0))
studio=export(backdrop(),'Object/Building/Interiors')
studio.hide_set(True)
save('Rooms')
