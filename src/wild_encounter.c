#include "global.h"
#include "rtc.h"
#include "regions.h"
#include "sinnoh_radar.h"
#include "sinnoh_specials.h"
#include "battle_setup.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "event_data.h"
#include "fieldmap.h"
#include "fishing.h"
#include "follower_npc.h"
#include "item.h"
#include "random.h"
#include "field_player_avatar.h"
#include "link.h"
#include "mass_outbreak.h"
#include "metatile_behavior.h"
#include "overworld.h"
#include "ow_abilities.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "random.h"
#include "roamer.h"
#include "safari_zone.h"
#include "script.h"
#include "tv.h"
#include "wild_encounter.h"
#include "battle_debug.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "constants/abilities.h"
#include "constants/game_stat.h"
#include "constants/item.h"
#include "constants/items.h"
#include "constants/layouts.h"
#include "constants/weather.h"

extern const u8 EventScript_SprayWoreOff[];

#define MAX_ENCOUNTER_RATE 2880

#define NUM_FEEBAS_SPOTS 6

// Number of accessible fishing spots in each section of Route 119
// Each section is an area of the route between the y coordinates in sRoute119WaterTileData
#define NUM_FISHING_SPOTS_1 131
#define NUM_FISHING_SPOTS_2 167
#define NUM_FISHING_SPOTS_3 149
#define NUM_FISHING_SPOTS (NUM_FISHING_SPOTS_1 + NUM_FISHING_SPOTS_2 + NUM_FISHING_SPOTS_3)

static u16 FeebasRandom(void);
static void FeebasSeedRng(u16 seed);
static void ApplyFluteEncounterRateMod(u32 *encRate);
static void ApplyCleanseTagEncounterRateMod(u32 *encRate);
static u8 GetMaxLevelOfSpeciesInWildTable(const struct WildPokemon *wildMon, enum Species species, enum WildPokemonArea area);
#ifdef BUGFIX
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex, u32 size);
#else
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex);
#endif

EWRAM_DATA static u8 sWildEncountersDisabled = 0;
EWRAM_DATA static u32 sFeebasRngValue = 0;
EWRAM_DATA bool8 gIsFishingEncounter = 0;
EWRAM_DATA bool8 gIsSurfingEncounter = 0;
EWRAM_DATA u8 gChainFishingDexNavStreak = 0;

#include "data/wild_encounters.h"
#include "data/sinnoh_postgame_encounters.h"

const struct WildPokemon gWildFeebas = {20, 25, SPECIES_FEEBAS};

static const u16 sRoute119WaterTileData[] =
{
//yMin, yMax, numSpots in previous sections
     0,  45,  0,
    46,  91,  NUM_FISHING_SPOTS_1,
    92, 139,  NUM_FISHING_SPOTS_1 + NUM_FISHING_SPOTS_2,
};

// Each fishing spot on Route 119 is given a number between 1 and NUM_FISHING_SPOTS inclusive.
// The number is determined by counting the valid fishing spots left to right top to bottom.
// The map is divided into three sections, with each section having a pre-counted number of
// fishing spots to start from to avoid counting a large number of spots at the bottom of the map.
// Note that a spot is considered valid if it is surfable and not a waterfall. To exclude all
// of the inaccessible water metatiles (so that they can't be selected as a Feebas spot) they
// use a different metatile that isn't actually surfable because it has MB_NORMAL instead.
// This function is given the coordinates and section of a fishing spot and returns which number it is.
static u16 GetFeebasFishingSpotId(s16 targetX, s16 targetY, u8 section)
{
    u16 x, y;
    u16 yMin = sRoute119WaterTileData[section * 3 + 0];
    u16 yMax = sRoute119WaterTileData[section * 3 + 1];
    u16 spotId = sRoute119WaterTileData[section * 3 + 2];

    for (y = yMin; y <= yMax; y++)
    {
        for (x = 0; x < gMapHeader.mapLayout->width; x++)
        {
            u8 behavior = MapGridGetMetatileBehaviorAt(x + MAP_OFFSET, y + MAP_OFFSET);
            if (MetatileBehavior_IsSurfableAndNotWaterfall(behavior) == TRUE)
            {
                spotId++;
                if (targetX == x && targetY == y)
                    return spotId;
            }
        }
    }
    return spotId + 1;
}

bool8 CheckFeebasAtCoords(s16 x, s16 y)
{
    u8 i;
    u16 feebasSpots[NUM_FEEBAS_SPOTS];
    u8 route119Section = 0;
    u16 spotId;

    if (gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_ROUTE119)
     && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_ROUTE119))
    {
        x -= MAP_OFFSET;
        y -= MAP_OFFSET;

        // Get which third of the map the player is in
        if (y >= sRoute119WaterTileData[3 * 0 + 0] && y <= sRoute119WaterTileData[3 * 0 + 1])
            route119Section = 0;
        if (y >= sRoute119WaterTileData[3 * 1 + 0] && y <= sRoute119WaterTileData[3 * 1 + 1])
            route119Section = 1;
        if (y >= sRoute119WaterTileData[3 * 2 + 0] && y <= sRoute119WaterTileData[3 * 2 + 1])
            route119Section = 2;

        // 50% chance of encountering Feebas (assuming this is a Feebas spot)
        if (Random() % 100 > 49)
            return FALSE;

        FeebasSeedRng(gSaveBlock1Ptr->dewfordTrends[0].rand);

        // Assign each Feebas spot to a random fishing spot.
        // Randomness is fixed depending on the seed above.
        for (i = 0; i != NUM_FEEBAS_SPOTS;)
        {
            feebasSpots[i] = FeebasRandom() % NUM_FISHING_SPOTS;
            if (feebasSpots[i] == 0)
                feebasSpots[i] = NUM_FISHING_SPOTS;

            // < 1 below is a pointless check, it will never be TRUE.
            // >= 4 to skip fishing spots 1-3, because these are inaccessible
            // spots at the top of the map, at (9,7), (7,13), and (15,16).
            // The first accessible fishing spot is spot 4 at (18,18).
            if (feebasSpots[i] < 1 || feebasSpots[i] >= 4)
                i++;
        }

        // Check which fishing spot the player is at, and see if
        // it matches any of the Feebas spots.
        spotId = GetFeebasFishingSpotId(x, y, route119Section);
        for (i = 0; i < NUM_FEEBAS_SPOTS; i++)
        {
            if (spotId == feebasSpots[i])
                return TRUE;
        }
    }
    return FALSE;
}

static u16 FeebasRandom(void)
{
    sFeebasRngValue = ISO_RANDOMIZE2(sFeebasRngValue);
    return sFeebasRngValue >> 16;
}

static void FeebasSeedRng(u16 seed)
{
    sFeebasRngValue = seed;
}

// NUM_LAND_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Land(void)
{
    u8 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_LAND_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_3)
        wildMonIndex = 3;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_3 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_4)
        wildMonIndex = 4;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_4 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_5)
        wildMonIndex = 5;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_5 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_6)
        wildMonIndex = 6;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_6 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_7)
        wildMonIndex = 7;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_7 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_8)
        wildMonIndex = 8;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_8 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_9)
        wildMonIndex = 9;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_9 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_10)
        wildMonIndex = 10;
    else
        wildMonIndex = 11;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 11 - wildMonIndex;

    return wildMonIndex;
}

// Mostly equivalent to ChooseWildMonIndex_Land
// NUM_LAND_MONS_ENCOUNTER_SLOTS
u8 GetLandEncounterSlotForMatchCall(void)
{
    int rand = Random() % ENCOUNTER_CHANCE_LAND_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_0)
        return 0;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_1)
        return 1;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_2)
        return 2;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_3)
        return 3;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_3 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_4)
        return 4;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_4 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_5)
        return 5;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_5 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_6)
        return 6;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_6 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_7)
        return 7;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_7 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_8)
        return 8;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_8 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_9)
        return 9;
    else if (rand >= ENCOUNTER_CHANCE_LAND_MONS_SLOT_9 && rand < ENCOUNTER_CHANCE_LAND_MONS_SLOT_10)
        return 10;
    else
        return 11;
}

// NUM_WATER_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Water(void)
{
    u32 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_WATER_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_3)
        wildMonIndex = 3;
    else
        wildMonIndex = 4;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 4 - wildMonIndex;

    return wildMonIndex;
}

// Mostly equivalent to ChooseWildMonIndex_WaterRock
// NUM_WATER_MONS_ENCOUNTER_SLOTS
u8 GetWaterEncounterSlotForMatchCall(void)
{
    int rand = Random() % ENCOUNTER_CHANCE_WATER_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_0)
        return 0;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_1)
        return 1;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_2)
        return 2;
    else if (rand >= ENCOUNTER_CHANCE_WATER_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_WATER_MONS_SLOT_3)
        return 3;
    else
        return 4;
}


