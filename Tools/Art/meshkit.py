"""Compact parametric mesh tools. Units are centimetres, local forward in the studio is -Y."""
import bpy
import bmesh
import json
import math
import os
import random
import sys
from pathlib import Path
from math import cos, sin, pi, tau, sqrt, radians, exp
from mathutils import Quaternion, Vector, Euler, Matrix

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'ArtSource'
FBX = ROOT / 'Intermediate' / 'Orchard' / 'Meshes'
for p in [OUT, FBX, OUT/'Icons', OUT/'Audio', ROOT/'Docs'/'Gallery']:
    p.mkdir(exist_ok=True, parents=True)

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = .01
    bpy.context.preferences.filepaths.save_version = 0

def lin(c):
    if not isinstance(c,str):
        return c
    def conv(k):
        v = int(k,16)/255.
        return v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4
    return tuple(conv(c[i:i+2]) for i in [0,2,4])

def tint(c,f):
    return tuple(min(k*f,1.) for k in lin(c))

def mix(c1,c2,a):
    return tuple(x*(1-a)+y*a for x,y in zip(lin(c1),lin(c2)))

def mat():
    m = bpy.data.materials.get('OrchardPaint')
    if m: return m
    m = bpy.data.materials.new('OrchardPaint')
    m.use_nodes = True
    tree = m.node_tree
    b = next(node for node in tree.nodes if node.type=='BSDF_PRINCIPLED')
    b.inputs['Roughness'].default_value = .64
    v = tree.nodes.new('ShaderNodeVertexColor')
    v.layer_name = 'Paint'
    v.location = (-580,300)
    tree.links.new(v.outputs[0],b.inputs['Base Color'])
    return m

def rot(r):
    if isinstance(r,Quaternion): return r
    return Euler(tuple(map(radians,r))).to_quaternion()

