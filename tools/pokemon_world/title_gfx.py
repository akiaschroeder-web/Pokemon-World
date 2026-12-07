"""Pokémon World: the title screen's graphics (src/pw_title.c), from the owner's art.

Sources (tools/pokemon_world/title_src/): logo.png, the owner's "Pokémon World" logo, redrawn as
sprite art (flat colours, hard edges, an outline); earth.png,
the Earth seen from space (NASA's Blue Marble), redrawn here as pixel art: each pixel sorted
into ocean, green land, desert or cloud, shaded darker towards the rim (the same all round, so
it still looks right as it turns), with darker coasts, an atmosphere rim and an outline. Writes graphics/pw_title/:
  logo.png + logo.pal + logo.bin   BG1, 4bpp; its tiles share LOGO_PALS 15-colour palettes
                                   (BG palettes 1..LOGO_PALS), picked per tile
  earth.png + earth.pal + earth.bin  BG2, affine 8bpp (one byte per map cell, so at most 256
                                   tiles); its colours are palette entries 128-255
  stars.png + stars.bin            BG0, 4bpp palette 0: tiny stars, each pixel one of
                                   STAR_SHADES colours that src/pw_title.c makes twinkle
and a mock-up of the finished screen (title_mock.png) to check the layout.

Run from the repo: python3 tools/pokemon_world/title_gfx.py [mock.png]
"""
import colorsys
import os
import random
import struct
import sys

sys.path.insert(0, os.path.expanduser('~/pylib'))
from PIL import Image, ImageFilter  # noqa: E402

SRC = 'tools/pokemon_world/title_src'
OUT = 'graphics/pw_title'
LOGO_W = 184                # pixels (a multiple of 8); its height follows the logo's shape
LOGO_PALS = 6
LOGO_PIXEL_COLOURS = 24       # the sprite-art logo's flat colours (shared out over LOGO_PALS)
EARTH_D = 104               # the Earth's diameter in the tiles (13x13 cells), drawn as pixel art
LOGO_Y = 10                 # where src/pw_title.c puts it (mock-up only)
EARTH_COLOURS = 128         # palette entries 128-255
STAR_SHADES = 8             # palette 0 entries 1-8
EARTH_SCALE = 2             # how much src/pw_title.c enlarges it (mock-up only)


