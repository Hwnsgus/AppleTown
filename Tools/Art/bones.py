"""Dinosaur skulls and mounted skeletons. Skulls are carved: a lofted shell, real openings, then a single welded surface.
Everything faces -X like the older skeleton displays, with -Y towards the viewer."""
import bpy,bmesh
from mathutils import noise
from mathutils.bvhtree import BVHTree
from meshkit import *
ivory,shadow,ink,gold,wood,green='FFE2AC','B87E52','343042','EFAE48','905035','24645E'
pair=(-1,1)

def loft(s,st,n=20,power=.8,mirror=False):
    """Stations are x, y, z, half width, half height."""
    for m in (pair if mirror else (1,)):
        s.rings([(x,rz,ry,-z,m*y) for x,y,z,ry,rz in st],ivory,n,r=(0,90,0),power=power)
def solid(shape,voxel):
    o=shape.object(bpy.context.scene.collection); q=o.modifiers.new('v','REMESH'); q.mode='VOXEL'; q.voxel_size=voxel; return o
def carve(add,cut,voxel=.6,tris=7000,rough=.35,pieces=None):
    """Weld `add`, subtract `cut`, soften, roughen and reduce. Returns vertices and faces."""
    a=solid(add,voxel); used=[a]
    if cut and cut.vertices:
        c=solid(cut,voxel); used.append(c); m=a.modifiers.new('b','BOOLEAN'); m.operation='DIFFERENCE'; m.solver='MANIFOLD'; m.object=c
        q=a.modifiers.new('v2','REMESH'); q.mode='VOXEL'; q.voxel_size=voxel
    q=a.modifiers.new('s','SMOOTH'); q.factor=.5; q.iterations=3
    d=bpy.context.evaluated_depsgraph_get(); mesh=bpy.data.meshes.new_from_object(a.evaluated_get(d))
    for v in mesh.vertices: v.co+=v.normal*(noise.noise(v.co*.32)*rough+noise.noise(v.co*1.1)*rough*.4)
    t=bpy.data.objects.new('t',mesh); bpy.context.scene.collection.objects.link(t); mesh.calc_loop_triangles()
    q=t.modifiers.new('d','DECIMATE'); q.ratio=min(1,tris/max(1,len(mesh.loop_triangles)))
    d=bpy.context.evaluated_depsgraph_get(); out=bpy.data.meshes.new_from_object(t.evaluated_get(d))
    r=[v.co.copy() for v in out.vertices],[tuple(p.vertices) for p in out.polygons]
    for o in used+[t]: bpy.data.objects.remove(o)
    return r
def age(m,first=0,reach=7.,rays=20,light=ivory,dark='7A4A2C',mid='D9AE76'):
    """Paint cavities brown and exposed ridges pale, as on a real cast."""
    vs=[Vector(v) for v in m.vertices]; tree=BVHTree.FromPolygons(vs,m.faces); nrm=[Vector() for _ in vs]
    for f in m.faces:
        a,b,c=vs[f[0]],vs[f[1]],vs[f[2]]; n=(b-a).cross(c-a)
        for i in f: nrm[i]+=n
    dirs=[Vector((sqrt(1-z*z)*cos(k*2.4),sqrt(1-z*z)*sin(k*2.4),z)) for k in range(rays) for z in [1-(k+.5)/rays*.92]]
    for i,(p,n) in enumerate(zip(vs,nrm)):
        if i<first or n.length<1e-9: continue
        n.normalize(); best=1
        for sgn in (1,-1):       # Mixed windings: keep the open side.
            q=(n*sgn).to_track_quat('Z','Y'); h=0
            for d in dirs:
                w=q@d; hit=tree.ray_cast(p+n*sgn*.08,w,reach)
                if hit[0] is not None: h+=1-.6*hit[3]/reach
            best=min(best,h/rays)
        k=min(1,best*2.1); s=.5+.5*noise.noise(p*.2)+.25*noise.noise(p*.7); c=mix(light,mid,min(1,k*1.35+.75*max(0,s-.42)))
        m.colors[i]=tuple(mix(c,dark,min(1,max(0,k-.34)*1.5)))
def teeth(s,x0,x1,n,y,z,l,r=.75,down=True,curve=-.35,var=.35):
    """Rows on both sides. y and z are functions of the position 0..1 along the jaw."""
    for m in pair:
        for k in range(n):
            t=k/max(1,n-1); x=x0+(x1-x0)*t; h=l(t) if callable(l) else l; h*=1-var*((k*5)%3)/2; d=-1 if down else 1; o=Vector((x,m*y(t),z(t)))
            s.tube([o-Vector((0,0,d*.9)),o+Vector((curve*h*.12,0,d*h*.5)),o+Vector((-curve*h*.55,0,d*h))],[r,r*.72,.06],['D9B98A','F1DDB4','FFF6DF'],6)

# ---------------------------------------------------------------- skulls, about 44 cm long; x grows towards the neck
SK={}
def skull(f): SK[f.__name__]=f; return f
def hinge(st,o,deg):
    q=rot((0,-deg,0)); return [(p.x,y,p.z,ry,rz) for x,y,z,ry,rz in st for p in [q@Vector((x-o[0],0,z-o[1]))+Vector((o[0],0,o[1]))]]
