// Pokémon World: one Pokédex with a page per region (the "Region Entry Story Map" doc, Q8).
// Beside the National list, each region's page lists its own Pokémon in its own order, with its own
// numbers and SEEN/OWN counts (src/pokedex.c asks here for a regional mode). A page is there from the
// start for the region the player began in; any other region's professor adds theirs with the
// visitor's starter (src/pw_visitor.c), and clearing a region's league adds it too.

#include "global.h"
#include "event_data.h"
#include "pokedex.h"
#include "pokemon_world.h"
#include "constants/pokedex.h"

#include "data/pw_regional_dex.h"

struct RegionalDex
{
    const u16 *list;
    u16 count;
    u8 first;       // the first number (Unova's No. 000)
    u8 region;
    u16 starterFlag;
};

static const struct RegionalDex sRegionalDexes[DEX_MODE_COUNT] =
{
    [DEX_MODE_KANTO]  = {sRegionalDex_Kanto,  ARRAY_COUNT(sRegionalDex_Kanto),  REGIONAL_DEX_FIRST_KANTO,  REGION_KANTO,  FLAG_PW_VISITOR_STARTER_KANTO},
    [DEX_MODE_JOHTO]  = {sRegionalDex_Johto,  ARRAY_COUNT(sRegionalDex_Johto),  REGIONAL_DEX_FIRST_JOHTO,  REGION_JOHTO,  FLAG_PW_VISITOR_STARTER_JOHTO},
    [DEX_MODE_HOENN]  = {sRegionalDex_Hoenn,  ARRAY_COUNT(sRegionalDex_Hoenn),  REGIONAL_DEX_FIRST_HOENN,  REGION_HOENN,  FLAG_PW_VISITOR_STARTER_HOENN},
    [DEX_MODE_SINNOH] = {sRegionalDex_Sinnoh, ARRAY_COUNT(sRegionalDex_Sinnoh), REGIONAL_DEX_FIRST_SINNOH, REGION_SINNOH, FLAG_PW_VISITOR_STARTER_SINNOH},
    [DEX_MODE_UNOVA]  = {sRegionalDex_Unova,  ARRAY_COUNT(sRegionalDex_Unova),  REGIONAL_DEX_FIRST_UNOVA,  REGION_UNOVA,  FLAG_PW_VISITOR_STARTER_UNOVA},
    [DEX_MODE_GALAR]  = {sRegionalDex_Galar,  ARRAY_COUNT(sRegionalDex_Galar),  REGIONAL_DEX_FIRST_GALAR,  REGION_GALAR,  FLAG_PW_VISITOR_STARTER_GALAR},
};

static const struct RegionalDex *GetDex(u32 mode)
{
    if (mode >= DEX_MODE_COUNT || mode == DEX_MODE_NATIONAL)
        return NULL;
    return &sRegionalDexes[mode];
}

bool32 PW_IsRegionalDexMode(u32 mode)
{
    return GetDex(mode) != NULL;
}

u32 PW_GetDexModeForRegion(enum Region region)
{
    u32 mode;
    for (mode = 0; mode < DEX_MODE_COUNT; mode++)
        if (GetDex(mode) != NULL && sRegionalDexes[mode].region == region)
            return mode;
    return DEX_MODE_NATIONAL;
}

bool32 PW_IsDexModeUnlocked(u32 mode)
{
    const struct RegionalDex *dex = GetDex(mode);
    if (mode == DEX_MODE_NATIONAL)
        return TRUE;
    if (dex == NULL)
        return FALSE;
    return PW_GetStartRegion() == dex->region || FlagGet(dex->starterFlag) || PW_IsRegionClear(dex->region);
}

// The page to show when the one asked for isn't there: the player's own region's
u32 PW_ValidDexMode(u32 mode)
{
    if (PW_IsDexModeUnlocked(mode))
        return mode;
    mode = PW_GetDexModeForRegion(PW_GetStartRegion());
    return PW_IsDexModeUnlocked(mode) ? mode : DEX_MODE_NATIONAL;
}

u32 PW_DexCount(u32 mode)
{
    const struct RegionalDex *dex = GetDex(mode);
    return dex ? dex->count : NATIONAL_DEX_COUNT;
}

// The index'th Pokémon of the page (0 = its first), as a national number
u32 PW_DexToNational(u32 mode, u32 index)
{
    const struct RegionalDex *dex = GetDex(mode);
    if (dex == NULL)
        return index + 1;
    return index < dex->count ? dex->list[index] : 0;
}

// The number shown on the page for a national number; 0xFFFF if the page hasn't it
u32 PW_NationalToDexNumber(u32 mode, u32 nationalNum)
{
    const struct RegionalDex *dex = GetDex(mode);
    u32 i;
    if (dex == NULL)
        return nationalNum;
    for (i = 0; i < dex->count; i++)
        if (dex->list[i] == nationalNum)
            return i + dex->first;
    return 0xFFFF;
}

u32 PW_DexPageCount(u32 mode, u32 caseId)
{
    const struct RegionalDex *dex = GetDex(mode);
    u32 i, n = 0;
    if (dex == NULL)
        return GetNationalPokedexCount(caseId);
    for (i = 0; i < dex->count; i++)
        if (GetSetPokedexFlag(dex->list[i], caseId))
            n++;
    return n;
}
