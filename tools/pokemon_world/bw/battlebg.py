"""Pokémon World: Pokémon Black's battle backgrounds and platforms -> files the web build draws.

Usage (from the repository root):
    PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/battlebg.py "path/to/Pokemon - Black Version.nds"

How Black chooses them (all read from Black's code):
- The field (overlay 21, 0x021aa304) fills the battle's field situation: +0 the zone header's battle
  background type (zone header u16 at +0x1E, bits 5-9: 0x02013ed8), +4 the battle attribute of the
  square the player stands on (0x021a30c8 reads the map attribute there; 0x021ab580 turns it into
  the battle attribute with the 37 pairs at 0x021d8ea0; anything else is 0), +8 the battle's weather
  (0x021aa69c), +9 the season (game data +0x1C4), +10 the zone, +12/+13 the hour and minute (RTC).
- The battle view (overlay 94, 0x021f7668) loads a/1/5/2 file 0: 36 bytes per background type:
  [0] outdoor (non-zero: the field's time-of-day light is applied, 0x0201493c), [1] seasonal (non-zero:
  the season picks the models, else season 0), [2 + attribute] the background, [19 + attribute] the
  platform (17 attributes).
- A background (a/1/5/2 file 1, 64 bytes each) and a platform (file 2, 68 bytes each, after a u32)
  are u32 a/0/1/1 file numbers: models[4 seasons] then 3 animations x 4 seasons; -1 = none (a
  season's model -1: season 0's). 0x021f6560 (platforms), 0x021f6b04 (backgrounds).
- Placement (0x021f6560): the background at the origin, the player's platform at z = 0x572F
  (5.449), the foe's at z = -0xCB7D (-12.718); in the "vs3" mode (0x021f6560's r0 == 3, model 86)
  10.0 and -15.0. The battle camera's default (overlay 94 data at 0x02209ce8): looks at (0, 2.6, 0)
  from (6.7, 6.7, 17.3), up (0, 1, 0); half the field of view sin 0x399 / cos 0xF97 (13.0 deg),
  aspect 0x159A (1.35), near 1, far 512 (seen in RAM during a battle).

Output:
  graphics/unova/battle/battle.json  {bgs: [[season model key | null] x 4] , stages: [...],
                                      models: {key: model info}, camera: {...}}
  graphics/unova/battle/m<file>.bin/.anim, tex/*.png   (bw/demos.py's write_model)
  src/data/bw_battle_bg.h             the selection tables and every Unova square's battle attribute
"""

import json
import os
import struct
import sys

here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, here)
sys.path.insert(0, os.path.dirname(here))

import demos       # noqa: E402
import export3d    # noqa: E402
import nitro       # noqa: E402

OUT = 'graphics/unova/battle'
HEADER = 'src/data/bw_battle_bg.h'

# Black's map attribute -> battle attribute (overlay 21, 0x021d8ea0: 37 byte pairs, read by 0x021ab580)
TILE_ATTR = [(0x00, 4), (0x02, 2), (0x03, 1), (0x04, 5), (0x05, 5), (0x06, 5), (0x07, 5), (0x08, 5),
             (0x09, 5), (0x0a, 10), (0x0b, 8), (0x0c, 8), (0x0e, 7), (0x0f, 7), (0x10, 13), (0x11, 4),
             (0x13, 4), (0x14, 11), (0x16, 14), (0x17, 12), (0x18, 13), (0x19, 8), (0x1b, 4), (0x1c, 9),
             (0x1e, 3), (0x1f, 0), (0x20, 4), (0x21, 5), (0x22, 5), (0x23, 8), (0x30, 10), (0x3d, 6),
             (0x3f, 6), (0x43, 6), (0x7c, 8), (0xa1, 1), (0xbe, 1)]
TILE_ATTR_ADDR = 0x021d8ea0
TILE_ATTR_OVERLAY = 21
# Black 2's (its field overlay 36, 0x021d0324: 40 pairs, read the same way): three more square kinds,
# one with a battle attribute of its own (17); its a/1/5/2 file 0 rows have 20 attributes (42 bytes)
TILE_ATTR_B2 = TILE_ATTR[:18] + [(0x15, 11)] + TILE_ATTR[18:30] + [(0x25, 17), (0x26, 4)] + TILE_ATTR[30:]
TILE_ATTR_ADDR_B2 = 0x021d0324
TILE_ATTR_OVERLAY_B2 = 36
ATTRS = 17                     # battle attributes per background type: Black 17, Black 2 20 (main())


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]


