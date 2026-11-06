"""Reproduce hand influence envelopes from private native assets.

No game launch or asset edits. Output belongs in an ignored/private directory.
The independent weighted-vertex replay checks the shipped conservative bounds;
it does not establish physical reach, rendering, or controller compatibility.
"""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import re
import struct

import numpy as np

from audit_native_hand_rig import mesh, skeleton


def audit(mesh_path, skeleton_path, part, late, left=False, armory=False, opening=False):
    assert not (armory or opening) or (not late and not left)
    assert not (armory and opening)
    root = Path(__file__).resolve().parents[1]
    source = (root / "ThirdParty/3Dmigoto/DirectX11/HackerContext.cpp").read_text()
    wrist = re.search(r"gameplayWristCoeffs\[\] = \{(.*?)\n\t\};", source, re.S)[1]
    numbers = [float(v) for v in re.findall(r"([-+]?\d*\.\d+(?:e[-+]?\d+)?)f", wrist)]
    wrist_plane = -np.array(numbers).reshape(-1, 4)[:, 0].sum()
    if left:
        wrist_plane = -wrist_plane
    mesh_bytes, skeleton_bytes = mesh_path.read_bytes(), skeleton_path.read_bytes()
    rig = skeleton(skeleton_bytes)
    parts, streams = mesh(mesh_bytes, rig)
    record = next(p for p in parts if p["part"] == part)
    assert record["index_count"] == (21762 if armory else 21252 if opening else 17784 if late else 12132)
    vb, ib = streams[part]
    positions = np.array([struct.unpack_from("<3h", vb, i) for i in range(0, len(vb), 32)]) * (12 / 32768)
    rows = np.array([struct.unpack_from("<4B", vb, i + 20) for i in range(0, len(vb), 32)])
    weights = np.array([struct.unpack_from("<4B", vb, i + 24) for i in range(0, len(vb), 32)])
    assert np.all(weights.sum(axis=1) == 255)
    indices = struct.unpack("<" + "H" * (len(ib) // 2), ib)
    adjacent = {n: set() for n in indices}
    for start in range(0, len(indices), 3):
        triangle = indices[start:start + 3]
        for n in triangle:
            adjacent[n].update(triangle)
    components = []
    while adjacent:
        pending, component = [next(iter(adjacent))], set()
        while pending:
            n = pending.pop()
            if n in adjacent:
                component.add(n)
                pending.extend(adjacent.pop(n))
        components.append(sorted(component))
    if left:
        candidates = [c for c in components if positions[c, 0].max() < 0 and positions[c, 0].min() < -.8]
    else:
        candidates = [c for c in components if positions[c, 0].min() > 0 and positions[c, 0].max() > .8]
    assert armory or opening or len(candidates) == 1, "Anatomical hand component must be unambiguous"
    # Armory has separate cuff islands; clip the entire right side at the same
    # measured wrist plane so no weighted hand-boundary vertex is omitted.
    component = sorted(set(indices)) if armory or opening else candidates[0]
    selected = [n for n in component if positions[n, 0] <= wrist_plane] if left else [
                n for n in component if positions[n, 0] >= wrist_plane]
    assert len(selected) == (1198 if armory else 1251 if opening else 1085 if late else (1109 if left else 1088))
    filename = "OpeningHandContact.h" if opening else "ArmoryHandContact.h" if armory else "HealingLeftHandBounds.h" if left else ("SharedHandContactBounds.h" if late else "HealingHandBounds.h")
    header = (root / "ThirdParty/3Dmigoto/DirectX11" / filename).read_text()
    if left:
        table = "late" if late else "normal"
        header = re.search(r"static const HealingHand::Influence " + table + r"\[\]=\{(.*?)\};", header, re.S)[1]
    pattern = r"\{(\d+),\{([^{}]+)\},\{([^{}]+)\}\}"
    shipped = {int(row): (np.array([float(v.rstrip('f')) for v in low.split(',')]),
                         np.array([float(v.rstrip('f')) for v in high.split(',')]))
               for row, low, high in re.findall(pattern, header)}
    mentions = {}
    for n in selected:
        for row, weight in zip(rows[n], weights[n]):
            if weight:
                mentions.setdefault(int(row), []).append(n)
    assert set(mentions) == set(shipped)
    envelope_error = 0
    corners = {}
    for row, ids in mentions.items():
        low, high = positions[ids].min(0), positions[ids].max(0)
        error = max(np.max(abs(low - shipped[row][0])), np.max(abs(high - shipped[row][1])))
        assert error < 1e-9, (row, error)
        envelope_error = max(envelope_error, float(error))
        corners[row] = np.array(list(itertools.product(*zip(*shipped[row]))))
    # Distinct oracle: replay every weighted vertex, rather than replaying the
    # bound function itself. Arbitrary affine palettes also exercise shearing.
    rng = np.random.default_rng(20261007)
    p = np.column_stack((positions[selected], np.ones(len(selected))))
    max_excess = 0
    for _ in range(256):
        palettes = {row: rng.normal(size=(3, 4)) for row in mentions}
        influence_points = np.concatenate([np.column_stack((corners[row], np.ones(8))) @ m.T
                                           for row, m in palettes.items()])
        low, high = influence_points.min(0), influence_points.max(0)
        posed = np.zeros((len(selected), 3))
        for row, m in palettes.items():
            coefficient = ((rows[selected] == row) * weights[selected]).sum(1) / 255
            posed += (p @ m.T) * coefficient[:, None]
        excess = max(float(np.max(low - posed)), float(np.max(posed - high)), 0)
        assert excess < 1e-8
        max_excess = max(max_excess, excess)
    return dict(schema=1, side="left" if left else "right", mesh_sha256=hashlib.sha256(mesh_bytes).hexdigest(),
                skeleton_sha256=hashlib.sha256(skeleton_bytes).hexdigest(), part=part,
                vertex_sha256=record["vertices_sha256"], component_vertices=len(component),
                clipped_vertices=len(selected), wrist_plane=float(wrist_plane),
                influences=len(mentions), max_envelope_literal_error=envelope_error,
                independent_palettes=256, weighted_vertices_outside_bounds=max_excess,
                scope="Offline asset/enclosure proof; no runtime or physical acceptance")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mesh", type=Path, required=True)
    parser.add_argument("--skeleton", type=Path, required=True)
    parser.add_argument("--part", type=int, required=True)
    parser.add_argument("--late", action="store_true")
    parser.add_argument("--opening", action="store_true", help="Audit prologue right contact envelopes")
    parser.add_argument("--armory", action="store_true", help="Audit post-Armory right contact envelopes")
    parser.add_argument("--left", action="store_true", help="Audit the articulated left injection target")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.output.exists():
        parser.error("Refusing to replace existing evidence")
    result = audit(args.mesh, args.skeleton, args.part, args.late, args.left, args.armory, args.opening)
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
