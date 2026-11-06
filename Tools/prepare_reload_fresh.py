"""Prepare private native Kalash poses from an owned visual-count capture.

The input records are coherent CPU skin/world snapshots read on the actual
native gun draw, after calling its follower/visibility methods on HUD return.
No animation curves, cartridge spacing or transforms are approximated here.
Generated game-derived data stays local and must not be redistributed.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
import numpy as np

MODEL_SHA = 'dbaefd7e6389920d8d4ef7e9f45cf6e8c781971ede26f8e58f2558de53a4bed8'
EXE_SHA = '183ef65212e351c55a2832c3f3c8b04616b153697913d33b1e27683163f14e15'


def affine(values):
    result = np.eye(4)
    result[:3] = np.asarray(values).reshape(3, 4)
    return result


def prepare(capture, model, executable, output):
    assert hashlib.sha256(model.read_bytes()).hexdigest() == MODEL_SHA
    assert hashlib.sha256(executable.read_bytes()).hexdigest() == EXE_SHA
    messages = [json.loads(line) for line in capture.read_text().splitlines()]
    assert not any(m.get('type') == 'error' or m.get('payload', {}).get('failure') for m in messages)
    rows = [m['payload'] for m in messages if 'nativeMagazinePose' in m.get('payload', {})]
    assert len(rows) == 31 and [p['nativeMagazinePose'] for p in rows] == list(range(31))
    restored = [m['payload'] for m in messages if m.get('payload', {}).get('restored')]
    assert len(restored) == 1 and restored[0]['sameAmmo'] and restored[0]['captured'] == 31
    baseline = rows[0]['ammo']
    assert restored[0]['ammo'] == baseline and all(r['ammo'] == baseline for r in rows)
    poses = np.zeros((31, 47, 3, 4), dtype='<f4')
    for count, row in enumerate(rows):
        gun, magazine = row['models']
        assert gun['name'] == 'dynamic\\hud\\weapon\\ak\\ak' and gun['bones'] == 52
        assert magazine['name'] == 'dynamic\\hud\\weapon\\att\\att_magazin_1' and magazine['bones'] == 1
        gun_world = np.asarray(gun['world']).reshape(4, 4).T
        mag_world = np.asarray(magazine['world']).reshape(4, 4).T
        # The same exact attachment chart used by the qualified runtime path.
        gun_from_mag = np.linalg.solve(gun_world, mag_world)
        mag_from_gun = np.linalg.inv(gun_from_mag)
        visible = [b for b in range(2, 47) if gun['visibility'][b//32] & (1 << (b % 32))]
        assert visible == list(range(32-count, 32)), (count, visible)
        assert row['elapsed'] >= 350
        for bone in visible + [47, 48]:
            transformed = mag_from_gun @ affine(gun['skin'][bone])
            assert np.isfinite(transformed).all()
            poses[count, bone-2] = transformed[:3]
    payload = poses.tobytes()
    fingerprint = 14695981039346656037
    for value in payload:
        fingerprint = ((fingerprint ^ value) * 1099511628211) & 0xffffffffffffffff
    header = b'MRFRESH1' + struct.pack('<Q', fingerprint) + MODEL_SHA.encode() + EXE_SHA.encode()
    assert len(payload) == 69936 and len(header) == 144
    output.mkdir(exist_ok=False, parents=True)
    (output/'fresh-poses.bin').write_bytes(header + payload)
    report = dict(captureSha256=hashlib.sha256(capture.read_bytes()).hexdigest(),
                  modelSha256=MODEL_SHA, exeSha256=EXE_SHA, counts=31, bones=47,
                  baselineAmmo=baseline, nativeAmmoUnchanged=True,
                  sha256=hashlib.sha256(header+payload).hexdigest(), fnv1a64=hex(fingerprint),
                  policy='Exact native per-count poses in the qualified attachment chart; no curve reconstruction')
    (output/'fresh-poses-manifest.json').write_text(json.dumps(report, indent=2))
    return report


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture', type=Path, required=True)
    p.add_argument('--model', type=Path, required=True)
    p.add_argument('--executable', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    print(json.dumps(prepare(a.capture, a.model, a.executable, a.output), indent=2))
