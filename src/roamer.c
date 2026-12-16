#include "global.h"
#include "constants/pw_story.h"
#include "pokedex.h"
#include "event_data.h"
#include "ow_abilities.h"
#include "pokemon.h"
#include "random.h"
#include "roamer.h"
#include "bw_script.h"

// Despite having a variable to track it, the roamer is
// hard-coded to only ever be in map group 0
#define ROAMER_MAP_GROUP 0

enum
{
    MAP_GRP, // map group
    MAP_NUM, // map number
};

#define ROAMER(index) (&gSaveBlock1Ptr->roamer[index])
EWRAM_DATA static u8 sLocationHistory[ROAMER_COUNT][3][2] = {0};
EWRAM_DATA static u8 sRoamerLocation[ROAMER_COUNT][2] = {0};
EWRAM_DATA u8 gEncounteredRoamerIndex = 0;

#define ___ MAP_NUM(MAP_UNDEFINED) // For empty spots in the location table

// Note: There are two potential softlocks that can occur with this table if its maps are
//       changed in particular ways. They can be avoided by ensuring the following:
//       - There must be at least 2 location sets that start with a different map,
//         i.e. every location set cannot start with the same map. This is because of
//         the while loop in RoamerMoveToOtherLocationSet.
//       - Each location set must have at least 3 unique maps. This is because of
//         the while loop in RoamerMove. In this loop the first map in the set is
//         ignored, and an additional map is ignored if the roamer was there recently.
//       - Additionally, while not a softlock, it's worth noting that if for any
//         map in the location table there is not a location set that starts with
//         that map then the roamer will be significantly less likely to move away
//         from that map when it lands there.
static const u8 sRoamerLocations[][6] =
{
    // Proyecto Sinnoh: rutas de Sinnoh (grupo 0)
    { MAP_NUM(MAP_ROUTE201), MAP_NUM(MAP_ROUTE202), MAP_NUM(MAP_ROUTE203), MAP_NUM(MAP_ROUTE204), ___, ___ },
    { MAP_NUM(MAP_ROUTE202), MAP_NUM(MAP_ROUTE201), MAP_NUM(MAP_ROUTE203), MAP_NUM(MAP_ROUTE204), ___, ___ },
    { MAP_NUM(MAP_ROUTE203), MAP_NUM(MAP_ROUTE202), MAP_NUM(MAP_ROUTE204), MAP_NUM(MAP_ROUTE207), ___, ___ },
    { MAP_NUM(MAP_ROUTE204), MAP_NUM(MAP_ROUTE203), MAP_NUM(MAP_ROUTE205_SOUTH), MAP_NUM(MAP_ROUTE207), ___, ___ },
    { MAP_NUM(MAP_ROUTE205_SOUTH), MAP_NUM(MAP_ROUTE204), MAP_NUM(MAP_ROUTE206), MAP_NUM(MAP_ROUTE211_EAST), ___, ___ },
    { MAP_NUM(MAP_ROUTE206), MAP_NUM(MAP_ROUTE205_SOUTH), MAP_NUM(MAP_ROUTE207), MAP_NUM(MAP_ROUTE208), ___, ___ },
    { MAP_NUM(MAP_ROUTE207), MAP_NUM(MAP_ROUTE206), MAP_NUM(MAP_ROUTE208), MAP_NUM(MAP_ROUTE211_EAST), ___, ___ },
    { MAP_NUM(MAP_ROUTE208), MAP_NUM(MAP_ROUTE207), MAP_NUM(MAP_ROUTE209), MAP_NUM(MAP_ROUTE210_SOUTH), ___, ___ },
    { MAP_NUM(MAP_ROUTE209), MAP_NUM(MAP_ROUTE208), MAP_NUM(MAP_ROUTE210_SOUTH), MAP_NUM(MAP_ROUTE215), ___, ___ },
    { MAP_NUM(MAP_ROUTE210_SOUTH), MAP_NUM(MAP_ROUTE209), MAP_NUM(MAP_ROUTE213), MAP_NUM(MAP_ROUTE214), MAP_NUM(MAP_ROUTE215), ___ },
    { MAP_NUM(MAP_ROUTE211_EAST), MAP_NUM(MAP_ROUTE205_SOUTH), MAP_NUM(MAP_ROUTE207), MAP_NUM(MAP_ROUTE216), ___, ___ },
    { MAP_NUM(MAP_ROUTE212_NORTH), MAP_NUM(MAP_ROUTE213), MAP_NUM(MAP_ROUTE214), MAP_NUM(MAP_ROUTE221), ___, ___ },
    { MAP_NUM(MAP_ROUTE213), MAP_NUM(MAP_ROUTE210_SOUTH), MAP_NUM(MAP_ROUTE212_NORTH), MAP_NUM(MAP_ROUTE214), MAP_NUM(MAP_ROUTE222), ___ },
    { MAP_NUM(MAP_ROUTE214), MAP_NUM(MAP_ROUTE210_SOUTH), MAP_NUM(MAP_ROUTE213), MAP_NUM(MAP_ROUTE215), ___, ___ },
    { MAP_NUM(MAP_ROUTE215), MAP_NUM(MAP_ROUTE209), MAP_NUM(MAP_ROUTE210_SOUTH), MAP_NUM(MAP_ROUTE214), ___, ___ },
    { MAP_NUM(MAP_ROUTE216), MAP_NUM(MAP_ROUTE211_EAST), MAP_NUM(MAP_ROUTE217), MAP_NUM(MAP_ROUTE218), ___, ___ },
    { MAP_NUM(MAP_ROUTE217), MAP_NUM(MAP_ROUTE216), MAP_NUM(MAP_ROUTE218), MAP_NUM(MAP_ROUTE211_EAST), ___, ___ },
    { MAP_NUM(MAP_ROUTE218), MAP_NUM(MAP_ROUTE221), MAP_NUM(MAP_ROUTE212_NORTH), MAP_NUM(MAP_ROUTE219), ___, ___ },
    { MAP_NUM(MAP_ROUTE219), MAP_NUM(MAP_ROUTE218), MAP_NUM(MAP_ROUTE220), MAP_NUM(MAP_ROUTE221), ___, ___ },
    { MAP_NUM(MAP_ROUTE220), MAP_NUM(MAP_ROUTE219), MAP_NUM(MAP_ROUTE221), MAP_NUM(MAP_ROUTE222), ___, ___ },
    { MAP_NUM(MAP_ROUTE221), MAP_NUM(MAP_ROUTE218), MAP_NUM(MAP_ROUTE220), MAP_NUM(MAP_ROUTE212_NORTH), ___, ___ },
    { MAP_NUM(MAP_ROUTE222), MAP_NUM(MAP_ROUTE213), MAP_NUM(MAP_ROUTE221), MAP_NUM(MAP_ROUTE212_NORTH), ___, ___ },
    { ___, ___, ___, ___, ___, ___ },
};

