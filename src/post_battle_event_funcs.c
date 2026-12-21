#include "global.h"
#include "main.h"
#include "credits.h"
#include "event_data.h"
#include "hall_of_fame.h"
#include "hall_of_fame_frlg.h"
#include "load_save.h"
#include "overworld.h"
#include "regions.h"
#include "pokemon_world.h"
#include "ribbons_gen4.h"
#include "script_pokemon_util.h"
#include "tv.h"
#include "bw_script.h"
#include "constants/heal_locations.h"

int GameClear(void)
{
    int i;
    bool32 ribbonGet;
    struct RibbonCounter {
        u8 partyIndex;
        u8 count;
    } ribbonCounts[6];

    HealPlayerParty();

    // Pokémon World: each region keeps its own game-clear flag (PW_GetGameClearFlag); Hoenn's is FLAG_SYS_GAME_CLEAR
    if (FlagGet(PW_GetGameClearFlag()) == TRUE)
    {
        gHasHallOfFameRecords = TRUE;
    }
    else
    {
        gHasHallOfFameRecords = FALSE;
        FlagSet(PW_GetGameClearFlag());
    }

    if (GetGameStat(GAME_STAT_FIRST_HOF_PLAY_TIME) == 0)
        SetGameStat(GAME_STAT_FIRST_HOF_PLAY_TIME, (gSaveBlock2Ptr->playTimeHours << 16) | (gSaveBlock2Ptr->playTimeMinutes << 8) | gSaveBlock2Ptr->playTimeSeconds);

    SetContinueGameWarpStatus();

    // Pokémon World: after Johto's Hall of Fame (Heart & Soul's), continue at home in New Bark Town
    if (IsHnsMapGroup(gSaveBlock1Ptr->location.mapGroup))
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_NEW_BARK_TOWN_PLAYERS_HOUSE_2F_HNS);
    else if (GetCurrentRegion() == REGION_SINNOH)   // Pokémon World: after Sinnoh's, at home in Twinleaf
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_TWINLEAF_TOWN);
    else if (gSaveBlock2Ptr->playerGender == MALE)
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F);
    else
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_LITTLEROOT_TOWN_MAYS_HOUSE_2F);

    // Pokémon World: Sinnoh's Hall of Fame gives the Sinnoh Champ Ribbon (Gen IV) instead of
    // Hoenn's Champion Ribbon; Unova's Champion ribbon comes from beating N or Alder.
    if (GetCurrentRegion() == REGION_SINNOH || GetCurrentRegion() == REGION_UNOVA)
    {
        if (GetCurrentRegion() == REGION_SINNOH)
            GiveGen4RibbonToParty(RIBBON_G4_SINNOH_CHAMPION);
        SetMainCallback2(CB2_DoHallOfFameScreen);
        return 0;
    }

    ribbonGet = FALSE;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];

        ribbonCounts[i].partyIndex = i;
        ribbonCounts[i].count = 0;

        if (GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES)
         && !GetMonData(mon, MON_DATA_SANITY_IS_EGG)
         && !GetMonData(mon, MON_DATA_CHAMPION_RIBBON))
        {
            u8 val[1] = {TRUE};
            SetMonData(mon, MON_DATA_CHAMPION_RIBBON, val);
            ribbonCounts[i].count = GetRibbonCount(mon);
            ribbonGet = TRUE;
        }
    }

    if (ribbonGet == TRUE)
    {
        IncrementGameStat(GAME_STAT_RECEIVED_RIBBONS);
        FlagSet(FLAG_SYS_RIBBON_GET);

        for (i = 1; i < 6; i++)
        {
            if (ribbonCounts[i].count > ribbonCounts[0].count)
            {
                struct RibbonCounter prevBest = ribbonCounts[0];
                ribbonCounts[0] = ribbonCounts[i];
                ribbonCounts[i] = prevBest;
            }
        }

        if (ribbonCounts[0].count > NUM_CUTIES_RIBBONS)
        {
            TryPutSpotTheCutiesOnAir(&gParties[B_TRAINER_PLAYER][ribbonCounts[0].partyIndex], MON_DATA_CHAMPION_RIBBON);
        }
    }

    SetMainCallback2(CB2_DoHallOfFameScreen);
    return 0;
}

bool8 SetCB2WhiteOut(void)
{
    SetMainCallback2(CB2_WhiteOut);
    return FALSE;
}

bool8 EnterHallOfFame(void)
{
    bool8 ribbonState;
    bool8 *r7;
    int i;
    bool8 gaveAtLeastOneRibbon;
    HealPlayerParty();
    // Pokémon World: FireRed's Kanto and Galar run this one; each keeps its own game-clear flag
    if (FlagGet(PW_GetGameClearFlag()) == TRUE)
    {
        gHasHallOfFameRecords = TRUE;
    }
    else
    {
        gHasHallOfFameRecords = FALSE;
        FlagSet(PW_GetGameClearFlag());
    }
    // FireRed's FLAG_KT_IS_CHAMPION is set by Celio at One Island (end of the Sevii
    // trek), as in FireRed: until then the League is closed because Lorelei is away
    if (GetGameStat(GAME_STAT_FIRST_HOF_PLAY_TIME) == 0)
    {
        SetGameStat(GAME_STAT_FIRST_HOF_PLAY_TIME, (gSaveBlock2Ptr->playTimeHours << 16) | (gSaveBlock2Ptr->playTimeMinutes << 8) | gSaveBlock2Ptr->playTimeSeconds);
    }
    SetContinueGameWarpStatus();
    // Pokémon World: Galar's League continues in Galar (its script's respawn), Unova's at home (Black: the
    // house in Nuvema; Black 2: Aspertia), FireRed's in Pallet Town
    if (GetCurrentRegion() == REGION_GALAR)
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_SWSH_1);
    else if (GetCurrentRegion() == REGION_UNOVA)
        SetContinueGameWarpToHealLocation(BwScript_IsB2() ? HEAL_LOCATION_UNOVA2_ASPERTIA_CITY : HEAL_LOCATION_NUVEMA_TOWN);
    else
        SetContinueGameWarpToHealLocation(HEAL_LOCATION_PALLET_TOWN);
    gaveAtLeastOneRibbon = FALSE;
    for (i = 0, r7 = &ribbonState; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SANITY_HAS_SPECIES) && !GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SANITY_IS_EGG))
        {
            if (!GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_CHAMPION_RIBBON))
            {
                *r7 = TRUE;
                SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_CHAMPION_RIBBON, &ribbonState);
                gaveAtLeastOneRibbon = TRUE;
            }
        }
    }
    if (gaveAtLeastOneRibbon == TRUE)
    {
        IncrementGameStat(GAME_STAT_RECEIVED_RIBBONS);
        FlagSet(FLAG_SYS_RIBBON_GET);
    }
    SetMainCallback2(CB2_DoHallOfFameScreenFrlg);
    return FALSE;
}
