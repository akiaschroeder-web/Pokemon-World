// Pokémon World: later Unova's (Pokémon Black 2's) story state (include/unova2_save.h).
#include "global.h"
#include "save.h"
#include "unova2_save.h"
#include "constants/flags.h"
#include "constants/vars.h"

EWRAM_DATA struct Unova2Save gUnova2Save = {0};

STATIC_ASSERT(sizeof(struct Unova2Save) <= SECTOR_DATA_SIZE, Unova2SaveFitsItsSector);

// a new game, or a save from before this sector: nothing of Black 2's done yet
void Unova2Save_Loaded(bool32 ok)
{
    if (!ok || gUnova2Save.magic != UNOVA2_SAVE_MAGIC)
    {
        memset(&gUnova2Save, 0, sizeof(gUnova2Save));
        gUnova2Save.magic = UNOVA2_SAVE_MAGIC;
    }
}

u8 *GetUnova2FlagPointer(u16 id)
{
    if (id >= FLAG_UNOVA2_START && id < FLAG_UNOVA2_TRAINERS_START)
        return &gUnova2Save.flags[(id - FLAG_UNOVA2_START) / 8];
    if (id >= FLAG_UNOVA2_TRAINERS_START && id <= FLAG_UNOVA2_END)
        return &gUnova2Save.trainerFlags[(id - FLAG_UNOVA2_TRAINERS_START) / 8];
    return NULL;
}

u16 *GetUnova2VarPointer(u16 id)
{
    if (id >= VAR_UNOVA2_START && id <= VAR_UNOVA2_END)
        return &gUnova2Save.vars[id - VAR_UNOVA2_START];
    return NULL;
}
