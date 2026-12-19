#!/usr/bin/env python3
"""Pokémon World: the maps of Sinnoh's Battle Frontier - doors, people, signs and scripts.

    python3 tools/pokemon_world/platinum_frontier_maps.py

Writes data/maps/SinnohFrontier_*/ and the map.json of FightArea_FrontierGate (whose scripts.inc is kept by hand).
The layouts and pictures come from platinum_frontier.py. People stand where Platinum has them; what they say is ours.
"""

import json
import os
import re
import textwrap

from platinum_frontier import const

PREFIX = 'SinnohFrontier_'
GROUP = 'gMapGroup_SinnohFrontier'
G = 'OBJ_EVENT_GFX_SINNOH_'
FACE = {'n': 'MOVEMENT_TYPE_FACE_UP', 's': 'MOVEMENT_TYPE_FACE_DOWN', 'w': 'MOVEMENT_TYPE_FACE_LEFT',
        'e': 'MOVEMENT_TYPE_FACE_RIGHT', 'l': 'MOVEMENT_TYPE_LOOK_AROUND', 'r': 'MOVEMENT_TYPE_WANDER_AROUND'}


# map: (warps [(x, y, map, warp)], people [(gfx, x, y, facing, text, 'PwSnf_...' a script of
# data/scripts/pw_sinnoh_frontier.inc, or ('lady', while Caitlin is here, after))], signs [(x, y, text)])
MAPS = {
    'Outside': {
        'type': 'MAP_TYPE_CITY', 'cycling': True, 'popup': True,
        'warps': [(48, 17, 'TowerLobby', 0), (49, 17, 'TowerLobby', 0), (73, 34, 'FactoryLobby', 0), (73, 35, 'FactoryLobby', 0),
                  (23, 34, 'HallLobby', 0), (23, 35, 'HallLobby', 0), (36, 62, 'CastleLobby', 0), (36, 63, 'CastleLobby', 0),
                  (60, 62, 'ArcadeLobby', 0), (60, 63, 'ArcadeLobby', 0), (48, 52, 'FightArea_FrontierGate', 3),
                  (49, 52, 'FightArea_FrontierGate', 3)],
        'people': [
            (G + 'GENTLEMAN', 44, 50, 'l', 'I came here for a week’s holiday. That was two years ago.'),
            (G + 'LASS', 41, 57, 'l', 'The flower beds are changed every season. Nobody has ever seen who does it.'),
            (G + 'BUG_CATCHER', 59, 45, 'w', 'My Pokémon and I are planning the order we’ll try all five in. It only likes the Arcade.'),
            (G + 'ACE_TRAINER_F', 26, 30, 's', 'At the Battle Hall you bring one Pokémon, and you bring it alone. You learn a lot about it that way.'),
            (G + 'ACE_TRAINER_M', 67, 39, 'e', 'The Factory lends you everything. You can’t blame your team, because it isn’t yours!'),
            (G + 'RICH_BOY', 38, 23, 'l', 'Palmer’s the Tower Tycoon. He’s been all over the world, and he still comes back here to battle.'),
            (G + 'WORKER', 45, 43, 'e', 'Fresh juice! Well... it will be, once my supplier turns up.'),
            (G + 'WAITRESS', 52, 43, 'w', 'We feed forty Trainers at lunch. Half of them forget to eat because they’re still talking about their last battle.'),
            (G + 'PSYCHIC_M', 60, 29, 's', 'I see... a long winning streak. I don’t see whose.'),
            (G + 'DRAGON_TAMER', 59, 18, 'l', 'From up here you can see every facility. I come to look at the ones that beat me.'),
            (G + 'BEAUTY', 38, 37, 'l', 'Argenta runs the Hall. She always dresses in red, so that she stands out on the big screen.'),
            (G + 'POKEFAN_F', 54, 49, 'l', 'Everybody meets at the statues. It’s the one spot nobody can miss.'),
            (G + 'CYCLIST_M', 66, 50, 'r', 'No Pokémon to heal, no challenge to run to. Sometimes a lap of the place is enough.'),
            (G + 'BREEDER_M', 60, 37, 'l', 'My Pokémon are fresh, rested and fed. Now I’m the one who’s nervous.'),
            (G + 'COLLECTOR', 44, 61, 'l', ('lady', 'The Castle is run by a valet, Darach. He serves a Lady who watches every battle from the gallery.', 'The Castle is run by a valet, Darach. The Lady he serves went to Unova, and he keeps it ready for her.')),
            (G + 'BATTLE_GIRL', 54, 59, 'n', 'At the Arcade a board decides what happens to you. I trained for months, and then it gave me a burn.'),
        ],
        'signs': [(25, 32, 'Battle Hall|One Pokémon, one type at a time!'), (47, 19, 'Battle Tower|The oldest challenge of all!'),
                  (35, 57, 'Battle Castle|Spend your Castle Points wisely!'), (62, 57, 'Battle Arcade|Where the game board is in charge!'),
                  (72, 32, 'Battle Factory|Rent, battle, swap!'),
                  (50, 39, 'The emblem of the Battle Frontier.|It has five points, one for each facility.'),
                  (53, 39, 'The emblem of the Battle Frontier.|It has five points, one for each facility.'),
                  (46, 49, 'It’s a statue of a Pokémon reaching up.'), (51, 49, 'It’s a statue of a Pokémon reaching up.')],
    },
    'TowerLobby': {
        'plays': 'PwSnf_EventScript_BackNorth',
        'warps': [(15, 19, 'Outside', 0), (14, 19, 'Outside', 0), (16, 19, 'Outside', 0), (15, 6, 'Outside', 0), (11, 6, 'Outside', 0)],
        'people': [
            (G + 'RECEPTIONIST', 15, 5, 's', 'PwSnf_EventScript_TowerDesk'),
            (G + 'RECEPTIONIST', 11, 5, 's', 'PwSnf_EventScript_TowerDoubleDesk'),
            (G + 'RECEPTIONIST', 19, 5, 's', 'This counter is for records. Yours has plenty of room on it.'),
            (G + 'ACE_TRAINER_SNOW_M', 13, 14, 'w', 'Seven battles, then a rest, then seven more. You stop counting after a while.'),
            (G + 'LADY', 6, 10, 'n', 'I’m not waiting for my turn. I’m waiting for my nerves.'),
            (G + 'GUITARIST', 25, 13, 's', 'The lifts are made of glass, so you can watch the ground go away. I shut my eyes.'),
            (G + 'GENTLEMAN', 20, 11, 'w', 'The Tower was here long before the rest. When they built the others, they built them around it.'),
        ], 'signs': [],
    },
    'TowerElevator': {'warps': [(3, 6, 'DYNAMIC', 0)], 'people': [], 'signs': []},
    'TowerCorridor': {
        'warps': [(2, 2, 'TowerLobby', 3), (6, 2, 'TowerRoom', 0), (10, 2, 'TowerRoom', 0), (14, 2, 'TowerRoom', 0), (18, 2, 'TowerRoom', 0)],
        'people': [], 'plays': 'PwSnf_EventScript_TowerCorridor', 'signs': []},
    'TowerMultiCorridor': {
        'warps': [(3, 2, 'TowerLobby', 4), (14, 2, 'TowerLobby', 4), (8, 2, 'TowerMultiRoom', 0), (9, 2, 'TowerMultiRoom', 1)],
        'people': [], 'signs': []},
    'TowerRoom': {'warps': [(7, 10, 'TowerCorridor', 2)], 'people': [(G + 'RECEPTIONIST', 4, 8, 'e', None), ('OBJ_EVENT_GFX_VAR_0', 7, 3, 's', None, 'FLAG_TEMP_11')], 'plays': 'PwSnf_EventScript_TowerRoom', 'signs': []},
    'TowerMultiRoom': {'warps': [(7, 9, 'TowerMultiCorridor', 2), (8, 9, 'TowerMultiCorridor', 3)], 'people': [], 'signs': []},
    'FactoryLobby': {
        'plays': 'PwSnf_EventScript_BackNorth',
        'warps': [(1, 7, 'Outside', 2), (1, 6, 'Outside', 2), (1, 8, 'Outside', 2), (21, 7, 'Outside', 2)],
        'people': [
            (G + 'RECEPTIONIST', 21, 6, 's', 'PwSnf_EventScript_FactoryDesk'),
            (G + 'RECEPTIONIST', 23, 6, 's', 'PwSnf_EventScript_FactoryOpenDesk'),
            (G + 'SCIENTIST_M', 16, 5, 'e', 'Thorton checks everything with that machine of his. Once he checked my lunch.'),
            (G + 'SCHOOL_KID_F', 15, 12, 'l', 'I like the swapping best. You beat somebody, and then one of theirs comes with you!'),
            (G + 'GENTLEMAN', 25, 9, 'l', 'I’ve raised Pokémon for fifty years. Here, none of that counts. It’s very refreshing.'),
            (G + 'BREEDER_F', 1, 12, 'n', 'You have to give them back at the end. I always say goodbye properly.'),
            (G + 'POKE_KID', 22, 11, 'w', 'The doors go SHOOM!'),
        ], 'signs': []},
    'FactoryCorridor': {
        'flat': True,
        'warps': [(7, 3, 'FactoryRoom', 0), (8, 3, 'FactoryRoom', 1)] + [(x, 16, 'FactoryLobby', 3) for x in (6, 7, 8, 9)],
        'people': [], 'plays': 'PwSnf_EventScript_FactoryCorridor', 'signs': []},
    'FactoryRoom': {'flat': True, 'warps': [(7, 11, 'FactoryCorridor', 0), (8, 11, 'FactoryCorridor', 1)], 'people': [(G + 'RECEPTIONIST', 4, 9, 'e', None), ('OBJ_EVENT_GFX_VAR_0', 7, 3, 's', None, 'FLAG_TEMP_11')], 'plays': 'PwSnf_EventScript_FactoryRoom', 'signs': []},
    'HallLobby': {
        'plays': 'PwSnf_EventScript_BackWest',
        'warps': [(25, 9, 'Outside', 4), (25, 8, 'Outside', 4), (25, 10, 'Outside', 4), (7, 9, 'Outside', 4)],
        'people': [
            (G + 'RECEPTIONIST', 6, 9, 'e', 'PwSnf_EventScript_HallDesk'),
            (G + 'RECEPTIONIST', 6, 10, 'e', 'In the Hall you choose which type to face next. Beat it, and next time it comes back stronger.'),
            (G + 'SOCIALITE', 15, 5, 's', 'The crowd is half the fun. When they go quiet, you know it’s about to get good.'),
            (G + 'MON_PIKACHU', 15, 6, 'n', 'Pika!'),
            (G + 'PSYCHIC_F', 20, 4, 'l', 'One Pokémon against all of them. It’s lonely up there, and I love it.'),
            (G + 'CLOWN', 23, 11, 'l', 'I tried out for the half-time show. There isn’t one. I’m working on that.'),
            (G + 'POKEFAN_M', 10, 4, 's', 'Argenta remembers everyone who has ever stood on that stage. Everyone. I checked.'),
        ], 'signs': []},
    'HallCorridor': {
        'flat': True, 'warps': [(7, 1, 'HallRoom', 0), (8, 1, 'HallRoom', 0), (7, 11, 'HallLobby', 3), (8, 11, 'HallLobby', 3)],
        'people': [], 'plays': 'PwSnf_EventScript_HallCorridor', 'signs': []},
    'HallRoom': {'flat': True, 'warps': [(8, 7, 'HallCorridor', 0)], 'people': [(G + 'RECEPTIONIST', 8, 21, 'n', None), ('OBJ_EVENT_GFX_VAR_0', 8, 12, 's', None, 'FLAG_TEMP_11')], 'plays': 'PwSnf_EventScript_HallRoom', 'signs': []},
    'CastleLobby': {
        'plays': 'PwSnf_EventScript_BackWest',
        'warps': [(21, 9, 'Outside', 6), (21, 8, 'Outside', 6), (21, 10, 'Outside', 6), (6, 9, 'Outside', 6)],
        'people': [
            (G + 'RECEPTIONIST', 5, 9, 'e', 'PwSnf_EventScript_CastleDesk'),
            (G + 'RECEPTIONIST', 5, 10, 'e', 'You earn Castle Points for how well you battle, and spend them to keep going. Nothing here is free.'),
            (G + 'ACE_TRAINER_F', 14, 13, 'e', 'I saved up all my points for the last battle. Then I lost the one before it.'),
            (G + 'RICH_BOY', 2, 14, 'l', 'It’s a bit smaller than my house.'),
            (G + 'MAID', 8, 12, 'n', ('lady', 'Lady Caitlin dislikes noise, dust and dull battles. I can only help with the dust.', 'Lady Caitlin has gone to Unova. Darach writes to her about every good battle.')),
            (G + 'DRAGON_TAMER', 12, 4, 's', 'Darach is polite the whole time he’s beating you. That’s the worst part.'),
            (G + 'LASS', 20, 5, 'w', 'I want curtains like those. And the castle.'),
        ], 'signs': []},
    'CastleCorridor': {
        'flat': True, 'warps': [(18, 5, 'CastleLobby', 3), (18, 6, 'CastleLobby', 3), (14, 3, 'CastleRoom', 0)], 'people': [], 'plays': 'PwSnf_EventScript_CastleCorridor', 'signs': []},
    'CastleRoom': {'flat': True, 'warps': [(8, 14, 'CastleCorridor', 2), (7, 14, 'CastleCorridor', 2), (9, 14, 'CastleCorridor', 2)],
                   'people': [(G + 'RECEPTIONIST', 5, 11, 'e', None), ('OBJ_EVENT_GFX_VAR_0', 8, 7, 's', None, 'FLAG_TEMP_11'), (G + 'CAITLIN', 8, 7, 's', None, 'FLAG_TEMP_12')], 'plays': 'PwSnf_EventScript_CastleRoom', 'signs': []},
    'ArcadeLobby': {
        'plays': 'PwSnf_EventScript_BackNorth',
        'warps': [(1, 6, 'Outside', 8), (1, 5, 'Outside', 8), (1, 7, 'Outside', 8), (14, 6, 'Outside', 8)],
        'people': [
            (G + 'RECEPTIONIST', 14, 5, 's', 'PwSnf_EventScript_ArcadeDesk'),
            (G + 'RECEPTIONIST', 15, 5, 's', 'Before each battle you stop the game board. It might help you. It might help the other side!'),
            (G + 'CLOWN', 19, 9, 'e', 'Luck is a skill. I practise being lucky every morning.'),
            (G + 'ARTIST', 2, 12, 's', 'Orange, checks, spotlights... Dahlia chose every colour herself.'),
            (G + 'SKIER_F', 4, 14, 'e', 'The board made it hail. Indoors! I felt right at home.'),
            (G + 'SCHOOL_KID_F', 7, 11, 'l', 'I worked out the odds for every square on the board. Then it landed on the one I forgot.'),
            (G + 'BIRD_KEEPER', 19, 6, 'e', 'Dahlia dances while you battle. It’s hard to look at your own Pokémon.'),
        ], 'signs': []},
    'ArcadeCorridor': {'flat': True, 'warps': [(4, 4, 'ArcadeRoom', 0), (11, 11, 'ArcadeLobby', 3)], 'people': [], 'plays': 'PwSnf_EventScript_ArcadeCorridor', 'signs': []},
    'ArcadeRoom': {'flat': True, 'warps': [(7, 18, 'ArcadeCorridor', 0), (8, 18, 'ArcadeCorridor', 0)], 'people': [(G + 'RECEPTIONIST', 4, 12, 'e', None), ('OBJ_EVENT_GFX_VAR_0', 7, 7, 's', None, 'FLAG_TEMP_11')], 'plays': 'PwSnf_EventScript_ArcadeRoom', 'signs': []},
}
# the gate is Fight Area's own map: people and scripts as they were, at Platinum's places
GATE = 'FightArea_FrontierGate'
GATE_WARPS = [(7, 20, 'MAP_FIGHT_AREA', 0), (6, 20, 'MAP_FIGHT_AREA', 0), (8, 20, 'MAP_FIGHT_AREA', 1),
              (7, 2, 'Outside', 10), (6, 2, 'Outside', 10), (8, 2, 'Outside', 11)]
