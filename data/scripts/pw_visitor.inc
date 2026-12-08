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
