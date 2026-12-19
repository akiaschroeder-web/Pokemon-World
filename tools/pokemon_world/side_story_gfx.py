"""Pokémon World: Gen 3 overworlds for the side stories' characters (Hisui, Kitakami; see the owner's design list).

Characters who aren't from Unova get Gen 3 style overworlds. Where the owner's sprites are Gen IV/V size, the
character is transplanted onto the closest real Gen 3 overworld: the base's own pixels, recoloured part by part in
the character's colours (sampled from the owner's sprite, graphics/side_story_wip/source/), plus the parts that
make the character, redrawn at Gen 3 size (ART: per direction, pieces of rows; '.' keeps the pixel).

  Carmine: on the Hex Maniac (long dark hair in every direction). Her hair charcoal with its ends red, the yellow
           headband across the top, the dress her Kitakami jacket (blue, a yellow belt) and jeans, white shoes.
  Perrin:  on Cooltrainer F (a full face, a short top and bare legs): a dark crop top and light jeans.

Frames are the base's nine (down, up, left, then two steps of each); right is left mirrored. Written to
graphics/object_events/pics/people/pw_side/<name>.png with palettes pw_side_<name>.pal.

Run: python3 tools/pokemon_world/side_story_gfx.py [--preview DIR]
"""
import os
import sys
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import paldea_gfx as pg  # noqa: E402

ROOT = pg.ROOT
PEOPLE = os.path.join(ROOT, 'graphics/object_events/pics/people/')
OW_DIR = 'graphics/object_events/pics/people/pw_side/'
DIRS = {0: 'down', 1: 'up', 2: 'left', 3: 'down', 4: 'down', 5: 'up', 6: 'up', 7: 'left', 8: 'left'}
BASE = {0: 0, 1: 1, 2: 2, 3: 0, 4: 0, 5: 1, 6: 1, 7: 2, 8: 2}


def _frames(base, sheet=None):
    im = Image.open(PEOPLE + (sheet or base + '.png'))
    pal = im.getpalette(); px = im.load()

    def top(f):
        return next(y for y in range(32) if any(px[f * 16 + x, y] for x in range(16)))
    return im, px, (lambda i: tuple(pal[3 * i:3 * i + 3])), top


def transplant(base, colour, art, ink):
    """colour(d, x, y, k) -> an RGB for the base's pixel of index k ('0'-'f') at (x, y), rows counted in the
    standing frame (the step frames' bob taken out), or None to keep the base's colour."""
    im, px, rgb, top = _frames(base)
    out = []
    for f in range(9):
        sh = top(f) - top(BASE[f]); d = DIRS[f]
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for y in range(32):
            for x in range(16):
                i = px[f * 16 + x, y]
                if i:
                    fp[x, y] = (colour(d, x, y - sh, '%x' % i) or rgb(i)) + (255,)
        for y0, rows in art.get(d, []):
            for ty, row in enumerate(rows):
                for x, ch in enumerate(row):
                    y = y0 + sh + ty
                    if ch == '_' and 0 <= y < 32:
                        fp[x, y] = (0, 0, 0, 0)
                    elif ch != '.' and 0 <= y < 32:
                        fp[x, y] = ink[ch] + (255,)
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


# ---- Carmine (Hex Maniac base) --------------------------------------------------------------------------------
CARMINE_HAIR = {'d': (53, 52, 68), 'c': (81, 78, 106)}
CARMINE_TIPS = {'d': (159, 55, 47), 'c': (215, 87, 79)}
CARMINE_BAND = (255, 228, 68)
CARMINE_BAND_SHADE = (199, 156, 28)
CARMINE_JACKET = {'9': (69, 110, 184), '8': (120, 150, 220), 'a': (57, 66, 115), '7': (40, 44, 88), '6': (57, 66, 115)}
CARMINE_JEANS = {'9': (57, 66, 115), 'a': (40, 44, 88), '7': (28, 30, 60), '6': (40, 44, 88),
                 '3': (57, 66, 115), '4': (40, 44, 88), '2': (69, 80, 140)}
CARMINE_SHOES = {'d': (191, 191, 207), 'c': (231, 231, 247)}
CARMINE_INK = {'Y': CARMINE_BAND, 'y': CARMINE_BAND_SHADE}
# the standing frames' rows (Hex Maniac): head 11-22, dress 22-27, legs 28, shoes 29
CARMINE_TIP_ROW = {'down': 21, 'up': 99, 'left': 21}   # her back: charcoal (the red shows at the sides)
CARMINE_BELT_ROW = 25
CARMINE_ART = {
    'down': [(12, ["......yYYy......"])],
    'up': [(12, ["......yYYy......"]),
           (13, [".....yYYYYy....."])],
    'left': [(12, [".......yYYy....."]),
             (13, ["........yYYy...."])],
}


def carmine_colour(d, x, y, k):
    if y <= 23 and k in CARMINE_HAIR and not (d != 'up' and y >= 22 and 4 <= x <= 11):
        return (CARMINE_TIPS if y >= CARMINE_TIP_ROW[d] else CARMINE_HAIR)[k]
    if y == CARMINE_BELT_ROW and k == '6':
        return CARMINE_BAND
    if 22 <= y <= 25 and k in CARMINE_JACKET:
        return CARMINE_JACKET[k]
    if 26 <= y <= 28 and k in CARMINE_JEANS:
        return CARMINE_JEANS[k]
    if y >= 29 and k in CARMINE_SHOES:
        return CARMINE_SHOES[k]
    return None


# ---- Perrin (reporter base) ------------------------------------------------------------------------------------
PERRIN_HAIR = {'7': (57, 65, 118), '6': (102, 102, 173), '5': (120, 130, 192)}
PERRIN_TIPS = {'7': (74, 106, 99), '6': (105, 141, 145), '5': (163, 195, 137)}
PERRIN_TOP = {'9': (60, 60, 78), '8': (94, 94, 101), 'a': (40, 40, 52)}
PERRIN_CHEST = {'2': (94, 94, 101), '3': (60, 60, 78), '4': (40, 40, 52)}
PERRIN_CAMERA = {'d': (40, 40, 48), 'c': (94, 94, 101), 'b': (128, 124, 141)}
PERRIN_JEANS = {'e': (190, 210, 232), 'b': (131, 150, 183), 'c': (105, 120, 160), '4': (105, 120, 160),
                '3': (131, 150, 183), 'd': (105, 120, 160), '6': (105, 120, 160)}
PERRIN_TIP_ROW = {'down': 18, 'up': 17, 'left': 18}
PERRIN_INK = {'O': (57, 65, 118), 'H': (102, 102, 173), 'G': (163, 195, 137)}
PERRIN_ART = {
    'left': [(12, ["............OO..",
                   "............OHO.",
                   "............OGO."])],
    'up': [(11, [".......OO.......",
                 ".......OH......."])],
}


def perrin_colour(d, x, y, k):
    if y <= 20 and k in PERRIN_HAIR:
        return (PERRIN_TIPS if y >= PERRIN_TIP_ROW[d] else PERRIN_HAIR)[k]
    if 20 <= y <= 24 and k in PERRIN_TOP:
        return PERRIN_TOP[k]
    if d == 'down' and 22 <= y <= 24 and 5 <= x <= 10 and k in PERRIN_CHEST:   # her crop top over the chest
        return PERRIN_CHEST[k]
    if 20 <= y <= 24 and k in PERRIN_CAMERA:
        return PERRIN_CAMERA[k]
    if 25 <= y <= 28 and k in PERRIN_JEANS:
        return PERRIN_JEANS[k]
    return None


# ---- hair transplants: the character's own hair, shrunk to the Gen 3 head --------------------------------------
SRC = os.path.join(ROOT, 'graphics/side_story_wip/source/')
SKIN_IDX = set('1234')


def _src_cell(sheet, x0, row):
    im = Image.open(SRC + sheet).convert('RGBA')
    return im.crop((x0, row * 32, x0 + 32, row * 32 + 32))


def shrink_hair(cell, hair, priority, f):
    """The cell's hair (pixels of the colours in hair), shrunk by f: each new pixel covers a 1/f square of the
    old ones; it is hair when hair covers at least 45% of it, in the colour covering most of it (a colour in
    priority, such as a headband, wins from 25%). Returns {(x, y): rgb} and the hair's top row and the face's
    middle column (from the cell's skin), both in shrunk pixels."""
    px = cell.load(); n = 32
    m = int(n * f) + 1; out = {}; skin = {}
    for ty in range(m):
        for tx in range(m):
            x0, x1, y0, y1 = tx / f, (tx + 1) / f, ty / f, (ty + 1) / f
            w = {}; sk = {}; area = 0
            for sy in range(int(y0), min(n, int(y1) + 1)):
                for sx in range(int(x0), min(n, int(x1) + 1)):
                    ov = max(0, min(x1, sx + 1) - max(x0, sx)) * max(0, min(y1, sy + 1) - max(y0, sy))
                    if ov <= 0:
                        continue
                    area += ov
                    p = px[sx, sy]
                    if p[3] and p[:3] in hair and not (p[:3] in HEAD_ONLY and sy >= HEAD_ROWS):
                        c = SHOWN_AS.get(p[:3], p[:3])
                        w[c] = w.get(c, 0) + ov
                    elif p[3] and p[:3] in SRC_SKIN and sy < HEAD_ROWS:
                        sk[p[:3]] = sk.get(p[:3], 0) + ov
            tot = sum(w.values())
            if area and tot >= 0.45 * area:
                pri = [c for c in w if c in priority and w[c] >= 0.25 * area]
                out[(tx, ty)] = max(pri or w, key=lambda c: w[c])
            elif area and sk and sum(sk.values()) >= 0.45 * area:
                skin[(tx, ty)] = max(sk, key=lambda c: sk[c])
    return out, skin


