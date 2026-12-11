"""Pokémon World: the Badge Case's Kalos, Alola and Team MZ sheets, and the Royale Card / Team MZ Badge item icons.

Run from the repository root:  python3 tools/pokemon_world/badge_art/make.py

Sources (this folder, see PROJECT_CREDITS.md):
  graphics/modern/badges/kalos/*.png  the 8 Kalos Gym Badges (Bulbapedia's archive of the game art)
  alola_<type>.jpg                    the 7 Trial Symbols, as supplied by the project owner
  team_mz_logo.png                    Team MZ's logo, as supplied by the project owner
Writes:
  graphics/badge_case/{kalos,alola,mz}.png         128x16 sheets: eight 16x16 badges (Badge Case, src/badge_case.c)
  graphics/items/icons/{royale_card,team_mz_badge}.png and graphics/items/icon_palettes/*.pal
"""
import os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
R = os.path.abspath(os.path.join(HERE, '..', '..', '..')) + '/'
T = (255, 0, 255)          # transparent (index 0)
OUTLINE = (16, 16, 24)     # every badge's 1px outline (as the Unova row)

KALOS = ['Bug', 'Cliff', 'Rumble', 'Plant', 'Voltage', 'Fairy', 'Psychic', 'Iceberg']   # Badge Case order
ALOLA = ['normal', 'water', 'fire', 'grass', 'electric', 'ghost', 'fairy']              # Ilima ... Mina


