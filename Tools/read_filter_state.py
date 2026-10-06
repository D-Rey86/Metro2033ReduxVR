"""Read-only live filter-state verification for the supported Metro executable.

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
        def read(rva, size):
            buf = C.create_string_buffer(size)
            count = C.c_size_t()
            if not kernel.ReadProcessMemory(handle, base+rva, buf, size, C.byref(count)) or count.value != size:
                raise C.WinError(C.get_last_error())
            return buf.raw
        if a.player:
            def q(address): return struct.unpack('<Q',read(address-base,8))[0]
            def u(address): return struct.unpack('<I',read(address-base,4))[0]
            root=q(base+0xd01ea8);holder=q(root+0x38);reference=q(holder+0xa0);player=q(reference)-0xa0
            equipment=q(player+0xb70);vt=q(equipment);item=q(equipment+0x78);maskItem=q(equipment+0x58)
            def f(address):return struct.unpack('<f',read(address-base,4))[0]
            report=dict(base=hex(base),player=hex(player),equipment=hex(equipment),getter=hex(q(vt+0xc8)-base),cacheValid=u(equipment+0xe8),reserveItem=hex(item),reserve=f(item+0x250),active=f(maskItem+0x1c),capacity=f(maskItem+0x24),reserveMethods={hex(o):hex(q(q(item)+o)-base) for o in (0x48,0x200,0x470)},totalPlayerMethod=hex(q(q(player)+0x1108)-base))
            cs=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64)
            report['methodsAsm']={k:'\n'.join(f'{i.address-base:x} {i.mnemonic} {i.op_str}' for i in cs.disasm(read(int(v,16),96),base+int(v,16))) for k,v in report['reserveMethods'].items()}
            a.output.mkdir(parents=True,exist_ok=True);(a.output/'filter-state.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2));return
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
        raise ValueError('Specify --player or a bounded --range')
    finally:
        kernel.CloseHandle(handle)


if __name__ == '__main__':
    main()
