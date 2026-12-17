@ Pokémon World: side story 3, Hisui (tools/pokemon_world/side_script/hisui.py). The text is PW_Text_Hisui_*
@ (pw_side_text.inc, generated); the people and triggers are placed by tools/pokemon_world/story_world.py; the C
@ side is src/pw_story.c (PW_HisuiFrameScript, the specials, the visibility flags, the Hisuian Pokémon in Sinnoh).

@ =============================================================================================
@ The news: on any TV (data/scripts/tv.inc calls this first), once the story's unlocked

PW_Story_EventScript_HisuiNews::
	special PW_HisuiUnlocked
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_HisuiReturn
	playse SE_PIN
	waitse
	msgbox PW_Text_Hisui_News, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_HISUI, 1
	releaseall
	end

PW_Story_EventScript_HisuiReturn::
	return

PW_Story_EventScript_HisuiEnd::
	releaseall
	end

@ =============================================================================================
@ Nimbasa City (later Unova): Emmet waits; Ingo's ending once the clan leaders went home

PW_Story_EventScript_HisuiEmmet::
	lock
	goto_if_set FLAG_PW_HISUI_DONE, PW_Story_EventScript_HisuiIngoEnding
	faceplayer
	goto_if_ge VAR_PW_HISUI, 4, PW_Story_EventScript_HisuiEmmet3
	goto_if_ge VAR_PW_HISUI, 2, PW_Story_EventScript_HisuiEmmet2
	msgbox PW_Text_Hisui_Emmet1, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_LAST_TALKED, Common_Movement_FaceUp
	waitmovement 0
	delay 20
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Hisui_Emmet1_2, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_HisuiEmmet2::
	msgbox PW_Text_Hisui_Emmet2, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_LAST_TALKED, PW_Story_Movement_HisuiEllipsis
	waitmovement 0
	msgbox PW_Text_Hisui_Emmet2_2, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_HisuiEmmet3::
	msgbox PW_Text_Hisui_Emmet3, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_HisuiIngoEnding::
	lockall
	applymovement LOCALID_PW_STORY_HISUI_EMMET, Common_Movement_FaceLeft
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_Hisui_IngoEmmet, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_FaceDown
	waitmovement 0
	delay 20
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, PW_Story_Movement_HisuiRightEllipsis
	waitmovement 0
	msgbox PW_Text_Hisui_IngoEmmet_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_EMMET, Common_Movement_FacePlayer
	waitmovement 0
	applymovement LOCALID_PW_STORY_HISUI_EMMET, PW_Story_Movement_HisuiSeeHop
	waitmovement 0
	msgbox PW_Text_Hisui_EmmetIdea, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Hisui_EmmetIdea_2, MSGBOX_DEFAULT
	msgbox PW_Text_Hisui_SubwayBosses_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_two_trainers_sn TRAINER_PW_EMMET, PW_Text_Hisui_SubwayBosses_After, TRAINER_PW_INGO, PW_Text_Hisui_SubwayBosses_Defeat
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_ExclamationMark
	waitmovement 0
	fadescreenspeed FADE_TO_WHITE, 0
	fadescreenspeed FADE_FROM_WHITE, 0
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_FaceRight
	applymovement LOCALID_PW_STORY_HISUI_EMMET, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_Hisui_IngoRemembers, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_EMMET, PW_Story_Movement_HisuiHopHopLeft
	waitmovement 0
	msgbox PW_Text_Hisui_IngoRemembers_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_EMMET, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Hisui_IngoRemembers_3, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_EMMET, PW_Story_Movement_HisuiWalkUp2
	applymovement LOCALID_PW_STORY_HISUI_WARDEN, PW_Story_Movement_HisuiWalkUp2
	waitmovement 0
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_HISUI_EMMET
	removeobject LOCALID_PW_STORY_HISUI_WARDEN
	setflag FLAG_PW_INGO_HOME
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ =============================================================================================
@ The Ruins of Alph, the Ho-Oh chamber: the portal opens (Celebi in the party)