def shell(a,c,st,k=.7,p=.8):
    loft(a,st,power=p); xs=[s[0] for s in st]; m=(xs[0]+xs[-1])/2
    loft(c,[(m+(x-m)*.9,y,z-rz*.1,max(.3,ry-1.9),max(.3,rz-1.9)) for x,y,z,ry,rz in st if rz>2.2],power=p)
def hole(c,x,z,rx,rz,tilt=0,p=.9,y0=0,y1=30):
    for m in (pair if y0 else (1,)): c.ball((x,m*(y0+y1)/2 if y0 else 0,z),(rx,(y1-y0)/2 if y0 else 30,rz),ivory,(0,tilt,0),n=18,k=9,power=p)
@skull
def rex():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-24,0,5,2.6,3),(-22,0,6,4.4,5.4),(-15,0,7.6,5.4,7.4),(-7,0,9,6,8.8),(1,0,10,7.6,10),(9,0,10.4,10.4,10.8),(15,0,10,11.6,10.4),(19,0,10,9.6,8.4)])
    for m in pair: a.pill((-19,m*2.4,14),(-3,m*3.2,18.4),1.7,ivory); a.pill((0,m*5.8,17.4),(7,m*7.8,18.6),2,ivory); a.pill((13,m*10.6,2),(17,m*9.4,-5),2.2,ivory)
    hole(c,-18.8,9.4,2.3,1.7,20); hole(c,-8.4,8,5.2,4.4,-12); hole(c,2.4,13.4,2.7,4.4,14); hole(c,11.4,9.2,3.2,5.6,-12); hole(c,21,10,3.6,4)
    J=(16,-4); jaw=[(-22.5,1.5,-3.4,1.7,2.3),(-14,3.7,-4,1.6,2.7),(-4,5.6,-4,1.7,3.2),(6,8,-3.4,1.9,4.6),(13,9.4,-3,1.8,3.8),(17,9.6,-3.4,1.7,2)]
    loft(a,hinge(jaw,J,17),mirror=True); f=rot((0,-17,0)); low=lambda x,z:f@Vector((x-J[0],0,z-J[1]))+Vector((J[0],0,J[1]))
    teeth(t,-22.6,2,12,lambda t:2.7+4.4*t**.7,lambda t:1.7-.6*t,lambda t:3.4+3.1*sin(pi*min(1,t*1.25+.1)),1.02)
    a0,b0=low(-21.6,-1.4),low(3,-1); teeth(t,a0.x,b0.x,11,lambda t:1.7+4.6*t**.8,lambda t:a0.z+(b0.z-a0.z)*t,lambda t:4.2-1.6*t,.9,False); return a,c,t
@skull
def baryonyx():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-27,0,3,1.8,1.8),(-25,0,3.6,3.1,3.1),(-21.5,0,4.2,2.6,2.9),(-15,0,5,2.7,3.8),(-6,0,6,3.4,5),(3,0,7.4,4.6,6.2),(11,0,8.2,6.4,7),(17,0,8.2,7.2,6.8),(20,0,8.4,6,5.4)])
    a.pill((-3,0,12),(5,0,14.4),1,ivory)
    for m in pair: a.pill((12,m*6.4,3),(18,m*7,-4),1.6,ivory)
    hole(c,-12,7,3.3,1.3,-8); hole(c,-1.4,6.8,4.6,2.5,-8); hole(c,6.6,10,2.4,2.9,10); hole(c,14.2,7.6,2.4,4.2,-14); hole(c,21,9,2.6,2.6)
    J=(17,-3); jaw=[(-26,1.3,-3,1.6,1.9),(-22,1.9,-3.2,1.4,1.7),(-12,2.6,-3.2,1.2,1.8),(0,4,-3,1.3,2.3),(9,5.8,-2.6,1.4,3.2),(15,6.8,-2.6,1.4,2.4),(18,7,-3,1.3,1.4)]
    loft(a,hinge(jaw,J,18),mirror=True); f=rot((0,-18,0)); low=lambda x,z:f@Vector((x-J[0],0,z-J[1]))+Vector((J[0],0,J[1]))
    teeth(t,-26,1,20,lambda t:1.5+2.4*t+.8*(t<.2),lambda t:1+.6*t-.8*(t<.15),lambda t:3.7-1.7*t,.56,var=.45)
    a0,b0=low(-25.6,-1.4),low(3,-1.2); teeth(t,a0.x,b0.x,22,lambda t:1.5+2.7*t,lambda t:a0.z+(b0.z-a0.z)*t,lambda t:3-1.5*t,.46,False); return a,c,t
