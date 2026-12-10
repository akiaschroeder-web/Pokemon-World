// Pokémon World: Hoenn's Delta Episode (data/scripts/pw_delta_episode.inc).
// Its people stand in the maps (src/data/maps .json) hidden behind FLAG_TEMP_1F/1E; on each map load
// (after the temporary flags are cleared, before the objects spawn) PW_DeltaUpdateObjects shows the
// ones that belong to the part of the story the player is at (sDeltaObjects).

#include "global.h"
#include "event_data.h"
#include "field_specials.h"
#include "main.h"
#include "overworld.h"
#include "palette.h"
#include "script.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/map_groups.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/vars.h"

struct DeltaObjects
{
    u16 map;        // MAP_*
    u16 flag;       // FLAG_TEMP_1C..1F: the objects behind it
    u8 first, last; // shown while VAR_PW_DELTA_EPISODE is in first..last
    u16 unlessFlag; // and this flag isn't set (0: none)
    u16 beatenBit;  // and this bit of VAR_PW_DELTA_STEP isn't set (a beaten grunt; 0: none)
};

static const struct DeltaObjects sDeltaObjects[] =
{
    {MAP_LITTLEROOT_TOWN,             FLAG_TEMP_1F, 255,                       255,                       0},  // Zinnia: addobject only
    {MAP_PETALBURG_CITY,              FLAG_TEMP_1F, DELTA_PETALBURG,           DELTA_PETALBURG,           0},
    {MAP_RUSTBORO_CITY_DEVON_CORP_3F, FLAG_TEMP_1F, DELTA_DEVON,               DELTA_DEVON,               0},
    {MAP_GRANITE_CAVE_STEVENS_ROOM,   FLAG_TEMP_1F, DELTA_GRANITE_CAVE,        DELTA_GRANITE_CAVE,        0},
    {MAP_MOSSDEEP_CITY_SPACE_CENTER_2F, FLAG_TEMP_1F, DELTA_SPACE_CENTER,      DELTA_SPACE_CENTER,        0},
    {MAP_MOSSDEEP_CITY_SPACE_CENTER_2F, FLAG_TEMP_1E, DELTA_SPACE_CENTER_ATTACK, DELTA_SPACE_CENTER_ATTACK, 0},
    {MAP_MOSSDEEP_CITY_SPACE_CENTER_1F, FLAG_TEMP_1F, DELTA_SPACE_CENTER_ATTACK, DELTA_SPACE_CENTER_ATTACK, 0, 1},
    {MAP_METEOR_FALLS_1F_1R,          FLAG_TEMP_1F, DELTA_METEOR_FALLS,        DELTA_METEOR_FALLS,        0},
    {MAP_METEOR_FALLS_1F_1R,          FLAG_TEMP_1E, DELTA_DONE,                DELTA_DONE,                0},  // the elder, with Salamencite (tools/pokemon_world/pw_megas.py)
    // the grunts (one flag each; their scripts add their bit to VAR_PW_DELTA_STEP when beaten)
    {MAP_RUSTBORO_CITY_DEVON_CORP_1F, FLAG_TEMP_1D, DELTA_DEVON_RAID,          DELTA_DEVON_RAID,          0, 1},
    {MAP_RUSTBORO_CITY_DEVON_CORP_2F, FLAG_TEMP_1D, DELTA_DEVON_RAID,          DELTA_DEVON_RAID,          0, 2},
    {MAP_RUSTBORO_CITY_DEVON_CORP_3F, FLAG_TEMP_1D, DELTA_DEVON_RAID,          DELTA_DEVON_RAID,          0, 4},
    {MAP_MAGMA_HIDEOUT_4F,            FLAG_TEMP_1F, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            FLAG_PW_DELTA_MAGMA_DONE},
    {MAP_MAGMA_HIDEOUT_4F,            FLAG_TEMP_1D, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            0, 1},
    {MAP_MAGMA_HIDEOUT_4F,            FLAG_TEMP_1C, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            0, 2},
    {MAP_AQUA_HIDEOUT_B2F,            FLAG_TEMP_1F, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            FLAG_PW_DELTA_AQUA_DONE},
    {MAP_AQUA_HIDEOUT_B2F,            FLAG_TEMP_1D, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            0, 4},
    {MAP_AQUA_HIDEOUT_B2F,            FLAG_TEMP_1C, DELTA_HIDEOUTS,            DELTA_HIDEOUTS,            0, 8},
    {MAP_SKY_PILLAR_OUTSIDE,          FLAG_TEMP_1F, DELTA_ROUTE_131,           DELTA_ROUTE_131,           0},
    {MAP_SKY_PILLAR_1F,               FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0, 1},
    {MAP_SKY_PILLAR_2F,               FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0, 2},
    {MAP_SKY_PILLAR_3F,               FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0, 4},
    {MAP_SKY_PILLAR_4F,               FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0, 8},
    {MAP_SKY_PILLAR_5F,               FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0, 16},
    {MAP_MOSSDEEP_CITY,               FLAG_TEMP_1F, DELTA_METEOR_SHOWER,       DELTA_METEOR_SHOWER,       0},  // the rival
    {MAP_SKY_PILLAR_TOP,              FLAG_TEMP_1F, DELTA_SKY_PILLAR,          DELTA_SKY_PILLAR,          0},
};

