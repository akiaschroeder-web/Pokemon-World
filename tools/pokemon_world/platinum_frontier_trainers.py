"""Sinnoh's Battle Frontier: its Trainers, out of Pokémon Platinum (USA).

  python3 tools/pokemon_world/platinum_frontier_trainers.py <platinum.nds>

Writes src/data/pt_frontier.h: the 300 Trainers the facilities pick from (class, name and the sets each may use), the 950
Pokémon sets, and the Brains' own lists. What the Trainers say is this project's (LINES below), by Trainer class.
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import platinum_frontier as pf

OUT = 'src/data/pt_frontier.h'
N = 300                                 # 300..304 are the Tower's partners, 305.. the Brains

# Platinum's Trainer class: (the name shown, class for the music, picture, walking sprite, woman)
S = 'SINNOH_'
CLASSES = {
    2: ('Youngster', 'YOUNGSTER', 'YOUNGSTER_FRLG', 'YOUNGSTER', 0),
    3: ('Lass', 'LASS', 'LASS_FRLG', S + 'LASS', 1),
    4: ('Camper', 'CAMPER', 'CAMPER_FRLG', 'CAMPER', 0),
    5: ('Picnicker', 'PICNICKER', 'PICNICKER_FRLG', 'PICNICKER', 1),
    6: ('Bug Catcher', 'BUG_CATCHER', S + 'BUG_CATCHER', S + 'BUG_CATCHER', 0),
    7: ('Aroma Lady', 'AROMA_LADY', S + 'AROMA_LADY', S + 'AROMA_LADY', 1),
    9: ('Hiker', 'HIKER', S + 'HIKER', S + 'HIKER', 0),
    10: ('Battle Girl', 'BATTLE_GIRL', S + 'BATTLE_GIRL', S + 'BATTLE_GIRL', 1),
    11: ('Fisherman', 'FISHERMAN', 'FISHERMAN_FRLG', 'FISHERMAN', 0),
    12: ('Cyclist', 'CYCLIST', S + 'CYCLIST_M', S + 'CYCLIST_M', 0),
    13: ('Cyclist', 'CYCLIST', 'CYCLING_TRIATHLETE_F', 'CYCLING_TRIATHLETE_F', 1),
    14: ('Black Belt', 'BLACK_BELT', 'BLACK_BELT_FRLG', 'BLACK_BELT', 0),
    16: ('{PKMN} Breeder', 'PKMN_BREEDER', S + 'BREEDER_M', S + 'BREEDER_M', 0),
    17: ('{PKMN} Breeder', 'PKMN_BREEDER', S + 'BREEDER_F', S + 'BREEDER_F', 1),
    18: ('Cowgirl', 'COWGIRL', 'PT_COWGIRL', 'PICNICKER', 1),
    19: ('Jogger', 'JOGGER', 'PT_JOGGER', 'RUNNING_TRIATHLETE_M', 0),
    20: ('Pokéfan', 'POKEFAN', S + 'POKEFAN_M', S + 'POKEFAN_M', 0),
    21: ('Pokéfan', 'POKEFAN', S + 'POKEFAN_F', S + 'POKEFAN_F', 1),
    22: ('Poké Kid', 'POKE_KID', S + 'POKE_KID', S + 'POKE_KID', 1),
    24: ('Ace Trainer', 'ACE_TRAINER', S + 'ACE_TRAINER_M', S + 'ACE_TRAINER_M', 0),
    25: ('Ace Trainer', 'ACE_TRAINER', S + 'ACE_TRAINER_F', S + 'ACE_TRAINER_F', 1),
    26: ('Waitress', 'MAID', S + 'WAITRESS', S + 'WAITRESS', 1),
    27: ('Veteran', 'VETERAN', 'PT_VETERAN', 'EXPERT_M', 0),
    28: ('Ninja Boy', 'NINJA_BOY', 'NINJA_BOY', 'NINJA_BOY', 0),
    29: ('Dragon Tamer', 'DRAGON_TAMER', S + 'DRAGON_TAMER', S + 'DRAGON_TAMER', 0),
    30: ('Bird Keeper', 'BIRD_KEEPER', S + 'BIRD_KEEPER', S + 'BIRD_KEEPER', 1),
    32: ('Rich Boy', 'RICH_BOY', S + 'RICH_BOY', S + 'RICH_BOY', 0),
    33: ('Lady', 'LADY', S + 'LADY', S + 'LADY', 1),
    34: ('Gentleman', 'GENTLEMAN', 'GENTLEMAN_FRLG', S + 'GENTLEMAN', 0),
    35: ('Socialite', 'SOCIALITE', S + 'SOCIALITE', S + 'SOCIALITE', 1),
    36: ('Beauty', 'BEAUTY', S + 'BEAUTY', S + 'BEAUTY', 1),
    37: ('Collector', 'COLLECTOR', S + 'COLLECTOR', S + 'COLLECTOR', 0),
    38: ('Policeman', 'POLICEMAN', S + 'POLICEMAN', S + 'POLICEMAN', 0),
    39: ('{PKMN} Ranger', 'PKMN_RANGER', S + 'RANGER_M', S + 'RANGER_M', 0),
    40: ('{PKMN} Ranger', 'PKMN_RANGER', S + 'RANGER_F', S + 'RANGER_F', 1),
    41: ('Scientist', 'SCIENTIST', S + 'SCIENTIST', S + 'SCIENTIST_M', 0),
    44: ('Tuber', 'TUBER_M', 'TUBER_M', 'TUBER_M', 0),
    45: ('Tuber', 'TUBER_F', 'TUBER_F_FRLG', 'TUBER_F', 1),
    46: ('Sailor', 'SAILOR', 'SAILOR_FRLG', 'SAILOR', 0),
    48: ('Ruin Maniac', 'RUIN_MANIAC', S + 'RUIN_MANIAC', S + 'RUIN_MANIAC', 0),
    49: ('Psychic', 'PSYCHIC', S + 'PSYCHIC_M', S + 'PSYCHIC_M', 0),
    50: ('Psychic', 'PSYCHIC', S + 'PSYCHIC_F', S + 'PSYCHIC_F', 1),
    51: ('PI', 'PI', 'PT_PI', 'GENTLEMAN', 0),
    52: ('Guitarist', 'GUITARIST', S + 'GUITARIST', S + 'GUITARIST', 0),
    53: ('Ace Trainer', 'ACE_TRAINER', S + 'ACE_TRAINER_SNOW_M', S + 'ACE_TRAINER_SNOW_M', 0),
    54: ('Ace Trainer', 'ACE_TRAINER', S + 'ACE_TRAINER_SNOW_F', S + 'ACE_TRAINER_SNOW_F', 1),
    57: ('Roughneck', 'BIKER_FRLG', 'PT_ROUGHNECK', 'BIKER', 0),
    58: ('Clown', 'ARTIST', S + 'CLOWN', S + 'CLOWN', 0),
    59: ('Worker', 'WORKER', S + 'WORKER', S + 'WORKER', 0),
    60: ('School Kid', 'SCHOOL_KID', 'SCHOOL_KID_M', 'SCHOOL_KID_M', 0),
    61: ('School Kid', 'SCHOOL_KID', S + 'SCHOOL_KID_F', S + 'SCHOOL_KID_F', 1),
    71: ('Rancher', 'RANCHER', 'PT_RANCHER', S + 'HIKER', 0),
    80: ('Parasol Lady', 'PARASOL_LADY', S + 'PARASOL_LADY', S + 'PARASOL_LADY', 1),
    81: ('Waiter', 'WAITER_BW', S + 'WAITER', S + 'WAITER', 0),
    83: ('Cameraman', 'INTERVIEWER', 'PT_CAMERAMAN', 'CAMERAMAN', 0),
    84: ('Reporter', 'INTERVIEWER', 'PT_REPORTER', 'REPORTER_F', 1),
    85: ('Idol', 'BEAUTY', 'PT_IDOL', 'BEAUTY', 1),
}
BRAINS = {305: 'PALMER_1', 306: 'PALMER_2', 311: 'DAHLIA_1', 312: 'DAHLIA_2', 313: 'DARACH_1', 314: 'DARACH_2'}

# what they say: by class, (two to begin with, when they win, when they lose)
LINES = {
    2: ("I came all the way here in shorts!", "Seven in a row starts with you!", "I knew I'd win! I told everyone!", "Aww! I was on a roll!"),
    3: ("Don't hold back just because I'm smiling!", "My friends are watching, so no embarrassing me!", "Yay! Wait till I tell them!", "Oh, that's so unfair!"),
    4: ("Camping taught me to be ready for anything!", "I packed light, but my team hits heavy!", "That's what being prepared gets you!", "I should've stayed in my tent…"),
    5: ("Lunch tastes better after a win!", "Let's make this battle a picnic!", "That really was a picnic!", "I dropped my sandwich…"),
    6: ("Bugs today, champions tomorrow!", "My net's empty, but my team isn't!", "Metamorphosis complete!", "Squashed again…"),
    7: ("Take a deep breath. Can you smell it?", "The scent of a battle is the sweetest one.", "Victory has such a lovely fragrance.", "Hmm. A little bitter, that one."),
    9: ("A climb this steep's my kind of climb!", "I walked over Mt. Coronet to be here!", "And that's the summit!", "Back down to base camp I go!"),
    10: ("One good punch settles most things!", "I've been training since before dawn!", "All that training paid off!", "More training. Lots more."),
    11: ("I've been waiting for a bite all day.", "Patience lands the big ones!", "Reeled you right in!", "The one that got away…"),
    12: ("Try to keep up!", "I only know one speed!", "First across the line!", "My chain came off…"),
    13: ("On your left!", "Let's make this a sprint!", "What a ride!", "I hit the brakes too late…"),
    14: ("Osu! I ask for an honest match!", "My fists and my team are one!", "Osu! Thank you for the lesson!", "I bow to your spirit."),
    16: ("I raised every one of them from an Egg!", "They've all eaten well today!", "Good care wins battles!", "They still did me proud."),
    17: ("Aren't they the healthiest team you've seen?", "Everyone's brushed and ready!", "Love and good food, that's the secret!", "Let's get everyone a snack."),
    18: ("Yeehaw! Hold on to your hat!", "I've handled wilder than you before breakfast!", "Lassoed and tied!", "Thrown right off the saddle!"),
    19: ("I jogged here. I'm only getting warmed up!", "Keep your breathing steady!", "Now that's a good pace!", "Huff… Puff…"),
    20: ("Have you met my darlings? You're about to!", "I brought photos, if you've time after.", "Wasn't that adorable?", "My poor darlings!"),
    21: ("I dressed my team for the occasion!", "Aren't they precious? Don't be fooled.", "Precious and powerful!", "There, there, my dears."),
    22: ("I love Pokémon more than anybody!", "I made this costume myself!", "Pika-perfect!", "I'm still the cutest…"),
    24: ("Let's see whether your plan survives mine.", "I've counted on reaching the top.", "Just as I'd planned.", "I'll have to think that through again."),
    25: ("I don't lose to people who hesitate.", "Show me what got you this far.", "You hesitated.", "You didn't hesitate at all."),
    26: ("Are you ready to order?", "Today's special is a three-course battle!", "Thank you, please come again!", "I'll take that back to the kitchen…"),
    27: ("I've battled longer than you've been walking.", "Old tricks become old by working.", "Experience tells.", "Ha! There's life in this game yet."),
    28: ("You can't see me! Oh. You can.", "Smoke bomb! …It's a dud.", "Vanished, just like your chances!", "I'll disappear now. Don't look."),
    29: ("Dragons answer only to the strong.", "Feel the breath of a dragon!", "The dragons approve.", "Even dragons bow sometimes."),
    30: ("The wind's behind us today!", "Look up! It's already too late.", "We're soaring!", "Clipped our wings…"),
    32: ("Father bought me the very best advice.", "Name your price to lose. No? Fine.", "Money well spent.", "I want a refund!"),
    33: ("I do hope you'll be a gracious loser.", "Do be quick. My car is waiting.", "As one expects.", "How very rude of you."),
    34: ("A pleasure. Shall we begin?", "After you. No, I insist.", "A splendid match. Splendid!", "Well played, well played."),
    35: ("I've battled at far finer parties.", "Do try to be entertaining.", "How amusing that was.", "Now that was entertaining."),
    36: ("Careful. I've been told I'm distracting.", "Beautiful and strong. It's possible!", "Never a hair out of place.", "I think I chipped a nail."),
    37: ("This win goes in my collection!", "I own two of everything. Even teams!", "Mint condition!", "That one lowers the value…"),
    38: ("Halt! Your streak ends here.", "I'm off duty, but I never go easy.", "Case closed.", "You're free to go."),
    39: ("I protect nature. Today, I battle with it.", "Out in the field, you only get one try.", "Mission complete!", "I'll file that as a setback."),
    40: ("My partners and I have seen worse than you!", "Nature favors whoever pays attention.", "Safe and sound!", "We'll need to regroup."),
    41: ("My hypothesis is that you'll lose.", "Please act naturally. I'm taking notes.", "The data agrees with me.", "An outlier! It must be an outlier!"),
    44: ("I'm not allowed to run here either!", "I brought my inner tube just in case!", "Splash! I win!", "I've got water in my eyes…"),
    45: ("Is there a pool in here?", "I'm a really good swimmer!", "I did it! I did it!", "I want to go back to the beach…"),
    46: ("I just got off the ferry from Canalave!", "Batten down the hatches!", "Smooth sailing!", "She's going down!"),
    48: ("I dug my way here! Well, nearly.", "Anything good is worth digging for!", "Struck gold!", "Another hole for me…"),
    49: ("I saw this battle last night.", "You're thinking of your first move. Yes, that one.", "As I foresaw.", "That… wasn't in the vision."),
    50: ("Your thoughts are very loud.", "I know which Pokémon you're worried about.", "I told you so. In your head.", "My mind went blank."),
    51: ("I've been following your streak. Professionally.", "Every Trainer leaves clues.", "Elementary.", "The case has gone cold."),
    52: ("This one's called 'You Lose'!", "One, two, three, four!", "Encore! Encore!", "I snapped a string…"),
    53: ("I trained in the snow at Snowpoint.", "Warm in here. I don't care for it.", "Cool heads win.", "I was in too much of a hurry."),
    54: ("After Route 217, nothing scares me.", "Don't freeze up on me now!", "You froze.", "That stung like a blizzard."),
    57: ("You looking at my jacket?", "You're in my seat, kid.", "That's how we do it!", "Keep this between us, all right?"),
    58: ("Pick a ball! Any ball!", "Want to see something funny? Your odds!", "Ta-da!", "The joke's on me!"),
    59: ("Break's over. Let's get to work!", "I build things. I knock things down, too.", "A solid day's work!", "Back to the drawing board."),
    60: ("I studied type matchups all night!", "There'll be a test on this later!", "I got full marks!", "That wasn't in the textbook!"),
    61: ("I'm top of my class, you know.", "Did you do your homework?", "Let that be a lesson!", "I'll need to take notes…"),
    71: ("Up at four, milked, fed and here by noon.", "I don't scare easy. I've raised Tauros.", "Good, honest work, that.", "Well, the herd's still mine."),
    80: ("It's looking like rain for someone.", "I'd stay under cover, if I were you.", "Clear skies at last.", "And I've no umbrella for this…"),
    81: ("Allow me to serve you a defeat.", "May I recommend giving up?", "I trust everything was to your taste.", "My compliments to the Trainer."),
    83: ("Rolling! Give me something good!", "This'll look great in slow motion!", "That's a wrap!", "Can we shoot that again?"),
    84: ("We're live! Any words before you lose?", "The viewers want to know if you're for real!", "You heard it here first!", "Back to the studio…"),
    85: ("This battle goes out to all my fans!", "Everybody, sing along!", "Thank you! I love you all!", "Even idols miss a note…"),
}


def names(path, prefix, first, last):
    """constants by number (the first name given to each)"""
    out, n = {}, -1
    for line in open(path):
        m = re.match(r'\s+(%s\w+)(?:\s*=\s*(\w+))?\s*,' % prefix, line) or re.match(r'#define (%s\w+)\s+(\d+)\b' % prefix, line)
        if m:
            if m[2] is None:
                n += 1
            elif m[2].isdigit():
                n = int(m[2])
            elif '_COUNT' in m[2]:          # = MOVES_COUNT_GEN1: the next number
                n += 1
            else:
                continue
            if first <= n <= last:
                out.setdefault(n, m[1])
    return out


def text(data, i, char):
    """a message bank of Platinum's"""
    d = data[i]
    n, seed = struct.unpack_from('<HH', d, 0)
    out = []
    for k in range(n):
        key = seed * 0x2FD * (k + 1) & 0xFFFF
        key |= key << 16
        o, l = struct.unpack_from('<II', d, 4 + 8 * k)
        o, l, q, s = o ^ key, l ^ key, 0x91BD3 * (k + 1) & 0xFFFF, ''
        for j in range(l):
            c = struct.unpack_from('<H', d, o + 2 * j)[0] ^ q
            q = q + 0x493D & 0xFFFF
            if c == 0xFFFF:
                break
            s += char(c)
        out.append(s)
    return out


