"""Complete the local Redux throwing-knife mesh in Blender background mode.

Arguments after -- are the extracted att_knife.model, the installed knife
asset folder (for the original texture), and a new output directory.
"""

import hashlib
import json
import struct
import sys
from pathlib import Path

import bpy
from mathutils import Vector
from mathutils.geometry import tessellate_polygon

sys.path.insert(0, str(Path(__file__).resolve().parent))
from prepare_loose_reload_meshes import (
    assert_closed, boundary, inspection_object, position, write_direction,
)
from audit_native_gas_mask_asset import audit


def ordered_rims(vertices, faces):
    edges = boundary(vertices, faces)
    successors = dict(edges)
    assert len(successors) == len(edges) == len(set(successors.values()))
    rims = []
    while successors:
        start = first = min(successors)
        rim = [start]
        while (start := successors.pop(start)) != first:
            rim.append(start)
        rims.append(rim)
    return rims


def close_rim(vertices, faces, rim):
    # Use a closed winding opposite the existing boundary. The cap samples the
    # original handle material inside a face adjoining that boundary.
    loop = rim[::-1]
    edge = (rim[0], rim[1])
    for source in faces:
        points = tuple(position(vertices[i]) for i in source)
        if edge in zip(points, points[1:] + points[:1]):
            break
    else:
        raise ValueError("Missing native face at the rim")
    coords = [Vector(point) for point in loop]
    triangles = tessellate_polygon([coords])
    normal = sum(((coords[b] - coords[a]).cross(coords[c] - coords[a]) for a, b, c in triangles), Vector()).normalized()
    assert abs(normal.z) > .98 and len(triangles) == len(loop) - 2
    tangent = (Vector((1, 0, 0)) - normal * normal.x).normalized()
    binormal = normal.cross(tangent)
    tex = [struct.unpack_from("<2h", vertices[index], 28) for index in source]
    uv = [round(sum(axis) / 3) for axis in zip(*tex)]
    start = len(vertices)
    for point in loop:
        record = bytearray(vertices[source[0]])
        struct.pack_into("<3h", record, 0, *point)
        write_direction(record, 8, normal)
        write_direction(record, 12, tangent)
        write_direction(record, 16, binormal)
        struct.pack_into("<2h", record, 28, *uv)
        vertices.append(bytes(record))
    return [tuple(start + i for i in triangle) for triangle in triangles]


def limits(vertices):
    return [list(map(choose, zip(*map(position, vertices)))) for choose in (min, max)]


def main(model, installed, output):
    details, parts = audit(model)
    assert details["sha256"] == "267cf2ab32ea84e3de9a8f4517154ee6487a7e43a411312bcb5ab013a9fa53bd"
    assert [(p["vertex_count"], p["index_count"]) for p in details["parts"]] == [(223, 807), (33, 105)]
    vertices, faces = [], []
    body, pommel = tuple(parts.values())
    for piece in (body, pommel):
        start = len(vertices)
        raw = piece["vertices.bin"]
        for offset in range(0, len(raw), 32):
            record = bytearray(raw[offset:offset + 32])
            record[20:24] = bytes(4)
            # The restored piece has one point one packed unit past the
            # previous pommel. Keep the calibrated outer envelope exact.
            if position(record)[2] == -336:
                struct.pack_into("<h", record, 4, -335)
            vertices.append(bytes(record))
        faces.extend(tuple(i + start for i in f) for f in struct.iter_unpack("<3H", piece["indices-u16.bin"]))
    primary = b"".join(vertices[:223])
    assert hashlib.sha256(primary).hexdigest() == "66aaefddf63285d624c35ee028d9619c8187f3d0512fd9cd70ca9206fcc299e0"
    rims = ordered_rims(vertices, faces)
    assert sorted(map(len, rims)) == [10, 12]
    for rim in rims:
        faces.extend(close_rim(vertices, faces, rim))
    assert limits(vertices) == [[-16, -66, -335], [15, 47, 334]]
    topology = assert_closed(vertices, faces)
    assert len(vertices) == 278 and len(faces)*3 == 966
    geometry = output / "body"
    geometry.mkdir(parents=True, exist_ok=False)
    (geometry / "vertices.bin").write_bytes(b"".join(vertices))
    (geometry / "indices.bin").write_bytes(b"".join(struct.pack("<3I", *face) for face in faces))

    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.preferences.filepaths.save_version = 0
    knife = inspection_object("Throwing knife", vertices, faces, 0)
    knife.rotation_euler.y = 1.57079632679
    image = bpy.data.images.load(str(installed / "albedo.dds"))
    image.pack()
    material = bpy.data.materials.new("Native throwing knife")
    material.use_nodes = True
    nodes = material.node_tree.nodes
    albedo = nodes.new("ShaderNodeTexImage")
    albedo.image = image
    nodes.active = albedo
    material.node_tree.links.new(albedo.outputs["Color"], nodes.get("Principled BSDF").inputs["Base Color"])
    knife.data.materials.append(material)
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                view = area.spaces.active
                view.region_3d.view_distance = .36
                view.region_3d.view_rotation = Vector((.22, -.32, .92)).to_track_quat('Z', 'Y')
                view.shading.color_type = "TEXTURE"
                view.overlay.show_floor = False
    bpy.ops.wm.save_as_mainfile(filepath=str(output / "Throwing knife.blend"))
    receipt = dict(source_sha256=details["sha256"], vertices=len(vertices), indices=len(faces)*3,
                   topology=topology, bounds=limits(vertices), files={
                       f"body/{file.name}": hashlib.sha256(file.read_bytes()).hexdigest()
                       for file in sorted(geometry.iterdir())})
    (output / "geometry.json").write_text(json.dumps(receipt, indent=2) + "\n")


if __name__ == "__main__":
    main(*(Path(argument).resolve() for argument in sys.argv[sys.argv.index("--") + 1:]))