class Shape:
    def __init__(self,name):
        self.name = name
        self.vertices = []
        self.faces = []
        self.colors = []
        self.flats = set()
        self.top_faces = 0

    def mesh(self,v,f,c,smooth=True):
        start = len(self.vertices)
        self.vertices.extend(v)
        if not smooth:
            self.flats.update(range(len(self.faces),len(self.faces)+len(f)))
        self.faces.extend(tuple(i+start for i in face) for face in f)
        if isinstance(c,list): self.colors.extend([lin(cl) for cl in c])
        else: self.colors.extend([lin(c)]*len(v))

    def place(self, other, p=(0,0,0), r=(0,0,0), scale=(1,1,1)):
        q=rot(r)
        self.flats.update(len(self.faces)+i for i in other.flats)
        self.mesh([Vector(p)+q@Vector((x*scale[0],y*scale[1],z*scale[2])) for x,y,z in other.vertices],other.faces,other.colors)

    def rings(self,rows,c,n=20,p=(0,0,0),r=(0,0,0),detail=None,smooth=True,power=1.):
        # Each row is z, radius x, radius y, optional x and y offsets.
        vs=[]; fs=[]; cs=[]
        q = rot(r)
        sp = lambda a: math.copysign(abs(a)**power,a)
        for j,row in enumerate(rows):
            z,x,y,*rest=row
            dx,dy=(rest+[0,0])[:2]
            for i in range(n):
                a=tau*i/n
                u=Vector((dx+x*sp(cos(a)),dy+y*sp(sin(a)),z))
                if detail: u = Vector(detail(u,a,j))
                vs.append(Vector(p)+q@u)
                cs.append(c[j] if isinstance(c,list) else c)
                if j:
                    a0=(j-1)*n+i; a1=(j-1)*n+(i+1)%n
                    fs.append((a0,a1,a1+n,a0+n))
        fs+=[tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))]
        self.mesh(vs,fs,cs,smooth)
        self.flats.update([len(self.faces)-1,len(self.faces)-2])

    def ball(self,p,s,c,r=(0,0,0),n=16,k=10,power=1.,gradient=.14,detail=None):
        if isinstance(s,(float,int)):s=(s,s,s)
        rows=[]; cs=[]
        for j in range(k):
            t=pi*((j+.23)/(k-.54)-.5)
            h=math.copysign(abs(sin(t))**power,sin(t))
            radius=cos(t)**power
            rows.append((h*s[2],radius*s[0],radius*s[1]))
            cs.append(tint(c,1+gradient*h))
        self.rings(rows,cs,n,p,r,detail,power=power)

    def pill(self,a,b,r,c,ry=None,n=14,**kwargs):
        d=Vector(b)-Vector(a)
        self.ball((Vector(a)+Vector(b))*.5,(r,ry or r,d.length*.5+r*.55),c,d.to_track_quat('Z','Y'),n,**kwargs)

    def tube(self,path,r,c,n=10,smooth=True):
        rad=r if isinstance(r,list) else [r]*len(path)
        vs=[]; fs=[]; cs=[]
        pts=list(map(Vector,path))
        prev=None
        for j,p in enumerate(pts):
            z=(pts[min(j+1,len(pts)-1)]-pts[max(0,j-1)]).normalized()
            ref=prev if prev!=None else (Vector((0,1,0)) if abs(z.y)<.88 else Vector((1,0,0)))
            x=(ref-z*ref.dot(z)).normalized(); y=z.cross(x)
            prev=x
            for i in range(n):
                a=tau*i/n
                vs.append(p+(x*cos(a)+y*sin(a))*rad[j])
                cs.append(c[j] if isinstance(c,list) else c)
                if j:
                    a0=(j-1)*n+i; a1=(j-1)*n+(i+1)%n
                    fs.append((a0,a1,a1+n,a0+n))
        fs+=[tuple(reversed(range(n))),tuple(range(len(vs)-n,len(vs)))]
        self.mesh(vs,fs,cs,smooth)
        self.flats.update([len(self.faces)-1,len(self.faces)-2])

    def rod(self,a,b,r,c,n=12,smooth=True):
        self.tube([a,b],r,c,n,smooth)

    def hoop(self,p,r,w,c,turn=(0,0,0),n=24,k=7):
        q=rot(turn)
        rx,ry=r if isinstance(r,(tuple,list)) else (r,r)
        self.tube([Vector(p)+q@Vector((rx*cos(tau*i/n),ry*sin(tau*i/n),0)) for i in range(n+1)],w,c,k)

    def box(self,p,d,c,r=(0,0,0),bevel=0):
        a,b,h=[s*.5 for s in d]
        if bevel:
            # Explicit bevels keep small props readable even without normal maps.
            t=min(a*.94,b*.94,h*.94,bevel)
            vs=[];fs=[];cs=[]
            q=rot(r)
            for j,(z,g) in enumerate([(-h,t),(-h+t,0),(h-t,0),(h,t)]):
                x,y=a-g,b-g
                e=max(.05,t-g)
                for i,(u,v) in enumerate([(x,-y+e),(x,y-e),(x-e,y),(-x+e,y),(-x,y-e),(-x,-y+e),(-x+e,-y),(x-e,-y)]):
                    vs.append(Vector(p)+q@Vector((u,v,z)))
                    cs.append(tint(c,[.85,.92,1.,1.04][j]))
                    if j:
                        a0=(j-1)*8+i;a1=(j-1)*8+(i+1)%8
                        fs.append((a0,a1,a1+8,a0+8))
            self.mesh(vs,fs+[tuple(reversed(range(8))),tuple(range(24,32))],cs,False)
        else:
            self.rings([(-h,a*sqrt(2),b*sqrt(2)),(h,a*sqrt(2),b*sqrt(2))],c,4,p,r,
                       lambda u,t,j:(a*(1 if cos(t+pi/4)>0 else -1),b*(1 if sin(t+pi/4)>0 else -1),u.z),False)

    def leaf(self,p,end,width,c,ridge=.18,normal=(0,0,1),n=5):
        d=Vector(end)-Vector(p)
        side=d.cross(Vector(normal)).normalized()
        if not side.length: side=Vector((1,0,0))
        up=side.cross(d).normalized()
        vs=[];cs=[];fs=[]
        for j in range(n+1):
            t=j/n
            w=width*(.09+.91*sin(pi*t)**.73)
            pt=Vector(p)+d*t+up*width*ridge*sin(pi*t)
            for i in range(4):
                vs.append(pt+[side*w,up*w*.27,-side*w,-up*w*.12][i])
                cs.append(tint(c,(.72+.39*t)*[1,1.1,.96,.85][i]))
                if j:
                    a=(j-1)*4+i;b=(j-1)*4+(i+1)%4
                    fs.append((a,b,b+4,a+4))
        self.mesh(vs,fs+[(3,2,1,0),tuple(range(n*4,n*4+4))],cs)

    def object(self, collection):
        mesh=bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.vertices,[],self.faces)
        mesh.update()
        for f in mesh.polygons: f.use_smooth = f.index not in self.flats
        bm=bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
        if self.top_faces:
            # Blender's volume heuristic can flip an open sea sheet below the origin.
            bm.normal_update()
            down=[f for f in bm.faces[:self.top_faces] if f.normal.z<0]
            if down:
                bmesh.ops.reverse_faces(bm,faces=down)
            bm.normal_update()
            assert all(f.normal.z>0 for f in bm.faces[:self.top_faces]),self.name
            print(self.name,'up-facing triangles and quads',self.top_faces,'reversed',len(down))
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()
        # Per-face island projection gives the vertex-painted surface a valid tangent basis.
        uv=mesh.uv_layers.new(name='PaintUV')
        for face in mesh.polygons:
            axis=max(range(3),key=lambda i:abs(face.normal[i]))
            a=(axis+1)%3; b=(axis+2)%3
            for index in face.loop_indices:
                v=mesh.vertices[mesh.loops[index].vertex_index].co
                uv.data[index].uv=(v[a]*.05,v[b]*.05)
        paint=mesh.color_attributes.new(name='Paint',type='BYTE_COLOR',domain='POINT')
        for i,c in enumerate(self.colors):
            paint.data[i].color=(*c,1)
        mesh.color_attributes.active_color=paint
        mesh.materials.append(mat())
        obj=bpy.data.objects.new(self.name,mesh)
        collection.objects.link(obj)
        return obj

