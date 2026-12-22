@ Pokémon World: visitors (src/pw_visitor.c). A player who arrived in the middle of a region's story
@ meets its professor in the lab and gets one of the region's starters (the "Region Entry Story Map"
@ doc, Q2). Each lab's own script shows the professor's greeting, then calls this.

@ The player steps onto the lab's middle column (x 6), facing up, so the professor can walk down to them
PW_EventScript_VisitorAlignPlayer::
	getplayerxy VAR_0x8008, VAR_0x8009
	call_if_eq VAR_0x8008, 5, PW_EventScript_VisitorStepRight
	call_if_eq VAR_0x8008, 7, PW_EventScript_VisitorStepLeft
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	return

PW_EventScript_VisitorStepRight::
	applymovement LOCALID_PLAYER, Common_Movement_WalkRight
	waitmovement 0
	return

PW_EventScript_VisitorStepLeft::
	applymovement LOCALID_PLAYER, Common_Movement_WalkLeft
	waitmovement 0
	return

PW_Movement_ProfWalkDown6:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ (a professor further back than y 5 is moved to y 5 by the lab's transition script first: objects more
@ than a screen away from the player aren't loaded yet, so one at the back can't be walked down)
PW_Movement_ProfWalkDown5:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

@ Offers the starter bag, gives the choice, and lets the player nickname it.
PW_EventScript_VisitorStarter::
	special ChooseStarter
	waitstate
	special PW_AfterVisitorStarter
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_VisitorReceivedStarter
	waitmessage
	waitfanfare
	goto_if_eq VAR_RESULT, MON_GIVEN_TO_PC, PW_EventScript_VisitorStarterToPC
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_EventScript_VisitorStarterDone
	call Common_EventScript_NameReceivedPartyMon
PW_EventScript_VisitorStarterDone::
	return

PW_EventScript_VisitorStarterToPC::
	msgbox PW_Text_VisitorStarterSentToPC, MSGBOX_DEFAULT
	return

PW_Text_VisitorReceivedStarter:
	.string "{PLAYER} received the {STR_VAR_1}!$"

PW_Text_VisitorStarterSentToPC:
	.string "There's no room in your party, so the\n"
	.string "{STR_VAR_1} was sent to the PC.$"

@ Galar: Hop meets a visitor as they step off the boat at Hulbury or the train at Wyndon, and takes them
@ as his rival, so the SwSh scenes that treat the player as his friend fit (the doc's Met flags; the
@ owner chose this plus touching up the lines that recall Postwick, src/pw_met.c)
PW_EventScript_ArrivalHopCheck::
	setflag FLAG_PW_HIDE_ARRIVAL_HOP
	goto_if_unset FLAG_PW_VISITOR_GALAR, Common_EventScript_NopReturn
	checkmet CHAR_HOP
	goto_if_eq VAR_RESULT, TRUE, Common_EventScript_NopReturn
	clearflag FLAG_PW_HIDE_ARRIVAL_HOP
	setvar VAR_TEMP_E, 2
	return

PW_EventScript_ArrivalHopIntro::
	msgbox PW_Text_ArrivalHopIntro, MSGBOX_DEFAULT
	closemessage
	setmet CHAR_HOP
	setflag FLAG_PW_HIDE_ARRIVAL_HOP
	return

PW_EventScript_ArrivalHopTalk::
	end

PW_Movement_HopWalkDown3:
	walk_down
	walk_down
	walk_down
	step_end

PW_Movement_HopWalkUp2:
	walk_up
	walk_up
	step_end

PW_Text_ArrivalHopBoat:
	.string "Hop: Whoa! You just got off that\n"
	.string "boat, didn't you?\p"
	.string "A Trainer from another region!\n"
	.string "That's brilliant!$"

PW_Text_ArrivalHopTrain:
	.string "Hop: Whoa! You just got off the\n"
	.string "train from abroad, didn't you?\p"
	.string "A Trainer from another region!\n"
	.string "That's brilliant!$"

