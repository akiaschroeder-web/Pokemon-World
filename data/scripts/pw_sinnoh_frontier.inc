@ Pokémon World: the challenges of Sinnoh's Battle Frontier (src/pw_sinnoh_frontier.c). The maps and who stands where:
@ tools/pokemon_world/platinum_frontier_maps.py. In each room: object 1 the attendant, 2 the opponent, 3 Lady Caitlin.

	.set SNF_FOE_FLAG, FLAG_TEMP_11
	.set SNF_LADY_FLAG, FLAG_TEMP_12

	.macro snf_line id:req
	setvar VAR_0x8005, \id
	special PW_SnfLine
	.endm

	.macro snf_say id:req, type=MSGBOX_DEFAULT
	snf_line \id
	msgbox gStringVar4, \type
	.endm

@ each lobby and corridor as it's entered
PwSnf_OnTransition::
	special PW_SnfPhase
	end

PwSnf_OnRoomTransition::
	setflag SNF_FOE_FLAG
	setflag SNF_LADY_FLAG
	special PW_SnfPhase
	end

@ ---------------------------------------------------------------------------------------------
@ At the counter

	.macro snf_desk name:req, facility:req
	.global PwSnf_EventScript_\name\()Desk
PwSnf_EventScript_\name\()Desk:
	lock
	faceplayer
	setvar VAR_TEMP_4, \facility
	goto PwSnf_EventScript_Desk
	.endm

	snf_desk Castle, SNF_CASTLE
	snf_desk Factory, SNF_FACTORY
	snf_desk FactoryOpen, SNF_FACTORY_OPEN
	snf_desk Hall, SNF_HALL
	snf_desk Arcade, SNF_ARCADE
	snf_desk Tower, SNF_TOWER
	snf_desk TowerDouble, SNF_TOWER_DOUBLE

PwSnf_EventScript_Desk:
	copyvar VAR_0x8004, VAR_TEMP_4
	special PW_SnfDesk
	call_if_eq VAR_RESULT, TRUE, PwSnf_EventScript_DeskLeft
	snf_say SNF_LINE_WELCOME
PwSnf_EventScript_DeskMenu:
	setvar VAR_0x8005, 0
	setvar VAR_0x8004, SNF_MENU_DESK
	special PW_SnfMenu
	message gStringVar4
	waitmessage
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	special PW_SnfPick
	goto_if_eq VAR_RESULT, SNF_DO_GO, PwSnf_EventScript_DeskGo
	goto_if_eq VAR_RESULT, SNF_DO_QUIT, PwSnf_EventScript_DeskBye
	msgbox gStringVar4, MSGBOX_DEFAULT
	goto PwSnf_EventScript_DeskMenu

PwSnf_EventScript_DeskLeft:
	snf_say SNF_LINE_LEFT
	return

PwSnf_EventScript_DeskBye:
	snf_say SNF_LINE_BYE
	closemessage
	release
	end

PwSnf_EventScript_DeskGo:
	goto_if_eq VAR_TEMP_4, SNF_FACTORY, PwSnf_EventScript_DeskSave
	goto_if_eq VAR_TEMP_4, SNF_FACTORY_OPEN, PwSnf_EventScript_DeskSave
	snf_say SNF_LINE_CHOOSE
	closemessage
	fadescreen FADE_TO_BLACK
	special PW_SnfChoose
	waitstate
	goto_if_eq VAR_RESULT, FALSE, PwSnf_EventScript_DeskMenu
	special PW_SnfOtherMon
	goto_if_eq VAR_RESULT, FALSE, PwSnf_EventScript_DeskSave
	snf_say SNF_LINE_HALL, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PwSnf_EventScript_DeskMenu
PwSnf_EventScript_DeskSave:
	snf_say SNF_LINE_SAVE
	closemessage
	setvar VAR_0x8004, TRUE
	special PW_SnfMark
	call Common_EventScript_SaveGame
	goto_if_eq VAR_RESULT, 0, PwSnf_EventScript_DeskNotSaved
	snf_say SNF_LINE_THISWAY
	closemessage
	special PW_SnfBegin
	goto_if_eq VAR_TEMP_4, SNF_CASTLE, PwSnf_EventScript_ToCastle
	goto_if_eq VAR_TEMP_4, SNF_FACTORY, PwSnf_EventScript_ToFactory
	goto_if_eq VAR_TEMP_4, SNF_FACTORY_OPEN, PwSnf_EventScript_ToFactory
	goto_if_eq VAR_TEMP_4, SNF_HALL, PwSnf_EventScript_ToHall
	goto_if_eq VAR_TEMP_4, SNF_ARCADE, PwSnf_EventScript_ToArcade
	warp MAP_SINNOH_FRONTIER_TOWER_CORRIDOR, 2, 3
	goto PwSnf_EventScript_Gone

