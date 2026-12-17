// Pokémon World: the Pikachu Glamor Case, a key item for dressing a Pikachu up.
//
// Pikachu wears a costume (Cosplay Pikachu's five, and the plain Cosplay one) or a cap (the eight Pikachu
// in a cap) and takes it off again; a white Pikachu wears the white forms. VAR_PW_GLAMOR holds one bit per
// outfit the player owns (GLAMOR_*, include/pw_glamor.h):
// - costumes are won at the Contest Halls (Lilycove's and Hearthome's): win a contest of a category and the
//   hall gives its costume (Cool: Rock Star, Beauty: Belle, Cute: Pop Star, Smart: Ph. D., Tough: Libre);
//   the first win gives the plain Cosplay outfit too (data/scripts/contest_hall.inc calls
//   PW_Glamor_EventScript_ContestPrize).
// - caps come from a cap collector at each League's lobby (placed by tools/pokemon_world/story_world.py):
//   the Indigo Plateau's (Kanto's and Johto's, shared) has the Original Cap, or the Kalos Cap while the
//   Kalos League is there (Hyperspace); Ever Grande's the Hoenn Cap, Sinnoh's the Sinnoh Cap, Unova's the
//   Unova Cap, Wyndon's the World Cap, and Trainer Tower's (Alola's League, the festival) the Alola Cap,
//   and the Partner Cap once Kukui's beaten.
// The first outfit comes with the case itself. The party menu side (choosing a Pikachu, the lists, the
// costume's move) is in src/party_menu.c (ItemUseCB_GlamorCase).
#include "global.h"
#include "contest.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_glamor.h"
#include "string_util.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/moves.h"
#include "constants/species.h"

static const u16 sGlamorSpecies[GLAMOR_COUNT][2] = {
    [GLAMOR_COSPLAY]   = {SPECIES_PIKACHU_COSPLAY,   SPECIES_PIKACHU_COSPLAY_WHITE},
    [GLAMOR_ROCK_STAR] = {SPECIES_PIKACHU_ROCK_STAR, SPECIES_PIKACHU_ROCK_STAR_WHITE},
    [GLAMOR_BELLE]     = {SPECIES_PIKACHU_BELLE,     SPECIES_PIKACHU_BELLE_WHITE},
    [GLAMOR_POP_STAR]  = {SPECIES_PIKACHU_POP_STAR,  SPECIES_PIKACHU_POP_STAR_WHITE},
    [GLAMOR_PH_D]      = {SPECIES_PIKACHU_PHD,       SPECIES_PIKACHU_PHD_WHITE},
    [GLAMOR_LIBRE]     = {SPECIES_PIKACHU_LIBRE,     SPECIES_PIKACHU_LIBRE_WHITE},
    [GLAMOR_ORIGINAL]  = {SPECIES_PIKACHU_ORIGINAL,  SPECIES_PIKACHU_ORIGINAL_WHITE},
    [GLAMOR_HOENN]     = {SPECIES_PIKACHU_HOENN,     SPECIES_PIKACHU_HOENN_WHITE},
    [GLAMOR_SINNOH]    = {SPECIES_PIKACHU_SINNOH,    SPECIES_PIKACHU_SINNOH_WHITE},
    [GLAMOR_UNOVA]     = {SPECIES_PIKACHU_UNOVA,     SPECIES_PIKACHU_UNOVA_WHITE},
    [GLAMOR_KALOS]     = {SPECIES_PIKACHU_KALOS,     SPECIES_PIKACHU_KALOS_WHITE},
    [GLAMOR_ALOLA]     = {SPECIES_PIKACHU_ALOLA,     SPECIES_PIKACHU_ALOLA_WHITE},
    [GLAMOR_PARTNER]   = {SPECIES_PIKACHU_PARTNER,   SPECIES_PIKACHU_PARTNER_WHITE},
    [GLAMOR_WORLD]     = {SPECIES_PIKACHU_WORLD,     SPECIES_PIKACHU_WORLD_WHITE},
};

