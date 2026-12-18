#include "global.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "pokedex.h"
#include "pokemon.h"
#include "script.h"
#include "random.h"
#include "regions.h"
#include "wild_encounter.h"
#include "constants/map_types.h"
#include "item.h"
#include "pokemon_world.h"
#include "event_object_movement.h"
#include "pokemon_storage_system.h"
#include "field_player_avatar.h"
#include "constants/moves.h"
#include "constants/pw_story.h"
#include "constants/species.h"

// Pokémon World: forms the base tables don't give.
//   PW_WildForms   - extra wild Pokémon on fitting maps (more Flabébé colours, Paldean Tauros in Unova), else:
//   PW_WildForm    - a wild Pokémon's random form (Vivillon patterns, Flabébé colours, pumpkin sizes,
//                    Squawkabilly colours, Antique Sinistea) and the sea it lives by (Shellos/Gastrodon).
//   PW_EvoForm     - the form an evolution gives (Spewpa's Vivillon pattern, from the personality).
// Called from CreateWildMon (src/wild_encounter.c: PW_WildForms), CreateScriptedWildMon
// (src/script_pokemon_util.c: PW_WildForm) and GetEvolutionTargetSpecies (src/pokemon.c: PW_EvoForm).

struct WeightedForm { u16 species; u8 weight; };

static u16 PickWeighted(const struct WeightedForm *forms, u32 count, u32 roll)
{
    u32 i, total = 0;
    for (i = 0; i < count; i++)
        total += forms[i].weight;
    roll %= total;
    for (i = 0; i < count; i++)
    {
        if (roll < forms[i].weight)
            return forms[i].species;
        roll -= forms[i].weight;
    }
    return forms[0].species;
}

// Fancy and Poké Ball are the rare ones, as in X and Y's events
static const struct WeightedForm sVivillon[] =
{
    {SPECIES_VIVILLON_ICY_SNOW, 10}, {SPECIES_VIVILLON_POLAR, 10}, {SPECIES_VIVILLON_TUNDRA, 10},
    {SPECIES_VIVILLON_CONTINENTAL, 10}, {SPECIES_VIVILLON_GARDEN, 10}, {SPECIES_VIVILLON_ELEGANT, 10},
    {SPECIES_VIVILLON_MEADOW, 10}, {SPECIES_VIVILLON_MODERN, 10}, {SPECIES_VIVILLON_MARINE, 10},
    {SPECIES_VIVILLON_ARCHIPELAGO, 10}, {SPECIES_VIVILLON_HIGH_PLAINS, 10}, {SPECIES_VIVILLON_SANDSTORM, 10},
    {SPECIES_VIVILLON_RIVER, 10}, {SPECIES_VIVILLON_MONSOON, 10}, {SPECIES_VIVILLON_SAVANNA, 10},
    {SPECIES_VIVILLON_SUN, 10}, {SPECIES_VIVILLON_OCEAN, 10}, {SPECIES_VIVILLON_JUNGLE, 10},
    {SPECIES_VIVILLON_FANCY, 2}, {SPECIES_VIVILLON_POKEBALL, 1},
};

