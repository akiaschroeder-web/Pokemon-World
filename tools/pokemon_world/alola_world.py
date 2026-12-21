#!/usr/bin/env python3
"""Pokémon World: places the Alola story's people, trigger tiles and hidden Z-Crystals in the Sevii maps.

Every person, trigger and item here goes into its map.json (replacing what an earlier run put there:
objects by their LOCALID_PW_ALOLA_ local id, triggers and signs by their PW_Alola_ script, hidden items
by their FLAG_PW_ALOLA_ flag). A person's flag and a trigger's "var" are computed flags
(FLAG_ALOLA_VIS_START on, include/constants/flags.h): the conditions below become
src/data/pw_alola_vis.h, which src/pw_alola.c asks. For a person the condition says when it is SHOWN;
for a trigger, when it FIRES.

Conditions are C expressions over src/pw_alola.c's helpers: STATE (VAR_PW_ALOLA), FINALE, HOLES,
BEATEN(TRAINER suffix), HOLE(n), DARK, CHALLENGE, FlagGet(...), FestivalOpen(), AllCaptains(),
AllKahunas(), AllHolesClosed().

Run from the repo root:  python3 tools/pokemon_world/alola_world.py
"""
import json, os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
OBJS, TRIGS, HIDDEN = [], [], []
GFX = 'OBJ_EVENT_GFX_PW_ALOLA_'


_LAYOUTS = None


def tile_elevation(layout, x, y):
    """elevation of the map tile at x,y (None for 0/15, which suit any height, or off the map)"""
    global _LAYOUTS
    import json as _j, struct as _s
    if _LAYOUTS is None:
        _LAYOUTS = {l['id']: l for l in _j.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}
    lay = _LAYOUTS.get(layout)
    if not lay or not (0 <= x < lay['width'] and 0 <= y < lay['height']):
        return None
    with open(lay['blockdata_filepath'], 'rb') as f:
        b = f.read()
    e = _s.unpack_from('<H', b, 2 * (y * lay['width'] + x))[0] >> 12
    return None if e in (0, 15) else e


def obj(map_, name, gfx, x, y, face, script, show, sight=0, elevation=None):
    OBJS.append(dict(map=map_, name=name, gfx=gfx, x=x, y=y, face=face, script=script, show=show, sight=sight,
                     elevation=elevation))


def trig(map_, name, tiles, script, fires):
    TRIGS.append(dict(map=map_, name=name, tiles=tiles, script=script, fires=fires))


def hidden(map_, x, y, item, flag):
    HIDDEN.append(dict(map=map_, x=x, y=y, item=item, flag=flag))


def item_ball(map_, name, x, y, flag, script):
    OBJS.append(dict(map=map_, name=name, gfx='OBJ_EVENT_GFX_ITEM_BALL', x=x, y=y, face='FACE_DOWN', script=script,
                     show=None, sight=0, elevation=None, flag=flag))


S = 'PW_Alola_EventScript_'
CH = 'STATE == ALOLA_CHALLENGE && !DARK'            # during the Island Challenge
ON = 'STATE >= ALOLA_CHALLENGE && !DARK'            # from the challenge on
GRUNTS = 'STATE == ALOLA_CHALLENGE && !DARK'
TOWER = 'STATE == ALOLA_CHALLENGE && !DARK && BEATEN(GUZMA) && !FlagGet(FLAG_PW_ALOLA_KUKUI_DONE)'

# ------------------------------------------------------------------ Part 1: One Island, the festival
obj('OneIsland_Frlg', 'ONE_ISLAND_KUKUI', GFX + 'KUKUI', 14, 10, 'FACE_DOWN', S + 'FestivalKukui',
    'FestivalOpen() && !DARK && (STATE == ALOLA_NONE || (STATE == ALOLA_CHALLENGE && !BEATEN(HALA)))')
obj('OneIsland_Frlg', 'ONE_ISLAND_HAU', GFX + 'HAU', 15, 10, 'FACE_DOWN', S + 'FestivalHau',
    'FestivalOpen() && !DARK && STATE == ALOLA_NONE')
obj('OneIsland_Frlg', 'ONE_ISLAND_HALA', GFX + 'HALA', 9, 13, 'FACE_RIGHT', S + 'Hala',
    'FestivalOpen() && !DARK')

