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
extern const u8 Swsh_Text_882B296[], Swsh_Text_82D1340[], Swsh_Text_882BFB3[], Swsh_Text_8A65F5D[], Swsh_Text_8A66F75[], Swsh_Text_82DDE80[], Swsh_Text_882483A[], Swsh_Text_8C03984[], Swsh_Text_8A235AE[], Swsh_Text_8A96492[], Swsh_Text_898EE85[], Swsh_Text_898EED4[];
extern const u8 Swsh_Text_82D1240[], Swsh_Text_882B221[];
extern const u8 Route22_Text_EarlyRivalIntro[], Route22_Text_EarlyRivalPostBattle[], CeruleanCity_Text_RivalIntro[], PalletTown_PlayersHouse_1F_Text_YouShouldTakeQuickRest[], PalletTown_PlayersHouse_1F_Text_LookingGreatTakeCare[], PalletTown_RivalsHouse_Text_ErrandForGrandpaThisWillHelp[], PokemonLeague_ChampionsRoom_Text_OakCongratulations[], Route25_SeaCottage_Text_SSAnnePartyYouGoInstead[], OneIsland_PokemonCenter_1F_Text_BillsHometownInGoldenrod[], OneIsland_PokemonCenter_1F_Text_CameFromPalletDontKnowIt[], CinnabarIsland_Text_HeyIfItIsntPlayer[], CinnabarIsland_Text_ComeWithMeToOneIsland[], Route16_NorthEntrance_2F_Text_GiveAmuletCoinIfCaught40[], Route2_EastBuilding_Text_GiveHM05IfSeen10Mons[], Route11_EastEntrance_2F_Text_GiveItemfinderIfCaught30[], Route15_WestEntrance_2F_Text_GiveItemIfCaughtEnough[];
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

// --- Johto ---------------------------------------------------------------------------------------
extern const u8 CherrygroveCity_Hns_Text_GuideGentIntro[],
    CherrygroveCity_Hns_Text_GuideGentPokecenter[],
    CherrygroveCity_Hns_Text_GuideGentMart[],
    CherrygroveCity_Hns_Text_GuideGentLuck[],
    CherrygroveCity_Hns_Text_RivalSeen[],
    Route30_Hns_Text_Elm_Disaster[],
    NewBarkTown_Hns_Text_PlayersHouse[],
    NewBarkTown_Hns_Text_FatManState3[],
    NewBarkTown_Hns_Text_LassState5[],
    NewBarkTown_House2_Hns_Text_ElmsWife[],
    NewBarkTown_Lab_Hns_Text_League[],
    NewBarkTown_Lab_Hns_Text_ElmGiveTicket1[],
    OlivineCity_PortInside_Hns_Text_Nationaldex4[],
    VioletCity_Hns_PokeCenter_Text_ElmsAideFavor[],
    VioletCity_Hns_PokeCenter_Text_ElmsAideNoRoom[],
    Route38_Hns_Text_EcruteakGateOfficer[],
    VioletGym_Text_BirdKeeperAbe_After_Hns[],
    Route27_Hns_Text_FisherMessage[];

extern const u8 Route103_Text_MayLetsBattle[],
    Route103_Text_MayDefeated[],
    Route103_Text_MayTimeToHeadBack[],
    Route103_Text_BrendanLetsBattle[],
    Route103_Text_BrendanDefeated[],
    Route103_Text_BrendanTimeToHeadBack[],
    OldaleTown_Text_MayLetsGoBack[],
    LittlerootTown_ProfessorBirchsLab_Text_HeardYouBeatRivalTakePokedex[],
    LittlerootTown_ProfessorBirchsLab_Text_ReceivedPokedex[],
    LittlerootTown_ProfessorBirchsLab_Text_ExplainPokedex[],
    LittlerootTown_ProfessorBirchsLab_Text_MayGotPokedexTooTakeThese[],
    LittlerootTown_ProfessorBirchsLab_Text_BrendanGotPokedexTooTakeThese[],
    RustboroCity_Text_MayImNotGoingToLose[],
    RustboroCity_Text_MayMrBrineyHint[],
    RustboroCity_Text_BrendanIWontGoEasy[],
    RustboroCity_Text_BrendanMrBrineyHint[],
    LavaridgeTown_Text_MayExplainGoGogglesChallengeDad[],
    LavaridgeTown_Text_BrendanExplainGoGogglesChallengeDad[],
    Route119_Text_MayExplainFly[],
    LilycoveCity_Text_BrendanDefeat[],
    MauvilleCity_BikeShop_Text_ExplainBikesChooseWhichOne[],
    LilycoveCity_PokemonTrainerFanClub_Text_YouveSurpassedYourFather[],
    LilycoveCity_PokemonTrainerFanClub_Text_LongWayToGoComparedToNorman[],
    PetalburgCity_Text_WellMaybeNot[],
    PetalburgCity_Gym_Text_GymGuidePostVictory[],
    PetalburgCity_Gym_Text_BerkePostBattle[],
    PetalburgCity_Gym_Text_BerkePostBadge[],
    PetalburgCity_Gym_Text_JodyPostBattle[],
    PetalburgCity_Gym_Text_LetMeBorrowPlayer[],
    PetalburgCity_Gym_Text_GiveEnigmaBerry[],
    RivalsHouse_1F_Text_ShouldGoHomeEverySoOften[],
    PW_Delta_Text_DadTickets[],
    PlayersHouse_1F_Text_TicketFromBrineyCameForYou[],
    PlayersHouse_1F_Text_PortsInSlateportLilycove[],
    PlayersHouse_1F_Text_BetterGetBackToGym[],
    PlayersHouse_1F_Text_DadShouldStayLonger[],
    PlayersHouse_1F_Text_IsThatABreakingStory[],
    PlayersHouse_1F_Text_WhatColorDidTheySay[],
    PlayersHouse_1F_Text_StillUnknownPokemon[],
    MatchCall_Text_MrStone6[];

