#ifdef PLATFORM_WEB
#include <emscripten.h>   // before global.h (as src/bw_rail.c)
#endif
#include "global.h"
#include "bw_script.h"
#include "event_data.h"
#include "event_scripts.h"
#include "fieldmap.h"
#include "heal_location.h"
#include "overworld.h"
#include "script.h"
#include "task.h"
#include "constants/script_commands.h"
#include "platform/web3d.h"
#include "pokemon_world.h"
#include "unova_time_skip.h"
#include "constants/heal_locations.h"
#include "constants/maps.h"
#include "constants/regions.h"

// Pokémon World: Unova's time skip (see include/unova_time_skip.h).

#include "data/unova_time_skip.h"   // tools/pokemon_world/bw/heal.py (write_time_skip)

#define UNOVA_SKIP_LEAGUES 3

extern const u8 PW_Unova2_EventScript_BiancaCall[];
extern const u8 PW_Unova2_EventScript_HughMeets[];
bool32 BwScript_IsB2(void);

// Black 2's work values (VAR_UNOVA2_START + n - 0x4000)
#define B2_WORK(n) VarGet(VAR_UNOVA2_START + (n) - 0x4000)
#define B2_ASPERTIA_STORY   0x40A1   // Aspertia's opening: 0 Hugh at your door ... 5 Bianca's Pokédex,
                                     // 7 the Running Shoes and Town Map (zone 427 scripts 18, 33, 4)
#define B2_ASPERTIA_DONE    7
#define B2_FLY_SCENE        0x4139   // Route 5's grotto scene, where Bianca hands over HM02 Fly (zone 329 script 18)
static void InitUnova2Story(void);

u32 UnovaTimeSkip_ClearedLeagues(void)
{
    u32 n = 0;
    if (PW_IsRegionClear(REGION_KANTO) || PW_IsRegionClear(REGION_JOHTO))   // the Indigo League
        n++;
    if (PW_IsRegionClear(REGION_JOHTO))
        n++;
    if (PW_IsRegionClear(REGION_HOENN))
        n++;
    if (PW_IsRegionClear(REGION_SINNOH))
        n++;
    if (PW_IsRegionClear(REGION_UNOVA))
        n++;
    if (PW_IsRegionClear(REGION_KALOS))
        n++;
    if (PW_IsRegionClear(REGION_GALAR))
        n++;
    return n;
}

bool32 UnovaTimeSkip_IsActive(void)
{
    return FlagGet(FLAG_PW_UNOVA_TIME_SKIP);
}

bool32 UnovaTimeSkip_IsReady(void)
{
    return UnovaTimeSkip_IsActive() || UnovaTimeSkip_ClearedLeagues() >= UNOVA_SKIP_LEAGUES;
}

bool32 UnovaTimeSkip_IsPending(void)
{
    return !UnovaTimeSkip_IsActive() && UnovaTimeSkip_IsReady();
}

bool8 UnovaTimeSkip_SpecialPending(void)
{
    return UnovaTimeSkip_IsPending();
}

static const struct UnovaTimeSkipMap *FindMap(u32 group, u32 num)
{
    u32 i, map = (group << 8) | num;
    for (i = 0; i < ARRAY_COUNT(sUnovaTimeSkipMaps); i++)
        if (sUnovaTimeSkipMaps[i].black == map)
            return &sUnovaTimeSkipMaps[i];
    return NULL;
}

static void ToHeal(struct WarpData *warp, u32 healId)
{
    const struct HealLocation *heal = GetHealLocation(healId);
    if (heal == NULL)
        heal = GetHealLocation(HEAL_LOCATION_UNOVA2_VIRBANK_CITY);
    warp->mapGroup = heal->mapGroup;
    warp->mapNum = heal->mapNum;
    warp->warpId = WARP_ID_NONE;
    warp->x = heal->x;
    warp->y = heal->y;
}

