"""Pokémon World: the Paldean League's pictures (Geeta's challenge, paldea_script/part4.py), from the owner's sprites.

Sources (graphics/paldea_wip/source/league/, credited in PROJECT_CREDITS.md):
  gym_leaders_fronts.png   the eight Gym Leaders' trainer sprites on cards (Katy, Brassius, Iono, Kofu / Larry,
                           Ryme, Tulip, Grusha), each enlarged about 2.485x with smoothing, on one shared
                           stained-glass backdrop with a gold swirl.
  gym_leaders_rhcks.jpg    RHcks's sheet (commissioned by Darklight177): each leader's nine 16x32 overworld frames.
  e4_geeta_teams.png       the Elite Four's and Geeta's trainer sprites beside their teams (about native size).
  rika_overworld.png, poppy_overworld.png   4x4 overworld sheets drawn twice size, like Nemona's.
  hassel_overworld.png     Hassel's Gen V-size overworld (his hair is redrawn on a Gen 3 body, see Hassel's below).
  geeta_rhcks.png          RHcks's Geeta sheet: her trainer sprite (top right panel) and overworld frames.

Fronts (graphics/trainers/front_pics/pw_paldea_<name>.png, 96x96, figure centred, feet on the bottom row,
15 colours plus a 15-colour overlay like Nemona's):
  Gym Leaders: the cards share one backdrop, so the backdrop is rebuilt per pixel from the cards (the median of
    the cards whose pixel there looks like backdrop: pale glass or gold swirl). A leader is every pixel that
    differs from it, holes the figure encloses filled; then the swirl and backdrop reaching in from outside are
    flooded away (the figures' outlines stop the flood) and loose pieces that are mostly swirl dropped. The art's
    pixel grid (2.485 card pixels a pixel, its phase from the figure's colour edges) is sampled at each cell's
    middle: the median of 3x3 points, dark points winning when 3 or more are dark (outlines stay whole). Then
    30 colours (median cut refined by k-means).
  Rika, Poppy, Hassel, Geeta: the chart's sprites, the white around them flooded from the edges, 30 colours;
  one taller than 96 rows (Hassel) is fitted to 96. Larry (Elite Four) is his Gym Leader picture.

Overworlds (graphics/object_events/pics/people/pw_paldea/<name>.png, twelve 16x32 frames as paldea_gfx.py's):
  Gym Leaders and Geeta: RHcks's nine frames (down, up, left, then two steps of each), the blue (or white)
  around them cleared, JPEG noise snapped to 15 colours shared by the nine (k-means); right is left mirrored.
  Rika, Poppy: halved, as Nemona's (paldea_gfx._sheet_frames).

Run: python3 tools/pokemon_world/paldea_league_gfx.py
"""
import math
import os
import sys
from collections import Counter
from PIL import Image

sys.path.insert(0, os.path.dirname(__file__))
import kalos_trainers as kt  # noqa: E402
import big_pics  # noqa: E402
import paldea_gfx as pg  # noqa: E402

ROOT = pg.ROOT
SRC = os.path.join(ROOT, 'graphics/paldea_wip/source/league/')
FRONT = pg.FRONT
PIC = 96
GYM = ['katy', 'brassius', 'iono', 'kofu', 'larry', 'ryme', 'tulip', 'grusha']
E4 = ['rika', 'poppy', 'hassel']        # Larry's Elite Four picture is his Gym Leader one
FRONT_NAMES = GYM + E4 + ['geeta']
OW_NAMES = GYM + ['rika', 'poppy', 'hassel', 'geeta']
OW_PAL_TAG = 0x1FD3


def _d(a, b):
    return sum(abs(p - q) for p, q in zip(a, b))


def _d2(a, b):
    return sum((p - q) ** 2 for p, q in zip(a, b))


