#!/usr/bin/env python3
"""Pack the PNG art as little-endian RGB565 for the game on microSD."""
from pathlib import Path
import struct
import zlib
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "artwork"
CARD = ROOT / "sd-card" / "moon"
SIZES = {"backgrounds": (320, 240), "sprites": (72, 80)}
KEY = 0xF81F  # reserved transparent magenta in sprite payloads


def pack(asset, subdir):
    with Image.open(asset) as source:
        image = source.convert("RGBA")
    if image.size != SIZES[subdir]:
        raise ValueError(f"Unexpected size for {asset.name}: {image.size}")
    is_sprite = subdir == "sprites"
    pixels = bytearray()
    for red, green, blue, alpha in image.getdata():
        color = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3)
        if is_sprite:
            if alpha < 128:
                color = KEY
            elif color == KEY:
                color ^= 0x0020
        pixels.extend(struct.pack("<H", color))
    signature = b"MSP1" if is_sprite else b"MBG1"
    header = struct.pack("<4sHHI", signature, *image.size, zlib.crc32(pixels))
    (CARD / f"{asset.stem}.m565").write_bytes(header + pixels)


if __name__ == "__main__":
    CARD.mkdir(parents=True, exist_ok=True)
    for subdir in SIZES:
        for path in sorted((ART / subdir).glob("*.png")):
            pack(path, subdir)
