"""Pokémon World: lines rewritten for characters the player meets in more than one region, or meets again
in a later version of the same region (FireRed's Kanto -> the later Kanto, Black -> Black 2).

Writes:
  src/data/pw_cross_region_lines.h     the field lines (src/pw_met.c, PW_FieldTextOverride) and Black's
                                       (PW_BwTextOverride); Black 2's are in bw/b2_rewrites.py
  docs/pw_cross_region_rewrites.md     the same lines, scene by scene, for review

Each entry replaces one line when its condition holds; the first entry for a line that applies wins, so
the narrower conditions come first. An INTRO entry with no text keeps the original line and marks the
character met (so later regions know them). Pages are separated by '|'; lines are wrapped here.

Run: python3 tools/pokemon_world/cross_region_lines.py (from the repository root).
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OUT_H = os.path.join(ROOT, 'src', 'data', 'pw_cross_region_lines.h')
OUT_DOC = os.path.join(ROOT, 'docs', 'pw_cross_region_rewrites.md')

# conditions (src/pw_met.c, enum CrossRegionCond)
COND_DOC = {
    'PWX_ALWAYS': 'everyone',
    'PWX_INTRO': 'not met yet (shows the line, marks them met)',
    'PWX_MET': 'met before',
    'PWX_MET_JOHTO': 'met before, and has Johto badges',
    'PWX_MET_NO_JOHTO': 'met before, no Johto badges',
    'PWX_NO_JOHTO': 'no Johto badges (didn\'t come through Johto)',
    'PWX_NOT_JOHTO_START': 'didn\'t start in Johto',
    'PWX_FR_CHAMP': 'beat FireRed\'s League',
    'PWX_MET_FR_CHAMP': 'met before, and beat FireRed\'s League',
    'PWX_FLAG': 'a story flag (below)',
    'PWX_SINNOH_CLEAR': 'beat Sinnoh\'s League (faced Giratina with Cynthia)',
}
ALWAYS, INTRO, MET, MET_JOHTO, MET_NO_JOHTO, NO_JOHTO, NOT_JOHTO_START, FR_CHAMP, MET_FR_CHAMP, FLAG, SINNOH = (
    'PWX_ALWAYS', 'PWX_INTRO', 'PWX_MET', 'PWX_MET_JOHTO', 'PWX_MET_NO_JOHTO', 'PWX_NO_JOHTO',
    'PWX_NOT_JOHTO_START', 'PWX_FR_CHAMP', 'PWX_MET_FR_CHAMP', 'PWX_FLAG', 'PWX_SINNOH_CLEAR')

# Scenes: (heading, why, [entries]). A field entry: (label, cond, character, flag, text, tail); a Black entry:
# (('b1', file, msg), cond, character, None, text, '').
S = []


def scene(title, why, *entries):
    S.append((title, why, list(entries)))


def e(label, cond, char='CHAR_NONE', text=None, flag='0', tail=''):
    return (label, cond, char, flag, text, tail)


# ============================================================================== later Kanto (Heart & Soul)
LK = 'Later Kanto'
CINNABAR_REST_15 = ("…I hate to say it, but I'm not in the mood for a battle now.|Take a good look around you…|"
                    "A volcano erupts, and just like that, a whole town disappears.|"
                    "We can go on winning and losing in POKéMON. But if nature so much as twitches, we can lose in a second.|"
                    "…|That's the way it is…|But, anyway, I'm still a trainer.|If I see a strong opponent, it makes me want to battle.|")
scene(LK + ': Brock, Pewter Gym',
      'Heart & Soul\'s Brock meets a stranger "from Johto". A FireRed veteran beat him three years ago; a player '
      'who never went to Johto isn\'t from there.',
      e('PewterCity_Gym_Hns_Text_Brock_Intro', MET, 'CHAR_BROCK',
        "BROCK: Well, well! {PLAYER}! It's been three years, hasn't it?|"
        "You were the first TRAINER to really shake my GYM.|"
        "I'm still BROCK, the PEWTER GYM LEADER. And my ROCK-type POKéMON have only grown tougher.|"
        "Come on! Show me how much you've grown!"),
      e('PewterCity_Gym_Hns_Text_Brock_Intro', NO_JOHTO, text=
        "BROCK: Wow, it's not often that we get a challenger from so far away.|"
        "I'm BROCK, the PEWTER GYM LEADER.|I'm an expert on ROCK-type POKéMON.|"
        "My POKéMON are impervious to most physical attacks. You'll have a hard time inflicting any damage.|Come on!"))
scene(LK + ': Misty, Route 25 and Cerulean Gym',
      'Misty spots "Johto Gym badges" and meets the player as a stranger.',
      e('Route25_Hns_Text_MistyDate', MET, 'CHAR_MISTY',
        "MISTY: Aww! Why did you have to show up and bug us now?|…Wait. {PLAYER}? It's you!|"
        "You're the pest who beat me at CERULEAN GYM three years ago!|"
        "Well, I've gotten a lot stronger since then.|Come to CERULEAN GYM. I'll be happy to take you on again!"),
      e('Route25_Hns_Text_MistyDate', NO_JOHTO, text=
        "MISTY: Aww! Why did you have to show up and bug us now?|Do you know what they call people like you?|"
        "Pests! You heard me right, pest!|…|…Oh? Those BADGES you have… You've beaten a lot of GYMS, haven't you?|"
        "If you have that many, you must be good.|OK, then. Come to CERULEAN GYM.|I'll be happy to take you on.|"
        "I'm MISTY, the GYM LEADER in CERULEAN."),
      e('CeruleanGym_Text_MistyIntro_Hns', MET, 'CHAR_MISTY',
        "MISTY: I was expecting you, you pest!|You beat me once, but don't think it'll happen twice!|"
        "My WATER-type POKéMON are tougher than ever!"),
      e('CeruleanGym_Text_MistyIntro_Hns', NO_JOHTO, text=
        "MISTY: I was expecting you, you pest!|You may have a lot of GYM BADGES, but you'd better not take me too lightly.|"
        "My WATER-type POKéMON are tough!"),
      e('CeruleanGym_Text_MistyFightDone_Hns', NO_JOHTO, text=
        "MISTY: Are there many strong trainers where you come from? Like you, I mean.|"
        "I'm going to travel one day, so I can battle some skilled trainers."))
scene(LK + ': Lt. Surge, Vermilion Gym', 'Surge doesn\'t remember the FireRed veteran.',
      e('VermilionGym_Text_LtSurgeIntro_Hns', MET, 'CHAR_SURGE',
        "SURGE: Hey! I know you!|You're the little tyke who shocked me three years ago!|"
        "I haven't forgotten that battle, kid. Not for a second!|My electric POKéMON and I have been training for a rematch.|"
        "This time, I'll zap you just like I did my enemies in war!"))
scene(LK + ': Erika, Celadon Gym', 'Erika introduces herself, and assumes the player came "all the way from Johto".',
      e('CeladonCity_Gym_Hns_Text_ErikaBeforeBattle', MET, 'CHAR_ERIKA',
        "ERIKA: Hello… Lovely weather, isn't it? It's so pleasant…|…Oh? Why, it's {PLAYER}! What a delightful surprise.|"
        "It has been three years since our match, hasn't it?|My grass POKéMON have blossomed since then.|"
        "Very well. Let us see how we have both grown."),
      e('CeladonCity_Gym_Hns_Text_ErikaBeforeBattle', NO_JOHTO, text=
        "ERIKA: Hello… Lovely weather, isn't it? It's so pleasant…|…I'm afraid I may doze off…|"
        "My name is ERIKA. I am the LEADER of CELADON GYM.|…Oh? You've come a long way, you say? How nice…|"
        "Oh. I'm sorry, I didn't realize that you wished to challenge me.|Very well, but I shall not lose."))
scene(LK + ': Sabrina, Saffron Gym', 'Sabrina "had a vision of your arrival" three years ago, when the FireRed veteran was standing in front of her.',
      e('SaffronCity_Gym_Hns_Text_SabrinaIntro', MET, 'CHAR_SABRINA',
        "SABRINA: I knew you were coming…|Three years ago, you defeated me. That very day, I had a vision of your return.|"
        "You're after my BADGE once more.|I don't enjoy battling, but you have earned the right to face me again.|"
        "Since you wish it, I will show you how my psychic powers have grown!"))
scene(LK + ': Janine, Fuchsia Gym', 'Janine is new, but her father Koga was beaten by a FireRed veteran at this same Gym.',
      e('FuchsiaCity_Gym_Hns_Text_Janine_DisappointYou', MET, 'CHAR_KOGA',
        "Fufufufu…|I'm sorry to disappoint you…|I'm only joking!|I'm the real deal!|JANINE of FUCHSIA GYM, that's me!|"
        "Father told me all about you, {PLAYER}! The TRAINER who beat him in this very GYM!|Now it's my turn!"))
scene(LK + ': Blaine, Seafoam Gym', 'Blaine doesn\'t remember the FireRed veteran who solved his quizzes.',
      e('SeafoamIslands_Gym_Hns_Text_BlaineIntro', MET, 'CHAR_BLAINE',
        "BLAINE: Waaah!|My GYM in CINNABAR burned down…|…Hm? Hey, I remember you! You solved my quizzes and beat me, three years ago!|"
        "My fire-breathing POKéMON and I may be homeless, but we're back in business here in this cave.|"
        "Let's see if you can still take the heat!|Ha! You'd better have BURN HEAL!"))
scene(LK + ': Blue, Cinnabar Island',
      'Blue asks "Who are you?" and says Red did him in. The player has met him (a Kanto start, or FireRed); if they beat '
      'FireRed\'s League, they are the one who did him in.',
      e('CinnabarIsland_Hns_Text_BlueBefore', MET_FR_CHAMP, 'CHAR_BLUE',
        "…Well, well. Look who it is.|{PLAYER}. It's been a while.|You remember, right? I was the CHAMPION once, for about five minutes…|"
        "…until you showed up and did me in.|Anyway, what do you want? A rematch?|" + CINNABAR_REST_15 +
        "If you want to battle me, you'll need 15 badges first.|I'll take you on then."),
      e('CinnabarIsland_Hns_Text_Blue', MET_FR_CHAMP, 'CHAR_BLUE',
        "…Well, well. Look who it is.|{PLAYER}. It's been a while.|You remember, right? I was the CHAMPION once, for about five minutes…|"
        "…until you showed up and did me in.|Anyway, what do you want? A rematch?|" + CINNABAR_REST_15 +
        "If you want to battle me, come to the VIRIDIAN GYM.|I'll take you on then."),
      e('CinnabarIsland_Hns_Text_BlueBefore', MET, 'CHAR_BLUE',
        "Well, well. Look who it is. {PLAYER}, right?|It's me, BLUE. Don't tell me you forgot.|"
        "I was once the CHAMPION, although it was for only a short time…|That meddling RED did me in…|"
        "Anyway, what do you want? You want to challenge me or something?|" + CINNABAR_REST_15 +
        "If you want to battle me, you'll need 15 badges first.|I'll take you on then."),
      e('CinnabarIsland_Hns_Text_Blue', MET, 'CHAR_BLUE',
        "Well, well. Look who it is. {PLAYER}, right?|It's me, BLUE. Don't tell me you forgot.|"
        "I was once the CHAMPION, although it was for only a short time…|That meddling RED did me in…|"
        "Anyway, what do you want? You want to challenge me or something?|" + CINNABAR_REST_15 +
        "If you want to battle me, come to the VIRIDIAN GYM.|I'll take you on then."))
scene(LK + ': Blue, Viridian Gym',
      'Blue mocks "Johto\'s Gyms" and calls the player "Johto Champ". The reunion version (already in the game) kept that; '
      'now both versions have a Johto-free variant.',
      e('ViridianCity_Gym_Hns_Text_LeaderBlue_Before', MET_JOHTO, 'CHAR_BLUE',
        "BLUE: Yo! Finally got here, huh?|Three years, {PLAYER}. Three years since our battles in KANTO.|"
        "And now you've conquered all the GYMS in JOHTO, too?|Heh! I've gotten a whole lot stronger since then. This time's different.|"
        "Ready, JOHTO CHAMP?"),
      e('ViridianCity_Gym_Hns_Text_LeaderBlue_Before', MET_NO_JOHTO, 'CHAR_BLUE',
        "BLUE: Yo! Finally got here, huh?|Three years, {PLAYER}. Three years since our battles in KANTO.|"
        "Heh! I've gotten a whole lot stronger since then. This time's different.|"
        "I'll know if you've still got it by battling you right now.|Ready, {PLAYER}?"),
      e('ViridianCity_Gym_Hns_Text_LeaderBlue_Before', NO_JOHTO, text=
        "BLUE: Yo! Finally got here, huh?|I wasn't in the mood at CINNABAR, but now I'm ready to battle you.|…|"
        "You're telling me you collected all those BADGES?|Heh! Those GYMS must be pretty pathetic then.|"
        "Hey, don't worry about it.|I'll know if you are good or not by battling you right now.|Ready, CHAMP?"))
scene(LK + ': Giovanni, Tohjo Falls (the Celebi event)',
      'Giovanni says the player "reminds me of the kid who stood in front of me three years ago". For someone who beat '
      'FireRed\'s League, that kid was the player.',
      e('TohjoFalls_GiovanniRoom_Hns_Text_GiovanniIntro', FR_CHAMP, text=
        "GIOVANNI: …|You… I know those eyes.|You're the kid who stood in front of me three years ago. The one who brought TEAM ROCKET down.|"
        "So, you've come to stand in my way again.|I'm on my way to GOLDENROD CITY to answer the call and join my team.|"
        "This time, I won't lose."),
      e('TohjoFalls_GiovanniRoom_Hns_Text_GiovanniAfter', FR_CHAMP, text=
        "GIOVANNI: How is this possible…? Beaten by you, twice…?|The past three years have been a waste…|"
        "The precious dream of TEAM ROCKET has become little more than an illusion…"))
scene(LK + ': Professor Oak', 'Oak assumes the player came through Johto, that they know him, and that Elm sent them out.',
      e('PalletTown_Lab_Hns_Text_OakNoKantoBadges', NO_JOHTO, text=
        "OAK: Hmm? You're not collecting KANTO GYM BADGES?|The GYM LEADERS in KANTO are as tough as any you'll find anywhere.|"
        "I recommend that you challenge them."),
      e('PokemonLeague_ChampionsRoom_Hns_Text_OakCongratulations', INTRO, 'CHAR_OAK',
        "PROF.OAK: Ah, so you're {PLAYER}!|I'm OAK, a POKéMON researcher. I've heard a great deal about you.|"
        "Your conquest of the JOHTO LEAGUE is just fantastic!|Your dedication, trust and love for your POKéMON made this happen.|"
        "Your POKéMON were outstanding too.|Because they believed in you as a trainer, they persevered.|Congratulations, {PLAYER}!"),
      e('PokemonLeague_ChampionsRoom_Hns_Text_RematchOakCongratulations', NOT_JOHTO_START, text=
        "PROF.OAK: Ah, {PLAYER}!|I've been following your progress for some time now.|You've certainly become more impressive.|"
        "Conquering both the JOHTO and now the KANTO LEAGUE is no small feat.|You've truly outdone yourself!|"
        "It's clear that your POKéMON trust you immensely,|and that trust has been the foundation of your success.|"
        "But remember, a trainer's journey is never truly over.|Congratulations on your victory, {PLAYER}!"),
      e('MrPokemonHouse_Text_OakIntro_Hns', INTRO, 'CHAR_OAK'))
scene(LK + ': Daisy, Pallet Town', 'Daisy greets the FireRed veteran who got the Town Map from her as a stranger.',
      e('PalletTown_House2_Hns_Text_Hello', FLAG, flag='FLAG_HIDE_TOWN_MAP', text=
        "DAISY: {PLAYER}! Is that really you? It's been ages!|My kid brother is the GYM LEADER in VIRIDIAN CITY now. Can you believe it?|"
        "But he goes out of town so often, it causes problems for the trainers."))
scene(LK + ': Mr. Fuji, the Soul House', 'Mr. Fuji doesn\'t remember the player who rescued him from the Pokémon Tower.',
      e('MrFuji_Text_Main_Hns', FLAG, flag='FLAG_RESCUED_MR_FUJI', text=
        "MR.FUJI: Welcome.|…Oh, it's you, {PLAYER}. It has been a long time.|"
        "You saved me from TEAM ROCKET in the POKéMON TOWER. I haven't forgotten.|"
        "I see you are still raising your POKéMON in a kind and loving manner.|"
        "POKéMON lovers come here to pay their respects to departed POKéMON.|"
        "Please offer condolences for the souls of the departed POKéMON.|I'm sure that will make them happy."))
scene(LK + ': Steven, Silph Co. and the Safari Zone',
      'At Silph Co. Steven says "I remember your eyes" to someone he may never have met; at the Safari Zone he '
      'introduces himself to someone he may know from Hoenn.',
      e('SaffronCity_SilphCo_Hns_Text_Steven2', INTRO, 'CHAR_STEVEN',
        "STEVEN: Hello. My name is STEVEN.|When I see a trainer whose eyes twinkle, I always remember. Yours certainly do.|"
        "You have a POKéDEX! So you are also in search of POKéMON! Let me see…|I think I can help you with that.|"
        "Let's say that you have stones in front of you. Which color would you pick?"),
      e('FuchsiaCity_SafariZoneEntrance_Hns_Text_StevenWelcome', MET, 'CHAR_STEVEN',
        "STEVEN: Oh! {PLAYER}! Fancy meeting you here.|My family's company recently purchased this SAFARI ZONE, and we've made many improvements.|"
        "You'll find very exotic POKéMON here. Especially if you increase your SAFARI LEVEL.|"
        "Just speak to the attendant here any time to increase your SAFARI LEVEL."),
      e('FuchsiaCity_SafariZoneEntrance_Hns_Text_StevenWelcome', INTRO, 'CHAR_STEVEN'))

# ============================================================================== Hoenn
scene('Hoenn: Steven, Granite Cave', 'Steven introduces himself to a player who may know him from the later Kanto.',
      e('GraniteCave_StevensRoom_Text_ImStevenLetterForMe', MET, 'CHAR_STEVEN',
        "STEVEN: Oh! {PLAYER}! I didn't expect to run into you here in HOENN.|"
        "I'm interested in rare stones, so I travel here and there. You know how it is.|Oh? A LETTER for me?"),
      e('GraniteCave_StevensRoom_Text_ImStevenLetterForMe', INTRO, 'CHAR_STEVEN'))

# ============================================================================== Sinnoh
scene('Sinnoh: Looker, Jubilife City', 'Looker introduces himself to a player who may know him from Unova.',
      e('JubilifeCity_Text_SNJIsSayingFamiliarToYou', MET, 'CHAR_LOOKER',
        "…Hm? Wait. You are… {PLAYER}! It is you!|We meet again! You know me, of course. Looker, of the International Police!|"
        "I am here in Sinnoh on a most important case.|Incidentally, is the saying, “Don’t be a thief!” familiar to you?"),
      e('JubilifeCity_Text_SNJIsSayingFamiliarToYou', INTRO, 'CHAR_LOOKER'))
scene('Sinnoh: Cynthia, Eterna City', 'Cynthia asks the name of a player who may know her from Unova.',
      e('EternaCity_Text_Cynthia', MET, 'CHAR_CYNTHIA',
        "Cynthia: Oh! {PLAYER}! What a wonderful surprise to see you here in Sinnoh!|"
        "Is that a Sinnoh POKéDEX? It brings back some memories.|This is my home region. I’ve been studying POKéMON mythology here lately.|"
        "Cynthia: Here in Eterna City, there is a statue of an ancient POKéMON.|Have you seen it already?|"
        "According to myth, it was an extremely powerful POKéMON.|"
        "Who knows? You may encounter something like it while you’re traveling with your POKéDEX.|"
        "Oh, I know! Try using this. It should be helpful."),
      e('EternaCity_Text_Cynthia', INTRO, 'CHAR_CYNTHIA'))
scene('Sinnoh: Professor Oak, Sandgem Lab (the National Dex)',
      'Rowan introduces his assistant and Oak says "very glad to meet you" to a player he may already know.',
      e('SandgemLab_EventScript_SNRowanDex_O3', MET, 'CHAR_OAK',
        "Professor Oak, let me introduce you to my young assistant…|Hm? You two already know each other?|"
        "This youngster has filled every page of the Sinnoh POKéDEX for me."),
      e('SandgemLab_EventScript_SNRowanDex_O4', MET, 'CHAR_OAK',
        "Oak: Why, {PLAYER}! So YOU'RE the fantastic young Trainer Professor Rowan has been praising!|"
        "I should have known! You've grown even more impressive since we last met.|"
        "You’ve also got an impeccable sense of timing.|You see, I had an errand to run for Professor Rowan on my visit here.|"
        "He’d asked me to bring the data for the National POKéDEX, you see.|"
        "So, since you’re here, let me upgrade your POKéDEX with the National Mode.|"
        "After all, there are many kinds of POKéMON in this world of ours!"),
      e('SandgemLab_EventScript_SNRowanDex_O4', INTRO, 'CHAR_OAK'))
scene('Sinnoh: Jasmine, Sunyshore City', 'Jasmine introduces herself to a player who may have her Mineral Badge.',
      e('SunyshoreCity_EventScript_SNJasmine_T1', MET, 'CHAR_JASMINE',
        "…Oh! {PLAYER}…? It’s me, Jasmine… From Olivine City, in Johto…|"
        "…Um… I didn’t expect to see you here in Sinnoh…|I came to see the lighthouse here… It’s much bigger than ours…"),
      e('SunyshoreCity_EventScript_SNJasmine_T1', INTRO, 'CHAR_JASMINE'))

# ============================================================================== Galar
GT = '{PLAY_BGM}カÀ'   # the hack's music change at the end of its Elite Four's lines
scene('Galar: Bianca, Motostoke (the Mega Ring)',
      'The hack\'s Bianca says she "came from Kalos". She\'s from Unova, and the player may know her.',
      e('Swsh_Text_88F4473', MET, 'CHAR_BIANCA',
        "Bianca: Heeey, {PLAYER}! It's me, Bianca!|I came all the way from Unova to Galar in search of new battles!|"
        "If you beat me, I'll give you a Mega Ring.|Wanna battle?"),
      e('Swsh_Text_88F4473', INTRO, 'CHAR_BIANCA',
        "Hi! My name is Bianca.|I came from Unova to Galar in search of new battles!|"
        "If you defeat me I’ll give you a Mega Ring.|Would you like to battle?"))
scene('Galar: the tournament\'s guests (Iris, Lance, Juan)',
      'Guests from other regions who may know the player. Meeting them here doesn\'t count as meeting them for other regions\' scenes.',
      e('Swsh_Text_889DDE8', MET, 'CHAR_IRIS',
        "Iris: Hey, {PLAYER}! Fancy seeing you here!|Let me show you the power of Dragons again!"),
      e('Swsh_Text_88A4B5B', MET, 'CHAR_LANCE',
        "Lance: {PLAYER}! I didn't expect to find you in Galar.|Now you'll have to face Lance, the Dragon Master, once more!"),
      e('Swsh_Text_88D0B8D', MET, 'CHAR_JUAN',
        "Juan: Ah, {PLAYER}! What a splendid reunion.|Get ready, another battle is coming!"))
scene('Galar: the hack\'s Elite Four (Lorelei, Bruno, Agatha, Lance)',
      'The hack kept FireRed\'s Elite Four, and Agatha still says Oak took the player under his wing. A player who beat '
      'FireRed\'s League has met all four.',
      e('Swsh_Text_8177FA4', MET, 'CHAR_LORELEI',
        "Welcome to the Pokémon League.|…Oh? We meet again.|I am Lorelei of the Elite Four. I haven't forgotten our battle.|"
        "No one can best me when it comes to icy Pokémon.|Your Pokémon will be at my mercy when they are frozen solid.|"
        "Hahaha! Are you ready?", tail=GT),
      e('Swsh_Text_817820F', MET, 'CHAR_BRUNO',
        "I am Bruno of the Elite Four!|Hm? You! We have battled before!|"
        "Through rigorous training, we have grown stronger since then.|{PLAYER}!|"
        "We will grind you down with our superior power!|Hoo hah!", tail=GT),
      e('Swsh_Text_817844D', MET, 'CHAR_AGATHA',
        "I am Agatha of the Elite Four.|So, it's you again, child. I haven't forgotten you.|"
        "Most Trainers just want to fiddle with their Pokédex these days.|They're wrong. Pokémon are for battling!|"
        "{PLAYER}! I’ll show you how a real Trainer battles!", tail=GT),
      e('Swsh_Text_817844D', ALWAYS, text=
        "I am Agatha of the Elite Four.|I hear you've caused quite a stir in this League, child.|"
        "Most Trainers just want to fiddle with their Pokédex these days.|They're wrong. Pokémon are for battling!|"
        "{PLAYER}! I’ll show you how a real Trainer battles!", tail=GT),
      e('Swsh_Text_817858D', ALWAYS, text=
        "I am Agatha of the Elite Four.|You're the child who's been causing a stir in this League, aren't you?|"
        "Most Trainers just want to fiddle with their Pokédex these days.|They're wrong. Pokémon are for battling!|"
        "{PLAYER}! I’ll show you how a real Trainer battles!", tail=GT),
      e('Swsh_Text_8178764', MET, 'CHAR_LANCE',
        "Ah! {PLAYER}! So we meet again!|I lead the Elite Four here.|You remember me: Lance the dragon Trainer.|"
        "My dragons are as mighty as ever. There's no being clever with them.|"
        "Well, are you ready to lose?|Your League challenge ends with me, {PLAYER}!", tail=GT))

# ============================================================================== Unova (Black)
scene('Unova (Black): Looker', 'Looker introduces himself to a player who may know him from Sinnoh.',
      e(('b1', 429, 27), MET, 'CHAR_LOOKER',
        "It is me! Looker, of the International Police!|…Hm? You are… {PLAYER}!|"
        "We meet again, my friend! To think that it is you I find here, in Unova!"),
      e(('b1', 429, 27), INTRO, 'CHAR_LOOKER'))
scene('Unova (Black): Cynthia, Undella Town',
      'Cynthia meets the player as a stranger who resembles "that Trainer who faced Giratina". The player may know '
      'her, or be that Trainer.',
      e(('b1', 456, 1), SINNOH, 'CHAR_CYNTHIA',
        "…It's you! {PLAYER}!|I'd know those intense eyes anywhere. The Trainer who faced Giratina!|"
        "What a wonderful surprise, meeting you here in Unova.|I'm still researching Pokémon myths, as always."),
      e(('b1', 456, 1), MET, 'CHAR_CYNTHIA',
        "Oh! {PLAYER}! What a surprise to see you here in Unova!|"
        "I'm still a Pokémon Trainer with an insatiable curiosity for researching Pokémon myths."),
      e(('b1', 456, 1), INTRO, 'CHAR_CYNTHIA'),
      e(('b1', 456, 3), MET, 'CHAR_CYNTHIA',
        "We've battled before, haven't we?|Let's see how far we've both come.|Would you care to be my opponent?"),
      e(('b1', 456, 7), SINNOH, 'CHAR_CYNTHIA',
        "Cynthia: That was beyond my expectation! What an exceptional battle!|It reminds me of when we faced Giratina together…|"
        "I love being here in spring and summer.|I can't stay all year, because there's so much to investigate in Sinnoh, as well.|"
        "You're a great Trainer, and it would make me happy to see you again sometime."))
scene('Unova (Black): Bianca, Castelia Gate',
      'For a visitor who already met Bianca, her battle line said "From Castelia, remember?". She may have been met in '
      'Galar instead, so it no longer says where (the line itself is in src/pw_met.c\'s Black table).')

# ============================================================================== output


def wrap(text, width=34):
    """'|' pages -> \\n / \\l / \\p lines of at most about `width` characters."""
    out = []
    for page in text.split('|'):
        words, lines, cur = page.split(' '), [], ''
        for w in words:
            n = len((cur + ' ' + w).replace('{PLAYER}', 'PPPPPPP')) if cur else len(w)
            if cur and n > width:
                lines.append(cur)
                cur = w
            else:
                cur = (cur + ' ' + w) if cur else w
        lines.append(cur)
        out.append(lines)
    parts = []
    for pi, lines in enumerate(out):
        for li, l in enumerate(lines):
            if li == len(lines) - 1:
                end = '' if pi == len(out) - 1 else '\\p'
            else:
                end = '\\n' if li == 0 else '\\l'
            parts.append(l + end)
    return parts


def c_text(text, tail):
    if '"' in text:
        sys.exit('straight double quote in %r' % text)
    parts = wrap(text)
    parts[-1] += tail
    return 'COMPOUND_STRING(\n        ' + '\n        '.join('"%s"' % p for p in parts) + ')'


def main():
    field, black, labels = [], [], []
    for _, _, ents in S:
        for label, cond, char, flag, text, tail in ents:
            if isinstance(label, tuple):
                black.append((label, cond, char, text))
            else:
                field.append((label, cond, char, flag, text, tail))
                if label not in labels:
                    labels.append(label)
    # the original lines must be global (::) to be named here
    missing = []
    for label in labels:
        found = False
        for d, _, fs in os.walk(os.path.join(ROOT, 'data')):
            for f in fs:
                if f.endswith('.inc'):
                    s = open(os.path.join(d, f), encoding='utf-8').read()
                    if re.search(r'^%s::' % re.escape(label), s, re.M):
                        found = True
                    elif re.search(r'^%s:\s*$' % re.escape(label), s, re.M):
                        missing.append('%s (in %s: make it %s::)' % (label, os.path.join(d, f), label))
                        found = True
        if not found:
            missing.append('%s (not found)' % label)
    if missing:
        sys.exit('cross_region_lines: these lines need fixing first:\n  ' + '\n  '.join(missing))
    h = ['// Generated by tools/pokemon_world/cross_region_lines.py (docs/pw_cross_region_rewrites.md): characters met in',
         '// more than one region, or again in a later version of a region. Do not edit; edit the script and re-run it.',
         '// The first entry for a line whose condition holds wins (src/pw_met.c).', '']
    for i in range(0, len(labels), 3):
        h.append('extern const u8 %s;' % ', '.join(l + '[]' for l in labels[i:i + 3]))
    h += ['', 'static const struct CrossRegionLine sCrossRegionLines[] =', '{']
    for label, cond, char, flag, text, tail in field:
        h.append('    {%s, %s, %s, %s, %s},' % (label, c_text(text, tail) if text else 'NULL', flag, char, cond))
    h += ['};', '', '// Black\'s lines: {text file, line, ...}', 'static const struct CrossRegionBwLine sCrossRegionBwLines[] =', '{']
    for (_, f, m), cond, char, text in black:
        h.append('    {%d, %d, %s, %s, %s},' % (f, m, c_text(text, '') if text else 'NULL', char, cond))
    h += ['};', '']
    with open(OUT_H, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(h))

    d = ['# Characters met in more than one region: rewritten lines', '',
         'Pokémon World\'s player is one person across every region, so a character can be met in two regions, or met '
         'again in a later version of the same region (FireRed\'s Kanto, then the later Kanto three years on; Black\'s '
         'Unova, then Black 2\'s). Their introductions and some other scenes assumed a first meeting, or a past only '
         'their own game\'s hero had. This doc lists every such scene that is rewritten, with the new lines.', '',
         'All of it is built. The lines come from `tools/pokemon_world/cross_region_lines.py`, which writes '
         '`src/data/pw_cross_region_lines.h` and this doc; `src/pw_met.c` picks the version. Black 2\'s rewrites '
         '(Cynthia among them) are in `docs/unova/later_unova_rewrites.md`. Edit the script and re-run it to change a line.', '',
         '## How a version is picked', '',
         '- **Met before** uses the met flags (`include/constants/pw_met.h`): a character counts as met once a scene '
         'that introduces them has played, or once the story shows it (their badge, their region\'s League, the opening '
         'of the region the player started in).',
         '- **No Johto badges**: the later Kanto\'s scenes assume the player came from Johto. Someone who went straight '
         'from FireRed\'s Kanto to the later Kanto (the time skip) hasn\'t.',
         '- **Not met yet**: the first meeting keeps its line (or gets a fixed one) and marks the character met, so the '
         'next region knows.',
         '- Where a character can be met in several places, the reunion line doesn\'t say where.', '',
         'Conditions are checked top to bottom; the first that holds wins. "Original" means the line is unchanged.', '']
    for title, why, ents in S:
        d += ['## ' + title, '', why, '']
        for label, cond, char, flag, text, tail in ents:
            who = '' if char == 'CHAR_NONE' else ' (`%s`)' % char
            cond_s = COND_DOC[cond] + ('' if cond != FLAG else ': `%s`' % flag)
            where = 'Black text file %d, line %d' % (label[1], label[2]) if isinstance(label, tuple) else '`%s`' % label
            d.append('- **%s%s** — %s' % (cond_s[0].upper() + cond_s[1:], who, where))
            if text:
                d.append('')
                for page in text.split('|'):
                    d.append('  > ' + page)
                d.append('')
            else:
                d.append('  - Original line, and marks them met.')
        d.append('')
    d += ['## Checked and left as they are', '',
          '- **Alola (on the Sevii Islands), the Shadow Pokémon story and the Kalos update** were written with these checks '
          'from the start (Oak and Mr. Pokémon at the egg, Emma\'s Looker line, Kukui\'s letters).',
          '- **Black 2\'s cast who were in Black** are covered by `docs/unova/later_unova_rewrites.md`.',
          '- **The Pokémon World Tournament** (Black 2) introduces every region\'s leaders as an announcer would; nothing '
          'there assumes a first meeting.',
          '- **Galar\'s FireRed leftovers** (Brock\'s Gym in Motostoke, Oak\'s parcel and aides, Oak handing out starters): '
          'no warp or script reaches those maps, or they are the hack\'s skipped opening.',
          '- **Bill and Celio on the Isle of Armor** (a FireRed One Island scene the Galar hack kept): its map can be reached, '
          'but it wasn\'t checked whether anything shows them; not changed.',
          '- **Iris in Black** may have been met first in Galar\'s tournament, which doesn\'t mark her met, so her Black '
          'scenes stay as they are.',
          '- **Gym statues** in the later Kanto still list "Blue, Red" until the player wins there.', '']
    with open(OUT_DOC, 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('\n'.join(d))
    print('cross_region_lines: %d field lines, %d Black lines' % (len(field), len(black)))


if __name__ == '__main__':
    main()