def char(c):
    if 0x121 <= c <= 0x12A:
        return chr(48 + c - 0x121)
    if 0x12B <= c <= 0x144:
        return chr(65 + c - 0x12B)
    if 0x145 <= c <= 0x15E:
        return chr(97 + c - 0x145)
    return {0x1AE: '.', 0x1B3: "'", 0x1BE: '-', 0x1DE: ' ', 0x188: 'é'}.get(c, '?')


def main():
    rom = pf.Rom(sys.argv[1])
    key = lambda s: re.sub('[^A-Z0-9]', '', s.upper().replace('É', 'E'))
    items = {}
    for a in re.findall(r'\bITEM_(\w+)', open('include/constants/items.h').read()):
        items.setdefault(key(a), 'ITEM_' + a)
    bank = rom.narc('msgdata/pl_msg.narc')
    item_names, people = text(bank, 392, char), text(bank, 21, char)
    species = names('include/constants/species.h', 'SPECIES_', 1, 493)
    moves = names('include/constants/moves.h', 'MOVE_', 0, 467)
    natures = ['NATURE_' + n for n in ('HARDY LONELY BRAVE ADAMANT NAUGHTY BOLD DOCILE RELAXED IMPISH LAX TIMID HASTY SERIOUS '
               'JOLLY NAIVE MODEST MILD QUIET BASHFUL RASH CALM GENTLE SASSY CAREFUL QUIRKY').split()]
    if len(species) != 493 or len(moves) != 468:
        sys.exit('species %d, moves %d' % (len(species), len(moves)))
    o = ['// Generated by tools/pokemon_world/platinum_frontier_trainers.py (Sinnoh\'s Battle Frontier); do not edit.', '']
    mons = rom.narc('battle/b_pl_tower/pl_btdpm.narc')
    trainers = rom.narc('battle/b_pl_tower/pl_btdtr.narc')
    o += ['static const struct TrainerMon sPtMons[] =', '{']
    def record(i, d):
        s, a, b, c, e, ev, nature, item, _ = struct.unpack('<5HBBHH', d)
        if s == 0:
            return '    [%d] = {0},' % i
        k = [j for j in range(6) if ev >> j & 1]          # HP, Attack, Defense, Speed, Sp. Atk, Sp. Def
        v = min(252, 510 // max(1, len(k))) & ~3
        h, at, df, sp, sa, sd = [v if j in k else 0 for j in range(6)]
        it = items.get(key(item_names[item]), None) if item else 'ITEM_NONE'
        if it is None:
            sys.exit('item ' + item_names[item])
        return '    [%d] = {.species = %s, .moves = {%s}, .heldItem = %s, .nature = %s, .ball = 0xFF, .ev = TRAINER_PARTY_EVS(%d, %d, %d, %d, %d, %d)},' % (
            i, species[s], ', '.join(moves[m] for m in (a, b, c, e)), it, natures[nature], h, at, df, sp, sa, sd)
    o += [record(i, d) for i, d in enumerate(mons)]
    o += ['};', '']
    o += ['// the Battle Hall\'s, weakest first', 'static const struct TrainerMon sPtHallMons[] =', '{']
    for i, d in enumerate(rom.narc('battle/b_pl_stage/pl_bsdpm.narc')):
        o.append(record(i, d))
    o += ['};', '']
    runs = {}
    def sets(i):
        """Trainers share lists, and most are one run: (first, last), or a list"""
        n = struct.unpack_from('<H', trainers[i], 2)[0]
        return struct.unpack_from('<%dH' % n, trainers[i], 4)
    rows = []
    for i in list(range(N)) + sorted(BRAINS):
        m = sets(i)
        if m not in runs:
            runs[m] = len(runs)
            o.append('static const u16 sPtSet%d[] = {%s, 0xFFFF};' % (runs[m], ', '.join(map(str, m))))
        rows.append((i, struct.unpack_from('<H', trainers[i], 0)[0], m))
    o += ['']
    used = sorted({c for i, c, _ in rows if i < N})
    o += ['static const struct PtClass sPtClasses[] =', '{']
    for n, c in enumerate(used):
        show, cls, pic, gfx, woman = CLASSES[c]
        a, b, win, lose = LINES[c]
        o.append('    {COMPOUND_STRING("%s"), TRAINER_CLASS_%s, TRAINER_PIC_%s, OBJ_EVENT_GFX_%s, %s,' % (show, cls, pic, gfx, 'TRUE' if woman else 'FALSE'))
        q = ['COMPOUND_STRING("%s")' % wrap(t) for t in (a, b, win, lose)]
        o.append('     {%s, %s}, %s, %s},   // %d' % (*q, n))
    o += ['};', '', 'static const struct PtTrainer sPtTrainers[] =', '{']
    for i, c, m in rows:
        if i < N:
            o.append('    [%d] = {_("%s"), %d, sPtSet%d},' % (i, people[i], used.index(c), runs[m]))
    o += ['};', '']
    for i, c, m in rows:
        if i >= N:
            o.append('#define sPtSet_%s sPtSet%d' % (BRAINS[i], runs[m]))
    open(OUT, 'w', newline='\n').write('\n'.join(o) + '\n')
    print(len(rows), 'trainers', len(runs), 'lists', max(len(p) for p in people[:N]), 'longest name')


def wrap(t, w=34):
    lines = ['']
    for word in t.split():
        if len(lines[-1]) + len(word) + 1 > w:
            lines.append('')
        lines[-1] += (' ' if lines[-1] else '') + word
    if len(lines) > 2:
        sys.exit('too long: ' + t)
    return '\\n'.join(lines)


if __name__ == '__main__':
    main()
