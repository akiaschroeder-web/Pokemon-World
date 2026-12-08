"""Pokémon World: give Sinnoh its own flags (the Sinnoh flag split).

The Sinnoh port was built on Emerald and reused Emerald's flag numbers: item balls, hidden items, hide flags,
story flags kept in Hoenn trainers' "beaten" flags, a few vars. Sharing them, one region's story changed the
other's. This finds every flag and var number a Sinnoh map (or src/sinnoh_specials.c) uses that something
outside Sinnoh also uses, and moves Sinnoh's onto numbers of its own:

  - flags in Sinnoh's range, FLAG_SINNOH_START (0x3000) on, kept in their own save sector
    (include/pw_extra_save.h); hidden items in its hidden-item id range (SINNOH_HIDDEN_ITEM_ID_BASE);
  - a name only Sinnoh uses gets a new value in include/constants/flags_sinnoh.h (its old #define in flags.h
    is removed); a name Hoenn uses too gets a Sinnoh copy, FLAG_SN_<name>, written into Sinnoh's files;
  - FLAG_SYS_GAME_CLEAR in Sinnoh becomes FLAG_SN_GAME_CLEAR (set by GameClear in Sinnoh);
  - the shared vars get Sinnoh copies on free vars.

usage: python3 tools/pokemon_world/sinnoh_flag_split.py [--check]
  --check: change nothing; list any number Sinnoh still shares (exit 1 if there is one).
It also writes tools/pokemon_world/sinnoh_flag_split.json: the moves (old number -> new), which the save
conversion (src/pw_extra_save.c, sSinnohFlagMoves) is generated from.
"""
import collections, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
from import_swsh import our_values  # noqa: E402

os.chdir(os.path.join(os.path.dirname(__file__), '..', '..'))
CHECK = '--check' in sys.argv
TOK = re.compile(r'\b((?:FLAG|VAR)_[A-Z0-9_]+)\b')
HEADERS = ['constants/global.h', 'constants/flags.h', 'constants/vars.h', 'constants/opponents.h']
INIT_FILES = {'new_game.inc'}            # sets every region's starting flags: not a use of its own
SHARED_OK = re.compile(r'^(FLAG_TEMP_|VAR_TEMP_|VAR_0x|VAR_RESULT|VAR_FACING|VAR_LAST_|VAR_SPECIAL|VAR_OBJ_GFX_ID_'
                       r'|FLAG_SYS_(?!GAME_CLEAR)|FLAG_BADGE|FLAG_SINNOH_BADGE|FLAG_SINNOH_VISITED|FLAG_VISITED'
                       r'|FLAG_RECEIVED_POKEDEX|FLAG_HIDDEN_ITEMS_START|FLAG_DAILY_|VAR_DAYS|VAR_POKELOT|VAR_ICE_STEP'
                       r'|VAR_PW_|FLAG_PW_|FLAG_WORLD_TRAVEL|FLAG_ENABLE_SHIP|FLAG_LANDMARK_|FLAG_SAFE_FOLLOWER'
                       r'|VAR_SN_|VAR_SINNOH_|FLAG_SN_GAME_CLEAR|FLAG_IS_CHAMPION)')
OTHER_OK = {'FLAG_SINNOH_START', 'FLAG_SINNOH_COUNT'}   # the range itself (src/pw_extra_save.c)
SHARED_VARS = ['VAR_ELITE_4_STATE', 'VAR_MAUVILLE_GYM_STATE', 'VAR_SLATEPORT_FAN_CLUB_STATE', 'VAR_STARTER_MON']
FREE_VARS = ['VAR_UNUSED_0x40F7', 'VAR_UNUSED_0x40F8', 'VAR_UNUSED_0x40F9', 'VAR_UNUSED_0x40FA']


def sinnoh_sections():
    ids = [m['id'] for m in json.load(open('src/data/region_map/region_map_sections.json'))['map_sections']]
    return set(ids[ids.index('MAPSEC_TWINLEAF_TOWN'):ids.index('MAPSEC_SN_POKEMON_MANSION') + 1])


def classify_maps():
    sn = sinnoh_sections()
    reg = {}
    for mj in glob.glob('data/maps/*/map.json'):
        base = os.path.basename(os.path.dirname(mj))
        m = json.load(open(mj))
        if base.endswith(('_Hns', '_Frlg', '_Swsh')) or base.startswith('Unova_'):
            reg[base] = 'other'
        else:
            reg[base] = 'sinnoh' if m.get('region_map_section') in sn else 'hoenn'
            if m.get('region_map_section') == 'MAPSEC_NONE':
                reg[base] = 'none'
    # a map without a section (an upstairs flat, a lighthouse) goes with its town
    towns = {b.split('_')[0] for b, r in reg.items() if r == 'sinnoh'}
    for base, r in reg.items():
        if r == 'none':
            reg[base] = 'sinnoh' if base.split('_')[0] in towns else 'hoenn'
    return reg


