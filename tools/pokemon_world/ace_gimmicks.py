#!/usr/bin/env python3
"""Pokémon World: which battles of the important trainers use Mega Evolution, Z-Moves and Gigantamax,
and which Gym Leader team a visitor meets. Run from the repo root; writes src/data/pw_ace_trainers.h,
read by src/pw_ace_gimmicks.c.

Important trainers: Gym Leaders, rivals, evil team admins and bosses, the Elite Four and Champions
(Emerald's Frontier Brains are set in src/frontier_util.c). For each of their battles:
  - the ace (the highest level, the last of a tie) gets one mechanic, chosen in the game when the
    team is built (src/pw_ace_gimmicks.c), so a team raised for a visitor still gets one. Galar's own
    characters Gigantamax first (as they do in Sword and Shield), everyone else, the characters from
    other regions who appear in Galar included, Mega Evolves first; then a signature Z-Move, then the
    other one. Any trainer can use any of the three: the order only says which comes first;
  - a FINAL battle (a rival's or an evil team boss's last battles, every Elite Four and Champion
    battle) also gives the mechanics the ace didn't use to other team members that fit them, one each;
  - a Champion uses every mechanic, its Pokémon's own or not: a type Z-Crystal, a plain Dynamax and a
    Tera Type where no Pokémon has its own (a Mega still needs a Pokémon that can Mega Evolve);
  - Terastallization counts as a Pokémon's own only for Ogerpon and Terapagos;
  - a per-trainer choice says which form a Pokémon with several takes (Charizard, Raichu, Garchomp).
A Gym Leader with several teams (the first, then rematches) gives a player from another region one of
the rematch teams (sVisitorGymTeams).
"""
import os
import re
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'src', 'data', 'pw_ace_trainers.h')

FILES = ['trainers.party', 'trainers_frlg.party', 'trainers_hns.party', 'trainers_unova.party', 'trainers_swsh.party']
HNS_KANTO = {'LTSURGE', 'ERIKA', 'SABRINA', 'JANINE', 'BLAINE', 'BROCK', 'MISTY', 'BLUE', 'RED'}


def class_names():
    names = {}
    paths = [os.path.join(ROOT, 'src', 'battle_main.c')]
    paths += [os.path.join(ROOT, 'src', 'data', f) for f in os.listdir(os.path.join(ROOT, 'src', 'data')) if f.startswith('trainer_classes')]
    for p in paths:
        for m in re.finditer(r'\[(TRAINER_CLASS_\w+)\]\s*=\s*\{\s*_\("([^"]*)"\)', open(p, encoding='utf-8').read()):
            names[m.group(1)] = m.group(2)
    return names


def parse():
    cls = class_names()
    out = []
    for fn in FILES:
        text = open(os.path.join(ROOT, 'src', 'data', fn), encoding='utf-8').read()
        blocks = re.split(r'^=== (\w+) ===\n', text, flags=re.M)
        for i in range(1, len(blocks), 2):
            tid, body = blocks[i], blocks[i + 1]
            parts = body.strip('\n').split('\n\n')
            head = parts[0]

            def get(k):
                m = re.search(r'^' + k + r': *(.*)$', head, re.M)
                return m.group(1).strip() if m else ''
            c = get('Class')
            levels = []
            for p in parts[1:]:
                lv = re.search(r'^Level: *(\d+)', p, re.M)
                if p.strip():
                    levels.append(int(lv.group(1)) if lv else 100)
            out.append(dict(file=fn, id=tid, name=get('Name'), cls=cls.get(c, c), ace=max(levels) if levels else 0))
    return out


def region(t):
    f, n = t['file'], t['name'].upper()
    if t['id'] == 'TRAINER_PW_LEAF_MT_SILVER':
        return 'REGION_KANTO'
    if f == 'trainers.party':
        return 'REGION_SINNOH' if t['id'].startswith('TRAINER_SN_') else 'REGION_HOENN'
    if f == 'trainers_frlg.party':
        return 'REGION_KANTO'
    if f == 'trainers_hns.party':
        return 'REGION_KANTO' if n in HNS_KANTO else 'REGION_JOHTO'
    if f == 'trainers_unova.party':
        return 'REGION_UNOVA'
    return 'REGION_GALAR'


# characters from other regions who appear in Galar's battles (they keep their own region's habits)
GALAR_GUESTS = {'ALAN', 'ASH', 'BRENDAN', 'CYNTHIA', 'DAWN', 'ETHAN', 'FELIPEMX', 'GREEN', 'HILDA', 'IRIS', 'LANCE',
                'MAY', 'PCL.G', 'RED', 'STEVEN', 'AGATHA', 'BRUNO', 'LORELEI', 'BROCK', 'MISTY', 'GOH', 'LEAF', 'ANDO'}

