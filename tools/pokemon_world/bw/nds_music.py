#!/usr/bin/env python3
"""Pokémon World: Pokémon Black's and Black 2's music as the DS has it, for the page's own DS sound player.

    python3 tools/pokemon_world/bw/nds_music.py <Black.nds> <Black 2.nds>

(The ROMs are only read.) For every MUS_BW_* / MUS_B2_* song of the maps and battles (SEQ_BGM_*):
  platform/web/music/nds/<song>.bin   its sequence, the instruments it plays and their samples, as they are in the
                                      game (platform/web/nds_music.js plays them)
  platform/web/music/nds/songs.json   the songs' names, in the numbering of
  src/data/nds_music.h                our song -> the .bin's number and which tracks Black turns up and down there:
                                      its "interactive sound" tables (arc 0x57 the kind of each song, 0x84 places in
                                      towns, 0x88 rooms, 0x92 caves, 0x93 layers)
  src/data/unova_battle_music.h       each trainer's battle theme group, from the games' own class tables
The m4a versions of these songs (bw/music.py) stay: they keep the song's state in the game (starting, stopping,
fading, the pause under a fanfare), and are heard where the page can't play the DS's.
"""

import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import ndspy.rom            # noqa: E402
import ndspy.soundArchive   # noqa: E402
import ndspy.narc           # noqa: E402
import ndspy.codeCompression   # noqa: E402

OUT = 'platform/web/music/nds'
# arcs of the tables: the song kinds, places, rooms, caves, layers (Black; Black 2 moved some)
ARCS = {'bw': (0x57, 0x84, 0x88, 0x92, 0x93), 'b2': (0x56, 0x85, 0x88, 0x92, 0x93)}
WAV, PSG, NOISE = 1, 2, 3


def vlq(d, p):
    v = 0
    while True:
        b = d[p]
        p += 1
        v = v << 7 | b & 127
        if not b & 128:
            return v, p


def walk(d):
    """The programs a sequence plays and every key it plays: {program: {key}}."""
    progs, keys, todo, seen = set(), set(), [(0, 0, 0)], set()
    while todo:
        p, prog, tr = todo.pop()
        while p < len(d) and (p, prog, tr) not in seen:
            seen.add((p, prog, tr))
            op, kind, cond = d[p], 0, False
            p += 1
            while op in (0xA0, 0xA1, 0xA2):
                if op == 0xA2:
                    cond = True
                else:
                    kind = op
                op = d[p]
                p += 1

            def arg(std):
                nonlocal p
                if kind == 0xA0:
                    p += 4
                    return 0
                if kind == 0xA1:
                    p += 1
                    return 0
                if std == 'v':
                    v, p = vlq(d, p)
                    return v
                p += std
                return d[p - 1] if std == 1 else 0
            if op < 0x80:
                p += 1
                arg('v')
                progs.add(prog)
                keys.add(max(0, min(127, op + tr)))
            elif op == 0x80:
                arg('v')
            elif op == 0x81:
                prog = arg('v')
                progs.add(prog)
            elif op == 0x93:
                todo.append((d[p + 1] | d[p + 2] << 8 | d[p + 3] << 16, 0, 0))
                p += 4
            elif op in (0x94, 0x95):
                todo.append((d[p] | d[p + 1] << 8 | d[p + 2] << 16, prog, tr))
                p += 3
                if op == 0x94 and not cond:
                    break
            elif op in (0xFD, 0xFF):
                if not cond:
                    break
            elif op == 0xFE:
                p += 2
            elif 0xB0 <= op <= 0xBF:
                p += 1
                arg(2)
            elif op == 0xC3:
                tr = struct.unpack('b', bytes([arg(1)]))[0]
            elif 0xC0 <= op <= 0xDF:
                arg(1)
            elif 0xE0 <= op <= 0xEF:
                arg(2)
            elif op != 0xFC:
                break
    # (a called part may change the program for what follows the call: every program gets every key)
    return {g: keys for g in progs}