// NUM_ROCK_SMASH_MONS_ENCOUNTER_SLOTS
u32 ChooseWildMonIndex_Rocks(void)
{
    u32 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % ENCOUNTER_CHANCE_ROCK_SMASH_MONS_TOTAL;

    if (rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_0)
        wildMonIndex = 0;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_1)
        wildMonIndex = 1;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_1 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_2)
        wildMonIndex = 2;
    else if (rand >= ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_2 && rand < ENCOUNTER_CHANCE_ROCK_SMASH_MONS_SLOT_3)
        wildMonIndex = 3;
    else
        wildMonIndex = 4;

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    if (swap)
        wildMonIndex = 4 - wildMonIndex;

    return wildMonIndex;
}

// NUM_FISHING_MONS_ENCOUNTER_SLOTS
static u32 ChooseWildMonIndex_Fishing(u8 rod)
{
    u8 wildMonIndex = 0;
    bool8 swap = FALSE;
    u8 rand = Random() % max(max(ENCOUNTER_CHANCE_FISHING_MONS_OLD_ROD_TOTAL, ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_TOTAL),
                             ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_TOTAL);

    if (LURE_STEP_COUNT != 0 && (Random() % 10 < 2))
        swap = TRUE;

    switch (rod)
    {
    case OLD_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_OLD_ROD_SLOT_0)
            wildMonIndex = 0;
        else
            wildMonIndex = 1;

        if (swap)
            wildMonIndex = 1 - wildMonIndex;
        break;
    case GOOD_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_2)
            wildMonIndex = 2;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_2 && rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_3)
            wildMonIndex = 3;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_3 && rand < ENCOUNTER_CHANCE_FISHING_MONS_GOOD_ROD_SLOT_4)
            wildMonIndex = 4;

        if (swap)
            wildMonIndex = 6 - wildMonIndex;
        break;
    case SUPER_ROD:
        if (rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_5)
            wildMonIndex = 5;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_5 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_6)
            wildMonIndex = 6;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_6 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_7)
            wildMonIndex = 7;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_7 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_8)
            wildMonIndex = 8;
        if (rand >= ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_8 && rand < ENCOUNTER_CHANCE_FISHING_MONS_SUPER_ROD_SLOT_9)
            wildMonIndex = 9;

        if (swap)
            wildMonIndex = 14 - wildMonIndex;
        break;
    }
    return wildMonIndex;
}

u8 ChooseWildMonLevel(const struct WildPokemon *wildPokemon, u8 wildMonIndex, enum WildPokemonArea area)
{
    u8 min;
    u8 max;
    u8 range;
    u8 rand;

    if (LURE_STEP_COUNT == 0)
    {
        // Make sure minimum level is less than maximum level
        if (wildPokemon[wildMonIndex].maxLevel >= wildPokemon[wildMonIndex].minLevel)
        {
            min = wildPokemon[wildMonIndex].minLevel;
            max = wildPokemon[wildMonIndex].maxLevel;
        }
        else
        {
            min = wildPokemon[wildMonIndex].maxLevel;
            max = wildPokemon[wildMonIndex].minLevel;
        }
        range = max - min + 1;
        rand = Random() % range;

        // check ability for max level mon
        if (!GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        {
            enum Ability ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);
            if (ability == ABILITY_HUSTLE || ability == ABILITY_VITAL_SPIRIT || ability == ABILITY_PRESSURE)
            {
                if (Random() % 2 == 0)
                    return max;

                if (rand != 0)
                    rand--;
            }
        }
        return min + rand;
    }
    else
    {
        // Looks for the max level of all slots that share the same species as the selected slot.
        max = GetMaxLevelOfSpeciesInWildTable(wildPokemon, wildPokemon[wildMonIndex].species, area);
        if (max > 0)
            return max + 1;
        else // Failsafe
            return wildPokemon[wildMonIndex].maxLevel + 1;
    }
}

u16 GetCurrentMapWildMonHeaderId(void)
{
    u16 i;

    for (i = 0; ; i++)
    {
        const struct WildPokemonHeader *wildHeader = &gWildMonHeaders[i];
        if (wildHeader->mapGroup == MAP_GROUP(MAP_UNDEFINED))
            break;

        if (gWildMonHeaders[i].mapGroup == gSaveBlock1Ptr->location.mapGroup &&
            gWildMonHeaders[i].mapNum == gSaveBlock1Ptr->location.mapNum)
        {
            if (gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_ALTERING_CAVE) &&
                gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_ALTERING_CAVE))
            {
                u16 alteringCaveId = VarGet(VAR_ALTERING_CAVE_WILD_SET);
                if (alteringCaveId >= NUM_ALTERING_CAVE_TABLES)
                    alteringCaveId = 0;

                i += alteringCaveId;
            }
            // Pokémon World: Unova's tables come in fours, one per season (tools/pokemon_world/bw/encounters.py);
            // like Black and White, the season follows the month (January, May and September are spring)
            else if (GetRegionForSectionId(gMapHeader.regionMapSectionId) == REGION_UNOVA)
            {
                u32 season = (GetMonth() - MONTH_JAN) % 4;
                if (gWildMonHeaders[i + 3].mapGroup == gWildMonHeaders[i].mapGroup
                 && gWildMonHeaders[i + 3].mapNum == gWildMonHeaders[i].mapNum)
                    i += season;
            }
            // Proyecto Sinnoh: tras la Liga se usa la tabla siguiente del mismo mapa, si existe
            else if (FlagGet(FLAG_SYS_GAME_CLEAR)
                  && gWildMonHeaders[i + 1].mapGroup == gWildMonHeaders[i].mapGroup
                  && gWildMonHeaders[i + 1].mapNum == gWildMonHeaders[i].mapNum)
            {
                i++;
            }

            return i;
        }
    }

    return HEADER_NONE;
}

enum TimeOfDay GetTimeOfDayForEncounters(u32 headerId, enum WildPokemonArea area)
{
    const struct WildPokemonInfo *wildMonInfo;
    enum TimeOfDay timeOfDay = GetTimeOfDay();

    if (!OW_TIME_OF_DAY_ENCOUNTERS)
        return TIME_OF_DAY_DEFAULT;

    if (InBattlePike() || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        return OW_TIME_OF_DAY_FALLBACK;

    switch (area)
    {
    default:
    case WILD_AREA_LAND:
        wildMonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo;
        break;
    case WILD_AREA_WATER:
        wildMonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo;
        break;
    case WILD_AREA_ROCKS:
        wildMonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].rockSmashMonsInfo;
        break;
    case WILD_AREA_FISHING:
        wildMonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].fishingMonsInfo;
        break;
    case WILD_AREA_HIDDEN:
        wildMonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].hiddenMonsInfo;
        break;
    }

    if (wildMonInfo == NULL && !OW_TIME_OF_DAY_DISABLE_FALLBACK)
        return OW_TIME_OF_DAY_FALLBACK;
    else
        return GenConfigTimeOfDay(timeOfDay);
}

static u8 PickWildMonNature(enum Species species)
{
    u8 i;
    struct Pokeblock *safariPokeblock;
    u8 natures[NUM_NATURES];

    if (GetSafariZoneFlag() == TRUE && Random() % 100 < 80)
    {
        safariPokeblock = SafariZoneGetActivePokeblock();
        if (safariPokeblock != NULL)
        {
            for (i = 0; i < NUM_NATURES; i++)
                natures[i] = i;
            Shuffle(natures, NUM_NATURES, sizeof(natures[0]));
            for (i = 0; i < NUM_NATURES; i++)
            {
                if (PokeblockGetGain(natures[i], safariPokeblock) > 0)
                    return natures[i];
            }
        }
    }

    return GetSynchronizedNature(WILDMON_ORIGIN, species);
}

void CreateWildMon(enum Species species, u8 level)
{
    extern u16 PW_KalosHyperWild(u16 species, u8 *level);
    extern void PW_ShadowWildMon(void);
    extern u16 PW_StoryWild(u16 species, u8 *level);
    extern u16 PW_WildForms(u16 species, u8 *level);
    extern u16 PW_PalParkWild(u16 species);
    species = PW_PalParkWild(species);              // Pokémon World: today's Pal Park Pokémon (src/pw_palpark.c)
    species = PW_KalosHyperWild(species, &level);   // Pokémon World: Hyperspace Johto's Kalos Pokémon
    species = PW_StoryWild(species, &level);        // Pokémon World: the Paldea story's Pokémon (src/pw_story.c)
    species = PW_WildForms(species, &level);        // Pokémon World: random forms and extra forms (src/pw_forms.c)
    ZeroEnemyPartyMons();
    u32 personality = GetMonPersonality(species, GetSynchronizedGender(WILDMON_ORIGIN, species), PickWildMonNature(species), RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], species, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][0]);
    PW_ShadowWildMon();   // Pokémon World: Mission 3's wild Shadow Pokémon (src/pw_shadow.c)
}

