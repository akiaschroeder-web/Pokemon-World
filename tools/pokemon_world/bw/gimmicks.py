"""Pokémon World: the 3D models of Black's zone gimmicks (the gyms' curtains, switches and doors, N's
Castle's Light Stone, the Poké Balls of Castelia's and the Moor of Icirrus's scenes, Nuvema's birds).

A zone gimmick's overlay makes its models with GFL's G3D utility: a GFL_G3D_UTIL_SETUP {resources,
count, objects, count} in the overlay; a resource is {u32 archive, u32 file, u32 0}; an object is
{u16 model resource, u16 -, u16 texture resource, u16 -, animations*, u32 count} with a u32 resource
per animation. The overlay's code then places the objects (Black's FLD_EXP_OBJ, 0x021be310-0x021be760:
per object a position, a hidden flag; per animation valid / stopped / looping flags and a frame, one
frame further per field tick, 0x021be580) - src/bw_cmds_b.inc does that part, as each overlay does.

Output, graphics/unova/gimmicks/:
  <set>.json  {objs: [model index per object], models: [{mesh, anim, bones, step, textures, draws,
              patterns: {}, scroll: {}, anims: [{kind, frames, file | patterns | scroll}]}]}
              kind: 'jnt' joints (file: baked bone matrices, its own step), 'pat' texture patterns
              (group -> [[frame, texture]]), 'srt' texture scrolling (group -> [u values, v values]),
              'mat' material transparency (group -> alpha 0-31 per frame), 'vis' hidden joints
  <set>_m<k>.bin / .anim / _a<j>.anim, tex/*.png
and src/data/bw_gimmicks.h: the sets' ids, object counts and each animation's frame count (the
lengths the commands wait for, read from the animation files).
"""

import json
import os
import struct

import demos
import export3d
import nitro

OUT = 'graphics/unova/gimmicks'
MAX_ANIMS = 9

# (C name, overlay, GFL_G3D_UTIL_SETUP address, what it is). The overlays are the zones' gimmicks
# (Black's zone -> gimmick table): the gyms', N's Castle's (64), the Poké Ball scenes' (59), Nuvema's (65)
SETS = [
    ('STRIATON', 42, 0x021f3a58, 'Striaton Gym: 9 floor switches, 3 curtains (a/1/2/2)'),
    ('NACRENE', 40, 0x021f38ec, "Nacrene Gym: the bookshelf to Lenora's room (a/1/1/0)"),
    ('CASTELIA_GYM', 38, 0x021f464c, 'Castelia Gym: honey doors, poles, walls, the cocoon (a/1/3/5)'),
    ('NIMBASA', 39, 0x021f4c18, 'Nimbasa Gym: the coaster carts, switches and rails (a/1/0/7)'),
    ('DRIFTVEIL', 43, 0x021f4318, "Driftveil Gym: the lifts and the elevator (a/1/3/8)"),
    ('DRIFTVEIL_ENTRANCE', 44, 0x021f39e8, "Driftveil Gym's entrance: the elevator (a/1/3/8)"),
    ('ICIRRUS', 45, 0x021f3b50, 'Icirrus Gym: the three turning bridges and their switches (a/1/5/3)'),
    ('OPELUCID', 46, 0x021f4120, 'Opelucid Gym: the dragon statue, its arms and levers (a/1/6/2)'),
    ('NCASTLE', 64, 0x021f3c30, "N's Castle: the Light Stone (Black's), the Poke Ball (a/2/1/9)"),
    ('BALL_ZORUA', 59, 0x021f3e74, "Castelia (zone 47): Poke Ball out / in, Zorua's smoke (a/2/0/4, a/2/1/8)"),
    ('BALL', 59, 0x021f3e84, 'Castelia (zone 53), Moor of Icirrus: Poke Ball out / in (a/2/0/4)'),
    ('NUVEMA_DAY', 65, 0x021f38f8, "Nuvema Town: the birds (day, a/2/2/8)"),
    ('NUVEMA_NIGHT', 65, 0x021f3918, "Nuvema Town: the birds (evening and night, a/2/2/8)"),
    ('ABYSSAL', None, None, "Abyssal Ruins (zones 241-244): the sea floor's scenery (a/1/9/0)"),
    ('SUBWAY', None, None, "Battle Subway platform (zone 76): the trains and their doors (a/0/7/5)"),
    ('LEAGUE', 49, 0x021f3894, "Pokemon League (zone 137): the lift, its glow, the Elite Four's lights (a/1/5/7)"),
    ('LEAGUE_TOP', 50, 0x021f38a4, "Pokemon League (zone 138): the lift at the top, its glow (a/1/5/7)"),
    ('MISTRALTON', 41, 0x021f40a4, "Mistralton Gym (zone 108): the ten cannons (a/1/2/1)"),
]