PwSnf_EventScript_DeskNotSaved:
	setvar VAR_0x8004, FALSE
	special PW_SnfMark
	goto PwSnf_EventScript_DeskMenu

PwSnf_EventScript_ToCastle:
	warp MAP_SINNOH_FRONTIER_CASTLE_CORRIDOR, 18, 6
	goto PwSnf_EventScript_Gone
PwSnf_EventScript_ToFactory:
	warp MAP_SINNOH_FRONTIER_FACTORY_CORRIDOR, 7, 12
	goto PwSnf_EventScript_Gone
PwSnf_EventScript_ToHall:
	warp MAP_SINNOH_FRONTIER_HALL_CORRIDOR, 7, 11
	goto PwSnf_EventScript_Gone
PwSnf_EventScript_ToArcade:
	warp MAP_SINNOH_FRONTIER_ARCADE_CORRIDOR, 11, 11
PwSnf_EventScript_Gone:
	waitstate
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ The corridors

	.macro snf_corridor name:req, map:req, x:req, y:req
	.global PwSnf_EventScript_\name\()Corridor
PwSnf_EventScript_\name\()Corridor:
	lockall
	setvar VAR_TEMP_1, 0
	applymovement LOCALID_PLAYER, PwSnf_Movement_\name\()Corridor
	waitmovement 0
	warp \map, \x, \y
	goto PwSnf_EventScript_Gone
	.endm

	snf_corridor Castle, MAP_SINNOH_FRONTIER_CASTLE_ROOM, 8, 14
	snf_corridor Factory, MAP_SINNOH_FRONTIER_FACTORY_ROOM, 7, 11
	snf_corridor Hall, MAP_SINNOH_FRONTIER_HALL_ROOM, 8, 12
	snf_corridor Arcade, MAP_SINNOH_FRONTIER_ARCADE_ROOM, 7, 18
	snf_corridor Tower, MAP_SINNOH_FRONTIER_TOWER_ROOM, 7, 10

PwSnf_Movement_CastleCorridor:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	step_end

PwSnf_Movement_FactoryCorridor:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

PwSnf_Movement_HallCorridor:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

PwSnf_Movement_ArcadeCorridor:
	walk_up
	walk_up
	walk_up
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	step_end

PwSnf_Movement_TowerCorridor:
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	step_end

@ ---------------------------------------------------------------------------------------------
@ The rooms: a whole round each. VAR_TEMP_2 = battles done, VAR_TEMP_3 = what's next

	.macro snf_room name:req
	.global PwSnf_EventScript_\name\()Room
PwSnf_EventScript_\name\()Room:
	lockall
	setvar VAR_TEMP_1, 0
	setvar VAR_TEMP_2, 0
	applymovement LOCALID_PLAYER, PwSnf_Movement_\name\()In
	waitmovement 0
	call PwSnf_\name\()_Start
PwSnf_\name\()_Next:
	setvar VAR_TEMP_3, SNF_DO_GO
	call PwSnf_\name\()_Before
	goto_if_eq VAR_TEMP_3, SNF_DO_QUIT, PwSnf_\name\()_Over
	goto_if_eq VAR_TEMP_3, SNF_DO_SKIP, PwSnf_\name\()_Pass
	closemessage
	clearflag SNF_FOE_FLAG
	addobject 2
	applymovement 2, PwSnf_Movement_\name\()FoeIn
	waitmovement 0
	call PwSnf_\name\()_With
	snf_say SNF_LINE_FOE
	closemessage
	call PwSnf_\name\()_Board
	goto_if_eq VAR_TEMP_3, SNF_DO_SKIP, PwSnf_\name\()_Skip
	special PW_SnfBattle
	waitstate
	setvar VAR_0x8004, FALSE
	goto PwSnf_\name\()_Done
PwSnf_\name\()_Skip:
	setvar VAR_0x8004, TRUE
