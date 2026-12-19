#ifndef GUARD_CONSTANTS_PW_SINNOH_FRONTIER_H
#define GUARD_CONSTANTS_PW_SINNOH_FRONTIER_H

// Pokémon World: Sinnoh's Battle Frontier (src/pw_sinnoh_frontier.c, data/scripts/pw_sinnoh_frontier.inc)

// the challenges
#define SNF_CASTLE        0
#define SNF_FACTORY       1
#define SNF_FACTORY_OPEN  2
#define SNF_HALL          3
#define SNF_ARCADE        4
#define SNF_TOWER         5
#define SNF_TOWER_DOUBLE  6
#define SNF_COUNT         7

// VAR_TEMP_1 on its maps: what plays by itself (PW_SnfPhase)
#define SNF_PHASE_NONE    0
#define SNF_PHASE_IN      1     // on the way in, or battling
#define SNF_PHASE_BACK    2     // back at the counter

// PW_SnfMenu: which menu
#define SNF_MENU_DESK     0
#define SNF_MENU_NEXT     1     // between battles (the Castle's has its shop)

// PW_SnfPick, PW_SnfMonPicked (VAR_RESULT): what to do
#define SNF_DO_LOOP       0
#define SNF_DO_SAY        1
#define SNF_DO_MON        2
#define SNF_DO_GO         3
#define SNF_DO_QUIT       4
#define SNF_DO_SKIP       5

// PW_SnfAfter (VAR_RESULT)
#define SNF_LOST          0
#define SNF_WON           1
#define SNF_ROUND_DONE    2

// PW_SnfLine (VAR_0x8005): the line put in gStringVar4
#define SNF_LINE_WELCOME  0
#define SNF_LINE_CHOOSE   1
#define SNF_LINE_LEFT     2
#define SNF_LINE_SAVE     3
#define SNF_LINE_THISWAY  4
#define SNF_LINE_FOE      5     // what the opponent says first
#define SNF_LINE_BRAIN    6     // "...the Castle Valet is on the way!"
#define SNF_LINE_AFTER    7     // the Brain, once it's over
#define SNF_LINE_EVENT    8     // the Arcade's board
#define SNF_LINE_RESULT   9     // at the counter
#define SNF_LINE_HEALED   10
#define SNF_LINE_HINT     11    // the Factory: who's next
#define SNF_LINE_POINTS   12    // the Castle: the points just earned
#define SNF_LINE_HALL     13    // another species than the streak's
#define SNF_LINE_BYE      14
#define SNF_LINE_QUIT     15
#define SNF_LINE_PRINT    16    // a Print for beating the Brain

// the panels of the Arcade's board, in the order of Platinum's pictures
#define PT_PANEL_FOE      0     // + these
#define PT_PANEL_ALLY     9     // + these
#define   PT_HP_DOWN        0
#define   PT_POISON         1
#define   PT_PARALYZE       2
#define   PT_BURN           3
#define   PT_SLEEP          4
#define   PT_FREEZE         5
#define   PT_BERRY          6
#define   PT_ITEM           7
#define   PT_LEVEL_UP       8
#define PT_PANEL_SUN      18
#define PT_PANEL_RAIN     19
#define PT_PANEL_SAND     20
#define PT_PANEL_FOG      21
#define PT_PANEL_HAIL     22
#define PT_PANEL_TRICK    23
#define PT_PANEL_FASTER   24
#define PT_PANEL_SLOWER   25
#define PT_PANEL_RANDOM   26
#define PT_PANEL_SWAP     27
#define PT_PANEL_BP1      28
#define PT_PANEL_SKIP     29
#define PT_PANEL_NOTHING  30
#define PT_PANEL_BP3      31
#define PT_PANEL_COUNT    32

#define SNF_HALL_BRAIN    18
#define SNF_HALL_QUIT     19

#endif // GUARD_CONSTANTS_PW_SINNOH_FRONTIER_H
