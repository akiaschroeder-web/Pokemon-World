"""Pokémon World: Unova's Town Map, Fly map and Pokédex area map: the Town Maps of Pokémon Black and Black 2.

    PYTHONPATH=~/pylib PW_BLACK_ROM=<Black.nds> python3 tools/pokemon_world/unova_town_map.py <Black.nds> <Black 2.nds>

The games' bottom screen (Black a/0/8/5, Black 2 a/0/8/4): the picture of Unova, with the roads and towns on the
layer over it. Where each place is comes from the games' own table (Black a/0/8/6, Black 2 a/0/8/5: 54 bytes a place,
zone and position first). The DS screen's 256x168 map is fitted to the 240x160 screen so that every place is on the
region map's cursor grid (28x15 cells of 8 pixels from (8, 16)); the towns' circles keep their size. Below it is the
DS screen's black bar. Black 2's map is the one of later Unova (src/region_map.c).

Writes graphics/pokenav/region_map/map_unova{,2}.{bin,pal} (a 240x160 picture of palette entries 112 up, drawn as it
is by src/platform/gba_fast_draw.c: no tiles), graphics/pokedex/region_map_unova{,2}.{png,bin,pal} and
src/data/region_map/region_map_layout_unova.h.
"""
import json
import os
import struct
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path[:0] = [os.path.join(ROOT, 'tools/pokemon_world'), os.path.join(ROOT, 'tools/pokemon_world/bw')]
import import_bw   # noqa: E402
import ndspy.lz10   # noqa: E402
import ndspy.narc   # noqa: E402
from bw.intro import lz11   # noqa: E402
from PIL import Image   # noqa: E402

SCALE_X, SCALE_Y = 240 / 256, 0.83
OFF_Y = 4                   # the rows above mirror the picture's top
MAP_H = 168                 # the DS picture's rows; its bar is below
COLORS = 47                 # palette entries 113..159 (112 stays transparent)
W, H = 28, 15
BAR = (8, 8, 8)
# (the narc of the screens, the one of the places)
FILES = {'b1': ('a/0/8/5', 'a/0/8/6'), 'b2': ('a/0/8/4', 'a/0/8/5')}
PAL, PHOTO, ROADS, PHOTO_SCR, ROADS_SCR = 0, 7, 5, 16, 17
CITY, ROUTE, SMALL = 0, 1, 3


def unpack(d):
    return lz11(d) if d[:1] == b'\x11' else ndspy.lz10.decompress(d) if d[:1] == b'\x10' else d


def colours(d):
    n = min(struct.unpack_from('<I', d, 0x20)[0], len(d) - 0x28) // 2
    return [tuple((c >> s & 31) << 3 for s in (0, 5, 10)) for c in struct.unpack_from('<%dH' % n, d, 0x28)]


