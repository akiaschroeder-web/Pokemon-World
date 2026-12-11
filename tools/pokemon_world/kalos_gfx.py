#!/usr/bin/env python3
"""Pokémon World: the Kalos update's character art, converted from the owner's sheets in
graphics/kalos_wip/source/ (see its README for what each file is and who drew it).

Trainer front pics (64x64, 15 colours + transparent): the owner's battle sprites brought to their
true pixel size (the sheets are 10x, 4x or AI-upscaled), keyed, and shrunk to fit only if taller
than 64 (new_design_pics.downscale: each pixel takes the colour covering most of it, outline first).

Overworlds (9 walking frames, Gen 3 style, 32 wide for their hair): Team MZ only have Gen 5
(Taunie, Urbain, Naveen) or Gen 4 (Lida) overworlds. Each keeps a Gen 3 NPC's body and face
(cooltrainer_f for the women, cooltrainer_m for the men); their own hair is cut off their sheet
(everything in the head that isn't the face, which starts just above the eyes), sized and centred
to the Gen 3 head by its crown, gaps filled with their main hair colour, and the body recoloured
into their clothes. Korrina's Gym sheet is already Gen 3 (16x24 frames).

    PYTHONPATH=~/pylib python3 tools/pokemon_world/kalos_gfx.py [preview.png]
writes graphics/trainers/front_pics/pw_kalos_*.png, graphics/object_events/pics/people/pw_kalos/*.png
and graphics/object_events/palettes/pw_kalos_*.pal (and, given a path, a preview sheet).
"""
import os
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.expanduser('~/pylib'))
from PIL import Image, ImageDraw  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import new_designs as nd  # noqa: E402
import new_design_pics as ndp  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SRC = os.path.join(ROOT, 'graphics/kalos_wip/source')
FRONT = os.path.join(ROOT, 'graphics/trainers/front_pics')
OW = os.path.join(ROOT, 'graphics/object_events/pics/people/pw_kalos')
PALS = os.path.join(ROOT, 'graphics/object_events/palettes')
T = (0, 0, 0, 0)


# ---------------------------------------------------------------- helpers

def src(name):
    return Image.open(os.path.join(SRC, name)).convert('RGBA')


def native(im, f, phase=None):
    """Undo an f-times upscale by sampling each block's centre."""
    if f == 1:
        return im
    ph = f // 2 if phase is None else phase
    w, h = im.width // f, im.height // f
    out = Image.new('RGBA', (w, h))
    s, d = im.load(), out.load()
    for y in range(h):
        for x in range(w):
            d[x, y] = s[min(im.width - 1, x * f + ph), min(im.height - 1, y * f + ph)]
    return out


def figures(im, n):
    """The n biggest separate figures (8-connected opaque blobs, small bits joined to the nearest),
    left to right, each cropped."""
    w, h = im.size
    px = im.load()
    mask = [1 if px[x, y][3] >= 128 else 0 for y in range(h) for x in range(w)]
    comps = [c for c in sorted(ndp.components(mask, w, h), key=len, reverse=True) if len(c) >= 6]
    big = comps[:n]                                   # (specks of a few pixels are dropped)
    groups = [list(c) for c in big]
    for c in comps[n:]:
        cx = sum(p[0] for p in c) / len(c)
        k = min(range(n), key=lambda i: abs(cx - sum(p[0] for p in big[i]) / len(big[i])))
        groups[k] += c
    out = []
    for g in groups:
        x0 = min(p[0] for p in g); x1 = max(p[0] for p in g) + 1
        y0 = min(p[1] for p in g); y1 = max(p[1] for p in g) + 1
        im2 = Image.new('RGBA', (x1 - x0, y1 - y0))
        q = im2.load()
        for x, y in g:
            q[x - x0, y - y0] = px[x, y]
        out.append((x0, im2))
    return [im2 for x0, im2 in sorted(out, key=lambda t: t[0])]


def key_rows(im, tol=48):
    """Key out a background that changes only from row to row (a vertical gradient), flood-filled
    from the edges."""
    w, h = im.size
    px = im.load()
    bg = [px[0, y][:3] for y in range(h)]
    close = lambda x, y: sum(abs(px[x, y][i] - bg[y][i]) for i in range(3)) <= tol
    seen = set()
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h) or not close(x, y):
            continue
        seen.add((x, y))
        px[x, y] = T
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return im


def strip_ring(im, light=215, corners=False):
    """Remove a light sticker outline: near-white pixels touching the transparent outside (with
    corners, also those touching it only diagonally)."""
    w, h = im.size
    px = im.load()
    kill = []
    nbrs = ((1, 0), (-1, 0), (0, 1), (0, -1)) + (((1, 1), (1, -1), (-1, 1), (-1, -1)) if corners else ())
    for y in range(h):
        for x in range(w):
            p = px[x, y]
            if p[3] >= 128 and min(p[:3]) >= light:
                if any(not (0 <= x + a < w and 0 <= y + b < h) or px[x + a, y + b][3] < 128
                       for a, b in nbrs):
                    kill.append((x, y))
    for x, y in kill:
        px[x, y] = T
    return im


def solid(im):
    """Alpha to 0/255."""
    px = im.load()
    for y in range(im.height):
        for x in range(im.width):
            p = px[x, y]
            px[x, y] = p[:3] + (255,) if p[3] >= 128 else T
    return im


# ---------------------------------------------------------------- trainer front pics

def front_taunie_urbain():
    t, u = figures(native(src('taunie_urbain_fronts.png'), 10), 2)
    return {'taunie': t, 'urbain': u}


def front_lida_naveen():
    im = key_rows(native(src('lida_naveen_fronts.webp'), 4, phase=2))
    l, n = figures(strip_ring(im), 2)
    return {'lida': l, 'naveen': n}


def front_korrina_gym():
    return {'korrina_gym': figures(src('korrina_gym_front.png'), 1)[0]}


def resample(im, period, phase):
    """An AI-upscaled pixel-art picture back on its pixel grid: each output pixel is the commonest
    colour (opaque or not) near the centre of its cell."""
    w, h = int((im.width - phase[0]) / period[0]), int((im.height - phase[1]) / period[1])
    out = Image.new('RGBA', (w, h))
    s, d = im.load(), out.load()
    r = max(1, int(min(period) / 5))
    for y in range(h):
        for x in range(w):
            cx = int(phase[0] + (x + 0.5) * period[0]); cy = int(phase[1] + (y + 0.5) * period[1])
            votes = Counter()
            for yy in range(cy - r, cy + r + 1):
                for xx in range(cx - r, cx + r + 1):
                    if 0 <= xx < im.width and 0 <= yy < im.height:
                        p = s[xx, yy]
                        votes[(p[0] & 0xF8, p[1] & 0xF8, p[2] & 0xF8, 255) if p[3] >= 128 else T] += 1
            d[x, y] = votes.most_common(1)[0][0]
    return out


