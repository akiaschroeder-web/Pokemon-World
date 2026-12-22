@ Pokémon World: FireRed's Kanto for a visitor (src/pw_visitor.c, src/data/pw_visitor_kanto.h)

PW_EventScript_KantoWelcomeText::
	checkmet CHAR_OAK
	goto_if_eq VAR_RESULT, TRUE, PW_EventScript_KantoWelcomeTextMet
	msgbox PW_Text_KantoWelcome, MSGBOX_YESNO
	return
PW_EventScript_KantoWelcomeTextMet:
	msgbox PW_Text_KantoWelcomeMet, MSGBOX_YESNO
	return
PW_EventScript_KantoWelcomeYes::
	msgbox PW_Text_KantoWelcomeYes, MSGBOX_DEFAULT
	setvar VAR_RESULT, 7
	return
PW_EventScript_KantoWelcomeNo::
	msgbox PW_Text_KantoWelcomeNo, MSGBOX_DEFAULT
	setvar VAR_RESULT, 7
	return

PW_EventScript_KantoLabGreeting::
	specialvar VAR_RESULT, PW_VisitorWasWelcomed
	goto_if_eq VAR_RESULT, TRUE, PW_EventScript_KantoLabWelcomed
	checkmet CHAR_OAK
	goto_if_eq VAR_RESULT, TRUE, PalletTown_ProfessorOaksLab_EventScript_VisitorGreetingMet
	goto PalletTown_ProfessorOaksLab_EventScript_VisitorGreetingNew
PW_EventScript_KantoLabWelcomed:
	specialvar VAR_RESULT, PW_VisitorStarterSceneReady
	msgbox PW_Text_KantoLabWelcomed, MSGBOX_DEFAULT
	setmet CHAR_OAK
	return

PW_EventScript_KantoViridianGym::
	specialvar VAR_RESULT, PW_VisitorKantoChapter
	goto_if_lt VAR_RESULT, 11, Common_EventScript_NopReturn
	setvar VAR_MAP_SCENE_VIRIDIAN_CITY_GYM_DOOR, 1
	return

PW_EventScript_KantoPosterGrunt::
	lock
	faceplayer
	msgbox PW_Text_KantoPosterGrunt, MSGBOX_DEFAULT
	release
	end

PW_Text_KantoWelcome:
	.string "{STR_VAR_3}: Ah, there you are! You\n"
	.string "must be {PLAYER}!\p"
	.string "I heard that a\n"
	.string "{STR_VAR_2} was on\l"
	.string "the way, so I wanted to say hello\l"
	.string "myself.\p"
	.string "My name is OAK. People call me the\n"
	.string "POKéMON PROFESSOR.\p"
	.string "My laboratory is in {STR_VAR_1}. That’s\n"
	.string "where KANTO’s young TRAINERS set\l"
	.string "out from.\p"
	.string "Would you like to come along with\n"
	.string "me now?$"

PW_Text_KantoWelcomeMet:
	.string "{STR_VAR_3}: {PLAYER}! We meet again! I\n"
	.string "heard you were on your way to\l"
	.string "KANTO.\p"
	.string "My laboratory is in {STR_VAR_1}. That’s\n"
	.string "where KANTO’s young TRAINERS set\l"
	.string "out from.\p"
	.string "Would you like to come along with\n"
	.string "me now?$"

PW_Text_KantoWelcomeYes:
	.string "OAK: Excellent! It’s this way!$"

PW_Text_KantoWelcomeNo:
	.string "OAK: Of course! There’s plenty to\n"
	.string "see, and KANTO’s GYMS will welcome\l"
	.string "you in any order.\p"
	.string "I’ll mark {STR_VAR_1} on your map. Fly\n"
	.string "over whenever you like!$"

PW_Text_KantoLabWelcomed:
	.string "OAK: {PLAYER}! Welcome to my\n"
	.string "laboratory!\p"
	.string "When TRAINERS set out from PALLET\n"
	.string "TOWN, I give them a POKéMON to\l"
	.string "start them on their way.\p"
	.string "You’ve come a long way already, but\n"
	.string "every TRAINER who travels KANTO\l"
	.string "deserves a KANTO partner.\p"
	.string "Here, choose one!$"

