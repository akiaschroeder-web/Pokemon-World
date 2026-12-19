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
#define SHADOW_K2               SHADOW_MISSION(SHADOW_REGION_KANTO, 2)
#define SHADOW_K3               SHADOW_MISSION(SHADOW_REGION_KANTO, 3)
#define SHADOW_K4               SHADOW_MISSION(SHADOW_REGION_KANTO, 4)
#define SHADOW_K5               SHADOW_MISSION(SHADOW_REGION_KANTO, 5)
#define SHADOW_K6               SHADOW_MISSION(SHADOW_REGION_KANTO, 6)
#define SHADOW_K7               SHADOW_MISSION(SHADOW_REGION_KANTO, 7)
#define SHADOW_K8               SHADOW_MISSION(SHADOW_REGION_KANTO, 8)
#define SHADOW_K9               SHADOW_MISSION(SHADOW_REGION_KANTO, 9)
#define SHADOW_K10              SHADOW_MISSION(SHADOW_REGION_KANTO, 10)

#define SHADOW_J1               SHADOW_MISSION(SHADOW_REGION_JOHTO, 1)
#define SHADOW_J2               SHADOW_MISSION(SHADOW_REGION_JOHTO, 2)
#define SHADOW_J3               SHADOW_MISSION(SHADOW_REGION_JOHTO, 3)
#define SHADOW_J4               SHADOW_MISSION(SHADOW_REGION_JOHTO, 4)
#define SHADOW_J5               SHADOW_MISSION(SHADOW_REGION_JOHTO, 5)
#define SHADOW_J6               SHADOW_MISSION(SHADOW_REGION_JOHTO, 6)
#define SHADOW_J7               SHADOW_MISSION(SHADOW_REGION_JOHTO, 7)
#define SHADOW_J8               SHADOW_MISSION(SHADOW_REGION_JOHTO, 8)
#define SHADOW_J9               SHADOW_MISSION(SHADOW_REGION_JOHTO, 9)
#define SHADOW_J10              SHADOW_MISSION(SHADOW_REGION_JOHTO, 10)

#define SHADOW_H1              SHADOW_MISSION(SHADOW_REGION_HOENN, 1)
#define SHADOW_H2              SHADOW_MISSION(SHADOW_REGION_HOENN, 2)
#define SHADOW_H3              SHADOW_MISSION(SHADOW_REGION_HOENN, 3)
#define SHADOW_H4              SHADOW_MISSION(SHADOW_REGION_HOENN, 4)
#define SHADOW_H5              SHADOW_MISSION(SHADOW_REGION_HOENN, 5)
#define SHADOW_H6              SHADOW_MISSION(SHADOW_REGION_HOENN, 6)
#define SHADOW_H7              SHADOW_MISSION(SHADOW_REGION_HOENN, 7)
#define SHADOW_H8              SHADOW_MISSION(SHADOW_REGION_HOENN, 8)
#define SHADOW_H9              SHADOW_MISSION(SHADOW_REGION_HOENN, 9)
#define SHADOW_H10             SHADOW_MISSION(SHADOW_REGION_HOENN, 10)
#define SHADOW_S1              SHADOW_MISSION(SHADOW_REGION_SINNOH, 1)
#define SHADOW_S2              SHADOW_MISSION(SHADOW_REGION_SINNOH, 2)
#define SHADOW_S3              SHADOW_MISSION(SHADOW_REGION_SINNOH, 3)
#define SHADOW_S4              SHADOW_MISSION(SHADOW_REGION_SINNOH, 4)
#define SHADOW_S5              SHADOW_MISSION(SHADOW_REGION_SINNOH, 5)
#define SHADOW_S6              SHADOW_MISSION(SHADOW_REGION_SINNOH, 6)
#define SHADOW_S7              SHADOW_MISSION(SHADOW_REGION_SINNOH, 7)
#define SHADOW_S8              SHADOW_MISSION(SHADOW_REGION_SINNOH, 8)
#define SHADOW_S9              SHADOW_MISSION(SHADOW_REGION_SINNOH, 9)
#define SHADOW_S10             SHADOW_MISSION(SHADOW_REGION_SINNOH, 10)
#define SHADOW_U1               SHADOW_MISSION(SHADOW_REGION_UNOVA, 1)
#define SHADOW_U2               SHADOW_MISSION(SHADOW_REGION_UNOVA, 2)
#define SHADOW_U3               SHADOW_MISSION(SHADOW_REGION_UNOVA, 3)
#define SHADOW_U4               SHADOW_MISSION(SHADOW_REGION_UNOVA, 4)
#define SHADOW_U5               SHADOW_MISSION(SHADOW_REGION_UNOVA, 5)
#define SHADOW_U6               SHADOW_MISSION(SHADOW_REGION_UNOVA, 6)
#define SHADOW_U7               SHADOW_MISSION(SHADOW_REGION_UNOVA, 7)
#define SHADOW_U8               SHADOW_MISSION(SHADOW_REGION_UNOVA, 8)
#define SHADOW_U9               SHADOW_MISSION(SHADOW_REGION_UNOVA, 9)
#define SHADOW_U10              SHADOW_MISSION(SHADOW_REGION_UNOVA, 10)
#define SHADOW_G1               SHADOW_MISSION(SHADOW_REGION_GALAR, 1)
#define SHADOW_G2               SHADOW_MISSION(SHADOW_REGION_GALAR, 2)
#define SHADOW_G3               SHADOW_MISSION(SHADOW_REGION_GALAR, 3)
#define SHADOW_G4               SHADOW_MISSION(SHADOW_REGION_GALAR, 4)
#define SHADOW_G5               SHADOW_MISSION(SHADOW_REGION_GALAR, 5)
#define SHADOW_G6               SHADOW_MISSION(SHADOW_REGION_GALAR, 6)
#define SHADOW_G7               SHADOW_MISSION(SHADOW_REGION_GALAR, 7)
#define SHADOW_G8               SHADOW_MISSION(SHADOW_REGION_GALAR, 8)
#define SHADOW_G9               SHADOW_MISSION(SHADOW_REGION_GALAR, 9)
#define SHADOW_G10              SHADOW_MISSION(SHADOW_REGION_GALAR, 10)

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
#define SHADOW_STEP_K2_HOME     2   // Mission 2: warped back to Two Island for the ending
#define SHADOW_STEP_K4_BACK     3   // Mission 4: caught by a patrol, sent back to the door
#define SHADOW_STEP_K5_OUT      4   // Mission 5: warped out to the Game Corner for the ending
#define SHADOW_STEP_K6_SOUL     5   // Mission 6 (later Kanto): to the Soul House
#define SHADOW_STEP_K10_DAISY   6   // Mission 10: the lab after Vesper leaves
#define SHADOW_STEP_K7_GATE     7   // Mission 7: back at the gate for the ending
#define SHADOW_STEP_K10_ADMIN   8   // Mission 10: the lab, staged around Vesper at its far end
// the generated missions (Johto on; tools/pokemon_world/shadow_missions): the meeting, then step n at GEN + n
#define SHADOW_STEP_GEN         0x10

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
#define SHADOW_BOARD_FIRST_JOHTO 8  // the Johto tab opened the first time: Mable's word on it
#define SHADOW_BOARD_FIRST_HOENN 9  // the Hoenn tab, the same
#define SHADOW_BOARD_FIRST_SINNOH 10 // the Sinnoh tab, the same
#define SHADOW_BOARD_FIRST_UNOVA 11  // the Unova tab, the same
#define SHADOW_BOARD_FIRST_GALAR 12  // the Galar tab, the same

#endif // GUARD_CONSTANTS_PW_SHADOW_H
