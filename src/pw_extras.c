// Pokémon World: the Game Corners' coin press, Giant Chasm's Booster Energies and the Battle Frontier's extra
// Battle Points clerk (data/scripts/pw_extras.inc; placed by tools/pokemon_world/extras_world.py)
#include "global.h"
#include "coins.h"
#include "event_data.h"
#include "item.h"
#include "pw_extras.h"
#include "script.h"
#include "shop.h"
#include "constants/items.h"
#include "constants/pw_story.h"

// a hidden item that isn't there yet: Booster Energy, until the past Paradox Pokémon are out in Giant Chasm
bool32 PW_HiddenItemAway(u32 id)
{
    return id >= PW_BOOSTER_HIDDEN_FIRST && id < PW_BOOSTER_HIDDEN_FIRST + PW_BOOSTER_HIDDEN_COUNT
        && !FlagGet(FLAG_PW_PALDEA_PARADOX);
}

// callnative: VAR_0x8004 Game Coins into as many Gimmighoul Coins. VAR_RESULT 0 done, 1 too few Coins, 2 no room
void PW_CoinPress(struct ScriptContext *ctx)
{
    u16 n = gSpecialVar_0x8004;

    if (GetCoins() < n)
        gSpecialVar_Result = 1;
    else if (!AddBagItem(ITEM_GIMMIGHOUL_COIN, n))
        gSpecialVar_Result = 2;
    else
    {
        RemoveCoins(n);
        gSpecialVar_Result = 0;
    }
}

// special + waitstate: Emboarite, and Booster Energy once it can be found, for Battle Points
void PW_BpClerkShop(void)
{
    static const u16 sItems[] = {ITEM_EMBOARITE, ITEM_BOOSTER_ENERGY, ITEM_NONE};
    static const u16 sItemsBefore[] = {ITEM_EMBOARITE, ITEM_NONE};
    static const u16 sPrices[] = {64, 32};

    CreatePricedMartBuyMenu(FlagGet(FLAG_PW_PALDEA_PARADOX) ? sItems : sItemsBefore, sPrices, TRUE, ScriptContext_Enable);
}
