@ Pokémon World: Sinnoh for a visitor (src/pw_visitor.c). The story plays in order, in chapters
@ (src/data/pw_visitor_sinnoh.h); the Gyms are open in any order.

@ Rowan's answers to theirs (PW_EventScript_VisitorWelcome; VAR_RESULT stays 5, so the common ones are skipped)
PW_EventScript_SinnohWelcomeYes::
	msgbox PW_Text_SinnohWelcomeYes, MSGBOX_DEFAULT
	setvar VAR_RESULT, 5
	return
PW_EventScript_SinnohWelcomeNo::
	msgbox PW_Text_SinnohWelcomeNo, MSGBOX_DEFAULT
	setvar VAR_RESULT, 5
	return

@ Rowan gives the Pokétch (in the lab, or on arrival if they'd rather look around first)
PW_EventScript_SinnohPoketch::
	specialvar VAR_RESULT, PW_VisitorNeedsPoketch
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox PW_Text_SinnohPoketch, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_SinnohGotPoketch
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKENAV_GET
	setflag FLAG_SN_RECEIVED_POKENAV
	msgbox PW_Text_SinnohPoketchHow, MSGBOX_DEFAULT
	return

@ The lab: Rowan has walked down to them (SandgemLab_EventScript_VisitorScene)
PW_EventScript_SinnohVisitorLab::
	setmet CHAR_ROWAN
	specialvar VAR_RESULT, PW_VisitorWasWelcomed
	call_if_eq VAR_RESULT, TRUE, PW_EventScript_SinnohGreetAgain
	call_if_eq VAR_RESULT, FALSE, PW_EventScript_SinnohGreetNew
	special PW_VisitorBufferTitle
	msgbox PW_Text_SinnohOffer, MSGBOX_DEFAULT
	closemessage
	call PW_EventScript_VisitorStarter
	msgbox PW_Text_SinnohFarewell, MSGBOX_DEFAULT
	call PW_EventScript_SinnohPokedex
	closemessage
	clearflag FLAG_HIDE_LAB_DAWN
	addobject LOCALID_SANDGEM_LAB_ASSISTANT @ they stand at the back, out of sight from here
	sn_walkto LOCALID_SANDGEM_LAB_ASSISTANT, 7, 11, SN_SPEED_NORMAL, DIR_WEST
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	call Sinnoh_EventScript_BufferCounterpartName
	msgbox PW_Text_SinnohAssistant, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	setmet CHAR_SINNOH_ASSISTANT
	call PW_EventScript_SinnohErrand
	setflag FLAG_HIDE_LAB_DAWN
	releaseall
	end
PW_EventScript_SinnohGreetAgain:
	msgbox PW_Text_SinnohGreetAgain, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_SinnohGreetNew:
	msgbox PW_Text_SinnohGreetNew, MSGBOX_DEFAULT
	return
PW_EventScript_SinnohPokedex:
	goto_if_set FLAG_SYS_POKEDEX_GET, PW_EventScript_SinnohPokedexHas
	msgbox PW_Text_SinnohDexNew, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_SinnohGotDex
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	return
PW_EventScript_SinnohPokedexHas:
	msgbox PW_Text_SinnohDexHas, MSGBOX_DEFAULT
	return
PW_EventScript_SinnohErrand:
	call PW_EventScript_SinnohPoketch
	msgbox PW_Text_SinnohErrand, MSGBOX_DEFAULT
	closemessage
	setvar VAR_SINNOH_STORY, 9
	return

@ Leaving the lab: Barry runs into them (SandgemTown_EventScript_Rowan, on frame at 9)
PW_EventScript_SinnohMeetBarry::
	setobjectxyperm LOCALID_SANDGEM_BARRY, 3, 11
	clearflag FLAG_HIDE_SANDGEM_BARRY
	addobject LOCALID_SANDGEM_BARRY
	sn_walktoplayer LOCALID_SANDGEM_BARRY, SN_SPEED_FAST
	waitmovement 0
	playse SE_M_STRENGTH
	sn_playerface LOCALID_SANDGEM_BARRY
	waitmovement 0
	msgbox PW_Text_SinnohBarryThud, MSGBOX_DEFAULT
	msgbox PW_Text_SinnohBarryIntro, MSGBOX_DEFAULT
	special PW_VisitorBufferTitle
	msgbox PW_Text_SinnohBarryTitle, MSGBOX_DEFAULT
	msgbox PW_Text_SinnohBarryLeaves, MSGBOX_DEFAULT
	closemessage
	sn_walkto LOCALID_SANDGEM_BARRY, 19, 11, SN_SPEED_FAST
	waitmovement 0
	removeobject LOCALID_SANDGEM_BARRY
	setflag FLAG_HIDE_SANDGEM_BARRY
	setmet CHAR_SINNOH_RIVAL
	setvar VAR_SINNOH_STORY, 10
	releaseall
	end

@ Barry's mom, at home in Twinleaf
PW_EventScript_SinnohBarrysMom::
	lock
	faceplayer
	specialvar VAR_RESULT, PW_VisitorSinnohChapter
	goto_if_eq VAR_RESULT, 1, PW_EventScript_SinnohBarrysMomParcel
	goto_if_eq VAR_RESULT, 2, PW_EventScript_SinnohBarrysMomWait
	msgbox PW_Text_SinnohBarrysMom, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohBarrysMomWait:
	msgbox PW_Text_SinnohBarrysMomWait, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohBarrysMomParcel:
	msgbox PW_Text_SinnohBarrysMomParcel, MSGBOX_DEFAULT
	giveitem ITEM_PARCEL
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setvar VAR_SINNOH_STORY, 12
	clearflag FLAG_HIDE_JUBILIFE_DAWN
	msgbox PW_Text_SinnohBarrysMomWait, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Jubilife's Pokétch president: they already wear one (Rowan's)
