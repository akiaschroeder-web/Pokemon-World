@ Pokémon World: Meloetta in the Master Rank contests (src/pw_meloetta.c). Called from data/scripts/contest_hall.inc
@ and from both contest lobbies.

@ ---------------------------------------------------------------- its entry: no Trainer, so no Poké Ball
PW_Meloetta_EventScript_ShowPic::
	special BufferContestTrainerAndMonNames
	addvar VAR_0x8006, 1
	buffernumberstring STR_VAR_2, VAR_0x8006
	addvar VAR_0x8006, -1
	lockall
	applymovement VAR_0x800B, PW_Meloetta_Movement_Twirl
	waitmovement 0
	releaseall
	playmoncry SPECIES_MELOETTA_ARIA, CRY_MODE_NORMAL
	special ShowContestEntryMonPic
	lockall
	msgbox PW_Meloetta_Text_Entry, MSGBOX_DEFAULT
	releaseall
	return

PW_Meloetta_EventScript_CongratsWinner::
	msgbox PW_Meloetta_Text_CongratsMeloetta, MSGBOX_DEFAULT
	return

@ ---------------------------------------------------------------- on the stage, after the prizes
PW_Meloetta_EventScript_AfterContest::
	goto_if_eq VAR_CONTEST_TYPE, CONTEST_TYPE_LINK, PW_Meloetta_EventScript_Return
	callnative PW_MeloettaAfterContest
	goto_if_eq VAR_RESULT, PW_MELOETTA_BEATEN, PW_Meloetta_EventScript_StageDance
	goto_if_eq VAR_RESULT, PW_MELOETTA_SLIPS_AWAY, PW_Meloetta_EventScript_SlipsAway
	goto_if_eq VAR_RESULT, PW_MELOETTA_RUMOR, PW_Meloetta_EventScript_Rumor
PW_Meloetta_EventScript_Return:
	return

PW_Meloetta_EventScript_Rumor:
	lockall
	msgbox PW_Meloetta_Text_Rumor, MSGBOX_DEFAULT
	closemessage
	releaseall
	return

PW_Meloetta_EventScript_SlipsAway:
	lockall
	playmoncry SPECIES_MELOETTA_ARIA, CRY_MODE_NORMAL
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Twirl
	waitmovement 0
	waitmoncry
	playse SE_M_SING
	call PW_Pichu_EventScript_PaleFlash
	removeobject LOCALID_CONTESTANT_3
	delay 20
	msgbox PW_Meloetta_Text_SlipsAway, MSGBOX_DEFAULT
	closemessage
	releaseall
	return

@ the player's contestant stands at (6, 5), in front of the MC; Meloetta waits in its place at (8, 7)
PW_Meloetta_EventScript_StageDance:
	lockall
	closemessage
	delay 30
	playmoncry SPECIES_MELOETTA_ARIA, CRY_MODE_NORMAL
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Hop
	waitmovement 0
	waitmoncry
	applymovement LOCALID_CONTEST_MC, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Meloetta_Text_NotLeaving, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_ToPlayer
	waitmovement 0
	applymovement LOCALID_CONTESTANT_4, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 30
	fadeoutbgm 1
	msgbox PW_Meloetta_Text_Sings, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_FaceCrowd
	applymovement LOCALID_CONTESTANT_4, PW_Meloetta_Movement_FaceCrowd
	waitmovement 0
	playse SE_M_SING
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Sway
	waitmovement 0
	waitse
	playse SE_M_SING
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Sway
	waitmovement 0
	waitse
	@ its Pirouette Forme
	playse SE_SHINY
	fadescreen FADE_TO_WHITE
	removeobject LOCALID_CONTESTANT_3
	setvar VAR_OBJ_GFX_ID_2, OBJ_EVENT_GFX_SPECIES(MELOETTA_PIROUETTE)
	setobjectxyperm LOCALID_CONTESTANT_3, 7, 5
	addobject LOCALID_CONTESTANT_3
	fadescreen FADE_FROM_WHITE
	playmoncry SPECIES_MELOETTA_PIROUETTE, CRY_MODE_ENCOUNTER
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Hop
	waitmovement 0
	waitmoncry
	playbgm MUS_CONTEST_WINNER, FALSE
	msgbox PW_Meloetta_Text_ChangesForme, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Dance
	waitmovement 0
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Dance
	waitmovement 0
	@ the whole audience
	setvar VAR_TEMP_0, 8
	setvar VAR_TEMP_1, 9
	setvar VAR_TEMP_2, 9
	setvar VAR_TEMP_3, 9
	setvar VAR_TEMP_4, 9
	setvar VAR_TEMP_5, 9
	setvar VAR_TEMP_6, 9
	setvar VAR_TEMP_7, 9
	setvar VAR_TEMP_8, 9
	call ContestHall_EventScript_DisplayHearts
	playse SE_M_ENCORE2
	setvar VAR_TEMP_1, 2
	call ContestHall_EventScript_AudienceLookAround
	lockall
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_FacePlayer
	applymovement LOCALID_CONTESTANT_4, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	applymovement LOCALID_CONTESTANT_3, PW_Meloetta_Movement_Heart
	waitmovement 0
	msgbox PW_Meloetta_Text_StageEnd, MSGBOX_DEFAULT
	closemessage
	delay 30
	releaseall
	return

