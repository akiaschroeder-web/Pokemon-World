#!/usr/bin/env python3
"""Pokémon World: Sinnoh's Battle Frontier, from Pokémon Platinum.

    python3 tools/pokemon_world/platinum_frontier.py "<Pokemon Platinum (USA).nds>"

Takes only the Battle Frontier from the ROM (which is read in place and never copied):
  - the outside, the gate, the five lobbies and the Battle Tower's elevator, corridors and battle rooms, which are
    3D maps in Platinum: the same files import_bw.py makes for Unova (graphics/sinnoh_frontier/), drawn by
    platform/web/unova3d.js with Platinum's own field cameras;
  - the Factory's, Hall's, Castle's and Arcade's corridors and battle rooms, which are flat pictures in Platinum
    (frontier_bg.narc, put together by the table in overlay 104): shown as they are ("flat" zones);
  - the Frontier Brains' battle pictures, Darach's and Caitlin's apart (graphics/trainers/front_pics/sinnoh/).
Writes the maps' layouts (collision and doors from the ROM) and src/data/pt_frontier_zones.h. The maps themselves -
people, signs and scripts - are written by platinum_frontier_maps.py.
"""

import collections
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bw'))
import export3d
import ground
import nitro
from PIL import Image

OUT = 'graphics/sinnoh_frontier'
PICS = 'graphics/trainers/front_pics/sinnoh'
CHUNK = 512

# our map -> Platinum's map header
ZONES = {'SinnohFrontier_Outside': 559, 'FightArea_FrontierGate': 560, 'SinnohFrontier_FactoryLobby': 562,
         'SinnohFrontier_HallLobby': 563, 'SinnohFrontier_CastleLobby': 564, 'SinnohFrontier_ArcadeLobby': 565,
         'SinnohFrontier_TowerLobby': 326, 'SinnohFrontier_TowerElevator': 327, 'SinnohFrontier_TowerCorridor': 328,
         'SinnohFrontier_TowerMultiCorridor': 329, 'SinnohFrontier_TowerRoom': 330,
         'SinnohFrontier_TowerMultiRoom': 331}
HEADERS = 0xE601C          # arm9: the map headers, 24 bytes each
CAMERAS = (5, 0x27D64)     # overlay 5: the field cameras, 24 bytes each

# The flat rooms: frontier_bg.narc's (screen, tiles, palette) layers, back one first; the picture moved right by
# `dx` pixels so its walkways lie on our 16-pixel tiles; and the floor, row by row: 'x' where you can walk,
# 'n' / 's' / 'e' the edges you leave by.
FLAT = {
    'SinnohFrontier_FactoryCorridor': (1001, [(3, 0, 129), (2, 0, 129)], 0, [
        '', '', '', '.......nn', '.....xxxxxx', '.....xxxxxx', '.....xxxxxx', '.....xxxxxx', '.....xxxxxx', '.....xxxxxx',
        '.....xxxxxx', '.....xxxxxx', '......xxxx', '......xxxx', '......xxxx', '......xxxx', '......ssss']),
    'SinnohFrontier_FactoryRoom': (1002, [(1, 0, 129)], 0, [
        '', '', '', '.......nn', '....xxxxxxxx', '..xxxxxxxxxxxx', '..xxxxxxxxxxxx', '..xxxxxxxxxxxx', '..xxxxxxxxxxxx',
        '..xxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.......ss']),
    'SinnohFrontier_HallCorridor': (1003, [(17, 16, 132)], 0, [
        '', '.......nn', '.......xx', '.......xx', '.......xx', '.......xx', '.......xx', '.......xx', '......xxxx',
        '......xxxx', '.....xxxxxx', '.......ss']),
    'SinnohFrontier_HallRoom': (1004, [(22, 19, 133), (20, 14, 131)], 8, [
        '', '', '', '', '', '', '', '........n', '........x', '........x', '........x', '........x', '........x',
        '........x', '........x', '........x', '........x', '......xxxxx', '....xxxxxxxxx', '....xxxxxxxxx',
        '....xxxxxxxxx', '.....xxxxxxx', '', '', '']),
    'SinnohFrontier_CastleCorridor': (1005, [(26, 25, 135)], 8, [
        '', '', '', '..............n', '.............xxx', '.......xxxxxxxxxxxe', '.......xxxxxxxxxxxe', '.......xxxxxxxxxxx',
        '............xxxxxx', '............xxxxxx', '............xxxxx', '']),
    'SinnohFrontier_CastleRoom': (1006, [(30, 29, 140)], 8, [
        '', '', '', '', '', '', '........n', '......xxxxx', '...xxxxxxxxxxx', '...xxxxxxxxxxx', '.....xxxxxxx',
        '..xxxxxxxxxxxxx', '..xxxxxxxxxxxxx', '.....xxxxxxx', '.......sss']),
    'SinnohFrontier_ArcadeCorridor': (1007, [(55, 56, 143)], 0, [
        '', '', '', '', '....n', '....x', '....x', '...xxxxxxxxxx', '...xxxxxxxxxx', '..........xxx', '..........xxx',
        '...........s']),
    'SinnohFrontier_ArcadeRoom': (1008, [(52, 54, 142)], 0, [
        '', '', '', '', '', '', '', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx',
        '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx',
        '.xxxxxxxxxxxxxx', '.xxxxxxxxxxxxxx', '.......ss']),
}

