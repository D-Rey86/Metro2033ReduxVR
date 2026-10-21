"""Read-only, bounded string/xref inventory of a Metro memory-layout PE image.

This locates native IK, skeleton, holster and collision candidates. Names and
references are leads, not proof of a callable ABI or live object ownership.
No process access, game launch, injection, or runtime file modification.
"""
import argparse
import bisect
import hashlib
import json
from pathlib import Path
import re
import struct

import capstone
import pefile


TERMS = ("loc_ik_attach", "ik_chains", "ik_locks_ex", ".skeleton",
         "anim_holster", "cnx_raycast", "PxGeometryQuery", "PxMeshQuery",
         "scr_arm_weapon", "scr_disarm_weapon")


def inspect(image, output, targets=None):
    data = image.read_bytes()
    pe = pefile.PE(data=data, fast_load=True)
    if pe.FILE_HEADER.Machine != 0x8664:
        raise ValueError("Expected Windows x64 PE")
    if len(data) < pe.OPTIONAL_HEADER.SizeOfImage:
        raise ValueError("Expected a complete memory-layout image, indexed by RVA")
    sections = {section.Name.rstrip(b"\0").decode(): section for section in pe.sections}
    text, pdata = sections[".text"], sections[".pdata"]
    for section in (text, pdata):
        if section.VirtualAddress + section.Misc_VirtualSize > len(data):
            raise ValueError("Section outside captured image")
    functions = [struct.unpack_from("<III", data, offset) for offset in range(
        pdata.VirtualAddress, pdata.VirtualAddress + pdata.Misc_VirtualSize - 11, 12)]
    functions = [item for item in functions if item[0] and item[0] < item[1]]
    starts = [item[0] for item in functions]
    if starts != sorted(starts):
        raise ValueError("Unsorted unwind function table")
    if output.exists():
        raise ValueError("Output already exists; preserve previous evidence")

    strings = {}
    for match in re.finditer(rb"[ -~]{5,199}\x00", data):
        value = match.group()[:-1].decode("ascii")
        if any(term in value for term in TERMS):
            strings[match.start()] = value
    if targets:
        for target in targets:
            if not 0 <= target < len(data):
                raise ValueError("Requested RVA outside captured image")
            strings[target] = f"requested RVA {target:#x}; caller ownership/ABI unverified"
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    dis.detail = True
    code = data[text.VirtualAddress:text.VirtualAddress + text.Misc_VirtualSize]
    # Candidate RIP-relative MOV/LEA only. Decode each candidate and verify the
    # operand and containing unwind function before recording a reference.
    pattern = rb"(?:[\x40-\x4f][\x8b\x8d\x89][\x05\x0d\x15\x1d\x25\x2d\x35\x3d]....|\xff[\x15\x25]....)"
    refs = []
    for match in re.finditer(pattern, code, re.S):
        address = text.VirtualAddress + match.start()
        instruction = next(dis.disasm(match.group(), address, count=1), None)
        if instruction is None or instruction.size != len(match.group()):
            continue
        for operand in instruction.operands:
            if operand.type != capstone.x86.X86_OP_MEM or operand.mem.base != capstone.x86.X86_REG_RIP:
                continue
            target = instruction.address + instruction.size + operand.mem.disp
            if target not in strings:
                continue
            index = bisect.bisect_right(starts, instruction.address) - 1
            if index < 0 or not functions[index][0] <= instruction.address < functions[index][1]:
                continue
            refs.append(dict(rva=instruction.address, target=target, string=strings[target],
                             function=functions[index][0], end=functions[index][1],
                             size=instruction.size,
                             instruction=instruction.mnemonic + " " + instruction.op_str))
    # An opcode-looking sequence inside another instruction is not a reference.
    # Confirm candidates against decoding from each unwind-region boundary.
    decoded = {}
    for begin, end in sorted({(item["function"], item["end"]) for item in refs}):
        if not 0 < end - begin <= 65536 or end > len(data):
            raise ValueError("Candidate unwind region exceeds bounded disassembly")
        decoded[begin] = list(dis.disasm(data[begin:end], begin))
    refs = [item for item in refs if any(
        instruction.address == item["rva"] and instruction.size == item["size"]
        for instruction in decoded[item["function"]])]
    output.mkdir(parents=True)
    for begin, end in sorted({(item["function"], item["end"]) for item in refs}):
        if not 0 < end - begin <= 65536 or end > len(data):
            raise ValueError("Candidate function exceeds bounded disassembly")
        asm = "\n".join(f"{item.address:08x} {item.mnemonic:8s} {item.op_str}"
                        for item in decoded[begin])
        (output / f"{begin:08x}.asm").write_text(asm + "\n")
    coverage = [dict(begin=begin, expected_bytes=end-begin,
                     decoded_bytes=sum(instruction.size for instruction in decoded[begin]),
                     complete=sum(instruction.size for instruction in decoded[begin]) == end-begin)
                for begin, end in sorted({(item["function"], item["end"]) for item in refs})]
    report = dict(schema=1, image=str(image.resolve()), sha256=hashlib.sha256(data).hexdigest(),
                  image_base=hex(pe.OPTIONAL_HEADER.ImageBase), addressing="Memory image offsets are RVAs",
                  evidence="STATIC candidates only; no callable ABI or runtime acceptance claim",
                  coverage="ASCII strings and boundary-checked REX MOV/LEA or FF indirect CALL/JMP RIP references only; other references may exist. Unwind regions can be fragments, not callable entries.",
                  strings={hex(key): value for key, value in strings.items()}, references=refs,
                  region_coverage=coverage)
    (output / "inventory.json").write_text(json.dumps(report, indent=2) + "\n")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--target-rva", type=lambda value: int(value, 0), action="append", default=[],
                        help="Additional named IAT/data RVA; does not establish its callable ABI")
    args = parser.parse_args()
    report = inspect(args.image, args.output, args.target_rva)
    print("Named candidates:", len(report["strings"]), "references:", len(report["references"]))
    print("Unwind regions:", len(report["region_coverage"]), "incompletely decoded:",
          sum(not item["complete"] for item in report["region_coverage"]))
    for target in sorted({item["target"] for item in report["references"]}):
        matching = [item for item in report["references"] if item["target"] == target]
        print(f'{target:08x} references={len(matching)} {matching[0]["string"]}')


if __name__ == "__main__":
    main()
