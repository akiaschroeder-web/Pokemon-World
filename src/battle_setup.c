#include "global.h"
#include "pw_frontier.h"
#include "pw_story.h"
#include "regions.h"
#include "sinnoh_radar.h"
#include "data.h"
#include "main.h"
#include "battle.h"
#include "battle_frontier.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "battle_setup.h"
#include "shadow_pokemon.h"
#include "pw_miror_b.h"
#include "pw_worlds.h"
#include "battle_special.h"
#include "battle_partner.h"
#include "pokemon_world.h"
#include "battle_tower.h"
#include "battle_transition.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "fieldmap.h"
#include "field_name_box.h"
#include "field_control_avatar.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "fishing.h"
#include "fldeff.h"
#include "fldeff_misc.h"
#include "follower_npc.h"
#include "gym_leader_rematch.h"
#include "item.h"
#include "load_save.h"
#include "malloc.h"
#include "metatile_behavior.h"
#include "mirage_tower.h"
#include "palette.h"
#include "random.h"
#include "safari_zone.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "secret_base.h"
#include "sound.h"
#include "starter_choose.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "trainer_hill.h"
#include "trainer_pools.h"
#include "trainer_see.h"
#include "trainer_util.h"
#include "tv.h"
#include "overworld.h"
#include "vs_seeker.h"
#include "wild_encounter_ow.h"
#include "window.h"
#include "bug_contest_hns.h" // Pokémon World: Bug-Catching Contest (Heart & Soul)
#include "constants/battle_frontier.h"
#include "constants/battle_special.h"
#include "constants/event_objects.h"
#include "constants/game_stat.h"
#include "constants/items.h"
#include "constants/songs.h"
#include "ribbons_unova.h"
#include "constants/trainers.h"
#include "constants/trainer_hill.h"
#include "constants/weather.h"

enum TransitionType
{
    TRANSITION_TYPE_NORMAL,
    TRANSITION_TYPE_CAVE,
    TRANSITION_TYPE_FLASH,
    TRANSITION_TYPE_WATER,
};

// this file's functions
static void DoBattlePikeWildBattle(void);
static void DoSafariBattle(void);
static void DoGhostBattle(void);
static void DoStandardWildBattle(bool32 isDouble);
static void CB2_EndWildBattle(void);
static void CB2_EndScriptedWildBattle(void);
static void CB2_EndMarowakBattle(void);
static void TryUpdateGymLeaderRematchFromWild(void);
static void TryUpdateGymLeaderRematchFromTrainer(void);
static void CB2_GiveStarter(void);
static void CB2_StartFirstBattle(void);
static void CB2_EndFirstBattle(void);
static void SaveChangesToPlayerParty(void);
static void HandleBattleVariantEndParty(void);
static void CB2_EndTrainerBattle(void);
static bool32 IsPlayerDefeated(u32 battleOutcome);
#if FREE_MATCH_CALL == FALSE
static u16 GetRematchTrainerId(u16 trainerId);
#endif //FREE_MATCH_CALL
static void RegisterTrainerInMatchCall(void);
static void HandleRematchVarsOnBattleEnd(void);
static const u8 *GetIntroSpeechOfApproachingTrainer(void);
static const u8 *GetTrainerCantBattleSpeech(void);
static void CreateNPCTrainerParty(struct Pokemon *party, u16 trainerNum);
static void DoTrainerBattle(void);

EWRAM_DATA TrainerBattleParameter gTrainerBattleParameter = {0};
EWRAM_DATA u16 gPartnerTrainerId = 0;
EWRAM_DATA static u8 *sTrainerBattleEndScript = NULL;
EWRAM_DATA static bool8 sShouldCheckTrainerBScript = FALSE;
EWRAM_DATA static u8 sNoOfPossibleTrainerRetScripts = 0;

// The first transition is used if the enemy Pokémon are lower level than our Pokémon.
// Otherwise, the second transition is used.
static const u8 sBattleTransitionTable_Wild[][2] =
{
    [TRANSITION_TYPE_NORMAL] = {B_TRANSITION_SLICE,          B_TRANSITION_WHITE_BARS_FADE},
    [TRANSITION_TYPE_CAVE]   = {B_TRANSITION_CLOCKWISE_WIPE, B_TRANSITION_GRID_SQUARES},
    [TRANSITION_TYPE_FLASH]  = {B_TRANSITION_BLUR,           B_TRANSITION_GRID_SQUARES},
    [TRANSITION_TYPE_WATER]  = {B_TRANSITION_WAVE,           B_TRANSITION_RIPPLE},
};

static const u8 sBattleTransitionTable_Trainer[][2] =
{
    [TRANSITION_TYPE_NORMAL] = {B_TRANSITION_POKEBALLS_TRAIL, B_TRANSITION_ANGLED_WIPES},
    [TRANSITION_TYPE_CAVE]   = {B_TRANSITION_SHUFFLE,         B_TRANSITION_BIG_POKEBALL},
    [TRANSITION_TYPE_FLASH]  = {B_TRANSITION_BLUR,            B_TRANSITION_GRID_SQUARES},
    [TRANSITION_TYPE_WATER]  = {B_TRANSITION_SWIRL,           B_TRANSITION_RIPPLE},
};

// Battle Frontier (excluding Pyramid and Dome, which have their own tables below)
static const u8 sBattleTransitionTable_BattleFrontier[] =
{
    B_TRANSITION_FRONTIER_LOGO_WIGGLE,
    B_TRANSITION_FRONTIER_LOGO_WAVE,
    B_TRANSITION_FRONTIER_SQUARES,
    B_TRANSITION_FRONTIER_SQUARES_SCROLL,
    B_TRANSITION_FRONTIER_CIRCLES_MEET,
    B_TRANSITION_FRONTIER_CIRCLES_CROSS,
    B_TRANSITION_FRONTIER_CIRCLES_ASYMMETRIC_SPIRAL,
    B_TRANSITION_FRONTIER_CIRCLES_SYMMETRIC_SPIRAL,
    B_TRANSITION_FRONTIER_CIRCLES_MEET_IN_SEQ,
    B_TRANSITION_FRONTIER_CIRCLES_CROSS_IN_SEQ,
    B_TRANSITION_FRONTIER_CIRCLES_ASYMMETRIC_SPIRAL_IN_SEQ,
    B_TRANSITION_FRONTIER_CIRCLES_SYMMETRIC_SPIRAL_IN_SEQ
};

static const u8 sBattleTransitionTable_BattlePyramid[] =
{
    B_TRANSITION_FRONTIER_SQUARES,
    B_TRANSITION_FRONTIER_SQUARES_SCROLL,
    B_TRANSITION_FRONTIER_SQUARES_SPIRAL
};

static const u8 sBattleTransitionTable_BattleDome[] =
{
    B_TRANSITION_FRONTIER_LOGO_WIGGLE,
    B_TRANSITION_FRONTIER_SQUARES,
    B_TRANSITION_FRONTIER_SQUARES_SCROLL,
    B_TRANSITION_FRONTIER_SQUARES_SPIRAL
};

#define REMATCH(trainer1, trainer2, trainer3, trainer4, trainer5, map)  \
{                                                                       \
    .trainerIds = {trainer1, trainer2, trainer3, trainer4, trainer5},   \
    .mapGroup = MAP_GROUP(map),                                         \
    .mapNum = MAP_NUM(map),                                             \
}

