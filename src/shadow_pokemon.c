// Pokémon World: Shadow Pokémon, with Pokémon XD's rules. See include/shadow_pokemon.h.
#include "global.h"
#include "pw_frontier.h"
#include "constants/abilities.h"
#include "battle.h"
#include "battle_controllers.h"
#include "battle_util.h"
#include "item.h"
#include "malloc.h"
#include "pokemon.h"
#include "random.h"
#include "shadow_pokemon.h"
#include "pokemon_storage_system.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"

#include "data/shadow_pokemon.h"

struct ShadowSaveData gShadowSaveData;

STATIC_ASSERT(sizeof(struct ShadowSaveData) <= 3968, ShadowSaveDataFitsInASector);

void ClearShadowSaveData(void)
{
    memset(&gShadowSaveData, 0, sizeof(gShadowSaveData));
    gShadowSaveData.magic = SHADOW_SAVE_MAGIC;
    PsychoArmor_Loaded();
}

// "SHD2": the layout before Exp. was banked (no bankedExp, room for 320)
#define SHADOW_SAVE_MAGIC_2 0x53484432
struct ShadowStateV2 { u32 personality; u16 heart; u16 heartMax; u8 flags; u8 steps; u16 preset; };

static void ConvertShadowSaveDataV2(void)
{
    const struct ShadowStateV2 *old;
    void *copy = Alloc(sizeof(gShadowSaveData));
    u32 i, n = 0;

    if (copy == NULL)
    {
        ClearShadowSaveData();
        return;
    }
    memcpy(copy, &gShadowSaveData, sizeof(gShadowSaveData));
    old = (const struct ShadowStateV2 *)((const u8 *)copy + sizeof(u32));
    ClearShadowSaveData();
    for (i = 0; i < 320 && (i + 1) * sizeof(*old) + sizeof(u32) <= sizeof(gShadowSaveData) && n < SHADOW_STATE_COUNT; i++)
    {
        if (!(old[i].flags & SHADOW_FLAG_USED))
            continue;
        gShadowSaveData.mons[n].personality = old[i].personality;
        gShadowSaveData.mons[n].heart = old[i].heart;
        gShadowSaveData.mons[n].heartMax = old[i].heartMax;
        gShadowSaveData.mons[n].flags = old[i].flags;
        gShadowSaveData.mons[n].steps = old[i].steps;
        gShadowSaveData.mons[n].preset = old[i].preset;
        n++;
    }
    Free(copy);
}

void ShadowSaveData_Loaded(bool32 ok)
{
    // a save from before Shadow Pokémon (no Shadow sector), or an older layout of it
    if (ok && gShadowSaveData.magic == SHADOW_SAVE_MAGIC_2)
        ConvertShadowSaveDataV2();
    else if (!ok || gShadowSaveData.magic != SHADOW_SAVE_MAGIC)
        ClearShadowSaveData();
    PsychoArmor_Loaded();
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
    state->bankedExp = 0;
    return TRUE;
}

// --- the current battle's Shadow Pokémon (the opponents')

static EWRAM_DATA struct { u32 personality; u16 heartMax; u16 preset; } sBattleShadow[PARTY_SIZE * 2] = {0};

static EWRAM_DATA u8 sSnagAim[MAX_BATTLERS_COUNT] = {0};   // the opponent (+ 1) each of the player's battlers throws at

void ClearBattleShadowInfo(void)
{
    memset(sBattleShadow, 0, sizeof(sBattleShadow));
    memset(sSnagAim, 0, sizeof(sSnagAim));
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

u32 GetMonShadowHeart(struct Pokemon *mon, u32 *heartMax)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);

    if (state == NULL || state->heartMax == 0)
    {
        *heartMax = 1;
        return 1;
    }
    *heartMax = state->heartMax;
    return min(state->heart, state->heartMax);
}

bool32 IsMonHeartReadyToOpen(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);

    return state != NULL && state->heartMax != 0 && state->heart == 0;
}

// --- Exp. and purification

