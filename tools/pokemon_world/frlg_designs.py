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
Classic Red (the owner's sheet, classic_red/source.png) draws most of Red's frames himself: they
are cut out and put in Red's layouts; only what he lacks gets his head transplanted.

    PYTHONPATH=~/pylib python3 tools/pokemon_world/frlg_designs.py
writes graphics/object_events/pics/people/{red,leaf}/pw_{acro_bike,underwater,watering,decorating}.png
and alola_red/*.png, palettes/alola_red{,_reflection}.pal (classic_red likewise);
`classic_front` / `classic_back` write Classic Red's battle pictures.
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
OUTFITS = {"alola_red": "red", "classic_red": "red",
           "victor": "red", "gloria": "leaf",   # Galar's players (the owner's walking sheets), designs of their own
           "calem": "red", "serena": "leaf",  # X and Y's players (the owner's walking sheets)
           "elio": "red", "selene": "red",  # Sun and Moon's players: Alola Red's sheet recoloured (Selene on it too: no long hair to hide)
           "wes": "red",   # Colosseum's Wes: the owner's sheets, cut into Red's layouts (CUTS)
           "michael": "red",   # XD's hero: Wes's sheets recoloured to his reference art (no sprites of his own exist)
           "florian": "red", "juliana": "red",   # Scarlet and Violet's players: the owner's walking sheets (one sprite, two colourways)
           "leaf_lg": "leaf",   # Leaf's Let's Go look ("Green"): her own frames, the hat redrawn as Green's hair, recoloured
           "paxton": "red", "harmony": "red"}   # Legends Z-A's players: Red recoloured, with their trilbies (after PixelSnivy's Gen 4 sprites; Harmony on Red too: his jacket and jeans are hers, and no long hair to hide)

# outfits whose walking sheet is Red's own frames recoloured (and a new head): their colours map frame by frame
RECOLOURED = {"paxton", "harmony", "leaf_lg"}

# Classic Red (the owner's sheet, classic_red/source.png) draws his own frames for most of Red's
# sheets: where each of Red's frames is on it, as boxes (x, y, w, h) around the frame. A frame is
# every piece of the sheet whose centre is in its box (pieces wider than the box, frames drawn
# touching their neighbours, give only the pixels in it), placed where it best covers Red's frame.
# Frames it does not draw (None, or sheets not listed) get its head transplanted as for Alola.
def _classic_boxes():
    b = {}
    for r, y in enumerate((12, 44, 76)):            # walking/running: rows down, up, left
        for k in range(6):
            b["walk%d_%d" % (r, k)] = (8 + 16 * k, y, 16, 34)
    for r, y in enumerate((10, 44, 76)):            # bike: rows down, up, left
        for k, x in enumerate((128, 161, 194)):
            b["bike%d_%d" % (r, k)] = (x, y, 28, 32)
    for r, y in enumerate((6, 38, 70)):             # fishing: rows down, up, left
        for k, x in enumerate((352, 384, 414, 446)):
            b["fish%d_%d" % (r, k)] = (x, y, 36, 40)
    for k, x in enumerate((18, 33, 50, 65, 81, 110, 125, 142, 157, 173, 192, 215, 233, 251)):
        b["bot%d" % k] = (x, 108, 17, 34)           # field move, VS Seeker, standing for surf
    return b


CLASSIC_BOXES = _classic_boxes()
CLASSIC = {
    "normal": ["walk0_1", "walk1_1", "walk2_1", "walk0_0", "walk0_2", "walk1_0", "walk1_2", "walk2_2", "walk2_0"],
    "surf_run": ["bot11", "bot12", "bot13", "walk0_4", "walk0_5", "walk0_3", "walk1_4", "walk1_3", "walk1_5",
                 "walk2_4", "walk2_5", "walk2_3", None, None],
    "bike": ["bike0_1", "bike1_1", "bike2_1", "bike0_0", "bike0_2", "bike1_0", "bike1_2", "bike2_0", "bike2_2"],
    "item": ["bot0", "bot1", "bot2", "bot3", "bot4", "bot7", "bot8", "bot9", "bot10"],
    "fish": ["fish2_0", "fish2_1", "fish2_2", "fish2_3", "fish1_0", "fish1_1", "fish1_2", "fish1_3",
             "fish0_0", "fish0_1", "fish0_2", "fish0_3"],
}
# Wes (Colosseum; the owner's sheets): walking, bike, fishing and surfing frames, each in a 40x40
# slot of wes/source.png (tools: built from the owner's 2x sheets, the surf blob taken off): rows
# 0-3 walking, 4-7 bike, 8-11 fishing, 12-15 surfing, each four rows down, left, right, up, frames
# standing, step, standing, step. He has no running, field-move or VS Seeker frames of his own.
def _wes_boxes():
    b = {}
    for k, kind in enumerate(("w", "b", "f", "s")):
        for r in range(4):
            for c in range(4):
                b["%s%d%d" % (kind, r, c)] = (40 * c, 40 * (4 * k + r), 40, 40)
    return b


def _wes_walk(kind):
    """Red's order: standing down, up, left, then the steps down, up, left."""
    return ["%s00" % kind, "%s30" % kind, "%s10" % kind, "%s01" % kind, "%s03" % kind,
            "%s31" % kind, "%s33" % kind, "%s11" % kind, "%s13" % kind]


WES = {
    "normal": _wes_walk("w"),
    "surf_run": ["s00", "s30", "s10"] + [None] * 11,
    "bike": _wes_walk("b"),
    "fish": ["f1%d" % c for c in range(4)] + ["f3%d" % c for c in range(4)] + ["f0%d" % c for c in range(4)],
}
CUTS = {"classic_red": CLASSIC, "wes": WES, "michael": WES}
BOXES = {"classic_red": CLASSIC_BOXES, "wes": _wes_boxes(), "michael": _wes_boxes()}


def cut_sheet(name, d, prefix):
    """{Red's sheet: [frame or None]} from an outfit's own sheet (CUTS)."""
    src = Image.open(os.path.join(PEOPLE, name, "source.png")).convert("RGBA")
    sp = src.load()
    W, H = src.size
    seen = set()
    pieces = []                                   # (centre x, centre y, width, pixels)
    for y in range(H):
        for x in range(W):
            if sp[x, y][3] == 0 or (x, y) in seen:
                continue
            todo = [(x, y)]; seen.add((x, y)); pts = []
            while todo:
                p = todo.pop(); pts.append(p)
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        q = (p[0] + dx, p[1] + dy)
                        if 0 <= q[0] < W and 0 <= q[1] < H and q not in seen and sp[q][3]:
                            seen.add(q); todo.append(q)
            xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
            pieces.append(((min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, max(xs) - min(xs) + 1, pts))

    def grab(box):
        x0, y0, w, h = box
        pts = []
        for cx, cy, pw, ps in pieces:
            if pw > w + 4:
                pts += [p for p in ps if x0 <= p[0] < x0 + w and y0 <= p[1] < y0 + h]
            elif x0 <= cx < x0 + w and y0 <= cy < y0 + h:
                pts += ps
        return {p: sp[p] for p in pts}

    def place(pix, ref):
        w = ref.width
        rp = ref.load()
        a = {(x, y) for y in range(32) for x in range(w) if nd.opaque(rp[x, y])}
        bx = min(p[0] for p in pix); by = max(p[1] for p in pix)
        best = (-1, 0, 0)
        for dx in range(-6, w + 6):
            for dy in range(19, 32):
                b = {(x - bx + dx, y - by + dy) for x, y in pix}
                s = len(a & b) / len(a | b)
                if s > best[0]:
                    best = (s, dx, dy)
        im = Image.new("RGBA", (w, 32), T)
        op = im.load()
        for (x, y), c in pix.items():
            X, Y = x - bx + best[1], y - by + best[2]
            if 0 <= X < w and 0 <= Y < 32:
                op[X, Y] = c
        return im

    out = {}
    for sheet, keys in CUTS[name].items():
        w = 32 if sheet in ("bike", "fish") else 16
        refs = nd.frames(nd.load_idx(os.path.join(d, prefix + "_" + sheet + ".png")), w)
        out[sheet] = [None if k is None else place(grab(BOXES[name][k]), ref) for k, ref in zip(keys, refs)]
    return out
# Red's sheets: (file in red/ without the "red_" prefix, frame width)
RED_SHEETS = [("surf_run", 16), ("bike", 32), ("item", 16), ("fish", 32),
              ("pw_acro_bike", 32), ("pw_watering", 32), ("pw_decorating", 16)]


def build_outfit(name):
    from collections import Counter
    folder, prefix, base2 = DESIGNS[OUTFITS[name]]
    d = os.path.join(PEOPLE, folder)
    cut = cut_sheet(name, d, prefix) if name in CUTS else {}
    walk = cut["normal"] if cut else nd.new_walking(name)
    new_heads = nd.heads_from(walk, extend=True)
    base_walk = nd.frames(nd.load_idx(os.path.join(d, prefix + "_normal.png")), 16)
    necks = {k: nd.NECK for k in nd.DIRS}
    base_heads = nd.heads_from(base_walk)
    cmap = nd.colour_map(base_walk, necks, walk, necks)
    if name in RECOLOURED:
        # drawn over Red pixel for pixel (only the head differs, so lining frames up by their
        # outlines would be thrown off by it): Red's colour -> his, the standing frames first,
        # then the other walking frames for the colours they lack (the jacket's lighter red)
        from collections import defaultdict

        def votes(pairs):
            co = defaultdict(Counter)
            for fa, fb in pairs:
                pa, pb = fa.load(), fb.load()
                for y in range(nd.NECK, 32):
                    for x in range(16):
                        if nd.opaque(pa[x, y]) and nd.opaque(pb[x, y]):
                            co[pa[x, y][:3]][pb[x, y][:3]] += 1
            return {c: n.most_common(1)[0][0] for c, n in co.items()}
        cmap = votes([(base_walk[i], walk[i]) for i in nd.DIRS.values()])
        cmap.update({c: v for c, v in votes(zip(base_walk, walk)).items() if c not in cmap})
        # Red's jacket, jeans and shoes share his blue; his are green, black and red: the colour map
        # gives the jacket, and bands up from each frame's bottom (feet, then legs) get what the
        # walking frames give there
        BANDS = ((0, 1), (2, 3))                 # rows above the bottom: feet, legs

        def band_votes(rows_of):
            co = defaultdict(Counter)
            for fa, fb in zip(base_walk, walk):
                pa, pb = fa.load(), fb.load()
                for y in rows_of(nd.bbox(fa)[3]):
                    for x in range(16):
                        if nd.opaque(pa[x, y]) and nd.opaque(pb[x, y]):
                            co[pa[x, y][:3]][pb[x, y][:3]] += 1
            return {c: n.most_common(1)[0][0] for c, n in co.items()}
        body = band_votes(lambda b: range(nd.NECK, b - 3))
        feet = []
        for band in BANDS:
            v = band_votes(lambda b, band=band: [b - k for k in band])
            feet.append((band, {c: x for c, x in v.items() if c in body and body[c] != x}))
        for band, v in feet:
            for c in v:
                cmap[c] = body[c]
    else:
        feet = []
    sheets = {"normal": Image.new("RGBA", (16 * 9, 32), T)}
    # the walk bob (new_walking adds it; a cut sheet gets it here, after its heads were taken for the other sheets)
    for i, im in enumerate(nd.add_bob(walk) if cut else walk):
        sheets["normal"].alpha_composite(im, (i * 16, 0))
    bad = []
    for sheet, w in RED_SHEETS:
        fn = sheet if sheet.startswith("pw_") else prefix + "_" + sheet
        out = []
        for i, f in enumerate(nd.frames(nd.load_idx(os.path.join(d, fn + ".png")), w)):
            if nd.bbox(f) is None:
                out.append(f); continue
            if cut.get(sheet) and cut[sheet][i] is not None:
                out.append(cut[sheet][i]); continue
            # the VS Seeker's flash frames (item 7, 8) shift Red's head a pixel: a looser match
            least = 0.3 if sheet == "item" else 0.35
            im, loc = nd.transplant(f, base_heads, new_heads, cmap, least)
            if feet:
                fp, ip = f.load(), im.load()
                bottom = nd.bbox(f)[3]
                for band, v in feet:
                    for y in (bottom - k for k in band):
                        for x in range(w):
                            if nd.opaque(fp[x, y]) and fp[x, y][:3] in v:
                                ip[x, y] = v[fp[x, y][:3]] + (255,)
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


# Classic Red's battle back picture: the 5 frames along the bottom of his sheet, each where it best
# covers FireRed Red's frame (back_pics/red.png, 64x64 each, bottom-aligned), in the palette of
# the swatch beside them. Writes graphics/trainers/back_pics/red_classic.png.
CLASSIC_BACK = [(78, 113), (132, 194), (196, 247), (260, 323), (325, 379)]   # columns; rows 150-213
CLASSIC_SWATCH = (400, 180, 430, 205)


def classic_back():
    pics = os.path.join(nd.ROOT, "graphics", "trainers", "back_pics")
    src = Image.open(os.path.join(PEOPLE, "classic_red", "source.png")).convert("RGBA")
    ref = Image.open(os.path.join(pics, "red.png"))
    sp, rp = src.load(), ref.load()
    sw = src.crop(CLASSIC_SWATCH)
    pal = sorted({p[:3] for p in sw.getdata() if p[3]}, key=sum)
    rpal = ref.getpalette()
    pal = [tuple(rpal[:3])] + pal
    while len(pal) < 16:
        pal.append((0, 0, 0))
    sheet = Image.new("RGBA", (64, 320), T)
    for i, (a, b) in enumerate(CLASSIC_BACK):
        cell = {(x, y) for x in range(64) for y in range(64) if rp[x, i * 64 + y] != 0}
        pix = {(x - a, y - 150): sp[x, y] for x in range(a, b + 1) for y in range(150, 214) if sp[x, y][3]}
        best = (-1, 0)
        for dx in range(-30, 40):
            m = {(x + dx, y) for x, y in pix}
            s = len(cell & m) / len(cell | m)
            if s > best[0]:
                best = (s, dx)
        for (x, y), c in pix.items():
            if 0 <= x + best[1] < 64:
                sheet.putpixel((x + best[1], i * 64 + y), c)
    nd.save_indexed(os.path.join(pics, "red_classic.png"), sheet, pal)


# Classic Red's battle front picture: Kensuyjin33's remake sprite (classic_red/source_front.png, the
# top left one of the lower right box, drawn at 2x). It is 69 pixels tall, 5 more than a trainer
# picture holds: the 5 rows of his legs most like the row below them go, nothing is rescaled.
# Its 18 colours become 15 (the 3 rarest, 7 pixels of white and brown shades, join their
# nearest). Writes graphics/trainers/front_pics/red_classic.png.
CLASSIC_FRONT_BOX = (243, 213, 343, 373)     # 2x pixels, on the 2x grid
CLASSIC_FRONT_DROP = (41, 45, 48, 53, 57)    # rows of the trimmed 30x69 figure


def classic_front():
    from collections import Counter
    src = Image.open(os.path.join(PEOPLE, "classic_red", "source_front.png")).convert("RGBA")
    box = CLASSIC_FRONT_BOX
    fig = src.crop(box).resize(((box[2] - box[0]) // 2, (box[3] - box[1]) // 2), Image.NEAREST)
    px = fig.load()
    w, h = fig.size
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    seen = set()
    while todo:                               # the white around him (not his white) goes
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h) or px[x, y][:3] != (255, 255, 255):
            continue
        seen.add((x, y))
        px[x, y] = T
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    fig = fig.crop(fig.getbbox())
    keep = [y for y in range(fig.height) if y not in CLASSIC_FRONT_DROP]
    out = Image.new("RGBA", (64, 64), T)
    x0 = (64 - fig.width + 1) // 2
    for i, y in enumerate(keep):
        out.paste(fig.crop((0, y, fig.width, y + 1)), (x0, 64 - len(keep) + i))
    hist = Counter(p[:3] for p in out.getdata() if p[3])
    pal = [c for c, _ in hist.most_common(15)]
    ref = Image.open(os.path.join(nd.ROOT, "graphics", "trainers", "front_pics", "red.png")).getpalette()
    pal = [tuple(ref[:3])] + pal
    while len(pal) < 16:
        pal.append((0, 0, 0))
    nd.save_indexed(os.path.join(nd.ROOT, "graphics", "trainers", "front_pics", "red_classic.png"), out, pal)


if __name__ == "__main__":
    if sys.argv[1:] == ["classic_back"]:
        classic_back(); sys.exit()
    if sys.argv[1:] == ["classic_front"]:
        classic_front(); sys.exit()
    for n in sys.argv[1:] or list(DESIGNS) + list(OUTFITS):
        build_outfit(n) if n in OUTFITS else build(n)