const struct RematchTrainer gRematchTable[REMATCH_TABLE_ENTRIES] =
{
    // Proyecto Sinnoh: revanchas del Buscapelea (equipos de revancha de Platino)
    [REMATCH_ROSE] = REMATCH(TRAINER_SN_DALTON_2, TRAINER_SN_DALTON_1, TRAINER_SN_DALTON_1, TRAINER_SN_DALTON_1, TRAINER_SN_DALTON_1, MAP_ROUTE217),
    [REMATCH_ANDRES] = REMATCH(TRAINER_SN_DEANNA_2, TRAINER_SN_DEANNA_1, TRAINER_SN_DEANNA_1, TRAINER_SN_DEANNA_1, TRAINER_SN_DEANNA_1, MAP_ROUTE225),
    [REMATCH_DUSTY] = REMATCH(TRAINER_SN_DENNIS_1, TRAINER_SN_DENNIS_2, TRAINER_SN_DENNIS_3, TRAINER_SN_DENNIS_3, TRAINER_SN_DENNIS_3, MAP_ROUTE215),
    [REMATCH_LOLA] = REMATCH(TRAINER_SN_JAKE_2, TRAINER_SN_JAKE_1, TRAINER_SN_JAKE_1, TRAINER_SN_JAKE_1, TRAINER_SN_JAKE_1, MAP_ROUTE221),
    [REMATCH_RICKY] = REMATCH(TRAINER_SN_MAYA_1, TRAINER_SN_MAYA_2, TRAINER_SN_MAYA_3, TRAINER_SN_MAYA_3, TRAINER_SN_MAYA_3, MAP_ROUTE215),
    [REMATCH_LILA_AND_ROY] = REMATCH(TRAINER_SN_MOIRA_2, TRAINER_SN_MOIRA_1, TRAINER_SN_MOIRA_1, TRAINER_SN_MOIRA_1, TRAINER_SN_MOIRA_1, MAP_ROUTE228),
    [REMATCH_CRISTIN] = REMATCH(TRAINER_SN_OLIVIA_1, TRAINER_SN_OLIVIA_2, TRAINER_SN_OLIVIA_2, TRAINER_SN_OLIVIA_2, TRAINER_SN_OLIVIA_2, MAP_ROUTE217),
    [REMATCH_BROOKE] = REMATCH(TRAINER_SN_RODOLFO_2, TRAINER_SN_RODOLFO_1, TRAINER_SN_RODOLFO_1, TRAINER_SN_RODOLFO_1, TRAINER_SN_RODOLFO_1, MAP_ROUTE225),
    [REMATCH_WILTON] = REMATCH(TRAINER_SN_SAUL_2, TRAINER_SN_SAUL_1, TRAINER_SN_SAUL_1, TRAINER_SN_SAUL_1, TRAINER_SN_SAUL_1, MAP_ROUTE227),
    [REMATCH_VALERIE] = REMATCH(TRAINER_SN_SHANNON_2, TRAINER_SN_SHANNON_1, TRAINER_SN_SHANNON_1, TRAINER_SN_SHANNON_1, TRAINER_SN_SHANNON_1, MAP_ROUTE221),
    [REMATCH_CINDY] = REMATCH(TRAINER_SN_ELIZABETH_1, TRAINER_SN_ELIZABETH_2, TRAINER_SN_ELIZABETH_3, TRAINER_SN_ELIZABETH_4, TRAINER_SN_ELIZABETH_4, MAP_ROUTE205_SOUTH),
    [REMATCH_THALIA] = REMATCH(TRAINER_SN_WILLIAM_1, TRAINER_SN_WILLIAM_2, TRAINER_SN_WILLIAM_3, TRAINER_SN_WILLIAM_4, TRAINER_SN_WILLIAM_4, MAP_ROUTE208),
    [REMATCH_JESSICA] = REMATCH(TRAINER_SN_HELEN_1, TRAINER_SN_HELEN_2, TRAINER_SN_HELEN_3, TRAINER_SN_HELEN_4, TRAINER_SN_HELEN_4, MAP_ROUTE207),
    [REMATCH_WINSTON] = REMATCH(TRAINER_SN_CYNDY_1, TRAINER_SN_CYNDY_2, TRAINER_SN_CYNDY_3, TRAINER_SN_CYNDY_3, TRAINER_SN_CYNDY_3, MAP_ROUTE213),
    [REMATCH_STEVE] = REMATCH(TRAINER_SN_AUDREY_2, TRAINER_SN_AUDREY_1, TRAINER_SN_AUDREY_1, TRAINER_SN_AUDREY_1, TRAINER_SN_AUDREY_1, MAP_ROUTE225),
    [REMATCH_TONY] = REMATCH(TRAINER_SN_BRIANNA_1, TRAINER_SN_BRIANNA_2, TRAINER_SN_BRIANNA_3, TRAINER_SN_BRIANNA_3, TRAINER_SN_BRIANNA_3, MAP_ROUTE210_NORTH),
    [REMATCH_NOB] = REMATCH(TRAINER_SN_DAVON_2, TRAINER_SN_DAVON_1, TRAINER_SN_DAVON_1, TRAINER_SN_DAVON_1, TRAINER_SN_DAVON_1, MAP_ROUTE228),
    [REMATCH_KOJI] = REMATCH(TRAINER_SN_PHILIP_1, TRAINER_SN_PHILIP_2, TRAINER_SN_PHILIP_2, TRAINER_SN_PHILIP_2, TRAINER_SN_PHILIP_2, MAP_ROUTE216),
    [REMATCH_FERNANDO] = REMATCH(TRAINER_SN_ALBERT_1, TRAINER_SN_ALBERT_2, TRAINER_SN_ALBERT_3, TRAINER_SN_ALBERT_4, TRAINER_SN_ALBERT_4, MAP_ROUTE209),
    [REMATCH_DALTON] = REMATCH(TRAINER_SN_JENNIFER_1, TRAINER_SN_JENNIFER_2, TRAINER_SN_JENNIFER_3, TRAINER_SN_JENNIFER_4, TRAINER_SN_JENNIFER_4, MAP_ROUTE209),
    [REMATCH_BERNIE] = REMATCH(TRAINER_SN_BRANDON_1, TRAINER_SN_BRANDON_2, TRAINER_SN_BRANDON_3, TRAINER_SN_BRANDON_4, TRAINER_SN_BRANDON_4, MAP_ROUTE204),
    [REMATCH_ETHAN] = REMATCH(TRAINER_SN_ZACKARY_1, TRAINER_SN_ZACKARY_2, TRAINER_SN_ZACKARY_3, TRAINER_SN_ZACKARY_4, TRAINER_SN_ZACKARY_4, MAP_ROUTE205_SOUTH),
    [REMATCH_JOHN_AND_JAY] = REMATCH(TRAINER_SN_IVAN_1, TRAINER_SN_IVAN_2, TRAINER_SN_IVAN_2, TRAINER_SN_IVAN_2, TRAINER_SN_IVAN_2, MAP_ROUTE221),
    [REMATCH_JEFFREY] = REMATCH(TRAINER_SN_JOHN_1, TRAINER_SN_JOHN_2, TRAINER_SN_JOHN_3, TRAINER_SN_JOHN_4, TRAINER_SN_JOHN_4, MAP_ROUTE206),
    [REMATCH_CAMERON] = REMATCH(TRAINER_SN_KAYLA_1, TRAINER_SN_KAYLA_2, TRAINER_SN_KAYLA_3, TRAINER_SN_KAYLA_4, TRAINER_SN_KAYLA_4, MAP_ROUTE206),
    [REMATCH_JACKI] = REMATCH(TRAINER_SN_GEOFFREY_2, TRAINER_SN_GEOFFREY_1, TRAINER_SN_GEOFFREY_1, TRAINER_SN_GEOFFREY_1, TRAINER_SN_GEOFFREY_1, MAP_ROUTE225),
    [REMATCH_WALTER] = REMATCH(TRAINER_SN_HAYDEN_1, TRAINER_SN_HAYDEN_2, TRAINER_SN_HAYDEN_2, TRAINER_SN_HAYDEN_2, TRAINER_SN_HAYDEN_2, MAP_ROUTE224),
    [REMATCH_KAREN] = REMATCH(TRAINER_SN_PATRICK_1, TRAINER_SN_PATRICK_2, TRAINER_SN_PATRICK_3, TRAINER_SN_PATRICK_3, TRAINER_SN_PATRICK_3, MAP_ROUTE210_NORTH),
    [REMATCH_JERRY] = REMATCH(TRAINER_SN_ALEC_1, TRAINER_SN_ALEC_2, TRAINER_SN_ALEC_2, TRAINER_SN_ALEC_2, TRAINER_SN_ALEC_2, MAP_ROUTE222),
    [REMATCH_ANNA_AND_MEG] = REMATCH(TRAINER_SN_JOSEPH_1, TRAINER_SN_JOSEPH_2, TRAINER_SN_JOSEPH_3, TRAINER_SN_JOSEPH_3, TRAINER_SN_JOSEPH_3, MAP_ROUTE205_NORTH),
    [REMATCH_ISABEL] = REMATCH(TRAINER_SN_MIGUEL_1, TRAINER_SN_MIGUEL_2, TRAINER_SN_MIGUEL_2, TRAINER_SN_MIGUEL_2, TRAINER_SN_MIGUEL_2, MAP_ROUTE218),
    [REMATCH_MIGUEL] = REMATCH(TRAINER_SN_JEREMY_1, TRAINER_SN_JEREMY_2, TRAINER_SN_JEREMY_3, TRAINER_SN_JEREMY_4, TRAINER_SN_JEREMY_4, MAP_ROUTE212_NORTH),
    [REMATCH_TIMOTHY] = REMATCH(TRAINER_SN_TONY_1, TRAINER_SN_TONY_2, TRAINER_SN_TONY_2, TRAINER_SN_TONY_2, TRAINER_SN_TONY_2, MAP_ROUTE218),
    [REMATCH_SHELBY] = REMATCH(TRAINER_SN_THEODORE_1, TRAINER_SN_THEODORE_2, TRAINER_SN_THEODORE_3, TRAINER_SN_THEODORE_4, TRAINER_SN_THEODORE_4, MAP_ROUTE206),
    [REMATCH_CALVIN] = REMATCH(TRAINER_SN_CRAIG_1, TRAINER_SN_CRAIG_2, TRAINER_SN_CRAIG_3, TRAINER_SN_CRAIG_3, TRAINER_SN_CRAIG_3, MAP_ROUTE215),
    [REMATCH_ELLIOT] = REMATCH(TRAINER_SN_MELISSA_1, TRAINER_SN_MELISSA_2, TRAINER_SN_MELISSA_3, TRAINER_SN_MELISSA_4, TRAINER_SN_MELISSA_4, MAP_ROUTE212_NORTH),
    [REMATCH_ISAIAH] = REMATCH(TRAINER_SN_MADELINE_1, TRAINER_SN_MADELINE_2, TRAINER_SN_MADELINE_3, TRAINER_SN_MADELINE_4, TRAINER_SN_MADELINE_4, MAP_ROUTE203),
    [REMATCH_MARIA] = REMATCH(TRAINER_SN_SAMANTHA_1, TRAINER_SN_SAMANTHA_2, TRAINER_SN_SAMANTHA_3, TRAINER_SN_SAMANTHA_4, TRAINER_SN_SAMANTHA_4, MAP_ROUTE204),
    [REMATCH_ABIGAIL] = REMATCH(TRAINER_SN_ZACH_1, TRAINER_SN_ZACH_2, TRAINER_SN_ZACH_3, TRAINER_SN_ZACH_4, TRAINER_SN_ZACH_4, MAP_ROUTE211_WEST),
    [REMATCH_DYLAN] = REMATCH(TRAINER_SN_ALEXA_1, TRAINER_SN_ALEXA_2, TRAINER_SN_ALEXA_3, TRAINER_SN_ALEXA_4, TRAINER_SN_ALEXA_4, MAP_ROUTE212_SOUTH),
    [REMATCH_KATELYN] = REMATCH(TRAINER_SN_CARLOS_1, TRAINER_SN_CARLOS_2, TRAINER_SN_CARLOS_3, TRAINER_SN_CARLOS_3, TRAINER_SN_CARLOS_3, MAP_ROUTE214),
    [REMATCH_BENJAMIN] = REMATCH(TRAINER_SN_KARINA_1, TRAINER_SN_KARINA_2, TRAINER_SN_KARINA_3, TRAINER_SN_KARINA_4, TRAINER_SN_KARINA_4, MAP_ROUTE205_SOUTH),
    [REMATCH_PABLO] = REMATCH(TRAINER_SN_DANIELLE_1, TRAINER_SN_DANIELLE_2, TRAINER_SN_DANIELLE_3, TRAINER_SN_DANIELLE_4, TRAINER_SN_DANIELLE_4, MAP_ROUTE209),
    [REMATCH_NICOLAS] = REMATCH(TRAINER_SN_DANNY_1, TRAINER_SN_DANNY_2, TRAINER_SN_DANNY_3, TRAINER_SN_DANNY_4, TRAINER_SN_DANNY_4, MAP_ROUTE212_SOUTH),
    [REMATCH_ROBERT] = REMATCH(TRAINER_SN_ABIGAIL_1, TRAINER_SN_ABIGAIL_2, TRAINER_SN_ABIGAIL_3, TRAINER_SN_ABIGAIL_3, TRAINER_SN_ABIGAIL_3, MAP_ROUTE214),
    [REMATCH_LAO] = REMATCH(TRAINER_SN_BRITTNEY_1, TRAINER_SN_BRITTNEY_2, TRAINER_SN_BRITTNEY_2, TRAINER_SN_BRITTNEY_2, TRAINER_SN_BRITTNEY_2, MAP_ROUTE224),
    [REMATCH_CYNDY] = REMATCH(TRAINER_SN_CORBIN_1, TRAINER_SN_CORBIN_2, TRAINER_SN_CORBIN_2, TRAINER_SN_CORBIN_2, TRAINER_SN_CORBIN_2, MAP_ROUTE228),
    [REMATCH_MADELINE] = REMATCH(TRAINER_SN_DAISY_1, TRAINER_SN_DAISY_2, TRAINER_SN_DAISY_2, TRAINER_SN_DAISY_2, TRAINER_SN_DAISY_2, MAP_ROUTE225),
    [REMATCH_JENNY] = REMATCH(TRAINER_SN_MAXWELL_1, TRAINER_SN_MAXWELL_2, TRAINER_SN_MAXWELL_2, TRAINER_SN_MAXWELL_2, TRAINER_SN_MAXWELL_2, MAP_ROUTE224),
    [REMATCH_DIANA] = REMATCH(TRAINER_SN_MITCHELL_1, TRAINER_SN_MITCHELL_2, TRAINER_SN_MITCHELL_3, TRAINER_SN_MITCHELL_3, TRAINER_SN_MITCHELL_3, MAP_ROUTE214),
    [REMATCH_AMY_AND_LIV] = REMATCH(TRAINER_SN_MARCO_1, TRAINER_SN_MARCO_2, TRAINER_SN_MARCO_3, TRAINER_SN_MARCO_3, TRAINER_SN_MARCO_3, MAP_ROUTE210_SOUTH),
    [REMATCH_ERNEST] = REMATCH(TRAINER_SN_ALLISON_1, TRAINER_SN_ALLISON_2, TRAINER_SN_ALLISON_3, TRAINER_SN_ALLISON_4, TRAINER_SN_ALLISON_4, MAP_ROUTE212_SOUTH),
    [REMATCH_CORY] = REMATCH(TRAINER_SN_ASHLEE_1, TRAINER_SN_ASHLEE_2, TRAINER_SN_ASHLEE_2, TRAINER_SN_ASHLEE_2, TRAINER_SN_ASHLEE_2, MAP_ROUTE225),
    [REMATCH_EDWIN] = REMATCH(TRAINER_SN_KYLER_1, TRAINER_SN_KYLER_2, TRAINER_SN_KYLER_2, TRAINER_SN_KYLER_2, TRAINER_SN_KYLER_2, MAP_ROUTE228),
    [REMATCH_LYDIA] = REMATCH(TRAINER_SN_TAYLOR_2, TRAINER_SN_TAYLOR_3, TRAINER_SN_TAYLOR_4, TRAINER_SN_TAYLOR_5, TRAINER_SN_TAYLOR_5, MAP_ROUTE212_SOUTH),
    [REMATCH_ISAAC] = REMATCH(TRAINER_SN_TREY_1, TRAINER_SN_TREY_2, TRAINER_SN_TREY_3, TRAINER_SN_TREY_3, TRAINER_SN_TREY_3, MAP_ROUTE222),
    [REMATCH_GABRIELLE] = REMATCH(TRAINER_SN_HARRY_1, TRAINER_SN_HARRY_2, TRAINER_SN_HARRY_3, TRAINER_SN_HARRY_3, TRAINER_SN_HARRY_3, MAP_ROUTE211_EAST),
    [REMATCH_CATHERINE] = REMATCH(TRAINER_SN_MARC_1, TRAINER_SN_MARC_2, TRAINER_SN_MARC_3, TRAINER_SN_MARC_3, TRAINER_SN_MARC_3, MAP_ROUTE222),
    [REMATCH_JACKSON] = REMATCH(TRAINER_SN_ZACHARIAH_1, TRAINER_SN_ZACHARIAH_2, TRAINER_SN_ZACHARIAH_2, TRAINER_SN_ZACHARIAH_2, TRAINER_SN_ZACHARIAH_2, MAP_ROUTE223),
    [REMATCH_HALEY] = REMATCH(TRAINER_SN_SHAUN_1, TRAINER_SN_SHAUN_2, TRAINER_SN_SHAUN_3, TRAINER_SN_SHAUN_4, TRAINER_SN_SHAUN_4, MAP_ROUTE212_SOUTH),
    [REMATCH_JAMES] = REMATCH(TRAINER_SN_ANDREA_1, TRAINER_SN_ANDREA_2, TRAINER_SN_ANDREA_3, TRAINER_SN_ANDREA_3, TRAINER_SN_ANDREA_3, MAP_ROUTE216),
    [REMATCH_TRENT] = REMATCH(TRAINER_SN_BJORN_1, TRAINER_SN_BJORN_2, TRAINER_SN_BJORN_3, TRAINER_SN_BJORN_3, TRAINER_SN_BJORN_3, MAP_ROUTE217),
    [REMATCH_SAWYER] = REMATCH(TRAINER_SN_EDWARD_1, TRAINER_SN_EDWARD_2, TRAINER_SN_EDWARD_3, TRAINER_SN_EDWARD_3, TRAINER_SN_EDWARD_3, MAP_ROUTE216),
    [REMATCH_KIRA_AND_DAN] = REMATCH(TRAINER_SN_MADISON_1, TRAINER_SN_MADISON_2, TRAINER_SN_MADISON_3, TRAINER_SN_MADISON_3, TRAINER_SN_MADISON_3, MAP_ROUTE217),
    [REMATCH_SN_00] = REMATCH(TRAINER_SN_REINA_1, TRAINER_SN_REINA_2, TRAINER_SN_REINA_3, TRAINER_SN_REINA_3, TRAINER_SN_REINA_3, MAP_ROUTE212_NORTH),
    [REMATCH_SN_01] = REMATCH(TRAINER_SN_CRYSTAL_1, TRAINER_SN_CRYSTAL_2, TRAINER_SN_CRYSTAL_2, TRAINER_SN_CRYSTAL_2, TRAINER_SN_CRYSTAL_2, MAP_ROUTE223),
    [REMATCH_SN_02] = REMATCH(TRAINER_SN_FRANCISCO_1, TRAINER_SN_FRANCISCO_2, TRAINER_SN_FRANCISCO_2, TRAINER_SN_FRANCISCO_2, TRAINER_SN_FRANCISCO_2, MAP_ROUTE223),
    [REMATCH_SN_03] = REMATCH(TRAINER_SN_GLENN_1, TRAINER_SN_GLENN_2, TRAINER_SN_GLENN_2, TRAINER_SN_GLENN_2, TRAINER_SN_GLENN_2, MAP_ROUTE230),
    [REMATCH_SN_04] = REMATCH(TRAINER_SN_JOANNA_1, TRAINER_SN_JOANNA_2, TRAINER_SN_JOANNA_2, TRAINER_SN_JOANNA_2, TRAINER_SN_JOANNA_2, MAP_ROUTE230),
    [REMATCH_SN_05] = REMATCH(TRAINER_SN_MIRANDA_1, TRAINER_SN_MIRANDA_2, TRAINER_SN_MIRANDA_2, TRAINER_SN_MIRANDA_2, TRAINER_SN_MIRANDA_2, MAP_ROUTE223),
    [REMATCH_SN_06] = REMATCH(TRAINER_SN_WESLEY_1, TRAINER_SN_WESLEY_2, TRAINER_SN_WESLEY_2, TRAINER_SN_WESLEY_2, TRAINER_SN_WESLEY_2, MAP_ROUTE223),
    [REMATCH_SN_07] = REMATCH(TRAINER_SN_CHELSEA_1, TRAINER_SN_CHELSEA_2, TRAINER_SN_CHELSEA_3, TRAINER_SN_CHELSEA_3, TRAINER_SN_CHELSEA_3, MAP_ROUTE213),
    [REMATCH_SN_08] = REMATCH(TRAINER_SN_JARED_1, TRAINER_SN_JARED_2, TRAINER_SN_JARED_3, TRAINER_SN_JARED_3, TRAINER_SN_JARED_3, MAP_ROUTE213),
    [REMATCH_SN_09] = REMATCH(TRAINER_SN_TERI_TIA_1, TRAINER_SN_TERI_AND_T_2, TRAINER_SN_TERI_AND_T_3, TRAINER_SN_TERI_AND_T_3, TRAINER_SN_TERI_AND_T_3, MAP_ROUTE210_SOUTH),
    [REMATCH_SN_10] = REMATCH(TRAINER_SN_ARMANDO_1, TRAINER_SN_ARMANDO_2, TRAINER_SN_ARMANDO_2, TRAINER_SN_ARMANDO_2, TRAINER_SN_ARMANDO_2, MAP_ROUTE224),
    [REMATCH_SN_11] = REMATCH(TRAINER_SN_BRIAN_1, TRAINER_SN_BRIAN_2, TRAINER_SN_BRIAN_3, TRAINER_SN_BRIAN_3, TRAINER_SN_BRIAN_3, MAP_ROUTE210_NORTH),
    [REMATCH_SN_12] = REMATCH(TRAINER_SN_DALLAS_1, TRAINER_SN_DALLAS_2, TRAINER_SN_DALLAS_3, TRAINER_SN_DALLAS_4, TRAINER_SN_DALLAS_4, MAP_ROUTE203),
    [REMATCH_SN_13] = REMATCH(TRAINER_SN_TRISTAN_1, TRAINER_SN_TRISTAN_2, TRAINER_SN_TRISTAN_3, TRAINER_SN_TRISTAN_4, TRAINER_SN_TRISTAN_4, MAP_ROUTE202),
    [REMATCH_WALLY_VR] = REMATCH(TRAINER_WALLY_VR_2, TRAINER_WALLY_VR_3, TRAINER_WALLY_VR_4, TRAINER_WALLY_VR_5, TRAINER_WALLY_VR_5, MAP_VICTORY_ROAD_1F),
    [REMATCH_ROXANNE] = REMATCH(TRAINER_ROXANNE_1, TRAINER_ROXANNE_2, TRAINER_ROXANNE_3, TRAINER_ROXANNE_4, TRAINER_ROXANNE_5, MAP_RUSTBORO_CITY),
    [REMATCH_BRAWLY] = REMATCH(TRAINER_BRAWLY_1, TRAINER_BRAWLY_2, TRAINER_BRAWLY_3, TRAINER_BRAWLY_4, TRAINER_BRAWLY_5, MAP_DEWFORD_TOWN),
    [REMATCH_WATTSON] = REMATCH(TRAINER_WATTSON_1, TRAINER_WATTSON_2, TRAINER_WATTSON_3, TRAINER_WATTSON_4, TRAINER_WATTSON_5, MAP_MAUVILLE_CITY),
    [REMATCH_FLANNERY] = REMATCH(TRAINER_FLANNERY_1, TRAINER_FLANNERY_2, TRAINER_FLANNERY_3, TRAINER_FLANNERY_4, TRAINER_FLANNERY_5, MAP_LAVARIDGE_TOWN),
    [REMATCH_NORMAN] = REMATCH(TRAINER_NORMAN_1, TRAINER_NORMAN_2, TRAINER_NORMAN_3, TRAINER_NORMAN_4, TRAINER_NORMAN_5, MAP_PETALBURG_CITY),
    [REMATCH_WINONA] = REMATCH(TRAINER_WINONA_1, TRAINER_WINONA_2, TRAINER_WINONA_3, TRAINER_WINONA_4, TRAINER_WINONA_5, MAP_FORTREE_CITY),
    [REMATCH_TATE_AND_LIZA] = REMATCH(TRAINER_TATE_AND_LIZA_1, TRAINER_TATE_AND_LIZA_2, TRAINER_TATE_AND_LIZA_3, TRAINER_TATE_AND_LIZA_4, TRAINER_TATE_AND_LIZA_5, MAP_MOSSDEEP_CITY),
    [REMATCH_JUAN] = REMATCH(TRAINER_JUAN_1, TRAINER_JUAN_2, TRAINER_JUAN_3, TRAINER_JUAN_4, TRAINER_JUAN_5, MAP_SOOTOPOLIS_CITY),
    [REMATCH_SIDNEY] = REMATCH(TRAINER_SIDNEY, TRAINER_SIDNEY, TRAINER_SIDNEY, TRAINER_SIDNEY, TRAINER_SIDNEY, MAP_EVER_GRANDE_CITY),
    [REMATCH_PHOEBE] = REMATCH(TRAINER_PHOEBE, TRAINER_PHOEBE, TRAINER_PHOEBE, TRAINER_PHOEBE, TRAINER_PHOEBE, MAP_EVER_GRANDE_CITY),
    [REMATCH_GLACIA] = REMATCH(TRAINER_GLACIA, TRAINER_GLACIA, TRAINER_GLACIA, TRAINER_GLACIA, TRAINER_GLACIA, MAP_EVER_GRANDE_CITY),
    [REMATCH_DRAKE] = REMATCH(TRAINER_DRAKE, TRAINER_DRAKE, TRAINER_DRAKE, TRAINER_DRAKE, TRAINER_DRAKE, MAP_EVER_GRANDE_CITY),
    [REMATCH_WALLACE] = REMATCH(TRAINER_WALLACE, TRAINER_WALLACE, TRAINER_WALLACE, TRAINER_WALLACE, TRAINER_WALLACE, MAP_EVER_GRANDE_CITY),
};

