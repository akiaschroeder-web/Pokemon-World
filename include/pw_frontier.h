#ifndef GUARD_PW_FRONTIER_H
#define GUARD_PW_FRONTIER_H

// Pokémon World: the Shadow Pokémon story's finale at the Battle Frontier (src/pw_frontier.c)

#include "constants/pw_frontier.h"

// who a Trainer or partner with several teams is (after the PWFR_NAME_* ones)
#define PWFR_ALT_SILVER 32
#define PWFR_ALT_BARRY  33
#define PWFR_ALT_HOP    34
#define PWFR_ALT_RIVAL  35
#define PWFR_ALT_BLUE   36
struct PwFrontierAlt { u16 id; u8 partner, kind; };

bool32 PW_FrontierActive(void);
bool32 PW_FrontierOnStoryMap(void);
bool32 PW_FrontierRedirectWarp(struct WarpData *warp);
bool32 PW_FrontierWhiteoutWarp(struct WarpData *warp);
bool8 PW_FrontierVisFlag(u16 id);
const u8 *PW_FrontierFrameScript(void);
void PW_FrontierCountStep(void);
bool32 PW_FrontierRule(u32 rule);
bool32 PW_FrontierDynamaxBarred(u32 battler);
bool32 PW_FrontierBattleTalk(const u8 **talk, u32 max, bool32 start);
bool32 PW_FrontierForcedDynamax(u32 battler);
bool32 PW_FrontierRenting(void);
void PW_FrontierReturnParty(void);

// src/pw_shadow.c, src/pw_story.c
u16 PW_ShadowSilverStarter(void);
u16 PW_ShadowSinnohBarry(void);
u16 PW_ShadowGalarHop(void);
u16 PW_ShadowHoennRival(void);

extern const u8 PW_Frontier_EventScript_GoToStep[];
extern const u8 PW_Frontier_EventScript_ToRealIsland[];

bool32 PW_FrontierForcedMega(void);
void PW_FrontierChooseTwo(void);
u32 PW_FrontierEntries(void);

void PW_FrontierGrey(void);

// the top of the Tower
bool32 PW_FrontierNoSnag(void);
bool32 PW_FrontierNoSave(void);
bool32 PW_FrontierSwitchIn(u32 battler);
bool32 PW_FrontierStealStart(void);
bool32 PW_FrontierIsStolen(struct Pokemon *mon);
void PW_FrontierStealTalk(u32 k);
void PW_FrontierStealThrow(void);
void PW_FrontierStealTake(void);
void PW_FrontierTeam(u32 trainer, struct Pokemon *party, u32 count);
bool32 PW_FrontierOwnGimmick(u32 battler);
u32 PW_FrontierArmorItem(u32 battler, u32 slot);
void PW_FrontierForceMove(u32 battler);
void PW_FrontierNextPower(u32 battler);
bool32 PW_ShadowSay(const u8 **lines, u32 n);     // src/pw_shadow.c

#endif // GUARD_PW_FRONTIER_H
