"""Pokémon World: data for the BW script interpreter (src/bw_script.c).

Pokémon Black's own event scripts run in Unova: the interpreter executes BW's bytecode and does
what it says with our engine (messages, movement, flags, items, battles, warps). This writes:
  data/unova/scripts/<n>.bin   BW's script files (a/0/5/7), the ones zones and global ranges use
  data/unova_bw.s              them, and all of BW's story text (a/0/0/3) in our character set
  src/data/bw_vm_tables.h      zones (script/text files), global script ranges, item/species/move
                               maps, which map holds which BW zone tile, NPC actor ids per map

Global script ids (2000+) are looked up in BW's own table (overlay 10, 46 entries of u16 first,
last, script file, 3, text file), found by searching the overlay for the 3000-4999 -> 863 entry.
"""

import os
import re
import struct

import ndspy.rom

import game
import scripts

GLOBAL_TABLE_MAGIC = struct.pack('<5H', 3000, 4999, 863, 3, 158)
# Black 2's: overlay 12 0x0216AF98, 60 ranges (trainers 3000-6999 file 1239, item balls 7000 file 1240,
# hidden items 8000 file 1241)
B2_GLOBAL_TABLE_MAGIC = struct.pack('<5H', 3000, 4999, 1239, 3, 208)
ITEM_NAMES = {'b1': 54, 'b2': 64}   # a/0/0/2: the item names
# (overlay 21 offset, item count) of Black's 26 shop lists, in Black's own order: the shop app's list
# pointers 0x021de1a8 (overlay 21 + 0x562a8) and counts 0x021d95de (u8 each), read by 0x021b38e0.
# Lists 0-5 are the Poke Mart counter's (shop id 255: 0x021d946c picks one by badge count), list
# n + 6 is shop id n (0-19) (0x021b38e0: id != 255 -> list id + 6).
SHOPS = [(0x51538, 2), (0x51686, 11), (0x516F8, 14), (0x51774, 17), (0x51796, 18), (0x517BA, 19),
         (0x515E4, 7), (0x51600, 8), (0x51662, 9), (0x5169C, 11), (0x515F2, 7), (0x516B2, 11), (0x51564, 4),
         (0x51546, 3), (0x516C8, 11), (0x51610, 8), (0x51620, 8), (0x51674, 9), (0x51630, 8), (0x51640, 8),
         (0x5154C, 4), (0x51650, 9), (0x51714, 16), (0x5153C, 2), (0x51734, 16), (0x51590, 6)]

# the Battle Subway's BP exchange (shop ids 253, 254): overlay 21 0x021de164 points at two lists of
# (u32 BW item, u32 BP price), (overlay 21 offset, count)
BP_SHOPS = [(0x51850, 10), (0x518A0, 38)]


def global_ranges(rom_path):
    rom = ndspy.rom.NintendoDSRom.fromFile(rom_path)
    b2 = game.is_b2()
    data = bytes(rom.loadArm9Overlays()[12 if b2 else 10].data)
    i = data.find(B2_GLOBAL_TABLE_MAGIC if b2 else GLOBAL_TABLE_MAGIC)
    if i < 0:
        raise SystemExit('global script table not found')
    files = (1200, 1300) if b2 else (800, 900)

    def ok(o):
        s, e, f, t3, tx = struct.unpack_from('<5H', data, o)
        return 1000 <= s <= e < 20000 and files[0] <= f < files[1] and t3 == 3
    while ok(i - 10):
        i -= 10
    out = []
    while ok(i):
        s, e, f, _, tx = struct.unpack_from('<5H', data, i)
        out.append((s, e, f, tx))
        i += 10
    return sorted(out)


def const_names(path, prefix):
    return set(re.findall(r'\b(%s[A-Z0-9_]+)\b' % prefix, open(path).read()))


