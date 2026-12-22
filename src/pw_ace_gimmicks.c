// Pokémon World: Mega Evolution, Z-Moves, Gigantamax/Dynamax and Terastallization for the important
// trainers, and the Gym Leader
// teams a player from another region meets.
//
// The battles (src/data/pw_ace_trainers.h, tools/pokemon_world/ace_gimmicks.py) are every battle of the
// Gym Leaders, rivals, evil team admins and bosses, Elite Four and Champions. When such a team is built
// (after a visitor's scaling, so a rival raised to the player's level counts as it is then):
//   - in the region the player started in, nothing until they hold 4 of its badges;
//   - otherwise its ace (the highest level, the last of a tie) uses one mechanic: Galar's own characters
//     Gigantamax first, everyone else (other regions' characters in Galar too) Mega Evolves first; then
//     a signature Z-Move, then the other, then Terastallization (a Pokémon's own only for Ogerpon and
//     Terapagos). Anyone can use any of them: the order is which comes first;
//   - a final battle (a rival's or an evil team boss's last, every Elite Four and Champion battle) gives
//     the mechanics the ace didn't use to other team members that fit them, one each (each can be used
//     once a battle anyway);
//   - a Champion uses all four even where no Pokémon has its own: a type Z-Crystal for one of its
//     moves, a plain Dynamax, a Tera Type of its own type (a Mega still needs a Pokémon that can);
//   - a per-trainer choice says which form a Pokémon with several takes (Leon's Charizard Gigantamaxes,
//     Red's Mega X, Blue's Mega Y, Cynthia's Garchomp Mega Z, ...).
// The Pokémon get the Mega Stone, the Z-Crystal (and the move its Z-Move needs), Gigantamax/Dynamax or
// a Tera Type.
// Every trainer's team is tidied first: a Pokémon listed already in a G-Max or Mega form (some of Galar's)
// is put back in its usual form, and a Mega Stone that isn't its own is taken away.

#include "global.h"
#include "battle_setup.h"
#include "battle_z_move.h"
#include "data.h"
#include "event_data.h"
#include "item.h"
#include "move.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "constants/battle_frontier.h"
#include "constants/form_change_types.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/opponents.h"
#include "constants/trainers.h"

#define PW_ACE_FINAL (1 << 0)
#define PW_ACE_SCALE (1 << 1)
#define PW_ACE_PREFER_GMAX (1 << 2)   // Galar's own characters: Gigantamax first
#define PW_ACE_CHAMPION (1 << 3)      // every mechanic, its Pokémon's own or not
#define PW_ACE_GYM (1 << 4)           // a Gym Leader's battle (Galar's Gym Leaders Dynamax from the first Gym)

enum
{
    PW_CHOICE_DEFAULT,
    PW_CHOICE_MEGA_FIRST,
    PW_CHOICE_MEGA_SECOND,
    PW_CHOICE_GMAX,
};

enum
{
    MECH_MEGA,
    MECH_Z,
    MECH_GMAX,
    MECH_TERA,
    MECH_COUNT,
};

struct PwAceTrainer
{
    u16 trainer;
    u8 region;
    u8 flags;
    u16 choiceSpecies;
    u8 choice;
};

// a per-trainer assignment (the user's list in tools/pokemon_world/ace_gimmicks.py)
enum
{
    PW_DIR_MEGA,      // value: PW_CHOICE_MEGA_FIRST/SECOND
    PW_DIR_Z,         // item: the Z-Crystal, or ITEM_NONE for the type Z-Crystal of its strongest damaging move
    PW_DIR_DYNAMAX,   // a plain Dynamax
    PW_DIR_GMAX,
    PW_DIR_TERA,      // value: the Tera Type, or TYPE_NONE for its own first type
    PW_DIR_NONE,      // no mechanics in this battle at all
};

