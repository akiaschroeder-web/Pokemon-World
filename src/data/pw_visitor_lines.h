// Pokémon World: script lines a visitor sees differently (src/pw_met.c, PW_FieldTextOverride).
// {original line, the visitor's line, region, character (CHAR_NONE: any visitor), unless this flag}.
// The first entry that applies wins, so a character's introduction comes before their other versions.
// The original lines' labels are made global (::) in their scripts so they can be named here.

// --- Hoenn ---------------------------------------------------------------------------------------
// Norman is the player's father only in a game started in Hoenn; a visitor meets the Petalburg Gym
// Leader as a stranger.
extern const u8 PetalburgCity_Gym_Text_DadYoureHereWithYourPokemon[], PetalburgCity_Gym_Text_DadOhYoureWallyRight[],
    PetalburgCity_Gym_Text_DadHmISee[], PetalburgCity_Gym_Text_DadPlayerGoWithWally[],
    PetalburgCity_Gym_Text_WallyThankYouAndDadGivesPokeBall[], PetalburgCity_Gym_Text_DadSoDidItWorkOut[],
    PetalburgCity_Gym_Text_DadGoCollectBadges[], PetalburgCity_Gym_Text_NormanGoToRustboro[],
    PetalburgCity_Gym_Text_NormanGoToDewford[], PetalburgCity_Gym_Text_NormanIntro[],
    PetalburgCity_Gym_Text_NormanDefeat[], PetalburgCity_Gym_Text_DadHappyAndSad[],
    PetalburgCity_Gym_Text_DadGoingToKeepTraining[], PetalburgCity_Gym_Text_DadNoAmountOfTrainingIsEnough[],
    PetalburgCity_Gym_Text_NormanPreRematch[], PetalburgCity_Gym_Text_NormanPostRematch[],
    PetalburgCity_Gym_Text_NormanRematchNeedTwoMons[];
extern const u8 Route120_Text_StevenGreeting[], Route120_Text_StevenGiveDevonScope[];
extern const u8 MauvilleCity_Text_WallyWillYouBattleMe[];
extern const u8 VictoryRoad_1F_Text_WallyNotGoingToLoseAnymore[], VictoryRoad_1F_Text_WallyEntranceDefeat[],
    VictoryRoad_1F_Text_WallyPostEntranceBattle[];

// --- Sinnoh --------------------------------------------------------------------------------------
// Canalave's library: Rowan's briefing, with the assistant and Barry; Cynthia at Lake Valor
extern const u8 CanalaveCity_Library_F3_Text_SNLEveryone[], CanalaveCity_Library_F3_Text_SNLCountD[],
    CanalaveCity_Library_F3_Text_SNLCountL[], CanalaveCity_Library_F3_Text_SNLBolted[],
    CanalaveCity_Library_F3_Text_SNLYeah[];
extern const u8 ValorLakefront_Text_SNIHadToTalk[];

// --- Reunions: met in FireRed's Kanto, met again in Johto or the later Kanto ----------------------
extern const u8 LakeOfRage_Hns_Text_LanceIntro1[], PokemonLeague_KogasRoom_Hns_Text_Before[],
    PokemonLeague_BrunosRoom_Hns_Text_Before[], EcruteakCity_Hns_PokemonCenter1F_Text_Bill1[],
    ViridianCity_Gym_Hns_Text_LeaderBlue_Before[];

// --- Galar ---------------------------------------------------------------------------------------
// Hop meets a visitor on arrival (data/scripts/pw_visitor.inc); these lines remember Postwick and the
// Slumbering Weald together.
extern const u8 Swsh_Text_8818A9C[], Swsh_Text_8ADA2D9[], Swsh_Text_882D13C[], Swsh_Text_8A77393[];
extern const u8 Swsh_Text_882B55C[], Swsh_Text_882B61E[];   // Route 2: Leon's endorsement

