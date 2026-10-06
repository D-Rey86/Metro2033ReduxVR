"""Blender offline, additive housing repair from measured native boundaries.

Run on the ORIGINAL inspection blend; output is a separate review candidate.
Does not touch native geometry, game files, or the five layered detail passes.
"""
import bpy
import bmesh
import hashlib
import json
import sys
from pathlib import Path
import numpy as np
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

sys.path.insert(0, str(Path(__file__).parent))
from inspect_native_charger_geometry import constants, fields

args = sys.argv[sys.argv.index('--') + 1:]
inspection, output = Path(args[0]).resolve(), Path(args[1]).resolve()
output.mkdir(parents=True, exist_ok=True)
data = json.loads((inspection / 'assembly.json').read_text())
groups = json.loads((inspection / 'boundaries.json').read_text())
capture = Path(data['capture'])
palette = constants(next(capture.glob('000014-vs-cb8*')))
instance = fields(next(capture.glob('000014-vb1*')), 1)[0]
bone, inst = np.eye(4), np.eye(4)
bone[:3] = palette[37:40]
inst[:3] = [instance[k] for k in ('xform', 'xform1', 'xform2')]
conversion = np.array([[1,0,0,0],[0,0,-1,0],[0,1,0,0],[0,0,0,1]])
world = conversion @ inst @ bone
inverse = np.linalg.inv(world)
body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.get('source_draw') == 14)
original_positions = [tuple(v.co) for v in body.data.vertices]
original_faces = [tuple(f.vertices) for f in body.data.polygons]
assert len(original_faces) == 4848

bm = bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=1e-6)
bm.verts.index_update()
by_id = {v.index: v for v in bm.verts}
collection = bpy.data.collections.new('REPAIRS — toggle to compare with untouched original')
bpy.context.scene.collection.children.link(collection)
report = []
all_patch_objects = []


def boundary(group_id):
    group = groups[group_id]
    assert group['simple_loop']
    coords = {v['id']: np.array(v['co']) for v in group['vertices']}
    # Validate the boundary report against the original, not guessed vertex IDs.
    for i, point in coords.items():
        assert np.linalg.norm(np.array(by_id[i].co) - point) < 1e-7
    local = {i: (inverse @ np.r_[p, 1])[:3] for i, p in coords.items()}
    adjacency = {i: [] for i in coords}
    for a, b in group['edge_pairs']:
        adjacency[a].append(b)
        adjacency[b].append(a)
    return group, coords, local, adjacency


def chain(ids, adjacency):
    ids = set(ids)
    ends = [i for i in ids if sum(j in ids for j in adjacency[i]) == 1]
    assert len(ends) == 2, ('Not an authored rail', ends)
    result, previous, current = [], None, min(ends)
    while True:
        result.append(current)
        choices = [i for i in adjacency[current] if i in ids and i != previous]
        if not choices:
            break
        assert len(choices) == 1
        previous, current = current, choices[0]
    assert len(result) == len(ids)
    return result


def add_patch(name, group_id, points, faces, uv, smooth):
    group, coords, _, _ = boundary(group_id)
    points = [tuple(p) for p in points]
    # Orient the patch opposite the native boundary traversal. Never flip the
    # existing mesh or replace its custom normals.
    nearest = {i: min(range(len(points)), key=lambda j: np.linalg.norm(np.array(points[j])-p))
               for i, p in coords.items()}
    assert all(np.linalg.norm(np.array(points[j])-coords[i]) < 1e-6 for i,j in nearest.items())
    patch_edges = {(f[k], f[(k+1)%len(f)]) for f in faces for k in range(len(f))}
    flip = None
    for a,b in group['edge_pairs']:
        edge = next(e for e in by_id[a].link_edges if by_id[b] in e.verts)
        assert edge.is_boundary
        loop = edge.link_loops[0]
        native_a, native_b = loop.vert.index, loop.link_loop_next.vert.index
        pair = nearest[native_a], nearest[native_b]
        if pair in patch_edges:
            vote = True
        else:
            assert pair[::-1] in patch_edges, ('Boundary not preserved', name, a, b)
            vote = False
        if flip is None:
            flip = vote
        assert flip == vote, ('Inconsistent winding', name)
    if flip:
        faces = [tuple(reversed(f)) for f in faces]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points, [], faces)
    mesh.update()
    layer = mesh.uv_layers.new(name='Reused native worn-metal atlas')
    for polygon in mesh.polygons:
        assert polygon.area > 1e-12
        polygon.use_smooth = smooth
        for li in polygon.loop_indices:
            layer.data[li].uv = uv[mesh.loops[li].vertex_index]
    mesh.materials.append(body.data.materials[0])
    obj = bpy.data.objects.new(name, mesh)
    collection.objects.link(obj)
    obj['repair_boundary_id'] = group_id
    obj['inspection_only'] = True
    obj['geometry_source'] = 'Authored rim vertices; additive closure, original mesh unchanged'
    all_patch_objects.append(obj)
    report.append({'name': name, 'closed_boundary': group_id, 'vertices': len(points),
                   'triangles': sum(len(f)-2 for f in faces), 'matched_edges': len(group['edge_pairs'])})


