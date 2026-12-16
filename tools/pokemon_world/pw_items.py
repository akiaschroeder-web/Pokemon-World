#!/usr/bin/env python3
"""Pokémon World: Sun and Moon's items around the world (re-run after editing; idempotent).

- Ice Stones: an item ball in an ice cave or snowfield of each region.
- Bottle Caps and Gold Bottle Caps: three of each hidden in out-of-the-way spots of each region.
- Oricorio's Nectars: hidden in the grass of the Sevii Islands (the Itemfinder finds them).
- Silvally's Memories: hidden around the Sevii Islands.
- A clerk at each department store selling Sun and Moon's battle items and the Nectars.

Spots are picked from each map's own layout: reachable on foot from its doors, out of the way (dead ends,
far from the doors), never on a person, door or sign. Hidden items use their own flag range
(PW_HIDDEN_ITEM_ID_BASE, include/constants/flags.h HIDDEN_ITEM_FLAG), saved with the Alola flags.
Everything this writes into a map is marked "pw_items": true, so a re-run replaces it.
"""
import glob
import json
import os
import re
import struct
from collections import deque

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
os.chdir(ROOT)

LAYOUTS = {l['id']: l for l in json.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}
TILESET_SRC = ''.join(open(f).read() for f in glob.glob('src/data/tilesets/*.h'))
_attr_cache = {}


def behaviour_names(frlg):
    names = {}
    if frlg:
        for line in open('include/constants/metatile_behaviors_frlg.h'):
            m = re.match(r'#define (MB_FRLG_\w+)\s+(0x[0-9A-Fa-f]+|\d+)', line)
            if m:
                names[int(m.group(2), 0)] = m.group(1)
    else:
        i = 0
        for line in open('include/constants/metatile_behaviors.h'):
            m = re.match(r'\s*(MB\w*)\s*(=\s*(\w+))?\s*,', line)
            if m:
                if m.group(3):
                    i = int(m.group(3), 0)
                names[i] = m.group(1)
                i += 1
    return names


def attrs(ts, frlg):
    if ts in _attr_cache:
        return _attr_cache[ts]
    out = []
    try:
        b = re.search(r'const struct Tileset %s\s*=\s*\{(.*?)\};' % re.escape(ts), TILESET_SRC, re.S).group(1)
        sym = re.search(r'\.metatileAttributes\s*=\s*(\w+)', b).group(1)
        p = re.search(r'%s\[\]\s*=\s*\w+\("([^"]+)"' % re.escape(sym), TILESET_SRC).group(1)
        d = open(p, 'rb').read()
        n = 4 if frlg else 2
        out = [int.from_bytes(d[i:i + n], 'little') for i in range(0, len(d), n)]
    except Exception:
        pass
    _attr_cache[ts] = out
    return out


def grid(mapname):
    """'.' walkable land, ',' tall grass, '~' water, '#' blocked, 'X' taken (people, doors, signs)"""
    mj = json.load(open(f'data/maps/{mapname}/map.json'))
    lay = LAYOUTS[mj['layout']]
    frlg = lay.get('layout_version') in ('frlg', 'hns')
    names = behaviour_names(frlg)
    pa, sa = attrs(lay['primary_tileset'], frlg), attrs(lay['secondary_tileset'], frlg)
    NP = 640 if frlg else 512
    W, H = lay['width'], lay['height']
    blk = open(lay['blockdata_filepath'], 'rb').read()
    g = []
    elev = {}
    for y in range(H):
        row = []
        for x in range(W):
            v = struct.unpack_from('<H', blk, (y * W + x) * 2)[0]
            mid, col = v & 0x3ff, (v >> 10) & 3
            elev[(x, y)] = v >> 12
            a = (pa[mid] if mid < len(pa) else 0) if mid < NP else (sa[mid - NP] if mid - NP < len(sa) else 0)
            nm = names.get(a & (0x1ff if frlg else 0xff), '') or ''
            if col:
                c = '#'
            elif any(k in nm for k in ('WATER', 'OCEAN', 'POND', 'WATERFALL', 'CURRENT')) and 'PUDDLE' not in nm:
                c = '~'
            elif any(k in nm for k in ('JUMP', 'ICE', 'CRACK', 'HOLE', 'SPIN', 'MUD', 'SAND_PIT')):
                c = '#'          # ledges, slippery ice, cracked floors: no items there
            elif 'GRASS' in nm:
                c = ','
            else:
                c = '.'
            row.append(c)
        g.append(row)
    doors = []
    for w in mj.get('warp_events', []):
        if 0 <= w['x'] < W and 0 <= w['y'] < H:
            g[w['y']][w['x']] = 'X'
            doors.append((w['x'], w['y']))
    for k in ('object_events', 'bg_events', 'coord_events'):
        for o in mj.get(k, []):
            if 0 <= o.get('x', -1) < W and 0 <= o.get('y', -1) < H:
                g[o['y']][o['x']] = 'X'
    grid.elev = elev
    return mj, g, doors, W, H


