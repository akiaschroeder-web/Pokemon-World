// Pokémon World: Poké Ball gifts.
// - After a Safari Zone trip (any of them: Kanto both versions, Johto, Hoenn, the Great Marsh), the gate's clerk
//   gives 2 Safari Balls for each Pokémon caught there, up to 30.
// - A Bug-Catching Contest win: 5 Sport Balls at the National Park gate (the contest takes its own back).
// Both wait in gPwExtraSave until the player stands in the gate (PW_StoryFrameScript), so every way out of the
// zone works, the warps too. The Strange Ball's blueprint and Silph Co. are in data/scripts/pw_balls.inc.
#include "global.h"
#include "event_data.h"
#include "pw_balls.h"
#include "pw_extra_save.h"
#include "script.h"
#include "constants/map_groups.h"
#include "constants/vars.h"

extern const u8 PW_Balls_EventScript_SafariReward[];
extern const u8 PW_Balls_EventScript_SportReward[];

#define SAFARI_BALLS_PER_CATCH 2
#define SAFARI_BALLS_MAX       30

void PW_SafariZoneDone(u8 caught)
{
    u32 n = caught * SAFARI_BALLS_PER_CATCH;
    gPwExtraSave.safariReward = (n > SAFARI_BALLS_MAX) ? SAFARI_BALLS_MAX : n;
}

void PW_BugContestWon(void)
{
    gPwExtraSave.sportReward = 5;
}

const u8 *PW_BallsFrameScript(u16 map)
{
    if (gPwExtraSave.safariReward != 0 && !FlagGet(FLAG_SYS_SAFARI_MODE)
     && (map == MAP_FUCHSIA_CITY_SAFARI_ZONE_ENTRANCE || map == MAP_FUCHSIA_CITY_SAFARI_ZONE_ENTRANCE_HNS
      || map == MAP_SAFARI_ZONE_GATE_SAFARI_ZONE_ENTRANCE_HNS || map == MAP_ROUTE121_SAFARI_ZONE_ENTRANCE
      || map == MAP_PASTORIA_CITY_GREAT_MARSH_GATE))
        return PW_Balls_EventScript_SafariReward;
    if (gPwExtraSave.sportReward != 0 && !FlagGet(FLAG_SYS_BUG_CONTEST_MODE) && map == MAP_GATE_NATIONAL_PARK_HNS)
        return PW_Balls_EventScript_SportReward;
    return NULL;
}

// callnative: VAR_0x8004 the Safari Balls (or, if none, the Sport Balls) owed, VAR_0x8005 the Pokémon caught;
// the debt's paid
void PW_BallsTakeReward(struct ScriptContext *ctx)
{
    if (gPwExtraSave.safariReward != 0)
    {
        gSpecialVar_0x8004 = gPwExtraSave.safariReward;
        gSpecialVar_0x8005 = gPwExtraSave.safariReward / SAFARI_BALLS_PER_CATCH;
        gPwExtraSave.safariReward = 0;
    }
    else
    {
        gSpecialVar_0x8004 = gPwExtraSave.sportReward;
        gPwExtraSave.sportReward = 0;
    }
}

// callnative (data/scripts/pw_silph.inc): later Kanto's Silph Co. elevator: VAR_0x8005 the floor it's on (FireRed's
// elevator numbers: 4 is 1F, 14 is 11F), from where the player got in, until it moves (FLAG_TEMP_2)
void PW_SilphElevatorFloor(struct ScriptContext *ctx)
{
    if (!FlagGet(FLAG_TEMP_2))
    {
        bool32 top = gSaveBlock1Ptr->dynamicWarp.mapGroup == MAP_GROUP(MAP_SILPH_CO_11F_HNS)
                  && gSaveBlock1Ptr->dynamicWarp.mapNum == MAP_NUM(MAP_SILPH_CO_11F_HNS);
        VarSet(VAR_ELEVATOR_FLOOR, top ? 14 : 4);
    }
    gSpecialVar_0x8005 = VarGet(VAR_ELEVATOR_FLOOR);
}
