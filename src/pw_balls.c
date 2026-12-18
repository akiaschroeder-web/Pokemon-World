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
#include "item.h"
#include "pokemon.h"
#include "shop.h"
#include "string_util.h"
#include "constants/items.h"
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

// Kurt (Azalea Town), as in HeartGold: give him the Apricorns of one colour and he has the Balls ready the next day.
// gPwExtraSave.kurtApricorn: 1 + the colour he's working on (0: nothing); FLAG_DAILY_PW_KURT: not ready yet.
static const u16 sKurtApricorns[][2] = {
    {ITEM_RED_APRICORN,    ITEM_LEVEL_BALL},
    {ITEM_BLUE_APRICORN,   ITEM_LURE_BALL},
    {ITEM_YELLOW_APRICORN, ITEM_MOON_BALL},
    {ITEM_GREEN_APRICORN,  ITEM_FRIEND_BALL},
    {ITEM_PINK_APRICORN,   ITEM_LOVE_BALL},
    {ITEM_WHITE_APRICORN,  ITEM_FAST_BALL},
    {ITEM_BLACK_APRICORN,  ITEM_HEAVY_BALL},
};

static u16 KurtCount(void)
{
    return gPwExtraSave.kurtCount[0] | (gPwExtraSave.kurtCount[1] << 8);
}

// callnative: VAR_RESULT 0 nothing to collect, 1 still working, 2 ready (VAR_0x8005 the Ball, VAR_0x8006 how many);
// with nothing to collect, VAR_0x8007 is TRUE if the player has any Apricorn
void PW_KurtApricornState(struct ScriptContext *ctx)
{
    u32 i;
    u32 k = gPwExtraSave.kurtApricorn;

    gSpecialVar_0x8007 = FALSE;
    for (i = 0; i < ARRAY_COUNT(sKurtApricorns); i++)
        if (CheckBagHasItem(sKurtApricorns[i][0], 1))
            gSpecialVar_0x8007 = TRUE;
    if (k == 0 || k > ARRAY_COUNT(sKurtApricorns) || KurtCount() == 0)
    {
        gSpecialVar_Result = 0;
        return;
    }
    gSpecialVar_0x8005 = sKurtApricorns[k - 1][1];
    gSpecialVar_0x8006 = KurtCount();
    gSpecialVar_Result = FlagGet(FLAG_DAILY_PW_KURT) ? 1 : 2;
}

// callnative: VAR_0x8004 the Apricorn chosen: Kurt takes them all. VAR_RESULT how many (0: none), VAR_0x8005 the Ball
void PW_KurtTakeApricorns(struct ScriptContext *ctx)
{
    u32 i;
    u16 n;

    gSpecialVar_Result = 0;
    for (i = 0; i < ARRAY_COUNT(sKurtApricorns); i++)
    {
        if (sKurtApricorns[i][0] != gSpecialVar_0x8004)
            continue;
        n = CountTotalItemQuantityInBag(sKurtApricorns[i][0]);
        if (n == 0)
            return;
        RemoveBagItem(sKurtApricorns[i][0], n);
        gPwExtraSave.kurtApricorn = i + 1;
        gPwExtraSave.kurtCount[0] = n & 0xFF;
        gPwExtraSave.kurtCount[1] = n >> 8;
        FlagSet(FLAG_DAILY_PW_KURT);
        gSpecialVar_Result = n;
        gSpecialVar_0x8005 = sKurtApricorns[i][1];
        return;
    }
}

// callnative: the finished Balls into the bag. VAR_RESULT FALSE if they don't fit (Kurt keeps them)
void PW_KurtGiveBalls(struct ScriptContext *ctx)
{
    u32 k = gPwExtraSave.kurtApricorn;
    u16 n = KurtCount();

    gSpecialVar_Result = FALSE;
    if (k == 0 || k > ARRAY_COUNT(sKurtApricorns) || !CheckBagHasSpace(sKurtApricorns[k - 1][1], n))
        return;
    AddBagItem(sKurtApricorns[k - 1][1], n);
    gPwExtraSave.kurtApricorn = 0;
    gPwExtraSave.kurtCount[0] = gPwExtraSave.kurtCount[1] = 0;
    gSpecialVar_Result = TRUE;
}

// Two Island's evolution-item merchant: the items that evolve the Pokémon in the party (used on them, or held while
// levelling or trading). special + waitstate; VAR_RESULT FALSE if there are none
static EWRAM_DATA u16 sEvoMerchantItems[64] = {0};
static void EvoMerchantAdd(u32 *n, u16 item)
{
    u32 i;
    // (no price: not for sale, like the Isle of Armor's scrolls)
    if (item == ITEM_NONE || item >= ITEMS_COUNT || GetItemPrice(item) == 0 || *n >= ARRAY_COUNT(sEvoMerchantItems) - 1)
        return;
    for (i = 0; i < *n; i++)
        if (sEvoMerchantItems[i] == item)
            return;
    sEvoMerchantItems[(*n)++] = item;
}

bool32 PW_EvoMerchantList(void)
{
    u32 n = 0, p, e, c;

    for (p = 0; p < PARTY_SIZE; p++)
    {
        enum Species species = GetMonData(&gPlayerParty[p], MON_DATA_SPECIES);
        const struct Evolution *evos;
        if (species == SPECIES_NONE || GetMonData(&gPlayerParty[p], MON_DATA_IS_EGG))
            continue;
        evos = GetSpeciesEvolutions(species);
        if (evos == NULL)
            continue;
        for (e = 0; evos[e].method != EVOLUTIONS_END; e++)
        {
            if (evos[e].method == EVO_ITEM)
                EvoMerchantAdd(&n, evos[e].param);
            for (c = 0; evos[e].params != NULL && evos[e].params[c].condition != CONDITIONS_END; c++)
            {
                if (evos[e].params[c].condition == IF_HOLD_ITEM)   // (Gimmighoul Coins: the Game Corners' coin press)
                    EvoMerchantAdd(&n, evos[e].params[c].arg1);
            }
        }
    }
    sEvoMerchantItems[n] = ITEM_NONE;
    return n != 0;
}

void PW_EvoMerchantShop(void)
{
    CreatePokemartMenu(sEvoMerchantItems);
}

// callnative: VAR_RESULT TRUE if a Pokémon in the party evolves with an item (and the list is ready)
void PW_EvoMerchantCheck(struct ScriptContext *ctx)
{
    gSpecialVar_Result = PW_EvoMerchantList();
}