PW_Text_ArrivalHopIntro:
	.string "I'm Hop! My big brother's Leon, the\n"
	.string "undefeated Champion of Galar!\p"
	.string "I'm taking on the Gym Challenge so\n"
	.string "I can beat him someday.\p"
	.string "What's your name?\n"
	.string "…{PLAYER}? Wicked!\p"
	.string "Tell you what, {PLAYER}. From now on,\n"
	.string "you're my rival! Let's both get\l"
	.string "stronger, yeah?\p"
	.string "If you want to take on the Gym\n"
	.string "Challenge, too, talk to Lee. He's\l"
	.string "often at Professor Magnolia's house,\l"
	.string "on Route 2!\p"
	.string "See you around, mate!$"

@ The welcome (src/pw_visitor.c PW_TryVisitorWelcome): a visitor's first steps in a region whose professor
@ they haven't met. {STR_VAR_1} the lab's town, {STR_VAR_2} the player's home region, {STR_VAR_3} the
@ professor. The professor walks up (PW_VisitorWelcomeSpawn), says hello, and takes the player to the lab
@ (YES) or marks the town on the map for Fly (NO); in the lab they point the way to the story's start.
.set LOCALID_PW_VISITOR_PROF, 0x72

PW_EventScript_VisitorWelcome::
	lockall
	specialvar VAR_RESULT, PW_VisitorWelcomeSpawn
	copyvar VAR_0x800B, VAR_RESULT
	goto_if_eq VAR_0x800B, FALSE, PW_EventScript_VisitorWelcomeTalk
	sn_walktoplayer LOCALID_PW_VISITOR_PROF, SN_SPEED_FAST
	waitmovement 0
	sn_playerface LOCALID_PW_VISITOR_PROF
	waitmovement 0
PW_EventScript_VisitorWelcomeTalk:
	specialvar VAR_RESULT, PW_VisitorWelcomeKind
	goto_if_eq VAR_RESULT, 0, PW_EventScript_VisitorWelcomeOther
	goto_if_eq VAR_RESULT, 4, PW_EventScript_VisitorWelcomeHoenn
	goto_if_eq VAR_RESULT, 5, PW_EventScript_VisitorWelcomeSinnoh
	goto_if_eq VAR_RESULT, 6, PW_EventScript_VisitorWelcomeGalar
	goto_if_eq VAR_RESULT, 7, PW_EventScript_VisitorWelcomeKanto
	call PW_EventScript_JohtoWelcomeText
	goto PW_EventScript_VisitorWelcomeAnswer
PW_EventScript_VisitorWelcomeHoenn:
	call PW_EventScript_HoennWelcomeText
	goto PW_EventScript_VisitorWelcomeAnswer
PW_EventScript_VisitorWelcomeSinnoh:
	msgbox PW_Text_SinnohWelcome, MSGBOX_YESNO
	goto PW_EventScript_VisitorWelcomeAnswer
PW_EventScript_VisitorWelcomeGalar:
	msgbox PW_Text_GalarWelcome, MSGBOX_YESNO
	goto PW_EventScript_VisitorWelcomeAnswer
PW_EventScript_VisitorWelcomeKanto:
	call PW_EventScript_KantoWelcomeText
	goto PW_EventScript_VisitorWelcomeAnswer
PW_EventScript_VisitorWelcomeOther:
	msgbox PW_Text_VisitorWelcome, MSGBOX_YESNO
PW_EventScript_VisitorWelcomeAnswer:
	special PW_VisitorWelcomeDone
	goto_if_eq VAR_RESULT, YES, PW_EventScript_VisitorWelcomeYes
	specialvar VAR_RESULT, PW_VisitorWelcomeKind
	call_if_eq VAR_RESULT, 5, PW_EventScript_SinnohWelcomeNo
	call_if_eq VAR_RESULT, 6, PW_EventScript_GalarWelcomeNo
	call_if_eq VAR_RESULT, 7, PW_EventScript_KantoWelcomeNo
	call_if_lt VAR_RESULT, 5, PW_EventScript_VisitorWelcomeNoText
	call PW_EventScript_VisitorXtransceiver
	call PW_EventScript_JohtoPokegear
	call PW_EventScript_HoennPokenav
	call PW_EventScript_SinnohPoketch
	call PW_EventScript_GalarRotomPhone
	closemessage
	goto_if_eq VAR_0x800B, FALSE, PW_EventScript_VisitorWelcomeEnd
	special PW_VisitorWelcomeProfSpot
	setvar VAR_0x8004, LOCALID_PW_VISITOR_PROF
	setvar VAR_0x8005, 0
	setvar VAR_0x8006, SN_SPEED_FAST
	setvar VAR_0x8007, 0
	setvar VAR_0x800A, 0
	special SinnohPathTo
	applymovement LOCALID_PW_VISITOR_PROF, gSinnohMoveBuf0
	waitmovement 0
	removeobject LOCALID_PW_VISITOR_PROF