# Kindle Road, Mt. Ember, Treasure Beach
obj('OneIsland_KindleRoad_Frlg', 'KINDLE_ILIMA', GFX + 'ILIMA', 12, 16, 'FACE_UP', S + 'Ilima', ON)
obj('OneIsland_KindleRoad_Frlg', 'KINDLE_GRUNT_1', GFX + 'SKULL_GRUNT_M', 9, 72, 'FACE_LEFT', S + 'GruntKindle1',
    GRUNTS, sight=1)
obj('OneIsland_KindleRoad_Frlg', 'KINDLE_GRUNT_2', GFX + 'SKULL_GRUNT_F', 16, 71, 'FACE_LEFT', S + 'GruntKindle2',
    GRUNTS, sight=2)
hidden('OneIsland_KindleRoad_Frlg', 14, 15, 'ITEM_SNORLIUM_Z', 'FLAG_PW_ALOLA_HIDDEN_SNORLIUM')
obj('MtEmber_Exterior_Frlg', 'EMBER_KIAWE', GFX + 'KIAWE', 26, 46, 'FACE_DOWN', S + 'Kiawe', ON)
obj('OneIsland_TreasureBeach_Frlg', 'BEACH_TAPU_KOKO', 'OBJ_EVENT_GFX_SPECIES(TAPU_KOKO)', 23, 32, 'FACE_LEFT',
    S + 'TapuKoko', 'STATE >= ALOLA_CHALLENGE && !DARK && !FlagGet(FLAG_PW_ALOLA_TAPU_KOKO)')

# Two Island
obj('TwoIsland_JoyfulGameCorner_Frlg', 'GAME_CORNER_SOPHOCLES', GFX + 'SOPHOCLES', 10, 6, 'FACE_UP',
    S + 'Sophocles', ON)
obj('TwoIsland_CapeBrink_Frlg', 'CAPE_GRUNT', GFX + 'SKULL_GRUNT_M', 8, 35, 'FACE_LEFT', S + 'GruntCape', GRUNTS,
    sight=1)

# Three Island
obj('ThreeIsland_BondBridge_Frlg', 'BRIDGE_LANA', GFX + 'LANA', 45, 11, 'FACE_UP', S + 'Lana', ON)
obj('ThreeIsland_BondBridge_Frlg', 'BRIDGE_GRUNT', GFX + 'SKULL_GRUNT_F', 40, 9, 'FACE_DOWN', S + 'GruntBridge',
    GRUNTS, sight=1)
obj('ThreeIsland_BerryForest_Frlg', 'FOREST_MALLOW', GFX + 'MALLOW', 48, 25, 'FACE_DOWN', S + 'Mallow', ON)
obj('ThreeIsland_BerryForest_Frlg', 'FOREST_TAPU_LELE', 'OBJ_EVENT_GFX_SPECIES(TAPU_LELE)', 15, 5, 'FACE_DOWN',
    S + 'TapuLele', 'STATE >= ALOLA_CHALLENGE && !DARK && !FlagGet(FLAG_PW_ALOLA_TAPU_LELE)')
HAU2 = ('STATE == ALOLA_CHALLENGE && !DARK && BEATEN(LANA) && BEATEN(MALLOW) && FlagGet(FLAG_PW_ALOLA_REVEAL) '
        '&& !FlagGet(FLAG_PW_ALOLA_HAU_2_DONE)')
obj('ThreeIsland_Frlg', 'THREE_ISLAND_HAU', GFX + 'HAU', 11, 30, 'FACE_DOWN', S + 'Hau2Talk', HAU2)
trig('ThreeIsland_Frlg', 'HAU_2', [(10, 34), (11, 34), (12, 34)], S + 'Hau2', HAU2)

# Four Island
obj('FourIsland_Frlg', 'FOUR_ISLAND_GRUNT', GFX + 'SKULL_GRUNT_M', 39, 13, 'FACE_LEFT', S + 'GruntFour', GRUNTS,
    sight=2)
obj('FourIsland_IcefallCave_Back_Frlg', 'ICEFALL_OLIVIA', GFX + 'OLIVIA', 12, 17, 'FACE_UP', S + 'Olivia', ON)
item_ball('FourIsland_IcefallCave_Back_Frlg', 'ICEFALL_ICIUM', 9, 17, 'FLAG_PW_ALOLA_ITEM_ICIUM', S + 'ItemIcium')

