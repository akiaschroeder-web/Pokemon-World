#!/usr/bin/env python3
"""Pokémon World: Mega Stones and other missing items for Hoenn, Kanto, Johto, Sinnoh and Unova
(re-run after editing; idempotent).

- Item balls and hidden items at fitting spots (flags FLAG_PW_ITEMS_START on; hidden ids
  PW_HIDDEN_ITEM_ID_BASE_2 on: include/constants/flags.h).
- Gifts from people: a call inserted at the top of their talk script (marked "@ pw_megas"), or after a line
  of a scene, into a subroutine here that gives the item once its condition is met.
- New people: Stone Salesmen (Route 114, Celadon and Goldenrod Department Stores), Lilycove's collector,
  Meteor Falls' elder after the Delta Episode, and a Driftveil Gym worker for Clay.

Spots for items are picked by tools/pokemon_world/pw_items.py's pick() (out of the way, reachable).
Writes data/scripts/pw_megas.inc and tools/pokemon_world/pw_megas_spots.txt.
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pw_items  # noqa: E402  (chdirs to the repo root)
from pw_items import pick  # noqa: E402

FLAG = '(FLAG_PW_ITEMS_START + 0x{:02X})'
HIDDEN = '(FLAG_HIDDEN_ITEMS_START + PW_HIDDEN_ITEM_ID_BASE_2 + {})'
MARK = '@ pw_megas'

# ---------------------------------------------------------------------------------------- item balls (flag n)
# (flag n, item, [maps]): the same flag on several maps when a place has two eras (FireRed / Heart & Soul)
BALLS = [
    (0x00, 'ITEM_MAWILITE', ['VerdanturfTown']),
    (0x01, 'ITEM_AGGRONITE', ['RusturfTunnel']),
    (0x02, 'ITEM_MANECTITE', ['Route110']),
    (0x03, 'ITEM_MEDICHAMITE', ['MtPyre_Exterior']),
    (0x04, 'ITEM_BANETTITE', ['MtPyre_6F']),
    (0x05, 'ITEM_SABLENITE', ['SootopolisCity']),
    (0x06, 'ITEM_ABSOLITE', ['SafariZone_Northeast']),
    (0x07, 'ITEM_GLALITITE', ['ShoalCave_LowTideIceRoom']),
    (0x08, 'ITEM_DRAGONINITE', ['SafariZone_North_Frlg']),
    (0x09, 'ITEM_MEWTWONITE_X', ['CeruleanCave_B1F_Frlg', 'CeruleanCave_B1F_Hns']),
    (0x0A, 'ITEM_MEWTWONITE_Y', ['CeruleanCave_B1F_Frlg', 'CeruleanCave_B1F_Hns']),
    (0x0B, 'ITEM_DARKRANITE', ['NewmoonIsland_Forest']),
    (0x0C, 'ITEM_HEATRANITE', ['StarkMountain_Room3']),
    (0x0D, 'ITEM_GRISEOUS_CORE', ['TurnbackCave_GiratinaRoom']),
    (0x0E, 'ITEM_PIXIE_PLATE', ['FullmoonIsland_Forest']),
]

# --------------------------------------------------------------------------------------- hidden items (id n)
HIDDEN_ITEMS = [
    (0, 'ITEM_CLEFABLITE', ['MtMoon_B2F_Frlg']),
    (1, 'ITEM_RAICHUNITE_X', ['PowerPlant_Frlg']),
    (2, 'ITEM_RAICHUNITE_Y', ['PowerPlant_Frlg']),
    (3, 'ITEM_THICK_CLUB', ['PokemonTower_5F_Frlg']),
    (4, 'ITEM_BERSERK_GENE', ['CeruleanCave_1F_Frlg', 'CeruleanCave_1F_Hns']),
    (5, 'ITEM_HERACRONITE', ['IlexForest_Hns']),
    (6, 'ITEM_HOUNDOOMINITE', ['RocketHideout_B2F_Hns']),
    (7, 'ITEM_TYRANITARITE', ['MtMortar_B1F_Hns']),
    (8, 'ITEM_SKARMORITE', ['Route45_Hns']),
    (9, 'ITEM_GARCHOMPITE', ['WaywardCave_B1F']),
    (10, 'ITEM_ABOMASITE', ['Route216']),
    (11, 'ITEM_LOPUNNITE', ['EternaForest']),
    (12, 'ITEM_GALLADITE', ['MtCoronet_2F']),
    (13, 'ITEM_CHIMECHITE', ['MtCoronet_4F_Room1']),
    (14, 'ITEM_STARAPTITE', ['Route212_North']),
    (15, 'ITEM_AUDINITE', ['Unova_PinwheelForest_1']),
    (16, 'ITEM_SCOLIPITE', ['Unova_PinwheelForest_2']),
    (17, 'ITEM_SCRAFTINITE', ['Unova_DesertResort']),
    (18, 'ITEM_EELEKTROSSITE', ['Unova_ChargestoneCave_Z196']),
    (19, 'ITEM_CHANDELURITE', ['Unova_CelestialTower_Z340']),
    (20, 'ITEM_GOLURKITE', ['Unova_DragonspiralTower_Z207']),
    # Legends: Z-A's Megas, in their Pokémon's region (Kalos's in Johto, where the Kalos update happens; Alola's on
    # the Sevii Islands, Alola's story; Paldea's in later Unova, the Paldea story's)
    (21, 'ITEM_CHESNAUGHTITE', ['Route36_Hns']),
    (22, 'ITEM_DELPHOXITE', ['BurnedTower_1F_Hns']),
    (23, 'ITEM_GRENINJITE', ['Route42_Hns']),
    (24, 'ITEM_PYROARITE', ['Route48_Hns']),
    (25, 'ITEM_MEOWSTICITE', ['EcruteakCity_Hns']),
    (26, 'ITEM_MALAMARITE', ['OlivineCity_Hns']),
    (27, 'ITEM_BARBARACITE', ['CianwoodCity_Hns']),
    (28, 'ITEM_DRAGALGITE', ['Route40_Hns']),
    (29, 'ITEM_HAWLUCHANITE', ['MtMortar_2F_Hns']),
    (30, 'ITEM_ZYGARDITE', ['DarkCave_NorthSide_Hns']),
    (31, 'ITEM_CRABOMINITE', ['FourIsland_IcefallCave_Back_Frlg']),
    (32, 'ITEM_GOLISOPITE', ['OneIsland_TreasureBeach_Frlg']),
    (33, 'ITEM_DRAMPANITE', ['SevenIsland_SevaultCanyon_Frlg']),
    (34, 'ITEM_MAGEARNITE', ['FiveIsland_RocketWarehouse_Frlg']),
    (35, 'ITEM_ZERAORITE', ['FiveIsland_Meadow_Frlg']),
    (36, 'ITEM_FALINKSITE', ['Route8_Swsh']),
    (37, 'ITEM_SCOVILLAINITE', ['Unova2_DesertResort']),
    (38, 'ITEM_GLIMMORANITE', ['Unova2_GiantChasm_Z231']),
    (39, 'ITEM_TATSUGIRINITE', ['Unova2_HumilauCity']),
    (40, 'ITEM_BAXCALIBRITE', ['Unova2_GiantChasm_Z233']),
    (41, 'ITEM_ABSOLITE_Z', ['Route120']),
]

# ------------------------------------------------------------------------------- gifts from existing people
# (flag n, label of their script, condition, [items], text)
# condition: ('badge', region, index) | ('flag', FLAG) | ('anyflag', F1, F2) | ('var_eq', VAR, value)
#            | ('var_ge', VAR, value)
REGION = {'KANTO': 1, 'JOHTO': 2, 'HOENN': 3, 'SINNOH': 4, 'UNOVA': 5}
GIFTS = [
    (0x20, ['VerdanturfTown_WandasHouse_EventScript_Wanda'], ('flag', 'FLAG_BADGE08_GET'), ['ITEM_GARDEVOIRITE'],
     'WANDA: You saved all of HOENN from\\nthat terrible weather, didn\'t you?\\p'
     'WALLY found this stone while he was\\ntraining. He wanted you to have it.\\p'
     'It\'s for a GARDEVOIR, he said.$'),
    (0x21, ['PlayersHouse_1F_EventScript_Mom'], ('var_eq', 'VAR_PW_DELTA_EPISODE', 'DELTA_DONE'),
     ['ITEM_LATIASITE', 'ITEM_LATIOSITE'],
     'MOM: Oh, {PLAYER}! While you were out\\nsaving the world again…\\p'
     'Two beautiful stones landed right in\\nour garden! One red, one blue.\\p'
     'They sparkled like the eyes of those\\nPOKéMON from the TV. Here, take them!$'),
    (0x22, ['MossdeepCity_StevensHouse_EventScript_Steven'], ('var_eq', 'VAR_PW_DELTA_EPISODE', 'DELTA_DONE'),
     ['ITEM_METAGROSSITE'],
     'STEVEN: {PLAYER}! Thanks to you, the\\nmeteor is gone and HOENN is safe.\\p'
     'I\'d like you to have this. It\'s the\\nMEGA STONE for METAGROSS.\\p'
     'If you raised the BELDUM I left you,\\nI\'m sure it will put this to good use.$'),
    (0x23, ['MtPyre_Summit_EventScript_OldMan', 'MtPyre_Summit_EventScript_OldLady'],
     ('anyflag', 'FLAG_DEFEATED_GROUDON', 'FLAG_DEFEATED_KYOGRE'), ['ITEM_RED_ORB', 'ITEM_BLUE_ORB'],
     'You have met GROUDON or KYOGRE and\\nreturned unharmed…\\p'
     'Then these belong with you. The RED\\nORB and the BLUE ORB.\\p'
     'Held by those POKéMON, they say the\\norbs awaken their ancient power.$'),
    (0x24, ['Route123_BerryMastersHouse_EventScript_BerryMastersWife'], ('flag', 'FLAG_SYS_GAME_CLEAR'),
     ['ITEM_ENIGMA_BERRY'],
     'Oh, the CHAMPION! My husband has\\nbeen saving this for someone special.\\p'
     'It\'s a BERRY nobody in HOENN has ever\\nbeen able to grow. Please, take it!$'),
    # Kanto
    (0x25, ['CeladonCity_Gym_EventScript_Erika', 'CeladonCity_Gym_Hns_EventScript_Erika'], ('badge', 'KANTO', 3),
     ['ITEM_VICTREEBELITE'],
     'ERIKA: Oh, my… I nearly forgot.\\p'
     'This stone lets VICTREEBEL MEGA\\nEVOLVE. Please take it, as a token of\\l'
     'our battle. Treat your POKéMON kindly.$'),
    (0x26, ['CeruleanCity_Gym_EventScript_Misty', 'CeruleanCity_Gym_Hns_EventScript_Misty'], ('badge', 'KANTO', 1),
     ['ITEM_STARMINITE'],
     'MISTY: Hey, wait up! Here, you\\ndeserve this too.\\p'
     'It\'s a STARMINITE. My STARMIE can MEGA\\nEVOLVE with one, and so can yours!$'),
    # Johto
    (0x27, ['OlivineCity_Gym_Hns_EventScript_Jasmine'], ('badge', 'JOHTO', 5), ['ITEM_STEELIXITE'],
     'JASMINE: Um… please take this, too.\\p'
     'It\'s a STEELIXITE. With it, a STEELIX\\ncan become even harder than steel.$'),
    (0x28, ['OlivineLighthouse_EventScript_Ampharos_Hns'], ('var_ge', 'VAR_OLIVINE_CITY_STATE', 5),
     ['ITEM_AMPHAROSITE'],
     'AMPHY seems to be holding something\\nout to {PLAYER}…\\p'
     'It\'s a sparkling stone! AMPHY wants\\nto thank you for the medicine!$'),
    (0x29, ['AzaleaTown_Gym_Hns_EventScript_Bugsy'], ('badge', 'JOHTO', 1), ['ITEM_SCIZORITE'],
     'BUGSY: Oh, I almost forgot! I found\\nthis while researching bug POKéMON.\\p'
     'It\'s a SCIZORITE. Your SCIZOR could\\nMEGA EVOLVE with it! Take it!$'),
    # Sinnoh
    (0x2A, ['VeilstoneCity_Gym_EventScript_Leader'], ('badge', 'SINNOH', 2), ['ITEM_LUCARIONITE'],
     'MAYLENE: Please, take this too.\\p'
     'It\'s a LUCARIONITE. My LUCARIO and I\\ntrain with one every day.$'),
    (0x2B, ['SnowpointCity_Gym_1F_EventScript_Leader'], ('badge', 'SINNOH', 6), ['ITEM_FROSLASSITE'],
     'CANDICE: Oh, and this! It\'s my\\nFROSLASS\'s MEGA STONE.\\p'
     'I have a spare, so it\'s yours!\\nKeep that focus burning hot!$'),
    # Unova
    (0x2C, None, ('badge', 'UNOVA', 4), ['ITEM_EXCADRITE'],
     'WORKER: Hey there! CLAY told me to give\\nthis to the TRAINER who beat him.\\p'
     'It\'s an EXCADRITE. Said an EXCADRILL\\nwith it digs twice as fast!$'),
]

# gifts inside scenes: (flag n, file, line after which the call goes, [items], text)
SCENE_GIFTS = [
    (0x30, 'data/maps/IronIsland_B2F_Left/scripts.inc', '\tsetflag FLAG_SN_RECEIVED_RIOLU_EGG\n',
     ['ITEM_LUCARIONITE_Z'],
     'RILEY: And take this as well. It\'s a\\nrare MEGA STONE, unlike any other.\\p'
     'When the RIOLU grows into a LUCARIO,\\nthis will draw out its true strength.$'),
    (0x31, 'data/maps/PokemonLeague_ChampionRoom/scripts.inc',
     '\tmsgbox PokemonLeague_ChampionRoom_Text_PostBattleSpeech, MSGBOX_DEFAULT\n',
     ['ITEM_GARCHOMPITE_Z'],
     'CYNTHIA: Before we go, please take\\nthis. It\'s my GARCHOMP\'s MEGA STONE.\\p'
     'A new CHAMPION should have the means\\nto surpass the old one.$'),
]

STEVEN_STARTER = (0x32, 'data/maps/Route120/scripts.inc', '\tsetflag FLAG_RECEIVED_DEVON_SCOPE\n')
ADAMANT_LUSTROUS = (0x33, 0x34)   # Spear Pillar, once Dialga / Palkia is caught

# ---------------------------------------------------------------------------------------------- new people
SALESMEN = [
    ('Route114', 'OBJ_EVENT_GFX_HIKER', ['ITEM_SCEPTILITE', 'ITEM_BLAZIKENITE', 'ITEM_SWAMPERTITE'], False),
    ('CeladonCity_DepartmentStore_4F_Frlg', 'OBJ_EVENT_GFX_GENTLEMAN',
     ['ITEM_VENUSAURITE', 'ITEM_CHARIZARDITE_X', 'ITEM_CHARIZARDITE_Y', 'ITEM_BLASTOISINITE', 'ITEM_BEEDRILLITE',
      'ITEM_PIDGEOTITE', 'ITEM_ALAKAZITE', 'ITEM_SLOWBRONITE', 'ITEM_GENGARITE', 'ITEM_KANGASKHANITE',
      'ITEM_PINSIRITE', 'ITEM_GYARADOSITE', 'ITEM_AERODACTYLITE'], True),
    ('CeladonCity_DepartmentStore_4F_Hns', 'OBJ_EVENT_GFX_GENTLEMAN', None, True),   # the same list
    ('GoldenrodCity_DepartmentStore_4F_Hns', 'OBJ_EVENT_GFX_GENTLEMAN', ['ITEM_MEGANIUMITE', 'ITEM_FERALIGITE'], True),
]
COLLECTOR = ('LilycoveCity_House2', 0x35)          # shows an Altaria: Altarianite
ELDER = ('MeteorFalls_1F_1R', 0x36, 16, 20)        # after the Delta Episode: Salamencite
CLAY_WORKER = 'Unova_DriftveilCity_Z98'     # the entrance: Z97's floor is lifts


def item_name(i):
    return i[5:].replace('_', ' ')


def strip_map(mj):
    for k in ('object_events', 'bg_events', 'coord_events'):
        if k in mj:
            mj[k] = [o for o in mj[k] if not o.get('pw_megas')]


_FILES = {}


def strip_inserts(path):
    """the file without this tool's inserts, the first time; as edited so far after that"""
    if path not in _FILES:
        s = open(path).read()
        _FILES[path] = ''.join(l for l in s.splitlines(True) if MARK not in l)
    return _FILES[path]


