@ Pokémon World: Original Color Magearna, hidden among the toys of N's old playroom in later Unova (the owner's idea):
@ behind the half-pipe, by the toy chest. A static battle at Lv 65; if it isn't caught it's back on the next visit.

PW_Story_EventScript_Magearna::
	lock
	msgbox PW_Magearna_Text_Toy, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_MAGEARNA, Common_Movement_FacePlayer
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox PW_Magearna_Text_Moved, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_MAGEARNA_ORIGINAL, CRY_MODE_ENCOUNTER
	delay 40
	waitmoncry
	setwildbattle SPECIES_MAGEARNA_ORIGINAL, 65
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Magearna_EventScript_Caught
	fadescreenswapbuffers FADE_TO_BLACK
	callnative PW_StaticGone
	removeobject LOCALID_PW_STORY_MAGEARNA
	fadescreenswapbuffers FADE_FROM_BLACK
	msgbox PW_Magearna_Text_Gone, MSGBOX_DEFAULT
	release
	end

PW_Magearna_EventScript_Caught:
	setflag FLAG_PW_MAGEARNA_CAUGHT
	removeobject LOCALID_PW_STORY_MAGEARNA
	release
	end

PW_Magearna_Text_Toy:
	.string "An old clockwork doll stands among\n"
	.string "the toys. Its red and gold paint\l"
	.string "hasn't faded at all.$"

PW_Magearna_Text_Moved:
	.string "Its gears began to turn!$"

PW_Magearna_Text_Gone:
	.string "Magearna slipped away into the castle.\n"
	.string "It may come back to the toys…$"