PW_Story_EventScript_HisuiPortal::
	lockall
	setvar VAR_TEMP_9, 1
	special PW_HisuiCelebiInParty
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_HisuiEnd
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playse SE_M_HEAL_BELL
	addobject LOCALID_PW_STORY_HISUI_CELEBI
	playmoncry SPECIES_CELEBI, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_Hisui_CelebiOut, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_CELEBI, PW_Story_Movement_HisuiCelebiSpin
	waitmovement 0
	setvar VAR_0x8004, 4
	special PW_StoryTint
	call PW_Story_EventScript_HisuiShake
	playse SE_M_TELEPORT
	addobject LOCALID_PW_STORY_HISUI_PORTAL
	applymovement OBJ_EVENT_ID_PLAYER, PW_Story_Movement_HisuiStartle
	waitmovement 0
	@ the Hisuian Pokémon burst out and run off
	addobject LOCALID_PW_STORY_HISUI_GROWLITHE
	playmoncry SPECIES_GROWLITHE_HISUI, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_GROWLITHE, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_GROWLITHE
	addobject LOCALID_PW_STORY_HISUI_VOLTORB
	playmoncry SPECIES_VOLTORB_HISUI, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_VOLTORB, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_VOLTORB
	addobject LOCALID_PW_STORY_HISUI_WYRDEER
	playmoncry SPECIES_WYRDEER, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_WYRDEER, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_WYRDEER
	addobject LOCALID_PW_STORY_HISUI_KLEAVOR
	playmoncry SPECIES_KLEAVOR, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_KLEAVOR, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_KLEAVOR
	addobject LOCALID_PW_STORY_HISUI_QWILFISH
	playmoncry SPECIES_QWILFISH_HISUI, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_QWILFISH, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_QWILFISH
	addobject LOCALID_PW_STORY_HISUI_BASCULEGION
	playmoncry SPECIES_BASCULEGION_M, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_HISUI_BASCULEGION, PW_Story_Movement_HisuiRunOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_BASCULEGION
	waitmoncry
	@ Enamorus, last: seen in the Pokédex, then off to roam Sinnoh
	addobject LOCALID_PW_STORY_HISUI_ENAMORUS
	playmoncry SPECIES_ENAMORUS, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_HISUI_ENAMORUS, PW_Story_Movement_HisuiEnamorusCircle
	waitmovement 0
	waitmoncry
	setseenmon SPECIES_ENAMORUS
	msgbox PW_Text_Hisui_Enamorus, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_ENAMORUS, PW_Story_Movement_HisuiEnamorusAway
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_ENAMORUS
	msgbox PW_Text_Hisui_Enamorus_2, MSGBOX_DEFAULT
	closemessage
	special PW_HisuiReleaseEnamorus
	setflag FLAG_PW_HISUI_WILD
	@ Volo, in a hurry
	addobject LOCALID_PW_STORY_HISUI_VOLO
	applymovement LOCALID_PW_STORY_HISUI_VOLO, PW_Story_Movement_HisuiVoloIn
	waitmovement 0
	applymovement OBJ_EVENT_ID_PLAYER, PW_Story_Movement_HisuiStartle
	waitmovement 0
	msgbox PW_Text_Hisui_VoloPast, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_VOLO, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_Hisui_VoloPast_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_VOLO, PW_Story_Movement_HisuiVoloOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_VOLO
	@ the clan leaders
	addobject LOCALID_PW_STORY_HISUI_ADAMAN
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, PW_Story_Movement_HisuiStepDown
	waitmovement 0
	addobject LOCALID_PW_STORY_HISUI_IRIDA
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, PW_Story_Movement_HisuiLookAround
	applymovement LOCALID_PW_STORY_HISUI_IRIDA, PW_Story_Movement_HisuiLookAround
	waitmovement 0
	msgbox PW_Text_Hisui_Clans, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_IRIDA, PW_Story_Movement_HisuiIridaToPlayer
	waitmovement 0
	msgbox PW_Text_Hisui_Clans_2, MSGBOX_DEFAULT
	closemessage
	@ Warden Ingo, last
	addobject LOCALID_PW_STORY_HISUI_INGO
	applymovement LOCALID_PW_STORY_HISUI_INGO, PW_Story_Movement_HisuiSlowInPlace
	waitmovement 0
	playse SE_M_TELEPORT
	removeobject LOCALID_PW_STORY_HISUI_PORTAL
	setvar VAR_0x8004, 0
	special PW_StoryTint
	applymovement LOCALID_PW_STORY_HISUI_CELEBI, PW_Story_Movement_HisuiCelebiBack
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_CELEBI
	msgbox PW_Text_Hisui_IngoArrives, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_INGO, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_Hisui_IngoArrives_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_INGO, PW_Story_Movement_HisuiIngoOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_INGO
	msgbox PW_Text_Hisui_IngoArrives_3, MSGBOX_DEFAULT
	msgbox PW_Text_Hisui_Follow, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_HISUI, 2
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_HISUI_ADAMAN
	removeobject LOCALID_PW_STORY_HISUI_IRIDA
	call PW_Story_EventScript_HisuiFollow
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ Irida walks with the player between the scenes (unless someone else already is)
PW_Story_EventScript_HisuiFollow::
	checkfollowernpc
	goto_if_ne VAR_RESULT, FALSE, PW_Story_EventScript_HisuiReturn
	createfollowernpc OBJ_EVENT_GFX_PW_SIDE_IRIDA, FNPC_ALL_LAND | FNPC_SURF | FNPC_WHITE_OUT, PW_Story_EventScript_HisuiOnTheWay
	return

