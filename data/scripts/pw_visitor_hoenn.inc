@ Pokémon World: Hoenn for a visitor (src/pw_visitor.c). The story plays in order, in chapters
@ (src/data/pw_visitor_hoenn.h); the Gyms are open in any order.

@ Birch comes to meet them (PW_EventScript_VisitorWelcome)
PW_EventScript_HoennWelcomeText::
	msgbox PW_Text_HoennWelcome, MSGBOX_YESNO
	return

@ Birch gives the PokéNav (in the lab, or on arrival if they'd rather look around first)
PW_EventScript_HoennPokenav::
	specialvar VAR_RESULT, PW_VisitorNeedsPokenav
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox PW_Text_HoennNav, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_HoennGotNav
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKENAV_GET
	setflag FLAG_RECEIVED_POKENAV
	setflag FLAG_ENABLE_PROF_BIRCH_MATCH_CALL
	msgbox PW_Text_HoennNavHow, MSGBOX_DEFAULT
	return

@ The lab: Birch has walked down to them (LittlerootTown_ProfessorBirchsLab_EventScript_VisitorScene)
PW_EventScript_HoennVisitorLab::
	setmet CHAR_BIRCH
	specialvar VAR_RESULT, PW_VisitorWasWelcomed
	call_if_eq VAR_RESULT, TRUE, PW_EventScript_HoennGreetAgain
	call_if_eq VAR_RESULT, FALSE, PW_EventScript_HoennGreetNew
	special PW_VisitorBufferTitle
	msgbox PW_Text_HoennOffer, MSGBOX_DEFAULT
	closemessage
	call PW_EventScript_VisitorStarter
	msgbox PW_Text_HoennFarewell, MSGBOX_DEFAULT
	call PW_EventScript_HoennPokenav
	msgbox PW_Text_HoennGoRoute103, MSGBOX_DEFAULT
	closemessage
	setvar VAR_BIRCH_LAB_STATE, 3
	clearflag FLAG_HIDE_ROUTE_103_RIVAL
	releaseall
	end
PW_EventScript_HoennGreetAgain:
	msgbox PW_Text_HoennGreetAgain, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_HoennGreetNew:
	msgbox PW_Text_HoennGreetNew, MSGBOX_DEFAULT
	return

@ Talking to Birch while the story is under way
PW_EventScript_HoennBirchTalk::
	lock
	faceplayer
	call PW_EventScript_HoennPokenav
	specialvar VAR_RESULT, PW_VisitorHoennChapter
	goto_if_eq VAR_RESULT, 0, PW_EventScript_HoennBirchHint0
	goto_if_eq VAR_RESULT, 1, PW_EventScript_HoennBirchHint1
	goto_if_eq VAR_RESULT, 2, PW_EventScript_HoennBirchHint2
	goto_if_eq VAR_RESULT, 3, PW_EventScript_HoennBirchHint3
	goto_if_eq VAR_RESULT, 4, PW_EventScript_HoennBirchHint4
	goto_if_eq VAR_RESULT, 5, PW_EventScript_HoennBirchHint5
	goto_if_eq VAR_RESULT, 6, PW_EventScript_HoennBirchHint6
	goto_if_eq VAR_RESULT, 7, PW_EventScript_HoennBirchHint7
	goto_if_eq VAR_RESULT, 8, PW_EventScript_HoennBirchHint8
	goto_if_eq VAR_RESULT, 9, PW_EventScript_HoennBirchHint9
	goto_if_eq VAR_RESULT, 10, PW_EventScript_HoennBirchHint10
	goto_if_eq VAR_RESULT, 11, PW_EventScript_HoennBirchHint11
	goto_if_eq VAR_RESULT, 12, PW_EventScript_HoennBirchHint12
	closemessage
	goto LittlerootTown_ProfessorBirchsLab_EventScript_BirchPw
PW_EventScript_HoennBirchHint0:
	msgbox PW_Text_HoennHint0, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint1:
	msgbox PW_Text_HoennHint1, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint2:
	msgbox PW_Text_HoennHint2, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint3:
	msgbox PW_Text_HoennHint3, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint4:
	msgbox PW_Text_HoennHint4, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint5:
	msgbox PW_Text_HoennHint5, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint6:
	msgbox PW_Text_HoennHint6, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint7:
	msgbox PW_Text_HoennHint7, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint8:
	msgbox PW_Text_HoennHint8, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint9:
	msgbox PW_Text_HoennHint9, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint10:
	msgbox PW_Text_HoennHint10, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint11:
	msgbox PW_Text_HoennHint11, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_HoennBirchHint12:
	msgbox PW_Text_HoennHint12, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Birch calls as each chapter opens (src/pw_visitor.c PW_TryVisitorCall)
PW_EventScript_HoennCall2::
	lockall
	pokenavcall PW_Text_HoennHint2
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall3::
	lockall
	pokenavcall PW_Text_HoennHint3
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall4::
	lockall
	pokenavcall PW_Text_HoennHint4
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall5::
	lockall
	pokenavcall PW_Text_HoennHint5
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall6::
	lockall
	pokenavcall PW_Text_HoennHint6
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall7::
	lockall
	pokenavcall PW_Text_HoennHint7
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall8::
	lockall
	pokenavcall PW_Text_HoennHint8
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall9::
	lockall
	pokenavcall PW_Text_HoennHint9
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall10::
	lockall
	pokenavcall PW_Text_HoennHint10
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall11::
	lockall
	pokenavcall PW_Text_HoennHint11
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall12::
	lockall
	pokenavcall PW_Text_HoennHint12
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_HoennCall13::
	lockall
	pokenavcall PW_Text_HoennHint13
	waitmessage
	closemessage
	releaseall
	end

@ After the Pokédex: no Running Shoes from Mom, who isn't theirs
PW_EventScript_HoennAfterPokedex::
	goto_if_unset FLAG_PW_VISITOR_HOENN, Common_EventScript_NopReturn
	setvar VAR_LITTLEROOT_TOWN_STATE, 4
	return

@ A Badge counts towards Norman's four only in a game started in Hoenn (a visitor may battle him any time)
PW_EventScript_HoennCountBadge::
	goto_if_set FLAG_PW_VISITOR_HOENN, Common_EventScript_NopReturn
	addvar VAR_PETALBURG_GYM_STATE, 1
	return

@ Tate and Liza beaten: Team Magma comes for the Space Center (for a visitor, when the story gets there)
PW_EventScript_HoennTateLizaStory::
	goto_if_unset FLAG_PW_VISITOR_HOENN, PW_EventScript_HoennSpaceStory
	return
PW_EventScript_HoennSpaceStory::
	setflag FLAG_HIDE_AQUA_HIDEOUT_GRUNTS
	clearflag FLAG_HIDE_SLATEPORT_CITY_HARBOR_PATRONS
	clearflag FLAG_HIDE_MOSSDEEP_CITY_TEAM_MAGMA
	clearflag FLAG_HIDE_MOSSDEEP_CITY_SPACE_CENTER_1F_TEAM_MAGMA
	clearflag FLAG_HIDE_MOSSDEEP_CITY_SPACE_CENTER_2F_TEAM_MAGMA
	clearflag FLAG_HIDE_MOSSDEEP_CITY_SPACE_CENTER_2F_STEVEN
	setvar VAR_MOSSDEEP_CITY_STATE, 1
	setflag FLAG_HIDE_MOSSDEEP_CITY_SPACE_CENTER_1F_STEVEN
	setvar VAR_MOSSDEEP_SPACE_CENTER_STATE, 1
	return

PW_EventScript_HoennSpaceStoryRun::
	call PW_EventScript_HoennSpaceStory
	end

@ Route 120's bridge is clear until Steven's turn there
PW_EventScript_HoennRoute120::
	specialvar VAR_RESULT, PW_VisitorHoennChapter
	goto_if_ge VAR_RESULT, 6, Common_EventScript_NopReturn
	call Route120_EventScript_SetBridgeClearMetatiles
	return

@ Lilycove's cove: Team Aqua's Wailmer don't block a visitor's way out to sea
PW_EventScript_HoennWailmer::
	goto_if_set FLAG_PW_VISITOR_HOENN, Common_EventScript_NopReturn
	goto LilycoveCity_EventScript_SetWailmerMetatiles

@ Sootopolis's Gym is open to a visitor until the crisis itself
PW_EventScript_HoennJuanDoor::
	goto_if_unset FLAG_PW_VISITOR_HOENN, SootopolisCity_EventScript_LockGymDoor
	goto_if_set FLAG_KYOGRE_ESCAPED_SEAFLOOR_CAVERN, SootopolisCity_EventScript_LockGymDoor
	return

@ Slateport's shipyard: Dock, before the Devon Goods, and when Mossdeep's Badge was won before them
PW_EventScript_HoennDock::
	specialvar VAR_RESULT, PW_VisitorHoennChapter
	goto_if_eq VAR_RESULT, 3, SlateportCity_SternsShipyard_1F_EventScript_DockGoods
	goto_if_gt VAR_RESULT, 3, SlateportCity_SternsShipyard_1F_EventScript_DockPw
	msgbox SlateportCity_SternsShipyard_1F_Text_CantMakeHeadsOrTails, MSGBOX_DEFAULT
	releaseall
	end

@ Mr. Stone, when they already have a PokéNav (Birch's)
PW_EventScript_HoennDevonNav::
	setflag FLAG_HIDE_RUSTBORO_CITY_POKEMON_SCHOOL_SCOTT
	msgbox PW_Text_HoennDevonNav, MSGBOX_DEFAULT
	goto RustboroCity_DevonCorp_3F_EventScript_PwMap

@ The Pokémon League's guards: closed to a visitor until Hoenn's story is through, then all eight Badges
PW_EventScript_HoennLeagueGuard::
	specialvar VAR_RESULT, PW_VisitorHoennChapter
	goto_if_lt VAR_RESULT, 13, PW_EventScript_HoennLeagueClosed
	specialvar VAR_RESULT, PW_HasAllHoennBadges
	goto_if_eq VAR_RESULT, FALSE, EverGrandeCity_PokemonLeague_1F_EventScript_NotAllBadges
	goto EverGrandeCity_PokemonLeague_1F_EventScript_PwAllBadges
PW_EventScript_HoennLeagueClosed:
	playse SE_FAILURE
	msgbox PW_Text_HoennLeagueClosed, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

@ The house next to Birch's: another Trainer's mom
PW_EventScript_HoennHost::
	call PW_Megas_EventScript_Gift21
	goto_if_eq VAR_RESULT, 1, PW_Megas_EventScript_ReleaseEnd
	lock
	faceplayer
	goto_if_unset FLAG_BADGE05_GET, PW_EventScript_HoennHostRest
	goto_if_set FLAG_RECEIVED_AMULET_COIN, PW_EventScript_HoennHostRest
	msgbox PW_Text_HoennHostCoin, MSGBOX_DEFAULT
	giveitem ITEM_AMULET_COIN
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_AMULET_COIN
	closemessage
	release
	end
PW_EventScript_HoennHostRest:
	msgbox PW_Text_HoennHost, MSGBOX_DEFAULT
	closemessage
	call Common_EventScript_OutOfCenterPartyHeal
	msgbox PW_Text_HoennHostBye, MSGBOX_DEFAULT
	closemessage
	release
	end

PW_Text_HoennWelcome:
	.string "PROF. BIRCH: Hey there! You're\n"
	.string "{PLAYER}, aren't you?\p"
	.string "I heard a {STR_VAR_2} was\n"
	.string "on the way, so I ran over from my\l"
	.string "fieldwork!\p"
	.string "I'm BIRCH. People in HOENN call me\n"
	.string "the POKéMON PROFESSOR.\p"
	.string "My LAB is in {STR_VAR_1}. If you\n"
	.string "want to see HOENN properly, that's\l"
	.string "the place to start.\p"
	.string "Shall I take you there now?$"

PW_Text_HoennNav:
	.string "PROF. BIRCH: Oh, and you'll want\n"
	.string "one of these. HOENN is a big place!$"

PW_Text_HoennGotNav:
	.string "{PLAYER} received a POKéNAV.$"

PW_Text_HoennNavHow:
	.string "PROF. BIRCH: It's a POKéNAV. The\n"
	.string "DEVON CORPORATION makes them.\p"
	.string "It has a map of HOENN, and I've put\n"
	.string "my number in it. I'll call if I\l"
	.string "hear anything you should know!$"

PW_Text_HoennGreetAgain:
	.string "PROF. BIRCH: Welcome to my LAB,\n"
	.string "{PLAYER}! Sorry about the mess. I'm\l"
	.string "hardly ever at my desk.$"

PW_Text_HoennGreetNew:
	.string "PROF. BIRCH: Oh! Hello there! You\n"
	.string "must be {PLAYER}!\p"
	.string "I'm BIRCH. People in HOENN call me\n"
	.string "the POKéMON PROFESSOR.\p"
	.string "I'm usually out in the field, so\n"
	.string "you're lucky to catch me in!$"

PW_Text_HoennOffer:
	.string "So you're a {STR_VAR_3} from\n"
	.string "{STR_VAR_2}!\p"
	.string "You've seen more POKéMON than most\n"
	.string "people I meet.\p"
	.string "But there's nothing like learning a\n"
	.string "new region with a POKéMON that was\l"
	.string "raised there.\p"
	.string "Go on, pick any one you like from\n"
	.string "my bag!$"

PW_Text_HoennFarewell:
	.string "PROF. BIRCH: Ha ha! You two look\n"
	.string "like a team already. No lessons\l"
	.string "needed from me!$"

PW_Text_HoennGoRoute103:
	.string "PROF. BIRCH: One more thing. My\n"
	.string "kid, {RIVAL}, is a TRAINER, too,\l"
	.string "and helps with my research.\p"
	.string "{RIVAL} is on ROUTE 103 right now,\n"
	.string "just north of OLDALE TOWN.\p"
	.string "{RIVAL} has never battled anyone\n"
	.string "from another region. Would you go\l"
	.string "and say hello?$"

PW_Text_HoennHint0:
	.string "PROF. BIRCH: {RIVAL} is on ROUTE\n"
	.string "103, north of OLDALE TOWN. Go and\l"
	.string "introduce yourself!$"

PW_Text_HoennHint1:
	.string "PROF. BIRCH: If you're heading out,\n"
	.string "try PETALBURG WOODS, west of\l"
	.string "PETALBURG CITY.\p"
	.string "A DEVON researcher I know is\n"
	.string "looking for POKéMON there. Say\l"
	.string "hello from me!$"

PW_Text_HoennHint2:
	.string "PROF. BIRCH: {PLAYER}! I heard\n"
	.string "you saved that DEVON researcher\l"
	.string "from TEAM AQUA. Thank you!\p"
	.string "DEVON's office is in RUSTBORO\n"
	.string "CITY. If TEAM AQUA is after\l"
	.string "their work, they'll try again\l"
	.string "there.\p"
	.string "Take on ROXANNE's GYM while\n"
	.string "you're in town, and keep your\l"
	.string "eyes open!$"

PW_Text_HoennHint3:
	.string "PROF. BIRCH: {PLAYER}! So MR.\n"
	.string "STONE is sending you to DEWFORD\l"
	.string "and SLATEPORT.\p"
	.string "Old MR. BRINEY lives by the sea\n"
	.string "on ROUTE 104. He'll take you in\l"
	.string "his boat.\p"
	.string "STEVEN should be in GRANITE\n"
	.string "CAVE, and the DEVON GOODS go to\l"
	.string "the shipyard in SLATEPORT.$"

PW_Text_HoennHint4:
	.string "PROF. BIRCH: {PLAYER}! CAPT.\n"
	.string "STERN told me what you did at\l"
	.string "the museum.\p"
	.string "Now there's word of TEAM MAGMA\n"
	.string "near FALLARBOR TOWN. They took a\l"
	.string "scientist to METEOR FALLS!\p"
	.string "Could you go and take a look?$"

PW_Text_HoennHint5:
	.string "PROF. BIRCH: {PLAYER}! TEAM MAGMA\n"
	.string "is taking that METEORITE to the\l"
	.string "top of MT. CHIMNEY.\p"
	.string "They want to wake the volcano!\n"
	.string "The CABLE CAR on ROUTE 112 is\l"
	.string "the quickest way up.$"

PW_Text_HoennHint6:
	.string "PROF. BIRCH: {PLAYER}! LAVARIDGE\n"
	.string "is safe, thanks to you.\p"
	.string "But the WEATHER INSTITUTE on\n"
	.string "ROUTE 119 isn't answering my\l"
	.string "calls. That's not like them.\p"
	.string "It's on the way to FORTREE CITY.\n"
	.string "Please, go and check on them!$"

PW_Text_HoennHint7:
	.string "PROF. BIRCH: {PLAYER}! The\n"
	.string "INSTITUTE called. They're all\l"
	.string "safe!\p"
	.string "They heard TEAM AQUA talking\n"
	.string "about MT. PYRE. Two old ORBS are\l"
	.string "kept at the summit.\p"
	.string "Take ROUTE 121 from LILYCOVE\n"
	.string "CITY, and hurry!$"

PW_Text_HoennHint8:
	.string "PROF. BIRCH: {PLAYER}! So both\n"
	.string "teams have the ORBS now…\p"
	.string "There's a hollow in JAGGED PASS,\n"
	.string "below MT. CHIMNEY. I'm sure TEAM\l"
	.string "MAGMA is hiding there.\p"
	.string "That emblem from MT. PYRE may\n"
	.string "open the way in.$"

PW_Text_HoennHint9:
	.string "PROF. BIRCH: {PLAYER}! Now it's\n"
	.string "TEAM AQUA. They're after CAPT.\l"
	.string "STERN's submarine!\p"
	.string "Go to the harbor in SLATEPORT.\n"
	.string "If they get away, their hideout\l"
	.string "is in a cove at LILYCOVE CITY.$"

PW_Text_HoennHint10:
	.string "PROF. BIRCH: {PLAYER}! TEAM MAGMA\n"
	.string "has sent a warning to the SPACE\l"
	.string "CENTER in MOSSDEEP CITY.\p"
	.string "STEVEN is there already.\n"
	.string "Challenge TATE and LIZA's GYM,\l"
	.string "and be ready when TEAM MAGMA\l"
	.string "comes!$"

PW_Text_HoennHint11:
	.string "PROF. BIRCH: {PLAYER}! TEAM\n"
	.string "AQUA's submarine is heading for\l"
	.string "the SEAFLOOR CAVERN.\p"
	.string "It's deep under ROUTE 128.\n"
	.string "STEVEN has something at home in\l"
	.string "MOSSDEEP to help you dive.\p"
	.string "ARCHIE must not wake KYOGRE!$"

PW_Text_HoennHint12:
	.string "PROF. BIRCH: {PLAYER}! Can you\n"
	.string "see the sky? KYOGRE and GROUDON\l"
	.string "are fighting in SOOTOPOLIS CITY!\p"
	.string "STEVEN is waiting for you there.\n"
	.string "Please, be careful!$"

PW_Text_HoennHint13:
	.string "PROF. BIRCH: {PLAYER}! The sky is\n"
	.string "clear again! You saved all of\l"
	.string "HOENN!\p"
	.string "The ELITE FOUR are back at the\n"
	.string "POKéMON LEAGUE, too.\p"
	.string "If you have all eight HOENN\n"
	.string "BADGES, go to EVER GRANDE CITY\l"
	.string "and show them who you are!$"

PW_Text_HoennDevonNav:
	.string "MR. STONE: Ah, but I see you\n"
	.string "already have one of our POKéNAVS!\p"
	.string "A gift from PROF. BIRCH? He has a\n"
	.string "good eye for people.\p"
	.string "One of my staff has a new feature\n"
	.string "for it. I'll send him to find you.\p"
	.string "By the way, I've heard that\n"
	.string "sinister criminals, MAGMA and AQUA,\l"
	.string "have been making trouble.\p"
	.string "You should rest up before you go.$"

PW_Text_HoennLeagueClosed:
	.string "I'm sorry, but the POKéMON LEAGUE\n"
	.string "is closed for now.\p"
	.string "TEAM MAGMA and TEAM AQUA are\n"
	.string "causing trouble all over HOENN, and\l"
	.string "the ELITE FOUR are out helping.\p"
	.string "They'll be back once HOENN is safe.$"

PW_Text_HoennHost:
	.string "Oh, hello! You're the visitor PROF.\n"
	.string "BIRCH was talking about!\p"
	.string "My own child is off on a journey,\n"
	.string "so the house is awfully quiet.\p"
	.string "There's always a bed here for a\n"
	.string "TRAINER far from home. Rest a\l"
	.string "while!$"

PW_Text_HoennHostBye:
	.string "There, your POKéMON look much\n"
	.string "better! Come by any time.$"

PW_Text_HoennHostCoin:
	.string "Is that NORMAN's BADGE? My, you\n"
	.string "must be strong!\p"
	.string "I've been keeping this for my own\n"
	.string "child, but you can put it to better\l"
	.string "use right now. Please, take it!$"

