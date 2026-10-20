"""Build a local, textured knife comparison; run with Blender --background.

Arguments after --: private inventory folder, reviewed Metro importer folder.
Requires inventory.json and extracted original models/textures. This changes
only the inspection scene. Never use its normalized display poses in the mod.
"""
import hashlib
import json
import struct
import sys
from pathlib import Path

import bpy
import bpy_extras.io_utils
import bpy_extras.object_utils
import numpy as np
from mathutils import Vector

root, importer = map(Path, sys.argv[sys.argv.index('--') + 1:])
sys.path.insert(0, str(importer))
from io_metro.blender.formats.model import Model, MetroReader

definitions = [
    ('wpn/wpn_knife', 'Current melee visual', 'wpn_knife.model'),
    ('attaches/wpn_knive_01', 'Equipment knife', 'wpn_knive_01.model'),
    ('attaches/wpn_knives_01', 'Equipment knife group', 'wpn_knives_01.model'),
    ('pavel_outdoor/pavel_outdoor_knife', 'Pavel equipment knife', 'pavel_outdoor_knife.model'),
    ('knives/att_knife', 'First-person throwing knife', 'att_knife.model'),
    ('attaches/att_knives0_01', 'Throwing-knife holder', 'att_knives0_01.model'),
    ('objects/knives/knive_01', 'Prop knife 1', 'knive_01.model'),
    ('objects/knives/knive_02', 'Prop knife 2', 'knive_02.model'),
    ('objects/knives/knive_03', 'Prop knife 3', 'knive_03.model'),
    ('dynamic/objects/posuda/stuff/knife.model', 'Utensil 1 - dynamic', 'knife.model'),
    ('dynamic/objects/posuda/stuff/knife_2.model', 'Utensil 2 - dynamic', 'knife_2.model'),
    ('dynamic/objects/posuda/stuff/knife_3.model', 'Utensil 3 - dynamic', 'knife_3.model'),
    ('static/station_props/posuda/knife.model', 'Utensil 1 - static', 'knife.model'),
    ('static/station_props/posuda/knife_2.model', 'Utensil 2 - static', 'knife_2.model'),
    ('static/station_props/posuda/knife_3.model', 'Utensil 3 - static', 'knife_3.model'),
    ('objects/knives/topor_01', 'BONUS: axe', 'topor_01.model'),
]
inventory = json.loads((root / 'inventory.json').read_text())
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.name = 'Redux knife comparison'
records = []

def label(collection, text, position, size):
    curve = bpy.data.curves.new(text, 'FONT')
    curve.body = text
    curve.size = size
    obj = bpy.data.objects.new(text, curve)
    collection.objects.link(obj)
    obj.location = position
    obj.color = (.025, .025, .025, 1)
    material = bpy.data.materials.get('Label ink') or bpy.data.materials.new('Label ink')
    material.diffuse_color = (.015, .015, .015, 1)
    curve.materials.append(material)
    return obj

