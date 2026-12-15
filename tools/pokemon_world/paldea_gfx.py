"""Pokémon World: the Paldea story's trainer pictures (Nemona, Penny, Professor Sada, Arven), from the owner's sprites.

The sprites (graphics/paldea_wip/source, credited in PROJECT_CREDITS.md) are already pixel art at Gen 4's size,
about 80 rows tall, so they are used pixel for pixel: no shrinking, cropping or recolouring.
  nemona_front.png, penny_front.png   160x160, drawn twice size: halved (each 2x2 block is one pixel);
                                      Penny's and Arven's "HORO" mark, apart from the figure, is left out.
  arven_front_gen4.png                384x160, drawn twice size, his two outfits: halved, the orange one (right).
  sada_gen4_mid117.png                Mid117's sheet; her trainer sprite is the small one in the lower left
                                      (SADA_BOX), on white: the white joined to the box's edges is cleared.
Each is saved 96x96 (the port's big trainer pictures, TRAINER_FRONT_PIC_BIG), the figure centred with its feet
on the bottom row. A picture holds 15 colours; the colours past the 15 most used go in a second picture, an
overlay drawn over the first (pw_paldea_<name>_overlay.png). Past 30, only near twins (NEAR) are joined
(Nemona's 32: two whites 8 apart, and a skin shade on 5 pixels 16 from its neighbour).

Their back sprites and overworlds are described with their code below.

Also registers them: TRAINER_PIC_PW_PALDEA_<NAME> (include/constants/trainers.h) and their entries in
src/data/graphics/trainers.h.

Run: python3 tools/pokemon_world/paldea_gfx.py [--no-backs]
"""
import os
import sys
from PIL import Image
from collections import Counter

sys.path.insert(0, os.path.dirname(__file__))
import new_design_pics as ndp  # noqa: E402
import kalos_trainers as kt  # noqa: E402
import big_pics  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SRC = os.path.join(ROOT, 'graphics/paldea_wip/source/')
FRONT = os.path.join(ROOT, 'graphics/trainers/front_pics/')
PIC = 96
SADA_BOX = (40, 205, 160, 320)   # the sheet's small trainer sprite, below the panel's border line
NEAR = 24                        # the most a joined colour may differ from its twin, per channel


def _largest(im):
    """The largest 8-connected opaque shape (the figure), everything else cleared."""
    px = im.load(); w, h = im.size; seen = set(); best = []
    for y in range(h):
        for x in range(w):
            if px[x, y][3] >= 128 and (x, y) not in seen:
                st = [(x, y)]; seen.add((x, y)); pts = []
                while st:
                    a, b = st.pop(); pts.append((a, b))
                    for u in (a - 1, a, a + 1):
                        for v in (b - 1, b, b + 1):
                            if 0 <= u < w and 0 <= v < h and (u, v) not in seen and px[u, v][3] >= 128:
                                seen.add((u, v)); st.append((u, v))
                if len(pts) > len(best):
                    best = pts
    out = Image.new('RGBA', im.size, (0, 0, 0, 0)); op = out.load()
    for x, y in best:
        op[x, y] = px[x, y]
    return out.crop(out.getbbox())


def _clear_white(im):
    px = im.load(); w, h = im.size
    st = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    seen = set()
    while st:
        x, y = st.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h):
            continue
        seen.add((x, y))
        p = px[x, y]
        if p[3] >= 128 and not (p[0] > 245 and p[1] > 245 and p[2] > 245):
            continue
        px[x, y] = (0, 0, 0, 0)
        st += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return im


