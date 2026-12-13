"""Pokémon World: Black 2's Pokéstar Studios (later Unova), for src/bw_cmds_i.inc.

Everything here is Black 2's own data:
  a/2/6/9   the 41 movie scripts. A 0x80-byte header (u16s: 0 the movie's number, 3 the player's Pokémon,
            5 the scenes, 8 the mission type, 9 the target (personal index), 10 its look, 11 the target's
            move, 12/13 the co-star's trainer class while filming / in the finished film (14/15 the same
            when the player is a boy), 17 the player's role class) and thirteen 120-byte records (60 u16):
            record 0 the per-scene lines (words 20-39 and 40-59, a line per scene); the others are events:
            word 0 the type (n: before scene n + 1; 100 the mission done; 101 the other endings; 0xFFFF any
            scene), 1 the line chosen last (1-based; 0xFFFF any), 2 a condition, 3 its argument, 5 the
            ending's score (75 and up strange, over 0 good, else bad), 6-15 and 16-25 two people's lines
            (spoken in turns), 36-59 up to four choices of 6 words (the line, the reply, the opponent's move
            slot from then on, -, points, -).
  a/2/7/2   the casts: u16 player count, foe count, then 48 bytes a Pokémon (personal index, look, level,
            -, gender, nature, ability slot, item, moves, then IV/EV pairs in HP Atk Def Spe SpA SpD order).
  a/0/0/2   file 354 the plots, titles, missions and subtitles; 180 the co-stars' names; 181 + 2m the
            movie's lines when the player is a girl, 182 + 2m when a boy.
  a/0/1/6   the props' and characters' stats (personal 652-684), a/0/0/4 their pictures (files 20(n-2)+).
  a/0/7/2   the co-stars' trainer pictures (the classes' pictures, like trainers.py).

The condition codes (word 2) as the movies use them (matched against Bulbapedia's missions): 1 the player
used move <arg> (a bonus exchange), 2 the scenes ran out, 3 the player's Pokémon were all knocked out,
4 a foe was knocked out, 5 the foes were all knocked out, 6 a foe other than the target was knocked out,
8 the player's first move missed or did no damage, 9 the target was knocked out with another move. The
mission types (header word 8): 0 knock out a foe every scene, 1 knock out every foe, 2 the target with
its move, 3 the target, 4 the target and no other, 5 every foe but the target, 7 last the scenes without a
knockout, 8 let the player's Pokémon be knocked out.

a/0/0/3 files 513 and 514 are the soundstage desk's and the theater's lines (our scripts use them).

Writes src/data/b2_pokestar.h, data/unova2_pokestar.s, src/data/pokemon/species_info/pokestar.h and
pokestar_gfx.h, graphics/pokemon/pokestar/*, the Pokéstar co-stars' pictures (graphics/trainers/front_pics/
unova2/star_*.png, src/data/graphics/trainers_pokestar_*.h) and the species and picture constants.
Run: python3 tools/pokemon_world/bw/b2_pokestar.py (reads the Black 2 ROM in ~/roms/b2).
"""
import glob
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
os.environ['GAME'] = 'b2'
import import_bw as I  # noqa: E402
import scripts  # noqa: E402
import trainers as T  # noqa: E402
import vmdata  # noqa: E402
import encounters  # noqa: E402
import intro as J  # noqa: E402
import sprites  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
MOVIES = 41
GFX_DIR = 'graphics/pokemon/pokestar'
PIC_DIR = 'graphics/trainers/front_pics/unova2'

