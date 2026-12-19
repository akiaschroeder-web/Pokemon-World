#!/usr/bin/env python3
"""Pokemon World: the Pokemon World Championships' entrants (worlds_roster.py) -> src/data/pw_worlds.h, for src/pw_worlds.c.

Everyone has six Pokemon at their best: perfect IVs, full EVs, a nature, ability and item that suit them, and the four moves
that do the most for them out of what they can learn. The species' and moves' numbers come from the game itself
(worlds_data.json: Web_DebugDumpBattleData's output, read with --data FILE).
Run from the repository root; it stops on any name the game doesn't know. --show prints the teams."""
import json, os, re, sys, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from worlds_roster import ROSTER

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, 'worlds_data.json')
read = lambda f: open(f, encoding='utf-8').read()


def enum(path, prefix):
    """name -> number of an enum (or #defines) whose members start with prefix"""
    out, v = {}, -1
    t = re.sub(r'/\*.*?\*/', '', read(path), flags=re.S)
    for line in t.split('\n'):
        line = line.split('//')[0].strip()
        if '=' in line or line.startswith('#define'):
            m = re.match(r'(?:#define\s+)?(\w+)\s*(?:=|\s)\s*([^,]+?),?$', line)
        else:
            m = re.match(r'(\w+)()\s*,?$', line)
        if not m:
            continue
        n, e = m.groups()
        if e:
            e = re.sub(r'\b([A-Za-z_]\w*)\b', lambda k: str(out.get(k.group(1), 'None')), e)
            try:
                w = eval(e)
            except Exception:
                continue
            if w is None:
                continue
            v = w
        else:
            v += 1
        out[n] = v
    return {k: v for k, v in out.items() if k.startswith(prefix)}


SP = enum('include/constants/species.h', 'SPECIES_')
MV = enum('include/constants/moves.h', 'MOVE_')
AB = enum('include/constants/abilities.h', 'ABILITY_')
IT = enum('include/constants/items.h', 'ITEM_')
TYPES = 'NONE NORMAL FIGHTING FLYING POISON GROUND ROCK BUG GHOST STEEL MYSTERY FIRE WATER GRASS ELECTRIC PSYCHIC ICE DRAGON DARK FAIRY'.split()

if '--data' in sys.argv:
    s, m = {}, {}
    for line in read(sys.argv[sys.argv.index('--data') + 1]).split('\n'):
        k = re.search(r'\[(d[sm])\] ([\d -]+)', line)
        if k:
            v = [int(x) for x in k.group(2).split()]
            (s if k.group(1) == 'ds' else m)[v[0]] = v[1:]
    json.dump({'species': s, 'moves': m}, open(DATA, 'w'), separators=(',', ':'))
D = json.load(open(DATA))
SD = {int(k): v for k, v in D['species'].items()}
MD = {int(k): v for k, v in D['moves'].items()}
ABN = {}
for n, v in AB.items():
    ABN.setdefault(v, n)
LEARN = json.load(open('src/data/pokemon/all_learnables.json'))

EFF = {  # attacker: (super effective, not very, none)
    'NORMAL': ('', 'ROCK STEEL', 'GHOST'), 'FIGHTING': ('NORMAL ROCK STEEL ICE DARK', 'FLYING POISON BUG PSYCHIC FAIRY', 'GHOST'),
    'FLYING': ('FIGHTING BUG GRASS', 'ROCK STEEL ELECTRIC', ''), 'POISON': ('GRASS FAIRY', 'POISON GROUND ROCK GHOST', 'STEEL'),
    'GROUND': ('POISON ROCK STEEL FIRE ELECTRIC', 'BUG GRASS', 'FLYING'), 'ROCK': ('FLYING BUG FIRE ICE', 'FIGHTING GROUND STEEL', ''),
    'BUG': ('GRASS PSYCHIC DARK', 'FIGHTING FLYING POISON GHOST STEEL FIRE FAIRY', ''), 'GHOST': ('GHOST PSYCHIC', 'DARK', 'NORMAL'),
    'STEEL': ('ROCK ICE FAIRY', 'STEEL FIRE WATER ELECTRIC', ''), 'FIRE': ('BUG STEEL GRASS ICE', 'ROCK FIRE WATER DRAGON', ''),
    'WATER': ('GROUND ROCK FIRE', 'WATER GRASS DRAGON', ''), 'GRASS': ('GROUND ROCK WATER', 'FLYING POISON BUG STEEL FIRE GRASS DRAGON', ''),
    'ELECTRIC': ('FLYING WATER', 'GRASS ELECTRIC DRAGON', 'GROUND'), 'PSYCHIC': ('FIGHTING POISON', 'STEEL PSYCHIC', 'DARK'),
    'ICE': ('FLYING GROUND GRASS DRAGON', 'STEEL FIRE WATER ICE', ''), 'DRAGON': ('DRAGON', 'STEEL', 'FAIRY'),
    'DARK': ('GHOST PSYCHIC', 'FIGHTING DARK FAIRY', ''), 'FAIRY': ('FIGHTING DRAGON DARK', 'POISON STEEL FIRE', '')}
