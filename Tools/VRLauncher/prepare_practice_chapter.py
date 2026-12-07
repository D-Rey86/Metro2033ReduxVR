"""Build the in-process practice chapter index from locally generated VR assets."""

import argparse
import os
from pathlib import Path
import struct
import zlib

import lz4.block

from prepare_practice_assets import ARCHIVE_NAME, INDEX_NAME, compress


CHAPTER = b"2033\\metro_vr_firing_range"
MARKET = b"2033\\l08_market"
CHAPTER_INDEX = "range.vfx"
CHAPTER_ARCHIVE = "content_vr_range.vfs0"
OPTIONS_ARCHIVE = b"content_vr_options.vfs0"


class Index:
    def __init__(self, data):
        self.header = data[:24]
        count, entries, hashed = struct.unpack_from("<III", data, 24)
        self.archives = []
        pos = 36
        for _ in range(count):
            end = data.index(0, pos)
            name = data[pos:end]
            count, = struct.unpack_from("<I", data, end + 1)
            pos = end + 5
            folders = []
            for _ in range(count):
                end = data.index(0, pos)
                folders.append(data[pos:end])
                pos = end + 1
            size, = struct.unpack_from("<I", data, pos)
            self.archives.append((name, folders, size))
            pos += 4
        self.entries = []
        for _ in range(entries):
            kind, = struct.unpack_from("<H", data, pos)
            if kind not in (0, 8):
                raise ValueError("Unsupported named archive entry")
            head = 8 if kind == 8 else 16
            size = head + 2 + data[pos + head]
            self.entries.append(data[pos:pos + size])
            pos += size
        self.tail = data[pos:]
        self.hashed = hashed
        if len(self.tail) != hashed * 20 + 8:
            raise ValueError("Unexpected hashed archive table")

    @staticmethod
    def name(record):
        head = 8 if record[0] == 8 else 16
        return bytes(value ^ record[head + 1] for value in record[head + 2:-1])

    def children(self, index):
        record = self.entries[index]
        if record[0] != 8:
            raise ValueError("Expected an archive folder")
        count, first = struct.unpack_from("<HI", record, 2)
        return range(first, first + count)

    def find(self, path):
        current = 0
        for component in path.split(b"/"):
            current, = (i for i in self.children(current)
                        if self.name(self.entries[i]) == component)
        return current

    def set_children(self, folder, children):
        record = self.entries[folder]
        self.entries[folder] = struct.pack("<HHI", 8, len(children), len(self.entries)) + record[8:]
        self.entries.extend(children)

    def encode(self):
        output = bytearray(self.header + struct.pack("<III", len(self.archives), len(self.entries), self.hashed))
        for name, folders, size in self.archives:
            output += name + b"\0" + struct.pack("<I", len(folders))
            for folder in folders:
                output += folder + b"\0"
            output += struct.pack("<I", size)
        return bytes(output) + b"".join(self.entries) + self.tail


def resource(data, offset, packed_size, size):
    if packed_size == size:
        return data[offset:offset + size]
    output = bytearray()
    limit = offset + packed_size
    while offset < limit:
        packed, expanded = struct.unpack_from("<II", data, offset)
        if packed <= 8 or offset + packed > limit:
            raise ValueError("Invalid configuration archive block")
        block = data[offset + 8:offset + packed]
        output.extend(block if packed == expanded else lz4.block.decompress(
            block, uncompressed_size=expanded, dict=bytes(output[-65536:])))
        offset += packed
    if len(output) < size:
        raise ValueError("Truncated configuration archive")
    return bytes(output[:size])