static const u8 sText_HopWealdVisitor[] = _(
    "Hop: Back home, before I set out, I\n"
    "got lost in the Slumbering Weald.\p"
    "There was this mad Pokémon in the\n"
    "fog! Do you think…it could've been\l"
    "one of them? The sword or shield\l"
    "Pokémon?\p"
    "Sonia: Oh, that's right! You were\n"
    "in the Slumbering Weald, Hop.\p"
    "I only started this journey\n"
    "because my gran told me to, but\l"
    "this is turning out to be too\l"
    "much fun! You've got to tell me\l"
    "more.\p"
    "How about we discuss this over\n"
    "a meal? Go on, what do you want\l"
    "to eat? Let's get our orders in!");

static const struct VisitorLine sVisitorLines[] =
{
    // Petalburg Gym: Norman
    {PetalburgCity_Gym_Text_DadYoureHereWithYourPokemon, COMPOUND_STRING(
        "NORMAN: Hm?\p"
        "A TRAINER I haven't seen before.\n"
        "I'm NORMAN, this GYM's LEADER.\p"
        "And you are…? {PLAYER}, is it?\n"
        "Not from around here, I take it.\p"
        "I see you've brought POKéMON with\n"
        "you. Good. HOENN is a fine place to\l"
        "raise them."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadOhYoureWallyRight, COMPOUND_STRING(
        "NORMAN: Hm? You're… Uh… Oh, right.\n"
        "You're WALLY, right?"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadHmISee, COMPOUND_STRING("NORMAN: Hm. I see."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadPlayerGoWithWally, COMPOUND_STRING(
        "NORMAN: {PLAYER}, would you do me a\n"
        "favor?\p"
        "Go with WALLY and make sure that he\n"
        "safely catches a POKéMON."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_WallyThankYouAndDadGivesPokeBall, COMPOUND_STRING(
        "WALLY: Oh, wow!\n"
        "A POKéMON!\p"
        "NORMAN: Hm. I'll give you a POKé BALL,\n"
        "too. Go for it!\p"
        "WALLY received a POKé BALL!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadSoDidItWorkOut, COMPOUND_STRING("NORMAN: So, did it work out?"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadGoCollectBadges, COMPOUND_STRING(
        "NORMAN: Thank you, {PLAYER}.\p"
        "If you mean to take on HOENN's GYMS,\n"
        "here's my advice.\p"
        "Head for RUSTBORO CITY beyond this\n"
        "town, and challenge ROXANNE.\p"
        "After her, go on to the other GYMS\n"
        "and collect their BADGES.\p"
        "I'm a GYM LEADER, too. We'll battle\n"
        "one day, {PLAYER}, once you have\l"
        "four HOENN BADGES."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanGoToRustboro, COMPOUND_STRING(
        "NORMAN: Hm? Aren't you going to the\n"
        "POKéMON GYM in RUSTBORO CITY?\p"
        "However strong you were back home,\n"
        "in HOENN you start like everyone else.\p"
        "I'll battle you, {PLAYER}, when you\n"
        "can show me four GYM BADGES, okay?"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanGoToDewford, COMPOUND_STRING(
        "NORMAN: I see… So, you've beaten\n"
        "the GYM LEADER in RUSTBORO CITY.\p"
        "Across the sea in DEWFORD TOWN is a\n"
        "GYM LEADER named BRAWLY.\p"
        "You should go challenge him."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanIntro, COMPOUND_STRING(
        "NORMAN: Hm…\n"
        "So, you did get four GYM BADGES.\p"
        "Fine, as I promised, we will have\n"
        "a POKéMON battle.\p"
        "You've come a long way to stand in\n"
        "this GYM, {PLAYER}.\p"
        "I will do everything in my power as\n"
        "a GYM LEADER to win.\p"
        "{PLAYER}, you'd better give it your\n"
        "best shot, too!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanDefeat, COMPOUND_STRING(
        "…\p"
        "I… I can't believe it.\p"
        "I lost to a TRAINER from abroad?\p"
        "But, rules are rules!\n"
        "Here, take this."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadHappyAndSad, COMPOUND_STRING(
        "NORMAN: As the GYM LEADER, I can't\n"
        "express how upset I am…\p"
        "But it was a fine battle. My son\n"
        "would have loved to see it."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadGoingToKeepTraining, COMPOUND_STRING(
        "NORMAN: I'm going to stay here and\n"
        "redouble my training.\p"
        "It would bother me as a TRAINER to\n"
        "not avenge my loss to you, {PLAYER}!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_DadNoAmountOfTrainingIsEnough, COMPOUND_STRING(
        "NORMAN: {PLAYER}, how are things going?\p"
        "The world of POKéMON is deep.\p"
        "I honestly think that no amount of\n"
        "training would ever be enough."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanPreRematch, COMPOUND_STRING(
        "NORMAN: {PLAYER}…\n"
        "I had a feeling that you would come.\p"
        "I would never refuse to accept\n"
        "a challenge from you.\p"
        "We both owe it to each other to do\n"
        "the best we can. Isn't that right,\l"
        "{PLAYER}?"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanPostRematch, COMPOUND_STRING(
        "NORMAN: {PLAYER}…\n"
        "What is your dream?\p"
        "Mine is to see my son grow into a\n"
        "TRAINER like you."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanRematchNeedTwoMons, COMPOUND_STRING(
        "NORMAN: {PLAYER}…\n"
        "I had a feeling that you would come.\p"
        "Hm? Wait a second, {PLAYER}.\p"
        "Do you only have one POKéMON that is\n"
        "capable of battle?\p"
        "Sorry, but you'll have to come back\n"
        "with at least two POKéMON."), REGION_HOENN, CHAR_NONE, 0},

    // Route 120: Steven, if he wasn't met in Granite Cave (Dewford)
    {Route120_Text_StevenGreeting, COMPOUND_STRING(
        "STEVEN: Hm? Hello there.\n"
        "I don't believe we've met.\p"
        "I'm STEVEN. I travel around, looking\n"
        "for rare stones. And you are…?\p"
        "{PLAYER}{KUN}. A pleasure.\p"
        "There's something here that you can't\n"
        "see, right?\p"
        "Now, if I were to use this device on\n"
        "the invisible obstacle…\p"
        "No, no. Rather than describing it,\n"
        "I should just show you.\l"
        "That would be more fun.\p"
        "{PLAYER}{KUN}, are your POKéMON ready for\n"
        "battle?"), REGION_HOENN, CHAR_STEVEN, FLAG_DELIVERED_STEVEN_LETTER},
    {Route120_Text_StevenGiveDevonScope, COMPOUND_STRING(
        "STEVEN: I see…\n"
        "Your battle style is intriguing.\p"
        "You've clearly traveled far with\n"
        "those POKéMON.\p"
        "I'd like you to have this\n"
        "DEVON SCOPE.\p"
        "Who knows, there may be other\n"
        "concealed POKéMON."), REGION_HOENN, CHAR_NONE, FLAG_DELIVERED_STEVEN_LETTER},

    // Mauville: Wally, if he wasn't met at the Petalburg Gym
    {MauvilleCity_Text_WallyWillYouBattleMe, COMPOUND_STRING(
        "WALLY: Oh! You're a TRAINER, aren't\n"
        "you? I'm WALLY.\p"
        "What's your name? {PLAYER}?\p"
        "I just caught my first POKéMON, and\n"
        "we've gotten a lot stronger.\p"
        "{PLAYER}, I want my UNCLE to\n"
        "understand that.\p"
        "Please, will you have a battle\n"
        "with me?"), REGION_HOENN, CHAR_WALLY, 0},

    // Victory Road: Wally, if he never battled the player at Mauville
    {VictoryRoad_1F_Text_WallyNotGoingToLoseAnymore, COMPOUND_STRING(
        "WALLY: Hi! You're on your way to the\n"
        "POKéMON LEAGUE, too?\p"
        "I'm WALLY. And you are…?\n"
        "{PLAYER}? Nice to meet you!\p"
        "I used to be too sick to go anywhere,\n"
        "but my POKéMON gave me courage and\l"
        "strength!\p"
        "I made it all the way here, and I'm\n"
        "not going to lose!\p"
        "Okay… Here I come!"), REGION_HOENN, CHAR_WALLY, FLAG_DEFEATED_WALLY_MAUVILLE},
    {VictoryRoad_1F_Text_WallyNotGoingToLoseAnymore, COMPOUND_STRING(
        "WALLY: Hi! {PLAYER}!\p"
        "I bet you're surprised to see me here!\p"
        "I made it all the way here, and it's\n"
        "all thanks to you!\p"
        "I'm not going to lose!\p"
        "I'm going to win! For the POKéMON who\n"
        "gave me courage and strength!\p"
        "Okay… Here I come!"), REGION_HOENN, CHAR_NONE, FLAG_DEFEATED_WALLY_MAUVILLE},
    {VictoryRoad_1F_Text_WallyEntranceDefeat, COMPOUND_STRING(
        "Wow!\n"
        "{PLAYER}, you're really strong!"), REGION_HOENN, CHAR_NONE, FLAG_DEFEATED_WALLY_MAUVILLE},
    {VictoryRoad_1F_Text_WallyPostEntranceBattle, COMPOUND_STRING(
        "WALLY: I couldn't beat you today,\n"
        "{PLAYER}, but one of these days, I'll\l"
        "catch up to you!"), REGION_HOENN, CHAR_NONE, FLAG_DEFEATED_WALLY_MAUVILLE},

    // Canalave library (Sinnoh)
    {CanalaveCity_Library_F3_Text_SNLEveryone, COMPOUND_STRING(
        "Rowan: Hm! Everyone's here finally.\n"
        "So you are {PLAYER}, the TRAINER from\l"
        "abroad that this boy keeps talking about.\p"
        "I am ROWAN. I study the evolution of\n"
        "POKéMON."), REGION_SINNOH, CHAR_ROWAN, 0},
    {CanalaveCity_Library_F3_Text_SNLCountD, COMPOUND_STRING(
        "Dawn: You can count on me! It will help\n"
        "with my POKéDEX, too.\p"
        "Oh! I'm Dawn, the PROFESSOR's\n"
        "assistant. Nice to meet you!\p"
        "{PLAYER}, you'll go, too, won't you?"), REGION_SINNOH, CHAR_SINNOH_ASSISTANT, 0},
    {CanalaveCity_Library_F3_Text_SNLCountL, COMPOUND_STRING(
        "Lucas: You bet, Professor!\p"
        "This will add to the POKéDEX database\n"
        "and help advance your research.\p"
        "Oh, I'm Lucas, the PROFESSOR's\n"
        "assistant. Nice to meet you, {PLAYER}!"), REGION_SINNOH, CHAR_SINNOH_ASSISTANT, 0},
    {CanalaveCity_Library_F3_Text_SNLYeah, COMPOUND_STRING(
        "{RIVAL}: Uh... Yeah, of course!\n"
        "Gramps, you know how to call it!\p"
        "You can tell I'm the hotness!\p"
        "And, you know what? I was going to\n"
        "catch those legendary POKéMON for\l"
        "you anyway.\p"
        "You know, as thanks for my POKéMON."), REGION_SINNOH, CHAR_NONE, 0},
    // Lake Valor: Cynthia, met for the first time (she gives the SecretPotion)
    {ValorLakefront_Text_SNIHadToTalk, COMPOUND_STRING(
        "Cynthia: Oh, hello. I don't believe\n"
        "we've met. I'm Cynthia.\p"
        "You're a TRAINER from far away, aren't\n"
        "you? How is your POKéDEX filling up?\p"
        "I came to research the folklore about\n"
        "the lake, but...\p"
        "Well, it doesn't appear as if the lake is\n"
        "open to the public now.\p"
        "Have you heard the folklore about it?\p"
        "They say there is an island inside the\n"
        "lake.\p"
        "And inside that island is a mirage of a\n"
        "POKéMON.\p"
        "No one must enter the chamber of that\n"
        "POKéMON...\p"
        "Oh, that's right! I wanted to ask you\n"
        "about something else..."), REGION_SINNOH, CHAR_CYNTHIA, 0},

    // Reunions (anyone who met them in FireRed's Kanto)
    {LakeOfRage_Hns_Text_LanceIntro1, COMPOUND_STRING(
        "Did you come here because of\n"
        "the rumors?\p"
        "…{PLAYER}? It is you! We battled\n"
        "at the INDIGO PLATEAU, didn't we?\p"
        "I'm still LANCE, still a trainer\n"
        "like you."), REGION_NONE, CHAR_LANCE, 0, TRUE},
    {PokemonLeague_KogasRoom_Hns_Text_Before, COMPOUND_STRING(
        "Fwahahahaha!\p"
        "So, we meet again, {PLAYER}!\n"
        "Do you remember FUCHSIA's GYM?\p"
        "I am KOGA of the ELITE FOUR now.\n"
        "My ninja arts have only sharpened.\p"
        "Confusion, sleep, poison…\p"
        "Prepare to be the victim of my\n"
        "sinister technique!\p"
        "Fwahahahaha!\p"
        "POKéMON is not merely about brute\n"
        "force--you shall see soon enough!"), REGION_NONE, CHAR_KOGA, 0, TRUE},
    {PokemonLeague_BrunosRoom_Hns_Text_Before, COMPOUND_STRING(
        "I am BRUNO of the ELITE FOUR.\p"
        "Hm? You! The one who bested us at\n"
        "the INDIGO PLATEAU in KANTO!\p"
        "We have trained to the extreme since\n"
        "then. We are stronger now.\p"
        "Ready, {PLAYER}? You will bow down\n"
        "to our overwhelming power!\p"
        "Hoo hah!"), REGION_NONE, CHAR_BRUNO, 0, TRUE},
    {EcruteakCity_Hns_PokemonCenter1F_Text_Bill1, COMPOUND_STRING(
        "Hey! {PLAYER}! It's me, BILL!\p"
        "Fancy running into you all the way\n"
        "out in JOHTO!\p"
        "You've come at the right time."), REGION_NONE, CHAR_BILL, 0, TRUE},
    {ViridianCity_Gym_Hns_Text_LeaderBlue_Before, COMPOUND_STRING(
        "BLUE: Yo! Finally got here, huh?\p"
        "Three years, {PLAYER}. Three years\n"
        "since our battles in KANTO.\p"
        "And now you've conquered all the\n"
        "GYMS in JOHTO, too?\p"
        "Heh! I've gotten a whole lot stronger\n"
        "since then. This time's different.\p"
        "Ready, JOHTO CHAMP?"), REGION_NONE, CHAR_BLUE, 0, TRUE},

    // Galar: Leon on Route 2, endorsing a visitor alongside Hop
    {Swsh_Text_882B55C, COMPOUND_STRING(
        "Leon: So you're the Trainer from\n"
        "abroad Hop's been telling me about!\p"
        "I'm Leon, the Champion. Nice to\n"
        "meet you, {PLAYER}!\p"
        "Still… Hop's only just started out,\n"
        "and you've only just arrived in\l"
        "Galar. There's loads you two don't\l"
        "know yet!"), REGION_GALAR, CHAR_LEON, 0},
    {Swsh_Text_882B61E, COMPOUND_STRING(
        "Leon: Well, yeah… you're not wrong.\p"
        "Right, then.\n"
        "In that case… how about this?\p"
        "Let's see if the two of you can show\n"
        "me such a brilliant battle that I'm\l"
        "left with no choice but to endorse\l"
        "you.\p"
        "And don't worry. I'll make sure both\n"
        "your teams are in good shape before\l"
        "the battle starts."), REGION_GALAR, CHAR_NONE, 0},
    // Galar
    {Swsh_Text_8818A9C, sText_HopWealdVisitor, REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8ADA2D9, sText_HopWealdVisitor, REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_882D13C, COMPOUND_STRING(
        "Sonia: Hi! It looks like you two\n"
        "registered.\p"
        "Hop: Oh, hi Sonia! What are you\n"
        "doing here at the hotel?\p"
        "Sonia: I'm researching the\n"
        "mysterious Pokémon Hop saw in the\l"
        "Slumbering Weald. I think if I\l"
        "look at some Galar legends, I might\l"
        "discover something. Wanna join me?\l"
        "You are already here."), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8A77393, COMPOUND_STRING(
        "Hop: Remember? Back when you'd only\n"
        "just stepped off into Galar.\p"
        "When I made you my rival that day,\n"
        "I never would've dreamed that I'd\l"
        "end up standing here… facing you,\l"
        "of all people.\p"
        "But it's time I finish what I\n"
        "started… Got it?\l"
        "The one who'll become Champion is\l"
        "me!"), REGION_GALAR, CHAR_NONE, 0},
};
