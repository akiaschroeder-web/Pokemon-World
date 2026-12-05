#!/usr/bin/env python3
"""Pokémon World: how much of Pokémon Black the repository has converted, checked against the ROM.

    PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/coverage.py "path/to/Pokemon - Black Version.nds"

Reads Black's own data (the same files import_bw.py converts) and compares it, item by item, with what
the converter wrote into the repository (data/maps/Unova_*, src/data/bw_*.h, src/data/wild_encounters.json,
data/unova_bw.s, src/data/trainers_unova.party, ...). It doesn't run the converter: it reads its output.
Writes docs/unova/bw_coverage.md: per category Black's count, what is converted exactly, what differs
and what is missing, then every difference and gap with its reason.

Nothing here decides what Black does: where Black's behaviour was read from its code the address is
in the converter (or in bw/movecodes.py, the map-replace notes below); the rest is a data comparison.
"""

import collections
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import import_bw as I            # noqa: E402  (Rom, Zone, text, entity layout, naming)
import scripts                   # noqa: E402
import encounters                # noqa: E402
import vmdata                    # noqa: E402
import movecodes                 # noqa: E402
import rails as bw_rails         # noqa: E402
import music as bw_music         # noqa: E402
import trainers as bw_trainers   # noqa: E402

OUT = 'docs/unova/bw_coverage.md'
TM_MOVES_FIRST = (468, 337, 473, 347)     # TM01-04 in Black (Hone Claws, Dragon Claw, Psyshock, Calm Mind)
TM_ITEMS = list(range(328, 420)) + list(range(420, 426)) + [618, 619, 620]   # TM01-92, HM01-06, TM93-95
ENC_METHODS = ['grass', 'dark grass', 'shaking grass / dust / shadows', 'surfing', 'rippling water (surf)',
               'fishing', 'rippling water (fishing)']
OUR_ENC = {0: 'land_mons', 3: 'water_mons', 5: 'fishing_mons'}
ENC_SLOT0 = [0, 12, 24, 36, 41, 46, 51]        # each method's first slot in bw_wild.h's 56
# what src/wild_encounter.c must have for each method (Black's step check, phenomena, its one rod)
_STEP, _PHEN, _FISH = {'BwWild_StepEncounter', 'BwRateCheck'}, {'BwPhen_TrySpawn', 'BwPhen_StepOn'}, {'BwWild_FishingBite'}
ENC_CODE = [_STEP, _STEP, _PHEN, _STEP, _PHEN, _FISH, _FISH | _PHEN]


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def s16(b, o): return struct.unpack_from('<h', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]
def s32(b, o): return struct.unpack_from('<i', b, o)[0]


class Cat:
    """One category: Black's count, exact, differing, missing, and the lines that explain them."""
    def __init__(self, name):
        self.name, self.black, self.ok, self.diff, self.miss = name, 0, 0, 0, 0
        self.lines = collections.OrderedDict()   # reason -> [items]

    def add(self, ok=None, diff=None, miss=None, item=''):
        self.black += 1
        if diff is None and miss is None:
            self.ok += 1
        elif miss is not None:
            self.miss += 1
            self.lines.setdefault('missing: ' + miss, []).append(item)
        else:
            self.diff += 1
            self.lines.setdefault('differs: ' + diff, []).append(item)


CATS = collections.OrderedDict()


def cat(name):
    if name not in CATS:
        CATS[name] = Cat(name)
    return CATS[name]


# --- the repository's side ---

class Repo:
    def __init__(self):
        self.maps = {}                     # map const -> map.json
        self.map_dir = {}                  # const -> dir name
        for d in sorted(os.listdir('data/maps')):
            if d.startswith('Unova_'):
                j = json.load(open('data/maps/%s/map.json' % d, encoding='utf-8'))
                self.maps[j['id']] = j
                self.map_dir[j['id']] = d
        self.labels = {}                   # script label -> its first lines
        for c, d in self.map_dir.items():
            txt = open('data/maps/%s/scripts.inc' % d, encoding='utf-8').read()
            for m in re.finditer(r'^(\w+)::?\n((?:\t.*\n)+)', txt, re.M):
                self.labels[m.group(1)] = m.group(2)
        self.map_text = {c: open('data/maps/%s/scripts.inc' % d, encoding='utf-8').read() for c, d in self.map_dir.items()}
        # Black's battle backgrounds (bw/battlebg.py): each zone's background type, and the models
        self.battle_bg = None
        if os.path.exists('src/data/bw_battle_bg.h') and os.path.exists('graphics/unova/battle/battle.json'):
            bh = open('src/data/bw_battle_bg.h', encoding='utf-8').read()
            body = bh.split('sBwZoneBattleBg[')[1].split('{', 1)[1].split('};')[0]
            self.battle_bg = [int(v) for v in re.findall(r'\d+', body)]
            self.battle_field = [[int(v) for v in r.split(',')] for r in
                                 re.findall(r'\{([\d, ]+)\}', bh.split('sBwBattleField[')[1].split('};')[0])]
            self.battle_json = json.load(open('graphics/unova/battle/battle.json'))
        vm = open('src/data/bw_vm_tables.h', encoding='utf-8').read()
        self.vm = vm
        self.zones = {int(z): (int(s), int(t)) for z, s, t in re.findall(r'\[(\d+)\] = \{ (\d+), (\d+) \},', vm.split('sBwZones[]')[1].split('};')[0])}
        self.script_files = {int(n): int(l) for n, l in re.findall(r'\[(\d+)\] = \{ gBwScript_\d+, (\d+) \}', vm)}
        self.text_files = set(int(n) for n in re.findall(r'\[(\d+)\] = \{ gBwTextTable_\d+,', vm))
        self.zone_maps = [(int(z), m, int(x), int(y), int(w), int(h)) for z, m, x, y, w, h in
                          re.findall(r'\{ (\d+), (MAP_\w+), (\d+), (\d+), (\d+), (\d+) \}', vm.split('sBwZoneMaps[]')[1].split('};')[0])]
        self.ranges = [tuple(map(int, r)) for r in re.findall(r'\{ (\d+), (\d+), (\d+), (\d+) \}', vm.split('sBwGlobalRanges[]')[1].split('};')[0])]
        self.items = {int(i): c for i, c in re.findall(r'\[(\d+)\] = (ITEM_\w+),', vm.split('sBwItems[]')[1].split('};')[0])}
        shops = vm.split('sBwShops[] =')[1].split('};')[0]
        self.shop_flat = re.findall(r'(ITEM_\w+)', shops)
        self.shop_offs = [int(x) for x in re.search(r'sBwShopOffsets\[\] = \{([^}]*)\}', vm).group(1).split(',')]
        self.actors = {}                   # map const -> {uid: local id}
        names = {d: c for c, d in self.map_dir.items()}
        for name, body in re.findall(r'sBwActors_(\w+)\[\]\[2\] = \{(.*?)\};', vm):
            self.actors[names.get(name)] = {int(u): int(l) for u, l in re.findall(r'\{(\d+), (\d+)\}', body)}
        asm = open('data/unova_bw.s', encoding='utf-8').read()
        self.text_counts = {int(n): int(c) for n, c in re.findall(r'gBwTextCount_(\d+):\n\t\.4byte (\d+)', asm)}
        self.call_counts = {int(n): int(c) for n, c in re.findall(r'gBwCallCount_(\d+):\n\t\.4byte (\d+)', asm)}
        # src/bw_npc.c's table (bw/movecodes.py): (map const, local id) -> Black's fields
        self.npc_moves = {}
        if os.path.exists('src/data/bw_npc_moves.h'):
            for row in re.findall(r'\{(MAP_\w+), (\d+), ([-\d, ]+)\}', open('src/data/bw_npc_moves.h').read()):
                self.npc_moves[(row[0], int(row[1]))] = tuple(int(v) for v in row[2].split(','))
        self.objgfx = {int(o): g for o, g in re.findall(r'\{(\d+), (OBJ_EVENT_GFX_\w+)\}', open('src/data/bw_obj_gfx.h').read())}
        self.songs = {int(i): s for i, s in re.findall(r'\{(\d+), (MUS_\w+)\}', open('src/data/bw_songs.h').read())}
        self.season_music = [tuple(r) for r in re.findall(r'\{(MUS_\w+), (MUS_\w+), (MUS_\w+), (MUS_\w+)\}',
                                                            open('src/data/bw_season_music.h').read())]
        self.map_replace = [tuple(map(int, r)) for r in re.findall(r'\{ (\d+), (\d+), (\d+) \}', open('src/data/bw_map_replace.h').read())]
        # Black's own tables as src/wild_encounter.c runs them (bw/encounters.py)
        self.bw_wild = {}
        if os.path.exists(encounters.HEADER):
            for mc, season, cls, rates, slots in re.findall(
                    r'\{(MAP_\w+), 0x([0-9A-F]+), (\d+), \{([\d, ]+)\},\s*\{(.*?)\}\},\n', open(encounters.HEADER).read()):
                self.bw_wild[(mc, int(season, 16))] = {
                    'class': int(cls), 'rates': [int(v) for v in rates.split(',')],
                    'slots': [(sp, int(lo), int(hi)) for sp, lo, hi in re.findall(r'\{(\w+), (\d+), (\d+)\}', slots)]}
        wc = open('src/wild_encounter.c', encoding='utf-8').read()
        self.wild_code = set(re.findall(r'\b(Bw\w+)\(', wc))
        wild = json.load(open('src/data/wild_encounters.json', encoding='utf-8'))
        g = next(g for g in wild['wild_encounter_groups'] if g['label'] == 'gWildMonHeaders')
        self.wild = collections.defaultdict(list)
        for e in g['encounters']:
            if e['map'].startswith('MAP_UNOVA_'):
                self.wild[e['map']].append(e)
        self.heals = json.load(open('src/data/heal_locations.json'))['heal_locations']
        self.mapsecs = {s['id']: s.get('name', '') for s in json.load(open('src/data/region_map/region_map_sections.json', encoding='utf-8'))['map_sections']}
        self.party = parse_party('src/data/trainers_unova.party')
        self.zones_json = json.load(open('graphics/unova/zones.json', encoding='utf-8'))

    def matrix(self, mid):
        p = 'graphics/unova/matrices/m%d.json' % mid
        return json.load(open(p)) if os.path.exists(p) else None


