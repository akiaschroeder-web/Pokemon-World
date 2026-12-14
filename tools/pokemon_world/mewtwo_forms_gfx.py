#!/usr/bin/env python3
"""Pokémon World: the Shadow story's Mewtwo forms' graphics (Armored Mega X / Y, and the Shadow look of every form).

    python3 tools/pokemon_world/mewtwo_forms_gfx.py

Sources, graphics/pokemon/mewtwo/source/<form>_<part>.png (RGBA, finished art):
  front (64x128, two frames; or one native frame bigger than 64x64), back (64x64),
  icon (32x64, already on the shared icon palette: Armored forms 2, Shadow forms 5), overworld (192x32, six frames).
The owner's art: the Shadow Mewtwo, Shadow Mega X / Y and Armored Mewtwo sprites (artists in PROJECT_CREDITS.md);
the combined forms (Armored Mega X / Y and the Shadow Armored ones) were transplanted from those in this project.

Writes graphics/pokemon/mewtwo/<form>/: anim_front.png (and front_big.png, 96x96, when the front is bigger than
64x64), back.png,
normal.pal, shiny.pal (front and back share one 15-colour palette: the closest colours are merged, the rarer one
into the commoner, until 15 are left), icon.png, overworld.png, overworld_normal.pal, overworld_shiny.pal.

Shinies:
  Armored Mega X / Y: each colour moves as its source form's shiny moves it (the nearest colour of the source
    palettes: the Mega form's for the skin and tail, Armored Mewtwo's for the steel)
  Shadow forms: as Shadow Lugia's, the darkness kept and the glow (reds, oranges, yellows) turned by the hue Mewtwo's
    purple turns for his shiny green (to blue)
"""
import colorsys
import os
from collections import Counter

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
G = os.path.join(ROOT, 'graphics/pokemon/mewtwo/')
SRC = G + 'source/'
BG = (152, 208, 160)


def read_pal(path):
    return [tuple(int(t) for t in l.split()) for l in open(path).read().replace('\r', '').split('\n')[3:19]]


def write_pal(path, cols):
    cols = list(cols) + [(0, 0, 0)] * (16 - len(cols))
    with open(path, 'w', newline='') as f:
        f.write('JASC-PAL\r\n0100\r\n16\r\n' + ''.join('%d %d %d\r\n' % c for c in cols))


# Armored Mewtwo's palettes as the Armored Mega X / Y sprites were drawn on (before the Armored import fix)
OLD_ARMORED = (
    [BG, (216, 208, 232), (184, 184, 200), (168, 168, 168), (128, 128, 144), (168, 128, 200), (128, 88, 152),
     (112, 112, 120), (88, 88, 88), (96, 96, 104), (88, 64, 112), (64, 64, 72), (48, 48, 56), (24, 24, 32),
     (16, 8, 16), (72, 128, 192)],
    [BG, (216, 216, 240), (192, 192, 208), (144, 160, 192), (104, 128, 168), (128, 200, 64), (80, 152, 0),
     (88, 104, 136), (72, 88, 112), (72, 88, 120), (48, 88, 32), (56, 64, 88), (48, 56, 72), (24, 40, 48),
     (0, 16, 0), (136, 112, 72)])


def pals(sub, ow=False):
    n, s = ('overworld_normal.pal', 'overworld_shiny.pal') if ow else ('normal.pal', 'shiny.pal')
    return read_pal(G + sub + n), read_pal(G + sub + s)


def delta_shiny(pairs):
    N = [c for n, s in pairs for c in n[1:]]
    D = [tuple(sc[j] - nc[j] for j in range(3)) for n, s in pairs for nc, sc in zip(n[1:], s[1:])]

    def f(c):
        i = min(range(len(N)), key=lambda i: sum((N[i][j] - c[j]) ** 2 for j in range(3)))
        return tuple(max(0, min(255, c[j] + D[i][j])) for j in range(3))
    return f


def hsv(c):
    return colorsys.rgb_to_hsv(*[v / 255 for v in c])


TURN = hsv((120, 200, 48))[0] - hsv((148, 65, 189))[0]   # Mewtwo's purple -> his shiny green


def shadow_shiny(c):
    h, s, v = hsv(c)
    if s > 0.35 and v > 0.25 and (h < 0.2 or h > 0.95):
        r, g, b = colorsys.hsv_to_rgb((h + TURN) % 1, s, v)
        return (round(r * 255), round(g * 255), round(b * 255))
    return c


def load(path):
    im = Image.open(path)
    if im.mode == 'P':
        a = im.convert('RGBA')
        q, ip = a.load(), im.load()
        for y in range(im.height):
            for x in range(im.width):
                if ip[x, y] == 0:
                    q[x, y] = (0, 0, 0, 0)
        return a
    return im.convert('RGBA')


