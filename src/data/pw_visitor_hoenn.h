// Pokémon World: Hoenn's story in order for a visitor (src/pw_visitor.c), as Johto's (pw_visitor_johto.h)
enum
{
    HOENN_RIVAL,     // Birch's lab, May or Brendan on Route 103, and the Pokédex
    HOENN_WOODS,     // Team Aqua in Petalburg Woods
    HOENN_GOODS,     // the stolen Devon Goods (once Roxanne is beaten), up to Mr. Stone
    HOENN_LETTER,    // Steven's letter, and Slateport's museum
    HOENN_METEOR,    // Meteor Falls
    HOENN_CHIMNEY,   // Mt. Chimney
    HOENN_WEATHER,   // the Weather Institute
    HOENN_PYRE,      // Mt. Pyre
    HOENN_MAGMA,     // Team Magma's hideout
    HOENN_SUBMARINE, // Slateport's harbor and Team Aqua's hideout
    HOENN_SPACE,     // Mossdeep's Space Center (once Tate and Liza are beaten)
    HOENN_CAVERN,    // the Seafloor Cavern
    HOENN_SKY,       // Sootopolis and the Sky Pillar
    HOENN_CHAPTERS,
    HOENN_NEVER = 0xFF, // not for a visitor
};

// done 0: a flag
static const struct { u16 id; u16 done; } sHoennChapters[HOENN_CHAPTERS] =
{
    [HOENN_RIVAL] = {VAR_BIRCH_LAB_STATE, 5},
    [HOENN_WOODS] = {VAR_PETALBURG_WOODS_STATE, 1},
    [HOENN_GOODS] = {VAR_DEVON_CORP_3F_STATE, 1},
    [HOENN_LETTER] = {FLAG_DELIVERED_DEVON_GOODS, 0},
    [HOENN_METEOR] = {VAR_METEOR_FALLS_STATE, 1},
    [HOENN_CHIMNEY] = {FLAG_DEFEATED_EVIL_TEAM_MT_CHIMNEY, 0},
    [HOENN_WEATHER] = {VAR_WEATHER_INSTITUTE_STATE, 1},
    [HOENN_PYRE] = {VAR_MT_PYRE_STATE, 1},
    [HOENN_MAGMA] = {FLAG_GROUDON_AWAKENED_MAGMA_HIDEOUT, 0},
    [HOENN_SUBMARINE] = {FLAG_TEAM_AQUA_ESCAPED_IN_SUBMARINE, 0},
    [HOENN_SPACE] = {VAR_MOSSDEEP_CITY_STATE, 3},
    [HOENN_CAVERN] = {VAR_SEAFLOOR_CAVERN_STATE, 1},
    [HOENN_SKY] = {FLAG_SOOTOPOLIS_ARCHIE_MAXIE_LEAVE, 0},
};

