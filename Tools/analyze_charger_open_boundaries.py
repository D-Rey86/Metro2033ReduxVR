"""Blender offline diagnostic. Weld a disposable copy to distinguish UV seams from holes."""
import bpy
import bmesh
import json
import sys
from pathlib import Path

body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.get('source_draw') == 14)
bm = bmesh.new()
bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=0.000001)
bm.verts.index_update()
edges = {e for e in bm.edges if e.is_boundary}
groups = []
while edges:
    seed = edges.pop()
    group, pending = {seed}, list(seed.verts)
    while pending:
        vertex = pending.pop()
        for edge in vertex.link_edges:
            if edge in edges:
                edges.remove(edge)
                group.add(edge)
                pending.extend(edge.verts)
    vertices = {v for e in group for v in e.verts}
    degrees = [sum(e in group for e in v.link_edges) for v in vertices]
    groups.append({'edges': len(group), 'perimeter': sum(e.calc_length() for e in group),
                   'simple_loop': all(d == 2 for d in degrees),
                   'bounds': [[min(v.co[i] for v in vertices) for i in range(3)],
                              [max(v.co[i] for v in vertices) for i in range(3)]],
                   'vertices': [{'id': v.index, 'co': list(v.co)} for v in sorted(vertices, key=lambda v: v.index)],
                   'edge_pairs': [[v.index for v in e.verts] for e in group]})
groups.sort(key=lambda g: -g['perimeter'])
for index, group in enumerate(groups):
    group['id'] = index
    print(index, group['edges'], round(group['perimeter'], 5), group['simple_loop'], group['bounds'])
Path(sys.argv[sys.argv.index('--') + 1]).write_text(json.dumps(groups, indent=2))
bm.free()
