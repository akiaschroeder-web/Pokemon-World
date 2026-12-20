#!/usr/bin/env python3
"""The Xtransceiver's pictures and Black 2's calls: python3 tools/pokemon_world/bw/xtrans.py <Black ROM> <Black 2 ROM> [sheet.png]

Portraits (128x192 in the games; the 160 rows our screen shows), each with its three eye and three mouth pictures, and
the views behind them, from Black's a/1/3/1 and Black 2's a/1/3/2; the contacts' conversations from Black 2's system
text (a/0/0/2 files 384, 394-397); and its contact list's and Pokémon picker's screens (a/1/3/2, a/1/7/0, a/0/8/2). Writes graphics/pw_xtrans/*.bin and src/data/pw_xtrans.h.

New portraits can be added without a ROM: graphics/pw_xtrans/custom/<name>.png, 128 wide and 160 or 192 high (see
custom_portraits below), then run this again with --custom only.
"""
import glob, os, re, struct, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'tools/pokemon_world'))
from PIL import Image

OUT = os.path.join(ROOT, 'graphics/pw_xtrans')
TOP, ROWS, WIDE = 24, 160, 128          # the rows kept of 192
u16 = lambda d, o: struct.unpack_from('<H', d, o)[0]
u32 = lambda d, o: struct.unpack_from('<I', d, o)[0]
SIZES = {(0, 0): (8, 8), (0, 1): (16, 16), (0, 2): (32, 32), (0, 3): (64, 64), (1, 0): (16, 8), (1, 1): (32, 8), (1, 2): (32, 16),
         (1, 3): (64, 32), (2, 0): (8, 16), (2, 1): (8, 32), (2, 2): (16, 32), (2, 3): (32, 64)}
# name: (portrait, its palette, its eyes and mouths' first file)
B2 = {'JUNIPER2': (14, 0, 44), 'ROSA': (16, 1, 52), 'NATE': (18, 2, 56), 'HUGH': (20, 3, 60), 'CHEREN2': (22, 4, 64), 'BIANCA2': (24, 5, 68),
      'MOM2': (26, 6, 48), 'AUDIO_ONLY': (28, 7, None), 'CURTIS_IDOL': (30, 8, 76), 'YANCY_IDOL': (32, 9, 80), 'CURTIS': (34, 10, 84), 'YANCY': (36, 11, 88)}
B1 = {'JUNIPER': (24, 18, 39), 'HILDA': (26, 19, 47), 'HILBERT': (28, 20, 51), 'CHEREN': (30, 21, 55), 'BIANCA': (32, 22, 59), 'MOM': (34, 23, 43)}
VIEWS = ['ROOM', 'CAVE', 'CITY_DAY', 'CITY_DUSK', 'CITY_NIGHT', 'FOREST_DAY', 'FOREST_DUSK', 'FOREST_NIGHT', 'HILLS_DAY', 'HILLS_DUSK', 'HILLS_NIGHT',
         'SEA_DAY', 'SEA_DUSK', 'SEA_NIGHT', 'DESERT_DAY', 'DESERT_DUSK', 'DESERT_NIGHT']


def lz11(d):
    n, i, o = d[1] | d[2] << 8 | d[3] << 16, 4, bytearray()
    while len(o) < n:
        fl = d[i]; i += 1
        for b in range(8):
            if len(o) >= n:
                break
            if not fl & (0x80 >> b):
                o.append(d[i]); i += 1
                continue
            t = d[i] >> 4
            if t == 0:
                L = ((d[i] & 15) << 4 | d[i + 1] >> 4) + 0x11; D = (d[i + 1] & 15) << 8 | d[i + 2]; i += 3
            elif t == 1:
                L = ((d[i] & 15) << 12 | d[i + 1] << 4 | d[i + 2] >> 4) + 0x111; D = (d[i + 2] & 15) << 8 | d[i + 3]; i += 4
            else:
                L = t + 1; D = (d[i] & 15) << 8 | d[i + 1]; i += 2
            for _ in range(L):
                o.append(o[-D - 1])
    return bytes(o)