@ ---------------------------------------------------------------- the lobby (Lilycove's and Hearthome's)
PW_Meloetta_EventScript_LobbyTransition::
	setflag FLAG_TEMP_1F
	setvar VAR_TEMP_F, 0
	goto_if_unset FLAG_PW_MELOETTA_BEATEN, PW_Meloetta_EventScript_Return
	goto_if_set FLAG_PW_MELOETTA_JOINED, PW_Meloetta_EventScript_Return
	setvar VAR_TEMP_F, 1
	return

PW_Meloetta_EventScript_LobbyJoins::
	lockall
	setvar VAR_TEMP_F, 0
	setvar VAR_0x800B, LOCALID_PW_MELOETTA_LILYCOVE
	call_if_eq VAR_PW_CONTEST_LOBBY, 1, PW_Meloetta_EventScript_HearthomeId
	getplayerxy VAR_0x8008, VAR_0x8009
	goto_if_ne VAR_0x8009, 4, PW_Meloetta_EventScript_LobbyWaited
	delay 30
	addobject VAR_0x800B
	playmoncry SPECIES_MELOETTA_ARIA, CRY_MODE_NORMAL
	applymovement VAR_0x800B, PW_Meloetta_Movement_OutOfHall
	applymovement LOCALID_PLAYER, PW_Meloetta_Movement_PlayerNotices
	waitmovement 0
	waitmoncry
	msgbox PW_Meloetta_Text_LobbyFollowed, MSGBOX_DEFAULT
	goto PW_Meloetta_EventScript_Join

@ back later, after there was no room for it: it only comes if there is now
PW_Meloetta_EventScript_LobbyWaited:
	callnative PW_MeloettaNoRoom
	goto_if_eq VAR_RESULT, TRUE, PW_Meloetta_EventScript_LobbyStillFull
	addvar VAR_0x8009, -1
	setobjectxyperm VAR_0x800B, VAR_0x8008, VAR_0x8009
	addobject VAR_0x800B
	playmoncry SPECIES_MELOETTA_ARIA, CRY_MODE_NORMAL
	applymovement VAR_0x800B, PW_Meloetta_Movement_Hop
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	waitmoncry
	msgbox PW_Meloetta_Text_LobbyWaited, MSGBOX_DEFAULT
PW_Meloetta_EventScript_Join:
	givemon SPECIES_MELOETTA_ARIA, 50, move1=MOVE_RELIC_SONG, move2=MOVE_PSYCHIC, move3=MOVE_CLOSE_COMBAT, move4=MOVE_TEETER_DANCE
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, PW_Meloetta_EventScript_NoRoom
	setflag FLAG_PW_MELOETTA_JOINED
	copyvar VAR_0x800A, VAR_RESULT
	closemessage
	applymovement VAR_0x800B, PW_Meloetta_Movement_IntoBall
	waitmovement 0
	playse SE_BALL
	removeobject VAR_0x800B
	playfanfare MUS_OBTAIN_ITEM
	message PW_Meloetta_Text_Joined
	waitmessage
	waitfanfare
	call_if_eq VAR_0x800A, MON_GIVEN_TO_PC, PW_Meloetta_EventScript_SentToPC
	closemessage
	releaseall
	end

PW_Meloetta_EventScript_HearthomeId:
	setvar VAR_0x800B, LOCALID_PW_MELOETTA_HEARTHOME
	return

PW_Meloetta_EventScript_SentToPC:
	msgbox PW_Meloetta_Text_SentToPC, MSGBOX_DEFAULT
	return

