#ifndef GUARD_UNOVA2_SAVE_H
#define GUARD_UNOVA2_SAVE_H

// Pokémon World: later Unova's (Pokémon Black 2's) story state, in a save sector of its own (SECTOR_ID_UNOVA2):
// Black 2's flags (FLAG_UNOVA2_START on), its trainers' flags and its saved work variables (VAR_UNOVA2_START on).
// Black's own are in SaveBlock1 (unovaFlags); the two games' numbers are separate.

#define UNOVA2_SAVE_MAGIC 0x55325331   // "U2S1"

struct Unova2Save
{
    u32 magic;
    u8 flags[UNOVA2_FLAGS_COUNT / 8];
    u8 trainerFlags[UNOVA2_TRAINER_FLAGS_COUNT / 8];
    u16 vars[UNOVA2_VARS_COUNT];
};

extern struct Unova2Save gUnova2Save;

void Unova2Save_Loaded(bool32 ok);
u8 *GetUnova2FlagPointer(u16 id);
u16 *GetUnova2VarPointer(u16 id);

#endif // GUARD_UNOVA2_SAVE_H