PW_EventScript_SinnohPresident::
	applymovement LOCALID_JUBILIFE_PRESIDENT, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_JUBILIFE_PRESIDENT, JubilifeCity_Movement_PresidentWalks
	waitmovement 0
	applymovement LOCALID_JUBILIFE_PRESIDENT, Common_Movement_FaceRight
	applymovement LOCALID_PLAYER, Common_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Text_SinnohPresident, MSGBOX_DEFAULT
	closemessage
	setvar VAR_SINNOH_STORY, 16
	releaseall
	end

@ Canalave: Barry waits for them on the way to the Gym, unless they've been
PW_EventScript_SinnohPastByron::
	setvar VAR_RESULT, FALSE
	goto_if_unset FLAG_SINNOH_BADGE06_GET, Common_EventScript_NopReturn
	setvar VAR_RESULT, TRUE
	return

@ The Pokémon League's guards: closed to a visitor until Sinnoh's story is through, then all eight Badges
PW_EventScript_SinnohLeagueGuard::
	specialvar VAR_RESULT, PW_VisitorSinnohChapter
	goto_if_ge VAR_RESULT, 16, PokemonLeague_NorthPokemonCenter_1F_EventScript_PwAskBadges
	playse SE_FAILURE
	msgbox PW_Text_SinnohLeagueClosed, MSGBOX_DEFAULT
	closemessage
	releaseall
	end
PW_EventScript_SinnohCheckBadges::
	specialvar VAR_RESULT, PW_HasAllSinnohBadges
	goto_if_eq VAR_RESULT, TRUE, Common_EventScript_NopReturn
	setvar VAR_RESULT, 2
	return

@ The house next to Barry's: another Trainer's mom
PW_EventScript_SinnohHost::
	lock
	faceplayer
	goto_if_unset FLAG_SN_GAME_CLEAR, PW_EventScript_SinnohHostRest
	goto_if_set FLAG_SN_MOM_POSTGAME, PW_EventScript_SinnohHostRest
	setflag FLAG_SN_MOM_POSTGAME
	msgbox PW_Text_SinnohHostShip, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohHostRest:
	msgbox PW_Text_SinnohHost, MSGBOX_DEFAULT
	closemessage
	call Common_EventScript_OutOfCenterPartyHeal
	msgbox PW_Text_SinnohHostBye, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Talking to Rowan while the story is under way