PW_Meloetta_EventScript_NoRoom:
	msgbox PW_Meloetta_Text_NoRoom, MSGBOX_DEFAULT
	closemessage
	playse SE_M_SING
	call PW_Pichu_EventScript_PaleFlash
	removeobject VAR_0x800B
PW_Meloetta_EventScript_LobbyStillFull:
	releaseall
	end

@ ---------------------------------------------------------------- movements
PW_Meloetta_Movement_Twirl:
	walk_in_place_faster_left
	walk_in_place_faster_down
	walk_in_place_faster_right
	walk_in_place_faster_up
	step_end

PW_Meloetta_Movement_Hop:
	jump_in_place_down
	jump_in_place_down
	step_end

PW_Meloetta_Movement_ToPlayer:
	walk_up
	walk_up
	walk_left
	step_end

PW_Meloetta_Movement_FaceCrowd:
	walk_in_place_faster_down
	step_end

PW_Meloetta_Movement_FacePlayer:
	walk_in_place_faster_left
	step_end

PW_Meloetta_Movement_Sway:
	walk_in_place_left
	walk_in_place_right
	walk_in_place_left
	walk_in_place_right
	walk_in_place_faster_down
	step_end

PW_Meloetta_Movement_Dance:
	walk_in_place_faster_left
	walk_in_place_faster_up
	walk_in_place_faster_right
	walk_in_place_faster_down
	walk_in_place_faster_left
	walk_in_place_faster_up
	walk_in_place_faster_right
	walk_in_place_faster_down
	jump_in_place_down
	step_end

PW_Meloetta_Movement_Heart:
	emote_heart
	jump_in_place_left
	step_end

PW_Meloetta_Movement_OutOfHall:
	walk_down
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

PW_Meloetta_Movement_PlayerNotices:
	delay_16
	walk_in_place_faster_left
	emote_exclamation_mark
	step_end

PW_Meloetta_Movement_IntoBall:
	jump_in_place_down
	set_invisible
	step_end

@ ---------------------------------------------------------------- text
PW_Meloetta_Text_Entry:
	.string "MC: Entry No. {STR_VAR_2}!\p"
	.string "And the Trainer is… Er…\n"
	.string "There isn't one?\p"
	.string "This Pokémon walked onto the stage\n"
	.string "all by itself! It's Meloetta!$"

PW_Meloetta_Text_CongratsMeloetta:
	.string "MC: Entry No. {STR_VAR_2}!\p"
	.string "With no Trainer at its side…\n"
	.string "Meloetta, congratulations!$"

PW_Meloetta_Text_Rumor:
	.string "MC: Champion of three different\n"
	.string "Master Rank Contests!\p"
	.string "You know, the staff keep hearing\n"
	.string "someone sing backstage whenever\l"
	.string "you perform.\p"
	.string "We've never found out who it is.\n"
	.string "Maybe next time we will!$"

PW_Meloetta_Text_SlipsAway:
	.string "Meloetta hummed a few notes and\n"
	.string "slipped away.\p"
	.string "MC: It looked like it was having fun!\n"
	.string "I'm sure it will be back for the next\l"
	.string "Master Rank Contest.$"

PW_Meloetta_Text_NotLeaving:
	.string "MC: Oh? Meloetta isn't leaving\n"
	.string "the stage!$"

PW_Meloetta_Text_Sings:
	.string "Meloetta took a deep breath…\p"
	.string "It's singing the Relic Song!$"

PW_Meloetta_Text_ChangesForme:
	.string "Meloetta changed into its\n"
	.string "Pirouette Forme!$"

PW_Meloetta_Text_StageEnd:
	.string "MC: What an encore!\p"
	.string "I think that dance was for you,\n"
	.string "{PLAYER}!\p"
	.string "Everyone, one more round of applause\n"
	.string "for our stars!$"

PW_Meloetta_Text_LobbyFollowed:
	.string "Meloetta followed you out of the\n"
	.string "Contest Hall!\p"
	.string "It's humming the song from the stage.\n"
	.string "It wants to go on performing with you!$"

PW_Meloetta_Text_LobbyWaited:
	.string "Meloetta was waiting for you!$"

PW_Meloetta_Text_Joined:
	.string "Meloetta joined {PLAYER}!$"

PW_Meloetta_Text_SentToPC:
	.string "Your party is full, so Meloetta was\n"
	.string "sent to a Box on your PC.$"

PW_Meloetta_Text_NoRoom:
	.string "But your party and every Box are full!\p"
	.string "Meloetta will wait here at the\n"
	.string "Contest Hall until you've made room.$"