def reachable(g, doors, W, H):
    """land tiles reachable on foot from the doors and the map's edges"""
    starts = set()
    for (x, y) in doors:
        for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            starts.add((x + dx, y + dy))
    for x in range(W):
        starts |= {(x, 0), (x, H - 1)}
    for y in range(H):
        starts |= {(0, y), (W - 1, y)}
    seen = set()
    q = deque(s for s in starts if 0 <= s[0] < W and 0 <= s[1] < H and g[s[1]][s[0]] in '.,')
    seen |= set(q)
    while q:
        x, y = q.popleft()
        for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0)):
            n = (x + dx, y + dy)
            if 0 <= n[0] < W and 0 <= n[1] < H and n not in seen and g[n[1]][n[0]] in '.,':
                seen.add(n)
                q.append(n)
    if len(seen) < 10:   # no doors and no open edge (an island reached by water): every land tile
        seen = {(x, y) for y in range(H) for x in range(W) if g[y][x] in '.,'}
    return seen


TAKEN = {}   # map -> tiles already used this run


def pick(mapname, want='any', salt=0):
    """an out-of-the-way tile: few open neighbours, far from the doors (want='grass': tall grass only)"""
    mj, g, doors, W, H = grid(mapname)
    reach = reachable(g, doors, W, H)
    used = TAKEN.setdefault(mapname, set())
    best = None
    for (x, y) in sorted(reach):
        if (x, y) in used or g[y][x] == 'X':
            continue
        if want == 'grass' and g[y][x] != ',':
            continue
        if any(abs(x - ux) + abs(y - uy) < 6 for ux, uy in used):
            continue
        open_n = sum(1 for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0))
                     if (x + dx, y + dy) in reach)
        far = min([abs(x - dx) + abs(y - dy) for dx, dy in doors] or [40])
        edge = min(x, y, W - 1 - x, H - 1 - y)
        if edge < 2:
            continue                      # not where the map joins the next one
        score = (4 - open_n) * 12 + min(far, 30) + ((x * 7 + y * 13 + salt * 5) % 9)
        if best is None or score > best[0]:
            best = (score, x, y)
    if best is None:
        if want == 'grass':
            return pick(mapname, 'any', salt)
        raise SystemExit(f'no spot in {mapname}')
    used.add((best[1], best[2]))
    pick.elev = grid.elev[(best[1], best[2])]
    return best[1], best[2]


# ------------------------------------------------------------------------------------------- what goes where
ICE_STONES = ['SeafoamIslands_B4F_Frlg', 'IcePath_B3F_Hns', 'Unova_TwistMountain', 'Route217', 'CrownTundra_1_Swsh']

BOTTLE_CAP_MAPS = {
    'Kanto': ['Route3_Frlg', 'Route9_Frlg', 'Route12_Frlg', 'Route15_Frlg', 'Route25_Frlg', 'Route24_Frlg'],
    'Johto': ['Route30_Hns', 'Route32_Hns', 'Route36_Hns', 'Route38_Hns', 'Route42_Hns', 'Route45_Hns'],
    'Hoenn': ['Route104', 'Route110', 'Route114', 'Route119', 'Route120', 'Route123'],
    'Sinnoh': ['Route204', 'Route209', 'Route214', 'Route216', 'Route222', 'Route228'],
    'Unova': ['Unova_Route1_1', 'Unova_Route2_1', 'Unova_Route11', 'Unova_Route12', 'Unova_Route15', 'Unova_Route18'],
    'Galar': ['Route1_Swsh', 'Route3_Swsh', 'Route5_Swsh', 'Route7_Swsh', 'Route8_Swsh', 'Route10_Swsh'],
}

