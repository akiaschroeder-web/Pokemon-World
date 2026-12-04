#ifndef GUARD_RIBBONS_GEN4_H
#define GUARD_RIBBONS_GEN4_H

#include "constants/ribbons_gen4.h"

struct Gen4RibbonInfo
{
    const u8 *name;
    const u8 *description[2];   // two lines, like gRibbonDescriptionPointers (Pokénav)
    u8 source;                  // enum Gen4RibbonSource
};

extern const struct Gen4RibbonInfo gGen4RibbonsInfo[RIBBON_G4_COUNT];

struct BoxPokemon;
// Super Contest ribbons go in order, like Gen III's: having a rank counts the ranks below it,
// and giving one never lowers the rank already won.
bool32 HasGen4Ribbon(struct BoxPokemon *boxMon, enum Gen4Ribbon ribbon);
void GiveGen4Ribbon(struct BoxPokemon *boxMon, enum Gen4Ribbon ribbon);
u32 CountGen4Ribbons(struct BoxPokemon *boxMon);
bool32 GiveGen4RibbonToParty(enum Gen4Ribbon ribbon);   // non-Egg party Pokémon; TRUE if any got it
u32 GetContestRibbonField(u32 category);                // MON_DATA_ field of a contest's rank ribbon

#endif // GUARD_RIBBONS_GEN4_H
