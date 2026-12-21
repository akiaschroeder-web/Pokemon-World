@ Pokémon World: the Shadow Pokémon story (tools/pokemon_world/shadow_script: kanto.py). The text is PW_Text_Shadow*
@ (pw_shadow_text.inc, generated); the people and triggers are placed by tools/pokemon_world/shadow_world.py; the C
@ side is src/pw_shadow.c. {HOME} is STR_VAR_1 and {WES} STR_VAR_2 (special PW_ShadowBufferStrings).

@ a single battle started by a scene rather than by talking to the Trainer (no turning to face the player)
	.macro pw_shadow_battle trainer:req, intro_text:req, lose_text:req, event_script:req
	trainerbattle LOCALID_NONE, \trainer, \intro_text, \lose_text, \event_script, LOCALID_NONE, TRAINER_NONE, NULL, NULL, NULL, NULL, NULL, FALSE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE
	.endm

@ =============================================================================================
@ The intro: One Island's Pokémon Center, Emma and Mable at the table (after meeting Celio)

PW_Shadow_EventScript_PcEmma::
	goto_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_PlayEmma
	lockall
	goto PW_Shadow_EventScript_Intro

PW_Shadow_EventScript_PcColress::
	lock
	faceplayer
	special PW_ShadowBufferStrings
	goto_if_set FLAG_PW_SHADOW_COLRESS_MET, PW_Shadow_EventScript_PcColressAgain
	setflag FLAG_PW_SHADOW_COLRESS_MET
	msgbox PW_Text_ShadowU11_01, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_PcColressAgain:
	@ Solgaleo or Lunala in the party: the matching Necrozma fusion device (once each)
	checkitem ITEM_N_SOLARIZER
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_PcColressLunala
	checkspecies SPECIES_SOLGALEO
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_PcColressLunala
	msgbox PW_Text_ShadowU11_07, MSGBOX_DEFAULT
	giveitem ITEM_N_SOLARIZER
	msgbox PW_Text_ShadowU11_08, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_PcColressLunala:
	checkitem ITEM_N_LUNARIZER
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_PcColressUnity
	checkspecies SPECIES_LUNALA
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_PcColressUnity
	msgbox PW_Text_ShadowU11_09, MSGBOX_DEFAULT
	giveitem ITEM_N_LUNARIZER
	msgbox PW_Text_ShadowU11_10, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_PcColressUnity:
	goto_if_set FLAG_PW_SPLICERS_UNITY, PW_Shadow_EventScript_PcColressDone
	checkitem ITEM_DNA_SPLICERS
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_PcColressNotYet
	specialvar VAR_RESULT, PW_ShadowHasUnityTrio
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_PcColressNotYet
	msgbox PW_Text_ShadowU11_03, MSGBOX_DEFAULT
	closemessage
	call PW_Shadow_EventScript_Flash
	playse SE_M_TELEPORT
	waitse
	call PW_Shadow_EventScript_Flash
	setflag FLAG_PW_SPLICERS_UNITY
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	waitfanfare
	msgbox PW_Text_ShadowU11_04, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_PcColressNotYet:
	msgbox PW_Text_ShadowU11_02, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_PcColressDone:
	msgbox PW_Text_ShadowU11_05, MSGBOX_DEFAULT
	release
	end

PW_Shadow_EventScript_PcLooker::
	goto_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_PlayLooker
	lock
	faceplayer
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowU11_06, MSGBOX_DEFAULT
	release
	end

PW_Shadow_EventScript_PcMable::
	goto_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_PlayMable
	lockall
	goto_if_unset FLAG_SHADOW_INTRO_DONE, PW_Shadow_EventScript_Intro
	applymovement LOCALID_PW_SHADOW_PC_MABLE, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowMable_Leads, MSGBOX_DEFAULT
	setvar VAR_0x8004, 1 << SHADOW_REGION_KANTO   @ the expanded regions
	setvar VAR_0x8005, SHADOW_BOARD_HEADER + SHADOW_REGION_KANTO
	goto PW_Shadow_EventScript_Board

PW_Shadow_EventScript_Intro:
	special PW_ShadowBufferStrings
	copyvar VAR_0x8009, VAR_RESULT
	applymovement LOCALID_PW_SHADOW_PC_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_PC_EMMA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowIntro_Hey, MSGBOX_DEFAULT
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_IntroChamp
	msgbox PW_Text_ShadowIntro_Overheard, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_IntroName
PW_Shadow_EventScript_IntroChamp:
	msgbox PW_Text_ShadowIntro_Champ, MSGBOX_DEFAULT
PW_Shadow_EventScript_IntroName:
	msgbox PW_Text_ShadowIntro_Name, MSGBOX_DEFAULT
	specialvar VAR_RESULT, PW_ShadowMetLooker
	call_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_IntroLooker
	msgbox PW_Text_ShadowIntro_Hub, MSGBOX_DEFAULT
	applymovement LOCALID_PW_SHADOW_PC_MABLE, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowIntro_Mable, MSGBOX_DEFAULT
	applymovement LOCALID_PW_SHADOW_PC_MABLE, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowIntro_Explain, MSGBOX_DEFAULT
	msgbox PW_Text_ShadowIntro_Leave, MSGBOX_DEFAULT
	closemessage
	@ Emma walks round the table and out of the door
	applymovement LOCALID_PW_SHADOW_PC_EMMA, PW_Shadow_Movement_EmmaLeavesCenter
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_PC_EMMA
	setflag FLAG_SHADOW_INTRO_DONE
	applymovement LOCALID_PW_SHADOW_PC_MABLE, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox PW_Text_ShadowIntro_Board, MSGBOX_DEFAULT
	releaseall
	end

PW_Shadow_EventScript_IntroLooker:
	msgbox PW_Text_ShadowIntro_Looker, MSGBOX_DEFAULT
	return

PW_Shadow_Movement_Ellipsis:
	emote_question_mark
	step_end

PW_Shadow_Movement_EmmaLeavesCenter:
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_down
	step_end

@ =============================================================================================
@ Mable's board: VAR_0x8004 = the expanded regions, VAR_0x8005 = the row to open on

PW_Shadow_EventScript_Board:
	special PW_ShadowBoardBuild
	dynmultistack 0, 0, FALSE, 6, FALSE, VAR_0x8005, DYN_MULTICHOICE_CB_SHADOW_BOARD
	special PW_ShadowBoardSelect
	switch VAR_RESULT
	case SHADOW_BOARD_TOGGLE, PW_Shadow_EventScript_Board
	case SHADOW_BOARD_LOCKED, PW_Shadow_EventScript_BoardLocked
	case SHADOW_BOARD_NO_LEADS, PW_Shadow_EventScript_BoardNoLeads
	case SHADOW_BOARD_OPEN, PW_Shadow_EventScript_BoardOpen
	case SHADOW_BOARD_BUSY, PW_Shadow_EventScript_BoardBusy
	case SHADOW_BOARD_COLLECT, PW_Shadow_EventScript_BoardCollect
	case SHADOW_BOARD_CLOSED, PW_Shadow_EventScript_BoardClosed
	case SHADOW_BOARD_FIRST_JOHTO, PW_Shadow_EventScript_BoardFirstJohto
	case SHADOW_BOARD_FIRST_HOENN, PW_Shadow_EventScript_BoardFirstHoenn
	case SHADOW_BOARD_FIRST_SINNOH, PW_Shadow_EventScript_BoardFirstSinnoh
	case SHADOW_BOARD_FIRST_UNOVA, PW_Shadow_EventScript_BoardFirstUnova
	case SHADOW_BOARD_FIRST_GALAR, PW_Shadow_EventScript_BoardFirstGalar
	msgbox PW_Text_ShadowMable_Close, MSGBOX_DEFAULT
	applymovement LOCALID_PW_SHADOW_PC_MABLE, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	releaseall
	end

PW_Shadow_EventScript_BoardLocked:
	msgbox PW_Text_ShadowMable_Locked, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardNoLeads:
	msgbox PW_Text_ShadowMable_NoLeads, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardFirstJohto:
	msgbox PW_Text_ShadowJM_01, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardFirstHoenn:
	msgbox PW_Text_ShadowHM_01, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardFirstSinnoh:
	msgbox PW_Text_ShadowSM_01, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardFirstUnova:
	msgbox PW_Text_ShadowUM_01, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardFirstGalar:
	msgbox PW_Text_ShadowGM_01, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpen:
	goto_if_eq VAR_0x8006, SHADOW_G10, PW_Shadow_EventScript_BoardOpenG10
	goto_if_eq VAR_0x8006, SHADOW_G5, PW_Shadow_EventScript_BoardOpenG5
	goto_if_ge VAR_0x8006, SHADOW_G1, PW_Shadow_EventScript_BoardOpenGalar
	goto_if_eq VAR_0x8006, SHADOW_U10, PW_Shadow_EventScript_BoardOpenU10
	goto_if_eq VAR_0x8006, SHADOW_U5, PW_Shadow_EventScript_BoardOpenU5
	goto_if_ge VAR_0x8006, SHADOW_U1, PW_Shadow_EventScript_BoardOpenUnova
	goto_if_eq VAR_0x8006, SHADOW_S10, PW_Shadow_EventScript_BoardOpenS10
	goto_if_eq VAR_0x8006, SHADOW_S8, PW_Shadow_EventScript_BoardOpenS8
	goto_if_ge VAR_0x8006, SHADOW_S1, PW_Shadow_EventScript_BoardOpenSinnoh
	goto_if_eq VAR_0x8006, SHADOW_H10, PW_Shadow_EventScript_BoardOpenH10
	goto_if_ge VAR_0x8006, SHADOW_H1, PW_Shadow_EventScript_BoardOpenHoenn
	goto_if_eq VAR_0x8006, SHADOW_J10, PW_Shadow_EventScript_BoardOpenJ10
	goto_if_ge VAR_0x8006, SHADOW_J1, PW_Shadow_EventScript_BoardOpenJohto
	msgbox PW_Text_ShadowMable_Open, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenJohto:
	goto_if_gt VAR_0x8006, SHADOW_J10, PW_Shadow_EventScript_BoardOpenOther
	msgbox PW_Text_ShadowJM_02, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenJ10:
	msgbox PW_Text_ShadowJM_03, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenHoenn:
	goto_if_gt VAR_0x8006, SHADOW_H10, PW_Shadow_EventScript_BoardOpenOther
	msgbox PW_Text_ShadowHM_02, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenH10:
	msgbox PW_Text_ShadowHM_03, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenSinnoh:
	goto_if_gt VAR_0x8006, SHADOW_S10, PW_Shadow_EventScript_BoardOpenOther
	msgbox PW_Text_ShadowSM_02, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenS8:
	msgbox PW_Text_ShadowSM_03, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenS10:
	msgbox PW_Text_ShadowSM_04, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenUnova:
	goto_if_gt VAR_0x8006, SHADOW_U10, PW_Shadow_EventScript_BoardOpenOther
	msgbox PW_Text_ShadowUM_02, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenU5:
	msgbox PW_Text_ShadowUM_03, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenU10:
	msgbox PW_Text_ShadowUM_04, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenGalar:
	msgbox PW_Text_ShadowGM_02, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenG5:
	msgbox PW_Text_ShadowGM_03, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenG10:
	msgbox PW_Text_ShadowGM_04, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardOpenOther:
	msgbox PW_Text_ShadowMable_Open, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardBusy:
	msgbox PW_Text_ShadowMable_Busy, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardClosed:
	msgbox PW_Text_ShadowMable_Done, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board

PW_Shadow_EventScript_BoardCollect:
	call_if_ne VAR_0x8008, SHADOW_K10, PW_Shadow_EventScript_CollectLine
	call_if_eq VAR_0x8008, SHADOW_K10, PW_Shadow_EventScript_CollectK10
	call_if_eq VAR_0x8006, SHADOW_J10, PW_Shadow_EventScript_CollectJ10
	call_if_eq VAR_0x8006, SHADOW_H10, PW_Shadow_EventScript_CollectH10
	call_if_eq VAR_0x8006, SHADOW_S10, PW_Shadow_EventScript_CollectS10
	call_if_eq VAR_0x8006, SHADOW_U10, PW_Shadow_EventScript_CollectU10
	call_if_eq VAR_0x8006, SHADOW_G10, PW_Shadow_EventScript_CollectG10
	special PW_ShadowRewardInfo
	giveitem VAR_0x8006, VAR_0x8007
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_Board
	setvar VAR_0x8009, 0
PW_Shadow_EventScript_CollectExtraLoop:
	special PW_ShadowRewardExtra
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_CollectExtraDone
	giveitem VAR_0x8006, VAR_0x8007
	addvar VAR_0x8009, 1
	goto PW_Shadow_EventScript_CollectExtraLoop
PW_Shadow_EventScript_CollectExtraDone:
	special PW_ShadowRewardCollected
	playse SE_SHOP
	message PW_Text_ShadowMable_GotBP
	waitmessage
	waitbuttonpress
	call_if_eq VAR_0x8008, SHADOW_K1, PW_Shadow_EventScript_ShadowBalls
	call_if_eq VAR_0x8008, SHADOW_K10, PW_Shadow_EventScript_MableAfterK10
	goto PW_Shadow_EventScript_Board

PW_Shadow_EventScript_CollectG10:
	msgbox PW_Text_ShadowGM_05, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_CollectU10:
	msgbox PW_Text_ShadowUM_05, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_CollectS10:
	msgbox PW_Text_ShadowSM_05, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_CollectH10:
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowHM_04, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_CollectJ10:
	msgbox PW_Text_ShadowJM_04, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_CollectLine:
	msgbox PW_Text_ShadowMable_Collect, MSGBOX_DEFAULT
	return
@ Mission 10: no jokes this time
PW_Shadow_EventScript_CollectK10:
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK10_Mable, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_MableAfterK10:
	msgbox PW_Text_ShadowK10_MableAfter, MSGBOX_DEFAULT
	return

PW_Shadow_EventScript_ShadowBalls:
	msgbox PW_Text_ShadowMable_ShadowBalls, MSGBOX_DEFAULT
	return

@ =============================================================================================
@ Emma, following the player during a mission

PW_Shadow_EventScript_EmmaFollower::
	msgbox PW_Text_ShadowEmma_Follow, MSGBOX_NPC
	end

PW_Shadow_EventScript_EmmaJoins:
	createfollowernpc OBJ_EVENT_GFX_PW_SHADOW_EMMA, FNPC_ALL_LAND | FNPC_SURF | FNPC_WHITE_OUT, PW_Shadow_EventScript_EmmaFollower
	return

@ =============================================================================================
@ Mission 1: Three Island, "Quiet Island"

PW_Shadow_EventScript_K1Emma::
	lock
	faceplayer
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, SHADOW_K1
	specialvar VAR_RESULT, PW_ShadowMissionState
	goto_if_eq VAR_RESULT, SHADOW_STATE_ACTIVE, PW_Shadow_EventScript_K1Rejoin
	goto_if_eq VAR_RESULT, SHADOW_STATE_BUSY, PW_Shadow_EventScript_EmmaBusy
	applymovement LOCALID_PW_SHADOW_K1_EMMA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK1_Ask, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Shadow_EventScript_K1No
	msgbox PW_Text_ShadowK1_Brief, MSGBOX_DEFAULT
	setvar VAR_PW_SHADOW_MISSION, SHADOW_K1 + 1
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	goto PW_Shadow_EventScript_K1Join
PW_Shadow_EventScript_K1Rejoin:
	msgbox PW_Text_ShadowEmma_Follow, MSGBOX_DEFAULT
PW_Shadow_EventScript_K1Join:
	closemessage
	removeobject LOCALID_PW_SHADOW_K1_EMMA
	call PW_Shadow_EventScript_EmmaJoins
	release
	end
PW_Shadow_EventScript_K1No:
	msgbox PW_Text_ShadowK1_No, MSGBOX_DEFAULT
	release
	end
PW_Shadow_EventScript_EmmaBusy:
	msgbox PW_Text_ShadowEmma_Busy, MSGBOX_DEFAULT
	release
	end

@ The ambush: the player is walked to (5,9) and Emma to (6,9), from wherever they stepped onto the clearing
PW_Shadow_EventScript_K1AmbushE7::
	setvar VAR_0x8004, 0
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushE8::
	setvar VAR_0x8004, 1
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushE9::
	setvar VAR_0x8004, 2
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushS7::
	setvar VAR_0x8004, 3
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushS8::
	setvar VAR_0x8004, 4
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushS9::
	setvar VAR_0x8004, 5
	goto PW_Shadow_EventScript_K1Ambush
PW_Shadow_EventScript_K1AmbushS10::
	setvar VAR_0x8004, 6
	goto PW_Shadow_EventScript_K1Ambush

PW_Shadow_EventScript_K1Ambush:
	lockall
	special PW_ShadowBufferStrings
	destroyfollowernpc
	switch VAR_0x8004
	case 0, PW_Shadow_EventScript_K1FromE7
	case 1, PW_Shadow_EventScript_K1FromE8
	case 2, PW_Shadow_EventScript_K1FromE9
	case 3, PW_Shadow_EventScript_K1FromS7
	case 4, PW_Shadow_EventScript_K1FromS8
	case 5, PW_Shadow_EventScript_K1FromS9
	case 6, PW_Shadow_EventScript_K1FromS10