ITEM_FIXES = {'PARLYZ_HEAL': 'PARALYZE_HEAL', 'THUNDERSTONE': 'THUNDER_STONE', 'BLACKGLASSES': 'BLACK_GLASSES',
              'BRIGHTPOWDER': 'BRIGHT_POWDER', 'DEEPSEASCALE': 'DEEP_SEA_SCALE', 'DEEPSEATOOTH': 'DEEP_SEA_TOOTH',
              'NEVERMELTICE': 'NEVER_MELT_ICE', 'SILVERPOWDER': 'SILVER_POWDER', 'TWISTEDSPOON': 'TWISTED_SPOON',
              'ENERGYPOWDER': 'ENERGY_POWDER', 'KINGS_ROCK': 'KINGS_ROCK', 'X_DEFEND': 'X_DEFENSE',
              'X_SPECIAL': 'X_SP_ATK', 'X_SP_DEF': 'X_SP_DEF', 'DOWSING_MCHN': 'DOWSING_MACHINE',
              'POKE_BALL': 'POKE_BALL', 'TM_V_PASS': 'TM_V_PASS',
              'TOWN_MAP': 'UNOVA_TOWN_MAP'}   # each region has its own Town Map (Kanto's is ITEM_TOWN_MAP)


def item_const(name, known):
    s = name.replace('é', 'e').replace('É', 'E').upper()
    s = re.sub(r"['.]", '', s)
    s = re.sub(r'[^A-Z0-9]+', '_', s).strip('_')
    s = ITEM_FIXES.get(s, s)
    c = 'ITEM_' + s
    c = TM_REMAP.get(c, c)
    return c if c in known else None


# Black's TMs and HMs by the move they teach. Black's TM -> move table is in its ARM9 (101 u16:
# TM01-92, HM01-06, TM93-95; found by its first four, Hone Claws, Dragon Claw, Psyshock, Calm Mind).
# Our TM/HM numbering is the game's own (include/constants/tms_hms.h), so a Black TM whose number
# teaches another move here becomes our TM/HM that teaches Black's move, where we have one
# (Black HM05 Waterfall -> our HM07...). Black's TMs for moves the Platinum list has no TM for are
# our TM93-117 (include/constants/tms_hms.h), so every Black TM now has one of ours.
TM_REMAP = {}
TM_FIRST_MOVES = (468, 337, 473, 347)
TM_LABELS = ['ITEM_TM%02d' % (i + 1) for i in range(92)] + ['ITEM_HM%02d' % (i + 1) for i in range(6)] +             ['ITEM_TM%02d' % i for i in (93, 94, 95)]


def our_tms():
    """ITEM_TMnn / ITEM_HMnn -> MOVE_ it teaches (include/constants/tms_hms.h order)."""
    src = open('include/constants/tms_hms.h').read()
    tm = re.findall(r'F\((\w+)\)', src.split('FOREACH_TM(F)')[1].split('#define')[0])
    hm = re.findall(r'F\((\w+)\)', src.split('FOREACH_HM(F)')[1].split('#define')[0])
    out = {'ITEM_TM%02d' % (i + 1): 'MOVE_' + m for i, m in enumerate(tm)}
    out.update({'ITEM_HM%02d' % (i + 1): 'MOVE_' + m for i, m in enumerate(hm)})
    return out


def black_tm_moves(rom):
    """[MOVE_ per TM_LABELS entry] from Black's ARM9."""
    import ndspy.codeCompression
    a9 = bytes(rom.rom.arm9)
    try:
        a9 = ndspy.codeCompression.decompress(a9)
    except Exception:
        pass
    off = a9.find(struct.pack('<4H', *TM_FIRST_MOVES))
    if off < 0:
        raise SystemExit('Black TM table not found')
    moves = {int(n): m for m, n in re.findall(r'^\s*(MOVE_\w+)\s*=\s*(\d+)\s*,', open('include/constants/moves.h').read(), re.M)}
    moves.setdefault(468, 'MOVE_HONE_CLAWS')   # moves.h has it as MOVES_COUNT_GEN4, not a number
    return [moves.get(v) for v in struct.unpack_from('<%dH' % len(TM_LABELS), a9, off)]


def load_tm_remap(rom):
    ours = our_tms()
    by_move = {}
    for c, m in ours.items():
        by_move.setdefault(m, c)
    TM_REMAP.clear()
    for label, move in zip(TM_LABELS, black_tm_moves(rom)):
        if ours.get(label) != move and move in by_move:
            TM_REMAP[label] = by_move[move]
    return TM_REMAP