#define tState data[0]
#define tTransition data[1]

static void Task_BattleStart(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        if (!FldEffPoison_IsActive()) // is poison not active?
        {
            BattleTransition_StartOnField(tTransition);
            ClearMirageTowerPulseBlendEffect();
            tState++; // go to case 1.
        }
        break;
    case 1:
        if (IsBattleTransitionDone() == TRUE)
        {
            PrepareForFollowerNPCBattle();
            CleanupOverworldWindowsAndTilemaps();
            SetMainCallback2(CB2_InitBattle);
            RestartWildEncounterImmunitySteps();
            ClearPoisonStepCounter();
            DespawnOWEOnBattleStart();
            DestroyTask(taskId);
        }
        break;
    }
}

static void CreateBattleStartTask(enum BattleTransition transition, u16 song)
{
    u8 taskId = CreateTask(Task_BattleStart, 1);

    gTasks[taskId].tTransition = transition;
    PlayMapChosenOrBattleBGM(song);
}

static void Task_BattleStart_Debug(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        if (!FldEffPoison_IsActive()) // is poison not active?
        {
            BattleTransition_StartOnField(tTransition);
            ClearMirageTowerPulseBlendEffect();
            tState++; // go to case 1.
        }
        break;
    case 1:
        if (IsBattleTransitionDone() == TRUE)
        {
            CleanupOverworldWindowsAndTilemaps();
            SetMainCallback2(CB2_InitBattle);
            RestartWildEncounterImmunitySteps();
            ClearPoisonStepCounter();
            DestroyTask(taskId);
        }
        break;
    }
}

static void CreateBattleStartTask_Debug(u8 transition, u16 song)
{
    u8 taskId = CreateTask(Task_BattleStart_Debug, 1);

    gTasks[taskId].tTransition = transition;
    PlayMapChosenOrBattleBGM(song);
}

#undef tState
#undef tTransition

static bool8 CheckSilphScopeInPokemonTower(u16 mapGroup, u16 mapNum)
{
    if (mapGroup == MAP_GROUP(MAP_POKEMON_TOWER_1F)
     && (mapNum == MAP_NUM(MAP_POKEMON_TOWER_1F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_2F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_3F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_4F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_5F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_6F)
      || mapNum == MAP_NUM(MAP_POKEMON_TOWER_7F))
     && !(CheckBagHasItem(ITEM_SILPH_SCOPE, 1)))
        return TRUE;
    else
        return FALSE;
}

void BattleSetup_StartWildBattle(void)
{
    if (GetSafariZoneFlag())
        DoSafariBattle();
    else if (CheckSilphScopeInPokemonTower(gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum))
        DoGhostBattle();
    else
        DoStandardWildBattle(FALSE);
    if (Hns_GetBugContestFlag()) // Pokémon World: Johto's Bug-Catching Contest (Heart & Soul)
        gMain.savedCallback = Hns_CB2_EndBugContestBattle;
}

void BattleSetup_StartDoubleWildBattle(void)
{
    DoStandardWildBattle(TRUE);
}

void BattleSetup_StartMultiBattle(void)
{
    gBattleScripting.specialTrainerBattleType = SPECIAL_BATTLE_MULTI;
    gMain.savedCallback = CB2_EndSpecialTrainerBattle;

    if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_WILD) // Player + AI against wild mon
    {
        gBattleTypeFlags = BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
    }
    else if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_1) // Player + AI against one trainer
    {
        TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
    }
    else // MULTI_BATTLE_2_VS_2
    {
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
    }

    FillPartnerParty(gPartnerTrainerId);
    if (gSpecialVar_0x8005 & MULTI_BATTLE_CHOOSE_MONS) // Skip mons restoring(done in the script)
        gBattleScripting.specialTrainerBattleType = 0xFF;

    if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_WILD)
    {
        CreateBattleStartTask(GetWildBattleTransition(), 0);
        IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
        IncrementGameStat(GAME_STAT_WILD_BATTLES);
        IncrementDailyWildBattles();
        TryUpdateGymLeaderRematchFromWild();
    }
    else
    {
        DoTrainerBattle();
    }
}


void BattleSetup_StartBattlePikeWildBattle(void)
{
    DoBattlePikeWildBattle();
}

static void DoStandardWildBattle(bool32 isDouble)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndWildBattle;
    gBattleTypeFlags = 0;
    if (IsNPCFollowerWildBattle())
    {
        gBattleTypeFlags |= BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_DOUBLE;
        SavePlayerParty();
    }
    else if (isDouble)
    {
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    }
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
    {
        VarSet(VAR_TEMP_E, 0);
        gBattleTypeFlags |= BATTLE_TYPE_PYRAMID;
    }
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

void DoStandardWildBattle_Debug(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndWildBattle;
    gBattleTypeFlags = 0;
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
    {
        VarSet(VAR_TEMP_PLAYING_PYRAMID_MUSIC, 0);
        gBattleTypeFlags |= BATTLE_TYPE_PYRAMID;
    }
    CreateBattleStartTask_Debug(GetWildBattleTransition(), 0);
    //IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    //IncrementGameStat(GAME_STAT_WILD_BATTLES);
    //IncrementDailyWildBattles();
    //TryUpdateGymLeaderRematchFromWild();
}

void BattleSetup_StartRoamerBattle(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_ROAMER;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

static void DoSafariBattle(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndSafariBattle;
    gBattleTypeFlags = BATTLE_TYPE_SAFARI;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
}

static void DoGhostBattle(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_GHOST;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, gText_Ghost);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
}

static void DoBattlePikeWildBattle(void)
{
    LockPlayerFieldControls();
    FreezeObjectEvents();
    StopPlayerAvatar();
    gMain.savedCallback = CB2_EndWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_PIKE;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

static void DoTrainerBattle(void)
{
    ClearBattleShadowInfo();   // Pokémon World: the opponents' Shadow Pokémon (include/shadow_pokemon.h)
    CreateNPCTrainerParty(&gParties[B_TRAINER_OPPONENT_A][0], TRAINER_BATTLE_PARAM.opponentA);
    if (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS && !BATTLE_TWO_VS_ONE_OPPONENT)
        CreateNPCTrainerParty(&gParties[B_TRAINER_OPPONENT_B][0], TRAINER_BATTLE_PARAM.opponentB);
    CreateBattleStartTask(GetTrainerBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_TRAINER_BATTLES);
    TryUpdateGymLeaderRematchFromTrainer();
}

static void DoBattlePyramidTrainerHillBattle(void)
{
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        CreateBattleStartTask(GetSpecialBattleTransition(B_TRANSITION_GROUP_B_PYRAMID), 0);
    else
        CreateBattleStartTask(GetSpecialBattleTransition(B_TRANSITION_GROUP_TRAINER_HILL), 0);

    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_TRAINER_BATTLES);
    TryUpdateGymLeaderRematchFromTrainer();
}

// Initiates battle where Wally catches Ralts
void StartWallyTutorialBattle(void)
{
    CreateMaleMon(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_RALTS, 5);
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
    gBattleTypeFlags = BATTLE_TYPE_CATCH_TUTORIAL;
    CreateBattleStartTask(B_TRANSITION_SLICE, 0);
}

// Pokémon World: the catching tutorial with both parties already set up by the caller (Unova:
// Pokémon Black's capture demonstration, src/bw_script.c)
void StartCatchTutorialWithParties(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
    gBattleTypeFlags = BATTLE_TYPE_CATCH_TUTORIAL;
    CreateBattleStartTask(B_TRANSITION_SLICE, 0);
}

// Proyecto Sinnoh: demostración de captura de la Ruta 202 (Dawn o Lucas atrapan un Bidoof).
void SinnohStartCatchTutorial(void)
{
    CreateMaleMon(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_BIDOOF, 2);
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
    gBattleTypeFlags = BATTLE_TYPE_CATCH_TUTORIAL;
    CreateBattleStartTask(B_TRANSITION_SLICE, 0);
}

void StartOldManTutorialBattle(void)
{
    CreateMaleMon(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_WEEDLE, 5);
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
    gBattleTypeFlags = BATTLE_TYPE_CATCH_TUTORIAL;
    CreateBattleStartTask(B_TRANSITION_SLICE, 0);
}

// Pokémon World: Galar's Max Raids. Swsh_StartRaidBattle (src/swsh_specials.c) marks the next scripted
// wild battle as a raid: the boss Dynamaxes and is caught on victory (IsVictoryCatch).
static EWRAM_DATA bool8 sNextWildBattleIsRaid = FALSE;

void BattleSetup_SetNextWildBattleRaid(void)
{
    sNextWildBattleIsRaid = TRUE;
}