def build(options, practice, destination):
    options_index = options / "optsvr.vfx"
    normal = Index(options_index.read_bytes())
    isolated = Index((practice / INDEX_NAME).read_bytes())
    if normal.header != isolated.header:
        raise ValueError("Options and practice indexes use different game archives")
    trailer = struct.pack("<II", 0, 16) + normal.header[8:24]

    parent = normal.find(b"content/maps/2033")
    market = normal.find(b"content/maps/2033/l08_market")
    market_level = b"content/maps/2033/l08_market/level.bin"
    stock_descriptor = normal.entries[normal.find(market_level)]
    isolated_descriptor = isolated.entries[isolated.find(market_level)]
    _, market_archive, *_ = struct.unpack_from("<HHIII", stock_descriptor)
    _, practice_archive, _, _, _ = struct.unpack_from("<HHIII", isolated_descriptor)
    data_archive = isolated.archives[practice_archive]
    if data_archive[0] != ARCHIVE_NAME.encode() or (practice / ARCHIVE_NAME).stat().st_size != data_archive[2]:
        raise ValueError("Practice archive is missing or out of date")
    archive_name, folders, archive_size = normal.archives[market_archive]
    if MARKET not in folders or CHAPTER in folders:
        raise ValueError("Unexpected Market archive registration")
    normal.archives[market_archive] = archive_name, folders + [CHAPTER], archive_size
    practice_archive = len(normal.archives)
    normal.archives.append(data_archive)

    children = []
    for index in normal.children(market):
        record = normal.entries[index]
        if record[0] != 0:
            raise ValueError("Unexpected nested Market asset folder")
        if record == stock_descriptor:
            record = record[:2] + struct.pack("<H", practice_archive) + isolated_descriptor[4:16] + record[16:]
        children.append(record)
    chapter_name = CHAPTER.split(b"\\")[-1]
    chapter = (struct.pack("<HHIBB", 8, len(children), len(normal.entries), len(chapter_name) + 1, 0)
               + chapter_name + b"\0")
    normal.entries.extend(children)
    siblings = [normal.entries[i] for i in normal.children(parent)]
    if any(normal.name(entry) == chapter_name for entry in siblings):
        raise ValueError("Practice chapter already exists")
    normal.set_children(parent, sorted(siblings + [chapter], key=normal.name))

    config_entry = normal.find(b"content/config.bin")
    descriptor = normal.entries[config_entry]
    _, index, offset, size, packed = struct.unpack_from("<HHIII", descriptor)
    if normal.archives[index][0] != OPTIONS_ARCHIVE:
        raise ValueError("Expected the native VR Options configuration")
    config = resource((options / OPTIONS_ARCHIVE.decode()).read_bytes(), offset, packed, size)
    stock_script = struct.pack("<I", zlib.crc32(b"content\\scripts\\" + MARKET + b".bin"))
    range_script = struct.pack("<I", zlib.crc32(b"content\\scripts\\" + CHAPTER + b".bin"))
    if config.count(stock_script) != 1 or range_script in config:
        raise ValueError("Unexpected Market script registration")
    offset = config.index(stock_script)
    length, = struct.unpack_from("<I", config, offset + 4)
    if length != 303:
        raise ValueError("Unsupported Market loading script")
    config += range_script + config[offset + 4:offset + 8 + length]
    packed = compress(config)
    normal.entries[config_entry] = struct.pack("<HHIII", 0, len(normal.archives), 0, len(config), len(packed)) + descriptor[16:]
    normal.archives.append((CHAPTER_ARCHIVE.encode(), [], len(packed) + len(trailer)))
    output = normal.encode()
    check = Index(output)
    if (check.entries[check.find(market_level)] != stock_descriptor or
            check.find(b"content/maps/2033/metro_vr_firing_range/level.bin") == check.find(market_level)):
        raise ValueError("Market and the practice chapter must have separate assets")

    destination.mkdir(parents=True, exist_ok=True)
    outputs = (destination / CHAPTER_ARCHIVE, destination / CHAPTER_INDEX)
    written = []
    try:
        for path, data in zip(outputs, (packed + trailer, output)):
            with path.open("xb") as file:
                written.append(path)
                file.write(data)
        stamp = options_index.stat().st_mtime_ns
        os.utime(outputs[1], ns=(stamp, stamp))
    except OSError:
        for path in written:
            path.unlink()
        raise


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("options", type=Path)
    parser.add_argument("practice", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    build(args.options, args.practice, args.output)