RIVALS = {'WALLY', 'BRENDAN', 'MAY', 'BARRY', 'BEDE', 'MARNIE', 'HOP', 'KLARA', 'AVERY', 'SILVER', 'CHEREN', 'BIANCA', 'TERRY'}


def role(t):
    """Gym, Rival, Admin, Boss, EliteFour, Champion, or None"""
    c, n = t['cls'].lower(), t['name'].upper()
    if 'grunt' in n.lower():
        return None
    if c in ('leader', 'leader frlg'):
        return 'Gym'
    if 'elite four' in c:
        return 'EliteFour'
    if 'champion' in c:
        return 'Champion'
    if c in ('rival early frlg', 'rival late frlg', 'rs protag'):
        return 'Rival'
    if c == 'rival':
        if n in RIVALS:
            return 'Rival'
        if n == 'LEON':
            return 'Champion'
        if n == 'ADMIN':
            return 'Admin'
        return None
    if c == '{pkmn} trainer':
        if n in RIVALS:
            return 'Rival'
        if n == 'N':
            return 'Boss'
        if n in ('CYNTHIA', 'RED', 'GREEN', 'ETHAN', 'KRIS', 'LEAF'):   # Ethan/Kris at Meteor Falls, Leaf on Mt. Silver
            return 'Champion'
        return None
    if c == 'rocket admin':
        return 'Boss' if n == 'GIOVANNI' else 'Admin'
    if c in ('aqua admin', 'magma admin', 'commander'):
        return 'Admin'
    if c == 'macro cosmos':
        return 'Boss' if n == 'ROSE' else ('Admin' if n in ('OLENA', 'OLEANA') else None)
    if c in ('aqua leader', 'magma leader', 'boss', 'boss frlg'):
        return 'Boss'
    if c == 'team plasma':
        return 'Boss' if n in ('N', 'GHETSIS') else None
    if c == 'team rocket frlg' and n == 'ADMIN':
        return 'Admin'
    return None