PW_EventScript_SinnohRowanTalk::
	specialvar VAR_RESULT, PW_VisitorSinnohChapter
	goto_if_eq VAR_RESULT, 0, PW_EventScript_SinnohRowanErrand
	call PW_EventScript_SinnohPoketch
	specialvar VAR_RESULT, PW_VisitorSinnohChapter
	goto_if_eq VAR_RESULT, 1, PW_EventScript_SinnohTalk1
	goto_if_eq VAR_RESULT, 2, PW_EventScript_SinnohTalk2
	goto_if_eq VAR_RESULT, 3, PW_EventScript_SinnohTalk3
	goto_if_eq VAR_RESULT, 4, PW_EventScript_SinnohTalk4
	goto_if_eq VAR_RESULT, 5, PW_EventScript_SinnohTalk5
	goto_if_eq VAR_RESULT, 6, PW_EventScript_SinnohTalk6
	goto_if_eq VAR_RESULT, 7, PW_EventScript_SinnohTalk7
	goto_if_eq VAR_RESULT, 8, PW_EventScript_SinnohTalk8
	goto_if_eq VAR_RESULT, 9, PW_EventScript_SinnohTalk9
	goto_if_eq VAR_RESULT, 10, PW_EventScript_SinnohTalk10
	goto_if_eq VAR_RESULT, 11, PW_EventScript_SinnohTalk11
	goto_if_eq VAR_RESULT, 12, PW_EventScript_SinnohTalk12
	goto_if_eq VAR_RESULT, 13, PW_EventScript_SinnohTalk13
	goto_if_eq VAR_RESULT, 14, PW_EventScript_SinnohTalk14
	goto_if_eq VAR_RESULT, 15, PW_EventScript_SinnohTalk15
	closemessage
	goto SandgemLab_EventScript_RowanPw
PW_EventScript_SinnohRowanErrand:
	call PW_EventScript_SinnohErrand
	release
	end
PW_EventScript_SinnohTalk1:
	msgbox PW_Text_SinnohHint1, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk2:
	msgbox PW_Text_SinnohHint2, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk3:
	msgbox PW_Text_SinnohHint3, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk4:
	msgbox PW_Text_SinnohTalkJubilife, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk5:
	msgbox PW_Text_SinnohHint5, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk6:
	msgbox PW_Text_SinnohHint6, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk7:
	msgbox PW_Text_SinnohHint7, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk8:
	msgbox PW_Text_SinnohHint8, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk9:
	msgbox PW_Text_SinnohHint9, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk10:
	msgbox PW_Text_SinnohHint10, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk11:
	msgbox PW_Text_SinnohHint11, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk12:
	msgbox PW_Text_SinnohTalkLibrary, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk13:
	msgbox PW_Text_SinnohTalkLakes, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk14:
	msgbox PW_Text_SinnohHint14, MSGBOX_DEFAULT
	closemessage
	release
	end
PW_EventScript_SinnohTalk15:
	msgbox PW_Text_SinnohHint15, MSGBOX_DEFAULT
	closemessage
	release
	end

@ Rowan calls as each chapter opens (src/pw_visitor.c PW_TryVisitorCall)
PW_EventScript_SinnohCall4::
	lockall
	pokenavcall PW_Text_SinnohHint4
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall5::
	lockall
	pokenavcall PW_Text_SinnohHint5
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall6::
	lockall
	pokenavcall PW_Text_SinnohHint6
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall7::
	lockall
	pokenavcall PW_Text_SinnohHint7
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall8::
	lockall
	pokenavcall PW_Text_SinnohHint8
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall9::
	lockall
	pokenavcall PW_Text_SinnohHint9
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall10::
	lockall
	pokenavcall PW_Text_SinnohHint10
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall11::
	lockall
	pokenavcall PW_Text_SinnohHint11
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall12::
	lockall
	pokenavcall PW_Text_SinnohHint12
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall13::
	lockall
	pokenavcall PW_Text_SinnohHint13
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall14::
	lockall
	pokenavcall PW_Text_SinnohHint14
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall15::
	lockall
	pokenavcall PW_Text_SinnohHint15
	waitmessage
	closemessage
	releaseall
	end
PW_EventScript_SinnohCall16::
	lockall
	pokenavcall PW_Text_SinnohHint16
	waitmessage
	closemessage
	releaseall
	end

PW_Text_SinnohWelcome:
	.string "Rowan: So. You are {PLAYER}.\p"
	.string "I was told that a\n"
	.string "{STR_VAR_2} had arrived. I\l"
	.string "came to see for myself.\p"
	.string "I am Rowan. I study the evolution\n"
	.string "of POKéMON.\p"
	.string "My lab is in {STR_VAR_1}. Anyone\n"
	.string "who means to know Sinnoh should\l"
	.string "begin there.\p"
	.string "Will you come with me?$"

PW_Text_SinnohWelcomeYes:
	.string "Rowan: Good. Then let us not waste\n"
	.string "time.$"