def clear_from_corners(im, is_bg):
    """Flood-fill the background from the corners to transparent (is_bg(r, g, b) says what counts)."""
    im = im.convert('RGBA')
    w, h = im.size
    px = im.load()
    todo = [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        r, g, b, a = px[x, y]
        if a and not is_bg(r, g, b):
            continue
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in seen:
                seen.add((nx, ny))
                todo.append((nx, ny))
    return im


def peel(im, is_edge, times):
    """Strip edge pixels (is_edge) that touch transparency, `times` layers deep (the Trial Symbols' white rim)."""
    px = im.load()
    w, h = im.size
    for _ in range(times):
        drop = [(x, y) for y in range(h) for x in range(w)
                if px[x, y][3] and is_edge(*px[x, y][:3]) and any(
                    not (0 <= x + dx < w and 0 <= y + dy < h) or px[x + dx, y + dy][3] == 0
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
        if not drop:
            break
        for p in drop:
            px[p] = (0, 0, 0, 0)
    return im


def fit(im, size):
    """Crop to the art and shrink it to fit size x size, centred (RGBA)."""
    im = im.crop(im.getbbox())
    s = size / max(im.size)
    im = im.resize((max(1, round(im.width * s)), max(1, round(im.height * s))), Image.LANCZOS)
    out = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    out.paste(im, ((size - im.width) // 2, (size - im.height) // 2))
    return out


def palettize(img, n, fixed=None):
    """The opaque pixels of an RGBA image -> (index per pixel, n colours or fewer). With `fixed`, each pixel takes
    the nearest of those colours; otherwise the quantizer with the least error over the opaque pixels wins."""
    w, h = img.size
    px = [img.getpixel((x, y)) for y in range(h) for x in range(w)]
    opaque = [p[:3] for p in px if p[3] >= 128]

    def nearest(c, pal):
        return min(range(len(pal)), key=lambda k: sum((a - b) ** 2 for a, b in zip(c, pal[k])))

    if fixed is None:
        row = Image.new('RGB', (len(opaque), 1))
        row.putdata(opaque)
        best = None
        for m in (Image.Quantize.MEDIANCUT, Image.Quantize.MAXCOVERAGE, Image.Quantize.FASTOCTREE,
                  Image.Quantize.LIBIMAGEQUANT):
            try:
                q = row.quantize(n, method=m)
            except (ValueError, OSError):
                continue
            qp = q.getpalette() + [0] * (3 * n)
            pal = [tuple(qp[k * 3:k * 3 + 3]) for k in range(n)]
            err = sum(sum((a - b) ** 2 for a, b in zip(c, pal[k])) for c, k in zip(opaque, q.get_flattened_data()))
            if best is None or err < best[0]:
                best = (err, pal)
        fixed = best[1]
    cache = {}
    idx = []
    for p in px:
        if p[3] < 128:
            idx.append(None)
        else:
            if p[:3] not in cache:
                cache[p[:3]] = nearest(p[:3], fixed)
            idx.append(cache[p[:3]])
    return idx, list(fixed)


def sheet(badges, name, fixed=None):
    """Eight 14x14 badges (RGBA) -> one 128x16 indexed sheet, each with a 1px outline, one shared palette."""
    strip = Image.new('RGBA', (14 * len(badges), 14), (0, 0, 0, 0))
    for i, b in enumerate(badges):
        strip.paste(b, (14 * i, 0))
    idx, cols = palettize(strip, 14, fixed)
    pal = [T] + cols + [(0, 0, 0)] * (14 - len(cols)) + [OUTLINE]
    out = Image.new('P', (128, 16), 0)
    flat = [c for rgb in pal for c in rgb]
    out.putpalette(flat + [0] * (768 - len(flat)))
    W = strip.width
    for i in range(len(badges)):
        ox = 16 * i + 1
        for y in range(14):
            for x in range(14):
                k = idx[y * W + 14 * i + x]
                if k is not None:
                    out.putpixel((ox + x, y + 1), k + 1)
        # the outline: every empty pixel next to the badge
        for y in range(16):
            for x in range(16 * i, 16 * i + 16):
                if out.getpixel((x, y)) == 0 and any(
                        16 * i <= x + dx < 16 * i + 16 and 0 <= y + dy < 16
                        and out.getpixel((x + dx, y + dy)) not in (0, 15)
                        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    out.putpixel((x, y), 15)
    out.save(R + f'graphics/badge_case/{name}.png')


def icon(img, name):
    """A 24x24 item icon (the art centred) and its JASC palette."""
    idx, cols = palettize(img, 15)
    pal = [T] + cols + [(0, 0, 0)] * (15 - len(cols))
    out = Image.new('P', (24, 24), 0)
    flat = [c for rgb in pal for c in rgb]
    out.putpalette(flat + [0] * (768 - len(flat)))
    ox, oy = (24 - img.width) // 2, (24 - img.height) // 2
    for y in range(img.height):
        for x in range(img.width):
            k = idx[y * img.width + x]
            if k is not None:
                out.putpixel((x + ox, y + oy), k + 1)
    out.save(R + f'graphics/items/icons/{name}.png')
    with open(R + f'graphics/items/icon_palettes/{name}.pal', 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join(f'{r} {g} {b}\n' for r, g, b in pal))


# The Trial Symbols share their frame (black, gold, brown); the drop is each captain's colour (sampled from the
# sources). Each 14x14 symbol takes the nearest of these, so the drops stay their own colours.
SYMBOL_FRAME = [(0, 0, 0), (242, 206, 72), (139, 94, 40)]


# At 14x14 the symbol's thin gold ring doesn't survive shrinking, so each one is placed by hand at that size from
# the source design: Y gold ring, K black, B brown petals (with the cross), D the captain's drop.
SYMBOL_PIXELS = [
    '.....YYYY.....',
    '...YYKKKKYY...',
    '..YKKDDDDKKY..',
    '.YYKDDDDDDKYY.',
    'YKKKKDDDDKKKKY',
    'YKBBBKDDKBBBKY',
    'YKKKKKKKKKKKKY',
    'YKBBBBKKBBBBKY',
    'YKKBBBKKBBBKKY',
    '.YYKKBKKBKKYY.',
    '..YKBBKKBBKY..',
    '..YKBBKKBBKY..',
    '...YKKKKKKY...',
    '....YYYYYY....',
]


def trial_symbol_pixels(t):
    cols = {'K': SYMBOL_FRAME[0], 'Y': SYMBOL_FRAME[1], 'B': SYMBOL_FRAME[2], 'D': drop_colour(t)}
    im = Image.new('RGBA', (14, 14), (0, 0, 0, 0))
    for y, row in enumerate(SYMBOL_PIXELS):
        for x, c in enumerate(row):
            if c != '.':
                im.putpixel((x, y), cols[c] + (255,))
    return im


def drop_colour(t):
    im = Image.open(os.path.join(HERE, f'alola_{t}.jpg')).convert('RGB')
    w, h = im.size
    box = im.crop((w // 2 - 6, int(h * 0.30) - 6, w // 2 + 6, int(h * 0.30) + 6)).resize((1, 1), Image.BOX)
    return box.getpixel((0, 0))


def trial_symbol(t):
    im = Image.open(os.path.join(HERE, f'alola_{t}.jpg')).convert('RGB')
    # the dark backdrop up to the thin white rim, then the rim itself
    im = clear_from_corners(im, lambda r, g, b: max(r, g, b) < 120)
    return peel(im, lambda r, g, b: min(r, g, b) > 110, 12)


def mz_logo():
    """The logo as a solid emblem: its gaps filled black (as it shows on a dark backdrop), its white rim gone."""
    im = clear_from_corners(Image.open(os.path.join(HERE, 'team_mz_logo.png')),
                            lambda r, g, b: min(r, g, b) > 200)
    px = im.load()
    w, h = im.size
    # what the corner fill didn't reach and is still see-through: the gaps inside the logo
    outside = set()
    todo = [(0, 0)]
    while todo:
        x, y = todo.pop()
        if (x, y) in outside or not (0 <= x < w and 0 <= y < h) or px[x, y][3] >= 128:
            continue
        outside.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    for y in range(h):
        for x in range(w):
            if px[x, y][3] < 128 and (x, y) not in outside:
                px[x, y] = (0, 0, 0, 255)
    return peel(im, lambda r, g, b: min(r, g, b) > 200, 40)


def royale_card():
    """A plain card: navy, a gold band and chip, a white name line (22x15 art in a 24x24 icon)."""
    im = Image.new('RGBA', (22, 16), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, 21, 15), 2, fill=(24, 32, 64), outline=(8, 8, 16))
    d.rectangle((1, 3, 20, 5), fill=(232, 184, 64))
    d.rectangle((3, 8, 7, 12), fill=(248, 216, 96), outline=(176, 128, 40))
    d.line((5, 8, 5, 12), fill=(176, 128, 40))
    d.line((10, 9, 18, 9), fill=(232, 232, 240))
    d.line((10, 12, 15, 12), fill=(144, 152, 184))
    return im


if __name__ == '__main__':
    sheet([fit(Image.open(R + f'graphics/modern/badges/kalos/{n}_Badge.png').convert('RGBA'), 14) for n in KALOS], 'kalos')
    sheet([trial_symbol_pixels(t) for t in ALOLA], 'alola', SYMBOL_FRAME + [drop_colour(t) for t in ALOLA])
    sheet([fit(mz_logo(), 14)], 'mz')
    icon(fit(mz_logo(), 22), 'team_mz_badge')
    icon(royale_card(), 'royale_card')
    print('badge sheets: kalos, alola, mz; icons: team_mz_badge, royale_card')
