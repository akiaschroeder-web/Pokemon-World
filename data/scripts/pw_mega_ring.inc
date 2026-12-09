@ Pokémon World: Hoenn's Mega Ring, the ORAS way (without the free Lati).
@ After Emerald's talk with Steven on Route 118, a Lati comes for him: they fly to Southern Island,
@ where Magma and Aqua grunts are after it. A Multi Battle with Steven, then he gives the player a
@ Mega Ring and the Lati flies off. Which Lati: the one that isn't roaming (as Southern Island's own).
@ FLAG_PW_SOUTHERN_ISLAND_SCENE: on the way (Southern Island's interior shows Steven and the Lati);
@ FLAG_PW_RECEIVED_HOENN_MEGA_RING: done.

PW_EventScript_SetLatiGfxF::
	call_if_eq VAR_ROAMER_POKEMON, 0, PW_EventScript_SetLatiGfxFLatios
	call_if_ne VAR_ROAMER_POKEMON, 0, PW_EventScript_SetLatiGfxFLatias
	return

PW_EventScript_SetLatiGfxFLatios::
	setvar VAR_OBJ_GFX_ID_F, OBJ_EVENT_GFX_LATIOS
	return

PW_EventScript_SetLatiGfxFLatias::
	setvar VAR_OBJ_GFX_ID_F, OBJ_EVENT_GFX_LATIAS
	return

PW_EventScript_BufferLatiName::
	call_if_eq VAR_ROAMER_POKEMON, 0, PW_EventScript_BufferLatios
	call_if_ne VAR_ROAMER_POKEMON, 0, PW_EventScript_BufferLatias
	return

PW_EventScript_BufferLatios::
	bufferspeciesname STR_VAR_1, SPECIES_LATIOS
	setvar VAR_TEMP_4, SPECIES_LATIOS
	return

PW_EventScript_BufferLatias::
	bufferspeciesname STR_VAR_1, SPECIES_LATIAS
	setvar VAR_TEMP_4, SPECIES_LATIAS
	return

@ Route 118, after Steven's questions (Route118_EventScript_StevenTrigger)
PW_EventScript_Route118LatiArrives::
	call PW_EventScript_BufferLatiName
	delay 20
	msgbox PW_Text_StevenWhatsThat, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_ROUTE118_LATI
	setobjectxy LOCALID_ROUTE118_LATI, 52, 10
	applymovement LOCALID_ROUTE118_LATI, PW_Movement_LatiSwoopIn
	waitmovement 0
	playmoncry VAR_TEMP_4, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_ROUTE118_STEVEN, Common_Movement_FaceRight
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_StevenLatiCame, MSGBOX_DEFAULT
	closemessage
	setvar VAR_ROUTE118_STATE, 1
	setflag FLAG_HIDE_ROUTE_118_STEVEN
	setflag FLAG_PW_SOUTHERN_ISLAND_SCENE
	playse SE_M_FLY
	fadescreen FADE_TO_WHITE
	warpsilent MAP_SOUTHERN_ISLAND_INTERIOR, 13, 16
	waitstate
	releaseall
	end

PW_Movement_LatiSwoopIn:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	face_left
	step_end

@ Southern Island (SouthernIsland_Interior_OnFrame)
SouthernIsland_Interior_EventScript_MegaRingScene::
	goto_if_unset FLAG_PW_SOUTHERN_ISLAND_SCENE, PW_EventScript_MegaRingSceneNone
	lockall
	call PW_EventScript_BufferLatiName
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	delay 30
	playmoncry VAR_TEMP_4, CRY_MODE_NORMAL
	waitmoncry
	msgbox PW_Text_StevenSouthernIsland, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_SOUTHERN_ISLAND_MAGMA_GRUNT
	addobject LOCALID_SOUTHERN_ISLAND_AQUA_GRUNT
	applymovement LOCALID_SOUTHERN_ISLAND_MAGMA_GRUNT, Common_Movement_WalkInPlaceFasterUp
	applymovement LOCALID_SOUTHERN_ISLAND_AQUA_GRUNT, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox PW_Text_GruntsArrive, MSGBOX_DEFAULT
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceDown
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Text_GruntsClaim, MSGBOX_DEFAULT
	msgbox PW_Text_StevenLetsBattle, MSGBOX_DEFAULT
	closemessage
PW_EventScript_MegaRingBattle::
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_EventScript_MegaRingMultiBattle
	special LoadPlayerParty
	msgbox PW_Text_StevenReady, MSGBOX_DEFAULT
	closemessage
	goto PW_EventScript_MegaRingBattle
	end

PW_EventScript_MegaRingMultiBattle::
	multi_2_vs_2 TRAINER_GRUNT_SOUTHERN_ISLAND_MAGMA, PW_Text_MagmaGruntDefeat, TRAINER_GRUNT_SOUTHERN_ISLAND_AQUA, PW_Text_AquaGruntDefeat, PARTNER_STEVEN_SOUTHERN_ISLAND
	switch VAR_RESULT
	case 1, PW_EventScript_MegaRingWon
	@ lost: the scene starts again from Route 118
	clearflag FLAG_PW_SOUTHERN_ISLAND_SCENE
	clearflag FLAG_HIDE_ROUTE_118_STEVEN
	setvar VAR_ROUTE118_STATE, 0
	fadescreen FADE_TO_BLACK
	special SetCB2WhiteOut
	waitstate
	end

PW_EventScript_MegaRingWon::
	msgbox PW_Text_GruntsFlee, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SOUTHERN_ISLAND_MAGMA_GRUNT, PW_Movement_GruntRunOff
	applymovement LOCALID_SOUTHERN_ISLAND_AQUA_GRUNT, PW_Movement_GruntRunOff
	waitmovement 0
	removeobject LOCALID_SOUTHERN_ISLAND_MAGMA_GRUNT
	removeobject LOCALID_SOUTHERN_ISLAND_AQUA_GRUNT
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, Common_Movement_FaceLeft
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_StevenMegaRing, MSGBOX_DEFAULT
	giveitem ITEM_MEGA_RING
	setflag FLAG_PW_RECEIVED_HOENN_MEGA_RING
	msgbox PW_Text_StevenMegaStones, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, Common_Movement_FaceUp
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playmoncry VAR_TEMP_4, CRY_MODE_NORMAL
	waitmoncry
	applymovement LOCALID_SOUTHERN_ISLAND_SCENE_LATI, PW_Movement_LatiFlyOff
	waitmovement 0
	removeobject LOCALID_SOUTHERN_ISLAND_SCENE_LATI
	applymovement LOCALID_SOUTHERN_ISLAND_STEVEN, Common_Movement_FaceLeft
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	msgbox PW_Text_StevenGoBack, MSGBOX_DEFAULT
	closemessage
	clearflag FLAG_PW_SOUTHERN_ISLAND_SCENE
	setvar VAR_TEMP_1, 1
	playse SE_M_FLY
	fadescreen FADE_TO_WHITE
	warpsilent MAP_ROUTE118, 44, 11
	waitstate
	releaseall
	end

PW_EventScript_MegaRingSceneNone::
	setvar VAR_TEMP_1, 1
	end

PW_Movement_GruntRunOff:
	walk_fast_down
	walk_fast_down
	step_end

PW_Movement_LatiFlyOff:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

PW_Text_StevenWhatsThat:
	.string "STEVEN: …Hm? Something's coming\n"
	.string "over the water, fast!$"

PW_Text_StevenLatiCame:
	.string "STEVEN: That's {STR_VAR_1}!\n"
	.string "It's been watching over its home…\p"
	.string "It seems to want us to follow it.\n"
	.string "Something must be wrong there.\p"
	.string "{PLAYER}{KUN}, come with me!$"

PW_Text_StevenSouthernIsland:
	.string "STEVEN: This is SOUTHERN ISLAND.\n"
	.string "{STR_VAR_1} lives here, far from people.\p"
	.string "{PLAYER}{KUN}, have you heard of\n"
	.string "MEGA EVOLUTION?\p"
	.string "When a POKéMON and its TRAINER share\n"
	.string "a deep bond, a MEGA STONE and a KEY\l"
	.string "STONE let it evolve beyond evolution,\l"
	.string "for the length of a battle.\p"
	.string "They say POKéMON like {STR_VAR_1} guard\n"
	.string "the secret of that power.$"

PW_Text_GruntsArrive:
	.string "MAGMA GRUNT: There it is! That\n"
	.string "{STR_VAR_1} is coming with TEAM MAGMA!\p"
	.string "AQUA GRUNT: Hands off! TEAM AQUA\n"
	.string "saw it first!$"

PW_Text_GruntsClaim:
	.string "MAGMA GRUNT: Huh? Who are you two?\p"
	.string "AQUA GRUNT: Doesn't matter! Nobody's\n"
	.string "getting in the way of TEAM AQUA!$"

PW_Text_StevenLetsBattle:
	.string "STEVEN: Both teams at once…\n"
	.string "{PLAYER}{KUN}, let's battle them together!$"

PW_Text_StevenReady:
	.string "STEVEN: We can't let them take\n"
	.string "{STR_VAR_1}. Let me know when you're ready.$"

PW_Text_MagmaGruntDefeat:
	.string "Our leader won't like this…$"

PW_Text_AquaGruntDefeat:
	.string "Argh! Beaten by a kid!$"

PW_Text_GruntsFlee:
	.string "MAGMA GRUNT: Grr… Retreat!\p"
	.string "AQUA GRUNT: Don't think this is over!$"

PW_Text_StevenMegaRing:
	.string "STEVEN: Thank you. {STR_VAR_1} is safe.\p"
	.string "You fought side by side with your\n"
	.string "POKéMON and kept a cool head.\p"
	.string "I think you're ready for this.\n"
	.string "It's a MEGA RING.\p"
	.string "The KEY STONE set in it reacts to\n"
	.string "the MEGA STONE a POKéMON holds.$"

PW_Text_StevenMegaStones:
	.string "STEVEN: MEGA STONES are hidden all\n"
	.string "over HOENN.\p"
	.string "If you find one that suits a partner\n"
	.string "of yours, let it hold the stone.\p"
	.string "In battle, touch the KEY STONE, and\n"
	.string "your bond will do the rest.$"

PW_Text_StevenGoBack:
	.string "STEVEN: {STR_VAR_1} went back to\n"
	.string "where it rests.\p"
	.string "My SKARMORY can take us back to\n"
	.string "ROUTE 118. Let's go!\p"
	.string "I'm sure we'll meet again,\n"
	.string "{PLAYER}{KUN}.$"