void BattleSetup_StartScriptedWildBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = 0;
    if (sNextWildBattleIsRaid)
    {
        u8 dynamaxLevel = MAX_DYNAMAX_LEVEL;

        sNextWildBattleIsRaid = FALSE;
        gBattleTypeFlags = BATTLE_TYPE_RAID;
        SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_DYNAMAX_LEVEL, &dynamaxLevel);
    }
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

// Pokémon World: the Alola story's partner battles. A scripted wild battle (setwildbattle first: one or
// two Pokémon) fought beside the partner VAR_0x8008 (battle_partners.party), with no NPC following the
// player; the script goes on after it, won or lost (VAR_RESULT = GetBattleOutcome).
static void DowngradeBadPoison(void);

static void CB2_EndPwPartnerWildBattle(void)
{
    CpuFill16(0, (void *)(BG_PLTT), BG_PLTT_SIZE);
    ResetOamRange(0, OAM_ENTRIES);
    RestorePartyAfterFollowerNPCBattle();
    HealPlayerParty();
    DowngradeBadPoison();
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

void BattleSetup_StartPwPartnerWildBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndPwPartnerWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_DOUBLE;
    PW_PreparePartnerBattle(gSpecialVar_0x8008);
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
}

void BattleSetup_StartScriptedDoubleWildBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

void StartMarowakBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndMarowakBattle;
    gBattleTypeFlags = BATTLE_TYPE_GHOST;

    if (CheckBagHasItem(ITEM_SILPH_SCOPE, 1))
    {
        u32 personality = GetMonPersonality(SPECIES_MAROWAK, MON_FEMALE, NATURE_SERIOUS, RANDOM_UNOWN_LETTER);

        CreateMonWithIVsPersonality(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_MAROWAK, 30, 31, personality);
    }

    CreateBattleStartTask(GetWildBattleTransition(), 0);
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_NICKNAME, gText_Ghost);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
}

void BattleSetup_StartLatiBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_LEGENDARY;
    CreateBattleStartTask(GetWildBattleTransition(), 0);
    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

void BattleSetup_StartLegendaryBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_LEGENDARY;

    switch (GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES))
    {
    case SPECIES_GROUDON:
    case SPECIES_GROUDON_PRIMAL:
        CreateBattleStartTask(B_TRANSITION_GROUDON, MUS_VS_KYOGRE_GROUDON);
        break;
    case SPECIES_KYOGRE:
    case SPECIES_KYOGRE_PRIMAL:
        CreateBattleStartTask(B_TRANSITION_KYOGRE, MUS_VS_KYOGRE_GROUDON);
        break;
    case SPECIES_RAYQUAZA:
    case SPECIES_RAYQUAZA_MEGA:
        CreateBattleStartTask(B_TRANSITION_RAYQUAZA, MUS_VS_RAYQUAZA);
        break;
    case SPECIES_DEOXYS_NORMAL:
    case SPECIES_DEOXYS_ATTACK:
    case SPECIES_DEOXYS_DEFENSE:
    case SPECIES_DEOXYS_SPEED:
        CreateBattleStartTask(B_TRANSITION_BLUR, MUS_RG_VS_DEOXYS);
        break;
    case SPECIES_LUGIA:
    case SPECIES_HO_OH:
    default:
        // Pokémon World: legendaries with a theme of their own (Galar's, the birds, ...: GetPwLegendaryBGM),
        // and Lugia, Ho-Oh and the legendary beasts get their HGSS themes in Johto and the later Kanto
        if (GetPwLegendaryBGM(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES)))
            CreateBattleStartTask(B_TRANSITION_BLUR, GetPwLegendaryBGM(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES)));
        else if (GetHgssLegendaryBGM(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES)))
            CreateBattleStartTask(B_TRANSITION_BLUR, GetHgssLegendaryBGM(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES)));
        else
            CreateBattleStartTask(B_TRANSITION_BLUR, MUS_RG_VS_LEGEND);
        break;
    case SPECIES_MEW:
        CreateBattleStartTask(B_TRANSITION_GRID_SQUARES, MUS_VS_MEW);
        break;
    }

    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

void StartGroudonKyogreBattle(void)
{
    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_LEGENDARY;

    if (gGameVersion == VERSION_RUBY)
        CreateBattleStartTask(B_TRANSITION_ANGLED_WIPES, MUS_VS_KYOGRE_GROUDON); // GROUDON
    else
        CreateBattleStartTask(B_TRANSITION_RIPPLE, MUS_VS_KYOGRE_GROUDON); // KYOGRE

    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

void StartRegiBattle(void)
{
    enum BattleTransition transitionId;
    enum Species species;

    LockPlayerFieldControls();
    gMain.savedCallback = CB2_EndScriptedWildBattle;
    gBattleTypeFlags = BATTLE_TYPE_LEGENDARY;

    species = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES);
    switch (species)
    {
    case SPECIES_REGIROCK:
        transitionId = B_TRANSITION_REGIROCK;
        break;
    case SPECIES_REGICE:
        transitionId = B_TRANSITION_REGICE;
        break;
    case SPECIES_REGISTEEL:
        transitionId = B_TRANSITION_REGISTEEL;
        break;
    default:
        transitionId = B_TRANSITION_GRID_SQUARES;
        break;
    }
    CreateBattleStartTask(transitionId, MUS_VS_REGI);

    IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
    IncrementGameStat(GAME_STAT_WILD_BATTLES);
    IncrementDailyWildBattles();
    TryUpdateGymLeaderRematchFromWild();
}

static void DowngradeBadPoison(void)
{
    u8 i;
    u32 status = STATUS1_POISON;
    if (B_TOXIC_REVERSAL < GEN_5)
        return;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SANITY_HAS_SPECIES) && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_STATUS) == STATUS1_TOXIC_POISON)
            SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_STATUS, &status);
    }
}

static void CB2_EndWildBattle(void)
{
    CpuFill16(0, (void *)(BG_PLTT), BG_PLTT_SIZE);
    ResetOamRange(0, OAM_ENTRIES);
    SinnohRadar_OnWildBattleEnd(gBattleOutcome);

    if (IsNPCFollowerWildBattle())
    {
        RestorePartyAfterFollowerNPCBattle();
        if (FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE != 0
         && (FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE == FNPC_ALWAYS
         || FlagGet(FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE)))
            HealPlayerParty();
    }

    if (IsPlayerDefeated(gBattleOutcome) == TRUE && CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE && !InBattlePike())
    {
        SetMainCallback2(CB2_WhiteOut);
    }
    else
    {
        SetMainCallback2(CB2_ReturnToField);
        DowngradeBadPoison();
        gFieldCallback = FieldCB_ReturnToFieldNoScriptCheckMusic;
    }
}

static void CB2_EndScriptedWildBattle(void)
{
    CpuFill16(0, (void *)(BG_PLTT), BG_PLTT_SIZE);
    ResetOamRange(0, OAM_ENTRIES);

    if (IsPlayerDefeated(gBattleOutcome) == TRUE)
    {
        if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
            SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        else
            SetMainCallback2(CB2_WhiteOut);
    }
    else
    {
        DowngradeBadPoison();
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    }
}

static void CB2_EndMarowakBattle(void)
{
    CpuFill16(0, (void *)BG_PLTT, BG_PLTT_SIZE);
    ResetOamRange(0, OAM_ENTRIES);

    if (IsPlayerDefeated(gBattleOutcome))
    {
        SetMainCallback2(CB2_WhiteOut);
    }
    else
    {
        // If result is TRUE player didnt defeat Marowak, force player back from stairs
        if (gBattleOutcome == B_OUTCOME_WON)
            gSpecialVar_Result = FALSE;
        else
            gSpecialVar_Result = TRUE;
        DowngradeBadPoison();
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    }
}

enum BattleEnvironments BattleSetup_GetEnvironmentId(void)
{
    u16 tileBehavior;
    s16 x, y;

    if (ShouldUseFishingEnvironmentInBattle())
        GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    else
        PlayerGetDestCoords(&x, &y);

    tileBehavior = MapGridGetMetatileBehaviorAt(x, y);

    if (MetatileBehavior_IsTallGrass(tileBehavior))
        return BATTLE_ENVIRONMENT_GRASS;
    if (MetatileBehavior_IsLongGrass(tileBehavior))
        return BATTLE_ENVIRONMENT_LONG_GRASS;
    if (MetatileBehavior_IsSandOrDeepSand(tileBehavior))
        return BATTLE_ENVIRONMENT_SAND;

    switch (gMapHeader.mapType)
    {
    case MAP_TYPE_TOWN:
    case MAP_TYPE_CITY:
    case MAP_TYPE_ROUTE:
        break;
    case MAP_TYPE_UNDERGROUND:
        if (MetatileBehavior_IsIndoorEncounter(tileBehavior))
            return BATTLE_ENVIRONMENT_BUILDING;
        if (MetatileBehavior_IsSurfableWaterOrUnderwater(tileBehavior))
            return BATTLE_ENVIRONMENT_POND;
        return BATTLE_ENVIRONMENT_CAVE;
    case MAP_TYPE_INDOOR:
    case MAP_TYPE_SECRET_BASE:
        return BATTLE_ENVIRONMENT_BUILDING;
    case MAP_TYPE_UNDERWATER:
        return BATTLE_ENVIRONMENT_UNDERWATER;
    case MAP_TYPE_OCEAN_ROUTE:
        if (MetatileBehavior_IsSurfableWaterOrUnderwater(tileBehavior))
            return BATTLE_ENVIRONMENT_WATER;
        return BATTLE_ENVIRONMENT_PLAIN;
    }
    if (MetatileBehavior_IsDeepOrOceanWater(tileBehavior))
        return BATTLE_ENVIRONMENT_WATER;
    if (MetatileBehavior_IsSurfableWaterOrUnderwater(tileBehavior))
        return BATTLE_ENVIRONMENT_POND;
    if (MetatileBehavior_IsMountain(tileBehavior))
        return BATTLE_ENVIRONMENT_MOUNTAIN;
    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING))
    {
        // Is BRIDGE_TYPE_POND_*?
        if (MetatileBehavior_GetBridgeType(tileBehavior) != BRIDGE_TYPE_OCEAN)
            return BATTLE_ENVIRONMENT_POND;

        if (MetatileBehavior_IsBridgeOverWater(tileBehavior) == TRUE)
            return BATTLE_ENVIRONMENT_WATER;
    }
    if (gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_ROUTE113) && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_ROUTE113))
        return BATTLE_ENVIRONMENT_SAND;
    if (GetSavedWeather() == WEATHER_SANDSTORM)
        return BATTLE_ENVIRONMENT_SAND;
    return BATTLE_ENVIRONMENT_PLAIN;
}

static enum TransitionType GetBattleTransitionTypeByMap(void)
{
    u16 tileBehavior;
    s16 x, y;

    PlayerGetDestCoords(&x, &y);
    tileBehavior = MapGridGetMetatileBehaviorAt(x, y);

    if (GetFlashLevel())
        return TRANSITION_TYPE_FLASH;

    if (MetatileBehavior_IsSurfableWaterOrUnderwater(tileBehavior))
        return TRANSITION_TYPE_WATER;

    switch (gMapHeader.mapType)
    {
    case MAP_TYPE_UNDERGROUND:
        return TRANSITION_TYPE_CAVE;
    case MAP_TYPE_UNDERWATER:
        return TRANSITION_TYPE_WATER;
    default:
        return TRANSITION_TYPE_NORMAL;
    }
}

static u16 GetSumOfPlayerPartyLevel(u8 numMons)
{
    u8 sum = 0;
    int i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        enum Species species = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES_OR_EGG);

        if (species != SPECIES_EGG && species != SPECIES_NONE && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP) != 0)
        {
            sum += GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL);
            if (--numMons == 0)
                break;
        }
    }
    return sum;
}

static u8 GetSumOfEnemyPartyLevel(u16 opponentId, u8 numMons)
{
    u8 i;
    u8 sum;
    u32 count = numMons;
    const struct TrainerMon *party;

    if (GetTrainerPartySizeFromId(opponentId) < count)
        count = GetTrainerPartySizeFromId(opponentId);

    sum = 0;

    party = GetTrainerPartyFromId(opponentId);
    for (i = 0; i < count && party != NULL; i++)
        sum += party[i].lvl;

    return sum;
}

enum BattleTransition GetWildBattleTransition(void)
{
    u8 transitionType = GetBattleTransitionTypeByMap();
    u8 enemyLevel = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL);
    u8 playerLevel = GetSumOfPlayerPartyLevel(1);

    if (enemyLevel < playerLevel)
    {
        if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
            return B_TRANSITION_BLUR;
        else
            return sBattleTransitionTable_Wild[transitionType][0];
    }
    else
    {
        if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
            return B_TRANSITION_GRID_SQUARES;
        else
            return sBattleTransitionTable_Wild[transitionType][1];
    }
}

enum BattleTransition GetTrainerBattleTransition(void)
{
    u8 minPartyCount = 1;
    u8 transitionType;
    u8 enemyLevel;
    u8 playerLevel;
    u32 trainerId;
    enum TrainerClassID trainerClass = GetTrainerClassFromId(TRAINER_BATTLE_PARAM.opponentA);

#if !(defined(FIRERED) || defined(LEAFGREEN))
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_BW_SUBWAY_A)   // Pokémon World: the Battle Subway (not in gTrainers)
        trainerId = TRAINER_NONE;
    else
#endif
        trainerId = SanitizeTrainerId(TRAINER_BATTLE_PARAM.opponentA);

    if (DoesTrainerHaveMugshot(trainerId))
        return B_TRANSITION_MUGSHOT;

    if (trainerClass == TRAINER_CLASS_TEAM_MAGMA
        || trainerClass == TRAINER_CLASS_MAGMA_LEADER
        || trainerClass == TRAINER_CLASS_MAGMA_ADMIN)
        return B_TRANSITION_MAGMA;

    if (trainerClass == TRAINER_CLASS_TEAM_AQUA
        || trainerClass == TRAINER_CLASS_AQUA_LEADER
        || trainerClass == TRAINER_CLASS_AQUA_ADMIN)
        return B_TRANSITION_AQUA;

    switch (GetTrainerBattleType(trainerId))
    {
    case TRAINER_BATTLE_TYPE_SINGLES:
        minPartyCount = 1;
        break;
    case TRAINER_BATTLE_TYPE_DOUBLES:
        minPartyCount = 2; // double battles always at least have 2 Pokémon.
        break;
    case TRAINER_BATTLE_TYPE_TRIPLES:
        minPartyCount = 3;
        break;
    }

    transitionType = GetBattleTransitionTypeByMap();
    enemyLevel = GetSumOfEnemyPartyLevel(trainerId, minPartyCount);
    playerLevel = GetSumOfPlayerPartyLevel(minPartyCount);

    if (enemyLevel < playerLevel)
        return sBattleTransitionTable_Trainer[transitionType][0];
    else
        return sBattleTransitionTable_Trainer[transitionType][1];
}

