"""Pokémon World: Pokémon Black's own key items, which the expansion doesn't have.

Their names and descriptions are Black's (a/0/0/2 files 54 and 53); their icons are Black's
(a/0/2/5: NCGR + NCLR pairs, 32x32 - the drawing is cropped to our 24x24). They're added after
ITEM_HM09 (include/constants/items.h, block UNOVA_ITEMS), so no item ids move:
  src/data/items_unova.h                     their gItemsInfo entries (included in src/data/items.h)
  src/data/graphics/items_unova.h            their icons (included in src/data/graphics/items.h)
  include/items_unova_icons.h                the icons' declarations
  graphics/items/icons/unova/*.png
Returns {BW item id: ITEM_ constant} for the BW script interpreter's item table.
"""

import os
import re
import struct

import sprites

ICON_DIR = 'graphics/items/icons/unova'
# BW item id -> (our constant, icon NCGR file in a/0/2/5: Black's icon table, arm9 0x0209f534 - (626 - id) * 4);
# the Xtransceiver has a second id (her colour)
NEW = [
    (574, 'ITEM_LIBERTY_PASS', 965), (575, 'ITEM_PASS_ORB', 827), (578, 'ITEM_PROP_CASE', 817),
    (579, 'ITEM_DRAGON_SKULL', 819), (616, 'ITEM_LIGHT_STONE', 821), (617, 'ITEM_DARK_STONE', 823),
    (621, 'ITEM_XTRANSCEIVER', 825), (623, 'ITEM_GRAM_1', 829), (624, 'ITEM_GRAM_2', 829),
    (625, 'ITEM_GRAM_3', 829),
]
ALIASES = {626: 'ITEM_XTRANSCEIVER'}
FIRST_ID = 899         # after ITEM_HM09 = 898
# more of Black's items, after everything else (ITEM_TM117 = 930): block UNOVA_ITEMS_2, which ITEMS_COUNT follows
NEW_2 = [
    (533, 'ITEM_LOCK_CAPSULE', 791),
    # Black's mail (Unova's shops sell it): written on Emerald's stationery (STATIONERY), as the
    # owner chose; include/mail.h IS_ITEM_MAIL and src/mail_data.c ItemIsMail take the whole range.
    (137, 'ITEM_GREET_MAIL', 793), (138, 'ITEM_FAVORED_MAIL', 795), (139, 'ITEM_RSVP_MAIL', 797),
    (140, 'ITEM_THANKS_MAIL', 799), (141, 'ITEM_INQUIRY_MAIL', 801), (142, 'ITEM_LIKE_MAIL', 803),
    (143, 'ITEM_REPLY_MAIL', 805), (144, 'ITEM_BRIDGEMAIL_S', 807), (145, 'ITEM_BRIDGEMAIL_D', 809),
    (146, 'ITEM_BRIDGEMAIL_T', 811), (147, 'ITEM_BRIDGEMAIL_V', 813), (148, 'ITEM_BRIDGEMAIL_M', 815),
]
MAIL = range(137, 149)
# Black's mail -> the Emerald mail whose stationery it is written on (.secondaryId, src/mail.c mailType)
STATIONERY = {
    'ITEM_GREET_MAIL': 'ORANGE', 'ITEM_FAVORED_MAIL': 'GLITTER', 'ITEM_RSVP_MAIL': 'RETRO',
    'ITEM_THANKS_MAIL': 'TROPIC', 'ITEM_INQUIRY_MAIL': 'MECH', 'ITEM_LIKE_MAIL': 'BEAD',
    'ITEM_REPLY_MAIL': 'WOOD', 'ITEM_BRIDGEMAIL_S': 'WAVE', 'ITEM_BRIDGEMAIL_D': 'SHADOW',
    'ITEM_BRIDGEMAIL_T': 'FAB', 'ITEM_BRIDGEMAIL_V': 'DREAM', 'ITEM_BRIDGEMAIL_M': 'HARBOR',
}
FIRST_ID_2 = 931


def u16(b, o): return struct.unpack_from('<H', b, o)[0]