def parse_party(path):
    out = {}
    if not os.path.exists(path):
        return out
    txt = open(path, encoding='utf-8').read()
    for block in re.split(r'^=== ', txt, flags=re.M)[1:]:
        head, _, body = block.partition(' ===\n')
        info, mons = {}, []
        parts = re.split(r'\n\n+', body.strip())
        for line in parts[0].splitlines():
            k, _, v = line.partition(': ')
            info[k] = v
        for p in parts[1:]:
            ls = p.splitlines()
            if not ls:
                continue
            m = re.match(r'(SPECIES_\w+)(?: \(([MF])\))?(?: @ (ITEM_\w+))?', ls[0])
            if not m:
                continue
            mon = {'species': m.group(1), 'gender': m.group(2), 'item': m.group(3), 'moves': []}
            for l in ls[1:]:
                if l.startswith('Level: '):
                    mon['level'] = int(l[7:])
                elif l.startswith('- '):
                    mon['moves'].append(l[2:])
                elif l.startswith('IVs: '):
                    mon['iv'] = int(l[5:].split()[0])
            mons.append(mon)
        info['mons'] = mons
        out[head.strip()] = info
    return out


# --- Black's side ---

def entities(rom, z):
    e = rom.narc('a/1/2/5')[z.entities]
    nf, nn, nw, nt = e[4], e[5], e[6], e[7]
    furn = [e[8 + 0x14 * i:8 + 0x14 * (i + 1)] for i in range(nf)]
    o = 8 + 0x14 * nf
    npcs = [e[o + 0x24 * i:o + 0x24 * (i + 1)] for i in range(nn)]
    o += 0x24 * nn
    warps = [e[o + 0x14 * i:o + 0x14 * (i + 1)] for i in range(nw)]
    o += 0x14 * nw
    trig = [e[o + 0x16 * i:o + 0x16 * (i + 1)] for i in range(nt)]
    init, frame = [], []
    q = 4 + u32(e, 0)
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
    return furn, npcs, warps, trig, init, frame