static const u8 *const sGlamorNames[GLAMOR_COUNT] = {
    [GLAMOR_COSPLAY]   = COMPOUND_STRING("Cosplay"),
    [GLAMOR_ROCK_STAR] = COMPOUND_STRING("Rock Star"),
    [GLAMOR_BELLE]     = COMPOUND_STRING("Belle"),
    [GLAMOR_POP_STAR]  = COMPOUND_STRING("Pop Star"),
    [GLAMOR_PH_D]      = COMPOUND_STRING("Ph. D."),
    [GLAMOR_LIBRE]     = COMPOUND_STRING("Libre"),
    [GLAMOR_ORIGINAL]  = COMPOUND_STRING("Original Cap"),
    [GLAMOR_HOENN]     = COMPOUND_STRING("Hoenn Cap"),
    [GLAMOR_SINNOH]    = COMPOUND_STRING("Sinnoh Cap"),
    [GLAMOR_UNOVA]     = COMPOUND_STRING("Unova Cap"),
    [GLAMOR_KALOS]     = COMPOUND_STRING("Kalos Cap"),
    [GLAMOR_ALOLA]     = COMPOUND_STRING("Alola Cap"),
    [GLAMOR_PARTNER]   = COMPOUND_STRING("Partner Cap"),
    [GLAMOR_WORLD]     = COMPOUND_STRING("World Cap"),
};

// Cosplay Pikachu's moves (ORAS): a costume's move replaces the last one's
static const u16 sGlamorMoves[GLAMOR_COUNT] = {
    [GLAMOR_ROCK_STAR] = MOVE_METEOR_MASH,
    [GLAMOR_BELLE]     = MOVE_ICICLE_CRASH,
    [GLAMOR_POP_STAR]  = MOVE_DRAINING_KISS,
    [GLAMOR_PH_D]      = MOVE_ELECTRIC_TERRAIN,
    [GLAMOR_LIBRE]     = MOVE_FLYING_PRESS,
};

bool32 PW_GlamorOwned(u32 outfit)
{
    return (VarGet(VAR_PW_GLAMOR) >> outfit) & 1;
}

static void GlamorGive(u32 outfit)
{
    VarSet(VAR_PW_GLAMOR, VarGet(VAR_PW_GLAMOR) | (1 << outfit));
}

const u8 *PW_GlamorName(u32 outfit)
{
    return sGlamorNames[outfit];
}

u16 PW_GlamorMove(u32 outfit)
{
    return outfit < GLAMOR_COUNT ? sGlamorMoves[outfit] : MOVE_NONE;
}

// The undressed Pikachu a species is (SPECIES_PIKACHU or its white form), or SPECIES_NONE if it isn't a
// Pikachu the case can dress (the partner Pikachu, Gigantamax and the like)
u16 PW_GlamorBaseSpecies(u16 species)
{
    u32 i;
    if (species == SPECIES_PIKACHU || species == SPECIES_PIKACHU_WHITE)
        return species;
    for (i = 0; i < GLAMOR_COUNT; i++)
    {
        if (sGlamorSpecies[i][0] == species)
            return SPECIES_PIKACHU;
        if (sGlamorSpecies[i][1] == species)
            return SPECIES_PIKACHU_WHITE;
    }
    return SPECIES_NONE;
}

// The outfit a species wears (GLAMOR_*), or GLAMOR_NONE
u32 PW_GlamorWorn(u16 species)
{
    u32 i;
    for (i = 0; i < GLAMOR_COUNT; i++)
    {
        if (sGlamorSpecies[i][0] == species || sGlamorSpecies[i][1] == species)
            return i;
    }
    return GLAMOR_NONE;
}

u16 PW_GlamorSpecies(u16 baseSpecies, u32 outfit)
{
    if (outfit >= GLAMOR_COUNT)
        return baseSpecies;
    return sGlamorSpecies[outfit][baseSpecies == SPECIES_PIKACHU_WHITE];
}

// The outfit's prize lines: STR_VAR_1 its name, VAR_0x8004 TRUE if the case comes with it
static u32 GlamorPrize(u32 outfit)
{
    gSpecialVar_0x8004 = !CheckBagHasItem(ITEM_PIKACHU_GLAMOR_CASE, 1);
    StringCopy(gStringVar1, sGlamorNames[outfit]);
    if (outfit < GLAMOR_COSTUMES_END)
        StringAppend(gStringVar1, COMPOUND_STRING(" costume"));
    return outfit;
}

