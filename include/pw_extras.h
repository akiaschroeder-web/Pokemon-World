#ifndef GUARD_PW_EXTRAS_H
#define GUARD_PW_EXTRAS_H

// Pokémon World: src/pw_extras.c
struct ScriptContext;

// Giant Chasm's hidden Booster Energies (tools/pokemon_world/extras_world.py)
#define PW_BOOSTER_HIDDEN_FIRST (PW_HIDDEN_ITEM_ID_BASE_2 + 0x40)
#define PW_BOOSTER_HIDDEN_COUNT 6

bool32 PW_HiddenItemAway(u32 hiddenItemId);
void PW_CoinPress(struct ScriptContext *ctx);
void PW_CelioTradeEvoCheck(struct ScriptContext *ctx);
void PW_CelioTradeEvolve(struct ScriptContext *ctx);
void PW_BpClerkShop(void);

#endif // GUARD_PW_EXTRAS_H