REAL = list(EFF)


def eff(a, defs):
    r = 1
    for d in defs:
        s, w, n = (x.split() for x in EFF[a])
        r *= 2 if d in s else 0.5 if d in w else 0 if d in n else 1
    return r


# the attacks worth a slot (the game's numbers decide between them)
PHYS = set('''EXTREME_SPEED DOUBLE_EDGE BODY_SLAM RETURN FACADE CLOSE_COMBAT DRAIN_PUNCH SUPERPOWER BRICK_BREAK HIGH_JUMP_KICK CROSS_CHOP SACRED_SWORD
SKY_UPPERCUT BRAVE_BIRD ACROBATICS DRILL_PECK FLY AERIAL_ACE WING_ATTACK DUAL_WINGBEAT GUNK_SHOT POISON_JAB CROSS_POISON EARTHQUAKE HIGH_HORSEPOWER
DRILL_RUN STONE_EDGE ROCK_SLIDE HEAD_SMASH ROCK_BLAST MEGAHORN X_SCISSOR LEECH_LIFE U_TURN LUNGE SHADOW_CLAW PHANTOM_FORCE POLTERGEIST IRON_HEAD
METEOR_MASH GIGATON_HAMMER HEAVY_SLAM DOUBLE_IRON_BASH FLARE_BLITZ FIRE_PUNCH BITTER_BLADE SACRED_FIRE FIRE_LASH LIQUIDATION WATERFALL WAVE_CRASH
SURGING_STRIKES LEAF_BLADE WOOD_HAMMER POWER_WHIP SEED_BOMB HORN_LEECH GRAV_APPLE TROP_KICK BULLET_SEED WILD_CHARGE THUNDER_PUNCH VOLT_TACKLE BOLT_STRIKE
DOUBLE_SHOCK ZING_ZAP ZEN_HEADBUTT PSYCHO_CUT PSYCHIC_FANGS ICICLE_CRASH ICE_PUNCH ICE_SPINNER ICE_FANG ICICLE_SPEAR TRIPLE_AXEL DRAGON_CLAW OUTRAGE
DUAL_CHOP SCALE_SHOT GLAIVE_RUSH DRAGON_HAMMER CRUNCH KNOCK_OFF NIGHT_SLASH KOWTOW_CLEAVE THROAT_CHOP AURA_WHEEL WICKED_BLOW LASH_OUT DARKEST_LARIAT
PLAY_ROUGH SPIRIT_BREAK SPIRIT_SHACKLE DRAGON_DARTS FAKE_OUT'''.split())
SPEC = set('''HYPER_VOICE TRI_ATTACK BOOMBURST TERA_STARSTORM AURA_SPHERE FOCUS_BLAST SECRET_SWORD AIR_SLASH HURRICANE BLEAKWIND_STORM OBLIVION_WING
SLUDGE_BOMB SLUDGE_WAVE EARTH_POWER SANDSEAR_STORM POWER_GEM ANCIENT_POWER BUG_BUZZ SIGNAL_BEAM SHADOW_BALL MOONGEIST_BEAM INFERNAL_PARADE FLASH_CANNON
FLAMETHROWER HEAT_WAVE LAVA_PLUME MAGMA_STORM FIRE_BLAST MYSTICAL_FIRE FIERY_DANCE TORCH_SONG SURF SCALD HYDRO_PUMP SPARKLING_ARIA ENERGY_BALL GIGA_DRAIN
LEAF_STORM APPLE_ACID THUNDERBOLT DISCHARGE VOLT_SWITCH THUNDER OVERDRIVE WILDBOLT_STORM PSYCHIC PSYSHOCK EXTRASENSORY LUMINA_CRASH PSYSTRIKE MIST_BALL
LUSTER_PURGE ICE_BEAM BLIZZARD FREEZE_DRY DRAGON_PULSE DRACO_METEOR FICKLE_BEAM CLANGING_SCALES DARK_PULSE NIGHT_DAZE FIERY_WRATH MOONBLAST
DAZZLING_GLEAM'''.split())
# what they are really worth, where the number says too little or too much
WORTH = dict(SURGING_STRIKES=90, WICKED_BLOW=110, DRAGON_DARTS=100, FACADE=60, EXTREME_SPEED=105, ACROBATICS=60, U_TURN=78, VOLT_SWITCH=72, BULLET_SEED=60,
             ROCK_BLAST=60, ICICLE_SPEAR=60, SCALE_SHOT=60, TRIPLE_AXEL=95, DUAL_WINGBEAT=76, DUAL_CHOP=70, DOUBLE_IRON_BASH=120, KNOCK_OFF=92, OUTRAGE=78,
             DRACO_METEOR=92, LEAF_STORM=88, FOCUS_BLAST=78, BLIZZARD=70, THUNDER=70, HURRICANE=74, FIRE_BLAST=88, HYDRO_PUMP=86, HEAD_SMASH=78, GUNK_SHOT=90,
             STONE_EDGE=84, MEGAHORN=100, HIGH_JUMP_KICK=98, CLOSE_COMBAT=112, SUPERPOWER=88, SCALD=84, GIGA_DRAIN=82, LEECH_LIFE=84, DRAIN_PUNCH=84,
             POWER_WHIP=100, PHANTOM_FORCE=60, FLY=50, GIGATON_HAMMER=110, GLAIVE_RUSH=95, HEAVY_SLAM=70, POLTERGEIST=88, WAVE_CRASH=96, FREEZE_DRY=76,
             DOUBLE_SHOCK=70, ICE_SPINNER=80, FLARE_BLITZ=100, DOUBLE_EDGE=86, WOOD_HAMMER=100, BRAVE_BIRD=100, VOLT_TACKLE=100, WILD_CHARGE=86, FAKE_OUT=30, SKY_UPPERCUT=70)
