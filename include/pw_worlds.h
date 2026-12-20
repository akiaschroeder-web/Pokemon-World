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
bool32 PW_WorldsKeepsActors(void);
int PW_WorldsDebug(int what, int value);

// a bracket of eight, for its screen (src/pw_worlds_screen.c): slots 0-3 down the left, 4-7 down the right
struct PwWorldsBracket
{
    const u8 *names[8];
    u16 pics[8];            // their battle pictures
    u8 player;              // the player's slot
    u8 winners[3][4];       // by round and match, the winner's slot
    u8 decided;             // rounds over
    u8 shown;               // the round just played (0xFF: none)
    bool8 more;             // it's over: the player goes on in another one
    bool8 last;             // its final is the Championships'
    u8 left;                // the Pokémon the player had left (0: not known)
    u32 seed;
    u8 title[48];
};
void PW_WorldsGetBracket(struct PwWorldsBracket *b, bool32 later);
void PW_WorldsOpenScreen(bool32 watch);
void PW_WorldsStadiumFace(const char *texture, u32 pic);
void PW_WorldsStadiumName(const char *texture, const u8 *name, u32 middle, bool32 winner);

const u8 *B2Pwt_PersonLine(u32 person, u32 k);      // src/bw_cmds_g.inc
void CB2_PwWorldsItems(void);                       // src/party_menu.c
void CB2_StartCreditsSequence(void);                // src/credits.c

#endif // GUARD_PW_WORLDS_H
