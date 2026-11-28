"""Pokémon World: data tables Pokémon Black's script commands read, for src/bw_script.c.

Writes
  src/data/bw_data_tables.h  - the trainer table (archive 209 file 0) of 0x1F3/0x1F6/0x1F7/0x1F8,
                               the item-price lists (archive 208) of 0x20E/0x20F/0x249/0x24A,
                               the easy-chat synonym groups (ARM9 0x0209F7C8) of 0x20C
  src/data/bw_trades.h       - Black's in-game trades (archive 165) for 0x1BE/0x1BF

Black's archive ids are its NARC paths' digits (archive 209 = a/2/0/9; script files 57 = a/0/5/7).
Every layout here is the one Black's own code reads; the addresses are in the comments written out.

Standalone: python3 tools/pokemon_world/bw/tables.py [ROM]   (import_bw.py also runs it)
"""

import os
import struct
import sys

import ndspy.codeCompression

TRAINER_TABLE_ROWS = 107          # 0x0215F608 searches 107 rows; 0x1F8 (0x0215F4F4) clears 107
ARC208_FILE_OF_TABLE = 0x021D99D0  # u8 per table parameter (0x021B716C, 0x021B70D8, 0x021B721C, 0x021B72CC)
ARC208_TABLES = 4                  # Black's scripts use tables 0..3; archive 208 has 4 files
WORD_GROUPS = 0x0209F7C8           # 13 x {u16 *words, s32 count} (0x020249B0)
WORD_GROUP_COUNT = 13
TRADE_NAMES = 35                   # a/0/0/2 file 35: trade nicknames and OT names (0x021cc070)


def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]


class Code:
    """Black's ARM9 and the overlays the script commands live in, by RAM address."""
    def __init__(self, ndsrom):
        a9 = bytes(ndsrom.arm9)
        try:
            a9 = ndspy.codeCompression.decompress(a9)
        except Exception:
            pass
        self.segs = [(ndsrom.arm9RamAddress, a9)]
        ovs = ndsrom.loadArm9Overlays()
        for k in (10, 21, 9):      # field scripts (10), field (21), their common code (9)
            self.segs.append((ovs[k].ramAddress, bytes(ovs[k].data)))

    def mem(self, addr, n):
        for base, d in self.segs:
            if base <= addr and addr + n <= base + len(d):
                return d[addr - base:addr - base + n]
        raise SystemExit('Black address 0x%08X not in ARM9 / overlays 10, 21, 9' % addr)


def c_string(s):
    return s.replace('\\', '\\\\').replace('"', '\\"')


def trainer_table(rom):
    """Archive 209 file 0 (0x1F4 loads it: 0x0215F2F0): rows {u16 key a, u16 key c, u16 object code,
    u16 trainer id}."""
    d = rom.narc('a/2/0/9')[0]
    if len(d) != 8 * TRAINER_TABLE_ROWS:
        raise SystemExit('archive 209 file 0: %d bytes, expected %d' % (len(d), 8 * TRAINER_TABLE_ROWS))
    return [struct.unpack_from('<4H', d, 8 * i) for i in range(TRAINER_TABLE_ROWS)]


