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

@ The Pokémon World Tournament's desks (zone 192's receptionists, whose scripts 10655 / 10657 these replace:
@ src/bw_script.c Script_BwScript; the tournaments themselves are src/bw_cmds_g.inc's)
PW_Unova2_EventScript_PwtLeft::
	lock
	faceplayer
	callnative B2Pwt_FirstVisit
	goto_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtFirstVisit
	msgbox PW_Unova2_Text_PwtLeftHello, MSGBOX_DEFAULT
	dynmultipush PW_Unova2_Text_PwtDriftveil, 0
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_PwtBye
	copyvar VAR_0x8004, VAR_RESULT
	goto PW_Unova2_EventScript_PwtFormat

PW_Unova2_EventScript_PwtFirstVisit::
	msgbox PW_Unova2_Text_PwtFirstVisit, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Unova2_EventScript_PwtBye
	setvar VAR_0x8004, 0
	setvar VAR_0x8005, 0
	goto PW_Unova2_EventScript_PwtChoose

PW_Unova2_EventScript_PwtRight::
	lock
	faceplayer
	setvar VAR_0x8004, 1
	callnative B2Pwt_Unlocked
	goto_if_eq VAR_RESULT, FALSE, PW_Unova2_EventScript_PwtRightClosed
	msgbox PW_Unova2_Text_PwtRightHello, MSGBOX_DEFAULT
	dynmultipush PW_Unova2_Text_PwtUnova, 1
	setvar VAR_0x8004, 2
	callnative B2Pwt_Unlocked
	call_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtPushRegions
	setvar VAR_0x8004, 6
	callnative B2Pwt_Unlocked
	call_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtPushWorld
	setvar VAR_0x8004, 7
	callnative B2Pwt_Unlocked
	call_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtPushChampions
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_PwtBye
	copyvar VAR_0x8004, VAR_RESULT
	goto PW_Unova2_EventScript_PwtFormat

PW_Unova2_EventScript_PwtPushRegions::
	dynmultipush PW_Unova2_Text_PwtKanto, 2
	dynmultipush PW_Unova2_Text_PwtJohto, 3
	dynmultipush PW_Unova2_Text_PwtHoenn, 4
	dynmultipush PW_Unova2_Text_PwtSinnoh, 5
	return

PW_Unova2_EventScript_PwtPushWorld::
	dynmultipush PW_Unova2_Text_PwtWorld, 6
	return

PW_Unova2_EventScript_PwtPushChampions::
	dynmultipush PW_Unova2_Text_PwtChampions, 7
	return

PW_Unova2_EventScript_PwtRightClosed::
	msgbox PW_Unova2_Text_PwtRightClosed, MSGBOX_DEFAULT
	release
	end

PW_Unova2_EventScript_PwtFormat::
	message PW_Unova2_Text_PwtWhichFormat
	waitmessage
	copyvar VAR_0x8006, VAR_0x8004
	dynmultichoice 0, 0, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Unova2_Text_PwtSingle, PW_Unova2_Text_PwtDouble, PW_Unova2_Text_PwtCancel
	goto_if_ge VAR_RESULT, 2, PW_Unova2_EventScript_PwtBye
	copyvar VAR_0x8005, VAR_RESULT
	copyvar VAR_0x8004, VAR_0x8006
PW_Unova2_EventScript_PwtChoose::
	msgbox PW_Unova2_Text_PwtChoose, MSGBOX_DEFAULT
	closemessage
	callnative B2Pwt_Choose
	waitstate
	callnative B2Pwt_Begin
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_PwtBye
	msgbox PW_Unova2_Text_PwtGoodLuck, MSGBOX_DEFAULT
PW_Unova2_EventScript_PwtRound::
	callnative B2Pwt_Round
	call_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_PwtRound1
	call_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_PwtRound2
	call_if_eq VAR_RESULT, 2, PW_Unova2_EventScript_PwtRound3
	setvar VAR_0x8004, 0
	callnative B2Pwt_Line
	call_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtSay
	setvar VAR_0x8004, 1
	callnative B2Pwt_Line
	call_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_PwtSay
	closemessage
	callnative B2Pwt_Battle
	waitstate
	callnative B2Pwt_AfterBattle
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_PwtLost
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_PwtRound
	callnative B2Pwt_Won
	copyvar VAR_0x8006, VAR_RESULT
	playfanfare MUS_OBTAIN_SYMBOL
	msgbox PW_Unova2_Text_PwtWon, MSGBOX_DEFAULT
	waitfanfare
	goto_if_eq VAR_0x8006, TRUE, PW_Unova2_EventScript_PwtStory
	release
	end