@skull
def raptor():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-23,0,3.6,1.5,1.9),(-20,0,4.4,2.6,3.4),(-13,0,5.2,3.2,4.6),(-5,0,6.6,4,6),(3,0,8.2,6,7.6),(10,0,8.8,8.2,8.2),(15,0,8.4,8.2,7.4),(18,0,8.4,6.6,5.6)])
    for m in pair: a.pill((2,m*4.6,13.6),(9,m*6.6,14.8),1.3,ivory); a.pill((12,m*8,2.6),(16,m*7.4,-3.4),1.5,ivory)
    hole(c,-17.4,5.8,2.2,1.1,12); hole(c,-7.6,6.4,5,3.1,-14); hole(c,4,9.6,4,4.2); hole(c,12.4,8,2.3,4.6,-14); hole(c,19,8.6,2.6,2.8)
    J=(15,-2.6); jaw=[(-22,1.1,-2.4,1,1.2),(-12,2.4,-2.8,1.1,1.7),(0,4.6,-2.8,1.2,2.4),(9,6.8,-2.2,1.3,3),(15.6,7.6,-2.6,1.2,1.4)]
    loft(a,hinge(jaw,J,17),mirror=True); f=rot((0,-17,0)); low=lambda x,z:f@Vector((x-J[0],0,z-J[1]))+Vector((J[0],0,J[1]))
    teeth(t,-21.6,-1,14,lambda t:1.5+2.6*t,lambda t:1.5-.3*t,lambda t:2.2+1.5*sin(pi*t),.52); a0,b0=low(-21,-1.6),low(0,-1.2); teeth(t,a0.x,b0.x,14,lambda t:1.2+3*t,lambda t:a0.z+(b0.z-a0.z)*t,2.1,.44,False); return a,c,t
def horn(t,pts,r): t.tube(pts,[r,r*.86,r*.6,r*.3,.08][:len(pts)],['C99C68','D8B384','E9CFA0','F6E6C4','FFF6DF'][:len(pts)],16)
@skull
def tricera():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-24,0,-1.6,.9,2.4),(-21.5,0,1,2,5),(-16,0,3.4,3.2,7.4),(-9,0,5,4.4,8.2),(-2,0,6.4,6.6,8.8),(5,0,7,8.4,8.4),(9,0,8,7.6,7)])
    f=Shape('f'); f.rings([(-1.3,17,14),(0,19,16),(1.3,17,14)],ivory,40,detail=lambda v,q,j:(v.x*(1+.03*cos(18*q)),v.y*(1+.03*cos(18*q)),v.z+.012*v.y*v.y)); a.place(f,(16.2,0,22.6),(0,-56,0))
    for k in range(15): q=-2.3+4.6*k/14; a.ball(Vector((16.2,0,22.6))+rot((0,-56,0))@Vector((16.6*cos(q),13.8*sin(q),2.6)),(1.7,1.7,1.4),ivory,n=9,k=6)
    for m in pair: a.pill((0,m*7,2),(7,m*12,-4),2.2,ivory); a.pill((8,m*8,4),(12,m*7,-4),1.8,ivory)
    hole(c,-16.4,4.6,2.6,3.4,10); hole(c,-1,9.4,2.7,3,0); hole(c,7,3.4,1.8,2.4)
    for m in pair: horn(t,[(-1,m*4.6,13),(-6,m*6,20),(-13,m*7.4,26),(-20,m*8,29),(-27,m*8,30)],2.7)
    horn(t,[(-16,0,9),(-18,0,13),(-20.4,0,16.6),(-23,0,19)],2.2)
    J=(9,-5); jaw=[(-20,.7,-6.6,.8,1.5),(-15,2.2,-6.8,1.2,2.3),(-5,4,-6.4,1.4,2.8),(4,6,-5.4,1.5,3.2),(10,7,-5,1.4,1.6)]; loft(a,hinge(jaw,J,9),mirror=True)
    teeth(t,-11,3,13,lambda t:3.4+1.8*t,lambda t:-2.4+.3*t,1.3,.5,var=.1); return a,c,t
@skull
def pachy():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-21,0,.6,1.3,2),(-18,0,2.4,2.8,4.2),(-11,0,4.4,4,6.2),(-4,0,6,6,8),(4,0,7.2,8.4,9),(11,0,7,9,8.2),(15,0,7,7.6,6.4)]); a.ball((4.6,0,15.6),(12,9.2,9.4),ivory,n=26,k=16)
    for k in range(13): q=-1.9+3.8*k/12; a.ball((5+12.6*cos(q),10*sin(q),12.6-abs(q)*.7),(1.7,1.7,1.5),ivory,n=9,k=6)
    for k in range(5):
        for m in pair: a.ball((-17+k*2.6,m*(2.2+.5*k),6.4+k*1.2),(.95,.95,1.2),ivory,n=8,k=6)
    hole(c,-16,3.8,1.8,1.5); hole(c,-1,8,4,3.6); hole(c,9.4,6,2,4,-10); hole(c,-9,4,1.7,1.3)
    for m in pair: a.pill((9,m*8.6,2),(13,m*8,-3.4),1.6,ivory)
    J=(12,-2.8); jaw=[(-19,1,-3.6,1.1,1.3),(-9,3,-3.8,1.2,2),(2,5.6,-3.4,1.4,2.6),(12.6,8,-3,1.3,1.5)]; loft(a,hinge(jaw,J,12),mirror=True)
    teeth(t,-18,1,15,lambda t:1.9+3.2*t,lambda t:-1.4+.4*t,1.6,.5,var=.15); return a,c,t
