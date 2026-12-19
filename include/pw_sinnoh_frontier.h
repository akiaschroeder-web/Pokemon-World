#ifndef GUARD_PW_SINNOH_FRONTIER_H
#define GUARD_PW_SINNOH_FRONTIER_H

// Pokémon World: the challenges of Sinnoh's Battle Frontier (src/pw_sinnoh_frontier.c)
#include "constants/pw_sinnoh_frontier.h"
#include "constants/trainers.h"

#include "data.h"

bool32 PW_SnfActive(void);                              // a challenge is under way
bool32 PW_SnfChoosing(void);                            // its Pokémon are being chosen
bool32 PW_SnfNoItems(void);                             // where Pokémon don't hold their own items
// what the battle asks about the Trainer it's against
const u8 *PW_SnfClassName(void);
enum TrainerClassID PW_SnfClass(void);
enum TrainerPicID PW_SnfPic(void);
const u8 *PW_SnfName(void);
bool32 PW_SnfFemale(void);
void PW_SnfSpeech(bool32 playerWon);
u64 PW_SnfAiFlags(void);
// the Battle Factory's screens (src/battle_factory_screen.c)
const struct TrainerMon *PW_SnfMons(void);
bool32 PW_SnfRental(u32 i, u16 *monId, u8 *level, u8 *ivs);

void PW_SnfNoteBattle(void);                            // CB2_InitBattle: has Unova's Caitlin been fought?

// src/pw_snf_board.c: the Arcade's game board and the Hall's board of types
struct PwSnfBoard
{
    u8 events[16];      // PT_PANEL_*
    u8 speed;           // frames a step
    u8 battle;
    u8 stopped;         // -> where it stopped
};
extern struct PwSnfBoard gPwSnfBoard;
void PW_SnfOpenArcadeBoard(void);

struct PwSnfHallBoard
{
    u8 rank[18];        // 0: can't be chosen
    u16 total;          // the battle it is for
    bool8 brain;        // only "???"
    u8 chosen;          // -> index, SNF_HALL_BRAIN, or SNF_HALL_QUIT
};
extern struct PwSnfHallBoard gPwSnfHallBoard;
void PW_SnfOpenHallBoard(void);
extern const u8 gPwSnfHallTypes[18];

#endif // GUARD_PW_SINNOH_FRONTIER_H