PW_Text_SinnohWelcomeNo:
	.string "Rowan: Hm. You would rather see\n"
	.string "Sinnoh with your own eyes first. I\l"
	.string "approve.\p"
	.string "I will mark {STR_VAR_1} on your\n"
	.string "map. Fly there when you are ready.$"

PW_Text_SinnohPoketch:
	.string "Rowan: One more thing. Give me your\n"
	.string "wrist.$"

PW_Text_SinnohGotPoketch:
	.string "{PLAYER} received the POKéTCH!$"

PW_Text_SinnohPoketchHow:
	.string "Rowan: A POKéTCH. The POKéTCH\n"
	.string "COMPANY in Jubilife City makes\l"
	.string "them.\p"
	.string "It holds a map of Sinnoh, and my\n"
	.string "number is in it. When I call,\l"
	.string "answer.$"

PW_Text_SinnohGreetAgain:
	.string "Rowan: You came. Good. This is my\n"
	.string "lab. Mind the papers.$"

PW_Text_SinnohGreetNew:
	.string "Rowan: Hm? You are not from\n"
	.string "Twinleaf Town, nor from Sandgem...\p"
	.string "{PLAYER}. Yes, I have heard that\n"
	.string "name.\p"
	.string "I am Rowan. I study the evolution\n"
	.string "of POKéMON.$"

PW_Text_SinnohOffer:
	.string "Rowan: A {STR_VAR_3} from\n"
	.string "{STR_VAR_2}. Then I need\l"
	.string "not explain what a POKéMON is.\p"
	.string "But the POKéMON of Sinnoh are\n"
	.string "strangers to you, and you to them.\p"
	.string "These three were raised here.\n"
	.string "Choose one, and let it introduce\l"
	.string "you to this region.$"

PW_Text_SinnohFarewell:
	.string "Rowan: Hm. It has taken to you at\n"
	.string "once. That cannot be taught.$"

PW_Text_SinnohDexNew:
	.string "Rowan: You carry no POKéDEX? At\n"
	.string "your level? Then take this. Record\l"
	.string "every POKéMON you meet in Sinnoh.$"

PW_Text_SinnohGotDex:
	.string "{PLAYER} obtained the POKéDEX!$"

PW_Text_SinnohDexHas:
	.string "Rowan: I see you carry a POKéDEX.\n"
	.string "Keep it open while you are in\l"
	.string "Sinnoh. I want to know what you see\l"
	.string "here.$"

PW_Text_SinnohAssistant:
	.string "{STR_VAR_1}: Um, hello! I'm\n"
	.string "{STR_VAR_1}. I help the\l"
	.string "professor with his research.\p"
	.string "I've never met anyone from so far\n"
	.string "away! If you need anything in\l"
	.string "Sinnoh, just ask me, OK?\p"
	.string "I'm heading up to Jubilife City\n"
	.string "soon. Maybe I'll see you there!$"

PW_Text_SinnohErrand:
	.string "Rowan: {PLAYER}, I have a favor to\n"
	.string "ask.\p"
	.string "I gave a POKéMON to a boy from\n"
	.string "Twinleaf Town, {RIVAL}. He ran off\l"
	.string "before I had finished speaking.\p"
	.string "His mother has a parcel for him,\n"
	.string "and none of us can keep up with\l"
	.string "him. Perhaps you can.\p"
	.string "Twinleaf Town is to the west, past\n"
	.string "Route 201. See his mother first.$"

PW_Text_SinnohBarryThud:
	.string "THUD!$"

PW_Text_SinnohBarryIntro:
	.string "???: What was that about?! Hey!\n"
	.string "Watch where you're standing!\p"
	.string "...Huh? I've never seen you around\n"
	.string "here. And I know everybody!\p"
	.string "I'm {RIVAL}! From Twinleaf Town!\n"
	.string "Remember it, because I'm going to\l"
	.string "be the greatest Trainer ever!\p"
	.string "And you're... {PLAYER}? From where?!$"

PW_Text_SinnohBarryTitle:
	.string "{RIVAL}: You're a {STR_VAR_3} from\n"
	.string "{STR_VAR_2}?! No way!\p"
	.string "OK! It's decided! From now on,\n"
	.string "you're my rival!$"

PW_Text_SinnohBarryLeaves:
	.string "{RIVAL}: I'm off to the Trainers'\n"
	.string "School in Jubilife City! I'm going\l"
	.string "to learn everything there is!\p"
	.string "...Huh? Something for me? Tell me\n"
	.string "later! If you're slow, I'm fining\l"
	.string "you ten million!$"

