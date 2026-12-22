// Pokémon World: visitors. Every region's story starts in its own first town, but a player who
// started somewhere else arrives in the middle of it (World Travel: a harbour, a station or a rooftop).
// The first time they enter such a region, its FLAG_PW_VISITOR_* is set, and the story's early gates
// (scenes that block a player who hasn't had the opening yet) are counted as done. The flag never
// changes after that; every "for visitors" version of a scene checks it.
// Decisions: the "Region Entry Story Map" doc (Q1 visitors, Q3 early gates).

#include "global.h"
#include "kanto_time_skip.h"
#include "battle_setup.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "constants/event_objects.h"
#include "constants/maps.h"
#include "constants/map_types.h"
#include "bw_script.h"
#include "event_data.h"
#include "event_scripts.h"
#include "script.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_calls.h"
#include "regions.h"
#include "starter_choose.h"
#include "string_util.h"
#include "strings.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/vars.h"
#include "unova_time_skip.h"
#include "data/pw_visitor_johto.h"
#include "data/pw_visitor_hoenn.h"
#include "data/pw_visitor_sinnoh.h"
#include "data/pw_visitor_galar.h"
#include "data/pw_visitor_kanto.h"
#include "data/bw_visitor_chapters.h"   // tools/pokemon_world/bw/visitor_chapters.py

static const u16 sVisitorFlags[] =
{
    [REGION_KANTO]  = FLAG_PW_VISITOR_KANTO,
    [REGION_JOHTO]  = FLAG_PW_VISITOR_JOHTO,
    [REGION_HOENN]  = FLAG_PW_VISITOR_HOENN,
    [REGION_SINNOH] = FLAG_PW_VISITOR_SINNOH,
    [REGION_UNOVA]  = FLAG_PW_VISITOR_UNOVA,
    [REGION_GALAR]  = FLAG_PW_VISITOR_GALAR,
};

static const u16 sVisitorStarterFlags[] =
{
    [REGION_KANTO]  = FLAG_PW_VISITOR_STARTER_KANTO,
    [REGION_JOHTO]  = FLAG_PW_VISITOR_STARTER_JOHTO,
    [REGION_HOENN]  = FLAG_PW_VISITOR_STARTER_HOENN,
    [REGION_SINNOH] = FLAG_PW_VISITOR_STARTER_SINNOH,
    [REGION_UNOVA]  = FLAG_PW_VISITOR_STARTER_UNOVA,
    [REGION_GALAR]  = FLAG_PW_VISITOR_STARTER_GALAR,
};

static const u8 *const sRegionNames[] =
{
    [REGION_KANTO]  = COMPOUND_STRING("KANTO"),
    [REGION_JOHTO]  = COMPOUND_STRING("JOHTO"),
    [REGION_HOENN]  = COMPOUND_STRING("HOENN"),
    [REGION_SINNOH] = COMPOUND_STRING("SINNOH"),
    [REGION_UNOVA]  = COMPOUND_STRING("UNOVA"),
    [REGION_GALAR]  = COMPOUND_STRING("GALAR"),
};

// Sinnoh's story counter (VAR_SINNOH_STORY) for a visitor: Rowan's lab comes first (8), whichever way they came in
#define SINNOH_VISITOR_STORY 8

static void RaiseVar(u16 var, u16 value)
{
    if (VarGet(var) < value)
        VarSet(var, value);
}

u16 PW_GetVisitorFlag(enum Region region)
{
    if (region < ARRAY_COUNT(sVisitorFlags))
        return sVisitorFlags[region];
    return 0;
}

bool32 PW_IsVisitor(enum Region region)
{
    u16 flag = PW_GetVisitorFlag(region);
    return flag != 0 && FlagGet(flag);
}

// ---- Unova (Black): the story in order for a visitor (src/data/bw_visitor_chapters.h). The first chapter not
// done is the one being played; the ones after it are dormant: their people aren't on the map and their
// scene scripts don't start. -1: no chapter is held back (not a visitor, later Unova, or all done).
static s32 BwVisitorChapter(void)
{
    u32 c;

    if (!PW_IsVisitor(REGION_UNOVA) || UnovaTimeSkip_IsActive())
        return -1;
    for (c = 0; c < BW_VISITOR_CHAPTERS; c++)
    {
        u16 id = sBwVisitorChapterDone[c].id;
        if (sBwVisitorChapterDone[c].value == 0 ? !FlagGet(FLAG_UNOVA_START + id)
                                                : BwScript_VarGet(id) < sBwVisitorChapterDone[c].value)
            return c;
    }
    return -1;
}

// specialvar-style: the chapter being played, or BW_VISITOR_CHAPTERS when nothing is held back
u32 PW_VisitorUnovaChapter(void)
{
    s32 c = BwVisitorChapter();
    return c < 0 ? BW_VISITOR_CHAPTERS : (u32)c;
}

// ---- Johto, likewise (src/data/pw_visitor_johto.h)
static s32 JohtoChapter(void)
{
    u32 c;

    if (!PW_IsVisitor(REGION_JOHTO))
        return -1;
    for (c = 0; c < JOHTO_CHAPTERS; c++)
        if (VarGet(sJohtoChapters[c].var) < sJohtoChapters[c].done)
            return c;
    return -1;
}

// specialvar: the chapter a visitor is playing, or JOHTO_CHAPTERS when nothing is held back
u16 PW_VisitorJohtoChapter(void)
{
    s32 c = JohtoChapter();
    return c < 0 ? JOHTO_CHAPTERS : c;
}

static bool32 JohtoScriptWaits(const u8 *script)
{
    u32 i;

    if (script == NULL || !PW_IsVisitor(REGION_JOHTO))
        return FALSE;
    if (script == MrPokemonHouse_EventScript_GiveEgg_Hns)               // once Elm has asked
        return VarGet(VAR_NEWBARKTOWN_LABSTATE) != 2 && VarGet(VAR_NEWBARKTOWN_LABSTATE) != 3;
    if (script == NewBarkTown_Lab_Hns_EventScript_PoliceEpisode)        // once they've battled the thief
        return VarGet(VAR_CHERRYGROVE_CITY_STATE) < 4;
    if (script == Route32_Hns_EventScript_BaldingManTriggerLeft || script == Route32_Hns_EventScript_BaldingManTriggerMid
     || script == Route32_Hns_EventScript_BaldingManTriggerRight)       // no roadblock; his gift comes with the Egg
        return !FlagGet(FLAG_RECEIVED_TOGEPI_EGG);
    for (i = 0; i < ARRAY_COUNT(sJohtoScripts); i++)
        if (sJohtoScripts[i].script == script)
            return sJohtoScripts[i].chapter > PW_VisitorJohtoChapter();
    return FALSE;
}

static bool32 JohtoHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i;

    if (!PW_IsVisitor(REGION_JOHTO))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sJohtoFlags); i++)
        if (sJohtoFlags[i].flag == template->flagId)
            return sJohtoFlags[i].chapter > PW_VisitorJohtoChapter();
    return JohtoScriptWaits(template->script);
}

static const u16 sJohtoVisited[][2] =
{
    {MAP_NEW_BARK_TOWN_HNS,  FLAG_VISITED_NEWBARK_TOWN},
    {MAP_CHERRYGROVE_CITY_HNS, FLAG_VISITED_CHERRYGROVE_CITY},
    {MAP_VIOLET_CITY_HNS,    FLAG_VISITED_VIOLET_CITY},
    {MAP_AZALEA_TOWN_HNS,    FLAG_VISITED_AZALEA_TOWN},
    {MAP_GOLDENROD_CITY_HNS, FLAG_VISITED_GOLDENROD_CITY},
    {MAP_ECRUTEAK_CITY_HNS,  FLAG_VISITED_ECRUTEAK_CITY},
    {MAP_OLIVINE_CITY_HNS,   FLAG_VISITED_OLIVINE_CITY},
    {MAP_MAHOGANYTOWN_HNS, FLAG_VISITED_MAHOGANY_TOWN},
};