# each Nectar near its Oricorio's meadow, and a second patch elsewhere on the islands
NECTARS = [
    ('ITEM_YELLOW_NECTAR', 'OneIsland_KindleRoad_Frlg'), ('ITEM_YELLOW_NECTAR', 'OneIsland_TreasureBeach_Frlg'),
    ('ITEM_PINK_NECTAR', 'FiveIsland_Meadow_Frlg'), ('ITEM_PINK_NECTAR', 'FiveIsland_ResortGorgeous_Frlg'),
    ('ITEM_PURPLE_NECTAR', 'SixIsland_RuinValley_Frlg'), ('ITEM_PURPLE_NECTAR', 'SixIsland_PatternBush_Frlg'),
    ('ITEM_RED_NECTAR', 'SevenIsland_SevaultCanyon_Entrance_Frlg'), ('ITEM_RED_NECTAR', 'ThreeIsland_BerryForest_Frlg'),
]

MEMORIES = [
    ('FIRE', 'MtEmber_Exterior_Frlg'), ('WATER', 'FiveIsland_WaterLabyrinth_Frlg'),
    ('ELECTRIC', 'TwoIsland_CapeBrink_Frlg'), ('GRASS', 'ThreeIsland_BerryForest_Frlg'),
    ('ICE', 'FourIsland_IcefallCave_1F_Frlg'), ('FIGHTING', 'OneIsland_KindleRoad_Frlg'),
    ('POISON', 'SixIsland_PatternBush_Frlg'), ('GROUND', 'SevenIsland_SevaultCanyon_Frlg'),
    ('FLYING', 'ThreeIsland_BondBridge_Frlg'), ('PSYCHIC', 'FiveIsland_MemorialPillar_Frlg'),
    ('BUG', 'SixIsland_GreenPath_Frlg'), ('ROCK', 'SixIsland_RuinValley_Frlg'),
    ('GHOST', 'FiveIsland_LostCave_Room1_Frlg'), ('DRAGON', 'SevenIsland_TanobyRuins_Frlg'),
    ('DARK', 'SixIsland_OutcastIsland_Frlg'), ('STEEL', 'SixIsland_WaterPath_Frlg'),
    ('FAIRY', 'FiveIsland_ResortGorgeous_Frlg'),
]

# the department stores: (map, x, y, facing) of the new clerk
CLERKS = [
    ('CeladonCity_DepartmentStore_1F_Frlg', 4, 10, 'FACE_DOWN'),
    ('CeladonCity_DepartmentStore_1F_Hns', 4, 10, 'FACE_DOWN'),
    ('GoldenrodCity_DepartmentStore_1F_Hns', 8, 5, 'FACE_DOWN'),
    ('LilycoveCity_DepartmentStore_1F', 13, 2, 'FACE_DOWN'),
    ('VeilstoneCity_DepartmentStore_1F', 4, 10, 'FACE_DOWN'),
    ('Unova_ShoppingMall_Z350', 24, 11, 'FACE_LEFT'),
]
STORE_ITEMS = ['ITEM_ADRENALINE_ORB', 'ITEM_ELECTRIC_SEED', 'ITEM_PSYCHIC_SEED', 'ITEM_MISTY_SEED', 'ITEM_GRASSY_SEED',
               'ITEM_PROTECTIVE_PADS', 'ITEM_TERRAIN_EXTENDER',
               'ITEM_RED_NECTAR', 'ITEM_YELLOW_NECTAR', 'ITEM_PINK_NECTAR', 'ITEM_PURPLE_NECTAR'] + \
              [f'ITEM_{t}_GEM' for t in ('NORMAL', 'FIRE', 'WATER', 'ELECTRIC', 'GRASS', 'ICE', 'FIGHTING', 'POISON',
                                         'GROUND', 'FLYING', 'PSYCHIC', 'BUG', 'ROCK', 'GHOST', 'DRAGON', 'DARK', 'STEEL')]

# Eviolite, Float Stone and Rocky Helmet: deep in caves around the world (Sinnoh's Underground isn't in the game)
CAVE_ITEMS = [
    ('ITEM_EVIOLITE', 'MtMoon_B2F_Frlg'), ('ITEM_EVIOLITE', 'MtCoronet_B1F'),
    ('ITEM_FLOAT_STONE', 'GraniteCave_B2F'), ('ITEM_FLOAT_STONE', 'GalarMine_2_Swsh'),
    ('ITEM_ROCKY_HELMET', 'UnionCave_B2F_Hns'), ('ITEM_ROCKY_HELMET', 'Unova_ChargestoneCave_Z197'),
]
# Genesect's Drives, each where its type belongs in Unova
DRIVES = [
    ('ITEM_DOUSE_DRIVE', 'Unova_P2Laboratory'),          # the lab by the sea, Genesect's own home
    ('ITEM_SHOCK_DRIVE', 'Unova_ChargestoneCave_Z195'),  # the electrified cave
    ('ITEM_BURN_DRIVE', 'Unova_RelicCastle_Z161'),       # the sunken castle in the desert
    ('ITEM_CHILL_DRIVE', 'Unova_ColdStorage_Z192'),      # the freezer warehouse
]