PW_Story_EventScript_HisuiUnfollow::
	special PW_HisuiFollowerIsIrida
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_HisuiReturn
	destroyfollowernpc
	return

PW_Story_EventScript_HisuiOnTheWay::
	msgbox PW_Text_Hisui_OnTheWay, MSGBOX_NPC
	end

PW_Story_EventScript_HisuiDarkFlash:
	fadescreenspeed FADE_TO_BLACK, 0
	delay 4
	fadescreenspeed FADE_FROM_BLACK, 0
	special PW_SceneRetint
	delay 6
	return

PW_Story_EventScript_HisuiShake::
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 3
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	return

@ =============================================================================================
@ Celestic Town: a shout, then Volo in the elder's house

PW_Story_EventScript_HisuiShout::
	lockall
	setvar VAR_TEMP_9, 1
	playse SE_PIN
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_Hisui_Shout, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

PW_Story_EventScript_HisuiElder::
	lockall
	setvar VAR_TEMP_9, 1
	call PW_Story_EventScript_HisuiUnfollow
	setvar VAR_0x8004, LOCALID_PW_STORY_HISUI_HOUSE_ADAMAN
	setvar VAR_0x8005, LOCALID_PW_STORY_HISUI_HOUSE_IRIDA
	special PW_HisuiPlaceClans
	addobject LOCALID_PW_STORY_HISUI_HOUSE_ADAMAN
	addobject LOCALID_PW_STORY_HISUI_HOUSE_IRIDA
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_Hisui_Elder, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_HOUSE_VOLO, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_Hisui_Elder_2, MSGBOX_DEFAULT
	msgbox PW_Text_Hisui_VoloCelestic_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_VOLO_1, PW_Text_Hisui_VoloCelestic_Defeat
	msgbox PW_Text_Hisui_VoloCelestic_After, MSGBOX_DEFAULT
	closemessage
	playse SE_M_TELEPORT
	fadescreen FADE_TO_WHITE
	removeobject LOCALID_PW_STORY_HISUI_HOUSE_VOLO
	setvar VAR_PW_HISUI, 3
	fadescreen FADE_FROM_WHITE
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_HISUI_HOUSE_ADAMAN, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_HISUI_HOUSE_IRIDA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_Hisui_VoloGone, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_HISUI_HOUSE_ADAMAN
	removeobject LOCALID_PW_STORY_HISUI_HOUSE_IRIDA
	call PW_Story_EventScript_HisuiFollow
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ The elder no longer hands the Azure Flute out (Volo takes it from her shelf); once Arceus is dealt with, the player can
@ bring it back (CelesticTown_House2_EventScript_PtNpc2 comes here first)
PW_Story_EventScript_HisuiElderFlute::
	goto_if_set FLAG_PW_HISUI_ELDER_FLUTE, PW_Story_EventScript_HisuiElderThanks
	goto_if_unset FLAG_SN_DONE_ARCEUS, PW_Story_EventScript_HisuiReturn
	checkitem ITEM_AZURE_FLUTE
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_HisuiReturn
	lock
	faceplayer
	removeitem ITEM_AZURE_FLUTE
	setflag FLAG_PW_HISUI_ELDER_FLUTE
	msgbox PW_Text_Hisui_ElderThanks, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_HisuiElderThanks::
	msgbox PW_Text_Hisui_ElderThanks, MSGBOX_NPC
	end

