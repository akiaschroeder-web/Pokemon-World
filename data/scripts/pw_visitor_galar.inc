@ Pokémon World: Galar for a visitor (src/pw_visitor.c). The story plays in order, in chapters
@ (src/data/pw_visitor_galar.h); the Gyms are open in any order.

PW_EventScript_GalarSceneEnd::
	release
	end

PW_EventScript_GalarWelcomeYes::
	msgbox PW_Text_GalarWelcomeYes, MSGBOX_DEFAULT
	setvar VAR_RESULT, 6
	return
PW_EventScript_GalarWelcomeNo::
	msgbox PW_Text_GalarWelcomeNo, MSGBOX_DEFAULT
	setvar VAR_RESULT, 6
	return

@ Magnolia gives the Rotom Phone (at her house, or on arrival if they'd rather look around first)
PW_EventScript_GalarRotomPhone::
	specialvar VAR_RESULT, PW_VisitorNeedsRotomPhone
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_NopReturn
	msgbox PW_Text_GalarPhone, MSGBOX_DEFAULT
	additem ITEM_ROTOM_PHONE
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_GalarGotPhone
	waitmessage
	waitfanfare
	msgbox PW_Text_GalarPhoneHow, MSGBOX_DEFAULT
	return

@ Her house (Route2_1_Swsh_EventScript_VisitorScene, once she's walked over)
PW_EventScript_GalarVisitorHouse::
	specialvar VAR_RESULT, PW_VisitorWasWelcomed
	call_if_eq VAR_RESULT, TRUE, PW_EventScript_GalarGreetAgain
	call_if_eq VAR_RESULT, FALSE, PW_EventScript_GalarGreetNew
	msgbox PW_Text_GalarOffer, MSGBOX_DEFAULT
	closemessage
	call PW_EventScript_VisitorStarter
	msgbox PW_Text_GalarAfterStarter, MSGBOX_DEFAULT
	call_if_unset FLAG_SYS_POKEDEX_GET, PW_EventScript_GalarPokedex
	call PW_EventScript_GalarRotomPhone
	msgbox PW_Text_GalarFarewell, MSGBOX_DEFAULT
	closemessage
	releaseall
	end
PW_EventScript_GalarGreetAgain:
	msgbox PW_Text_GalarGreetAgain, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_GalarGreetNew:
	msgbox PW_Text_GalarGreetNew, MSGBOX_DEFAULT
	setvar VAR_RESULT, 2
	return
PW_EventScript_GalarPokedex:
	msgbox PW_Text_GalarPokedex, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message PW_Text_GalarGotPokedex
	waitmessage
	waitfanfare
	setflag FLAG_SYS_POKEDEX_GET
	special EnableNationalPokedex
	return

@ Wyndon Stadium's desk (Swsh_EventScript_8A46F22): the Champion Cup, for a visitor
PW_EventScript_GalarCupDesk::
	specialvar VAR_RESULT, PW_VisitorGalarCup
	goto_if_eq VAR_RESULT, 1, PW_EventScript_GalarCupClosed
	goto_if_eq VAR_RESULT, 2, PW_EventScript_GalarCupBadges
	return
PW_EventScript_GalarCupClosed:
	msgbox PW_Text_GalarCupClosed, MSGBOX_DEFAULT
	release
	end
PW_EventScript_GalarCupBadges:
	msgbox PW_Text_GalarCupBadges, MSGBOX_DEFAULT
	release
	end

PW_Text_GalarWelcome:
	.string "{STR_VAR_3}: Oh, good, I haven’t\n"
	.string "missed you. You must be {PLAYER}!\p"
	.string "Word travels fast in Galar. A\n"
	.string "{STR_VAR_2}, arriving today! I\l"
	.string "simply had to come and see for\l"
	.string "myself.\p"
	.string "I am Magnolia. I study the Dynamax\n"
	.string "phenomenon, when I’m not drinking\l"
	.string "tea.\p"
	.string "My house is on Route 2, just past\n"
	.string "Wedgehurst. It’s where our Gym\l"
	.string "Challengers set out from.\p"
	.string "Shall we go there together now?$"

PW_Text_GalarWelcomeYes:
	.string "Magnolia: Splendid! I’ll put the\n"
	.string "kettle on as soon as we’re in.$"

PW_Text_GalarWelcomeNo:
	.string "Magnolia: Of course, dear. There’s\n"
	.string "a great deal to see, and no one\l"
	.string "minds which Gym you visit first.\p"
	.string "When you’re ready, take a Flying\n"
	.string "Taxi to Wedgehurst and walk on to\l"
	.string "Route 2. The Corviknight there is\l"
	.string "always up for a trip.$"

PW_Text_GalarPhone:
	.string "Magnolia: Before I forget! You’ll\n"
	.string "want one of these while you’re in\l"
	.string "Galar.$"

PW_Text_GalarGotPhone:
	.string "{PLAYER} received the Rotom Phone\n"
	.string "from Magnolia!$"

PW_Text_GalarPhoneHow:
	.string "Magnolia: My granddaughter Sonia\n"
	.string "put my number in it. I’ll ring you\l"
	.string "if I hear of anything you ought to\l"
	.string "see.$"

PW_Text_GalarGreetAgain:
	.string "Magnolia: Here we are! Do come in,\n"
	.string "and mind the plants.\p"
	.string "Leon is out in the garden with his\n"
	.string "little brother. They can wait\l"
	.string "until we’ve had a proper chat.$"

PW_Text_GalarGreetNew:
	.string "Magnolia: Oh my, a visitor! You\n"
	.string "must be {PLAYER}, the Trainer from\l"
	.string "{STR_VAR_1} I’ve been hearing\l"
	.string "about.\p"
	.string "I am Magnolia. I study the Dynamax\n"
	.string "phenomenon here in Galar.$"

PW_Text_GalarOffer:
	.string "Magnolia: You know your way around\n"
	.string "a battle far better than I do, so\l"
	.string "I won’t bore you with lessons.\p"
	.string "But I do have a few young Galar\n"
	.string "Pokémon here in need of a good\l"
	.string "Trainer. I’d be glad to see one\l"
	.string "leave with you.\p"
	.string "Take whichever you like best.$"

PW_Text_GalarAfterStarter:
	.string "Magnolia: A lovely choice. It’s\n"
	.string "taken to you already!$"

PW_Text_GalarPokedex:
	.string "Magnolia: No Pokédex? Then you\n"
	.string "must have this one. Sonia keeps a\l"
	.string "few spare.$"

PW_Text_GalarGotPokedex:
	.string "{PLAYER} received the Pokédex from\n"
	.string "Magnolia!$"

PW_Text_GalarFarewell:
	.string "Magnolia: Now then. In Galar, Gym\n"
	.string "Challengers need someone to\l"
	.string "endorse them before they may enter\l"
	.string "the Champion Cup.\p"
	.string "Our Champion, Leon, is right\n"
	.string "outside. If you’d like to take\l"
	.string "part, go and introduce yourself!$"

PW_Text_GalarCupClosed:
	.string "Welcome to Wyndon Stadium!\p"
	.string "I’m sorry, but the Champion Cup\n"
	.string "hasn’t been called yet. It’s held\l"
	.string "for this season’s Gym Challengers,\l"
	.string "once the Gym Challenge is over.\p"
	.string "If you came from abroad, Professor\n"
	.string "Magnolia can tell you how to take\l"
	.string "part. She lives on Route 2.$"

PW_Text_GalarCupBadges:
	.string "Welcome to Wyndon Stadium!\p"
	.string "You’re on our list for the\n"
	.string "Champion Cup, but all eight of\l"
	.string "Galar’s Gym Badges are needed to\l"
	.string "enter.\p"
	.string "Please come back when you have\n"
	.string "them!$"

PW_EventScript_GalarCall2::
	lockall
	pokenavcall PW_Text_GalarHint2
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint2:
	.string "Magnolia: I hear Leon endorsed\n"
	.string "you! You’ll want to sign up\l"
	.string "next. The Gym Challenge starts\l"
	.string "at Motostoke Stadium. Hop will\l"
	.string "meet you inside.$"

PW_EventScript_GalarCall3::
	lockall
	pokenavcall PW_Text_GalarHint3
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint3:
	.string "Magnolia: All signed up?\n"
	.string "Challengers stay at the hotel\l"
	.string "in Motostoke. My Sonia is\l"
	.string "there too. Do say hello to\l"
	.string "her.$"

PW_EventScript_GalarCall4::
	lockall
	pokenavcall PW_Text_GalarHint4
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint4:
	.string "Magnolia: The Opening Ceremony\n"
	.string "is about to start! Hop is\l"
	.string "waiting for you outside\l"
	.string "Motostoke Stadium. I’ll be\l"
	.string "watching on the telly.$"

PW_EventScript_GalarCall5::
	lockall
	pokenavcall PW_Text_GalarHint5
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint5:
	.string "Magnolia: What a ceremony! If\n"
	.string "you’re off to Turffield, Route\l"
	.string "4 is the way. Milo is often\l"
	.string "out there with his Wooloo.$"

PW_EventScript_GalarCall6::
	lockall
	pokenavcall PW_Text_GalarHint6
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint6:
	.string "Magnolia: Sonia is in\n"
	.string "Turffield, looking at the old\l"
	.string "geoglyph on the hill. She\l"
	.string "would like your opinion on it.$"

PW_EventScript_GalarCall7::
	lockall
	pokenavcall PW_Text_GalarHint7
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint7:
	.string "Magnolia: Chairman Rose is\n"
	.string "visiting Hulbury today. He was\l"
	.string "asking me about you. You might\l"
	.string "meet him by the harbour.$"

PW_EventScript_GalarCall8::
	lockall
	pokenavcall PW_Text_GalarHint8
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint8:
	.string "Magnolia: Rose tells me he has\n"
	.string "a dinner planned, if you beat\l"
	.string "Nessa in Hulbury. Look for him\l"
	.string "in the restaurant there.$"

PW_EventScript_GalarCall9::
	lockall
	pokenavcall PW_Text_GalarHint9
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint9:
	.string "Magnolia: Kabu of the\n"
	.string "Motostoke Gym trains in Galar\l"
	.string "Mine No. 2, outside Hulbury.\l"
	.string "Hop has gone that way as well.$"

PW_EventScript_GalarCall10::
	lockall
	pokenavcall PW_Text_GalarHint10
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint10:
	.string "Magnolia: Do see Hammerlocke.\n"
	.string "Rose is by the stadium, and\l"
	.string "Sonia is studying the\l"
	.string "tapestries in the old vault.$"

PW_EventScript_GalarCall11::
	lockall
	pokenavcall PW_Text_GalarHint11
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint11:
	.string "Magnolia: If you’re going to\n"
	.string "Stow-on-Side, take Route 6 out\l"
	.string "of Hammerlocke. I hear Team\l"
	.string "Yell is blocking the road.$"

PW_EventScript_GalarCall12::
	lockall
	pokenavcall PW_Text_GalarHint12
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint12:
	.string "Magnolia: Hop has gone quiet\n"
	.string "lately. He’s in Stow-on-Side,\l"
	.string "I believe. Could you look in\l"
	.string "on him, dear?$"

PW_EventScript_GalarCall13::
	lockall
	pokenavcall PW_Text_GalarHint13
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint13:
	.string "Magnolia: Sonia wants to see\n"
	.string "the mural in Stow-on-Side.\l"
	.string "Once you have the Gym Badge\l"
	.string "there, go and see it with her.$"

PW_EventScript_GalarCall14::
	lockall
	pokenavcall PW_Text_GalarHint14
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint14:
	.string "Magnolia: Hop is training on\n"
	.string "Route 7, east of Hammerlocke.\l"
	.string "He sounded much more like\l"
	.string "himself.$"

PW_EventScript_GalarCall15::
	lockall
	pokenavcall PW_Text_GalarHint15
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint15:
	.string "Magnolia: Sonia has reached\n"
	.string "Circhester. Win the Gym Badge\l"
	.string "there and she’ll treat you to\l"
	.string "a meal, she says.$"

PW_EventScript_GalarCall16::
	lockall
	pokenavcall PW_Text_GalarHint16
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint16:
	.string "Magnolia: Team Yell again!\n"
	.string "This time they’re in the way\l"
	.string "on Route 9, on the road to\l"
	.string "Spikemuth.$"

PW_EventScript_GalarCall17::
	lockall
	pokenavcall PW_Text_GalarHint17
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint17:
	.string "Magnolia: Spikemuth has its\n"
	.string "shutters down, I’m told. That\l"
	.string "girl Marnie may know a way in.\l"
	.string "Try Route 9.$"

PW_EventScript_GalarCall18::
	lockall
	pokenavcall PW_Text_GalarHint18
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint18:
	.string "Magnolia: Piers is Spikemuth’s\n"
	.string "Gym Leader. After you beat\l"
	.string "him, look for Leon near the\l"
	.string "Route 9 tunnel, and Hop on\l"
	.string "Route 7.$"

PW_EventScript_GalarCall19::
	lockall
	pokenavcall PW_Text_GalarHint19
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint19:
	.string "Magnolia: Did you see that red\n"
	.string "light? Leon and Sonia are at\l"
	.string "Hammerlocke Stadium. I’m on my\l"
	.string "way there myself.$"

PW_EventScript_GalarCall20::
	lockall
	pokenavcall PW_Text_GalarHint20
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint20:
	.string "Magnolia: Sonia and I are in\n"
	.string "Hammerlocke, working. Come and\l"
	.string "find us once you’ve beaten\l"
	.string "Raihan. It’s important.$"

PW_EventScript_GalarCall21::
	lockall
	pokenavcall PW_Text_GalarHint21
	waitmessage
	closemessage
	releaseall
	end
PW_Text_GalarHint21:
	.string "Magnolia: The Champion Cup is\n"
	.string "starting in Wyndon! With all\l"
	.string "eight Badges, you can enter at\l"
	.string "the stadium. Good luck, dear!$"