bool32 BankShadowMonExp(struct Pokemon *mon, u32 exp)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    u32 level;

    if (state == NULL)
        return FALSE;
    level = GetMonEvolutionLevel(mon);
    state->bankedExp = min((u64)state->bankedExp + exp, 0x7FFFFFFF);
    return GetMonEvolutionLevel(mon) > level;
}

u32 GetMonEvolutionLevel(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    u32 level = GetMonData(mon, MON_DATA_LEVEL);
    u64 exp;

    if (state == NULL || state->bankedExp == 0)
        return level;
    exp = (u64)GetMonData(mon, MON_DATA_EXP) + state->bankedExp;
    while (level < MAX_LEVEL && exp >= gExperienceTables[gSpeciesInfo[GetMonData(mon, MON_DATA_SPECIES)].growthRate][level + 1])
        level++;
    return level;
}

void SplitShadowMon(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box), *own;
    u32 personality = GetMonData(mon, MON_DATA_PERSONALITY), i;

    if (state == NULL)
        return;
    for (i = 0, own = NULL; own == NULL && i < SHADOW_STATE_COUNT; i++)
    {
        if (!(gShadowSaveData.mons[i].flags & SHADOW_FLAG_USED))
            own = &gShadowSaveData.mons[i];
    }
    if (own == NULL)
        return;
    *own = *state;
    do
        personality += NUM_NATURES << 8;    // (the same nature)
    while (FindShadowState(personality) != NULL);
    own->personality = personality;
    UpdateMonPersonality(&mon->box, personality);
}

// A generic Shadow Pokémon's Shadow moves become the newest moves it would know by now
static u32 GetLevelUpMoveNotKnown(struct Pokemon *mon, const u16 *taken, u32 nTaken)
{
    const struct LevelUpMove *learnset = GetSpeciesLevelUpLearnset(GetMonData(mon, MON_DATA_SPECIES));
    u32 level = GetMonData(mon, MON_DATA_LEVEL), i, j, best = MOVE_NONE;

    for (i = 0; learnset[i].move != LEVEL_UP_MOVE_END; i++)
    {
        bool32 known = FALSE;
        if (learnset[i].level > level)
            break;
        for (j = 0; j < MAX_MON_MOVES; j++)
            known |= GetMonData(mon, MON_DATA_MOVE1 + j) == learnset[i].move;
        for (j = 0; j < nTaken; j++)
            known |= taken[j] == learnset[i].move;
        if (!known)
            best = learnset[i].move;   // (the latest one learnt wins)
    }
    return best;
}

void PurifyShadowMon(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    u32 isShadow = FALSE, preset = state != NULL ? state->preset : SHADOW_GENERIC, i, nTaken = 0;
    u16 taken[MAX_MON_MOVES];
    bool32 isXD = preset != SHADOW_GENERIC && preset != SHADOW_NONE && preset < SHADOW_POKEMON_COUNT;

    if (!IsMonShadow(mon))
        return;

    // its moves
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 move = GetMonData(mon, MON_DATA_MOVE1 + i), newMove;
        if (!IsShadowMove(move))
            continue;
        newMove = isXD ? gShadowPokemonInfo[preset].purifiedMoves[i] : MOVE_NONE;
        if (newMove == MOVE_NONE || IsShadowMove(newMove))
            newMove = GetLevelUpMoveNotKnown(mon, taken, nTaken);
        taken[nTaken++] = newMove;
        SetMonMoveSlot(mon, newMove, i);
    }
    SetMonData(mon, MON_DATA_IS_SHADOW, &isShadow);
    {
        u32 ribbon = TRUE;   // like XD: the National Ribbon, for a Pokémon that was purified
        SetMonData(mon, MON_DATA_NATIONAL_RIBBON, &ribbon);
    }

    // the Exp. it earned meanwhile, all at once
    if (state != NULL)
    {
        u32 species = GetMonData(mon, MON_DATA_SPECIES);
        u32 exp = GetMonData(mon, MON_DATA_EXP);
        u32 maxExp = gExperienceTables[gSpeciesInfo[species].growthRate][MAX_LEVEL];

        exp = min((u64)exp + state->bankedExp, maxExp);
        SetMonData(mon, MON_DATA_EXP, &exp);
        CalculateMonStats(mon);
        memset(state, 0, sizeof(*state));   // its entry is free again
    }
}

