#ifndef GUARD_BATTLE_DYNAMAX_H
#define GUARD_BATTLE_DYNAMAX_H

#define DYNAMAX_TURNS_COUNT 3

bool32 CanDynamax(enum BattlerId battler);
bool32 IsGigantamaxed(enum BattlerId battler);
void ApplyDynamaxHPMultiplier(struct Pokemon *mon);
void ActivateDynamax(enum BattlerId battler);
u32 GetNonDynamaxHP(enum BattlerId battler);
u32 GetNonDynamaxMaxHP(enum BattlerId battler);
void UndoDynamax(enum BattlerId battler);

enum Move GetMaxMove(enum BattlerId battler, enum Move baseMove);
u32 GetMaxMovePower(enum Move baseMove, enum Move move);
bool32 IsMaxMove(enum Move move);
void ChooseDamageNonTypesString(enum Type type);

void BS_UpdateDynamax(void);
void BS_SetSteelsurge(void);
void BS_HealOneSixth(void);
void BS_TryRecycleBerry(void);
void BS_JumpIfDynamaxed(void);

// Pokémon World: a Dynamaxed Pokémon's clouds circling its head (src/dynamax_clouds.c), every frame in battle
void UpdateDynamaxClouds(void);
u32 GetDynamaxCloudSpritesNeeded(void);   // (src/dynamax_clouds.c)
// The clouds' colours, 5 to 8 of a palette: the Shadow aura's palettes (1 to 3) hold them too, so a Dynamaxed Shadow
// Pokémon takes one of the battle's few sprite palettes, not two.
#define DYNAMAX_CLOUD_COLORS  [5] = RGB(29, 18, 26), [6] = RGB(16, 2, 5), [7] = RGB(27, 4, 9), [8] = RGB(28, 14, 17)
u32 GetBattleShadowAuraPaletteSlot(void);   // (src/shadow_aura.c) a loaded one, or 0xFF
void NoteDynamaxGrowth(u32 battler);

#endif
