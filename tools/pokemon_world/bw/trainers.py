"""Pokémon World: Pokémon Black's trainers -> ours.

  trainer data a/0/9/2 (20 bytes each: party flags, class, battle type, count, items, AI, money)
  parties     a/0/9/3 (8-byte records: IV level, gender/ability, level, species, form; + item, + moves)
  names       a/0/0/2 file 190 (9-bit packed strings), classes file 191, dialogue file 189 with its
              index a/0/9/0 (u16 trainer, u16 message type) - 0 before the battle, 1 when beaten in
              battle, 2 afterwards; 3-8 the same for each side of a double battle
  pictures    a/0/7/2: 8 files per picture - LZ11 NCGR (80x80, drawn by the RECN cell at +2),
              NCLR palette at +7. Class -> picture is a 105-byte table in the ARM9 binary.

Writes:
  src/data/trainers_unova.party                 TRAINER_BW_* (trainerproc builds trainers_unova.h)
  include/constants/opponents_unova.h           their ids, from UNOVA_TRAINERS_START
  graphics/trainers/front_pics/unova/*.png      BW's battle pictures, 80x80 scaled to our 64x64
  src/data/graphics/trainers_unova_gfx.h/_table.h, src/data/trainer_classes_unova.h, and the
  UNOVA_TRAINER_PICS / UNOVA_TRAINER_CLASSES blocks of include/constants/trainers.h
  src/data/bw_trainer_text.h                    each trainer's in-battle defeat line (for BW's scripts)
Trainer NPCs (scripts 3000+) get our trainerbattle scripts in import_bw.py, using texts().
"""

import os
import re
import struct
import sys

import ndspy.codeCompression

import game
import scripts

PIC_DIR = 'graphics/trainers/front_pics/unova'
CLASS_PIC_MAGIC = bytes(range(47)) + bytes([40, 47])     # the start of BW's class -> picture table
# Black 2's class table: 236 rows of 4 bytes (picture, gender 1 = female, ?, 4) in ARM9 (0x02092394),
# read by the class -> picture getter at 0x02030790
B2_CLASS_MAGIC = bytes.fromhex('00005a0401015a0402005a04')
# a/0/0/2 files: trainer names, class names, trainer dialogue
TEXT_FILES = {'b1': (190, 191, 189), 'b2': (382, 383, 381)}
# the word lists WordSet* reads (bw_cmds_a.inc): Black's file -> Black 2's with the same list
B2_WORD_FILES = {0: 0, 43: 49, 160: 263, 191: 383, 231: 438}
B2_FEMALE_CLASSES = set()
# Black 2's PWT people's classes (bw/b2_pwt.py): their battle pictures are converted with the trainers'
# (the Kanto, Johto, Hoenn and Sinnoh Leaders, Blue, Lance, Steven, Wallace and Red have no trainer data)
B2_PWT_CLASSES = sorted(set(range(112, 120)) | {10, 11, 12, 19, 38, 49, 50, 54, 89, 100, 186, 234}
                        | set(range(120, 146)) | set(range(167, 179)))


def tag():
    """What this game's trainer output is called: (constant prefix, region, file suffix)."""
    return ('B2', 'UNOVA2', 'unova2') if game.is_b2() else ('BW', 'UNOVA', 'unova')

# BW class names -> ours where we have the same class
OUR_CLASSES = {
    'PKMN TRAINER': 'TRAINER_CLASS_PKMN_TRAINER_1', 'YOUNGSTER': 'TRAINER_CLASS_YOUNGSTER',
    'LASS': 'TRAINER_CLASS_LASS', 'SCHOOL KID': 'TRAINER_CLASS_SCHOOL_KID', 'TWINS': 'TRAINER_CLASS_TWINS',
    'PKMN BREEDER': 'TRAINER_CLASS_PKMN_BREEDER', 'LEADER': 'TRAINER_CLASS_LEADER',
    'PKMN RANGER': 'TRAINER_CLASS_PKMN_RANGER', 'FISHERMAN': 'TRAINER_CLASS_FISHERMAN',
    'ARTIST': 'TRAINER_CLASS_ARTIST', 'PSYCHIC': 'TRAINER_CLASS_PSYCHIC', 'RICH BOY': 'TRAINER_CLASS_RICH_BOY',
    'LADY': 'TRAINER_CLASS_LADY', 'SCIENTIST': 'TRAINER_CLASS_SCIENTIST', 'ACE TRAINER': 'TRAINER_CLASS_ACE_TRAINER',
    'BLACK BELT': 'TRAINER_CLASS_BLACK_BELT', 'POKEFAN': 'TRAINER_CLASS_POKEFAN', 'BATTLE GIRL': 'TRAINER_CLASS_BATTLE_GIRL',
    'PARASOL LADY': 'TRAINER_CLASS_PARASOL_LADY', 'VETERAN': 'TRAINER_CLASS_VETERAN', 'HIKER': 'TRAINER_CLASS_HIKER',
    'SOCIALITE': 'TRAINER_CLASS_SOCIALITE', 'GENTLEMAN': 'TRAINER_CLASS_GENTLEMAN', 'ELITE FOUR': 'TRAINER_CLASS_ELITE_FOUR',
    'POLICEMAN': 'TRAINER_CLASS_POLICEMAN', 'MAID': 'TRAINER_CLASS_MAID', 'CHAMPION': 'TRAINER_CLASS_CHAMPION',
    'CYCLIST': 'TRAINER_CLASS_CYCLIST', 'SWIMMER M': 'TRAINER_CLASS_SWIMMER_M', 'SWIMMER F': 'TRAINER_CLASS_SWIMMER_F',
}
# pictures of women and girls (for the encounter music and our trainer gender)
FEMALE_PICS = {1, 3, 5, 6, 9, 13, 15, 16, 18, 19, 21, 23, 25, 28, 34, 36, 38, 42, 46, 47, 48, 53, 54, 59, 61, 63,
               64, 68, 70, 74, 76, 77, 80, 84, 86, 90, 91, 94}


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]


