"""Pokémon World: which of Pokémon Black's script commands each of Black 2's is, and the tables the
interpreter (src/bw_script.c) needs to run Black 2's scripts. Writes src/data/b2_ops.h.

Black 2's VM is Black's with more commands (755 to Black's 609) and a few renumbered. A Black 2 command
is taken as Black's command N when both games' handlers read the same parameters (bw_param_reads.json,
b2_param_reads.json: derive_param_sizes.py) and their code matches: each handler's instructions, with
the values that differ between the games (call offsets, literal pools, struct offsets) left out, plus
the functions it calls and the callbacks it installs, compared with difflib. Among near-ties, the
same number wins, then the name match from PokeScriptSDK5's two command lists (b2_doc_match.json).
For the commands that read the same as Black's same-numbered command, have its name in the lists and
the same parameter sizes, the same number is taken even when the code differs (the VM struct grew).
The rest are Black 2's own: the interpreter sees them as 0x8000 + Black 2's number.

Black 2's area commands (opcodes 1000 on) depend on the zone: b2_ext_param_reads.json's sets.

python3 tools/pokemon_world/bw/b2_opmap.py   (needs /tmp/bw_derive_code.pkl and /tmp/b2_derive_code.pkl:
    derive_param_sizes.py makes them, --game b2 for Black 2's)
python3 tools/pokemon_world/bw/b2_opmap.py --saved   (no code match: the last match, b2_opmap.json, with
    NOT_BLACKS and IS_BLACKS applied again - for a change to those two lists)
"""

import collections
import difflib
import json
import os
import struct
import pickle

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
SIZE = {'READ16': 2, 'READ32': 4, 'VALUE': 2, 'VARREF': 2, 'BYTE': 1}
BW = {'table': 0x0217062C, 'count': 0x261, 'ovs': (10, 21), 'cache': '/tmp/bw_derive_code.pkl'}
B2 = {'table': 0x0216B538, 'count': 755, 'ovs': (12, 36), 'cache': '/tmp/b2_derive_code.pkl'}


def size(x):
    return int(x[6:]) if x.startswith('INLINE') else SIZE[x]


def totals(e):
    return sorted(set(sum(size(x) for x in s) for s in e['reads']))


def reads(r, op):
    e = r.get('0x%X' % op)
    return sorted(tuple(x) for x in e['reads']) if e and e['handler'] != '0x00000000' else None


class Code:
    def __init__(self, g):
        c = pickle.load(open(g['cache'], 'rb'))
        self.c = c
        self.base = [c['arm9']] + [c['ovs'][k] for k in g['ovs']]
        self.handlers = [struct.unpack('<I', self.mem(self.base, g['table'] + 4 * i, 4))[0] for i in range(g['count'])]

    @staticmethod
    def mem(segs, a, n):
        for b, d in segs:
            if b <= a and a + n <= b + len(d):
                return d[a - b:a - b + n]
        return None

    def segs_for(self, h):
        if self.mem(self.base, h & ~1, 2) is not None:
            return self.base
        for k, (b, d) in sorted(self.c['ovs'].items()):
            if b <= (h & ~1) < b + len(d) and struct.unpack_from('<H', d, (h & ~1) - b)[0] >> 9 == 0x5A:
                return [(b, d)] + self.base
        return self.base

    def fingerprint(self, segs, fn, depth=0, maxn=160):
        out, calls, a = [], [], fn & ~1
        for _ in range(maxn):
            m = self.mem(segs, a, 4)
            if m is None:
                break
            h1, h2 = struct.unpack('<HH', m)
            if (h1 >> 11) == 0x1E and (h2 >> 11) in (0x1F, 0x1D):
                off = ((h1 & 0x7FF) << 12) | ((h2 & 0x7FF) << 1)
                if off & 0x400000:
                    off -= 0x800000
                out.append('BL')
                calls.append(a + 4 + off)
                a += 4
                continue
            if (h1 >> 11) == 0x09:
                out.append('LDRPC')
                lit = self.mem(segs, ((a + 4) & ~3) + (h1 & 0xFF) * 4, 4)
                if lit and depth == 0:
                    v = struct.unpack('<I', lit)[0]
                    if (v & 1) and self.mem(segs, v & ~1, 2) is not None:
                        calls.append(v)            # a callback it installs (a wait, a sub-event)
            elif (h1 >> 13) == 3:
                out.append('LS%x' % (h1 >> 11))    # ldr/str with an offset: the structs grew in Black 2
            elif (h1 >> 12) == 8:
                out.append('LSH%x' % (h1 >> 11))
            else:
                out.append('%04x' % (h1 & 0xFFC0 if (h1 >> 13) == 1 else h1))
            if (h1 & 0xFF00) == 0xBD00 or h1 == 0x4770:
                break
            a += 2
        if depth == 0:
            for t in calls[:8]:
                out += ['['] + self.fingerprint(segs, t, 1, 80) + [']']
        return out

    def fingerprints(self):
        return {i: self.fingerprint(self.segs_for(h), h) for i, h in enumerate(self.handlers) if h}


