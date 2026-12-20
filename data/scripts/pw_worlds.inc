@ Pokémon World: the Pokémon World Championships (src/pw_worlds.c, tools/pokemon_world/worlds.py)

@ once, outdoors, when every slot of the Badge Case is filled
PW_Worlds_EventScript_Call::
	lockall
	callnative PW_WorldsCalled
	call PW_Frontier_EventScript_Phone
	msgbox PW_Worlds_Text_Call, MSGBOX_DEFAULT
	msgbox PW_MirorB_Text_CallEnded, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

@ ---------------------------------------------------------------- the PWT's lobby: Clay, Iris, Blue and Leon
PW_Worlds_EventScript_LobbyScene::
	lockall
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_ComeIn
	waitmovement 0
	msgbox PW_Worlds_Text_Overheard, MSGBOX_DEFAULT
	closemessage
	playse SE_PIN
	applymovement LOCALID_PW_WORLDS_CLAY, PW_Worlds_Movement_Notice
	waitmovement 0
	msgbox PW_Worlds_Text_ClayWelcome, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_WORLDS_BLUE, PW_Worlds_Movement_FaceDown
	applymovement LOCALID_PW_WORLDS_LEON, PW_Worlds_Movement_FaceDown
	applymovement LOCALID_PW_WORLDS_IRIS, PW_Worlds_Movement_FaceDown
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_ComeOver
	waitmovement 0
	msgbox PW_Worlds_Text_ClayExplains, MSGBOX_DEFAULT
	msgbox PW_Worlds_Text_LeonExplains, MSGBOX_DEFAULT
	msgbox PW_Worlds_Text_BlueGetsIt, MSGBOX_DEFAULT
	msgbox PW_Worlds_Text_IrisReady, MSGBOX_DEFAULT
	msgbox PW_Worlds_Text_ClayRules, MSGBOX_DEFAULT
	msgbox PW_Worlds_Text_LeonGoodLuck, MSGBOX_DEFAULT
	closemessage
	callnative PW_WorldsExplained
PW_Worlds_EventScript_TheyLeave:
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PW_WORLDS_CLAY
	removeobject LOCALID_PW_WORLDS_IRIS
	removeobject LOCALID_PW_WORLDS_BLUE
	removeobject LOCALID_PW_WORLDS_LEON
	delay 20
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Worlds_Movement_ComeIn:
	walk_up
	walk_up
	step_end

PW_Worlds_Movement_ComeOver:
	walk_up
	step_end

PW_Worlds_Movement_Notice:
	face_down
	emote_exclamation_mark
	delay_16
	step_end

PW_Worlds_Movement_FaceDown:
	face_down
	step_end

@ ---------------------------------------------------------------- the right desk (from PW_Unova2_EventScript_PwtRight)
PW_Worlds_EventScript_Push::
	dynmultipush PW_Worlds_Text_Option, 8
	return

PW_Worlds_EventScript_Enter::
	msgbox PW_Worlds_Text_Welcome, MSGBOX_DEFAULT
PW_Worlds_EventScript_EnterMenu:
	message PW_Worlds_Text_EnterPrompt
	waitmessage
	dynmultichoice 0, 0, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Worlds_Text_OptEnter, PW_Worlds_Text_OptRules, PW_Worlds_Text_OptNever
	goto_if_eq VAR_RESULT, 0, PW_Worlds_EventScript_Begin
	goto_if_ne VAR_RESULT, 1, PW_Worlds_EventScript_Bye
	msgbox PW_Worlds_Text_Rules, MSGBOX_DEFAULT
	goto PW_Worlds_EventScript_EnterMenu

PW_Worlds_EventScript_Bye:
	msgbox PW_Worlds_Text_Bye, MSGBOX_DEFAULT
	release
	end

PW_Worlds_EventScript_Begin:
	callnative PW_WorldsBegin
	msgbox PW_Worlds_Text_Drawn, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, TRUE
	callnative PW_WorldsBracket
	waitstate
	goto PW_Worlds_EventScript_Next

