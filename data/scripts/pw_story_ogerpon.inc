@ Pokémon World: side story 5, Ogerpon (tools/pokemon_world/side_script/ogerpon.py). The text is PW_Text_Ogerpon_*
@ (pw_side_text.inc, generated); the people and the door's trigger are placed by tools/pokemon_world/story_world.py;
@ the C side is src/pw_story.c (the B1F scene starts on arrival down the ladder, PW_HisuiFrameScript).

@ Ecruteak City, the Burned Tower's door: Carmine and Kieran (once the player's Johto's Champion)
PW_Story_EventScript_OgerponDoor::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_OGERPON_CARMINE, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_Ogerpon_Carmine, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON_CARMINE, Common_Movement_FaceUp
	waitmovement 0
	delay 16
	applymovement LOCALID_PW_STORY_OGERPON_CARMINE, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_Ogerpon_Carmine_2, MSGBOX_DEFAULT
	msgbox PW_Text_Ogerpon_Carmine_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_CARMINE_1, PW_Text_Ogerpon_Carmine_Defeat
	msgbox PW_Text_Ogerpon_Carmine_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON_KIERAN, Common_Movement_WalkUp
	waitmovement 0
	removeobject LOCALID_PW_STORY_OGERPON_KIERAN
	applymovement LOCALID_PW_STORY_OGERPON_CARMINE, PW_Story_Movement_OgerponInside
	waitmovement 0
	removeobject LOCALID_PW_STORY_OGERPON_CARMINE
	setvar VAR_PW_OGERPON, 1
	releaseall
	end

@ Burned Tower B1F, down the ladder: Ogerpon cornered by a Rocket Grunt
PW_Story_EventScript_OgerponCornered::
	lockall
	setvar VAR_TEMP_9, 1
	addobject LOCALID_PW_STORY_OGERPON
	addobject LOCALID_PW_STORY_OGERPON_GRUNT
	addobject LOCALID_PW_STORY_OGERPON_B1_KIERAN
	addobject LOCALID_PW_STORY_OGERPON_B1_CARMINE
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	applymovement LOCALID_PW_STORY_OGERPON, PW_Story_Movement_OgerponHop
	playmoncry SPECIES_OGERPON, CRY_MODE_NORMAL
	waitmovement 0
	waitmoncry
	msgbox PW_Text_Ogerpon_Grunt, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON_GRUNT, PW_Story_Movement_OgerponGruntTurns
	waitmovement 0
	msgbox PW_Text_Ogerpon_Grunt_2, MSGBOX_DEFAULT
	msgbox PW_Text_Ogerpon_Grunt_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_OGERPON_GRUNT, PW_Text_Ogerpon_Grunt_Defeat
	msgbox PW_Text_Ogerpon_Grunt_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON_GRUNT, PW_Story_Movement_OgerponGruntRuns
	waitmovement 0
	removeobject LOCALID_PW_STORY_OGERPON_GRUNT
	applymovement LOCALID_PW_STORY_OGERPON, PW_Story_Movement_OgerponToPlayer
	waitmovement 0
	applymovement LOCALID_PW_STORY_OGERPON_B1_KIERAN, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_Ogerpon_Kieran, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON_B1_KIERAN, PW_Story_Movement_OgerponKieranUp
	waitmovement 0
	msgbox PW_Text_Ogerpon_Kieran_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_KIERAN_1, PW_Text_Ogerpon_Kieran_Defeat
	msgbox PW_Text_Ogerpon_Kieran_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_OGERPON, PW_Story_Movement_OgerponHop
	playmoncry SPECIES_OGERPON, CRY_MODE_NORMAL
	waitmovement 0
	waitmoncry
	givemon SPECIES_OGERPON, 55
	additem ITEM_WELLSPRING_MASK
	additem ITEM_HEARTHFLAME_MASK
	additem ITEM_CORNERSTONE_MASK
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Text_Ogerpon_Joins, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	removeobject LOCALID_PW_STORY_OGERPON
	applymovement LOCALID_PW_STORY_OGERPON_B1_KIERAN, PW_Story_Movement_OgerponKieranLeaves
	waitmovement 0
	removeobject LOCALID_PW_STORY_OGERPON_B1_KIERAN
	applymovement LOCALID_PW_STORY_OGERPON_B1_CARMINE, Common_Movement_FaceUp
	waitmovement 0
	delay 16
	applymovement LOCALID_PW_STORY_OGERPON_B1_CARMINE, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_Ogerpon_Joins_2, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_OGERPON_DONE
	setvar VAR_PW_OGERPON, 2
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_OGERPON_B1_CARMINE
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ Ecruteak's theater: Carmine's daily rematch (until the Terapagos story begins)
PW_Story_EventScript_OgerponTheater::
	lock
	faceplayer
	goto_if_set FLAG_PW_CARMINE_DAILY, PW_Story_EventScript_OgerponTheaterDone
	goto_if_set FLAG_PW_TERAPAGOS_DONE, PW_Story_EventScript_OgerponTheaterTogether
	msgbox PW_Text_Ogerpon_Theater, MSGBOX_DEFAULT
PW_Story_EventScript_OgerponTheaterBattle:
	msgbox PW_Text_Ogerpon_CarmineDaily_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_CARMINE_2, PW_Text_Ogerpon_CarmineDaily_Defeat
	setflag FLAG_PW_CARMINE_DAILY
	msgbox PW_Text_Ogerpon_CarmineDaily_After, MSGBOX_DEFAULT
	release
	end

@ once the Terapagos story's done, Kieran's there too (data/scripts/pw_story_terapagos.inc)
PW_Story_EventScript_OgerponTheaterTogether::
	msgbox PW_Text_Terapagos_Theater, MSGBOX_DEFAULT
	goto PW_Story_EventScript_OgerponTheaterBattle

PW_Story_EventScript_OgerponTheaterDone::
	msgbox PW_Text_Ogerpon_CarmineDaily_After, MSGBOX_DEFAULT
	release
	end

PW_Story_Movement_OgerponInside:
	walk_up
	walk_up
	step_end

PW_Story_Movement_OgerponHop:
	jump_in_place_up
	jump_in_place_up
	step_end

PW_Story_Movement_OgerponGruntTurns:
	face_up
	emote_exclamation_mark
	step_end

PW_Story_Movement_OgerponGruntRuns:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

PW_Story_Movement_OgerponToPlayer:
	walk_up
	walk_up
	walk_up
	walk_up
	face_up
	emote_heart
	step_end

PW_Story_Movement_OgerponKieranUp:
	walk_up
	walk_right
	face_right
	step_end

PW_Story_Movement_OgerponKieranLeaves:
	face_left
	delay_16
	walk_fast_left
	step_end