SKILL_LINK = dict(BULLET_SEED=125, ROCK_BLAST=125, ICICLE_SPEAR=125)
SETUP_P = 'SHELL_SMASH DRAGON_DANCE SHIFT_GEAR VICTORY_DANCE SWORDS_DANCE BULK_UP COIL'.split()
SETUP_S = 'QUIVER_DANCE SHELL_SMASH NASTY_PLOT TAIL_GLOW CALM_MIND'.split()
HEAL = 'RECOVER ROOST SOFT_BOILED SLACK_OFF MILK_DRINK SYNTHESIS MOONLIGHT MORNING_SUN SHORE_UP STRENGTH_SAP'.split()
STATUS = 'SPORE SLEEP_POWDER WILL_O_WISP THUNDER_WAVE TOXIC LEECH_SEED STEALTH_ROCK YAWN LIGHT_SCREEN REFLECT SPIKES'.split()
SIGNATURE = dict(URSHIFU_RAPID_STRIKE='SURGING_STRIKES', MELMETAL='DOUBLE_IRON_BASH', KINGAMBIT='KOWTOW_CLEAVE', TINKATON='GIGATON_HAMMER', BAXCALIBUR='GLAIVE_RUSH',
                 CERULEDGE='BITTER_BLADE', SKELEDIRGE='TORCH_SONG', HOUNDSTONE='PHANTOM_FORCE', MORPEKO='AURA_WHEEL', TOXTRICITY='OVERDRIVE', TSAREENA='TROP_KICK',
                 ESPATHRA='LUMINA_CRASH', DRAGAPULT='DRAGON_DARTS', HYDRAPPLE='FICKLE_BEAM', KOMMO_O='CLANGING_SCALES', OBSTAGOON='KNOCK_OFF',
                 GRIMMSNARL='SPIRIT_BREAK', SIRFETCHD='CLOSE_COMBAT', TERRAKION='SACRED_SWORD', COBALION='SACRED_SWORD', VIRIZION='SACRED_SWORD',
                 KELDEO='SECRET_SWORD', LATIAS='MIST_BALL', LATIOS='LUSTER_PURGE', PRIMARINA='SPARKLING_ARIA', INCINEROAR='DARKEST_LARIAT',
                 DECIDUEYE='SPIRIT_SHACKLE', ENTEI='SACRED_FIRE', HEATRAN='MAGMA_STORM', ZEKROM='BOLT_STRIKE', PIKACHU='VOLT_TACKLE')
