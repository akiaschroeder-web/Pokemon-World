// Pokémon World: the Shadow Pokémon story (data/scripts/pw_shadow.inc; its text is pw_shadow_text.inc, made by
// tools/pokemon_world/shadow_script). Emma and Mable at One Island's Pokémon Center, Mable's board of
// Investigation Hot Spots (ten per region, the 10th the Boss Encounter), and each mission's people and battles.
#include "global.h"
#include "battle.h"
#include "battle_gimmick.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "event_data.h"
#include "follower_npc.h"
#include "field_weather.h"
#include "fieldmap.h"
#include "kanto_time_skip.h"
#include "event_object_movement.h"
#include "overworld.h"
#include "palette.h"
#include "constants/rgb.h"
#include "pokemon.h"
#include "pokedex.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "constants/battle_partner.h"
#include "constants/maps.h"
#include "constants/species.h"
#include "item.h"
#include "list_menu.h"
#include "malloc.h"
#include "menu.h"
#include "pokemon_world.h"
#include "pw_frontier.h"
#include "script_menu.h"
#include "shadow_pokemon.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/battle_frontier.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/opponents.h"
#include "constants/pw_shadow.h"
#include "constants/pw_story.h"
#include "constants/vars.h"

// the text (data/scripts/pw_shadow_text.inc)
extern const u8 PW_Text_ShadowK1_WesSpot[];
extern const u8 PW_Text_ShadowK1_MichaelSpot[];
extern const u8 PW_Text_ShadowK1_WesCatch[];
extern const u8 PW_Text_ShadowK1_MichaelCatch[];
extern const u8 PW_Text_ShadowK1_GotSnagArm[];
extern const u8 PW_Text_ShadowK1_WesExplain[];
extern const u8 PW_Text_ShadowK1_MichaelExplain[];
extern const u8 PW_Text_ShadowK1_WesHave[];
extern const u8 PW_Text_ShadowK1_MichaelHave[];
extern const u8 PW_Text_ShadowK1_WesGood[];
extern const u8 PW_Text_ShadowK1_MichaelGood[];

// ---------------------------------------------------------------------------------------------
// The missions

struct ShadowMission
{
    const u8 *place;
    const u8 *what;     // the case, for the board's panel (lines of at most ~22 characters)
    const u8 *meet;     // where Emma waits
    u16 bp;
    u16 item;
    u8 count;
    bool8 built;        // in the game yet (the rest show "No leads yet")
};

static bool32 IsClosed(u32 mission);

// The missions after Kanto's are generated (tools/pokemon_world/shadow_missions -> src/data/pw_shadow_gen.h):
// who shows when (a FLAG_SHADOW_GEN_VIS_START flag each) and the scenes that wait on a map for a step
enum { GEN_VIS_RANGE, GEN_VIS_MEET, GEN_VIS_WAITING, GEN_TRIG };
struct ShadowGenVis
{
    u8 kind;
    u8 mission;
    u16 lo, hi;     // GEN_VIS_RANGE / GEN_TRIG: the steps it shows (fires) in; hi 0xFFFF = to the end
};
struct ShadowGenFrame
{
    u8 mission;
    u8 step;
    u8 mapGroup, mapNum;
    const u8 *script;
};
#include "data/pw_shadow_gen.h"
u16 PW_ShadowVesperLati(void);

static const struct ShadowMission sMissions[SHADOW_REGIONS][SHADOW_MISSIONS] =
{
    [SHADOW_REGION_KANTO] =
    {
        {COMPOUND_STRING("Three Island"), COMPOUND_STRING("Strange Pokémon near\nthe island. Probably\nnothing."),
         COMPOUND_STRING("North of town"), 5, ITEM_SHADOW_BALL, 3, TRUE},
        {COMPOUND_STRING("Two Island"), COMPOUND_STRING("Kids were given free\nPokémon, and they've\nturned mean."),
         COMPOUND_STRING("Lostelle's house"), 8, ITEM_SOOTHE_BELL, 1, TRUE},
        {COMPOUND_STRING("Four Island"), COMPOUND_STRING("Shadow Pokémon among\nIcefall Cave's wild\nPokémon."),
         COMPOUND_STRING("Lorelei's house"), 10, ITEM_NEVER_MELT_ICE, 1, TRUE},
        {COMPOUND_STRING("Five Island"), COMPOUND_STRING("The old Rocket\nWarehouse has its\nlights on again."),
         COMPOUND_STRING("Five Isle Meadow"), 12, ITEM_MAX_REVIVE, 2, TRUE},
        {COMPOUND_STRING("Celadon City"), COMPOUND_STRING("The Game Corner's\nhideout has been\nreopened."),
         COMPOUND_STRING("The Game Corner"), 15, ITEM_AMULET_COIN, 1, TRUE},
        {COMPOUND_STRING("Lavender Town"), COMPOUND_STRING("Something dark is\nstirring around\nLavender."),
         COMPOUND_STRING("Lavender Town"), 15, ITEM_CLEANSE_TAG, 1, TRUE},
        {COMPOUND_STRING("Fuchsia City"), COMPOUND_STRING("Pokémon are vanishing\nfrom the Safari Zone."),
         COMPOUND_STRING("Safari Zone gate"), 18, ITEM_ABILITY_CAPSULE, 1, TRUE},
        {COMPOUND_STRING("Saffron City"), COMPOUND_STRING("Someone is moving\nShadow Pokémon\nthrough Saffron."),
         COMPOUND_STRING("Saffron City"), 20, ITEM_ABILITY_PATCH, 1, TRUE},
        {COMPOUND_STRING("Cinnabar Island"), COMPOUND_STRING("Revived fossils are\nbeing made into\nShadow Pokémon."),
         COMPOUND_STRING("Cinnabar Island"), 25, ITEM_GOLD_BOTTLE_CAP, 1, TRUE},
        {COMPOUND_STRING("Pallet Town"), COMPOUND_STRING("Cipher is going\nafter Professor Oak."),
         COMPOUND_STRING("Route 1"), 50, ITEM_MASTER_BALL, 1, TRUE},
    },
    PW_SHADOW_GEN_MISSIONS
};

// a second reward item (VAR_0x8006 / 0x8007 after PW_ShadowRewardExtra)
static const struct { u8 mission; u16 item; u8 count; } sExtraRewards[] =
{
    {SHADOW_J3, ITEM_SHINY_STONE, 1},
    {SHADOW_J7, ITEM_FULL_RESTORE, 3},
    {SHADOW_J8, ITEM_ABILITY_PATCH, 1},
    {SHADOW_H2, ITEM_STAR_PIECE, 1},
    {SHADOW_H3, ITEM_PP_UP, 2},
    {SHADOW_H4, ITEM_CLEANSE_TAG, 1},
    {SHADOW_H5, ITEM_DUSK_STONE, 1},
    {SHADOW_H6, ITEM_CHARCOAL, 1},
    {SHADOW_H8, ITEM_HEAT_ROCK, 1},
    {SHADOW_H8, ITEM_ICY_ROCK, 1},
    {SHADOW_H9, ITEM_ABILITY_PATCH, 1},
    {SHADOW_S2, ITEM_STAR_PIECE, 1},
    {SHADOW_S5, ITEM_IRON_BALL, 1},
    {SHADOW_S6, ITEM_ELECTIRIZER, 1},
    {SHADOW_S8, ITEM_ABILITY_PATCH, 1},
    {SHADOW_U3, ITEM_DUSK_STONE, 1},
    {SHADOW_U6, ITEM_DRAGON_SCALE, 1},
    {SHADOW_U7, ITEM_REAPER_CLOTH, 1},
    {SHADOW_U8, ITEM_SHOCK_DRIVE, 1},
    {SHADOW_U8, ITEM_BURN_DRIVE, 1},
    {SHADOW_U8, ITEM_CHILL_DRIVE, 1},
};

static const u8 *const sRegionNames[SHADOW_REGIONS] =
{
    COMPOUND_STRING("Kanto"), COMPOUND_STRING("Johto"), COMPOUND_STRING("Hoenn"), COMPOUND_STRING("Sinnoh"),
    COMPOUND_STRING("Unova"), COMPOUND_STRING("Kalos"), COMPOUND_STRING("Alola"), COMPOUND_STRING("Galar"),
};

// Champion of the region (Kanto: FireRed's League or Johto's, which is at Indigo Plateau too)
static bool32 IsRegionOpen(u32 region)
{
    switch (region)
    {
    case SHADOW_REGION_KANTO:  return PW_IsRegionClear(REGION_KANTO) || PW_IsRegionClear(REGION_JOHTO);
    case SHADOW_REGION_JOHTO:  return PW_IsRegionClear(REGION_JOHTO);
    case SHADOW_REGION_HOENN:  return VarGet(VAR_PW_DELTA_EPISODE) >= DELTA_DONE;   // after the Delta Episode
    case SHADOW_REGION_SINNOH: return PW_IsRegionClear(REGION_SINNOH);
    case SHADOW_REGION_KALOS:  return FlagGet(FLAG_KALOS_LEAGUE_DONE);
    case SHADOW_REGION_ALOLA:  return VarGet(VAR_PW_ALOLA) >= ALOLA_CHAMPION;
    // Galar's League, the Isle of Armor and the Crown Tundra
    case SHADOW_REGION_GALAR:  return PW_IsRegionClear(REGION_GALAR) && FlagGet(FLAG_SWSH_0426) && FlagGet(FLAG_SWSH_15ED);
    // later Unova's League, the Paldea story and Geeta's League
    case SHADOW_REGION_UNOVA:  return FlagGet(FLAG_PW_UNOVA2_CLEAR) && FlagGet(FLAG_PW_PALDEA_DONE)
                                   && FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE);
    default:                   return FALSE;
    }
}

static bool32 IsClosed(u32 mission)
{
    return FlagGet(FLAG_SHADOW_REWARD_START + mission);
}

