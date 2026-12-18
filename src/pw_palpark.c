#include "global.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "pokemon.h"
#include "random.h"
#include "safari_zone.h"
#include "script.h"
#include "wild_encounter.h"
#include "pw_extra_save.h"
#include "pw_palpark.h"
#include "constants/maps.h"
#include "constants/species.h"

// Pokémon World: the Pal Park (Route 221; maps from tools/pokemon_world/palpark_world.py, scripts in
// data/scripts/pw_palpark.inc). Once a day the clerk asks which region's Pokémon you're after; the park is then a
// Safari Game of PAL_PARK_STEPS steps with Park Balls, its wild Pokémon PAL_PARK_SPECIES of that region's picked at
// random (no legendaries, Mythicals, Ultra Beasts or Paradox Pokémon), with better shiny odds.

enum { PAL_PARK_FORM_NONE, PAL_PARK_FORM_ALOLA, PAL_PARK_FORM_GALAR, PAL_PARK_FORM_HISUI, PAL_PARK_FORM_PALDEA };

static const struct { u16 first, last; u8 form; } sRegions[PAL_PARK_REGION_COUNT] =
{
    {   1, 151, PAL_PARK_FORM_NONE },     // Kanto
    { 152, 251, PAL_PARK_FORM_NONE },     // Johto
    { 252, 386, PAL_PARK_FORM_NONE },     // Hoenn
    { 387, 493, PAL_PARK_FORM_NONE },     // Sinnoh
    { 494, 649, PAL_PARK_FORM_NONE },     // Unova
    { 650, 721, PAL_PARK_FORM_NONE },     // Kalos
    { 722, 809, PAL_PARK_FORM_ALOLA },    // Alola, and its regional forms
    { 810, 898, PAL_PARK_FORM_GALAR },    // Galar
    { 899, 905, PAL_PARK_FORM_HISUI },    // Hisui
    { 906, 1025, PAL_PARK_FORM_PALDEA },  // Paldea
};

static u16 sCandidates[NUM_SPECIES];

static bool32 IsRegionalForm(const struct SpeciesInfo *info, u32 form)
{
    switch (form)
    {
    case PAL_PARK_FORM_ALOLA:  return info->isAlolanForm;
    case PAL_PARK_FORM_GALAR:  return info->isGalarianForm;
    case PAL_PARK_FORM_HISUI:  return info->isHisuianForm;
    case PAL_PARK_FORM_PALDEA: return info->isPaldeanForm;
    }
    return FALSE;
}

static bool32 InRegion(u32 species, u32 region)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];

    if (!IsSpeciesEnabled(species) || info->isRestrictedLegendary || info->isSubLegendary || info->isMythical
     || info->isUltraBeast || info->isParadox || info->isTotem || info->isMegaEvolution || info->isPrimalReversion
     || info->isGigantamax || info->isTeraForm || info->isUltraBurst)
        return FALSE;
    if (IsRegionalForm(info, sRegions[region].form))
        return TRUE;
    // the region's own Pokémon, in their usual form (not the regional forms of other regions)
    return GET_BASE_SPECIES_ID(species) == species
        && info->natDexNum >= sRegions[region].first && info->natDexNum <= sRegions[region].last;
}

static bool32 IsWaterSpecies(u32 species)
{
    return gSpeciesInfo[species].types[0] == TYPE_WATER || gSpeciesInfo[species].types[1] == TYPE_WATER;
}

static void SetPick(u32 i, u16 species)
{
    gPwExtraSave.palParkSpecies[i * 2] = species & 0xFF;
    gPwExtraSave.palParkSpecies[i * 2 + 1] = species >> 8;
}

static u16 GetPick(u32 i)
{
    return gPwExtraSave.palParkSpecies[i * 2] | (gPwExtraSave.palParkSpecies[i * 2 + 1] << 8);
}

// picks n of the first count candidates (n <= count), into picks first..first+n-1; they're moved to the list's end
static u32 PickFrom(u32 count, u32 n, u32 first)
{
    u32 i;
    for (i = 0; i < n && count > 0; i++)
    {
        u32 j = Random() % count;
        SetPick(first + i, sCandidates[j]);
        sCandidates[j] = sCandidates[--count];
    }
    return i;
}

// callnative after the region's chosen (VAR_RESULT, 0 = Kanto ... 9 = Paldea): today's Pokémon, and today's visit
void PW_PalParkChooseRegion(struct ScriptContext *ctx)
{
    u32 region = gSpecialVar_Result, species, count, i, land, water;

    if (region >= PAL_PARK_REGION_COUNT)
        region = 0;
    gPwExtraSave.palParkRegion = region;
    // water Pokémon for surfing and fishing, the others for the grass
    for (count = 0, species = 1; species < NUM_SPECIES; species++)
        if (InRegion(species, region) && IsWaterSpecies(species))
            sCandidates[count++] = species;
    water = PickFrom(count, PAL_PARK_WATER_SPECIES, PAL_PARK_LAND_SPECIES);
    for (count = 0, species = 1; species < NUM_SPECIES; species++)
        if (InRegion(species, region) && !IsWaterSpecies(species))
            sCandidates[count++] = species;
    land = PickFrom(count, PAL_PARK_LAND_SPECIES, 0);
    // a region with too few of either: the other's come twice
    for (i = water; i < PAL_PARK_WATER_SPECIES; i++)
        SetPick(PAL_PARK_LAND_SPECIES + i, land ? GetPick(i % land) : SPECIES_MAGIKARP);
    for (i = land; i < PAL_PARK_LAND_SPECIES; i++)
        SetPick(i, GetPick(land ? i % land : PAL_PARK_LAND_SPECIES + i % PAL_PARK_WATER_SPECIES));
    FlagSet(FLAG_DAILY_PW_PAL_PARK);
}

bool32 PW_InPalPark(void)
{
    return GetSafariZoneFlag()
        && gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_PAL_PARK)
        && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_PAL_PARK);
}

// the park, or its gate: the Safari Game there is the Pal Park's (no Safari Balls from the Safari Zones' clerks)
bool32 PW_PalParkMap(void)
{
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    return map == MAP_PAL_PARK || map == MAP_PAL_PARK_GATE;
}

// callnative: VAR_RESULT whether this Safari Game's the Pal Park's
void PW_PalParkCheck(struct ScriptContext *ctx)
{
    gSpecialVar_Result = PW_InPalPark();
}

// callnative after EnterSafariMode: the Pal Park's fewer steps
void PW_PalParkStart(struct ScriptContext *ctx)
{
    gNumSafariBalls = PAL_PARK_BALLS;
    gSafariZoneStepCounter = PAL_PARK_STEPS;
}

// a wild Pokémon in the park: one of today's
u16 PW_PalParkWild(u16 species)
{
    u16 pick;

    if (!PW_InPalPark())
        return species;
    if (gIsFishingEncounter || TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING))
        pick = GetPick(PAL_PARK_LAND_SPECIES + Random() % PAL_PARK_WATER_SPECIES);
    else
        pick = GetPick(Random() % PAL_PARK_LAND_SPECIES);
    return (pick != SPECIES_NONE && pick < NUM_SPECIES) ? pick : species;
}
