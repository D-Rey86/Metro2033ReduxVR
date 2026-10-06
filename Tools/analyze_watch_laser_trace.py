"""Offline coordinate-space audit of the observation-only laser trace."""
import re
import sys
from pathlib import Path
import numpy as np


def values(line, name):
    return np.array([float(v) for v in re.search(
        re.escape(name) + r"=\(([^)]+)\)", line)[1].replace(";", " ").split()])


def affine(numbers):
    result = np.eye(4)
    result[:3] = numbers.reshape(3, 4)
    return result


frames = {}
for line in Path(sys.argv[1]).read_text().splitlines():
    match = re.match(r"frame=(\d+) site=(\d+)", line)
    if match:
        frames.setdefault(int(match[1]), {})[int(match[2])] = line

records = []
for frame, lines in frames.items():
    if not all(site in lines for site in (0, 1, 10, 11)):
        continue
    if "left=1 right=1" not in lines[1]:
        continue
    correction = affine(values(lines[11], "correction"))
    weapon = affine(values(lines[10], "affine"))
    raw = np.append(values(lines[0], "raw"), 1)
    submitted = values(lines[1], "corrected")
    native = np.linalg.solve(correction, raw)
    old = (weapon @ raw)[:3]
    # Gun instance is already pre-cancelled. Its shader projects via P*C.
    # A native attachment must therefore reach eye space via C*weapon*native.
    consistent = (correction @ weapon @ native)[:3]
    records.append((frame, np.linalg.norm(old - submitted),
                    np.linalg.norm(old - consistent), native[:3],
                    correction[:3, 3]))

print(f"Successful paired samples: {len(records)}")
print(f"Max reconstruction error from logged submitted origin: {max(r[1] for r in records):.6f} m")
print(f"Old vs gun-consistent origin discrepancy: {min(r[2] for r in records):.6f} .. {max(r[2] for r in records):.6f} m")
for frame, residual, error, native, translation in sorted(records, key=lambda r: r[2], reverse=True)[:10]:
    print(f"frame={frame} discrepancy={error:.6f} native={native} correctionTranslation={translation}")