PW_EventScript_VisitorWelcomeEnd:
	releaseall
	end

PW_EventScript_VisitorWelcomeNoText:
	msgbox PW_Text_VisitorWelcomeNo, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_VisitorWelcomeYesText:
	msgbox PW_Text_VisitorWelcomeYes, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_VisitorWelcomeYes:
	specialvar VAR_RESULT, PW_VisitorWelcomeKind
	call_if_eq VAR_RESULT, 5, PW_EventScript_SinnohWelcomeYes
	call_if_eq VAR_RESULT, 6, PW_EventScript_GalarWelcomeYes
	call_if_eq VAR_RESULT, 7, PW_EventScript_KantoWelcomeYes
	call_if_lt VAR_RESULT, 5, PW_EventScript_VisitorWelcomeYesText
	closemessage
	special DoWarp
	waitstate
	releaseall
	end

PW_Text_VisitorWelcome:
	.string "{STR_VAR_3}: Excuse me! You must be\n"
	.string "{PLAYER}!\p"
	.string "I heard a {STR_VAR_2} was\n"
	.string "arriving today, so I came to say\l"
	.string "hello in person!\p"
	.string "My lab is in {STR_VAR_1}. Every TRAINER's\n"
	.string "journey here begins there.\p"
	.string "Shall I take you there now?$"

PW_Text_VisitorWelcomeYes:
	.string "{STR_VAR_3}: Wonderful! Come along!$"

PW_Text_VisitorWelcomeNo:
	.string "{STR_VAR_3}: No problem! Take your time\n"
	.string "and look around.\p"
	.string "I'll mark {STR_VAR_1} on your map,\n"
	.string "so you can fly over when you're ready!$"

@ Unova's gate to Route 10 (Opelucid Gate): a visitor's League waits until Black's story is over
@ (src/pw_visitor.c PW_VisitorLeagueClosed). Gyms stay open in any order.
PW_EventScript_VisitorLeagueGate::
	specialvar VAR_RESULT, PW_VisitorLeagueClosed
	goto_if_eq VAR_RESULT, FALSE, PW_EventScript_VisitorLeagueGateOpen
	lockall
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox PW_Text_VisitorLeagueClosed, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_WalkDown
	waitmovement 0
	releaseall
PW_EventScript_VisitorLeagueGateOpen:
	end

PW_Text_VisitorLeagueClosed:
	.string "Hold on, please!\p"
	.string "The POKéMON LEAGUE isn't taking\n"
	.string "challengers from other regions right\l"
	.string "now.\p"
	.string "There's been trouble all over UNOVA\n"
	.string "with a group called TEAM PLASMA, and\l"
	.string "the LEAGUE has its hands full.\p"
	.string "Once things settle down, the road\n"
	.string "will be open to you. Sorry!$"

@ ---- Unova, for a visitor: Juniper's Xtransceiver, her call at the end of Route 1, and Cheren and Bianca in Accumula

