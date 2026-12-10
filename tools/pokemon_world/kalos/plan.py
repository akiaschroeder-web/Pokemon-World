"""The Kalos update's tile plan: checks every spot is open ground, then renders marked maps.
Approved by the owner on Dec 10, 2026. Run page.py to rebuild the review page."""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import maprender  # noqa: E402

OUT = sys.argv[1] if len(sys.argv) > 1 else 'build/kalos_plan'
RED, GOLD, CYAN, GREEN, PINK, WHITE = (255, 70, 70), (255, 200, 0), (0, 230, 255), (60, 255, 90), (255, 110, 220), (255, 255, 255)

# Goldenrod Royale: 50 trainers, 2 per rank, Z (first) -> B; levels 45 -> 60 by rank
ROYALE = [  # (map, x, y, facing, rank)
    ('GoldenrodCity_Hns', 34, 9, 'down', 'Z'), ('GoldenrodCity_Hns', 21, 14, 'right', 'Z'),
    ('GoldenrodCity_Hns', 36, 16, 'left', 'Y'), ('GoldenrodCity_Hns', 42, 15, 'left', 'Y'),
    ('GoldenrodCity_Hns', 10, 23, 'right', 'X'), ('GoldenrodCity_Hns', 27, 24, 'down', 'X'),
    ('GoldenrodCity_Hns', 36, 22, 'left', 'W'), ('GoldenrodCity_Hns', 46, 23, 'left', 'W'),
    ('GoldenrodCity_Hns', 24, 31, 'down', 'V'), ('GoldenrodCity_Hns', 19, 34, 'left', 'V'),
    ('GoldenrodCity_Hns', 44, 27, 'down', 'U'), ('GoldenrodCity_Hns', 47, 35, 'up', 'U'),
    ('GoldenrodCity_Hns', 27, 38, 'right', 'T'), ('GoldenrodCity_Hns', 37, 39, 'left', 'T'),
    ('GoldenrodCity_Hns', 33, 38, 'up', 'S'), ('GoldenrodCity_Hns', 34, 43, 'up', 'S'),
    ('GoldenrodCity_UndergroundEntrance_Hns', 8, 5, 'left', 'R'), ('GoldenrodCity_UndergroundEntrance_Hns', 19, 5, 'right', 'R'),
    ('GoldenrodCity_UndergroundTunnel_Hns', 3, 31, 'up', 'Q'), ('GoldenrodCity_UndergroundTunnel_Hns', 2, 28, 'right', 'Q'),
    ('GoldenrodCity_UndergroundTunnel_Hns', 3, 22, 'down', 'P'), ('GoldenrodCity_UndergroundTunnel_Hns', 3, 19, 'right', 'P'),
    ('GoldenrodCity_UndergroundTunnel_Hns', 2, 14, 'down', 'O'), ('GoldenrodCity_UndergroundTunnel_Hns', 10, 12, 'right', 'O'),
    ('GoldenrodCity_DepartmentStore_1F_Hns', 19, 8, 'down', 'N'), ('GoldenrodCity_DepartmentStoreBasement_Hns', 9, 8, 'down', 'N'),
    ('GoldenrodCity_DepartmentStoreBasement_Hns', 19, 13, 'left', 'M'), ('GoldenrodCity_DepartmentStore_6F_Hns', 8, 10, 'right', 'M'),
    ('GoldenrodCity_DepartmentStore_6F_Hns', 23, 9, 'left', 'L'), ('GoldenrodCity_DepartmentStore_7F_Hns', 10, 7, 'right', 'L'),
    ('GoldenrodCity_GameCorner_Hns', 15, 11, 'left', 'K'), ('GoldenrodCity_GameCorner_Hns', 8, 11, 'up', 'K'),
    ('GoldenrodCity_UndergroundSwitches_Hns', 6, 3, 'down', 'J'), ('GoldenrodCity_UndergroundSwitches_Hns', 15, 3, 'down', 'J'),
    ('GoldenrodCity_UndergroundSwitches_Hns', 20, 3, 'down', 'I'), ('GoldenrodCity_UndergroundSwitches_Hns', 31, 5, 'left', 'I'),
    ('GoldenrodCity_UndergroundSwitches_Hns', 28, 13, 'left', 'H'), ('GoldenrodCity_UndergroundStorage_Hns', 6, 4, 'down', 'H'),
    ('GoldenrodCity_UndergroundStorage_Hns', 11, 13, 'right', 'G'), ('GoldenrodCity_UndergroundStorage_Hns', 11, 16, 'up', 'G'),
    ('GoldenrodCity_UndergroundStorage_Hns', 20, 9, 'left', 'F'), ('GoldenrodCity_RadioTower_2F_Hns', 7, 7, 'right', 'F'),
    ('GoldenrodCity_RadioTower_2F_Hns', 19, 11, 'up', 'E'), ('GoldenrodCity_RadioTower_3F_Hns', 16, 5, 'down', 'E'),
    ('GoldenrodCity_RadioTower_3F_Hns', 23, 10, 'left', 'D'), ('GoldenrodCity_RadioTower_4F_Hns', 15, 5, 'down', 'D'),
    ('GoldenrodCity_RadioTower_4F_Hns', 15, 11, 'up', 'C'), ('GoldenrodCity_RadioTower_4F_Hns', 28, 9, 'left', 'C'),
    ('GoldenrodCity_RadioTower_5F_Hns', 28, 10, 'left', 'B'), ('GoldenrodCity_RadioTower_5F_Hns', 25, 12, 'left', 'B'),
]