# the series (Bulbapedia's "Pokéstar Studios": Scenarios) by movie number range, and what opens the first
SERIES = [  # first movie, count, unlock rule of the first, name
    (0, 3, 'START', 'Brycen-Man'), (3, 4, 'GROSS', 'Full Metal Cop'), (7, 4, 'BRYCEN1', 'Invaders'),
    (11, 4, 'HOF', 'Big Monster'), (15, 3, 'BRYCEN1', 'Timegate Traveler'), (18, 3, 'HOF', 'Love and Battles'),
    (21, 3, 'BRYCEN1', 'Mystery Doors'), (24, 4, 'STAR3', 'The Giant Woman!'), (28, 3, 'BRYCEN1', 'Red Fog of Terror'),
    (31, 4, 'STAR4', 'Everlasting Memories'), (35, 4, 'HOF', 'Ghost Eraser'), (39, 1, 'ALL', 'Brycen-Man'),
    (40, 1, 'NEVER', 'Brycen-Man'),   # Roxie's father's film (the theater's first visit), not filmed
]
# Bulbapedia: Brycen-Man's 2nd movie opens with the Hall of Fame (the next ones with the last one's good ending)
SECOND_HOF = {1}
# Black 2's types in its order -> ours
TYPES = ['NORMAL', 'FIGHTING', 'FLYING', 'POISON', 'GROUND', 'ROCK', 'BUG', 'GHOST', 'STEEL', 'FIRE', 'WATER',
         'GRASS', 'ELECTRIC', 'PSYCHIC', 'ICE', 'DRAGON', 'DARK']
COMPOSED = {653, 661}    # Brycen-Man, the Majin
GROWTH = ['MEDIUM_FAST', 'ERRATIC', 'FLUCTUATING', 'MEDIUM_SLOW', 'FAST', 'SLOW']


def u16(b, o):
    return struct.unpack_from('<H', b, o)[0]


def s16(x):
    return x - 65536 if x >= 32768 else x


def ident(s):
    s = s.replace('♀', ' F').replace('♂', ' M').replace('é', 'e')
    return re.sub(r'[^A-Z0-9]+', '_', s.upper()).strip('_')


