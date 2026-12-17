@ Pokémon World: the Pikachu Glamor Case (src/pw_glamor.c): its costumes from the Contest Halls, its caps
@ from a cap collector in each League's lobby (placed by tools/pokemon_world/story_world.py).
@ VAR_RESULT from PW_GlamorContestPrize / PW_GlamorLeagueCap: an outfit (GLAMOR_*, include/pw_glamor.h),
@ or 0xFF nothing to give, 0xFE not yet (Trainer Tower before the Alola festival), 0xFD the Partner Cap
@ waits for Kukui. VAR_0x8004: TRUE if the case comes too. STR_VAR_1: the outfit's (or League's cap's) name.

@ the Contest Hall, after the prize (data/scripts/contest_hall.inc)
PW_Glamor_EventScript_ContestPrize::
	goto_if_eq VAR_CONTEST_TYPE, CONTEST_TYPE_LINK, PW_Glamor_EventScript_Return
	callnative PW_GlamorContestPrize
	goto_if_eq VAR_RESULT, 0xFF, PW_Glamor_EventScript_Return
	lockall
	call_if_eq VAR_0x8005, TRUE, PW_Glamor_EventScript_ContestFirst
	call_if_eq VAR_0x8005, FALSE, PW_Glamor_EventScript_ContestMore
	call PW_Glamor_EventScript_Receive
	call_if_eq VAR_0x8005, TRUE, PW_Glamor_EventScript_ContestCosplayToo
	msgbox PW_Glamor_Text_ContestAfter, MSGBOX_DEFAULT
	releaseall
PW_Glamor_EventScript_Return:
	return

PW_Glamor_EventScript_ContestFirst:
	msgbox PW_Glamor_Text_ContestFirst, MSGBOX_DEFAULT
	return

PW_Glamor_EventScript_ContestMore:
	msgbox PW_Glamor_Text_ContestMore, MSGBOX_DEFAULT
	return

PW_Glamor_EventScript_ContestCosplayToo:
	playfanfare MUS_OBTAIN_ITEM
	message PW_Glamor_Text_PutAwayCosplay
	waitmessage
	waitfanfare
	return

@ the case if it's new, then the outfit into it
PW_Glamor_EventScript_Receive:
	goto_if_eq VAR_0x8004, FALSE, PW_Glamor_EventScript_ReceiveOutfit
	giveitem ITEM_PIKACHU_GLAMOR_CASE
	msgbox PW_Glamor_Text_CaseExplain, MSGBOX_DEFAULT
PW_Glamor_EventScript_ReceiveOutfit:
	playfanfare MUS_OBTAIN_ITEM
	message PW_Glamor_Text_PutAway
	waitmessage
	waitfanfare
	return

@ the cap collector, in each League's lobby
PW_Glamor_EventScript_CapCollector::
	lock
	faceplayer
	callnative PW_GlamorLeagueCap
	goto_if_eq VAR_RESULT, 0xFE, PW_Glamor_EventScript_CapNotYet
	goto_if_eq VAR_RESULT, 0xFD, PW_Glamor_EventScript_CapChampionFirst
	goto_if_eq VAR_RESULT, 0xFF, PW_Glamor_EventScript_CapDone
	goto_if_eq VAR_RESULT, 12, PW_Glamor_EventScript_CapPartner
	msgbox PW_Glamor_Text_CapGive, MSGBOX_DEFAULT
	call PW_Glamor_EventScript_Receive
	msgbox PW_Glamor_Text_CapAfter, MSGBOX_DEFAULT
	release
	end

PW_Glamor_EventScript_CapPartner:
	msgbox PW_Glamor_Text_CapPartner, MSGBOX_DEFAULT
	call PW_Glamor_EventScript_Receive
	msgbox PW_Glamor_Text_CapPartnerAfter, MSGBOX_DEFAULT
	release
	end

PW_Glamor_EventScript_CapDone:
	msgbox PW_Glamor_Text_CapDone, MSGBOX_DEFAULT
	release
	end

PW_Glamor_EventScript_CapNotYet:
	msgbox PW_Glamor_Text_CapNotYet, MSGBOX_DEFAULT
	release
	end

PW_Glamor_EventScript_CapChampionFirst:
	msgbox PW_Glamor_Text_CapChampionFirst, MSGBOX_DEFAULT
	release
	end

PW_Glamor_Text_ContestFirst:
	.string "Oh, and one more prize!\p"
	.string "The Pikachu Fan Club sends the winner\n"
	.string "something to dress a Pikachu in.\p"
	.string "It's the {STR_VAR_1}!$"

PW_Glamor_Text_ContestMore:
	.string "Oh, and the Pikachu Fan Club sends\n"
	.string "the winner another costume!\p"
	.string "It's the {STR_VAR_1}!$"

PW_Glamor_Text_CaseExplain:
	.string "Use the Glamor Case from the Bag\n"
	.string "to dress a Pikachu up, or to take\l"
	.string "its outfit off again.$"

PW_Glamor_Text_PutAway:
	.string "{PLAYER} put the {STR_VAR_1}\n"
	.string "in the Glamor Case.$"

PW_Glamor_Text_PutAwayCosplay:
	.string "The Fan Club's plain Cosplay outfit\n"
	.string "came with it too!$"

PW_Glamor_Text_ContestAfter:
	.string "Win other kinds of contests, and\n"
	.string "the Fan Club will send other costumes!$"

PW_Glamor_Text_CapGive:
	.string "I travel from League to League\n"
	.string "collecting Pikachu-sized caps.\p"
	.string "Each League has its own, you know.\n"
	.string "The one from here is a perfect fit\l"
	.string "for a Pikachu's ears!\p"
	.string "You made it all the way to this\n"
	.string "League, so I'd like you to have it.\p"
	.string "Here's the {STR_VAR_1}!$"

PW_Glamor_Text_CapAfter:
	.string "There's a cap like that at every\n"
	.string "League. Go and find them all!$"

PW_Glamor_Text_CapDone:
	.string "Has your Pikachu tried on the\n"
	.string "{STR_VAR_1} yet?\p"
	.string "There's a cap like that at every\n"
	.string "League. Go and find them all!$"

PW_Glamor_Text_CapNotYet:
	.string "I'm waiting for the Alola League\n"
	.string "to come to this tower.\p"
	.string "It has the cap I'm after, a Pikachu-\n"
	.string "sized one. Come back when it's on!$"

PW_Glamor_Text_CapChampionFirst:
	.string "Alola's League has one more cap,\n"
	.string "the Partner Cap.\p"
	.string "It's for the one who beats the\n"
	.string "Professor up on the roof. Go on!$"

PW_Glamor_Text_CapPartner:
	.string "You beat Professor Kukui!\n"
	.string "Then this cap is yours too.\p"
	.string "It's for a Trainer who never leaves\n"
	.string "their partner's side.\p"
	.string "Here's the {STR_VAR_1}!$"

PW_Glamor_Text_CapPartnerAfter:
	.string "That's every cap Alola has.\n"
	.string "Your Pikachu's going to love it!$"