struct PwAceDirective
{
    u16 trainer;
    u16 species;   // its strongest Pokémon of this species (any form); SPECIES_NONE: the ace
    u8 mech;
    u8 value;
    u16 item;
};

struct PwVisitorGymTeam
{
    u16 first;
    u8 region;
    u16 rematches[5];
};

#include "data/pw_ace_trainers.h"

static const struct PwAceTrainer *FindAceTrainer(u16 trainerId, const struct Trainer *trainer)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sAceTrainers); i++)
        if (sAceTrainers[i].trainer == trainerId || (trainer != NULL && GetTrainerStructFromId(sAceTrainers[i].trainer) == trainer))
            return &sAceTrainers[i];
    return NULL;
}

// An evil team admin's or boss's battle, or a Gym Leader's (every region; after PW_GetVisitorGymTeam's
// rematch team): raised for a visitor like the rivals (src/pw_rival_scaling.c)
enum Region PW_GetScaledVillainRegion(u16 trainerId, const struct Trainer *trainer)
{
    const struct PwAceTrainer *ace = FindAceTrainer(trainerId, trainer);
    return (ace != NULL && (ace->flags & (PW_ACE_SCALE | PW_ACE_GYM))) ? ace->region : REGION_NONE;
}

static u32 GetPlayerTopLevel(void)
{
    u32 i, top = 0;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        top = max(top, (u32)GetMonData(mon, MON_DATA_LEVEL));
    }
    return top;
}

static u32 GetTeamAceLevel(u16 trainerId)
{
    const struct Trainer *trainer = GetTrainerStructFromId(trainerId);
    u32 i, top = 0;
    for (i = 0; i < trainer->partySize; i++)
        top = max(top, (u32)trainer->party[i].lvl);
    return top;
}

// The team a Gym Leader brings: for a player from another region, the strongest rematch team whose ace
// isn't above the player's strongest Pokémon (the first rematch if all are)
u16 PW_GetVisitorGymTeam(u16 trainerId)
{
    u32 i, j, top;
    if (gSaveBlock2Ptr->optionsVisitorOriginal)   // OPTION: VISITOR BATTLES
        return trainerId;
    for (i = 0; i < ARRAY_COUNT(sVisitorGymTeams); i++)
    {
        const struct PwVisitorGymTeam *gym = &sVisitorGymTeams[i];
        u16 team;
        if (gym->first != trainerId)
            continue;
        if (gym->region == PW_GetStartRegion())
            return trainerId;
        top = GetPlayerTopLevel();
        team = gym->rematches[0];
        for (j = 1; j < ARRAY_COUNT(gym->rematches) && gym->rematches[j] != TRAINER_NONE; j++)
            if (GetTeamAceLevel(gym->rematches[j]) <= top)
                team = gym->rematches[j];
        return team;
    }
    return trainerId;
}

static enum Item GetMegaStone(enum Species species, u32 choice)
{
    const struct FormChange *changes = GetSpeciesFormChanges(species);
    enum Item first = ITEM_NONE, second = ITEM_NONE;
    u32 i;
    if (changes == NULL)
        return ITEM_NONE;
    for (i = 0; changes[i].method != FORM_CHANGE_TERMINATOR; i++)
    {
        if (changes[i].method != FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM)
            continue;
        if (first == ITEM_NONE)
            first = changes[i].param1;
        else if (second == ITEM_NONE)
            second = changes[i].param1;
    }
    return (choice == PW_CHOICE_MEGA_SECOND && second != ITEM_NONE) ? second : first;
}

static bool32 CanGigantamax(enum Species species)
{
    const struct FormChange *changes = GetSpeciesFormChanges(species);
    u32 i;
    if (changes == NULL)
        return FALSE;
    for (i = 0; changes[i].method != FORM_CHANGE_TERMINATOR; i++)
        if (changes[i].method == FORM_CHANGE_BATTLE_GIGANTAMAX)
            return TRUE;
    return FALSE;
}

