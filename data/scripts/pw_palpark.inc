@ Pokémon World: the Pal Park (Route 221). Maps: tools/pokemon_world/palpark_world.py; code: src/pw_palpark.c.
@ Once a day the clerk asks which region's Pokémon you're after: a Safari Game with Park Balls and fewer steps,
@ that region's Pokémon picked at random.

PalPark_Gate_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, PW_PalPark_Gate_OnTransition
	.byte 0

PalPark_MapScripts::
	.byte 0

PW_PalPark_Gate_OnTransition:
	goto_if_unset FLAG_SYS_SAFARI_MODE, PW_PalPark_Gate_OnTransitionEnd
	special ExitSafariMode
	setvar VAR_TEMP_F, 1
PW_PalPark_Gate_OnTransitionEnd:
	end

@ back from the park: Safari's "time's up", "out of balls" and "retire" (data/scripts/safari_zone.inc)
PW_PalPark_EventScript_Exit::
	special ExitSafariMode
	warp MAP_PAL_PARK_GATE, 4, 3
	waitstate
	end

PW_PalPark_EventScript_OutOfBallsMidBattle::
	special ExitSafariMode
	setwarp MAP_PAL_PARK_GATE, 4, 3
	end

PW_PalPark_EventScript_Clerk::
	lock
	faceplayer
	goto_if_set FLAG_DAILY_PW_PAL_PARK, PW_PalPark_EventScript_ClerkTomorrow
	msgbox PW_PalPark_Text_Welcome, MSGBOX_DEFAULT
	release
	end

PW_PalPark_EventScript_ClerkTomorrow:
	msgbox PW_PalPark_Text_Tomorrow, MSGBOX_DEFAULT
	release
	end

PW_PalPark_EventScript_Counter::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	goto_if_set FLAG_DAILY_PW_PAL_PARK, PW_PalPark_EventScript_CounterTomorrow
	msgbox PW_PalPark_Text_Welcome, MSGBOX_DEFAULT
	getpartysize
	goto_if_ne VAR_RESULT, PARTY_SIZE, PW_PalPark_EventScript_Room
	specialvar VAR_RESULT, ScriptCheckFreePokemonStorageSpace
	goto_if_eq VAR_RESULT, 1, PW_PalPark_EventScript_Room
	msgbox PW_PalPark_Text_NoRoom, MSGBOX_DEFAULT
	goto PW_PalPark_EventScript_Back

PW_PalPark_EventScript_Room:
	message PW_PalPark_Text_WhichRegion
	waitmessage
	dynmultichoice 19, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, PW_PalPark_Text_Kanto, PW_PalPark_Text_Johto, PW_PalPark_Text_Hoenn, PW_PalPark_Text_Sinnoh, PW_PalPark_Text_Unova, PW_PalPark_Text_Kalos, PW_PalPark_Text_Alola, PW_PalPark_Text_Galar, PW_PalPark_Text_Hisui, PW_PalPark_Text_Paldea
	goto_if_ge VAR_RESULT, 10, PW_PalPark_EventScript_Declined
	callnative PW_PalParkChooseRegion
	msgbox PW_PalPark_Text_HereYouGo, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_PalPark_Text_GotBalls
	waitfanfare
	msgbox PW_PalPark_Text_Enjoy, MSGBOX_DEFAULT
	closemessage
	special EnterSafariMode
	callnative PW_PalParkStart
	warp MAP_PAL_PARK, 24, 45
	waitstate
	end

PW_PalPark_EventScript_Declined:
	msgbox PW_PalPark_Text_Declined, MSGBOX_DEFAULT
	goto PW_PalPark_EventScript_Back

PW_PalPark_EventScript_CounterTomorrow:
	msgbox PW_PalPark_Text_Tomorrow, MSGBOX_DEFAULT
PW_PalPark_EventScript_Back:
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, PW_PalPark_Movement_Back
	waitmovement 0
	releaseall
	end

PW_PalPark_Movement_Back:
	walk_down
	step_end

@ stepping down behind the lobby building: back in by its back door (the gate's OnTransition ends the Safari Game)
PW_PalPark_EventScript_Leave::
	lockall
	msgbox PW_PalPark_Text_Leave, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_PalPark_EventScript_Stay
	releaseall
	warp MAP_PAL_PARK_GATE, 4, 2
	waitstate
	end

PW_PalPark_EventScript_Stay:
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, PW_PalPark_Movement_Up
	waitmovement 0
	releaseall
	end

PW_PalPark_Movement_Up:
	walk_up
	step_end

PW_PalPark_EventScript_Guide::
	msgbox PW_PalPark_Text_Guide, MSGBOX_NPC
	end

PW_PalPark_Text_Welcome:
	.string "Welcome to the PAL PARK!\p"
	.string "Here you can catch POKéMON from\n"
	.string "faraway regions with PARK BALLS.\p"
	.string "You may play once a day, and it's\n"
	.string "free of charge!$"

PW_PalPark_Text_WhichRegion:
	.string "What kind of POKéMON are you\n"
	.string "looking to catch today?$"

PW_PalPark_Text_HereYouGo:
	.string "Wonderful! The park is full of\n"
	.string "POKéMON from there today.\p"
	.string "Here are your PARK BALLS.$"

PW_PalPark_Text_GotBalls:
	.string "{PLAYER} received 30 PARK BALLS.$"

PW_PalPark_Text_Enjoy:
	.string "You have 300 steps in the park.\n"
	.string "Good luck, and have fun!$"

PW_PalPark_Text_Declined:
	.string "Oh, maybe another time, then.$"

PW_PalPark_Text_NoRoom:
	.string "Excuse me! Your PC BOXES are full.\n"
	.string "Please make some room first.$"

PW_PalPark_Text_Tomorrow:
	.string "You've already played today.\n"
	.string "Please come back tomorrow!$"

PW_PalPark_Text_Guide:
	.string "Each visit, the PAL PARK fills up\n"
	.string "with POKéMON from the region you ask.\p"
	.string "They change every time, and I hear\n"
	.string "shiny ones turn up more often here!$"

PW_PalPark_Text_Kanto::
	.string "Kanto$"
PW_PalPark_Text_Johto::
	.string "Johto$"
PW_PalPark_Text_Hoenn::
	.string "Hoenn$"
PW_PalPark_Text_Sinnoh::
	.string "Sinnoh$"
PW_PalPark_Text_Unova::
	.string "Unova$"
PW_PalPark_Text_Kalos::
	.string "Kalos$"
PW_PalPark_Text_Alola::
	.string "Alola$"
PW_PalPark_Text_Galar::
	.string "Galar$"
PW_PalPark_Text_Hisui::
	.string "Hisui$"
PW_PalPark_Text_Paldea::
	.string "Paldea$"

PW_PalPark_Text_Leave:
	.string "Go back inside?\n"
	.string "Your PAL PARK game will end.$"