# Five Island
HAU3 = 'STATE == ALOLA_CHALLENGE && !DARK && BEATEN(OLIVIA) && !FlagGet(FLAG_PW_ALOLA_HAU_3_DONE)'
obj('FiveIsland_Frlg', 'FIVE_ISLAND_HAU', GFX + 'HAU', 12, 10, 'FACE_DOWN', S + 'Hau3Talk', HAU3)
trig('FiveIsland_Frlg', 'HAU_3', [(11, 13), (12, 13), (13, 13)], S + 'Hau3', HAU3)
obj('FiveIsland_Meadow_Frlg', 'MEADOW_GRUNT', GFX + 'SKULL_GRUNT_F', 19, 20, 'FACE_LEFT', S + 'GruntMeadow', GRUNTS,
    sight=1)
hidden('FiveIsland_Meadow_Frlg', 19, 6, 'ITEM_LYCANIUM_Z', 'FLAG_PW_ALOLA_HIDDEN_LYCANIUM')
obj('FiveIsland_ResortGorgeous_Frlg', 'RESORT_MINA', GFX + 'MINA', 28, 4, 'FACE_DOWN', S + 'Mina', ON)
obj('FiveIsland_ResortGorgeous_Frlg', 'RESORT_GRUNT', GFX + 'SKULL_GRUNT_M', 66, 14, 'FACE_LEFT', S + 'GruntLostCave',
    GRUNTS, sight=2)
obj('FiveIsland_LostCave_Room14_Frlg', 'LOST_CAVE_ACEROLA', GFX + 'ACEROLA', 5, 3, 'FACE_DOWN', S + 'Acerola', ON)
hidden('FiveIsland_LostCave_Room10_Frlg', 8, 3, 'ITEM_MIMIKIUM_Z', 'FLAG_PW_ALOLA_HIDDEN_MIMIKIUM')
obj('FiveIsland_WaterLabyrinth_Frlg', 'LABYRINTH_TAPU_FINI', 'OBJ_EVENT_GFX_SPECIES(TAPU_FINI)', 67, 9, 'FACE_LEFT',
    S + 'TapuFini', 'STATE >= ALOLA_CHALLENGE && !DARK && !FlagGet(FLAG_PW_ALOLA_TAPU_FINI)')
hidden('FiveIsland_House1_Frlg', 0, 6, 'ITEM_EEVIUM_Z', 'FLAG_PW_ALOLA_HIDDEN_EEVIUM')

# Six Island
obj('SixIsland_WaterPath_Frlg', 'WATER_PATH_GRUNT', GFX + 'SKULL_GRUNT_F', 17, 70, 'FACE_LEFT', S + 'GruntWaterPath',
    GRUNTS, sight=1)
PLUMERIA = 'STATE == ALOLA_CHALLENGE && !DARK && !BEATEN(PLUMERIA)'
obj('SixIsland_WaterPath_Frlg', 'WATER_PATH_PLUMERIA', GFX + 'PLUMERIA', 8, 86, 'FACE_UP', S + 'PlumeriaTalk', PLUMERIA)
trig('SixIsland_WaterPath_Frlg', 'PLUMERIA', [(7, 84), (8, 84)], S + 'Plumeria', PLUMERIA)
obj('SixIsland_RuinValley_Frlg', 'RUIN_VALLEY_NANU', GFX + 'NANU', 28, 27, 'FACE_DOWN', S + 'Nanu', ON)
obj('SixIsland_RuinValley_Frlg', 'RUIN_VALLEY_TAPU_BULU', 'OBJ_EVENT_GFX_SPECIES(TAPU_BULU)', 5, 34, 'FACE_DOWN',
    S + 'TapuBulu', 'STATE >= ALOLA_CHALLENGE && !DARK && !FlagGet(FLAG_PW_ALOLA_TAPU_BULU)')
obj('SixIsland_GreenPath_Frlg', 'GREEN_PATH_GRUNT', GFX + 'SKULL_GRUNT_M', 66, 12, 'FACE_UP', S + 'GruntGreenPath',
    GRUNTS, sight=1)