# Per-trainer assignments (the user's list): (region, 'FRLG'/'HNS' for that game's file, or None, NAME, roles or None, scope, [(target, mechanic, value)])
#   scope: 'all' battles, or 'final' (the battles marked final)
#   target: a species (its strongest Pokémon of that species, any form), or 'ACE'
#   mechanic: MEGA (value 'FIRST'/'SECOND'), Z (value: a Z-Crystal, or None for its own type's Z-Crystal;
#   it's taught a move of that type if it has none), DYNAMAX (plain), GMAX, TERA (value: a type, or None for its own first type),
#   NONE (no mechanics in these battles at all)
K, J, H, S, U, G = 'REGION_KANTO', 'REGION_JOHTO', 'REGION_HOENN', 'REGION_SINNOH', 'REGION_UNOVA', 'REGION_GALAR'
GYM, E4, CHAMP, BOSS, ADMIN, RIVAL = ('Gym',), ('EliteFour',), ('Champion',), ('Boss',), ('Admin',), ('Rival',)
DIRECTIVES = [
    ('FRLG', 'KOGA', GYM, 'all', [('ACE', 'Z', 'ITEM_POISONIUM_Z')]),
    ('FRLG', 'BLAINE', GYM, 'all', [('ACE', 'Z', 'ITEM_FIRIUM_Z')]),
    ('HNS', 'BROCK', GYM, 'all', [('ACE', 'TERA', 'TYPE_STEEL')]),         # later Kanto's Brock (no Steelix on his team)
    (K, 'JANINE', GYM, 'all', [('ACE', 'TERA', 'TYPE_DARK')]),
    (K, 'ERIKA', GYM, 'all', [('VICTREEBEL', 'MEGA', 'FIRST')]),
    (K, 'BLUE', GYM, 'all', [('PIDGEOT', 'MEGA', 'FIRST'), ('EXEGGUTOR', 'Z', None), ('ARCANINE', 'DYNAMAX', None), ('RHYPERIOR', 'TERA', None)]),
    (K, 'TERRY', CHAMP, 'all', [('EXEGGUTOR', 'Z', None), ('ARCANINE', 'DYNAMAX', None), ('RHYDON', 'TERA', None)]),   # FireRed's Blue
    (J, 'FALKNER', GYM, 'all', [('PIDGEOT', 'MEGA', 'FIRST')]),
    (J, 'BUGSY', GYM, 'all', [('SCIZOR', 'MEGA', 'FIRST')]),
    (J, 'WHITNEY', GYM, 'all', [('MILTANK', 'DYNAMAX', None)]),
    (J, 'CHUCK', GYM, 'all', [('POLIWRATH', 'DYNAMAX', None)]),
    (J, 'CLAIR', GYM, 'all', [('KINGDRA', 'TERA', 'TYPE_DRAGON')]),
    (J, 'KOGA', E4, 'all', [('ACE', 'Z', 'ITEM_POISONIUM_Z')]),
    (None, 'GIOVANNI', None, 'all', [('NIDOKING', 'DYNAMAX', None), ('KANGASKHAN', 'MEGA', 'FIRST')]),
    (J, 'PROTON', ADMIN, 'all', [('WEEZING', 'Z', 'ITEM_POISONIUM_Z')]),
    (J, 'PETREL', ADMIN, 'all', [('MAGCARGO', 'DYNAMAX', None)]),
    (J, 'ARIANA', ADMIN, 'all', [(None, 'NONE', None)]),
    (H, 'SHELLY', ADMIN, 'all', [(None, 'NONE', None)]),
    (H, 'PHOEBE', E4, 'all', [('SABLEYE', 'MEGA', 'FIRST')]),
    (H, 'GLACIA', E4, 'all', [('GLALIE', 'MEGA', 'FIRST')]),
    (H, 'WALLACE', None, 'all', [('MILOTIC', 'TERA', 'TYPE_DRAGON'), ('GYARADOS', 'MEGA', 'FIRST'), ('WHISCASH', 'DYNAMAX', None)]),  # the Delta Episode's
    (H, 'STEVEN', CHAMP, 'all', [('METAGROSS', 'MEGA', 'FIRST')]),   # Hoenn's Champion (TRAINER_WALLACE's battle)
    (H, 'ETHAN', CHAMP, 'all', [('FERALIGATR', 'MEGA', 'FIRST'), ('TYPHLOSION', 'Z', 'ITEM_FIRIUM_Z'), ('GYARADOS', 'DYNAMAX', None), ('TOGEKISS', 'TERA', 'TYPE_FAIRY')]),
    (H, 'KRIS', CHAMP, 'all', [('MEGANIUM', 'MEGA', 'FIRST'), ('TYPHLOSION', 'Z', 'ITEM_FIRIUM_Z'), ('GYARADOS', 'DYNAMAX', None), ('TOGEKISS', 'TERA', 'TYPE_FAIRY')]),
    (K, 'LEAF', CHAMP, 'all', [('VENUSAUR', 'MEGA', 'FIRST')]),
    (S, 'GARDENIA', GYM, 'all', [('ROSERADE', 'TERA', 'TYPE_POISON')]),
    (S, 'WAKE', GYM, 'all', [('LUDICOLO', 'DYNAMAX', None)]),
    (S, 'VOLKNER', GYM, 'all', [('RAICHU', 'MEGA', 'SECOND'), ('ELECTIVIRE', 'DYNAMAX', None)]),
    (S, 'BARRY', RIVAL, 'all', [('ACE', 'Z', None)]),
    (S, 'BARRY', RIVAL, 'final', [('STARAPTOR', 'MEGA', 'FIRST'), ('SNORLAX', 'GMAX', None)]),
    (S, 'CYRUS', BOSS, 'all', [('HONCHKROW', 'TERA', 'TYPE_DARK'), ('HOUNDOOM', 'MEGA', 'FIRST')]),
    (S, 'MARS', ADMIN, 'all', [('PURUGLY', 'TERA', 'TYPE_NORMAL')]),
    (S, 'SATURN', ADMIN, 'all', [('TOXICROAK', 'Z', 'ITEM_FIGHTINIUM_Z')]),
    (S, 'JUPITER', ADMIN, 'all', [('SKUNTANK', 'DYNAMAX', None)]),
    (U, 'CHILI', GYM, 'all', [('ACE', 'TERA', 'TYPE_WATER')]),     # Pansear: weak to Water
    (U, 'CILAN', GYM, 'all', [('ACE', 'TERA', 'TYPE_FIRE')]),      # Pansage: weak to Fire
    (U, 'CRESS', GYM, 'all', [('ACE', 'TERA', 'TYPE_GRASS')]),     # Panpour: weak to Grass
    (U, 'LENORA', GYM, 'all', [('ACE', 'Z', 'ITEM_NORMALIUM_Z')]),
    (U, 'BURGH', GYM, 'all', [('ACE', 'Z', 'ITEM_BUGINIUM_Z')]),
    (U, 'ELESA', GYM, 'all', [('ACE', 'DYNAMAX', None)]),
    (U, 'SKYLA', GYM, 'all', [('ACE', 'TERA', 'TYPE_FLYING')]),
    (U, 'BRYCEN', GYM, 'all', [('ACE', 'DYNAMAX', None)]),
    (U, 'IRIS', GYM, 'all', [('ACE', 'DYNAMAX', None)]),
    (U, 'DRAYDEN', GYM, 'all', [('ACE', 'DYNAMAX', None)]),
    (U, 'MARSHAL', E4, 'all', [('ACE', 'Z', 'ITEM_FIGHTINIUM_Z')]),
    (U, 'ALDER', CHAMP, 'all', [('VANILLUXE', 'TERA', 'TYPE_STEEL'), ('ESCAVALIER', 'DYNAMAX', None), ('VOLCARONA', 'Z', 'ITEM_BUGINIUM_Z')]),
    (U, 'N', BOSS, 'final', [('ZEKROM', 'Z', 'ITEM_ELECTRIUM_Z'), ('RESHIRAM', 'Z', 'ITEM_FIRIUM_Z'), ('ZOROARK', 'TERA', 'TYPE_DARK'), ('KLINKLANG', 'DYNAMAX', None)]),
    (U, 'GHETSIS', BOSS, 'all', [('HYDREIGON', 'DYNAMAX', None), ('EELEKTROSS', 'MEGA', 'FIRST'), ('COFAGRIGUS', 'TERA', 'TYPE_GHOST'), ('SEISMITOAD', 'Z', 'ITEM_WATERIUM_Z')]),
    (G, 'PIERS', GYM, 'all', [(None, 'NONE', None)]),
    (G, 'KLARA', None, 'all', [('SLOWBRO', 'DYNAMAX', None)]),
    (G, 'AVERY', None, 'all', [('SLOWBRO', 'DYNAMAX', None), ('SLOWKING', 'DYNAMAX', None)]),
]