PW_Shadow_EventScript_K1FromE7:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 12, 7
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1E7
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1E7
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromE8:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 12, 8
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1E8
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1E8
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromE9:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 12, 9
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1E9
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1E9
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromS7:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 7, 12
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1PlayerS7
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1EmmaS7
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromS8:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 8, 12
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1PlayerS8
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1EmmaS8
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromS9:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 9, 12
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1PlayerS9
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1EmmaS9
	goto PW_Shadow_EventScript_K1Arrived
PW_Shadow_EventScript_K1FromS10:
	setobjectxyperm LOCALID_PW_SHADOW_K1_SCENE_EMMA, 10, 12
	addobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K1PlayerS10
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_K1EmmaS10

PW_Shadow_EventScript_K1Arrived:
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_LookLeftRight
	waitmovement 0
	msgbox PW_Text_ShadowK1_Quiet, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_ExclamationMark
	waitmovement 0
	@ six grunts: three from the bridge (left), two from the east path, one from the south
	addobject LOCALID_PW_SHADOW_K1_R12
	addobject LOCALID_PW_SHADOW_K1_R07
	addobject LOCALID_PW_SHADOW_K1_G3
	addobject LOCALID_PW_SHADOW_K1_G4
	addobject LOCALID_PW_SHADOW_K1_G5
	addobject LOCALID_PW_SHADOW_K1_G6
	applymovement LOCALID_PW_SHADOW_K1_R12, PW_Shadow_Movement_Right3
	applymovement LOCALID_PW_SHADOW_K1_R07, PW_Shadow_Movement_Right3
	applymovement LOCALID_PW_SHADOW_K1_G3, PW_Shadow_Movement_Right3
	applymovement LOCALID_PW_SHADOW_K1_G4, PW_Shadow_Movement_Left4
	applymovement LOCALID_PW_SHADOW_K1_G5, PW_Shadow_Movement_Left4
	applymovement LOCALID_PW_SHADOW_K1_G6, PW_Shadow_Movement_Up2FaceLeft
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_LookLeftRight
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox PW_Text_ShadowK1_Grunts, MSGBOX_DEFAULT
	closemessage
	@ one step closer; Emma steps in front of the player
	applymovement LOCALID_PW_SHADOW_K1_R12, Common_Movement_WalkRight
	applymovement LOCALID_PW_SHADOW_K1_R07, Common_Movement_WalkRight
	applymovement LOCALID_PW_SHADOW_K1_G3, Common_Movement_WalkRight
	applymovement LOCALID_PW_SHADOW_K1_G4, Common_Movement_WalkLeft
	applymovement LOCALID_PW_SHADOW_K1_G5, Common_Movement_WalkLeft
	applymovement LOCALID_PW_SHADOW_K1_G6, Common_Movement_WalkLeft
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	msgbox PW_Text_ShadowK1_GetBehind, MSGBOX_DEFAULT
	closemessage
	@ Umbreon and Espeon leap in from above and blast the grunts back
	playmoncry SPECIES_UMBREON, CRY_MODE_NORMAL
	waitmoncry
	playmoncry SPECIES_ESPEON, CRY_MODE_NORMAL
	waitmoncry
	addobject LOCALID_PW_SHADOW_K1_UMBREON
	addobject LOCALID_PW_SHADOW_K1_ESPEON
	applymovement LOCALID_PW_SHADOW_K1_UMBREON, PW_Shadow_Movement_LeapDown
	applymovement LOCALID_PW_SHADOW_K1_ESPEON, PW_Shadow_Movement_LeapDown
	waitmovement 0
	playse SE_M_PSYBEAM
	call PW_Shadow_EventScript_Shake
	fadescreen FADE_TO_WHITE
	fadescreen FADE_FROM_WHITE
	applymovement LOCALID_PW_SHADOW_K1_R12, PW_Shadow_Movement_KnockedLeft
	applymovement LOCALID_PW_SHADOW_K1_R07, PW_Shadow_Movement_KnockedLeft
	applymovement LOCALID_PW_SHADOW_K1_G3, PW_Shadow_Movement_KnockedLeft
	applymovement LOCALID_PW_SHADOW_K1_G4, PW_Shadow_Movement_KnockedRight
	applymovement LOCALID_PW_SHADOW_K1_G5, PW_Shadow_Movement_KnockedRight
	applymovement LOCALID_PW_SHADOW_K1_G6, PW_Shadow_Movement_KnockedRight
	waitmovement 0
	@ {WES} jumps down between them
	specialvar VAR_0x8009, PW_ShadowIsPlayerWes
	setvar VAR_0x800A, LOCALID_PW_SHADOW_K1_WES
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K1UseMichael
	addobject VAR_0x800A
	applymovement VAR_0x800A, PW_Shadow_Movement_LeapDown
	waitmovement 0
	playse SE_LEDGE
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K1MichaelIn
	msgbox PW_Text_ShadowK1_WesIn, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K1Who
PW_Shadow_EventScript_K1MichaelIn:
	msgbox PW_Text_ShadowK1_MichaelIn, MSGBOX_DEFAULT
PW_Shadow_EventScript_K1Who:
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_FaceUp
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_QuestionMark
	waitmovement 0
	msgbox PW_Text_ShadowK1_Who, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox PW_Text_ShadowK1_TwoEach, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
PW_Shadow_EventScript_K1Battle1:
	goto_if_defeated TRAINER_PW_SHADOW_K1_R07, PW_Shadow_EventScript_K1Battle2
	applymovement LOCALID_PW_SHADOW_K1_R07, PW_Shadow_Movement_Right2
	waitmovement 0
	pw_shadow_battle TRAINER_PW_SHADOW_K1_R07, PW_Text_ShadowK1_R07_Intro, PW_Text_ShadowK1_R07_Defeat, PW_Shadow_EventScript_K1Battle2
	goto PW_Shadow_EventScript_K1Battle2
PW_Shadow_EventScript_K1Battle2:
	goto_if_defeated TRAINER_PW_SHADOW_K1_R12, PW_Shadow_EventScript_K1After
	applymovement LOCALID_PW_SHADOW_K1_R07, PW_Shadow_Movement_BackLeft
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K1_R12, PW_Shadow_Movement_R12Steps
	waitmovement 0
	pw_shadow_battle TRAINER_PW_SHADOW_K1_R12, PW_Text_ShadowK1_R12_Intro, PW_Text_ShadowK1_R12_Defeat, PW_Shadow_EventScript_K1After
	goto PW_Shadow_EventScript_K1After

PW_Shadow_EventScript_K1After:
	lockall
	special PW_ShadowBufferStrings
	specialvar VAR_0x8009, PW_ShadowIsPlayerWes
	setvar VAR_0x800A, LOCALID_PW_SHADOW_K1_WES
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K1UseMichael
	fadescreen FADE_TO_BLACK
	fadescreen FADE_FROM_BLACK
	msgbox PW_Text_ShadowK1_Retreat, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_R12, PW_Shadow_Movement_RunLeft
	applymovement LOCALID_PW_SHADOW_K1_R07, PW_Shadow_Movement_RunLeft
	applymovement LOCALID_PW_SHADOW_K1_G3, PW_Shadow_Movement_RunLeft
	applymovement LOCALID_PW_SHADOW_K1_G4, PW_Shadow_Movement_RunRight
	applymovement LOCALID_PW_SHADOW_K1_G5, PW_Shadow_Movement_RunRight
	applymovement LOCALID_PW_SHADOW_K1_G6, PW_Shadow_Movement_RunDown
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K1_R12
	removeobject LOCALID_PW_SHADOW_K1_R07
	removeobject LOCALID_PW_SHADOW_K1_G3
	removeobject LOCALID_PW_SHADOW_K1_G4
	removeobject LOCALID_PW_SHADOW_K1_G5
	removeobject LOCALID_PW_SHADOW_K1_G6
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_FaceUp
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement VAR_0x800A, Common_Movement_FaceDown
	waitmovement 0
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K1MichaelOutro
	msgbox PW_Text_ShadowK1_WesOutro, MSGBOX_DEFAULT
	call PW_Shadow_EventScript_K1WesLeaves
	msgbox PW_Text_ShadowK1_WesGone, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K1Close
PW_Shadow_EventScript_K1MichaelOutro:
	msgbox PW_Text_ShadowK1_MichaelOutro, MSGBOX_DEFAULT
	call PW_Shadow_EventScript_K1WesLeaves
	msgbox PW_Text_ShadowK1_MichaelGone, MSGBOX_DEFAULT
PW_Shadow_EventScript_K1Close:
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowK1_Uniforms, MSGBOX_DEFAULT
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox PW_Text_ShadowK1_Bye, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K1_SCENE_EMMA, PW_Shadow_Movement_EmmaLeavesK1
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K1_SCENE_EMMA
	setflag FLAG_SHADOW_K1_AMBUSH
	setvar VAR_0x8004, SHADOW_K1
	special PW_ShadowFinishMission
	msgbox PW_Text_ShadowEmma_Report, MSGBOX_DEFAULT
	releaseall
	end

PW_Shadow_EventScript_K1UseMichael:
	setvar VAR_0x800A, LOCALID_PW_SHADOW_K1_MICHAEL
	return

@ {WES} returns Umbreon and Espeon (Michael his Pokémon) and leaves down the south path
PW_Shadow_EventScript_K1WesLeaves:
	closemessage
	playse SE_BALL_OPEN
	removeobject LOCALID_PW_SHADOW_K1_UMBREON
	removeobject LOCALID_PW_SHADOW_K1_ESPEON
	applymovement VAR_0x800A, PW_Shadow_Movement_WesLeaves
	waitmovement 0
	removeobject VAR_0x800A
	return

PW_Shadow_EventScript_Shake:
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 1
	setvar VAR_0x8006, 6
	setvar VAR_0x8007, 2
	special ShakeCamera
	waitstate
	return

@ the ways onto the clearing (player and Emma side by side at (5,9) and (6,9))
PW_Shadow_Movement_K1E7:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	step_end
PW_Shadow_Movement_K1E8:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	step_end
PW_Shadow_Movement_K1E9:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1PlayerS7:
	walk_up
	walk_up
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1EmmaS7:
	walk_up
	walk_up
	walk_up
	walk_left
	step_end
PW_Shadow_Movement_K1PlayerS8:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1EmmaS8:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1PlayerS9:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1EmmaS9:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1PlayerS10:
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_K1EmmaS10:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

PW_Shadow_Movement_LookLeftRight:
	face_left
	delay_16
	delay_16
	face_right
	delay_16
	delay_16
	step_end
PW_Shadow_Movement_Right3:
	walk_right
	walk_right
	walk_right
	step_end
PW_Shadow_Movement_Right2:
	walk_right
	walk_right
	step_end
PW_Shadow_Movement_Left4:
	walk_left
	walk_left
	walk_left
	walk_left
	step_end
PW_Shadow_Movement_Up2FaceLeft:
	walk_up
	walk_up
	face_left
	step_end
PW_Shadow_Movement_LeapDown:
	jump_2_down
	face_down
	step_end
PW_Shadow_Movement_KnockedLeft:
	lock_facing_direction
	walk_fast_left
	walk_fast_left
	unlock_facing_direction
	step_end
PW_Shadow_Movement_KnockedRight:
	lock_facing_direction
	walk_fast_right
	walk_fast_right
	unlock_facing_direction
	step_end
PW_Shadow_Movement_BackLeft:
	lock_facing_direction
	walk_left
	unlock_facing_direction
	step_end
@ R-12, from (2,8) round R-07 to face the player at (4,9)
PW_Shadow_Movement_R12Steps:
	walk_right
	walk_right
	walk_down
	face_right
	step_end
PW_Shadow_Movement_RunLeft:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end
PW_Shadow_Movement_RunRight:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end
PW_Shadow_Movement_RunDown:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
@ {WES} from (5,7): east and down the south path
PW_Shadow_Movement_WesLeaves:
	walk_right
	walk_right
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end
@ Emma from (6,9): east and down the south path
PW_Shadow_Movement_EmmaLeavesK1:
	walk_right
	walk_down
	walk_down
	walk_down
	step_end

@ =============================================================================================
@ Missions 2-10: shared pieces

@ Emma at a mission's meeting place: VAR_0x8004 = the mission, VAR_0x8008 = her local id
PW_Shadow_EventScript_Meet:
	lock
	faceplayer
	special PW_ShadowBufferStrings
	specialvar VAR_RESULT, PW_ShadowMissionState
	goto_if_eq VAR_RESULT, SHADOW_STATE_ACTIVE, PW_Shadow_EventScript_MeetRejoin
	goto_if_eq VAR_RESULT, SHADOW_STATE_BUSY, PW_Shadow_EventScript_EmmaBusy
	applymovement VAR_0x8008, Common_Movement_ExclamationMark
	waitmovement 0
	setvar VAR_0x8005, 0
	special PW_ShadowMeetText
	msgbox gStringVar4, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Shadow_EventScript_MeetNo
	setvar VAR_0x8005, 2
	special PW_ShadowMeetText
	msgbox gStringVar4, MSGBOX_DEFAULT
	special PW_ShadowStartMission
	goto PW_Shadow_EventScript_MeetJoin
PW_Shadow_EventScript_MeetRejoin:
	msgbox PW_Text_ShadowEmma_Follow, MSGBOX_DEFAULT
PW_Shadow_EventScript_MeetJoin:
	closemessage
	removeobject VAR_0x8008
	call PW_Shadow_EventScript_EmmaJoins
	release
	end
PW_Shadow_EventScript_MeetNo:
	setvar VAR_0x8005, 1
	special PW_ShadowMeetText
	msgbox gStringVar4, MSGBOX_DEFAULT
	release
	end

@ the following Emma steps into a scene as the scene's Emma (VAR_0x8004 = that object's local id), where she was
PW_Shadow_EventScript_EmmaIn:
	special PW_ShadowEmmaToScene
	destroyfollowernpc
	addobject VAR_0x8004
	special PW_ShadowSceneFace
	return

@ the scene's Emma (VAR_0x8004) follows the player again
PW_Shadow_EventScript_EmmaOut:
	removeobject VAR_0x8004
	call PW_Shadow_EventScript_EmmaJoins
	return

@ the Snag Arm reacts: the screen tints purple, a chime, and the Pokémon (VAR_0x800B) reacts
PW_Shadow_EventScript_Aura:
	setvar VAR_0x8004, 1
	special PW_ShadowAuraTint
	playse SE_M_NIGHTMARE
	applymovement VAR_0x800B, Common_Movement_ExclamationMark
	waitmovement 0
	waitse
	delay 20
	setvar VAR_0x8004, 0
	special PW_ShadowAuraTint
	delay 16
	return

@ a flash of white (the screen fades out and back)
PW_Shadow_EventScript_Flash:
	fadescreenspeed FADE_TO_WHITE, 0
	fadescreenspeed FADE_FROM_WHITE, 0
	return

@ a mission's end: VAR_0x8004 = the mission
PW_Shadow_EventScript_Finish:
	special PW_ShadowFinishMission
	return

PW_Shadow_Movement_Spin:
	face_left
	delay_4
	face_up
	delay_4
	face_right
	delay_4
	face_down
	delay_4
	face_left
	delay_4
	face_up
	delay_4
	face_right
	delay_4
	face_down
	step_end
PW_Shadow_Movement_JumpInPlace:
	jump_in_place_down
	step_end
PW_Shadow_Movement_Up:
	walk_up
	step_end
PW_Shadow_Movement_Down:
	walk_down
	step_end
PW_Shadow_Movement_Left:
	walk_left
	step_end
PW_Shadow_Movement_Right:
	walk_right
	step_end
PW_Shadow_Movement_Anger:
	emote_x
	step_end
PW_Shadow_Movement_DoubleExcl:
	emote_double_exclamation_mark
	step_end
PW_Shadow_Movement_Heart:
	emote_heart
	step_end

@ =============================================================================================
@ Mission 2: Two Island, "The Gift-Giver"

PW_Shadow_EventScript_K2Emma::
	setvar VAR_0x8004, SHADOW_K2
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K2_EMMA
	goto PW_Shadow_EventScript_Meet

@ the kids, each with a gift Pokémon beside them; the Snag Arm reacts to each Pokémon
PW_Shadow_EventScript_K2Boy::
	lock
	faceplayer
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK2_Boy, MSGBOX_DEFAULT
	closemessage
	goto_if_set FLAG_SHADOW_K2_BOY, PW_Shadow_EventScript_K2Release
	setflag FLAG_SHADOW_K2_BOY
	setvar VAR_0x800B, LOCALID_PW_SHADOW_K2_POOCHYENA
	call PW_Shadow_EventScript_Aura
	playmoncry SPECIES_POOCHYENA, CRY_MODE_ENCOUNTER
	waitmoncry
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK2_Aura, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K2Release

PW_Shadow_EventScript_K2Girl::
	lock
	faceplayer
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK2_Girl, MSGBOX_DEFAULT
	closemessage
	goto_if_set FLAG_SHADOW_K2_GIRL, PW_Shadow_EventScript_K2Release
	setflag FLAG_SHADOW_K2_GIRL
	setvar VAR_0x800B, LOCALID_PW_SHADOW_K2_SHELLDER
	call PW_Shadow_EventScript_Aura
	playmoncry SPECIES_SHELLDER, CRY_MODE_ENCOUNTER
	waitmoncry