def warp_tiles(r):
    if u16(r, 6):
        return None
    x, z, w, h = s16(r, 8), s16(r, 12), s16(r, 14), s16(r, 16)
    return [(x // 16 + i, z // 16 + j) for j in range(max(h, 1)) for i in range(max(w, 1))]


class Ctx:
    def __init__(self, rom, repo):
        self.rom, self.repo = rom, repo
        nz = len(rom.narc('a/0/1/2')[0]) // 0x30
        self.zones = [I.Zone(rom, z) for z in range(nz)]
        self.places = [I.text_plain(s) for s in I.decode_text(rom.narc('a/0/0/2')[I.PLACE_NAMES])]
        self.maps_of = collections.defaultdict(list)          # zone -> [(const, x, y, w, h)]
        for z, m, x, y, w, h in repo.zone_maps:
            self.maps_of[z].append((m, x, y, w, h))
        self.rail_of = bw_rails.zone_rails(rom)
        self.seq_names = bw_music.names(rom.rom)
        self.hdr = rom.narc('a/0/1/2')[0]

    def find_map(self, zid, tx, ty, matrix_wide=False):
        cands = self.maps_of.get(zid, [])
        if matrix_wide:
            mtx = self.zones[zid].matrix
            cands = cands + [m for z in self.zones if z.matrix == mtx and z.id != zid for m in self.maps_of.get(z.id, [])]
        for m, x, y, w, h in cands:
            if x <= tx < x + w and y <= ty < y + h:
                return m, tx - x, ty - y
        return None

    def rail_entry(self, kind, zid, index):
        """Is Black's rail entity in src/data/bw_rails.h (kind Warps / Bgs / Triggers / Npcs)?"""
        if not hasattr(self, '_rail_tab'):
            import re
            self._rail_tab = set()
            try:
                src = open('src/data/bw_rails.h', encoding='utf-8').read()
            except OSError:
                src = ''
            for k, z, body in re.findall(r'sBwRail(Warps|Bgs|Triggers|Npcs)_Z(\d+)\[\] = \{(.*)\};', src):
                for m in re.finditer(r'\{(\d+),', body):
                    if body.strip() != '{0}':
                        self._rail_tab.add((k, int(z), int(m.group(1))))
        return (kind, zid, index) in self._rail_tab

    def rail_warp_square(self, zid, r):
        """Where the importer puts a rail warp's event (import_bw.py: the rail spot's tile, clamped
        onto the zone's map): (map, x, y), or None."""
        if zid not in self.rail_of or not self.maps_of.get(zid):
            return None
        t = bw_rails.tile_of(self.rail_of[zid], u16(r, 8), u16(r, 10), s16(r, 12))
        if t is None:
            return None
        w = self.find_map(zid, *t)
        if w:
            return w
        m, x, y, mw, mh = self.maps_of[zid][0]
        return m, max(0, min(mw - 1, t[0] - x)), max(0, min(mh - 1, t[1] - y))

    def place(self, z):
        return self.places[z.place] if z.place < len(self.places) else ''


def label_body(repo, label):
    return repo.labels.get(label, '')


def expect_script(ctx, z, scrid, body):
    """Is a converted object/sign script the right one for BW script scrid of zone z?"""
    m = re.search(r'bwscript (\d+), (\d+)', body)
    if m:
        return int(m.group(1)) == z.id and int(m.group(2)) == scrid
    if 3000 <= scrid < 7000 and 'trainerbattle' in body:
        return True
    if 7000 <= scrid < 8000 and 'finditem' in body:
        return True
    return False


# --- per zone ---

def check_zone(ctx, z):
    rom, repo = ctx.rom, ctx.repo
    name = '%d %s' % (z.id, ctx.place(z) or '?')
    maps = ctx.maps_of.get(z.id, [])

    # map and geometry
    if not z.chunks:
        cat('zones: map').add(miss='its matrix has no cell for this zone (Black loads only cells whose '
                              'zone layer is the zone), so Black never shows a map for it', item=name)
    elif not maps:
        cat('zones: map').add(miss='no map', item=name)
    else:
        covered = all(any(x <= cx * 32 < x + w and y <= cy * 32 < y + h for _, x, y, w, h in maps) for cx, cy, _ in z.chunks)
        missing_dirs = [m for m, *_ in maps if m not in repo.maps]
        if missing_dirs:
            cat('zones: map').add(miss='map folder missing: ' + ', '.join(missing_dirs), item=name)
        elif not covered:
            cat('zones: map').add(diff='a chunk lies outside every map rectangle', item=name)
        else:
            cat('zones: map').add(item=name)
    mtx = repo.matrix(z.matrix)
    for cx, cy, cid in z.chunks:
        c = cat('zones: 3D chunks (model, buildings, textures per season)')
        cname = 'c%da%d' % (cid, z.area)
        it = '%s chunk %d at (%d,%d)' % (name, cid, cx, cy)
        if not os.path.exists('graphics/unova/chunks/%s.bin' % cname):
            c.add(miss='chunk model not converted', item=it)
            continue
        if not mtx or mtx['cells'][cy * mtx['width'] + cx] != cname:
            c.add(diff='matrix m%d cell holds another chunk' % z.matrix, item=it)
            continue
        info = json.load(open('graphics/unova/chunks/%s.json' % cname))
        want = ['map%d' % z.texture_set(rom, s) for s in range(4)]
        if info.get('mapTextures') != want:
            c.add(diff='season texture sets differ', item=it)
        else:
            c.add(item=it)
    if z.chunks:
        c = cat('zones: camera')
        if str(z.id) in repo.zones_json and repo.zones_json[str(z.id)].get('camera'):
            c.add(item=name)
        else:
            c.add(miss='no camera', item=name)

    # scripts and text
    c = cat('zones: scripts + text files in the VM tables')
    files = rom.narc('a/0/5/7')
    texts = rom.narc('a/0/0/3')
    if not z.chunks:
        pass
    elif repo.zones.get(z.id) != (z.scripts, z.text):
        c.add(miss='sBwZones entry missing or wrong (%s, want %s)' % (repo.zones.get(z.id), (z.scripts, z.text)), item=name)
    else:
        bad = []
        for n in (z.scripts, z.init_scripts):
            p = 'data/unova/scripts/%d.bin' % n
            if not os.path.exists(p) or open(p, 'rb').read() != files[n]:
                bad.append('script file %d' % n)
        if repo.text_counts.get(z.text) != len(I.decode_text(texts[z.text])):
            bad.append('text file %d' % z.text)
        if bad:
            c.add(diff=', '.join(bad) + ' not as in Black', item=name)
        else:
            c.add(item=name)

    if not z.chunks:
        return
    furn, npcs, warps, trig, init, frame = entities(rom, z)

    # NPCs
    for r in npcs:
        uid, obj, move, evtype, flag, scrid, face = struct.unpack_from('<7H', r, 0)
        area_w, area_h = s16(r, 0x14), s16(r, 0x16)
        it = '%s npc %d (obj %d, script %d)' % (name, uid, obj, scrid)
        if u32(r, 0x18):
            t = bw_rails.tile_of(ctx.rail_of[z.id], u16(r, 0x1C), u16(r, 0x1E), s16(r, 0x20)) if z.id in ctx.rail_of else None
            where = ctx.find_map(z.id, *t) if t else None
            if t and where is None and ctx.maps_of.get(z.id):
                # past our tiles: on the zone's map all the same (import_bw.py), src/bw_rail.c places it
                m0, x0, y0, _, _ = ctx.maps_of[z.id][0]
                where = (m0, t[0] - x0, t[1] - y0)
        else:
            where = ctx.find_map(z.id, u16(r, 0x1C), u16(r, 0x1E))
            if where is None:
                # in a neighbour zone's cells: Black makes a zone's actors wherever they stand
                # (0x0216ceac) and deletes them on walking into the next zone (0x0216df1c); ours
                # stands off its own (nearest) map's edge, where it is
                tx, ty = u16(r, 0x1C), u16(r, 0x1E)
                if ctx.find_map(z.id, tx, ty, matrix_wide=True):
                    cands = [(max(x - tx, 0, tx - (x + w - 1), y - ty, ty - (y + h - 1)), m, tx - x, ty - y)
                             for m, x, y, w, h in ctx.maps_of.get(z.id, [])]
                    if cands:
                        where = min(cands)[1:]
        if where is None:
            if u32(r, 0x18):
                why = 'its rail position is outside our maps'
            elif ctx.find_map(z.id, u16(r, 0x1C), u16(r, 0x1E), matrix_wide=True):
                why = ('it stands in a neighbouring zone\'s cells more than 6 tiles past its own map: our grid '
                       '(the MAP_OFFSET border) can\'t hold it there')
            else:
                why = 'its position is outside our maps'
            cat('npcs: present').add(miss=why, item=it)
            continue
        mc, lx, ly = where
        local = repo.actors.get(mc, {}).get(uid)
        objs = repo.maps.get(mc, {}).get('object_events', [])
        if not local or local > len(objs):
            cat('npcs: present').add(miss='no object event (map full or skipped)', item=it)
            continue
        o = objs[local - 1]
        cat('npcs: present').add(item=it)
        g = repo.objgfx.get(obj)
        c = cat('npcs: sprite')
        if g is None:
            c.add(miss='objCode %d has no converted sprite' % obj, item=it)
        elif o['graphics_id'] != g:
            c.add(diff='graphics %s, want %s' % (o['graphics_id'], g), item=it)
        else:
            c.add(item=it)
        c = cat('npcs: position')
        if (o['x'], o['y']) != (lx, ly):
            c.add(diff='(%d,%d), want (%d,%d)' % (o['x'], o['y'], lx, ly), item=it)
        else:
            c.add(item=it)
        mt, rx, ry, note = movecodes.convert(move, face, area_w, area_h)
        if u32(r, 0x18):
            # on a rail: our grid movement stays off (a facing); src/bw_rail.c runs Black's rail move
            # type 0x45-0x54 from src/data/bw_rails.h
            mt, rx, ry = ('MOVEMENT_TYPE_FACE_UP', 'MOVEMENT_TYPE_FACE_DOWN', 'MOVEMENT_TYPE_FACE_LEFT',
                          'MOVEMENT_TYPE_FACE_RIGHT')[face & 3], 0, 0
            note = None if 0x45 <= move <= 0x54 else 'rail NPC with a non-rail move code %d: stands' % move
        c = cat('npcs: movement type and range')
        got = (o['movement_type'], o.get('movement_range_x', 0), o.get('movement_range_y', 0))
        if got != (mt, rx, ry):
            c.add(diff='%s %d/%d, want %s %d/%d (Black code %d, area %d/%d)' % (got + (mt, rx, ry, move, area_w, area_h)),
                  item=it)
        elif note:
            c.add(diff=note, item='%s (code %d)' % (it, move))
        elif mt == movecodes.BW_NPC:
            want = (move, evtype, face & 3, min(255, u16(r, 0x0E)), min(255, u16(r, 0x10)),
                    max(-1, min(127, area_w)), max(-1, min(127, area_h)))
            got = repo.npc_moves.get((mc, local))
            if not got or got[:7] != want:
                c.add(diff='src/data/bw_npc_moves.h has %s, want %s' % (got, want), item=it)
            elif move == 50 and not got[7]:
                c.add(diff='code 50 (follow) has no leader of its own trainer on its map', item=it)
            else:
                c.add(item=it)
        else:
            c.add(item=it)
        c = cat('npcs: script')
        if not expect_script(ctx, z, scrid, label_body(repo, o['script'])):
            c.add(diff='script %s does not run BW script %d' % (o['script'], scrid), item=it)
        else:
            c.add(item=it)
        c = cat('npcs: spawn flag')
        want = '0x%X' % (I.FLAG_UNOVA_START + flag) if flag else '0'
        if o['flag'] != want:
            c.add(diff='flag %s, want %s' % (o['flag'], want), item=it)
        else:
            c.add(item=it)
        c = cat('npcs: event type (Black entity field +6)')
        # Black reads it as a sight kind (0x0216e434 -> 0x021ae288) and in the move codes (src/bw_npc.c)
        enote = movecodes.event_type_note(evtype, move)
        want_t = None
        if 3000 <= scrid < 7000 and not u32(r, 0x18) and 'trainerbattle' in label_body(repo, o['script']):
            want_t = movecodes.trainer_type(evtype) if u16(r, 0x0E) else 'TRAINER_TYPE_NONE'   # sight 0: never sees
        if enote:
            c.add(diff=enote, item=it)
        elif want_t and o['trainer_type'] != want_t:
            c.add(diff='trainer type %s, want %s (Black\'s sight kind for event type %d)' % (o['trainer_type'], want_t, evtype),
                  item=it)
        else:
            c.add(item=it)

    # warps
    for wi, r in enumerate(warps):
        tz, tw = u16(r, 0), u16(r, 2)
        it = '%s warp %d -> zone %d warp %d' % (name, wi, tz, tw)
        tiles = warp_tiles(r)
        c = cat('warps: present')
        ours = []
        if tiles is None:
            # on a rail: one event at the rail spot's tile; src/bw_rail.c takes it from the rail
            # (src/data/bw_rails.h holds the rail position)
            sq = ctx.rail_warp_square(z.id, r)
            if sq and sq[0] in repo.maps:
                mc, lx, ly = sq
                ours = [(mc, k, e) for k, e in enumerate(repo.maps[mc]['warp_events']) if (e['x'], e['y']) == (lx, ly)]
            tiles = []
        for tx, ty in tiles:
            w = ctx.find_map(z.id, tx, ty)
            if not w:
                continue
            mc, lx, ly = w
            evs = repo.maps[mc]['warp_events'] if mc in repo.maps else []
            hit = [(mc, k, e) for k, e in enumerate(evs) if abs(e['x'] - lx) + abs(e['y'] - ly) <= 1]
            ours += hit
        if not ours:
            if tz == 0xFFFF:
                why = 'Black\'s target is zone 0xFFFF (what Black does with it not read from its code): not converted'
            elif tz >= len(ctx.zones) or not ctx.zones[tz].chunks:
                why = 'its target zone has no map'
            else:
                tr = entities(rom, ctx.zones[tz])[2]
                tt = warp_tiles(tr[tw]) if tw < len(tr) else None
                if tw >= len(tr):
                    why = 'its target warp does not exist'
                elif tt is None:
                    why = 'its target warp is on a rail (not placed), so it has nowhere to arrive'
                elif u16(tr[tw], 0) == 0xFFFF or tt is not None and not any(ctx.find_map(tz, *t) for t in tt):
                    why = 'its target warp is itself left out (it leads to 0xFFFF or a rail)'
                else:
                    why = 'no warp event at its square'
            c.add(miss=why, item=it)
            continue
        c.add(item=it)
        c = cat('warps: destination')
        if tz == 0xFFFF or tw == 0xFFFF:
            # no way out (0x021626ec: Black's step checks never take it): only arrived at; its event
            # leads to itself (rail warps at the rail spot, the others on their first tile)
            c.add(item=it)
            continue
        tzone = ctx.zones[tz] if tz < len(ctx.zones) else None
        tr = entities(rom, tzone)[2] if tzone and tzone.chunks else []
        if tw >= len(tr):
            c.add(miss='its target warp does not exist in Black either', item=it)
            continue
        ttiles = warp_tiles(tr[tw])
        tsq = [ctx.rail_warp_square(tz, tr[tw])] if ttiles is None else None
        good = False
        for mc, k, e in ours:
            dm = repo.maps.get(e['dest_map'])
            if not dm:
                continue
            di = int(e['dest_warp_id'])
            if di >= len(dm['warp_events']):
                continue
            d = dm['warp_events'][di]
            if tsq is not None:
                # into a rail warp: its event (the rail position is src/data/bw_rails.h's)
                if tsq[0] and tsq[0][0] == e['dest_map'] and (tsq[0][1], tsq[0][2]) == (d['x'], d['y']):
                    good = True
                continue
            for tx, ty in ttiles:
                w = ctx.find_map(tz, tx, ty)
                if w and w[0] == e['dest_map'] and abs(w[1] - d['x']) + abs(w[2] - d['y']) <= 1:
                    good = True
        if good:
            c.add(item=it)
        else:
            c.add(diff='leads elsewhere', item=it)

    # signs / furniture
    for i, r in enumerate(furn):
        scrid, cond, inter, rail = struct.unpack_from('<4H', r, 0)
        it = '%s bg %d (script %d)' % (name, i, scrid)
        c = cat('bg events: signs and hidden items')
        if rail:
            # on a rail: src/data/bw_rails.h, checked by src/bw_rail.c at the spot in front (0x02162e9c)
            if ctx.rail_entry('Bgs', z.id, i):
                c.add(item=it)
                cat('bg events: condition / interaction fields').add(item=it)   # Black's facing table
            else:
                c.add(miss='on a rail: not in src/data/bw_rails.h', item=it)
            continue
        w = ctx.find_map(z.id, s32(r, 8), s32(r, 12))
        if not w:
            c.add(miss='outside our maps', item=it)
            continue
        mc, lx, ly = w
        bgs = [b for b in repo.maps[mc]['bg_events'] if (b['x'], b['y']) == (lx, ly)]
        if 8000 <= scrid < 9000:
            if any(b['type'] == 'hidden_item' for b in bgs):
                c.add(item=it)
            else:
                c.add(miss='hidden item not converted (its item has no match, or its flag is outside our block)', item=it)
            continue
        if not any(b['type'] == 'sign' and expect_script(ctx, z, scrid, label_body(repo, b.get('script', ''))) for b in bgs):
            c.add(miss='no sign running its script', item=it)
            continue
        # Black (ov10 0x02162970): interaction = which way the player must face; condition only matters
        # as 2 (hidden items, flag-gated) - 0 and 1 run the same
        sb = next(b for b in bgs if b['type'] == 'sign' and expect_script(ctx, z, scrid, label_body(repo, b.get('script', ''))))
        want = I.SIGN_FACING.get(inter)
        cc = cat('bg events: condition / interaction fields')
        if cond == 2:
            cc.add(diff='Black condition 2 (a hidden item check) on a sign script', item=it)
        elif want is None:
            cc.add(diff='Black interaction %d (never answers): ours %s' % (inter, sb['player_facing_dir']), item=it)
        elif sb['player_facing_dir'] != want:
            cc.add(diff='interaction %d wants %s, ours %s' % (inter, want, sb['player_facing_dir']), item=it)
        else:
            cc.add(item=it)
        c.add(item=it)

    # triggers
    for i, r in enumerate(trig):
        scrid, ref, work, typ, rail = struct.unpack_from('<4Hh', r, 0)
        it = '%s trigger %d (script %d, work 0x%X == %d, type %d)' % (name, i, scrid, work, ref, typ)
        c = cat('coord events (triggers)')
        if rail:
            # on a rail: src/data/bw_rails.h, checked by src/bw_rail.c when a step ends (0x021628e4)
            if ctx.rail_entry('Triggers', z.id, i):
                c.add(item=it)
            else:
                c.add(miss='on a rail: not in src/data/bw_rails.h', item=it)
            continue
        # Black (ov10 0x021627c8 / 0x02162890): work 0 = no condition, else work var == value; type 0 runs
        # on stepping onto it, types 1-4 while on it moving/pressing up/down/left/right (0x0218a7f0,
        # 0x0218a824), type 6 on A facing it only in zones 245-248 (0x0209dfb8); elsewhere type 6 never
        # runs a script (only ov20's visitor placement, 0x021d28aa, reads it)
        if typ == 6 and z.id not in I.TALK_TRIGGER_ZONES:
            var = None
        elif work == 0:
            var = 'TRIGGER_ALWAYS'
        elif 0x4000 <= work < 0x4000 + I.UNOVA_VARS_COUNT:
            var = '0x%X' % (I.VAR_UNOVA_START + work - 0x4000)
        else:
            c.add(miss='its work field 0x%X is not a work variable of our Unova block' % work, item=it)
            continue
        gx, gz, w, h = struct.unpack_from('<hhHH', r, 10)
        talk = typ == 6
        placed = []
        okk = True
        for yy in range(gz, gz + h):
            for xx in range(gx, gx + w):
                f = ctx.find_map(z.id, xx, yy)
                if not f:
                    continue
                m = repo.maps[f[0]]
                cev = [e for e in m['coord_events'] if (e['x'], e['y']) == (f[1], f[2])
                       and expect_script(ctx, z, scrid, label_body(repo, e['script']))]
                sev = [b for b in m['bg_events'] if b['type'] == 'sign' and (b['x'], b['y']) == (f[1], f[2])
                       and expect_script(ctx, z, scrid, label_body(repo, b['script']))]
                placed += cev + sev
                if talk and var:
                    body = label_body(repo, sev[0]['script']) if sev else ''
                    okk = okk and bool(sev) and not cev and (var == 'TRIGGER_ALWAYS' or
                                                             ('goto_if_ne %s, %d,' % (var, ref)) in body)
                elif 1 <= typ <= 4:
                    # src/data/bw_dir_triggers.h: { map, x, y, type, var, value, script }
                    okk = okk and not cev and any(
                        r[0] == m['id'] and r[1:4] == (str(f[1]), str(f[2]), str(typ))
                        and r[4] == ('0' if var == 'TRIGGER_ALWAYS' else var) and r[5] == str(ref)
                        for r in header_rows('bw_dir_triggers.h', 7))
                elif not talk:
                    okk = okk and any(e['var'] == var and e['var_value'] == str(ref) for e in cev)
        if talk and var is None:
            if placed:
                c.add(diff='type 6 outside zones 245-248 (Black never runs it) but ours places it', item=it)
            else:
                c.add(item=it)
        elif not okk:
            c.add(miss='a square of it has no %s' % ('A-press sign checking its work' if talk else
                                                    'row in bw_dir_triggers.h' if 1 <= typ <= 4 else 'coord event'), item=it)
        else:
            c.add(item=it)

    # init scripts / per-frame table
    for gm in maps:
        mc = gm[0]
        txt = repo.map_text.get(mc, '')
        for tag, scrid in init:
            c = cat('zone init scripts (on load)')
            # tag 3 runs only when the field is rebuilt on the same zone (MAP_SCRIPT_ON_RESUME,
            # bwscript_reload), as in Black; the others on entry (bwscript_init)
            want = ('bwscript_reload %d, %d' if tag == 3 else 'bwscript_init %d, %d') % (z.id, scrid)
            if want in txt:
                c.add(item='%s %s init %d' % (name, mc, scrid))
            else:
                c.add(miss='not run on %s' % ('reload' if tag == 3 else 'load'), item='%s %s init %d' % (name, mc, scrid))
        for work, value, scrid in frame:
            c = cat('zone per-frame scripts (work == value)')
            it = '%s %s 0x%X==%d -> %d' % (name, mc, work, value, scrid)
            if not 0x4000 <= work < 0x4000 + I.UNOVA_VARS_COUNT:
                c.add(miss='work variable outside our Unova block', item=it)
            elif 'map_script_2 0x%X, %d,' % (I.VAR_UNOVA_START + work - 0x4000, value) in txt:
                c.add(item=it)
            else:
                c.add(miss='not in the frame table', item=it)

    # wild encounters: Unova runs Black's own tables (src/data/bw_wild.h) with Black's code
    # (src/wild_encounter.c "Black's encounters"; addresses in bw/encounters.py); our engine's own
    # tables (wild_encounters.json: grass, surf, fishing) must hold the same slots
    if z.encounters is not None:
        data = rom.narc('a/1/2/6')[z.encounters]
        blocks = encounters.parse(data)
        for mc, *_ in maps:
            ours = repo.wild.get(mc, [])
            for s, (rates, groups) in enumerate(blocks):
                bw = repo.bw_wild.get((mc, s if len(blocks) > 1 else 0xFF))
                for k, rate in enumerate(rates):
                    if not rate or not any(sl[0] for sl in groups[k]):
                        continue
                    it = '%s %s season %d %s (rate %d)' % (name, mc, s, ENC_METHODS[k], rate)
                    c = cat('wild encounters (method x season x map)')
                    if bw is None:
                        c.add(miss='table not in src/data/bw_wild.h', item=it)
                        continue
                    want = [encounter_mon(sl) for sl in groups[k]]
                    raw = [(encounter_mon(sl)[0], sl[2], sl[3]) for sl in groups[k]]
                    if bw['slots'][ENC_SLOT0[k]:ENC_SLOT0[k] + len(groups[k])] != raw:
                        c.add(diff='bw_wild.h slots differ', item=it)
                        continue
                    if bw['class'] != encounters.phenomenon_class(data, s):
                        c.add(diff='phenomenon class %d, Black %d' % (bw['class'], encounters.phenomenon_class(data, s)), item=it)
                        continue
                    if not ENC_CODE[k] <= repo.wild_code:
                        c.add(diff='Black\'s code for it missing from src/wild_encounter.c', item=it)
                        continue
                    if k in OUR_ENC:
                        e = ours[s] if s < len(ours) else None
                        tab = e.get(OUR_ENC[k]) if e else None
                        got = [(m['species'], m['min_level'], m['max_level']) for m in tab['mons']] if tab else None
                        if got and k == 5:
                            got = got[5:]     # our old/good rod slots first, then Black's five (our Super Rod's)
                        if got != want:
                            c.add(diff='wild_encounters.json (our engine\'s view) slots differ', item=it)
                            continue
                    c.add(item=it)
                    if k in (0, 1, 3, 5):
                        rc = cat('wild encounter rates (how often per step)')
                        if bw['rates'][k] != rate:
                            rc.add(diff='bw_wild.h rate %d, Black %d' % (bw['rates'][k], rate), item=it)
                        elif not ENC_CODE[k] <= repo.wild_code:
                            rc.add(diff='Black\'s rate check missing from src/wild_encounter.c', item=it)
                        else:
                            rc.add(item=it)

    # music
    if maps:
        want = [repo.songs.get(b) for b in z.bgm]
        names = [ctx.seq_names[b] if b < len(ctx.seq_names) else None for b in z.bgm]
        for mc, *_ in maps:
            m = repo.maps[mc]
            it = '%s %s (%s)' % (name, mc, '/'.join(n or '?' for n in names))
            c = cat('music (4 seasons)')
            silent = names[0] and 'SILENCE' in names[0]
            if silent:
                ok = m['music'] in ('MUS_NONE', want[0])
            else:
                ok = want[0] is not None and m['music'] == want[0]
            if not ok:
                c.add(diff='music %s, want %s' % (m['music'], want[0] or names[0]), item=it) if want[0] or silent else \
                    c.add(miss='song %s not converted' % names[0], item=it)
                continue
            if len(set(want)) > 1:
                row = next((r for r in repo.season_music if r[0] == want[0]), None)
                if row != tuple(want):
                    c.add(diff='seasonal songs %s, want %s' % (row, tuple(want)), item=it)
                    continue
            c.add(item=it)

        # weather, flags, name, battle background
        r = ctx.hdr[z.id * 0x30:(z.id + 1) * 0x30]
        fl = u16(r, 0x1E)
        for mc, *_ in maps:
            m = repo.maps[mc]
            it = '%s %s' % (name, mc)
            c = cat('weather (zone header)')
            want = I.BW_WEATHER.get(z.weather)
            if want is None:
                c.add(miss='Black weather %d (header bits 0-5) not converted' % z.weather, item=it)
            elif m['weather'] != want:
                c.add(diff='ours %s, Black %d (%s)' % (m['weather'], z.weather, want), item=it)
            else:
                c.add(item=it)
            c = cat('map flags (cycling, running, escape rope, fly from)')
            # ours: Overworld_MapTypeAllowsTeleportAndFly asks BwScript_ZoneAllowsFly (sBwZoneFlyFrom) in Unova
            fm = re.search(r'sBwZoneFlyFrom\[\] = \{([^}]*)\}', repo.vm)
            if fm:
                fb = [int(v, 16) for v in fm.group(1).split(',')]
                flyable = z.id // 8 < len(fb) and bool(fb[z.id // 8] >> (z.id % 8) & 1)
            else:
                flyable = m['map_type'] in ('MAP_TYPE_ROUTE', 'MAP_TYPE_TOWN', 'MAP_TYPE_CITY', 'MAP_TYPE_OCEAN_ROUTE')
            diffs = []
            if bool(fl & 0x400) != m['allow_cycling']:
                diffs.append('cycling')
            if bool(fl & 0x800) != m['allow_running']:
                diffs.append('running')
            if bool(fl & 0x1000) != m['allow_escaping']:
                diffs.append('escape rope')
            if bool(fl & 0x2000) != flyable:
                diffs.append('fly from (Black %s, ours %s)' % (bool(fl & 0x2000), flyable))
            c.add(diff=', '.join(diffs), item=it) if diffs else c.add(item=it)
            c = cat('map name (region map section)')
            nm = ctx.place(z)
            sec = repo.mapsecs.get(m['region_map_section'], '')
            if nm and not nm.startswith('－') and sec.upper().replace('é', 'É') != nm.upper():
                c.add(diff='section "%s", Black "%s"' % (sec, nm), item=it)
            else:
                c.add(item=it)
            c = cat('battle background (zone header bits 5-9)')
            bt = (fl >> 5) & 31
            rb = repo.battle_bg
            if rb is None:
                c.add(miss='Black background %d: not converted (bw/battlebg.py not run)' % bt, item=it)
            elif z.id >= len(rb) or rb[z.id] != bt:
                c.add(diff='background type %s, Black %d' % (rb[z.id] if z.id < len(rb) else None, bt), item=it)
            elif bt >= len(repo.battle_field):
                c.add(miss='Black background type %d has no row in a/1/5/2 file 0' % bt, item=it)
            else:
                row, bj = repo.battle_field[bt], repo.battle_json
                # 0xFF: Black's table has no background for that attribute there (indoor types,
                # attribute 7); ours draws none either
                bad = [a for a in range(17) if row[2 + a] != 0xFF and not (row[2 + a] < len(bj['bgs']) and all(bj['bgs'][row[2 + a]])
                                                    and row[19 + a] < len(bj['stages']) and all(bj['stages'][row[19 + a]]))]
                if bad:
                    c.add(miss='background type %d: attributes %s have no model' % (bt, bad), item=it)
                elif row[0] and not bj.get('light'):
                    c.add(diff='outdoor (type %d): Black lights it with the field\'s time-of-day light (0x0201493c); ours unlit' % bt,
                          item=it)
                else:
                    c.add(item=it)


def encounter_mon(sl):
    dex, form, lo, hi = sl
    names = encounter_mon.names
    sp = encounters.FORMS[dex][form] if dex in encounters.FORMS and form < len(encounters.FORMS[dex]) else names.get(dex)
    return (sp or 'SPECIES_NONE', lo, max(lo, hi))


# --- game-wide ---

def check_global(ctx):
    rom, repo = ctx.rom, ctx.repo
    files = rom.narc('a/0/5/7')
    texts = rom.narc('a/0/0/3')
    used = {z.scripts for z in ctx.zones if z.chunks} | {z.init_scripts for z in ctx.zones if z.chunks} | {f for _, _, f, _ in repo.ranges}
    c = cat('script files (a/0/5/7) the VM can reach')
    for n in sorted(used):
        p = 'data/unova/scripts/%d.bin' % n
        if not os.path.exists(p) or n not in repo.script_files:
            c.add(miss='not in the VM tables', item=str(n))
        elif open(p, 'rb').read() != files[n]:
            c.add(diff='bytes differ from Black', item=str(n))
        else:
            c.add(item=str(n))
    c = cat('script files (a/0/5/7) no zone or global range reaches')
    for n in range(len(files)):
        if n not in used:
            c.add(miss='not reachable from any zone or global script id: not converted', item=str(n))
    c = cat('global script ranges (overlay 10 table)')
    for r in vmdata.global_ranges(sys.argv[1]):
        c.add(item=str(r)) if r in repo.ranges else c.add(miss='range not in sBwGlobalRanges', item=str(r))

    # text files the VM can reach: zones, ranges, explicit message file arguments
    want_text = {z.text for z in ctx.zones if z.chunks} | {t for _, _, _, t in repo.ranges}
    explicit = collections.Counter()
    for n in sorted(used):
        try:
            es = scripts.entries(files[n])
        except Exception:
            continue
        for op, args in scripts.every_instruction(files[n], es[:3000]):
            if op in scripts.MESSAGES and scripts.MESSAGES[op][0] is not None:
                f = args[scripts.MESSAGES[op][0]]
                if f != scripts.MSG_ZONE_FILE and f < 0x4000:
                    explicit[f] += 1
    c = cat('text files (a/0/0/3) the VM can reach')
    for t in sorted(want_text | set(explicit)):
        it = '%d%s' % (t, ' (named by %d message commands)' % explicit[t] if t in explicit else '')
        if t >= len(texts):
            c.add(miss='no such file in Black', item=it)
        elif t not in repo.text_files:
            c.add(miss='not in the VM tables', item=it)
        elif repo.text_counts.get(t) != len(I.decode_text(texts[t])):
            c.add(diff='string count differs', item=it)
        else:
            c.add(item=it)
    c = cat('system text (a/0/0/2) the VM uses: Xtransceiver calls')
    for n in vmdata.XT_CALL_FILES:
        want = len(I.decode_text(rom.narc('a/0/0/2')[n]))
        c.add(item=str(n)) if repo.call_counts.get(n) == want else c.add(miss='call text not converted', item=str(n))

    # trainers
    tdata, tparty = rom.narc('a/0/9/2'), rom.narc('a/0/9/3')
    sys_text = rom.narc('a/0/0/2')
    names = [bw_trainers.plain(bw_trainers.unpack9(n)) for n in I.decode_text(sys_text[190])]
    item_names = [vmdata.scripts_plain(s) for s in I.decode_text(sys_text[54])]
    known_items = vmdata.const_names('include/constants/items.h', 'ITEM_')
    moves = {int(n): m for m, n in re.findall(r'^\s*(MOVE_\w+)\s*=\s*(\d+)\s*,', open('include/constants/moves.h').read(), re.M)}
    moves.setdefault(468, 'MOVE_HONE_CLAWS')   # moves.h has it as MOVES_COUNT_GEN4, not a number
    byid = {}
    for k in repo.party:
        m = re.search(r'_(\d+)$', k)
        if m:
            byid[int(m.group(1))] = repo.party[k]
    # prize money (src/data/bw_trainer_money.h), heal / prize item (data/unova_trainer_eye.s), Black item -> ours
    repo_money = [int(v) for v in re.findall(r'\d+', open('src/data/bw_trainer_money.h').read().split('{', 1)[1])] \
        if os.path.exists('src/data/bw_trainer_money.h') else []
    eye = open('data/unova_trainer_eye.s', encoding='utf-8').read().split('gBwTrainerEyeInfo:', 1)[1].split('.global', 1)[0]
    repo_eye = [(int(h), int(p)) for _, h, p in re.findall(r'\.byte (\d+), (\d+)\n\t\.2byte (\d+)', eye)]
    vm = open('src/data/bw_vm_tables.h', encoding='utf-8').read().split('sBwItems[] =', 1)[1].split('};', 1)[0]
    repo_vm_items = {int(k): v for k, v in re.findall(r'\[(\d+)\] = (\w+)', vm) if v != 'ITEM_NONE'}
    for tid in range(1, len(tdata)):
        t = tdata[tid]
        flags, cls, btype, count = t[0], t[1], t[2], t[3]
        it = '%d %s' % (tid, names[tid] if tid < len(names) else '')
        ours = byid.get(tid)
        if ours is None:
            cat('trainers: present').add(miss='not converted', item=it)
            continue
        cat('trainers: present').add(item=it)
        size = 8 + (2 if flags & 2 else 0) + (8 if flags & 1 else 0)
        want = []
        for k in range(count):
            r = tparty[tid][k * size:(k + 1) * size]
            if len(r) < 8:
                break
            dex, form = u16(r, 4), u16(r, 6)
            sp = encounters.FORMS[dex][form] if dex in encounters.FORMS and form < len(encounters.FORMS[dex]) else encounter_mon.names.get(dex)
            o, item, mv = 8, None, []
            if flags & 2:
                b = u16(r, o)
                item = vmdata.item_const(item_names[b], known_items) if b and b < len(item_names) else None
                o += 2
            if flags & 1:
                mv = [moves.get(u16(r, o + 2 * j)) for j in range(4)]
                mv = [m for m in mv if m and m != 'MOVE_NONE']
            want.append((sp, max(1, u16(r, 2)), item, mv, r[0] * 31 // 255))
        got = [(m['species'], m.get('level'), m['item'], m['moves'], m.get('iv', 0)) for m in ours['mons']]
        c = cat('trainers: party (species, level, held item, moves, IVs)')
        c.add(item=it) if got == want else c.add(diff='party differs', item=it)
        c = cat('trainers: battle type')
        kind = ('triple' if ours.get('Battle Type') in ('Triple', 'Triples')
                else 'double' if ours.get('Double Battle') == 'Yes' else 'single')
        # rotation (3): a triple battle on purpose (the expansion has none)
        if btype == 0 or (btype == 1 and kind == 'double') or (btype in (2, 3) and kind == 'triple'):
            c.add(item=it)
        else:
            c.add(diff={1: 'double', 2: 'triple', 3: 'rotation'}.get(btype, str(btype)) + ' battle in Black; ours: ' + kind, item=it)
        c = cat('trainers: items they use in battle')
        bag = [u16(t, 4 + 2 * k) for k in range(4)]
        bag = [vmdata.item_const(item_names[b], known_items) for b in bag if b]
        oi = [x.strip() for x in ours.get('Items', '').split('/') if x.strip()]
        c.add(item=it) if [b for b in bag if b] == oi and None not in bag else c.add(diff='items %s, Black %s' % (oi, bag), item=it)
        c = cat('trainers: AI flags')
        # Black's trainer AI is a script VM (overlay 96: 0x02187f00 opens a/1/7/1; 0x021881a0 runs
        # script n for each set bit n of these flags, lowest first); ours is expansion's own scoring
        c.add(diff='Black AI flags 0x%X = a/1/7/1 scripts %s; ours expansion\'s "%s" (a different AI: no exact mapping)'
              % (u32(t, 0xC), [b for b in range(32) if u32(t, 0xC) >> b & 1], ours.get('AI')), item=it)
        c = cat('trainers: prize money (Black multiplier at +0x11)')
        if tid < len(repo_money) and repo_money[tid] == t[0x11]:
            c.add(item=it)
        else:
            c.add(diff='src/data/bw_trainer_money.h has %s, Black %d' % (repo_money[tid] if tid < len(repo_money) else None, t[0x11]), item=it)
        # given after the battle by Black's own global trainer scripts (TrainerGetFieldAction 0x92,
        # TrainerGetPrizeItem 0x93, src/bw_cmds_a.inc) from data/unova_trainer_eye.s; the item through sBwItems
        c = cat('trainers: post-battle heal / prize item (+0x10, +0x12)')
        info = repo_eye[tid] if tid < len(repo_eye) else None
        prize = u16(t, 0x12)
        if info != (t[0x10] & 1, prize):
            c.add(diff='data/unova_trainer_eye.s has %s, Black heal %d prize %d' % (info, t[0x10] & 1, prize), item=it)
        elif prize and not repo_vm_items.get(prize):
            c.add(miss='prize item %d has no item of ours in sBwItems' % prize, item=it)
        else:
            c.add(item=it)

    # trainer pictures
    pics = bw_trainers.class_pictures(rom)
    used_pics = sorted({pics[t[1]] if t[1] < len(pics) else 0 for t in tdata[1:]})
    c = cat('trainer pictures (front)')
    for p in used_pics:
        c.add(item=str(p)) if glob.glob('graphics/trainers/front_pics/unova/%d_*.png' % p) else c.add(miss='not converted', item=str(p))

    # items: the ones Black's Unova uses (balls, hidden, shops, trainers, items scripts give)
    data = rom.narc('a/0/2/4')
    used_items = unova_items(rom, files, used, tdata, tparty)
    prices = bw_prices()
    c = cat('items Black\'s Unova uses: one of ours')
    cp = cat('items Black\'s Unova uses: price in Unova (Black: u16 at +0 x 10)')
    for i in sorted(used_items):
        if not 0 < i < len(item_names) or not item_names[i] or i >= len(data):
            continue
        it = '%d %s (%s)' % (i, item_names[i], ', '.join(sorted(used_items[i])))
        ours = repo.items.get(i)
        if not ours:
            c.add(miss='no item of ours (Gen 5 mail: our mail is Emerald\'s)' if 'Mail' in item_names[i]
                  else 'no item of ours', item=it)
            continue
        c.add(item=it)
        bp = u16(data[i], 0) * 10
        op = prices.get(ours)
        if op is None:
            cp.add(miss='no Unova price', item=it)
        elif op != bp:
            cp.add(diff='ours %d, Black %d' % (op, bp), item=it)
        else:
            cp.add(item=it)
    c = cat('items Black has that its Unova never uses (not needed)')
    for i, n in enumerate(item_names):
        if 0 < i < len(data) and n and n != '???' and i not in used_items:
            c.add(item='%d %s' % (i, n)) if repo.items.get(i) else c.add(miss='no item of ours (not used in Unova)', item='%d %s' % (i, n))

    # TMs
    tm_moves = vmdata.black_tm_moves(rom)
    ours_tm = vmdata.our_tms()
    c = cat('TMs and HMs (the move each teaches)')
    for k, item in enumerate(TM_ITEMS):
        bwmove = tm_moves[k]
        label = vmdata.TM_LABELS[k][len('ITEM_'):]
        ourc = repo.items.get(item)
        it = '%s %s' % (label, bwmove)
        if not ourc:
            c.add(miss='no item of ours', item=it)
        elif ours_tm.get(ourc) != bwmove:
            c.add(diff='we have no TM/HM for this move: %s is given, it teaches %s' % (ourc, ours_tm.get(ourc)), item=it)
        elif ('HM' in ourc) != ('HM' in label) and not (label == 'TM94' and ourc == 'ITEM_HM06'):
            # (TM94 Rock Smash is the expansion's own HM06, as the owner decided)
            c.add(diff='given as our %s (same move, but ours is an HM)' % ourc, item=it)
        else:
            c.add(item=it)

    # gifts, static encounters, trades, move tutors: the commands Black's scripts use for them
    gifts = {0x10C: 'PokePartyAdd', 0x10E: 'PokePartyAddEx', 0x10F: 'PokePartyAddEgg', 0x122: 'BoxAdd',
             0x123: 'BoxAddEx', 0x178: 'CallWildBattle', 0x10B: 'PokePartyLearnMove (tutors)',
             0x1BE: 'FieldTradeStart'}
    vm = open('src/bw_script.c', encoding='utf-8').read()
    handled = {int(h, 16) for h in re.findall(r'case 0x([0-9A-Fa-f]+):', vm)}
    seen = collections.OrderedDict()
    for n in sorted(used):
        try:
            es = scripts.entries(files[n])
        except Exception:
            continue
        for op, args in scripts.every_instruction(files[n], es[:3000]):
            if op in gifts:
                key = (op, tuple(a if a < 0x4000 else 'var' for a in args[:4]))
                seen.setdefault(key, set()).add(n)
    sp_names = encounter_mon.names
    c = cat('gift / static / trade / tutor commands (each distinct use)')
    for (op, args), fs in seen.items():
        desc = '%s %s in script files %s' % (gifts[op], args, ','.join(map(str, sorted(fs))))
        if op in (0x10C, 0x10E, 0x10F, 0x122, 0x123) and isinstance(args[1], int):
            desc += ' = ' + str(sp_names.get(args[1]))
        if op == 0x178 and isinstance(args[0], int):
            desc += ' = ' + str(sp_names.get(args[0]))
        if op in handled:
            c.add(item=desc)
        else:
            c.add(miss='the VM has no case for 0x%X' % op, item=desc)

    # shops
    c = cat('shops (overlay 21 lists)')
    for n, (o, cnt) in enumerate(vmdata.SHOPS):
        ovl = ovl21(rom)
        items = [u16(ovl, o + 2 * k) for k in range(cnt)]
        want = [repo.items.get(i) for i in items]
        got = repo.shop_flat[repo.shop_offs[n]:repo.shop_offs[n + 1]]
        it = 'list %d (%s)' % (n, ', '.join(item_names[i] for i in items))
        if None in want:
            c.add(miss='an item has none of ours', item=it)
        elif got != want:
            c.add(diff='stock differs', item=it)
        else:
            c.add(item=it)
    # the shop app's own tables (0x021b38e0): list pointers 0x021de1a8 = vmdata.SHOPS's order, and the
    # counter's (shop id 255) badge count -> list 0x021d946c; ours: OpenShop's sByBadges in bw_script.c
    ovl = ovl21(rom)
    c = cat('shops: which list the Poké Mart counter shows per badge count')
    order = [u32(ovl, 0x562a8 + 4 * k) - 0x02187f00 for k in range(26)]
    black = list(ovl[0x5156c:0x5156c + 9])
    m = re.search(r'sByBadges\[\] = \{([^}]*)\}', vm)
    ours = [int(x) for x in m.group(1).split(',')] if m else None
    if order != [o for o, _ in vmdata.SHOPS]:
        c.add(diff='our lists are not in Black\'s table order (0x021de1a8)', item='Poké Mart counter')
    elif ours != black:
        c.add(diff='Black %s, ours %s' % (black, ours), item='Poké Mart counter')
    else:
        c.add(item='Poké Mart counter')
    c = cat('shops: special shop ids (Black City market 247-251, BP exchange 253-254)')
    for sid in (247, 248, 249, 250, 251):
        c.add(miss='Black City\'s market (overlay 20 0x02186670) is converted, but its stock is its residents\' '
                   'goods, and residents are Entralink visitors who moved in: ours has no Entralink yet', item='shop %d' % sid)
    # the BP exchange: bw/vmdata.py's sBwBpShops / sBwBpPrices, opened by OpenShop (src/bw_script.c)
    tables = open('src/data/bw_vm_tables.h', encoding='utf-8').read()

    def arr(name):
        m = re.search(r'%s\[\] = \{([^}]*)\}' % name, tables)
        return [x.strip() for x in m.group(1).split(',') if x.strip()] if m else []
    bp_items, bp_prices, bp_offs = arr('sBwBpShops'), arr('sBwBpPrices'), [int(x) for x in arr('sBwBpShopOffsets')]
    for n, (o, cnt) in enumerate(vmdata.BP_SHOPS):
        sid = 253 + n
        pairs = [(u32(ovl, o + 8 * k), u32(ovl, o + 8 * k + 4)) for k in range(cnt)]
        want = [(repo.items.get(i), str(p)) for i, p in pairs]
        got = list(zip(bp_items, bp_prices))[bp_offs[n]:bp_offs[n + 1]] if len(bp_offs) > n + 1 else None
        it = 'shop %d (%s)' % (sid, ', '.join('%s %d BP' % (item_names[i], p) for i, p in pairs))
        if any(w is None for w, _ in want):
            c.add(miss='an item has none of ours', item=it)
        elif got != want:
            c.add(diff='stock or prices differ', item=it)
        elif 'CreatePricedMartBuyMenu' not in vm:
            c.add(miss='OpenShop does not open it', item=it)
        else:
            c.add(item=it)

    # weather beyond the zone header (0x0202c794): Black's calendar a/0/9/7 (0x021647e8) and its special cases
    c = cat('weather: Black\'s calendar (a/0/9/7) and special cases')
    import ndspy.narc
    wf = ndspy.narc.NARC(rom.rom.getFileByName('a/0/9/7')).files
    zm = re.search(r'sBwWeatherZones\[\]\[2\] = \{(.*?)\};', repo.vm)
    ours_z = [tuple(int(v) for v in t) for t in re.findall(r'\{(\d+), (\d+)\}', zm.group(1))] if zm else []
    dm = re.search(r'sBwWeatherDays\[\] = \{([^}]*)\}', repo.vm)
    ours_d = bytes(int(v) for v in dm.group(1).split(',')) if dm else b''
    for k in range(struct.unpack_from('<H', wf[1], 0)[0]):
        zz, row = struct.unpack_from('<HH', wf[1], 2 + 4 * k)
        days = bytes(wf[0][row:row + 366])
        it = 'calendar zone %d (weathers %s)' % (zz, sorted(set(days)))
        if (zz, row) not in ours_z or ours_d[row:row + 366] != days:
            c.add(miss='not in sBwWeatherZones / sBwWeatherDays', item=it)
        elif any(w not in I.BW_WEATHER for w in days):
            c.add(miss='a weather id with no conversion', item=it)
        else:
            c.add(item=it)
    bw = open('src/bw_script.c', encoding='utf-8').read()
    c.add(item='Route 7 (zone 337) with flag 0x96F: weather 7 (0x0202c934)') if 'zone == 337 && BwFlagGet(0x96F)' in bw \
        else c.add(miss='not converted', item='Route 7 (zone 337) with flag 0x96F: weather 7 (0x0202c934)')
    roamer = open('src/roamer.c', encoding='utf-8').read()
    # Black's roam table (0x021711c6) against src/roamer.c's
    ov10 = bytes(rom.rom.loadArm9Overlays()[10].data)
    zones = list(struct.unpack_from('<16H', ov10, 0x021711c6 - 0x02155160))
    m = re.search(r'sUnovaRoamZones\[\] = \{([^}]*)\}', roamer)
    ours = [int(x) for x in m.group(1).split(',')] if m else None
    if ours != zones:
        c.add(diff='src/roamer.c\'s roam zones %s, Black %s' % (ours, zones), item='roamer zone: weather 6 / 7 (0x0215e6a8)')
    elif 'UnovaRoamerWeather(zone)' not in bw:
        c.add(miss='BwScript_ZoneWeather does not ask src/roamer.c', item='roamer zone: weather 6 / 7 (0x0215e6a8)')
    else:
        c.add(item='roamer zone: weather 6 / 7 (0x0215e6a8)')
    c.add(miss='the Entralink is not converted', item='Entralink towns, zones 289-316: weather 10 / 11 / 13 / 14 (0x0202c8b8)')
    if 'zone == 374 || zone == 378' in bw and 'PW_GetBirthday' in bw:
        c.add(diff='the DS owner\'s birthday (0x0202eb60: OS_GetOwnerInfo) is the player\'s, asked at the start',
              item='Routes 14 / 15 (zones 374, 378) clear on one day (0x0202c970)')
    else:
        c.add(miss='BwScript_ZoneWeather has no birthday check',
              item='Routes 14 / 15 (zones 374, 378) clear on one day (0x0202c970)')

    # sprites
    objs = set()
    for z in ctx.zones:
        if z.chunks:
            for r in entities(rom, z)[1]:
                objs.add(u16(r, 2))
    objs |= scripts.actor_new_objs(rom)
    c = cat('overworld sprites (objCodes NPCs and ActorNew use)')
    for o in sorted(objs):
        g = repo.objgfx.get(o)
        if not g and 0xA2 <= o <= 0xB1:
            # Black 0x0216e3d8: its look is the code in work 0x4020 + (o - 0xA2); ours OBJ_EVENT_GFX_VAR_n
            # (src/event_data.c -> BwScript_VarLook)
            c.add(item='%d (work 0x%X)' % (o, 0x4020 + o - 0xA2))
        elif not g:
            c.add(miss='no sprite (a 3D model or an unread format)', item=str(o))
        else:
            c.add(item=str(o))

    # music: songs zones and SEPlay/MEPlay use
    want = set()
    for z in ctx.zones:
        if z.chunks:
            want |= set(z.bgm)
    for n in sorted(used):
        try:
            es = scripts.entries(files[n])
        except Exception:
            continue
        for op, args in scripts.every_instruction(files[n], es[:3000]):
            if op in (0x98, 0x9F, 0x248, 0xA6, 0xA9) and args and args[0] < 0x4000:   # BGMPlay(Push, Ex), SEPlay, MEPlay
                want.add(args[0])
    c = cat('music, fanfares and sound effects Black uses in Unova')
    for b in sorted(want):
        nm = ctx.seq_names[b] if b < len(ctx.seq_names) else None
        if not nm or 'DUMMY' in nm or 'SILENCE' in nm:
            continue
        c.add(item='%d %s' % (b, nm)) if b in repo.songs else c.add(miss='not converted', item='%d %s' % (b, nm))

    # map replacements
    d = rom.narc('a/0/1/0')[0]
    c = cat('map replacements (a/0/1/0)')
    for i in range(0, len(d) - 15, 16):
        mtxid, kind, cond = struct.unpack_from('<HBB', d, i)
        vals = struct.unpack_from('<5H', d, i + 4)
        it = 'entry %d: matrix %d %s, condition %d, values %s' % (i // 16, mtxid, 'matrix' if kind else 'chunk', cond, vals)
        if cond in (1, 2):
            c.add(item=it + ' (Black: version index 0, no change - 0x02159e8c/0x02159e00)')
        elif cond == 0:
            m = repo.matrix(mtxid) or {}
            sc = m.get('seasonCells', {})
            want = [s_ for s_ in range(1, 4) if vals[s_] != vals[0]]
            if all(str(s_) in sc for s_ in want):
                c.add(item=it)
                cg = cat('season swaps: our map grid (collision)')
                seasons_done = {r[1] for r in header_rows('bw_season_grid.h', 4) if r[0] != '0xFFFF'}
                for s_ in want:
                    if (kind or chunk_grid(rom, vals[0]) != chunk_grid(rom, vals[s_])) and str(s_) not in seasons_done:
                        cg.add(diff='only the 3D model swaps; the walkable grid stays spring\'s', item='%s, season %d' % (it, s_))
                    else:
                        cg.add(item='%s, season %d' % (it, s_))
            else:
                c.add(miss='seasonal swap (Black: values[season], 0x02159e00) not converted', item=it)
        else:
            ev = cond - 3
            if any(e[0] == ev and e[1] == mtxid for e in repo.map_replace):
                c.add(item=it)
            else:
                c.add(miss='story swap not in bw_map_replace.h', item=it)

    # heal / fly points
    c = cat('heal locations (Pokémon Centers in Black\'s towns)')
    heal_ids = {h['id'] for h in repo.heals}
    import heal as bw_heal
    for t in bw_heal.ORDER:
        hid = 'HEAL_LOCATION_NUVEMA_TOWN' if t == 'NUVEMA_TOWN' else 'HEAL_LOCATION_UNOVA_' + t
        c.add(item=t) if hid in heal_ids else c.add(miss='no heal location', item=t)

    # handled elsewhere (other pieces)
    for k, (path, what) in {'in-game trades (a/1/6/5)': ('src/data/bw_trades.h', 'trade table'),
                            'easy chat words (BW)': ('src/data/bw_easy_chat.h', 'easy chat table')}.items():
        cat(k).add(item=path) if os.path.exists(path) else cat(k).add(miss='%s not generated (%s)' % (what, path), item=k)


_HEADERS = {}


def header_rows(name, width):
    """Rows { a, b, ... } of a generated header src/data/<name> (numbers and names as text)."""
    if name not in _HEADERS:
        s = open(os.path.join(HERE, '..', '..', '..', 'src', 'data', name)).read()
        _HEADERS[name] = [tuple(x.strip() for x in m.split(','))
                          for m in re.findall(r'^    \{ (.*?) \},$', s, re.M) if m.count(',') == width - 1]
    return _HEADERS[name]


def chunk_grid(rom, cid):
    magic, sec = I.container(rom.narc('a/0/0/8')[cid])
    if magic not in (b'WB', b'GC'):
        return None
    t = sec[1]
    return [I.tile_block(*struct.unpack_from('<HH', t, 4 + 8 * i + 4)) for i in range(1024)]


def unova_items(rom, files, used, tdata, tparty):
    """{Black item id: {where}} for the items Black's Unova hands out, sells or has trainers use."""
    out = collections.defaultdict(set)
    for n in sorted(used):
        try:
            es = scripts.entries(files[n])
        except Exception:
            continue
        for op, args in scripts.every_instruction(files[n], es[:3000]):
            if op in (0xB5, 0xB6, 0xB7, 0xB8) and args[0] < 0x4000:
                out[args[0]].add('scripts')
            if op in (0x28, 0x2A) and args[0] == 0x800C and args[1] < 0x4000:
                out[args[1]].add('item balls' if n == 864 else 'scripts')
            if n == 865 and op in (0x28, 0x2A) and args[0] == 0x8000 and args[1] < 0x4000:
                out[args[1]].add('hidden')
    ovl = ovl21(rom)
    for o, cnt in vmdata.SHOPS:
        for k in range(cnt):
            out[u16(ovl, o + 2 * k)].add('shops')
    for tid in range(1, len(tdata)):
        t = tdata[tid]
        for k in range(4):
            if u16(t, 4 + 2 * k):
                out[u16(t, 4 + 2 * k)].add('trainer bags')
        if t[0] & 2:
            size = 8 + 2 + (8 if t[0] & 1 else 0)
            for k in range(t[3]):
                r = tparty[tid][k * size:(k + 1) * size]
                if len(r) >= 10 and u16(r, 8):
                    out[u16(r, 8)].add('held by trainers')
    out.pop(0, None)
    return out


def bw_prices():
    """ITEM_ -> its Unova price (src/data/bw_item_prices.h)."""
    p = 'src/data/bw_item_prices.h'
    if not os.path.exists(p):
        return {}
    return {c: int(v) for c, v in re.findall(r'case (ITEM_\w+): return (\d+);', open(p).read())}


_SEASONAL = None


def seasonal_matrices():
    global _SEASONAL
    if _SEASONAL is None:
        _SEASONAL = []
        p = 'src/data/bw_season_chunks.h'
        if os.path.exists(p):
            for m, kind, a, b, c_, d in re.findall(r'\{ (\d+), (\d+), \{(\d+), (\d+), (\d+), (\d+)\} \}', open(p).read()):
                _SEASONAL.append((int(m), int(kind), (int(a), int(b), int(c_), int(d), 0)))
    return _SEASONAL


def arm9(rom):
    import ndspy.codeCompression
    d = bytes(rom.rom.arm9)
    try:
        return ndspy.codeCompression.decompress(d)
    except Exception:
        return d


_OVL21 = None


def ovl21(rom):
    global _OVL21
    if _OVL21 is None:
        _OVL21 = bytes(rom.rom.loadArm9Overlays()[21].data)
    return _OVL21


def our_prices():
    """ITEM_ constant -> price in src/data/items.h (I_PRICE is GEN_LATEST: the later choice of a ?:)."""
    src = open('src/data/items.h', encoding='utf-8').read()
    out = {}
    for m in re.finditer(r'\[(ITEM_\w+)\]\s*=\s*\{(.*?)\n    \},', src, re.S):
        p = re.search(r'\.price\s*=\s*([^,\n]+(?:\?[^,\n]+:[^,\n]+)?)\s*,', m.group(2))
        if not p:
            continue
        e = p.group(1).strip()
        q = re.match(r'\(I_PRICE\s*>=\s*GEN_\d+\)\s*\?\s*(\d+)\s*:\s*(\d+)', e)
        if q:
            out[m.group(1)] = int(q.group(1))
        elif re.fullmatch(r'\d+', e):
            out[m.group(1)] = int(e)
    return out


def our_tms():
    """ITEM_TMnn / ITEM_HMnn -> the move it teaches (include/constants/tms_hms.h order)."""
    src = open('include/constants/tms_hms.h').read()
    tm = re.findall(r'F\((\w+)\)', src.split('FOREACH_TM(F)')[1].split('#define')[0])
    hm = re.findall(r'F\((\w+)\)', src.split('FOREACH_HM(F)')[1].split('#define')[0]) if 'FOREACH_HM(F)' in src else []
    out = {'ITEM_TM%02d' % (i + 1): 'MOVE_' + m for i, m in enumerate(tm)}
    out.update({'ITEM_HM%02d' % (i + 1): 'MOVE_' + m for i, m in enumerate(hm)})
    return out


# --- report ---

def write_report(path):
    rows = []
    for c in CATS.values():
        rows.append('| %s | %d | %d | %d | %d |' % (c.name, c.black, c.ok, c.diff, c.miss))
    out = ['# Pokémon Black -> Unova: conversion coverage\n',
           'Generated by `tools/pokemon_world/bw/coverage.py` from Black\'s ROM and the repository. '
           '"Exact" means the converted thing matches Black as far as the comparison checks it; '
           '"differs" lists what isn\'t the same; "missing" what isn\'t converted at all.\n',
           '| category | Black | exact | differs | missing |', '|---|---:|---:|---:|---:|'] + rows + ['']
    for c in CATS.values():
        if not c.lines:
            continue
        out.append('## %s\n' % c.name)
        for reason, items in c.lines.items():
            out.append('- **%s** (%d): %s' % (reason, len(items), '; '.join(items)))
        out.append('')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(out) + '\n')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    rom = I.Rom(sys.argv[1])
    vmdata.load_tm_remap(rom)
    repo = Repo()
    ctx = Ctx(rom, repo)
    encounter_mon.names = encounters.species_names()
    for z in ctx.zones:
        check_zone(ctx, z)
    check_global(ctx)
    write_report(OUT)
    for c in CATS.values():
        print('%-70s %6d %6d %6d %6d' % (c.name, c.black, c.ok, c.diff, c.miss))
    print('wrote', OUT)


if __name__ == '__main__':
    main()
