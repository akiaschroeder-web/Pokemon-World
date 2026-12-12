"""Pokémon World: Pokémon Black's rails (free-movement paths: Castelia's streets and plaza, Skyarrow and
Village Bridge, Victory Road, Dragonspiral and Celestial Tower, Gear Station, Abyssal Ruins, the League)
-> src/data/bw_rails.h for the rail system in src/bw_rail.c.

Everything below was read from Black's own code (addresses are Black's; overlay 21 = the field):
- Zone -> rail: 0x02013c9c scans 20 u16 at ARM9 0x0209e026, (zone | header << 11); the header is
  a/1/0/9[header] = {u16 rail file, s16 camera-area set (a/0/8/0, 0xFFFF none)} (0x021bb278).
  The 11 u16 just before it (0x0209e010, 0x02013c70) are the zones whose default location (zone
  header a/0/1/2 +0x24/+0x28/+0x2C, 0x02013b90) is a rail one: {line, front, side}.
- Rail file a/0/7/9[n] (0x0219ef7c): GF container "RL", 5 sections: info (fx32 tile size), points
  (0x70: s32 line[4] (0xFFFF none), dir[4] (the key that leaves the point along line[i]), width[4]
  (half-width in units at this end), fx32 pos[3], s32 camera, name), lines (0x48: s32 point1, point2,
  key (the direction 1 up 2 right 3 down 4 left from point1 to point2), curve, camera, length in
  tiles, name), cameras (0x24: s32 type, 8 params) and curves (0x24: s32 type 0 straight, 1 arc in
  XZ, 2 arc in 3D, fx32 centre[3]). Its tilemap is a/0/7/9[n + 17] (0x021bb0b4): u32 count, then per
  line u16 w, u16 h (= length), w*h u32 (low 16 bits the behaviour, bit 16 collision).
- Camera areas (a/0/8/0, 0x021ab840; module 0x021ab5f4, tick 0x021ab660): 72-byte entries: angle
  range, distance range, centre, the action's angle/distance..., u16 check, stay, enter, leave at +64.
- Zone entities (a/1/2/5, loader 0x021624b0) on a rail: warps (+6 != 0: +8 line, +10 front, +12
  side, +14 front length, +16 side width, +18 flip mode), BG events (+6 != 0: +8 line, +10 front,
  +12 side), triggers (+8 != 0: +10 line, +12 front, +14 side, +16 front length, +18 side width),
  NPCs (+24 == 1: +28 line, +30 front, +32 side).

Format first from CTRMapV (ds-pokemon-hacking/CTRMapV), checked against Black's code as above.

python3 tools/pokemon_world/bw/rails.py [ROM]   ->   src/data/bw_rails.h
"""

import math
import os
import struct
import sys

import ndspy.codeCompression

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))

ARM9_BASE = 0x02004000
SINCOS = 0x020a1b38          # Black's sin/cos table: 4096 x {s16 sin, s16 cos}
RAIL_ZONES = 20              # entries 0x02013c9c scans
RAIL_DEFAULT_ZONES = 11      # entries 0x02013c70 scans (0x0209e010)
# Black 2 (found by comparing its code with Black's: the same functions at 0x020189fc): 28 rail zones
# at 0x020900e8 (Castelia header 1, Skyarrow Bridge header 17), 12 default ones just before (0x020900d0),
# headers a/1/1/0, rail files a/0/7/8 (25 + 25 tilemaps), the same sin/cos table at 0x020946bc.
B2_RAIL_ZONES = 28
B2_RAIL_DEFAULT_ZONES = 12


def _game():
    sys.path.insert(0, HERE)
    import game   # noqa: E402
    return game


def _counts():
    return (B2_RAIL_ZONES, B2_RAIL_DEFAULT_ZONES) if _game().is_b2() else (RAIL_ZONES, RAIL_DEFAULT_ZONES)


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def s16(b, o): return struct.unpack_from('<h', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]
def s32(b, o): return struct.unpack_from('<i', b, o)[0]


def _container(data):
    n = u16(data, 2)
    offs = [struct.unpack_from('<I', data, 4 + 4 * i)[0] for i in range(n + 1)]
    return data[:2], [data[offs[i]:offs[i + 1]] for i in range(n)]


def _arm9(rom):
    arm9 = bytes(rom.rom.arm9)
    try:
        arm9 = ndspy.codeCompression.decompress(arm9)
    except Exception:
        pass
    return arm9