# sets whose overlay makes its models without a GFL_G3D_UTIL_SETUP: (resources, objects) as read_setup
# gives them. ABYSSAL: overlay 57's 0x135 (init 0x021f36c1) loads a/1/9/0 files 0x021f38a8 {1, 3, 5, 2,
# 4, 6, 0}: models from resources 0-2 (0x021f387c), animations from 3-6 on models 0x021f3888 {0, 1, 2, 0}
# SUBWAY: the Battle Subway's tool 0x15A subs 0x12-0x14 (overlay 52 0x021f37c0 -> overlay 21 0x021d0218,
# a field effect of resource set 14, a/0/7/5): train model 0x55 + k (0x021db8cc, b_train01-08), its
# four door animations 0x7C-0x7F (0x021db8c4, b_train_a1-a4) - one object per train
MANUAL = {
    'SUBWAY': ([(75, 0x55 + k) for k in range(8)] + [(75, 0x7C + k) for k in range(4)],
               [(k, k, [8, 9, 10, 11]) for k in range(8)]),
    'ABYSSAL': ([(190, 1), (190, 3), (190, 5), (190, 2), (190, 4), (190, 6), (190, 0)],
                [(0, 0, [3, 6]), (1, 1, [4]), (2, 2, [5])]),
}

# Black 2's (its zone -> gimmick id table is a/1/0/2's file 0, {u32 zone, u32 id}; which overlay an id
# loads isn't a plain table in its code, so the gyms' overlays are told apart by their models' names -
# and by the overlay holding the functions the zone's commands call: Driftveil's is 96, not 102, whose
# four carts on rails with switches (a/2/9/2) are some other place's)
B2_SETS = [
    ('ELESA', 92, 0x021effd8, "Nimbasa Gym (zone 63): Elesa's runway - lights, fans, the displays (a/1/0/8)"),
    ('BURGH', 91, 0x021ef7e0, 'Castelia Gym (zones 29, 488): the cocoon, its sphere, the vacuum (a/1/3/5)'),
    ('SKYLA', 94, 0x021f0254, 'Mistralton Gym (zone 108): the fans, the boxes, the wind (a/1/2/2)'),
    ('CLAY', 96, 0x021efc94, 'Driftveil Gym (zone 97): the conveyor belts, the platforms\' lights, the elevator (a/1/3/8)'),
    ('CLAY_ENTRANCE', 97, 0x021ef118, "Driftveil Gym's entrance (zone 98): the lift (a/1/3/8)"),
    ('DRAYDEN', 99, 0x021efbd4, 'Opelucid Gym (zone 121): the dragon statues and the ride (a/1/6/0)'),
    ('ROXIE', 100, 0x021ef0a4, 'Virbank Gym (zones 455, 502): the speakers (a/2/6/4)'),
    ('MARLON', 101, 0x021f0478, 'Humilau Gym (zone 473): the lotus pads and the water (a/2/7/6)'),
    ('STADIUM', 134, 0x021f09e8, "the World Tournament's stadium (zone 193): its screens and effects (a/2/6/3)"),
]

TAGS = {b'BCA0': b'JNT0', b'BTA0': b'SRT0', b'BTP0': b'PAT0', b'BMA0': b'MAT0', b'BVA0': b'VIS0'}
KIND = {b'BCA0': 'jnt', b'BTA0': 'srt', b'BTP0': 'pat', b'BMA0': 'mat', b'BVA0': 'vis'}


B2_STADIUM_EFFECTS = 20     # ov134 0x021eedfc: an entrant's effect, left and right (files 34 + 8 * effect + 4 * side)


def stadium_effects(res, objs):
    """The stadium's objects the overlay loads as it goes, after the setup's 15: per effect and side one
    object (BMD, then BMA, BCA, BTA: 0x021eedfc), and the Champions' two per side (0x021ef974: files 194 +
    2 * side with its BCA, 198 + 4 * side with its three)."""
    def add(files):
        n = len(res)
        res.extend((263, f) for f in files)
        objs.append((n, n, [n + 1 + k for k in range(len(files) - 1)]))
    for e in range(B2_STADIUM_EFFECTS):
        for side in range(2):
            f = 34 + 8 * e + 4 * side
            add([f, f + 1, f + 2, f + 3])
    for side in range(2):
        add([194 + 2 * side, 195 + 2 * side])
        add([198 + 4 * side + k for k in range(4)])


def load_bma(buf):
    """{material: its alpha (0-31) per frame} of a material animation; its colours never change here. A
    material's entry: five words - diffuse, ambient, specular, emission, alpha - whose low 16 bits are an
    offset to a value per frame unless bit 29 says the word holds the value."""
    b = nitro.blocks(buf).get(b'MAT0')
    _, it = nitro.read_dict(buf, b + 8)[0]
    base = b + struct.unpack_from('<I', buf, it)[0]
    n = struct.unpack_from('<H', buf, base + 4)[0]
    out = {}
    for name, e in nitro.read_dict(buf, base + 8):
        w = struct.unpack_from('<I', buf, e + 16)[0]
        out[name] = [w & 0x1F] * n if w & 0x20000000 else list(buf[base + (w & 0xFFFF):base + (w & 0xFFFF) + n])
    return out


def frame_count(buf):
    tag = TAGS.get(bytes(buf[:4]))
    b = nitro.blocks(buf).get(tag) if tag else None
    if b is None:
        return 0
    _, it = nitro.read_dict(buf, b + 8)[0]
    return struct.unpack_from('<H', buf, b + struct.unpack_from('<I', buf, it)[0] + 4)[0]


def read_setup(rom, ovnum, addr):
    ov = rom.loadArm9Overlays()[ovnum]
    lo, d = ov.ramAddress, bytes(ov.data)

    def u(a):
        return struct.unpack_from('<I', d, a - lo)[0]
    r, nr, o, no = u(addr), u(addr + 4), u(addr + 8), u(addr + 12)
    res = [(u(r + 12 * k), u(r + 12 * k + 4)) for k in range(nr)]
    objs = []
    for k in range(no):
        w0, w1, at, ac = (u(o + 16 * k + 4 * j) for j in range(4))
        objs.append((w0 & 0xFFFF, w1 & 0xFFFF, [u(at + 4 * j) for j in range(ac)]))
    return res, objs