PW_Shadow_EventScript_K2Release:
	release
	end

PW_Shadow_EventScript_K2Poochyena::
	lock
	playmoncry SPECIES_POOCHYENA, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_SHADOW_K2_POOCHYENA, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	waitmoncry
	release
	end

PW_Shadow_EventScript_K2Shellder::
	lock
	playmoncry SPECIES_SHELLDER, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_SHADOW_K2_SHELLDER, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	waitmoncry
	release
	end

@ Where Lostelle is: back from the Sevii Islands, FireRed moves her home to Three Island
@ (CinnabarIsland_EventScript_ReturnFromSeviiIslands); during Mission 2, until the old man is
@ found, she's at the Game Corner with her dad and her Snubbull
PW_Shadow_EventScript_K2LostellePlace::
	goto_if_lt VAR_MAP_SCENE_CINNABAR_ISLAND, 4, PW_Shadow_EventScript_K2PlaceDone
	setflag FLAG_HIDE_TWO_ISLAND_GAME_CORNER_LOSTELLE
	clearflag FLAG_HIDE_LOSTELLE_IN_HER_HOME
	goto_if_ne VAR_PW_SHADOW_MISSION, SHADOW_K2 + 1, PW_Shadow_EventScript_K2PlaceDone
	goto_if_set FLAG_SHADOW_K2_OLDMAN, PW_Shadow_EventScript_K2PlaceDone
	clearflag FLAG_HIDE_TWO_ISLAND_GAME_CORNER_LOSTELLE
	setflag FLAG_HIDE_LOSTELLE_IN_HER_HOME
PW_Shadow_EventScript_K2PlaceDone:
	return

@ Lostelle and her dad (their own scripts send them here during Mission 2)
PW_Shadow_EventScript_K2Lostelle::
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK2_Lostelle, MSGBOX_DEFAULT
	closemessage
	goto_if_set FLAG_SHADOW_K2_LOSTELLE, PW_Shadow_EventScript_K2Release
	setflag FLAG_SHADOW_K2_LOSTELLE
	setvar VAR_0x800B, LOCALID_PW_SHADOW_K2_SNUBBULL
	call PW_Shadow_EventScript_Aura
	playmoncry SPECIES_SNUBBULL, CRY_MODE_ENCOUNTER
	waitmoncry
	release
	end

PW_Shadow_EventScript_K2Snubbull::
	lock
	playmoncry SPECIES_SNUBBULL, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_SHADOW_K2_SNUBBULL, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	waitmoncry
	release
	end

PW_Shadow_EventScript_K2Dad::
	special PW_ShadowBufferStrings
	goto_if_unset FLAG_SHADOW_K2_BOY, PW_Shadow_EventScript_K2NotYet
	goto_if_unset FLAG_SHADOW_K2_GIRL, PW_Shadow_EventScript_K2NotYet
	goto_if_unset FLAG_SHADOW_K2_LOSTELLE, PW_Shadow_EventScript_K2NotYet
	msgbox PW_Text_ShadowK2_Dad, MSGBOX_DEFAULT
	setflag FLAG_SHADOW_K2_LEAD
	release
	end
PW_Shadow_EventScript_K2NotYet:
	msgbox PW_Text_ShadowK2_NotYet, MSGBOX_DEFAULT
	release
	end

@ Cape Brink: the gift-giver, below the house
PW_Shadow_EventScript_K2OldMan::
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PW_SHADOW_K2_OLDMAN, Common_Movement_FacePlayer
	waitmovement 0
	setvar VAR_0x8004, LOCALID_PW_SHADOW_K2_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	msgbox PW_Text_ShadowK2_OldMan, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K2_OLDMAN, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	@ he spins round, and in a flash he's a Cipher grunt
	applymovement LOCALID_PW_SHADOW_K2_OLDMAN, PW_Shadow_Movement_Spin
	waitmovement 0
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_SHADOW_K2_OLDMAN
	addobject LOCALID_PW_SHADOW_K2_R21
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_SHADOW_K2_R21, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK2_Reveal, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K2_SCENE_EMMA, PW_Shadow_Movement_Anger
	waitmovement 0
	pw_shadow_battle TRAINER_PW_SHADOW_K2_R21, PW_Text_ShadowK2_R21_Intro, PW_Text_ShadowK2_R21_Defeat, PW_Shadow_EventScript_K2Beat
	goto PW_Shadow_EventScript_K2Beat

PW_Shadow_EventScript_K2Beat:
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K2_OLDMAN
	msgbox PW_Text_ShadowK2_Flee, MSGBOX_DEFAULT
	closemessage
	@ a smoke ball: a flash, and he's gone
	playse SE_M_EXPLOSION
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_SHADOW_K2_R21
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_SHADOW_K2_SCENE_EMMA, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K2_SCENE_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK2_Cipher, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_K2_HOME
	warp MAP_TWO_ISLAND, 39, 11
	waitstate
	end

@ back on Two Island, below Lostelle's house: Lostelle runs out
PW_Shadow_EventScript_K2Home::
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	addobject LOCALID_PW_SHADOW_K2_END_EMMA
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	delay 20
	playse SE_EXIT
	addobject LOCALID_PW_SHADOW_K2_END_LOSTELLE
	applymovement LOCALID_PW_SHADOW_K2_END_LOSTELLE, PW_Shadow_Movement_RunDown1
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K2_END_EMMA, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK2_End, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K2_END_LOSTELLE, PW_Shadow_Movement_Heart
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K2_END_LOSTELLE, PW_Shadow_Movement_Up
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_K2_END_LOSTELLE
	applymovement LOCALID_PW_SHADOW_K2_END_EMMA, PW_Shadow_Movement_K2EmmaLeaves
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K2_END_EMMA
	setvar VAR_0x8004, SHADOW_K2
	call PW_Shadow_EventScript_Finish
	releaseall
	end

PW_Shadow_Movement_RunDown1:
	walk_fast_down
	face_down
	step_end
@ Emma from (40,11): round the player and away west
PW_Shadow_Movement_K2EmmaLeaves:
	walk_down
	walk_left
	walk_left
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

@ =============================================================================================
@ Mission 3: Four Island, "Cold Release"

PW_Shadow_EventScript_K3Emma::
	setvar VAR_0x8004, SHADOW_K3
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K3_EMMA
	goto PW_Shadow_EventScript_Meet

@ after the first wild Shadow Pokémon (src/pw_shadow.c: PW_ShadowFrameScript)
PW_Shadow_EventScript_K3WildLine::
	lockall
	setflag FLAG_SHADOW_K3_WILD_LINE
	special PW_ShadowBufferStrings
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK3_Wild, MSGBOX_DEFAULT
	releaseall
	end

@ the back cavern: the player stops at (12,18), Emma beside at (11,18)
PW_Shadow_EventScript_K3CaveL::
	lockall
	destroyfollowernpc
	setobjectxyperm LOCALID_PW_SHADOW_K3_SCENE_EMMA, 11, 20
	addobject LOCALID_PW_SHADOW_K3_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_K3PlayerL
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, PW_Shadow_Movement_K3EmmaL
	goto PW_Shadow_EventScript_K3Cave
PW_Shadow_EventScript_K3CaveR::
	lockall
	destroyfollowernpc
	setobjectxyperm LOCALID_PW_SHADOW_K3_SCENE_EMMA, 12, 20
	addobject LOCALID_PW_SHADOW_K3_SCENE_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_Up
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, PW_Shadow_Movement_K3EmmaR

PW_Shadow_EventScript_K3Cave:
	waitmovement 0
	special PW_ShadowBufferStrings
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, Common_Movement_FaceUp
	waitmovement 0
	@ the scientist opens a capsule; a Shadow Snorunt bolts out and away
	applymovement LOCALID_PW_SHADOW_K3_SCI, Common_Movement_FaceRight
	waitmovement 0
	playse SE_DOOR
	addobject LOCALID_PW_SHADOW_K3_SNORUNT
	playmoncry SPECIES_SNORUNT, CRY_MODE_ENCOUNTER
	setvar VAR_0x800B, LOCALID_PW_SHADOW_K3_SNORUNT
	call PW_Shadow_EventScript_Aura
	applymovement LOCALID_PW_SHADOW_K3_SNORUNT, PW_Shadow_Movement_RunUp5
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K3_SNORUNT
	msgbox PW_Text_ShadowK3_Release, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K3_R33, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K3_R33, Common_Movement_FaceDown
	applymovement LOCALID_PW_SHADOW_K3_SCI, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK3_Company, MSGBOX_DEFAULT
	closemessage
	@ footsteps: Lorelei walks in from behind
	playse SE_EXIT
	addobject LOCALID_PW_SHADOW_K3_LORELEI
	applymovement LOCALID_PW_SHADOW_K3_LORELEI, PW_Shadow_Movement_Up3
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK3_Lorelei, MSGBOX_DEFAULT
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K3LoreleiHG
	msgbox PW_Text_ShadowK3_LoreleiFR, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K3Shall
PW_Shadow_EventScript_K3LoreleiHG:
	msgbox PW_Text_ShadowK3_LoreleiHG, MSGBOX_DEFAULT
PW_Shadow_EventScript_K3Shall:
	msgbox PW_Text_ShadowK3_Shall, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK3_Sci_Intro, MSGBOX_DEFAULT
	msgbox PW_Text_ShadowK3_R33_Intro, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K3Battle:
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K3Multi
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K3Battle
PW_Shadow_EventScript_K3Multi:
	multi_2_vs_2 TRAINER_PW_SHADOW_K3_SCIENTIST, PW_Text_ShadowK3_Sci_Defeat, TRAINER_PW_SHADOW_K3_R33, PW_Text_ShadowK3_R33_Defeat, PARTNER_PW_SHADOW_LORELEI
	switch VAR_RESULT
	case 1, PW_Shadow_EventScript_K3Won
	goto PW_Shadow_EventScript_LostMulti

PW_Shadow_EventScript_K3Won:
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K3_SCENE
	msgbox PW_Text_ShadowK3_Noted, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K3_SCI, PW_Shadow_Movement_RunUp5
	applymovement LOCALID_PW_SHADOW_K3_R33, PW_Shadow_Movement_RunUp5
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K3_SCI
	removeobject LOCALID_PW_SHADOW_K3_R33
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK3_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K3_LORELEI, PW_Shadow_Movement_Down4
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K3_LORELEI
	@ Emma looks into the empty capsule
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, PW_Shadow_Movement_Up2
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, Common_Movement_FaceDown
	applymovement LOCALID_PLAYER, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_ShadowK3_End, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K3_SCENE_EMMA, PW_Shadow_Movement_Down6
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K3_SCENE_EMMA
	setvar VAR_0x8004, SHADOW_K3
	call PW_Shadow_EventScript_Finish
	releaseall
	end

@ a lost multi battle: back to the last Pokémon Center (the scene waits to be tried again)
PW_Shadow_EventScript_LostMulti:
	fadescreen FADE_TO_BLACK
	special SetCB2WhiteOut
	waitstate
	end

PW_Shadow_Movement_K3PlayerL:
	walk_up
	walk_right
	step_end
PW_Shadow_Movement_K3EmmaL:
	walk_up
	walk_up
	step_end
PW_Shadow_Movement_K3EmmaR:
	walk_up
	walk_left
	walk_up
	step_end
PW_Shadow_Movement_RunUp5:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end
PW_Shadow_Movement_Up2:
	walk_up
	walk_up
	step_end
PW_Shadow_Movement_Up3:
	walk_up
	walk_up
	walk_up
	step_end
PW_Shadow_Movement_Down4:
	walk_down
	walk_down
	walk_down
	walk_down
	step_end
PW_Shadow_Movement_Down6:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ =============================================================================================
@ Mission 4: Five Island, "Lights in the Warehouse"

PW_Shadow_EventScript_K4Emma::
	setvar VAR_0x8004, SHADOW_K4
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K4_EMMA
	goto PW_Shadow_EventScript_Meet

@ the three guards in the meadow: each gives up one word of the password
PW_Shadow_EventScript_K4R41::
	trainerbattle_single TRAINER_PW_SHADOW_K4_R41, PW_Text_ShadowK4_R41_Intro, PW_Text_ShadowK4_R41_Defeat, PW_Shadow_EventScript_K4Word
	msgbox PW_Text_ShadowK4_R41_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K4R42::
	trainerbattle_single TRAINER_PW_SHADOW_K4_R42, PW_Text_ShadowK4_R42_Intro, PW_Text_ShadowK4_R42_Defeat, PW_Shadow_EventScript_K4Word
	msgbox PW_Text_ShadowK4_R42_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K4R43::
	trainerbattle_single TRAINER_PW_SHADOW_K4_R43, PW_Text_ShadowK4_R43_Intro, PW_Text_ShadowK4_R43_Defeat, PW_Shadow_EventScript_K4Word
	msgbox PW_Text_ShadowK4_R43_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K4Word:
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R41, PW_Shadow_EventScript_K4WordEnd
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R42, PW_Shadow_EventScript_K4WordEnd
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R43, PW_Shadow_EventScript_K4WordEnd
	lockall
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowK4_AllWords, MSGBOX_DEFAULT
	releaseall
PW_Shadow_EventScript_K4WordEnd:
	end

@ the warehouse door: three words from a list
PW_Shadow_EventScript_K4Door::
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R41, PW_Shadow_EventScript_K4NeedWords
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R42, PW_Shadow_EventScript_K4NeedWords
	goto_if_not_defeated TRAINER_PW_SHADOW_K4_R43, PW_Shadow_EventScript_K4NeedWords
	msgbox PW_Text_ShadowK4_Keypad, MSGBOX_DEFAULT
	message PW_Text_ShadowK4_Word1
	waitmessage
	call PW_Shadow_EventScript_K4Words
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K4Buzz
	message PW_Text_ShadowK4_Word2
	waitmessage
	call PW_Shadow_EventScript_K4Words
	goto_if_ne VAR_RESULT, 1, PW_Shadow_EventScript_K4Buzz
	message PW_Text_ShadowK4_Word3
	waitmessage
	call PW_Shadow_EventScript_K4Words
	goto_if_ne VAR_RESULT, 2, PW_Shadow_EventScript_K4Buzz
	closemessage
	playse SE_PIN
	waitse
	playse SE_DOOR
	setflag FLAG_SHADOW_K4_DOOR
	msgbox PW_Text_ShadowK4_Opened, MSGBOX_DEFAULT
	releaseall
	end
PW_Shadow_EventScript_K4Buzz:
	closemessage
	playse SE_FAILURE
	msgbox PW_Text_ShadowK4_Buzz, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K4StepBack
PW_Shadow_EventScript_K4NeedWords:
	msgbox PW_Text_ShadowK4_Locked, MSGBOX_DEFAULT
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK4_NeedWords, MSGBOX_DEFAULT
PW_Shadow_EventScript_K4StepBack:
	closemessage
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_BackDown
	waitmovement 0
	releaseall
	end

PW_Shadow_EventScript_K4Words:
	dynmultichoice 18, 2, TRUE, 4, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ShadowK4_WordShadow, PW_Text_ShadowK4_WordHearts, PW_Text_ShadowK4_WordSleep, PW_Text_ShadowK4_WordCipher
	return

PW_Text_ShadowK4_WordShadow:
	.string "SHADOW$"
PW_Text_ShadowK4_WordHearts:
	.string "HEARTS$"
PW_Text_ShadowK4_WordSleep:
	.string "SLEEP$"
PW_Text_ShadowK4_WordCipher:
	.string "CIPHER$"

PW_Shadow_Movement_BackDown:
	lock_facing_direction
	walk_down
	unlock_facing_direction
	step_end

@ inside, just in from the door: Emma goes back out to draw the patrols off
PW_Shadow_EventScript_K4Inside::
	goto_if_set FLAG_SHADOW_K4_INSIDE, PW_Shadow_EventScript_K4WordEnd
	lockall
	special PW_ShadowBufferStrings
	destroyfollowernpc
	setobjectxyperm LOCALID_PW_SHADOW_K4_SCENE_EMMA, 24, 25
	addobject LOCALID_PW_SHADOW_K4_SCENE_EMMA
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	applymovement LOCALID_PW_SHADOW_K4_SCENE_EMMA, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK4_Distract, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K4_SCENE_EMMA, Common_Movement_FaceDown
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_K4_SCENE_EMMA
	setflag FLAG_SHADOW_K4_INSIDE
	delay 30
	msgbox PW_Text_ShadowK4_Shout, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K4_R44, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_SHADOW_K4_R45, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	releaseall
	end

@ the patrols: seen, beaten, and walked back to the door
PW_Shadow_EventScript_K4R44::
	trainerbattle_single TRAINER_PW_SHADOW_K4_R44, PW_Text_ShadowK4_R44_Intro, PW_Text_ShadowK4_R44_Defeat, PW_Shadow_EventScript_K4Caught
	msgbox PW_Text_ShadowK4_R44_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K4R45::
	trainerbattle_single TRAINER_PW_SHADOW_K4_R45, PW_Text_ShadowK4_R45_Intro, PW_Text_ShadowK4_R45_Defeat, PW_Shadow_EventScript_K4Caught
	msgbox PW_Text_ShadowK4_R45_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K4Caught:
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_K4_BACK
	warpsilent MAP_FIVE_ISLAND_ROCKET_WAREHOUSE, 24, 24
	waitstate
	end
