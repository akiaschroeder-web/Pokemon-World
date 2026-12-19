@ Pokémon World: the Paldea story in later Unova (tools/pokemon_world/paldea_script). The text is PW_Text_Paldea*
@ (pw_paldea_text.inc, generated); the people and triggers are placed by tools/pokemon_world/story_world.py; the C
@ side is src/pw_story.c.

@ =============================================================================================
@ Part 1: the Castelia docks (Castelia's harbour pier, zone 37)

PW_Story_EventScript_PaldeaDocksMabosstiff::
	lockall
	playmoncry SPECIES_MABOSSTIFF, CRY_MODE_NORMAL
	waitmoncry
	goto PW_Story_EventScript_PaldeaDocksStart

PW_Story_EventScript_PaldeaDocks::
	lockall
PW_Story_EventScript_PaldeaDocksStart:
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Hello, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, PW_Story_Movement_NodExclaim
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Hello_2, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaDocks_Penny, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Penny_2, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaDocks_Story, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_ARVEN, Common_Movement_FacePlayer
	playmoncry SPECIES_MABOSSTIFF, CRY_MODE_NORMAL
	waitmoncry
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Attack, MSGBOX_DEFAULT
	closemessage
	@ the Pokémon from the ship are loose in Unova
	setflag FLAG_PW_PALDEA_WILD
	playse SE_PIN
	msgbox PW_Text_PaldeaDocks_Wild, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Starter, MSGBOX_DEFAULT
PW_Story_EventScript_PaldeaPick:
	message PW_Text_PaldeaStarterWhich
	waitmessage
	dynmultichoice 18, 2, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_PaldeaSprigatito, PW_Text_PaldeaFuecoco, PW_Text_PaldeaQuaxly
	copyvar VAR_0x8004, VAR_RESULT
	special PW_PaldeaPickStarter
	showmonpic VAR_0x8005, 10, 3
	playmoncry VAR_0x8005, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_PaldeaStarterSure, MSGBOX_YESNO
	hidemonpic
	goto_if_eq VAR_RESULT, NO, PW_Story_EventScript_PaldeaPick
	special PW_StoryBandLevel
	givemon VAR_0x8005, VAR_RESULT
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Text_PaldeaDocks_StarterGot, MSGBOX_DEFAULT
	waitfanfare
	msgbox PW_Text_PaldeaDocks_TeraOrb, MSGBOX_DEFAULT
	giveitem ITEM_TERA_ORB
	setflag FLAG_PW_PALDEA_STARTER
	closemessage
	@ two Neo Team Plasma grunts come down the pier with a crate from the ship
	addobject LOCALID_PW_STORY_DOCKS_GRUNT_A
	addobject LOCALID_PW_STORY_DOCKS_GRUNT_B
	addobject LOCALID_PW_STORY_DOCKS_CRATE
	applymovement LOCALID_PW_STORY_DOCKS_PENNY, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_STORY_DOCKS_PENNY, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_DOCKS_ARVEN, Common_Movement_FaceUp
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Spotted, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_GRUNT_A, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_DOCKS_GRUNT_B, Common_Movement_ExclamationMark
	waitmovement 0
	playse SE_M_STRENGTH
	waitse
	msgbox PW_Text_PaldeaDocks_Spotted_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_NemonaAsks, MSGBOX_DEFAULT
	closemessage
PW_Story_EventScript_PaldeaDocksBattle:
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	waitstate
	goto_if_ne VAR_RESULT, 0, PW_Story_EventScript_PaldeaDocksMulti
	special LoadPlayerParty
	goto PW_Story_EventScript_PaldeaDocksBattle
PW_Story_EventScript_PaldeaDocksMulti:
	special PW_PaldeaNemonaDocks
	switch VAR_RESULT
	case PARTNER_PW_PALDEA_NEMONA_DOCKS_2, PW_Story_EventScript_PaldeaDocksMulti2
	case PARTNER_PW_PALDEA_NEMONA_DOCKS_3, PW_Story_EventScript_PaldeaDocksMulti3
	multi_2_vs_2 TRAINER_PW_PALDEA_PLASMA_DOCKS_A, PW_Text_PaldeaDocks_GruntA_Defeat, TRAINER_PW_PALDEA_PLASMA_DOCKS_B, PW_Text_PaldeaDocks_GruntB_Defeat, PARTNER_PW_PALDEA_NEMONA_DOCKS_1
	goto PW_Story_EventScript_PaldeaDocksResult
PW_Story_EventScript_PaldeaDocksMulti2:
	multi_2_vs_2 TRAINER_PW_PALDEA_PLASMA_DOCKS_A, PW_Text_PaldeaDocks_GruntA_Defeat, TRAINER_PW_PALDEA_PLASMA_DOCKS_B, PW_Text_PaldeaDocks_GruntB_Defeat, PARTNER_PW_PALDEA_NEMONA_DOCKS_2
	goto PW_Story_EventScript_PaldeaDocksResult
PW_Story_EventScript_PaldeaDocksMulti3:
	multi_2_vs_2 TRAINER_PW_PALDEA_PLASMA_DOCKS_A, PW_Text_PaldeaDocks_GruntA_Defeat, TRAINER_PW_PALDEA_PLASMA_DOCKS_B, PW_Text_PaldeaDocks_GruntB_Defeat, PARTNER_PW_PALDEA_NEMONA_DOCKS_3
PW_Story_EventScript_PaldeaDocksResult:
	switch VAR_RESULT
	case 1, PW_Story_EventScript_PaldeaDocksWon
	goto PW_Story_EventScript_LostMulti

PW_Story_EventScript_PaldeaDocksWon:
	msgbox PW_Text_PaldeaDocks_GruntA_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaDocks_GruntB_After, MSGBOX_DEFAULT
	closemessage
	@ the grunts run back up the pier and are gone; the crate stays
	applymovement LOCALID_PW_STORY_DOCKS_GRUNT_A, PW_Story_Movement_RunUp6
	applymovement LOCALID_PW_STORY_DOCKS_GRUNT_B, PW_Story_Movement_RunUp6
	waitmovement 0
	removeobject LOCALID_PW_STORY_DOCKS_GRUNT_A
	removeobject LOCALID_PW_STORY_DOCKS_GRUNT_B
	applymovement LOCALID_PW_STORY_DOCKS_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Tracker, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Plan, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DOCKS_ARVEN, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox PW_Text_PaldeaDocks_Plan_2, MSGBOX_DEFAULT
	giveitem ITEM_SITRUS_BERRY, 5
	msgbox PW_Text_PaldeaDocks_Received, MSGBOX_DEFAULT
	closemessage
	@ the trio leave up the pier together
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_DOCKS_NEMONA
	removeobject LOCALID_PW_STORY_DOCKS_PENNY
	removeobject LOCALID_PW_STORY_DOCKS_ARVEN
	removeobject LOCALID_PW_STORY_DOCKS_MABOSSTIFF
	removeobject LOCALID_PW_STORY_DOCKS_CRATE
	setvar VAR_PW_PALDEA_STATE, 1
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ =============================================================================================
@ Part 2: the Tera trail (seven stops, any order; Lacunosa last)

@ a single battle started by a scene (the Trainer doesn't walk up)
	.macro pw_story_battle trainer:req, intro_text:req, lose_text:req, event_script:req
	trainerbattle LOCALID_NONE, \trainer, \intro_text, \lose_text, \event_script, LOCALID_NONE, TRAINER_NONE, NULL, NULL, NULL, NULL, NULL, FALSE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE
	.endm

@ the stop's Tera Pokémon (VAR_0x8004 = the stop) appears beside them, glowing, and is battled
PW_Story_EventScript_TeraBattle:
	playse SE_SHINY
	playmoncry VAR_0x8005, CRY_MODE_NORMAL
	waitmoncry
	return
PW_Story_EventScript_TeraFight:
	special PW_PaldeaTeraStop
	dowildbattle
	special PW_StoryWildTeraEnd
	return

@ the stop is done: whoever was there leaves
PW_Story_EventScript_StopDone:
	fadescreen FADE_TO_BLACK
	fadescreen FADE_FROM_BLACK
	return

PW_Story_EventScript_PaldeaVirbank::
	lockall
	applymovement LOCALID_PW_STORY_VIRBANK_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaVirbank_Penny, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_STORY_VIRBANK_MON
	setvar VAR_0x8005, SPECIES_WOOPER_PALDEA
	call PW_Story_EventScript_TeraBattle
	msgbox PW_Text_PaldeaVirbank_Wooper, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 0
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_VIRBANK_MON
	msgbox PW_Text_PaldeaVirbank_After, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_VIRBANK
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_VIRBANK_PENNY
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaNimbasa::
	lockall
	addobject LOCALID_PW_STORY_NIMBASA_MON
	setvar VAR_0x8005, SPECIES_PAWMOT
	call PW_Story_EventScript_TeraBattle
	applymovement LOCALID_PW_STORY_NIMBASA_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaNimbasa_Nemona, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 1
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_NIMBASA_MON
	applymovement LOCALID_PW_STORY_NIMBASA_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaNimbasa_Ready, MSGBOX_DEFAULT
	closemessage
	special PW_PaldeaNemonaTrainer
	switch VAR_RESULT
	case TRAINER_PW_PALDEA_NEMONA_1B, PW_Story_EventScript_PaldeaNimbasaB
	case TRAINER_PW_PALDEA_NEMONA_1C, PW_Story_EventScript_PaldeaNimbasaC
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_1A, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaNimbasaWon
PW_Story_EventScript_PaldeaNimbasaB:
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_1B, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaNimbasaWon
PW_Story_EventScript_PaldeaNimbasaC:
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_1C, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaNimbasaWon
PW_Story_EventScript_PaldeaNimbasaWon::
	msgbox PW_Text_PaldeaNimbasa_Nemona_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaNimbasa_After, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_NIMBASA
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_NIMBASA_NEMONA
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaDriftveil::
	lockall
	applymovement LOCALID_PW_STORY_DRIFTVEIL_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDriftveil_Arven, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_STORY_DRIFTVEIL_MON
	setvar VAR_0x8005, SPECIES_GARGANACL
	call PW_Story_EventScript_TeraBattle
	setvar VAR_0x8004, 2
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_DRIFTVEIL_MON
	applymovement LOCALID_PW_STORY_DRIFTVEIL_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDriftveil_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_DRIFTVEIL_ARVEN, Common_Movement_FaceRight
	waitmovement 0
	playmoncry SPECIES_MABOSSTIFF, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_PW_STORY_DRIFTVEIL_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaDriftveil_After_2, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_DRIFTVEIL
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_DRIFTVEIL_ARVEN
	removeobject LOCALID_PW_STORY_DRIFTVEIL_MABOSSTIFF
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaMistralton::
	lockall
	applymovement LOCALID_PW_STORY_MISTRALTON_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaMistralton_Penny, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_STORY_MISTRALTON_MON
	setvar VAR_0x8005, SPECIES_BOMBIRDIER
	setvar VAR_0x8006, 2
	special ShakeCamera
	call PW_Story_EventScript_TeraBattle
	setvar VAR_0x8004, 3
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_MISTRALTON_MON
	msgbox PW_Text_PaldeaMistralton_After, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_MISTRALTON
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_MISTRALTON_PENNY
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaOpelucid::
	lockall
	applymovement LOCALID_PW_STORY_OPELUCID_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaOpelucid_Penny, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_STORY_OPELUCID_MON
	applymovement LOCALID_PW_STORY_OPELUCID_MON, PW_Story_Movement_JumpRight
	waitmovement 0
	setvar VAR_0x8005, SPECIES_TINKATON
	call PW_Story_EventScript_TeraBattle
	setvar VAR_0x8004, 4
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_OPELUCID_MON
	applymovement LOCALID_PW_STORY_OPELUCID_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaOpelucid_Ready, MSGBOX_DEFAULT
	closemessage
	pw_story_battle TRAINER_PW_PALDEA_PENNY_1, PW_Text_PaldeaOpelucid_Penny_Intro, PW_Text_PaldeaOpelucid_Penny_Defeat, PW_Story_EventScript_PaldeaOpelucidWon
PW_Story_EventScript_PaldeaOpelucidWon::
	msgbox PW_Text_PaldeaOpelucid_Penny_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaOpelucid_After, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_OPELUCID
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_OPELUCID_PENNY
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaHumilau::
	lockall
	applymovement LOCALID_PW_STORY_HUMILAU_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaHumilau_Arven, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_HUMILAU_ARVEN, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_PaldeaHumilau_Arven_2, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 1
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	addobject LOCALID_PW_STORY_HUMILAU_MON
	setvar VAR_0x8005, SPECIES_DONDOZO
	call PW_Story_EventScript_TeraBattle
	setvar VAR_0x8004, 5
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_HUMILAU_MON
	applymovement LOCALID_PW_STORY_HUMILAU_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaHumilau_Ready, MSGBOX_DEFAULT
	closemessage
	pw_story_battle TRAINER_PW_PALDEA_ARVEN_1, PW_Text_PaldeaHumilau_Arven_Intro, PW_Text_PaldeaHumilau_Arven_Defeat, PW_Story_EventScript_PaldeaHumilauWon
PW_Story_EventScript_PaldeaHumilauWon::
	msgbox PW_Text_PaldeaHumilau_Arven_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaHumilau_After, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_HUMILAU
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_HUMILAU_ARVEN
	removeobject LOCALID_PW_STORY_HUMILAU_MABOSSTIFF
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Story_EventScript_PaldeaLacunosa::
	lockall
	applymovement LOCALID_PW_STORY_LACUNOSA_NEMONA, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_LACUNOSA_PENNY, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_LACUNOSA_ARVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaLacunosa_Trio, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_STORY_LACUNOSA_MON
	applymovement LOCALID_PW_STORY_LACUNOSA_MON, PW_Story_Movement_WalkSlowUp
	waitmovement 0
	setvar VAR_0x8005, SPECIES_KINGAMBIT
	call PW_Story_EventScript_TeraBattle
	setvar VAR_0x8004, 6
	call PW_Story_EventScript_TeraFight
	removeobject LOCALID_PW_STORY_LACUNOSA_MON
	msgbox PW_Text_PaldeaLacunosa_After, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_LACUNOSA_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaLacunosa_After_2, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_PALDEA_STOP_LACUNOSA
	setvar VAR_PW_PALDEA_STATE, 2
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_LACUNOSA_NEMONA
	removeobject LOCALID_PW_STORY_LACUNOSA_PENNY
	removeobject LOCALID_PW_STORY_LACUNOSA_ARVEN
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ =============================================================================================
@ Part 3: Giant Chasm, and the new ending (Koraidon, Miraidon)

@ while Black 2's chasm story runs (the Frigate's crater): the camp waits
PW_Story_EventScript_PaldeaChasmWait::
	lock
	faceplayer
	goto_if_set FLAG_PW_PALDEA_CHASM_WAITED, PW_Story_EventScript_PaldeaChasmWaitRepeat
	msgbox PW_Text_PaldeaChasm_Wait, MSGBOX_DEFAULT
	setflag FLAG_PW_PALDEA_CHASM_WAITED
	release
	end
PW_Story_EventScript_PaldeaChasmWaitRepeat:
	msgbox PW_Text_PaldeaChasm_WaitRepeat, MSGBOX_DEFAULT
	release
	end

@ the Tera crystal at the crater's centre glints
PW_Story_EventScript_CrystalSparkle:
	playse SE_SHINY
	dofieldeffectsparkle 51, 44, 0
	waitfieldeffect FLDEFF_SPARKLE
	return

@ AI Sada's outline glitches: she flickers in and out
PW_Story_EventScript_SadaFlicker:
	setvar VAR_0x8004, 3
	special PW_StoryTint
	playse SE_M_TELEPORT
	hideobjectat LOCALID_PW_STORY_CHASM_SADA, MAP_UNOVA2_GIANT_CHASM_Z232
	delay 4
	showobjectat LOCALID_PW_STORY_CHASM_SADA, MAP_UNOVA2_GIANT_CHASM_Z232
	delay 6
	hideobjectat LOCALID_PW_STORY_CHASM_SADA, MAP_UNOVA2_GIANT_CHASM_Z232
	delay 3
	showobjectat LOCALID_PW_STORY_CHASM_SADA, MAP_UNOVA2_GIANT_CHASM_Z232
	setvar VAR_0x8004, 0
	special PW_StoryTint
	delay 8
	return

@ the camp at the crater's centre: the vortex (state 2), then the camp's talk
PW_Story_EventScript_PaldeaChasmCamp::
	lockall
	call_if_set FLAG_PWFR_FINISHED, PW_Frontier_EventScript_CampAgain   @ Pokémon World: once, after the Frontier story
	goto_if_ge VAR_PW_PALDEA_STATE, 3, PW_Story_EventScript_PaldeaCampTalk
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Return, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, Common_Movement_FaceRight
	applymovement LOCALID_PW_STORY_CHASM_PENNY, Common_Movement_FaceRight
	applymovement LOCALID_PW_STORY_CHASM_ARVEN, Common_Movement_FaceLeft
	waitmovement 0
	call PW_Story_EventScript_CrystalSparkle
	msgbox PW_Text_PaldeaChasm_Crystal, MSGBOX_DEFAULT
	closemessage
	@ the light folds inward; a vortex opens above the crystal
	setvar VAR_0x8004, 1
	special PW_StoryTint
	playse SE_M_NIGHTMARE
	setvar VAR_0x8004, 0
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 10
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	call PW_Story_EventScript_CrystalSparkle
	msgbox PW_Text_PaldeaChasm_Vortex, MSGBOX_DEFAULT
	closemessage
	@ Paradox Pokémon burst out and scatter into the forest
	addobject LOCALID_PW_STORY_CHASM_TUSK
	playmoncry SPECIES_GREAT_TUSK, CRY_MODE_ENCOUNTER
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 6
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	waitmoncry
	applymovement LOCALID_PW_STORY_CHASM_TUSK, PW_Story_Movement_RunDown4
	addobject LOCALID_PW_STORY_CHASM_MANE
	playmoncry SPECIES_FLUTTER_MANE, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_CHASM_MANE, PW_Story_Movement_RunLeft4
	waitmovement LOCALID_PW_STORY_CHASM_MANE
	waitmovement LOCALID_PW_STORY_CHASM_TUSK
	waitmoncry
	removeobject LOCALID_PW_STORY_CHASM_TUSK
	removeobject LOCALID_PW_STORY_CHASM_MANE
	setflag FLAG_PW_PALDEA_PARADOX
	msgbox PW_Text_PaldeaChasm_Paradox, MSGBOX_DEFAULT
	closemessage
	@ AI Sada steps out of the light, glitching
	setvar VAR_PW_PALDEA_STATE, 3
	addobject LOCALID_PW_STORY_CHASM_SADA
	call PW_Story_EventScript_SadaFlicker
	applymovement LOCALID_PW_STORY_CHASM_SADA, Common_Movement_Delay48
	waitmovement 0
	applymovement LOCALID_PW_STORY_CHASM_SADA, Common_Movement_QuestionMark
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Sada, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_MABOSSTIFF, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_PaldeaChasm_Arven, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_ARVEN, PW_Story_Movement_StepBackRight
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Arven_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Explain, MSGBOX_DEFAULT
	closemessage
	call PW_Story_EventScript_SadaFlicker
	msgbox PW_Text_PaldeaChasm_Attack, MSGBOX_DEFAULT
	closemessage
	pw_story_battle TRAINER_PW_PALDEA_AI_SADA, PW_Text_PaldeaChasm_AiSada_Intro, PW_Text_PaldeaChasm_AiSada_Defeat, PW_Story_EventScript_PaldeaSadaWon
PW_Story_EventScript_PaldeaSadaWon::
	setflag FLAG_PW_PALDEA_SADA_BEATEN
	msgbox PW_Text_PaldeaChasm_AiSada_After, MSGBOX_DEFAULT
	closemessage
	playse SE_PIN
	applymovement LOCALID_PW_STORY_CHASM_SADA, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Restored, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_MABOSSTIFF, PW_Story_Movement_ToSada
	waitmovement 0
	playmoncry SPECIES_MABOSSTIFF, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_PaldeaChasm_ArvenTalks, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_ARVEN, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_ArvenTalks_2, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_ARVEN, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_Next, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_SADA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_PaldeaChasm_ScarletBook, MSGBOX_DEFAULT
	additem ITEM_SCARLET_BOOK
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, PW_Story_Movement_HopOnce
	waitmovement 0
	call PW_Story_EventScript_CrystalSparkle
	msgbox PW_Text_PaldeaChasm_Thanks, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special HealPlayerParty
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ the camp after (state 3): Nemona reacts to Koraidon / Miraidon, then offers her daily battle; the others thank you
PW_Story_EventScript_PaldeaCampTalk:
	goto_if_unset FLAG_PW_PALDEA_KORAIDON, PW_Story_EventScript_PaldeaCampNoKoraidon
	goto_if_set FLAG_PW_PALDEA_KORAIDON_CAMP, PW_Story_EventScript_PaldeaCampNoKoraidon
	setflag FLAG_PW_PALDEA_KORAIDON_CAMP
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_CHASM_ARVEN, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_CHASM_SADA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_SideKoraidon_Camp, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, PW_Story_Movement_HopHop
	waitmovement 0
	msgbox PW_Text_SideKoraidon_Camp_2, MSGBOX_DEFAULT
	releaseall
	end
PW_Story_EventScript_PaldeaCampNoKoraidon:
	goto_if_unset FLAG_PW_PALDEA_MIRAIDON, PW_Story_EventScript_PaldeaCampDaily
	goto_if_set FLAG_PW_PALDEA_MIRAIDON_CAMP, PW_Story_EventScript_PaldeaCampDaily
	setflag FLAG_PW_PALDEA_MIRAIDON_CAMP
	applymovement LOCALID_PW_STORY_CHASM_NEMONA, Common_Movement_FacePlayer
	applymovement LOCALID_PW_STORY_CHASM_PENNY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Text_SideMiraidon_Camp, MSGBOX_DEFAULT
	releaseall
	end
PW_Story_EventScript_PaldeaCampDaily:
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	goto_if_set FLAG_PW_PALDEA_NEMONA_DAILY, PW_Story_EventScript_PaldeaCampThanks
	msgbox PW_Text_PaldeaNimbasa_Ready, MSGBOX_DEFAULT
	closemessage
	special PW_PaldeaNemonaTrainer
	addvar VAR_RESULT, 3
	switch VAR_RESULT
	case TRAINER_PW_PALDEA_NEMONA_2B, PW_Story_EventScript_PaldeaCampNemonaB
	case TRAINER_PW_PALDEA_NEMONA_2C, PW_Story_EventScript_PaldeaCampNemonaC
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_2A, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaCampWon
PW_Story_EventScript_PaldeaCampNemonaB:
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_2B, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaCampWon
PW_Story_EventScript_PaldeaCampNemonaC:
	pw_story_battle TRAINER_PW_PALDEA_NEMONA_2C, PW_Text_PaldeaNimbasa_Nemona_Intro, PW_Text_PaldeaNimbasa_Nemona_Defeat, PW_Story_EventScript_PaldeaCampWon
PW_Story_EventScript_PaldeaCampWon::
	setflag FLAG_PW_PALDEA_NEMONA_DAILY
	cleartrainerflag TRAINER_PW_PALDEA_NEMONA_2A
	cleartrainerflag TRAINER_PW_PALDEA_NEMONA_2B
	cleartrainerflag TRAINER_PW_PALDEA_NEMONA_2C
	msgbox PW_Text_PaldeaNimbasa_Nemona_After, MSGBOX_DEFAULT
	releaseall
	end
PW_Story_EventScript_PaldeaCampThanks:
	msgbox PW_Text_PaldeaChasm_Thanks, MSGBOX_DEFAULT
	releaseall
	end

@ the cave: a roar, and Koraidon in its side chamber
PW_Story_EventScript_KoraidonRoar::
	lockall
	setflag FLAG_PW_PALDEA_KORAIDON_ROAR
	playmoncry SPECIES_KORAIDON, CRY_MODE_ENCOUNTER
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	waitmoncry
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_SideKoraidon_Roar, MSGBOX_DEFAULT
	releaseall
	end

PW_Story_EventScript_Koraidon::
	lock
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	playmoncry SPECIES_KORAIDON, CRY_MODE_ENCOUNTER
	applymovement VAR_LAST_TALKED, PW_Story_Movement_HopOnce
	waitmovement 0
	waitmoncry
	msgbox PW_Text_SideKoraidon_Face, MSGBOX_DEFAULT
	closemessage
	setwildbattle SPECIES_KORAIDON, 72
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_ParadoxGone
	setflag FLAG_PW_PALDEA_KORAIDON
	setflag FLAG_PW_PALDEA_DONE
	removeobject VAR_LAST_TALKED
	release
	end
@ knocked out or run from: gone for now, back the next time the player comes in
PW_Story_EventScript_ParadoxGone::
	fadescreen FADE_TO_BLACK
	callnative PW_StaticGone
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_MiraidonRoar::
	lockall
	setflag FLAG_PW_PALDEA_MIRAIDON_ROAR
	playmoncry SPECIES_MIRAIDON, CRY_MODE_ENCOUNTER
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 8
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	waitmoncry
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_SideMiraidon_Roar, MSGBOX_DEFAULT
	releaseall
	end

PW_Story_EventScript_Miraidon::
	lock
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	playmoncry SPECIES_MIRAIDON, CRY_MODE_ENCOUNTER
	waitmoncry
	setwildbattle SPECIES_MIRAIDON, 72
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_ParadoxGone
	setflag FLAG_PW_PALDEA_MIRAIDON
	removeobject VAR_LAST_TALKED
	release
	end

@ Nacrene's museum: Lenora sees the Scarlet Book and gives the Violet Book; otherwise her own talk
PW_Story_EventScript_NacreneLenora::
	goto_if_unset FLAG_PW_PALDEA_SADA_BEATEN, Unova2_NacreneCity_Z17_EventScript_Npc5
	checkitem ITEM_VIOLET_BOOK
	goto_if_eq VAR_RESULT, TRUE, Unova2_NacreneCity_Z17_EventScript_Npc5
	checkitem ITEM_SCARLET_BOOK
	goto_if_eq VAR_RESULT, FALSE, Unova2_NacreneCity_Z17_EventScript_Npc5
	lock
	faceplayer
	msgbox PW_Text_PaldeaLenora_Book, MSGBOX_DEFAULT
	additem ITEM_VIOLET_BOOK
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	release
	end

@ the glimmer above the crystal, with the Violet Book: the future rift
PW_Story_EventScript_PaldeaRift::
	lockall
	setvar VAR_0x8004, 2
	special PW_StoryTint
	playse SE_M_NIGHTMARE
	waitse
	call PW_Story_EventScript_CrystalSparkle
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 10
	setvar VAR_0x8007, 3
	special ShakeCamera
	waitstate
	setvar VAR_0x8004, 0
	special PW_StoryTint
	playmoncry SPECIES_IRON_TREADS, CRY_MODE_ENCOUNTER
	waitmoncry
	playmoncry SPECIES_IRON_BUNDLE, CRY_MODE_NORMAL
	setvar VAR_0x8004, 2
	setvar VAR_0x8005, 2
	setvar VAR_0x8006, 6
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	waitmoncry
	setflag FLAG_PW_PALDEA_FUTURE
	msgbox PW_Text_PaldeaRift_Sada, MSGBOX_DEFAULT
	call PW_Story_EventScript_CrystalSparkle
	releaseall
	end

@ the legendary Paradox Pokémon across Unova: a cry, a start, a static battle; back on re-entry until caught
PW_Story_EventScript_Paradox0::
	setvar VAR_0x8004, 0
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox1::
	setvar VAR_0x8004, 1
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox2::
	setvar VAR_0x8004, 2
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox3::
	setvar VAR_0x8004, 3
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox4::
	setvar VAR_0x8004, 4
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox5::
	setvar VAR_0x8004, 5
	goto PW_Story_EventScript_Paradox
PW_Story_EventScript_Paradox:
	lock
	special PW_ParadoxStatic
	playmoncry VAR_0x8005, CRY_MODE_ENCOUNTER
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	waitmoncry
	msgbox PW_Text_SideParadox_Static, MSGBOX_DEFAULT
	closemessage
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_ParadoxGone
	special PW_ParadoxStaticCaught
	removeobject VAR_LAST_TALKED
	release
	end

PW_Story_Movement_JumpRight:
	jump_in_place_right
	step_end
PW_Story_Movement_WalkSlowUp:
	walk_in_place_slow_up
	step_end
PW_Story_Movement_RunDown4:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end
PW_Story_Movement_RunLeft4:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end
PW_Story_Movement_StepBackRight:
	lock_facing_direction
	walk_right
	unlock_facing_direction
	step_end
PW_Story_Movement_ToSada:
	walk_slow_left
	face_up
	step_end
PW_Story_Movement_HopOnce:
	jump_in_place_down
	step_end
PW_Story_Movement_HopHop:
	jump_in_place_down
	jump_in_place_down
	step_end

@ =============================================================================================
@ Part 4: Geeta's challenge (the Gym Leaders; the League's scenes are below)