// Its own prerequisites (the region being open aside)
static bool32 PrerequisitesDone(u32 mission)
{
    u32 region = mission / 16, n = mission % 16 + 1, i;

    if (!FlagGet(FLAG_SHADOW_INTRO_DONE))
        return FALSE;
    if (n == SHADOW_MISSIONS)   // the Boss Encounter: after the other nine
    {
        for (i = 0; i < SHADOW_MISSIONS - 1; i++)
            if (!IsClosed(region * 16 + i))
                return FALSE;
        return TRUE;
    }
    switch (mission)
    {
    case SHADOW_K1:
        return VarGet(VAR_MAP_SCENE_THREE_ISLAND) >= 4;     // the bikers driven out
    case SHADOW_K2:
        return FlagGet(FLAG_RESCUED_LOSTELLE);
    case SHADOW_K3:
        return VarGet(VAR_MAP_SCENE_ICEFALL_CAVE_BACK) >= 1;   // Lorelei's Icefall Cave scene
    case SHADOW_K4:
        return FlagGet(FLAG_DEFEATED_ROCKETS_IN_WAREHOUSE);
    case SHADOW_K5:
        return IsClosed(SHADOW_K4);                          // the manifest pointed to Celadon
    case SHADOW_K6:
        return KantoTimeSkip_IsActive() || FlagGet(FLAG_RESCUED_MR_FUJI);
    case SHADOW_K8:
        return !KantoTimeSkip_IsActive() || FlagGet(FLAG_RETURNED_MACHINE_PART);   // the Magnet Train running
    }
    if (region != SHADOW_REGION_KANTO)
        return GenPrerequisites(mission);
    return TRUE;
}

static u32 GetMissionState(u32 mission)
{
    u32 region = mission / 16, n = mission % 16;
    u32 active = VarGet(VAR_PW_SHADOW_MISSION);

    if (region >= SHADOW_REGIONS || n >= SHADOW_MISSIONS)
        return SHADOW_STATE_NO_LEADS;
    if (FlagGet(FLAG_SHADOW_DONE_START + mission))
        return IsClosed(mission) ? SHADOW_STATE_CLOSED : SHADOW_STATE_DONE;
    if (active == mission + 1)
        return SHADOW_STATE_ACTIVE;
    // Kanto's first mission is open before Kanto is (a Kanto start meets Emma before the League)
    if (!IsRegionOpen(region) && mission != SHADOW_K1)
        return SHADOW_STATE_LOCKED;
    if (!sMissions[region][n].built || !PrerequisitesDone(mission))
        return SHADOW_STATE_NO_LEADS;
    if (active != 0)
        return SHADOW_STATE_BUSY;
    return SHADOW_STATE_OPEN;
}

// specialvar: VAR_0x8004 = the mission
u16 PW_ShadowMissionState(void)
{
    return GetMissionState(gSpecialVar_0x8004);
}

static bool32 IsIntroAvailable(void)
{
    return VarGet(VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F) >= 1;   // after meeting Celio
}

static bool8 PW_ShadowVisFlagKanto(u16 id);

bool8 PW_ShadowVisFlag(u16 id)
{
    if (FlagGet(FLAG_PWFR_FINISHED) && (id == FLAG_SHADOW_VIS_PC_EMMA || id == FLAG_SHADOW_VIS_PC_MABLE || id == FLAG_SHADOW_VIS_PC_LOOKER))
        return FALSE;   // the Frontier's won: they're there to stay (src/pw_frontier.c)
    switch (id)
    {
    case FLAG_SHADOW_VIS_PC_EMMA:
        return !(IsIntroAvailable() && !FlagGet(FLAG_SHADOW_INTRO_DONE));
    case FLAG_SHADOW_VIS_PC_MABLE:
        return !IsIntroAvailable();
    case FLAG_SHADOW_VIS_PC_COLRESS:
        return !FlagGet(FLAG_PW_SHADOW_UNOVA_DONE);
    case FLAG_SHADOW_VIS_PC_LOOKER:
        return !(FlagGet(FLAG_PW_SHADOW_UNOVA_DONE) && FlagGet(FLAG_PW_SHADOW_SINNOH_DONE));
    case FLAG_SHADOW_VIS_K1_EMMA:
    {
        u32 state = GetMissionState(SHADOW_K1);
        return !((state == SHADOW_STATE_OPEN || state == SHADOW_STATE_BUSY || state == SHADOW_STATE_ACTIVE)
                 && !FlagGet(FLAG_SHADOW_K1_AMBUSH) && !PlayerHasFollowerNPC());
    }
    case FLAG_SHADOW_TRIG_K1_AMBUSH:
        return VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_K1 + 1 && !FlagGet(FLAG_SHADOW_K1_AMBUSH)
            && PlayerHasFollowerNPC();
    }
    return PW_ShadowVisFlagKanto(id);    // FLAG_SHADOW_VIS_SCENE and the rest: hidden
}

// a generated mission's person ("hidden" unless...) or trigger ("fires" if...)
bool8 PW_ShadowGenVisFlag(u16 id)
{
    const struct ShadowGenVis *v;
    u32 state, step = VarGet(VAR_PW_SHADOW_STEP);
    bool32 shown;

    if (id == FLAG_SHADOW_VIS_GALAR_ZERAORA)    // it comes back to the plant (not while the player still stands there)
        return !(FlagGet(FLAG_PW_SHADOW_GALAR_DONE) && !FlagGet(FLAG_PW_SHADOW_GALAR_ZERAORA) && !FlagGet(FLAG_TEMP_1E));
    if (id - FLAG_SHADOW_GEN_VIS_START >= ARRAY_COUNT(sGenVis))
        return TRUE;
    v = &sGenVis[id - FLAG_SHADOW_GEN_VIS_START];
    state = GetMissionState(v->mission);
    // a Hoenn mission's people: the rival (OBJ_EVENT_GFX_VAR_E) is May, or Brendan if the player is May
    if (v->mission >= SHADOW_H1 && v->mission <= SHADOW_H10)
        VarSet(VAR_OBJ_GFX_ID_E, gSaveBlock2Ptr->playerGender == FEMALE ? OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL
                                                                         : OBJ_EVENT_GFX_RIVAL_MAY_NORMAL);
    switch (v->kind)
    {
    case GEN_VIS_MEET:      // Emma waiting (or waiting to be found again)
        shown = state == SHADOW_STATE_OPEN || state == SHADOW_STATE_BUSY
             || (state == SHADOW_STATE_ACTIVE && !PlayerHasFollowerNPC());
        break;
    case GEN_VIS_WAITING:   // the people with her before the meeting
        shown = state == SHADOW_STATE_OPEN || state == SHADOW_STATE_BUSY
             || (state == SHADOW_STATE_ACTIVE && step <= SHADOW_STEP_GEN);
        break;
    default:                // in these steps of it
        shown = state == SHADOW_STATE_ACTIVE && step >= v->lo && step <= v->hi;
        break;
    }
    if (v->kind == GEN_TRIG)
        return shown;
    return !shown;
}

// ---------------------------------------------------------------------------------------------
// Strings and branches

static bool32 IsPlayerWes(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_WES;
}

// STR_VAR_1 = the region the player is Champion of ({HOME}): the start region if Champion there, else the first;
// STR_VAR_2 = Wes, or Michael if the player is Wes ({WES}). VAR_RESULT = TRUE if Champion anywhere.
void PW_ShadowBufferStrings(void)
{
    static const u8 sRegions[] = {REGION_KANTO, REGION_JOHTO, REGION_HOENN, REGION_SINNOH, REGION_UNOVA,
                                  REGION_KALOS, REGION_ALOLA, REGION_GALAR};
    u32 i, home = SHADOW_REGIONS, start = PW_GetStartRegion();

    for (i = 0; i < SHADOW_REGIONS; i++)
    {
        bool32 champion = (sRegions[i] == REGION_KANTO) ? PW_IsRegionClear(REGION_KANTO) : IsRegionOpen(i);
        if (!champion)
            continue;
        if (home == SHADOW_REGIONS || sRegions[i] == start)
            home = i;
    }
    StringCopy(gStringVar1, home < SHADOW_REGIONS ? sRegionNames[home] : sRegionNames[SHADOW_REGION_KANTO]);
    StringCopy(gStringVar2, IsPlayerWes() ? COMPOUND_STRING("Michael") : COMPOUND_STRING("Wes"));
    // {LATI}: in a Hoenn mission, Vesper's Lati (the one the player didn't choose)
    if (VarGet(VAR_PW_SHADOW_MISSION) > SHADOW_H1 && VarGet(VAR_PW_SHADOW_MISSION) <= SHADOW_H10 + 1)
        StringCopy(gStringVar3, PW_ShadowVesperLati() ? COMPOUND_STRING("Latias") : COMPOUND_STRING("Latios"));
    gSpecialVar_Result = (home < SHADOW_REGIONS);
}

// specialvar: has the player met Looker (Sinnoh's Eterna City)?
u16 PW_ShadowMetLooker(void)
{
    return FlagGet(FLAG_SN_ETERNA_LOOKER_MET);
}

// specialvar: is the player Wes (Michael comes instead)?
u16 PW_ShadowIsPlayerWes(void)
{
    return IsPlayerWes();
}

// special: VAR_0x8004 = the mission, finished (Emma has said goodbye)
void PW_ShadowFinishMission(void)
{
    FlagSet(FLAG_SHADOW_DONE_START + gSpecialVar_0x8004);
    VarSet(VAR_PW_SHADOW_MISSION, 0);
    VarSet(VAR_PW_SHADOW_STEP, SHADOW_STEP_NONE);
}

// ---------------------------------------------------------------------------------------------
// Mable's board: a list of regions (collapsible) and their missions, with a panel on the right

#define BOARD_EXPANDED  gSpecialVar_0x8004   // bit per region