GOODABILITY = '''HUGE_POWER PURE_POWER SPEED_BOOST DROUGHT DRIZZLE SAND_STREAM SNOW_WARNING ELECTRIC_SURGE MISTY_SURGE UNSEEN_FIST DISGUISE MULTISCALE PROTEAN
LIBERO ADAPTABILITY TECHNICIAN SHEER_FORCE TINTED_LENS MAGIC_GUARD MAGIC_BOUNCE INTIMIDATE REGENERATOR MOXIE STANCE_CHANGE TERAVOLT TURBOBLAZE TOUGH_CLAWS
IRON_FIST STRONG_JAW MEGA_LAUNCHER SHARPNESS PUNK_ROCK STEELY_SPIRIT PRANKSTER BEAST_BOOST SERENE_GRACE GOOD_AS_GOLD PURIFYING_SALT UNAWARE FUR_COAT FLUFFY
WATER_BUBBLE THICK_FAT GUTS LEVITATE FLASH_FIRE WATER_ABSORB VOLT_ABSORB STORM_DRAIN LIGHTNING_ROD SAP_SIPPER MOLD_BREAKER NO_GUARD SKILL_LINK SNIPER DEFIANT
COMPETITIVE JUSTIFIED DOWNLOAD NATURAL_CURE MARVEL_SCALE POISON_HEAL COMPOUND_EYES DRY_SKIN FILTER SOLID_ROCK STURDY TRIAGE PIXILATE DAZZLING QUEENLY_MAJESTY
ZERO_TO_HERO ICE_FACE WIMP_OUT EMERGENCY_EXIT STATIC FLAME_BODY POISON_TOUCH CURSED_BODY EFFECT_SPORE TRACE SYNCHRONIZE INNER_FOCUS'''.split()
BADABILITY = 'TRUANT SLOW_START DEFEATIST KLUTZ STALL HONEY_GATHER ILLUMINATE RUN_AWAY PICKUP BALL_FETCH HEALER TELEPATHY SYMBIOSIS FRIEND_GUARD ANTICIPATION FOREWARN FRISK HUSTLE'.split()
ABILITY = dict(BRELOOM='TECHNICIAN', SCIZOR='TECHNICIAN', MACHAMP='NO_GUARD', GLISCOR='POISON_HEAL', GYARADOS='INTIMIDATE', STARAPTOR='INTIMIDATE',
               CONKELDURR='GUTS', HERACROSS='GUTS', ALAKAZAM='MAGIC_GUARD', CLEFABLE='MAGIC_GUARD', TOGEKISS='SERENE_GRACE', BLAZIKEN='SPEED_BOOST',
               NIDOKING='SHEER_FORCE', NIDOQUEEN='SHEER_FORCE', CLOYSTER='SKILL_LINK', TYRANITAR='SAND_STREAM', BLISSEY='NATURAL_CURE', MILOTIC='COMPETITIVE',
               URSARING='GUTS', SNORLAX='THICK_FAT', RAMPARDOS='SHEER_FORCE', BRAVIARY='DEFIANT', EXCADRILL='MOLD_BREAKER', HAXORUS='MOLD_BREAKER',
               LUCARIO='JUSTIFIED', GARCHOMP='ROUGH_SKIN', BISHARP='DEFIANT', KINGAMBIT='SUPREME_OVERLORD', DRAGAPULT='INFILTRATOR', PERSIAN_ALOLA='FUR_COAT',
               FERROTHORN='IRON_BARBS', ESPEON='MAGIC_BOUNCE', HONCHKROW='MOXIE', TOXICROAK='DRY_SKIN', MAGNEZONE='STURDY', SKARMORY='STURDY',
               ELECTIVIRE='MOTOR_DRIVE', HOUNDOOM='FLASH_FIRE', SHARPEDO='SPEED_BOOST', MAMOSWINE='THICK_FAT', GOTHITELLE='COMPETITIVE', SWELLOW='SCRAPPY')
STONE = dict(TYRANITAR='TYRANITARITE', BLASTOISE='BLASTOISINITE', MAWILE='MAWILITE', SWAMPERT='SWAMPERTITE', GOLURK='GOLURKITE', MALAMAR='MALAMARITE',
             CRABOMINABLE='CRABOMINITE', FALINKS='FALINKSITE', HAWLUCHA='HAWLUCHANITE', PINSIR='PINSIRITE', BANETTE='BANETTITE', STARAPTOR='STARAPTITE',
             BAXCALIBUR='BAXCALIBRITE', GOLISOPOD='GOLISOPITE', SCOVILLAIN='SCOVILLAINITE', CLEFABLE='CLEFABLITE', DRAGALGE='DRAGALGITE',
             HEATRAN='HEATRANITE', AMPHAROS='AMPHAROSITE', HERACROSS='HERACRONITE', SCIZOR='SCIZORITE', GARCHOMP='GARCHOMPITE', BLAZIKEN='BLAZIKENITE',
             GARDEVOIR='GARDEVOIRITE', LATIOS='LATIOSITE', METAGROSS='METAGROSSITE', SALAMENCE='SALAMENCITE', GYARADOS='GYARADOSITE', GENGAR='GENGARITE')
GMAX = set('''CHARIZARD VENUSAUR BLASTOISE BUTTERFREE MACHAMP GENGAR KINGLER LAPRAS SNORLAX GARBODOR MELMETAL CORVIKNIGHT DREDNAW COALOSSAL FLAPPLE
CENTISKORCH HATTERENE GRIMMSNARL ALCREMIE COPPERAJAH DURALUDON URSHIFU_RAPID_STRIKE RILLABOOM TOXTRICITY'''.split())
BASE = {'DARMANITAN_GALAR_STANDARD': 'DARMANITAN_GALAR', 'GOURGEIST_SUPER': 'GOURGEIST', 'ORICORIO_BAILE': 'ORICORIO', 'TOXTRICITY': 'TOXTRICITY_AMPED'}
BOOST = dict(NORMAL='SILK_SCARF', FIGHTING='BLACK_BELT', FLYING='SHARP_BEAK', POISON='POISON_BARB', GROUND='SOFT_SAND', ROCK='HARD_STONE', BUG='SILVER_POWDER',
             GHOST='SPELL_TAG', STEEL='METAL_COAT', FIRE='CHARCOAL', WATER='MYSTIC_WATER', GRASS='MIRACLE_SEED', ELECTRIC='MAGNET', PSYCHIC='TWISTED_SPOON',
             ICE='NEVER_MELT_ICE', DRAGON='DRAGON_FANG', DARK='BLACK_GLASSES', FAIRY='FAIRY_FEATHER')
