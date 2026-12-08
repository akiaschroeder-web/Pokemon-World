#ifndef GUARD_CONSTANTS_PW_MET_H
#define GUARD_CONSTANTS_PW_MET_H

// Pokémon World: "met" flags for the important characters, one per character for the whole game
// (the "Region Entry Story Map" doc, Met flags). FLAG_PW_MET_START + CHAR_x; PW_HasMet() also counts
// what the story shows (a badge, a story value), src/pw_met.c. Scripts: checkmet CHAR_x / setmet CHAR_x.

// Kanto (both eras) and Sevii
#define CHAR_OAK                  0
#define CHAR_BLUE                 1
#define CHAR_RED                  2
#define CHAR_BILL                 3
#define CHAR_BROCK                4
#define CHAR_MISTY                5
#define CHAR_SURGE                6
#define CHAR_ERIKA                7
#define CHAR_SABRINA              8
#define CHAR_KOGA                 9
#define CHAR_BLAINE               10
#define CHAR_GIOVANNI             11
#define CHAR_FUJI                 12
#define CHAR_LORELEI              13
#define CHAR_BRUNO                14
#define CHAR_AGATHA               15
#define CHAR_LANCE                16
#define CHAR_CELIO                17
#define CHAR_JANINE               18

// Johto
#define CHAR_ELM                  19
#define CHAR_SILVER               20
#define CHAR_LYRA                 21
#define CHAR_MR_POKEMON           22
#define CHAR_KURT                 23
#define CHAR_FALKNER              24
#define CHAR_BUGSY                25
#define CHAR_WHITNEY              26
#define CHAR_MORTY                27
#define CHAR_CHUCK                28
#define CHAR_JASMINE              29
#define CHAR_PRYCE                30
#define CHAR_CLAIR                31
#define CHAR_EUSINE               32
#define CHAR_KIMONO_GIRLS         33
#define CHAR_PROTON               34
#define CHAR_WILL                 35
#define CHAR_KAREN                36

// Hoenn
#define CHAR_BIRCH                37
#define CHAR_HOENN_RIVAL          38
#define CHAR_NORMAN               39
#define CHAR_WALLY                40
#define CHAR_MR_STONE             41
#define CHAR_STEVEN               42
#define CHAR_STERN                43
#define CHAR_ARCHIE               44
#define CHAR_MAXIE                45
#define CHAR_WALLACE              46
#define CHAR_ROXANNE              47
#define CHAR_BRAWLY               48
#define CHAR_WATTSON              49
#define CHAR_FLANNERY             50
#define CHAR_WINONA               51
#define CHAR_TATE_LIZA            52
#define CHAR_JUAN                 53
#define CHAR_SCOTT                54
#define CHAR_SIDNEY               55
#define CHAR_PHOEBE               56
#define CHAR_GLACIA               57
#define CHAR_DRAKE                58

// Sinnoh
#define CHAR_SINNOH_RIVAL         59
#define CHAR_ROWAN                60
#define CHAR_SINNOH_ASSISTANT     61
#define CHAR_LOOKER               62
#define CHAR_CYNTHIA              63
#define CHAR_CYRUS                64
#define CHAR_MARS                 65
#define CHAR_JUPITER              66
#define CHAR_SATURN               67
#define CHAR_RILEY                68
#define CHAR_ROARK                69
#define CHAR_GARDENIA             70
#define CHAR_MAYLENE              71
#define CHAR_WAKE                 72
#define CHAR_FANTINA              73
#define CHAR_BYRON                74
#define CHAR_CANDICE              75
#define CHAR_VOLKNER              76
#define CHAR_AARON                77
#define CHAR_BERTHA               78
#define CHAR_FLINT                79
#define CHAR_LUCIAN               80

// Unova
#define CHAR_CHEREN               81
#define CHAR_BIANCA               82
#define CHAR_JUNIPER              83
#define CHAR_N                    84
#define CHAR_GHETSIS              85
#define CHAR_SHADOW_TRIAD         86
#define CHAR_ALDER                87
#define CHAR_IRIS                 88
#define CHAR_FENNEL               89
#define CHAR_CILAN_TRIO           90
#define CHAR_LENORA               91
#define CHAR_BURGH                92
#define CHAR_ELESA                93
#define CHAR_CLAY                 94
#define CHAR_SKYLA                95
#define CHAR_BRYCEN               96
#define CHAR_DRAYDEN              97
#define CHAR_SHAUNTAL             98
#define CHAR_GRIMSLEY             99
#define CHAR_CAITLIN              100
#define CHAR_MARSHAL              101

// Galar
#define CHAR_HOP                  102
#define CHAR_LEON                 103
#define CHAR_MAGNOLIA             104
#define CHAR_SONIA                105
#define CHAR_ROSE                 106
#define CHAR_OLEANA               107
#define CHAR_BEDE                 108
#define CHAR_MARNIE               109
#define CHAR_MILO                 110
#define CHAR_NESSA                111
#define CHAR_KABU                 112
#define CHAR_BEA_ALLISTER         113
#define CHAR_OPAL                 114
#define CHAR_GORDIE_MELONY        115
#define CHAR_PIERS                116
#define CHAR_RAIHAN               117

#define CHAR_COUNT                118

#endif // GUARD_CONSTANTS_PW_MET_H