GATE_PEOPLE = [(G + 'BREEDER_M', 4, 6, 'r', 'PtNpc1'), ('OBJ_EVENT_GFX_OLD_MAN_1', 11, 6, 'l', 'PtNpc2'),
               (G + 'RUIN_MANIAC', 3, 4, 'e', 'PtNpc3'), (G + 'BEAUTY', 11, 3, 'w', 'PtNpc6'),
               (G + 'RECEPTIONIST', 5, 17, 'e', 'PtNpc5'), (G + 'RECEPTIONIST', 5, 15, 'e', 'Tower'),
               (G + 'RECEPTIONIST', 5, 13, 'e', 'PtNpc4'), (G + 'RECEPTIONIST', 9, 17, 'w', 'PwFerry'),
               (G + 'RECEPTIONIST', 9, 15, 'w', 'FactoryHall'), (G + 'RECEPTIONIST', 9, 13, 'w', 'Arcade')]


def full(name):
    return name if '_' in name else PREFIX + name


def map_id(name):
    return name if name.startswith('MAP_') else 'MAP_' + const(full(name))


def person(gfx, x, y, face, script, flag='0'):
    r = 1 if face == 'r' else 0
    return {'graphics_id': gfx, 'x': x, 'y': y, 'elevation': 3, 'movement_type': FACE[face], 'movement_range_x': r,
            'movement_range_y': r, 'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
            'script': script, 'flag': flag}


