"""Prepare private bone influence bounds from audited native HUD model files.

The output contains game-derived geometry metadata and stays outside Git.
No game launch, archive writes, render readbacks, or runtime code execution.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from audit_native_gas_mask_asset import audit, chunks

UNIT = 3 / 8192  # Verified native HUD position decode, also used by the knife.
MAX_BONES = 128


def influence_bounds(report, streams):
    bounds = {}
    for part in report['parts']:
        raw = streams[part['key']]['vertices.bin']
        ids = part['bone_ids']
        for offset in range(0, len(raw), 32):
            record = raw[offset:offset+32]
            point = [v * UNIT for v in struct.unpack_from('<3h', record)]
            if sum(record[24:28]) != 255:
                raise ValueError('Non-convex skin weights')
            for local, weight in zip(record[20:24], record[24:28]):
                if not weight:
                    continue
                if local % 3 or local // 3 >= len(ids) or ids[local // 3] >= MAX_BONES:
                    raise ValueError('Unsupported compact/global bone mapping')
                global_id = ids[local // 3]
                if global_id not in bounds:
                    bounds[global_id] = [point[:], point[:]]
                else:
                    low, high = bounds[global_id]
                    for axis in range(3):
                        low[axis] = min(low[axis], point[axis])
                        high[axis] = max(high[axis], point[axis])
    if not bounds:
        raise ValueError('No weighted collision geometry')
    return bounds


def fingerprint(data):
    result = 14695981039346656037
    for byte in data:
        result = ((result ^ byte) * 1099511628211) & ((1 << 64)-1)
    return result


def geometry_sources(path, root):
    """Follow the model's explicit LOD references, never a guessed filename."""
    top = chunks(path.read_bytes())
    if 15 in top:
        for lod, payload in chunks(top[15]).items():
            if payload:  # Some shipped knife lower LODs are explicitly empty.
                yield path, lod
        return
    if top[1][1] == 4:
        yield path, 0
        return
    links = top.get(16, b'')
    if len(links) < 4:
        raise ValueError('Model has no measured LOD layout')
    count, = struct.unpack_from('<I', links)
    names = links[4:].split(b'\0')
    if count > 3 or names[-1] or len(names) != count + 1:
        raise ValueError('Invalid external LOD list')
    for name in (part for entry in names[:-1] for part in entry.split(b',')):
        if not name:
            continue
        prefix = 'dynamic/hud/weapon/'
        normalized = name.decode('ascii').replace('\\', '/').lower()
        if not normalized.startswith(prefix):
            raise ValueError('External mesh outside weapon package')
        mesh = (root / (normalized[len(prefix):] + '.mesh')).resolve()
        if not mesh.is_relative_to(root.resolve()):
            raise ValueError('External mesh path escapes package')
        yield mesh, 0


