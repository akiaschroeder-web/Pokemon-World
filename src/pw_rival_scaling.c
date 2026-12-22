// Pokémon World: a region's rival battles, scaled to a visitor (the "Region Entry Story Map" doc, Q5).
// A player who arrived in the middle of a region's story (FLAG_PW_VISITOR_*) meets its rival with a
// team built for a trainer just starting out. For a visitor, every one of the rival's battles
// (src/data/pw_rival_trainers.h, tools/pokemon_world/rival_trainers.py) is raised so the rival's
// strongest Pokémon matches the visitor's strongest: the whole team moves up by the same number of
// levels, evolves the way it would have by then (by level), and relearns its level-up moves unless the
// battle gives it set moves (a team under Lv. 30 raised 20 levels or more relearns them all the same). Teams are only ever raised, never lowered; a player who started in the
// region fights the original teams. Evil team admins' and bosses' battles are raised the same way
// (src/pw_ace_gimmicks.c lists them), and so is every region's Gym Leaders'. The Options menu's VISITOR BATTLES: ORIGINAL turns all this off.

#include "global.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "string_util.h"
#include "constants/opponents.h"
#include "constants/trainers.h"

#include "data/pw_rival_trainers.h"

// The battle's trainer: by its id when the caller knew it, else by its entry in the trainer tables
static enum Region GetRivalRegion(u16 trainerId, const struct Trainer *trainer)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sRivalTrainers); i++)
        if (sRivalTrainers[i].trainer == trainerId || GetTrainerStructFromId(sRivalTrainers[i].trainer) == trainer)
            return sRivalTrainers[i].region;
    return PW_GetScaledVillainRegion(trainerId, trainer);   // evil team admins and bosses too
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

static void RaiseMon(struct Pokemon *mon, u32 level, bool32 setMoves)
{
    u32 i;
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    u32 exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];

    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
    // evolve the way it would have by this level (twice at most: basic -> stage 2)
    for (i = 0; i < 2; i++)
    {
        bool32 canStop = FALSE;
        enum Species next = GetEvolutionTargetSpecies(mon, EVO_MODE_NORMAL, ITEM_NONE, NULL, &canStop, CHECK_EVO);
        if (next == SPECIES_NONE || next == species)
            break;
        {
            // its name follows unless the battle gave it a nickname
            u8 name[POKEMON_NAME_LENGTH + 1];
            GetMonData(mon, MON_DATA_NICKNAME, name);
            if (StringCompare(name, GetSpeciesName(species)) == 0)
                SetMonData(mon, MON_DATA_NICKNAME, GetSpeciesName(next));
        }
        species = next;
        SetMonData(mon, MON_DATA_SPECIES, &species);
        exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
        SetMonData(mon, MON_DATA_EXP, &exp);
        CalculateMonStats(mon);
    }
    if (!setMoves)
        GiveMonInitialMoveset(mon);
    i = GetMonData(mon, MON_DATA_MAX_HP);
    SetMonData(mon, MON_DATA_HP, &i);
}

// Pokémon World: the Paldea story's level bands (src/pw_story.c)
void PW_RaiseMonToLevel(struct Pokemon *mon, u32 level)
{
    RaiseMon(mon, level, FALSE);
}

void PW_ScaleRivalParty(u16 trainerId, struct Pokemon *party, u32 count, const struct Trainer *trainer, const u32 *monIndices)
{
    enum Region region = GetRivalRegion(trainerId, trainer);
    u32 i, ace = 0, target, delta;

    if (gSaveBlock2Ptr->optionsVisitorOriginal)   // OPTION: VISITOR BATTLES
        return;
    if (region == REGION_NONE || !PW_IsVisitor(region))
        return;
    for (i = 0; i < count; i++)
        ace = max(ace, (u32)GetMonData(&party[i], MON_DATA_LEVEL));
    target = GetPlayerTopLevel();
    if (target <= ace)
        return;
    delta = target - ace;
    for (i = 0; i < count; i++)
    {
        u32 level = min((u32)GetMonData(&party[i], MON_DATA_LEVEL) + delta, (u32)MAX_LEVEL);
        u32 own = GetMonData(&party[i], MON_DATA_LEVEL);
        // set moves are kept, but not an early team's (Brock's Tackle) raised far past them
        bool32 keep = trainer->party[monIndices[i]].moves[0] != MOVE_NONE && !(own < 30 && level >= own + 20);
        RaiseMon(&party[i], level, keep);
    }
}
