"""Build the loose-round meshes from locally extracted Metro Redux archives.

Run in Blender's background mode with `-- SOURCE OUTPUT [TEXTURES]`. SOURCE
contains the extracted model paths relative to content/meshes. Optional DDS
files under TEXTURES use paths relative to content/textures. The game-derived
mesh buffers and an editable inspection scene are written to OUTPUT.
"""

import hashlib
import json
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

sys.path.insert(0, str(Path(__file__).resolve().parent))
from audit_native_gas_mask_asset import audit

UNIT = 3 / 8192
VERTEX_SIZE = 32
SOURCES = {
    "duplet": ("dynamic/hud/weapon/duplet/duplet.model", "group-0-part-2", 1056),
    "shambler": ("dynamic/hud/weapon/uboynicheg/uboynicheg.model", "group-0-part-2", 4176),
    "bigun": ("dynamic/hud/weapon/bigun/bigun.model", "group-22-part-0", 522),
    "revolver": ("dynamic/hud/weapon/revolver/a_revolver.mesh", "group-0-part-3", 6840),
    "belt": ("dynamic/objects/equipment/attaches/ammo_revolver_belt_01.model", "group-0-part-1", 1548),
}


def read_part(source, name):
    relative, key, count = SOURCES[name]
    report, streams = audit(source / relative)
    part = next(part for part in report["parts"] if part["key"] == key)
    assert part["index_count"] == count and part["weight_sums"] == [255]
    skin = streams[key]
    raw = skin["vertices.bin"]
    return ([raw[i:i + VERTEX_SIZE] for i in range(0, len(raw), VERTEX_SIZE)],
            list(struct.iter_unpack("<3H", skin["indices-u16.bin"])),
            part["texture"], report["sha256"])


def position(vertex):
    return struct.unpack_from("<3h", vertex)


def bone(vertex):
    return vertex[20 + max(range(4), key=lambda i: vertex[24 + i])]


def split_skin(vertices, faces):
    groups = defaultdict(list)
    for face in faces:
        owner = bone(vertices[face[0]])
        assert all(bone(vertices[i]) == owner for i in face)
        groups[owner].append(face)
    return groups


def connected(edges):
    neighbors = defaultdict(set)
    for start, end in edges:
        neighbors[start].add(end)
        neighbors[end].add(start)
    groups = []
    while neighbors:
        todo = [min(neighbors)]
        group = set()
        while todo:
            vertex = todo.pop()
            if vertex in neighbors:
                group.add(vertex)
                todo.extend(neighbors.pop(vertex) - group)
        groups.append(sorted(group))
    return groups


def face_points(vertices, faces):
    return [points for face in faces if len(set(points := tuple(position(vertices[i]) for i in face))) == 3]


def directed_edges(faces):
    return Counter((a, b) for face in faces for a, b in zip(face, face[1:] + face[:1]))


def boundary(vertices, faces):
    edges = directed_edges(face_points(vertices, faces))
    return {(a, b) for (a, b), count in edges.items() if count == 1 and not edges[b, a]}


def assert_closed(vertices, faces):
    mesh = bmesh.new()
    nodes = {}
    for triangle in face_points(vertices, faces):
        for point in triangle:
            if point not in nodes:
                nodes[point] = mesh.verts.new(point)
        mesh.faces.new([nodes[point] for point in triangle])
    assert all(edge.is_manifold and edge.is_contiguous for edge in mesh.edges)
    digest = {"vertices_welded": len(mesh.verts), "triangles_welded": len(mesh.faces), "open_edges": 0}
    mesh.free()
    return digest


def decode_direction(values):
    return Vector([v * 2 / 255 - 1 for v in reversed(values)])


def write_direction(record, offset, direction):
    record[offset:offset + 3] = bytes(round((v + 1) * 127.5) for v in reversed(direction.normalized()))


def base_chart(vertices, faces):
    outer = max(connected(boundary(vertices, faces)), key=lambda ring: np.ptp(ring, axis=0)[0])
    rim_vertices = {position(v): v for v in vertices if bone(v) == 0 and position(v) in outer}
    points = np.array(outer, dtype=float)
    mid = (points.min(axis=0) + points.max(axis=0)) / 2
    radius = np.ptp(points, axis=0)[0] / 2
    unit = np.column_stack(((points[:, :2] - mid[:2]) / radius, np.ones(len(points))))
    uvs = [struct.unpack_from("<2h", rim_vertices[point], 28) for point in outer]
    atlas, *_ = np.linalg.lstsq(unit, uvs, rcond=None)
    assert np.max(np.abs(unit @ atlas - uvs)) < 8
    return atlas


