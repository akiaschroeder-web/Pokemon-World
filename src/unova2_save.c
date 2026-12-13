// Pokémon World: later Unova's (Pokémon Black 2's) story state (include/unova2_save.h).
#include "global.h"
#include "save.h"
#include "unova2_save.h"
#include "constants/flags.h"
#include "constants/vars.h"

EWRAM_DATA struct Unova2Save gUnova2Save = {0};

EWRAM_DATA struct B2StarReel gB2StarReels[B2STAR_REELS] = {0};

STATIC_ASSERT(sizeof(struct Unova2Save) <= SECTOR_DATA_SIZE, Unova2SaveFitsItsSector);
STATIC_ASSERT(sizeof(struct B2StarReel) * 3 <= SECTOR_DATA_SIZE && B2STAR_REELS <= 3 * NUM_B2STAR_REEL_SECTORS, B2StarReelsFitTheirSectors);

// a sector of Pokéstar films (three to a sector): a save from before them has none
void B2StarReels_Loaded(u32 sector, bool32 ok)
{
    u32 i;
    for (i = sector * 3; i < sector * 3 + 3 && i < B2STAR_REELS; i++)
        if (!ok || gB2StarReels[i].magic != B2STAR_REEL_MAGIC)
            memset(&gB2StarReels[i], 0, sizeof(gB2StarReels[i]));
}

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