PW_Shadow_EventScript_K4Back::
	lockall
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK4_Caught, MSGBOX_DEFAULT
	releaseall
	end

@ the back office
PW_Shadow_EventScript_K4Sci::
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PW_SHADOW_K4_SCI, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K4_SCI, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK4_Office, MSGBOX_DEFAULT
	closemessage
	pw_shadow_battle TRAINER_PW_SHADOW_K4_SCIENTIST, PW_Text_ShadowK4_Sci_Intro, PW_Text_ShadowK4_Sci_Defeat, PW_Shadow_EventScript_K4SciBeat
	goto PW_Shadow_EventScript_K4SciBeat

PW_Shadow_EventScript_K4SciBeat:
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K4_OFFICE
	@ he runs out of the back
	applymovement LOCALID_PW_SHADOW_K4_SCI, PW_Shadow_Movement_K4SciRuns
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_K4_SCI
	@ Emma comes in from the front, out of breath
	addobject LOCALID_PW_SHADOW_K4_END_EMMA
	applymovement LOCALID_PW_SHADOW_K4_END_EMMA, PW_Shadow_Movement_RunUp1
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K4_END_EMMA, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK4_EmmaBack, MSGBOX_DEFAULT
	closemessage
	@ the computer, then the desk
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	playse SE_SELECT
	msgbox PW_Text_ShadowK4_Computer, MSGBOX_DEFAULT
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playse SE_SELECT
	msgbox PW_Text_ShadowK4_Desk, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK4_Manifest, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K4_END_EMMA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK4_End, MSGBOX_DEFAULT
	closemessage
	@ Emma goes to free the capsules
	applymovement LOCALID_PW_SHADOW_K4_END_EMMA, PW_Shadow_Movement_K4EmmaLeaves
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K4_END_EMMA
	setvar VAR_0x8004, SHADOW_K4
	call PW_Shadow_EventScript_Finish
	releaseall
	end

@ the scientist from (25,11): up and out the back, east
PW_Shadow_Movement_K4SciRuns:
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	step_end
PW_Shadow_Movement_RunUp1:
	walk_fast_up
	step_end
@ Emma from (24,12): back south towards the capsules by the door
PW_Shadow_Movement_K4EmmaLeaves:
	walk_down
	walk_down
	walk_down
	step_end

@ =============================================================================================
@ Mission 5: Celadon City, "Under New Management"

@ Emma at a slot machine (FireRed era / later Kanto)
PW_Shadow_EventScript_K5EmmaFR::
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K5_EMMA_FR
	goto PW_Shadow_EventScript_K5Emma
PW_Shadow_EventScript_K5EmmaHG::
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K5_EMMA_HG
PW_Shadow_EventScript_K5Emma:
	lock
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, SHADOW_K5
	specialvar VAR_RESULT, PW_ShadowMissionState
	goto_if_eq VAR_RESULT, SHADOW_STATE_ACTIVE, PW_Shadow_EventScript_K5Rejoin
	goto_if_eq VAR_RESULT, SHADOW_STATE_BUSY, PW_Shadow_EventScript_EmmaBusy
	@ she's still pulling the lever
	playse SE_CLICK
	delay 16
	playse SE_FAILURE
	applymovement VAR_0x8008, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement VAR_0x8008, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK5_Ask, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Shadow_EventScript_K5No
	msgbox PW_Text_ShadowK5_Brief, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, SHADOW_K5
	special PW_ShadowStartMission
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K5DoorHG
	@ FireRed era: the switch behind the poster
	applymovement LOCALID_PW_SHADOW_K5_EMMA_FR, PW_Shadow_Movement_K5EmmaToPoster
	waitmovement 0
	playse SE_SWITCH
	msgbox PW_Text_ShadowK5_Switch, MSGBOX_DEFAULT
	closemessage
	playse SE_BANG
	call PW_Shadow_EventScript_Shake
	applymovement LOCALID_PW_SHADOW_K5_EMMA_FR, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_ShadowK5_Stairs, MSGBOX_DEFAULT
	closemessage
	removeobject LOCALID_PW_SHADOW_K5_EMMA_FR
	call PW_Shadow_EventScript_EmmaJoins
	release
	end
@ later Kanto: the staff door at the back, and its guard
PW_Shadow_EventScript_K5DoorHG:
	applymovement LOCALID_PW_SHADOW_K5_EMMA_HG, PW_Shadow_Movement_K5EmmaToGuard
	waitmovement 0
	msgbox PW_Text_ShadowK5_Guard, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K5_GUARD, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K5_GUARD, PW_Shadow_Movement_K5GuardRuns
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K5_GUARD
	applymovement LOCALID_PW_SHADOW_K5_EMMA_HG, Common_Movement_FaceUp
	waitmovement 0
	playse SE_DOOR
	msgbox PW_Text_ShadowK5_Stairs, MSGBOX_DEFAULT
	closemessage
	removeobject LOCALID_PW_SHADOW_K5_EMMA_HG
	call PW_Shadow_EventScript_EmmaJoins
	playse SE_EXIT
	warp MAP_ROCKET_HIDEOUT_B1F, 12, 3
	waitstate
	end
PW_Shadow_EventScript_K5Rejoin:
	msgbox PW_Text_ShadowEmma_Follow, MSGBOX_DEFAULT
	closemessage
	removeobject VAR_0x8008
	call PW_Shadow_EventScript_EmmaJoins
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_K5Release
	playse SE_EXIT
	warp MAP_ROCKET_HIDEOUT_B1F, 12, 3
	waitstate
	end
PW_Shadow_EventScript_K5No:
	msgbox PW_Text_ShadowK5_No, MSGBOX_DEFAULT
PW_Shadow_EventScript_K5Release:
	release
	end

@ Emma from her slot machine (4,9) to the poster (11,2)
PW_Shadow_Movement_K5EmmaToPoster:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	walk_up
	face_up
	step_end
@ Emma from her slot machine (4,7) to the guard at the back (10,3)
PW_Shadow_Movement_K5EmmaToGuard:
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	face_up
	step_end
PW_Shadow_Movement_K5GuardRuns:
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

@ B1F: Erika at the bottom of the stairs
PW_Shadow_EventScript_K5Erika::
	lockall
	special PW_ShadowBufferStrings
	addobject LOCALID_PW_SHADOW_K5_ERIKA
	applymovement LOCALID_PW_SHADOW_K5_ERIKA, PW_Shadow_Movement_K5ErikaSteps
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK5_Erika, MSGBOX_DEFAULT
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K5ErikaHG
	msgbox PW_Text_ShadowK5_ErikaFR, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K5ErikaJoin
PW_Shadow_EventScript_K5ErikaHG:
	msgbox PW_Text_ShadowK5_ErikaHG, MSGBOX_DEFAULT
PW_Shadow_EventScript_K5ErikaJoin:
	msgbox PW_Text_ShadowK5_ErikaJoin, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SHADOW_K5_ERIKA
	@ she goes on ahead, down the stairs
	applymovement LOCALID_PW_SHADOW_K5_ERIKA, PW_Shadow_Movement_K5ErikaAhead
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_K5_ERIKA
	releaseall
	end
@ Erika from (15,5) up to (15,4); then on to the stairs down (17,2)
PW_Shadow_Movement_K5ErikaSteps:
	walk_up
	face_left
	step_end
PW_Shadow_Movement_K5ErikaAhead:
	walk_right
	walk_right
	walk_up
	walk_up
	step_end

@ the grunts on B1F and B2F
PW_Shadow_EventScript_K5R51::
	trainerbattle_single TRAINER_PW_SHADOW_K5_R51, PW_Text_ShadowK5_R51_Intro, PW_Text_ShadowK5_R51_Defeat
	msgbox PW_Text_ShadowK5_R51_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K5R52::
	trainerbattle_single TRAINER_PW_SHADOW_K5_R52, PW_Text_ShadowK5_R52_Intro, PW_Text_ShadowK5_R52_Defeat
	msgbox PW_Text_ShadowK5_R52_After, MSGBOX_AUTOCLOSE
	end

@ B3F: R-53 and R-54 in front of the stairs down; Erika is waiting for the player
PW_Shadow_EventScript_K5Block::
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, LOCALID_PW_SHADOW_K5_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_SHADOW_K5_R53, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_SHADOW_K5_R54, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K5_R53, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	@ Erika catches up from behind
	addobject LOCALID_PW_SHADOW_K5_ERIKA3
	@ beside the player on the free side (Emma has taken the tile behind them)
	getplayerxy VAR_0x8005, VAR_0x8006
	call_if_eq VAR_0x8005, 15, PW_Shadow_EventScript_K5ErikaRight
	call_if_ne VAR_0x8005, 15, PW_Shadow_EventScript_K5ErikaLeft
	msgbox PW_Text_ShadowK5_Block, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_ShadowK5_R54_Intro, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K5Battle:
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K5Multi
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K5Battle
PW_Shadow_EventScript_K5Multi:
	multi_2_vs_2 TRAINER_PW_SHADOW_K5_R53, PW_Text_ShadowK5_R53_Defeat, TRAINER_PW_SHADOW_K5_R54, PW_Text_ShadowK5_R54_Defeat, PARTNER_PW_SHADOW_ERIKA
	switch VAR_RESULT
	case 1, PW_Shadow_EventScript_K5Won
	goto PW_Shadow_EventScript_LostMulti

PW_Shadow_EventScript_K5Won:
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K5_DOUBLE
	@ the switch on the wall: the cages open and their Pokémon run for the stairs up
	applymovement LOCALID_PLAYER, Common_Movement_FaceLeft
	waitmovement 0
	playse SE_SWITCH
	msgbox PW_Text_ShadowK5_Cages, MSGBOX_DEFAULT
	closemessage
	playse SE_DOOR
	addobject LOCALID_PW_SHADOW_K5_MON1
	addobject LOCALID_PW_SHADOW_K5_MON2
	addobject LOCALID_PW_SHADOW_K5_MON3
	playmoncry SPECIES_GROWLITHE, CRY_MODE_NORMAL
	applymovement LOCALID_PW_SHADOW_K5_MON1, PW_Shadow_Movement_K5MonsRun
	applymovement LOCALID_PW_SHADOW_K5_MON2, PW_Shadow_Movement_K5MonsRun
	applymovement LOCALID_PW_SHADOW_K5_MON3, PW_Shadow_Movement_K5MonsRun
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K5_MON1
	removeobject LOCALID_PW_SHADOW_K5_MON2
	removeobject LOCALID_PW_SHADOW_K5_MON3
	applymovement LOCALID_PW_SHADOW_K5_ERIKA3, PW_Shadow_Movement_Heart
	waitmovement 0
	msgbox PW_Text_ShadowK5_InTime, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K5_R53, PW_Shadow_Movement_K5Flee53
	applymovement LOCALID_PW_SHADOW_K5_R54, PW_Shadow_Movement_K5Flee54
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_K5_R53
	removeobject LOCALID_PW_SHADOW_K5_R54
	applymovement LOCALID_PW_SHADOW_K5_SCENE_EMMA, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowK5_End, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K5_ERIKA3, PW_Shadow_Movement_K5ErikaLeaves
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K5_ERIKA3
	applymovement LOCALID_PW_SHADOW_K5_SCENE_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK5_Out, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, SHADOW_K5
	call PW_Shadow_EventScript_Finish
	@ out onto the Game Corner floor
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K5OutHG
	warp MAP_CELADON_CITY_GAME_CORNER, 10, 12
	waitstate
	end
PW_Shadow_EventScript_K5OutHG:
	warp MAP_CELADON_CITY_GAME_CORNER_HNS, 3, 11
	waitstate
	end

PW_Shadow_EventScript_K5ErikaRight:
	applymovement LOCALID_PW_SHADOW_K5_ERIKA3, PW_Shadow_Movement_K5Erika3R
	waitmovement 0
	return
PW_Shadow_EventScript_K5ErikaLeft:
	applymovement LOCALID_PW_SHADOW_K5_ERIKA3, PW_Shadow_Movement_K5Erika3L
	waitmovement 0
	return
@ Erika from (16,24) up beside the player: to (16,20) when they stand at (15,20), else to (15,20)
PW_Shadow_Movement_K5Erika3R:
	walk_up
	walk_up
	walk_up
	walk_up
	face_up
	step_end
PW_Shadow_Movement_K5Erika3L:
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	face_up
	step_end
PW_Shadow_Movement_K5MonsRun:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
@ R-53 (15,19) onto the stairs down (15,18); R-54 (16,19) after him
PW_Shadow_Movement_K5Flee53:
	walk_fast_up
	step_end
PW_Shadow_Movement_K5Flee54:
	walk_fast_up
	walk_fast_left
	step_end
PW_Shadow_Movement_K5ErikaLeaves:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ steps that only need resetting on arrival (their scenes finish before the warp)
PW_Shadow_EventScript_K5Out::
PW_Shadow_EventScript_K7Gate::
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	end

@ =============================================================================================
@ Mission 6: Lavender Town, "Not a Ghost" (FireRed era: Pokémon Tower; later Kanto: the Radio Tower)

PW_Shadow_EventScript_K6EmmaFR::
	setvar VAR_0x8004, SHADOW_K6
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K6_EMMA_FR
	goto PW_Shadow_EventScript_Meet
PW_Shadow_EventScript_K6EmmaHG::
	setvar VAR_0x8004, SHADOW_K6
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K6_EMMA_HG
	goto PW_Shadow_EventScript_Meet

@ the tower's disguised grunts: next to one, its Channeler robe drops in a flash
PW_Shadow_EventScript_K6Near61::
	goto_if_ne VAR_PW_SHADOW_MISSION, SHADOW_K6 + 1, PW_Shadow_EventScript_K6NearEnd
PW_Shadow_EventScript_K6D61::
	lockall
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K6_D61
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R61
	call PW_Shadow_EventScript_K6Reveal
	pw_shadow_battle TRAINER_PW_SHADOW_K6_R61, PW_Text_ShadowK6_R61_Intro, PW_Text_ShadowK6_R61_Defeat, PW_Shadow_EventScript_K6Robe61
	goto PW_Shadow_EventScript_K6Robe61
PW_Shadow_EventScript_K6Robe61:
	msgbox PW_Text_ShadowK6_R61_After, MSGBOX_DEFAULT
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R61
	goto PW_Shadow_EventScript_K6Vanish
PW_Shadow_EventScript_K6Near62::
	goto_if_ne VAR_PW_SHADOW_MISSION, SHADOW_K6 + 1, PW_Shadow_EventScript_K6NearEnd
PW_Shadow_EventScript_K6D62::
	lockall
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K6_D62
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R62
	call PW_Shadow_EventScript_K6Reveal
	pw_shadow_battle TRAINER_PW_SHADOW_K6_R62, PW_Text_ShadowK6_R62_Intro, PW_Text_ShadowK6_R62_Defeat, PW_Shadow_EventScript_K6Robe62
	goto PW_Shadow_EventScript_K6Robe62
PW_Shadow_EventScript_K6Robe62:
	msgbox PW_Text_ShadowK6_R62_After, MSGBOX_DEFAULT
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R62
	goto PW_Shadow_EventScript_K6Vanish
PW_Shadow_EventScript_K6Near63::
	goto_if_ne VAR_PW_SHADOW_MISSION, SHADOW_K6 + 1, PW_Shadow_EventScript_K6NearEnd
PW_Shadow_EventScript_K6D63::
	lockall
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K6_D63
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R63
	call PW_Shadow_EventScript_K6Reveal
	pw_shadow_battle TRAINER_PW_SHADOW_K6_R63, PW_Text_ShadowK6_R63_Intro, PW_Text_ShadowK6_R63_Defeat, PW_Shadow_EventScript_K6Robe63
	goto PW_Shadow_EventScript_K6Robe63
PW_Shadow_EventScript_K6Robe63:
	msgbox PW_Text_ShadowK6_R63_After, MSGBOX_DEFAULT
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K6_R63
	goto PW_Shadow_EventScript_K6Vanish
PW_Shadow_EventScript_K6NearEnd:
	end

@ VAR_0x8008 = the Channeler, VAR_0x8009 = the grunt under the robe (same tile)
PW_Shadow_EventScript_K6Reveal:
	applymovement VAR_0x8008, Common_Movement_FacePlayer
	waitmovement 0
	applymovement VAR_0x8008, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject VAR_0x8008
	addobject VAR_0x8009
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement VAR_0x8009, Common_Movement_FacePlayer
	waitmovement 0
	return
@ the grunt slinks off (gone for good once the map reloads)
PW_Shadow_EventScript_K6Vanish:
	closemessage
	fadescreenspeed FADE_TO_BLACK, 0
	removeobject VAR_0x8009
	fadescreenspeed FADE_FROM_BLACK, 0
	releaseall
	end

