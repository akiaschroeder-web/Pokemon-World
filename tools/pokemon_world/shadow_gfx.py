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

Run from the repo root: python3 tools/pokemon_world/shadow_gfx.py
"""
import os
import sys
from PIL import Image, ImageOps

sys.path.insert(0, os.path.dirname(__file__))
import kalos_gfx as kg          # noqa: E402
import new_design_pics as ndp  # noqa: E402

SRC = 'graphics/shadow_wip/source/'
FRONT = 'graphics/trainers/front_pics/'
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


def native(im):
    px = im.load(); sx, sy = im.width / NX, im.height / NY
    out = Image.new('RGBA', (NX, NY)); op = out.load()
    for j in range(NY):
        for i in range(NX):
            cx, cy = (i + 0.5) * sx, (j + 0.5) * sy
            cs = [px[int(cx + dx), int(cy + dy)] for dx in (-2, -1, 0, 1, 2) for dy in (-2, -1, 0, 1, 2)]
            op[i, j] = tuple(sorted(c[k] for c in cs)[12] for k in range(3)) + (255,)
    return out


def background(im, tol=14):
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
    sx, sy = w / NX, h / NY
    return lambda i, j: sum(bg[min(h - 1, int((j + fy) * sy))][min(w - 1, int((i + fx) * sx))]
                            for fx in (0.3, 0.5, 0.7) for fy in (0.3, 0.5, 0.7)) > 4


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


def _drop(lines, n):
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
    return [lines[k] for k in keep]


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
    src = Image.open(SRC + 'cipher_grunt_fronts.png').convert('RGBA')
    nat = native(src); is_bg = background(src); px = nat.load()
    for j in range(NY):
        for i in range(NX):
            if is_bg(i, j):
                px[i, j] = (0, 0, 0, 0)
    f, m = kg.figures(nat, 2)
    m = unmirror_r(ImageOps.mirror(m))
    for g, fig in (('f', f), ('m', m)):
        fr = kg.solid(carve64(fig))
        ndp.save_indexed(FRONT + 'pw_cipher_grunt_%s.png' % g, [fr], 64, 64, [ndp.gba(c) for c in PAL[g]])


if __name__ == '__main__':
    cipher_grunts()