static bool32 CanUseMechanic(enum Species species, u32 mech, u32 choice)
{
    enum Move move;
    switch (mech)
    {
    case MECH_MEGA:
        return GetMegaStone(species, choice) != ITEM_NONE;
    case MECH_Z:
        return PW_GetSignatureZCrystal(species, &move) != ITEM_NONE;
    case MECH_TERA:
        return GET_BASE_SPECIES_ID(species) == SPECIES_OGERPON || GET_BASE_SPECIES_ID(species) == SPECIES_TERAPAGOS;
    default:
        return CanGigantamax(species);
    }
}

// Terastallization: Ogerpon's mask's type, Terapagos's Stellar, anyone else its own (first) type
static void GiveTeraType(struct Pokemon *mon, enum Type type)
{
    SetMonData(mon, MON_DATA_TERA_TYPE, &type);
}

static void GiveTera(struct Pokemon *mon)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    enum Type type = gSpeciesInfo[species].types[0];
    if (GET_BASE_SPECIES_ID(species) == SPECIES_OGERPON)
        type = gSpeciesInfo[species].types[1];
    else if (GET_BASE_SPECIES_ID(species) == SPECIES_TERAPAGOS)
        type = TYPE_STELLAR;
    SetMonData(mon, MON_DATA_TERA_TYPE, &type);
}

// a Champion's Z-Move where no Pokémon has its own: the type Z-Crystal of its strongest damaging move
static const u16 sTypeZCrystals[NUMBER_OF_MON_TYPES] =
{
    [TYPE_NORMAL] = ITEM_NORMALIUM_Z, [TYPE_FIRE] = ITEM_FIRIUM_Z, [TYPE_WATER] = ITEM_WATERIUM_Z,
    [TYPE_ELECTRIC] = ITEM_ELECTRIUM_Z, [TYPE_GRASS] = ITEM_GRASSIUM_Z, [TYPE_ICE] = ITEM_ICIUM_Z,
    [TYPE_FIGHTING] = ITEM_FIGHTINIUM_Z, [TYPE_POISON] = ITEM_POISONIUM_Z, [TYPE_GROUND] = ITEM_GROUNDIUM_Z,
    [TYPE_FLYING] = ITEM_FLYINIUM_Z, [TYPE_PSYCHIC] = ITEM_PSYCHIUM_Z, [TYPE_BUG] = ITEM_BUGINIUM_Z,
    [TYPE_ROCK] = ITEM_ROCKIUM_Z, [TYPE_GHOST] = ITEM_GHOSTIUM_Z, [TYPE_DRAGON] = ITEM_DRAGONIUM_Z,
    [TYPE_DARK] = ITEM_DARKINIUM_Z, [TYPE_STEEL] = ITEM_STEELIUM_Z, [TYPE_FAIRY] = ITEM_FAIRIUM_Z,
};

static enum Item GetTypeZCrystal(struct Pokemon *mon)
{
    u32 i, bestPower = 0;
    enum Item best = ITEM_NONE;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move move = GetMonData(mon, MON_DATA_MOVE1 + i);
        enum Type type;
        if (move == MOVE_NONE || GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS)
            continue;
        type = GetMoveType(move);
        if (type < NUMBER_OF_MON_TYPES && sTypeZCrystals[type] != ITEM_NONE && GetMovePower(move) >= bestPower)
            best = sTypeZCrystals[type], bestPower = GetMovePower(move);
    }
    return best;
}

static void TeachMove(struct Pokemon *mon, enum Move move)
{
    u32 i;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move known = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (known == move)
            return;
        if (known == MOVE_NONE)
        {
            SetMonMoveSlot(mon, move, i);
            return;
        }
    }
    SetMonMoveSlot(mon, move, MAX_MON_MOVES - 1);
}

