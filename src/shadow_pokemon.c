// Pokémon World: Shadow Pokémon, with Pokémon XD's rules. See include/shadow_pokemon.h.
#include "global.h"
#include "pokemon.h"
#include "random.h"
#include "shadow_pokemon.h"
#include "constants/moves.h"
#include "constants/species.h"

#include "data/shadow_pokemon.h"

struct ShadowSaveData gShadowSaveData;

STATIC_ASSERT(sizeof(struct ShadowSaveData) <= 3968, ShadowSaveDataFitsInASector);

void ClearShadowSaveData(void)
{
    memset(&gShadowSaveData, 0, sizeof(gShadowSaveData));
    gShadowSaveData.magic = SHADOW_SAVE_MAGIC;
}

void ShadowSaveData_Loaded(bool32 ok)
{
    // a save from before Shadow Pokémon (no Shadow sector), or an older layout of it: nothing to keep
    if (!ok || gShadowSaveData.magic != SHADOW_SAVE_MAGIC)
        ClearShadowSaveData();
}

bool32 IsShadowMove(u32 move)
{
    return move >= FIRST_SHADOW_MOVE && move <= LAST_SHADOW_MOVE;
}

bool32 IsBoxMonShadow(struct BoxPokemon *boxMon)
{
    return GetBoxMonData(boxMon, MON_DATA_IS_SHADOW);
}

bool32 IsMonShadow(struct Pokemon *mon)
{
    return IsBoxMonShadow(&mon->box);
}

static struct ShadowState *FindShadowState(u32 personality)
{
    u32 i;

    for (i = 0; i < SHADOW_STATE_COUNT; i++)
    {
        if ((gShadowSaveData.mons[i].flags & SHADOW_FLAG_USED) && gShadowSaveData.mons[i].personality == personality)
            return &gShadowSaveData.mons[i];
    }
    return NULL;
}

struct ShadowState *GetBoxMonShadowState(struct BoxPokemon *boxMon)
{
    if (!IsBoxMonShadow(boxMon))
        return NULL;
    return FindShadowState(GetBoxMonData(boxMon, MON_DATA_PERSONALITY));
}

// XD's heart gauges run from 1500 (early, weak Pokémon) to 9000 for strong ones at level 40-50, and
// 10000-12000 for its legendaries. This follows the level and base stats the same way.
u32 GetDefaultShadowHeartMax(u32 species, u32 level)
{
    u32 heart = level * 130 + GetSpeciesBaseStatTotal(species) * 4;

    if (gSpeciesInfo[species].isRestrictedLegendary || gSpeciesInfo[species].isMythical)
        heart = heart * 13 / 10;
    heart = (heart + 50) / 100 * 100;
    return min(max(heart, 1500), 12000);
}

// XD-style Shadow moves: a damaging one for its level (physical or special, whichever it's better at)
// and a status one, then the two last moves it knows.
static const u16 sShadowStatusMoves[] = {MOVE_SHADOW_HOLD, MOVE_SHADOW_MIST, MOVE_SHADOW_SHED, MOVE_SHADOW_DOWN, MOVE_SHADOW_PANIC};

static void GiveGenericShadowMoves(struct Pokemon *mon)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL);
    bool32 special = GetSpeciesBaseSpAttack(species) > GetSpeciesBaseAttack(species);
    u16 kept[MAX_MON_MOVES], attack;
    u32 i, n = 0;

    if (level < 25)
        attack = special ? MOVE_SHADOW_WAVE : MOVE_SHADOW_BLITZ;
    else if (level < 40)
        attack = special ? MOVE_SHADOW_RAVE : MOVE_SHADOW_RUSH;
    else
        attack = special ? MOVE_SHADOW_STORM : MOVE_SHADOW_BREAK;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u16 move = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (move != MOVE_NONE && !IsShadowMove(move))
            kept[n++] = move;
    }
    SetMonMoveSlot(mon, attack, 0);
    SetMonMoveSlot(mon, sShadowStatusMoves[GetMonData(mon, MON_DATA_PERSONALITY) % ARRAY_COUNT(sShadowStatusMoves)], 1);
    SetMonMoveSlot(mon, n >= 2 ? kept[n - 2] : MOVE_NONE, 2);
    SetMonMoveSlot(mon, n >= 1 ? kept[n - 1] : MOVE_NONE, 3);
    if (n == 1)   // only one: keep it in the third slot
    {
        SetMonMoveSlot(mon, kept[0], 2);
        SetMonMoveSlot(mon, MOVE_NONE, 3);
    }
}

