# Pokémon World: makes the Pokénav ribbon icons for the Sinnoh and Unova ribbon pages.
#
#   python3 tools/pokemon_world/ribbon_icons_extra.py [preview.png]
#
# Writes src/data/pokenav/ribbon_icons_extra.h (generated, do not edit by hand):
#   - a 32x32 16-colour icon and palette per ribbon, for the zoomed-in ribbon (sprite);
#   - a 16x16 icon per ribbon, for the ribbon grid (BG), sharing a few BG palettes per page.
#
# Sources: the Gen VIII icons in graphics/modern/ribbons/gen8_9 (Sinnoh ribbons) and the
# 32x32 Unova icons in graphics/ribbons/unova. Sinnoh ribbons with no Gen VIII icon here
# (the Ability ribbons, History, Red/Green/Blue, Festival, Carnival and the Super Contest
# ranks) are drawn with the Gen III Pokénav icons instead, in src/pokenav_ribbons_summary.c.
import os, sys
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
GEN8 = os.path.join(ROOT, 'graphics/modern/ribbons/gen8_9')
UNOVA = os.path.join(ROOT, 'graphics/ribbons/unova')
OUT = os.path.join(ROOT, 'src/data/pokenav/ribbon_icons_extra.h')

TRANSPARENT = (197, 197, 246)   # icons1.pal index 0
OUTLINE = (74, 74, 82)          # the Gen III ribbon outline
SMALL_PALS = 7                  # BG palettes 7-9 and 11-14 (see pokenav_ribbons_summary.c)

SINNOH = [  # (enum suffix, Gen VIII file)
    ('SINNOH_CHAMPION', 'Sinnoh_Champion_Ribbon_VIII'),
    ('ALERT', 'Alert_Ribbon_VIII'), ('SHOCK', 'Shock_Ribbon_VIII'), ('DOWNCAST', 'Downcast_Ribbon_VIII'),
    ('CARELESS', 'Careless_Ribbon_VIII'), ('RELAX', 'Relax_Ribbon_VIII'), ('SNOOZE', 'Snooze_Ribbon_VIII'),
    ('SMILE', 'Smile_Ribbon_VIII'),
    ('GORGEOUS', 'Gorgeous_Ribbon_VIII'), ('ROYAL', 'Royal_Ribbon_VIII'),
    ('GORGEOUS_ROYAL', 'Gorgeous_Royal_Ribbon_VIII'), ('FOOTPRINT', 'Footprint_Ribbon_VIII'),
    ('RECORD', 'Record_Ribbon_VIII'), ('LEGEND', 'Legend_Ribbon_VIII'),
    ('CLASSIC', 'Classic_Ribbon_VIII'), ('PREMIER', 'Premier_Ribbon_VIII'),
]
UNOVA_ICONS = [('UNOVA_CHAMPION', 'champion'), ('UNOVA_SUBWAY_SINGLE', 'subway_single'),
               ('UNOVA_SUBWAY_DOUBLE', 'subway_double'), ('UNOVA_SUBWAY_MULTI', 'subway_multi'),
               ('UNOVA_SUBWAY_WIFI', 'subway_wifi'), ('UNOVA_BLACK', 'black'), ('UNOVA_WHITE', 'white'),
               ('UNOVA_PALDEA_CHAMPION', 'paldea_champion'), ('UNOVA_WORLD_CHAMPION', 'world_champion')]   # Geeta's (the Paldea story, Part 4)