extern const u8 PetalburgCity_EventScript_ShowGymToPlayer0[];
extern const u8 PetalburgCity_EventScript_ShowGymToPlayer1[];
extern const u8 PetalburgCity_EventScript_ShowGymToPlayer2[];
extern const u8 PetalburgCity_EventScript_ShowGymToPlayer3[];
extern const u8 PetalburgWoods_EventScript_DevonResearcherLeft[];
extern const u8 PetalburgWoods_EventScript_DevonResearcherRight[];
extern const u8 RustboroCity_EventScript_StolenGoodsTrigger0[];
extern const u8 RustboroCity_EventScript_StolenGoodsTrigger1[];
extern const u8 RustboroCity_EventScript_StolenGoodsTrigger2[];
extern const u8 RustboroCity_EventScript_StolenGoodsTrigger3[];
extern const u8 RustboroCity_EventScript_StolenGoodsTrigger4[];
extern const u8 MeteorFalls_1F_1R_EventScript_MagmaStealsMeteoriteScene[];
extern const u8 Route118_EventScript_StevenTrigger0[];
extern const u8 Route118_EventScript_StevenTrigger1[];
extern const u8 Route118_EventScript_StevenTrigger2[];
extern const u8 Route110_EventScript_RivalTrigger1[];
extern const u8 Route110_EventScript_RivalTrigger2[];
extern const u8 Route110_EventScript_RivalTrigger3[];
extern const u8 Route119_EventScript_RivalTrigger1[];
extern const u8 Route119_EventScript_RivalTrigger2[];
extern const u8 Route121_EventScript_AquaGruntsMoveOut[];
extern const u8 MtPyre_Summit_EventScript_TeamAquaTrigger0[];
extern const u8 MtPyre_Summit_EventScript_TeamAquaTrigger1[];
extern const u8 MtPyre_Summit_EventScript_TeamAquaTrigger2[];
extern const u8 SeafloorCavern_Room9_EventScript_ArchieAwakenKyogre[];
extern const u8 VictoryRoad_1F_EventScript_WallyBattleTrigger1[];
extern const u8 VictoryRoad_1F_EventScript_WallyBattleTrigger2[];
extern const u8 GraniteCave_StevensRoom_EventScript_Steven[];
extern const u8 LilycoveCity_EventScript_WailmerTrainerGrunt[];
extern const u8 PW_EventScript_HoennSpaceStoryRun[];
extern const u8 PW_EventScript_HoennCall2[];
extern const u8 PW_EventScript_HoennCall3[];
extern const u8 PW_EventScript_HoennCall4[];
extern const u8 PW_EventScript_HoennCall5[];
extern const u8 PW_EventScript_HoennCall6[];
extern const u8 PW_EventScript_HoennCall7[];
extern const u8 PW_EventScript_HoennCall8[];
extern const u8 PW_EventScript_HoennCall9[];
extern const u8 PW_EventScript_HoennCall10[];
extern const u8 PW_EventScript_HoennCall11[];
extern const u8 PW_EventScript_HoennCall12[];
extern const u8 PW_EventScript_HoennCall13[];

// Walk-on triggers and people (by their script), with the first chapter they belong to
static const struct { const u8 *script; u8 chapter; } sHoennScripts[] =
{
    {PetalburgCity_EventScript_ShowGymToPlayer0, HOENN_NEVER},
    {PetalburgCity_EventScript_ShowGymToPlayer1, HOENN_NEVER},
    {PetalburgCity_EventScript_ShowGymToPlayer2, HOENN_NEVER},
    {PetalburgCity_EventScript_ShowGymToPlayer3, HOENN_NEVER},
    {PetalburgWoods_EventScript_DevonResearcherLeft, HOENN_WOODS},
    {PetalburgWoods_EventScript_DevonResearcherRight, HOENN_WOODS},
    {RustboroCity_EventScript_StolenGoodsTrigger0, HOENN_GOODS},
    {RustboroCity_EventScript_StolenGoodsTrigger1, HOENN_GOODS},
    {RustboroCity_EventScript_StolenGoodsTrigger2, HOENN_GOODS},
    {RustboroCity_EventScript_StolenGoodsTrigger3, HOENN_GOODS},
    {RustboroCity_EventScript_StolenGoodsTrigger4, HOENN_GOODS},
    {MeteorFalls_1F_1R_EventScript_MagmaStealsMeteoriteScene, HOENN_METEOR},
    {Route118_EventScript_StevenTrigger0, HOENN_WEATHER},
    {Route118_EventScript_StevenTrigger1, HOENN_WEATHER},
    {Route118_EventScript_StevenTrigger2, HOENN_WEATHER},
    {Route110_EventScript_RivalTrigger1, HOENN_METEOR},
    {Route110_EventScript_RivalTrigger2, HOENN_METEOR},
    {Route110_EventScript_RivalTrigger3, HOENN_METEOR},
    {Route119_EventScript_RivalTrigger1, HOENN_PYRE},
    {Route119_EventScript_RivalTrigger2, HOENN_PYRE},
    {Route121_EventScript_AquaGruntsMoveOut, HOENN_PYRE},
    {MtPyre_Summit_EventScript_TeamAquaTrigger0, HOENN_PYRE},
    {MtPyre_Summit_EventScript_TeamAquaTrigger1, HOENN_PYRE},
    {MtPyre_Summit_EventScript_TeamAquaTrigger2, HOENN_PYRE},
    {SeafloorCavern_Room9_EventScript_ArchieAwakenKyogre, HOENN_CAVERN},
    {VictoryRoad_1F_EventScript_WallyBattleTrigger1, HOENN_CHAPTERS},
    {VictoryRoad_1F_EventScript_WallyBattleTrigger2, HOENN_CHAPTERS},
    {GraniteCave_StevensRoom_EventScript_Steven, HOENN_LETTER},
    {LilycoveCity_EventScript_WailmerTrainerGrunt, HOENN_NEVER},
};

