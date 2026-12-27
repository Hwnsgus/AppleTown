"""Orthographic 3D product sheet of all playable furniture. Run in background Blender."""
import os
import sys
from pathlib import Path
from math import pi, radians, cos, sin

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).parent))
from build_furniture_library import BLEND, ROOT, roster
from meshkit import lin
from studio import studio, render

W, H = 2120, 2360
PAPER, MILK, INK, TEAL, GOLD = 'FAF3E2', 'FFFDF7', '213D3A', '0E7564', 'FFC551'
WASH = ['CEECDD', 'D8E9FA', 'FBE0B8', 'FEE7A8', 'FFD8CA', 'CBEAEF', 'E7DFF8', 'DBEABB']


def stock(color):
    mat = bpy.data.materials.get('Paper' + color)
    if mat:
        return mat
    mat = bpy.data.materials.new('Paper' + color)
    if not mat.node_tree:
        mat.use_nodes = True
    tree = mat.node_tree
    light = tree.nodes.new('ShaderNodeEmission')
    light.inputs[0].default_value = (*lin(color), 1)
    output = next(n for n in tree.nodes if n.type == 'OUTPUT_MATERIAL')
    tree.links.new(light.outputs[0], output.inputs['Surface'])
    mat.cycles.emission_sampling = 'NONE'
    return mat


def paper(data, color):
    obj = bpy.data.objects.new('Print', data)
    bpy.context.scene.collection.objects.link(obj)
    obj.visible_shadow = obj.visible_diffuse = obj.visible_glossy = False
    obj.visible_transmission = obj.visible_volume_scatter = False
    data.materials.append(stock(color))
    return obj


def card(left, top, w, h, r, color, z=-3):
    points = []
    for i, (cx, cy) in enumerate([(w-r, r), (w-r, h-r), (r, h-r), (r, r)]):
        for j in range(13):
            a = pi * .5 * (i-1+j/12)
            points.append((left + cx + r*cos(a), H - top - cy - r*sin(a), z))
    geo = bpy.data.meshes.new('Rounded')
    geo.from_pydata(points, [], [list(reversed(range(len(points))))])
    paper(geo, color)


def label(title, x, y, height, width, color=INK):
    data = bpy.data.curves.new('Name', type='FONT')
    data.font, data.body = FONT, title
    data.align_x = data.align_y = 'CENTER'
    data.size = 100
    obj = paper(data, color)
    # Use actual glyph bounds so Korean and numeric labels share the same visual baseline.
    obj.location = (x, H-y, 0)
    labels.append((obj, width, height))


def fit_text():
    bpy.context.view_layer.update()
    for obj, width, height in labels:
        size = min(width/obj.dimensions.x, height/obj.dimensions.y)
        coords = [Vector(v) for v in obj.bound_box]
        obj.location -= size*(sum(coords, Vector())/len(coords))
        obj.scale = (size,)*3


def display(entry, cx, cy):
    obj = bpy.data.objects[entry['mesh']]
    angle = 46 if entry['depth'] == 2 or entry['mesh'] == 'SM_FloorLight' else 62
    pose = Matrix.Rotation(radians(-angle), 4, 'X') @ Matrix.Rotation(radians(23), 4, 'Z')
    points = [pose @ v.co for v in obj.data.vertices]
    low = Vector([min(p[i] for p in points) for i in range(3)])
    high = Vector([max(p[i] for p in points) for i in range(3)])
    size = min(182/(high.x-low.x), 130/(high.y-low.y))
    center = (low+high)*.5
    offset = Vector((cx, H-cy, size*(center.z-low.z)+12)) - center*size
    obj.matrix_world = Matrix.Translation(offset) @ Matrix.Scale(size, 4) @ pose


def compose():
    groups, rows = roster()
    assert len(groups) == 8 and len(rows) == 48
    cam = studio((W/2, H/2, 0), H, (0, 0, 1), (W, H), 64)
    cam.rotation_euler = (0, 0, 0)
    scene = bpy.context.scene
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.look = 'None'
    background = next(n for n in scene.world.node_tree.nodes if n.type == 'BACKGROUND')
    background.inputs[1].default_value = .45
    for lamp in bpy.data.lights:
        lamp.energy *= .33
    scene.cycles.max_bounces = 2
    scene.cycles.diffuse_bounces = 1
    scene.cycles.use_denoising = True
    scene.cycles.adaptive_threshold = .014
    scene.cycles.adaptive_min_samples = 16
    card(-12, -12, W+24, H+24, 2, PAPER, -9)
    card(47, 32, W-94, 137, 43, '145E55', -6)
    card(82, 61, 82, 82, 40, TEAL, -5)
    card(98, 84, 24, 38, 4, MILK)
    card(124, 84, 24, 38, 4, GOLD)
    for y in (94, 101, 108):
        card(104, y, 12, 2.5, 1.1, TEAL, -1)
    label('사과마을   가구 도감', 422, 99, 53, 462, MILK)
    label('섬과 집에서 함께 쓰는 가구', 963, 103, 25, 443, 'C3E7D1')
    label('기존 14종   +   신규 34종', 1615, 102, 25, 390, MILK)
    card(1842, 64, 184, 73, 36, GOLD)
    label('총 48종', 1934, 100, 32, 145)
    for i, (key, name) in enumerate(groups.items()):
        items = [item for item in rows if item['group'] == key]
        y = 194 + 258*i
        card(47, y, 242, 244, 30, WASH[i])
        card(130, y+38, 76, 43, 21, MILK, -1)
        label(f'{i+1:02}', 168, y+60, 23, 56, TEAL)
        label(name, 168, y+123, 32, 206)
        new_count = sum(row['source'].stem == 'Catalog' for row in items)
        label(f'신규 {new_count}종', 168, y+178, 21, 156, '44665C')
        for j, item in enumerate(items):
            x = 303 + j*297
            cx = x+142
            card(x, y, 284, 244, 26, MILK)
            card(x+14, y+10, 48, 30, 14, WASH[i], -1)
            label(f"{item['number']:02}", x+38, y+25, 17, 36)
            label(f"{item['width']}×{item['depth']}", x+237, y+25, 17, 55, '547369')
            display(item, cx, y+103)
            label(item['label'], cx, y+188, 25, 258)
            label(f"{item['price']}닢", cx, y+222, 18, 150, TEAL)
    label('왼쪽은 도감 번호, 오른쪽은 배치 칸 수입니다. 가격은 가구 한 개를 기준으로 합니다.', 638, H-55, 22, 1160, '48685D')
    card(W-446, H-83, 397, 57, 28, 'D7EBDC')
    label('G   가구 도감      I   가방      B   꾸미기', W-248, H-55, 21, 355, '196159')
    fit_text()
    if '--proof' in sys.argv:
        scene.render.resolution_percentage = 48
        scene.cycles.samples = 12
        render(ROOT / 'Saved/DecorQA/FurnitureIndex.png')
    else:
        render(ROOT / 'Docs/Gallery/FurnitureIndex.png')


if __name__ == '__main__':
    assert bpy.app.background, 'Use a separate process'
    bpy.ops.wm.open_mainfile(filepath=str(BLEND), load_ui=True, use_scripts=False)
    labels = []
    default_font = Path(os.environ.get('SystemRoot', 'C:/Windows')) / 'Fonts/malgunbd.ttf'
    FONT = bpy.data.fonts.load(os.environ.get('TOWN_KOREAN_FONT', str(default_font)))
    compose()
