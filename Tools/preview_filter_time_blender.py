"""Inspection of exact native geometry/UVs and C++-painted albedo; no game edits."""
from pathlib import Path
import struct, sys
import bpy
from mathutils import Vector, Matrix
root, texture, output = map(Path,sys.argv[sys.argv.index('--')+1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene;s.render.engine='CYCLES';s.cycles.samples=16
s.render.resolution_x=900;s.render.resolution_y=700;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new('Inspection studio');s.world.use_nodes=True
s.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.18,.18,.18,1)
s.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.6
mat=bpy.data.materials.new('Exact timer albedo, neutral studio lighting');mat.use_nodes=True
nodes=mat.node_tree.nodes;tex=nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str(texture.resolve()))
mat.node_tree.links.new(tex.outputs['Color'],nodes.get('Principled BSDF').inputs['Base Color'])
nodes.get('Principled BSDF').inputs['Roughness'].default_value=.7
for name in ['body','rim']:
    b=(root/name/'vertices.bin').read_bytes();ib=(root/name/'indices.bin').read_bytes()
    # Native mount is left-handed (+Z forward). Reflect Z into Blender's
    # right-handed coordinates, as TrackingItemToHead does for the VR view.
    positions=[(x*3/8192,y*3/8192,-z*3/8192)
        for x,y,z in [struct.unpack_from('<3h',b,i) for i in range(0,len(b),32)]]
    uvs=[(u/2048,1-v/2048) for u,v in [struct.unpack_from('<2h',b,i+28) for i in range(0,len(b),32)]]
    indices=struct.unpack('<%dI'%(len(ib)//4),ib)
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(positions,[],[indices[i:i+3][::-1] for i in range(0,len(indices),3)])
    obj=bpy.data.objects.new(name,mesh);s.collection.objects.link(obj);mesh.materials.append(mat)
    uv=mesh.uv_layers.new(name='Native UV')
    for loop in mesh.loops:uv.data[loop.index].uv=uvs[loop.vertex_index]
bpy.ops.object.camera_add(location=(0,.34,.25));cam=bpy.context.object
forward=(Vector((0,0,-.052))-cam.location).normalized()
right=forward.cross(Vector((0,1,0))).normalized();up=right.cross(forward)
cam.rotation_euler=Matrix((right,up,-forward)).transposed().to_euler()
cam.data.type='ORTHO';cam.data.ortho_scale=.24;s.camera=cam
bpy.ops.object.light_add(type='AREA',location=(.15,.25,.2));light=bpy.context.object
light.data.energy=15;light.data.shape='DISK';light.data.size=.3
light.rotation_euler=(Vector((0,0,-.052))-light.location).to_track_quat('-Z','Y').to_euler()
s.render.filepath=str(output.resolve());bpy.ops.render.render(write_still=True)
