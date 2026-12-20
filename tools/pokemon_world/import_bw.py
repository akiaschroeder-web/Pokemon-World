#!/usr/bin/env python3
"""Pokémon World: converts Unova (Pokémon Black) from the owner's own ROM dump.

    PYTHONPATH=~/pylib python3 tools/pokemon_world/import_bw.py "path/to/Pokemon - Black Version.nds"

Needs ndspy (pip install --target ~/pylib ndspy). Re-runnable: it rewrites everything it makes.
The ROM itself is never copied into the repository; only the converted output is.

What it makes
  graphics/unova/chunks/<c>.bin + .json  each map chunk's 3D model (map + buildings, chunk-local, see
                                         bw/export3d.py), its texture list, tile heights and BW tile data
  graphics/unova/matrices/m<id>.json     which chunk file is in each cell of a BW map matrix
  graphics/unova/zones.json              per zone: matrix, field camera
  graphics/unova/tex/<set>/<name>.png    textures: map sets per season (map<id>), buildings (bld<pack>[i])
  data/maps/Unova_*, data/layouts/Unova_* a GBA map per rectangle of a zone's chunks (zones that aren't
                                         rectangles are split), connected like BW's seamless map; their
                                         invisible tilesets (data/tilesets/*/unova3d*) only carry behaviours
  src/data/unova_zones.h                 map -> zone, matrix and chunk position, for src/platform/web3d.c
  map sections (MAPSEC_UNOVA_*), map groups gMapGroup_Unova*, the map script includes

Formats: bw/nitro.py (NITRO models/textures); BW's map, zone and text formats are in comments here.
BW zone ids, matrices and areas are Black's (BW1), not Black 2's.
"""

import json
import math
import os
import re
import collections
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'bw'))
import ndspy.narc  # noqa: E402
import ndspy.rom   # noqa: E402
import encounters  # noqa: E402
import ground as bw_ground  # noqa: E402
import scripts     # noqa: E402
import sprites     # noqa: E402
import vmdata      # noqa: E402
import trainers    # noqa: E402
import backpics    # noqa: E402
import items as bw_items  # noqa: E402
import easychat as bw_easychat  # noqa: E402
import subway as bw_subway  # noqa: E402
import music as bw_music  # noqa: E402
import movement as bw_movement  # noqa: E402
import scenes as bw_scenes  # noqa: E402
import rails as bw_rails  # noqa: E402
import dive as bw_dive  # noqa: E402
import demos as bw_demos  # noqa: E402
import gimmicks as bw_gimmicks  # noqa: E402
import heal as bw_heal  # noqa: E402
import buildings as bw_props  # noqa: E402
import intro as bw_intro  # noqa: E402
import mapreplace as bw_mapreplace  # noqa: E402
import param_sizes as bw_param_sizes  # noqa: E402
import tables as bw_tables  # noqa: E402
import movecodes as bw_movecodes  # noqa: E402
import export3d    # noqa: E402
import game as bw_game  # noqa: E402
import nitro       # noqa: E402

OUT = 'graphics/unova'
TILE = 16.0          # world units per tile
CHUNK = 512.0        # world units per map chunk (32 x 32 tiles)
OVERWORLD = 0        # matrix 0: Unova's outdoors
FLAG_UNOVA_START = 0x2000   # include/constants/flags.h
VAR_UNOVA_START = 0x4A00    # include/constants/vars.h
UNOVA_VARS_COUNT = 0x140


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def s16(b, o): return struct.unpack_from('<h', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]
def s32(b, o): return struct.unpack_from('<i', b, o)[0]


class Rom:
    def __init__(self, path):
        self.rom = ndspy.rom.NintendoDSRom.fromFile(path)
        self.game = bw_game.setup(self.rom.idCode)     # Black or Black 2 (bw/game.py)
        self.cache = {}

    # paths are Black's; bw/game.py gives Black 2's archive with the same contents
    def narc(self, path):
        path = bw_game.path(path)
        if path not in self.cache:
            self.cache[path] = [bytes(f) for f in ndspy.narc.NARC(self.rom.getFileByName(path)).files]
        return self.cache[path]

    def file(self, path):
        return bytes(self.rom.getFileByName(bw_game.path(path)))


def container(data):
    """Sections of a GF container ("WB", "GC", "NG", "RD", "AB"): (magic, [bytes])."""
    n = u16(data, 2)
    offs = [u32(data, 4 + 4 * i) for i in range(n + 1)]
    return data[:2], [data[offs[i]:offs[i + 1]] for i in range(n)]


# --- text (a/0/0/2 system, a/0/0/3 story): each string is encrypted with a key that starts from
# its last character (which decrypts to 0xFFFF) and is rotated right by 3 bits per character, going backwards.

def decode_text(f):
    ne = u16(f, 2)
    so = u32(f, 12)
    out = []
    for e in range(ne):
        off, ln = u32(f, so + 4 + 8 * e), u16(f, so + 8 + 8 * e)
        enc = struct.unpack_from('<%dH' % ln, f, so + off)
        key = enc[-1] ^ 0xFFFF if ln else 0
        dec = [0] * ln
        for i in range(ln - 1, -1, -1):
            dec[i] = enc[i] ^ key
            key = ((key >> 3) | (key << 13)) & 0xFFFF
        out.append(dec)
    return out


def text_plain(codes):
    s, i = '', 0
    while i < len(codes):
        c = codes[i]
        if c == 0xFFFF:
            break
        if c == 0xFFFE:
            s += '\n'
        elif c == 0xF000:
            n = codes[i + 2]
            i += 2 + n
        elif c < 0xD800 or c > 0xDFFF:
            s += chr(c)
        i += 1
    return s


PLACE_NAMES = 89
# Black 2 people whose script is ours, around Black 2's own (zone, script) -> label
B2_PW_SCRIPTS = {(452, 1): 'PW_Unova2_EventScript_VirbankSailor'}   # Virbank's dock: One Island too
B2_NEW_GAME_SCRIPT_FILE = 1242   # Black 2's (the global file whose first script sets ~190 flags)
NEW_GAME_SCRIPT_FILE = 866   # a/0/5/7: global scripts; its first is the new game's setup     # a/0/0/2 file with the place names (index = zone header's locNameNo)


# Black's weather ids -> ours (the reasons are with sBwWeatherToOurs in src/bw_script.c, which also
# applies Black's weather calendar a/0/9/7 over this header weather)
BW_WEATHER = {0: 'WEATHER_NONE', 1: 'WEATHER_SNOW', 2: 'WEATHER_RAIN', 3: 'WEATHER_SANDSTORM', 4: 'WEATHER_SNOW_HEAVY',
              5: 'WEATHER_SNOW_LIGHT', 6: 'WEATHER_RAIN_THUNDERSTORM', 7: 'WEATHER_RAIN_THUNDERSTORM',
              8: 'WEATHER_BLIZZARD', 9: 'WEATHER_FOG_HORIZONTAL', 12: 'WEATHER_SANDSTORM'}
# zones where Black checks type-6 triggers when A is pressed (0x02013ffc: the zone list at 0x0209dfb8)
TALK_TRIGGER_ZONES = (245, 246, 247, 248)
# Black's sign interaction (furniture +4) -> our bg event facing: ov10 0x02162970's jump table
# (0x021629e4) accepts the player facing 0 up, 1 right, 2 left, 3 down, 4 any way, 5 left or right,
# 6 up or down (Black's directions 0 up, 1 down, 2 left, 3 right); any other value never.
SIGN_FACING = {0: 'BG_EVENT_PLAYER_FACING_NORTH', 1: 'BG_EVENT_PLAYER_FACING_EAST', 2: 'BG_EVENT_PLAYER_FACING_WEST',
               3: 'BG_EVENT_PLAYER_FACING_SOUTH', 4: 'BG_EVENT_PLAYER_FACING_ANY',
               5: 'BG_EVENT_PLAYER_FACING_EAST_OR_WEST', 6: 'BG_EVENT_PLAYER_FACING_NORTH_OR_SOUTH'}


_SPANS = {}



def write_b2_start_flags(rom):
    """src/data/b2_start_flags.h: what Black 2's new-game script sets (src/unova_time_skip.c applies it)."""
    d = rom.narc('a/0/5/7')[B2_NEW_GAME_SCRIPT_FILE]
    init = scripts.walk(d, scripts.entries(d)[0], 4000)
    flags = sorted({a[0] for op, a in init if op == 0x23 and a and a[0] < 0x4000})
    init = scripts.walk(d, scripts.entries(d)[0], 4000)
    var_list = [(a[0], a[1]) for op, a in init if op == 0x28 and 0x4000 <= a[0] < 0x8000]
    if len(flags) < 100:
        sys.exit('Black 2 new-game script: only %d flags - not the script it should be' % len(flags))
    with open('src/data/b2_start_flags.h', 'w', encoding='utf-8') as f:
        f.write("// Generated by tools/pokemon_world/import_bw.py: what Pokémon Black 2's new-game script (global\n"
                "// script file %d, script 1) sets - applied when the player takes the ship to later Unova.\n" % B2_NEW_GAME_SCRIPT_FILE)
        f.write('static const u16 sB2StartFlags[] = {%s};\n' % ', '.join(str(x) for x in flags))
        f.write('static const u16 sB2StartVars[][2] = {%s};\n' % ', '.join('{0x%X, %d}' % v for v in var_list))
    print('Black 2 new game: %d flags, %d variables' % (len(flags), len(var_list)))

