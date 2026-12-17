// Pokémon World: Mega Evolution gifts around the world.
//
// The Mega Ring in Kanto, Johto, Sinnoh and Unova: after the 4th badge of the region the player is in,
// the first time they heal at a Pokémon Center (once the nurse is done) a professor's aide walks in
// through the door with the Mega Ring and the player's starter's Mega Stone, if it has one. Oak's aide
// in Kanto, Elm's in Johto, Rowan's in Sinnoh, Bianca for Juniper in Unova. Never if the player already
// has a Mega Ring (Hoenn's from Steven, Galar's, or another region's aide).
// The scene itself is data/scripts/pw_mega_gifts.inc.

#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "item.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "regions.h"
#include "script.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/species.h"
#include "constants/vars.h"

#define LOCALID_PW_MEGA_AIDE 0x70

extern const u8 PW_Mega_EventScript_Aide[];

static EWRAM_DATA bool8 sAidePending = FALSE;
static EWRAM_DATA s16 sAideDoorX = 0;
static EWRAM_DATA s16 sAideDoorY = 0;

static bool8 IsNurse(u16 gfx)
{
    return gfx == OBJ_EVENT_GFX_NURSE || gfx == OBJ_EVENT_GFX_NURSE_FRLG || gfx == OBJ_EVENT_GFX_HNS_NURSE_CHANSEY
        || gfx == OBJ_EVENT_GFX_SWSH_NURSE;
}

static bool8 AideRegion(enum Region region)
{
    return region == REGION_KANTO || region == REGION_JOHTO || region == REGION_SINNOH || region == REGION_UNOVA;
}

// Called from HealPlayerParty. fromBw: Black's heal command (Unova's nurses run Black's scripts).
void PW_MegaAideOnHeal(bool8 fromBw)
{
    enum Region region = GetCurrentRegion();

    if (!AideRegion(region) || PW_CountBadges(region) < 4 || CheckBagHasItem(ITEM_MEGA_RING, 1))
        return;
    if (region == REGION_UNOVA)
    {
        if (!fromBw)
            return;
    }
    else
    {
        u8 obj;
        if (gSpecialVar_LastTalked == LOCALID_NONE)
            return;
        obj = GetObjectEventIdByLocalId(gSpecialVar_LastTalked);
        if (obj >= OBJECT_EVENTS_COUNT || !IsNurse(gObjectEvents[obj].graphicsId))
            return;
    }
    sAidePending = TRUE;
}

// ProcessPlayerFieldInput: once the nurse's script is over, the aide walks in
bool8 PW_MegaAideOnFieldInput(void)
{
    if (!sAidePending || ScriptContext_IsEnabled())
        return FALSE;
    sAidePending = FALSE;
    if (CheckBagHasItem(ITEM_MEGA_RING, 1))
        return FALSE;
    ScriptContext_SetupScript(PW_Mega_EventScript_Aide);
    return TRUE;
}

// special: the aide appears at the Pokémon Center's door. VAR_RESULT: the region (1 Kanto .. 5 Unova).
void PW_MegaAideSpawn(void)
{
    enum Region region = GetCurrentRegion();
    u16 gfx;
    s16 x, y;
    s32 i, best = -1;

    switch (region)
    {
    case REGION_KANTO:  gfx = OBJ_EVENT_GFX_SCIENTIST; break;
    case REGION_JOHTO:  gfx = OBJ_EVENT_GFX_SCIENTIST_2; break;
    case REGION_SINNOH: gfx = OBJ_EVENT_GFX_SCIENTIST_1; break;
    default:            gfx = OBJ_EVENT_GFX_UNOVA_OBJ134; break;   // Bianca
    }
    // the door: the map's lowest warp (Pokémon Centers' doors are at the bottom)
    for (i = 0; gMapHeader.events && i < gMapHeader.events->warpCount; i++)
        if (best < 0 || gMapHeader.events->warps[i].y > gMapHeader.events->warps[best].y)
            best = i;
    if (best >= 0)
    {
        x = gMapHeader.events->warps[best].x;
        y = gMapHeader.events->warps[best].y;
    }
    else
    {
        PlayerGetDestCoords(&x, &y);
        x -= MAP_OFFSET;
        y += 3 - MAP_OFFSET;
    }
    sAideDoorX = x;
    sAideDoorY = y;
    SpawnSpecialObjectEventParameterized(gfx, MOVEMENT_TYPE_FACE_UP, LOCALID_PW_MEGA_AIDE,
                                         x + MAP_OFFSET, y + MAP_OFFSET, 3);
    gSpecialVar_Result = region;
}