// --- snagging

static bool32 CanSnagBattler(u32 battler)
{
    return battler < gBattlersCount && !IsOnPlayerSide(battler) && IsBattlerAlive(battler)
        && IsMonShadow(GetBattlerMon(battler))
        && !IsMonShadowBurst(GetBattlerMon(battler));   // (not one that Shadow Burst)
}

// the next one that can be snagged after `battler` (itself, if it's the only one); MAX_BATTLERS_COUNT: the first
u32 GetNextSnagTarget(u32 battler)
{
    u32 i, position = battler == MAX_BATTLERS_COUNT ? B_POSITION_OPPONENT_LEFT : GetBattlerPosition(battler) + 2;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return MAX_BATTLERS_COUNT;
    for (i = 0; i < MAX_POSITION_COUNT; i += 2, position += 2)
    {
        if (position >= MAX_POSITION_COUNT)
            position = B_POSITION_OPPONENT_LEFT;
        if (CanSnagBattler(GetBattlerAtPosition(position)))
            return GetBattlerAtPosition(position);
    }
    return MAX_BATTLERS_COUNT;
}

void SetSnagTarget(u32 thrower, u32 battler)
{
    sSnagAim[thrower] = battler == MAX_BATTLERS_COUNT ? 0 : battler + 1;
}

u32 GetSnagTargetBattler(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return MAX_BATTLERS_COUNT;
    if (gBattlerAttacker < MAX_BATTLERS_COUNT && sSnagAim[gBattlerAttacker] != 0
     && CanSnagBattler(sSnagAim[gBattlerAttacker] - 1))
        return sSnagAim[gBattlerAttacker] - 1;
    return GetNextSnagTarget(MAX_BATTLERS_COUNT);
}

bool32 CanSnagInBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        && !(gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_FRONTIER))
        && !PW_FrontierNoSnag()
        && CheckBagHasItem(ITEM_SNAG_ARM, 1)
        && GetSnagTargetBattler() != MAX_BATTLERS_COUNT;
}

// --- opening the heart gauge (XD's table: Bulbapedia, "Heart Gauge"), by nature, in nature order
static const u16 sHeartOpening[NUM_NATURES][HEART_EVENT_COUNT] =
{
    //            battle call walk  joy excite vivid
    [NATURE_HARDY]   = {110, 300, 100,  90, 180, 270},
    [NATURE_LONELY]  = { 70, 330, 100, 130, 260, 390},
    [NATURE_BRAVE]   = {130, 270,  90,  80, 160, 240},
    [NATURE_ADAMANT] = {110, 270, 110,  80, 160, 240},
    [NATURE_NAUGHTY] = {120, 270, 110,  70, 140, 210},
    [NATURE_BOLD]    = {110, 270,  90, 100, 200, 300},
    [NATURE_DOCILE]  = {100, 360,  80, 120, 240, 360},
    [NATURE_RELAXED] = { 90, 270, 110, 100, 200, 300},
    [NATURE_IMPISH]  = {120, 300, 100,  80, 160, 240},
    [NATURE_LAX]     = {100, 270,  90, 110, 220, 330},
    [NATURE_TIMID]   = { 70, 330, 110, 120, 240, 360},
    [NATURE_HASTY]   = {130, 300,  70, 100, 200, 300},
    [NATURE_SERIOUS] = {100, 330, 110,  90, 180, 270},
    [NATURE_JOLLY]   = {120, 300,  90,  90, 180, 270},
    [NATURE_NAIVE]   = {100, 300, 120,  80, 160, 240},
    [NATURE_MODEST]  = { 70, 300, 120, 110, 220, 330},
    [NATURE_MILD]    = { 80, 270, 100, 120, 240, 360},
    [NATURE_QUIET]   = {100, 300, 100, 100, 200, 300},
    [NATURE_BASHFUL] = { 80, 300,  90, 130, 260, 390},
    [NATURE_RASH]    = { 90, 300,  90, 120, 240, 360},
    [NATURE_CALM]    = { 80, 300, 110, 110, 220, 330},
    [NATURE_GENTLE]  = { 70, 300, 130, 100, 200, 300},
    [NATURE_SASSY]   = {130, 240, 100,  70, 140, 210},
    [NATURE_CAREFUL] = { 90, 300, 100, 110, 220, 330},
    [NATURE_QUIRKY]  = {130, 270,  80,  90, 180, 270},
};

