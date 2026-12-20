"""Pokémon World: Pokémon Black's wild encounter tables (a/1/2/6) -> src/data/wild_encounters.json
and src/data/bw_wild.h.

A table file is one 232-byte block used all year, or four (spring, summer, autumn, winter).
A block: 7 rate bytes (grass, dark grass, shaking grass, surf, rippling surf, fishing, rippling
fishing), byte 7, then 12 + 12 + 12 + 5 + 5 + 5 + 5 slots of 4 bytes: u16 species (bits 0-10 =
National Dex number, 11-15 = form), u8 min level, u8 max level. (Universal Pokémon Randomizer's
Gen5RomHandler; PokeFinder's BW tables.) Black loads the season's block into its encounter work
(ov10 0x0215e2b8, from 0x0216239a's handle on archive 126) and sets bit 7 of byte 7 ("loaded");
bits 0-6 of byte 7 are the table's phenomenon class (ov21 0x021aa7dc, below).

What Black does with them (ov21, read from its code; src/wild_encounter.c's "Black's encounters"
section does the same for Unova):
- each step on the grid (0x0218b208 -> 0x021a9f40): the tile's attribute (u16 behaviour, u16
  flags) gives the method (0x021aa35c): no encounter unless flag 4; flag 2 (water): surf (3);
  behaviour 6, 7, 9 or 0x22: dark grass (1, 0x021ab29c); else grass (0). Behaviour 8 or 9 adds 10
  to the rate (0x021ab140). Rate = the method's byte (+10), 0 = none (0x021aa3e0); modified by
  0x021a94b0 (Illuminate, Arena Trap, No Guard x2; Stench, White Smoke, Quick Feet, Sand Veil in a
  sandstorm, Snow Cloak in snow /2; the lead holding Cleanse Tag or Pure Incense: rate x 2 / 3 of the
  unmodified rate; capped at 100). 0x021aa3fc: a step counter (0x021aa728) that restarts after each
  wild battle (0x021aa6f8): 0 -> none, 1 -> rate 1; then an encounter if rand(65535) / 656 <= rate.
- slots: 0x021a9de0 (grass kinds: 20 20 10 10 10 10 5 5 4 4 1 1), 0x021a9e64 (surf: 60 30 5 4 1),
  0x021a9e98 (fishing: 40 40 15 4 1), each from rand(65535) / 656; level = min + that % (max-min+1)
  (0x021a9b00). Dark grass: a double battle with 40% (0x021a9350) when two Pokémon can fight.
- fishing (0x021aa180): one rod; bite if rand / 656 <= the fishing rate (x2 with Suction Cups or
  Sticky Hold); on a rippling spot always, from the rippling-fishing slots.
- phenomena (0x021aa80c each step, after the first badge, on the grid, none showing): a counter
  reaches the class's steps (table 0x021d8e70: class 0 and 1: 20 steps, 10%; class 2: 5 steps,
  15%), then rand(1000) < 10 x chance places one on a random eligible tile (0x021ab504) within -5..+5
  tiles (class 2) or one random half of that square (others; table 0x021d8e76), inside the player's
  32 x 32 block, on no one; else the counter restarts. Eligible: behaviour 4, 5, 0x21, 8 (shaking
  grass), 0x0a (dust cloud), 0x3d, 0x3f, 0x43 (rippling water) with flag 4, and 0x20 (bridge
  shadow). Stepping on it (0x021aa944): a dust cloud gives an item 60% of the time, a shadow 80%
  (0x021ab018 / 0x021ab070, script 10133), else a battle from the special slots (method 2, or 4
  on water), without the rate check or Repel.
"""

import json
import re
import struct

import game

