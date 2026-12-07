// Pokémon World: Shadow Pokémon, as in Pokémon XD: Gale of Darkness. See include/shadow_pokemon.h.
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
    // a save from before Shadow Pokémon (no Shadow sector): nothing to keep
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

static u32 FindPlayerShadowId(u32 personality)
{
    u32 i;

    for (i = 1; i <= SHADOW_ID_MAX; i++)
    {
        if ((gShadowSaveData.mons[i].flags & SHADOW_FLAG_SNAGGED) && gShadowSaveData.mons[i].personality == personality)
            return i;
    }
    return SHADOW_NONE;
}

u32 GetBoxMonShadowId(struct BoxPokemon *boxMon)
{
    if (!IsBoxMonShadow(boxMon))
        return SHADOW_NONE;
    return FindPlayerShadowId(GetBoxMonData(boxMon, MON_DATA_PERSONALITY));
}

struct ShadowState *GetBoxMonShadowState(struct BoxPokemon *boxMon)
{
    u32 id = GetBoxMonShadowId(boxMon);

    return id == SHADOW_NONE ? NULL : &gShadowSaveData.mons[id];
}

void MakeMonShadow(struct Pokemon *mon, u32 shadowId, bool32 keepMoves)
{
    const struct ShadowPokemonInfo *info = &gShadowPokemonInfo[shadowId];
    u32 isShadow = TRUE, i;

    SetMonData(mon, MON_DATA_IS_SHADOW, &isShadow);
    if (!keepMoves)
    {
        for (i = 0; i < MAX_MON_MOVES; i++)
            SetMonMoveSlot(mon, info->moves[i], i);
    }
}

void CreateShadowMon(struct Pokemon *mon, u32 shadowId, struct OriginalTrainerId trainerId)
{
    const struct ShadowPokemonInfo *info = &gShadowPokemonInfo[shadowId];

    CreateMon(mon, info->species, info->level, Random32(), trainerId);
    MakeMonShadow(mon, shadowId, FALSE);
}

void RegisterPlayerShadowMon(struct Pokemon *mon, u32 shadowId)
{
    struct ShadowState *state;

    if (shadowId == SHADOW_NONE || shadowId >= SHADOW_POKEMON_COUNT)
        return;
    state = &gShadowSaveData.mons[shadowId];
    state->personality = GetMonData(mon, MON_DATA_PERSONALITY);
    state->heart = gShadowPokemonInfo[shadowId].heartMax;
    state->flags = (state->flags | SHADOW_FLAG_SNAGGED | SHADOW_FLAG_SEEN) & ~(SHADOW_FLAG_PURIFIED | SHADOW_FLAG_REVERSE);
    state->steps = 0;
}

// --- the current battle's Shadow Pokémon (the opponents')

static EWRAM_DATA struct { u32 personality; u16 shadowId; } sBattleShadowIds[PARTY_SIZE * 2] = {0};

void ClearBattleShadowIds(void)
{
    memset(sBattleShadowIds, 0, sizeof(sBattleShadowIds));
}

void SetBattleShadowId(u32 personality, u32 shadowId)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sBattleShadowIds); i++)
    {
        if (sBattleShadowIds[i].shadowId == SHADOW_NONE || sBattleShadowIds[i].personality == personality)
        {
            sBattleShadowIds[i].personality = personality;
            sBattleShadowIds[i].shadowId = shadowId;
            if (shadowId < SHADOW_ID_MAX + 1)
                gShadowSaveData.mons[shadowId].flags |= SHADOW_FLAG_SEEN;
            return;
        }
    }
}

u32 GetBattleShadowId(u32 personality)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sBattleShadowIds); i++)
    {
        if (sBattleShadowIds[i].shadowId != SHADOW_NONE && sBattleShadowIds[i].personality == personality)
            return sBattleShadowIds[i].shadowId;
    }
    return SHADOW_NONE;
}

u32 GetShadowHeartBars(u32 shadowId)
{
    u32 max = gShadowPokemonInfo[shadowId].heartMax, heart = gShadowSaveData.mons[shadowId].heart;

    if (max == 0 || heart == 0)
        return 0;
    if (heart >= max)
        return 5;
    return (heart * 5 + max - 1) / max;   // a bar is a fifth; a bar partly left counts
}