#define RANDOM_TRANSITION(table) (table[Random() % ARRAY_COUNT(table)])
enum BattleTransition GetSpecialBattleTransition(enum BattleTransitionGroup id)
{
    u16 var;
    u8 enemyLevel = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL);
    u8 playerLevel = GetSumOfPlayerPartyLevel(1);

    if (enemyLevel < playerLevel)
    {
        switch (id)
        {
        case B_TRANSITION_GROUP_TRAINER_HILL:
        case B_TRANSITION_GROUP_SECRET_BASE:
        case B_TRANSITION_GROUP_E_READER:
            return B_TRANSITION_POKEBALLS_TRAIL;
        case B_TRANSITION_GROUP_B_PYRAMID:
            return RANDOM_TRANSITION(sBattleTransitionTable_BattlePyramid);
        case B_TRANSITION_GROUP_B_DOME:
            return RANDOM_TRANSITION(sBattleTransitionTable_BattleDome);
        default:
            break;
        }

        if (VarGet(VAR_FRONTIER_BATTLE_MODE) != FRONTIER_MODE_LINK_MULTIS)
            return RANDOM_TRANSITION(sBattleTransitionTable_BattleFrontier);
    }
    else
    {
        switch (id)
        {
        case B_TRANSITION_GROUP_TRAINER_HILL:
        case B_TRANSITION_GROUP_SECRET_BASE:
        case B_TRANSITION_GROUP_E_READER:
            return B_TRANSITION_BIG_POKEBALL;
        case B_TRANSITION_GROUP_B_PYRAMID:
            return RANDOM_TRANSITION(sBattleTransitionTable_BattlePyramid);
        case B_TRANSITION_GROUP_B_DOME:
            return RANDOM_TRANSITION(sBattleTransitionTable_BattleDome);
        default:
            break;
        }

        if (VarGet(VAR_FRONTIER_BATTLE_MODE) != FRONTIER_MODE_LINK_MULTIS)
            return RANDOM_TRANSITION(sBattleTransitionTable_BattleFrontier);
    }

    var = gSaveBlock2Ptr->frontier.trainerIds[gSaveBlock2Ptr->frontier.curChallengeBattleNum * 2 + 0]
        + gSaveBlock2Ptr->frontier.trainerIds[gSaveBlock2Ptr->frontier.curChallengeBattleNum * 2 + 1];

    return sBattleTransitionTable_BattleFrontier[var % ARRAY_COUNT(sBattleTransitionTable_BattleFrontier)];
}

void ChooseStarter(void)
{
    SetMainCallback2(CB2_ChooseStarter);
    gMain.savedCallback = CB2_GiveStarter;
}