// On every map load in Johto: the towns' setups (their road triggers may never be walked over), the towns on
// the map, and the story catching up with Gyms beaten ahead of it
static void UpdateJohtoVisitor(void)
{
    u32 i, map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;

    if (!VarGet(VAR_VIOLET_CITY_STATE) || !VarGet(VAR_AZALEA_TOWN_STATE) || !VarGet(VAR_GOLDENROD_CITY_STATE)
     || !VarGet(VAR_ECRUTEAK_CITY_STATE) || !VarGet(VAR_OLIVINE_CITY_STATE) || !VarGet(VAR_MAHOGANY_TOWN_STATE))
        RunScriptImmediately(PW_EventScript_JohtoVisitorSetup);
    for (i = 0; i < ARRAY_COUNT(sJohtoVisited); i++)
        if (sJohtoVisited[i][0] == map)
            FlagSet(sJohtoVisited[i][1]);

    // New Bark's opening (the clock, Mom, the Lass at the exit) is a new Trainer's, not theirs
    RaiseVar(VAR_NEWBARK_TOWN_STATE, VarGet(VAR_NEWBARKTOWN_LABSTATE) >= 5 ? 5 : 3);
    if (VarGet(VAR_NEWBARKTOWN_LABSTATE) < 4)
    {
        FlagSet(FLAG_HIDE_LAB_POLICEMAN);
        FlagSet(FLAG_HIDE_SILVER_NEWBARKTOWN);
        FlagSet(FLAG_HIDE_MOMS_FRIEND);
    }
    // Mr. Pokémon expects them even if they came without passing Cherrygrove's Guide Gent
    if ((VarGet(VAR_NEWBARKTOWN_LABSTATE) == 2 || VarGet(VAR_NEWBARKTOWN_LABSTATE) == 3) && map == MAP_ROUTE30_MR_POKEMONS_HOUSE_HNS)
        RaiseVar(VAR_CHERRYGROVE_CITY_STATE, 1);

    if (VarGet(VAR_AZALEA_TOWN_STATE) == 4 && FlagGet(FLAG_JOHTO_BADGE02_GET))
        VarSet(VAR_AZALEA_TOWN_STATE, 5);
    if (VarGet(VAR_AZALEA_TOWN_STATE) == 6 && FlagGet(FLAG_HNS_RECEIVED_HM_CUT))
        VarSet(VAR_AZALEA_TOWN_STATE, 7);
    if (VarGet(VAR_MAHOGANY_TOWN_STATE) == 14 && FlagGet(FLAG_JOHTO_BADGE07_GET) && PW_VisitorJohtoChapter() == JOHTO_RADIO)
        VarSet(VAR_MAHOGANY_TOWN_STATE, 15);
}

// specialvar: who a visitor to Johto is: 0 not one, 1 the Indigo League's Champion, 2 has been to
// Kanto, 3 has never been there
u16 PW_VisitorJohtoKind(void)
{
    // no check of where they are: the Reception Gate stands in Kanto
    if (!PW_IsVisitor(REGION_JOHTO))
        return 0;
    if (PW_IsRegionClear(REGION_KANTO))
        return 1;
    return PW_GetStartRegion() == REGION_KANTO || PW_IsVisitor(REGION_KANTO) ? 2 : 3;
}

bool8 PW_HasAllJohtoBadges(void)
{
    return PW_CountBadges(REGION_JOHTO) >= 8;
}

// specialvar: Elm's gift, the Pokégear
bool8 PW_VisitorNeedsPokegear(void)
{
    return GetCurrentRegion() == REGION_JOHTO && PW_IsVisitor(REGION_JOHTO) && !FlagGet(FLAG_HNS_RECEIVED_POKENAV);
}

// ---- Hoenn, likewise (src/data/pw_visitor_hoenn.h)
static s32 HoennChapter(void)
{
    u32 c;

    if (!PW_IsVisitor(REGION_HOENN))
        return -1;
    for (c = 0; c < HOENN_CHAPTERS; c++)
        if (sHoennChapters[c].done == 0 ? !FlagGet(sHoennChapters[c].id) : VarGet(sHoennChapters[c].id) < sHoennChapters[c].done)
            return c;
    return -1;
}

// specialvar: the chapter a visitor is playing, or HOENN_CHAPTERS when nothing is held back
u16 PW_VisitorHoennChapter(void)
{
    s32 c = HoennChapter();
    return c < 0 ? HOENN_CHAPTERS : c;
}

static bool32 HoennScriptWaits(const u8 *script)
{
    u32 i;

    if (script == NULL || !PW_IsVisitor(REGION_HOENN))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sHoennScripts); i++)
        if (sHoennScripts[i].script == script)
            return sHoennScripts[i].chapter > PW_VisitorHoennChapter();
    return FALSE;
}

static bool32 HoennHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i;
    u16 flag = template->flagId;

    if (!PW_IsVisitor(REGION_HOENN))
        return FALSE;
    if (flag == FLAG_HIDE_ROUTE_103_RIVAL)              // once Birch has sent them
        return VarGet(VAR_BIRCH_LAB_STATE) != 3;
    if (flag == FLAG_HIDE_MAUVILLE_CITY_WALLY || flag == FLAG_HIDE_MAUVILLE_CITY_WALLYS_UNCLE)
        return VarGet(VAR_PETALBURG_CITY_STATE) < 3 || PW_VisitorHoennChapter() < HOENN_METEOR; // once they've met him
    for (i = 0; i < ARRAY_COUNT(sHoennFlags); i++)
        if (sHoennFlags[i].flag == flag)
            return sHoennFlags[i].chapter > PW_VisitorHoennChapter();
    return HoennScriptWaits(template->script);
}