#undef ___
#define NUM_LOCATION_SETS (ARRAY_COUNT(sRoamerLocations) - 1)
#define NUM_LOCATIONS_PER_SET (ARRAY_COUNT(sRoamerLocations[0]))

void DeactivateAllRoamers(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
        SetRoamerInactive(i);
}

static void ClearRoamerLocationHistory(u32 roamerIndex)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sLocationHistory[roamerIndex]); i++)
    {
        sLocationHistory[roamerIndex][i][MAP_GRP] = 0;
        sLocationHistory[roamerIndex][i][MAP_NUM] = 0;
    }
}

void MoveAllRoamersToOtherLocationSets(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
        RoamerMoveToOtherLocationSet(i);
}

void MoveAllRoamers(void)
{
    PW_EnamorusKeepRoaming();   // Pokémon World
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
        RoamerMove(i);
}

static void CreateInitialRoamerMon(u8 index, enum Species species, u8 level)
{
    ClearRoamerLocationHistory(index);
    u32 personality = GetMonPersonality(species,
        GetSynchronizedGender(ROAMER_ORIGIN, species),
        GetSynchronizedNature(ROAMER_ORIGIN, species),
        RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gParties[B_TRAINER_OPPONENT_A][0], species, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gParties[B_TRAINER_OPPONENT_A][0]);
    ROAMER(index)->ivs = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_IVS);
    ROAMER(index)->personality = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_PERSONALITY);
    ROAMER(index)->species = species;
    ROAMER(index)->level = level;
    ROAMER(index)->statusA = 0;
    ROAMER(index)->statusB = 0;
    ROAMER(index)->hp = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP);
    ROAMER(index)->cool = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_COOL);
    ROAMER(index)->beauty = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_BEAUTY);
    ROAMER(index)->cute = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_CUTE);
    ROAMER(index)->smart = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SMART);
    ROAMER(index)->tough = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_TOUGH);
    ROAMER(index)->shiny = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_IS_SHINY);
    ROAMER(index)->active = TRUE;
    memset(ROAMER(index)->filler, 0, sizeof(ROAMER(index)->filler));   // Pokémon World: not Unova's (UNOVA_ROAMER)
    sRoamerLocation[index][MAP_GRP] = ROAMER_MAP_GROUP;
    sRoamerLocation[index][MAP_NUM] = sRoamerLocations[Random() % NUM_LOCATION_SETS][0];
}

