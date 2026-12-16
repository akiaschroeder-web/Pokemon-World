// Pokémon World: the extra save sector (include/pw_extra_save.h): Sinnoh's own flags.
#include "global.h"
#include "event_data.h"
#include "pokemon_world.h"
#include "pw_extra_save.h"
#include "constants/flags.h"
#include "constants/regions.h"
#include "constants/vars.h"

EWRAM_DATA struct PwExtraSave gPwExtraSave = {0};

#include "data/sinnoh_flag_moves.h"

void ClearPwExtraSave(void)
{
    memset(&gPwExtraSave, 0, sizeof(gPwExtraSave));
    gPwExtraSave.magic = PW_EXTRA_SAVE_MAGIC;
    gPwExtraSave.conversions = 0xFF;   // a new game has nothing to convert
}

u8 *GetPwExtraFlagPointer(u16 id)
{
    if (id >= FLAG_SINNOH_START && id < FLAG_SINNOH_START + FLAG_SINNOH_COUNT)
        return &gPwExtraSave.sinnohFlags[(id - FLAG_SINNOH_START) / 8];
    if (id >= FLAG_ALOLA_START && id < FLAG_ALOLA_START + FLAG_ALOLA_COUNT)
        return &gPwExtraSave.alolaFlags[(id - FLAG_ALOLA_START) / 8];
    if (id >= FLAG_PW_ITEMS_START && id < FLAG_PW_ITEMS_START + FLAG_PW_ITEMS_COUNT)
        return &gPwExtraSave.pwItemFlags[(id - FLAG_PW_ITEMS_START) / 8];
    if (id >= FLAG_KALOS_START && id < FLAG_KALOS_START + FLAG_KALOS_COUNT)
        return &gPwExtraSave.kalosFlags[(id - FLAG_KALOS_START) / 8];
    if (id >= FLAG_SHADOW_START && id < FLAG_SHADOW_START + FLAG_SHADOW_COUNT)
        return &gPwExtraSave.shadowFlags[(id - FLAG_SHADOW_START) / 8];
    if (id >= FLAG_STORY_START && id < FLAG_STORY_START + FLAG_STORY_COUNT)
        return &gPwExtraSave.storyFlags[(id - FLAG_STORY_START) / 8];
    return NULL;
}

u16 *GetPwStoryVarPointer(u16 id)
{
    return &gPwExtraSave.storyVars[id - VAR_PW_STORY_START];
}

static const u16 sSinnohVarMoves[][2] =
{
    {VAR_ELITE_4_STATE,            VAR_SN_ELITE_4_STATE},
    {VAR_MAUVILLE_GYM_STATE,       VAR_SN_MAUVILLE_GYM_STATE},
    {VAR_SLATEPORT_FAN_CLUB_STATE, VAR_SN_SLATEPORT_FAN_CLUB_STATE},
    {VAR_STARTER_MON,              VAR_SN_STARTER_MON},
};

// A save from before the split: if it has Sinnoh progress, Sinnoh's flags and vars come over from where they
// were (Hoenn's numbers). Hoenn's own are left as they are: what Sinnoh changed in them can't be told apart.
static void ConvertFromSharedFlags(void)
{
    u32 i;

    if (VarGet(VAR_SINNOH_STORY) == 0)
        return;
    for (i = 0; i < ARRAY_COUNT(sSinnohFlagMoves); i++)
    {
        if (FlagGet(sSinnohFlagMoves[i][0]))
            FlagSet(sSinnohFlagMoves[i][1]);
    }
    for (i = 0; i < ARRAY_COUNT(sSinnohVarMoves); i++)
        VarSet(sSinnohVarMoves[i][1], VarGet(sSinnohVarMoves[i][0]));
    // Sinnoh's Hall of Fame used to set Hoenn's game-clear flag; a Sinnoh starter's clear was Sinnoh's
    if (FlagGet(FLAG_SYS_GAME_CLEAR) && PW_GetStartRegion() == REGION_SINNOH)
        FlagSet(FLAG_SN_GAME_CLEAR);
}

// Every region's Hall of Fame used to set Hoenn's game-clear flag, and their own were never set. Where the save
// shows which region was won, that region's own flag is set now; Hoenn's stays as it is (it can't be told apart).
static void ConvertGameClearFlags(void)
{
    if (FlagGet(FLAG_HNS_IS_CHAMPION))
        FlagSet(FLAG_HNS_SYS_GAME_CLEAR);
}

void PwExtraSave_Loaded(bool32 ok)
{
    if (!ok || gPwExtraSave.magic != PW_EXTRA_SAVE_MAGIC)
    {
        ClearPwExtraSave();
        gPwExtraSave.conversions = 0;   // a save from before this sector: every conversion is due
        ConvertFromSharedFlags();
    }
    if (!(gPwExtraSave.conversions & PW_EXTRA_CONVERTED_GAME_CLEAR))
    {
        ConvertGameClearFlags();
        gPwExtraSave.conversions |= PW_EXTRA_CONVERTED_GAME_CLEAR;
    }
}