@ =============================================================================================
@ Spear Pillar: the stairs, Volo (his six, Giratina, Giratina again in its Origin Forme) and Arceus

PW_Story_EventScript_HisuiSpear::
	lockall
	call PW_Story_EventScript_HisuiUnfollow
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playfanfare MUS_RG_POKE_FLUTE
	waitfanfare
	call PW_Story_EventScript_HisuiShake
	playse SE_M_HEAL_BELL
	waitse
	msgbox PW_Text_Hisui_Stairs, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_SPEAR_VOLO, Common_Movement_FaceDown
	waitmovement 0
	setvar VAR_0x8004, LOCALID_PW_STORY_HISUI_SPEAR_ADAMAN
	setvar VAR_0x8005, LOCALID_PW_STORY_HISUI_SPEAR_IRIDA
	special PW_HisuiPlaceClans
	addobject LOCALID_PW_STORY_HISUI_SPEAR_ADAMAN
	addobject LOCALID_PW_STORY_HISUI_SPEAR_IRIDA
	msgbox PW_Text_Hisui_Stairs_2, MSGBOX_DEFAULT
	msgbox PW_Text_Hisui_VoloSpear_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_VOLO_2, PW_Text_Hisui_VoloSixDown
	@ Volo sends Giratina out onto the field
	playse SE_M_PSYBEAM
	fadescreenspeed FADE_TO_BLACK, 0
	addobject LOCALID_PW_STORY_HISUI_GIRATINA
	fadescreenspeed FADE_FROM_BLACK, 1
	playmoncry SPECIES_GIRATINA, CRY_MODE_ENCOUNTER
	call PW_Story_EventScript_HisuiShake
	waitmoncry
	trainerbattle_no_intro TRAINER_PW_VOLO_GIRATINA, PW_Text_Hisui_GiratinaDown
	@ it won't stay down: the light goes out in flashes, the ground shakes, and it rises in its Origin Forme
	call PW_Story_EventScript_HisuiDarkFlash
	call PW_Story_EventScript_HisuiShake
	call PW_Story_EventScript_HisuiDarkFlash
	playse SE_M_EXPLOSION
	fadescreenspeed FADE_TO_BLACK, 0
	removeobject LOCALID_PW_STORY_HISUI_GIRATINA
	addobject LOCALID_PW_STORY_HISUI_GIRATINA_O
	delay 20
	fadescreenspeed FADE_FROM_BLACK, 0
	call PW_Story_EventScript_HisuiShake
	call PW_Story_EventScript_HisuiDarkFlash
	setvar VAR_0x8004, 6
	special PW_StoryTint
	playmoncry SPECIES_GIRATINA_ORIGIN, CRY_MODE_ENCOUNTER
	call PW_Story_EventScript_HisuiShake
	waitmoncry
	msgbox PW_Text_Hisui_GiratinaRises, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 0
	special PW_StoryTint
	trainerbattle_no_intro TRAINER_PW_VOLO_GIRATINA_ORIGIN, PW_Text_Hisui_VoloSpear_Defeat
	@ Giratina's gone back to its world
	playse SE_M_HAZE
	fadescreenspeed FADE_TO_BLACK, 1
	removeobject LOCALID_PW_STORY_HISUI_GIRATINA_O
	fadescreenspeed FADE_FROM_BLACK, 1
	msgbox PW_Text_Hisui_VoloSpear_After, MSGBOX_DEFAULT
	closemessage
	@ Arceus comes down the stairs
	playmoncry SPECIES_ARCEUS, CRY_MODE_ENCOUNTER
	call PW_Story_EventScript_HisuiShake
	waitmoncry
	addobject LOCALID_PW_STORY_HISUI_ARCEUS
	applymovement LOCALID_PW_STORY_HISUI_ARCEUS, PW_Story_Movement_HisuiArceusDown
	waitmovement 0
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_HISUI_SPEAR_ADAMAN, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_HISUI_SPEAR_IRIDA, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_HISUI_SPEAR_VOLO, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_Hisui_Judgment, MSGBOX_DEFAULT
	closemessage
	@ Judgment
	playse SE_M_HYPER_BEAM
	fadescreenspeed FADE_TO_WHITE, 0
	fadescreenspeed FADE_FROM_WHITE, 0
	call PW_Story_EventScript_HisuiShake
	fadescreenspeed FADE_TO_WHITE, 0
	fadescreenspeed FADE_FROM_WHITE, 0
	fadescreenspeed FADE_TO_WHITE, 0
	removeobject LOCALID_PW_STORY_HISUI_SPEAR_VOLO
	setvar VAR_PW_HISUI, 4
	fadescreenspeed FADE_FROM_WHITE, 0
	playse SE_SHINY
	msgbox PW_Text_Hisui_Judgment_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_ARCEUS, PW_Story_Movement_HisuiArceusUp
	waitmovement 0
	removeobject LOCALID_PW_STORY_HISUI_ARCEUS
	additem ITEM_AZURE_FLUTE
	setflag PW_FLAG_AZURE_FLUTE
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Text_Hisui_Flute, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_HISUI_SPEAR_ADAMAN
	removeobject LOCALID_PW_STORY_HISUI_SPEAR_IRIDA
	call PW_Story_EventScript_HisuiFollow
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ =============================================================================================
@ The Ruins of Alph: going home, and the daily portal to the past