def front_korrina_modern():
    # an AI upscale on an uneven grid of about 13.4 pixels: back to its pixels, then shrunk to fit
    im = src('korrina_modern_front_v2.png')
    fig = figures(resample(im, (13.4, 13.3), (4, 6)), 1)[0]
    # 50x120 is too tall for 64x64: her ribbon is trimmed (the top 16 rows) so she shrinks less
    fig = fig.crop((0, RIBBON_TRIM, fig.width, fig.height))
    return {'korrina': fig.crop(fig.getbbox())}


RIBBON_TRIM = 16                                         # owner's pick of 12/16/20


def key_white(im, tol=60):
    """Key out a white background flood-filled from the edges (white inside the outline stays)."""
    im = im.convert('RGBA')
    w, h = im.size
    px = im.load()
    seen = set()
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h):
            continue
        seen.add((x, y))
        p = px[x, y]
        if p[3] >= 128 and 765 - sum(p[:3]) > tol:
            continue
        px[x, y] = T
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return im


def front_leaders():
    """The Kalos leaders' and Elite Four's battle sprites."""
    out = {}
    # Diantha: a 10x enlargement on white
    out['diantha'] = figures(key_white(native(src('diantha_front.png'), 10)), 1)[0]
    # Viola: a 96x96 sprite enlarged 5.21x, smoothed and saved as a JPEG, on white
    out['viola'] = figures(key_white(resample(src('viola_front.jpg'), (500 / 96, 500 / 96), (3, 4))), 1)[0]
    # Valerie: the right-hand panel of her overworld's credit sheet, true size, JPEG on white
    out['valerie'] = figures(key_white(src('valerie_credit_sheet.jpg').crop((123, 1, 283, 96)), 90), 1)[0]
    for n in ('clemont', 'wulfric', 'drasna'):
        out[n] = figures(src(n + '_front.png'), 1)[0]
    # tebited15's Black/White-style Kalos leaders, true size on flat orange, left to right:
    # Viola, Grant, Korrina, Ramos, Clemont, Bonnie, Valerie, Olympia, Wulfric
    sheet = src('tebited15_kalos_leaders.png')
    px = sheet.load()
    for y in range(sheet.height):
        for x in range(sheet.width):
            if sum(abs(a - b) for a, b in zip(px[x, y][:3], (250, 138, 71))) < 40:
                px[x, y] = T
    figs = figures(sheet, 9)
    out['grant'], out['ramos'], out['olympia'] = figs[1], figs[3], figs[7]
    # Gnomowladny's Elite Four battle sprites, true size on transparent 100x100 canvases
    for n in ('malva', 'siebold', 'wikstrom'):
        out[n] = figures(src('gnomowladny_' + n + '.png'), 1)[0]
    return out