def raw_file(sdat_raw, kind, n):
    """The n-th SSEQ (0) / SBNK (2) of an SDAT, as it is in the file, with its INFO entry's bytes."""
    info, fat = struct.unpack_from('<I', sdat_raw, 0x18)[0], struct.unpack_from('<I', sdat_raw, 0x20)[0]
    rec = info + struct.unpack_from('<I', sdat_raw, info + 8 + 4 * kind)[0]
    at = struct.unpack_from('<I', sdat_raw, rec + 4 + 4 * n)[0]
    if not at:
        return None, None
    e = sdat_raw[info + at:info + at + 12]
    o, size = struct.unpack_from('<II', sdat_raw, fat + 12 + 16 * struct.unpack_from('<H', e)[0])
    return bytes(sdat_raw[o:o + size]), e


class Bank:
    """An SBNK's instruments, with their samples from its four wave archives."""

    def __init__(self, raw, sdat, n):
        self.d, e = raw_file(raw, 2, n)
        self.wars = []
        for w in struct.unpack_from('<4H', e, 4):
            self.wars.append(sdat.waveArchives[w][1] if w < len(sdat.waveArchives) else None)
        self.count = struct.unpack_from('<I', self.d, 0x38)[0]

    def note(self, kind, o):
        w, swar, key, a, dec, s, r, pan = struct.unpack_from('<2H6B', self.d, o)
        return {'k': kind, 'w': (swar, w) if kind == WAV else w, 'key': key, 'a': a, 'd': dec, 's': s, 'r': r, 'pan': pan}

    def program(self, n):
        if n >= self.count:
            return None
        v = struct.unpack_from('<I', self.d, 0x3C + 4 * n)[0]
        kind, o = v & 0xFF, v >> 8
        if kind in (WAV, PSG, NOISE):
            return self.note(kind, o)
        if kind == 16:
            lo, hi = self.d[o], self.d[o + 1]
            o, n_, out = o + 2, hi - lo + 1, {'k': 16, 'lo': lo}
        elif kind == 17:
            to = [b for b in self.d[o:o + 8] if b]
            o, n_, out = o + 8, len(to), {'k': 17, 'to': to}
        else:
            return None
        out['notes'] = []
        for i in range(n_):
            k, = struct.unpack_from('<H', self.d, o + 12 * i)
            out['notes'].append(self.note(k, o + 12 * i + 2) if k in (WAV, PSG, NOISE) else None)
        return out


def pack(raw, sdat, n):
    sseq, e = raw_file(raw, 0, n)
    data = sseq[struct.unpack_from('<I', sseq, 0x18)[0]:]
    _, _, bank_id, vol, cprio, _, player = struct.unpack_from('<3H4B', e)
    bank = Bank(raw, sdat, bank_id)
    waves, blob = {}, bytearray(data)
    while len(blob) % 4:
        blob.append(0)

    def wave(ref):
        if ref not in waves:
            war = bank.wars[ref[0]] if ref[0] < 4 else None
            w = war.waves[ref[1]] if war is not None and ref[1] < len(war.waves) else None
            if w is None:
                return None
            d = bytes(w.data)
            fmt = int(getattr(w.waveType, 'value', w.waveType))
            start = w.loopOffset * 4 if fmt == 0 else w.loopOffset * 2 if fmt == 1 else max(0, w.loopOffset * 4 - 4) * 2
            waves[ref] = {'off': len(blob), 'len': len(d), 'fmt': fmt, 'loop': int(bool(w.isLooped)), 'ls': start,
                          'rate': round(16756991 / w.time, 3) if w.time else w.sampleRate, 'i': len(waves)}
            blob.extend(d)
            while len(blob) % 4:
                blob.append(0)
        return waves[ref]['i']

    def keep(p):
        if p is None or p['k'] != WAV:
            return p
        i = wave(p['w'])
        return None if i is None else {**p, 'w': i}
    inst = {}
    for g, keys in sorted(walk(data).items()):
        x = bank.program(g)
        if x is None:
            continue
        if x['k'] == 16:
            x = {**x, 'notes': [keep(p) if x['lo'] + i in keys else None for i, p in enumerate(x['notes'])]}
        elif x['k'] == 17:
            lo, notes = 0, []
            for t, p in zip(x['to'], x['notes']):
                notes.append(keep(p) if any(lo <= k <= t for k in keys) else None)
                lo = t + 1
            x = {**x, 'notes': notes}
        else:
            x = keep(x)
        if x:
            inst[g] = x
    chans = sdat.sequencePlayers[player][1].channels if player < len(sdat.sequencePlayers) and sdat.sequencePlayers[player][1] else None
    head = {'seqLen': len(data), 'vol': vol, 'prio': cprio, 'mask': sum(1 << c for c in chans) if chans else 0xFFFF, 'inst': inst,
            'waves': [{k: v for k, v in w.items() if k != 'i'} for w in waves.values()]}
    j = json.dumps(head, separators=(',', ':')).encode('ascii')
    while len(j) % 4:
        j += b' '
    return struct.pack('<I', len(j)) + j + bytes(blob)


