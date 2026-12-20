// Pokémon World: the START menu's DEVICES - what each region gave the player to carry (the Pokégear in Johto,
// the PokéNav in Hoenn, the Pokétch in Sinnoh, the Xtransceiver in Unova). The list and what each one does is
// data/scripts/pw_devices.inc; this file says which the player has and answers the script.

#include "global.h"
#include "event_data.h"
#include "event_scripts.h"
#include "field_player_avatar.h"
#include "item.h"
#include "main.h"
#include "overworld.h"
#include "palette.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pokenav.h"
#include "random.h"
#include "rtc.h"
#include "script.h"
#include "string_util.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/vars.h"

enum { DEVICE_POKEGEAR, DEVICE_POKENAV, DEVICE_POKETCH, DEVICE_XTRANSCEIVER, DEVICE_COUNT };

static bool32 HasDevice(u32 device)
{
    switch (device)
    {
    case DEVICE_POKEGEAR:
        return FlagGet(FLAG_HNS_RECEIVED_POKENAV);
    case DEVICE_POKETCH:
        return FlagGet(FLAG_SN_RECEIVED_POKENAV);
    case DEVICE_XTRANSCEIVER:
        return CheckBagHasItem(ITEM_XTRANSCEIVER, 1);
    case DEVICE_POKENAV:
        // Mr. Stone's; or a PokéNav that came some other way (the flag all of them share)
        return FlagGet(FLAG_RECEIVED_POKENAV)
            || (FlagGet(FLAG_SYS_POKENAV_GET) && !FlagGet(FLAG_HNS_RECEIVED_POKENAV) && !FlagGet(FLAG_SN_RECEIVED_POKENAV));
    }
    return FALSE;
}

bool32 PW_HasAnyDevice(void)
{
    u32 i;
    for (i = 0; i < DEVICE_COUNT; i++)
        if (HasDevice(i))
            return TRUE;
    return FALSE;
}

// specialvar: has the player device VAR_0x8004?
bool8 PW_HasDevice(void)
{
    return HasDevice(gSpecialVar_0x8004);
}

// special, waitstate: the PokéNav (VAR_0x8004 0), or straight to its phone list (1: the Pokégear's PHONE)
static void CB2_OpenNav(void)
{
    UpdatePaletteFade();
    if (!gPaletteFade.active)
        CB2_InitPokeNavFromScript(gSpecialVar_0x8004 == 1);
}

void PW_OpenNav(void)
{
    SetMainCallback2(CB2_OpenNav);
}

// special: the Pokétch's apps. VAR_0x8004: 0 the time, 1 steps walked, 2 a coin toss (VAR_RESULT), 3 the lead
// Pokémon's friendship (VAR_RESULT 0-3)
void PW_PoketchApp(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u32 v;

    switch (gSpecialVar_0x8004)
    {
    case 0:
        RtcCalcLocalTime();
        ConvertIntToDecimalStringN(gStringVar1, gLocalTime.hours, STR_CONV_MODE_LEADING_ZEROS, 2);
        ConvertIntToDecimalStringN(gStringVar2, gLocalTime.minutes, STR_CONV_MODE_LEADING_ZEROS, 2);
        break;
    case 1:
        ConvertIntToDecimalStringN(gStringVar1, GetGameStat(GAME_STAT_STEPS), STR_CONV_MODE_LEFT_ALIGN, 8);
        break;
    case 2:
        gSpecialVar_Result = Random() % 2;
        break;
    case 3:
        GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        v = GetMonData(mon, MON_DATA_FRIENDSHIP);
        gSpecialVar_Result = v >= 220 ? 3 : v >= 150 ? 2 : v >= 70 ? 1 : 0;
        break;
    }
}

// special: for the Xtransceiver's calls - VAR_RESULT 0: Unova's League not beaten, 1: beaten, 2: later Unova;
// STR_VAR_1 the Unova badges held, STR_VAR_2 the species caught
void PW_XtransceiverCall(void)
{
    u32 i, n = 0;
    for (i = 0; i < 8; i++)
        n += PW_HasBadge(REGION_UNOVA, i) != 0;
    ConvertIntToDecimalStringN(gStringVar1, n, STR_CONV_MODE_LEFT_ALIGN, 1);
    ConvertIntToDecimalStringN(gStringVar2, GetNationalPokedexCount(FLAG_GET_CAUGHT), STR_CONV_MODE_LEFT_ALIGN, 4);
    gSpecialVar_Result = FlagGet(FLAG_PW_UNOVA_TIME_SKIP) ? 2 : PW_IsRegionClear(REGION_UNOVA) ? 1 : 0;
}
