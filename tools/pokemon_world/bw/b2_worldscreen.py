"""Pokemon World: the Pokemon World Tournament's bracket screen and faces from Black 2, for the World
Championships (src/pw_worlds_screen.c).

The bracket is overlay 320 (wbt_list_graphic.c), its graphics a/2/4/5: the lattice (screen 9) under the lines and
the crown (screen 10), both with tiles 4 and palette 1; the frames, name plates and growing lines are cells (6, tiles
5, palette 2) played by the animations in 11. The faces are a/2/9/1: per trainer class its tiles (2 * class) and
palette (+ 1), the 32x32 face in tile columns 28-31 of a sheet 32 tiles wide. Whoever isn't in Black 2 gets their own
battle picture's head, pixel for pixel (a picture in two layers loses colours past 15).

Output, graphics/pw_worlds/screen/: bg.bin (the 256x192 picture, a palette number a pixel), palette.bin (the picture's
and the cells' colours), cells.bin, faces.bin (32x32, 4bpp tiles) and face_pals.bin; src/data/pw_worlds_screen.h;
graphics/unova2/gimmicks/map_scroll.json."""
import glob
import json
import os
import re
import struct
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE)]
os.environ['GAME'] = 'b2'
import b2_pwt                # noqa: E402
import demos                 # noqa: E402
import import_bw as I        # noqa: E402

OUT = 'graphics/pw_worlds/screen'
COLOURS = 120                # the picture's and the cells' palette; the faces' eight follow at 128
LAST_CELL = 55
SIZES = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16),
         (1, 3): (64, 32), (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}
# the player characters with a face there: their battle pictures -> trainer class
PLAYERS = {'TRAINER_PIC_PW_NATE': 0, 'TRAINER_PIC_PW_ROSA': 1, 'TRAINER_PIC_PW_HILBERT': 182, 'TRAINER_PIC_PW_HILDA': 183}

# the heads the rule below misses (a hat, a raised arm...): battle picture -> the crop's corner
HEADS = {'TRAINER_PIC_PW_KALOS_CLEMONT': (16, 6), 'TRAINER_PIC_PW_KALOS_VALERIE': (27, 2),
         'TRAINER_PIC_B2_80': (19, 2), 'TRAINER_PIC_B2_185': (14, 3)}


def battle_picture(pic, tables):
    """A front picture as RGBA, its overlay on it."""
    m = re.search(r'\[%s\] =\s*\{\s*\.frontPic = \w+\(([^)]*)\)' % pic, tables)
    image = None
    for name in [m[1].split(',')[0]] + [a.strip() for a in m[1].split(',')[3:4] if 'Overlay' in a]:
        path = re.search(r'\b%s\[\] = \w+\("([^"]+)"' % name, tables)[1]
        layer = Image.open(path if path.endswith('.png') else path.split('.')[0] + '.png')
        clear = layer.getpixel((0, 0)) if layer.mode != 'P' else 0
        data = layer.getdata()
        rgba = layer.convert('RGB').convert('RGBA')
        rgba.putalpha(Image.new('L', layer.size))
        rgba.putdata([c[:3] + (0 if v == clear else 255,) for c, v in zip(layer.convert('RGB').getdata(), data)])
        rgba = rgba.crop((0, 0, layer.width, layer.width))
        image = Image.alpha_composite(image, rgba) if image else rgba
    return image


