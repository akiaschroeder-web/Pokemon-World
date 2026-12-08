#ifndef GUARD_CONSTANTS_WORLD_TRAVEL_H
#define GUARD_CONSTANTS_WORLD_TRAVEL_H

// Pokémon World: World Travel, between the regions (src/world_travel.c)
#define WT_MODE_SHIP    0   // the Seagallop from One Island (the harbours' own ships go to One Island)
#define WT_MODE_TRAIN   1   // the Undersea Line
#define WT_MODE_PLANE   2   // Skyla's cargo planes

// Stops (VAR_RESULT after the destination menu, VAR_0x8005 for WorldTravel_Depart)
#define WT_SHIP_OLIVINE       0
#define WT_SHIP_LILYCOVE      1
#define WT_SHIP_CANALAVE      2
#define WT_SHIP_CASTELIA      3
#define WT_SHIP_HULBURY       4
#define WT_TRAIN_GOLDENROD    5
#define WT_TRAIN_SAFFRON      6
#define WT_TRAIN_ANVILLE      7
#define WT_TRAIN_WYNDON       8
#define WT_PLANE_MISTRALTON   9
#define WT_PLANE_CELADON      10
#define WT_PLANE_GOLDENROD    11
#define WT_PLANE_LILYCOVE     12
#define WT_PLANE_VEILSTONE    13
#define WT_STOP_COUNT         14

#define WT_CANCEL             126

#endif // GUARD_CONSTANTS_WORLD_TRAVEL_H