CRYSTAL = {t: c + 'IUM_Z' for t, c in dict(
    BUG='BUGIN', DARK='DARKIN', DRAGON='DRAGON', ELECTRIC='ELECTR', FAIRY='FAIR', FIGHTING='FIGHTIN', FIRE='FIR', FLYING='FLYIN', GHOST='GHOST', GRASS='GRASS',
    GROUND='GROUND', ICE='IC', NORMAL='NORMAL', POISON='POISON', PSYCHIC='PSYCH', ROCK='ROCK', STEEL='STEEL', WATER='WATER').items()}


def stats(n):
    s = SD[SP['SPECIES_' + n]]
    return dict(hp=s[0], atk=s[1], df=s[2], spe=s[3], spa=s[4], spd=s[5], types=list(dict.fromkeys(TYPES[t] for t in s[6:8])),
                ab=[ABN[a][8:] for a in s[8:11] if a])


bst = lambda n: sum(SD[SP['SPECIES_' + n]][:6])
power = lambda m: MD[MV['MOVE_' + m]][0]
mtype = lambda m: TYPES[MD[MV['MOVE_' + m]][1]]


def pool_of(who, n):
    m = {x[5:] for x in LEARN.get(BASE.get(n, n)) or sys.exit('no learnset: %s (%s)' % (n, who))}
    return {x for x in m if 'MOVE_' + x in MV}


SPECIAL = ('NINETALES', 'TORKOAL', 'CAMERUPT', 'EXEGGUTOR')   # better that way than their numbers say
ODD = ('SMEARGLE', 'WOBBUFFET', 'SHUCKLE', 'SHEDINJA')   # their own sets, no gimmick


