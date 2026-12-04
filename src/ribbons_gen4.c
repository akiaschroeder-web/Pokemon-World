#include "global.h"
#include "ribbons_gen4.h"

// Pokémon World: the Generation IV ribbons, for later use (see constants/ribbons_gen4.h).
// The descriptions are our own wording, two lines of at most 24 characters each to fit the
// Pokénav's ribbon description box.
//
// Storage, when they are given out: Gen IV keeps them as 28 single bits plus the 20 contest
// ribbons. Like Gen III's contest ribbons, the contest ones fit in 15 bits (the highest rank,
// 0-4, per condition), and a BoxPokemon has 19 unused bits. The other 28 need room the
// Pokémon data doesn't have yet: the PC boxes' save sectors have about 1.9 KB to spare,
// enough for 4 more bytes per stored Pokémon, but that moves every box slot in existing saves.

#define RIBBON(_name, _line1, _line2, _source)       \
{                                                    \
    .name = COMPOUND_STRING(_name),                  \
    .description = {COMPOUND_STRING(_line1), COMPOUND_STRING(_line2)}, \
    .source = _source,                               \
}

const struct Gen4RibbonInfo gGen4RibbonsInfo[RIBBON_G4_COUNT] =
{
    [RIBBON_G4_SINNOH_CHAMPION] = RIBBON("Sinnoh Champ Ribbon", "For beating the Sinnoh", "Champion: Hall of Fame!", RIBBON_SOURCE_LEAGUE),
    [RIBBON_G4_ABILITY]         = RIBBON("Ability Ribbon",      "For beating the Battle", "Tower's Tower Tycoon.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_GREAT_ABILITY]   = RIBBON("Great Ability Ribbon","For beating the Tower", "Tycoon a second time.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_DOUBLE_ABILITY]  = RIBBON("Double Ability Ribbon","For a 50-win streak in", "Battle Tower Doubles.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_MULTI_ABILITY]   = RIBBON("Multi Ability Ribbon","For a 50-win streak in", "partner Multi Battles.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_PAIR_ABILITY]    = RIBBON("Pair Ability Ribbon", "For a 50-win streak in", "link Multi Battles.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_WORLD_ABILITY]   = RIBBON("World Ability Ribbon","For reaching rank 5 in", "Wi-Fi Battle Tower.", RIBBON_SOURCE_BATTLE_TOWER),
    [RIBBON_G4_ALERT]           = RIBBON("Alert Ribbon",        "A Monday Ribbon: for", "getting back on track.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_SHOCK]           = RIBBON("Shock Ribbon",        "A Tuesday Ribbon: for", "shaking off a big shock.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_DOWNCAST]        = RIBBON("Downcast Ribbon",     "A Wednesday Ribbon: for", "lifting a gloomy mood.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_CARELESS]        = RIBBON("Careless Ribbon",     "A Thursday Ribbon: a", "reminder to take care.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_RELAX]           = RIBBON("Relax Ribbon",        "A Friday Ribbon: for", "taking things easy.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_SNOOZE]          = RIBBON("Snooze Ribbon",       "A Saturday Ribbon: for", "a good, long rest.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_SMILE]           = RIBBON("Smile Ribbon",        "A Sunday Ribbon: for", "keeping a bright smile.", RIBBON_SOURCE_DAILY),
    [RIBBON_G4_GORGEOUS]        = RIBBON("Gorgeous Ribbon",     "A fine Ribbon bought", "for a well-loved friend.", RIBBON_SOURCE_SHOP),
    [RIBBON_G4_ROYAL]           = RIBBON("Royal Ribbon",        "A splendid Ribbon fit", "for a king or queen.", RIBBON_SOURCE_SHOP),
    [RIBBON_G4_GORGEOUS_ROYAL]  = RIBBON("Gorgeous Royal Ribbon","The finest Ribbon money", "can buy. Truly regal.", RIBBON_SOURCE_SHOP),
    [RIBBON_G4_FOOTPRINT]       = RIBBON("Footprint Ribbon",    "For a Pokémon whose", "footprints show trust.", RIBBON_SOURCE_NPC),
    [RIBBON_G4_RECORD]          = RIBBON("Record Ribbon",       "For setting an", "outstanding record.", RIBBON_SOURCE_UNUSED),
    [RIBBON_G4_HISTORY]         = RIBBON("History Ribbon",      "For making a mark on", "history.", RIBBON_SOURCE_UNUSED),
    [RIBBON_G4_LEGEND]          = RIBBON("Legend Ribbon",       "For beating a legendary", "Trainer. A true legend!", RIBBON_SOURCE_LEAGUE),
    [RIBBON_G4_RED]             = RIBBON("Red Ribbon",          "A Ribbon in red, given", "with warm wishes.", RIBBON_SOURCE_UNUSED),
    [RIBBON_G4_GREEN]           = RIBBON("Green Ribbon",        "A Ribbon in green, given", "with warm wishes.", RIBBON_SOURCE_UNUSED),
    [RIBBON_G4_BLUE]            = RIBBON("Blue Ribbon",         "A Ribbon in blue, given", "with warm wishes.", RIBBON_SOURCE_UNUSED),
    [RIBBON_G4_FESTIVAL]        = RIBBON("Festival Ribbon",     "A Ribbon from a", "Pokémon festival.", RIBBON_SOURCE_EVENT),
    [RIBBON_G4_CARNIVAL]        = RIBBON("Carnival Ribbon",     "A Ribbon from a", "Pokémon carnival.", RIBBON_SOURCE_EVENT),
    [RIBBON_G4_CLASSIC]         = RIBBON("Classic Ribbon",      "For a Pokémon that has", "always been well loved.", RIBBON_SOURCE_EVENT),
    [RIBBON_G4_PREMIER]         = RIBBON("Premier Ribbon",      "A Ribbon from a special", "holiday event.", RIBBON_SOURCE_EVENT),
    [RIBBON_G4_COOL]            = RIBBON("Cool Ribbon",          "Super Contest Cool", "Normal Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_COOL_GREAT]      = RIBBON("Cool Ribbon Great",    "Super Contest Cool", "Great Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_COOL_ULTRA]      = RIBBON("Cool Ribbon Ultra",    "Super Contest Cool", "Ultra Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_COOL_MASTER]     = RIBBON("Cool Ribbon Master",   "Super Contest Cool", "Master Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_BEAUTY]          = RIBBON("Beauty Ribbon",        "Super Contest Beauty", "Normal Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_BEAUTY_GREAT]    = RIBBON("Beauty Ribbon Great",  "Super Contest Beauty", "Great Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_BEAUTY_ULTRA]    = RIBBON("Beauty Ribbon Ultra",  "Super Contest Beauty", "Ultra Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_BEAUTY_MASTER]   = RIBBON("Beauty Ribbon Master", "Super Contest Beauty", "Master Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_CUTE]            = RIBBON("Cute Ribbon",          "Super Contest Cute", "Normal Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_CUTE_GREAT]      = RIBBON("Cute Ribbon Great",    "Super Contest Cute", "Great Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_CUTE_ULTRA]      = RIBBON("Cute Ribbon Ultra",    "Super Contest Cute", "Ultra Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_CUTE_MASTER]     = RIBBON("Cute Ribbon Master",   "Super Contest Cute", "Master Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_SMART]           = RIBBON("Smart Ribbon",         "Super Contest Smart", "Normal Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_SMART_GREAT]     = RIBBON("Smart Ribbon Great",   "Super Contest Smart", "Great Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_SMART_ULTRA]     = RIBBON("Smart Ribbon Ultra",   "Super Contest Smart", "Ultra Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_SMART_MASTER]    = RIBBON("Smart Ribbon Master",  "Super Contest Smart", "Master Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_TOUGH]           = RIBBON("Tough Ribbon",         "Super Contest Tough", "Normal Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_TOUGH_GREAT]     = RIBBON("Tough Ribbon Great",   "Super Contest Tough", "Great Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_TOUGH_ULTRA]     = RIBBON("Tough Ribbon Ultra",   "Super Contest Tough", "Ultra Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
    [RIBBON_G4_TOUGH_MASTER]    = RIBBON("Tough Ribbon Master",  "Super Contest Tough", "Master Rank winner!", RIBBON_SOURCE_SUPER_CONTEST),
};
