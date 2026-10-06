"""Run with Blender --background --python SCRIPT -- ASSEMBLY_JSON OUTPUT_DIR.

Creates an inspection-only .blend with every native pass separately named.
Only the complete body is rendered by default: details include layered native
material passes which cannot be recreated by overlapping opaque Blender meshes.
No geometry repair, decimation, bone filtering or runtime asset export.
"""
import json
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector


args = sys.argv[sys.argv.index('--') + 1:]
data = json.loads(Path(args[0]).read_text())
output = Path(args[1]).resolve()
output.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 24
scene.render.resolution_x = 1000
scene.render.resolution_y = 1000
scene.render.resolution_percentage = 100
scene.world = bpy.data.worlds.new('Neutral inspection studio, NOT Metro lighting')
scene.world.use_nodes = True
scene.world.node_tree.nodes['Background'].inputs['Color'].default_value = (.12, .12, .12, 1)
scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value = .7

body = None
for part in data['passes']:
    mesh = bpy.data.meshes.new(part['pass'])
    # Same proper rotation for every pass: native X/Y/Z -> Blender X/-Z/Y.
    points = [(x, -z, y) for x, y, z in part['positions']]
    mesh.from_pydata(points, [], part['faces'])
    mesh.update()
    uv = mesh.uv_layers.new(name='Native UV')
    for polygon in mesh.polygons:
        polygon.use_smooth = True
        for loop_index in polygon.loop_indices:
            u, v = part['uvs'][mesh.loops[loop_index].vertex_index]
            uv.data[loop_index].uv = (u, 1 - v)
    mesh.normals_split_custom_set_from_vertices([(x, -z, y) for x, y, z in part['normals']])
    obj = bpy.data.objects.new(f"draw{part['draw']:06}_{part['pass']}_{len(part['faces'])}tri", mesh)
    scene.collection.objects.link(obj)
    obj['source_draw'] = part['draw']
    obj['native_vs'] = part['shaders']['VS']
    obj['native_ps'] = part['shaders']['PS']
    obj['inspection_only'] = True
    obj['base_texture_source'] = part['base_texture']
    if part['pass'] == 'body':
        body = obj
    else:
        obj.hide_render = True
        obj.hide_set(True)
        obj['visibility_note'] = 'Native layered material pass. Unhide individually to inspect; not extra opaque geometry.'
    material = bpy.data.materials.new(part['pass'] + ' — base color ONLY, not native shading')
    material.use_nodes = True
    shader = material.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Roughness'].default_value = .65
    image = bpy.data.images.load(part['base_texture'], check_existing=True)
    image.pack()
    texture = material.node_tree.nodes.new('ShaderNodeTexImage')
    texture.image = image
    material.node_tree.links.new(texture.outputs['Color'], shader.inputs['Base Color'])
    mesh.materials.append(material)

notes = bpy.data.texts.new('READ ME — geometry inspection, NOT final visual approval')
notes.write('Complete 4848-triangle native body; no root-bone filtering.\n'
            'All five native detail passes preserved separately and hidden by default.\n'
            'Several detail passes overlap by design and require native blending,\n'
            'scene depth, reflections and lighting. Do not treat them as opaque shells.\n'
            'Body preview uses base color only, not the native bump/detail/reflection shaders.\n'
            'This file is inspection evidence, not an asset installed in the mod.\n'
            'No rear-cap repair or reshaping has been done.\n'
            'User approval is required before any Blender-derived game candidate.\n')
notes.write('\nCapture: ' + data['capture'] + '\n')

points = [Vector(v.co) for v in body.data.vertices]
minimum = Vector(tuple(min(v[i] for v in points) for i in range(3)))
maximum = Vector(tuple(max(v[i] for v in points) for i in range(3)))
center = (minimum + maximum) * .5
extent = max(maximum - minimum)
for name, offset, power, size in [
        ('Key', (1, 2, 2), 70, 1), ('Fill', (-2, 1, .5), 30, 1), ('Rim', (.5, -2, 1), 60, .6)]:
    light = bpy.data.lights.new(name, 'AREA')
    light.energy, light.shape, light.size = power, 'DISK', size
    obj = bpy.data.objects.new(name, light)
    scene.collection.objects.link(obj)
    obj.location = center + Vector(offset) * extent
    obj.rotation_euler = (center - obj.location).to_track_quat('-Z', 'Y').to_euler()
camera = bpy.data.objects.new('Inspection camera', bpy.data.cameras.new('Inspection camera'))
scene.collection.objects.link(camera)
scene.camera = camera
camera.data.type = 'ORTHO'
camera.data.ortho_scale = extent * 1.35
scene.view_settings.view_transform = 'AgX'
for name, offset in [('front', (0, 3, 0)), ('three-quarter', (2, 3, 1)), ('back', (0, -3, 0))]:
    camera.location = center + Vector(offset) * extent
    camera.rotation_euler = (center - camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = str(output / f'body-basecolor-{name}.png')
    bpy.ops.render.render(write_still=True)

bpy.context.view_layer.objects.active = body
body.select_set(True)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            area.spaces.active.region_3d.view_location = center
            area.spaces.active.region_3d.view_distance = extent * 2
            area.spaces.active.shading.type = 'MATERIAL'
bpy.ops.wm.save_as_mainfile(filepath=str(output / 'native-charger-geometry-inspection.blend'))
print('INSPECTION_ONLY_COMPLETE:', str(output))