@skull
def para():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-26,0,-3.4,3.2,1.6),(-23.4,0,-2.2,3.8,2.4),(-18,0,.4,2.6,3.6),(-10,0,3,3.4,5.8),(-2,0,5,5,7.4),(5,0,6,6.6,7.4),(10,0,6.4,5.8,6)])
    a.tube([(-15,0,4),(-7,0,9.4),(2,0,14),(11,0,18.6),(20,0,22),(27,0,23)],[1.4,2.2,2.8,3,2.9,2.1],ivory,16)
    for m in pair: a.pill((5,m*6,2),(8.6,m*5.6,-6),1.6,ivory)
    hole(c,-16,1.6,4.2,1.2,-28); hole(c,1,8,2.7,3); hole(c,7.4,5.4,1.7,3.8,-8); hole(c,12,7,2,2.4)
    J=(8,-5.4); jaw=[(-23.6,2.6,-8,1.2,1.1),(-18,2.4,-7.4,1.2,1.7),(-8,3.2,-6.4,1.4,2.7),(1,4.8,-5.6,1.5,3.4),(8.6,5.6,-5.4,1.3,1.7)]; loft(a,hinge(jaw,J,9),mirror=True)
    teeth(t,-12,1,16,lambda t:2.4+1.5*t,lambda t:-2.4+.2*t,1.4,.44,var=.1); return a,c,t
@skull
def ankylo():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-17,0,0,5,3),(-15,0,1,6.4,4.4),(-8,0,2.4,8.6,5.6),(0,0,3.4,11.6,6),(8,0,3.8,13.6,5.8),(12,0,3.8,12.6,5)],p=.62)
    for i in range(5):
        for j in range(-2,3):
            x=-12+i*5.4; w=6.6+i*1.4; a.ball((x+(j%2)*2.6,j*w/2.2,6.6+i*.75-abs(j)*.35),(2.35,1.9+i*.28,2.2),ivory,n=8,k=6,power=.7)
    for m in pair:
        a.tube([(8,m*11,7),(12,m*14.4,10.6),(17,m*17,15)],[4,2.7,.3],ivory,12); a.tube([(7,m*11.4,0),(9.6,m*14.4,-4),(11.4,m*16,-8)],[3.4,2.4,.3],ivory,12)
    hole(c,-14.6,1.8,1.7,1.7,y0=2.2); hole(c,1,3.2,2.7,2.3); hole(c,8.4,2,1.4,1.7)
    J=(10,-3); jaw=[(-15.6,3.2,-4.4,1.3,1.4),(-7,5.4,-4.6,1.5,2.1),(2,7.6,-4,1.7,2.6),(10.6,9.4,-3.2,1.5,1.7)]; loft(a,hinge(jaw,J,10),mirror=True)
    teeth(t,-13,1,13,lambda t:4+2.8*t,lambda t:-1.6+.2*t,1.4,.5,var=.1); return a,c,t
@skull
def brachio():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-22,0,-1,3.6,3),(-19,0,.6,5.4,4.6),(-12,0,1.8,5.6,4.8),(-5,0,3.6,6.4,6.2),(2,0,6,7.4,8),(9,0,7.4,7.2,7.4),(13,0,7.6,5.8,5.6)])
    a.tube([(-9,0,5),(-6,0,13),(0,0,18.4),(6,0,17.4),(10,0,12.6)],[2.2,2.2,2,2,2],ivory,12)
    for m in pair: a.pill((8,m*6.6,3),(11,m*6.4,-4),1.6,ivory)
    hole(c,-.4,13.2,3.8,2.6,0); hole(c,-5.6,4,3.4,2.4,-20); hole(c,3.2,5.4,2.5,2.7); hole(c,9.2,5.4,1.4,3.2,-14)
    J=(10,-4); jaw=[(-20,2.6,-5.6,1.7,2),(-12,4.4,-5.4,1.4,2.2),(-2,5.4,-4.8,1.4,2.4),(10.6,6.6,-4.2,1.3,1.5)]; loft(a,hinge(jaw,J,14),mirror=True); f=rot((0,-14,0)); low=lambda x,z:f@Vector((x-J[0],0,z-J[1]))+Vector((J[0],0,J[1]))
    y=lambda t:3.2+2.6*min(1,t*2.6); teeth(t,-21.6,-6,13,y,lambda t:-2.9+.8*t,3.6,.78,curve=.1,var=.12); a0,b0=low(-20.4,-3.8),low(-6,-3.4); teeth(t,a0.x,b0.x,12,lambda t:2.8+1.9*min(1,t*2.6),lambda t:a0.z+(b0.z-a0.z)*t,3,.66,False,.1,.12); return a,c,t
@skull
def ptera():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-34,0,-1,.4,.4),(-24,0,.2,1.2,1.4),(-12,0,1.8,1.9,2.8),(-2,0,3.6,2.8,4.4),(6,0,5,3.8,4.8),(10,0,5.4,3,3.6)]); a.tube([(4,0,8),(12,0,12.6),(20,0,16),(27,0,18)],[2.6,2.1,1.4,.3],ivory,10)
    hole(c,-6,3,4.4,1.7,-10); hole(c,4,6,1.9,2); jaw=[(-31,.4,-1.4,.5,.5),(-14,1.2,-1.6,.8,1),(6,2.9,-1,.9,1.4)]; loft(a,hinge(jaw,(6,-1),11),mirror=True); return a,c,t
