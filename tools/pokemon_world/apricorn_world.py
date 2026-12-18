#!/usr/bin/env python3
"""Pokémon World: HeartGold's Apricorn trees, beside the berry trees where HeartGold has them (in HeartGold the
Apricorn trees took the Gen II berry trees' places; ours keep both).

  include/constants/apricorn_trees_pw.h   APRICORN_TREE_<MAP>_<n> ids and APRICORN_TREE_COUNT
  src/data/apricorn_trees_pw.h            each tree's Apricorn (one a day; included by src/data/apricorns.h)
  data/maps/<map>/map.json                the trees (local ids LOCALID_PW_APRICORN_*; a run replaces the last run's)

Each tree goes on the free tile nearest its anchor (the map's berry tree) that keeps every reachable tile reachable.
Run after import_hns.py and story_world.py. Picked trees are kept in gPwExtraSave (src/apricorn_tree.c)."""
import json, os, struct, sys
from collections import deque

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
R, B, Y, G, P, W, K = 'RED', 'BLUE', 'YELLOW', 'GREEN', 'PINK', 'WHITE', 'BLACK'
# HeartGold / SoulSilver (Bulbapedia's Apricorn pages): map -> its trees' colours
TREES = [
    ('Route29_Hns', [G]), ('Route30_Hns', [G, P]), ('Route31_Hns', [K]), ('Route33_Hns', [P, K]),
    ('Route35_Hns', [G]), ('Route36_Hns', [B]), ('Route37_Hns', [R, B, K]), ('Route38_Hns', [W]),
    ('Route39_Hns', [G]), ('Route42_Hns', [Y, G, P]), ('Route43_Hns', [K]), ('Route44_Hns', [R]),
    ('Route45_Hns', [G]), ('Route46_Hns', [Y, G]), ('AzaleaTown_Hns', [W]), ('VioletCity_Hns', [Y]),
    ('Route1_Hns', [K]), ('Route2_Hns', [P]), ('Route8_Hns', [Y]), ('Route11_Hns', [G]),
    ('Route26_Hns', [B]), ('PewterCity_Hns', [B, W]), ('FuchsiaCity_Hns', [R]),
]
ANCHOR = {'Route2_Hns': None}   # no berry tree there: ANCHOR_XY
ANCHOR_XY = {'Route2_Hns': (21, 14)}   # the grass east of the north house


def load(p):
    return json.load(open(p, encoding='utf-8'))


def grid(layout_id):
    L = next(l for l in load('data/layouts/layouts.json')['layouts'] if l.get('id') == layout_id)
    w, h = L['width'], L['height']
    v = struct.unpack('<%dH' % (w * h), open(L['blockdata_filepath'], 'rb').read())
    return w, h, v


def reach(w, h, v, blocked):
    """Tiles reachable on foot from the map's edges and warps (collision 0, not blocked), ignoring elevation."""
    ok = lambda x, y: 0 <= x < w and 0 <= y < h and (v[y * w + x] >> 10) & 3 == 0 and (x, y) not in blocked
    q = deque((x, y) for x in range(w) for y in range(h) if (x in (0, w - 1) or y in (0, h - 1)) and ok(x, y))
    q.extend(STARTS)
    seen = set(q)
    while q:
        x, y = q.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            n = (x + dx, y + dy)
            if n not in seen and ok(*n):
                seen.add(n); q.append(n)
    return seen


def place(m, colours):
    global STARTS
    p = f'data/maps/{m}/map.json'
    j = load(p)
    j['object_events'] = [o for o in j['object_events'] if not str(o.get('local_id', '')).startswith('LOCALID_PW_APRICORN_')]
    w, h, v = grid(j['layout'])
    STARTS = [(e['x'], e['y']) for e in j.get('warp_events', [])]
    berries = [o for o in j['object_events'] if 'BERRY' in o['graphics_id']]
    if m in ANCHOR_XY:
        ax, ay = ANCHOR_XY[m]
        elev = v[ay * w + ax] >> 12
    else:
        ax, ay, elev = berries[0]['x'], berries[0]['y'], berries[0]['elevation']   # (its own tile's elevation differs)
    taken = {(o['x'], o['y']) for o in j['object_events']}
    used = {(e['x'], e['y']) for k in ('warp_events', 'coord_events', 'bg_events') for e in j.get(k, [])}
    placed = []
    for c in colours:
        before = reach(w, h, v, taken)
        best = None
        for r in range(1, 6):
            cands = sorted(((x, y) for x in range(ax - r, ax + r + 1) for y in range(ay - r, ay + r + 1)
                            if max(abs(x - ax), abs(y - ay)) == r), key=lambda t: (abs(t[1] - ay), abs(t[0] - ax)))
            for (x, y) in cands:
                if not (1 <= x < w - 1 and 1 <= y < h - 1) or (x, y) in taken or (x, y) in used:
                    continue
                b = v[y * w + x]
                if (b >> 10) & 3 or b >> 12 != elev or (x, y) not in before:
                    continue
                after = reach(w, h, v, taken | {(x, y)})
                if before - {(x, y)} - after:
                    continue   # would cut a tile off
                if not any((x + dx, y + dy) in after for dx, dy in ((0, 1), (0, -1), (1, 0), (-1, 0))):
                    continue
                best = (x, y); break
            if best:
                break
        assert best, (m, c)
        taken.add(best); placed.append((c, best))
    return j, p, placed, elev


def main():
    ids, table, n = [], [], 0
    sheet = []
    for m, colours in TREES:
        j, p, placed, elev = place(m, colours)
        base = m[:-4].upper() if m.endswith('_Hns') else m.upper()
        for k, (c, (x, y)) in enumerate(placed):
            n += 1
            const = f'APRICORN_TREE_{base}_{k + 1}'
            ids.append(f'#define {const:<40} {n}   // {m} ({x},{y}): {c.title()}\n')
            table.append(f'    [{const}] = {{ .minimum = 1, .maximum = 1, .apricornType = APRICORN_{c} }},\n')
            j['object_events'].append({
                'local_id': f'LOCALID_PW_APRICORN_{k + 1}', 'graphics_id': 'OBJ_EVENT_GFX_APRICORN_TREE',
                'x': x, 'y': y, 'elevation': elev, 'movement_type': 'MOVEMENT_TYPE_NONE',
                'movement_range_x': 0, 'movement_range_y': 0, 'trainer_type': 'TRAINER_TYPE_NONE',
                'trainer_sight_or_berry_tree_id': const, 'script': 'ApricornTreeScript', 'flag': '0'})
            sheet.append((m, j['layout'], x, y))
        with open(p, 'w', encoding='utf-8') as f:
            json.dump(j, f, indent=2, ensure_ascii=False); f.write('\n')
    assert n <= 32, n   # gPwExtraSave.apricornPicked has 32 bits
    tag = 'Generated by tools/pokemon_world/apricorn_world.py - edit that script, not this file.'
    open('include/constants/apricorn_trees_pw.h', 'w').write(
        f'// {tag}\n// HeartGold\'s Apricorn trees (one Apricorn a day each)\n#define APRICORN_TREE_NONE 0\n'
        + ''.join(ids) + f'#define APRICORN_TREE_COUNT {n}\n')
    open('src/data/apricorn_trees_pw.h', 'w').write(f'// {tag}\n' + ''.join(table))
    json.dump(sheet, open('/tmp/apricorn_sheet.json', 'w'))
    print(n, 'Apricorn trees')


if __name__ == '__main__':
    main()