static void PushRow(const u8 *text, s32 id)
{
    struct ListMenuItem item;
    u8 *name = Alloc(32);

    StringCopy(name, text);
    item.name = name;
    item.id = id;
    MultichoiceDynamic_PushElement(item);
}

// special: build the board's rows for dynmultistack (VAR_0x8004 = the expanded regions)
void PW_ShadowBoardBuild(void)
{
    u32 r, n;
    u8 text[32];

    MultichoiceDynamic_InitStack(SHADOW_REGIONS * (SHADOW_MISSIONS + 1));
    for (r = 0; r < SHADOW_REGIONS; r++)
    {
        bool32 open = IsRegionOpen(r) || r == SHADOW_REGION_KANTO;
        bool32 expanded = open && (BOARD_EXPANDED & (1 << r));
        u8 *end = StringCopy(text, !open ? COMPOUND_STRING("  ") : expanded ? COMPOUND_STRING("- ") : COMPOUND_STRING("+ "));
        end = StringCopy(end, sRegionNames[r]);
        if (!open)
            StringCopy(end, COMPOUND_STRING(" (locked)"));
        PushRow(text, SHADOW_BOARD_HEADER + r);
        if (!expanded)
            continue;
        for (n = 0; n < SHADOW_MISSIONS; n++)
        {
            u32 mission = r * 16 + n;
            // before Kanto is open, only its first mission; the Boss Encounter is ??? until the other nine
            if (!IsRegionOpen(r) && mission != SHADOW_K1)
                break;
            end = ConvertIntToDecimalStringN(StringCopy(text, COMPOUND_STRING("  ")), n + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
            end = StringCopy(end, COMPOUND_STRING(". "));
            if (n == SHADOW_MISSIONS - 1 && GetMissionState(mission) == SHADOW_STATE_NO_LEADS)
                StringCopy(end, COMPOUND_STRING("???"));
            else
                StringCopy(end, sMissions[r][n].place);
            PushRow(text, SHADOW_BOARD_MISSION + mission);
        }
    }
}

// special: VAR_RESULT = the row picked (dynmultistack) -> VAR_RESULT = SHADOW_BOARD_*, VAR_0x8005 = the row (to
// reopen on), VAR_0x8006 = the mission
void PW_ShadowBoardSelect(void)
{
    u32 row = gSpecialVar_Result;

    if (row == MULTI_B_PRESSED || row < SHADOW_BOARD_HEADER)
    {
        gSpecialVar_Result = SHADOW_BOARD_CLOSE;
        return;
    }
    gSpecialVar_0x8005 = row;
    if (row < SHADOW_BOARD_MISSION)
    {
        u32 r = row - SHADOW_BOARD_HEADER;
        if (!IsRegionOpen(r) && r != SHADOW_REGION_KANTO)
        {
            gSpecialVar_Result = SHADOW_BOARD_LOCKED;
            return;
        }
        BOARD_EXPANDED ^= 1 << r;
        gSpecialVar_Result = SHADOW_BOARD_TOGGLE;
        if (r == SHADOW_REGION_JOHTO && !FlagGet(FLAG_PW_SHADOW_JOHTO_MABLE))
        {
            FlagSet(FLAG_PW_SHADOW_JOHTO_MABLE);
            gSpecialVar_Result = SHADOW_BOARD_FIRST_JOHTO;
        }
        if (r == SHADOW_REGION_HOENN && !FlagGet(FLAG_PW_SHADOW_HOENN_MABLE))
        {
            FlagSet(FLAG_PW_SHADOW_HOENN_MABLE);
            gSpecialVar_Result = SHADOW_BOARD_FIRST_HOENN;
        }
        if (r == SHADOW_REGION_SINNOH && !FlagGet(FLAG_PW_SHADOW_SINNOH_MABLE))
        {
            FlagSet(FLAG_PW_SHADOW_SINNOH_MABLE);
            gSpecialVar_Result = SHADOW_BOARD_FIRST_SINNOH;
        }
        if (r == SHADOW_REGION_UNOVA && !FlagGet(FLAG_PW_SHADOW_UNOVA_MABLE))
        {
            FlagSet(FLAG_PW_SHADOW_UNOVA_MABLE);
            gSpecialVar_Result = SHADOW_BOARD_FIRST_UNOVA;
        }
        if (r == SHADOW_REGION_GALAR && !FlagGet(FLAG_PW_SHADOW_GALAR_MABLE))
        {
            FlagSet(FLAG_PW_SHADOW_GALAR_MABLE);
            gSpecialVar_Result = SHADOW_BOARD_FIRST_GALAR;
        }
        return;
    }
    gSpecialVar_0x8006 = row - SHADOW_BOARD_MISSION;
    switch (GetMissionState(gSpecialVar_0x8006))
    {
    case SHADOW_STATE_OPEN:
    case SHADOW_STATE_ACTIVE:  gSpecialVar_Result = SHADOW_BOARD_OPEN; break;
    case SHADOW_STATE_BUSY:    gSpecialVar_Result = SHADOW_BOARD_BUSY; break;
    case SHADOW_STATE_DONE:    gSpecialVar_Result = SHADOW_BOARD_COLLECT; break;
    case SHADOW_STATE_CLOSED:  gSpecialVar_Result = SHADOW_BOARD_CLOSED; break;
    case SHADOW_STATE_LOCKED:  gSpecialVar_Result = SHADOW_BOARD_LOCKED; break;
    default:                   gSpecialVar_Result = SHADOW_BOARD_NO_LEADS; break;
    }
}

// special: VAR_0x8006 = the mission -> VAR_0x8008 the mission, VAR_0x8006 its item, VAR_0x8007 how many
void PW_ShadowRewardInfo(void)
{
    const struct ShadowMission *m = &sMissions[gSpecialVar_0x8006 / 16][gSpecialVar_0x8006 % 16];

    gSpecialVar_0x8008 = gSpecialVar_0x8006;
    gSpecialVar_0x8006 = m->item;
    gSpecialVar_0x8007 = m->count;
}

// special: VAR_0x8008 = the mission, VAR_0x8009 = n -> VAR_RESULT TRUE and VAR_0x8006 / 0x8007 its (n+2)th item,
// if it has one
void PW_ShadowRewardExtra(void)
{
    u32 i, n = 0;

    gSpecialVar_Result = FALSE;
    for (i = 0; i < ARRAY_COUNT(sExtraRewards); i++)
    {
        if (sExtraRewards[i].mission == gSpecialVar_0x8008 && n++ == gSpecialVar_0x8009)
        {
            gSpecialVar_0x8006 = sExtraRewards[i].item;
            gSpecialVar_0x8007 = sExtraRewards[i].count;
            gSpecialVar_Result = TRUE;
            return;
        }
    }
}

// special: VAR_0x8008 = the mission, its item given: the BP (STR_VAR_3) and "collected"
void PW_ShadowRewardCollected(void)
{
    const struct ShadowMission *m = &sMissions[gSpecialVar_0x8008 / 16][gSpecialVar_0x8008 % 16];
    u32 bp = gSaveBlock2Ptr->frontier.battlePoints + m->bp;

    gSaveBlock2Ptr->frontier.battlePoints = min(bp, MAX_BATTLE_FRONTIER_POINTS);
    ConvertIntToDecimalStringN(gStringVar3, m->bp, STR_CONV_MODE_LEFT_ALIGN, 3);
    FlagSet(FLAG_SHADOW_REWARD_START + gSpecialVar_0x8008);
}

// the panel (dynmultistack's DYN_MULTICHOICE_CB_SHADOW_BOARD)
static EWRAM_DATA u8 sPanelWindowId = 0;

void PW_ShadowBoard_OnInit(struct DynamicListMenuEventArgs *eventArgs)
{
    struct WindowTemplate *list = &gWindows[eventArgs->windowId].window;
    u32 left = list->tilemapLeft + list->width + 2;
    struct WindowTemplate template = CreateWindowTemplate(0, left, list->tilemapTop, 28 - left, 12, 15,
                                                          list->baseBlock + list->width * list->height);

    sPanelWindowId = AddWindow(&template);
    SetStandardWindowBorderStyle(sPanelWindowId, FALSE);
    FillWindowPixelBuffer(sPanelWindowId, PIXEL_FILL(1));
    CopyWindowToVram(sPanelWindowId, COPYWIN_FULL);
}

static const u8 *const sStateNames[] =
{
    [SHADOW_STATE_NO_LEADS] = COMPOUND_STRING("No leads yet"),
    [SHADOW_STATE_OPEN]     = COMPOUND_STRING("Open"),
    [SHADOW_STATE_ACTIVE]   = COMPOUND_STRING("In progress"),
    [SHADOW_STATE_DONE]     = COMPOUND_STRING("Done - reward waiting"),
    [SHADOW_STATE_CLOSED]   = COMPOUND_STRING("Closed"),
    [SHADOW_STATE_LOCKED]   = COMPOUND_STRING("Locked"),
    [SHADOW_STATE_BUSY]     = COMPOUND_STRING("Open"),
};

void PW_ShadowBoard_OnSelectionChanged(struct DynamicListMenuEventArgs *eventArgs)
{
    u8 text[200];
    u8 *end = text;
    s32 row = eventArgs->selectedItem;

    FillWindowPixelBuffer(sPanelWindowId, PIXEL_FILL(1));
    if (row >= SHADOW_BOARD_MISSION)
    {
        u32 mission = row - SHADOW_BOARD_MISSION, state = GetMissionState(mission);
        const struct ShadowMission *m = &sMissions[mission / 16][mission % 16];

        if (mission % 16 == SHADOW_MISSIONS - 1 && state == SHADOW_STATE_NO_LEADS)
        {
            end = StringCopy(end, COMPOUND_STRING("Boss Encounter\nFinish the other\nnine first."));
        }
        else
        {
            end = StringCopy(end, m->place);
            end = StringCopy(end, COMPOUND_STRING("\n"));
            end = StringCopy(end, m->what);
            end = StringCopy(end, COMPOUND_STRING("\nMeet Emma: "));
            end = StringCopy(end, m->meet);
            end = StringCopy(end, COMPOUND_STRING("\nReward: "));
            end = ConvertIntToDecimalStringN(end, m->bp, STR_CONV_MODE_LEFT_ALIGN, 3);
            end = StringCopy(end, COMPOUND_STRING(" BP, "));
            end = CopyItemNameHandlePlural(m->item, end, m->count);
            if (m->count > 1)
            {
                end = StringCopy(end, COMPOUND_STRING(" x"));
                end = ConvertIntToDecimalStringN(end, m->count, STR_CONV_MODE_LEFT_ALIGN, 2);
            }
            end = StringCopy(end, COMPOUND_STRING("\n"));
            StringCopy(end, sStateNames[state]);
        }
    }
    else
    {
        u32 r = row - SHADOW_BOARD_HEADER;
        end = StringCopy(end, sRegionNames[r]);
        if (r == SHADOW_REGION_KANTO && !IsRegionOpen(r))
            StringCopy(end, COMPOUND_STRING("\nBecome Champion here\nfor more leads."));
        else if (!IsRegionOpen(r))
            StringCopy(end, COMPOUND_STRING("\nBecome Champion here\nto unlock."));
        else
            StringCopy(end, COMPOUND_STRING("\nPress A to show or\nhide its leads."));
    }
    AddTextPrinterParameterized(sPanelWindowId, FONT_SMALL, text, 2, 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(sPanelWindowId, COPYWIN_GFX);
}

void PW_ShadowBoard_OnDestroy(struct DynamicListMenuEventArgs *eventArgs)
{
    ClearStdWindowAndFrame(sPanelWindowId, TRUE);
    RemoveWindow(sPanelWindowId);
}

// ---------------------------------------------------------------------------------------------
// In battle: Wes's (or Michael's) lines in Mission 1's first battle, the Shadow tutorial

static EWRAM_DATA const u8 *sTalk[5] = {NULL};
static EWRAM_DATA u8 sTalkPos = 0;
static EWRAM_DATA bool8 sGaveArm = FALSE;
static EWRAM_DATA u8 sVesperSaid = 0;   // Mission 10: bit 0 Naganadel's line said, bit 1 the bird's

static EWRAM_DATA bool8 sStoneHeld = FALSE;   // Galar, Mission 3: Cipher's stone Dynamaxed Obstagoon; it cracks when that ends
extern const u8 PW_Text_ShadowG3_Crack[], PW_Text_ShadowG10_Zeraora[];

static bool32 IsTutorialBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TRAINER) && TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_K1_R07;
}

