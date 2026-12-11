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
	lockall
	goto PW_Shadow_EventScript_Intro

PW_Shadow_EventScript_PcMable::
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
PW_Shadow_EventScript_BoardOpen:
	msgbox PW_Text_ShadowMable_Open, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardBusy:
	msgbox PW_Text_ShadowMable_Busy, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board
PW_Shadow_EventScript_BoardClosed:
	msgbox PW_Text_ShadowMable_Done, MSGBOX_DEFAULT
	goto PW_Shadow_EventScript_Board

PW_Shadow_EventScript_BoardCollect:
	msgbox PW_Text_ShadowMable_Collect, MSGBOX_DEFAULT
	special PW_ShadowRewardInfo
	giveitem VAR_0x8006, VAR_0x8007
	goto_if_eq VAR_RESULT, FALSE, PW_Shadow_EventScript_Board
	special PW_ShadowRewardCollected
	playse SE_SHOP
	message PW_Text_ShadowMable_GotBP
	waitmessage
	waitbuttonpress
	call_if_eq VAR_0x8008, SHADOW_K1, PW_Shadow_EventScript_ShadowBalls
	goto PW_Shadow_EventScript_Board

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