PW_Story_EventScript_JuniperCall::
	lockall
	setvar VAR_PW_PALDEA_LEAGUE, 1
	playse SE_POKENAV_CALL
	waitse
	delay 20
	msgbox PW_Text_PaldeaLeague_Call, MSGBOX_DEFAULT
	playse SE_POKENAV_HANG_UP
	releaseall
	end

PW_Story_EventScript_LabGeeta::
	lockall
	setvar VAR_PW_PALDEA_LEAGUE, 2
	applymovement LOCALID_PW_STORY_LAB_GEETA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_PaldeaLeague_Juniper, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaLeague_Geeta, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaLeague_Plan, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_LAB_GEETA
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ a Gym Leader beaten (VAR_0x8004 = the leader): the badge; with all eight, Geeta calls
PW_Story_EventScript_PaldeaBadge:
	special PW_PaldeaBadgeWon
	playfanfare MUS_OBTAIN_BADGE
	waitfanfare
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_PaldeaBadgeEnd
	setvar VAR_PW_PALDEA_LEAGUE, 3
	closemessage
	delay 30
	playse SE_POKENAV_CALL
	waitse
	msgbox PW_Text_PaldeaLeague_GeetaCall, MSGBOX_DEFAULT
	playse SE_POKENAV_HANG_UP