// --- Pokémon World: Pokémon Black's roamers (Thundurus, roamer 0; Tornadus, roamer 1), on this
// module's records, battles and encounters (TryStartRoamerEncounter). Black decides where they are
// (overlay 10, 0x0215e2a0..0x0215e804): the record's spare bytes keep Black's roamer index + 1 and its
// location (0-15 a route of sUnovaRoamZones, 16 nowhere), saved with it.
#define UNOVA_ROAMER(i)     (ROAMER(i)->filler[0])   // 1 + Black's roamer index; 0: not one of Black's
#define UNOVA_ROAMER_LOC(i) (ROAMER(i)->filler[1])
#define UNOVA_LOC_NONE      16

// 0x021711c6: location -> zone (Routes 1-18's zones)
static const u16 sUnovaRoamZones[] = {319, 321, 326, 329, 331, 337, 345, 348, 355, 365, 368, 370, 374, 378, 383, 387};
// 0x021711a8: per day part (Black's 0 morning .. 4 late night) the locations it can go to
static const u8 sUnovaRoamSets[5][4] = {{0, 1, 15, 0xFF}, {2, 3, 14, 0xFF}, {4, 5, 6, 0xFF}, {7, 8, 9, 0xFF},
                                        {10, 11, 12, 13}};

// 0x0215e740: 20% of the time a roamer that is somewhere goes nowhere; else it goes to one of the
// day part's locations that isn't where it is nor `avoid` (Black's start: 5, Route 7)
static void UnovaRoamerMove(u32 i, u8 avoid)
{
    u8 cur = UNOVA_ROAMER_LOC(i), pick[4], n = 0;
    const u8 *set = sUnovaRoamSets[min(BwScript_DayPart(), 4)];
    u32 k;
    if (cur != UNOVA_LOC_NONE && Random() % 100 < 20)
    {
        UNOVA_ROAMER_LOC(i) = UNOVA_LOC_NONE;
        return;
    }
    for (k = 0; k < 4 && set[k] != 0xFF; k++)
    {
        if (set[k] != cur && set[k] != avoid)
            pick[n++] = set[k];
    }
    if (n)
        UNOVA_ROAMER_LOC(i) = pick[Random() % n];
}

// 0x0215e364: every active roamer of Black's moves (on entering another zone, 0x021643e8; after a
// battle with one that ends with it still free, and 30% of the time after another wild battle)
static void UnovaRoamersMoveAll(void)
{
    u32 i;
    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (ROAMER(i)->active && UNOVA_ROAMER(i))
            UnovaRoamerMove(i, 0xFF);
    }
}

// script command 0x1BC (0x0215e440): roamer bwIndex starts, Lv. 40, and moves away from Route 7
void UnovaRoamerStart(u8 bwIndex)
{
    u32 i;
    u16 species = bwIndex == 0 ? SPECIES_THUNDURUS : SPECIES_TORNADUS;   // 0x282 / 0x281
    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (ROAMER(i)->active && UNOVA_ROAMER(i) == bwIndex + 1)
            return;
    }
    if (!TryAddRoamer(species, 40))
        return;
    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (ROAMER(i)->active && ROAMER(i)->species == species && !UNOVA_ROAMER(i))
        {
            UNOVA_ROAMER(i) = bwIndex + 1;
            UNOVA_ROAMER_LOC(i) = UNOVA_LOC_NONE;
            UnovaRoamerMove(i, 5);
            return;
        }
    }
}

// 0x0215e6a8: the zone of roamer 0 has Black's weather 6, of roamer 1 weather 7; -1 none here
s32 UnovaRoamerWeather(u16 zone)
{
    u32 b, i;
    for (b = 0; b < 2; b++)
    {
        for (i = 0; i < ROAMER_COUNT; i++)
        {
            if (ROAMER(i)->active && UNOVA_ROAMER(i) == b + 1 && UNOVA_ROAMER_LOC(i) < UNOVA_LOC_NONE
             && sUnovaRoamZones[UNOVA_ROAMER_LOC(i)] == zone)
                return 6 + b;
        }
    }
    return -1;
}