# Platinum's tile behaviours -> ours (the invisible tileset unova3d's metatiles, import_bw.py METATILES)
BEHAVIOURS = {0x62: 'MB_EAST_ARROW_WARP', 0x63: 'MB_WEST_ARROW_WARP', 0x64: 'MB_NORTH_ARROW_WARP',
              0x65: 'MB_SOUTH_ARROW_WARP', 0x69: 'MB_NON_ANIMATED_DOOR', 0x6C: 'MB_EAST_ARROW_WARP',
              0x6D: 'MB_WEST_ARROW_WARP', 0x6E: 'MB_NORTH_ARROW_WARP', 0x5F: 'MB_WEST_ARROW_WARP',
              0x80: 'MB_COUNTER', 0x83: 'MB_PC', 0x86: 'MB_TELEVISION', 0xE4: 'MB_TRASH_CAN'}
METATILES = ['MB_NORMAL', 'MB_TALL_GRASS', 'MB_DEEP_WATER', 'MB_JUMP_EAST', 'MB_JUMP_WEST', 'MB_JUMP_NORTH',
             'MB_JUMP_SOUTH', 'MB_NON_ANIMATED_DOOR', 'MB_SOUTH_ARROW_WARP', 'MB_NORTH_ARROW_WARP',
             'MB_WEST_ARROW_WARP', 'MB_EAST_ARROW_WARP', 'MB_LONG_GRASS', 'MB_POND_WATER', 'MB_ICE',
             'MB_SAND', 'MB_COUNTER', 'MB_PC', 'MB_TELEVISION', 'MB_BOOKSHELF', 'MB_TRASH_CAN']
BLOCKED, FLOOR = 1 << 10, 3 << 12
WARPS = ('MB_EAST_ARROW_WARP', 'MB_WEST_ARROW_WARP', 'MB_NORTH_ARROW_WARP', 'MB_SOUTH_ARROW_WARP', 'MB_NON_ANIMATED_DOOR')


def column(x, ys, what):
    return {(x, y): what for y in ys}


# tiles we change: {map: {(x, y): behaviour, or 'x' to block, '.' to open}}
FIX = {
    # the facilities' doorways: Platinum walks you in under the roof with a script; here you leave at the doorway
    'SinnohFrontier_Outside': {
        **column(73, (34, 35), 'MB_EAST_ARROW_WARP'), **column(74, (34, 35), 'x'),
        **column(23, (34, 35), 'MB_WEST_ARROW_WARP'), **column(22, (34, 35), 'x'),
        **column(36, (62, 63), 'MB_WEST_ARROW_WARP'), **column(35, (62, 63), 'x'),
        **column(60, (62, 63), 'MB_EAST_ARROW_WARP'), **column(61, (62, 63), 'x')},
    'SinnohFrontier_TowerRoom': {(7, 10): 'MB_SOUTH_ARROW_WARP'},
}
# Platinum's signs outside (its object 96) stand by the facilities' doors: (x, y)
SIGNS = [(25, 32), (47, 19), (35, 57), (62, 57), (72, 32)]
SIGN_MODEL = 434
# trainer class -> picture; Caitlin stands beside Darach in his
BRAINS = {97: 'tower_tycoon_palmer', 99: 'hall_matron_argenta', 100: 'factory_head_thorton', 101: 'arcade_star_dahlia',
          102: 'castle_valet_darach'}


