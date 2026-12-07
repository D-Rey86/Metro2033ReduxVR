"""Bake the original radio-satchel material atlas and Redux DDS mip chains."""
import argparse
import io
import struct
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter


TILE = 512
PALETTES = (
    (93, 90, 79), (78, 76, 67), (67, 64, 57), (92, 87, 74),
    (83, 59, 44), (110, 103, 87), (62, 56, 49), (119, 105, 81),
    (101, 94, 79), (89, 87, 72), (70, 66, 55), (79, 56, 44),
    (91, 66, 50), (95, 87, 75), (54, 51, 47), (135, 119, 94),
)
SWATCHES = (0, 0, 2, 2, 1, 3, 1, 3, 3, 2, 2, 1, 1, 3, 2, 3)


def read_swatches(path):
    if path is None:
        return None
    source = Image.open(path).convert("RGB")
    side = min(source.size) // 2
    padding = 10
    return [source.crop((column*side+padding, row*side+padding,
                         (column+1)*side-padding, (row+1)*side-padding)).resize((TILE,TILE),Image.Resampling.LANCZOS)
            for row in range(2) for column in range(2)]


def fabric_variation(source):
    broad = source.filter(ImageFilter.GaussianBlur(5))
    texture = np.asarray(broad,dtype=np.float32)
    tone = texture-np.median(texture,axis=(0,1))
    quarter=source.resize((TILE//2,TILE//2),Image.Resampling.LANCZOS)
    grain=np.asarray(quarter,dtype=np.float32)-np.asarray(quarter.filter(ImageFilter.GaussianBlur(2)),dtype=np.float32)
    detail=np.concatenate((np.concatenate((grain,grain[:,::-1]),axis=1),
                           np.concatenate((grain[::-1],grain[::-1,::-1]),axis=1)),axis=0)
    return .74*tone+.92*detail,detail.mean(axis=2)


def resampled_noise(rng, resolution):
    pixels = rng.integers(0, 256, (resolution, resolution), dtype=np.uint8)
    return np.asarray(Image.fromarray(pixels).resize((TILE, TILE), Image.Resampling.BICUBIC), dtype=np.float32) / 127.5 - 1


def materials(swatches):
    rng = np.random.default_rng(20331119)
    rgb = np.empty((TILE * 4, TILE * 4, 3), np.uint8)
    height = np.empty((TILE * 4, TILE * 4), np.uint8)
    bump = np.empty((TILE * 4, TILE * 4, 4), np.uint8)
    v, u = np.mgrid[0:TILE, 0:TILE]
    for index, base in enumerate(PALETTES):
        broad = resampled_noise(rng, 7)
        patches = resampled_noise(rng, 30)
        grain = resampled_noise(rng, 128)
        fibre = rng.normal(0, 1, (TILE, TILE))
        warp = np.cos((u + .52 * grain) * np.pi / 2)
        weft = np.cos((v + .47 * patches) * np.pi / 2)
        weave = np.where((u // 2 + v // 2) % 2 == 0, warp, weft)
        leather = index in (4, 11, 12)
        metal = index == 6
        stain = np.maximum(0, .72 * broad + .42 * patches - .13)
        finish = 11 * broad + 9 * patches + 5.5 * grain + 2.1 * fibre - 41 * stain
        if index in (0, 1, 2, 3, 8, 9):
            ground_dirt = np.clip((v / TILE - .38 + .14 * broad + .09 * patches) * 1.55,0,1)
            finish -= 17 * ground_dirt
        if not leather and not metal:
            finish += 4.3 * weave + 1.2 * (warp + weft)
        edge = np.exp(-np.minimum.reduce([u, v, TILE - u - 1, TILE - v - 1]) / 24)
        finish += (6 if leather else -3) * edge
        tile = (slice(index // 4 * TILE, (index // 4 + 1) * TILE),
                slice(index % 4 * TILE, (index % 4 + 1) * TILE))
        if swatches:
            source = swatches[SWATCHES[index]]
            if index in (1,4,8,11,14):
                source = source.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
            if leather or metal:
                texture=np.asarray(source,dtype=np.float32)
                contrast=texture-np.median(texture,axis=(0,1))
                shade=np.asarray(source.convert("L"),dtype=np.float32)
                fibre_depth=shade-np.asarray(source.convert("L").filter(ImageFilter.GaussianBlur(2)),dtype=np.float32)
            else:
                contrast,fibre_depth=fabric_variation(source)
            rgb[tile]=np.clip(np.array(base)+contrast*.82+finish[...,None]*.29,0,255)
        else:
            fibre_depth=0
            rgb[tile] = np.clip(np.array(base) + finish[..., None] * (1.05, 1, .83), 0, 255)
        alpha = np.clip(122 + 8 * broad + 4 * patches + 3 * grain + (0 if leather or metal else 7) * weave, 0, 255)
        alpha = np.clip(alpha + .47*fibre_depth,0,255)
        height[tile] = alpha
        # The native material uses R/G for surface response and A for relief.
        bump[tile] = np.stack((np.full_like(alpha, 95 if metal else 46 if leather else 23),
                               np.full_like(alpha, 17 if metal else 8), np.zeros_like(alpha), alpha), axis=-1)
    return Image.fromarray(rgb), Image.fromarray(height), Image.fromarray(bump)


def dds(image, format_name, destination):
    levels = []
    for i in range(8):
        width = image.width >> i
        data = io.BytesIO()
        image.resize((width, width), Image.Resampling.LANCZOS).save(data, format="DDS", pixel_format=format_name)
        raw = data.getvalue()
        assert raw[:4] == b"DDS " and raw[84:88] == format_name.encode()
        levels.append(raw)
    header = bytearray(levels[0][:128])
    struct.pack_into("<I", header, 8, 0xA1007)
    struct.pack_into("<I", header, 28, len(levels))
    struct.pack_into("<I", header, 108, 0x401008)
    destination.write_bytes(header + b"".join(level[128:] for level in levels))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--sheet", type=Path)
    settings = parser.parse_args()
    pack = settings.output / "candidate-assets" / "native-backpack"
    pack.mkdir(parents=True, exist_ok=True)
    albedo, relief, bump = materials(read_swatches(settings.sheet))
    albedo.save(settings.output / "satchel-albedo.png")
    relief.save(settings.output / "satchel-relief.png")
    dds(albedo, "DXT1", pack / "albedo.dds")
    dds(bump, "DXT5", pack / "bump.dds")


if __name__ == "__main__":
    main()
