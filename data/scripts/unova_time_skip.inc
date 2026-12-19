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
	callnative PW_WorldsDesk	@ the World Championships (data/scripts/pw_worlds.inc): 0 not yet, 1 open, 2 in one
	goto_if_eq VAR_RESULT, 2, PW_Worlds_EventScript_Continue
	copyvar VAR_0x8007, VAR_RESULT
PW_Unova2_EventScript_PwtRightMenu::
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
	call_if_eq VAR_0x8007, 1, PW_Worlds_EventScript_Push
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_PwtBye
	goto_if_eq VAR_RESULT, 8, PW_Worlds_EventScript_Enter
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
	goto_if_eq VAR_0x8007, 1, PW_Worlds_EventScript_Enter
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

@ Join Avenue (src/bw_cmds_h.inc): the avenue's intro (zone 490's trigger), its people (the visitors and
@ the shops' clerks: extra object templates), its lots and the office's assistants (zone 491)
PW_Unova2_EventScript_JoinIntro::
	lockall
	msgbox PW_Unova2_Text_JoinIntro1, MSGBOX_DEFAULT
PW_Unova2_EventScript_JoinIntroAsk::
	msgbox PW_Unova2_Text_JoinIntro2, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, PW_Unova2_EventScript_JoinIntroYes
	msgbox PW_Unova2_Text_JoinIntroNo, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinIntroAsk
PW_Unova2_EventScript_JoinIntroYes::
	msgbox PW_Unova2_Text_JoinIntro3, MSGBOX_DEFAULT
	msgbox PW_Unova2_Text_JoinIntro4, MSGBOX_DEFAULT
	fadescreen FADE_TO_BLACK
	removeobject 1
	removeobject 2
	removeobject 3
	removeobject 4
	removeobject 5
	callnative B2Join_Open
	fadescreen FADE_FROM_BLACK
	msgbox PW_Unova2_Text_JoinIntro5, MSGBOX_DEFAULT
	releaseall
	end

PW_Unova2_EventScript_JoinPerson::
	lock
	faceplayer
	callnative B2Join_Who
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_JoinClerk
	goto_if_ne VAR_RESULT, 0, PW_Unova2_EventScript_JoinEnd
	msgbox PW_Unova2_Text_JoinVisitorHello, MSGBOX_DEFAULT
	message PW_Unova2_Text_JoinVisitorWhat
	waitmessage
	dynmultichoice 0, 0, FALSE, 3, 0, DYN_MULTICHOICE_CB_NONE, PW_Unova2_Text_JoinInvite, PW_Unova2_Text_JoinRecommend, PW_Unova2_Text_PwtCancel
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_JoinInvite
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_JoinRecommend
	goto PW_Unova2_EventScript_JoinEnd

PW_Unova2_EventScript_JoinInvite::
	callnative B2Join_Dream
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_JoinNoLot
	msgbox gStringVar4, MSGBOX_DEFAULT
	msgbox PW_Unova2_Text_JoinInviteAsk, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, PW_Unova2_EventScript_JoinEnd
	msgbox PW_Unova2_Text_JoinInviteYes, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	callnative B2Join_Invite
	fadescreen FADE_FROM_BLACK
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Unova2_Text_JoinShopOpened, MSGBOX_DEFAULT
	waitfanfare
	goto PW_Unova2_EventScript_JoinEnd

PW_Unova2_EventScript_JoinNoLot::
	msgbox PW_Unova2_Text_JoinNoLot, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinEnd

PW_Unova2_EventScript_JoinRecommend::
	callnative B2Join_PushShops
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_JoinNoShops
	message PW_Unova2_Text_JoinWhichShop
	waitmessage
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_JoinEnd
	copyvar VAR_0x8004, VAR_RESULT
	closemessage
	callnative B2Join_Recommend
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_JoinMeh
	msgbox PW_Unova2_Text_JoinDelighted, MSGBOX_DEFAULT
	call_if_eq VAR_RESULT, 2, PW_Unova2_EventScript_JoinSouvenir
	goto PW_Unova2_EventScript_JoinRankUp
PW_Unova2_EventScript_JoinMeh::
	msgbox PW_Unova2_Text_JoinMeh, MSGBOX_DEFAULT
PW_Unova2_EventScript_JoinRankUp::
	goto_if_eq VAR_0x8005, 0, PW_Unova2_EventScript_JoinEnd
	playfanfare MUS_LEVEL_UP
	msgbox PW_Unova2_Text_JoinRankUp, MSGBOX_DEFAULT
	waitfanfare
	goto PW_Unova2_EventScript_JoinEnd

PW_Unova2_EventScript_JoinSouvenir::
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Unova2_Text_JoinSouvenir, MSGBOX_DEFAULT
	waitfanfare
	setvar VAR_RESULT, 2
	return

PW_Unova2_EventScript_JoinNoShops::
	msgbox PW_Unova2_Text_JoinNoShops, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinEnd

PW_Unova2_EventScript_JoinClerk::
	msgbox PW_Unova2_Text_JoinClerkHello, MSGBOX_DEFAULT
	showmoneybox 19, 0
PW_Unova2_EventScript_JoinClerkMenu::
	message PW_Unova2_Text_JoinClerkWhat
	waitmessage
	callnative B2Join_PushServices
	dynmultipush PW_Unova2_Text_PwtCancel, 999
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 999, PW_Unova2_EventScript_JoinClerkBye
	copyvar VAR_0x8004, VAR_RESULT
	callnative B2Join_Pick
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_JoinUsed
	goto_if_eq VAR_RESULT, 2, PW_Unova2_EventScript_JoinNoMoney
	goto_if_eq VAR_RESULT, 3, PW_Unova2_EventScript_JoinNoRoom
	goto_if_eq VAR_0x8005, 0, PW_Unova2_EventScript_JoinDo
	call_if_eq VAR_0x8005, 1, PW_Unova2_EventScript_JoinWhichMon
	call_if_eq VAR_0x8005, 2, PW_Unova2_EventScript_JoinWhichEgg
	special ChoosePartyMon
	waitstate
	showmoneybox 19, 0
PW_Unova2_EventScript_JoinDo::
	callnative B2Join_Do
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_JoinClerkMenu
	goto_if_eq VAR_RESULT, 2, PW_Unova2_EventScript_JoinCant
	goto_if_eq VAR_RESULT, 3, PW_Unova2_EventScript_JoinNoGain
	goto_if_eq VAR_RESULT, 4, PW_Unova2_EventScript_JoinNoRoom
	playse SE_SHOP
	call_if_eq VAR_0x8005, 0, PW_Unova2_EventScript_JoinGotItem
	call_if_eq VAR_0x8005, 1, PW_Unova2_EventScript_JoinFriendly
	call_if_eq VAR_0x8005, 2, PW_Unova2_EventScript_JoinLevel
	call_if_eq VAR_0x8005, 3, PW_Unova2_EventScript_JoinStronger
	call_if_eq VAR_0x8005, 4, PW_Unova2_EventScript_JoinPrize
	call_if_eq VAR_0x8005, 5, PW_Unova2_EventScript_JoinAppraised
	call_if_eq VAR_0x8005, 6, PW_Unova2_EventScript_JoinWarm
	updatemoneybox
	goto PW_Unova2_EventScript_JoinClerkMenu

PW_Unova2_EventScript_JoinWhichMon::
	msgbox PW_Unova2_Text_JoinWhichMon, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinWhichEgg::
	msgbox PW_Unova2_Text_JoinWhichEgg, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinGotItem::
	msgbox PW_Unova2_Text_JoinGotItem, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinFriendly::
	msgbox PW_Unova2_Text_JoinFriendly, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinLevel::
	msgbox PW_Unova2_Text_JoinLevel, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinStronger::
	msgbox PW_Unova2_Text_JoinStronger, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinPrize::
	msgbox PW_Unova2_Text_JoinPrize, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinAppraised::
	msgbox PW_Unova2_Text_JoinAppraised, MSGBOX_DEFAULT
	return
PW_Unova2_EventScript_JoinWarm::
	msgbox PW_Unova2_Text_JoinWarm, MSGBOX_DEFAULT
	return

PW_Unova2_EventScript_JoinUsed::
	msgbox PW_Unova2_Text_JoinUsed, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinClerkMenu
PW_Unova2_EventScript_JoinNoMoney::
	msgbox PW_Unova2_Text_JoinNoMoney, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinClerkMenu
PW_Unova2_EventScript_JoinNoRoom::
	msgbox PW_Unova2_Text_JoinNoRoom, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinClerkMenu
PW_Unova2_EventScript_JoinCant::
	msgbox PW_Unova2_Text_JoinCant, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinClerkMenu
PW_Unova2_EventScript_JoinNoGain::
	msgbox PW_Unova2_Text_JoinNoGain, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinClerkMenu
PW_Unova2_EventScript_JoinClerkBye::
	hidemoneybox
	msgbox PW_Unova2_Text_JoinClerkBye, MSGBOX_DEFAULT
PW_Unova2_EventScript_JoinEnd::
	release
	end

PW_Unova2_EventScript_JoinLot::
	msgbox PW_Unova2_Text_JoinLot, MSGBOX_SIGN
	end

PW_Unova2_EventScript_JoinOffice::
	lock
	faceplayer
	callnative B2Join_Status
	msgbox gStringVar4, MSGBOX_DEFAULT
	msgbox PW_Unova2_Text_JoinStatus, MSGBOX_DEFAULT
	goto_if_lt VAR_RESULT, 4, PW_Unova2_EventScript_JoinOfficeTip
	msgbox PW_Unova2_Text_JoinHealAsk, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, PW_Unova2_EventScript_JoinOfficeBye
	closemessage
	fadescreen FADE_TO_BLACK
	playfanfare MUS_HEAL
	special HealPlayerParty
	waitfanfare
	fadescreen FADE_FROM_BLACK
	msgbox PW_Unova2_Text_JoinHealed, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_JoinEnd
PW_Unova2_EventScript_JoinOfficeTip::
	msgbox PW_Unova2_Text_JoinOfficeTip, MSGBOX_DEFAULT
PW_Unova2_EventScript_JoinOfficeBye::
	goto PW_Unova2_EventScript_JoinEnd

@ Black 2's lines (a/0/0/3 file 203, 204 and 609), shortened where they speak of its communication features
PW_Unova2_Text_JoinIntro1:
	.string "Hmmmm... What should I do?\n"
	.string "I can't possibly manage everything.\p"
	.string "Hello there!\p"
	.string "Welcome to Join Avenue!\p"
	.string "We don't have anything yet, as you see,\n"
	.string "so it's just an avenue at this point.\p"
	.string "I am the owner of Join Avenue.\n"
	.string "My dream is to go around the world\l"
	.string "building avenues that bustle with\l"
	.string "lots of people.\p"
	.string "The problem is...I have no one\n"
	.string "I can trust to manage the avenue.\p"
	.string "...\n"
	.string "...\p"
	.string "Something just struck me!\p"
	.string "You seem to be a Trainer traveling\n"
	.string "around, aren't you?\p"
	.string "You naturally meet people from\n"
	.string "all over this region, don't you?$"

PW_Unova2_Text_JoinIntro2:
	.string "I know it seems sudden, but will you\n"
	.string "manage the avenue for me?$"

PW_Unova2_Text_JoinIntroNo:
	.string "I really need you to help me.\n"
	.string "You know what that means, don't you?$"

PW_Unova2_Text_JoinIntro3:
	.string "Thank you so much!\p"
	.string "I knew it!\n"
	.string "You are the one!\p"
	.string "Who else could be so well suited\n"
	.string "to managing the avenue?\p"
	.string "Oh, I almost forgot.\p"
	.string "My assistants!\p"
	.string "You heard me. I must leave now, so\n"
	.string "please support our newest manager.$"

PW_Unova2_Text_JoinIntro4:
	.string "Yes, sir! Please take care of yourself.\p"
	.string "{PLAYER}!\p"
	.string "Now that you are the one to manage\n"
	.string "the development of the avenue,\l"
	.string "please turn it into a wonderful\l"
	.string "attraction where many people visit.$"

PW_Unova2_Text_JoinIntro5:
	.string "To make it more attractive,\n"
	.string "you'll want shops!\p"
	.string "Talk to the people who visit the\n"
	.string "avenue. There are two things you can do.\p"
	.string "When you select “Invite,” the visitor\n"
	.string "will begin to live here and create a\l"
	.string "shop. Each person has his or her own\l"
	.string "hopes and dreams.\p"
	.string "“Recommend” a shop to a visitor.\p"
	.string "If the visitor is happy with the shop,\n"
	.string "the popularity of the shop and\l"
	.string "this avenue will go up.\p"
	.string "The higher the shop rank goes up,\n"
	.string "the more items and services it'll have.\p"
	.string "New visitors come every day.\n"
	.string "We'll be in the office over here.\p"
	.string "Please come visit us.$"

PW_Unova2_Text_JoinVisitorHello:
	.string "{STR_VAR_1}: Hello!\n"
	.string "What a nice avenue this is.\p"
	.string "{STR_VAR_2}$"

PW_Unova2_Text_JoinVisitorWhat:
	.string "What will you do?$"

PW_Unova2_Text_JoinInvite:
	.string "Invite$"

PW_Unova2_Text_JoinRecommend:
	.string "Recommend$"

PW_Unova2_Text_JoinInviteAsk:
	.string "Invite {STR_VAR_1} to the avenue?\n"
	.string "(Shop: {STR_VAR_2})$"

PW_Unova2_Text_JoinInviteYes:
	.string "{STR_VAR_1}: Really?\n"
	.string "My dream is coming true!$"

PW_Unova2_Text_JoinShopOpened:
	.string "{STR_VAR_1} opened!$"

PW_Unova2_Text_JoinNoLot:
	.string "There's no free lot on the avenue\n"
	.string "for another shop.$"

PW_Unova2_Text_JoinWhichShop:
	.string "Which shop will you recommend?$"

PW_Unova2_Text_JoinNoShops:
	.string "There are no shops to recommend yet.\n"
	.string "Invite someone to open one first!$"

PW_Unova2_Text_JoinDelighted:
	.string "That's just what I was looking for!\n"
	.string "Thank you! I'll go right away!$"

PW_Unova2_Text_JoinMeh:
	.string "Hmm... That's not quite what I had\n"
	.string "in mind, but I'll take a look.$"

PW_Unova2_Text_JoinSouvenir:
	.string "Here, a souvenir for you!\p"
	.string "{PLAYER} received {STR_VAR_2}!$"

PW_Unova2_Text_JoinRankUp:
	.string "Join Avenue's popularity went up!\n"
	.string "The avenue is now Rank {STR_VAR_3}!$"

PW_Unova2_Text_JoinClerkHello:
	.string "Welcome to {STR_VAR_1}!\n"
	.string "(Shop Rank {STR_VAR_2})$"

PW_Unova2_Text_JoinClerkWhat:
	.string "What would you like?$"

PW_Unova2_Text_JoinClerkBye:
	.string "Please come again!$"

PW_Unova2_Text_JoinWhichMon:
	.string "Which Pokémon will it be?$"

PW_Unova2_Text_JoinWhichEgg:
	.string "Which Egg shall we warm up?$"

PW_Unova2_Text_JoinGotItem:
	.string "Thank you!\n"
	.string "{PLAYER} received {STR_VAR_2}!$"

PW_Unova2_Text_JoinFriendly:
	.string "{STR_VAR_1} looks happy!$"

PW_Unova2_Text_JoinLevel:
	.string "{STR_VAR_1} trained hard\n"
	.string "and its level went up!$"

PW_Unova2_Text_JoinStronger:
	.string "{STR_VAR_1} looks stronger!$"

PW_Unova2_Text_JoinPrize:
	.string "And the prize is...\n"
	.string "{STR_VAR_2}!$"

PW_Unova2_Text_JoinAppraised:
	.string "Let's see what's inside...\n"
	.string "It's {STR_VAR_2}!$"

PW_Unova2_Text_JoinWarm:
	.string "Warmer, warmer...\n"
	.string "There! Nice and warm!$"

PW_Unova2_Text_JoinUsed:
	.string "Sorry, that's only once a day.\n"
	.string "Please come back tomorrow!$"

PW_Unova2_Text_JoinNoMoney:
	.string "You don't have enough money.$"

PW_Unova2_Text_JoinNoRoom:
	.string "Your Bag is full.$"

PW_Unova2_Text_JoinCant:
	.string "Sorry, that won't work for\n"
	.string "that one.$"

PW_Unova2_Text_JoinNoGain:
	.string "That Pokémon can't get any\n"
	.string "stronger this way.$"

PW_Unova2_Text_JoinLot:
	.string "A lot for a shop.\n"
	.string "Invite a visitor to open one here.$"

PW_Unova2_Text_JoinStatus:
	.string "People recommended: {STR_VAR_1}\n"
	.string "People invited: {STR_VAR_2}\p"
	.string "Popularity of the avenue:\n"
	.string "“{STR_VAR_3}”$"

PW_Unova2_Text_JoinHealAsk:
	.string "Shall I heal your Pokémon?$"

PW_Unova2_Text_JoinHealed:
	.string "Your Pokémon are fit as a fiddle!$"

PW_Unova2_Text_JoinOfficeTip:
	.string "When the avenue reaches Rank 4,\n"
	.string "I'll be able to heal your Pokémon.\p"
	.string "Recommend shops that your visitors\n"
	.string "will be delighted with!$"

@ ---- Pokéstar Studios (src/bw_cmds_i.inc; Black 2's lines: data/unova2_pokestar.s gB2StarDesk_* and
@ gB2StarTheater_*, a/0/0/3 files 513 and 514). The soundstage desk (zone 568, script 10817)
PW_Unova2_EventScript_StarDesk::
	lock
	faceplayer
	callnative B2Star_Pending
	goto_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_StarRelease
	callnative B2Star_DebutDue
	goto_if_eq VAR_RESULT, TRUE, PW_Unova2_EventScript_StarDebutDue
	msgbox gB2StarDesk_0, MSGBOX_DEFAULT
PW_Unova2_EventScript_StarMenu::
	message gB2StarDesk_2
	waitmessage
	dynmultipush gB2StarDesk_25, 0
	dynmultipush gB2StarDesk_26, 1
	dynmultipush gB2StarDesk_27, 2
	dynmultistack 0, 0, FALSE, 3, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_StarPick
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_StarExplain
	goto PW_Unova2_EventScript_StarBye
PW_Unova2_EventScript_StarExplain::
	msgbox gB2StarDesk_3, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_StarMenu
PW_Unova2_EventScript_StarBye::
	msgbox gB2StarDesk_10, MSGBOX_DEFAULT
	release
	end
PW_Unova2_EventScript_StarDebutDue::
	msgbox gB2StarDesk_22, MSGBOX_DEFAULT
	release
	end
PW_Unova2_EventScript_StarPick::
	message gB2StarDesk_6
	waitmessage
	callnative B2Star_PushMovies
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_StarBye
	copyvar VAR_0x8004, VAR_RESULT
	setvar VAR_0x8005, 0
	callnative B2Star_MovieText
	msgbox gStringVar4, MSGBOX_DEFAULT
	setvar VAR_0x8005, 1
	callnative B2Star_MovieText
	msgbox gStringVar4, MSGBOX_DEFAULT
	msgbox PW_Unova2_Text_StarShootThis, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, PW_Unova2_EventScript_StarPick
	callnative B2Star_MovieText
	goto_if_eq VAR_RESULT, FALSE, PW_Unova2_EventScript_StarRental
	message gB2StarDesk_7
	waitmessage
	dynmultipush gB2StarDesk_28, 0
	dynmultipush gB2StarDesk_29, 1
	dynmultistack 0, 0, FALSE, 2, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 1, PW_Unova2_EventScript_StarRental
	goto_if_ne VAR_RESULT, 0, PW_Unova2_EventScript_StarBye
	msgbox gB2StarDesk_8, MSGBOX_DEFAULT
	closemessage
	copyvar VAR_0x8007, VAR_0x8004
	callnative B2Star_ChooseOwn
	waitstate
	callnative B2Star_CheckOwn
	copyvar VAR_0x8004, VAR_0x8007
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_StarBye
	goto_if_eq VAR_RESULT, 2, PW_Unova2_EventScript_StarBanned
	setvar VAR_0x8005, 1
	goto PW_Unova2_EventScript_StarShoot
PW_Unova2_EventScript_StarBanned::
	msgbox gB2StarDesk_15, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_StarBye
PW_Unova2_EventScript_StarRental::
	msgbox gB2StarDesk_9, MSGBOX_DEFAULT
	setvar VAR_0x8005, 0
PW_Unova2_EventScript_StarShoot::
	msgbox gB2StarDesk_11, MSGBOX_DEFAULT
	setvar VAR_0x8006, 0
	callnative B2Star_Film
	msgbox gStringVar4, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8006, 1
	callnative B2Star_Film
	waitstate
	callnative B2Star_AfterFilm
	msgbox gStringVar4, MSGBOX_DEFAULT
PW_Unova2_EventScript_StarRelease::
	msgbox gB2StarDesk_12, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, PW_Unova2_EventScript_StarReleaseYes
	msgbox gB2StarDesk_16, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, PW_Unova2_EventScript_StarRelease
	setvar VAR_0x8004, 0xFE
	callnative B2Star_Release
	goto PW_Unova2_EventScript_StarBye
PW_Unova2_EventScript_StarReleaseYes::
	setvar VAR_0x8004, 0
	callnative B2Star_PushScreens
	goto_if_lt VAR_RESULT, 8, PW_Unova2_EventScript_StarReleaseFree
	msgbox gB2StarDesk_4, MSGBOX_YESNO
	goto_if_ne VAR_RESULT, YES, PW_Unova2_EventScript_StarRelease
	message gB2StarDesk_5
	waitmessage
	setvar VAR_0x8004, 1
	callnative B2Star_PushScreens
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_StarRelease
	copyvar VAR_0x8004, VAR_RESULT
	goto PW_Unova2_EventScript_StarReleaseDo
PW_Unova2_EventScript_StarReleaseFree::
	setvar VAR_0x8004, 0xFF
PW_Unova2_EventScript_StarReleaseDo::
	callnative B2Star_Release
	msgbox gB2StarDesk_17, MSGBOX_YESNO
	release
	end

@ the theater's reception (zone 574, script 10865): the eight screens' films, Stu Deeoh's first-viewing review
PW_Unova2_EventScript_StarTheater::
	lock
	faceplayer
	msgbox gB2StarTheater_3, MSGBOX_DEFAULT
PW_Unova2_EventScript_StarTheaterMenu::
	message PW_Unova2_Text_StarTheaterHelp
	waitmessage
	dynmultipush gB2StarTheater_0, 0
	dynmultipush gB2StarTheater_1, 1
	dynmultipush gB2StarTheater_2, 2
	dynmultistack 0, 0, FALSE, 3, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_StarWatch
	goto_if_ne VAR_RESULT, 1, PW_Unova2_EventScript_StarTheaterBye
	msgbox gB2StarTheater_4, MSGBOX_DEFAULT
	goto PW_Unova2_EventScript_StarTheaterMenu
PW_Unova2_EventScript_StarWatch::
	setvar VAR_0x8004, 0
	callnative B2Star_PushScreens
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_StarNoFilms
	message gB2StarTheater_5
	waitmessage
	setvar VAR_0x8004, 1
	callnative B2Star_PushScreens
	dynmultipush PW_Unova2_Text_PwtCancel, 127
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, 127, PW_Unova2_EventScript_StarTheaterBye
	copyvar VAR_0x8007, VAR_RESULT
	msgbox gB2StarTheater_7, MSGBOX_DEFAULT
	closemessage
	copyvar VAR_0x8004, VAR_0x8007
	setvar VAR_0x8005, 0
	callnative B2Star_ReplayLine
	msgbox PW_Unova2_Text_StarNowShowing, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	copyvar VAR_0x8004, VAR_0x8007
	callnative B2Star_PlayFilm
	goto_if_eq VAR_RESULT, FALSE, PW_Unova2_EventScript_StarTellFilm
	waitstate
	callnative B2Star_FilmDone
	copyvar VAR_0x8004, VAR_0x8007
	setvar VAR_0x8005, 0
	callnative B2Star_ReplayLine
	goto PW_Unova2_EventScript_StarFilmOver
PW_Unova2_EventScript_StarTellFilm::
	fadescreen FADE_FROM_BLACK
	goto_if_eq VAR_0x8006, SPECIES_NONE, PW_Unova2_EventScript_StarReplay
	showmonpic VAR_0x8006, 10, 3
PW_Unova2_EventScript_StarReplay::
	callnative B2Star_ReplayLine
	goto_if_eq VAR_RESULT, FALSE, PW_Unova2_EventScript_StarReplayEnd
	msgbox gStringVar4, MSGBOX_DEFAULT
	addvar VAR_0x8005, 1
	goto PW_Unova2_EventScript_StarReplay
PW_Unova2_EventScript_StarReplayEnd::
	hidemonpic
PW_Unova2_EventScript_StarFilmOver::
	msgbox PW_Unova2_Text_StarTheEnd, MSGBOX_DEFAULT
	callnative B2Star_Review
	goto_if_eq VAR_RESULT, 0, PW_Unova2_EventScript_StarTheaterBye
	msgbox gB2StarTheater_10, MSGBOX_DEFAULT
	msgbox gStringVar4, MSGBOX_DEFAULT
	call_if_eq VAR_0x8005, 1, PW_Unova2_EventScript_StarLevelUp
	msgbox gB2StarTheater_15, MSGBOX_DEFAULT
	release
	end
PW_Unova2_EventScript_StarLevelUp::
	playfanfare MUS_LEVEL_UP
	msgbox PW_Unova2_Text_StarLevelUp, MSGBOX_DEFAULT
	waitfanfare
	return
PW_Unova2_EventScript_StarNoFilms::
	msgbox gB2StarTheater_6, MSGBOX_DEFAULT
PW_Unova2_EventScript_StarTheaterBye::
	msgbox gB2StarTheater_8, MSGBOX_DEFAULT
	release
	end

@ ours
PW_Unova2_Text_StarShootThis:
	.string "Shall we shoot\n“{STR_VAR_1}”?$"
PW_Unova2_Text_StarTheaterHelp:
	.string "How may I help you?$"
PW_Unova2_Text_StarNowShowing:
	.string "Now showing:\n“{STR_VAR_1}”!$"
PW_Unova2_Text_StarTheEnd:
	.string "THE END\pBox office: {STR_VAR_2} billion!$"
PW_Unova2_Text_StarLevelUp:
	.string "{PLAYER}'s star power went up!$"

@ N's dragon at the top of Dragonspiral Tower (src/bw_script.c, B2NDragon): battle it, or let it stay N's
PW_Unova2_EventScript_NDragon::
	lock
	msgbox PW_Unova2_Text_NDragonLooks, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, PW_Unova2_EventScript_NDragonBattle
	msgbox PW_Unova2_Text_NDragonLeave, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, PW_Unova2_EventScript_NDragonKeep
	release
	end
PW_Unova2_EventScript_NDragonBattle::
	release
	callnative PW_NDragonBattle
	bwscript 213, 3
	end
PW_Unova2_EventScript_NDragonKeep::
	release
	setflag FLAG_PW_N_KEPT_DRAGON
	callnative PW_NDragonKeep
	bwscript 213, 3
	end

PW_Unova2_Text_NDragonLooks:
	.string "Zekrom is gazing at you...\p"
	.string "It's N's partner. The Pokémon that\n"
	.string "once named him a hero.\p"
	.string "It seems to be waiting to see what\n"
	.string "you'll do.\p"
	.string "Battle Zekrom?$"
PW_Unova2_Text_NDragonLeave:
	.string "Let Zekrom stay with N?\p"
	.string "(It will stay N's partner. You won't\n"
	.string "be able to battle it here again.)$"