PW_Text_SinnohBarrysMomParcel:
	.string "{RIVAL}'s mom: Yes? Oh, Prof. Rowan\n"
	.string "sent you? You've come such a long\l"
	.string "way!\p"
	.string "I'm {RIVAL}'s mother. You've\n"
	.string "already met him, haven't you? ...I\l"
	.string "can tell by your face.\p"
	.string "He bolted before I could give him\n"
	.string "this. Would you take it to him?$"

PW_Text_SinnohBarrysMomWait:
	.string "{RIVAL}'s mom: Knowing my boy, he\n"
	.string "went straight to Jubilife City.\l"
	.string "It's north of Sandgem Town, along\l"
	.string "Route 202.\p"
	.string "Thank you, {PLAYER}. And if he fines\n"
	.string "you, don't pay it!$"

PW_Text_SinnohBarrysMom:
	.string "{RIVAL}'s mom: Oh, {PLAYER}! Is my\n"
	.string "{RIVAL} behaving himself?\p"
	.string "He talks about you whenever he\n"
	.string "calls. All three seconds of it!\p"
	.string "He just can't sit still, that boy.\n"
	.string "I wonder who he takes after?$"

PW_Text_SinnohPresident:
	.string "Hello there! I'm the president of\n"
	.string "the POKéTCH COMPANY.\p"
	.string "I was about to invite you to our\n"
	.string "campaign, but look at that! You're\l"
	.string "wearing a POKéTCH already!\p"
	.string "So you're the visitor Prof. Rowan\n"
	.string "ordered one for. It suits you!\p"
	.string "If you're looking for that boy who\n"
	.string "ran by, he went east, toward Route\l"
	.string "203.$"

PW_Text_SinnohLeagueClosed:
	.string "I'm sorry, but the POKéMON LEAGUE\n"
	.string "isn't taking challengers.\p"
	.string "Team Galactic is causing trouble\n"
	.string "all over Sinnoh, and the ELITE FOUR\l"
	.string "and the CHAMPION are looking into\l"
	.string "it.\p"
	.string "Please come back once things have\n"
	.string "settled down.$"

PW_Text_SinnohHost:
	.string "Hello, dear! You're the Trainer\n"
	.string "from far away, aren't you?\l"
	.string "{RIVAL}'s mother told me about you.\p"
	.string "My own child is off on a journey,\n"
	.string "so there's a bed free. Rest here\l"
	.string "for a while.$"

PW_Text_SinnohHostBye:
	.string "There! You and your POKéMON look\n"
	.string "much better.\p"
	.string "Whenever you're near Twinleaf Town,\n"
	.string "you're welcome here.$"

PW_Text_SinnohHostShip:
	.string "Oh, {PLAYER}! {RIVAL} came looking\n"
	.string "for you a little while ago.\p"
	.string "He was shouting about you needing\n"
	.string "to get on a ship at Snowpoint City.\p"
	.string "He was gone before I could ask him\n"
	.string "anything. You know how he is!$"

PW_Text_SinnohTalkJubilife:
	.string "Rowan: I must leave for Jubilife\n"
	.string "City. Someone there insists on\l"
	.string "discussing my research.\p"
	.string "My assistant is by the north gate\n"
	.string "already. Join us, if you can.$"

PW_Text_SinnohTalkLibrary:
	.string "Rowan: I am on my way to the\n"
	.string "library in Canalave City. I have a\l"
	.string "request for you, {RIVAL} and my\l"
	.string "assistant.\p"
	.string "First, earn Byron's Badge at the\n"
	.string "Gym there. {RIVAL} will be waiting\l"
	.string "for you outside.$"

PW_Text_SinnohTalkLakes:
	.string "Rowan: The explosion was at Lake\n"
	.string "Valor. Go there first.\p"
	.string "My assistant and I are leaving for\n"
	.string "Lake Verity. {RIVAL} is at Lake\l"
	.string "Acuity, near Snowpoint City.$"

PW_Text_SinnohHint1:
	.string "Rowan: {RIVAL}'s mother is\n"
	.string "waiting in Twinleaf Town, west\l"
	.string "of here past Route 201.$"

PW_Text_SinnohHint2:
	.string "Rowan: {RIVAL} went to the\n"
	.string "Trainers' School in Jubilife\l"
	.string "City. Follow Route 202 north. My\l"
	.string "assistant is there, too.$"