static bool32 StartTalk(void)
{
    sTalkPos = 0;
    if (sTalk[0] == NULL)
        return FALSE;
    gBattleStruct->trainerSlideMsg = sTalk[0];
    return TRUE;
}

// these lines, one after another (BattleScript_PwShadowTalkRet)
bool32 PW_ShadowSay(const u8 **lines, u32 n)
{
    u32 i;

    memset(sTalk, 0, sizeof(sTalk));
    for (i = 0; i < n && i < ARRAY_COUNT(sTalk) - 1; i++)
        sTalk[i] = lines[i];
    return StartTalk();
}

// before the first turn: "That Teddiursa... It's a Shadow Pokémon."
bool32 PW_ShadowBattleFirstTurn(void)
{
    sGaveArm = FALSE;
    sVesperSaid = 0;
    memset(sTalk, 0, sizeof(sTalk));
    if (PW_FrontierBattleTalk(sTalk, ARRAY_COUNT(sTalk), TRUE))
        return StartTalk();
    if (!IsTutorialBattle())
        return FALSE;
    sTalk[0] = IsPlayerWes() ? PW_Text_ShadowK1_MichaelSpot : PW_Text_ShadowK1_WesSpot;
    return StartTalk();
}

// at the end of a turn: once the Shadow Pokémon is under half its HP, or after three turns (or once it's gone),
// the Snag Arm
bool32 PW_ShadowBattleEndTurn(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    bool32 michael = IsPlayerWes();

    memset(sTalk, 0, sizeof(sTalk));
    if (sStoneHeld && (gBattleTypeFlags & BATTLE_TYPE_TRAINER) && TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_G3_GRUNT_E
     && !IsGimmickActive(battler, GIMMICK_DYNAMAX))
    {
        sStoneHeld = FALSE;
        if (!IsBattlerAlive(battler) || gBattleMons[battler].species != SPECIES_OBSTAGOON)
            return FALSE;
        sTalk[0] = PW_Text_ShadowG3_Crack;
        return StartTalk();
    }
    if (PW_FrontierBattleTalk(sTalk, ARRAY_COUNT(sTalk), FALSE))
        return StartTalk();
    if (!IsTutorialBattle() || sGaveArm)
        return FALSE;
    // still fighting the Shadow Pokémon, above half its HP and before the third turn: not yet (if it fainted
    // first, the Snag Arm comes anyway)
    if (IsBattlerAlive(battler) && IsMonShadow(GetBattlerMon(battler))
     && gBattleMons[battler].hp * 2 >= gBattleMons[battler].maxHP && gBattleResults.battleTurnCounter < 3)
        return FALSE;
    sGaveArm = TRUE;
    if (CheckBagHasItem(ITEM_SNAG_ARM, 1))
    {
        sTalk[0] = michael ? PW_Text_ShadowK1_MichaelHave : PW_Text_ShadowK1_WesHave;
    }
    else
    {
        AddBagItem(ITEM_SNAG_ARM, 1);
        FlagSet(FLAG_SHADOW_GOT_SNAG_ARM);
        sTalk[0] = michael ? PW_Text_ShadowK1_MichaelCatch : PW_Text_ShadowK1_WesCatch;
        sTalk[1] = PW_Text_ShadowK1_GotSnagArm;
        sTalk[2] = michael ? PW_Text_ShadowK1_MichaelExplain : PW_Text_ShadowK1_WesExplain;
    }
    return StartTalk();
}

// after a snag: "...Good." / "Nice snag!"
bool32 PW_ShadowBattleAfterSnag(void)
{
    memset(sTalk, 0, sizeof(sTalk));
    if (!IsTutorialBattle())
        return FALSE;
    sTalk[0] = IsPlayerWes() ? PW_Text_ShadowK1_MichaelGood : PW_Text_ShadowK1_WesGood;
    return StartTalk();
}

// the talk's next message (BattleScript_PwShadowTalkRet), or the end
bool32 PW_ShadowBattleTalkNext(void)
{
    if (++sTalkPos >= ARRAY_COUNT(sTalk) || sTalk[sTalkPos] == NULL)
        return FALSE;
    gBattleStruct->trainerSlideMsg = sTalk[sTalkPos];
    return TRUE;
}

// ---------------------------------------------------------------------------------------------
// Kanto's missions 2-10: who's where, Emma's lines at each meeting place, and the scenes' helpers

extern const u8 PW_Text_ShadowK2_Ask[], PW_Text_ShadowK2_No[], PW_Text_ShadowK2_Brief[];
extern const u8 PW_Text_ShadowK3_Ask[], PW_Text_ShadowK3_No[], PW_Text_ShadowK3_Brief[];
extern const u8 PW_Text_ShadowK4_Ask[], PW_Text_ShadowK4_No[], PW_Text_ShadowK4_Brief[];
extern const u8 PW_Text_ShadowK5_Ask[], PW_Text_ShadowK5_No[], PW_Text_ShadowK5_Brief[];
extern const u8 PW_Text_ShadowK6_AskFR[], PW_Text_ShadowK6_BriefFR[], PW_Text_ShadowK6_BriefHG[];
extern const u8 PW_Text_ShadowK7_Ask[], PW_Text_ShadowK7_No[], PW_Text_ShadowK7_Brief[];
extern const u8 PW_Text_ShadowK10_Go[], PW_Text_ShadowK10_Ready[];
extern const u8 PW_Text_ShadowK8_Ask[], PW_Text_ShadowK8_No[], PW_Text_ShadowK8_BriefFR[], PW_Text_ShadowK8_BriefHG[];
extern const u8 PW_Text_ShadowK9_Ask[], PW_Text_ShadowK9_No[], PW_Text_ShadowK9_BriefFR[], PW_Text_ShadowK9_BriefHG[];
extern const u8 PW_Text_ShadowK10_Ask[], PW_Text_ShadowK10_No[];
extern const u8 PW_Text_ShadowK10_Naganadel[], PW_Text_ShadowK10_Bird[];
extern const u8 PW_Shadow_EventScript_LeaveColdStorage[];
extern const u8 PW_Shadow_EventScript_K2Home[], PW_Shadow_EventScript_K4Back[], PW_Shadow_EventScript_K5Out[];
extern const u8 PW_Shadow_EventScript_K6Soul[], PW_Shadow_EventScript_K7Gate[], PW_Shadow_EventScript_K3WildLine[];
extern const u8 PW_Shadow_EventScript_K9BlaineFR[], PW_Shadow_EventScript_K9BlaineHG[];
extern const u8 PW_Shadow_EventScript_K10AdminF[], PW_Shadow_EventScript_K10AdminH[];

static bool32 IsActive(u32 mission)
{
    return VarGet(VAR_PW_SHADOW_MISSION) == mission + 1;
}

static bool32 IsLaterKanto(void)
{
    return KantoTimeSkip_IsActive();
}

// Emma waits at the meeting place while the mission is open (or another is in progress: she says so), and while
// it's in progress but she isn't following (she waits where she was met); `before` = the mission's first scene
// hasn't played
static bool32 MeetEmmaVisible(u32 mission, bool32 before)
{
    u32 state = GetMissionState(mission);
    return (state == SHADOW_STATE_OPEN || state == SHADOW_STATE_BUSY || state == SHADOW_STATE_ACTIVE)
        && before && !PlayerHasFollowerNPC();
}

