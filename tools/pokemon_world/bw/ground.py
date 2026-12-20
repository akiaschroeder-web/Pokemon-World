"""Pokémon World: how high the ground of a Unova map chunk is, and its second level (bridges, walkways).

Black's tile data has four u16 per tile: the ground's slope and distance (indices into the game's plane tables; a
slope of 0 is level ground), the behaviour and the flags (bit 0: blocked). A GC chunk has a second layer of the
same, for what's over or under the first: Black walks on the layer nearest the walker's height.

The plane tables weren't found in the ROM, so ground_heights.json holds the distances' heights as measured on the
chunks' models (the commonest height of the level tiles with one surface only: `ground.py <rom.nds>` writes it).
The model's own surfaces give the exact height; the table says which of them people stand on (the floor, not the
wall, arch or bridge over it).
"""

import collections
import json
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
TABLE_FILE = os.path.join(HERE, 'ground_heights.json')
TILE = 16.0
NEAR = 10          # surfaces this close to the tile's height belong to it (grass, doormats, steps)
STEP = 17          # the most two neighbouring tiles of one walkway differ by (a tile of stairs)


def surfaces(meshes, ox=0.0, oz=0.0, n=32):
    """Every surface (vertical walls left out) over each tile's centre: [z * n + x] -> sorted heights."""
    out = [set() for _ in range(n * n)]
    for mesh in meshes:
        for tris in mesh.groups.values():
            for (a, _, _), (b, _, _), (c, _, _) in tris:
                d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
                if abs(d) < 1e-6:
                    continue
                xs, zs = (a[0], b[0], c[0]), (a[2], b[2], c[2])
                for tz in range(max(0, int((min(zs) - oz) // TILE)), min(n, int((max(zs) - oz) // TILE) + 1)):
                    for tx in range(max(0, int((min(xs) - ox) // TILE)), min(n, int((max(xs) - ox) // TILE) + 1)):
                        px, pz = ox + tx * TILE + 8, oz + tz * TILE + 8
                        l1 = ((b[2] - c[2]) * (px - c[0]) + (c[0] - b[0]) * (pz - c[2])) / d
                        l2 = ((c[2] - a[2]) * (px - c[0]) + (a[0] - c[0]) * (pz - c[2])) / d
                        l3 = 1 - l1 - l2
                        if min(l1, l2, l3) >= -1e-4:
                            out[tz * n + tx].add(round(l1 * a[1] + l2 * b[1] + l3 * c[1], 1))
    return [sorted(s) for s in out]


def layers(magic, sec):
    """The chunk's tile layers, [[(slope, distance, behaviour, flags)] * 1024], or [] (no grid, or not 32 x 32)."""
    if magic not in (b'WB', b'GC'):
        return []
    out = []
    for t in (sec[1:3] if magic == b'GC' else sec[1:2]):
        if struct.unpack_from('<2H', t) != (32, 32):
            return []
        out.append([struct.unpack_from('<4H', t, 4 + 8 * i) for i in range(1024)])
    return out


def merged(magic, sec):
    """[y][x] (behaviour, flags) of a chunk: the first layer's, or the second's where only that can be walked."""
    ls = layers(magic, sec)
    if len(ls) < 2:
        t = sec[1]
        w, h = struct.unpack_from('<2H', t)
        return [[struct.unpack_from('<2H', t, 8 + 8 * (y * w + x)) for x in range(w)] for y in range(h)]
    return [[(b if a[3] & 1 and not b[3] & 1 else a)[2:] for a, b in zip(ls[0][y * 32:y * 32 + 32], ls[1][y * 32:y * 32 + 32])]
            for y in range(32)]


_TABLE = {}


def table(game):
    if game not in _TABLE:
        d = json.load(open(TABLE_FILE)) if os.path.exists(TABLE_FILE) else {}
        _TABLE[game] = {int(k): v for k, v in d.get(game, {}).items()}
    return _TABLE[game]


def layer_heights(game, layer, found):
    """The height people stand at on each walkable tile of a layer (None: blocked)."""
    t, out, todo = table(game), [None] * 1024, []
    for i, (slope, dist, _, flags) in enumerate(layer):
        s = found[i]
        if flags & 1:
            continue
        if len(s) == 1:
            out[i] = s[0]
        elif slope == 0 and dist in t:
            near = [v for v in s if abs(v - t[dist]) <= NEAR]
            out[i] = max(near) if near else min(s, key=lambda v: abs(v - t[dist])) if s else t[dist]
        else:
            todo.append(i)
    while todo:                     # slopes under or over something: the surface that goes on from the tiles around
        later, done = [], {}
        for i in todo:
            around = [out[j] for j in neighbours(i) if out[j] is not None]
            if around:
                mean = sum(around) / len(around)
                done[i] = min(found[i], key=lambda v: abs(v - mean)) if found[i] else round(mean, 1)
            else:
                later.append(i)
        if not done:
            for i in later:
                out[i] = found[i][-1] if found[i] else 0.0
            break
        for i, v in done.items():
            out[i] = v
        todo = later
    return out


def neighbours(i, n=32):
    x, y = i % n, i // n
    return [j for ok, j in ((x > 0, i - 1), (x < n - 1, i + 1), (y > 0, i - n), (y < n - 1, i + n)) if ok]


class Ground:
    """One chunk: .heights per tile (None: blocked), .levels {tile: (low, high)} where two levels can be walked,
    .upper: the tiles only the second layer can be walked on."""

    def __init__(self, game, magic, sec, found):
        ls = layers(magic, sec)
        self.ok = bool(ls)
        self.levels, self.upper, self.heights = {}, set(), [None] * 1024
        if not ls:
            return
        hs = [layer_heights(game, l, found) for l in ls]
        self.heights = list(hs[0])
        if len(hs) > 1:
            for i, (a, b) in enumerate(zip(*hs)):
                if a is None and b is not None:
                    self.heights[i] = b
                    self.upper.add(i)
                elif b is not None and ls[0][i][:2] == ls[1][i][:2]:
                    continue                # the same ground in both layers (a log's end on a slope)
                elif b is not None and abs(a - b) > STEP:
                    self.levels[i] = (min(a, b), max(a, b))


def elevations(cells):
    """cells: {(x, y): (height, (low, high) or None, only on the second layer)} of a map's walkable tiles. Our
    engine's elevations {(x, y): e} that keep the two levels apart, as it does Hoenn's bridges: 15 where both
    can be walked, 4 on the upper walkway's ends, 0 (either) past them; the others stay as they are."""
    out = {p: 15 for p, c in cells.items() if c[1]}

    def around(p):
        return [q for q in ((p[0] - 1, p[1]), (p[0] + 1, p[1]), (p[0], p[1] - 1), (p[0], p[1] + 1)) if q in cells]
    ends = set()
    for p in list(out):
        low, high = cells[p][1]
        for q in around(p):
            # (a ramp up to the walkway starts well above the ground under it: Route 7's planks)
            if q not in out and (abs(cells[q][0] - high) < abs(cells[q][0] - low) or cells[q][0] - low > STEP / 2 + 1):
                ends.add(q)
    # a walkway of the second layer beside lower ground
    for p, c in cells.items():
        if c[2] and p not in out and any(not cells[q][1] and cells[q][0] < c[0] - STEP for q in around(p)):
            ends.add(p)
    todo = list(ends)
    while todo:
        p = todo.pop()
        out[p] = 4
        for q in around(p):
            if q not in out and cells[q][2] and abs(cells[q][0] - cells[p][0]) <= STEP:
                todo.append(q)
                out[q] = 4
    for p in [p for p, e in out.items() if e == 4]:
        for q in around(p):
            if q not in out and abs(cells[q][0] - cells[p][0]) <= STEP:
                out[q] = 0
    return out


def measure(rom, container, meshes_of, game):
    count = collections.defaultdict(collections.Counter)
    files = rom.narc('a/0/0/8')
    for cid, data in enumerate(files):
        if data[:2] not in (b'WB', b'GC'):
            continue
        magic, sec = container(data)
        ls = layers(magic, sec)
        if ls:
            found = surfaces(meshes_of(sec[0]))
            for (slope, dist, _, flags), s in zip(ls[0], found):
                if not flags & 1 and slope == 0 and len(s) == 1:
                    count[dist][s[0]] += 1
    d = json.load(open(TABLE_FILE)) if os.path.exists(TABLE_FILE) else {}
    d[game] = {k: c.most_common(1)[0][0] for k, c in sorted(count.items())}
    with open(TABLE_FILE, 'w') as f:
        json.dump(d, f, indent=1)
        f.write('\n')


if __name__ == '__main__':
    import sys
    sys.path[:0] = [HERE, os.path.dirname(HERE)]
    import import_bw
    import nitro
    rom_ = import_bw.Rom(sys.argv[1])
    import_bw.apply_game_names()

    def meshes_of(data):
        return [import_bw.ground_mesh(nitro.run_sbc(md, nitro.Mesh(), nitro.trans(256.0, 0.0, 256.0)), md.materials)
                for md in nitro.load_bmd(data)]
    measure(rom_, import_bw.container, meshes_of, 'b2' if import_bw.bw_game.is_b2() else 'b1')