class Rom:
    def __init__(self, path):
        self.f = open(path, 'rb')
        self.h = h = self.f.read(0x200)
        if h[0xC:0x10] != b'CPUE':
            sys.exit('not Pokémon Platinum (USA): ' + h[0xC:0x10].decode('latin1'))
        fo, fs, ao, az = struct.unpack('<4I', h[0x40:0x50])
        self.fnt, self.fat = self.at(fo, fs), self.at(ao, az)
        self.files = {}
        self.walk(0xF000, '')
        a, _, _, n = struct.unpack('<4I', h[0x20:0x30])
        self.arm9 = self.at(a, n)

    def at(self, o, n):
        self.f.seek(o)
        return self.f.read(n)

    def walk(self, d, path):
        o, fid, _ = struct.unpack_from('<IHH', self.fnt, (d & 0xFFF) * 8)
        while self.fnt[o]:
            n = self.fnt[o]
            name = self.fnt[o + 1:o + 1 + (n & 127)].decode('latin1')
            o += 1 + (n & 127)
            if n & 128:
                self.walk(struct.unpack_from('<H', self.fnt, o)[0], path + name + '/')
                o += 2
            else:
                self.files[path + name] = fid
                fid += 1

    def file(self, fid):
        a, b = struct.unpack_from('<II', self.fat, fid * 8)
        return self.at(a, b - a)

    def narc(self, path):
        d = self.file(self.files[path])
        n = struct.unpack_from('<I', d, 24)[0]
        b = 16 + struct.unpack_from('<I', d, 20)[0]
        b += struct.unpack_from('<I', d, b + 4)[0] + 8
        return [d[b + x:b + y] for x, y in (struct.unpack_from('<II', d, 28 + 8 * i) for i in range(n))]

    def overlay(self, i):
        o, _ = struct.unpack('<II', self.h[0x50:0x58])
        return self.file(struct.unpack_from('<I', self.at(o + 32 * i, 32), 24)[0])


# --- Platinum's 2D graphics ---

def unlz(d):
    if d[0] != 0x10:
        return d
    n, o, r = d[1] | d[2] << 8 | d[3] << 16, 4, bytearray()
    while len(r) < n:
        f = d[o]
        o += 1
        for b in range(8):
            if len(r) >= n:
                break
            if f & (0x80 >> b):
                a, c = d[o], d[o + 1]
                o += 2
                s = ((a & 15) << 8 | c) + 1
                for _ in range((a >> 4) + 3):
                    r.append(r[-s])
            else:
                r.append(d[o])
                o += 1
    return bytes(r)


def section(d, magic):
    o = struct.unpack_from('<H', d, 12)[0]
    while d[o:o + 4] != magic:
        o += struct.unpack_from('<I', d, o + 4)[0]
    return d[o:o + struct.unpack_from('<I', d, o + 4)[0]]


