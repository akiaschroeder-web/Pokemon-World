// Pokémon World: the Kalos update in Johto (Team MZ, the Royale, Hyperspace Johto).
// The story and its battles are written in tools/pokemon_world/kalos_script; its trainers are made by
// tools/pokemon_world/kalos_trainers.py. The maps and scripts are still being added.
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
