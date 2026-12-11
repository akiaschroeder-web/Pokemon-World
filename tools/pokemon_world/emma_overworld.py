"""Emma's modern overworld (Pokémon World): her old Gen 3 sheet (graphics/shadow_wip/source/
emma_overworld_gen3.png) with its hair taken off and her Gen 5 bob (emma_overworld_gen5.png) shrunk onto
the head, her hands gloved, the clip a small gold ring, and her old outfit recoloured to her modern one.
Called by shadow_gfx.py (emma_overworld_frames)."""
import sys
from collections import Counter
from PIL import Image

T = (0, 0, 0, 0)
OLD_HAIR = {(23, 21, 22), (52, 54, 53), (78, 78, 78), (0, 4, 5)}
OLD_SKIN = {(240, 192, 152), (248, 216, 184), (120, 64, 64), (216, 152, 112)}
NEW_FACE = {(208, 150, 119), (165, 111, 111), (114, 64, 64), (232, 232, 248), (208, 208, 224), (64, 88, 112),
            (54, 41, 40), (81, 70, 69)}
IRIS = (64, 88, 112)
OUTLINE = (0, 0, 0)
FACINGS = ['down', 'left', 'right', 'up']


def native(im, f):
    return im.resize((im.width // f, im.height // f), Image.NEAREST)


def opaque(p):
    return p[3] >= 128


def strip_hair(cell):
    """The old cell without its hair: its eyes (hair-coloured pixels between skin) stay."""
    out = cell.copy()
    px = out.load()
    w, h = out.size
    for y in range(h):
        for x in range(w):
            p = px[x, y]
            if not opaque(p) or p[:3] not in OLD_HAIR:
                continue
            left = any(0 <= x - k and opaque(px[x - k, y]) and px[x - k, y][:3] in OLD_SKIN for k in (1, 2))
            right = any(x + k < w and opaque(px[x + k, y]) and px[x + k, y][:3] in OLD_SKIN for k in (1, 2))
            if left and right:
                continue
            px[x, y] = T
    return out


def eyes(im, cols):
    px = im.load()
    pts = [(x, y) for y in range(im.height) for x in range(im.width) if opaque(px[x, y]) and px[x, y][:3] in cols]
    return pts


def cut_hair(src, neck):
    """Gen 5 frame -> {(x, y): colour} of everything above the neck that isn't the face."""
    px = src.load()
    face_eyes = eyes(src, {IRIS})
    top = min(y for _, y in face_eyes) - 2 if face_eyes else 99
    hair = {}
    for y in range(neck):
        for x in range(src.width):
            p = px[x, y]
            if not opaque(p):
                continue
            c = p[:3]
            if y >= top and c in NEW_FACE:
                continue
            hair[(x, y)] = c
    # outline pixels that only border the face (its chin and cheeks) aren't hair
    for (x, y), c in list(hair.items()):
        if c == OUTLINE and not any((x + a, y + b) in hair and hair[(x + a, y + b)] != OUTLINE
                                   for a in (-1, 0, 1) for b in (-1, 0, 1)):
            del hair[(x, y)]
    return hair


import os
sys.path.insert(0, os.path.dirname(__file__))
import new_design_pics as ndp  # noqa: E402

HAIR_W = 14.0   # the bob's width on the Gen 3 head


GLOVE = {(248, 216, 184): (64, 70, 74), (240, 192, 152): (52, 59, 61), (216, 152, 112): (36, 42, 48)}
TOP_COLOURS = {(92, 105, 137), (72, 74, 96), (195, 185, 184)}


CLIP = {(249, 233, 151), (237, 165, 50), (225, 149, 57)}
RING = {(0, 0): (249, 233, 151), (1, 0): (249, 233, 151), (2, 0): (237, 165, 50),
        (0, 1): (249, 233, 151), (1, 1): (22, 26, 30), (2, 1): (225, 149, 57),
        (0, 2): (237, 165, 50), (1, 2): (225, 149, 57), (2, 2): (225, 149, 57)}


def scaled_hair(hair, k):
    xs = [x for x, _ in hair]; ys = [y for _, y in hair]
    x0, y0 = min(xs), min(ys)
    im = Image.new('RGBA', (max(xs) - x0 + 1, max(ys) - y0 + 1), T)
    for (x, y), c in hair.items():
        im.putpixel((x - x0, y - y0), c + (255,))
    sm = ndp.downscale(im, k)
    px = sm.load()
    return {(x, y): px[x, y][:3] for y in range(sm.height) for x in range(sm.width) if px[x, y][3] >= 128}, (x0, y0)


SRC = os.path.join(os.path.dirname(__file__), '..', '..', 'graphics', 'shadow_wip', 'source')


def build():
    """The 4x4 sheet of 32x32 cells (rows down, left, right, up), the old 16x24 cell at (8, 4)."""
    old = native(Image.open(os.path.join(SRC, 'emma_overworld_gen3.png')).convert('RGBA'), 2)        # 64x96, 16x24 cells
    new = native(Image.open(os.path.join(SRC, 'emma_overworld_gen5.png')).convert('RGBA'), 2)     # 128x128, 32x32 cells
    sheet = Image.new('RGBA', (4 * 32, 4 * 32), T)
    # one scale for every facing, from the front view's width
    front = cut_hair(new.crop((0, 0, 32, 32)), 19)
    fx = [x for x, _ in front]
    k = HAIR_W / (max(fx) - min(fx) + 1)
    for r, d in enumerate(FACINGS):
        src = new.crop((0, r * 32, 32, r * 32 + 32))
        hair, (hx0, hy0) = scaled_hair(cut_hair(src, 19), k)
        se = [((x - hx0) * k, (y - hy0) * k) for x, y in eyes(src, {IRIS})]
        hw = max(x for x, _ in hair) + 1
        for c in range(4):
            cell = old.crop((c * 16, r * 24, c * 16 + 16, r * 24 + 24))
            body = strip_hair(cell)
            fr = Image.new('RGBA', (32, 32), T)
            fr.alpha_composite(body, (8, 4))
            fp = fr.load()
            oe = [(x + 8, y + 4) for x, y in eyes(cell, OLD_HAIR) if body.getpixel((x, y))[3]]
            # the face: the skin joined to the eyes; any other skin is her hands, gloved
            face, todo = set(oe), list(oe)
            while todo:
                x, y = todo.pop()
                for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    q = (x + a, y + b)
                    if q not in face and 0 <= q[0] < 32 and 0 <= q[1] < 32 and opaque(fp[q])                             and fp[q][:3] in OLD_SKIN | OLD_HAIR:
                        face.add(q)
                        todo.append(q)
            for y in range(32):
                for x in range(32):
                    if (x, y) not in face and opaque(fp[x, y]) and fp[x, y][:3] in OLD_SKIN:
                        fp[x, y] = GLOVE.get(fp[x, y][:3], (22, 26, 30)) + (255,)
            body_top = 4 + min(y for y in range(24) for x in range(16)
                               if opaque(cell.getpixel((x, y))) and cell.getpixel((x, y))[:3] in TOP_COLOURS)
            ob = cell.getbbox()
            top = ob[1] + 4                                  # the old head's top
            if face:
                chin = max(y for _, y in face)
                fcx = (min(x for x, _ in face) + max(x for x, _ in face) + 1) / 2
            if oe and se:
                dx = round(sum(x for x, _ in oe) / len(oe) - sum(x for x, _ in se) / len(se))
                dy = top - 1
            else:
                dx = round((ob[0] + ob[2]) / 2 + 8 - hw / 2)
                dy = top - 1
            stop = chin + 1 if face else body_top
            hy1 = min(max(y for _, y in hair) + dy, stop)
            placed = {}
            for (x, y), col in hair.items():
                X, Y = x + dx, y + dy
                if 0 <= X < 32 and Y <= stop:
                    placed[(X, Y)] = col
            # the gap between the hair and the smaller face, row by row: the row's main hair colour
            main_c = Counter(c for c in placed.values() if c != OUTLINE).most_common(1)[0][0]
            for Y in range(dy, hy1 + 1):
                xs = [X for (X, yy) in placed if yy == Y]
                if not xs:
                    continue
                row = Counter(c for (X, yy), c in placed.items() if yy == Y and c != OUTLINE)
                fill = row.most_common(1)[0][0] if row else main_c
                for X in range(min(xs), max(xs) + 1):
                    if (X, Y) not in placed and (X, Y) not in face:
                        placed[(X, Y)] = fill
            # specks: a dark pixel inside the hair (hair on all four sides) takes its neighbours' colour
            for (X, Y), col in list(placed.items()):
                if sum(col) >= 100:
                    continue
                nb = [placed.get((X + a, Y + b)) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
                if all(n is not None and sum(n) >= 100 for n in nb):
                    placed[(X, Y)] = Counter(nb).most_common(1)[0][0]
            for (X, Y), col in placed.items():
                if (X, Y) not in face:
                    fp[X, Y] = col + (255,)
            # the clip: a small gold ring where the shrunk one landed
            gold = [(X, Y) for (X, Y), col in placed.items() if col in CLIP]
            if gold:
                gx = min(X for X, _ in gold); gy = min(Y for _, Y in gold)
                for (a, b), col in RING.items():
                    if (gx + a, gy + b) not in face:
                        fp[gx + a, gy + b] = col + (255,)
            # the collar under the chin: her dark bodysuit, not outline
            if face:
                for Y in range(chin + 1, chin + 3):
                    for X in range(32):
                        if fp[X, Y][:3] == OUTLINE and opaque(fp[X, Y]) and all(
                                opaque(fp[X + a, Y]) and fp[X + a, Y][:3] != OUTLINE for a in (-2, 2))                                 and opaque(fp[X, Y + 1]):
                            fp[X, Y] = (36, 42, 48, 255)
            sheet.alpha_composite(fr, (c * 32, r * 32))
    polish(sheet)
    return sheet


# her old outfit (a blue top, orange shorts and boots) and skin, in her modern colours: the tan
# cropped jacket, the black bodysuit with orange accents, her darker skin (her Gen 5 sheet's)
RECOLOUR = {
    (92, 105, 137): (209, 174, 124), (72, 74, 96): (173, 132, 97),       # top -> jacket
    (195, 185, 184): (52, 59, 61), (176, 99, 63): (36, 42, 48),          # shirt -> bodysuit
    (183, 157, 57): (237, 165, 50),                                      # badge -> orange
    (221, 131, 65): (52, 59, 61), (124, 57, 25): (22, 26, 30),           # shorts/legs
    (163, 87, 36): (22, 26, 30),                                         # boots
    (248, 216, 184): (220, 166, 128), (240, 192, 152): (208, 150, 119),
    (216, 152, 112): (176, 116, 90), (120, 64, 64): (114, 64, 64),
}


def polish(sheet):
    px = sheet.load()
    w, h = sheet.size
    for y in range(h):
        for x in range(w):
            p = px[x, y]
            if opaque(p) and p[:3] in RECOLOUR:
                px[x, y] = RECOLOUR[p[:3]] + (255,)
    # close the outline where the old hair used to cover the body
    add = []
    for y in range(h):
        for x in range(w):
            if opaque(px[x, y]):
                continue
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                X, Y = x + a, y + b
                if 0 <= X < w and 0 <= Y < h and opaque(px[X, Y]) and sum(px[X, Y][:3]) > 120                         and (X // 32 == x // 32 and Y // 32 == y // 32):
                    add.append((x, y))
                    break
    for x, y in add:
        px[x, y] = OUTLINE + (255,)