# the restaurants: a waiter with regional treats (Celadon's adds the Big Malasada after the Ultra Necrozma event)
FOOD = ['ITEM_LAVA_COOKIE', 'ITEM_OLD_GATEAU', 'ITEM_RAGE_CANDY_BAR', 'ITEM_CASTELIACONE', 'ITEM_LUMIOSE_GALETTE',
        'ITEM_SHALOUR_SABLE', 'ITEM_PEWTER_CRUNCHIES', 'ITEM_SWEET_HEART']
WAITERS = [
    ('CeladonCity_Restaurant_Frlg', 8, 2, 'FACE_DOWN', 'PW_Items_EventScript_CeladonWaiter'),
    ('OlivineCity_Cafe_Hns', 0, 5, 'FACE_RIGHT', 'PW_Items_EventScript_Waiter'),
    ('Route210_Cafe', 10, 2, 'FACE_DOWN', 'PW_Items_EventScript_Waiter'),
    ('ValorLakefront_Restaurant', 13, 7, 'FACE_LEFT', 'PW_Items_EventScript_Waiter'),
]
# and Poltchageist's teacups (it evolves only with one): the Unremarkable Teacup always, the Masterpiece Teacup once
# the player has found the one hidden in the Burned Tower's basement (where the Artisan Form lives)
# drinks (not Kanto's Tea: a key item) and the teacups, Galar's pots too, on every waiter's list
DRINKS = ['ITEM_FRESH_WATER', 'ITEM_SODA_POP', 'ITEM_LEMONADE', 'ITEM_MOOMOO_MILK', 'ITEM_BERRY_JUICE']
TEACUP = 'ITEM_UNREMARKABLE_TEACUP'
POTS = ['ITEM_CRACKED_POT', 'ITEM_CHIPPED_POT']
MASTERPIECE = ('ITEM_MASTERPIECE_TEACUP', 'BurnedTower_B1F_Hns')

# the Liberty Pass: a Team Plasma Grunt shaking down a rich man on the office floor above Castelia's
# Plasma-watched lobby (Z56's elevator goes up to Z57). Flags: FLAG_ALOLA_START+0x1B the grunt beaten
# (his trainer flag, battle_setup.c), +0x1C the pass given.
LIBERTY_MAP = 'Unova_CasteliaCity_Z57'
LIBERTY_BEATEN = '(FLAG_ALOLA_START + 0x1B)'
LIBERTY_GIVEN = '(FLAG_ALOLA_START + 0x1C)'

ICE_FLAG0 = 0x16          # FLAG_ALOLA_START + 0x16.. : the Ice Stone item balls
HIDDEN_FLAG0 = 0x20       # FLAG_ALOLA_START + 0x20.. : the hidden items (up to 0x7F)
HIDDEN_ID_BASE = 0x1D00   # their hidden-item ids (HIDDEN_ITEM_FLAG maps them to the flags above)


NEWLINE = {}


KEPT = {}   # map -> pw_megas.py's entries, set aside while this picks its spots (so neither moves the other's)


def save(m, mj):
    out = dict(mj)
    for k, extra in KEPT.get(m, {}).items():
        out[k] = mj.get(k, []) + extra
    open(f'data/maps/{m}/map.json', 'w').write(json.dumps(out, indent=2, ensure_ascii=False) + ('\n' if NEWLINE[m] else ''))


def strip(mj, m=None):
    for k in ('object_events', 'bg_events', 'coord_events'):
        if k not in mj:
            continue
        if m is not None and __name__ == '__main__':
            KEPT.setdefault(m, {})[k] = [o for o in mj[k] if o.get('pw_megas')]
            mj[k] = [o for o in mj[k] if not o.get('pw_megas')]
        mj[k] = [o for o in mj[k] if not o.get('pw_items')]