def arc208(rom, code):
    """Archive 208: per file, rows {u32 item, u32 price}; table parameter t reads file 0x021D99D0[t]."""
    files = rom.narc('a/2/0/8')
    which = list(code.mem(ARC208_FILE_OF_TABLE, ARC208_TABLES))
    rows = []
    for f in files:
        rows.append([struct.unpack_from('<2I', f, 8 * i) for i in range(len(f) // 8)])
    if any(w >= len(files) for w in which):
        raise SystemExit('0x021D99D0 names a file archive 208 does not have: %s' % which)
    return which, rows


def word_groups(code):
    out = []
    for g in range(WORD_GROUP_COUNT):
        p, n = struct.unpack('<Ii', code.mem(WORD_GROUPS + 8 * g, 8))
        out.append(list(struct.unpack('<%dH' % n, code.mem(p, 2 * n))))
    return out


FISHING_ZONES = 0x021D98D0         # 6 x u16 zone ids (0x231: 0x021b51bc)
FISHING_ZONE_COUNT = 6
ENCOUNTER_RECORD = 232             # a/1/2/6: one record, or one per season (0x0215e2b8)


def fishing_picks(rom, code):
    """0x231 (0x021b51bc): per season (fieldsys+0x1C4), the species of the fishing slots (rate byte 5:
    5 slots at +0xC0) and special fishing slots (rate byte 6: 5 slots at +0xD4) of the encounter
    records (archive 126 = a/1/2/6, record of the zone header's +0x14, 0x0215e2b8) of six zones, in
    Black's order without repeats (0x021b5190); species = slot u16 & 0x7FF."""
    zones = struct.unpack('<%dH' % FISHING_ZONE_COUNT, code.mem(FISHING_ZONES, 2 * FISHING_ZONE_COUNT))
    headers, enc = rom.narc('a/0/1/2')[0], rom.narc('a/1/2/6')
    out = []
    for season in range(4):
        picks = []
        for z in zones:
            e = u16(headers, z * 0x30 + 0x14)
            if e == 0xFFFF or e >= len(enc) or len(enc[e]) // ENCOUNTER_RECORD not in (1, 4):
                continue
            rec = enc[e][(season if len(enc[e]) // ENCOUNTER_RECORD == 4 else 0) * ENCOUNTER_RECORD:][:ENCOUNTER_RECORD]
            for rate, base in ((5, 0xC0), (6, 0xD4)):
                if rec[rate]:
                    for k in range(5):
                        sp = u16(rec, base + 4 * k) & 0x7FF
                        if sp not in picks:
                            picks.append(sp)
        out.append(picks)
    return zones, out


def trades(rom, decode_text, text_plain):
    """Archive 165 (0x021cbfb0 loads record `trade`), 108 bytes; how Black builds the Pokémon from it
    (0x021cc098): +4 species, +8 form (param 111), +12 level, +16..+36 IVs (params 70-75: HP, Atk,
    Def, Speed, SpAtk, SpDef), +40 ability slot (0/1/2 -> personal 26/27/28 into param 10), +44 nature
    (param 112), +48 passed with OT id/species/form to Black's personality routine 0x0201862c, +52 OT
    id, +56..+72 contest stats (params 19-23), +76 held item (param 6), +80 OT gender (param 154),
    +88 language (param 12), +100 nickname / +104 OT name (a/0/0/2 file 35, params 115 / 141);
    0x1BF: +92 requested species (0x021cc060), +96 requested gender (0x021cc068; 2 = any). +0 is the
    record's own number, +84 isn't read by the builder."""
    names = [text_plain(s) for s in decode_text(rom.narc('a/0/0/2')[TRADE_NAMES])]
    out = []
    for i, d in enumerate(rom.narc('a/1/6/5')):
        w = struct.unpack('<27I', d[:108])
        out.append({'species': w[1], 'form': w[2], 'level': w[3], 'ivs': w[4:10], 'ability': w[10],
                    'nature': w[11], 'pid_arg': w[12], 'ot_id': w[13], 'contest': w[14:19], 'item': w[19],
                    'ot_gender': w[20], 'w84': w[21], 'language': w[22], 'req_species': w[23],
                    'req_gender': w[24], 'nickname': names[w[25]] if w[25] < len(names) else '',
                    'ot_name': names[w[26]] if w[26] < len(names) else ''})
    return out


def write(rom, decode_text, text_plain, item_of, species_of):
    code = Code(rom.rom)
    tt = trainer_table(rom)
    which, rows = arc208(rom, code)
    groups = word_groups(code)
    c = ['// Generated by tools/pokemon_world/bw/tables.py - edit that script, not this file.\n',
         '// Data tables Pokémon Black\'s script commands read (src/bw_script.c).\n\n']
    c.append('// Archive 209 file 0 (0x1F4 loads it, 0x0215F2F0): {key a, key c, object code, trainer id}.\n'
             '// 0x1F3/0x1F6 look a row up by (a, c) (0x0215F608), 0x1F7 indexes it, 0x1F8 clears every\n'
             '// row\'s trainer flag (0x58C + id).\n')
    c.append('#define BW_TRAINER_TABLE_COUNT %d\n' % len(tt))
    c.append('static const u16 sBwTrainerTable[BW_TRAINER_TABLE_COUNT][4] =\n{\n')
    c += ['    {%d, %d, %d, %d},\n' % r for r in tt]
    c.append('};\n\n')
    c.append('// Archive 208: {Black item id, price} lists; the scripts\' table t reads file sBwArc208File[t]\n'
             '// (u8 table 0x021D99D0). sBwArc208[file] = {first row, row count} of sBwArc208Rows.\n')
    c.append('static const u32 sBwArc208Rows[][2] =\n{\n')
    starts, k = [], 0
    for f, rs in enumerate(rows):
        starts.append((k, len(rs)))
        c.append('    // file %d\n' % f)
        c += ['    {%d, %d},\n' % r for r in rs]
        k += len(rs)
    c.append('};\n')
    c.append('static const u16 sBwArc208[][2] = {%s};\n' % ', '.join('{%d, %d}' % s for s in starts))
    c.append('static const u8 sBwArc208File[] = {%s};\n\n' % ', '.join(str(w) for w in which))
    c.append('// Easy-chat words that count as the same word (13 groups at 0x0209F7C8, read by 0x020249B0)\n')
    for g, ws in enumerate(groups):
        c.append('static const u16 sBwWordGroup%d[] = {%s};\n' % (g, ', '.join(str(w) for w in ws)))
    c.append('static const struct { const u16 *words; u8 count; } sBwWordGroups[] =\n{\n')
    c += ['    {sBwWordGroup%d, %d},\n' % (g, len(ws)) for g, ws in enumerate(groups)]
    c.append('};\n\n')
    fz, picks = fishing_picks(rom, code)
    c.append('// 0x231: per season, the species (national dex) that bite in the fishing and special fishing\n'
             '// slots of zones %s (a/1/2/6), in Black\'s order without repeats\n' % ', '.join(str(z) for z in fz))
    for s, p in enumerate(picks):
        c.append('static const u16 sBwFishingPicks%d[] = {%s};\n' % (s, ', '.join(str(x) for x in p) or '0'))
    c.append('static const struct { const u16 *species; u8 count; } sBwFishingPicks[4] =\n{\n')
    c += ['    {sBwFishingPicks%d, %d},\n' % (s, len(p)) for s, p in enumerate(picks)]
    c.append('};\n')
    with open('src/data/bw_data_tables.h', 'w', encoding='utf-8') as f:
        f.write(''.join(c))

    tr = trades(rom, decode_text, text_plain)
    t = ['// Generated by tools/pokemon_world/bw/tables.py - edit that script, not this file.\n',
         '// Pokémon Black\'s in-game trades: archive 165 (a/1/6/5), record n = FieldTrade n (0x1BE / 0x1BF).\n',
         '// Fields as Black\'s 0x021cc098 builds the Pokémon it gives (see tables.py for every offset).\n',
         '#ifndef GUARD_BW_TRADES_H\n#define GUARD_BW_TRADES_H\n\n',
         'struct BwTrade\n{\n'
         '    const u8 *nickname;      // +100 (a/0/0/2 file 35)\n'
         '    const u8 *otName;        // +104\n'
         '    u16 species;             // +4 / +8: the Pokémon you get, with its form\n'
         '    u16 bwSpecies;           // +4: Black\'s species number (national dex)\n'
         '    u8 form, level;          // +8, +12\n'
         '    u8 ivs[6];               // +16..+36: HP, Attack, Defense, Speed, Sp. Atk, Sp. Def\n'
         '    u8 abilitySlot;          // +40: 0 first ability, 1 second, 2 hidden\n'
         '    u8 nature;               // +44: Black\'s nature number (same order as ours)\n'
         '    u8 personalityArg;       // +48: given to Black\'s personality routine 0x0201862c (gender, unverified)\n'
         '    u8 otGender;             // +80: 0 male, 1 female\n'
         '    u8 language;             // +88: Black\'s language code (2 English)\n'
         '    u8 contest[5];           // +56..+72: Cool, Beauty, Cute, Smart, Tough\n'
         '    u32 otId;                // +52\n'
         '    u16 heldItem;            // +76 (ours; ITEM_NONE if Black\'s has no match)\n'
         '    u16 bwHeldItem;          // +76: Black\'s item id\n'
         '    u16 requestedSpecies;    // +92: what you have to give, as a national dex number (0x1BF compares that)\n'
         '    u8 requestedGender;      // +96: 0 male, 1 female, 2 any\n'
         '};\n\n'
         'static const struct BwTrade sBwTrades[] =\n{\n']
    for i, r in enumerate(tr):
        sp = species_of(r['species'], r['form']) or 'SPECIES_NONE'
        t.append('    [%d] =\n    {\n' % i)
        t.append('        .nickname = COMPOUND_STRING("%s"),\n' % c_string(r['nickname']))
        t.append('        .otName = COMPOUND_STRING("%s"),\n' % c_string(r['ot_name']))
        t.append('        .species = %s,\n        .bwSpecies = %d,\n' % (sp, r['species']))
        t.append('        .form = %d,\n        .level = %d,\n' % (r['form'], r['level']))
        t.append('        .ivs = {%s},\n' % ', '.join(str(v) for v in r['ivs']))
        t.append('        .abilitySlot = %d,\n        .nature = %d,\n        .personalityArg = %d,\n'
                 % (r['ability'], r['nature'], r['pid_arg']))
        t.append('        .otGender = %d,\n        .language = %d,\n' % (r['ot_gender'], r['language']))
        t.append('        .contest = {%s},\n' % ', '.join(str(v) for v in r['contest']))
        t.append('        .otId = %d,\n' % r['ot_id'])
        t.append('        .heldItem = %s,\n        .bwHeldItem = %d,\n' % (item_of(r['item']) or 'ITEM_NONE', r['item']))
        t.append('        .requestedSpecies = %d,\n        .requestedGender = %d,\n    },\n'
                 % (r['req_species'], r['req_gender']))
    t.append('};\n\n#endif // GUARD_BW_TRADES_H\n')
    with open('src/data/bw_trades.h', 'w', encoding='utf-8') as f:
        f.write(''.join(t))
    print('BW tables: trainer table %d rows, archive 208 %d files, %d word groups, %d trades'
          % (len(tt), len(rows), len(groups), len(tr)))


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    sys.path.insert(0, os.path.dirname(here))
    sys.path.insert(0, os.path.expanduser('~/pylib'))
    os.chdir(os.path.abspath(os.path.join(here, '..', '..', '..')))
    import import_bw as I
    import encounters
    import vmdata
    rom = I.Rom(sys.argv[1] if len(sys.argv) > 1 else
                '/mnt/d/Games/DS Files/roms/nds/Pokemon - Black Version (USA, Europe) (NDSi Enhanced).nds')
    item_names = [vmdata.scripts_plain(s) for s in I.decode_text(rom.narc('a/0/0/2')[54])]
    known = vmdata.const_names('include/constants/items.h', 'ITEM_')
    dex = encounters.species_names()

    def item_of(bw):
        return vmdata.item_const(item_names[bw], known) if 0 < bw < len(item_names) and item_names[bw] else None

    def species_of(n, form):
        if n in encounters.FORMS and form < len(encounters.FORMS[n]):
            return encounters.FORMS[n][form]
        return dex.get(n)
    write(rom, I.decode_text, I.text_plain, item_of, species_of)


if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    main()