# which form a Pokémon with several takes, per trainer: (species, choice)
CHOICES = {
    ('REGION_GALAR', 'LEON'): ('SPECIES_CHARIZARD', 'PW_CHOICE_GMAX'),
    ('REGION_KANTO', 'RED'): ('SPECIES_CHARIZARD', 'PW_CHOICE_MEGA_FIRST'),     # Mega X
    ('REGION_GALAR', 'RED'): ('SPECIES_CHARIZARD', 'PW_CHOICE_MEGA_FIRST'),
    ('REGION_GALAR', 'ALAN'): ('SPECIES_CHARIZARD', 'PW_CHOICE_MEGA_FIRST'),
    ('REGION_KANTO', 'TERRY'): ('SPECIES_CHARIZARD', 'PW_CHOICE_MEGA_SECOND'),  # FireRed's Blue: Mega Y
    ('REGION_KANTO', 'LT. SURGE'): ('SPECIES_RAICHU', 'PW_CHOICE_MEGA_FIRST'),  # Mega X
    ('REGION_KANTO', 'LTSURGE'): ('SPECIES_RAICHU', 'PW_CHOICE_MEGA_FIRST'),
    ('REGION_HOENN', 'WATTSON'): ('SPECIES_RAICHU', 'PW_CHOICE_MEGA_SECOND'),   # Mega Y
    ('REGION_SINNOH', 'CYNTHIA'): ('SPECIES_GARCHOMP', 'PW_CHOICE_MEGA_SECOND'),  # Mega Z
    ('REGION_UNOVA', 'CYNTHIA'): ('SPECIES_GARCHOMP', 'PW_CHOICE_MEGA_SECOND'),
    ('REGION_GALAR', 'CYNTHIA'): ('SPECIES_GARCHOMP', 'PW_CHOICE_MEGA_SECOND'),
}


