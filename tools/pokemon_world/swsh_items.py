"""Pokémon World: Sword and Shield Ultimate Plus's own items, which the expansion doesn't have.

The owner's picks (2026-12-06): Galar's key items, the two carrots and the Origin Ball come over as
their own items; ones the expansion has a counterpart for are matched in swsh_data.py instead. Their
names, descriptions and icons are the hack's (gItems at HACK_ITEMS_PTR, 44 bytes each; its icon table
of (LZ77 4bpp 24x24, LZ77 palette) pairs, one per item id). They're added after the last item id
(include/constants/items.h, block GALAR_ITEMS, which ITEMS_COUNT follows), so no item ids move:
  src/data/items_galar.h                     their gItemsInfo entries (included in src/data/items.h)
  src/data/graphics/items_galar.h            their icons (included in src/data/graphics/items.h)
  include/items_galar_icons.h                the icons' declarations
  graphics/items/icons/galar/*.png
swsh_data.OurData reads src/data/items_galar.h, so the importer gives these by name.

Run from the repo: python3 tools/pokemon_world/swsh_items.py [ROM]
"""
import os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'bw'))
from import_swsh import Rom, Charmap          # noqa: E402
from swsh_data import HACK_ITEMS_PTR          # noqa: E402
import sprites                                # noqa: E402  (bw/sprites.py: png_indexed)
from items import wrap                        # noqa: E402  (bw/items.py: the bag's 3-line layout)

ROM = os.path.expanduser('~/ref/swsh_up/swsh_up.gba')
HACK_ICONS = 0x13C8100     # the hack's (CFRU's) item icon table: 750 (gfx, palette) pointer pairs
ICON_DIR = 'graphics/items/icons/galar'
# items whose icon is our own drawing, not the hack's (kept, never overwritten)
OWN_ICONS = {'ITEM_ORIGIN_BALL': 'graphics/items/icons/origin_ball.png'}   # supplied by the owner
FIRST_ID = 944             # after ITEM_BRIDGEMAIL_M = 943
# hack item id -> (our constant, our name: the hack's, written out where it had to cut it short, kind)
NEW = [
    (5, 'ITEM_ORIGIN_BALL', None, 'ball'),
    (48, 'ITEM_ROTOM_PHONE', None, 'key'),
] + [(121 + k, 'ITEM_LEAGUE_CARD_' + n.upper(), None, 'key') for k, n in enumerate(
    ['Hop', 'Milo', 'Nessa', 'Kabu', 'Bede', 'Bea', 'Allister', 'Marnie', 'Piers', 'Opal', 'Melony',
     'Gordie', 'Leon', 'Raihan'])] + [
    (274, 'ITEM_OLD_LETTER', None, 'key'),
    (279, 'ITEM_DIVE_GOGGLES', None, 'key'),
    (282, 'ITEM_SHADEROOT_CARROT', 'Shaderoot Carrot', 'key'),
    (283, 'ITEM_ICEROOT_CARROT', 'Iceroot Carrot', 'key'),
    (360, 'ITEM_ROTOM_BIKE', None, 'bike'),
    (361, 'ITEM_FLY_MAP', None, 'key'),
    (367, 'ITEM_ARMOR_PASS', None, 'key'),
    (368, 'ITEM_CROWN_PASS', None, 'key'),
    (731, 'ITEM_CUTTER', None, 'key'),
    (734, 'ITEM_QUICK_FLY', None, 'key'),
    # the hack's "Max Candy" gives or takes the Gigantamax Factor, which is Max Soup's job (the
    # expansion's Dynamax Candy raises the Dynamax Level instead); its icon is the hack's
    (72, 'ITEM_MAX_SOUP', 'Max Soup', 'soup'),
]
# our wording where the hack's doesn't fit the item
DESC = {'ITEM_MAX_SOUP': 'Gives a Pokémon the Gigantamax Factor, or takes it away.'}

# TMs for the moves the hack's TMs and HMs teach that ours have no TM for (swsh_data.py matches the
# rest by move), in the hack's order: TM118 onwards. Their ids go after the items above; their moves
# are listed in include/constants/tms_hms.h after Black's (TM93-117).
TMS = [  # (hack TM/HM, our move)
    ('TM43', 'MOVE_PLAY_ROUGH'), ('TM49', 'MOVE_LEECH_LIFE'), ('TM55', 'MOVE_LIQUIDATION'),
    ('TM100', 'MOVE_INFESTATION'), ('TM101', 'MOVE_POWER_UP_PUNCH'), ('TM102', 'MOVE_DAZZLING_GLEAM'),
    ('TM105', 'MOVE_BRUTAL_SWING'), ('TM106', 'MOVE_SMART_STRIKE'), ('TM118', 'MOVE_AURORA_VEIL'),
    ('TM120', 'MOVE_NATURE_POWER'), ('HM08', 'MOVE_ROCK_CLIMB'),
]
FIRST_TM = 118
# moves whose moves_info.h description depends on a config: ours (B_PREFERRED_ICE_WEATHER is BOTH)
TM_DESC = {'MOVE_AURORA_VEIL': 'Weakens all attacks if used in hail or snow.'}

