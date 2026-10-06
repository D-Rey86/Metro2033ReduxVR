"""Read-only exact stream comparison against a native asset audit directory."""
import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("audit", type=Path)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    needles = [(p.parent.name, p.name, p.read_bytes())
               for p in args.audit.glob("group-*/*.bin")
               if p.name in ("vertices.bin", "indices-u16.bin", "shadow-indices-u16.bin")]
    unique = {}
    for path in args.capture.glob("*.buf"):
        if "-vb" not in path.name and "-ib=" not in path.name:
            continue
        stat = path.stat()
        unique.setdefault((stat.st_dev, stat.st_ino), []).append(path)
    matches = []
    for paths in unique.values():
        data = paths[0].read_bytes()
        for part, kind, needle in needles:
            if not needle:
                continue
            offset = data.find(needle)
            while offset >= 0:
                matches.append(dict(part=part, stream=kind, offset=offset,
                                    bytes=len(needle), buffer=str(paths[0]),
                                    aliases=[p.name for p in paths]))
                offset = data.find(needle, offset + 1)
    result = dict(audit=str(args.audit), capture=str(args.capture),
                  unique_buffers=len(unique), matches=matches,
                  limitation="Exact bytes only; absent matches do not exclude runtime repacking or reordered geometry. Buffer membership alone does not prove a draw used the matching range.")
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(dict(unique_buffers=len(unique), matches=len(matches), output=str(args.output))))


if __name__ == "__main__":
    main()
