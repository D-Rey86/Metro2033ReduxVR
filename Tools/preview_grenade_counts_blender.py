"""Exact native mesh/UV inspection using the C++ counter's exported pixels."""
from pathlib import Path
import struct, sys
import bpy
from mathutils import Vector
root, images, output = map(Path,sys.argv[sys.argv.index('--')+1:])
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene;s.render.engine='CYCLES';s.cycles.samples=24
s.render.resolution_x=1200;s.render.resolution_y=900;s.render.resolution_percentage=100
s.world=bpy.data.worlds.new('Inspection');s.world.use_nodes=True
s.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.2,.2,.2,1)
s.world.node_tree.nodes['Background'].inputs['Strength'].default_value=.6
for slot,name in enumerate(('grenade','sticky','incendiary')):
    b=(root/name/'body/vertices.bin').read_bytes();ib=(root/name/'body/indices.bin').read_bytes()
    centre=(178,0,173.5) if name=='sticky' else (0,0,169.5 if name=='grenade' else 174)
    positions=[((x-centre[0])*3/8192+(slot-1)*.09,-(y-centre[1])*3/8192,(z-centre[2])*3/8192)
        for x,y,z in [struct.unpack_from('<3h',b,i) for i in range(0,len(b),32)]]
    uvs=[(u/2048,1-v/2048) for u,v in [struct.unpack_from('<2h',b,i+28) for i in range(0,len(b),32)]]
    indices=struct.unpack('<%dI'%(len(ib)//4),ib)
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(positions,[],[indices[i:i+3][::-1] for i in range(0,len(indices),3)])
    obj=bpy.data.objects.new(name,mesh);s.collection.objects.link(obj)
    uv=mesh.uv_layers.new(name='Native UV')
    for loop in mesh.loops:uv.data[loop.index].uv=uvs[loop.vertex_index]
    mat=bpy.data.materials.new(name);mat.use_nodes=True;mesh.materials.append(mat)
    tex=mat.node_tree.nodes.new('ShaderNodeTexImage');tex.image=bpy.data.images.load(str((images/(name+'-count.png')).resolve()))
    mat.node_tree.links.new(tex.outputs['Color'],mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
    mat.node_tree.nodes.get('Principled BSDF').inputs['Roughness'].default_value=.7
bpy.ops.object.camera_add(location=(.06,-.6,.13));cam=bpy.context.object
cam.rotation_euler=(Vector((0,0,0))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO';cam.data.ortho_scale=.44;s.camera=cam
bpy.ops.object.light_add(type='AREA',location=(.1,-.3,.3));light=bpy.context.object;light.data.energy=12;light.data.size=.3
light.rotation_euler=(Vector((0,0,0))-light.location).to_track_quat('-Z','Y').to_euler()
s.render.filepath=str(output.resolve());bpy.ops.render.render(write_still=True)
