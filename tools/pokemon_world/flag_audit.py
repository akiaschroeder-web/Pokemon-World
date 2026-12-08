"""Pokémon World: which flag and var numbers do two regions share?

Every region's maps (and the shared scripts and C code that belong to one region) are read for the
FLAG_/VAR_ names they use and the trainers they battle; the names are turned into numbers with the
host compiler (constants), and any number two regions use is listed. Numbers every region shares on
purpose (system flags, temporary flags, the badge flags of each region...) are left out: see SHARED.

usage: python3 tools/pokemon_world/flag_audit.py [--json out.json]
Exit status 1 if anything is shared.
"""
import collections, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
from import_swsh import our_values  # noqa: E402

os.chdir(os.path.join(os.path.dirname(__file__), '..', '..'))
TOK = re.compile(r'\b((?:FLAG|VAR)_[A-Z0-9_]+)\b')
TRAINER = re.compile(r'\btrainerbattle\w*\s+(TRAINER_[A-Z0-9_]+)')
HEADERS = ['constants/global.h', 'constants/flags.h', 'constants/vars.h', 'constants/opponents.h',
           'constants/flags_hns.h', 'constants/flags_kanto.h', 'constants/flags_swsh.h']
# shared by every region on purpose
SHARED = re.compile(r'^(FLAG_TEMP_|VAR_TEMP_|VAR_0x|VAR_RESULT|VAR_FACING|VAR_LAST_|VAR_SPECIAL|VAR_OBJ_GFX_ID_'
                    r'|FLAG_SYS_(?!GAME_CLEAR)|FLAG_IS_CHAMPION|FLAG_HIDDEN_ITEMS_START|FLAG_DAILY_|VAR_DAYS'
                    r'|VAR_ICE_STEP|VAR_PW_|FLAG_PW_|FLAG_WORLD_TRAVEL|FLAG_SAFE_FOLLOWER|VAR_REPEL'
                    r'|VAR_UNUSED_0x40F|FLAG_RECEIVED_POKEDEX_FROM_BIRCH|VAR_POKELOT|VAR_TRAINER_CARD'
                    r'|FLAG_UNOVA_START|FLAG_SINNOH_START|FLAG_SINNOH_COUNT'
                    # the engine's own state, the same thing in every region
                    r'|FLAG_PENDING_DAYCARE_EGG|FLAG_HIDE_UNION_ROOM_PLAYER_|FLAG_OPENED_START_MENU|FLAG_HIDE_MAP_NAME_POPUP'
                    r'|FLAG_DONT_TRANSITION_MUSIC|VAR_CABLE_CLUB_STATE|VAR_SAFARI_ZONE_STATE|VAR_TRAINER_HILL_IS_ACTIVE'
                    # one thing in two regions on purpose: Kanto's badges (both eras), the event-ticket ships,
                    # One Island's story (FireRed's, still played after the time skip), the Town Map's landmarks
                    r'|FLAG_KANTO_BADGE|FLAG_SHOWN_(AURORA|MYSTIC|EON)_TICKET|FLAG_ENABLE_SHIP_|FLAG_LANDMARK_'
                    r'|VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F)')


def sinnoh_sections():
    ids = [m['id'] for m in json.load(open('src/data/region_map/region_map_sections.json'))['map_sections']]
    return set(ids[ids.index('MAPSEC_TWINLEAF_TOWN'):ids.index('MAPSEC_SN_POKEMON_MANSION') + 1])


def map_regions():
    sn = sinnoh_sections()
    reg, none = {}, []
    for mj in glob.glob('data/maps/*/map.json'):
        base = os.path.basename(os.path.dirname(mj))
        if base.endswith('_Hns'):
            reg[base] = 'hns'
        elif base.endswith('_Frlg'):
            reg[base] = 'frlg'
        elif base.endswith('_Swsh'):
            reg[base] = 'galar'
        elif base.startswith('Unova_'):
            reg[base] = 'unova'
        else:
            sec = json.load(open(mj)).get('region_map_section')
            if sec == 'MAPSEC_NONE':
                none.append(base)
            reg[base] = 'sinnoh' if sec in sn else 'hoenn'
    towns = {b.split('_')[0] for b, r in reg.items() if r == 'sinnoh'}
    for b in none:
        reg[b] = 'sinnoh' if b.split('_')[0] in towns else 'hoenn'
    return reg