PW_Text_SinnohHint3:
	.string "Rowan: {RIVAL} left Jubilife\n"
	.string "City to the east, for Route 203.\l"
	.string "He does not wait for anyone.$"

PW_Text_SinnohHint4:
	.string "Rowan: {PLAYER}. This is Rowan. I\n"
	.string "am in Jubilife City, by the\l"
	.string "north gate.\p"
	.string "Some oddly dressed people want\n"
	.string "my research. They will not take\l"
	.string "no for an answer.\p"
	.string "My assistant is with me. Come,\n"
	.string "if you can.$"

PW_Text_SinnohHint5:
	.string "Rowan: {PLAYER}, those people\n"
	.string "call themselves Team Galactic.\p"
	.string "They have been seen at the\n"
	.string "Valley Windworks, by Floaroma\l"
	.string "Town. Find out what they want\l"
	.string "there.$"

PW_Text_SinnohHint6:
	.string "Rowan: You cleared the\n"
	.string "Windworks? Well done. Go on to\l"
	.string "Eterna City next.\p"
	.string "The way there is through Eterna\n"
	.string "Forest. It is easy to get lost\l"
	.string "in, so help anyone you meet.$"

PW_Text_SinnohHint7:
	.string "Rowan: Eterna City has a statue\n"
	.string "of an ancient POKéMON. See it\l"
	.string "for yourself.\p"
	.string "{RIVAL} is waiting for you on\n"
	.string "the west side of town.$"

PW_Text_SinnohHint8:
	.string "Rowan: Team Galactic has a\n"
	.string "building in Eterna City. The\l"
	.string "Cycle Shop's owner went in and\l"
	.string "never came out.\p"
	.string "Small trees block the way. You\n"
	.string "will need the move Cut, and\l"
	.string "Gardenia's Badge.$"

PW_Text_SinnohHint9:
	.string "Rowan: Team Galactic is guarding\n"
	.string "a warehouse in Veilstone City.\p"
	.string "My assistant is there and needs\n"
	.string "your help. See to it once you\l"
	.string "have Maylene's Badge.$"

PW_Text_SinnohHint10:
	.string "Rowan: {RIVAL} is in Pastoria\n"
	.string "City. He says he is Crasher\l"
	.string "Wake's student now.\p"
	.string "Once you have Wake's Badge, look\n"
	.string "around town. Someone from Team\l"
	.string "Galactic was seen by the Great\l"
	.string "Marsh.$"

PW_Text_SinnohHint11:
	.string "Rowan: Cynthia told me about the\n"
	.string "SecretPotion. Give it to the\l"
	.string "Psyduck on Route 210.\p"
	.string "Then go on to Celestic Town. Its\n"
	.string "elder should be asked about\l"
	.string "Sinnoh's legends.$"

PW_Text_SinnohHint12:
	.string "Rowan: {PLAYER}, I have a request\n"
	.string "for you, {RIVAL} and my\l"
	.string "assistant.\p"
	.string "Come to the library in Canalave\n"
	.string "City. First, earn Byron's Badge\l"
	.string "at the Gym there.\p"
	.string "{RIVAL} will be waiting outside.$"

PW_Text_SinnohHint13:
	.string "Rowan: That explosion was at\n"
	.string "Lake Valor. Go there first. I am\l"
	.string "going to Lake Verity.\p"
	.string "{RIVAL} is at Lake Acuity. You\n"
	.string "need Candice's Badge to climb up\l"
	.string "there.$"

PW_Text_SinnohHint14:
	.string "Rowan: They took all three\n"
	.string "POKéMON of the lakes to their\l"
	.string "headquarters in Veilstone City.\p"
	.string "You have their key now. Go, and\n"
	.string "be careful.$"

PW_Text_SinnohHint15:
	.string "Rowan: Cyrus is headed for the\n"
	.string "top of Mt. Coronet, to Spear\l"
	.string "Pillar.\p"
	.string "If he succeeds, there may be no\n"
	.string "Sinnoh left to study. Stop him,\l"
	.string "{PLAYER}.$"

PW_Text_SinnohHint16:
	.string "Rowan: {PLAYER}. It is over.\n"
	.string "Sinnoh is safe, and that is your\l"
	.string "doing.\p"
	.string "I have lived sixty long years,\n"
	.string "and I am still amazed by\l"
	.string "Trainers.\p"
	.string "The POKéMON LEAGUE is open\n"
	.string "again. With all eight Sinnoh\l"
	.string "Badges, you may challenge it.$"