def sinnoh_files(reg):
    files = []
    for base, r in reg.items():
        if r == 'sinnoh':
            files += [f for f in (f'data/maps/{base}/map.json', f'data/maps/{base}/scripts.inc') if os.path.exists(f)]
    return files + ['src/sinnoh_specials.c']


def other_files(reg):
    files = []
    for base, r in reg.items():
        if r != 'sinnoh':
            files += [f for f in (f'data/maps/{base}/map.json', f'data/maps/{base}/scripts.inc') if os.path.exists(f)]
    files += [f for f in glob.glob('data/scripts/*.inc') if os.path.basename(f) not in INIT_FILES]
    files += ['data/event_scripts.s']
    files += [f for f in glob.glob('src/*.c') + glob.glob('src/*.inc') if not os.path.basename(f).startswith('sinnoh_')]
    return files


def tokens(files):
    use = collections.defaultdict(set)
    for f in files:
        for t in TOK.findall(open(f, errors='ignore').read()):
            use[t].add(f)
    return use


def trainer_flags(files):
    """The 'beaten' flag numbers of the trainers these files battle (or check)."""
    names = set()
    for f in files:
        names |= set(re.findall(r'\b(TRAINER_[A-Z0-9_]+)\b', open(f, errors='ignore').read()))
    return names


def main():
    reg = classify_maps()
    sfiles, ofiles = sinnoh_files(reg), other_files(reg)
    suse, ouse = tokens(sfiles), tokens(ofiles)
    otrainers = trainer_flags([f for f in ofiles if f.startswith('data/maps')])
    vals = our_values(set(suse) | set(ouse), HEADERS)
    trainer_ids = our_values(otrainers, HEADERS)
    tstart = our_values(['TRAINER_FLAGS_START'], HEADERS)['TRAINER_FLAGS_START']

    def kind(t):
        return 'VAR' if t.startswith('VAR') else 'FLAG'

    # the numbers something outside Sinnoh uses, by kind
    taken = collections.defaultdict(set)
    for t in ouse:
        if t in vals and t not in OTHER_OK:
            taken[kind(t)].add(vals[t])
    for t, i in trainer_ids.items():
        if 0 <= i < 0x400:
            taken['FLAG'].add(tstart + i)

    clash = []
    for t in sorted(suse):
        if t not in vals or SHARED_OK.match(t):
            continue
        if t.startswith('FLAG_SYS_GAME_CLEAR'):
            clash.append(t)
            continue
        if vals[t] >= 0x4000 and kind(t) == 'FLAG':
            continue
        if vals[t] in taken[kind(t)]:
            clash.append(t)
    # Sinnoh names on one number between them (the port's leftovers): each gets its own too
    same = collections.defaultdict(set)
    for t in suse:
        if t in vals and kind(t) == 'FLAG' and not SHARED_OK.match(t) and vals[t] < 0x4000 and not t.startswith('FLAG_SYS'):
            same[vals[t]].add(t)
    for v, names in same.items():
        if len(names) > 1:
            clash += sorted(n for n in names if n not in clash)
    if CHECK:
        for t in clash:
            print('shared:', t, hex(vals[t]), sorted(ouse.get(t, []))[:3])
        print(len(clash), 'Sinnoh names on numbers used outside Sinnoh (or by another Sinnoh name)')
        sys.exit(1 if clash else 0)
    if not clash:
        print('nothing shared: Sinnoh is already split')
        return
    # (run once: it numbers what it moves from 0; a later run would need to start after flags_sinnoh.h's last)
    assert 'FLAG_SINNOH_START + 0x' not in open('include/constants/flags_sinnoh.h').read(), 'already split once'
    apply(reg, sfiles, suse, ouse, vals, sorted(set(clash)))


OWN_OK = {'src/debug.c'}   # a Sinnoh name used here too is still Sinnoh's


def hidden_item_names(sfiles):
    names = set()
    for f in sfiles:
        if f.endswith('map.json'):
            for e in json.load(open(f)).get('bg_events', []):
                if e.get('type') == 'hidden_item':
                    names.add(e['flag'])
    return names


