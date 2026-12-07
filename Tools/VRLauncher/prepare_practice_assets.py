"""Build the isolated Market range archive from a local Legacy installation."""

import argparse
from hashlib import sha256
from io import BytesIO
import json
from pathlib import Path
import struct

import lz4.block


INDEX_NAME = 'content_vr_market_arsenal.vfx'
ARCHIVE_NAME = 'content_vr_market_arsenal.vfs0'
LOADING_ART_NAME = 'metrovr-firing-range.dds'
MARKET = 'l08_market'
RECIPE = Path(__file__).with_name('PracticeRangeRecipe.json')
BLOCK_SIZE = 192 * 1024
DICTIONARY_SIZE = 64 * 1024


def verify(buffer, expected, subject):
    if sha256(buffer).hexdigest() != expected:
        raise ValueError(f'{subject} differs from the supported Legacy archive')


def map_bytes(directory, spec):
    with (directory / spec['file']).open('rb') as source:
        source.seek(spec['offset'])
        data = source.read(spec['stored'])
    if len(data) != spec['stored']:
        raise ValueError(f"Truncated archive {spec['file']}")
    if spec['stored'] == spec['bytes']:
        result = data
    else:
        result = bytearray()
        offset = 0
        while offset < len(data):
            size, unpacked = struct.unpack_from('<II', data, offset)
            end = offset + size
            if size <= 8 or end > len(data) or unpacked > BLOCK_SIZE + 8:
                raise ValueError(f"Invalid block in {spec['file']}")
            block = data[offset + 8:end]
            if size == unpacked:
                result.extend(block)
            else:
                result.extend(lz4.block.decompress(block, uncompressed_size=unpacked,
                                                   dict=bytes(result[-DICTIONARY_SIZE:])))
            offset = end
        result = result[:spec['bytes']]
    verify(result, spec['sha256'], spec['file'])
    return bytes(result)


def chunk(data, start):
    tag, size = struct.unpack_from('<II', data, start)
    end = start + 8 + size
    if end > len(data):
        raise ValueError('Truncated level section')
    return tag, end


def strings(data):
    if struct.unpack_from('<IIB', data) != (0x6c76656c, len(data) - 8, 36):
        raise ValueError('Unexpected Legacy level stream')
    tag, dictionary = chunk(data, 9)
    if tag != 1 or chunk(data, dictionary) != (2, len(data)):
        raise ValueError('Unexpected Legacy level dictionary')
    count, = struct.unpack_from('<I', data, dictionary + 8)
    ordered = data[dictionary + 12:].split(b'\0')
    if ordered.pop() or len(ordered) != count:
        raise ValueError('Malformed Legacy level dictionary')
    return dictionary, ordered


def assemble(maps, entries):
    dictionaries = {key: strings(data) for key, data in maps.items()}
    source = maps[MARKET]
    end, table = dictionaries[MARKET]
    index = {}
    for i, token in enumerate(table):
        index.setdefault(token, i)

    additions = bytearray()
    for item in entries:
        offset = item['offset']
        name = item['name'].encode('utf-8')
        provider = maps[item['chapter']]
        original = dictionaries[item['chapter']][1]
        record = bytearray(provider[offset:offset + item['length']])
        verify(record, item['sha256'], item['name'])
        if chunk(provider, offset - 8) != (0, offset + len(record)):
            raise ValueError(f"Invalid entity boundary for {item['name']}")
        for field in item['fields']:
            key, = struct.unpack_from('<I', record, field)
            token = original[key]
            if token == name:
                token = item['newName'].encode('ascii')
            if token not in index:
                index[token] = len(table)
                table.append(token)
            struct.pack_into('<I', record, field, index[token])
        struct.pack_into('<HH', record, 12, item['id'], item['parent'])
        additions.extend(struct.pack('<II', 0, len(record)))
        additions.extend(record)

    header = bytearray(source[:end])
    for start, tag in ((9, 1), (17, 0xd44b11a9), (534, 0x50ec64e5)):
        if chunk(source, start) != (tag, end):
            raise ValueError('Unexpected Market entity list')
        struct.pack_into('<I', header, start + 4, end - start - 8 + len(additions))
    dictionary = b'\0'.join(table) + b'\0'
    result = header + additions + struct.pack('<III', 2, len(dictionary) + 4, len(table)) + dictionary
    struct.pack_into('<I', result, 4, len(result) - 8)
    return result


