#!/usr/bin/env python3
"""Pokémon World: the Alola story's trainers (Sevii Islands).

Writes their parties into src/data/trainers.party and their ids into include/constants/opponents.h,
both between "PW_ALOLA_TRAINERS" markers, right after the Delta Episode's. Their defeat flags are
FLAG_ALOLA_TRAINERS_START + n (src/battle_setup.c, GetTrainerFlagId).

Levels are fixed: the islands open after the player's first League. Gimmicks are written into the
parties (the Alola trainers are not in src/data/pw_ace_trainers.h): each ace one mechanic, the final
battles more, Kukui all four.

Run from the repo root:  python3 tools/pokemon_world/alola_trainers.py
"""
import os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
IV = 'IVs: 31 HP / 31 Atk / 31 Def / 31 SpA / 31 SpD / 31 Spe'

# the player's partner -> (Hau's starter line, Hau's Eeveelution, Kukui's starter)
STARTERS = {
    'ROWLET':  (('LITTEN', 'TORRACAT', 'INCINEROAR'), 'FLAREON', 'PRIMARINA'),
    'LITTEN':  (('POPPLIO', 'BRIONNE', 'PRIMARINA'), 'VAPOREON', 'DECIDUEYE'),
    'POPPLIO': (('ROWLET', 'DARTRIX', 'DECIDUEYE'), 'LEAFEON', 'INCINEROAR'),
}
SIG_Z = {'DECIDUEYE': ('DECIDIUM_Z', ['SPIRIT_SHACKLE', 'LEAF_BLADE', 'BRAVE_BIRD', 'SUCKER_PUNCH']),
         'INCINEROAR': ('INCINIUM_Z', ['DARKEST_LARIAT', 'FLARE_BLITZ', 'CROSS_CHOP', 'U_TURN']),
         'PRIMARINA': ('PRIMARIUM_Z', ['SPARKLING_ARIA', 'MOONBLAST', 'ICE_BEAM', 'PSYCHIC'])}


def mon(species, level, item=None, moves=None, tera=None, dynamax=False, gmax=False, ability=None):
    return dict(species=species, level=level, item=item, moves=moves, tera=tera, dynamax=dynamax, gmax=gmax,
                ability=ability)


TRAINERS = []   # (const, dict)


def T(const, name, cls, pic, gender, music, party, items='Full Restore / Full Restore', double=False):
    TRAINERS.append((const, dict(name=name, cls=cls, pic=pic, gender=gender, music=music, party=party, items=items,
                                 double=double)))


# ---------------------------------------------------------------- Hau (one team per partner the player took)
def hau_teams(stage):
    for p, ((h1, h2, h3), eevee, kukui) in STARTERS.items():
        H = ('HAU', 'TRAINER_CLASS_PKMN_TRAINER_1', 'TRAINER_PIC_PW_ALOLA_HAU', 'Male', 'TRAINER_ENCOUNTER_MUSIC_ALOLA_HAU')
        if stage == 1:
            T(f'HAU_1_{p}', *H, [mon(h1, 5)], items='')
        elif stage == 2:
            T(f'HAU_2_{p}', *H, [mon('NOIVERN', 54), mon('RAICHU_ALOLA', 54), mon(eevee, 54), mon(h2, 56)])
        elif stage == 3:
            T(f'HAU_3_{p}', *H,
              [mon('NOIVERN', 59), mon('CRABOMINABLE', 59), mon(eevee, 59),
               mon('RAICHU_ALOLA', 60, moves=['THUNDERBOLT', 'PSYCHIC', 'FOCUS_BLAST', 'NASTY_PLOT'], tera='ELECTRIC'),
               mon(h3, 61)])
        elif stage == 4:
            z, zm = SIG_Z[h3]
            T(f'HAU_4_{p}', *H,
              [mon('NOIVERN', 71), mon('CRABOMINABLE', 71), mon('TAUROS', 71, dynamax=True), mon(eevee, 71),
               mon('RAICHU_ALOLA', 72, moves=['THUNDERBOLT', 'PSYCHIC', 'FOCUS_BLAST', 'NASTY_PLOT'], tera='ELECTRIC'),
               mon(h3, 74, item=z, moves=zm)],
              items='Full Restore / Full Restore / Full Restore')
        else:
            kz, kzm = SIG_Z[kukui]
            T(f'KUKUI_{p}', 'KUKUI', 'TRAINER_CLASS_PKMN_PROF_FRLG', 'TRAINER_PIC_PW_ALOLA_KUKUI', 'Male', 'Intense',
              [mon('LYCANROC_MIDDAY', 72, moves=['STONE_EDGE', 'ACCELEROCK', 'CRUNCH', 'DRILL_RUN'], tera='ROCK'),
               mon('NINETALES_ALOLA', 72), mon('AERODACTYL', 72, item='AERODACTYLITE',
                                                 moves=['STONE_EDGE', 'EARTHQUAKE', 'CRUNCH', 'AERIAL_ACE']),
               mon('MAGNEZONE', 72), mon('SNORLAX', 72, gmax=True), mon(kukui, 75, item=kz, moves=kzm)],
              items='Full Restore / Full Restore / Full Restore / Full Restore')


