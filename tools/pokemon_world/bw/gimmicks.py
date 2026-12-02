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
              'mat' material colours and 'vis' (not drawn yet)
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
]

TAGS = {b'BCA0': b'JNT0', b'BTA0': b'SRT0', b'BTP0': b'PAT0', b'BMA0': b'MAT0', b'BVA0': b'VIS0'}
KIND = {b'BCA0': 'jnt', b'BTA0': 'srt', b'BTP0': 'pat', b'BMA0': 'mat', b'BVA0': 'vis'}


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


def write(rom):
    """rom: an ndspy NintendoDSRom of Black."""
    import ndspy.narc
    os.makedirs(OUT + '/tex', exist_ok=True)
    arcs = {}

    def arc(n):
        if n not in arcs:
            arcs[n] = [bytes(f) for f in ndspy.narc.NARC(rom.getFileByName('a/%d/%d/%d' % (n // 100, n // 10 % 10, n % 10))).files]
        return arcs[n]
    header = ['// Generated by tools/pokemon_world/bw/gimmicks.py: Black\'s zone gimmick models (their GFL_G3D_UTIL',
              '// setups in the zone gimmicks\' overlays) - per set its objects, per object the frame count of each',
              '// of its animations (0: none), read from the animation files.', '',
              '#define BW_GIM_MAX_ANIMS %d' % MAX_ANIMS]
    counts, frames = [], []
    for i, (cname, ovnum, addr, what) in enumerate(SETS):
        res, objs = read_setup(rom, ovnum, addr)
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
        header.append('#define BW_GIM_%s %d   // %s' % (cname, i + 1, what))
        counts.append(len(objs))
        frames.append([[a['frames'] for a in models[m]['anims']] for m in obj_model])
        print('gimmicks: %s: %d objects, %d models' % (set_name, len(objs), len(models)))
    nmax = max(counts)
    with open('%s/sets.json' % OUT, 'w') as f:       # the page: set id -> its file
        json.dump([''] + [s[0].lower() for s in SETS], f)
    header += ['#define BW_GIM_SETS %d' % len(SETS), '#define BW_GIM_MAX_OBJS %d' % nmax, '',
               'static const u8 sBwGimObjCount[] = {0%s};' % ''.join(', %d' % c for c in counts),
               'static const u16 sBwGimFrames[][BW_GIM_MAX_OBJS][BW_GIM_MAX_ANIMS] =', '{', '    {{0}},']
    for i, fr in enumerate(frames):
        header.append('    [BW_GIM_%s] = {%s},' % (SETS[i][0], ', '.join('{%s}' % ', '.join(str(x) for x in o) if o else '{0}' for o in fr)))
    header.append('};')
    with open('src/data/bw_gimmicks.h', 'w') as f:
        f.write('\n'.join(header) + '\n')


if __name__ == '__main__':
    import sys
    import ndspy.rom
    write(ndspy.rom.NintendoDSRom.fromFile(sys.argv[1]))
