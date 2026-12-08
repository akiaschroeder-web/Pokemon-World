// Pokémon World: visitors. Every region's story starts in its own first town, but a player who
// started somewhere else arrives in the middle of it (World Travel: a harbour, a station or a rooftop).
// The first time they enter such a region, its FLAG_PW_VISITOR_* is set, and the story's early gates
// (scenes that block a player who hasn't had the opening yet) are counted as done. The flag never
// changes after that; every "for visitors" version of a scene checks it.
// Decisions: the "Region Entry Story Map" doc (Q1 visitors, Q3 early gates).

#include "global.h"
#include "event_data.h"
#include "pokemon_world.h"
#include "regions.h"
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
    default:
        // Johto, Unova and Galar have no early gates a visitor walks into (Unova's own scripts set
        // Black's new-game flags on the first visit)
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