bool32 IsXDShadowLugia(struct BoxPokemon *boxMon)
{
    struct ShadowState *state = GetBoxMonShadowState(boxMon);
    return state != NULL && state->preset == SHADOW_XD_LUGIA;
}

void OpenShadowHeart(struct Pokemon *mon, enum HeartEvent event)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    u32 nature, amount;

    if (state == NULL || event >= HEART_EVENT_COUNT || IsXDShadowLugia(&mon->box))
        return;
    nature = GetNatureFromPersonality(GetMonData(mon, MON_DATA_PERSONALITY));
    amount = sHeartOpening[nature < NUM_NATURES ? nature : NATURE_HARDY][event];
    state->heart = state->heart > amount ? state->heart - amount : 0;
}

void ShadowPokemon_OnStep(void)
{
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        struct ShadowState *state;

        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || !IsMonShadow(mon))
            continue;
        state = GetBoxMonShadowState(&mon->box);
        if (state == NULL)
            continue;
        if (++state->steps == 0)   // (each one's own count, out of 256)
            OpenShadowHeart(mon, HEART_EVENT_WALK);
    }
}

void ShadowPokemon_AfterBattle(void)
{
    u32 i;

    EndShadowBursts();   // (they weren't really Shadow Pokémon)

    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_RECORDED | BATTLE_TYPE_FRONTIER))
        return;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (gBattleStruct->partyState[B_TRAINER_PLAYER][i].sentOut && IsMonShadow(&gPlayerParty[i]))
            OpenShadowHeart(&gPlayerParty[i], HEART_EVENT_BATTLE);
    }
}

// --- XD's Shadow Lugia's own sprites (DestvoL's GBA-style Shadow Lugia, from DeviantArt; cleaned up, with a
// shiny palette of our own: crimson where it's purple, gold eyes, like Lugia's shiny turns blue to red), for
// as long as it's a Shadow Pokémon: the player's (by its heart gauge) or an opponent's in this battle
static const u32 sShadowLugiaFrontPic[] = INCGFX_U32("graphics/pokemon/lugia/shadow/anim_front.png", ".4bpp.smol");
static const u32 sShadowLugiaBackPic[] = INCGFX_U32("graphics/pokemon/lugia/shadow/back.png", ".4bpp.smol");
static const u16 sShadowLugiaPalette[] = INCGFX_U16("graphics/pokemon/lugia/shadow/normal.pal", ".gbapal");
static const u16 sShadowLugiaShinyPalette[] = INCGFX_U16("graphics/pokemon/lugia/shadow/shiny.pal", ".gbapal");
static const u8 sShadowLugiaIcon[] = INCGFX_U8("graphics/pokemon/lugia/shadow/icon.png", ".4bpp");   // (icon palette 0, like Lugia's)

bool32 IsShadowLugiaLook(u32 species, u32 personality)
{
    struct ShadowState *state;
    u32 heartMax, preset;

    if (species != SPECIES_LUGIA)
        return FALSE;
    if (IsPersonalityShadowBurst(personality))   // a Lugia that Shadow Burst
        return TRUE;
    state = FindShadowState(personality);
    if (state != NULL)
        return state->preset == SHADOW_XD_LUGIA && !(state->flags & SHADOW_FLAG_PURIFIED);
    return GetBattleShadowInfo(personality, &heartMax, &preset) && preset == SHADOW_XD_LUGIA;
}