#define FLOWER_FORMS(Line) {SPECIES_##Line##_RED, 25}, {SPECIES_##Line##_YELLOW, 25}, {SPECIES_##Line##_ORANGE, 20}, \
                           {SPECIES_##Line##_BLUE, 15}, {SPECIES_##Line##_WHITE, 15}
static const struct WeightedForm sFlabebe[] = {FLOWER_FORMS(FLABEBE)};
static const struct WeightedForm sFloette[] = {FLOWER_FORMS(FLOETTE)};
static const struct WeightedForm sFlorges[] = {FLOWER_FORMS(FLORGES)};

static const struct WeightedForm sPumpkaboo[] =
{
    {SPECIES_PUMPKABOO_SMALL, 30}, {SPECIES_PUMPKABOO_AVERAGE, 40}, {SPECIES_PUMPKABOO_LARGE, 20}, {SPECIES_PUMPKABOO_SUPER, 10},
};
static const struct WeightedForm sGourgeist[] =
{
    {SPECIES_GOURGEIST_SMALL, 30}, {SPECIES_GOURGEIST_AVERAGE, 40}, {SPECIES_GOURGEIST_LARGE, 20}, {SPECIES_GOURGEIST_SUPER, 10},
};
static const struct WeightedForm sSquawkabilly[] =
{
    {SPECIES_SQUAWKABILLY_GREEN, 40}, {SPECIES_SQUAWKABILLY_BLUE, 25}, {SPECIES_SQUAWKABILLY_YELLOW, 25}, {SPECIES_SQUAWKABILLY_WHITE, 10},
};
// Antique as rare as the Artisan Poltchageist (Burned Tower B1F's rarer slots: about 1 in 10)
static const struct WeightedForm sSinistea[] = {{SPECIES_SINISTEA_PHONY, 9}, {SPECIES_SINISTEA_ANTIQUE, 1}};
static const struct WeightedForm sPolteageist[] = {{SPECIES_POLTEAGEIST_PHONY, 9}, {SPECIES_POLTEAGEIST_ANTIQUE, 1}};

#define PICK(t, roll) PickWeighted(t, ARRAY_COUNT(t), roll)
#define MAP(m) ((MAP_GROUP(m) << 8) | MAP_NUM(m))

static u16 CurrentMap(void)
{
    return (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
}

// East Sea Shellos/Gastrodon: Sinnoh east of Mt. Coronet (Platinum: Routes 212 and 213, Pastoria City; Diamond and
// Pearl: Routes 213, 222, 224 and 230) and all of Galar (Sword and Shield have only the East Sea form).
static bool32 EastSea(void)
{
    static const u16 sEast[] =
    {
        MAP(MAP_ROUTE212_NORTH), MAP(MAP_ROUTE212_SOUTH), MAP(MAP_ROUTE213), MAP(MAP_PASTORIA_CITY),
        MAP(MAP_ROUTE222), MAP(MAP_ROUTE224), MAP(MAP_ROUTE230),
    };
    u32 i;
    u16 map = CurrentMap();
    if (GetCurrentRegion() == REGION_GALAR)
        return TRUE;
    for (i = 0; i < ARRAY_COUNT(sEast); i++)
        if (sEast[i] == map)
            return TRUE;
    return FALSE;
}

static bool32 OnWater(void)
{
    return TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) || gIsFishingEncounter;
}

u16 PW_WildForm(u16 species)
{
    u32 roll = Random();
    switch (species)
    {
    case SPECIES_VIVILLON_ICY_SNOW:     return PICK(sVivillon, roll);
    case SPECIES_FLABEBE_RED:           return PICK(sFlabebe, roll);
    case SPECIES_FLOETTE_RED:           return PICK(sFloette, roll);
    case SPECIES_FLORGES_RED:           return PICK(sFlorges, roll);
    case SPECIES_PUMPKABOO_SMALL:
    case SPECIES_PUMPKABOO_AVERAGE:     return PICK(sPumpkaboo, roll);
    case SPECIES_GOURGEIST_SMALL:
    case SPECIES_GOURGEIST_AVERAGE:     return PICK(sGourgeist, roll);
    case SPECIES_SQUAWKABILLY_GREEN:    return PICK(sSquawkabilly, roll);
    case SPECIES_SINISTEA_PHONY:        return PICK(sSinistea, roll);
    case SPECIES_POLTEAGEIST_PHONY:     return PICK(sPolteageist, roll);
    case SPECIES_SHELLOS_WEST:          return EastSea() ? SPECIES_SHELLOS_EAST : species;
    case SPECIES_GASTRODON_WEST:        return EastSea() ? SPECIES_GASTRODON_EAST : species;
    }
    return species;
}

// Extra land Pokémon on fitting maps: a share of the map's encounters (chance in 100) becomes one of these
struct WildFormAdd
{
    u16 map;
    u8 chance;
    u8 minLevel, maxLevel;
    u16 species[5];   // one picked at random (SPECIES_NONE ends the list)
};

static const struct WildFormAdd sWildFormAdds[] =
{
    // flower fields: more Flabébé colours (these keep the colour listed)
    {MAP(MAP_ROUTE117),                 15, 13, 16, {SPECIES_FLABEBE_RED, SPECIES_FLABEBE_YELLOW, SPECIES_FLABEBE_ORANGE}},
    {MAP(MAP_FLOAROMA_MEADOW),          20, 12, 16, {SPECIES_FLABEBE_YELLOW, SPECIES_FLABEBE_BLUE, SPECIES_FLABEBE_WHITE, SPECIES_FLABEBE_ORANGE, SPECIES_FLOETTE_BLUE}},
    {MAP(MAP_ROUTE212_NORTH),           10, 22, 26, {SPECIES_FLOETTE_YELLOW, SPECIES_FLOETTE_WHITE, SPECIES_FLOETTE_ORANGE}},
    {MAP(MAP_NATIONAL_PARK_NORMAL_HNS), 15, 12, 16, {SPECIES_FLABEBE_WHITE, SPECIES_FLABEBE_YELLOW, SPECIES_FLABEBE_BLUE}},
    {MAP(MAP_NATIONAL_PARK_BUG_CONTEST_HNS), 15, 12, 16, {SPECIES_FLABEBE_WHITE, SPECIES_FLABEBE_YELLOW, SPECIES_FLABEBE_BLUE}},
    // Paldean Tauros in Unova, a breed for each place (both Black's Unova and later Unova)
    {MAP(MAP_UNOVA_ROUTE10),            10, 30, 35, {SPECIES_TAUROS_PALDEA_COMBAT}},
    {MAP(MAP_UNOVA_ROUTE10_Z358),       10, 30, 35, {SPECIES_TAUROS_PALDEA_COMBAT}},
    {MAP(MAP_UNOVA2_ROUTE23_1),         10, 50, 55, {SPECIES_TAUROS_PALDEA_COMBAT}},   // later Unova has no Route 10
    {MAP(MAP_UNOVA2_ROUTE23_2),         10, 50, 55, {SPECIES_TAUROS_PALDEA_COMBAT}},
    {MAP(MAP_UNOVA_DESERT_RESORT),      10, 20, 24, {SPECIES_TAUROS_PALDEA_BLAZE}},
    {MAP(MAP_UNOVA_DESERT_RESORT_Z158), 10, 20, 24, {SPECIES_TAUROS_PALDEA_BLAZE}},
    {MAP(MAP_UNOVA2_DESERT_RESORT),     10, 40, 45, {SPECIES_TAUROS_PALDEA_BLAZE}},
    {MAP(MAP_UNOVA2_DESERT_RESORT_Z158), 10, 40, 45, {SPECIES_TAUROS_PALDEA_BLAZE}},
    {MAP(MAP_UNOVA_ROUTE14_1),          10, 40, 45, {SPECIES_TAUROS_PALDEA_AQUA}},
    {MAP(MAP_UNOVA_ROUTE14_2),          10, 40, 45, {SPECIES_TAUROS_PALDEA_AQUA}},
    {MAP(MAP_UNOVA2_ROUTE14_1),         10, 50, 55, {SPECIES_TAUROS_PALDEA_AQUA}},
    {MAP(MAP_UNOVA2_ROUTE14_2),         10, 50, 55, {SPECIES_TAUROS_PALDEA_AQUA}},
};

static u16 WildFormAdd(u16 species, u8 *level)
{
    u32 i, n;
    u16 map;
    if (OnWater() || gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return species;
    map = CurrentMap();
    for (i = 0; i < ARRAY_COUNT(sWildFormAdds); i++)
    {
        const struct WildFormAdd *a = &sWildFormAdds[i];
        if (a->map != map)
            continue;
        if (Random() % 100 >= a->chance)
            return species;
        for (n = 0; n < ARRAY_COUNT(a->species) && a->species[n] != SPECIES_NONE; n++)
            ;
        *level = a->minLevel + Random() % (a->maxLevel - a->minLevel + 1);
        return a->species[Random() % n];
    }
    return species;
}

// a wild Pokémon from the encounter tables: maybe one of the map's extras, else its own random form
u16 PW_WildForms(u16 species, u8 *level)
{
    u16 added = WildFormAdd(species, level);
    return added != species ? added : PW_WildForm(species);
}

// Spewpa's Vivillon: the pattern comes from the personality, so it's the same each time it's checked
u16 PW_EvoForm(u16 target, u32 personality)
{
    if (target == SPECIES_VIVILLON_ICY_SNOW)
        return PICK(sVivillon, (personality >> 8) ^ (personality >> 24));
    return target;
}

// Kagero's challenge (data/scripts/pw_greninja.inc): the player's lone Greninja becomes Greninja with Battle Bond
void PW_GreninjaBattleBond(struct ScriptContext *ctx)
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 species = SPECIES_GRENINJA_BATTLE_BOND;

    if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_GRENINJA)
        return;
    SetMonData(mon, MON_DATA_SPECIES, &species);
    CalculateMonStats(mon);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_CAUGHT);
}