PW_Text_KantoPosterGrunt:
	.string "What are you looking at? It’s just\n"
	.string "a poster! Go play the slots!$"

PW_EventScript_KantoCall2::
	lockall
	pokenavcall PW_Text_KantoHint2
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint2:
	.string "OAK: I hear you’ve met my\n"
	.string "grandson! He was heading for\l"
	.string "CERULEAN CITY next. I expect\l"
	.string "he’ll want to see how you’re\l"
	.string "doing.$"

PW_EventScript_KantoCall3::
	lockall
	pokenavcall PW_Text_KantoHint3
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint3:
	.string "OAK: There’s a contest on\n"
	.string "NUGGET BRIDGE, north of\l"
	.string "CERULEAN CITY. Five TRAINERS\l"
	.string "in a row! Have a go, won’t\l"
	.string "you?$"

PW_EventScript_KantoCall4::
	lockall
	pokenavcall PW_Text_KantoHint4
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint4:
	.string "OAK: Since you’re near\n"
	.string "CERULEAN, do visit BILL. He\l"
	.string "lives in the cottage at the\l"
	.string "end of ROUTE 25. A brilliant\l"
	.string "fellow, if a bit odd.$"

PW_EventScript_KantoCall5::
	lockall
	pokenavcall PW_Text_KantoHint5
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint5:
	.string "OAK: There’s been a burglary\n"
	.string "in CERULEAN CITY! They say\l"
	.string "TEAM ROCKET is behind it. Have\l"
	.string "a look behind that house,\l"
	.string "would you?$"

PW_EventScript_KantoCall6::
	lockall
	pokenavcall PW_Text_KantoHint6
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint6:
	.string "OAK: TEAM ROCKET has been seen\n"
	.string "around CELADON CITY’s GAME\l"
	.string "CORNER. Something isn’t right\l"
	.string "about that place. Do be\l"
	.string "careful.$"

PW_EventScript_KantoCall7::
	lockall
	pokenavcall PW_Text_KantoHint7
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint7:
	.string "OAK: I’ve had strange news\n"
	.string "from LAVENDER TOWN. Ghosts in\l"
	.string "the POKéMON TOWER! My grandson\l"
	.string "went to see for himself.$"

PW_EventScript_KantoCall8::
	lockall
	pokenavcall PW_Text_KantoHint8
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint8:
	.string "OAK: MR. FUJI of LAVENDER TOWN\n"
	.string "hasn’t come home. He went up\l"
	.string "the POKéMON TOWER. A SILPH\l"
	.string "SCOPE should show what’s\l"
	.string "haunting it.$"

PW_EventScript_KantoCall9::
	lockall
	pokenavcall PW_Text_KantoHint9
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint9:
	.string "OAK: TEAM ROCKET has taken\n"
	.string "over SILPH CO. in SAFFRON\l"
	.string "CITY! My grandson is already\l"
	.string "inside. Please, go and help\l"
	.string "him!$"

PW_EventScript_KantoCall10::
	lockall
	pokenavcall PW_Text_KantoHint10
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint10:
	.string "OAK: TEAM ROCKET’s boss must\n"
	.string "be at the very top of SILPH\l"
	.string "CO.! {PLAYER}, everyone there\l"
	.string "is counting on you!$"

PW_EventScript_KantoCall11::
	lockall
	pokenavcall PW_Text_KantoHint11
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint11:
	.string "OAK: Wonderful work in\n"
	.string "SAFFRON! By the way, VIRIDIAN\l"
	.string "CITY’s GYM LEADER is back at\l"
	.string "last. The doors are open.$"

PW_EventScript_KantoCall12::
	lockall
	pokenavcall PW_Text_KantoHint12
	waitmessage
	closemessage
	releaseall
	end
PW_Text_KantoHint12:
	.string "OAK: You beat VIRIDIAN’s GYM?\n"
	.string "Then the LEAGUE is next! It’s\l"
	.string "past ROUTE 22. I believe my\l"
	.string "grandson had the same idea.$"

