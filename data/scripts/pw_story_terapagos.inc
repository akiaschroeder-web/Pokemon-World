@ Pokémon World: side story 6, Terapagos (tools/pokemon_world/side_script/terapagos.py). The text is PW_Text_Terapagos_*
@ (pw_side_text.inc, generated); the people and triggers are placed by tools/pokemon_world/story_world.py; the C side
@ is src/pw_story.c (the Gym scene on arrival, the cave's crystal tint) and src/trainer_slide.c (the battle's message).

@ Opelucid City, the Gym's hall: Kieran in front of Drayden (the hall's own Drayden, local id 1)
PW_Story_EventScript_TerapagosGym::
	lockall
	setvar VAR_TEMP_9, 1
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_Terapagos_Gym, MSGBOX_DEFAULT
	closemessage
	applymovement 1, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_Terapagos_Gym_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_TP_GYM_KIERAN, PW_Story_Movement_TerapagosKieranTurns
	waitmovement 0
	msgbox PW_Text_Terapagos_Kieran_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_KIERAN_2, PW_Text_Terapagos_Kieran_Defeat
	msgbox PW_Text_Terapagos_Kieran_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_TP_GYM_KIERAN, PW_Story_Movement_TerapagosKieranOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_TP_GYM_KIERAN
	msgbox PW_Text_Terapagos_Drayden, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_TERAPAGOS, 1
	releaseall
	end

@ The Giant Chasm's camp: Kieran pressing the trio
PW_Story_EventScript_TerapagosCamp::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	applymovement LOCALID_PW_STORY_TP_KIERAN, Common_Movement_WalkUp
	waitmovement 0
	applymovement LOCALID_PW_STORY_TP_PENNY, PW_Story_Movement_TerapagosStepBack
	waitmovement 0
	msgbox PW_Text_Terapagos_Pressing, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_TP_KIERAN, Common_Movement_FaceDown
	waitmovement 0
	applymovement LOCALID_PW_STORY_TP_KIERAN, Common_Movement_ExclamationMark
	waitmovement 0
	addobject LOCALID_PW_STORY_TP_CARMINE
	applymovement LOCALID_PW_STORY_TP_CARMINE, PW_Story_Movement_TerapagosCarmineRuns
	waitmovement 0
	msgbox PW_Text_Terapagos_Carmine, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 3
	setvar VAR_0x8006, 10
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_TP_KIERAN, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_TP_CARMINE, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_TP_NEMONA, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_TP_PENNY, Common_Movement_ExclamationMark
	waitmovement 0
	playse SE_M_REFLECT
	fadescreenspeed FADE_TO_WHITE, 0
	fadescreenspeed FADE_FROM_WHITE, 0
	msgbox PW_Text_Terapagos_Carmine_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_TP_KIERAN, PW_Story_Movement_TerapagosKieranRunsOff
	waitmovement 0
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_TP_KIERAN
	removeobject LOCALID_PW_STORY_TP_CARMINE
	removeobject LOCALID_PW_STORY_TP_NEMONA
	removeobject LOCALID_PW_STORY_TP_PENNY
	removeobject LOCALID_PW_STORY_TP_ARVEN
	setvar VAR_PW_TERAPAGOS, 2
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ The cave crystallized (VAR_PW_TERAPAGOS 2 on): its tint on every visit
PW_Story_EventScript_TerapagosCrystal::
	setvar VAR_TEMP_9, 1
	setvar VAR_0x8004, 8
	special PW_StoryTint
	end

@ The crystal chamber: Kieran's Master Ball, his Terapagos out of control, and Terapagos's choice
PW_Story_EventScript_TerapagosChamber::
	lockall
	addobject LOCALID_PW_STORY_TP_TERAPAGOS
	addobject LOCALID_PW_STORY_TP_CH_KIERAN
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playmoncry SPECIES_TERAPAGOS, CRY_MODE_NORMAL
	waitmoncry
	playse SE_BALL_THROW
	waitse
	playse SE_BALL_OPEN
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_STORY_TP_TERAPAGOS
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_STORY_TP_CH_KIERAN, Common_Movement_FaceDown
	waitmovement 0
	addobject LOCALID_PW_STORY_TP_CH_CARMINE
	addobject LOCALID_PW_STORY_TP_CH_NEMONA
	addobject LOCALID_PW_STORY_TP_CH_PENNY
	goto_if_set FLAG_PWFR_FINISHED, PW_Story_EventScript_TerapagosArvenBack
	goto_if_set FLAG_PW_SHADOW_UNOVA_DONE, PW_Story_EventScript_TerapagosNoArven