def figure(name):
    if name == 'sada':
        im = Image.open(SRC + 'sada_gen4_mid117.png').convert('RGBA').crop(SADA_BOX)
        return _largest(_clear_white(im))
    if name == 'arven':   # two outfits side by side: the orange (Scarlet's, like Nemona's), on the right
        im = Image.open(SRC + 'arven_front_gen4.png').convert('RGBA')
        im = im.resize((im.width // 2, im.height // 2), Image.NEAREST)
        return _largest(im.crop((im.width // 2, 0, im.width, im.height)))
    im = Image.open(SRC + name + '_front.png').convert('RGBA')
    return _largest(im.resize((im.width // 2, im.height // 2), Image.NEAREST))


def save(name):
    fig = figure(name)
    assert fig.width <= PIC and fig.height <= PIC, (name, fig.size)
    fr = Image.new('RGBA', (PIC, PIC), (0, 0, 0, 0))
    fr.alpha_composite(fig, ((PIC - fig.width) // 2, PIC - fig.height))
    merged = big_pics.save_layered(fr, FRONT + 'pw_paldea_%s.png' % name, NEAR)
    if merged:
        print(name, 'near twins joined:', merged)
    print(name, fig.size)
    return fig.height


# ---------------------------------------------------------------------------------------------
# Back sprites (the owner's sheets, source/<name>_back.png: five HD frames side by side on black, the throw, in the
# same five poses as the Scarlet/Violet players' backs, juliana_sv/florian_sv). Made at those backs' size and crop:
# head and shoulders large, the lower body cut at the frame's bottom edge.
#   1. The black background is cleared by a flood from the edges only (black hair and leggings stay) and each
#      figure is cut out along its own outline (a hand or ponytail reaching into the next fifth stays with it).
#   2. One scale per character (BACK_SCALE), one placement for all five frames: lined up on the median top of the
#      five (a kick or a raised arm doesn't push the rest down). A frame that would leave the 64x64 frame is moved
#      back in: its front (the throwing arm, the ball) and top are always whole; in a pose wider than the frame
#      the very back (a ponytail's tip, a bag's edge) meets the left edge.
#   3. Each sprite pixel samples 6x6 points of the art: mostly dark -> the dark lines' colour (outlines stay crisp);
#      mostly skin with a few dark points -> dark too (an eye, a mouth, glasses' rims aren't averaged away);
#      else the average of the rest.
#   4. 15 colours shared by the five frames (median cut, k-means refined), a dark outline where the figure meets
#      the background, as the GBA backs have.
#   5. The faces touched up by hand (BACK_FACES): Nemona's eyes and profile, Penny's round glasses, Arven's face in
#      a skin of its own (his skin and hair are one colour in the sheet) with an eye and brow.
# Written to graphics/trainers/back_pics/pw_paldea_<name>.png (96x480: five 96x96 frames for sBackAnims_Kanto,
# TRAINER_BACK_PIC_BIG).
BACK_OUT = os.path.join(ROOT, 'graphics/trainers/back_pics/')
BACK_NAMES = ('nemona', 'arven', 'penny')
BACK_SCALE = {'nemona': 0.195, 'arven': 0.185, 'penny': 0.2}   # heads as large as Red's back sprite's
BACK_HEAD_TOP = 8
BACK_W = 96           # the frames are 96x96 (the web port's big sprite shape): Red's 64x64 with BACK_EXTRA columns
BACK_EXTRA = 32       # more on the right and rows more on top, so outstretched arms and Nemona's kick fit
BACK_LINE = 0.18      # the share of dark samples that makes a pixel part of a dark line
BACK_SATURATE = {'nemona': 1.1, 'arven': 1.35, 'penny': 1.35}   # more colour than the averaged art's
BACK_LINE_REL = 0.6   # ... or a sample this much darker than the pixel's middle shade (lines that aren't black)
BACK_FACE_X = 50      # the column the face's front sits on
BACK_SHIFT = {('nemona', 2): 25}   # frames whose head rows also hold something further forward (Nemona's kick)
BACK_HEAD_ROWS = 18   # the head's rows below its top, for that
# per frame: (frame, x, y, rows); keys are the converted sprite's colours sorted dark to light ('0'...'e'),
# 'h' its second-darkest hair shade, S/s a skin added for Arven; '.' keeps the pixel
BACK_FACES = {
    # Arven: his skin and hair are one colour in the sheet, so his face (in front of his dark hair streak) is
    # painted in his skin ('b', his neck's colour) with an eye and a mouth notch ('0')
    'arven': [
        (0, 46, 12, ["5bbb0", "5b0b0", "5b0bb0", "5bbbb0", "5bbb0", "5bb00", "5bbb0", "5bbb0", "5bb0"]),
        (1, 47, 14, ["bbb0", "b0b0", "b0b0", "bbb0", "bbb0", "bbbb0", "bbbb0", "bbb00"]),
        (2, 45, 12, ["bbbbb0", "b00bbb0", "bb0bbb0", "bbbbbb0", "bbbbbb0", "bbbb00", "bb0"]),
        (3, 45, 14, ["bbbbb0", "b00bb0", "bb0bb0", "bbbbb0", "bbbbb0", "bbbbbb0", "bbbb000", "bbbbb0", "bbbb0"]),
        (4, 46, 19, ["bbbb0", "b0bb0", "b0bb0", "bbbb0", "bbbb0", "bbb00", "bbbb0", "bbb0"]),
    ],
}
BACK_FACE_SKIN = {'S': (238, 196, 166), 's': (204, 150, 128)}



def _figure_mask(im, tol=14):
    """'L' mask of im's figures: 255 where a pixel isn't the black background. The background is cleared by a
    flood from the edges only, so black hair and leggings inside a figure stay."""
    from PIL import ImageChops, ImageDraw
    r, g, b, _ = im.split()
    m = ImageChops.lighter(ImageChops.lighter(r, g), b).point(lambda v: 255 if v > tol else 0)
    w, h = m.size
    for x in range(0, w, 4):
        for y in (0, h - 1):
            if m.getpixel((x, y)) == 0:
                ImageDraw.floodfill(m, (x, y), 128)
    for y in range(0, h, 4):
        for x in (0, w - 1):
            if m.getpixel((x, y)) == 0:
                ImageDraw.floodfill(m, (x, y), 128)
    return m.point(lambda v: 0 if v == 128 else 255)


def _figures(mask, n=5, q=4):
    """The n figures' masks: connected shapes found at 1/q size, the n largest being the figures and each smaller
    piece (a hand or ball drawn apart) joining the figure whose box is nearest."""
    small = mask.resize((mask.width // q, mask.height // q), Image.BOX).point(lambda v: 255 if v >= 64 else 0)
    px = small.load(); w, h = small.size; lab = {}; comps = []
    for y in range(h):
        for x in range(w):
            if px[x, y] and (x, y) not in lab:
                st = [(x, y)]; lab[(x, y)] = len(comps); pts = []
                while st:
                    a, b = st.pop(); pts.append((a, b))
                    for u in (a - 1, a, a + 1):
                        for v in (b - 1, b, b + 1):
                            if 0 <= u < w and 0 <= v < h and px[u, v] and (u, v) not in lab:
                                lab[(u, v)] = len(comps); st.append((u, v))
                comps.append(pts)
    order = sorted(range(len(comps)), key=lambda i: -len(comps[i]))
    figs = sorted(order[:n], key=lambda i: min(x for x, _ in comps[i]))
    box = {i: (min(x for x, _ in comps[i]), max(x for x, _ in comps[i])) for i in figs}
    owner = {i: i for i in figs}
    for i in order[n:]:
        cx = sum(x for x, _ in comps[i]) / len(comps[i])
        owner[i] = min(figs, key=lambda f: 0 if box[f][0] <= cx <= box[f][1] else min(abs(cx - box[f][0]), abs(cx - box[f][1])))
    out = []
    for f in figs:
        sm = Image.new('L', small.size, 0); sp = sm.load()
        for i, pts in enumerate(comps):
            if owner[i] == f:
                for x, y in pts:
                    sp[x, y] = 255
        big = sm.resize(mask.size, Image.NEAREST)
        # grown by one small pixel so the figure's edges aren't cut, then limited to the real figure pixels
        from PIL import ImageFilter, ImageChops
        out.append(ImageChops.multiply(big.filter(ImageFilter.MaxFilter(2 * q + 1)), mask))
    return out


def _back_figures(name):
    im = Image.open(SRC + name + '_back.png').convert('RGBA')
    figs = _figures(_figure_mask(im))
    side = im.width / 5
    out = []
    for f, fm in enumerate(figs):
        a = im.copy()
        a.putalpha(fm)
        x0 = round(f * side - side / 2)      # its fifth and half a fifth either side; its own mask keeps others out
        out.append(a.crop((x0, 0, x0 + round(2 * side), im.height)))
    return out


def _back_convert(figs, k, name=''):
    tops = sorted(fr.getbbox()[1] for fr in figs)
    y0 = tops[2]
    PAD = 64
    frames = []
    for fi, fr in enumerate(figs):
        w, h = fr.size
        fp = fr.load()
        out = Image.new('RGBA', (64 + 2 * PAD, 64 + PAD), (0, 0, 0, 0))
        N = 6
        for ty in range(-PAD, 64):
            sy0 = y0 + (ty - BACK_HEAD_TOP) / k
            if sy0 < 0 or sy0 + 1 / k > h:
                continue
            for tx in range(-PAD, 64 + PAD):
                sx0 = (tx - 32) / k + w / 2
                if sx0 < 0 or sx0 + 1 / k > w:
                    continue
                ps = [fp[min(w - 1, int(sx0 + (i + 0.5) / (N * k))), min(h - 1, int(sy0 + (j + 0.5) / (N * k)))]
                      for j in range(N) for i in range(N)]
                fig = [p for p in ps if p[3] >= 128]
                if len(fig) < N * N // 2:
                    continue
                lum = sorted(0.3 * p[0] + 0.59 * p[1] + 0.11 * p[2] for p in fig)
                cut = max(50, BACK_LINE_REL * lum[len(lum) // 2])   # a line: far darker than what's around it
                dark = [p for p in fig if 0.3 * p[0] + 0.59 * p[1] + 0.11 * p[2] < cut]
                rest = [p for p in fig if p not in dark] or fig
                skin = [p for p in rest if p[0] > 120 and p[0] > p[1] > p[2] and p[0] - p[2] > 40]
                feature = len(skin) > len(rest) // 2 and len(dark) >= 3
                use = dark if (len(dark) >= BACK_LINE * len(fig) or feature) else rest
                c = [sum(p[i] for p in use) / len(use) for i in range(3)]
                if use is dark:         # a line: darker, not more coloured
                    c = [v * 0.8 for v in c]
                else:                   # a little more colour than the shrunk art's (it greys as it averages)
                    g = sum(c) / 3
                    c = [g + (v - g) * BACK_SATURATE.get(name, 1.0) for v in c]
                c = [min(255, max(0, round(v))) for v in c]
                out.putpixel((tx + PAD, ty + PAD), tuple(c) + (255,))
        # each frame is placed by its face: the front of the head (the furthest right across its rows, past a hair's
        # width) sits on BACK_FACE_X, where Red's nose is (an outstretched hand may leave the frame on the right,
        # as the GBA backs' do)
        op = out.load()
        rights = [max((x for x in range(out.width) if op[x, y][3]), default=None)
                  for y in range(PAD + BACK_HEAD_TOP + 4, PAD + BACK_HEAD_TOP + BACK_HEAD_ROWS)]
        rights = sorted(r for r in rights if r is not None)
        dx = BACK_FACE_X - (rights[len(rights) // 2] - PAD) if rights else 0
        dx += BACK_SHIFT.get((name, fi), 0)
        b = out.crop((0, 0, out.width, PAD + 64)).getbbox()
        # the 96x96 frame: the 64x64 one with BACK_EXTRA more columns on the right and rows on top (for an arm, a
        # leg); a raised fist may reach into the rows on top
        dy = max(0, PAD + 1 - BACK_EXTRA - b[1])
        frames.append(out.crop((PAD - dx, PAD - dy - BACK_EXTRA, PAD - dx + BACK_W, PAD - dy + 64)))
    W, FH = BACK_W, BACK_W
    strip = Image.new('RGB', (W, 5 * FH), (0, 0, 0))
    am = Image.new('L', (W, 5 * FH), 0)
    for i, f in enumerate(frames):
        strip.paste(f.convert('RGB'), (0, FH * i))
        am.paste(f.getchannel('A'), (0, FH * i))
    opaque = [p for p, a in zip(strip.get_flattened_data(), am.get_flattened_data()) if a]
    sample = Image.new('RGB', (len(opaque), 1))
    sample.putdata(opaque)
    q = sample.quantize(15, method=Image.Quantize.MEDIANCUT, kmeans=4)
    pal = q.getpalette()[:45]
    res = Image.new('RGBA', (W, 5 * FH), (0, 0, 0, 0))
    res.paste(strip.quantize(palette=q, dither=Image.Dither.NONE).convert('RGB'), (0, 0), am)
    darkest = min({tuple(pal[i:i + 3]) for i in range(0, 45, 3)}, key=sum)
    px = res.load()
    # stray pixels (the shrunk art's speckle): a pixel none of whose four neighbours shares its colour takes its
    # neighbours' commonest colour, twice over (the dark lines are kept)
    from collections import Counter as _C
    for _ in range(2):
        fix = []
        for y in range(5 * FH):
            for x in range(W):
                c = px[x, y]
                if not c[3] or c[:3] == darkest:
                    continue
                nb = [px[x + u, y + v] for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1))
                      if 0 <= x + u < W and 0 <= y + v < 5 * FH and (y + v) // FH == y // FH]
                nb = [n for n in nb if n[3]]
                if nb and all(n != c for n in nb):
                    best, cnt = _C(nb).most_common(1)[0]
                    if cnt >= 2:
                        fix.append((x, y, best))
        for x, y, c in fix:
            px[x, y] = c
    edge = [(x, y) for y in range(5 * FH) for x in range(W)
            if px[x, y][3] and any(not (0 <= x + u < W) or y + v < 0 or (y + v) // FH != y // FH
                                   or not px[x + u, y + v][3] for u, v in ((1, 0), (-1, 0), (0, -1)))]
    for x, y in edge:
        px[x, y] = darkest + (255,)
    return res


def _back_faces(name, im):
    from collections import Counter
    cols = sorted({p[:3] for p in im.get_flattened_data() if p[3]},
                  key=lambda c: 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2])
    key = '0123456789abcdef'
    for f, x0, y0, rows in BACK_FACES.get(name, []):
        for dy, row in enumerate(rows):
            for dx, ch in enumerate(row):
                if ch == '.':
                    continue
                c = BACK_FACE_SKIN.get(ch) or cols[key.index('2' if ch == 'h' else ch)]
                im.putpixel((x0 + dx, BACK_W * f + BACK_EXTRA + y0 + dy), c + (255,))
    while True:            # back to 15 colours: the rarest joins its nearest (never the face's own skin)
        cnt = Counter(p[:3] for p in im.get_flattened_data() if p[3])
        if len(cnt) <= 15:
            return im
        rare = min((c for c in cnt if c not in BACK_FACE_SKIN.values()), key=lambda c: cnt[c])
        near = min((c for c in cnt if c != rare), key=lambda c: sum((c[i] - rare[i]) ** 2 for i in range(3)))
        im.putdata([near + (255,) if p[3] and p[:3] == rare else p for p in im.get_flattened_data()])


def save_back(name):
    im = _back_faces(name, _back_convert(_back_figures(name), BACK_SCALE[name], name))
    cols = [c for c, _ in sorted(Counter(p[:3] for p in im.get_flattened_data() if p[3]).items(), key=lambda t: -t[1])]
    pal = [OW_BG] + cols + [(0, 0, 0)] * (15 - len(cols))
    out = Image.new('P', im.size, 0)
    out.putpalette([v for c in pal for v in c])
    op, ip = out.load(), im.load()
    for y in range(im.height):
        for x in range(im.width):
            if ip[x, y][3]:
                op[x, y] = 1 + cols.index(ip[x, y][:3])
    out.save(BACK_OUT + 'pw_paldea_%s.png' % name)


# ---------------------------------------------------------------------------------------------
# Overworlds (16x32 frames, twelve each: down, up, left, down walk x2, up walk x2, left walk x2, then right
# standing and right walk x2, drawn with sAnimTable_PwPaldeaFacingEast so the right-facing frames are their own,
# not the left ones mirrored: Penny's hair is blue on one side and red on the other).
#   Nemona, Penny: the owner's sheets (source/<name>_overworld.png) are Gen 3 pixel art at twice size, 4x4 cells
#   of 32x48 (rows: down, left, right, up; columns: standing, step, standing, other step). Halved, pixel for pixel,
#   each figure keeps its place in its 16x24 cell, set at the bottom of a 16x32 frame (feet on row 31 as in the
#   sheet). An overworld palette holds 15 colours: past that the two nearest colours are joined, the rarer
#   taking the commoner's colour (Nemona 24 -> 15, Penny 30 -> 15).
#   Arven: the owner's sprite (source/arven_overworld_gen4.jpg) is Gen 4 style, so he is built on a real Gen 3
#   sprite, Steven's (object_events/pics/people/steven.png: his head, face, body and walk; the closest Gen 3
#   hatless head, swept hair over the face), recoloured (ash-blond hair, blue vest, white shirt, red tie, orange
#   trousers, dark shoes) and with Arven's parts from the Gen 4 sprite redrawn at Gen 3 scale (ARVEN_ART): his
#   hair rounder, with its dark parting streak, the bangs over one eye and down to the shoulders, and his big
#   yellow backpack (a pocket on top, side straps, banded), which covers his back from behind and sticks out
#   behind him from the side. His right-facing frames are his left ones mirrored (his backpack stays behind him).
OW_DIR = 'graphics/object_events/pics/people/pw_paldea/'
OW_PAL_DIR = 'graphics/object_events/palettes/'
OW_NAMES = ('nemona', 'penny', 'arven')
OW_PAL_TAG = 0x1FD0
OW_BG = (115, 197, 164)

ARVEN_PAL = {'O': (16, 16, 24), 'S': (255, 205, 164), 's': (222, 148, 115), 'k': (123, 65, 65),
             'H': (214, 204, 186), 'M': (164, 152, 136), 'D': (92, 80, 74),
             'B': (72, 104, 200), 'b': (40, 56, 128), 'W': (248, 248, 248), 'r': (192, 48, 48),
             'R': (232, 112, 56), 'Y': (236, 232, 80), 'P': (196, 188, 32), 'Q': (120, 112, 24)}
# Steven's colours (palette index) -> Arven's: above his collar, and below
ARVEN_HEAD = {1: 'S', 2: 'S', 3: 's', 4: 'k', 7: 'O', 11: 'H', 12: 'M', 13: 'D', 14: 'W', 15: 'O'}
ARVEN_BODY = {1: 'S', 2: 'S', 3: 's', 4: 'k', 5: 'B', 6: 'b', 7: 'O', 8: 'B', 9: 'B', 10: 'r', 11: 'W', 12: 'B',
              13: 'b', 14: 'W', 15: 'O'}
# per direction: (first row, the rows); '.' keeps Steven's (recoloured) pixel, '_' clears it. The walking frames
# use their direction's drawing moved with Steven's bob.
ARVEN_ART = {
    'down': (10, """
_____DDDD_______
____DMHDMDD_____
___DHHMDHMMDD___
__DHHMDMHHMMMD__
_DHHMDMHHHMMHMD_
_DHMDMHHHHSMHMD_
DHMDMHHMSSSSMHMD
DHMMDHMSSSSSSMMD
DMMHDMSSSDSSSMMD
DMHMDSSSSDSssMHD
DMMDkssSSSSskDMD
DMDO.........DMD
_DD...........DD
....P......P....
....P......P...."""),
    'up': (10, """
______DDDD______
____DDHMDMDD____
___DHHMMDMHHD___
__DHHMMMDMMHHD__
_DHHMMMMDMMMHHD_
_DHMOOOOOOOOMHD_
DHMMOQYYYYQOMMHD
DHMMOPPPPPPOMMHD
DMMOOOOOOOOOOMMD
DMDOQOYYYYOQODMD
DMDOPOPPPPOPODMD
_DDOQOYYYYOQODD_
...OPOPPPPOPO...
...OQOOOOOOQO...
...OQQPPPPQQO...
....OQQQQQQO....
.....OOOOOO....."""),
    'left': (10, """
______DDDD______
____DDHHMDD_____
___DHHMMDMMD____
__DHMMMMDMMMD___
_DHMMMMMDMMMMD__
_DHHMMMDMMMMMOOO
__kHHDMMMMMMOYPQ
__kSSHDMMDMMOPPQ
__kSSDSDMMMOOOOO
__kSSSSDMMOYYYYQ
___kssssDMOPPPPQ
____kksssDOYYYYQ
.....kk...OPPPPQ
..........OOOOOQ
..........OQQQQQ
...........OOOOO"""),
}


def _arven_frames():
    st = Image.open(os.path.join(ROOT, 'graphics/object_events/pics/people/steven.png'))
    px = st.load()

    def top(f):
        return next(y for y in range(32) if any(px[f * 16 + x, y] for x in range(16)))

    def collar(f):           # the first row below the head with Steven's black across the shoulders
        t = top(f)
        return next((y for y in range(t + 8, 32) if sum(px[f * 16 + x, y] == 15 for x in range(16)) >= 2), t + 11)
    base = {0: 0, 1: 1, 2: 2, 3: 0, 4: 0, 5: 1, 6: 1, 7: 2, 8: 2}
    dirs = {0: 'down', 1: 'up', 2: 'left', 3: 'down', 4: 'down', 5: 'up', 6: 'up', 7: 'left', 8: 'left'}
    out = []
    for f in range(9):
        sh = top(f) - top(base[f])
        col = collar(f)
        bot = max(y for y in range(32) if any(px[f * 16 + x, y] for x in range(16)))
        g = {}
        for y in range(32):
            for x in range(16):
                if px[f * 16 + x, y]:
                    g[(x, y)] = (ARVEN_HEAD if y < col else ARVEN_BODY)[px[f * 16 + x, y]]
        for y in (bot - 3, bot - 2):          # the trousers: the black between the legs' outlines, orange
            for x in range(1, 15):
                if g.get((x, y)) == 'O' and g.get((x - 1, y)) and g.get((x + 1, y)):
                    g[(x, y)] = 'R'
        for y in (bot - 1, bot):              # the shoes dark (Steven's are grey)
            for x in range(16):
                if g.get((x, y)) in ('B', 'b'):
                    g[(x, y)] = 'D'
        y0, art = ARVEN_ART[dirs[f]]
        for ty, row in enumerate(art.strip('\n').split('\n')):
            assert len(row) == 16, (f, ty)
            for x, ch in enumerate(row):
                if ch == '_':
                    g.pop((x, y0 + sh + ty), None)
                elif ch != '.':
                    g[(x, y0 + sh + ty)] = ch
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0))
        for (x, y), c in g.items():
            if 0 <= x < 16 and 0 <= y < 32:
                fr.putpixel((x, y), ARVEN_PAL[c] + (255,))
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


def _sheet_frames(name):
    im = Image.open(SRC + name + '_overworld.png').convert('RGBA')
    im = im.resize((im.width // 2, im.height // 2), Image.NEAREST)

    def cell(row, col):
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0))
        fr.alpha_composite(im.crop((col * 16, row * 24, col * 16 + 16, row * 24 + 24)), (0, 8))
        return fr
    DOWN, LEFT, RIGHT, UP = 0, 1, 2, 3
    return [cell(DOWN, 0), cell(UP, 0), cell(LEFT, 0), cell(DOWN, 1), cell(DOWN, 3), cell(UP, 1), cell(UP, 3),
            cell(LEFT, 1), cell(LEFT, 3), cell(RIGHT, 0), cell(RIGHT, 1), cell(RIGHT, 3)]


def _fifteen(frames):
    """The frames' colours, cut to 15 by joining the nearest two (the rarer takes the commoner's colour)."""
    from collections import Counter
    counts = Counter(p[:3] for fr in frames for p in fr.get_flattened_data() if p[3] >= 128)
    to = {c: c for c in counts}
    while len(counts) > 15:
        cs = list(counts)
        a, b = min(((a, b) for i, a in enumerate(cs) for b in cs[i + 1:]),
                   key=lambda ab: sum((ab[0][k] - ab[1][k]) ** 2 for k in range(3)))
        rare, common = (a, b) if counts[a] < counts[b] else (b, a)
        counts[common] += counts.pop(rare)
        for k, v in to.items():
            if v == rare:
                to[k] = common
    return [c for c, _ in counts.most_common()], to


def save_overworld(name):
    frames = _arven_frames() if name == 'arven' else _sheet_frames(name)
    cols, to = _fifteen(frames)
    pal = [OW_BG] + cols + [(0, 0, 0)] * (15 - len(cols))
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
    with open(os.path.join(ROOT, OW_PAL_DIR, 'pw_paldea_%s.pal' % name), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))


def _anim(name, frames, dur, flip=False):
    return (f'static const union AnimCmd sAnim_PwPaldea{name}[] =\n{{\n'
            + ''.join(f'    ANIMCMD_FRAME({f}, {dur}),\n' for f in frames) + '    ANIMCMD_JUMP(0),\n};\n\n')


def register_overworlds():
    put, camel = kt.put_block, kt.camel
    put('include/constants/event_objects.h', ''.join(f'    OBJ_EVENT_GFX_PW_PALDEA_{n.upper()},\n' for n in OW_NAMES),
        '// END PW_ALOLA_GFX GFX_IDS\n', 'PW_PALDEA_GFX GFX_IDS')
    put('include/constants/event_objects.h',
        ''.join(f'#define OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper():<12} 0x{OW_PAL_TAG + i:04X}\n'
                for i, n in enumerate(OW_NAMES)),
        '// END PW_ALOLA_GFX PAL_TAGS\n', 'PW_PALDEA_GFX PAL_TAGS')
    put('src/data/object_events/object_event_graphics.h',
        ''.join(f'const u32 gObjectEventPic_PwPaldea{camel(n)}[] = INCGFX_U32("{OW_DIR}{n}.png", ".4bpp", '
                f'"-mwidth 2 -mheight 4");\n'
                f'const u16 gObjectEventPal_PwPaldea{camel(n)}[] = INCGFX_U16("{OW_PAL_DIR}pw_paldea_{n}.pal", '
                f'".gbapal");\n' for n in OW_NAMES),
        '// END PW_ALOLA_GFX \n', 'PW_PALDEA_GFX')
    east = (_anim('FaceEast', [9], 16) + _anim('GoEast', [10, 9, 11, 9], 8) + _anim('GoFastEast', [10, 9, 11, 9], 4)
            + _anim('GoFasterEast', [10, 9, 11, 9], 2) + _anim('GoFastestEast', [10, 9, 11, 9], 1))
    table = ('static const union AnimCmd *const sAnimTable_PwPaldeaFacingEast[] = {\n'
             '    [ANIM_STD_FACE_SOUTH] = sAnim_FaceSouth,\n    [ANIM_STD_FACE_NORTH] = sAnim_FaceNorth,\n'
             '    [ANIM_STD_FACE_WEST] = sAnim_FaceWest,\n    [ANIM_STD_FACE_EAST] = sAnim_PwPaldeaFaceEast,\n'
             '    [ANIM_STD_GO_SOUTH] = sAnim_GoSouth,\n    [ANIM_STD_GO_NORTH] = sAnim_GoNorth,\n'
             '    [ANIM_STD_GO_WEST] = sAnim_GoWest,\n    [ANIM_STD_GO_EAST] = sAnim_PwPaldeaGoEast,\n'
             '    [ANIM_STD_GO_FAST_SOUTH] = sAnim_GoFastSouth,\n    [ANIM_STD_GO_FAST_NORTH] = sAnim_GoFastNorth,\n'
             '    [ANIM_STD_GO_FAST_WEST] = sAnim_GoFastWest,\n    [ANIM_STD_GO_FAST_EAST] = sAnim_PwPaldeaGoFastEast,\n'
             '    [ANIM_STD_GO_FASTER_SOUTH] = sAnim_GoFasterSouth,\n'
             '    [ANIM_STD_GO_FASTER_NORTH] = sAnim_GoFasterNorth,\n'
             '    [ANIM_STD_GO_FASTER_WEST] = sAnim_GoFasterWest,\n'
             '    [ANIM_STD_GO_FASTER_EAST] = sAnim_PwPaldeaGoFasterEast,\n'
             '    [ANIM_STD_GO_FASTEST_SOUTH] = sAnim_GoFastestSouth,\n'
             '    [ANIM_STD_GO_FASTEST_NORTH] = sAnim_GoFastestNorth,\n'
             '    [ANIM_STD_GO_FASTEST_WEST] = sAnim_GoFastestWest,\n'
             '    [ANIM_STD_GO_FASTEST_EAST] = sAnim_PwPaldeaGoFastestEast,\n};\n')
    put('src/data/object_events/object_event_anims.h', east + table, '// END PW_ALOLA_GFX \n', 'PW_PALDEA_GFX')
    put('src/data/object_events/object_event_pic_tables.h',
        ''.join(f'static const struct SpriteFrameImage sPicTable_PwPaldea{camel(n)}[] = {{\n'
                + ''.join(f'    overworld_frame(gObjectEventPic_PwPaldea{camel(n)}, 2, 4, {k}),\n' for k in range(12))
                + '};\n\n' for n in OW_NAMES),
        '// END PW_ALOLA_GFX \n', 'PW_PALDEA_GFX')
    put('src/data/object_events/object_event_graphics_info.h',
        ''.join(f'const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaldea{camel(n)} = {{\n'
                f'    .tileTag = TAG_NONE,\n    .paletteTag = OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper()},\n'
                f'    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,\n    .size = 256,\n    .width = 16,\n'
                f'    .height = 32,\n    .paletteSlot = PALSLOT_NPC_SPECIAL,\n    .shadowSize = SHADOW_SIZE_M,\n'
                f'    .inanimate = FALSE,\n    .compressed = FALSE,\n    .tracks = TRACKS_FOOT,\n'
                f'    .oam = &gObjectEventBaseOam_16x32,\n    .subspriteTables = sOamTables_16x32,\n'
                f'    .anims = sAnimTable_PwPaldeaFacingEast,\n    .images = sPicTable_PwPaldea{camel(n)},\n}};\n\n'
                for n in OW_NAMES),
        '// END PW_ALOLA_GFX \n', 'PW_PALDEA_GFX')
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaldea{camel(n)};\n'
                for n in OW_NAMES),
        '// END PW_ALOLA_GFX EXTERNS\n', 'PW_PALDEA_GFX EXTERNS')
    put('src/data/object_events/object_event_graphics_info_pointers.h',
        ''.join(f'    [OBJ_EVENT_GFX_PW_PALDEA_{n.upper()}] = &gObjectEventGraphicsInfo_PwPaldea{camel(n)},\n'
                for n in OW_NAMES),
        '// END PW_ALOLA_GFX POINTERS\n', 'PW_PALDEA_GFX POINTERS')
    put('src/event_object_movement.c',
        ''.join(f'    {{gObjectEventPal_PwPaldea{camel(n)}, OBJ_EVENT_PAL_TAG_PW_PALDEA_{n.upper()}}},\n'
                for n in OW_NAMES),
        '// END PW_ALOLA_GFX \n', 'PW_PALDEA_GFX')


NAMES = ('nemona', 'penny', 'sada', 'arven')


def _back_entry(n):
    if n not in BACK_NAMES:
        return ''
    c = kt.camel(n)
    return (f'        .backPic = TRAINER_BACK_PIC_BIG(5, gTrainerBackPic_PwPaldea{c}, gTrainerBackPicPalette_PwPaldea{c}, '
            'sBackAnims_Kanto),\n')


def register():
    kt.TAG = 'generated by tools/pokemon_world/paldea_gfx.py'
    put, camel = kt.put_block, kt.camel
    put('include/constants/trainers.h', ''.join(f'    TRAINER_PIC_PW_PALDEA_{n.upper()},\n' for n in NAMES),
        '// END PW_SHADOW_PARTNER_GFX\n', 'PW_PALDEA_GFX')
    data = ''
    for n in NAMES:
        for suf, sym in (('', ''), ('_overlay', 'Overlay')):
            f = f'graphics/trainers/front_pics/pw_paldea_{n}{suf}.png'
            if os.path.exists(os.path.join(ROOT, f)):
                data += (f'const u32 gTrainerFrontPic_PwPaldea{camel(n)}{sym}[] = INCGFX_U32("{f}", ".4bpp.smol");\n'
                         f'const u16 gTrainerPalette_PwPaldea{camel(n)}{sym}[] = INCGFX_U16("{f}", ".gbapal");\n')
        if n in BACK_NAMES:
            f = f'graphics/trainers/back_pics/pw_paldea_{n}.png'
            data += (f'const u8 gTrainerBackPic_PwPaldea{camel(n)}[] = INCGFX_U8("{f}", ".4bpp");\n'
                     f'const u16 gTrainerBackPicPalette_PwPaldea{camel(n)}[] = INCGFX_U16("{f}", ".gbapal");\n')
    put('src/data/graphics/trainers.h', data, '// END PW_SHADOW_PARTNER_GFX PICS\n', 'PW_PALDEA_GFX PICS')
    put('src/data/graphics/trainers.h',
        ''.join(f'    [TRAINER_PIC_PW_PALDEA_{n.upper()}] =\n    {{\n        .frontPic = '
                + big_pics.front_entry(FRONT + f'pw_paldea_{n}.png', f'gTrainerFrontPic_PwPaldea{camel(n)}',
                                       f'gTrainerPalette_PwPaldea{camel(n)}') + ',\n' + _back_entry(n) + '    },\n'
                for n in NAMES),
        '// END PW_SHADOW_PARTNER_GFX TABLE\n', 'PW_PALDEA_GFX TABLE')


if __name__ == '__main__':
    for n in NAMES:
        save(n)
    if '--no-backs' not in sys.argv:     # the backs take a few minutes
        for n in BACK_NAMES:
            save_back(n)
    for n in OW_NAMES:
        save_overworld(n)
    register()
    register_overworlds()