// On every map load in Hoenn: Littleroot's opening is a new Trainer's, not theirs, and the story catches up
// with Gyms beaten ahead of it
static void UpdateHoennVisitor(void)
{
    u32 chapter, state;

    // the two houses: one is the host's (the player's in a game started here), the other the rival's
    RaiseVar(VAR_LITTLEROOT_INTRO_STATE, 7);
    RaiseVar(VAR_LITTLEROOT_RIVAL_STATE, 4);
    FlagSet(FLAG_RESCUED_BIRCH);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MOM_OUTSIDE);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_TRUCK);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_TRUCK);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_PLAYERS_HOUSE_VIGOROTH_1);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_PLAYERS_HOUSE_VIGOROTH_2);
    if (gSaveBlock2Ptr->playerGender == MALE)
    {
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_SIBLING);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F_POKE_BALL);
    }
    else
    {
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_SIBLING);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_2F_POKE_BALL);
    }

    // a visitor from before Birch sent them to Route 103, whose story hasn't begun
    if (VarGet(VAR_BIRCH_LAB_STATE) == 5 && !FlagGet(FLAG_DEFEATED_RIVAL_ROUTE103) && !VarGet(VAR_PETALBURG_WOODS_STATE))
        VarSet(VAR_BIRCH_LAB_STATE, 3);
    if (VarGet(VAR_BIRCH_LAB_STATE) == 3)
        FlagClear(FLAG_HIDE_ROUTE_103_RIVAL);
    if (VarGet(VAR_BIRCH_LAB_STATE) == 4)
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_RIVAL);
    if (VarGet(VAR_BIRCH_LAB_STATE) < 5)
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_BIRCH);
    if (FlagGet(FLAG_RECEIVED_POKENAV))
        RaiseVar(VAR_REGISTER_BIRCH_STATE, 2);          // his number came with it

    // Norman: they help him with Wally the first time, then his Gym is open. (Badges don't count towards him)
    state = VarGet(VAR_PETALBURG_GYM_STATE);
    if (VarGet(VAR_PETALBURG_CITY_STATE) < 2 && state >= 1 && state <= 5)
        VarSet(VAR_PETALBURG_GYM_STATE, 0);
    else if (VarGet(VAR_PETALBURG_CITY_STATE) >= 3 && state >= 2 && state <= 5)
    {
        VarSet(VAR_PETALBURG_GYM_STATE, 6);
        FlagClear(FLAG_HIDE_PETALBURG_GYM_GREETER);
        FlagSet(FLAG_PETALBURG_MART_EXPANDED_ITEMS);
    }
    // Wattson goes out for New Mauville once Norman is beaten: not before his own Gym is
    if (FlagGet(FLAG_BADGE05_GET) && !FlagGet(FLAG_GOT_TM_THUNDERBOLT_FROM_WATTSON))
    {
        if (FlagGet(FLAG_BADGE03_GET))
        {
            FlagSet(FLAG_HIDE_MAUVILLE_GYM_WATTSON);
            FlagClear(FLAG_HIDE_MAUVILLE_CITY_WATTSON);
        }
        else
        {
            FlagClear(FLAG_HIDE_MAUVILLE_GYM_WATTSON);
            FlagSet(FLAG_HIDE_MAUVILLE_CITY_WATTSON);
        }
    }

    chapter = PW_VisitorHoennChapter();
    // the rival's Go-Goggles in Lavaridge wait until they've met
    if (chapter == HOENN_RIVAL && VarGet(VAR_LAVARIDGE_TOWN_STATE) == 1)
        VarSet(VAR_LAVARIDGE_TOWN_STATE, 0);
    else if (chapter > HOENN_RIVAL && FlagGet(FLAG_BADGE04_GET) && !FlagGet(FLAG_RECEIVED_GO_GOGGLES) && !VarGet(VAR_LAVARIDGE_TOWN_STATE))
        VarSet(VAR_LAVARIDGE_TOWN_STATE, 1);
    // Team Magma comes to Mossdeep, once Tate and Liza are beaten and the story is there
    if (chapter == HOENN_SPACE && FlagGet(FLAG_BADGE07_GET) && !VarGet(VAR_MOSSDEEP_CITY_STATE))
        RunScriptImmediately(PW_EventScript_HoennSpaceStoryRun);
    // Juan beaten before the crisis: Sootopolis is itself again once Wallace has said his piece
    if (chapter == HOENN_CHAPTERS && FlagGet(FLAG_BADGE08_GET) && FlagGet(FLAG_RECEIVED_HM_WATERFALL) && VarGet(VAR_SOOTOPOLIS_CITY_STATE) == 5)
    {
        FlagSet(FLAG_HIDE_SOOTOPOLIS_CITY_RESIDENTS);
        FlagSet(FLAG_HIDE_SOOTOPOLIS_CITY_STEVEN);
        FlagSet(FLAG_HIDE_SOOTOPOLIS_CITY_WALLACE);
        FlagClear(FLAG_HIDE_SOOTOPOLIS_CITY_MAN_1);
        VarSet(VAR_SOOTOPOLIS_CITY_STATE, 6);
    }
}

bool8 PW_HasAllHoennBadges(void)
{
    return PW_CountBadges(REGION_HOENN) >= 8;
}

// ---- Sinnoh, likewise (src/data/pw_visitor_sinnoh.h)
static bool32 SinnohChapterDone(u32 c)
{
    u16 id = sSinnohChapters[c].id;

    if (sSinnohChapters[c].kind == SINNOH_VAR)
        return VarGet(id) >= sSinnohChapters[c].done;
    if (c < SINNOH_LIBRARY && VarGet(VAR_SINNOH_STORY) >= 31)
        return TRUE;        // (a save that was past the library before the chapters came in)
    return sSinnohChapters[c].kind == SINNOH_FLAG ? FlagGet(id) : HasTrainerBeenFought(id);
}

// specialvar: the chapter a visitor is playing, or SINNOH_CHAPTERS when nothing is held back
u16 PW_VisitorSinnohChapter(void)
{
    u32 c;

    if (!PW_IsVisitor(REGION_SINNOH))
        return SINNOH_CHAPTERS;
    for (c = 0; c < SINNOH_CHAPTERS; c++)
        if (!SinnohChapterDone(c))
            break;
    return c;
}

// specialvar: is VAR_0x8004's chapter still to come? (the maps' SNVis blocks: sn_visitor_waits)
bool8 PW_VisitorSinnohWaits(void)
{
    return gSpecialVar_0x8004 > PW_VisitorSinnohChapter();
}

static bool32 SinnohScriptWaits(const u8 *script)
{
    u32 i;

    if (script == NULL || !PW_IsVisitor(REGION_SINNOH))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sSinnohScripts); i++)
        if (sSinnohScripts[i].script == script)
            return sSinnohScripts[i].chapter > PW_VisitorSinnohChapter();
    return FALSE;
}

static bool32 SinnohHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i;

    if (!PW_IsVisitor(REGION_SINNOH))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sSinnohFlags); i++)
        if (sSinnohFlags[i].flag == template->flagId)
            return sSinnohFlags[i].chapter > PW_VisitorSinnohChapter();
    return FALSE;
}

// On every map load in Sinnoh: Twinleaf's opening is a new Trainer's, not theirs, and Roark is in his Gym
static void UpdateSinnohVisitor(void)
{
    static const u16 sOpening[] =
    {
        FLAG_HIDE_LAKE_VERITY_ROWAN, FLAG_HIDE_PLAYER_ROOM_BARRY, FLAG_HIDE_RIVAL_ROOM_BARRY, FLAG_HIDE_HOME_BARRYS_MOM,
        FLAG_HIDE_ROUTE201_BARRY, FLAG_HIDE_ROUTE201_ROWAN, FLAG_HIDE_SANDGEM_BARRY, FLAG_HIDE_SANDGEM_DAWN,
        FLAG_HIDE_SANDGEM_ROWAN, FLAG_HIDE_ROUTE202_DAWN, FLAG_HIDE_MINE_ROARK,
    };
    u32 i, story = VarGet(VAR_SINNOH_STORY);

    for (i = 0; i < ARRAY_COUNT(sOpening); i++)
        FlagSet(sOpening[i]);
    FlagClear(FLAG_HIDE_GYM_ROARK);

    // a visitor from when the story began after Eterna, who hasn't been through its Galactic building
    if (story == 28 && !FlagGet(FLAG_HIDE_ETERNA_GALACTIC))
        VarSet(VAR_SINNOH_STORY, SINNOH_VISITOR_STORY);
    // Barry beaten on Route 203: Team Galactic turns up in Jubilife (Roark's Gym is open, whenever they like)
    else if (story == 17 || story == 18)
        VarSet(VAR_SINNOH_STORY, 19);
    story = VarGet(VAR_SINNOH_STORY);

    // people the original's own scenes would have brought on, or sent away
    if (story == 12)
        FlagClear(FLAG_HIDE_JUBILIFE_DAWN);
    else
        FlagSet(FLAG_HIDE_JUBILIFE_DAWN);
    if (story == 19)
        FlagClear(FLAG_HIDE_JUBILIFE_GRUNTS);
    else
        FlagSet(FLAG_HIDE_JUBILIFE_GRUNTS);
    if (story < 22)
        FlagSet(FLAG_HIDE_WINDWORKS_LOOKER);
    if (story < 21)
        FlagSet(FLAG_HIDE_MEADOW_GRUNTS);
    if (story == 24)
        FlagClear(FLAG_HIDE_ETERNA_BARRY);
    if (story < 25)
        FlagSet(FLAG_HIDE_ETERNA_STATUE);
}

