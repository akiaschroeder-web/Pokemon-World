#ifndef GUARD_PW_BALLS_H
#define GUARD_PW_BALLS_H

// Pokémon World: Poké Ball gifts (src/pw_balls.c, data/scripts/pw_balls.inc)
struct ScriptContext;
void PW_SafariZoneDone(u8 caught);
void PW_BugContestWon(void);
const u8 *PW_BallsFrameScript(u16 map);
void PW_BallsTakeReward(struct ScriptContext *ctx);
void PW_KurtApricornState(struct ScriptContext *ctx);
void PW_KurtTakeApricorns(struct ScriptContext *ctx);
void PW_KurtGiveBalls(struct ScriptContext *ctx);
void PW_EvoMerchantCheck(struct ScriptContext *ctx);
bool32 PW_EvoMerchantList(void);
void PW_EvoMerchantShop(void);
void PW_SilphElevatorFloor(struct ScriptContext *ctx);

#endif // GUARD_PW_BALLS_H
