"""Shadow Pokémon story graphics, from the owner's art in graphics/shadow_wip/source/.

Team Rocket Cipher grunts (cipher_grunt_fronts.png): a 160x104 pixel-art picture stretched to
1536x1024 (9.6 x 9.85 per pixel), both grunts on a black background with a purple glow.
  1. Rebuild the native 160x104 picture (each cell's middle 5x5 median).
  2. Key out the glow: flood the 3x-reduced picture from the edges through dark, smoothly changing
     pixels; a native pixel is background when most of its middle is.
  3. The male faces left; mirror him, then mirror his chest R back.
  4. Shrink to fit 64x64 by dropping the rows and columns most like their neighbour (spread out),
     which keeps one-pixel lines such as the R and the eyes; a plain 0.77 nearest shrink loses them.
  5. 15 colours picked by hand (the automatic cut lost the skin, hair and red).

Their overworlds are Emerald's Rocket grunt walk sheets (rocket_m.png, rocket_f.png) redrawn: the
cap darkened, grey guards over the ears sweeping back, the jacket made the black suit with grey shoulder
pads, the orange R shirt a grey chest plate with a red R, grey forearm and shin armour with purple
trim, and the female's red hair pink with dark stockings in place of bare legs. Rows are counted
from the top of the cap (it bobs when walking).

Emma's overworld: emma_overworld.py (her old Gen 3 sheet, emma_overworld_gen3.png, with her Gen 5 bob from
emma_overworld_gen5.png shrunk onto the head), cut into the 9 walking frames.

Run from the repo root: python3 tools/pokemon_world/shadow_gfx.py
"""
import math
import os
import sys
from PIL import Image, ImageOps

sys.path.insert(0, os.path.dirname(__file__))
import kalos_gfx as kg          # noqa: E402
import new_design_pics as ndp  # noqa: E402
import new_designs as nd  # noqa: E402
import big_pics  # noqa: E402
from collections import Counter  # noqa: E402

SRC = 'graphics/shadow_wip/source/'
FRONT = 'graphics/trainers/front_pics/'
PEOPLE = 'graphics/object_events/pics/people/'
OW = PEOPLE + 'pw_shadow/'
PALS = 'graphics/object_events/palettes/'
NX, NY = 160, 104

PAL = {
    'f': [(14, 12, 14), (34, 28, 35), (52, 46, 59), (72, 62, 80), (109, 97, 120),            # outline, suit
          (142, 132, 147), (180, 168, 183), (229, 218, 226), (246, 240, 241),                 # armour, white
          (169, 54, 50), (253, 212, 190), (232, 174, 152), (205, 96, 150), (130, 69, 102),     # R red, skin, hair
          (165, 89, 206)],                                                                    # purple trim
    'm': [(15, 14, 16), (31, 28, 35), (48, 42, 54), (74, 64, 82), (109, 97, 119), (87, 80, 94),
          (135, 125, 142), (187, 174, 189), (236, 226, 231),
          (173, 57, 52), (251, 208, 187), (224, 160, 137),
          (165, 89, 206), (228, 196, 240), (60, 52, 67)],
}


# Each sheet's pixel grid: (width of a pixel, left offset, height, top offset, columns, rows).
GRUNT_GRID = (1536 / NX, 0, 1024 / NY, 0, NX, NY)
VESPER_GRID = (9.64, 3.1, 9.54, 8.3, 159, 106)


def native(im, grid=GRUNT_GRID):
    PX, PHX, PY, PHY, nx, ny = grid
    px = im.load(); W, H = im.size
    out = Image.new('RGBA', (nx, ny)); op = out.load()
    for j in range(ny):
        for i in range(nx):
            cx, cy = PHX + (i + 0.5) * PX, PHY + (j + 0.5) * PY
            cs = [px[min(W - 1, int(cx + dx)), min(H - 1, int(cy + dy))] for dx in (-2, -1, 0, 1, 2) for dy in (-2, -1, 0, 1, 2)]
            op[i, j] = tuple(sorted(c[k] for c in cs)[12] for k in range(3)) + (255,)
    return out


def background(im, grid=GRUNT_GRID, tol=14):
    small = kg.block_median(im, 3)
    w, h = small.size; px = small.load()
    d = lambda a, b: sum(abs(a[i] - b[i]) for i in range(3))
    bg = [[False] * w for _ in range(h)]
    st = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    for x, y in st:
        bg[y][x] = True
    while st:
        x, y = st.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            u, v = x + dx, y + dy
            if 0 <= u < w and 0 <= v < h and not bg[v][u] and d(px[u, v], px[x, y]) <= tol and max(px[u, v][:3]) < 140:
                bg[v][u] = True; st.append((u, v))
    PX, PHX, PY, PHY = grid[:4]
    rx, ry = w / im.width, h / im.height           # full size to the reduced picture
    return lambda i, j: sum(bg[min(h - 1, int((PHY + (j + fy) * PY) * ry))][min(w - 1, int((PHX + (i + fx) * PX) * rx))]
                            for fx in (0.3, 0.5, 0.7) for fy in (0.3, 0.5, 0.7)) > 4


def cut(im, grid=GRUNT_GRID):
    """The sheet's native picture with the glowing background keyed out."""
    nat = native(im, grid); is_bg = background(im, grid); px = nat.load()
    for j in range(grid[5]):
        for i in range(grid[4]):
            if is_bg(i, j):
                px[i, j] = (0, 0, 0, 0)
    return nat


def unmirror_r(m):
    px = m.load(); W = m.width
    red = [(x, y) for y in range(10, 40) for x in range(int(W * .3), int(W * .75))
           if px[x, y][3] and px[x, y][0] > 140 and px[x, y][1] < 90 and px[x, y][2] < 90]
    box = (min(p[0] for p in red), min(p[1] for p in red), max(p[0] for p in red) + 1, max(p[1] for p in red) + 1)
    m.paste(ImageOps.mirror(m.crop(box)), box[:2])
    return m


def _cost(a, b):
    if a[3] < 128 and b[3] < 128:
        return 0
    if (a[3] < 128) != (b[3] < 128):
        return 400
    return sum(abs(a[i] - b[i]) for i in range(3))


def _keep(lines, n):
    """Indices of the n lines kept when the lines most like their neighbour are dropped."""
    keep = list(range(len(lines)))
    while len(keep) > n:
        best = None
        for j in range(len(keep) - 1):
            c = sum(_cost(p, q) for p, q in zip(lines[keep[j]], lines[keep[j + 1]]))
            if j + 1 < len(keep) - 1 and keep[j + 2] - keep[j + 1] > 1:
                c += 300
            if keep[j + 1] - keep[j] > 1:
                c += 300
            if best is None or c < best[0]:
                best = (c, j + 1)
        keep.pop(best[1])
    return keep


def _drop(lines, n):
    return [lines[k] for k in _keep(lines, n)]


def carve64(fig):
    a = fig.crop(fig.getbbox())
    k = min(64 / a.width, 64 / a.height)
    H, W = round(a.height * k), round(a.width * k)
    rows = _drop([[a.getpixel((x, y)) for x in range(a.width)] for y in range(a.height)], H)
    cols = _drop([list(c) for c in zip(*rows)], W)
    out = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    ox, oy = (64 - W) // 2, 64 - H
    for x, col in enumerate(cols):
        for y, p in enumerate(col):
            out.putpixel((ox + x, oy + y), p)
    return out


def cipher_grunts():
    f, m = kg.figures(cut(Image.open(SRC + 'cipher_grunt_fronts.png').convert('RGBA')), 2)
    m = unmirror_r(ImageOps.mirror(m))
    for g, fig in (('f', f), ('m', m)):
        fr = kg.solid(carve64(fig))
        ndp.save_indexed(FRONT + 'pw_cipher_grunt_%s.png' % g, [fr], 64, 64, [ndp.gba(c) for c in PAL[g]])