def script_region(name):
    """A shared script or C file that belongs to one region (else None: the engine's, used by all)."""
    if name.startswith(('hns_', 'kanto_time_skip')):
        return 'hns'
    if name.startswith('swsh'):
        return 'galar'
    if name.startswith(('bw_', 'unova')):
        return 'unova'
    if 'frlg' in name or name in ('route23.inc', 'silphco_doors.inc', 'pokemon_mansion.inc', 'trainer_tower.inc',
                                  'seagallop.inc', 'pokemon_league.inc'):
        return 'frlg'
    if name.startswith('sinnoh'):
        return 'sinnoh'
    return None


def main():
    reg = map_regions()
    use = collections.defaultdict(lambda: collections.defaultdict(set))   # region -> name -> files
    trainers = collections.defaultdict(set)
    for base, r in reg.items():
        for f in (f'data/maps/{base}/map.json', f'data/maps/{base}/scripts.inc'):
            if os.path.exists(f):
                s = open(f, errors='ignore').read()
                for t in TOK.findall(s):
                    use[r][t].add(base)
                trainers[r] |= set(TRAINER.findall(s))
    for f in glob.glob('data/scripts/*.inc') + glob.glob('src/*.c'):
        r = script_region(os.path.basename(f))
        if r:
            for t in TOK.findall(open(f, errors='ignore').read()):
                use[r][t].add(os.path.basename(f))
    names = set().union(*[set(u) for u in use.values()])
    allt = set().union(*trainers.values())
    vals = our_values(names | allt | {'TRAINER_FLAGS_START', 'REGION_TRAINER_FLAGS_START', 'SAVEBLOCK1_TRAINER_FLAGS_COUNT',
                                      'UNOVA_TRAINERS_START', 'UNOVA_TRAINERS_END', 'GALAR_TRAINERS_START',
                                      'GALAR_TRAINERS_END', 'FLAG_UNOVA_TRAINERS_START'}, HEADERS)

    def trainer_flag(t):
        i = vals.get(t)
        if i is None:
            return None
        if vals['UNOVA_TRAINERS_START'] <= i <= vals['UNOVA_TRAINERS_END']:
            return vals['FLAG_UNOVA_TRAINERS_START'] + i - vals['UNOVA_TRAINERS_START']
        if vals['GALAR_TRAINERS_START'] <= i <= vals['GALAR_TRAINERS_END']:
            return None   # its own table (sGalarTrainerFlags), checked by its generator
        if i < vals['SAVEBLOCK1_TRAINER_FLAGS_COUNT']:
            return vals['TRAINER_FLAGS_START'] + i
        return vals['REGION_TRAINER_FLAGS_START'] + i - vals['SAVEBLOCK1_TRAINER_FLAGS_COUNT']

    by = collections.defaultdict(lambda: collections.defaultdict(set))   # (kind, value) -> region -> names
    for r, u in use.items():
        for t in u:
            if t in vals and not SHARED.match(t):
                by[('VAR' if t.startswith('VAR') else 'FLAG', vals[t])][r].add(t)
    for r, ts in trainers.items():
        for t in ts:
            v = trainer_flag(t)
            if v is not None:
                by[('FLAG', v)][r].add('trainer ' + t)
    shared = {k: v for k, v in by.items() if len(v) > 1}
    pairs = collections.Counter()
    for k, v in shared.items():
        pairs[(k[0],) + tuple(sorted(v))] += 1
    for p, n in sorted(pairs.items(), key=lambda x: -x[1]):
        print(f'{n:5d}  {p[0]:4s} {" + ".join(p[1:])}')
    print(len(shared), 'numbers used by more than one region')
    if '--json' in sys.argv:
        out = sys.argv[sys.argv.index('--json') + 1]
        json.dump([[k[0], k[1], {r: sorted(n) for r, n in v.items()}] for k, v in sorted(shared.items())],
                  open(out, 'w'), indent=1)
    sys.exit(1 if shared else 0)


if __name__ == '__main__':
    main()