def gba(c):   # 15-bit colour, as the GBA shows it
    return tuple((v >> 3) * 255 // 31 for v in c)


def edges(mask, w, h):
    out = set()
    for y in range(h):
        for x in range(w):
            if not mask[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                X, Y = x + dx, y + dy
                if not (0 <= X < w and 0 <= Y < h) or not mask[Y][X]:
                    out.add((x, y))
                    break
    return out


def quantize(pixels, n):
    """pixels: list of RGB; returns up to n colours (median cut)."""
    im = Image.new('RGB', (len(pixels), 1))
    im.putdata(pixels)
    q = im.quantize(colors=n, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    p = q.getpalette()[:n * 3]
    return [tuple(p[i * 3:i * 3 + 3]) for i in range(n)]


def nearest(c, pal):
    return min(range(len(pal)), key=lambda i: sum((a - b) ** 2 for a, b in zip(c, pal[i])))


def make_palette(cols):
    pal = [TRANSPARENT, OUTLINE]
    for c in cols:
        c = OUTLINE if max(c) < 70 else gba(c)
        if c not in pal:
            pal.append(c)
    while len(pal) < 16:
        pal.append((0, 0, 0))
    return pal[:16]


def big_from_art(path, target=30):
    """Gen VIII art -> (32x32 index list, palette), like the Unova icons."""
    im = Image.open(path).convert('RGBA')
    im = im.crop(im.getchannel('A').point(lambda v: 255 if v > 128 else 0).getbbox())
    w, h = im.size
    s = target / max(w, h)
    im = im.resize((max(1, round(w * s)), max(1, round(h * s))), Image.LANCZOS)
    return rgba_to_indexed(im, 32)


def rgba_to_indexed(im, size, pal=None):
    px = im.load()
    W, H = im.size
    mask = [[px[x, y][3] > 140 for x in range(W)] for y in range(H)]
    edge = edges(mask, W, H)
    inner = [(x, y) for y in range(H) for x in range(W) if mask[y][x]]
    if pal is None:
        pal = make_palette(quantize([px[x, y][:3] for x, y in inner if (x, y) not in edge] or [OUTLINE], 14))
    idx = [0] * (size * size)
    ox, oy = (size - W) // 2, (size - H) // 2
    for x, y in inner:
        if (x, y) in edge:
            i = 1
        else:
            c = gba(px[x, y][:3])
            i = 1 if max(c) < 70 else 2 + nearest(c, pal[2:])
        idx[(oy + y) * size + ox + x] = i
    return idx, pal


def to_rgba(idx, pal, size):
    im = Image.new('RGBA', (size, size))
    im.putdata([(0, 0, 0, 0) if i == 0 else pal[i] + (255,) for i in idx])
    return im


def small_rgba(idx, pal):
    return to_rgba(idx, pal, 32).resize((16, 16), Image.BOX)


def tiles(idx, size):
    """4bpp tiles in row-major tile order, as u32 words."""
    data = []
    for ty in range(size // 8):
        for tx in range(size // 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    a = idx[(ty * 8 + y) * size + tx * 8 + x]
                    b = idx[(ty * 8 + y) * size + tx * 8 + x + 1]
                    data.append(a | (b << 4))
    return [data[i] | (data[i + 1] << 8) | (data[i + 2] << 16) | (data[i + 3] << 24) for i in range(0, len(data), 4)]


def pal15(pal):
    return [(r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) for r, g, b in pal]


def group_icons(smalls, ngroups):
    """Merge icons into ngroups palettes, joining the pair that loses least colour each time."""
    groups = [[i] for i in range(len(smalls))]

    def colours(g):
        out = []
        for i in g:
            im = smalls[i]
            out += [p[:3] for p in im.getdata() if p[3] > 140]
        return out

    def cost(g):
        cols = colours(g)
        q = quantize(cols, 14)
        return sum(min(sum((a - b) ** 2 for a, b in zip(c, qq)) for qq in q) for c in cols[::3])

    base = {tuple(g): cost(g) for g in groups}
    while len(groups) > ngroups:
        best = None
        for a in range(len(groups)):
            for b in range(a + 1, len(groups)):
                m = groups[a] + groups[b]
                d = cost(m) - base[tuple(groups[a])] - base[tuple(groups[b])]
                if best is None or d < best[0]:
                    best = (d, a, b, m)
        _, a, b, m = best
        base[tuple(m)] = cost(m)
        groups = [g for k, g in enumerate(groups) if k not in (a, b)] + [m]
    return groups


def main():
    names, bigs, smallidx, smallslot = [], [], [], []
    page_pals = {}

    # Sinnoh: big icons from the Gen VIII art; small icons share SMALL_PALS palettes
    s_big = [big_from_art(os.path.join(GEN8, f + '.png')) for _, f in SINNOH]
    s_small = [small_rgba(i, p) for i, p in s_big]
    groups = group_icons(s_small, SMALL_PALS)
    slot = {}
    pals = []
    for gi, g in enumerate(groups):
        cols = []
        for i in g:
            im = s_small[i]
            px = im.load()
            mask = [[px[x, y][3] > 140 for x in range(16)] for y in range(16)]
            e = edges(mask, 16, 16)
            cols += [px[x, y][:3] for y in range(16) for x in range(16) if mask[y][x] and (x, y) not in e]
        pals.append(make_palette(quantize(cols, 14)))
        for i in g:
            slot[i] = gi
    while len(pals) < SMALL_PALS:
        pals.append(make_palette([]))
    page_pals['Sinnoh'] = pals
    for k, (n, _) in enumerate(SINNOH):
        names.append(n)
        bigs.append(s_big[k])
        smallidx.append(rgba_to_indexed(s_small[k], 16, pals[slot[k]])[0])
        smallslot.append(slot[k])

    # Unova: the existing 32x32 icons; each small icon uses its big icon's palette
    pals = []
    for k, (n, f) in enumerate(UNOVA_ICONS):
        im = Image.open(os.path.join(UNOVA, f + '.png'))
        pal = [tuple(map(int, l.split())) for l in open(os.path.join(UNOVA, f + '.pal')).read().split('\n')[3:19]]
        idx = list(im.getdata())
        names.append(n)
        bigs.append((idx, pal))
        if len(pals) < SMALL_PALS:
            pals.append(pal)
            smallidx.append(rgba_to_indexed(small_rgba(idx, pal), 16, pal)[0])
            smallslot.append(k)
        else:   # past the page's BG palettes: the closest one already there
            sm = small_rgba(idx, pal)
            def cost(p):
                return sum(min(sum((a - b) ** 2 for a, b in zip(c, q)) for q in p[1:]) for c in pal[2:] if c != (0, 0, 0))
            best = min(range(len(pals)), key=lambda i: cost(pals[i]))
            smallidx.append(rgba_to_indexed(sm, 16, pals[best])[0])
            smallslot.append(best)
    page_pals['Unova'] = pals

    L = ['// Generated by tools/pokemon_world/ribbon_icons_extra.py: do not edit by hand.',
         '// Pokénav icons of the Sinnoh (Gen IV) and Unova ribbons that have no Gen III icon.', '',
         'enum {']
    L += [f'    EXTRA_RIBBON_ICON_{n},' for n in names]
    L += ['    EXTRA_RIBBON_ICON_COUNT,', '};', '',
          f'#define EXTRA_RIBBON_SMALL_PALS {SMALL_PALS}', '']
    for page, pals in page_pals.items():
        L.append(f'static const u16 sExtraRibbonSmallPals_{page}[EXTRA_RIBBON_SMALL_PALS][16] =\n{{')
        for p in pals:
            L.append('    {' + ', '.join(f'0x{v:04X}' for v in pal15(p)) + '},')
        L += ['};', '']
    L.append('// Which of its page\'s small-icon palettes each icon uses')
    L.append('static const u8 sExtraRibbonSmallPalSlot[EXTRA_RIBBON_ICON_COUNT] =\n{')
    L += [f'    [EXTRA_RIBBON_ICON_{n}] = {s},' for n, s in zip(names, smallslot)]
    L += ['};', '']
    L.append('// 16x16 icons, 4 tiles each (top left, top right, bottom left, bottom right)')
    L.append('static const u32 sExtraRibbonSmall_Gfx[EXTRA_RIBBON_ICON_COUNT][32] =\n{')
    for n, idx in zip(names, smallidx):
        w = tiles(idx, 16)
        L.append(f'    [EXTRA_RIBBON_ICON_{n}] = {{')
        for i in range(0, 32, 8):
            L.append('        ' + ', '.join(f'0x{v:08X}' for v in w[i:i + 8]) + ',')
        L.append('    },')
    L += ['};', '']
    L.append('// 32x32 icons for the zoomed-in ribbon')
    L.append('static const u32 sExtraRibbonBig_Gfx[EXTRA_RIBBON_ICON_COUNT][128] =\n{')
    for n, (idx, pal) in zip(names, bigs):
        w = tiles(idx, 32)
        L.append(f'    [EXTRA_RIBBON_ICON_{n}] = {{')
        for i in range(0, 128, 8):
            L.append('        ' + ', '.join(f'0x{v:08X}' for v in w[i:i + 8]) + ',')
        L.append('    },')
    L += ['};', '']
    L.append('static const u16 sExtraRibbonBig_Pal[EXTRA_RIBBON_ICON_COUNT][16] =\n{')
    for n, (idx, pal) in zip(names, bigs):
        L.append(f'    [EXTRA_RIBBON_ICON_{n}] = {{' + ', '.join(f'0x{v:04X}' for v in pal15(pal)) + '},')
    L += ['};', '']
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w', newline='\n') as f:
        f.write('\n'.join(L))
    print('wrote', OUT, len(names), 'icons; Sinnoh groups', groups)

    if len(sys.argv) > 1:   # preview: big row, then small row (with its shared palette), x4
        n = len(names)
        sheet = Image.new('RGB', (36 * n, 56), (40, 40, 48))
        for k in range(n):
            idx, pal = bigs[k]
            sheet.paste(to_rgba(idx, pal, 32), (36 * k + 2, 2), to_rgba(idx, pal, 32))
            sp = page_pals['Sinnoh' if k < len(SINNOH) else 'Unova'][smallslot[k]]
            sm = to_rgba(smallidx[k], sp, 16)
            sheet.paste(sm, (36 * k + 10, 38), sm)
        sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(sys.argv[1])


main()