def warp(x, y, to, n):
    if to == 'DYNAMIC':
        return {'x': x, 'y': y, 'elevation': 0, 'dest_map': 'MAP_DYNAMIC', 'dest_warp_id': 'WARP_ID_DYNAMIC'}
    return {'x': x, 'y': y, 'elevation': 0, 'dest_map': map_id(to), 'dest_warp_id': str(n)}


def string(text):
    """Our text boxes: two lines of about 36 letters at a time; '|' starts a new box, and so does a sentence that
    doesn't fit in what's left of one."""
    boxes = []
    for part in text.split('|'):
        held = ''
        for sentence in re.split(r'(?<=[.!?]) ', part):
            if held and len(textwrap.wrap(held + ' ' + sentence, 36)) > 2:
                boxes += split_box(held)
                held = sentence
            else:
                held = (held + ' ' + sentence).strip()
        boxes += split_box(held)
    out = []
    for i, box in enumerate(boxes):
        for j, line in enumerate(box):
            end = '\\n' if j + 1 < len(box) else '\\p' if i + 1 < len(boxes) else '$'
            out.append('\t.string "%s%s"\n' % (line, end))
    return ''.join(out)


def split_box(text):
    lines = textwrap.wrap(text, 36)
    return [lines[i:i + 2] for i in range(0, len(lines), 2)]


