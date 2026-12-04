#ifndef GUARD_CONSTANTS_RIBBONS_GEN4_H
#define GUARD_CONSTANTS_RIBBONS_GEN4_H

// Pokémon World: the Generation IV ribbons (Diamond, Pearl, Platinum, HeartGold, SoulSilver),
// in the order Gen IV keeps them on a Pokémon: its two 16-bit "Sinnoh" ribbon sets, then the
// 20 Super Contest ribbons. Defined for later use: nothing gives them yet and they are not
// stored on Pokémon (see gGen4RibbonsInfo in src/ribbons_gen4.c for where they could go).
//
// These are separate from the Gen III ribbon IDs (CHAMPION_RIBBON ... WORLD_RIBBON in
// constants/pokemon.h), which the Pokénav and TV use.

enum Gen4Ribbon
{
    // Sinnoh ribbon set 1
    RIBBON_G4_SINNOH_CHAMPION,
    RIBBON_G4_ABILITY,
    RIBBON_G4_GREAT_ABILITY,
    RIBBON_G4_DOUBLE_ABILITY,
    RIBBON_G4_MULTI_ABILITY,
    RIBBON_G4_PAIR_ABILITY,
    RIBBON_G4_WORLD_ABILITY,
    RIBBON_G4_ALERT,
    RIBBON_G4_SHOCK,
    RIBBON_G4_DOWNCAST,
    RIBBON_G4_CARELESS,
    RIBBON_G4_RELAX,
    RIBBON_G4_SNOOZE,
    RIBBON_G4_SMILE,
    RIBBON_G4_GORGEOUS,
    RIBBON_G4_ROYAL,
    // Sinnoh ribbon set 2
    RIBBON_G4_GORGEOUS_ROYAL,
    RIBBON_G4_FOOTPRINT,
    RIBBON_G4_RECORD,
    RIBBON_G4_HISTORY,
    RIBBON_G4_LEGEND,
    RIBBON_G4_RED,
    RIBBON_G4_GREEN,
    RIBBON_G4_BLUE,
    RIBBON_G4_FESTIVAL,
    RIBBON_G4_CARNIVAL,
    RIBBON_G4_CLASSIC,
    RIBBON_G4_PREMIER,
    // Super Contest ribbons (Sinnoh), 4 ranks per condition
    RIBBON_G4_COOL,
    RIBBON_G4_COOL_GREAT,
    RIBBON_G4_COOL_ULTRA,
    RIBBON_G4_COOL_MASTER,
    RIBBON_G4_BEAUTY,
    RIBBON_G4_BEAUTY_GREAT,
    RIBBON_G4_BEAUTY_ULTRA,
    RIBBON_G4_BEAUTY_MASTER,
    RIBBON_G4_CUTE,
    RIBBON_G4_CUTE_GREAT,
    RIBBON_G4_CUTE_ULTRA,
    RIBBON_G4_CUTE_MASTER,
    RIBBON_G4_SMART,
    RIBBON_G4_SMART_GREAT,
    RIBBON_G4_SMART_ULTRA,
    RIBBON_G4_SMART_MASTER,
    RIBBON_G4_TOUGH,
    RIBBON_G4_TOUGH_GREAT,
    RIBBON_G4_TOUGH_ULTRA,
    RIBBON_G4_TOUGH_MASTER,
    RIBBON_G4_COUNT,
};

#define RIBBON_G4_FIRST_CONTEST  RIBBON_G4_COOL
#define RIBBON_G4_CONTEST_RANKS  4   // normal, Great, Ultra, Master
#define RIBBON_G4_NUM_SINNOH_SET (RIBBON_G4_FIRST_CONTEST - RIBBON_G4_SINNOH_CHAMPION)   // 28

// How a Gen IV ribbon is (or was) obtained
enum Gen4RibbonSource
{
    RIBBON_SOURCE_LEAGUE,         // beating a Champion / a special battle
    RIBBON_SOURCE_BATTLE_TOWER,   // Battle Tower / Battle Frontier challenges
    RIBBON_SOURCE_DAILY,          // Sunyshore's weekday ribbons (Julia)
    RIBBON_SOURCE_SHOP,           // bought from the Ribbon Syndicate
    RIBBON_SOURCE_NPC,            // given by a character for something about the Pokémon
    RIBBON_SOURCE_EVENT,          // distribution events
    RIBBON_SOURCE_UNUSED,         // in the games' data but never handed out in Gen IV
    RIBBON_SOURCE_SUPER_CONTEST,  // Hearthome's Super Contests
};

#endif // GUARD_CONSTANTS_RIBBONS_GEN4_H