def build(who, n, used, held, need, tera=None, mega=None):
    """one Pokemon: moves, item, ability, nature, EVs. held: an item it must hold; need: types its moves must include"""
    s, pool, sig = stats(n), pool_of(who, n), SIGNATURE.get(n)
    if n == 'SMEARGLE':
        return dict(moves=['SPORE', 'SHELL_SMASH', 'EXTREME_SPEED', 'PLAY_ROUGH'], item=held or 'FOCUS_SASH', ability='TECHNICIAN', nature='JOLLY', evs='as')
    if n == 'WOBBUFFET':
        return dict(moves=['COUNTER', 'MIRROR_COAT', 'ENCORE', 'DESTINY_BOND'], item=held or 'LEFTOVERS', ability='SHADOW_TAG', nature='CALM', evs='hd')
    if n == 'SHUCKLE':
        return dict(moves=['TOXIC', 'STEALTH_ROCK', 'REST', 'ROCK_SLIDE'], item=held or 'LUM_BERRY', ability='STURDY', nature='CAREFUL', evs='hd')
    if n == 'SHEDINJA':
        return dict(moves=['PHANTOM_FORCE', 'SHADOW_SNEAK', 'X_SCISSOR', 'WILL_O_WISP'], item=held or 'FOCUS_SASH', ability='WONDER_GUARD', nature='ADAMANT', evs='as')
    # ability
    ab = ABILITY.get(n)
    if ab not in s['ab']:
        ab = min(s['ab'], key=lambda a: GOODABILITY.index(a) if a in GOODABILITY else 900 if a in BADABILITY else 400)

    def worth(m):
        v = MD[MV['MOVE_' + m]]
        if ab == 'SKILL_LINK' and m in SKILL_LINK:
            return SKILL_LINK[m]
        if ab == 'NO_GUARD':
            return v[0]
        if ab == 'TECHNICIAN' and 0 < v[0] <= 60 and m not in WORTH:
            return v[0] * 1.5
        return WORTH.get(m, v[0] * (v[3] or 100) / 100)

    atk, spa = s['atk'], s['spa']
    if mega:   # it fights as its Mega Evolution
        k = 'SPECIES_%s_MEGA%s' % (n, mega[-2:] if mega[-2] == '_' else '')
        if k in SP:
            _, atk, _, _, spa, _ = SD[SP[k]][:6]
    if ab in ('HUGE_POWER', 'PURE_POWER'):
        atk *= 2
    if n == 'AEGISLASH':
        atk = spa = 140
    if n == 'PALAFIN':
        atk = 160
    top = lambda kind: max([worth(m) for m in pool & kind if mtype(m) in s['types']] or [40])
    phys = n not in SPECIAL and sig in PHYS if sig or n in SPECIAL else atk * top(PHYS) >= spa * top(SPEC)
    both = min(atk, spa) >= 0.88 * max(atk, spa) and max(atk, spa) >= 95
    stab = 2 if ab == 'ADAPTABILITY' else 1.5
    val = {}
    for m in pool & (PHYS | SPEC):
        if ((m in PHYS) == phys or both) and m != 'FAKE_OUT':
            val[m] = worth(m) * (stab if mtype(m) in s['types'] else 1) * ((atk if m in PHYS else spa) / max(atk, spa))
    if sig:
        val[sig] = 400
    picks = []
    for t in list(dict.fromkeys(s['types'] + need)):
        c = [m for m in val if mtype(m) == t and worth(m) >= 50] or [m for m in val if mtype(m) == t]
        if not c and t in need:   # its other side, rather than nothing
            c = [m for m in pool & (PHYS | SPEC) if mtype(m) == t]
            val.update((m, worth(m) * 0.7) for m in c)
        if not c and t == tera:
            c, val['TERA_BLAST'] = ['TERA_BLAST'], 80
        if c:
            picks.append(max(c, key=lambda m: (val[m], m)))
    if sig and sig not in picks:
        picks.insert(0, sig)
    bulk = s['hp'] + s['df'] + s['spd']
    extra = []
    setups = [m for m in (SETUP_P if phys else SETUP_S) if m in pool]
    if setups and (s['spe'] >= 55 or bulk >= 300) and not held == 'ASSAULT_VEST':
        extra.append(setups[0])
    heal = [m for m in HEAL if m in pool]
    stat = [m for m in STATUS if m in pool]
    if heal and bulk >= 265 and not (extra and max(atk, spa) >= 115 and s['spe'] >= 90):
        extra.append(heal[0])
    elif not extra and (max(atk, spa) < 85 or bulk >= 330) and stat:
        extra.append(stat[0])
    extra = extra[:4 - max(2, min(3, len(picks)))]
    if ab == 'TECHNICIAN' and 'FAKE_OUT' in pool:
        extra = (['FAKE_OUT'] + extra)[:max(1, len(extra))]
    while len(picks) + len(extra) < 4:
        have = {mtype(m) for m in picks}
        c = [m for m in val if m not in picks and mtype(m) not in have]
        if not c:
            more = [m for m in setups[:1] + heal[:1] + stat if m not in extra] or [m for m in ['PROTECT', 'DOUBLE_TEAM'] if m in pool and m not in extra]
            if not more:
                break
            extra.append(more[0])
            continue

        def cover(m):
            gain = sum(max(0, eff(mtype(m), [d]) - max([eff(h, [d]) for h in have] or [1])) for d in REAL)
            return (val[m] * (1 + gain * 0.16), m)
        picks.append(max(c, key=cover))
    moves = (picks + extra)[:4]
    att = [m for m in moves if power(m)]
    sup = len(att) < 4
    mixed = len({m in PHYS for m in att if m in PHYS | SPEC}) > 1
    # item
    cand = []
    if n in ('PIKACHU', 'MAROWAK_ALOLA'):
        cand += ['LIGHT_BALL' if n == 'PIKACHU' else 'THICK_CLUB']
    if ab == 'POISON_HEAL' or (ab == 'GUTS' and phys):
        cand += ['FLAME_ORB' if ab == 'GUTS' else 'TOXIC_ORB']
    if 'SHELL_SMASH' in moves:
        cand += ['WHITE_HERB']
    if bulk < 235 and s['hp'] < 90:
        cand += ['FOCUS_SASH']
    if bulk >= 290:
        cand += ['BLACK_SLUDGE'] if 'POISON' in s['types'] else ['LEFTOVERS']
        cand += (['ROCKY_HELMET'] if s['df'] >= 100 else []) + ['SITRUS_BERRY']
    if not sup and bulk >= 250:
        cand += ['ASSAULT_VEST']
    if eff('ROCK', s['types']) >= 4:
        cand += ['HEAVY_DUTY_BOOTS']
    cand += ['LIFE_ORB', 'EXPERT_BELT', BOOST[mtype(picks[0])], 'LUM_BERRY', 'SITRUS_BERRY', 'LEFTOVERS', BOOST[s['types'][-1]], 'WIDE_LENS', 'QUICK_CLAW', 'SCOPE_LENS']
    item = held or next(i for i in cand if i not in used)
    # EVs: attack and speed, or HP and attack for the slow, or HP and a defence for a wall
    fast = s['spe'] >= 65 or 'DRAGON_DANCE' in moves or 'SHELL_SMASH' in moves
    wall = max(atk, spa) < 85 and bulk >= 300
    main = 'a' if phys else 'c'
    if wall:
        d = s['df'] >= s['spd']
        evs = 'h' + ('b' if d else 'd')
        nature = ('IMPISH' if phys else 'BOLD') if d else ('CAREFUL' if phys else 'CALM')
    else:
        evs = main + 's' if fast else 'h' + main
        if fast and s['spe'] >= 80:
            nature = ('NAIVE' if phys else 'HASTY') if mixed else 'JOLLY' if phys else 'TIMID'
        else:
            nature = ('LONELY' if phys else 'MILD') if mixed else 'ADAMANT' if phys else 'MODEST'
    return dict(moves=moves, item=item, ability=ab, nature=nature, evs=evs)


