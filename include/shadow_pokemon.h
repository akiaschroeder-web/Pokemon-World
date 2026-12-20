#ifndef GUARD_SHADOW_POKEMON_H
#define GUARD_SHADOW_POKEMON_H
#include "psycho_armor.h"

#include "constants/shadow_pokemon.h"

// Pokémon World: Shadow Pokémon, with Pokémon XD: Gale of Darkness's rules (src/shadow_pokemon.c).
//
// Any Pokémon can be a Shadow Pokémon: it is one while its isShadow bit (MON_DATA_IS_SHADOW) is set.
// Its heart gauge is the size XD gives it (XD's own Shadow Pokémon, the SHADOW_XD_* presets in
// gShadowPokemonInfo) or one worked out from its level (GetDefaultShadowHeartMax). Once the player
// has it, the save's Shadow sector (SECTOR_ID_SHADOW) keeps its heart gauge and state, found by the
// Pokémon's personality value.
//
// Trainers' parties: "Shadow: Yes" (any Pokémon; XD-style Shadow moves if the party gives it no
// moves), "Shadow: XD Teddiursa" (one of XD's, with XD's moves and heart gauge), and optionally
// "Heart Gauge: 5000".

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
#define SHADOW_FLAG_USED      (1 << 0)   // this entry is a Pokémon of the player's
#define SHADOW_FLAG_PURIFIED  (1 << 1)
#define SHADOW_FLAG_REVERSE   (1 << 2)   // in Reverse Mode (lasts after battle, like XD)

struct ShadowState
{
    u32 personality;   // the Pokémon's, to find it by
    u16 heart;         // the heart gauge: what's left (0: ready to purify)
    u16 heartMax;
    u8 flags;
    u8 steps;          // steps walked in the party since the gauge last opened (out of 256)
    u16 preset;        // SHADOW_XD_* if it's one of XD's (for its purified moves), else SHADOW_GENERIC
    u32 bankedExp;     // Exp. it earned while a Shadow Pokémon, given to it when it's purified (like XD)
};

#define SHADOW_STATE_COUNT 240             // Shadow Pokémon the player can have at once (XD has 83)
#define SHADOW_SAVE_MAGIC 0x53484433       // "SHD3" ("SHD2", without bankedExp, is converted on loading)
struct ShadowSaveData
{
    u32 magic;
    struct ShadowState mons[SHADOW_STATE_COUNT];
    struct PsychoArmor psychoArmor;   // Pokémon World: the Psycho Armor's slots (include/psycho_armor.h)
};

extern struct ShadowSaveData gShadowSaveData;

void ClearShadowSaveData(void);
void ShadowSaveData_Loaded(bool32 ok);   // after the save's Shadow sector was read (or wasn't there)

bool32 IsShadowMove(u32 move);
bool32 IsShadowAttack(u32 move);   // a Shadow move or Heartless Cataclysm (Shadow damage: x2, x0.5 on Shadow Pokémon)
bool32 IsMonShadow(struct Pokemon *mon);
bool32 IsShadowFormSpecies(u32 species);       // Shadow Mewtwo's forms: Shadow in battle (src/shadow_pokemon.c)
bool32 IsShadowArmoredSpecies(u32 species);    // Shadow Armored Mewtwo: Psycho Armor works as Shadow Aura too
bool32 HasShadowAura(u32 ability, u32 species);
void SyncShadowFormMoves(struct BoxPokemon *boxMon);   // Psystrike <-> Shadow Psystrike after a form change
bool32 IsBoxMonShadow(struct BoxPokemon *boxMon);
struct ShadowState *GetBoxMonShadowState(struct BoxPokemon *boxMon);   // NULL: not one of the player's
u32 GetDefaultShadowHeartMax(u32 species, u32 level);

// Makes `mon` a Shadow Pokémon. preset: SHADOW_XD_* (XD's moves) or SHADOW_GENERIC (XD-style Shadow
// moves for its level, unless keepMoves). heartMax 0: the preset's or GetDefaultShadowHeartMax's.
// Returns the heart gauge's size.
u32 MakeMonShadow(struct Pokemon *mon, u32 preset, u32 heartMax, bool32 keepMoves);
// One of XD's Shadow Pokémon, new (species, level and moves from XD)
void CreateXDShadowMon(struct Pokemon *mon, u32 preset, struct OriginalTrainerId trainerId);
// The player now has it (snagged, or given): its heart gauge starts full. FALSE: no room.
bool32 RegisterPlayerShadowMon(struct Pokemon *mon, u32 heartMax, u32 preset);

// The opponents' Shadow Pokémon in the current battle, by personality (for snagging)
void ClearBattleShadowInfo(void);
void SetBattleShadowInfo(u32 personality, u32 heartMax, u32 preset);
bool32 GetBattleShadowInfo(u32 personality, u32 *heartMax, u32 *preset);

// The heart gauge: 0-5 bars filled (5: closed, 0: ready to purify), like XD's
u32 GetShadowHeartBars(const struct ShadowState *state);
// What's left of its heart gauge, and its size (an opponent's, or one not registered: full)
u32 GetMonShadowHeart(struct Pokemon *mon, u32 *heartMax);
bool32 IsMonHeartReadyToOpen(struct Pokemon *mon);   // its gauge is empty: it can be purified

