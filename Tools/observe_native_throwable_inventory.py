"""Read-only inventory and count-method census for the supported Metro build.

No game launch, calls, input, injection or writes. Native item types and getter
code are evidence for the next inspection, not interpreted stock values.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from observe_native_hand_contract import Reader, modules, snapshot, EXE_SHA, PHYSICS_SHA


def observe(pid):
    loaded = modules(pid)
    for name, expected in [('metro.exe', EXE_SHA), ('physx3_x64.dll', PHYSICS_SHA)]:
        if name not in loaded:
            raise ValueError('Metro and its native physics module must already be loaded')
        if hashlib.sha256(Path(loaded[name]['path']).read_bytes()).hexdigest().upper() != expected:
            raise ValueError('Unsupported native module')
    module = loaded['metro.exe']
    base = module['base']
    reader = Reader(pid)
    try:
        pe = pefile.PE(data=reader.read(base, 4096), fast_load=True)
        if pe.FILE_HEADER.Machine != 0x8664 or pe.OPTIONAL_HEADER.SizeOfImage != module['size']:
            raise ValueError('Unexpected module layout')
        text = next(s for s in pe.sections if s.Name.rstrip(b'\0') == b'.text')
        code_low, code_high = base + text.VirtualAddress, base + text.VirtualAddress + text.Misc_VirtualSize
        scene = snapshot(reader, base, loaded['physx3_x64.dll'])
        if not scene['coherent']:
            raise ValueError('Player/controller snapshot is not coherent')
        player = int(scene['player'], 16)
        equipment = reader.pointer(player + 0xb70)
        vt = reader.pointer(equipment)
        if reader.pointer(vt + 0xb8) != base + 0x4f8840 or reader.pointer(vt + 0xc8) != base + 0x4f70d0:
            raise ValueError('Equipment inventory/count contract mismatch')
        raw = reader.read(equipment, 0x100)
        if struct.unpack_from('<I', raw, 0xe8)[0] != 1:
            raise ValueError('Equipment cache not populated')
        vector, count = struct.unpack_from('<Q', raw, 0xf0)[0], struct.unpack_from('<H', raw, 0xfa)[0]
        if not 0 < count <= 512 or not vector:
            raise ValueError('Inventory vector outside bounded census')
        items = struct.unpack('<' + 'Q' * count, reader.read(vector, count * 8))
        records = []
        for item in items:
            item_vt = reader.pointer(item)
            kind = reader.read(item + 0xaa, 1)[0]
            getter = reader.pointer(item_vt + 0x200)
            enabled = reader.pointer(item_vt + 0x48)
            if not code_low <= getter < code_high - 64 or not code_low <= enabled < code_high - 64:
                raise ValueError('Inventory method outside executable code')
            records.append(dict(item=hex(item), native_type=kind, vtable_rva=hex(item_vt-base),
                                count_getter_rva=hex(getter-base), count_getter_bytes=reader.read(getter, 64).hex(),
                                enabled_getter_rva=hex(enabled-base), enabled_getter_bytes=reader.read(enabled, 64).hex()))
        if equipment != reader.pointer(player + 0xb70) or raw[0xf0:0xfc] != reader.read(equipment + 0xf0, 12):
            raise ValueError('Inventory changed during census')
        cache = {kind: hex(struct.unpack_from('<Q', raw, 0x38+kind*8)[0]) for kind in (3, 9, 13, 14)}
        return dict(pid=pid, read_only=True, native_file_sha256=EXE_SHA, base=hex(base), player=hex(player),
                    equipment=hex(equipment), inventory=records, candidate_cache=cache,
                    scope='Native inventory objects/count-method identities only; no counts inferred or methods called')
    finally:
        reader.close()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pid', type=int, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if args.output.exists():
        raise ValueError('Preserve existing evidence')
    result = observe(args.pid)
    args.output.write_text(json.dumps(result, indent=2) + '\n')
    print('Observed', len(result['inventory']), 'native item interfaces; stock meanings still require tracing')
