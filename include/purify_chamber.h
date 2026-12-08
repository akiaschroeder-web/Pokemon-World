#ifndef GUARD_PURIFY_CHAMBER_H
#define GUARD_PURIFY_CHAMBER_H

// Pokémon World: the Purify Chamber, like Pokémon XD's (src/purify_chamber.c), opened from a Pokémon
// Center's PC once the player has the Snag Arm.
//
// Nine sets, each a Shadow Pokémon in the middle and up to four other Pokémon in a ring around it,
// clockwise from the top. Every 161 steps each set lowers its Shadow Pokémon's heart gauge by its
// power, which comes from the ring (XD's numbers): 10/27/49/96 for 1-4 Pokémon; +6 for each Pokémon
// whose type is super effective against the next one clockwise, -3 for each not very effective
// (doubled with four); x4/3 if the Shadow Pokémon is super effective against the one it faces (the
// top), x2/3 if not very effective. A set of four with no types in common, each super effective
// against the next, has perfect flow; with two or more such sets, each gets a bonus. When a Shadow
// Pokémon's gauge is empty it can be purified there. XD's Shadow Lugia is only purified in the chamber:
// at once, as soon as it's in a set with all nine sets at maximum tempo (four in the ring, each super
// effective against the next; no Shadow Pokémon needed in the others).

#define PURIFY_CHAMBER_SETS   9
#define PURIFY_CHAMBER_RING   4
#define PURIFY_CHAMBER_STEPS  161

struct PurifyChamberSet
{
    struct BoxPokemon shadow;
    struct BoxPokemon ring[PURIFY_CHAMBER_RING];   // top, right, bottom, left
};

#define PURIFY_CHAMBER_MAGIC 0x50434831   // "PCH1"
struct PurifyChamberSave
{
    u32 magic;
    u16 steps;
    u16 unused;
    struct PurifyChamberSet sets[PURIFY_CHAMBER_SETS];
};

extern struct PurifyChamberSave gPurifyChamber;

void ClearPurifyChamber(void);
void PurifyChamber_Loaded(bool32 ok);
void PurifyChamber_OnStep(void);

u32 GetPurifyChamberSetPower(u32 setId);
bool32 CanPurifyInChamber(u32 setId);   // its Shadow Pokémon's heart is open (and, for Lugia, every set is full)

// the PC's menu
void ShowPurifyChamber(void);           // special: from the PC (returns to the field)
void RemapPCMultichoiceResult(void);    // special: the PC menu's choice, whichever rows it has
bool32 PlayerHasPurifyChamber(void);

#endif // GUARD_PURIFY_CHAMBER_H