static bool32 OnMap(u32 group, u32 num)
{
    return gSaveBlock1Ptr->location.mapGroup == group && gSaveBlock1Ptr->location.mapNum == num;
}

#define ON_MAP(map) OnMap(MAP_GROUP(map), MAP_NUM(map))

// FALSE: shown
static bool8 PW_ShadowVisFlagKanto(u16 id)
{
    bool32 later = IsLaterKanto();

    switch (id)
    {
    // Mission 2, Two Island
    case FLAG_SHADOW_VIS_K2_EMMA:
        return !MeetEmmaVisible(SHADOW_K2, !FlagGet(FLAG_SHADOW_K2_OLDMAN));
    case FLAG_SHADOW_VIS_K2_KIDS:
    case FLAG_SHADOW_VIS_K2_SNUBBULL:
        return !(IsActive(SHADOW_K2) && !FlagGet(FLAG_SHADOW_K2_OLDMAN));
    case FLAG_SHADOW_VIS_K2_OLDMAN:
        return !(IsActive(SHADOW_K2) && FlagGet(FLAG_SHADOW_K2_LEAD) && !FlagGet(FLAG_SHADOW_K2_OLDMAN));
    // Mission 3, Four Island
    case FLAG_SHADOW_VIS_K3_EMMA:
        return !MeetEmmaVisible(SHADOW_K3, !FlagGet(FLAG_SHADOW_K3_SCENE));
    case FLAG_SHADOW_VIS_K3_CAVERN:
        return !(IsActive(SHADOW_K3) && !FlagGet(FLAG_SHADOW_K3_SCENE));
    // Mission 4, Five Island
    case FLAG_SHADOW_VIS_K4_EMMA:
        return !MeetEmmaVisible(SHADOW_K4, !FlagGet(FLAG_SHADOW_K4_INSIDE));
    case FLAG_SHADOW_VIS_K4_GUARDS:
        return !(IsActive(SHADOW_K4) && !FlagGet(FLAG_SHADOW_K4_DOOR));
    case FLAG_SHADOW_TRIG_K4_DOOR:
        return IsActive(SHADOW_K4) && !FlagGet(FLAG_SHADOW_K4_DOOR);
    case FLAG_SHADOW_VIS_K4_INSIDE:
        return !(IsActive(SHADOW_K4) && !FlagGet(FLAG_SHADOW_K4_OFFICE));
    // Mission 5, Celadon
    case FLAG_SHADOW_VIS_K5_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K5, !FlagGet(FLAG_SHADOW_K5_OPEN));
    case FLAG_SHADOW_VIS_K5_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K5, !FlagGet(FLAG_SHADOW_K5_OPEN));
    case FLAG_SHADOW_VIS_K5_GUARD:
        return !(later && IsActive(SHADOW_K5) && !FlagGet(FLAG_SHADOW_K5_OPEN));
    case FLAG_SHADOW_VIS_K5_HIDEOUT:
        return !(IsActive(SHADOW_K5) && !FlagGet(FLAG_SHADOW_K5_DOUBLE));
    case FLAG_SHADOW_TRIG_K5_ERIKA:
        return IsActive(SHADOW_K5) && !FlagGet(FLAG_SHADOW_K5_ERIKA);
    // Mission 6, Lavender
    case FLAG_SHADOW_VIS_K6_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K6, !FlagGet(FLAG_SHADOW_K6_TOP));
    case FLAG_SHADOW_VIS_K6_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K6, !FlagGet(FLAG_SHADOW_K6_TOP));
    case FLAG_SHADOW_VIS_K6_TOWER:
    case FLAG_SHADOW_VIS_K6_STATION:
        return !(IsActive(SHADOW_K6) && !FlagGet(FLAG_SHADOW_K6_TOP));
    case FLAG_SHADOW_TRIG_K6_TOP:
        return IsActive(SHADOW_K6) && !FlagGet(FLAG_SHADOW_K6_TOP);
    case FLAG_SHADOW_VIS_K6_D61:
        return !(IsActive(SHADOW_K6) && !HasTrainerBeenFought(TRAINER_PW_SHADOW_K6_R61));
    case FLAG_SHADOW_VIS_K6_D62:
        return !(IsActive(SHADOW_K6) && !HasTrainerBeenFought(TRAINER_PW_SHADOW_K6_R62));
    case FLAG_SHADOW_VIS_K6_D63:
        return !(IsActive(SHADOW_K6) && !HasTrainerBeenFought(TRAINER_PW_SHADOW_K6_R63));
    // Mission 7, the Safari Zone
    case FLAG_SHADOW_VIS_K7_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K7, !FlagGet(FLAG_SHADOW_K7_CAMP));
    case FLAG_SHADOW_VIS_K7_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K7, !FlagGet(FLAG_SHADOW_K7_CAMP));
    case FLAG_SHADOW_VIS_K7_ZONE:
        return !(IsActive(SHADOW_K7) && !FlagGet(FLAG_SHADOW_K7_CAMP));
    case FLAG_SHADOW_TRIG_K7_CAMP:
        return IsActive(SHADOW_K7) && !FlagGet(FLAG_SHADOW_K7_CAMP);
    // Mission 8, Saffron
    case FLAG_SHADOW_VIS_K8_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K8, !FlagGet(FLAG_SHADOW_K8_PRESIDENT));
    case FLAG_SHADOW_VIS_K8_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K8, !FlagGet(FLAG_SHADOW_K8_CAUGHT));
    case FLAG_SHADOW_VIS_K8_SILPH:
    case FLAG_SHADOW_VIS_K8_PLATFORM:
        return !(IsActive(SHADOW_K8) && !FlagGet(FLAG_SHADOW_K8_CAUGHT));
    case FLAG_SHADOW_TRIG_K8_PLATFORM:
        return IsActive(SHADOW_K8) && !FlagGet(FLAG_SHADOW_K8_CAUGHT);
    // Mission 9, Cinnabar
    case FLAG_SHADOW_VIS_K9_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K9, !FlagGet(FLAG_SHADOW_K9_BLAINE));
    case FLAG_SHADOW_VIS_K9_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K9, !FlagGet(FLAG_SHADOW_K9_BLAINE));
    case FLAG_SHADOW_VIS_K9_LAB:
    case FLAG_SHADOW_VIS_K9_RUINS:
        return !(IsActive(SHADOW_K9) && FlagGet(FLAG_SHADOW_K9_BLAINE));
    case FLAG_SHADOW_TRIG_K9_BLAINE:   // the lab's quiz door (FireRed era)
        return IsActive(SHADOW_K9) && FlagGet(FLAG_SHADOW_K9_BLAINE) && !FlagGet(FLAG_SHADOW_K9_Q3);
    case FLAG_SHADOW_TRIG_K9_DIG:
        return IsActive(SHADOW_K9) && FlagGet(FLAG_SHADOW_K9_BLAINE);
    // Mission 10, Pallet Town
    case FLAG_SHADOW_VIS_K10_EMMA_FR:
        return later || !MeetEmmaVisible(SHADOW_K10, !FlagGet(FLAG_SHADOW_K10_WES));
    case FLAG_SHADOW_VIS_K10_EMMA_HG:
        return !later || !MeetEmmaVisible(SHADOW_K10, !FlagGet(FLAG_SHADOW_K10_WES));
    case FLAG_SHADOW_VIS_K10_TOWN:
        return !(IsActive(SHADOW_K10) && !FlagGet(FLAG_SHADOW_K10_WES));
    case FLAG_SHADOW_TRIG_K10_FENCE:
        return IsActive(SHADOW_K10) && !FlagGet(FLAG_SHADOW_K10_WES);
    case FLAG_SHADOW_VIS_K10_LAB:
        return !(IsActive(SHADOW_K10) && !FlagGet(FLAG_PW_OAK_KIDNAPPED));
    case FLAG_SHADOW_VIS_K10_WES:
        return !(IsActive(SHADOW_K10) && !FlagGet(FLAG_SHADOW_K10_WES) && !IsPlayerWes());
    case FLAG_SHADOW_VIS_K10_MICHAEL:
        return !(IsActive(SHADOW_K10) && !FlagGet(FLAG_SHADOW_K10_WES) && IsPlayerWes());
    case FLAG_SHADOW_VIS_K10_FRONT:
        return !(IsActive(SHADOW_K10) && !FlagGet(FLAG_SHADOW_K10_EMMA));
    case FLAG_SHADOW_VIS_K10_BACK:
        return !(IsActive(SHADOW_K10) && FlagGet(FLAG_SHADOW_K10_EMMA) && !FlagGet(FLAG_PW_OAK_KIDNAPPED));
    case FLAG_SHADOW_VIS_OAK_LAB_FR:
        return FlagGet(FLAG_HIDE_OAK_IN_HIS_LAB) || FlagGet(FLAG_PW_OAK_KIDNAPPED) || IsActive(SHADOW_K10);
    case FLAG_SHADOW_VIS_OAK_LAB_HG:
        return FlagGet(FLAG_PW_OAK_KIDNAPPED) || IsActive(SHADOW_K10);
    case FLAG_SHADOW_TRIG_K10_LAB:
        return IsActive(SHADOW_K10) && FlagGet(FLAG_SHADOW_K10_WES) && !FlagGet(FLAG_PW_OAK_KIDNAPPED);
    // Professor Oak at home (hidden while he's missing, and during the boss scene); Daisy at his desk
    case FLAG_SHADOW_VIS_OAK_HOME:
        return FlagGet(FLAG_PW_OAK_KIDNAPPED) || IsActive(SHADOW_K10);
    case FLAG_SHADOW_VIS_OAK_HOF:
        return FlagGet(FLAG_PW_OAK_KIDNAPPED);
    case FLAG_SHADOW_VIS_HOF_BLUE:
        return !FlagGet(FLAG_PW_OAK_KIDNAPPED);
    case FLAG_SHADOW_VIS_OAK_OLIVINE:
        return FlagGet(FLAG_HIDE_OLIVINE_PORT_OAK) || FlagGet(FLAG_PW_OAK_KIDNAPPED);
    case FLAG_SHADOW_VIS_AIDE_OLIVINE:
        return FlagGet(FLAG_HIDE_OLIVINE_PORT_OAK) || !FlagGet(FLAG_PW_OAK_KIDNAPPED);
    case FLAG_SHADOW_VIS_ROWAN_R224:
        return !FlagGet(FLAG_PW_OAK_KIDNAPPED) || !FlagGet(FLAG_SYS_NATIONAL_DEX) || FlagGet(FLAG_SN_ROUTE224_TABLET);
    case FLAG_SHADOW_VIS_DAISY_HOME:
        return FlagGet(FLAG_PW_OAK_KIDNAPPED);
    case FLAG_SHADOW_VIS_DAISY_LAB:
        return !FlagGet(FLAG_PW_OAK_KIDNAPPED);
    }
    return TRUE;
}

