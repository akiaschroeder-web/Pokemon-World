"""Pokémon World: pictures for the Battle Frontier story, from sheets given by the owner (graphics/side_story_wip/source/).

  hugh_gen3.png               Hugh's Gen 3 style overworld, a 2x upscale of 16x24 cells (rows down, left, right, up)
  buck_gen4.png               Buck: his battle picture and his Gen IV style overworld, a 2x upscale
  zinzolin_gen3.png, shadow_triad_gen3.png   the same kind of sheet as Hugh's, of Zinzolin and a Shadow Triad member
  elesa_b2_mid117.png         Elesa in her Black 2 clothes by Mid117: overworld frames 24 wide (and battle backs)
  elesa_gen3_bw1.png          Elesa's Gen 3 style overworld, in her Black 1 clothes: the size and the legs
  sinnoh_partner_fronts.jpg   Platinum's battle pictures of Marley and Mira, in 80x80 cells

The battle pictures keep their own size (96x96 pictures). Buck's overworld is his own head out of his sheet,
shrunk to a Gen 3 one, on the Youngster's Gen 3 body in his red shirt and dark shorts: it replaces Proyecto Sinnoh's.
"""
import os
import sys
from collections import Counter
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import side_story_gfx as sg  # noqa: E402
import big_pics  # noqa: E402

ROOT, SRC = sg.ROOT, sg.SRC
FRONT = os.path.join(ROOT, 'graphics/trainers/front_pics/')
KEY = (0, 0, 0, 0)


def half(im, box, backdrop):
    """the one sprite in box of a 2x upscale, at its own size, the backdrop colour cleared"""
    im = im.convert('RGB').crop(box); p = im.load()
    xs = [x for x in range(im.width) for y in range(im.height) if p[x, y] != backdrop]
    ys = [y for x in range(im.width) for y in range(im.height) if p[x, y] != backdrop]
    x0, y0 = min(xs), min(ys)
    W, H = (max(xs) - x0 + 2) // 2, (max(ys) - y0 + 2) // 2
    out = Image.new('RGBA', (W, H), KEY)
    for y in range(H):
        for x in range(W):
            c = p[x0 + 2 * x, y0 + 2 * y]
            if c != backdrop:
                out.putpixel((x, y), c + (255,))
    return out


def gen3_sheet(name):
    """the nine Gen 3 walk frames and three facing east, from a 2x sheet of 16x24 cells (rows down, left, right, up)"""
    im = Image.open(os.path.join(SRC, name)).convert('RGBA').crop((0, 0, 128, 192)).resize((64, 96), Image.NEAREST)
    im.putdata([p if p[3] > 127 else KEY for p in im.getdata()])
    out = []
    for col, row in ((0, 0), (0, 3), (0, 1), (1, 0), (3, 0), (1, 3), (3, 3), (1, 1), (3, 1), (0, 2), (1, 2), (3, 2)):
        fr = Image.new('RGBA', (16, 32), KEY)
        fr.paste(im.crop((16 * col, 24 * row, 16 * col + 16, 24 * row + 24)), (0, 8))
        out.append(fr)
    return out


def hugh():
    return gen3_sheet('hugh_gen3.png')


# Elesa: Mid117's Black 2 frames brought to Gen 3 size by leaving out whole rows and columns (head and body apart)
ELESA_X, ELESA_Y = (406, 433, 460), {'down': 34, 'up': 68, 'left': 102}
ELESA_HEAD_ROWS = [2, 3, 4, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16]
ELESA_BODY_ROWS = [17, 18, 20, 22, 24, 26, 28, 30]
_M = [3, 4, 6, 7, 8, 9, 10, 11]
_B = [1, 3, 4, 5, 7, 8, 10, 11]
ELESA_HEAD_COLS = {'down': _M + [25 - x for x in reversed(_M)], 'left': list(range(6, 22))}
ELESA_BODY_COLS = {'down': _B + [25 - x for x in reversed(_B)], 'left': list(range(6, 22))}


