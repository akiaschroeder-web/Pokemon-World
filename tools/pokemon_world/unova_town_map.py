"""Pokémon World: Unova's Town Map / Pokédex area map from the owner's GBA-style Unova map
(tools/pokemon_world/unova_town_map_source.png).

    PYTHONPATH=~/pylib python3 tools/pokemon_world/unova_town_map.py

The picture is shrunk so that its towns fit the region map's cursor grid (28x15 cells of 8 pixels,
from (8, 16) on screen), mirrored out to the 240x160 screen, and cut to 47 colours. The Town Map
is an affine background, so it can only have 256 tiles and no flipped ones: the most alike tiles
are merged until 255 are left. The Pokédex's area map is a normal background with no such limit.

Writes graphics/pokenav/region_map/map_unova.{png,bin,pal} and
graphics/pokedex/region_map_unova.{png,bin,pal}.
"""
import heapq, os, struct, sys
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
SRC = os.path.join(ROOT, 'tools/pokemon_world/unova_town_map_source.png')
# where the source's town dots must land: x 120..1420, y 60..940 -> 8..231 x 16..135
SCALE_X, SCALE_Y = 0.155, 0.135
OFF_X, OFF_Y = 6, 8
# the town dots (source picture), whose reds the palette must keep
DOTS = [(965, 60), (305, 235), (685, 235), (1010, 235), (1300, 225), (120, 410), (965, 405),
        (1230, 405), (310, 540), (680, 540), (1020, 540), (325, 660), (680, 640), (1100, 715),
        (1305, 715), (680, 790), (195, 850), (340, 860), (1310, 830), (130, 940), (1310, 940)]
COLORS = 47          # palette slots 113..159 (112 stays transparent)
MAX_TILES = 255      # affine map: tile numbers are one byte; 0 is kept for the sea outside


def to_screen(x, y):
    """A point of the source picture -> a point on the 240x160 screen."""
    return OFF_X + x * SCALE_X, OFF_Y + y * SCALE_Y


