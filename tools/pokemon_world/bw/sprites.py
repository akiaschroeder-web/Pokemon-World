"""Pokémon World: Pokémon Black's overworld characters -> object event sprites.

BW's moving models (registry a/0/4/8 file 0: u32 count, 0x1C-byte entries; resources a/0/4/9) are,
for people, an NSBTX with one 32x32 16-colour texture per animation frame and one palette
(CTRMapV VNPCRegistry / VMoveModel). The textures are named <set>.<n>; the sets seen:
  t4x4nflip (12 frames), t4x4x14, t4x4x20 ...: up, down, left, right x (idle, step, step), then extras
  t4x4flip (7 frames): up (idle, step), down (idle, step), left (idle, step, step); the other foot's
                       step is the same frame mirrored, and right is left mirrored
Other objects (one frame, Pokémon, ...) become one still frame for now.

They become Emerald-layout sheets (9 frames: face S, N, W, then S, S, N, N, W, W steps; east is west
flipped) in graphics/object_events/pics/unova/, and generated headers like Heart & Soul's
(src/data/object_events/*_unova.h, the UNOVA block of include/constants/event_objects.h).
"""

import os
import re
import struct

import nitro
import model_sprites

PIC_DIR = 'graphics/object_events/pics/unova'
PAL_TAG_START = 0x2200     # OBJ_EVENT_PAL_TAG_UNOVA_*: after Heart & Soul's 0x1Fxx tags and Galar's 0x21xx


_B2_IDS = []


def _flip7(layout):
    """Black's 7-frame walkers ("...flip"); Black 2 calls the same layout t4x4x7."""
    return (layout.endswith('flip') and not layout.endswith('nflip')) or layout == 't4x4x7'


def registry_index(obj, rom=None):
    import game
    if game.is_b2():   # Black 2's registry: entries sorted by their object code (+0)
        if not _B2_IDS:
            reg = rom.narc('a/0/4/8')[0]
            _B2_IDS.extend(struct.unpack_from('<H', reg, 4 + 0x1C * i)[0] for i in range(struct.unpack_from('<I', reg, 0)[0]))
        import bisect
        i = bisect.bisect_left(_B2_IDS, obj)
        return i if i < len(_B2_IDS) and _B2_IDS[i] == obj else 0xFFFF
    if obj < 223:
        return obj
    if 4096 <= obj < 4662:
        return obj - 3873
    if 8192 <= obj < 8202:
        return obj - 7403
    return 10


# Black 0x0216e3d8: an object code 0xA2..0xB1 takes its look from work 0x4020 + (code - 0xA2) when
# the actor is made (Royal Unova's cabins: 0x1A9 kind 4 fills them). Ours: Emerald's OBJ_EVENT_GFX_VAR_n,
# which src/event_data.c reads from that work in Unova.
VAR_LOOKS = range(0xA2, 0xB2)
BLANK = 'OBJ_EVENT_GFX_UNOVA_NONE'


def is_blank(rom, obj):
    """A registry entry with no look (byte +2, its kind, 0; the rest zero): Black draws nothing."""
    reg = rom.narc('a/0/4/8')[0]
    i = registry_index(obj, rom)
    if i >= struct.unpack_from('<I', reg, 0)[0]:
        return False
    return reg[4 + 0x1C * i + 2] == 0


def model_res(rom, obj):
    """The registry entry's resource when it is a 3D model (a/0/4/9 files 0-5), else None."""
    reg = rom.narc('a/0/4/8')[0]
    i = registry_index(obj, rom)
    if i >= struct.unpack_from('<I', reg, 0)[0] or reg[4 + 0x1C * i + 2] == 0:
        return None
    res = struct.unpack_from('<H', reg, 4 + 0x1C * i + 0x10)[0]
    return res if res < 6 else None