// special: VAR_0x8004 = the mission, VAR_0x8005 = 0 the question / 1 the answer to No / 2 the briefing ->
// gStringVar4 (its placeholders filled in)
void PW_ShadowMeetText(void)
{
    bool32 later = IsLaterKanto();
    const u8 *ask = NULL, *no = NULL, *brief = NULL;

    switch (gSpecialVar_0x8004)
    {
    case SHADOW_K2: ask = PW_Text_ShadowK2_Ask; no = PW_Text_ShadowK2_No; brief = PW_Text_ShadowK2_Brief; break;
    case SHADOW_K3: ask = PW_Text_ShadowK3_Ask; no = PW_Text_ShadowK3_No; brief = PW_Text_ShadowK3_Brief; break;
    case SHADOW_K4: ask = PW_Text_ShadowK4_Ask; no = PW_Text_ShadowK4_No; brief = PW_Text_ShadowK4_Brief; break;
    case SHADOW_K5: ask = PW_Text_ShadowK5_Ask; no = PW_Text_ShadowK5_No; brief = PW_Text_ShadowK5_Brief; break;
    case SHADOW_K6:
        ask = later ? PW_Text_ShadowK2_Ask : PW_Text_ShadowK6_AskFR;
        no = PW_Text_ShadowK2_No;
        brief = later ? PW_Text_ShadowK6_BriefHG : PW_Text_ShadowK6_BriefFR;
        break;
    case SHADOW_K7: ask = PW_Text_ShadowK7_Ask; no = PW_Text_ShadowK7_No; brief = PW_Text_ShadowK7_Brief; break;
    case SHADOW_K8:
        ask = PW_Text_ShadowK8_Ask; no = PW_Text_ShadowK8_No;
        brief = later ? PW_Text_ShadowK8_BriefHG : PW_Text_ShadowK8_BriefFR;
        break;
    case SHADOW_K9:
        ask = PW_Text_ShadowK9_Ask; no = PW_Text_ShadowK9_No;
        brief = later ? PW_Text_ShadowK9_BriefHG : PW_Text_ShadowK9_BriefFR;
        break;
    case SHADOW_K10: ask = PW_Text_ShadowK10_Ask; no = PW_Text_ShadowK10_No; brief = PW_Text_ShadowK10_Go; break;
    }
    if (gSpecialVar_0x8005 == 0 && gSpecialVar_0x8004 == SHADOW_K10)
    {
        u8 *end = StringExpandPlaceholders(gStringVar4, ask);   // Mission 10: the news, then the question
        *end++ = CHAR_PROMPT_CLEAR;
        StringExpandPlaceholders(end, PW_Text_ShadowK10_Ready);
    }
    else if (gSpecialVar_0x8005 == 0)
        StringExpandPlaceholders(gStringVar4, ask);
    else if (gSpecialVar_0x8005 == 1)
        StringExpandPlaceholders(gStringVar4, no);
    else
        StringExpandPlaceholders(gStringVar4, brief);
}

// special: VAR_0x8004 = the mission: it starts (Emma follows)
void PW_ShadowStartMission(void)
{
    VarSet(VAR_PW_SHADOW_MISSION, gSpecialVar_0x8004 + 1);
    VarSet(VAR_PW_SHADOW_STEP, gSpecialVar_0x8004 / 16 == SHADOW_REGION_KANTO ? SHADOW_STEP_JOINED : SHADOW_STEP_GEN);
    if (gSpecialVar_0x8004 == SHADOW_K10)   // Vesper's Boss: one of the three birds, at random
    {
        u32 bird = Random() % 3;
        if (bird & 1) FlagSet(FLAG_SHADOW_K10_BIRD_1); else FlagClear(FLAG_SHADOW_K10_BIRD_1);
        if (bird & 2) FlagSet(FLAG_SHADOW_K10_BIRD_2); else FlagClear(FLAG_SHADOW_K10_BIRD_2);
    }
}

// specialvar: is it later Kanto (after the time skip)?
u16 PW_ShadowIsLaterKanto(void)
{
    return IsLaterKanto();
}

// special: before a scene, the following Emma becomes the scene's Emma (VAR_0x8004 = her local id), where she
// stands (or behind the player). VAR_0x8005 = the way she faces (for PW_ShadowSceneFace). The script then does
// destroyfollowernpc and addobject.
void PW_ShadowEmmaToScene(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 x = player->currentCoords.x, y = player->currentCoords.y;
    u32 dir = player->facingDirection;

    if (PlayerHasFollowerNPC())
    {
        struct ObjectEvent *follower = &gObjectEvents[GetFollowerNPCObjectId()];
        if (follower->currentCoords.x != x || follower->currentCoords.y != y)
        {
            x = follower->currentCoords.x;
            y = follower->currentCoords.y;
            dir = follower->facingDirection;
            SetObjEventTemplateCoords(gSpecialVar_0x8004, x - MAP_OFFSET, y - MAP_OFFSET);
            gSpecialVar_0x8005 = dir;
            return;
        }
    }
    MoveCoords(GetOppositeDirection(dir), &x, &y);
    SetObjEventTemplateCoords(gSpecialVar_0x8004, x - MAP_OFFSET, y - MAP_OFFSET);
    gSpecialVar_0x8005 = dir;
}

// special: puts local id VAR_0x8004's template on the tile beside the player (right if it's open, else left), for an
// entrance in a flash
void PW_ShadowPlaceBeside(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 x = player->currentCoords.x, y = player->currentCoords.y;

    if (MapGridGetCollisionAt(x + 1, y) == 0)
        x++;
    else if (MapGridGetCollisionAt(x - 1, y) == 0)
        x--;
    else
        y++;
    SetObjEventTemplateCoords(gSpecialVar_0x8004, x - MAP_OFFSET, y - MAP_OFFSET);
}

// specialvar (Daisy's Pokédex check): STR_VAR_1 = seen, STR_VAR_2 = caught (the National Pokédex once it's
// on, else Kanto's); TRUE when it's complete
bool8 PW_ShadowDexCounts(void)
{
    bool32 national = IsNationalPokedexEnabled();
    u32 seen = national ? GetNationalPokedexCount(FLAG_GET_SEEN) : GetKantoPokedexCount(FLAG_GET_SEEN);
    u32 caught = national ? GetNationalPokedexCount(FLAG_GET_CAUGHT) : GetKantoPokedexCount(FLAG_GET_CAUGHT);

    ConvertIntToDecimalStringN(gStringVar1, seen, STR_CONV_MODE_LEFT_ALIGN, 4);
    ConvertIntToDecimalStringN(gStringVar2, caught, STR_CONV_MODE_LEFT_ALIGN, 4);
    return caught >= (national ? NATIONAL_DEX_COUNT : KANTO_DEX_COUNT);
}

// specialvar: the player has seen an Ultra Wormhole (closed one in Alola's story)
bool8 PW_ShadowSeenWormhole(void)
{
    return VarGet(VAR_PW_ALOLA_HOLES) != 0;
}

// specialvar: the Safari Zone's gate lets the player straight in (Mission 7, with Emma along)
bool8 PW_ShadowSafariFree(void)
{
    return IsActive(SHADOW_K7) && PlayerHasFollowerNPC() && !FlagGet(FLAG_SHADOW_K7_CAMP);
}

// special: VAR_0x8004 = a local id, VAR_0x8005 = a direction: it turns that way
void PW_ShadowSceneFace(void)
{
    u8 objId = GetObjectEventIdByLocalIdAndMap(gSpecialVar_0x8004, gSaveBlock1Ptr->location.mapNum,
                                               gSaveBlock1Ptr->location.mapGroup);
    if (objId < OBJECT_EVENTS_COUNT)
        ObjectEventTurn(&gObjectEvents[objId], gSpecialVar_0x8005);
}

// special: the Snag Arm reacts to a Shadow Pokémon nearby: VAR_0x8004 = 1 the screen tints purple, 0 back
// The true colours are kept while it's on: a screen flash in between (fadescreen) saves the tinted
// palettes as the normal ones, so turning it off puts these back first.
#define AURA_COLOUR RGB(18, 3, 26)
static EWRAM_DATA u16 sAuraSavedPltt[PLTT_BUFFER_SIZE] = {0};
static EWRAM_DATA bool8 sAuraOn = FALSE;
void PW_ShadowAuraTint(void)
{
    if (gSpecialVar_0x8004)
    {
        CpuCopy16(gPlttBufferUnfaded, sAuraSavedPltt, sizeof(sAuraSavedPltt));
        sAuraOn = TRUE;
        BeginNormalPaletteFade(PALETTES_ALL, 1, 0, 9, AURA_COLOUR);
    }
    else
    {
        if (sAuraOn)
            CpuCopy16(sAuraSavedPltt, gPlttBufferUnfaded, sizeof(sAuraSavedPltt));
        sAuraOn = FALSE;
        BeginNormalPaletteFade(PALETTES_ALL, 1, 9, 0, AURA_COLOUR);
    }
}

