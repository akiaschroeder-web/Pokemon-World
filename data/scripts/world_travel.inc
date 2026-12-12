@ Pokémon World: World Travel between the regions (src/world_travel.c)

@ ---------------------------------------------------------------- ships

@ A harbour's sailor, before their own menu: VAR_RESULT TRUE if the player wants to sail to One Island
@ (only asked once the ships' routes are open)
WorldTravel_EventScript_AskOneIsland::
	setvar VAR_0x8004, WT_MODE_SHIP
	specialvar VAR_RESULT, WorldTravel_ModeOpen
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox WorldTravel_Text_SailToOneIsland, MSGBOX_YESNO
	return

@ After the harbour's departure scene
WorldTravel_EventScript_ArriveOneIsland::
	special WorldTravel_SailToOneIsland
	waitstate
	release
	end

@ Hulbury's pier (Galar): a sailor by the moored ship (data/maps/Hulbury_5_Swsh/map.json)
Hulbury_5_Swsh_EventScript_WorldSailor::
	lock
	faceplayer
	call WorldTravel_EventScript_AskOneIsland
	goto_if_eq VAR_RESULT, TRUE, Hulbury_5_Swsh_EventScript_WorldSail
	msgbox WorldTravel_Text_HulburyCargo, MSGBOX_DEFAULT
	closemessage
	release
	end

Hulbury_5_Swsh_EventScript_WorldSail::
	msgbox WorldTravel_Text_SettingSail, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_HULBURY_WORLD_SAILOR, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	delay 20
	hideobjectat LOCALID_HULBURY_WORLD_SAILOR, MAP_HULBURY_5_SWSH
	playse SE_EXIT
	hideplayer
	delay 30
	playse SE_SHIP
	setvar VAR_0x8004, LOCALID_HULBURY_WORLD_SHIP
	call Common_EventScript_FerryDepart
	goto WorldTravel_EventScript_ArriveOneIsland
	end

@ One Island's sailor: the Sevii Islands, or overseas
WorldTravel_EventScript_OneIslandSailor::
	message Text_WhereDoYouWantToSail
	waitmessage
	dynmultipush WorldTravel_Text_SeviiIslands, 0
	dynmultipush WorldTravel_Text_Overseas, 1
	dynmultipush WorldTravel_Text_Cancel, 2
	dynmultistack 0, 0, FALSE, 3, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 1, WorldTravel_EventScript_OneIslandOverseas
	goto_if_ne VAR_RESULT, 0, WorldTravel_EventScript_Goodbye
	setvar VAR_0x8004, SEAGALLOP_ONE_ISLAND
	goto EventScript_ChooseDestFromOneIsland
	end

WorldTravel_EventScript_OneIslandOverseas::
	message WorldTravel_Text_WhichHarbour
	waitmessage
	setvar VAR_0x8004, WT_MODE_SHIP
	special WorldTravel_PushDestinations
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, WT_CANCEL, WorldTravel_EventScript_Goodbye
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, WorldTravel_EventScript_Goodbye
	copyvar VAR_0x8007, VAR_RESULT
	setvar VAR_0x8004, SEAGALLOP_ONE_ISLAND
	setvar VAR_0x8006, SEAGALLOP_WORLD
	goto EventScript_SailToDest
	end

WorldTravel_EventScript_Goodbye::
	msgbox WorldTravel_Text_SeeYou, MSGBOX_DEFAULT
	closemessage
	release
	end

@ ---------------------------------------------------------------- the Undersea Line

@ The Magnet Train attendants (Goldenrod, Saffron): the Undersea Line's menu, with the Magnet Train's
@ own stop in it when the player has a Pass. VAR_RESULT: the stop (WT_CANCEL to stop talking)
WorldTravel_EventScript_TrainMenu::
	message WorldTravel_Text_WhichStation
	waitmessage
	setvar VAR_0x8004, WT_MODE_TRAIN
	special WorldTravel_PushDestinations
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, WorldTravel_EventScript_TrainMenuCancel
	return

WorldTravel_EventScript_TrainMenuCancel::
	setvar VAR_RESULT, WT_CANCEL
	return

@ Anville and Wyndon's attendants (no Magnet Train there: the doors close, then the ride)
WorldTravel_EventScript_TrainAttendant::
	lock
	faceplayer
	setvar VAR_0x8004, WT_MODE_TRAIN
	specialvar VAR_RESULT, WorldTravel_ModeOpen
	goto_if_eq VAR_RESULT, FALSE, WorldTravel_EventScript_TrainClosed
	msgbox WorldTravel_Text_UnderseaWelcome, MSGBOX_DEFAULT
	call WorldTravel_EventScript_TrainMenu
	goto_if_eq VAR_RESULT, WT_CANCEL, WorldTravel_EventScript_Goodbye
	copyvar VAR_0x8005, VAR_RESULT
	specialvar VAR_RESULT, WorldTravel_UnovaClosed
	goto_if_eq VAR_RESULT, TRUE, WorldTravel_EventScript_UnovaNoTrains
	msgbox WorldTravel_Text_AllAboard, MSGBOX_DEFAULT
	closemessage
	playse SE_EXIT
	waitse
	fadescreen FADE_TO_BLACK
	playse SE_TRUCK_MOVE
	special WorldTravel_Depart
	waitstate
	release
	end

WorldTravel_EventScript_TrainClosed::
	msgbox WorldTravel_Text_UnderseaClosed, MSGBOX_DEFAULT
	closemessage
	release
	end

@ ---------------------------------------------------------------- Skyla's cargo planes

WorldTravel_EventScript_PlaneAttendant::
	lock
	faceplayer
	setvar VAR_0x8004, WT_MODE_PLANE
	specialvar VAR_RESULT, WorldTravel_ModeOpen
	goto_if_eq VAR_RESULT, FALSE, WorldTravel_EventScript_PlaneClosed
	msgbox WorldTravel_Text_PlaneWelcome, MSGBOX_DEFAULT
	message WorldTravel_Text_PlaneWhereTo
	waitmessage
	setvar VAR_0x8004, WT_MODE_PLANE
	special WorldTravel_PushDestinations
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, WT_CANCEL, WorldTravel_EventScript_Goodbye
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, WorldTravel_EventScript_Goodbye
	copyvar VAR_0x8005, VAR_RESULT
	specialvar VAR_RESULT, WorldTravel_UnovaClosed
	goto_if_eq VAR_RESULT, TRUE, WorldTravel_EventScript_UnovaNoFlights
	msgbox WorldTravel_Text_PlaneBoard, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special WorldTravel_Depart
	waitstate
	release
	end

@ Pokémon World: Unova waits for its time skip (src/unova_time_skip.c): only the ship goes there
WorldTravel_EventScript_UnovaNoFlights::
	msgbox WorldTravel_Text_UnovaNoFlights, MSGBOX_DEFAULT
	closemessage
	release
	end

WorldTravel_EventScript_UnovaNoTrains::
	msgbox WorldTravel_Text_UnovaNoTrains, MSGBOX_DEFAULT
	closemessage
	release
	end

WorldTravel_EventScript_PlaneClosed::
	msgbox WorldTravel_Text_PlaneClosed, MSGBOX_DEFAULT
	closemessage
	release
	end

@ ---------------------------------------------------------------- text

WorldTravel_Text_SailToOneIsland::
	.string "We've a ship leaving for ONE ISLAND,\n"
	.string "the gateway to the world's harbors.\p"
	.string "Would you like to sail there?$"

WorldTravel_Text_HulburyCargo::
	.string "This ship only carries cargo for now.\n"
	.string "Maybe someday it'll take passengers!$"

WorldTravel_Text_SettingSail::
	.string "All aboard!\n"
	.string "We're setting sail!$"

WorldTravel_Text_SeviiIslands::
	.string "SEVII ISLANDS$"

WorldTravel_Text_Overseas::
	.string "OVERSEAS$"

WorldTravel_Text_Cancel::
	.string "CANCEL$"

WorldTravel_Text_WhichHarbour::
	.string "Which harbor would you like to sail to?$"

WorldTravel_Text_SeeYou::
	.string "Come back anytime!$"

WorldTravel_Text_UnderseaWelcome::
	.string "Welcome to the UNDERSEA LINE!\n"
	.string "Our trains run beneath the ocean,\l"
	.string "linking the regions' great cities.$"

WorldTravel_Text_WhichStation::
	.string "Which station will you travel to?$"

WorldTravel_Text_AllAboard::
	.string "All aboard!\n"
	.string "Please mind the doors.$"

WorldTravel_Text_MagnetNeedsPass::
	.string "The MAGNET TRAIN needs a PASS.\n"
	.string "Sorry about that!$"

WorldTravel_Text_UnderseaClosed::
	.string "The UNDERSEA LINE isn't running\n"
	.string "at the moment. Sorry about that!$"

WorldTravel_Text_PlaneWelcome::
	.string "Hi there! This is SKYLA's CARGO\n"
	.string "SERVICE. We fly all over the world!$"

WorldTravel_Text_PlaneWhereTo::
	.string "Where would you like to fly?$"

WorldTravel_Text_PlaneBoard::
	.string "Climb aboard! We'll be taking off\n"
	.string "right away!$"

WorldTravel_Text_UnovaNoFlights::
	.string "Oh, sorry! UNOVA isn't taking any\n"
	.string "flights right now.\p"
	.string "If you need to get there, the ships\n"
	.string "from ONE ISLAND still sail to\l"
	.string "VIRBANK CITY.$"

WorldTravel_Text_UnovaNoTrains::
	.string "Sorry! The line to UNOVA is closed\n"
	.string "right now.\p"
	.string "The ships from ONE ISLAND still sail\n"
	.string "to VIRBANK CITY, though.$"

WorldTravel_Text_PlaneClosed::
	.string "SKYLA's CARGO SERVICE is only flying\n"
	.string "cargo right now. Sorry about that!$"
