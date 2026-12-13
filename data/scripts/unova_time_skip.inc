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
	@ not setmet: a call isn't meeting her (Aspertia's scene picks her stranger or known lines)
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

@ Into Aspertia from Route 19 before Black 2's opening: Hugh (Aspertia's object 1) meets the visitor at
@ the gate, then Black 2's own search for Bianca goes on (its zone 427 script 18 leaves work 0x40A1 at 1
@ and its flags 744 and 745 set)
@ Talking to Black 2's companion (Hugh around Aspertia): its own talk script (src/bw_script.c, 0x250)
@ Talking to an actor a Black 2 command made talkable (the Hidden Grotto's Pokémon or item ball): its script
PW_Unova_EventScript_ActorTalk::
	callnative Script_BwActorTalk
	end

PW_Unova2_EventScript_FollowerTalk::
	lock
	faceplayer
	callnative Script_BwFollowerTalk
	release
	end

PW_Unova2_EventScript_HughMeets::
	lockall
	removeobject 1
	setobjectxyperm 1, 21, 11
	setobjectmovementtype 1, MOVEMENT_TYPE_FACE_UP
	addobject 1
	applymovement 1, PW_Unova2_Movement_HughWalksUp
	waitmovement 0
	playse SE_PIN
	applymovement 1, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Unova2_Text_HughMeets, MSGBOX_DEFAULT
	closemessage
	@ he walks with you while you look for BIANCA, as in Black 2 (its scene at your door: global
	@ script 10535 makes him the companion, 10539 is what he says when you talk to him)
	callnative Script_B2Companion
	.byte 1
	.2byte 10539
	setvar VAR_UNOVA2_START + 0xA1, 1
	setflag FLAG_UNOVA2_START + 744
	setflag FLAG_UNOVA2_START + 745
	releaseall
	end

PW_Unova2_Movement_HughWalksUp:
	walk_up
	walk_up
	step_end

PW_Unova2_Text_HughMeets:
	.string "Hey! You there!\n"
	.string "You just came in from ROUTE 19, right?\p"
	.string "Are you the Trainer BIANCA called?\n"
	.string "She said someone strong was coming!\p"
	.string "I'm HUGH. I live here in ASPERTIA.\p"
	.string "BIANCA's somewhere in town, giving\n"
	.string "Pokémon to new Trainers. And I'm\l"
	.string "getting one too!\p"
	.string "C'mon, let's find her!$"
