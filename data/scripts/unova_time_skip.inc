@ Pokémon World: later Unova (src/unova_time_skip.c)

@ Off the boat in Virbank: Bianca calls, and asks the player to come to Aspertia
PW_Unova2_EventScript_BiancaCall::
	lockall
	setflag FLAG_PW_UNOVA2_BIANCA_CALL
	delay 30
	playse SE_POKENAV_CALL
	msgbox PW_Unova2_Text_CallRings, MSGBOX_DEFAULT
	waitse
	checkmet CHAR_BIANCA
	goto_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_BiancaCallKnown
	msgbox PW_Unova2_Text_BiancaCallStranger, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_BiancaCallEnd

PW_Unova2_EventScript_BiancaCallKnown:
	msgbox PW_Unova2_Text_BiancaCallKnown, MSGBOX_DEFAULT
PW_Unova2_EventScript_BiancaCallEnd:
	msgbox PW_Unova2_Text_CallEnded, MSGBOX_DEFAULT
	setmet CHAR_BIANCA
	releaseall
	end

PW_Unova2_Text_CallRings:
	.string "Bzzt... Bzzt...\n"
	.string "A call is coming in!$"

PW_Unova2_Text_CallEnded:
	.string "Click!$"

PW_Unova2_Text_BiancaCallKnown:
	.string "BIANCA: Hello? {PLAYER}?\n"
	.string "It's me, BIANCA!\p"
	.string "I heard you just got off the boat in\n"
	.string "VIRBANK! Welcome back to UNOVA!\p"
	.string "So much has changed in two years...\n"
	.string "I'm PROF. JUNIPER's assistant now!\p"
	.string "Could you come to ASPERTIA CITY?\n"
	.string "It's west of FLOCCESY TOWN.\p"
	.string "There's someone there I'd really like\n"
	.string "you to meet. See you soon!$"

PW_Unova2_Text_BiancaCallStranger:
	.string "Hello? Is this {PLAYER}?\n"
	.string "Um, my name's BIANCA!\p"
	.string "I'm PROF. JUNIPER's assistant. The\n"
	.string "PROFESSOR told me a strong Trainer\l"
	.string "from far away just landed in VIRBANK!\p"
	.string "Could you come to ASPERTIA CITY?\n"
	.string "It's west of FLOCCESY TOWN.\p"
	.string "There's something I'd like to ask\n"
	.string "you there. See you soon!$"

@ Virbank's dock sailor (Black 2's zone 452 script 1's line, then One Island: the way back to the Sevii Islands)
PW_Unova2_EventScript_VirbankSailor::
	lock
	faceplayer
	msgbox PW_Unova2_Text_ShipToCastelia, MSGBOX_DEFAULT
	msgbox PW_Unova2_Text_SailToOneIsland, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Unova2_EventScript_VirbankSailorNo
	msgbox PW_Unova2_Text_AllAboardOneIsland, MSGBOX_DEFAULT
	closemessage
	playse SE_EXIT
	fadescreen FADE_TO_BLACK
	playse SE_SHIP
	goto WorldTravel_EventScript_ArriveOneIsland
	end

PW_Unova2_EventScript_VirbankSailorNo:
	release
	end

PW_Unova2_Text_ShipToCastelia:
	.string "The ship to CASTELIA CITY leaves\n"
	.string "from here!\p"
	.string "It can even cross seas that are too\n"
	.string "rough for Pokémon to get through!$"

PW_Unova2_Text_SailToOneIsland:
	.string "There's also a ship back to\n"
	.string "ONE ISLAND in the SEVII ISLANDS.\p"
	.string "Would you like to sail there?$"

PW_Unova2_Text_AllAboardOneIsland:
	.string "All right! All aboard for\n"
	.string "ONE ISLAND!$"