#ifdef BUGFIX
#define TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildPokemon, type, ability, ptr, count) TryGetAbilityInfluencedWildMonIndex(wildPokemon, type, ability, ptr, count)
#else
#define TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildPokemon, type, ability, ptr, count) TryGetAbilityInfluencedWildMonIndex(wildPokemon, type, ability, ptr)
#endif

// Tras ganar la Liga, en las rutas de Sinnoh también salen Pokémon de otras regiones (como con la Pokédex Nacional en Platino).
static u16 SinnohPostgameSpecies(enum WildPokemonArea area)
{
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    u32 i, n = 0, pick;
    if (!FlagGet(FLAG_SYS_GAME_CLEAR) || Random() % 100 >= 20)
        return SPECIES_NONE;
    for (i = 0; i < ARRAY_COUNT(sSinnohPostgameEncounters); i++)
        if (sSinnohPostgameEncounters[i].map == map && sSinnohPostgameEncounters[i].area == area)
            n++;
    if (n == 0)
        return SPECIES_NONE;
    pick = Random() % (n * 4);
    for (i = 0; i < ARRAY_COUNT(sSinnohPostgameEncounters); i++)
    {
        if (sSinnohPostgameEncounters[i].map == map && sSinnohPostgameEncounters[i].area == area)
        {
            if (pick < 4)
                return sSinnohPostgameEncounters[i].species[pick];
            pick -= 4;
        }
    }
    return SPECIES_NONE;
}

bool8 TryGenerateWildMon(const struct WildPokemonInfo *wildMonInfo, enum WildPokemonArea area, u8 flags)
{
    u8 wildMonIndex = 0;
    u8 level;
    u16 postgameSpecies;

    switch (area)
    {
    case WILD_AREA_LAND:
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_STEEL, ABILITY_MAGNET_PULL, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_STATIC, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_LIGHTNING_ROD >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_LIGHTNING_ROD, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_FLASH_FIRE >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_FIRE, ABILITY_FLASH_FIRE, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_HARVEST >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_GRASS, ABILITY_HARVEST, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_STORM_DRAIN >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_WATER, ABILITY_STORM_DRAIN, &wildMonIndex, NUM_LAND_MONS_ENCOUNTER_SLOTS))
            break;

        wildMonIndex = ChooseWildMonIndex_Land();
        break;
    case WILD_AREA_WATER:
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_STEEL, ABILITY_MAGNET_PULL, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;
        if (TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_STATIC, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_LIGHTNING_ROD >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_ELECTRIC, ABILITY_LIGHTNING_ROD, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_FLASH_FIRE >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_FIRE, ABILITY_FLASH_FIRE, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_HARVEST >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_GRASS, ABILITY_HARVEST, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;
        if (OW_STORM_DRAIN >= GEN_8 && TRY_GET_ABILITY_INFLUENCED_WILD_MON_INDEX(wildMonInfo->wildPokemon, TYPE_WATER, ABILITY_STORM_DRAIN, &wildMonIndex, NUM_WATER_MONS_ENCOUNTER_SLOTS))
            break;

        wildMonIndex = ChooseWildMonIndex_Water();
        break;
    case WILD_AREA_ROCKS:
        wildMonIndex = ChooseWildMonIndex_Rocks();
        break;
    default:
    case WILD_AREA_FISHING:
    case WILD_AREA_HIDDEN:
        break;
    }

    level = ChooseWildMonLevel(wildMonInfo->wildPokemon, wildMonIndex, area);
    if (flags & WILD_CHECK_REPEL && !IsWildLevelAllowedByRepel(level))
        return FALSE;
    if (gMapHeader.mapLayoutId != LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS && flags & WILD_CHECK_KEEN_EYE && !IsAbilityAllowingEncounter(level))
        return FALSE;

    if (area == WILD_AREA_LAND && SinnohTrophyGardenOverride() != SPECIES_NONE)
        CreateWildMon(VarGet(VAR_SN_TROPHY_SPECIES), level);
    else if ((area == WILD_AREA_LAND || area == WILD_AREA_WATER) && (postgameSpecies = SinnohPostgameSpecies(area)) != SPECIES_NONE)
        CreateWildMon(postgameSpecies, level);
    else
        CreateWildMon(wildMonInfo->wildPokemon[wildMonIndex].species, level);
    return TRUE;
}

static u16 GenerateFishingWildMon(const struct WildPokemonInfo *wildMonInfo, u8 rod)
{
    u8 wildMonIndex = ChooseWildMonIndex_Fishing(rod);
    enum Species wildMonSpecies = wildMonInfo->wildPokemon[wildMonIndex].species;
    u8 level = ChooseWildMonLevel(wildMonInfo->wildPokemon, wildMonIndex, WILD_AREA_FISHING);

    UpdateChainFishingStreak();
    CreateWildMon(wildMonSpecies, level);
    return wildMonSpecies;
}

static bool8 EncounterOddsCheck(u16 encounterRate)
{
    if (Random() % MAX_ENCOUNTER_RATE < encounterRate)
        return TRUE;
    else
        return FALSE;
}

// Returns true if it will try to create a wild encounter.
static bool8 WildEncounterCheck(u32 encounterRate, bool8 ignoreAbility)
{
    encounterRate *= 16;
    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE))
        encounterRate = encounterRate * 80 / 100;
    ApplyFluteEncounterRateMod(&encounterRate);
    ApplyCleanseTagEncounterRateMod(&encounterRate);
    if (LURE_STEP_COUNT != 0)
        encounterRate *= 2;
    if (!ignoreAbility && !GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
    {
        enum Ability ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);

        if (ability == ABILITY_STENCH && gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
            encounterRate = encounterRate * 3 / 4;
        else if (ability == ABILITY_STENCH)
            encounterRate /= 2;
        else if (ability == ABILITY_ILLUMINATE)
            encounterRate *= 2;
        else if (ability == ABILITY_WHITE_SMOKE)
            encounterRate /= 2;
        else if (ability == ABILITY_ARENA_TRAP)
            encounterRate *= 2;
        else if (ability == ABILITY_SAND_VEIL && gSaveBlock1Ptr->weather == WEATHER_SANDSTORM)
            encounterRate /= 2;
        else if (ability == ABILITY_SNOW_CLOAK && gSaveBlock1Ptr->weather == WEATHER_SNOW)
            encounterRate /= 2;
        else if (ability == ABILITY_QUICK_FEET)
            encounterRate /= 2;
        else if (ability == ABILITY_INFILTRATOR && OW_INFILTRATOR >= GEN_8)
            encounterRate /= 2;
        else if (ability == ABILITY_NO_GUARD)
            encounterRate *= 2;
    }
    if (encounterRate > MAX_ENCOUNTER_RATE)
        encounterRate = MAX_ENCOUNTER_RATE;
    return EncounterOddsCheck(encounterRate);
}

// When you first step on a different type of metatile, there's a 40% chance it
// skips the wild encounter check entirely.
static bool8 AllowWildCheckOnNewMetatile(void)
{
    if (Random() % 100 >= 60)
        return FALSE;
    else
        return TRUE;
}

bool8 AreLegendariesInSootopolisPreventingEncounters(void)
{
    if (gSaveBlock1Ptr->location.mapGroup != MAP_GROUP(MAP_SOOTOPOLIS_CITY)
     || gSaveBlock1Ptr->location.mapNum != MAP_NUM(MAP_SOOTOPOLIS_CITY))
    {
        return FALSE;
    }

    return FlagGet(FLAG_LEGENDARIES_IN_SOOTOPOLIS);
}