static void CB2_GiveStarter(void)
{
    u16 starterMon;

    // Pokémon World: each region keeps its own starter (the rivals' teams follow it; src/pw_visitor.c)
    PW_StoreStarterChoice(gSpecialVar_Result);
    starterMon = GetStarterPokemon(gSpecialVar_Result);
    gSpecialVar_0x8005 = ScriptGiveMon(starterMon, 5, ITEM_NONE);   // Pokémon World: to the party, or the PC (a visitor's full team)
    ResetTasks();
    // Proyecto Sinnoh: como en Platino, no hay combate tras elegir el inicial.
    if (FALSE)
    {
        PlayBattleBGM();
        SetMainCallback2(CB2_StartFirstBattle);
        BattleTransition_Start(B_TRANSITION_BLUR);
    }
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

static void CB2_StartFirstBattle(void)
{
    UpdatePaletteFade();
    RunTasks();

    if (IsBattleTransitionDone() == TRUE)
    {
        gBattleTypeFlags = BATTLE_TYPE_FIRST_BATTLE;
        gMain.savedCallback = CB2_EndFirstBattle;
        FreeAllWindowBuffers();
        SetMainCallback2(CB2_InitBattle);
        RestartWildEncounterImmunitySteps();
        ClearPoisonStepCounter();
        IncrementGameStat(GAME_STAT_TOTAL_BATTLES);
        IncrementGameStat(GAME_STAT_WILD_BATTLES);
        IncrementDailyWildBattles();
        TryUpdateGymLeaderRematchFromWild();
    }
}

static void CB2_EndFirstBattle(void)
{
    Overworld_ClearSavedMusic();
    DowngradeBadPoison();
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

static void TryUpdateGymLeaderRematchFromWild(void)
{
    if (GetGameStat(GAME_STAT_WILD_BATTLES) % 60 == 0)
        UpdateGymLeaderRematch();
}

static void TryUpdateGymLeaderRematchFromTrainer(void)
{
    if (GetGameStat(GAME_STAT_TRAINER_BATTLES) % 20 == 0)
        UpdateGymLeaderRematch();
}

// Pokémon World: trainers after Hoenn's and Sinnoh's keep their flags in SaveBlock3.
// Kanto's (1530-2152) and Heart & Soul's Johto/later-Kanto trainers (JOHTO_TRAINERS_START on) all fit.
// Unova's (Pokémon Black's) have their own, from FLAG_UNOVA_TRAINERS_START.
STATIC_ASSERT(JOHTO_TRAINERS_END < SAVEBLOCK1_TRAINER_FLAGS_COUNT + REGION_TRAINER_FLAGS_COUNT, RegionTrainerFlagsFit);
STATIC_ASSERT(UNOVA_TRAINERS_END - UNOVA_TRAINERS_START < UNOVA_TRAINER_FLAGS_COUNT, UnovaTrainerFlagsFit);
STATIC_ASSERT(UNOVA2_TRAINERS_COUNT <= UNOVA2_TRAINER_FLAGS_COUNT, Unova2TrainerFlagsFit);
// Pokémon World: Galar's trainers' flags are spare ids in other regions' ranges (constants/flags_swsh.h).
#include "data/trainer_flags_swsh.h"
STATIC_ASSERT(GALAR_TRAINER_FLAGS_A + GALAR_TRAINER_FLAGS_A_USED - 1 <= REGION_FLAGS_END, GalarTrainerFlagsFit);
STATIC_ASSERT(JOHTO_FLAGS_USED <= 0x260, GalarFlagsAfterJohtos);
STATIC_ASSERT(JOHTO_VARS_USED <= 0x48, GalarVarsAfterJohtos);
STATIC_ASSERT(UNOVA_TRAINERS_COUNT <= 0x270, GalarFlagsAfterUnovaTrainers);
#if !IS_FRLG
STATIC_ASSERT(TRAINER_BW_SUBWAY_B < TRAINER_PARTNER(PARTNER_NONE), PartnerIdsAfterEveryTrainer);
#endif
STATIC_ASSERT(JOHTO_VARS_START + 0x48 + GALAR_VARS_USED - 1 <= REGION_VARS_END, GalarVarsFit);
u16 GetTrainerFlagId(u16 trainerId)
{
#if !(defined(FIRERED) || defined(LEAFGREEN))
    if (trainerId == TRAINER_BW_SUBWAY_A || trainerId == TRAINER_BW_SUBWAY_B)
        return 0;   // Pokémon World: the Battle Subway's opponents have no flag (FlagSet(0) does nothing)
#endif
    if (trainerId >= UNOVA_TRAINERS_START && trainerId <= UNOVA_TRAINERS_END)
        return FLAG_UNOVA_TRAINERS_START + trainerId - UNOVA_TRAINERS_START;
    if (trainerId >= UNOVA2_TRAINERS_START && trainerId <= UNOVA2_TRAINERS_END)
        return FLAG_UNOVA2_TRAINERS_START + trainerId - UNOVA2_TRAINERS_START;   // later Unova (Black 2)
    if (trainerId >= DELTA_TRAINERS_START && trainerId <= DELTA_TRAINERS_END)
        return 0;   // Pokémon World: Hoenn's Delta Episode: story battles, no flag (FlagSet(0) does nothing)
    if (trainerId == TRAINER_PW_PLASMA_LIBERTY)
        return FLAG_ALOLA_START + 0x1B;   // Pokémon World: the Liberty Pass grunt (tools/pokemon_world/pw_items.py)
    if (trainerId >= ALOLA_TRAINERS_START && trainerId <= ALOLA_TRAINERS_END)
        return FLAG_ALOLA_TRAINERS_START + trainerId - ALOLA_TRAINERS_START;   // Pokémon World: the Alola story
    if (trainerId >= KALOS_TRAINERS_START && trainerId <= KALOS_TRAINERS_END)
        return FLAG_KALOS_TRAINERS_START + trainerId - KALOS_TRAINERS_START;   // Pokémon World: the Kalos update
    if (trainerId >= SHADOW_TRAINERS_START && trainerId <= SHADOW_TRAINERS_END)
        return FLAG_SHADOW_TRAINERS_START + trainerId - SHADOW_TRAINERS_START;   // Pokémon World: the Shadow story
    if (trainerId >= FRONTIER_TRAINERS_START && trainerId <= FRONTIER_TRAINERS_END)
        return 0;   // Pokémon World: the Frontier story's battles: its steps keep count
    if (trainerId == TRAINER_PW_MIROR_B)
        return 0;   // Pokémon World: back every day (src/pw_miror_b.c)
    if (trainerId >= STORY_TRAINERS_START && trainerId <= STORY_TRAINERS_END)
        return FLAG_STORY_TRAINERS_START + trainerId - STORY_TRAINERS_START;     // Pokémon World: the Paldea and side stories
    if (trainerId >= GALAR_TRAINERS_START && trainerId <= GALAR_TRAINERS_END) // Pokémon World: Galar (flags_swsh.h)
        return sGalarTrainerFlags[trainerId - GALAR_TRAINERS_START];
    if (trainerId < SAVEBLOCK1_TRAINER_FLAGS_COUNT)
        return TRAINER_FLAGS_START + trainerId;
    return REGION_TRAINER_FLAGS_START + trainerId - SAVEBLOCK1_TRAINER_FLAGS_COUNT;
}

static u16 GetTrainerAFlag(void)
{
    return GetTrainerFlagId(TRAINER_BATTLE_PARAM.opponentA);
}

static u16 GetTrainerBFlag(void)
{
    return GetTrainerFlagId(TRAINER_BATTLE_PARAM.opponentB);
}

static bool32 IsPlayerDefeated(u32 battleOutcome)
{
    switch (battleOutcome)
    {
    case B_OUTCOME_LOST:
    case B_OUTCOME_DREW:
    case B_OUTCOME_FORFEITED:
        return TRUE;
    case B_OUTCOME_WON:
    case B_OUTCOME_RAN:
    case B_OUTCOME_PLAYER_TELEPORTED:
    case B_OUTCOME_MON_FLED:
    case B_OUTCOME_CAUGHT:
        return FALSE;
    default:
        return FALSE;
    }
}

void InitTrainerBattleParameter(void)
{
    memset(gTrainerBattleParameter.data, 0, sizeof(TrainerBattleParameter));
    sTrainerBattleEndScript = NULL;
}

void TrainerBattleLoadArgs(const u8 *data)
{
    InitTrainerBattleParameter();
    memcpy(gTrainerBattleParameter.data, data, sizeof(TrainerBattleParameter));
    sTrainerBattleEndScript = (u8*)data + sizeof(TrainerBattleParameter);
}

// loads trainer A parameter to trainer B. Used for second trainer in trainer_see.c
void TrainerBattleLoadArgsSecondTrainer(const u8 *data)
{
    TrainerBattleParameter *temp = (TrainerBattleParameter*)data;

    TRAINER_BATTLE_PARAM.playMusicB = temp->params.playMusicA;
    TRAINER_BATTLE_PARAM.objEventLocalIdB = temp->params.objEventLocalIdA;
    TRAINER_BATTLE_PARAM.opponentB = temp->params.opponentA;
    TRAINER_BATTLE_PARAM.introTextB = temp->params.introTextA;
    TRAINER_BATTLE_PARAM.defeatTextB = temp->params.defeatTextA;
    TRAINER_BATTLE_PARAM.battleScriptRetAddrB = temp->params.battleScriptRetAddrA;
}

void SetMapVarsToTrainerA(void)
{
    if (TRAINER_BATTLE_PARAM.objEventLocalIdA != LOCALID_NONE)
    {
        gSpecialVar_LastTalked = TRAINER_BATTLE_PARAM.objEventLocalIdA;
        gSelectedObjectEvent = GetObjectEventIdByLocalIdAndMap(TRAINER_BATTLE_PARAM.objEventLocalIdA, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    }
}

void SetMapVarsToTrainerB(void)
{
    if (TRAINER_BATTLE_PARAM.objEventLocalIdB != LOCALID_NONE)
    {
        gSpecialVar_LastTalked = TRAINER_BATTLE_PARAM.objEventLocalIdB;
        gSelectedObjectEvent = GetObjectEventIdByLocalIdAndMap(TRAINER_BATTLE_PARAM.objEventLocalIdB, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    }
}

#define PUSH(script) ScriptStackPush(scrStack, script);

#define PUSH_IF_SET(script, cond) \
if (cond)           \
{                   \
    PUSH(script)    \
}

#define PUSH_IF_ELSE(script, alt, cond) \
if (cond)           \
{                   \
    PUSH(script)    \
}                   \
else                \
{                   \
    PUSH(alt)       \
}                   \

static void BattleSetup_ConfigureApproachingFacilityTrainerBattle(TrainerBattleParameter *battleParams, struct ScriptStack *scrStack)
{
    SetMapVarsToTrainerA();

    PUSH(EventSnippet_StartTrainerApproach)
    PUSH(EventSnippet_PlayTrainerEncounterMusic)
    PUSH(EventSnippet_TrainerApproach)
    PUSH(EventSnippet_ShowTrainerIntroMsg)

    if (gNoOfApproachingTrainers > 1) 
    {
        SetMapVarsToTrainerB();

        PUSH(EventSnippet_PrepareSecondTrainerApproach)
        PUSH(EventSnippet_PlayTrainerEncounterMusic)
        PUSH(EventSnippet_TrainerApproach)
        PUSH(EventSnippet_ShowTrainerIntroMsg)
    }

    PUSH(EventSnippet_DoTrainerBattle)
    PUSH(EventSnippet_EndTrainerBattle)
}

static void BattleSetup_ConfigureFacilityTrainerBattle(TrainerBattleParameter *battleParams, struct ScriptStack *scrStack)
{
    SetMapVarsToTrainerA();

    PUSH(EventSnippet_Lock)
    PUSH(EventSnippet_FacePlayer)
    PUSH(EventSnippet_RevealTrainer)

    if (GetTrainerFlag()) {
        PUSH(EventSnippet_GotoPostBattleScript)
        return;
    }

    PUSH(EventSnippet_PlayTrainerEncounterMusic)
    PUSH(EventSnippet_SetTrainerFacingDirection)
    PUSH(EventSnippet_ShowTrainerIntroMsg)
    PUSH(EventSnippet_DoTrainerBattle)
    PUSH(EventSnippet_EndTrainerBattle)

    return;
}

static void BattleSetup_ConfigureApproachingTrainerBattle(TrainerBattleParameter *battleParams, struct ScriptStack *scrStack)
{
    SetMapVarsToTrainerA();

    PUSH       (EventSnippet_StartTrainerApproach)
    PUSH_IF_SET(EventSnippet_PlayTrainerEncounterMusic, battleParams->params.playMusicA)
    PUSH       (EventSnippet_TrainerApproach)
    PUSH_IF_SET(EventSnippet_ShowTrainerIntroMsg, battleParams->params.introTextA)

    if (gNoOfApproachingTrainers > 1) 
    {
        SetMapVarsToTrainerB();

        PUSH       (EventSnippet_PrepareSecondTrainerApproach)
        PUSH_IF_SET(EventSnippet_PlayTrainerEncounterMusic, battleParams->params.playMusicB)
        PUSH       (EventSnippet_TrainerApproach)
        PUSH_IF_SET(EventSnippet_ShowTrainerIntroMsg, battleParams->params.introTextB)
    }

    PUSH(EventSnippet_DoTrainerBattle)
    PUSH(EventSnippet_EndTrainerBattle)
    return;
}

static void BattleSetup_ConfigureTrainerBattle(TrainerBattleParameter *battleParams, struct ScriptStack *scrStack)
{
    SetMapVarsToTrainerA();

    PUSH       (EventSnippet_Lock)
    PUSH_IF_SET(EventSnippet_FacePlayer, battleParams->params.facePlayer)
    PUSH       (EventSnippet_RevealTrainer)

    bool32 isTrainerDefeated = !battleParams->params.skipFlagCheck && GetTrainerFlag();

    if ((isTrainerDefeated && !battleParams->params.isRematch)
    || (!IsTrainerReadyForRematch() && battleParams->params.isRematch)) {
        PUSH(EventSnippet_GotoPostBattleScript)
        return;
    }

    if (battleParams->params.isDoubleBattle && !HasEnoughMonsForDoubleBattle2())
    {
        PUSH(EventSnippet_NotEnoughMonsForDoubleBattle)
        return;
    }

    if (battleParams->params.opponentA != 0 && battleParams->params.opponentB != 0)
    {
        gNoOfApproachingTrainers = 2;
    }
    
#if FREE_MATCH_CALL == FALSE
    if (battleParams->params.isRematch)
    {
        battleParams->params.opponentA = GetRematchTrainerId(battleParams->params.opponentA);
    }
#endif //FREE_MATCH_CALL
    
    PUSH_IF_SET(EventSnippet_PlayTrainerEncounterMusic, battleParams->params.playMusicA)
    PUSH_IF_SET(EventSnippet_SetTrainerFacingDirection, battleParams->params.facePlayer);
    PUSH_IF_SET(EventSnippet_ShowTrainerIntroMsg, battleParams->params.introTextA)
    PUSH_IF_ELSE(EventSnippet_DoRematchTrainerBattle, EventSnippet_DoTrainerBattle, battleParams->params.isRematch)
    PUSH_IF_ELSE(EventSnippet_GotoPostBattleScript, EventSnippet_EndTrainerBattle, battleParams->params.continueScript)

    return;
}

void ConfigureTrainerBattle(struct ScriptContext *ctx)
{
    InitTrainerBattleParameter();

    struct ScriptStack trainerBattleScriptStack;
    InitScriptStack(&trainerBattleScriptStack);

    TrainerBattleParameter *battleParams = (TrainerBattleParameter*)(ctx->scriptPtr);
    TrainerBattleLoadArgs(battleParams->data);

    BattleSetup_ConfigureTrainerBattle(&gTrainerBattleParameter, &trainerBattleScriptStack);
    ScriptContext_SetupContextFromStack(&trainerBattleScriptStack, ctx);
    ScriptContext_Enable();
}

void ConfigureApproachingTrainerBattle(struct ApproachingTrainer *approachingTrainer)
{
    InitTrainerBattleParameter();

    struct ScriptStack trainerBattleScriptStack;
    InitScriptStack(&trainerBattleScriptStack);

    TrainerBattleParameter *battleParams = (TrainerBattleParameter*)(approachingTrainer[0].trainerScriptPtr + TRAINERBATTLE_OPCODE_OFFSET);
    TrainerBattleLoadArgs(battleParams->data);

    if (gNoOfApproachingTrainers > 1)
    {
        battleParams = (TrainerBattleParameter*)(approachingTrainer[1].trainerScriptPtr + TRAINERBATTLE_OPCODE_OFFSET);
        TrainerBattleLoadArgsSecondTrainer(battleParams->data);
    }

    BattleSetup_ConfigureApproachingTrainerBattle(&gTrainerBattleParameter, &trainerBattleScriptStack);
    ScriptContext_SetupGlobalContextFromStack(&trainerBattleScriptStack);
    ScriptContext_Enable();
}

static void SetFacilityOpponent(u8 facility, u8 localId, bool8 isTrainerA)
{
    u16 trainerId = TRAINER_NONE;

    switch (facility) {
        case FACILITY_BATTLE_PYRAMID:
            trainerId = LocalIdToPyramidTrainerId(localId);
            break;
        case FACILITY_BATTLE_TRAINER_HILL:
            trainerId = LocalIdToHillTrainerId(localId);
            break;
        default:
            errorf("Invalid facility: %d", facility);
    } 

    if (isTrainerA) {
        TRAINER_BATTLE_PARAM.opponentA = trainerId;
        TRAINER_BATTLE_PARAM.objEventLocalIdA = localId;
    } else {
        TRAINER_BATTLE_PARAM.opponentB = trainerId;
        TRAINER_BATTLE_PARAM.objEventLocalIdB = localId;
    }
   
}

void ConfigureFacilityTrainerBattle(u8 facility, const u8* scriptEndPtr)
{
    InitTrainerBattleParameter();

    struct ScriptStack trainerBattleScriptStack;
    InitScriptStack(&trainerBattleScriptStack);

    SetFacilityOpponent(facility, gSpecialVar_LastTalked, TRUE);

    sTrainerBattleEndScript = (u8*)scriptEndPtr;

    BattleSetup_ConfigureFacilityTrainerBattle(&gTrainerBattleParameter, &trainerBattleScriptStack);
    ScriptContext_SetupGlobalContextFromStack(&trainerBattleScriptStack);
    ScriptContext_Enable();
}

void ConfigureApproachingFacilityTrainerBattle(struct ApproachingTrainer *approachingTrainer)
{
    u8 facility, localId;
    const u8 *scriptEndPtr;

    InitTrainerBattleParameter();

    struct ScriptStack trainerBattleScriptStack;
    InitScriptStack(&trainerBattleScriptStack);

    facility = *(approachingTrainer[0].trainerScriptPtr + FACILITYBATTLE_OPCODE_OFFSET);
    localId = gObjectEvents[approachingTrainer[0].objectEventId].localId;
    scriptEndPtr = approachingTrainer[0].trainerScriptPtr + FACILITYBATTLE_OPCODE_OFFSET + 1; 

    SetFacilityOpponent(facility, localId, TRUE);
    
    if (gNoOfApproachingTrainers > 1)
    {
        gApproachingTrainerId++;
        facility = *(approachingTrainer[1].trainerScriptPtr + FACILITYBATTLE_OPCODE_OFFSET);
        localId = gObjectEvents[approachingTrainer[1].objectEventId].localId;
        scriptEndPtr = approachingTrainer[1].trainerScriptPtr + FACILITYBATTLE_OPCODE_OFFSET + 1; 

        SetFacilityOpponent(facility, localId, FALSE);
    }

    sTrainerBattleEndScript = (u8*)scriptEndPtr;
    gApproachingTrainerId = 0;

    BattleSetup_ConfigureApproachingFacilityTrainerBattle(&gTrainerBattleParameter, &trainerBattleScriptStack);
    ScriptContext_SetupGlobalContextFromStack(&trainerBattleScriptStack);
    ScriptContext_Enable();
}

bool32 GetTrainerFlagFromScriptPointer(const u8 *data)
{
    TrainerBattleParameter *temp = (TrainerBattleParameter*)(data + TRAINERBATTLE_OPCODE_OFFSET);
    return FlagGet(GetTrainerFlagId(temp->params.opponentA));
}

bool32 GetRematchFromScriptPointer(const u8 *data)
{
#if FREE_MATCH_CALL
    return FALSE;
#else
    TrainerBattleParameter *temp = (TrainerBattleParameter*)(data + TRAINERBATTLE_OPCODE_OFFSET);
    return ShouldTryRematchBattleForTrainerId(temp->params.opponentA);
#endif
}

// Set trainer's movement type so they stop and remain facing that direction
// Note: Only for trainers who are spoken to directly
//       For trainers who spot the player this is handled by PlayerFaceApproachingTrainer
void SetTrainerFacingDirection(void)
{
    assertf(gSelectedObjectEvent != gPlayerAvatar.objectEventId, "trainer script that needs to be used from an object event was called from player")
    {
        return;
    }
    struct ObjectEvent *objectEvent = &gObjectEvents[gSelectedObjectEvent];
    SetTrainerMovementType(objectEvent, GetTrainerFacingDirectionMovementType(objectEvent->facingDirection));
}

u8 GetRivalBattleFlags(void)
{
    return TRAINER_BATTLE_PARAM.rivalBattleFlags;
}

bool8 GetTrainerFlag(void)
{
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        return GetBattlePyramidTrainerFlag(gSelectedObjectEvent);
    else if (InTrainerHill())
        return GetHillTrainerFlag(gSelectedObjectEvent);
    else
        return FlagGet(GetTrainerAFlag());
}

static void SetBattledTrainersFlags(void)
{
    if (TRAINER_BATTLE_PARAM.opponentB != 0)
        FlagSet(GetTrainerBFlag());
    FlagSet(GetTrainerAFlag());
}

static void UNUSED SetBattledTrainerFlag(void)
{
    FlagSet(GetTrainerAFlag());
}

bool8 HasTrainerBeenFought(u16 trainerId)
{
    return FlagGet(GetTrainerFlagId(trainerId));
}

void SetTrainerFlag(u16 trainerId)
{
    FlagSet(GetTrainerFlagId(trainerId));
}

void ClearTrainerFlag(u16 trainerId)
{
    FlagClear(GetTrainerFlagId(trainerId));
}

void BattleSetup_StartTrainerBattle(void)
{
    if (gNoOfApproachingTrainers == 2)
    {
        if (FollowerNPCIsBattlePartner())
            gBattleTypeFlags = (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_TRAINER);
        else
            gBattleTypeFlags = (BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_TRAINER);
    }
    else
    {
        if (FollowerNPCIsBattlePartner())
        {
            gBattleTypeFlags = (BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER);
            TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;
        }
        else
        {
            gBattleTypeFlags = (BATTLE_TYPE_TRAINER);
        }
    }

    if (gPwSubwayBattle && gPartnerTrainerId == TRAINER_PARTNER(PARTNER_BW_SUBWAY))   // Pokémon World: the Multi Train's partner
    {
        gBattleTypeFlags = (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TWO_OPPONENTS | BATTLE_TYPE_TRAINER);
        FillPartnerParty(gPartnerTrainerId);
    }

    // RIVAL_BATTLE_TUTORIAL is 3, so it includes RIVAL_BATTLE_HEAL_AFTER's bit: test for both bits,
    // or every heal-after rival battle (Unova's Bianca and Cheren) became Birch's Zigzagoon battle.
    // Only FireRed's rules have a tutorial rival battle (Oak's): anywhere else the first battle is
    // Birch's Zigzagoon, so Galar's first Hop battle (the hack's FireRed-style tutorial flag) stays
    // a plain rival battle that heals after a loss.
    if (TRAINER_BATTLE_PARAM.earlyRival && (GetRivalBattleFlags() & RIVAL_BATTLE_TUTORIAL) == RIVAL_BATTLE_TUTORIAL
     && IsFrlgRegion())
        gBattleTypeFlags |= BATTLE_TYPE_FIRST_BATTLE;

    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
    {
        VarSet(VAR_TEMP_PLAYING_PYRAMID_MUSIC, 0);
        gBattleTypeFlags |= BATTLE_TYPE_PYRAMID;

        if (gNoOfApproachingTrainers == 2)
        {
            FillFrontierTrainersParties(1);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][1]);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][2]);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_B][1]);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_B][2]);
        }
        else
        {
            FillFrontierTrainerParty(1);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][1]);
            ZeroMonData(&gParties[B_TRAINER_OPPONENT_A][2]);
        }

        MarkApproachingPyramidTrainersAsBattled();
    }
    else if (InTrainerHillChallenge())
    {
        gBattleTypeFlags |= BATTLE_TYPE_TRAINER_HILL;

        if (gNoOfApproachingTrainers == 2)
            FillHillTrainersParties();
        else
            FillHillTrainerParty();

        SetHillTrainerFlag();
    }
    else if (GetTrainerBattleType(TRAINER_BATTLE_PARAM.opponentA) == TRAINER_BATTLE_TYPE_DOUBLES)
    {
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    }
    else if (GetTrainerBattleType(TRAINER_BATTLE_PARAM.opponentA) == TRAINER_BATTLE_TYPE_TRIPLES)
    {
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRIPLE;   // Pokémon World
    }

    sNoOfPossibleTrainerRetScripts = gNoOfApproachingTrainers;
    gNoOfApproachingTrainers = 0;
    sShouldCheckTrainerBScript = FALSE;
    gWhichTrainerToFaceAfterBattle = 0;
    gMain.savedCallback = CB2_EndTrainerBattle;

    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || InTrainerHillChallenge())
        DoBattlePyramidTrainerHillBattle();
    else
        DoTrainerBattle();

    ScriptContext_Stop();
}

