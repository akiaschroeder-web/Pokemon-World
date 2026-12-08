@ Pokémon World: visitors (src/pw_visitor.c). A player who arrived in the middle of a region's story
@ meets its professor in the lab and gets one of the region's starters (the "Region Entry Story Map"
@ doc, Q2). Each lab's own script shows the professor's greeting, then calls this.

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