u32 MakeMonShadow(struct Pokemon *mon, u32 preset, u32 heartMax, bool32 keepMoves)
{
    u32 isShadow = TRUE, i;
    bool32 isXD = preset != SHADOW_GENERIC && preset != SHADOW_NONE && preset < SHADOW_POKEMON_COUNT;

    SetMonData(mon, MON_DATA_IS_SHADOW, &isShadow);
    if (!keepMoves)
    {
        if (isXD)
        {
            for (i = 0; i < MAX_MON_MOVES; i++)
                SetMonMoveSlot(mon, gShadowPokemonInfo[preset].moves[i], i);
        }
        else
        {
            GiveGenericShadowMoves(mon);
        }
    }
    if (heartMax == 0)
        heartMax = isXD ? gShadowPokemonInfo[preset].heartMax
                        : GetDefaultShadowHeartMax(GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_LEVEL));
    return heartMax;
}

void CreateXDShadowMon(struct Pokemon *mon, u32 preset, struct OriginalTrainerId trainerId)
{
    const struct ShadowPokemonInfo *info = &gShadowPokemonInfo[preset];

    CreateMon(mon, info->species, info->level, Random32(), trainerId);
    MakeMonShadow(mon, preset, 0, FALSE);
    CalculateMonStats(mon);   // (CreateMon doesn't: its HP would be 0)
}

bool32 RegisterPlayerShadowMon(struct Pokemon *mon, u32 heartMax, u32 preset)
{
    u32 personality = GetMonData(mon, MON_DATA_PERSONALITY), i;
    struct ShadowState *state = FindShadowState(personality);

    for (i = 0; state == NULL && i < SHADOW_STATE_COUNT; i++)
    {
        if (!(gShadowSaveData.mons[i].flags & SHADOW_FLAG_USED))
            state = &gShadowSaveData.mons[i];
    }
    if (state == NULL)
        return FALSE;
    state->personality = personality;
    state->heartMax = heartMax ? heartMax : MakeMonShadow(mon, preset, 0, TRUE);
    state->heart = state->heartMax;
    state->flags = SHADOW_FLAG_USED;
    state->steps = 0;
    state->preset = preset;
    return TRUE;
}

// --- the current battle's Shadow Pokémon (the opponents')

static EWRAM_DATA struct { u32 personality; u16 heartMax; u16 preset; } sBattleShadow[PARTY_SIZE * 2] = {0};

void ClearBattleShadowInfo(void)
{
    memset(sBattleShadow, 0, sizeof(sBattleShadow));
}

void SetBattleShadowInfo(u32 personality, u32 heartMax, u32 preset)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sBattleShadow); i++)
    {
        if (sBattleShadow[i].heartMax == 0 || sBattleShadow[i].personality == personality)
        {
            sBattleShadow[i].personality = personality;
            sBattleShadow[i].heartMax = heartMax;
            sBattleShadow[i].preset = preset;
            return;
        }
    }
}

bool32 GetBattleShadowInfo(u32 personality, u32 *heartMax, u32 *preset)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sBattleShadow); i++)
    {
        if (sBattleShadow[i].heartMax != 0 && sBattleShadow[i].personality == personality)
        {
            *heartMax = sBattleShadow[i].heartMax;
            *preset = sBattleShadow[i].preset;
            return TRUE;
        }
    }
    return FALSE;
}

bool32 IsMonInReverseMode(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);

    if (state == NULL || !(state->flags & SHADOW_FLAG_REVERSE))
        return FALSE;
    if (GetMonData(mon, MON_DATA_HP) == 0)   // fainting ends it
    {
        state->flags &= ~SHADOW_FLAG_REVERSE;
        return FALSE;
    }
    return TRUE;
}

void SetMonReverseMode(struct Pokemon *mon, bool32 on)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);

    if (state == NULL)
        return;
    if (on)
        state->flags |= SHADOW_FLAG_REVERSE;
    else
        state->flags &= ~SHADOW_FLAG_REVERSE;
}

// XD's chances run from 0 with the gauge full up to 50% for the most temperamental species (its legendary
// birds and Lugia, Zangoose, Salamence) as the heart opens; here: up to 50% for legendaries, 30% for others.
u32 GetReverseModeChance(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    u32 species = GetMonData(mon, MON_DATA_SPECIES), maxChance, bars;

    if (state == NULL || state->heart >= state->heartMax)
        return 0;
    bars = GetShadowHeartBars(state);
    maxChance = (gSpeciesInfo[species].isRestrictedLegendary || gSpeciesInfo[species].isSubLegendary
              || species == SPECIES_ZANGOOSE || species == SPECIES_SALAMENCE) ? 50 : 30;
    return maxChance * (5 - bars + 1) / 6;
}

u32 GetShadowHeartBars(const struct ShadowState *state)
{
    if (state == NULL || state->heartMax == 0 || state->heart == 0)
        return 0;
    if (state->heart >= state->heartMax)
        return 5;
    return (state->heart * 5 + state->heartMax - 1) / state->heartMax;   // a bar is a fifth; a bar partly left counts
}
