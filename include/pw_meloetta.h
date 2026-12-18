#ifndef GUARD_PW_MELOETTA_H
#define GUARD_PW_MELOETTA_H

#include "constants/pw_meloetta.h"

struct ScriptContext;

void PW_MeloettaTryEnter(u32 category, u32 rank);
bool32 PW_MeloettaIsContestant(u32 entry);
void PW_MeloettaIsEntry(struct ScriptContext *ctx);
void PW_MeloettaIsWinner(struct ScriptContext *ctx);
void PW_MeloettaAfterContest(struct ScriptContext *ctx);
void PW_MeloettaNoRoom(struct ScriptContext *ctx);

#endif // GUARD_PW_MELOETTA_H
