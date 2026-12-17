#ifndef GUARD_PW_GLAMOR_H
#define GUARD_PW_GLAMOR_H

// Pokémon World: the Pikachu Glamor Case (src/pw_glamor.c). The outfits, in VAR_PW_GLAMOR's bit order.
#define GLAMOR_COSPLAY        0
#define GLAMOR_ROCK_STAR      1
#define GLAMOR_BELLE          2
#define GLAMOR_POP_STAR       3
#define GLAMOR_PH_D           4
#define GLAMOR_LIBRE          5
#define GLAMOR_ORIGINAL       6
#define GLAMOR_HOENN          7
#define GLAMOR_SINNOH         8
#define GLAMOR_UNOVA          9
#define GLAMOR_KALOS          10
#define GLAMOR_ALOLA          11
#define GLAMOR_PARTNER        12
#define GLAMOR_WORLD          13
#define GLAMOR_COUNT          14
#define GLAMOR_COSTUMES_END   GLAMOR_ORIGINAL   // costumes are 0 up to here, caps after

#define GLAMOR_NONE           0xFF
#define GLAMOR_NOT_YET        0xFE
#define GLAMOR_CHAMPION_FIRST 0xFD

#ifndef __ASSEMBLER__
bool32 PW_GlamorOwned(u32 outfit);
const u8 *PW_GlamorName(u32 outfit);
u16 PW_GlamorMove(u32 outfit);
u16 PW_GlamorBaseSpecies(u16 species);
u32 PW_GlamorWorn(u16 species);
u16 PW_GlamorSpecies(u16 baseSpecies, u32 outfit);
struct ScriptContext;
void PW_GlamorContestPrize(struct ScriptContext *ctx);
void PW_GlamorLeagueCap(struct ScriptContext *ctx);
#endif

#endif // GUARD_PW_GLAMOR_H
