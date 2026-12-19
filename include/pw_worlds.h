#ifndef GUARD_PW_WORLDS_H
#define GUARD_PW_WORLDS_H

// Pokémon World: the Pokémon World Championships (src/pw_worlds.c)
#include "battle.h"

struct Trainer;

bool8 PW_WorldsHidden(u32 flag);
u16 PW_WorldsLook(u32 id);
const u8 *PW_WorldsFrameScript(void);
const struct Trainer *PW_WorldsTrainer(void);
bool32 PW_WorldsBattle(void);
u16 PW_WorldsSong(void);
bool32 PW_WorldsGimmickBarred(enum BattlerId battler, enum Gimmick gimmick);
bool32 PW_WorldsTeam(u16 trainer, struct Pokemon *party, u32 count);
bool32 PW_WorldsCreditsOver(void);
int PW_WorldsDebug(int what, int value);

const u8 *B2Pwt_PersonLine(u32 person, u32 k);      // src/bw_cmds_g.inc
void CB2_PwWorldsItems(void);                       // src/party_menu.c
void CB2_StartCreditsSequence(void);                // src/credits.c

#endif // GUARD_PW_WORLDS_H
