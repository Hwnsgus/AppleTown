"""One-metre garden furniture and paving. Run with Blender in background mode."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import *
import houses

def chair():
    b=Shape('SM_Chair')
    # Splayed legs, a butter-yellow cushion and a daisy set into the backrest.
    for s in (-1,1):
        for d in (-1,1):
            b.rod((s*27,d*25,0),(s*22,d*21,40),5,'ad653b',10)
            b.rod((s*27,d*25,0),(s*26.4,d*24.5,6),5.3,'266b68',10)
        b.rod((s*24,-23,22),(s*24,23,22),3.2,'85482c',10)
        b.rod((s*23,22,38),(s*23,31,92),4.7,'266b68',12)
        b.ball((s*23,31,92),5.1,'eca447')
    b.box((0,0,39),(63,60,10),'287e76',bevel=4)
    b.ball((0,-3,46),(31,28,6),'ed9c3e',power=.42)
    b.ball((0,-3,49),(30,27,6),'ffd474',power=.46)
    b.ball((0,28,78),(31,6,17),'2d8980',(-10,0,0),power=.6)
    b.ball((0,22,79),(4.6,2.5,4.6),'fab339')
    for i in range(6):
        t=i*pi/3
        b.ball((7.5*sin(t),22+1.2*cos(t),79+7.5*cos(t)),(2.8,2.1,4.7),'fff3cf',
               (-10,math.degrees(t),0),10,6)
    return b

def fence():
    b=Shape('SM_Picket')
    for x in (-37.5,-12.5,12.5,37.5):
        b.box((x,0,35),(18,9,73),'ffeac3',bevel=2.5)
        b.rod((x,-4,70),(x,4,70),9,'fff0cb',12)
        for z in (18,54):
            b.ball((x,-5,z),(1.6,1,1.6),'99593c',n=8,k=4)
    for z in (18,54):
        b.box((0,6,z),(100,10,13),'bb7447',bevel=1.8)
    return b

def earth(suffix,rounded):
    # North is -Y, east is -X in the exported studio. Only exposed corners curve.
    b=Shape('SM_PathEarth'+suffix)
    v=[(0,0,1.5)]
    f=[]
    c=['efc67b']
    for j,(u,w) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        if j in rounded:
            for i in range(7):
                a=(j+i/6)*pi*.5
                v.append((25*u+25*cos(a),25*w+25*sin(a),1.5))
                c.append('efc67b' if i in (0,6) else 'e4b26b')
        else:
            v.append((50*u,50*w,1.5))
            c.append('efc67b')
    f=[(0,k,k%(len(v)-1)+1) for k in range(1,len(v))]
    b.mesh(v,f,c,False)
    b.top_faces=len(f)
    for x,y,r,a,color in [(-20,29,4,-.32,'f8d891'),(-28,24,1.9,.2,'e5b170'),
                          (31,-10,3,.18,'e1aa63'),(22,-7,1.5,.26,'f9dc99'),(2,-29,2,-.4,'f8d694')]:
        points=[(x+r*cos(t),y+r*(.5*sin(t)+a*cos(t)),1.78) for t in (k*tau/7 for k in range(7))]
        b.mesh(points,[tuple(range(7))],color,False)
        b.top_faces+=1
    return b

def stone():
    b=Shape('SM_PathStone')
    b.box((0,0,.45),(100,100,1.6),'a69183')
    shades=['edcfaf','f6dfc2','e6c29f','efd7b9','e6bb94','f6d4ac','f1dac4']
    i=0
    for row,ends in enumerate(([-50,-9,50],[-50,-25,23,50],[-50,5,50])):
        for l,r in zip(ends,ends[1:]):
            b.box(((l+r)*.5,(row-1)*100/3.,1.15),(r-l-2,31.4,4.1),shades[i],bevel=1.87)
            i+=1
    return b

def boardwalk():
    b=Shape('SM_PathDeck')
    b.box((0,0,.3),(100,100,2),'8e4f35')
    for i,shade in enumerate(('cf804e','df965e','d68950','e09d69')):
        y=(i-1.5)*25
        b.box((0,y,1.2),(98.8,23.8,4.8),shade,bevel=2.1)
        for x in (-40,40):
            b.rod((x,y,3.5),(x,y,3.95),1.55,'794934',8)
        b.box((12*(-1)**i,y-5,3.66),(28+5*i,1.3,.1),tint(shade,.85))
    return b

def guide():
    # Small chalk dashes lie on the ground below avatars and above every paving surface.
    b=Shape('SM_CellGuide')
    for side in range(4):
        turn=(0,0,90*side)
        q=rot(turn)
        for x,w in ((-42,13),(0,3),(42,13)):
            at=q@Vector((x,49.15,4.7))
            b.box(at,(w,1.28,.12),'fffadb',turn)
    return b

reset()
items=[chair(),fence()]
paths=[earth('',{0,1,2,3}),earth('End',{0,1}),earth('Turn',{0}),earth('Fill',set()),stone(),boardwalk()]
for i,shape in enumerate(items):
    export(shape,'Object/Furniture',((i-.5)*152,100,0))
for i,shape in enumerate(paths):
    export(shape,'Town/Decoration',((i-2.5)*111,-58,0))
export(guide(),'Town/Decoration',(236,90,0))
save('Decoration')

for model,z,span,angle in [(items[0],49,128,.5),(items[1],39,126,.35),
                           (houses.lantern(),142,306,.24),(houses.bench(),52,198,.49),
                           (houses.sign(),58,139,.36)]+[(p,1,158,1.65) for p in (paths[0],paths[4],paths[5])]:
    reset()
    model.object(bpy.context.scene.collection)
    studio((0,0,z),span,(.45,-1,angle),(256,256),16,True)
    render(OUT/'Icons'/('T_'+model.name[3:]+'.png'))