SPECIAL = [  # (map, x, y, label, colour, note)
    ('GoldenrodCity_Hns', 33, 33, 'Taunie', PINK, 'Taunie (Urbain if you are Paxton) stops you after the Indigo League'),
    ('GoldenrodCity_Hns', 33, 24, 'Portal', CYAN, 'the Hyperspace ring, at the central crossroads; step in to go'),
    ('GoldenrodCity_House2_Hns', 10, 2, 'Stairs', PINK, 'new stairs up to Team MZ\'s room'),
    ('GoldenrodCity_DepartmentStore_7F_Hns', 16, 9, 'Paxton', PINK, 'Paxton\'s battle on the roof (player faces him from 16,11)'),
    ('IlexForest_Hns', 32, 37, 'Xerneas', GOLD, 'in front of the shrine'),
    ('BurnedTower_1F_Hns', 12, 7, 'Yveltal', GOLD, 'the open upper hall'),
    ('MtMortar_B1F_Hns', 34, 26, 'Volcanion', GOLD, 'the east chamber'),
    ('UnionCave_B2F_Hns', 35, 24, 'Diancie', GOLD, 'the far north-east room'),
    ('GoldenrodCity_RadioTower_5F_Hns', 27, 7, 'Magearna', GOLD, 'the director\'s floor, top of the tower'),
    ('MtSilver_SummitDay_Hns', 10, 6, 'Hoopa', GOLD, 'where Red stands'),
]

HYPER_ONLY = {'IlexForest_Hns', 'BurnedTower_1F_Hns', 'MtMortar_B1F_Hns', 'UnionCave_B2F_Hns', 'MtSilver_SummitDay_Hns'}

layouts = maprender.layouts


def blocked(name, x, y):
    m = json.load(open('data/maps/%s/map.json' % name))
    lay = layouts[m['layout']]
    w, h = lay['width'], lay['height']
    raw = open(lay['blockdata_filepath'], 'rb').read()
    c = struct.unpack('<H', raw[(y * w + x) * 2:(y * w + x) * 2 + 2])[0]
    why = []
    if (c >> 10) & 3:
        why.append('wall')
    for e in m.get('warp_events') or []:
        if (e['x'], e['y']) == (x, y):
            why.append('on a door')
        elif abs(e['x'] - x) + abs(e['y'] - y) == 1:
            why.append('next to a door')
    for o in m.get('object_events') or []:
        # Team Rocket's takeover spots are approved: those people are hidden for good once the
        # Radio Tower is freed (VAR_GOLDENROD_CITY_STATE 10), and the Royale needs that state
        if o.get('flag') == 'FLAG_HIDE_GOLDENROD_ROCKETS':
            continue
        if (o.get('x'), o.get('y')) == (x, y) and 'LIGHT' not in o.get('graphics_id', ''):
            why.append('on %s (%s)' % (o['graphics_id'][14:], o.get('flag')))
    return why


def main():
    os.makedirs(OUT, exist_ok=True)
    marks = {}
    problems = []
    for i, (mp, x, y, face, rank) in enumerate(ROYALE):
        why = blocked(mp, x, y)
        if why:
            problems.append('%s %s (%d,%d): %s' % (rank, mp, x, y, ', '.join(why)))
        marks.setdefault(mp, []).append({'x': x, 'y': y, 'label': rank, 'colour': RED})
    for mp, x, y, label, col, note in SPECIAL:
        why = blocked(mp, x, y)
        if why and mp not in HYPER_ONLY:
            problems.append('%s %s (%d,%d): %s' % (label, mp, x, y, ', '.join(why)))
        marks.setdefault(mp, []).append({'x': x, 'y': y, 'label': label, 'colour': col})
    cells = json.loads(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "cells.json")).readline())
    for mp, pts in cells.items():
        for x, y in pts:
            marks.setdefault('cells:' + mp, []).append({'x': x, 'y': y, 'label': '', 'colour': GREEN})
    print('PROBLEMS' if problems else 'all spots open')
    for p in problems:
        print('  ' + p)
    for mp, mk in marks.items():
        if mp.startswith('cells:'):
            continue
        maprender.render(mp, os.path.join(OUT, mp + '.png'), 2, mk)
    json.dump({k: v for k, v in marks.items()}, open(os.path.join(OUT, 'marks.json'), 'w'))


if __name__ == '__main__':
    main()