PW_Story_EventScript_PaldeaBadgeEnd:
	return

PW_Story_EventScript_PaldeaKaty::
	lock
	faceplayer
	msgbox PW_Text_PaldeaKaty_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_KATY, PW_Text_PaldeaKaty_Defeat
	msgbox PW_Text_PaldeaKaty_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaKaty_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 0
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaBrassius::
	lock
	faceplayer
	msgbox PW_Text_PaldeaBrassius_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_BRASSIUS, PW_Text_PaldeaBrassius_Defeat
	msgbox PW_Text_PaldeaBrassius_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaBrassius_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 1
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaLarry::
	lock
	faceplayer
	msgbox PW_Text_PaldeaLarry_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_LARRY_GYM, PW_Text_PaldeaLarry_Defeat
	msgbox PW_Text_PaldeaLarry_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaLarry_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 2
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaIono::
	lock
	faceplayer
	msgbox PW_Text_PaldeaIono_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_IONO, PW_Text_PaldeaIono_Defeat
	msgbox PW_Text_PaldeaIono_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaIono_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 3
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaKofu::
	lock
	faceplayer
	msgbox PW_Text_PaldeaKofu_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_KOFU, PW_Text_PaldeaKofu_Defeat
	msgbox PW_Text_PaldeaKofu_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaKofu_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 4
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaRyme::
	lock
	faceplayer
	msgbox PW_Text_PaldeaRyme_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_RYME, PW_Text_PaldeaRyme_Defeat   @ a double battle (her party is set up as one)
	msgbox PW_Text_PaldeaRyme_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaRyme_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 5
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaGrusha::
	lock
	faceplayer
	msgbox PW_Text_PaldeaGrusha_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_GRUSHA, PW_Text_PaldeaGrusha_Defeat
	msgbox PW_Text_PaldeaGrusha_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaGrusha_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 6
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

