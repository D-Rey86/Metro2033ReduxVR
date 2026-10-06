"""Blender: export approved additive repairs into Metro's packed native layout.

Read-only w.r.t. the approved .blend and game. Original vertex/index records
are retained, with patches appended to the body. Output is a validation asset,
not an enabled/deployed runtime feature.
"""
import bpy
import hashlib
import json
import struct
import sys
from pathlib import Path
import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from inspect_native_charger_geometry import fields, constants

args=sys.argv[sys.argv.index('--')+1:]
inspection,shader_dir,output=map(lambda s:Path(s).resolve(),args)
data=json.loads((inspection/'assembly.json').read_text())
capture=Path(data['capture'])
output.mkdir(parents=True,exist_ok=True)
body=next(o for o in bpy.data.objects if o.type=='MESH' and o.get('source_draw')==14)
repairs=sorted((o for o in bpy.data.objects if 'repair_boundary_id' in o),key=lambda o:o.name)
assert len(body.data.polygons)==4848 and len(repairs)==5
palette=constants(next(capture.glob('000014-vs-cb8*')))
source_instance=fields(next(capture.glob('000014-vb1*')),1)[0]
instance,bone=np.eye(4),np.eye(4)
instance[:3]=[source_instance[k] for k in ('xform','xform1','xform2')]
bone[:3]=palette[37:40]
view_from_root=instance@bone
root_from_view=np.linalg.inv(view_from_root)
native_from_blender=np.array([[1,0,0],[0,0,1],[0,-1,0]])
manifest={'approved_blend_sha256':hashlib.sha256(Path(bpy.data.filepath).read_bytes()).hexdigest(),
          'original_capture':str(capture),'passes':[],
          'repair_material_policy':'New vertex material/AO byte inherited from nearest original root-weighted vertex; original bytes untouched.'}


def byte4(values):
    ints=np.rint(np.array(values)*255).astype(int)
    assert np.all((ints>=0)&(ints<=255))
    return ints.tolist()


def pack(v):
    return struct.pack('<4h4B4B4B4B4B2h',
                       *map(int,v['POSITION']),*byte4(v['NORMAL']),*byte4(v['TANGENT']),
                       *byte4(v['BINORMAL']),*map(int,v['BONES']),*byte4(v['WEIGHTS']),
                       *map(int,v['TEXCOORD']))


for part in data['passes']:
    draw=part['draw']; vs=part['shaders']['VS']; ps=part['shaders']['PS']
    directory=output/part['pass'];directory.mkdir(exist_ok=True)
    vertices=fields(next(capture.glob(f'{draw:06}-vb0=*')),0)
    original_bytes=b''.join(pack(v) for v in vertices)
    vb=bytearray(original_bytes)
    indices=np.array(part['faces'],dtype=np.uint32).ravel().tolist()
    expected=[[*p,*n,*uv] for p,n,uv in zip(part['positions'],part['normals'],part['uvs'])]
    instance_fields=fields(next(capture.glob(f'{draw:06}-vb1=*')),1)[0]
    native_instance=[x for key in ('xform','xform1','xform2','xform3') for x in instance_fields[key]]
    patch_errors=[]
    if part['pass']=='body':
        root_ids=[i for i,v in enumerate(vertices) if v['BONES'][2]==36 and v['WEIGHTS']==[0,0,1,0]]
        root_points=np.array([part['positions'][i] for i in root_ids])
        for obj in repairs:
            mesh=obj.data;mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                for li in tri.loops:
                    vertex=mesh.vertices[mesh.loops[li].vertex_index]
                    p=native_from_blender@np.array(vertex.co)
                    n=native_from_blender@np.array(mesh.corner_normals[li].vector)
                    local=(root_from_view@np.r_[p,1])[:3]
                    quant=np.rint(local/(3/8192)).astype(int)
                    assert np.all((quant>=-32768)&(quant<=32767))
                    packed_normal=np.linalg.solve(view_from_root[:3,:3],n)
                    packed_normal/=np.linalg.norm(packed_normal)
                    nearest=root_ids[int(np.argmin(np.linalg.norm(root_points-p,axis=1)))]
                    uv=mesh.uv_layers.active.data[li].uv
                    tex=[round(uv.x*2048),round((1-uv.y)*2048)]
                    record={'POSITION':[*quant,1],
                            'NORMAL':[*((packed_normal[::-1]+1)/2),vertices[nearest]['NORMAL'][3]],
                            'TANGENT':vertices[nearest]['TANGENT'],
                            'BINORMAL':vertices[nearest]['BINORMAL'],
                            'BONES':[0,0,36,0],'WEIGHTS':[0,0,1,0],'TEXCOORD':tex}
                    indices.append(len(vb)//32)
                    vb.extend(pack(record))
                    expected.append([*p,*n,uv.x,1-uv.y])
                    decoded=(view_from_root@np.r_[quant*(3/8192),1])[:3]
                    patch_errors.append(float(np.linalg.norm(decoded-p)))
        assert len(indices)==14544+201*3
        assert vb[:len(original_bytes)]==original_bytes
        assert max(patch_errors)<.00032
    assert len(vb)//32==len(expected)
    (directory/'vertices.bin').write_bytes(vb)
    (directory/'indices.bin').write_bytes(np.array(indices,dtype='<u4').tobytes())
    (directory/'expected.bin').write_bytes(np.array(expected,dtype='<f4').tobytes())
    (directory/'instance.bin').write_bytes(struct.pack('<16f',*native_instance))
    for slot in (1,5,8):
        cb=constants(next(capture.glob(f'{draw:06}-vs-cb{slot}-*'))
                     if list(capture.glob(f'{draw:06}-vs-cb{slot}-*')) else next(capture.glob(f'{draw:06}-vs-cb{slot}=*')))
        (directory/f'cb{slot}.bin').write_bytes(np.array(cb,dtype='<f4').tobytes())
    (directory/'vertex-shader.bin').write_bytes((shader_dir/f'vr_native_visual_shader_{vs.upper()}.bin').read_bytes())
    manifest['passes'].append({'name':part['pass'],'vertex_count':len(vb)//32,'index_count':len(indices),
                              'original_vertex_count':len(vertices),'vs':vs,'ps':ps,
                              'original_vertex_bytes_preserved':vb[:len(original_bytes)]==original_bytes,
                              'max_repair_position_quantization_metres':max(patch_errors,default=0),
                              'vb_sha256':hashlib.sha256(vb).hexdigest()})
(output/'manifest.json').write_text(json.dumps(manifest,indent=2))
print('NATIVE_ASSET_EXPORTED',json.dumps(manifest))
