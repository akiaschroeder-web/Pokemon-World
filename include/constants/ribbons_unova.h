#ifndef GUARD_CONSTANTS_RIBBONS_UNOVA_H
#define GUARD_CONSTANTS_RIBBONS_UNOVA_H

// Pokémon World: our own Unova ribbons (not from the Unova games, which had none of their own).
// Art: graphics/ribbons/unova/ (the owner's designs in art/, and 32x32 Pokénav-style icons).
// Stored on every Pokémon, a bit each (MON_DATA_UNOVA_RIBBONS; see src/ribbons_unova.c).
enum UnovaRibbon
{
    RIBBON_UNOVA_CHAMPION,        // beating N at the end of the story, or Alder
    RIBBON_UNOVA_SUBWAY_SINGLE,   // the Battle Subway's Super Single Train
    RIBBON_UNOVA_SUBWAY_DOUBLE,   // Super Double Train
    RIBBON_UNOVA_SUBWAY_MULTI,    // Super Multi Train
    RIBBON_UNOVA_SUBWAY_WIFI,     // Wi-Fi Train
    RIBBON_UNOVA_BLACK,           // the Black Tower (Black City)
    RIBBON_UNOVA_WHITE,           // the White Treehollow (White Forest; not in this version)
    RIBBON_UNOVA_PALDEA_CHAMPION, // Geeta's, for her League in Unova (the Paldea story); shown on the Unova page
    RIBBON_UNOVA_WORLD_CHAMPION,  // the Pokémon World Championships (src/pw_worlds.c)
    RIBBON_UNOVA_COUNT,
};

#endif // GUARD_CONSTANTS_RIBBONS_UNOVA_H
