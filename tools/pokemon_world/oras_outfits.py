#!/usr/bin/env python3
"""Pokémon World: Omega Ruby / Alpha Sapphire outfits for Brendan and May (worn with the Outfit Case).

Sources (the owner's sheets, at GBA pixel size):
  graphics/object_events/pics/people/oras_may/sheet.png
      May's sheet: per row down/left/right/up, 4 walking frames (16x24 cells), 4 running frames
      (20-wide cells from x=64), then 4 rows of bike frames (24-wide cells, y=97..193), 4 rows of
      fishing frames (48-wide cells, y=192..350) and the 80x80 back frames along the bottom (y=352).
  graphics/object_events/pics/people/oras_brendan/source.png
      Brendan's walking sheet (4x4 16x24 frames, rows down/left/right/up).
  graphics/object_events/pics/people/oras_brendan/bike.png
      Brendan's bike frames (4x4 24x24 cells, rows down/left/right/up).
  graphics/trainers/front_pics/sources/oras_fronts.png       both front pictures, May left
  graphics/trainers/back_pics/sources/oras_brendan.png       hyo-oppa's five back frames (96x72 cells)

May's own walking, running, bike and fishing frames and Brendan's own walking and bike frames are
used as they are. Everything else (acro bike wheelies, surfing, field move, watering, decorating,
diving, and Brendan's running and fishing) is transplanted from Emerald's Brendan and May with
new_designs.py: the ORAS head on Emerald's body, recoloured into the ORAS clothes.

    PYTHONPATH=~/pylib python3 tools/pokemon_world/oras_outfits.py
"""
import os
import sys
from collections import Counter

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import new_designs as nd  # noqa: E402

ROOT = nd.ROOT
PEOPLE = nd.PEOPLE
T = nd.T

nd.DESIGNS["oras_brendan"] = ("brendan", "brendan")
nd.DESIGNS["oras_may"] = ("may", "may")

# Gen 3 order of a 9-frame walking-style sheet: (sheet row, column) with rows down/left/right/up.
# Columns 0/2 stand, 1/3 step.
WALK9 = nd.WALK_ORDER
# Emerald fishing: west 0-3, north 4-7, south 8-11, each from rod raised to rod cast.
# May's rows run from cast to raised.
FISH12 = [(1, 3), (1, 2), (1, 1), (1, 0), (3, 3), (3, 2), (3, 1), (3, 0), (0, 3), (0, 2), (0, 1), (0, 0)]
FACING = {0: "down", 1: "left", 2: "right", 3: "up"}


_new_walking = nd.new_walking


def new_walking(name):
    """May's walking frames are the first four columns of her sheet, already in the 4x4 16x24 layout."""
    if name != "oras_may":
        return _new_walking(name)
    src = Image.open(os.path.join(PEOPLE, name, "sheet.png")).convert("RGBA").crop((0, 0, 64, 96))
    out = []
    for r, c in WALK9:
        cell = src.crop((c * 16, r * 24, c * 16 + 16, r * 24 + 24))
        b = nd.bbox(cell)
        im = Image.new("RGBA", (16, 32), T)
        im.alpha_composite(cell, (0, nd.FEET - b[3]))
        out.append(im)
    return out


nd.new_walking = new_walking

_transplant = nd.transplant


def transplant(frame, base_heads_, new_heads, cmap, min_score=0.35):
    """new_designs.transplant, then clear what is left of the base head above the new one (Emerald
    May's bandana knot in the wheelie and surfing poses). A line that goes on above that band
    (a fishing rod) is kept."""
    out, loc = _transplant(frame, base_heads_, new_heads, cmap, min_score)
    if loc is None or loc[3] < min_score:
        return out, loc
    d, dx, dy, _ = loc
    bh, nh = base_heads_[d], new_heads[d]
    new_top = dy + (bh.neck - nh.neck) + nh.top
    band_top = max(0, dy + bh.top - 3)
    xs = [x + dx for x, _y in bh.pixels]
    src, dst = frame.load(), out.load()
    for x in range(max(0, min(xs) - 1), min(out.width, max(xs) + 2)):
        if band_top > 0 and nd.opaque(src[x, band_top - 1]):
            continue
        for y in range(band_top, max(band_top, new_top)):
            dst[x, y] = T
    return out, loc