obj('SixIsland_OutcastIsland_Frlg', 'OUTCAST_GRUNT', GFX + 'SKULL_GRUNT_F', 9, 22, 'FACE_LEFT', S + 'GruntOutcast',
    GRUNTS, sight=1)

# Seven Island
obj('SevenIsland_SevaultCanyon_Entrance_Frlg', 'CANYON_ENTRANCE_GRUNT', GFX + 'SKULL_GRUNT_M', 9, 2, 'FACE_LEFT',
    S + 'GruntCanyonEntrance', GRUNTS, sight=1)
obj('SevenIsland_SevaultCanyon_Frlg', 'CANYON_GRUNT', GFX + 'SKULL_GRUNT_F', 16, 16, 'FACE_LEFT', S + 'GruntCanyon',
    GRUNTS, sight=1)
obj('SevenIsland_SevaultCanyon_Frlg', 'CANYON_HAPU', GFX + 'HAPU', 14, 65, 'FACE_UP', S + 'Hapu', ON)
item_ball('SevenIsland_SevaultCanyon_Frlg', 'CANYON_DRAGONIUM', 4, 26, 'FLAG_PW_ALOLA_ITEM_DRAGONIUM',
          S + 'ItemDragonium')
hidden('SevenIsland_SevaultCanyon_Frlg', 18, 4, 'ITEM_KOMMONIUM_Z', 'FLAG_PW_ALOLA_HIDDEN_KOMMONIUM')
obj('SevenIsland_TrainerTower_Frlg', 'TOWER_GROUNDS_GRUNT', GFX + 'SKULL_GRUNT_M', 59, 37, 'FACE_LEFT', S + 'GruntTower',
    GRUNTS, sight=4)
GUZMA = 'STATE == ALOLA_CHALLENGE && !DARK && AllKahunas() && !BEATEN(GUZMA)'
obj('SevenIsland_TrainerTower_Frlg', 'TOWER_GROUNDS_GUZMA', GFX + 'GUZMA', 57, 30, 'FACE_DOWN', S + 'GuzmaTalk', GUZMA)
trig('SevenIsland_TrainerTower_Frlg', 'GUZMA', [(55, 34), (56, 34), (57, 34), (58, 34), (59, 34)], S + 'Guzma', GUZMA)

# the Trainer Tower: the Elite Four (floors 2, 4, 6, 8) and Kukui on the roof
for floor, who, gfx in [(2, 'MOLAYNE', 'MOLAYNE'), (4, 'OLIVIA_E4', 'OLIVIA'), (6, 'ACEROLA_E4', 'ACEROLA'),
                        (8, 'KAHILI', 'KAHILI')]:
    camel = ''.join(p.capitalize() for p in who.split('_'))
    obj(f'TrainerTower_{floor}F_Frlg', f'TOWER_{floor}F_{who}', GFX + gfx, 12, 12, 'FACE_DOWN', S + camel + 'Talk',
        TOWER)
    trig(f'TrainerTower_{floor}F_Frlg', f'TOWER_{who}', [(9, 13)], S + camel, f'{TOWER} && !BEATEN({who})')
obj('TrainerTower_Roof_Frlg', 'TOWER_ROOF_KUKUI', GFX + 'KUKUI', 13, 8, 'FACE_RIGHT', S + 'KukuiRoofTalk', TOWER)
obj('TrainerTower_Roof_Frlg', 'TOWER_ROOF_HAU', GFX + 'HAU', 13, 6, 'FACE_DOWN', '0x0', 'FALSE')   # addobject only
trig('TrainerTower_Roof_Frlg', 'KUKUI_ROOF', [(4, 7), (5, 6)], S + 'KukuiRoof', TOWER)


# ------------------------------------------------------------------ Part 2: the Ultra Wormholes
REVEAL = 'STATE >= ALOLA_CHALLENGE && !DARK && BEATEN(MALLOW) && !FlagGet(FLAG_PW_ALOLA_REVEAL)'
for name, gfx, x, y in [('LUSAMINE', 'LUSAMINE', 12, 28), ('LILLIE', 'LILLIE', 11, 29), ('GLADION', 'GLADION', 13, 29),
                        ('AETHER_M', 'AETHER_M', 9, 28), ('AETHER_F', 'AETHER_F', 15, 28)]:
    obj('ThreeIsland_Frlg', f'REVEAL_{name}', GFX + gfx, x, y, 'FACE_DOWN', S + 'RevealTalk', REVEAL)