def close_shell(vertices, faces, atlas, expected_loops):
    sides = boundary(vertices, faces)
    groups = connected(sides)
    assert tuple(map(len, groups)) == expected_loops
    outer = max(groups, key=lambda ring: np.ptp(ring, axis=0).max())
    points = np.array(outer, dtype=float)
    center = Vector((points.min(axis=0) + points.max(axis=0)) / 2)
    # All shell vertices are on or forward of a single planar base. Use the
    # plane normal pointing away from the existing shell body.
    base_normal = (Vector(outer[1]) - Vector(outer[0])).cross(Vector(outer[2]) - Vector(outer[0])).normalized()
    assert base_normal.length > .9
    furthest = max((Vector(position(vertices[i])) - center for f in faces for i in f),
                   key=lambda p: abs(p.dot(base_normal)))
    if base_normal.dot(furthest) > 0:
        base_normal.negate()
    assert max(abs((Vector(p) - center).dot(base_normal)) for p in outer) < 1.5
    axis_u = (Vector((1, 0, 0)) - base_normal * base_normal.x).normalized()
    axis_v = (Vector((0, 1, 0)) - axis_u * axis_u.y - base_normal * base_normal.y).normalized()
    radius = max((Vector(p) - center).length for p in outer)

    def space(p):
        offset = Vector(p) - center
        return offset.dot(axis_u), offset.dot(axis_v)

    def sort_ring(ring):
        from math import atan2
        return sorted(ring, key=lambda p: atan2(space(p)[1], space(p)[0]))

    outer = sort_ring(outer)
    patches = [outer]
    if len(groups) == 2:
        inner = sort_ring(next(ring for ring in groups if set(ring) != set(outer)))
        nearest = min(range(len(inner)), key=lambda i: (Vector(outer[0]) - Vector(inner[i])).length)
        inner = inner[nearest:] + inner[:nearest]
        n = len(outer)
        patches = [[outer[i], outer[(i + 1) % n], inner[(i + 1) % n], inner[i]] for i in range(n)]

    caps = []
    for polygon in patches:
        # Respect the game's original triangle winding across each rim.
        directions = [(a, b) for a, b in zip(polygon, polygon[1:] + polygon[:1]) if (a, b) in sides or (b, a) in sides]
        assert directions and len({edge in sides for edge in directions}) == 1
        if directions[0] in sides:
            polygon = polygon[::-1]
        for triangle in tessellate_polygon([[Vector(p) for p in polygon]]):
            caps.append(tuple(polygon[i] for i in triangle))

    uv_to_plane = np.linalg.inv(atlas[:2, :])
    tangent = axis_u * uv_to_plane[0, 0] + axis_v * uv_to_plane[0, 1]
    binormal = axis_u * uv_to_plane[1, 0] + axis_v * uv_to_plane[1, 1]
    template = vertices[faces[0][0]]
    ids = {}
    for triangle in caps:
        for point in triangle:
            if point in ids:
                continue
            vertex = bytearray(template)
            struct.pack_into("<3h", vertex, 0, *point)
            write_direction(vertex, 8, base_normal)
            write_direction(vertex, 12, tangent)
            write_direction(vertex, 16, binormal)
            u, v = space(point)
            uv = np.array((u / radius, v / radius, 1)) @ atlas
            struct.pack_into("<2h", vertex, 28, *np.rint(uv).astype(int))
            ids[point] = len(vertices)
            vertices.append(bytes(vertex))
    return [tuple(ids[p] for p in triangle) for triangle in caps]


def compact(vertices, faces):
    keep = sorted({i for face in faces for i in face})
    remap = {v: i for i, v in enumerate(keep)}
    return [vertices[i] for i in keep], [tuple(remap[i] for i in face) for face in faces]


def belt_round(vertices, faces, hud_vertices, hud_faces):
    # The belt's center-left cartridge is a separate closed component and
    # uses the same native atlas as the first-person cartridge.
    piece = [face for face in faces if all(-43 <= position(vertices[i])[0] <= -12 for i in face)]
    assert len(piece) == 86
    output, triangles = compact(vertices, piece)
    # The belt's projectile points down -Z. The HUD shell chart points +Z
    # into the cylinder. Rotate around Y so the mesh retains its winding.
    half_turn = np.array((-1, 1, -1))
    src = np.array([position(v) for v in output]) * half_turn
    dst = np.array([position(hud_vertices[i]) for f in hud_faces for i in f])
    scale = np.ptp(dst, axis=0) / np.ptp(src, axis=0)
    assert np.all((scale >= 1) & (scale < 1.22))
    center = (src.min(axis=0) + src.max(axis=0)) / 2
    base, tip = [np.linalg.norm(src[src[:, 2] == end, :2] - center[:2], axis=1).max()
                 for end in (src[:, 2].min(), src[:, 2].max())]
    assert tip < base * .5
    skin = hud_vertices[hud_faces[0][0]][20:28]
    for i, native in enumerate(output):
        record = bytearray(native)
        fitted = np.rint(dst.min(axis=0) + (src[i] - src.min(axis=0)) * scale).astype(int)
        struct.pack_into("<3h", record, 0, *fitted)
        for offset in (8, 12, 16):
            direction = np.array(decode_direction(record[offset:offset + 3])) * half_turn
            write_direction(record, offset, Vector(direction / scale if offset == 8 else direction * scale))
        record[20:28] = skin
        output[i] = bytes(record)
    return output, triangles


