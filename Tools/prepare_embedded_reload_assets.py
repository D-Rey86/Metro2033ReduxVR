"""Generate a Windows resource script from the qualified local asset inputs."""
import argparse
import hashlib
from pathlib import Path
import re


def prepare(manifest, asset_root, output):
    root = asset_root.resolve(strict=True)
    lines = ["// Generated from the checked manual reload asset manifest.", "LANGUAGE 0, 0"]
    names = set()
    for line in manifest.read_text(encoding="ascii").splitlines():
        if not line or line.startswith("#"):
            continue
        match = re.fullmatch(r"([a-f0-9]{64})  ([a-z0-9_./-]+)", line)
        if not match:
            raise ValueError(f"Invalid asset manifest row: {line}")
        expected, relative = match.groups()
        name = "MR_" + re.sub(r"[/.-]", "_", relative.upper())
        path = (root / relative).resolve(strict=True)
        if name in names or not path.is_relative_to(root) or path.suffix not in (".bin", ".dds", ".rig"):
            raise ValueError(f"Invalid or duplicate reload resource: {relative}")
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Reload resource does not match its qualified hash: {relative}")
        names.add(name)
        lines.append(f'{name} RCDATA "{path.as_posix()}"')
    if not names:
        raise ValueError("The reload asset manifest is empty")
    output.parent.mkdir(parents=True, exist_ok=True)
    data = "\n".join(lines) + "\n"
    if not output.exists() or output.read_text(encoding="utf-16") != data:
        output.write_text(data, encoding="utf-16")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("asset_root", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        prepare(args.manifest, args.asset_root, args.output)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Manual reload assets: {error}\n")