def hair_transplant(base, colour, cells, hair, priority, f, hair_idx, outline_idx, keep_rows, band=None, sheet=None):
    """base's frames with its hair (indices hair_idx, and outline pixels touching nothing kept) cleared down to
    keep_rows[d], the character's shrunk hair put on (lined up on the base's head top and face middle), outlined
    in black where it meets nothing, and colour() for the rest."""
    im, px, rgb, top = _frames(base, sheet)
    shrunk = {}
    for d, cell in cells.items():
        h, hskin = shrink_hair(cell, hair, priority, f)
        if band and d in ('down', 'up'):
            h = even_band(h, band)
        cp = cell.load()
        skin = [x for y in range(HEAD_ROWS) for x in range(32) if cp[x, y][3] and cp[x, y][:3] in SRC_SKIN]   # the face
        allx = [x for (x, y) in h]
        mid = (min(skin) + max(skin)) / 2 * f if skin and d != 'up' else (min(allx) + max(allx)) / 2
        shrunk[d] = (h, min(y for (x, y) in h), mid, hskin)
    out = []
    for fi in range(9):
        d = DIRS[fi]; sh = top(fi) - top(BASE[fi]); t = top(BASE[fi])
        idx = {(x, y): '%x' % px[fi * 16 + x, y] for y in range(32) for x in range(16) if px[fi * 16 + x, y]}
        h, htop, hmid, hskin = shrunk[d]
        oy = t + sh - htop
        cut = min(keep_rows[d] + sh, oy + max(y for (x, y) in h) - 1)   # base hair below the new hair's end stays
        last = hair_idx if isinstance(hair_idx, dict) else {k: 99 for k in hair_idx}
        for p in [p for p, k in idx.items() if k in last and p[1] <= min(cut, last[k] + sh)]:
            del idx[p]
        for _ in range(2):
            for p in [p for p, k in idx.items() if p[1] <= cut and k in outline_idx and not any(
                    idx.get((p[0] + a, p[1] + b), 'x') not in outline_idx | {'x'} for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))]:
                del idx[p]
        sx = [x for (x, y), k in idx.items() if k in SKIN_IDX and y <= cut]
        bmid = (min(sx) + max(sx)) / 2 if sx and d != 'up' else 7.5
        ox = round(bmid - hmid)
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for (x, y), k in idx.items():
            fp[x, y] = (colour(d, x, y - sh, k) or rgb(int(k, 16))) + (255,)
        eyes = {p: fp[p] for p, k in idx.items() if k in outline_idx and d != 'up' and
                sum(idx.get((p[0] + a, p[1] + b)) in SKIN_IDX for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 2}
        hp = {}
        for (x, y), c in h.items():
            X, Y = x + ox, y + oy
            if 0 <= X < 16 and 0 <= Y < 32:
                hp[(X, Y)] = c
        for (X, Y), c in hp.items():
            fp[X, Y] = c + (255,)
        for (x, y), c in hskin.items():      # the face where the base has none left (under Rosa's visor)
            X, Y = x + ox, y + oy
            if 0 <= X < 16 and 0 <= Y < 32 and (X, Y) not in hp and fp[X, Y][3] == 0:
                fp[X, Y] = c + (255,)
        for p, c in eyes.items():
            fp[p] = c
        from collections import Counter
        main = Counter(c for c in hp.values() if c not in priority) or Counter(hp.values())
        dark = min((c for c, k in main.most_common(3)), key=sum) if main else (0, 0, 0)   # the hair's own shade
        # short gaps under the hair, between it and the body (its uneven ends), are hair
        for x in range(16):
            for y in range(1, 31):
                if fp[x, y][3] == 0 and any((x, y - k) in hp for k in (1, 2)) and any(
                        fp[x, y + k][3] for k in (1, 2) if y + k < 32):
                    fp[x, y] = dark + (255,); hp[(x, y)] = dark
        # empty pixels the hair encloses (a hair tie's dark ring) take the hair's darkest colour; the hair is
        # outlined in black only where it meets the outside
        outside = set(); st = [(x, y) for x in range(16) for y in (0, 31)] + [(x, y) for y in range(32) for x in (0, 15)]
        while st:
            q = st.pop()
            if q in outside or not (0 <= q[0] < 16 and 0 <= q[1] < 32) or fp[q][3]:
                continue
            outside.add(q); st += [(q[0] + 1, q[1]), (q[0] - 1, q[1]), (q[0], q[1] + 1), (q[0], q[1] - 1)]
        ys = [Y for (X, Y) in hp]
        for y in range(min(ys, default=0), max(ys, default=-1) + 1):
            for x in range(16):
                if fp[x, y][3] == 0 and (x, y) not in outside:
                    fp[x, y] = dark + (255,)
        for (X, Y) in list(hp):
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (X + a, Y + b)
                if q in outside and fp[q][3] == 0:
                    fp[q] = (0, 0, 0, 255)
        for _ in range(3):      # the old hair's outline left with nothing to outline
            for y in range(32):
                for x in range(16):
                    if fp[x, y][:3] == (0, 0, 0) and fp[x, y][3] and not any(
                            0 <= x + a < 16 and 0 <= y + b < 32 and fp[x + a, y + b][3] and fp[x + a, y + b][:3] != (0, 0, 0)
                            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                        fp[x, y] = (0, 0, 0, 0)
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


def carve(grid, h, w, skin, mirror=False):
    """Shrink pixel art by removing whole rows, then whole columns, each time the one most like its neighbour
    (fewest pixels that differ): kept pixels stay exactly as drawn. The outer rows and columns (the outline)
    never go; lines through the face's features (eyes, mouth: non-skin pixels beside skin) cost far more;
    with mirror the columns go in pairs either side of the middle, keeping a front or back view even."""
    g = [list(r) for r in grid]

    def feats(lines):
        out = []
        for a in lines:
            out.append(sum(1 for k, c in enumerate(a) if c is not None and c not in skin and
                           any(0 <= k + e < len(a) and a[k + e] in skin for e in (-1, 1))))
        return out

    def cost(L, k):
        a = L[k]
        return min(sum(x != y for x, y in zip(a, L[k - 1])), sum(x != y for x, y in zip(a, L[k + 1]))) + 10 * F[k]
    while len(g) > h:
        F = feats(g)
        k = min(range(1, len(g) - 1), key=lambda r: cost(g, r))
        del g[k]
    cols = [list(c) for c in zip(*g)]
    while len(cols) > w:
        F = feats(cols); n = len(cols)
        if mirror and len(cols) - w >= 2:
            k = min(range(1, n // 2), key=lambda c: cost(cols, c) + cost(cols, n - 1 - c))
            del cols[n - 1 - k]; del cols[k]
        else:
            k = min(range(1, n - 1), key=lambda c: cost(cols, c))
            del cols[k]
    return [list(r) for r in zip(*cols)]


def head_swap(base, colour, cells, src_rows, size, face_from, skin_src):
    """The character's own head from their sheet (rows src_rows[d]), carved down to a Gen 3 head's size[d] =
    (w, h), on the base's body in place of the base's head (top on its top; centred, or for the side view the
    face lined up on the base face's front edge)."""
    im, px, rgb, top = _frames(base)
    heads = {}
    for d, cell in cells.items():
        cp = cell.load(); y0, y1 = src_rows[d]
        xs = [x for y in range(y0, y1 + 1) for x in range(32) if cp[x, y][3]]
        grid = [[cp[x, y][:3] if cp[x, y][3] else None for x in range(min(xs), max(xs) + 1)] for y in range(y0, y1 + 1)]
        heads[d] = carve(grid, size[d][1], size[d][0], skin_src, mirror=d in ('down', 'up'))
    out = []
    for fi in range(9):
        d = DIRS[fi]; t = top(fi)
        g = heads[d]; h = len(g); w = len(g[0])
        idx = {(x, y): '%x' % px[fi * 16 + x, y] for y in range(32) for x in range(16) if px[fi * 16 + x, y]}
        last = t + h - 1
        bface = [x for (x, y), k in idx.items() if k in SKIN_IDX and t + 6 <= y <= last]
        if face_from[d] == 'left':
            sk = [x for r in g for x, c in enumerate(r) if c in skin_src]
            ox = (min(bface) - min(sk)) if bface and sk else 2
        else:
            ox = round(7.5 - (w - 1) / 2)
        for q in [q for q in idx if q[1] <= last]:
            del idx[q]
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for (x, y), k in idx.items():
            fp[x, y] = (colour(d, x, y - (t - top(BASE[fi])), k) or rgb(int(k, 16))) + (255,)
        for y, r in enumerate(g):
            for x, c in enumerate(r):
                if c is not None and 0 <= x + ox < 16:
                    fp[x + ox, y + t] = c + (255,)
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


def hair_cut(base, colour, cells, hair, tie, face_side, drop=0, size=None, bangs=(102, 102, 173), bangs_edge=(57, 65, 118),
             max_row=21, skin_src=None, body_row=99, face_as=None, sheet=None):
    """The character's hair cut straight out of their own sprite, pixel for pixel at its own size (the hair
    colours, the hair tie's in the head rows, and the black outline touching them), put on the base in place of
    the base's hair. The base keeps its face (skin, eyes, mouth); any gap between that face and the hair's face
    opening is filled with the base's skin. Placed with the hair's top drop rows above the base head's top and
    its face opening over the base face (centred; for the side view on the face's front edge)."""
    im, px, rgb, top = _frames(base, sheet)
    cuts = {}
    for d, cell in cells.items():
        cp = cell.load()
        if callable(hair):          # the character's own rule for which pixels are hair (or hat)
            isH = lambda x, y, d=d: 0 <= x < 32 and 0 <= y < 32 and cp[x, y][3] and hair(d, x, y, cp[x, y][:3])
        else:
            isH = lambda x, y: 0 <= x < 32 and 0 <= y < 32 and cp[x, y][3] and (
                y <= max_row and (cp[x, y][:3] in hair or (cp[x, y][:3] in tie and y <= 14)))
        cut = {(x, y): cp[x, y][:3] for y in range(32) for x in range(32) if isH(x, y)}
        for y in range(32):
            for x in range(32):
                if cp[x, y][3] and cp[x, y][:3] == (0, 0, 0) and any(
                        isH(x + a, y + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    cut[(x, y)] = (0, 0, 0)
        skin = [(x, y) for y in range(max_row + 1) for x in range(32) if cp[x, y][3] and cp[x, y][:3] in (skin_src or SRC_SKIN)]
        if size:        # the cut-out shrunk to a Gen 3 head (size[d] = its width, height): nearest pixel, no mixing
            xs = [x for x, y in cut]; ys = [y for x, y in cut]; x0, y0 = min(xs), min(ys)
            W, H = max(xs) - x0 + 1, max(ys) - y0 + 1; w, h = size[d]
            if isinstance(w, float):    # a scale: the width rounded to even, so it centres on the head
                w, h = 2 * round(W * w / 2), round(H * h)
            lay = Image.new('RGBA', (W, H), (0, 0, 0, 0)); lp = lay.load()
            for (x, y), c in cut.items():
                lp[x - x0, y - y0] = c + (255,)
            for (x, y) in skin:
                if 0 <= x - x0 < W and 0 <= y - y0 < H and not lp[x - x0, y - y0][3]:
                    lp[x - x0, y - y0] = (1, 2, 3, 255)          # the face opening, to place the face by
            lay = lay.resize((w, h), Image.NEAREST); lp = lay.load()
            cut = {(x, y): lp[x, y][:3] for y in range(h) for x in range(w) if lp[x, y][3] and lp[x, y][:3] != (1, 2, 3)}
            skin = [(x, y) for y in range(h) for x in range(w) if lp[x, y][3] and lp[x, y][:3] == (1, 2, 3)]
            for (x, y), c in list(cut.items()):      # close the outline where the shrink dropped it
                if c != (0, 0, 0):
                    for a, b in ((1, 0), (-1, 0), (0, -1)):
                        q = (x + a, y + b)
                        if q not in cut and q not in skin:
                            cut[q] = (0, 0, 0)
        cuts[d] = (cut, skin)
    out = []
    for fi in range(9):
        d = DIRS[fi]; t = top(fi)
        cut, sskin = cuts[d]
        idx = {(x, y): '%x' % px[fi * 16 + x, y] for y in range(32) for x in range(16) if px[fi * 16 + x, y]}
        last = t + 12
        if face_as and d != "up":            # a base's moustache or beard: its skin instead
            sh0 = t - top(BASE[fi])
            for q, k in list(idx.items()):
                if k in face_as and face_as[k][0] <= q[1] - sh0 <= face_as[k][1]:
                    idx[q] = face_as[k][2]
        face = {q: k for q, k in idx.items() if q[1] <= last and (k in SKIN_IDX or (k == 'f' and sum(
            idx.get((q[0] + a, q[1] + b)) in SKIN_IDX for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))) >= 2))}
        if d == 'up':
            face = {}
        for q in [q for q in idx if q[1] <= last and q[1] < body_row + (t - top(BASE[fi]))]:
            del idx[q]
        ys = [y for (x, y) in cut]; oy = t - (drop[d] if isinstance(drop, dict) else drop) - min(ys)
        fx = [x for (x, y) in face if idx.get((x, y)) is None and t + 7 <= y <= last]
        if face_side[d] == 'mid' or not sskin:      # front and back: the hair centred on the head
            xs = [x for (x, y) in cut]; ox = round(7.5 - (min(xs) + max(xs)) / 2)
        elif face_side[d] == 'left':
            ox = min(fx) - min(x for x, y in sskin)
        else:
            sx = [x for x, y in sskin]; ox = round((min(fx) + max(fx)) / 2 - (min(sx) + max(sx)) / 2)
        rows = {}
        for (x, y) in cut:
            rows.setdefault(y + oy, []).append(x + ox)
        face = {(x, y): k for (x, y), k in face.items()      # no face showing outside the hair's sides
                if y not in rows or max(rows[y]) - min(rows[y]) < 6 or min(rows[y]) < x < max(rows[y])}
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for (x, y), k in idx.items():
            fp[x, y] = (colour(d, x, y - (t - top(BASE[fi])), k) or rgb(int(k, 16))) + (255,)
        for (x, y), k in face.items():
            fp[x, y] = rgb(int(k, 16)) + (255,)
        # the hair's face opening, where the base face doesn't reach: base skin
        # (above the base face's own top that's forehead the base doesn't have: her bangs, in her mid hair colour)
        ftop = min([y for (x, y) in face if 4 <= x <= 11] or [0])
        # the bangs' lower edge follows her own hairline (where her sprite's forehead starts in each column),
        # dipping at most a row so it stays clear of the eyes
        otop = {}
        for (x, y) in sskin:
            otop[x] = min(otop.get(x, 99), y)
        lo = min(otop.values() or [0])
        dip = {x + ox: min(1, v - lo) for x, v in otop.items()} if face_side[d] == 'mid' else {}
        for (x, y) in sskin:
            X, Y = x + ox, y + oy
            if 0 <= X < 16 and 0 <= Y < 32 and (fp[X, Y][3] == 0 or Y < ftop + dip.get(X, 0)) and Y <= last:
                if Y < ftop + dip.get(X, 0):     # her strands carried down from the hair above, darker at the bangs' lower edge
                    above = next((cut[(x, y - k)] for k in range(1, 8) if cut.get((x, y - k)) not in (None, (0, 0, 0))), bangs)
                    fp[X, Y] = (bangs_edge if Y == ftop - 1 + dip.get(X, 0) else above) + (255,)
                else:
                    fp[X, Y] = rgb(1) + (255,)
        for (x, y), c in cut.items():
            X, Y = x + ox, y + oy
            if 0 <= X < 16 and 0 <= Y < 32:      # her hair always over the base face; the face shows in its opening
                fp[X, Y] = c + (255,)
        hairc = set(cut.values()) - {(0, 0, 0)}
        for (x, y) in [(x, y) for y in range(32) for x in range(16) if not fp[x, y][3]]:   # close her outline
            if any(0 <= x + a < 16 and 0 <= y + b < 32 and fp[x + a, y + b][3] and fp[x + a, y + b][:3] in hairc
                   for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                fp[x, y] = (0, 0, 0, 255)
        for y in range(32):                  # hair running into the frame's edge ends in outline
            for x in (0, 15):
                if fp[x, y][3] and fp[x, y][:3] in hairc:
                    fp[x, y] = (0, 0, 0, 255)
        ex = max([x for (x, y), k in face.items() if k == 'f'] or [-1])
        for (x, y), k in face.items():           # the base's eyes stay in front of her hair, and in the side
            if k == 'f' or (face_side[d] == 'left' and x <= ex + 1):   # view the whole face up to behind the eye
                fp[x, y] = rgb(int(k, 16)) + (255,)
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]

def even_band(h, band):
    """Carmine's headband, front and back: the shrunk band comes out ragged, so it is redrawn as the hair's top
    two pixels in every column (light over shade), the same on both sides of the head's middle."""
    light, shade = band
    xs = sorted({x for (x, y) in h}); mid = (xs[0] + xs[-1]) / 2
    out = {p: c for p, c in h.items() if c not in (light, shade) and c not in HEAD_ONLY}
    for p, c in h.items():
        if p not in out:
            out[p] = MAIN_FOR_BAND
    top = min(y for (x, y) in out)
    cols = {}
    for (x, y) in out:
        cols.setdefault(x, []).append(y)
    for x in list(cols):
        mx = round(2 * mid - x)
        ys = sorted(set(cols[x]) | set(cols.get(mx, [])))
        for y in ys:
            out[(x, y)] = out.get((x, y)) or out.get((mx, y)) or MAIN_FOR_BAND
        for k, y in enumerate([y for y in ys[:2] if y <= top + 2]):   # over the top of the head only
            out[(x, y)] = light if k == 0 else shade
    return out


SRC_SKIN = {(247, 207, 184), (215, 151, 112)}
HEAD_ROWS = 17                # Carmine's headband yellow below this row of a cell is her belt (clothing)
HEAD_ONLY = {(255, 228, 68), (199, 156, 28), (248, 232, 80)}
MAIN_FOR_BAND = (53, 52, 68)
SHOWN_AS = {(71, 23, 23): (159, 55, 47)}   # Carmine's red tips in shadow read brown at Gen 3 size
CARMINE_SRC = {'down': 0, 'left': 1, 'up': 3}
PERRIN_SRC = {'down': 0, 'left': 1, 'up': 2}
CARMINE_HAIR_SRC = {(53, 52, 68), (81, 78, 106), (123, 117, 131), (255, 228, 68), (199, 156, 28), (248, 232, 80),
                    (159, 55, 47), (71, 23, 23), (215, 87, 79)}
CARMINE_PRIORITY = {(255, 228, 68), (199, 156, 28), (248, 232, 80)}   # the headband stays whole
PERRIN_HAIR_SRC = {(102, 102, 173), (57, 65, 118), (120, 130, 192), (163, 195, 137), (105, 141, 145), (74, 106, 99)}
PERRIN_PRIORITY = {(163, 195, 137), (105, 141, 145)}
HEAD_SCALE = 11 / 16          # a Gen 3 head's rows / these Gen IV heads' rows


def carmine():
    cells = {d: _src_cell('carmine_perrin_overworld.png', 0, r) for d, r in CARMINE_SRC.items()}
    return hair_transplant('hex_maniac', carmine_colour, cells, CARMINE_HAIR_SRC, CARMINE_PRIORITY, HEAD_SCALE,
                           set('dc'), set('f'), {'down': 24, 'up': 23, 'left': 24},
                           band=((255, 228, 68), (199, 156, 28)))


def perrin():
    cells = {d: _src_cell('carmine_perrin_overworld.png', 128, r) for d, r in PERRIN_SRC.items()}
    return hair_cut('cooltrainer_f', perrin_body_colour, cells, PERRIN_HAIR_SRC, PERRIN_TIE,
                    {'down': 'mid', 'up': 'mid', 'left': 'left'},
                    size={'down': (12, 12), 'up': (12, 12), 'left': (14, 12)})   # even widths: centred on the Gen 3 head's x 2-13


PERRIN_TIE = {(128, 124, 141), (60, 60, 78), (94, 94, 101)}   # her hair tie (grey), in the head rows only


# Perrin's body on Cooltrainer F's (a full face, a short top, bare legs): the orange top (b, its trim c, its
# dark a) her dark crop top, the shorts (a) and legs (3, 4) her light jeans, the shoes (c) white
def perrin_body_colour(d, x, y, k):
    if y >= 24 and k == 'b':
        return (60, 60, 78)
    if 24 <= y <= 27 and k in 'ca':
        return {'c': (40, 40, 52), 'a': (94, 94, 101)}[k]
    if y >= 27 and k in 'a34':
        return {'a': (190, 210, 232), '3': (131, 150, 183), '4': (105, 120, 160)}[k]
    if y >= 28 and k == 'c':
        return (231, 231, 247)
    return None




# Volo (Hisui): his hair from the owner's Gen V-style sheet (hisui_kitakami/volo_overworld.png: 28x37 cells on a 29x38
# grid, rows up, down, left, right), cut and shrunk to a Gen 3 head, on Cooltrainer M's overworld (a plain face)
VOLO_SHEET = os.path.join(SRC, 'volo_overworld.png')
VOLO_SRC = {'up': 0, 'down': 1, 'left': 2}
VOLO_HAIR = {(216, 168, 88), (232, 200, 104), (88, 64, 16), (176, 128, 64), (200, 200, 200), (232, 232, 232)}
VOLO_SKIN = {(248, 208, 184), (216, 152, 112), (224, 168, 136)}


def volo_cell(row):
    im = Image.open(VOLO_SHEET).convert('RGBA')
    c = im.crop((1, 1 + 38 * row, 29, 38 + 38 * row)); p = c.load()
    for y in range(c.height):
        for x in range(c.width):
            if p[x, y][:3] in ((50, 85, 144), (33, 52, 109)):
                p[x, y] = (0, 0, 0, 0)
    out = Image.new('RGBA', (32, 40), (0, 0, 0, 0)); out.paste(c, (2, 0))
    return out


# his body on Cooltrainer M's: the jacket (b, its shade c, d) his white tunic, its edges gold, the trousers (a)
# grey-green, the shoes gold
def volo_colour(d, x, y, k):
    if y >= 22 and k in 'bcd' and y <= 25:
        return {'b': (248, 248, 248), 'c': (195, 195, 209), 'd': (176, 120, 8)}[k]
    if y >= 26 and k == 'a':
        return (104, 104, 120)
    if y >= 26 and k in 'bcd':
        return {'b': (216, 184, 16), 'c': (176, 120, 8), 'd': (104, 72, 48)}[k]
    return None


def volo():
    cells = {d: volo_cell(r) for d, r in VOLO_SRC.items()}
    return hair_cut('cooltrainer_m', volo_colour, cells, VOLO_HAIR, set(),
                    {'down': 'mid', 'up': 'mid', 'left': 'left'},
                    drop={'down': 4, 'up': 0, 'left': 1}, size={'down': (14, 16), 'up': (14, 11), 'left': (15, 13)},
                    bangs=(232, 200, 104), bangs_edge=(176, 128, 64), max_row=24, skin_src=VOLO_SKIN, body_row=22)


# The Subway Bosses: their hats (and grey sideburns) from their Black 2 overworlds (unova2/obj207 Ingo, obj107
# Emmet: 32x32 frames, Emerald order), cut and shrunk to a Gen 3 head, on the Gentleman's overworld (a long coat;
# his own hat off, his moustache and beard his skin)
BOSS_SKIN = {(255, 213, 189), (197, 139, 115), (205, 164, 139), (172, 131, 90), (205, 156, 131), (148, 98, 65)}
BOSS_FACE_AS = {'e': (17, 21, '2'), '6': (17, 21, '3'), '5': (17, 21, '3')}


def boss_cell(n, frame):
    im = Image.open(os.path.join(ROOT, 'graphics/object_events/pics/unova2/obj%d.png' % n)).convert('RGBA')
    c = im.crop((frame * 32, 0, frame * 32 + 32, 32)); p = c.load()
    for y in range(32):
        for x in range(32):
            if p[x, y][:3] == (115, 131, 74):
                p[x, y] = (0, 0, 0, 0)
    return c


def boss_hat(d, x, y, c):
    """The hat (every non-skin pixel down to the brim) and, in front and side views, the grey sideburns."""
    if c == (0, 0, 0) or c in BOSS_SKIN:
        return False
    if d == 'up':
        return y <= 13
    if y <= 12:
        return True
    grey = c in ((139, 139, 139), (205, 205, 205), (131, 148, 148), (98, 98, 98))
    if d == 'down':
        return y <= 19 and grey and (x <= 10 or x >= 21)
    return y <= 16 and grey and x <= 13


def boss_colour(coat):
    def colour(d, x, y, k):
        if y >= 21 and k in coat:
            return coat[k]
        return None
    return colour


INGO_COAT = {'b': (24, 49, 74), 'c': (49, 65, 98), 'd': (8, 24, 41), '5': (205, 205, 205), '9': (57, 57, 115),
             '8': (106, 106, 222), 'a': (139, 57, 49), '4': (123, 65, 65)}
EMMET_COAT = {'b': (255, 255, 255), 'c': (205, 205, 205), 'd': (131, 148, 148), '5': (98, 98, 98), '9': (57, 57, 115),
              '8': (106, 106, 222), 'a': (139, 57, 49), '4': (123, 65, 65)}


def head_on_body(head, body, neck=20, drop_idx=''):
    """RGBA frames: head's frames down to its neck row (following each frame's step), without its hair (the
    indices drop_idx), and body's below."""
    hi, hp, hrgb, htop = _frames(head)
    bi, bp, brgb, btop = _frames(body)
    out = []
    for fi in range(9):
        sh = htop(fi) - htop(BASE[fi])
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for y in range(32):
            for x in range(16):
                if y <= neck + sh:
                    k = hp[fi * 16 + x, y]
                    if k and '%x' % k not in drop_idx:
                        fp[x, y] = hrgb(k) + (255,)
                else:
                    k = bp[fi * 16 + x, y]
                    if k:
                        fp[x, y] = brgb(k) + (255,)
        out.append((fr, sh))
    return out


def cut_hat(cell, size, d, skin=BOSS_SKIN):
    """Their hat (every non-skin pixel down to its brim, row 12; 13 from behind) and, in front and side views,
    the silver sideburns hanging below it (the non-skin pixels at the head's sides down to the jaw), cut as
    they are and shrunk together (nearest pixel). Returns the piece and the row of its brim in it."""
    p = cell.load()

    def keep(x, y):
        if not p[x, y][3] or p[x, y][:3] in skin:
            return False
        if y <= (13 if d == 'up' else 12):
            return True
        if d == 'down':
            return y <= 19 and (x <= 10 or x >= 21)
        if d == 'left':          # behind the face: the sideburn and the back of the head under the hat
            return y <= 16 and x >= 15
        return False
    pts = {(x, y): p[x, y] for y in range(32) for x in range(32) if keep(x, y)}
    xs = [x for x, y in pts]; ys = [y for x, y in pts]
    W, H = max(xs) - min(xs) + 1, max(ys) - min(ys) + 1
    lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    for (x, y), c in pts.items():
        lay.putpixel((x - min(xs), y - min(ys)), c)
    w, fy = size
    h = round(H * fy)
    brim = round(((13 if d == 'up' else 12) - min(ys) + 1) * h / H) - 1
    return lay.resize((w, h), Image.NEAREST), brim


def boss(n, coat, hem=None, hat_as=None, front_hat=None, cells=None):
    """Man 4's head (his hair off) on the Gentleman's body (the coat in their colours), their hat and silver
    sideburns cut from their Black 2 overworld, shrunk to a Gen 3 head and pasted on, the brim on row 17 so
    the eyes (row 18) show."""
    frames = head_on_body('man_4', 'gentleman', drop_idx='567')
    gi, gp, grgb, gtop = _frames('gentleman')
    cell = (lambda f: cells[f]) if cells else (lambda f: boss_cell(n, f))
    hats = {'down': cut_hat(cell(0), (14, 0.73), 'down'), 'up': cut_hat(cell(1), (14, 0.73), 'up'),
            'left': cut_hat(cell(2), (12, 0.73), 'left')}
    if front_hat:
        hats['down'] = front_hat
    out = []
    for fi, (fr, sh) in enumerate(frames):
        d = DIRS[fi]; fp = fr.load()
        for y in range(21, 32):            # the coat: the Gentleman's colours -> theirs
            for x in range(16):
                k = gp[fi * 16 + x, y]
                if k and hem and y - sh >= 27 and '%x' % k in hem:      # the coat's hem (Warden Ingo's fur)
                    fp[x, y] = hem['%x' % k] + (255,)
                elif k and '%x' % k in coat:
                    fp[x, y] = coat['%x' % k] + (255,)
        hat, brim = hats[d]
        if hat_as:                           # the hat's colours as worn elsewhere (Warden Ingo's faded one)
            hat = hat.copy(); hp = hat.load()
            for y in range(hat.height):
                for x in range(hat.width):
                    if d != 'down' or not front_hat:
                        pass
                    else:
                        continue
                    if hp[x, y][3] and hp[x, y][:3] in hat_as:
                        hp[x, y] = hat_as[hp[x, y][:3]] + (255,)
        hx = round(7.5 - (hat.width - 1) / 2) if d != 'left' else 1
        # the brim on row 17 (the eyes show); from behind the hat is the head, down to the collar
        fr.alpha_composite(hat, (hx, (20 + sh - hat.height + 1) if d == 'up' else (17 + sh - brim)))
        for y in range(8, 22 + sh):          # a pixel left empty between the pasted pieces and the face
            for x in range(1, 15):
                if not fp[x, y][3] and fp[x - 1, y][3] and fp[x + 1, y][3] and fp[x, y - 1][3]:
                    fp[x, y] = fp[x + 1, y]
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


def ingo():
    return boss(207, INGO_COAT)


# Warden Ingo (Hisui): his hat and sideburns from his Gen V warden sheet (warden_genv, below), the warden's dark
# coat with its brown fur hem and his pink shirt
WARDEN_COAT = {'b': (37, 36, 41), 'c': (61, 54, 63), 'd': (9, 7, 10), '5': (240, 200, 232), '9': (200, 150, 200),
               '8': (240, 200, 232), 'a': (130, 106, 101), '4': (123, 65, 65)}
WARDEN_HEM = {'b': (177, 152, 150), 'c': (130, 106, 101), 'd': (71, 65, 76)}


# Warden Ingo's front overworld, read back from the owner's warden_ingo.jpg (a JPEG of a Gen V-style sprite at
# about 2.94x): each pixel the middle of its square, snapped to the sprite's colours, its white backdrop cleared
WARDEN_JPG = os.path.join(SRC, 'warden_ingo.jpg')
WARDEN_GRID = (95, 205, 2.94, 0.351, 0.094, 28, 38)      # crop x, y; pixel size; edge phases x, y; width, height
WARDEN_PAL = [(0, 0, 0), (37, 36, 48), (62, 63, 77), (20, 22, 60), (106, 110, 170), (200, 205, 240),
              (90, 60, 50), (160, 135, 125), (190, 165, 155), (255, 213, 189), (205, 164, 139), (230, 200, 220),
              (150, 138, 139), (205, 205, 205), (139, 139, 139), (255, 255, 255)]


def warden_front():
    import math
    im = Image.open(WARDEN_JPG).convert('RGB'); px = im.load()
    X0, Y0, P, ex, ey, nx, ny = WARDEN_GRID
    kx0 = math.floor((X0 - ex) / P); ky0 = math.floor((Y0 - ey) / P)
    out = Image.new('RGBA', (nx, ny), (0, 0, 0, 0)); op = out.load()
    for j in range(ny):
        for i in range(nx):
            cx = ex + (kx0 + i + 0.5) * P; cy = ey + (ky0 + j + 0.5) * P
            cs = [px[x, y] for x in {round(cx - 0.5), round(cx + 0.5) - 1} for y in {round(cy - 0.5), round(cy + 0.5) - 1}]
            c = tuple(sorted(v[k] for v in cs)[len(cs) // 2] for k in range(3))
            op[i, j] = min(WARDEN_PAL, key=lambda q: sum((a - b) ** 2 for a, b in zip(q, c))) + (255,)
    st = [(x, y) for x in range(nx) for y in (0, ny - 1)] + [(x, y) for y in range(ny) for x in (0, nx - 1)]
    seen = set()
    while st:                                 # the white backdrop, from the edges in
        q = st.pop()
        if q in seen or not (0 <= q[0] < nx and 0 <= q[1] < ny) or op[q][:3] != (255, 255, 255):
            continue
        seen.add(q); op[q] = (0, 0, 0, 0)
        st += [(q[0] + 1, q[1]), (q[0] - 1, q[1]), (q[0], q[1] + 1), (q[0], q[1] - 1)]
    return out


def warden_hat_front():
    """His torn hat from the front, with the ragged cloth at its sides: rows down to 17 of the recovered
    sprite (the face below), skin left out; shrunk like the others. Its brim ends on row 16."""
    fr = warden_front(); p = fr.load()
    pts = {(x, y): p[x, y] for y in range(18) for x in range(fr.width)
           if p[x, y][3] and p[x, y][:3] not in ((255, 213, 189), (205, 164, 139), (230, 200, 220))}
    xs = [x for x, y in pts]; ys = [y for x, y in pts]
    W, H = max(xs) - min(xs) + 1, max(ys) - min(ys) + 1
    lay = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    for (x, y), c in pts.items():
        lay.putpixel((x - min(xs), y - min(ys)), c)
    h = round(H * 0.73)
    return lay.resize((14, h), Image.NEAREST), round((16 - min(ys) + 1) * h / H) - 1


# Warden Ingo's Gen V-style overworld in every direction: his warden front (above) lines up with his Subway Boss
# front (unova2/obj207) pixel for pixel, 3 right and 4 down, so his warden look is Ingo's own frames with each
# colour as the warden front shows it on the same pixels (the hat, rows to 13, and the rest apart), and the
# torn flap on his hat's top (the front; mirrored from behind)
WARDEN_ALIGN = (3, -4)
WARDEN_GENV_HAT = {1: (0, 0, 0), 4: (37, 36, 48), 5: (62, 63, 77), 7: (90, 60, 50), 8: (90, 60, 50),
                   9: (160, 135, 125), 'c': (200, 205, 240), 'd': (106, 110, 170), 'e': (20, 22, 60)}
WARDEN_GENV_BODY = {1: (0, 0, 0), 4: (37, 36, 48), 5: (62, 63, 77), 7: (90, 60, 50), 9: (160, 135, 125),
                    'd': (240, 215, 235), 'e': (230, 200, 220)}


def warden_genv():
    g = Image.open(os.path.join(ROOT, 'graphics/object_events/pics/unova2/obj207.png')); gp = g.load()
    rgb = lambda k: tuple(g.getpalette()[3 * k:3 * k + 3])
    w = warden_front(); wp = w.load(); dx, dy = WARDEN_ALIGN
    flap = {(x, y): wp[x - dx, y - dy] for y in range(4) for x in range(32)
            if 0 <= x - dx < w.width and 0 <= y - dy < w.height and wp[x - dx, y - dy][3] and not gp[x, y]}
    out = []
    for fi in range(9):
        fr = Image.new('RGBA', (32, 32), (0, 0, 0, 0)); fp = fr.load()
        for y in range(32):
            for x in range(32):
                k = gp[fi * 32 + x, y]
                if not k:
                    continue
                m = WARDEN_GENV_HAT if y <= 13 else WARDEN_GENV_BODY
                c = m.get(k, m.get('%x' % k))
                fp[x, y] = (c or rgb(k)) + (255,)
        d = DIRS[fi]
        top = next(y for y in range(32) if any(gp[fi * 32 + x, y] for x in range(32)))
        if d in ('down', 'up'):
            for (x, y), c in flap.items():
                X = x if d == 'down' else 31 - x
                Y = y + top - 2
                if 0 <= Y and not fp[X, Y][3]:
                    fp[X, Y] = c
        out.append(fr)
    return out


# Warden Ingo's Gen V-style trainer picture, read back from the same image on the same grid (the big figure),
# snapped to his colours (the overworld's plus his shirt's pink-purple, a grey and a darker fur brown), cut to
# 15 colours, set in an 80x80 frame (feet at the bottom) and shrunk to 64x64 the way the Black 2 pictures were
# (each pixel the colour most of its 80x80 pixels have, dark ones counted a little more)
WARDEN_TRAINER_BOX = (225, 70, 400, 310)
WARDEN_TRAINER_PAL = WARDEN_PAL + [(200, 160, 205), (165, 120, 170), (165, 165, 180), (120, 85, 70)]
TRAINER_DIR = 'graphics/trainers/front_pics/pw_side/'


def warden_trainer():
    import math
    im = Image.open(WARDEN_JPG).convert('RGB'); px = im.load()
    _, _, P, ex, ey, _, _ = WARDEN_GRID
    X0, Y0, X1, Y1 = WARDEN_TRAINER_BOX
    kx0 = math.floor((X0 - ex) / P); ky0 = math.floor((Y0 - ey) / P)
    nx, ny = int((X1 - X0) / P), int((Y1 - Y0) / P)
    near = lambda v, pal: min(pal, key=lambda q: sum((a - b) ** 2 for a, b in zip(q, v)))
    snap = {}
    for j in range(ny):
        for i in range(nx):
            cx = ex + (kx0 + i + 0.5) * P; cy = ey + (ky0 + j + 0.5) * P
            cs = [px[x, y] for x in {round(cx - 0.5), round(cx + 0.5) - 1} for y in {round(cy - 0.5), round(cy + 0.5) - 1}]
            snap[i, j] = near(tuple(sorted(v[k] for v in cs)[len(cs) // 2] for k in range(3)), WARDEN_TRAINER_PAL)
    st = [(x, y) for x in range(nx) for y in (0, ny - 1)] + [(x, y) for y in range(ny) for x in (0, nx - 1)]
    while st:                                 # the white backdrop, from the edges in
        q = st.pop()
        if snap.get(q) != (255, 255, 255):
            continue
        snap[q] = None
        st += [(q[0] + 1, q[1]), (q[0] - 1, q[1]), (q[0], q[1] + 1), (q[0], q[1] - 1)]
    while True:                               # 15 colours: fold the least used into its nearest
        use = {}
        for c in snap.values():
            if c:
                use[c] = use.get(c, 0) + 1
        if len(use) <= 15:
            break
        c = min(use, key=use.get); to = near(c, [k for k in use if k != c])
        snap = {k: (to if v == c else v) for k, v in snap.items()}
    pts = [k for k, v in snap.items() if v]
    x0, x1 = min(x for x, y in pts), max(x for x, y in pts); y1 = max(y for x, y in pts)
    big = {}
    for (x, y), c in snap.items():
        X, Y = x - x0 + (80 - (x1 - x0 + 1)) // 2, y - y1 + 79
        if c and 0 <= X < 80 and 0 <= Y < 80:
            big[X, Y] = c
    out = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    f = 80 / 64
    for y in range(64):
        for x in range(64):
            votes = {}
            for sy in range(int(y * f), min(80, int((y + 1) * f + 0.999))):
                wy = min((y + 1) * f, sy + 1) - max(y * f, sy)
                for sx in range(int(x * f), min(80, int((x + 1) * f + 0.999))):
                    wx = min((x + 1) * f, sx + 1) - max(x * f, sx)
                    c = big.get((sx, sy))
                    votes[c] = votes.get(c, 0) + wx * wy * (1.35 if c and sum(c) < 240 else 1.0)
            c = max(votes, key=votes.get)
            if c:
                out.putpixel((x, y), c + (255,))
    return out


# The Hisui story's trainer pictures, read back from the owner's images to the pixels they were drawn with and set in
# a 96x96 picture (the port's big pictures, feet at the bottom; past 15 colours an overlay holds the rest):
# - Adaman: adaman_irida_fronts.jpg (a JPEG at about 8.7x): each pixel the middle of its square, the gradient
#   backdrop cleared from the edges in. 43x96, as drawn.
# - Volo, at Celestic (his merchant's coat) and at Spear Pillar (his true self): volo_fronts.jpg (a video frame at
#   about 3.5x over a blurred backdrop, cleared from the edges in while neighbouring squares stay alike), 45x115 and
#   51x117 as drawn, shrunk to 96 tall (each pixel the colour most of its squares have, dark ones counted a little more)
# - Irida: irida_front.png (4x), as drawn.
def _grid_read(path, box, px_x, ex, px_y, ey):
    im = Image.open(path).convert('RGB'); p = im.load()
    X0, X1, Y0, Y1 = box
    i0, i1 = int((X0 - ex) / px_x), int((X1 - ex) / px_x); j0, j1 = int((Y0 - ey) / px_y), int((Y1 - ey) / px_y)
    small = {}
    for j in range(j1 - j0):
        for i in range(i1 - i0):
            cx, cy = ex + (i + i0 + 0.5) * px_x, ey + (j + j0 + 0.5) * px_y
            cs = [p[min(im.width - 1, max(0, int(cx) + a)), min(im.height - 1, max(0, int(cy) + b))]
                  for a in (-1, 0, 1) for b in (-1, 0, 1)]
            small[i, j] = tuple(sorted(c[k] for c in cs)[len(cs) // 2] for k in range(3))
    return small, i1 - i0, j1 - j0, (lambda i: p[int(ex + (i + i0 + 0.5) * px_x), 2])


def _clear_backdrop(small, nx, ny, is_backdrop):
    bg = set()
    st = [((i, j), None) for i in range(nx) for j in (0, ny - 1)] + [((i, j), None) for j in range(ny) for i in (0, nx - 1)]
    while st:
        q, frm = st.pop()
        if q in bg or not (0 <= q[0] < nx and 0 <= q[1] < ny) or not is_backdrop(q, frm):
            continue
        bg.add(q)
        st += [((q[0] + a, q[1] + b), q) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
    fig = {q: c for q, c in small.items() if q not in bg}
    xs = [x for x, y in fig]; ys = [y for x, y in fig]
    out = Image.new('RGBA', (max(xs) - min(xs) + 1, max(ys) - min(ys) + 1), (0, 0, 0, 0))
    for (x, y), c in fig.items():
        out.putpixel((x - min(xs), y - min(ys)), ((0, 0, 0) if sum(c) < (75 if len(fig) > 0 else 0) else c) + (255,))
    return out


def adaman_front():
    small, nx, ny, bgc = _grid_read(os.path.join(SRC, 'adaman_irida_fronts.jpg'), (100, 560, 0, 855), 8.7045, 0.0, 8.7045, 5.961)
    far = lambda a, b: sum(abs(u - v) for u, v in zip(a, b))
    return _clear_backdrop(small, nx, ny, lambda q, frm: far(small[q], bgc(q[0])) <= 60)


def volo_front(box):
    small, nx, ny, _ = _grid_read(os.path.join(SRC, 'volo_fronts.jpg'), box, 3.474, 3.387, 3.474, 3.387)
    far = lambda a, b: sum(abs(u - v) for u, v in zip(a, b))
    fig = _clear_backdrop(small, nx, ny, lambda q, frm: sum(small[q]) >= 110 and (frm is None or far(small[q], small[frm]) <= 30))
    return _shrink_to(fig, 96)


def _shrink_to(im, H):
    f = im.height / H; W = round(im.width / f)
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0)); p = im.load()
    for y in range(H):
        for x in range(W):
            votes = {}
            for sy in range(int(y * f), min(im.height, int((y + 1) * f + 0.999))):
                wy = min((y + 1) * f, sy + 1) - max(y * f, sy)
                for sx in range(int(x * f), min(im.width, int((x + 1) * f + 0.999))):
                    wx = min((x + 1) * f, sx + 1) - max(x * f, sx)
                    c = p[sx, sy][:3] if p[sx, sy][3] else None
                    votes[c] = votes.get(c, 0) + wx * wy * (1.35 if c and sum(c) < 240 else 1.0)
            c = max(votes, key=votes.get)
            if c:
                out.putpixel((x, y), c + (255,))
    return out


def irida_front():
    im = Image.open(os.path.join(SRC, 'irida_front.png')).convert('RGBA')
    im = im.resize((im.width // 4, im.height // 4), Image.NEAREST)
    return im.crop(im.getbbox())


def _in_96(fig):
    """fig in a 96x96 picture, feet at the bottom, its colours cut to 30 (a JPEG's read-back has a few near twins
    of each)."""
    rgb = Image.new('RGB', fig.size, (255, 0, 255)); rgb.paste(fig.convert('RGB'), (0, 0), fig)
    q = rgb.quantize(30, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).convert('RGB')
    fig = fig.copy(); fp = fig.load()
    for y in range(fig.height):
        for x in range(fig.width):
            if fp[x, y][3]:
                fp[x, y] = q.getpixel((x, y)) + (255,)
    out = Image.new('RGBA', (96, 96), (0, 0, 0, 0))
    out.alpha_composite(fig, ((96 - fig.width) // 2, 96 - fig.height))
    return out


# Kitakami's fronts (the Ogerpon and Terapagos stories): kitakami_blueberry_fronts.png, given by the owner (artist not
# marked), a clean 7.53x upscale; read back to its own pixels and kept at that size (about 70 tall)
def kitakami_front(box):
    from collections import Counter
    small, nx, ny, _ = _grid_read(os.path.join(SRC, 'kitakami_blueberry_fronts.png'), box, 7.53, 0.0, 7.53, 0.0)
    back = {c for c, n in Counter(small.values()).most_common(3) if sum(c) > 600}   # the white and the circle
    return _clear_backdrop(small, nx, ny, lambda q, frm: small[q] in back)


HISUI_FRONTS = {'volo': lambda: volo_front((60, 260, 60, 490)), 'volo_true': lambda: volo_front((290, 520, 60, 490)),
                'adaman': adaman_front, 'irida': irida_front,
                'perrin': lambda: kitakami_front((200, 640, 130, 720)),
                'carmine': lambda: kitakami_front((850, 1240, 130, 720)),
                'kieran': lambda: kitakami_front((1410, 1830, 130, 720))}
SIDE_PICS = list(HISUI_FRONTS) + ['warden_ingo']       # TRAINER_PIC_PW_SIDE_<NAME>


def save_hisui_fronts():
    import big_pics
    os.makedirs(os.path.join(ROOT, TRAINER_DIR), exist_ok=True)
    for n, make in HISUI_FRONTS.items():
        big_pics.save_layered(_in_96(make()), os.path.join(ROOT, TRAINER_DIR, n + '.png'))


def register_trainers():
    import kalos_trainers as kt
    import big_pics
    kt.TAG = 'generated by tools/pokemon_world/side_story_gfx.py'
    put, camel = kt.put_block, kt.camel
    put('include/constants/trainers.h', ''.join(f'    TRAINER_PIC_PW_SIDE_{n.upper()},\n' for n in SIDE_PICS),
        '// END PW_PALDEA_GFX\n', 'PW_SIDE_GFX')
    data = table = ''
    for n in SIDE_PICS:
        sym, pal = f'gTrainerFrontPic_PwSide{camel(n)}', f'gTrainerPalette_PwSide{camel(n)}'
        for suf, s in (('', ''), ('_overlay', 'Overlay')):
            f = f'{TRAINER_DIR}{n}{suf}.png'
            if os.path.exists(os.path.join(ROOT, f)):
                data += (f'const u32 {sym}{s}[] = INCGFX_U32("{f}", ".4bpp.smol");\n'
                         f'const u16 {pal}{s}[] = INCGFX_U16("{f}", ".gbapal");\n')
        png = os.path.join(ROOT, TRAINER_DIR, n + '.png')
        front = (big_pics.front_entry(png, sym, pal) if Image.open(png).size == (96, 96)
                 else f'TRAINER_FRONT_PIC({sym}, {pal})')
        table += f'    [TRAINER_PIC_PW_SIDE_{n.upper()}] =\n    {{\n        .frontPic = {front},\n    }},\n'
    put('src/data/graphics/trainers.h', data, '// END PW_PALDEA_GFX PICS\n', 'PW_SIDE_GFX PICS')
    put('src/data/graphics/trainers.h', table, '// END PW_PALDEA_GFX TABLE\n', 'PW_SIDE_GFX TABLE')


def save_trainer(name, pic):
    cols = sorted({pic.getpixel((x, y))[:3] for x in range(64) for y in range(64) if pic.getpixel((x, y))[3]}, key=sum)
    pal = [pg.OW_BG] + cols + [(0, 0, 0)] * (15 - len(cols))
    im = Image.new('P', (64, 64), 0); im.putpalette([v for c in pal for v in c])
    for y in range(64):
        for x in range(64):
            c = pic.getpixel((x, y))
            if c[3]:
                im.putpixel((x, y), 1 + cols.index(c[:3]))
    os.makedirs(os.path.join(ROOT, TRAINER_DIR), exist_ok=True)
    im.save(os.path.join(ROOT, TRAINER_DIR, name + '.png'))

def warden_ingo():
    # the hat and sideburns from his Gen V warden sheet (warden_genv), every direction
    return boss(207, WARDEN_COAT, WARDEN_HEM, cells=warden_genv())


# his hat in Hisui (warden_ingo.jpg): faded charcoal, its band brownish
WARDEN_HAT = {(8, 24, 41): (9, 7, 10), (24, 49, 74): (37, 36, 41), (49, 65, 98): (71, 65, 76),
              (139, 57, 49): (130, 106, 101), (74, 32, 32): (71, 65, 76)}


def emmet():
    return boss(107, EMMET_COAT)


# AI Sada (the Paldea story, Part 3): her own hair from Mid117's Gen IV sheet (graphics/paldea_wip/source/
# sada_gen4_mid117.png: 3x4 cells of 22x32 on a 23x34 grid at (201, 203), rows down, left, right, up; the middle
# column standing) shrunk onto Hex Maniac (long hair, a long dress for the lab coat), recoloured: tan skin, the
# dress her white coat (open at the front, all coat from behind) over an orange top and skirt, brown boots.
SADA_SHEET = os.path.join(ROOT, 'graphics/paldea_wip/source/sada_gen4_mid117.png')
SADA_ROWS = {'down': 0, 'left': 1, 'up': 3}
SADA_HAIR = {(85, 66, 70), (115, 95, 100), (172, 152, 137), (244, 145, 105)}
SADA_CLIPS = {(244, 145, 105)}


def sada_cell(r):
    im = Image.open(SADA_SHEET).convert('RGBA')
    c = im.crop((201 + 23, 203 + r * 34, 223 + 23, 235 + r * 34))   # the standing (middle) column
    out = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    out.paste(c, (5, 0))
    return out


SADA_SKIN = {'1': (232, 187, 159), '2': (214, 160, 128), '3': (194, 142, 114), '4': (120, 72, 48)}
SADA_COAT = {'a': (172, 152, 137), '7': (209, 199, 200), '6': (255, 243, 232), '5': (255, 243, 232)}
SADA_TOP = {'9': (244, 145, 105), '8': (255, 190, 150), 'a': (190, 115, 93)}
SADA_BACK = {'9': (255, 243, 232), '8': (255, 243, 232), '6': (255, 243, 232), 'a': (172, 152, 137), '7': (209, 199, 200)}
SADA_BOOT = {'1': (172, 100, 70), '2': (172, 100, 70), '3': (140, 80, 56), '4': (96, 56, 40), 'd': (96, 56, 40),
        'c': (140, 80, 56)}


def sada_colour(d, x, y, k):
    if y >= 28 and k in SADA_BOOT:
        return SADA_BOOT[k]
    if k in SADA_SKIN:
        return SADA_SKIN[k]
    if 22 <= y <= 27 and k in set(SADA_COAT) | set(SADA_TOP):
        if d == 'up':                               # her back: all coat
            return SADA_BACK.get(k, SADA_COAT.get(k))
        coat = (x <= 5 or x >= 10) if d == 'down' else x >= 6   # the coat: open at the front / behind her
        if coat:
            return SADA_BACK.get(k, SADA_COAT.get(k))
        if k in SADA_TOP:
            return SADA_TOP[k]
        return SADA_COAT[k]
    return None


def sada():
    global SRC_SKIN, HEAD_ONLY, SHOWN_AS
    keep = SRC_SKIN, HEAD_ONLY, SHOWN_AS
    SRC_SKIN = {(232, 187, 159), (194, 142, 114)}
    HEAD_ONLY = SADA_CLIPS
    SHOWN_AS = {(85, 66, 70): (115, 95, 100), (115, 95, 100): (150, 130, 125)}   # her hair's shades as they read at Gen 3 size
    try:
        cells = {d: sada_cell(r) for d, r in SADA_ROWS.items()}
        return hair_transplant('hex_maniac', sada_colour, cells, SADA_HAIR, SADA_CLIPS, HEAD_SCALE, set('dc'), set('f'),
                               {'down': 24, 'up': 23, 'left': 24})
    finally:
        SRC_SKIN, HEAD_ONLY, SHOWN_AS = keep


# Adaman and Irida (Hisui): their hair from the owner's sheet (hisui_kitakami/adaman_irida_overworld.png, drawn at
# 2x: 16x24 cells, 4 walking columns, rows down, left, right, up; Adaman's columns 0-3, Irida's 4-7), cut at its own
# size (their heads are already a Gen 3 head's size), on Gen 3 bodies: Adaman on the Psychic's robe (his blue coat
# with its gold trim, dark trousers), Irida on the Lass's (her red top, white shorts and drape, blue anklets, red shoes)
CLANS_SHEET = os.path.join(SRC, 'adaman_irida_overworld.png')
CLANS_ROWS = {'down': 0, 'left': 1, 'up': 3}
ADAMAN_HAIR = {(69, 88, 160), (154, 158, 128), (50, 59, 115), (65, 114, 121), (32, 38, 76), (50, 82, 86),
               (98, 108, 94), (42, 50, 99), (181, 217, 226), (106, 127, 132)}
ADAMAN_SKIN = {(240, 192, 152), (248, 216, 184), (216, 152, 112)}
IRIDA_HAIR = {(173, 160, 110), (142, 130, 85), (223, 211, 153), (108, 99, 65), (190, 203, 161)}
IRIDA_BAND = {(229, 114, 136), (211, 35, 86), (100, 19, 41)}   # her red crest and headband
IRIDA_SKIN = {(248, 216, 184), (240, 192, 152), (216, 152, 112)}


def clans_cell(col, row):
    im = Image.open(CLANS_SHEET).convert('RGBA')
    im = im.resize((im.width // 2, im.height // 2), Image.NEAREST)      # back to its own pixels
    c = im.crop((col * 16, row * 24, col * 16 + 16, row * 24 + 24))
    out = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    out.paste(c, (8, 4))
    return out


def adaman_hair(d, x, y, c):
    """His hair: its colours down to the jaw, but not his eyes (a dark pixel between skin on both sides)."""
    if y > 4 + 12 or c not in ADAMAN_HAIR:
        return False
    return True


ADAMAN_COAT = {'5': (39, 75, 157), '6': (30, 54, 118), '9': (196, 157, 26), '8': (240, 210, 90), 'a': (22, 34, 53)}
ADAMAN_LEGS = {'3': (47, 46, 54), '4': (29, 29, 37), '6': (44, 77, 152), '7': (22, 34, 53)}


def adaman_colour(d, x, y, k):
    if y >= 27 and k in ADAMAN_LEGS:
        return ADAMAN_LEGS[k]
    if y >= 22 and k in ADAMAN_COAT:
        return ADAMAN_COAT[k]
    return None


def adaman():
    global SRC_SKIN
    keep = SRC_SKIN
    try:
        cells = {d: clans_cell(0, r) for d, r in CLANS_ROWS.items()}
        return hair_cut('psychic_m', adaman_colour, cells, adaman_hair, set(),
                        {'down': 'mid', 'up': 'mid', 'left': 'left'},
                        drop={'down': 3, 'up': 3, 'left': 3}, max_row=4 + 12, skin_src=ADAMAN_SKIN, body_row=22)
    finally:
        SRC_SKIN = keep


IRIDA_TOP = {'c': (211, 35, 86), 'e': (229, 114, 136), 'b': (211, 35, 86)}
IRIDA_SKIRT = {'5': (233, 232, 243), '6': (211, 35, 86), '7': (100, 19, 41)}
IRIDA_FEET = {'e': (165, 188, 205), 'c': (150, 165, 199), 'b': (165, 188, 205), 'd': (211, 35, 86)}


def irida_colour(d, x, y, k):
    if y >= 28 and k in IRIDA_FEET:
        return IRIDA_FEET[k]
    if 25 <= y <= 26 and k in IRIDA_SKIRT:
        return IRIDA_SKIRT[k]
    if 22 <= y <= 24 and k in IRIDA_TOP:
        return IRIDA_TOP[k]
    return None


def irida():
    cells = {d: clans_cell(4, r) for d, r in CLANS_ROWS.items()}
    frames = hair_cut('lass', irida_colour, cells, IRIDA_HAIR, IRIDA_BAND,
                      {'down': 'mid', 'up': 'mid', 'left': 'left'},
                      drop={'down': 1, 'up': 1, 'left': 1}, max_row=4 + 14, skin_src=IRIDA_SKIN, body_row=22)
    _, _, _, top = _frames('lass')
    for fi, fr in enumerate(frames):         # the Lass's long hair, where it hangs past her collar
        fp = fr.load(); f = fi if fi < 9 else (2, 7, 8)[fi - 9]
        y = 22 + top(f) - top(BASE[f])
        for x in range(16):
            if (x <= 2 or x >= 13) and fp[x, y][3] and fp[x, y][:3] == (8, 16, 32):
                fp[x, y] = (0, 0, 0, 0)
    return frames


# Kieran (the Ogerpon story): his hair from a Gen V-style sheet given by the owner (kieran_overworld.png: a 2x
# upscale of 16x24 cells, columns the walk frames, rows down, left, right, up), at its own size, on the Youngster's
# Gen 3 overworld (a boy's body in shorts) in his white jacket and dark shorts
KIERAN_SHEET = os.path.join(SRC, 'kieran_overworld.png')
KIERAN_HAIR = {(151, 63, 121), (98, 27, 96), (54, 17, 68), (38, 48, 73)}
KIERAN_BAND = {(234, 215, 51)}
KIERAN_SKIN = {(248, 192, 144), (216, 144, 112)}
KIERAN_TOP = {(232, 237, 240), (146, 165, 225)}


def kieran_cell(row):
    im = Image.open(KIERAN_SHEET).convert('RGBA')
    im = im.resize((im.width // 2, im.height // 2), Image.NEAREST)
    c = im.crop((0, row * 24, 16, row * 24 + 24))
    out = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    out.paste(c, (8, 4))
    return out


def kieran_hair(d, x, y, c):
    return y <= 4 + 15 and (c in KIERAN_HAIR or (c in KIERAN_BAND and y <= 4 + 6))


def kieran_colour(d, x, y, k):
    if y >= 22 and k in KIERAN_BODY_TOP:
        return KIERAN_BODY_TOP[k]
    if y >= 25 and k in KIERAN_BODY_LEGS:
        return KIERAN_BODY_LEGS[k]
    return None


def kieran():
    cells = {d: kieran_cell(r) for d, r in {'down': 0, 'left': 1, 'up': 3}.items()}
    return hair_cut(KIERAN_BASE, kieran_colour, cells, kieran_hair, set(),
                    {'down': 'mid', 'up': 'mid', 'left': 'left'},
                    drop={'down': 3, 'up': 3, 'left': 3}, max_row=4 + 15, skin_src=KIERAN_SKIN, body_row=22)


KIERAN_BASE = 'youngster'
KIERAN_BODY_TOP = {'8': (146, 165, 225), '9': (56, 56, 120)}          # the shirt's blue: his jacket's trim
KIERAN_BODY_LEGS = {'b': (56, 56, 120), 'c': (38, 48, 73), 'd': (20, 24, 40)}   # khaki shorts: dark blue



# N: the owner's Gen 3 style sheet (n_gen3.png, a 2x upscale). Its fourth row of cells (y 128-191) starts with the
# nine Gen 3 walk frames (down, up, left, two steps of each), used as they are, for N outside Unova.
# The bottom row is his battle back: five 80x80 frames (standing, then the throw); frames 1, 3, 4 and 5 become the
# four 64x64 frames of the multi-battle partner back, shrunk 80 -> 64 like Black 2's backs (bw/backpics.py).
N_SHEET = os.path.join(SRC, 'n_gen3.png')


def n_overworld():
    im = Image.open(N_SHEET).convert('RGBA')
    bg = im.getpixel((0, 0))
    frames = []
    for i in range(9):
        f = im.crop((32 * i, 128, 32 * i + 32, 192)).resize((16, 32), Image.NEAREST)
        f.putdata([(0, 0, 0, 0) if p == bg else p for p in f.getdata()])
        frames.append(f)
    out = frames
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]   # facing east: frames of their own


def _scale_80_64(src, pal):
    """80x80 -> 64x64 as bw/trainers.py scale_square does: each pixel takes the colour covering most of it, dark
    (outline) colours weighted up so outlines survive."""
    out = bytearray(64 * 64)
    f = 80 / 64
    for y in range(64):
        for x in range(64):
            votes = {}
            y0, y1, x0, x1 = y * f, (y + 1) * f, x * f, (x + 1) * f
            for sy in range(int(y0), min(80, int(y1 + 0.999))):
                wy = min(y1, sy + 1) - max(y0, sy)
                for sx in range(int(x0), min(80, int(x1 + 0.999))):
                    wx = min(x1, sx + 1) - max(x0, sx)
                    c = src[sy * 80 + sx]
                    dark = c and sum(v >> 3 for v in pal[c]) < 24
                    votes[c] = votes.get(c, 0) + wx * wy * (1.35 if dark else 1.0)
            out[y * 64 + x] = max(votes, key=votes.get)
    return bytes(out)


def save_n_back():
    im = Image.open(N_SHEET).convert('RGB')
    bg = im.getpixel((10, 470))
    cells = [im.crop((2 + 162 * i, 386, 162 + 162 * i, 546)).resize((80, 80), Image.NEAREST) for i in (0, 2, 3, 4)]
    cols = sorted({c for f in cells for c in f.getdata()} - {bg})
    assert len(cols) <= 15, len(cols)
    pal = [(144, 200, 144)] + [tuple(v & ~7 for v in c) for c in cols]
    out = Image.new('P', (64, 256), 0)
    out.putpalette([v for c in pal + [(0, 0, 0)] * (16 - len(pal)) for v in c])
    for k, f in enumerate(cells):
        idx = bytes(0 if c == bg else 1 + cols.index(c) for c in f.getdata())
        small = _scale_80_64(idx, pal)
        out.paste(Image.frombytes('P', (64, 64), small), (0, 64 * k))
    out.save(os.path.join(ROOT, 'graphics/trainers/back_pics/pw_shadow_n.png'))


CHARACTERS = {'carmine': carmine, 'perrin': perrin, 'volo': volo, 'ingo': ingo, 'emmet': emmet, 'warden_ingo': warden_ingo, 'sada': sada,
              'adaman': adaman, 'irida': irida, 'kieran': kieran, 'n': n_overworld}


def save(name, frames):
    cols, to = pg._fifteen(frames)
    pal = [pg.OW_BG] + cols + [(0, 0, 0)] * (15 - len(cols))
    sheet = Image.new('P', (16 * len(frames), 32), 0)
    sheet.putpalette([v for c in pal for v in c])
    sp = sheet.load()
    for i, fr in enumerate(frames):
        fp = fr.load()
        for y in range(32):
            for x in range(16):
                if fp[x, y][3] >= 128:
                    sp[i * 16 + x, y] = 1 + cols.index(to[fp[x, y][:3]])
    os.makedirs(os.path.join(ROOT, OW_DIR), exist_ok=True)
    sheet.save(os.path.join(ROOT, OW_DIR, name + '.png'))
    with open(os.path.join(ROOT, pg.OW_PAL_DIR, 'pw_side_%s.pal' % name), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))



GENV = {'warden_ingo_unova': warden_genv}     # Gen V-style sheets for Unova (32x32 frames, Emerald order)


def save_genv(name, frames):
    cols, to = pg._fifteen(frames)
    pal = [pg.OW_BG] + cols + [(0, 0, 0)] * (15 - len(cols))
    sheet = Image.new('P', (32 * len(frames), 32), 0)
    sheet.putpalette([v for c in pal for v in c])
    sp = sheet.load()
    for i, fr in enumerate(frames):
        fp = fr.load()
        for y in range(32):
            for x in range(32):
                if fp[x, y][3] >= 128:
                    sp[i * 32 + x, y] = 1 + cols.index(to[fp[x, y][:3]])
    os.makedirs(os.path.join(ROOT, OW_DIR), exist_ok=True)
    sheet.save(os.path.join(ROOT, OW_DIR, name + '.png'))
    with open(os.path.join(ROOT, pg.OW_PAL_DIR, 'pw_side_%s.pal' % name), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))

# Gen 3 overworlds the owner supplied for Unova characters met outside Unova (graphics/side_story_wip/source/
# gen3_ow_<name>.png): 4x4 sheets of 32x48 cells at 2x (rows down, left, right, up; columns stand, step, stand,
# step). Each 2x2 block is halved to one pixel (its commonest colour, the darker on a tie, so single touched-up
# outline pixels survive), the 16x24 cell set on the bottom of a 16x32 frame; the sheet's own right row is kept.
SUPPLIED = ['cheren', 'bianca', 'ghetsis', 'colress', 'juniper', 'plasma_grunt']


def supplied_frames(name):
    from collections import Counter
    im = Image.open(os.path.join(ROOT, 'graphics/side_story_wip/source/gen3_ow_%s.png' % name)).convert('RGBA')
    px = im.load()

    def cell(row, col):
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for y in range(24):
            for x in range(16):
                sx, sy = col * 32 + 2 * x, row * 48 + 2 * y
                block = [px[sx + i, sy + j] for j in (0, 1) for i in (0, 1)]
                block = [p if p[3] >= 128 else (0, 0, 0, 0) for p in block]
                cnt = Counter(block)
                top = max(cnt.values())
                fp[x, y + 8] = min((p for p in cnt if cnt[p] == top), key=lambda p: (p[3] == 0, sum(p[:3])))
        return fr
    D, L, R_, U_ = 0, 1, 2, 3
    order = [(D, 0), (U_, 0), (L, 0), (D, 1), (D, 3), (U_, 1), (U_, 3), (L, 1), (L, 3), (R_, 0), (R_, 1), (R_, 3)]
    return [cell(r, c) for r, c in order]


OW_PAL_TAG = 0x1FDF          # after the Paldean League's


def register():
    import kalos_trainers as kt
    kt.TAG = 'generated by tools/pokemon_world/side_story_gfx.py'
    put, camel = kt.put_block, kt.camel
    M = 'PW_SIDE_GFX'; L = 'PW_PALDEA_LEAGUE_GFX'; P = pg.OW_PAL_DIR
    names = list(CHARACTERS) + list(GENV) + SUPPLIED
    put('include/constants/event_objects.h', ''.join(f'    OBJ_EVENT_GFX_PW_SIDE_{n.upper()},\n' for n in names),
        f'// END {L} GFX_IDS\n', M + ' GFX_IDS')
    put('include/constants/event_objects.h',
        ''.join(f'#define OBJ_EVENT_PAL_TAG_PW_SIDE_{n.upper():<12} 0x{OW_PAL_TAG + i:04X}\n' for i, n in enumerate(names)),
        f'// END {L} PAL_TAGS\n', M + ' PAL_TAGS')
    put('src/data/object_events/object_event_graphics.h',
        ''.join(f'const u32 gObjectEventPic_PwSide{camel(n)}[] = INCGFX_U32("{OW_DIR}{n}.png", ".4bpp", '
                f'"-mwidth {4 if n in GENV else 2} -mheight 4");\n'
                f'const u16 gObjectEventPal_PwSide{camel(n)}[] = INCGFX_U16("{P}pw_side_{n}.pal", ".gbapal");\n'
                for n in names),
        f'// END {L}\n', M)
    big = lambda n: n in GENV
    put('src/data/object_events/object_event_pic_tables.h',
        ''.join(f'static const struct SpriteFrameImage sPicTable_PwSide{camel(n)}[] = {{\n'
                + ''.join(f'    overworld_frame(gObjectEventPic_PwSide{camel(n)}, {4 if big(n) else 2}, 4, {k}),\n'
                          for k in range(9 if big(n) else 12))
                + '};\n\n' for n in names),
        f'// END {L}\n', M)
    put('src/data/object_events/object_event_graphics_info.h',
        ''.join(f'const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSide{camel(n)} = {{\n'
                f'    .tileTag = TAG_NONE,\n    .paletteTag = OBJ_EVENT_PAL_TAG_PW_SIDE_{n.upper()},\n'
                f'    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,\n    .size = {512 if big(n) else 256},\n'
                f'    .width = {32 if big(n) else 16},\n'
                f'    .height = 32,\n    .paletteSlot = PALSLOT_NPC_SPECIAL,\n    .shadowSize = SHADOW_SIZE_M,\n'
                f'    .inanimate = FALSE,\n    .compressed = FALSE,\n    .tracks = TRACKS_FOOT,\n'
                + (f'    .oam = &gObjectEventBaseOam_32x32,\n    .subspriteTables = sOamTables_32x32,\n'
                   f'    .anims = sAnimTable_Standard,\n' if big(n) else
                   f'    .oam = &gObjectEventBaseOam_16x32,\n    .subspriteTables = sOamTables_16x32,\n'
                   f'    .anims = sAnimTable_PwPaldeaFacingEast,\n')
                + f'    .images = sPicTable_PwSide{camel(n)},\n}};\n\n'
                for n in names),
        f'// END {L}\n', M)
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSide{camel(n)};\n' for n in names),
        f'// END {L} EXTERNS\n', M + ' EXTERNS')
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'    [OBJ_EVENT_GFX_PW_SIDE_{n.upper()}] = &gObjectEventGraphicsInfo_PwSide{camel(n)},\n' for n in names),
        f'// END {L} POINTERS\n', M + ' POINTERS')
    put('src/event_object_movement.c',
        ''.join(f'    {{gObjectEventPal_PwSide{camel(n)}, OBJ_EVENT_PAL_TAG_PW_SIDE_{n.upper()}}},\n' for n in names),
        f'// END {L}\n', M)


if __name__ == '__main__':
    if '--preview' in sys.argv:
        d = sys.argv[sys.argv.index('--preview') + 1]
        for n, make in CHARACTERS.items():
            fr = make()
            cv = Image.new('RGBA', (16 * 12 * 6, 32 * 6), pg.OW_BG + (255,))
            for i, f in enumerate(fr):
                cv.alpha_composite(f.resize((96, 192), Image.NEAREST), (i * 96, 0))
            cv.convert('RGB').save(os.path.join(d, 'side_%s.png' % n))
        for n in SUPPLIED:
            fr = supplied_frames(n)
            cv = Image.new('RGBA', (16 * 12 * 6, 32 * 6), pg.OW_BG + (255,))
            for i, f in enumerate(fr):
                cv.alpha_composite(f.resize((96, 192), Image.NEAREST), (i * 96, 0))
            cv.convert('RGB').save(os.path.join(d, 'side_%s.png' % n))
    else:
        for n, make in CHARACTERS.items():
            save(n, make())
        for n, make in GENV.items():
            save_genv(n, make())
        for n in SUPPLIED:
            save(n, supplied_frames(n))
        save_trainer('warden_ingo', warden_trainer())
        save_hisui_fronts()
        save_n_back()
        register()
        register_trainers()
        register()
