"""Assemble the playable furniture as local Blender assets. No FBX or UE files are touched."""
from pathlib import Path
from math import radians
from collections import defaultdict
import json
import re
import sys
import uuid

import bpy
from mathutils import Euler

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / 'ArtSource'
CODE = ROOT / 'Source/SubProject'
LIB = ART / 'Library'
BLEND = LIB / 'OrchardFurniture.blend'
CATS = LIB / 'blender_assets.cats.txt'


def text(path):
    return path.read_text(encoding='utf-8-sig')


def roster():
    # Keep the same data source as the game, including the Picket/Fence alias.
    names = text(CODE / 'Public/Core/Inventory/TownItems.h')
    specs = text(CODE / 'Private/Core/Inventory/TownItems.cpp')
    keys = dict(re.findall(r'inline const FName (\w+)\(TEXT\("(Furniture\.\w+)"\)\)', names))
    groups = dict(re.findall(r'case EGroup::(\w+): return LOCTEXT\("Group\w+",\s*"([^"]+)"\)', specs))
    groups.pop('All')
    sources = {}
    for manifest in sorted(ART.glob('*.json')):
        for name, entry in json.loads(text(manifest)).items():
            if entry['folder'] == 'Object/Furniture':
                assert name not in sources, name
                sources[name] = manifest.with_suffix('.blend')
    rows = []
    pattern = (r'\{(\w+),\s*\d+,\s*LOCTEXT\("\w+",\s*"([^"]+)"\),\s*LOCTEXT\("\w+",\s*"([^"]+)"\),'
               r'\s*TEXT\("(\w+)"\),\s*\{(\d+),\s*(\d+)\},\s*(\d+),\s*false,\s*EGroup::(\w+)\}')
    for num, fields in enumerate(re.findall(pattern, specs), 1):
        key, title, hint, art, width, depth, price, section = fields
        mesh = 'SM_' + art
        icon = ART / 'Icons' / ('T_' + art + '.png')
        assert icon.is_file() and mesh in sources and section in groups, key
        rows.append(dict(number=num, id=keys[key], label=title, hint=hint, mesh=mesh, icon=icon,
                         width=int(width), depth=int(depth), price=int(price), group=section, source=sources[mesh]))
    assert len(rows) == len(keys) == len({row['mesh'] for row in rows}), 'Update the TownItems parser'
    assert all(any(row['group'] == group for row in rows) for group in groups)
    return groups, rows


def section_id(key):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, 'urn:subproject:furniture:' + key))


def catalog_names(groups):
    return {key: f'{index:02} {label}' for index, (key, label) in enumerate(groups.items(), 1)}


def make_library(groups, rows):
    LIB.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    scene = bpy.context.scene
    scene.name = '사과마을 가구 도감'
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .01
    titles = catalog_names(groups)
    outliner = {}
    for key, title in titles.items():
        collection = bpy.data.collections.new(title)
        scene.collection.children.link(collection)
        outliner[key] = collection

    # Appended copies keep the combined file usable even on a computer without the source files.
    files = defaultdict(list)
    for entry in rows:
        files[entry['source']].append(entry['mesh'])
    for source, meshes in files.items():
        with bpy.data.libraries.load(str(source), link=False) as (available, copy):
            assert set(meshes) <= set(available.objects), source
            copy.objects = meshes
    columns = list(groups)
    height = max(sum(item['group'] == key for item in rows) for key in groups)
    for entry in rows:
        key = entry['group']
        collection = outliner[key]
        row = len(collection.objects)
        obj = bpy.data.objects[entry['mesh']]
        collection.objects.link(obj)
        obj.location = (228 * (columns.index(key) - (len(columns) - 1) / 2), 260 * ((height - 1) / 2 - row), 0)
        obj['ItemID'] = entry['id']
        obj['NameKO'] = entry['label']
        obj['Number'] = entry['number']
        obj['Tiles'] = [entry['width'], entry['depth']]
        obj['Price'] = entry['price']
        obj['SourceFile'] = entry['source'].name
        obj.asset_mark()
        asset = obj.asset_data
        asset.catalog_id = section_id(key)
        asset.description = (f"{entry['number']:02}  {entry['label']} · {groups[key]} · "
                             f"{entry['width']}×{entry['depth']}칸 · {entry['price']}닢. {entry['hint']}")
        for tag in (entry['label'], groups[key], entry['id'], key):
            asset.tags.new(tag)
        with bpy.context.temp_override(id=obj):
            result = bpy.ops.ed.lib_id_load_custom_preview(filepath=str(entry['icon']))
            assert 'FINISHED' in result, obj.name

    bpy.context.view_layer.update()
    for area in bpy.context.screen.areas:
        if area.type != 'VIEW_3D':
            continue
        view = area.spaces.active
        view.shading.type = 'SOLID'
        view.shading.color_type = 'VERTEX'
        view.shading.show_cavity = True
        view.shading.cavity_type = 'BOTH'
        view.overlay.show_overlays = False
        view.clip_start, view.clip_end = .5, 36000
        view.region_3d.view_perspective = 'ORTHO'
        view.region_3d.view_distance = 2290
        view.region_3d.view_rotation = Euler((radians(45), 0, 0)).to_quaternion()
        view.region_3d.view_location = (0, 0, 61)
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(BLEND), compress=True)
    # Keep any hand-made catalogs outside this generated set.
    current = text(CATS).splitlines() if CATS.exists() else ['VERSION 1']
    own = {section_id(key) for key in groups}
    current = [line for line in current if line.split(':')[0] not in own]
    current.extend(f'{section_id(key)}:{title}:{title}' for key, title in titles.items())
    CATS.write_text('\n'.join(current) + '\n', encoding='utf8')


def verify(groups, rows):
    bpy.ops.wm.open_mainfile(filepath=str(BLEND), load_ui=True, use_scripts=False)
    scene = bpy.context.scene
    assert not bpy.data.libraries and len(scene.objects) == len(rows)
    catalogs = text(CATS).splitlines()
    assert len(scene.collection.children) == len(groups)
    for key, title in catalog_names(groups).items():
        assert f'{section_id(key)}:{title}:{title}' in catalogs
        group = scene.collection.children[title]
        assert [o['ItemID'] for o in group.objects] == [r['id'] for r in rows if r['group'] == key]
    for entry in rows:
        obj = scene.objects[entry['mesh']]
        assert obj.type == 'MESH' and obj.data.color_attributes.get('Paint') and obj.data.uv_layers.active
        assert obj['NameKO'] == entry['label'] and obj['Number'] == entry['number'] and obj['Price'] == entry['price']
        assert list(obj['Tiles']) == [entry['width'], entry['depth']]
        assert obj.asset_data.catalog_id == section_id(entry['group'])
        assert entry['label'] in [tag.name for tag in obj.asset_data.tags]
        assert obj.preview and min(obj.preview.image_size) > 0, obj.name
    print('Verified', len(rows), 'local assets with previews and', len(groups), 'catalogs in', BLEND)


if __name__ == '__main__':
    assert bpy.app.background, 'Run in an isolated background instance'
    groups, items = roster()
    if '--check-only' not in sys.argv:
        make_library(groups, items)
    verify(groups, items)