@ 7F: Mr. Fuji kneeling by a Shadow Gengar
PW_Shadow_EventScript_K6Top::
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, LOCALID_PW_SHADOW_K6_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_SHADOW_K6_SCENE_EMMA, Common_Movement_FaceUp
	waitmovement 0
	setvar VAR_0x800B, LOCALID_PW_SHADOW_K6_GENGAR
	call PW_Shadow_EventScript_Aura
	applymovement LOCALID_PW_SHADOW_K6_SCENE_EMMA, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K6_FUJI, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK6_Fuji, MSGBOX_DEFAULT
	closemessage
	@ Mr. Fuji speaks quietly; the Gengar's aura pulses three times, then softens
	applymovement LOCALID_PW_SHADOW_K6_FUJI, Common_Movement_FaceRight
	waitmovement 0
	fadescreenspeed FADE_TO_BLACK, 2
	delay 30
	fadescreenspeed FADE_FROM_BLACK, 2
	call PW_Shadow_EventScript_K6Pulse
	call PW_Shadow_EventScript_K6Pulse
	call PW_Shadow_EventScript_K6Pulse
	playmoncry SPECIES_GENGAR, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_PW_SHADOW_K6_GENGAR, PW_Shadow_Movement_Heart
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K6_FUJI, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK6_Listening, MSGBOX_DEFAULT
	closemessage
	call PW_Shadow_EventScript_K6GiveGengar
	removeobject LOCALID_PW_SHADOW_K6_GENGAR
	msgbox PW_Text_ShadowK6_HowKnew, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SHADOW_K6_TOP
	setvar VAR_0x800A, LOCALID_PW_SHADOW_K6_SCENE_EMMA
	goto PW_Shadow_EventScript_K6End

PW_Shadow_EventScript_K6Pulse:
	setvar VAR_0x8004, 1
	special PW_ShadowAuraTint
	playse SE_M_NIGHTMARE
	delay 24
	setvar VAR_0x8004, 0
	special PW_ShadowAuraTint
	delay 24
	return

PW_Shadow_EventScript_K6GiveGengar:
	setvar VAR_0x8004, SPECIES_GENGAR
	setvar VAR_0x8005, 68
	special PW_ShadowGiveShadowMon
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_ShadowK6_GotGengar
	waitmessage
	waitfanfare
	waitbuttonpress
	closemessage
	return

@ both eras: Emma's wrap-up (the scene's Emma is out)
@ VAR_0x800A = the scene's Emma
PW_Shadow_EventScript_K6End:
	applymovement VAR_0x800A, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK6_End, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x800A, PW_Shadow_Movement_Down4
	waitmovement 0
	removeobject VAR_0x800A
	setvar VAR_0x8004, SHADOW_K6
	call PW_Shadow_EventScript_Finish
	releaseall
	end

@ later Kanto: the Radio Tower
PW_Shadow_EventScript_K6H61::
	trainerbattle_single TRAINER_PW_SHADOW_K6_H61, PW_Text_ShadowK6_H61_Intro, PW_Text_ShadowK6_H61_Defeat
	msgbox PW_Text_ShadowK6_H61_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K6H62::
	trainerbattle_single TRAINER_PW_SHADOW_K6_H62, PW_Text_ShadowK6_H62_Intro, PW_Text_ShadowK6_H62_Defeat
	msgbox PW_Text_ShadowK6_H62_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K6DJ::
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PW_SHADOW_K6_DJ, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK6_DJ, MSGBOX_DEFAULT
	closemessage
	pw_shadow_battle TRAINER_PW_SHADOW_K6_H63, PW_Text_ShadowK6_H63_Intro, PW_Text_ShadowK6_H63_Defeat, PW_Shadow_EventScript_K6DJBeat
	goto PW_Shadow_EventScript_K6DJBeat
PW_Shadow_EventScript_K6DJBeat:
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K6_TOP
	applymovement LOCALID_PW_SHADOW_K6_DJ, PW_Shadow_Movement_K6DJRuns
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K6_DJ
	@ the transmitter, by the microphone
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playse SE_SWITCH
	msgbox PW_Text_ShadowK6_Transmitter, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK6_ToSoulHouse, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_K6_SOUL
	warp MAP_LAVENDER_TOWN_SOUL_HOUSE_HNS, 11, 16
	waitstate
	end
@ the DJ from (11,2): out past the lobby
PW_Shadow_Movement_K6DJRuns:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

@ the Soul House: Mr. Fuji at the altar
PW_Shadow_EventScript_K6Soul::
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	destroyfollowernpc
	addobject LOCALID_PW_SHADOW_K6_SOUL_EMMA
	applymovement LOCALID_PLAYER, PW_Shadow_Movement_Up4
	applymovement LOCALID_PW_SHADOW_K6_SOUL_EMMA, PW_Shadow_Movement_Up4
	waitmovement 0
	msgbox PW_Text_ShadowK6_SoulHouse, MSGBOX_DEFAULT
	closemessage
	call PW_Shadow_EventScript_K6GiveGengar
	applymovement LOCALID_PW_SHADOW_K6_SOUL_EMMA, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK6_ThanksFuji, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x800A, LOCALID_PW_SHADOW_K6_SOUL_EMMA
	goto PW_Shadow_EventScript_K6End

PW_Shadow_Movement_Up4:
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

@ =============================================================================================
@ Mission 7: Fuchsia City, "Poachers" (FireRed era: FireRed's Safari Zone and Koga; later Kanto: Heart & Soul's and Janine)

PW_Shadow_EventScript_K7EmmaFR::
	setvar VAR_0x8004, SHADOW_K7
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K7F_EMMA
	goto PW_Shadow_EventScript_Meet
PW_Shadow_EventScript_K7EmmaHG::
	setvar VAR_0x8004, SHADOW_K7
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K7H_EMMA
	goto PW_Shadow_EventScript_Meet

@ the gate's counter, with Emma along: no fee, no Safari Balls, no step limit (the gates jump here)
PW_Shadow_EventScript_K7Enter::
	lockall
	msgbox PW_Text_ShadowK7_GoIn, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkUp
	waitmovement 0
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K7EnterHG
	warp MAP_SAFARI_ZONE_CENTER, 26, 30
	waitstate
	end
PW_Shadow_EventScript_K7EnterHG:
	warp MAP_FUCHSIA_CITY_SAFARI_ZONE_BEACH_HNS, 1
	waitstate
	end

@ the trail's three poachers (sight Trainers, in both eras' zones)
PW_Shadow_EventScript_K7R71::
	trainerbattle_single TRAINER_PW_SHADOW_K7_R71, PW_Text_ShadowK7_R71_Intro, PW_Text_ShadowK7_R71_Defeat
	msgbox PW_Text_ShadowK7_R71_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K7R72::
	trainerbattle_single TRAINER_PW_SHADOW_K7_R72, PW_Text_ShadowK7_R72_Intro, PW_Text_ShadowK7_R72_Defeat
	msgbox PW_Text_ShadowK7_R72_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K7R73::
	trainerbattle_single TRAINER_PW_SHADOW_K7_R73, PW_Text_ShadowK7_R73_Intro, PW_Text_ShadowK7_R73_Defeat
	msgbox PW_Text_ShadowK7_R73_After, MSGBOX_AUTOCLOSE
	end

@ assembler names for the per-map local ids the macros below build (the C ones are gone by the time they run)
	.equ PWL_K10F_BLUE, LOCALID_PW_SHADOW_K10F_BLUE
	.equ PWL_K10F_DAISY, LOCALID_PW_SHADOW_K10F_DAISY
	.equ PWL_K10F_MICHAEL_IN, LOCALID_PW_SHADOW_K10F_MICHAEL_IN
	.equ PWL_K10F_NAGANADEL, LOCALID_PW_SHADOW_K10F_NAGANADEL
	.equ PWL_K10F_OAK, LOCALID_PW_SHADOW_K10F_OAK
	.equ PWL_K10F_R105, LOCALID_PW_SHADOW_K10F_R105
	.equ PWL_K10F_R105B, LOCALID_PW_SHADOW_K10F_R105B
	.equ PWL_K10F_R106, LOCALID_PW_SHADOW_K10F_R106
	.equ PWL_K10F_R106B, LOCALID_PW_SHADOW_K10F_R106B
	.equ PWL_K10F_SCENE_EMMA, LOCALID_PW_SHADOW_K10F_SCENE_EMMA
	.equ PWL_K10F_SCENE_EMMA2, LOCALID_PW_SHADOW_K10F_SCENE_EMMA2
	.equ PWL_K10F_VESPER, LOCALID_PW_SHADOW_K10F_VESPER
	.equ PWL_K10F_WES_IN, LOCALID_PW_SHADOW_K10F_WES_IN
	.equ PWL_K10H_BLUE, LOCALID_PW_SHADOW_K10H_BLUE
	.equ PWL_K10H_DAISY, LOCALID_PW_SHADOW_K10H_DAISY
	.equ PWL_K10H_MICHAEL_IN, LOCALID_PW_SHADOW_K10H_MICHAEL_IN
	.equ PWL_K10H_NAGANADEL, LOCALID_PW_SHADOW_K10H_NAGANADEL
	.equ PWL_K10H_OAK, LOCALID_PW_SHADOW_K10H_OAK
	.equ PWL_K10H_R105, LOCALID_PW_SHADOW_K10H_R105
	.equ PWL_K10H_R105B, LOCALID_PW_SHADOW_K10H_R105B
	.equ PWL_K10H_R106, LOCALID_PW_SHADOW_K10H_R106
	.equ PWL_K10H_R106B, LOCALID_PW_SHADOW_K10H_R106B
	.equ PWL_K10H_SCENE_EMMA, LOCALID_PW_SHADOW_K10H_SCENE_EMMA
	.equ PWL_K10H_SCENE_EMMA2, LOCALID_PW_SHADOW_K10H_SCENE_EMMA2
	.equ PWL_K10H_VESPER, LOCALID_PW_SHADOW_K10H_VESPER
	.equ PWL_K10H_WES_IN, LOCALID_PW_SHADOW_K10H_WES_IN
	.equ PWL_K10TF_ESPEON, LOCALID_PW_SHADOW_K10TF_ESPEON
	.equ PWL_K10TF_MICHAEL, LOCALID_PW_SHADOW_K10TF_MICHAEL
	.equ PWL_K10TF_R101, LOCALID_PW_SHADOW_K10TF_R101
	.equ PWL_K10TF_R102, LOCALID_PW_SHADOW_K10TF_R102
	.equ PWL_K10TF_R103, LOCALID_PW_SHADOW_K10TF_R103
	.equ PWL_K10TF_R104, LOCALID_PW_SHADOW_K10TF_R104
	.equ PWL_K10TF_SCENE_EMMA, LOCALID_PW_SHADOW_K10TF_SCENE_EMMA
	.equ PWL_K10TF_UMBREON, LOCALID_PW_SHADOW_K10TF_UMBREON
	.equ PWL_K10TF_WES, LOCALID_PW_SHADOW_K10TF_WES
	.equ PWL_K10TH_ESPEON, LOCALID_PW_SHADOW_K10TH_ESPEON
	.equ PWL_K10TH_MICHAEL, LOCALID_PW_SHADOW_K10TH_MICHAEL
	.equ PWL_K10TH_R101, LOCALID_PW_SHADOW_K10TH_R101
	.equ PWL_K10TH_R102, LOCALID_PW_SHADOW_K10TH_R102
	.equ PWL_K10TH_R103, LOCALID_PW_SHADOW_K10TH_R103
	.equ PWL_K10TH_R104, LOCALID_PW_SHADOW_K10TH_R104
	.equ PWL_K10TH_SCENE_EMMA, LOCALID_PW_SHADOW_K10TH_SCENE_EMMA
	.equ PWL_K10TH_UMBREON, LOCALID_PW_SHADOW_K10TH_UMBREON
	.equ PWL_K10TH_WES, LOCALID_PW_SHADOW_K10TH_WES
	.equ PWL_K7F_EMMA, LOCALID_PW_SHADOW_K7F_EMMA
	.equ PWL_K7F_MON1, LOCALID_PW_SHADOW_K7F_MON1
	.equ PWL_K7F_MON2, LOCALID_PW_SHADOW_K7F_MON2
	.equ PWL_K7F_MON3, LOCALID_PW_SHADOW_K7F_MON3
	.equ PWL_K7F_NINJA, LOCALID_PW_SHADOW_K7F_NINJA
	.equ PWL_K7F_R71, LOCALID_PW_SHADOW_K7F_R71
	.equ PWL_K7F_R72, LOCALID_PW_SHADOW_K7F_R72
	.equ PWL_K7F_R73, LOCALID_PW_SHADOW_K7F_R73
	.equ PWL_K7F_R74, LOCALID_PW_SHADOW_K7F_R74
	.equ PWL_K7F_R75, LOCALID_PW_SHADOW_K7F_R75
	.equ PWL_K7F_SCENE_EMMA, LOCALID_PW_SHADOW_K7F_SCENE_EMMA
	.equ PWL_K7H_EMMA, LOCALID_PW_SHADOW_K7H_EMMA
	.equ PWL_K7H_MON1, LOCALID_PW_SHADOW_K7H_MON1
	.equ PWL_K7H_MON2, LOCALID_PW_SHADOW_K7H_MON2
	.equ PWL_K7H_MON3, LOCALID_PW_SHADOW_K7H_MON3
	.equ PWL_K7H_NINJA, LOCALID_PW_SHADOW_K7H_NINJA
	.equ PWL_K7H_R71, LOCALID_PW_SHADOW_K7H_R71
	.equ PWL_K7H_R72, LOCALID_PW_SHADOW_K7H_R72
	.equ PWL_K7H_R73, LOCALID_PW_SHADOW_K7H_R73
	.equ PWL_K7H_R74, LOCALID_PW_SHADOW_K7H_R74
	.equ PWL_K7H_R75, LOCALID_PW_SHADOW_K7H_R75
	.equ PWL_K7H_SCENE_EMMA, LOCALID_PW_SHADOW_K7H_SCENE_EMMA
	.equ PWL_K9L_BLAINE, LOCALID_PW_SHADOW_K9L_BLAINE
	.equ PWL_K9L_R94, LOCALID_PW_SHADOW_K9L_R94
	.equ PWL_K9L_SCENE_EMMA, LOCALID_PW_SHADOW_K9L_SCENE_EMMA
	.equ PWL_K9L_SCI, LOCALID_PW_SHADOW_K9L_SCI
	.equ PWL_K9R_BLAINE, LOCALID_PW_SHADOW_K9R_BLAINE
	.equ PWL_K9R_R94, LOCALID_PW_SHADOW_K9R_R94
	.equ PWL_K9R_SCENE_EMMA, LOCALID_PW_SHADOW_K9R_SCENE_EMMA
	.equ PWL_K9R_SCI, LOCALID_PW_SHADOW_K9R_SCI


