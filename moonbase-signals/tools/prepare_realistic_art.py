#!/usr/bin/env python3
"""Fit the source art to the CYD's display and character sprite sizes."""
from PIL import Image, ImageOps
from pack_art import ART, SIZES

MASTERS = ART / "masters"
SCENES = {
    "home-empty": "moon-home",
    "ridge-empty": "crystal-ridge",
    "lunch": "starfruit",
    "nap": "sleeping-pod",
    "ridge": "ridge-discovery",
}
CHARACTERS = (
    ("alien-baby", 69),
    ("alien-grown", 76),
    ("alien-friend", 63),
    ("moonbot", 45),
)


def main():
    background_size = SIZES["backgrounds"]
    for source, dest in SCENES.items():
        with Image.open(MASTERS / f"{source}.png") as image:
            output = ImageOps.fit(image.convert("RGB"), background_size, Image.Resampling.LANCZOS)
            output.save(ART / "backgrounds" / f"{dest}.png")

    sprite_width, sprite_height = SIZES["sprites"]
    with Image.open(MASTERS / "cast.png") as atlas:
        cell_width, cell_height = atlas.width // 2, atlas.height // 2
        for index, (name, max_height) in enumerate(CHARACTERS):
            x = (index % 2) * cell_width
            y = (index // 2) * cell_height
            section = atlas.crop((x, y, x + cell_width, y + cell_height)).convert("RGBA")
            # Remove the diffuse glow that surrounds the opaque figure in the master.
            alpha = section.getchannel("A")
            section.putalpha(alpha.point(lambda value: max(0, min(255, (value - 128) * 4))))
            actor = section.crop(section.getbbox())
            scale = min((sprite_width - 4) / actor.width, max_height / actor.height)
            actor = actor.resize((round(actor.width * scale), round(actor.height * scale)), Image.Resampling.LANCZOS)
            sprite = Image.new("RGBA", (sprite_width, sprite_height))
            sprite.paste(actor, ((sprite_width - actor.width) // 2, sprite_height - 6 - actor.height))
            sprite.save(ART / "sprites" / f"{name}.png")


if __name__ == "__main__":
    main()