for stage in range(1, 6):
    hau_teams(stage)

# ---------------------------------------------------------------- Trial Captains (their type's Z-Crystal on the ace)
CAP = ('TRAINER_CLASS_PW_CAPTAIN', 'Intense')
T('ILIMA', 'ILIMA', CAP[0], 'TRAINER_PIC_PW_ALOLA_ILIMA', 'Male', 'Cool',
  [mon('SMEARGLE', 55), mon('KOMALA', 55), mon('GUMSHOOS', 57, item='NORMALIUM_Z',
                                                 moves=['HYPER_FANG', 'CRUNCH', 'EARTHQUAKE', 'U_TURN'])])
T('KIAWE', 'KIAWE', CAP[0], 'TRAINER_PIC_PW_ALOLA_KIAWE', 'Male', 'Intense',
  [mon('ARCANINE', 55), mon('TALONFLAME', 55), mon('SALAZZLE', 56),
   mon('MAROWAK_ALOLA', 57, item='FIRIUM_Z', moves=['FLARE_BLITZ', 'SHADOW_BONE', 'BONEMERANG', 'WILL_O_WISP'])])
T('SOPHOCLES', 'SOPHOCLES', CAP[0], 'TRAINER_PIC_PW_ALOLA_SOPHOCLES', 'Male', 'Suspicious',
  [mon('TOGEDEMARU', 56), mon('GOLEM_ALOLA', 56), mon('MAGNEZONE', 56),
   mon('VIKAVOLT', 58, item='ELECTRIUM_Z', moves=['THUNDERBOLT', 'BUG_BUZZ', 'ENERGY_BALL', 'AIR_SLASH'])])
T('LANA', 'LANA', CAP[0], 'TRAINER_PIC_PW_ALOLA_LANA', 'Female', 'Girl',
  [mon('LANTURN', 56), mon('CLOYSTER', 56), mon('LAPRAS', 56),
   mon('ARAQUANID', 58, item='WATERIUM_Z', moves=['LIQUIDATION', 'LEECH_LIFE', 'CRUNCH', 'STICKY_WEB'])])
T('MALLOW', 'MALLOW', CAP[0], 'TRAINER_PIC_PW_ALOLA_MALLOW', 'Female', 'Girl',
  [mon('SHIINOTIC', 56), mon('LURANTIS', 56), mon('GOGOAT', 56),
   mon('TSAREENA', 58, item='GRASSIUM_Z', moves=['TROP_KICK', 'HIGH_JUMP_KICK', 'PLAY_ROUGH', 'U_TURN'])])
T('MINA', 'MINA', CAP[0], 'TRAINER_PIC_PW_ALOLA_MINA', 'Female', 'Girl',
  [mon('KLEFKI', 58), mon('GRANBULL', 58), mon('WIGGLYTUFF', 58),
   mon('RIBOMBEE', 60, item='FAIRIUM_Z', moves=['MOONBLAST', 'POLLEN_PUFF', 'PSYCHIC', 'QUIVER_DANCE'])])
T('ACEROLA', 'ACEROLA', CAP[0], 'TRAINER_PIC_PW_ALOLA_ACEROLA', 'Female', 'Girl',
  [mon('SABLEYE', 57), mon('DRIFBLIM', 57), mon('DHELMISE', 57),
   mon('MIMIKYU_DISGUISED', 59, item='MIMIKIUM_Z', moves=['PLAY_ROUGH', 'SHADOW_CLAW', 'SHADOW_SNEAK', 'SWORDS_DANCE'])])

# ---------------------------------------------------------------- Kahunas (a Z-Crystal on the ace)
KAH = 'TRAINER_CLASS_PW_KAHUNA'
T('HALA', 'HALA', KAH, 'TRAINER_PIC_PW_ALOLA_HALA', 'Male', 'Intense',
  [mon('PRIMEAPE', 58), mon('HARIYAMA', 58), mon('POLIWRATH', 58), mon('BEWEAR', 58),
   mon('CRABOMINABLE', 60, item='FIGHTINIUM_Z', moves=['CLOSE_COMBAT', 'ICE_HAMMER', 'EARTHQUAKE', 'STONE_EDGE'])])