def chunk_span(rom, cid):
    """How many 32-tile cells a map chunk's tile grid spans each way (1, or 2 for a 64 x 64 chunk)."""
    if cid not in _SPANS:
        d = rom.narc('a/0/0/8')[cid]
        span = 1
        if d[:2] in (b'WB', b'GC'):
            _, sec = container(d)
            span = max(1, u16(sec[1], 0) // 32)
        _SPANS[cid] = span
    return _SPANS[cid]


class Zone:
    def __init__(self, rom, zid):
        r = rom.narc('a/0/1/2')[0][zid * 0x30:(zid + 1) * 0x30]
        self.id = zid
        self.area = u16(r, 2)
        self.matrix = u16(r, 4)
        self.scripts = u16(r, 6)
        self.init_scripts = u16(r, 8)
        self.text = u16(r, 0x0A)
        self.bgm = [u16(r, 0x0C + 2 * i) for i in range(4)]
        enc = u16(r, 0x14) & 0x1FFF
        self.encounters = None if enc == 0x1FFF else enc
        self.entities = u16(r, 0x16)
        self.parent = u16(r, 0x18)
        self.place = u16(r, 0x1A) & 0x3FF
        self.weather = u16(r, 0x1C) & 0x3F
        self.camera = u16(r, 0x1C) >> 9
        fl = u16(r, 0x1E)
        self.cycling, self.running, self.escape_rope, self.fly = fl & 0x400, fl & 0x800, fl & 0x1000, fl & 0x2000
        self.seasonal = 2 <= self.area < 210
        rec = rom.file('a/0/1/3')[self.area * 10:self.area * 10 + 10]
        self.exterior = rec[6] == 1
        self.pack = None
        if bw_game.is_b2():
            # Black 2's area record names its building pack (+0) and whether it has seasons (+8 == 0);
            # checked against the buildings its chunks place (all but 4 zones' are all in that pack)
            self.seasonal = rec[8] == 0
            self.pack = u16(rec, 0)
        m = rom.narc('a/0/0/9')[self.matrix]
        has_zones, w, h = u32(m, 0), u16(m, 4), u16(m, 6)
        cells = struct.unpack_from('<%di' % (w * h), m, 8)
        zl = struct.unpack_from('<%di' % (w * h), m, 8 + 4 * w * h) if has_zones == 1 else None
        self.matrix_size = (w, h)
        self.chunks = [(i % w, i // w, cells[i]) for i in range(w * h)
                       if cells[i] >= 0 and (zl is None or zl[i] == zid)]
        # the matrix cells (32 x 32 tiles each) the chunks cover: a chunk's own tile grid can be larger
        # (Black centres its model on that grid): chunk 120, the League's outside, is 64 x 64
        self.cells = [(cx + i, cy + j, cid) for cx, cy, cid in self.chunks
                      for j in range(chunk_span(rom, cid)) for i in range(chunk_span(rom, cid))]

    def texture_set(self, rom, season):
        area = self.area + season if self.seasonal else self.area
        return u16(rom.file('a/0/1/3'), area * 10 + 2)

    def building_pack(self):
        if self.pack is not None:
            return self.pack
        area = self.area
        return area - 210 if area >= 210 else (area - 2) // 4 if area >= 2 else 0


BALL_UID = 98   # a building pack's Poké Ball (Black 0x021c09ea: model 0x62)


def rot_y(deg):
    c, s = math.cos(math.radians(deg)), math.sin(math.radians(deg))
    m = nitro.ident()
    m[0][0], m[0][2], m[2][0], m[2][2] = c, s, -s, c
    return m


# --- 3D: one file per (chunk, zone) ---

class Converter:
    def __init__(self, rom):
        self.rom = rom
        self.written_textures = set()
        self.building_cache = {}
        self.ground = {}              # chunk -> bw_ground.Ground
        self.building_info = {}       # (pack, exterior) -> {uid: header}, texture bank bytes
        self.props = bw_props.Props()

    def buildings(self, zone):
        pack = zone.building_pack()
        key = (pack, zone.exterior)
        if key not in self.building_cache:
            bld_narc, tex_narc = ('a/2/2/9', 'a/1/7/6') if zone.exterior else ('a/2/3/0', 'a/1/7/7')
            _, ab = container(self.rom.narc(bld_narc)[pack])
            half = len(ab) // 2
            models = {s16(ab[i], 0): ab[half + i] for i in range(half)}
            self.building_cache[key] = (models, export3d.TextureSet(self.rom.narc(tex_narc)[pack]),
                                        'bld%d%s' % (pack, '' if zone.exterior else 'i'))
            self.building_info[key] = ({s16(ab[i], 0): bw_props.header(ab[i]) for i in range(half)},
                                       self.rom.narc(tex_narc)[pack])
        return self.building_cache[key]

    def write_textures(self, dirname, texset, names=None):
        os.makedirs('%s/tex/%s' % (OUT, dirname), exist_ok=True)
        for name, data, _, _ in texset.images:
            if (dirname, name) in self.written_textures or (names is not None and name not in names):
                continue
            self.written_textures.add((dirname, name))
            with open('%s/tex/%s/%s.png' % (OUT, dirname, name), 'wb') as f:
                f.write(data)

    def chunk(self, cid, zone):
        """Converts map chunk cid as used by zone; returns its file name and BW tile data."""
        rom = self.rom
        name = 'c%da%d' % (cid, zone.area)
        magic, sec = container(rom.narc('a/0/0/8')[cid])
        map_set = zone.texture_set(rom, 0)
        map_tex = export3d.TextureSet(rom.narc('a/0/1/4')[map_set])
        models, bld_tex, bld_dir = self.buildings(zone)
        writer = export3d.MeshWriter()
        span = chunk_span(rom, cid)
        half = CHUNK * span / 2          # Black centres a chunk's model on its tile grid
        centre = nitro.trans(half, 0.0, half)
        map_meshes = []
        for md in nitro.load_bmd(sec[0]):
            mesh = nitro.run_sbc(md, nitro.Mesh(), centre)
            map_meshes.append(ground_mesh(mesh, md.materials))
            writer.add(mesh, md.materials, map_tex, 'map')
        tiles = None
        if magic in (b'WB', b'GC'):
            tiles = bw_ground.merged(magic, sec)
        headers, tex_btx = self.building_info[(zone.building_pack(), zone.exterior)]
        props = []
        if BALL_UID in headers and BALL_UID in models:
            # the healing / Hall of Fame machines' ball: the game places it (src/bw_cmds_a.inc BwMachineStep)
            self.props.export('%s_%d' % (bld_dir, BALL_UID), headers[BALL_UID], models[BALL_UID], tex_btx)

        def add_prop(uid, m):
            # an animated building: its own model (bw/buildings.py), placed here
            info = headers.get(uid)
            if info is None or uid not in models:
                return False
            if not info['kind']:
                return False
            key = self.props.export('%s_%d' % (bld_dir, uid), info, models[uid], tex_btx)
            if key is None:
                return False
            props.append({'key': key, 'uid': uid, 'type': info['type'], 'kind': info['kind'],
                          'm': [round(m[r][c], 4) for r in range(3) for c in range(4)]})
            return True

        bt = sec[-1]
        for i in range(u32(bt, 0) if len(bt) >= 4 else 0):
            o = 4 + 16 * i
            bx, by, bz = s32(bt, o) / 4096, s32(bt, o + 4) / 4096, s32(bt, o + 8) / 4096
            yaw = u16(bt, o + 12) * 360 / 65536
            uid = struct.unpack_from('>H', bt, o + 14)[0]
            if uid not in models:
                continue
            # placement Z runs north (the opposite way to the map model); checked against the
            # collision grid: with -z every building of Nuvema Town sits on its blocked footprint
            m = nitro.mul(nitro.trans(half + bx, by, half - bz), rot_y(yaw))
            info = headers.get(uid)
            if info and info['door'] >= 0:      # the engine adds the building's door where its header says
                dx, dy, dz = info['door_pos']
                add_prop(info['door'], nitro.mul(m, nitro.trans(dx, dy, dz)))
            if add_prop(uid, m):
                continue
            for md in nitro.load_bmd(models[uid]):
                writer.add(nitro.run_sbc(md, nitro.Mesh(), m), md.materials, bld_tex, 'bld')

        os.makedirs(OUT + '/chunks', exist_ok=True)
        with open('%s/chunks/%s.bin' % (OUT, name), 'wb') as f:
            f.write(writer.data())
        # textures: map ones for every season's set, building ones once
        map_names = [t['name'] for t in writer.textures if t['kind'] == 'map']
        sets = []
        for s in range(4):
            tid = zone.texture_set(rom, s)
            sets.append('map%d' % tid)
            ts = map_tex if tid == map_set else export3d.TextureSet(rom.narc('a/0/1/4')[tid])
            for n in map_names:
                tex, _, pal = n.partition('@')
                ts.index(tex, pal or tex + '_pl')
            self.write_textures('map%d' % tid, ts, set(map_names))
        self.write_textures(bld_dir, bld_tex, {t['name'] for t in writer.textures if t['kind'] == 'bld'})
        ground = bw_ground.Ground('b2' if bw_game.is_b2() else 'b1', magic, sec, bw_ground.surfaces(map_meshes))
        self.ground[cid] = ground
        hs = flat_heights(heights(map_meshes), magic, sec, zone.exterior)     # blocked tiles: the highest surface
        hs = [v if g is None else round(g, 1) for v, g in zip(hs, ground.heights)] if ground.ok else hs
        info = {'mapTextures': sets, 'buildingTextures': bld_dir, 'textures': writer.textures, 'heights': hs,
                'magic': magic.decode('latin1'),
                'props': props}
        if ground.levels:      # two levels to walk on: the page takes the one nearest the walker's height
            info['levels'] = {i: v for i, v in sorted(ground.levels.items())}
        with open('%s/chunks/%s.json' % (OUT, name), 'w') as f:
            json.dump(info, f, separators=(',', ':'))
        # a chunk larger than a cell: the model is drawn from its first cell; each other cell gets a
        # chunk with no model, only its tiles' heights (web3d looks the ground up per cell)
        for j in range(span):
            for i in range(span):
                if i or j:
                    with open('%s/chunks/%s_%d_%d.bin' % (OUT, name, i, j), 'wb') as f:
                        f.write(export3d.MeshWriter().data())
                    with open('%s/chunks/%s_%d_%d.json' % (OUT, name, i, j), 'w') as f:
                        json.dump({'mapTextures': sets, 'buildingTextures': bld_dir, 'textures': [],
                                   'heights': flat_heights(heights(map_meshes, i * CHUNK, j * CHUNK), magic, sec,
                                                           zone.exterior, i, j),
                                   'magic': magic.decode('latin1'), 'props': []}, f, separators=(',', ':'))
        return name, tiles


def flat_heights(hs, magic, sec, exterior, ci=0, cj=0):
    """Where people stand, indoors: a blocked tile Black's tile data (WB / GC section 1, u16 x 2 per tile
    before the behaviour and flags) marks 0 / 0 (no terrain of its own) is under a counter or a booth - only
    the staff Black places there stand on it, on the floor. The model's highest surface there, if over the
    cell's floor (its 0 / 0 walkable tiles' commonest height) by over 10, is the counter or the booth's roof (the
    platforms' BP booth: 57 over a floor of -2): the floor instead. Walkable tiles keep the model's height
    (0 / 0 ones can be ramps or raised floors), and so do outdoor maps and maps without tile data (NG, RD)."""
    if exterior or magic not in (b'WB', b'GC') or len(sec) < 2:
        return hs
    t = sec[1]
    tw = u16(t, 0)
    flat = [False] * 1024    # blocked, 0 / 0
    walk = []
    for z in range(32):
        for x in range(32):
            gx, gz = ci * 32 + x, cj * 32 + z
            o = 4 + 8 * (gz * tw + gx)
            if gx >= tw or o + 8 > len(t):
                continue
            a, b, _, fl = struct.unpack_from('<HHHH', t, o)
            if a == 0 and b == 0:
                if fl & 1:
                    flat[z * 32 + x] = True
                else:
                    walk.append(round(hs[z * 32 + x]))
    if not walk:
        return hs
    floor = collections.Counter(walk).most_common(1)[0][0]
    return [float(floor) if flat[i] and h > floor + 10 else h for i, h in enumerate(hs)]


def ground_mesh(mesh, materials):
    """The mesh without its cloud layers (cloud_tex*, *kumo*), for the ground's height: Celestial Tower's roof and
    Black City have one over the whole map, and everyone stood up on it."""
    ground = nitro.Mesh()
    ground.groups = {k: t for k, t in mesh.groups.items() if not is_cloud(materials[k])}
    return ground


def is_cloud(material):
    names = (material,) if isinstance(material, str) else (getattr(material, 'name', ''), getattr(material, 'texture', ''))
    return any('cloud' in str(n) or 'kumo' in str(n) for n in names)


def heights(meshes, ox=0.0, oz=0.0):
    """Ground height (world units) under each tile's centre: the highest upward surface of the map model
    (the cell at ox, oz of a larger chunk)."""
    n = 32
    h = [[None] * n for _ in range(n)]
    for mesh in meshes:
        for tris in mesh.groups.values():
            for (a, _, _), (b, _, _), (c, _, _) in tris:
                d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
                if abs(d) < 1e-6:
                    continue      # a wall (vertical in x/z)
                xs, zs = (a[0], b[0], c[0]), (a[2], b[2], c[2])
                for tz in range(max(0, int((min(zs) - oz) // TILE)), min(n, int((max(zs) - oz) // TILE) + 1)):
                    for tx in range(max(0, int((min(xs) - ox) // TILE)), min(n, int((max(xs) - ox) // TILE) + 1)):
                        px, pz = ox + tx * TILE + 8, oz + tz * TILE + 8
                        l1 = ((b[2] - c[2]) * (px - c[0]) + (c[0] - b[0]) * (pz - c[2])) / d
                        l2 = ((c[2] - a[2]) * (px - c[0]) + (a[0] - c[0]) * (pz - c[2])) / d
                        l3 = 1 - l1 - l2
                        if min(l1, l2, l3) < -1e-4:
                            continue
                        y = l1 * a[1] + l2 * b[1] + l3 * c[1]
                        if h[tz][tx] is None or y > h[tz][tx]:
                            h[tz][tx] = y
    return [round(h[z][x] or 0.0, 1) for z in range(n) for x in range(n)]


def camera(rom, zone):
    cam = rom.narc('a/0/6/0')[0][zone.camera * 0x2C:(zone.camera + 1) * 0x2C]
    return {'distance': s32(cam, 0), 'pitch': s32(cam, 4) * 180 / 32768, 'yaw': s32(cam, 8) * 180 / 32768,
            'fov': math.degrees(s16(cam, 0x12) / 4096), 'near': s32(cam, 0x14) / 4096, 'far': s32(cam, 0x18) / 4096,
            'target': [s32(cam, 0x20 + 4 * i) / 4096 for i in range(3)]}


# --- the game's side: GBA maps with an invisible tileset that only carries behaviours ---
#
# The 2D map layers draw nothing in Unova (the 3D model is the picture); the map grid keeps our
# engine's walking, collision, doors and encounters working on BW's own tiles.

# names kept for maps made before the whole of Unova was converted (zone -> map name)
NAMES = {389: 'Unova_NuvemaTown', 390: 'Unova_NuvemaTown_PlayersHouse_1F', 391: 'Unova_NuvemaTown_PlayersHouse_2F',
         392: 'Unova_NuvemaTown_House2_1F', 393: 'Unova_NuvemaTown_House2_2F', 394: 'Unova_NuvemaTown_House3_1F',
         395: 'Unova_NuvemaTown_House3_2F', 396: 'Unova_NuvemaTown_JunipersLab'}
GROUP_OUTDOORS = 'gMapGroup_Unova'
GROUP_INDOORS = 'gMapGroup_UnovaIndoor%d'    # interiors, in groups of 120
INDOORS_PER_GROUP = 120   # the engine keeps map numbers in s8 (WarpData): at most 127 per group

# metatiles of the invisible tileset (data/tilesets/primary/unova3d): index -> behaviour
METATILES = ['MB_NORMAL', 'MB_TALL_GRASS', 'MB_DEEP_WATER', 'MB_JUMP_EAST', 'MB_JUMP_WEST', 'MB_JUMP_NORTH',
             'MB_JUMP_SOUTH', 'MB_NON_ANIMATED_DOOR', 'MB_SOUTH_ARROW_WARP', 'MB_NORTH_ARROW_WARP',
             'MB_WEST_ARROW_WARP', 'MB_EAST_ARROW_WARP', 'MB_LONG_GRASS', 'MB_POND_WATER', 'MB_ICE',
             'MB_SAND', 'MB_COUNTER', 'MB_PC', 'MB_TELEVISION', 'MB_BOOKSHELF', 'MB_TRASH_CAN', 'MB_SHOP_SHELF',
             'MB_UP_RIGHT_STAIR_WARP', 'MB_UP_LEFT_STAIR_WARP', 'MB_DOWN_RIGHT_STAIR_WARP', 'MB_DOWN_LEFT_STAIR_WARP']
MT = {b: i for i, b in enumerate(METATILES)}
# then Black's tile classes for encounters and phenomena (bw/encounters.py EXTRA_METATILES, src/data/bw_wild.h)
BASE_METATILES = list(METATILES)
METATILES = BASE_METATILES + [mb for (mb, _, _, _) in encounters.EXTRA_METATILES]
HOLE_METATILE = len(METATILES)          # after the others, so their ids stay
METATILES.append('MB_UNOVA_BOULDER_HOLE')
ARROW = {1: 'MB_SOUTH_ARROW_WARP', 2: 'MB_NORTH_ARROW_WARP', 3: 'MB_EAST_ARROW_WARP', 4: 'MB_WEST_ARROW_WARP'}


def map_const(name):
    return 'MAP_' + re.sub(r'(?<=[a-z])([A-Z])', r'_\1', name).upper()


def ident(s):
    """'Nuvema Town' -> 'NuvemaTown'."""
    s = s.replace('é', 'e').replace('É', 'E').replace('♀', 'F').replace('♂', 'M')
    return ''.join(w[:1].upper() + w[1:] for w in re.split(r'[^A-Za-z0-9]+', s) if w)


def behaviours():
    """{MB_NAME: value} from include/constants/metatile_behaviors.h (a plain enum)."""
    src = open('include/constants/metatile_behaviors.h').read()
    names = re.findall(r'^\s+(MB_\w+)\s*,', src.split('enum {', 1)[1], re.M)
    return {n: i for i, n in enumerate(names)}


def write_tileset():
    import zlib
    mb = behaviours()
    for kind, name in (('primary', 'unova3d'), ('secondary', 'unova3d_2')):
        d = 'data/tilesets/%s/%s' % (kind, name)
        os.makedirs(d + '/palettes', exist_ok=True)
        w, h = 128, 256          # 512 blank 4bpp tiles
        raw = b''.join(b'\0' + b'\0' * (w // 2) for _ in range(h))

        def chunk(t, data):
            return struct.pack('>I', len(data)) + t + data + struct.pack('>I', zlib.crc32(t + data) & 0xFFFFFFFF)
        png = (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 4, 3, 0, 0, 0))
               + chunk(b'PLTE', b'\0\0\0' * 16) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
        open(d + '/tiles.png', 'wb').write(png)
        for i in range(16):
            open('%s/palettes/%02d.pal' % (d, i), 'w').write('JASC-PAL\r\n0100\r\n16\r\n' + '0 0 0\r\n' * 16)
        mts = METATILES if kind == 'primary' else []
        open(d + '/metatiles.bin', 'wb').write(b'\0' * 16 * max(1, len(mts)))
        open(d + '/metatile_attributes.bin', 'wb').write(
            b''.join(struct.pack('<H', mb[b]) for b in mts) or struct.pack('<H', 0))


GRASS = {0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x21, 0x22}
# Black's behaviour 0x1D: a hole a Strength boulder fills (Black 0x021ab2dc; src/field_player_avatar.c)
BOULDER_HOLE = 0x1D
# 0xD4: Black's counters (every Pokémon Center / Mart / Day Care counter tile in front of its clerk):
# you talk across them to the person behind
INTERACT = {0xD4: 'MB_COUNTER', 0xD6: 'MB_PC', 0xD8: 'MB_TELEVISION', 0xE2: 'MB_SHOP_SHELF'}


def tile_block(beh, flags):
    """Map grid entry (metatile | collision << 10 | elevation << 12) for a BW tile (behaviour, flags).
    The metatile id also carries Black's encounter class of the tile (bw/encounters.py tile_class)."""
    if beh == BOULDER_HOLE:
        return HOLE_METATILE | (1 << 10 if beh == 0xFF or flags & 1 else 0) | 3 << 12
    v = tile_block_base(beh, flags)
    i = v & 0x3FF
    return (v & ~0x3FF) | encounters.metatile_for(i, BASE_METATILES[i], len(BASE_METATILES), beh, flags)


def tile_block_base(beh, flags):
    blocked = beh == 0xFF or (flags & 1)
    if beh in (0x72, 0x73, 0x74, 0x75) and flags & 1:
        return MT[('MB_JUMP_EAST', 'MB_JUMP_WEST', 'MB_JUMP_NORTH', 'MB_JUMP_SOUTH')[beh - 0x72]] | 3 << 12
    if flags & 2:
        return MT['MB_DEEP_WATER'] | 1 << 12
    if beh in (0x10, 0x18):
        return MT['MB_ICE'] | (1 << 10 if blocked else 0) | 3 << 12
    if beh in INTERACT:
        return MT[INTERACT[beh]] | 1 << 10 | 3 << 12
    if beh in GRASS:
        return MT['MB_LONG_GRASS' if beh in (0x05, 0x07, 0x09) else 'MB_TALL_GRASS'] | (1 << 10 if blocked else 0) | 3 << 12
    # (other ground with wild Pokémon - caves, sand - gets its encounter class from bw/encounters.py)
    return MT['MB_NORMAL'] | (1 << 10 if blocked else 0) | 3 << 12


def rectangles(chunks):
    """Splits a zone's chunk cells into rectangles (x, y, w, h), widest first, row by row."""
    left = {(x, y) for x, y, _ in chunks}
    out = []
    while left:
        y0 = min(y for _, y in left)
        x0 = min(x for x, y in left if y == y0)
        w = 1
        while (x0 + w, y0) in left:
            w += 1
        h = 1
        while all((x0 + i, y0 + h) in left for i in range(w)):
            h += 1
        out.append((x0, y0, w, h))
        left -= {(x0 + i, y0 + j) for i in range(w) for j in range(h)}
    return out


RAIL_OF = None      # {zone: rail} (bw/rails.py), read once


def zone_warps(rom, zone):
    """BW warps of a zone: [(tiles [(x, y)] in matrix tiles, target zone, target warp, facing, transition)]."""
    e = rom.narc('a/1/2/5')[zone.entities]
    nf, nn, nw = e[4], e[5], e[6]
    o = 8 + 0x14 * nf + 0x24 * nn
    out = []
    for i in range(nw):
        r = e[o + 0x14 * i:o + 0x14 * (i + 1)]
        tz, tw = u16(r, 0), u16(r, 2)
        face, trans, rail = r[4], r[5], u16(r, 6)
        if rail:
            # on a rail (bw/rails.py): one warp event at the tile of the rail spot, for the warp graph
            # and to arrive at (src/bw_rail.c puts the player on the rail); transition 'rail' marks it
            global RAIL_OF
            if RAIL_OF is None:
                RAIL_OF = bw_rails.zone_rails(rom)
            t = bw_rails.tile_of(RAIL_OF[zone.id], u16(r, 8), u16(r, 10), s16(r, 12)) if zone.id in RAIL_OF else None
            out.append(([t] if t else [], tz, tw, face, 'rail'))
            continue
        x, z, w, h = s16(r, 8), s16(r, 12), s16(r, 14), s16(r, 16)
        tx, ty = x // 16, z // 16
        out.append(([(tx + i, ty + j) for j in range(max(h, 1)) for i in range(max(w, 1))], tz, tw, face, trans))
    return out


STAIR_TRANSITION = 2                 # BW warp transition 2: stairs
FACING_STEP = {1: (0, 1), 2: (0, -1), 3: (1, 0), 4: (-1, 0)}   # warp facing: S, N, E, W


def stair_warp(gm, lx, ly, face, trans, dest_zone, zone_id):
    """A BW stairs warp (a solid square the player walks into) -> (x, y, behaviour) of the floor
    square in front of it, where our warp goes; None if this isn't one.

    East/west stairs get FRLG's stair warps (the player slides up or down the stairs, and slides
    off them on arriving: field_screen_effect.c); north/south ones an arrow warp. Up or down: BW
    numbers a building's floors upwards (Nuvema's house: 1F zone 390, 2F 391)."""
    if trans != STAIR_TRANSITION or face not in FACING_STEP:
        return None
    t = gm.tiles[ly][lx]
    if not isinstance(t[0], int) or not tile_block(*t) & (1 << 10):
        return None
    dx, dy = FACING_STEP[face]
    fx, fy = lx - dx, ly - dy
    if not (0 <= fy < len(gm.tiles) and 0 <= fx < len(gm.tiles[0])):
        return None
    f = gm.tiles[fy][fx]
    if not isinstance(f[0], int) or tile_block(*f) & (1 << 10):
        return None
    up = dest_zone > zone_id
    if face == 3:
        behaviour = 'MB_UP_RIGHT_STAIR_WARP' if up else 'MB_DOWN_RIGHT_STAIR_WARP'
    elif face == 4:
        behaviour = 'MB_UP_LEFT_STAIR_WARP' if up else 'MB_DOWN_LEFT_STAIR_WARP'
    else:
        behaviour = ARROW[face]
    return fx, fy, behaviour


class GameMap:
    def __init__(self, zone, rect, name, group):
        self.zone, self.rect, self.name, self.group = zone, rect, name, group
        self.const = map_const(name)
        x, y, w, h = rect
        self.tiles = [[(0xFF, 1)] * (w * 32) for _ in range(h * 32)]
        self.warps = []          # [(x, y, dest map, dest BW warp (zone, index))]
        self.connections = []
        self.npcs = []           # object events (dicts) and their scripts
        self.signs = []
        self.script_text = []    # lines of scripts.inc after the map scripts
        self.actor_ids = []      # (BW NPC uid, our local id)
        self.triggers = []
        self.dir_triggers = []   # Black's trigger types 1-4: (x, y, type, var, value, script) -> src/data/bw_dir_triggers.h
        self.on_load = []        # scripts run when the map loads
        self.on_reload = []      # scripts run when the field comes back on the same map (init tag 3)
        self.on_frame = []       # (var, value, script)
        self.bw_warps = {}       # Black's warp index -> (its origin tile here, [indices into self.warps])
        self.bw_bgs = {}         # Black's BG (sign) index -> index into self.signs

    def contains(self, tx, ty):
        x, y, w, h = self.rect
        return x * 32 <= tx < (x + w) * 32 and y * 32 <= ty < (y + h) * 32

    def local(self, tx, ty):
        return tx - self.rect[0] * 32, ty - self.rect[1] * 32


MAP_PREFIX = 'Unova_'
B2_SKIPPED = []      # Black 2: stages not converted yet (printed at the end)


def apply_game_names():
    """Black 2 (bw/game.py): its own output folder, map names and groups, flag and variable blocks."""
    global OUT, FLAG_UNOVA_START, VAR_UNOVA_START, UNOVA_VARS_COUNT, PLACE_NAMES, GROUP_OUTDOORS, GROUP_INDOORS
    global NAMES, MAP_PREFIX
    OUT = bw_game.name('gfx')
    FLAG_UNOVA_START = bw_game.name('flag_start')
    VAR_UNOVA_START = bw_game.name('var_start')
    UNOVA_VARS_COUNT = bw_game.name('vars_count')
    PLACE_NAMES = bw_game.name('place_names')
    GROUP_OUTDOORS = bw_game.name('group')
    GROUP_INDOORS = bw_game.name('group_indoor')
    MAP_PREFIX = bw_game.name('map_prefix')
    if bw_game.is_b2():
        NAMES = {}
    # the modules' own output folders (graphics/unova/... -> graphics/unova2/...)
    for mod in (bw_props, bw_demos, bw_gimmicks, bw_intro):
        mod.OUT = bw_game.out_path(mod.OUT)
    import battlebg
    battlebg.OUT = bw_game.out_path(battlebg.OUT)


def two_levels(conv, z, gm):
    """gm.elevation: our engine's elevations where the map has bridges or walkways to walk under (bw/ground.py)."""
    gm.elevation = {}
    grounds = [(cx, cy, conv.ground.get(cid)) for cx, cy, cid in z.chunks]
    if not any(g and (g.levels or g.upper) for _, _, g in grounds):
        return
    cells = {}
    for cx, cy, g in grounds:
        for i, h in enumerate(g.heights if g and g.ok else []):
            x, y = cx * 32 + i % 32, cy * 32 + i // 32
            if h is not None and gm.contains(x, y):
                cells[gm.local(x, y)] = (h, g.levels.get(i), i in g.upper)
    gm.elevation = bw_ground.elevations(cells)


def with_elevation(gm, lx, ly, v):
    e = gm.elevation.get((lx, ly))
    return v if e is None or v & 0xC00 else v & 0x0FFF | e << 12


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    rom = Rom(sys.argv[1])
    apply_game_names()
    b2 = bw_game.is_b2()
    conv = Converter(rom)
    places = [text_plain(s) for s in decode_text(rom.narc('a/0/0/2')[PLACE_NAMES])]
    nz = len(rom.narc('a/0/1/2')[0]) // 0x30
    zones = [Zone(rom, z) for z in range(nz)]
    zones = [z for z in zones if z.chunks]
    only = os.environ.get('PW_UNOVA_ZONES')          # testing: convert only these zones' 3D (comma list)
    only = {int(v) for v in only.split(',')} if only else None

    # 3D chunks and matrices
    matrices = {}
    zone_info = {}
    chunk_tiles = {}
    for z in zones:
        zone_info[z.id] = {'matrix': z.matrix, 'camera': camera(rom, z), 'name': places[z.place] if z.place < len(places) else ''}
        mw = max([z.matrix_size[0]] + [x + 1 for x, _, _ in z.cells])
        mh = max([z.matrix_size[1]] + [y + 1 for _, y, _ in z.cells])
        m = matrices.setdefault(z.matrix, {'width': mw, 'height': mh, 'cells': [None] * (mw * mh)})
        for cx, cy, cid in z.chunks:
            if only is None or z.id in only:
                name, tiles = conv.chunk(cid, z)
            else:
                _, sec = container(rom.narc('a/0/0/8')[cid])
                magic = rom.narc('a/0/0/8')[cid][:2]
                tiles = bw_ground.merged(magic, sec) if magic in (b'WB', b'GC') else None
                name = 'c%da%d' % (cid, z.area)
                if not os.path.exists('%s/chunks/%s.bin' % (OUT, name)):
                    name = None
            if name:
                span = chunk_span(rom, cid)
                for j in range(span):
                    for i in range(span):
                        m['cells'][(cy + j) * m['width'] + cx + i] = name if not (i or j) else '%s_%d_%d' % (name, i, j)
            chunk_tiles[(z.id, cx, cy)] = tiles
        print('zone %d (%s): %d chunks' % (z.id, zone_info[z.id]['name'], len(z.chunks)), flush=True)
    os.makedirs(OUT + '/matrices', exist_ok=True)
    for mid, m in matrices.items():
        with open('%s/matrices/m%d.json' % (OUT, mid), 'w') as f:
            json.dump(m, f, separators=(',', ':'))
    with open(OUT + '/zones.json', 'w') as f:
        json.dump(zone_info, f, separators=(',', ':'), ensure_ascii=False)
    replace_table = bw_mapreplace.write(rom, conv, zones, OUT, u16, u32)   # the story's map swaps (Nuvema's room...)
    bw_mapreplace.write_seasons(rom, conv, zones, OUT, replace_table)     # the seasons' (Route 1, Icirrus in winter...)

    # GBA maps: rectangles of each zone, named after BW's place names
    maps = []
    indoor_count = 0
    used_names = set()
    for z in zones:
        rects = rectangles(z.cells)
        base = NAMES.get(z.id)
        place = ident(places[z.place]) if z.place < len(places) and places[z.place] else 'Zone%d' % z.id
        for i, rect in enumerate(rects):
            if base and len(rects) == 1:
                name = base
            elif z.matrix == OVERWORLD:
                name = MAP_PREFIX + place + ('_%d' % (i + 1) if len(rects) > 1 else '')
            else:
                name = '%s%s_Z%d' % (MAP_PREFIX, place, z.id) + ('_%d' % (i + 1) if len(rects) > 1 else '')
            while name in used_names:
                name += 'B'
            used_names.add(name)
            if z.matrix == OVERWORLD:
                group = GROUP_OUTDOORS
            else:
                group = GROUP_INDOORS % (indoor_count // INDOORS_PER_GROUP + 1)
                indoor_count += 1
            gm = GameMap(z, rect, name, group)
            for cx, cy, cid in z.chunks:
                t = chunk_tiles[(z.id, cx, cy)]
                n = 32 * chunk_span(rom, cid)
                for yy in range(n):
                    for xx in range(n):
                        if gm.contains(cx * 32 + xx, cy * 32 + yy):
                            lx, ly = gm.local(cx * 32 + xx, cy * 32 + yy)
                            gm.tiles[ly][lx] = t[yy][xx] if t else (0, 0x80)
            two_levels(conv, z, gm)
            maps.append(gm)
    by_zone = {}
    for gm in maps:
        by_zone.setdefault(gm.zone.id, []).append(gm)

    # warps: BW warp (zone, index) -> (map, our warp event index)
    warp_event = {}
    for z in zones:
        z.warp_count = 0
        for wi, (tiles, tz, tw, face, trans) in enumerate(zone_warps(rom, z)):
            z.warp_count = wi + 1
            if trans == 'rail':
                # a rail warp: an event on the map holding its rail spot's tile (the zone's first map
                # if the rail runs past our tiles, clamped onto it); no warp behaviour on the tile -
                # src/bw_rail.c takes it from the rail
                if not tiles or not by_zone.get(z.id):
                    continue
                tx, ty = tiles[0]
                gm = next((m for m in by_zone[z.id] if m.contains(tx, ty)), by_zone[z.id][0])
                lx, ly = gm.local(tx, ty)
                lx = max(0, min(gm.rect[2] * 32 - 1, lx))
                ly = max(0, min(gm.rect[3] * 32 - 1, ly))
                gm.bw_warps.setdefault(wi, ((lx, ly), []))[1].append(len(gm.warps))
                warp_event.setdefault((z.id, wi), (gm, len(gm.warps)))
                if tz == 0xFFFF:
                    # no way out (0x021626ec), but a place to arrive (Gear Station from Nimbasa, Victory
                    # Road from the League): an event leading to itself, which nothing takes
                    if not hasattr(gm, 'self_warps'):
                        gm.self_warps = set()
                    gm.self_warps.add(len(gm.warps))
                gm.warps.append((lx, ly, tz, tw))
                continue
            if tz == 0xFFFF or tw == 0xFFFF:
                # Black's field never takes a warp to 0xFFFF (0x021626ec, read by the step checks in
                # overlay 21 0x0218acf6..0x0218b1cc): it is only a place to arrive (Nimbasa's Gear Station
                # from the subway lines, Opelucid's gate, the League from Victory Road). An event leading
                # to itself on its first tile, with no warp behaviour there, which nothing takes
                gm = next((m for m in by_zone.get(z.id, []) if tiles and m.contains(*tiles[0])), None)
                if gm:
                    lx, ly = gm.local(*tiles[0])
                    gm.bw_warps.setdefault(wi, ((lx, ly), []))[1].append(len(gm.warps))
                    warp_event.setdefault((z.id, wi), (gm, len(gm.warps)))
                    if not hasattr(gm, 'self_warps'):
                        gm.self_warps = set()
                    gm.self_warps.add(len(gm.warps))
                    gm.warps.append((lx, ly, tz, tw))
                continue
            for (tx, ty) in tiles:
                for gm in by_zone[z.id]:
                    if gm.contains(tx, ty):
                        lx, ly = gm.local(tx, ty)
                        # Black's warp `wi` -> our warp events (0x1EB moves them): its origin tile, our events
                        gm.bw_warps.setdefault(wi, (gm.local(*tiles[0]), []))[1].append(len(gm.warps))
                        stairs = stair_warp(gm, lx, ly, face, trans, tz, z.id)
                        if stairs:
                            # BW's stairs are a blocked square you walk into: the warp goes on the
                            # floor square in front of them (where you also arrive), the stairs stay solid
                            fx, fy, behaviour = stairs
                            warp_event.setdefault((z.id, wi), (gm, len(gm.warps)))
                            gm.tiles[fy][fx] = ('stairs', behaviour)
                            gm.warps.append((fx, fy, tz, tw))
                            break
                        warp_event.setdefault((z.id, wi), (gm, len(gm.warps)))
                        if trans == 3 or (z.exterior and trans != 1):
                            gm.tiles[ly][lx] = ('door', None)
                        else:
                            gm.tiles[ly][lx] = ('arrow', face)
                        gm.warps.append((lx, ly, tz, tw))
                        break

    # connections between rectangles that touch, in the same matrix
    for a in maps:
        for b in maps:
            if a is b or a.zone.matrix != b.zone.matrix:
                continue
            ax, ay, aw, ah = a.rect
            bx, by, bw, bh = b.rect
            if bx == ax + aw and by < ay + ah and by + bh > ay:
                a.connections.append({'map': b.const, 'offset': (by - ay) * 32, 'direction': 'right'})
            if bx + bw == ax and by < ay + ah and by + bh > ay:
                a.connections.append({'map': b.const, 'offset': (by - ay) * 32, 'direction': 'left'})
            if by == ay + ah and bx < ax + aw and bx + bw > ax:
                a.connections.append({'map': b.const, 'offset': (bx - ax) * 32, 'direction': 'down'})
            if by + bh == ay and bx < ax + aw and bx + bw > ax:
                a.connections.append({'map': b.const, 'offset': (bx - ax) * 32, 'direction': 'up'})

    if b2:
        # Black 2, first pass: its 3D maps, walkable grids and warps. People, scripts, trainers, wild
        # Pokémon, music, cutscenes and rails come in later passes (their code tables are Black's).
        vmdata.load_tm_remap(rom)
        bw_items.write_b2(rom, decode_text, text_plain)   # its own key items, which items.h then knows
        item_names = [vmdata.scripts_plain(s) for s in decode_text(rom.narc('a/0/0/2')[64])]
        known_items = vmdata.const_names('include/constants/items.h', 'ITEM_')

        def item_of(bw):
            return vmdata.item_const(item_names[bw], known_items) if 0 < bw < len(item_names) and item_names[bw] else None
        dex = encounters.species_names()

        def species_of(n, form):
            if n in encounters.FORMS and form < len(encounters.FORMS[n]):
                return encounters.FORMS[n][form]
            return dex.get(n)
        tr_consts, btypes = trainers.write(rom, decode_text, item_of, species_of)
        people = People(rom, tr_consts, btypes, trainers.texts(rom, decode_text), item_of)
        trainers.write_defeat_texts(people.texts)
        trainers.write_money(rom)
        trainers.write_eye_data(rom, decode_text, zones)
        add_people(rom, zones, by_zone, people)
        write_music(rom, zones)
        write_game_maps(rom, maps, warp_event, places)
        bw_rails.write_c(rom)                            # Black 2's rails (src/data/b2_rails.h)
        bw_demos.write(rom)                              # Black 2's 3D cutscenes (graphics/unova2/demos)
        bw_heal.main_b2()                                # Black 2's heal locations + debug warp list
        label = {gm.const: 'g' + gm.name for gm in maps}
        print('%d wild encounter tables' % encounters.write(rom, [(gm.const, gm.zone) for gm in maps], label.get, BASE_METATILES))
        vmdata.write(rom, sys.argv[1], zones, maps, places, decode_text, encounters.species_names())
        pass
        print('%d zones, %d maps' % (len(zones), len(maps)))
        return
    # Black's own key items first (so items.h knows them), then trainers, then the people on the maps
    vmdata.load_tm_remap(rom)                         # Black's TMs by the move they teach (bw/vmdata.py)
    bw_items.write(rom, decode_text, text_plain)
    bw_items.write_pockets(rom)                       # ItemGetPocket's answers
    bw_easychat.write(rom, decode_text, text_plain)   # Black's easy chat words Emerald lacks, added to Emerald's
    item_names = [vmdata.scripts_plain(s) for s in decode_text(rom.narc('a/0/0/2')[54])]
    known_items = vmdata.const_names('include/constants/items.h', 'ITEM_')

    def item_of(bw):
        return vmdata.item_const(item_names[bw], known_items) if 0 < bw < len(item_names) and item_names[bw] else None
    bw_items.write_prices(rom, item_of)               # Black's prices, for Unova (src/item.c GetItemPrice)
    dex = encounters.species_names()

    def species_of(n, form):
        if n in encounters.FORMS and form < len(encounters.FORMS[n]):
            return encounters.FORMS[n][form]
        return dex.get(n)
    tr_consts, btypes = trainers.write(rom, decode_text, item_of, species_of)
    bw_subway.write(rom, decode_text, item_of, species_of)   # the Battle Subway's trainers and Pokémon
    backpics.write(rom)
    people = People(rom, tr_consts, btypes, trainers.texts(rom, decode_text), item_of)
    trainers.write_defeat_texts(people.texts)
    trainers.write_money(rom)                           # prize money per trainer (GetTrainerMoneyToGive)
    trainers.write_eye_data(rom, decode_text, zones)    # Black's global trainer scripts (src/bw_cmds_a.inc)
    add_people(rom, zones, by_zone, people)
    write_table_trainers(rom, people)                # 0x1F3 / 0x1F6 / 0x1F7's trainers
    bw_tables.write(rom, decode_text, text_plain, item_of, species_of)   # tables Black's commands read
    bw_movement.write_c()
    check_scenes(rom, zones, by_zone, places)
    write_music(rom, zones)
    bw_intro.write(rom)                                 # Juniper's introduction (graphics, text)
    bw_demos.write(rom)                                 # BW's 3D cutscenes (Call3DDemo)
    bw_gimmicks.write(rom.rom)                          # the zone gimmicks' models (the gyms...), src/data/bw_gimmicks.h
    write_tileset()
    write_game_maps(rom, maps, warp_event, places)
    bw_param_sizes.write_header()                    # the interpreter's parameter sizes (corrected list)
    bw_rails.write_c(rom)                            # Black's rails, for src/bw_rail.c
    bw_dive.write(rom)                               # Black's dive spots (HMCallDiving, src/bw_cmds_a.inc)
    bw_heal.main()                                   # heal locations + debug warp list, from the maps just written
    label = {gm.const: 'g' + gm.name for gm in maps}
    n = encounters.write(rom, [(gm.const, gm.zone) for gm in maps], label.get, BASE_METATILES)
    print('%d wild encounter tables' % n)
    vmdata.write(rom, sys.argv[1], zones, maps, places, decode_text, encounters.species_names())
    print('%d zones, %d maps' % (len(zones), len(maps)))


def write_music(rom, zones):
    """Black's music: every zone's songs (four seasons each) and the ones our code plays in Unova.
    Writes the song table (bw/music.py), src/data/bw_season_music.h, src/data/bw_songs.h and
    ZONE_MUSIC. Needs only the ROM and the zones, so it can be run without the rest of the import."""
    seq_names = bw_music.names(rom.rom)
    want, seasonal = [], []
    for z in zones:
        ns = [seq_names[b] if b < len(seq_names) else None for b in z.bgm]
        want += [n for n in ns if n and n.startswith('SEQ_BGM_') and 'SILENCE' not in n and 'DUMMY' not in n]
        if all(ns) and len(set(ns)) > 1:
            seasonal.append(tuple(ns))
    # and the sound effects and fanfares BW's scripts play (SEPlay 0xA6, MEPlay 0xA9)
    for d in rom.narc('a/0/5/7'):
        try:
            es = scripts.entries(d)
        except Exception:
            continue
        for op, args in scripts.every_instruction(d, es[:3000]):
            # SEPlay, MEPlay, and the songs scenes play: BGMPlay 0x98, BGMPlayPush 0x9F, BGMPlayEx 0x248
            # (coverage.py found the event themes - rival, Plasma, N... - missing without these)
            if op in (0xA6, 0xA9, 0x98, 0x9F, 0x248) and args[0] < len(seq_names) and seq_names[args[0]]:
                want.append(seq_names[args[0]])
    # and the ones Black's own code plays (not through SEPlay) in the commands, movement codes, rails
    # and gimmicks we converted (bw/music.py FIELD_SES); they come last, so adding to that list
    # doesn't move the songs before them
    want = list(dict.fromkeys(want + bw_music.ENGINE_SONGS))
    reuse = None
    engine = []
    if bw_game.is_b2():
        # Black 2: the songs exactly like Black's play Black's conversion (needs Black's ROM:
        # PW_BLACK_ROM=path/to/Black.nds); FIELD_SES are Black's own sound ids, used as Black's
        black = os.environ.get('PW_BLACK_ROM')
        if not black:
            sys.exit('Black 2 music: set PW_BLACK_ROM to Pokémon Black\'s ROM (its songs are shared)')
        # and the sounds Black 2's own Gym code plays (bw/music.py B2_FIELD_SES), last
        want = list(dict.fromkeys(want + [seq_names[i] for i in bw_music.B2_FIELD_SES if i < len(seq_names) and seq_names[i]]))
        # and Black's engine sounds (FIELD_SES, by Black's numbers) - by name: past 0x6FD Black 2 numbers
        # them differently (sB2BlackSes)
        black_names = bw_music.black_names(black)
        engine = [(i, black_names[i]) for i in bw_music.FIELD_SES if i < len(black_names) and black_names[i] in seq_names]
        want = list(dict.fromkeys(want + [n for _, n in engine]))
        want = list(dict.fromkeys(want + bw_music.B2_ENGINE_SONGS))
        reuse = bw_music.same_as_black(rom.rom, want, black)
    else:
        want = list(dict.fromkeys(want + [seq_names[i] for i in bw_music.FIELD_SES if i < len(seq_names) and seq_names[i]] + bw_music.B1_ENGINE_SONGS))
    songs = bw_music.write(rom.rom, want, 0, reuse)
    bw_music.write_seasons(songs, seasonal)
    with bw_game.open_out('src/data/bw_songs.h', 'w') as f:    # for BW's BGMPlay commands (src/bw_script.c)
        f.write('// Generated by tools/pokemon_world/import_bw.py: BW sound id -> our song.\n'
                'static const u16 sBwSongs[][2] =\n{\n')
        f.write(''.join('    {%d, %s},\n' % (i, songs[n]) for i, n in enumerate(seq_names) if n in songs))
        f.write('};\n')
        if bw_game.is_b2():   # Black's engine sounds as our code numbers them -> Black 2's song of that name
            f.write('// Black\'s engine sounds (bw/music.py FIELD_SES) by Black\'s number -> Black 2\'s song of that name\n'
                    'static const u16 sB2BlackSes[][2] =\n{\n')
            f.write(''.join('    {%d, %s},\n' % (i, songs[n]) for i, n in engine if n in songs))
            f.write('};\n')
    for z in zones:
        n = seq_names[z.bgm[0]] if z.bgm[0] < len(seq_names) else None
        ZONE_MUSIC[z.id] = songs.get(n) or ('MUS_NONE' if n and 'SILENCE' in n else None)
    return songs


FACE = {0: 'MOVEMENT_TYPE_FACE_UP', 1: 'MOVEMENT_TYPE_FACE_DOWN', 2: 'MOVEMENT_TYPE_FACE_LEFT', 3: 'MOVEMENT_TYPE_FACE_RIGHT'}
NPC_LIMIT = 60     # object event templates per map (Emerald allows 64)


def check_scenes(rom, zones, by_zone, places):
    """Simulates every BW scene's movements on our maps (bw/scenes.py): a step into a wall means the
    conversion of a command or a position is off."""
    def blocked(zid, x, z):
        for gm in by_zone.get(zid, []):
            if gm.contains(x, z):
                lx, ly = gm.local(x, z)
                t = gm.tiles[ly][lx]
                if t[0] in ('door', 'arrow', 'stairs'):
                    return False
                return bool(tile_block(*t) & (1 << 10))
        return None
    starts, triggers = {}, {}
    for z in zones:
        e = rom.narc('a/1/2/5')[z.entities]
        nf, nn, nw, nt = e[4], e[5], e[6], e[7]
        for i in range(nn):
            r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
            if not u32(r, 0x18):
                starts.setdefault(z.id, {})[u16(r, 0)] = (u16(r, 0x1C), u16(r, 0x1E))
        o = 8 + 0x14 * nf + 0x24 * nn + 0x14 * nw
        for i in range(nt):
            r = e[o + 0x16 * i:o + 0x16 * (i + 1)]
            gx, gz = struct.unpack_from('<hh', r, 10)
            triggers.setdefault(z.id, {}).setdefault(u16(r, 0), (gx, gz))
    names = {z.id: places[z.place] if z.place < len(places) else '' for z in zones}
    bw_scenes.check(rom, zones, blocked, starts, triggers, names)
    # the same inputs, for running the check on its own while working on it (bw/scenes.py main)
    grid = {}
    for z in zones:
        for gm in by_zone.get(z.id, []):
            x0, y0 = gm.rect[0] * 32, gm.rect[1] * 32
            for ly, row in enumerate(gm.tiles):
                for lx, t in enumerate(row):
                    grid[(z.id, x0 + lx, y0 + ly)] = blocked(z.id, x0 + lx, y0 + ly)
    import pickle
    with open(os.path.expanduser('~/.cache_bw_scenes.pickle'), 'wb') as f:
        pickle.dump({'grid': grid, 'starts': starts, 'triggers': triggers, 'names': names,
                     'zones': [(z.id, z.scripts) for z in zones]}, f)


ZONE_MUSIC = {}               # BW zone -> its (spring) song, MUS_BW_*
BW_HIDDEN_FLAG_BASE = 900     # BW's hidden item flags start here (UNOVA_HIDDEN_ITEM_FLAG_BASE in flags.h)
B2_HIDDEN_FLAG_BASE = 2820    # Black 2's (UNOVA2_HIDDEN_ITEM_FLAG_BASE)


class People:
    """What the NPC conversion needs from the other converters."""
    def __init__(self, rom, trainers, btypes, texts, item_of):
        self.trainers, self.btypes, self.texts, self.item_of = trainers, btypes, texts, item_of
        balls, hidden = (1240, 1241) if bw_game.is_b2() else (864, 865)   # global scripts 7000+ / 8000+
        self.balls = rom.narc('a/0/5/7')[balls]
        self.ball_entries = scripts.entries(self.balls)
        self.hidden = rom.narc('a/0/5/7')[hidden]
        self.hidden_entries = scripts.entries(self.hidden)
        self.field = field_actions(rom, item_of)


def text_block(gm, label, codes):
    gm.script_text.append('%s:\n\t.string "%s$"\n\n' % (label, scripts.to_script_string(codes) if codes else '...'))


def field_actions(rom, item_of):
    """{trainer id: (1, None) heals you / (2, ITEM_) gives an item} after the battle: Black's trainer
    data a/0/9/2 byte 0x10 bit 0 and the u16 at 0x12, read by TrainerGetFieldAction (0x021aecc1)."""
    out = {}
    for tid, d in enumerate(rom.narc('a/0/9/2')):
        if len(d) < 0x14 or not tid:
            continue
        prize = struct.unpack_from('<H', d, 0x12)[0]
        if d[0x10] & 1:
            out[tid] = (1, None)
        elif prize and item_of(prize):
            out[tid] = (2, item_of(prize))
    return out


def trainer_battle_script(label, const, double, action, prize=None):
    """Our script for a BW trainer NPC. Black's global trainer script (a/0/5/7 file 863, 3000 + id)
    after a won battle, by TrainerGetFieldAction: 1 heals the party (lines 13 and 14, a fade, the
    heal jingle) - again every time you talk to them; 2 gives TrainerGetPrizeItem's item once
    (line 15, the item, line 16), then says line 16; else the post-battle line."""
    then = {1: ', %s_Heal' % label, 2: ', %s_Prize' % label}.get(action, '')
    if double:
        battle = '\ttrainerbattle_double %s, %s_Intro, %s_Defeat, %s_NotEnough%s\n' % (const, label, label, label, then)
    else:
        battle = '\ttrainerbattle_single %s, %s_Intro, %s_Defeat%s\n' % (const, label, label, then)
    if action == 1:
        return ('%s::\n%s%s_Heal:\n\tmsgbox %s_HealOffer, MSGBOX_DEFAULT\n\tclosemessage\n\tfadescreen FADE_TO_BLACK\n'
                '\tspecial HealPlayerParty\n\tplayfanfare MUS_HEAL\n\twaitfanfare\n\tfadescreen FADE_FROM_BLACK\n'
                '\tmsgbox %s_Healed, MSGBOX_AUTOCLOSE\n\tend\n\n' % (label, battle, label, label, label))
    if action == 2:
        return ('%s::\n%s\tmsgbox %s_After, MSGBOX_AUTOCLOSE\n\tend\n\n'
                '%s_Prize:\n\tmsgbox %s_PrizeOffer, MSGBOX_DEFAULT\n\tgiveitem %s\n'
                '\tmsgbox %s_After, MSGBOX_AUTOCLOSE\n\tend\n\n' % (label, battle, label, label, label, prize, label))
    return '%s::\n%s\tmsgbox %s_Post, MSGBOX_AUTOCLOSE\n\tend\n\n' % (label, battle, label)


def field_texts(label, t, action, post):
    """[(label, text)] of the post-battle heal / prize lines (Black's message types 13-16)."""
    if action == 1:
        return [(label + '_HealOffer', t.get(13) or post), (label + '_Healed', t.get(14) or post)]
    if action == 2:
        return [(label + '_PrizeOffer', t.get(15) or post), (label + '_After', t.get(16) or post)]
    return []


def trainer_script(gm, label, tid, people):
    """A BW trainer NPC (script 3000 + trainer id) -> trainerbattle with BW's lines."""
    t = people.texts.get(tid, {})
    intro, defeat, post = (t.get(0) or t.get(3)), (t.get(1) or t.get(4)), (t.get(2) or t.get(5))
    const = people.trainers[tid]
    action, prize = people.field.get(tid, (0, None))
    gm.script_text.append(trainer_battle_script(label, const, people.btypes.get(tid) in (1, 2), action, prize))
    text_block(gm, label + '_Intro', intro)
    text_block(gm, label + '_Defeat', defeat)
    text_block(gm, label + '_Post', post or defeat)
    for lab, codes in field_texts(label, t, action, post or defeat):
        text_block(gm, lab, codes)
    if people.btypes.get(tid) in (1, 2):
        gm.script_text.append('%s_NotEnough:\n\t.string "You need two Pokémon to battle us!$"\n\n' % label)


def trainer_of_script(scrid):
    """Black's trainer scripts: 3000 + id, and 5000 + id for the second NPC of a pair (0x0215a460)."""
    return scrid - 3000 if scrid < 5000 else scrid - 5000


class ScriptSink:
    def __init__(self):
        self.script_text = []


TABLE_TRAINERS_INC = 'data/scripts/unova_bw_table_trainers.inc'


def write_table_trainers(rom, people):
    """Our trainer scripts for every trainer of Black's trainer table (archive 209 file 0): 0x1F3,
    0x1F6 and 0x1F7 give NPCs these trainers' scripts (3000 + id / 5000 + id: the same battle) at
    run time; src/bw_script.c finds them in gBwTableTrainerScripts by Black's trainer id."""
    sink = ScriptSink()
    ids = sorted({row[3] for row in bw_tables.trainer_table(rom)} & set(people.trainers))
    for tid in ids:
        trainer_script(sink, 'UnovaBwTableTrainer_%d' % tid, tid, people)
    out = ['@ Generated by tools/pokemon_world/import_bw.py: the trainers of Black\'s trainer table (archive 209).\n',
           ''.join(sink.script_text),
           '\t.align 2\ngBwTableTrainerScripts::\n']
    out += ['\t.2byte %d, 0\n\t.4byte UnovaBwTableTrainer_%d\n' % (tid, tid) for tid in ids]
    out.append('gBwTableTrainerScriptCount::\n\t.4byte %d\n' % len(ids))
    with open(TABLE_TRAINERS_INC, 'w', encoding='utf-8') as f:
        f.write(''.join(out))


def item_ball(gm, label, scrid, people):
    """BW's item balls (scripts 7000+: var 0x800C = item, 0x800D = how many) -> finditem."""
    k = scrid - 7000
    if k >= len(people.ball_entries):
        return False
    vals = {a[0]: a[1] for op, a in scripts.walk(people.balls, people.ball_entries[k], 8) if op == 0x28}
    item = people.item_of(vals.get(0x800C, 0))
    if not item:
        return False
    gm.script_text.append('%s::\n\tfinditem %s, %d\n\tend\n\n' % (label, item, max(1, vals.get(0x800D, 1))))
    return True


def hidden_item(scrid, people):
    """BW's hidden items (scripts 8000+: var 0x8000 = item, 0x8001 = how many, 0x8002 = its flag)."""
    k = scrid - 8000
    if k >= len(people.hidden_entries):
        return None
    vals = {a[0]: a[1] for op, a in scripts.walk(people.hidden, people.hidden_entries[k], 8) if op == 0x2A}
    item = people.item_of(vals.get(0x8000, 0))
    flag = vals.get(0x8002, 0)
    base, n = (B2_HIDDEN_FLAG_BASE, 0x100) if bw_game.is_b2() else (BW_HIDDEN_FLAG_BASE, 0x200)
    if not item or not base <= flag < base + n:
        return None
    return item, min(127, max(1, vals.get(0x8001, 1))), flag


def add_people(rom, zones, by_zone, people):
    """BW's NPCs and signs (zone entities, a/1/2/5) -> object events and bg events, with what they say."""
    stats = {'npcs': 0, 'hidden': 0, 'signs': 0, 'triggers': 0, 'trainers': 0, 'items': 0, 'hidden_items': 0, 'rail': 0}
    objs = set()
    per_zone = {}
    for z in zones:
        e = rom.narc('a/1/2/5')[z.entities]
        nf, nn = e[4], e[5]
        furn = [e[8 + 0x14 * i:8 + 0x14 * (i + 1)] for i in range(nf)]
        npcs = [e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)] for i in range(nn)]
        per_zone[z.id] = (furn, npcs)
        for r in npcs:
            objs.add(u16(r, 2))
        # Black's NPC list in file order (0x1EC / 0x1F3 / 0x1F6 / 0x1F7 index it): uid, rail NPCs marked
        z.npc_uids = [u16(r, 0) | (0x8000 if u32(r, 0x18) else 0) for r in npcs]
        z.bg_count = nf
    objs |= scripts.actor_new_objs(rom)      # characters cutscenes bring in
    if not bw_game.is_b2():   # Black 2's trainer table: not converted yet
        objs |= {row[2] for row in bw_tables.trainer_table(rom)}   # the looks 0x1F7 gives the trainer table's NPCs
    gfx = sprites.write(rom, objs)
    with bw_game.open_out('src/data/bw_obj_gfx.h', 'w') as f:  # for ActorNew (src/bw_script.c)
        f.write('// Generated by tools/pokemon_world/import_bw.py: BW objCode -> our object graphics.\n'
                'static const u16 sBwObjGfx[][2] =\n{\n'
                + ''.join('    {%d, %s},\n' % (o, g) for o, g in sorted(gfx.items()) if 'GFX_VAR_' not in g) + '};\n')
    # flags BW's scripts clear somewhere: characters with one of these as their spawn flag show up
    # later in the story, so they start hidden (src/bw_script.c sets these the first time you enter Unova)
    cleared = scripts.flags_cleared(rom)
    rail_of = bw_rails.zone_rails(rom)
    matrix_zones = {}
    zone_of = {z.id: z for z in zones}
    for z in zones:
        matrix_zones.setdefault(z.matrix, []).append(z.id)
    later = set()
    npc_moves = []           # src/data/bw_npc_moves.h (bw/movecodes.py): the NPCs src/bw_npc.c moves
    for z in zones:
        furn, npcs = per_zone[z.id]
        maps = by_zone[z.id]

        def find(tx, ty):
            for gm in maps:
                if gm.contains(tx, ty):
                    return gm
            return None

        def near(tx, ty):
            # Black makes all of a zone's actors when the zone loads, wherever they stand
            # (0x0216ceac), and deletes them when you walk into the next zone (0x0216df1c): one in a
            # neighbour zone's cells is seen only from its own zone - ours stands off its map's edge,
            # where it is, on its own zone's nearest map (an object's place is s16, spawned when the
            # camera comes near: our map grid needn't hold it, only Black's matrix)
            if not any((tx // 32, ty // 32) == (cx, cy) for o in matrix_zones.get(z.matrix, ()) if o != z.id
                       for cx, cy, _ in zone_of[o].cells):
                return None
            best = None
            for gm in maps:
                x, y, w, h = gm.rect
                lx, ly = tx - x * 32, ty - y * 32
                d = max(-lx, 0, lx - (w * 32 - 1), -ly, ly - (h * 32 - 1))
                if best is None or d < best[0]:
                    best = (d, gm)
            return best[1] if best else None

        zone_npcs = {}       # uid -> (map, local id, trainer)
        zone_moves = []

        def run(gm, label, scrid):
            if bw_game.is_b2() and (z.id, scrid) in B2_PW_SCRIPTS:   # ours around Black 2's (data/scripts/unova_time_skip.inc)
                gm.script_text.append('%s::\n\tgoto %s\n\tend\n\n' % (label, B2_PW_SCRIPTS[(z.id, scrid)]))
            else:
                gm.script_text.append('%s::\n\tbwscript %d, %d\n\tend\n\n' % (label, z.id, scrid))

        for r in npcs:
            uid, obj, move, evtype, flag, scrid, face = struct.unpack_from('<7H', r, 0)
            if u32(r, 0x18):             # on a rail (BW's free-movement paths): its spot as a tile
                t = bw_rails.tile_of(rail_of[z.id], u16(r, 0x1C), u16(r, 0x1E), s16(r, 0x20)) if z.id in rail_of else None
                if t is None:
                    continue
                gx, gz = t
                # its zone's map even when the rail spot is past our tiles: src/bw_rail.c places it on
                # the rail (the template tile only decides when it comes into view)
                gm = find(gx, gz) or (maps[0] if maps else None)
                stats['rail'] += 1
            else:
                gx, gz = u16(r, 0x1C), u16(r, 0x1E)
                gm = find(gx, gz) or near(gx, gz)
            if gm is None or len(gm.npcs) >= NPC_LIMIT:
                continue
            stats['npcs'] += 1
            if flag:
                stats['hidden'] += 1
                if flag in cleared:
                    later.add(flag)
            lx, ly = gm.local(gx, gz)
            label = '%s_EventScript_Npc%d' % (gm.name, uid)
            sight = 0
            ttype = 'TRAINER_TYPE_NONE'
            if 3000 <= scrid < 7000 and trainer_of_script(scrid) in people.trainers:
                trainer_script(gm, label, trainer_of_script(scrid), people)    # BW's trainer scripts: ours
                # Black's sight by event type (bw/movecodes.py): the way it faces, all four ways, or none
                ttype = bw_movecodes.trainer_type(evtype)
                # param0 = its sight range; 0: Black never sees anyone (0x021ae348), talk to it
                sight = u16(r, 0x0E) if ttype != 'TRAINER_TYPE_NONE' else 0
                stats['trainers'] += 1
            elif 7000 <= scrid < 8000 and item_ball(gm, label, scrid, people):
                stats['items'] += 1
            else:
                run(gm, label, scrid)
            # Black's move code and area (bw/movecodes.py, read from Black's move-code table 0x021d5e04)
            mtype, rx, ry, _ = bw_movecodes.convert(move, face, s16(r, 0x14), s16(r, 0x16))
            if u32(r, 0x18):
                # on a rail: src/bw_rail.c moves it (Black's rail move types 0x45-0x54); our grid
                # movement and trainer sight leave it alone
                mtype = ('MOVEMENT_TYPE_FACE_UP', 'MOVEMENT_TYPE_FACE_DOWN', 'MOVEMENT_TYPE_FACE_LEFT',
                         'MOVEMENT_TYPE_FACE_RIGHT')[face & 3]
                rx = ry = sight = 0
            elif mtype == bw_movecodes.BW_NPC:
                # src/bw_npc.c runs Black's code with the entity's own fields
                zone_moves.append([gm.const, len(gm.npcs) + 1, move, evtype, face & 3, min(255, u16(r, 0x0E)),
                                   min(255, u16(r, 0x10)), max(-1, min(127, s16(r, 0x14))),
                                   max(-1, min(127, s16(r, 0x16))), 0])
            if not u32(r, 0x18):
                zone_npcs[uid] = (gm.const, len(gm.npcs) + 1, trainer_of_script(scrid) if 3000 <= scrid < 7000 else None)
            gm.npcs.append({'graphics_id': gfx.get(obj, 'OBJ_EVENT_GFX_BOY_1'), 'x': lx, 'y': ly,
                            'elevation': 0 if (lx, ly) in gm.elevation else 3,
                            'movement_type': mtype, 'movement_range_x': rx, 'movement_range_y': ry,
                            'trainer_type': ttype if sight else 'TRAINER_TYPE_NONE',
                            'trainer_sight_or_berry_tree_id': str(sight),
                            'script': label, 'flag': '0x%X' % (FLAG_UNOVA_START + flag) if flag else '0'})
            gm.actor_ids.append((uid, len(gm.npcs)))
        for row in zone_moves:
            if row[2] == 50:     # follow: the actor of its own trainer (0x0219bc48, 0x021ae884)
                mine = next((v for v in zone_npcs.values() if v[:2] == (row[0], row[1])), None)
                lead = next((v for v in zone_npcs.values() if mine and mine[2] is not None and v[2] == mine[2]
                             and v[:2] != mine[:2] and v[0] == row[0]), None)
                row[9] = lead[1] if lead else 0
        npc_moves += [tuple(row) for row in zone_moves]
        for i, r in enumerate(furn):
            scrid = u16(r, 0)
            if u16(r, 6):
                continue
            gx, gz = s32(r, 8), s32(r, 12)
            gm = find(gx, gz)
            if gm is None:
                continue
            lx, ly = gm.local(gx, gz)
            if 8000 <= scrid < 9000:
                # Black 2's hidden items: their flags need a block of their own (not converted yet)
                hid = hidden_item(scrid, people)
                if hid:
                    item, qty, bwflag = hid
                    gm.signs.append({'type': 'hidden_item', 'x': lx, 'y': ly, 'elevation': 0, 'item': item,
                                     'flag': ('(FLAG_HIDDEN_ITEMS_START+UNOVA2_HIDDEN_ITEM_ID_BASE+%d)' % (bwflag - B2_HIDDEN_FLAG_BASE)
                                              if bw_game.is_b2() else
                                              '(FLAG_HIDDEN_ITEMS_START+UNOVA_HIDDEN_ITEM_ID_BASE+%d)' % (bwflag - BW_HIDDEN_FLAG_BASE)),
                                     'quantity': qty, 'underfoot': False})
                    gm.bw_bgs[i] = len(gm.signs) - 1     # Black's BG `i` (0x1EA moves it)
                    stats['hidden_items'] += 1
                continue
            label = '%s_EventScript_Sign%d' % (gm.name, i)
            run(gm, label, scrid)
            stats['signs'] += 1
            # Black's interaction field (+4), checked against the player's facing by ov10 0x02162970;
            # its condition (+2) only matters when it is 2 (hidden items), so signs ignore it
            gm.signs.append({'type': 'sign', 'x': lx, 'y': ly, 'elevation': 0,
                             'player_facing_dir': SIGN_FACING.get(u16(r, 4), 'BG_EVENT_PLAYER_FACING_ANY'), 'script': label})
            gm.bw_bgs[i] = len(gm.signs) - 1
        # triggers (ov10 0x021627c8 / 0x02162890): +0 script, +2 value, +4 work, +6 type. A work of 0 means
        # no condition; otherwise the script runs when that work variable equals the value.
        #   type 0: stepping onto it (0x0218a76c -> 0x0218a784 with direction 9 -> type 0).
        #   types 1-4: on it, moving or pressing up/down/left/right (0x0218a7f0, 0x0218a824): not coord
        #     events (those run on any step) but src/data/bw_dir_triggers.h, which src/bw_script.c checks.
        #   type 6: A pressed facing it (0x02189f26), only in the zones of 0x0209dfb8 (245-248, the
        #     Abyssal Ruins): signs here; elsewhere Black never runs them (only ov20's visitor placement
        #     at 0x021d28aa reads them), so they aren't placed.
        # A tile is in it when x0 <= x < x0 + w and z0 <= z < z0 + h (0x02162f0c): w or h 0 is no tile.
        e = rom.narc('a/1/2/5')[z.entities]
        nf, nn, nw, nt = e[4], e[5], e[6], e[7]
        o = 8 + 0x14 * nf + 0x24 * nn + 0x14 * nw
        for i in range(nt):
            r = e[o + 0x16 * i:o + 0x16 * (i + 1)]
            scrid, ref, work, typ, rail = struct.unpack_from('<4Hh', r, 0)
            if rail:
                continue
            if work == 0:
                var = 'TRIGGER_ALWAYS'
            elif 0x4000 <= work < 0x4000 + UNOVA_VARS_COUNT:
                var = '0x%X' % (VAR_UNOVA_START + work - 0x4000)
            else:
                continue
            talk = typ == 6
            if talk and z.id not in TALK_TRIGGER_ZONES:   # (Black 2 has the same four: its inscriptions open each floor)
                continue
            gx, gz, w, h = struct.unpack_from('<hhHH', r, 10)
            label = None
            for yy in range(gz, gz + h):
                for xx in range(gx, gx + w):
                    gm = find(xx, yy)
                    if gm is None:
                        continue
                    if label is None or not label.startswith(gm.name + '_'):
                        label = '%s_EventScript_Trigger%d' % (gm.name, i)
                        if label + '::' not in ''.join(gm.script_text):
                            if talk:
                                cond = '' if var == 'TRIGGER_ALWAYS' else '\tgoto_if_ne %s, %d, %s_No\n' % (var, ref, label)
                                gm.script_text.append('%s::\n%s\tbwscript %d, %d\n%s_No:\n\tend\n\n' % (
                                    label, cond, z.id, scrid, label))
                            else:
                                run(gm, label, scrid)
                    lx, ly = gm.local(xx, yy)
                    if talk:
                        gm.signs.append({'type': 'sign', 'x': lx, 'y': ly, 'elevation': 0,
                                         'player_facing_dir': 'BG_EVENT_PLAYER_FACING_ANY', 'script': label})
                    elif 1 <= typ <= 4:
                        gm.dir_triggers.append((lx, ly, typ, var, ref, label))
                    else:
                        gm.triggers.append({'type': 'trigger', 'x': lx, 'y': ly, 'elevation': 0,
                                            'var': var, 'var_value': str(ref), 'script': label})
                    stats['triggers'] += 1
        # BW's zone init scripts (after the triggers): tag 1 = a per-frame table of (work, value, script),
        # tags 2 and 4 = scripts run when the zone is entered (a door, a script's MapChange: Black's
        # traces run both, e.g. Nuvema's 17 then 13 leaving Bianca's house; the lab's 4 after the
        # MapChangeWarp), tag 3 = when the field is made again on the same zone (back from a battle or
        # an app, or a continued game): Black never runs it on entering - Accumula's and Striaton's
        # Pokémon Centers (398 / 8) run only their tag 4 script through the door and through
        # MapChangeFake - and those scripts start with FieldGetContinueFlag (0x22). Ours: tag 3 on
        # resume, unless the map was just entered (bwscript_reload, src/bw_script.c)
        p0 = 4 + u32(e, 0)
        init, frame = [], []
        q = p0
        while q + 2 <= len(e):
            tag = u16(e, q)
            if tag == 0:
                break
            if tag == 1:
                t = q + 6 + s32(e, q + 2)
                while t + 2 <= len(e) and u16(e, t):
                    frame.append((u16(e, t), u16(e, t + 2), u16(e, t + 4)))
                    t += 6
            else:
                init.append((tag, u16(e, q + 2)))
            q += 6
        for gm in maps:
            for tag, scrid in init:
                if tag == 3:
                    label = '%s_OnReload_%d' % (gm.name, scrid)
                    gm.on_reload.append(label)
                    gm.script_text.append('%s:\n\tbwscript_reload %d, %d\n\treturn\n\n' % (label, z.id, scrid))
                    continue
                label = '%s_OnLoad_%d' % (gm.name, scrid)
                gm.on_load.append(label)
                gm.script_text.append('%s:\n\tbwscript_init %d, %d\n\treturn\n\n' % (label, z.id, scrid))
            for work, value, scrid in frame:
                if 0x4000 <= work < 0x4000 + UNOVA_VARS_COUNT:
                    label = '%s_OnFrame_%d' % (gm.name, scrid)
                    gm.on_frame.append(('0x%X' % (VAR_UNOVA_START + work - 0x4000), value, label))
                    if label + '::' not in ''.join(gm.script_text):
                        run(gm, label, scrid)
    bw_movecodes.write_table(npc_moves)
    # Black's own new-game setup: global script file 866, script 1 (it also adds the 3000 starting money
    # and makes Nuvema the place you return to) sets the story flags and variables a new game starts
    # with - Cheren and Bianca waiting at the lab start visible, the characters of later scenes hidden
    if bw_game.is_b2():   # Black 2's new-game setup (global script file 1242), applied with the time skip
        write_b2_start_flags(rom)
        print('people: %(npcs)d NPCs (%(hidden)d with story flags, %(trainers)d trainers, %(items)d item balls, %(rail)d on rails), %(signs)d signs/objects, %(hidden_items)d hidden items, %(triggers)d trigger tiles' % stats)
        print('%d overworld sprites' % len(gfx))
        return
    init = scripts.walk(rom.narc('a/0/5/7')[NEW_GAME_SCRIPT_FILE],
                        scripts.entries(rom.narc('a/0/5/7')[NEW_GAME_SCRIPT_FILE])[0], 4000)
    start_flags = sorted({a[0] for op, a in init if op == 0x23 and a and a[0] < 0x4000})
    start_vars = [(a[0], a[1]) for op, a in init if op == 0x28 and 0x4000 <= a[0] < 0x8000]
    if len(start_flags) < 100:
        sys.exit('new-game script: only %d flags - not the script it should be' % len(start_flags))
    with bw_game.open_out('src/data/bw_start_flags.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/import_bw.py: what Pokémon Black\'s new-game script (global\n'
                '// script file %d, script 1) sets - applied the first time the player enters Unova.\n' % NEW_GAME_SCRIPT_FILE)
        f.write('static const u16 sBwStartFlags[] = {%s};\n' % ', '.join(str(x) for x in start_flags))
        f.write('static const u16 sBwStartVars[][2] = {%s};\n' % ', '.join('{0x%X, %d}' % v for v in start_vars))
    print('people: %(npcs)d NPCs (%(hidden)d with story flags, %(trainers)d trainers, %(items)d item balls, %(rail)d on rails), %(signs)d signs/objects, %(hidden_items)d hidden items, %(triggers)d trigger tiles' % stats)
    print('%d overworld sprites' % len(gfx))


def chunk_tile_pairs(rom, cid):
    """A chunk's 32x32 (behaviour, flags) tiles, or None when it has no grid."""
    if cid < 0:
        return None
    d = rom.narc('a/0/0/8')[cid]
    if d[:2] not in (b'WB', b'GC'):
        return None
    return bw_ground.merged(*container(d))


def season_tiles(rom, gm, grid):
    """{season 1-3: [(x, y, grid entry)]}: the tiles of gm whose grid entry differs in that season.
    Black swaps chunks by the season (a/0/1/0 condition 0, bw/mapreplace.py: values[season] for the
    chunk values[0], or the whole matrix values[season]); its grid comes with the chunk. Doors, arrows
    and stairs the converter put on a tile stay."""
    z = gm.zone
    swaps = [(kind, vals) for _, mtx, kind, vals in bw_mapreplace.season_entries(rom) if mtx == z.matrix]
    out = {}
    if not swaps:
        return out
    raw = rom.narc('a/0/0/9')[z.matrix]
    mw = u16(raw, 4)
    for season in range(1, 4):
        cell = {}
        for kind, vals in swaps:
            if vals[season] == vals[0]:
                continue
            if kind == 1:
                rep = rom.narc('a/0/0/9')[vals[season]]
                if (u16(rep, 4), u16(rep, 6)) != (u16(raw, 4), u16(raw, 6)):
                    continue
                for cx, cy, cid in z.chunks:
                    nc = struct.unpack_from('<i', rep, 8 + 4 * (cy * mw + cx))[0]
                    if nc != cid:
                        cell[(cx, cy)] = nc
            else:
                for cx, cy, cid in z.chunks:
                    if cid == vals[0]:
                        cell[(cx, cy)] = vals[season]
        tiles = []
        for (cx, cy), nc in sorted(cell.items(), key=lambda kv: (kv[0][1], kv[0][0])):
            if not gm.contains(cx * 32, cy * 32):
                continue
            new = chunk_tile_pairs(rom, nc)
            for yy in range(32):
                for xx in range(32):
                    lx, ly = gm.local(cx * 32 + xx, cy * 32 + yy)
                    if not isinstance(gm.tiles[ly][lx][0], int):
                        continue
                    v = with_elevation(gm, lx, ly, tile_block(*new[yy][xx]) if new else tile_block(0, 0x80))
                    if v != grid[ly][lx]:
                        tiles.append((lx, ly, v))
        if tiles:
            out[season] = tiles
    return out


def write_dir_triggers(maps):
    rows = [(gm.const,) + t for gm in maps for t in gm.dir_triggers]
    with bw_game.open_out('src/data/bw_dir_triggers.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/import_bw.py: Black\'s triggers of types 1-4 (up, down, left,\n'
                '// right), which run while the player is on them moving or pressing that way (src/bw_script.c).\n')
        for s in sorted({r[6] for r in rows}):
            f.write('extern const u8 %s[];\n' % s)
        f.write('static const struct BwDirTrigger { u16 map; u8 x, y, type; u16 var, value; const u8 *script; } sBwDirTriggers[] =\n{\n')
        f.write(''.join('    { %s, %d, %d, %d, %s, %d, %s },\n' % (c, x, y, ty, '0' if v == 'TRIGGER_ALWAYS' else v, val, s)
                        for c, x, y, ty, v, val, s in rows) or '    { 0xFFFF },\n')
        f.write('};\n')
    print('direction triggers: %d tiles' % len(rows))


def write_season_grid(season_grid):
    rows, maps = [], []
    for const, seasons in season_grid:
        for s in sorted(seasons):
            maps.append((const, s, len(rows), len(seasons[s])))
            rows += seasons[s]
    with bw_game.open_out('src/data/bw_season_grid.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/import_bw.py: the map grid tiles Black\'s season swaps change\n'
                '// (a/0/1/0 condition 0; the chunk it draws in that season brings its own grid). Spring is the\n'
                '// maps\' own; src/bw_script.c applies the others when a map loads.\n')
        f.write('static const struct { u16 map; u8 season; u16 first, count; } sBwSeasonGridMaps[] =\n{\n')
        f.write(''.join('    { %s, %d, %d, %d },\n' % m for m in maps) or '    { 0xFFFF, 0, 0, 0 },\n')
        f.write('};\nstatic const u16 sBwSeasonGrid[][3] =\n{\n')
        f.write(''.join('    { %d, %d, 0x%04X },\n' % r for r in rows) or '    { 0, 0, 0 },\n')
        f.write('};\n')
    print('season grid: %d maps x seasons, %d tiles' % (len(maps), len(rows)))


def mapsec_for(z, places, zones_by_id):
    """Map section id and name of a zone: its own place name, or its parent's for interiors without one."""
    name = places[z.place] if z.place < len(places) else ''
    if not name or name.startswith('－'):
        p = zones_by_id.get(z.parent)
        name = places[p.place] if p and p.place < len(places) else 'Unova'
    if '－' in name:
        name = 'Unova'
    sec = 'MAPSEC_UNOVA_' + re.sub(r'[^A-Z0-9]+', '_', name.upper().replace('É', 'E')).strip('_')
    if bw_game.is_b2() and sec not in BLACK_MAPSECS:
        sec = 'MAPSEC_UNOVA2_' + sec[len('MAPSEC_UNOVA_'):]   # a place only Black 2 has
    return sec, name


BLACK_MAPSECS = set()   # Black's Unova map sections (Black 2 uses them for the places both have)


def map_scripts(gm):
    """The map's header: BW's on-load scripts on transition, its per-frame table."""
    out = '%s_MapScripts::\n' % gm.name
    if gm.on_load:
        out += '\tmap_script MAP_SCRIPT_ON_TRANSITION, %s_OnTransition\n' % gm.name
    if gm.on_frame:
        out += '\tmap_script MAP_SCRIPT_ON_FRAME_TABLE, %s_OnFrameTable\n' % gm.name
    if gm.on_reload:
        out += '\tmap_script MAP_SCRIPT_ON_RESUME, %s_OnResume\n' % gm.name
    out += '\t.byte 0\n\n'
    if gm.on_load:
        out += '%s_OnTransition:\n' % gm.name + ''.join('\tcall %s\n' % l for l in gm.on_load) + '\tend\n\n'
    if gm.on_reload:
        out += '%s_OnResume:\n' % gm.name + ''.join('\tcall %s\n' % l for l in gm.on_reload) + '\tend\n\n'
    if gm.on_frame:
        out += '%s_OnFrameTable:\n' % gm.name + ''.join('\tmap_script_2 %s, %d, %s\n' % (v, val, l) for v, val, l in gm.on_frame) + '\t.2byte 0\n\n'
    return out


def warp_indices(maps, warp_event):
    """{id(map): [its warp event index per gm.warps entry, None if left out]}. A warp is left out when
    its destination isn't on our maps (a rail warp, Black's 0xFFFF target) or is itself left out, so
    every dest_warp_id names the event that is really written (coverage.py found 37 off by the gaps)."""
    keep = {(id(gm), k): (tz, tw) in warp_event or k in getattr(gm, 'self_warps', ())
            for gm in maps for k, (_, _, tz, tw) in enumerate(gm.warps)}
    changed = True
    while changed:
        changed = False
        for gm in maps:
            for k, (_, _, tz, tw) in enumerate(gm.warps):
                if keep[(id(gm), k)] and k not in getattr(gm, 'self_warps', ()):
                    dm, dk = warp_event[(tz, tw)]
                    if not keep[(id(dm), dk)]:
                        keep[(id(gm), k)] = False
                        changed = True
    out = {}
    for gm in maps:
        n, idx = 0, []
        for k in range(len(gm.warps)):
            idx.append(n if keep[(id(gm), k)] else None)
            n += keep[(id(gm), k)]
        out[id(gm)] = idx
    return out


def write_game_maps(rom, maps, warp_event, places):
    zones_by_id = {gm.zone.id: gm.zone for gm in maps}
    BLACK_MAPSECS.update(s['id'] for s in json.load(open('src/data/region_map/region_map_sections.json'))['map_sections']
                         if s['id'].startswith('MAPSEC_UNOVA_'))
    layouts = json.load(open('data/layouts/layouts.json'))
    groups = json.load(open('data/maps/map_groups.json'))
    lay_prefix = 'LAYOUT_' + map_const(MAP_PREFIX + 'X')[4:-1]          # LAYOUT_UNOVA_ / LAYOUT_UNOVA2_
    layouts['layouts'] = [l for l in layouts['layouts'] if not l.get('id', '').startswith(lay_prefix)]
    for g in [g for g in groups['group_order'] if g == GROUP_OUTDOORS or re.fullmatch(GROUP_INDOORS.replace('%d', r'\d+'), g)]:
        groups['group_order'].remove(g)
        del groups[g]
    for gm in maps:
        if gm.group not in groups:
            groups['group_order'].append(gm.group)
            groups[gm.group] = []
    # old maps' folders are removed so renamed ones don't linger
    for d in ('data/maps', 'data/layouts'):
        for n in os.listdir(d):
            if n.startswith(MAP_PREFIX) and n not in {gm.name for gm in maps}:
                import shutil
                shutil.rmtree(os.path.join(d, n))
    mapsecs = [('MAPSEC_UNOVA_NUVEMA_TOWN', 'Nuvema Town')]   # first: regions.h's UNOVA_MAPSEC_START
    zone_table = []
    season_grid = []     # (map, {season: [(x, y, grid entry)]}): src/data/bw_season_grid.h
    final_index = warp_indices(maps, warp_event)
    for gm in maps:
        z = gm.zone
        w, h = gm.rect[2] * 32, gm.rect[3] * 32
        grid = []
        for row in gm.tiles:
            out = []
            for lx, t in enumerate(row):
                if t[0] == 'door':
                    v = MT['MB_NON_ANIMATED_DOOR'] | 3 << 12
                elif t[0] == 'arrow':
                    v = MT[ARROW.get(t[1], 'MB_SOUTH_ARROW_WARP')] | 3 << 12
                elif t[0] == 'stairs':
                    v = MT[t[1]] | 3 << 12
                else:
                    v = tile_block(*t)
                out.append(with_elevation(gm, lx, len(grid), v))
            grid.append(out)
        season_grid.append((gm.const, season_tiles(rom, gm, grid)))
        events = []
        gm.warp_final = list(final_index[id(gm)])   # gm.warps[k] -> its index among the map's warp events (None: left out)
        for k, (lx, ly, tz, tw) in enumerate(gm.warps):
            if gm.warp_final[k] is None:
                continue
            dest = (gm, k) if k in getattr(gm, 'self_warps', ()) else warp_event[(tz, tw)]
            # the destination's index among its map's warp events as written (left-out ones don't count)
            events.append({'x': lx, 'y': ly, 'elevation': 0, 'dest_map': dest[0].const,
                           'dest_warp_id': str(final_index[id(dest[0])][dest[1]])})
        os.makedirs('data/layouts/' + gm.name, exist_ok=True)
        with open('data/layouts/%s/map.bin' % gm.name, 'wb') as f:
            f.write(b''.join(struct.pack('<H', v) for row in grid for v in row))
        with open('data/layouts/%s/border.bin' % gm.name, 'wb') as f:
            f.write(struct.pack('<4H', *([MT['MB_NORMAL'] | 1 << 10 | 3 << 12] * 4)))
        lid = 'LAYOUT_' + gm.const[4:]
        layouts['layouts'].append({'id': lid, 'name': gm.name + '_Layout', 'width': w, 'height': h,
                                   'primary_tileset': 'gTileset_Unova3D', 'secondary_tileset': 'gTileset_Unova3D_2',
                                   'border_filepath': 'data/layouts/%s/border.bin' % gm.name,
                                   'blockdata_filepath': 'data/layouts/%s/map.bin' % gm.name})
        sec, secname = mapsec_for(z, places, zones_by_id)
        if sec not in [s for s, _ in mapsecs]:
            mapsecs.append((sec, secname))
        place = secname.lower()
        maptype = ('MAP_TYPE_ROUTE' if 'route' in place else 'MAP_TYPE_CITY' if 'city' in place else 'MAP_TYPE_TOWN') \
            if z.exterior else 'MAP_TYPE_INDOOR'
        music = ZONE_MUSIC.get(z.id) or ('MUS_LITTLEROOT' if maptype in ('MAP_TYPE_TOWN', 'MAP_TYPE_CITY') or not z.exterior else 'MUS_ROUTE101')
        m = {'id': gm.const, 'name': gm.name, 'layout': lid, 'music': music, 'region_map_section': sec,
             'requires_flash': False, 'weather': BW_WEATHER.get(z.weather, 'WEATHER_NONE'), 'map_type': maptype, 'allow_cycling': bool(z.cycling),
             'allow_escaping': bool(z.escape_rope), 'allow_running': True, 'show_map_name': z.exterior,
             'battle_scene': 'MAP_BATTLE_SCENE_NORMAL', 'connections': gm.connections or None,
             'object_events': gm.npcs, 'warp_events': events, 'coord_events': gm.triggers, 'bg_events': gm.signs}
        os.makedirs('data/maps/' + gm.name, exist_ok=True)
        with open('data/maps/%s/map.json' % gm.name, 'w') as f:
            json.dump(m, f, indent=2, ensure_ascii=False); f.write('\n')
        with open('data/maps/%s/scripts.inc' % gm.name, 'w') as f:
            f.write('@ Generated by tools/pokemon_world/import_bw.py from Pokémon Black\'s scripts and text.\n')
            f.write(map_scripts(gm))
            f.write(''.join(gm.script_text))
        groups[gm.group].append(gm.name)
        zone_table.append((gm.const, z.id, z.matrix, gm.rect[0], gm.rect[1]))
    write_season_grid(season_grid)
    write_dir_triggers(maps)
    with open('data/layouts/layouts.json', 'w') as f:
        json.dump(layouts, f, indent=2, ensure_ascii=False); f.write('\n')
    with open('data/maps/map_groups.json', 'w') as f:
        json.dump(groups, f, indent=2, ensure_ascii=False); f.write('\n')

    # place names, in a block at the end (regions.h: UNOVA_MAPSEC_START)
    # Unova's block (regions.h: UNOVA_MAPSEC_START to Galar's): Black's sections, then Black 2's new places
    # (MAPSEC_UNOVA2_*; Black 2 uses Black's own for the places both games have). Kept in place, before Galar's.
    rms = json.load(open('src/data/region_map/region_map_sections.json'))
    secs = rms['map_sections']
    own = 'MAPSEC_UNOVA2_' if bw_game.is_b2() else 'MAPSEC_UNOVA_'
    at = next((i for i, s in enumerate(secs) if s['id'].startswith(('MAPSEC_UNOVA_', 'MAPSEC_UNOVA2_'))), len(secs))
    if bw_game.is_b2():
        at = max([i + 1 for i, s in enumerate(secs) if s['id'].startswith('MAPSEC_UNOVA_')] or [at])
    kept = [s for s in secs if not s['id'].startswith(own) and s['id'] != 'MAPSEC_NUVEMA_TOWN']
    at -= sum(1 for s in secs[:at] if s['id'].startswith(own) or s['id'] == 'MAPSEC_NUVEMA_TOWN')
    black = {s['id'] for s in kept if s['id'].startswith('MAPSEC_UNOVA_')}
    new = [{'id': sec, 'name': name.upper().replace('É', 'é')} for sec, name in mapsecs   # like POKéMON
           if not (bw_game.is_b2() and sec in black)]
    rms['map_sections'] = kept[:at] + new + kept[at:]
    with open('src/data/region_map/region_map_sections.json', 'w', encoding='utf-8') as f:
        json.dump(rms, f, indent=2, ensure_ascii=False); f.write('\n')

    with bw_game.open_out('src/data/unova_zones.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/import_bw.py: the BW zone each Unova map shows in 3D,\n'
                '// its BW map matrix and where the map\'s top-left chunk is in that matrix.\n')
        f.write('static const struct { u16 map; u16 zone; u16 matrix; u8 chunkX; u8 chunkY; } sUnovaZones[] =\n{\n')
        for mc, zid, mx, cx, cy in zone_table:
            f.write('    { %s, %d, %d, %d, %d },\n' % (mc, zid, mx, cx, cy))
        f.write('};\n')
        f.write('#define UNOVA_MAPSEC_FIRST %s\n' % mapsecs[0][0])
    write_zone_events(maps)

    es = open('data/event_scripts.s').read()
    inc = '\t.include "%s"\n' % TABLE_TRAINERS_INC
    inc += ''.join('\t.include "data/maps/%s/scripts.inc"\n' % gm.name for gm in maps)
    if bw_game.is_b2():
        # Black 2's maps: a block of their own after Black's
        inc = ''.join('\t.include "data/maps/%s/scripts.inc"\n' % gm.name for gm in maps)
        marker, endm = '@ Pokémon World: later Unova, Black 2 (tools/pokemon_world/import_bw.py)\n', '@ end of later Unova\n'
        if marker not in es:
            at = es.index('@ end of Unova\n') + len('@ end of Unova\n')
            es = es[:at] + marker + endm + es[at:]
    else:
        marker, endm = '@ Pokémon World: Unova (tools/pokemon_world/import_bw.py)\n', '@ end of Unova\n'
    start = es.index(marker)
    end = es.index(endm, start) + len(endm)
    es = es[:start] + marker + inc + endm + es[end:]
    with open('data/event_scripts.s', 'w') as f:
        f.write(es)


def write_zone_events(maps):
    """src/data/bw_zone_events.h: Black's NPC / warp / BG lists in Black's own file order, for the
    commands that name an entry by its index (0x1EA, 0x1EB, 0x1EC, 0x1F3, 0x1F6, 0x1F7)."""
    c = ['// Generated by tools/pokemon_world/import_bw.py - edit that script, not this file.\n',
         '// Black\'s zone event lists in Black\'s file order (a/1/2/5), for the commands that name an entry by\n'
         '// its index: NPCs (0x1EC, 0x1F3, 0x1F6, 0x1F7), warps (0x1EB), BGs / signs (0x1EA).\n\n',
         '#define BW_NPC_ON_RAIL 0x8000   // a rail NPC (0x1EC leaves those alone)\n',
         'struct BwZoneNpcs { u16 zone; u8 count; const u16 *uid; };   // index -> uid (| BW_NPC_ON_RAIL)\n',
         '// per map: Black\'s warp index -> {our first warp event, how many (one per tile), x and y (s8) of\n'
         '// the first one from the warp\'s origin tile}, 0xFF = none here; BG index -> our bg event, 0xFF = none\n',
         'struct BwMapEvents { u16 map; u8 warpCount, bgCount; const u8 (*warp)[4]; const u8 *bg; };\n\n']
    zones = []
    for gm in maps:
        if gm.zone not in zones:
            zones.append(gm.zone)
    for z in zones:
        if z.npc_uids:
            c.append('static const u16 sBwZoneNpcs_%d[] = {%s};\n' % (z.id, ', '.join('0x%X' % u for u in z.npc_uids)))
    c.append('\nstatic const struct BwZoneNpcs sBwZoneNpcs[] =\n{\n')
    for z in zones:
        if z.npc_uids:
            c.append('    { %d, %d, sBwZoneNpcs_%d },\n' % (z.id, len(z.npc_uids), z.id))
    if not any(z.npc_uids for z in zones):
        c.append('    { 0xFFFF, 0, NULL },\n')
    c.append('};\n\n')
    rows = []
    for gm in maps:
        z = gm.zone
        warps = []
        for wi in range(z.warp_count):
            (ox, oy), ks = gm.bw_warps.get(wi, ((0, 0), []))
            fin = [gm.warp_final[k] for k in ks if gm.warp_final[k] is not None]
            if not fin:
                warps.append((0xFF, 0, 0, 0))
                continue
            if fin != list(range(fin[0], fin[0] + len(fin))):
                sys.exit('%s: Black warp %d is not consecutive warp events: %s' % (gm.name, wi, fin))
            fx, fy = gm.warps[ks[[gm.warp_final[k] for k in ks].index(fin[0])]][:2]
            warps.append((fin[0], len(fin), (fx - ox) & 0xFF, (fy - oy) & 0xFF))
        bgs = [gm.bw_bgs.get(i, 0xFF) for i in range(z.bg_count)]
        if any(w[0] != 0xFF for w in warps):
            c.append('static const u8 sBwWarps_%s[][4] = {%s};\n' % (gm.name, ', '.join('{%d, %d, %d, %d}' % w for w in warps)))
        if any(b != 0xFF for b in bgs):
            c.append('static const u8 sBwBgs_%s[] = {%s};\n' % (gm.name, ', '.join(str(b) for b in bgs)))
        if any(w[0] != 0xFF for w in warps) or any(b != 0xFF for b in bgs):
            rows.append('    { %s, %d, %d, %s, %s },\n' % (
                gm.const, len(warps), len(bgs),
                'sBwWarps_' + gm.name if any(w[0] != 0xFF for w in warps) else 'NULL',
                'sBwBgs_' + gm.name if any(b != 0xFF for b in bgs) else 'NULL'))
    c.append('\nstatic const struct BwMapEvents sBwMapEvents[] =\n{\n' + (''.join(rows) or '    { 0xFFFF },\n') + '};\n')
    with bw_game.open_out('src/data/bw_zone_events.h', 'w', encoding='utf-8') as f:
        f.write(''.join(c))


if __name__ == '__main__':
    main()