PW_Worlds_EventScript_Continue::
	callnative PW_WorldsNext
	msgbox PW_Worlds_Text_Continue, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, PW_Worlds_EventScript_Next
	setvar VAR_0x8007, 0
	goto PW_Unova2_EventScript_PwtRightMenu

PW_Worlds_EventScript_Next:
	callnative PW_WorldsNext
	msgbox PW_Worlds_Text_Next, MSGBOX_DEFAULT
PW_Worlds_EventScript_Menu:
	message PW_Worlds_Text_Ready
	waitmessage
	dynmultichoice 0, 0, FALSE, 4, 0, DYN_MULTICHOICE_CB_NONE, PW_Worlds_Text_OptBattle, PW_Worlds_Text_OptItems, PW_Worlds_Text_OptBracket, PW_Worlds_Text_OptBreak
	goto_if_eq VAR_RESULT, 0, PW_Worlds_EventScript_Gimmick
	goto_if_eq VAR_RESULT, 1, PW_Worlds_EventScript_Items
	goto_if_eq VAR_RESULT, 2, PW_Worlds_EventScript_Bracket
	msgbox PW_Worlds_Text_Break, MSGBOX_DEFAULT
	release
	end

PW_Worlds_EventScript_Items:
	closemessage
	fadescreen FADE_TO_BLACK
	callnative PW_WorldsItems
	waitstate
	goto PW_Worlds_EventScript_Menu

PW_Worlds_EventScript_Bracket:
	closemessage
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, FALSE
	callnative PW_WorldsBracket
	waitstate
	goto PW_Worlds_EventScript_Menu

PW_Worlds_EventScript_Gimmick:
	callnative PW_WorldsNext
	goto_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_FinalGimmicks
	message PW_Worlds_Text_WhichGimmick
	waitmessage
	setvar VAR_0x8004, 1
	callnative PW_WorldsGimmick
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_PushMega
	setvar VAR_0x8004, 2
	callnative PW_WorldsGimmick
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_PushZ
	setvar VAR_0x8004, 3
	callnative PW_WorldsGimmick
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_PushDynamax
	setvar VAR_0x8004, 4
	callnative PW_WorldsGimmick
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_PushTera
	dynmultipush PW_Worlds_Text_OptNone, 0
	dynmultipush PW_Worlds_Text_OptBack, 126
	dynmultistack 0, 0, FALSE, 6, FALSE, 1, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 126, PW_Worlds_EventScript_Menu
	copyvar VAR_0x8004, VAR_RESULT
	goto PW_Worlds_EventScript_Go

PW_Worlds_EventScript_PushMega:
	dynmultipush PW_Worlds_Text_OptMega, 1
	return
PW_Worlds_EventScript_PushZ:
	dynmultipush PW_Worlds_Text_OptZ, 2
	return
PW_Worlds_EventScript_PushDynamax:
	dynmultipush PW_Worlds_Text_OptDynamax, 3
	return
PW_Worlds_EventScript_PushTera:
	dynmultipush PW_Worlds_Text_OptTera, 4
	return

PW_Worlds_EventScript_FinalGimmicks:
	msgbox PW_Worlds_Text_FinalGimmicks, MSGBOX_DEFAULT
	setvar VAR_0x8004, 0
PW_Worlds_EventScript_Go:
	msgbox PW_Worlds_Text_Go, MSGBOX_DEFAULT
	closemessage
	callnative PW_WorldsToStadium
	waitstate
	end

