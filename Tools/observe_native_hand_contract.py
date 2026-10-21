"""Read-only, bounded Metro equipment/player-controller scene snapshot.

No debugger attachment, injection, remote calls, writes, input, or game launch.
Exact executable/PhysX identity and native producer/consumer bytes are required.
Pointer relationships are evidence; this tool does not prove query/thread ABI.
"""
import argparse
import ctypes as c
from ctypes import wintypes as w
import hashlib
import json
from pathlib import Path
import struct
import time

EXE_SHA = '183EF65212E351C55A2832C3F3C8B04616B153697913D33B1E27683163F14E15'
PHYSICS_SHA = '90A48DE63839F3B0CAC79CBE9D2C3873D374E194C50AFF0F45DE6EF665A6D327'


class Reader:
    def __init__(self, pid):
        if c.sizeof(c.c_void_p) != 8:
            raise RuntimeError('64-bit Python required')
        self.api = c.WinDLL('kernel32', use_last_error=True)
        self.api.OpenProcess.argtypes = [w.DWORD, w.BOOL, w.DWORD]
        self.api.OpenProcess.restype = w.HANDLE
        self.api.ReadProcessMemory.argtypes = [w.HANDLE, c.c_void_p, c.c_void_p, c.c_size_t, c.POINTER(c.c_size_t)]
        self.api.CloseHandle.argtypes = [w.HANDLE]
        self.handle = self.api.OpenProcess(0x1010, False, pid)
        if not self.handle:
            raise OSError(c.get_last_error(), 'Read-only OpenProcess failed')

    def close(self):
        self.api.CloseHandle(self.handle)

    def read(self, address, size):
        if not 0 < size <= 4096 or not 0 < address < 0x0000800000000000:
            raise ValueError('Read outside bounded user address/size')
        data = c.create_string_buffer(size)
        done = c.c_size_t()
        if not self.api.ReadProcessMemory(self.handle, address, data, size, c.byref(done)) or done.value != size:
            raise OSError(c.get_last_error(), 'Incomplete read')
        return data.raw

    def pointer(self, address):
        return struct.unpack('<Q', self.read(address, 8))[0]

    def require(self, address, expected):
        if self.read(address, len(expected)) != expected:
            raise RuntimeError(f'Native signature mismatch at {address:#x}')


def modules(pid):
    class Module(c.Structure):
        _fields_ = [('size', w.DWORD), ('id', w.DWORD), ('pid', w.DWORD),
                    ('globalUsage', w.DWORD), ('usage', w.DWORD), ('base', c.c_void_p),
                    ('bytes', w.DWORD), ('handle', w.HMODULE), ('name', w.WCHAR * 256), ('path', w.WCHAR * 260)]
    api = c.WinDLL('kernel32', use_last_error=True)
    api.CreateToolhelp32Snapshot.argtypes = [w.DWORD, w.DWORD]
    api.CreateToolhelp32Snapshot.restype = w.HANDLE
    api.Module32FirstW.argtypes = api.Module32NextW.argtypes = [w.HANDLE, c.POINTER(Module)]
    api.Module32FirstW.restype = api.Module32NextW.restype = w.BOOL
    api.CloseHandle.argtypes = [w.HANDLE]
    snapshot = api.CreateToolhelp32Snapshot(0x18, pid)
    if snapshot in (None, c.c_void_p(-1).value):
        raise OSError(c.get_last_error(), 'Module snapshot failed')
    entry = Module(); entry.size = c.sizeof(entry)
    result = {}
    try:
        ok = api.Module32FirstW(snapshot, c.byref(entry))
        while ok:
            key = entry.name.lower()
            if key in ('metro.exe', 'physx3_x64.dll'):
                if key in result:
                    raise RuntimeError('Duplicate supported module')
                result[key] = dict(base=entry.base, size=entry.bytes, path=entry.path)
            ok = api.Module32NextW(snapshot, c.byref(entry))
    finally:
        api.CloseHandle(snapshot)
    return result