def elesa():
    im = Image.open(os.path.join(SRC, 'elesa_b2_mid117.png')).convert('RGBA')
    out = []
    for f in range(9):
        d = sg.DIRS[f]; step = 0 if f < 3 else 1 + (f - 3) % 2; k = 'left' if d == 'left' else 'down'
        stand = im.crop((ELESA_X[0], ELESA_Y[d], ELESA_X[0] + 26, ELESA_Y[d] + 32))
        cell = im.crop((ELESA_X[step], ELESA_Y[d], ELESA_X[step] + 26, ELESA_Y[d] + 32))
        fr = Image.new('RGBA', (16, 32), KEY)
        y = 10 + (step > 0)
        for src, rows, cols in ((stand, ELESA_HEAD_ROWS, ELESA_HEAD_COLS[k]), (cell, ELESA_BODY_ROWS, ELESA_BODY_COLS[k])):
            for r in rows:
                for x, c in enumerate(cols):
                    p = src.getpixel((c, r))
                    if p[3] > 127:
                        fr.putpixel((x, y), p)
                y += 1
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


BUCK_BOX = {'down': (150, 15, 190, 74), 'up': (150, 80, 190, 140), 'left': (270, 15, 324, 72)}   # in the overworld row
# his head shrunk to a Gen 3 one by leaving out whole rows and columns of it, so the rest stays pixel for pixel
BUCK_ROWS = {'down': [2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15, 16, 17, 18], 'up': [2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 14, 16, 17, 18],
             'left': [2, 3, 4, 5, 6, 7, 9, 10, 11, 13, 14, 15, 16, 17, 18]}
BUCK_DROP = {'down': (11, 15, 19), 'up': (11, 15, 19), 'left': (13, 16, 18)}
BUCK_X = {'down': 1, 'up': 1, 'left': 1}                # the column its left edge goes to
BUCK_NECK = 22                                          # the Youngster's shoulders: the head's last row
BUCK_BODY = {'1': (247, 203, 177), '2': (247, 203, 177), '3': (212, 151, 109), '4': (109, 54, 54),
             '8': (229, 85, 61), '9': (151, 54, 54), 'a': (77, 39, 32), 'e': (229, 85, 61),       # the shirt: red
             'b': (77, 77, 101), 'c': (46, 54, 69), 'd': (0, 0, 0), 'f': (0, 0, 0)}             # the shorts: dark grey
GREY, SKIN, RED = (77, 77, 101), (247, 203, 177), (229, 85, 61)


def buck_cells():
    im = Image.open(os.path.join(SRC, 'buck_gen4.png')).convert('RGB').crop((115, 320, 535, 465))
    cells = {}
    for d, box in BUCK_BOX.items():
        c = Image.new('RGBA', (32, 32), KEY); c.paste(half(im, box, (255, 255, 255)), (7, 2)); cells[d] = c
    return cells


def buck_head(d, cell):
    cols = [x for x in range(7, 25) if x not in BUCK_DROP[d]]
    out = {}
    for j, y in enumerate(BUCK_ROWS[d]):
        for i, x in enumerate(cols):
            c = cell.getpixel((x, y))
            if c[3]:
                c = c[:3]
                if d == 'down' and y >= 15 and 13 < x < 17 and c == RED:     # his brows, too close for this size
                    c = SKIN
                if d == 'down' and y >= 15 and 10 < x < 20:         # Gen 3 eyes: black, no white
                    c = {(46, 54, 69): (0, 0, 0), (159, 151, 194): SKIN, (229, 229, 247): SKIN}.get(c, c)
                out[i, j] = c
    return out, len(BUCK_ROWS[d])


def buck():
    im, px, rgb, top = sg._frames('youngster')
    cells = buck_cells()
    out = []
    for f in range(9):
        d = sg.DIRS[f]; bob = top(f) - top(sg.BASE[f])
        head, rows = buck_head(d, cells[d])
        fr = Image.new('RGBA', (16, 32), KEY); fp = fr.load()
        for y in range(BUCK_NECK + bob, 32):
            for x in range(16):
                k = '%x' % px[f * 16 + x, y]
                row = y - bob
                if k != '0' and not (d == 'left' and k in 'df' and row <= 24):  # (the Youngster's own hair)
                    c = BUCK_BODY.get(k, (0, 0, 0))
                    if d == 'up' and k in 'df' and row <= 24:
                        c = (151, 54, 54)               # his collar
                    if row == 25 and k in '8e':
                        c = GREY                        # the dark patch on his shirt
                    fp[x, y] = c + (255,)
        for (x, y), c in head.items():
            X, Y = x + BUCK_X[d], y + BUCK_NECK - rows + 1 + bob
            if 0 <= X < 16:
                fp[X, Y] = c + (255,)
        out.append(fr)
    return out + [out[i].transpose(Image.FLIP_LEFT_RIGHT) for i in (2, 7, 8)]