def unpack9(codes):
    """BW's 9-bit packed strings (first unit 0xF100) -> plain code units."""
    if not codes or codes[0] != 0xF100:
        return codes
    out, cont, bit = [], 0, 0
    for x in codes[1:]:
        cont |= x << bit
        bit += 16
        while bit >= 9:
            bit -= 9
            ch = cont & 0x1FF
            cont >>= 9
            if ch == 0x1FF:
                return out + [0xFFFF]
            out.append(ch)
    return out + [0xFFFF]


def lz11(d):
    size = d[1] | d[2] << 8 | d[3] << 16
    p, out = 4, bytearray()
    while len(out) < size:
        flags = d[p]
        p += 1
        for b in range(8):
            if len(out) >= size:
                break
            if not flags & (0x80 >> b):
                out.append(d[p])
                p += 1
                continue
            ind = d[p] >> 4
            if ind == 0:
                n = (((d[p] & 15) << 4) | (d[p + 1] >> 4)) + 0x11
                disp = ((d[p + 1] & 15) << 8 | d[p + 2]) + 1
                p += 3
            elif ind == 1:
                n = (((d[p] & 15) << 12) | (d[p + 1] << 4) | (d[p + 2] >> 4)) + 0x111
                disp = ((d[p + 2] & 15) << 8 | d[p + 3]) + 1
                p += 4
            else:
                n = ind + 1
                disp = ((d[p] & 15) << 8 | d[p + 1]) + 1
                p += 2
            for _ in range(n):
                out.append(out[-disp])
    return bytes(out)


SHAPES = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8),
          (1, 2): (32, 16), (1, 3): (64, 32), (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}