T('OLIVIA', 'OLIVIA', KAH, 'TRAINER_PIC_PW_ALOLA_OLIVIA', 'Female', 'Intense',
  [mon('NOSEPASS', 59), mon('BOLDORE', 59), mon('GOLEM_ALOLA', 59), mon('CARBINK', 59),
   mon('LYCANROC_MIDNIGHT', 61, item='LYCANIUM_Z', moves=['STONE_EDGE', 'COUNTER', 'CRUNCH', 'DRILL_RUN'])])
T('NANU', 'NANU', KAH, 'TRAINER_PIC_PW_ALOLA_NANU', 'Male', 'Suspicious',
  [mon('SABLEYE', 61), mon('KROOKODILE', 61), mon('HONCHKROW', 61), mon('ABSOL', 61),
   mon('PERSIAN_ALOLA', 63, item='DARKINIUM_Z', moves=['DARK_PULSE', 'POWER_GEM', 'THUNDERBOLT', 'NASTY_PLOT'])])
T('HAPU', 'HAPU', KAH, 'TRAINER_PIC_PW_ALOLA_HAPU', 'Female', 'Intense',
  [mon('GOLURK', 63), mon('GASTRODON', 63), mon('FLYGON', 63), mon('DUGTRIO_ALOLA', 63),
   mon('MUDSDALE', 65, item='GROUNDIUM_Z', moves=['HIGH_HORSEPOWER', 'HEAVY_SLAM', 'ROCK_SLIDE', 'CLOSE_COMBAT'])])

# ---------------------------------------------------------------- Team Skull
SKULL = ('TRAINER_CLASS_PW_TEAM_SKULL', 'TRAINER_ENCOUNTER_MUSIC_ALOLA_SKULL')
GRUNTS = [
    ('GRUNT_KINDLE_1', 'M', [mon('ZUBAT', 50), mon('SALANDIT', 50), mon('GOLBAT', 52)]),
    ('GRUNT_KINDLE_2', 'F', [mon('MAREANIE', 51), mon('GRIMER_ALOLA', 51), mon('RATICATE_ALOLA', 52)]),
    ('GRUNT_CAPE', 'M', [mon('YUNGOOS', 52), mon('DROWZEE', 52), mon('GUMSHOOS', 53)]),
    ('GRUNT_BRIDGE', 'F', [mon('TRUBBISH', 53), mon('SALANDIT', 53), mon('TOXAPEX', 54)]),
    ('GRUNT_FOUR', 'M', [mon('GOLBAT', 54), mon('SANDSLASH_ALOLA', 55)]),
    ('GRUNT_MEADOW', 'F', [mon('FOMANTIS', 55), mon('MUK_ALOLA', 56)]),
    ('GRUNT_LOST_CAVE', 'M', [mon('HAUNTER', 56), mon('SALAZZLE', 56), mon('HYPNO', 57)]),
    ('GRUNT_WATER_PATH', 'F', [mon('TOXAPEX', 58), mon('GARBODOR', 58), mon('CROBAT', 59)]),
    ('GRUNT_GREEN_PATH', 'M', [mon('MUK_ALOLA', 58), mon('GOLBAT', 58), mon('ARIADOS', 59)]),
    ('GRUNT_OUTCAST', 'F', [mon('SALAZZLE', 59), mon('DROWZEE', 59), mon('RATICATE_ALOLA', 60)]),
    ('GRUNT_CANYON_ENTRANCE', 'M', [mon('GUMSHOOS', 61), mon('CROBAT', 61), mon('TOXAPEX', 62)]),
    ('GRUNT_CANYON', 'F', [mon('MUK_ALOLA', 62), mon('SALAZZLE', 62), mon('HYPNO', 62)]),
    ('GRUNT_TOWER', 'M', [mon('CROBAT', 63), mon('GARBODOR', 63), mon('GOLISOPOD', 64)]),
]
for const, g, party in GRUNTS:
    T(const, 'GRUNT', SKULL[0], f'TRAINER_PIC_PW_ALOLA_SKULL_GRUNT_{g}', 'Male' if g == 'M' else 'Female', SKULL[1],
      party, items='')
T('PLUMERIA', 'PLUMERIA', SKULL[0], 'TRAINER_PIC_PW_ALOLA_PLUMERIA', 'Female', SKULL[1],
  [mon('CROBAT', 62), mon('TOXAPEX', 62), mon('GARBODOR', 62), mon('MUK_ALOLA', 62),
   mon('SALAZZLE', 64, item='POISONIUM_Z', moves=['SLUDGE_BOMB', 'FLAMETHROWER', 'DRAGON_PULSE', 'NASTY_PLOT'])])
