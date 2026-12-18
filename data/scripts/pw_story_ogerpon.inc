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

@ ---------------------------------------------------------------- the side statics (src/pw_story.c, sSideStatics)
@ The Loyal Three once Ogerpon's joined, each holding one of its masks; Pecharunt atop Sprout Tower once all three
@ are caught or knocked out; the Treasures of Ruin in later Unova (back on re-entry until caught)
PW_Story_EventScript_Loyal0::
	setvar VAR_0x8004, PW_SIDE_STATIC_OKIDOGI
	goto PW_Story_EventScript_Loyal
PW_Story_EventScript_Loyal1::
	setvar VAR_0x8004, PW_SIDE_STATIC_MUNKIDORI
	goto PW_Story_EventScript_Loyal
PW_Story_EventScript_Loyal2::
	setvar VAR_0x8004, PW_SIDE_STATIC_FEZANDIPITI
	goto PW_Story_EventScript_Loyal
PW_Story_EventScript_Loyal:
	lock
	call PW_Story_EventScript_SideStaticMeet
	msgbox PW_Text_Loyal_Static, MSGBOX_DEFAULT
	closemessage
	call PW_Story_EventScript_SideStaticBattle
	goto_if_eq VAR_RESULT, 0, PW_Story_EventScript_SideStaticGone
	removeobject VAR_LAST_TALKED
	goto_if_ne VAR_RESULT, 2, PW_Story_EventScript_SideStaticEnd
	msgbox PW_Text_Loyal_AllDone, MSGBOX_DEFAULT
	closemessage
PW_Story_EventScript_SideStaticEnd:
	release
	end

PW_Story_EventScript_Ruin0::
	setvar VAR_0x8004, PW_SIDE_STATIC_WO_CHIEN
	goto PW_Story_EventScript_Ruin
PW_Story_EventScript_Ruin1::
	setvar VAR_0x8004, PW_SIDE_STATIC_WO_CHIEN + 1
	goto PW_Story_EventScript_Ruin
PW_Story_EventScript_Ruin2::
	setvar VAR_0x8004, PW_SIDE_STATIC_WO_CHIEN + 2
	goto PW_Story_EventScript_Ruin
PW_Story_EventScript_Ruin3::
	setvar VAR_0x8004, PW_SIDE_STATIC_WO_CHIEN + 3
	goto PW_Story_EventScript_Ruin
PW_Story_EventScript_Ruin:
	lock
	call PW_Story_EventScript_SideStaticMeet
	msgbox PW_Text_SideRuin_Static, MSGBOX_DEFAULT
	closemessage
	call PW_Story_EventScript_SideStaticBattle
	goto_if_eq VAR_RESULT, 0, PW_Story_EventScript_SideStaticGone
	removeobject VAR_LAST_TALKED
	release
	end

@ Pecharunt atop Sprout Tower: dealt with, Violet City's itself again
PW_Story_EventScript_Pecharunt::
	lock
	setvar VAR_0x8004, PW_SIDE_STATIC_PECHARUNT
	call PW_Story_EventScript_SideStaticMeet
	playse SE_M_SWEET_SCENT
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 4
	special PW_SceneScent
	delay 50
	msgbox PW_Text_Pecharunt_Top, MSGBOX_DEFAULT
	closemessage
	call PW_Story_EventScript_SideStaticBattle
	goto_if_eq VAR_RESULT, 0, PW_Story_EventScript_SideStaticGone
	removeobject VAR_LAST_TALKED
	special PW_PecharuntCleared
	fadedefaultbgm
	@ the scent's still hanging there after the battle... and it clears
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 0
	special PW_SceneScent
	delay 30
	playse SE_M_HAZE
	setvar VAR_0x8004, 0
	setvar VAR_0x8005, 6
	special PW_SceneScent
	delay 70
	special PW_SceneRetint
	msgbox PW_Text_Pecharunt_Cleared, MSGBOX_DEFAULT
	closemessage
	release
	end

@ (VAR_0x8004 = the static) its cry, a start, STR_VAR_1 its name
PW_Story_EventScript_SideStaticMeet:
	special PW_SideStatic
	bufferspeciesname STR_VAR_1, VAR_0x8005
	playmoncry VAR_0x8005, CRY_MODE_ENCOUNTER
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	waitmoncry
	return

@ VAR_RESULT 0 still there, 1 dealt with, 2 the last of the Loyal Three (PW_SideStaticAfter)
PW_Story_EventScript_SideStaticBattle:
	special BattleSetup_StartLegendaryBattle
	waitstate
	special PW_SideStaticAfter
	return

@ got away from it: gone until the player comes back
PW_Story_EventScript_SideStaticGone:
	fadescreenswapbuffers FADE_TO_BLACK
	callnative PW_StaticGone
	removeobject VAR_LAST_TALKED
	fadescreenswapbuffers FADE_FROM_BLACK
	release
	end

@ Pecharunt's possessed (Violet City's people while it holds the town: src/pw_story.c, PW_PecharuntTalkScript)
PW_Story_EventScript_Possessed::
	lock
	faceplayer
	random 4
	goto_if_eq VAR_RESULT, 1, PW_Story_EventScript_Possessed2
	goto_if_eq VAR_RESULT, 2, PW_Story_EventScript_Possessed3
	goto_if_eq VAR_RESULT, 3, PW_Story_EventScript_Possessed4
	msgbox PW_Text_Possessed_1, MSGBOX_DEFAULT
	release
	end
PW_Story_EventScript_Possessed2:
	msgbox PW_Text_Possessed_2, MSGBOX_DEFAULT
	release
	end
PW_Story_EventScript_Possessed3:
	msgbox PW_Text_Possessed_3, MSGBOX_DEFAULT
	release
	end
PW_Story_EventScript_Possessed4:
	msgbox PW_Text_Possessed_4, MSGBOX_DEFAULT
	release
	end

@ the four blocking the way up Sprout Tower: a battle, then they come to and leave
PW_Story_EventScript_SproutBlocker0::
	lock
	faceplayer
	msgbox PW_Text_Possessed_Lass_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_POSSESSED_LASS, PW_Text_Possessed_Lass_Defeat
	msgbox PW_Text_Possessed_Lass_After, MSGBOX_DEFAULT
	goto PW_Story_EventScript_SproutBlockerLeaves
PW_Story_EventScript_SproutBlocker1::
	lock
	faceplayer
	msgbox PW_Text_Possessed_Sage_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_POSSESSED_SAGE, PW_Text_Possessed_Sage_Defeat
	msgbox PW_Text_Possessed_Sage_After, MSGBOX_DEFAULT
	goto PW_Story_EventScript_SproutBlockerLeaves
PW_Story_EventScript_SproutBlocker2::
	lock
	faceplayer
	msgbox PW_Text_Possessed_Gentleman_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_POSSESSED_GENTLEMAN, PW_Text_Possessed_Gentleman_Defeat
	msgbox PW_Text_Possessed_Gentleman_After, MSGBOX_DEFAULT
	goto PW_Story_EventScript_SproutBlockerLeaves
PW_Story_EventScript_SproutBlocker3::
	lock
	faceplayer
	msgbox PW_Text_Possessed_Beauty_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_POSSESSED_BEAUTY, PW_Text_Possessed_Beauty_Defeat
	msgbox PW_Text_Possessed_Beauty_After, MSGBOX_DEFAULT
	goto PW_Story_EventScript_SproutBlockerLeaves
PW_Story_EventScript_SproutBlockerLeaves:
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end