@skull
def plesio():
    a,c,t=Shape('a'),Shape('c'),Shape('t')
    shell(a,c,[(-19,0,.6,2.6,1.6),(-15,0,1.6,4.2,3),(-7,0,2.8,5.6,4),(2,0,3.6,7,4.6),(10,0,3.4,6.6,4),(14,0,3.2,4.6,2.8)]); hole(c,-5,5,2.4,2); hole(c,5.6,4.4,3.4,2.4); hole(c,-11,3.6,1.1,.9)
    J=(12,-1.4); jaw=[(-18,1.8,-2.4,1.3,1.1),(-6,4.6,-2.4,1.2,1.5),(12.6,6.4,-1.6,1.2,1.4)]; loft(a,hinge(jaw,J,15),mirror=True); f=rot((0,-15,0)); low=lambda x,z:f@Vector((x-J[0],0,z-J[1]))+Vector((J[0],0,J[1]))
    teeth(t,-18.4,-1,13,lambda t:2.4+2.6*t,lambda t:-.7+.3*t,lambda t:4.4-2*t,.46); a0,b0=low(-17.6,-1.6),low(-2,-1.2); teeth(t,a0.x,b0.x,12,lambda t:1.9+2.8*t,lambda t:a0.z+(b0.z-a0.z)*t,lambda t:3.8-1.6*t,.42,False); return a,c,t

def head(kind,tris=8500,voxel=.55):
    """Carving is slow, so results can be kept in the folder named by FOSSIL_CACHE until this file changes."""
    import os,pickle,hashlib
    from pathlib import Path
    keep=os.environ.get('FOSSIL_CACHE'); m=Shape(kind)
    if keep:
        file=Path(keep)/(kind+'-%d-%s.pkl'%(tris,hashlib.md5(Path(__file__).read_bytes()).hexdigest()[:10]))
        if file.exists(): v,m.faces,m.colors,m.flats=pickle.loads(file.read_bytes()); m.vertices=[Vector(p) for p in v]; return m
    a,c,t=SK[kind](); v,f=carve(a,c,voxel,tris); m.mesh(v,f,ivory); age(m); m.place(t)
    if keep: file.write_bytes(pickle.dumps(([tuple(p) for p in m.vertices],m.faces,[tuple(c) for c in m.colors],m.flats)))
    return m
def plinth(m,w,d,h=1.):
    for z,q,t,c in ((2.5*h,0,5*h,wood),(5.6*h,2.4,1.8*h,gold),(8.2*h,4,4*h,green)): m.box((0,0,z),(w-q,d-q,t),c,bevel=1.1)
    m.box((0,-d/2-.1,4*h),(w*.34,1.2,5*h),gold,bevel=.5)
    for z in (-1,1): m.box((0,-d/2-.8,4*h+z),(w*.24,.3,.55),wood)
    for s in pair: m.ball((s*w*.145,-d/2-.8,4*h),(.45,.35,.45),wood,n=8,k=5)

NAMES=dict(Rex='rex',Baryonyx='baryonyx',Raptor='raptor',Tricera='tricera',Pachy='pachy',Para='para',Ankylo='ankylo',Brachio='brachio')
FOOT=-15.5          # Same resting height as SM_FossilAmmonite.
def display(name):
    m=Shape('SM_FossilSkull'+name); h=head(NAMES[name]); v=[Vector(q) for q in h.vertices]
    lo,hi=[Vector([f(p[i] for p in v) for i in range(3)]) for f in (min,max)]; k=min(50/(hi.x-lo.x),33/(hi.z-lo.z),40/(hi.y-lo.y)); c=(lo+hi)/2
    plinth(m,46,26,.8); top=8.2; drop=2.4
    m.rod((0,0,top),(0,0,top+drop+(c.z-lo.z)*k*1.04),1.1,gold,10); m.rings([(top-.2,4,4),(top+.8,3.6,3.6),(top+1.4,1.6,1.6)],gold,18)
    q=rot((0,0,20)); m.mesh([q@((p-Vector((c.x,c.y,lo.z)))*k)+Vector((0,0,top+drop)) for p in v],h.faces,list(h.colors)); m.flats.clear()
    m.vertices=[Vector(p)+Vector((0,0,FOOT)) for p in m.vertices]; return m

# ---------------------------------------------------------------- full skeletons on the older 2x1 plinth
def base2(m):
    for z,d,h,c in [(4,0,8,wood),(9,4,3,gold),(14,7,8,green)]: m.box((0,0,z),(186-d,63-d,h),c,bevel=2)
    m.box((0,-30,12),(28,3,9),gold,bevel=1)
    for x in (-11,11): m.ball((x,-32,12),(1,1,1),wood)
    for z in (11,14): m.box((0,-32,z),(15,1,.9),wood)
