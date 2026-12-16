@ Pokémon World: side story 4, Blood Moon Ursaluna (tools/pokemon_world/side_script/ursaluna.py). The text is
@ PW_Text_Ursaluna_* (pw_side_text.inc, generated); the people and the clearing's trigger are placed by
@ tools/pokemon_world/story_world.py (Ilex Forest); the C side is src/pw_story.c.

@ Perrin, just inside Ilex Forest from Azalea Town (after the Hisui story)
PW_Story_EventScript_UrsalunaPerrin::
	lock
	faceplayer
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_Ursaluna_Perrin, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN, Common_Movement_FaceUp
	waitmovement 0
	delay 20
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Ursaluna_Perrin_2, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_URSALUNA, 1
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_URSALUNA_PERRIN
	addobject LOCALID_PW_STORY_URSALUNA
	checkfollowernpc
	goto_if_ne VAR_RESULT, FALSE, PW_Story_EventScript_UrsalunaJoined
	createfollowernpc OBJ_EVENT_GFX_PW_SIDE_PERRIN, FNPC_ALL_LAND | FNPC_SURF | FNPC_WHITE_OUT, PW_Story_EventScript_UrsalunaOnTheWay
PW_Story_EventScript_UrsalunaJoined:
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_UrsalunaOnTheWay::
	msgbox PW_Text_Ursaluna_OnTheWay, MSGBOX_NPC
	end

@ The hidden clearing: the blood moon rises
PW_Story_EventScript_UrsalunaFound::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	setvar VAR_0x8004, 7
	special PW_StoryTint
	playmoncry SPECIES_URSALUNA_BLOODMOON, CRY_MODE_ENCOUNTER
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 3
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	waitmoncry
	@ Perrin steps out beside the player for the scene
	special PW_HisuiFollowerIsPerrin
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_UrsalunaNoFollower
	destroyfollowernpc
PW_Story_EventScript_UrsalunaNoFollower:
	setvar VAR_0x8004, LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE
	special PW_ShadowPlaceBeside
	addobject LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE, Common_Movement_FaceUp
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_STORY_URSALUNA, PW_Story_Movement_UrsalunaStomp
	waitmovement 0
	msgbox PW_Text_Ursaluna_Found, MSGBOX_DEFAULT
	closemessage
	call PW_Story_EventScript_UrsalunaBattle
	setvar VAR_0x8004, 0
	special PW_StoryTint
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Ursaluna_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE, PW_Story_Movement_UrsalunaHop
	waitmovement 0
	givemon SPECIES_GROWLITHE_HISUI, 50
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Text_Ursaluna_After_2, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	setflag FLAG_PW_URSALUNA_DONE
	setvar VAR_PW_URSALUNA, 2
	applymovement LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE, PW_Story_Movement_UrsalunaLeave
	waitmovement 0
	removeobject LOCALID_PW_STORY_URSALUNA_PERRIN_SCENE
	releaseall
	end

@ the battle: Lv 70; if it isn't caught it goes back into the trees and waits in the clearing
PW_Story_EventScript_UrsalunaBattle::
	setfieldeffectargument 0, 1
	dofieldeffect FLDEFF_PHOTO_FLASH
	playse SE_CLICK
	delay 30
	setwildbattle SPECIES_URSALUNA_BLOODMOON, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_UrsalunaAway
	setflag FLAG_PW_URSALUNA_CAUGHT
PW_Story_EventScript_UrsalunaAway:
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_URSALUNA
	fadescreen FADE_FROM_BLACK
	return

@ later visits: it's back in the clearing until caught
PW_Story_EventScript_UrsalunaAgain::
	lock
	playmoncry SPECIES_URSALUNA_BLOODMOON, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_URSALUNA_BLOODMOON, 70
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_UrsalunaAgainAway
	setflag FLAG_PW_URSALUNA_CAUGHT
PW_Story_EventScript_UrsalunaAgainAway:
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_Movement_UrsalunaStomp:
	jump_in_place_down
	jump_in_place_down
	step_end

PW_Story_Movement_UrsalunaHop:
	jump_in_place_down
	step_end

PW_Story_Movement_UrsalunaLeave:
	walk_down
	walk_left
	walk_left
	walk_left
	walk_down
	walk_down
	walk_down
	step_end