// battle_main.c, as Black's 0x0215e5b0 after a wild battle: a roamer of Black's caught ends with status 3,
// one whose HP reached 0 with status 2 (it goes nowhere, 0x0200d470); other wild battles move them 30%
// of the time
void UnovaRoamerBattleEnded(bool32 roamerBattle, u32 outcome)
{
    u32 i = gEncounteredRoamerIndex;
    if (roamerBattle && i < ROAMER_COUNT && UNOVA_ROAMER(i))
    {
        if (outcome == B_OUTCOME_CAUGHT || ROAMER(i)->hp == 0)
        {
            BwScript_SetRoamerStatus(UNOVA_ROAMER(i) - 1, outcome == B_OUTCOME_CAUGHT ? 3 : 2);
            UNOVA_ROAMER_LOC(i) = UNOVA_LOC_NONE;
        }
        return;
    }
    if (!roamerBattle && BwScript_CurrentZone() != 0xFFFF && Random() % 100 < 30)
        UnovaRoamersMoveAll();
}

// --- Pokémon World: the Alola story's Necrozma roams the Sevii Islands (filler[2] = ALOLA_ROAMER_MARK, filler[3]
// = which of sAlolaRoamMaps it is on). It moves to another of them each time the player changes map.
#define ALOLA_ROAMER_MARK   0xA1
#define ALOLA_ROAMER(i)     (ROAMER(i)->filler[2] == ALOLA_ROAMER_MARK)
#define ALOLA_ROAMER_LOC(i) (ROAMER(i)->filler[3])

static const u16 sAlolaRoamMaps[] =
{
    MAP_ONE_ISLAND_KINDLE_ROAD, MAP_ONE_ISLAND_TREASURE_BEACH, MAP_TWO_ISLAND_CAPE_BRINK, MAP_THREE_ISLAND_BOND_BRIDGE,
    MAP_THREE_ISLAND_BERRY_FOREST, MAP_FIVE_ISLAND_MEADOW, MAP_FIVE_ISLAND_WATER_LABYRINTH, MAP_FIVE_ISLAND_RESORT_GORGEOUS,
    MAP_SIX_ISLAND_WATER_PATH, MAP_SIX_ISLAND_RUIN_VALLEY, MAP_SIX_ISLAND_GREEN_PATH, MAP_SIX_ISLAND_OUTCAST_ISLAND,
    MAP_SEVEN_ISLAND_SEVAULT_CANYON_ENTRANCE, MAP_SEVEN_ISLAND_SEVAULT_CANYON, MAP_SEVEN_ISLAND_TANOBY_RUINS,
};

static void AlolaRoamerMove(u32 i)
{
    u8 loc;

    do
        loc = Random() % ARRAY_COUNT(sAlolaRoamMaps);
    while (loc == ALOLA_ROAMER_LOC(i));
    ALOLA_ROAMER_LOC(i) = loc;
}

static u8 GetFirstInactiveRoamerIndex(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (!ROAMER(i)->active)
            return i;
    }
    return ROAMER_COUNT;
}

bool8 TryAddRoamer(enum Species species, u8 level)
{
    u8 index = GetFirstInactiveRoamerIndex();

    if (index < ROAMER_COUNT)
    {
        // Create the roamer and stop searching
        CreateInitialRoamerMon(index, species, level);
        return TRUE;
    }

    // Maximum active roamers found: do nothing and let the calling function know
    return FALSE;
}

// gSpecialVar_0x8004 here corresponds to the options in the multichoice MULTI_TV_LATI (0 for 'Red', 1 for 'Blue')
// Proyecto Sinnoh: VAR_0x8004 = especie, VAR_0x8005 = nivel
void SinnohAddRoamer(void)
{
    TryAddRoamer(gSpecialVar_0x8004, gSpecialVar_0x8005);
}

// special: Enamorus flew out of the Hisui portal (src/pw_story.c's scene): she roams Sinnoh's routes from now on
void PW_HisuiReleaseEnamorus(void)
{
    FlagSet(FLAG_PW_ENAMORUS_OUT);
    PW_EnamorusKeepRoaming();
}

