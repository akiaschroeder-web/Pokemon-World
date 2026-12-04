#!/usr/bin/env python3
"""Pokémon World: what FireRed / LeafGreen's Red and Leaf lack as player designs.

FRLG draws its players walking, running, on the bike, surfing, using an item (the field move) and
fishing; the game uses those sheets as they are. Emerald's player also rides the Acro Bike, dives,
waters berries and decorates: for those, Red's and Leaf's heads (from their standing frames) go on
Emerald Brendan's and May's bodies, recoloured into their clothes (new_designs.py), in the FRLG
players' own palette (palettes/player_frlg.pal). The Acro Bike's plain riding frames are FRLG's bike.

Outfits on Red's sheets: Red in Alola (the owner's walking sheet, alola_red/source.png: 4x4 16x24
frames, rows down/left/right/up) has his head and colours put on every other sheet of Red's, FRLG's
and the ones above, in Red's own layouts (so his outfit uses Red's animations).

    PYTHONPATH=~/pylib python3 tools/pokemon_world/frlg_designs.py
writes graphics/object_events/pics/people/{red,leaf}/pw_{acro_bike,underwater,watering,decorating}.png
and alola_red/*.png, palettes/alola_red{,_reflection}.pal
"""
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import new_designs as nd  # noqa: E402
import oras_outfits  # noqa: E402,F401  (its transplant also clears what is left of the base head)

PEOPLE = nd.PEOPLE
T = nd.T
# design -> (its folder, FRLG file prefix, Emerald base)
DESIGNS = {"red": ("red", "red", "brendan"), "leaf": ("leaf", "green", "may")}


def frlg_palette():
    lines = open(os.path.join(nd.PALS, "player_frlg.pal")).read().split()
    vals = list(map(int, lines[3:3 + 48]))
    return [tuple(vals[i:i + 3]) for i in range(0, 48, 3)]


def build(name):
    folder, prefix, base = DESIGNS[name]
    d = os.path.join(PEOPLE, folder)
    pal = frlg_palette()
    walk = nd.frames(nd.load_idx(os.path.join(d, prefix + "_normal.png")), 16)
    new_heads = nd.heads_from(walk, extend=True)
    base_walk = nd.frames(nd.load_idx(os.path.join(PEOPLE, base, "walking.png")), 16)
    necks = {k: nd.NECK for k in nd.DIRS}
    base_heads = nd.heads_from(base_walk)
    cmap = nd.colour_map(base_walk, necks, walk, necks)
    bike = nd.frames(nd.load_idx(os.path.join(d, prefix + "_bike.png")), 32)
    bad = []
    for anim, w in (("acro_bike", 32), ("watering", 32), ("decorating", 16)):
        out = []
        for i, f in enumerate(nd.frames(nd.load_idx(os.path.join(PEOPLE, base, anim + ".png")), w)):
            if anim == "acro_bike" and i < 9:
                out.append(bike[i]); continue
            if nd.bbox(f) is None:
                out.append(f); continue
            im, loc = nd.transplant(f, base_heads, new_heads, cmap)
            if loc is None or loc[3] < 0.35:
                bad.append((anim, i))
            out.append(im)
        sheet = Image.new("RGBA", (w * len(out), 32), T)
        for i, im in enumerate(out):
            sheet.alpha_composite(im, (i * w, 0))
        nd.save_indexed(os.path.join(d, "pw_" + anim + ".png"), sheet, pal)
    uw = nd.underwater(name, base, walk, new_heads)
    uw.save(os.path.join(d, "pw_underwater.png"), transparency=0)
    print(name, "frames without a head match:", bad)


# outfit -> the design whose sheets it is drawn on
OUTFITS = {"alola_red": "red"}
# Red's sheets: (file in red/ without the "red_" prefix, frame width)
RED_SHEETS = [("surf_run", 16), ("bike", 32), ("item", 16), ("fish", 32),
              ("pw_acro_bike", 32), ("pw_watering", 32), ("pw_decorating", 16)]


def build_outfit(name):
    from collections import Counter
    folder, prefix, base2 = DESIGNS[OUTFITS[name]]
    d = os.path.join(PEOPLE, folder)
    walk = nd.new_walking(name)
    new_heads = nd.heads_from(walk, extend=True)
    base_walk = nd.frames(nd.load_idx(os.path.join(d, prefix + "_normal.png")), 16)
    necks = {k: nd.NECK for k in nd.DIRS}
    base_heads = nd.heads_from(base_walk)
    cmap = nd.colour_map(base_walk, necks, walk, necks)
    sheets = {"normal": Image.new("RGBA", (16 * 9, 32), T)}
    for i, im in enumerate(walk):
        sheets["normal"].alpha_composite(im, (i * 16, 0))
    bad = []
    for sheet, w in RED_SHEETS:
        fn = sheet if sheet.startswith("pw_") else prefix + "_" + sheet
        out = []
        for i, f in enumerate(nd.frames(nd.load_idx(os.path.join(d, fn + ".png")), w)):
            if nd.bbox(f) is None:
                out.append(f); continue
            # the VS Seeker's flash frames (item 7, 8) shift Red's head a pixel: a looser match
            least = 0.3 if sheet == "item" else 0.35
            im, loc = nd.transplant(f, base_heads, new_heads, cmap, least)
            if loc is None or loc[3] < least:
                bad.append((sheet, i))
            out.append(im)
        sh = Image.new("RGBA", (w * len(out), 32), T)
        for i, im in enumerate(out):
            sh.alpha_composite(im, (i * w, 0))
        sheets[sheet] = sh
    hist = Counter()
    for sheet, sh in sheets.items():
        for p in sh.getdata():
            if nd.opaque(p):
                hist[nd.gba(p[:3])] += 6 if sheet == "normal" else 1
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    od = os.path.join(PEOPLE, name)
    for sheet, sh in sheets.items():
        nd.save_indexed(os.path.join(od, sheet + ".png"), sh, pal)
    nd.underwater(name, base2, walk, new_heads).save(os.path.join(od, "pw_underwater.png"), transparency=0)
    nd.write_pal(os.path.join(nd.PALS, name + ".pal"), pal)
    nd.write_pal(os.path.join(nd.PALS, name + "_reflection.pal"), [pal[0]] + nd.reflection(pal[1:]))
    print(name, "frames without a head match:", bad)


if __name__ == "__main__":
    for n in sys.argv[1:] or list(DESIGNS) + list(OUTFITS):
        build_outfit(n) if n in OUTFITS else build(n)
