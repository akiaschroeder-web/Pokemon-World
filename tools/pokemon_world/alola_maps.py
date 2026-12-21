#!/usr/bin/env python3
"""Pokémon World: the Alola story's own maps.

They go at the end of the map group gMapGroup_IndoorSixIsland_Frlg (map groups are numbered in an s8,
so there is no room for a group of their own). The nine Ultra Space worlds behind the Ultra Wormholes (Part 2), and (Part 3) the clearing behind
Celio's lab and the arena inside the giant wormhole. Each is a piece of an existing map (its blocks
copied, the outer ring made solid so nothing leads off it), tinted and rippling in the game
(src/pw_alola.c). Writes data/layouts/PwAlola_*/, data/maps/PwAlola_*/map.json, their entries in
layouts.json and map_groups.json, and src/data/pw_alola_worlds.h (what the C side needs per world).

Run from the repo root:  python3 tools/pokemon_world/alola_maps.py
"""
import json, os, shutil, struct

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
GROUP = 'gMapGroup_IndoorSixIsland_Frlg'

# name, source layout, crop (x, y, w, h) or None, arrival, return wormhole, Ultra Beast, species, music,
# map section, tint (r, g, b 0-31), hole index; island: (map, wormhole x, y, back x, y)
WORLDS = [
    ('UltraDeepSea', 'LAYOUT_SEAFLOOR_CAVERN_ROOM2', None, (4, 9), (3, 9), (11, 3), 'NIHILEGO',
     'MUS_STREAM_ALOLA_ULTRA_SPACE_WILDS', 'MAPSEC_ALTERING_CAVE_FRLG', (4, 14, 24),
     ('SixIsland_AlteringCave_Frlg', 7, 2, 7, 3)),
    ('UltraJungle', 'LAYOUT_ILEX_FOREST_HNS', (30, 8, 34, 22), (5, 5), (5, 4), (27, 4), 'BUZZWOLE',
     'MUS_STREAM_ALOLA_ULTRA_JUNGLE', 'MAPSEC_FIVE_ISLE_MEADOW', (22, 6, 26),
     ('FiveIsland_Meadow_Frlg', 3, 8, 3, 9)),
    ('UltraDesert', 'LAYOUT_ROUTE111', (10, 37, 26, 23), (3, 9), (3, 8), (12, 11), 'PHEROMOSA',
     'MUS_STREAM_ALOLA_ULTRA_DESERT', 'MAPSEC_PATTERN_BUSH', (24, 18, 30),
     ('SixIsland_PatternBush_Frlg', 4, 6, 4, 7)),
    ('UltraPlant', 'LAYOUT_ROUTE10_POWER_PLANT_BACK_ROOM_HNS', None, (3, 12), (2, 12), (12, 4), 'XURKITREE',
     'MUS_STREAM_ALOLA_ULTRA_PLANT', 'MAPSEC_BERRY_FOREST', (4, 22, 26),
     ('ThreeIsland_BerryForest_Frlg', 4, 24, 4, 25)),
    ('UltraCrater', 'LAYOUT_MT_CHIMNEY', (5, 4, 30, 20), (16, 16), (15, 16), (25, 3), 'CELESTEELA',
     'MUS_STREAM_ALOLA_ULTRA_CRATER', 'MAPSEC_SEVAULT_CANYON', (16, 8, 26),
     ('SevenIsland_SevaultCanyon_Frlg', 3, 39, 3, 40)),
    ('UltraForest', 'LAYOUT_FORTREE_CITY', None, (14, 14), (13, 14), (32, 4), 'KARTANA',
     'MUS_STREAM_ALOLA_ULTRA_FOREST', 'MAPSEC_CAPE_BRINK', (6, 24, 22),
     ('TwoIsland_CapeBrink_Frlg', 7, 13, 7, 14)),
    ('UltraRuin', 'LAYOUT_BURNED_TOWER_1F_HNS', None, (12, 19), (11, 19), (20, 8), 'GUZZLORD',
     'MUS_STREAM_ALOLA_ULTRA_RUIN', 'MAPSEC_ICEFALL_CAVE', (14, 4, 20),
     ('FourIsland_IcefallCave_B1F_Frlg', 17, 2, 17, 3)),
    ('UltraStoneWalls', 'LAYOUT_RUINS_OF_ALPH_WORDS_ROOM1_HNS', None, (10, 14), (10, 15), (10, 5), 'STAKATAKA',
     'MUS_STREAM_ALOLA_ULTRA_SPACE_WILDS', 'MAPSEC_TANOBY_RUINS', (26, 10, 24),
     ('SevenIsland_TanobyRuins_Frlg', 118, 4, 119, 4)),
    ('UltraStage', 'LAYOUT_CONTEST_HALL', None, (7, 9), (7, 10), (7, 5), 'BLACEPHALON',
     'MUS_STREAM_ALOLA_ULTRA_SPACE_WILDS', 'MAPSEC_MT_EMBER', (28, 8, 22),
     ('MtEmber_Exterior_Frlg', 39, 11, 39, 12)),
]