@ Juniper gives the visitor an Xtransceiver (in her lab, or on arrival if they'd rather look around first)
PW_EventScript_VisitorXtransceiver::
	specialvar VAR_RESULT, PW_VisitorNeedsXtransceiver
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox PW_Text_VisitorXtransceiverGift, MSGBOX_DEFAULT
	additem ITEM_XTRANSCEIVER
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_VisitorObtainedXtransceiver
	waitmessage
	waitfanfare
	msgbox PW_Text_VisitorXtransceiverHowTo, MSGBOX_DEFAULT
	return

@ Route 1's end (Unova_Route1_1 Trigger0, 0x4A7C = 1), instead of Bianca's contest and the group call
PW_EventScript_VisitorJuniperCall::
	specialvar VAR_RESULT, PW_VisitorJuniperCallReady
	goto_if_eq VAR_RESULT, 0, PW_EventScript_VisitorJuniperCallEnd
	setvar 0x4A7C, 2
	goto_if_eq VAR_RESULT, 2, PW_EventScript_VisitorJuniperCallEnd
	lockall
	pokenavcall PW_Text_VisitorJuniperCall
	waitmessage
	closemessage
	releaseall
PW_EventScript_VisitorJuniperCallEnd:
	end

@ Accumula, before Team Plasma's speech (Unova_AccumulaTown Trigger1 and Trigger2; Cheren is object 11)
.set LOCALID_ACCUMULA_CHEREN, 11
PW_EventScript_VisitorMeetsFriends::
	lockall
	specialvar VAR_RESULT, PW_VisitorBufferTitle
	copyvar VAR_0x800A, VAR_RESULT
	applymovement LOCALID_ACCUMULA_CHEREN, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_ACCUMULA_CHEREN, Common_Movement_FacePlayer
	waitmovement 0
	checkmet CHAR_CHEREN
	call_if_eq VAR_RESULT, FALSE, PW_EventScript_VisitorCherenNew
	call_if_eq VAR_RESULT, TRUE, PW_EventScript_VisitorCherenKnown
	closemessage
	specialvar VAR_RESULT, PW_VisitorBiancaSpawn
	copyvar VAR_0x800B, VAR_RESULT
	goto_if_eq VAR_0x800B, FALSE, PW_EventScript_VisitorBiancaTalk
	sn_walktoplayer LOCALID_PW_VISITOR_PROF, SN_SPEED_FAST
	waitmovement 0
	sn_playerface LOCALID_PW_VISITOR_PROF
	waitmovement 0
PW_EventScript_VisitorBiancaTalk:
	specialvar VAR_RESULT, PW_VisitorBufferTitle
	checkmet CHAR_BIANCA
	call_if_eq VAR_RESULT, FALSE, PW_EventScript_VisitorBiancaNew
	call_if_eq VAR_RESULT, TRUE, PW_EventScript_VisitorBiancaKnown
	call_if_eq VAR_0x800A, TRUE, PW_EventScript_VisitorCherenOnChampion
	call_if_eq VAR_0x800A, FALSE, PW_EventScript_VisitorCherenOnTrainer
	msgbox PW_Text_VisitorBiancaBye, MSGBOX_DEFAULT
	closemessage
	setmet CHAR_CHEREN
	setmet CHAR_BIANCA
	goto_if_eq VAR_0x800B, FALSE, PW_EventScript_VisitorBiancaGone
	special PW_VisitorWelcomeProfSpot
	setvar VAR_0x8004, LOCALID_PW_VISITOR_PROF
	setvar VAR_0x8005, 0
	setvar VAR_0x8006, SN_SPEED_FAST
	setvar VAR_0x8007, 0
	setvar VAR_0x800A, 0
	special SinnohPathTo
	applymovement LOCALID_PW_VISITOR_PROF, gSinnohMoveBuf0
	waitmovement 0
	removeobject LOCALID_PW_VISITOR_PROF
PW_EventScript_VisitorBiancaGone:
	msgbox PW_Text_VisitorCherenPlaza, MSGBOX_DEFAULT
	closemessage
	return

PW_EventScript_VisitorCherenNew:
	msgbox PW_Text_VisitorCherenNew, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_VisitorCherenKnown:
	msgbox PW_Text_VisitorCherenKnown, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_VisitorBiancaNew:
	msgbox PW_Text_VisitorBiancaNew, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_VisitorBiancaKnown:
	msgbox PW_Text_VisitorBiancaKnown, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_VisitorCherenOnChampion:
	msgbox PW_Text_VisitorCherenOnChampion, MSGBOX_DEFAULT
	return
PW_EventScript_VisitorCherenOnTrainer:
	msgbox PW_Text_VisitorCherenOnTrainer, MSGBOX_DEFAULT
	return

PW_Text_VisitorXtransceiverGift:
	.string "JUNIPER: Oh, and before you go! You\n"
	.string "can't travel around UNOVA without\l"
	.string "one of these!$"

PW_Text_VisitorObtainedXtransceiver:
	.string "{PLAYER} obtained the XTRANSCEIVER!$"

PW_Text_VisitorXtransceiverHowTo:
	.string "JUNIPER: It's an XTRANSCEIVER.\n"
	.string "Everyone in UNOVA uses them to make\l"
	.string "video calls.\p"
	.string "My number is already in it. I'll\n"
	.string "call you if anything comes up!$"

PW_Text_VisitorJuniperCall:
	.string "JUNIPER: Hi there, {PLAYER}! Can you\n"
	.string "see me?\p"
	.string "You must be almost at ACCUMULA TOWN\n"
	.string "by now. How do you like UNOVA so\l"
	.string "far?\p"
	.string "Two young TRAINERS from NUVEMA TOWN,\n"
	.string "CHEREN and BIANCA, should be there,\l"
	.string "too.\p"
	.string "They've only just started their\n"
	.string "journey, and I told them all about\l"
	.string "you. Say hello if you see them!\p"
	.string "And if you go on to STRIATON CITY,\n"
	.string "do visit my friend FENNEL. She's an\l"
	.string "inventor, and she'd love to meet\l"
	.string "you.\p"
	.string "That's all! Enjoy your journey!$"

PW_Text_VisitorCherenNew:
	.string "Cheren: Hm? I know every TRAINER\n"
	.string "around here, and you're not one of\l"
	.string "them.\p"
	.string "...Wait. Are you {PLAYER}? The\n"
	.string "{STR_VAR_3} from {STR_VAR_2}?\p"
	.string "I'm CHEREN, from NUVEMA TOWN.\n"
	.string "PROFESSOR JUNIPER told us you were\l"
	.string "coming.$"

PW_Text_VisitorCherenKnown:
	.string "Cheren: {PLAYER}? I didn't expect to\n"
	.string "run into you here!\p"
	.string "So you're traveling through UNOVA\n"
	.string "now. PROFESSOR JUNIPER said a\l"
	.string "{STR_VAR_3} from {STR_VAR_2} was coming, but\l"
	.string "I didn't know it was you.$"

PW_Text_VisitorBiancaNew:
	.string "Bianca: Heeey, CHEREN! Wait for\n"
	.string "meee!\p"
	.string "Huh? Who's this? ...No way! Are you\n"
	.string "{PLAYER}?! The {STR_VAR_3} all the way\l"
	.string "from {STR_VAR_2}?!\p"
	.string "I'm BIANCA! CHEREN and I just got\n"
	.string "our very first POKéMON from\l"
	.string "PROFESSOR JUNIPER!\p"
	.string "Wow, wow! I've never met anyone from\n"
	.string "{STR_VAR_2} before!$"

PW_Text_VisitorBiancaKnown:
	.string "Bianca: Heeey, CHEREN! Wait for\n"
	.string "meee!\p"
	.string "Oh! {PLAYER}! It's you! So you're the\n"
	.string "{STR_VAR_3} from {STR_VAR_2} the professor\l"
	.string "was talking about!$"

PW_Text_VisitorCherenOnChampion:
	.string "Cheren: BIANCA, you're shouting.\p"
	.string "...But a real CHAMPION. That's\n"
	.string "exactly what I'm going to be.\p"
	.string "I've only just started, so I won't\n"
	.string "ask you for a battle yet. But I\l"
	.string "will. Count on it.$"

PW_Text_VisitorCherenOnTrainer:
	.string "Cheren: BIANCA, you're shouting.\p"
	.string "...Still, to come all this way just\n"
	.string "to see another region's POKéMON...\l"
	.string "That's impressive.\p"
	.string "I'm going to be the CHAMPION one\n"
	.string "day. Let's see which of us gets\l"
	.string "stronger first.$"

PW_Text_VisitorBiancaBye:
	.string "Bianca: I'm gonna go look for\n"
	.string "POKéMON on ROUTE 2! Come find me,\l"
	.string "{PLAYER}, OK? Bye-bye!$"

PW_Text_VisitorCherenPlaza:
	.string "Cheren: She's always like that.\n"
	.string "You'll get used to it.\p"
	.string "Anyway, something's going on in the\n"
	.string "plaza. Everyone's gathering over\l"
	.string "there.$"