def icon(files, n, pal=None):
    """32x32 NCGR n with the next NCLR (or NCLR `pal`) -> (24x24 indices, palette)."""
    g = files[n]
    off = struct.unpack_from('<I', g, 16 + 28)[0]
    pd = g[16 + 8 + off:]
    idx = bytearray(32 * 32)
    for t in range(16):
        tx, ty = t % 4, t // 4
        for y in range(8):
            for x in range(8):
                b = pd[t * 32 + y * 4 + x // 2]
                idx[(ty * 8 + y) * 32 + tx * 8 + x] = (b >> 4) if x & 1 else (b & 15)
    j = n + 1 if pal is None else pal
    while not files[j].startswith(b'RLCN'):
        j += 1
    pal = [u16(files[j], 16 + 0x18 + 2 * c) for c in range(16)]
    # crop to 24x24 around the drawing
    xs = [i % 32 for i in range(1024) if idx[i]] or [12]
    ys = [i // 32 for i in range(1024) if idx[i]] or [12]
    cx = max(0, min(8, (min(xs) + max(xs) + 1) // 2 - 12))
    cy = max(0, min(8, (min(ys) + max(ys) + 1) // 2 - 12))
    out = bytes(idx[(cy + y) * 32 + cx + x] for y in range(24) for x in range(24))
    return out, pal


_WIDTHS = None


def text_width(s):
    """Pixels the text takes in FONT_NORMAL (src/fonts.c gFontNormalLatinGlyphWidths, charmap.txt)."""
    global _WIDTHS
    if _WIDTHS is None:
        src = open('src/fonts.c', encoding='utf-8').read()
        body = src[src.index('gFontNormalLatinGlyphWidths[] = {'):]
        widths = [int(x) for x in re.findall(r'\d+', body[body.index('{'):body.index('}')])]
        _WIDTHS = {}
        for line in open('charmap.txt', encoding='utf-8'):
            m = re.match(r"'(.)'\s*=\s*([0-9A-F]{2})\s*$", line.split('@')[0].strip())
            if m and m.group(1) not in _WIDTHS:
                _WIDTHS[m.group(1)] = widths[int(m.group(2), 16)]
    return sum(_WIDTHS.get(c, 6) for c in s)


def wrap(text, width=109, lines=3):
    """Black's description in the bag's 3 lines (WIN_DESCRIPTION: 14 tiles, text at x 3 - so `width`
    pixels): its first sentences, as many as fit; if even the first doesn't, as much of it as fits
    and an ellipsis."""
    def lay(t):
        out, cur = [], ''
        for w in t.split():
            if cur and text_width(cur + ' ' + w) > width:
                out.append(cur)
                cur = w
            else:
                cur = (cur + ' ' + w).strip()
        return out + [cur] if cur else out
    sentences = re.split(r'(?<=[.!?])\s+', text.strip())
    for k in range(len(sentences), 0, -1):
        out = lay(' '.join(sentences[:k]))
        if len(out) <= lines:
            return '\\n'.join(out)
    out = lay(sentences[0])[:lines]
    while text_width(out[-1] + '…') > width:
        out[-1] = out[-1].rsplit(' ', 1)[0]
    out[-1] = out[-1].rstrip('.,;:') + '…'
    return '\\n'.join(out)


def write(rom, decode_text, plain):
    names = [plain(s) for s in decode_text(rom.narc('a/0/0/2')[54])]
    descs = [plain(s).replace('\n', ' ') for s in decode_text(rom.narc('a/0/0/2')[53])]
    files = rom.narc('a/0/2/5')
    os.makedirs(ICON_DIR, exist_ok=True)
    enum, data, gfx, ext = [], [], [], []
    consts = {}
    seen = set()
    enum2 = []
    for k, (bw, const, ncgr) in enumerate(NEW + NEW_2):
        consts[bw] = const
        base = const[len('ITEM_'):].lower()
        camel = ''.join(p.title() for p in base.split('_'))
        if k < len(NEW):
            enum.append('    %s = %d,\n' % (const, FIRST_ID + k))
        else:
            enum2.append('    %s = %d,\n' % (const, FIRST_ID_2 + k - len(NEW)))
        if ncgr not in seen:
            seen.add(ncgr)
            idx, pal = icon(files, ncgr)
            sprites.png_indexed('%s/%s.png' % (ICON_DIR, base), 24, 24, [idx], pal)
        icon_name = {829: 'gram_1'}.get(ncgr, base)
        icon_camel = ''.join(p.title() for p in icon_name.split('_'))
        if icon_name == base:
            path = '%s/%s.png' % (ICON_DIR, base)
            gfx.append('const u32 gItemIcon_%s_Bw[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                       'const u16 gItemIconPalette_%s_Bw[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
            ext.append('extern const u32 gItemIcon_%s_Bw[];\nextern const u16 gItemIconPalette_%s_Bw[];\n' % (camel, camel))
        desc = re.sub(r'\s+', ' ', descs[bw]).strip().replace('"', "'")
        if bw in MAIL:
            # mail: Black's price (a/0/2/4 +0, x 10), the Items pocket, Emerald's stationery
            price = u16(rom.narc('a/0/2/4')[bw], 0) * 10
            kind = ('        .price = %d,\n        .description = COMPOUND_STRING("%s"),\n'
                    '        .pocket = POCKET_ITEMS,\n        .sortType = ITEM_TYPE_MAIL,\n'
                    '        .type = ITEM_USE_MAIL,\n        .fieldUseFunc = ItemUseOutOfBattle_Mail,\n'
                    '        .secondaryId = ITEM_TO_MAIL(ITEM_%s_MAIL),\n'
                    % (price, wrap(desc), STATIONERY[const]))
        else:
            kind = ('        .price = 0,\n        .description = COMPOUND_STRING("%s"),\n        .importance = 1,\n'
                    '        .pocket = POCKET_KEY_ITEMS,\n'
                    '        .type = ITEM_USE_BAG_MENU,\n        .fieldUseFunc = ItemUseOutOfBattle_CannotUse,\n'
                    % wrap(desc))
        data.append('    [%s] =\n    {\n        .name = ITEM_NAME("%s"),\n%s'
                    '        .iconPic = gItemIcon_%s_Bw,\n        .iconPalette = gItemIconPalette_%s_Bw,\n    },\n'
                    % (const, names[bw], kind, icon_camel, icon_camel))
    consts.update(ALIASES)
    hdr = '// Generated by tools/pokemon_world/bw/items.py - edit that script, not this file.\n'
    with open('src/data/items_unova.h', 'w', encoding='utf-8') as f:
        f.write(hdr + "// Pokémon Black's key items and mail. Included inside gItemsInfo.\n" + ''.join(data))
    with open('src/data/graphics/items_unova.h', 'w', encoding='utf-8') as f:
        f.write(hdr + ''.join(gfx))
    with open('include/items_unova_icons.h', 'w', encoding='utf-8') as f:
        f.write(hdr + '#ifndef GUARD_ITEMS_UNOVA_ICONS_H\n#define GUARD_ITEMS_UNOVA_ICONS_H\n' + ''.join(ext) + '#endif\n')
    p = 'include/constants/items.h'
    s = open(p, encoding='utf-8').read()
    block = ("    // BEGIN UNOVA_ITEMS: Pokémon World, Pokémon Black's key items (generated by tools/pokemon_world/bw/items.py)\n"
             + ''.join(enum) + '    // END UNOVA_ITEMS\n')
    if '// BEGIN UNOVA_ITEMS' in s:
        i = s.index('    // BEGIN UNOVA_ITEMS')
        j = s.index('    // END UNOVA_ITEMS\n') + len('    // END UNOVA_ITEMS\n')
        s = s[:i] + block + s[j:]
    else:
        i = s.index('\n    ITEMS_COUNT = ') + 1
        s = s[:i] + block + '\n' + s[i:]
    block2 = ("    // BEGIN UNOVA_ITEMS_2: Pokémon World, more of Pokémon Black's items (generated by tools/pokemon_world/bw/items.py)\n"
              + ''.join(enum2) + '    // END UNOVA_ITEMS_2\n')
    if '// BEGIN UNOVA_ITEMS_2' in s:
        i = s.index('    // BEGIN UNOVA_ITEMS_2')
        j = s.index('    // END UNOVA_ITEMS_2\n') + len('    // END UNOVA_ITEMS_2\n')
        s = s[:i] + block2 + s[j:]
    else:
        i = s.index('\n    ITEMS_COUNT = ') + 1
        s = s[:i] + block2 + '\n' + s[i:]
    if '// BEGIN GALAR_ITEMS' not in s:     # Galar's (tools/pokemon_world/swsh_items.py) come after
        s = re.sub(r'ITEMS_COUNT = ITEM_\w+ \+ 1,', 'ITEMS_COUNT = %s + 1,' % NEW_2[-1][1], s)
    open(p, 'w', encoding='utf-8').write(s)
    print('items: %d of Black\'s key items added' % len(NEW + NEW_2))
    return consts


# Black 2's own items the expansion and Black don't have (Black 2's ids; icons: Black 2's icon table,
# arm9 0x02090d54 + id * 4, (NCGR, NCLR) - its new ones keep the palette just before the drawing).
# After every other item (ids from FIRST_ID_B2), block UNOVA2_ITEMS, which ITEMS_COUNT follows.
NEW_B2 = [
    (458, 'ITEM_MAGMA_STONE', 596, 597),     # Reversal Mountain's Heatran
    (627, 'ITEM_MEDAL_BOX', 1002, 1001),
    (630, 'ITEM_PERMIT', 1008, 1007),        # the Nature Preserve
    (633, 'ITEM_PLASMA_CARD', 1014, 1013),
    (634, 'ITEM_GRUBBY_HANKY', 1016, 1015),
    (635, 'ITEM_COLRESS_MCHN', 1018, 1017),
    (636, 'ITEM_DROPPED_ITEM', 825, 999),    # someone's lost Xtransceiver (Black's icon; two ids, one per colour)
]
ALIASES_B2 = {637: 'ITEM_DROPPED_ITEM'}
FIRST_ID_B2 = 993      # after ITEM_TEAM_MZ_BADGE = 992


def write_b2(rom, decode_text, plain):
    """Black 2's own items (NEW_B2): items.h's UNOVA2_ITEMS block, src/data/items_unova2.h,
    src/data/graphics/items_unova2.h, include/items_unova2_icons.h, graphics/items/icons/unova2/.
    Item mapping is by name (vmdata.item_const), so these are found once items.h has them."""
    names = [plain(s) for s in decode_text(rom.narc('a/0/0/2')[64])]
    descs = [plain(s).replace('\n', ' ') for s in decode_text(rom.narc('a/0/0/2')[63])]
    files = rom.narc('a/0/2/5')
    d = 'graphics/items/icons/unova2'
    os.makedirs(d, exist_ok=True)
    enum, data, gfx, ext = [], [], [], []
    for k, (b2, const, ncgr, nclr) in enumerate(NEW_B2):
        base = const[len('ITEM_'):].lower()
        camel = ''.join(p.title() for p in base.split('_'))
        enum.append('    %s = %d,\n' % (const, FIRST_ID_B2 + k))
        idx, pal = icon(files, ncgr, nclr)
        path = '%s/%s.png' % (d, base)
        sprites.png_indexed(path, 24, 24, [idx], pal)
        gfx.append('const u32 gItemIcon_%s_B2[] = INCGFX_U32("%s", ".4bpp.smol");\n'
                   'const u16 gItemIconPalette_%s_B2[] = INCGFX_U16("%s", ".gbapal");\n' % (camel, path, camel, path))
        ext.append('extern const u32 gItemIcon_%s_B2[];\nextern const u16 gItemIconPalette_%s_B2[];\n' % (camel, camel))
        desc = re.sub(r'\s+', ' ', descs[b2]).strip().replace('"', "'")
        data.append('    [%s] =\n    {\n        .name = ITEM_NAME("%s"),\n'
                    '        .price = 0,\n        .description = COMPOUND_STRING("%s"),\n        .importance = 1,\n'
                    '        .pocket = POCKET_KEY_ITEMS,\n'
                    '        .type = ITEM_USE_BAG_MENU,\n        .fieldUseFunc = ItemUseOutOfBattle_CannotUse,\n'
                    '        .iconPic = gItemIcon_%s_B2,\n        .iconPalette = gItemIconPalette_%s_B2,\n    },\n'
                    % (const, names[b2], wrap(desc), camel, camel))
    hdr = '// Generated by tools/pokemon_world/bw/items.py (write_b2) - edit that script, not this file.\n'
    with open('src/data/items_unova2.h', 'w', encoding='utf-8') as f:
        f.write(hdr + "// Pokémon Black 2's own key items. Included inside gItemsInfo.\n" + ''.join(data))
    with open('src/data/graphics/items_unova2.h', 'w', encoding='utf-8') as f:
        f.write(hdr + ''.join(gfx))
    with open('include/items_unova2_icons.h', 'w', encoding='utf-8') as f:
        f.write(hdr + '#ifndef GUARD_ITEMS_UNOVA2_ICONS_H\n#define GUARD_ITEMS_UNOVA2_ICONS_H\n' + ''.join(ext) + '#endif\n')
    p = 'include/constants/items.h'
    s = open(p, encoding='utf-8').read()
    block = ("    // BEGIN UNOVA2_ITEMS: Pokémon World, Pokémon Black 2's own key items (generated by tools/pokemon_world/bw/items.py)\n"
             + ''.join(enum) + '    // END UNOVA2_ITEMS\n')
    if '// BEGIN UNOVA2_ITEMS' in s:
        i = s.index('    // BEGIN UNOVA2_ITEMS')
        j = s.index('    // END UNOVA2_ITEMS\n') + len('    // END UNOVA2_ITEMS\n')
        s = s[:i] + block + s[j:]
    else:
        i = s.index('    ITEMS_COUNT = ')
        s = s[:i] + block + s[i:]
    s = re.sub(r'ITEMS_COUNT = ITEM_\w+ \+ 1,', 'ITEMS_COUNT = %s + 1,' % NEW_B2[-1][1], s)
    open(p, 'w', encoding='utf-8').write(s)
    print("items: %d of Black 2's own items added" % len(NEW_B2))


def write_pockets(rom):
    """src/data/bw_item_pockets.h: each BW item's bag pocket, from its item data (a/0/2/4: 36 bytes
    per item; bits 7-10 of the u16 at 8 - checked on Potion 1, Poké Ball 0, Oran Berry 3, TM01 2,
    Town Map 4), for ItemGetPocket."""
    data = rom.narc('a/0/2/4')
    pockets = [((d[8] | d[9] << 8) >> 7) & 15 if len(d) >= 10 else 0 for d in data]
    with open('src/data/bw_item_pockets.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/items.py: Pokémon Black item id -> its bag pocket\n'
                '// (0 items, 1 medicine, 2 TMs & HMs, 3 berries, 4 key items).\n')
        f.write('static const u8 sBwItemPocket[%d] = {%s};\n' % (len(pockets), ', '.join(map(str, pockets))))


def write_prices(rom, item_of):
    """src/data/bw_item_prices.h: Black's price of every item it has that we have, for Unova's
    shops (src/item.c GetItemPrice asks it while the player is in Unova). Black's price is the u16 at
    +0 of its item data (a/0/2/4) times 10 - checked on Potion 300, Poke Ball 200, Full Heal 600,
    Revive 1500. Items two Black ids share (the Xtransceiver) keep the first id's price."""
    data = rom.narc('a/0/2/4')
    seen, rows = set(), []
    for bw in range(1, len(data)):
        c = item_of(bw)
        if not c or c in seen or len(data[bw]) < 2:
            continue
        seen.add(c)
        rows.append((c, u16(data[bw], 0) * 10))
    with open('src/data/bw_item_prices.h', 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/items.py: Pokémon Black\'s item prices (a/0/2/4 +0, x 10),\n'
                '// used in Unova by src/item.c GetItemPrice.\n'
                'static u32 BwItemPrice(enum Item item, u32 ours)\n{\n    switch (item)\n    {\n')
        f.write(''.join('    case %s: return %d;\n' % r for r in rows))
        f.write('    default: return ours;\n    }\n}\n')
    print('items: Black\'s prices for %d items' % len(rows))
