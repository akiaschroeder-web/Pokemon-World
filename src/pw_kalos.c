// Pokémon World: the Kalos update in Johto (Team MZ, the Royale, Hyperspace Johto).
// The story and its battles are written in tools/pokemon_world/kalos_script; its trainers are made by
// tools/pokemon_world/kalos_trainers.py, its people and the Royale's spots placed by
// tools/pokemon_world/kalos_world.py. Scripts: data/scripts/pw_kalos.inc (the story) and pw_kalos_world.inc
// (generated: the Royale's Trainers).
#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "event_data.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "string_util.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/pw_kalos.h"
#include "constants/songs.h"
#include "constants/vars.h"
#include "constants/characters.h"

// ---------------------------------------------------------------------------------------------
// Who's who: {FRIEND} is Taunie, or Urbain if the player is Paxton; {HERO} is Paxton, or Harmony if the
// player is Paxton; {CHAMP} is Calem, or Serena if the player is Calem.

static bool32 PlayerIsPaxton(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_PAXTON;
}

static bool32 PlayerIsCalem(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_CALEM;
}

u16 PW_KalosGfxId(u16 graphicsId)
{
    switch (graphicsId)
    {
    case OBJ_EVENT_GFX_PW_KALOS_FRIEND:
        return PlayerIsPaxton() ? OBJ_EVENT_GFX_PW_KALOS_URBAIN : OBJ_EVENT_GFX_PW_KALOS_TAUNIE;
    case OBJ_EVENT_GFX_PW_KALOS_HERO:
        return PlayerIsPaxton() ? OBJ_EVENT_GFX_PW_KALOS_HARMONY_NPC : OBJ_EVENT_GFX_PW_KALOS_PAXTON_NPC;
    case OBJ_EVENT_GFX_PW_KALOS_CHAMP:
        return PlayerIsCalem() ? OBJ_EVENT_GFX_PW_KALOS_SERENA_NPC : OBJ_EVENT_GFX_PW_KALOS_CALEM_NPC;
    }
    return graphicsId;
}

// special: STR_VAR_1 {FRIEND}, STR_VAR_2 {HERO}, STR_VAR_3 {CHAMP}
void PW_KalosBufferNames(void)
{
    StringCopy(gStringVar1, PlayerIsPaxton() ? COMPOUND_STRING("URBAIN") : COMPOUND_STRING("TAUNIE"));
    StringCopy(gStringVar2, PlayerIsPaxton() ? COMPOUND_STRING("HARMONY") : COMPOUND_STRING("PAXTON"));
    StringCopy(gStringVar3, PlayerIsCalem() ? COMPOUND_STRING("SERENA") : COMPOUND_STRING("CALEM"));
}

// ---------------------------------------------------------------------------------------------
// The Royale: 50 Trainers, two per rank from Z; the rank is how many pairs, in order, are both beaten
// (0 = Z ... 25 = A). Their defeat flags are the first 50 Kalos trainer flags.

static const u8 sRankLetters[] = _("ZYXWVUTSRQPONMLKJIHGFEDCBA");

static bool32 RoyaleBeaten(u32 i)
{
    return FlagGet(FLAG_KALOS_TRAINERS_START + i);
}

static u32 Rank(void)
{
    u32 r = 0;

    while (r < ROYALE_RANKS && RoyaleBeaten(2 * r) && RoyaleBeaten(2 * r + 1))
        r++;
    return r;
}

static void BufferRank(u32 rank)
{
    gStringVar3[0] = sRankLetters[rank];
    gStringVar3[1] = EOS;
}

// specialvar: the player's rank (0 = Z ... 25 = A)
u16 PW_KalosRank(void)
{
    return Rank();
}

// specialvar (VAR_0x8004 = the Trainer): ROYALE_NOT_YET (STR_VAR_3 their rank), _READY or _BEATEN
u16 PW_KalosRoyaleState(void)
{
    u32 i = gSpecialVar_0x8004;

    if (RoyaleBeaten(i))
        return ROYALE_BEATEN;
    if (i / 2 > Rank())
    {
        BufferRank(i / 2);
        return ROYALE_NOT_YET;
    }
    return ROYALE_READY;
}

