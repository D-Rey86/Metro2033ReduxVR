"""Read-only provenance audit of native charger inputs in a saved frame.

Bindings are not proof that unrelated shaders sample a resource. This reports
binding provenance and recorded bytes only; it never promotes a single-frame
observation to a cross-level or hidden-charger lifetime guarantee.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

from audit_native_charger_capture import audit as charger_passes


def constants(folder, draw, slot):
    files = list(folder.glob(f'{draw:06}-ps-cb{slot}[=-]*.txt'))
    if len(files) != 1:
        raise ValueError(f'Expected one PS b{slot} dump at draw {draw}, got {len(files)}')
    text = files[0].read_text()
    fields = re.findall(r'cb\d+\[(\d+)\]\.([xyzw]):\s*(\S+)', text)
    values = {(int(row), component): float(value) for row, component, value in fields}
    return {'file': files[0].name,
            'sha256': hashlib.sha256(text.encode()).hexdigest(),
            'rows': [[values[(row, c)] for c in 'xyzw']
                     for row in range(len(fields) // 4)]}


def trace(text):
    """Track explicit SRV assignments and last completed writes, not sticky hashes."""
    textures, writes, shaders, draws = {}, {}, {}, {}
    target_change = None
    binding = None
    for line in text.splitlines():
        event = re.match(r'^(\d+) (.*)', line)
        if not event:
            if binding:
                view = re.match(r'\s+(\d+): view=(0x[\da-fA-F]+) resource=(0x[\da-fA-F]+)', line)
                if view and int(view[2], 16) and int(view[3], 16):
                    # The frame logger prints ABSOLUTE resource slots.
                    textures[int(view[1])] = {'view': view[2], 'resource': view[3], 'bound_at': draw}
            continue
        draw, call = int(event[1]), event[2]
        binding = None
        shader = re.match(r'(VS|PS)SetShader\(', call)
        if shader:
            digest = re.search(r'hash=([\da-f]+)', call)
            shaders[shader[1]] = digest[1] if digest else None
        if call.startswith('PSSetShaderResources('):
            binding = True
            start, count = map(int, re.search(r'StartSlot:(\d+), NumViews:(\d+)', call).groups())
            for slot in range(start, start + count):
                textures.pop(slot, None)
        if call.startswith('OMSetRenderTargets('):
            target_change = draw
        if call.startswith(('Unmap(', 'UpdateSubresource(')):
            resource = re.search(r'(?:pResource|pDstResource):(0x[\da-fA-F]+)', call)
            if resource:
                writes[resource[1]] = draw
        if re.match(r'Draw(?:Indexed|Instanced|IndexedInstanced)?\(', call):
            draws[draw] = {'call': call, 'shaders': dict(shaders), 'textures': dict(textures),
                           'last_writes': dict(writes), 'target_changed_at': target_change}
    return draws


def audit(folder):
    passes = charger_passes(folder)
    text = (folder / 'log.txt').read_text(errors='replace')
    draws = trace(text)
    detail = next(p for p in passes if p['pass'] == 'detail-84')
    draw = detail['draw']
    cb = constants(folder, draw, 12)
    phase_start = draws[draw]['target_changed_at']
    phase_cb = constants(folder, phase_start, 12)
    # Resolve resource identity from the log's PS constant-buffer bindings,
    # not a filename hash (which is metadata identity, not the latest bytes).
    bound = {}
    binding = False
    for line in text.splitlines():
        event = re.match(r'^(\d+) (.*)', line)
        if event:
            if int(event[1]) > draw:
                break
            binding = event[2].startswith('PSSetConstantBuffers(')
        elif binding:
            entry = re.match(r'\s+(\d+): resource=(0x[\da-fA-F]+)', line)
            if entry:
                bound[int(entry[1])] = entry[2]
    binding_basis = 'explicit PS constant-buffer binding'
    if 12 not in bound:
        # This capture begins after constant-buffer setup. A unique metadata
        # hash match is a candidate provenance link, NOT binding proof.
        digest = re.search(r'-cb12=([\da-f]+)-', cb['file'])
        candidates = set(re.findall(
            r'Unmap\(pResource:(0x[\da-fA-F]+),[^\n]+hash=' + digest[1] + r'\b', text)) if digest else set()
        if len(candidates) != 1:
            raise ValueError('Cannot resolve a unique candidate b12 write source')
        bound[12] = candidates.pop()
        binding_basis = 'unique metadata-hash match only; initial CB bind missing'
    body = next(p for p in passes if p['pass'] == 'body')
    cube = draws[body['draw']]['textures'][3]['resource']
    cube_passes = []
    for p in passes:
        slot = 3 if p['pass'] == 'body' else 1
        if p['pass'] in ('detail-84', 'detail-180-c'):
            continue
        resource = draws[p['draw']]['textures'][slot]['resource']
        cube_passes.append({'pass': p['pass'], 'draw': p['draw'], 'slot': slot,
                            'same_as_body_cube': resource == cube})
    other_cube_draws = [
        {'draw': n, 'shaders': d['shaders'],
         'slots': [slot for slot, v in d['textures'].items() if v['resource'] == cube],
         'bindings': {slot: v['bound_at'] for slot, v in d['textures'].items() if v['resource'] == cube}}
        for n, d in draws.items() if n not in {p['draw'] for p in passes}
        and any(v['resource'] == cube for v in d['textures'].values())]
    phase_draws = [n for n in draws if phase_start <= n <= draw]
    light_changes = []
    ambient_runs = []
    for n in phase_draws:
        dump = constants(folder, n, 12)
        if dump['sha256'] != phase_cb['sha256']:
            light_changes.append(n)
        ambient = constants(folder, n, 3)['rows'][4]
        if not ambient_runs or ambient_runs[-1]['ambient'] != ambient:
            ambient_runs.append({'first_draw': n, 'last_draw': n, 'ambient': ambient,
                                 'first_shaders': draws[n]['shaders'], 'first_call': draws[n]['call']})
        else:
            ambient_runs[-1]['last_draw'] = n
    return {
        'scope': 'One captured frame with native charger visible; no hidden-state guarantee',
        'detail_draw': draw, 'transparent_target_bound_at': phase_start,
        'light_buffer': bound[12],
        'light_buffer_identity_evidence': binding_basis,
        'light_last_completed_write_at': draws[draw]['last_writes'].get(bound[12]),
        'light_rows_used_by_shader': cb['rows'][:2],
        'light_matches_phase_start_bytes': cb['sha256'] == phase_cb['sha256'],
        'phase_draws_with_light_dumps_checked': len(phase_draws),
        'phase_draws_with_different_light_bytes': light_changes,
        'ambient_rgba': constants(folder, draw, 3)['rows'][4],
        'ambient_runs_from_phase_start_to_glow': ambient_runs,
        'screen_and_depth_rows': constants(folder, draw, 2)['rows'][:2],
        'cube_resource': cube, 'reflection_pass_bindings': cube_passes,
        'other_cube_bound_draw_count_not_proven_sampled': len(other_cube_draws),
        'first_other_cube_bound_draws_not_proven_sampled': other_cube_draws[:5],
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('capture', type=Path)
    args = parser.parse_args()
    print(json.dumps(audit(args.capture), indent=2))