PW_Story_EventScript_HisuiGoingHome::
	lockall
	setvar VAR_TEMP_9, 1
	special PW_HisuiCelebiInParty
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_HisuiNeedCelebi
	call PW_Story_EventScript_HisuiUnfollow
	setvar VAR_0x8004, LOCALID_PW_STORY_HISUI_ADAMAN
	setvar VAR_0x8005, LOCALID_PW_STORY_HISUI_IRIDA
	special PW_HisuiPlaceClans
	addobject LOCALID_PW_STORY_HISUI_ADAMAN
	addobject LOCALID_PW_STORY_HISUI_IRIDA
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_HISUI_IRIDA, Common_Movement_FaceUp
	waitmovement 0
	playse SE_M_HEAL_BELL
	addobject LOCALID_PW_STORY_HISUI_CELEBI
	playmoncry SPECIES_CELEBI, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_PW_STORY_HISUI_CELEBI, PW_Story_Movement_HisuiCelebiSpin
	waitmovement 0
	setvar VAR_0x8004, 4
	special PW_StoryTint
	call PW_Story_EventScript_HisuiShake
	playse SE_M_TELEPORT
	addobject LOCALID_PW_STORY_HISUI_PORTAL
	msgbox PW_Text_Hisui_GoingHome, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox PW_Text_Hisui_GoingHome_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, PW_Story_Movement_HisuiWalkUp2
	applymovement LOCALID_PW_STORY_HISUI_IRIDA, PW_Story_Movement_HisuiWalkUp2
	waitmovement 0
	playse SE_M_TELEPORT
	fadescreen FADE_TO_WHITE
	removeobject LOCALID_PW_STORY_HISUI_ADAMAN
	removeobject LOCALID_PW_STORY_HISUI_IRIDA
	removeobject LOCALID_PW_STORY_HISUI_PORTAL
	removeobject LOCALID_PW_STORY_HISUI_CELEBI
	setflag FLAG_PW_HISUI_DONE
	setflag FLAG_PW_HISUI_PAST_DAILY
	setvar VAR_PW_HISUI, 5
	setvar VAR_0x8004, 0
	special PW_StoryTint
	fadescreen FADE_FROM_WHITE
	releaseall
	end

PW_Story_EventScript_HisuiNeedCelebi::
	msgbox PW_Text_Hisui_NeedCelebi, MSGBOX_DEFAULT
	releaseall
	end