def _kmeans(cols, n):
    row = Image.new('RGB', (len(cols), 1)); row.putdata(cols)
    pp = row.quantize(n, method=Image.Quantize.MEDIANCUT).getpalette()
    pal = [tuple(pp[3 * i:3 * i + 3]) for i in range(n)]
    for _ in range(10):
        acc = [[0, 0, 0, 0] for _ in pal]
        for c in cols:
            a = acc[min(range(n), key=lambda i: _d2(c, pal[i]))]
            a[0] += c[0]; a[1] += c[1]; a[2] += c[2]; a[3] += 1
        pal = [tuple(round(a[i] / a[3]) for i in range(3)) if a[3] else pal[k] for k, a in enumerate(acc)]
    # a few pixels of a colour unlike the rest (a Poke Ball's red) keep it: while some colour is far from every
    # palette colour, it replaces the palette colour whose loss costs least
    for _ in range(4):
        far = max(set(cols), key=lambda c: min(_d2(c, q) for q in pal))
        if min(_d2(far, q) for q in pal) < 2500:
            break
        use = Counter(min(range(n), key=lambda i: _d2(c, pal[i])) for c in cols)

        def cost(i):
            rest = pal[:i] + pal[i + 1:]
            return sum(min(_d2(c, q) for q in rest) - _d2(c, pal[i]) for c in set(cols)
                       if min(range(n), key=lambda k: _d2(c, pal[k])) == i) * (use[i] / max(1, use[i]))
        pal[min(range(n), key=cost)] = far
    return pal


def _snap(ims, n):
    """The images' colours, n of them shared by all (k-means), in place."""
    cols = [p[:3] for im in ims for p in im.get_flattened_data() if p[3] >= 128]
    pal = _kmeans(cols, n); memo = {}
    for im in ims:
        px = im.load()
        for y in range(im.height):
            for x in range(im.width):
                p = px[x, y]
                if p[3] < 128:
                    px[x, y] = (0, 0, 0, 0); continue
                if p[:3] not in memo:
                    memo[p[:3]] = min(pal, key=lambda c: _d2(c, p[:3]))
                px[x, y] = memo[p[:3]] + (255,)
    return ims


def _flood(seeds, ok, w, h):
    out = set(); st = list(seeds)
    while st:
        p = st.pop()
        if p in out or not (0 <= p[0] < w and 0 <= p[1] < h) or not ok(p):
            continue
        out.add(p); st += [(p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)]
    return out


def _edges(w, h):
    return [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]


def _components(cells):
    comps = []; seen = set()
    for s in cells:
        if s in seen:
            continue
        comp = []; st = [s]
        while st:
            p = st.pop()
            if p in seen or p not in cells:
                continue
            seen.add(p); comp.append(p)
            st += [(p[0] + a, p[1] + b) for a in (-1, 0, 1) for b in (-1, 0, 1)]
        comps.append(comp)
    return sorted(comps, key=len, reverse=True)


# ---- Gym Leader fronts, from the cards ----------------------------------------------------------------------
CARD = 214                      # the inside of a card's gold frame
CARD_AT = [(x0 + 8, y0 + 8) for y0 in (213, 462) for x0 in (21, 270, 520, 769)]
CARD_SCALE = 2.485


def _looks_backdrop(k):
    r, g, b = k
    return (min(k) >= 200 and max(k) - min(k) < 40) or (r > 185 and 125 < g < 215 and b < 150 and 15 <= r - g <= 90)


def _swirl(k):
    r, g, b = k
    return r > 195 and g > 175 and b < 180 and r - b > 55 and -4 <= r - g <= 40


