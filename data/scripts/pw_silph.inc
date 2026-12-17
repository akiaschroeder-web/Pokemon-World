@ Pokémon World: Silph Co. in later Kanto (Heart & Soul's Saffron): the elevator and the top floor
@ (maps from tools/pokemon_world/silph_world.py; the lobby officer's move, story_world.py)
SilphCo_11F_Hns_MapScripts::
	.byte 0

SilphCo_Elevator_Hns_MapScripts::
	.byte 0

PW_Silph_EventScript_Elevator::
	lockall
	goto_if_unset FLAG_HIDE_GOLDENROD_ROCKETS, PW_Silph_EventScript_ElevatorOff
	setvar VAR_0x8004, 1
	callnative PW_SilphElevatorFloor
	special DrawElevatorCurrentFloorWindow
	message gText_WantWhichFloor
	waitmessage
	dynmultichoice 23, 1, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Silph_Text_11F, PW_Silph_Text_1F
	switch VAR_RESULT
	case 0, PW_Silph_EventScript_To11F
	case 1, PW_Silph_EventScript_To1F
	goto SilphCo_Elevator_EventScript_ExitFloorSelect
	end

PW_Silph_EventScript_To11F::
	setvar VAR_0x8006, 14
	setdynamicwarp MAP_SILPH_CO_11F_HNS, 255, 13, 3
	goto_if_eq VAR_ELEVATOR_FLOOR, 14, SilphCo_Elevator_EventScript_ExitFloorSelect
	call SilphCo_Elevator_EventScript_MoveElevator
	setvar VAR_ELEVATOR_FLOOR, 14
	goto SilphCo_Elevator_EventScript_ExitFloorSelect
	end

PW_Silph_EventScript_To1F::
	setvar VAR_0x8006, 4
	setdynamicwarp MAP_SAFFRON_CITY_SILPH_CO_HNS, 255, 22, 3
	goto_if_eq VAR_ELEVATOR_FLOOR, 4, SilphCo_Elevator_EventScript_ExitFloorSelect
	call SilphCo_Elevator_EventScript_MoveElevator
	setvar VAR_ELEVATOR_FLOOR, 4
	goto SilphCo_Elevator_EventScript_ExitFloorSelect
	end

PW_Silph_EventScript_ElevatorOff:
	msgbox PW_Silph_Text_ElevatorOff, MSGBOX_DEFAULT
	releaseall
	end

@ the lobby's officer, by the elevator once the Radio Tower's free (he still has the Up-Grade for a visitor)
PW_Silph_EventScript_OfficerAside::
	lock
	faceplayer
	goto_if_set FLAG_GOT_UP_GRADE, PW_Silph_EventScript_OfficerAsideAfter
	msgbox PW_Silph_Text_OfficerAside, MSGBOX_DEFAULT
	giveitem ITEM_UP_GRADE
	goto_if_eq VAR_RESULT, FALSE, PW_Silph_EventScript_OfficerAsideEnd
	setflag FLAG_GOT_UP_GRADE
PW_Silph_EventScript_OfficerAsideAfter:
	msgbox PW_Silph_Text_OfficerAsideAfter, MSGBOX_DEFAULT
PW_Silph_EventScript_OfficerAsideEnd:
	release
	end

PW_Silph_EventScript_President::
	lock
	faceplayer
	goto_if_set FLAG_PW_STRANGE_BALLS_MADE, PW_Silph_EventScript_PresidentBalls
	checkitem ITEM_STRANGE_BALL_BLUEPRINT
	goto_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_TakeBlueprint
	msgbox PW_Silph_Text_President, MSGBOX_DEFAULT
	release
	end

PW_Silph_EventScript_PresidentBalls:
	msgbox PW_Silph_Text_PresidentBalls, MSGBOX_DEFAULT
	release
	end

PW_Silph_EventScript_Secretary::
	msgbox PW_Silph_Text_Secretary, MSGBOX_NPC
	end

PW_Silph_EventScript_FloorSign::
	msgbox PW_Silph_Text_FloorSign, MSGBOX_SIGN
	end

PW_Silph_Text_11F:
	.string "11F$"

PW_Silph_Text_1F:
	.string "1F$"

PW_Silph_Text_ElevatorOff:
	.string "The elevator is out of service.$"

PW_Silph_Text_OfficerAside:
	.string "The elevator's running again now\n"
	.string "that Team Rocket's gone for good.\p"
	.string "The President's office is on 11F.\n"
	.string "Oh, and since you came all this way,\l"
	.string "have this neat little souvenir.$"

PW_Silph_Text_OfficerAsideAfter:
	.string "The elevator's running again.\n"
	.string "The President's office is on 11F.$"

PW_Silph_Text_President:
	.string "PRESIDENT: Welcome to Silph Co.!\p"
	.string "After that trouble with Team Rocket\n"
	.string "in Johto, I'm glad to have visitors.\p"
	.string "We're always looking for new ideas.\n"
	.string "Old ones, too!$"

PW_Silph_Text_PresidentBalls:
	.string "PRESIDENT: Our Strange Balls are\n"
	.string "selling wonderfully!\p"
	.string "An ancient design, a modern\n"
	.string "factory. Thank you again!$"

PW_Silph_Text_Secretary:
	.string "The President's in a good mood.\n"
	.string "Business is booming again!$"

PW_Silph_Text_FloorSign:
	.string "SILPH CO. HEAD OFFICE\n"
	.string "11F$"