for number, (needle, title, filename) in enumerate(definitions, 1):
    matches = [r for r in inventory['assets'] if needle in r['path'] and r['path'].endswith(filename)]
    assert len(matches) == 1, (needle, matches)
    entry = matches[0]
    path = root / 'extracted' / entry['path']
    raw = path.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == entry['sha256']
    # Same bounded, in-memory animation metadata omission as the mask viewer.
    # Mesh/UV/material/LOD chunks remain byte-identical to the source asset.
    position, keep = 0, []
    while position < len(raw):
        kind, size = struct.unpack_from('<II', raw, position)
        assert position + 8 + size <= len(raw)
        if kind not in (24, 20, 13):
            keep.append(raw[position:position + 8 + size])
        position += 8 + size
    model = Model()
    model.read(MetroReader(content_path=str(path), data=b''.join(keep)))
    parts = ([(p, False) for p in model.visuals] + [(p, True) for p in model.meshes]
             + [(p, True) for p in model.model_skeleton.lod0])
    assert parts
    collection = bpy.data.collections.new(f'{number:02d} - {title}')
    scene.collection.children.link(collection)
    objects, details = [], []
    for part_number, (part, skinned) in enumerate(parts):
        vertices = part.skinned_vertex.skinned_vertex if skinned else part.vertex.vertex
        positions = [(-v.position.x / (2720 if skinned else 1),
                      v.position.z / (2720 if skinned else 1),
                      v.position.y / (2720 if skinned else 1)) for v in vertices]
        faces = [(f.a, f.b, f.c) for f in part.faces.faces]
        assert positions and faces and all(0 <= i < len(positions) for f in faces for i in f)
        mesh = bpy.data.meshes.new(f'{number:02d} {part_number:02d}')
        mesh.from_pydata(positions, [], faces)
        mesh.update()
        obj = bpy.data.objects.new(f'{number:02d} {filename} | {part_number:02d}', mesh)
        collection.objects.link(obj)
        objects.append(obj)
        obj['source_model'] = entry['path']
        obj['source_sha256'] = entry['sha256']
        obj['native_shader'] = part.material.shader
        obj['inspection_only'] = 'Unanimated, normalized display; not a runtime transform.'
        uv = mesh.uv_layers.new(name='Native UV')
        for polygon in mesh.polygons:
            polygon.use_smooth = True
            for li in polygon.loop_indices:
                v = vertices[mesh.loops[li].vertex_index]
                scale = 2048 if skinned else 1
                uv.data[li].uv = (v.uv.x / scale, 1 - v.uv.y / scale)
        material = bpy.data.materials.new(f'{number:02d} {part_number:02d} native albedo')
        material.use_nodes = True
        shader = material.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Roughness'].default_value = .7
        texture_path = Path(part.material.texture + '.dds')
        assert texture_path.exists(), texture_path
        image = bpy.data.images.load(str(texture_path), check_existing=True)
        image.pack()
        tex = material.node_tree.nodes.new('ShaderNodeTexImage')
        tex.image = image
        material.node_tree.links.new(tex.outputs['Color'], shader.inputs['Base Color'])
        mesh.materials.append(material)
        hidden = 'selflight' in part.material.shader or 'invisible' in part.material.shader
        obj.hide_set(hidden)
        obj.hide_render = hidden
        details.append(dict(vertices=len(vertices), triangles=len(faces), shader=part.material.shader,
                            texture=str(texture_path), hidden_overlay=hidden))
    points = np.array([tuple(v.co) for obj in objects for v in obj.data.vertices])
    # Rigid rotation plus one uniform per-candidate display scale. No reshaping.
    center = (points.min(0) + points.max(0)) * .5
    _, basis = np.linalg.eigh(np.cov((points - center).T))
    basis = basis[:, ::-1]
    if np.linalg.det(basis) < 0:
        basis[:, 2] *= -1
    rotated = (points - center) @ basis
    center_rotated = (rotated.min(0) + rotated.max(0)) * .5
    display_scale = .44 / (rotated.max(0) - rotated.min(0)).max()
    x = (number - 1) % 4 * .64
    y = -((number - 1) // 4) * .49
    for obj in objects:
        for v in obj.data.vertices:
            q = ((np.array(tuple(v.co)) - center) @ basis - center_rotated) * display_scale
            v.co = (q[0], q[1], q[2])
        obj.location = (x, y, 0)
    label(collection, f'{number:02d}  {title}', (x - .27, y - .18, .04), .025)
    label(collection, filename, (x - .27, y - .22, .04), .019)
    records.append(dict(number=number, title=title, source=entry['path'], sha256=entry['sha256'],
                        parts=details, inspection_uniform_scale=float(display_scale)))

notes = bpy.data.texts.new('READ ME - knife choices')
notes.write('15 knife/holder entries plus one bonus axe, from Redux archives.\n'
            '01 is the current melee visual; 05 is the current throwing-knife source.\n'
            'All textures packed. Original LOD0 topology/UVs; rigid rotation and equal display size only.\n'
            'No animations or native shaders are reproduced. Hidden selflight overlays remain in the Outliner.\n'
            'Select a model and press Numpad period to frame, Numpad / to isolate.\n'
            'Use collection numbers when choosing. No in-game assets or placements were changed.\n\n'
            + '\n'.join(f"{r['number']:02d}: {r['title']}\n  {r['source']}" for r in records))
scene.render.engine = 'BLENDER_WORKBENCH'
scene.render.resolution_x = 2048
scene.render.resolution_y = 1600
scene.render.resolution_percentage = 100
scene.display.shading.light = 'STUDIO'
scene.display.shading.color_type = 'TEXTURE'
scene.display.shading.show_shadows = True
scene.display.shading.show_cavity = True
scene.display.shading.background_type = 'WORLD'
scene.world = bpy.data.worlds.new('Inspection background')
scene.world.color = (.45, .45, .45)
target = Vector((.96, -.79, 0))
camera_data = bpy.data.cameras.new('Overview')
camera = bpy.data.objects.new('Overview', camera_data)
scene.collection.objects.link(camera)
camera.location = target + Vector((0, -.22, 4))
camera.rotation_euler = (target - camera.location).to_track_quat('-Z', 'Y').to_euler()
camera_data.type = 'ORTHO'
camera_data.ortho_scale = 2.58
scene.camera = camera
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.shading.color_type = 'TEXTURE'
            space.clip_end = 100
            space.region_3d.view_distance = 2.6
            space.region_3d.view_location = target
            space.region_3d.view_rotation = camera.rotation_euler.to_quaternion()
            space.overlay.show_floor = False
            space.overlay.show_axis_x = False
            space.overlay.show_axis_y = False
for obj in bpy.context.selected_objects:
    obj.select_set(False)
assert all(i.packed_file for i in bpy.data.images if i.source == 'FILE')
(root / 'comparison_manifest.json').write_text(json.dumps(records, indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(root / 'Knife_Comparison.blend'))
scene.render.filepath = str(root / 'comparison_preview.png')
bpy.ops.render.render(write_still=True)
print('SUCCESS', len(records), 'entries; packed textures; no game changes')