def tex_name(prefix, tname):
    return '%s_%s.png' % (prefix, ''.join(ch if ch.isalnum() or ch in '_-' else '_' for ch in tname))


def remove(paths):
    for p in paths:
        try:
            os.remove(p)
        except OSError:
            pass


def export_model(name, bmd, anims):
    """One object kind: its mesh in the bind pose, then each animation (bytes) as the page applies it."""
    md = nitro.load_bmd(bmd)[0]
    mesh = demos.run_sbc_bones(md)
    texset = export3d.TextureSet(bmd)
    demos.STEP = 1
    base = demos.write_model(None, None, md, mesh, {}, (0, 0, None), {}, {}, 1, bmd, name=name, out=OUT, texset=texset)
    written = set(base['textures'])
    groups = demos.LAST_GROUPS
    out = []
    for j, a in enumerate(anims):
        magic = bytes(a[:4])
        n = frame_count(a)
        e = {'kind': KIND.get(magic, '?'), 'frames': n}
        tmp = '%s_a%d' % (name, j)
        if magic in (b'BCA0', b'BVA0'):
            curves, vis = ({}, (0, 0, None))
            if magic == b'BCA0':
                curves, _ = demos.load_bca(a)
            else:
                vis = demos.load_bva(a)
            demos.STEP = 1 if n <= 200 else 2
            mi = demos.write_model(None, None, md, mesh, curves, vis, {}, {}, max(n - 1, 1), bmd, name=tmp, out=OUT,
                                   texset=texset)
            e['file'] = mi['anim']
            e['step'] = demos.STEP
            remove(['%s/%s' % (OUT, mi['mesh'])] + ['%s/tex/%s' % (OUT, t) for t in mi['textures'] if t not in written])
        elif magic in (b'BTP0', b'BTA0'):
            pats = demos.load_btp(a) if magic == b'BTP0' else {}
            srt = demos.load_bta(a) if magic == b'BTA0' else {}
            demos.STEP = 1
            mi = demos.write_model(None, None, md, mesh, {}, (0, 0, None), pats, srt, 1, bmd, name=tmp, out=OUT,
                                   texset=texset)
            if magic == b'BTP0':
                e['patterns'] = mi['patterns']
            else:
                e['scroll'] = mi['scroll']
            remove(['%s/%s' % (OUT, mi['mesh']), '%s/%s' % (OUT, mi['anim'])]
                   + ['%s/tex/%s' % (OUT, t) for t in mi['textures'] if t not in written])
        elif magic == b'BMA0':
            alphas = load_bma(a)
            e['alpha'] = {gi: alphas[m] for gi, m in enumerate(groups) if any(v != 31 for v in alphas.get(m, []))}
        out.append(e)
    # every texture (the patterns' too), under the model's own name, in the texture set's order
    textures = []
    for tname, pngdata, _, _ in texset.images:
        fn = tex_name(name, tname)
        with open('%s/tex/%s' % (OUT, fn), 'wb') as f:
            f.write(pngdata)
        textures.append(fn)
    base['textures'] = textures
    base['anims'] = out
    demos.STEP = 2
    return base


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def ica_translations(buf):
    """A GFL ICA binary (u32 frames, 4 flag bytes, per frame its rotation then its translation, floats)
    -> its translation per frame as Black loads it (0x0201183c: x * 4096.0f, then + 0.5f if > 0 else
    - 0.5f, truncated)."""
    n = struct.unpack_from('<I', buf, 0)[0]
    out = []
    for k in range(n):
        v = struct.unpack_from('<3f', buf, 8 + 24 * k + 12)
        out.append([int(f32(f32(x * 4096.0) + (0.5 if x > 0 else -0.5))) for x in v])
    return out


def nimbasa_paths(rom, arc):
    """Nimbasa Gym's ride: per route (cart * 2 + switch) the rider's path, the a/1/0/7 file overlay 39
    0x021f4c38 names (its update 0x021f3a34 puts the rider at the cart's place + the translation at
    the cart's frame, 0x02011688)."""
    ov = rom.loadArm9Overlays()[39]
    d = bytes(ov.data)
    files = [struct.unpack_from('<I', d, 0x021f4c38 + 4 * k - ov.ramAddress)[0] for k in range(8)]
    return [ica_translations(arc(107)[f]) for f in files]


BLOCKER_CODE = 185      # Black's OBJ code that draws nothing and stands for a wall of params 0x0E x 0x10 tiles