// Every map change: Enamorus is out and not caught, but not roaming (no free roamer slot when she flew out, or
// knocked out): she's back on Sinnoh's routes once a slot's free
void PW_EnamorusKeepRoaming(void)
{
    u32 i;

    if (!FlagGet(FLAG_PW_ENAMORUS_OUT) || GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_ENAMORUS), FLAG_GET_CAUGHT))
        return;
    for (i = 0; i < ROAMER_COUNT; i++)
        if (ROAMER(i)->active && ROAMER(i)->species == SPECIES_ENAMORUS)
            return;
    TryAddRoamer(SPECIES_ENAMORUS, 70);
}

// special: Necrozma starts roaming the Sevii Islands (the Alola story, after the darkness lifts)
void PW_AlolaAddNecrozmaRoamer(void)
{
    u8 index = GetFirstInactiveRoamerIndex();

    if (index >= ROAMER_COUNT)
        return;
    CreateInitialRoamerMon(index, SPECIES_NECROZMA, 70);
    ROAMER(index)->filler[2] = ALOLA_ROAMER_MARK;
    ALOLA_ROAMER_LOC(index) = Random() % ARRAY_COUNT(sAlolaRoamMaps);
}

void InitRoamer(void)
{
    if (gSpecialVar_0x8004 == 0) // Red
        TryAddRoamer(SPECIES_LATIAS, 40);
    else
        TryAddRoamer(SPECIES_LATIOS, 40);
}

void UpdateLocationHistoryForRoamer(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
    {
        sLocationHistory[i][2][MAP_GRP] = sLocationHistory[i][1][MAP_GRP];
        sLocationHistory[i][2][MAP_NUM] = sLocationHistory[i][1][MAP_NUM];

        sLocationHistory[i][1][MAP_GRP] = sLocationHistory[i][0][MAP_GRP];
        sLocationHistory[i][1][MAP_NUM] = sLocationHistory[i][0][MAP_NUM];

        sLocationHistory[i][0][MAP_GRP] = gSaveBlock1Ptr->location.mapGroup;
        sLocationHistory[i][0][MAP_NUM] = gSaveBlock1Ptr->location.mapNum;
    }
}

void RoamerMoveToOtherLocationSet(u32 roamerIndex)
{
    if (ALOLA_ROAMER(roamerIndex))
    {
        if (ROAMER(roamerIndex)->active)
            AlolaRoamerMove(roamerIndex);
        return;
    }

    u8 mapNum = 0;

    if (!ROAMER(roamerIndex)->active)
        return;
    if (UNOVA_ROAMER(roamerIndex))
    {
        // Pokémon World: after a battle it got away from, Black moves all its roamers (0x0215e6a0)
        UnovaRoamersMoveAll();
        return;
    }

    sRoamerLocation[roamerIndex][MAP_GRP] = ROAMER_MAP_GROUP;

    // Choose a location set that starts with a map
    // different from the roamer's current map
    do
    {
        mapNum = sRoamerLocations[Random() % NUM_LOCATION_SETS][0];
        if (sRoamerLocation[roamerIndex][MAP_NUM] != mapNum)
        {
            sRoamerLocation[roamerIndex][MAP_NUM] = mapNum;
            return;
        }
    } while (sRoamerLocation[roamerIndex][MAP_NUM] == mapNum);
    sRoamerLocation[roamerIndex][MAP_NUM] = mapNum;
}

void RoamerMove(u32 roamerIndex)
{
    u8 locSet = 0;

    if (ALOLA_ROAMER(roamerIndex))
    {
        if (ROAMER(roamerIndex)->active)
            AlolaRoamerMove(roamerIndex);
        return;
    }

    if (UNOVA_ROAMER(roamerIndex))
    {
        // Pokémon World: Black's move on entering another map (its zone change, 0x021643e8)
        if (ROAMER(roamerIndex)->active)
            UnovaRoamerMove(roamerIndex, 0xFF);
        return;
    }

    if ((Random() % 16) == 0)
    {
        RoamerMoveToOtherLocationSet(roamerIndex);
    }
    else
    {
        if (!ROAMER(roamerIndex)->active)
            return;

        while (locSet < NUM_LOCATION_SETS)
        {
            // Find the location set that starts with the roamer's current map
            if (sRoamerLocation[roamerIndex][MAP_NUM] == sRoamerLocations[locSet][0])
            {
                u8 mapNum;
                // Choose a new map (excluding the first) within this set
                // Also exclude a map if the roamer was there 2 moves ago
                do
                {
                    mapNum = sRoamerLocations[locSet][(Random() % (NUM_LOCATIONS_PER_SET - 1)) + 1];
                } while ((sLocationHistory[roamerIndex][2][MAP_GRP] == ROAMER_MAP_GROUP
                        && sLocationHistory[roamerIndex][2][MAP_NUM] == mapNum)
                        || mapNum == MAP_NUM(MAP_UNDEFINED));
                sRoamerLocation[roamerIndex][MAP_NUM] = mapNum;
                return;
            }
            locSet++;
        }
    }
}