bool32 UnovaTimeSkip_RedirectWarp(struct WarpData *warp)
{
    const struct UnovaTimeSkipMap *m;
    const struct MapHeader *black, *b2;

    if (!UnovaTimeSkip_IsActive() || (m = FindMap((u8)warp->mapGroup, (u8)warp->mapNum)) == NULL)
        return FALSE;
    // a Black Pokémon Center's doorstep (Fly, whiteout, Teleport): its town's in Black 2
    if (GetHealLocationIndexByWarpData(warp) != HEAL_LOCATION_NONE || m->b2 == 0)
    {
        ToHeal(warp, m->heal);
        return TRUE;
    }
    black = Overworld_GetMapHeaderByGroupAndId((u8)warp->mapGroup, (u8)warp->mapNum);
    b2 = Overworld_GetMapHeaderByGroupAndId(m->b2 >> 8, m->b2 & 0xFF);
    // Black 2's map of the same name: the same door, or the same spot, if it's laid out the same
    if (b2->mapLayout->width == black->mapLayout->width && b2->mapLayout->height == black->mapLayout->height
     && (warp->warpId < 0 || warp->warpId >= black->events->warpCount || warp->warpId < b2->events->warpCount))
    {
        warp->mapGroup = m->b2 >> 8;
        warp->mapNum = m->b2 & 0xFF;
        return TRUE;
    }
    ToHeal(warp, m->heal);
    return TRUE;
}

void UnovaTimeSkip_Begin(void)
{
    InitUnova2Story();
    FlagSet(FLAG_PW_UNOVA_TIME_SKIP);
    UnovaTimeSkip_RedirectWarp(&gSaveBlock1Ptr->lastHealLocation);
    UnovaTimeSkip_RedirectWarp(&gSaveBlock1Ptr->escapeWarp);
    UnovaTimeSkip_RedirectWarp(&gSaveBlock1Ptr->continueGameWarp);
}

// Bianca's call, the first time the player is out in Virbank after the boat
const u8 *UnovaTimeSkip_FrameScript(void)
{
    if (!UnovaTimeSkip_IsActive())
        return NULL;
    if (!FlagGet(FLAG_PW_UNOVA2_BIANCA_CALL)
     && gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_UNOVA2_VIRBANK_CITY)
     && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_UNOVA2_VIRBANK_CITY))
        return PW_Unova2_EventScript_BiancaCall;
    // into Aspertia from Route 19: Hugh meets the visitor at the town's entrance (Black 2's own meeting is
    // at the player's front door, zone 427 script 18, for a player who lives here)
    if (B2_WORK(B2_ASPERTIA_STORY) == 0
     && gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_UNOVA2_ASPERTIA_CITY)
     && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_UNOVA2_ASPERTIA_CITY))
        return PW_Unova2_EventScript_HughMeets;
    return NULL;
}

// ---- Black 2's new game: its flags and work values, the first time the player takes the ship there
#include "data/b2_start_flags.h"   // tools/pokemon_world/import_bw.py (write_b2_start_flags)

static void InitUnova2Story(void)
{
    u32 i;
    if (FlagGet(FLAG_PW_UNOVA_TIME_SKIP))
        return;
    for (i = 0; i < ARRAY_COUNT(sB2StartFlags); i++)
        FlagSet(FLAG_UNOVA2_START + sB2StartFlags[i]);
    for (i = 0; i < ARRAY_COUNT(sB2StartVars); i++)
        VarSet(VAR_UNOVA2_START + sB2StartVars[i][0] - 0x4000, sB2StartVars[i][1]);
}

// ---- the road from Virbank to Aspertia: Black 2's story people and scenes there wait until its opening
// in Aspertia (Hugh, then Bianca) is done
bool32 UnovaTimeSkip_OpeningPending(void)
{
    return UnovaTimeSkip_IsActive() && B2_WORK(B2_ASPERTIA_STORY) < B2_ASPERTIA_DONE;
}

