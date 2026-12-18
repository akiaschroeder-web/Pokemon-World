@ Pokémon World: Zarude, in the trees behind the hut on the Isle of Armor, and Dada Zarude, who protects a lost boy
@ in the Survival Area's southwest grove (the owner's design). The people are placed by
@ tools/pokemon_world/story_world.py; who is there is src/pw_story.c's computed flags.

@ ---------------------------------------------------------------- the Isle of Armor
PW_Zarude_EventScript_Isle::
	lock
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Zarude_Text_Isle, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_ZARUDE, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_ZARUDE, PW_Zarude_Movement_Threat
	waitmovement 0
	waitmoncry
	setwildbattle SPECIES_ZARUDE, 60
	callnative PW_ZarudeMoves
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Zarude_EventScript_IsleCaught
	@ not caught: off into the trees, back the next time the player comes
	fadescreenswapbuffers FADE_TO_BLACK
	callnative PW_StaticGone
	removeobject LOCALID_PW_STORY_ZARUDE
	fadescreenswapbuffers FADE_FROM_BLACK
	msgbox PW_Zarude_Text_IsleGone, MSGBOX_DEFAULT
	release
	end

PW_Zarude_EventScript_IsleCaught:
	setflag FLAG_PW_ZARUDE_CAUGHT
	removeobject LOCALID_PW_STORY_ZARUDE
	release
	end

@ ---------------------------------------------------------------- the Survival Area: the boy cornered at (6, 26)
@ fires at (10, 28) and (10, 29), the only way into the grove
PW_Story_EventScript_DadaZarude::
	lockall
	hidefollower
	playmoncry SPECIES_RHYDON, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_DADA_RHYDON_A, PW_Zarude_Movement_HopLeft
	applymovement LOCALID_PW_STORY_DADA_BOY, PW_Zarude_Movement_Shake
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	waitmoncry
	msgbox PW_Dada_Text_Help, MSGBOX_DEFAULT
	closemessage
	getplayerxy VAR_0x8008, VAR_0x8009
	call_if_eq VAR_0x8009, 29, PW_Dada_EventScript_StepUp
	applymovement LOCALID_PLAYER, PW_Zarude_Movement_PlayerComes
	waitmovement 0
	playmoncry SPECIES_RHYDON, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_DADA_RHYDON_A, PW_Zarude_Movement_FaceRight
	applymovement LOCALID_PW_STORY_DADA_RHYDON_B, PW_Zarude_Movement_HopRight
	waitmovement 0
	waitmoncry
	msgbox PW_Dada_Text_RhydonTurn, MSGBOX_DEFAULT
	closemessage
PW_Dada_EventScript_RhydonBattle:
	special HasEnoughMonsForDoubleBattle
	goto_if_eq VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, PW_Dada_EventScript_RhydonDouble
	setwildbattle SPECIES_RHYDON, 58
	goto PW_Dada_EventScript_RhydonFight
PW_Dada_EventScript_RhydonDouble:
	setwildbattle SPECIES_RHYDON, 58, ITEM_NONE, SPECIES_RHYDON, 58, ITEM_NONE
PW_Dada_EventScript_RhydonFight:
	dowildbattle
	call PW_Dada_EventScript_CheckRan
	goto_if_eq VAR_RESULT, TRUE, PW_Dada_EventScript_RhydonBattle
	playse SE_M_STRENGTH
	applymovement LOCALID_PW_STORY_DADA_RHYDON_B, PW_Zarude_Movement_RhydonBFlees
	applymovement LOCALID_PW_STORY_DADA_RHYDON_A, PW_Zarude_Movement_RhydonAFlees
	waitmovement 0
	removeobject LOCALID_PW_STORY_DADA_RHYDON_A
	removeobject LOCALID_PW_STORY_DADA_RHYDON_B
	msgbox PW_Dada_Text_RhydonGone, MSGBOX_DEFAULT
	closemessage
	@ the herd's leader comes storming in
	playse SE_M_EARTHQUAKE
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 5
	special ShakeCamera
	waitstate
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	addobject LOCALID_PW_STORY_DADA_RHYPERIOR
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	applymovement LOCALID_PW_STORY_DADA_RHYPERIOR, PW_Zarude_Movement_RhyperiorComes
	waitmovement 0
	playmoncry SPECIES_RHYPERIOR, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_DADA_RHYPERIOR, PW_Zarude_Movement_HopLeft
	applymovement LOCALID_PW_STORY_DADA_BOY, PW_Zarude_Movement_Shake
	waitmovement 0
	waitmoncry
	msgbox PW_Dada_Text_Rhyperior, MSGBOX_DEFAULT
	closemessage
	@ out of the trees, between them
	setobjectxyperm LOCALID_PW_STORY_DADA_ZARUDE, 7, 24
	addobject LOCALID_PW_STORY_DADA_ZARUDE
	playse SE_LEDGE
	applymovement LOCALID_PW_STORY_DADA_ZARUDE, PW_Zarude_Movement_LeapsIn
	waitmovement 0
	setobjectxyperm LOCALID_PW_STORY_DADA_ZARUDE, 7, 26
	playse SE_M_MEGA_KICK
	applymovement LOCALID_PW_STORY_DADA_ZARUDE, PW_Zarude_Movement_Strike
	applymovement LOCALID_PW_STORY_DADA_RHYPERIOR, PW_Zarude_Movement_ThrownBack
	waitmovement 0
	playmoncry SPECIES_ZARUDE_DADA, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	waitmoncry
	msgbox PW_Dada_Text_ZarudeLeaps, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_RHYPERIOR, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_DADA_RHYPERIOR, PW_Zarude_Movement_FaceDown
	waitmovement 0
	waitmoncry