PW_Story_EventScript_TerapagosArvenBack:
	addobject LOCALID_PW_STORY_TP_CH_ARVEN
	applymovement LOCALID_PW_STORY_TP_CH_ARVEN, PW_Story_Movement_TerapagosFriendsIn
PW_Story_EventScript_TerapagosNoArven:
	applymovement LOCALID_PW_STORY_TP_CH_CARMINE, PW_Story_Movement_TerapagosFriendsIn
	applymovement LOCALID_PW_STORY_TP_CH_NEMONA, PW_Story_Movement_TerapagosFriendsIn
	applymovement LOCALID_PW_STORY_TP_CH_PENNY, PW_Story_Movement_TerapagosFriendsIn
	waitmovement 0
	msgbox PW_Text_Terapagos_Caught, MSGBOX_DEFAULT
	msgbox PW_Text_Terapagos_KieranTera_Intro, MSGBOX_DEFAULT
	closemessage
	@ its power out of control: +3 to every stat (and the battle's message, src/trainer_slide.c)
	settotemboost B_POSITION_OPPONENT_LEFT, 3, 3, 3, 3, 3
	trainerbattle_no_intro TRAINER_PW_KIERAN_3, PW_Text_Terapagos_KieranTera_Defeat
	msgbox PW_Text_Terapagos_KieranTera_After, MSGBOX_DEFAULT
	closemessage
	@ the Master Ball opens by itself
	playse SE_BALL_OPEN
	addobject LOCALID_PW_STORY_TP_TERAPAGOS
	setobjectxy LOCALID_PW_STORY_TP_TERAPAGOS, 16, 19
	playmoncry SPECIES_TERAPAGOS, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_Terapagos_Choose, MSGBOX_DEFAULT
	closemessage
	msgbox PW_Text_Terapagos_Choose_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_TP_TERAPAGOS, Common_Movement_FaceUp
	waitmovement 0
	delay 20
	applymovement LOCALID_PW_STORY_TP_TERAPAGOS, PW_Story_Movement_TerapagosToPlayer
	waitmovement 0
	playmoncry SPECIES_TERAPAGOS, CRY_MODE_NORMAL
	waitmoncry
	givemon SPECIES_TERAPAGOS, 85
	removeobject LOCALID_PW_STORY_TP_TERAPAGOS
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Text_Terapagos_Choose_3, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	msgbox PW_Text_Terapagos_Choose_4, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_TERAPAGOS_DONE
	setvar VAR_PW_TERAPAGOS, 3
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_TP_CH_KIERAN
	removeobject LOCALID_PW_STORY_TP_CH_CARMINE
	removeobject LOCALID_PW_STORY_TP_CH_NEMONA
	removeobject LOCALID_PW_STORY_TP_CH_PENNY
	removeobject LOCALID_PW_STORY_TP_CH_ARVEN
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ Ecruteak's theater, afterwards: Kieran's daily rematch
PW_Story_EventScript_TerapagosTheater::
	lock
	faceplayer
	goto_if_set FLAG_PW_KIERAN_DAILY, PW_Story_EventScript_TerapagosTheaterDone
	msgbox PW_Text_Terapagos_Theater, MSGBOX_DEFAULT
	msgbox PW_Text_Terapagos_KieranDaily_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_KIERAN_4, PW_Text_Terapagos_KieranDaily_Defeat
	setflag FLAG_PW_KIERAN_DAILY
	msgbox PW_Text_Terapagos_KieranDaily_After, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_TerapagosTheaterDone::
	msgbox PW_Text_Terapagos_KieranDaily_After, MSGBOX_DEFAULT
	release
	end

PW_Story_Movement_TerapagosKieranTurns:
	face_down
	emote_question_mark
	step_end

PW_Story_Movement_TerapagosKieranOut:
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

PW_Story_Movement_TerapagosStepBack:
	lock_facing_direction
	walk_up
	unlock_facing_direction
	step_end

PW_Story_Movement_TerapagosCarmineRuns:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	face_up
	step_end

PW_Story_Movement_TerapagosKieranRunsOff:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

PW_Story_Movement_TerapagosFriendsIn:
	walk_up
	walk_up
	walk_up
	step_end

PW_Story_Movement_TerapagosToPlayer:
	face_down
	walk_down
	walk_down
	step_end