# ---------------------------------------------------------------- trainers' classes and pictures
TR = {}
for f in glob.glob('src/data/*.party'):
    for b in re.split(r'(?m)^=== ', read(f))[1:]:
        TR[b.split(' ===')[0]] = b


def field(b, k, prefix):
    m = re.search(r'(?m)^%s: *(.+?) *$' % k, b)
    v = m.group(1) if m else ''
    return v if v.startswith(prefix) else prefix + re.sub(r'[^A-Z0-9]+', '_', v.upper().replace('É', 'E').replace("'", ''))


consts = ''.join(read(f) for f in ['include/constants/trainers.h', 'include/constants/event_objects.h'] + glob.glob('include/constants/songs*.h'))
KNOWN = set(re.findall(r'\b(?:TRAINER_CLASS|TRAINER_PIC|OBJ_EVENT_GFX|MUS)_\w+', consts))
bad = []


def known(x, who):
    if x not in KNOWN:
        bad.append('%s: the game has no %s' % (who, x))
    return x


def text(s, who):
    s = s.replace("'", '’').replace('\n', '\\n')
    for line in re.split(r'\\[pnl]', s):
        if len(line) > 43:
            bad.append('%s: too long: %s' % (who, line))
    return s


out, people = [], []
for e in ROSTER:
    who, first, team, marks = e['name'], None, [], {}
    for t in e['team']:
        n, mark, item = re.match(r'([A-Z_0-9]+)(?:\^([A-Z_:0-9]+))?(?:@(\w+))?$', t).groups()
        n = {'DARMANITAN_GALAR': 'DARMANITAN_GALAR_STANDARD'}.get(n, n)
        if 'SPECIES_' + n not in SP:
            bad.append('%s: no species %s' % (who, n))
            n = 'DITTO'
        team.append([n, item])
        if mark:
            k = 'DMAX' if mark == 'DMAX' else 'TERA' if mark.startswith('TERA:') else 'Z' if mark.endswith('IUM_Z') else 'MEGA'
            marks[k] = (len(team) - 1, mark[5:] if k == 'TERA' else mark)
            first = first or k
    if len(team) != 6 or not first:
        bad.append('%s needs six Pokemon and a gimmick' % who)
        continue
    # the final's other gimmicks, one Pokemon each
    free = lambda: [i for i in range(6) if i not in [v[0] for v in marks.values()] and not team[i][1] and team[i][0] not in ODD]
    if 'MEGA' not in marks:
        c = [i for i in free() if team[i][0] in STONE]
        if c:
            marks['MEGA'] = (c[0], STONE[team[c[0]][0]])
    if 'DMAX' not in marks:
        c = [i for i in free() if team[i][0] in GMAX] or sorted(free(), key=lambda i: -stats(team[i][0])['hp'] - bst(team[i][0]) / 10)
        marks['DMAX'] = (c[0], 'DMAX')
    if 'TERA' not in marks:
        i = max(free(), key=lambda i: bst(team[i][0]))
        marks['TERA'] = (i, stats(team[i][0])['types'][0])
    if 'Z' not in marks:
        marks['Z'] = (max(free(), key=lambda i: bst(team[i][0])), None)
    used, mons = {v[1] for v in team if v[1]}, []
    for i, (n, item) in enumerate(team):
        need = [t for t, c in CRYSTAL.items() if marks['Z'] == (i, c)]
        if marks['TERA'][0] == i:
            need.append(marks['TERA'][1])
        b = build(who, n, used, item, need, marks['TERA'][1] if marks['TERA'][0] == i else None,
                  marks['MEGA'][1] if marks.get('MEGA', (9,))[0] == i else None)
        used.add(b['item'])
        mons.append((n, b))
        have = [marks['TERA'][1] if m == 'TERA_BLAST' else mtype(m) for m in b['moves'] if power(m)]
        bad += ['%s: %s has no %s move' % (who, n, t) for t in need if t not in have]
        legal = pool_of(who, n) | {SIGNATURE.get(n), 'TERA_BLAST'}
        if n != 'SMEARGLE':
            bad += ['%s: %s can\'t learn %s' % (who, n, m) for m in b['moves'] if m not in legal]
        if len(set(b['moves'])) != 4:
            bad.append('%s: %s has %s' % (who, n, b['moves']))
        bad += ['%s: no %s' % (who, x) for x, d in (('ITEM_' + b['item'], IT), ('ABILITY_' + b['ability'], AB)) if x not in d]
    if not marks['Z'][1]:
        i = marks['Z'][0]
        marks['Z'] = (i, CRYSTAL[mtype(next(m for m in mons[i][1]['moves'] if power(m)))])
    bad += ['%s: no item %s' % (who, marks[k][1]) for k in ('MEGA', 'Z') if k in marks and 'ITEM_' + marks[k][1] not in IT]
    if e['src'] and 'TRAINER_' + e['src'] not in TR:
        bad.append('%s: no trainer %s' % (who, e['src']))
    b = TR.get('TRAINER_%s' % e['src'], '')
    cls = known(e.get('cls') or field(b, 'Class', 'TRAINER_CLASS_'), who)
    pic = known(e.get('pic') or field(b, 'Pic', 'TRAINER_PIC_'), who)
    woman = e['female'] if e.get('female') is not None else bool(re.search(r'(?m)^Gender: *Female', b))
    key = re.sub(r'\W', '', who) + (e.get('who') or '').title().replace('_', '')
    out.append('static const struct PwWorldsMon sTeam_%s[PARTY_SIZE] = {' % key)
    for n, b in mons:
        ev = [252 if k in b['evs'] else 0 for k in 'habscd']
        ev[ev.index(0)] = 4
        out.append('    {SPECIES_%s, ITEM_%s, {%s}, ABILITY_%s, NATURE_%s, {%s}},' % (
            n, b['item'], ', '.join('MOVE_' + m for m in b['moves']), b['ability'], b['nature'], ', '.join(map(str, ev))))
    out.append('};')
    if isinstance(e['before'], int):
        person, before, beaten = e['before'], 'NULL', 'NULL'
    else:
        person = 0xFF
        before, beaten = ('COMPOUND_STRING("%s")' % text(x, who) for x in (e['before'], e['beaten']))
    mega = marks.get('MEGA', (0xFF, 'NONE'))
    people.append('    {_("%s"), %s, %s, %s, %s, %s, PWC_IF_%s, %d, %d, sTeam_%s,\n     PWC_GIMMICK_%s, %d, ITEM_%s, %d, ITEM_%s, %d, %d, TYPE_%s,\n     %s,\n     %s},' % (
        who, cls, pic, known('OBJ_EVENT_GFX_' + e['gfx'], who), known(e['song'], who), 'TRUE' if woman else 'FALSE', e.get('who') or 'ALWAYS', e['rank'], person, key,
        first, mega[0], mega[1], marks['Z'][0], marks['Z'][1], marks['DMAX'][0], marks['TERA'][0], marks['TERA'][1], before, beaten))