PW_Dada_EventScript_RhyperiorBattle:
	setwildbattle SPECIES_RHYPERIOR, 62
	callnative PW_HalveWildHp
	dowildbattle
	call PW_Dada_EventScript_CheckRan
	goto_if_eq VAR_RESULT, TRUE, PW_Dada_EventScript_RhyperiorBattle
	setflag FLAG_PW_DADA_SAVED
	playse SE_M_STRENGTH
	applymovement LOCALID_PW_STORY_DADA_RHYPERIOR, PW_Zarude_Movement_RhyperiorFlees
	waitmovement 0
	removeobject LOCALID_PW_STORY_DADA_RHYPERIOR
	delay 20
	applymovement LOCALID_PW_STORY_DADA_BOY, PW_Zarude_Movement_Glad
	applymovement LOCALID_PW_STORY_DADA_ZARUDE, PW_Zarude_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Dada_Text_Safe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, PW_Zarude_Movement_PlayerToZarude
	waitmovement 0
	msgbox PW_Dada_Text_Explain, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DADA_ZARUDE, PW_Zarude_Movement_FaceRight
	waitmovement 0
	delay 30
	goto PW_Dada_EventScript_Ask

@ after a battle the player can't leave the boy to: VAR_RESULT TRUE if they ran from it
PW_Dada_EventScript_CheckRan:
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_RAN, PW_Dada_EventScript_Ran
	goto_if_eq VAR_RESULT, B_OUTCOME_PLAYER_TELEPORTED, PW_Dada_EventScript_Ran
	setvar VAR_RESULT, FALSE
	return
PW_Dada_EventScript_Ran:
	msgbox PW_Dada_Text_CantLeave, MSGBOX_DEFAULT
	closemessage
	setvar VAR_RESULT, TRUE
	return

PW_Dada_EventScript_StepUp:
	applymovement LOCALID_PLAYER, PW_Zarude_Movement_StepUp
	waitmovement 0
	return