def build_screen():
    src = Image.open(SRC).convert('RGB')
    w, h = round(src.width * SCALE_X), round(src.height * SCALE_Y)
    small = src.resize((w, h), Image.LANCZOS)
    canvas = Image.new('RGB', (240, 160))
    canvas.paste(small, (OFF_X, OFF_Y))
    # mirror the picture's edges out to the screen's
    left = small.crop((0, 0, OFF_X, h)).transpose(Image.FLIP_LEFT_RIGHT)
    canvas.paste(left, (0, OFF_Y))
    rw = 240 - OFF_X - w
    right = small.crop((w - rw, 0, w, h)).transpose(Image.FLIP_LEFT_RIGHT)
    canvas.paste(right, (OFF_X + w, OFF_Y))
    # (only the 4 rows above the northernmost dot are mirrored, twice, so the dot isn't)
    top = canvas.crop((0, OFF_Y, 240, OFF_Y + 4))
    canvas.paste(top.transpose(Image.FLIP_TOP_BOTTOM), (0, OFF_Y - 4))
    canvas.paste(top, (0, OFF_Y - 8))
    bh = 160 - OFF_Y - h
    bottom = canvas.crop((0, OFF_Y + h - bh, 240, OFF_Y + h)).transpose(Image.FLIP_TOP_BOTTOM)
    canvas.paste(bottom, (0, OFF_Y + h))
    # the dots are small: show the palette maker many copies of them so their reds stay
    train = Image.new('RGB', (240, 160 + 8 * 12))
    train.paste(canvas, (0, 0))
    k = 0
    for rep in range(4):
        for (x, y) in DOTS:
            sx, sy = to_screen(x, y)
            dot = canvas.crop((int(sx) - 4, int(sy) - 4, int(sx) + 4, int(sy) + 4))
            train.paste(dot, ((k % 30) * 8, 160 + (k // 30) * 8))
            k += 1
    pq = train.quantize(COLORS, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    q = canvas.quantize(palette=pq, dither=Image.Dither.NONE)
    pal = q.getpalette()[:COLORS * 3]
    pal = [tuple(pal[i:i + 3]) for i in range(0, COLORS * 3, 3)]
    # GBA colours (5 bits a channel)
    pal = [tuple((c >> 3) << 3 for c in p) for p in pal]
    return list(q.getdata()), pal


def tiles_of(px):
    out = []
    for ty in range(20):
        for tx in range(30):
            out.append(tuple(px[(ty * 8 + y) * 240 + tx * 8 + x] for y in range(8) for x in range(8)))
    return out


def merge_tiles(tiles, pal, limit):
    """Merge the most alike tiles until at most `limit` are left. Returns (kept tiles, index per tile)."""
    uniq = {}
    for t in tiles:
        uniq[t] = uniq.get(t, 0) + 1
    reps = list(uniq)
    count = [uniq[t] for t in reps]
    alive = [True] * len(reps)
    ver = [0] * len(reps)
    owner = list(range(len(reps)))       # which cluster each unique tile is in
    cdist = [[0] * COLORS for _ in range(COLORS)]
    for a in range(COLORS):
        for b in range(COLORS):
            cdist[a][b] = sum((pal[a][k] - pal[b][k]) ** 2 for k in range(3))

    def dist(a, b):
        ra, rb = reps[a], reps[b]
        return sum(cdist[ra[i]][rb[i]] for i in range(64)) * min(count[a], count[b])

    heap = []
    n = len(reps)
    print('unique tiles', n, file=sys.stderr)
    for a in range(n):
        for b in range(a + 1, n):
            heap.append((dist(a, b), a, b, 0, 0))
    heapq.heapify(heap)
    left = n
    while left > limit:
        d, a, b, va, vb = heapq.heappop(heap)
        if not (alive[a] and alive[b]) or va != ver[a] or vb != ver[b]:
            continue
        # the more used tile stands for both
        keep, drop = (a, b) if count[a] >= count[b] else (b, a)
        count[keep] += count[drop]
        alive[drop] = False
        ver[keep] += 1
        for i in range(len(owner)):
            if owner[i] == drop:
                owner[i] = keep
        left -= 1
        for c in range(n):
            if alive[c] and c != keep:
                x, y = (keep, c) if keep < c else (c, keep)
                heapq.heappush(heap, (dist(x, y), x, y, ver[x], ver[y]))
    kept = [i for i in range(n) if alive[i]]
    number = {c: k for k, c in enumerate(kept)}
    index_of = {reps[i]: number[owner[i]] for i in range(n)}
    return [reps[i] for i in kept], [index_of[t] for t in tiles]


def write_tileset(path, tiles, pal, width_tiles=16):
    rows = (len(tiles) + width_tiles - 1) // width_tiles
    im = Image.new('P', (width_tiles * 8, max(rows, 1) * 8), 0)
    full = [(0, 0, 0)] * 256
    for k, c in enumerate(pal):
        full[113 + k] = c
    im.putpalette([v for c in full for v in c])
    p = im.load()
    for n, t in enumerate(tiles):
        tx, ty = n % width_tiles, n // width_tiles
        for i, v in enumerate(t):
            p[tx * 8 + i % 8, ty * 8 + i // 8] = 113 + v
    im.save(path)


def write_pal(path, pal):
    cols = [(0, 0, 0)] + list(pal)     # entry 0 = slot 112
    with open(path, 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n%d\n' % len(cols))
        for c in cols:
            f.write('%d %d %d\n' % c)


def build_maps():
    px, pal = build_screen()
    tiles = tiles_of(px)
    sea = tiles[19 * 30 + 15]            # bottom middle of the screen is open sea

    # Town Map: affine, one byte a tile, 64x64
    kept, idx = merge_tiles([sea] + tiles, pal, MAX_TILES)
    sea_i, idx = idx[0], idx[1:]
    # sea first, so tile 0 fills the map outside the screen
    order = [sea_i] + [i for i in range(len(kept)) if i != sea_i]
    renum = {o: n for n, o in enumerate(order)}
    kept = [kept[o] for o in order]
    idx = [renum[i] for i in idx]
    rm = os.path.join(ROOT, 'graphics/pokenav/region_map/')
    write_tileset(rm + 'map_unova.png', kept, pal)
    write_pal(rm + 'map_unova.pal', pal)
    m = bytearray(64 * 64)
    for n, i in enumerate(idx):
        m[(n // 30) * 64 + n % 30] = i
    open(rm + 'map_unova.bin', 'wb').write(bytes(m))

    # Pokédex area map: a normal 32x32 background, every tile kept
    uniq = [sea]
    num = {sea: 0}
    for t in tiles:
        if t not in num:
            num[t] = len(uniq)
            uniq.append(t)
    dx = os.path.join(ROOT, 'graphics/pokedex/')
    write_tileset(dx + 'region_map_unova.png', uniq, pal)
    write_pal(dx + 'region_map_unova.pal', pal)
    m = [0] * (32 * 32)
    for n, t in enumerate(tiles):
        m[(n // 30) * 32 + n % 30] = num[t]
    open(dx + 'region_map_unova.bin', 'wb').write(struct.pack('<%dH' % len(m), *m))

    # a preview of what the Town Map shows
    prev = Image.new('RGB', (240, 160))
    pp = prev.load()
    for n, i in enumerate(idx):
        t = kept[i]
        for k, v in enumerate(t):
            pp[(n % 30) * 8 + k % 8, (n // 30) * 8 + k // 8] = pal[v]
    prev.save(sys.argv[1] if len(sys.argv) > 1 else '/tmp/unova_map_preview.png')
    print('town map tiles', len(kept), 'dex tiles', len(uniq), file=sys.stderr)




# ---------------------------------------------------------------------------------------------
# Which place is in which cell (src/data/region_map/region_map_layout_unova.h). Points are in the
# source picture. Routes are painted first, then landmarks, then towns, so towns win a shared cell.
ROUTES = [
    ('ROUTE_1', [(130, 940), (140, 850), (195, 850)]),
    ('ROUTE_2', [(195, 850), (340, 860)]),
    ('ROUTE_3', [(320, 745), (325, 690)]),
    ('PINWHEEL_FOREST', [(325, 660), (430, 670), (480, 720)]),
    ('SKYARROW_BRIDGE', [(480, 720), (545, 790), (640, 790)]),
    ('ROUTE_4', [(680, 760), (680, 670)]),
    ('ROUTE_5', [(650, 540), (540, 540)]),
    ('DRIFTVEIL_DRAWBRIDGE', [(530, 540), (360, 540)]),
    ('ROUTE_6', [(300, 510), (250, 480), (160, 470), (125, 440)]),
    ('ROUTE_7', [(140, 380), (160, 340), (300, 320), (305, 265)]),
    ('ROUTE_8', [(340, 235), (440, 235)]),
    ('TUBELINE_BRIDGE', [(450, 235), (570, 235)]),
    ('ROUTE_9', [(580, 235), (650, 235)]),
    ('VICTORY_ROAD', [(720, 235), (850, 235)]),
    ('ROUTE_10', [(860, 235), (980, 235)]),
    ('ROUTE_11', [(1010, 265), (1030, 320)]),
    ('VILLAGE_BRIDGE', [(1040, 320), (1110, 320)]),
    ('ROUTE_12', [(1120, 330), (1200, 395)]),
    ('ROUTE_13', [(1260, 400), (1300, 400), (1300, 260)]),
    ('GIANT_CHASM', [(1300, 215), (1160, 215), (1160, 60), (1000, 60)]),
    ('ROUTE_16', [(720, 540), (990, 540)]),
    ('ROUTE_15', [(1200, 420), (1060, 520)]),
    ('MARVELOUS_BRIDGE', [(1020, 570), (1020, 700), (1070, 712)]),
    ('ROUTE_14', [(1140, 715), (1270, 715)]),
    ('ROUTE_17', [(1305, 750), (1310, 800)]),
    ('ROUTE_18', [(1310, 870), (1310, 910), (1150, 940)]),
]
LANDMARKS = [
    ('WELLSPRING_CAVE', [(285, 700)]),
    ('DREAMYARD', [(285, 745)]),
    ('DESERT_RESORT', [(580, 620), (800, 620), (600, 700), (780, 700)]),
    ('CHARGESTONE_CAVE', [(200, 470)]),
    ('CELESTIAL_TOWER', [(110, 325)]),
    ('TWIST_MOUNTAIN', [(230, 300), (190, 380)]),
    ('DRAGONSPIRAL_TOWER', [(230, 165)]),
    ('N_S_CASTLE', [(685, 180)]),
    ('ENTRALINK', [(685, 400), (640, 410), (730, 410)]),
    ('GIANT_CHASM', [(890, 210)]),
    ('ABUNDANT_SHRINE', [(1370, 300)]),
    ('LIBERTY_GARDEN', [(1065, 895)]),
    ('UNDELLA_BAY', [(1400, 760), (1420, 680)]),
    ('ABYSSAL_RUINS', [(1440, 860)]),
    ('GEAR_STATION', [(895, 410)]),
]
TOWNS = [
    ('NUVEMA_TOWN', (130, 940)), ('ACCUMULA_TOWN', (195, 850)), ('STRIATON_CITY', (340, 860)),
    ('NACRENE_CITY', (325, 660)), ('CASTELIA_CITY', (680, 790)), ('DESERT_RESORT', (680, 640)),
    ('NIMBASA_CITY', (680, 540)), ('DRIFTVEIL_CITY', (310, 540)), ('MISTRALTON_CITY', (120, 410)),
    ('ICIRRUS_CITY', (305, 235)), ('POKEMON_LEAGUE', (685, 235)), ('OPELUCID_CITY', (1010, 235)),
    ('GIANT_CHASM', (965, 60)), ('ROUTE_13', (1300, 225)), ('LACUNOSA_TOWN', (1230, 405)),
    ('ANVILLE_TOWN', (965, 405)), ('LOSTLORN_FOREST', (1020, 540)), ('BLACK_CITY', (1100, 715)),
    ('UNDELLA_TOWN', (1305, 715)), ('ROUTE_17', (1310, 830)), ('P2_LABORATORY', (1310, 940)),
]


def cell(x, y):
    sx, sy = to_screen(x, y)
    cx, cy = int(sx) // 8 - 1, int(sy) // 8 - 2
    assert 0 <= cx < 28 and 0 <= cy < 15, (x, y, cx, cy)
    return cx, cy


def write_layout():
    grid = [['NONE'] * 28 for _ in range(15)]
    for name, pts in ROUTES:
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
            steps = max(abs(x1 - x0), abs(y1 - y0)) // 10 + 1
            for i in range(steps + 1):
                cx, cy = cell(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps)
                grid[cy][cx] = name
    for name, pts in LANDMARKS:
        for x, y in pts:
            cx, cy = cell(x, y)
            grid[cy][cx] = name
    for name, (x, y) in TOWNS:
        cx, cy = cell(x, y)
        grid[cy][cx] = name
    out = ['// Pokémon World: Unova\'s Town Map layout, over the owner\'s GBA-style Unova map.',
           '// Made by tools/pokemon_world/unova_town_map.py; edit its ROUTES / LANDMARKS / TOWNS, not this.',
           'static const mapsec_u8_t sRegionMapSections_Unova[MAP_HEIGHT][MAP_WIDTH] = {']
    for row in grid:
        out.append('    {' + ', '.join('MAPSEC_NONE' if c == 'NONE' else 'MAPSEC_UNOVA_' + c for c in row) + '},')
    out.append('};')
    open(os.path.join(ROOT, 'src/data/region_map/region_map_layout_unova.h'), 'w').write('\n'.join(out) + '\n')
    for row in grid:
        print(' '.join('%-4s' % (c.replace('ROUTE_', 'R')[:4] if c != 'NONE' else '.') for c in row), file=sys.stderr)





def main():
    build_maps()
    write_layout()


if __name__ == '__main__':
    main()