// TRUE while Mission 10 is under way in Oak's Lab: the lab's own scenes (Oak's welcome and the like) wait
bool8 PW_ShadowHoldsMapScenes(void)
{
    return IsActive(SHADOW_K10) && (ON_MAP(MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB) || ON_MAP(MAP_PALLET_TOWN_LAB_HNS));
}

// TryRunOnFrameMapScript: a scene waiting for the player on this map (after a warp)
const u8 *PW_ShadowFrameScript(void)
{
    u32 step = VarGet(VAR_PW_SHADOW_STEP);

    // Mission 5 used to play in Black 2's old Cold Storage, which has no way out: a save made there goes to the
    // PWT's door (the mission now plays behind the PWT)
    if (ON_MAP(MAP_UNOVA2_COLD_STORAGE_Z296))
    {
        if (VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_U5 + 1 && step > SHADOW_STEP_GEN + 1)
            VarSet(VAR_PW_SHADOW_STEP, SHADOW_STEP_GEN + 1);   // back to the lobby scene, so the desk lets them through
        return PW_Shadow_EventScript_LeaveColdStorage;
    }
    if (VarGet(VAR_PW_SHADOW_MISSION) == 0)
        return NULL;
    if (VarGet(VAR_PW_SHADOW_MISSION) - 1 >= 16)    // a generated mission's scene waiting on this map
    {
        u32 i, mission = VarGet(VAR_PW_SHADOW_MISSION) - 1;
        if (!PlayerHasFollowerNPC())
            return NULL;
        for (i = 0; i < ARRAY_COUNT(sGenFrames); i++)
            if (sGenFrames[i].mission == mission && sGenFrames[i].step == step
             && gSaveBlock1Ptr->location.mapGroup == sGenFrames[i].mapGroup
             && gSaveBlock1Ptr->location.mapNum == sGenFrames[i].mapNum)
                return sGenFrames[i].script;
        return NULL;
    }
    if (step == SHADOW_STEP_K2_HOME && ON_MAP(MAP_TWO_ISLAND))
        return PW_Shadow_EventScript_K2Home;
    if (step == SHADOW_STEP_K4_BACK && ON_MAP(MAP_FIVE_ISLAND_ROCKET_WAREHOUSE))
        return PW_Shadow_EventScript_K4Back;
    if (step == SHADOW_STEP_K5_OUT && (ON_MAP(MAP_CELADON_CITY_GAME_CORNER) || ON_MAP(MAP_CELADON_CITY_GAME_CORNER_HNS)))
        return PW_Shadow_EventScript_K5Out;
    if (step == SHADOW_STEP_K6_SOUL && ON_MAP(MAP_LAVENDER_TOWN_SOUL_HOUSE_HNS))
        return PW_Shadow_EventScript_K6Soul;
    if (step == SHADOW_STEP_K7_GATE && (ON_MAP(MAP_FUCHSIA_CITY_SAFARI_ZONE_ENTRANCE) || ON_MAP(MAP_SAFARI_ZONE_GATE_HNS)))
        return PW_Shadow_EventScript_K7Gate;
    if (step == SHADOW_STEP_K10_ADMIN && ON_MAP(MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB))
        return PW_Shadow_EventScript_K10AdminF;
    if (step == SHADOW_STEP_K10_ADMIN && ON_MAP(MAP_PALLET_TOWN_LAB_HNS))
        return PW_Shadow_EventScript_K10AdminH;
    if (IsActive(SHADOW_K9) && !FlagGet(FLAG_SHADOW_K9_BLAINE) && PlayerHasFollowerNPC())
    {
        if (ON_MAP(MAP_CINNABAR_ISLAND))
            return PW_Shadow_EventScript_K9BlaineFR;
        if (ON_MAP(MAP_CINNABAR_ISLAND_HNS))
            return PW_Shadow_EventScript_K9BlaineHG;
    }
    if (IsActive(SHADOW_K3) && FlagGet(FLAG_SHADOW_K3_WILD_SEEN) && !FlagGet(FLAG_SHADOW_K3_WILD_LINE)
     && PlayerHasFollowerNPC())
        return PW_Shadow_EventScript_K3WildLine;
    return NULL;
}

// special: VAR_0x8004 = species, VAR_0x8005 = level: a Shadow Pokémon for the player (heart gauge full), to the
// party or the PC. VAR_RESULT = MON_GIVEN_TO_PARTY / MON_GIVEN_TO_PC / MON_CANT_GIVE
void PW_ShadowGiveShadowMon(void)
{
    struct Pokemon *mon = AllocZeroed(sizeof(struct Pokemon));
    u32 species = gSpecialVar_0x8004;

    CreateMon(mon, species, gSpecialVar_0x8005, Random32(), OTID_STRUCT_PLAYER_ID);
    GiveMonInitialMoveset(mon);
    RegisterPlayerShadowMon(mon, MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    CalculateMonStats(mon);
    gSpecialVar_Result = GiveCapturedMonToPlayer(mon);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_CAUGHT);
    Free(mon);
}

// CreateWildMon: during Mission 3, one in four of Icefall Cave's wild Pokémon is a Shadow Pokémon
void PW_ShadowWildMon(void)
{
    static const u16 sIcefall[] = {SPECIES_SWINUB, SPECIES_SNEASEL, SPECIES_DELIBIRD, SPECIES_JYNX, SPECIES_SEEL};
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    u32 species, level;

    if (!IsActive(SHADOW_K3) || FlagGet(FLAG_SHADOW_K3_SCENE) || (Random() % 4) != 0)
        return;
    if (!ON_MAP(MAP_FOUR_ISLAND_ICEFALL_CAVE_ENTRANCE) && !ON_MAP(MAP_FOUR_ISLAND_ICEFALL_CAVE_1F)
     && !ON_MAP(MAP_FOUR_ISLAND_ICEFALL_CAVE_B1F) && !ON_MAP(MAP_FOUR_ISLAND_ICEFALL_CAVE_BACK))
        return;
    species = sIcefall[Random() % ARRAY_COUNT(sIcefall)];
    level = 58 + Random() % 5;
    ZeroEnemyPartyMons();
    CreateMon(mon, species, level, Random32(), OTID_STRUCT_PLAYER_ID);
    GiveMonInitialMoveset(mon);
    ClearBattleShadowInfo();
    SetBattleShadowInfo(GetMonData(mon, MON_DATA_PERSONALITY), MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    CalculateMonStats(mon);
    FlagSet(FLAG_SHADOW_K3_WILD_SEEN);
}

// ---------------------------------------------------------------------------------------------
// Mission 10: Vesper, with Blue beside the player

static u32 VesperBird(void)
{
    return (FlagGet(FLAG_SHADOW_K10_BIRD_1) ? 1 : 0) + (FlagGet(FLAG_SHADOW_K10_BIRD_2) ? 2 : 0);
}


// callnative (like setmultitrainerbattle): Vesper (her Boss bird's version) against the player and Blue.
// .4byte her defeat text
void PW_ShadowSetVesperBattle(struct ScriptContext *ctx)
{
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_PW_SHADOW_K10_VESPER_ZAPDOS + min(VesperBird(), 2);
    TRAINER_BATTLE_PARAM.defeatTextA = (u8 *)ScriptReadWord(ctx);
    TRAINER_BATTLE_PARAM.opponentB = TRAINER_NONE;
    TRAINER_BATTLE_PARAM.defeatTextB = NULL;
    gPartnerTrainerId = TRAINER_PARTNER(PW_BluePartnerTrainer());
}

static bool32 IsVesperBattle(void)
{
    u32 a = TRAINER_BATTLE_PARAM.opponentA;
    return (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        && a >= TRAINER_PW_SHADOW_K10_VESPER_ZAPDOS && a <= TRAINER_PW_SHADOW_K10_VESPER_MOLTRES;
}

// BS_TryTrainerSlideMsgLastOn: when Vesper sends out Naganadel, then her Boss bird
bool32 PW_ShadowBattleSwitchIn(u32 battler)
{
    u32 species;

    if (GetBattlerSide(battler) != B_SIDE_OPPONENT)
        return FALSE;
    species = gBattleMons[battler].species;
    if ((gBattleTypeFlags & BATTLE_TYPE_TRAINER) && TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_G10_VESPER
     && species == SPECIES_ZERAORA && !(sVesperSaid & 4))
    {
        sVesperSaid |= 4;
        memset(sTalk, 0, sizeof(sTalk));
        sTalk[0] = PW_Text_ShadowG10_Zeraora;
        return StartTalk();
    }
    if (!IsVesperBattle())
        return FALSE;
    memset(sTalk, 0, sizeof(sTalk));
    if (species == SPECIES_NAGANADEL && !(sVesperSaid & 1))
    {
        sVesperSaid |= 1;
        sTalk[0] = PW_Text_ShadowK10_Naganadel;
        return StartTalk();
    }
    if ((species == SPECIES_ZAPDOS || species == SPECIES_ARTICUNO || species == SPECIES_MOLTRES) && !(sVesperSaid & 2))
    {
        sVesperSaid |= 2;
        sTalk[0] = PW_Text_ShadowK10_Bird;
        return StartTalk();
    }
    return FALSE;
}

// KantoTimeSkip_RedirectWarp: in later Kanto, Mission 5 still goes down into FireRed's Rocket Hideout (sealed for
// three years; Cipher broke the seal)
bool32 PW_ShadowKeepFireRedMap(u32 group, u32 num)
{
    if (!IsActive(SHADOW_K5) || group != MAP_GROUP(MAP_ROCKET_HIDEOUT_B1F))
        return FALSE;
    return num == MAP_NUM(MAP_ROCKET_HIDEOUT_B1F) || num == MAP_NUM(MAP_ROCKET_HIDEOUT_B2F)
        || num == MAP_NUM(MAP_ROCKET_HIDEOUT_B3F) || num == MAP_NUM(MAP_ROCKET_HIDEOUT_B4F);
}

// ---------------------------------------------------------------------------------------------
// The generated missions' specials

// special, after setwildbattle: the wild Pokémon is a Shadow Pokémon (VAR_0x8004 TRUE: shiny)
void PW_ShadowMakeWildShadow(void)
{
    struct Pokemon *mon = &gEnemyParty[0];
    bool32 shiny = gSpecialVar_0x8004;

    if (shiny)
        SetMonData(mon, MON_DATA_IS_SHINY, &shiny);
    ClearBattleShadowInfo();
    SetBattleShadowInfo(GetMonData(mon, MON_DATA_PERSONALITY), MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    CalculateMonStats(mon);
}

// specialvar: was the wild Shadow Pokémon snagged?
u16 PW_ShadowWildSnagged(void)
{
    return gBattleOutcome == B_OUTCOME_CAUGHT;
}

// specialvar: the Hoenn rival's partner line (PARTNER_PW_SHADOW_RIVAL<tier>_0..5): 3 if the player is May (so the
// rival is Brendan), plus the player's Hoenn starter (VAR_STARTER_MON: 0 Treecko, 1 Torchic, 2 Mudkip); the rival
// leads with the one strong against it
u16 PW_ShadowHoennRival(void)
{
    u32 st = VarGet(VAR_STARTER_MON);
    return (gSaveBlock2Ptr->playerGender == FEMALE ? 3 : 0) + (st <= 2 ? st : 0);
}

// specialvar: Vesper's Lati in Hoenn's Mission 10: 1 Latias, 0 Latios (the one the player didn't choose:
// VAR_ROAMER_POKEMON 0 means the player chose Latias)
u16 PW_ShadowVesperLati(void)
{
    return VarGet(VAR_ROAMER_POKEMON) != 0;
}

// specialvar: Barry's partner line in the Sinnoh missions (PARTNER_PW_SHADOW_BARRY<tier>_0..2): the player's Sinnoh
// starter (VAR_SN_STARTER_MON: 0 Chimchar, 1 Piplup, 2 Turtwig); he leads with the one strong against it
u16 PW_ShadowSinnohBarry(void)
{
    u32 st = VarGet(VAR_SN_STARTER_MON);
    return st <= 2 ? st : 0;
}

// specialvar: the player has a Pokémon with them that was a Shadow Pokémon and was purified (it carries the
// National Ribbon, as PurifyShadowMon gives it). Cyrus notices it at Spear Pillar (Sinnoh Mission 10).
u16 PW_ShadowHasPurifiedMon(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG)
         && !IsMonShadow(mon) && GetMonData(mon, MON_DATA_NATIONAL_RIBBON))
            return TRUE;
    }
    return FALSE;
}