// a type Z-Crystal works only with a damaging move of its type: one is taught if it has none
static const u16 sTypeMoves[NUMBER_OF_MON_TYPES] =
{
    [TYPE_NORMAL] = MOVE_BODY_SLAM, [TYPE_FIRE] = MOVE_FLAMETHROWER, [TYPE_WATER] = MOVE_SURF,
    [TYPE_ELECTRIC] = MOVE_THUNDERBOLT, [TYPE_GRASS] = MOVE_ENERGY_BALL, [TYPE_ICE] = MOVE_ICE_BEAM,
    [TYPE_FIGHTING] = MOVE_BRICK_BREAK, [TYPE_POISON] = MOVE_SLUDGE_BOMB, [TYPE_GROUND] = MOVE_EARTHQUAKE,
    [TYPE_FLYING] = MOVE_AERIAL_ACE, [TYPE_PSYCHIC] = MOVE_PSYCHIC, [TYPE_BUG] = MOVE_X_SCISSOR,
    [TYPE_ROCK] = MOVE_ROCK_SLIDE, [TYPE_GHOST] = MOVE_SHADOW_BALL, [TYPE_DRAGON] = MOVE_DRAGON_PULSE,
    [TYPE_DARK] = MOVE_CRUNCH, [TYPE_STEEL] = MOVE_IRON_HEAD, [TYPE_FAIRY] = MOVE_MOONBLAST,
};

static void GiveTypeZCrystal(struct Pokemon *mon, enum Item item)
{
    u32 i, type;
    bool32 knows = FALSE;
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    for (type = 0; type < NUMBER_OF_MON_TYPES && sTypeZCrystals[type] != item; type++)
        ;
    if (type >= NUMBER_OF_MON_TYPES)
        return;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        enum Move move = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (move != MOVE_NONE && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS && GetMoveType(move) == type)
            knows = TRUE;
    }
    if (!knows && sTypeMoves[type] != MOVE_NONE)
        TeachMove(mon, sTypeMoves[type]);
}

static EWRAM_DATA u16 sAceTrainer = TRAINER_NONE;   // the trainer whose party ApplyGimmicks is at

// After Galar's Shadow chapter: Sonia gave the friends who were there a Wishing Star each
static bool32 HasWishingStar(void)
{
    static const u16 sTrainers[] = {
        TRAINER_SWSH_733, TRAINER_SWSH_734, TRAINER_SWSH_735,   // Hop
        TRAINER_SWSH_736, TRAINER_SWSH_737, TRAINER_SWSH_738,   // Leon
        TRAINER_SWSH_165, TRAINER_SWSH_344,                     // Marnie
        TRAINER_SWSH_147, TRAINER_SWSH_312,                     // Bede
    };
    u32 i;

    if (!FlagGet(FLAG_PW_SHADOW_GALAR_DONE))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sTrainers); i++)
        if (sTrainers[i] == sAceTrainer)
            return TRUE;
    return FALSE;
}

static void GiveDynamax(struct Pokemon *mon, bool32 gigantamax)
{
    u32 data = gigantamax;
    enum Item item = GetMonData(mon, MON_DATA_HELD_ITEM);
    SetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR, &data);
    data = MAX_DYNAMAX_LEVEL;
    SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
    // a held Mega Stone or Z-Crystal would stop it Dynamaxing
    if (GetItemHoldEffect(item) == HOLD_EFFECT_MEGA_STONE || GetItemHoldEffect(item) == HOLD_EFFECT_Z_CRYSTAL)
    {
        item = ITEM_NONE;
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    }
    if (HasWishingStar())
    {
        item = ITEM_WISHING_STAR;
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    }
}

