EverGrandeCity_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, EverGrandeCity_OnTransition
	.byte 0

EverGrandeCity_OnTransition:
	call_if_set FLAG_SYS_WEATHER_CTRL, Common_EventScript_SetAbnormalWeather
	call Common_EventScript_SetupRivalGfxId   @ Pokémon World: the rival before Victory Road
	end

EverGrandeCity_EventScript_VictoryRoadSign::
	msgbox EverGrandeCity_Text_EnteringVictoryRoad, MSGBOX_SIGN
	end

EverGrandeCity_EventScript_CitySign::
	msgbox EverGrandeCity_Text_CitySign, MSGBOX_SIGN
	end

EverGrandeCity_EventScript_PokemonLeagueSign::
	msgbox EverGrandeCity_Text_EnteringPokemonLeague, MSGBOX_SIGN
	end

EverGrandeCity_EventScript_SetVisitedEverGrande::
	setflag FLAG_VISITED_EVER_GRANDE_CITY
	setvar VAR_TEMP_1, 1
	end

EverGrandeCity_Text_EnteringVictoryRoad:
	.string "ENTERING VICTORY ROAD$"

EverGrandeCity_Text_EnteringPokemonLeague:
	.string "ENTERING POKéMON LEAGUE\n"
	.string "CENTER GATE$"

EverGrandeCity_Text_CitySign:
	.string "EVER GRANDE CITY\p"
	.string "“The paradise of flowers, the sea,\n"
	.string "and POKéMON.”$"