obj('ThreeIsland_Frlg', 'REVEAL_HAU', GFX + 'HAU', 11, 34, 'FACE_UP', '0x0', 'FALSE')   # addobject only
trig('ThreeIsland_Frlg', 'REVEAL', [(7, 31), (8, 31), (9, 31), (10, 31), (11, 31), (13, 31), (14, 31), (16, 31)],
     S + 'Reveal', REVEAL)

import importlib.util as _u
_spec = _u.spec_from_file_location('alola_maps', os.path.join(os.path.dirname(__file__), 'alola_maps.py'))
_maps = _u.module_from_spec(_spec)
_spec.loader.exec_module(_maps)
for i, w in enumerate(_maps.WORLDS):
    island, wx, wy = w[10][0], w[10][1], w[10][2]
    obj(island, f'WORMHOLE_{w[6]}', GFX + 'ULTRA_WORMHOLE', wx, wy, 'FACE_DOWN', S + f'Wormhole{i}',
        f'FlagGet(FLAG_PW_ALOLA_REVEAL) && !HOLE({i}) && !DARK')
EXTRA_VIS = [(f'HOLE_BEAST_{i}', f'!HOLE({i})') for i in range(len(_maps.WORLDS))]

obj('SixIsland_PatternBush_Frlg', 'PATTERN_BUSH_GLADION', GFX + 'GLADION', 4, 8, 'FACE_DOWN', S + 'Gladion',
    'FlagGet(FLAG_PW_ALOLA_REVEAL) && !DARK && !FlagGet(FLAG_PW_ALOLA_GLADION_GIFT)')

ENDING = ('FlagGet(FLAG_PW_ALOLA_REVEAL) && AllHolesClosed() && !FlagGet(FLAG_PW_ALOLA_WORMHOLES_ENDING) && !DARK')
for name, gfx, x, y in [('LUSAMINE', 'LUSAMINE', 12, 12), ('LILLIE', 'LILLIE', 11, 12), ('GLADION', 'GLADION', 13, 12)]:
    obj('OneIsland_Frlg', f'ONE_ISLAND_END_{name}', GFX + gfx, x, y, 'FACE_DOWN', S + 'WormholesDoneTalk', ENDING)


# ------------------------------------------------------------------ Part 3: Darkness over One Island
EXTRA_VIS += _maps.EXTRA_VIS
PATCHES = []   # (map, script of an existing person, shown when): the islanders go indoors in the darkness


def patch(map_, script, show):
    PATCHES.append((map_, script, show))


patch('OneIsland_Frlg', 'OneIsland_EventScript_OldMan', '!DARK')
patch('OneIsland_Frlg', 'OneIsland_EventScript_BaldingMan', '!DARK')
patch('OneIsland_House1_Frlg', 'OneIsland_House1_EventScript_OldMan', '!DARK')
patch('OneIsland_PokemonCenter_1F_Frlg', 'OneIsland_PokemonCenter_1F_EventScript_Celio', '!DARK')
obj('OneIsland_House1_Frlg', 'DARK_OLD_MAN', 'OBJ_EVENT_GFX_OLD_MAN_1', 4, 5, 'FACE_DOWN', S + 'DarkOldMan', 'DARK')
obj('OneIsland_House2_Frlg', 'DARK_WOMAN', 'OBJ_EVENT_GFX_WOMAN_1_FRLG', 2, 5, 'FACE_RIGHT', S + 'DarkWoman', 'DARK')
obj('OneIsland_House2_Frlg', 'DARK_BOY', 'OBJ_EVENT_GFX_LITTLE_BOY_FRLG', 3, 5, 'FACE_LEFT', S + 'DarkBoy', 'DARK')
obj('OneIsland_PokemonCenter_1F_Frlg', 'DARK_CELIO', 'OBJ_EVENT_GFX_CELIO', 15, 6, 'FACE_DOWN', S + 'DarkCelio', 'DARK')
obj('OneIsland_PokemonCenter_1F_Frlg', 'DARK_NURSE_AIDE', 'OBJ_EVENT_GFX_NURSE_FRLG', 4, 3, 'FACE_DOWN', S + 'DarkNurse',
    'DARK')