const u32 *GetShadowLugiaPic(bool32 isFrontPic)
{
    return isFrontPic ? sShadowLugiaFrontPic : sShadowLugiaBackPic;
}

const u16 *GetShadowLugiaPalette(bool32 isShiny)
{
    return isShiny ? sShadowLugiaShinyPalette : sShadowLugiaPalette;
}

static const u16 sShadowLugiaFollowerPalette[] = INCGFX_U16("graphics/pokemon/lugia/shadow/overworld_normal.pal", ".gbapal");
static const u16 sShadowLugiaFollowerShinyPalette[] = INCGFX_U16("graphics/pokemon/lugia/shadow/overworld_shiny.pal", ".gbapal");

const u16 *GetShadowLugiaFollowerPalette(bool32 isShiny)
{
    return isShiny ? sShadowLugiaFollowerShinyPalette : sShadowLugiaFollowerPalette;
}

const u8 *GetShadowLugiaIcon(void)
{
    return sShadowLugiaIcon;
}

// --- A Shadow Pokémon Mewtwo (the player's, by its heart gauge, or an opponent's in this battle) looks like the
// matching Shadow form, the owner's Shadow Mewtwo art (src/data/pokemon/species_info/gen_1_families.h)
static const u16 sShadowLookSpecies[][2] =
{
    {SPECIES_MEWTWO,                SPECIES_MEWTWO_SHADOW},
    {SPECIES_MEWTWO_MEGA_X,         SPECIES_MEWTWO_SHADOW_MEGA_X},
    {SPECIES_MEWTWO_MEGA_Y,         SPECIES_MEWTWO_SHADOW_MEGA_Y},
    {SPECIES_MEWTWO_ARMORED,        SPECIES_MEWTWO_ARMORED_SHADOW},
    {SPECIES_MEWTWO_ARMORED_MEGA_X, SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_X},
    {SPECIES_MEWTWO_ARMORED_MEGA_Y, SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_Y},
};

u32 GetShadowLookSpecies(u32 species, u32 personality)
{
    struct ShadowState *state;
    u32 i, heartMax, preset;

    for (i = 0; i < ARRAY_COUNT(sShadowLookSpecies); i++)
    {
        if (sShadowLookSpecies[i][0] != species)
            continue;
        if (IsPersonalityShadowBurst(personality))
            return sShadowLookSpecies[i][1];
        state = FindShadowState(personality);
        if (state != NULL)
            return (state->flags & SHADOW_FLAG_PURIFIED) ? species : sShadowLookSpecies[i][1];
        return GetBattleShadowInfo(personality, &heartMax, &preset) ? sShadowLookSpecies[i][1] : species;
    }
    return species;
}

bool32 IsShadowAttack(u32 move)
{
    return IsShadowMove(move) || move == MOVE_HEARTLESS_CATACLYSM
        || move == MOVE_MAX_SHADOW || move == MOVE_BIRTH_OF_SHADOW;
}

// Shadow Mewtwo's forms (the Shadow Heart's): treated as Shadow Pokémon in battle (wisps, Shadow damage, Shadow
// Sky) though their hearts aren't closed (no gauge, no purifying)
bool32 IsShadowFormSpecies(u32 species)
{
    switch (species)
    {
    case SPECIES_MEWTWO_SHADOW:
    case SPECIES_MEWTWO_SHADOW_MEGA_X:
    case SPECIES_MEWTWO_SHADOW_MEGA_Y:
    case SPECIES_MEWTWO_ARMORED_SHADOW:
    case SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_X:
    case SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_Y:
        return TRUE;
    }
    return FALSE;
}

// Shadow Armored Mewtwo: its Psycho Armor ability works as Shadow Aura too
bool32 IsShadowArmoredSpecies(u32 species)
{
    return species == SPECIES_MEWTWO_ARMORED_SHADOW || species == SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_X
        || species == SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_Y;
}