def snapshot(reader, base, physics):
    # Root/restriction producer already used by the accepted player observers.
    # Controller move selects player+4F8 -> wrapper+8. Capsule body constructor
    # stores its supplied scene at +F8; body creation consumes that field.
    for rva, signature in ((0x1fcaa0, '48895c2420554883ec40'),
                           (0x1f337a, '488b9ff8040000'),
                           (0x89d408, '4c8981f8000000'),
                           (0x89d7d9, '488b93f8000000')):
        reader.require(base + rva, bytes.fromhex(signature))
    root = reader.pointer(base + 0xd01ea8)
    holder = reader.pointer(root + 0x38)
    reference = reader.pointer(holder + 0xa0)
    player = reader.pointer(reference) - 0xa0
    wrapper = reader.pointer(player + 0x4f8)
    controller = reader.pointer(wrapper + 8)
    capsule = reader.pointer(controller + 0xc8)
    scene = reader.pointer(capsule + 0xf8)
    scene_table = reader.pointer(scene)
    if not physics['base'] <= scene_table < physics['base'] + physics['size']:
        raise RuntimeError('Controller scene vtable outside supported PhysX module')

    getter = reader.pointer(base + 0x9cac28)
    if not physics['base'] <= getter < physics['base'] + physics['size'] - 8:
        raise RuntimeError('Physics getter outside supported module')
    code = reader.read(getter, 8)
    if code[:3] != bytes.fromhex('488b05') or code[7] != 0xc3:
        raise RuntimeError('Unsupported physics singleton getter')
    singleton = reader.pointer(getter + 7 + struct.unpack_from('<i', code, 3)[0])
    table = reader.pointer(singleton)
    if not physics['base'] <= table < physics['base'] + physics['size'] - 0xc0:
        raise RuntimeError('Physics singleton vtable outside supported module')
    count_getter = reader.pointer(table + 0xb8)
    if not physics['base'] <= count_getter < physics['base'] + physics['size'] - 0x24:
        raise RuntimeError('Physics scene-count getter outside supported module')
    # Actual loaded +B8 consumer reads scene count from this object at +10.
    reader.require(count_getter + 0x21, bytes.fromhex('8b5f10'))
    vector = reader.read(singleton + 8, 16)
    array, count, capacity = struct.unpack('<QII', vector)
    if not 0 < count <= capacity or count > 16:
        raise RuntimeError('Invalid or unsupported scene list')
    pointers = reader.read(array, count * 8)
    scenes = struct.unpack('<' + 'Q' * count, pointers)

    equipment = reader.pointer(player + 0xb70)
    equipment_table = reader.pointer(equipment)
    if reader.pointer(equipment_table + 0xc8) != base + 0x4f70d0:
        raise RuntimeError('Unsupported cached primary-item getter')
    data = reader.read(equipment, 0x900)
    slot = struct.unpack_from('<H', data, 0x6a0)[0]
    ready = struct.unpack_from('<I', data, 0xe8)[0]
    item_record = None
    if ready and 1 <= slot <= 3:
        kind = struct.unpack_from('<H', data, 0x100 + (slot - 1) * 0x1e0)[0]
        item_record = dict(kind=kind)
        if kind < 4:
            type_ = (1, 2, 16, 6)[kind]
            item = struct.unpack_from('<Q', data, 0x38 + type_ * 8)[0]
            if item and reader.read(item + 0xaa, 1)[0] == type_:
                item_record.update(pointer=hex(item), type=type_,
                                   animation=reader.read(item + 0x2d8, 1)[0],
                                   auxiliary=reader.read(item + 0x504, 1)[0])
    coherent = (reader.pointer(reference) - 0xa0 == player
                and reader.pointer(player + 0x4f8) == wrapper
                and reader.pointer(wrapper + 8) == controller
                and reader.pointer(controller + 0xc8) == capsule
                and reader.pointer(capsule + 0xf8) == scene
                and reader.read(singleton + 8, 16) == vector
                and reader.read(array, count * 8) == pointers
                and reader.pointer(player + 0xb70) == equipment
                and reader.read(equipment, 0x900) == data)
    return dict(player=hex(player), controller=hex(controller), capsule=hex(capsule),
                controller_scene=hex(scene), scene_vtable=hex(scene_table),
                physics_scene_count=count, controller_scene_in_list=scene in scenes,
                coherent=coherent, equipment_ready=ready, equipment_slot=slot,
                primary_item=item_record)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pid', required=True, type=int)
    parser.add_argument('--game', type=Path, default=Path('H:/Games/Steam/steamapps/common/Metro 2033 Redux'))
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    if args.output.exists():
        raise ValueError('Output exists; preserve previous observation')
    found = modules(args.pid)
    for name, expected in (('metro.exe', EXE_SHA), ('physx3_x64.dll', PHYSICS_SHA)):
        module = found[name]
        if Path(module['path']).resolve() != (args.game / name).resolve():
            raise RuntimeError('Unexpected supported module path')
        if hashlib.sha256(Path(module['path']).read_bytes()).hexdigest().upper() != expected:
            raise RuntimeError('Unsupported binary hash')
    reader = Reader(args.pid)
    try:
        result = snapshot(reader, found['metro.exe']['base'], found['physx3_x64.dll'])
    finally:
        reader.close()
    result.update(schema=1, pid=args.pid, observed_unix_seconds=time.time(), read_only=True,
                  evidence='Pointer relationships and bounded coherent fields only; no native calls or writes.',
                  limitation='No scene query, equip transaction, locking/thread ABI, hit layout or visual acceptance proof.')
    with args.output.open('x') as output:
        json.dump(result, output, indent=2); output.write('\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
