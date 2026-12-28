"""Tree fruits and their trees. Fruit matches SM_Apple in size and origin; trees match SM_OrchardTree's trunk and origin."""
from meshkit import *
import garden

wood='643624'
def lathe(name,rows,colors,lobes=0,depth=0,n=26):
    s=Shape('SM_'+name)
    def f(v,t,j):
        d=1+depth*cos(lobes*t); return (v.x*d,v.y*d,v.z)
    s.rings([(z,r,r) for z,r in rows],colors,n,detail=f); return s
def shine(s,p,r=(1.3,.45,3),turn=(20,16,-28),c='FFF3D2'): s.ball(p,r,c,turn,n=10,k=7)

def pear():
    s=lathe('Pear',[(-13,2),(-14,6),(-12.4,11),(-8,14.6),(-2,15.3),(4,13),(9,9.6),(14,7.6),(18,6),(20,3.6),(19.4,1)],
        ['A98A35','B99A3C','C9AE45','D6C250','DDCD58','E2D765','E6DE72','E9E47E','EBE88C','C9C560','8C7A3A'])
    s.tube([(0,0,18),(.6,0,22),(3,0,26.5)],[1.25,1.1,1.3],wood,9); s.leaf((.6,0,22),(14,-3,25),4.4,'7DBB4A',.5,(0,-1,.4),7)
    for i in range(14):
        a=i*2.4; z=-9+i*1.1; r=14.6-abs(z+3)*.28; s.ball((r*cos(a),r*sin(a),z),(.55,.55,.55),'A8893A',n=6,k=4)
    shine(s,(-7,-12.4,3)); return s
def peach():
    s=lathe('Peach',[(-12.6,2),(-13.6,6),(-12,11),(-7,14.6),(0,15.8),(6,14.4),(10.4,10.4),(12.4,6),(11,2.4)],
        ['F7C27E','F9C487','FBBE8C','FBAE8A','FA9C86','F78A82','F27C7E','E96F76','C95A62'])
    # The soft crease runs down the front.
    for i,v in enumerate(s.vertices):
        a=abs(math.atan2(v.x,-v.y)); g=max(0,1-a/.42)
        k=1-.12*g*g; s.vertices[i]=Vector((v.x*k,v.y*k,v.z))
        if g>.35 and abs(v.z)<11: s.colors[i]=lin('EE7478')
    s.tube([(0,0,10),(.4,0,15)],1.3,wood,8); s.leaf((0,0,13),(-15,-3,17),4.8,'78B550',.5,(0,-1,.6),7); s.leaf((0,0,13),(14,-2,18.5),4.6,'8FC960',.5,(0,-1,.6),7)
    shine(s,(-8.6,-12,5),c='FFE3D0'); return s
def orange():
    s=lathe('Orange',[(-13.4,2),(-14,5),(-12.4,9.6),(-8,13.6),(-1,15.6),(5.6,14.4),(10.4,10.6),(13,6),(12.6,2)],
        ['D9741E','E57F1F','F08A22','F69426','FA9C2A','FCA531','FDAF3E','F9A73A','E08A2A'])
    for i in range(40):
        z=.88-1.76*(i+.5)/40; a=i*2.4; q=sqrt(1-z*z); s.ball((14.9*q*cos(a),14.9*q*sin(a),-.4+13.5*z),(.55,.55,.55),'E88A22',n=6,k=4)
    for i in range(5): a=tau*i/5; s.leaf((0,0,13),(5.4*cos(a),5.4*sin(a),12.6),1.7,'5C8F3C',.3)
    s.tube([(0,0,12),(.4,0,16)],1.2,'5C7A38',8); s.leaf((0,0,14.6),(15,-3,18.6),4.8,'5DA447',.5,(0,-1,.6),7)
    shine(s,(-7.4,-12.6,5)); return s