// Opening the heart gauge, by XD's table (by its nature): once in each battle it takes part in, every 256
// steps it walks in the party, calling to it, Scents. XD's Shadow Lugia's only opens in the Purify Chamber.
enum HeartEvent
{
    HEART_EVENT_BATTLE,
    HEART_EVENT_CALL,
    HEART_EVENT_WALK,
    HEART_EVENT_SCENT_JOY,
    HEART_EVENT_SCENT_EXCITE,
    HEART_EVENT_SCENT_VIVID,
    HEART_EVENT_COUNT,
};
void OpenShadowHeart(struct Pokemon *mon, enum HeartEvent event);
void ShadowPokemon_OnStep(void);                 // every step: the party's Shadow Pokémon's own step counts
void ShadowPokemon_AfterBattle(void);            // the ones that took part in the battle
bool32 IsXDShadowLugia(struct BoxPokemon *boxMon);

// The Shadowium Z's Shadow Burst: a Pokémon that isn't one becomes a Shadow Pokémon for the rest of the
// battle (with the Shadow moves a non-XD Shadow Pokémon gets), and everything's put back after it.
bool32 CanShadowBurst(u32 battler);
void ShadowBurstBattler(u32 battler);
bool32 IsMonShadowBurst(struct Pokemon *mon);
bool32 IsShadowBurstPending(u32 battler);   // its burst animation is still playing (no wisps yet)
void ShowShadowBurst(u32 battler);          // the animation is over
bool32 IsPersonalityShadowBurst(u32 personality);
void EndShadowBursts(void);
void GetShadowBurstMoves(u32 battler, u16 *moves);   // its moves after a burst (MAX_MON_MOVES)
u32 GetShadowiumZMove(u32 move);   // Heartless Cataclysm, from a damaging Shadow move

// XD's Shadow Lugia has sprites of its own while it's a Shadow Pokémon (by species and personality)
bool32 IsShadowLugiaLook(u32 species, u32 personality);
const u32 *GetShadowLugiaPic(bool32 isFrontPic);
const u16 *GetShadowLugiaPalette(bool32 isShiny);
const u8 *GetShadowLugiaIcon(void);
#define TAG_SHADOW_LUGIA_FOLLOWER 0x5A50   // (+1 shiny)
const u16 *GetShadowLugiaFollowerPalette(bool32 isShiny);   // for Lugia's own overworld (follower) sprite

// A Shadow Pokémon Mewtwo looks like the matching Shadow form (SPECIES_MEWTWO_SHADOW, ...: the same species, with
// the Shadow Heart): the species to draw it as, or `species` itself
u32 GetShadowLookSpecies(u32 species, u32 personality);

// Exp.: a Shadow Pokémon doesn't gain any; it's kept, and given to it when it's purified
// TRUE if that would have raised its level, when it can evolve
bool32 BankShadowMonExp(struct Pokemon *mon, u32 exp);
// The level it'd have with that Exp.: the one its evolution goes by
u32 GetMonEvolutionLevel(struct Pokemon *mon);
// Shedinja, left behind by a Shadow Nincada, gets a heart gauge of its own
void SplitShadowMon(struct Pokemon *mon);
// It's no longer a Shadow Pokémon: its Shadow moves become ordinary ones, it gets its banked Exp. and the
// National Ribbon
void PurifyShadowMon(struct Pokemon *mon);

// Snagging (the Snag Arm): the opponents' Shadow Pokémon in a trainer battle can be caught with Poké Balls
u32 GetSnagTargetBattler(void);   // an opponent out that's a Shadow Pokémon, or MAX_BATTLERS_COUNT
u32 GetNextSnagTarget(u32 battler);   // the one after it (with two out, the player picks)
void SetSnagTarget(u32 thrower, u32 battler);
void ClearTrainerMonMarks(struct BoxPokemon *mon);   // ("never Terastallizes / Dynamaxes")
void ClearTrainerMonMarksInSave(void);
bool32 CanSnagInBattle(void);     // a trainer battle, the player has the Snag Arm, and there's one to snag

// Reverse Mode (XD): only the player's Shadow Pokémon. After it uses a move it may go into Reverse Mode
// (more likely the more its heart is open; never with the gauge full), then it hurts itself by 1/16 of its
// HP each turn until it's called to, given a Scent or faints. It lasts after battle.
bool32 IsMonInReverseMode(struct Pokemon *mon);
void SetMonReverseMode(struct Pokemon *mon, bool32 on);
u32 GetReverseModeChance(struct Pokemon *mon);   // percent

// Their look in battle: dark purple wisps around the sprite (src/shadow_aura.c), every frame in battle
void UpdateShadowAura(void);
bool32 FreeShadowAuraSprite(void);
void UpdateSummaryShadowAura(u32 spriteId, struct Pokemon *mon);   // every frame on the summary screen
void UpdateFollowerShadowAura(void);                              // every frame in the overworld
// The healthboxes of Shadow Pokémon: dark purple (red in Reverse Mode), the heart gauge for the Exp. bar
void UpdateShadowHealthboxes(void);                               // every frame in battle
void ResetShadowHealthbox(u32 battler, bool32 newHealthbox);      // its healthbox was made (or redrawn)
bool32 IsShadowHealthboxGaugeShown(u32 battler);                  // (so the Exp. bar isn't drawn over it)

#endif // GUARD_SHADOW_POKEMON_H