PwSnf_\name\()_Done:
	special PW_SnfAfter
	copyvar VAR_TEMP_3, VAR_RESULT
	goto_if_eq VAR_TEMP_3, SNF_LOST, PwSnf_\name\()_Over
	call PwSnf_EventScript_BrainAfter
	call PwSnf_\name\()_Without
	applymovement 2, PwSnf_Movement_\name\()FoeOut
	waitmovement 0
	removeobject 2
	goto PwSnf_\name\()_Won
PwSnf_\name\()_Pass:
	setvar VAR_0x8004, TRUE
	special PW_SnfAfter
	copyvar VAR_TEMP_3, VAR_RESULT
PwSnf_\name\()_Won:
	goto_if_eq VAR_TEMP_3, SNF_ROUND_DONE, PwSnf_\name\()_Over
	call PwSnf_\name\()_Rest
	addvar VAR_TEMP_2, 1
	goto PwSnf_\name\()_Next
PwSnf_\name\()_Over:
	closemessage
	special PW_SnfEnd
	goto PwSnf_\name\()_Leave
	.endm

	snf_room Castle
	snf_room Factory
	snf_room Hall
	snf_room Arcade
	snf_room Tower

PwSnf_Castle_Leave:
	warp MAP_SINNOH_FRONTIER_CASTLE_LOBBY, 6, 9
	goto PwSnf_EventScript_Gone
PwSnf_Hall_Leave:
	warp MAP_SINNOH_FRONTIER_HALL_LOBBY, 7, 9
	goto PwSnf_EventScript_Gone
PwSnf_Arcade_Leave:
	warp MAP_SINNOH_FRONTIER_ARCADE_LOBBY, 14, 6
	goto PwSnf_EventScript_Gone
PwSnf_Factory_Leave:
	special PW_SnfFacility
	goto_if_eq VAR_RESULT, SNF_FACTORY_OPEN, PwSnf_Factory_LeaveOpen
	warp MAP_SINNOH_FRONTIER_FACTORY_LOBBY, 21, 7
	goto PwSnf_EventScript_Gone
PwSnf_Factory_LeaveOpen:
	warp MAP_SINNOH_FRONTIER_FACTORY_LOBBY, 23, 7
	goto PwSnf_EventScript_Gone
PwSnf_Tower_Leave:
	special PW_SnfFacility
	goto_if_eq VAR_RESULT, SNF_TOWER_DOUBLE, PwSnf_Tower_LeaveDouble
	warp MAP_SINNOH_FRONTIER_TOWER_LOBBY, 15, 6
	goto PwSnf_EventScript_Gone
PwSnf_Tower_LeaveDouble:
	warp MAP_SINNOH_FRONTIER_TOWER_LOBBY, 11, 6
	goto PwSnf_EventScript_Gone

@ the ordinary kind (the Tower): the next opponent, then the question whether to go on
PwSnf_Castle_Before:
PwSnf_Tower_Before:
PwSnf_Arcade_Before:
	special PW_SnfPrepare
	call_if_ne VAR_RESULT, 0, PwSnf_EventScript_BrainComes
	special PW_SnfFacility
	goto_if_eq VAR_RESULT, SNF_CASTLE, PwSnf_EventScript_NextMenu
	goto_if_ne VAR_TEMP_2, 0, PwSnf_EventScript_NextMenu
	return

PwSnf_EventScript_BrainComes:
	snf_say SNF_LINE_BRAIN
	return

PwSnf_EventScript_BrainAfter:
	special PW_SnfWasBrain
	goto_if_eq VAR_RESULT, 0, PwSnf_EventScript_Return
	snf_say SNF_LINE_AFTER
	closemessage
	return

@ -> VAR_TEMP_3
PwSnf_EventScript_NextMenu:
	setvar VAR_0x8005, 0
PwSnf_EventScript_NextMenuAgain:
	setvar VAR_0x8004, SNF_MENU_NEXT
	special PW_SnfMenu
	message gStringVar4
	waitmessage
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	special PW_SnfPick
	copyvar VAR_TEMP_3, VAR_RESULT
	setvar VAR_0x8005, 1
	goto_if_eq VAR_TEMP_3, SNF_DO_LOOP, PwSnf_EventScript_NextMenuAgain
	goto_if_eq VAR_TEMP_3, SNF_DO_SAY, PwSnf_EventScript_NextMenuSay
	goto_if_eq VAR_TEMP_3, SNF_DO_MON, PwSnf_EventScript_NextMenuMon
	goto_if_eq VAR_TEMP_3, SNF_DO_QUIT, PwSnf_EventScript_NextMenuQuit
	closemessage
