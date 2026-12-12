// Pokémon World: World Travel, between the regions.
//  Ships:  each region's harbour sails to One Island (its own departure scene, then a fade); One Island's
//          Seagallop sails to the harbours (the Seagallop scene, src/seagallop.c with SEAGALLOP_WORLD).
//  Trains: the Undersea Line, between Goldenrod, Saffron, Anville and Wyndon (the Magnet Train's departure,
//          then the tunnel scene).
//  Planes: Skyla's cargo planes, between Mistralton and the department store rooftops (the flight scene).
// A destination menu never lists the region you're in. Until the story's unlocks are designed, every
// route needs the debug "all open" switch (FLAG_WORLD_TRAVEL_DEBUG; Debug menu > Utilities).
#include "global.h"
#include "unova_time_skip.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "item.h"
#include "kanto_time_skip.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "pokemon_world.h"
#include "regions.h"
#include "script.h"
#include "script_menu.h"
#include "string_util.h"
#include "world_travel.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/world_travel.h"

struct WorldStop
{
    u8 mode;
    u8 region;
    const u8 *name;
    u16 map;        // where you arrive (MAP_*); 0: worked out (GetStopWarp)
    s8 x, y;
};

static const struct WorldStop sStops[WT_STOP_COUNT] =
{
    [WT_SHIP_OLIVINE]     = {WT_MODE_SHIP,  REGION_JOHTO,  COMPOUND_STRING("JOHTO: OLIVINE"),     MAP_OLIVINE_CITY_PORT_INSIDE_HNS, 8, 16},
    [WT_SHIP_LILYCOVE]    = {WT_MODE_SHIP,  REGION_HOENN,  COMPOUND_STRING("HOENN: LILYCOVE"),    MAP_LILYCOVE_CITY_HARBOR, 8, 11},
    [WT_SHIP_CANALAVE]    = {WT_MODE_SHIP,  REGION_SINNOH, COMPOUND_STRING("SINNOH: CANALAVE"),   MAP_CANALAVE_CITY, 14, 46},
    [WT_SHIP_CASTELIA]    = {WT_MODE_SHIP,  REGION_UNOVA,  COMPOUND_STRING("UNOVA: VIRBANK"),     MAP_UNOVA2_VIRBANK_CITY_Z452, 6, 8},
    [WT_SHIP_HULBURY]     = {WT_MODE_SHIP,  REGION_GALAR,  COMPOUND_STRING("GALAR: HULBURY"),     MAP_HULBURY_5_SWSH, 52, 46},
    [WT_TRAIN_GOLDENROD]  = {WT_MODE_TRAIN, REGION_JOHTO,  COMPOUND_STRING("JOHTO: GOLDENROD"),   0, 0, 0},
    [WT_TRAIN_SAFFRON]    = {WT_MODE_TRAIN, REGION_KANTO,  COMPOUND_STRING("KANTO: SAFFRON"),     0, 0, 0},
    [WT_TRAIN_ANVILLE]    = {WT_MODE_TRAIN, REGION_UNOVA,  COMPOUND_STRING("UNOVA: ANVILLE"),     MAP_UNOVA_ANVILLE_TOWN_Z418, 20, 50},
    [WT_TRAIN_WYNDON]     = {WT_MODE_TRAIN, REGION_GALAR,  COMPOUND_STRING("GALAR: WYNDON"),      MAP_POSTWICK_69_SWSH, 8, 6},
    [WT_PLANE_MISTRALTON] = {WT_MODE_PLANE, REGION_UNOVA,  COMPOUND_STRING("UNOVA: MISTRALTON"),  MAP_UNOVA_MISTRALTON_CITY_1, 19, 24},
    [WT_PLANE_CELADON]    = {WT_MODE_PLANE, REGION_KANTO,  COMPOUND_STRING("KANTO: CELADON"),     0, 12, 7},
    [WT_PLANE_GOLDENROD]  = {WT_MODE_PLANE, REGION_JOHTO,  COMPOUND_STRING("JOHTO: GOLDENROD"),   MAP_GOLDENROD_CITY_DEPARTMENT_STORE_7F_HNS, 21, 11},
    [WT_PLANE_LILYCOVE]   = {WT_MODE_PLANE, REGION_HOENN,  COMPOUND_STRING("HOENN: LILYCOVE"),    MAP_LILYCOVE_CITY_DEPARTMENT_STORE_ROOFTOP, 11, 5},
    [WT_PLANE_VEILSTONE]  = {WT_MODE_PLANE, REGION_SINNOH, COMPOUND_STRING("SINNOH: VEILSTONE"),  MAP_VEILSTONE_CITY_DEPARTMENT_STORE_ROOF, 12, 7},
};

bool32 WorldTravel_IsOpen(u32 mode)
{
    // Open once the player is Champion of any region (the Sevii Islands, the hub, and every route on)
    return FlagGet(FLAG_WORLD_TRAVEL_DEBUG) || PW_IsAnyGameClear();
}

// specialvar: is VAR_0x8004's mode open?
bool8 WorldTravel_ModeOpen(void)
{
    return WorldTravel_IsOpen(gSpecialVar_0x8004);
}

// specialvar: a player who didn't start in Kanto skips the S.S. Anne; FireRed's Vermilion has the Seagallop
// in port for them from the start (to One Island, before they have a pass)
bool8 WorldTravel_SkipsSSAnne(void)
{
    return PW_GetStartRegion() != REGION_KANTO;
}