def palette(d):
    b = section(d, b'TTLP')[24:]
    v = struct.unpack('<%dH' % (len(b) // 2), b[:len(b) // 2 * 2])
    return [tuple((c >> s & 31) * 255 // 31 for s in (0, 5, 10)) for c in v]


def characters(d):
    s = section(d, b'RAHC')
    return 4 if struct.unpack_from('<I', s, 12)[0] == 3 else 8, s[32:32 + struct.unpack_from('<I', s, 24)[0]]


def layer(bg, screen, tiles, pal):
    s = section(bg[screen], b'NRCS')
    w, h = struct.unpack_from('<HH', s, 8)
    n = struct.unpack_from('<I', s, 16)[0]
    w //= 8
    bpp, g = characters(bg[tiles])
    colours = palette(bg[pal])
    im = Image.new('RGBA', (w * 8, h))
    px = im.load()
    for i, e in enumerate(struct.unpack_from('<%dH' % (n // 2), s, 20)):
        t, row = (e & 1023) * 8 * bpp, (e >> 12) * (16 if bpp == 4 else 256)
        for y in range(8):
            for x in range(8):
                sx, sy = 7 - x if e & 0x400 else x, 7 - y if e & 0x800 else y
                k = t + (sy * 8 + sx if bpp == 8 else sy * 4 + sx // 2)
                v = g[k] if k < len(g) else 0
                if bpp == 4:
                    v = v >> 4 if sx & 1 else v & 15
                if v:
                    px[i % w * 8 + x, i // w * 8 + y] = colours[(row + v) % len(colours)] + (255,)
    return im


# --- the 3D maps ---

class Maps:
    def __init__(self, rom):
        self.rom = rom
        self.matrices = rom.narc('fielddata/mapmatrix/map_matrix.narc')
        self.land = rom.narc('fielddata/land_data/land_data.narc')
        self.areas = rom.narc('fielddata/areadata/area_data.narc')
        self.map_tex = rom.narc('fielddata/areadata/area_map_tex/map_tex_set.narc')
        self.models = rom.narc('fielddata/build_model/build_model.narc')
        self.model_tex = rom.narc('fielddata/areadata/area_build_model/areabm_texset.narc')
        self.objects = rom.narc('data/mmodel/mmodel.narc')

    def header(self, zone):
        r = self.rom.arm9[HEADERS + 24 * zone:][:24]
        return {'area': r[0], 'matrix': struct.unpack_from('<H', r, 2)[0], 'camera': r[21]}

    def cells(self, matrix):
        d = self.matrices[matrix]
        w, h, headers, heights, n = d[:5]
        o = 5 + n + (w * h * 2 if headers else 0) + (w * h if heights else 0)
        return w, h, struct.unpack_from('<%dH' % (w * h), d, o)

    def sections(self, land):
        d = self.land[land]
        out, o = [], 16
        for n in struct.unpack_from('<4I', d):
            out.append(d[o:o + n])
            o += n
        return out

    def tiles(self, land):
        return struct.unpack('<1024H', self.sections(land)[0][:2048])

    def heights(self, land):
        """The ground's height at each tile's centre: the map's BDHC plates; a tile without one takes its nearest
        neighbour's. And {tile: (low, high)} where a platform or stairs pass over the ground."""
        b = self.sections(land)[3]
        points, normals, constants, plates = struct.unpack_from('<4H', b, 4)
        o = 16
        pts = [struct.unpack_from('<2i', b, o + 8 * k) for k in range(points)]
        o += 8 * points
        nor = [struct.unpack_from('<3i', b, o + 12 * k) for k in range(normals)]
        o += 12 * normals
        con = struct.unpack_from('<%di' % constants, b, o)
        o += 4 * constants
        plates_at = {}
        for p1, p2, n, c in (struct.unpack_from('<4H', b, o + 8 * k) for k in range(plates)):
            (x1, z1), (x2, z2), (nx, ny, nz) = pts[p1], pts[p2], nor[n]
            if not ny:
                continue
            for t in range(1024):
                x, z = t % 32 * 16 - 248, t // 32 * 16 - 248
                if min(x1, x2) <= x * 4096 <= max(x1, x2) and min(z1, z2) <= z * 4096 <= max(z1, z2):
                    y = -(nx * x + nz * z + con[c]) / ny
                    plates_at.setdefault(t, []).append(y)
        found = {t: max(v) for t, v in plates_at.items()}
        levels = {t: (round(min(v), 1), round(max(v), 1)) for t, v in plates_at.items() if max(v) - min(v) > 6}
        todo = collections.deque(found)
        while todo:
            t = todo.popleft()
            for q in ((t - 1) if t % 32 else -1, (t + 1) if t % 32 < 31 else -1, t - 32, t + 32):
                if 0 <= q < 1024 and q not in found:
                    found[q] = found[t]
                    todo.append(q)
        return [round(found.get(t, 0.0), 1) for t in range(1024)], levels

    def chunk(self, name, land, area, signs):
        bset, mset = struct.unpack_from('<2H', self.areas[area])
        _, buildings, model, _ = self.sections(land)
        writer, tex = export3d.MeshWriter(), export3d.TextureSet(self.map_tex[mset])
        bld = export3d.TextureSet(self.model_tex[bset])
        sets = [('map%d' % mset, tex), ('bld%d' % bset, bld)]
        centre = nitro.trans(CHUNK / 2, 0.0, CHUNK / 2)
        hs, levels = self.heights(land)

        def add(bmd, world, shared, own):
            kind, ts = shared
            if b'TEX0' in nitro.blocks(bmd):      # the model brings its own textures
                kind, ts = own, export3d.TextureSet(bmd)
                sets.append((kind, ts))
            for md in nitro.load_bmd(bmd):
                writer.add(nitro.run_sbc(md, nitro.Mesh(), world), md.materials, ts, kind)
        add(model, centre, sets[0], 'land%d' % land)
        for i in range(len(buildings) // 48):
            e = struct.unpack_from('<I9i', buildings, 48 * i)
            if e[0] < len(self.models):
                add(self.models[e[0]], nitro.mul(centre, nitro.trans(*(v / 4096 for v in e[1:4]))), sets[1], 'b%d' % e[0])
        for x, y in signs:
            add(self.objects[SIGN_MODEL], nitro.trans(x * 16 + 8, hs[y * 32 + x], y * 16 + 8), sets[1], 'o%d' % SIGN_MODEL)
        # every texture goes to tex/frontier/, its set's name in front
        for t in writer.textures:
            t['name'], t['kind'] = '%s_%s' % (t['kind'], t['name']), 'bld'
        for kind, ts in sets:
            for n, data, _, _ in ts.images:
                with open('%s/tex/frontier/%s_%s.png' % (OUT, kind, n), 'wb') as f:
                    f.write(data)
        write_chunk(name, writer, hs, levels)
        return hs, levels


def write_chunk(name, writer, heights, levels=None):
    with open('%s/chunks/%s.bin' % (OUT, name), 'wb') as f:
        f.write(writer.data())
    with open('%s/chunks/%s.json' % (OUT, name), 'w') as f:
        info = {'mapTextures': ['frontier'], 'buildingTextures': 'frontier', 'textures': writer.textures,
                'heights': heights, 'magic': 'PT', 'props': []}
        if levels:
            info['levels'] = {t: v for t, v in sorted(levels.items())}
        json.dump(info, f, separators=(',', ':'))


def flat_chunk(name, im):
    """A room that is a picture: one 512 x 512 square on the ground."""
    page = Image.new('RGBA', (CHUNK, CHUNK), (0, 0, 0, 255))
    page.alpha_composite(im.crop((0, 0, min(im.width, CHUNK), min(im.height, CHUNK))))
    page = page.convert('RGB')
    if name == 'f1005':   # the Castle's corridor has a stray shadow tile on its floor, out of Platinum's view
        page.paste(page.crop((213, 163, 230, 192)), (196, 163))
    page.save('%s/tex/frontier/%s.png' % (OUT, name), optimize=True)
    w = export3d.MeshWriter()
    w.textures = [{'kind': 'bld', 'name': name}]
    white = (255, 255, 255, 255)
    s = CHUNK * export3d.POS_SCALE
    w.verts = [(0, 0, 0, 0.0, 0.0, white), (s, 0, 0, 1.0, 0.0, white), (0, 0, s, 0.0, 1.0, white), (s, 0, s, 1.0, 1.0, white)]
    w.groups = [[0, 0, 0, 31, 0, 0, [0, 2, 1, 1, 2, 3]]]
    write_chunk(name, w, [0.0] * 1024)


def block(behaviour, blocked):
    return METATILES.index(behaviour) | (BLOCKED if blocked else 0) | FLOOR


def const(name):
    return re.sub(r'(?<=[a-z0-9])([A-Z])', r'_\1', name).upper()


def write_layout(layouts, name, rows, elevation={}):
    """rows of (behaviour, blocked) -> the map's grid; what can't be reached from a way in is blocked."""
    h, w = len(rows), len(rows[0])
    seen = {(x, y) for y in range(h) for x in range(w) if rows[y][x][0] in WARPS and not rows[y][x][1]}
    todo = list(seen)
    while todo:
        x, y = todo.pop()
        for q in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= q[0] < w and 0 <= q[1] < h and q not in seen and not rows[q[1]][q[0]][1]:
                seen.add(q)
                todo.append(q)
    d = 'data/layouts/' + name
    os.makedirs(d, exist_ok=True)
    with open(d + '/map.bin', 'wb') as f:
        for y in range(h):
            for x in range(w):
                shut = rows[y][x][1] or (x, y) not in seen
                v = block(rows[y][x][0], shut)
                if not shut and (x, y) in elevation:
                    v = v & 0x0FFF | elevation[x, y] << 12
                f.write(struct.pack('<H', v))
    with open(d + '/border.bin', 'wb') as f:
        f.write(struct.pack('<4H', *[block('MB_NORMAL', True)] * 4))
    entry = {'id': 'LAYOUT_' + const(name), 'name': name + '_Layout', 'width': w, 'height': h,
             'primary_tileset': 'gTileset_Unova3D', 'secondary_tileset': 'gTileset_Unova3D_2',
             'border_filepath': d + '/border.bin', 'blockdata_filepath': d + '/map.bin'}
    for i, e in enumerate(layouts['layouts']):
        if e.get('id') == entry['id']:
            layouts['layouts'][i] = entry
            return
    layouts['layouts'].append(entry)


# --- the Brains' pictures ---

def unscramble(d):
    v = list(struct.unpack('<%dH' % (len(d) // 2), d))
    k = v[0]
    for i in range(len(v)):
        v[i] ^= k & 0xFFFF
        k = (k * 0x41C64E6D + 0x6073) & 0xFFFFFFFF
    return struct.pack('<%dH' % len(v), *v)


def figures(px, w):
    """The picture's separate figures (touching pixels), left to right."""
    left, out = {(i % w, i // w) for i, v in enumerate(px) if v}, []
    while left:
        todo = [left.pop()]
        fig = set(todo)
        while todo:
            x, y = todo.pop()
            for q in ((x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)):
                if q in left:
                    left.remove(q)
                    fig.add(q)
                    todo.append(q)
        out.append(fig)
    return sorted((f for f in out if len(f) > 200), key=lambda f: min(x for x, _ in f))


def brains(rom):
    """The Brains as they are in Platinum (80 pixels tall), on the 96 x 96 page the big battle pictures use."""
    t = rom.narc('poketool/trgra/trfgra.narc')
    for c, name in BRAINS.items():
        _, g = characters(t[5 * c + 4])
        colours = palette(t[5 * c + 1])[:16]
        px = [v for b in unscramble(g) for v in (b & 15, b >> 4)]
        px = [px[y * 160 + x] for y in range(80) for x in range(80)]      # its first frame
        figs = figures(px, 80)
        names = [name, 'lady_caitlin'] if c == 102 else [name]
        if len(figs) != len(names):
            sys.exit('%s: %d figures' % (name, len(figs)))
        for fig, n in zip(figs, names):
            xs, bottom = [x for x, _ in fig], max(y for _, y in fig)
            dx, dy = 48 - (min(xs) + max(xs) + 1) // 2, 87 - bottom
            used = sorted({px[y * 80 + x] for x, y in fig})       # only its own colours
            im = Image.new('P', (96, 96), 0)
            pal = [colours[0]] + [colours[u] for u in used] + [(0, 0, 0)] * (15 - len(used))
            im.putpalette([v for colour in pal for v in colour])
            for x, y in fig:
                im.putpixel((x + dx, y + dy), used.index(px[y * 80 + x]) + 1)
            im.save('%s/%s.png' % (PICS, n), bits=4)


def main():
    rom = Rom(sys.argv[1])
    for d in ('chunks', 'matrices', 'tex/frontier'):
        os.makedirs('%s/%s' % (OUT, d), exist_ok=True)
    layouts = json.load(open('data/layouts/layouts.json'))
    maps = Maps(rom)
    zones, table = {}, []
    cams = rom.overlay(CAMERAS[0])
    for name, zone in ZONES.items():
        q = maps.header(zone)
        w, h, cells = maps.cells(q['matrix'])
        names = []
        rows = [[('MB_NORMAL', True)] * (w * 32) for _ in range(h * 32)]
        heights = {}
        for i, land in enumerate(cells):
            if land == 0xFFFF:
                names.append(None)
                continue
            names.append('c%da%d' % (land, q['area']))
            cx, cy = i % w * 32, i // w * 32
            signs = [(x - cx, y - cy) for x, y in SIGNS if zone == 559 and 0 <= x - cx < 32 and 0 <= y - cy < 32]
            hs, levels = maps.chunk(names[-1], land, q['area'], signs)
            heights.update({(cx + t % 32, cy + t // 32): (v, levels.get(t), False) for t, v in enumerate(hs)})
            for t, v in enumerate(maps.tiles(land)):
                b = BEHAVIOURS.get(v & 0xFF, 'MB_NORMAL')
                rows[cy + t // 32][cx + t % 32] = (b, bool(v & 0x8000) and b not in WARPS)
            for x, y in signs:
                rows[cy + y][cx + x] = ('MB_NORMAL', True)
        for (x, y), b in FIX.get(name, {}).items():
            rows[y][x] = ('MB_NORMAL', b == 'x') if b in ('x', '.') else (b, False)
        used_w = max(x for r in rows for x, v in enumerate(r) if v[1]) + 1
        used_h = max(y for y, r in enumerate(rows) if any(v[1] for v in r)) + 1
        walk = {(x, y): c for (x, y), c in heights.items() if x < used_w and y < used_h and not rows[y][x][1]}
        two = any(c[1] for c in walk.values())      # under and over stairs and platforms (bw/ground.py)
        write_layout(layouts, name, [r[:used_w] for r in rows[:used_h]], ground.elevations(walk) if two else {})
        with open('%s/matrices/m%d.json' % (OUT, zone), 'w') as f:
            json.dump({'width': w, 'height': h, 'cells': names}, f, separators=(',', ':'))
        dist, pitch, _, _, _, _, fov, near, far = struct.unpack_from('<I4HHHII', cams, CAMERAS[1] + 24 * q['camera'])
        pitch = -pitch & 0xFFFF
        zones[zone] = {'matrix': zone, 'name': name, 'camera': {
            'distance': dist / 4096, 'pitch': pitch * 360 / 65536, 'yaw': 0, 'fov': fov * 2 * 360 / 65536,
            'near': near / 4096, 'far': far / 4096, 'target': [0, 0, 0]}}
        table.append((name, zone, dist, pitch, fov))
    bg = [unlz(d) for d in rom.narc('resource/eng/frontier_graphic/frontier_bg.narc')]
    for name, (zone, layers, dx, floor) in FLAT.items():
        im = None
        for parts in layers:
            p = layer(bg, *parts)
            im = im or Image.new('RGBA', (p.width + dx, p.height), (0, 0, 0, 255))
            im.alpha_composite(p, (dx, 0))
        flat_chunk('f%d' % zone, im)
        w = max(16, max(len(r) for r in floor) + 1)
        kinds = {'.': ('MB_NORMAL', True), 'x': ('MB_NORMAL', False), 'n': ('MB_NORTH_ARROW_WARP', False),
                 's': ('MB_SOUTH_ARROW_WARP', False), 'e': ('MB_EAST_ARROW_WARP', False)}
        write_layout(layouts, name, [[kinds[c] for c in r.ljust(w, '.')] for r in floor])
        with open('%s/matrices/m%d.json' % (OUT, zone), 'w') as f:
            json.dump({'width': 1, 'height': 1, 'cells': ['f%d' % zone]}, f, separators=(',', ':'))
        zones[zone] = {'matrix': zone, 'name': name, 'flat': 192, 'camera': {
            'distance': 600, 'pitch': 59, 'yaw': 0, 'fov': 16, 'near': 100, 'far': 900, 'target': [0, 0, 0]}}
        table.append((name, zone, 600 << 12, 0x29FE, 0x5C1))
    with open(OUT + '/zones.json', 'w') as f:
        json.dump(zones, f, separators=(',', ':'))
    with open('src/data/pt_frontier_zones.h', 'w') as f:
        f.write("// Generated by tools/pokemon_world/platinum_frontier.py: the maps of Sinnoh's Battle Frontier that the page\n"
                "// draws (graphics/sinnoh_frontier/), and Platinum's field camera for each, in the same order.\n"
                'static const __typeof__(sUnovaZones[0]) sPtFrontierZones[] =\n{\n')
        for name, zone, *_ in table:
            f.write('    { MAP_%s, %d, %d, 0, 0 },\n' % (const(name), zone, zone))
        f.write('};\n\nstatic const struct BwZoneCamera sPtFrontierCameras[] =\n{\n')
        for _, _, dist, pitch, fov in table:
            f.write('    { 0x%X, { 0, 0, 0 }, 0x%04X, 0, 0x%04X, 1 },\n' % (dist, pitch, fov))
        f.write('};\n')
    with open('data/layouts/layouts.json', 'w') as f:
        json.dump(layouts, f, indent=2, ensure_ascii=False)
        f.write('\n')
    brains(rom)


if __name__ == '__main__':
    main()