def curve(P,step):
    P=[Vector((p[0],p[1] if len(p)>2 else 0,p[-1])) for p in P]; Q=[P[0]*2-P[1]]+P+[P[-1]*2-P[-2]]; out=[]
    for a,b,d,e in zip(Q,Q[1:],Q[2:],Q[3:]):
        n=max(1,round((d-b).length/step))
        for i in range(n): t=i/n; out.append(.5*((2*b)+(d-a)*t+(2*a-5*b+4*d-e)*t*t+(3*b-a-3*d+e)*t**3))
    return out+[P[-1]]
def spine(m,P,size,step=3.6,spines=lambda t:1.5,trans=None):
    p=curve(P,step); n=len(p); m.tube(p,[size(i/(n-1))*.62 for i in range(n)],shadow,7)
    for i,q in enumerate(p):
        t=i/(n-1); s=size(t); d=(p[min(i+1,n-1)]-p[max(i-1,0)]).normalized(); r=d.to_track_quat('X','Z'); up=r@Vector((0,0,1))
        m.ball(q,(step*.4,s,s),ivory,r,n=10,k=5,power=.75)
        h=spines(t)
        if h: m.pill(q+up*s*.6,q+up*(s+h)+d*h*.3,max(.4,s*.3),ivory,max(.3,s*.2),n=7,k=5)
        if trans and trans(t):
            for y in pair: m.pill(q,q+r@Vector((0,y*trans(t),s*.3)),s*.28,ivory,n=6,k=5)
    return p
def ribs(m,p,i0,i1,wide,deep,r=1.,back=4):
    n=i1-i0
    for k in range(n+1):
        q=p[i0+k]; g=sin(pi*(k+1.2)/(n+2.6))**.6
        for s in pair: m.tube([q,q+Vector((.5,s*wide*g*.72,-1)),q+Vector((back*.35,s*wide*g,-deep*g*.4)),q+Vector((back*.8,s*wide*g*.8,-deep*g*.78)),q+Vector((back,s*wide*g*.24,-deep*g))],[r,r*1.1,r,r*.85,r*.6],ivory,6)
def long(m,a,b,r,ends=1.5):
    a,b=Vector(a),Vector(b); d=b-a; m.tube([a,a+d*.14,a+d*.5,a+d*.86,b],[r*1.25,r*.95,r*.72,r*.92,r*1.2],ivory,9)
    q=d.to_track_quat('Z','X')
    for e in (a,b):
        for s in pair: m.ball(e+q@Vector((0,s*r*.55,0)),(r*ends*.85,r*ends*.7,r*ends*.8),ivory,n=9,k=6)
def limb(m,joints,r,toes=3,toe=5,fan=.4,claw=True):
    for i,(a,b) in enumerate(zip(joints,joints[1:])):
        if i==1:
            for s in pair: long(m,Vector(a)+Vector((s*r*.5,0,0)),Vector(b)+Vector((s*r*.4,0,0)),r*.6)
        else: long(m,a,b,r*(1 if i==0 else .62))
    e=Vector(joints[-1])
    for k in range(toes):
        y=(k-(toes-1)/2)*fan; d=Vector((-cos(y),sin(y),-.12)); m.pill(e,e+d*toe*.62,r*.34,ivory,n=8,k=5)
        if claw: m.tube([e+d*toe*.6,e+d*toe+Vector((0,0,.4)),e+d*toe*1.4+Vector((0,0,-1))],[r*.36,r*.26,.05],'E9C78E',6)
        else: m.pill(e+d*toe*.6,e+d*toe,r*.38,ivory,n=8,k=5)
def girdle(m,q,w,l=9,up=5,front=False):
    for s in pair:
        if front: m.pill(q+Vector((3,s*w*.75,up*.3)),q+Vector((-5,s*w,-l)),2.6,ivory,1.1,n=10,k=7)
        else: m.pill(q+Vector((-l*.8,s*w*.55,up*.3)),q+Vector((l*.8,s*w*.55,up*.5)),up*.8,ivory,1.3,n=12,k=8); m.pill(q+Vector((0,s*w*.7,-2)),q+Vector((-7,s*w*.3,-12)),1.3,ivory,n=8,k=6); m.pill(q+Vector((0,s*w*.7,-2)),q+Vector((9,s*w*.3,-12)),1.2,ivory,n=8,k=6)
def put_head(m,kind,p,k,tilt=0,tris=3000,joint=(17,8)):
    h=head(kind,tris,.8); q=rot((0,tilt,0)); m.mesh([Vector(p)+q@((Vector(v)-Vector((joint[0],0,joint[1])))*k) for v in h.vertices],h.faces,list(h.colors))
def near(p,x): return min(range(len(p)),key=lambda i:abs(p[i].x-x))
def rods(m,p,xs):
    start=len(m.vertices)
    for x in xs: q=p[near(p,x)]; m.rod((q.x,0,18),(q.x,0,q.z-1),.8,gold,8); m.rings([(17.8,3,3),(19,2.6,2.6),(20,.9,.9)],gold,14,(q.x,0,0))
    m.brass=(start,len(m.vertices))