bool8 PW_HasAllSinnohBadges(void)
{
    return PW_CountBadges(REGION_SINNOH) >= 8;
}

// ---- FireRed's Kanto, likewise (src/data/pw_visitor_kanto.h)
static bool32 IsKantoVisitor(void)
{
    return PW_IsVisitor(REGION_KANTO) && !KantoTimeSkip_IsActive();
}

// specialvar: the chapter a visitor is playing, or KANTO_CHAPTERS when nothing is held back
u16 PW_VisitorKantoChapter(void)
{
    u32 c;

    if (!IsKantoVisitor() || FlagGet(FLAG_KT_SYS_GAME_CLEAR))
        return KANTO_CHAPTERS;
    for (c = 0; c < KANTO_CHAPTERS; c++)
    {
        u16 id = sKantoChapters[c].done;
        if (sKantoChapters[c].min ? VarGet(id) < sKantoChapters[c].min : !FlagGet(id))
            break;
    }
    return c;
}

static bool32 KantoScriptWaits(const u8 *script)
{
    u32 i;

    if (script == NULL || !IsKantoVisitor())
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sKantoScripts); i++)
        if (sKantoScripts[i].script == script)
            return sKantoScripts[i].chapter > PW_VisitorKantoChapter();
    return FALSE;
}

static bool32 KantoHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i;

    if (GetCurrentRegion() != REGION_KANTO || !IsKantoVisitor())
        return FALSE;
    if (template->script == SaffronCity_EventScript_RocketGrunt3)
        return TRUE;        // he stands in Saffron Gym's doorway: Gyms are open in any order
    for (i = 0; i < ARRAY_COUNT(sKantoFlags); i++)
        if (sKantoFlags[i].flag == template->flagId)
            return sKantoFlags[i].chapter > PW_VisitorKantoChapter();
    return FALSE;
}

// on every map load
static void UpdateKantoVisitor(void)
{
    RaiseVar(VAR_MAP_SCENE_VIRIDIAN_CITY_OLD_MAN, 2);       // no lesson in catching Pokémon
    RaiseVar(VAR_MAP_SCENE_PEWTER_CITY, 2);                 // nor a walk to the Gym, nor Running Shoes
    RaiseVar(VAR_MAP_SCENE_PALLET_TOWN_PLAYERS_HOUSE_2F, 1);
    if (FlagGet(FLAG_GOT_SS_TICKET))
        RaiseVar(VAR_MAP_SCENE_ROUTE24, 1);                 // (Bill's visit sends the bridge's Rocket away)
    if (FlagGet(FLAG_PW_VISITOR_STARTER_KANTO))
    {
        RaiseVar(VAR_MAP_SCENE_ROUTE22, 1);                 // Blue waits there
        RaiseVar(VAR_MAP_SCENE_PALLET_TOWN_RIVALS_HOUSE, 1); // and Daisy has a Town Map for them
    }
}

// ---- Galar, likewise (src/data/pw_visitor_galar.h)
static bool32 GalarChapterDone(u32 c)
{
    u16 id = sGalarChapters[c].done;
    return GetVarPointer(id) != NULL ? VarGet(id) != 0 : FlagGet(id);
}

// specialvar: the chapter a visitor is playing, or GALAR_CHAPTERS when nothing is held back
u16 PW_VisitorGalarChapter(void)
{
    u32 c;

    if (!PW_IsVisitor(REGION_GALAR) || FlagGet(FLAG_SWSH_082C))
        return GALAR_CHAPTERS;
    for (c = 0; c < GALAR_CHAPTERS; c++)
        if (!GalarChapterDone(c))
            break;
    return c;
}

static bool32 GalarChapterWaits(u32 chapter)
{
    u32 cur = PW_VisitorGalarChapter();

    if (chapter == GALAR_NEVER || chapter > cur)
        return TRUE;
    return cur < GALAR_CHAPTERS && sGalarChapters[chapter].badge != 0 && !FlagGet(sGalarChapters[chapter].badge);
}

static bool32 GalarScriptWaits(const u8 *script)
{
    u32 i;

    if (script == NULL || !PW_IsVisitor(REGION_GALAR))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sGalarScripts); i++)
        if (sGalarScripts[i].script == script)
            return GalarChapterWaits(sGalarScripts[i].chapter);
    return FALSE;
}

static bool32 GalarHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i, map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;

    if (!PW_IsVisitor(REGION_GALAR) || GetCurrentRegion() != REGION_GALAR)
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sGalarFlags); i++)
        if (sGalarFlags[i].flag == template->flagId && (sGalarFlags[i].map == 0 || sGalarFlags[i].map == map))
            return GalarChapterWaits(sGalarFlags[i].chapter);
    return FALSE;
}

// specialvar (Wyndon Stadium's desk): 0 the Champion Cup is open to them, 1 the story isn't there yet, 2 Badges missing
u16 PW_VisitorGalarCup(void)
{
    if (!PW_IsVisitor(REGION_GALAR))
        return 0;
    if (PW_VisitorGalarChapter() < GALAR_CUP)
        return 1;
    return PW_CountBadges(REGION_GALAR) >= 8 ? 0 : 2;
}

// specialvar: Magnolia's gift, the Rotom Phone
bool8 PW_VisitorNeedsRotomPhone(void)
{
    return GetCurrentRegion() == REGION_GALAR && PW_IsVisitor(REGION_GALAR) && !PW_OwnsDevice(DEVICE_ROTOM_PHONE);
}

// specialvar: Rowan's gift, the Pokétch
bool8 PW_VisitorNeedsPoketch(void)
{
    return GetCurrentRegion() == REGION_SINNOH && PW_IsVisitor(REGION_SINNOH) && !FlagGet(FLAG_SN_RECEIVED_POKENAV);
}

// specialvar: Birch's gift, the PokéNav
bool8 PW_VisitorNeedsPokenav(void)
{
    return GetCurrentRegion() == REGION_HOENN && PW_IsVisitor(REGION_HOENN) && !FlagGet(FLAG_RECEIVED_POKENAV);
}

// specialvar: whose welcome it is: Johto's by PW_VisitorJohtoKind (1-3), 4 Hoenn's, 5 Sinnoh's, 6 Galar's, 7 Kanto's, 0 the common one
u16 PW_VisitorWelcomeKind(void)
{
    switch (GetCurrentRegion())
    {
    case REGION_JOHTO: return PW_VisitorJohtoKind();
    case REGION_HOENN: return 4;
    case REGION_SINNOH: return 5;
    case REGION_GALAR: return 6;
    case REGION_KANTO: return 7;
    default:           return 0;
    }
}

