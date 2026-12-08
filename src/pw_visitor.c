// Pokémon World: visitors. Every region's story starts in its own first town, but a player who
// started somewhere else arrives in the middle of it (World Travel: a harbour, a station or a rooftop).
// The first time they enter such a region, its FLAG_PW_VISITOR_* is set, and the story's early gates
// (scenes that block a player who hasn't had the opening yet) are counted as done. The flag never
// changes after that; every "for visitors" version of a scene checks it.
// Decisions: the "Region Entry Story Map" doc (Q1 visitors, Q3 early gates).

#include "global.h"
#include "bw_script.h"
#include "event_data.h"
#include "event_scripts.h"
#include "script.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "regions.h"
#include "starter_choose.h"
#include "string_util.h"
#include "strings.h"
#include "constants/flags.h"
#include "constants/vars.h"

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

// Sinnoh's story counter (VAR_SINNOH_STORY) for a visitor: the Eterna Galactic building is done (28).
// Both ways in (Veilstone's roof, Canalave's harbour) come after it, and the counter doesn't move
// again until Canalave's library (31), so the library meeting and everything after it still play.
#define SINNOH_VISITOR_STORY 28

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
        // Viridian's old man lies across Route 2 until Oak's Pokédex: he's up, by the road, offering
        // his catching lesson. Cerulean's exits (the Slowbro south, the policeman) are opened by its
        // own map script (CeruleanCity_OnTransition).
        RaiseVar(VAR_MAP_SCENE_VIRIDIAN_CITY_OLD_MAN, 1);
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
        // Route 201's grass lets them through, and the story counter is where they landed
        VarSet(VAR_SINNOH_HAS_POKEMON, 1);
        RaiseVar(VAR_SINNOH_STORY, SINNOH_VISITOR_STORY);
        break;
    case REGION_UNOVA:
        // Black's opening in Nuvema (house, Bianca's house, Juniper's lab, her Route 1 lesson) is
        // past; the rest of Unova's towns keep their own scenes, each waiting on its own value
        BwScript_SkipUnovaOpening();
        break;
    case REGION_GALAR:
        // the SwSh hack's opening (FireRed's Oak's-lab var): Leon's starters in Postwick and the
        // scenes after them are past (9, as after Wedgehurst's lab)
        RaiseVar(VAR_SWSH_4055, 9);
        break;
    default:
        // Johto has no early gates a visitor walks into
        break;
    }
}

// On every map load (LoadMapFromWarp, LoadMapFromCameraTransition)
void PW_UpdateVisitor(void)
{
    enum Region region = GetCurrentRegion();
    u16 flag = PW_GetVisitorFlag(region);

    if (flag == 0 || FlagGet(flag) || region == PW_GetStartRegion())
        return;
    // Not during a new game's intro, before the first Pokémon
    if (!FlagGet(FLAG_SYS_POKEMON_GET))
        return;
    FlagSet(flag);
    CountEarlyGatesAsDone(region);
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

// On a step (field_control_avatar.c): things a visitor's own mom sends from home, which the region's
// mom hands over in its opening (the doc's Q4). Johto: the Pokégear.
bool8 PW_TryHomeDelivery(void)
{
    if (GetCurrentRegion() == REGION_JOHTO && PW_IsVisitor(REGION_JOHTO) && !FlagGet(FLAG_HNS_RECEIVED_POKENAV))
    {
        ScriptContext_SetupScript(PW_EventScript_HomeDeliveryJohto);
        return TRUE;
    }
    return FALSE;
}