def write_map(name, m):
    d = 'data/maps/' + name
    os.makedirs(d, exist_ok=True)
    code, text, people, signs = [], [], [], []

    def say(label, words):
        text.append('%s:\n%s\n' % (label, string(words)))
    for i, (gfx, x, y, face, what, *flag) in enumerate(m['people'], 1):
        script, t = '%s_EventScript_Person%d' % (name, i), '%s_Text_Person%d' % (name, i)
        if what is None or what.__class__ is str and what.startswith('PwSnf_'):
            script = what or '0'
        people.append(person(gfx, x, y, face, script, *flag))
        if script == '0' or script == what:
            continue
        if isinstance(what, str):
            say(t, what)
            code.append('%s::\n\tmsgbox %s, MSGBOX_NPC\n\tend\n\n' % (script, t))
            continue
        # Lady Caitlin leaves for Unova (PW_SnfCaitlin)
        say(t, what[1])
        say(t + 'Gone', what[2])
        code.append('%s::\n\tspecial PW_SnfCaitlin\n\tgoto_if_eq VAR_RESULT, FALSE, %s_Gone\n\tmsgbox %s, MSGBOX_NPC\n\tend\n\n'
                    '%s_Gone::\n\tmsgbox %sGone, MSGBOX_NPC\n\tend\n\n' % (script, script, t, script, t))
    for i, (x, y, words) in enumerate(m['signs'], 1):
        script, t = '%s_EventScript_Sign%d' % (name, i), '%s_Text_Sign%d' % (name, i)
        say(t, words)
        code.append('%s::\n\tmsgbox %s, MSGBOX_SIGN\n\tend\n\n' % (script, t))
        signs.append({'type': 'sign', 'x': x, 'y': y, 'elevation': 0, 'player_facing_dir': 'BG_EVENT_PLAYER_FACING_ANY',
                      'script': script})
    with open(d + '/scripts.inc', 'w') as f:
        f.write('@ Generated by tools/pokemon_world/platinum_frontier_maps.py - do not edit.\n%s_MapScripts::\n' % name)
        if 'plays' in m:        # a challenge under way (SNF_PHASE_*), by itself
            phase = 'SNF_PHASE_BACK' if 'Lobby' in name else 'SNF_PHASE_IN'
            f.write('\tmap_script MAP_SCRIPT_ON_TRANSITION, PwSnf_On%sTransition\n' % ('Room' if 'Room' in name else ''))
            f.write('\tmap_script MAP_SCRIPT_ON_FRAME_TABLE, %s_OnFrame\n\t.byte 0\n\n%s_OnFrame:\n' % (name, name))
            f.write('\tmap_script_2 VAR_TEMP_1, %s, %s\n\t.2byte 0\n\n' % (phase, m['plays']))
        else:
            f.write('\t.byte 0\n\n')
        f.write(''.join(code) + ''.join(text))
    write_json(name, m, people, [warp(*w) for w in m['warps']], signs)


