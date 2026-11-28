#ifndef GUARD_BW_DAYCARE_H
#define GUARD_BW_DAYCARE_H

// Pokémon World: Pokémon Black's Day Care (Route 3), its Eggs and their hatching, for Unova
// (src/bw_daycare.c). It keeps its two Pokémon in our Day Care's storage (gSaveBlock1Ptr->daycare)
// and its Egg-waiting state in FLAG_PENDING_DAYCARE_EGG; the rules are Black's.

u8 BwDaycare_Count(void);                       // 0x0200bcb8: Pokémon in it
bool8 BwDaycare_EggWaiting(void);               // 0x0200bca0
void BwDaycare_GiveEgg(void);                   // 0x021c32f4 (script 0xEC)
void BwDaycare_RejectEgg(void);                 // 0x021c335c (0xED)
u8 BwDaycare_Compatibility(void);               // 0x021c34c4 (0xEF): 0, 20, 50 or 70
void BwDaycare_Deposit(u8 partySlot);           // 0x021c3204 (0xF0)
void BwDaycare_Withdraw(u8 slot);               // 0x021c3270 (0xF1)
struct BoxPokemon *BwDaycare_Mon(u8 slot);      // 0x021c34f8: an empty or bad slot gives slot 0's
u16 BwDaycare_NewLevel(u8 slot);                // 0x021c341c (0xF4)
u16 BwDaycare_LevelGain(u8 slot);               // 0x021c3490 (0xF5)
u16 BwDaycare_Cost(u8 slot);                    // 0x021c34b4 (0xF6)
u16 BwDaycare_GenderClass(u16 mode, u8 slot);   // 0x0215d14c (0x251)
void BwDaycare_OnStep(void);                    // 0x021c3378: every step in Unova
bool8 BwDaycare_EggCycleStep(void);             // 0x0218aad0 + 0x0218ab0c: TRUE = an Egg is ready (Black runs global script 2250)
void BwSeasonForms(void);                       // 0x0216aae4: the party's Deerling and Sawsbuck take this season's form

#endif // GUARD_BW_DAYCARE_H