def atlas_uv(u, v, rect):
    x0,y0,x1,y1 = rect  # inspected atlas pixel coordinates at 1024x1024
    return ((x0+(x1-x0)*u)/1024, 1-(y0+(y1-y0)*v)/1024)


# Main cylinder: both end-rim rails have matching Y/Z cross sections. Bridge
# them directly. A single flat n-gon would incorrectly flatten the cylinder.
group, coords, local, adjacency = boundary(3)
axis_mid = (min(p[0] for p in local.values()) + max(p[0] for p in local.values())) / 2
left = [i for i,p in local.items() if p[0] < axis_mid]
rail = chain(left, adjacency)
right = [i for i in local if i not in left]
pairs = [(i, min(right, key=lambda j: np.linalg.norm(local[j]-np.array(
    [2*axis_mid-local[i][0],local[i][1],local[i][2]])))) for i in rail]
assert len(pairs) == 15 and len({b for _,b in pairs}) == 15
assert max(np.linalg.norm(local[a][1:]-local[b][1:]) for a,b in pairs) < 1e-6
points = [coords[i] for pair in pairs for i in pair]
distances = [0.0]
for k in range(1,len(pairs)):
    distances.append(distances[-1]+np.linalg.norm(local[pairs[k][0]][1:]-local[pairs[k-1][0]][1:]))
uv = [atlas_uv(u, distances[k]/distances[-1], (300,825,540,972))
      for k in range(len(pairs)) for u in (0,1)]
faces = [(2*k,2*k+1,2*k+3,2*k+2) for k in range(len(pairs)-1)]
add_patch('01_Main cylinder — curved rear housing',3,points,faces,uv,True)

# Coil: measured rails and subdivided top/bottom seams form a four-sided patch.
# A Coons interpolation preserves every authored border point, including dents.
group, coords, local, adjacency = boundary(4)
xmin,xmax = min(p[0] for p in local.values()),max(p[0] for p in local.values())
left = chain([i for i,p in local.items() if abs(p[0]-xmin)<1e-6],adjacency)
right = chain([i for i,p in local.items() if abs(p[0]-xmax)<1e-6],adjacency)
if local[left[0]][2]>local[left[-1]][2]: left.reverse()
if local[right[0]][2]>local[right[-1]][2]: right.reverse()
assert len(left)==len(right)==11
interior = set(local)-set(left)-set(right)
def cap_path(start,end):
    path,prev,cur=[start],None,start
    while cur!=end:
        choices=[i for i in adjacency[cur] if i!=prev and (i in interior or i==end)]
        assert len(choices)==1
        prev,cur=cur,choices[0]
        path.append(cur)
    return path
bottom,top=cap_path(left[0],right[0]),cap_path(left[-1],right[-1])
assert len(bottom)==len(top)==7
points,uv=[],[]
for row in range(11):
    v=row/10
    for column in range(7):
        u=(local[bottom[column]][0]-xmin)/(xmax-xmin)
        p=(1-u)*coords[left[row]]+u*coords[right[row]]
        p+=(1-v)*(coords[bottom[column]]-((1-u)*coords[left[0]]+u*coords[right[0]]))
        p+=v*(coords[top[column]]-((1-u)*coords[left[-1]]+u*coords[right[-1]]))
        points.append(p)
        uv.append(atlas_uv(u,v,(481,447,734,577)))
faces=[(r*7+c,r*7+c+1,(r+1)*7+c+1,(r+1)*7+c) for r in range(10) for c in range(6)]
add_patch('02_Coil — missing curved winding surface',4,points,faces,uv,True)

