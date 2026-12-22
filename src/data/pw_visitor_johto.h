// Pokémon World: Johto's story in order for a visitor (src/pw_visitor.c). The first chapter not done is the
// one being played; people and scenes of the ones after it wait.
enum
{
    JOHTO_ERRAND,       // Elm's errand to Mr. Pokémon, and the theft
    JOHTO_SPROUT,       // Silver at the top of Sprout Tower
    JOHTO_WELL,         // Kurt and the Slowpoke Well
    JOHTO_AZALEA,       // Silver in Azalea (once Bugsy is beaten)
    JOHTO_THEATER,      // Ecruteak's Dance Theater: the Rocket, and Surf
    JOHTO_TOWER,        // the Burned Tower
    JOHTO_RAGE,         // the Lake of Rage and Mahogany's hideout
    JOHTO_RADIO,        // the Radio Tower (once Pryce is beaten)
    JOHTO_LEGEND,       // the Dragon's Den's call, the Kimono Girls, Ho-Oh or Lugia
    JOHTO_CHAPTERS,
    JOHTO_NEVER = 0xFF, // not for a visitor
};

static const struct { u16 var; u16 done; } sJohtoChapters[JOHTO_CHAPTERS] =
{
    [JOHTO_ERRAND]  = {VAR_NEWBARKTOWN_LABSTATE, 5},
    [JOHTO_SPROUT]  = {VAR_SPROUT_TOWER, 1},
    [JOHTO_WELL]    = {VAR_AZALEA_TOWN_STATE, 4},
    [JOHTO_AZALEA]  = {VAR_AZALEA_TOWN_STATE, 6},
    [JOHTO_THEATER] = {VAR_ECRUTEAK_CITY_THEATER, 3},
    [JOHTO_TOWER]   = {VAR_ECRUTEAK_CITY_STATE, 4},
    [JOHTO_RAGE]    = {VAR_MAHOGANY_TOWN_STATE, 14},
    [JOHTO_RADIO]   = {VAR_GOLDENROD_CITY_STATE, 11},
    [JOHTO_LEGEND]  = {VAR_ECRUTEAK_CITY_THEATER, 8},
};

extern const u8 VioletCity_Hns_EventScript_ElmCall_Trigger[];
extern const u8 SproutTower_3F_Hns_EventScript_TriggerSceneLeft[];
extern const u8 SproutTower_3F_Hns_EventScript_TriggerSceneRight[];
extern const u8 OlivineCity_Hns_EventScript_SilverTrigger[];
extern const u8 EcruteakCity_Theater_Hns_EventScript_RocketEventTrigger[];
extern const u8 BurnedTower_1F_Hns_EventScript_MeetEusine[];
extern const u8 CianwoodCity_Hns_EventScript_SuicuneTrigger[];
extern const u8 Route42_Hns_EventScript_Suicune_Trigger[];
extern const u8 BlackthornCity_Hns_EventScript_Call[];
extern const u8 MahoganyTown_EventScript_MerchantTrigger_Hns[];
extern const u8 NewBarkTown_Lab_Hns_EventScript_TriggerStartLab[];
extern const u8 NewBarkTown_Lab_Hns_EventScript_TriggerStartLabLeft[];
extern const u8 NewBarkTown_Lab_Hns_EventScript_TriggerStartLabRight[];
extern const u8 AzaleaTown_Hns_EventScript_Rocket2[];
extern const u8 EcruteakCity_Hns_EventScript_SageGym[];
extern const u8 MahoganyTown_EventScript_Fisher_Hns[];
extern const u8 Route32_Hns_EventScript_BaldingManTriggerLeft[];
extern const u8 Route32_Hns_EventScript_BaldingManTriggerMid[];
extern const u8 Route32_Hns_EventScript_BaldingManTriggerRight[];
extern const u8 MrPokemonHouse_EventScript_GiveEgg_Hns[];
extern const u8 NewBarkTown_Lab_Hns_EventScript_PoliceEpisode[];
extern const u8 PW_EventScript_JohtoVisitorSetup[];
extern const u8 Mahoganytown_Hns_EventScript_RocketTrigger[];
extern const u8 PW_EventScript_JohtoCall2[];
extern const u8 PW_EventScript_JohtoCall3[];
extern const u8 PW_EventScript_JohtoCall4[];
extern const u8 PW_EventScript_JohtoCall5[];
extern const u8 PW_EventScript_JohtoCall6[];
extern const u8 PW_EventScript_JohtoCall7[];
extern const u8 PW_EventScript_JohtoCall8[];

// Walk-on triggers and on-frame scenes, and people (by their script), with the first chapter they belong to
static const struct { const u8 *script; u8 chapter; } sJohtoScripts[] =
{
    {VioletCity_Hns_EventScript_ElmCall_Trigger, JOHTO_SPROUT},
    {SproutTower_3F_Hns_EventScript_TriggerSceneLeft, JOHTO_SPROUT},
    {SproutTower_3F_Hns_EventScript_TriggerSceneRight, JOHTO_SPROUT},
    {OlivineCity_Hns_EventScript_SilverTrigger, JOHTO_WELL},
    {EcruteakCity_Theater_Hns_EventScript_RocketEventTrigger, JOHTO_THEATER},
    {BurnedTower_1F_Hns_EventScript_MeetEusine, JOHTO_TOWER},
    {CianwoodCity_Hns_EventScript_SuicuneTrigger, JOHTO_RAGE},
    {Route42_Hns_EventScript_Suicune_Trigger, JOHTO_RAGE},
    {BlackthornCity_Hns_EventScript_Call, JOHTO_LEGEND},
    {MahoganyTown_EventScript_MerchantTrigger_Hns, JOHTO_NEVER},
    {NewBarkTown_Lab_Hns_EventScript_TriggerStartLab, JOHTO_NEVER},
    {NewBarkTown_Lab_Hns_EventScript_TriggerStartLabLeft, JOHTO_NEVER},
    {NewBarkTown_Lab_Hns_EventScript_TriggerStartLabRight, JOHTO_NEVER},
    {AzaleaTown_Hns_EventScript_Rocket2, JOHTO_NEVER},
    {EcruteakCity_Hns_EventScript_SageGym, JOHTO_NEVER},
    {MahoganyTown_EventScript_Fisher_Hns, JOHTO_NEVER},
};

// People by their hide flag
static const struct { u16 flag; u8 chapter; } sJohtoFlags[] =
{
    {FLAG_HIDE_SPROUT_TOWER_SILVER, JOHTO_SPROUT},
    {FLAG_HIDE_ECRUTEAK_ROCKET,     JOHTO_THEATER},
    {FLAG_HIDE_BURNED_TOWER_NPCS,   JOHTO_TOWER},
    {FLAG_HIDE_CIANWOOD_SUICUNE,    JOHTO_RAGE},
    {FLAG_HIDE_ROUTE42_SUICUNE,     JOHTO_RAGE},
    {FLAG_HIDE_LAKE_OF_RAGE_GYARADOS, JOHTO_RAGE},
    {FLAG_HIDE_MAHOGANY_ROCKETS,    JOHTO_RAGE},
};