KIND = {
    # the hack's Origin Ball is its Safari Ball slot renamed (item 5, ball 4) and catches like one
    'ball': ('        .price = 0,\n        .pocket = POCKET_POKE_BALLS,\n        .type = ITEM_USE_BAG_MENU,\n'
             '        .battleUsage = EFFECT_ITEM_THROW_BALL,\n        .secondaryId = BALL_SAFARI,\n'),
    'key': ('        .price = 0,\n        .importance = 1,\n        .pocket = POCKET_KEY_ITEMS,\n'
            '        .type = ITEM_USE_BAG_MENU,\n        .fieldUseFunc = ItemUseOutOfBattle_CannotUse,\n'),
    # Galar's bike: rides like ours (ITEM_BICYCLE)
    'bike': ('        .price = 0,\n        .importance = 1,\n        .pocket = POCKET_KEY_ITEMS,\n'
             '        .type = ITEM_USE_FIELD,\n        .fieldUseFunc = ItemUseOutOfBattle_Bike,\n'
             '        .secondaryId = STANDARD_BIKE,\n'),
    # used on a party Pokémon (src/party_menu.c ItemUseCB_MaxSoup)
    'soup': ('        .price = %(price)d,\n        .pocket = POCKET_ITEMS,\n        .type = ITEM_USE_PARTY_MENU,\n'
             '        .fieldUseFunc = ItemUseOutOfBattle_MaxSoup,\n'),
}


def move_descriptions():
    """MOVE_X -> its description from src/data/moves_info.h, as one line."""
    src = open('src/data/moves_info.h', encoding='utf-8').read()
    out = {}
    for m in re.finditer(r'\[(MOVE_\w+)\]\s*=\s*\{(.*?)\n    \}', src, re.S):
        # (BINDING_TURNS: B_BINDING_TURNS is GEN_LATEST, so "4 or 5")
        body = m.group(2).replace('"BINDING_TURNS"', '4 or 5')
        d = re.search(r'\.description\s*=\s*COMPOUND_STRING\(((?:\s*"[^"]*")+)\s*\)', body)
        if d:
            out[m.group(1)] = re.sub(r'\s+', ' ', ''.join(re.findall(r'"([^"]*)"', d.group(1))).replace('\\n', ' ')).strip()
    return out


