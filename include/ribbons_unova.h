#ifndef GUARD_RIBBONS_UNOVA_H
#define GUARD_RIBBONS_UNOVA_H

#include "constants/ribbons_unova.h"

struct UnovaRibbonInfo
{
    const u8 *name;
    const u8 *description[2];   // two lines, like gRibbonDescriptionPointers (Pokénav)
    const u32 *iconGfx;         // 32x32, 4bpp (16 tiles), like graphics/pokenav/ribbons/icons_big.png
    const u16 *iconPal;         // its 16 colours
};

extern const struct UnovaRibbonInfo gUnovaRibbonsInfo[RIBBON_UNOVA_COUNT];

struct BoxPokemon;
bool32 HasUnovaRibbon(struct BoxPokemon *boxMon, enum UnovaRibbon ribbon);
void GiveUnovaRibbon(struct BoxPokemon *boxMon, enum UnovaRibbon ribbon);
u32 CountUnovaRibbons(struct BoxPokemon *boxMon);
// to every Pokémon in the party (not Eggs); TRUE if any was new
bool32 GiveUnovaRibbonToParty(enum UnovaRibbon ribbon);
// after a trainer battle: the Champion Ribbon for beating N at the end, or Alder
void TryGiveUnovaChampionRibbon(u16 trainerId);

#endif // GUARD_RIBBONS_UNOVA_H
