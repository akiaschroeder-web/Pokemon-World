@ Pokémon World: Johto for a visitor (src/pw_visitor.c). The story plays in order, in chapters
@ (src/data/pw_visitor_johto.h); the Gyms are open in any order. PW_VisitorJohtoKind: 1 the Indigo League's
@ Champion, 2 has been to Kanto, 3 has never been there.

@ The road triggers that set each town up, all at once (a visitor may land anywhere)
PW_EventScript_JohtoVisitorSetup::
	call_if_eq VAR_VIOLET_CITY_STATE, 0, VioletCity_Hns_EventScript_Setup
	call_if_eq VAR_AZALEA_TOWN_STATE, 0, AzaleaTown_Hns_EventScript_Setup
	call_if_eq VAR_GOLDENROD_CITY_STATE, 0, GoldenrodCity_Hns_EventScript_Setup
	call_if_eq VAR_ECRUTEAK_CITY_STATE, 0, EcruteakCity_Hns_EventScript_Setup
	call_if_eq VAR_OLIVINE_CITY_STATE, 0, OlivineCity_Hns_EventScript_Setup
	call_if_eq VAR_MAHOGANY_TOWN_STATE, 0, MahoganyTown_EventScript_Setup_Hns
	end

@ Victories: the story moves on at once in a game started in Johto; a visitor's catches up in its own
@ time (src/pw_visitor.c UpdateJohtoVisitor)
PW_EventScript_JohtoBugsyStory::
	goto_if_set FLAG_PW_VISITOR_JOHTO, Common_EventScript_NopReturn
	setvar VAR_AZALEA_TOWN_STATE, 5
	return
PW_EventScript_JohtoCutStory::
	goto_if_set FLAG_PW_VISITOR_JOHTO, Common_EventScript_NopReturn
	setvar VAR_AZALEA_TOWN_STATE, 7
	return
PW_EventScript_JohtoMortyStory::
	goto_if_set FLAG_PW_VISITOR_JOHTO, Common_EventScript_NopReturn
	setvar VAR_ECRUTEAK_CITY_STATE, 4
	return
PW_EventScript_JohtoPryceStory::
	goto_if_set FLAG_PW_VISITOR_JOHTO, Common_EventScript_NopReturn
	setvar VAR_MAHOGANY_TOWN_STATE, 15
	return
PW_EventScript_JohtoWhitneyStory::
	goto_if_ge VAR_GOLDENROD_CITY_STATE, 6, Common_EventScript_NopReturn
	setvar VAR_GOLDENROD_CITY_STATE, 5
	return
PW_EventScript_JohtoRadioStory::
	goto_if_ge VAR_GOLDENROD_CITY_STATE, 3, Common_EventScript_NopReturn
	setvar VAR_GOLDENROD_CITY_STATE, 2
	return

@ Elm comes to meet them (PW_EventScript_VisitorWelcome); VAR_RESULT is the kind
PW_EventScript_JohtoWelcomeText::
	goto_if_eq VAR_RESULT, 1, PW_EventScript_JohtoWelcomeText1
	goto_if_eq VAR_RESULT, 2, PW_EventScript_JohtoWelcomeText2
	msgbox PW_Text_JohtoWelcome3, MSGBOX_YESNO
	return
PW_EventScript_JohtoWelcomeText1:
	msgbox PW_Text_JohtoWelcome1, MSGBOX_YESNO
	return
PW_EventScript_JohtoWelcomeText2:
	msgbox PW_Text_JohtoWelcome2, MSGBOX_YESNO
	return