MANIFEST = {}

def export(shape, folder, at=(0,0,0), pivot=(0,0,0), export_fbx=True):
    group=bpy.data.collections.get(folder)
    if not group:
        group=bpy.data.collections.new(folder)
        bpy.context.scene.collection.children.link(group)
    o=shape.object(group)
    o.data.transform(Matrix.Translation(-Vector(pivot)))
    if export_fbx:
        bpy.ops.object.select_all(action='DESELECT')
        o.select_set(True)
        bpy.context.view_layer.objects.active=o
        # With FBX axis_forward=-Y the editor imports (x,y,z) as (-y,-x,z).
        turn=Matrix.Rotation(-pi/2,4,'Z')
        o.data.transform(turn)
        bpy.ops.export_scene.fbx(filepath=str(FBX/(shape.name+'.fbx')),use_selection=True,axis_forward='-Y',
            axis_up='Z',apply_unit_scale=True,use_mesh_modifiers=True,object_types={'MESH'},bake_anim=False,
            use_tspace=False,mesh_smooth_type='FACE',colors_type='LINEAR',use_custom_props=False)
        o.data.transform(turn.inverted())
    o.location=Vector(at)+Vector(pivot)
    o.data.calc_loop_triangles()
    MANIFEST[shape.name]={'folder':folder,'pivot':list(pivot),'triangles':len(o.data.loop_triangles)}
    return o

def save(filename):
    bpy.context.view_layer.update()
    for a in bpy.context.screen.areas:
        if a.type=='VIEW_3D':
            s=a.spaces.active
            s.shading.type='SOLID'
            s.shading.color_type='VERTEX'
            s.shading.show_cavity=True
            s.shading.cavity_type='BOTH'
            s.overlay.show_overlays=False
            distance,angle,focus={
                'Residents':(1110,77,95),
                'Buildings':(1740,69,200),
                'Garden':(892,71,185),
                'Items':(640,77,62),
                'Landscape':(13500,32,20),
                'Rooms':(2910,55,150),
                'Facades':(3040,68,170),
                'Decoration':(895,54,47),
                'Furniture':(795,60,62),
                'Exhibits':(1700,48,50),
                'Catalog':(2730,48,60),
                'Market':(1650,60,70),
                'Cafe':(1500,60,120),
                'Startup':(760,60,50),
            }[filename]
            s.clip_start=.5
            s.clip_end=36000
            s.region_3d.view_distance=distance
            s.region_3d.view_rotation=Euler((radians(angle),0,0)).to_quaternion()
            s.region_3d.view_location=(0,0,focus)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT/(filename+'.blend')),compress=True)
    (OUT/(filename+'.json')).write_text(json.dumps(MANIFEST,indent=2),encoding='utf8')