XT_CALL_BASE = 191                      # CallXTransceiver n: a/0/0/2 file 191 + n
XT_CALL_FILES = range(192, 198)


def write(rom, rom_path, zones, maps, places, text_decoder, species_by_dex):
    ranges = global_ranges(rom_path)
    files = rom.narc('a/0/5/7')
    texts = rom.narc('a/0/0/3')
    used_scripts = set(z.scripts for z in zones) | set(z.init_scripts for z in zones) | {f for _, _, f, _ in ranges}
    used_texts = set(z.text for z in zones) | {t for _, _, _, t in ranges}
    b2 = game.is_b2()
    G = 'B2' if b2 else 'Bw'                  # symbol prefix: Black 2's sit next to Black's
    sdir = game.out_path('data/unova/scripts')
    os.makedirs(sdir, exist_ok=True)
    asm = ['@ Generated by tools/pokemon_world/import_bw.py (bw/vmdata.py): Pokémon %s\'s scripts and text.\n' % ('Black 2' if b2 else 'Black'),
           '\t.section .rodata\n', '\t.align 2\n']
    for n in sorted(used_scripts):
        if n >= len(files):
            continue
        with open('%s/%d.bin' % (sdir, n), 'wb') as f:
            f.write(files[n])
        asm.append('\t.global g%sScript_%d\ng%sScript_%d:\n\t.incbin "%s/%d.bin"\n\t.align 2\n' % (G, n, G, n, sdir, n))
    strings = 0
    for n in sorted(used_texts):
        if n >= len(texts):
            continue
        lines = text_decoder(texts[n])
        for k, codes in enumerate(lines):
            asm.append('g%sText_%d_%d:\n\t.string "%s$"\n' % (G, n, k, scripts.to_vm_string(codes)))
        asm.append('\t.align 2\n\t.global g%sTextTable_%d\ng%sTextTable_%d:\n' % (G, n, G, n))
        asm += ['\t.4byte g%sText_%d_%d\n' % (G, n, k) for k in range(len(lines))]
        asm.append('\t.global g%sTextCount_%d\ng%sTextCount_%d:\n\t.4byte %d\n' % (G, n, G, n, len(lines)))
        strings += len(lines)
    # the Xtransceiver's scripted calls (CallXTransceiver n): their lines are in the system text,
    # a/0/0/2 file 191 + n, one string per line of the call (Black: calls 1-6, Route 1 to Route 7)
    systext = rom.narc('a/0/0/2')
    calls = [] if b2 else XT_CALL_FILES       # Black 2's calls: not converted yet
    for n in calls:
        lines = text_decoder(systext[n])
        for k, codes in enumerate(lines):
            asm.append('gBwCallText_%d_%d:\n\t.string "%s$"\n' % (n, k, scripts.to_vm_string(codes)))
        asm.append('\t.align 2\n\t.global gBwCallTable_%d\ngBwCallTable_%d:\n' % (n, n))
        asm += ['\t.4byte gBwCallText_%d_%d\n' % (n, k) for k in range(len(lines))]
        asm.append('\t.global gBwCallCount_%d\ngBwCallCount_%d:\n\t.4byte %d\n' % (n, n, len(lines)))
    with open(game.out_path('data/unova_bw.s'), 'w', encoding='utf-8') as f:
        f.write(''.join(asm))

    # items: BW id -> our constant, by name (a/0/0/2 file 54; Black 2's 64)
    item_names = [scripts_plain(s) for s in text_decoder(rom.narc('a/0/0/2')[ITEM_NAMES[game.GAME]])]
    known_items = const_names('include/constants/items.h', 'ITEM_')
    items = [item_const(n, known_items) if n else None for n in item_names]
    missing = sorted({n for n, c in zip(item_names, items) if n and not c})

    c = ['// Generated by tools/pokemon_world/import_bw.py (bw/vmdata.py) - edit that script, not this file.\n',
         '// Tables for the BW script interpreter (src/bw_script.c).\n\n']
    for n in sorted(used_scripts):
        if n < len(files):
            c.append('extern const u8 gBwScript_%d[];\n' % n)
    for n in sorted(used_texts):
        if n < len(texts):
            c.append('extern const u8 *const gBwTextTable_%d[];\nextern const u32 gBwTextCount_%d;\n' % (n, n))
    for n in calls:
        c.append('extern const u8 *const gBwCallTable_%d[];\nextern const u32 gBwCallCount_%d;\n' % (n, n))
    c.append('\nstatic const struct BwScriptFile sBwScriptFiles[] =\n{\n')
    for n in sorted(used_scripts):
        if n < len(files):
            c.append('    [%d] = { gBwScript_%d, %d },\n' % (n, n, len(files[n])))
    c.append('};\n\nstatic const struct BwTextFile sBwTextFiles[] =\n{\n')
    for n in sorted(used_texts):
        if n < len(texts):
            c.append('    [%d] = { gBwTextTable_%d, &gBwTextCount_%d },\n' % (n, n, n))
    c.append('};\n\n// CallXTransceiver n -> the call\'s lines (a/0/0/2 file 191 + n)\nstatic const struct BwTextFile sBwCalls[] =\n{\n')
    for n in calls:
        c.append('    [%d] = { gBwCallTable_%d, &gBwCallCount_%d },\n' % (n - XT_CALL_BASE, n, n))
    c.append('};\n\nstatic const struct BwGlobalRange sBwGlobalRanges[] =\n{\n')
    for s, e, f, t in ranges:
        c.append('    { %d, %d, %d, %d },\n' % (s, e, f, t))
    c.append('};\n\n// BW zone -> its script file, text file\nstatic const struct BwZone sBwZones[] =\n{\n')
    for z in zones:
        c.append('    [%d] = { %d, %d },\n' % (z.id, z.scripts, z.text))
    c.append('};\n\n// the maps a BW zone is split into: zone, map, rectangle (in BW matrix tiles)\n'
             'static const struct BwZoneMap sBwZoneMaps[] =\n{\n')
    for gm in maps:
        x, y, w, h = gm.rect
        c.append('    { %d, %s, %d, %d, %d, %d },\n' % (gm.zone.id, gm.const, x * 32, y * 32, w * 32, h * 32))
    # field-data piece: Black's zone header +0x1E bit 13 (read by 0x02013c40, only from 0x0215e908, which
    # then sets field-move bits 4 and 6 - Fly and Teleport usable): one bit per zone id
    nz = max(z.id for z in zones) + 1
    fly = [0] * ((nz + 7) // 8)
    for z in zones:
        if z.fly:
            fly[z.id // 8] |= 1 << (z.id % 8)
    c.append('};\n\n// Black\'s fly-from flag (zone header +0x1E bit 13, 0x02013c40), one bit per zone id\n'
             'static const u8 sBwZoneFlyFrom[] = {%s' % ', '.join('0x%02X' % b for b in fly))
    # field-data piece: Black's weather calendar, a/0/9/7 (archive 97, opened by ov10 0x021647fc): file 1 is
    # u16 count + 68 x (u16 zone, u16 offset into file 0), file 0 one weather byte per day of the year
    # (0x021648cc: day = days of the months before (0x02171c20: 31, 29, 31, ...) + day - 1)
    wf = rom.narc('a/0/9/7')
    wcount = struct.unpack_from('<H', wf[1], 0)[0]
    c.append('};\n\n// Black\'s weather calendar (a/0/9/7): zone, offset of its 366 days in sBwWeatherDays\n'
             'static const u16 sBwWeatherZones[][2] = {%s};\n' % ', '.join(
                 '{%d, %d}' % struct.unpack_from('<HH', wf[1], 2 + 4 * k) for k in range(wcount)))
    c.append('static const u8 sBwWeatherDays[] = {%s' % ', '.join(str(b) for b in bytes(wf[0])))
    c.append('};\n\n// BW item id -> ours\nstatic const u16 sBwItems[] =\n{\n')
    for i, it in enumerate(items):
        if it:
            c.append('    [%d] = %s,\n' % (i, it))
    # shop lists: u16 item arrays in overlay 21, no count or end (SHOPS: Black's table order)
    # Black 2: its shop lists, BP exchange and Black City goods aren't found yet (empty here; the
    # interpreter falls back to Black's)
    ovl = bytes(ndspy.rom.NintendoDSRom.fromFile(rom_path).loadArm9Overlays()[21].data) if not b2 else b''
    flat, offs = [], [0]
    for off, n in ([] if b2 else SHOPS):
        for k in range(n):
            it = items[struct.unpack_from('<H', ovl, off + 2 * k)[0]] if off + 2 * k + 2 <= len(ovl) else None
            if it:
                flat.append(it)
        offs.append(len(flat))
    c.append('};\n\n// BW\'s shop lists (overlay 21), flattened: list n is sBwShops[sBwShopOffsets[n]..[n + 1]]\n'
             'static const u16 sBwShops[] =\n{\n')
    c += ['    %s,\n' % it for it in flat]
    c.append('};\n\nstatic const u16 sBwShopOffsets[] = {%s};\n' % ', '.join(str(o) for o in offs))
    bp, bp_prices, offs = [], [], [0]
    for off, n in ([] if b2 else BP_SHOPS):
        for k in range(n):
            bw, price = struct.unpack_from('<II', ovl, off + 8 * k)
            if bw < len(items) and items[bw]:
                bp.append(items[bw])
                bp_prices.append(str(price))
        offs.append(len(bp))
    # Black City's residents' goods: a/1/5/4 file per resident type (0-29, 48 bytes), u16 +40 item,
    # u16 +42 price (overlay 20 0x02186670 reads them for the market's stalls)
    goods = []
    for f in ([] if b2 else rom.narc('a/1/5/4')[:30]):
        bw, price = struct.unpack_from('<HH', f, 40) if len(f) >= 44 else (0, 0)
        goods.append('{%s, %d}' % ((items[bw] if bw < len(items) and items[bw] else 'ITEM_NONE'), price))
    c.append('\n// Black City\'s residents\' goods (a/1/5/4 per resident type: +40 item, +42 price)\n'
             'static const u16 sBwResidentGoods[][2] = {%s};\n' % ', '.join(goods))
    c.append('\n// the Battle Subway\'s BP exchange (overlay 21 0x021de164): list n (shop 253 + n) is\n'
             '// sBwBpShops[sBwBpShopOffsets[n]..[n + 1]], at sBwBpPrices\' Battle Points\n'
             'static const u16 sBwBpShops[] = {%s};\nstatic const u16 sBwBpPrices[] = {%s};\n'
             'static const u16 sBwBpShopOffsets[] = {%s};\n' % (
                 ', '.join(bp), ', '.join(bp_prices), ', '.join(map(str, offs))))
    c.append('\n// National Dex number -> species\nstatic const u16 sBwSpecies[] =\n{\n')
    for dex in sorted(species_by_dex):
        if dex <= 649:
            c.append('    [%d] = %s,\n' % (dex, species_by_dex[dex]))
    c.append('};\n\n// per map: BW NPC uid -> our object event local id\n')
    for gm in maps:
        if gm.actor_ids:
            c.append('static const u8 sBwActors_%s[][2] = {%s};\n' % (
                gm.name, ', '.join('{%d, %d}' % (u, l) for u, l in gm.actor_ids)))
    c.append('\nstatic const struct BwMapActors sBwMapActors[] =\n{\n')
    for gm in maps:
        if gm.actor_ids:
            c.append('    { %s, sBwActors_%s, %d },\n' % (gm.const, gm.name, len(gm.actor_ids)))
    c.append('};\n')
    with game.open_out('src/data/bw_vm_tables.h', 'w', encoding='utf-8') as f:
        f.write(''.join(c))
    print('BW scripts: %d files, %d text files (%d strings), %d global ranges; %d BW items have no match yet: %s'
          % (len(used_scripts), len(used_texts), strings, len(ranges), len(missing), ', '.join(missing[:60])))
    return missing


def scripts_plain(codes):
    s = ''
    for c in codes:
        if c == 0xFFFF:
            break
        if c < 0xD800 or c > 0xDFFF:
            s += chr(c) if c < 0xF000 else ''
    return s
