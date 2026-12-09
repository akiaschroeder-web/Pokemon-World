MeteorFalls_StevensCave_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, MeteorFalls_StevensCave_OnTransition
	.byte 0

@ Pokémon World: Ethan waits here (Kris, for a player who is Ethan)
MeteorFalls_StevensCave_OnTransition:
	setvar VAR_OBJ_GFX_ID_1, OBJ_EVENT_GFX_PW_ETHAN_NPC
	specialvar VAR_RESULT, PW_IsPlayerEthan
	call_if_eq VAR_RESULT, TRUE, MeteorFalls_StevensCave_EventScript_KrisGfx
	end

MeteorFalls_StevensCave_EventScript_KrisGfx::
	setvar VAR_OBJ_GFX_ID_1, OBJ_EVENT_GFX_PW_KRIS_NPC
	return

MeteorFalls_StevensCave_EventScript_Steven::
	lock
	goto_if_set FLAG_DEFEATED_METEOR_FALLS_STEVEN, MeteorFalls_StevensCave_EventScript_Defeated
	waitse
	playse SE_PIN
	applymovement LOCALID_METEOR_FALLS_STEVEN, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_METEOR_FALLS_STEVEN, Common_Movement_Delay48
	waitmovement 0
	applymovement LOCALID_METEOR_FALLS_STEVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox MeteorFalls_StevensCave_Text_ShouldKnowHowGoodIAmExpectWorst, MSGBOX_DEFAULT
	specialvar VAR_RESULT, PW_IsPlayerEthan
	goto_if_eq VAR_RESULT, TRUE, MeteorFalls_StevensCave_EventScript_KrisBattle
	trainerbattle_no_intro TRAINER_STEVEN, MeteorFalls_StevensCave_Text_StevenDefeat
MeteorFalls_StevensCave_EventScript_AfterBattle:
	msgbox MeteorFalls_StevensCave_Text_MyPredictionCameTrue, MSGBOX_DEFAULT
	setflag FLAG_DEFEATED_METEOR_FALLS_STEVEN
	release
	end

MeteorFalls_StevensCave_EventScript_KrisBattle::
	trainerbattle_no_intro TRAINER_PW_KRIS_METEOR_FALLS, MeteorFalls_StevensCave_Text_StevenDefeat
	goto MeteorFalls_StevensCave_EventScript_AfterBattle
	end

MeteorFalls_StevensCave_EventScript_Defeated::
	applymovement LOCALID_METEOR_FALLS_STEVEN, Common_Movement_FacePlayer
	waitmovement 0
	msgbox MeteorFalls_StevensCave_Text_MyPredictionCameTrue, MSGBOX_DEFAULT
	release
	end

@ Pokémon World: Steven is Hoenn's Champion now; Ethan waits here instead (TRAINER_STEVEN's slot), as
@ silent as Red on Mt. Silver
MeteorFalls_StevensCave_Text_ShouldKnowHowGoodIAmExpectWorst:
	.string "… … …\p"
	.string "… … …!$"

MeteorFalls_StevensCave_Text_StevenDefeat:
	.string "…$"

MeteorFalls_StevensCave_Text_MyPredictionCameTrue:
	.string "… … …\p"
	.string "… … … …$"