nd.transplant = transplant


def may_cells(sheet):
    """May's running, bike and fishing cells: {anim: {(row, col): image}}."""
    cells = {"running": {}, "mach_bike": {}, "fishing": {}}
    bike_rows = [(97, 121), (121, 145), (145, 169), (169, 193)]
    fish_rows = [(192, 236), (236, 272), (272, 312), (312, 352)]
    for r in range(4):
        for c in range(4):
            cells["running"][(r, c)] = sheet.crop((64 + 20 * c, 24 * r, 84 + 20 * c, 24 * r + 24))
            y0, y1 = bike_rows[r]
            cells["mach_bike"][(r, c)] = sheet.crop((24 * c, y0, 24 * c + 24, y1))
            y0, y1 = fish_rows[r]
            cells["fishing"][(r, c)] = sheet.crop((48 * c, y0, 48 * c + 48, y1))
    return cells


def place(cell, new_heads, em_frame, em_heads, size):
    """`cell` moved into a frame of `size` so its head sits where the Emerald frame's head is
    (neck on neck, centred: as new_designs.transplant pastes a head)."""
    d, dx, dy, score = nd.locate(em_frame, em_heads)
    d2, dx2, dy2, score2 = nd.locate(cell, {k: v for k, v in new_heads.items()})
    bh, nh = em_heads[d], new_heads[d2]
    ox = dx + round(bh.cx - nh.cx)
    oy = dy + (bh.neck - nh.neck)
    out = Image.new("RGBA", size, T)
    out.alpha_composite(Image.new("RGBA", size, T))
    tmp = Image.new("RGBA", (size[0] + 2 * cell.width, size[1] + 2 * cell.height), T)
    tmp.alpha_composite(cell, (ox - dx2 + cell.width, oy - dy2 + cell.height))
    out = tmp.crop((cell.width, cell.height, cell.width + size[0], cell.height + size[1]))
    return out, (d, score, d2, score2, ox - dx2, oy - dy2)


def build(name, log):
    base = nd.DESIGNS[name][0]
    sheets, _ = nd.build(name, write=False)
    walk = nd.new_walking(name)
    new_heads = nd.heads_from(walk, extend=True)
    if name == "oras_may":
        cells = may_cells(Image.open(os.path.join(PEOPLE, name, "sheet.png")).convert("RGBA"))
    else:
        bike = Image.open(os.path.join(PEOPLE, name, "bike.png")).convert("RGBA")
        cells = {"mach_bike": {(r, c): bike.crop((24 * c, 24 * r, 24 * c + 24, 24 * r + 24))
                               for r in range(4) for c in range(4)}}
    if True:
        em_heads = nd.heads_from(nd.frames(nd.load_idx(os.path.join(PEOPLE, base, "walking.png")), 16))
        for anim, order, w in (("running", WALK9, 16), ("mach_bike", WALK9, 32), ("fishing", FISH12, 32)):
            if anim not in cells:
                continue
            em = nd.frames(nd.load_idx(os.path.join(PEOPLE, base, anim + ".png")), w)
            out = []
            # one shift per facing, from its first frame, so the animation keeps its own motion
            shift = {}
            for i, (r, c) in enumerate(order):
                cell = cells[anim][(r, c)]
                # fishing frames aren't on a common grid in the sheet: each is placed by its head
                if r not in shift or anim == "fishing":
                    _, info = place(cell, new_heads, em[i], em_heads, (w, 32))
                    shift[r] = info[4:]
                    log.append((name, anim, i, info))
                fr = Image.new("RGBA", (w, 32), T)
                tmp = Image.new("RGBA", (w + 2 * cell.width, 32 + 2 * cell.height), T)
                tmp.alpha_composite(cell, (shift[r][0] + cell.width, shift[r][1] + cell.height))
                fr = tmp.crop((cell.width, cell.height, cell.width + w, cell.height + 32))
                out.append(fr)
            sh = Image.new("RGBA", (w * len(out), 32), T)
            for i, im in enumerate(out):
                sh.alpha_composite(im, (i * w, 0))
            if anim == "mach_bike":
                # the acro bike's first 9 frames are the plain bike; its wheelies stay transplanted
                sheets["acro_bike"].paste(Image.new("RGBA", (w * 9, 32), T), (0, 0))
                sheets["acro_bike"].alpha_composite(sh, (0, 0))
            sheets[anim] = sh
    hist = Counter()
    for anim, sh in sheets.items():
        wgt = 6 if anim == "walking" else 1
        for p in sh.get_flattened_data() if hasattr(sh, "get_flattened_data") else sh.getdata():
            if nd.opaque(p):
                hist[nd.gba(p[:3])] += wgt
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    d = os.path.join(PEOPLE, name)
    for anim, sh in sheets.items():
        nd.save_indexed(os.path.join(d, anim + ".png"), sh, pal)
    uw = nd.underwater(name, nd.DESIGNS[name][1], walk, new_heads)
    uw.save(os.path.join(d, "underwater.png"), transparency=0)
    nd.write_pal(os.path.join(nd.PALS, name + ".pal"), pal)
    nd.write_pal(os.path.join(nd.PALS, name + "_reflection.pal"), [pal[0]] + nd.reflection(pal[1:]))
    return pal