@ ---------------------------------------------------------------- Dada Zarude tests the player (again, until it's caught)
PW_Story_EventScript_DadaZarudeTalk::
	lockall
	applymovement LOCALID_PW_STORY_DADA_ZARUDE, Common_Movement_FacePlayer
	waitmovement 0
PW_Dada_EventScript_Ask:
	playmoncry SPECIES_ZARUDE_DADA, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Dada_Text_Ask, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Dada_EventScript_NotYet
	closemessage
	playmoncry SPECIES_ZARUDE_DADA, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_ZARUDE_DADA, 60
	callnative PW_ZarudeMoves
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Dada_EventScript_Caught
	applymovement LOCALID_PW_STORY_DADA_BOY, PW_Zarude_Movement_FaceRight
	waitmovement 0
	msgbox PW_Dada_Text_TryAgain, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

PW_Dada_EventScript_NotYet:
	msgbox PW_Dada_Text_NotYet, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

PW_Dada_EventScript_Caught:
	setflag FLAG_PW_DADA_CAUGHT
	removeobject LOCALID_PW_STORY_DADA_ZARUDE
	applymovement LOCALID_PW_STORY_DADA_BOY, PW_Zarude_Movement_FaceRight
	waitmovement 0
	msgbox PW_Dada_Text_Goodbye, MSGBOX_DEFAULT
	closemessage
	fadescreenswapbuffers FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_DADA_BOY
	fadescreenswapbuffers FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_DadaBoy::
	msgbox PW_Dada_Text_BoyTalk, MSGBOX_NPC
	end

@ ---------------------------------------------------------------- movements
PW_Zarude_Movement_Threat:
	jump_in_place_down
	jump_in_place_down
	step_end

PW_Zarude_Movement_HopLeft:
	jump_in_place_left
	jump_in_place_left
	step_end

PW_Zarude_Movement_HopRight:
	jump_in_place_right
	jump_in_place_right
	step_end

PW_Zarude_Movement_FaceRight:
	walk_in_place_faster_right
	step_end

PW_Zarude_Movement_FaceLeft:
	walk_in_place_faster_left
	step_end

PW_Zarude_Movement_FaceDown:
	walk_in_place_faster_down
	step_end

PW_Zarude_Movement_Shake:
	walk_in_place_faster_right
	walk_in_place_faster_right
	walk_in_place_faster_right
	walk_in_place_faster_right
	step_end

PW_Zarude_Movement_Glad:
	jump_in_place_right
	emote_heart
	step_end

PW_Zarude_Movement_StepUp:
	walk_fast_up
	step_end

PW_Zarude_Movement_PlayerComes:
	walk_fast_left
	walk_fast_up
	walk_in_place_faster_left
	step_end

PW_Zarude_Movement_PlayerToZarude:
	walk_up
	walk_left
	step_end

PW_Zarude_Movement_RhydonBFlees:
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

PW_Zarude_Movement_RhydonAFlees:
	delay_16
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

PW_Zarude_Movement_RhyperiorComes:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_in_place_faster_left
	step_end

PW_Zarude_Movement_RhyperiorFlees:
	walk_fast_left
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

PW_Zarude_Movement_LeapsIn:
	jump_2_down
	step_end

PW_Zarude_Movement_Strike:
	jump_in_place_right
	step_end

PW_Zarude_Movement_ThrownBack:
	lock_facing_direction
	walk_fast_right
	unlock_facing_direction
	step_end

@ ---------------------------------------------------------------- text
PW_Zarude_Text_Isle:
	.string "Something is watching you from\n"
	.string "between the trees…$"

PW_Zarude_Text_IsleGone:
	.string "Zarude swung off into the trees.\p"
	.string "This grove seems to be its home.\n"
	.string "It may come back.$"

PW_Dada_Text_Help:
	.string "Boy: Waaah!\n"
	.string "Go away! Leave me alone!$"

PW_Dada_Text_RhydonTurn:
	.string "The wild Rhydon turned on you!$"

PW_Dada_Text_CantLeave:
	.string "You can't leave the boy here!$"

PW_Dada_Text_RhydonGone:
	.string "Boy: You chased them off!\p"
	.string "I only came to look at the rocks,\n"
	.string "and they got so mad at me…\p"
	.string "Huh? Is the ground shaking?$"

PW_Dada_Text_Rhyperior:
	.string "Boy: Eek! It's the big one!$"

PW_Dada_Text_ZarudeLeaps:
	.string "A Pokémon in a pink cape leapt out\n"
	.string "of the trees and threw Rhyperior back!\p"
	.string "Boy: Dada!\p"
	.string "Rhyperior is hurt, but it isn't\n"
	.string "giving up!$"

PW_Dada_Text_Safe:
	.string "Boy: We did it! Dada, you came!$"

PW_Dada_Text_Explain:
	.string "Boy: Thank you for helping me!\p"
	.string "This is Dada. I got lost out here once,\n"
	.string "and it looked after me until my mom\l"
	.string "found me.\p"
	.string "It gave me Berries and kept me warm.\n"
	.string "Just like a dad!$"

PW_Dada_Text_Ask:
	.string "Dada Zarude is looking you over.\p"
	.string "Boy: I think Dada likes you!\n"
	.string "It wants to see how strong you are.\p"
	.string "Are you ready?$"

PW_Dada_Text_NotYet:
	.string "Boy: That's okay. Dada will wait\n"
	.string "right here with me.$"

PW_Dada_Text_TryAgain:
	.string "Boy: Wow! That was so cool!\p"
	.string "Dada wants to battle you again.\n"
	.string "Come see us any time!$"

PW_Dada_Text_Goodbye:
	.string "Boy: Dada's going with you?\p"
	.string "…I'll be okay! You're both really\n"
	.string "strong, and somebody else out there\l"
	.string "might need help, too.\p"
	.string "Bye-bye, Dada! Take good care of it,\n"
	.string "okay?\p"
	.string "I'm going home to my mom!$"

PW_Dada_Text_BoyTalk:
	.string "Boy: Dada always keeps me safe.\n"
	.string "When I'm big, I'll protect people, too!$"