def write_json(name, m, people, warps, signs):
    with open('data/maps/%s/map.json' % name, 'w') as f:
        json.dump({'id': 'MAP_' + const(name), 'name': name, 'layout': 'LAYOUT_' + const(name), 'music': m.get('music', 'MUS_DPP_BATTLE_HALL'),
                   'region_map_section': 'MAPSEC_FIGHT_AREA', 'requires_flash': False, 'weather': 'WEATHER_NONE',
                   'map_type': m.get('type', 'MAP_TYPE_INDOOR'), 'allow_cycling': m.get('cycling', False), 'allow_escaping': False,
                   'allow_running': True, 'show_map_name': m.get('popup', False), 'battle_scene': 'MAP_BATTLE_SCENE_NORMAL',
                   'connections': None, 'object_events': people, 'warp_events': warps, 'coord_events': [], 'bg_events': signs},
                  f, indent=2, ensure_ascii=False)
        f.write('\n')


def main():
    for name, m in MAPS.items():
        write_map(PREFIX + name, m)
    write_json(GATE, {'music': 'MUS_RG_CINNABAR'},
               [person(g, x, y, f, '%s_EventScript_%s' % (GATE, s)) for g, x, y, f, s in GATE_PEOPLE],
               [warp(*w) for w in GATE_WARPS], [])
    with open('data/maps/map_groups.json') as f:
        groups = json.load(f)
    if GROUP not in groups['group_order']:
        groups['group_order'].append(GROUP)
    groups[GROUP] = [PREFIX + n for n in MAPS]
    with open('data/maps/map_groups.json', 'w') as f:
        json.dump(groups, f, indent=2, ensure_ascii=False)
        f.write('\n')


if __name__ == '__main__':
    main()