def write_inc(path, s):
    _FILES[path] = s
    open(path, 'w').write(s)


def find_label_file(label):
    for root in ('data/maps', 'data/scripts'):
        for dirpath, _, files in os.walk(root):
            for f in files:
                if f.endswith('.inc'):
                    p = os.path.join(dirpath, f)
                    if re.search(r'^' + re.escape(label) + r'::$', open(p).read(), re.M):
                        return p
    raise SystemExit('no label ' + label)


def cond_lines(c, skip):
    if c[0] == 'badge':
        return [f'\tsetvar VAR_0x8004, {REGION[c[1]]}', f'\tsetvar VAR_0x8005, {c[2]}', '\tspecial PW_CheckBadge',
                f'\tgoto_if_eq VAR_RESULT, FALSE, {skip}']
    if c[0] == 'flag':
        return [f'\tgoto_if_unset {c[1]}, {skip}']
    if c[0] == 'anyflag':
        ok = skip + 'Ok'
        return [f'\tgoto_if_set {c[1]}, {ok}', f'\tgoto_if_unset {c[2]}, {skip}', f'{ok}:']
    if c[0] == 'var_eq':
        return [f'\tgoto_if_ne {c[1]}, {c[2]}, {skip}']
    if c[0] == 'var_ge':
        return [f'\tgoto_if_lt {c[1]}, {c[2]}, {skip}']
    raise ValueError(c)