# Battle pictures. Emerald's back animation (sBackAnims_Hoenn) shows frame 3 all battle and throws
# with 0 (ball out), 1 (arm back), 2 (throw).
# May: her sheet's 80x80 back frames (stand, ball out, arm back, throw, throw again), cut to the
# 64x64 window that keeps her whole (a few fingertips go).
MAY_BACK = [1, 2, 3, 0]
MAY_WINDOW = (9, 16)
# Brendan: hyo-oppa's five frames (96x72 cells, head's left edge at x=32) are drawn for a bigger
# frame than the GBA's 64x64: each pose is shifted so the hand stays in and the bag's edge goes.
# (frame of the source, where its head's left edge goes in the 64x64 frame)
BRENDAN_BACK = [(1, 15), (2, 27), (3, 7), (0, 15)]
BRENDAN_DROP = 3        # rows the figure is moved down (the bottom of the bag is cut)


def battle_pics():
    import new_design_pics as dp
    fronts = Image.open(os.path.join(ROOT, "graphics/trainers/front_pics/sources/oras_fronts.png")).convert("RGBA")
    sheet = Image.open(os.path.join(PEOPLE, "oras_may", "sheet.png")).convert("RGBA")
    hyo = Image.open(os.path.join(ROOT, "graphics/trainers/back_pics/sources/oras_brendan.png")).convert("RGBA")
    backs = {"may": [], "brendan": []}
    for k in MAY_BACK:
        x0, y0 = k * 80 + MAY_WINDOW[0], 352 + MAY_WINDOW[1]
        backs["may"].append(sheet.crop((x0, y0, x0 + 64, y0 + 64)))
    for k, head in BRENDAN_BACK:
        fr = Image.new("RGBA", (64, 64), T)
        fr.alpha_composite(hyo.crop((96 * k, 0, 96 * k + 96, 72)), (head - 32, BRENDAN_DROP))
        backs["brendan"].append(fr)
    for who, box in (("may", (0, 0, 37, 61)), ("brendan", (38, 0, 75, 61))):
        front = dp.fit64(fronts.crop(box))
        for kind, frames in (("front", [front]), ("back", backs[who])):
            hist = Counter()
            for im in frames:
                for p in im.getdata():
                    if p[3] >= 128:
                        hist[nd.gba(p[:3])] += 1
            pal = nd.quantize(hist)
            dp.save_indexed(os.path.join(ROOT, "graphics/trainers/%s_pics/%s_oras.png" % (kind, who)),
                            frames, 64, 64, pal)


if __name__ == "__main__":
    log = []
    for n in sys.argv[1:] or ["oras_brendan", "oras_may"]:
        build(n, log)
    battle_pics()
    for l in log:
        print(l)