# Part 3: the clearing behind Celio's lab (Birth Island's rocks) and the arena inside the giant wormhole
# (the Sky Pillar's top). Their people are shown by the clearing's stage (VAR_PW_ALOLA_STEPS while the
# darkness lasts: 0 arrived, 1-3 a wave of Ultra Beasts out, 4 Solgaleo and Lunala out, 5 Necrozma out,
# 6 Necrozma fled into the portal).
STAGE = 'VarGet(VAR_PW_ALOLA_STEPS)'
CLEARING_OBJS = [
    # local suffix, gfx, x, y, facing (or movement), script, shown when   (x, y before the crop: crop + 4)
    # the cast stands two rows below the giant wormhole's mouth, so it stays on screen; the player joins at (11, 7)
    ('GIANT_WORMHOLE', 'OBJ_EVENT_GFX_PW_ALOLA_GIANT_WORMHOLE', 15, 8, 'FACE_DOWN', '0x0', 'DARK'),
    ('LUSAMINE', 'OBJ_EVENT_GFX_PW_ALOLA_LUSAMINE', 12, 11, 'FACE_UP', 'PW_Alola_EventScript_ClearingTalk', 'DARK'),
    ('LILLIE', 'OBJ_EVENT_GFX_PW_ALOLA_LILLIE', 14, 11, 'FACE_UP', 'PW_Alola_EventScript_ClearingTalk', 'DARK'),
    ('GLADION', 'OBJ_EVENT_GFX_PW_ALOLA_GLADION', 16, 11, 'FACE_UP', 'PW_Alola_EventScript_ClearingTalk', 'DARK'),
    ('HAU', 'OBJ_EVENT_GFX_PW_ALOLA_HAU', 18, 11, 'FACE_UP', 'PW_Alola_EventScript_ClearingTalk', 'DARK'),
    # the Ultra Beasts burst out of the wormhole's mouth (the script moves them there first) and land here,
    # always moving (walking in place)
    ('WAVE1_A', 'OBJ_EVENT_GFX_SPECIES(NIHILEGO)', 13, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 1'),
    ('WAVE1_B', 'OBJ_EVENT_GFX_SPECIES(PHEROMOSA)', 17, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 1'),
    ('WAVE2_A', 'OBJ_EVENT_GFX_SPECIES(KARTANA)', 13, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 2'),
    ('WAVE2_B', 'OBJ_EVENT_GFX_SPECIES(XURKITREE)', 17, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 2'),
    ('WAVE3_A', 'OBJ_EVENT_GFX_SPECIES(CELESTEELA)', 13, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 3'),
    ('WAVE3_B', 'OBJ_EVENT_GFX_SPECIES(GUZZLORD)', 17, 10, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 3'),
    # Solgaleo and Lunala, one each side; the one not claimed stays until Necrozma takes it
    ('SOLGALEO', 'OBJ_EVENT_GFX_SPECIES(SOLGALEO)', 11, 10, 'WALK_IN_PLACE_DOWN', 'PW_Alola_EventScript_ClaimSolgaleo',
     f'DARK && ({STAGE} == 4 || ({STAGE} == 5 && VarGet(VAR_PW_ALOLA_LEGEND) == SPECIES_LUNALA))'),
    ('LUNALA', 'OBJ_EVENT_GFX_SPECIES(LUNALA)', 19, 10, 'WALK_IN_PLACE_DOWN', 'PW_Alola_EventScript_ClaimLunala',
     f'DARK && ({STAGE} == 4 || ({STAGE} == 5 && VarGet(VAR_PW_ALOLA_LEGEND) == SPECIES_SOLGALEO))'),
    ('NECROZMA', 'OBJ_EVENT_GFX_SPECIES(NECROZMA)', 15, 9, 'WALK_IN_PLACE_DOWN', '0x0', f'DARK && {STAGE} == 5'),
]
ARENA_OBJS = [
    # talk to Necrozma to start; a rock over the tower's door; an upside-down portal back to the clearing
    ('ARENA_NECROZMA', 'OBJ_EVENT_GFX_SPECIES(NECROZMA)', 13, 6, 'WALK_IN_PLACE_DOWN', 'PW_Alola_EventScript_Arena',
     'DARK && FINALE < FINALE_DONE'),
    ('ARENA_ROCK', 'OBJ_EVENT_GFX_PUSHABLE_BOULDER', 16, 14, 'FACE_DOWN', 'PW_Alola_EventScript_ArenaRock', 'TRUE'),
    ('ARENA_EXIT', 'OBJ_EVENT_GFX_PW_ALOLA_ULTRA_WORMHOLE_OUT', 13, 17, 'FACE_DOWN', 'PW_Alola_EventScript_ArenaExit',
     'DARK && FINALE < FINALE_DONE'),
]
EXTRA_MAPS = [
    # name, source layout, crop, music, map section, objects
    ('Clearing', 'LAYOUT_BIRTH_ISLAND_EXTERIOR_FRLG', (4, 4, 24, 22), 'MUS_STREAM_ALOLA_ULTRA_SPACE', 'MAPSEC_ONE_ISLAND',
     CLEARING_OBJS),
    ('Arena', 'LAYOUT_SKY_PILLAR_TOP_CLEAN', None, 'MUS_STREAM_ALOLA_ULTRA_MEGALOPOLIS', 'MAPSEC_ONE_ISLAND', ARENA_OBJS),
]
EXTRA_VIS = [(f'{"CLEARING_" if m == "Clearing" else ""}{o[0]}', o[6]) for m, *_r, objs in EXTRA_MAPS for o in objs]


def snake(name):
    out = ''
    for i, c in enumerate(name):
        if c.isupper() and i:
            out += '_'
        out += c.upper()
    return out


def load_json(p):
    return json.load(open(os.path.join(ROOT, p), encoding='utf-8'))


def save_json(p, j):
    with open(os.path.join(ROOT, p), 'w', encoding='utf-8') as f:
        json.dump(j, f, indent=2, ensure_ascii=False)
        f.write('\n')


def make_layout(layouts, name, src_id, crop):
    src = next(l for l in layouts['layouts'] if l.get('id') == src_id)
    W, H = src['width'], src['height']
    blk = open(os.path.join(ROOT, src['blockdata_filepath']), 'rb').read()
    x0, y0, w, h = crop if crop else (0, 0, W, H)
    out = bytearray()
    for y in range(y0, y0 + h):
        for x in range(x0, x0 + w):
            v = struct.unpack_from('<H', blk, (y * W + x) * 2)[0]
            if crop and (x == x0 or y == y0 or x == x0 + w - 1 or y == y0 + h - 1):
                v = (v & 0xF3FF) | (1 << 10)      # the outer ring is solid
            out += struct.pack('<H', v)
    d = f'data/layouts/PwAlola_{name}'
    os.makedirs(os.path.join(ROOT, d), exist_ok=True)
    open(os.path.join(ROOT, d, 'map.bin'), 'wb').write(out)
    shutil.copy(os.path.join(ROOT, src['border_filepath']), os.path.join(ROOT, d, 'border.bin'))
    lid = f'LAYOUT_PW_ALOLA_{snake(name)}'
    entry = {'id': lid, 'name': f'PwAlola_{name}_Layout', 'width': w, 'height': h,
             'primary_tileset': src['primary_tileset'], 'secondary_tileset': src['secondary_tileset'],
             'border_filepath': f'{d}/border.bin', 'blockdata_filepath': f'{d}/map.bin',
             'layout_version': src.get('layout_version', 'emerald')}
    for k in ('border_width', 'border_height'):
        if k in src:
            entry[k] = src[k]
    layouts['layouts'] = [l for l in layouts['layouts'] if l.get('id') != lid] + [entry]
    return lid


def set_tile_elevations(layouts, lid, objects):
    """each object takes its tile's elevation: on a mismatch with the ground beside it the player can't reach it
    (Kartana's return wormhole stood at 3 on Fortree's height-4 boards)"""
    lay = next(l for l in layouts['layouts'] if l.get('id') == lid)
    with open(lay['blockdata_filepath'], 'rb') as f:
        b = f.read()
    for o in objects:
        e = struct.unpack_from('<H', b, 2 * (o['y'] * lay['width'] + o['x']))[0] >> 12
        if e not in (0, 15):
            o['elevation'] = e


def obj(local, gfx, x, y, script, face='FACE_DOWN', flag='0'):
    return {'local_id': local, 'type': 'object', 'graphics_id': gfx, 'x': x, 'y': y, 'elevation': 3,
            'movement_type': f'MOVEMENT_TYPE_{face}', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0', 'script': script,
            'flag': flag}


# scenes that start when the player walks up to them: the clearing's starts at the end of the narrow path
COORDS = {
    'Clearing': [{'type': 'trigger', 'x': 11, 'y': 13, 'elevation': 0, 'var': 'VAR_TEMP_0', 'var_value': '0',
                  'script': 'PW_Alola_EventScript_ClearingArrive'}]
               + [{'type': 'trigger', 'x': x, 'y': 20, 'elevation': 0, 'var': 'VAR_TEMP_F', 'var_value': '0',
                   'script': 'PW_Alola_EventScript_ClearingExit'} for x in (10, 11, 12)]
               # once Necrozma has fled into it: the giant wormhole's mouth leads into its realm
               + [{'type': 'trigger', 'x': x, 'y': 5, 'elevation': 0, 'var': 'VAR_PW_ALOLA_STEPS', 'var_value': '6',
                   'script': 'PW_Alola_EventScript_IntoThePortalNow'} for x in (10, 11, 12)],
}


def make_map(name, layout_id, music, mapsec, objects):
    mid = f'MAP_PW_ALOLA_{snake(name)}'
    j = {'id': mid, 'name': f'PwAlola_{name}', 'layout': layout_id, 'music': music, 'region': 'REGION_KANTO',
         'region_map_section': mapsec, 'requires_flash': False, 'weather': 'WEATHER_NONE',
         'map_type': 'MAP_TYPE_INDOOR', 'allow_cycling': False, 'allow_escaping': False, 'allow_running': True,
         'show_map_name': False, 'floor_number': 0, 'battle_scene': 'MAP_BATTLE_SCENE_NORMAL', 'connections': 0,
         'object_events': objects, 'warp_events': [], 'coord_events': COORDS.get(name, []), 'bg_events': []}
    os.makedirs(os.path.join(ROOT, 'data/maps', f'PwAlola_{name}'), exist_ok=True)
    save_json(f'data/maps/PwAlola_{name}/map.json', j)
    return mid


# One Island in the darkness: a break in the trees west of Celio's Network Center (behind it, from the plaza),
# leading north to the clearing (the trigger at the top, an arrow on the way in: src/pw_alola.c)
GRASS = 0x3010                    # the plaza's grass (elevation 3, walkable)
DARK_ONE_ISLAND_EDITS = {
    (11, 6): GRASS, (10, 6): GRASS,                                   # through the cliff edge by the plaza
    (9, 2): GRASS, (10, 2): GRASS, (9, 3): GRASS, (10, 3): GRASS,     # the tree column 9-10, cleared
    (9, 4): GRASS, (10, 4): GRASS, (9, 5): GRASS, (10, 5): GRASS,
    (8, 3): 0x0417, (8, 4): 0x041F, (8, 5): 0x0427,                   # the trees left standing: their right edge
}


def make_dark_one_island(layouts):
    src = next(l for l in layouts['layouts'] if l.get('id') == 'LAYOUT_ONE_ISLAND')
    W = src['width']
    blk = bytearray(open(os.path.join(ROOT, src['blockdata_filepath']), 'rb').read())
    for (x, y), v in DARK_ONE_ISLAND_EDITS.items():
        struct.pack_into('<H', blk, (y * W + x) * 2, v)
    d = 'data/layouts/PwAlola_OneIslandDark'
    os.makedirs(os.path.join(ROOT, d), exist_ok=True)
    open(os.path.join(ROOT, d, 'map.bin'), 'wb').write(blk)
    shutil.copy(os.path.join(ROOT, src['border_filepath']), os.path.join(ROOT, d, 'border.bin'))
    entry = dict(src)
    entry.update({'id': 'LAYOUT_PW_ALOLA_ONE_ISLAND_DARK', 'name': 'PwAlola_OneIslandDark_Layout',
                  'border_filepath': f'{d}/border.bin', 'blockdata_filepath': f'{d}/map.bin'})
    layouts['layouts'] = [l for l in layouts['layouts'] if l.get('id') != entry['id']] + [entry]


def main():
    layouts = load_json('data/layouts/layouts.json')
    groups = load_json('data/maps/map_groups.json')
    names, rows = [], []
    for i, (name, src, crop, arr, ret, ub, species, music, mapsec, tint, island) in enumerate(WORLDS):
        lid = make_layout(layouts, name, src, crop)
        up = snake(name)
        objects = [obj(f'LOCALID_PW_ALOLA_{up}_RETURN', 'OBJ_EVENT_GFX_PW_ALOLA_ULTRA_WORMHOLE', ret[0], ret[1],
                       'PW_Alola_EventScript_UltraReturn'),
                   obj(f'LOCALID_PW_ALOLA_{up}_BEAST', f'OBJ_EVENT_GFX_SPECIES({species})', ub[0], ub[1],
                       'PW_Alola_EventScript_UltraBeast', flag=f'FLAG_ALOLA_VIS_HOLE_BEAST_{i}')]
        set_tile_elevations(layouts, lid, objects)
        mid = make_map(name, lid, music, mapsec, objects)
        names.append(f'PwAlola_{name}')
        rows.append((mid, species, tint, arr, island))
    for name, src, crop, music, mapsec, objs in EXTRA_MAPS:
        lid = make_layout(layouts, name, src, crop)
        pre = 'CLEARING_' if name == 'Clearing' else ''
        dx, dy = (crop[0], crop[1]) if crop else (0, 0)
        objects = [obj(f'LOCALID_PW_ALOLA_{pre}{o[0]}', o[1], o[2] - dx, o[3] - dy, o[5], face=o[4],
                       flag=f'FLAG_ALOLA_VIS_{pre}{o[0]}') for o in objs]
        make_map(name, lid, music, mapsec, objects)
        names.append(f'PwAlola_{name}')
    make_dark_one_island(layouts)
    groups.pop('gMapGroup_PwAlola', None)
    if 'gMapGroup_PwAlola' in groups['group_order']:
        groups['group_order'].remove('gMapGroup_PwAlola')
    groups[GROUP] = [m for m in groups[GROUP] if not m.startswith('PwAlola_')] + names
    save_json('data/layouts/layouts.json', layouts)
    save_json('data/maps/map_groups.json', groups)
    with open(os.path.join(ROOT, 'src/data/pw_alola_worlds.h'), 'w', encoding='utf-8') as f:
        f.write('// Generated by tools/pokemon_world/alola_maps.py; do not edit.\n'
                '// The Ultra Space worlds (one per Ultra Wormhole, ALOLA_HOLE_*): the map, its Ultra Beast and tint.\n\n'
                'static const struct AlolaWorld sAlolaWorlds[ALOLA_HOLE_COUNT] =\n{\n')
        for mid, species, (r, g, b), arr, island in rows:
            f.write(f'    {{{mid}, SPECIES_{species}, RGB({r}, {g}, {b})}},\n')
        f.write('};\n')
    print(len(rows), 'worlds')


if __name__ == '__main__':
    main()
