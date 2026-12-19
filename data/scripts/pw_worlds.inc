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
PW_Worlds_EventScript_Match::
	lockall
	callnative PW_WorldsNext
	copyvar VAR_0x8006, VAR_RESULT
	applymovement LOCALID_PLAYER, PW_Worlds_Movement_IntoTheRing
	waitmovement 0
	playse SE_APPLAUSE
	call_if_eq VAR_0x8006, FALSE, PW_Worlds_EventScript_Announce
	call_if_eq VAR_0x8006, TRUE, PW_Worlds_EventScript_AnnounceFinal
	setvar VAR_0x8004, 0
	callnative PW_WorldsLine
	call_if_eq VAR_RESULT, TRUE, PW_Worlds_EventScript_Say
	closemessage
	callnative PW_WorldsFight
	waitstate
	callnative PW_WorldsFought
	copyvar VAR_0x8005, VAR_RESULT
	playse SE_APPLAUSE
	goto_if_eq VAR_0x8005, 0, PW_Worlds_EventScript_Lost
	goto_if_eq VAR_0x8005, 2, PW_Worlds_EventScript_Crowned
	goto_if_eq VAR_0x8005, 3, PW_Worlds_EventScript_WonAgain
	msgbox PW_Worlds_Text_Won, MSGBOX_DEFAULT
	closemessage
	callnative PW_WorldsToLobby
	waitstate
	end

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

PW_Worlds_Movement_IntoTheRing:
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

PW_Worlds_Text_Announce:
	.string "Announcer: It’s time for\n"
	.string "{STR_VAR_2}!\p"
	.string "On one side, {PLAYER}! And on the other,\n"
	.string "{STR_VAR_3} {STR_VAR_1}!$"

PW_Worlds_Text_AnnounceFinal:
	.string "Announcer: Ladies and gentlemen, this is\n"
	.string "it! The World Championships’ final!\p"
	.string "It all comes down to these two!\n"
	.string "{PLAYER} against {STR_VAR_3} {STR_VAR_1}!\p"
	.string "And in this battle, anything goes!$"

PW_Worlds_Text_Won:
	.string "Announcer: It’s over! {PLAYER} wins, and\n"
	.string "goes on to the next round!$"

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
