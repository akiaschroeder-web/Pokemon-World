#ifndef GUARD_CONSTANTS_PW_WORLDS_H
#define GUARD_CONSTANTS_PW_WORLDS_H

// The World Tournament stadium's screen, lights and effects: the commands of Black 2's zone 193 (1052-1060, overlays
// 57 and 134), src/bw_cmds_b.inc BwScript_Stadium
#define B2_STADIUM_IDLE       0   // the tournament's emblem
#define B2_STADIUM_CARD       1   // makes the VS card
#define B2_STADIUM_VS         2   // shows it
#define B2_STADIUM_WINNER     3   // the winner's card
#define B2_STADIUM_CONFETTI   4
#define B2_STADIUM_LIGHTS     5   // value: 0 left on, 1 right on, 2 left off, 3 right off
#define B2_STADIUM_BURST      6   // value: 0 left, 1 right, 2 both, 3 the big one
#define B2_STADIUM_ENTRANCE   7   // value: the side, 0 left, 1 right

// an entrant's effect: 0-16 the types, in overlay 134's order
#define B2_ENTRANCE_WORLD     19  // the mixed tournaments'
#define B2_ENTRANCE_CHAMPION  20

#endif // GUARD_CONSTANTS_PW_WORLDS_H
