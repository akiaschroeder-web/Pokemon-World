// Pokémon World: the TM salesmen, one in every Poké Mart and every Pokémon Center with a shop counter
// (placed by tools/pokemon_world/story_world.py; data/scripts/pw_tm_shop.inc). Each sells every TM the player
// has had (gPwExtraSave.tmsSeen, kept by AddBagItem, or in the bag now), at its usual price, but the ones
// only a special shop sells for coins or Battle Points: those stay there.
#include "global.h"
#include "event_data.h"
#include "item.h"
#include "pw_extra_save.h"
#include "script.h"
#include "shop.h"
#include "constants/items.h"

STATIC_ASSERT(NUM_TECHNICAL_MACHINES <= PW_TMS_SEEN_BYTES * 8, PwTmsSeenTooSmall);

// the Game Corners' prizes (FireRed's Celadon, Mauville, Veilstone) and Black's Battle Subway BP counter
static const u16 sSpecialShopTms[] = {
    ITEM_TM13, ITEM_TM23, ITEM_TM24, ITEM_TM30, ITEM_TM35, ITEM_TM_DOUBLE_TEAM, ITEM_TM_PSYCHIC,
    ITEM_TM97, ITEM_TM101, ITEM_TM87, ITEM_TM88, ITEM_TM98, ITEM_TM103, ITEM_TM106, ITEM_TM107, ITEM_TM64, ITEM_TM77,
};

static EWRAM_DATA u16 sTmShopItems[NUM_TECHNICAL_MACHINES + 1] = {0};

static bool32 IsSpecialShopTm(u16 item)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sSpecialShopTms); i++)
    {
        if (sSpecialShopTms[i] == item)
            return TRUE;
    }
    return FALSE;
}

static u32 BuildTmShop(void)
{
    u32 tm, n = 0;
    for (tm = 1; tm <= NUM_TECHNICAL_MACHINES; tm++)
    {
        u16 item = GetTMHMItemId(tm);
        if (item == ITEM_NONE || IsSpecialShopTm(item))
            continue;
        if ((gPwExtraSave.tmsSeen[(tm - 1) / 8] & (1 << ((tm - 1) % 8))) || CheckBagHasItem(item, 1))
            sTmShopItems[n++] = item;
    }
    sTmShopItems[n] = ITEM_NONE;
    return n;
}

// callnative: VAR_RESULT how many TMs the salesman has for the player
void PW_TmShopCount(struct ScriptContext *ctx)
{
    gSpecialVar_Result = BuildTmShop();
}

// special + waitstate: his shop
void PW_TmShopOpen(void)
{
    BuildTmShop();
    CreatePokemartMenu(sTmShopItems);
}