# Vesper, the Kanto Cipher Admin (vesper.png: her design on the left, her battle sprite on the right).
# She is 91 pixels tall, so the shrink drops nearly a third of the rows; her raised open hand and the
# ball floating over it sit in columns that are mostly empty, so they are left out of the shrink and put
# back at its scale: the hand nearest-sampled, its wrist where her arm's kept columns end; the ball
# (8 pixels, chopped flat by any sampling) redrawn as a clean 6x6 one the same height above the hand.
VESPER_HAND = (46, 21, 59, 31)
VESPER_BALL = (49, 13, 57, 21)
VESPER_BALL_PIX = ('.OOOO.', 'OLPPPO', 'OPPPPO', 'OKKRKO', 'OWWWGO', '.OOOO.')
VESPER_BALL_COLOURS = {'O': (32, 26, 31), 'L': (228, 186, 248), 'P': (180, 92, 220), 'K': (48, 37, 47),
                       'R': (153, 48, 57), 'W': (243, 228, 233), 'G': (175, 152, 173)}
VESPER_PAL = [(32, 26, 31), (48, 37, 47), (66, 52, 65), (91, 78, 91),                  # outline, black suit
              (139, 118, 139), (175, 152, 173), (211, 192, 205), (243, 228, 233),      # coat shades, white
              (96, 49, 107), (144, 72, 160), (192, 102, 230), (228, 186, 248),         # purples
              (153, 48, 57), (252, 218, 198), (208, 168, 48)]                          # R red, skin, eye gold


def vesper_front():
    fig = kg.figures(cut(Image.open(SRC + 'vesper.png').convert('RGBA'), VESPER_GRID), 2)[1]
    fig = fig.crop(fig.getbbox())
    W, H = fig.size
    k = min(64 / W, 64 / H); w, h = round(W * k), round(H * k); ox, oy = (64 - w) // 2, 64 - h
    work = fig.copy(); wp = work.load()
    for x0, y0, x1, y1 in (VESPER_BALL, VESPER_HAND):
        for x in range(x0, x1):
            for y in range(y0, y1):
                wp[x, y] = (0, 0, 0, 0)
    rows = _keep([[work.getpixel((x, y)) for x in range(W)] for y in range(H)], h)
    cols = _keep([[work.getpixel((x, y)) for y in rows] for x in range(W)], w)
    fr = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    for X, sx in enumerate(cols):
        for Y, sy in enumerate(rows):
            fr.putpixel((ox + X, oy + Y), work.getpixel((sx, sy)))
    hx0, hy0, hx1, hy1 = VESPER_HAND
    ax = ox + sum(1 for c in cols if c < hx0)
    ay = oy + sum(1 for r in rows if r < hy1) - round((hy1 - hy0) * k)
    for Y in range(round((hy1 - hy0) * k)):
        for X in range(round((hx1 - hx0) * k)):
            p = fig.getpixel((hx0 + int((X + 0.5) / k), hy0 + int((Y + 0.5) / k)))
            if p[3] >= 128:
                fr.putpixel((ax + X, ay + Y), p)
    bx = ax + round((VESPER_BALL[0] - hx0) * k)
    by = ay + round((hy1 - hy0) * k) - round((hy1 - VESPER_BALL[1]) * k)
    for Y, row in enumerate(VESPER_BALL_PIX):
        for X, ch in enumerate(row):
            if ch != '.':
                fr.putpixel((bx + X, by + Y), VESPER_BALL_COLOURS[ch] + (255,))
    ndp.save_indexed(FRONT + 'pw_cipher_admin_vesper.png', [kg.solid(fr)], 64, 64, [ndp.gba(c) for c in VESPER_PAL])


# Her second battle sprite, the front-facing design (the sheet's left figure), for alternating with
# the first in her battles. Both hands are left out of the shrink and put back at its scale, each joined
# to where its arm's kept columns end: the raised hand holding the ball (the ball redrawn round, as in
# the first) and the open lowered hand.
VESPER_ALT_BOXES = [((0, 15, 10, 27), 'right', 'bottom'),   # raised hand and ball: her arm joins on the right
                    ((45, 44, 57, 53), 'left', 'top')]       # open lowered hand: hangs off her wrist on the left


def vesper_front_alt():
    fig = kg.figures(cut(Image.open(SRC + 'vesper.png').convert('RGBA'), VESPER_GRID), 2)[0]
    fig = fig.crop(fig.getbbox())
    W, H = fig.size
    k = min(64 / W, 64 / H); w, h = round(W * k), round(H * k); ox, oy = (64 - w) // 2, 64 - h
    work = fig.copy(); wp = work.load()
    for (x0, y0, x1, y1), _, _ in VESPER_ALT_BOXES:
        for x in range(x0, x1):
            for y in range(y0, y1):
                wp[x, y] = (0, 0, 0, 0)
    rows = _keep([[work.getpixel((x, y)) for x in range(W)] for y in range(H)], h)
    cols = _keep([[work.getpixel((x, y)) for y in rows] for x in range(W)], w)
    fr = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    for X, sx in enumerate(cols):
        for Y, sy in enumerate(rows):
            fr.putpixel((ox + X, oy + Y), work.getpixel((sx, sy)))
    mx = lambda x: ox + sum(1 for c in cols if c < x)
    my = lambda y: oy + sum(1 for r in rows if r < y)
    placed = []
    for (x0, y0, x1, y1), ax, ay in VESPER_ALT_BOXES:
        bw, bh = round((x1 - x0) * k), round((y1 - y0) * k)
        X0 = mx(x0) if ax == 'left' else mx(x1) - bw
        Y0 = my(y0) if ay == 'top' else my(y1) - bh
        placed.append((X0, Y0))
        for Y in range(bh):
            for X in range(bw):
                p = fig.getpixel((x0 + int((X + 0.5) / k), y0 + int((Y + 0.5) / k)))
                if p[3] >= 128:
                    fr.putpixel((X0 + X, Y0 + Y), p)
    bx, by = placed[0][0] + round(1 * k), placed[0][1]          # the ball sits 1 pixel into the box, at its top
    for Y, row in enumerate(VESPER_BALL_PIX):
        for X, ch in enumerate(row):
            if ch != '.':
                fr.putpixel((bx + X, by + Y), VESPER_BALL_COLOURS[ch] + (255,))
    ndp.save_indexed(FRONT + 'pw_cipher_admin_vesper_alt.png', [kg.solid(fr)], 64, 64, [ndp.gba(c) for c in VESPER_PAL])


OUTL = (16, 14, 18)
SK = [(255, 213, 180), (246, 189, 148), (222, 148, 115)]
CAP_HI, CAP, CAP_DK = (109, 97, 120), (72, 62, 80), (52, 46, 59)
SUIT = (34, 28, 35)
AR_L, AR_M, AR_D = (229, 218, 226), (180, 168, 183), (142, 132, 147)
RED, PURPLE = (169, 54, 50), (165, 89, 206)
PINK, PINK_DK = (205, 96, 150), (130, 69, 102)
DOWN, UP, LEFT = (0, 3, 4), (1, 5, 6), (2, 7, 8)