PW_Story_EventScript_PaldeaTulip::
	lock
	faceplayer
	msgbox PW_Text_PaldeaTulip_Hello, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_TULIP, PW_Text_PaldeaTulip_Defeat
	msgbox PW_Text_PaldeaTulip_After, MSGBOX_DEFAULT
	msgbox PW_Text_PaldeaTulip_Badge, MSGBOX_DEFAULT
	setvar VAR_0x8004, 7
	call PW_Story_EventScript_PaldeaBadge
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	fadescreen FADE_FROM_BLACK
	release
	end

@ ---- Part 4: the League

@ Iris at the gate (before the interview), and again after Geeta
PW_Story_EventScript_GateIris::
	lockall
	applymovement LOCALID_PW_STORY_GATE_IRIS, PW_Story_Movement_HopOnceLeft
	waitmovement 0
	goto_if_set FLAG_PW_PALDEA_LEAGUE_DONE, PW_Story_EventScript_GateIrisAfter
	setflag FLAG_PW_PALDEA_IRIS_GATE
	msgbox PW_Text_PaldeaLeague_Iris, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_GATE_IRIS, PW_Story_Movement_IrisIn
	waitmovement 0
	removeobject LOCALID_PW_STORY_GATE_IRIS
	releaseall
	end
PW_Story_EventScript_GateIrisAfter:
	setflag FLAG_PW_PALDEA_IRIS_AFTER
	msgbox PW_Text_PaldeaChamp_Iris, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_GATE_IRIS, PW_Story_Movement_IrisIn
	waitmovement 0
	removeobject LOCALID_PW_STORY_GATE_IRIS
	releaseall
	end

