Route213_FootstepHouse_MapScripts::
	.byte 0

Route213_FootstepHouse_Text_PtNpc1:
	.string "Dr. Footstep: Do you want to check the\n"
	.string "feelings of your POKéMON again?\p"
	.string "Then, let your POKéMON walk in front of\n"
	.string "me, right here.\p"
	.string "From its footprints, I will determine\n"
	.string "how it feels about you.$"

@ Pokémon World: Dr. Footstep reads the lead Pokémon's friendship and, as in Gen IV, gives the
@ Footprint Ribbon to one that is as friendly as can be (SinnohFootstepCheck, ribbons_gen4.c).
Route213_FootstepHouse_EventScript_PtNpc1::
	lock
	faceplayer
	msgbox Route213_FootstepHouse_Text_PtNpc1, MSGBOX_DEFAULT
	special SinnohFootstepCheck
	switch VAR_RESULT
	case 0, Route213_FootstepHouse_EventScript_Egg
	case 1, Route213_FootstepHouse_EventScript_Low
	case 2, Route213_FootstepHouse_EventScript_Some
	case 3, Route213_FootstepHouse_EventScript_Good
	case 4, Route213_FootstepHouse_EventScript_High
	case 5, Route213_FootstepHouse_EventScript_GiveRibbon
	msgbox Route213_FootstepHouse_Text_HasRibbon, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_Egg::
	msgbox Route213_FootstepHouse_Text_Egg, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_Low::
	msgbox Route213_FootstepHouse_Text_Low, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_Some::
	msgbox Route213_FootstepHouse_Text_Some, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_Good::
	msgbox Route213_FootstepHouse_Text_Good, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_High::
	msgbox Route213_FootstepHouse_Text_High, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_EventScript_GiveRibbon::
	msgbox Route213_FootstepHouse_Text_Max, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message Route213_FootstepHouse_Text_GotRibbon
	waitfanfare
	waitmessage
	msgbox Route213_FootstepHouse_Text_AfterRibbon, MSGBOX_DEFAULT
	release
	end

Route213_FootstepHouse_Text_Egg:
	.string "Hmm… An EGG leaves no footprints.\n"
	.string "Come back once it has hatched.$"

Route213_FootstepHouse_Text_Low:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "It doesn’t seem to know you very well\n"
	.string "yet. Spend more time together.$"

Route213_FootstepHouse_Text_Some:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "It’s starting to warm up to you.\n"
	.string "It’s getting used to you.$"

Route213_FootstepHouse_Text_Good:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "It’s quite fond of you. Those are\n"
	.string "happy steps.$"

Route213_FootstepHouse_Text_High:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "It’s very friendly toward you.\n"
	.string "Just a little more!$"

Route213_FootstepHouse_Text_Max:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "Remarkable! It couldn’t be any fonder\n"
	.string "of you!\p"
	.string "I want you to have this, as proof of\n"
	.string "the bond in those footprints.$"

Route213_FootstepHouse_Text_GotRibbon:
	.string "{STR_VAR_1} received the\n"
	.string "{STR_VAR_2}!$"

Route213_FootstepHouse_Text_AfterRibbon:
	.string "Treat {STR_VAR_1} well. Footprints\n"
	.string "never lie!$"

Route213_FootstepHouse_Text_HasRibbon:
	.string "Hmm… {STR_VAR_1}’s footprints…\p"
	.string "It adores you as much as ever!\n"
	.string "It already wears the {STR_VAR_2}.$"