PW_Unova2_EventScript_PwtSay::
	msgbox gStringVar4, MSGBOX_DEFAULT
	return

PW_Unova2_EventScript_PwtRound1::
	msgbox PW_Unova2_Text_PwtRound1, MSGBOX_DEFAULT
	return

PW_Unova2_EventScript_PwtRound2::
	msgbox PW_Unova2_Text_PwtRound2, MSGBOX_DEFAULT
	return

PW_Unova2_EventScript_PwtRound3::
	msgbox PW_Unova2_Text_PwtRound3, MSGBOX_DEFAULT
	return

PW_Unova2_EventScript_PwtLost::
	callnative B2Pwt_Lost
	msgbox PW_Unova2_Text_PwtLost, MSGBOX_DEFAULT
	giveitem VAR_0x8004
	release
	end

@ the first visit won: back to the lobby (src/bw_cmds_g.inc B2Pwt_SceneWarp), then its scene after the
@ tournament (Clay, Roxie)
PW_Unova2_EventScript_PwtStory::
	callnative B2Pwt_SceneWarp
	waitstate
	end

PW_Unova2_EventScript_PwtScene::
	bwscript 192, 12
	end

PW_Unova2_EventScript_PwtBye::
	msgbox PW_Unova2_Text_PwtBye, MSGBOX_DEFAULT
	release
	end

PW_Unova2_Text_PwtLeftHello:
	.string "Welcome to the Pokémon World Tournament!\n"
	.string "Which tournament would you like to enter?$"

PW_Unova2_Text_PwtRightHello:
	.string "Welcome to the PWT's specialty tournaments!\n"
	.string "Which tournament would you like to enter?$"

PW_Unova2_Text_PwtRightClosed:
	.string "These are the specialty tournaments.\p"
	.string "They're for Trainers who've entered the\n"
	.string "Unova League's Hall of Fame.$"

PW_Unova2_Text_PwtFirstVisit:
	.string "At last, the Driftveil Tournament!\p"
	.string "In this tournament, anything goes. Any\n"
	.string "Pokémon with any held item can participate.\p"
	.string "The winner will be rewarded with BP.\n"
	.string "Would you like to enter?$"

PW_Unova2_Text_PwtWhichFormat:
	.string "Which kind of battle?$"

PW_Unova2_Text_PwtChoose:
	.string "Please choose the Pokémon\n"
	.string "that will enter.$"

PW_Unova2_Text_PwtGoodLuck:
	.string "The tournament starts now!\n"
	.string "Good luck!$"

PW_Unova2_Text_PwtRound1:
	.string "The first round...\n"
	.string "{PLAYER} vs. {STR_VAR_1}!$"

PW_Unova2_Text_PwtRound2:
	.string "The second round...\n"
	.string "{PLAYER} vs. {STR_VAR_1}!$"

PW_Unova2_Text_PwtRound3:
	.string "The final round...\n"
	.string "{PLAYER} vs. {STR_VAR_1}!$"

PW_Unova2_Text_PwtWon:
	.string "Congratulations, {PLAYER}!\n"
	.string "You won the tournament!\p"
	.string "{PLAYER} received {STR_VAR_2} BP!$"

PW_Unova2_Text_PwtLost:
	.string "That was a fine effort!\n"
	.string "Please take this for your trouble.$"

PW_Unova2_Text_PwtBye:
	.string "We hope to see you again!$"

PW_Unova2_Text_PwtDriftveil:
	.string "Driftveil Tournament$"
PW_Unova2_Text_PwtUnova:
	.string "Unova Leaders$"
PW_Unova2_Text_PwtKanto:
	.string "Kanto Leaders$"
PW_Unova2_Text_PwtJohto:
	.string "Johto Leaders$"
PW_Unova2_Text_PwtHoenn:
	.string "Hoenn Leaders$"
PW_Unova2_Text_PwtSinnoh:
	.string "Sinnoh Leaders$"
PW_Unova2_Text_PwtWorld:
	.string "World Leaders$"
PW_Unova2_Text_PwtChampions:
	.string "Champions$"
PW_Unova2_Text_PwtSingle:
	.string "Single Battle$"
PW_Unova2_Text_PwtDouble:
	.string "Double Battle$"
PW_Unova2_Text_PwtCancel:
	.string "Cancel$"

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