if bad:
    sys.exit('\n'.join(bad))
h = '''// Generated by tools/pokemon_world/worlds.py from worlds_roster.py: the Pokemon World Championships' entrants and their
// teams, for src/pw_worlds.c. Do not edit; edit the roster and re-run it.

#define PWC_ENTRANTS %d

%s

static const struct PwWorldsEntrant sEntrants[PWC_ENTRANTS] = {
%s
};
''' % (len(people), '\n'.join(out), '\n'.join(people))
open('src/data/pw_worlds.h', 'w', encoding='utf-8').write(h)


# the people in the PWT's two maps (data/scripts/pw_worlds.inc), last in their lists
def place(name, people):
    path = 'data/maps/%s/map.json' % name
    m = json.load(open(path, encoding='utf-8'))
    objs = [o for o in m['object_events'] if not str(o.get('local_id', '')).startswith('LOCALID_PW_WORLDS_')]
    for who, gfx, x, y, facing, flag in people:
        assert not any((o['x'], o['y']) == (x, y) for o in objs), (name, who)
        objs.append({'local_id': 'LOCALID_PW_WORLDS_' + who, 'graphics_id': 'OBJ_EVENT_GFX_' + gfx, 'x': x, 'y': y,
                     'elevation': 3, 'movement_type': 'MOVEMENT_TYPE_FACE_' + facing, 'movement_range_x': 0,
                     'movement_range_y': 0, 'trainer_type': 'TRAINER_TYPE_NONE', 'trainer_sight_or_berry_tree_id': '0',
                     'script': '0x0', 'flag': flag})
    m['object_events'] = objs
    open(path, 'w', encoding='utf-8', newline='\n').write(json.dumps(m, indent=2, ensure_ascii=False) + '\n')


place('Unova2_PWT_Z192', [
    ('CLAY', 'UNOVA2_OBJ227', 13, 20, 'RIGHT', 'FLAG_PW_WORLDS_LOBBY'),
    ('IRIS', 'UNOVA2_OBJ298', 14, 19, 'DOWN', 'FLAG_PW_WORLDS_LOBBY'),
    ('LEON', 'SWSH_PROF_OAK', 16, 19, 'DOWN', 'FLAG_PW_WORLDS_LOBBY'),
    ('BLUE', 'BLUE', 17, 20, 'LEFT', 'FLAG_PW_WORLDS_LOBBY')])
place('Unova2_PWT_Z193', [
    ('FOE', 'VAR_D', 20, 15, 'RIGHT', 'FLAG_PW_WORLDS_FOE'),
    ('CROWN', 'VAR_C', 23, 12, 'DOWN', 'FLAG_STORY_VIS_SCENE')])
print(len(ROSTER), 'entrants,', sum(1 for e in ROSTER if not e.get('who')), 'always there')
if '--show' in sys.argv:
    print(re.sub(r'(SPECIES|ITEM|MOVE|ABILITY|NATURE)_', '', '\n'.join(out)))