@ ---------------------------------------------------------------- the stadium
@ Black 2's script 1278 (zone 193), its three matches: the cameras, waits (two of our frames each), sounds, lights and
@ effects are its own
PW_Worlds_EventScript_Match::
	lockall
	callnative PW_WorldsMatchKind
	copyvar VAR_0x8006, VAR_RESULT
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_Hide
	addobject LOCALID_PW_WORLDS_FOE
	setobjectxy LOCALID_PW_WORLDS_FOE, 3, 15
	applymovement LOCALID_PW_WORLDS_FOE, PW_Worlds_Movement_HideRight
	waitmovement 0
	callnative PW_WorldsNext
	setvar VAR_0x8004, B2_STADIUM_IDLE
	callnative PW_WorldsStadium
	call_if_eq VAR_0x8006, 0, PW_Worlds_EventScript_EnterFirst
	call_if_eq VAR_0x8006, 1, PW_Worlds_EventScript_EnterSecond
	call_if_ge VAR_0x8006, 2, PW_Worlds_EventScript_EnterFinal
	setvar VAR_0x8004, 0
	callnative PW_WorldsLine
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_Say
	callnative PW_WorldsNext
	call_if_le VAR_0x8006, 2, PW_Worlds_EventScript_Announce
	call_if_eq VAR_0x8006, 3, PW_Worlds_EventScript_AnnounceFinal
	closemessage
	setvar VAR_0x8004, 2108		@ the card: one, the other, and the two of them
	callnative PW_WorldsSound
	setvar VAR_0x8004, B2_STADIUM_VS
	callnative PW_WorldsStadium
	delay 58
	setvar VAR_0x8004, 2113
	callnative PW_WorldsSound
	delay 62
	setvar VAR_0x8004, 2114
	callnative PW_WorldsSound
	delay 60
	call_if_ge VAR_0x8006, 2, PW_Worlds_EventScript_BigBurst
	callnative PW_WorldsFight
	waitstate
	callnative PW_WorldsFought
	copyvar VAR_0x8007, VAR_RESULT
	setvar VAR_0x8004, B2_STADIUM_IDLE
	callnative PW_WorldsStadium
	setvar VAR_0x8004, 5
	callnative PW_WorldsCamera
	callnative PW_WorldsCameraWait
	setvar VAR_0x8004, 2096
	callnative PW_WorldsSound
	goto_if_eq VAR_0x8007, 0, PW_Worlds_EventScript_Lost
	call_if_eq VAR_0x8006, 0, PW_Worlds_EventScript_WonFirst
	call_if_eq VAR_0x8006, 1, PW_Worlds_EventScript_WonSecond
	call_if_ge VAR_0x8006, 2, PW_Worlds_EventScript_Title
	goto_if_eq VAR_0x8007, 2, PW_Worlds_EventScript_Crowned
	goto_if_eq VAR_0x8007, 3, PW_Worlds_EventScript_WonAgain
	msgbox PW_Worlds_Text_GiantScreen, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, TRUE
	callnative PW_WorldsBracket
	waitstate
	callnative PW_WorldsToLobby
	waitstate
	end

PW_Worlds_EventScript_EnterFirst:
	setvar VAR_0x8004, 2101
	callnative PW_WorldsSound
	setvar VAR_0x8004, 0
	callnative PW_WorldsCamera
	callnative PW_WorldsCameraWait
	msgbox PW_Worlds_Text_Starts, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 1
	callnative PW_WorldsCamera
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_PlayerIn
	waitmovement 0
	callnative PW_WorldsCameraWait
	delay 60
	goto PW_Worlds_EventScript_FoeIn

