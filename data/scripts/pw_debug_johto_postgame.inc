@ Pokémon World test aid (not reachable in play): turns a fresh game that started in Johto into one that
@ has just become Johto's Champion (Heart & Soul's first Hall of Fame), before the Kalos update starts. Run
@ by the web build's Web_DebugJohtoPostgame; it ends outside Goldenrod's Pokémon Center, a few steps from
@ where Team MZ's story begins (Taunie, 33,33). Built from Heart & Soul's story scripts (the end state of each
@ story variable and hide flag; Goldenrod's after the Radio Tower is freed) and
@ PokemonLeague_HallOfFame_Hns_EventScript_SetFirstGameClearFlags. The player took Chikorita and saw Ho-Oh
@ at the Tin Tower; Kanto (FireRed's, the time-skip question unanswered) is left as it was.

PW_Debug_EventScript_JohtoPostgame::
	call PW_Debug_EventScript_JohtoPostgameState
	@ Goldenrod, outside the Pokémon Center, the crossroads (and Taunie's scene) a few steps away
	setrespawn HEAL_LOCATION_GOLDENROD_CITY_HNS
	warp MAP_GOLDENROD_CITY_HNS, 28, 37
	waitstate
	end

@ The Kalos update at Rank A (Web_DebugKalosRankA has set its flags): just inside the house by the Bike Shop,
@ below the stairs up to Team MZ's room, where the Rank A scene waits
PW_Debug_EventScript_KalosRankA::
	call PW_Debug_EventScript_JohtoPostgameState
	setrespawn HEAL_LOCATION_GOLDENROD_CITY_HNS
	warp MAP_GOLDENROD_CITY_HOUSE2_HNS, 8, 3
	waitstate
	end

@ Part 3 (Web_DebugKalosHyper): south of the crossroads, the ring scene a step north; or in Hyperspace
PW_Debug_EventScript_KalosRing::
	call PW_Debug_EventScript_JohtoPostgameState
	setrespawn HEAL_LOCATION_GOLDENROD_CITY_HNS
	warp MAP_GOLDENROD_CITY_HNS, 33, 27
	waitstate
	end

PW_Debug_EventScript_KalosHyper::
	call PW_Debug_EventScript_JohtoPostgameState
	setrespawn HEAL_LOCATION_GOLDENROD_CITY_HNS
	goto_if_unset FLAG_KALOS_CUBE, PW_Debug_EventScript_KalosHyperWarp
	additem ITEM_ZYGARDE_CUBE
PW_Debug_EventScript_KalosHyperWarp:
	warp MAP_GOLDENROD_CITY_HNS, 33, 25
	waitstate
	end

PW_Debug_EventScript_JohtoPostgameState:
	@ the opening, the Pokédex and the Pokégear
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_SYS_POKENAV_GET
	setflag FLAG_HNS_RECEIVED_POKENAV
	setflag FLAG_SYS_B_DASH
	setflag FLAG_HNS_RECEIVED_RUNNING_SHOES
	setflag FLAG_HNS_RECEIVED_BIKE
	setflag FLAG_RECEIVED_FIRST_BALLS
	setflag FLAG_RECEIVED_FIRST_POTION
	setflag FLAG_RECEIVED_SQUIRTBOTTLE
	setflag FLAG_RECEIVED_TOGEPI_EGG
	setflag FLAG_HNS_GOT_SUPER_ROD
	setflag FLAG_HNS_RECEIVED_HM_CUT
	setflag FLAG_HNS_RECEIVED_HM_FLASH
	setflag FLAG_HNS_RECEIVED_HM_ROCK_SMASH
	setflag FLAG_HNS_RECEIVED_HM_STRENGTH
	setflag FLAG_HNS_RECEIVED_HM_SURF
	setflag FLAG_HIDE_CHIKORITABALL

	@ badges and Gyms
	setflag FLAG_JOHTO_BADGE01_GET
	setflag FLAG_JOHTO_BADGE02_GET
	setflag FLAG_JOHTO_BADGE03_GET
	setflag FLAG_JOHTO_BADGE04_GET
	setflag FLAG_JOHTO_BADGE05_GET
	setflag FLAG_JOHTO_BADGE06_GET
	setflag FLAG_JOHTO_BADGE07_GET
	setflag FLAG_JOHTO_BADGE08_GET
	setflag FLAG_DEFEATED_VIOLET_GYM
	setflag FLAG_DEFEATED_AZALEA_TOWN_GYM
	setflag FLAG_DEFEATED_GOLDENROD_CITY_GYM
	setflag FLAG_DEFEATED_ECRUTEAK_CITY_GYM
	setflag FLAG_DEFEATED_CIANWOOD_GYM
	setflag FLAG_DEFEATED_OLIVINE_CITY_GYM
	setflag FLAG_DEFEATED_MAHOGANY_TOWN_GYM
	setflag FLAG_DEFEATED_BLACKTHORN_GYM
	setvar VAR_NUM_BADGES, 8

	@ towns visited (Fly)
	setflag FLAG_VISITED_NEWBARK_TOWN
	setflag FLAG_VISITED_CHERRYGROVE_CITY
	setflag FLAG_VISITED_VIOLET_CITY
	setflag FLAG_VISITED_AZALEA_TOWN
	setflag FLAG_VISITED_GOLDENROD_CITY
	setflag FLAG_VISITED_ECRUTEAK_CITY
	setflag FLAG_VISITED_OLIVINE_CITY
	setflag FLAG_VISITED_CIANWOOD_CITY
	setflag FLAG_VISITED_MAHOGANY_TOWN
	setflag FLAG_VISITED_LAKE_OF_RAGE
	setflag FLAG_VISITED_BLACKTHORN_CITY
	setflag FLAG_VISITED_RECEPTION_GATE
	setflag FLAG_VISITED_INDIGO_PLATEAU

	@ the story's variables, as they are once the Hall of Fame is done
	setvar VAR_NEWBARK_TOWN_STATE, 6
	setvar VAR_NEWBARKTOWN_LABSTATE, 10
	setvar VAR_CHERRYGROVE_CITY_STATE, 4
	setvar VAR_VIOLET_CITY_STATE, 5
	setvar VAR_SPROUT_TOWER, 1
	setvar VAR_AZALEA_TOWN_STATE, 7
	setvar VAR_ILEX_FOREST_FARFETCHD, 4
	setvar VAR_GOLDENROD_CITY_STATE, 11
	setvar VAR_ECRUTEAK_CITY_STATE, 4
	setvar VAR_ECRUTEAK_CITY_THEATER, 8
	setvar VAR_LUGIA_OR_HOOH, 2
	setvar VAR_COMPLETED_HO_OH, 3
	setvar VAR_COMPLETED_LUGIA, 3
	setvar VAR_OLIVINE_CITY_STATE, 8
	setvar VAR_CIANWOOD_CITY_STATE, 2
	setvar VAR_GETFLY, 2
	setvar VAR_SUICUNE_ENCOUNTERS, 3
	setvar VAR_MAHOGANY_TOWN_STATE, 17
	setvar VAR_ELECTRODES_FAINTED, 4
	setvar VAR_ROCKET_PASSWORD, 3
	setvar VAR_ICE_PATH_STATE, 1
	setvar VAR_BLACKTHORN_CITY_STATE, 5
	setvar VAR_BLACKTHORN_GYM_STATE, 4
	setvar VAR_ROUTE27_STATE, 2
	setvar VAR_LEAGUE_STATE, 1
	setvar VAR_SSAQUA_STATE, 0

	@ Goldenrod after the Radio Tower: the Rockets, Petrel and the fake Director gone, the real Director
	@ and the townspeople back, Bill at home
	setflag FLAG_ENABLE_RADIO
	setflag FLAG_HIDE_GOLDENROD_BEAUTY
	clearflag FLAG_HIDE_GOLDENROD_BILL
	clearflag FLAG_HIDE_GOLDENROD_NPCS
	clearflag FLAG_HIDE_GOLDENROD_RADIOTOWER_DIRECTOR
	setflag FLAG_HIDE_GOLDENROD_RADIOTOWER_DIRECTOR_2
	setflag FLAG_HIDE_GOLDENROD_RADIOTOWER_PETREL
	setflag FLAG_HIDE_GOLDENROD_ROCKETS
	setflag FLAG_HIDE_GOLDENROD_ROCKET_SCOUT
	setflag FLAG_HIDE_GOLDENROD_UNDERGROUND_KIMONO
	setflag FLAG_HIDE_GOLDENROD_UNDERGROUND_SILVER
	setflag FLAG_HIDE_ROCKET_GOLDENROD_RADIOTOWER_1
	setflag FLAG_HIDE_RADIOTOWER_GATE

	@ the rest of Johto's story characters: gone once their scene is over...
	setflag FLAG_HIDE_AZALEA_ARIADOS_LEFT
	setflag FLAG_HIDE_AZALEA_ARIADOS_MID
	setflag FLAG_HIDE_AZALEA_ARIADOS_RIGHT
	setflag FLAG_HIDE_AZALEA_TOWN_CUT_MASTER
	setflag FLAG_HIDE_AZALEA_TOWN_FARFETCHD
	setflag FLAG_HIDE_AZALEA_TOWN_KURT
	setflag FLAG_HIDE_AZALEA_TOWN_ROCKETS
	setflag FLAG_HIDE_AZALEA_TOWN_SILVER
	setflag FLAG_HIDE_AZALEA_TOWN_WELL_ROCKET
	setflag FLAG_HIDE_SLOWPOKE_WELL_KURT
	setflag FLAG_HIDE_BURNED_TOWER_B1F_EUSINE
	setflag FLAG_HIDE_BURNED_TOWER_BEASTS
	setflag FLAG_HIDE_BURNED_TOWER_NPCS
	setflag FLAG_HIDE_ECRUTEAK_CITY_SAGE
	setflag FLAG_HIDE_ECRUTEAK_BILL
	setflag FLAG_HIDE_ECRUTEAK_ROCKET
	setflag FLAG_HIDE_ECRUTEAK_SILVER
	setflag FLAG_HIDE_TIN_TOWER_KIMONO_GIRLS
	setflag FLAG_HIDE_WHIRL_ISLANDS_KIMONO_GIRLS
	setflag FLAG_HNS_HIDE_HO_OH
	setflag FLAG_HIDE_CIANWOOD_EUSINE
	setflag FLAG_HIDE_CIANWOOD_SUICUNE
	setflag FLAG_HIDE_ROUTE42_EUSINE
	setflag FLAG_HIDE_ROUTE42_SUICUNE
	setflag FLAG_HIDE_ROUTE39_SHADOW
	setflag FLAG_HIDE_DRAGONS_DEN_CAVERN_CLAIR
	setflag FLAG_HIDE_DRAGONS_DEN_SHRINE_CLAIR
	setflag FLAG_HIDE_DRAGONS_DEN_CAVERN_LANCE
	setflag FLAG_HIDE_DRAGONS_DEN_CAVERN_SILVER
	setflag FLAG_HIDE_ICE_PATH_KIMONO
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_1
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_2
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_3
	setflag FLAG_HIDE_ILEX_FOREST_FARFETCHD_4
	setflag FLAG_HIDE_ILEX_FOREST_KIMONO
	setflag FLAG_HIDE_ILEX_FOREST_KURT
	setflag FLAG_HIDE_INDIGO_PLATEAU_SILVER
	setflag FLAG_HIDE_VICTORY_ROAD_SILVER
	setflag FLAG_HIDE_LAB_POLICEMAN
	setflag FLAG_HIDE_LAKE_OF_RAGE_GYARADOS
	setflag FLAG_HIDE_LAKE_OF_RAGE_LANCE
	setflag FLAG_HIDE_LIGHTHOUSE_JASMINE
	setflag FLAG_HIDE_MAHOGANY_ROCKETS
	setflag FLAG_HIDE_MAHOGANY_TOWN_FATMAN
	setflag FLAG_HIDE_MAHOGANY_TOWN_SHOP_NPCS
	setflag FLAG_HIDE_MOMS_FRIEND
	setflag FLAG_HIDE_OLIVINE_SILVER
	setflag FLAG_HIDE_ROCKETHIDEOUT_ROCKETS
	setflag FLAG_HIDE_ROCKETHIDEOUT2_ARIANA_AND_GRUNT
	setflag FLAG_HIDE_ROCKETHIDEOUT2_GATE
	setflag FLAG_HIDE_ROCKETHIDEOUT2_LANCE_DRAGONITE
	setflag FLAG_HIDE_ROCKETHIDEOUT2_MURKROWGATE
	setflag FLAG_HIDE_ROCKETHIDEOUT2_MURKROWSTAIRS
	setflag FLAG_HIDE_ROCKETHIDEOUT3_GATE
	setflag FLAG_HIDE_ROCKETHIDEOUT3_GIOVANNI
	setflag FLAG_HIDE_ROCKETHIDEOUT3_LANCE_DRAGONITE
	setflag FLAG_HIDE_ROCKETHIDEOUT3_MURKROW
	setflag FLAG_HIDE_ROCKETHIDEOUT3_MURKROWSTAIRS
	setflag FLAG_HIDE_ROCKETHIDEOUT3_PETREL
	setflag FLAG_HIDE_ROCKETHIDEOUT3_SILVER
	setflag FLAG_HIDE_SILVER_CHERRYGROVE
	setflag FLAG_HIDE_SILVER_NEWBARKTOWN
	setflag FLAG_HIDE_SPROUT_TOWER_SILVER
	setflag FLAG_HIDE_SUDOWOODO
	setflag FLAG_HIDE_GUIDE_GENT_CHERRYGROVE
	setflag FLAG_HIDE_VIOLET_CITY_AIDE
	setflag FLAG_HIDE_VIOLET_CITY_KIMONO_GIRL
	setflag FLAG_HIDE_VIOLET_CITY_EARL
	@ ...and back where they belong
	clearflag FLAG_HIDE_AZALEA_TOWN_SLOWPOKE
	clearflag FLAG_HIDE_KURT_1
	clearflag FLAG_HIDE_KURT_2
	clearflag FLAG_HIDE_ILEX_FOREST_APPRENTICE
	clearflag FLAG_HIDE_ILEX_FOREST_MASTER
	clearflag FLAG_HIDE_CHERRYGROVE_GUIDE_GENT_HOUSE
	clearflag FLAG_HIDE_ECRUTEAK_CITY_THEATER_KIMONOS
	clearflag FLAG_HIDE_ECRUTEAK_CITY_THEATER_NPCS
	clearflag FLAG_HIDE_ECRUTEAK_CITY_THEATER_ZUKI
	clearflag FLAG_HIDE_TINTOWER_GUARD
	clearflag FLAG_HIDE_WHIRL_ISLANDS_TENTACRUEL
	clearflag FLAG_HIDE_MAHOGANY_COP
	clearflag FLAG_HIDE_NEWBARKTOWN_LAB_AIDE
	clearflag FLAG_HIDE_OLIVINE_CITY_GYM_JASMINE
	clearflag FLAG_HIDE_TRAINER_SCHOOL_EARL
	clearflag FLAG_HIDE_UNION_CAVE_LAPRAS
	clearflag FLAG_HIDE_MOMS_FRIEND2
	clearflag FLAG_HIDE_MRPOKEMON
	clearflag FLAG_HIDE_ROUTE_30_NPCS

	@ the Hall of Fame (PokemonLeague_HallOfFame_Hns_EventScript_SetFirstGameClearFlags, without the Kanto
	@ question) and the game-clear flag
	clearflag FLAG_HIDE_LEAGUE_BLACKBELT
	setflag FLAG_HIDE_BATTLEFRONTIER_ENGINEER
	setflag FLAG_HNS_IS_CHAMPION
	setflag FLAG_HNS_SYS_GAME_CLEAR

	@ a Champion's team (Chikorita's line, Ho-Oh in the PC is left out) and bag
	givemon SPECIES_MEGANIUM, 72, ITEM_NONE, move1=MOVE_PETAL_BLIZZARD, move2=MOVE_EARTHQUAKE, move3=MOVE_BODY_SLAM, move4=MOVE_CUT
	givemon SPECIES_TOGEKISS, 70, ITEM_NONE, move1=MOVE_AIR_SLASH, move2=MOVE_DAZZLING_GLEAM, move3=MOVE_AURA_SPHERE, move4=MOVE_FLY
	givemon SPECIES_AMPHAROS, 70, ITEM_NONE, move1=MOVE_THUNDERBOLT, move2=MOVE_DRAGON_PULSE, move3=MOVE_FOCUS_BLAST, move4=MOVE_FLASH
	givemon SPECIES_GYARADOS, 70, ITEM_NONE, move1=MOVE_WATERFALL, move2=MOVE_SURF, move3=MOVE_ICE_FANG, move4=MOVE_DRAGON_DANCE
	givemon SPECIES_TYRANITAR, 70, ITEM_NONE, move1=MOVE_STONE_EDGE, move2=MOVE_CRUNCH, move3=MOVE_EARTHQUAKE, move4=MOVE_ROCK_SMASH
	givemon SPECIES_ESPEON, 70, ITEM_NONE, move1=MOVE_PSYCHIC, move2=MOVE_SHADOW_BALL, move3=MOVE_DAZZLING_GLEAM, move4=MOVE_STRENGTH
	additem ITEM_BICYCLE
	additem ITEM_SUPER_ROD
	additem ITEM_SQUIRT_BOTTLE
	additem ITEM_COIN_CASE
	additem ITEM_HM01
	additem ITEM_HM02
	additem ITEM_HM03
	additem ITEM_HM04
	additem ITEM_HM05
	additem ITEM_HM06
	additem ITEM_HM07
	additem ITEM_HM08
	additem ITEM_ULTRA_BALL, 30
	additem ITEM_FULL_RESTORE, 20
	additem ITEM_MAX_REVIVE, 10
	addmoney 80000
	special HealPlayerParty
	return

@ the harness (Web_DebugContest): into the Contest Hall for a Master Rank contest
PW_Debug_EventScript_Contest::
	lockall
	special SetContestTrainerGfxIds
	call LilycoveCity_ContestLobby_EventScript_SetPlayerGfx
	setvar VAR_CONTEST_TYPE, CONTEST_TYPE_NPC_MASTER
	copyvar VAR_CONTEST_HALL_STATE, VAR_0x8004
	releaseall
	call LilycoveCity_ContestLobby_EventScript_WarpToContestHall
	waitstate
	end

@ the harness (Web_DebugContestAfter): as ContestHall_EventScript_DoContest after the results
PW_Debug_EventScript_ContestAfter::
	hideobjectat LOCALID_PLAYER, MAP_LITTLEROOT_TOWN
	playbgm MUS_CONTEST_WINNER, FALSE
	call ContestHall_EventScript_GetWinnerObjEventId
	call ContestHall_EventScript_CongratulateWinner
	call ContestHall_EventScript_AudienceLookAround
	call ContestHall_EventScript_GiveWinnerPrize
	call PW_Glamor_EventScript_ContestPrize
	call PW_Meloetta_EventScript_AfterContest
	setvar VAR_CONTEST_HALL_STATE, 2
	call ContestHall_EventScript_SetExitWarp
	end

@ the harness (Web_DebugGlamorContest): a Contest Hall's Glamor Case prize, as after a win
PW_Debug_EventScript_GlamorContest::
	call PW_Glamor_EventScript_ContestPrize
	end

@ The harness (src/platform/web.c Web_DebugMultiPick): a Shadow mission's multi battle with the picks already made
@ the harness: Vesper's battle in Oak's Lab (K10), set up as the scene does (data/scripts/pw_shadow.inc)
PW_Debug_EventScript_VesperTest::
	lockall
	special SavePlayerParty
	callnative PW_ShadowSetVesperBattle
	.4byte PW_Text_ShadowK10_Vesper_Defeat
	multi_do MULTI_BATTLE_2_VS_1
	special LoadPlayerParty
	releaseall
	end

PW_Debug_EventScript_MultiTest::
	lockall
	special SavePlayerParty
	multi_2_vs_2 TRAINER_PW_SHADOW_K3_SCIENTIST, PW_Text_ShadowK3_Sci_Defeat, TRAINER_PW_SHADOW_K3_R33, PW_Text_ShadowK3_R33_Defeat, PARTNER_PW_SHADOW_LORELEI
	releaseall
	end