bool8 StandardWildEncounter(u16 curMetatileBehavior, u16 prevMetatileBehavior)
{
    u32 headerId;
    enum TimeOfDay timeOfDay;
    struct Roamer *roamer;

    if (sWildEncountersDisabled == TRUE)
        return FALSE;

    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
    {
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS)
        {
            headerId = GetBattlePikeWildMonHeaderId();
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;
            else if (TryGenerateWildMon(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE) != TRUE)
                return FALSE;
            else if (!TryGenerateBattlePikeWildMon(TRUE))
                return FALSE;

            BattleSetup_StartBattlePikeWildBattle();
            return TRUE;
        }
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
        {
            headerId = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;
            else if (TryGenerateWildMon(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE) != TRUE)
                return FALSE;

            GenerateBattlePyramidWildMon(SPECIES_NONE);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }
    else
    {
        if (MetatileBehavior_IsLandWildEncounter(curMetatileBehavior) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo == NULL)
                return FALSE;
            else if (SinnohRadar_TryEncounter(headerId, gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo))
            {
                BattleSetup_StartWildBattle();
                return TRUE;
            }
            else if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                roamer = &gSaveBlock1Ptr->roamer[gEncounteredRoamerIndex];
                if (!IsWildLevelAllowedByRepel(roamer->level))
                    return FALSE;

                BattleSetup_StartRoamerBattle();
                return TRUE;
            }
            else
            {
                if (DoMassOutbreakEncounterTest() == TRUE && SetUpMassOutbreakEncounter(WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    BattleSetup_StartWildBattle();
                    return TRUE;
                }

                // try a regular wild land encounter
                if (TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    if (TryDoDoubleWildBattle())
                    {
                        struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                        TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, WILD_CHECK_KEEN_EYE);
                        gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                        BattleSetup_StartDoubleWildBattle();
                    }
                    else
                    {
                        BattleSetup_StartWildBattle();
                    }
                    return TRUE;
                }

                return FALSE;
            }
        }
        else if (MetatileBehavior_IsWaterWildEncounter(curMetatileBehavior) == TRUE
                 || (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) && MetatileBehavior_IsBridgeOverWater(curMetatileBehavior) == TRUE))
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

            if (AreLegendariesInSootopolisPreventingEncounters() == TRUE)
                return FALSE;
            else if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo == NULL)
                return FALSE;
            else if (prevMetatileBehavior != curMetatileBehavior && !AllowWildCheckOnNewMetatile())
                return FALSE;
            else if (WildEncounterCheck(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo->encounterRate, FALSE) != TRUE)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                roamer = &gSaveBlock1Ptr->roamer[gEncounteredRoamerIndex];
                if (!IsWildLevelAllowedByRepel(roamer->level))
                    return FALSE;

                BattleSetup_StartRoamerBattle();
                return TRUE;
            }
            else // try a regular surfing encounter
            {
                if (TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
                {
                    gIsSurfingEncounter = TRUE;
                    if (TryDoDoubleWildBattle())
                    {
                        struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                        TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, WILD_CHECK_KEEN_EYE);
                        gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                        BattleSetup_StartDoubleWildBattle();
                    }
                    else
                    {
                        BattleSetup_StartWildBattle();
                    }
                    return TRUE;
                }

                return FALSE;
            }
        }
    }

    return FALSE;
}

void RockSmashWildEncounter(void)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay;

    if (headerId != HEADER_NONE)
    {
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_ROCKS);

        const struct WildPokemonInfo *wildPokemonInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].rockSmashMonsInfo;

        if (wildPokemonInfo == NULL)
        {
            gSpecialVar_Result = FALSE;
        }
        else if (WildEncounterCheck(wildPokemonInfo->encounterRate, TRUE) == TRUE
         && TryGenerateWildMon(wildPokemonInfo, WILD_AREA_ROCKS, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE) == TRUE)
        {
            if (TryDoDoubleWildBattle())
            {
                struct Pokemon mon1 = gParties[B_TRAINER_OPPONENT_A][0];
                TryGenerateWildMon(wildPokemonInfo, WILD_AREA_ROCKS, WILD_CHECK_REPEL | WILD_CHECK_KEEN_EYE);
                gParties[B_TRAINER_OPPONENT_A][1] = mon1;
                BattleSetup_StartDoubleWildBattle();
                gSpecialVar_Result = TRUE;
            }
            else {
                BattleSetup_StartWildBattle();
                gSpecialVar_Result = TRUE;
            }
        }
        else
        {
            gSpecialVar_Result = FALSE;
        }
    }
    else
    {
        gSpecialVar_Result = FALSE;
    }
}

bool8 SweetScentWildEncounter(void)
{
    s16 x, y;
    u32 headerId;
    enum TimeOfDay timeOfDay;

    PlayerGetDestCoords(&x, &y);
    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
    {
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS)
        {
            headerId = GetBattlePikeWildMonHeaderId();
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (TryGenerateWildMon(gBattlePikeWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0) != TRUE)
                return FALSE;

            TryGenerateBattlePikeWildMon(FALSE);
            BattleSetup_StartBattlePikeWildBattle();
            return TRUE;
        }
        if (gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR)
        {
            headerId = gSaveBlock2Ptr->frontier.curChallengeBattleNum;
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (TryGenerateWildMon(gBattlePyramidWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0) != TRUE)
                return FALSE;

            GenerateBattlePyramidWildMon(SPECIES_NONE);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }
    else
    {
        if (MetatileBehavior_IsLandWildEncounter(MapGridGetMetatileBehaviorAt(x, y)) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);

            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo == NULL)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                BattleSetup_StartRoamerBattle();
                return TRUE;
            }

            if (DoMassOutbreakEncounterTest() == TRUE)
                SetUpMassOutbreakEncounter(0);
            else
                TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo, WILD_AREA_LAND, 0);

            BattleSetup_StartWildBattle();
            return TRUE;
        }
        else if (MetatileBehavior_IsWaterWildEncounter(MapGridGetMetatileBehaviorAt(x, y)) == TRUE)
        {
            timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

            if (AreLegendariesInSootopolisPreventingEncounters() == TRUE)
                return FALSE;
            if (gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo == NULL)
                return FALSE;

            if (TryStartRoamerEncounter())
            {
                BattleSetup_StartRoamerBattle();
                return TRUE;
            }

            TryGenerateWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo, WILD_AREA_WATER, 0);
            BattleSetup_StartWildBattle();
            return TRUE;
        }
    }

    return FALSE;
}

bool8 DoesCurrentMapHaveFishingMons(void)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_FISHING);

    if (headerId != HEADER_NONE && gWildMonHeaders[headerId].encounterTypes[timeOfDay].fishingMonsInfo != NULL)
        return TRUE;
    else
        return FALSE;
}

void FishingWildEncounter(u8 rod)
{
    enum Species species;
    u32 headerId;
    s16 x, y;
    enum TimeOfDay timeOfDay;

    gIsFishingEncounter = TRUE;
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    if (CheckFeebasAtCoords(x, y) == TRUE)
    {
        u8 level = ChooseWildMonLevel(&gWildFeebas, 0, WILD_AREA_FISHING);

        species = gWildFeebas.species;
        CreateWildMon(species, level);
    }
    else
    {
        headerId = GetCurrentMapWildMonHeaderId();
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_FISHING);
        species = GenerateFishingWildMon(gWildMonHeaders[headerId].encounterTypes[timeOfDay].fishingMonsInfo, rod);
    }

    IncrementGameStat(GAME_STAT_FISHING_ENCOUNTERS);
    SetPokemonAnglerSpecies(species);
    BattleSetup_StartWildBattle();
}

u16 GetLocalWildMon(bool8 *isWaterMon)
{
    u32 headerId;
    enum TimeOfDay timeOfDay;
    const struct WildPokemonInfo *landMonsInfo;
    const struct WildPokemonInfo *waterMonsInfo;

    *isWaterMon = FALSE;
    headerId = GetCurrentMapWildMonHeaderId();
    if (headerId == HEADER_NONE)
        return SPECIES_NONE;

    timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_LAND);
    landMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].landMonsInfo;

    timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);
    waterMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo;

    // Neither
    if (landMonsInfo == NULL && waterMonsInfo == NULL)
        return SPECIES_NONE;
    // Land Pokémon
    else if (landMonsInfo != NULL && waterMonsInfo == NULL)
        return landMonsInfo->wildPokemon[ChooseWildMonIndex_Land()].species;
    // Water Pokémon
    else if (landMonsInfo == NULL && waterMonsInfo != NULL)
    {
        *isWaterMon = TRUE;
        return waterMonsInfo->wildPokemon[ChooseWildMonIndex_Water()].species;
    }
    // Either land or water Pokémon
    if ((Random() % 100) < 80)
    {
        return landMonsInfo->wildPokemon[ChooseWildMonIndex_Land()].species;
    }
    else
    {
        *isWaterMon = TRUE;
        return waterMonsInfo->wildPokemon[ChooseWildMonIndex_Water()].species;
    }
}