def match():
    r1 = json.load(open(os.path.join(HERE, 'bw_param_reads.json')))
    r2 = json.load(open(os.path.join(HERE, 'b2_param_reads.json')))
    doc = json.load(open(os.path.join(HERE, 'b2_doc_match.json')))
    F1, F2 = Code(BW).fingerprints(), Code(B2).fingerprints()
    named = collections.defaultdict(set)
    for k, v in doc.items():
        if v['score'] >= 0.7:
            named[v['b2']].add(int(k))
    bwname = {int(k): v['bwname'] for k, v in doc.items()}
    b2name = {}
    for v in doc.values():
        b2name.setdefault(v['b2'], v['b2name'])
    out, why = {}, collections.Counter()
    for op2, f2 in F2.items():
        cands = []
        for op1, f1 in F1.items():
            if reads(r1, op1) != reads(r2, op2):
                continue
            sm = difflib.SequenceMatcher(None, f1, f2, autojunk=False)
            if sm.real_quick_ratio() < 0.5 or sm.quick_ratio() < 0.5:
                continue
            cands.append((sm.ratio(), op1))
        cands.sort(reverse=True)
        pick = None
        if cands and cands[0][0] >= 0.75:
            tied = [o for r, o in cands if r >= cands[0][0] - 0.02]
            if op2 in tied:
                pick, w = op2, 'same number'
            elif len(tied) == 1:
                pick, w = tied[0], 'unique'
            else:
                d = [o for o in tied if o in named[op2]]
                pick, w = (d[0], 'name') if len(d) == 1 else (None, 'tie')
        else:
            w = 'weak'
        if pick is None and op2 in F1:
            k = '0x%X' % op2
            n1, n2 = bwname.get(op2), b2name.get(op2)
            if k in r1 and totals(r1[k]) == totals(r2[k]) and \
                    ((n1 and n2 and n1.split('.')[-1] == n2.split('.')[-1]) or (n2 is None and op2 < 0x15D)):
                pick, w = op2, 'same number and name'
        why[w if pick is not None else 'Black 2 only'] += 1
        if pick is not None:
            out[op2] = pick
    print(dict(why))
    return out, r2


# Black 2 commands the code match pairs with a Black command they aren't, found by reading their
# handlers (capstone, Thumb): Black 2's own, whatever the match says
NOT_BLACKS = {
    0x250,  # (actor, ?, ?, ?, script) 0x0216a53c: the actor becomes the one walking with you (actor 0xFE),
            # its talk script the given one - not Black's ActorSetGPos (0x6D), which reads the same sizes
    0x25B,  # () 0x021aad44: Nimbasa Gym (overlay 92 0x021eeed4) lights the runway as far as the save's
            # progress says - not Black's 0x24F (Nuvema's birds), which reads the same (nothing)
    0x269,  # () 0x021aae74: Castelia Gym (overlay 91), the vacuum at the player - not Black's 0x24F
    0x291,  # (speaker) 0x021ab134: Virbank Gym (overlay 100) stops a speaker - not Black's 0x195
    0x292,  # (actor) 0x021ab158: an actor's animation code 0x10 (Virbank Gym) - not Black's 0x195
    0x187,  # (n) 0x021aaf88: Driftveil Gym's entrance (overlay 97 0x021eefe4), the lift held down - not Black's 0x195
    0x18C,  # (a, b) 0x021aae88: Driftveil Gym (overlay 102 0x021eeddc), a cart event - not Black's 0x197
    0x18E,  # (n) 0x021aaf1c: Driftveil Gym's entrance (overlay 97 0x021eede4), the lift rides - not Black's 0x18E
    0x18F,  # (n) 0x021ab004: Driftveil Gym (overlay 102) - not Black's 0x18E
    0x2A2,  # Humilau Gym (overlay 101) - not Black's 0x24F
    0x2A3,  # Humilau Gym (overlay 101) - not Black's 0x24F
    0x297,  # (species, level, form, flags) 0x021ae3f0: the Hidden Grotto's wild battle (0x021a18d4) -
            # not Black's 0x86 (a multi trainer battle), which reads the same sizes
}


# Black 2 commands the code match gets wrong the other way, read from their handlers: Black's command
# they are. Black's fades are one function called with (mode, colour) - modes 0/2 in, 1/3 out (0/1
# quick), colour 0 black, 1 white - so their handlers differ only in two values, which the match leaves out
IS_BLACKS = {
    0x1A3: 0x1AD,   # 0x021ab2f8: fade (0, 0), InBlackQ (Black has it as 0x1AD and 0x1B2, one code)
    0x1A8: 0x1B2,   # 0x021ab2c8: InBlackQ's other entry (Black 0x021b28e0)
    0x1AD: 0x1B7,   # 0x021ab418: fade (2, 1), InWhite - not Black's 0x1AD, InBlackQ
    0x1AE: 0x1B8,   # 0x021ab448: fade (3, 1), OutWhite - not Black's 0x1AE, OutBlackQ
}