BLOCK = 232
COUNTS = [12, 12, 12, 5, 5, 5, 5]
# forms BW's tables use (National Dex number -> species constant per form)
FORMS = {550: ['SPECIES_BASCULIN_RED_STRIPED', 'SPECIES_BASCULIN_BLUE_STRIPED'],
         585: ['SPECIES_DEERLING_SPRING', 'SPECIES_DEERLING_SUMMER', 'SPECIES_DEERLING_AUTUMN', 'SPECIES_DEERLING_WINTER'],
         586: ['SPECIES_SAWSBUCK_SPRING', 'SPECIES_SAWSBUCK_SUMMER', 'SPECIES_SAWSBUCK_AUTUMN', 'SPECIES_SAWSBUCK_WINTER']}

# Black's tile classes, kept in our map grids as metatile ids of the invisible Unova tileset
# (import_bw.py METATILES + these): (behaviour of ours, class, rate bonus, phenomenon kind)
NONE, LAND, DARK, WATER = 0, 1, 2, 3
NO_KIND = 8
EXTRA_METATILES = [
    ('MB_TALL_GRASS', LAND, 0, 0),         # behaviour 4: grass, shaking grass
    ('MB_LONG_GRASS', LAND, 0, 1),         # 5
    ('MB_TALL_GRASS', LAND, 0, 2),         # 0x21
    ('MB_TALL_GRASS', LAND, 10, 3),        # 8: rate +10
    ('MB_CAVE', LAND, 0, 4),               # 0x0a with flag 4 (cave floor): dust clouds
    ('MB_TALL_GRASS', DARK, 0, NO_KIND),   # 6, 0x22: dark grass
    ('MB_LONG_GRASS', DARK, 0, NO_KIND),   # 7
    ('MB_LONG_GRASS', DARK, 10, NO_KIND),  # 9: dark grass, rate +10
    ('MB_DEEP_WATER', WATER, 0, 5),        # 0x3d with flag 4: rippling water
    ('MB_DEEP_WATER', WATER, 0, 6),        # 0x3f, 0x43 with flag 4
    ('MB_DEEP_WATER', NONE, 0, NO_KIND),   # water without flag 4: no encounters
    ('MB_NORMAL', NONE, 0, 7),             # 0x20: bridge (shadows)
    ('MB_CAVE', LAND, 0, NO_KIND),         # other ground with wild Pokémon and no grass to show (sand, swamps...)
]
DEFAULT_CLASS = {'MB_TALL_GRASS': LAND, 'MB_LONG_GRASS': LAND, 'MB_DEEP_WATER': WATER}


def tile_class(beh, flags):
    """(class, bonus, kind) of a Black tile, as 0x021aa35c and 0x021ab504 read it."""
    kind = NO_KIND
    if beh == 0x20:
        kind = 7
    elif flags & 4:
        kind = {4: 0, 5: 1, 0x21: 2, 8: 3, 0x0a: 4, 0x3d: 5, 0x3f: 6, 0x43: 6}.get(beh, NO_KIND)
    if beh == 0xFF or not flags & 4:
        cls = NONE
    elif flags & 2:
        cls = WATER
    else:
        cls = DARK if beh in (6, 7, 9, 0x22) else LAND
    return cls, (10 if beh in (8, 9) and cls != WATER else 0), kind


def metatile_for(base_index, base_name, n_base, beh, flags):
    """The metatile id for a tile whose behaviour import_bw.py chose (base_index / base_name):
    the same one when it already means Black's class, else one of EXTRA_METATILES."""
    cls, bonus, kind = tile_class(beh, flags)
    if (cls, bonus, kind) == (DEFAULT_CLASS.get(base_name, NONE), 0, NO_KIND):
        return base_index
    if base_name == 'MB_NORMAL' and cls == LAND:
        base_name = 'MB_CAVE'
    key = (base_name, cls, bonus, kind)
    if key not in EXTRA_METATILES:
        if cls == NONE and kind == NO_KIND:
            return base_index       # an interaction / jump tile etc. without encounters
        raise ValueError('no Unova metatile for Black tile %#x/%#x (%s)' % (beh, flags, key))
    return n_base + EXTRA_METATILES.index(key)