def icon(r, i):
    """The hack's icon for item i -> (gfx pointer, 24x24 indices, 16-colour palette)."""
    g, p = r.ptr(HACK_ICONS + 8 * i), r.ptr(HACK_ICONS + 8 * i + 4)
    t, pal = r.lz77(g), r.lz77(p)
    idx = bytearray(24 * 24)
    for k in range(9):
        tx, ty = k % 3, k // 3
        for y in range(8):
            for x in range(8):
                b = t[k * 32 + y * 4 + x // 2]
                idx[(ty * 8 + y) * 24 + tx * 8 + x] = (b >> 4) if x & 1 else (b & 15)
    return g, bytes(idx), [struct.unpack_from('<H', pal, 2 * c)[0] for c in range(16)]


def main():
    r, cm = Rom(sys.argv[1] if len(sys.argv) > 1 else ROM), Charmap()
    items = r.ptr(HACK_ITEMS_PTR)
    os.makedirs(ICON_DIR, exist_ok=True)
    enum, data, gfx, ext = [], [], [], []
    for k, (i, const, name, kind) in enumerate(NEW):
        o = items + 44 * i
        hname = cm.decode(r, o, 14)[0]
        desc = cm.decode(r, r.ptr(o + 20), 300)[0]
        desc = re.sub(r'\s+', ' ', desc.replace('\\n', ' ')).strip().replace('‘', '’').replace('"', "'")
        desc = DESC.get(const, desc.replace('Ushifu', 'Urshifu'))
        price = struct.unpack_from('<H', r.b, o + 16)[0]
        base = const[len('ITEM_'):].lower()
        enum.append('    %s = %d,\n' % (const, FIRST_ID + k))
        g, idx, pal = icon(r, i)       # (the League Cards: one drawing, each card its own colours)
        path = OWN_ICONS.get(const) or '%s/%s.png' % (ICON_DIR, base)
        if const not in OWN_ICONS:
            sprites.png_indexed(path, 24, 24, [idx], pal)
        camel = ''.join(p.title() for p in base.split('_'))
        gfx.append('const u32 gItemIcon_%s_Galar[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                   'const u16 gItemIconPalette_%s_Galar[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
        ext.append('extern const u32 gItemIcon_%s_Galar[];\nextern const u16 gItemIconPalette_%s_Galar[];\n' % (camel, camel))
        data.append('    [%s] =\n    {\n        .name = ITEM_NAME("%s"),\n        .description = COMPOUND_STRING("%s"),\n%s'
                    '        .iconPic = gItemIcon_%s_Galar,\n        .iconPalette = gItemIconPalette_%s_Galar,\n    },\n'
                    % (const, name or hname, wrap(desc), KIND[kind] % {'price': price}, camel, camel))
    # the TMs: the TM icon of the move's type (as all TMs); the move's description; the hack's price
    descs = move_descriptions()
    tm_enum = []
    names = {cm.decode(r, items + 44 * i, 14)[0]: i for i in range(800)}
    for k, (hack_tm, move) in enumerate(TMS):
        n = FIRST_TM + k
        const = 'ITEM_TM%d' % n
        tm_enum.append('    %s = %d, // %s\n' % (const, FIRST_ID + len(NEW) + k, move))
        price = struct.unpack_from('<H', r.b, items + 44 * names[hack_tm] + 16)[0]
        data.append('    [%s] =\n    {\n        .name = ITEM_NAME("TM%d"),\n        .price = %d,\n'
                    '        .description = COMPOUND_STRING("%s"),\n        .importance = I_REUSABLE_TMS,\n'
                    '        .pocket = POCKET_TM_HM,\n        .type = ITEM_USE_PARTY_MENU,\n'
                    '        .fieldUseFunc = ItemUseOutOfBattle_TMHM,\n    },\n'
                    % (const, n, price or 3000, wrap(TM_DESC.get(move) or descs[move])))
    hdr = '// Generated by tools/pokemon_world/swsh_items.py - edit that script, not this file.\n'
    with open('src/data/items_galar.h', 'w', encoding='utf-8') as f:
        f.write(hdr + "// Sword and Shield Ultimate Plus's own items. Included inside gItemsInfo.\n" + ''.join(data))
    with open('src/data/graphics/items_galar.h', 'w', encoding='utf-8') as f:
        f.write(hdr + ''.join(gfx))
    with open('include/items_galar_icons.h', 'w', encoding='utf-8') as f:
        f.write(hdr + '#ifndef GUARD_ITEMS_GALAR_ICONS_H\n#define GUARD_ITEMS_GALAR_ICONS_H\n' + ''.join(ext) + '#endif\n')
    p = 'include/constants/items.h'
    s = open(p, encoding='utf-8').read()
    block = ("    // BEGIN GALAR_ITEMS: Pokémon World, Sword and Shield Ultimate Plus's own items (generated by tools/pokemon_world/swsh_items.py)\n"
             + ''.join(enum) + '    // END GALAR_ITEMS\n')
    if '// BEGIN GALAR_ITEMS' in s:
        a = s.index('    // BEGIN GALAR_ITEMS')
        b = s.index('    // END GALAR_ITEMS\n') + len('    // END GALAR_ITEMS\n')
        s = s[:a] + block + s[b:]
    else:
        a = s.index('\n    ITEMS_COUNT = ') + 1
        s = s[:a] + block + '\n' + s[a:]
    # the TM constants go with the other TMs: the TM list's enum (ITEM_TM_<move>) needs them first
    block = ("    // BEGIN GALAR_TMS: Pokémon World, TMs for Galar's moves we had none for (generated by tools/pokemon_world/swsh_items.py)\n"
             + ''.join(tm_enum) + '    // END GALAR_TMS\n')
    if '// BEGIN GALAR_TMS' in s:
        a = s.index('    // BEGIN GALAR_TMS')
        b = s.index('    // END GALAR_TMS\n') + len('    // END GALAR_TMS\n')
        s = s[:a] + block + s[b:]
    else:
        a = s.index('    ITEM_TM117 = 930,\n') + len('    ITEM_TM117 = 930,\n')
        s = s[:a] + block + s[a:]
    s = re.sub(r'ITEMS_COUNT = ITEM_TM\d+ \+ 1,', 'ITEMS_COUNT = ITEM_TM%d + 1,' % (FIRST_TM + len(TMS) - 1), s)
    open(p, 'w', encoding='utf-8').write(s)
    print('Galar items: %d added, and TM%d-%d' % (len(NEW), FIRST_TM, FIRST_TM + len(TMS) - 1))


if __name__ == '__main__':
    main()