def arc(rom, n):
    return [bytes(f) for f in ndspy.narc.NARC(rom.getFileByName('a/%d/%d/%d' % (n // 100, n // 10 % 10, n % 10))).files]


def battle_groups(rom, tag):
    """Every trainer's battle theme group: Black arm9 0x0209fee4 (u16: class 7 bits, group 4 bits, 28 entries; asked by
    0x0202a3fc), Black 2 arm9 0x020922bc (3 bytes: class, group, ..., 29 entries; 0x020307c4). 15: no theme of its own."""
    arm9 = ndspy.codeCompression.decompress(rom.arm9)
    if tag == 'bw':
        t = struct.unpack_from('<28H', arm9, 0x209FEE4 - rom.arm9RamAddress)
        group = {v & 127: v >> 7 & 15 for v in t}
        group = {c: g if g < 11 else 15 for c, g in group.items()}
    else:
        o = 0x20922BC - rom.arm9RamAddress
        group = {arm9[o + 3 * i]: arm9[o + 3 * i + 1] for i in range(29)}
        group = {c: g if g < 14 else 15 for c, g in group.items()}
    data = [bytes(f) for f in ndspy.narc.NARC(rom.getFileByName('a/0/9/%d' % (2 if tag == 'bw' else 1))).files]
    # the eye-contact themes: pairs of (u16 class, u16 song), Black 2's with 0x100 for women
    eyes, i = {}, arm9.find(struct.pack('<4H', 2, 1114, 3 if tag == 'bw' else 259, 1115))
    while i >= 0:
        c, m = struct.unpack_from('<2H', arm9, i)
        if not (1114 <= m <= 1127 or tag == 'b2' and m in (1243, 1244)) or c & 0xFE00:
            break
        eyes.setdefault(c & 0xFF, m)
        i += 4
    names = dict(re.findall(r'\{(\d+), (MUS_\w+)\}', open('src/data/%s_songs.h' % tag, encoding='utf-8').read()))
    cls = [t[1] if len(t) > 1 else 0 for t in data]
    print(tag, 'eye themes of %d classes; trainers without: %d' % (len(eyes), sum(c not in eyes for c in cls)))
    return [group.get(c, 15) for c in cls], [names[str(eyes.get(c, 1114))] for c in cls]


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in glob.glob(OUT + '/*'):
        os.remove(f)
    songs, total, tables, groups = [], 0, {}, {}
    for tag, path, head in (('bw', sys.argv[1], 'songs_bw.h'), ('b2', sys.argv[2], 'songs_b2.h')):
        rom = ndspy.rom.NintendoDSRom.fromFile(path)
        raw = rom.getFileByName('wb_sound_data.sdat' if tag == 'bw' else 'swan_sound_data.sdat')
        sdat = ndspy.soundArchive.SDAT(raw)
        names = {n: i for i, (n, s) in enumerate(sdat.sequences) if n and s is not None}
        a = [arc(rom, n) for n in ARCS[tag]]
        tables[tag] = a
        groups[tag] = battle_groups(rom, tag)
        d = a[0][0]
        kind = {d[1 + 3 * i] | d[2 + 3 * i] << 8: d[3 + 3 * i] for i in range(d[0])}
        for const, rest in re.findall(r'#define (MUS_%s_(\w+)) ' % tag.upper(), open('include/constants/' + head, encoding='utf-8').read()):
            n = names.get('SEQ_BGM_' + rest)
            if n is None:
                continue
            label = const.lower()[4:]
            b = pack(raw, sdat, n)
            with open('%s/%s.bin' % (OUT, label), 'wb') as f:
                f.write(b)
            total += len(b)
            songs.append((const, label, kind.get(n, 0), n))
    with open(OUT + '/songs.json', 'w') as f:
        json.dump([s[1] for s in songs], f, indent=0)
        f.write('\n')
    with open('src/data/nds_music.h', 'w', encoding='utf-8') as f:
        f.write("// Generated by tools/pokemon_world/bw/nds_music.py: the songs the page plays as the DS does, and Black's\n"
                '// "interactive sound" tables - the tracks it turns up and down (src/platform/nds_music.c).\n'
                '// song, its kind (2 walking, 3 places, 4 bridges, 5 caves, 7 layers, 8 rooms), its number in the games\n'
                'static const struct NdsSong sNdsSongs[] =\n{\n')
        f.write(''.join('    { %s, %d, %d },\n' % (c, k, n) for c, _, k, n in songs) + '};\n\n')
        for g, tag in enumerate(('bw', 'b2'), 1):
            _, places, rooms, caves, layers = tables[tag]
            f.write('static const struct NdsPlace sNdsPlaces%d[] =\n{\n' % g)
            for r in places:
                if len(r) == 40:
                    z, x, y, zz = struct.unpack_from('<I3i', r)
                    v = [', '.join(map(str, r[16 + 6 * i:22 + 6 * i])) for i in range(4)]
                    if z < 0x1000:
                        f.write('    { %d, { %d, %d, %d }, { %s }, { { %s }, { %s }, { %s } } },\n' % (z, x, y, zz, *v))
            f.write('};\n\nstatic const struct NdsRoom sNdsRooms%d[] =\n{\n' % g)
            f.write(''.join('    { %d, 0x%04X, 0x%04X, %d },\n' % struct.unpack('<4H', r) for r in rooms))
            f.write('};\n\nstatic const struct NdsCave sNdsCaves%d[] =\n{\n' % g)
            f.write(''.join('    { %d, %d, %d },\n' % (struct.unpack_from('<H', r)[0], struct.unpack_from('<h', r, 4)[0],
                                                      struct.unpack_from('<H', r, 12)[0]) for r in caves))
            f.write('};\n\nstatic const struct NdsLayers sNdsLayers%d[] =\n{\n' % g)
            for r in layers:
                v = struct.unpack_from('<2H9H', r)
                z = struct.unpack_from('<%dH' % r[24], r, 25)
                f.write('    { %d, { %s }, %d, { %s } },\n' % (v[0], ', '.join('0x%04X' % m for m in v[2:]), len(z), ', '.join(map(str, z))))
            f.write('};\n\n')
    with open('src/data/unova_battle_music.h', 'w', encoding='utf-8') as f:
        f.write("// Generated by tools/pokemon_world/bw/nds_music.py: the battle theme group of each of Black's and Black 2's\n"
                '// trainers (src/pokemon.c GetUnovaTrainerBGM); 15: the ordinary trainer theme.\n')
        for g, tag in enumerate(('bw', 'b2'), 1):
            f.write('static const u8 sUnovaTrainerMusic%d[] =\n{\n' % g)
            v, eye = groups[tag]
            f.write(''.join('    %s,\n' % ', '.join(map(str, v[i:i + 30])) for i in range(0, len(v), 30)) + '};\n')
            f.write('static const u16 sUnovaTrainerEye%d[] =\n{\n' % g)
            f.write(''.join('    %s,\n' % ', '.join(eye[i:i + 6]) for i in range(0, len(eye), 6)) + '};\n')
    print('%d songs, %.1f MB' % (len(songs), total / 1e6))


if __name__ == '__main__':
    main()