u16 GetLocalWaterMon(void)
{
    u32 headerId = GetCurrentMapWildMonHeaderId();
    enum TimeOfDay timeOfDay;

    if (headerId != HEADER_NONE)
    {
        timeOfDay = GetTimeOfDayForEncounters(headerId, WILD_AREA_WATER);

        const struct WildPokemonInfo *waterMonsInfo = gWildMonHeaders[headerId].encounterTypes[timeOfDay].waterMonsInfo;

        if (waterMonsInfo)
            return waterMonsInfo->wildPokemon[ChooseWildMonIndex_Water()].species;
    }
    return SPECIES_NONE;
}

bool8 UpdateRepelCounter(void)
{
    u16 repelLureVar = VarGet(VAR_REPEL_STEP_COUNT);
    u16 steps = REPEL_LURE_STEPS(repelLureVar);
    bool32 isLure = IS_LAST_USED_LURE(repelLureVar);

    if (InBattlePike() || CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE)
        return FALSE;
    if (InUnionRoom() == TRUE)
        return FALSE;

    if (steps != 0)
    {
        steps--;
        if (!isLure)
        {
            VarSet(VAR_REPEL_STEP_COUNT, steps);
            if (steps == 0)
            {
                ScriptContext_SetupScript(EventScript_SprayWoreOff);
                return TRUE;
            }
        }
        else
        {
            VarSet(VAR_REPEL_STEP_COUNT, steps | REPEL_LURE_MASK);
            if (steps == 0)
            {
                ScriptContext_SetupScript(EventScript_SprayWoreOff);
                return TRUE;
            }
        }

    }
    return FALSE;
}

bool8 IsWildLevelAllowedByRepel(u8 wildLevel)
{
    u8 i;

    if (!REPEL_STEP_COUNT)
        return TRUE;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (I_REPEL_INCLUDE_FAINTED == GEN_1 || I_REPEL_INCLUDE_FAINTED >= GEN_6 || GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP))
        {
            if (!GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_IS_EGG))
                return wildLevel >= GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL);
        }
    }

    return FALSE;
}

bool8 IsAbilityAllowingEncounter(u8 level)
{
    enum Ability ability;

    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        return TRUE;

    ability = GetMonAbility(&gParties[B_TRAINER_PLAYER][0]);
    if (ability == ABILITY_KEEN_EYE || ability == ABILITY_INTIMIDATE)
    {
        u8 playerMonLevel = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL);
        if (playerMonLevel > 5 && level <= playerMonLevel - 5 && !(Random() % 2))
            return FALSE;
    }

    return TRUE;
}

static bool8 TryGetRandomWildMonIndexByType(const struct WildPokemon *wildMon, enum Type type, u8 numMon, u8 *monIndex)
{
    u8 validIndexes[numMon]; // variable length array, an interesting feature
    u8 i, validMonCount;

    for (i = 0; i < numMon; i++)
        validIndexes[i] = 0;

    for (validMonCount = 0, i = 0; i < numMon; i++)
    {
        if (GetSpeciesType(wildMon[i].species, 0) == type || GetSpeciesType(wildMon[i].species, 1) == type)
            validIndexes[validMonCount++] = i;
    }

    if (validMonCount == 0 || validMonCount == numMon)
        return FALSE;

    *monIndex = validIndexes[Random() % validMonCount];
    return TRUE;
}

#include "data.h"

static u8 GetMaxLevelOfSpeciesInWildTable(const struct WildPokemon *wildMon, enum Species species, enum WildPokemonArea area)
{
    u8 i, maxLevel = 0, numMon = 0;

    switch (area)
    {
    case WILD_AREA_LAND:
        numMon = NUM_LAND_MONS_ENCOUNTER_SLOTS;
        break;
    case WILD_AREA_WATER:
        numMon = NUM_WATER_MONS_ENCOUNTER_SLOTS;
        break;
    case WILD_AREA_ROCKS:
        numMon = NUM_ROCK_SMASH_MONS_ENCOUNTER_SLOTS;
        break;
    default:
    case WILD_AREA_FISHING:
    case WILD_AREA_HIDDEN:
        break;
    }

    for (i = 0; i < numMon; i++)
    {
        if (wildMon[i].species == species && wildMon[i].maxLevel > maxLevel)
            maxLevel = wildMon[i].maxLevel;
    }

    return maxLevel;
}

#ifdef BUGFIX
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex, u32 size)
#else
static bool8 TryGetAbilityInfluencedWildMonIndex(const struct WildPokemon *wildMon, enum Type type, enum Ability ability, u8 *monIndex)
#endif
{
    if (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SANITY_IS_EGG))
        return FALSE;
    else if (GetMonAbility(&gParties[B_TRAINER_PLAYER][0]) != ability)
        return FALSE;
    else if (Random() % 2 != 0)
        return FALSE;

#ifdef BUGFIX
    return TryGetRandomWildMonIndexByType(wildMon, type, size, monIndex);
#else
    return TryGetRandomWildMonIndexByType(wildMon, type, NUM_LAND_MONS_ENCOUNTER_SLOTS, monIndex);
#endif
}

static void ApplyFluteEncounterRateMod(u32 *encRate)
{
    if (FlagGet(FLAG_SYS_ENC_UP_ITEM) == TRUE)
        *encRate += *encRate / 2;
    else if (FlagGet(FLAG_SYS_ENC_DOWN_ITEM) == TRUE)
        *encRate = *encRate / 2;
}

static void ApplyCleanseTagEncounterRateMod(u32 *encRate)
{
    enum Item heldItem = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM);
    if (gItemsInfo[heldItem].holdEffect == HOLD_EFFECT_REPEL)
        *encRate = *encRate * 2 / 3;
}

bool8 TryDoDoubleWildBattle(void)
{
    if (GetSafariZoneFlag()
      || (WE_DOUBLE_WILD_REQUIRE_2_MONS && GetMonsStateToDoubles() != PLAYER_HAS_TWO_USABLE_MONS))
        return FALSE;
    if (FollowerNPCIsBattlePartner() && FNPC_FLAG_PARTNER_WILD_BATTLES != 0
     && (FNPC_FLAG_PARTNER_WILD_BATTLES == FNPC_ALWAYS || FlagGet(FNPC_FLAG_PARTNER_WILD_BATTLES)) && FNPC_NPC_FOLLOWER_WILD_BATTLE_VS_2 == TRUE)
        return TRUE;
    else if (FlagGet(WE_FLAG_FORCE_DOUBLE_WILD))
        return TRUE;
    else if (RandomPercentage(RNG_NONE, WE_DOUBLE_WILD_CHANCE))
        return TRUE;
    return FALSE;
}

u32 ChooseHiddenMonIndex(void)
{
    #ifdef ENCOUNTER_CHANCE_HIDDEN_MONS_TOTAL
        u8 rand = Random() % ENCOUNTER_CHANCE_HIDDEN_MONS_TOTAL;

        if (rand < ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_0)
            return 0;
        else if (rand >= ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_0 && rand < ENCOUNTER_CHANCE_HIDDEN_MONS_SLOT_1)
            return 1;
        else
            return 2;
    #else
        return 0xFF;
    #endif
}

bool32 MapHasNoEncounterData(void)
{
    return (GetCurrentMapWildMonHeaderId() == HEADER_NONE);
}

// ---- Pokémon World: piece "Black's encounters" (Unova only) ------------------------------------
// Pokémon Black's own wild encounters, read from its code (ov21; tools/pokemon_world/bw/encounters.py
// lists every address): the per-step rate check and its counter, the slots and levels, dark grass's
// double battles, its one fishing rod, and the phenomena (shaking grass, dust clouds, rippling water,
// bridge shadows). Black's tables, as Black keeps them, are src/data/bw_wild.h; the tile classes
// ride on the Unova tileset's metatile ids (tools/pokemon_world/import_bw.py tile_block).
#include "bw_rail.h"
#include "bw_script.h"
#include "event_object_movement.h"
#include "field_effect.h"
#include "field_effect_helpers.h"
#include "constants/field_effects.h"
#include "pokemon_world.h"
#include "data/bw_wild.h"
#include "data/b2_wild.h"   // later Unova's (Black 2's), same format

extern const u8 EventScript_BwPhenomenonItem[];

enum { BW_M_GRASS, BW_M_DARK, BW_M_SPECIAL, BW_M_SURF, BW_M_SPECIAL_SURF, BW_M_FISH, BW_M_SPECIAL_FISH };
static const u8 sBwMethodSlot[7] = {0, 12, 24, 36, 41, 46, 51};     // 0x021a9a5c: +8, +56, +104, +152 ...
static const u8 sBwMethodCount[7] = {12, 12, 12, 5, 5, 5, 5};

