"""Pick 100 Zygarde Cell tiles over Hyperspace Johto (Johto's outdoor and cave maps).
A cell goes on plain ground (normal, grass, cave, sand floor), not next to a warp, person, sign
or trigger, at least 6 tiles from other cells on the same map. Deterministic (seeded).
Prints JSON {map: [[x, y], ...]} and a per-map count; the approved list is cells.json beside this
(python3 tools/pokemon_world/kalos/cells.py | head -1 > tools/pokemon_world/kalos/cells.json)."""
import glob
import json
import os
import random
import re
import struct

TOTAL = 100
TYPES = {'MAP_TYPE_TOWN', 'MAP_TYPE_CITY', 'MAP_TYPE_ROUTE', 'MAP_TYPE_UNDERGROUND', 'MAP_TYPE_OCEAN_ROUTE'}

enum = []
for line in open('include/constants/metatile_behaviors.h'):
    m = re.match(r'\s*(MB_\w+)\s*(?:=\s*(\w+))?\s*,', line)
    if m:
        enum.append(m.group(1))
B = {n: i for i, n in enumerate(enum)}
GROUND = {B[n] for n in ('MB_NORMAL', 'MB_TALL_GRASS', 'MB_SHORT_GRASS', 'MB_CAVE', 'MB_SAND',
                         'MB_ASHGRASS', 'MB_FOOTPRINTS', 'MB_INDOOR_ENCOUNTER', 'MB_MOUNTAIN_TOP') if n in B}

src = ''
for fn in os.listdir('src/data/tilesets'):
    if fn.endswith('.h'):
        src += open(os.path.join('src/data/tilesets', fn)).read()
layouts = {l['id']: l for l in json.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}
_attr = {}


def attrs(sym):
    if sym not in _attr:
        m = re.search(r'const struct Tileset %s\s*=\s*\{(.*?)\};' % re.escape(sym), src, re.S)
        a = re.search(r'\.metatileAttributes\s*=\s*(\w+)', m.group(1)).group(1)
        p = re.search(r'%s\[\]\s*=\s*INCBIN_U\d+\("([^"]+)"' % re.escape(a), src).group(1)
        d = open(p, 'rb').read()
        _attr[sym] = struct.unpack('<%dH' % (len(d) // 2), d)
    return _attr[sym]


cands = {}
for f in sorted(glob.glob('data/maps/*_Hns/map.json')):
    m = json.load(open(f))
    if m.get('region') != 'REGION_JOHTO' or m['map_type'] not in TYPES:
        continue
    # one copy per place: skip the night/low-tide/contest variants and Mt. Silver's summit (Hoopa's)
    if re.search(r'Night|LowTide|BugContest|Summit', m['name']):
        continue
    lay = layouts[m['layout']]
    w, h = lay['width'], lay['height']
    NM = 640
    pa, sa = attrs(lay['primary_tileset']), attrs(lay['secondary_tileset'])
    raw = open(lay['blockdata_filepath'], 'rb').read()
    cells = struct.unpack('<%dH' % (w * h), raw[:w * h * 2])
    busy = set()
    for key in ('object_events', 'warp_events', 'bg_events', 'coord_events'):
        for e in m.get(key) or []:
            if 'x' in e:
                for dx in (-1, 0, 1):
                    for dy in (-1, 0, 1):
                        busy.add((e['x'] + dx, e['y'] + dy))
    # reachable: walk from the warps and the map's edges over open tiles of the same height
    elev = lambda c: c >> 12
    seen, todo = set(), []
    for e in m.get('warp_events') or []:
        todo.append((e['x'], e['y']))
    if m['map_type'] != 'MAP_TYPE_UNDERGROUND':
        for x in range(w):
            todo += [(x, 0), (x, h - 1)]
        for y in range(h):
            todo += [(0, y), (w - 1, y)]
    todo = [p for p in todo if 0 <= p[0] < w and 0 <= p[1] < h and not (cells[p[1] * w + p[0]] >> 10) & 3]
    seen.update(todo)
    while todo:
        x, y = todo.pop()
        a = elev(cells[y * w + x])
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if not (0 <= nx < w and 0 <= ny < h) or (nx, ny) in seen:
                continue
            c = cells[ny * w + nx]
            if (c >> 10) & 3:
                continue
            b = elev(c)
            if a in (0, 15) or b in (0, 15) or a == b:
                seen.add((nx, ny))
                todo.append((nx, ny))
    ok = []
    for y in range(2, h - 2):
        for x in range(2, w - 2):
            c = cells[y * w + x]
            if (c >> 10) & 3 or (x, y) in busy or (x, y) not in seen or (c >> 12) == 1:
                continue
            mid = c & 0x3FF
            at = pa[mid] if mid < NM else (sa[mid - NM] if mid - NM < len(sa) else 0)
            if (at & 0xFF) in GROUND:
                ok.append((x, y))
    if ok:
        cands[m['name']] = ok

rng = random.Random(718)
names = sorted(cands)
area = {n: len(cands[n]) for n in names}
tot = sum(area.values())
# share by the square root of the area, at least 1 on every map that can take one, until 100
weights = {n: area[n] ** 0.5 for n in names}
wt = sum(weights.values())
quota = {n: max(0, round(TOTAL * weights[n] / wt)) for n in names}
diff = TOTAL - sum(quota.values())
order = sorted(names, key=lambda n: -weights[n])
i = 0
while diff:
    n = order[i % len(order)]
    if diff > 0:
        quota[n] += 1
        diff -= 1
    elif quota[n] > 0:
        quota[n] -= 1
        diff += 1
    i += 1
picked = {}
for n in names:
    pool = cands[n][:]
    rng.shuffle(pool)
    got = []
    for p in pool:
        if len(got) >= quota[n]:
            break
        if all(abs(p[0] - q[0]) + abs(p[1] - q[1]) >= 6 for q in got):
            got.append(p)
    if got:
        picked[n] = sorted(got, key=lambda p: (p[1], p[0]))
print(json.dumps(picked))
print('TOTAL', sum(len(v) for v in picked.values()), 'maps', len(picked))