// special, after beating Trainer VAR_0x8004: VAR_0x8005 the rank-up to show (STR_VAR_3 the new rank),
// VAR_0x8006 the call that comes after it
void PW_KalosRoyaleAfterWin(void)
{
    u32 i = gSpecialVar_0x8004, r = Rank(), n;

    gSpecialVar_0x8005 = ROYALE_RANKUP_NONE;
    gSpecialVar_0x8006 = ROYALE_CALL_NONE;
    if (r > 0 && !FlagGet(FLAG_KALOS_RANK_SHOWN + r))
    {
        for (n = 1; n <= r; n++)
            FlagSet(FLAG_KALOS_RANK_SHOWN + n);
        BufferRank(r);
        if (r == ROYALE_RANKS)
            gSpecialVar_0x8005 = ROYALE_RANKUP_A;
        else if (r == ROYALE_RANK_J)
            gSpecialVar_0x8005 = ROYALE_RANKUP_MEGA;
        else
            gSpecialVar_0x8005 = ROYALE_RANKUP;
    }
    if (i / 2 == ROYALE_RANK_P && !FlagGet(FLAG_KALOS_CALL_LIDA))
    {
        FlagSet(FLAG_KALOS_CALL_LIDA);
        gSpecialVar_0x8006 = ROYALE_CALL_LIDA;
    }
    else if (i / 2 == ROYALE_RANK_H && !FlagGet(FLAG_KALOS_CALL_NAVEEN))
    {
        FlagSet(FLAG_KALOS_CALL_NAVEEN);
        gSpecialVar_0x8006 = ROYALE_CALL_NAVEEN;
    }
}

// ---------------------------------------------------------------------------------------------
// People and triggers (computed flags: "hidden" for a person, "fires" for a trigger)

bool8 PW_KalosVisFlag(u16 id)
{
    switch (id)
    {
    case FLAG_KALOS_VIS_ROYALE:
        return !FlagGet(FLAG_KALOS_JOINED);
    case FLAG_KALOS_VIS_STREET_FRIEND:
        return !FlagGet(FLAG_KALOS_STREET_SCENE);
    case FLAG_KALOS_TRIG_MEET:
        // after Johto's Indigo League, with the Radio Tower freed
        return FlagGet(FLAG_HNS_IS_CHAMPION) && VarGet(VAR_GOLDENROD_CITY_STATE) >= 10
            && !FlagGet(FLAG_KALOS_MET_FRIEND);
    case FLAG_KALOS_VIS_ROOM_KORRINA:
        return !FlagGet(FLAG_KALOS_ROOM_INTRO);
    case FLAG_KALOS_VIS_ROOM_HERO:
        return FlagGet(FLAG_KALOS_RANK_A_ROOM) && !FlagGet(FLAG_KALOS_ROOF_DONE);
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// Music (src/pokemon.c GetBattleBGM): 0 if not one of the Kalos update's battles.
// The recorded tracks are MUS_STREAM_KALOS_* (X/Y) and MUS_STREAM_ZA_* (Legends: Z-A), from
// tools/pokemon_world/streamed_music.py. Xerneas, Yveltal and the mythicals are in GetPwLegendaryBGM (src/pokemon.c),
// since they play wherever those Pokémon are met, scripted battles included.
// Each story trainer's song is in src/data/pw_kalos_trainers.h (tools/pokemon_world/kalos_trainers.py); the Royale's
// trainers keep Johto's trainer music.
#include "data/pw_kalos_trainers.h"

u16 PW_KalosBattleMusic(void)
{
    u32 i;

    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_TRAINER_HILL))
        return 0;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return 0;   // wild battles in Hyperspace Johto: MUS_STREAM_ZA_VS_WILD, once its maps are in
    for (i = 0; sKalosTrainerMusic[i].trainerId != TRAINER_NONE; i++)
    {
        if (sKalosTrainerMusic[i].trainerId == TRAINER_BATTLE_PARAM.opponentA)
            return sKalosTrainerMusic[i].song;
    }
    return 0;
}