PwSnf_EventScript_Return:
	return

PwSnf_EventScript_NextMenuSay:
	msgbox gStringVar4, MSGBOX_DEFAULT
	setvar VAR_0x8005, 1
	goto PwSnf_EventScript_NextMenuAgain

PwSnf_EventScript_NextMenuMon:
	closemessage
	special ChoosePartyMon
	waitstate
	special PW_SnfMonPicked
	goto_if_eq VAR_RESULT, TRUE, PwSnf_EventScript_NextMenuSay
	setvar VAR_0x8005, 1
	goto PwSnf_EventScript_NextMenuAgain

PwSnf_EventScript_NextMenuQuit:
	snf_say SNF_LINE_QUIT, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PwSnf_EventScript_NextMenu
	setvar VAR_TEMP_3, SNF_DO_QUIT
	return

PwSnf_Tower_Rest:
PwSnf_Arcade_Rest:
PwSnf_Factory_Rest:
	snf_say SNF_LINE_HEALED
PwSnf_Hall_Rest:
	closemessage
	return

@ the Castle: nobody heals; points instead
PwSnf_Castle_Rest:
	snf_say SNF_LINE_POINTS
	closemessage
	return

PwSnf_Castle_Start:
PwSnf_Hall_Start:
PwSnf_Arcade_Start:
PwSnf_Tower_Start:
PwSnf_Castle_Board:
PwSnf_Factory_Board:
PwSnf_Hall_Board:
PwSnf_Tower_Board:
PwSnf_Factory_With:
PwSnf_Hall_With:
PwSnf_Arcade_With:
PwSnf_Tower_With:
PwSnf_Factory_Without:
PwSnf_Hall_Without:
PwSnf_Arcade_Without:
PwSnf_Tower_Without:
	return

@ Lady Caitlin comes with Darach, until she's off to Unova
PwSnf_Castle_With:
	special PW_SnfWasBrain
	goto_if_eq VAR_RESULT, 0, PwSnf_EventScript_Return
	special PW_SnfCaitlin
	goto_if_eq VAR_RESULT, FALSE, PwSnf_EventScript_Return
	clearflag SNF_LADY_FLAG
	addobject 3
	applymovement 3, PwSnf_Movement_LadyIn
	waitmovement 0
	msgbox PwSnf_Text_LadyBefore, MSGBOX_DEFAULT
	closemessage
	setvar VAR_TEMP_5, 1
	return

PwSnf_Castle_Without:
	goto_if_ne VAR_TEMP_5, 1, PwSnf_EventScript_Return
	setvar VAR_TEMP_5, 0
	msgbox PwSnf_Text_LadyAfter, MSGBOX_DEFAULT
	closemessage
	applymovement 3, PwSnf_Movement_LadyOut
	waitmovement 0
	removeobject 3
	return

PwSnf_Text_LadyBefore:
	.string "Caitlin: Darach, I should like to see\n"
	.string "an elegant battle.$"

PwSnf_Text_LadyAfter:
	.string "Caitlin: That was worth leaving my\n"
	.string "room for. You may come again.$"

@ the Factory: six rentals to choose from, and a swap after each win
PwSnf_Factory_Start:
	fadescreen FADE_TO_BLACK
	special PW_SnfRent
	waitstate
	special PW_SnfRented
	return

PwSnf_Factory_Before:
	special PW_SnfFactoryNext
	goto_if_ne VAR_RESULT, 0, PwSnf_Factory_Brain
	snf_say SNF_LINE_HINT
	goto PwSnf_Factory_Swap
PwSnf_Factory_Brain:
	snf_say SNF_LINE_BRAIN
PwSnf_Factory_Swap:
	goto_if_eq VAR_TEMP_2, 0, PwSnf_Factory_Ready
	msgbox PwSnf_Text_Swap, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PwSnf_Factory_Ready
	closemessage
	fadescreen FADE_TO_BLACK
	special PW_SnfSwap
	waitstate
	special PW_SnfSwapped
PwSnf_Factory_Ready:
	special PW_SnfReady
	goto_if_ne VAR_TEMP_2, 0, PwSnf_EventScript_NextMenu
	return

PwSnf_Text_Swap:
	.string "Would you like to swap a Pokémon\n"
	.string "with the Trainer you just beat?$"