def inspection_object(name, vertices, faces, offset):
    vertices, faces = compact(vertices, faces)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(v * UNIT for v in position(record)) for record in vertices], [], faces)
    mesh.update()
    uv_layer = mesh.uv_layers.new(name="Metro material UV")
    for loop in mesh.loops:
        u, v = struct.unpack_from("<2h", vertices[loop.vertex_index], 28)
        uv_layer.uv[loop.index].vector = (u / 2048, 1 - v / 2048)
    mesh.normals_split_custom_set_from_vertices([decode_direction(v[8:11]).normalized() for v in vertices])
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.location = Vector((offset, 0, 0)) - sum((v.co for v in mesh.vertices), Vector()) / len(vertices)
    return obj


def inspection_material(texture, textures):
    material = bpy.data.materials.get(texture)
    if material:
        return material
    material = bpy.data.materials.new(texture)
    material.diffuse_color = (.62, .36, .12, 1) if "revolver" in texture else (.45, .16, .08, 1)
    if textures:
        image = bpy.data.images.load(str((textures / texture.replace("\\", "/")).with_suffix(".dds")))
        image.pack()
        material.use_nodes = True
        nodes = material.node_tree.nodes
        albedo = nodes.new("ShaderNodeTexImage")
        albedo.image = image
        nodes.active = albedo
        material.node_tree.links.new(albedo.outputs["Color"], nodes.get("Principled BSDF").inputs["Base Color"])
    return material


def main(source, output, textures=None):
    output.mkdir(parents=True, exist_ok=False)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    duplet, duplet_faces, _, _ = read_part(source, "duplet")
    atlas = base_chart(duplet, split_skin(duplet, duplet_faces)[0])
    receipt = {}
    for offset, name in enumerate(("duplet", "shambler", "bigun", "revolver")):
        vertices, faces, texture, digest = read_part(source, name)
        groups = split_skin(vertices, faces)
        selected = 18 if name in ("shambler", "revolver") else 0
        if name == "revolver":
            belt, belt_faces, same_texture, digest = read_part(source, "belt")
            assert same_texture == texture
            vertices, faces = belt_round(belt, belt_faces, vertices, groups[selected])
        elif name == "duplet":
            for group in groups.values():
                faces.extend(close_shell(vertices, group, atlas, (12, 12)))
        else:
            vertices, faces = compact(vertices, groups[selected])
            faces.extend(close_shell(vertices, faces, atlas, (16,)))
        groups = split_skin(vertices, faces)
        topology = [assert_closed(vertices, group) for group in groups.values()]
        obj = inspection_object(name.title(), vertices, groups[selected], offset * .05)
        obj.data.materials.append(inspection_material(texture, textures))
        resource = struct.pack("<4sII", b"MRG1", len(vertices), len(faces) * 3) + b"".join(vertices)
        resource += b"".join(struct.pack("<3H", *face) for face in faces)
        (output / (name + ".bin")).write_bytes(resource)
        receipt[name] = dict(source_sha256=digest, vertices=len(vertices), indices=len(faces) * 3,
                             sha256=hashlib.sha256(resource).hexdigest(), topology=topology)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                space = area.spaces.active
                space.clip_start = .001
                space.region_3d.view_distance = .30
                space.region_3d.view_location = (.075, 0, 0)
                space.region_3d.view_rotation = Vector((.22, -.72, -.65)).to_track_quat('Z', 'Y')
                space.shading.color_type = "TEXTURE" if textures else "MATERIAL"
                space.overlay.show_floor = False
    bpy.ops.wm.save_as_mainfile(filepath=str(output / "Loose ammo.blend"))
    (output / "geometry.json").write_text(json.dumps(receipt, indent=2) + "\n")


if __name__ == "__main__":
    main(*(Path(value).resolve() for value in sys.argv[sys.argv.index("--") + 1:]))