@ Rika's Champion Assessment: five questions; a wrong answer to 1-4 sends the player outside
PW_Story_EventScript_PaldeaExam::
	lockall
	applymovement LOCALID_PW_STORY_EXAM_RIKA, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_PaldeaExam_Hello, MSGBOX_DEFAULT
	setvar VAR_0x8004, 1
	special PW_PaldeaExamSetup
	message PW_Text_PaldeaExam_Q1
	waitmessage
	dynmultichoice 18, 1, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ExamStr1, PW_Text_ExamStr2, PW_Text_ExamStr3
	goto_if_ne VAR_RESULT, VAR_0x8005, PW_Story_EventScript_PaldeaExamFail
	setvar VAR_0x8004, 2
	special PW_PaldeaExamSetup
	message PW_Text_PaldeaExam_Q2
	waitmessage
	dynmultichoice 18, 1, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ExamStr1, PW_Text_ExamStr2, PW_Text_ExamStr3
	goto_if_ne VAR_RESULT, VAR_0x8005, PW_Story_EventScript_PaldeaExamFail
	setvar VAR_0x8004, 3
	special PW_PaldeaExamSetup
	message PW_Text_PaldeaExam_Q3
	waitmessage
	dynmultichoice 18, 1, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ExamStr1, PW_Text_ExamStr2, PW_Text_ExamStr3
	goto_if_ne VAR_RESULT, VAR_0x8005, PW_Story_EventScript_PaldeaExamFail
	setvar VAR_0x8004, 4
	special PW_PaldeaExamSetup
	message PW_Text_PaldeaExam_Q4
	waitmessage
	dynmultichoice 18, 1, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_PaldeaSprigatito, PW_Text_PaldeaFuecoco, PW_Text_PaldeaQuaxly
	goto_if_ne VAR_RESULT, VAR_0x8005, PW_Story_EventScript_PaldeaExamFail
	message PW_Text_PaldeaExam_Q5
	waitmessage
	dynmultichoice 14, 1, TRUE, 4, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_ExamPokemon, PW_Text_ExamWinning, PW_Text_ExamFriends, PW_Text_ExamStronger
	switch VAR_RESULT
	case 1, PW_Story_EventScript_PaldeaExamA5Winning
	case 2, PW_Story_EventScript_PaldeaExamA5Friends
	case 3, PW_Story_EventScript_PaldeaExamA5Stronger
	msgbox PW_Text_PaldeaExam_A5Pokemon, MSGBOX_DEFAULT
	goto PW_Story_EventScript_PaldeaExamPass