def picture(files, k):
    """BW battle picture k: (80x80 palette indices, 16 RGB555 colours)."""
    g = lz11(files[8 * k])
    pd = g[16 + 0x20:]
    c = files[8 * k + 2]
    cb = 16 + 8
    ncell, btype = struct.unpack_from('<HH', c, cb)
    cell = cb + u32(c, cb + 4)
    noam, _, ooff = struct.unpack_from('<HHI', c, cell)
    two_d = u32(c, cb + 8) == 4          # 2D mapping: a part's tiles are a block of the sheet (Cheren, Bianca, N)
    seq = 0
    oams = cell + ncell * (16 if btype else 8) + ooff
    idx = bytearray(6400)
    for j in range(noam):
        a0, a1, a2 = struct.unpack_from('<3H', c, oams + 6 * j)
        y = a0 & 0xFF
        y = y - 256 if y >= 128 else y
        x = a1 & 0x1FF
        x = x - 512 if x >= 256 else x
        w, h = SHAPES[(a0 >> 14, a1 >> 14)]
        # 1D: the part's first tile, in 2-tile units. 2D cells: the file holds the parts' tiles one
        # after another, in the cell's order (the 2D tile numbers are VRAM positions)
        t0 = seq if two_d else (a2 & 0x3FF) * 2
        seq += (w // 8) * (h // 8)
        for ty in range(h // 8):
            for tx in range(w // 8):
                t = t0 + ty * (w // 8) + tx
                for yy in range(8):
                    for xx in range(8):
                        q = t * 32 + yy * 4 + xx // 2
                        if q >= len(pd):
                            continue
                        b = pd[q]
                        px, py = x + 40 + tx * 8 + xx, y + 40 + ty * 8 + yy
                        if 0 <= px < 80 and 0 <= py < 80:
                            idx[py * 80 + px] = (b >> 4) if xx & 1 else (b & 15)
    pl = files[8 * k + 7]
    pal = [u16(pl, 16 + 0x18 + 2 * i) for i in range(16)]
    return bytes(idx), pal


def picture_sheet(files, k):
    """Black 2's newer pictures (the PWT people, Marlon, ...): put together from many cells (RCMN multi-cells
    over RNAN sequences), so cell 0 alone is a fragment. File 8k + 1 is the parts' 256x128 sheet (a bitmap, not
    tiles: RGCN flag 1) and its right-hand 80x80 block (VRAM columns 22-31, where the cells' static frame
    reads) is the whole standing picture. None when the sheet isn't that layout."""
    s = files[8 * k + 1]
    if s[:4] != b'RGCN':
        s = lz11(s)
    if s[:4] != b'RGCN' or struct.unpack_from('<HH', s, 24) != (16, 32) or u32(s, 36) != 1:
        return None
    pd = s[48:]
    idx = bytearray(6400)
    for y in range(80):
        for x in range(80):
            b = pd[(y * 256 + 176 + x) // 2]
            idx[y * 80 + x] = (b >> 4) if x & 1 else (b & 15)
    pl = files[8 * k + 7]
    return bytes(idx), [u16(pl, 16 + 0x18 + 2 * i) for i in range(16)]


def drop_fragments(idx):
    """BW's cells sometimes hold another animation frame's part off to the side: drop detached
    pieces that touch the picture's edge and are much smaller than the figure."""
    comp = [0] * 6400
    sizes, edge = {}, {}
    n = 0
    for start in range(6400):
        if not idx[start] or comp[start]:
            continue
        n += 1
        stack = [start]
        comp[start] = n
        cnt, touches = 0, False
        while stack:
            p = stack.pop()
            cnt += 1
            x, y = p % 80, p // 80
            if x in (0, 79) or y == 0:
                touches = True
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    q = (y + dy) * 80 + x + dx
                    if 0 <= x + dx < 80 and 0 <= y + dy < 80 and idx[q] and not comp[q]:
                        comp[q] = n
                        stack.append(q)
        sizes[n], edge[n] = cnt, touches
    if not sizes:
        return idx
    big = max(sizes.values())
    main = max(sizes, key=sizes.get)
    # near the figure: within 3 pixels of its biggest piece (held items, sparkles stay)
    near = bytearray(6400)
    for p in range(6400):
        if comp[p] == main:
            x, y = p % 80, p // 80
            for yy in range(max(0, y - 3), min(80, y + 4)):
                for xx in range(max(0, x - 3), min(80, x + 4)):
                    near[yy * 80 + xx] = 1
    close = {c: False for c in sizes}
    for p in range(6400):
        if comp[p] and near[p]:
            close[comp[p]] = True
    out = bytearray(idx)
    for p in range(6400):
        c = comp[p]
        if c and c != main and ((edge[c] and sizes[c] < big * 0.2) or (not close[c] and sizes[c] < big * 0.12)):
            out[p] = 0
    return bytes(out)


def fit_to_64(idx, pal):
    """80x80 -> 64x64: crop to the figure (feet stay at the bottom); shrink only if it's bigger than 64."""
    idx = drop_fragments(idx)
    xs = [p % 80 for p in range(6400) if idx[p]]
    ys = [p // 80 for p in range(6400) if idx[p]]
    if not xs:
        return bytes(4096)
    x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1
    w, h = x1 - x0, y1 - y0
    if w <= 64 and h <= 64:
        out = bytearray(4096)
        ox = (64 - w) // 2
        oy = 64 - h - max(0, min(64 - h, 80 - y1))      # keep its distance from the bottom where it can
        oy = max(0, min(64 - h, oy))
        for y in range(h):
            for x in range(w):
                out[(oy + y) * 64 + ox + x] = idx[(y0 + y) * 80 + x0 + x]
        return bytes(out)
    # bigger than 64: crop to a square around it, then shrink that
    side = max(w, h)
    cx = max(0, min(80 - side, (x0 + x1 - side) // 2))
    cy = max(0, min(80 - side, y1 - side))
    sub = bytearray(side * side)
    for y in range(side):
        for x in range(side):
            sx, sy = cx + x, cy + y
            sub[y * side + x] = idx[sy * 80 + sx] if 0 <= sx < 80 and 0 <= sy < 80 else 0
    return scale_square(bytes(sub), side, pal)


def scale_square(src, side, pal):
    out = bytearray(64 * 64)
    f = side / 64
    for y in range(64):
        for x in range(64):
            votes = {}
            y0, y1, x0, x1 = y * f, (y + 1) * f, x * f, (x + 1) * f
            for sy in range(int(y0), min(side, int(y1 + 0.999))):
                wy = min(y1, sy + 1) - max(y0, sy)
                for sx in range(int(x0), min(side, int(x1 + 0.999))):
                    wx = min(x1, sx + 1) - max(x0, sx)
                    c = src[sy * side + sx]
                    votes[c] = votes.get(c, 0) + wx * wy * (1.35 if c and pal_dark(pal[c]) else 1.0)
            out[y * 64 + x] = max(votes, key=votes.get)
    return bytes(out)


def scale_to_64(idx, pal):
    """80x80 -> 64x64: each target pixel takes the most common colour of the source pixels it covers
    (weighted by overlap), so outlines survive better than plain nearest-neighbour."""
    out = bytearray(64 * 64)
    f = 80 / 64
    for y in range(64):
        for x in range(64):
            votes = {}
            y0, y1, x0, x1 = y * f, (y + 1) * f, x * f, (x + 1) * f
            for sy in range(int(y0), min(80, int(y1 + 0.999))):
                wy = min(y1, sy + 1) - max(y0, sy)
                for sx in range(int(x0), min(80, int(x1 + 0.999))):
                    wx = min(x1, sx + 1) - max(x0, sx)
                    c = idx[sy * 80 + sx]
                    w = wx * wy * (1.35 if c and pal_dark(pal[c]) else 1.0)   # keep the dark outline
                    votes[c] = votes.get(c, 0) + w
            out[y * 64 + x] = max(votes, key=votes.get)
    return bytes(out)


def pal_dark(c):
    return ((c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31)) < 24


def class_pictures(rom):
    arm9 = bytes(rom.rom.arm9)
    try:
        arm9 = ndspy.codeCompression.decompress(arm9)
    except Exception:
        pass
    if game.is_b2():
        i = arm9.find(B2_CLASS_MAGIC)
        if i < 0:
            raise SystemExit('Black 2 trainer class -> picture table not found')
        rows = [arm9[i + 4 * k:i + 4 * k + 4] for k in range(236)]
        B2_FEMALE_CLASSES.clear()
        B2_FEMALE_CLASSES.update(k for k, r in enumerate(rows) if r[1] == 1)
        return [r[0] for r in rows]
    i = arm9.find(CLASS_PIC_MAGIC)
    if i < 0:
        raise SystemExit('BW trainer class -> picture table not found')
    return list(arm9[i:i + 105])


def plain(codes):
    s = ''
    for c in codes:
        if c == 0xFFFF:
            break
        if c < 0xD800 or 0xDFFF < c < 0xF000:
            s += chr(c)
    return s


# BW's trainer eye-contact themes, SEQ_BGM_EYE_01..13 and EYE_PLASMA (SDAT 1114..1127); a Unova
# trainer's encounterMusic holds the theme's index (src/battle_setup.c PlayTrainerEncounterMusic)
EYE_FIRST, EYE_LAST = 1114, 1127
MUSIC_ENUM = ['TRAINER_ENCOUNTER_MUSIC_MALE', 'TRAINER_ENCOUNTER_MUSIC_FEMALE', 'TRAINER_ENCOUNTER_MUSIC_GIRL',
              'TRAINER_ENCOUNTER_MUSIC_SUSPICIOUS', 'TRAINER_ENCOUNTER_MUSIC_INTENSE', 'TRAINER_ENCOUNTER_MUSIC_COOL',
              'TRAINER_ENCOUNTER_MUSIC_AQUA', 'TRAINER_ENCOUNTER_MUSIC_MAGMA', 'TRAINER_ENCOUNTER_MUSIC_SWIMMER',
              'TRAINER_ENCOUNTER_MUSIC_TWINS', 'TRAINER_ENCOUNTER_MUSIC_ELITE_FOUR', 'TRAINER_ENCOUNTER_MUSIC_HIKER',
              'TRAINER_ENCOUNTER_MUSIC_INTERVIEWER', 'TRAINER_ENCOUNTER_MUSIC_RICH']


def class_eye_music(rom):
    """BW class -> eye theme index (0-13): a table of (u16 class, u16 SDAT id) pairs in ARM9."""
    arm9 = bytes(rom.rom.arm9)
    try:
        arm9 = ndspy.codeCompression.decompress(arm9)
    except Exception:
        pass
    # Black 2's pairs mark women's classes with 0x100
    b2 = game.is_b2()
    i = arm9.find(struct.pack('<4H', 2, 1114, 259, 1115) if b2 else struct.pack('<4H', 2, 1114, 3, 1115))
    out = {}
    while i >= 0 and i + 4 <= len(arm9):
        c, m = struct.unpack_from('<2H', arm9, i)
        if b2:
            c &= 0xFF
        if not EYE_FIRST <= m <= EYE_LAST or c > (240 if b2 else 200):
            break
        out.setdefault(c, m - EYE_FIRST)
        i += 4
    return out


def ident(s):
    s = s.replace('é', 'e').replace('É', 'E').replace('♂', ' M').replace('♀', ' F')
    s = re.sub(r'[^A-Za-z0-9]+', '_', s).strip('_').upper()
    return s or 'X'


def class_name(codes):
    s = ''
    for c in codes:
        if c == 0xFFFF:
            break
        if c in (0x2486, 0x2487):          # BW's "PK" "MN" glyphs
            if c == 0x2486:
                s += 'PKMN'
            continue
        if c == 0x246D:
            s += ' M'
        elif c == 0x246E:
            s += ' F'
        elif c < 0xF000:
            s += chr(c)
    return s.strip()


LAST = {}   # write()'s class and picture constants, for bw/subway.py


def write(rom, decode_text, item_of, species_of):
    """Converts every trainer. item_of(bw item) -> ITEM_ constant or None; species_of(dex, form) -> SPECIES_."""
    sys_text = rom.narc('a/0/0/2')
    f_names, f_classes, _ = TEXT_FILES[game.GAME]
    P, REGION, SUF = tag()
    b2 = game.is_b2()
    pic_dir = PIC_DIR + ('2' if b2 else '')
    names = [plain(unpack9(n)) for n in decode_text(sys_text[f_names])]
    cls_names = [class_name(unpack9(c)) for c in decode_text(sys_text[f_classes])]
    tdata, tparty = rom.narc('a/0/9/2'), rom.narc('a/0/9/3')
    pics_of_class = class_pictures(rom)
    eye = class_eye_music(rom)
    moves = {int(n): m for m, n in re.findall(r'^\s*(MOVE_\w+)\s*=\s*(\d+)\s*,', open('include/constants/moves.h').read(), re.M)}
    moves.setdefault(468, 'MOVE_HONE_CLAWS')   # moves.h has it as MOVES_COUNT_GEN4, not a number

    # classes
    our_class, new_classes = {}, {}
    money = {}
    for t in tdata[1:]:
        money.setdefault(t[1], []).append(t[0x11])
    # Black 2 adds no classes (TRAINER_CLASS_COUNT is at its 256): Black's, ours, or a Pokémon Trainer
    known = set(re.findall(r'^\s*(TRAINER_CLASS_\w+),', open('include/constants/trainers.h', encoding='utf-8').read(), re.M))
    for i, n in enumerate(cls_names):
        key = n.upper().replace('POKé', 'POKE').replace('É', 'E')
        if key in OUR_CLASSES:
            our_class[i] = OUR_CLASSES[key]
            continue
        base = re.sub(r' [MF]$', '', key)
        const = 'TRAINER_CLASS_%s_BW' % ident(base)
        if b2:
            own = 'TRAINER_CLASS_%s' % ident(base)
            our_class[i] = const if const in known else own if own in known else 'TRAINER_CLASS_PKMN_TRAINER_1'
            continue
        our_class[i] = const
        if const not in new_classes:
            m = money.get(i, [5])
            new_classes[const] = (base.replace('POKE', 'POKé')[:12], max(1, round(sum(m) / len(m))))

    # pictures
    pic_files = rom.narc('a/0/7/2')
    os.makedirs(pic_dir, exist_ok=True)
    trainer_pics = {pics_of_class[t[1]] if t[1] < len(pics_of_class) else 0 for t in tdata[1:]}
    used_pics = sorted(trainer_pics
                       # and the classes of the Battle Subway trainers Black's draw can pick (a/2/1/5 file
                       # t + 1, u16 class first; ids 0-299 and the bosses 306-313: bw/subway.py)
                       | ({pics_of_class[c] for c in B2_PWT_CLASSES} if b2 else set())
                       | (set() if b2 else
                          {pics_of_class[u16(d, 0)] for t, d in enumerate(rom.narc('a/2/1/5')[1:])
                           if (t < 300 or 306 <= t <= 313) and len(d) >= 2 and u16(d, 0) < len(pics_of_class)}))
    pic_const = {}
    gfx = ['// Generated by tools/pokemon_world/bw/trainers.py: Pokémon Black%s\'s battle pictures.\n' % (' 2' if b2 else '')]
    tab = ['// Generated by tools/pokemon_world/bw/trainers.py. Included inside gTrainerPicInfo.\n']
    enum = []
    pic_name = {}
    for ci, p in enumerate(pics_of_class):
        pic_name.setdefault(p, ident(cls_names[ci]) if ci < len(cls_names) else 'P%d' % p)
    import sprites
    for p in used_pics:
        # Black 2's multi-cell pictures (the PWT people, Marlon, the Striaton triplets...): the whole picture
        # from their parts sheet
        sheet = picture_sheet(pic_files, p) if b2 else None
        idx, pal = sheet or picture(pic_files, p)
        small = fit_to_64(idx, pal)
        name = '%d_%s' % (p, pic_name.get(p, 'p').lower())
        path = '%s/%s.png' % (pic_dir, name)
        sprites.png_indexed(path, 64, 64, [small], pal)
        const = 'TRAINER_PIC_%s_%d' % (P, p)
        pic_const[p] = const
        camel = '%s%d' % (P.capitalize(), p)
        enum.append('    %s,\n' % const)
        gfx.append('const u32 gTrainerFrontPic_%s[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                   'const u16 gTrainerPalette_%s[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
        tab.append('    [%s] =\n    {\n        .frontPic = TRAINER_FRONT_PIC(gTrainerFrontPic_%s, gTrainerPalette_%s),\n    },\n'
                   % (const, camel, camel))
    with open('src/data/graphics/trainers_%s_gfx.h' % SUF, 'w') as f:
        f.write(''.join(gfx))
    with open('src/data/graphics/trainers_%s_table.h' % SUF, 'w') as f:
        f.write(''.join(tab))
    splice('include/constants/trainers.h', '%s_TRAINER_PICS' % REGION, ''.join(enum),
           '    TRAINER_PIC_COUNT,', "Pokémon Black%s's battle pictures" % (' 2' if b2 else ''))
    if b2:
        return _write_parties(rom, tdata, tparty, names, our_class, pics_of_class, pic_const, eye, moves,
                              item_of, species_of, used_pics, new_classes)
    splice('include/constants/trainers.h', 'UNOVA_TRAINER_CLASSES', ''.join('    %s,\n' % c for c in new_classes),
           '\n    TRAINER_CLASS_COUNT,', "Pokémon Black's classes")
    with open('src/data/trainer_classes_unova.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/trainers.py. Pokémon Black\'s classes (included inside gTrainerClasses).\n')
        for c, (n, m) in new_classes.items():
            f.write('    [%s] = { _("%s"), %d },\n' % (c, n, m))
    return _write_parties(rom, tdata, tparty, names, our_class, pics_of_class, pic_const, eye, moves,
                          item_of, species_of, used_pics, new_classes)


def _write_parties(rom, tdata, tparty, names, our_class, pics_of_class, pic_const, eye, moves,
                   item_of, species_of, used_pics, new_classes):
    P, REGION, SUF = tag()
    b2 = game.is_b2()
    game_name = 'Pokémon Black 2' if b2 else 'Pokémon Black'
    # parties
    consts = {}
    out = ['/* Generated by tools/pokemon_world/bw/trainers.py - edit that script, not this file.\n'
           '   %s\'s trainers: parties, items and AI as in the game; classes are ours where we have\n'
           '   the same one; pictures are the game\'s (TRAINER_PIC_%s_*). */\n\n' % (game_name, P)]
    for tid in range(1, len(tdata)):
        t = tdata[tid]
        flags, cls, btype, count = t[0], t[1], t[2], t[3]
        items = [item_of(u16(t, 4 + 2 * k)) for k in range(4)]
        items = [i for i in items if i]
        ai = u32(t, 0xC)
        name = names[tid] if tid < len(names) else ''
        const = 'TRAINER_%s_%s_%d' % (P, ident(name) if name else 'X', tid)
        consts[tid] = const
        if b2 and name == 'Rival':
            name = 'Hugh'          # Black 2 lets you rename him ("Rival" stands in for that name); ours is Hugh
        pic = pics_of_class[cls] if cls < len(pics_of_class) else 0
        female = cls in B2_FEMALE_CLASSES if b2 else pic in FEMALE_PICS
        # Black's battle type: 1 double, 2 triple (Battle Type: Triples), 3 rotation: a triple battle here
        # (the expansion has no rotation battles)
        battle = ('Battle Type: Triples' if btype in (2, 3) and count >= 3
                  else 'Double Battle: %s' % ('Yes' if btype in (1, 2) and count >= 2 else 'No'))
        out.append('=== %s ===\nName: %s\nClass: %s\nPic: %s\nGender: %s\nMusic: %s\n%s\nAI: %s\n'
                   % (const, safe_name(name), our_class.get(cls, 'TRAINER_CLASS_PKMN_TRAINER_1'), pic_const.get(pic, 'TRAINER_PIC_%s_0' % P),
                      'Female' if female else 'Male', MUSIC_ENUM[eye.get(cls, 0)],
                      battle,
                      'Check Bad Move / Try To Faint / Check Viability' if ai & 6 else 'Check Bad Move'))
        if items:
            out.append('Items: %s\n' % ' / '.join(items))
        out.append('\n')
        size = 8 + (2 if flags & 2 else 0) + (8 if flags & 1 else 0)
        p = tparty[tid]
        mons = 0
        for k in range(count):
            r = p[k * size:(k + 1) * size]
            if len(r) < 8:
                break
            iv = r[0] * 31 // 255
            gen = r[1] & 3
            level = u16(r, 2)
            sp = species_of(u16(r, 4), u16(r, 6))
            if not sp:
                continue
            line = sp + (' (M)' if gen == 1 else ' (F)' if gen == 2 else '')
            o = 8
            if flags & 2:
                it = item_of(u16(r, o))
                if it:
                    line += ' @ ' + it
                o += 2
            out.append(line + '\nLevel: %d\nIVs: %d HP / %d Atk / %d Def / %d SpA / %d SpD / %d Spe\n' % ((max(1, level),) + (iv,) * 6))
            if flags & 1:
                ms = [moves.get(u16(r, o + 2 * m)) for m in range(4)]
                for m in ms:
                    if m and m != 'MOVE_NONE':
                        out.append('- %s\n' % m)
            out.append('\n')
            mons += 1
        if not mons:
            out.append('SPECIES_PATRAT\nLevel: 2\n\n')
    text = ''.join(out) if b2 else pw_party_patches(''.join(out))
    with open('src/data/trainers_%s.party' % SUF, 'w', encoding='utf-8') as f:
        f.write(text)
    G = 'GUARD_CONSTANTS_OPPONENTS_%s_H' % REGION
    with open('include/constants/opponents_%s.h' % SUF, 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/trainers.py: %s\'s trainers, from %s_TRAINERS_START\n'
                '// (the game\'s trainer n is %s_TRAINERS_START + n).\n#ifndef %s\n#define %s\n\n'
                % (game_name, REGION, REGION, G, G))
        for tid, c in consts.items():
            f.write('#define %s (%s_TRAINERS_START + %d)\n' % (c, REGION, tid))
        f.write('\n#define %s_TRAINERS_COUNT %d\n\n#endif // %s\n' % (REGION, len(tdata), G))
    print('trainers: %d (%d new classes, %d pictures, %d classes with eye music)' % (len(consts), len(new_classes), len(used_pics), len(eye)))
    LAST.update(our_class=our_class, pic_const=pic_const, pics_of_class=pics_of_class)   # for bw/subway.py
    return consts, btypes(tdata)


def pw_party_patches(text):
    """Pokémon World's own changes to Black's parties."""
    # Ghetsis's Bisharp is a Kingambit, with Kowtow Cleave in place of Night Slash
    head = text.index('=== TRAINER_BW_GHETSIS_232 ===')
    end = text.find('\n=== ', head + 1)
    end = len(text) if end < 0 else end
    block = text[head:end]
    i = block.index('SPECIES_BISHARP\n')
    j = block.find('\n\n', i)
    mon = block[i:j].replace('SPECIES_BISHARP', 'SPECIES_KINGAMBIT').replace('- MOVE_NIGHT_SLASH', '- MOVE_KOWTOW_CLEAVE')
    return text[:head] + block[:i] + mon + block[j:] + text[end:]


def write_money(rom):
    """src/data/bw_trainer_money.h: each trainer's own prize money multiplier (trainer data a/0/9/2,
    byte 0x11), used instead of its class's by GetTrainerMoneyToGive (src/battle_script_commands.c)."""
    tdata = rom.narc('a/0/9/2')
    vals = [t[0x11] if len(t) > 0x11 else 0 for t in tdata]
    rows = [', '.join('%d' % v for v in vals[i:i + 20]) for i in range(0, len(vals), 20)]
    with game.open_out('src/data/bw_trainer_money.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/trainers.py (write_money): Pok\u00e9mon Black\'s prize money\n'
                '// multiplier per trainer (a/0/9/2 byte 0x11), BW trainer n at [n]. 0: the class\'s.\n'
                'static const u8 sBwTrainerMoney[%d] =\n{\n%s\n};\n' % (len(vals), ',\n'.join('    ' + r for r in rows)))
    print('prize money: %d trainers' % len(vals))



def btypes(tdata):
    return {tid: tdata[tid][2] if tdata[tid][3] >= 2 else 0 for tid in range(1, len(tdata))}


def safe_name(n):
    n = n.replace('é', 'é')
    n = ''.join(ch if ch in scripts.ALLOWED else '?' for ch in n)
    return n[:10] or '???'


def texts(rom, decode_text):
    """{trainer id: {message type: decoded text}} from a/0/0/2 file 189 and its index a/0/9/0."""
    idx = rom.narc('a/0/9/0')[0]
    lines = decode_text(rom.narc('a/0/0/2')[TEXT_FILES[game.GAME][2]])
    out = {}
    for k in range(len(idx) // 4):
        tid, typ = struct.unpack_from('<2H', idx, 4 * k)
        if k < len(lines):
            out.setdefault(tid, {})[typ] = unpack9(lines[k])
    return out


def splice(path, tag, text, before, what):
    s = open(path, encoding='utf-8').read()
    begin = '    // BEGIN %s: Pokémon World, %s (generated by tools/pokemon_world/bw/trainers.py)\n' % (tag, what)
    end = '    // END %s\n' % tag
    if begin.split(':')[0] in s:
        i = s.index(begin.split(':')[0])
        j = s.index(end, i) + len(end)
        s = s[:i] + begin + text + end + s[j:]
    else:
        i = s.index(before)
        if before.startswith('\n'):
            i += 1
        s = s[:i] + begin + text + end + s[i:]
    open(path, 'w', encoding='utf-8').write(s)


def write_defeat_texts(texts):
    """data/unova_trainer_text.s: each trainer\x27s line when beaten in battle, for battles BW\x27s own
    scripts start (gym leaders, rivals...): gBwTrainerDefeatTexts[BW trainer id]."""
    n = max(texts) + 1 if texts else 1
    out = ["@ Generated by tools/pokemon_world/bw/trainers.py: Pokémon Black\x27s trainers\x27 defeat lines.\n",
           "\t.section .rodata\n"]
    for tid in sorted(texts):
        t = texts[tid].get(1) or texts[tid].get(4)
        if t:
            out.append("BwTrainerDefeat_%d:\n\t.string \"%s$\"\n" % (tid, scripts.to_script_string(t)))
    out.append("\t.align 2\n\t.global gBwTrainerDefeatTexts\ngBwTrainerDefeatTexts:\n")
    for tid in range(n):
        t = texts.get(tid, {})
        out.append("\t.4byte %s\n" % ("BwTrainerDefeat_%d" % tid if (t.get(1) or t.get(4)) else "0"))
    out.append("\t.global gBwTrainerDefeatTextCount\ngBwTrainerDefeatTextCount:\n\t.4byte %d\n" % n)
    with open("data/unova2_trainer_text.s" if game.is_b2() else "data/unova_trainer_text.s", "w", encoding="utf-8") as f:
        f.write(_b2_symbols("".join(out)))


def _b2_symbols(text):
    """Black 2's copies of the trainer data symbols: gBwX -> gB2X, BwX_ labels -> B2X_."""
    if not game.is_b2():
        return text
    import re as _re
    text = text.replace("Pokémon Black\'s", "Pokémon Black 2\'s")
    return _re.sub(r'\b(g?)Bw(Trainer|Word|Second|Npc)', r'\1B2\2', text)


def write_eye_data(rom, decode_text, zones):
    """data/unova_trainer_eye.s: what Black's global trainer scripts (file 863, scripts 3000+ and the
    sight script 3616) read at run time, for src/bw_cmds_a.inc:
      gBwTrainerMsgs      every (trainer, message type) line of a/0/0/2 file 189 in its index's order
                          (a/0/9/0; Black 0x0202a310 takes the first match)
      gBwTrainerEyeInfo   per trainer: battle type (trainer data byte 2), heal flag (byte 16 bit 0),
                          prize item (u16 at 18, Black's item id) - Black 0x0202a230 fields 2, 9, 11
      gBwSecondTrainerNpcs (zone, NPC id) of each NPC whose script is 5000 + trainer (a pair's second)"""
    idx = rom.narc('a/0/9/0')[0]
    lines = decode_text(rom.narc('a/0/0/2')[TEXT_FILES[game.GAME][2]])
    tdata = rom.narc('a/0/9/2')
    out = ["@ Generated by tools/pokemon_world/bw/trainers.py (write_eye_data): Pokémon Black\x27s trainer\n"
           "@ lines, trainer data fields and pair NPCs for its global trainer scripts (src/bw_cmds_a.inc).\n",
           "\t.section .rodata\n"]
    msgs, seen = [], set()
    for k in range(len(idx) // 4):
        tid, typ = struct.unpack_from('<2H', idx, 4 * k)
        if k >= len(lines) or (tid, typ) in seen:
            continue
        seen.add((tid, typ))
        # shown by TrainerEyeSayMessage (0x87) through the same printer as MsgActor: a last page break
        # waits for the button (scripts.to_script_string end_wait)
        out.append("BwTrainerMsg_%d:\n\t.string \"%s$\"\n" % (k, scripts.to_script_string(unpack9(lines[k]), end_wait=True)))
        msgs.append((tid, typ, k))
    out.append("\t.align 2\n\t.global gBwTrainerMsgs\ngBwTrainerMsgs:\n")
    for tid, typ, k in msgs:
        out.append("\t.2byte %d, %d\n\t.4byte BwTrainerMsg_%d\n" % (tid, typ, k))
    out.append("\t.global gBwTrainerMsgCount\ngBwTrainerMsgCount:\n\t.4byte %d\n" % len(msgs))
    out.append("\t.global gBwTrainerEyeInfo\ngBwTrainerEyeInfo:\n")
    for tid in range(len(tdata)):
        t = tdata[tid]
        if len(t) >= 20:
            out.append("\t.byte %d, %d\n\t.2byte %d\n" % (t[2], t[16] & 1, u16(t, 18)))
        else:
            out.append("\t.byte 0, 0\n\t.2byte 0\n")
    out.append("\t.global gBwTrainerEyeInfoCount\ngBwTrainerEyeInfoCount:\n\t.4byte %d\n" % len(tdata))
    seconds = []
    for z in zones:
        e = rom.narc('a/1/2/5')[z.entities]
        nf, nn = e[4], e[5]
        for i in range(nn):
            r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
            if 5000 <= u16(r, 10) < 7000:
                seconds.append((z.id, u16(r, 0)))
    out.append("\t.global gBwSecondTrainerNpcs\ngBwSecondTrainerNpcs:\n")
    for zid, uid in seconds:
        out.append("\t.2byte %d, %d\n" % (zid, uid))
    out.append("\t.global gBwSecondTrainerNpcCount\ngBwSecondTrainerNpcCount:\n\t.4byte %d\n" % len(seconds))
    # ActorGetUserParam (0x79, Black 0x0216d63c): the entity's params 0x0E / 0x10 / 0x12 (actor +32/+34/+36)
    # of the NPCs whose scripts read them (global scripts 10510-10519)
    params = []
    for z in zones:
        e = rom.narc('a/1/2/5')[z.entities]
        nf, nn = e[4], e[5]
        for i in range(nn):
            r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
            if 10510 <= u16(r, 10) <= 10519:
                params.append((z.id, u16(r, 0), u16(r, 0x0E), u16(r, 0x10), u16(r, 0x12)))
    out.append("\t.global gBwNpcUserParams\ngBwNpcUserParams:\n")
    for row in params:
        out.append("\t.2byte %d, %d, %d, %d, %d\n" % row)
    out.append("\t.align 2\n\t.global gBwNpcUserParamCount\ngBwNpcUserParamCount:\n\t.4byte %d\n" % len(params))
    # the WordSet commands' text files (a/0/0/2): 0 survey answers, 43 hobbies, 160 Pass Powers,
    # 191 trainer classes, 231 countries (Black 0x0201edd0 / 0x0201f048)
    for n in (0, 43, 160, 191, 231):
        lines = decode_text(rom.narc('a/0/0/2')[B2_WORD_FILES[n] if game.is_b2() else n])
        for k, t in enumerate(lines):
            out.append("BwWord_%d_%d:\n\t.string \"%s$\"\n" % (n, k, scripts.to_script_string(unpack9(t))))
        out.append("\t.align 2\n\t.global gBwWordFile%d\ngBwWordFile%d:\n" % (n, n))
        for k in range(len(lines)):
            out.append("\t.4byte BwWord_%d_%d\n" % (n, k))
        out.append("\t.global gBwWordFile%dCount\ngBwWordFile%dCount:\n\t.4byte %d\n" % (n, n, len(lines)))
    with open("data/unova2_trainer_eye.s" if game.is_b2() else "data/unova_trainer_eye.s", "w", encoding="utf-8") as f:
        f.write(_b2_symbols("".join(out)))


if __name__ == '__main__':
    # PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/trainers.py money "path/to/Pokemon - Black Version.nds"
    if len(sys.argv) == 3 and sys.argv[1] == 'money':
        sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
        import import_bw
        write_money(import_bw.Rom(sys.argv[2]))
