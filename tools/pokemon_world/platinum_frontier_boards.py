#!/usr/bin/env python3
"""Pokémon World: the Battle Arcade's Game Board and the Battle Hall's board of types, from Pokémon Platinum.

    python3 tools/pokemon_world/platinum_frontier_boards.py "<Platinum ROM>"

Reads resource/eng/frontier_graphic/frontier_obj.narc (18 tiles, 20 cells, 40 colours: the Arcade's panels, each plain
and lit) and frontier_bg.narc (23 tiles, 24 map, 134 colours: the Hall's board). Writes graphics/pw_snf/:
arcade_panels.png (64 panels of 32x32, plain and lit in turn) and hall_board.png (240x160; Platinum's 256x192 with each
cell four pixels less wide and high, and a cell more: Fairy). The game's picture tiles for the Hall: hall_tiles.png + .bin
"""
import os
import struct
import sys

from PIL import Image

import platinum_frontier as pf

OUT = 'graphics/pw_snf'
SIZES = {0: [(8, 8), (16, 16), (32, 32), (64, 64)], 1: [(16, 8), (32, 8), (32, 16), (64, 32)],
         2: [(8, 16), (8, 32), (16, 32), (32, 64)]}


def cells(d):
    s = pf.section(d, b'KBEC')
    n, attr, off, _ = struct.unpack_from('<HHII', s, 8)
    size = 16 if attr & 1 else 8
    base, tab = 8 + off, 8 + off + n * size
    out = []
    for i in range(n):
        c, _, o = struct.unpack_from('<HHI', s, base + i * size)
        out.append([struct.unpack_from('<3H', s, tab + o + 6 * k) for k in range(c)])
    return out


def draw(oams, g, pal):
    im = Image.new('RGB', (32, 32), pal[0])
    px = im.load()
    for a, b, c in oams:
        y = (a & 255) - (256 if a & 128 else 0) + 16
        x = (b & 511) - (512 if b & 256 else 0) + 16
        w, h = SIZES[a >> 14][b >> 14]
        t, p = c & 1023, c >> 12
        for yy in range(h):
            for xx in range(w):
                k = (t + (yy // 8) * (w // 8) + xx // 8) * 32 + (yy % 8) * 4 + (xx % 8) // 2
                v = (g[k] >> (4 * (xx & 1))) & 15
                if v and 0 <= x + xx < 32 and 0 <= y + yy < 32:
                    px[x + xx, y + yy] = pal[p * 16 + v]
    return im


def save(im, path, limit):
    """an indexed picture whose colour 0 isn't used"""
    cols = sorted(set(im.getdata()))
    assert len(cols) < limit, (path, len(cols))
    out = Image.new('P', im.size)
    out.putdata([cols.index(c) + 1 for c in im.getdata()])
    flat = [0, 0, 0] + [v for c in cols for v in c]
    out.putpalette(flat + [0] * (768 - len(flat)))
    out.save(path)
    print(path, im.size, len(cols), 'colours')
    return out


def arcade(rom):
    obj = [pf.unlz(d) for d in rom]
    g, pal = pf.characters(obj[18])[1], pf.palette(obj[40])
    c = cells(obj[20])
    sheet = Image.new('RGB', (32, 64 * 32))
    for i in range(64):
        sheet.paste(draw(c[i], g, pal), (0, i * 32))
    save(sheet, OUT + '/arcade_panels.png', 200)


CW, CH = 60, 32


def shrink(cell):
    """64x36 -> 60x32: four columns of the header's plain part and four rows of the white part go"""
    out = Image.new('RGB', (60, 36))
    out.paste(cell.crop((0, 0, 26, 36)), (0, 0))
    out.paste(cell.crop((30, 0, 64, 36)), (26, 0))
    small = Image.new('RGB', (60, 32))
    small.paste(out.crop((0, 0, 60, 22)), (0, 0))
    small.paste(out.crop((0, 26, 60, 36)), (0, 22))
    return small


def hall(rom):
    bg = [pf.unlz(d) for d in rom]
    im = pf.layer(bg, 24, 23, 134).convert('RGB')
    board = Image.new('RGB', (240, 160))
    at = lambda c, r: shrink(im.crop((c * 64, r * 36, c * 64 + 64, r * 36 + 36)))
    for r in range(4):
        for c in range(4):
            board.paste(at(c, r), (c * CW, r * CH))
    steel = at(0, 4)
    board.paste(steel, (0, 4 * CH))
    # Fairy: the same cell with a pink tab
    fairy = steel.copy()
    px, tab = fairy.load(), steel.getpixel((5, 20))
    for y in range(CH):
        for x in range(12):
            if px[x, y] == tab:
                px[x, y] = (247, 165, 206)
    board.paste(fairy, (CW, 4 * CH))
    # "???": the wide cell's two ends
    wide = im.crop((64, 144, 192, 180))
    mid = Image.new('RGB', (64, 36))
    mid.paste(wide.crop((0, 0, 32, 36)), (0, 0))
    mid.paste(wide.crop((96, 0, 128, 36)), (32, 0))
    board.paste(shrink(mid), (2 * CW, 4 * CH))
    # leaving: a cell without a rank
    quit = at(3, 4)
    head = quit.getpixel((1, 5)), quit.getpixel((25, 5))
    px = quit.load()
    for y in range(4, 13):
        for x in range(2, 24):
            px[x, y] = head[1]
    board.paste(quit, (3 * CW, 4 * CH))
    out = save(board, OUT + '/hall_board.png', 190)
    tiles, where = [], []
    for y in range(0, 160, 8):
        for x in range(0, 240, 8):
            t = out.crop((x, y, x + 8, y + 8)).tobytes()
            if t not in tiles:
                tiles.append(t)
            where.append(tiles.index(t))
    sheet = Image.new('P', (8, 8 * len(tiles)))
    sheet.putdata(list(b''.join(tiles)))
    sheet.putpalette(out.getpalette())
    sheet.save(OUT + '/hall_tiles.png')
    open(OUT + '/hall_map.bin', 'wb').write(struct.pack('<600H', *where))
    print(len(tiles), 'tiles')


def main():
    rom = pf.Rom(sys.argv[1])
    os.makedirs(OUT, exist_ok=True)
    arcade(rom.narc('resource/eng/frontier_graphic/frontier_obj.narc'))
    hall(rom.narc('resource/eng/frontier_graphic/frontier_bg.narc'))


if __name__ == '__main__':
    main()
