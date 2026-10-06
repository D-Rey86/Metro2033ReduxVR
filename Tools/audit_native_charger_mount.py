"""Offline handle-up mount measurement. Never edits game assets or the .blend.

The fixed loop is a welded connected component of the ORIGINAL root-weighted
mesh, seeded at vertex 312 after geometry inspection. Coordinates are derived
from the packed mesh, not from the inspection camera or guessed Euler angles.
Output is a shader-test fixture, NOT a deployed placement/lighting solution.
"""
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ASSET = ROOT / 'Builds/native-charger-approved-runtime-20260926'
OUTPUT = ROOT / 'Builds/native-charger-waist-mount-20260927'
NAMES = ('body', 'detail-99', 'detail-180-a', 'detail-84', 'detail-180-b', 'detail-180-c')


def measure():
    raw = (ASSET / 'body/vertices.bin').read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '99e467e941fa52a69bd2a792eec5223de2159271ad5f5aa01768e452ba1fe096'
    records = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 32)
    local = np.ndarray((len(records), 4), dtype='<i2', buffer=raw, strides=(32, 2))[:, :3] * (3 / 8192)
    indices = np.fromfile(ASSET / 'body/indices.bin', dtype='<u4').reshape(-1, 3)
    original = records[:4590]
    root = (original[:, 22] == 36) & (original[:, 26] == 255)
    parent = list(range(4590))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    def union(a, b):
        parent[find(a)] = find(b)

    keys = {}
    for i in np.flatnonzero(root):
        key = tuple(local[i])
        if key in keys:
            union(i, keys[key])
        else:
            keys[key] = i
    for face in indices[:4848]:
        if root[face].all():
            union(int(face[0]), int(face[1]))
            union(int(face[0]), int(face[2]))
    ids = np.array([i for i in np.flatnonzero(root) if find(i) == find(312)])
    assert len(ids) == 187
    loop = np.unique(local[ids], axis=0)
    low, high = loop.min(axis=0), loop.max(axis=0)
    # Both attachment ends occupy +X; the long closed crossbar occupies -X.
    # The authored crossbar is curved, not planar. Use its measured outermost
    # point as the mounting landmark, without fitting/straightening the mesh.
    outer = loop[loop[:, 0] == low[0]]
    assert len(outer) == 1
    anchor = (outer.min(axis=0) + outer.max(axis=0)) / 2
    assert low[2] < anchor[2] < high[2]

    instance = np.fromfile(ASSET / 'body/instance.bin', dtype='<f4').reshape(4, 4).astype(float)
    payload = instance[3].copy()
    # The fourth native row is MATERIAL DATA, never homogeneous coordinates.
    instance[3] = (0, 0, 0, 1)
    bone = np.eye(4)
    bone[:3] = np.fromfile(ASSET / 'body/cb8.bin', dtype='<f4').reshape(-1, 4)[37:40]
    root_from_capture = np.linalg.inv(instance @ bone)
    # Gauge overlay is planar in root-local Y and faces +Y. This establishes
    # which face goes outward independently of the loop's up direction.
    gauge = np.fromfile(ASSET / 'detail-84/expected.bin', dtype='<f4').reshape(-1, 8)
    gauge_root = gauge[:, :3] @ root_from_capture[:3, :3].T + root_from_capture[:3, 3]
    gauge_normals = gauge[:, 3:6] @ root_from_capture[:3, :3].T
    assert np.ptp(gauge_root[:, 1]) < 1e-6
    assert np.min(gauge_normals[:, 1]) > .99
    # Proper rotation: local -X -> body up; local +Y -> body forward;
    # local -Z -> body right. No mirroring, resizing or independent part moves.
    rotation = np.array([[0, 0, -1], [-1, 0, 0], [0, 1, 0]], dtype=float)
    assert np.linalg.det(rotation) == 1
    body_from_root = np.eye(4)
    body_from_root[:3, :3] = rotation
    grab = np.array([.05, -.66, .18])  # existing grab-volume reference, not new input policy
    body_from_root[:3, 3] = grab - rotation @ anchor
    mount = body_from_root @ root_from_capture
    all_points = []
    for name in NAMES:
        e = np.fromfile(ASSET / name / 'expected.bin', dtype='<f4').reshape(-1, 8)
        p = e[:, :3] @ mount[:3, :3].T + mount[:3, 3]
        all_points.append(p)
    handle_body = loop @ rotation.T + body_from_root[:3, 3]
    assert abs(handle_body[:, 1].max() - grab[1]) < 1e-10
    np.testing.assert_allclose(rotation @ anchor + body_from_root[:3, 3], grab, atol=1e-12)
    all_points = np.concatenate(all_points)
    return mount, all_points, ids, dict(
        handle_vertex_ids=ids.tolist(), handle_bounds_root=[low.tolist(), high.tolist()],
        anchor_root=anchor.tolist(), anchor_definition='outermost vertex of curved fixed-loop crossbar',
        root_to_body=body_from_root.tolist(), captured_to_body=mount.tolist(),
        native_material_payload=payload.tolist(),
        assembly_bounds_body=[all_points.min(0).tolist(), all_points.max(0).tolist()],
        gauge_outward_normal_min=float(gauge_normals[:, 1].min()),
        scope='Offline unit-world-scale fixture. Existing HMD-relative grab reference; not a pelvis tracker. No game deployment.')