// Vesper's Lati Mega Evolves as it comes out (src/battle_util.c, TryPrimalReversion)
bool32 PW_ShadowForcesMega(u32 trainerId)
{
    return trainerId == TRAINER_PW_SHADOW_H10_VESPER_LATIOS || trainerId == TRAINER_PW_SHADOW_H10_VESPER_LATIAS
        || PW_FrontierForcedMega();     // the Battle Palace's machine
}

// Galar: Cipher's stone made of Wishing Stars Dynamaxes this Pokémon as it comes out, for this many turns (0: no).
// Each one they build lasts longer (src/battle_util.c, TryPrimalReversion)
u32 PW_ShadowForcedDynamax(u32 battler)
{
    static const struct { u16 trainer, species; u8 turns; } sStones[] =
    {
        {TRAINER_PW_SHADOW_G3_GRUNT_E, SPECIES_OBSTAGOON, 1},
        {TRAINER_PW_SHADOW_G6_GRUNT_G, SPECIES_COPPERAJAH, 2},
        {TRAINER_PW_SHADOW_G8_GRUNT_K, SPECIES_CORVIKNIGHT, 3},
        {TRAINER_PW_SHADOW_G10_VESPER, SPECIES_ZERAORA, 3},
    };
    u32 i;

    if (PW_FrontierForcedDynamax(battler))      // the Battle Dome, before its cables are cut (src/pw_frontier.c)
        return 3;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER) || GetBattlerSide(battler) != B_SIDE_OPPONENT
     || !IsMonShadow(GetBattlerMon(battler)))
        return 0;
    for (i = 0; i < ARRAY_COUNT(sStones); i++)
    {
        if (TRAINER_BATTLE_PARAM.opponentA == sStones[i].trainer && gBattleMons[battler].species == sStones[i].species)
        {
            sStoneHeld = TRUE;
            return sStones[i].turns;
        }
    }
    return 0;
}

// a Pokémon snagged from Vesper doesn't keep her stone (Naganadel takes it back, Galar's Mission 10)
bool32 PW_ShadowKeepsStone(void)
{
    return TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_G10_VESPER;
}

// KantoTimeSkip_RedirectWarp: Galar's Spikemuth is there twice (Fly and the Pokémon Center's door lead to the one,
// Route 9 to the other, the same map); while Mission 3 is open, always the one it plays in
bool32 PW_ShadowSpikemuthWarp(struct WarpData *warp)
{
    u32 state;

    if (warp->mapGroup != MAP_GROUP(MAP_POSTWICK_20_SWSH) || warp->mapNum != MAP_NUM(MAP_POSTWICK_20_SWSH))
        return FALSE;
    state = GetMissionState(SHADOW_G3);
    if (state != SHADOW_STATE_OPEN && state != SHADOW_STATE_BUSY && state != SHADOW_STATE_ACTIVE)
        return FALSE;
    warp->mapGroup = MAP_GROUP(MAP_SPIKEMUTH_13_SWSH);
    warp->mapNum = MAP_NUM(MAP_SPIKEMUTH_13_SWSH);
    return TRUE;
}

// specialvar: Hop's partner line in the Galar missions (PARTNER_PW_SHADOW_HOP<tier>_0..2): the player's Galar starter
// (VAR_SWSH_4031: 0 Grookey, 1 Scorbunny, 2 Sobble), as in his own battles
u16 PW_ShadowGalarHop(void)
{
    u32 st = VarGet(VAR_SWSH_4031);
    return st <= 2 ? st : 0;
}

// specialvar: Vesper met in any region's chapter
u16 PW_ShadowMetVesperAny(void)
{
    return FlagGet(FLAG_SHADOW_DONE_START + SHADOW_K10) || FlagGet(FLAG_PW_SHADOW_JOHTO_DONE)
        || FlagGet(FLAG_PW_SHADOW_HOENN_DONE) || FlagGet(FLAG_PW_SHADOW_UNOVA_DONE);
}

// specialvar: Giovanni's Armored Mewtwo seen (Johto's, Sinnoh's or Unova's Mission 10)
u16 PW_ShadowSeenArmor(void)
{
    return FlagGet(FLAG_PW_SHADOW_JOHTO_DONE) || FlagGet(FLAG_PW_SHADOW_SINNOH_DONE) || FlagGet(FLAG_PW_SHADOW_UNOVA_DONE);
}

// specialvar: Silver's starter line, as in his Johto battles (VAR_HNS_STARTER_MON):
// 0 Typhlosion, 1 Feraligatr, 2 Meganium (PARTNER_PW_SHADOW_SILVER_0..2)
u16 PW_ShadowSilverStarter(void)
{
    u32 v = VarGet(VAR_HNS_STARTER_MON);
    return v <= 2 ? v : 0;
}

// specialvar: VAR_0x8004 = a species: does the player have it as a Shadow Pokémon (party or boxes)?
u16 PW_ShadowHasShadowSpecies(void)
{
    u32 i, j, species = gSpecialVar_0x8004;

    for (i = 0; i < PARTY_SIZE; i++)
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == species && IsMonShadow(&gPlayerParty[i]))
            return TRUE;
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
        for (j = 0; j < IN_BOX_COUNT; j++)
            if (GetBoxMonDataAt(i, j, MON_DATA_SPECIES) == species && IsBoxMonShadow(GetBoxedMonPtr(i, j)))
                return TRUE;
    return FALSE;
}

// specialvar: has the player met Johto's Lugia (caught, or beaten in the Whirl Islands)?
u16 PW_ShadowMetLugia(void)
{
    return FlagGet(FLAG_HNS_CAUGHT_LUGIA) || FlagGet(FLAG_HNS_DEFEATED_LUGIA);
}

// Unova chapter: Black's hero who started in Unova (Cheren and Bianca grew up with them)
u16 PW_ShadowUnovaHome(void)
{
    return FlagGet(FLAG_PW_UNOVA_CLEAR) && PW_GetStartRegion() == REGION_UNOVA;
}

// after a battle: none of the party fainted
u16 PW_ShadowNoFaint(void)
{
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        u32 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);
        if (species != SPECIES_NONE && species != SPECIES_EGG && GetMonData(&gPlayerParty[i], MON_DATA_HP) == 0)
            return FALSE;
    }
    return TRUE;
}

// Giovanni met in the Shadow story before (Johto's or Sinnoh's Mission 10)
u16 PW_ShadowMetGiovanni(void)
{
    return FlagGet(FLAG_PW_SHADOW_JOHTO_DONE) || FlagGet(FLAG_PW_SHADOW_SINNOH_DONE);
}

// Vesper met (Kanto's Mission 10 done)
u16 PW_ShadowMetVesper(void)
{
    return FlagGet(FLAG_SHADOW_DONE_START + SHADOW_K10);
}

// Colress's DNA Splicers upgrade: Kyurem, Zekrom and Reshiram (unfused) all in the party
u16 PW_ShadowHasUnityTrio(void)
{
    u32 i, found = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            continue;
        switch (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES))
        {
        case SPECIES_KYUREM:   found |= 1; break;
        case SPECIES_ZEKROM:   found |= 2; break;
        case SPECIES_RESHIRAM: found |= 4; break;
        default: break;
        }
    }
    return found == 7;
}
