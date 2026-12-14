#!/usr/bin/env python3
"""Pokémon World: Armored Mewtwo's battle sprites (the Shadow story's Johto chapter; src/data/pokemon).

    python3 tools/pokemon_world/armored_mewtwo_gfx.py ~/pw_user_sprites/mewtwo/armored_battle_sheet.jpg

The sheet (artist unknown, free to use; given by the project's owner) has the front at 2x (two frames, normal and
shiny) and the back at 3x (normal and shiny). Each is brought back to its pixel grid (each output pixel is the most
common colour of its block), fitted into a 64x64 frame and put on one 15-colour palette; the shiny palette is read
from the shiny sprite at the same pixels. Writes graphics/pokemon/mewtwo/armored/: anim_front.png (64x128),
back.png, normal.pal, shiny.pal.
"""
import os
import sys
from collections import Counter

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OUT = os.path.join(ROOT, 'graphics/pokemon/mewtwo/armored/')
BG = (152, 208, 160)
# (x0, y0, x1, y1) of each sprite on the sheet; the scale it's drawn at
FRONT = [((155, 20, 282, 167), (292, 20, 418, 167)), ((153, 174, 282, 315), (288, 174, 414, 315))]
BACK = ((48, 323, 160, 509), (307, 323, 416, 509))
FRONT_SCALE, BACK_SCALE = 2, 3


def is_bg(c):
    return min(c) > 226


def snap(c):
    return tuple((v >> 3) << 3 for v in c)


def phase(sheet, box, scale):
    """where the pixel grid starts: the offset whose blocks are the most uniform"""
    x0, y0, x1, y1 = box
    px = sheet.load()
    best = None
    for oy in range(scale):
        for ox in range(scale):
            err = 0
            for y in range(y0 + oy, y1 - scale, scale):
                for x in range(x0 + ox, x1 - scale, scale):
                    b = [px[x + i, y + j] for i in range(scale) for j in range(scale)]
                    m = [sum(c[k] for c in b) / len(b) for k in range(3)]
                    err += sum((c[k] - m[k]) ** 2 for c in b for k in range(3))
            if best is None or err < best[0]:
                best = (err, ox, oy)
    return best[1], best[2]


