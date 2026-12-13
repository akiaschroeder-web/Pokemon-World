#ifndef GUARD_UNOVA2_SAVE_H
#define GUARD_UNOVA2_SAVE_H

// Pokémon World: later Unova's (Pokémon Black 2's) story state, in a save sector of its own (SECTOR_ID_UNOVA2):
// Black 2's flags (FLAG_UNOVA2_START on), its trainers' flags and its saved work variables (VAR_UNOVA2_START on).
// Black's own are in SaveBlock1 (unovaFlags); the two games' numbers are separate.

#define UNOVA2_SAVE_MAGIC 0x55325331   // "U2S1"

struct Unova2Save
{
    u32 magic;
    u8 flags[UNOVA2_FLAGS_COUNT / 8];
    u8 trainerFlags[UNOVA2_TRAINER_FLAGS_COUNT / 8];
    u16 vars[UNOVA2_VARS_COUNT];
    // Black 2's Hidden Grottoes (its save block 0x42 +0xCC; src/bw_cmds_f.inc). After the rest so older
    // saves still load: their sector holds zeros here (no grotto set up yet).
    struct
    {
        u16 state[20];       // bit 0 something there, bits 1-4 its slot (0-2 Pokémon, 3-6 item, 7-10 hidden item), bits 5-6 the variant
        u8 femaleRoll[20];   // rand(100) at filling: the Pokémon is female when it's under its female %
        u8 current;          // the grotto the player went into
        u8 ready;            // stocked once
        u8 steps;            // steps; each 256th is a refill chance
        u8 spare;
    } grotto;
    // the Pokémon World Tournament (src/bw_cmds_g.inc): wins per tournament (Driftveil, Unova, Kanto, Johto,
    // Hoenn, Sinnoh, World, Champions)
    struct
    {
        u8 wins[8];
    } pwt;
    // Join Avenue (src/bw_cmds_h.inc)
    struct
    {
        u8 open;               // the intro's done
        u8 rank;               // the avenue's rank - 1
        u16 popularity;        // toward the next rank
        u16 day;               // the day (RTC) today's visitors came
        u8 dayStarted;
        u8 rankedUp;
        u16 invited, recommended;
        u8 shopFan[8];         // the fan + 1 running the shop in each lot (0 none)
        u8 shopRank[8];        // its rank - 1
        u16 shopPoints[8];     // toward its next rank
        u64 used[8];           // its services used today (by their place in its type's table)
        u8 visitorFan[8];      // today's visitors on the road: fan + 1
        u8 visitorPhrase[8];   // what they want
    } join;
};

extern struct Unova2Save gUnova2Save;

void Unova2Save_Loaded(bool32 ok);
u8 *GetUnova2FlagPointer(u16 id);
u16 *GetUnova2VarPointer(u16 id);

#endif // GUARD_UNOVA2_SAVE_H
