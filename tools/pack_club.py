#!/usr/bin/env python3
"""Pack the generated Forest Club icons into a shared indexed atlas."""
from pathlib import Path
from PIL import Image
import hashlib
import json
import struct
import zlib

root = Path(__file__).resolve().parents[1]
art = root / "artwork"
card = root / "sd-card" / "forest"
source = Image.open(art / "masters" / "v6-club-icons.png").convert("RGBA")
board = Image.new("RGBA", (128, 96))
frames = []
for row in range(3):
    for col in range(4):
        tile = source.crop((col*source.width//4, row*source.height//3,
                            (col+1)*source.width//4, (row+1)*source.height//3))
        alpha = tile.getchannel("A").point(lambda p: 0 if p < 185 else 255)
        bounds = alpha.getbbox()
        assert bounds and all(0 <= v <= max(tile.size) for v in bounds)
        tile.putalpha(alpha)
        icon = tile.crop(bounds)
        icon.thumbnail((30, 30), Image.Resampling.LANCZOS)
        frame = Image.new("RGBA", (32, 32))
        frame.alpha_composite(icon, ((32-icon.width)//2, (32-icon.height)//2))
        board.alpha_composite(frame, (col*32, row*32))
        frames.append(frame)

palette_image = board.convert("RGB").quantize(colors=255, method=Image.Quantize.MEDIANCUT)
pal = palette_image.getpalette()
colors = [0]
for i in range(255):
    r,g,b = (pal[3*i:3*i+3] or [0,0,0])
    colors.append((r>>3)<<11 | (g>>2)<<5 | b>>3)
indices = bytearray()
for frame in frames:
    indexed = frame.convert("RGB").quantize(palette=palette_image, dither=Image.Dither.NONE)
    for color, alpha in zip(indexed.getdata(), frame.getchannel("A").getdata()):
        indices.append(min(255, color+1) if alpha>=127 else 0)
body = struct.pack("<256H", *colors) + indices
(card / "club-icons.vci").write_bytes(struct.pack("<4sHHHHI", b"VCI1",32,32,12,0,zlib.crc32(body))+body)
board.save(art / "native" / "club-icons.png")
items={p.name:{"bytes":p.stat().st_size,"sha256":hashlib.sha256(p.read_bytes()).hexdigest()}
       for p in sorted(card.iterdir()) if p.is_file() and not p.name.startswith(("save-",".")) and p.name!="manifest.json"}
(card / "manifest.json").write_text(json.dumps({"format":6,"files":items},indent=2)+"\n")
print("Packed 12 Forest Club icons and refreshed card manifest")