def main():
    maps = {}

    def load(m):
        if m not in maps:
            raw = open(f'data/maps/{m}/map.json').read()
            NEWLINE[m] = raw.endswith('\n')
            mj = json.loads(raw)
            strip(mj, m)
            KEPT_SAVED = KEPT.pop(m, None)
            save(m, mj)   # so grid() sees it clean
            if KEPT_SAVED is not None:
                KEPT[m] = KEPT_SAVED
            maps[m] = mj
        return maps[m]

    for m in set(ICE_STONES + [m for v in BOTTLE_CAP_MAPS.values() for m in v] + [m for _, m in NECTARS]
                 + [m for _, m in MEMORIES] + [c[0] for c in CLERKS] + [m for _, m in CAVE_ITEMS + DRIVES]
                 + [w[0] for w in WAITERS] + [LIBERTY_MAP, 'SpearPillar', MASTERPIECE[1]]):
        load(m)

    script = ['@ Generated by tools/pokemon_world/pw_items.py: Sun and Moon\'s items around the world.\n']
    report = []

    # Ice Stones
    for i, m in enumerate(ICE_STONES):
        x, y = pick(m)
        label = f'PW_Items_EventScript_IceStone{i}'
        maps[m]['object_events'].append({
            'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_ITEM_BALL', 'x': x, 'y': y, 'elevation': pick.elev,
            'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0', 'script': label,
            'flag': f'(FLAG_ALOLA_START + 0x{ICE_FLAG0 + i:X})', 'pw_items': True})
        script.append(f'{label}::\n\tfinditem ITEM_ICE_STONE\n\tend\n')
        report.append(f'Ice Stone: {m} ({x},{y})')

    # hidden items
    n = 0

    def hide(m, item, want='any'):
        nonlocal n
        x, y = pick(m, want, n)
        maps[m]['bg_events'].append({'type': 'hidden_item', 'x': x, 'y': y, 'elevation': 0, 'item': item,
                                     'flag': f'(FLAG_HIDDEN_ITEMS_START + PW_HIDDEN_ITEM_ID_BASE + {n})',
                                     'pw_items': True})
        report.append(f'{item[5:]}: {m} ({x},{y})')
        n += 1

    for region, ms in BOTTLE_CAP_MAPS.items():
        for i, m in enumerate(ms):
            hide(m, 'ITEM_BOTTLE_CAP' if i % 2 == 0 else 'ITEM_GOLD_BOTTLE_CAP')
    for item, m in NECTARS:
        hide(m, item, 'grass')
    for t, m in MEMORIES:
        hide(m, f'ITEM_{t}_MEMORY')
    for item, m in CAVE_ITEMS + DRIVES:
        hide(m, item)
    masterpiece_flag = f'(FLAG_HIDDEN_ITEMS_START + PW_HIDDEN_ITEM_ID_BASE + {n})'
    hide(MASTERPIECE[1], MASTERPIECE[0])
    assert n <= 0x80 - HIDDEN_FLAG0, n

    # the department store clerks
    for m, x, y, face in CLERKS:
        maps[m]['object_events'].append({
            'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_CLERK', 'x': x, 'y': y, 'elevation': 3,
            'movement_type': f'MOVEMENT_TYPE_{face}', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
            'script': 'PW_Items_EventScript_AlolaClerk', 'flag': '0', 'pw_items': True})
    script.append('''@ the department stores' new counter: Sun and Moon's battle items and Oricorio's Nectars
PW_Items_EventScript_AlolaClerk::
	lock
	faceplayer
	message PW_Items_Text_AlolaClerk
	waitmessage
	pokemart PW_Items_AlolaStoreItems
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

	.align 2
PW_Items_AlolaStoreItems::
''' + ''.join(f'\t.2byte {i}\n' for i in STORE_ITEMS) + '''	.2byte ITEM_NONE
	release
	end

PW_Items_Text_AlolaClerk:
	.string "Welcome! Battle items from ALOLA,\\n"
	.string "flower NECTARS and type GEMS!$"
''')

    for m, x, y, face, scr in WAITERS:
        maps[m]['object_events'].append({
            'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_WOMAN_2', 'x': x, 'y': y, 'elevation': 3,
            'movement_type': f'MOVEMENT_TYPE_{face}', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
            'script': scr, 'flag': '0', 'pw_items': True})
    food = FOOD + DRINKS + [TEACUP] + POTS
    lists = {'Food': food, 'FoodWithMalasada': ['ITEM_BIG_MALASADA'] + food,
             'FoodTea': food + [MASTERPIECE[0]], 'FoodWithMalasadaTea': ['ITEM_BIG_MALASADA'] + food + [MASTERPIECE[0]]}
    script.append(f'''@ the restaurants' waiters: treats from every region, and Poltchageist's teacups
PW_Items_EventScript_CeladonWaiter::
	lock
	faceplayer
	goto_if_unset FLAG_PW_ALOLA_DARK_DONE, PW_Items_EventScript_WaiterShop
	message PW_Items_Text_Malasada
	waitmessage
	goto_if_set {masterpiece_flag}, PW_Items_EventScript_WaiterMalasadaTea
	pokemart PW_Items_FoodWithMalasada
	goto PW_Items_EventScript_WaiterBye
PW_Items_EventScript_WaiterMalasadaTea:
	pokemart PW_Items_FoodWithMalasadaTea
	goto PW_Items_EventScript_WaiterBye
PW_Items_EventScript_Waiter::
	lock
	faceplayer
PW_Items_EventScript_WaiterShop:
	message PW_Items_Text_Waiter
	waitmessage
	goto_if_set {masterpiece_flag}, PW_Items_EventScript_WaiterTea
	pokemart PW_Items_Food
	goto PW_Items_EventScript_WaiterBye
PW_Items_EventScript_WaiterTea:
	pokemart PW_Items_FoodTea
PW_Items_EventScript_WaiterBye:
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end
''' + ''.join(f'\n\t.align 2\nPW_Items_{k}::\n' + ''.join(f'\t.2byte {i}\n' for i in v) + '\t.2byte ITEM_NONE\n'
                for k, v in lists.items()) + '''
PW_Items_Text_Waiter:
	.string "Welcome! Treats from every region,\\n"
	.string "made fresh. What can I get you?$"
PW_Items_Text_Malasada:
	.string "Welcome! Have you tried our newest\\n"
	.string "treat? The BIG MALASADA, from ALOLA!$"
''')
    # the Liberty Pass scene
    lm = maps[LIBERTY_MAP]
    lm.setdefault('coord_events', [])
    lm['coord_events'] = [c for c in lm['coord_events'] if not c.get('pw_items')]
    lm['object_events'] += [
        {'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_UNOVA_OBJ98', 'x': 11, 'y': 5, 'elevation': 0,
         'movement_type': 'MOVEMENT_TYPE_FACE_RIGHT', 'movement_range_x': 0, 'movement_range_y': 0,
         'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
         'script': 'PW_Items_EventScript_LibertyGrunt', 'flag': LIBERTY_BEATEN, 'pw_items': True},
        {'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_GENTLEMAN', 'x': 12, 'y': 5, 'elevation': 0,
         'movement_type': 'MOVEMENT_TYPE_FACE_LEFT', 'movement_range_x': 0, 'movement_range_y': 0,
         'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
         'script': 'PW_Items_EventScript_LibertyRichMan', 'flag': '0', 'pw_items': True}]
    gi = len(lm['object_events']) - 1     # local ids: the grunt gi, the rich man gi + 1
    for x in (10, 11, 12):
        lm['coord_events'].append({'type': 'trigger', 'x': x, 'y': 9, 'elevation': 0, 'var': 'VAR_TEMP_1',
                                   'var_value': '0', 'script': 'PW_Items_EventScript_LibertyScene', 'pw_items': True})
    script.append(f'''@ the Liberty Pass: a Team Plasma Grunt shaking down a rich man on a Castelia office floor
.set LOCALID_LIBERTY_GRUNT, {gi}
.set LOCALID_LIBERTY_RICH, {gi + 1}

PW_Items_EventScript_LibertyScene::
	setvar VAR_TEMP_1, 1
	goto_if_set {LIBERTY_BEATEN}, PW_Items_EventScript_LibertyEnd
	lockall
	msgbox PW_Items_Text_LibertyGrunt1, MSGBOX_DEFAULT
	applymovement LOCALID_LIBERTY_RICH, PW_Items_Movement_Cower
	waitmovement 0
	msgbox PW_Items_Text_LibertyRich1, MSGBOX_DEFAULT
	getplayerxy VAR_0x8004, VAR_0x8005
	call_if_eq VAR_0x8004, 10, PW_Items_EventScript_LibertyStepRight
	call_if_eq VAR_0x8004, 12, PW_Items_EventScript_LibertyStepLeft
	playse SE_PIN
	applymovement LOCALID_LIBERTY_GRUNT, PW_Items_Movement_GruntNotice
	waitmovement 0
	msgbox PW_Items_Text_LibertyGrunt2, MSGBOX_DEFAULT
	applymovement LOCALID_LIBERTY_GRUNT, PW_Items_Movement_GruntApproach
	applymovement OBJ_EVENT_ID_PLAYER, PW_Items_Movement_PlayerStepUp
	waitmovement 0
	msgbox PW_Items_Text_LibertyGrunt3, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_PW_PLASMA_LIBERTY, PW_Items_Text_LibertyGruntDefeat
	msgbox PW_Items_Text_LibertyGrunt4, MSGBOX_DEFAULT
	applymovement LOCALID_LIBERTY_GRUNT, PW_Items_Movement_GruntFlee
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_LIBERTY_GRUNT
	applymovement LOCALID_LIBERTY_RICH, PW_Items_Movement_RichApproach
	waitmovement 0
	call PW_Items_EventScript_LibertyGive
	releaseall
PW_Items_EventScript_LibertyEnd:
	end

PW_Items_EventScript_LibertyStepRight:
	applymovement OBJ_EVENT_ID_PLAYER, PW_Items_Movement_StepRight
	waitmovement 0
	return
PW_Items_EventScript_LibertyStepLeft:
	applymovement OBJ_EVENT_ID_PLAYER, PW_Items_Movement_StepLeft
	waitmovement 0
	return

PW_Items_EventScript_LibertyGive:
	msgbox PW_Items_Text_LibertyRich2, MSGBOX_DEFAULT
	giveitem ITEM_LIBERTY_PASS
	goto_if_eq VAR_RESULT, FALSE, PW_Items_EventScript_LibertyNoRoom
	setflag {LIBERTY_GIVEN}
	msgbox PW_Items_Text_LibertyRich3, MSGBOX_DEFAULT
	msgbox PW_Items_Text_LibertyCapsule1, MSGBOX_DEFAULT
	giveitem ITEM_LOCK_CAPSULE
	msgbox PW_Items_Text_LibertyCapsule2, MSGBOX_DEFAULT
	return
PW_Items_EventScript_LibertyNoRoom:
	msgbox PW_Items_Text_LibertyNoRoom, MSGBOX_DEFAULT
	return

@ talking to the grunt before the scene plays (he's busy) or the rich man
PW_Items_EventScript_LibertyGrunt::
	lock
	msgbox PW_Items_Text_LibertyGrunt1, MSGBOX_DEFAULT
	release
	end
PW_Items_EventScript_LibertyRichMan::
	lock
	faceplayer
	goto_if_unset {LIBERTY_BEATEN}, PW_Items_EventScript_LibertyRichHelp
	goto_if_unset {LIBERTY_GIVEN}, PW_Items_EventScript_LibertyRichRetry
	msgbox PW_Items_Text_LibertyRichAfter, MSGBOX_DEFAULT
	release
	end
PW_Items_EventScript_LibertyRichHelp:
	msgbox PW_Items_Text_LibertyRich1, MSGBOX_DEFAULT
	release
	end
PW_Items_EventScript_LibertyRichRetry:
	call PW_Items_EventScript_LibertyGive
	release
	end

PW_Items_Movement_Cower:
	walk_in_place_faster_left
	walk_in_place_faster_left
	step_end
PW_Items_Movement_GruntNotice:
	face_down
	emote_exclamation_mark
	delay_16
	step_end
PW_Items_Movement_GruntApproach:
	walk_down
	walk_down
	step_end
PW_Items_Movement_PlayerStepUp:
	delay_16
	walk_up
	step_end
PW_Items_Movement_StepRight:
	walk_right
	face_up
	step_end
PW_Items_Movement_StepLeft:
	walk_left
	face_up
	step_end
PW_Items_Movement_GruntFlee:
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Items_Movement_RichApproach:
	walk_left
	walk_down
	face_down
	step_end

PW_Items_Text_LibertyGrunt1:
	.string "GRUNT: Come on, old man! TEAM PLASMA\\n"
	.string "is freeing POKéMON from rich folks\\p"
	.string "like you! So hand over that fancy\\n"
	.string "ticket of yours, too!$"
PW_Items_Text_LibertyRich1:
	.string "RICH MAN: P-please! That's my\\n"
	.string "LIBERTY PASS! Someone, help!$"
PW_Items_Text_LibertyGrunt2:
	.string "GRUNT: Huh? Who let a kid up here?\\n"
	.string "This floor's closed for business!$"
PW_Items_Text_LibertyGrunt3:
	.string "GRUNT: You want to play hero? Fine!\\n"
	.string "I'll liberate your POKéMON first!$"
PW_Items_Text_LibertyGruntDefeat:
	.string "No way! My POKéMON didn't want\\n"
	.string "to be liberated from you…$"
PW_Items_Text_LibertyGrunt4:
	.string "GRUNT: Grr… Keep your stupid ticket!\\n"
	.string "TEAM PLASMA won't forget this!$"
PW_Items_Text_LibertyRich2:
	.string "RICH MAN: Oh, thank goodness!\\n"
	.string "You were magnificent, young one!\\p"
	.string "That pass takes a boat from\\n"
	.string "CASTELIA's LIBERTY PIER to\\l"
	.string "LIBERTY GARDEN, a little island.\\p"
	.string "After today, I don't think I'll be\\n"
	.string "sailing anywhere for a while…\\p"
	.string "Please, take it! You've earned it\\n"
	.string "far more than I have.$"
PW_Items_Text_LibertyRich3:
	.string "RICH MAN: Show it to the sailor on\\n"
	.string "LIBERTY PIER, at the end of the\\l"
	.string "street by the harbor.\\p"
	.string "They say a rare POKéMON lives on\\n"
	.string "that island. Who knows what you'll\\l"
	.string "find there!$"
PW_Items_Text_LibertyCapsule1:
	.string "RICH MAN: Oh, and one more thing.\\n"
	.string "That GRUNT was after this, too.\\p"
	.string "It's a capsule I bought at an\\n"
	.string "auction. Nobody can open it!\\p"
	.string "Perhaps you'll have better luck.$"
PW_Items_Text_LibertyCapsule2:
	.string "RICH MAN: I've heard of a clown in an\\n"
	.string "office here in CASTELIA who says he\\l"
	.string "can open anything. MR. LOCK, I think\\l"
	.string "he calls himself.$"
PW_Items_Text_LibertyNoRoom:
	.string "RICH MAN: Oh dear, your BAG is full.\\n"
	.string "Come back once you've made room!$"
PW_Items_Text_LibertyRichAfter:
	.string "RICH MAN: The sailor on LIBERTY PIER\\n"
	.string "will take you to LIBERTY GARDEN.\\p"
	.string "Thank you again, young one!$"
''')
    # Spear Pillar's summit: with the Azure Flute (Cynthia's grandmother, after Sinnoh's Elite Four), a
    # staircase of light up to the Hall of Origin and Arceus
    sp = maps['SpearPillar']
    sp['coord_events'] = [c for c in sp.get('coord_events', []) if not c.get('pw_items')]
    for x in (13, 14, 15):
        sp['coord_events'].append({'type': 'trigger', 'x': x, 'y': 7, 'elevation': 0, 'var': 'VAR_TEMP_2',
                                   'var_value': '0', 'script': 'PW_Items_EventScript_AzureFlute', 'pw_items': True})
    script.append('''@ the Azure Flute at Spear Pillar's summit: the way up to the Hall of Origin
PW_Items_EventScript_AzureFlute::
	setvar VAR_TEMP_2, 1
	checkitem ITEM_AZURE_FLUTE
	goto_if_eq VAR_RESULT, FALSE, PW_Items_EventScript_AzureFluteEnd
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Items_Text_AzureFlute1, MSGBOX_DEFAULT
	closemessage
	playfanfare MUS_RG_POKE_FLUTE
	waitfanfare
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 3
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	playse SE_M_HEAL_BELL
	msgbox PW_Items_Text_AzureFlute2, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, PW_Items_Movement_ClimbStairs
	waitmovement 0
	playse SE_WARP_IN
	fadescreen FADE_TO_WHITE
	warpsilent MAP_HALL_OF_ORIGIN, 8, 30
	waitstate
	releaseall
PW_Items_EventScript_AzureFluteEnd:
	end

PW_Items_Movement_ClimbStairs:
	walk_slow_up
	walk_slow_up
	step_end

PW_Items_Text_AzureFlute1:
	.string "{PLAYER} played the AZURE FLUTE!$"
PW_Items_Text_AzureFlute2:
	.string "A soundless note rang out across\\n"
	.string "the sky…\\p"
	.string "A staircase of light appeared,\\n"
	.string "leading up into the heavens!$"
''')
    for m, mj in maps.items():
        save(m, mj)
    open('data/scripts/pw_items.inc', 'w').write('\n'.join(script))
    open('tools/pokemon_world/pw_items_spots.txt', 'w').write('\n'.join(report) + '\n')
    print(len(report), 'items placed,', n, 'hidden')


if __name__ == '__main__':
    main()
