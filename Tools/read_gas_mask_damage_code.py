"""Read-only live-code lookup for Metro's gasmask_health_sets setting.

No injection, writes, hooks, state changes or continuous scanning. Requires a
running game PID; uses its unpacked code and the executable's unwind metadata.
"""
import argparse
import ctypes as C
from ctypes import wintypes as W
from pathlib import Path
import struct
import json
import capstone
import pefile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pid', type=int)
    parser.add_argument('exe', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--range', action='append', default=[], help='Bounded code RVA:size, hex')
    parser.add_argument('--player', action='store_true', help='Read verified player reference chain and resolver')
    a = parser.parse_args()
    kernel = C.WinDLL('kernel32', use_last_error=True)
    psapi = C.WinDLL('psapi', use_last_error=True)
    kernel.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
    kernel.OpenProcess.restype = W.HANDLE
    kernel.CloseHandle.argtypes = [W.HANDLE]
    kernel.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.POINTER(C.c_size_t)]
    psapi.EnumProcessModulesEx.argtypes = [W.HANDLE, C.POINTER(C.c_void_p), W.DWORD, C.POINTER(W.DWORD), W.DWORD]
    handle = kernel.OpenProcess(0x410, False, a.pid)  # QUERY_INFORMATION | VM_READ
    if not handle:
        raise C.WinError(C.get_last_error())
    try:
        modules = (C.c_void_p * 1024)()
        needed = W.DWORD()
        if not psapi.EnumProcessModulesEx(handle, modules, C.sizeof(modules), C.byref(needed), 3):
            raise C.WinError(C.get_last_error())
        base = modules[0]
        pe = pefile.PE(str(a.exe))
        def read(rva, size):
            buf = C.create_string_buffer(size)
            count = C.c_size_t()
            if not kernel.ReadProcessMemory(handle, base+rva, buf, size, C.byref(count)) or count.value != size:
                raise C.WinError(C.get_last_error())
            return buf.raw
        if a.player:
            def q(address):
                return struct.unpack('<Q', read(address-base, 8))[0]
            root = q(base+0xd01ea8)
            holder = q(root+0x38)
            reference = q(holder+0xa0)
            entity = q(reference)-0xa0
            resolver = q(q(entity)+0x6d8)
            a.output.mkdir(parents=True, exist_ok=True)
            cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
            print('entity', hex(entity), 'resolver', hex(resolver-base))
            print('\n'.join(f'{i.address-base:08x} {i.mnemonic} {i.op_str}'
                            for i in cs.disasm(read(resolver-base, 32), resolver)))
            if read(resolver-base, 4) != bytes.fromhex('488bc1c3'):
                raise RuntimeError('Unverified player resolver')
            equipment = q(entity+0xb70)
            getter = q(q(equipment)+0xc8)
            print('equipment', hex(equipment), 'getter', hex(getter-base))
            asm = '\n'.join(f'{i.address-base:08x} {i.mnemonic} {i.op_str}'
                            for i in cs.disasm(read(getter-base, 512), getter))
            (a.output/'equipment-getter.asm').write_text(asm)
            if getter-base != 0x4f70d0 or struct.unpack('<I', read(equipment-base+0xe8, 4))[0] == 0:
                raise RuntimeError('Equipment cache not verified/ready')
            item = q(equipment+0x58)  # native getter: +0x38 + type 4 * 8
            cast = q(q(item)+0x430)
            print('mask item', hex(item), 'cast', hex(cast-base))
            print('\n'.join(f'{i.address-base:08x} {i.mnemonic} {i.op_str}'
                            for i in cs.disasm(read(cast-base, 32), cast)))
            if cast-base != 0x1d6440 or read(cast-base, 7) != bytes.fromhex('4881e930040000'):
                raise RuntimeError('Mask cast not verified')
            mask = item-0x430
            health = struct.unpack('<f', read(mask-base+0x308, 4))[0]
            descriptor = q(mask+0x1b8)-0xa8
            count = struct.unpack('<H', read(descriptor-base+0x412, 2))[0]
            if not 1 <= count <= 32:
                raise RuntimeError('Unexpected health-set count')
            entries = q(descriptor+0x408)
            data = read(entries-base, count*0x48)
            (a.output/'health-sets.bin').write_bytes(data)
            report = dict(health=health, count=count,
                          thresholds=[struct.unpack_from('<f', data, i*0x48)[0] for i in range(count)])
            report['appearance_names'] = []
            for i in range(count):
                names = []
                for offset in (8, 16, 24):
                    pointer = struct.unpack_from('<Q', data, i*0x48+offset)[0]
                    if pointer:
                        raw_name = read(pointer-base, 128)
                        (a.output/f'health-name-{i}-{offset}.bin').write_bytes(raw_name)
                        if offset == 24:
                            names.append(raw_name[0x14:].split(b'\0')[0].decode('utf-8', errors='replace'))
                        else:
                            name_pointer = struct.unpack_from('<Q', raw_name, 0x18)[0]
                            name_bytes = read(name_pointer-base, 96)
                            (a.output/f'material-name-{i}-{offset}.bin').write_bytes(name_bytes)
                            names.append(repr(name_bytes))
                    else:
                        names.append('')
                report['appearance_names'].append(names)
            (a.output/'mask-state.json').write_text(json.dumps(report, indent=2))
            print(json.dumps(report))
            return
        if a.range:
            a.output.mkdir(parents=True, exist_ok=True)
            cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
            for region in a.range:
                start, size = [int(v, 16) for v in region.split(':')]
                if not 0 < size <= 65536:
                    raise ValueError('Code range must be bounded to 64 KiB')
                code = read(start, size)
                asm = '\n'.join(f'{i.address-base:08x} {i.mnemonic} {i.op_str}'
                                for i in cs.disasm(code, base+start))
                (a.output/f'code-{start:x}.asm').write_text(asm)
            return
        raw = a.exe.read_bytes()
        offset = raw.index(b'gasmask_health_sets\0')
        target = pe.get_rva_from_offset(offset)
        if read(target, len(b'gasmask_health_sets\0')) != b'gasmask_health_sets\0':
            raise RuntimeError('Module/string mismatch; refusing analysis')
        section = next(s for s in pe.sections if s.Name.startswith(b'.text'))
        text = read(section.VirtualAddress, section.Misc_VirtualSize)
        hits = [section.VirtualAddress+i-3 for i in range(len(text)-4)
                if section.VirtualAddress+i+4+struct.unpack_from('<i', text, i)[0] == target]
        a.output.mkdir(parents=True, exist_ok=True)
        (a.output/'mask-class-33b000.bin').write_bytes(read(0x33b000, 0xb000))
        (a.output/'module-base.txt').write_text(hex(base))
        cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
        for hit in hits:
            entry = next((e.struct for e in pe.DIRECTORY_ENTRY_EXCEPTION
                          if e.struct.BeginAddress <= hit < e.struct.EndAddress), None)
            if entry is None or entry.EndAddress-entry.BeginAddress > 65536:
                raise RuntimeError('Unbounded function; inspect reference manually')
            start, end = entry.BeginAddress, entry.EndAddress
            code = read(start, end-start)
            (a.output/f'health-sets-{start:x}.bin').write_bytes(code)
            asm = '\n'.join(f'{i.address-base:08x} {i.mnemonic} {i.op_str}'
                            for i in cs.disasm(code, base+start))
            (a.output/f'health-sets-{start:x}.asm').write_text(asm)
        print('Read-only health setting references:', ', '.join(hex(x) for x in hits) or 'none')
    finally:
        kernel.CloseHandle(handle)


if __name__ == '__main__':
    main()