@ Elm gives the Pokégear (in the lab, or on arrival if they'd rather look around first)
PW_EventScript_JohtoPokegear::
	specialvar VAR_RESULT, PW_VisitorNeedsPokegear
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox PW_Text_JohtoGear, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_JohtoGotGear
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKENAV_GET
	setflag FLAG_HNS_RECEIVED_POKENAV
	setflag FLAG_HNS_ADDED_MATCH_CALL_TO_POKENAV
	setflag FLAG_HNS_ENABLE_PROF_BIRCH_MATCH_CALL
	msgbox PW_Text_JohtoGearHow, MSGBOX_DEFAULT
	return

@ The lab: Elm has walked down to them (NewBarkTown_Lab_Hns_EventScript_VisitorScene)
.set LOCALID_JOHTO_ELM, 2
PW_EventScript_JohtoVisitorLab::
	special PW_VisitorBufferTitle
	specialvar VAR_RESULT, PW_VisitorJohtoKind
	call_if_eq VAR_RESULT, 1, PW_EventScript_JohtoGreet1
	call_if_eq VAR_RESULT, 2, PW_EventScript_JohtoGreet2
	call_if_eq VAR_RESULT, 3, PW_EventScript_JohtoGreet3
	closemessage
	call PW_EventScript_VisitorStarter
	call_if_eq VAR_HNS_STARTER_MON, 0, PW_EventScript_JohtoTookChikorita
	call_if_eq VAR_HNS_STARTER_MON, 1, PW_EventScript_JohtoTookCyndaquil
	call_if_eq VAR_HNS_STARTER_MON, 2, PW_EventScript_JohtoTookTotodile
	msgbox PW_Text_JohtoFarewell, MSGBOX_DEFAULT
	call PW_EventScript_JohtoPokegear
	closemessage
	delay 30
	playse SE_PC_LOGIN
	waitse
	applymovement LOCALID_JOHTO_ELM, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Text_JohtoEmail, MSGBOX_DEFAULT
	msgbox PW_Text_JohtoErrand, MSGBOX_DEFAULT
	closemessage
	setvar VAR_NEWBARKTOWN_LABSTATE, 3
	releaseall
	end

PW_EventScript_JohtoGreet1:
	msgbox PW_Text_JohtoGreet1, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_JohtoGreet2:
	msgbox PW_Text_JohtoGreet2, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_JohtoGreet3:
	msgbox PW_Text_JohtoGreet3, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return

@ only the ball they took: Silver takes his on the day of the theft (PoliceEpisode)
PW_EventScript_JohtoTookChikorita:
	setflag FLAG_HIDE_CHIKORITABALL
	removeobject 4
	return
PW_EventScript_JohtoTookCyndaquil:
	setflag FLAG_HIDE_CYNDAQUILBALL
	removeobject 5
	return
PW_EventScript_JohtoTookTotodile:
	setflag FLAG_HIDE_TOTODILEBALL
	removeobject 6
	return

@ Talking to Elm, once he has given them their starter
PW_EventScript_JohtoElmTalk::
	call PW_EventScript_JohtoPokegear
	goto_if_eq VAR_NEWBARKTOWN_LABSTATE, 2, PW_EventScript_JohtoElmReminder
	goto_if_eq VAR_NEWBARKTOWN_LABSTATE, 3, PW_EventScript_JohtoElmReminder
	goto_if_eq VAR_NEWBARKTOWN_LABSTATE, 4, PW_EventScript_JohtoLabOfficerTalk
	goto_if_set FLAG_HIDE_NEWBARKTOWN_LAB_AIDE, NewBarkTown_Lab_Hns_EventScript_ElmAideIsWaiting
	call_if_unset FLAG_SHOWN_ELM_TOGEPI, NewBarkTown_Lab_Hns_EventScript_Elm_Check_Togepi
	specialvar VAR_RESULT, PW_VisitorJohtoChapter
	switch VAR_RESULT
	case 1, PW_EventScript_JohtoElmHint1
	case 2, PW_EventScript_JohtoElmHint2
	case 3, PW_EventScript_JohtoElmHint3
	case 4, PW_EventScript_JohtoElmHint4
	case 5, PW_EventScript_JohtoElmHint5
	case 6, PW_EventScript_JohtoElmHint6
	case 7, PW_EventScript_JohtoElmHint7
	case 8, PW_EventScript_JohtoElmHint8
	msgbox PW_Text_JohtoChat, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmReminder:
	msgbox PW_Text_JohtoReminder, MSGBOX_DEFAULT
PW_EventScript_JohtoRelease:
	closemessage
	release
	end
PW_EventScript_JohtoElmHint1:
	msgbox PW_Text_JohtoHint1Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint2:
	msgbox PW_Text_JohtoHint2Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint3:
	msgbox PW_Text_JohtoHint3Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint4:
	msgbox PW_Text_JohtoHint4Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint5:
	msgbox PW_Text_JohtoHint5Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint6:
	msgbox PW_Text_JohtoHint6Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint7:
	msgbox PW_Text_JohtoHint7Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease
PW_EventScript_JohtoElmHint8:
	msgbox PW_Text_JohtoHint8Lab, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoRelease

@ Elm calls as each chapter opens (src/pw_visitor.c PW_TryVisitorCall)
PW_EventScript_JohtoCall2::
	lockall
	pokenavcall PW_Text_JohtoHint2
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall3::
	lockall
	pokenavcall PW_Text_JohtoHint3
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall4::
	lockall
	pokenavcall PW_Text_JohtoHint4
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall5::
	lockall
	pokenavcall PW_Text_JohtoHint5
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall6::
	lockall
	pokenavcall PW_Text_JohtoHint6
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall7::
	lockall
	pokenavcall PW_Text_JohtoHint7
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_JohtoCall8::
	lockall
	pokenavcall PW_Text_JohtoHint8
	waitmessage
	closemessage
	releaseall
	end

@ The officer in the lab, until they've run into the thief in Cherrygrove (a visitor may have flown past him)
PW_EventScript_JohtoLabOfficer::
	lock
	faceplayer
PW_EventScript_JohtoLabOfficerTalk::
	msgbox PW_Text_JohtoOfficer, MSGBOX_DEFAULT
	closemessage
	release
	end

@ After the theft, instead of the starter's "you could be Champion" and "talk to your mom"
PW_EventScript_JohtoAfterTheft::
	msgbox PW_Text_JohtoTheft, MSGBOX_DEFAULT
	closemessage
	setvar VAR_NEWBARKTOWN_LABSTATE, 6
	setvar VAR_NEWBARK_TOWN_STATE, 5
	setflag FLAG_HIDE_MOMS_FRIEND
	clearflag FLAG_HIDE_MOMS_FRIEND2
	setflag FLAG_HNS_ADVENTURE_STARTED
	clearflag FLAG_HIDE_ROUTE_30_NPCS
	removeitem ITEM_MYSTERY_EGG
	release
	end

@ Azalea: Kurt, before the Slowpoke Well's turn
PW_EventScript_JohtoKurtBusy::
	msgbox PW_Text_JohtoKurtBusy, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Mr. Pokémon's house: Professor Oak, who may know them already
PW_EventScript_JohtoOakMeets::
	special PW_VisitorBufferTitle
	checkmet CHAR_OAK
	goto_if_eq VAR_RESULT, FALSE, PW_EventScript_JohtoOakNew
	specialvar VAR_RESULT, PW_VisitorJohtoKind
	goto_if_eq VAR_RESULT, 1, PW_EventScript_JohtoOakChampion
	msgbox PW_Text_JohtoOakKnown2, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoOakDex
PW_EventScript_JohtoOakChampion:
	msgbox PW_Text_JohtoOakKnown1, MSGBOX_DEFAULT
	goto PW_EventScript_JohtoOakDex
PW_EventScript_JohtoOakNew:
	msgbox PW_Text_JohtoOakNew, MSGBOX_DEFAULT
	setmet CHAR_OAK
PW_EventScript_JohtoOakDex:
	goto_if_unset FLAG_SYS_POKEDEX_GET, PW_EventScript_JohtoOakNoDex
	msgbox PW_Text_JohtoOakDex, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_JohtoDexUpdated
	waitmessage
	waitfanfare
	goto MrPokemonHouse_EventScript_PwOakParting_Hns
PW_EventScript_JohtoOakNoDex:
	msgbox PW_Text_JohtoOakNoDex, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message MrPokemonHouse_Text_GetDex_Hns
	waitmessage
	waitfanfare
	goto MrPokemonHouse_EventScript_PwOakParting_Hns

@ The house next to Elm's lab: another Trainer's mom
PW_EventScript_JohtoHost::
	msgbox PW_Text_JohtoHost, MSGBOX_DEFAULT
	closemessage
	call Common_EventScript_OutOfCenterPartyHeal
	msgbox PW_Text_JohtoHostBye, MSGBOX_DEFAULT
	closemessage
	release
	end

@ The Pokémon League Reception Gate: closed to a visitor until Johto's story is through
PW_EventScript_JohtoLeagueGate::
	specialvar VAR_RESULT, PW_VisitorJohtoChapter
	goto_if_eq VAR_RESULT, 8, ReceptionGate_Hns_EventScript_PwKimonoCheck
	goto_if_gt VAR_RESULT, 8, PW_EventScript_JohtoLeagueBadges
	specialvar VAR_RESULT, PW_VisitorJohtoKind
	call_if_eq VAR_RESULT, 1, PW_EventScript_JohtoGate1
	call_if_ge VAR_RESULT, 2, PW_EventScript_JohtoGate2
	closemessage
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_WalkDown1_Hns
	waitmovement 0
	release
	end
PW_EventScript_JohtoGate1:
	msgbox PW_Text_JohtoGate1, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_JohtoGate2:
	msgbox PW_Text_JohtoGate2, MSGBOX_DEFAULT
	setvar VAR_RESULT, 0
	return
PW_EventScript_JohtoLeagueBadges:
	specialvar VAR_RESULT, PW_HasAllJohtoBadges
	goto_if_eq VAR_RESULT, FALSE, ReceptionGate_Hns_EventScript_NotEnough
	goto ReceptionGate_Hns_EventScript_PwKimonoCheck

PW_Text_JohtoWelcome1:
	.string "PROF. ELM: Excuse me! {PLAYER},\n"
	.string "isn't it? The CHAMPION of the INDIGO\l"
	.string "LEAGUE!\p"
	.string "KANTO and JOHTO share that LEAGUE,\n"
	.string "so everyone here has been talking\l"
	.string "about you!\p"
	.string "I'm PROF. ELM. I study POKéMON over\n"
	.string "in {STR_VAR_1}. When I heard you\l"
	.string "were coming, I just had to meet you!\p"
	.string "Would you like to see my lab? I can\n"
	.string "take you there right now.$"

PW_Text_JohtoWelcome2:
	.string "PROF. ELM: Excuse me! Are you\n"
	.string "{PLAYER}?\p"
	.string "I heard a TRAINER who's been\n"
	.string "traveling through KANTO was on the\l"
	.string "way here!\p"
	.string "I'm PROF. ELM. I study POKéMON over\n"
	.string "in {STR_VAR_1}.\p"
	.string "KANTO is right next door, but JOHTO\n"
	.string "has POKéMON you won't see over\l"
	.string "there!\p"
	.string "Would you like to see my lab? I can\n"
	.string "take you there right now.$"

PW_Text_JohtoWelcome3:
	.string "PROF. ELM: Excuse me! You must be\n"
	.string "{PLAYER}!\p"
	.string "I heard a {STR_VAR_2}\n"
	.string "was arriving today, so I came to\l"
	.string "say hello!\p"
	.string "I'm PROF. ELM. I study POKéMON over\n"
	.string "in {STR_VAR_1}.\p"
	.string "Is this your first time in this part\n"
	.string "of the world? KANTO is just east of\l"
	.string "here, and the two regions share one\l"
	.string "POKéMON LEAGUE!\p"
	.string "Would you like to see my lab? I can\n"
	.string "take you there right now.$"

PW_Text_JohtoGreet1:
	.string "ELM: Welcome, {PLAYER}! I'm PROF.\n"
	.string "ELM, and this is my lab. I study how\l"
	.string "POKéMON grow and evolve.\p"
	.string "To think the INDIGO CHAMPION is\n"
	.string "standing right in front of me!\p"
	.string "You must know KANTO's POKéMON inside\n"
	.string "and out. But how about one from\l"
	.string "JOHTO?\p"
	.string "I have three here that need a\n"
	.string "TRAINER. I'd love to see how one\l"
	.string "grows up beside a CHAMPION's team.\p"
	.string "Please, choose one!$"

PW_Text_JohtoGreet2:
	.string "ELM: Welcome, {PLAYER}! I'm PROF.\n"
	.string "ELM, and this is my lab. I study how\l"
	.string "POKéMON grow and evolve.\p"
	.string "You've been traveling through KANTO,\n"
	.string "haven't you? We're neighbors, but\l"
	.string "there's so much here that you won't\l"
	.string "find there!\p"
	.string "I have three JOHTO POKéMON here that\n"
	.string "need a TRAINER. I'd love to see how\l"
	.string "one grows up beside your team.\p"
	.string "Please, choose one!$"

PW_Text_JohtoGreet3:
	.string "ELM: Welcome, {PLAYER}! I'm PROF.\n"
	.string "ELM, and this is my lab. I study how\l"
	.string "POKéMON grow and evolve.\p"
	.string "A {STR_VAR_3} all the way from\n"
	.string "{STR_VAR_2}! You must have raised\l"
	.string "POKéMON I've only read about!\p"
	.string "I have three JOHTO POKéMON here that\n"
	.string "need a TRAINER. I'd love to see how\l"
	.string "one grows up beside your team.\p"
	.string "Please, choose one!$"

PW_Text_JohtoFarewell:
	.string "ELM: A fine choice! I just know\n"
	.string "you'll take good care of it.$"

PW_Text_JohtoGear:
	.string "ELM: Oh! You don't have a POKéGEAR,\n"
	.string "do you?\p"
	.string "Everyone in JOHTO carries one! Here,\n"
	.string "please take this.$"

PW_Text_JohtoGotGear:
	.string "{PLAYER} obtained the POKéGEAR!$"

PW_Text_JohtoGearHow:
	.string "ELM: It's a phone and more, all in\n"
	.string "one. My number is already in it.\p"
	.string "I'll call you if anything comes up!$"

PW_Text_JohtoEmail:
	.string "ELM: Hm? I've got an e-mail!\p"
	.string "… … …\p"
	.string "It's from MR. POKéMON. He's always\n"
	.string "finding odd things and raving about\l"
	.string "them.\p"
	.string "He says he's made a real discovery\n"
	.string "this time!$"

PW_Text_JohtoErrand:
	.string "ELM: My aides and I can't leave our\n"
	.string "research right now…\p"
	.string "{PLAYER}, since you're traveling\n"
	.string "anyway, would you visit him for me?\p"
	.string "His house is on ROUTE 30. Go west to\n"
	.string "CHERRYGROVE CITY, then north.\p"
	.string "It's a lovely way to see JOHTO for\n"
	.string "the first time, too!\p"
	.string "I'm counting on you!$"

PW_Text_JohtoReminder:
	.string "ELM: MR. POKéMON's house is on ROUTE\n"
	.string "30. Go west to CHERRYGROVE CITY,\l"
	.string "then north.\p"
	.string "I can't wait to hear what he found!$"

PW_Text_JohtoOfficer:
	.string "Someone broke in here and stole a\n"
	.string "POKéMON!\p"
	.string "We're looking for a young male with\n"
	.string "long, red hair.\p"
	.string "He was last seen running toward\n"
	.string "CHERRYGROVE CITY. You didn't pass\l"
	.string "him on the way, did you?$"

PW_Text_JohtoTheft:
	.string "ELM: But… is it a POKéMON EGG? If it\n"
	.string "is, it's a great discovery! I'll\l"
	.string "look into it right away!\p"
	.string "{PLAYER}, thank you. You've only\n"
	.string "just come to JOHTO, and you've\l"
	.string "already faced a thief for us…\p"
	.string "If you'd like to collect BADGES\n"
	.string "here, the GYMS will be glad to have\l"
	.string "you, in any order you like.\p"
	.string "But would you go to VIOLET CITY\n"
	.string "first? A red-haired boy was seen\l"
	.string "asking about SPROUT TOWER there.\p"
	.string "I'll call you if I learn anything\n"
	.string "about this EGG!$"

PW_Text_JohtoChat:
	.string "ELM: How's your JOHTO POKéMON doing?\p"
	.string "Raising it alongside your POKéMON\n"
	.string "from other places must teach it all\l"
	.string "kinds of things!$"

PW_Text_JohtoHint2:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "My friend KURT lives in AZALEA\n"
	.string "TOWN, and he's very upset.\p"
	.string "All of the SLOWPOKE in town have\n"
	.string "disappeared! And there's a man\l"
	.string "in black guarding the well…\p"
	.string "AZALEA TOWN is south of VIOLET\n"
	.string "CITY, past UNION CAVE. Would you\l"
	.string "go and see KURT?$"

PW_Text_JohtoHint3:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "I heard the SLOWPOKE are safe!\n"
	.string "Thank you!\p"
	.string "But that red-haired boy is still\n"
	.string "around AZALEA TOWN.\p"
	.string "He only cares about strong\n"
	.string "TRAINERS. If you beat BUGSY at\l"
	.string "the GYM there, I'm sure he'll\l"
	.string "come looking for you.$"

PW_Text_JohtoHint4:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "There's trouble in ECRUTEAK\n"
	.string "CITY!\p"
	.string "A man from TEAM ROCKET is\n"
	.string "bothering the KIMONO GIRLS at\l"
	.string "the DANCE THEATER.\p"
	.string "Could you help them?$"

PW_Text_JohtoHint5:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "While you're near ECRUTEAK CITY,\n"
	.string "have you seen the BURNED TOWER?\p"
	.string "They say legendary POKéMON sleep\n"
	.string "beneath it. A man named EUSINE\l"
	.string "is looking into it right now.\p"
	.string "That red-haired boy was seen\n"
	.string "there, too. Please be careful!$"

PW_Text_JohtoHint6:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "Something strange is going on at\n"
	.string "the LAKE OF RAGE, north of\l"
	.string "MAHOGANY TOWN.\p"
	.string "MAGIKARP are evolving into\n"
	.string "GYARADOS, one after another!\p"
	.string "I study evolution, and that's\n"
	.string "not natural at all. Would you\l"
	.string "look into it?$"

PW_Text_JohtoHint7:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "MAHOGANY TOWN is safe, thanks to\n"
	.string "you and LANCE!\p"
	.string "PRYCE is waiting in the GYM\n"
	.string "there, if you haven't faced him\l"
	.string "yet.\p"
	.string "Still… I can't help thinking\n"
	.string "TEAM ROCKET isn't finished. I'll\l"
	.string "call if I hear anything.$"

PW_Text_JohtoHint8:
	.string "PROF.ELM: Hello, {PLAYER}?\p"
	.string "JOHTO is finally free of TEAM\n"
	.string "ROCKET!\p"
	.string "If you haven't been to\n"
	.string "BLACKTHORN CITY, you should go!\p"
	.string "CLAIR, the GYM LEADER, tests\n"
	.string "strong TRAINERS in the DRAGON'S\l"
	.string "DEN behind her GYM.$"

PW_Text_JohtoKurtBusy:
	.string "KURT: Hm? Who are you? A traveler,\n"
	.string "eh?\p"
	.string "If you want me to make some BALLS,\n"
	.string "it'll have to wait.\p"
	.string "Something's wrong with the SLOWPOKE\n"
	.string "around here, and I mean to find out\l"
	.string "what.\p"
	.string "Come back another time!$"

PW_Text_JohtoOakKnown1:
	.string "OAK: {PLAYER}! So you're the TRAINER\n"
	.string "PROF.ELM sent!\p"
	.string "The last time I saw you, you had\n"
	.string "just become the INDIGO CHAMPION!\p"
	.string "I'm in JOHTO for my radio show, and\n"
	.string "I stopped by to see my old friend\l"
	.string "MR. POKéMON.$"

PW_Text_JohtoOakKnown2:
	.string "OAK: Well, if it isn't {PLAYER}! I\n"
	.string "didn't expect to see you in JOHTO!\p"
	.string "I'm here for my radio show, and I\n"
	.string "stopped by to see my old friend MR.\l"
	.string "POKéMON.$"

PW_Text_JohtoOakNew:
	.string "OAK: Aha! So you're {PLAYER}!\p"
	.string "I'm OAK, a POKéMON researcher from\n"
	.string "KANTO. MR. POKéMON is an old friend\l"
	.string "of mine.\p"
	.string "PROF.ELM told me that a {STR_VAR_3}\n"
	.string "from {STR_VAR_2} had arrived, so I\l"
	.string "waited here to meet you!$"

PW_Text_JohtoOakDex:
	.string "OAK: And you're already carrying a\n"
	.string "POKéDEX!\p"
	.string "Let me see it for a moment. I'll\n"
	.string "update it with what we know about\l"
	.string "JOHTO's POKéMON.$"

PW_Text_JohtoDexUpdated:
	.string "{PLAYER}'s POKéDEX was updated!$"

PW_Text_JohtoOakNoDex:
	.string "OAK: You seem dependable. How would\n"
	.string "you like to help me out?\p"
	.string "This is the latest version of the\n"
	.string "POKéDEX. It records data on POKéMON\l"
	.string "you've seen or caught!$"

PW_Text_JohtoHost:
	.string "Oh, hello! You must be {PLAYER}.\n"
	.string "PROF.ELM told me about you!\p"
	.string "My own child left on a journey, so\n"
	.string "it's a little quiet around here.\p"
	.string "You've come such a long way. Won't\n"
	.string "you and your POKéMON have a rest?$"

PW_Text_JohtoHostBye:
	.string "There, that's better!\p"
	.string "Come by whenever you're in NEW BARK\n"
	.string "TOWN. Visitors are always welcome\l"
	.string "here.$"

PW_Text_JohtoGate1:
	.string "CHAMPION {PLAYER}! It's an honor!\p"
	.string "But you won your title with KANTO's\n"
	.string "BADGES. To challenge the LEAGUE from\l"
	.string "JOHTO, you need all eight JOHTO\l"
	.string "BADGES.\p"
	.string "And right now, nobody can challenge\n"
	.string "it. LANCE is away, looking into\l"
	.string "trouble with TEAM ROCKET all over\l"
	.string "JOHTO.\p"
	.string "Please come back once things have\n"
	.string "settled down!$"

PW_Text_JohtoGate2:
	.string "I'm sorry, but the POKéMON LEAGUE\n"
	.string "isn't taking challengers from other\l"
	.string "regions right now.\p"
	.string "LANCE is away, looking into trouble\n"
	.string "with TEAM ROCKET all over JOHTO.\p"
	.string "Please come back with all eight\n"
	.string "JOHTO BADGES once things have\l"
	.string "settled down!$"

PW_Text_JohtoHint1Lab:
	.string "ELM: A red-haired boy was seen going\n"
	.string "into SPROUT TOWER, in VIOLET CITY.\p"
	.string "I think he's the one who stole my\n"
	.string "POKéMON! Would you take a look?$"

PW_Text_JohtoHint2Lab:
	.string "ELM: My friend KURT lives in AZALEA\n"
	.string "TOWN, and he's very upset.\p"
	.string "All of the SLOWPOKE in town have\n"
	.string "disappeared! And there's a man in\l"
	.string "black guarding the well…\p"
	.string "AZALEA TOWN is south of VIOLET CITY,\n"
	.string "past UNION CAVE. Would you go and\l"
	.string "see KURT?$"

PW_Text_JohtoHint3Lab:
	.string "ELM: I heard the SLOWPOKE are safe!\n"
	.string "Thank you!\p"
	.string "But that red-haired boy is still\n"
	.string "around AZALEA TOWN.\p"
	.string "He only cares about strong TRAINERS.\n"
	.string "If you beat BUGSY at the GYM there,\l"
	.string "I'm sure he'll come looking for you.$"

PW_Text_JohtoHint4Lab:
	.string "ELM: There's trouble in ECRUTEAK\n"
	.string "CITY!\p"
	.string "A man from TEAM ROCKET is bothering\n"
	.string "the KIMONO GIRLS at the DANCE\l"
	.string "THEATER.\p"
	.string "Could you help them?$"

PW_Text_JohtoHint5Lab:
	.string "ELM: While you're near ECRUTEAK\n"
	.string "CITY, have you seen the BURNED\l"
	.string "TOWER?\p"
	.string "They say legendary POKéMON sleep\n"
	.string "beneath it. A man named EUSINE is\l"
	.string "looking into it right now.\p"
	.string "That red-haired boy was seen there,\n"
	.string "too. Please be careful!$"

PW_Text_JohtoHint6Lab:
	.string "ELM: Something strange is going on\n"
	.string "at the LAKE OF RAGE, north of\l"
	.string "MAHOGANY TOWN.\p"
	.string "MAGIKARP are evolving into GYARADOS,\n"
	.string "one after another!\p"
	.string "I study evolution, and that's not\n"
	.string "natural at all. Would you look into\l"
	.string "it?$"

PW_Text_JohtoHint7Lab:
	.string "ELM: MAHOGANY TOWN is safe, thanks\n"
	.string "to you and LANCE!\p"
	.string "PRYCE is waiting in the GYM there,\n"
	.string "if you haven't faced him yet.\p"
	.string "Still… I can't help thinking TEAM\n"
	.string "ROCKET isn't finished. I'll call if\l"
	.string "I hear anything.$"

PW_Text_JohtoHint8Lab:
	.string "ELM: JOHTO is finally free of TEAM\n"
	.string "ROCKET!\p"
	.string "If you haven't been to BLACKTHORN\n"
	.string "CITY, you should go!\p"
	.string "CLAIR, the GYM LEADER, tests strong\n"
	.string "TRAINERS in the DRAGON'S DEN behind\l"
	.string "her GYM.$"