def _table(arm9):
    """ARM9 offset of the zone -> rail header table (0x0209e026), found by its first entries."""
    if _game().is_b2():
        return arm9.find(struct.pack('<2H', 28 | 1 << 11, 249 | 17 << 11))
    i = arm9.find(struct.pack('<2H', 28, 249 | 11 << 11))   # Castelia (header 0), Skyarrow Bridge (header 11)
    return i


def _parse(f):
    magic, sec = _container(f)
    if magic != b'RL' or len(sec) != 5:
        return None
    tile = s32(sec[0], 0) / 4096
    pts = [tuple(v / 4096 for v in struct.unpack_from('<3i', sec[1], o + 0x30)) for o in range(0, len(sec[1]) - 0x6F, 0x70)]
    lines = [struct.unpack_from('<6i', sec[2], o) for o in range(0, len(sec[2]) - 0x47, 0x48)]
    curves = [(s32(sec[4], o), tuple(v / 4096 for v in struct.unpack_from('<3i', sec[4], o + 4)))
              for o in range(0, len(sec[4]) - 0x23, 0x24)]
    return tile, pts, lines, curves


def zone_headers(rom):
    """[(zone, a/1/0/9 header index)] in Black's table order (0x02013c9c takes the first match)."""
    arm9 = _arm9(rom)
    i = _table(arm9)
    if i < 0:
        print('rails: zone table not found')
        return []
    out = []
    for k in range(_counts()[0]):
        v = u16(arm9, i + 2 * k)
        out.append((v & 0x7FF, v >> 11))
    return out


def default_rail_zones(rom):
    arm9 = _arm9(rom)
    n = _counts()[1]
    i = _table(arm9) - 2 * n
    return [u16(arm9, i + 2 * k) for k in range(n)]


def zone_rails(rom):
    """{zone id: parsed rail (float geometry)}: for placing things on our tile maps."""
    headers = rom.narc('a/1/0/9')
    files = rom.narc('a/0/7/9')
    out = {}
    for zone, idx in zone_headers(rom):
        if zone == 0 or zone in out or idx >= len(headers):
            continue
        rf = u16(headers[idx], 0)
        if rf < len(files) // 2:
            rail = _parse(files[rf])
            if rail:
                out[zone] = rail
    return out


def _norm(v):
    n = math.sqrt(sum(c * c for c in v)) or 1
    return tuple(c / n for c in v)


def position(rail, line, front, side):
    """(line, front, side) -> BW world (x, y, z), or None (float version of 0x021b7ee4; the game's
    exact fixed-point one is in src/bw_rail.c)."""
    tile, pts, lines, curves = rail
    if not 0 <= line < len(lines):
        return None
    p1i, p2i, _, ci, _, length = lines[line]
    if not (0 <= p1i < len(pts) and 0 <= p2i < len(pts)):
        return None
    p1, p2 = pts[p1i], pts[p2i]
    if length and front >= length:
        front = length - 1
    w = front / length if length else 0
    x = side * tile * 16
    ctype, cp = curves[ci] if 0 <= ci < len(curves) else (0, (0, 0, 0))
    if ctype == 0:
        d = tuple(b - a for a, b in zip(p1, p2))
        pos = tuple(a + dd * w for a, dd in zip(p1, d))
        perp = _norm((-d[2], 0, d[0]))                 # (p2 - p1) x up
        return tuple(a + b * x for a, b in zip(pos, perp))
    c = (cp[0], p1[1] + (p2[1] - p1[1]) * w, cp[2])  # arcs around the curve's centre
    a1 = math.atan2(p1[2] - c[2], p1[0] - c[0])
    a2 = math.atan2(p2[2] - c[2], p2[0] - c[0])
    da = (a2 - a1 + math.pi) % (2 * math.pi) - math.pi
    r = math.hypot(p1[0] - c[0], p1[2] - c[2]) * (1 - w) + math.hypot(p2[0] - c[0], p2[2] - c[2]) * w
    ang = a1 + da * w
    s = (math.cos(ang), math.sin(ang))
    n = (s[0], 0, s[1])
    ch = _norm((p2[0] - p1[0], 0, p2[2] - p1[2]))
    cross_y = n[2] * ch[0] - n[0] * ch[2]
    sgn = -1 if cross_y < 0 else 1
    return (c[0] + s[0] * (r + x * sgn), c[1], c[2] + s[1] * (r + x * sgn))


