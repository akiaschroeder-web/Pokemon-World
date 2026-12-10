// Pokémon World: the Kalos update in Johto (Team MZ, the Royale, Hyperspace Johto).
// The story and its battles are written in tools/pokemon_world/kalos_script; the maps and trainers are
// still being added.
#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "constants/opponents.h"
#include "constants/songs.h"

// ---------------------------------------------------------------------------------------------
// Music (src/pokemon.c GetBattleBGM): 0 if not one of the Kalos update's battles.
// The recorded tracks are MUS_STREAM_KALOS_* (X/Y) and MUS_STREAM_ZA_* (Legends: Z-A), from
// tools/pokemon_world/streamed_music.py. Xerneas, Yveltal and the mythicals are in GetPwLegendaryBGM (src/pokemon.c),
// since they play wherever those Pokémon are met, scripted battles included.
// Each trainer's row turns on once the trainer exists: the TRAINER_PW_KALOS_* names are the ones the script's
// battles (B() beats in kalos_script) use.

static const struct { u16 trainerId; u16 song; } sKalosTrainerMusic[] = {
#ifdef TRAINER_PW_KALOS_HERO
    {TRAINER_PW_KALOS_HERO, MUS_STREAM_ZA_VS_TAUNIE_FINAL},             // the roof (Part 5)
#endif
#ifdef TRAINER_PW_KALOS_HERO_REMATCH
    {TRAINER_PW_KALOS_HERO_REMATCH, MUS_STREAM_ZA_VS_TAUNIE_FINAL},
#endif
#ifdef TRAINER_PW_KALOS_FRIEND_REMATCH
    {TRAINER_PW_KALOS_FRIEND_REMATCH, MUS_STREAM_ZA_VS_TEAM_MZ},
#endif
#ifdef TRAINER_PW_KALOS_LIDA_REMATCH
    {TRAINER_PW_KALOS_LIDA_REMATCH, MUS_STREAM_ZA_VS_TEAM_MZ},
#endif
#ifdef TRAINER_PW_KALOS_NAVEEN_REMATCH
    {TRAINER_PW_KALOS_NAVEEN_REMATCH, MUS_STREAM_ZA_VS_TEAM_MZ},
#endif
#ifdef TRAINER_PW_KALOS_KORRINA_REMATCH
    {TRAINER_PW_KALOS_KORRINA_REMATCH, MUS_STREAM_ZA_VS_TEAM_MZ},
#endif
#ifdef TRAINER_PW_KALOS_VIOLA                                       // the Hyperspace Gyms (Part 3)
    {TRAINER_PW_KALOS_VIOLA, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_RAMOS
    {TRAINER_PW_KALOS_RAMOS, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_CLEMONT
    {TRAINER_PW_KALOS_CLEMONT, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_KORRINA_MEMORY
    {TRAINER_PW_KALOS_KORRINA_MEMORY, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_GRANT
    {TRAINER_PW_KALOS_GRANT, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_OLYMPIA
    {TRAINER_PW_KALOS_OLYMPIA, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_WULFRIC
    {TRAINER_PW_KALOS_WULFRIC, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_VALERIE
    {TRAINER_PW_KALOS_VALERIE, MUS_STREAM_KALOS_VS_GYM_LEADER},
#endif
#ifdef TRAINER_PW_KALOS_MALVA                                       // the Hyperspace League (Part 4)
    {TRAINER_PW_KALOS_MALVA, MUS_STREAM_KALOS_VS_ELITE_FOUR},
#endif
#ifdef TRAINER_PW_KALOS_SIEBOLD
    {TRAINER_PW_KALOS_SIEBOLD, MUS_STREAM_KALOS_VS_ELITE_FOUR},
#endif
#ifdef TRAINER_PW_KALOS_WIKSTROM
    {TRAINER_PW_KALOS_WIKSTROM, MUS_STREAM_KALOS_VS_ELITE_FOUR},
#endif
#ifdef TRAINER_PW_KALOS_DRASNA
    {TRAINER_PW_KALOS_DRASNA, MUS_STREAM_KALOS_VS_ELITE_FOUR},
#endif
#ifdef TRAINER_PW_KALOS_DIANTHA
    {TRAINER_PW_KALOS_DIANTHA, MUS_STREAM_KALOS_VS_CHAMPION},
#endif
#ifdef TRAINER_PW_KALOS_CHAMP
    {TRAINER_PW_KALOS_CHAMP, MUS_STREAM_KALOS_VS_CHAMPION},
#endif
    {TRAINER_NONE, 0},
};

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