def cipher_overworld(g):
    """The Rocket grunt's walk sheet (rocket_m/f) redrawn in the Cipher uniform."""
    src = Image.open(PEOPLE + 'rocket_%s.png' % g)
    out = Image.new('RGBA', src.size, (0, 0, 0, 0)); op = out.load()
    for f in range(9):
        t = 11 if f < 3 else 12
        for y in range(32):
            for x in range(16):
                i = src.getpixel((f * 16 + x, y))
                if i == 0: continue
                r = y - t
                c = None
                if i == 0xf: c = OUTL
                elif i in (1, 2, 3): c = SK[i - 1] if r < 16 or g == 'm' else (SUIT if r == 16 else AR_M)
                elif i == 4: c = PINK_DK if r < 11 else SUIT
                hair = g == 'f' and i in (8, 9, 0xa) and r <= 12 and (f in UP or x <= 3 or x >= 12 or (f in LEFT and x >= 8))
                if c: pass
                elif hair: c = {8: PINK, 9: PINK_DK, 0xa: PINK_DK}[i]
                elif r < 7 or (r == 7 and f in LEFT):          # cap
                    c = {0xc: CAP_HI, 0xd: CAP, 7: CAP_DK, 6: CAP_DK}.get(i, OUTL)
                elif r <= 10:                                   # hair under the cap / around the face
                    if g == 'f': c = {0xc: PINK, 0xd: PINK, 7: PINK_DK, 6: PINK}.get(i, OUTL)
                    else: c = {0xc: CAP_DK, 0xd: CAP_DK, 7: SUIT, 6: CAP_DK}.get(i, OUTL)
                elif r <= 12:                                   # shoulders
                    c = {0xc: AR_L, 0xd: AR_M, 7: SUIT, 6: SUIT, 8: AR_L, 9: RED, 0xa: AR_D, 0xb: AR_M, 0xe: AR_L}.get(i, OUTL)
                elif r <= 15:                                   # torso, arms
                    c = {0xc: CAP_DK, 0xd: SUIT, 7: SUIT, 6: SUIT, 8: AR_L, 9: RED, 0xa: AR_D, 0xb: AR_M, 0xe: AR_L}.get(i, OUTL)
                else:                                           # legs, boots
                    c = {0xc: AR_M, 0xd: AR_M if r >= 17 else SUIT, 7: SUIT, 6: SUIT, 8: AR_L, 9: RED, 0xa: AR_D, 0xb: AR_L, 0xe: AR_L}.get(i, OUTL)
                op[f * 16 + x, y] = c + (255,)
        # the grey guards over the ears, sweeping back: on both sides from the front and back, one
        # pointing back past the head from the side
        if f in LEFT:
            parts = [(9, t + 8, 1, ((0, 0, AR_L), (1, 0, AR_L), (2, -1, AR_L), (3, -2, AR_L),
                                    (0, 1, AR_M), (1, 1, AR_M), (2, 0, AR_M), (3, -1, AR_D)))]
        else:
            ear = ((0, -1, AR_L), (0, 0, AR_L), (0, 1, AR_M), (-1, -2, AR_L), (-1, -1, AR_M))
            parts = [(2, t + 6, 1, ear), (13, t + 6, -1, ear)]
        pts = set()
        for ex, ey, s_, shape in parts:
            for dx, dy, c in shape:
                X, Y = f * 16 + ex + (dx if s_ == 1 or f in LEFT else -dx), ey + dy
                op[X, Y] = c + (255,); pts.add((X, Y))
        for X, Y in pts:
            for u, v in ((X + 1, Y), (X - 1, Y), (X, Y + 1), (X, Y - 1)):
                if (u, v) not in pts and 0 <= v < 32 and f * 16 <= u < f * 16 + 16 and op[u, v][3] == 0:
                    op[u, v] = OUTL + (255,)
        # the chest plate: light, with a red R mark
        for y in range(32):
            for x in range(16):
                i = src.getpixel((f * 16 + x, y))
                if i in (8, 9) and y - t >= 11 and not (g == 'f' and (f in UP or x <= 3 or x >= 12 or (f in LEFT and x >= 8)) and y - t <= 12):
                    op[f * 16 + x, y] = AR_L + (255,)
        if f in DOWN:
            ys = [y for y in range(32) for x in range(16) if src.getpixel((f * 16 + x, y)) in (8, 9) and y - t >= 12 and 5 <= x <= 10]
            cx = 7 if f == 0 else (6 if f == 3 else 8) if g == 'm' else 7
            cxs = sorted({x for y in range(32) for x in range(5, 11) if src.getpixel((f * 16 + x, y)) in (8, 9) and y - t >= 12})
            x0 = cxs[0] + 1; y0 = min(ys)
            for x in range(cxs[0], cxs[-1] + 1):
                op[f * 16 + x, y0 - 1] = AR_L + (255,)
            R = ('XX.', 'X.X', 'XX.', 'X.X')            # a 3x4 R filling the plate's height
            rx = cxs[0] + (len(cxs) - 3 + 1) // 2
            for dy, row in enumerate(R):
                for dx, ch in enumerate(row):
                    if ch == 'X':
                        op[f * 16 + rx + dx, y0 - 1 + dy] = RED + (255,)
        # purple trim: the shin armour's top row
        for x in range(16):
            for y in range(t + 16, 32):
                if op[f * 16 + x, y][:3] == AR_M:
                    if y > 0 and op[f * 16 + x, y - 1][:3] != AR_M:
                        op[f * 16 + x, y] = PURPLE + (255,)
                    break
    return out


def cipher_overworlds():
    os.makedirs(OW, exist_ok=True)
    for g in 'mf':
        sheet = cipher_overworld(g)
        hist = Counter(nd.gba(p[:3]) for p in sheet.get_flattened_data() if nd.opaque(p))
        pal = [(115, 197, 164)] + nd.quantize(hist)
        while len(pal) < 16:
            pal.append((0, 0, 0))
        nd.save_indexed(OW + 'cipher_grunt_%s.png' % g, sheet, pal)
        nd.write_pal(PALS + 'pw_shadow_cipher_grunt_%s.pal' % g, pal)


# Vesper's overworld is Ariana's (HGSS's Rocket Executive: white uniform, R on the chest, short swept
# hair) redrawn: her spiky top tuft cut for a smooth bob, the red hair white with a purple streak,
# a purple eyepiece over her left eye, the uniform an open white coat with purple lining over a black
# suit with the red R (the R on the coat's back from behind), long coat tails, dark gloves, white boots.
V_OUTL = (32, 26, 31)
V_HAIR_D, V_HAIR = (139, 118, 139), (211, 192, 205)
V_STREAK = (144, 72, 160)
V_COAT_L, V_COAT, V_COAT_D = (243, 228, 233), (211, 192, 205), (175, 152, 173)
V_HAIR_L = V_COAT_L
V_SUIT, V_SUIT_M, V_SUIT_L = (48, 37, 47), (66, 52, 65), (91, 78, 91)
V_PURPLE, V_PURPLE_L, V_RED, V_GOLD = (144, 72, 160), (192, 102, 230), (153, 48, 57), (208, 168, 48)
V_SK = {4: (222, 153, 115), 6: (246, 194, 156), 7: (123, 64, 65)}
V_MAP = {1: V_HAIR_D, 2: V_HAIR, 3: V_HAIR_L, 5: V_OUTL, 8: V_GOLD, 9: V_SUIT_M, 0xa: V_COAT_D, 0xb: V_COAT_L,
       0xc: V_SUIT, 0xd: V_PURPLE_L, 0xe: V_SUIT_L, 0xf: V_COAT}
V_DOWN, V_UP, V_LEFT = (0, 3, 4), (1, 5, 6), (2, 7, 8)

