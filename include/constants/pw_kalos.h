#ifndef GUARD_CONSTANTS_PW_KALOS_H
#define GUARD_CONSTANTS_PW_KALOS_H

// Pokémon World: the Kalos update (src/pw_kalos.c, data/scripts/pw_kalos.inc). Its flags are in constants/flags.h.

// specialvar PW_KalosRoyaleState (VAR_0x8004 = the Royale Trainer, 0-49 in kalos/plan.py's order)
#define ROYALE_NOT_YET      0   // the player's rank is below theirs (STR_VAR_3: their rank)
#define ROYALE_READY        1
#define ROYALE_BEATEN       2

// special PW_KalosRoyaleAfterWin: VAR_0x8005 the rank-up shown (STR_VAR_3: the new rank), VAR_0x8006 the call
#define ROYALE_RANKUP_NONE  0
#define ROYALE_RANKUP       1
#define ROYALE_RANKUP_MEGA  2   // Rank J: the Mega Evolution note
#define ROYALE_RANKUP_A     3
#define ROYALE_CALL_NONE    0
#define ROYALE_CALL_LIDA    1   // the first Rank P win
#define ROYALE_CALL_NAVEEN  2   // the first Rank H win

#define ROYALE_TRAINERS     50
#define ROYALE_RANKS        25  // Z..B; reaching the 25th completes the Royale (Rank A)
#define ROYALE_RANK_P       10
#define ROYALE_RANK_J       16
#define ROYALE_RANK_H       17

// Hyperspace Johto
#define KALOS_CELLS         100
#define KALOS_GYMS          8   // Violet, Azalea, Goldenrod, Ecruteak, Olivine, Cianwood, Mahogany, Blackthorn
#define KALOS_LEGEND_HOOPA 5   // (the last; met at Mt. Silver after the League)
#define KALOS_LEGENDS       6   // Xerneas, Yveltal, Volcanion, Diancie, Magearna, Hoopa

#endif // GUARD_CONSTANTS_PW_KALOS_H