def colours(imgs):
    cnt = Counter()
    for a in imgs:
        cnt.update(c[:3] for c in a.getdata() if c[3])
    return cnt


def reduce(cnt, n=15):
    """{colour: kept colour}: the closest two merged (the rarer into the commoner) until n are left"""
    keep = dict(cnt)
    to = {c: c for c in cnt}
    merged = []
    while len(keep) > n:
        cs = list(keep)
        a, b = min(((a, b) for i, a in enumerate(cs) for b in cs[i + 1:]),
                   key=lambda p: sum((p[0][j] - p[1][j]) ** 2 for j in range(3)))
        if keep[a] > keep[b]:
            a, b = b, a
        keep[b] += keep.pop(a)
        for k, v in to.items():
            if v == a:
                to[k] = b
        merged.append((a, b, cnt[a]))
    return to, merged


def indexed(a, pal, to):
    lut = {c: i for i, c in enumerate(pal)}
    out = Image.new('P', a.size, 0)
    o, q = out.load(), a.load()
    for y in range(a.height):
        for x in range(a.width):
            if q[x, y][3]:
                o[x, y] = lut[to[q[x, y][:3]]]
    out.putpalette([v for c in pal + [(0, 0, 0)] * (16 - len(pal)) for v in c])
    return out


def order(cnt, to):
    """the palette: the background, then the kept colours light to dark"""
    kept = sorted(set(to.values()), key=lambda c: -(c[0] * 3 + c[1] * 6 + c[2]))
    return [BG] + kept


def battle(form, shiny):
    out = G + form + '/'
    os.makedirs(out, exist_ok=True)
    front, back = load(SRC + form + '_front.png'), load(SRC + form + '_back.png')
    to, merged = reduce(colours([front, back]))
    pal = order(None, to)
    if front.size == (64, 128):
        indexed(front, pal, to).save(out + 'anim_front.png')
    else:
        # bigger than 64x64 (one frame): front_big.png, one 96x96 frame with the figure's feet on the row a 64x64
        # front's are (row 79: a 96x96 picture is centred where a 64x64 one is), drawn where the game has room for
        # it (src/pw_big_mon_pics.c); anim_front.png, two 64x64 frames of the figure's bottom and middle, everywhere else
        fig = front.crop(front.getbbox())
        w, h = fig.size
        big = Image.new('RGBA', (96, 96), (0, 0, 0, 0))
        big.alpha_composite(fig, ((96 - w) // 2, 80 - h))
        indexed(big, pal, to).save(out + 'front_big.png')
        small = big.crop((16, 16, 80, 80))
        two = Image.new('RGBA', (64, 128), (0, 0, 0, 0))
        two.alpha_composite(small, (0, 0))
        two.alpha_composite(small, (0, 64))
        indexed(two, pal, to).save(out + 'anim_front.png')
        if os.path.exists(out + 'front.png'):
            os.remove(out + 'front.png')
    indexed(back, pal, to).save(out + 'back.png')
    write_pal(out + 'normal.pal', pal)
    write_pal(out + 'shiny.pal', [BG] + [shiny(c) for c in pal[1:]])
    print('%-22s battle %2d colours%s%s' % (form, len(pal) - 1, ' (front %dx%d)' % front.size if front.size != (64, 128) else '',
                                           ''.join('\n    merged %s -> %s (%d px)' % m for m in merged)))


def overworld(form, shiny):
    out = G + form + '/'
    ow = load(SRC + form + '_overworld.png')
    to, merged = reduce(colours([ow]))
    pal = order(None, to)
    indexed(ow, pal, to).save(out + 'overworld.png')
    write_pal(out + 'overworld_normal.pal', pal)
    write_pal(out + 'overworld_shiny.pal', [BG] + [shiny(c) for c in pal[1:]])
    Image.open(SRC + form + '_icon.png').save(out + 'icon.png')
    print('%-22s overworld %2d colours' % (form, len(pal) - 1) + ''.join('\n    merged %s -> %s (%d px)' % m for m in merged))


def main():
    mx, my, ar = pals('mega_x/'), pals('mega_y/'), pals('armored/')
    ax = delta_shiny([mx, OLD_ARMORED, ar])
    ay = delta_shiny([my, OLD_ARMORED, ar])
    battle('armored_mega_x', ax)
    battle('armored_mega_y', ay)
    overworld('armored', delta_shiny([ar]))
    overworld('armored_mega_x', delta_shiny([pals('mega_x/', True), ar]))
    overworld('armored_mega_y', delta_shiny([pals('mega_y/', True), ar]))
    for f in ('shadow', 'shadow_mega_x', 'shadow_mega_y', 'shadow_armored', 'shadow_armored_mega_x',
              'shadow_armored_mega_y'):
        battle(f, shadow_shiny)
        overworld(f, shadow_shiny)


if __name__ == '__main__':
    main()