// Ilex Forest's shrine, read from the front (data/scripts/pw_pichu.inc). VAR_RESULT: 1 a Pichu leads and the white Pichu isn't caught yet;
// 2 the white Pichu leads and the Spiky-eared Pichu isn't caught yet; 0 otherwise (the shrine's own script)
void PW_PichuShrineLead(struct ScriptContext *ctx)
{
    u16 lead = GetMonData(&gPlayerParty[0], MON_DATA_SPECIES_OR_EGG);
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    gSpecialVar_Result = 0;
    // the scenes are laid out for the shrine read from the front
    if (player->facingDirection != DIR_NORTH)
        return;
    if (lead == SPECIES_PICHU && !FlagGet(FLAG_PW_PICHU_WHITE_CAUGHT))
        gSpecialVar_Result = 1;
    else if (lead == SPECIES_PICHU_WHITE && !FlagGet(FLAG_PW_PICHU_SPIKY_CAUGHT))
        gSpecialVar_Result = 2;
}

// the shrine's Pichu's moves (after setwildbattle): the Spiky-eared one's are the original event's
void PW_PichuShrineMoves(struct ScriptContext *ctx)
{
    static const u16 sSpiky[MAX_MON_MOVES] = {MOVE_HELPING_HAND, MOVE_VOLT_TACKLE, MOVE_SWAGGER, MOVE_PAIN_SPLIT};
    static const u16 sWhite[MAX_MON_MOVES] = {MOVE_VOLT_TACKLE, MOVE_HELPING_HAND, MOVE_SWEET_KISS, MOVE_NASTY_PLOT};
    struct Pokemon *mon = &gEnemyParty[0];
    const u16 *moves = GetMonData(mon, MON_DATA_SPECIES) == SPECIES_PICHU_WHITE ? sWhite : sSpiky;
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, moves[i], i);
}

