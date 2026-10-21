"""Offline inventory of measured Redux hand skeletons and compact mesh palettes.

Version-20 skeletons contain chunks 1 (records) and 2 (string table). Their
measured 38-byte bone record stores two string indices, seven floats, and a
16-bit value. Remaining metadata is hashed and left uninterpreted. Float
rotation convention, world units, and native pose evaluation are not assumed.
Game-derived output must stay in a private/ignored evidence directory.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct

from audit_native_gas_mask_asset import chunks, require


def sha(data):
    return hashlib.sha256(data).hexdigest()


def skeleton(data):
    require(data and data[0] == 20, "Expected measured version-20 skeleton")
    sections = chunks(data[1:])
    require(set(sections) == {1, 2}, "Unexpected skeleton sections")
    table = sections[2]
    require(len(table) >= 5 and table[-1] == 0, "Incomplete string table")
    string_count, = struct.unpack_from("<I", table)
    raw_names = table[4:].split(b"\0")[:-1]
    require(0 < string_count <= 4096, "Unsupported string-table count")
    require(len(raw_names) == string_count and raw_names[0] == b"", "String count/root mismatch")
    names = [value.decode("ascii") for value in raw_names]
    body = sections[1]
    require(len(body) >= 20, "Incomplete skeleton record header")
    header = struct.unpack_from("<5I", body)
    count = header[4]
    require(header[0] == 8 and 0 < count <= 512, "Unsupported record header/count")
    end = 20 + count * 38
    require(end <= len(body), "Truncated bone records")
    bones = []
    for index in range(count):
        name, parent, *values = struct.unpack_from("<II7fH", body, 20 + index * 38)
        require(name < string_count and parent < string_count, "Bone string index outside table")
        floats, marker = values[:7], values[7]
        require(all(math.isfinite(value) for value in floats), "Nonfinite bone record")
        norm = sum(value * value for value in floats[:4])
        require(abs(norm - 1) < 1e-4 and marker == 1, "Unsupported rotation/record marker")
        require(names[name], "Empty bone name")
        bones.append(dict(index=index, name=names[name], parent=names[parent],
                          rotation4=floats[:4], translation3=floats[4:], raw_marker=marker))
    by_name = {bone["name"]: bone for bone in bones}
    require(len(by_name) == count, "Duplicate bone name")
    for bone in bones:
        seen = set()
        node = bone
        while node["parent"]:
            require(node["name"] not in seen, "Cyclic skeleton parent chain")
            seen.add(node["name"])
            require(node["parent"] in by_name, "Missing skeleton parent")
            node = by_name[node["parent"]]
    chains = {}
    for side in ("l", "r"):
        arm = [f"bip01_{side}_{part}" for part in ("clavicle", "upperarm", "forearm", "hand")]
        require(all(name in by_name for name in arm), "Missing arm-chain record")
        require(all(by_name[child]["parent"] == parent for parent, child in zip(arm, arm[1:])),
                "Arm chain is not direct")
        fingers = {}
        for digit in range(5):
            stem = f"bip01_{side}_finger{digit}"
            chain = [stem]
            while True:
                children = [bone["name"] for bone in bones
                            if bone["parent"] == chain[-1] and bone["name"].startswith(stem)]
                require(len(children) <= 1, "Ambiguous finger chain")
                if not children:
                    break
                chain.append(children[0])
            require(chain[0] in by_name and by_name[chain[0]]["parent"] == arm[-1],
                    "Finger root is not attached to hand")
            fingers[str(digit)] = chain
        chains[side] = dict(arm=arm, fingers=fingers,
                           segment_translation_norms_native_units={
                               name: math.sqrt(sum(v * v for v in by_name[name]["translation3"]))
                               for name in arm[1:]})
    return dict(version=20, count=count, header=list(header), bones=bones, chains=chains,
                uninterpreted_tail=dict(bytes=len(body)-end, sha256=sha(body[end:])),
                convention="Record fields only; quaternion order and units not established")


def mesh(data, rig):
    top = chunks(data)
    require(1 in top and len(top[1]) == 64 and top[1][0] in (22, 23), "Unsupported mesh header")
    require(top[1][1] == 4 and 9 in top, "Expected skinned mesh hierarchy")
    parts = []
    streams = {}
    for key, payload in chunks(top[9]).items():
        part = chunks(payload)
        require({1, 4, 5}.issubset(part), "Missing required skinned-part chunk")
        require(part[1][:2] == bytes((top[1][0], 5)), "Unexpected skinned part header")
        skin = part[5]
        require(skin, "Missing skin table")
        count = skin[0]
        offset = 1 + count + count * 60
        require(count > 0 and offset + 4 <= len(skin), "Truncated skin metadata")
        ids = list(skin[1:1+count])
        require(len(set(ids)) == count and max(ids) < rig["count"], "Invalid skeleton-index table")
        vertices, = struct.unpack_from("<I", skin, offset)
        vb = skin[offset+4:]
        require(vertices > 0 and len(vb) == vertices * 32, "Invalid packed vertex length")
        require(len(part[4]) >= 4, "Truncated triangle counts")
        triangles, shadows = struct.unpack_from("<HH", part[4])
        require(len(part[4]) == 4 + 6 * (triangles + shadows), "Invalid packed index length")
        ib = part[4][4:4+triangles*6]
        all_indices = struct.unpack("<" + "H" * ((len(part[4])-4)//2), part[4][4:])
        require(all_indices and max(all_indices) < vertices, "Triangle vertex outside stream")
        usage = [0] * count
        for start in range(0, len(vb), 32):
            weights = vb[start+24:start+28]
            require(sum(weights) == 255, "Unsupported packed weight normalization")
            for row, weight in zip(vb[start+20:start+24], weights):
                if weight:
                    require(row % 3 == 0 and row//3 < count, "Bone row outside compact palette")
                    usage[row//3] += 1
        mapping = [dict(compact_slot=slot, base_row=slot*3, first_float4=1+slot*3,
                        skeleton_index=bone, name=rig["bones"][bone]["name"],
                        weighted_vertex_mentions=usage[slot]) for slot, bone in enumerate(ids)]
        parts.append(dict(part=key, vertex_count=vertices, index_count=triangles*3,
                          shadow_index_count=shadows*3, palette=mapping,
                          vertices_sha256=sha(vb), indices_sha256=sha(ib)))
        streams[key] = (vb, ib)
    require(parts, "Empty mesh hierarchy")
    return parts, streams


def audit(skeleton_path, mesh_path, capture=None, part=None):
    skeleton_bytes, mesh_bytes = skeleton_path.read_bytes(), mesh_path.read_bytes()
    rig = skeleton(skeleton_bytes)
    parts, streams = mesh(mesh_bytes, rig)
    report = dict(schema=1, evidence="STATIC decoded asset records; optional historical capture byte match",
                  skeleton=dict(path=str(skeleton_path.resolve()), sha256=sha(skeleton_bytes), **rig),
                  mesh=dict(path=str(mesh_path.resolve()), sha256=sha(mesh_bytes), parts=parts),
                  limits="No game launch. No pose deformation, ABI, live owner, visual, timing, or GPU compatibility proof.")
    if capture is not None:
        require(part in streams, "Capture comparison requires an existing part")
        vb, ib = streams[part]
        captured_vb = (capture / "vertices.bin").read_bytes()
        captured_ib = (capture / "indices.bin").read_bytes()
        report["capture"] = dict(path=str(capture.resolve()), part=part,
                                 vertices_exact=vb == captured_vb, indices_exact=ib == captured_ib,
                                 vertices_sha256=sha(captured_vb), indices_sha256=sha(captured_ib))
        require(vb == captured_vb and ib == captured_ib, "Historical capture differs from selected asset part")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--skeleton", type=Path, required=True)
    parser.add_argument("--mesh", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--capture", type=Path)
    parser.add_argument("--part", type=int)
    args = parser.parse_args()
    require(not args.output.exists(), "Output already exists; preserve prior evidence")
    report = audit(args.skeleton, args.mesh, args.capture, args.part)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print("Bones:", report["skeleton"]["count"], "parts:", len(report["mesh"]["parts"]))
    for item in report["mesh"]["parts"]:
        print("Part", item["part"], "indices", item["index_count"], "palette", len(item["palette"]))
    if "capture" in report:
        print("PASS: historical captured vertex and index streams are byte-identical")


if __name__ == "__main__":
    main()