static bool32 OnOpeningRoad(void)
{
    u32 i, map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    for (i = 0; i < ARRAY_COUNT(sUnova2OpeningRoad); i++)
        if (sUnova2OpeningRoad[i] == map)
            return TRUE;
    return FALSE;
}

// the road's story: before the opening is done, no story scenes (triggers, the maps' frame scripts)
bool32 UnovaTimeSkip_HoldsRoadScenes(void)
{
    return UnovaTimeSkip_OpeningPending() && OnOpeningRoad();
}

// a story character on the road (an object Black 2 shows or hides by a story flag): not there yet
bool32 UnovaTimeSkip_HidesObject(const struct ObjectEventTemplate *template)
{
    return template->flagId >= FLAG_UNOVA2_START && template->flagId < FLAG_UNOVA2_START + UNOVA2_FLAGS_COUNT
        && UnovaTimeSkip_HoldsRoadScenes();
}

// Fly in later Unova: only once Black 2's story has given it (Bianca, Route 5)
bool32 UnovaTimeSkip_BlocksFly(void)
{
    return UnovaTimeSkip_IsActive() && BwScript_IsB2() && B2_WORK(B2_FLY_SCENE) == 0;
}

#ifdef PLATFORM_WEB
// the test harness: the next BW scene started (talking to someone) plays Black's intro flight first
extern bool8 gBwIntroDemoPending;
EMSCRIPTEN_KEEPALIVE void Web_DebugIntroDemo(int on)
{
    gBwIntroDemoPending = on != 0;
}

// the same for any 3D cutscene of the current Unova's (bw/demos.py's ids)
extern u16 gBwDebugDemo;
EMSCRIPTEN_KEEPALIVE void Web_DebugPlayDemo(int id)
{
    gBwDebugDemo = id;
}

// or right away, over the field (just to look at it: a task runs its frames, nothing waits for it)
static void Task_DebugDemo(u8 taskId)
{
    u32 waited = gTasks[taskId].data[1];
    if (!Web3D_StepDemo(gTasks[taskId].data[0], &waited))
        DestroyTask(taskId);
    else
        gTasks[taskId].data[1] = waited;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugShowDemo(int id)
{
    u8 taskId = CreateTask(Task_DebugDemo, 80);
    gTasks[taskId].data[0] = 1600;      // longer than any; the page stops at the clip's end
    gTasks[taskId].data[1] = 0;
    Web3D_PlayDemo(id);
}

// the test harness: the ship's switch to later Unova without the trip
void Script_BwScript(struct ScriptContext *ctx);
// debug: runs BW zone script (packed: zone << 8 | script) as a field script, wherever the player stands
EMSCRIPTEN_KEEPALIVE void Web_DebugBwStart(int packed)
{
    static u8 sScript[16];
    u32 f = (u32)(uintptr_t)Script_BwScript, n = 0;
    sScript[n++] = SCR_OP_CALLNATIVE;
    sScript[n++] = f; sScript[n++] = f >> 8; sScript[n++] = f >> 16; sScript[n++] = f >> 24;
    sScript[n++] = packed >> 8; sScript[n++] = packed >> 16;
    sScript[n++] = packed & 0xFF; sScript[n++] = 0;
    sScript[n++] = SCR_OP_RELEASEALL;
    sScript[n++] = SCR_OP_END;
    LockPlayerFieldControls();
    ScriptContext_SetupScript(sScript);
}

// logs every line and walk of one of a scene's people: there, invisible or missing
EMSCRIPTEN_KEEPALIVE void Web_DebugBwCheckActors(int on)
{
    BwScript_DebugCheckActors(on);
}

EMSCRIPTEN_KEEPALIVE void Web_DebugUnovaSkip(int on)
{
    if (on)
        UnovaTimeSkip_Begin();
    if (on == 2)   // and instant text, for long scenes
        gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_INSTANT;
}
#endif
