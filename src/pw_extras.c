// Pokémon World: the Game Corners' coin press, Giant Chasm's Booster Energies and the Battle Frontier's extra
// Battle Points clerk (data/scripts/pw_extras.inc; placed by tools/pokemon_world/extras_world.py)
#include "global.h"
#include "coins.h"
#include "evolution_scene.h"
#include "main.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/species.h"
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

// Celio's machine, once it holds the Ruby and the Sapphire: a pseudo trade that evolves the party Pokemon in
// VAR_0x8004 if a trade would (held items and all). Karrablast and Shelmet get each other as the stand-in partner.
static struct Pokemon sCelioPartner;

static struct Pokemon *CelioPartner(struct Pokemon *mon)
{
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);

    ZeroMonData(&sCelioPartner);
    if (species == SPECIES_KARRABLAST || species == SPECIES_SHELMET)
    {
        enum Species other = (species == SPECIES_KARRABLAST) ? SPECIES_SHELMET : SPECIES_KARRABLAST;
        SetMonData(&sCelioPartner, MON_DATA_SPECIES, &other);
        return &sCelioPartner;
    }
    return NULL;
}

// VAR_RESULT: the species it would become, or SPECIES_NONE; STR_VAR_1: its nickname
void PW_CelioTradeEvoCheck(struct ScriptContext *ctx)
{
    struct Pokemon *mon;

    gSpecialVar_Result = SPECIES_NONE;
    if (gSpecialVar_0x8004 >= PARTY_SIZE)
        return;
    mon = &gPlayerParty[gSpecialVar_0x8004];
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
        return;
    GetMonNickname(mon, gStringVar1);
    gSpecialVar_Result = GetEvolutionTargetSpecies(mon, EVO_MODE_TRADE, ITEM_NONE, CelioPartner(mon), NULL, CHECK_EVO);
}

void PW_CelioTradeEvolve(struct ScriptContext *ctx)
{
    struct Pokemon *mon;
    enum Species target;
    u32 slot = gSpecialVar_0x8004;

    if (slot >= PARTY_SIZE)
        return;
    mon = &gPlayerParty[slot];
    target = GetEvolutionTargetSpecies(mon, EVO_MODE_TRADE, ITEM_NONE, CelioPartner(mon), NULL, CHECK_EVO);
    if (target == SPECIES_NONE)
        return;
    ctx->waitAfterCallNative = TRUE;
    GetEvolutionTargetSpecies(mon, EVO_MODE_TRADE, ITEM_NONE, CelioPartner(mon), NULL, DO_EVO);   // uses up a held item
    gCB2_AfterEvolution = CB2_ReturnToFieldContinueScript;
    BeginEvolutionScene(mon, target, FALSE, slot);
    ScriptContext_Stop();
}
