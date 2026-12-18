#!/usr/bin/env python3
"""Pokémon World: a few extra things on maps (a run replaces the last run's).

  - the coin press in every Game Corner (Game Coins into Gimmighoul Coins; data/scripts/pw_extras.inc)
  - Booster Energy hidden in later Unova's Giant Chasm; src/pw_extras.c keeps it away until the past Paradox Pokémon
    are out there (FLAG_PW_PALDEA_PARADOX)
  - a Battle Points clerk in the Battle Frontier's Exchange Service Corner (Emboarite, then Booster Energy)

Run after import_hns.py, pw_megas.py and story_world.py."""
import json, os, struct
from collections import deque

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
PRE = 'LOCALID_PW_EXTRA_'
OBJECTS = [
    ('MauvilleCity_GameCorner', 'COIN_PRESS', 'OBJ_EVENT_GFX_PW_COIN_PRESS', 3, 2, 'PW_Extras_EventScript_CoinPress'),
    ('VeilstoneCity_GameCorner', 'COIN_PRESS', 'OBJ_EVENT_GFX_PW_COIN_PRESS', 3, 2, 'PW_Extras_EventScript_CoinPress'),
    ('CeladonCity_GameCorner_Frlg', 'COIN_PRESS', 'OBJ_EVENT_GFX_PW_COIN_PRESS', 10, 2, 'PW_Extras_EventScript_CoinPress'),
    ('CeladonCity_GameCorner_Hns', 'COIN_PRESS', 'OBJ_EVENT_GFX_PW_COIN_PRESS', 8, 2, 'PW_Extras_EventScript_CoinPress'),
    ('GoldenrodCity_GameCorner_Hns', 'COIN_PRESS', 'OBJ_EVENT_GFX_PW_COIN_PRESS', 8, 2, 'PW_Extras_EventScript_CoinPress'),
    ('BattleFrontier_ExchangeServiceCorner', 'BP_CLERK', 'OBJ_EVENT_GFX_TEALA', 13, 3, 'PW_Extras_EventScript_BpClerk'),
]
HIDDEN_BASE = 0x40   # PW_HIDDEN_ITEM_ID_BASE_2 + this on: PW_BOOSTER_HIDDEN_FIRST in include/pw_extras.h
HIDDEN = [('Unova2_GiantChasm_Z232', 23, 43), ('Unova2_GiantChasm_Z232', 23, 60), ('Unova2_GiantChasm_Z232', 37, 57),
          ('Unova2_GiantChasm_Z232', 56, 50), ('Unova2_GiantChasm_Z232', 72, 60), ('Unova2_GiantChasm_Z232', 35, 72)]


def load(p):
    return json.load(open(p, encoding='utf-8'))


LAYOUTS = {l.get('id'): l for l in load('data/layouts/layouts.json')['layouts']}


def grid(lid):
    l = LAYOUTS[lid]; w, h = l['width'], l['height']
    return w, h, struct.unpack('<%dH' % (w * h), open(l['blockdata_filepath'], 'rb').read())


def walk(w, h, v, starts, blocked):
    seen, q = set(starts), deque(starts)
    while q:
        x, y = q.popleft()
        for n in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if n in seen or n in blocked or not (0 <= n[0] < w and 0 <= n[1] < h):
                continue
            b = v[n[1] * w + n[0]]
            if (b >> 10) & 3 == 0 and b >> 12 != 1:   # (not water)
                seen.add(n); q.append(n)
    return seen


def main():
    maps = {}
    for m in {o[0] for o in OBJECTS} | {t[0] for t in HIDDEN}:
        j = maps[m] = load(f'data/maps/{m}/map.json')
        j['object_events'] = [o for o in j['object_events'] if not str(o.get('local_id', '')).startswith(PRE)]
        j['bg_events'] = [b for b in j['bg_events'] if not (b.get('type') == 'hidden_item' and b['item'] == 'ITEM_BOOSTER_ENERGY')]
    for m, name, gfx, x, y, script in OBJECTS:
        j = maps[m]; w, h, v = grid(j['layout'])
        taken = {(o['x'], o['y']) for o in j['object_events']}
        warps = [(e['x'], e['y']) for e in j['warp_events']]
        assert (x, y) not in taken and (x, y) not in warps and (v[y * w + x] >> 10) & 3 == 0, (m, x, y)
        before, after = walk(w, h, v, warps, taken), walk(w, h, v, warps, taken | {(x, y)})
        assert before - {(x, y)} == after and (x, y + 1) in after or name == 'BP_CLERK', (m, before - after)
        j['object_events'].append({
            'local_id': PRE + name, 'graphics_id': gfx, 'x': x, 'y': y, 'elevation': v[y * w + x] >> 12,
            'movement_type': 'MOVEMENT_TYPE_FACE_DOWN', 'movement_range_x': 0, 'movement_range_y': 0,
            'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0', 'script': script, 'flag': '0'})
    for n, (m, x, y) in enumerate(HIDDEN):
        j = maps[m]; w, h, v = grid(j['layout'])
        taken = {(o['x'], o['y']) for o in j['object_events']} | {(b['x'], b['y']) for b in j['bg_events']}
        ok = walk(w, h, v, [(e['x'], e['y']) for e in j['warp_events']], set())
        x, y = min((t for t in ok if t not in taken), key=lambda t: (abs(t[0] - x) + abs(t[1] - y), t))
        j['bg_events'].append({'type': 'hidden_item', 'x': x, 'y': y, 'elevation': 0, 'item': 'ITEM_BOOSTER_ENERGY',
                               'flag': f'(FLAG_HIDDEN_ITEMS_START + PW_HIDDEN_ITEM_ID_BASE_2 + {HIDDEN_BASE + n})'})
        print('Booster Energy:', m, x, y)
    for m, j in maps.items():
        with open(f'data/maps/{m}/map.json', 'w', encoding='utf-8') as f:
            json.dump(j, f, indent=2, ensure_ascii=False); f.write('\n')


if __name__ == '__main__':
    main()