def model_bounds(path, root):
    bounds, sources, parts, patterns, edges = {}, [], 0, set(), set()
    for source, lod in geometry_sources(path, root):
        report, streams = audit(source, lod)
        current = influence_bounds(report, streams)
        sources.append({'file': source.relative_to(root).as_posix(),
                        'lod': lod, 'sha256': report['sha256']})
        parts += len(report['parts'])
        for part in report['parts']:
            vb = streams[part['key']]['vertices.bin']
            # Native opaque viewmodel draws use the faces stream. The separate
            # shadow stream can bridge hidden ammo islands to visible ones and
            # is not submitted as visible first-person weapon triangles.
            ib = streams[part['key']]['indices-u16.bin']
            indices = struct.unpack('<' + 'H' * (len(ib)//2), ib)
            masks = []
            for offset in range(0, len(vb), 32):
                record = vb[offset:offset+32]
                merged = {}
                for local, weight in zip(record[20:24], record[24:28]):
                    if weight:
                        bone = part['bone_ids'][local//3]
                        merged[bone] = merged.get(bone, 0) + weight
                pattern = tuple(sorted(merged.items()))
                patterns.add(pattern)
                masks.append(sum(1 << bone for bone in merged))
            for at in range(0, len(indices), 3):
                triangle = indices[at:at+3]
                for a, b in zip(triangle, triangle[1:]+triangle[:1]):
                    if masks[a] != masks[b]:
                        edges.add(tuple(sorted((masks[a], masks[b]))))
        for bone, (low, high) in current.items():
            if bone not in bounds:
                bounds[bone] = [low[:], high[:]]
            else:
                for axis in range(3):
                    bounds[bone][0][axis] = min(bounds[bone][0][axis], low[axis])
                    bounds[bone][1][axis] = max(bounds[bone][1][axis], high[axis])
    if not bounds:
        raise ValueError('No linked collision geometry')
    if len(patterns) > 512 or len(edges) > 256:
        raise ValueError('Visibility pattern/edge bound exceeded')
    return {'sha256': hashlib.sha256(path.read_bytes()).hexdigest(),
            'parts': parts, 'sources': sources, 'weight_patterns': sorted(patterns), 'visibility_edges': sorted(edges)}, bounds


def hand_entries(root):
    """The four exact native families already admitted by HandArmFamily.h."""
    families = [
        ('normal', 'hand/basic_suit.mesh', 12132, 0x2C4CE141EDE7FAC7, (51, 105)),
        ('armory', 'hand/stealth_suit.mesh', 21762, 0xC6FF578B96246D37, (51, 111)),
        ('late', 'hand/ranger_suit.mesh', 17784, 0x17EBD84F84E8390F, (57, 126)),
        ('opening', '34_hand_heavy/hud_hand_heavy.mesh', 21252, 0x25D0965A8E14E2FA, (54, 117)),
    ]
    for family, relative, count, expected, palms in families:
        path = root / relative
        report, streams = audit(path)
        matches = [part for part in report['parts'] if part['index_count'] == count]
        if len(matches) != 1:
            raise ValueError('Ambiguous native hand family')
        part = matches[0]
        vb, ib = (streams[part['key']][name] for name in ('vertices.bin', 'indices-u16.bin'))
        if fingerprint(ib + vb) != expected:
            raise ValueError('Hand mesh differs from admitted native geometry')
        if tuple(part['bone_ids'][row//3] for row in palms) != (19, 43):
            raise ValueError('Hand family palm correspondence differs')
        for side in range(2):
            # Preserve the accepted wrist-clipped hand contact boundary. Arms
            # continue to use IK; these envelopes cover palm and all digits.
            records = [vb[at:at+32] for at in range(0, len(vb), 32)
                       if struct.unpack_from('<h', vb, at)[0]*UNIT*(1 if side else -1) >= .77399553541]
            if not records:
                raise ValueError('No wrist-clipped hand vertices')
            compact = dict(part)
            compact['bone_ids'] = list(range(len(part['bone_ids'])))
            bounds = influence_bounds({'parts': [compact]}, {part['key']: {'vertices.bin': b''.join(records)}})
            metadata = {'sha256': report['sha256'], 'parts': 1,
                        'sources': [{'file': relative, 'sha256': report['sha256'],
                                     'part': part['key'], 'geometry': f'{expected:016x}',
                                     'wrist_clipped_vertices': len(records)}],
                        # Articulated CPU palettes do not hide selected fingers.
                        # Zero patterns explicitly requires complete visibility;
                        # no unused per-vertex weight patterns enter the frame path.
                        'weight_patterns': [], 'visibility_edges': []}
            yield f'collision/hand/{family}/{side}'.encode(), metadata, bounds


def prepare(root, output, selected=None, hands=None):
    root = root.resolve()
    if output.exists():
        raise ValueError('Preserve prior geometry package')
    paths = sorted(root.rglob('*.model')) if selected is None else [root / p for p in selected]
    entries, excluded = [], []
    for path in paths:
        try:
            report, bounds = model_bounds(path, root)
        except (ValueError, KeyError, AssertionError) as exc:
            excluded.append({'file': str(path), 'reason': str(exc)})
            continue
        relative = path.relative_to(root).with_suffix('').as_posix().lower()
        name = ('dynamic/hud/weapon/' + relative).encode('ascii')
        if len(name) >= 160 or len(entries) >= 256:
            raise ValueError('Catalogue name/count bound exceeded')
        entries.append((name, report, bounds))
    if hands is not None:
        entries.extend(hand_entries(hands.resolve()))
    if len(entries) > 256:
        raise ValueError('Catalogue count bound exceeded')
    if not entries:
        raise ValueError('No supported assets; do not install an empty catalogue')
    data = bytearray(b'MWCOLL3\0' + struct.pack('<II', 3, len(entries)))
    receipt = []
    for name, report, bounds in entries:
        data.extend(name.ljust(160, b'\0'))
        data.extend(bytes.fromhex(report['sha256']))
        data.extend(struct.pack('<I', len(bounds)))
        for bone, (low, high) in sorted(bounds.items()):
            data.extend(struct.pack('<I6f', bone, *low, *high))
        data.extend(struct.pack('<I', len(report['weight_patterns'])))
        for pattern in report['weight_patterns']:
            pairs = list(pattern) + [(0, 0)]*(4-len(pattern))
            data.extend(bytes([b for b, w in pairs] + [w for b, w in pairs]))
        data.extend(struct.pack('<I', len(report['visibility_edges'])))
        for edge in report['visibility_edges']:
            for mask in edge:
                data.extend(mask.to_bytes(16, 'little'))
        receipt.append({'name': name.decode(), 'source_sha256': report['sha256'],
                        'bones': len(bounds), 'parts': report['parts'],
                        'geometry_sources': report['sources']})
    data.extend(struct.pack('<Q', fingerprint(data)))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open('xb') as file:
        file.write(data)
    manifest = {'schema': 1, 'assets': receipt, 'excluded': excluded,
                'output_sha256': hashlib.sha256(data).hexdigest(), 'bytes': len(data),
                'limitation': 'Measured bounds only; native identity, current pose and attachment coverage require runtime admission.'}
    output.with_suffix('.json').write_text(json.dumps(manifest, indent=2) + '\n')
    return manifest


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--hands', type=Path, required=True, help='Audited native HUD package root for all four hand outfits (required by the runtime)')
    args = parser.parse_args()
    result = prepare(args.root, args.output, hands=args.hands)
    print(f"Prepared {len(result['assets'])} assets, {result['bytes']} bytes; {len(result['excluded'])} explicitly excluded")
