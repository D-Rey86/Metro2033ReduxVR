"""Permute an accepted normal HFP2 hand rig into the audited late-visible layout.

Only row indices and the reference palette change. Named global binds must be
identical; authored finger-local endpoints are copied verbatim. Inputs and
generated native fixtures stay private. This tool does not infer a new pose or
establish headset acceptance.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np
from prepare_native_hand_articulation import local_matrix


def require(condition, message):
    if not condition:
        raise ValueError(message)


def global_binds(report):
    bones = report["skeleton"]["bones"]
    names = {bone["name"]: bone for bone in bones}
    require(len(names) == len(bones), "Duplicate skeleton names")
    result, visiting = {}, set()

    def evaluate(name):
        if not name:
            return np.eye(4)
        require(name in names and name not in visiting, "Missing parent or skeleton cycle")
        if name not in result:
            visiting.add(name)
            result[name] = evaluate(names[name]["parent"]) @ local_matrix(names[name])
            visiting.remove(name)
            require(np.isfinite(result[name]).all(), "Nonfinite bind")
        return result[name]

    for name in names:
        evaluate(name)
    return result


def palette_map(report, part):
    parts = [entry for entry in report["mesh"]["parts"] if entry["part"] == part]
    require(len(parts) == 1, "Expected one selected mesh part")
    rows = parts[0]["palette"]
    result = {entry["name"]: entry["base_row"] for entry in rows}
    require(len(result) == len(rows), "Duplicate palette names")
    return result


def remap(source, normal, late, normal_part, late_part, side):
    require(side in ("left", "right"), "Unknown hand")
    require(len(source) >= 64, "Short rig")
    tag, count, palm, floats = struct.unpack_from("<4sIII", source)
    require((tag, count, floats) == (b"HFP2", 15, 964), "Expected accepted HFP2 layout")
    require(len(source) == 64 + count * 156 + floats * 4, "Invalid rig length")
    short = "l" if side == "left" else "r"
    source_first, target_first = (0, 3) if side == "left" else (54, 72)
    source_palm, target_palm = (51, 57) if side == "left" else (105, 126)
    require(palm == source_palm, "Wrong source palm")
    names = [f"bip01_{short}_finger{digit}{suffix}"
             for digit in range(5) for suffix in ("", "1", "2")]
    names += [f"bip01_{short}_foretwist", f"bip01_{short}_foretwist1", f"bip01_{short}_hand"]
    original_rows = list(range(source_first, source_first + 54, 3))
    target_rows = list(range(target_first, target_first + 45, 3))
    target_rows += [target_palm - 6, target_palm - 3, target_palm]
    normal_map, late_map = palette_map(normal, normal_part), palette_map(late, late_part)
    normal_bind, late_bind = global_binds(normal), global_binds(late)
    mapping = []
    for name, old, new in zip(names, original_rows, target_rows):
        require(normal_map.get(name) == old and late_map.get(name) == new,
                "Unsupported named palette correspondence")
        require(np.array_equal(normal_bind[name], late_bind[name]), "Named global binds differ")
        mapping.append((name, old, new))

    raw = bytearray(source)
    struct.pack_into("<I", raw, 8, target_palm)
    for index in range(count):
        offset = 64 + index * 156
        row, digit, parent = struct.unpack_from("<IIi", source, offset)
        expected_parent = -1 if index % 3 == 0 else index - 1
        require((row, digit, parent) == (original_rows[index], index // 3, expected_parent),
                "Unsupported digit chain")
        values = np.frombuffer(source[offset + 12:offset + 156], dtype="<f4")
        require(np.isfinite(values).all(), "Nonfinite rig transforms")
        struct.pack_into("<I", raw, offset, target_rows[index])
    palette_offset = 64 + count * 156
    # Always read the immutable source: these row ranges overlap.
    for _, old, new in mapping:
        raw[palette_offset + (new + 1) * 16:palette_offset + (new + 4) * 16] = \
            source[palette_offset + (old + 1) * 16:palette_offset + (old + 4) * 16]
    require(raw[16:64] == source[16:64], "Palm bind changed")
    for index in range(count):
        offset = 64 + index * 156
        require(raw[offset + 4:offset + 156] == source[offset + 4:offset + 156],
                "Authored transform changed")
    return bytes(raw), mapping


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--normal-report", type=Path, required=True)
    parser.add_argument("--late-report", type=Path, required=True)
    parser.add_argument("--normal-part", type=int, required=True)
    parser.add_argument("--late-part", type=int, required=True)
    parser.add_argument("--side", choices=("left", "right"), required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    source = args.source.read_bytes()
    normal_bytes, late_bytes = args.normal_report.read_bytes(), args.late_report.read_bytes()
    raw, mapping = remap(source, json.loads(normal_bytes), json.loads(late_bytes),
                         args.normal_part, args.late_part, args.side)
    args.output.mkdir(parents=True)  # Fresh leaf; never overwrite existing evidence.
    (args.output / "runtime.rig").write_bytes(raw)
    receipt = dict(side=args.side, mapping=mapping,
                   sourceSha256=hashlib.sha256(source).hexdigest(),
                   normalReportSha256=hashlib.sha256(normal_bytes).hexdigest(),
                   lateReportSha256=hashlib.sha256(late_bytes).hexdigest(),
                   runtimeSha256=hashlib.sha256(raw).hexdigest(),
                   scope="Exact bind equality and permutation; no runtime or headset acceptance")
    (args.output / "receipt.json").write_text(json.dumps(receipt, indent=2) + "\n")
    print("Prepared exact", args.side, "late-visible row permutation:", receipt["runtimeSha256"])


if __name__ == "__main__":
    main()
