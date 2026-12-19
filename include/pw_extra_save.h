#ifndef GUARD_PW_EXTRA_SAVE_H
#define GUARD_PW_EXTRA_SAVE_H

// Pokémon World: data in a save sector of its own (SECTOR_ID_PW_EXTRA), for what the save blocks had no room
// for. Sinnoh's own flags (FLAG_SINNOH_START on, include/constants/flags_sinnoh.h): the Sinnoh port had used
// Hoenn's flag numbers, so one region's story changed the other's (tools/pokemon_world/sinnoh_flag_split.py).

#define PW_EXTRA_SAVE_MAGIC 0x50575831   // "PWX1"
#define PW_UNITY_FUSION_SIZE 104         // sizeof(struct Pokemon)
#define PW_TMS_SEEN_BYTES    20          // up to 160 TMs

// one-time conversions of saves from before a split (struct PwExtraSave.conversions)
#define PW_EXTRA_CONVERTED_GAME_CLEAR   (1 << 0)   // each region's own game-clear flag

// the player's own team while the Battle Factory's rentals are the party (src/pw_frontier.c)
struct PwFrontierParty
{
    u8 mons[6][84];   // struct BoxPokemon
    u8 mail[6];
    u8 count;
};

// Sinnoh's Battle Frontier (src/pw_sinnoh_frontier.c); the arrays are by SNF_*
struct PwSnfSave
{
    u16 streak[8];
    u16 best[8];
    u8 silver, gold;        // Prints, a bit each
    u8 inChallenge;         // SNF_* + 1 while a round is under way
    bool8 metCaitlin;       // Unova's Caitlin has been battled: she isn't with Darach any more
    u16 castlePoints;
    u8 castleRank[4];
    u16 hallSpecies;        // the Pokémon the Hall's streak is with
    u8 hallRank[18];        // wins over each type
    u8 factoryTrades[2];
    u8 room[32];
};

// Miror B. (src/pw_miror_b.c)
#define MIROR_SHADOWS 4
struct PwMirorSave
{
    u8 called;                      // his one call came
    u8 met;                         // talked to once
    u8 place;                       // today's place (+ 1)
    u8 unused;
    u16 species[MIROR_SHADOWS];     // today's Shadow Pokémon (0: snagged)
};

// the World Championships (src/pw_worlds.c)
struct PwWorldsSave
{
    u32 seed;           // the draw, and everyone else's matches, follow from it
    u8 called;          // Clay's call came
    u8 explained;       // the scene in the PWT's lobby is over
    u8 active;          // the player is in the middle of one
    u8 round;           // 0-6: the next match
    u8 titles;          // won: the first is the title
    u8 back;            // what the lobby has to say (BACK_*)
    u8 unused[2];
};

struct PwExtraSave
{
    u32 magic;
    u8 sinnohFlags[FLAG_SINNOH_COUNT / 8];
    u8 conversions;                      // the one-time save conversions done (PW_EXTRA_CONVERTED_*)
    u8 alolaFlags[FLAG_ALOLA_COUNT / 8]; // the Alola story's flags (FLAG_ALOLA_START on)
    u8 ballsSeen[4];                     // each kind of Poké Ball the player has had (bit = item id), for Two Island's ball merchant
    u8 pwItemFlags[FLAG_PW_ITEMS_COUNT / 8];   // the items and gifts placed around the world (FLAG_PW_ITEMS_START on)
    u8 kalosFlags[FLAG_KALOS_COUNT / 8]; // the Kalos update's flags (FLAG_KALOS_START on)
    u8 shadowFlags[FLAG_SHADOW_COUNT / 8]; // the Shadow Pokémon story's flags (FLAG_SHADOW_START on)
    u8 storyFlags[FLAG_STORY_COUNT / 8]; // the Paldea and side stories' flags (FLAG_STORY_START on)
    u8 storyPad;                          // (keeps storyVars on an even offset)
    u16 storyVars[PW_STORY_VARS_COUNT];   // their variables (VAR_PW_STORY_START on)
    u8 unityFusion[PW_UNITY_FUSION_SIZE]; // a struct Pokemon: the third dragon while Kyuzeram is fused (party_menu.c)
    u8 tmsSeen[PW_TMS_SEEN_BYTES];        // each TM the player has had (bit = TM index - 1), for the TM salesmen (pw_tm_shop.c)
    u8 safariReward;                      // Safari Balls the gate's clerk owes for the last Safari Zone trip (pw_balls.c)
    u8 sportReward;                       // Sport Balls the National Park gate owes for a Bug-Catching Contest win (pw_balls.c)
    u8 palParkRegion;                     // the region the Pal Park's Pokémon are from today (pw_palpark.c)
    u8 palParkSpecies[24];                // today's 12 Pal Park Pokémon, each a little-endian u16 (pw_palpark.c)
    u8 apricornPicked[4];                 // the Apricorn trees picked today, a bit each (src/apricorn_tree.c; cleared daily)
    u8 kurtApricorn;                      // the Apricorn Kurt is making Balls from (KURT_* in pw_balls.c), 0: none
    u8 kurtCount[2];                      // how many, little-endian
    u8 contestMasterWins;                 // categories won at Master Rank, a bit each (src/pw_meloetta.c)
    u8 frontierWalk;                      // steps since the last region's Mission 10 (the call comes at 100)
    u8 frontierFlags[FLAG_PWFR_COUNT / 8]; // the Frontier story's flags (FLAG_PWFR_START on)
    u8 frontierSteps[64];                 // where each of its chapters is (PWFR_CH_*)
    struct PwFrontierParty frontierParty;
    u8 reserved[1019 - FLAG_ALOLA_COUNT / 8 - FLAG_PW_ITEMS_COUNT / 8 - FLAG_KALOS_COUNT / 8 - FLAG_SHADOW_COUNT / 8
                - FLAG_STORY_COUNT / 8 - 1 - PW_STORY_VARS_COUNT * 2 - PW_UNITY_FUSION_SIZE - PW_TMS_SEEN_BYTES - 2 - 25 - 7 - 1
                - 1 - FLAG_PWFR_COUNT / 8 - 64 - 511];   // room for more (each region's met flags, ...)
    // (the sector has room past this: what's added here is zero in older saves)
    struct PwSnfSave snf;
    struct PwMirorSave miror;
    struct PwWorldsSave worlds;
};

extern struct PwExtraSave gPwExtraSave;

void ClearPwExtraSave(void);
void PwExtraSave_Loaded(bool32 ok);
u8 *GetPwExtraFlagPointer(u16 id);
u16 *GetPwStoryVarPointer(u16 id);

#endif // GUARD_PW_EXTRA_SAVE_H