static void CB2_EndDebugBattle(void)
{
    if (gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER)
    {
        for (u32 i = 0; i < 3; i++)
        {
            u16 monId = gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1;
            if (monId < PARTY_SIZE)
                SavePlayerPartyMon(gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1, &gParties[B_TRAINER_PLAYER][i]);
        }
        LoadPlayerParty();
    }
    SetMainCallback2(CB2_EndTrainerBattle);
}

void BattleSetup_StartTrainerBattle_Debug(void)
{
    sNoOfPossibleTrainerRetScripts = gNoOfApproachingTrainers;
    gNoOfApproachingTrainers = 0;
    sShouldCheckTrainerBScript = FALSE;
    gWhichTrainerToFaceAfterBattle = 0;
    gMain.savedCallback = CB2_EndDebugBattle;

    CreateBattleStartTask_Debug(GetWildBattleTransition(), 0);

    ScriptContext_Stop();
}

static void SaveChangesToPlayerParty(void)
{
    u8 i = 0, j = 0;
    u8 participatedPokemon = VarGet(B_VAR_SKY_BATTLE);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if ((participatedPokemon >> i & 1) == 1)
        {
            SavePlayerPartyMon(i, &gParties[B_TRAINER_PLAYER][j]);
            j++;
        }
    }
}

static void HandleBattleVariantEndParty(void)
{
    if (B_FLAG_SKY_BATTLE == 0 || !FlagGet(B_FLAG_SKY_BATTLE))
        return;
    SaveChangesToPlayerParty();
    LoadPlayerParty();
    FlagClear(B_FLAG_SKY_BATTLE);
}

static void CB2_EndTrainerBattle(void)
{
    HandleBattleVariantEndParty();
    TryGiveUnovaChampionRibbon(TRAINER_BATTLE_PARAM.opponentA);   // Pokémon World (ribbons_unova.c)

    gIsDebugBattle = FALSE;
    if (FollowerNPCIsBattlePartner())
    {
        RestorePartyAfterFollowerNPCBattle();
        if (FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE != 0
         && (FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE == FNPC_ALWAYS
         || FlagGet(FNPC_FLAG_HEAL_AFTER_FOLLOWER_BATTLE)))
            HealPlayerParty();
    }

    if (TRAINER_BATTLE_PARAM.earlyRival)
    {
        if (IsPlayerDefeated(gBattleOutcome) == TRUE)
        {
            gSpecialVar_Result = TRUE;
            if (GetRivalBattleFlags() & RIVAL_BATTLE_HEAL_AFTER)
            {
                HealPlayerParty();
            }
            else
            {
                SetMainCallback2(CB2_WhiteOut);
                return;
            }
        }
        else
        {
            gSpecialVar_Result = FALSE;
        }
        DowngradeBadPoison();
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        SetBattledTrainerFlag();
    }
    else if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_SECRET_BASE)
    {
        DowngradeBadPoison();
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    }
    else if (IsPlayerDefeated(gBattleOutcome))
    {
        if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE || InTrainerHillChallenge() || FlagGet(B_FLAG_NO_WHITEOUT))
            SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        else
            SetMainCallback2(CB2_WhiteOut);
    }
    else
    {
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        DowngradeBadPoison();
        if (CurrentBattlePyramidLocation() == PYRAMID_LOCATION_NONE && !InTrainerHillChallenge())
        {
            RegisterTrainerInMatchCall();
            SetBattledTrainersFlags();
        }
    }
}

static void CB2_EndRematchBattle(void)
{
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_SECRET_BASE)
    {
        DowngradeBadPoison();
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    }
    else if (IsPlayerDefeated(gBattleOutcome) == TRUE)
    {
        SetMainCallback2(CB2_WhiteOut);
    }
    else
    {
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
        RegisterTrainerInMatchCall();
        SetBattledTrainersFlags();
        HandleRematchVarsOnBattleEnd();
        DowngradeBadPoison();
    }
}

void BattleSetup_StartRematchBattle(void)
{
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    if (GetTrainerBattleType(TRAINER_BATTLE_PARAM.opponentA) == TRAINER_BATTLE_TYPE_DOUBLES)
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    else if (GetTrainerBattleType(TRAINER_BATTLE_PARAM.opponentA) == TRAINER_BATTLE_TYPE_TRIPLES)
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRIPLE;
    
    gMain.savedCallback = CB2_EndRematchBattle;
    DoTrainerBattle();
    ScriptContext_Stop();
}

void ShowTrainerIntroSpeech(void)
{
    if (CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
    {
        if (gNoOfApproachingTrainers == 0 || gNoOfApproachingTrainers == 1)
            CopyPyramidTrainerSpeechBefore(LocalIdToPyramidTrainerId(gSpecialVar_LastTalked));
        else
            CopyPyramidTrainerSpeechBefore(LocalIdToPyramidTrainerId(gObjectEvents[gApproachingTrainers[gApproachingTrainerId].objectEventId].localId));

        ShowFieldMessageFromBuffer();
    }
    else if (InTrainerHillChallenge())
    {
        if (gNoOfApproachingTrainers == 0 || gNoOfApproachingTrainers == 1)
            CopyTrainerHillTrainerText(TRAINER_HILL_TEXT_INTRO, LocalIdToHillTrainerId(gSpecialVar_LastTalked));
        else
            CopyTrainerHillTrainerText(TRAINER_HILL_TEXT_INTRO, LocalIdToHillTrainerId(gObjectEvents[gApproachingTrainers[gApproachingTrainerId].objectEventId].localId));

        ShowFieldMessageFromBuffer();
    }
    else
    {
        ShowFieldMessage(GetIntroSpeechOfApproachingTrainer());
    }
}

const u8 *BattleSetup_GetScriptAddrAfterBattle(void)
{
    if (sTrainerBattleEndScript != NULL)
        return sTrainerBattleEndScript;
    else
        return EventScript_TestSignpostMsg;
}

const u8 *BattleSetup_GetTrainerPostBattleScript(void)
{
    if (sShouldCheckTrainerBScript)
    {
        sShouldCheckTrainerBScript = FALSE;
        if (TRAINER_BATTLE_PARAM.battleScriptRetAddrB != NULL)
        {
            gWhichTrainerToFaceAfterBattle = 1;
            return TRAINER_BATTLE_PARAM.battleScriptRetAddrB;
        }
    }
    else
    {
        if (TRAINER_BATTLE_PARAM.battleScriptRetAddrA != NULL)
        {
            gWhichTrainerToFaceAfterBattle = 0;
            return TRAINER_BATTLE_PARAM.battleScriptRetAddrA;
        }
    }

    return EventScript_TryGetTrainerScript;
}

void ShowTrainerCantBattleSpeech(void)
{
    ShowFieldMessage(GetTrainerCantBattleSpeech());
}

// Pokémon World: Unova's trainers keep the index of Pokémon Black's eye-contact theme in encounterMusic
u16 GetUnovaTrainerEyeMusic(u16 trainerId)
{
    static const u16 sBwEyeMusic[] = {MUS_BW_EYE_01, MUS_BW_EYE_02, MUS_BW_EYE_03, MUS_BW_EYE_04, MUS_BW_EYE_05,
        MUS_BW_EYE_06, MUS_BW_EYE_07, MUS_BW_EYE_08, MUS_BW_EYE_09, MUS_BW_EYE_10, MUS_BW_EYE_11, MUS_BW_EYE_12,
        MUS_BW_EYE_13, MUS_BW_EYE_PLASMA};
    u32 style = GetTrainerEncounterMusicId(trainerId);
    return style < ARRAY_COUNT(sBwEyeMusic) ? sBwEyeMusic[style] : MUS_BW_EYE_01;
}

void PlayTrainerEncounterMusic(void)
{
    u16 trainerId;
    u16 music;

    if (gApproachingTrainerId == 0)
        trainerId = TRAINER_BATTLE_PARAM.opponentA;
    else
        trainerId = TRAINER_BATTLE_PARAM.opponentB;

    enum TrainerApproachMusic musicStyle = GetTrainerEncounterMusicId(trainerId);
    music = gTrainerApproachMusicStyles[musicStyle];
    if ((trainerId >= UNOVA_TRAINERS_START && trainerId <= UNOVA_TRAINERS_END)
     || (trainerId >= UNOVA2_TRAINERS_START && trainerId <= UNOVA2_TRAINERS_END))
        music = GetUnovaTrainerEyeMusic(trainerId);
    // Pokémon World: Sinnoh's villains (marked with Aqua's style) get Team Galactic's encounter theme.
    if (musicStyle == TRAINER_ENCOUNTER_MUSIC_AQUA && GetCurrentRegion() == REGION_SINNOH)
        music = MUS_DPP_ENCOUNTER_GALACTIC;
    PlayNewMapMusic(music);

}

static const u8 *ReturnEmptyStringIfNull(const u8 *string)
{
    if (string == NULL)
        return gText_EmptyString2;
    else
        return string;
}

static const u8 *GetIntroSpeechOfApproachingTrainer(void)
{
    if (gApproachingTrainerId == 0)
    {
        if (OW_NAME_BOX_NPC_TRAINER)
            gSpeakerName = GetTrainerNameFromId(TRAINER_BATTLE_PARAM.opponentA);

        return PW_FieldTextOverride(ReturnEmptyStringIfNull(TRAINER_BATTLE_PARAM.introTextA));   // Pokémon World (src/pw_met.c)
    }
    else
    {
        if (OW_NAME_BOX_NPC_TRAINER)
            gSpeakerName = GetTrainerNameFromId(TRAINER_BATTLE_PARAM.opponentB);

        return ReturnEmptyStringIfNull(TRAINER_BATTLE_PARAM.introTextB);
    }
}

const u8 *GetTrainerALoseText(void)
{
    const u8 *string;

    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_SECRET_BASE)
        string = GetSecretBaseTrainerLoseText();
    else
        string = PW_FieldTextOverride(TRAINER_BATTLE_PARAM.defeatTextA);   // Pokémon World: a visitor's version (src/pw_met.c)

    StringExpandPlaceholders(gStringVar4, ReturnEmptyStringIfNull(string));
    return gStringVar4;
}

const u8 *GetTrainerBLoseText(void)
{
    StringExpandPlaceholders(gStringVar4, ReturnEmptyStringIfNull(TRAINER_BATTLE_PARAM.defeatTextB));
    return gStringVar4;
}

const u8 *GetTrainerWonSpeech(void)
{
    StringExpandPlaceholders(gStringVar4, ReturnEmptyStringIfNull(TRAINER_BATTLE_PARAM.victoryText));
    return gStringVar4;
}

static const u8 *GetTrainerCantBattleSpeech(void)
{
    return ReturnEmptyStringIfNull(TRAINER_BATTLE_PARAM.cannotBattleText);
}

s32 FirstBattleTrainerIdToRematchTableId(const struct RematchTrainer *table, u16 trainerId)
{
    s32 i;

    for (i = 0; i < REMATCH_TABLE_ENTRIES; i++)
    {
        if (table[i].trainerIds[0] == trainerId)
            return i;
    }

    return -1;
}

s32 TrainerIdToRematchTableId(const struct RematchTrainer *table, u16 trainerId)
{
    s32 i, j;

    for (i = 0; i < REMATCH_TABLE_ENTRIES; i++)
    {
        for (j = 0; j < REMATCHES_COUNT; j++)
        {
            if (table[i].trainerIds[j] == 0) break; // one line required to match -g
            if (table[i].trainerIds[j] == trainerId)
                return i;
        }
    }

    return -1;
}

// Returns TRUE if the given trainer (by their entry in the rematch table) is not allowed to have rematches.
// This applies to the Elite Four and Victory Road Wally (if he's not been defeated yet)
static inline bool32 IsRematchForbidden(s32 rematchTableId)
{
    if (rematchTableId >= REMATCH_ELITE_FOUR_ENTRIES)
        return TRUE;
    else if (rematchTableId == REMATCH_WALLY_VR)
        return !FlagGet(FLAG_DEFEATED_WALLY_VICTORY_ROAD);
    else
        return FALSE;
}

static void SetRematchIdForTrainer(const struct RematchTrainer *table, u32 tableId)
{
#if FREE_MATCH_CALL == FALSE
    s32 i;

    for (i = 1; i < REMATCHES_COUNT; i++)
    {
        u16 trainerId = table[tableId].trainerIds[i];

        if (trainerId == 0)
            break;
        if (!HasTrainerBeenFought(trainerId))
            break;
    }

    gSaveBlock1Ptr->trainerRematches[tableId] = i;
#endif //FREE_MATCH_CALL
}

static inline bool32 DoesCurrentMapMatchRematchTrainerMap(s32 i, const struct RematchTrainer *table, u16 mapGroup, u16 mapNum)
{
    return table[i].mapGroup == mapGroup && table[i].mapNum == mapNum;
}

bool32 TrainerIsMatchCallRegistered(s32 i)
{
    return FlagGet(TRAINER_REGISTERED_FLAGS_START + i);
}

#if FREE_MATCH_CALL == FALSE
static bool32 UpdateRandomTrainerRematches(const struct RematchTrainer *table, u16 mapGroup, u16 mapNum)
{
    s32 i;

    if (CheckBagHasItem(ITEM_VS_SEEKER, 1) && I_VS_SEEKER_CHARGING != 0)
        return FALSE;

    for (i = 0; i < REMATCH_SPECIAL_TRAINER_START; i++)
    {
        if (!DoesCurrentMapMatchRematchTrainerMap(i,table,mapGroup,mapNum) || IsRematchForbidden(i))
            continue; // Only check permitted trainers within the current map.

        if (gSaveBlock1Ptr->trainerRematches[i] != 0)
        {
            // Trainer already wants a rematch. Don't bother updating it.
            return TRUE;
        }
        else if (TrainerIsMatchCallRegistered(i) && ((Random() % 100) <= 30))
            // 31% chance of getting a rematch.
        {
            SetRematchIdForTrainer(table, i);
            return TRUE;
        }
    }

    return FALSE;
}
#endif //FREE_MATCH_CALL