// Every map load (src/overworld.c): the Delta Episode's people are hidden unless they belong here now.
// Maps whose own scripts use FLAG_TEMP_1C..1F only see them set (hidden) when they have no entry here.
// Littleroot's two houses: only the player's own Mom in theirs, and only the rival's Mom and
// sibling in the rival's (Emerald sets these in the moving truck, which a game started elsewhere
// never rides)
static void PW_SetupLittlerootHouses(void)
{
    if (gSaveBlock2Ptr->playerGender == MALE)
    {
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_SIBLING);
    }
    else
    {
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_SIBLING);
    }
}

void PW_DeltaUpdateObjects(void)
{
    u16 map = (gSaveBlock1Ptr->location.mapNum | (gSaveBlock1Ptr->location.mapGroup << 8));
    if (map == MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F || map == MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F)
    {
        // Dad (FLAG_TEMP_1B) and his ticket scene (VAR_TEMP_F) only in the player's own house
        bool32 own = (map == MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F) == (gSaveBlock2Ptr->playerGender == MALE);
        PW_SetupLittlerootHouses();
        if (own && !FlagGet(FLAG_HIDE_PLAYERS_HOUSE_DAD))
            FlagClear(FLAG_TEMP_1B);
        else
            FlagSet(FLAG_TEMP_1B);
        VarSet(VAR_TEMP_F, own ? VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY) : 0);
    }
    u16 state = VarGet(VAR_PW_DELTA_EPISODE);
    u32 i;
    bool32 any = FALSE;

    for (i = 0; i < ARRAY_COUNT(sDeltaObjects); i++)
        if (sDeltaObjects[i].map == map)
            any = TRUE;
    if (!any)
        return;
    FlagSet(FLAG_TEMP_1C);
    FlagSet(FLAG_TEMP_1D);
    FlagSet(FLAG_TEMP_1E);
    FlagSet(FLAG_TEMP_1F);
    for (i = 0; i < ARRAY_COUNT(sDeltaObjects); i++)
    {
        const struct DeltaObjects *d = &sDeltaObjects[i];
        if (d->map == map && state >= d->first && state <= d->last && (d->unlessFlag == 0 || !FlagGet(d->unlessFlag))
         && !(VarGet(VAR_PW_DELTA_STEP) & d->beatenBit))
            FlagClear(d->flag);
    }
}

// specialvar: is bit gSpecialVar_0x8004 of VAR_PW_DELTA_STEP set (a grunt beaten, a floor passed)?
u16 PW_DeltaCheckStepBit(void)
{
    return (VarGet(VAR_PW_DELTA_STEP) & gSpecialVar_0x8004) != 0;
}

// specialvar: has the player caught Rayquaza (its Pokédex entry)? 2 if it's in the party now
u16 PW_DeltaRayquazaState(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == SPECIES_RAYQUAZA && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            return 2;
    return GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_RAYQUAZA), FLAG_GET_CAUGHT) ? 1 : 0;
}

// special: the party's Rayquaza learns Dragon Ascent (in place of its last move unless it has room)
void PW_DeltaTeachDragonAscent(void)
{
    u32 i, j;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_RAYQUAZA || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        for (j = 0; j < MAX_MON_MOVES; j++)
        {
            enum Move move = GetMonData(mon, MON_DATA_MOVE1 + j);
            if (move == MOVE_DRAGON_ASCENT)
                return;
            if (move == MOVE_NONE)
                break;
        }
        SetMonMoveSlot(mon, MOVE_DRAGON_ASCENT, j < MAX_MON_MOVES ? j : MAX_MON_MOVES - 1);
        return;
    }
}

// special (waitstate): Emerald's Rayquaza flying scene, the ride up to the meteor
// After the flight the field comes back still black (the script goes on with narration over black,
// instead of the Sky Pillar flashing up first)
static void FieldCB_PW_DeltaStayBlack(void)
{
    LockPlayerFieldControls();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 16, RGB_BLACK);
    ScriptContext_Enable();
}

static void CB2_PW_DeltaReturnBlack(void)
{
    CB2_ReturnToFieldContinueScript();
    gFieldCallback = FieldCB_PW_DeltaStayBlack;   // set up the field load; this runs at its end
}

void PW_DeltaDoRayquazaFlight(void)
{
    extern void DoRayquazaScene(u8 animId, bool8 endEarly, MainCallback exitCallback);
    DoRayquazaScene(2, TRUE, CB2_PW_DeltaReturnBlack);   // RAY_ANIM_TAKES_FLIGHT
}
