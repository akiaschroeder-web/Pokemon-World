// Pokémon World: the START menu's DEVICES - what each region gave the player to carry (the Pokégear in Johto,
// the PokéNav in Hoenn, the Pokétch in Sinnoh, the Xtransceiver in Unova, the Holo Caster from Team MZ, the Rotom Phone
// in Galar). Calls are src/pw_calls.c. The list and what each one does is
// data/scripts/pw_devices.inc; this file says which the player has and answers the script.

#include "global.h"
#include "event_data.h"
#include "daycare.h"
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
#include "pw_calls.h"
#include "random.h"
#include "rtc.h"
#include "script.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/vars.h"

bool32 PW_OwnsDevice(u32 device)
{
    switch (device)
    {
    case DEVICE_POKEGEAR:
        return FlagGet(FLAG_HNS_RECEIVED_POKENAV);
    case DEVICE_POKETCH:
        return FlagGet(FLAG_SN_RECEIVED_POKENAV);
    case DEVICE_XTRANSCEIVER:
        return CheckBagHasItem(ITEM_XTRANSCEIVER, 1);
    case DEVICE_HOLO_CASTER:
        return FlagGet(FLAG_KALOS_HOLO_CASTER);
    case DEVICE_ROTOM_PHONE:
        return CheckBagHasItem(ITEM_ROTOM_PHONE, 1);
    case DEVICE_POKENAV:
        // Mr. Stone's; or a PokéNav that came some other way (the flag all of them share)
        return FlagGet(FLAG_RECEIVED_POKENAV)
            || (FlagGet(FLAG_SYS_POKENAV_GET) && !FlagGet(FLAG_HNS_RECEIVED_POKENAV) && !FlagGet(FLAG_SN_RECEIVED_POKENAV));
    }
    return FALSE;
}

// the debug menu's toggles
void PW_DebugToggleDevice(u32 device)
{
    static const u16 sItems[DEVICE_COUNT] = {[DEVICE_XTRANSCEIVER] = ITEM_XTRANSCEIVER, [DEVICE_ROTOM_PHONE] = ITEM_ROTOM_PHONE};
    static const u16 sFlags[DEVICE_COUNT] = {[DEVICE_POKEGEAR] = FLAG_HNS_RECEIVED_POKENAV, [DEVICE_POKENAV] = FLAG_RECEIVED_POKENAV,
        [DEVICE_POKETCH] = FLAG_SN_RECEIVED_POKENAV, [DEVICE_HOLO_CASTER] = FLAG_KALOS_HOLO_CASTER};
    bool32 owned = PW_OwnsDevice(device);

    if (sItems[device])
    {
        if (owned)
            RemoveBagItem(sItems[device], 1);
        else
            AddBagItem(sItems[device], 1);
        return;
    }
    if (owned)
        FlagClear(sFlags[device]);
    else
        FlagSet(sFlags[device]);
    // the flag the three PokéNavs share
    if (device != DEVICE_HOLO_CASTER)
    {
        if (FlagGet(FLAG_HNS_RECEIVED_POKENAV) || FlagGet(FLAG_SN_RECEIVED_POKENAV) || FlagGet(FLAG_RECEIVED_POKENAV))
            FlagSet(FLAG_SYS_POKENAV_GET);
        else
            FlagClear(FLAG_SYS_POKENAV_GET);
    }
}

bool32 PW_HasAnyDevice(void)
{
    u32 i;
    for (i = 0; i < DEVICE_COUNT; i++)
        if (PW_OwnsDevice(i))
            return TRUE;
    return FALSE;
}

// specialvar: has the player device VAR_0x8004?
bool8 PW_HasDevice(void)
{
    return PW_OwnsDevice(gSpecialVar_0x8004);
}

// special, waitstate: the PokéNav (VAR_0x8004 0), or straight to its phone list (1: the Pokégear's PHONE)
static void CB2_OpenNav(void)
{
    UpdatePaletteFade();
    if (!gPaletteFade.active)
        CB2_InitPokeNavFromScript(gSpecialVar_0x8004 == 1);
}

static void CB2_OpenDex(void)
{
    UpdatePaletteFade();
    if (gPaletteFade.active)
        return;
    IncrementGameStat(GAME_STAT_CHECKED_POKEDEX);
    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_OpenPokedex);
}

// special, waitstate: the Rotom Phone's POKéDEX
void PW_OpenDex(void)
{
    SetMainCallback2(CB2_OpenDex);
}

void PW_OpenNav(void)
{
    SetMainCallback2(CB2_OpenNav);
}

static u8 *AddNumber(u8 *dst, u32 n)
{
    return ConvertIntToDecimalStringN(dst, n, STR_CONV_MODE_LEFT_ALIGN, 3);
}

// "PIKACHU  Lv. 12   HP 30/35", two to a page
static void PartyStatus(void)
{
    u8 *p = gStringVar4;
    u32 i, n = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        if (n)
            *p++ = n & 1 ? CHAR_NEWLINE : CHAR_PROMPT_CLEAR;
        n++;
        GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        p = StringCopy(p, gStringVar1);
        if (GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        p = StringCopy(p, COMPOUND_STRING("  Lv. "));
        p = AddNumber(p, GetMonData(mon, MON_DATA_LEVEL));
        p = StringCopy(p, COMPOUND_STRING("  HP "));
        p = AddNumber(p, GetMonData(mon, MON_DATA_HP));
        p = StringCopy(p, COMPOUND_STRING("/"));
        p = AddNumber(p, GetMonData(mon, MON_DATA_MAX_HP));
    }
    *p = EOS;
    gSpecialVar_Result = n;
}

static void DayCareStatus(void)
{
    struct DayCare *daycare = &gSaveBlock1Ptr->daycare;
    u8 *p = gStringVar4;
    u32 i, n = 0;

    for (i = 0; i < DAYCARE_MON_COUNT; i++)
    {
        if (GetBoxMonData(&daycare->mons[i].mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        p = StringCopy(p, n++ ? COMPOUND_STRING("\nand ") : COMPOUND_STRING("At the Day Care: "));
        GetBoxMonData(&daycare->mons[i].mon, MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        p = StringCopy(p, gStringVar1);
    }
    if (n == 0)
        StringCopy(p, COMPOUND_STRING("There's nobody at the Day Care."));
    else if (FlagGet(FLAG_PENDING_DAYCARE_EGG))
        StringCopy(p, COMPOUND_STRING(".\pAn Egg has been found!"));
    else
        StringCopy(p, COMPOUND_STRING("."));
}

// special: the Pokétch's apps. VAR_0x8004: 0 the time, 1 steps walked, 2 a coin toss (VAR_RESULT), 3 the lead
// Pokémon's friendship (VAR_RESULT 0-3); written out in gStringVar4: 4 the party's HP (VAR_RESULT how many), 5 the Day Care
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
    case 4:
        PartyStatus();
        break;
    case 5:
        DayCareStatus();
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