// the wild Zarude's moves (after setwildbattle), as its two event distributions had them
void PW_ZarudeMoves(struct ScriptContext *ctx)
{
    static const u16 sZarude[MAX_MON_MOVES] = {MOVE_CLOSE_COMBAT, MOVE_POWER_WHIP, MOVE_SWAGGER, MOVE_SNARL};
    static const u16 sDada[MAX_MON_MOVES] = {MOVE_JUNGLE_HEALING, MOVE_HAMMER_ARM, MOVE_POWER_WHIP, MOVE_ENERGY_BALL};
    struct Pokemon *mon = &gEnemyParty[0];
    const u16 *moves = GetMonData(mon, MON_DATA_SPECIES) == SPECIES_ZARUDE_DADA ? sDada : sZarude;
    u32 i;

    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, moves[i], i);
}

// the wild Pokémon (after setwildbattle) comes in hurt: half its HP
void PW_HalveWildHp(struct ScriptContext *ctx)
{
    u16 hp = GetMonData(&gEnemyParty[0], MON_DATA_MAX_HP) / 2;

    SetMonData(&gEnemyParty[0], MON_DATA_HP, &hp);
}

// Hoopa caught Unbound (the Kalos update's Mt. Silver summit) goes back to its Confined form; the Prison Bottle
// (Hyperspace's Tin Tower roof) changes it. The newest one: the party's last, else the boxes' last.
void PW_HoopaConfined(struct ScriptContext *ctx)
{
    u16 confined = SPECIES_HOOPA_CONFINED;
    s32 i, box, pos;

    for (i = PARTY_SIZE - 1; i >= 0; i--)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == SPECIES_HOOPA_UNBOUND)
        {
            SetMonData(&gPlayerParty[i], MON_DATA_SPECIES, &confined);
            CalculateMonStats(&gPlayerParty[i]);
            return;
        }
    }
    for (box = TOTAL_BOXES_COUNT - 1; box >= 0; box--)
    {
        for (pos = IN_BOX_COUNT - 1; pos >= 0; pos--)
        {
            if (GetBoxMonDataAt(box, pos, MON_DATA_SPECIES) == SPECIES_HOOPA_UNBOUND)
            {
                SetBoxMonDataAt(box, pos, MON_DATA_SPECIES, &confined);
                return;
            }
        }
    }
}

// The professors' rewards (data/scripts/pw_keyitems.inc): VAR_0x8004 the dex page, VAR_0x8005 1 Juniper, 2 Magnolia,
// 3 Sonia. VAR_RESULT: 4 the Exp. Charm (50 caught), 1 the Catching Charm (100 caught), 2 the Pokémon Box Link (the page complete), 3 the Glimmering
// Charm (Juniper, Terapagos caught), 0 nothing left to give
u16 PW_ProfessorReward(void)
{
    u32 mode = gSpecialVar_0x8004, caught = GetNationalPokedexCount(FLAG_GET_CAUGHT);

    // Galar: Magnolia until the region's cleared, Sonia after
    if ((gSpecialVar_0x8005 == 2 && PW_IsRegionClear(REGION_GALAR)) || (gSpecialVar_0x8005 == 3 && !PW_IsRegionClear(REGION_GALAR)))
        return 0;
    if (!CheckBagHasItem(ITEM_EXP_CHARM, 1) && caught >= 50)
        return 4;
    if (!CheckBagHasItem(ITEM_CATCHING_CHARM, 1) && caught >= 100)
        return 1;
    if (!CheckBagHasItem(ITEM_POKEMON_BOX_LINK, 1) && PW_IsRegionalDexMode(mode)
     && PW_DexPageCount(mode, FLAG_GET_CAUGHT) >= PW_DexCount(mode))
        return 2;
    if (gSpecialVar_0x8005 == 1 && !CheckBagHasItem(ITEM_GLIMMERING_CHARM, 1)
     && GetSetPokedexFlag(SpeciesToNationalPokedexNum(SPECIES_TERAPAGOS), FLAG_GET_CAUGHT))
        return 3;
    return 0;
}