PW_Story_EventScript_HisuiPastPortal::
	lockall
	msgbox PW_Text_Hisui_PortalHint, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Story_EventScript_HisuiEnd
	closemessage
	playse SE_M_TELEPORT
	fadescreen FADE_TO_WHITE
	removeobject LOCALID_PW_STORY_HISUI_PORTAL
	setvar VAR_0x8004, LOCALID_PW_STORY_HISUI_ADAMAN
	setvar VAR_0x8005, LOCALID_PW_STORY_HISUI_IRIDA
	special PW_HisuiPlaceClans
	addobject LOCALID_PW_STORY_HISUI_ADAMAN
	addobject LOCALID_PW_STORY_HISUI_IRIDA
	fadescreen FADE_FROM_WHITE
	setvar VAR_0x8004, 5
	special PW_StoryTint
	applymovement LOCALID_PW_STORY_HISUI_ADAMAN, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_HISUI_IRIDA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_Hisui_PastHello, MSGBOX_DEFAULT
	msgbox PW_Text_Hisui_PastClans_Intro, MSGBOX_DEFAULT
	closemessage
	trainerbattle_two_trainers_sn TRAINER_PW_IRIDA, PW_Text_Hisui_PastClans_Defeat, TRAINER_PW_ADAMAN, PW_Text_Hisui_PastClans_After
	setflag FLAG_PW_HISUI_PAST_DAILY
	playse SE_M_TELEPORT
	fadescreen FADE_TO_WHITE
	removeobject LOCALID_PW_STORY_HISUI_ADAMAN
	removeobject LOCALID_PW_STORY_HISUI_IRIDA
	setvar VAR_0x8004, 0
	special PW_StoryTint
	fadescreen FADE_FROM_WHITE
	releaseall
	end

@ =============================================================================================
@ movements

PW_Story_Movement_HisuiEllipsis:
	emote_question_mark
	delay_16
	step_end

PW_Story_Movement_HisuiRightEllipsis:
	face_right
	emote_question_mark
	step_end

PW_Story_Movement_HisuiSeeHop:
	emote_exclamation_mark
	jump_in_place_down
	step_end

PW_Story_Movement_HisuiHopHopLeft:
	jump_in_place_left
	jump_in_place_left
	walk_left
	face_left
	step_end

PW_Story_Movement_HisuiWalkUp2:
	face_up
	walk_up
	walk_up
	step_end

PW_Story_Movement_HisuiCelebiSpin:
	walk_up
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
	step_end

PW_Story_Movement_HisuiCelebiBack:
	walk_fast_down
	step_end

PW_Story_Movement_HisuiStartle:
	emote_exclamation_mark
	delay_16
	step_end

PW_Story_Movement_HisuiEnamorusCircle:
	walk_faster_down
	walk_faster_left
	walk_faster_up
	walk_faster_right
	walk_faster_right
	walk_faster_down
	walk_faster_left
	face_down
	step_end

PW_Story_Movement_HisuiEnamorusAway:
	walk_faster_down
	walk_faster_down
	walk_faster_down
	walk_faster_down
	step_end

PW_Story_Movement_HisuiRunOut:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

PW_Story_Movement_HisuiVoloIn:
	walk_fast_down
	walk_fast_down
	step_end

PW_Story_Movement_HisuiVoloOut:
	walk_fast_down
	walk_fast_down
	step_end

PW_Story_Movement_HisuiStepDown:
	walk_down
	step_end

PW_Story_Movement_HisuiLookAround:
	face_left
	delay_16
	face_right
	delay_16
	face_down
	step_end

PW_Story_Movement_HisuiIridaToPlayer:
	walk_right
	walk_down
	walk_down
	face_left
	step_end

PW_Story_Movement_HisuiSlowInPlace:
	walk_in_place_slow_down
	walk_in_place_slow_down
	step_end

PW_Story_Movement_HisuiIngoOut:
	walk_slow_right
	walk_slow_right
	walk_slow_down
	walk_slow_down
	walk_slow_down
	walk_slow_down
	step_end

PW_Story_Movement_HisuiArceusDown:
	walk_slow_down
	walk_slow_down
	step_end

PW_Story_Movement_HisuiArceusUp:
	walk_slow_up
	walk_slow_up
	step_end
