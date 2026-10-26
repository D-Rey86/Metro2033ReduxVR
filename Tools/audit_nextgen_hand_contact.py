"""Audit measured Next-Gen outfit contact boxes against captured native geometry."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

import numpy as np

root = Path(__file__).resolve().parents[1]
headers = root / 'ThirdParty/3Dmigoto/DirectX11'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--captures', type=Path,
    default=root / 'Builds/nextgen-experimental-20261024')
args = parser.parse_args()
source = (headers / 'HackerContext.cpp').read_text()
numbers = lambda text: [float(v) for v in re.findall(r'([-+\d.eE]+)f\b', text)]
normal = np.array(numbers((headers / 'PreferredLeftHandPoseRows.inl').read_text())).reshape(18, 3, 4)
wrist = re.search(r'gameplayWristCoeffs\[\] = \{(.*?)\n\t\};', source, re.S)[1]
cut = np.array(numbers(wrist)).reshape(-1, 4)[:, 0].sum()
mapping = re.search(r'lateVisiblePoseMap\[\] = \{(.*?)\n\t\};', source, re.S)[1]
late = {int(target): normal[int(index)] for target, index in re.findall(r'\{(\d+),(\d+)\}', mapping)}
header = (headers / 'NextGenHandContact.h').read_text()
frames = np.array(numbers(re.search(r'frames\[2\]\[12\]=\{(.*?)\n    \};', header, re.S)[1])).reshape(2, 3, 4)
halves = np.array(numbers(re.search(r'half\[2\]=\{(.*?)\n    \};', header, re.S)[1])).reshape(2, 3)

cases = [
    ('armory', 'ng29b-normal-regression-01/front-line-census-ready-01', 21762,
     'C6FF578B96246D37', 51, 0, 1315, 1198),
    ('ranger', 'ng28-outfit-control-01/ranger-census-01', 17784,
     'D122188825C00007', 57, 3, 1103, 1085),
]
results = []
for shape, (name, folder, count, fingerprint, palm, finger, vertices, contact_count) in enumerate(cases):
    paths = list((args.captures / folder).glob(f'{count}*-vertices.bin'))
    assert len(paths) == 1, paths
    vb = paths[0].read_bytes()
    ib = paths[0].with_name(paths[0].name.replace('-vertices.bin', '-indices.bin')).read_bytes()
    assert len(vb) % 32 == 0 and len(ib) == count * 2
    measured = 14695981039346656037
    for byte in ib + vb:
        measured = ((measured ^ byte) * 1099511628211) & 0xffffffffffffffff
    assert f'{measured:016X}' == fingerprint
    positions = np.array([struct.unpack_from('<3h', vb, i) for i in range(0, len(vb), 32)]) * (12 / 32768)
    bones = np.array([struct.unpack_from('<4B', vb, i + 20) for i in range(0, len(vb), 32)])
    weights = np.array([struct.unpack_from('<4B', vb, i + 24) for i in range(0, len(vb), 32)]) / 255
    indices = np.frombuffer(ib, dtype='<u2')
    assert int(indices.max()) < len(positions)
    adjacency = {int(i): set() for i in indices}
    for triangle in indices.reshape(-1, 3):
        for i in triangle:
            adjacency[int(i)].update(map(int, triangle))
    components = []
    while adjacency:
        pending, component = [next(iter(adjacency))], set()
        while pending:
            i = pending.pop()
            if i in adjacency:
                component.add(i)
                pending.extend(adjacency.pop(i))
        ids = sorted(component)
        if positions[ids, 0].max() < 0 and palm in bones[ids] and finger in bones[ids]:
            components.append(ids)
    assert len(components) == 1 and len(components[0]) == vertices
    ids = [i for i in components[0] if positions[i, 0] <= cut]
    assert len(ids) == contact_count
    palette = {i * 3: row for i, row in enumerate(normal)} if not shape else late
    assert all(not w or b in palette for i in ids for b, w in zip(bones[i], weights[i]))
    points = np.array([sum(w * (palette[b] @ np.r_[positions[i], 1])
        for b, w in zip(bones[i], weights[i]) if w) for i in ids])
    frame, half = frames[shape], halves[shape]
    assert np.max(np.abs(frame[:, :3].T @ frame[:, :3] - np.eye(3))) < 1e-7
    assert np.linalg.det(frame[:, :3]) > 0
    local = (points - frame[:, 3]) @ frame[:, :3]
    assert np.max(np.abs(local) - half) < 1e-7
    # Both bounds must be supported by actual geometry, rather than padding.
    assert np.max(np.abs(local.max(0) - half)) < 1e-7
    assert np.max(np.abs(local.min(0) + half)) < 1e-7
    results.append(dict(outfit=name, geometry=fingerprint,
        componentVertices=vertices, contactVertices=contact_count,
        vertexSha256=hashlib.sha256(vb).hexdigest(),
        indexSha256=hashlib.sha256(ib).hexdigest()))

print(json.dumps(dict(evidence='Offline native geometry and Legacy pose correspondence', cases=results), indent=2))