def frames_of(rom, obj):
    """(frames [RGBA bytes 32x32], palette [16 RGB555], size, layout) for objCode, or None."""
    reg = rom.narc('a/0/4/8')[0]
    i = registry_index(obj, rom)
    if i >= struct.unpack_from('<I', reg, 0)[0]:
        return None
    e = reg[4 + 0x1C * i:4 + 0x1C * (i + 1)]
    res = struct.unpack_from('<H', e, 0x10)[0]
    if res < 6 or res >= len(rom.narc('a/0/4/9')):
        return None                  # a full 3D model, not a sprite
    f = rom.narc('a/0/4/9')[res]
    if f[:4] != b'BTX0':
        return None
    tx, pl, buf = nitro.load_btx(f)
    if not tx or not pl:
        return None
    pal_off = list(pl.values())[0]
    pal = [struct.unpack_from('<H', buf, pal_off + 2 * k)[0] for k in range(16)]

    # the animations number the textures as they're stored; their names' numbers can be in another order
    # (N's, 103: .1, .10, .11 ... .2)
    names = sorted(tx, key=lambda n: tx[n].data_off)
    texs = [tx[n] for n in names]
    if any(t.format != 3 for t in texs):
        return None                  # only 16-colour sprites for now
    w, h = texs[0].width, texs[0].height
    frames = []
    for t in texs:
        if (t.width, t.height) != (w, h):
            return None
        d = t.data_off
        idx = bytearray(w * h)
        for k in range(w * h):
            b = buf[d + k // 2]
            idx[k] = (b >> 4) if k & 1 else (b & 15)
        frames.append(bytes(idx))
    layout = names[0].rsplit('.', 1)[0]
    return frames, pal, (w, h), layout


def mirror(frame, w, h):
    return b''.join(frame[y * w:(y + 1) * w][::-1] for y in range(h))


def emerald_frames(frames, w, h, layout):
    """The 9 Emerald frames (or 1 for a still object)."""
    n = len(frames)
    if _flip7(layout) and n >= 7:
        f = frames
        return [f[2], f[0], f[4], f[3], mirror(f[3], w, h), f[1], mirror(f[1], w, h), f[5], f[6]]
    if n >= 12:
        f = frames
        return [f[3], f[0], f[6], f[4], f[5], f[1], f[2], f[7], f[8]]
    return [frames[0]]


# --- special animations (movement codes 0x64, 0xB1-0xB3, 0xB5, 0xB6, 0xB8, 0xB9, 0xBB, 0xAE: actor +42 =
# 10 / 11 / 12; bw/movement.py). The registry's draw proc (entry byte 3, 0x021d770c) plays animation
# 30 + code of the object's set for procs 9 and 19 (0x0219f355 / 0x0219f3f1), 1 + code - 10 for proc 18
# (0x0219fd95). Set = entry byte 9 -> 0x021d7f68[set] = {u32 table, u32 count} (0x0219d3e4); an
# animation is (u16 code, u16 arg): frame code & 0x3FFF (bit 14 h-flip, 15 v-flip) for max(arg, 1)
# ticks (0x02050550), 0x3FFC end, 0x3FFF jump to command arg (0x02050984). Black reads the table
# without checking count (0x0205082c), so an animation past the end is the next word's.
POSE_BASE = {9: 40, 19: 40, 18: 1}
POSE_ANIM = 20               # our anim table: ANIM_STD_* 0-19, then the three poses (src/bw_script.c)
ANIM_SET_TABLE = 0x021d7f68  # overlay 21
_ov21 = {}


def _mem(rom, addr, n):
    if not _ov21:
        ov = rom.rom.loadArm9Overlays()[21]
        _ov21['a'], _ov21['d'] = ov.ramAddress, bytes(ov.data)
    o = addr - _ov21['a']
    return _ov21['d'][o:o + n] if 0 <= o and o + n <= len(_ov21['d']) else None


def special_anims(rom, obj):
    """The three animations codes 10 / 11 / 12 play for obj: [[(code, arg)...] x3], or None."""
    import game
    if game.is_b2():   # Black 2's animation sets (its overlay's table): not read yet
        return None
    reg = rom.narc('a/0/4/8')[0]
    i = registry_index(obj, rom)
    if i >= struct.unpack_from('<I', reg, 0)[0]:
        return None
    e = reg[4 + 0x1C * i:4 + 0x1C * (i + 1)]
    base = POSE_BASE.get(e[3])
    t = _mem(rom, ANIM_SET_TABLE + 8 * e[9], 4)
    if base is None or not t:
        return None
    tab = struct.unpack_from('<I', t)[0]
    out = []
    for k in range(3):
        p = _mem(rom, tab + 4 * (base + k), 4)
        cmds, a = [], struct.unpack_from('<I', p)[0] if p else 0
        for _ in range(64):
            b = _mem(rom, a, 4)
            if not b:
                break
            c, arg = struct.unpack_from('<HH', b)
            cmds.append((c, arg))
            if (c & 0x3FFF) >= 0x3FFC:
                break
            a += 4
        out.append(cmds)
    return out, e[3]


def frame_map(layout, n, own=False):
    """Black texture frame -> (our sheet frame, h-flip), and the first Black frame that is an extra."""
    if _flip7(layout) and n >= 7:
        return {2: (0, 0), 0: (1, 0), 4: (2, 0), 3: (3, 0), 1: (5, 0), 5: (7, 0), 6: (8, 0)}, 7, 9
    if n >= 12 and own:      # proc 18 draws its own frames, not a walking set: 9-11 are its frames too
        return {3: (0, 0), 0: (1, 0), 6: (2, 0), 4: (3, 0), 5: (4, 0), 1: (5, 0), 2: (6, 0), 7: (7, 0), 8: (8, 0)}, 9, 9
    if n >= 12:
        return {3: (0, 0), 0: (1, 0), 6: (2, 0), 4: (3, 0), 5: (4, 0), 1: (5, 0), 2: (6, 0), 7: (7, 0), 8: (8, 0),
                9: (2, 1), 10: (7, 1), 11: (8, 1)}, 12, 9
    return {0: (0, 0)}, 1, 1


def pose_anims_c(camel, anims, layout, n, sheet_base, inanimate, own=False):
    """C: the three pose animations and the object's anim table."""
    fmap, first_extra, _ = frame_map(layout, n, own)
    out = []
    for k, cmds in enumerate(anims):
        rows = []
        for c, arg in cmds:
            f = c & 0x3FFF
            if f == 0x3FFC:
                rows.append('    ANIMCMD_END,\n')
            elif f == 0x3FFF:
                rows.append('    ANIMCMD_JUMP(%d),\n' % arg)
            elif f >= 0x3FFC:               # goto / loop: not in these animations
                rows.append('    ANIMCMD_END,\n')
            else:
                idx, hf = fmap.get(f, (sheet_base + f - first_extra, 0) if first_extra <= f < n else (0, 0))
                hf ^= 1 if c & 0x4000 else 0
                rows.append('    ANIMCMD_FRAME(%d, %d%s%s),\n' % (idx, min(63, max(arg, 1) * 2),
                            ', .hFlip = TRUE' if hf else '', ', .vFlip = TRUE' if c & 0x8000 else ''))
        if not rows or not rows[-1].strip().startswith(('ANIMCMD_END', 'ANIMCMD_JUMP')):
            rows.append('    ANIMCMD_END,\n')
        out.append('static const union AnimCmd sAnim_%s_Bw%d[] =\n{\n%s};\n' % (camel, 10 + k, ''.join(rows)))
    std = ['sAnim_StayStill'] * 20 if inanimate else [
        'sAnim_FaceSouth', 'sAnim_FaceNorth', 'sAnim_FaceWest', 'sAnim_FaceEast', 'sAnim_GoSouth', 'sAnim_GoNorth',
        'sAnim_GoWest', 'sAnim_GoEast', 'sAnim_GoFastSouth', 'sAnim_GoFastNorth', 'sAnim_GoFastWest', 'sAnim_GoFastEast',
        'sAnim_GoFasterSouth', 'sAnim_GoFasterNorth', 'sAnim_GoFasterWest', 'sAnim_GoFasterEast', 'sAnim_GoFastestSouth',
        'sAnim_GoFastestNorth', 'sAnim_GoFastestWest', 'sAnim_GoFastestEast']
    out.append('static const union AnimCmd *const sAnimTable_%s[] = {\n%s};\n\n' % (camel, ''.join(
        ['    %s,\n' % a for a in std] + ['    [%d] = sAnim_%s_Bw%d,\n' % (POSE_ANIM + k, camel, 10 + k) for k in range(3)])))
    return ''.join(out)


def png_indexed(path, w, h, frames, pal):
    import zlib

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xFFFFFFFF)
    W = w * len(frames)
    rows = []
    for y in range(h):
        row = b''.join(f[y * w:(y + 1) * w] for f in frames)
        rows.append(b'\0' + bytes((row[i] << 4) | row[i + 1] for i in range(0, W, 2)))
    plte = b''.join(bytes(((c & 31) * 255 // 31, ((c >> 5) & 31) * 255 // 31, ((c >> 10) & 31) * 255 // 31)) for c in pal)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, h, 4, 3, 0, 0, 0))
                + chunk(b'PLTE', plte) + chunk(b'IDAT', zlib.compress(b''.join(rows), 9)) + chunk(b'IEND', b''))


def _include_next_to(d, fn):
    """Black 2's new header: included right after Black's in the file that includes Black's."""
    b1 = fn.replace('_unova2', '_unova')
    for host in os.listdir(d) + ['../../event_object_movement.c']:
        path = os.path.normpath(os.path.join(d, host))
        if not os.path.isfile(path) or 'unova' in os.path.basename(path):
            continue
        t = open(path, encoding='utf-8').read()
        m = re.search(r'^#include "(?:data/object_events/)?%s"[^\n]*\n' % re.escape(b1), t, re.M)
        if m and fn not in t:
            line = m.group(0)
            new = line.replace(b1, fn).replace('Pokémon Black\'s Unova', 'Pokémon Black 2\'s later Unova')
            open(path, 'w', encoding='utf-8').write(t.replace(line, line + new, 1))


def write(rom, objs):
    """Converts the given objCodes; returns {objCode: OBJ_EVENT_GFX_ constant}. Black 2's are a set
    of their own (OBJ_EVENT_GFX_UNOVA2_*, graphics/object_events/pics/unova2, *_unova2.h, palette
    tags from 0x2400), next to Black's."""
    import game
    b2 = game.is_b2()
    U = 'UNOVA2' if b2 else 'UNOVA'              # constants
    C = 'Unova2' if b2 else 'Unova'              # symbols
    sfx = '_unova2' if b2 else '_unova'          # header files
    PIC_DIR = 'graphics/object_events/pics/unova2' if b2 else globals()['PIC_DIR']
    PAL_TAG_START = 0x2400 if b2 else globals()['PAL_TAG_START']
    BLANK = 'OBJ_EVENT_GFX_UNOVA2_NONE' if b2 else globals()['BLANK']
    os.makedirs(PIC_DIR, exist_ok=True)
    done = {}
    gfx, pics, infos, pals, ptrs, externs, consts, tags, poses = [], [], [], [], [], [], [], [], []
    looks = []
    for obj in sorted(objs):
        r = frames_of(rom, obj)
        model = False
        if not r and model_res(rom, obj) is not None:
            # a 3D model: one still frame drawn from it (bw/model_sprites.py); it has its own shadow
            m = model_sprites.model_sprite(rom, obj, model_res(rom, obj))
            if m:
                looks.append((obj, '', m + ('model',), True))
                # a Strength boulder pushed into a hole: its own look (src/field_player_avatar.c)
                m = model_sprites.model_sprite(rom, obj, model_res(rom, obj), sunk=True)
                if m:
                    looks.append((obj, '_SUNK', m + ('model',), True))
            continue
        if r:
            looks.append((obj, '', r, False))
    for obj, suffix, r, model in looks:
        frames, pal, (w, h), layout = r
        em = list(frames) if model else emerald_frames(frames, w, h, layout)
        name = 'obj%d%s' % (obj, suffix.lower())
        camel = '%sObj%d%s' % (C, obj, suffix.title().replace('_', ''))
        const = 'OBJ_EVENT_GFX_%s_OBJ%d%s' % (U, obj, suffix)
        tag = 'OBJ_EVENT_PAL_TAG_%s_OBJ%d%s' % (U, obj, suffix)
        inanimate = len(em) == 1
        anims, proc = (None, None) if model else (special_anims(rom, obj) or (None, None))
        anim_table = 'sAnimTable_Inanimate' if inanimate else 'sAnimTable_Standard'
        if anims:     # the poses: Black's frames past the walking ones go after ours (same indexes kept)
            first_extra = frame_map(layout, len(frames), proc == 18)[1]
            infos.append(pose_anims_c(camel, anims, layout, len(frames), len(em), inanimate, proc == 18))
            em = em + frames[first_extra:]
            anim_table = 'sAnimTable_%s' % camel
            poses.append(obj)
        png_indexed('%s/%s.png' % (PIC_DIR, name), w, h, em, pal)
        tw, th = w // 8, h // 8
        gfx.append('const u32 gObjectEventPic_%s[] = INCGFX_U32("%s/%s.png", ".4bpp", "-mwidth %d -mheight %d");\n'
                   % (camel, PIC_DIR, name, tw, th))
        gfx.append('const u16 gObjectEventPal_%s[] = INCGFX_U16("%s/%s.png", ".gbapal");\n' % (camel, PIC_DIR, name))
        pics.append('static const struct SpriteFrameImage sPicTable_%s[] = {\n%s};\n\n' % (
            camel, ''.join('    overworld_frame(gObjectEventPic_%s, %d, %d, %d),\n' % (camel, tw, th, k) for k in range(len(em)))))
        size = '%dx%d' % (w, h)
        infos.append('''const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_%s = {
    .tileTag = TAG_NONE,
    .paletteTag = %s,
    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,
    .size = %d,
    .width = %d,
    .height = %d,
    .paletteSlot = PALSLOT_NPC_1,
    .shadowSize = %s,
    .inanimate = %s,
    .compressed = FALSE,
    .tracks = %s,
    .oam = &gObjectEventBaseOam_%s,
    .subspriteTables = sOamTables_%s,
    .anims = %s,
    .images = sPicTable_%s,
    .affineAnims = gDummySpriteAffineAnimTable,
};

''' % (camel, tag, w * h // 2, w, h, 'SHADOW_SIZE_NONE' if model else 'SHADOW_SIZE_M',
            'TRUE' if inanimate else 'FALSE', 'TRACKS_NONE' if model else 'TRACKS_FOOT', size, size,
            anim_table, camel))
        pals.append('    {gObjectEventPal_%s, %s},\n' % (camel, tag))
        ptrs.append('    [%s] = &gObjectEventGraphicsInfo_%s,\n' % (const, camel))
        externs.append('extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_%s;\n' % camel)
        consts.append('    %s,\n' % const)
        tags.append('#define %-40s 0x%04X\n' % (tag, PAL_TAG_START + len(tags)))
        if not suffix:
            done[obj] = const

    # objects Black draws nothing for (blank registry entries: the cutscene anchors with codes 0 and 185):
    # one blank 16x16 look, no shadow, no tracks
    if any(is_blank(rom, o) and o not in VAR_LOOKS for o in objs):
        camel, tag = C + 'None', 'OBJ_EVENT_PAL_TAG_%s_NONE' % U
        png_indexed('%s/none.png' % PIC_DIR, 16, 16, [bytes(256)], [0] * 16)
        gfx.append('const u32 gObjectEventPic_%s[] = INCGFX_U32("%s/none.png", ".4bpp", "-mwidth 2 -mheight 2");\n' % (camel, PIC_DIR))
        gfx.append('const u16 gObjectEventPal_%s[] = INCGFX_U16("%s/none.png", ".gbapal");\n' % (camel, PIC_DIR))
        pics.append('static const struct SpriteFrameImage sPicTable_%s[] = {\n    overworld_frame(gObjectEventPic_%s, 2, 2, 0),\n};\n\n' % (camel, camel))
        infos.append('''const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_%s = {
    .tileTag = TAG_NONE,
    .paletteTag = %s,
    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,
    .size = 128,
    .width = 16,
    .height = 16,
    .paletteSlot = PALSLOT_NPC_1,
    .shadowSize = SHADOW_SIZE_NONE,
    .inanimate = TRUE,
    .compressed = FALSE,
    .tracks = TRACKS_NONE,
    .oam = &gObjectEventBaseOam_16x16,
    .subspriteTables = sOamTables_16x16,
    .anims = sAnimTable_Inanimate,
    .images = sPicTable_%s,
    .affineAnims = gDummySpriteAffineAnimTable,
};

''' % (camel, tag, camel))
        pals.append('    {gObjectEventPal_%s, %s},\n' % (camel, tag))
        ptrs.append('    [%s] = &gObjectEventGraphicsInfo_%s,\n' % (BLANK, camel))
        externs.append('extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_%s;\n' % camel)
        consts.append('    %s,\n' % BLANK)
        tags.append('#define %-40s 0x%04X\n' % (tag, PAL_TAG_START + len(tags)))
        for o in objs:
            if is_blank(rom, o) and o not in VAR_LOOKS:
                done[o] = BLANK
    for o in objs:
        if o in VAR_LOOKS:
            done[o] = 'OBJ_EVENT_GFX_VAR_%X' % (o - 0xA2)

    head = '// Generated by tools/pokemon_world/import_bw.py (bw/sprites.py) - edit that script, not this file.\n' \
           '// Pokémon Black\'s overworld characters (graphics/object_events/pics/unova).\n'
    d = 'src/data/object_events/'
    for fn, body, note in (('object_event_graphics%s.h', gfx, 'object_event_graphics.h'),
                           ('object_event_pic_tables%s.h', pics, 'object_event_pic_tables.h'),
                           ('object_event_graphics_info%s.h', infos, 'object_event_graphics_info.h'),
                           ('object_event_palettes%s.h', pals, 'sObjectEventSpritePalettes'),
                           ('object_event_graphics_info_pointers%s.h', ptrs, 'gObjectEventGraphicsInfoPointers'),
                           ('object_event_graphics_info_pointers%s_extern.h', externs, 'event_objects.h users')):
        fn = fn % sfx
        if b2 and not os.path.exists(d + fn):
            _include_next_to(d, fn)
        with open(d + fn, 'w') as f:
            f.write(head + '// Included from %s.\n' % note + ''.join(body))
    # constants: the UNOVA block after Heart & Soul's
    p = 'include/constants/event_objects.h'
    s = open(p).read()
    if b2:   # Black 2's block right after Black's
        s = re.sub(r'    // BEGIN UNOVA2_OBJ_EVENT_GFX.*?    // END UNOVA2_OBJ_EVENT_GFX\n', '', s, flags=re.S)
        s = s.replace('    // END UNOVA_OBJ_EVENT_GFX\n', '    // END UNOVA_OBJ_EVENT_GFX\n'
                      '    // BEGIN UNOVA2_OBJ_EVENT_GFX: Pokémon World, Pokémon Black 2\'s overworld characters (tools/pokemon_world/bw/sprites.py)\n'
                      + ''.join(consts) + '    // END UNOVA2_OBJ_EVENT_GFX\n', 1)
        s = re.sub(r'// BEGIN UNOVA2_PAL_TAGS\n.*?// END UNOVA2_PAL_TAGS\n', '', s, flags=re.S)
        s = s.replace('// END UNOVA_PAL_TAGS\n', '// END UNOVA_PAL_TAGS\n// BEGIN UNOVA2_PAL_TAGS\n' + ''.join(tags)
                      + '// END UNOVA2_PAL_TAGS\n', 1)
    else:
        s = re.sub(r'    // BEGIN UNOVA_OBJ_EVENT_GFX.*?    // END UNOVA_OBJ_EVENT_GFX\n', '', s, flags=re.S)
        s = s.replace('    // END HNS_OBJ_EVENT_GFX\n', '    // END HNS_OBJ_EVENT_GFX\n'
                      '    // BEGIN UNOVA_OBJ_EVENT_GFX: Pokémon World, Pokémon Black\'s overworld characters (tools/pokemon_world/bw/sprites.py)\n'
                      + ''.join(consts) + '    // END UNOVA_OBJ_EVENT_GFX\n', 1)
        s = re.sub(r'// BEGIN UNOVA_PAL_TAGS\n.*?// END UNOVA_PAL_TAGS\n', '', s, flags=re.S)
        s = s.replace('#define OBJ_EVENT_PAL_TAG_HNS_BUGSY', '// BEGIN UNOVA_PAL_TAGS\n' + ''.join(tags)
                      + '// END UNOVA_PAL_TAGS\n#define OBJ_EVENT_PAL_TAG_HNS_BUGSY', 1)
    open(p, 'w').write(s)
    with game.open_out('src/data/bw_obj_poses.h', 'w') as f:    # src/bw_script.c: whose anim table has the poses
        f.write(head + '// Black objects whose sheets carry the special animations 10/11/12 (anims %d-%d).\n'
                'static const u16 sBwPoseObjs[] = {%s};\n' % (POSE_ANIM, POSE_ANIM + 2, ', '.join(str(o) for o in poses)))
    return done