static void GiveMechanic(struct Pokemon *mon, u32 mech, u32 choice)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    enum Item item = ITEM_NONE;
    enum Move move = MOVE_NONE;
    u32 data;

    switch (mech)
    {
    case MECH_MEGA:
        item = GetMegaStone(species, choice);
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
        break;
    case MECH_Z:
        item = PW_GetSignatureZCrystal(species, &move);
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
        TeachMove(mon, move);
        break;
    case MECH_TERA:
        GiveTera(mon);
        break;
    default:
        data = TRUE;
        SetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR, &data);
        data = MAX_DYNAMAX_LEVEL;
        SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
        // a held Mega Stone or Z-Crystal would stop it Dynamaxing
        item = GetMonData(mon, MON_DATA_HELD_ITEM);
        if (GetItemHoldEffect(item) == HOLD_EFFECT_MEGA_STONE || GetItemHoldEffect(item) == HOLD_EFFECT_Z_CRYSTAL)
        {
            item = ITEM_NONE;
            SetMonData(mon, MON_DATA_HELD_ITEM, &item);
        }
        break;
    }
}

// A Pokémon listed in a G-Max or Mega form goes back to its usual form; a Mega Stone not its own goes.
// With stripAll, every Mega Stone, Z-Crystal and Dynamax goes too (the rules above give them back).
static void TidyMon(struct Pokemon *mon, bool32 stripAll)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    enum Item item;
    enum HoldEffect effect;
    u32 data;

    if (species == SPECIES_NONE)
        return;
    if (gSpeciesInfo[species].isGigantamax || gSpeciesInfo[species].isMegaEvolution)
    {
        species = GET_BASE_SPECIES_ID(species);
        SetMonData(mon, MON_DATA_SPECIES, &species);
        CalculateMonStats(mon);
        data = MAX_DYNAMAX_LEVEL;
        SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
        data = TRUE;
        SetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR, &data);
    }
    item = GetMonData(mon, MON_DATA_HELD_ITEM);
    effect = GetItemHoldEffect(item);
    if ((effect == HOLD_EFFECT_MEGA_STONE && (stripAll || (GetMegaStone(species, PW_CHOICE_MEGA_FIRST) != item && GetMegaStone(species, PW_CHOICE_MEGA_SECOND) != item)))
     || (effect == HOLD_EFFECT_Z_CRYSTAL && stripAll))
    {
        item = ITEM_NONE;
        SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    }
    if (stripAll)
    {
        data = BLOCK_AI_DYNAMAX;
        SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
        data = FALSE;
        SetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR, &data);
        data = TYPE_MYSTERY;   // no Terastallizing
        SetMonData(mon, MON_DATA_TERA_TYPE, &data);
    }
}

