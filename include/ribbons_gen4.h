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

#endif // GUARD_RIBBONS_GEN4_H