T('GUZMA', 'GUZMA', 'TRAINER_CLASS_BOSS_FRLG', 'TRAINER_PIC_PW_ALOLA_GUZMA', 'Male', SKULL[1],
  [mon('ARIADOS', 65), mon('MASQUERAIN', 65, dynamax=True), mon('VIKAVOLT', 65),
   mon('SCIZOR', 65, tera='STEEL'), mon('PINSIR', 65, item='PINSIRITE'),
   mon('GOLISOPOD', 67, item='BUGINIUM_Z', moves=['FIRST_IMPRESSION', 'LIQUIDATION', 'LEECH_LIFE', 'RAZOR_SHELL'])],
  items='Full Restore / Full Restore / Full Restore')

# ---------------------------------------------------------------- the Elite Four (final battles: every mechanic that fits)
E4 = ('Elite Four', 'Elite Four')
T('MOLAYNE', 'MOLAYNE', E4[0], 'TRAINER_PIC_PW_ALOLA_MOLAYNE', 'Male', E4[1],
  [mon('KLEFKI', 66), mon('BISHARP', 66, tera='DARK'), mon('MAGNEZONE', 66, dynamax=True),
   mon('METAGROSS', 66, item='METAGROSSITE'),
   mon('DUGTRIO_ALOLA', 68, item='STEELIUM_Z', moves=['IRON_HEAD', 'EARTHQUAKE', 'SUCKER_PUNCH', 'STONE_EDGE'])],
  items='Full Restore / Full Restore / Full Restore')
T('OLIVIA_E4', 'OLIVIA', E4[0], 'TRAINER_PIC_PW_ALOLA_OLIVIA', 'Female', E4[1],
  [mon('RELICANTH', 67), mon('CARBINK', 67), mon('GOLEM_ALOLA', 67, dynamax=True),
   mon('PROBOPASS', 67, tera='STEEL'), mon('AERODACTYL', 67, item='AERODACTYLITE'),
   mon('LYCANROC_MIDNIGHT', 69, item='LYCANIUM_Z', moves=['STONE_EDGE', 'COUNTER', 'CRUNCH', 'DRILL_RUN'])],
  items='Full Restore / Full Restore / Full Restore')
T('ACEROLA_E4', 'ACEROLA', E4[0], 'TRAINER_PIC_PW_ALOLA_ACEROLA', 'Female', E4[1],
  [mon('SABLEYE', 68, item='SABLENITE'), mon('DRIFBLIM', 68, dynamax=True), mon('DHELMISE', 68),
   mon('FROSLASS', 68, tera='GHOST'),
   mon('PALOSSAND', 70, item='GHOSTIUM_Z', moves=['SHADOW_BALL', 'EARTH_POWER', 'GIGA_DRAIN', 'SHORE_UP'])],
  items='Full Restore / Full Restore / Full Restore')
T('KAHILI', 'KAHILI', E4[0], 'TRAINER_PIC_PW_ALOLA_KAHILI', 'Female', E4[1],
  [mon('SKARMORY', 69, tera='STEEL'), mon('CROBAT', 69, dynamax=True), mon('ORICORIO_BAILE', 69),
   mon('MANDIBUZZ', 69), mon('ALTARIA', 69, item='ALTARIANITE'),
   mon('TOUCANNON', 71, item='FLYINIUM_Z', moves=['BEAK_BLAST', 'BULLET_SEED', 'ROCK_BLAST', 'KNOCK_OFF'])],
  items='Full Restore / Full Restore / Full Restore')

# ---------------------------------------------------------------- Part 2: Gladion at Pattern Bush
T('GLADION', 'GLADION', 'TRAINER_CLASS_PKMN_TRAINER_1', 'TRAINER_PIC_PW_ALOLA_GLADION', 'Male', 'Cool',
  [mon('CROBAT', 64), mon('ZOROARK', 64), mon('WEAVILE', 64), mon('LUCARIO', 64, item='LUCARIONITE'),
   mon('SILVALLY_NORMAL', 66, moves=['MULTI_ATTACK', 'CRUNCH', 'IRON_HEAD', 'FLAMETHROWER'], dynamax=True)],
  items='Full Restore / Full Restore / Full Restore')

# ---------------------------------------------------------------- output