PW_Story_EventScript_PaldeaExamA5Winning:
	msgbox PW_Text_PaldeaExam_A5Winning, MSGBOX_DEFAULT
	goto PW_Story_EventScript_PaldeaExamPass
PW_Story_EventScript_PaldeaExamA5Friends:
	msgbox PW_Text_PaldeaExam_A5Friends, MSGBOX_DEFAULT
	goto PW_Story_EventScript_PaldeaExamPass
PW_Story_EventScript_PaldeaExamA5Stronger:
	msgbox PW_Text_PaldeaExam_A5Stronger, MSGBOX_DEFAULT
PW_Story_EventScript_PaldeaExamPass:
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	msgbox PW_Text_PaldeaExam_Pass, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_PALDEA_LEAGUE, 4
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_STORY_EXAM_RIKA
	addobject LOCALID_PW_STORY_E4_POPPY
	addobject LOCALID_PW_STORY_E4_LARRY
	addobject LOCALID_PW_STORY_E4_RIKA
	addobject LOCALID_PW_STORY_E4_HASSEL
	fadescreen FADE_FROM_BLACK
	releaseall
	end
PW_Story_EventScript_PaldeaExamFail:
	msgbox PW_Text_PaldeaExam_Fail, MSGBOX_DEFAULT
	closemessage
	playse SE_EXIT
	warp MAP_UNOVA2_POKEMON_LEAGUE_Z136, 32, 49
	waitstate
	releaseall
	end