bell=lambda t,c=.42,w=.3,a=1.1,b=2.4:a+b*math.exp(-((t-c)/w)**2)
def spino():
    m=Shape('SM_BonesSpino'); p=spine(m,[(-60,92),(-52,90),(-44,80),(-34,76),(-20,80),(-4,80),(12,76),(30,70),(52,62),(72,54),(89,48)],lambda t:bell(t),3.7,lambda t:1.2+31*max(0,sin(pi*(t-.17)/.42) if .17<t<.59 else 0)**.7)
    ribs(m,p,near(p,-31),near(p,4),10,24); girdle(m,p[near(p,14)],8); girdle(m,p[near(p,-32)],9,12,front=True); rods(m,p,(-14,50)); put_head(m,'baryonyx',(-59,0,92),.62,-6)
    for s in pair:
        limb(m,[(14,s*8,73),(2,s*11,52),(15,s*11,34),(8,s*11,20.5)],2.5,3,7); limb(m,[(-36,s*9,66),(-29,s*11,54),(-39,s*11,46),(-43,s*11,42)],1.5,3,5)
    return m
def b_para():
    m=Shape('SM_BonesPara'); p=spine(m,[(-54,100),(-47,96),(-43,84),(-34,75),(-18,75),(0,76),(16,72),(38,66),(62,58),(89,50)],lambda t:bell(t),3.7,lambda t:2+4.5*max(0,sin(pi*(t-.1)/.9)))
    ribs(m,p,near(p,-31),near(p,6),10.5,25); girdle(m,p[near(p,18)],8); girdle(m,p[near(p,-32)],9,12,front=True); rods(m,p,(-10,54)); put_head(m,'para',(-54,0,101),.62,-4,joint=(10,6))
    for s in pair: limb(m,[(18,s*8,70),(7,s*11,50),(20,s*11,33),(14,s*11,20.5)],2.6,3,6,.45,False); limb(m,[(-35,s*9,63),(-29,s*11,48),(-35,s*11,31),(-37,s*11,21)],1.7,3,4,.4,False)
    return m
def b_pachy():
    m=Shape('SM_BonesPachy'); p=spine(m,[(-50,90),(-44,86),(-40,76),(-30,70),(-14,71),(4,69),(20,65),(42,60),(66,56),(88,53)],lambda t:bell(t),3.7,lambda t:2.4)
    ribs(m,p,near(p,-27),near(p,8),9,21); girdle(m,p[near(p,20)],8); girdle(m,p[near(p,-28)],8,10,front=True); rods(m,p,(-8,54)); put_head(m,'pachy',(-50,0,92),.64,-8,joint=(14,5))
    for s in pair: limb(m,[(20,s*8,63),(8,s*10,47),(21,s*10,32),(15,s*10,20.5)],2.3,3,6); limb(m,[(-31,s*8,60),(-26,s*10,50),(-34,s*10,44),(-37,s*10,41)],1.2,4,3.4)
    return m
def b_ankylo():
    m=Shape('SM_BonesAnkylo'); p=spine(m,[(-52,54),(-44,55),(-34,58),(-18,62),(0,63),(18,60),(38,51),(60,44),(80,41)],lambda t:bell(t,a=1.4,b=2.6),3.8,lambda t:1.2)
    ribs(m,p,near(p,-32),near(p,14),17,23,1.2); girdle(m,p[near(p,20)],14,11); girdle(m,p[near(p,-33)],13,10,front=True); rods(m,p,(-6,56)); put_head(m,'ankylo',(-52,0,53),.62,-6,joint=(13,5))
    for i in range(10):         # Rows of armour float over the ribs, held by the spine line.
        q=p[near(p,-36+i*9.4)]; g=max(.35,sin(pi*min(1,(i+1.6)/9)))
        for j in range(-3,4):
            a=j*.4; m.ball(q+Vector((0,20*g*sin(a),4.5+5*g*cos(a)-abs(j)*2.6*g)),(3.4,2.9*g+.5,2),'F0CC90',(-math.degrees(a)*1.1,0,0),n=10,k=6,power=.8)
        for s in pair: m.tube([q+Vector((0,s*19*g,-3)),q+Vector((3,s*25*g,-3)),q+Vector((7,s*28.5*g,-1))],[2.6*g,1.7*g,.1],'E9C78E',9)
    m.ball((82,0,41),(6,3.6,4.6),ivory,n=16,k=10)
    for s in pair: m.ball((82,s*5.4,41),(6.8,5.2,4.8),ivory,n=16,k=10); limb(m,[(20,s*14,57),(13,s*17,40),(21,s*17,27),(17,s*17,20.5)],3,4,4.4,.4,False); limb(m,[(-34,s*14,52),(-28,s*18,38),(-33,s*17,27),(-35,s*17,20.5)],2.7,4,4.4,.4,False)
    return m