trig('OneIsland_Frlg', 'TO_CLEARING', [(9, 2), (10, 2)], S + 'ToClearing', 'DARK')   # the break in the trees
DARKEND = 'FINALE == FINALE_DONE && !FlagGet(FLAG_PW_ALOLA_DARK_DONE)'
for name, gfx, x, y in [('LUSAMINE', 'LUSAMINE', 12, 12), ('LILLIE', 'LILLIE', 11, 12), ('GLADION', 'GLADION', 13, 12),
                        ('HAU', 'HAU', 14, 12)]:
    obj('OneIsland_Frlg', f'ONE_ISLAND_DARKEND_{name}', GFX + gfx, x, y, 'FACE_DOWN', S + 'DarkEndTalk', DARKEND)


# ------------------------------------------------------------------ Part 4: the Cosmog Egg
EGGSCENE = 'EGG == EGG_CALLED'
patch('Route30_MrPokemonsHouse_Hns', 'MrPokemonHouse_EventScript_MrPokemon_Hns', f'!({EGGSCENE})')
# Oak (the object with no script) is hidden while he's kidnapped (the Shadow story)
patch('Route30_MrPokemonsHouse_Hns', 'NULL', f'!({EGGSCENE}) && !FlagGet(FLAG_PW_OAK_KIDNAPPED)')
obj('Route30_MrPokemonsHouse_Hns', 'EGG_KUKUI', GFX + 'KUKUI', 6, 6, 'FACE_DOWN', S + 'EggTalk', EGGSCENE)
obj('Route30_MrPokemonsHouse_Hns', 'EGG_MR_POKEMON', 'OBJ_EVENT_GFX_GENTLEMAN', 5, 4, 'FACE_DOWN', S + 'EggTalk', EGGSCENE)
obj('Route30_MrPokemonsHouse_Hns', 'EGG_OAK', 'OBJ_EVENT_GFX_PROF_OAK', 8, 5, 'FACE_LEFT', S + 'EggTalk',
    f'{EGGSCENE} && !FlagGet(FLAG_PW_OAK_KIDNAPPED)')
trig('Route30_MrPokemonsHouse_Hns', 'EGG_SCENE', [(4, 7), (5, 7), (6, 7), (4, 8), (6, 8)], S + 'EggScene', EGGSCENE)
obj('OneIsland_Harbor_Frlg', 'HARBOR_SAILOR', 'OBJ_EVENT_GFX_SAILOR_FRLG', 7, 4, 'FACE_DOWN', S + 'EggSailor',
    f'{EGGSCENE} && !FlagGet(FLAG_SYS_POKENAV_GET)')


# ------------------------------------------------------------------ output

def load(m):
    return json.load(open(os.path.join(ROOT, 'data/maps', m, 'map.json')))


def save(m, j):
    with open(os.path.join(ROOT, 'data/maps', m, 'map.json'), 'w', encoding='utf-8') as f:
        json.dump(j, f, indent=2, ensure_ascii=False)
        f.write('\n')