@ Paldea's Elite Four, in any order (VAR_0x8004 = which, PW_PaldeaE4Won); after the four, Geeta takes the centre
PW_Story_EventScript_PaldeaE4Won:
	special PW_PaldeaE4Won
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	goto_if_eq VAR_RESULT, FALSE, PW_Story_EventScript_PaldeaE4WonEnd
	addobject LOCALID_PW_STORY_CHAMP_GEETA
PW_Story_EventScript_PaldeaE4WonEnd:
	fadescreen FADE_FROM_BLACK
	release
	end
PW_Story_EventScript_PaldeaE4Poppy::
	lock
	faceplayer
	msgbox PW_Text_PaldeaE4_Poppy, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_POPPY, PW_Text_PaldeaE4Poppy_Defeat
	cleartrainerflag TRAINER_PW_PALDEA_POPPY
	msgbox PW_Text_PaldeaE4Poppy_After, MSGBOX_DEFAULT
	setvar VAR_0x8004, 0
	goto PW_Story_EventScript_PaldeaE4Won
PW_Story_EventScript_PaldeaE4Larry::
	lock
	faceplayer
	msgbox PW_Text_PaldeaE4_Larry, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_LARRY_E4, PW_Text_PaldeaE4Larry_Defeat
	cleartrainerflag TRAINER_PW_PALDEA_LARRY_E4
	msgbox PW_Text_PaldeaE4Larry_After, MSGBOX_DEFAULT
	setvar VAR_0x8004, 1
	goto PW_Story_EventScript_PaldeaE4Won