// People by their hide flag
static const struct { u16 flag; u8 chapter; } sHoennFlags[] =
{
    {FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT, HOENN_WOODS},
    {FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE, HOENN_WOODS},
    {FLAG_HIDE_SLATEPORT_CITY_TEAM_AQUA, HOENN_LETTER},
    {FLAG_HIDE_SLATEPORT_CITY_OCEANIC_MUSEUM_2F_CAPTAIN_STERN, HOENN_LETTER},
    {FLAG_HIDE_SLATEPORT_CITY_OCEANIC_MUSEUM_AQUA_GRUNTS, HOENN_LETTER},
    {FLAG_HIDE_SLATEPORT_CITY_OCEANIC_MUSEUM_FAMILIAR_AQUA_GRUNT, HOENN_LETTER},
    {FLAG_HIDE_ROUTE_110_TEAM_AQUA, HOENN_NEVER},
    {FLAG_HIDE_ROUTE_112_TEAM_MAGMA, HOENN_NEVER},
    {FLAG_HIDE_METEOR_FALLS_TEAM_AQUA, HOENN_METEOR},
    {FLAG_HIDE_METEOR_FALLS_TEAM_MAGMA, HOENN_METEOR},
    {FLAG_HIDE_MT_CHIMNEY_TEAM_AQUA, HOENN_CHIMNEY},
    {FLAG_HIDE_MT_CHIMNEY_TEAM_MAGMA, HOENN_CHIMNEY},
    {FLAG_HIDE_JAGGED_PASS_MAGMA_GUARD, HOENN_CHIMNEY},
    {FLAG_HIDE_ROUTE_119_TEAM_AQUA, HOENN_WEATHER},
    {FLAG_HIDE_WEATHER_INSTITUTE_2F_AQUA_GRUNT_M, HOENN_WEATHER},
    {FLAG_HIDE_ROUTE_120_STEVEN, HOENN_WEATHER},
    {FLAG_HIDE_ROUTE_120_KECLEON_BRIDGE, HOENN_WEATHER},
    {FLAG_HIDE_ROUTE_120_KECLEON_BRIDGE_SHADOW, HOENN_WEATHER},
    {FLAG_HIDE_FORTREE_CITY_KECLEON, HOENN_NEVER},
    {FLAG_HIDE_ROUTE_121_TEAM_AQUA_GRUNTS, HOENN_PYRE},
    {FLAG_HIDE_MT_PYRE_SUMMIT_TEAM_AQUA, HOENN_PYRE},
    {FLAG_HIDE_LILYCOVE_CITY_RIVAL, HOENN_PYRE},
    {FLAG_HIDE_LILYCOVE_CITY_AQUA_GRUNTS, HOENN_SUBMARINE},
    {FLAG_HIDE_SEAFLOOR_CAVERN_AQUA_GRUNTS, HOENN_CAVERN},
};