def tile_of(rail, line, front, side):
    """The matrix tile a rail spot is on (BW's world: 16 units a tile, chunk i from i * 512)."""
    p = position(rail, line, front, side)
    return None if p is None else (int(p[0] // 16), int(p[2] // 16))


# ---------------------------------------------------------------------------------------------
# src/data/bw_rails.h

def _zone_header(rom, zid):
    return rom.narc('a/0/1/2')[0][zid * 0x30:(zid + 1) * 0x30]


def _entities(rom, zid):
    e = rom.narc('a/1/2/5')[u16(_zone_header(rom, zid), 0x16)]
    nb, nn, nw, nt = e[4], e[5], e[6], e[7]
    o = 8
    bgs = [e[o + 20 * i:o + 20 * (i + 1)] for i in range(nb)]
    o += 20 * nb
    npcs = [e[o + 36 * i:o + 36 * (i + 1)] for i in range(nn)]
    o += 36 * nn
    warps = [e[o + 20 * i:o + 20 * (i + 1)] for i in range(nw)]
    o += 20 * nw
    trigs = [e[o + 22 * i:o + 22 * (i + 1)] for i in range(nt)]
    return bgs, npcs, warps, trigs


def rail_events(rom, zid):
    """Black's rail entities of a zone: dict of lists of tuples (index = Black's own entry index)."""
    bgs, npcs, warps, trigs = _entities(rom, zid)
    out = {'warps': [], 'bgs': [], 'trigs': [], 'npcs': []}
    for i, r in enumerate(warps):
        if u16(r, 6):
            out['warps'].append((i, u16(r, 8), u16(r, 10), s16(r, 12), u16(r, 14), u16(r, 16), u16(r, 18),
                                 r[4], r[5], u16(r, 0), u16(r, 2)))
    for i, r in enumerate(bgs):
        if u16(r, 6):
            out['bgs'].append((i, u16(r, 8), u16(r, 10), s16(r, 12), u16(r, 0), u16(r, 2), u16(r, 4)))
    for i, r in enumerate(trigs):
        if u16(r, 8):
            out['trigs'].append((i, u16(r, 10), u16(r, 12), s16(r, 14), u16(r, 16), u16(r, 18),
                                 u16(r, 0), u16(r, 2), u16(r, 4)))
    for i, r in enumerate(npcs):
        if u32(r, 24) == 1:
            out['npcs'].append((i, u16(r, 0), u16(r, 28), u16(r, 30), s16(r, 32), u16(r, 12), u16(r, 4),
                                s16(r, 20), s16(r, 22)))
    return out


SWITCH_BEHAVIOUR = 0xA3      # 0x021a6f5c / 0x021a7010: where the player changes between grid and rail


def switch_tiles(rom, zid):
    """The zone's grid tiles (matrix tiles) with Black's behaviour 0xA3, from its chunks (a/0/0/8)."""
    sys.path.insert(0, os.path.dirname(HERE))
    import import_bw as I   # noqa: E402
    z = I.Zone(rom, zid)
    out = []
    for cx, cy, cid in z.chunks:
        magic, sec = _container(rom.narc('a/0/0/8')[cid])
        if magic not in (b'WB', b'GC'):
            continue
        t = sec[1]
        tw, th = u16(t, 0), u16(t, 2)
        for y in range(th):
            for x in range(tw):
                if u16(t, 4 + 8 * (y * tw + x) + 4) == SWITCH_BEHAVIOUR:
                    out.append((cx * 32 + x, cy * 32 + y))
    return out


def write_c(rom, path=None):
    arm9 = _arm9(rom)
    headers = rom.narc('a/1/0/9')
    files = rom.narc('a/0/7/9')
    half = len(files) // 2
    zh = zone_headers(rom)
    defaults = set(default_rail_zones(rom))
    used_files = sorted({u16(headers[h], 0) for z, h in zh if z and h < len(headers) and u16(headers[h], 0) != 0xFFFF})
    L = ['// Generated by tools/pokemon_world/bw/rails.py from Pokémon Black - do not edit.',
         '// Black\'s rails (a/0/7/9 rail files and tilemaps, a/1/0/9 headers, a/0/8/0 camera areas, the',
         '// rail entities of a/1/2/5) and its sin/cos table, for src/bw_rail.c.', '']
    if not _game().is_b2():   # Black 2's table is the same (0x020946bc): src/bw_rail.c uses Black's for both
        o = SINCOS - ARM9_BASE
        tab = struct.unpack_from('<8192h', arm9, o)
        L.append('// ARM9 0x020a1b38: 4096 x {sin, cos} (fx 4096 = 1)')
        L.append('static const s16 sBwSinCos[4096][2] = {')
        for k in range(0, 4096, 8):
            L.append('    ' + ' '.join('{%d, %d},' % (tab[2 * j], tab[2 * j + 1]) for j in range(k, k + 8)))
        L.append('};')
        L.append('')
    for fi in used_files:
        magic, sec = _container(files[fi])
        tile = s32(sec[0], 0)
        P, Ln, C, K = sec[1], sec[2], sec[3], sec[4]
        L.append('static const struct BwRailPoint sBwRail%d_Points[] = {' % fi)
        for k in range(len(P) // 0x70):
            v = struct.unpack_from('<16i', P, k * 0x70)
            L.append('    {{%d, %d, %d, %d}, {%d, %d, %d, %d}, {%d, %d, %d, %d}, {%d, %d, %d}, %d},' % v)
        L.append('};')
        L.append('static const struct BwRailLine sBwRail%d_Lines[] = {' % fi)
        for k in range(len(Ln) // 0x48):
            L.append('    {%d, %d, %d, %d, %d, %d},' % struct.unpack_from('<6i', Ln, k * 0x48))
        L.append('};')
        L.append('static const struct BwRailCam sBwRail%d_Cams[] = {' % fi)
        for k in range(len(C) // 0x24):
            v = struct.unpack_from('<9i', C, k * 0x24)
            L.append('    {%d, {%s}},' % (v[0], ', '.join(str(x) for x in v[1:])))
        L.append('};')
        L.append('static const struct BwRailCurve sBwRail%d_Curves[] = {' % fi)
        for k in range(len(K) // 0x24):
            L.append('    {%d, {%d, %d, %d}},' % struct.unpack_from('<4i', K, k * 0x24))
        L.append('};')
        t = files[fi + half]
        nb = u32(t, 0)
        off = 4
        blocks = []
        for b in range(nb):
            w, h = struct.unpack_from('<HH', t, off)
            tiles = struct.unpack_from('<%dI' % (w * h), t, off + 4)
            L.append('static const u32 sBwRail%d_Tiles%d[] = {%s};' % (fi, b, ', '.join('0x%x' % x for x in tiles)))
            blocks.append((w, h))
            off += 4 + 4 * w * h
        L.append('static const struct BwRailBlock sBwRail%d_Blocks[] = {%s};' % (
            fi, ', '.join('{%d, %d, sBwRail%d_Tiles%d}' % (w, h, fi, b) for b, (w, h) in enumerate(blocks))))
        L.append('')
    L.append('static const struct BwRail sBwRails[] = {')
    for fi in used_files:
        magic, sec = _container(files[fi])
        np_, nl, nc, nk = len(sec[1]) // 0x70, len(sec[2]) // 0x48, len(sec[3]) // 0x24, len(sec[4]) // 0x24
        nb = u32(files[fi + half], 0)
        L.append('    {%d, %d, %d, %d, %d, %d, sBwRail%d_Points, sBwRail%d_Lines, sBwRail%d_Cams, sBwRail%d_Curves, sBwRail%d_Blocks, %d},'
                 % (fi, np_, nl, nc, nk, nb, fi, fi, fi, fi, fi, s32(sec[0], 0)))
    L.append('};')
    L.append('')
    # camera areas (a/0/8/0) of the headers that have one
    areas = {}
    for z, h in zh:
        if z and h < len(headers):
            ca = s16(headers[h], 2)
            if ca >= 0 and ca not in areas:
                f = rom.narc('a/0/8/0')[ca]
                ents = [struct.unpack_from('<18i', f, 72 * i) for i in range(len(f) // 72)]
                areas[ca] = ents
                L.append('static const struct BwCamAreaEntry sBwCamArea%d[] = {' % ca)
                for e in ents:
                    L.append('    {{%s}},' % ', '.join(str(x) for x in e))
                L.append('};')
    L.append('')
    zones_out = []
    seen = set()
    for z, h in zh:
        if z == 0 or z in seen or h >= len(headers):
            continue
        seen.add(z)
        rf = u16(headers[h], 0)
        ca = s16(headers[h], 2)
        ev = rail_events(rom, z)
        name = 'Z%d' % z
        L.append('static const struct BwRailWarp sBwRailWarps_%s[] = {%s};' % (name, ', '.join(
            '{%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d}' % w for w in ev['warps']) or '{0}'))
        L.append('static const struct BwRailBg sBwRailBgs_%s[] = {%s};' % (name, ', '.join(
            '{%d, %d, %d, %d, %d, %d, %d}' % b for b in ev['bgs']) or '{0}'))
        L.append('static const struct BwRailTrigger sBwRailTriggers_%s[] = {%s};' % (name, ', '.join(
            '{%d, %d, %d, %d, %d, %d, %d, %d, %d}' % t for t in ev['trigs']) or '{0}'))
        L.append('static const struct BwRailNpc sBwRailNpcs_%s[] = {%s};' % (name, ', '.join(
            '{%d, %d, %d, %d, %d, %d, %d, %d, %d}' % n for n in ev['npcs']) or '{0}'))
        sw = switch_tiles(rom, z)
        L.append('static const u16 sBwRailSwitch_%s[][2] = {%s};' % (name, ', '.join('{%d, %d}' % t for t in sw) or '{0}'))
        hd = _zone_header(rom, z)
        dflt = (s32(hd, 0x24), s32(hd, 0x28), s32(hd, 0x2C)) if z in defaults else None
        zones_out.append('    {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, sBwRailWarps_%s, sBwRailBgs_%s, sBwRailTriggers_%s, sBwRailNpcs_%s, %s, sBwRailSwitch_%s},' % (
            z, used_files.index(rf) if rf in used_files else 0xFF, 1 if dflt else 0,
            dflt[0] if dflt else 0, dflt[1] if dflt else 0, dflt[2] if dflt else 0,
            len(ev['warps']), len(ev['bgs']), len(ev['trigs']), len(ev['npcs']),
            ca if ca >= 0 else -1, len(areas[ca]) if ca >= 0 else 0, len(sw),
            name, name, name, name, ('sBwCamArea%d' % ca) if ca >= 0 else 'NULL', name))
    L.append('')
    L.append('// zone, sBwRails index, has a rail default location (0x0209e010) + its line, front, side,')
    L.append('// counts of rail warps, BGs, triggers, NPCs, camera-area set (-1 none) + its entry count,')
    L.append('// count of grid tiles with behaviour 0xA3 (grid <-> rail switch), the lists')
    L.append('static const struct BwRailZone sBwRailZones[] = {')
    L += zones_out
    L.append('};')
    L.append('')
    # grid warps anywhere whose destination is a rail warp: what Black's entry code (0x02162b68)
    # needs from them (facing, w, h), to pick the spot across a wide rail warp on arrival
    rail_dest = {}
    for z, _ in zh:
        if z:
            for w in rail_events(rom, z)['warps']:
                rail_dest[(z, w[0])] = True
    nz = len(rom.narc('a/0/1/2')[0]) // 0x30
    rows = []
    for z in range(nz):
        try:
            _, _, warps, _ = _entities(rom, z)
        except Exception:
            continue
        for i, r in enumerate(warps):
            if not u16(r, 6) and (u16(r, 0), u16(r, 2)) in rail_dest:
                rows.append('{%d, %d, %d, %d, %d}' % (z, i, r[4], u16(r, 14), u16(r, 16)))
    L.append('// grid warps into rail warps: zone, Black warp index, facing byte, w, h (tiles)')
    L.append('static const struct BwGridToRailWarp sBwGridToRailWarps[] = {%s};' % ', '.join(rows))
    L.append('')
    path = path or os.path.join(REPO, 'src/data/bw_rails.h')
    g = _game()   # Black 2: src/data/b2_rails.h, sB2... (the redirect works on repo paths)
    with g.open_out(os.path.join(REPO, g.out_path(os.path.relpath(path, REPO)))) as f:
        f.write('\n'.join(L))
    print('rails: %d rail files, %d zones -> %s' % (len(used_files), len(zones_out), path))


def main():
    sys.path.insert(0, os.path.dirname(HERE))
    sys.path.insert(0, os.path.expanduser('~/pylib'))
    import import_bw as I   # noqa: E402
    rom = I.Rom(sys.argv[1] if len(sys.argv) > 1 else
                '/mnt/d/Games/DS Files/roms/nds/Pokemon - Black Version (USA, Europe) (NDSi Enhanced).nds')
    write_c(rom)


if __name__ == '__main__':
    main()