def vesper_overworld():
    """Ariana's walk sheet (hns/ariana.png) redrawn as Vesper."""
    src = Image.open('graphics/object_events/pics/hns/ariana.png')
    out = Image.new('RGBA', src.size, (0, 0, 0, 0)); op = out.load()
    for f in range(9):
        top = min(y for y in range(32) for x in range(16) if src.getpixel((f * 16 + x, y)))
        for y in range(32):
            for x in range(16):
                i = src.getpixel((f * 16 + x, y))
                if not i or y < top + 2: continue          # the spiky tuft goes: a smooth bob
                op[f * 16 + x, y] = (V_SK.get(i) or V_MAP[i]) + (255,)
        # the hair's darkest shade is its outline where it meets the outside (the tuft's gone too)
        for y in range(32):
            for x in range(16):
                if src.getpixel((f * 16 + x, y)) == 1 and op[f * 16 + x, y][3]:
                    edge = any(not (0 <= x + dx < 16) or op[f * 16 + x + dx, y + dy][3] == 0
                               for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                    if edge:
                        op[f * 16 + x, y] = V_OUTL + (255,)
        t = top + 2
        for x in range(16):
            if op[f * 16 + x, t][3]:
                op[f * 16 + x, t] = V_OUTL + (255,)
        T = top                                  # rows below are counted from the base's own head top
        for y in range(top + 14, 32):            # dark gloves on her hands
            for x in range(16):
                if src.getpixel((f * 16 + x, y)) in V_SK and op[f * 16 + x, y][3]:
                    op[f * 16 + x, y] = (V_SUIT_L if src.getpixel((f * 16 + x, y)) != 7 else V_SUIT_M) + (255,)
        def put(x, y, c):
            op[f * 16 + x, y] = c + (255,)
        def opq(x, y):
            return 0 <= x < 16 and 0 <= y < 32 and op[f * 16 + x, y][3] > 0
        def hairy(x, y):
            return opq(x, y) and op[f * 16 + x, y][:3] in (V_HAIR_D, V_HAIR, V_HAIR_L)
        last = max(y for y in range(32) for x in range(16) if opq(x, y))
        if f in V_DOWN:
            for y in range(T + 14, last + 1):
                for x in range(16):
                    if not opq(x, y) or op[f * 16 + x, y][:3] in (V_OUTL,) or src.getpixel((f * 16 + x, y)) in V_SK:
                        continue
                    if y >= last - 1 and src.getpixel((f * 16 + x, y)) in (0xa, 0xb, 0xf):
                        put(x, y, V_COAT_L)                                     # white boots
                    elif 6 <= x <= 9: put(x, y, V_SUIT)                         # black top and leggings
                    elif x in (5, 10) and y >= T + 16: put(x, y, V_PURPLE)       # the coat's purple lining
            for dy, row in enumerate(('XX.', 'X.X', 'XX.', 'X.X')):          # the red R
                for dx, ch in enumerate(row):
                    if ch == 'X': put(6 + dx + (1 if f == 0 else 0), T + 14 + dy, V_RED)
            for y in range(T + 17, T + 20):                                 # long coat tails, both sides
                for x, ox in ((3, 2), (12, 13)):
                    if not opq(x, y): put(x, y, V_COAT_L if y < T + 19 else V_PURPLE)
                    if not opq(ox, y): put(ox, y, V_OUTL)
            for x in (2, 3, 12, 13):
                if not opq(x, T + 20): put(x, T + 20, V_OUTL)
            put(9, T + 10, V_PURPLE_L); put(10, T + 10, V_PURPLE); put(9, T + 11, V_PURPLE); put(10, T + 11, V_PURPLE_L)  # eyepiece
            for y in range(T + 5, T + 9):                                     # the purple streak in her fringe
                if hairy(4, y): put(4, y, V_PURPLE)
        elif f in V_UP:
            for y in range(T + 14, last + 1):
                for x in range(16):
                    if opq(x, y) and op[f * 16 + x, y][:3] in (V_SUIT_M, V_SUIT_L, V_SUIT) and 5 <= x <= 10 and y <= T + 17:
                        put(x, y, V_COAT_L)                                     # the coat's back
            for dy, row in enumerate(('XX.', 'X.X', 'XX.', 'X.X')):          # the R on her coat's back
                for dx, ch in enumerate(row):
                    if ch == 'X': put(6 + dx + (1 if f == 1 else 0), T + 14 + dy, V_RED)
            for y in range(T + 17, T + 20):
                for x, ox in ((3, 2), (12, 13)):
                    if not opq(x, y): put(x, y, V_COAT_L if y < T + 19 else V_PURPLE)
                    if not opq(ox, y): put(ox, y, V_OUTL)
            for x in (2, 3, 12, 13):
                if not opq(x, T + 20): put(x, T + 20, V_OUTL)
            for y in range(T + 5, T + 10):
                if hairy(11, y): put(11, y, V_PURPLE)
        else:
            put(5, T + 10, V_PURPLE_L); put(5, T + 11, V_PURPLE)                 # eyepiece
            right = {y: max([x for x in range(16) if opq(x, y)] or [8]) for y in range(T + 15, T + 20)}
            for y in range(T + 16, T + 20):                                 # the coat tail trailing behind
                reach = right[T + 15] + (y - T - 15)                         # flaring out towards the hem
                for x in range(right[y] + 1, min(15, reach + 1)):
                    put(x, y, V_COAT_L if y < T + 19 else V_PURPLE)
                if reach + 1 < 16 and not opq(reach + 1, y): put(min(15, reach + 1), y, V_OUTL)
            for x in range(right[T + 15], 16):
                if opq(x, T + 19) and not opq(x, T + 20): put(x, T + 20, V_OUTL)
    return out


def vesper_overworld_save():
    sheet = vesper_overworld()
    hist = Counter(nd.gba(p[:3]) for p in sheet.get_flattened_data() if nd.opaque(p))
    assert len(hist) <= 15, len(hist)
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    os.makedirs(OW, exist_ok=True)
    nd.save_indexed(OW + 'vesper.png', sheet, pal)
    nd.write_pal(PALS + 'pw_shadow_vesper.pal', pal)



def emma_overworld_save():
    """Emma's modern overworld (emma_overworld.py: her old Gen 3 sheet with her Gen 5 bob) as 9 walking frames."""
    import emma_overworld
    sheet = emma_overworld.build()                      # 4x4 cells of 32x32, the old 16x24 cell at (8, 4)
    frames = []
    for r, c in nd.WALK_ORDER:
        cell = sheet.crop((c * 32 + 8, r * 32 + 4, c * 32 + 24, r * 32 + 28))
        fr = Image.new('RGBA', (16, 32), (0, 0, 0, 0))
        fr.alpha_composite(cell, (0, nd.FEET + 1 - 24))
        frames.append(fr)
    out = Image.new('RGBA', (16 * 9, 32), (0, 0, 0, 0))
    for i, fr in enumerate(frames):
        out.alpha_composite(fr, (i * 16, 0))
    # 16 colours: the two near-blacks (16,16,16) and (16,24,24) merge
    hist = Counter(nd.gba(p[:3]) for p in out.get_flattened_data() if nd.opaque(p))
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    os.makedirs(OW, exist_ok=True)
    nd.save_indexed(OW + 'emma.png', out, pal)
    nd.write_pal(PALS + 'pw_shadow_emma.pal', pal)


# ---------------------------------------------------------------------------------------------
# The Shadow story's battle partners' back sprites (the owner's sheets in source/backs/): five 80x80 frames each,
# either smoothly enlarged in a strip on black or transparency (Lorelei, Blaine, Janine, Koga: shrunk straight to
# 64x64) or 2x in a purple-lined grid (Blue, Lt. Surge, Erika; Red's row isn't used: rebuilt at 80x80, then shrunk
# to 64x64 by dropping the rows and columns most like their neighbour, the same ones in all five frames, so nothing
# jumps). 15 colours shared by the five frames. Written to graphics/trainers/back_pics/pw_shadow_<name>.png (64x320).
BACKS = SRC + 'backs/'
BACK_OUT = 'graphics/trainers/back_pics/'
STRIP_BACKS = {'lorelei': 'lorelei_back.png', 'blaine': 'blaine_back.png', 'janine': 'janine_back.png',
               'koga': 'koga_back.png'}
GRID_BACKS = {'blue': ('red_blue_back.png', 1), 'surge': ('surge_erika_back.png', 0),
              'erika': ('surge_erika_back.png', 1)}


def _bg(p):
    # the background is transparent or black; the outlines are very dark reds and browns, so only (almost)
    # pure black counts
    return p[3] < 128 or max(p[:3]) <= 8


def strip_frames(path):
    """Five 64x64 frames from a strip. Its art is finer than a sprite's pixels (smoothly enlarged, no clean
    pixel grid), so the five figures are shrunk straight down (area-averaged, the background kept out of the
    edges): one scale and one placement for all five (nothing jumps), the figures as tall as the frame allows
    and standing on its bottom edge like the other back sprites."""
    im = Image.open(path).convert('RGBA')
    w, h = im.size
    side = w / 5
    px = im.load()
    for y in range(h):
        for x in range(w):
            if _bg(px[x, y]):
                px[x, y] = (0, 0, 0, 0)
    slots = [im.crop((round(f * side), 0, round((f + 1) * side), h)) for f in range(5)]
    boxes = [sl.getbbox() for sl in slots]
    x0, y0 = min(b[0] for b in boxes), min(b[1] for b in boxes)
    x1, y1 = max(b[2] for b in boxes), max(b[3] for b in boxes)
    k = min(62 / (y1 - y0), 68 / (x1 - x0))
    W, H = round((x1 - x0) * k), round((y1 - y0) * k)
    frames = []
    for sl in slots:
        sq = sl.crop((x0, y0, x1, y1))
        r, g, b, a = sq.split()
        pm = Image.merge('RGB', [Image.composite(c, Image.new('L', sq.size, 0), a) for c in (r, g, b)])
        small, sa = pm.resize((W, H), Image.BOX), a.resize((W, H), Image.BOX)
        fr = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
        ox, oy = (64 - W) // 2, 64 - H
        for y in range(H):
            for x in range(W):
                al = sa.getpixel((x, y))
                if al >= 110 and 0 <= ox + x < 64:
                    c = small.getpixel((x, y))
                    fr.putpixel((ox + x, oy + y), tuple(min(255, v * 255 // al) for v in c) + (255,))
        frames.append(fr)
    return frames


def grid_frames(path, row):
    im = Image.open(path).convert('RGBA')
    frames = []
    for f in range(5):
        cell = im.crop((2 + 162 * f, 2 + 162 * row, 162 + 162 * f, 162 + 162 * row))
        fr = cell.resize((80, 80), Image.NEAREST)
        fr = Image.eval(fr, lambda v: v)
        out = Image.new('RGBA', (80, 80), (0, 0, 0, 0))
        for y in range(80):
            for x in range(80):
                p = fr.getpixel((x, y))
                if p[3] >= 128:
                    out.putpixel((x, y), p[:3] + (255,))
        frames.append(out)
    return frames


def back64(frames):
    """The five 80x80 frames shrunk to 64x64 with the same rows and columns dropped in each."""
    rows = [sum(([fr.getpixel((x, y)) for x in range(80)] for fr in frames), []) for y in range(80)]
    keep_y = _keep(rows, 64)
    cols = [sum(([fr.getpixel((x, y)) for y in keep_y] for fr in frames), []) for x in range(80)]
    keep_x = _keep(cols, 64)
    out = []
    for fr in frames:
        o = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
        for j, y in enumerate(keep_y):
            for i, x in enumerate(keep_x):
                o.putpixel((i, j), fr.getpixel((x, y)))
        out.append(o)
    return out


def save_back(name, frames):
    sheet = Image.new('RGBA', (64, 64 * 5), (0, 0, 0, 0))
    for k, fr in enumerate(frames):
        sheet.alpha_composite(fr, (0, 64 * k))
    hist = Counter(nd.gba(p[:3]) for p in sheet.get_flattened_data() if p[3] >= 128)
    pal = [(115, 197, 164)] + nd.quantize(hist)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    nd.save_indexed(BACK_OUT + 'pw_shadow_%s.png' % name, sheet, pal)


def partner_backs():
    for name, f in STRIP_BACKS.items():
        save_back(name, strip_frames(BACKS + f))
    for name, (f, row) in GRID_BACKS.items():
        save_back(name, back64(grid_frames(BACKS + f, row)))


# The Johto chapter's battle partners' backs, redrawn at Gen 3 scale on the nearest Heart & Soul / Kanto back
# (each 64x64 frame; their four frames and a fifth, the first again):
#   Silver: Ethan's back (ethan_hns.png) with the cap and hair made his long red hair, falling over the collar,
#           the jacket black and the backpack gone.
#   Whitney: Lyra's back (lyra.png) with the hat and pigtails pink hair, the red top white.
#   Ariana: Erika's back (pw_shadow_erika.png) with the bob red and grown past the shoulders, the kimono her white
#           uniform and the obi black.
HAIR_ROWS = 38    # rows above this in a frame are the head


def _remap_frames(src, nframes, head_map, body_map, pal_set):
    im = Image.open(BACK_OUT + src)
    pal = im.getpalette()[:48]
    for i, rgb in pal_set.items():
        pal[i * 3:i * 3 + 3] = list(rgb)
    px = im.load()
    for k in range(nframes):
        for y in range(64):
            for x in range(64):
                v = px[x, y + 64 * k]
                m = head_map if y < HAIR_ROWS else body_map
                if v in m:
                    px[x, y + 64 * k] = m[v]
    return im, pal


def _grow_hair(im, nframes, hair, dark, length, rows=HAIR_ROWS):
    """long hair: below the head, each column with hair at its foot grows down over the body (not past it)"""
    px = im.load()
    hairs = set(hair) | {dark}
    for k in range(nframes):
        for x in range(64):
            foot = None
            for y in range(rows - 1, -1, -1):
                if px[x, y + 64 * k] in hairs:
                    foot = y
                    break
            if foot is None or foot < rows - 12:
                continue
            n = length + (3 if x % 4 == 1 else 0) - (2 if x % 5 == 3 else 0)
            for y in range(foot + 1, min(foot + 1 + n, 64)):
                if px[x, y + 64 * k] == 0:
                    break
                px[x, y + 64 * k] = dark if y == foot + n or y == 63 else hair[0]
        # outline the grown locks where they meet the body
        for y in range(rows, 64):
            for x in range(1, 63):
                v = px[x, y + 64 * k]
                if v == hair[0] and (px[x - 1, y + 64 * k] not in hairs or px[x + 1, y + 64 * k] not in hairs):
                    px[x, y + 64 * k] = dark


def _save_indexed_back(name, im, pal, nframes):
    sheet = Image.new('P', (64, 64 * 5), 0)
    sheet.putpalette(pal + [0] * (768 - len(pal)))
    for k in range(5):
        src = k if k < nframes else 0
        sheet.paste(im.crop((0, 64 * src, 64, 64 * src + 64)), (0, 64 * k))
    sheet.info['transparency'] = 0
    sheet.save(BACK_OUT + 'pw_shadow_%s.png' % name)


def johto_backs():
    # Silver, from Ethan: 1/3/4/5 in the head are the cap and hair -> his reds; the jacket black
    head = {3: 3, 5: 1, 4: 4, 1: 1, 12: 3, 13: 1, 7: 1, 6: 4, 14: 3}
    body = {7: 7, 6: 6, 14: 14, 13: 7, 5: 14, 4: 6, 3: 14}
    pal = {1: (200, 48, 48), 3: (120, 24, 32), 4: (240, 104, 88), 7: (52, 52, 64), 6: (96, 96, 112),
           14: (28, 28, 36), 15: (200, 48, 48)}
    im, p = _remap_frames('ethan_hns.png', 4, head, body, pal)
    im.putpalette(p + [0] * (768 - len(p)))
    _grow_hair(im, 4, [1], 3, 6)
    _save_indexed_back('silver', im, p, 4)
    # Whitney, from Lyra: the hat (1, 4) and its red band, and the hair -> pinks; the red top white
    head = {1: 7, 4: 8, 10: 7, 9: 8, 11: 12, 7: 7, 8: 8, 12: 12}
    body = {10: 1, 9: 9, 11: 11}
    pal = {7: (248, 152, 192), 8: (216, 96, 152), 12: (128, 40, 88), 1: (244, 244, 244), 9: (200, 200, 212),
           11: (128, 128, 140)}
    im, p = _remap_frames('lyra.png', 4, head, body, pal)
    im.putpalette(p + [0] * (768 - len(p)))
    _save_indexed_back('whitney', im, p, 4)
    # Ariana, from Erika: the hair red and long; the kimono white, the obi and hairband black
    head = {1: 1, 2: 2, 4: 14}
    body = {13: 13, 12: 12, 11: 11, 4: 4, 14: 14}
    pal = {1: (136, 32, 40), 2: (216, 72, 64), 13: (240, 240, 244), 12: (200, 200, 210), 11: (140, 140, 152),
           4: (56, 56, 64), 14: (24, 24, 32)}
    im, p = _remap_frames('pw_shadow_erika.png', 5, head, body, pal)
    im.putpalette(p + [0] * (768 - len(p)))
    _grow_hair(im, 5, [2], 1, 10, rows=30)
    _save_indexed_back('ariana', im, p, 5)


# The Hoenn and Sinnoh chapters' Cipher grunts (cipher_magma_grunts.png, cipher_aqua_grunts.png,
# cipher_galactic_grunts.png): each 1312x1199, a male and a female on black, pixel art enlarged 4 times
# (each figure about 285 of its own pixels tall). Kept to the art's own proportions:
#   1. Back to its own pixels (a quarter size, each 4x4 block's corner), the black keyed out from the edges.
#   2. 15 colours chosen from the figure's own pixels (the head counted five times, so the hair, skin and
#      eyes keep theirs); every pixel matched to them.
#   3. Shrunk to 72 rows: each pixel its block's commonest colour (dark pixels counted at 0.85, so thin
#      lines don't swallow the fills), then lone specks given their neighbours'
#      colour when it's of a like brightness (so emblems and lines stay), so flat areas stay flat; then a dark outline around the figure.
#   4. The head, too small to survive the shrink, is Gen 3's own: the same team's grunt head (Emerald's
#      Magma and Aqua grunts, the Sinnoh import's Galactic grunts) put on the new body at its chin, and the
#      Cipher uniform's details added (GRUNT_HEADS). The Aqua girl's body is mirrored first, so she faces the player.
#   Saved 96x96 (GRUNT_PIC), the figure about 72 rows tall: Gen 3's 64x64 pictures hold about 60; 15 colours.
GRUNT_OUTLINE = (24, 20, 28)
GRUNT_ROWS = 72        # the most the battle screen has room for above the opponents' platform
GRUNT_PIC = 96          # drawn larger than Gen 3's 64x64, so the art keeps its detail (TRAINER_FRONT_PIC_BIG)
GRUNT_DARK_WEIGHT = .85
# The heads: (old picture, its head's box (left, top, right, bottom; the bottom row the chin), the chin's
# middle column there, the new body's chin (column, row), the new body's columns cleared above its chin,
# the earpiece (side, and the ear unit's top inner corner, in the old picture's place), the details).
GRUNT_HEADS = {
    ('magma', 'm'): ('magma_grunt_m', (20, 7, 40, 24), 30, (49, 36), (41, 61), ('r', 37, 17), ('horns', (24, 12), (36, 12))),
    ('magma', 'f'): ('magma_grunt_f', (28, 3, 44, 19), 33, (44, 36), (36, 55), ('r', 39, 12), ('horns', (30, 7), (39, 7))),
    ('aqua', 'm'): ('aqua_grunt_m', (25, 6, 46, 21), 33, (48, 36), (42, 63), ('r', 38, 14), ('mask',)),
    ('aqua', 'f'): ('aqua_grunt_f', (20, 3, 45, 19), 33, (47, 37), (36, 58), ('l', 28, 13), ('pink',)),
    ('galactic', 'm'): ('aqua_grunt_m', (25, 15, 40, 20), 33, (49, 35), (40, 59), ('r', 38, 14), ('galactic', (27, 37), (6, 2))),
    ('galactic', 'f'): ('magma_grunt_f', (27, 10, 42, 19), 33, (45, 36), (36, 58), ('l', 29, 13, 'up'), ('galactic', (29, 37), (7, 0))),
}
# The Cipher headset's earpiece: the art's own, its grey pixels taken from the Magma man in
# cipher_magma_grunts.png (100-119, 34-58 at its own size) and shrunk 2.6 times (the art's face to Emerald's),
# each cell its pixels' brightness: W light, S mid, D dark. A wedge from the ear up and out. Drawn for the
# right side (mirrored for the left), placed by its row at eye level (GRUNT_FIN_TOP) at the head's side (the
# entry's fin: side, x, y in the old picture's place); outlined after the head is on: black where it borders
# the background (Gen 3's way: no outline across the head).
GRUNT_FIN_SHADE = ['.....DS.',
                   '....SWS.',
                   '...WWS..',
                   '.WWWSD..',
                   'WWSSD...',
                   'WSDD....',
                   'DDD.....',
                   'DD......',
                   'D.......']
GRUNT_FIN = [''.join('#' if c != '.' else '.' for c in r) for r in GRUNT_FIN_SHADE]
GRUNT_FIN_TOP = 5      # the row at eye level
# A head facing the player (not turned) shows its earpiece edge-on: the same wedge stood upright along the side
# of the head, leaning out only at its tip ('up' in the entry's fin).
GRUNT_FIN_UP_SHADE = ['..WS',
                      '.WWS',
                      '.WSD',
                      'WWSD',
                      'WSD.',
                      'WSD.',
                      'SDD.',
                      'DD..',
                      'D...']
# The Magma hood's horns (the art's), dark grey: the left one (mirrored for the right), placed by its
# bottom inner corner.
GRUNT_HORN = ['K...',
              'KK..',
              'KHK.',
              'KHHK',
              'KHHK']
GRUNT_FIN_COLS = {'K': (16, 16, 24), 'W': (224, 224, 232), 'S': (160, 160, 176), 'D': (104, 104, 120),
                  'H': (80, 72, 88)}
# The Aqua man's domino mask (the art's): the skin across his eyes' row and the one below, darkened; his
# grin's teeth. (row, columns) in the old picture's place.
GRUNT_MASK = ((15, 16), (27, 37), (56, 52, 72))
GRUNT_TEETH = ((18, (31, 32, 33)), (255, 255, 255))
GRUNT_NECK = 3        # rows of the old picture's neck and collar taken below the chin, so the head joins the body
GRUNT_NECK_HALF = 5
GRUNT_SKIN = {(255, 222, 205), (238, 180, 148), (197, 139, 106)}
# The Galactic grunts: the Sinnoh import's Galactic heads hide the man's eyes under his fringe and turn the
# woman's away, so their faces are Emerald's (the Aqua man's, the Magma woman's) under the Galactic man's
# bowl cut (GRUNT_GALACTIC_HAIR, moved by the entry's offset). Outside the face's columns, the face picture's
# bandana, hood and collar are left out and its hair turned teal (the woman's long hair, her bob).
GRUNT_GALACTIC_HAIR = ('sinnoh/galactic_grunt_m', (19, 5, 34, 12))
GRUNT_BOB = ((72, 104, 120), (72, 160, 168))   # the woman's bob: its outer and inner columns
GRUNT_GALACTIC_DROP = {(57, 57, 57), (90, 131, 189), (65, 90, 139), (139, 172, 213),
                       (139, 49, 65), (222, 82, 98), (189, 57, 74)}
GRUNT_GALACTIC_TEAL = {(106, 74, 74): (72, 104, 120), (57, 57, 65): (72, 104, 120),
                       (65, 74, 115): (72, 160, 168), (82, 98, 148): (104, 208, 200)}
# The Aqua woman's hair, red in Emerald, the art's pinker red.
GRUNT_PINK = {(255, 106, 98): (240, 104, 140), (205, 82, 74): (208, 72, 112), (164, 74, 65): (152, 48, 84)}


def _key_black(im, thr=24):
    W, H = im.size; px = im.load()
    bg = bytearray(W * H)
    st = [(x, y) for x in range(W) for y in (0, H - 1)] + [(x, y) for y in range(H) for x in (0, W - 1)]
    st = [(x, y) for x, y in st if max(px[x, y][:3]) <= thr]
    for x, y in st:
        bg[y * W + x] = 1
    while st:
        x, y = st.pop()
        for u, v in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= u < W and 0 <= v < H and not bg[v * W + u] and max(px[u, v][:3]) <= thr:
                bg[v * W + u] = 1; st.append((u, v))
    out = im.convert('RGBA'); op = out.load()
    for y in range(H):
        for x in range(W):
            if bg[y * W + x]:
                op[x, y] = (0, 0, 0, 0)
    return out


def _grunt_shrink(fig, H=GRUNT_ROWS, ncol=15, dark=GRUNT_DARK_WEIGHT):
    Wd = round(fig.width * H / fig.height)
    a = fig.split()[3]
    rgb = Image.new('RGB', fig.size, (0, 0, 0)); rgb.paste(fig, mask=a)
    data, al = list(rgb.get_flattened_data()), list(a.get_flattened_data())
    hh = int(fig.height * .2)
    body = [c for c, t in zip(data, al) if t > 128]
    head = [data[i] for i in range(fig.width * hh) if al[i] > 128]
    samp = Image.new('RGB', (len(body) + 4 * len(head), 1)); samp.putdata(body + head * 4)
    q = samp.quantize(ncol, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    qi = rgb.quantize(palette=q, dither=Image.Dither.NONE)
    pal = q.getpalette()
    qp, ap = qi.load(), a.load()
    out = Image.new('RGBA', (Wd, H)); op = out.load()
    sx, sy = fig.width / Wd, fig.height / H
    for y in range(H):
        for x in range(Wd):
            x0, x1 = int(x * sx), max(int(x * sx) + 1, int((x + 1) * sx))
            y0, y1 = int(y * sy), max(int(y * sy) + 1, int((y + 1) * sy))
            cnt = Counter(); tot = opaque = 0
            for yy in range(y0, min(y1, fig.height)):
                for xx in range(x0, min(x1, fig.width)):
                    tot += 1
                    if ap[xx, yy] > 128:
                        opaque += 1
                        i = qp[xx, yy]
                        cnt[i] += dark if sum(pal[i * 3:i * 3 + 3]) < 150 else 1.
            if opaque * 2 >= tot and cnt:
                i = cnt.most_common(1)[0][0]
                op[x, y] = tuple(pal[i * 3:i * 3 + 3]) + (255,)
    # specks: a pixel whose four neighbours are at least three of one other colour takes that colour (twice)
    for _ in range(3):
        src = out.copy(); sp = src.load()
        for y in range(1, H - 1):
            for x in range(1, Wd - 1):
                if not sp[x, y][3]:
                    continue
                nb = Counter(sp[u, v] for u, v in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))
                c, n = nb.most_common(1)[0]
                if n >= 3 and c != sp[x, y] and c[3] and abs(sum(c[:3]) - sum(sp[x, y][:3])) < 150:
                    op[x, y] = c
    fr = Image.new('RGBA', (GRUNT_PIC, GRUNT_PIC), (0, 0, 0, 0)); fr.alpha_composite(out, ((GRUNT_PIC - Wd) // 2, GRUNT_PIC - 1 - H))
    fp = fr.load()
    add = [(x, y) for y in range(GRUNT_PIC) for x in range(GRUNT_PIC) if not fp[x, y][3] and any(
        0 <= u < GRUNT_PIC and 0 <= v < GRUNT_PIC and fp[u, v][3] and fp[u, v][:3] != GRUNT_OUTLINE
        for u, v in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))]
    for x, y in add:
        fp[x, y] = GRUNT_OUTLINE + (255,)
    return fr


def _grunt_head(fr, key):
    """Puts the old grunt head (with the Cipher details) on the shrunk body fr."""
    src, (hx0, hy0, hx1, chin), mid, (nx, ny), (cx0, cx1), fin, extra = GRUNT_HEADS[key]
    side, fx, fy = fin[:3]
    raw = Image.open(FRONT + src + '.png').convert('RGB')
    bg = raw.getpixel((0, 0)); op = raw.load()
    head = {}
    for y in range(hy0, chin + GRUNT_NECK + 1):
        for x in range(hx0, hx1 + 1):
            # below the chin, only the neck and collar (GRUNT_NECK_HALF either side of the chin's middle)
            if op[x, y] != bg and (y <= chin or abs(x - mid) <= GRUNT_NECK_HALF):
                head[x, y] = op[x, y]
    # no outline under the chin: the neck carries on below it
    for x in range(hx0, hx1 + 1):
        if head.get((x, chin)) == (0, 0, 0) and head.get((x, chin + 1)) not in (None, (0, 0, 0)):
            head[x, chin] = head[x, chin + 1]
    if 'mask' in extra:
        rows, (m0, m1), col = GRUNT_MASK
        for y in rows:
            for x in range(m0, m1 + 1):
                if head.get((x, y)) in GRUNT_SKIN:
                    head[x, y] = col
        (ty, cols), tc = GRUNT_TEETH
        for x in cols:
            head[x, ty] = tc
    if extra and extra[0] == 'galactic':
        _, (f0, f1), (ox, oy) = extra
        out = {}
        for (x, y), c in head.items():
            if f0 <= x <= f1:
                out[x, y] = c if c == (106, 74, 74) else GRUNT_GALACTIC_TEAL.get(c, c)   # brown: lashes, mouth
            elif f0 - 2 <= x <= f1 + 2 and c not in GRUNT_GALACTIC_DROP and c != (0, 0, 0):
                out[x, y] = GRUNT_GALACTIC_TEAL.get(c, c)
        head = out
        if key[1] == 'f':   # her bob: two columns of hair each side of the face, down to the chin
            for y in range(hy0 + 2, chin):
                for x, c in ((f0 - 2, GRUNT_BOB[0]), (f0 - 1, GRUNT_BOB[1]), (f1 + 1, GRUNT_BOB[1]), (f1 + 2, GRUNT_BOB[0])):
                    head[x, y] = c
        hsrc, (a0, b0, a1, b1) = GRUNT_GALACTIC_HAIR
        hr = Image.open(FRONT + hsrc + '.png').convert('RGB'); hp = hr.load(); hbg = hp[0, 0]
        for y in range(b0, b1 + 1):
            for x in range(a0, a1 + 1):
                if hp[x, y] != hbg:
                    head[x + ox, y + oy] = hp[x, y]
        # the outline, redrawn around the new head (not below the chin, where the neck goes)
        for (x, y) in list(head):
            for u, v in ((x + 1, y), (x - 1, y), (x, y - 1), (x, y + 1)):
                if (u, v) not in head and v <= chin and head[x, y] != (0, 0, 0):
                    head[u, v] = (0, 0, 0)
    if 'pink' in extra:
        head = {k: GRUNT_PINK.get(c, c) for k, c in head.items()}
    if extra and extra[0] == 'horns':
        (lx, ly), (rx, ry) = extra[1:]
        hh, hw = len(GRUNT_HORN), len(GRUNT_HORN[0])
        for j, row in enumerate(GRUNT_HORN):
            for i, ch in enumerate(row):
                if ch != '.':
                    head[lx - hw + 1 + i, ly - hh + 1 + j] = GRUNT_FIN_COLS[ch]
                    head[rx + hw - 1 - i, ry - hh + 1 + j] = GRUNT_FIN_COLS[ch]
    px = fr.load()
    for y in range(ny + 1):
        for x in range(cx0, cx1 + 1):
            px[x, y] = (0, 0, 0, 0)
    dx, dy = nx - mid, ny - chin
    for (x, y) in head:   # the body's own collar, where the old neck goes
        if y > chin:
            px[x + dx, y + dy] = (0, 0, 0, 0)
    for (x, y), c in head.items():
        px[x + dx, y + dy] = c + (255,)
    drawn = {(x + dx, y + dy) for x, y in head}
    # the earpiece, over the head; its outline black against the background, dark silver against the head
    shade = GRUNT_FIN_UP_SHADE if 'up' in fin[3:] else GRUNT_FIN_SHADE
    fw = len(shade[0])
    ox = fx + dx if side == 'r' else fx + dx - fw + 1
    oy = fy + dy - GRUNT_FIN_TOP
    cells = {}
    for j, row in enumerate(shade):
        sh = row if side == 'r' else row[::-1]
        for i, ch in enumerate(sh):
            if ch != '.':
                cells[ox + i, oy + j] = GRUNT_FIN_COLS[ch]
    for (x, y), c in cells.items():
        px[x, y] = c + (255,); drawn.add((x, y))
    for (x, y) in list(cells):
        for u, v in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if (u, v) in cells or not (0 <= u < GRUNT_PIC and 0 <= v < GRUNT_PIC):
                continue
            if px[u, v][3] == 0:
                px[u, v] = GRUNT_FIN_COLS['K'] + (255,); drawn.add((u, v))
    return fr, drawn


def hoenn_sinnoh_grunts():
    for team in ('magma', 'aqua', 'galactic'):
        sheet = Image.open(SRC + 'cipher_%s_grunts.png' % team).convert('RGB')
        w, h = sheet.size
        nat = _key_black(sheet.resize((w // 4, h // 4), Image.NEAREST, box=(0, 0, w - w % 4, h - h % 4)))
        half = nat.width // 2
        for n, g in enumerate('mf'):
            fig = nat.crop((n * half, 0, n * half + half, nat.height))
            fig = fig.crop(fig.getbbox())
            if (team, g) == ('aqua', 'f'):
                fig = ImageOps.mirror(fig)
            fr, head = _grunt_head(_grunt_shrink(fig), (team, g))
            fr = kg.solid(fr); px = fr.load()
            # one 15-colour picture (a doubles battle has no room for two overlays): the head's pixels counted
            # 40 times, so the faces keep Gen 3's colours
            hist = Counter()
            for y in range(GRUNT_PIC):
                for x in range(GRUNT_PIC):
                    if px[x, y][3] >= 128:
                        hist[nd.gba(px[x, y][:3])] += 40 if (x, y) in head else 1
            pal = [tuple(c) for c in nd.quantize(hist)[:15]]
            for y in range(GRUNT_PIC):
                for x in range(GRUNT_PIC):
                    p = px[x, y]
                    if p[3] >= 128:
                        px[x, y] = min(pal, key=lambda c: sum((c[i] - p[i]) ** 2 for i in range(3))) + (255,)
            big_pics.save_layered(fr, FRONT + 'pw_cipher_%s_grunt_%s.png' % (team, g))   # one layer: no overlay


# The Hoenn chapter's battle partners' backs, recoloured on Emerald's nearest back (64x256, four frames, sBackAnims_Hoenn).
# Steven's back for the men: his hair (indices 9-11 in the top 25 rows) moved to the unused 5, 6 and 12 so it can
#   take its own colours. Maxie: red hair, a red coat. Archie: a blue bandana, a navy wetsuit, darker skin.
#   Wallace: pale teal hair, a white and blue coat.
# May's back for the women: her bandana (10, 11), brown hair (7, 4, 8) and red top (12, 13).
#   Zinnia: black hair and bandana, a dark brown top. Shelly: a blue Aqua bandana, orange-red hair, a blue top.
# Placeholders until they're redrawn by hand.
HOENN_BACKS = {
    'maxie': ('steven', {5: (200, 64, 56), 6: (144, 40, 40), 12: (96, 24, 32), 9: (232, 120, 112), 10: (208, 72, 72),
                         11: (160, 48, 52), 7: (112, 40, 44), 8: (72, 28, 32)}),
    'archie': ('steven', {5: (80, 120, 208), 6: (48, 80, 160), 12: (32, 48, 104), 9: (96, 104, 150), 10: (64, 72, 112),
                          11: (48, 56, 88), 7: (36, 40, 64), 8: (24, 28, 44), 1: (232, 184, 144), 2: (200, 148, 108),
                          3: (160, 112, 80)}),
    'wallace': ('steven', {5: (220, 236, 244), 6: (168, 200, 220), 12: (112, 144, 176), 9: (255, 255, 255),
                           10: (224, 232, 248), 11: (168, 184, 224), 7: (88, 112, 184), 8: (56, 72, 136)}),
    'zinnia': ('may', {10: (72, 64, 72), 11: (40, 36, 44), 7: (88, 80, 88), 4: (56, 48, 56), 8: (32, 28, 36),
                       12: (128, 112, 96), 13: (88, 72, 64)}),
    'shelly': ('may', {10: (80, 120, 208), 11: (48, 80, 160), 7: (232, 104, 64), 4: (184, 64, 48), 8: (120, 40, 40),
                       12: (72, 96, 176), 13: (48, 64, 128)}),
}
STEVEN_HAIR = {9: 5, 10: 6, 11: 12}


def hoenn_backs():
    for name, (base, cols) in HOENN_BACKS.items():
        im = Image.open('graphics/trainers/back_pics/%s.png' % base)
        if base == 'steven':
            px = im.load()
            for f in range(4):
                for y in range(25):
                    for x in range(64):
                        if px[x, 64 * f + y] in STEVEN_HAIR:
                            px[x, 64 * f + y] = STEVEN_HAIR[px[x, 64 * f + y]]
        pal = im.getpalette()[:48]
        for i, c in cols.items():
            pal[i * 3:i * 3 + 3] = [v & ~7 for v in c]
        im.putpalette(pal + [0] * (768 - 48))
        im.save(BACK_OUT + 'pw_shadow_%s.png' % name)


# Cynthia's back: each frame's box on the owner's sheet (x0, x1), how far its floor is below the standing frames', and
# its left edge in the 64x64 frame. CYNTHIA_SCALE makes her 50 pixels tall, beside Red's 48.
CYNTHIA_SCALE = .66
CYNTHIA_FLOOR = 24 + 50 / CYNTHIA_SCALE
CYNTHIA_FRAMES = [(19, 79, 0, 8), (80, 151, 0, 1), (159, 243, 0, 1), (246, 339, 6, 0), (246, 339, 6, 0)]


def sinnoh_backs():
    """Cynthia's back for the Sinnoh multi battles, from the owner's sheet (source/backs/cynthia.png): stand, wind
    up, throw, lunge (held for the fifth frame), as sBackAnims_Kanto plays them. The sheet is shrunk to the player's
    size and cut at the waist: each pixel takes the sheet colour that covers most of it (nothing is blended), a line
    darker than what's round it counting nearly double so outlines and strands stay. The sheet's 23 colours are
    brought to 15 by joining the closest ones."""
    from collections import Counter
    im = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                 '../../graphics/shadow_wip/source/backs/cynthia.png')).convert('RGB')
    bg = im.getpixel((2, 2))
    px = im.load()

    def dist(a, b):
        return 2 * (a[0] - b[0]) ** 2 + 4 * (a[1] - b[1]) ** 2 + 3 * (a[2] - b[2]) ** 2
    count = Counter(c for c in im.get_flattened_data() if c != bg) if hasattr(im, 'get_flattened_data') \
        else Counter(c for c in im.getdata() if c != bg)
    to = {c: c for c in count}
    while len(set(to.values())) > 15:
        cols = sorted(set(to.values()))
        tot = {k: sum(count[c] for c in to if to[c] == k) for k in cols}
        a, b = min(((a, b) for a in cols for b in cols if a < b),
                   key=lambda t: dist(*t) * min(tot[t[0]], tot[t[1]]) ** .5)
        if tot[a] < tot[b]:
            a, b = b, a
        to = {c: a if k == b else k for c, k in to.items()}
    cols = sorted(set(to.values()), key=sum)
    out = Image.new('P', (64, 320), 0)
    q = out.load()
    k = CYNTHIA_SCALE
    for f, (x0, x1, drop, left) in enumerate(CYNTHIA_FRAMES):
        for y in range(64):
            for x in range(64):
                u0, v0 = x0 + (x - left) / k, CYNTHIA_FLOOR + drop - (64 - y) / k
                u1, v1 = u0 + 1 / k, v0 + 1 / k
                cover = Counter()
                for sy in range(math.floor(v0), math.ceil(v1)):
                    for sx in range(math.floor(u0), math.ceil(u1)):
                        c = px[sx, sy] if x0 <= sx < x1 and 0 <= sy < im.height else bg
                        cover[to.get(c)] += (min(u1, sx + 1) - max(u0, sx)) * (min(v1, sy + 1) - max(v0, sy))
                if cover[None] > sum(cover.values()) / 2:
                    continue
                del cover[None]
                mean = sum(sum(c) * a for c, a in cover.items()) / sum(cover.values())
                q[x, 64 * f + y] = 1 + cols.index(
                    max(cover, key=lambda c: cover[c] * (1.9 if sum(c) < mean - 60 else 1)))
    out.putpalette([v for c in [(112, 192, 160)] + cols for v in c] + [0] * (768 - 48))
    out.save('graphics/trainers/back_pics/pw_shadow_cynthia.png')


if __name__ == '__main__':
    cipher_grunts()
    vesper_front()
    vesper_front_alt()
    cipher_overworlds()
    vesper_overworld_save()
    emma_overworld_save()
    partner_backs()
    johto_backs()
    hoenn_sinnoh_grunts()
    hoenn_backs()
    sinnoh_backs()