@ the Hall: its board of types
PwSnf_Hall_Before:
	closemessage
	fadescreen FADE_TO_BLACK
	special PW_SnfHallBoard
	waitstate
	special PW_SnfHallChosen
	copyvar VAR_TEMP_3, VAR_RESULT
	goto_if_eq VAR_TEMP_3, SNF_DO_QUIT, PwSnf_Hall_Quit
	goto_if_eq VAR_TEMP_3, SNF_DO_SAY, PwSnf_EventScript_BrainComes
	return

PwSnf_Hall_Quit:
	snf_say SNF_LINE_QUIT, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PwSnf_Hall_Before
	setvar VAR_TEMP_3, SNF_DO_QUIT
	return

@ the Arcade: its Game Board
PwSnf_Arcade_Board:
	fadescreen FADE_TO_BLACK
	special PW_SnfArcadeBoard
	waitstate
PwSnf_Arcade_Event:
	special PW_SnfArcadeEvent
	copyvar VAR_TEMP_3, VAR_RESULT
	msgbox gStringVar4, MSGBOX_DEFAULT
	goto_if_eq VAR_TEMP_3, SNF_DO_LOOP, PwSnf_Arcade_Event
	closemessage
	return

@ ---------------------------------------------------------------------------------------------
@ Back at the counter

PwSnf_EventScript_BackWest::
	lockall
	applymovement LOCALID_PLAYER, Common_Movement_FaceLeft
	waitmovement 0
	goto PwSnf_EventScript_Back

PwSnf_EventScript_BackNorth::
	lockall
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
PwSnf_EventScript_Back:
	setvar VAR_TEMP_1, 0
	snf_say SNF_LINE_RESULT
	special PW_SnfPay
	goto_if_eq VAR_RESULT, FALSE, PwSnf_EventScript_BackPrint
	playfanfare MUS_OBTAIN_ITEM
	message PwSnf_Text_Points
	waitmessage
	waitfanfare
	waitbuttonpress
PwSnf_EventScript_BackPrint:
	special PW_SnfNewPrint
	goto_if_eq VAR_RESULT, 0, PwSnf_EventScript_BackSave
	snf_line SNF_LINE_PRINT
	playfanfare MUS_OBTAIN_SYMBOL
	message gStringVar4
	waitmessage
	waitfanfare
	waitbuttonpress
PwSnf_EventScript_BackSave:
	msgbox PwSnf_Text_Record, MSGBOX_DEFAULT
	closemessage
	call Common_EventScript_SaveGame
	snf_say SNF_LINE_BYE
	closemessage
	releaseall
	end

PwSnf_Text_Points:
	.string "{PLAYER} received {STR_VAR_1} BP!$"

PwSnf_Text_Record:
	.string "Let me record your results.$"

@ ---------------------------------------------------------------------------------------------

PwSnf_Movement_CastleIn:
	walk_up
	walk_up
	step_end
PwSnf_Movement_CastleFoeIn:
	walk_down
	walk_down
	step_end
PwSnf_Movement_CastleFoeOut:
	walk_up
	walk_up
	step_end
PwSnf_Movement_LadyIn:
	walk_right
	walk_right
	walk_down
	step_end
PwSnf_Movement_LadyOut:
	walk_up
	walk_left
	walk_left
	step_end

PwSnf_Movement_FactoryIn:
	walk_up
	walk_up
	step_end
PwSnf_Movement_FactoryFoeIn:
	walk_down
	walk_down
	walk_down
	step_end
PwSnf_Movement_FactoryFoeOut:
	walk_up
	walk_up
	walk_up
	step_end

PwSnf_Movement_HallIn:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_left
	walk_left
	walk_left
	walk_down
	walk_in_place_faster_right
	step_end
PwSnf_Movement_HallFoeIn:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_right
	walk_right
	walk_right
	walk_down
	walk_in_place_faster_left
	step_end
PwSnf_Movement_HallFoeOut:
	walk_up
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

PwSnf_Movement_ArcadeIn:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end
PwSnf_Movement_ArcadeFoeIn:
	walk_down
	walk_down
	step_end
PwSnf_Movement_ArcadeFoeOut:
	walk_up
	walk_up
	step_end

PwSnf_Movement_TowerIn:
	walk_up
	walk_up
	step_end
PwSnf_Movement_TowerFoeIn:
	walk_down
	walk_down
	step_end
PwSnf_Movement_TowerFoeOut:
	walk_up
	walk_up
	step_end