def block_median(im, f):
    """Undo an f-times upscale saved as a JPEG: each block's per-channel median (the compression
    smears colour across a block's edges; its middle holds)."""
    w, h = im.width // f, im.height // f
    out = Image.new('RGBA', (w, h))
    s, d = im.load(), out.load()
    for y in range(h):
        for x in range(w):
            ps = [s[x * f + i, y * f + j] for j in range(f) for i in range(f)]
            d[x, y] = tuple(sorted(p[c] for p in ps)[len(ps) // 2] for c in range(4))
    return out


def clean_jpeg(im, tol=34):
    """Merge a JPEG figure's near-duplicate shades: commonest colours first, each colour joins the
    first cluster within tol (sum of channel differences), and every cluster becomes its average."""
    px = im.load()
    count = Counter(px[x, y][:3] for y in range(im.height) for x in range(im.width) if px[x, y][3] >= 128)
    clusters = []                    # [seed, total weight, [sum r, g, b]]
    member = {}
    for c, n in count.most_common():
        for k in clusters:
            if sum(abs(a - b) for a, b in zip(c, k[0])) <= tol:
                k[1] += n
                k[2] = [t + v * n for t, v in zip(k[2], c)]
                member[c] = k
                break
        else:
            k = [c, n, [v * n for v in c]]
            clusters.append(k)
            member[c] = k
    out = im.copy()
    op = out.load()
    for y in range(im.height):
        for x in range(im.width):
            if px[x, y][3] >= 128:
                k = member[px[x, y][:3]]
                op[x, y] = tuple(round(t / k[1]) for t in k[2]) + (255,)
            else:
                op[x, y] = T
    return out


def front_emma_mable():
    """Emma (Legends: Z-A) and Mable: their battle sprites, 4x on a vertical gradient, each in a
    white sticker outline, JPEG."""
    im = key_rows(block_median(src('emma_mable_fronts.jpg'), 4))
    emma, mable = (clean_jpeg(solid(strip_ring(f, 200, corners=True))) for f in figures(im, 2))
    # the outline also rings the small gap between Emma's thighs, which the outside never reaches:
    # she has no white below her waist, so any there is that gap
    px = emma.load()
    for y in range(emma.height // 2, emma.height):
        for x in range(emma.width):
            if px[x, y][3] >= 128 and min(px[x, y][:3]) >= 200:
                px[x, y] = T
    return {'emma': emma, 'mable': mable}


# Fitting to 64x64 drops pixels from features only a pixel or two across. Their eyes are put back
# from the true-size sprites (each source pixel at its spot in the fitted front): (x, y, colour).
BLACK, WHITE = (0, 0, 0), (255, 255, 255)
FRONT_FIXES = {
    # Emma: her hair clip's gold ring (gold, the hair through its hole, gold; two gold below) falls on
    # a row and a column the fit drops, so only one gold pixel was left beside its white glint
    'emma': [(38, 6, (224, 183, 95)), (39, 6, (57, 58, 64)), (40, 6, (224, 183, 95)),
             (39, 7, (224, 183, 95)), (40, 7, (224, 183, 95))],
    # Gnomowladny's Siebold: each eye a blue iris over a black pupil; the near eye's white
    # highlight left of it (inside the face's outline), the far eye's below-right of it.
    'siebold': [(28, 9, BLACK), (29, 9, WHITE), (30, 10, BLACK), (34, 10, BLACK), (35, 10, WHITE)],
    # Gnomowladny's Wikstrom: the near eye's white highlight; his scowling brow back above it
    # (two pixels flat, then two lower toward his nose), off the top of the eye.
    'wikstrom': [(22, 8, WHITE), (20, 6, (216, 160, 120)), (21, 6, BLACK), (22, 6, BLACK),
                 (19, 7, BLACK), (20, 7, BLACK), (21, 7, (240, 208, 184)), (22, 7, (216, 160, 120))],
}


# Faces copied pixel for pixel when fitted, not voted on (the vote drops one-pixel eyes, glints and
# teeth): the box in the figure's own (cropped) coordinates, each fitted pixel its nearest source pixel.
# Emma's face: her covered eye's glint, her other eye, her grin.
FACE_NEAREST = {'emma': (16, 3, 37, 19), 'mable': (14, 0, 42, 22)}

# Palettes picked by hand where the 15-colour cut merges what matters: Mable's pale skin went
# grey-brown, her glasses took the coat's shade and her skirt's pink pattern vanished
FRONT_PALETTES = {
    'mable': [(3, 2, 5), (34, 35, 38), (58, 58, 64), (94, 88, 98), (196, 196, 218), (253, 254, 254),
              (23, 75, 106), (21, 121, 157), (67, 171, 211),                  # hair
              (241, 211, 191), (213, 161, 127), (122, 80, 67),                # skin
              (169, 178, 176), (227, 213, 113), (205, 93, 116)],              # glasses, skirt
}
# source colours sent to a palette colour by hand (nearest-colour would send Mable's mid skin shade
# to her skirt's pink)
FRONT_REMAP = {'mable': {(179, 122, 99): (213, 161, 127), (197, 167, 150): (213, 161, 127)}}


def nearest_face(fig, fr, box):
    """Redo the fitted front's face box by nearest-pixel sampling (the same placement as ndp.fit64)."""
    a = fig.crop(fig.getbbox())
    k = min(1.0, 64 / a.width, 64 / a.height)
    ox, oy = (64 - round(a.width * k)) // 2, 64 - round(a.height * k)
    x0, y0, x1, y1 = box
    for Y in range(oy + int(y0 * k), oy + int(y1 * k) + 1):
        for X in range(ox + int(x0 * k), ox + int(x1 * k) + 1):
            sx, sy = int((X - ox + 0.5) / k), int((Y - oy + 0.5) / k)
            if 0 <= sx < a.width and 0 <= sy < a.height:
                fr.putpixel((X, Y), a.getpixel((sx, sy)))


def make_fronts():
    figs = {}
    for f in (front_taunie_urbain, front_lida_naveen, front_korrina_gym, front_korrina_modern, front_leaders,
              front_emma_mable):
        figs.update(f())
    out = {}
    for name, fig in figs.items():
        fr = ndp.fit64(fig)
        if name in FACE_NEAREST:
            nearest_face(fig, fr, FACE_NEAREST[name])
        for x, y, c in FRONT_FIXES.get(name, []):
            fr.putpixel((x, y), c + (255,))
        remap = FRONT_REMAP.get(name, {})
        if remap:
            px = fr.load()
            for y in range(64):
                for x in range(64):
                    if px[x, y][3] >= 128 and px[x, y][:3] in remap:
                        px[x, y] = remap[px[x, y][:3]] + (255,)
        pal = [ndp.gba(c) for c in FRONT_PALETTES[name]] if name in FRONT_PALETTES else ndp.palette_of([fr])
        ndp.save_indexed(os.path.join(FRONT, 'pw_kalos_%s.png' % name), [fr], 64, 64, pal)
        out[name] = (fig.size, fr)
    return out


# ---------------------------------------------------------------- overworlds

# Team MZ only have Gen 5 (Taunie, Urbain, Naveen) or Gen 4 (Lida) overworlds. Their Gen 3 ones
# are a Gen 3 NPC's body and face with the character's own hair cut off their sheet and pasted
# on (full size, chin on chin), the gaps between their bigger hair and the smaller Gen 3 face
# filled with hair, and the body recoloured into their clothes.

ROW = {'down': 0, 'left': 1, 'right': 2, 'up': 3}     # rows of the source sheets
STAND = {'down': 0, 'up': 1, 'left': 2}               # standing frames of a Gen 3 walk sheet
FACING = ['down', 'up', 'left', 'down', 'down', 'up', 'up', 'left', 'left']
NECK = 23                                             # first body row of the bases
W = 32                                                # their hair is wider than 16
SHIFT = (W - 16) // 2

# the cooltrainers' hair ramp and hair tie (removed) and skin ramp (kept); make_overworld swaps in
# another base's (BASE_COLOURS) while it builds a design on that base
HAIR = {(164, 139, 238), (106, 82, 189), (65, 57, 98), (172, 65, 57)}
SKIN = [(255, 213, 180), (246, 189, 148), (222, 148, 115), (123, 65, 65), (74, 49, 49)]
COOLTRAINER_COLOURS = (HAIR, SKIN)
BASE_COLOURS = {
    # the Sinnoh project's female scientist (lab coat and glasses): navy hair, Emerald's skin ramp
    'sinnoh/scientist_f': ({(40, 40, 72), (72, 72, 96), (136, 136, 168)},
                           [(248, 208, 184), (240, 192, 152), (216, 152, 112), (120, 64, 64)]),
}
# body colours set by hand where the automatic match goes wrong (Mable's hair hangs over her coat):
# the base's own hair below the neck (the scientist's hangs down her back) takes their hair colours
BODY_FIX = {
    'mable': {(40, 40, 72): (5, 66, 81), (72, 72, 96): (12, 85, 114), (136, 136, 168): (17, 121, 159),
              (232, 232, 248): (248, 248, 248), (184, 184, 216): (206, 206, 206),    # the white lab coat
              (96, 104, 120): (112, 112, 122),
              (144, 48, 72): (226, 80, 109), (80, 24, 32): (49, 51, 65),             # her pink-patterned skirt
              (8, 8, 16): (24, 35, 44)},                                             # dark top and tights
}

# colours in a source's head rows that are clothes, not hair (Lida's hood), and where the pasted
# hair stops (Lida's long hair would otherwise cover her whole back)
NOT_HAIR = {'lida': {(39, 84, 143), (68, 141, 188), (98, 185, 219)}}
HAIR_END = {'lida': NECK}
FIT_HEIGHT = {'clemont'}                 # hair sized to the head's height as well as its width

EYES = {'mable': (166, 190, 192), 'clemont': (248, 248, 248), 'taunie': (74, 138, 202), 'urbain': (74, 138, 202), 'naveen': (104, 54, 143), 'lida': (168, 160, 200)}

DESIGNS = {
    # name: (source sheet, base, neck row in the source frame, face colours (skin first), skin ramp or None)
    'taunie': ('taunie_overworld_gen5.png', 'cooltrainer_f', 20,
               [(243, 202, 190), (178, 128, 127), (134, 103, 101), (248, 248, 248), (74, 138, 202), (22, 18, 22)],
               [(243, 202, 190), (226, 178, 168), (178, 128, 127), (134, 103, 101), (90, 60, 62)]),
    'urbain': ('urbain_overworld_gen5.png', 'cooltrainer_m', 20,
               [(243, 202, 190), (178, 128, 127), (134, 103, 101), (248, 248, 248), (74, 138, 202), (22, 18, 22)],
               [(243, 202, 190), (226, 178, 168), (178, 128, 127), (134, 103, 101), (90, 60, 62)]),
    'naveen': ('naveen_overworld_gen5.png', 'cooltrainer_m', 19,
               [(157, 114, 95), (124, 86, 74), (109, 77, 74), (111, 89, 85), (248, 248, 248), (104, 54, 143)],
               [(157, 114, 95), (140, 100, 84), (124, 86, 74), (84, 53, 50), (60, 40, 38)]),
    'clemont': ('clemont_overworld_gen5.png', 'cooltrainer_m', 18,
                [(243, 202, 190), (248, 208, 184), (196, 142, 141), (248, 248, 248), (208, 208, 224),
                 (122, 66, 66), (96, 104, 120), (145, 84, 72), (142, 77, 65)], None),
    'lida':   ('lida_overworld_gen4_and_art.png', 'cooltrainer_f', 21,
               [(248, 208, 184), (216, 152, 112), (120, 64, 64), (232, 232, 248), (168, 160, 200)], None),
    # Mable (Team Flare's scientist, in her Legends: Z-A look): her teal hair on a lab-coated scientist;
    # her glasses are the base's own
    'mable':  ('mable_overworld_gen5.png', 'sinnoh/scientist_f', 19,
               [(242, 212, 189), (192, 154, 147), (178, 128, 127), (122, 86, 86), (166, 202, 212),
                (166, 190, 192), (156, 179, 176), (189, 201, 197)],
               [(242, 212, 189), (214, 180, 166), (192, 154, 147), (122, 86, 86)]),
}


def pad(frame, w=W):
    out = Image.new('RGBA', (w, 32), T)
    out.alpha_composite(frame, ((w - frame.width) // 2, 0))
    return out


def standing(name):
    """The source's standing frames (32x32 at their true size), feet on row 30, and their necks."""
    f, base, neck = DESIGNS[name][:3]
    im = native(src(f), 2)
    out = {}
    for d, r in ROW.items():
        c = im.crop((0, r * 32, 32, r * 32 + 32))
        b = c.getbbox()
        fr = Image.new('RGBA', (32, 32), T)
        fr.alpha_composite(c, (0, nd.FEET + 1 - b[3]))
        out[d] = (fr, neck + (nd.FEET + 1 - b[3]))
    return out


def cut_hair(name, frame, neck):
    """(hair pixels {(x, y): colour}, face box or None) of a source standing frame: every head pixel
    that isn't the face. The face is its face colours from the first skin row down, plus the dark
    pixels (eyes) between them."""
    face_cols = set(DESIGNS[name][3])
    skin = DESIGNS[name][3][0]
    px = frame.load()
    head = {(x, y): px[x, y][:3] for y in range(neck) for x in range(32) if nd.opaque(px[x, y])}
    eyes = [y for (x, y), c in head.items() if c == EYES[name]]
    face = set()
    top = min(eyes) - 3 if eyes else None             # their hair can share the skin colour:
    if top is not None:                               # the face starts just above the eyes
        for (x, y), c in head.items():
            if y >= top and c in face_cols:
                face.add((x, y))
        for (x, y), c in head.items():
            if y >= top and (x, y) not in face and sum(c) < 120:
                if any((x - k, y) in face for k in (1, 2)) and any((x + k, y) in face for k in (1, 2)):
                    face.add((x, y))
    hair = {p: c for p, c in head.items() if p not in face and c not in NOT_HAIR.get(name, ())}
    sk = [p for p in face if head[p] == skin]
    box = None
    if sk:
        xs = [p[0] for p in sk]; ys = [p[1] for p in sk]
        box = ((min(xs) + max(xs) + 1) / 2, max(ys))       # face centre x, chin row
    return hair, box, (min(eyes) if eyes else None)


def base_face(frame):
    """(pixels kept from a base head: everything but its hair, face centre x and chin row or None)."""
    px = frame.load()
    keep = {}
    for y in range(NECK):
        for x in range(W):
            p = px[x, y]
            if nd.opaque(p) and p[:3] not in HAIR:
                keep[(x, y)] = p[:3]
    sk = [p for p, c in keep.items() if c in SKIN[:3]]
    if len(sk) < 6:
        return keep, None
    xs = [p[0] for p in sk]; ys = [p[1] for p in sk]
    return keep, ((min(xs) + max(xs) + 1) / 2, max(ys))


def scaled_colour_map(base_walk, new_stand):
    """Base body colour -> the character's colour at the same place on their body: each base body
    (below the neck, standing frames) is stretched over the character's body and the colours that
    land on each base colour are counted."""
    co = defaultdict(Counter)
    for d, i in STAND.items():
        a = pad(base_walk[i])
        b, nneck = new_stand[d]
        ab, bb = a.getbbox(), b.getbbox()
        pa, pb = a.load(), b.load()
        ay0, ay1 = NECK, ab[3]
        by0, by1 = nneck, bb[3]
        for y in range(ay0, ay1):
            Y = by0 + int((y - ay0 + 0.5) * (by1 - by0) / (ay1 - ay0))
            for x in range(ab[0], ab[2]):
                p = pa[x, y]
                if not nd.opaque(p):
                    continue
                X = bb[0] + int((x - ab[0] + 0.5) * (bb[2] - bb[0]) / (ab[2] - ab[0]))
                q = pb[min(X, 31), min(Y, 31)]
                if nd.opaque(q):
                    co[p[:3]][q[:3]] += 1
    out = {}
    for c, cnt in co.items():
        # outlines land everywhere on a stretched body: a base colour that isn't itself dark
        # takes the commonest colour that isn't
        dark = lambda k: sum(k) < 90
        pick = [k for k, n in cnt.most_common() if not dark(k)] if not dark(c) else []
        out[c] = pick[0] if pick else cnt.most_common(1)[0][0]
    return out


def head_offset(frame, stand):
    """(dx, dy) of the head in a walking frame relative to its standing frame."""
    best = None
    sp, fp = stand.load(), frame.load()
    for dy in (-2, -1, 0, 1, 2):
        for dx in (-1, 0, 1):
            hit = 0
            for y in range(NECK):
                for x in range(16):
                    X, Y = x + dx, y + dy
                    if nd.opaque(sp[x, y]) and 0 <= X < 16 and 0 <= Y < 32 and nd.opaque(fp[X, Y]) and fp[X, Y][:3] == sp[x, y][:3]:
                        hit += 1
            if best is None or hit > best[0]:
                best = (hit, dx, dy)
    return best[1], best[2]


def new_head(name, d, base_stand, src_stand):
    """The character's head for one facing, in a 32-wide frame aligned with the padded base's
    standing frame: the base face, their hair around it, gaps filled."""
    fr, neck = src_stand
    hair, sbox, eye_y = cut_hair(name, fr, neck)
    keep, bbox_ = base_face(pad(base_stand))
    # the base head's box (its hair included), which their hair is sized and centred to
    bp = pad(base_stand).load()
    bh = [(x, y) for y in range(NECK) for x in range(W) if nd.opaque(bp[x, y])]
    bx0 = min(p[0] for p in bh); bx1 = max(p[0] for p in bh) + 1; by0 = min(p[1] for p in bh)
    hx0 = min(p[0] for p in hair); hx1 = max(p[0] for p in hair) + 1
    hy0 = min(p[1] for p in hair); hy1 = max(p[1] for p in hair) + 1
    # size and centre by the crown (down to the eyes, or the top 60% from behind), so locs and
    # long side hair don't pull it off centre
    crown_end = eye_y if eye_y is not None else hy0 + round(0.6 * (hy1 - hy0))
    crown = [p[0] for p in hair if p[1] < crown_end]
    cx0 = min(crown); cx1 = max(crown) + 1
    im = Image.new('RGBA', (hx1 - hx0, hy1 - hy0), T)
    q = im.load()
    for (x, y), c in hair.items():
        q[x - hx0, y - hy0] = c + (255,)
    k = min(1.0, (bx1 - bx0) / (cx1 - cx0))
    if name in FIT_HEIGHT:                                  # nor taller than the head (+2 rows)
        k = min(k, (NECK + 2 - by0) / (hy1 - hy0))
    sm = ndp.downscale(im, k)
    ox = round((bx0 + bx1) / 2 - ((cx0 + cx1) / 2 - hx0) * k); oy = by0
    sp = sm.load()
    hair = {(x + ox, y + oy): sp[x, y][:3] for y in range(sm.height) for x in range(sm.width)
            if sp[x, y][3] >= 128 and y + oy < HAIR_END.get(name, 32)}
    ox = oy = 0
    head = dict(keep) if bbox_ else {p: c for p, c in keep.items() if p[1] >= NECK - 2}
    for (x, y), c in hair.items():
        X, Y = x + ox, y + oy
        if 0 <= X < W and 0 <= Y < 32 and (X, Y) not in head:
            head[(X, Y)] = c
    hair_at = {(x + ox, y + oy) for (x, y) in hair}
    # fill holes between their hair and the smaller face, row by row, with that row's main hair
    # colour (not a shading line), and shade the hair just above the face like bangs
    light = Counter(c for c in hair.values() if sum(c) >= 150)
    shade = [c for c, n in light.most_common() if 150 <= sum(c) < 480]
    main = Counter(c for c in hair.values() if sum(c) >= 40).most_common(1)[0][0]   # their main hair colour
    rows = defaultdict(list)
    for (x, y) in head:
        rows[y].append(x)
    filled = set()
    for y, xs in rows.items():
        if y >= NECK:
            continue
        row = Counter(head[(X, y)] for X in xs if (X, y) in hair_at and sum(head[(X, y)]) >= sum(main) - 60)
        fill = row.most_common(1)[0][0] if row else main
        for x in range(min(xs), max(xs) + 1):
            if (x, y) not in head and fill:
                head[(x, y)] = fill
                filled.add((x, y))
    skin_now = {p for p, c in keep.items() if c in SKIN[:3]}
    if shade and bbox_:
        for (x, y) in skin_now:
            if (x, y - 1) in filled or ((x, y - 1) in hair_at and (x, y - 1) not in keep):
                head[(x, y - 1)] = shade[0]
    return head


# details the Gen 3 face needs drawing on: Clemont's glasses (white lenses beside his eyes, a grey
# rim above), in the 32-wide head coordinates of the cooltrainer_m base
LENS, RIM = (248, 248, 248), (96, 104, 120)
FACE_DETAILS = {
    'clemont': {
        'down': [(13, 20, LENS), (18, 20, LENS), (13, 19, RIM), (14, 19, RIM), (17, 19, RIM), (18, 19, RIM)],
        'left': [(11, 20, LENS), (11, 19, RIM), (12, 19, RIM)],
    },
}


def make_overworld(name):
    global HAIR, SKIN
    f, base, neck, face_cols, skin = DESIGNS[name]
    HAIR, SKIN = BASE_COLOURS.get(base, COOLTRAINER_COLOURS)
    try:
        return build_overworld(name)
    finally:
        HAIR, SKIN = COOLTRAINER_COLOURS


def build_overworld(name):
    f, base, neck, face_cols, skin = DESIGNS[name]
    walk = nd.frames(nd.load_idx(os.path.join(nd.PEOPLE, base + '.png')), 16)[:9]
    stand = standing(name)
    body = scaled_colour_map(walk, stand)
    body.update(BODY_FIX.get(name, {}))
    skin_map = dict(zip(SKIN, skin)) if skin else {}
    for c in SKIN:                                          # hands and arms stay skin
        body[c] = skin_map.get(c, c)
    heads = {d: new_head(name, d, walk[i], stand[d]) for d, i in STAND.items()}
    for d, pts in FACE_DETAILS.get(name, {}).items():
        for x, y, c in pts:
            heads[d][(x, y)] = c
    out = []
    for i, fr in enumerate(walk):
        d = FACING[i]
        dx, dy = (0, 0) if i < 3 else head_offset(fr, walk[STAND[d]])
        im = Image.new('RGBA', (W, 32), T)
        s, o = pad(fr).load(), im.load()
        for y in range(NECK + dy, 32):                      # body
            for x in range(W):
                p = s[x, y]
                if nd.opaque(p):
                    o[x, y] = body.get(p[:3], p[:3]) + (255,)
        for (x, y), c in heads[d].items():                  # head (and hair hanging over the body)
            X, Y = x + dx, y + dy
            if 0 <= X < W and 0 <= Y < 32:
                o[X, Y] = skin_map.get(c, c) + (255,)
        out.append(im)
    return save_walk(name, out, w=W), []


def gen3_walk(sheet):
    """A Gen 3 style sheet (2x, 4x4 cells of 16x24, rows down/left/right/up) as 9 walking frames."""
    im = native(src(sheet), 2)
    out = []
    for r, c in nd.WALK_ORDER:
        cell = im.crop((c * 16, r * 24, c * 16 + 16, r * 24 + 24))
        b = cell.getbbox()
        fr = Image.new('RGBA', (16, 32), T)
        fr.alpha_composite(cell, (0, nd.FEET + 1 - b[3]))
        out.append(solid(fr))
    return out


def korrina_gym_walk():
    return gen3_walk('korrina_gym_overworld.png')


# leaders and Elite Four with Gen 3 style overworld sheets already
GEN3_OVERWORLDS = ['diantha', 'viola', 'grant', 'ramos', 'valerie', 'wulfric', 'olympia']


def save_walk(name, frames, w=16, recolour=None):
    sheet = Image.new('RGBA', (w * 9, 32), T)
    for i, im in enumerate(frames):
        sheet.alpha_composite(im, (i * w, 0))
    if recolour:
        px = sheet.load()
        for y in range(sheet.height):
            for x in range(sheet.width):
                p = px[x, y]
                if nd.opaque(p) and p[:3] in recolour:
                    px[x, y] = recolour[p[:3]] + (255,)
    hist = Counter(nd.gba(p[:3]) for p in sheet.getdata() if nd.opaque(p))
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    os.makedirs(OW, exist_ok=True)
    nd.save_indexed(os.path.join(OW, name + '.png'), sheet, pal)
    nd.write_pal(os.path.join(PALS, 'pw_kalos_%s.pal' % name), pal)
    return sheet


# Korrina's modern look on her Gym sheet (her modern front: an open-topped pink-and-white visor
# with blue stripes, blonde hair on top, white top and shorts with green trim, light blue belt).
# Rows are counted from the top of her head (it bobs when walking): the helmet's dome becomes
# hair, its band (with the red goggles) the visor, and the body below takes the outfit.
DOME, BAND = 6, 10                    # head rows [0, 6) dome, [6, 10) band; the body from row 12
KORRINA_DOME = {
    (248, 248, 248): (255, 255, 151), (253, 253, 253): (255, 255, 151), (232, 232, 232): (255, 255, 151),
    (197, 205, 205): (255, 255, 151), (160, 153, 150): (216, 214, 124), (142, 137, 134): (216, 214, 124),
    (116, 108, 105): (204, 176, 91), (238, 90, 98): (216, 214, 124), (243, 105, 113): (216, 214, 124),
    (190, 20, 29): (204, 176, 91),
}
KORRINA_BAND = {
    (160, 153, 150): (232, 176, 216), (142, 137, 134): (216, 150, 200), (116, 108, 105): (200, 120, 176),
    (197, 205, 205): (248, 216, 240), (238, 90, 98): (72, 112, 216), (243, 105, 113): (104, 152, 232),
    (190, 20, 29): (48, 72, 168),
}
KORRINA_BODY = {
    (238, 90, 98): (240, 240, 240), (243, 105, 113): (248, 248, 248), (190, 20, 29): (112, 192, 40),
    (197, 205, 205): (120, 192, 232), (116, 108, 105): (176, 176, 192), (160, 153, 150): (216, 216, 224),
}


def korrina_modern(frame):
    out = frame.copy()
    px = out.load()
    top = out.getbbox()[1]
    for y in range(out.height):
        r = y - top
        m = KORRINA_DOME if r < DOME else KORRINA_BAND if r < BAND else {} if r < 12 else KORRINA_BODY
        for x in range(out.width):
            p = px[x, y]
            if not nd.opaque(p):
                continue
            c = p[:3]
            if r < DOME and c == (0, 0, 0):
                # the helmet's inner shading lines: hair outline brown, unless on the silhouette
                edge = any(not (0 <= x + a < out.width and 0 <= y + b < out.height) or not nd.opaque(px[x + a, y + b])
                           for a, b in ((1, 0), (-1, 0), (0, -1)))
                if not edge:
                    px[x, y] = (104, 78, 51, 255)
                continue
            if c in m:
                px[x, y] = m[c] + (255,)
    return out


def make_korrina():
    walk = korrina_gym_walk()
    gym = save_walk('korrina_gym', walk)
    modern = save_walk('korrina', [korrina_modern(f) for f in walk])
    return gym, modern


# ---------------------------------------------------------------- Elite Four from front poses

# Malva, Siebold, Wikstrom and Drasna exist only as one front-facing pose each, in the Pokémon
# World Summit sheet (row 4; by Horo). Facing down they are that pose; their back and side views
# are the cooltrainer's, recoloured (E4_BODY) and edited (E4_EDITS) to match it.

PWS = 'pws_public_sprites.png'
ELITE4 = {
    # name: (x in the sheet, base, first body row of the pose, hair light/mid/dark, face colours)
    'malva':    (0, 'cooltrainer_f', 14, [(247, 163, 204), (228, 111, 166), (166, 73, 127)],
                 {(248, 216, 184), (216, 152, 112), (120, 64, 64), (230, 78, 64), (255, 133, 80)}),
    'siebold':  (32, 'cooltrainer_m', 12, [(245, 236, 176), (245, 236, 176), (205, 166, 131)],   # mostly pale blond
                 {(248, 216, 184), (216, 152, 112), (120, 64, 64)}),
    'wikstrom': (64, 'cooltrainer_m', 12, [(87, 83, 82), (66, 64, 63), (46, 41, 40)],
                 {(248, 216, 184), (216, 152, 112), (120, 64, 64), (240, 198, 84), (204, 145, 61)}),
    'drasna':   (96, 'cooltrainer_f', 13, [(132, 133, 140), (107, 108, 115), (62, 62, 74)],
                 {(248, 216, 184), (216, 152, 112), (120, 64, 64), (72, 48, 48)}),
}
PWS_ROW_Y = 96
LEGS_FROM = 27                     # the feet (bottom four rows) step with the base


def pws_pose(name):
    """(their front pose as a 16x32 frame, feet on row 30; its first body row)."""
    x = ELITE4[name][0]
    cell = src(PWS).crop((x, PWS_ROW_Y, x + 16, PWS_ROW_Y + 30))   # (the next row starts at +31)
    b = cell.getbbox()
    fr = Image.new('RGBA', (16, 32), T)
    off = nd.FEET + 1 - b[3]
    fr.alpha_composite(cell, (0, off))
    return solid(fr), ELITE4[name][2] + off


def body_map_down(base_down, pose, pose_neck):
    """Base body colour -> theirs, the base's down-facing body stretched over their pose's body."""
    co = defaultdict(Counter)
    ab, bb = base_down.getbbox(), pose.getbbox()
    pa, pb = base_down.load(), pose.load()
    for y in range(NECK, ab[3]):
        Y = pose_neck + int((y - NECK + 0.5) * (bb[3] - pose_neck) / (ab[3] - NECK))
        for x in range(ab[0], ab[2]):
            p = pa[x, y]
            if not nd.opaque(p):
                continue
            X = bb[0] + int((x - ab[0] + 0.5) * (bb[2] - bb[0]) / (ab[2] - ab[0]))
            q = pb[min(X, 15), min(Y, 31)]
            if nd.opaque(q):
                co[p[:3]][q[:3]] += 1
    out = {}
    for c, cnt in co.items():
        dark = lambda k: sum(k) < 90
        pick = [k for k, n in cnt.most_common() if not dark(k)] if not dark(c) else []
        out[c] = pick[0] if pick else cnt.most_common(1)[0][0]
    return out


# Their back and side views are the cooltrainer's (so the Gen 3 shapes and walk animation stay),
# recoloured part by part into their outfit (E4_BODY: the base colour -> theirs) and hair and skin,
# then edited where they differ (E4_EDITS: hair shape, glasses, circlet, armour, ribbons...).
# Facing down they are their own front pose, its feet stepping with the base.

BASE_HAIR_RAMP = [(164, 139, 238), (106, 82, 189), (65, 57, 98)]        # cooltrainers' L/M/D
TIE = (172, 65, 57)                                                      # (also the jacket's red)
PWS_SKIN = {(255, 213, 180): (248, 216, 184), (246, 189, 148): (248, 216, 184),
            (222, 148, 115): (216, 152, 112), (123, 65, 65): (120, 64, 64), (74, 49, 49): (72, 48, 48)}
# cooltrainer body colours: (238, 115, 65) jacket, (172, 65, 57) jacket shade, (65, 57, 98) and
# (106, 82, 189) trousers, (164, 139, 238) trouser light
E4_BODY = {
    'malva':    {(238, 115, 65): (87, 83, 82), (172, 65, 57): (66, 64, 63), (106, 82, 189): (230, 78, 64),
                 (65, 57, 98): (166, 50, 44), (164, 139, 238): (230, 78, 64)},
    'siebold':  {(238, 115, 65): (255, 255, 255), (172, 65, 57): (192, 200, 216), (106, 82, 189): (192, 200, 216),
                 (65, 57, 98): (136, 144, 144), (164, 139, 238): (255, 255, 255)},
    'wikstrom': {(238, 115, 65): (213, 215, 219), (172, 65, 57): (147, 141, 138), (106, 82, 189): (147, 141, 138),
                 (65, 57, 98): (87, 83, 82), (164, 139, 238): (213, 215, 219)},
    'drasna':   {(238, 115, 65): (110, 76, 80), (172, 65, 57): (72, 48, 48), (106, 82, 189): (110, 76, 80),
                 (65, 57, 98): (72, 48, 48), (164, 139, 238): (192, 200, 216)},
}


def generic_view(name, frame, dy=0):
    """A base frame in their colours: head rows hair/skin, body rows outfit."""
    hair = ELITE4[name][3]
    hair_map = dict(zip(BASE_HAIR_RAMP, hair))
    out = Image.new('RGBA', (16, 32), T)
    s, o = frame.load(), out.load()
    for y in range(32):
        for x in range(16):
            p = s[x, y]
            if not nd.opaque(p):
                continue
            c = p[:3]
            if c in PWS_SKIN:
                c = PWS_SKIN[c]
            elif y < NECK + dy:
                c = hair[2] if c == TIE else hair_map.get(c, c)
            else:
                c = E4_BODY[name].get(c, c)
            o[x, y] = c + (255,)
    return out


def step_frame(stand, base_stand, base_step, dy, fallback):
    """A walking frame: the standing view bobbed by dy, its legs in the base step's shape, each leg
    pixel coloured like the standing view's pixel where the base's standing frame has that colour."""
    sp, bs, bt = stand.load(), base_stand.load(), base_step.load()
    co = defaultdict(Counter)
    for y in range(LEGS_FROM, 32):
        for x in range(16):
            if nd.opaque(bs[x, y]) and nd.opaque(sp[x, y]):
                co[bs[x, y][:3]][sp[x, y][:3]] += 1
    legs = {c: n.most_common(1)[0][0] for c, n in co.items()}
    out = Image.new('RGBA', (16, 32), T)
    o = out.load()
    for y in range(32):
        for x in range(16):
            if y + dy < LEGS_FROM and 0 <= y + dy < 32 and nd.opaque(sp[x, y]):
                o[x, y + dy] = sp[x, y]
    for y in range(LEGS_FROM, 32):
        for x in range(16):
            if nd.opaque(bt[x, y]):
                c = bt[x, y][:3]
                o[x, y] = legs.get(c, fallback.get(c, c)) + (255,)
    return out


def make_elite4(name):
    x, base, _, hair, face = ELITE4[name]
    walk = nd.frames(nd.load_idx(os.path.join(nd.PEOPLE, base + '.png')), 16)[:9]
    pose, neck = pws_pose(name)
    body = body_map_down(walk[0], pose, neck)
    out = []
    for i, fr in enumerate(walk):
        d = FACING[i]
        dx, dy = (0, 0) if i < 3 else head_offset(fr, walk[STAND[d]])
        if d == 'down':
            out.append(pose if i == 0 else step_frame(pose, walk[0], fr, dy, body))
        else:
            out.append(edit(name, d, generic_view(name, fr, dy), dx, dy))
    return save_walk(name, out)


def edit(name, d, im, dx, dy):
    """Their edits (E4_EDITS) on a view, moved with the head's bob."""
    keys = dict(E4_SKIN, **E4_KEYS[name])
    px = im.load()
    for y0, rows in E4_EDITS.get(name, {}).get(d, []):
        for r, row in enumerate(rows):
            assert len(row) == 16, (name, d, y0 + r)
            for x, ch in enumerate(row):
                X, Y = x + dx, y0 + r + dy
                if ch == ' ' or not (0 <= X < 16 and 0 <= Y < 32):
                    continue
                px[X, Y] = T if ch == '.' else keys[ch] + (255,)
    return im


# edit pixels: ' ' keep, '.' clear, K outline, s/S/k skin, the rest per character
E4_SKIN = {'K': (0, 0, 0), 's': (248, 216, 184), 'S': (216, 152, 112), 'k': (120, 64, 64)}
E4_KEYS = {
    'malva':    {'P': (247, 163, 204), 'p': (228, 111, 166), 'q': (166, 73, 127), 'r': (120, 64, 64),
                 'g': (66, 64, 63), 'G': (87, 83, 82), 'R': (230, 78, 64), 'o': (255, 133, 80)},
    'siebold':  {'H': (245, 236, 176), 'h': (205, 166, 131), 'j': (120, 89, 61), 'd': (72, 48, 48),
                 'W': (255, 255, 255), 'w': (192, 200, 216), 'g': (136, 144, 144), 'B': (72, 94, 148),
                 'b': (162, 197, 242)},
    'wikstrom': {'h': (87, 83, 82), 'm': (66, 64, 63), 'n': (46, 41, 40), 'Y': (240, 198, 84),
                 'y': (204, 145, 61), 'A': (213, 215, 219), 'a': (147, 141, 138), 'W': (252, 252, 252)},
    'drasna':   {'L': (132, 133, 140), 'l': (107, 108, 115), 'm': (84, 85, 89), 'n': (62, 62, 74),
                 'W': (252, 252, 252), 'D': (110, 76, 80), 'd': (72, 48, 48), 'w': (192, 200, 216)},
}

E4_EDITS = {
    'malva': {           # the base's ponytail is hers; her glasses from the side
        'left': [(20, [
            "    ooo         ",
            "    oKo         ",
        ])],
    },
    'siebold': {         # curls inside his hair
        'up': [(14, [
            "    hj    jh    ",
            "                ",
            "  hj   hj   jh  ",
            "                ",
            "     jh   hj    ",
        ])],
        'left': [(14, [
            "     hj   jh    ",
            "                ",
            "       hj   jh  ",
        ])],
    },
    'wikstrom': {        # spikes at the sides of his hair; his crest and scowl from the side
        'up': [(12, [
            " K            K ",
            "KhK          KhK",
            " Km          mK ",
        ]), (26, [
            "      YyyY      ",
        ])],
        'left': [(13, [
            "              K ",
            "             KhK",
            "              K ",
            "  Y             ",
            "  YYY           ",
            "  Ky            ",
            "     KK         ",
            "                ",
            "    kk          ",
        ])],
    },
    'drasna': {          # medium-length wavy hair (no ponytail), her white ribbons
        'up': [(11, [
            "......nnnn......",
            "....nnlLLlnn....",
            "...nlLLllLLln...",
            "..nlLllllllLln..",
            "..nlllllllllln..",
            ".nWWllllllllWWn.",
            ".nWWllllllllWWn.",
            ".nlllmllllmllln.",
            ".KnlmllllllmlnK.",
            "   nmlmllmlmn   ",
            "  KnmnmmmmnmnK  ",
            "   KnnKnnKnnK   ",
        ]), (27, [
            "   KdDDDDDDdK   ",
            "    KdDDDDdK    ",
        ])],
        'left': [(11, [
            "................",
            "......nnnnn.....",
            "....nnlLLLlnn...",
            "...nlLLllllLln..",
            "...nlLllllllLln.",
            "..nlllllllllWWn.",
            "..nnllllllllWWn.",
            "..nlnlnllllllln.",
            "..kssnnlllmllln.",
            "..ksssnlmlllmln.",
            "..kssKsnmllmlmn.",
            "...kskSSnmmlmn..",
            "....kSSSKnKnK...",
        ]), (27, [
            "     KdDDdK     ",
        ])],
    },
}


# ---------------------------------------------------------------- preview

def preview(path, fronts, ows):
    Z = 3
    fw = len(fronts) * (64 * Z + 8)
    ow_h = len(ows) * (32 * Z + 6)
    img = Image.new('RGB', (max(fw, 9 * 32 * Z + 80), 64 * Z + 30 + ow_h), (115, 197, 164))
    d = ImageDraw.Draw(img)
    x = 0
    for name, (size, fr) in fronts.items():
        img.paste(fr.resize((64 * Z, 64 * Z), Image.NEAREST), (x, 14), fr.resize((64 * Z, 64 * Z), Image.NEAREST))
        d.text((x + 2, 1), '%s (from %dx%d)' % (name, size[0], size[1]), fill=(0, 0, 0))
        x += 64 * Z + 8
    y = 64 * Z + 30
    for name, sheet in ows.items():
        b = sheet.resize((sheet.width * Z, 32 * Z), Image.NEAREST)
        img.paste(b, (80, y), b)
        d.text((2, y + 10), name, fill=(0, 0, 0))
        y += 32 * Z + 6
    img.save(path)


def main():
    fronts = make_fronts()
    ows = {}
    for n in DESIGNS:
        sheet, log = make_overworld(n)
        ows[n] = sheet
        print(n, 'overworld done')
    for n in GEN3_OVERWORLDS:
        ows[n] = save_walk(n, gen3_walk(n + '_overworld.png'))
    for n in ELITE4:
        ows[n] = make_elite4(n)
    gym, modern = make_korrina()
    ows['korrina_gym'] = gym
    if modern is not None:
        ows['korrina'] = modern
    if len(sys.argv) > 1:
        preview(sys.argv[1], fronts, ows)
    print('fronts:', ', '.join('%s %dx%d' % (n, s[0], s[1]) for n, (s, fr) in fronts.items()))


if __name__ == '__main__':
    main()