// struct 0x021a9350 (44 bytes): the lead's data and these flags (+40)
#define BWF_FISH      (1 << 1)    // method 5 / 6
#define BWF_REPEL     (1 << 2)    // repel steps left (gamedata +49)
#define BWF_NO_REPEL  (1 << 3)    // a phenomenon (mode 1) or mode 2: Repel and Intimidate don't apply
#define BWF_DOUBLE    (1 << 5)
#define BWF_RATE_X2   (1 << 6)
#define BWF_RATE_HALF (1 << 7)
#define BWF_FISH_X2   (1 << 8)
#define BWF_MAGNET    (1 << 12)
#define BWF_STATIC    (1 << 13)
#define BWF_HUSTLE    (1 << 14)
#define BWF_INTIM     (1 << 15)

struct BwEncParam
{
    u32 flags;
    u8 method;
    u8 count;          // +21: 1, or 2 for a dark grass double
    u16 heldItem;      // +24: the first party slot's (not an Egg)
    u8 leadLevel;      // +30: the first Pokémon that can fight (0x0201ab08)
};

static struct
{
    s16 x, y;          // 0x021aa728: where the counter was restarted
    u16 map;
    bool8 moved;
    u32 count;
} sBwSteps;

static struct
{
    bool8 active;
    u8 kind;           // 0x021ab504: 0-3 shaking grass, 4 dust cloud, 5-6 rippling water, 7 bridge shadow
    u8 spriteId;
    u16 map;
    s16 x, y;          // our map coords
    u16 item;          // Black's item id (0x021ab0ac: +0x5bc), read by command 0xBC
    u32 steps;         // stepdata +12 (0x021aabc4)
} sBwPhen;

static bool8 sBwPhenBattle;            // the last wild battle was a phenomenon's (its own theme: src/pokemon.c)

bool32 BwWild_WasPhenomenon(void)
{
    return sBwPhenBattle;
}

static u32 BwRand(u32 n)               // 0x020056ec / 0x02005728: (high 32 bits x n) >> 32
{
    return ((u64)Random32() * n) >> 32;
}

static u32 BwRand100(void)             // 0x021a9dc8 / 0x021aa6e0
{
    return BwRand(0xFFFF) / 656;
}