def downsample(sheet, box, scale):
    """the box's pixels back on their grid: the median colour of each scale x scale block (None: background)"""
    ox, oy = phase(sheet, box, scale)
    x0, y0, x1, y1 = box
    x0, y0 = x0 + ox, y0 + oy
    px = sheet.load()
    # the background: the sheet's white reaching in from the box's edge (the sprite's own white highlights, on its
    # hands, feet and armour, are enclosed by its outline and stay)
    bx0, by0, bx1, by1 = box
    bg = set()
    todo = [(x, y) for x in range(bx0, bx1) for y in (by0, by1 - 1)] + [(x, y) for y in range(by0, by1) for x in (bx0, bx1 - 1)]
    todo = [q for q in todo if is_bg(px[q])]
    bg.update(todo)
    while todo:
        x, y = todo.pop()
        for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            q = (x + u, y + v)
            if bx0 <= q[0] < bx1 and by0 <= q[1] < by1 and q not in bg and is_bg(px[q]):
                bg.add(q)
                todo.append(q)
    # enclosed white: a gap in the sprite (between an arm and the body, between the legs) is the sheet's own
    # neutral white; the highlights are bluish (and the light greys darker)
    left = {(x, y) for y in range(by0, by1) for x in range(bx0, bx1) if is_bg(px[x, y]) and (x, y) not in bg}
    while left:
        part = [left.pop()]
        todo = list(part)
        while todo:
            x, y = todo.pop()
            for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + u, y + v)
                if q in left:
                    left.remove(q)
                    part.append(q)
                    todo.append(q)
        r, g, b = (sum(px[q][k] for q in part) / len(part) for k in range(3))
        if (r + g + b) / 3 >= 246 and b - r < 2.5:
            # with the JPEG's light speckle inside it
            todo = list(part)
            bg.update(part)
            while todo:
                x, y = todo.pop()
                for u, v in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    q = (x + u, y + v)
                    if bx0 <= q[0] < bx1 and by0 <= q[1] < by1 and q not in bg and min(px[q]) > 200                             and max(px[q]) - min(px[q]) < 10:
                        bg.add(q)
                        todo.append(q)
    w, h = (x1 - x0) // scale, (y1 - y0) // scale
    out = [[None] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            block = [px[x0 + x * scale + i, y0 + y * scale + j] for i in range(scale) for j in range(scale)]
            solid = [px[x0 + x * scale + i, y0 + y * scale + j] for i in range(scale) for j in range(scale)
                     if (x0 + x * scale + i, y0 + y * scale + j) not in bg]
            if len(solid) * 2 > len(block):
                out[y][x] = tuple(sorted(c[k] for c in solid)[len(solid) // 2] for k in range(3))
    return out


def trim(grid):
    rows = [y for y, r in enumerate(grid) if any(r)]
    cols = [x for x in range(len(grid[0])) if any(r[x] for r in grid)]
    return [r[cols[0]:cols[-1] + 1] for r in grid[rows[0]:rows[-1] + 1]]


def fit(grid, size=64, bottom=True):
    """into a size x size frame, centred, standing on the bottom (rows over the top cut from the top)"""
    grid = trim(grid)
    h, w = len(grid), len(grid[0])
    if h > size:    # a little too tall: drop evenly spaced rows (keeps the head and the feet)
        keep = [round(i * (h - 1) / (size - 1)) for i in range(size)]
        grid, h = [grid[k] for k in keep], size
    if w > size:
        cut = (w - size) // 2
        grid, w = [r[cut:cut + size] for r in grid], size
    frame = [[None] * size for _ in range(size)]
    oy = size - h if bottom else (size - h) // 2
    ox = (size - w) // 2
    for y in range(h):
        for x in range(w):
            frame[oy + y][ox + x] = grid[y][x]
    return frame


def palette(frames, n=15):
    cols = [c for f in frames for r in f for c in r if c]
    img = Image.new('RGB', (len(cols), 1))
    img.putdata(cols)
    q = img.quantize(colors=n, method=Image.Quantize.MEDIANCUT, kmeans=4)
    pal = q.getpalette()[:n * 3]
    return [tuple(pal[i * 3:i * 3 + 3]) for i in range(n)]


def nearest(pal, c):
    return min(range(len(pal)), key=lambda i: sum((a - b) ** 2 for a, b in zip(pal[i], c))) + 1


def indexed(frames, pal):
    cache = {}
    out = []
    for f in frames:
        out.append([[0 if c is None else cache.setdefault(c, nearest(pal, c)) for c in r] for r in f])
    return out


def shiny_palette(normal_idx, shiny_frames, pal):
    votes = [Counter() for _ in range(16)]
    for f, s in zip(normal_idx, shiny_frames):
        for y in range(64):
            for x in range(64):
                if f[y][x] and s[y][x]:
                    votes[f[y][x]][s[y][x]] += 1
    return [BG] + [snap(votes[i].most_common(1)[0][0]) if votes[i] else pal[i - 1] for i in range(1, 16)]


def save_png(path, frames, pal):
    img = Image.new('P', (64, 64 * len(frames)), 0)
    img.putpalette([v for c in pal for v in c] + [0] * (768 - 3 * len(pal)))
    img.putdata([v for f in frames for r in f for v in r])
    img.save(path)


def save_pal(path, pal):
    with open(path, 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))


def align(normal, shiny):
    """the shiny frame moved onto the normal one (the sheet's sprites aren't at the same place in their cells)"""
    best = None
    for dy in range(-4, 5):
        for dx in range(-4, 5):
            hit = sum(1 for y in range(64) for x in range(64)
                      if normal[y][x] and 0 <= y + dy < 64 and 0 <= x + dx < 64 and shiny[y + dy][x + dx])
            if best is None or hit > best[0]:
                best = (hit, dx, dy)
    _, dx, dy = best
    return [[shiny[y + dy][x + dx] if 0 <= y + dy < 64 and 0 <= x + dx < 64 else None for x in range(64)]
            for y in range(64)]


def main(sheet_path):
    sheet = Image.open(sheet_path).convert('RGB')
    fronts = [fit(downsample(sheet, n, FRONT_SCALE)) for n, _ in FRONT]
    fronts_s = [align(f, fit(downsample(sheet, s, FRONT_SCALE))) for f, (_, s) in zip(fronts, FRONT)]
    back = fit(downsample(sheet, BACK[0], BACK_SCALE))
    back_s = align(back, fit(downsample(sheet, BACK[1], BACK_SCALE)))
    pal = palette(fronts + [back], 14)
    # the eye's blue is a few pixels: it gets a colour of its own
    blues = Counter(c for f in fronts + [back] for r in f for c in r if c and c[2] > c[0] + 60 and c[2] > c[1] + 30)
    pal.append(max(blues, key=lambda c: blues[c] * (c[2] - c[0])) if blues else (0, 0, 0))
    idx = indexed(fronts + [back], pal)
    normal = [BG] + [snap(c) for c in pal]
    shiny = shiny_palette(idx, fronts_s + [back_s], pal)
    os.makedirs(OUT, exist_ok=True)
    save_png(OUT + 'anim_front.png', idx[:2], normal)
    save_png(OUT + 'back.png', idx[2:], normal)
    save_pal(OUT + 'normal.pal', normal)
    save_pal(OUT + 'shiny.pal', shiny)
    print('wrote', OUT)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser('~/pw_user_sprites/mewtwo/armored_battle_sheet.jpg'))