// special: VAR_0x8008/0x8009 = the door, for the aide's walk back out
void PW_MegaAideDoor(void)
{
    gSpecialVar_0x8008 = sAideDoorX;
    gSpecialVar_0x8009 = sAideDoorY;
}

static bool8 OwnsStarterLine(u16 species)
{
    return GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_GET_CAUGHT);
}

// special: the player's starter's Mega Stones, for the region given in VAR_0x8004 (0 = the current one):
// VAR_0x8005 and VAR_0x8006 (ITEM_NONE when there's none, or it's already in the bag)
void PW_MegaStarterStones(void)
{
    enum Region region = gSpecialVar_0x8004 ? gSpecialVar_0x8004 : GetCurrentRegion();
    u16 a = ITEM_NONE, b = ITEM_NONE, starter = SPECIES_NONE;
    u16 v;

    switch (region)
    {
    case REGION_KANTO:   // FireRed: 0 Bulbasaur, 1 Squirtle, 2 Charmander
        v = (VarGet(VAR_PW_PARTNER_STARTERS) & 3) ? 3 : VarGet(VAR_KT_STARTER_MON);   // (a partner from Oak: none)
        if (v == 0)      { starter = SPECIES_BULBASAUR;  a = ITEM_VENUSAURITE; }
        else if (v == 1) { starter = SPECIES_SQUIRTLE;   a = ITEM_BLASTOISINITE; }
        else if (v == 2) { starter = SPECIES_CHARMANDER; a = ITEM_CHARIZARDITE_X; b = ITEM_CHARIZARDITE_Y; }
        break;
    case REGION_JOHTO:   // 0 Chikorita, 1 Cyndaquil, 2 Totodile
        v = (VarGet(VAR_PW_PARTNER_STARTERS) & 0xC) ? 3 : VarGet(VAR_HNS_STARTER_MON);   // (a partner from Elm: none)
        if (v == 0)      { starter = SPECIES_CHIKORITA; a = ITEM_MEGANIUMITE; }
        else if (v == 2) { starter = SPECIES_TOTODILE;  a = ITEM_FERALIGITE; }
        break;
    case REGION_HOENN:   // 0 Treecko, 1 Torchic, 2 Mudkip
        v = VarGet(VAR_STARTER_MON);
        if (v == 0)      { starter = SPECIES_TREECKO; a = ITEM_SCEPTILITE; }
        else if (v == 1) { starter = SPECIES_TORCHIC; a = ITEM_BLAZIKENITE; }
        else if (v == 2) { starter = SPECIES_MUDKIP;  a = ITEM_SWAMPERTITE; }
        break;
    case REGION_UNOVA:   // Black's 0x4030: 0 Snivy, 1 Tepig, 2 Oshawott
        if (VarGet(VAR_UNOVA_START + 0x30) == 1) { starter = SPECIES_TEPIG; a = ITEM_EMBOARITE; }
        break;
    default:
        break;
    }
    if (starter == SPECIES_NONE || !OwnsStarterLine(starter))
        a = b = ITEM_NONE;
    if (a != ITEM_NONE && CheckBagHasItem(a, 1))
        a = ITEM_NONE;
    if (b != ITEM_NONE && CheckBagHasItem(b, 1))
        b = ITEM_NONE;
    if (a == ITEM_NONE)
    {
        a = b;
        b = ITEM_NONE;
    }
    gSpecialVar_0x8005 = a;
    gSpecialVar_0x8006 = b;
}

// special: VAR_RESULT = the player has badge VAR_0x8005 (0-based) of region VAR_0x8004
void PW_CheckBadge(void)
{
    gSpecialVar_Result = PW_HasBadge(gSpecialVar_0x8004, gSpecialVar_0x8005);
}

// special: VAR_RESULT = a Pokémon of species VAR_0x8004 (any form) is in the party, and not an Egg
void PW_PartyHasSpecies(void)
{
    u32 i;
    gSpecialVar_Result = FALSE;
    for (i = 0; i < CalculatePlayerPartyCount(); i++)
        if (!GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG)
         && GET_BASE_SPECIES_ID(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES)) == gSpecialVar_0x8004)
            gSpecialVar_Result = TRUE;
}