def party_text(const, t):
    out = [f'=== TRAINER_PW_ALOLA_{const} ===', f'Name: {t["name"]}', f'Class: {t["cls"]}', f'Pic: {t["pic"]}',
           f'Gender: {t["gender"]}', f'Music: {t["music"]}']
    if t['items']:
        out.append(f'Items: {t["items"]}')
    out += [f'Double Battle: {"Yes" if t["double"] else "No"}', 'AI: Basic Trainer', '']
    for m in t['party']:
        line = f'SPECIES_{m["species"]}'
        if m['item']:
            line += f' @ ITEM_{m["item"]}'
        out.append(line)
        out.append(f'Level: {m["level"]}')
        if m['level'] > 20:
            out.append(IV)
        if m['tera']:
            out.append(f'Tera Type: TYPE_{m["tera"]}')
        if m['dynamax'] or m['gmax']:
            out.append('Dynamax Level: 10')
        if m['gmax']:
            out.append('Gigantamax: Yes')
        for mv in m['moves'] or []:
            out.append(f'- MOVE_{mv}')
        out.append('')
    return '\n'.join(out) + '\n'


def replace_block(path, text, after, comment):
    p = os.path.join(ROOT, path)
    s = open(p, encoding='utf-8').read()
    begin, end = f'{comment} BEGIN PW_ALOLA_TRAINERS', f'{comment} END PW_ALOLA_TRAINERS'
    block = f'{begin} (generated by tools/pokemon_world/alola_trainers.py)\n{text}{end}\n'
    if begin in s:
        s = re.sub(re.escape(begin) + r'.*?' + re.escape(end) + r'\n', lambda m: block, s, flags=re.S)
    else:
        i = s.index(after) + len(after)
        s = s[:i] + block + s[i:]
    open(p, 'w', encoding='utf-8').write(s)


def main():
    consts = ''.join(f'#define TRAINER_PW_ALOLA_{c:<34} (ALOLA_TRAINERS_START + {i})\n'
                     for i, (c, _) in enumerate(TRAINERS))
    consts = ('// Pokémon World: the Alola story\'s trainers (Sevii Islands), right after the Delta Episode\'s; their\n'
              '// defeat flags are FLAG_ALOLA_TRAINERS_START + n (src/battle_setup.c)\n'
              '#define ALOLA_TRAINERS_START       (DELTA_TRAINERS_END + 1)\n' + consts +
              f'#define ALOLA_TRAINERS_COUNT       {len(TRAINERS)}\n'
              '#define ALOLA_TRAINERS_END         (ALOLA_TRAINERS_START + ALOLA_TRAINERS_COUNT - 1)\n')
    replace_block('include/constants/opponents.h', consts,
                  '#define DELTA_TRAINERS_END         (DELTA_TRAINERS_START + DELTA_TRAINERS_COUNT - 1)\n', '//')
    p = os.path.join(ROOT, 'include/constants/opponents.h')
    s = open(p).read()
    s = s.replace('#define TRAINERS_COUNT_EMERALD     (DELTA_TRAINERS_END + 1)',
                  '#define TRAINERS_COUNT_EMERALD     (ALOLA_TRAINERS_END + 1)')
    s = s.replace('#define TRAINER_BW_SUBWAY_A        (DELTA_TRAINERS_END + 1)',
                  '#define TRAINER_BW_SUBWAY_A        (ALOLA_TRAINERS_END + 1)')
    s = s.replace('#define TRAINER_BW_SUBWAY_B        (DELTA_TRAINERS_END + 2)',
                  '#define TRAINER_BW_SUBWAY_B        (ALOLA_TRAINERS_END + 2)')
    open(p, 'w').write(s)
    parties = '\n'.join(party_text(c, t) for c, t in TRAINERS)
    # the party file is read top to bottom: ours go right after the last Delta Episode trainer
    p = os.path.join(ROOT, 'src/data/trainers.party')
    s = open(p, encoding='utf-8').read()
    begin, end = '/* BEGIN PW_ALOLA_TRAINERS', '/* END PW_ALOLA_TRAINERS */'
    if begin in s:
        s = re.sub(re.escape(begin) + r'.*?' + re.escape(end) + r'\n', '', s, flags=re.S)
    # after the last of the Delta range (TRAINER_PW_LEAF_MT_SILVER's party)
    i = s.index('=== TRAINER_PW_LEAF_MT_SILVER ===')
    j = s.find('\n=== ', i + 5)
    j = len(s) if j < 0 else j + 1
    block = f'{begin} (generated by tools/pokemon_world/alola_trainers.py) */\n{parties}{end}\n'
    s = s[:j] + block + s[j:]
    open(p, 'w', encoding='utf-8').write(s)
    print(len(TRAINERS), 'trainers')


if __name__ == '__main__':
    main()