static void ApplyGimmicks(struct Pokemon *party, u32 count, enum Region region, u32 flags, u16 choiceSpecies, u32 choice, u16 trainerId)
{
    static const u8 sOrderGalar[MECH_COUNT] = {MECH_GMAX, MECH_MEGA, MECH_Z, MECH_TERA};
    static const u8 sOrderOther[MECH_COUNT] = {MECH_MEGA, MECH_Z, MECH_GMAX, MECH_TERA};
    const u8 *order = (flags & PW_ACE_PREFER_GMAX) ? sOrderGalar : sOrderOther;
    bool32 final = (flags & PW_ACE_FINAL) != 0, champion = (flags & PW_ACE_CHAMPION) != 0;
    bool8 used[MECH_COUNT] = {FALSE};
    u32 given = 0;   // party slots that have a mechanic
    u32 i, j, k, ace = 0, aceLevel = 0;

    sAceTrainer = trainerId;
    for (i = 0; i < count; i++)
        TidyMon(&party[i], TRUE);
    // the start region: nothing before its 4th badge (but Galar's Gym Leaders Dynamax from the first Gym)
    if (region == PW_GetStartRegion() && PW_CountBadges(region) < 4 && !(region == REGION_GALAR && (flags & PW_ACE_GYM)))
        return;

    for (i = 0; i < count; i++)
    {
        u32 level = GetMonData(&party[i], MON_DATA_LEVEL);
        if (GetMonData(&party[i], MON_DATA_SPECIES) != SPECIES_NONE && level >= aceLevel)
            ace = i, aceLevel = level;
    }

    // this trainer's own assignments first
    for (i = 0; i < ARRAY_COUNT(sAceDirectives); i++)
    {
        const struct PwAceDirective *dir = &sAceDirectives[i];
        u32 target = PARTY_SIZE, targetLevel = 0, mech;
        if (dir->trainer != trainerId)
            continue;
        if (dir->mech == PW_DIR_NONE)
            return;
        if (dir->species == SPECIES_NONE)
        {
            if (!(given & (1 << ace)))
                target = ace;
        }
        else
        {
            for (j = 0; j < count; j++)
            {
                enum Species species = GetMonData(&party[j], MON_DATA_SPECIES);
                u32 level = GetMonData(&party[j], MON_DATA_LEVEL);
                if ((given & (1 << j)) || species == SPECIES_NONE)
                    continue;
                if ((species == dir->species || GET_BASE_SPECIES_ID(species) == GET_BASE_SPECIES_ID(dir->species))
                 && (target == PARTY_SIZE || level >= targetLevel))
                    target = j, targetLevel = level;
            }
        }
        if (target == PARTY_SIZE)
            continue;
        switch (dir->mech)
        {
        case PW_DIR_MEGA:
            if (GetMegaStone(GetMonData(&party[target], MON_DATA_SPECIES), dir->value) == ITEM_NONE)
                continue;
            GiveMechanic(&party[target], MECH_MEGA, dir->value);
            mech = MECH_MEGA;
            break;
        case PW_DIR_Z:
        {
            // no Z-Crystal named: the one of its own (first) type
            enum Item item = dir->item != ITEM_NONE ? dir->item : sTypeZCrystals[gSpeciesInfo[GetMonData(&party[target], MON_DATA_SPECIES)].types[0]];
            if (item == ITEM_NONE)
                continue;
            GiveTypeZCrystal(&party[target], item);
            mech = MECH_Z;
            break;
        }
        case PW_DIR_DYNAMAX:
        case PW_DIR_GMAX:
            GiveDynamax(&party[target], dir->mech == PW_DIR_GMAX && CanGigantamax(GetMonData(&party[target], MON_DATA_SPECIES)));
            mech = MECH_GMAX;
            break;
        default:
            if (dir->value == TYPE_NONE)
                GiveTera(&party[target]);
            else
                GiveTeraType(&party[target], dir->value);
            mech = MECH_TERA;
            break;
        }
        used[mech] = TRUE, given |= 1 << target;
    }

    // the ace: its trainer's choice for it, else the order (a mechanic not yet used)
    if (!(given & (1 << ace)))
    {
        enum Species species = GetMonData(&party[ace], MON_DATA_SPECIES);
        u32 myChoice = (GET_BASE_SPECIES_ID(species) == choiceSpecies) ? choice : PW_CHOICE_DEFAULT;
        if (myChoice == PW_CHOICE_GMAX && CanGigantamax(species) && !used[MECH_GMAX])
        {
            GiveMechanic(&party[ace], MECH_GMAX, myChoice);
            used[MECH_GMAX] = TRUE, given |= 1 << ace;
        }
        else
        {
            for (k = 0; k < MECH_COUNT; k++)
            {
                if (!used[order[k]] && CanUseMechanic(species, order[k], myChoice))
                {
                    GiveMechanic(&party[ace], order[k], myChoice);
                    used[order[k]] = TRUE, given |= 1 << ace;
                    break;
                }
            }
        }
    }
    if (!final)
        return;

    // a final battle: each mechanic left goes to the strongest other Pokémon that can use it
    for (k = 0; k < MECH_COUNT; k++)
    {
        u32 mech = order[k], best = PARTY_SIZE, bestLevel = 0;
        if (used[mech])
            continue;
        for (j = 0; j < count; j++)
        {
            enum Species species = GetMonData(&party[j], MON_DATA_SPECIES);
            u32 myChoice = (GET_BASE_SPECIES_ID(species) == choiceSpecies) ? choice : PW_CHOICE_DEFAULT;
            u32 level = GetMonData(&party[j], MON_DATA_LEVEL);
            if ((given & (1 << j)) || species == SPECIES_NONE)
                continue;
            // a Pokémon its trainer means to Gigantamax waits for that, and one meant to Mega Evolve for that
            if (myChoice == PW_CHOICE_GMAX && mech != MECH_GMAX)
                continue;
            if ((myChoice == PW_CHOICE_MEGA_FIRST || myChoice == PW_CHOICE_MEGA_SECOND) && mech != MECH_MEGA)
                continue;
            if (CanUseMechanic(species, mech, myChoice) && (best == PARTY_SIZE || level >= bestLevel))
                best = j, bestLevel = level;
        }
        if (best != PARTY_SIZE)
        {
            enum Species species = GetMonData(&party[best], MON_DATA_SPECIES);
            u32 myChoice = (GET_BASE_SPECIES_ID(species) == choiceSpecies) ? choice : PW_CHOICE_DEFAULT;
            GiveMechanic(&party[best], mech, myChoice);
            used[mech] = TRUE, given |= 1 << best;
        }
    }
    if (!champion)
        return;

    // a Champion: a Z-Move, a Dynamax and a Terastallization even where no Pokémon has its own, each for
    // the strongest Pokémon still without one (a Pokémon meant to Mega Evolve keeps waiting for that)
    for (k = 0; k < MECH_COUNT; k++)
    {
        u32 mech = order[k], best = PARTY_SIZE, bestLevel = 0;
        if (used[mech] || mech == MECH_MEGA)
            continue;
        for (j = 0; j < count; j++)
        {
            enum Species species = GetMonData(&party[j], MON_DATA_SPECIES);
            u32 level = GetMonData(&party[j], MON_DATA_LEVEL);
            if ((given & (1 << j)) || species == SPECIES_NONE || (!used[MECH_MEGA] && GetMegaStone(species, PW_CHOICE_DEFAULT) != ITEM_NONE))
                continue;
            if (mech == MECH_Z && GetTypeZCrystal(&party[j]) == ITEM_NONE)
                continue;
            if (best == PARTY_SIZE || level >= bestLevel)
                best = j, bestLevel = level;
        }
        if (best == PARTY_SIZE)
            continue;
        if (mech == MECH_Z)
        {
            GiveTypeZCrystal(&party[best], GetTypeZCrystal(&party[best]));
        }
        else if (mech == MECH_GMAX)
        {
            GiveDynamax(&party[best], FALSE);   // a plain Dynamax
        }
        else
        {
            GiveTera(&party[best]);
        }
        used[mech] = TRUE, given |= 1 << best;
    }
}

// Every NPC trainer's team, once built (src/battle_setup.c)
void PW_ApplyTrainerGimmicks(u16 trainerId, struct Pokemon *party, u32 count, const struct Trainer *trainer)
{
    const struct PwAceTrainer *ace = FindAceTrainer(trainerId, trainer);
    u32 i;

    if (ace == NULL)
    {
        for (i = 0; i < count; i++)
            TidyMon(&party[i], FALSE);
        return;
    }
    ApplyGimmicks(party, count, ace->region, ace->flags, ace->choiceSpecies, ace->choice, ace->trainer);
}

// Emerald's Frontier Brains (src/frontier_util.c): a Gold Symbol battle is a final one; Tucker's
// Charizard Mega Evolves into Mega Charizard Y
void PW_ApplyFrontierBrainGimmicks(struct Pokemon *party, u32 count, u32 facility, u32 symbol)
{
    ApplyGimmicks(party, count, REGION_HOENN, symbol != 0 ? PW_ACE_FINAL : 0,
                  facility == FRONTIER_FACILITY_DOME ? SPECIES_CHARIZARD : SPECIES_NONE, PW_CHOICE_MEGA_SECOND, TRAINER_NONE);
}