// Spawning an object: a dormant chapter's person stays away (src/event_object_movement.c)
bool32 PW_VisitorHidesObject(const struct ObjectEventTemplate *template)
{
    u32 i;
    s32 cur;
    u16 flag = template->flagId;

    if (JohtoHidesObject(template) || HoennHidesObject(template) || SinnohHidesObject(template) || GalarHidesObject(template) || KantoHidesObject(template))
        return TRUE;
    if (flag < FLAG_UNOVA_START + 0x1F0 || flag > FLAG_UNOVA_START + 0x400)
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sBwVisitorChapterFlags); i++)
    {
        if (FLAG_UNOVA_START + sBwVisitorChapterFlags[i][0] != flag)
            continue;
        cur = BwVisitorChapter();
        return cur >= 0 && sBwVisitorChapterFlags[i][1] > cur;
    }
    return FALSE;
}

// A map's on-frame scene or a walk-on trigger: does it start a dormant chapter's scene?
// (src/script.c MapHeaderCheckScriptTable, src/field_control_avatar.c TryStartCoordEventScript)
bool32 PW_VisitorScriptDormant(const u8 *script)
{
    extern void Script_BwScript(struct ScriptContext *ctx);
    u32 i, key;
    s32 cur;

    if (JohtoScriptWaits(script) || HoennScriptWaits(script) || SinnohScriptWaits(script) || GalarScriptWaits(script) || KantoScriptWaits(script))
        return TRUE;
    if (script == NULL || !Script_MatchesCallNative(script, Script_BwScript, FALSE))
        return FALSE;
    cur = BwVisitorChapter();
    if (cur < 0)
        return FALSE;
    key = ((u32)(script[5] | (script[6] << 8)) << 16) | (script[7] | (script[8] << 8));
    for (i = 0; i < ARRAY_COUNT(sBwVisitorChapterScripts); i++)
        if (sBwVisitorChapterScripts[i][0] == key)
            return (s32)sBwVisitorChapterScripts[i][1] > cur;
    return FALSE;
}

// specialvar: is the player a visitor to the region they're in?
bool8 PW_IsVisitorHere(void)
{
    return PW_IsVisitor(GetCurrentRegion());
}

static void CountEarlyGatesAsDone(enum Region region)
{
    switch (region)
    {
    case REGION_KANTO:
        // Viridian's old man lies across Route 2 until Oak's Pokédex: he's up (UpdateKantoVisitor). Cerulean's exits (the Slowbro south, the policeman) are opened by its
        // own map script (CeruleanCity_OnTransition).
        // Oak's Route 1 stop is past; he's in his lab for the visitor scene (Blue isn't: his scenes are
        // the rival battles, designed apart); Viridian's Mart has no parcel waiting
        RaiseVar(VAR_MAP_SCENE_PALLET_TOWN_OAK, 1);
        RaiseVar(VAR_MAP_SCENE_VIRIDIAN_CITY_MART, 2);
        FlagClear(FLAG_HIDE_OAK_IN_HIS_LAB);
        FlagSet(FLAG_HIDE_RIVAL_IN_LAB);
        break;
    case REGION_HOENN:
        // Littleroot's "you need a Pokémon" trigger and Birch's Route 101 rescue are past;
        // Oldale's path west is open (Birch's Pokédex)
        RaiseVar(VAR_LITTLEROOT_TOWN_STATE, 4);
        RaiseVar(VAR_ROUTE101_STATE, 3);
        FlagSet(FLAG_HIDE_ROUTE_101_BIRCH_ZIGZAGOON_BATTLE);
        FlagSet(FLAG_HIDE_ROUTE_101_BIRCH_STARTERS_BAG);
        FlagSet(FLAG_ADVENTURE_STARTED);
        RaiseVar(VAR_OLDALE_TOWN_STATE, 1);
        break;
    case REGION_SINNOH:
        // Route 201's grass lets them through, and the story starts at Rowan's lab
        VarSet(VAR_SINNOH_HAS_POKEMON, 1);
        RaiseVar(VAR_SINNOH_STORY, SINNOH_VISITOR_STORY);
        break;
    case REGION_UNOVA:
        // Black's opening in Nuvema (house, Bianca's house, Juniper's lab, her Route 1 lesson) is
        // past; the rest of Unova's towns keep their own scenes, each waiting on its own value
        BwScript_SkipUnovaOpening();
        BwScript_VisitorOpeningDone();
        break;
    case REGION_GALAR:
        // the SwSh hack's opening (FireRed's Oak's-lab var): Leon's starters in Postwick and the
        // scenes after them are past (9, as after Wedgehurst's lab)
        RaiseVar(VAR_SWSH_4055, 9);
        break;
    case REGION_JOHTO:
        // (UpdateJohtoVisitor, on every map load)
        break;
    default:
        break;
    }
}

// On every map load (LoadMapFromWarp, LoadMapFromCameraTransition)
void PW_UpdateVisitor(void)
{
    enum Region region = GetCurrentRegion();
    u16 flag = PW_GetVisitorFlag(region);

    if (region == REGION_UNOVA && FlagGet(FLAG_PW_VISITOR_UNOVA) && !UnovaTimeSkip_IsActive())
        BwScript_VisitorOpeningDone();   // (saves from before these were skipped, too)
    if (region == REGION_KANTO && FlagGet(FLAG_PW_VISITOR_KANTO))
        UpdateKantoVisitor();
    if (region == REGION_JOHTO && FlagGet(FLAG_PW_VISITOR_JOHTO))
        UpdateJohtoVisitor();
    if (region == REGION_HOENN && FlagGet(FLAG_PW_VISITOR_HOENN))
        UpdateHoennVisitor();
    if (region == REGION_SINNOH && FlagGet(FLAG_PW_VISITOR_SINNOH))
        UpdateSinnohVisitor();
    if (flag == 0 || FlagGet(flag) || region == PW_GetStartRegion())
        return;
    // Not during a new game's intro, before the first Pokémon. (Or a Pokémon in the party: a save that
    // reached a region without FLAG_SYS_POKEMON_GET, such as a Kanto debug save, still counts.)
    if (!FlagGet(FLAG_SYS_POKEMON_GET) && GetMonData(&gPlayerParty[0], MON_DATA_SPECIES) == SPECIES_NONE)
        return;
    FlagSet(flag);
    CountEarlyGatesAsDone(region);
    if (region == REGION_KANTO)
        UpdateKantoVisitor();
    if (region == REGION_JOHTO)
        UpdateJohtoVisitor();
    if (region == REGION_HOENN)
        UpdateHoennVisitor();
    if (region == REGION_SINNOH)
        UpdateSinnohVisitor();
}

// The starter bag (ChooseStarter, CB2_GiveStarter) offers grass, fire, water: 0, 1, 2. Each region keeps
// the choice in its own var, numbered the way its own scripts number it, so its rival's team follows it.
static u16 sLastStarterChoice;

void PW_StoreStarterChoice(u16 choice)
{
    static const u8 sKantoOrder[] = {0, 2, 1};  // FireRed: 0 Bulbasaur, 1 Squirtle, 2 Charmander

    if (choice > 2)
        choice = 0;
    sLastStarterChoice = choice;
    switch (GetCurrentRegion())
    {
    case REGION_SINNOH:
        VarSet(VAR_SN_STARTER_MON, choice);
        break;
    case REGION_KANTO:
        VarSet(VAR_KT_STARTER_MON, sKantoOrder[choice]);
        break;
    case REGION_UNOVA:  // Black's work value 0x4030 (0 Snivy, 1 Tepig, 2 Oshawott) and its "has a starter" flag
        VarSet(VAR_UNOVA_START + 0x30, choice);
        FlagSet(FLAG_UNOVA_START + 0x961);
        break;
    case REGION_GALAR:  // the SwSh hack's starter (FireRed's VAR_STARTER_MON): 0 Grookey, 1 Scorbunny, 2 Sobble
        VarSet(VAR_SWSH_4031, choice);
        break;
    case REGION_JOHTO:  // Heart & Soul: 0 Chikorita, 1 Cyndaquil, 2 Totodile
        VarSet(VAR_HNS_STARTER_MON, choice);
        FlagSet(FLAG_JOHTO_GOT_STARTER);
        break;
    default:
        VarSet(VAR_STARTER_MON, choice);
        break;
    }
}