def compress(data):
    blocks = bytearray()
    for offset in range(0, len(data), BLOCK_SIZE):
        raw = bytes(data[offset:offset + BLOCK_SIZE])
        dictionary = bytes(data[max(0, offset - DICTIONARY_SIZE):offset])
        packed = lz4.block.compress(raw, store_size=False, dict=dictionary)
        if len(packed) + 8 >= len(raw):
            raise ValueError('Market archive block did not compress in the verified format')
        blocks.extend(struct.pack('<II', len(packed) + 8, len(raw)))
        blocks.extend(packed)
    return blocks


def loading_art(game, spec):
    from PIL import Image, ImageChops, ImageDraw
    import texture2ddecoder

    source = map_bytes(game, spec)
    width, height = struct.unpack_from('>HH', source, 12)
    blocks = texture2ddecoder.unpack_crunch(source)
    if (width, height) != (1024, 1024) or len(blocks) != width * height:
        raise ValueError('Unexpected Market loading texture layout')
    pixels = texture2ddecoder.decode_bc3(blocks, width, height)
    texture = Image.frombytes('RGBA', (width, height), pixels, 'raw', 'BGRA')
    lines, route, lighting, _ = texture.split()
    # The native texture stores the map, highlighted route and glow in
    # separate channels. Remove the baked chapter title from both masks.
    for channel in (lines, route):
        ImageDraw.Draw(channel).rectangle((426, 695, 530, 782), fill=0)
    colors = []
    for line_tint, route_tint, glow_tint in ((.84, .94, .13), (.91, .68, .09), (.97, .22, .04)):
        map_layer = lines.point(lambda level: round(level * line_tint))
        route_layer = route.point(lambda level: round(level * route_tint))
        glow_layer = lighting.point(lambda level: round(level * glow_tint))
        colors.append(ImageChops.add(ImageChops.lighter(map_layer, route_layer), glow_layer))
    output = BytesIO()
    Image.merge('RGB', colors).convert('RGBA').save(output, format='DDS')
    return output.getvalue()


def build(game, destination):
    recipe = json.loads(RECIPE.read_text(encoding='utf-8'))
    index = bytearray((game / 'content.vfx').read_bytes())
    spec = recipe['index']
    if len(index) != spec['bytes']:
        raise ValueError('The installed game index is unsupported')
    verify(index, spec['sha256'], 'content.vfx')
    maps = {key: map_bytes(game, source) for key, source in recipe['maps'].items()}
    level = assemble(maps, recipe['records'])
    verify(level, recipe['resultSha256'], 'Generated Market level')
    packed = compress(level)
    stock = recipe['maps'][MARKET]
    entry = struct.pack('<HHIII', 0, stock['archive'], stock['offset'], stock['bytes'], stock['stored'])
    if index.count(entry) != 1:
        raise ValueError('The Market descriptor is ambiguous')
    new_archive = spec['archiveCount']
    struct.pack_into('<HHIII', index, index.index(entry), 0, new_archive, 0, len(level), len(packed))
    struct.pack_into('<I', index, 24, new_archive + 1)
    archive = packed + struct.pack('<II', 0, 16) + bytes.fromhex(spec['guid'])
    end = spec['archiveListEnd']
    index[end:end] = ARCHIVE_NAME.encode('ascii') + b'\0' + struct.pack('<II', 0, len(archive))

    destination.mkdir(parents=True, exist_ok=True)
    suffixes = ((ARCHIVE_NAME, archive), (INDEX_NAME, index),
                (LOADING_ART_NAME, loading_art(game, recipe['loadingArt'])))
    if any((destination / name).exists() for name, _ in suffixes):
        raise FileExistsError('Choose an output folder without existing practice assets')
    created = []
    try:
        for name, content in suffixes:
            output = destination / name
            with output.open('xb') as stream:
                created.append(output)
                stream.write(content)
    except OSError:
        for output in created:
            output.unlink()
        raise


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path, help='Supported Metro 2033 Redux Legacy installation')
    parser.add_argument('output', type=Path, help='Separate directory for the isolated practice assets')
    arguments = parser.parse_args()
    stock_game = arguments.game.resolve(strict=True)
    output_directory = arguments.output.resolve()
    if output_directory == stock_game:
        parser.error('Generate assets in a separate output directory')
    try:
        build(stock_game, output_directory)
    except (OSError, ValueError) as error:
        parser.exit(1, f'{error}\n')