def main():
    os.chdir(ROOT)
    rom = I.Rom(glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0])
    I.apply_game_names()
    vmdata.load_tm_remap(rom)
    item_names = [vmdata.scripts_plain(s) for s in I.decode_text(rom.narc('a/0/0/2')[64])]
    known_items = vmdata.const_names('include/constants/items.h', 'ITEM_')
    dex = encounters.species_names()
    moves = {int(n): m for m, n in re.findall(r'^\s*(MOVE_\w+)\s*=\s*(\d+)\s*,', open('include/constants/moves.h').read(), re.M)}
    moves.setdefault(468, 'MOVE_HONE_CLAWS')
    abilities = {int(n): a for a, n in re.findall(r'^\s*(ABILITY_\w+)\s*=\s*(\d+)\s*,', open('include/constants/abilities.h').read(), re.M)}
    sys2 = rom.narc('a/0/0/2')
    raw = {f: I.decode_text(sys2[f]) for f in [90, 180, 354] + list(range(181, 181 + 2 * MOVIES))}
    plain = {f: [T.plain(T.unpack9(r)) for r in v] for f, v in raw.items()}

    def text(f, k):
        """line k of a/0/0/2 file f as a .string body: the player's name {PLAYER}, the starring Pokémon's
        name (Black 2's other name codes) {STR_VAR_1}"""
        codes = list(T.unpack9(raw[f][k]))
        i = 0
        while i < len(codes):
            if codes[i] == 0xF000 and i + 2 < len(codes):
                code, n = codes[i + 1], codes[i + 2]
                if n:
                    codes[i + 3] = 2 if code in (0x100, 0x101) else 0
                i += 3 + n
            else:
                i += 1
        s = scripts.to_script_string(codes, buffers=True)
        return s.replace('{STR_VAR_3}', '{PLAYER}')

    def item_of(n):
        c = vmdata.item_const(item_names[n], known_items) if 0 < n < len(item_names) and item_names[n] else None
        return c or 'ITEM_NONE'

    # ---- strings
    asm = ['@ Generated by tools/pokemon_world/bw/b2_pokestar.py: Pokéstar Studios\' text (Pokémon Black 2\'s\n'
           '@ a/0/0/2 files 180, 181-262 and 354).\n\t.section .rodata\n']
    labels = {}

    def string(body):
        if body not in labels:
            lab = 'gB2StarText_%d' % len(labels)
            labels[body] = lab
            asm.append('\t.global %s\n%s:\n\t.string "%s$"\n' % (lab, lab, body))
        return labels[body]

    text_rows, text_index = [], {}

    def line(m, k):
        """movie m's line k, both versions -> its index in sB2StarText (+1; 0 none)"""
        if k == 0xFFFF:
            return 0
        f = 181 + 2 * m
        if k >= len(raw[f]):
            return 0
        pair = (string(text(f, k)), string(text(f + 1, k) if k < len(raw[f + 1]) else text(f, k)))
        if pair not in text_index:
            text_index[pair] = len(text_rows) + 1
            text_rows.append('    { %s, %s },\n' % pair)
        return text_index[pair]

    # which file is the girl's: Black 2's first movie calls her "the <Pokémon> Girl"
    assert 'Girl' in plain[181][3] and 'Kid' in plain[182][3], 'a/0/0/2 181/182 are not the girl/boy versions'

    # ---- species: the props (personal 664-679) and the characters they become (652-663, 680-684)
    personal = rom.narc('a/0/1/6')
    pokegra = rom.narc('a/0/0/4')
    names90 = plain[90]
    names180 = plain[180]
    star_species = {}       # personal index -> (constant, name)
    for p in range(664, 680):
        star_species[p] = ('SPECIES_PS_' + ident(names90[p]), 'SFX ' + names90[p])
    for d in list(range(652, 664)) + list(range(680, 685)):
        nm = names180[164 + d - 652] if d < 664 else names180[192 + d - 680]
        star_species[d] = ('SPECIES_PS_' + ident(names90[d].replace('⑮', '')), nm)
    seen = set()
    for p, (c, nm) in sorted(star_species.items()):
        assert c not in seen, c
        seen.add(c)
    os.makedirs(GFX_DIR, exist_ok=True)
    gfx = ['// Generated by tools/pokemon_world/bw/b2_pokestar.py: Pokéstar Studios\' props and characters\n'
           '// (Pokémon Black 2\'s a/0/0/4 pictures, cropped to 64x64; shrunk only when bigger).\n']
    info = ['// Generated by tools/pokemon_world/bw/b2_pokestar.py: Pokéstar Studios\' props (the opponents while\n'
            '// filming) and the characters they become in the finished films (Pokémon Black 2\'s a/0/1/6 stats).\n'
            '// Included inside gSpeciesInfo.\n']
    consts = []
    for p, (c, nm) in sorted(star_species.items()):
        d = personal[p]
        slug = c[len('SPECIES_PS_'):].lower()
        camel = 'PokeStar' + ''.join(w.capitalize() for w in slug.split('_'))
        # the picture: file 0, a 96x96 still in four OAM blocks (64x64, 32x64, 64x32, 32x32), palette file 18.
        # Brycen-Man's still is another figure and the Majin's is empty: theirs are put together from the parts
        # like the game draws them (pose 0, first frames; file 2 the parts sheet, 4-7 cells, sequences, poses)
        if p in COMPOSED:
            fig = Figure([pokegra[(p - 2) * 20 + i] for i in range(20)])
            img, pal, size = fig.compose(0, None, 256), fig.pal, 256
        else:
            g = J.dec(pokegra[(p - 2) * 20])
            pal = J.nclr(J.dec(pokegra[(p - 2) * 20 + 18]))[:16]
            px = []
            for b in J.ncgr(g)['data']:
                px += [b & 15, b >> 4]
            img, size = bytearray(96 * 96), 96
            for y in range(96):
                for x in range(96):
                    tx, ty = x // 8, y // 8
                    t = (ty * 8 + tx if tx < 8 and ty < 8 else 64 + ty * 4 + tx - 8 if ty < 8
                         else 96 + (ty - 8) * 8 + tx if tx < 8 else 128 + (ty - 8) * 4 + tx - 8)
                    img[y * 96 + x] = px[t * 64 + (y % 8) * 8 + x % 8]
        small, (w, h) = fit(img, size, pal)
        os.makedirs('%s/%s' % (GFX_DIR, slug), exist_ok=True)
        path = '%s/%s/front.png' % (GFX_DIR, slug)
        sprites.png_indexed(path, 64, 64, [small], pal)
        gfx.append('const u32 gMonFrontPic_%s[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                   'const u16 gMonPalette_%s[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
        t1, t2 = d[6], d[7]
        types = 'TYPE_%s' % TYPES[t1] if t1 == t2 else 'TYPE_%s, TYPE_%s' % (TYPES[t1], TYPES[t2])
        ab = [abilities.get(d[0x18 + k], 'ABILITY_NONE') for k in range(3)]
        ab = [a if a != 'ABILITY_NONE' or k == 0 else ab[0] for k, a in enumerate(ab)]
        top = 64 - h
        info.append('''    [%s] =
    {
        .baseHP        = %d,
        .baseAttack    = %d,
        .baseDefense   = %d,
        .baseSpeed     = %d,
        .baseSpAttack  = %d,
        .baseSpDefense = %d,
        .types = MON_TYPES(%s),
        .catchRate = 0,
        .expYield = 0,
        .genderRatio = MON_GENDERLESS,
        .eggCycles = 120,
        .friendship = 0,
        .growthRate = GROWTH_%s,
        .eggGroups = MON_EGG_GROUPS(EGG_GROUP_NO_EGGS_DISCOVERED),
        .abilities = { %s },
        .bodyColor = BODY_COLOR_GREEN,
        .speciesName = _("%s"),
        .cryId = CRY_NONE,
        .natDexNum = NATIONAL_DEX_NONE,
        .categoryName = _("Pokéstar"),
        .height = 10,
        .weight = 100,
        .description = gFallbackPokedexText,
        .pokemonScale = 256,
        .pokemonOffset = 0,
        .trainerScale = 256,
        .trainerOffset = 0,
        .frontPic = gMonFrontPic_%s,
        .frontPicSize = MON_COORDS_SIZE(64, 64),
        .frontPicYOffset = %d,
        .frontAnimFrames = sAnims_SingleFramePlaceHolder,
        .frontAnimId = ANIM_V_SQUISH_AND_BOUNCE,
        .backPic = gMonFrontPic_%s,
        .backPicSize = MON_COORDS_SIZE(64, 64),
        .backPicYOffset = %d,
        .backAnimId = BACK_ANIM_NONE,
        .palette = gMonPalette_%s,
        .shinyPalette = gMonPalette_%s,
        .iconSprite = gMonIcon_QuestionMark,
        .iconPalIndex = 0,
        SHADOW(0, 0, SHADOW_SIZE_M)
        .levelUpLearnset = sNoneLevelUpLearnset,
        .teachableLearnset = sNoneTeachableLearnset,
        .eggMoveLearnset = sNoneEggMoveLearnset,
    },
''' % (c, d[0], d[1], d[2], d[3], d[4], d[5], types, GROWTH[d[0x15]] if d[0x15] < 6 else 'MEDIUM_FAST',
            ', '.join(ab), nm, camel, min(top, 16), camel, min(top, 16), camel, camel))
        consts.append('    %s,\n' % c)
    with open('src/data/pokemon/species_info/pokestar_gfx.h', 'w') as f:
        f.write(''.join(gfx))
    with open('src/data/pokemon/species_info/pokestar.h', 'w') as f:
        f.write(''.join(info))
    splice('include/constants/species.h', 'POKESTAR_SPECIES', ''.join(consts),
           '\n    SPECIES_CUSTOM_END,', "Pokéstar Studios' props and characters")

    def species(p):
        if p in star_species:
            return star_species[p][0]
        return dex.get(p, 'SPECIES_NONE')

    # ---- the co-stars' trainer pictures (filming and the finished film)
    pics = T.class_pictures(rom)
    pic_files = rom.narc('a/0/7/2')
    cls_names = [T.class_name(T.unpack9(c)) for c in I.decode_text(sys2[T.TEXT_FILES['b2'][1]])]
    have = set(int(x) for x in re.findall(r'TRAINER_PIC_B2_(\d+),', open('include/constants/trainers.h', encoding='utf-8').read()))
    heads = [struct.unpack_from('<64H', rom.narc('a/2/6/9')[m], 0) for m in range(MOVIES)]
    want = sorted({pics[h[k]] for h in heads for k in (12, 13, 14, 15)} - have)
    pic_const = {p: 'TRAINER_PIC_B2_%d' % p for p in have}
    tgfx = ['// Generated by tools/pokemon_world/bw/b2_pokestar.py: Pokéstar Studios\' co-stars\' battle pictures\n'
            '// (Pokémon Black 2\'s a/0/7/2), the ones trainers.py doesn\'t convert.\n']
    ttab = ['// Generated by tools/pokemon_world/bw/b2_pokestar.py. Included inside gTrainerPicInfo.\n']
    tenum = []
    pic_name = {}
    for ci, p in enumerate(pics):
        pic_name.setdefault(p, T.ident(cls_names[ci]) if ci < len(cls_names) else 'P%d' % p)
    for p in want:
        sheet = T.picture_sheet(pic_files, p)
        idx, pal = sheet or T.picture(pic_files, p)
        small = T.fit_to_64(idx, pal)
        path = '%s/star_%d_%s.png' % (PIC_DIR, p, pic_name.get(p, 'p').lower())
        sprites.png_indexed(path, 64, 64, [small], pal)
        const = 'TRAINER_PIC_B2STAR_%d' % p
        pic_const[p] = const
        camel = 'B2Star%d' % p
        tenum.append('    %s,\n' % const)
        tgfx.append('const u32 gTrainerFrontPic_%s[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                    'const u16 gTrainerPalette_%s[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
        ttab.append('    [%s] =\n    {\n        .frontPic = TRAINER_FRONT_PIC(gTrainerFrontPic_%s, gTrainerPalette_%s),\n    },\n'
                    % (const, camel, camel))
    with open('src/data/graphics/trainers_pokestar_gfx.h', 'w') as f:
        f.write(''.join(tgfx))
    with open('src/data/graphics/trainers_pokestar_table.h', 'w') as f:
        f.write(''.join(ttab))
    splice('include/constants/trainers.h', 'POKESTAR_TRAINER_PICS', ''.join(tenum),
           '    TRAINER_PIC_COUNT,', "Pokéstar Studios' co-stars' pictures")

    # ---- the movies
    scripts_narc, casts = rom.narc('a/2/6/9'), rom.narc('a/2/7/2')
    mons, events, choices, seqs, movies = [], [], [], [], []
    p354 = 354
    for m in range(MOVIES):
        d, h = scripts_narc[m], heads[m]
        cast = casts[m]
        npl, nfoe = u16(cast, 0), u16(cast, 2)
        first_mon = len(mons)
        for k in range(npl + nfoe):
            w = struct.unpack_from('<24H', cast, 4 + 48 * k)
            mv = [moves.get(w[8 + j], 'MOVE_NONE') if w[8 + j] else 'MOVE_NONE' for j in range(4)]
            iv = [w[12 + 2 * j] for j in range(6)]
            ev = [w[13 + 2 * j] for j in range(6)]
            mons.append('    { %s, %s, { %s }, %d, %d, %d, %d, { %s }, { %s } },\n' % (
                species(w[0]), item_of(w[7]), ', '.join(mv), w[2], w[5], w[4], w[6],
                ', '.join(map(str, iv)), ', '.join(map(str, ev))))
        # record 0: the per-scene lines
        r0 = struct.unpack_from('<60H', d, 0x80)
        turn_a = [line(m, r0[20 + k]) for k in range(20)]
        turn_b = [line(m, r0[40 + k]) for k in range(20)]
        first_event = len(events)
        for i in range(1, 13):
            w = struct.unpack_from('<60H', d, 0x80 + 120 * i)
            if all(x in (0xFFFF, 0, 4, 17) for x in w):
                continue
            seq = []
            for k in range(10):     # the two people's lines in turns
                seq += [line(m, w[16 + k]), line(m, w[6 + k])]
            seq = [x for x in seq if x]
            seq0 = len(seqs)
            seqs.extend(seq)
            ch0 = len(choices)
            for c in range(4):
                e = w[36 + 6 * c:42 + 6 * c]
                if e[0] == 0xFFFF:
                    continue
                choices.append('    { %d, %d, %d, %d },\n' % (line(m, e[0]), line(m, e[1]), e[2] if e[2] != 0xFFFF else 0, s16(e[4]) if e[4] != 0xFFFF else 0))
            events.append('    { %d, %d, %d, %d, %d, %d, %d, %d, %d },\n' % (
                s16(w[0]), 0 if w[1] == 0xFFFF else w[1], 0 if w[2] == 0xFFFF else w[2], 0 if w[3] == 0xFFFF else w[3],
                s16(w[5]), seq0, len(seq), ch0, len(choices) - ch0))
        series = next(k for k, s in enumerate(SERIES) if s[0] <= m < s[0] + s[1])
        number = m - SERIES[series][0]
        if number == 0:
            unlock = SERIES[series][2]
        elif m in SECOND_HOF:
            unlock = 'HOF_PREV'
        else:
            unlock = 'PREV'
        # the finished film's picture: the target's look, else the first foe with a look of its own
        look = h[10] if h[9] != 0xFFFF and h[10] in star_species else 0
        if not look:
            for k in range(npl, npl + nfoe):
                w = struct.unpack_from('<2H', cast, 4 + 48 * k)
                if w[1] in star_species and (w[1] < 664 or w[1] >= 680):
                    look = w[1]
                    break
        target = species(h[9]) if h[9] != 0xFFFF else 'SPECIES_NONE'
        tmove = moves.get(h[11], 'MOVE_NONE') if h[8] == 2 and h[11] != 0xFFFF else 'MOVE_NONE'
        # file 354: plots 0-39 (the 41st, Brycen-Man's bonus, has none: the first's), titles 42-82, missions
        # 83-123, subtitles 177-217 (boy) and 218-258 (girl)
        title = string(text(p354, 42 + m))
        sub_f, sub_m = string(text(p354, 218 + m)), string(text(p354, 177 + m))
        movies.append('    {   // %d %s\n        %s, %s, %s, { %s, %s }, { %s, %s }, %s,\n'
                      '        { %s, %s }, { %s, %s }, %s, %s, %s,\n'
                      '        %d, %d, %d, %d, %d, %d, B2STAR_UNLOCK_%s, %d, %d, %d,\n'
                      '        { %s },\n        { %s },\n    },\n' % (
                          m, plain[p354][42 + m],
                          title, string(text(p354, m if m < 40 else 0)), string(text(p354, 83 + m)), sub_f, sub_m,
                          string(text(180, m)), string(text(180, 82 + m)), string(text(180, 41 + m)),
                          pic_const.get(pics[h[12]], 'TRAINER_PIC_B2_0'), pic_const.get(pics[h[14]], 'TRAINER_PIC_B2_0'),
                          pic_const.get(pics[h[13]], 'TRAINER_PIC_B2_0'), pic_const.get(pics[h[15]], 'TRAINER_PIC_B2_0'),
                          species(look) if look else 'SPECIES_NONE', target, tmove,
                          series, number, h[5], h[8], npl, nfoe, unlock, first_mon, first_event, len(events) - first_event,
                          ', '.join(map(str, turn_a)), ', '.join(map(str, turn_b))))
    hdr = ['// Generated by tools/pokemon_world/bw/b2_pokestar.py: Pokéstar Studios\' 41 movies (Pokémon Black 2\'s\n'
           '// a/2/6/9 scripts, a/2/7/2 casts, a/0/0/2 text). Included by src/bw_cmds_i.inc.\n\n'
           '#define B2STAR_MOVIES %d\n#define B2STAR_SERIES %d\n\n' % (MOVIES, len(SERIES)),
           '\n'.join('extern const u8 %s[];' % lab for lab in labels.values()), '\n\n',
           '// a line: the girl\'s version, the boy\'s\nstatic const u8 *const sB2StarText[][2] =\n{\n    { NULL, NULL },\n',
           ''.join(text_rows), '};\n\n',
           '// species, item, moves, level, nature, gender (0 male), ability slot, IVs, EVs (HP Atk Def Spe SpA SpD)\n'
           'static const struct B2StarMon sB2StarMons[] =\n{\n', ''.join(mons), '};\n\n',
           '// the line, the reply (sB2StarText), the opponents\' move slot from then on, points\n'
           'static const struct B2StarChoice sB2StarChoices[] =\n{\n', ''.join(choices), '};\n\n',
           'static const u16 sB2StarSeq[] =\n{\n', ''.join('    %d,\n' % x for x in seqs) or '    0,\n', '};\n\n',
           '// type (scene before which; 100 mission done; 101 the other endings; -1 any scene), the last choice\n'
           '// wanted (1-based, 0 any), condition, its argument, score, lines (sB2StarSeq), choices\n'
           'static const struct B2StarEvent sB2StarEvents[] =\n{\n', ''.join(events), '};\n\n',
           '// title, plot, mission, subtitle (girl, boy), co-star (girl, boy), role; the co-star\'s pictures\n'
           '// filming (girl, boy) and in the film; the film\'s picture species, the target, the target\'s move;\n'
           '// series, number in it, scenes, mission type, player\'s and foes\' counts, unlock, first cast member,\n'
           '// first event, events; the per-scene lines (two people)\n'
           'static const struct B2StarMovie sB2StarMovies[B2STAR_MOVIES] =\n{\n', ''.join(movies), '};\n\n',
           'static const u8 sB2StarSeriesFirst[B2STAR_SERIES] = { %s };\n' % ', '.join(str(s[0]) for s in SERIES),
           'static const u8 sB2StarSeriesCount[B2STAR_SERIES] = { %s };\n' % ', '.join(str(s[1]) for s in SERIES)]
    with open('src/data/b2_pokestar.h', 'w') as f:
        f.write(''.join(hdr))
    # the soundstage desk's and the theater's lines (a/0/0/3 files 513 and 514: Black 2's scripts 10815-10834
    # and 10865-10884), for our scripts: gB2StarDesk_<n>, gB2StarTheater_<n>
    story = rom.narc('a/0/0/3')
    for f, name in ((513, 'Desk'), (514, 'Theater')):
        for k, r in enumerate(I.decode_text(story[f])):
            codes = list(T.unpack9(r))
            i = 0
            while i < len(codes):
                if codes[i] == 0xF000 and i + 2 < len(codes):
                    code, n = codes[i + 1], codes[i + 2]
                    if n:
                        codes[i + 3] = 2 if code in (0x100, 0x101) else 0
                    i += 3 + n
                else:
                    i += 1
            body = scripts.to_script_string(codes, buffers=True).replace('{STR_VAR_3}', '{PLAYER}')
            asm.append('\t.global gB2Star%s_%d\ngB2Star%s_%d:\n\t.string "%s$"\n' % (name, k, name, k, body))
    with open('data/unova2_pokestar.s', 'w') as f:
        f.write(''.join(asm))
    print('pokestar: %d movies, %d cast members, %d events, %d choices, %d lines, %d strings, %d species, %d pictures'
          % (MOVIES, len(mons), len(events), len(choices), len(text_rows), len(labels), len(star_species), len(want)))


class Figure(J.Juniper):
    def __init__(self, fs):
        g = J.ncgr(J.dec(fs[2]))
        d = g['data']
        self.bm = bytearray(len(d) * 2)
        for i, v in enumerate(d):
            self.bm[2 * i], self.bm[2 * i + 1] = v & 15, v >> 4
        self.bw = 256 if g['tw'] == 0xFFFF else g['tw'] * 8
        self.pal = J.nclr(J.dec(fs[18]))[:16]
        self.cells = J.cells(J.dec(fs[4]))
        self.seqs = J.nanr(J.dec(fs[5]))
        self.poses = J.nmcr(J.dec(fs[6]))
        self.anims = J.nanr(J.dec(fs[7]))


def fit(img, size, pal):
    """size x size -> 64x64: crop to the figure (its feet stay at the bottom); shrink only when it's bigger.
    Returns the picture and the figure's size in it."""
    xs = [p % size for p in range(size * size) if img[p]]
    ys = [p // size for p in range(size * size) if img[p]]
    if not xs:
        return bytes(4096), (0, 0)
    x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1
    w, h = x1 - x0, y1 - y0
    if w <= 64 and h <= 64:
        out = bytearray(4096)
        ox, oy = (64 - w) // 2, 64 - h
        for y in range(h):
            for x in range(w):
                out[(oy + y) * 64 + ox + x] = img[(y0 + y) * size + x0 + x]
        return bytes(out), (w, h)
    side = max(w, h)
    cx = max(0, min(size - side, (x0 + x1 - side) // 2))
    cy = max(0, min(size - side, y1 - side))
    sub = bytearray(side * side)
    for y in range(side):
        for x in range(side):
            sx, sy = cx + x, cy + y
            sub[y * side + x] = img[sy * size + sx] if 0 <= sx < size and 0 <= sy < size else 0
    return T.scale_square(bytes(sub), side, pal), (64, 64)


def splice(path, tag, text, before, what):
    s = open(path, encoding='utf-8').read()
    begin = '    // BEGIN %s: Pokémon World, %s (generated by tools/pokemon_world/bw/b2_pokestar.py)\n' % (tag, what)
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


if __name__ == '__main__':
    main()