bool32 HasShadowAura(u32 ability, u32 species)
{
    return ability == ABILITY_SHADOW_AURA || (ability == ABILITY_PSYCHO_ARMOR && IsShadowArmoredSpecies(species));
}

// After a Mewtwo changes form: in a Shadow form it knows Shadow Psystrike in place of Psystrike, and back
void SyncShadowFormMoves(struct BoxPokemon *boxMon)
{
    bool32 shadow = IsShadowFormSpecies(GetBoxMonData(boxMon, MON_DATA_SPECIES));
    u32 i, from = shadow ? MOVE_PSYSTRIKE : MOVE_SHADOW_PSYSTRIKE, to = shadow ? MOVE_SHADOW_PSYSTRIKE : MOVE_PSYSTRIKE;

    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (GetBoxMonData(boxMon, MON_DATA_MOVE1 + i) == from)
            SetBoxMonData(boxMon, MON_DATA_MOVE1 + i, &to);
    }
}

u32 GetShadowiumZMove(u32 move)
{
    if (IsShadowMove(move) && GetMoveCategory(move) != DAMAGE_CATEGORY_STATUS)
        return MOVE_HEARTLESS_CATACLYSM;
    return MOVE_NONE;
}

// --- the Shadowium Z's Shadow Burst
static EWRAM_DATA struct
{
    struct Pokemon *mon;
    u32 personality;
    u16 moves[MAX_MON_MOVES];
    u8 pp[MAX_MON_MOVES];
    u8 ppBonuses;
} sShadowBurst[PARTY_SIZE * 2] = {0};

bool32 IsPersonalityShadowBurst(u32 personality)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sShadowBurst); i++)
    {
        if (sShadowBurst[i].mon != NULL && sShadowBurst[i].personality == personality)
            return TRUE;
    }
    return FALSE;
}

bool32 IsMonShadowBurst(struct Pokemon *mon)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sShadowBurst); i++)
    {
        if (sShadowBurst[i].mon == mon)
            return TRUE;
    }
    return FALSE;
}

bool32 CanShadowBurst(u32 battler)
{
    return !IsMonShadow(GetBattlerMon(battler))
        && !(gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_SAFARI));
}

// Battlers whose Shadow Burst animation hasn't finished: their wisps and Shadow healthbox wait for it
static u8 sShadowBurstPending;

bool32 IsShadowBurstPending(u32 battler)
{
    return (sShadowBurstPending >> battler) & 1;
}

void ShowShadowBurst(u32 battler)
{
    sShadowBurstPending &= ~(1u << battler);
}

void ShadowBurstBattler(u32 battler)
{
    struct Pokemon *mon = GetBattlerMon(battler);
    u32 i, slot;

    sShadowBurstPending |= 1u << battler;

    for (slot = 0; slot < ARRAY_COUNT(sShadowBurst) && sShadowBurst[slot].mon != NULL; slot++)
        ;
    if (slot == ARRAY_COUNT(sShadowBurst))
        return;
    sShadowBurst[slot].mon = mon;
    sShadowBurst[slot].personality = GetMonData(mon, MON_DATA_PERSONALITY);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        sShadowBurst[slot].moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
        sShadowBurst[slot].pp[i] = GetMonData(mon, MON_DATA_PP1 + i);
    }
    sShadowBurst[slot].ppBonuses = GetMonData(mon, MON_DATA_PP_BONUSES);

    // a Shadow Pokémon now, with the Shadow moves any Shadow Pokémon that isn't one of XD's gets
    MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE);
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        gBattleMons[battler].moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
        gBattleMons[battler].pp[i] = GetMonData(mon, MON_DATA_PP1 + i);
    }
    gBattleMons[battler].ppBonuses = GetMonData(mon, MON_DATA_PP_BONUSES);
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_LUGIA)   // it's Shadow Lugia now (its sprite too)
        gBattleMons[battler].ability = ABILITY_GALE_OF_DARKNESS;
}