def screen(scr, char, pal):
    """An 8bpp screen -> a picture; None where it is transparent."""
    w, h = struct.unpack_from('<2H', scr, 0x18)
    off = 0x18 + struct.unpack_from('<I', char, 0x2C)[0]
    out = {}
    for i, e in enumerate(struct.unpack_from('<%dH' % (w * h // 64), scr, 0x24)):
        tx, ty, t = i % (w // 8) * 8, i // (w // 8) * 8, off + (e & 1023) * 64
        for k in range(64):
            x, y = k % 8, k // 8
            v = char[t + (7 - y if e & 2048 else y) * 8 + (7 - x if e & 1024 else x)] if t + 64 <= len(char) else 0
            out[tx + x, ty + y] = pal[v] if v else None
    return out


def to_screen(x, y):
    return x * SCALE_X, y * SCALE_Y + OFF_Y


def cell(x, y):
    sx, sy = to_screen(x, y)
    return min(max(int(sx) // 8 - 1, 0), W - 1), min(max(int(sy) // 8 - 2, 0), H - 1)


def picture(photo, roads, places):
    src = Image.new('RGB', (256, MAP_H))
    src.putdata([photo[x, y] or BAR for y in range(MAP_H) for x in range(256)])
    h = round(MAP_H * SCALE_Y)
    small = src.resize((240, h), Image.LANCZOS)
    out = Image.new('RGB', (240, 160), BAR)
    out.paste(small.crop((0, 0, 240, OFF_Y)).transpose(Image.FLIP_TOP_BOTTOM), (0, 0))
    out.paste(small, (0, OFF_Y))
    marks = [(x, y, 7 if k == CITY else 5 if k == SMALL else 4) for _, x, y, k in places if k != ROUTE]
    near = {(x + i, y + j) for x, y, r in marks for i in range(-r, r + 1) for j in range(-r, r + 1)
            if i * i + j * j <= r * r + r}
    px = out.load()
    for sy in range(OFF_Y, OFF_Y + h):          # the roads
        for sx in range(240):
            p = int((sx + .5) / SCALE_X), int((sy - OFF_Y + .5) / SCALE_Y)
            c = roads.get(p)
            if c and p not in near:
                px[sx, sy] = c
    for x, y, r in marks:                        # the towns and places, at their own size
        cx, cy = to_screen(x + .5, y + .5)
        for i in range(-r, r + 1):
            for j in range(-r, r + 1):
                c = roads.get((x + i, y + j))
                q = int(cx) + i, int(cy) + j
                if c and i * i + j * j <= r * r + r and 0 <= q[0] < 240 and 0 <= q[1] < 160:
                    px[q] = c
    return out


def quantize(im, roads):
    """The picture in COLORS colours, the roads' and towns' own among them."""
    keep = sorted({c for c in roads.values() if c})
    n = {c: sum(1 for v in roads.values() if v == c) for c in keep}
    keep = sorted(keep, key=lambda c: -n[c])[:10] + [BAR]
    rest = im.quantize(COLORS - len(keep), method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).getpalette()
    pal = keep + [tuple(c >> 3 << 3 for c in rest[i:i + 3]) for i in range(0, (COLORS - len(keep)) * 3, 3)]
    memo = {}

    def best(c):
        if c not in memo:
            memo[c] = min(range(len(pal)), key=lambda i: 3 * (pal[i][0] - c[0]) ** 2 + 4 * (pal[i][1] - c[1]) ** 2
                          + 2 * (pal[i][2] - c[2]) ** 2)
        return memo[c]
    return [best(c) for c in im.getdata()], pal


def write_pal(path, pal):
    lines = ['JASC-PAL', '0100', '48', '0 0 0'] + ['%d %d %d' % c for c in pal]
    open(path, 'w', newline='').write('\r\n'.join(lines) + '\r\n')


def write_maps(px, pal, suffix):
    town = os.path.join(ROOT, 'graphics/pokenav/region_map/map_unova' + suffix)
    open(town + '.bin', 'wb').write(bytes(113 + v for v in px))
    write_pal(town + '.pal', pal)
    # the Pokédex's: an ordinary background of tiles
    tiles = [bytes(113 + px[(ty * 8 + k // 8) * 240 + tx * 8 + k % 8] for k in range(64))
             for ty in range(20) for tx in range(30)]
    blank = bytes([113 + pal.index(BAR)] * 64)
    num = {blank: 0}
    for t in tiles:
        num.setdefault(t, len(num))
    sheet = Image.new('P', (128, (len(num) + 15) // 16 * 8))
    full = [(0, 0, 0)] * 113 + pal
    sheet.putpalette([c for p in full + [(0, 0, 0)] * (256 - len(full)) for c in p])
    for t, i in num.items():
        tile = Image.new('P', (8, 8))
        tile.putdata(t)
        sheet.paste(tile, (i % 16 * 8, i // 16 * 8))
    dex = os.path.join(ROOT, 'graphics/pokedex/region_map_unova' + suffix)
    sheet.save(dex + '.png')
    write_pal(dex + '.pal', pal)
    m = [0] * 1024
    for n, t in enumerate(tiles):
        m[n // 30 * 32 + n % 30] = num[t]
    open(dex + '.bin', 'wb').write(struct.pack('<1024H', *m))
    return len(num)


def layout(places, roads, secs):
    grid = [[None] * W for _ in range(H)]
    # towns win a shared cell, then the small circles, the other places and the roads' middles
    for kind in (ROUTE, None, SMALL, CITY):
        for zone, x, y, k in places:
            if k == kind or kind is None and k not in (ROUTE, SMALL, CITY):
                cx, cy = cell(x, y)
                grid[cy][cx] = secs[zone]
    # a road's other cells: the nearest road's, from the middles the games give
    routes = [p for p in places if p[3] == ROUTE]
    for cy in range(H):
        for cx in range(W):
            if grid[cy][cx] is None:
                x0, y0 = ((cx + 1) * 8) / SCALE_X, ((cy + 2) * 8 - OFF_Y) / SCALE_Y
                n = sum(1 for x in range(int(x0), int(x0 + 8 / SCALE_X)) for y in range(int(y0), int(y0 + 8 / SCALE_Y))
                        if roads.get((x, y)))
                if n >= 12:
                    mx, my = x0 + 4, y0 + 4
                    p = min(routes, key=lambda p: (p[1] - mx) ** 2 + (p[2] - my) ** 2)
                    if (p[1] - mx) ** 2 + (p[2] - my) ** 2 < 26 ** 2:
                        grid[cy][cx] = secs[p[0]]
    return grid


def main():
    import_bw.BLACK_MAPSECS.update(s['id'] for s in json.load(open(os.path.join(
        ROOT, 'src/data/region_map/region_map_sections.json')))['map_sections'] if s['id'].startswith('MAPSEC_UNOVA_'))
    out = ["// Pokémon World: the places on Unova's two Town Maps, where Black's and Black 2's own have them.",
           '// Made by tools/pokemon_world/unova_town_map.py; do not edit.']
    for path, name, suffix in ((sys.argv[1], 'Unova', ''), (sys.argv[2], 'Unova2', '2')):
        rom = import_bw.Rom(path)
        import_bw.apply_game_names()
        game = import_bw.bw_game.GAME
        names = [import_bw.text_plain(s) for s in
                 import_bw.decode_text(rom.narc('a/0/0/2')[import_bw.PLACE_NAMES])]
        raw = ndspy.narc.NARC(rom.rom.getFileByName(FILES[game][0])).files
        scr = [unpack(bytes(f)) for f in raw]
        table = unpack(bytes(ndspy.narc.NARC(rom.rom.getFileByName(FILES[game][1])).files[0]))
        places, zones = [], {}
        for i in range(0, len(table), 54):
            v = struct.unpack_from('<14h', table, i)
            if v[0] == 424 or v[11] == 4 and v[0] in (264, 552, 241):   # (424: White's White Forest)
                # seen only on certain days or at a point of the story
                continue
            places.append((v[0], v[2], v[3], v[11]))
            zones[v[0]] = import_bw.Zone(rom, v[0])
        secs = {z: import_bw.mapsec_for(o, names, zones)[0] for z, o in zones.items()}
        pal = colours(scr[PAL])
        photo = screen(scr[PHOTO_SCR], scr[PHOTO], pal)
        roads = screen(scr[ROADS_SCR], scr[ROADS], pal)
        px, colors = quantize(picture(photo, roads, places), roads)
        n = write_maps(px, colors, suffix)
        grid = layout(places, roads, secs)
        print(name, len(places), 'places,', n, 'dex tiles; not on the grid:',
              sorted(set(secs.values()) - {c for r in grid for c in r}))
        out.append('static const mapsec_u8_t sRegionMapSections_%s[MAP_HEIGHT][MAP_WIDTH] =\n{' % name)
        out += ['    {' + ', '.join(c or 'MAPSEC_NONE' for c in row) + '},' for row in grid] + ['};']
    open(os.path.join(ROOT, 'src/data/region_map/region_map_layout_unova.h'), 'w',
         encoding='utf-8').write('\n'.join(out) + '\n')


if __name__ == '__main__':
    main()