def blockers(arc):
    """Black's invisible blockers: per zone (a/0/1/2) its actors (a/1/2/5, 0x24 bytes each) of OBJ code
    185 off rails: zone, actor id, tile x, z, width, depth (params 0x0E / 0x10, 0: 1), height (0x20, fx32
    >> 16: tiles)."""
    zt = arc(12)[0]
    out = []
    for zi in range(len(zt) // 0x30):
        e = arc(125)[struct.unpack_from('<H', zt, zi * 0x30 + 0x16)[0]]
        nf, nn = e[4], e[5]
        for i in range(nn):
            r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
            uid, code = struct.unpack_from('<2H', r, 0)
            if code != BLOCKER_CODE or struct.unpack_from('<I', r, 0x18)[0]:
                continue
            w, d = struct.unpack_from('<2H', r, 0x0E)
            x, z = struct.unpack_from('<2H', r, 0x1C)
            y = struct.unpack_from('<i', r, 0x20)[0]
            out.append((zi, uid, x, z, max(w, 1), max(d, 1), y >> 16))
    return out


def zone_actors(arc, zone):
    """A zone's actors off rails: actor id, OBJ code, script, tile x, z, height in tiles (0x20 >> 16)."""
    zt = arc(12)[0]
    e = arc(125)[struct.unpack_from('<H', zt, zone * 0x30 + 0x16)[0]]
    nf, nn = e[4], e[5]
    out = []
    for i in range(nn):
        r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
        if struct.unpack_from('<I', r, 0x18)[0]:
            continue
        uid, code = struct.unpack_from('<2H', r, 0)
        scr = struct.unpack_from('<H', r, 0x0A)[0]
        x, z = struct.unpack_from('<2H', r, 0x1C)
        out.append((uid, code, scr, x, z, struct.unpack_from('<i', r, 0x20)[0] >> 16))
    return out


B2_BURGH_ZONE = 29          # Castelia Gym's hall (zone 488: Burgh's room, overlay 91 too)
B2_BURGH_REGIONS = 0x021ef8b0   # ov91: 9 x {u8 x, z, w, d; u32 kind; fx32 height} (0x021ef58c -> 0x021ba624)
B2_BURGH_PODS = 0x021ef91c      # ov91: 16 x 9 bytes (0x021eedb4)
B2_BURGH_COCOONS = 0x021ef7cc   # ov91: 2 x {u8 x, y, z} tiles (0x021ef5d0)
B2_BURGH_POD_KIND = 0x1810001   # a region of this kind is a pod (the others are walkways)


def burgh(rom, game):
    """Black 2's Castelia Gym (overlay 91): its three floors, the pods' launches, the cocoons and the
    launches' paths, as C (src/bw_cmds_b.inc's B2Burgh*)."""
    import ndspy.narc

    def files(p):
        return [bytes(f) for f in ndspy.narc.NARC(rom.getFileByName(game.path(p))).files]
    ov = rom.loadArm9Overlays()[91]
    d, lo = bytes(ov.data), ov.ramAddress
    # the hall's map chunk: zone -> matrix -> its one chunk; a GC container's two tile layers are the
    # ground (height 0) and the floor above it (height 10); a tile {u16, u16, u16 behaviour, u16 flags}
    zt = files('a/0/1/2')[0]
    mat = files('a/0/0/9')[struct.unpack_from('<H', zt, B2_BURGH_ZONE * 0x30 + 4)[0]]
    assert struct.unpack_from('<HH', mat, 4) == (1, 1)
    chunk = files('a/0/0/8')[struct.unpack_from('<I', mat, 8)[0]]
    assert chunk[:2] == b'GC'
    offs = struct.unpack_from('<5I', chunk, 4)
    floors = []
    for layer in (1, 2):
        t = chunk[offs[layer]:offs[layer + 1]]
        w, h = struct.unpack_from('<HH', t, 0)
        assert w == 32
        rows = []
        for z in range(h):
            m = 0
            for x in range(w):
                beh, fl = struct.unpack_from('<HH', t, 4 + 8 * (z * w + x) + 4)
                if not (beh == 0xFF or fl & 1):
                    m |= 1 << x
            rows.append(m)
        floors.append(rows)
    # height 20: the walkways (regions), less the pods standing on them
    regions = [struct.unpack_from('<4BIi', d, B2_BURGH_REGIONS + 12 * k - lo) for k in range(9)]
    assert all(r[5] == 20 << 16 for r in regions)
    top = [0] * len(floors[0])
    for want in (True, False):
        for x0, z0, w, h, kind, _ in regions:
            if (kind != B2_BURGH_POD_KIND) != want:
                continue
            for z in range(z0, z0 + h):
                for x in range(x0, x0 + w):
                    top[z] = top[z] | 1 << x if want else top[z] & ~(1 << x)
    floors.append(top)
    pods = [struct.unpack_from('<9B', d, B2_BURGH_PODS + 9 * k - lo) for k in range(16)]
    cocoons = [struct.unpack_from('<3B', d, B2_BURGH_COCOONS + 3 * k - lo) for k in range(2)]
    # the paths (a/1/3/5, loaded by 0x02015b88): u32 frames, u8 x 4, then per frame 9 floats - scale,
    # rotation (degrees), translation; 0x021ef274 puts the ball (and the player) at the translation +
    # (16, 0, 16) tiles, shown while the scale isn't 0
    paths = []
    for f in files('a/1/3/5')[:max(pd[0] for pd in pods) + 1]:
        n = struct.unpack_from('<I', f, 0)[0]
        pts = []
        for k in range(n):
            v = struct.unpack_from('<9f', f, 8 + 36 * k)
            pts.append((int(round(v[6] * 4096)) + 0x100000, int(round(v[7] * 4096)), int(round(v[8] * 4096)) + 0x100000,
                        int(v[0] + v[1] + v[2] > 0)))
        paths.append(pts)
    actors = []
    e = files('a/1/2/5')[struct.unpack_from('<H', zt, B2_BURGH_ZONE * 0x30 + 0x16)[0]]
    nf, nn = e[4], e[5]
    for i in range(nn):
        r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
        actors.append((struct.unpack_from('<H', r, 0)[0], struct.unpack_from('<i', r, 0x20)[0] >> 16))
    out = ['', '// Castelia Gym (Black 2, zone %d; overlay 91): per floor (heights 0, 10, 20 tiles) the tiles one walks' % B2_BURGH_ZONE,
           '// on, a row a word (bit x): the map chunk\'s two tile layers, and the walkways less the pods (0x%08x)' % B2_BURGH_REGIONS,
           'static const u32 sB2BurghFloor[3][%d] =' % len(top), '{']
    for fl in floors:
        out.append('    {%s},' % ', '.join('0x%08X' % m for m in fl))
    out += ['};', '// the pods (0x%08x): path file, way in (low) and out (high), flags (bit 0: from zone 488, bit 1:' % B2_BURGH_PODS,
            '// backwards, >> 2: to the other zone), the pod, where it lands (x, height, z in tiles)',
            'static const u8 sB2BurghPod[%d][9] =' % len(pods), '{']
    out += ['    {%s},' % ', '.join(str(v) for v in pd) for pd in pods]
    out += ['};', '// the cocoons (0x%08x): x, height, z in tiles' % B2_BURGH_COCOONS,
            'static const u8 sB2BurghCocoon[2][3] = {%s};' % ', '.join('{%d, %d, %d}' % c for c in cocoons),
            '// the hall\'s actors: actor, height (tiles)',
            'static const s8 sB2BurghActor[%d][2] = {%s};' % (len(actors), ', '.join('{%d, %d}' % a for a in actors)),
            '// the launches\' paths (a/1/3/5): per frame the ball\'s place (fx32) and whether it is shown',
            'static const u16 sB2BurghPathStart[%d] = {%s};' % (len(paths) + 1, ', '.join(str(sum(len(q) for q in paths[:k])) for k in range(len(paths) + 1))),
            'static const s32 sB2BurghPath[][4] =', '{']
    for pts in paths:
        out += ['    {%d, %d, %d, %d},' % v for v in pts]
    out.append('};')
    print('gimmicks: castelia (Black 2): %d pods, %d path frames' % (len(pods), sum(len(q) for q in paths)))
    return out


B2_SKYLA_WIND = 0x021f05a4     # ov94: u32 [51][23] - the gym's tiles for the wind (0x021eee2c, 0x021efcf0)
B2_SKYLA_FANS = 0x021f0368     # ov94: 17 x {s32 x, y, z} tiles - objects 1-17, the fans (0x021efdb8)
B2_SKYLA_PROPS = 0x021f02b4    # ov94: 2 x {s32 x, y, z} tiles - objects 18-19, the chute's gates
B2_SKYLA_WIND_SPEED = 0x021f0294   # ov94: s32 [4] by wind level - object 0's animation speed (fx32)
B2_SKYLA_FAN_SPEED = 0x021f02a4    # ov94: s32 [4] by wind level - the fans' speed (fx32)


def skyla(rom):
    """Black 2's Mistralton Gym (overlay 94): the wind's tiles (0 open, 1 a barrier, 2 the start line,
    3 the chute out, 4 Skyla's floor), the fans' and gates' places, the speeds by wind level, as C
    (src/bw_cmds_b.inc's B2Skyla*)."""
    ov = rom.loadArm9Overlays()[94]
    d, lo = bytes(ov.data), ov.ramAddress

    def words(a, n):
        return struct.unpack_from('<%di' % n, d, a - lo)
    out = ['', '// Mistralton Gym (overlay 94): its tiles for the wind by z, x (0x021f05a4: 0 open, 1 a barrier the',
           '// wind stops at, 2 the start line, 3 the chute out, 4 Skyla\'s floor)',
           'static const u8 sB2SkylaWind[51][23] =', '{']
    for z in range(51):
        out.append('    {%s},' % ', '.join(str(v) for v in words(B2_SKYLA_WIND + 0x5C * z, 23)))
    out.append('};')
    fans = words(B2_SKYLA_FANS, 51)
    assert all(fans[3 * i + 1] == 0 for i in range(17))
    out.append('static const u8 sB2SkylaFan[17][2] = {%s};   // objects 1-17: x, z tiles (0x021f0368)'
               % ', '.join('{%d, %d}' % (fans[3 * i], fans[3 * i + 2]) for i in range(17)))
    props = words(B2_SKYLA_PROPS, 6)
    out.append('static const u8 sB2SkylaGate[2][2] = {%s};   // objects 18-19: x, z tiles (0x021f02b4)'
               % ', '.join('{%d, %d}' % (props[3 * i], props[3 * i + 2]) for i in range(2)))
    out.append('static const s32 sB2SkylaWindSpeed[4] = {%s};   // by level (0x021f0294)' % ', '.join('%#x' % v for v in words(B2_SKYLA_WIND_SPEED, 4)))
    out.append('static const s32 sB2SkylaFanSpeed[4] = {%s};   // by level (0x021f02a4)' % ', '.join('%#x' % v for v in words(B2_SKYLA_FAN_SPEED, 4)))
    return out

B2_CLAY_BELTS = 0x021eff98      # ov96: 82 x {u32 kind, u8 x, z, way, light} - a belt's ends (0x021ef374)
B2_CLAY_BELT_POS = 0x021efdac   # ov96: 41 x {s32 x, y, z} - objects 0-40, the belts (0x021eee64)
B2_CLAY_LOOKOUTS = 0x021efca4   # ov96: 4 x {s32 x, y, z} - objects 77-80, the lookouts' lifts


def clay(rom):
    """Black 2's Driftveil Gym (overlay 96): its belts' ends (entries 2k and 2k+1 are belt k's two ends:
    the tile you stand on, the way you face, the platform's light it takes you to), the belts' and the
    lookouts' places, as C (src/bw_cmds_b.inc's B2Clay*)."""
    ov = rom.loadArm9Overlays()[96]
    d, lo = bytes(ov.data), ov.ramAddress
    out = ['', '// Driftveil Gym (overlay 96 0x021eff98): a belt\'s ends - x, z tiles, the way faced (Black\'s: 0 up, 1',
           '// down, 2 left, 3 right), the light of the platform it takes you to; entries 2k, 2k+1: belt k (object k)',
           'static const u8 sB2ClayBelt[82][4] =', '{']
    for i in range(82):
        kind, x, z, way, light = struct.unpack_from('<I4B', d, B2_CLAY_BELTS - lo + 8 * i)
        assert kind < 4 and way < 4 and light < 36
        out.append('    {%d, %d, %d, %d},' % (x, z, way, light))
    out.append('};')

    def pos(a, n, name, what):
        v = struct.unpack_from('<%di' % (3 * n), d, a - lo)
        out.append('static const s32 %s[%d][3] = {%s};   // %s' % (name, n, ', '.join('{%#x, %#x, %#x}' % v[3 * i:3 * i + 3] for i in range(n)), what))
    pos(B2_CLAY_BELT_POS, 41, 'sB2ClayBeltPos', 'objects 0-40 (0x021efdac)')
    pos(B2_CLAY_LOOKOUTS, 4, 'sB2ClayLookoutPos', 'objects 77-80 (0x021efca4)')
    return out

B2_DRAYDEN_POS = 0x021efc34     # ov99: 5 x {s32 x, y, z} - the objects' places (0x021eed44)
B2_DRAYDEN_RUNS = 0x021efe7c    # ov99: 32 x {u8 path, pad, s32 from, to} - a ride's frames along a path (0x021ef340)
B2_DRAYDEN_PATHS = 0x021efbfc   # ov99: 6 x u32 - the paths' files in a/1/6/0 (21-26)
B2_DRAYDEN_STEPS = 0x021efffc   # ov99: [4 levels][3 places][4 ways] x 24 bytes - a ride (0x021ef194)
B2_DRAYDEN_ARROWS = 0x021efd20  # ov99: [4][3][2] u32 - the arrows' set by place and level opened (0x021eef64)
B2_DRAYDEN_REGIONS = 0x021efcc0 # ov99: 12 x {u8 x, z, w, d; s32 height} - ground added at 0x021eeee4


def drayden(rom):
    """Black 2's Opelucid Gym (overlay 99): the dragon's rides - the paths (a/1/6/0 files 21-26: per frame
    scale, rotation, translation as floats; the translation, world units, is where the rider is from the
    object's place), the rides by level, place and way, the arrows' sets, the added ground, as C
    (src/bw_cmds_b.inc's B2Drayden*)."""
    import ndspy.narc
    ov = rom.loadArm9Overlays()[99]
    d, lo = bytes(ov.data), ov.ramAddress
    narc = ndspy.narc.NARC(rom.getFileByName('a/1/6/0'))
    files = struct.unpack_from('<6I', d, B2_DRAYDEN_PATHS - lo)
    out = ['', '// Opelucid Gym (overlay 99): the dragon\'s paths (a/1/6/0 files %s): per frame the rider\'s place from' % ', '.join(map(str, files)),
           '// its object\'s, in 1/8 world units (fx32 >> 9)']
    lens = []
    rows = []
    for fi in files:
        f = narc.files[fi]
        n = struct.unpack_from('<I', f, 0)[0]
        rec = (len(f) - 8) // n
        assert rec == 36
        lens.append(n)
        pts = []
        for i in range(n):
            x, y, z = struct.unpack_from('<3f', f, 8 + rec * i + 24)
            pts.append('{%d,%d,%d}' % (round(x * 8), round(y * 8), round(z * 8)))
        rows.append(pts)
    m = max(lens)
    out.append('static const s16 sB2DraydenPath[6][%d][3] =' % m)
    out.append('{')
    for pts in rows:
        out.append('    {%s},' % ','.join(pts))
    out.append('};')
    out.append('static const u16 sB2DraydenPathLen[6] = {%s};' % ', '.join(map(str, lens)))
    runs = []
    for i in range(32):
        p, a, b = struct.unpack_from('<B3xii', d, B2_DRAYDEN_RUNS - lo + 12 * i)
        runs.append('{%d, %d, %d}' % (p, a, b))
    out.append('static const s16 sB2DraydenRun[32][3] = {%s};   // path, from frame, to frame (0x021efe7c)' % ', '.join(runs))
    out.append('// a ride by level, place (0 left, 1 right, 2 middle), way (Black\'s 0 up, 1 down, 2 left, 3 right): the dragon\'s run,')
    out.append('// the riders\' object, the first rider\'s run and actor, the second\'s, which riders ride, the camera (0x021efffc)')
    out.append('static const u8 sB2DraydenStep[4][3][4][9] =')
    out.append('{')
    for lv in range(4):
        out.append('    {')
        for pl in range(3):
            st = []
            for k in range(4):
                v = struct.unpack_from('<6H3I', d, B2_DRAYDEN_STEPS - lo + lv * 0x120 + pl * 0x60 + k * 0x18)
                assert all(x < 256 for x in v)
                st.append('{%s}' % ', '.join(map(str, v)))
            out.append('        {%s},' % ', '.join(st))
        out.append('    },')
    out.append('};')
    ar = struct.unpack_from('<24i', d, B2_DRAYDEN_ARROWS - lo)
    out.append('static const u8 sB2DraydenArrows[4][3][2] = {%s};   // by level, place, the level opened (0x021efd20)'
               % ', '.join('{%s}' % ', '.join('{%d, %d}' % (ar[lv * 6 + p * 2], ar[lv * 6 + p * 2 + 1]) for p in range(3)) for lv in range(4)))
    pos = struct.unpack_from('<15i', d, B2_DRAYDEN_POS - lo)
    out.append('static const s32 sB2DraydenPos[5][3] = {%s};   // the objects (0x021efc34)'
               % ', '.join('{%#x, %#x, %#x}' % pos[3 * i:3 * i + 3] for i in range(5)))
    reg = []
    for i in range(12):
        x, z, w, dd, h = struct.unpack_from('<4Bi', d, B2_DRAYDEN_REGIONS - lo + 8 * i)
        reg.append('{%d, %d, %d, %d, %d}' % (x, z, w, dd, h >> 16))
    out.append('static const u8 sB2DraydenRegion[12][5] = {%s};   // x, z, w, d, height in tiles (0x021efcc0)' % ', '.join(reg))
    return out


B2_MARLON_ENTRIES = 0x021f05c0  # ov101: 37 x {u8 x, z, way, reach} - where you board a pad (0x021eedb0, 0x021ef7bc)
B2_MARLON_PADS = (0x021f04b8, 0x021f053c)   # ov101: 11 x {s32 x, y, z} - the pads, first / once ridden back (0x021eef6c)


def marlon(rom):
    """Black 2's Humilau Gym (overlay 101): the lily pads - where you board one (your tile, the way it floats,
    how far its middle can go plus 3) and the pads' places (tiles of their middles), as C
    (src/bw_cmds_b.inc's B2Marlon*)."""
    ov = rom.loadArm9Overlays()[101]
    d, lo = bytes(ov.data), ov.ramAddress
    ent = [tuple(d[B2_MARLON_ENTRIES - lo + 4 * i:B2_MARLON_ENTRIES - lo + 4 * i + 4]) for i in range(37)]
    out = ['', '// Humilau Gym (overlay 101): where you board a pad - your tile, the way it floats (0 up, 1 down, 2 left,',
           '// 3 right), its reach (0x021f05c0); the pads\' middles, first and once ridden back from Marlon (0x021f04b8, 0x021f053c)',
           'static const u8 sB2MarlonEntry[37][4] = {%s};' % ', '.join('{%d, %d, %d, %d}' % e for e in ent)]
    sets = []
    for t in B2_MARLON_PADS:
        ps = []
        for i in range(11):
            x, y, z = struct.unpack_from('<3i', d, t - lo + 12 * i)
            assert x & 0xFFFF == 0x8000 and z & 0xFFFF == 0x8000
            ps.append('{%d, %d}' % (x >> 16, z >> 16))
        sets.append('{%s}' % ', '.join(ps))
    out.append('static const u8 sB2MarlonPad[2][11][2] = {%s};' % ', '.join(sets))
    return out


MISTRALTON_FLIGHTS = range(9, 23)     # a/1/2/1: the cannons' flights (0x021f4320 names them)


def mistralton_paths(arc):
    """Mistralton Gym's flights: u32 frames, 4 flag bytes, then a translation per frame (floats, from the
    cannon's place), made fx32 as 0x0201183c makes them."""
    out = []
    for k in MISTRALTON_FLIGHTS:
        buf = arc(121)[k]
        n = struct.unpack_from('<I', buf, 0)[0]
        assert len(buf) == 8 + 12 * n, k
        out.append([[int(f32(f32(x * 4096.0) + (0.5 if x > 0 else -0.5))) for x in struct.unpack_from('<3f', buf, 8 + 12 * i)]
                    for i in range(n)])
    return out


def write(rom):
    """rom: an ndspy NintendoDSRom of Black or Black 2 (its sets, graphics/unova2/gimmicks, b2_gimmicks.h)."""
    import ndspy.narc
    import game
    b2 = game.is_b2()
    sets = B2_SETS if b2 else SETS
    pre = 'B2' if b2 else 'BW'
    os.makedirs(OUT + '/tex', exist_ok=True)
    arcs = {}

    def arc(n):
        if n not in arcs:
            arcs[n] = [bytes(f) for f in ndspy.narc.NARC(rom.getFileByName('a/%d/%d/%d' % (n // 100, n // 10 % 10, n % 10))).files]
        return arcs[n]
    header = ['// Generated by tools/pokemon_world/bw/gimmicks.py: %s\'s zone gimmick models' % ('Black 2' if b2 else 'Black') + ' (their GFL_G3D_UTIL',
              '// setups in the zone gimmicks\' overlays) - per set its objects, per object the frame count of each',
              '// of its animations (0: none), read from the animation files.', '',
              '#define %s_GIM_MAX_ANIMS %d' % (pre, MAX_ANIMS)]
    counts, frames = [], []
    for i, (cname, ovnum, addr, what) in enumerate(sets):
        res, objs = MANUAL[cname] if ovnum is None else read_setup(rom, ovnum, addr)
        if cname == 'STADIUM':
            stadium_effects(res, objs)
        set_name = cname.lower()
        kinds, models, obj_model = {}, [], []
        for mr, tr, an in objs:
            key = (res[mr], tuple(res[a] for a in an))
            if key not in kinds:
                bmd = arc(res[mr][0])[res[mr][1]]
                anims = [arc(res[a][0])[res[a][1]] for a in an]
                kinds[key] = len(models)
                models.append(export_model('%s_m%d' % (set_name, len(models)), bmd, anims))
            obj_model.append(kinds[key])
        with open('%s/%s.json' % (OUT, set_name), 'w') as f:
            json.dump({'objs': obj_model, 'models': models}, f, separators=(',', ':'))
        header.append('#define %s_GIM_%s %d   // %s' % (pre, cname, i + 1, what))
        counts.append(len(objs))
        frames.append([[a['frames'] for a in models[m]['anims']] for m in obj_model])
        assert all(len(models[m]['anims']) <= MAX_ANIMS for m in obj_model), cname
        print('gimmicks: %s: %d objects, %d models' % (set_name, len(objs), len(models)))
    nmax = max(counts)
    with open('%s/sets.json' % OUT, 'w') as f:       # the page: set id -> its file
        json.dump([''] + [x[0].lower() for x in sets], f)
    header += ['#define %s_GIM_SETS %d' % (pre, len(sets)), '#define %s_GIM_MAX_OBJS %d' % (pre, nmax), '',
               'static const u8 s%sGimObjCount[] = {0%s};' % (pre.title(), ''.join(', %d' % c for c in counts)),
               'static const u16 s{0}GimFrames[][{1}_GIM_MAX_OBJS][{1}_GIM_MAX_ANIMS] ='.format(pre.title(), pre), '{', '    {{0}},']
    for i, fr in enumerate(frames):
        header.append('    [%s_GIM_%s] = {%s},' % (pre, sets[i][0], ', '.join('{%s}' % ', '.join(str(x) for x in o) if o else '{0}' for o in fr)))
    header.append('};')
    if b2:
        header += burgh(rom, game)
        header += skyla(rom)
        header += clay(rom)
        header += drayden(rom)
        header += marlon(rom)
        with open('src/data/b2_gimmicks.h', 'w') as f:
            f.write('\n'.join(header) + '\n')
        return
    paths = nimbasa_paths(rom, arc)
    header += ['', '// Nimbasa Gym\'s ride (overlay 39): per route its rider\'s path, the translation from the cart\'s place at',
               '// each frame of the cart\'s clip (a/1/0/7 files 0x021f4c38 names: GFL ICA binaries, fx32 as 0x0201183c makes them)',
               'static const u16 sBwNimbasaPathFrames[8] = {%s};' % ', '.join(str(len(p)) for p in paths),
               'static const u16 sBwNimbasaPathStart[8] = {%s};' % ', '.join(str(sum(len(q) for q in paths[:k])) for k in range(8)),
               'static const s32 sBwNimbasaPath[][3] =', '{']
    for p in paths:
        for v in p:
            header.append('    {%d, %d, %d},' % tuple(v))
    header.append('};')
    flights = mistralton_paths(arc)
    header += ['', '// Mistralton Gym\'s flights (a/1/2/1 files %d-%d): the way from the cannon, a frame a field tick (fx32)'
               % (MISTRALTON_FLIGHTS[0], MISTRALTON_FLIGHTS[-1]),
               'static const u16 sBwMistraltonPathStart[%d] = {%s};' % (len(flights) + 1, ', '.join(
                   str(sum(len(q) for q in flights[:k])) for k in range(len(flights) + 1))),
               'static const s32 sBwMistraltonPath[][3] =', '{']
    for p in flights:
        for v in p:
            header.append('    {%d, %d, %d},' % tuple(v))
    header.append('};')
    header += ['', '// Black\'s invisible blockers (OBJ code %d actors): zone, actor, tile x, z, width, depth, height (tiles)' % BLOCKER_CODE,
               'static const s16 sBwBlockers[][7] =', '{']
    for b in blockers(arc):
        header.append('    {%d, %d, %d, %d, %d, %d, %d},' % b)
    header.append('};')
    header += ['', '// Driftveil Gym (zone 97): its actors - actor, OBJ code, script, tile x, z, height (tiles)',
               'static const s16 sBwDriftveilActors[][6] =', '{']
    for a in zone_actors(arc, 97):
        header.append('    {%d, %d, %d, %d, %d, %d},' % a)
    header.append('};')
    with open('src/data/bw_gimmicks.h', 'w') as f:
        f.write('\n'.join(header) + '\n')


if __name__ == '__main__':
    import sys
    import ndspy.rom
    import game
    r = ndspy.rom.NintendoDSRom.fromFile(sys.argv[1])
    game.setup(r.idCode)
    OUT = game.out_path(OUT)
    write(r)
