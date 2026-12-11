#ifndef GUARD_CONSTANTS_PW_SHADOW_H
#define GUARD_CONSTANTS_PW_SHADOW_H

// Pokémon World: the Shadow Pokémon story (src/pw_shadow.c, data/scripts/pw_shadow.inc). Its flags are in
// constants/flags.h (FLAG_SHADOW_*), its vars in constants/vars.h (VAR_PW_SHADOW_*).

// Mable's board's regions, in its order; a mission is region * 16 + (n - 1)
#define SHADOW_REGION_KANTO     0
#define SHADOW_REGION_JOHTO     1
#define SHADOW_REGION_HOENN     2
#define SHADOW_REGION_SINNOH    3
#define SHADOW_REGION_UNOVA     4
#define SHADOW_REGION_KALOS     5
#define SHADOW_REGION_ALOLA     6
#define SHADOW_REGION_GALAR     7
#define SHADOW_REGIONS          8
#define SHADOW_MISSIONS         10   // per region; the 10th is the Boss Encounter
#define SHADOW_MISSION(region, n)   ((region) * 16 + (n) - 1)
#define SHADOW_K1               SHADOW_MISSION(SHADOW_REGION_KANTO, 1)

// a mission's state (specialvar PW_ShadowMissionState, VAR_0x8004 = the mission)
#define SHADOW_STATE_NO_LEADS   0   // its prerequisites aren't done (or it isn't written yet)
#define SHADOW_STATE_OPEN       1   // Emma is waiting at the spot
#define SHADOW_STATE_ACTIVE     2   // in progress
#define SHADOW_STATE_DONE       3   // finished: the reward is waiting at Mable's
#define SHADOW_STATE_CLOSED     4   // the reward collected
#define SHADOW_STATE_LOCKED     5   // its region isn't unlocked (Champion there)
#define SHADOW_STATE_BUSY       6   // open, but another mission is in progress

// VAR_PW_SHADOW_STEP within Mission 1
#define SHADOW_STEP_NONE        0
#define SHADOW_STEP_JOINED      1   // Emma is following

// Mable's board (special PW_ShadowBoardBuild / PW_ShadowBoardSelect): the list's ids
#define SHADOW_BOARD_HEADER     0x100   // + region
#define SHADOW_BOARD_MISSION    0x200   // + mission
// what selecting a row means (VAR_RESULT after PW_ShadowBoardSelect)
#define SHADOW_BOARD_CLOSE      0
#define SHADOW_BOARD_TOGGLE     1
#define SHADOW_BOARD_LOCKED     2
#define SHADOW_BOARD_NO_LEADS   3
#define SHADOW_BOARD_OPEN       4
#define SHADOW_BOARD_BUSY       5
#define SHADOW_BOARD_COLLECT    6
#define SHADOW_BOARD_CLOSED     7

#endif // GUARD_CONSTANTS_PW_SHADOW_H