# Three rear covers, bounded by their existing casing rims. Preserve the
# concave outline of the bracket cover rather than using a convex hull.
for gid,name in [(5,'03_Lower instrument bracket — rear cover'),
                 (6,'04_Upper instrument housing — rear cover'),
                 (8,'05_Round gauge casing — rear disk')]:
    group,coords,local,adjacency=boundary(gid)
    order=[min(local)]
    prev,cur=None,order[0]
    while True:
        nxt=next(i for i in adjacency[cur] if i!=prev)
        if nxt==order[0]: break
        order.append(nxt)
        prev,cur=cur,nxt
    assert len(order)==len(local)
    points=[coords[i] for i in order]
    projected=[Vector((local[i][0],local[i][2],0)) for i in order]
    triangles=tessellate_polygon([projected])
    faces=[tuple(v if isinstance(v,int) else next(i for i,p in enumerate(projected)
                  if (p-v).length<1e-8) for v in tri) for tri in triangles]
    assert len(faces)==len(order)-2
    xs=[local[i][0] for i in order]; zs=[local[i][2] for i in order]
    uv=[atlas_uv((x-min(xs))/(max(xs)-min(xs)),(z-min(zs))/(max(zs)-min(zs)),(495,618,600,669)) for x,z in zip(xs,zs)]
    add_patch(name,gid,points,faces,uv,False)

# Audit the combined assembly on a disposable welded mesh. Every repaired
# border must now have two incident faces, not gaps or duplicate surfaces.
for obj in all_patch_objects:
    bm.from_mesh(obj.data)
bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=1e-6)
for item in report:
    group=groups[item['closed_boundary']]
    lookup={v['id']:Vector(v['co']) for v in group['vertices']}
    for a,b in group['edge_pairs']:
        va=min(bm.verts,key=lambda v:(v.co-lookup[a]).length)
        vb=min(bm.verts,key=lambda v:(v.co-lookup[b]).length)
        edge=next(e for e in va.link_edges if vb in e.verts)
        assert len(edge.link_faces)==2, ('Repair seam not closed',item['name'])
bm.free()
assert original_positions == [tuple(v.co) for v in body.data.vertices]
assert original_faces == [tuple(f.vertices) for f in body.data.polygons]

notes=bpy.data.texts.new('REPAIR REVIEW — candidate, not installed')
notes.write('Five additive repairs: cylinder curved housing, coil curved surface,\n'
            'two instrument covers and gauge rear disk. Toggle REPAIRS collection\n'
            'to compare against the unchanged original. All repaired perimeter\n'
            'edges verified to have two incident faces after welding a test copy.\n'
            'Native atlas reused on new surfaces; texture placement needs visual approval.\n'
            'Handle channels, mechanism clearances, wires, fastener recesses and\n'
            'native layered detail passes are not automatically filled.\n'
            'No game files changed. Not a globally watertight solid or native-material match.\n')
scene=bpy.context.scene
scene.render.resolution_x=1200
scene.render.resolution_y=1200
scene.cycles.samples=48
scene.camera.data.ortho_scale=.58
center=Vector(tuple((min(v.co[i] for v in body.data.vertices)+max(v.co[i] for v in body.data.vertices))/2
                    for i in range(3)))
camera=scene.camera
for name,offset in [('front',(0,3,0)),('rear',(0,-3,0)),('rear-quarter',(-2,-3,1))]:
    camera.location=center+Vector(offset)*.4
    camera.rotation_euler=(center-camera.location).to_track_quat('-Z','Y').to_euler()
    scene.render.filepath=str(output/f'repaired-{name}.png')
    bpy.ops.render.render(write_still=True)
# Save with an uncluttered rear three-quarter viewport framing the assembly.
for obj in bpy.context.selected_objects: obj.select_set(False)
bpy.context.view_layer.objects.active=body
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.region_3d.view_location=center
            space.region_3d.view_distance=.65
            space.region_3d.view_rotation=camera.rotation_euler.to_quaternion()
            space.shading.type='MATERIAL'
            space.overlay.show_overlays=False
for obj in bpy.data.objects:
    if obj.type in {'CAMERA','LIGHT'}: obj.hide_set(True)
scene['repair_review_pending']=True
scene['original_inspection_sha256']=hashlib.sha256((inspection/'native-charger-geometry-inspection.blend').read_bytes()).hexdigest()
(output/'repair-report.json').write_text(json.dumps(report,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(output/'charger-housings-repaired-review.blend'))
print('REPAIR_REVIEW_COMPLETE',json.dumps(report))