def cherry():
    s=Shape('SM_Cherry')
    for x,y,z,c,top in ((-8.4,-1,-4.6,'C4203A',(1.6,0,20)),(9,1,-6,'D92B42',(1.6,0,20))):
        b=lathe('c',[(-8.6,1.5),(-9,4),(-6.6,7.6),(-1,9.6),(4,8.8),(7,5.8),(7,2.6),(5.4,1)],[tint(c,k) for k in (.72,.8,.9,1,1.08,1.12,.9,.6)],n=22)
        s.place(b,(x,y,z)); s.tube([(x,y,z+5),(x*.86,y,z+13),(x*.4+.8,0,15),top],[.8,.75,.75,1],'7FA046',8)
        shine(s,(x-4.4,y-7.6,z+2.6),(1,.4,2.1),c='FFD9D9')
    s.ball((1.6,0,20.4),(2.2,1.8,1.4),wood,n=10,k=6); s.leaf((1.6,0,20),(17,-3,17.6),4.9,'6DB04C',.5,(0,-1,.6),7); s.leaf((1.6,0,20),(-12,-1,23),3.9,'8CC75C',.5,(0,-1,.6),7)
    return s
def persimmon():
    s=lathe('Persimmon',[(-10.4,2),(-11.6,6),(-10.6,11),(-6.6,15),(-.6,16.8),(5,15.4),(8.6,11),(9.6,6),(8.8,2)],
        ['C94A18','D3531A','DD5C1D','E66520','EC6E24','F0772A','F28032','E46E28','B9561F'],4,.035)
    for i in range(4):
        a=tau*i/4+tau/8; u=Vector((cos(a),sin(a),0)); s.leaf(u*1.5+Vector((0,0,10.4)),u*13+Vector((0,0,9.4)),4.8,('7C9A48','8FAE55')[i%2],.35,n=6)
    s.ball((0,0,10.6),(3.6,3.6,1.3),'6E7F3C',n=12,k=6); s.tube([(0,0,10),(.3,0,14.6)],[1.7,1.4],wood,8)
    shine(s,(-9.2,-12.6,3))
    s.vertices=[Vector(v)+Vector((0,0,-2.2)) for v in s.vertices]; return s

# ---- Trees. The canopy warp starts above the trunk, so the shared trunk collision still fits.
SPEC=dict(Pear=(['5C8A3A','74A544','93BF52','B4D568','D2E58A'],.84,1.2,None),
    Peach=(['3F8A58','58A565','7DBF72','A3D488','C6E5A2'],1.0,.94,('FFC2CC','F58AA3')),
    Orange=(['1F6B40','2C8049','3F9A50','5DB358','86C865'],.95,1.02,('FFF9E8','F8C94E')),
    Cherry=(['3C7A3E','55974A','79B558','A0CC66','C6E07E'],1.1,.88,None),
    Persimmon=(['6F7A34','94963A','BFAE45','DDC255','EDD673'],1.02,1.0,None))
ANCHORS=[(-73,-118,190),(14,-138,218),(92,-103,179)]       # The apple tree's three fruits, studio axes.
def warp(kind,v):
    _,wide,tall,_=SPEC[kind]; x,y,z=v
    t=min(1,max(0,(z-105)/45)); k=1+(wide-1)*t
    return Vector((x*k,y*k,z if z<150 else 150+(z-150)*tall))
def tree(kind):
    colors,_,_,flowers=SPEC[kind]
    s=garden.leafy(kind+'Tree',colors); s.vertices=[warp(kind,v) for v in s.vertices]
    if flowers:
        for j in range(9):
            t=tau*j/9+.2; z=(196,238,272)[j%3]; r=(125,124,108)[j%3]
            p=warp(kind,(r*sin(t),-r*cos(t),z)); garden.bloom(s,p,11,flowers[0],((76,66,52)[j%3],0,math.degrees(t)),inner=flowers[1])
    return s
def anchors(kind): return [tuple(warp(kind,p)) for p in ANCHORS]
FRUITS=[pear,peach,orange,cherry,persimmon]