def b_ptera():
    m=Shape('SM_BonesPtera'); p=spine(m,[(-30,98),(-24,92),(-18,84),(-10,80),(0,78),(10,75),(20,71),(28,69)],lambda t:bell(t,.5,.3,1,1.5),3,lambda t:1.2)
    ribs(m,p,near(p,-14),near(p,6),7,14,.8,3); m.ball((-7,0,66),(8,4.4,3),ivory,n=16,k=9); girdle(m,p[near(p,14)],5,5,3); rods(m,p,(2,)); put_head(m,'ptera',(-30,0,99),.72,8,joint=(8,5))
    for s in pair:              # Wings sweep out to the sides of the plinth, seen from the front.
        a=Vector((-12,s*6,80)); e=Vector((2,s*18,92)); w=Vector((-14,s*26,99)); long(m,a,e,2.2); long(m,e+Vector((0,0,.8)),w+Vector((0,0,.8)),1.5); long(m,e-Vector((0,0,.8)),w-Vector((0,0,.8)),1.1)
        prev=w
        for q,r in (((10,s*28.5,104),1.4),((36,s*29.5,101),1.15),((60,s*30,92),.9),((82,s*30,79),.7)): long(m,prev,q,r); prev=Vector(q)
        for k in range(3): m.tube([w,w+Vector((-4,s*(k-1)*1.6,-1)),w+Vector((-7,s*(k-1)*2.4,-3.6))],[.7,.55,.05],ivory,6)
        limb(m,[(15,s*4.6,72),(20,s*8,61),(27,s*8,51),(29,s*8,45)],1.2,4,4,.3)
    return m
def b_plesio():
    m=Shape('SM_BonesPlesio'); p=spine(m,[(-76,86),(-68,83),(-57,75),(-47,65),(-36,57),(-22,54),(-4,55),(14,54),(32,50),(52,46),(72,43),(88,41)],lambda t:bell(t,.58,.22,1.1,2.1),3.5,lambda t:1.8+1.4*sin(pi*t))
    ribs(m,p,near(p,-27),near(p,22),14,19,1.1); rods(m,p,(-16,24)); put_head(m,'plesio',(-76,0,87),.46,-4,joint=(14,3))
    for k in range(9):
        x=-20+k*5; m.tube([(x,-9,37),(x+1,0,35.4),(x,9,37)],[.7,1,.7],ivory,7)
    for s in pair:
        for x,l,sw in ((-24,1.,.55),(24,.92,.75)):
            o=Vector((x,s*11,44)); d=Vector((sw,s*.62,-.32)).normalized(); side=Vector((d.y*s,-d.x*s,0)).normalized()*1.; long(m,o,o+d*11*l,2.7)
            for r in range(5):
                for f in range(8 if r in (1,2) else 7):
                    a=o+d*(13+f*2.9)*l+side*((r-2)*2.0*(1-f*.075)); m.pill(a,a+d*1.7*l,.95*(1-f*.07),ivory,.75*(1-f*.07),n=7,k=5)
        m.pill((-24,s*3,40),(-18,s*11,44),2.6,ivory,1.4); m.pill((24,s*3,40),(22,s*11,44),2.6,ivory,1.4)
    return m
def mount(f):
    def go():
        m=f(); age(m,0,5.,14); i,j=m.brass; m.colors[i:j]=[lin(gold)]*(j-i); b=Shape(m.name); base2(b); b.place(m); b.flats=set(i for i in b.flats)
        lo,hi=[Vector([g(v[i] for v in b.vertices) for i in range(3)]) for g in (min,max)]; k=min(1,190/(hi.x-lo.x),94/(hi.y-lo.y)); c=(lo+hi)/2
        b.vertices=[(Vector(v)-Vector((c.x,c.y,lo.z)))*k for v in b.vertices]; return b
    return go
SKELETONS=[mount(f) for f in (spino,b_ankylo,b_para,b_pachy,b_ptera,b_plesio)]

def common():
    """What a buried fossil looks like before it is cleaned: a split rock with bone showing."""
    m=Shape('SM_FossilCommon'); a=Shape('a'); rng=random.Random(8)
    a.ball((0,2,-5.6),(17,12.6,10),ivory,n=20,k=12,power=.8); a.ball((9,0,-9),(9,10,6.6),ivory); a.ball((-10,1,-9),(9,10,6.6),ivory)
    v,f=carve(a,None,1.1,900,1.5); v=[Vector((p.x,p.y,max(p.z,FOOT))) for p in v]; m.mesh(v,f,'A98D6C',False)
    for i,p in enumerate(v): m.colors[i]=tuple(tint(mix('5E4633','A07C58',min(1,max(0,(p.z+14)/17))),1+.14*noise.noise(p*.3)))
    o=Shape('o'); q=lambda x,y,z:Vector((x,y,z)); A,B=q(-11,-10.4,-8.6),q(9.4,-9.6,4.4); long(o,A,B,2.7,1.7)
    s=[]
    for i in range(34): t=i/33; r=.6+4.3*t; an=t*tau*2+1.2; s.append((8+r*cos(an),-10.6-.4*t,-7.6+r*sin(an)))
    o.tube(s,[.5+1.15*i/33 for i in range(34)],[mix(shadow,ivory,.25+.75*(i%4!=0)) for i in range(34)],8)
    for i,(x,z) in enumerate(((-8,1.6),(-4.4,4))): o.tube([(x,-7.4,z),(x+1,-9.4,z-1.6),(x+3,-9.7,z-3)],[1.1,1,.5],ivory,7)
    age(o,0,5.,16); m.place(o); return m
SKULLS=[(lambda n=n:display(n)) for n in NAMES]
