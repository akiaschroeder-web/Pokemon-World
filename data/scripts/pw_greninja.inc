@ Pokémon World: Kagero's Greninja challenge (Ever Grande City, by the League's door; placed by
@ tools/pokemon_world/story_world.py, his party there too). Carry a single Greninja and nothing else, beat his six
@ Lv 50 Greninja in a row, and he awakens its bond: it becomes Greninja with Battle Bond (PW_GreninjaBattleBond,
@ src/pw_forms.c). He'll do it again for another Greninja.

PW_Greninja_EventScript_Kagero::
	lock
	faceplayer
	getpartysize
	goto_if_ne VAR_RESULT, 1, PW_Greninja_EventScript_NotAlone
	checkspecies SPECIES_GRENINJA_BATTLE_BOND
	goto_if_eq VAR_RESULT, TRUE, PW_Greninja_EventScript_Bonded
	checkspecies SPECIES_GRENINJA_ASH
	goto_if_eq VAR_RESULT, TRUE, PW_Greninja_EventScript_Bonded
	checkspecies SPECIES_GRENINJA
	goto_if_eq VAR_RESULT, FALSE, PW_Greninja_EventScript_NotAlone
	msgbox PW_Greninja_Text_Challenge, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Greninja_EventScript_Declined
	msgbox PW_Greninja_Text_Begin, MSGBOX_DEFAULT
	closemessage
	cleartrainerflag TRAINER_PW_GRENINJA_MASTER
	trainerbattle_no_intro TRAINER_PW_GRENINJA_MASTER, PW_Greninja_Text_Defeat
	msgbox PW_Greninja_Text_Won, MSGBOX_DEFAULT
	closemessage
	callnative PW_GreninjaBattleBond
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Greninja_Text_Bonded, MSGBOX_DEFAULT
	waitfanfare
	msgbox PW_Greninja_Text_After, MSGBOX_DEFAULT
	release
	end

PW_Greninja_EventScript_NotAlone::
	msgbox PW_Greninja_Text_NotAlone, MSGBOX_DEFAULT
	release
	end

PW_Greninja_EventScript_Bonded::
	msgbox PW_Greninja_Text_AlreadyBonded, MSGBOX_DEFAULT
	release
	end

PW_Greninja_EventScript_Declined::
	msgbox PW_Greninja_Text_Declined, MSGBOX_DEFAULT
	release
	end

PW_Greninja_Text_NotAlone:
	.string "Kagero: …You carry many Pokémon.\p"
	.string "The bond I seek is between one trainer\n"
	.string "and one Greninja. Nothing else.\p"
	.string "Come back with a single Greninja\n"
	.string "and only a Greninja.$"

PW_Greninja_Text_Challenge:
	.string "Kagero: A lone Greninja… and you\n"
	.string "carry nothing else.\p"
	.string "Then you understand. I have trained\n"
	.string "six Greninja of my own.\p"
	.string "Face all six, one after another, with\n"
	.string "only yours. Will you take my challenge?$"

PW_Greninja_Text_Begin:
	.string "Kagero: Show me how far your bond\n"
	.string "reaches!$"

PW_Greninja_Text_Defeat:
	.string "All six… fallen to one.$"

PW_Greninja_Text_Won:
	.string "Kagero: Your Greninja fought as if it\n"
	.string "knew your thoughts before you did.\p"
	.string "I acknowledge you both.\p"
	.string "Let me draw out the power that\n"
	.string "sleeps in that bond…$"

PW_Greninja_Text_Bonded:
	.string "{PLAYER}'s Greninja's ability\n"
	.string "became Battle Bond!$"

PW_Greninja_Text_After:
	.string "Kagero: When it defeats a foe in\n"
	.string "battle, your bond will show itself.\p"
	.string "Should you raise another Greninja,\n"
	.string "bring it to me alone.$"

PW_Greninja_Text_AlreadyBonded:
	.string "Kagero: Your Greninja already shares\n"
	.string "your bond. I have nothing left to\l"
	.string "teach it.$"

PW_Greninja_Text_Declined:
	.string "Kagero: The challenge will wait.\n"
	.string "So will I.$"
