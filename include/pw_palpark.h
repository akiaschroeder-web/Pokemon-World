#ifndef GUARD_PW_PALPARK_H
#define GUARD_PW_PALPARK_H

// Pokémon World: the Pal Park (src/pw_palpark.c)
#define PAL_PARK_REGION_COUNT  10
#define PAL_PARK_LAND_SPECIES  9
#define PAL_PARK_WATER_SPECIES 3
#define PAL_PARK_SPECIES       (PAL_PARK_LAND_SPECIES + PAL_PARK_WATER_SPECIES)
#define PAL_PARK_STEPS         300   // the Safari Zones' 500
#define PAL_PARK_BALLS         30
#define PAL_PARK_SHINY_ROLLS   15    // 16 tries at a shiny: about 1 in 256

bool32 PW_InPalPark(void);
bool32 PW_PalParkMap(void);
u16 PW_PalParkWild(u16 species);

#endif // GUARD_PW_PALPARK_H
