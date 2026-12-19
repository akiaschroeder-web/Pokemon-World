#ifndef GUARD_PW_MIROR_B_H
#define GUARD_PW_MIROR_B_H

// Pokémon World: Miror B. (src/pw_miror_b.c)
bool8 PW_MirorBHidden(void);
const u8 *PW_MirorBFrameScript(void);
void PW_MirorBCallText(u8 *dest);
void PW_MirorBTeam(u32 trainer, struct Pokemon *party, u32 count);
void PW_MirorBSnagged(u32 partyIndex);
bool32 PW_MirorBCanHave(enum Species species);
bool32 PW_FrontierStoryOver(void);   // src/pw_frontier.c

#endif // GUARD_PW_MIROR_B_H