static u16 BwCurrentMap(void)
{
    return (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
}

static const struct BwWildTable *BwWildCurrentTable(void)
{
    u32 i, season = (GetMonth() - MONTH_JAN) % 4, map = BwCurrentMap();
    for (i = 0; i < ARRAY_COUNT(sBwWildTables); i++)
        if (sBwWildTables[i].map == map && (sBwWildTables[i].season == 0xFF || sBwWildTables[i].season == season))
            return &sBwWildTables[i];
    for (i = 0; i < ARRAY_COUNT(sB2WildTables); i++)
        if (sB2WildTables[i].map == map && (sB2WildTables[i].season == 0xFF || sB2WildTables[i].season == season))
            return &sB2WildTables[i];
    return NULL;
}

static u8 BwTileClassAt(s16 x, s16 y)
{
    u32 id = MapGridGetMetatileIdAt(x, y);
    return id < ARRAY_COUNT(sBwMetatileClass) ? sBwMetatileClass[id] : (BW_TILE_NO_KIND << 4);
}

bool32 BwWild_IsUnova(void)
{
    return GetRegionForSectionId(gMapHeader.regionMapSectionId) == REGION_UNOVA;
}

static void BwSteps_Restart(void)      // 0x021aa6f8
{
    PlayerGetDestCoords(&sBwSteps.x, &sBwSteps.y);
    sBwSteps.map = BwCurrentMap();
    sBwSteps.moved = FALSE;
    sBwSteps.count = 0;
}

static void BwSteps_Update(void)       // 0x021aa728
{
    s16 x, y;
    if (sBwSteps.moved)
    {
        if (sBwSteps.count < (10 << 12))
            sBwSteps.count++;
        return;
    }
    PlayerGetDestCoords(&x, &y);
    if (x != sBwSteps.x || y != sBwSteps.y || BwCurrentMap() != sBwSteps.map)
    {
        sBwSteps.moved = TRUE;
        sBwSteps.count++;
    }
}

static bool32 BwCanFight(struct Pokemon *mon)   // 0x0201ad18: not an Egg, HP left
{
    return GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(mon, MON_DATA_IS_EGG) && GetMonData(mon, MON_DATA_HP);
}

// 0x021a9350 + 0x021a9828: the lead's ability and item effects. mode: 0 a step, 1 a phenomenon
static void BwEncParam_Init(struct BwEncParam *p, u32 method, u32 mode)
{
    struct Pokemon *lead = &gParties[B_TRAINER_PLAYER][0];
    u32 weather = gSaveBlock1Ptr->weather, i, able = 0;

    memset(p, 0, sizeof(*p));
    p->method = method;
    if (method == BW_M_FISH || method == BW_M_SPECIAL_FISH)
        p->flags |= BWF_FISH;
    if (GetMonData(lead, MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(lead, MON_DATA_IS_EGG))
    {
        enum Ability ability = GetMonAbility(lead);
        p->heldItem = GetMonData(lead, MON_DATA_HELD_ITEM);
        switch (ability)
        {
        case ABILITY_ILLUMINATE: case ABILITY_ARENA_TRAP: case ABILITY_NO_GUARD:
            p->flags |= BWF_RATE_X2;
            break;
        case ABILITY_STENCH: case ABILITY_WHITE_SMOKE: case ABILITY_QUICK_FEET:
            p->flags |= BWF_RATE_HALF;
            break;
        case ABILITY_SAND_VEIL:       // Black's weather 3 or 12: its sandstorms
            if (weather == WEATHER_SANDSTORM)
                p->flags |= BWF_RATE_HALF;
            break;
        case ABILITY_SNOW_CLOAK:      // Black's weather 1, 4 or 5: snow
            if (weather == WEATHER_SNOW || weather == WEATHER_SNOW_LIGHT || weather == WEATHER_SNOW_HEAVY)
                p->flags |= BWF_RATE_HALF;
            break;
        case ABILITY_SUCTION_CUPS: case ABILITY_STICKY_HOLD:
            if (p->flags & BWF_FISH)
                p->flags |= BWF_FISH_X2;
            break;
        case ABILITY_COMPOUND_EYES:   // +40 bit 9: the wild Pokémon's held item (our battle setup's own)
        case ABILITY_CUTE_CHARM:      // 67%: our CreateWildMon's own Cute Charm
            break;
        default:
            if (BwRand100() >= 50)    // 0x021a98ee
            {
                if (ability == ABILITY_MAGNET_PULL)
                    p->flags |= BWF_MAGNET;
                else if (ability == ABILITY_STATIC)
                    p->flags |= BWF_STATIC;
                else if (ability == ABILITY_PRESSURE || ability == ABILITY_HUSTLE || ability == ABILITY_VITAL_SPIRIT)
                    p->flags |= BWF_HUSTLE;
                else if (ability == ABILITY_INTIMIDATE || ability == ABILITY_KEEN_EYE)
                    p->flags |= BWF_INTIM;
                // Synchronize: our CreateWildMon's own
            }
            break;
        }
    }
    if (REPEL_STEP_COUNT != 0)
        p->flags |= BWF_REPEL;
    if (mode == 1 || mode == 2)
        p->flags |= BWF_NO_REPEL;
    for (i = 0; i < PARTY_SIZE; i++)          // 0x0201aa50
        if (BwCanFight(&gParties[B_TRAINER_PLAYER][i]))
            able++;
    if (method == BW_M_DARK && able >= 2 && BwRand100() < 40)
        p->flags |= BWF_DOUBLE;
    if (p->flags & (BWF_INTIM | BWF_REPEL))
    {
        for (i = 0; i < PARTY_SIZE; i++)      // 0x0201ab08
        {
            if (BwCanFight(&gParties[B_TRAINER_PLAYER][i]))
            {
                p->leadLevel = GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL);
                break;
            }
        }
    }
    p->count = (p->flags & BWF_DOUBLE) ? 2 : 1;
}

static u32 BwModifyRate(const struct BwEncParam *p, u32 rate)     // 0x021a94b0
{
    u32 r = rate;
    if (p->flags & BWF_FISH)
    {
        if (p->flags & BWF_FISH_X2)
            r *= 2;
        return min(r, 100);
    }
    if (p->flags & BWF_RATE_X2)
        r *= 2;
    else if (p->flags & BWF_RATE_HALF)
        r /= 2;
    if (p->heldItem == ITEM_CLEANSE_TAG || p->heldItem == ITEM_PURE_INCENSE)
        r = rate * 2 / 3;
    return min(r, 100);   // then 0x02010fb0: the Entralink's Encounter Power (none: unchanged)
}

static bool32 BwRateCheck(u32 rate)    // 0x021aa3fc
{
    rate = min(rate, 100);
    if (sBwSteps.count == 0)
        return FALSE;
    if (sBwSteps.count == 1)
        rate = 1;
    return BwRand100() <= rate;
}

static u32 BwPickSlot(u32 method)      // 0x021a9de0 / 0x021a9e64 / 0x021a9e98
{
    static const u8 sLand[] = {20, 40, 50, 60, 70, 80, 85, 90, 94, 98, 99, 100};
    static const u8 sSurf[] = {60, 90, 95, 99, 100};
    static const u8 sFish[] = {40, 80, 95, 99, 100};
    const u8 *t = method <= BW_M_SPECIAL ? sLand : (method <= BW_M_SPECIAL_SURF ? sSurf : sFish);
    u32 r = BwRand100(), i;
    for (i = 0; t[i] != 100 && r >= t[i]; i++)
        ;
    return i;
}

// 0x021a9c58: Magnet Pull / Static (0x021a9b68: a slot of that type), else the method's picker
static u32 BwChooseSlot(const struct BwEncParam *p, const struct BwWildSlot *slots)
{
    u32 n = sBwMethodCount[p->method];
    enum Type type = (p->flags & BWF_MAGNET) ? TYPE_STEEL : ((p->flags & BWF_STATIC) ? TYPE_ELECTRIC : TYPE_NONE);
    if (type != TYPE_NONE)
    {
        u8 match[12];
        u32 i, m = 0;
        for (i = 0; i < n; i++)
            if (slots[i].species != SPECIES_NONE
             && (GetSpeciesType(slots[i].species, 0) == type || GetSpeciesType(slots[i].species, 1) == type))
                match[m++] = i;
        if (m != 0)
            return match[BwRand100() % m];
    }
    return BwPickSlot(p->method);
}

static u8 BwSlotLevel(const struct BwEncParam *p, const struct BwWildSlot *slots, u32 slot)   // 0x021a9b00, 0x021a9be8
{
    s32 range = slots[slot].maxLevel - slots[slot].minLevel;
    u32 level, i, best;
    bool32 ranged = FALSE;
    if (range < 0)
        range = 0;
    level = slots[slot].minLevel + BwRand100() % (range + 1);
    if (!(p->flags & BWF_HUSTLE))
        return level;
    best = level;
    for (i = 0; i < sBwMethodCount[p->method]; i++)
    {
        if (slots[i].minLevel != slots[i].maxLevel)
            ranged = TRUE;
        if (slots[i].species == slots[slot].species && slots[i].maxLevel > best)
            best = slots[i].maxLevel;
    }
    if (level + 5 <= best && ranged)
        return level + 5;
    return best;
}

static bool32 BwLevelBlocked(const struct BwEncParam *p, u32 level)   // 0x021a996c
{
    if (p->flags & BWF_NO_REPEL)
        return FALSE;
    if ((p->flags & BWF_INTIM) && p->leadLevel >= level + 5)
        return TRUE;
    if (!(p->flags & BWF_FISH) && (p->flags & BWF_REPEL) && level < p->leadLevel)
        return TRUE;
    return FALSE;
}

// 0x021a954c / 0x021a9508: the battle's Pokémon into the enemy party; FALSE: none (all blocked)
static bool32 BwGenerateMons(struct BwEncParam *p, const struct BwWildTable *t)
{
    static struct Pokemon sFirst;
    const struct BwWildSlot *slots = &t->slots[sBwMethodSlot[p->method]];
    u32 i, ok = 0;
    for (i = 0; i < p->count; i++)
    {
        u32 slot = BwChooseSlot(p, slots);
        u8 level = BwSlotLevel(p, slots, slot);
        if (slots[slot].species == SPECIES_NONE)
            continue;
        if (!BwLevelBlocked(p, level))
            ok++;
        CreateWildMon(slots[slot].species, level);
        if (i == 0 && p->count == 2)
            sFirst = gParties[B_TRAINER_OPPONENT_A][0];
    }
    if (ok == 0)
        return FALSE;
    if (p->count == 2)
    {
        if (ok == 1)                    // 0x021aa056: one left: a single battle (the first one)
        {
            gParties[B_TRAINER_OPPONENT_A][0] = sFirst;
            p->count = 1;
        }
        else
        {
            gParties[B_TRAINER_OPPONENT_A][1] = gParties[B_TRAINER_OPPONENT_A][0];
            gParties[B_TRAINER_OPPONENT_A][0] = sFirst;
        }
    }
    return TRUE;
}

// --- phenomena
static void BwPhen_Clear(void)         // 0x021aafa0 (+ 0x021aaffc: its effect object)
{
    if (sBwPhen.spriteId != MAX_SPRITES && gSprites[sBwPhen.spriteId].inUse
     && gSprites[sBwPhen.spriteId].callback == WaitFieldEffectSpriteAnim)
        DestroySprite(&gSprites[sBwPhen.spriteId]);
    sBwPhen.active = FALSE;
    sBwPhen.spriteId = MAX_SPRITES;
}

// The phenomenon's effect: Black's own is a 3D effect object (0x021adaac) with its sound; ours are
// our field effects, restarted while it lasts (src/field_control_avatar.c, every field frame).
void BwWild_FieldUpdate(void)
{
    static const u8 sEffects[8] = {FLDEFF_SHAKING_GRASS, FLDEFF_SHAKING_LONG_GRASS, FLDEFF_SHAKING_GRASS, FLDEFF_SHAKING_GRASS,
                                   FLDEFF_CAVE_DUST, FLDEFF_WATER_SURFACING, FLDEFF_WATER_SURFACING, FLDEFF_SAND_HOLE};
    struct Sprite *s;
    if (!sBwPhen.active)
        return;
    if (sBwPhen.map != BwCurrentMap())
    {
        sBwPhen.active = FALSE;         // 0x021aab74: another zone: it's gone
        sBwPhen.spriteId = MAX_SPRITES;
        return;
    }
    s = (sBwPhen.spriteId != MAX_SPRITES) ? &gSprites[sBwPhen.spriteId] : NULL;
    if (s && s->inUse && s->callback == WaitFieldEffectSpriteAnim)
        return;
    gFieldEffectArguments[0] = sBwPhen.x;
    gFieldEffectArguments[1] = sBwPhen.y;
    gFieldEffectArguments[2] = 0xFF;
    gFieldEffectArguments[3] = 2;
    sBwPhen.spriteId = FieldEffectStart(sEffects[sBwPhen.kind & 7]);
}

u16 BwWild_PhenomenonItem(void)        // 0x021aab48, command 0xBC
{
    return sBwPhen.item;
}

static void BwPhen_TrySpawn(const struct BwWildTable *t)   // 0x021aa80c
{
    static const u8 sSteps[3] = {20, 20, 5}, sChance[3] = {10, 10, 15};      // 0x021d8e70
    static const s8 sArea[5][4] = {{-5, 5, -5, 5}, {0, 5, -5, 5}, {-5, 0, -5, 5}, {-5, 5, -5, 0}, {-5, 5, 0, 5}};  // 0x021d8e76
    s16 ox, oy, px, py, bx, by, lx, ly, x0, x1, y0, y1, x, y;
    u8 cx[121], cy[121], ck[121];
    u32 n = 0, cls = t->phenomenonClass <= 2 ? t->phenomenonClass : 0;
    const s8 *a;

    if (sBwPhen.active || !PW_HasBadge(REGION_UNOVA, 0) || BwRail_PlayerOnRail())
        return;
    if (sBwPhen.steps != 0xFFFFFFFF)
        sBwPhen.steps++;
    if (sBwPhen.steps < sSteps[cls])
        return;
    if (BwRand(1000) >= 10u * sChance[cls])
    {
        sBwPhen.steps = 0;          // 0x021aabec
        return;
    }
    // 0x021aabf4: the player's 32 x 32 block of Black's matrix, and a part of the square around
    BwScript_ZoneOrigin(&ox, &oy);
    PlayerGetDestCoords(&px, &py);
    px = px - MAP_OFFSET + ox;
    py = py - MAP_OFFSET + oy;
    bx = px & ~31, by = py & ~31, lx = px & 31, ly = py & 31;
    a = sArea[cls == 2 ? 0 : 1 + BwRand(4)];
    x0 = max(lx + a[0], 0), x1 = min(lx + a[1], 31), y0 = max(ly + a[2], 0), y1 = min(ly + a[3], 31);
    for (y = y0; y <= y1; y++)                 // 0x021aacd4
    {
        for (x = x0; x <= x1; x++)
        {
            u8 k = BW_TILE_KIND(BwTileClassAt(bx + x - ox + MAP_OFFSET, by + y - oy + MAP_OFFSET));
            if (k != BW_TILE_NO_KIND && n < ARRAY_COUNT(cx))
            {
                cx[n] = x, cy[n] = y, ck[n] = k;
                n++;
            }
        }
    }
    if (n == 0)
        return;
    n = BwRand(n);                             // 0x021aae34
    x = bx + cx[n] - ox + MAP_OFFSET;
    y = by + cy[n] - oy + MAP_OFFSET;
    PlayerGetDestCoords(&px, &py);
    if (GetObjectEventIdByXY(x, y) != OBJECT_EVENTS_COUNT || (x == px && y == py))   // 0x021aaec0: no one there
        return;
    sBwPhen.active = TRUE;
    sBwPhen.kind = ck[n];
    sBwPhen.map = BwCurrentMap();
    sBwPhen.x = x;
    sBwPhen.y = y;
    sBwPhen.steps = 0;
    sBwPhen.spriteId = MAX_SPRITES;
    BwWild_FieldUpdate();
}

static u16 BwPhen_Item(u32 kind)       // 0x021ab018 (dust cloud), 0x021ab070 (bridge shadow): Black's item ids
{
    static const u16 sStones[10] = {80, 81, 82, 83, 84, 85, 107, 108, 109, 110};   // 0x021d8e8a
    u32 r = BwRand(1000);
    if (kind == 7)
        return r < 900 ? 565 + BwRand(600) / 100 : 571;     // the six wings, or a Pretty Wing
    if (r < 100)
        return sStones[BwRand(1000) / 100];
    if (r < 950)
        return 548 + BwRand(1700) / 100;                      // gems
    return 229;                                               // Everstone
}

static bool32 BwStartBattle(struct BwEncParam *p, const struct BwWildTable *t, bool32 water)
{
    if (!BwGenerateMons(p, t))
        return FALSE;
    if (water)
        gIsSurfingEncounter = TRUE;
    BwSteps_Restart();                 // 0x021aa088
    if (p->count == 2)
        BattleSetup_StartDoubleWildBattle();
    else
        BattleSetup_StartWildBattle();
    return TRUE;
}

static bool32 BwPhen_StepOn(const struct BwWildTable *t)    // 0x021aa944
{
    struct BwEncParam p;
    s16 x, y;
    u32 r, cls, method;

    PlayerGetDestCoords(&x, &y);
    if (!sBwPhen.active || sBwPhen.map != BwCurrentMap() || x != sBwPhen.x || y != sBwPhen.y)
        return FALSE;
    r = BwRand(1000);
    if ((sBwPhen.kind == 7 && r >= 200) || (sBwPhen.kind == 4 && r >= 400))
    {
        sBwPhen.item = BwPhen_Item(sBwPhen.kind);
        BwPhen_Clear();
        ScriptContext_SetupScript(EventScript_BwPhenomenonItem);   // global script 10133
        return TRUE;
    }
    // 0x021a9f40 mode 1 -> 0x021aa35c: on water the rippling-surf slots, else the special ones
    cls = BW_TILE_CLASS(BwTileClassAt(x, y));
    method = (cls == 3) ? BW_M_SPECIAL_SURF : BW_M_SPECIAL;
    BwPhen_Clear();
    if (t->rates[method] == 0)
        return FALSE;
    BwEncParam_Init(&p, method, 1);
    sBwPhenBattle = TRUE;
    return BwStartBattle(&p, t, cls == 3);
}

// Every step on Unova's grid (src/field_control_avatar.c CheckStandardWildEncounter; Black's
// 0x0218a9b0 then 0x0218b208): a phenomenon there, a new one, then the wild check.
bool8 BwWild_StepEncounter(void)
{
    const struct BwWildTable *t = BwWildCurrentTable();
    struct BwEncParam p;
    s16 x, y;
    u32 method, rate;
    u8 tile;

    sBwPhenBattle = FALSE;
    if (sWildEncountersDisabled == TRUE)
        return FALSE;
    if (t != NULL && !BwRail_PlayerOnRail())
    {
        if (BwPhen_StepOn(t))
            return TRUE;
        BwPhen_TrySpawn(t);
    }
    BwSteps_Update();                          // 0x021a9f68: before the table is looked at
    if (t == NULL)
        return FALSE;
    PlayerGetDestCoords(&x, &y);
    tile = BwRail_PlayerOnRail() ? 1 : BwTileClassAt(x, y);   // rails (src/bw_rail.c) ask on flag-4 tiles: grass
    switch (BW_TILE_CLASS(tile))
    {
    case 1: method = BW_M_GRASS; break;
    case 2: method = BW_M_DARK; break;
    case 3: method = BW_M_SURF; break;
    default: return FALSE;
    }
    rate = t->rates[method];                   // 0x021aa3e0
    if (rate == 0)
        return FALSE;
    rate += BW_TILE_BONUS(tile);
    BwEncParam_Init(&p, method, 0);
    if (!BwRateCheck(BwModifyRate(&p, rate)))
        return FALSE;
    return BwStartBattle(&p, t, method == BW_M_SURF);
}

// Fishing (Black's one rod, 0x021aa180): on a rippling spot in front, always, from its slots; else a
// bite if rand / 656 <= the fishing rate. The Pokémon is made now (Black's 0x021aa490); the bite's
// battle starts with BwWild_FishingEncounter.
bool8 BwWild_FishingBite(void)
{
    const struct BwWildTable *t = BwWildCurrentTable();
    struct BwEncParam p;
    s16 x, y;
    bool32 ripple;
    u32 method;

    if (t == NULL)
        return FALSE;
    GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
    ripple = sBwPhen.active && sBwPhen.map == BwCurrentMap() && x == sBwPhen.x && y == sBwPhen.y;   // 0x021aa900
    method = ripple ? BW_M_SPECIAL_FISH : BW_M_FISH;
    if (t->rates[method] == 0)
        return FALSE;
    BwEncParam_Init(&p, method, ripple ? 1 : 0);
    if (!ripple && BwRand100() > BwModifyRate(&p, t->rates[method]))
        return FALSE;
    if (!BwGenerateMons(&p, t))
        return FALSE;
    sBwPhenBattle = ripple;
    if (ripple)
        BwPhen_Clear();
    return TRUE;
}

void BwWild_FishingEncounter(void)
{
    gIsFishingEncounter = TRUE;
    IncrementGameStat(GAME_STAT_FISHING_ENCOUNTERS);
    SetPokemonAnglerSpecies(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES));
    BattleSetup_StartWildBattle();
}