PW_Worlds_EventScript_EnterSecond:
	setvar VAR_0x8004, 3
	callnative PW_WorldsCamera
	callnative PW_WorldsCameraWait
	setvar VAR_0x8004, 2096
	callnative PW_WorldsSound
	setvar VAR_0x8004, 4
	callnative PW_WorldsCamera
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_PlayerInShort
	waitmovement 0
	callnative PW_WorldsCameraWait
	delay 60
	@ (the opponent, the camera on the left entrance; then the two on the card while it's dark)
PW_Worlds_EventScript_FoeIn:
	setvar VAR_0x8004, 2
	callnative PW_WorldsCamera
	fadescreen FADE_TO_BLACK
	callnative PW_WorldsCameraWait
	fadescreen FADE_FROM_BLACK
	setvar VAR_0x8004, 2101
	callnative PW_WorldsSound
	applymovement LOCALID_PW_WORLDS_FOE, PW_Worlds_Movement_FoeIn
	delay 96
	setvar VAR_0x8004, 6
	callnative PW_WorldsCamera
	delay 40
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, B2_STADIUM_CARD
	callnative PW_WorldsStadium
	delay 100
	fadescreen FADE_FROM_BLACK
	waitmovement 0
	callnative PW_WorldsCameraWait
	return

PW_Worlds_EventScript_EnterFinal:
	fadeoutbgm 4
	setvar VAR_0x8005, 1
	call PW_Worlds_EventScript_LightsOn
	setvar VAR_0x8004, 0
	callnative PW_WorldsCamera
	callnative PW_WorldsCameraWait
	delay 60
	callnative PW_WorldsFirstTitle
	call_if_eq VAR_RESULT, FALSE, PW_Worlds_EventScript_ComesDown
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_ComesDownFirst
	setvar VAR_0x8004, 2101
	callnative PW_WorldsSound
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_Show
	waitmovement 0
	setvar VAR_0x8005, 1
	call PW_Worlds_EventScript_Entrance
	setvar VAR_0x8004, 1
	callnative PW_WorldsCamera
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_PlayerIn
	waitmovement 0
	callnative PW_WorldsCameraWait
	setvar VAR_0x8005, 1
	call PW_Worlds_EventScript_Burst
	callnative PW_WorldsNext
	msgbox PW_Worlds_Text_OpponentEnters, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, 2
	callnative PW_WorldsCamera
	fadescreen FADE_TO_BLACK
	setvar VAR_0x8004, B2_STADIUM_CARD
	callnative PW_WorldsStadium
	callnative PW_WorldsCameraWait
	setvar VAR_0x8005, 0
	call PW_Worlds_EventScript_LightsOn
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_PW_WORLDS_FOE, PW_Worlds_Movement_Show
	waitmovement 0
	setvar VAR_0x8005, 0
	call PW_Worlds_EventScript_Entrance
	setvar VAR_0x8004, 1
	callnative PW_WorldsCamera
	applymovement LOCALID_PW_WORLDS_FOE, PW_Worlds_Movement_FoeInAtOnce
	waitmovement 0
	callnative PW_WorldsCameraWait
	setvar VAR_0x8005, 0
	goto PW_Worlds_EventScript_Burst

PW_Worlds_EventScript_LightsOn:		@ VAR_0x8005: the side
	setvar VAR_0x8004, B2_STADIUM_LIGHTS
	callnative PW_WorldsStadium
	return

PW_Worlds_EventScript_Entrance:		@ the lights go down, and their effect plays
	copyvar VAR_0x8009, VAR_0x8005
	addvar VAR_0x8005, 2
	call PW_Worlds_EventScript_LightsOn
	copyvar VAR_0x8005, VAR_0x8009
	callnative PW_WorldsEntranceSound
	setvar VAR_0x8004, B2_STADIUM_ENTRANCE
	callnative PW_WorldsStadium
	delay 80
	setvar VAR_0x8004, 2095
	callnative PW_WorldsSound
	return

PW_Worlds_EventScript_Burst:
	setvar VAR_0x8004, 2110
	callnative PW_WorldsSound
	setvar VAR_0x8004, B2_STADIUM_BURST
	callnative PW_WorldsStadium
	delay 120
	return

PW_Worlds_EventScript_BigBurst:
	setvar VAR_0x8004, 2111
	callnative PW_WorldsSound
	setvar VAR_0x8004, B2_STADIUM_BURST
	setvar VAR_0x8005, 3
	callnative PW_WorldsStadium
	delay 60
	return

PW_Worlds_EventScript_ComesDown:
	msgbox PW_Worlds_Text_ComesDown, MSGBOX_DEFAULT
	closemessage
	setvar VAR_RESULT, FALSE
	return

PW_Worlds_EventScript_ComesDownFirst:
	msgbox PW_Worlds_Text_ComesDownFirst, MSGBOX_DEFAULT
	closemessage
	return

PW_Worlds_EventScript_WonFirst:
	msgbox PW_Worlds_Text_WonFirst, MSGBOX_DEFAULT
	return

PW_Worlds_EventScript_WonSecond:
	setvar VAR_0x8004, 2109
	callnative PW_WorldsSound
	setvar VAR_0x8004, B2_STADIUM_BURST
	setvar VAR_0x8005, 2
	callnative PW_WorldsStadium
	msgbox PW_Worlds_Text_WonSecond, MSGBOX_DEFAULT
	return

PW_Worlds_EventScript_Title:		@ 0xB14
	setvar VAR_0x8004, B2_STADIUM_CARD
	callnative PW_WorldsStadium
	msgbox PW_Worlds_Text_WinnerIs, MSGBOX_DEFAULT
	closemessage
	delay 60
	setvar VAR_0x8004, 2107
	callnative PW_WorldsSound
	setvar VAR_0x8004, B2_STADIUM_WINNER
	setvar VAR_0x8005, TRUE
	callnative PW_WorldsStadium
	setvar VAR_0x8004, B2_STADIUM_CONFETTI
	callnative PW_WorldsStadium
	delay 160
	setvar VAR_0x8004, 2101
	callnative PW_WorldsSound
	setvar VAR_0x8004, 2097
	callnative PW_WorldsSound
	message PW_Worlds_Text_WinnerName
	waitmessage
	playfanfare MUS_B2_WBT_FANFARE
	waitfanfare
	waitbuttonpress
	closemessage
	return

PW_Worlds_EventScript_Announce:
	msgbox PW_Worlds_Text_Announce, MSGBOX_DEFAULT
	return

PW_Worlds_EventScript_AnnounceFinal:
	msgbox PW_Worlds_Text_AnnounceFinal, MSGBOX_DEFAULT
	return

PW_Worlds_EventScript_Say:
	msgbox gStringVar4, MSGBOX_DEFAULT
	return

PW_Worlds_EventScript_Lost:
	setvar VAR_0x8004, 1
	callnative PW_WorldsLine
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_Say
	callnative PW_WorldsNext	@ (their name: the battle used the buffers)
	msgbox PW_Worlds_Text_Lost, MSGBOX_DEFAULT
	closemessage
	callnative PW_WorldsToLobby
	waitstate
	end

PW_Worlds_EventScript_WonAgain:
	msgbox PW_Worlds_Text_WonAgain, MSGBOX_DEFAULT
	callnative PW_WorldsRibbons
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_Ribbons
	closemessage
	callnative PW_WorldsToLobby
	waitstate
	end

PW_Worlds_EventScript_Ribbons:
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Worlds_Text_Ribbons, MSGBOX_DEFAULT
	waitfanfare
	return

@ the first time: Leon (or Clay, if Leon was the last opponent) crowns the player; then it's saved, and the credits
PW_Worlds_EventScript_Crowned:
	msgbox PW_Worlds_Text_Champion, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_PW_WORLDS_CROWN
	applymovement LOCALID_PW_WORLDS_CROWN, PW_Worlds_Movement_Crown	@ to the player's side
	waitmovement 0
	msgbox PW_Worlds_Text_Crown, MSGBOX_DEFAULT
	closemessage
	playfanfare MUS_OBTAIN_SYMBOL
	msgbox PW_Worlds_Text_Crowned, MSGBOX_DEFAULT
	waitfanfare
	callnative PW_WorldsRibbons
	call PW_Worlds_EventScript_Ribbons
	msgbox PW_Worlds_Text_CrownAfter, MSGBOX_DEFAULT
	closemessage
	playse SE_APPLAUSE
	fadescreen FADE_TO_WHITE
	delay 40
	fadescreen FADE_TO_BLACK
	callnative PW_WorldsCredits
	waitstate
	end

PW_Worlds_Movement_Hide:
	set_invisible
	step_end

PW_Worlds_Movement_HideRight:
	set_invisible
	face_right
	step_end

PW_Worlds_Movement_Show:
	set_visible
	step_end

PW_Worlds_Movement_PlayerIn:
	set_visible
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

PW_Worlds_Movement_PlayerInShort:
	set_visible
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	step_end

PW_Worlds_Movement_FoeIn:
	set_visible
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	delay_16
	delay_16
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

PW_Worlds_Movement_FoeInAtOnce:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

PW_Worlds_Movement_Crown:
	walk_down
	walk_down
	walk_down
	walk_right
	step_end

PW_Worlds_Movement_FaceUp:
	face_up
	step_end

@ ---------------------------------------------------------------- back in the lobby
PW_Worlds_EventScript_BackWon::
	lockall
	callnative PW_WorldsIsBack
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_FaceUp
	waitmovement 0
	msgbox PW_Worlds_Text_BackWon, MSGBOX_DEFAULT
	goto PW_Worlds_EventScript_Next

PW_Worlds_EventScript_BackLost::
	lockall
	callnative PW_WorldsIsBack
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_FaceUp
	waitmovement 0
	msgbox PW_Worlds_Text_BackLost, MSGBOX_DEFAULT
	releaseall
	end

PW_Worlds_EventScript_BackWonAgain::
	lockall
	callnative PW_WorldsIsBack
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_FaceUp
	waitmovement 0
	callnative PW_WorldsPrize
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Worlds_Text_BackWonAgain, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	releaseall
	end

PW_Worlds_EventScript_BackCrowned::
	lockall
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_FaceUp
	applymovement LOCALID_PW_WORLDS_CLAY, PW_Worlds_Movement_FaceDown
	applymovement LOCALID_PW_WORLDS_BLUE, PW_Worlds_Movement_FaceDown
	waitmovement 0
	msgbox PW_Worlds_Text_BackCrowned, MSGBOX_DEFAULT
	closemessage
	callnative PW_WorldsIsBack
	goto PW_Worlds_EventScript_TheyLeave

@ ---------------------------------------------------------------- words
PW_Worlds_Text_Call:
	.string "Clay: Howdy, {PLAYER}! It’s Clay, over\n"
	.string "in Driftveil City.\p"
	.string "Word is you’ve gone and filled up that\n"
	.string "whole Badge Case of yours. That right?\p"
	.string "Well, I’ll be! Then I’ve got just the\n"
	.string "thing for ya.\p"
	.string "Come on down to the PWT, the Pokémon\n"
	.string "World Tournament. I’ll be inside.\p"
	.string "And don’t dawdle, y’hear? I’m a busy\n"
	.string "man!$"

PW_Worlds_Text_Overheard:
	.string "Blue: …I’m just saying, I don’t get it.\p"
	.string "You’ve already got a tournament with\n"
	.string "nothing but Champions in it.\p"
	.string "How’s this one any different?$"

PW_Worlds_Text_ClayWelcome:
	.string "Clay: Well, look who’s here!\n"
	.string "{PLAYER}! Get on over here!$"

PW_Worlds_Text_ClayExplains:
	.string "Clay: I’ll make it short.\p"
	.string "This here PWT is officially gonna host\n"
	.string "the Pokémon World Championships!\p"
	.string "One tournament to crown one official\n"
	.string "World Champion. Never been done!\p"
	.string "And it’s all the idea of the genius\n"
	.string "Mr. Leon here.$"

PW_Worlds_Text_LeonExplains:
	.string "Leon: Ha ha! Genius, nothing. It wasn’t\n"
	.string "just me.\p"
	.string "Some of the other Champions and I got\n"
	.string "talking about how we could push each\l"
	.string "other to get even stronger.\p"
	.string "We each know the top of our own region.\n"
	.string "But what’s waiting past that?\p"
	.string "An official World League seemed like\n"
	.string "the perfect way to find out!$"

PW_Worlds_Text_BlueGetsIt:
	.string "Blue: So it’s not just Champions.\n"
	.string "It’s everybody, and it’s for real.\p"
	.string "…All right. Now that’s different.\n"
	.string "Count me in.$"

PW_Worlds_Text_IrisReady:
	.string "Iris: Gym Leaders, the Elite Four,\n"
	.string "Frontier Brains, Champions…\l"
	.string "They’re coming from all over!\p"
	.string "My Dragon-type Pokémon can’t wait!\n"
	.string "I can’t either!$"

PW_Worlds_Text_ClayRules:
	.string "Clay: That’s too many folks for one\n"
	.string "bracket, so there’s a whole mess of ’em.\p"
	.string "Win yours, and you’re put in the next\n"
	.string "one with the other winners, right up\l"
	.string "to the final.\p"
	.string "The setup’s done, and your name’s on\n"
	.string "the list. Talk to the attendant at the\l"
	.string "desk on the right when you’re ready.$"

PW_Worlds_Text_LeonGoodLuck:
	.string "Leon: {PLAYER}, I’ve seen how strong you\n"
	.string "are. But everyone here is strong.\p"
	.string "Let’s both have a champion time!$"

PW_Worlds_Text_Option:
	.string "World Championships$"

PW_Worlds_Text_Welcome:
	.string "Welcome to the Pokémon World\n"
	.string "Championships!$"

PW_Worlds_Text_EnterPrompt:
	.string "Would you like to enter?$"

PW_Worlds_Text_OptEnter:
	.string "Enter$"
PW_Worlds_Text_OptRules:
	.string "Rules$"
PW_Worlds_Text_OptNever:
	.string "Not now$"

PW_Worlds_Text_Rules:
	.string "You battle with the Pokémon in your\n"
	.string "party. Any Pokémon may take part, and\l"
	.string "any items may be held.\p"
	.string "All Pokémon battle at Lv. 100, and no\n"
	.string "items can be used from the Bag.\p"
	.string "There are sixteen first brackets of\n"
	.string "eight Trainers each.\p"
	.string "Their winners go on to two second\n"
	.string "brackets, and the two winners of those\l"
	.string "meet in the final.\p"
	.string "Before each battle, you may change your\n"
	.string "Pokémon’s held items, and choose one\l"
	.string "Battle Gimmick to use.\p"
	.string "Your opponent has one as well. Only in\n"
	.string "the final can both use all of them.\p"
	.string "You can take a break between battles.\n"
	.string "We will hold your place.\p"
	.string "One loss, and your Championships are\n"
	.string "over.$"

PW_Worlds_Text_Bye:
	.string "We hope to see you in the Championships\n"
	.string "soon!$"

PW_Worlds_Text_Drawn:
	.string "The brackets have been drawn!$"

PW_Worlds_Text_Continue:
	.string "{PLAYER}, we’ve been holding your place.\p"
	.string "Next is\n"
	.string "{STR_VAR_2}.\p"
	.string "Would you like to go on with the World\n"
	.string "Championships?$"

PW_Worlds_Text_Next:
	.string "Next is\n"
	.string "{STR_VAR_2}.\p"
	.string "Your opponent is {STR_VAR_3} {STR_VAR_1}!$"

PW_Worlds_Text_Ready:
	.string "Are you ready?$"

PW_Worlds_Text_OptBattle:
	.string "To the stadium$"
PW_Worlds_Text_OptItems:
	.string "Change items$"
PW_Worlds_Text_OptBracket:
	.string "See the bracket$"
PW_Worlds_Text_OptBreak:
	.string "Take a break$"

PW_Worlds_Text_Break:
	.string "We will hold your place. Please come\n"
	.string "back when you are ready.$"

PW_Worlds_Text_WhichGimmick:
	.string "Which Battle Gimmick would you like to\n"
	.string "use in this battle?$"

PW_Worlds_Text_OptMega:
	.string "Mega Evolution$"
PW_Worlds_Text_OptZ:
	.string "Z-Moves$"
PW_Worlds_Text_OptDynamax:
	.string "Dynamax$"
PW_Worlds_Text_OptTera:
	.string "Terastallization$"
PW_Worlds_Text_OptNone:
	.string "None$"
PW_Worlds_Text_OptBack:
	.string "Back$"

PW_Worlds_Text_FinalGimmicks:
	.string "This is the final, so there’s nothing\n"
	.string "to choose. You and your opponent may\l"
	.string "both use every Battle Gimmick!$"

PW_Worlds_Text_Go:
	.string "Please go on through to the stadium.\n"
	.string "Good luck!$"

PW_Worlds_Text_Starts:
	.string "Announcer: It’s time for\n"
	.string "{STR_VAR_2}!\p"
	.string "{PLAYER} enters!$"

PW_Worlds_Text_ComesDown:
	.string "Announcer: It comes down to this match!\p"
	.string "Get another win, {PLAYER}!$"

PW_Worlds_Text_ComesDownFirst:
	.string "Announcer: It comes down to this match!\n"
	.string "{PLAYER} enters!$"

PW_Worlds_Text_OpponentEnters:
	.string "Announcer: And now, the opponent is\n"
	.string "entering the arena!\p"
	.string "{STR_VAR_3} {STR_VAR_1}!$"

PW_Worlds_Text_Announce:
	.string "Announcer: {STR_VAR_3} {STR_VAR_1}\n"
	.string "vs. {PLAYER}!$"

PW_Worlds_Text_AnnounceFinal:
	.string "Announcer: Ladies and gentlemen, this is\n"
	.string "it! The World Championships’ final!\p"
	.string "It all comes down to these two!\n"
	.string "{PLAYER} against {STR_VAR_3} {STR_VAR_1}!\p"
	.string "And in this battle, anything goes!$"

PW_Worlds_Text_WonFirst:
	.string "Announcer: The winner of the\n"
	.string "first round is…\p"
	.string "{PLAYER}!$"

PW_Worlds_Text_WonSecond:
	.string "Announcer: The winner of the\n"
	.string "second round is…\p"
	.string "{PLAYER}!$"

PW_Worlds_Text_WinnerIs:
	.string "Announcer: The winner is…$"

PW_Worlds_Text_WinnerName:
	.string "{PLAYER}!$"

PW_Worlds_Text_GiantScreen:
	.string "Announcer: Let’s check out\n"
	.string "the other matches!\p"
	.string "Turn your attention to\n"
	.string "the giant screen!$"

PW_Worlds_Text_Lost:
	.string "Announcer: It’s over! {STR_VAR_1} wins,\n"
	.string "and goes on to the next round!$"

PW_Worlds_Text_WonAgain:
	.string "Announcer: It’s over! {PLAYER} wins the\n"
	.string "World Championships once again!$"

PW_Worlds_Text_Champion:
	.string "Announcer: It’s over! It’s all over!\n"
	.string "{PLAYER} has won the final!\p"
	.string "The whole stadium is on its feet!$"

PW_Worlds_Text_Crown:
	.string "{PLAYER}! What a battle!\p"
	.string "Gym Leaders, the Elite Four, Frontier\n"
	.string "Brains, Champions… The whole world came,\l"
	.string "and you’re the one left standing.\p"
	.string "Give the crowd a wave! From today on,\n"
	.string "you are the first…\p"
	.string "Pokémon World Champion!$"

PW_Worlds_Text_Crowned:
	.string "{PLAYER} was crowned the\n"
	.string "Pokémon World Champion!$"

PW_Worlds_Text_Ribbons:
	.string "{PLAYER}’s Pokémon were given the\n"
	.string "World Champion Ribbon!$"

PW_Worlds_Text_CrownAfter:
	.string "Your Pokémon have earned it as much as\n"
	.string "you have.\p"
	.string "Let’s hear it one more time for our\n"
	.string "World Champion!$"

PW_Worlds_Text_BackWon:
	.string "Congratulations on your win!\n"
	.string "Your Pokémon are fully healed.$"

PW_Worlds_Text_BackLost:
	.string "That was a wonderful battle.\p"
	.string "The World Championships are held again\n"
	.string "and again. Please come back any time!$"

PW_Worlds_Text_BackWonAgain:
	.string "Congratulations on winning the World\n"
	.string "Championships, {PLAYER}!\p"
	.string "You already hold the title, so please\n"
	.string "accept these {STR_VAR_2} BP.$"

PW_Worlds_Text_BackCrowned:
	.string "Clay: There’s our World Champion!\p"
	.string "I’ve seen plenty of battles in my day,\n"
	.string "but that one takes the cake.\p"
	.string "The Championships’ll keep on runnin’,\n"
	.string "so come back and battle any time.\p"
	.string "The title’s yours, though. Nobody’s\n"
	.string "takin’ that away from ya!$"