def give_lines(items):
    return [f'\tgiveitem {i}' for i in items]


def main():
    maps = {}
    # this tool's earlier inserts, wherever they are
    for root in ('data/maps', 'data/scripts'):
        for dirpath, _, files in os.walk(root):
            for f in files:
                p = os.path.join(dirpath, f)
                if f.endswith('.inc') and MARK in open(p).read():
                    strip_inserts(p)
                    write_inc(p, _FILES[p])

    def load(m):
        if m not in maps:
            raw = open(f'data/maps/{m}/map.json').read()
            pw_items.NEWLINE[m] = raw.endswith('\n')
            mj = json.loads(raw)
            strip_map(mj)
            pw_items.save(m, mj)
            maps[m] = mj
        return maps[m]

    script = ["@ Generated by tools/pokemon_world/pw_megas.py: Mega Stones and other items around the world.\n",
              "PW_Megas_EventScript_ReleaseEnd::\n\trelease\n\tend\n"]
    report = []
    touched_files = set()

    # item balls
    for n, item, ms in BALLS:
        label = f'PW_Megas_EventScript_Ball{n:02X}'
        for m in ms:
            load(m)
            x, y = pick(m, 'any', n)
            maps[m]['object_events'].append({
                'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_ITEM_BALL', 'x': x, 'y': y, 'elevation': pick.elev,
                'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
                'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0', 'script': label,
                'flag': FLAG.format(n), 'pw_megas': True})
            report.append(f'{item_name(item)}: item ball, {m} ({x},{y})')
        script.append(f'{label}::\n\tfinditem {item}\n\tend\n')

    # hidden items
    for n, item, ms in HIDDEN_ITEMS:
        assert n < 0x80
        for m in ms:
            load(m)
            x, y = pick(m, 'any', n + 50)
            maps[m]['bg_events'].append({'type': 'hidden_item', 'x': x, 'y': y, 'elevation': 0, 'item': item,
                                         'flag': HIDDEN.format(n), 'pw_megas': True})
            report.append(f'{item_name(item)}: hidden, {m} ({x},{y})')

    # gifts: a subroutine each; a call at the top of the giver's script
    for n, labels, cond, items, text in GIFTS:
        sub = f'PW_Megas_EventScript_Gift{n:02X}'
        skip = sub + '_No'
        lines = [f'{sub}::', '\tsetvar VAR_RESULT, 0', f'\tgoto_if_set {FLAG.format(n)}, {skip}']
        lines += cond_lines(cond, skip)
        lines += ['\tlock', '\tfaceplayer', f'\tmsgbox PW_Megas_Text_Gift{n:02X}, MSGBOX_DEFAULT']
        lines += give_lines(items)
        lines += [f'\tsetflag {FLAG.format(n)}', '\tsetvar VAR_RESULT, 1', '\treturn', f'{skip}:', '\treturn',
                  f'PW_Megas_Text_Gift{n:02X}:', f'\t.string "{text}"', '']
        script.append('\n'.join(lines))
        for label in labels or []:
            p = find_label_file(label)
            s = strip_inserts(p)
            ins = (f'\tcall {sub}   {MARK}\n'
                   f'\tgoto_if_eq VAR_RESULT, 1, PW_Megas_EventScript_ReleaseEnd   {MARK}\n')
            s = s.replace(f'{label}::\n', f'{label}::\n{ins}', 1)
            write_inc(p, s)
        report.append(f'{", ".join(item_name(i) for i in items)}: gift, ' + (', '.join(labels) if labels else 'new'))

    # gifts inside scenes
    for n, path, after, items, text in SCENE_GIFTS:
        sub = f'PW_Megas_EventScript_Scene{n:02X}'
        script.append('\n'.join([f'{sub}::', f'\tgoto_if_set {FLAG.format(n)}, {sub}_End',
                                 f'\tmsgbox PW_Megas_Text_Scene{n:02X}, MSGBOX_DEFAULT'] + give_lines(items) +
                                [f'\tsetflag {FLAG.format(n)}', f'{sub}_End:', '\treturn',
                                 f'PW_Megas_Text_Scene{n:02X}:', f'\t.string "{text}"', '']))
        s = strip_inserts(path)
        assert after in s, (path, after)
        s = s.replace(after, after + f'\tcall {sub}   {MARK}\n', 1)
        write_inc(path, s)
        report.append(f'{", ".join(item_name(i) for i in items)}: scene gift, {path}')

    # Steven on Route 120: the player's Hoenn starter's stone, with the Devon Scope
    n, path, after = STEVEN_STARTER
    s = strip_inserts(path)
    s = s.replace(after, after + f'\tcall PW_Megas_EventScript_StevenStone   {MARK}\n', 1)
    write_inc(path, s)
    script.append(f'''PW_Megas_EventScript_StevenStone::
	goto_if_set {FLAG.format(n)}, PW_Megas_EventScript_StevenStoneEnd
	setvar VAR_0x8004, 3
	special PW_MegaStarterStones
	copyvar VAR_TEMP_4, VAR_0x8005
	goto_if_eq VAR_TEMP_4, ITEM_NONE, PW_Megas_EventScript_StevenStoneEnd
	msgbox PW_Megas_Text_StevenStone, MSGBOX_DEFAULT
	giveitem VAR_TEMP_4
	setflag {FLAG.format(n)}
PW_Megas_EventScript_StevenStoneEnd:
	return
PW_Megas_Text_StevenStone:
	.string "STEVEN: Oh, and one more thing.\\n"
	.string "I picked this up on my travels.\\p"
	.string "It's the MEGA STONE for the POKéMON\\n"
	.string "you started your journey with.$"
''')
    report.append('Starter stone (Hoenn): Steven, Route 120 with the Devon Scope')

    # Spear Pillar: the Adamant Crystal and Lustrous Globe, once Dialga / Palkia is caught
    sp = load('SpearPillar')
    a, b = ADAMANT_LUSTROUS
    for n, item, x, tflag, done in ((a, 'ITEM_ADAMANT_CRYSTAL', 12, 'FLAG_TEMP_1A', 'FLAG_SN_DONE_DIALGA'),
                                    (b, 'ITEM_LUSTROUS_GLOBE', 16, 'FLAG_TEMP_1B', 'FLAG_SN_DONE_PALKIA')):
        sp['object_events'].append({
            'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_ITEM_BALL', 'x': x, 'y': 6, 'elevation': 3,
            'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
            'script': f'PW_Megas_EventScript_SpearItem{n:02X}', 'flag': tflag, 'pw_megas': True})
        script.append(f'''PW_Megas_EventScript_SpearItem{n:02X}::
	lock
	giveitem {item}
	goto_if_eq VAR_RESULT, FALSE, PW_Megas_EventScript_ReleaseEnd
	setflag {FLAG.format(n)}
	setflag {tflag}
	removeobject VAR_LAST_TALKED
	release
	end
PW_Megas_EventScript_SpearVis{n:02X}::
	setflag {tflag}
	goto_if_unset {done}, PW_Megas_EventScript_SpearVis{n:02X}_End
	goto_if_set {FLAG.format(n)}, PW_Megas_EventScript_SpearVis{n:02X}_End
	clearflag {tflag}
PW_Megas_EventScript_SpearVis{n:02X}_End:
	return
''')
        report.append(f'{item_name(item)}: Spear Pillar ({x},6) once {done[12:]}')
    p = 'data/maps/SpearPillar/scripts.inc'
    s = strip_inserts(p)
    s = s.replace('SpearPillar_OnTransitionSN:\n', 'SpearPillar_OnTransitionSN:\n'
                  f'\tcall PW_Megas_EventScript_SpearVis{a:02X}   {MARK}\n'
                  f'\tcall PW_Megas_EventScript_SpearVis{b:02X}   {MARK}\n', 1)
    write_inc(p, s)

    # Steven's house after the Delta Episode
    p = 'data/maps/MossdeepCity_StevensHouse/scripts.inc'
    s = strip_inserts(p)
    s = s.replace('MossdeepCity_StevensHouse_OnTransition:\n', 'MossdeepCity_StevensHouse_OnTransition:\n'
                  f'\tcall_if_eq VAR_PW_DELTA_EPISODE, DELTA_DONE, PW_Megas_EventScript_ShowSteven   {MARK}\n', 1)
    write_inc(p, s)
    script.append('PW_Megas_EventScript_ShowSteven::\n\tclearflag FLAG_HIDE_MOSSDEEP_CITY_STEVENS_HOUSE_STEVEN\n\treturn\n')

    # the Stone Salesmen
    last = None
    for i, (m, gfx, stock, need_ring) in enumerate(SALESMEN):
        stock = stock or last
        last = stock
        mj = load(m)
        x, y = pick(m, 'any', 90 + i)
        scr = f'PW_Megas_EventScript_Salesman{i}'
        mart = f'PW_Megas_Mart{i}' if SALESMEN[i][2] else f'PW_Megas_Mart{i - 1}'
        mj['object_events'].append({
            'type': 'object', 'graphics_id': gfx, 'x': x, 'y': y, 'elevation': pick.elev,
            'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0', 'script': scr,
            'flag': '0', 'pw_megas': True})
        lines = [f'{scr}::', '\tlock', '\tfaceplayer']
        if need_ring:
            lines += ['\tcheckitem ITEM_MEGA_RING', '\tgoto_if_eq VAR_RESULT, FALSE, PW_Megas_EventScript_SalesmanNoRing']
        lines += ['\tmessage PW_Megas_Text_Salesman', '\twaitmessage', f'\tpokemart {mart}',
                  '\tmsgbox gText_PleaseComeAgain, MSGBOX_DEFAULT', '\trelease', '\tend']
        if SALESMEN[i][2]:
            lines += ['', '\t.align 2', f'{mart}::'] + [f'\t.2byte {it}' for it in stock] + ['\t.2byte ITEM_NONE']
        script.append('\n'.join(lines) + '\n')
        report.append(f'Stone Salesman: {m} ({x},{y}): ' + ', '.join(item_name(it) for it in stock))
    script.append('''PW_Megas_EventScript_SalesmanNoRing::
	msgbox PW_Megas_Text_SalesmanNoRing, MSGBOX_DEFAULT
	release
	end
PW_Megas_Text_Salesman:
	.string "I deal in MEGA STONES, from all over\\n"
	.string "the world. Care to take a look?$"
PW_Megas_Text_SalesmanNoRing:
	.string "I deal in MEGA STONES. But without a\\n"
	.string "MEGA RING, they're just pretty rocks.\\p"
	.string "Come back when you have one!$"
''')

    # Lilycove's collector: show him an Altaria
    m, n = COLLECTOR
    mj = load(m)
    x, y = pick(m, 'any', 7)
    mj['object_events'].append({
        'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_GENTLEMAN', 'x': x, 'y': y, 'elevation': pick.elev,
        'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
        'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
        'script': 'PW_Megas_EventScript_Collector', 'flag': '0', 'pw_megas': True})
    script.append(f'''PW_Megas_EventScript_Collector::
	lock
	faceplayer
	goto_if_set {FLAG.format(n)}, PW_Megas_EventScript_CollectorAfter
	setvar VAR_0x8004, SPECIES_ALTARIA
	special PW_PartyHasSpecies
	goto_if_eq VAR_RESULT, TRUE, PW_Megas_EventScript_CollectorGive
	msgbox PW_Megas_Text_CollectorAsk, MSGBOX_DEFAULT
	release
	end
PW_Megas_EventScript_CollectorGive:
	msgbox PW_Megas_Text_CollectorGive, MSGBOX_DEFAULT
	giveitem ITEM_ALTARIANITE
	goto_if_eq VAR_RESULT, FALSE, PW_Megas_EventScript_ReleaseEnd
	setflag {FLAG.format(n)}
	release
	end
PW_Megas_EventScript_CollectorAfter:
	msgbox PW_Megas_Text_CollectorAfter, MSGBOX_DEFAULT
	release
	end
PW_Megas_Text_CollectorAsk:
	.string "I collect beautiful things. But what\\n"
	.string "I long to see is an ALTARIA.\\p"
	.string "Those cottony wings… If you ever\\n"
	.string "have one with you, show me!$"
PW_Megas_Text_CollectorGive:
	.string "Oh! Is that an ALTARIA with you?\\n"
	.string "How lovely! Like a cloud that sings!\\p"
	.string "Please, take this jewel from my\\n"
	.string "collection. It belongs with one.$"
PW_Megas_Text_CollectorAfter:
	.string "An ALTARIA holding its ALTARIANITE\\n"
	.string "can MEGA EVOLVE. Isn't that lovely?$"
''')
    report.append(f'Altarianite: collector, {m} ({x},{y}), shown an Altaria')

    # Meteor Falls' elder, after the Delta Episode (src/pw_delta.c shows FLAG_TEMP_1E there then)
    m, n, x, y = ELDER
    mj = load(m)
    mj['object_events'].append({
        'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_OLD_WOMAN', 'x': x, 'y': y, 'elevation': 4,
        'movement_type': 'MOVEMENT_TYPE_FACE_RIGHT', 'movement_range_x': 0, 'movement_range_y': 0,
        'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
        'script': 'PW_Megas_EventScript_Elder', 'flag': 'FLAG_TEMP_1E', 'pw_megas': True})
    script.append(f'''PW_Megas_EventScript_Elder::
	lock
	faceplayer
	goto_if_set {FLAG.format(n)}, PW_Megas_EventScript_ElderAfter
	msgbox PW_Megas_Text_ElderGive, MSGBOX_DEFAULT
	giveitem ITEM_SALAMENCITE
	goto_if_eq VAR_RESULT, FALSE, PW_Megas_EventScript_ReleaseEnd
	setflag {FLAG.format(n)}
	release
	end
PW_Megas_EventScript_ElderAfter:
	msgbox PW_Megas_Text_ElderAfter, MSGBOX_DEFAULT
	release
	end
PW_Megas_Text_ElderGive:
	.string "ELDER: You and ZINNIA saved this world\\n"
	.string "from the falling star.\\p"
	.string "Our people have kept this stone for\\n"
	.string "the dragon that guards the falls.\\p"
	.string "A SALAMENCE holding it will reach its\\n"
	.string "true form. It is yours now.$"
PW_Megas_Text_ElderAfter:
	.string "ELDER: ZINNIA still visits the falls,\\n"
	.string "now and then. She speaks of you.$"
''')
    report.append(f'Salamencite: Meteor Falls elder, {m} ({x},{y}), after the Delta Episode')

    # Driftveil Gym: Clay's worker
    m = CLAY_WORKER
    mj = load(m)
    x, y = pick(m, 'any', 11)
    x, y = 12, 6
    mj['object_events'].append({
        'type': 'object', 'graphics_id': 'OBJ_EVENT_GFX_WORKER_M', 'x': x, 'y': y, 'elevation': pick.elev,
        'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
        'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
        'script': 'PW_Megas_EventScript_ClayWorker', 'flag': '0', 'pw_megas': True})
    script.append('''PW_Megas_EventScript_ClayWorker::
	call PW_Megas_EventScript_Gift2C
	goto_if_eq VAR_RESULT, 1, PW_Megas_EventScript_ReleaseEnd
	msgbox PW_Megas_Text_ClayWorker, MSGBOX_NPC
	end
PW_Megas_Text_ClayWorker:
	.string "WORKER: The boss is down at the very\\n"
	.string "bottom. Beat him, and come see me!$"
''')
    report.append(f'Excadrite: Driftveil Gym worker, {m} ({x},{y}), after the Quake Badge')

    for m, mj in maps.items():
        pw_items.save(m, mj)
    open('data/scripts/pw_megas.inc', 'w').write('\n'.join(script))
    open('tools/pokemon_world/pw_megas_spots.txt', 'w').write('\n'.join(report) + '\n')
    print(len(report), 'placed')


if __name__ == '__main__':
    main()