// data/scripts/pw_glamor.inc, after a Contest Hall's prize: VAR_RESULT the costume the player's win gives
// (GLAMOR_NONE if none: a link contest, another contestant won, or the player has it). The first costume
// comes with the plain Cosplay outfit (VAR_0x8005 TRUE).
void PW_GlamorContestPrize(struct ScriptContext *ctx)
{
    static const u8 sCategoryCostume[CONTEST_CATEGORIES_COUNT] = {
        [CONTEST_CATEGORY_COOL]   = GLAMOR_ROCK_STAR,
        [CONTEST_CATEGORY_BEAUTY] = GLAMOR_BELLE,
        [CONTEST_CATEGORY_CUTE]   = GLAMOR_POP_STAR,
        [CONTEST_CATEGORY_SMART]  = GLAMOR_PH_D,
        [CONTEST_CATEGORY_TOUGH]  = GLAMOR_LIBRE,
    };
    u32 outfit;

    gSpecialVar_Result = GLAMOR_NONE;
    gSpecialVar_0x8005 = FALSE;
    if (gContestFinalStandings[gContestPlayerMonIndex] != 0 || gSpecialVar_ContestCategory >= CONTEST_CATEGORIES_COUNT)
        return;
    outfit = sCategoryCostume[gSpecialVar_ContestCategory];
    if (PW_GlamorOwned(outfit))
        return;
    gSpecialVar_Result = GlamorPrize(outfit);
    if (!PW_GlamorOwned(GLAMOR_COSPLAY))
    {
        gSpecialVar_0x8005 = TRUE;
        GlamorGive(GLAMOR_COSPLAY);
    }
    GlamorGive(outfit);
}

// The League a lobby belongs to, for its cap collector
static u32 LobbyCap(void)
{
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;

    switch (map)
    {
    case MAP_INDIGO_PLATEAU_POKEMON_CENTER_1F:
        return GLAMOR_ORIGINAL;
    case MAP_INDIGO_PLATEAU_POKEMON_CENTER_HNS:
        return PW_KalosHyperActive() ? GLAMOR_KALOS : GLAMOR_ORIGINAL;
    case MAP_EVER_GRANDE_CITY_POKEMON_LEAGUE_1F:
        return GLAMOR_HOENN;
    case MAP_POKEMON_LEAGUE_NORTH_POKEMON_CENTER_1F:
        return GLAMOR_SINNOH;
    case MAP_UNOVA_POKEMON_LEAGUE_Z146:
    case MAP_UNOVA2_POKEMON_LEAGUE_Z146:
        return GLAMOR_UNOVA;
    case MAP_POKEMON_LEAGUE_1_SWSH:
        return GLAMOR_WORLD;
    case MAP_TRAINER_TOWER_LOBBY:
        return GLAMOR_ALOLA;
    }
    return GLAMOR_NONE;
}

// data/scripts/pw_glamor.inc, the cap collector: VAR_RESULT the cap to give (GLAMOR_*), or
// GLAMOR_NONE (nothing left here: STR_VAR_1 this League's cap), GLAMOR_NOT_YET (Trainer Tower before the
// Alola festival's League), GLAMOR_CHAMPION_FIRST (the Partner Cap waits for Kukui to be beaten)
void PW_GlamorLeagueCap(struct ScriptContext *ctx)
{
    u32 cap = LobbyCap();

    gSpecialVar_Result = GLAMOR_NONE;
    if (cap == GLAMOR_NONE)
        return;
    StringCopy(gStringVar1, sGlamorNames[cap]);
    if (cap == GLAMOR_ALOLA)
    {
        if (VarGet(VAR_PW_ALOLA) < ALOLA_CHALLENGE)
        {
            gSpecialVar_Result = GLAMOR_NOT_YET;
            return;
        }
        if (PW_GlamorOwned(GLAMOR_ALOLA))
        {
            if (PW_GlamorOwned(GLAMOR_PARTNER))
                return;
            if (VarGet(VAR_PW_ALOLA) < ALOLA_CHAMPION)
            {
                gSpecialVar_Result = GLAMOR_CHAMPION_FIRST;
                return;
            }
            cap = GLAMOR_PARTNER;
        }
    }
    if (PW_GlamorOwned(cap))
        return;
    gSpecialVar_Result = GlamorPrize(cap);
    GlamorGive(cap);
}