def main():
    vis = []        # (const, C expression returning TRUE for "hidden" / "fires")
    maps = {}
    for o in OBJS:
        maps.setdefault(o['map'], None)
    for t in TRIGS + HIDDEN:
        maps.setdefault(t['map'], None)
    for m in maps:
        maps[m] = load(m)
        j = maps[m]
        j['object_events'] = [o for o in j['object_events'] if not o.get('local_id', '').startswith('LOCALID_PW_ALOLA_')]
        j['coord_events'] = [c for c in j['coord_events'] if not str(c.get('script', '')).startswith('PW_Alola_')]
        j['bg_events'] = [b for b in j['bg_events'] if not str(b.get('flag', '')).startswith('FLAG_PW_ALOLA_')]
    for o in OBJS:
        j = maps[o['map']]
        if o.get('flag'):
            flag = o['flag']
        else:
            flag = f'FLAG_ALOLA_VIS_{o["name"]}'
            vis.append((flag, f'!({o["show"]})'))
        elev = o['elevation']
        if elev is None:
            # the tile's own elevation: the game moves a person to it anyway, and a mismatch with the ground the
            # player stands on beside them means they can't be talked to (Nanu stood on the ruin's ledge)
            elev = tile_elevation(j['layout'], o['x'], o['y'])
        if elev is None:
            elevs = [e['elevation'] for e in j['object_events'] if e.get('type', 'object') == 'object']
            elev = max(set(elevs), key=elevs.count) if elevs else 3
        j['object_events'].append({
            'local_id': f'LOCALID_PW_ALOLA_{o["name"]}', 'type': 'object', 'graphics_id': o['gfx'],
            'x': o['x'], 'y': o['y'], 'elevation': elev, 'movement_type': f'MOVEMENT_TYPE_{o["face"]}',
            'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NORMAL' if o['sight'] else 'TRAINER_TYPE_NONE',
            'trainer_sight_or_berry_tree_id': str(o['sight']), 'script': o['script'], 'flag': flag})
    for m, script, show in PATCHES:
        j = maps.setdefault(m, None) or load(m)
        maps[m] = j
        for o in j['object_events']:
            if o.get('script') == script:
                orig = o.get('flag', '0')
                if orig.startswith('FLAG_ALOLA_VIS_PATCH_'):
                    orig = o.get('pw_alola_orig_flag', '0')
                name = 'PATCH_' + re.sub(r'\W', '_', m).upper()[:24] + f'_{o["x"]}_{o["y"]}'
                o['pw_alola_orig_flag'] = orig
                o['flag'] = f'FLAG_ALOLA_VIS_{name}'
                cond = show if orig in ('0', '') else f'!FlagGet({orig}) && ({show})'
                vis.append((f'FLAG_ALOLA_VIS_{name}', f'!({cond})'))
    for name, show in EXTRA_VIS:
        vis.append((f'FLAG_ALOLA_VIS_{name}', f'!({show})'))
    for t in TRIGS:
        j = maps[t['map']]
        flag = f'FLAG_ALOLA_TRIG_{t["name"]}'
        vis.append((flag, f'({t["fires"]})'))
        for (x, y) in t['tiles']:
            j['coord_events'].append({'type': 'trigger', 'x': x, 'y': y, 'elevation': 0, 'var': flag,
                                      'var_value': '1', 'script': t['script']})
    for h in HIDDEN:
        j = maps[h['map']]
        j['bg_events'].append({'type': 'hidden_item', 'x': h['x'], 'y': h['y'], 'elevation': 0, 'item': h['item'],
                               'flag': h['flag'], 'quantity': 1, 'underfoot': False})
    for m, j in maps.items():
        save(m, j)
    # the computed flags
    defs = ''.join(f'#define {c:<48} (FLAG_ALOLA_VIS_START + {i})\n' for i, (c, _) in enumerate(vis))
    p = os.path.join(ROOT, 'include/constants/flags.h')
    s = open(p, encoding='utf-8').read()
    begin, end = '// BEGIN PW_ALOLA_VIS', '// END PW_ALOLA_VIS'
    block = f'{begin} (generated by tools/pokemon_world/alola_world.py)\n{defs}{end}\n'
    if begin in s:
        s = re.sub(re.escape(begin) + r'.*?' + re.escape(end) + r'\n', lambda mm: block, s, flags=re.S)
    else:
        anchor = '#define FLAG_ALOLA_VIS_COUNT                    0x100\n'
        s = s.replace(anchor, anchor + block, 1)
    open(p, 'w', encoding='utf-8').write(s)
    cases = ''.join(f'    case {i}: return {expr};   // {c}\n' for i, (c, expr) in enumerate(vis))
    with open(os.path.join(ROOT, 'src/data/pw_alola_vis.h'), 'w', encoding='utf-8') as f:
        f.write('// Generated by tools/pokemon_world/alola_world.py; do not edit.\n'
                '// The Alola story\'s computed flags (src/pw_alola.c): a person\'s is TRUE when it is hidden,\n'
                '// a trigger tile\'s when it fires.\n\n'
                'static bool32 AlolaVis(u32 index)\n{\n    switch (index)\n    {\n' + cases +
                '    }\n    return TRUE;\n}\n')
    print(len(OBJS), 'people,', len(TRIGS), 'triggers,', len(HIDDEN), 'hidden items,', len(vis), 'computed flags')


if __name__ == '__main__':
    main()