def apply(reg, sfiles, suse, ouse, vals, clash):
    hidden = hidden_item_names(sfiles)
    defines = open('include/constants/flags.h').read()
    out, moves, renames = [], [], {}
    k = h = 0
    for t in clash:
        if t.startswith('VAR'):
            continue
        own = not (set(ouse.get(t, [])) - OWN_OK)
        if t == 'FLAG_SYS_GAME_CLEAR':
            new = 'FLAG_SN_GAME_CLEAR'
        elif own:
            new = t
        else:
            new = 'FLAG_SN_' + t[len('FLAG_'):] if not t.startswith('FLAG_SN_') else t + '_SN'
        if new != t:
            renames[t] = new
        if t in hidden:
            out.append(f'#define {new:<64} (FLAG_HIDDEN_ITEMS_START + SINNOH_HIDDEN_ITEM_ID_BASE + 0x{h:02X})')
            moves.append([t, vals[t], f'SINNOH_HIDDEN_FLAGS_START + 0x{h:02X}', 0x3000 + 0x300 + h])
            h += 1
        else:
            out.append(f'#define {new:<64} (FLAG_SINNOH_START + 0x{k:03X})')
            moves.append([t, vals[t], f'FLAG_SINNOH_START + 0x{k:03X}', 0x3000 + k])
            k += 1
        if own and new == t:
            # drop the old definition (flags.h)
            defines, n = re.subn(r'^#define\s+' + re.escape(t) + r'\b.*\n', '', defines, flags=re.M)
            assert n == 1, (t, n)
    assert k <= 0x300 and h <= 0x100, (k, h)
    # vars: Sinnoh copies on free vars
    vdefs = []
    for v, free in zip(SHARED_VARS, FREE_VARS):
        if v in suse:
            renames[v] = 'VAR_SN_' + v[len('VAR_'):]
            vdefs.append(f'#define {renames[v]:<40} {free}')
    hdr = ["// Generated by tools/pokemon_world/sinnoh_flag_split.py: Sinnoh's own flags (the Sinnoh flag split).",
           '// They live in their own save sector (include/pw_extra_save.h). Edit the tool, not this file.',
           '#ifndef GUARD_CONSTANTS_FLAGS_SINNOH_H', '#define GUARD_CONSTANTS_FLAGS_SINNOH_H', '',
           '#define FLAG_SINNOH_START               0x3000', '#define FLAG_SINNOH_COUNT               0x400',
           '#define SINNOH_HIDDEN_FLAGS_START       (FLAG_SINNOH_START + 0x300)',
           "// a Sinnoh hidden item's id in the map events (13 bits): its flag is SINNOH_HIDDEN_FLAGS_START + id - base",
           '#define SINNOH_HIDDEN_ITEM_ID_BASE      0x1F00', ''] + out + ['', '#endif // GUARD_CONSTANTS_FLAGS_SINNOH_H', '']
    open('include/constants/flags_sinnoh.h', 'w').write('\n'.join(hdr))
    open('include/constants/flags.h', 'w').write(defines)
    if vdefs:
        vh = open('include/constants/vars.h').read()
        marker = '#endif // GUARD_CONSTANTS_VARS_H'
        vh = vh.replace(marker, "// Pokémon World: Sinnoh's own copies of vars it shared with Hoenn (tools/pokemon_world/sinnoh_flag_split.py)\n"
                        + '\n'.join(vdefs) + '\n\n' + marker)
        open('include/constants/vars.h', 'w').write(vh)
    # Sinnoh's files use the new names
    pat = re.compile(r'\b(' + '|'.join(map(re.escape, sorted(renames, key=len, reverse=True))) + r')\b')
    changed = 0
    for f in sfiles:
        s = open(f).read()
        s2 = pat.sub(lambda m: renames[m.group(1)], s)
        if s2 != s:
            open(f, 'w').write(s2)
            changed += 1
    # a renamed flag the new game sets for Sinnoh's maps: set the Sinnoh copy too
    ng = open('data/scripts/new_game.inc').read()
    for old, new in renames.items():
        if old.startswith('FLAG') and old != 'FLAG_SYS_GAME_CLEAR':
            ng = re.sub(r'^(\s*)setflag ' + re.escape(old) + r'\b.*$', lambda m: m.group(0) + f'\n{m.group(1)}setflag {new}', ng, flags=re.M)
    open('data/scripts/new_game.inc', 'w').write(ng)
    json.dump({'moves': moves, 'renames': renames}, open('tools/pokemon_world/sinnoh_flag_split.json', 'w'), indent=1)
    # the save conversion's table
    rows = [f'    {{0x{old:04X}, {new}}},   // {name}' for name, old, new, _ in moves if name != 'FLAG_SYS_GAME_CLEAR']
    open('src/data/sinnoh_flag_moves.h', 'w').write(
        '// Generated by tools/pokemon_world/sinnoh_flag_split.py: where each Sinnoh flag was before the split, and\n'
        '// where it is now (src/pw_extra_save.c copies them over once, for a save with Sinnoh progress).\n'
        'static const u16 sSinnohFlagMoves[][2] =\n{\n' + '\n'.join(rows) + '\n};\n')
    print(f'{k} flags + {h} hidden items moved, {len(renames)} names renamed in {changed} Sinnoh files')


if __name__ == '__main__':
    main()