def unpack(f):
    d = bytes(f)
    if d[:1] == b'\x11' and len(d) > 8:
        return lz11(d)
    if d[:1] == b'\x10':
        import ndspy.lz10
        return ndspy.lz10.decompress(d)
    return d


def palette(f):
    n = u32(f, 0x20) // 2
    return [u16(f, 0x28 + 2 * i) & 0x7FFF for i in range(min(n, (len(f) - 0x28) // 2))]


def picture(f):                         # an 8bpp NCGR as rows of palette numbers
    w, data = u16(f, 0x1A), f[0x30:]
    return [[data[(y // 8 * w + x // 8) * 64 + y % 8 * 8 + x % 8] for x in range(w * 8)] for y in range(u16(f, 0x18) * 8)]


def cells(f):
    n, ext = u16(f, 0x18), u16(f, 0x1A)
    tab, size = 0x18 + u32(f, 0x1C), 16 if ext & 1 else 8
    oam, out = tab + n * size, []
    for i in range(n):
        k, off = u16(f, tab + i * size), u32(f, tab + i * size + 4)
        o = []
        for j in range(k):
            a0, a1, a2 = struct.unpack_from('<3H', f, oam + off + 6 * j)
            y, x = a0 & 255, a1 & 511
            o.append((x - 512 * (x > 255), y - 256 * (y > 127), *SIZES[(a0 >> 14, a1 >> 14)], a2 & 1023, a2 >> 12, a1 >> 12 & 1, a1 >> 13 & 1))
        out.append(o)
    return out, u32(f, 0x20)


def draw_cell(objs, mapping, chars, pal):
    """{(x, y): colour}, from the cell's middle"""
    data, deep, out = chars[0x30:], u32(chars, 0x1C) == 4, {}
    ts, wt = 64 if deep else 32, u16(chars, 0x1A)
    flat = u32(chars, 0x20) == 0 and wt != 0xFFFF
    for x, y, w, h, t, pn, hf, vf in reversed(objs):
        for ty in range(h // 8):
            for tx in range(w // 8):
                off = (t // (2 if deep else 1) + ty * wt + tx) * ts if flat else t * (32 << (mapping & 7)) + (ty * (w // 8) + tx) * ts
                td = data[off:off + ts]
                if len(td) < ts:
                    continue
                for k in range(64):
                    v = td[k] if deep else td[k // 2] >> 4 * (k & 1) & 15
                    c = v if deep else v + 16 * pn
                    if v and c < len(pal):
                        px, py = tx * 8 + k % 8, ty * 8 + k // 8
                        out[x + (w - 1 - px if hf else px), y + (h - 1 - py if vf else py)] = pal[c]
    return out


def save_picture(name, rows, pal):
    pal = (pal + [0] * 256)[:256]
    with open(os.path.join(OUT, name + '.bin'), 'wb') as f:
        f.write(struct.pack('<256H', *pal) + bytes(v for r in rows for v in r))


def save_face(name, parts):
    """six patches: u8 x, y, w, h, then w * h colours (0x8000: see-through)"""
    out = b''
    for p in (parts + [{}] * 6)[:6]:     # (Black's Cheren and Hilbert keep their mouths still)
        p = {(x + WIDE // 2, y + 96 - TOP): c for (x, y), c in p.items() if 0 <= x + WIDE // 2 < WIDE and 0 <= y + 96 - TOP < ROWS}
        if not p:
            out += bytes(4)
            continue
        x0, y0 = min(x for x, y in p), min(y for x, y in p)
        w, h = max(x for x, y in p) - x0 + 1, max(y for x, y in p) - y0 + 1
        out += bytes((x0, y0, w, h)) + struct.pack('<%dH' % (w * h), *(p.get((x0 + i % w, y0 + i // w), 0x8000) for i in range(w * h)))
    with open(os.path.join(OUT, name + '_face.bin'), 'wb') as f:
        f.write(out)


def fitted(parts, rows, pal):
    """the patches moved to where the picture has them: the first of the eyes and of the mouth are in it already"""
    out = []
    for group in (parts[:3], parts[3:6]):
        if not group or not group[0]:
            out += group
            continue

        def off(d):
            t = 0
            for (x, y), c in group[0].items():
                X, Y = x + d[0] + WIDE // 2, y + d[1] + 96 - TOP
                v = rows[Y][X] if 0 <= X < WIDE and 0 <= Y < ROWS else 0
                t += sum(abs((pal[v] >> q & 31) - (c >> q & 31)) for q in (0, 5, 10)) if v else 60
            return t / len(group[0])
        d = min(((x, y) for x in (0, -1, 1) for y in (8, 7, 9, 6, 10)), key=off)
        print('    patch', d, round(off(d), 2))
        out += [{(x + d[0], y + d[1]): c for (x, y), c in p.items()} for p in group]
    return out


def from_rom(rom, narc, table):
    t = [unpack(f) for f in rom.narc(narc)]
    for name, (pic, pal, face) in table.items():
        save_picture(name.lower(), picture(t[pic])[TOP:TOP + ROWS], palette(t[pal]))
        if face is None:
            continue
        cl, mapping = cells(t[face + 2])
        print(name)
        save_face(name.lower(), fitted([draw_cell(c, mapping, t[face + 1], palette(t[face])) for c in cl[:6]],
                                       picture(t[pic])[TOP:TOP + ROWS], palette(t[pal])))
    return t


# ---------------------------------------------------------------- pictures of our own
def custom_portraits():
    """graphics/pw_xtrans/custom/<name>.png: a portrait, transparent or one flat colour behind (the top left pixel's).
    Beside it, when there are any: <name>_eyes1 (half shut), _eyes2 (shut), _mouth1 (half open), _mouth2 (open): the
    whole portrait again with only that changed; what differs is taken."""
    names, rgb = [], lambda p: p[0] >> 3 | p[1] >> 3 << 5 | p[2] >> 3 << 10
    os.makedirs(os.path.join(OUT, 'custom'), exist_ok=True)
    for path in sorted(glob.glob(os.path.join(OUT, 'custom', '*.png'))):
        name = os.path.basename(path)[:-4].lower()
        if re.search(r'_(eyes|mouth)\d$', name):
            continue

        def load(p):
            im = Image.open(p).convert('RGBA')
            if im.width != WIDE or im.height not in (ROWS, 192):
                sys.exit(f'{p}: {im.size}, not 128x160 or 128x192')
            return im.crop((0, TOP, WIDE, TOP + ROWS)) if im.height == 192 else im
        im = load(path)
        back, px = im.getpixel((0, 0)), im.load()
        key = {(x, y): rgb(px[x, y]) for y in range(ROWS) for x in range(WIDE) if px[x, y][3] > 127 and px[x, y] != back}
        cols = sorted(set(key.values()))
        if len(cols) > 255:
            sys.exit(f'{path}: {len(cols)} colours, more than 255')
        at = {c: i + 1 for i, c in enumerate(cols)}
        save_picture(name, [[at[key[x, y]] if (x, y) in key else 0 for x in range(WIDE)] for y in range(ROWS)], [0] + cols)
        parts = []
        for what in ('eyes1', 'eyes2', 'mouth1', 'mouth2'):
            p = path[:-4] + '_' + what + '.png'
            if os.path.exists(p):
                q = load(p).load()
                parts.append({(x - WIDE // 2, y - 96 + TOP): rgb(q[x, y]) for y in range(ROWS) for x in range(WIDE) if q[x, y] != px[x, y]})
        if len(parts) == 4:
            whole = lambda a, b: {k: key.get((k[0] + WIDE // 2, k[1] + 96 - TOP), 0) for k in set(a) | set(b)}
            save_face(name, [whole(*parts[:2]), parts[0], parts[1], whole(*parts[2:]), parts[2], parts[3]])
        names.append(name)
    return names


# ---------------------------------------------------------------- Black 2's conversations
def conversations(rom):
    import import_bw
    from bw import scripts
    tx = rom.narc('a/0/0/2')
    out = {}
    for n, what in ((384, 'Contact'), (394, 'MomPlace'), (395, 'Evolution'), (396, 'Ability'), (397, 'TypeText')):
        out[what] = [scripts.to_vm_string(c) for c in import_bw.decode_text(tx[n])]
    for k in range(1, 9):
        out[f'Call{k}'] = [scripts.to_vm_string(c) for c in import_bw.decode_text(tx[384 + k])]
    return out


# ---------------------------------------------------------------- Black 2's contact list and Pokémon picker
def menu(rom):
    """The screens' pieces, as its overlay 259 (local_tvt_callselect.c, ..._personselect) puts them together: the device's
    own face (a/1/7/0), its bar (a/0/8/2), and the buttons, the Pokémon's plates and the grid under them (a/1/3/2)"""
    import ndspy.narc
    at = lambda path: [unpack(f) for f in ndspy.narc.NARC(rom.rom.getFileByName(path)).files]
    ctv, gear, bars = at('a/1/3/2'), at('a/1/7/0'), at('a/0/8/2')

    def screen(chars, scr):             # rows of palette numbers; the empty colour 0 of any palette is 0
        s, d, deep = scr, chars[0x30:], u32(chars, 0x1C) == 4
        ts = 64 if deep else 32
        w, h = u16(s, 0x18), u16(s, 0x1A)
        out = [[0] * w for _ in range(h)]
        for k in range(w // 8 * (h // 8)):
            e = u16(s, 0x24 + 2 * k)
            td = d[(e & 1023) * ts:(e & 1023) * ts + ts]
            for q in range(64 if len(td) == ts else 0):
                v = td[q] if deep else td[q // 2] >> 4 * (q & 1) & 15
                x, y = q % 8, q // 8
                out[k // (w // 8) * 8 + (7 - y if e & 2048 else y)][k % (w // 8) * 8 + (7 - x if e & 1024 else x)] = v if deep or not v else v + 16 * (e >> 12)
        return out
    crop = lambda rows, x, y, w, h: [r[x:x + w] for r in rows[y:y + h]]

    face = crop(screen(gear[12], gear[14]), 8, 16, 240, 160)
    save_picture('menu_face_m', face, palette(gear[6]))
    save_picture('menu_face_f', face, palette(gear[7]))
    save_picture('menu_grid', crop(screen(ctv[127], ctv[128]), 8, 16, 240, 160), palette(ctv[126]))
    save_picture('menu_bar', crop(screen(bars[0x1c], bars[0x1d]), 8, 168, 240, 24), palette(bars[0x1b]))
    # a button: its frame's nine tiles around 21 by 2 filled ones; colours 16 up are the chosen one's
    d = ctv[122][0x30:]
    tile = lambda n: [[d[n * 32 + y * 4 + x // 2] >> 4 * (x & 1) & 15 for x in range(8)] for y in range(8)]
    tx, ty = [0] + [1] * 21 + [2], [0, 1, 1, 2]
    button = [[tile(3 * ty[y // 8] + tx[x // 8])[y % 8][x % 8] for x in range(184)] for y in range(32)]
    save_picture('menu_button', button, palette(ctv[121]))
    # the two plates (the first Pokémon's, the others'), eight of their middle columns out for our narrower screen;
    # colours 16 up: the chosen one's, 32 up: an Egg's
    rows, plates = screen(ctv[124], ctv[125]), []
    for x, y in ((0, 8), (0, 56)):
        plates += [r[:60] + r[68:] for r in crop(rows, x, y, 128, 48)]
    save_picture('menu_plates', plates, palette(ctv[123]))


def write_header(talk, custom):
    c = ['// Generated by tools/pokemon_world/bw/xtrans.py - edit that script, not this file.\n\n']
    names = list(B2) + list(B1) + [n.upper() for n in custom]
    faces = lambda n: os.path.exists(os.path.join(OUT, n.lower() + '_face.bin'))
    c.append('enum { XT_NONE, %s, XT_COUNT };\n' % ', '.join('XT_' + n for n in names))
    c.append('enum { %s };\n\n' % ', '.join('XT_VIEW_' + v for v in VIEWS))
    for n in names:
        c.append(f'static const u16 sXtPic_{n}[] = INCBIN_U16("graphics/pw_xtrans/{n.lower()}.bin");\n')
        if faces(n):
            c.append(f'static const u8 ALIGNED(4) sXtFace_{n}[] = INCBIN_U8("graphics/pw_xtrans/{n.lower()}_face.bin");\n')
    for m in ('face_m', 'face_f', 'grid', 'bar', 'button', 'plates'):
        c.append(f'static const u16 sXtMenu_{m}[] = INCBIN_U16("graphics/pw_xtrans/menu_{m}.bin");\n')
    for v in VIEWS:
        c.append(f'static const u16 sXtView_{v}[] = INCBIN_U16("graphics/pw_xtrans/view_{v.lower()}.bin");\n')
    c.append('\nstatic const struct { const u16 *pic; const u8 *face; } sXtPortraits[XT_COUNT] =\n{\n')
    c += ['    [XT_%s] = {sXtPic_%s, %s},\n' % (n, n, f'sXtFace_{n}' if faces(n) else 'NULL') for n in names]
    c.append('};\n\n// the pictures added by hand, by who they are\nstatic const struct { const u8 *name; u16 id; } sXtCustom[] =\n{\n')
    c += ['    {COMPOUND_STRING("%s"), XT_%s},\n' % (re.sub('_B$', ' B.', n.upper()).replace('_', ' '), n.upper()) for n in custom]
    c.append('    {NULL, 0},\n')
    c.append('};\n\nstatic const u16 *const sXtViews[] = {%s};\n' % ', '.join('sXtView_' + v for v in VIEWS))
    open(os.path.join(ROOT, 'src/data/pw_xtrans.h'), 'w', encoding='utf-8').write(''.join(c))
    if talk is None:
        return
    c = ['// Generated by tools/pokemon_world/bw/xtrans.py - edit that script, not this file.\n// Black 2\'s Xtransceiver conversations (a/0/0/2 files 384-397), by line.\n\n']
    for what, lines in talk.items():
        c.append(f'static const u8 *const sXt{what}[] =\n{{\n')
        c += ['    /* %d */ COMPOUND_STRING("%s"),\n' % (i, s) for i, s in enumerate(lines)]
        c.append('};\n\n')
    open(os.path.join(ROOT, 'src/data/pw_xtrans_text.h'), 'w', encoding='utf-8').write(''.join(c))


def sheet(path):
    names = [n.lower() for n in list(B2) + list(B1)]
    rgb = lambda c: ((c & 31) * 255 // 31, (c >> 5 & 31) * 255 // 31, (c >> 10 & 31) * 255 // 31)
    im = Image.new('RGB', (9 * 130, 2 * 164 + 2 * 164), (70, 90, 70))
    for i, n in enumerate(names + ['view_' + v.lower() for v in VIEWS]):
        d = open(os.path.join(OUT, n + '.bin'), 'rb').read()
        pal = struct.unpack('<256H', d[:512])
        p = {(k % WIDE, k // WIDE): pal[v] for k, v in enumerate(d[512:]) if v}
        if os.path.exists(os.path.join(OUT, n + '_face.bin')):
            f, o, parts = open(os.path.join(OUT, n + '_face.bin'), 'rb').read(), 0, []
            for _ in range(6):
                x, y, w, h = f[o:o + 4]
                parts.append({(x + k % w, y + k // w): v for k, v in enumerate(struct.unpack_from('<%dH' % (w * h), f, o + 4)) if v != 0x8000})
                o += 4 + 2 * w * h
            for q in (2, 5):            # eyes shut, mouth open
                p.update(parts[q])
        for (x, y), c in p.items():
            if i < 36:
                im.putpixel((i % 9 * 130 + x, i // 9 * 164 + y), rgb(c))
    im.save(path)


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    os.chdir(ROOT)
    if '--custom' in sys.argv:
        write_header(None, custom_portraits())
        sys.exit()
    import import_bw
    b1, b2 = import_bw.Rom(sys.argv[1]), import_bw.Rom(sys.argv[2])
    from_rom(b1, 'a/1/3/1', B1)
    t = from_rom(b2, 'a/1/3/2', B2)
    for i, v in enumerate(VIEWS):
        save_picture('view_' + v.lower(), picture(t[130 + 2 * i])[TOP:TOP + ROWS], palette(t[129 + 2 * i]))
    menu(b2)
    write_header(conversations(b2), custom_portraits())
    if len(sys.argv) > 3:
        sheet(sys.argv[3])
    print(len(B1) + len(B2), 'portraits,', len(VIEWS), 'views')