// specialvar: should the professor's visitor scene play here? A visitor to this region who hasn't had
// a starter from its professor yet. Also buffers the player's home region in STR_VAR_1.
bool8 PW_VisitorStarterSceneReady(void)
{
    enum Region region = GetCurrentRegion();
    enum Region home = PW_GetStartRegion();

    if (home < ARRAY_COUNT(sRegionNames) && sRegionNames[home] != NULL)
        StringCopy(gStringVar1, sRegionNames[home]);
    else
        StringCopy(gStringVar1, COMPOUND_STRING("far away"));
    if (!PW_IsVisitor(region) || region >= ARRAY_COUNT(sVisitorStarterFlags))
        return FALSE;
    return !FlagGet(sVisitorStarterFlags[region]);
}

// special, after ChooseStarter in the visitor scene: marks the starter as given; STR_VAR_1 = its species,
// VAR_RESULT = MON_GIVEN_TO_PARTY or _PC, VAR_0x8004 = its party slot (for the nickname)
void PW_AfterVisitorStarter(void)
{
    enum Region region = GetCurrentRegion();

    if (region < ARRAY_COUNT(sVisitorStarterFlags) && sVisitorStarterFlags[region] != 0)
        FlagSet(sVisitorStarterFlags[region]);
    gSpecialVar_Result = gSpecialVar_0x8005;
    gSpecialVar_0x8004 = CalculatePlayerPartyCount() - 1;
    StringCopy(gStringVar1, GetSpeciesName(GetStarterPokemon(sLastStarterChoice)));
}

// ---- The welcome: the first step a visitor takes in a region whose professor they haven't met, the
// professor comes to meet them ("heard a Champion was coming"), and offers to take them to the lab, or
// marks the lab's town on their map (data/scripts/pw_visitor.inc PW_EventScript_VisitorWelcome).
#define LOCALID_PW_VISITOR_PROF 0x72

struct VisitorWelcome
{
    u8 region;
    u16 welcomeFlag;
    u16 gfx;
    u16 labMap;
    s8 labX, labY;
    u16 townFlag;         // the town on the map (Fly)
    const u8 *prof;
    const u8 *town;
};

static const struct VisitorWelcome sWelcomes[] =
{
    {REGION_UNOVA, FLAG_PW_VISITOR_WELCOME_UNOVA, OBJ_EVENT_GFX_UNOVA_OBJ105, MAP_UNOVA_NUVEMA_TOWN_JUNIPERS_LAB, 4, 10,
     FLAG_UNOVA_VISITED_NUVEMA_TOWN, COMPOUND_STRING("PROF. JUNIPER"), COMPOUND_STRING("NUVEMA TOWN")},
    {REGION_JOHTO, FLAG_PW_VISITOR_WELCOME_JOHTO, OBJ_EVENT_GFX_HNS_PROF_ELM, MAP_NEW_BARK_TOWN_LAB_HNS, 6, 11,
     FLAG_VISITED_NEWBARK_TOWN, COMPOUND_STRING("PROF. ELM"), COMPOUND_STRING("NEW BARK TOWN")},
    {REGION_HOENN, FLAG_PW_VISITOR_WELCOME_HOENN, OBJ_EVENT_GFX_PROF_BIRCH, MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, 6, 11,
     FLAG_VISITED_LITTLEROOT_TOWN, COMPOUND_STRING("PROF. BIRCH"), COMPOUND_STRING("LITTLEROOT TOWN")},
    {REGION_SINNOH, FLAG_PW_VISITOR_WELCOME_SINNOH, OBJ_EVENT_GFX_SINNOH_ROWAN, MAP_SANDGEM_TOWN_POKEMON_LAB, 6, 11,
     FLAG_SINNOH_VISITED_SANDGEM_TOWN, COMPOUND_STRING("PROF. ROWAN"), COMPOUND_STRING("SANDGEM TOWN")},
    {REGION_GALAR, FLAG_PW_VISITOR_WELCOME_GALAR, OBJ_EVENT_GFX_SWSH_BILL, MAP_ROUTE_2_1_SWSH, 10, 17,
     0, COMPOUND_STRING("PROF. MAGNOLIA"), COMPOUND_STRING("WEDGEHURST")},
    {REGION_KANTO, FLAG_PW_VISITOR_WELCOME_KANTO, OBJ_EVENT_GFX_PROF_OAK, MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB, 6, 11,
     FLAG_WORLD_MAP_PALLET_TOWN, COMPOUND_STRING("PROF. OAK"), COMPOUND_STRING("PALLET TOWN")},
};

static EWRAM_DATA s16 sProfFromX = 0;
static EWRAM_DATA s16 sProfFromY = 0;

static const struct VisitorWelcome *WelcomeHere(void)
{
    u32 i;
    enum Region region = GetCurrentRegion();

    for (i = 0; i < ARRAY_COUNT(sWelcomes); i++)
        if (sWelcomes[i].region == region)
            return &sWelcomes[i];
    return NULL;
}

static bool32 WelcomePending(const struct VisitorWelcome *w)
{
    if (w == NULL || !PW_IsVisitor(w->region) || FlagGet(w->welcomeFlag) || FlagGet(sVisitorStarterFlags[w->region]))
        return FALSE;
    if (w->region == REGION_UNOVA && UnovaTimeSkip_IsActive())
        return FALSE;       // later Unova has its own arrival (Black 2's)
    if (w->region == REGION_KANTO && (KantoTimeSkip_IsActive() || FlagGet(FLAG_PW_OAK_KIDNAPPED)
     || GetKantoSubregion(gMapHeader.regionMapSectionId) != KANTO_SUBREGION_KANTO))
        return FALSE;       // not in the later Kanto, while Vesper has Oak, or on the Sevii Islands
    return TRUE;
}

static bool32 FindVisitorWalkerSpot(s16 *bestX, s16 *bestY);

