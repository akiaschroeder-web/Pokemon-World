"""Pokémon World: every Black 2 script checked without playing - what src/bw_script.c would skip or get wrong.

Walks every branch of every script (bw/scripts.py every_instruction) and lists:
  - commands with no handler (Black's, Black 2's own, Black 2's area commands), and those ignored on purpose
  - actors a scene moves that aren't on the map and no ActorNew brings in
  - items / Pokemon with no expansion counterpart, trainers / flags / variables out of our range
  - messages missing from their text file
then the skipped commands by place, so the story's places can be fixed first.

PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/audit_scripts.py [out.txt]   (Black 2's ROM in ~/roms/b2)
Black 1 (GAME=black, PW_BLACK_ROM set): not checked yet.
"""
import sys, glob, os, re, collections, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
os.chdir(os.path.abspath(os.path.join(HERE, '..', '..', '..')))
import import_bw as I
from bw import scripts
GAME = os.environ.get('GAME', 'b2')
romp = glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0] if GAME == 'b2' else os.environ['PW_BLACK_ROM']
rom = I.Rom(romp); I.apply_game_names()
B2 = GAME == 'b2'
src = open('src/bw_script.c').read()
inc = ''.join(open(f).read() for f in sorted(glob.glob('src/bw_cmds_*.inc')))
# --- which commands we run
i = src.index('static bool8 BwScript_Native(void)'); j = src.index('        default:\n            BW_TRACE("[bw] skip %x', i)
native = src[i:j] + inc
handled = {int(x, 16) for x in re.findall(r'case (0x[0-9A-Fa-f]+)\s*:', native)}
noop = set()
for m in re.finditer(r'((?:case 0x[0-9A-Fa-f]+\s*:\s*)+)break;', native):
    noop |= {int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', m.group(1))}
i = src.index('static bool32 B2OwnOp('); j = src.index('\n}\n', i)
own_body = src[i:j]
own_handled = {int(x, 16) for x in re.findall(r'case (0x[0-9A-Fa-f]+)\s*:', own_body)}
own_noop = set()
for m in re.finditer(r'((?:case 0x[0-9A-Fa-f]+\s*:\s*)+)return TRUE;', own_body):
    own_noop |= {int(x, 16) for x in re.findall(r'0x[0-9A-Fa-f]+', m.group(1))}
# --- tables
def arr(name):
    t = open('src/data/%s_vm_tables.h' % ('b2' if B2 else 'bw')).read()
    k = t.index('static const u16 %s[] =' % name)
    body = t[t.index('{', k) + 1:t.index('};', k)]
    if '[' in body:      # designated: [n] = X; the rest are 0
        d = {int(a): b for a, b in re.findall(r'\[(\d+)\]\s*=\s*(\w+)', body)}
        return [d.get(n, '0') for n in range(max(d) + 1)]
    return [x.strip() for x in body.split(',') if x.strip()]
items = arr('sB2Items' if B2 else 'sBwItems'); species = arr('sB2Species' if B2 else 'sBwSpecies')
trc = 814 if B2 else int(re.search(r'define UNOVA_TRAINERS_COUNT (\d+)', open('include/constants/opponents_unova.h').read()).group(1))
FLAGS = 0x1000 if B2 else int(re.search(r'define UNOVA_FLAGS_COUNT\s+(0x[0-9A-Fa-f]+|\d+)', open('include/constants/flags.h').read()).group(1), 0)
VARS = 0x200 if B2 else int(re.search(r'define UNOVA_VARS_COUNT\s+(0x[0-9A-Fa-f]+|\d+)', open('include/constants/vars.h').read()).group(1), 0)
TEMPS = int(re.search(r'define BW_TEMP_VARS\s+(0x[0-9A-Fa-f]+|\d+)', src).group(1), 0)
# --- zones, people, text
narc = rom.narc('a/0/5/7')
places = [I.text_plain(s) for s in I.decode_text(rom.narc('a/0/0/2')[I.PLACE_NAMES])]
nz = len(rom.narc('a/0/1/2')[0]) // 0x30
story = rom.narc('a/0/0/3')
INAME = [I.text_plain(x) for x in I.decode_text(rom.narc('a/0/0/2')[64 if B2 else 54])]
DELIB = {0x262, 0x263, 0x264, 0x266, 0x2D3, 0x275, 0x29F}
tcount = {}
def ntext(f):
    if f not in tcount:
        try: tcount[f] = len(I.decode_text(story[f]))
        except Exception: tcount[f] = -1
    return tcount[f]
byfile = {}
ent = rom.narc('a/1/2/5')
u16 = lambda b, o: b[o] | b[o + 1] << 8
for z in range(nz):
    Z = I.Zone(rom, z)
    e = ent[Z.entities]
    nf, nn = e[4], e[5]
    ids = {u16(e, 8 + 0x14 * nf + 0x24 * k) for k in range(nn)}
    rec = byfile.setdefault(Z.scripts, {'zones': [], 'actors': set(), 'text': Z.text})
    rec['zones'].append(z); rec['actors'] |= ids
    rec.setdefault('place', places[Z.place] if Z.place < len(places) else '?')
OPN = {}   # names, for the report
for m in re.finditer(r'case (0x[0-9A-Fa-f]+)\s*:\s*(?:\{[^\n]*?)?//\s*(\w+)', native):
    OPN.setdefault(int(m.group(1), 16), m.group(2))
ACTOR = {0x64: 0, 0x6A: 0, 0x6D: 0, 0x7B: 0, 0x67: 0, 0x247: 0, 0x49: 3}
OWN_ACTOR = {0x250: 0, 0x24F: 0}
ITEM = {0xB5: 0, 0xB6: 0, 0xB7: 0, 0xB8: 0, 0xB9: 0, 0xBA: 0, 0x50: 0}
SPECIES = {0x10C: 1, 0x10E: 1, 0x10F: 1, 0x178: 0, 0xAB: 0, 0x24D: 0, 0x58: 1}
TRAINER = {0x85: (0, 1), 0x94: (0, 1)}
FLAGOPS = {0x23: 0, 0x24: 0, 0x25: 0}
VAROPS = {0x19: (0,), 0x28: (0,), 0x29: (0, 1), 0x09: (0,)}
F = collections.defaultdict(lambda: collections.defaultdict(list))   # kind -> key -> [where]
def note(kind, key, where):
    F[kind][key].append(where)
for f, d in enumerate(narc):
    scripts.set_zone(byfile[f]['zones'][0] if f in byfile and byfile[f]['zones'] else None)
    try: es = scripts.entries(d)
    except Exception: continue
    if len(es) > 3000: continue
    rec = byfile.get(f)
    place = rec['place'] if rec else 'global file %d' % f
    made = set()
    insts = []
    for k, e in enumerate(es):
        try: insts.append((k + 1, scripts.every_instruction(d, [e])))
        except Exception: pass
    for k, seq in insts:
        for op, a in seq:
            if op == 0x69 and len(a) > 3: made.add(a[3])
    for k, seq in insts:
        w = '%s f%d s%d' % (place, f, k)
        for op, a in seq:
            if op >= 0x10000:
                o = op - 0x10000
                if o >= 1000: note('area command skipped', o, w)
                elif o in DELIB: note('Black 2 command ignored on purpose', o, w)
                elif o not in own_handled: note('Black 2 command skipped (no handler)', o, w)
                elif o in own_noop: note('Black 2 command ignored on purpose', o, w)
                if o in OWN_ACTOR and rec:
                    act = a[OWN_ACTOR[o]]
                    if act < 0x4000 and act not in (0xFE, 0xFF) and act not in rec['actors'] and act not in made:
                        note('actor not on the map', (place, act), w + ' op %x' % o)
                continue
            if op not in handled: note('Black command skipped (no handler)', op, w)
            elif op in noop: note('Black command ignored on purpose', op, w)
            if op in ACTOR and rec and len(a) > ACTOR[op]:
                act = a[ACTOR[op]]
                if act < 0x4000 and act not in (0xFE, 0xFF) and act not in rec['actors'] and act not in made:
                    note('actor not on the map', (place, act), w + ' op %x' % op)
            if op in ITEM and len(a) > ITEM[op]:
                it = a[ITEM[op]]
                if 0 < it < 0x4000 and (it >= len(items) or items[it] in ('0', 'ITEM_NONE')):
                    note('item with no expansion counterpart', '%d %s' % (it, INAME[it] if it < len(INAME) else '?'), w)
            if op in SPECIES and len(a) > SPECIES[op]:
                sp = a[SPECIES[op]]
                if 0 < sp < 0x4000 and (sp >= len(species) or species[sp] in ('0', 'SPECIES_NONE')):
                    note('Pokemon with no counterpart', sp, w)
            if op in TRAINER:
                for ix in TRAINER[op]:
                    t = a[ix]
                    if 0 < t < 0x4000 and t >= trc: note('trainer out of range', t, w)
            if op in FLAGOPS:
                fl = a[0]
                if 0 < fl < 0x4000 and fl >= FLAGS: note('flag out of range', fl, w)
            if op in VAROPS:
                for ix in VAROPS[op]:
                    if ix < len(a):
                        v = a[ix]
                        if 0x4000 <= v < 0x8000 and v >= 0x4000 + VARS: note('var out of range', v, w)
                        if 0x8000 <= v < 0xC000 and v >= 0x8000 + TEMPS: note('temp var out of range', v, w)
            if op in scripts.MESSAGES:
                fi, mi = scripts.MESSAGES[op]
                tf = a[fi] if fi is not None else 1024
                if tf == 1024: tf = rec['text'] if rec else None
                if tf is not None and tf < 0x4000 and a[mi] < 0x4000:
                    n = ntext(tf)
                    if n >= 0 and a[mi] >= n: note('message missing from its text file', (tf, a[mi]), w)
out = []
for kind in sorted(F):
    d = F[kind]
    out.append('== %s: %d distinct, %d uses' % (kind, len(d), sum(len(v) for v in d.values())))
    for key, ws in sorted(d.items(), key=lambda kv: -len(kv[1])):
        nm = OPN.get(key, '') if kind.startswith('Black command') and isinstance(key, int) else ''
        ks = ('0x%X' % key) if isinstance(key, int) and 'command' in kind else str(key)
        pl = sorted({w.split(' f')[0] for w in ws})
        out.append('  %-10s %-26s %4d uses  %s' % (ks, nm[:26], len(ws), ', '.join(pl[:6]) + (' +%d' % (len(pl) - 6) if len(pl) > 6 else '')))
byplace = collections.defaultdict(collections.Counter)
for kind in ('Black 2 command skipped (no handler)', 'area command skipped', 'Black command skipped (no handler)'):
    for key, ws in F[kind].items():
        for w in ws:
            byplace[w.split(' f')[0]]['%s0x%X' % ('A' if kind.startswith('area') else '', key)] += 1
out.append('== skipped commands by place')
for pl, c in sorted(byplace.items(), key=lambda kv: -sum(kv[1].values())):
    out.append('  %-24s %4d  %s' % (pl, sum(c.values()), ' '.join('%s:%d' % kv for kv in c.most_common(8))))
open(sys.argv[1] if len(sys.argv) > 1 else 'build/script_audit_%s.txt' % GAME, 'w').write('\n'.join(out) + '\n')
print('\n'.join(l for l in out if l.startswith('==')))