def gym_fronts():
    im = Image.open(SRC + 'gym_leaders_fronts.png').convert('RGB'); px = im.load()
    W = CARD

    def get(c, dx, dy, x, y):
        return px[CARD_AT[c][0] + dx + x, CARD_AT[c][1] + dy + y]
    off = [(0, 0)]
    for c in range(1, 8):
        off.append(max(((sum(1 for y in range(0, W, 2) for x in range(0, W, 2)
                             if _d(get(0, 0, 0, x, y), get(c, dx, dy, x, y)) < 24), dx, dy)
                        for dx in range(-3, 4) for dy in range(-3, 4)))[1:])
    bg = {}
    for y in range(W):
        for x in range(W):
            cs = sorted((k for k in (get(c, *off[c], x, y) for c in range(8)) if _looks_backdrop(k)), key=sum)
            if cs:
                bg[(x, y)] = cs[len(cs) // 2]
    out = {}
    for c, name in enumerate(GYM):
        raw = {(x, y): get(c, *off[c], x, y) for y in range(W) for x in range(W)}
        fg = {p for p in raw if p not in bg or _d(raw[p], bg[p]) > 48}
        comps = _components(fg)
        fg = set(comps[0]) | {p for cm in comps[1:] if len(cm) >= 30 for p in cm}
        outside = _flood(_edges(W, W), lambda p: p not in fg, W, W)
        fg = {p for p in raw if p not in outside}
        bgl = lambda p: (p in bg and _d(raw[p], bg[p]) <= 30) or _swirl(raw[p])  # noqa: E731
        outside = _flood(_edges(W, W), lambda p: p not in fg or bgl(p), W, W)
        fg = {p for p in raw if p not in outside}
        keep = [cm for cm in _components(fg) if sum(_swirl(raw[q]) for q in cm) < len(cm) * 0.4]
        fg = set(keep[0]) | {p for cm in keep[1:] if len(cm) >= 40 for p in cm}

        def phase(axis):
            e = []
            for (x, y) in fg:
                q = (x + 1, y) if axis == 0 else (x, y + 1)
                if q in raw and _d(raw[(x, y)], raw[q]) > 90:
                    e.append((x if axis == 0 else y) + 0.5)
            cx = sum(math.cos(2 * math.pi * v / CARD_SCALE) for v in e)
            cy = sum(math.sin(2 * math.pi * v / CARD_SCALE) for v in e)
            return (math.atan2(cy, cx) / (2 * math.pi) * CARD_SCALE) % CARD_SCALE
        ox, oy = phase(0), phase(1)
        n = int((W - max(ox, oy)) / CARD_SCALE)
        f = Image.new('RGBA', (n, n), (0, 0, 0, 0)); fp = f.load()
        for j in range(n):
            for i in range(n):
                cx, cy = ox + (i + 0.5) * CARD_SCALE, oy + (j + 0.5) * CARD_SCALE
                inside = [p for p in ((int(cx + a), int(cy + b)) for a in (-0.5, 0, 0.5) for b in (-0.5, 0, 0.5))
                          if p in fg]
                if len(inside) < 5:
                    continue
                cols = [raw[p] for p in inside]
                dark = [k for k in cols if sum(k) < 150]
                if len(dark) >= 3:
                    cols = dark
                fp[i, j] = tuple(sorted(k[t] for k in cols)[len(cols) // 2] for t in range(3)) + (255,)
        out[name] = _snap([f.crop(f.getbbox())], 30)[0]
    return out


# ---- the chart's Elite Four, Geeta's sheet ------------------------------------------------------------------
CHART_CELLS = {'rika': (0, 115), 'poppy': (156, 261), 'hassel': (467, 593), 'geeta': (622, 740)}   # inside the
CHART_X = (2, 89)                       # chart's grid lines, above the name labels
GEETA_FRONT = (261, 91, 325, 155)   # inside the panel's border lines (the sheet's background is transparent)


def _clear_white(im, tol=235):
    px = im.load(); w, h = im.size
    out = _flood(_edges(w, h), lambda p: px[p][3] < 128 or min(px[p][:3]) >= tol, w, h)
    for p in out:
        px[p] = (0, 0, 0, 0)
    cells = {(x, y) for y in range(h) for x in range(w) if px[x, y][3] >= 128}
    comps = _components(cells)
    near = {(x + a, y + b) for x, y in comps[0] for a in range(-4, 5) for b in range(-4, 5)}
    keep = set(comps[0]) | {p for cm in comps[1:] if len(cm) >= 6 and near & set(cm) for p in cm}   # a held ball
    for p in cells - keep:
        px[p] = (0, 0, 0, 0)
    return im.crop(im.getbbox())


def chart_front(name):
    im = Image.open(SRC + 'e4_geeta_teams.png').convert('RGBA')
    a, b = CHART_CELLS[name]
    f = _clear_white(im.crop((CHART_X[0], a, CHART_X[1], b)))
    if f.height > PIC:      # taller than the port's 96x96 pictures (Hassel, 108 rows): fitted to 96 rows
        f = f.resize((round(f.width * PIC / f.height), PIC), Image.LANCZOS)
        px = f.load()
        for y in range(f.height):
            for x in range(f.width):
                px[x, y] = px[x, y][:3] + ((255,) if px[x, y][3] >= 128 else (0,))
    return _snap([f], 30)[0]


def geeta_front():
    return _clear_white(Image.open(SRC + 'geeta_rhcks.png').convert('RGBA').crop(GEETA_FRONT))


def save_front(name, fig):
    assert fig.width <= PIC and fig.height <= PIC, (name, fig.size)
    fr = Image.new('RGBA', (PIC, PIC), (0, 0, 0, 0))
    fr.alpha_composite(fig, ((PIC - fig.width) // 2, PIC - fig.height))
    merged = big_pics.save_layered(fr, FRONT + 'pw_paldea_%s.png' % name)
    print(name, fig.size, 'joined' if merged else '', merged or '')


# ---- overworlds ----------------------------------------------------------------------------------------------
RHCKS_X = [19, 175, 331, 487]
RHCKS_Y = [81, 236]
GEETA_OW = (1, 156)           # her sheet's first strip, inside its border: nine 16-wide frames, 32 rows


def _nine_to_twelve(fr):
    return fr + [f.transpose(Image.FLIP_LEFT_RIGHT) for f in (fr[2], fr[7], fr[8])]


def gym_overworld(k):
    j = Image.open(SRC + 'gym_leaders_rhcks.jpg').convert('RGB')
    x0, y0 = RHCKS_X[k % 4], RHCKS_Y[k // 4]
    bgc = Counter(j.getpixel((x, y)) for x in range(x0, x0 + 144) for y in (y0, y0 + 1, y0 + 30, y0 + 31)).most_common(1)[0][0]
    frames = []
    for f in range(9):
        fr = j.crop((x0 + 16 * f, y0, x0 + 16 * f + 16, y0 + 32)).convert('RGBA'); fp = fr.load()
        for y in range(32):
            for x in range(16):
                c = fp[x, y][:3]
                if _d2(c, bgc) < 2200 or (c[2] > 200 and c[2] - c[0] > 90 and c[1] > 140):
                    fp[x, y] = (0, 0, 0, 0)
        frames.append(fr)
    return _nine_to_twelve(_snap(frames, 15))


def geeta_overworld():
    g = Image.open(SRC + 'geeta_rhcks.png').convert('RGBA')
    frames = []
    for f in range(9):
        fr = g.crop((GEETA_OW[0] + 16 * f, GEETA_OW[1], GEETA_OW[0] + 16 * f + 16, GEETA_OW[1] + 32)); fp = fr.load()
        for p in _flood(_edges(16, 32), lambda p: fp[p][3] < 128 or min(fp[p][:3]) >= 235, 16, 32):
            fp[p] = (0, 0, 0, 0)
        frames.append(fr)
    return _nine_to_twelve(frames)


def sheet_overworld(name):
    old = pg.SRC
    pg.SRC = SRC
    try:
        return pg._sheet_frames(name)
    finally:
        pg.SRC = old


def save_overworld(name, frames):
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
    os.makedirs(os.path.join(ROOT, pg.OW_DIR), exist_ok=True)
    sheet.save(os.path.join(ROOT, pg.OW_DIR, name + '.png'))
    with open(os.path.join(ROOT, pg.OW_PAL_DIR, 'pw_paldea_%s.pal' % name), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))


# ---- Hassel's overworld: his hair on a Gen 3 body -------------------------------------------------------------
# His only overworld (hassel_overworld.png) is Gen V size (24x33 cells), so, as with Arven, a real Gen 3 sprite is
# the base: Steven's (a jacket and tie, Hassel's build), its own pixels recoloured in Hassel's colours (sampled
# from his sheet): the grey hair gold, the black jacket dark green, the trousers charcoal, the magenta tie red.
# Then the parts that make him Hassel, redrawn at Steven's head size: the ponytail tied on top (front and back)
# and sticking out behind (side). The right-facing frames are the left ones mirrored.
HASSEL_HAIR = {'b': (224, 208, 112), 'c': (192, 160, 16), 'd': (136, 112, 24)}   # Steven's hair shades -> gold
HASSEL_OUTLINE = (80, 64, 8)
HASSEL_JACKET = {'f': (28, 45, 29), 'd': (44, 66, 46), 'c': (92, 114, 94)}
HASSEL_TROUSERS = {'f': (48, 48, 48), 'd': (88, 88, 88), 'c': (112, 112, 112)}
HASSEL_TIE = {'8': (220, 80, 80), '9': (180, 32, 42), 'a': (115, 23, 45)}
HASSEL_INK = {'O': HASSEL_OUTLINE, 'H': HASSEL_HAIR['b'], 'G': HASSEL_HAIR['c'], 'S': HASSEL_HAIR['d']}
# per direction: pieces of (first row, rows), in the standing frame's rows; '.' keeps the pixel
HASSEL_ART = {
    'down': [(7, ["......OOO.......",          # the ponytail tied on top
                  ".....OHGSO......",
                  ".....OGGSO......"]),
             (19, [".OS..........SO.",         # and his hair down past the jaw on both sides
                   ".OGS........SGO.",
                   "..OS........SO.."])],
    'up': [(7, [".......OOO......",
                "......OHGSO.....",
                "......OGGSO....."]),
           (20, ["...OSGGGGGGSO...",            # down to the shoulders at the back
                 "....OSSSSSSO...."])],
    'left': [(9, ["..............O.",           # the ponytail sticking out behind
                  "............OOHO",
                  "...........OGGSO",
                  "............OSO.",
                  "............O..."])],
}


def hassel_overworld():
    st = Image.open(os.path.join(ROOT, 'graphics/object_events/pics/people/steven.png'))
    px = st.load(); pal = st.getpalette()
    rgb = lambda i: tuple(pal[3 * i:3 * i + 3])  # noqa: E731

    def top(f):
        return next(y for y in range(32) if any(px[f * 16 + x, y] for x in range(16)))

    def collar(f):
        t = top(f)
        return next((y for y in range(t + 8, 32) if sum(px[f * 16 + x, y] == 15 for x in range(16)) >= 2), t + 11)
    base = {0: 0, 1: 1, 2: 2, 3: 0, 4: 0, 5: 1, 6: 1, 7: 2, 8: 2}
    dirs = {0: 'down', 1: 'up', 2: 'left', 3: 'down', 4: 'down', 5: 'up', 6: 'up', 7: 'left', 8: 'left'}
    out = []
    for f in range(9):
        col = collar(f)
        bot = max(y for y in range(32) if any(px[f * 16 + x, y] for x in range(16)))
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0)); fp = fr.load()
        for y in range(32):
            for x in range(16):
                i = px[f * 16 + x, y]
                if not i:
                    continue
                k = '%x' % i; c = rgb(i)
                if y < col and k in HASSEL_HAIR:
                    c = HASSEL_HAIR[k]
                elif y >= col and k in HASSEL_TIE:
                    c = HASSEL_TIE[k]
                elif y >= col and y < bot - 3 and k in HASSEL_JACKET:
                    c = HASSEL_JACKET[k]
                elif y >= bot - 3 and y < bot and k in HASSEL_TROUSERS:
                    c = HASSEL_TROUSERS[k]
                fp[x, y] = c + (255,)
        sh = top(f) - top(base[f])
        for y0, art in HASSEL_ART[dirs[f]]:
            for ty, row in enumerate(art):
                for x, ch in enumerate(row):
                    if ch != '.' and 0 <= y0 + sh + ty < 32:
                        fp[x, y0 + sh + ty] = HASSEL_INK[ch] + (255,)
        out.append(fr)
    return _nine_to_twelve(out)


# ---- registration ----------------------------------------------------------------------------------------------
def register():
    kt.TAG = 'generated by tools/pokemon_world/paldea_league_gfx.py'
    put, camel = kt.put_block, kt.camel
    M = 'PW_PALDEA_LEAGUE_GFX'
    put('include/constants/trainers.h', ''.join(f'    TRAINER_PIC_PW_PALDEA_{n.upper()},\n' for n in FRONT_NAMES),
        '// END PW_PALDEA_GFX\n', M)
    data = ''
    for n in FRONT_NAMES:
        for suf, sym in (('', ''), ('_overlay', 'Overlay')):
            f = f'graphics/trainers/front_pics/pw_paldea_{n}{suf}.png'
            if os.path.exists(os.path.join(ROOT, f)):
                data += (f'const u32 gTrainerFrontPic_PwPaldea{camel(n)}{sym}[] = INCGFX_U32("{f}", ".4bpp.smol");\n'
                         f'const u16 gTrainerPalette_PwPaldea{camel(n)}{sym}[] = INCGFX_U16("{f}", ".gbapal");\n')
    put('src/data/graphics/trainers.h', data, '// END PW_PALDEA_GFX PICS\n', M + ' PICS')
    put('src/data/graphics/trainers.h',
        ''.join(f'    [TRAINER_PIC_PW_PALDEA_{n.upper()}] =\n    {{\n        .frontPic = '
                + big_pics.front_entry(FRONT + f'pw_paldea_{n}.png', f'gTrainerFrontPic_PwPaldea{camel(n)}',
                                       f'gTrainerPalette_PwPaldea{camel(n)}') + ',\n    },\n'
                for n in FRONT_NAMES),
        '// END PW_PALDEA_GFX TABLE\n', M + ' TABLE')
    D = pg.OW_DIR; P = pg.OW_PAL_DIR
    put('include/constants/event_objects.h', ''.join(f'    OBJ_EVENT_GFX_PW_PALDEA_{n.upper()},\n' for n in OW_NAMES),
        '// END PW_PALDEA_GFX GFX_IDS\n', M + ' GFX_IDS')
    put('include/constants/event_objects.h',
        ''.join(f'#define OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper():<12} 0x{OW_PAL_TAG + i:04X}\n'
                for i, n in enumerate(OW_NAMES)),
        '// END PW_PALDEA_GFX PAL_TAGS\n', M + ' PAL_TAGS')
    put('src/data/object_events/object_event_graphics.h',
        ''.join(f'const u32 gObjectEventPic_PwPaldea{camel(n)}[] = INCGFX_U32("{D}{n}.png", ".4bpp", '
                f'"-mwidth 2 -mheight 4");\n'
                f'const u16 gObjectEventPal_PwPaldea{camel(n)}[] = INCGFX_U16("{P}pw_paldea_{n}.pal", ".gbapal");\n'
                for n in OW_NAMES),
        '// END PW_PALDEA_GFX\n', M)
    put('src/data/object_events/object_event_pic_tables.h',
        ''.join(f'static const struct SpriteFrameImage sPicTable_PwPaldea{camel(n)}[] = {{\n'
                + ''.join(f'    overworld_frame(gObjectEventPic_PwPaldea{camel(n)}, 2, 4, {k}),\n' for k in range(12))
                + '};\n\n' for n in OW_NAMES),
        '// END PW_PALDEA_GFX\n', M)
    put('src/data/object_events/object_event_graphics_info.h',
        ''.join(f'const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaldea{camel(n)} = {{\n'
                f'    .tileTag = TAG_NONE,\n    .paletteTag = OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper()},\n'
                f'    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,\n    .size = 256,\n    .width = 16,\n'
                f'    .height = 32,\n    .paletteSlot = PALSLOT_NPC_SPECIAL,\n    .shadowSize = SHADOW_SIZE_M,\n'
                f'    .inanimate = FALSE,\n    .compressed = FALSE,\n    .tracks = TRACKS_FOOT,\n'
                f'    .oam = &gObjectEventBaseOam_16x32,\n    .subspriteTables = sOamTables_16x32,\n'
                f'    .anims = sAnimTable_PwPaldeaFacingEast,\n    .images = sPicTable_PwPaldea{camel(n)},\n}};\n\n'
                for n in OW_NAMES),
        '// END PW_PALDEA_GFX\n', M)
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaldea{camel(n)};\n'
                for n in OW_NAMES),
        '// END PW_PALDEA_GFX EXTERNS\n', M + ' EXTERNS')
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'    [OBJ_EVENT_GFX_PW_PALDEA_{n.upper()}] = &gObjectEventGraphicsInfo_PwPaldea{camel(n)},\n'
                for n in OW_NAMES),
        '// END PW_PALDEA_GFX POINTERS\n', M + ' POINTERS')
    put('src/event_object_movement.c',
        ''.join(f'    {{gObjectEventPal_PwPaldea{camel(n)}, OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper()}}},\n'
                for n in OW_NAMES),
        '// END PW_PALDEA_GFX\n', M)


def all_fronts():
    figs = gym_fronts()
    for n in E4:
        figs[n] = chart_front(n)
    figs['geeta'] = chart_front('geeta')
    return figs


def all_overworlds():
    ows = {n: gym_overworld(k) for k, n in enumerate(GYM)}
    for n in ('rika', 'poppy'):
        ows[n] = sheet_overworld(n)
    ows['hassel'] = hassel_overworld()
    ows['geeta'] = geeta_overworld()
    return ows


if __name__ == '__main__':
    for n, fig in all_fronts().items():
        save_front(n, fig)
    for n, fr in all_overworlds().items():
        save_overworld(n, fr)
    if '--no-register' not in sys.argv:
        register()
