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

@ A parcel from the visitor's mom: what the region's own mom hands over in its opening (src/pw_visitor.c)
PW_EventScript_HomeDeliveryJohto::
	lockall
	playse SE_PIN
	msgbox PW_Text_ParcelFromHome, MSGBOX_DEFAULT
	msgbox PW_Text_MomsLetterPokegear, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_ObtainedPokegear
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKENAV_GET
	setflag FLAG_HNS_RECEIVED_POKENAV
	setflag FLAG_HNS_ADDED_MATCH_CALL_TO_POKENAV
	msgbox PW_Text_PokegearHowTo, MSGBOX_DEFAULT
	releaseall
	end

PW_Text_ParcelFromHome:
	.string "Hm? A DELIVERY PERSON hands {PLAYER}\n"
	.string "a parcel…\p"
	.string "It's from MOM!$"

PW_Text_MomsLetterPokegear:
	.string "There's a letter inside.\p"
	.string "“{PLAYER}, I hear everyone in JOHTO\n"
	.string "carries a POKéGEAR, so I got you one!\p"
	.string "It has a phone, so call home once in a\n"
	.string "while, okay? Love, MOM.”$"

PW_Text_ObtainedPokegear:
	.string "{PLAYER} obtained the POKéGEAR!$"

PW_Text_PokegearHowTo:
	.string "The POKéGEAR can be opened from\n"
	.string "the menu.$"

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
	.string "Challenge, too, talk to Lee. I bet\l"
	.string "he'll endorse you!\p"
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
	msgbox PW_Text_VisitorWelcome, MSGBOX_YESNO
	special PW_VisitorWelcomeDone
	goto_if_eq VAR_RESULT, YES, PW_EventScript_VisitorWelcomeYes
	msgbox PW_Text_VisitorWelcomeNo, MSGBOX_DEFAULT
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

PW_EventScript_VisitorWelcomeYes:
	msgbox PW_Text_VisitorWelcomeYes, MSGBOX_DEFAULT
	closemessage
	special DoWarp
	waitstate
	releaseall
	end

PW_Text_VisitorWelcome:
	.string "{STR_VAR_3}: Excuse me! You must be\n"
	.string "{PLAYER}!\p"
	.string "I heard a CHAMPION from {STR_VAR_2} was\n"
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
	.string "I'll mark {STR_VAR_1} on your map, so you\n"
	.string "can fly over whenever you're ready!$"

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