def species_names():
    """National Dex number -> SPECIES_ constant (base forms), from include/constants/species.h."""
    out = {}
    for name, num in re.findall(r'^\s*(SPECIES_\w+)\s*=\s*(\d+)\s*,', open('include/constants/species.h').read(), re.M):
        out.setdefault(int(num), name)
    return out


def parse(data):
    """[(rates[7], slots[7][n] of (dex, form, min, max))] per season block."""
    blocks = []
    for b in range(len(data) // BLOCK):
        d = data[b * BLOCK:(b + 1) * BLOCK]
        rates = list(d[:7])
        o, groups = 8, []
        for n in COUNTS:
            g = []
            for _ in range(n):
                sp, lo, hi = struct.unpack_from('<HBB', d, o)
                g.append((sp & 0x7FF, sp >> 11, lo, hi))
                o += 4
            groups.append(g)
        blocks.append((rates, groups))
    return blocks


def phenomenon_class(data, block):
    """Byte 7 of a season block, bits 0-6 (0x021aa7dc: classes above 2 count as 0)."""
    c = data[block * BLOCK + 7] & 0x7F
    return c if c <= 2 else 0


HEADER = 'src/data/bw_wild.h'


def write(rom, maps, label_of, base_metatiles=None):
    """maps: [(map const, zone)]; label_of(map const) -> base label. base_metatiles: import_bw.py's
    METATILES (the metatile ids before EXTRA_METATILES)."""
    names = species_names()

    def species(dex, form):
        sp = FORMS.get(dex, [None])[form] if dex in FORMS and form < len(FORMS[dex]) else names.get(dex)
        return sp or 'SPECIES_NONE'

    def mon(dex, form, lo, hi):
        return {'min_level': lo, 'max_level': max(lo, hi), 'species': species(dex, form)}

    path = 'src/data/wild_encounters.json'
    data = json.load(open(path, encoding='utf-8'))
    group = next(g for g in data['wild_encounter_groups'] if g['label'] == 'gWildMonHeaders')
    own = 'MAP_UNOVA2_' if game.is_b2() else 'MAP_UNOVA_'     # each game replaces only its own maps' tables
    group['encounters'] = [e for e in group['encounters'] if not e['map'].startswith(own)]
    files = rom.narc('a/1/2/6')
    count = 0
    tables = []      # (map const, season or 0xFF, class, rates, groups)
    for const, zone in maps:
        if zone.encounters is None or zone.encounters >= len(files):
            continue
        blocks = parse(files[zone.encounters])
        if not blocks:
            continue
        for season, (rates, groups) in enumerate(blocks):
            tables.append((const, season if len(blocks) > 1 else 0xFF,
                           phenomenon_class(files[zone.encounters], season), rates, groups))
            # our engine's own view (Sweet Scent, the Pokédex's area map, DexNav...): grass, surfing
            # and fishing with Black's rate bytes; Unova's steps, fishing and phenomena use bw_wild.h
            e = {'map': const, 'base_label': label_of(const) + ('_S%d' % season if len(blocks) > 1 else '')}
            if rates[0] and any(s[0] for s in groups[0]):
                e['land_mons'] = {'encounter_rate': rates[0], 'mons': [mon(*s) for s in groups[0]]}
            if rates[3] and any(s[0] for s in groups[3]):
                e['water_mons'] = {'encounter_rate': rates[3], 'mons': [mon(*s) for s in groups[3]]}
            if rates[5] and any(s[0] for s in groups[5]):
                f = [mon(*s) for s in groups[5]]
                # our three rods' slot layout (2 + 3 + 5): Black's one rod is our Super Rod's 5 slots
                # (in Unova every rod fishes them, src/wild_encounter.c)
                e['fishing_mons'] = {'encounter_rate': rates[5], 'mons': f[:2] + f[:3] + f}
            if len(e) > 2:
                group['encounters'].append(e)
                count += 1
            elif len(blocks) > 1:
                group['encounters'].append(e)        # keep the four seasons together even if one is empty
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(data, f, indent=2, ensure_ascii=False)
        f.write('\n')
    write_header(tables, species, base_metatiles)
    return count


def write_header(tables, species, base_metatiles):
    if base_metatiles is None:
        import import_bw
        base_metatiles = import_bw.BASE_METATILES
    if game.is_b2():
        # Black 2's tables (same format) for later Unova's maps; the tile classes are the shared
        # Unova tileset's (bw_wild.h's sBwMetatileClass)
        out = ['// Generated by tools/pokemon_world/bw/encounters.py from Pokémon Black 2\'s a/1/2/7: later Unova\'s\n'
               '// wild encounter tables (struct BwWildTable, src/data/bw_wild.h). Do not edit.\n\n'
               'static const struct BwWildTable sB2WildTables[] =\n{\n']
        for const, season, cls, rates, groups in tables:
            slots = ', '.join('{%s, %d, %d}' % (species(dex, form) if dex else 'SPECIES_NONE', lo, hi)
                              for g in groups for (dex, form, lo, hi) in g)
            out.append('    {%s, 0x%02X, %d, {%s},\n        {%s}},\n' % (const, season, cls, ', '.join(map(str, rates)), slots))
        out.append('};\n')
        with open('src/data/b2_wild.h', 'w', encoding='utf-8') as f:
            f.write(''.join(out))
        return
    out = ['// Generated by tools/pokemon_world/bw/encounters.py from Pokémon Black\'s a/1/2/6: Unova\'s wild\n'
           '// encounter tables as Black keeps them (src/wild_encounter.c, "Black\'s encounters"). Do not edit.\n\n',
           'struct BwWildSlot { u16 species; u8 minLevel, maxLevel; };\n',
           'struct BwWildTable\n{\n    u16 map;              // MAP_UNOVA_...\n'
           '    u8 season;            // 0..3, 0xFF: all year\n'
           '    u8 phenomenonClass;   // byte 7 bits 0-6 (0x021aa7dc)\n'
           '    u8 rates[7];          // grass, dark grass, special grass, surf, special surf, fishing, special fishing\n'
           '    struct BwWildSlot slots[56];   // 12 + 12 + 12 + 5 + 5 + 5 + 5\n};\n\n',
           'static const struct BwWildTable sBwWildTables[] =\n{\n']
    for const, season, cls, rates, groups in tables:
        slots = ', '.join('{%s, %d, %d}' % (species(dex, form) if dex else 'SPECIES_NONE', lo, hi)
                          for g in groups for (dex, form, lo, hi) in g)
        out.append('    {%s, 0x%02X, %d, {%s},\n        {%s}},\n' % (const, season, cls, ', '.join(map(str, rates)), slots))
    out.append('};\n\n')
    # metatile id -> Black's tile class: class | bonus (+10) << 2 | phenomenon kind << 4
    out.append('// Unova tileset metatile id -> Black tile: class (0 none, 1 grass, 2 dark grass, 3 water) | rate +10 << 2\n'
               '// | phenomenon kind (0-3 shaking grass, 4 dust cloud, 5-6 rippling water, 7 bridge shadow, 8 none) << 4\n'
               '#define BW_TILE_CLASS(t) ((t) & 3)\n#define BW_TILE_BONUS(t) (((t) >> 2) & 1 ? 10 : 0)\n'
               '#define BW_TILE_KIND(t)  ((t) >> 4)\n#define BW_TILE_NO_KIND %d\n' % NO_KIND)
    vals = [DEFAULT_CLASS.get(n, NONE) | NO_KIND << 4 for n in base_metatiles]
    vals += [c | (1 << 2 if b else 0) | k << 4 for (_, c, b, k) in EXTRA_METATILES]
    out.append('static const u8 sBwMetatileClass[] = {%s};\n' % ', '.join('0x%02X' % v for v in vals))
    with open(HEADER, 'w', encoding='utf-8') as f:
        f.write(''.join(out))