@ the camp: one script per era (each zone's objects have their own ids)
.macro pw_k7_camp e, ninja, partner, says, fight, bye, ninjagfx
	.global PW_Shadow_EventScript_K7Camp\e
PW_Shadow_EventScript_K7Camp\e\():
	lockall
	special PW_ShadowBufferStrings
	@ the trail first: all three poachers on it beaten
	goto_if_not_defeated TRAINER_PW_SHADOW_K7_R71, PW_Shadow_EventScript_K7Trail\e
	goto_if_not_defeated TRAINER_PW_SHADOW_K7_R72, PW_Shadow_EventScript_K7Trail\e
	goto_if_not_defeated TRAINER_PW_SHADOW_K7_R73, PW_Shadow_EventScript_K7Trail\e
	setvar VAR_0x8004, PWL_K7\e\()_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	applymovement PWL_K7\e\()_R74, Common_Movement_FacePlayer
	applymovement PWL_K7\e\()_R75, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK7_Camp, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K7\e\()_R75, Common_Movement_FacePlayer
	waitmovement 0
	@ a puff of smoke beside the player: the ninja is just there
	setvar VAR_0x8004, PWL_K7\e\()_NINJA
	special PW_ShadowPlaceBeside
	playse SE_M_EXPLOSION
	fadescreenspeed FADE_TO_WHITE, 0
	addobject PWL_K7\e\()_NINJA
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement PWL_K7\e\()_NINJA, Common_Movement_FaceUp
	waitmovement 0
	msgbox \says, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K7\e\()_SCENE_EMMA, PW_Shadow_Movement_DoubleExcl
	waitmovement 0
	msgbox PW_Text_ShadowK7_WhereFrom, MSGBOX_DEFAULT
	closemessage
	msgbox \fight, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_ShadowK7_R74_Intro, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K7Battle\e\():
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K7Multi\e
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K7Battle\e
PW_Shadow_EventScript_K7Multi\e\():
	multi_2_vs_2 TRAINER_PW_SHADOW_K7_R74, PW_Text_ShadowK7_R74_Defeat, TRAINER_PW_SHADOW_K7_R75, PW_Text_ShadowK7_R75_Defeat, \partner
	switch VAR_RESULT
	case 1, PW_Shadow_EventScript_K7Won\e
	goto PW_Shadow_EventScript_LostMulti
PW_Shadow_EventScript_K7Won\e\():
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K7_CAMP
	@ the poachers bolt
	applymovement PWL_K7\e\()_R74, PW_Shadow_Movement_K7Flee
	applymovement PWL_K7\e\()_R75, PW_Shadow_Movement_K7Flee
	waitmovement 0
	removeobject PWL_K7\e\()_R74
	removeobject PWL_K7\e\()_R75
	@ the cages: their Pokémon run back into the grass
	playse SE_DOOR
	msgbox PW_Text_ShadowK7_Cages, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_TAUROS, CRY_MODE_NORMAL
	applymovement PWL_K7\e\()_MON1, PW_Shadow_Movement_K7MonRun
	applymovement PWL_K7\e\()_MON2, PW_Shadow_Movement_K7MonRun
	applymovement PWL_K7\e\()_MON3, PW_Shadow_Movement_K7MonRun
	waitmovement 0
	removeobject PWL_K7\e\()_MON1
	removeobject PWL_K7\e\()_MON2
	removeobject PWL_K7\e\()_MON3
	applymovement PWL_K7\e\()_NINJA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox \bye, MSGBOX_DEFAULT
	closemessage
	@ smoke again: gone
	playse SE_M_EXPLOSION
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject PWL_K7\e\()_NINJA
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement PWL_K7\e\()_SCENE_EMMA, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement PWL_K7\e\()_SCENE_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK7_End, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K7\e\()_SCENE_EMMA, PW_Shadow_Movement_Down4
	waitmovement 0
	removeobject PWL_K7\e\()_SCENE_EMMA
	setvar VAR_0x8004, SHADOW_K7
	call PW_Shadow_EventScript_Finish
	releaseall
	end
@ not yet: the trail leads elsewhere first
PW_Shadow_EventScript_K7Trail\e\():
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK7_Tracks, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkDown
	waitmovement 0
	releaseall
	end
.endm

	pw_k7_camp F, KOGA, PARTNER_PW_SHADOW_KOGA, PW_Text_ShadowK7_Koga, PW_Text_ShadowK7_KogaFight, PW_Text_ShadowK7_KogaBye
	pw_k7_camp H, JANINE, PARTNER_PW_SHADOW_JANINE, PW_Text_ShadowK7_Janine, PW_Text_ShadowK7_JanineFight, PW_Text_ShadowK7_JanineBye

PW_Shadow_Movement_K7Flee:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end
PW_Shadow_Movement_K7MonRun:
	jump_in_place_up
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

@ =============================================================================================
@ Mission 8: Saffron City (FireRed era: "Inside Job" at Silph Co.; later Kanto: "Last Stop" at the Magnet Train station)

PW_Shadow_EventScript_K8EmmaFR::
	setvar VAR_0x8004, SHADOW_K8
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K8_EMMA_FR
	goto PW_Shadow_EventScript_Meet
PW_Shadow_EventScript_K8EmmaHG::
	setvar VAR_0x8004, SHADOW_K8
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K8_EMMA_HG
	goto PW_Shadow_EventScript_Meet

@ 11F: the president (hooked into his own script while the mission's on)
PW_Shadow_EventScript_K8President::
	special PW_ShadowBufferStrings
	goto_if_set FLAG_SHADOW_K8_PRESIDENT, PW_Shadow_EventScript_K8PresAgain
	msgbox PW_Text_ShadowK8_President, MSGBOX_DEFAULT
	setflag FLAG_SHADOW_K8_PRESIDENT
	release
	end
PW_Shadow_EventScript_K8PresAgain:
	msgbox PW_Text_ShadowK8_PresAgain, MSGBOX_DEFAULT
	release
	end

@ 7F: the three new hires; once all three have talked, who's lying?
PW_Shadow_EventScript_K8SciA::
	lock
	faceplayer
	msgbox PW_Text_ShadowK8_SciA, MSGBOX_DEFAULT
	setflag FLAG_SHADOW_K8_SCI_A
	goto PW_Shadow_EventScript_K8Heard
PW_Shadow_EventScript_K8SciB::
	lock
	faceplayer
	msgbox PW_Text_ShadowK8_SciB, MSGBOX_DEFAULT
	setflag FLAG_SHADOW_K8_SCI_B
	goto PW_Shadow_EventScript_K8Heard
PW_Shadow_EventScript_K8SciC::
	lock
	faceplayer
	msgbox PW_Text_ShadowK8_SciC, MSGBOX_DEFAULT
	setflag FLAG_SHADOW_K8_SCI_C
	goto PW_Shadow_EventScript_K8Heard
PW_Shadow_EventScript_K8Heard:
	closemessage
	goto_if_unset FLAG_SHADOW_K8_SCI_A, PW_Shadow_EventScript_K8NotAll
	goto_if_unset FLAG_SHADOW_K8_SCI_B, PW_Shadow_EventScript_K8NotAll
	goto_if_unset FLAG_SHADOW_K8_SCI_C, PW_Shadow_EventScript_K8NotAll
	special PW_ShadowBufferStrings
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	applymovement OBJ_EVENT_ID_NPC_FOLLOWER, Common_Movement_ExclamationMark
	waitmovement 0
	message PW_Text_ShadowK8_Hmm
	waitmessage
PW_Shadow_EventScript_K8Pick:
	dynmultichoice 18, 2, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ShadowK8_PickA, PW_Text_ShadowK8_PickB, PW_Text_ShadowK8_PickC
	closemessage
	goto_if_eq VAR_RESULT, 1, PW_Shadow_EventScript_K8Unmask
	playse SE_FAILURE
	msgbox PW_Text_ShadowK8_Wrong, MSGBOX_DEFAULT
	message PW_Text_ShadowK8_Again
	waitmessage
	goto PW_Shadow_EventScript_K8Pick
PW_Shadow_EventScript_K8NotAll:
	release
	end

PW_Shadow_EventScript_K8Unmask:
	lockall
	applymovement LOCALID_PW_SHADOW_K8_SCI_B, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK8_Caught, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K8_SCI_B, Common_Movement_ExclamationMark
	waitmovement 0
	@ B throws off the lab coat; then C stands up too
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_SHADOW_K8_SCI_B
	addobject LOCALID_PW_SHADOW_K8_R81
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_SHADOW_K8_SCI_C, Common_Movement_ExclamationMark
	waitmovement 0
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_SHADOW_K8_SCI_C
	addobject LOCALID_PW_SHADOW_K8_R82
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_SHADOW_K8_R81, Common_Movement_FacePlayer
	waitmovement 0
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK8_TwoOfUs, MSGBOX_DEFAULT
	closemessage
	pw_shadow_battle TRAINER_PW_SHADOW_K8_R81, PW_Text_ShadowK8_R81_Intro, PW_Text_ShadowK8_R81_Defeat, PW_Shadow_EventScript_K8SilphWon
	goto PW_Shadow_EventScript_K8SilphWon
PW_Shadow_EventScript_K8SilphWon:
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K8_CAUGHT
	@ fade: Emma has both of them by the collar; the president has come down
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, LOCALID_PW_SHADOW_K8_SCENE_EMMA
	special PW_ShadowEmmaToScene
	destroyfollowernpc
	addobject LOCALID_PW_SHADOW_K8_SCENE_EMMA
	special PW_ShadowSceneFace
	addobject LOCALID_PW_SHADOW_K8_PRESIDENT
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_PW_SHADOW_K8_SCENE_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_ShadowK8_GotDisk
	waitmessage
	waitfanfare
	waitbuttonpress
	msgbox PW_Text_ShadowK8_Disk, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K8_R81, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK8_End, MSGBOX_DEFAULT
	closemessage
	@ Emma marches the two of them out
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_SHADOW_K8_R81
	removeobject LOCALID_PW_SHADOW_K8_R82
	removeobject LOCALID_PW_SHADOW_K8_SCENE_EMMA
	removeobject LOCALID_PW_SHADOW_K8_PRESIDENT
	fadescreen FADE_FROM_BLACK
	setvar VAR_0x8004, SHADOW_K8
	call PW_Shadow_EventScript_Finish
	releaseall
	end

PW_Text_ShadowK8_PickA:
	.string "Scientist A$"
PW_Text_ShadowK8_PickB:
	.string "Scientist B$"
PW_Text_ShadowK8_PickC:
	.string "Scientist C$"

@ later Kanto: the station's freight crates
PW_Shadow_EventScript_K8Platform::
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, LOCALID_PW_SHADOW_K8_SCENE_EMMA_HG
	call PW_Shadow_EventScript_EmmaIn
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_SHADOW_K8_SCENE_EMMA_HG, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK8_Crates, MSGBOX_DEFAULT
	closemessage
	@ a crate growls
	playmoncry SPECIES_ELECTIVIRE, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_SHADOW_K8_CRATE2, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	waitmoncry
	applymovement LOCALID_PW_SHADOW_K8_H81, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	pw_shadow_battle TRAINER_PW_SHADOW_K8_H81, PW_Text_ShadowK8_Dolls, PW_Text_ShadowK8_H81_Defeat, PW_Shadow_EventScript_K8StationWon
	goto PW_Shadow_EventScript_K8StationWon
PW_Shadow_EventScript_K8StationWon:
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K8_CAUGHT
	@ the crates open: Pokémon hop out
	playse SE_DOOR
	msgbox PW_Text_ShadowK8_Opened, MSGBOX_DEFAULT
	closemessage
	removeobject LOCALID_PW_SHADOW_K8_CRATE1
	removeobject LOCALID_PW_SHADOW_K8_CRATE2
	addobject LOCALID_PW_SHADOW_K8_MON1
	addobject LOCALID_PW_SHADOW_K8_MON2
	playmoncry SPECIES_MAGNEMITE, CRY_MODE_NORMAL
	applymovement LOCALID_PW_SHADOW_K8_MON1, PW_Shadow_Movement_JumpInPlace
	applymovement LOCALID_PW_SHADOW_K8_MON2, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K8_MON1, PW_Shadow_Movement_Heart
	waitmovement 0
	@ the station worker comes over
	addobject LOCALID_PW_SHADOW_K8_WORKER
	applymovement LOCALID_PW_SHADOW_K8_WORKER, PW_Shadow_Movement_K8Worker
	waitmovement 0
	msgbox PW_Text_ShadowK8_Worker, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_K8_H81, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK8_End, MSGBOX_DEFAULT
	closemessage
	@ Emma walks the grunt away
	applymovement LOCALID_PW_SHADOW_K8_SCENE_EMMA_HG, PW_Shadow_Movement_Down4
	applymovement LOCALID_PW_SHADOW_K8_H81, PW_Shadow_Movement_K8Marched
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K8_SCENE_EMMA_HG
	removeobject LOCALID_PW_SHADOW_K8_H81
	removeobject LOCALID_PW_SHADOW_K8_H82
	setvar VAR_0x8004, SHADOW_K8
	call PW_Shadow_EventScript_Finish
	releaseall
	end
PW_Shadow_Movement_K8Worker:
	walk_left
	walk_left
	walk_down
	step_end
PW_Shadow_Movement_K8Marched:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ =============================================================================================
@ Mission 9: Cinnabar Island, "Fossil Fuel" (FireRed era: the Pokémon Lab; later Kanto: the volcanic ruins)

PW_Shadow_EventScript_K9EmmaFR::
	setvar VAR_0x8004, SHADOW_K9
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K9_EMMA_FR
	goto PW_Shadow_EventScript_Meet
PW_Shadow_EventScript_K9EmmaHG::
	setvar VAR_0x8004, SHADOW_K9
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K9_EMMA_HG
	goto PW_Shadow_EventScript_Meet

@ right after Emma joins: Blaine walks up (run from PW_ShadowFrameScript)
PW_Shadow_EventScript_K9BlaineFR::
	lockall
	special PW_ShadowBufferStrings
	addobject LOCALID_PW_SHADOW_K9_BLAINE_FR
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_FR, PW_Shadow_Movement_K9BlaineUp
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_FR, Common_Movement_FacePlayer
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK9_BlaineFR, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SHADOW_K9_BLAINE
	@ he heads into the lab ahead of you
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_FR, PW_Shadow_Movement_K9BlaineToLab
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K9_BLAINE_FR
	playse SE_DOOR
	releaseall
	end
PW_Shadow_EventScript_K9BlaineHG::
	lockall
	special PW_ShadowBufferStrings
	addobject LOCALID_PW_SHADOW_K9_BLAINE_HG
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_HG, PW_Shadow_Movement_K9BlaineUp
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_HG, Common_Movement_FacePlayer
	applymovement LOCALID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK9_BlaineHG, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SHADOW_K9_BLAINE
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_HG, Common_Movement_ExclamationMark
	waitmovement 0
	@ he storms off up the cleared path
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_HG, PW_Shadow_Movement_K9BlaineOff
	waitmovement 0
	removeobject LOCALID_PW_SHADOW_K9_BLAINE_HG
	releaseall
	end
PW_Shadow_Movement_K9BlaineUp:
	walk_up
	walk_up
	step_end
PW_Shadow_Movement_K9BlaineToLab:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	step_end
PW_Shadow_Movement_K9BlaineOff:
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

@ FireRed era: the testing room's door is locked with Blaine's quiz system (one panel per question; a wrong
@ answer brings a guard out from behind it)
PW_Shadow_EventScript_K9Quiz::
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	goto_if_set FLAG_SHADOW_K9_Q1, PW_Shadow_EventScript_K9Q2
	message PW_Text_ShadowK9_Q1
	waitmessage
	dynmultichoice 16, 2, FALSE, 2, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ShadowK9_Helix, PW_Text_ShadowK9_Dome
	closemessage
	setflag FLAG_SHADOW_K9_Q1
	goto_if_eq VAR_RESULT, 0, PW_Shadow_EventScript_K9Right1
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R91
	call PW_Shadow_EventScript_K9Guard
	pw_shadow_battle TRAINER_PW_SHADOW_K9_R91, PW_Text_ShadowK9_R91_Intro, PW_Text_ShadowK9_R91_Defeat, PW_Shadow_EventScript_K9Beat1
	goto PW_Shadow_EventScript_K9Beat1
PW_Shadow_EventScript_K9Beat1:
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R91
	call PW_Shadow_EventScript_K9GuardOff
	goto PW_Shadow_EventScript_K9Quiz
PW_Shadow_EventScript_K9Right1:
	call PW_Shadow_EventScript_K9Ding
	goto PW_Shadow_EventScript_K9Quiz

PW_Shadow_EventScript_K9Q2:
	goto_if_set FLAG_SHADOW_K9_Q2, PW_Shadow_EventScript_K9Q3
	message PW_Text_ShadowK9_Q2
	waitmessage
	dynmultichoice 16, 2, FALSE, 2, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ShadowK9_RockFlying, PW_Text_ShadowK9_RockDragon
	closemessage
	setflag FLAG_SHADOW_K9_Q2
	goto_if_eq VAR_RESULT, 0, PW_Shadow_EventScript_K9Right2
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R92
	call PW_Shadow_EventScript_K9Guard
	pw_shadow_battle TRAINER_PW_SHADOW_K9_R92, PW_Text_ShadowK9_R92_Intro, PW_Text_ShadowK9_R92_Defeat, PW_Shadow_EventScript_K9Beat2
	goto PW_Shadow_EventScript_K9Beat2
PW_Shadow_EventScript_K9Beat2:
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R92
	call PW_Shadow_EventScript_K9GuardOff
	goto PW_Shadow_EventScript_K9Quiz
PW_Shadow_EventScript_K9Right2:
	call PW_Shadow_EventScript_K9Ding
	goto PW_Shadow_EventScript_K9Quiz

PW_Shadow_EventScript_K9Q3:
	message PW_Text_ShadowK9_Q3
	waitmessage
	dynmultichoice 16, 2, FALSE, 2, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ShadowK9_True, PW_Text_ShadowK9_False
	closemessage
	setflag FLAG_SHADOW_K9_Q3
	goto_if_eq VAR_RESULT, 0, PW_Shadow_EventScript_K9Right3
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R93
	call PW_Shadow_EventScript_K9Guard
	pw_shadow_battle TRAINER_PW_SHADOW_K9_R93, PW_Text_ShadowK9_R93_Intro, PW_Text_ShadowK9_R93_Defeat, PW_Shadow_EventScript_K9Beat3
	goto PW_Shadow_EventScript_K9Beat3
PW_Shadow_EventScript_K9Beat3:
	setvar VAR_0x8009, LOCALID_PW_SHADOW_K9_R93
	call PW_Shadow_EventScript_K9GuardOff
	goto PW_Shadow_EventScript_K9Opened
PW_Shadow_EventScript_K9Right3:
	call PW_Shadow_EventScript_K9Ding
PW_Shadow_EventScript_K9Opened:
	lockall
	special PW_ShadowBufferStrings
	applymovement LOCALID_PW_SHADOW_K9_BLAINE_IN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK9_BlaineQ3, MSGBOX_DEFAULT
	closemessage
	playse SE_DOOR
	releaseall
	end

PW_Shadow_EventScript_K9Ding:
	playse SE_PIN
	msgbox PW_Text_ShadowK9_Right, MSGBOX_DEFAULT
	closemessage
	return
@ VAR_0x8009 = the guard: out from the door in a flash, beside the player
PW_Shadow_EventScript_K9Guard:
	playse SE_FAILURE
	waitse
	copyvar VAR_0x8004, VAR_0x8009
	special PW_ShadowPlaceBeside
	addobject VAR_0x8009
	copyvar VAR_0x8004, VAR_0x8009
	special PW_ScenePopOut
	waitstate
	applymovement VAR_0x8009, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK9_WrongQ, MSGBOX_DEFAULT
	closemessage
	return
PW_Shadow_EventScript_K9GuardOff:
	lockall
	fadescreenspeed FADE_TO_BLACK, 0
	removeobject VAR_0x8009
	fadescreenspeed FADE_FROM_BLACK, 0
	return

PW_Text_ShadowK9_Helix:
	.string "Helix Fossil$"
PW_Text_ShadowK9_Dome:
	.string "Dome Fossil$"
PW_Text_ShadowK9_RockFlying:
	.string "Rock and Flying$"
PW_Text_ShadowK9_RockDragon:
	.string "Rock and Dragon$"
PW_Text_ShadowK9_True:
	.string "True$"
PW_Text_ShadowK9_False:
	.string "False$"

@ the fossil machine: the scientist from Icefall Cave and a guard; a double battle beside Blaine
.macro pw_k9_dig e
	.global PW_Shadow_EventScript_K9Dig\e
PW_Shadow_EventScript_K9Dig\e\():
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, PWL_K9\e\()_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	@ Blaine catches up, beside the player
	setvar VAR_0x8004, PWL_K9\e\()_BLAINE
	special PW_ShadowPlaceBeside
	addobject PWL_K9\e\()_BLAINE
	applymovement PWL_K9\e\()_BLAINE, Common_Movement_FaceUp
	applymovement PWL_K9\e\()_SCI, Common_Movement_FacePlayer
	waitmovement 0
	applymovement PWL_K9\e\()_SCI, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowK9_Persistent, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K9\e\()_BLAINE, PW_Shadow_Movement_Anger
	waitmovement 0
	msgbox PW_Text_ShadowK9_Sci_Intro, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K9Battle\e\():
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K9Multi\e
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K9Battle\e
PW_Shadow_EventScript_K9Multi\e\():
	multi_2_vs_2 TRAINER_PW_SHADOW_K9_SCIENTIST, PW_Text_ShadowK9_Sci_Defeat, TRAINER_PW_SHADOW_K9_R94, PW_Text_ShadowK9_R94_Defeat, PARTNER_PW_SHADOW_BLAINE
	switch VAR_RESULT
	case 1, PW_Shadow_EventScript_K9Won\e
	goto PW_Shadow_EventScript_LostMulti
PW_Shadow_EventScript_K9Won\e\():
	special PW_ShadowBufferStrings
	@ the scientist bolts, dropping something; his guard after him
	applymovement PWL_K9\e\()_SCI, Common_Movement_ExclamationMark
	waitmovement 0
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject PWL_K9\e\()_SCI
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement PWL_K9\e\()_R94, PW_Shadow_Movement_K7Flee
	waitmovement 0
	removeobject PWL_K9\e\()_R94
	playse SE_SELECT
	msgbox PW_Text_ShadowK9_Notebook, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K9\e\()_SCENE_EMMA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK9_Read, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K9\e\()_SCENE_EMMA, Common_Movement_ExclamationMark
	applymovement PWL_K9\e\()_BLAINE, PW_Shadow_Movement_Anger
	waitmovement 0
	playse SE_PIN
	msgbox PW_Text_ShadowK9_Oak, MSGBOX_DEFAULT
	closemessage
	@ Emma runs for it, Blaine right behind her
	applymovement PWL_K9\e\()_SCENE_EMMA, PW_Shadow_Movement_K9Run
	applymovement PWL_K9\e\()_BLAINE, PW_Shadow_Movement_K9Run
	waitmovement 0
	removeobject PWL_K9\e\()_SCENE_EMMA
	removeobject PWL_K9\e\()_BLAINE
	setvar VAR_0x8004, SHADOW_K9
	call PW_Shadow_EventScript_Finish
	releaseall
	end
.endm

	pw_k9_dig L
	pw_k9_dig R

PW_Shadow_Movement_K9Run:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

@ later Kanto: the dig path's three guards (no quiz: always battled)
PW_Shadow_EventScript_K9H91::
	trainerbattle_single TRAINER_PW_SHADOW_K9_R91, PW_Text_ShadowK9_R91_Intro, PW_Text_ShadowK9_R91_Defeat
	msgbox PW_Text_ShadowK9_R91_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K9H92::
	trainerbattle_single TRAINER_PW_SHADOW_K9_R92, PW_Text_ShadowK9_R92_Intro, PW_Text_ShadowK9_R92_Defeat
	msgbox PW_Text_ShadowK9_R92_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K9H93::
	trainerbattle_single TRAINER_PW_SHADOW_K9_R93, PW_Text_ShadowK9_R93_Intro, PW_Text_ShadowK9_R93_Defeat
	msgbox PW_Text_ShadowK9_R93_After, MSGBOX_AUTOCLOSE
	end

@ =============================================================================================
@ Mission 10: Pallet Town, "The Admin" (Kanto's boss). Both eras use Pallet Town and Oak's Lab; each era's maps
@ have their own objects, so the town and lab scenes are written once as macros and made for each.

PW_Shadow_EventScript_K10EmmaFR::
	setvar VAR_0x8004, SHADOW_K10
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K10_EMMA_FR
	goto PW_Shadow_EventScript_Meet
PW_Shadow_EventScript_K10EmmaHG::
	setvar VAR_0x8004, SHADOW_K10
	setvar VAR_0x8008, LOCALID_PW_SHADOW_K10_EMMA_HG
	goto PW_Shadow_EventScript_Meet

@ the town's two lookouts
PW_Shadow_EventScript_K10R101::
	trainerbattle_single TRAINER_PW_SHADOW_K10_R101, PW_Text_ShadowK10_R101_Intro, PW_Text_ShadowK10_R101_Defeat
	msgbox PW_Text_ShadowK10_R101_After, MSGBOX_AUTOCLOSE
	end
PW_Shadow_EventScript_K10R102::
	trainerbattle_single TRAINER_PW_SHADOW_K10_R102, PW_Text_ShadowK10_R102_Intro, PW_Text_ShadowK10_R102_Defeat
	msgbox PW_Text_ShadowK10_R102_After, MSGBOX_AUTOCLOSE
	end

@ Mom, at home during the mission (hooked into her script)
PW_Shadow_EventScript_K10Mom::
	msgbox PW_Text_ShadowK10_Mom, MSGBOX_DEFAULT
	release
	end

@ the choose-three-then-battle loop for a 2-on-2 with a partner: \lbl names it
.macro pw_k10_multi lbl, t1, d1, t2, d2, partner, won
PW_Shadow_EventScript_\lbl\():
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_\lbl\()Go
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_\lbl
PW_Shadow_EventScript_\lbl\()Go:
	multi_2_vs_2 \t1, \d1, \t2, \d2, \partner
	switch VAR_RESULT
	case 1, \won
	goto PW_Shadow_EventScript_LostMulti
.endm

@ ---- outside the lab's fence: {WES} backed up against it, two grunts on him
.macro pw_k10_fence e
	.global PW_Shadow_EventScript_K10Fence\e
PW_Shadow_EventScript_K10Fence\e\():
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_0x8004, PWL_K10\e\()_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	specialvar VAR_0x8009, PW_ShadowIsPlayerWes
	setvar VAR_0x800A, PWL_K10\e\()_WES
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10UseMichael\e
	applymovement PWL_K10\e\()_R103, Common_Movement_ExclamationMark
	applymovement VAR_0x800A, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10FenceMichael\e
	msgbox PW_Text_ShadowK10_WesLate, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_ShadowK10_R103_Intro, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K10FenceWes\e
PW_Shadow_EventScript_K10FenceMichael\e\():
	msgbox PW_Text_ShadowK10_MichaelLate, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_ShadowK10_R103_Intro, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K10FenceMichaelGo\e
PW_Shadow_EventScript_K10UseMichael\e\():
	setvar VAR_0x800A, PWL_K10\e\()_MICHAEL
	return
	pw_k10_multi K10FenceWes\e, TRAINER_PW_SHADOW_K10_R103, PW_Text_ShadowK10_R103_Defeat, TRAINER_PW_SHADOW_K10_R104, PW_Text_ShadowK10_R104_Defeat, PARTNER_PW_SHADOW_WES, PW_Shadow_EventScript_K10FenceWon\e
	pw_k10_multi K10FenceMichaelGo\e, TRAINER_PW_SHADOW_K10_R103, PW_Text_ShadowK10_R103_Defeat, TRAINER_PW_SHADOW_K10_R104, PW_Text_ShadowK10_R104_Defeat, PARTNER_PW_SHADOW_MICHAEL, PW_Shadow_EventScript_K10FenceWon\e
PW_Shadow_EventScript_K10FenceWon\e\():
	lockall
	special PW_ShadowBufferStrings
	setflag FLAG_SHADOW_K10_WES
	@ the grunts run into the trees
	applymovement PWL_K10\e\()_R103, PW_Shadow_Movement_K10Trees
	applymovement PWL_K10\e\()_R104, PW_Shadow_Movement_K10Trees
	waitmovement 0
	removeobject PWL_K10\e\()_R103
	removeobject PWL_K10\e\()_R104
	specialvar VAR_0x8009, PW_ShadowIsPlayerWes
	setvar VAR_0x800A, PWL_K10\e\()_WES
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10UseMichael\e
	applymovement VAR_0x800A, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10BackMichael\e
	msgbox PW_Text_ShadowK10_WesBack, MSGBOX_DEFAULT
	closemessage
	@ Umbreon and Espeon go back in their balls; he runs round the side of the lab
	playse SE_BALL_OPEN
	removeobject PWL_K10\e\()_UMBREON
	removeobject PWL_K10\e\()_ESPEON
	goto PW_Shadow_EventScript_K10Round\e
PW_Shadow_EventScript_K10BackMichael\e\():
	msgbox PW_Text_ShadowK10_MichaelBack, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K10Round\e\():
	applymovement VAR_0x800A, PW_Shadow_Movement_K10RoundLab
	waitmovement 0
	removeobject VAR_0x800A
	@ Emma: right behind you
	setvar VAR_0x8004, PWL_K10\e\()_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaOut
	releaseall
	end
.endm

@ ---- inside the lab
.macro pw_k10_lab e, labmap, lx, ly
@ stepping in: two grunts at the bottom of the room; Emma takes them with you
	.global PW_Shadow_EventScript_K10Lab\e
PW_Shadow_EventScript_K10Lab\e\():
	lockall
	special PW_ShadowBufferStrings
	goto_if_set FLAG_SHADOW_K10_EMMA, PW_Shadow_EventScript_K10EmmaWon\e
	setvar VAR_0x8004, PWL_K10\e\()_SCENE_EMMA
	call PW_Shadow_EventScript_EmmaIn
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement PWL_K10\e\()_R105, Common_Movement_ExclamationMark
	applymovement PWL_K10\e\()_R106, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement PWL_K10\e\()_SCENE_EMMA, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_ShadowK10_EmmaTurn, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_ShadowK10_R105_Intro, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K10Emma\e
	pw_k10_multi K10Emma\e, TRAINER_PW_SHADOW_K10_R105, PW_Text_ShadowK10_R105_Defeat, TRAINER_PW_SHADOW_K10_R106, PW_Text_ShadowK10_R106_Defeat, PARTNER_PW_SHADOW_EMMA, PW_Shadow_EventScript_K10EmmaWon\e
PW_Shadow_EventScript_K10EmmaWon\e\():
	setflag FLAG_SHADOW_K10_EMMA
	@ the grunts fall back behind the Admin; the room resets around its far end (the next scene plays on arrival)
	destroyfollowernpc
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_K10_ADMIN
	warpsilent \labmap, \lx, \ly
	waitstate
	end

@ the far end of the room: the lights come up on Vesper, one hand on the professor's shoulder
	.global PW_Shadow_EventScript_K10Admin\e
PW_Shadow_EventScript_K10Admin\e\():
	lockall
	special PW_ShadowBufferStrings
	setvar VAR_PW_SHADOW_STEP, SHADOW_STEP_JOINED
	fadescreenspeed FADE_TO_BLACK, 0
	addobject PWL_K10\e\()_SCENE_EMMA2
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	applymovement PWL_K10\e\()_SCENE_EMMA2, Common_Movement_FaceUp
	waitmovement 0
	delay 30
	playse SE_SWITCH
	fadescreenspeed FADE_FROM_BLACK, 4
	delay 20
	applymovement PWL_K10\e\()_VESPER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK10_Vesper, MSGBOX_DEFAULT
	closemessage
	@ the door bursts open behind them
	playse SE_BANG
	call PW_Shadow_EventScript_Shake
	applymovement PWL_K10\e\()_VESPER, Common_Movement_ExclamationMark
	waitmovement 0
	addobject PWL_K10\e\()_BLUE
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_K10BlueIn\e
	waitmovement 0
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_Anger
	waitmovement 0
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_eq VAR_RESULT, TRUE, PW_Shadow_EventScript_K10BlueHG\e
	msgbox PW_Text_ShadowK10_BlueFR, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K10Together\e
PW_Shadow_EventScript_K10BlueHG\e\():
	msgbox PW_Text_ShadowK10_BlueHG, MSGBOX_DEFAULT
PW_Shadow_EventScript_K10Together\e\():
	closemessage
	applymovement PWL_K10\e\()_BLUE, Common_Movement_FaceLeft
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_ShadowK10_Together, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K10\e\()_BLUE, Common_Movement_FaceUp
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
PW_Shadow_EventScript_K10VesperFight\e\():
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Shadow_EventScript_K10VesperGo\e
	special LoadPlayerParty
	msgbox PW_Text_ShadowK3_Ready, MSGBOX_DEFAULT
	closemessage
	goto PW_Shadow_EventScript_K10VesperFight\e
PW_Shadow_EventScript_K10VesperGo\e\():
	special SavePlayerParty
	callnative PW_ShadowSetVesperBattle
	.4byte PW_Text_ShadowK10_Vesper_Defeat
	multi_do MULTI_BATTLE_2_VS_1
	switch VAR_RESULT
	case 1, PW_Shadow_EventScript_K10Taken\e
	goto PW_Shadow_EventScript_LostMulti

@ the battle is won; Vesper gets away with the professor
PW_Shadow_EventScript_K10Taken\e\():
	lockall
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowK10_Win, MSGBOX_DEFAULT
	closemessage
	@ she raises her hand: Naganadel sweeps in over the grunts and lands behind Oak
	applymovement PWL_K10\e\()_VESPER, Common_Movement_FaceUp
	waitmovement 0
	playmoncry SPECIES_NAGANADEL, CRY_MODE_ENCOUNTER
	addobject PWL_K10\e\()_NAGANADEL
	applymovement PWL_K10\e\()_NAGANADEL, PW_Shadow_Movement_K10Swoop
	waitmovement 0
	waitmoncry
	applymovement PWL_K10\e\()_OAK, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement PWL_K10\e\()_VESPER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_ShadowK10_ForProf, MSGBOX_DEFAULT
	closemessage
	@ it lifts him; the air behind her cracks open
	applymovement PWL_K10\e\()_OAK, PW_Shadow_Movement_JumpInPlace
	waitmovement 0
	playse SE_M_TELEPORT
	call PW_Shadow_EventScript_Shake
	setvar VAR_0x8004, 1
	special PW_ShadowAuraTint
	delay 16
	fadescreen FADE_TO_WHITE
	fadescreen FADE_FROM_WHITE
	msgbox PW_Text_ShadowK10_Hole, MSGBOX_DEFAULT
	closemessage
	@ Blue charges; its tail sweeps him back
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_K10Charge
	waitmovement 0
	playse SE_M_DOUBLE_SLAP
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_K10Knocked
	call PW_Shadow_EventScript_Shake
	waitmovement 0
	msgbox PW_Text_ShadowK10_OakShout, MSGBOX_DEFAULT
	closemessage
	@ through the hole: Vesper, then Naganadel with Oak; it closes
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject PWL_K10\e\()_VESPER
	fadescreenspeed FADE_FROM_WHITE, 0
	playse SE_M_TELEPORT
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject PWL_K10\e\()_NAGANADEL
	removeobject PWL_K10\e\()_OAK
	setflag FLAG_PW_OAK_KIDNAPPED
	fadescreenspeed FADE_FROM_WHITE, 0
	setvar VAR_0x8004, 0
	special PW_ShadowAuraTint
	delay 30
	@ the grunts left behind bolt for the door
	applymovement PWL_K10\e\()_R105B, PW_Shadow_Movement_K10GruntOut\e\()1
	applymovement PWL_K10\e\()_R106B, PW_Shadow_Movement_K10GruntOut\e\()2
	waitmovement 0
	removeobject PWL_K10\e\()_R105B
	removeobject PWL_K10\e\()_R106B
	specialvar VAR_RESULT, PW_ShadowSeenWormhole
	goto_if_ne VAR_RESULT, TRUE, PW_Shadow_EventScript_K10NoHole\e
	applymovement PWL_K10\e\()_SCENE_EMMA2, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK10_SeenOne, MSGBOX_DEFAULT
	closemessage
PW_Shadow_EventScript_K10NoHole\e\():
	@ Blue gets up
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_K10BlueUp
	waitmovement 0
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_Anger
	waitmovement 0
	msgbox PW_Text_ShadowK10_BlueNo, MSGBOX_DEFAULT
	closemessage
	@ his fist on the desk
	applymovement PWL_K10\e\()_BLUE, Common_Movement_FaceUp
	waitmovement 0
	playse SE_BANG
	call PW_Shadow_EventScript_Shake
	applymovement PWL_K10\e\()_SCENE_EMMA2, PW_Shadow_Movement_Ellipsis
	waitmovement 0
	msgbox PW_Text_ShadowK10_Sorry, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K10\e\()_BLUE, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_ShadowK10_Thanks, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K10\e\()_BLUE, PW_Shadow_Movement_K10BlueOut\e
	waitmovement 0
	removeobject PWL_K10\e\()_BLUE
	playse SE_DOOR
	call PW_Shadow_EventScript_Shake
	@ {WES} comes in from the back of the lab
	specialvar VAR_0x8009, PW_ShadowIsPlayerWes
	setvar VAR_0x800A, PWL_K10\e\()_WES_IN
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10LabMichael\e
	addobject VAR_0x800A
	applymovement VAR_0x800A, PW_Shadow_Movement_K10WesIn\e
	waitmovement 0
	applymovement VAR_0x800A, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_K10MichaelGone\e
	msgbox PW_Text_ShadowK10_WesGone, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_K10WesOut\e
PW_Shadow_EventScript_K10MichaelGone\e\():
	msgbox PW_Text_ShadowK10_MichaelGone, MSGBOX_DEFAULT
PW_Shadow_EventScript_K10WesOut\e\():
	closemessage
	applymovement VAR_0x800A, PW_Shadow_Movement_K10WesOut\e
	waitmovement 0
	removeobject VAR_0x800A
	@ Daisy runs in
	playse SE_DOOR
	addobject PWL_K10\e\()_DAISY
	applymovement PWL_K10\e\()_DAISY, PW_Shadow_Movement_K10DaisyIn\e
	waitmovement 0
	applymovement PWL_K10\e\()_DAISY, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowK10_Daisy, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	delay 40
	fadescreen FADE_FROM_BLACK
	msgbox PW_Text_ShadowK10_DaisyAfter, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K10\e\()_SCENE_EMMA2, Common_Movement_FacePlayer
	applymovement LOCALID_PLAYER, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_ShadowK10_End, MSGBOX_DEFAULT
	closemessage
	applymovement PWL_K10\e\()_SCENE_EMMA2, PW_Shadow_Movement_K10EmmaOut\e
	waitmovement 0
	removeobject PWL_K10\e\()_SCENE_EMMA2
	playse SE_EXIT
	setvar VAR_0x8004, SHADOW_K10
	call PW_Shadow_EventScript_Finish
	releaseall
	end
PW_Shadow_EventScript_K10LabMichael\e\():
	setvar VAR_0x800A, PWL_K10\e\()_MICHAEL_IN
	return
.endm

	pw_k10_fence TF
	pw_k10_fence TH
	pw_k10_lab F, MAP_PALLET_TOWN_PROFESSOR_OAKS_LAB, 6, 7
	pw_k10_lab H, MAP_PALLET_TOWN_LAB_HNS, 13, 13

@ ---- movements shared by both eras
PW_Shadow_Movement_K10Trees:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end
PW_Shadow_Movement_K10RoundLab:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end
PW_Shadow_Movement_K10Swoop:
	slide_right
	slide_right
	face_down
	step_end
PW_Shadow_Movement_K10Charge:
	walk_fast_up
	step_end
PW_Shadow_Movement_K10Knocked:
	lock_facing_direction
	walk_fast_down
	walk_fast_down
	unlock_facing_direction
	step_end
PW_Shadow_Movement_K10BlueUp:
	walk_in_place_slow_up
	walk_up
	walk_up
	step_end

@ FireRed's lab (the player at (6,7), Emma at (5,7), Blue in from the door at (6,12) to (7,7))
PW_Shadow_Movement_K10BlueInF:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_up
	step_end
PW_Shadow_Movement_K10BlueOutF:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10GruntOutF1:
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10GruntOutF2:
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10WesInF:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_up
	step_end
PW_Shadow_Movement_K10WesOutF:
	walk_down
	walk_left
	walk_down
	walk_down
	walk_down
	step_end
PW_Shadow_Movement_K10DaisyInF:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end
PW_Shadow_Movement_K10EmmaOutF:
	walk_down
	walk_right
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ Heart & Soul's lab (the player at (13,13), Emma at (12,13), Blue in from the door at (13,20) to (14,13))
PW_Shadow_Movement_K10BlueInH:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_up
	step_end
PW_Shadow_Movement_K10BlueOutH:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10GruntOutH1:
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10GruntOutH2:
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Shadow_Movement_K10WesInH:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_right
	walk_up
	step_end
PW_Shadow_Movement_K10WesOutH:
	walk_down
	walk_left
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end
PW_Shadow_Movement_K10DaisyInH:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end
PW_Shadow_Movement_K10EmmaOutH:
	walk_down
	walk_right
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ =============================================================================================
@ Professor Oak is missing: Daisy keeps his lab running, at his desk (both eras)

PW_Shadow_EventScript_DaisyLab::
	lock
	faceplayer
	special PW_ShadowBufferStrings
	goto_if_set FLAG_SHADOW_DAISY_MET, PW_Shadow_EventScript_DaisyAgain
	setflag FLAG_SHADOW_DAISY_MET
	msgbox PW_Text_ShadowDaisy_First, MSGBOX_YESNO
	goto PW_Shadow_EventScript_DaisyAnswer
PW_Shadow_EventScript_DaisyAgain:
	msgbox PW_Text_ShadowDaisy_Again, MSGBOX_YESNO
PW_Shadow_EventScript_DaisyAnswer:
	goto_if_eq VAR_RESULT, NO, PW_Shadow_EventScript_DaisyNo
	specialvar VAR_0x8009, PW_ShadowDexCounts
	msgbox PW_Text_ShadowDaisy_Count, MSGBOX_DEFAULT
	call_if_eq VAR_0x8009, TRUE, PW_Shadow_EventScript_DaisyComplete
	goto PW_Shadow_EventScript_DaisyLater
PW_Shadow_EventScript_DaisyNo:
	msgbox PW_Text_ShadowDaisy_No, MSGBOX_DEFAULT
PW_Shadow_EventScript_DaisyLater:
	specialvar VAR_RESULT, PW_ShadowIsLaterKanto
	goto_if_ne VAR_RESULT, TRUE, PW_Shadow_EventScript_DaisyDone
	@ later Kanto: Oak's note about Mt. Silver (his badge check), then Daisy's grooming moved here with her
	goto_if_ge VAR_PALLETTOWN_LABSTATE, 2, PW_Shadow_EventScript_DaisyGroom
	msgbox PW_Text_ShadowDaisy_Note, MSGBOX_DEFAULT
	goto_if_ge VAR_NUM_BADGES, 16, PW_Shadow_EventScript_DaisyNote16
	msgbox PW_Text_ShadowDaisy_NoteFew, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_DaisyGroom
PW_Shadow_EventScript_DaisyNote16:
	msgbox PW_Text_ShadowDaisy_Note16, MSGBOX_DEFAULT
	setflag FLAG_INDIGOJUNCTION_HIDE_SILVER_GUARD
	setvar VAR_PALLETTOWN_LABSTATE, 2
PW_Shadow_EventScript_DaisyGroom:
	goto_if_set FLAG_DAILY_DAISY_GROOMED, PW_Shadow_EventScript_DaisyDone
	msgbox PW_Text_ShadowDaisy_Tea, MSGBOX_DEFAULT
	goto PalletTown_House2_Hns_EventScript_DaisyGrooming
PW_Shadow_EventScript_DaisyComplete:
	msgbox PW_Text_ShadowDaisy_Complete, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_DaisyDone:
	closemessage
	release
	end

@ =============================================================================================
@ Professor Oak is missing: his stand-ins everywhere else (the hooks are in each map's scripts.inc)

PW_Shadow_EventScript_OakAide::
	msgbox PW_Text_ShadowOak_Aide, MSGBOX_DEFAULT
	return

@ FireRed's Champion room: the rematch intro, then Blue walks the player to the Hall of Fame himself
PW_Shadow_EventScript_OakChampIntro::
	msgbox PW_Text_ShadowOak_ChampIntro, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakChampWin::
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowOak_ChampWin, MSGBOX_DEFAULT
	closemessage
	playbgm MUS_RG_SLOW_PALLET, 0
	applymovement LOCALID_KANTO_CHAMPIONS_ROOM_RIVAL, PW_Shadow_Movement_ChampBlueExit
	applymovement LOCALID_PLAYER, PokemonLeague_ChampionsRoom_Movement_PlayerExit
	waitmovement 0
	goto PokemonLeague_ChampionsRoom_EventScript_PwToHallOfFame
PW_Shadow_Movement_ChampBlueExit:
	walk_in_place_faster_down
	delay_16
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	delay_8
	set_invisible
	step_end

PW_Shadow_EventScript_OakHallOfFame::
	applymovement LOCALID_PW_SHADOW_HOF_BLUE, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 18
	special PW_ShadowBufferStrings
	msgbox PW_Text_ShadowOak_HallOfFame, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_SHADOW_HOF_BLUE, Common_Movement_WalkInPlaceFasterUp
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	goto PokemonLeague_HallOfFame_EventScript_PwRecord

@ later Kanto: Blue at the Viridian Gym, between searches
PW_Shadow_EventScript_OakGymBefore::
	goto_if_set FLAG_PW_OAK_KIDNAPPED, PW_Shadow_EventScript_OakGymBeforeK
	msgbox ViridianCity_Gym_Hns_Text_LeaderBlue_Before, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakGymBeforeK:
	msgbox PW_Text_ShadowOak_GymBefore, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakGymAfter::
	goto_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_BlueAfter
	goto_if_set FLAG_PW_OAK_KIDNAPPED, PW_Shadow_EventScript_OakGymAfterK
	msgbox ViridianCity_Gym_Hns_Text_LeaderBlue_After, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakGymAfterK:
	msgbox PW_Text_ShadowOak_GymAfter, MSGBOX_DEFAULT
	return

@ Johto: Mr. Pokémon plays Oak's part (Route 30); the rest of the scene is the map's own
PW_Shadow_EventScript_OakMrPokemon::
	msgbox MrPokemonHouse_Text_Intro3_Hns, MSGBOX_DEFAULT
	msgbox PW_Text_ShadowOak_MrPkmnEgg, MSGBOX_DEFAULT
	msgbox MrPokemonHouse_Text_Intro5_Hns, MSGBOX_DEFAULT
	closemessage
	applymovement 2, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 30
	msgbox PW_Text_ShadowOak_MrPkmnChair, MSGBOX_DEFAULT
	closemessage
	applymovement 2, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	delay 20
	applymovement 2, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox PW_Text_ShadowOak_MrPkmnNote, MSGBOX_DEFAULT
	goto_if_set FLAG_SYS_POKEDEX_GET, PW_Shadow_EventScript_OakMrPokemonHaveDex
	playfanfare MUS_OBTAIN_ITEM
	message MrPokemonHouse_Text_GetDex_Hns
	waitfanfare
	goto PW_Shadow_EventScript_OakMrPokemonRadio
PW_Shadow_EventScript_OakMrPokemonHaveDex:
	msgbox PW_Text_ShadowOak_MrPkmnHaveDex, MSGBOX_DEFAULT
PW_Shadow_EventScript_OakMrPokemonRadio:
	msgbox PW_Text_ShadowOak_MrPkmnRadio, MSGBOX_DEFAULT
	closemessage
	goto MrPokemonHouse_EventScript_PwAfterOak_Hns

PW_Shadow_EventScript_OakElmDex::
	goto_if_set FLAG_PW_OAK_KIDNAPPED, PW_Shadow_EventScript_OakElmDexK
	msgbox NewBarkTown_Lab_Hns_Text_ElmAfterTheft4, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakElmDexK:
	msgbox PW_Text_ShadowOak_ElmDex, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakElmTicket::
	goto_if_set FLAG_PW_OAK_KIDNAPPED, PW_Shadow_EventScript_OakElmTicketK
	msgbox NewBarkTown_Lab_Hns_Text_ElmGiveTicket2, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_OakElmTicketK:
	msgbox PW_Text_ShadowOak_ElmTicket, MSGBOX_DEFAULT
	return

@ Johto: one of Oak's aides hands over the National Pokédex at Olivine's port
PW_Shadow_EventScript_OakOlivine::
	lock
	faceplayer
	playse SE_PIN
	applymovement LOCALID_PW_SHADOW_OLIVINE_AIDE, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_ShadowOak_PortAide, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_ShadowOak_PortGot
	waitfanfare
	waitbuttonpress
	msgbox PW_Text_ShadowOak_PortBye, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, OlivineCity_PortInside_Hns_Movement_PlayerMoveOver
	waitmovement 0
	applymovement LOCALID_PW_SHADOW_OLIVINE_AIDE, OlivineCity_PortInside_Hns_Movement_OakLeave
	waitmovement 0
	setflag FLAG_HIDE_OLIVINE_PORT_OAK
	playse SE_EXIT
	removeobject LOCALID_PW_SHADOW_OLIVINE_AIDE
	release
	end

@ Johto: the Radio Tower
PW_Shadow_EventScript_OakTalkSign::
	msgbox PW_Text_ShadowOak_TalkSign, MSGBOX_SIGN
	release
	end
PW_Shadow_EventScript_OakMary4F::
	msgbox PW_Text_ShadowOak_Mary4F, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Sinnoh: Professor Rowan at the Route 224 tablet (the map's Oak scene, with Rowan)
PW_Shadow_EventScript_OakRowan::
	lock
	faceplayer
	msgbox PW_Text_ShadowOak_Rowan, MSGBOX_DEFAULT
	closemessage
	clearflag FLAG_SN_HIDE_R224_MARLEY
	addobject LOCALID_SN_R224_MARLEY
	sn_walktoplayer LOCALID_SN_R224_MARLEY, SN_SPEED_NORMAL, 0, 0
	waitmovement LOCALID_SN_R224_MARLEY
	sn_playerface LOCALID_SN_R224_MARLEY, 1
	waitmovement OBJ_EVENT_ID_PLAYER
	msgbox Route224_Text_SNMarley1, MSGBOX_DEFAULT
	msgbox Route224_Text_SNMarley2, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox Route224_Text_SNOak3, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_SN_ROUTE224_TABLET
	playse SE_M_HEAL_BELL
	waitse
	clearflag FLAG_SN_HIDE_SHAYMIN
	addobject LOCALID_SN_SHAYMIN
	playmoncry SPECIES_SHAYMIN, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_ShadowOak_Rowan4, MSGBOX_DEFAULT
	closemessage
	sn_walkto LOCALID_SN_R224_MARLEY, 39, 18, SN_SPEED_NORMAL, 0, 0, 0
	waitmovement LOCALID_SN_R224_MARLEY
	removeobject LOCALID_SN_R224_MARLEY
	setflag FLAG_SN_HIDE_R224_MARLEY
	sn_walkto LOCALID_PW_SHADOW_R224_ROWAN, 57, 36, SN_SPEED_NORMAL, 0, 0, 0
	waitmovement LOCALID_PW_SHADOW_R224_ROWAN
	removeobject LOCALID_PW_SHADOW_R224_ROWAN
	release
	end

	.include "data/scripts/pw_shadow_gen.inc"

@ Mission 5 used to play in Black 2's old Cold Storage, which has no exits: a save made there goes to the PWT's door
PW_Shadow_EventScript_LeaveColdStorage::
	lockall
	warpsilent MAP_UNOVA2_PWT, 37, 18
	waitstate
	releaseall
	end

@ =============================================================================================
@ After Galar's chapter: what the people who were there say now (called at the start of their own scripts)

PW_Shadow_EventScript_GalarAfterSonia::
	goto_if_unset FLAG_PW_SHADOW_GALAR_DONE, PW_Shadow_EventScript_GalarAfterRet
	lock
	faceplayer
	msgbox PW_Text_ShadowGA_Sonia, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_GalarAfterHop::
	goto_if_unset FLAG_PW_SHADOW_GALAR_DONE, PW_Shadow_EventScript_GalarAfterRet
	lock
	faceplayer
	msgbox PW_Text_ShadowGA_Hop, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_GalarAfterMarnie::
	goto_if_unset FLAG_PW_SHADOW_GALAR_DONE, PW_Shadow_EventScript_GalarAfterRet
	lock
	faceplayer
	msgbox PW_Text_ShadowGA_Marnie, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_GalarAfterBede::
	goto_if_unset FLAG_PW_SHADOW_GALAR_DONE, PW_Shadow_EventScript_GalarAfterRet
	lock
	faceplayer
	msgbox PW_Text_ShadowGA_Bede, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_GalarAfterLeon::
	goto_if_unset FLAG_PW_SHADOW_GALAR_DONE, PW_Shadow_EventScript_GalarAfterRet
	lock
	faceplayer
	msgbox PW_Text_ShadowGA_Leon, MSGBOX_DEFAULT
	return
PW_Shadow_EventScript_GalarAfterRet:
	return

@ Shadow Zeraora, back in the power plant's core if it wasn't snagged from Vesper
PW_Shadow_EventScript_GalarZeraora::
	lock
	faceplayer
	waitse
	playmoncry SPECIES_ZERAORA, CRY_MODE_ENCOUNTER
	msgbox PW_Text_ShadowGA_Zeraora, MSGBOX_DEFAULT
	waitmoncry
	setwildbattle SPECIES_ZERAORA, 90
	setvar VAR_0x8004, FALSE
	special PW_ShadowMakeWildShadow
	dowildbattle
	specialvar VAR_RESULT, PW_ShadowWildSnagged
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_GalarZeraoraGone
	setflag FLAG_PW_SHADOW_GALAR_ZERAORA
PW_Shadow_EventScript_GalarZeraoraGone:
	setflag FLAG_TEMP_1E
	removeobject VAR_LAST_TALKED
	release
	end