def check_tile_attr(rom, table, addr, overlay):
    """The table above, checked against the field overlay in the ROM."""
    ov = rom.rom.loadArm9Overlays()[overlay]
    d = bytes(ov.data)
    raw = d[addr - ov.ramAddress:addr - ov.ramAddress + 2 * len(table)]
    got = [(raw[2 * i], raw[2 * i + 1]) for i in range(len(table))]
    if got != table:
        sys.exit('battlebg: overlay %d table at 0x%08x differs: %s' % (overlay, addr, got))


def entries(f, size, skip=0):
    n = (len(f) - skip) // size
    return [list(struct.unpack_from('<%di' % (size // 4), f, skip + size * i)) for i in range(n)]


# --- lighting. Black's battle models' materials (polygon attribute bit 0) are lit by light 0, which
# the battle view points straight down, (0, -1, 0) (0x021f7712..0x021f7724), coloured by the field's
# time-of-day light (0x0201493c). The DS lights a vertex with a normal: emission + light colour x
# (diffuse x max(0, -L.N) + ambient) (specular: these materials have none). With L fixed, the
# bracket is per vertex: it is baked, halved, into the vertex colour here (bind pose), and the page
# multiplies the lit groups by twice the light colour (models' "lit"), clamping as the DS does.
def _make_dl_bones_lit():
    """demos.dl_bones with each vertex's normal (0x21) kept as a 5th colour value (None: none)."""
    import inspect
    src = inspect.getsource(demos.dl_bones)
    swaps = [("    color = (1.0, 1.0, 1.0)\n    if material.dif_amb", "    color = (1.0, 1.0, 1.0)\n    normal = None\n    if material.dif_amb"),
             ("color + (alpha,)))", "color + (alpha, normal)))"),
             ("            elif c == 0x21:\n                color = (1.0, 1.0, 1.0)\n",
              "            elif c == 0x21:\n                color = (1.0, 1.0, 1.0)\n"
              "                normal = (sext(par[0], 10) / 512.0, sext(par[0] >> 10, 10) / 512.0, sext(par[0] >> 20, 10) / 512.0)\n"),
             ("            elif c == 0x20:\n                v = par[0]\n", "            elif c == 0x20:\n                v = par[0]\n                normal = None\n")]
    for a, b in swaps:
        if a not in src:
            sys.exit('battlebg: bw/demos.py dl_bones changed; update _make_dl_bones_lit')
        src = src.replace(a, b, 1)
    src = src.replace('def dl_bones(', 'def dl_bones_lit(', 1)
    ns = dict(demos.__dict__)
    exec(compile(src, 'demos.dl_bones (lit)', 'exec'), ns)
    return ns['dl_bones_lit']


_dl_bones_lit = _make_dl_bones_lit()


def mesh_with_normals(md):
    """demos.run_sbc_bones(md), each vertex colour 5 values (r, g, b, alpha, normal or None)."""
    orig = demos.dl_bones
    demos.dl_bones = _dl_bones_lit
    try:
        return demos.run_sbc_bones(md)
    finally:
        demos.dl_bones = orig


def lit_colours(md, mesh, curves):
    """Per material group: the triangles' vertex colours relit (see above) for lit materials."""
    mats = demos.bone_matrices(md, mesh, curves, (0, 0, None), 0)
    for mi, tris in mesh.groups.items():
        m = md.materials[mi]
        lit = m.polygon_attr & 1
        da = m.dif_amb
        dif = [((da >> s) & 31) / 31 for s in (0, 5, 10)]
        amb = [((da >> s) & 31) / 31 for s in (16, 21, 26)]
        new = []
        for t in tris:
            vv = []
            for bone, local, uv, col in t:
                n = col[4] if len(col) > 4 else None
                if not lit:
                    vv.append((bone, local, uv, col[:4]))
                    continue
                if n is None:      # a lit material's vertex without a normal: its colour, on the same scale
                    vv.append((bone, local, uv, tuple(v / 2 for v in col[:3]) + (col[3],)))
                    continue
                r = mats[bone]
                w = [r[k][0] * n[0] + r[k][1] * n[1] + r[k][2] * n[2] for k in range(3)]
                ln = max(1e-6, (w[0] ** 2 + w[1] ** 2 + w[2] ** 2) ** 0.5)
                ndl = max(0.0, w[1] / ln)
                # halved (it can reach 2: ambient 1 + diffuse); the page doubles the light colour
                c = tuple((dif[k] * ndl + amb[k]) / 2 for k in range(3))
                vv.append((bone, local, uv, c + (col[3],)))
            new.append(tuple(vv))
        mesh.groups[mi] = new


def export_model(files, idx, anims, done):
    """a/0/1/1 file idx with its animation files (BCA0 joints / BTA0 scrolling / BTP0 patterns)."""
    key = 'm%d' % idx
    if key in done:
        return key
    bmd = files[idx]
    md = nitro.load_bmd(bmd)[0]
    curves, pats, srt, frames = {}, {}, {}, 0
    for a in anims:
        d = files[a]
        magic = d[:4]
        if magic == b'BCA0':
            curves, nf = demos.load_bca(d)
            frames = max(frames, nf)
        elif magic == b'BTA0':
            srt = demos.load_bta(d)
            frames = max(frames, _frames(d, b'SRT0'))
        elif magic == b'BTP0':
            pats = demos.load_btp(d)
            frames = max(frames, _frames(d, b'PAT0'))
    mesh = mesh_with_normals(md)
    lit_colours(md, mesh, curves)
    mi = demos.write_model(None, None, md, mesh, curves, (0, 0, None), pats, srt, max(frames, 1), bmd,
                           name=key, out=OUT, texset=export3d.TextureSet(bmd))
    mi['frames'] = frames
    mi['name'] = md.name
    # which drawn groups are lit (one group per material: these models have few bones)
    lit = [1 if md.materials[m].polygon_attr & 1 else 0 for m in sorted(mesh.groups)]
    if len(lit) != len(mi['draws']):
        sys.exit('battlebg: %s: %d groups for %d materials' % (key, len(mi['draws']), len(lit)))
    mi['lit'] = lit
    done[key] = mi
    return key


def _frames(buf, tag):
    b = nitro.blocks(buf).get(tag)
    if b is None:
        return 0
    _, it = nitro.read_dict(buf, b + 8)[0]
    return u16(buf, b + struct.unpack_from('<I', buf, it)[0] + 4)


def season_models(files, e, done):
    """[key per season] for an entry [models x4, anim slot1 x4, slot2 x4, slot3 x4]."""
    out = []
    for s in range(4):
        m = e[s] if e[s] != -1 else e[0]
        if m == -1:
            out.append(None)
            continue
        anims = []
        for k in range(3):
            a = e[4 + 4 * k + s]
            if a == -1:
                a = e[4 + 4 * k]
            if a != -1:
                anims.append(a)
        out.append(export_model(files, m, anims, done))
    return out


# The field's light, as the battle view asks for it (0x0201493c, with the battle's zone, hour, minute,
# weather and season): with a weather, a/0/6/2 file (arm9 0x0209e054)[weather] (0x02014a10); else,
# unless the zone has a light of its own (0x02013f2c: a table loaded at run time; not read: see
# REPORT), a/0/6/1 file = byte 7 of the zone's area record (a/0/1/3, 10 bytes each; 0x020140dc), the
# area being the zone header's +2, plus the season for areas 2..209, 0 from 0x11A (0x0201407c).
# A light file: 52-byte entries, u16 time zone + s16 minutes = the time the entry lasts until (its
# hour: arm9 0x0209df10[season][time zone], 0x02011400), +8 the 4 light colours (light 0 used).
# 0x02014a80 takes the first entry whose time is after now (after the previous entry's).
WEATHER_LIGHT = [0xFFFF, 8, 7, 9, 8, 8, 6, 0, 8, 1, 4, 2, 9, 5]          # arm9 0x0209e054
ZONE_HOURS = [[5, 10, 17, 20, 0], [4, 9, 19, 21, 0], [6, 10, 17, 20, 0], [7, 11, 17, 19, 0]]   # arm9 0x0209df10
# field weather (zone header +0x1C bits 0-5) -> the battle's weather (overlay 21, 0x021aa69c)
BATTLE_WEATHER = [0, 0, 2, 4, 3, 3, 2, 2, 0, 0, 0, 0, 4]


def light_table(f):
    out = []
    for e in range(len(f) // 52):
        tz, mn = struct.unpack_from('<Hh', f, 52 * e)
        out.append([tz, mn, u16(f, 52 * e + 8)])
    return out


def lights(rom, hdr, nz):
    area_rec = rom.file('a/0/1/3')
    files = {}
    zone_light = []
    for z in range(nz):
        area = u16(hdr, z * 0x30 + 2)
        per = []
        for s in range(4):
            a = area + s if 2 <= area < 210 else area
            if a >= 0x11A:
                a = 0
            per.append(area_rec[a * 10 + 7])
        zone_light.append(per)
    for z in zone_light:
        for f in z:
            files.setdefault('a%d' % f, light_table(rom.narc('a/0/6/1')[f]))
    weather = {}
    for fw in range(len(BATTLE_WEATHER)):
        bw = BATTLE_WEATHER[fw]
        if bw:
            f = WEATHER_LIGHT[bw]
            files.setdefault('w%d' % f, light_table(rom.narc('a/0/6/2')[f]))
            weather[bw] = 'w%d' % f
    return {'zones': [['a%d' % f for f in z] for z in zone_light], 'files': files, 'weather': weather,
            'hours': ZONE_HOURS}


def main():
    import import_bw as I
    global OUT, HEADER, ATTRS
    rom = I.Rom(sys.argv[1] if len(sys.argv) > 1 else
                '/mnt/d/Games/DS Files/roms/nds/Pokemon - Black Version (USA, Europe) (NDSi Enhanced).nds')
    I.apply_game_names()
    import game as G
    b2 = G.is_b2()
    if b2:      # Black 2 (later Unova): its own files and tables, next to Black's
        OUT, HEADER, ATTRS = G.out_path(OUT), 'src/data/b2_battle_bg.h', 20
        tile_attr = TILE_ATTR_B2
        check_tile_attr(rom, TILE_ATTR_B2, TILE_ATTR_ADDR_B2, TILE_ATTR_OVERLAY_B2)
    else:
        tile_attr = TILE_ATTR
        check_tile_attr(rom, TILE_ATTR, TILE_ATTR_ADDR, TILE_ATTR_OVERLAY)
    # a/1/5/2 file 0's rows: Black 2's are 0x2C bytes (overlay 168 0x021def52: [0] outdoor, [1]
    # seasonal, [2 + attr] background, [0x16 + attr] platform, 2 bytes unused)
    row = 2 + 2 * ATTRS + (2 if b2 else 0)
    files = rom.narc('a/0/1/1')
    sel, bgf, stf = rom.narc('a/1/5/2')
    os.makedirs(OUT + '/tex', exist_ok=True)
    done = {}
    if b2:
        # Black 2's battle view (overlay 168) has the entries in u16s (-1 = none). A background is 64
        # bytes (0x021de170): 8 variants of the model, then of its joint, texture-scroll and material
        # animations (+16 each, 0x021de1a2); the variant is the season (variants 4-7 are asked for by
        # particular battles, 0x021de12e / 0x021de162: not used here); a variant without a model uses
        # variant 0's, its animations are its own. Material animations (BMA0) aren't converted (as
        # elsewhere, bw/demos.py). A platform is 66 bytes - a u16, then per kind (model, 3 animations)
        # per season a pair, one for each side: 0x021ddcb0 reads kind k, season s, side d at +2 + 16k
        # + 4s + 2d, side 0 the player's (0x021f2f54: z 0x572F), 1 the foe's - Black 2 can give the
        # two platforms different models
        bgs = []
        for i in range(len(bgf) // 64):
            h = struct.unpack_from('<32h', bgf, 64 * i)
            out = []
            for s in range(4):
                m = h[s] if h[s] != -1 else h[0]
                anims = [h[8 * k + s] for k in (1, 2, 3) if h[8 * k + s] != -1]
                out.append(export_model(files, m, anims, done) if m != -1 else None)
            bgs.append(out)
        stages = []
        for i in range(len(stf) // 66):
            h = struct.unpack_from('<33h', stf, 66 * i)
            sides = [season_models(files, [h[1 + 8 * k + 2 * s + d] for k in range(4) for s in range(4)], done)
                     for d in range(2)]
            stages.append({'player': sides[0], 'foe': sides[1]})
        vs3 = None          # Black 2's vs3 mode only moves the platforms (0x021dde10)
    else:
        bgs = [season_models(files, e, done) for e in entries(bgf, 64)]
        stages = [season_models(files, e[1:], done) for e in entries(stf + b'\0' * 4, 68)]
        vs3 = export_model(files, 86, [87], done)
    camera = {'at': [0, 0x299A / 4096, 0], 'eye': [0x6B33 / 4096, 0x6B33 / 4096, 0x114CD / 4096],
              'sin': 0x399 / 4096, 'cos': 0xF97 / 4096, 'aspect': 0x159A / 4096, 'near': 1, 'far': 512,
              'player': [0, 0, 0x572F / 4096], 'foe': [0, 0, -0xCB7D / 4096],
              'vs3': {'model': vs3, 'player': [0, 0, 10.0], 'foe': [0, 0, -15.0]}}
    hdr = rom.narc('a/0/1/2')[0]
    nz = len(hdr) // 0x30
    light = lights(rom, hdr, nz)
    # each zone's battle weather from its header's field weather (the field's weather of the moment
    # can differ: scripts and seasons change it; not followed)
    fw = [u16(hdr, z * 0x30 + 0x1C) & 0x3F for z in range(nz)]
    light['zoneWeather'] = [BATTLE_WEATHER[w] if w < len(BATTLE_WEATHER) else 0 for w in fw]
    with open(OUT + '/battle.json', 'w') as f:
        json.dump({'bgs': bgs, 'stages': stages, 'models': done, 'camera': camera, 'light': light},
                  f, separators=(',', ':'))

    # --- the game's side
    rows = [sel[row * i:row * i + row] for i in range(len(sel) // row)]
    zone_bg = [(u16(hdr, z * 0x30 + 0x1E) >> 5) & 31 for z in range(nz)]
    attr_of = dict(tile_attr)
    # every chunk the Unova matrices use: its squares' battle attributes, run-length coded
    # (pairs: count - 1, attribute; 1024 squares, rows of 32)
    zones = [I.Zone(rom, z) for z in range(nz)]
    cells = {}
    chunk_rle = {}
    chunk8 = rom.narc('a/0/0/8')
    for z in zones:
        for cx, cy, cid in z.chunks:
            cells[(z.matrix, cx, cy)] = cid
            if cid in chunk_rle:
                continue
            data = chunk8[cid]
            magic, sec = I.container(data)
            seq = [0] * 1024
            if magic in (b'WB', b'GC'):
                t = sec[1]
                tw, th = u16(t, 0), u16(t, 2)
                for y in range(min(th, 32)):
                    for x in range(min(tw, 32)):
                        seq[y * 32 + x] = attr_of.get(u16(t, 4 + 8 * (y * tw + x) + 4), 0)
            rle = []
            i = 0
            while i < 1024:
                j = i
                while j < 1024 and j - i < 256 and seq[j] == seq[i]:
                    j += 1
                rle += [j - i - 1, seq[i]]
                i = j
            chunk_rle[cid] = rle
    cids = sorted(chunk_rle)
    P = 'sB2' if b2 else 'sBw'
    with open(HEADER, 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/battlebg.py from Pokémon %s: how its battles choose\n'
                '// their background and platforms (see that script for the addresses).\n\n' % ('Black 2' if b2 else 'Black'))
        f.write('#define %sBATTLE_ATTRS %d\n' % (P[1:].upper() + '_', ATTRS))
        f.write('// a/1/5/2 file 0: per background type, [0] outdoor, [1] seasonal, [2 + attr] background, [%d + attr] platform\n' % (2 + ATTRS))
        f.write('static const u8 %sBattleField[%d][%d] =\n{\n' % (P, len(rows), row))
        for r in rows:
            f.write('    {%s},\n' % ', '.join(str(b) for b in r))
        f.write('};\n\n// zone header +0x1E bits 5-9: each zone\'s battle background type\n')
        f.write('static const u8 %sZoneBattleBg[%d] =\n{\n' % (P, nz))
        for i in range(0, nz, 16):
            f.write('    %s,\n' % ', '.join(str(v) for v in zone_bg[i:i + 16]))
        f.write('};\n\n// each chunk\'s squares\' battle attributes (overlay 21 0x021d8ea0 applied to the map attribute),\n'
                '// run-length coded: (count - 1, attribute) pairs, rows of 32\n')
        for cid in cids:
            f.write('static const u8 %sChunkAttr%d[] = {%s};\n' % (P, cid, ', '.join(str(v) for v in chunk_rle[cid])))
        f.write('\n// (matrix, chunk x, chunk y) -> the chunk\'s attributes\n')
        f.write('static const struct BwBattleAttrCell %sBattleAttrCells[] =\n{\n' % P)
        for (m, cx, cy), cid in sorted(cells.items()):
            f.write('    {%d, %d, %d, %sChunkAttr%d},\n' % (m, cx, cy, P, cid))
        f.write('};\n')
    print('battlebg: %d backgrounds, %d platforms, %d models, %d chunks' % (len(bgs), len(stages), len(done), len(cids)))


if __name__ == '__main__':
    main()