def write(opmap, r2):
    opmap = {k: v for k, v in opmap.items() if k not in NOT_BLACKS}
    opmap.update(IS_BLACKS)
    ext = json.load(open(os.path.join(HERE, 'b2_ext_param_reads.json')))
    L = ['// Generated by tools/pokemon_world/bw/b2_opmap.py - edit that script, not this file.\n',
         '// Black 2\'s script commands for the interpreter (src/bw_script.c).\n\n',
         '// Black 2 opcode -> Black\'s opcode, or 0x8000 + Black 2\'s for its own commands (0xFFFF: no handler)\n',
         'static const u16 sB2OpMap[%d] =\n{\n' % len(r2)]
    for op in range(len(r2)):
        e = r2['0x%X' % op]
        v = 0xFFFF if e['handler'] == '0x00000000' else opmap.get(op, 0x8000 + op)
        L.append('    [0x%03X] = 0x%04X,\n' % (op, v))
    L.append('};\n\n// Black 2\'s own commands: their parameter sizes (bytes in order, 0-terminated), by Black 2 opcode\n'
             'static const u8 sB2ParamSizes[%d][8] =\n{\n' % len(r2))
    for op in range(len(r2)):
        e = r2['0x%X' % op]
        if e['handler'] == '0x00000000' or op in opmap or not e['reads']:
            continue
        seq = max(e['reads'], key=lambda s: sum(size(x) for x in s))   # the longest path (0x24F reads 6 in every script)
        L.append('    [0x%03X] = {%s},\n' % (op, ', '.join(str(size(x)) for x in seq[:7]) or '0'))
    L.append('};\n\n// Black 2\'s area commands (1000 on): the set each zone uses (0 none)\n')
    zone_set = {}
    for k, st in ext.items():
        for z in st['zones']:
            zone_set[z] = int(k)
    nz = max(zone_set) + 1
    L.append('static const u8 sB2ZoneCmdSet[%d] =\n{\n' % nz)
    for z in sorted(zone_set):
        L.append('    [%d] = %d,\n' % (z, zone_set[z]))
    nmax = max(len(st['ops']) for st in ext.values())
    L.append('};\n\n// set -> its commands\' parameter sizes (opcode 1000 + n), 0-terminated\n'
             'static const u8 sB2AreaParamSizes[%d][%d][8] =\n{\n' % (len(ext) + 1, nmax))
    for k in sorted(ext, key=int):
        st = ext[k]
        L.append('    [%s] = { // overlays %s\n' % (k, st['overlays']))
        for n, (op, e) in enumerate(sorted(st['ops'].items(), key=lambda t: int(t[0]))):
            if not e['reads']:
                L.append('        {0},\n')
                continue
            seq = max(e['reads'], key=lambda s: sum(size(x) for x in s))
            L.append('        {%s},\n' % (', '.join(str(size(x)) for x in seq[:7]) or '0'))
        L.append('    },\n')
    L.append('};\n')
    open(os.path.join(REPO, 'src/data/b2_ops.h'), 'w').write(''.join(L))
    json.dump({'0x%X' % k: '0x%X' % v for k, v in sorted(opmap.items())}, open(os.path.join(HERE, 'b2_opmap.json'), 'w'), indent=0)
    # for the importer's script scanners (bw/scripts.py): Black 2's own commands' and area commands'
    # parameter sizes, so they can step over them
    own = {}
    for op in range(len(r2)):
        e = r2['0x%X' % op]
        if e['handler'] == '0x00000000' or op in opmap or not e['reads']:
            continue
        own['0x%X' % op] = [size(x) for x in max(e['reads'], key=lambda q: sum(size(x) for x in q))]
    area = {}
    for k, st in ext.items():
        for n, (op, e) in enumerate(sorted(st['ops'].items(), key=lambda t: int(t[0]))):
            sz = [size(x) for x in max(e['reads'], key=lambda q: sum(size(x) for x in q))] if e['reads'] else []
            area.setdefault(str(1000 + n), {})[k] = sz
    json.dump({'own': own, 'area': area, 'zone_set': {str(z): v for z, v in sorted(zone_set.items())}},
              open(os.path.join(HERE, 'b2_sizes.json'), 'w'), indent=0)
    print('wrote src/data/b2_ops.h: %d of %d commands are Black\'s' % (len(opmap), sum(1 for e in r2.values() if e['handler'] != '0x00000000')))


if __name__ == '__main__':
    import sys
    if sys.argv[1:] == ['--saved']:
        saved = {int(k, 16): int(v, 16) for k, v in json.load(open(os.path.join(HERE, 'b2_opmap.json'))).items()}
        write(saved, json.load(open(os.path.join(HERE, 'b2_param_reads.json'))))
    else:
        m, r2 = match()
        write(m, r2)
