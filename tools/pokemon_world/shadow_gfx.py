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
import os
import sys
from PIL import Image, ImageOps

sys.path.insert(0, os.path.dirname(__file__))
import kalos_gfx as kg          # noqa: E402
import new_design_pics as ndp  # noqa: E402
import new_designs as nd  # noqa: E402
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


if __name__ == '__main__':
    cipher_grunts()
    vesper_front()
    vesper_front_alt()
    cipher_overworlds()
    vesper_overworld_save()
    emma_overworld_save()
    partner_backs()
    johto_backs()