extern const u8 PW_Megas_Text_Gift21[], RustboroCity_Text_DevelopedNewPokenavFeature[];
extern const u8 JubilifeCity_Text_PtNpc2[],
    JubilifeCity_Text_SNJAskD[],
    JubilifeCity_Text_SNJAskL[],
    JubilifeCity_Text_SNJManyD[],
    JubilifeCity_Text_SNJManyL[],
    JubilifeCity_Text_SNJFewD[],
    JubilifeCity_Text_SNJFewL[],
    JubilifeCity_Text_SNJFollowD[],
    JubilifeCity_Text_SNJFollowL[],
    JubilifeCity_Text_SNJRivalD[],
    JubilifeCity_Text_SNJRivalL[],
    JubilifeCity_PokemonSchool_Text_Barry[],
    Route203_Text_BarryIntro[],
    Route203_Text_BarryDefeat[],
    Route203_Text_BarryAfter[],
    CanalaveCity_Text_SNComeToLibrary[],
    OreburghCity_Text_PtNpc4[],
    TwinleafTown_Text_PtNpc3[];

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
        "You handled that calmly. I can tell\n"
        "you've been a TRAINER for a while.\p"
        "I'm the GYM LEADER here, and I\n"
        "don't often get challengers from\l"
        "abroad.\p"
        "Step out for a breath of air. When\n"
        "you're ready, come back in, and\l"
        "I'll be waiting at the back of the\l"
        "GYM."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanGoToRustboro, COMPOUND_STRING(
        "NORMAN: Step out for a breath of\n"
        "air first.\p"
        "When you come back in, I'll be\n"
        "waiting at the back of the GYM."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanGoToDewford, COMPOUND_STRING(
        "NORMAN: I see… So, you've beaten\n"
        "the GYM LEADER in RUSTBORO CITY.\p"
        "Across the sea in DEWFORD TOWN is a\n"
        "GYM LEADER named BRAWLY.\p"
        "You should go challenge him."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_NormanIntro, COMPOUND_STRING(
        "NORMAN: Hm… So, you made it through\n"
        "all of my TRAINERS.\p"
        "As I promised, we will have a\n"
        "POKéMON battle.\p"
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


    // Hoenn: the lines that took the player for Littleroot's own (whole scenes are in data/scripts/pw_visitor_hoenn.inc)
    {Route103_Text_MayLetsBattle, COMPOUND_STRING(
        "Oh, hi! Wait, is that one of my\n"
        "dad's POKéMON?\p"
        "Then you're {PLAYER}{KUN}! Dad said he\n"
        "was running off to meet you.\p"
        "I'm MAY. PROF. BIRCH is my dad, and\n"
        "I help him with his fieldwork.\p"
        "I've never battled a TRAINER from\n"
        "another region before.\p"
        "How about it? I want to see how\n"
        "strong you are!"), REGION_HOENN, CHAR_NONE, 0},
    {Route103_Text_MayDefeated, COMPOUND_STRING(
        "Wow! So that's how they battle\n"
        "where you come from!"), REGION_HOENN, CHAR_NONE, 0},
    {Route103_Text_MayTimeToHeadBack, COMPOUND_STRING(
        "MAY: That was fun! I can see why\n"
        "Dad was so excited.\p"
        "I'll have to train a lot harder to\n"
        "keep up with you!\p"
        "Let's go back to the LAB. Dad has\n"
        "something for you, too."), REGION_HOENN, CHAR_NONE, 0},
    {Route103_Text_BrendanLetsBattle, COMPOUND_STRING(
        "Hm? I don't know you… But I know\n"
        "that POKéMON. My dad gave it to\l"
        "you, right?\p"
        "So you're {PLAYER}, the TRAINER from\n"
        "far away.\p"
        "I'm BRENDAN. PROF. BIRCH is my dad.\n"
        "I do half of his fieldwork.\p"
        "I don't get to battle anyone from\n"
        "other regions. Show me what you can\l"
        "do!"), REGION_HOENN, CHAR_NONE, 0},
    {Route103_Text_BrendanDefeated, COMPOUND_STRING(
        "Huh. So they do know how to raise\n"
        "TRAINERS where you're from."), REGION_HOENN, CHAR_NONE, 0},
    {Route103_Text_BrendanTimeToHeadBack, COMPOUND_STRING(
        "BRENDAN: Okay, I get why my dad ran\n"
        "off to meet you.\p"
        "Don't get too comfortable. I'm\n"
        "going to catch up fast.\p"
        "Come on, back to the LAB. Dad has\n"
        "something for you."), REGION_HOENN, CHAR_NONE, 0},
    {OldaleTown_Text_MayLetsGoBack, COMPOUND_STRING(
        "MAY: {PLAYER}{KUN}! Over here! Dad's\n"
        "waiting for us at the LAB!"), REGION_HOENN, CHAR_NONE, 0},
    {LittlerootTown_ProfessorBirchsLab_Text_HeardYouBeatRivalTakePokedex, COMPOUND_STRING(
        "PROF. BIRCH: Oh, hi, {PLAYER}{KUN}! I\n"
        "heard you beat {RIVAL}. That's\l"
        "excellent!\p"
        "{RIVAL} has been helping with my\n"
        "research for years, so that's no\l"
        "small thing!\p"
        "You don't have a POKéDEX yet? Then\n"
        "please, take this one."), REGION_HOENN, CHAR_NONE, FLAG_SYS_POKEDEX_GET},
    {LittlerootTown_ProfessorBirchsLab_Text_HeardYouBeatRivalTakePokedex, COMPOUND_STRING(
        "PROF. BIRCH: Oh, hi, {PLAYER}{KUN}! I\n"
        "heard you beat {RIVAL}. That's\l"
        "excellent!\p"
        "{RIVAL} has been helping with my\n"
        "research for years, so that's no\l"
        "small thing!\p"
        "Let me see your POKéDEX for a\n"
        "moment. I'll add HOENN's POKéMON to\l"
        "it."), REGION_HOENN, CHAR_NONE, 0},
    {LittlerootTown_ProfessorBirchsLab_Text_ReceivedPokedex, COMPOUND_STRING(
        "{PLAYER} received the POKéDEX!"), REGION_HOENN, CHAR_NONE, FLAG_SYS_POKEDEX_GET},
    {LittlerootTown_ProfessorBirchsLab_Text_ReceivedPokedex, COMPOUND_STRING(
        "{PLAYER}'s POKéDEX was updated for\n"
        "HOENN!"), REGION_HOENN, CHAR_NONE, 0},
    {LittlerootTown_ProfessorBirchsLab_Text_ExplainPokedex, COMPOUND_STRING(
        "PROF. BIRCH: There! I don't need to\n"
        "tell you how a POKéDEX works.\p"
        "My kid, {RIVAL}, goes everywhere\n"
        "with one, and shows me every rare\l"
        "POKéMON.\p"
        "If you find something new out\n"
        "there, I'd love to see it, too!"), REGION_HOENN, CHAR_NONE, 0},
    {LittlerootTown_ProfessorBirchsLab_Text_MayGotPokedexTooTakeThese, COMPOUND_STRING(
        "MAY: Now we're both filling in the\n"
        "same POKéDEX!\p"
        "Here, these are from me. You can\n"
        "never have too many!"), REGION_HOENN, CHAR_NONE, 0},
    {LittlerootTown_ProfessorBirchsLab_Text_BrendanGotPokedexTooTakeThese, COMPOUND_STRING(
        "BRENDAN: So you're filling in\n"
        "HOENN's POKéDEX, too.\p"
        "Then here. I have more than I need."), REGION_HOENN, CHAR_NONE, 0},
    {RustboroCity_Text_MayImNotGoingToLose, COMPOUND_STRING(
        "MAY: I've been training ever since\n"
        "ROUTE 103, {PLAYER}{KUN}. I'm not going\l"
        "to lose!"), REGION_HOENN, CHAR_NONE, 0},
    {RustboroCity_Text_MayMrBrineyHint, COMPOUND_STRING(
        "MAY: Oh, by the way, MR. BRINEY,\n"
        "who I just passed…\p"
        "{PLAYER}{KUN}, you're not from HOENN, so\n"
        "you might not know this, but MR.\l"
        "BRINEY was once a revered seafarer."), REGION_HOENN, CHAR_NONE, 0},
    {RustboroCity_Text_BrendanIWontGoEasy, COMPOUND_STRING(
        "BRENDAN: You may be a big deal back\n"
        "home, but I won't go easy!"), REGION_HOENN, CHAR_NONE, 0},
    {RustboroCity_Text_BrendanMrBrineyHint, COMPOUND_STRING(
        "BRENDAN: By the way, you know MR.\n"
        "BRINEY? The guy I just passed?\p"
        "I bet you didn't know this, since\n"
        "you're not from HOENN, but MR.\l"
        "BRINEY was once a great sailor."), REGION_HOENN, CHAR_NONE, 0},
    {LavaridgeTown_Text_MayExplainGoGogglesChallengeDad, COMPOUND_STRING(
        "MAY: With those GO-GOGGLES, you'll\n"
        "have no trouble getting through the\l"
        "desert near ROUTE 111.\p"
        "But, wow, {PLAYER}{KUN}… You've come to a\n"
        "new region, and you're taking on\l"
        "all the GYMS again!\p"
        "I think I should challenge NORMAN\n"
        "in PETALBURG GYM myself.\p"
        "See you again!"), REGION_HOENN, CHAR_NONE, 0},
    {LavaridgeTown_Text_BrendanExplainGoGogglesChallengeDad, COMPOUND_STRING(
        "BRENDAN: Keep those with you if\n"
        "you're planning on going into that\l"
        "desert near ROUTE 111.\p"
        "Some POKéMON live only in the\n"
        "desert. You might look around for\l"
        "those.\p"
        "As for me, I'm considering\n"
        "challenging NORMAN, the GYM LEADER\l"
        "of PETALBURG. They say he's tough.\p"
        "See you around!"), REGION_HOENN, CHAR_NONE, 0},
    {Route119_Text_MayExplainFly, COMPOUND_STRING(
        "MAY: Use FLY, and your POKéMON will\n"
        "instantly carry you to any town\l"
        "you've already visited.\p"
        "But, to use FLY here, you need the\n"
        "GYM BADGE from FORTREE CITY.\p"
        "You should FLY back to LITTLEROOT\n"
        "for a change. My dad loves hearing\l"
        "how you're doing!\p"
        "Well, let's meet again somewhere,\n"
        "{PLAYER}{KUN}!"), REGION_HOENN, CHAR_NONE, 0},
    {LilycoveCity_Text_BrendanDefeat, COMPOUND_STRING(
        "Humph… You've done a lot of\n"
        "raising.\p"
        "That stings a bit. HOENN is\n"
        "supposed to be my home ground…"), REGION_HOENN, CHAR_NONE, 0},
    {MauvilleCity_BikeShop_Text_ExplainBikesChooseWhichOne, COMPOUND_STRING(
        "RYDEL: Hm, hm… … … … …\p"
        "You're saying that you came here\n"
        "all the way from another region?\p"
        "My goodness! That's ridiculously\n"
        "far!\p"
        "If you had one of my BIKES, you\n"
        "could go anywhere easily while\l"
        "feeling the gentle caress of the\l"
        "wind!\p"
        "I'll tell you what! I'll give you a\n"
        "BIKE!\p"
        "Oh, wait a second!\p"
        "I forgot to tell you that there are\n"
        "two kinds of BIKES!\p"
        "They are the MACH BIKE and the ACRO\n"
        "BIKE!\p"
        "The MACH BIKE is for cyclists who\n"
        "want to feel the wind with their\l"
        "bodies!\p"
        "And an ACRO BIKE is for those who\n"
        "prefer technical rides!\p"
        "I'm a real sweetheart, so you can\n"
        "have whichever one you like!\p"
        "Which one will you choose?"), REGION_HOENN, CHAR_NONE, 0},
    {LilycoveCity_PokemonTrainerFanClub_Text_YouveSurpassedYourFather, COMPOUND_STRING(
        "You've surpassed even NORMAN in\n"
        "every regard!\p"
        "I'm telling you, so there's no\n"
        "question about it at all!"), REGION_HOENN, CHAR_NONE, 0},
    {LilycoveCity_PokemonTrainerFanClub_Text_LongWayToGoComparedToNorman, COMPOUND_STRING(
        "NORMAN battled with more power,\n"
        "charisma, and showmanship than you.\p"
        "Even though people may say that\n"
        "you're strong…\p"
        "You've still got a long way to go\n"
        "compared to him."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Text_WellMaybeNot, COMPOUND_STRING(
        "… … … … … …\p"
        "Well, maybe not. Your clothes look\n"
        "like they've come a long way.\p"
        "You could be a TRAINER from abroad,\n"
        "or maybe you're just a tourist."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_GymGuidePostVictory, COMPOUND_STRING(
        "{PLAYER}! Whoa! You've overcome even\n"
        "NORMAN!\p"
        "Like, whoa! What a stunning turn of\n"
        "events!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_BerkePostBattle, COMPOUND_STRING(
        "NORMAN really is strong. He's a\n"
        "TRAINER worth my respect.\p"
        "And, I sense the same glow coming\n"
        "from you.\p"
        "I hope that you'll stage a terrific\n"
        "battle with him!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_BerkePostBadge, COMPOUND_STRING(
        "Since NORMAN became the LEADER, the\n"
        "TRAINERS of PETALBURG CITY have\l"
        "become a lot tougher."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_JodyPostBattle, COMPOUND_STRING(
        "The way you use your POKéMON… It's\n"
        "like our LEADER's style.\p"
        "Go on through! NORMAN is waiting!"), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_LetMeBorrowPlayer, COMPOUND_STRING(
        "NORMAN, you don't mind, do you?\p"
        "Let me borrow {PLAYER}{KUN} for a minute\n"
        "or two."), REGION_HOENN, CHAR_NONE, 0},
    {PetalburgCity_Gym_Text_GiveEnigmaBerry, COMPOUND_STRING(
        "NORMAN: Hi, {PLAYER}!\p"
        "I just received a very rare BERRY.\n"
        "I'd like you to have it."), REGION_HOENN, CHAR_NONE, 0},
    {RivalsHouse_1F_Text_ShouldGoHomeEverySoOften, COMPOUND_STRING(
        "I think it's wonderful for people\n"
        "to travel with POKéMON.\p"
        "But you're such a long way from\n"
        "home! Do call your mother every so\l"
        "often.\p"
        "She might not say it, but I'm sure\n"
        "she worries about you, {PLAYER}{KUN}."), REGION_HOENN, CHAR_NONE, 0},
    {PW_Delta_Text_DadTickets, COMPOUND_STRING(
        "NORMAN: {PLAYER}! Congratulations,\n"
        "CHAMPION of HOENN!\p"
        "I heard you were staying here, so I\n"
        "came over from PETALBURG to tell\l"
        "you in person.\p"
        "I was sent these tickets to the\n"
        "star show at the MOSSDEEP SPACE\l"
        "CENTER.\p"
        "Someone who saved HOENN should have\n"
        "them. There's one for you and one\l"
        "for a friend.\p"
        "Why don't you invite PROF. BIRCH's\n"
        "kid next door?\p"
        "Well, I'd better get back to the\n"
        "GYM. Have fun, {PLAYER}!"), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_TicketFromBrineyCameForYou, COMPOUND_STRING(
        "NORMAN: Hm? Ah, {PLAYER}! I was\n"
        "hoping to find you here.\p"
        "You look stronger than when we\n"
        "battled. But I haven't given up\l"
        "yet!\p"
        "Oh, yes, I have something for you.\n"
        "This came to my GYM from someone\l"
        "named MR. BRINEY."), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_PortsInSlateportLilycove, COMPOUND_STRING(
        "NORMAN: Hm, a TICKET for a ferry?\p"
        "If I recall, there are ferry ports\n"
        "in SLATEPORT and LILYCOVE."), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_BetterGetBackToGym, COMPOUND_STRING(
        "I'd better get back to PETALBURG\n"
        "GYM.\p"
        "Thank you for having me. I'm sorry\n"
        "to drop in like this."), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_DadShouldStayLonger, COMPOUND_STRING(
        "That NORMAN… He comes all this way,\n"
        "but all he talks about is POKéMON.\p"
        "He should have stayed for some tea."), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_IsThatABreakingStory, COMPOUND_STRING(
        "Oh? Is that a breaking news story?"), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_WhatColorDidTheySay, COMPOUND_STRING(
        "{PLAYER}, did you catch that?\p"
        "What color did the announcer say\n"
        "that POKéMON was?"), REGION_HOENN, CHAR_NONE, 0},
    {PlayersHouse_1F_Text_StillUnknownPokemon, COMPOUND_STRING(
        "Well, isn't that something! There\n"
        "are still unknown POKéMON."), REGION_HOENN, CHAR_NONE, 0},
    {MatchCall_Text_MrStone6, COMPOUND_STRING(
        "MR. STONE: What's that?\p"
        "You battled NORMAN of PETALBURG and\n"
        "defeated him?\p"
        "That's astounding!\p"
        "I had no idea that I befriended\n"
        "someone so special! Wahaha!"), REGION_HOENN, CHAR_NONE, 0},

    {PW_Megas_Text_Gift21, COMPOUND_STRING(
        "Oh, {PLAYER}! While you were out\n"
        "saving the world…\p"
        "Two beautiful stones landed right\n"
        "in our garden! One red, one blue.\p"
        "They sparkled like the eyes of\n"
        "those POKéMON from the TV. I think\l"
        "they're meant for you!"), REGION_HOENN, CHAR_NONE, 0},
    {RustboroCity_Text_DevelopedNewPokenavFeature, COMPOUND_STRING(
        "Oh! {PLAYER}{KUN}! The PRESIDENT said I'd\n"
        "find you around here.\p"
        "I've developed a new feature for\n"
        "the POKéNAV, and it turned out\l"
        "great!\p"
        "{PLAYER}, may I see yours?"), REGION_HOENN, CHAR_NONE, 0},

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

    // Sinnoh: the lines that took the player for Twinleaf's own (whole scenes are in data/scripts/pw_visitor_sinnoh.inc)
    {JubilifeCity_Text_PtNpc2, COMPOUND_STRING(
        "Hiya, where'd you come from?\p"
        "...\p"
        "Whoa, all the way from another\n"
        "region?! Welcome to Sinnoh!\p"
        "JUBILIFE CITY is the biggest city\n"
        "we've got. Don't get lost!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJAskD, COMPOUND_STRING(
        "Dawn: {PLAYER}! You made it! Are you\n"
        "getting along with your new\l"
        "POKéMON?"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJAskL, COMPOUND_STRING(
        "Lucas: Hey, {PLAYER}! You made it!\n"
        "How are you and your new POKéMON\l"
        "doing?"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJManyD, COMPOUND_STRING(
        "Wow! You've got {STR_VAR_1}\n"
        "POKéMON with you! I bet some of\l"
        "them have never been seen in\l"
        "Sinnoh!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJManyL, COMPOUND_STRING(
        "Whoa! {STR_VAR_1} POKéMON! I've\n"
        "only read about some of these!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJFewD, COMPOUND_STRING(
        "You're traveling light! I guess\n"
        "that's what an experienced Trainer\l"
        "looks like."), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJFewL, COMPOUND_STRING(
        "You travel light, huh? You must be\n"
        "really sure of your team."), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJFollowD, COMPOUND_STRING(
        "Oh, are you looking for {RIVAL}? I\n"
        "think I saw where he went!\p"
        "Come on, I'll show you around on\n"
        "the way!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJFollowL, COMPOUND_STRING(
        "Oh, you're looking for {RIVAL}? I\n"
        "saw him run past!\p"
        "Come on, I'll show you the way."), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJRivalD, COMPOUND_STRING(
        "{RIVAL} went in earlier. The blond\n"
        "boy with the scarf, right? He\l"
        "nearly ran me over!\p"
        "He could still be in there. OK, bye\n"
        "now!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_Text_SNJRivalL, COMPOUND_STRING(
        "{RIVAL} went in earlier. The blond\n"
        "guy with the scarf, right? He\l"
        "nearly ran me over!\p"
        "He might still be in there. OK, see\n"
        "you around!"), REGION_SINNOH, CHAR_NONE, 0},
    {JubilifeCity_PokemonSchool_Text_Barry, COMPOUND_STRING(
        "{RIVAL}: Hey! It's you! {PLAYER}, my\n"
        "rival from far away!\p"
        "Did you come to study, too? I\n"
        "already memorized everything on the\l"
        "blackboard!\p"
        "So, what brings you? Huh? You've\n"
        "got something for me?"), REGION_SINNOH, CHAR_NONE, 0},
    {Route203_Text_BarryIntro, COMPOUND_STRING(
        "{RIVAL}: {PLAYER}! There you are!\n"
        "I've been waiting forever! At least\l"
        "a minute!\p"
        "I said you were my rival, right?\n"
        "But we've never even battled!\p"
        "Show me how they battle where you\n"
        "come from!"), REGION_SINNOH, CHAR_NONE, 0},
    {Route203_Text_BarryDefeat, COMPOUND_STRING(
        "Waah! So that's how strong the\n"
        "world is?!"), REGION_SINNOH, CHAR_NONE, 0},
    {CanalaveCity_Text_SNComeToLibrary, COMPOUND_STRING(
        "{RIVAL}: Hey! That’s the Mine Badge!\n"
        "Good going!\p"
        "I bet you’ve got a whole pile of\n"
        "Badges from back home, too.\p"
        "Doesn’t matter! I’m still going to be\n"
        "tougher than you! You’ll see!\p"
        "Anyway, {PLAYER}, come with me to the\n"
        "library."), REGION_SINNOH, CHAR_NONE, 0},
    {Route203_Text_BarryAfter, COMPOUND_STRING(
        "{RIVAL}: OK! I get it now! If I can\n"
        "beat you, I can beat anybody!\p"
        "So don't you dare lose to anyone\n"
        "before I get to you! That's an\l"
        "order from your rival!\p"
        "First, I'm taking on the Oreburgh\n"
        "City POKéMON Gym! I'm gonna toughen\l"
        "up for that, totally!"), REGION_SINNOH, CHAR_NONE, 0},
    {OreburghCity_Text_PtNpc4, COMPOUND_STRING(
        "Some twitchy, impatient kid came\n"
        "running out of the Gym earlier. He\l"
        "almost knocked me over!"), REGION_SINNOH, CHAR_NONE, 0},
    {TwinleafTown_Text_PtNpc3, COMPOUND_STRING(
        "Hiya! We don't get many visitors in\n"
        "Twinleaf Town.\p"
        "If you met a kid in a big hurry,\n"
        "that was {RIVAL}. He lives here.\l"
        "When he stands still, that is."), REGION_SINNOH, CHAR_NONE, 0},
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
    // (Blue at the Viridian Gym: src/data/pw_cross_region_lines.h, with the versions for players who skipped Johto)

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
    // Kanto
    {Route22_Text_EarlyRivalIntro, COMPOUND_STRING(
        "{RIVAL}: Hey, you! Are you {PLAYER}?\p"
        "I’m {RIVAL}. PROF. OAK is my\n"
        "gramps. He won’t stop talking about\l"
        "some hotshot TRAINER from abroad.\p"
        "I don’t see what the fuss is about.\n"
        "You don’t even have a KANTO LEAGUE\l"
        "title!\p"
        "I’m the one who’s going to be the\n"
        "best TRAINER in KANTO. Come on,\l"
        "show me what you’ve got!"), REGION_KANTO, CHAR_NONE, 0},
    {Route22_Text_EarlyRivalPostBattle, COMPOUND_STRING(
        "So that’s how they battle where\n"
        "you’re from… Not bad.\p"
        "All right, {PLAYER}. From now on,\n"
        "you’re my rival! The LEAGUE is\l"
        "crawling with tough TRAINERS, and\l"
        "I’ll be the first to get past them.\p"
        "Try to keep up! Smell ya later!"), REGION_KANTO, CHAR_NONE, 0},
    {CeruleanCity_Text_RivalIntro, COMPOUND_STRING(
        "{RIVAL}: Yo! {PLAYER}! Still seeing\n"
        "the sights?\p"
        "I’m doing great! I caught a bunch\n"
        "of strong and smart POKéMON!\p"
        "Here, let me see what you caught,\n"
        "{PLAYER}!"), REGION_KANTO, CHAR_NONE, 0},
    {PalletTown_PlayersHouse_1F_Text_YouShouldTakeQuickRest, COMPOUND_STRING(
        "Oh, hello! You must be the TRAINER\n"
        "PROF. OAK told us about.\p"
        "You’ve come such a long way. My own\n"
        "child is off traveling, too.\l"
        "Please, rest here a while."), REGION_KANTO, CHAR_NONE, 0},
    {PalletTown_PlayersHouse_1F_Text_LookingGreatTakeCare, COMPOUND_STRING(
        "There! You and your POKéMON are\n"
        "looking great.\p"
        "Stop by whenever you’re in PALLET\n"
        "TOWN!"), REGION_KANTO, CHAR_NONE, 0},
    {PalletTown_RivalsHouse_Text_ErrandForGrandpaThisWillHelp, COMPOUND_STRING(
        "DAISY: Hi! You’re {PLAYER}, aren’t\n"
        "you? Grandpa told me all about you.\l"
        "I’m DAISY. You may have met my\l"
        "brother, {RIVAL}.\p"
        "You’ll want to find your way around\n"
        "KANTO. Here, this will help you."), REGION_KANTO, CHAR_NONE, 0},
    {PokemonLeague_ChampionsRoom_Text_OakCongratulations, COMPOUND_STRING(
        "OAK: So, you’ve won! Sincerely,\n"
        "congratulations! You’re the new\l"
        "POKéMON LEAGUE CHAMPION!\p"
        "You came to KANTO from so far away,\n"
        "and now you stand at its very top.\l"
        "{PLAYER}, it has been a joy to watch\l"
        "you!"), REGION_KANTO, CHAR_NONE, 0},
    {Route25_SeaCottage_Text_SSAnnePartyYouGoInstead, COMPOUND_STRING(
        "That’s for the cruise ship S.S.\n"
        "ANNE. They invited me to their\l"
        "party, but I can’t stand fancy\l"
        "do’s.\p"
        "Trouble is, she’s already set sail\n"
        "from VERMILION CITY. She’ll be back\l"
        "in a year.\p"
        "So it’s a souvenir, I guess. A rare\n"
        "one, though!"), REGION_KANTO, CHAR_NONE, 0},
    {OneIsland_PokemonCenter_1F_Text_BillsHometownInGoldenrod, COMPOUND_STRING(
        "By the way, {PLAYER}, you came here\n"
        "from another region, didn’t you?\l"
        "You must have seen so many places.\p"
        "BILL’s hometown is GOLDENROD CITY,\n"
        "where his folks still live. I’ve\l"
        "heard that it’s quite the festive,\l"
        "bustling city. I’d like to go there\l"
        "one day."), REGION_KANTO, CHAR_NONE, 0},
    {OneIsland_PokemonCenter_1F_Text_CameFromPalletDontKnowIt, COMPOUND_STRING(
        "Oh, you’re a stranger here! Hi!\n"
        "Where did you come from?\p"
        "…That far away? I don’t know it!"), REGION_KANTO, CHAR_NONE, 0},
    {CinnabarIsland_Text_HeyIfItIsntPlayer, COMPOUND_STRING(
        "Huh? Hey, are you {PLAYER}?"), REGION_KANTO, CHAR_NONE, FLAG_GOT_SS_TICKET},
    {CinnabarIsland_Text_ComeWithMeToOneIsland, COMPOUND_STRING(
        "PROF. OAK told me about you! I’m\n"
        "BILL. I made the POKéMON Storage\l"
        "System you use on your PC.\p"
        "Well, listen, since we met up here,\n"
        "how about spending time with me?\l"
        "There’s this little island in the\l"
        "far south called ONE ISLAND.\p"
        "A friend invited me, so I’m on my\n"
        "way out there. How about it? Do you\l"
        "feel like coming with me?"), REGION_KANTO, CHAR_NONE, FLAG_GOT_SS_TICKET},
    {Route16_NorthEntrance_2F_Text_GiveAmuletCoinIfCaught40, COMPOUND_STRING(
        "Hi! You’re {PLAYER}, right? I’m one\n"
        "of PROF. OAK’s AIDES.\p"
        "If your POKéDEX has complete data\n"
        "on 40 species, I’m supposed to give\l"
        "you a reward.\p"
        "PROF. OAK entrusted me with an\n"
        "AMULET COIN for you.\p"
        "So, {PLAYER}, let me ask you.\p"
        "Have you gathered data on at least\n"
        "40 kinds of POKéMON?"), REGION_KANTO, CHAR_NONE, 0},
    {Route2_EastBuilding_Text_GiveHM05IfSeen10Mons, COMPOUND_STRING(
        "Hi! You’re {PLAYER}, right? I’m one\n"
        "of PROF. OAK’s AIDES.\p"
        "If your POKéDEX has complete data\n"
        "on ten species, I’m supposed to\l"
        "give you a reward.\p"
        "PROF. OAK entrusted me with HM05\n"
        "for you.\p"
        "So, {PLAYER}, let me ask you.\p"
        "Have you gathered data on at least\n"
        "ten kinds of POKéMON?"), REGION_KANTO, CHAR_NONE, 0},
    {Route11_EastEntrance_2F_Text_GiveItemfinderIfCaught30, COMPOUND_STRING(
        "Hi! You’re {PLAYER}, right? I’m one\n"
        "of PROF. OAK’s AIDES.\p"
        "If your POKéDEX has complete data\n"
        "on {STR_VAR_1} species, I’m supposed to\l"
        "give you a reward.\p"
        "PROF. OAK entrusted me with the\n"
        "{STR_VAR_2} for you.\p"
        "So, {PLAYER}, let me ask you.\p"
        "Have you gathered data on at least\n"
        "{STR_VAR_1} kinds of POKéMON?"), REGION_KANTO, CHAR_NONE, 0},
    {Route15_WestEntrance_2F_Text_GiveItemIfCaughtEnough, COMPOUND_STRING(
        "Hi! You’re {PLAYER}, right? I’m one\n"
        "of PROF. OAK’s AIDES.\p"
        "If your POKéDEX has complete data\n"
        "on {STR_VAR_1} species, I’m supposed to\l"
        "give you a reward.\p"
        "PROF. OAK entrusted me with the\n"
        "{STR_VAR_2} for you.\p"
        "So, {PLAYER}, let me ask you.\p"
        "Have you gathered data on at least\n"
        "{STR_VAR_1} kinds of POKéMON?"), REGION_KANTO, CHAR_NONE, 0},
    // Galar
    {Swsh_Text_82D1240, COMPOUND_STRING(
        "Magnolia: Goodness, no. There are\n"
        "still many mysteries I haven’t\l"
        "solved. I was hoping my\l"
        "granddaughter would take over my\l"
        "research, but…"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_882B221, COMPOUND_STRING(
        "Magnolia: Oh, there you are, dears!\n"
        "I didn’t even notice you coming\l"
        "out.\p"
        "{PLAYER}, this is Leon, our\n"
        "Champion. And you’ve met his little\l"
        "brother, Hop, I hear!"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_882B296, COMPOUND_STRING(
        "Magnolia: Hop, honey. I see you’ve\n"
        "found our guest!\p"
        "{PLAYER} has come to us all the way\n"
        "from abroad. I trust you’ll make\l"
        "them feel welcome, both of you."), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_82D1340, COMPOUND_STRING(
        "Leon: Have you seen Dynamax up\n"
        "close yet, {PLAYER}? Professor\l"
        "Magnolia’s been researching it for\l"
        "years and years.\p"
        "You’ll want to know about it if\n"
        "you’re going to battle in Galar!"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_882BFB3, COMPOUND_STRING(
        "Hop: Ah, right. You’ve done heaps\n"
        "of research on the Dynamax\l"
        "phenomenon, haven’t you, Professor?\p"
        "Then please! Give {PLAYER} and me\n"
        "the power to Dynamax our Pokémon!\p"
        "First I meet that mad Pokémon in\n"
        "the Slumbering Weald, then a rival\l"
        "from abroad, and now this… It looks\l"
        "like we’re destined for a Pokémon\l"
        "adventure!"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8A65F5D, COMPOUND_STRING(
        "Leon: Now that was a proper battle!\p"
        "Charizard and I were feeling the\n"
        "thrill of it in every cell of our\l"
        "bodies! Hop, I hope you learned\l"
        "from it…\p"
        "You’ve really grown up a bit,\n"
        "little brother!\p"
        "And {PLAYER}, so that’s how they\n"
        "battle where you’re from! I’d like\l"
        "to see a lot more of that."), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8A66F75, COMPOUND_STRING(
        "Hop: Er, well, there was this weird\n"
        "heavy fog, and this even weirder\l"
        "Pokémon appeared…\p"
        "I tried to fight it off! But then I\n"
        "think I passed out or something.\l"
        "{PLAYER} hadn’t even got to Galar\l"
        "yet.\p"
        "It’s all pretty hazy."), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_82DDE80, COMPOUND_STRING(
        "Hop: There you are! This is\n"
        "Motostoke Stadium. It’s where the\l"
        "Opening Ceremony takes place!\p"
        "Everyone will be watching. My mum,\n"
        "the whole of Galar… I bet they’ll\l"
        "even show it back where you’re\l"
        "from!\p"
        "This makes me nervous, seriously!\n"
        "But I’m really excited, too! Come\l"
        "on, {PLAYER}! It’s time for all of\l"
        "Galar to know our names."), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_882483A, COMPOUND_STRING(
        "Hop: What’s with this fog?! It’s\n"
        "even worse than the last time I\l"
        "came here…"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8C03984, COMPOUND_STRING(
        "Sonia: Hop met a mysterious Pokémon\n"
        "back in the Slumbering Weald…\l"
        "Perhaps… you two can become new\l"
        "heroes.\p"
        "Hop: What, like some hero waving\n"
        "around a sword and shield? Pull the\l"
        "other one.\p"
        "Though… I guess I’d fancy a sword,\n"
        "if I had to take my pick.\p"
        "Sonia: What kind of battle do you\n"
        "think the heroes had back then?"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8A235AE, COMPOUND_STRING(
        "Hop’s mum: Haven’t you been\n"
        "watching the news at all? The\l"
        "tournament is off, Sonia! The\l"
        "chairman saw to that, and to\l"
        "sending the entire region into a\l"
        "state of havoc!"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_8A96492, COMPOUND_STRING(
        "Hop’s mum: There’s a great black\n"
        "storm or something raging over\l"
        "Hammerlocke Stadium.\p"
        "What’re they calling it? The\n"
        "Darkest Day? It’s thrown everything\l"
        "into disarray!\p"
        "I’m sure we don’t need to worry too\n"
        "much… Leon will take care of\l"
        "everything, right?"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_898EE85, COMPOUND_STRING(
        "Oh, hello! You’re {PLAYER}, aren’t\n"
        "you? Hop next door hasn’t stopped\l"
        "talking about you.\p"
        "You must be tired, coming all this\n"
        "way. Why don’t you rest a bit?"), REGION_GALAR, CHAR_NONE, 0},
    {Swsh_Text_898EED4, COMPOUND_STRING(
        "It’s lovely to have a guest. My own\n"
        "child is off travelling, so the\l"
        "house is awfully quiet.\p"
        "Here, I’d like you to have this.\n"
        "Enjoy your time in Galar!"), REGION_GALAR, CHAR_NONE, 0},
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
    // Johto (whole scenes are in data/scripts/pw_visitor_johto.inc)
    {CherrygroveCity_Hns_Text_GuideGentIntro, COMPOUND_STRING(
        "You're not from around here, are\n"
        "you? I can tell!\p"
        "They call me the GUIDE GENT. Showing\n"
        "visitors around CHERRYGROVE CITY is\l"
        "my pride and joy!\p"
        "Would you like a tour?"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {CherrygroveCity_Hns_Text_GuideGentPokecenter, COMPOUND_STRING(
        "This is our POKéMON CENTER.\p"
        "I'm sure you know all about those,\n"
        "so let's keep moving!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {CherrygroveCity_Hns_Text_GuideGentMart, COMPOUND_STRING(
        "This is our POKéMON MART.\p"
        "You'll want to stock up here before\n"
        "you head north."), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {CherrygroveCity_Hns_Text_GuideGentLuck, COMPOUND_STRING(
        "Enjoy your stay in JOHTO!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {CherrygroveCity_Hns_Text_RivalSeen, COMPOUND_STRING(
        "… … … … … … … …\p"
        "You got a POKéMON at the LAB.\p"
        "I know who you are. {PLAYER}, the\n"
        "INDIGO CHAMPION. The kid who broke\l"
        "up TEAM ROCKET…\p"
        "Humph! They only lost because they\n"
        "were weak.\p"
        "I'm not like them. I have a good\n"
        "POKéMON, too. I'll show you what I\l"
        "mean!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_INDIGO_CHAMPION},
    {CherrygroveCity_Hns_Text_RivalSeen, COMPOUND_STRING(
        "… … … … … … … …\p"
        "You got a POKéMON at the LAB.\p"
        "They say you're the CHAMPION of some\n"
        "far-off region.\p"
        "Humph! That means nothing here.\p"
        "I have a good POKéMON, too. I'll\n"
        "show you what I mean!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_CHAMPION},
    {CherrygroveCity_Hns_Text_RivalSeen, COMPOUND_STRING(
        "… … … … … … … …\p"
        "You got a POKéMON at the LAB. And\n"
        "you're not even from here.\p"
        "What a waste, giving it to some\n"
        "tourist.\p"
        "Well, I have a good POKéMON, too.\n"
        "I'll show you what I mean!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {Route30_Hns_Text_Elm_Disaster, COMPOUND_STRING(
        "PROF.ELM: H-hello? {PLAYER}? It's a\n"
        "disaster!\p"
        "Someone broke into the lab and stole\n"
        "a POKéMON!\p"
        "It was a boy with red hair. He ran\n"
        "off toward CHERRYGROVE CITY!\p"
        "I hate to ask when you've only just\n"
        "arrived, but… please come back here!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {NewBarkTown_Hns_Text_PlayersHouse, COMPOUND_STRING(
        "A cozy house. There's a note by the\n"
        "door.\p"
        "“Travelers are always welcome to\n"
        "rest here!”"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {NewBarkTown_Hns_Text_FatManState3, COMPOUND_STRING(
        "Yo! You're the TRAINER from another\n"
        "region, right?\p"
        "I hear PROF.ELM discovered some new\n"
        "POKéMON."), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {NewBarkTown_Hns_Text_LassState5, COMPOUND_STRING(
        "You came here from another region,\n"
        "didn't you?\p"
        "I'd love to go on a journey like\n"
        "that someday!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {NewBarkTown_House2_Hns_Text_ElmsWife, COMPOUND_STRING(
        "Hello! You must be {PLAYER}. My\n"
        "husband hasn't stopped talking about\l"
        "you!\p"
        "He's always so busy--I hope he's OK.\p"
        "When he's caught up in his POKéMON\n"
        "research, he even forgets to eat."), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {NewBarkTown_Lab_Hns_Text_League, COMPOUND_STRING(
        "PROF.ELM: Hahaha... Good job!\p"
        "That rare EGG has brought you a lot\n"
        "of trouble, huh?\p"
        "You came to JOHTO as a visitor, and\n"
        "look at everything you've done for\l"
        "us!\p"
        "You're ready for the LEAGUE. You\n"
        "know INDIGO PLATEAU better than\l"
        "anyone, {PLAYER}!\p"
        "But this time, you'll face it as\n"
        "JOHTO's challenger. Follow ROUTE 27\l"
        "to ROUTE 26, then go straight north!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_INDIGO_CHAMPION},
    {NewBarkTown_Lab_Hns_Text_ElmGiveTicket1, COMPOUND_STRING(
        "ELM: {PLAYER}! There you are!\p"
        "I called because I have something\n"
        "for you.\p"
        "See? It's an S.S.TICKET.\p"
        "Now you can sail between here and\n"
        "KANTO whenever you like!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_KNOWS_KANTO},
    {NewBarkTown_Lab_Hns_Text_ElmGiveTicket1, COMPOUND_STRING(
        "ELM: {PLAYER}! There you are!\p"
        "I called because I have something\n"
        "for you.\p"
        "See? It's an S.S.TICKET.\p"
        "You've never been to KANTO, have\n"
        "you? This will take you there!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {OlivineCity_PortInside_Hns_Text_Nationaldex4, COMPOUND_STRING(
        "Oh, time flies!\p"
        "I have a radio show to record at\n"
        "GOLDENROD RADIO TOWER.\p"
        "If you're heading back to KANTO, do\n"
        "drop by my lab in PALLET TOWN! It's\l"
        "always good to see you."), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_KNOWS_KANTO},
    {VioletCity_Hns_PokeCenter_Text_ElmsAideFavor, COMPOUND_STRING(
        "{PLAYER}! We met at PROF.ELM's lab,\n"
        "remember?\p"
        "He asked me to find you. He has\n"
        "another favor to ask.\p"
        "Would you take the POKéMON EGG?"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {VioletCity_Hns_PokeCenter_Text_ElmsAideNoRoom, COMPOUND_STRING(
        "{PLAYER}! We met at PROF.ELM's lab,\n"
        "remember?\p"
        "He asked me to find you. He has\n"
        "another favor to ask.\p"
        "Would you take the POKéMON EGG?\p"
        "Oh, wait... You need to make room in\n"
        "your party first."), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {Route38_Hns_Text_EcruteakGateOfficer, COMPOUND_STRING(
        "Where did you say you're from?\p"
        "Another region?!\p"
        "You've come a really long way to get\n"
        "here!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {VioletGym_Text_BirdKeeperAbe_After_Hns, COMPOUND_STRING(
        "So this is how strong you have to be\n"
        "to travel from region to region…"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_ANYONE},
    {Route27_Hns_Text_FisherMessage, COMPOUND_STRING(
        "Do you know what you just did?\p"
        "You've walked out of JOHTO and into\n"
        "KANTO!\p"
        "…Huh? You've been to KANTO before?\n"
        "Then welcome back!"), REGION_JOHTO, CHAR_NONE, 0, FALSE, LINE_KNOWS_KANTO},
};
