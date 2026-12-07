#ifndef GUARD_SHADOW_POKEMON_H
#define GUARD_SHADOW_POKEMON_H

#include "constants/shadow_pokemon.h"

// Pokémon World: Shadow Pokémon, as in Pokémon XD: Gale of Darkness (src/shadow_pokemon.c).
//
// Every Shadow Pokémon has a Shadow ID (SHADOW_XD_*, include/constants/shadow_pokemon.h) with its
// species, level, heart gauge size and moves (gShadowPokemonInfo, from XD's data). A Pokémon is a
// Shadow Pokémon while its isShadow bit (MON_DATA_IS_SHADOW) is set. Once the player has it, the
// save's Shadow sector (SECTOR_ID_SHADOW) keeps its heart gauge and state by Shadow ID, with its
// personality value to find it by.

struct ShadowPokemonInfo
{
    u16 species;
    u8 level;
    u16 heartMax;
    u16 moves[MAX_MON_MOVES];
    u16 purifiedMoves[MAX_MON_MOVES];   // what each Shadow move becomes on purification
};

extern const struct ShadowPokemonInfo gShadowPokemonInfo[SHADOW_POKEMON_COUNT];

// The save's Shadow sector
#define SHADOW_FLAG_SNAGGED   (1 << 0)   // the player has it (or had it)
#define SHADOW_FLAG_PURIFIED  (1 << 1)
#define SHADOW_FLAG_REVERSE   (1 << 2)   // in Reverse Mode (lasts after battle, like XD)
#define SHADOW_FLAG_SEEN      (1 << 3)   // met in battle (for a Shadow Monitor)

struct ShadowState
{
    u32 personality;   // the snagged Pokémon's, to find it by
    u16 heart;         // the heart gauge: what's left (0: ready to purify)
    u8 flags;
    u8 steps;          // steps walked in the party since the gauge last opened (out of 256)
};

#define SHADOW_SAVE_MAGIC 0x53484457   // "SHDW"
struct ShadowSaveData
{
    u32 magic;
    struct ShadowState mons[SHADOW_ID_MAX + 1];
};

extern struct ShadowSaveData gShadowSaveData;

void ClearShadowSaveData(void);
void ShadowSaveData_Loaded(bool32 ok);   // after the save's Shadow sector was read (or wasn't there)

bool32 IsShadowMove(u32 move);
bool32 IsMonShadow(struct Pokemon *mon);
bool32 IsBoxMonShadow(struct BoxPokemon *boxMon);
u32 GetBoxMonShadowId(struct BoxPokemon *boxMon);   // SHADOW_NONE if it isn't one the player has
struct ShadowState *GetBoxMonShadowState(struct BoxPokemon *boxMon);

// Makes `mon` the Shadow Pokémon `shadowId` (XD's moves unless keepMoves).
void MakeMonShadow(struct Pokemon *mon, u32 shadowId, bool32 keepMoves);
// A new Shadow Pokémon from XD's table (species, level and moves).
void CreateShadowMon(struct Pokemon *mon, u32 shadowId, struct OriginalTrainerId trainerId);
// The player now has it (snagged, or given): its heart gauge starts full.
void RegisterPlayerShadowMon(struct Pokemon *mon, u32 shadowId);

// Opponents' Shadow Pokémon in the current battle, by personality (so a snag knows which one it is)
void ClearBattleShadowIds(void);
void SetBattleShadowId(u32 personality, u32 shadowId);
u32 GetBattleShadowId(u32 personality);

// The heart gauge: 0-5 bars filled (5: closed, 0: ready to purify), like XD's
u32 GetShadowHeartBars(u32 shadowId);

#endif // GUARD_SHADOW_POKEMON_H