#ifdef __EMSCRIPTEN__
// The test harness (["call", "Web_DebugBwWild", n]): 1 log the table, the tile and the counters;
// 2 the first badge and a phenomenon now (as a spawn would place it); 3 the step counter past 1
extern void emscripten_log(int flags, const char *format, ...);
__attribute__((used)) void Web_DebugBwWild(int what)
{
    const struct BwWildTable *t = BwWildCurrentTable();
    s16 x, y;
    u32 i;
    PlayerGetDestCoords(&x, &y);
    if (what == 2 && t != NULL)
    {
        FlagSet(FLAG_UNOVA_BADGE01_GET);
        for (i = 0; i < 2000 && !sBwPhen.active; i++)
        {
            sBwPhen.steps = 100;
            BwPhen_TrySpawn(t);
        }
    }
    if (what == 3)
        sBwSteps.moved = TRUE, sBwSteps.count = 5;
    if (what == 4 && BW_TILE_KIND(BwTileClassAt(x, y - 1)) != BW_TILE_NO_KIND)   // one on the tile north
    {
        FlagSet(FLAG_UNOVA_BADGE01_GET);
        sBwPhen.active = TRUE, sBwPhen.kind = BW_TILE_KIND(BwTileClassAt(x, y - 1));
        sBwPhen.map = BwCurrentMap(), sBwPhen.x = x, sBwPhen.y = y - 1, sBwPhen.spriteId = MAX_SPRITES;
    }
    emscripten_log(1, "[bwwild] map %04X table %d class %d rates %d %d %d %d %d %d %d | at %d,%d tile %02X | steps %d moved %d | phen %d kind %d at %d,%d item %d",
                   BwCurrentMap(), t ? (int)(t - sBwWildTables) : -1, t ? t->phenomenonClass : -1,
                   t ? t->rates[0] : 0, t ? t->rates[1] : 0, t ? t->rates[2] : 0, t ? t->rates[3] : 0,
                   t ? t->rates[4] : 0, t ? t->rates[5] : 0, t ? t->rates[6] : 0,
                   x, y, BwTileClassAt(x, y), sBwSteps.count, sBwSteps.moved,
                   sBwPhen.active, sBwPhen.kind, sBwPhen.x, sBwPhen.y, sBwPhen.item);
}
#endif
