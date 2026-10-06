"""Bounded static x64 control-flow inspection of an RVA-indexed memory image.

Unwind entries can describe fragments. Follow decoded direct branches instead
of treating a fragment end as a whole function. Calls are recorded, never run.
Indirect branches remain explicit unresolved edges; this is not ABI proof.
"""
import argparse
from collections import deque
import hashlib
import json
from pathlib import Path

import capstone as cs
import pefile


def decode_flow(data, entry, lower, upper, byte_limit=16384, instruction_limit=4096):
    if not 0 <= lower <= entry < upper <= len(data):
        raise ValueError("Entry/bounds outside captured code")
    if not 1 <= byte_limit <= 65536 or not 1 <= instruction_limit <= 16384:
        raise ValueError("Invalid inspection budget")
    decoder = cs.Cs(cs.CS_ARCH_X86, cs.CS_MODE_64)
    decoder.detail = True
    pending = deque([entry])
    decoded = {}
    covered = {}
    edges, calls, failures = [], [], []
    total = 0
    while pending:
        address = pending.popleft()
        if address in decoded:
            continue
        if address in covered:
            failures.append(dict(address=address, reason="Branch enters an instruction"))
            continue
        if not lower <= address < upper:
            failures.append(dict(address=address, reason="Branch outside code bounds"))
            continue
        if len(decoded) >= instruction_limit or total >= byte_limit:
            failures.append(dict(address=address, reason="Inspection budget exhausted"))
            break
        instruction = next(decoder.disasm(data[address:min(upper, address + 15)], address, count=1), None)
        if instruction is None or total + instruction.size > byte_limit:
            failures.append(dict(address=address, reason="Undecodable or beyond byte budget"))
            continue
        if any(byte in covered for byte in range(address, address + instruction.size)):
            failures.append(dict(address=address, reason="Overlapping instruction decode"))
            continue
        for byte in range(address, address + instruction.size):
            covered[byte] = address
        following = address + instruction.size
        item = dict(address=address, size=instruction.size, bytes=instruction.bytes.hex(),
                    mnemonic=instruction.mnemonic, operands=instruction.op_str)
        decoded[address] = item
        total += instruction.size
        direct = instruction.operands and instruction.operands[0].type == cs.x86.X86_OP_IMM
        target = instruction.operands[0].imm if direct else None
        if instruction.group(cs.CS_GRP_RET):
            edges.append(dict(source=address, kind="return"))
        elif instruction.mnemonic in ("int3", "ud2", "hlt"):
            failures.append(dict(address=address, reason="Reachable trap/stop"))
        elif instruction.group(cs.CS_GRP_JUMP):
            edges.append(dict(source=address, kind="branch" if direct else "indirect", target=target))
            if direct:
                pending.append(target)
            else:
                failures.append(dict(address=address, reason="Unresolved indirect branch"))
            if instruction.mnemonic != "jmp":
                edges.append(dict(source=address, kind="fallthrough", target=following))
                pending.append(following)
        else:
            if instruction.group(cs.CS_GRP_CALL):
                call = dict(source=address, target=target, operands=instruction.op_str)
                operand = instruction.operands[0]
                if operand.type == cs.x86.X86_OP_MEM and operand.mem.base == cs.x86.X86_REG_RIP:
                    call["iat_or_pointer_rva"] = following + operand.mem.disp
                calls.append(call)
            pending.append(following)
    return dict(entry=entry, decoded_bytes=total, instructions=[decoded[k] for k in sorted(decoded)],
                edges=edges, calls=calls, unresolved=failures,
                all_reachable_edges_resolved=not failures)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", type=Path, required=True)
    parser.add_argument("--entry", type=lambda value: int(value, 0), required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    data = args.image.read_bytes()
    pe = pefile.PE(data=data, fast_load=True)
    if pe.FILE_HEADER.Machine != 0x8664 or len(data) < pe.OPTIONAL_HEADER.SizeOfImage:
        raise ValueError("Expected complete x64 memory-layout image indexed by RVA")
    section = next(s for s in pe.sections if s.Name.rstrip(b"\0") == b".text")
    report = decode_flow(data, args.entry, section.VirtualAddress,
                         section.VirtualAddress + section.Misc_VirtualSize)
    report.update(image=str(args.image.resolve()), sha256=hashlib.sha256(data).hexdigest(),
                  evidence="STATIC flow only. Object identity, ABI, thread and runtime behavior unproven.")
    args.output.mkdir()  # Preserve prior evidence, never overwrite a report.
    (args.output / "flow.json").write_text(json.dumps(report, indent=2) + "\n")
    (args.output / "flow.asm").write_text("\n".join(
        f'{i["address"]:08x} {i["mnemonic"]:8s} {i["operands"]}' for i in report["instructions"]) + "\n")
    print("Decoded", report["decoded_bytes"], "bytes;", len(report["calls"]), "calls;",
          len(report["unresolved"]), "unresolved edges")


if __name__ == "__main__":
    main()