// on a step (src/field_control_avatar.c)
bool8 PW_TryVisitorWelcome(void)
{
    const struct VisitorWelcome *w = WelcomeHere();
    s16 x, y;

    if (!WelcomePending(w))
        return FALSE;
    if (gMapHeader.regionMapSectionId == Overworld_GetMapHeaderByGroupAndId(w->labMap >> 8, w->labMap & 0xFF)->regionMapSectionId)
    {
        FlagSet(w->welcomeFlag);   // already in the professor's town: the lab is right here
        return FALSE;
    }
    if (gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return FALSE;       // outdoors only: they come walking up
    if (!FindVisitorWalkerSpot(&x, &y))
        return FALSE;       // no room for them to walk up here: on a later step
    StringCopy(gStringVar1, w->town);
    PW_VisitorBufferTitle();        // {STR_VAR_2} becomes "CHAMPION from KANTO"
    StringCopy(gStringVar4, gStringVar2);
    StringCopy(gStringVar2, gStringVar3);
    StringAppend(gStringVar2, COMPOUND_STRING(" from "));
    StringAppend(gStringVar2, gStringVar4);
    StringCopy(gStringVar3, w->prof);
    ScriptContext_SetupScript(PW_EventScript_VisitorWelcome);
    return TRUE;
}

static bool32 ProfCanStand(s16 x, s16 y, u8 elevation)
{
    u8 e = MapGridGetElevationAt(x, y);
    u32 behavior = MapGridGetMetatileBehaviorAt(x, y);

    if (MapGridGetCollisionAt(x, y))
        return FALSE;
    if (e != elevation && e != 0 && e != 15)
        return FALSE;
    if (MetatileBehavior_IsSurfableWaterOrUnderwater(behavior) || MetatileBehavior_IsJumpSouth(behavior)
     || MetatileBehavior_IsJumpNorth(behavior) || MetatileBehavior_IsJumpEast(behavior)
     || MetatileBehavior_IsJumpWest(behavior))
        return FALSE;
    return GetObjectEventIdByXY(x, y) == OBJECT_EVENTS_COUNT;
}

// The farthest clear tile (up to 8) in a straight line from the player; FALSE if there's none
static bool32 FindVisitorWalkerSpot(s16 *bestX, s16 *bestY)
{
    static const s8 dirs[4][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};
    s16 px, py;
    u32 d, i, best = 0;
    u8 elevation = gObjectEvents[gPlayerAvatar.objectEventId].currentElevation;

    PlayerGetDestCoords(&px, &py);
    for (i = 0; i < 4; i++)
    {
        for (d = 1; d <= 8; d++)
            if (!ProfCanStand(px + dirs[i][0] * d, py + dirs[i][1] * d, elevation))
                break;
        d--;
        if (d >= 2 && d > best)
        {
            best = d;
            *bestX = px + dirs[i][0] * d;
            *bestY = py + dirs[i][1] * d;
        }
    }
    return best != 0;
}

// Someone appears there, to walk up to the player; FALSE if there's no room (they only talk)
static bool32 SpawnVisitorWalker(u16 gfx)
{
    s16 x, y;

    if (!FindVisitorWalkerSpot(&x, &y))
        return FALSE;
    sProfFromX = x - MAP_OFFSET;
    sProfFromY = y - MAP_OFFSET;
    SpawnSpecialObjectEventParameterized(gfx, MOVEMENT_TYPE_FACE_DOWN, LOCALID_PW_VISITOR_PROF, x, y, gObjectEvents[gPlayerAvatar.objectEventId].currentElevation);
    return TRUE;
}

// specialvar: the professor, for the welcome
bool8 PW_VisitorWelcomeSpawn(void)
{
    const struct VisitorWelcome *w = WelcomeHere();
    return w != NULL && SpawnVisitorWalker(w->gfx);
}

// specialvar: Bianca, as she and Cheren meet the visitor in Accumula
bool8 PW_VisitorBiancaSpawn(void)
{
    return SpawnVisitorWalker(OBJ_EVENT_GFX_UNOVA_OBJ134);
}

// specialvar: {STR_VAR_2} the visitor's home region, {STR_VAR_3} what they are there; TRUE if its Champion
bool8 PW_VisitorBufferTitle(void)
{
    enum Region home = PW_GetStartRegion();
    bool32 champion = PW_IsRegionClear(home);

    StringCopy(gStringVar2, home < ARRAY_COUNT(sRegionNames) && sRegionNames[home] != NULL ? sRegionNames[home] : COMPOUND_STRING("far away"));
    StringCopy(gStringVar3, champion ? COMPOUND_STRING("CHAMPION") : COMPOUND_STRING("TRAINER"));
    return champion;
}

// specialvar: Juniper's gift, the Xtransceiver: does the visitor still need one?
bool8 PW_VisitorNeedsXtransceiver(void)
{
    return GetCurrentRegion() == REGION_UNOVA && !UnovaTimeSkip_IsActive() && PW_IsVisitor(REGION_UNOVA)
        && !PW_OwnsDevice(DEVICE_XTRANSCEIVER);
}

// specialvar (the end of Route 1): 0 no Xtransceiver yet, 1 Juniper calls on it, 2 her call has nothing to say
// any more (Team Plasma's speech in Accumula is over)
u16 PW_VisitorJuniperCallReady(void)
{
    if (BwScript_VarGet(0x407A) >= 3)
        return 2;
    if (!PW_OwnsDevice(DEVICE_XTRANSCEIVER))
        return 0;
    PW_CallOnDevice(DEVICE_XTRANSCEIVER);
    return 1;
}

// special: VAR_0x8008/0x8009 = where the professor came from, to walk back
void PW_VisitorWelcomeProfSpot(void)
{
    gSpecialVar_0x8008 = sProfFromX;
    gSpecialVar_0x8009 = sProfFromY;
}

// special: the welcome is over; YES (VAR_RESULT) sets the warp to the lab, NO marks the town on the map
void PW_VisitorWelcomeDone(void)
{
    const struct VisitorWelcome *w = WelcomeHere();

    if (w == NULL)
        return;
    FlagSet(w->welcomeFlag);
    if (w->townFlag != 0)       // (Galar has Flying Taxis; Wedgehurst's always runs)
        FlagSet(w->townFlag);
    if (gSpecialVar_Result == 1)   // YES
        SetWarpDestination(w->labMap >> 8, w->labMap & 0xFF, WARP_ID_NONE, w->labX, w->labY);
}

// specialvar (the gate to Route 10, data/scripts/pw_visitor.inc): a visitor's League waits until they've
// seen Unova's story through (the owner: gyms in any order, but an excuse to keep them out of the League)
bool8 PW_VisitorLeagueClosed(void)
{
    s32 chapter = BwVisitorChapter();
    return chapter >= 0 && chapter < BW_VISITOR_CHAPTERS;
}

// specialvar (the lab): did the professor already meet the player on arrival?
bool8 PW_VisitorWasWelcomed(void)
{
    const struct VisitorWelcome *w = WelcomeHere();
    return w != NULL && FlagGet(w->welcomeFlag);
}

// On a step (src/field_control_avatar.c): Elm calls a visitor as each chapter of Johto's story opens, so they know
// where to go next. Two of them are the game's own calls (the Radio Tower, Elm's Master Ball), wherever they are.
static u32 GetHint(u16 firstFlag)
{
    u32 i, h = 0;
    for (i = 0; i < 4; i++)
        h |= FlagGet(firstFlag + i) << i;
    return h;
}

static void SetHint(u16 firstFlag, u32 chapter)
{
    u32 i;
    for (i = 0; i < 4; i++)
    {
        if (chapter & (1 << i))
            FlagSet(firstFlag + i);
        else
            FlagClear(firstFlag + i);
    }
}

// Birch, likewise, for Hoenn
static bool32 TryHoennCall(void)
{
    static const u8 *const sCalls[] =
    {
        PW_EventScript_HoennCall2,
        PW_EventScript_HoennCall3,
        PW_EventScript_HoennCall4,
        PW_EventScript_HoennCall5,
        PW_EventScript_HoennCall6,
        PW_EventScript_HoennCall7,
        PW_EventScript_HoennCall8,
        PW_EventScript_HoennCall9,
        PW_EventScript_HoennCall10,
        PW_EventScript_HoennCall11,
        PW_EventScript_HoennCall12,
        PW_EventScript_HoennCall13,
    };
    u32 chapter;

    if (!PW_IsVisitor(REGION_HOENN) || !FlagGet(FLAG_PW_VISITOR_STARTER_HOENN) || !FlagGet(FLAG_RECEIVED_POKENAV)
     || gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND || gMapHeader.mapType == MAP_TYPE_UNDERWATER)
        return FALSE;
    chapter = PW_VisitorHoennChapter();
    if (chapter < HOENN_GOODS || GetHint(FLAG_PW_HOENN_HINT_START) >= chapter || FlagGet(FLAG_SYS_GAME_CLEAR))
        return FALSE;
    SetHint(FLAG_PW_HOENN_HINT_START, chapter);
    PW_CallOnDevice(DEVICE_POKENAV);
    ScriptContext_SetupScript(sCalls[chapter - HOENN_GOODS]);
    return TRUE;
}

static bool32 TrySinnohCall(void)
{
    static const u8 *const sCalls[] =
    {
        PW_EventScript_SinnohCall4,
        PW_EventScript_SinnohCall5,
        PW_EventScript_SinnohCall6,
        PW_EventScript_SinnohCall7,
        PW_EventScript_SinnohCall8,
        PW_EventScript_SinnohCall9,
        PW_EventScript_SinnohCall10,
        PW_EventScript_SinnohCall11,
        PW_EventScript_SinnohCall12,
        PW_EventScript_SinnohCall13,
        PW_EventScript_SinnohCall14,
        PW_EventScript_SinnohCall15,
        PW_EventScript_SinnohCall16,
    };
    u32 chapter;

    if (!PW_IsVisitor(REGION_SINNOH) || !FlagGet(FLAG_PW_VISITOR_STARTER_SINNOH) || !FlagGet(FLAG_SN_RECEIVED_POKENAV)
     || gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return FALSE;
    chapter = PW_VisitorSinnohChapter();
    if (chapter < SINNOH_JUBILIFE || FlagGet(FLAG_SN_GAME_CLEAR)
     || GetHint(FLAG_PW_SINNOH_HINT_START) >= chapter - 1)          // (chapter - 1: 16 of them don't fit in 4 bits)
        return FALSE;
    SetHint(FLAG_PW_SINNOH_HINT_START, chapter - 1);
    PW_CallOnDevice(DEVICE_POKETCH);
    ScriptContext_SetupScript(sCalls[chapter - SINNOH_JUBILIFE]);
    return TRUE;
}

static bool32 TryGalarCall(void)
{
    static const u8 *const sCalls[] =
    {
        PW_EventScript_GalarCall2,
        PW_EventScript_GalarCall3,
        PW_EventScript_GalarCall4,
        PW_EventScript_GalarCall5,
        PW_EventScript_GalarCall6,
        PW_EventScript_GalarCall7,
        PW_EventScript_GalarCall8,
        PW_EventScript_GalarCall9,
        PW_EventScript_GalarCall10,
        PW_EventScript_GalarCall11,
        PW_EventScript_GalarCall12,
        PW_EventScript_GalarCall13,
        PW_EventScript_GalarCall14,
        PW_EventScript_GalarCall15,
        PW_EventScript_GalarCall16,
        PW_EventScript_GalarCall17,
        PW_EventScript_GalarCall18,
        PW_EventScript_GalarCall19,
        PW_EventScript_GalarCall20,
        PW_EventScript_GalarCall21,
    };
    u32 i, chapter, told = 0;

    if (!PW_IsVisitor(REGION_GALAR) || !FlagGet(FLAG_PW_VISITOR_STARTER_GALAR) || !PW_OwnsDevice(DEVICE_ROTOM_PHONE)
     || gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return FALSE;
    chapter = PW_VisitorGalarChapter();
    for (i = 0; i < 5; i++)
        told |= FlagGet(FLAG_PW_GALAR_HINT_START + i) << i;
    if (chapter < GALAR_REGISTER || chapter >= GALAR_CHAPTERS || told >= chapter)
        return FALSE;
    for (i = 0; i < 5; i++)
    {
        if (chapter & (1 << i))
            FlagSet(FLAG_PW_GALAR_HINT_START + i);
        else
            FlagClear(FLAG_PW_GALAR_HINT_START + i);
    }
    PW_CallOnDevice(DEVICE_ROTOM_PHONE);
    ScriptContext_SetupScript(sCalls[chapter - GALAR_REGISTER]);
    return TRUE;
}

// Kanto has no device of its own: Oak rings whichever one they carry
static bool32 TryKantoCall(void)
{
    static const u8 *const sCalls[] =
    {
        PW_EventScript_KantoCall2,
        PW_EventScript_KantoCall3,
        PW_EventScript_KantoCall4,
        PW_EventScript_KantoCall5,
        PW_EventScript_KantoCall6,
        PW_EventScript_KantoCall7,
        PW_EventScript_KantoCall8,
        PW_EventScript_KantoCall9,
        PW_EventScript_KantoCall10,
        PW_EventScript_KantoCall11,
        PW_EventScript_KantoCall12,
    };
    u32 chapter, device;

    if (!IsKantoVisitor() || !FlagGet(FLAG_PW_VISITOR_STARTER_KANTO) || FlagGet(FLAG_PW_OAK_KIDNAPPED)
     || gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return FALSE;
    chapter = PW_VisitorKantoChapter();
    if (chapter < KANTO_CERULEAN || chapter >= KANTO_CHAPTERS || GetHint(FLAG_PW_KANTO_HINT_START) >= chapter)
        return FALSE;
    for (device = 0; device < DEVICE_COUNT; device++)
        if (PW_OwnsDevice(device))
            break;
    if (device == DEVICE_COUNT)
        return FALSE;
    SetHint(FLAG_PW_KANTO_HINT_START, chapter);
    PW_CallOnDevice(device);
    ScriptContext_SetupScript(sCalls[chapter - KANTO_CERULEAN]);
    return TRUE;
}

bool8 PW_TryVisitorCall(void)
{
    static const u8 *const sCalls[] =
    {
        PW_EventScript_JohtoCall2, PW_EventScript_JohtoCall3, PW_EventScript_JohtoCall4, PW_EventScript_JohtoCall5,
        PW_EventScript_JohtoCall6, PW_EventScript_JohtoCall7, PW_EventScript_JohtoCall8,
    };
    const u8 *script = NULL;
    u32 chapter;

    if (GetCurrentRegion() == REGION_HOENN)
        return TryHoennCall();
    if (GetCurrentRegion() == REGION_SINNOH)
        return TrySinnohCall();
    if (GetCurrentRegion() == REGION_GALAR)
        return TryGalarCall();
    if (GetCurrentRegion() == REGION_KANTO)
        return TryKantoCall();
    if (GetCurrentRegion() != REGION_JOHTO || !PW_IsVisitor(REGION_JOHTO) || !FlagGet(FLAG_PW_VISITOR_STARTER_JOHTO)
     || !FlagGet(FLAG_HNS_RECEIVED_POKENAV) || gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return FALSE;
    chapter = PW_VisitorJohtoChapter();
    if (chapter == JOHTO_RADIO && VarGet(VAR_MAHOGANY_TOWN_STATE) == 15)
        script = Mahoganytown_Hns_EventScript_RocketTrigger;
    else if (chapter == JOHTO_LEGEND && VarGet(VAR_BLACKTHORN_CITY_STATE) == 4)
        script = BlackthornCity_Hns_EventScript_Call;
    else if (chapter >= JOHTO_WELL && chapter <= JOHTO_LEGEND && GetHint(FLAG_PW_JOHTO_HINT_START) < chapter
          && !(chapter == JOHTO_LEGEND && VarGet(VAR_BLACKTHORN_CITY_STATE) >= 4))
    {
        script = sCalls[chapter - JOHTO_WELL];
        SetHint(FLAG_PW_JOHTO_HINT_START, chapter);
    }
    if (script == NULL)
        return FALSE;
    PW_CallOnDevice(DEVICE_POKEGEAR);
    ScriptContext_SetupScript(script);
    return TRUE;
}