@ Pokémon World: one last battle with May/Brendan before Victory Road, with a fully evolved team
@ (TRAINER_MAY/BRENDAN_VICTORY_ROAD_*, by the player's starter). They wait by the entrance; walking
@ up the stairs below it (or talking to them) starts it. FLAG_PW_EVER_GRANDE_RIVAL: done, and hides them.
EverGrandeCity_EventScript_RivalApproach::
	goto_if_set FLAG_PW_EVER_GRANDE_RIVAL, EverGrandeCity_EventScript_RivalApproachDone
	lockall
	playse SE_PIN
	applymovement LOCALID_EVER_GRANDE_RIVAL, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_EVER_GRANDE_RIVAL, Common_Movement_Delay48
	waitmovement 0
	call EverGrandeCity_EventScript_RivalMusic
	getplayerxy VAR_0x8004, VAR_0x8005
	goto_if_eq VAR_0x8004, 20, EverGrandeCity_EventScript_RivalApproachRight
	applymovement LOCALID_EVER_GRANDE_RIVAL, EverGrandeCity_Movement_RivalApproach
	waitmovement 0
	goto EverGrandeCity_EventScript_RivalBattle
	end

EverGrandeCity_EventScript_RivalApproachRight::
	applymovement LOCALID_EVER_GRANDE_RIVAL, EverGrandeCity_Movement_RivalApproachRight
	waitmovement 0
	goto EverGrandeCity_EventScript_RivalBattle
	end

EverGrandeCity_EventScript_RivalApproachDone::
	setvar VAR_TEMP_2, 1
	end

EverGrandeCity_EventScript_RivalTalk::
	lockall
	faceplayer
	call EverGrandeCity_EventScript_RivalMusic
	goto EverGrandeCity_EventScript_RivalBattle
	end

EverGrandeCity_EventScript_RivalMusic::
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, EverGrandeCity_EventScript_BrendanMusic
	playbgm MUS_ENCOUNTER_MAY, TRUE
	return

EverGrandeCity_EventScript_BrendanMusic::
	playbgm MUS_ENCOUNTER_BRENDAN, TRUE
	return

EverGrandeCity_EventScript_RivalBattle::
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	checkmet CHAR_HOENN_RIVAL
	copyvar VAR_0x8006, VAR_RESULT
	setmet CHAR_HOENN_RIVAL
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, EverGrandeCity_EventScript_BrendanBattle
	goto_if_eq VAR_0x8006, FALSE, EverGrandeCity_EventScript_MayIntroFirst
	msgbox EverGrandeCity_Text_MayIntro, MSGBOX_DEFAULT
	goto EverGrandeCity_EventScript_MayBattle
	end

EverGrandeCity_EventScript_MayIntroFirst::
	msgbox EverGrandeCity_Text_MayIntroFirst, MSGBOX_DEFAULT
EverGrandeCity_EventScript_MayBattle::
	switch VAR_STARTER_MON
	case 0, EverGrandeCity_EventScript_BattleMayTreecko
	case 1, EverGrandeCity_EventScript_BattleMayTorchic
	case 2, EverGrandeCity_EventScript_BattleMayMudkip
	end

EverGrandeCity_EventScript_BattleMayTreecko::
	trainerbattle_no_intro TRAINER_MAY_VICTORY_ROAD_TREECKO, EverGrandeCity_Text_MayDefeat
	goto EverGrandeCity_EventScript_MayAfter
	end

EverGrandeCity_EventScript_BattleMayTorchic::
	trainerbattle_no_intro TRAINER_MAY_VICTORY_ROAD_TORCHIC, EverGrandeCity_Text_MayDefeat
	goto EverGrandeCity_EventScript_MayAfter
	end

EverGrandeCity_EventScript_BattleMayMudkip::
	trainerbattle_no_intro TRAINER_MAY_VICTORY_ROAD_MUDKIP, EverGrandeCity_Text_MayDefeat
	goto EverGrandeCity_EventScript_MayAfter
	end

EverGrandeCity_EventScript_MayAfter::
	msgbox EverGrandeCity_Text_MayAfter, MSGBOX_DEFAULT
	goto EverGrandeCity_EventScript_RivalLeaves
	end

EverGrandeCity_EventScript_BrendanBattle::
	goto_if_eq VAR_0x8006, FALSE, EverGrandeCity_EventScript_BrendanIntroFirst
	msgbox EverGrandeCity_Text_BrendanIntro, MSGBOX_DEFAULT
	goto EverGrandeCity_EventScript_BrendanBattleStart
	end

EverGrandeCity_EventScript_BrendanIntroFirst::
	msgbox EverGrandeCity_Text_BrendanIntroFirst, MSGBOX_DEFAULT
EverGrandeCity_EventScript_BrendanBattleStart::
	switch VAR_STARTER_MON
	case 0, EverGrandeCity_EventScript_BattleBrendanTreecko
	case 1, EverGrandeCity_EventScript_BattleBrendanTorchic
	case 2, EverGrandeCity_EventScript_BattleBrendanMudkip
	end

EverGrandeCity_EventScript_BattleBrendanTreecko::
	trainerbattle_no_intro TRAINER_BRENDAN_VICTORY_ROAD_TREECKO, EverGrandeCity_Text_BrendanDefeat
	goto EverGrandeCity_EventScript_BrendanAfter
	end

EverGrandeCity_EventScript_BattleBrendanTorchic::
	trainerbattle_no_intro TRAINER_BRENDAN_VICTORY_ROAD_TORCHIC, EverGrandeCity_Text_BrendanDefeat
	goto EverGrandeCity_EventScript_BrendanAfter
	end

EverGrandeCity_EventScript_BattleBrendanMudkip::
	trainerbattle_no_intro TRAINER_BRENDAN_VICTORY_ROAD_MUDKIP, EverGrandeCity_Text_BrendanDefeat
	goto EverGrandeCity_EventScript_BrendanAfter
	end

EverGrandeCity_EventScript_BrendanAfter::
	msgbox EverGrandeCity_Text_BrendanAfter, MSGBOX_DEFAULT
EverGrandeCity_EventScript_RivalLeaves::
	setflag FLAG_PW_EVER_GRANDE_RIVAL
	setvar VAR_TEMP_2, 1
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_EVER_GRANDE_RIVAL
	fadescreen FADE_FROM_BLACK
	savebgm MUS_DUMMY
	fadedefaultbgm
	releaseall
	end

EverGrandeCity_Movement_RivalApproach:
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

EverGrandeCity_Movement_RivalApproachRight:
	walk_down
	walk_down
	walk_down
	walk_right
	walk_down
	face_down
	step_end

EverGrandeCity_Text_MayIntro:
	.string "MAY: {PLAYER}{KUN}! I knew you'd come\n"
	.string "this way!\p"
	.string "You've got all of HOENN's GYM BADGES,\n"
	.string "haven't you? Right past here is\l"
	.string "VICTORY ROAD, and then the LEAGUE.\p"
	.string "My POKéMON have grown up so much\n"
	.string "since LILYCOVE. Every one of them!\p"
	.string "So before you go in…\n"
	.string "Let's have one last battle!$"

EverGrandeCity_Text_MayIntroFirst:
	.string "Oh! You're the TRAINER everyone in\n"
	.string "HOENN's been talking about!\p"
	.string "I'm MAY. My dad's PROF. BIRCH, back\n"
	.string "in LITTLEROOT.\p"
	.string "I've traveled all over HOENN with my\n"
	.string "POKéMON, and they're all grown up now.\p"
	.string "Before you take on VICTORY ROAD,\n"
	.string "show me what you've got!$"

EverGrandeCity_Text_MayDefeat:
	.string "Wow… You really are ready for\n"
	.string "the POKéMON LEAGUE!$"

EverGrandeCity_Text_MayAfter:
	.string "MAY: That's it, then. Nobody can say\n"
	.string "you didn't earn your way here.\p"
	.string "I'm heading home to help Dad with\n"
	.string "his research.\p"
	.string "Win it, {PLAYER}{KUN}!\n"
	.string "I'll be cheering for you!$"

EverGrandeCity_Text_BrendanIntro:
	.string "BRENDAN: {PLAYER}! I figured you'd\n"
	.string "show up here.\p"
	.string "All eight GYM BADGES, right?\n"
	.string "VICTORY ROAD's just up ahead.\p"
	.string "My team's fully grown now. If you\n"
	.string "can beat us, you're ready for the\l"
	.string "LEAGUE. Let's go!$"

EverGrandeCity_Text_BrendanIntroFirst:
	.string "Hey, you're the TRAINER who's been\n"
	.string "beating every GYM in HOENN.\p"
	.string "I'm BRENDAN. My dad's PROF. BIRCH.\p"
	.string "My team's fully grown now. Beat us,\n"
	.string "and you're ready for VICTORY ROAD.\l"
	.string "Let's go!$"

EverGrandeCity_Text_BrendanDefeat:
	.string "Yeah… You're ready.$"

EverGrandeCity_Text_BrendanAfter:
	.string "BRENDAN: I'm heading back to help\n"
	.string "my dad with his fieldwork.\p"
	.string "Go win the whole thing, {PLAYER}.\n"
	.string "Don't make me regret losing to you!$"