static struct Pokemon *FindBattleMonByPersonality(u32 personality)
{
    u32 trainer, i;

    for (trainer = 0; trainer < MAX_BATTLE_TRAINERS; trainer++)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[trainer][i];
            if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && GetMonData(mon, MON_DATA_PERSONALITY) == personality)
                return mon;
        }
    }
    return NULL;
}

void EndShadowBursts(void)
{
    u32 i, j, isShadow = FALSE;

    sShadowBurstPending = 0;

    for (i = 0; i < ARRAY_COUNT(sShadowBurst); i++)
    {
        struct Pokemon *mon = sShadowBurst[i].mon;
        if (mon == NULL)
            continue;
        if (GetMonData(mon, MON_DATA_PERSONALITY) != sShadowBurst[i].personality)
            mon = FindBattleMonByPersonality(sShadowBurst[i].personality);   // (moved)
        if (mon != NULL)
        {
            SetMonData(mon, MON_DATA_IS_SHADOW, &isShadow);
            for (j = 0; j < MAX_MON_MOVES; j++)
            {
                SetMonData(mon, MON_DATA_MOVE1 + j, &sShadowBurst[i].moves[j]);
                SetMonData(mon, MON_DATA_PP1 + j, &sShadowBurst[i].pp[j]);
            }
            SetMonData(mon, MON_DATA_PP_BONUSES, &sShadowBurst[i].ppBonuses);
        }
    }
    memset(sShadowBurst, 0, sizeof(sShadowBurst));

    // the safety net: a Shadow Pokémon of the player's always has a heart gauge on record; one without
    // is one that burst (and somehow wasn't put back)
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE && IsMonShadow(mon) && GetBoxMonShadowState(&mon->box) == NULL)
            SetMonData(mon, MON_DATA_IS_SHADOW, &isShadow);
    }
}

// What a Pokémon's moves would be if it burst now (for the move menu, before it does)
void GetShadowBurstMoves(u32 battler, u16 *moves)
{
    struct Pokemon *mon = AllocZeroed(sizeof(struct Pokemon));
    u32 i;

    if (mon == NULL)
    {
        for (i = 0; i < MAX_MON_MOVES; i++)
            moves[i] = gBattleMons[battler].moves[i];
        return;
    }
    *mon = *GetBattlerMon(battler);
    for (i = 0; i < MAX_MON_MOVES; i++)   // (its moves as they are in battle)
        SetMonData(mon, MON_DATA_MOVE1 + i, &gBattleMons[battler].moves[i]);
    GiveGenericShadowMoves(mon);
    for (i = 0; i < MAX_MON_MOVES; i++)
        moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
    Free(mon);
}

// A trainer's Pokémon that never Terastallizes or Dynamaxes is marked so with values no other Pokémon has
// (src/trainer_util.c, CanActivateGimmick's check): a snagged one mustn't keep them. Back to its own Tera Type
// and Dynamax Level 0.
void ClearTrainerMonMarks(struct BoxPokemon *mon)
{
    u32 data;

    if (GetBoxMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
        return;
    if (GetBoxMonData(mon, MON_DATA_TERA_TYPE) == TYPE_MYSTERY)
    {
        data = TYPE_NONE;
        SetBoxMonData(mon, MON_DATA_TERA_TYPE, &data);
    }
    if (GetBoxMonData(mon, MON_DATA_DYNAMAX_LEVEL) > MAX_DYNAMAX_LEVEL)
    {
        data = 0;
        SetBoxMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
    }
}

// on loading a game: those snagged before the marks were cleared
void ClearTrainerMonMarksInSave(void)
{
    u32 i, j;

    for (i = 0; i < PARTY_SIZE; i++)
        ClearTrainerMonMarks(&gParties[B_TRAINER_PLAYER][i].box);
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
            ClearTrainerMonMarks(&gPokemonStoragePtr->boxes[i][j]);
    }
}