def main():
    mount, points, ids, report = measure()
    OUTPUT.mkdir(exist_ok=True)
    fixtures = []
    for yaw, pitch, roll in ((0, 0, 0), (65, -50, 20), (-110, 40, -25)):
        y, p, r = np.deg2rad([yaw, pitch, roll])
        ry = np.array([[np.cos(y), 0, np.sin(y)], [0, 1, 0], [-np.sin(y), 0, np.cos(y)]])
        rx = np.array([[1, 0, 0], [0, np.cos(p), -np.sin(p)], [0, np.sin(p), np.cos(p)]])
        rz = np.array([[np.cos(r), -np.sin(r), 0], [np.sin(r), np.cos(r), 0], [0, 0, 1]])
        head = ry @ rx @ rz
        right = head[:, 0] * [1, 0, 1]
        right /= np.linalg.norm(right)
        body = np.column_stack((right, [0, 1, 0], [right[2], 0, -right[0]]))
        game_from_body = np.diag([1, 1, -1]) @ head.T @ body
        for eye in (-.032, .032):
            view = np.eye(4)
            view[:3, :3] = game_from_body
            view[0, 3] = eye
            fixtures.append((view @ mount)[:3])
            # Undo view transform; head pitch/roll must not tip the loop in
            # tracking space. Uses independent known local direction, not mesh PCA.
            root_to_body = np.asarray(report['root_to_body'])
            capture_from_root = np.linalg.solve(mount, root_to_body)
            direction = (view @ mount @ capture_from_root)[:3, :3] @ [-1, 0, 0]
            tracking = head @ np.diag([1, 1, -1]) @ direction
            np.testing.assert_allclose(tracking, [0, 1, 0], atol=1e-12)
    np.asarray(fixtures, dtype='<f4').tofile(OUTPUT / 'mount-parents.bin')
    report['stereo_pose_count'] = len(fixtures)
    (OUTPUT / 'mount-audit.json').write_text(json.dumps(report, indent=2))
    # Orthographic geometry diagnostic: no texture/material/lighting claim.
    # This also makes the selected connected component visually reviewable.
    body = points[:5193]
    triangles = np.fromfile(ASSET / 'body/indices.bin', dtype='<u4').reshape(-1, 3)
    selected = np.isin(triangles, ids).all(axis=1)
    canvas = Image.new('RGB', (1100, 700), (244, 244, 244))
    draw = ImageDraw.Draw(canvas)
    for panel, horizontal, depth, label in ((0, 0, 2, 'Front (outside looking toward body)'),
                                             (1, 2, 0, 'Side (front of player is right)')):
        projected = body[:, [horizontal, 1]] * [1, -1]
        center = (projected.min(0) + projected.max(0)) / 2
        screen = (projected - center) * 1200 + [275 + panel * 550, 340]
        for face in np.argsort(body[triangles, depth].mean(axis=1)):
            tri = triangles[face]
            a, b, c = body[tri]
            normal = np.cross(b - a, c - a)
            length = np.linalg.norm(normal)
            shade = int(135 + 55 * (abs(normal[depth]) / length if length else 0))
            draw.polygon([tuple(screen[i]) for i in tri],
                         fill=(230, 135, 35) if selected[face] else (shade, shade, shade),
                         outline=(80, 80, 80))
        draw.text((panel * 550 + 22, 35), label, fill='black')
        draw.text((panel * 550 + 22, 60), 'UP ^   orange = fixed loop handle', fill='black')
    draw.text((22, 655), 'Placement geometry only. Approved model unchanged. Not an in-game lighting preview.', fill='black')
    canvas.save(OUTPUT / 'handle-up-geometry.png')
    print(json.dumps({k: v for k, v in report.items() if k != 'handle_vertex_ids'}, indent=2))


if __name__ == '__main__':
    main()