def main():
    trainers = [t for t in parse() if role(t)]
    for t in trainers:
        t['region'], t['role'] = region(t), role(t)

    # a rival's final battles: its strongest, unless it is the region's Champion too (FireRed's Blue)
    # (an evil team boss's final battles likewise: its strongest)
    best = defaultdict(int)
    champs = {(t['region'], t['name'].upper()) for t in trainers if t['role'] == 'Champion'}
    for t in trainers:
        if t['role'] in ('Rival', 'Boss'):
            best[(t['region'], t['name'].upper())] = max(best[(t['region'], t['name'].upper())], t['ace'])

    rows, directives = [], []
    for t in trainers:
        key = (t['region'], t['name'].upper())
        final = t['role'] in ('EliteFour', 'Champion') or (t['role'] in ('Rival', 'Boss') and key not in champs and t['ace'] == best[key])
        sp, ch = CHOICES.get(key, ('SPECIES_NONE', 'PW_CHOICE_DEFAULT'))
        flags = ['PW_ACE_FINAL'] if final else []
        if t['role'] == 'Champion':
            flags.append('PW_ACE_CHAMPION')   # every mechanic, unique to its Pokémon or not
        if t['role'] == 'Gym':
            flags.append('PW_ACE_GYM')
        if t['region'] == 'REGION_GALAR' and t['name'].upper() not in GALAR_GUESTS:
            flags.append('PW_ACE_PREFER_GMAX')
        if t['role'] in ('Admin', 'Boss'):
            flags.append('PW_ACE_SCALE')     # raised for a visitor, like the rivals
        rows.append((t['id'], t['region'], ' | '.join(flags) or '0', sp, ch, t['name'], t['role']))
        for reg, name, roles, scope, items in DIRECTIVES:
            files = {'FRLG': 'trainers_frlg.party', 'HNS': 'trainers_hns.party'}
            if name != t['name'].upper() or (roles and t['role'] not in roles):
                continue
            if reg in files and t['file'] != files[reg]:
                continue
            if reg and reg not in files and reg != t['region']:
                continue
            if scope == 'final' and not final:
                continue
            for target, mech, value in items:
                sp = 'SPECIES_NONE' if target in (None, 'ACE') else 'SPECIES_' + target
                if mech == 'MEGA':
                    val, item = ('PW_CHOICE_MEGA_SECOND' if value == 'SECOND' else 'PW_CHOICE_MEGA_FIRST'), 'ITEM_NONE'
                elif mech == 'Z':
                    val, item = '0', (value or 'ITEM_NONE')
                elif mech == 'TERA':
                    val, item = (value or 'TYPE_NONE'), 'ITEM_NONE'
                else:
                    val, item = '0', 'ITEM_NONE'
                directives.append((t['id'], sp, 'PW_DIR_' + mech, val, item, t['name']))

    # Gym Leaders with more than one team: the first (lowest ace) and its rematches
    gyms = defaultdict(list)
    for t in trainers:
        if t['role'] == 'Gym':
            gyms[(t['file'], t['region'], t['name'].upper())].append(t)
    gymRows = []
    for key, ts in sorted(gyms.items()):
        if len(ts) < 2:
            continue
        ts.sort(key=lambda t: (t['ace'], t['id']))
        rematches = [t['id'] for t in ts[1:]][:5]
        gymRows.append((ts[0]['id'], key[1], rematches, key[2]))

    with open(OUT, 'w') as f:
        f.write('// Generated by tools/pokemon_world/ace_gimmicks.py; do not edit.\n')
        f.write('// The important trainers\' battles: Mega Evolution, Z-Moves and Gigantamax (src/pw_ace_gimmicks.c).\n\n')
        f.write('static const struct PwAceTrainer sAceTrainers[] =\n{\n')
        for tid, reg, flags, sp, ch, name, r in rows:
            f.write(f'    {{{tid}, {reg}, {flags}, {sp}, {ch}}}, // {name} ({r})\n')
        f.write('};\n\n')
        f.write('// per-trainer assignments: {battle, species (SPECIES_NONE: the ace), mechanic, choice or Tera Type, Z-Crystal}\n')
        f.write('static const struct PwAceDirective sAceDirectives[] =\n{\n')
        for tid, sp, mech, val, item, name in directives:
            f.write(f'    {{{tid}, {sp}, {mech}, {val}, {item}}}, // {name}\n')
        f.write('};\n\n')
        f.write('// a Gym Leader\'s first team, and the rematch teams a player from another region meets instead\n')
        f.write('static const struct PwVisitorGymTeam sVisitorGymTeams[] =\n{\n')
        for first, reg, rem, name in gymRows:
            f.write(f'    {{{first}, {reg}, {{{", ".join(rem)}}}}}, // {name.title()}\n')
        f.write('};\n')
    print(len(directives), 'assignments;', len(rows), 'battles,', sum('FINAL' in r[2] for r in rows), 'final,', sum('SCALE' in r[2] for r in rows), 'scaled villain battles,', len(gymRows), 'gym leaders with rematches')


if __name__ == '__main__':
    main()