bool8 IsRoamerAt(u32 roamerIndex, u8 mapGroup, u8 mapNum)
{
    if (ALOLA_ROAMER(roamerIndex))
        return ROAMER(roamerIndex)->active
            && sAlolaRoamMaps[ALOLA_ROAMER_LOC(roamerIndex) % ARRAY_COUNT(sAlolaRoamMaps)] == ((mapGroup << 8) | mapNum);
    if (UNOVA_ROAMER(roamerIndex))   // Pokémon World: Black's roamers are in a zone of Unova
        return ROAMER(roamerIndex)->active && UNOVA_ROAMER_LOC(roamerIndex) < UNOVA_LOC_NONE
            && sUnovaRoamZones[UNOVA_ROAMER_LOC(roamerIndex)] == BwScript_CurrentZone();
    if (ROAMER(roamerIndex)->active && mapGroup == sRoamerLocation[roamerIndex][MAP_GRP] && mapNum == sRoamerLocation[roamerIndex][MAP_NUM])
        return TRUE;
    else
        return FALSE;
}

void CreateRoamerMonInstance(u32 roamerIndex)
{
    u32 status = ROAMER(roamerIndex)->statusA + (ROAMER(roamerIndex)->statusB << 8);
    struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][0];
    ZeroEnemyPartyMons();
    CreateMonWithIVsPersonality(mon, ROAMER(roamerIndex)->species, ROAMER(roamerIndex)->level, ROAMER(roamerIndex)->ivs, ROAMER(roamerIndex)->personality);
    SetMonData(mon, MON_DATA_STATUS, &status);
    SetMonData(mon, MON_DATA_HP, &ROAMER(roamerIndex)->hp);
    SetMonData(mon, MON_DATA_COOL, &ROAMER(roamerIndex)->cool);
    SetMonData(mon, MON_DATA_BEAUTY, &ROAMER(roamerIndex)->beauty);
    SetMonData(mon, MON_DATA_CUTE, &ROAMER(roamerIndex)->cute);
    SetMonData(mon, MON_DATA_SMART, &ROAMER(roamerIndex)->smart);
    SetMonData(mon, MON_DATA_TOUGH, &ROAMER(roamerIndex)->tough);
    SetMonData(mon, MON_DATA_IS_SHINY, &ROAMER(roamerIndex)->shiny);
}

bool8 TryStartRoamerEncounter(void)
{
    u32 i;

    for (i = 0; i < ROAMER_COUNT; i++)
    {
        if (IsRoamerAt(i, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum) == TRUE && (Random() % 4) == 0)
        {
            CreateRoamerMonInstance(i);
            gEncounteredRoamerIndex = i;
            return TRUE;
        }
    }
    return FALSE;
}

void UpdateRoamerHPStatus(struct Pokemon *mon)
{
    u32 status = GetMonData(mon, MON_DATA_STATUS);

    ROAMER(gEncounteredRoamerIndex)->hp = GetMonData(mon, MON_DATA_HP);
    ROAMER(gEncounteredRoamerIndex)->statusA = status;
    ROAMER(gEncounteredRoamerIndex)->statusB = status >> 8;

    RoamerMoveToOtherLocationSet(gEncounteredRoamerIndex);
}

void SetRoamerInactive(u32 roamerIndex)
{
    ROAMER(roamerIndex)->active = FALSE;
}

void GetRoamerLocation(u32 roamerIndex, u8 *mapGroup, u8 *mapNum)
{
    if (ALOLA_ROAMER(roamerIndex))
    {
        u16 map = sAlolaRoamMaps[ALOLA_ROAMER_LOC(roamerIndex) % ARRAY_COUNT(sAlolaRoamMaps)];
        *mapGroup = map >> 8;
        *mapNum = map & 0xFF;
        return;
    }
    *mapGroup = sRoamerLocation[roamerIndex][MAP_GRP];
    *mapNum = sRoamerLocation[roamerIndex][MAP_NUM];
}