void UpdateRematchIfDefeated(s32 rematchTableId)
{
    if (HasTrainerBeenFought(gRematchTable[rematchTableId].trainerIds[0]) == TRUE)
        SetRematchIdForTrainer(gRematchTable, rematchTableId);
}

static bool8 IsFirstTrainerIdReadyForRematch(const struct RematchTrainer *table, u16 firstBattleTrainerId)
{
    s32 tableId = FirstBattleTrainerIdToRematchTableId(table, firstBattleTrainerId);

    if (tableId == -1)
        return FALSE;
    if (tableId >= MAX_REMATCH_ENTRIES)
        return FALSE;
#if FREE_MATCH_CALL == FALSE
    if (gSaveBlock1Ptr->trainerRematches[tableId] == 0)
        return FALSE;
#endif //FREE_MATCH_CALL

    return TRUE;
}

static bool8 IsTrainerReadyForRematch_(const struct RematchTrainer *table, u16 trainerId)
{
    s32 tableId = TrainerIdToRematchTableId(table, trainerId);

    if (tableId == -1)
        return FALSE;
    if (tableId >= MAX_REMATCH_ENTRIES)
        return FALSE;
#if FREE_MATCH_CALL == FALSE
    if (gSaveBlock1Ptr->trainerRematches[tableId] == 0)
        return FALSE;
#endif //FREE_MATCH_CALL

    return TRUE;
}

u16 GetRematchTrainerIdFromTable(const struct RematchTrainer *table, u16 firstBattleTrainerId)
{
    const struct RematchTrainer *trainerEntry;
    s32 i;
    s32 tableId = FirstBattleTrainerIdToRematchTableId(table, firstBattleTrainerId);

    if (tableId == -1)
        return FALSE;

    trainerEntry = &table[tableId];
    for (i = 1; i < REMATCHES_COUNT; i++)
    {
        if (trainerEntry->trainerIds[i] == 0) // previous entry was this trainer's last one
            return trainerEntry->trainerIds[i - 1];
        if (!HasTrainerBeenFought(trainerEntry->trainerIds[i]))
            return trainerEntry->trainerIds[i];
    }

    return trainerEntry->trainerIds[REMATCHES_COUNT - 1]; // already beaten at max stage
}

static u16 GetLastBeatenRematchTrainerIdFromTable(const struct RematchTrainer *table, u16 firstBattleTrainerId)
{
    const struct RematchTrainer *trainerEntry;
    s32 i;
    s32 tableId = FirstBattleTrainerIdToRematchTableId(table, firstBattleTrainerId);

    if (tableId == -1)
        return FALSE;

    trainerEntry = &table[tableId];
    for (i = 1; i < REMATCHES_COUNT; i++)
    {
        if (trainerEntry->trainerIds[i] == 0) // previous entry was this trainer's last one
            return trainerEntry->trainerIds[i - 1];
        if (!HasTrainerBeenFought(trainerEntry->trainerIds[i]))
            return trainerEntry->trainerIds[i - 1];
    }

    return trainerEntry->trainerIds[REMATCHES_COUNT - 1]; // already beaten at max stage
}

static void ClearTrainerWantRematchState(const struct RematchTrainer *table, u16 firstBattleTrainerId)
{
#if FREE_MATCH_CALL == FALSE
    s32 tableId = TrainerIdToRematchTableId(table, firstBattleTrainerId);

    if (tableId != -1)
        gSaveBlock1Ptr->trainerRematches[tableId] = 0;
#endif //FREE_MATCH_CALL
}

void ClearCurrentTrainerWantRematchVsSeeker(void)
{
#if FREE_MATCH_CALL == FALSE
    if ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) && FlagGet(I_VS_SEEKER_CHARGING) && (I_VS_SEEKER_CHARGING != 0))
    {
        for (u32 i = 0; i < REMATCH_TABLE_ENTRIES; i++)
        {
            if (gSaveBlock1Ptr->trainerRematches[i] == TRAINER_BATTLE_PARAM.opponentA)
                gSaveBlock1Ptr->trainerRematches[i] = 0;
        }
    }
#endif //FREE_MATCH_CALL
}

static u32 GetTrainerMatchCallFlag(u32 trainerId)
{
    s32 i;

    for (i = 0; i < REMATCH_TABLE_ENTRIES; i++)
    {
        if (gRematchTable[i].trainerIds[0] == trainerId)
            return TRAINER_REGISTERED_FLAGS_START + i;
    }

    return 0xFFFF;
}

static void RegisterTrainerInMatchCall(void)
{
    if (FlagGet(FLAG_HAS_MATCH_CALL))
    {
        u32 matchCallFlagId = GetTrainerMatchCallFlag(TRAINER_BATTLE_PARAM.opponentA);
        if (matchCallFlagId != 0xFFFF)
            FlagSet(matchCallFlagId);
    }
}

static bool8 WasSecondRematchWon(const struct RematchTrainer *table, u16 firstBattleTrainerId)
{
    s32 tableId = FirstBattleTrainerIdToRematchTableId(table, firstBattleTrainerId);

    if (tableId == -1)
        return FALSE;
    if (!HasTrainerBeenFought(table[tableId].trainerIds[1]))
        return FALSE;
#if FREE_MATCH_CALL == FALSE
    if (I_VS_SEEKER_CHARGING)
    {
        if (gSaveBlock1Ptr->trainerRematches[tableId] == 0)
            return FALSE;
    }
#endif
    return TRUE;
}

#if FREE_MATCH_CALL == FALSE
static bool32 HasEnoughBadgesForRematch(void)
{
    s32 i, count;

    for (count = 0, i = 0; i < ARRAY_COUNT(gBadgeFlags); i++)
    {
        if (FlagGet(gBadgeFlags[i]) == TRUE)
        {
            if (++count >= OW_REMATCH_BADGE_COUNT)
                return TRUE;
        }
    }

    return FALSE;
}
#endif //FREE_MATCH_CALL

#define STEP_COUNTER_MAX 255

void IncrementRematchStepCounter(void)
{
#if FREE_MATCH_CALL == FALSE
    if (!HasEnoughBadgesForRematch())
        return;

    if (IsVsSeekerEnabled())
        return;

    if (gSaveBlock1Ptr->trainerRematchStepCounter >= STEP_COUNTER_MAX)
        gSaveBlock1Ptr->trainerRematchStepCounter = STEP_COUNTER_MAX;
    else
        gSaveBlock1Ptr->trainerRematchStepCounter++;
#endif //FREE_MATCH_CALL
}

#if FREE_MATCH_CALL == FALSE
static bool32 IsRematchStepCounterMaxed(void)
{
    if (HasEnoughBadgesForRematch() && gSaveBlock1Ptr->trainerRematchStepCounter >= STEP_COUNTER_MAX)
        return TRUE;
    else
        return FALSE;
}

void TryUpdateRandomTrainerRematches(u16 mapGroup, u16 mapNum)
{
    if (IsRematchStepCounterMaxed() && UpdateRandomTrainerRematches(gRematchTable, mapGroup, mapNum) == TRUE)
        gSaveBlock1Ptr->trainerRematchStepCounter = 0;
}
#endif //FREE_MATCH_CALL

#if FREE_MATCH_CALL == FALSE
static u16 GetRematchTrainerId(u16 trainerId)
{
    if (FlagGet(I_VS_SEEKER_CHARGING) && (I_VS_SEEKER_CHARGING != 0))
        return GetRematchTrainerIdVSSeeker(trainerId);
    else
        return GetRematchTrainerIdFromTable(gRematchTable, trainerId);
}
#endif //FREE_MATCH_CALL

u16 GetLastBeatenRematchTrainerId(u16 trainerId)
{
    return GetLastBeatenRematchTrainerIdFromTable(gRematchTable, trainerId);
}

bool8 ShouldTryRematchBattle(void)
{
    return ShouldTryRematchBattleForTrainerId(TRAINER_BATTLE_PARAM.opponentA);
}

bool8 ShouldTryRematchBattleForTrainerId(u16 trainerId)
{
    if (IsFirstTrainerIdReadyForRematch(gRematchTable, trainerId))
        return TRUE;

    return WasSecondRematchWon(gRematchTable, trainerId);
}

bool8 IsTrainerReadyForRematch(void)
{
    return IsTrainerReadyForRematch_(gRematchTable, TRAINER_BATTLE_PARAM.opponentA);
}

static void HandleRematchVarsOnBattleEnd(void)
{
    if ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) && (I_VS_SEEKER_CHARGING != 0))
        ClearRematchMovementByTrainerId();

    ClearTrainerWantRematchState(gRematchTable, TRAINER_BATTLE_PARAM.opponentA);
    SetBattledTrainersFlags();
}

void ShouldTryGetTrainerScript(void)
{
    if (sNoOfPossibleTrainerRetScripts > 1)
    {
        sNoOfPossibleTrainerRetScripts = 0;
        sShouldCheckTrainerBScript = TRUE;
        gSpecialVar_Result = TRUE;
    }
    else
    {
        sShouldCheckTrainerBScript = FALSE;
        gSpecialVar_Result = FALSE;
    }
}

u16 CountMaxPossibleRematch(u16 trainerId)
{
    for (u32 i = 1; i < REMATCHES_COUNT; i++)
    {
        if (gRematchTable[trainerId].trainerIds[i] == 0)
            return i;
    }
    return REMATCHES_COUNT - 1;
}

u16 CountBattledRematchTeams(u16 trainerId)
{
    if (HasTrainerBeenFought(gRematchTable[trainerId].trainerIds[0]) != TRUE)
        return 0;

    for (u32 i = 1; i < REMATCHES_COUNT; i++)
    {
        if (gRematchTable[trainerId].trainerIds[i] == 0)
            return i;
        if (!HasTrainerBeenFought(gRematchTable[trainerId].trainerIds[i]))
            return i;
    }

    return REMATCHES_COUNT - 1;
}

void SetMultiTrainerBattle(struct ScriptContext *ctx)
{
    InitTrainerBattleParameter();

    TRAINER_BATTLE_PARAM.opponentA = ScriptReadHalfword(ctx);
    TRAINER_BATTLE_PARAM.defeatTextA = (u8*)ScriptReadWord(ctx);
    TRAINER_BATTLE_PARAM.opponentB = ScriptReadHalfword(ctx);
    TRAINER_BATTLE_PARAM.defeatTextB = (u8*)ScriptReadWord(ctx);
    gPartnerTrainerId = TRAINER_PARTNER(ScriptReadHalfword(ctx));
};

static u16 sPwCurrentTrainerId = TRAINER_NONE;   // Pokémon World: the trainer whose party is being built

void CreateNPCTrainerPartyFromTrainer(struct Pokemon *party, const struct Trainer *trainer)
{
    s32 i;
    u8 monsCount;

    ZeroPartyMons(party);

    monsCount = trainer->partySize;
    if (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS && (B_MULTI_HALF_TEAMS || trainer->multiTeamSize == MULTI_TEAM_SIZE_HALF))
    {
        if (monsCount > PARTY_SIZE / 2)
            monsCount = PARTY_SIZE / 2;
    }

    u32 monIndices[monsCount];
    struct TrainerGenerator *trainerGen = AllocZeroed(sizeof(struct TrainerGenerator));
    MakeTrainerGenerator(trainerGen, trainer);
    DoTrainerPartyPool(trainer, monIndices, monsCount, gBattleTypeFlags);

    for (i = 0; i < monsCount; i++)
    {
        u32 monIndex = monIndices[i];
        GenerateMonFromTrainerMon(&party[i], &trainer->party[monIndex], trainerGen);
    }
    Free(trainerGen);
    PW_FrontierTeam(sPwCurrentTrainerId, party, monsCount);                                    // Pokémon World: the Pokémon Giovanni was given
    PW_MirorBTeam(sPwCurrentTrainerId, party, monsCount);                                      // Pokémon World: Miror B.'s Shadow Pokémon
    PW_SwapBlueStarter(sPwCurrentTrainerId, trainer, party, monsCount);                         // Pokémon World: Blue's starter
    PW_ScaleRivalParty(sPwCurrentTrainerId, party, monsCount, trainer, monIndices);   // Pokémon World: a visitor's rival
    PW_StoryScaleParty(sPwCurrentTrainerId, party, monsCount);                         // the Paldea story's level bands
    if (!PW_WorldsTeam(sPwCurrentTrainerId, party, monsCount))                         // the World Championships' entrants have their own
        PW_ApplyTrainerGimmicks(sPwCurrentTrainerId, party, monsCount, trainer);           // Mega, Z-Moves, Gigantamax
}

static void CreateNPCTrainerParty(struct Pokemon *party, u16 trainerNum)
{
    trainerNum = PW_GetVisitorGymTeam(trainerNum);   // Pokémon World: a Gym Leader's rematch team for a player from elsewhere
    sPwCurrentTrainerId = trainerNum;   // Pokémon World: for PW_ScaleRivalParty
    if (!GetTrainerStructFromId(trainerNum)->overrideTrainer)
    {
        CreateNPCTrainerPartyFromTrainer(party, GetTrainerStructFromId(trainerNum));
        sPwCurrentTrainerId = TRAINER_NONE;
        return;
    }

    struct Trainer tempTrainer;
    memcpy(&tempTrainer, GetTrainerStructFromId(trainerNum), sizeof(struct Trainer));
    const struct Trainer *origTrainer = GetTrainerStructFromId(tempTrainer.overrideTrainer);

    tempTrainer.party = origTrainer->party;

    tempTrainer.poolSize = origTrainer->poolSize;
    if (tempTrainer.partySize == 0)
        tempTrainer.partySize = origTrainer->partySize;
    CreateNPCTrainerPartyFromTrainer(party, (const struct Trainer *)(&tempTrainer));
    sPwCurrentTrainerId = TRAINER_NONE;
}

void CreateTrainerPartyForPlayer(void)
{
    Script_RequestEffects(SCREFF_V1);

    gPartnerTrainerId = gSpecialVar_0x8004;
    CreateNPCTrainerPartyFromTrainer(gParties[B_TRAINER_PLAYER], GetTrainerStructFromId(gSpecialVar_0x8004));
}
