#!/usr/bin/env python3
"""Pokémon World: the Badge Case's two Battle Frontier rows (graphics/badge_case/).

    python3 tools/pokemon_world/badge_art/frontier.py

Hoenn's seven Symbols are Emerald's own Frontier Pass medals with its silver and gold palettes. Platinum has no
picture of its Commemorative Prints, so Sinnoh's five are framed portraits: each Frontier Brain's own overworld
sprite's head, in a silver or a gold frame. Two sheets a row (the same shapes; a palette each).
"""
import os
from PIL import Image

OUT = 'graphics/badge_case'
PEOPLE = 'graphics/object_events/pics/people/sinnoh'
BRAINS = ['darach', 'thorton', 'argenta', 'dahlia', 'palmer']   # pw_sinnoh_frontier.c's order


def jasc(path):
    rows = open(path).read().split('\n')[3:19]
    return [tuple(int(v) for v in r.split()) for r in rows if r.strip()]


def save(name, pixels, palette):
    im = Image.new('P', (128, 16))
    im.putpalette([v for c in (palette + [(0, 0, 0)] * 16)[:16] for v in c])
    im.putdata(pixels)
    im.save(os.path.join(OUT, name + '.png'), bits=4)


def symbols():
    medals = Image.open('graphics/frontier_pass/medals.png')
    px = [0] * (128 * 16)
    for i in range(medals.height // 16):
        for y in range(16):
            for x in range(16):
                px[y * 128 + i * 16 + x] = medals.getpixel((x, i * 16 + y))
    for metal in ('silver', 'gold'):
        save('symbols_' + metal, px, jasc('graphics/frontier_pass/%s.pal' % metal))


FRAME = {'silver': [(88, 88, 104), (168, 168, 184), (240, 240, 248)],
         'gold': [(128, 80, 16), (224, 168, 40), (255, 240, 136)]}
BACK = (176, 208, 232)


def prints():
    faces = Image.new('RGB', (12 * len(BRAINS), 12), BACK)
    for i, who in enumerate(BRAINS):
        im = Image.open(os.path.join(PEOPLE, who + '.png'))
        rgba = im.convert('RGB')
        frame = [(x, y) for y in range(im.height) for x in range(min(16, im.width)) if im.getpixel((x, y)) != im.getpixel((0, 0))]
        top, left, right = min(y for _, y in frame), min(x for x, _ in frame), max(x for x, _ in frame)
        x0 = (left + right + 1) // 2 - 6
        for y in range(12):
            for x in range(12):
                sx, sy = x0 + x, top - 1 + y
                if 0 <= sx < 16 and 0 <= sy < im.height and im.getpixel((sx, sy)) != im.getpixel((0, 0)):
                    faces.putpixel((i * 12 + x, y), rgba.getpixel((sx, sy)))
    q = faces.quantize(12, dither=0)
    pal = q.getpalette()[:36]
    pal = [tuple(pal[i:i + 3]) for i in range(0, 36, 3)]
    px = [0] * (128 * 16)
    for i in range(len(BRAINS)):
        for y in range(1, 15):
            for x in range(1, 15):
                at = y * 128 + i * 16 + x
                if x in (1, 14) or y in (1, 14):
                    px[at] = 3 if (x == 1 or y == 1) and (x, y) not in ((14, 1), (1, 14)) else 1 if x == 14 or y == 14 else 2
                else:
                    px[at] = 4 + q.getpixel((i * 12 + x - 2, y - 2))
    for metal, frame in FRAME.items():
        save('prints_' + metal, px, [(0, 0, 0)] + frame + pal)


if __name__ == '__main__':
    symbols()
    prints()