static bool32 IsStopAvailable(u32 stop)
{
    switch (stop)
    {
    case WT_TRAIN_SAFFRON:  // Saffron's station is Heart & Soul's: Kanto after the time skip
        return KantoTimeSkip_IsActive();
    case WT_SHIP_CASTELIA:  // Virbank: the way into later Unova (src/unova_time_skip.c)
        return UnovaTimeSkip_IsReady();
    }
    return TRUE;
}

// For the destination menu: pushes VAR_0x8004's mode's stops outside the current region (and CANCEL)
// for dynmultistack; VAR_0x8006 = TRUE leaves out Saffron (the Magnet Train attendant's menu without
// a Pass). VAR_RESULT: how many stops.
void WorldTravel_PushDestinations(void)
{
    u32 i, count = 0;
    enum Region here = GetCurrentRegion();
    struct ListMenuItem item;

    for (i = 0; i < WT_STOP_COUNT; i++)
    {
        if (sStops[i].mode != gSpecialVar_0x8004 || sStops[i].region == here || !IsStopAvailable(i))
            continue;
        item.name = Alloc(32);
        StringCopy((u8 *)item.name, sStops[i].name);
        item.id = i;
        MultichoiceDynamic_PushElement(item);
        count++;
    }
    item.name = Alloc(8);
    StringCopy((u8 *)item.name, COMPOUND_STRING("CANCEL"));
    item.id = WT_CANCEL;
    MultichoiceDynamic_PushElement(item);
    gSpecialVar_Result = count;
}

// The stop's arrival: map and position
void WorldTravel_SetStopWarp(u32 stop)
{
    u16 map;
    s8 x, y;

    if (stop >= WT_STOP_COUNT)
        stop = WT_PLANE_MISTRALTON;
    map = sStops[stop].map;
    x = sStops[stop].x;
    y = sStops[stop].y;
    switch (stop)
    {
    case WT_SHIP_CASTELIA:      // the ship to Virbank: Unova is Black 2's from here on
        UnovaTimeSkip_Begin();
        break;
    case WT_PLANE_MISTRALTON:   // later Unova: Black 2's Mistralton
        if (UnovaTimeSkip_IsActive())
            map = MAP_UNOVA2_MISTRALTON_CITY_1;
        break;
    case WT_TRAIN_ANVILLE:
        if (UnovaTimeSkip_IsActive())
            map = MAP_UNOVA2_ANVILLE_TOWN_Z418;
        break;
    case WT_TRAIN_GOLDENROD:    // the Magnet Train's own arrival (its ExitTrain script, VAR_TRAIN)
        VarSet(VAR_TRAIN, 1);
        SetWarpDestination(MAP_GROUP(MAP_GOLDENROD_CITY_TRAIN_STATION_HNS), MAP_NUM(MAP_GOLDENROD_CITY_TRAIN_STATION_HNS), WARP_ID_NONE, 19, 16);
        return;
    case WT_TRAIN_SAFFRON:
        VarSet(VAR_TRAIN, 1);
        SetWarpDestination(MAP_GROUP(MAP_SAFFRON_CITY_TRAIN_STATION_HNS), MAP_NUM(MAP_SAFFRON_CITY_TRAIN_STATION_HNS), 1, -1, -1);
        return;
    case WT_PLANE_CELADON:      // the rooftop of the Kanto you're in: FireRed's, or Heart & Soul's after the time skip
        map = KantoTimeSkip_IsActive() ? MAP_CELADON_CITY_DEPARTMENT_STORE_ROOF_DAY_HNS : MAP_CELADON_CITY_DEPARTMENT_STORE_ROOF;
        break;
    }
    SetWarpDestination(map >> 8, map & 0xFF, WARP_ID_NONE, x, y);
}

// specialvar: the stop picked (VAR_0x8005) is Unova's, by plane or train, while Unova waits for its
// time skip (only the ship from One Island goes there then)
bool8 WorldTravel_UnovaClosed(void)
{
    u32 stop = gSpecialVar_0x8005;
    return (stop == WT_PLANE_MISTRALTON || stop == WT_TRAIN_ANVILLE) && UnovaTimeSkip_IsPending();
}

u32 WorldTravel_GetStopMode(u32 stop)
{
    return stop < WT_STOP_COUNT ? sStops[stop].mode : WT_MODE_PLANE;
}

// waitstate special: the ride to stop VAR_0x8005 (the scene its mode has), then the warp there.
// The script has already played the departure and faded the screen out.
void WorldTravel_Depart(void)
{
    switch (WorldTravel_GetStopMode(gSpecialVar_0x8005))
    {
    case WT_MODE_TRAIN:
        WorldTravel_StartTunnelScene(gSpecialVar_0x8005);
        break;
    case WT_MODE_PLANE:
        WorldTravel_StartFlightScene(gSpecialVar_0x8005);
        break;
    default:
        WorldTravel_SetStopWarp(gSpecialVar_0x8005);
        DoWarp();
        ResetInitialPlayerAvatarState();
        break;
    }
}

// waitstate special: a harbour's ship to One Island (the script has played the departure)
void WorldTravel_SailToOneIsland(void)
{
    SetWarpDestination(MAP_GROUP(MAP_ONE_ISLAND_HARBOR), MAP_NUM(MAP_ONE_ISLAND_HARBOR), WARP_ID_NONE, 8, 5);
    DoWarp();
    ResetInitialPlayerAvatarState();
}