# ---- battle pictures --------------------------------------------------------------------------------------------
def buck_front():
    im = Image.open(os.path.join(SRC, 'buck_gen4.png'))
    return half(im, (190, 160, 300, 318), (255, 255, 255))


def jpg_front(box):
    """a battle picture out of the JPEG at its own size: the light-blue backdrop cleared from outside in"""
    im = Image.open(os.path.join(SRC, 'sinnoh_partner_fronts.jpg')).convert('RGB').crop(box); p = im.load()
    W, H = im.size
    back = Counter(im.getdata()).most_common(1)[0][0]
    far = lambda c: sum(abs(a - b) for a, b in zip(c, back))
    bg, st = set(), [(x, y) for x in range(W) for y in (0, H - 1)] + [(x, y) for y in range(H) for x in (0, W - 1)]
    while st:
        q = st.pop()
        if q in bg or not (0 <= q[0] < W and 0 <= q[1] < H) or far(p[q]) > 90:
            continue
        bg.add(q); st += [(q[0] + a, q[1] + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))]
    out = Image.new('RGBA', (W, H), KEY)
    for y in range(H):
        for x in range(W):
            if (x, y) not in bg and far(p[x, y]) > 60:
                out.putpixel((x, y), p[x, y] + (255,))
    return out.crop(out.getbbox())


def save_overworld(frames, png, pal_file):
    cols = [c for c, n in Counter(p[:3] for f in frames for p in f.getdata() if p[3]).most_common()]
    assert len(cols) <= 15, (png, len(cols))
    pal = [(112, 168, 144)] + cols + [(0, 0, 0)] * (15 - len(cols))
    sheet = Image.new('P', (16 * len(frames), 32), 0); sheet.putpalette([v for c in pal for v in c])
    for i, f in enumerate(frames):
        for y in range(32):
            for x in range(16):
                c = f.getpixel((x, y))
                if c[3]:
                    sheet.putpixel((16 * i + x, y), 1 + cols.index(c[:3]))
    sheet.save(os.path.join(ROOT, 'graphics/object_events/pics/people', png))
    with open(os.path.join(ROOT, 'graphics/object_events/palettes', pal_file), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % c for c in pal))


def merge_twins(frames, most=15):
    """the rarest colours join their nearest ones until at most `most` are left"""
    n = Counter(p[:3] for f in frames for p in f.getdata() if p[3]); to = {}
    while len(n) > most:
        c = min(n, key=lambda k: n[k])
        t = min((k for k in n if k != c), key=lambda k: sum((a - b) ** 2 for a, b in zip(k, c)))
        n[t] += n.pop(c); to[c] = t
        to = {k: (t if v == c else v) for k, v in to.items()}
    for f in frames:
        f.putdata([(to.get(p[:3], p[:3]) + (255,)) if p[3] else KEY for p in f.getdata()])
    return frames


def main():
    for name, frames in (('hugh', hugh()), ('elesa', elesa()), ('zinzolin', gen3_sheet('zinzolin_gen3.png')),
                         ('triad', gen3_sheet('shadow_triad_gen3.png'))):
        save_overworld(merge_twins(frames), 'pw_fr_%s.png' % name, 'pw_fr_%s.pal' % name)
    save_overworld(merge_twins(buck()[:9]), 'sinnoh/buck.png', 'sinnoh/buck.pal')
    for name, fig in (('buck', buck_front()), ('marley', jpg_front((730, 18, 808, 97))), ('mira', jpg_front((244, 116, 322, 195)))):
        big_pics.save_layered(sg._in_96(fig), os.path.join(FRONT, 'pw_frontier_%s.png' % name))
        print(name, fig.size, big_pics.front_entry(os.path.join(FRONT, 'pw_frontier_%s.png' % name), 'PIC', 'PAL'))


if __name__ == '__main__':
    main()
