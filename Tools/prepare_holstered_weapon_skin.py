"""Repack the stowed weapon vertex streams for the rigid equipment shader."""

import argparse
import shutil
from pathlib import Path


VERTEX_STRIDE = 32
SKIN_START = 20
SKIN_END = 28
LEGACY_SKIN = bytes((0, 0, 0, 0, 255, 0, 0, 0))
# The equipment VS reads v4.zyxw for bone indices and starts with v5.z.
# v5.x and v5.w are read only when v5.y has a second influence.
ROOT_SKIN = bytes((0, 0, 0, 0, 0, 0, 255, 0))


def repack(source: Path, output: Path) -> None:
    if output.is_relative_to(source):
        raise ValueError("Output must be outside the source directory")
    streams = sorted(source.glob("*/part-*/body/vertices.bin"))
    if not streams:
        raise ValueError(f"No stowed weapon vertex streams in {source}")

    changed = {}
    for stream in streams:
        data = bytearray(stream.read_bytes())
        if len(data) == 0 or len(data) % VERTEX_STRIDE:
            raise ValueError(f"Invalid packed vertex stride in {stream}")
        for start in range(0, len(data), VERTEX_STRIDE):
            skin = slice(start + SKIN_START, start + SKIN_END)
            if data[skin] not in (LEGACY_SKIN, ROOT_SKIN):
                raise ValueError(f"Unexpected skin in {stream} at byte {start}")
            data[skin] = ROOT_SKIN
        changed[stream.relative_to(source)] = data

    shutil.copytree(source, output)
    for path, data in changed.items():
        (output / path).write_bytes(data)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    repack(args.source.resolve(), args.output.resolve())