def head(pic, image):
    """Its 32x32 face as 4bpp tiles and 16 colours."""
    w = image.width
    solid = [[image.getpixel((x, y))[3] > 0 for x in range(w)] for y in range(w)]
    top = next(y for y in range(w) if sum(solid[y]) >= 3)
    xs = [x for y in range(top, top + 14) for x in range(w) if solid[y][x]]
    x0, y0 = HEADS.get(pic, (min(max(sum(xs) // len(xs) - 16, 0), w - 32), max(min(top - 1, w - 32), 0)))
    face = image.crop((x0, y0, x0 + 32, y0 + 32))
    # Gen 3's colours first (5 bits each), then 15 at most
    used = sorted({tuple(v >> 3 for v in c[:3]) for c in face.getdata() if c[3]})
    if len(used) > 15:
        strip = Image.new('RGB', (sum(1 for c in face.getdata() if c[3]), 1))
        strip.putdata([c[:3] for c in face.getdata() if c[3]])
        q = strip.quantize(15, Image.Quantize.MEDIANCUT, 3).getpalette()[:45]
        used = [tuple(v >> 3 for v in q[i:i + 3]) for i in range(0, 45, 3)]
    tiles = bytearray(512)
    for y in range(32):
        for x in range(32):
            c = face.getpixel((x, y))
            if c[3]:
                c = tuple(v >> 3 for v in c[:3])
                k = min(range(len(used)), key=lambda i: sum((a - b) ** 2 for a, b in zip(used[i], c))) + 1
                tiles[(y // 8 * 4 + x // 8) * 32 + y % 8 * 4 + x % 8 // 2] |= k << (x & 1) * 4
    pal = [0] + [r | g << 5 | b << 10 for r, g, b in used]
    return bytes(tiles), struct.pack('<16H', *pal, *[0] * (16 - len(pal)))


def u16(b, o):
    return struct.unpack_from('<H', b, o)[0]


def unlz(b):
    """LZ10 / LZ11, or None if it isn't."""
    if len(b) < 8 or b[0] not in (0x10, 0x11):
        return None
    n, o, p = b[1] | b[2] << 8 | b[3] << 16, bytearray(), 4
    if not 16 <= n <= 0x200000:
        return None
    try:
        while len(o) < n:
            f = b[p]
            p += 1
            for i in range(8):
                if len(o) >= n:
                    break
                if not f & 0x80 >> i:
                    o.append(b[p])
                    p += 1
                    continue
                k = b[p] >> 4
                if b[0] == 0x10 or k > 1:
                    size, d, used = k + (3 if b[0] == 0x10 else 1), (b[p] & 15) << 8 | b[p + 1], 2
                elif k == 0:
                    size, d, used = ((b[p] & 15) << 4 | b[p + 1] >> 4) + 0x11, (b[p + 1] & 15) << 8 | b[p + 2], 3
                else:
                    size, d, used = ((b[p] & 15) << 12 | b[p + 1] << 4 | b[p + 2] >> 4) + 0x111, (b[p + 2] & 15) << 8 | b[p + 3], 4
                p += used
                if d >= len(o):
                    return None
                for _ in range(size):
                    o.append(o[-d - 1])
    except IndexError:
        return None
    return bytes(o)


def colours(b):
    return list(struct.unpack('<%dH' % ((len(b) - 0x28) // 2), b[0x28:]))


def pixel(d, tile, x, y):
    v = d[tile * 32 + y * 4 + x // 2]
    return v >> 4 if x & 1 else v & 15


def main():
    os.chdir(os.path.join(HERE, '../../..'))
    rom = I.Rom(glob.glob(os.path.expanduser(sys.argv[1] if len(sys.argv) > 1 else '~/roms/b2/*.nds'))[0])

    def files(path):
        return [bytes(unlz(bytes(f)) or f) for f in rom.narc(path)]
    N = files('a/2/4/5')
    table = [0]                       # 0: see-through

    def index(c):
        if c not in table[1:]:
            table.append(c)
        return table.index(c, 1)
    bg = bytearray(256 * 192)
    back, gfx = colours(N[1]), N[4][0x30:]
    assert struct.unpack_from('<I', N[4], 0x1C)[0] == 3
    for s in (9, 10):
        for i in range(32 * 24):
            e = u16(N[s], 0x24 + 2 * i)
            for y in range(8):
                for x in range(8):
                    v = pixel(gfx, e & 1023, 7 - x if e & 1024 else x, 7 - y if e & 2048 else y)
                    if v:
                        bg[(i // 32 * 8 + y) * 256 + i % 32 * 8 + x] = index(back[(e >> 12) * 16 + v])
    obj, sprites, b = N[5][0x30:], colours(N[2]), N[6]
    n, ext = struct.unpack_from('<HH', b, 0x18)
    size, base, shift = 16 if ext & 1 else 8, 0x18 + struct.unpack_from('<I', b, 0x1C)[0], struct.unpack_from('<I', b, 0x20)[0] & 3
    cells, blob = [], b''
    for k in range(LAST_CELL + 1):
        count, _, o = struct.unpack_from('<HHI', b, base + k * size)
        px = {}
        for i in reversed(range(count)):
            a0, a1, a2 = struct.unpack_from('<3H', b, base + n * size + o + 6 * i)
            y0, x0 = (a0 & 255) - 256 * (a0 & 255 > 127), (a1 & 511) - 512 * (a1 & 511 > 255)
            w, h = SIZES[a0 >> 14, a1 >> 14]
            for y in range(h):
                for x in range(w):
                    v = pixel(obj, ((a2 & 1023) << shift) + y // 8 * (w // 8) + x // 8, x % 8, y % 8)
                    if v:
                        px[x0 + (w - 1 - x if a1 & 0x1000 else x), y0 + (h - 1 - y if a1 & 0x2000 else y)] = index(sprites[(a2 >> 12) * 16 + v])
        x0, y0 = min(p[0] for p in px), min(p[1] for p in px)
        w, h = max(p[0] for p in px) - x0 + 1, max(p[1] for p in px) - y0 + 1
        cells.append((x0, y0, w, h, len(blob)))
        blob += bytes(px.get((x0 + x, y0 + y), 0) for y in range(h) for x in range(w))
    assert len(table) <= COLOURS, len(table)

    # the faces: the entrants who are in Black 2 (by battle picture), and its players
    F = files('a/2/9/1')
    h = open('src/data/pw_worlds.h', encoding='utf-8').read()
    pics = dict(PLAYERS)
    for pic, person in re.findall(r'\{_\("[^"]+"\), \w+, (TRAINER_PIC_\w+), \w+, \w+, \w+, \w+, \d+, (\d+), ', h):
        m = re.match(r'TRAINER_PIC_B2_(\d+)$', pic)
        if int(person) in b2_pwt.CLASS:
            pics[pic] = b2_pwt.CLASS[int(person)]
        elif m:
            pics[pic] = int(m[1])
        elif pic == 'TRAINER_PIC_RED_HNS':
            pics[pic] = b2_pwt.CLASS[125]
    known = set(re.findall(r'^\s+(TRAINER_PIC_\w+)', open('include/constants/trainers.h').read(), re.M))
    pics = {k: v for k, v in pics.items() if k in known and 2 * v + 1 < len(F)}
    # (the classes that never enter its tournaments have an empty face there)
    pics = {k: v for k, v in pics.items() if any(any(F[2 * v][0x30 + (r * 32 + c) * 32:][:32]) for r in range(4) for c in range(28, 32))}
    # everyone else who can be on it: the entrants, and what the player can look like
    tables = ''.join(open(f, encoding='utf-8').read() for f in sorted(glob.glob('src/data/graphics/trainers*.h')))
    everyone = list(pics) + re.findall(r'TRAINER_PIC_\w+', h) + re.findall(r'\.trainerPic = (TRAINER_PIC_\w+)', open('src/pokemon_world.c', encoding='utf-8').read())
    everyone += ['TRAINER_PIC_BRENDAN', 'TRAINER_PIC_MAY', 'TRAINER_PIC_RED', 'TRAINER_PIC_LEAF']
    faces, fpals, rows = b'', b'', []
    for pic in dict.fromkeys(everyone):
        if pic not in known or pic == 'TRAINER_PIC_NONE':
            continue
        if pic in pics:
            t = F[2 * pics[pic]][0x30:]
            faces += b''.join(t[(row * 32 + col) * 32:(row * 32 + col) * 32 + 32] for row in range(4) for col in range(28, 32))
            fpals += struct.pack('<16H', *colours(F[2 * pics[pic] + 1])[:16])
        else:
            t, p = head(pic, battle_picture(pic, tables))
            faces, fpals = faces + t, fpals + p
        rows.append('    {%s, %d},' % (pic, len(rows)))
    assert len(faces) == 512 * len(rows)
    # the stadium's own moving textures - the crowd, the side screens (a/0/6/8 file 28) - for platform/web/unova3d.js
    scroll = {m: [[round(v, 3) for v in a or []] for a in t[:2]] for m, t in
              ((m, [x[1] if isinstance(x, tuple) else x for x in t]) for m, t in demos.load_bta(bytes(rom.narc('a/0/6/8')[28])).items())}
    with open('graphics/unova2/gimmicks/map_scroll.json', 'w') as f:
        json.dump({'map381': scroll}, f, separators=(',', ':'))
    os.makedirs(OUT, exist_ok=True)
    table += [0] * (COLOURS - len(table))
    for name, data in (('bg', bytes(bg)), ('palette', struct.pack('<%dH' % COLOURS, *table)), ('cells', blob), ('faces', faces), ('face_pals', fpals)):
        with open('%s/%s.bin' % (OUT, name), 'wb') as f:
            f.write(data)
    with open('src/data/pw_worlds_screen.h', 'w') as f:
        f.write('''// Generated by tools/pokemon_world/bw/b2_worldscreen.py: Black 2's World Tournament bracket (overlay 320, a/2/4/5)
// and faces (a/2/9/1), for src/pw_worlds_screen.c.

#define SCREEN_COLOURS %d

static const u8 sScreenBg[] = INCBIN_U8("%s/bg.bin");           // 256x192, a palette number a pixel
static const u16 sScreenPalette[] = INCBIN_U16("%s/palette.bin");
static const u8 sScreenCells[] = INCBIN_U8("%s/cells.bin");
static const u32 sFaces[] = INCBIN_U32("%s/faces.bin");         // 32x32 each, 4bpp tiles
static const u16 sFacePalettes[] = INCBIN_U16("%s/face_pals.bin");

// a cell: its corner from its place, its size, where it starts in sScreenCells
static const struct { s16 x, y; u16 w, h; u32 at; } sCells[] =
{
%s
};

// whose face is there, by battle picture
static const u16 sFaceOf[][2] =
{
%s
};
''' % (COLOURS, OUT, OUT, OUT, OUT, OUT, '\n'.join('    {%d, %d, %d, %d, %d},   // %d' % (c + (k,)) for k, c in enumerate(cells)), '\n'.join(rows)))
    print('world screen: %d colours, %d cells (%d bytes), %d faces, %d of them Black 2\'s' % (len([c for c in table if c]), len(cells), len(blob), len(rows), len(pics)))


if __name__ == '__main__':
    main()