PW_Story_EventScript_PaldeaE4Rika::
	lock
	faceplayer
	msgbox PW_Text_PaldeaE4_Rika, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_RIKA, PW_Text_PaldeaE4Rika_Defeat
	cleartrainerflag TRAINER_PW_PALDEA_RIKA
	msgbox PW_Text_PaldeaE4Rika_After, MSGBOX_DEFAULT
	setvar VAR_0x8004, 2
	goto PW_Story_EventScript_PaldeaE4Won
PW_Story_EventScript_PaldeaE4Hassel::
	lock
	faceplayer
	msgbox PW_Text_PaldeaE4_Hassel, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_HASSEL, PW_Text_PaldeaE4Hassel_Defeat
	cleartrainerflag TRAINER_PW_PALDEA_HASSEL
	msgbox PW_Text_PaldeaE4Hassel_After, MSGBOX_DEFAULT
	setvar VAR_0x8004, 3
	goto PW_Story_EventScript_PaldeaE4Won

PW_Story_EventScript_PaldeaGeeta::
	lock
	faceplayer
	msgbox PW_Text_PaldeaChamp_Speech, MSGBOX_DEFAULT
	closemessage
	trainerbattle_no_intro TRAINER_PW_PALDEA_GEETA, PW_Text_PaldeaChampGeeta_Defeat
	cleartrainerflag TRAINER_PW_PALDEA_GEETA
	msgbox PW_Text_PaldeaChampGeeta_After, MSGBOX_DEFAULT
	goto_if_set FLAG_PW_PALDEA_LEAGUE_DONE, PW_Story_EventScript_PaldeaGeetaAgain
	msgbox PW_Text_PaldeaChamp_After, MSGBOX_DEFAULT
	special PW_PaldeaGiveChampionRibbon
	playfanfare MUS_OBTAIN_BADGE
	message PW_Text_PaldeaChamp_Ribbon
	waitfanfare
	waitmessage
	waitbuttonpress
PW_Story_EventScript_PaldeaGeetaAgain:
	closemessage
	setflag FLAG_PW_PALDEA_LEAGUE_DONE
	special HealPlayerParty
	fadescreen FADE_TO_BLACK
	playse SE_EXIT
	warp MAP_UNOVA2_POKEMON_LEAGUE_Z136, 32, 49
	waitstate
	release
	end

@ the attendant by the entrance: which League's rooms
PW_Story_EventScript_LeagueAttendant::
	lock
	faceplayer
	message PW_Text_PaldeaLeague_Attendant
	waitmessage
	dynmultichoice 15, 1, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Text_LeagueUnova, PW_Text_LeaguePaldea, PW_Text_LeagueNeverMind
	switch VAR_RESULT
	case 0, PW_Story_EventScript_LeagueUnova
	case 1, PW_Story_EventScript_LeaguePaldea
	release
	end
PW_Story_EventScript_LeagueUnova:
	setvar VAR_PW_LEAGUE_MODE, 0
	msgbox PW_Text_PaldeaLeague_AttendantUnova, MSGBOX_DEFAULT
	release
	end
PW_Story_EventScript_LeaguePaldea:
	setvar VAR_PW_LEAGUE_MODE, 1
	msgbox PW_Text_PaldeaLeague_AttendantPaldea, MSGBOX_DEFAULT
	release
	end

PW_Text_ExamStr1:
	.string "{STR_VAR_1}$"
PW_Text_ExamStr2:
	.string "{STR_VAR_2}$"
PW_Text_ExamStr3:
	.string "{STR_VAR_3}$"
PW_Text_ExamPokemon:
	.string "My Pokémon$"
PW_Text_ExamWinning:
	.string "Winning$"
PW_Text_ExamFriends:
	.string "My friends$"
PW_Text_ExamStronger:
	.string "Getting stronger$"
PW_Text_LeagueUnova:
	.string "Unova's League$"
PW_Text_LeaguePaldea:
	.string "Paldea's League$"
PW_Text_LeagueNeverMind:
	.string "Never mind$"

PW_Story_Movement_HopOnceLeft:
	jump_in_place_left
	step_end
PW_Story_Movement_IrisIn:
	walk_left
	walk_left
	walk_up
	walk_up
	step_end

@ a lost multi battle: back to the last Pokémon Center (the scene waits to be tried again)
PW_Story_EventScript_LostMulti:
	fadescreen FADE_TO_BLACK
	special SetCB2WhiteOut
	waitstate
	end

PW_Story_Movement_NodExclaim:
	walk_in_place_faster_down
	emote_exclamation_mark
	step_end

PW_Story_Movement_RunUp6:
	walk_faster_up
	walk_faster_up
	walk_faster_up
	walk_faster_up
	walk_faster_up
	walk_faster_up
	step_end

PW_Text_PaldeaStarterWhich:
	.string "Which Pokémon will you take?$"
PW_Text_PaldeaStarterSure:
	.string "So, {STR_VAR_1} is your choice?$"
PW_Text_PaldeaSprigatito:
	.string "SPRIGATITO$"
PW_Text_PaldeaFuecoco:
	.string "FUECOCO$"
PW_Text_PaldeaQuaxly:
	.string "QUAXLY$"
