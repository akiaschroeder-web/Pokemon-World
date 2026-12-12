#ifndef GUARD_UNOVA_TIME_SKIP_H
#define GUARD_UNOVA_TIME_SKIP_H

// Pokémon World: Unova's time skip. Once any three regions' Leagues are cleared (Unova's own counts;
// Johto's counts for Kanto too: they share the Indigo League), Unova is closed to planes and trains
// and the ship from One Island goes to Virbank instead: boarding it sets FLAG_PW_UNOVA_TIME_SKIP, and
// from then on there is only Black 2's Unova (the Unova2_* maps). A warp into Black's Unova goes to
// Black 2's map of the same name, or to its town's Pokémon Center.

struct ScriptContext;

u32 UnovaTimeSkip_ClearedLeagues(void);
bool32 UnovaTimeSkip_IsReady(void);      // three Leagues cleared: the skip can happen
bool32 UnovaTimeSkip_IsActive(void);     // it happened
bool32 UnovaTimeSkip_IsPending(void);    // ready but not yet happened: Unova's planes and trains are off
bool32 UnovaTimeSkip_RedirectWarp(struct WarpData *warp);
void UnovaTimeSkip_Begin(void);          // boarding the ship: the switch, and the saved warps fixed
const u8 *UnovaTimeSkip_FrameScript(void);
bool8 UnovaTimeSkip_SpecialPending(void); // specialvar
bool32 UnovaTimeSkip_OpeningPending(void);   // Black 2's opening in Aspertia isn't done yet
bool32 UnovaTimeSkip_HoldsRoadScenes(void);  // on the Virbank-Aspertia road before it: no story scenes
struct ObjectEventTemplate;
bool32 UnovaTimeSkip_HidesObject(const struct ObjectEventTemplate *template);
bool32 UnovaTimeSkip_BlocksFly(void);

#endif // GUARD_UNOVA_TIME_SKIP_H