def gba(c):
    return tuple((v * 31 + 127) // 255 for v in c[:3])


def rgb(c5):
    return tuple(v * 255 // 31 for v in c5)


def dist(a, b):
    return (a[0] - b[0]) ** 2 * 3 + (a[1] - b[1]) ** 2 * 4 + (a[2] - b[2]) ** 2 * 2


def write_pal(path, colours):
    with open(path, 'w', newline='') as f:
        f.write('JASC-PAL\r\n0100\r\n%d\r\n' % len(colours))
        for c in colours:
            f.write('%d %d %d\r\n' % c)


def write_indexed(path, w, h, pixels, pal, bpp):
    """pixels: palette indices (row major); pal: RGB tuples."""
    im = Image.new('P', (w, h))
    im.putdata(pixels)
    flat = []
    for c in pal[:256]:
        flat += list(c)
    im.putpalette(flat + [0] * (768 - len(flat)))
    im.save(path, bits=bpp)


def quantize(pixels, n):
    """n GBA colours (5-bit tuples) for a list of 5-bit colours (median cut)."""
    uniq = list(set(pixels))
    if len(uniq) <= n:
        return uniq
    im = Image.new('RGB', (len(pixels), 1))
    im.putdata([rgb(p) for p in pixels])
    q = im.quantize(n - 2, method=Image.Quantize.MEDIANCUT)
    pal = q.getpalette()[:3 * (n - 2)]
    out = list({gba(pal[i:i + 3]) for i in range(0, len(pal), 3)})
    # the last two slots go to colours far from all the others (small accents median cut drops)
    while len(out) < n:
        worst = max(uniq, key=lambda c: min(dist(c, p) for p in out))
        if min(dist(worst, p) for p in out) < 24:
            break
        out.append(worst)
    return out


def nearest(c, pal, cache):
    k = (c, tuple(pal))
    if k not in cache:
        cache[k] = min(range(len(pal)), key=lambda i: dist(c, pal[i]))
    return cache[k]


def pixelate(im):
    """The logo as sprite art: hard edges, LOGO_PIXEL_COLOURS flat colours (no dithering), stray
    pixels tidied up and a 1-pixel outline in its darkest colour."""
    W, H = im.size
    px = im.load()
    solid = [[px[x, y][3] >= 128 for x in range(W)] for y in range(H)]
    rgb_im = Image.new('RGB', (W, H), (0, 0, 0))
    rp = rgb_im.load()
    for y in range(H):
        for x in range(W):
            if solid[y][x]:
                rp[x, y] = px[x, y][:3]
    cs = [px[x, y][:3] for y in range(H) for x in range(W) if solid[y][x]]
    sample = Image.new('RGB', (len(cs), 1))
    sample.putdata(cs)
    pal_im = sample.quantize(LOGO_PIXEL_COLOURS, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    flat = pal_im.getpalette()[:3 * LOGO_PIXEL_COLOURS]
    pal = [tuple(flat[i:i + 3]) for i in range(0, len(flat), 3)]
    # small accents (the Poke Ball's red) are too few pixels for median cut: keep any colour
    # that is far from every palette colour
    far = lambda c: min((c[0] - p[0]) ** 2 + (c[1] - p[1]) ** 2 + (c[2] - p[2]) ** 2 for p in pal)
    for _ in range(4):
        worst = max(set(cs), key=far)
        if far(worst) < 40 ** 2:
            break
        pal.append(worst)
    flat = [v for c in pal for v in c]
    pal_im = Image.new('P', (1, 1))
    pal_im.putpalette(flat + [0] * (768 - len(flat)))
    q = rgb_im.quantize(palette=pal_im, dither=Image.Dither.NONE)
    qp = q.load()
    idx = [[qp[x, y] if solid[y][x] else None for x in range(W)] for y in range(H)]
    # a pixel whose four neighbours all agree on another colour takes theirs
    for y in range(1, H - 1):
        for x in range(1, W - 1):
            n = {idx[y][x - 1], idx[y][x + 1], idx[y - 1][x], idx[y + 1][x]}
            if idx[y][x] is not None and len(n) == 1 and None not in n and idx[y][x] not in n:
                idx[y][x] = n.pop()
    dark = min(range(len(pal)), key=lambda i: sum(pal[i]))
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    op = out.load()
    for y in range(H):
        for x in range(W):
            if idx[y][x] is not None:
                op[x, y] = pal[idx[y][x]] + (255,)
            elif any(0 <= x + a < W and 0 <= y + b < H and idx[y + b][x + a] is not None
                     for a in (-1, 0, 1) for b in (-1, 0, 1)):
                op[x, y] = pal[dark] + (255,)
    return out


def logo():
    im = Image.open(os.path.join(SRC, 'logo.png')).convert('RGBA')
    # crop to its solid pixels: the art has a faint haze off its right side that would
    # otherwise push the logo left of centre
    im = im.crop(im.getchannel('A').point(lambda v: 255 if v >= 128 else 0).getbbox())
    w = LOGO_W - 2                                      # room for the outline
    ih = round(im.height * w / im.width)
    h = (ih + 2 + 7) // 8 * 8
    im = im.resize((w, ih), Image.LANCZOS)
    canvas = Image.new('RGBA', (LOGO_W, h), (0, 0, 0, 0))
    canvas.paste(im, (1, (h - ih) // 2))
    im = pixelate(canvas)
    tw, th = LOGO_W // 8, h // 8
    px = im.load()
    tiles = []      # [(tile x, tile y, [5-bit colour or None] * 64)]
    for ty in range(th):
        for tx in range(tw):
            t = []
            for y in range(8):
                for x in range(8):
                    r, g, b, a = px[tx * 8 + x, ty * 8 + y]
                    t.append(gba((r, g, b)) if a >= 128 else None)
            tiles.append((tx, ty, t))
    solid = [t for t in tiles if any(t[2])]
    # first guess: group the tiles by their average colour
    def mean(t):
        cs = [c for c in t if c]
        return tuple(sum(c[i] for c in cs) / len(cs) for i in range(3))
    random.seed(1)
    centres = [mean(t[2]) for t in random.sample(solid, LOGO_PALS)]
    group = {}
    for _ in range(8):
        for t in solid:
            m = mean(t[2])
            group[id(t)] = min(range(LOGO_PALS), key=lambda k: dist(m, centres[k]))
        for k in range(LOGO_PALS):
            ms = [mean(t[2]) for t in solid if group[id(t)] == k]
            if ms:
                centres[k] = tuple(sum(m[i] for m in ms) / len(ms) for i in range(3))
    # then refine: each palette from its tiles' colours, each tile to the palette that fits it best
    cache = {}
    for _ in range(5):
        pals = []
        for k in range(LOGO_PALS):
            cs = [c for t in solid if group[id(t)] == k for c in t[2] if c]
            pals.append(quantize(cs, 15) if cs else [(0, 0, 0)])
        for t in solid:
            group[id(t)] = min(range(LOGO_PALS), key=lambda k: sum(
                dist(c, pals[k][nearest(c, pals[k], cache)]) for c in t[2] if c))
    # the tiles (deduplicated, with flips) and the map
    out_tiles, seen, mapping = [[0] * 64], {}, []
    seen[tuple([0] * 64)] = (0, 0)
    for tile in tiles:
        tx, ty, t = tile
        if not any(t):
            mapping.append(0)
            continue
        k = group[id(tile)]
        idx = [1 + nearest(c, pals[k], cache) if c else 0 for c in t]
        entry = None
        for flip, f in ((0, lambda a: a), (1, lambda a: [a[y * 8 + 7 - x] for y in range(8) for x in range(8)]),
                        (2, lambda a: [a[(7 - y) * 8 + x] for y in range(8) for x in range(8)]),
                        (3, lambda a: [a[(7 - y) * 8 + 7 - x] for y in range(8) for x in range(8)])):
            key = tuple(f(idx))
            if key in seen and seen[key][1] == k:
                entry = seen[key][0] | (flip << 10)
                break
        if entry is None:
            seen[tuple(idx)] = (len(out_tiles), k)
            entry = len(out_tiles)
            out_tiles.append(idx)
        mapping.append(entry | ((1 + k) << 12))
    full = []
    for k in range(LOGO_PALS):
        p = [rgb(c) for c in pals[k]]
        full += [(0, 0, 0)] + p + [(0, 0, 0)] * (15 - len(p))
    # tiles as a 16-wide sheet
    n = len(out_tiles)
    rows = (n + 15) // 16
    sheet = [0] * (128 * rows * 8)
    for i, t in enumerate(out_tiles):
        for y in range(8):
            for x in range(8):
                sheet[((i // 16) * 8 + y) * 128 + (i % 16) * 8 + x] = t[y * 8 + x]
    write_indexed(os.path.join(OUT, 'logo.png'), 128, rows * 8, sheet, full[:16], 4)
    write_pal(os.path.join(OUT, 'logo.pal'), full)
    with open(os.path.join(OUT, 'logo.bin'), 'wb') as f:
        f.write(struct.pack('<%dH' % len(mapping), *mapping))
    # what it looks like, for the mock-up
    look = Image.new('RGBA', (LOGO_W, h), (0, 0, 0, 0))
    lp = look.load()
    for (tx, ty, t), e in zip(tiles, mapping):
        if not e:
            continue
        k = (e >> 12) - 1
        for i, c in enumerate(t):
            if c:
                lp[tx * 8 + i % 8, ty * 8 + i // 8] = rgb(pals[k][nearest(c, pals[k], cache)]) + (255,)
    print('logo: %dx%d, %d tiles, %d palettes' % (LOGO_W, h, n, LOGO_PALS))
    return look, tw, th, n


# shades per material: [dark, mid, light, highlight]
OCEAN = [(16, 48, 136), (24, 80, 184), (40, 120, 224), (72, 160, 240)]
LAND = [(32, 96, 40), (48, 136, 48), (88, 176, 64), (136, 208, 88)]
DESERT = [(128, 96, 48), (176, 136, 72), (216, 184, 104), (240, 216, 144)]
CLOUD = [(152, 176, 216), (200, 216, 240), (240, 244, 252), (255, 255, 255)]
OUTLINE = (8, 16, 56)
RIM = (112, 192, 248)
MATS = [OCEAN, LAND, DESERT, CLOUD]


def classify(c):
    r, g, b = [v / 255 for v in c[:3]]
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    if v > 0.68 and s < 0.28:
        return 3                        # cloud / ice
    if b > r * 1.25 and b > g * 1.05:
        return 0                        # ocean
    if r > g * 1.10:
        return 2                        # desert
    return 1                            # green land


def stylize(src, D):
    im = Image.open(src).convert('RGB')
    # crop to the disc (it sits on black)
    bbox = im.convert('L').point(lambda v: 255 if v > 24 else 0).getbbox()
    im = im.crop(bbox).resize((D, D), Image.LANCZOS)
    px = im.load()
    R = D / 2
    cls = Image.new('L', (D, D), 0)
    cp = cls.load()
    for y in range(D):
        for x in range(D):
            cp[x, y] = classify(px[x, y]) * 60
    cls = cls.filter(ImageFilter.ModeFilter(3))
    cp = cls.load()
    out = Image.new('RGBA', (D, D), (0, 0, 0, 0))
    op = out.load()
    for y in range(D):
        for x in range(D):
            dx, dy = x + 0.5 - R, y + 0.5 - R
            d = (dx * dx + dy * dy) ** 0.5
            if d > R:
                continue
            if d > R - 1:
                op[x, y] = OUTLINE + (255,)
                continue
            if d > R - 2.2:
                op[x, y] = RIM + (255,)
                continue
            f = d / R
            band = 3 if f < 0.30 else 2 if f < 0.62 else 1 if f < 0.86 else 0
            # ordered dither on the band edges so they read as pixel-art shading
            edges = (0.30, 0.62, 0.86)
            for i, e in enumerate(edges):
                if abs(f - e) < 0.025 and (x + y) & 1:
                    band = 3 - i if f >= e else 2 - i
            m = cp[x, y] // 60
            if m in (1, 2) and band > 0 and any(
                    cp[min(D - 1, max(0, x + a)), min(D - 1, max(0, y + b))] == 0
                    for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                band -= 1 if band < 3 else 2          # a darker coastline
            op[x, y] = MATS[m][band] + (255,)
    return out


def earth():
    im = stylize(os.path.join(SRC, 'earth.png'), EARTH_D)
    px = im.load()
    inside = lambda x, y: px[x, y][3] > 0
    cs = [gba(px[x, y]) for y in range(EARTH_D) for x in range(EARTH_D) if inside(x, y)]
    pal = quantize(cs, EARTH_COLOURS)
    cache = {}
    n = (EARTH_D + 7) // 8
    tiles, mapping = [[0] * 64], []
    look = Image.new('RGBA', (EARTH_D, EARTH_D), (0, 0, 0, 0))
    lp = look.load()
    for ty in range(n):
        for tx in range(n):
            t = []
            for y in range(8):
                for x in range(8):
                    X, Y = tx * 8 + x, ty * 8 + y
                    if X < EARTH_D and Y < EARTH_D and inside(X, Y):
                        i = nearest(gba(px[X, Y]), pal, cache)
                        t.append(128 + i)
                        lp[X, Y] = rgb(pal[i]) + (255,)
                    else:
                        t.append(0)
            if any(t):
                mapping.append(len(tiles))
                tiles.append(t)
            else:
                mapping.append(0)
    assert len(tiles) <= 256, len(tiles)
    amap = [0] * (32 * 32)
    for ty in range(n):
        for tx in range(n):
            amap[ty * 32 + tx] = mapping[ty * n + tx]
    rows = (len(tiles) + 15) // 16
    sheet = [0] * (128 * rows * 8)
    for i, t in enumerate(tiles):
        for y in range(8):
            for x in range(8):
                sheet[((i // 16) * 8 + y) * 128 + (i % 16) * 8 + x] = t[y * 8 + x]
    full = [(0, 0, 0)] * 128 + [rgb(c) for c in pal] + [(0, 0, 0)] * (128 - len(pal))
    write_indexed(os.path.join(OUT, 'earth.png'), 128, rows * 8, sheet, full, 8)
    write_pal(os.path.join(OUT, 'earth.pal'), full[128:])
    with open(os.path.join(OUT, 'earth.bin'), 'wb') as f:
        f.write(bytes(amap))
    print('earth: %d px, %d tiles, %d colours' % (EARTH_D, len(tiles), len(pal)))
    return look


def stars():
    """32 star tiles (tile 0 blank) scattered over a 32x32 map: a star is one pixel, now and then
    a small cross; its shade (palette 0 entry 1-8) sets when it twinkles."""
    random.seed(7)
    tiles = [[0] * 64]
    for _ in range(31):
        t = [0] * 64
        x, y, s = random.randrange(1, 7), random.randrange(1, 7), random.randrange(1, STAR_SHADES + 1)
        t[y * 8 + x] = s
        if random.random() < 0.2:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                t[(y + dy) * 8 + x + dx] = s
        tiles.append(t)
    amap = [random.randrange(1, 32) if random.random() < 0.35 else 0 for _ in range(32 * 32)]
    sheet = [0] * (128 * 16)
    for i, t in enumerate(tiles):
        for y in range(8):
            for x in range(8):
                sheet[((i // 16) * 8 + y) * 128 + (i % 16) * 8 + x] = t[y * 8 + x]
    write_indexed(os.path.join(OUT, 'stars.png'), 128, 16, sheet, [(0, 0, 0)] + [(255, 255, 255)] * 15, 4)
    with open(os.path.join(OUT, 'stars.bin'), 'wb') as f:
        f.write(struct.pack('<1024H', *amap))
    return tiles, amap


def main():
    os.makedirs(OUT, exist_ok=True)
    lg, tw, th, _ = logo()
    ea = earth()
    st, amap = stars()
    with open('src/data/pw_title_dims.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/title_gfx.py: the title screen graphics\' sizes.\n'
                '#define LOGO_W %d\n#define LOGO_H %d\n#define EARTH_D %d\n' % (tw * 8, th * 8, EARTH_D))
    if len(sys.argv) > 1:
        # the finished screen at 3x: stars, the Earth (enlarged, centre on the bottom edge), the logo
        scr = Image.new('RGBA', (240, 160), (0, 0, 0, 255))
        sp = scr.load()
        for cy in range(20):
            for cx in range(30):
                t = st[amap[cy * 32 + cx]]
                for i, v in enumerate(t):
                    if v:
                        g = 120 + 135 * v // STAR_SHADES
                        sp[cx * 8 + i % 8, cy * 8 + i // 8] = (g, g, g, 255)
        big = ea.resize((round(EARTH_D * EARTH_SCALE),) * 2, Image.NEAREST)
        scr.alpha_composite(big, (120 - big.width // 2, 160 - big.height // 2))
        scr.alpha_composite(lg, ((240 - lg.width) // 2, LOGO_Y))
        scr.resize((720, 480), Image.NEAREST).save(sys.argv[1])


if __name__ == '__main__':
    main()
