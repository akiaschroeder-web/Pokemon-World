SunyshoreCity_House2_MapScripts::
	.byte 0

SunyshoreCity_House2_Text_PtNpc1:
	.string "Julia: Please tell me another story\n"
	.string "tomorrow.$"

@ Pokémon World: as in Gen IV, Julia gives the lead Pokémon the ribbon of the day of the week
@ (Monday's Alert Ribbon to Sunday's Smile Ribbon; SinnohJuliaRibbon, ribbons_gen4.c).
SunyshoreCity_House2_EventScript_PtNpc1::
	lock
	faceplayer
	special SinnohJuliaRibbon
	goto_if_eq VAR_RESULT, 2, SunyshoreCity_House2_EventScript_Egg
	goto_if_eq VAR_RESULT, 1, SunyshoreCity_House2_EventScript_HasRibbon
	msgbox SunyshoreCity_House2_Text_Story, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message SunyshoreCity_House2_Text_GotRibbon
	waitfanfare
	waitmessage
	msgbox SunyshoreCity_House2_Text_PtNpc1, MSGBOX_DEFAULT
	release
	end

SunyshoreCity_House2_EventScript_Egg::
	msgbox SunyshoreCity_House2_Text_Egg, MSGBOX_DEFAULT
	release
	end

SunyshoreCity_House2_EventScript_HasRibbon::
	msgbox SunyshoreCity_House2_Text_HasRibbon, MSGBOX_DEFAULT
	release
	end

SunyshoreCity_House2_Text_Story:
	.string "Julia: Oh, a visitor! Will you tell me\n"
	.string "a story about {STR_VAR_1}?\p"
	.string "… … … … … …\p"
	.string "What a wonderful story! Thank you.\p"
	.string "Please, let {STR_VAR_1} have this.\n"
	.string "It’s today’s ribbon.$"

SunyshoreCity_House2_Text_GotRibbon:
	.string "{STR_VAR_1} received the\n"
	.string "{STR_VAR_2}!$"

SunyshoreCity_House2_Text_HasRibbon:
	.string "Julia: {STR_VAR_1} already has the\n"
	.string "{STR_VAR_2}, today’s ribbon.\p"
	.string "Every day of the week has its own\n"
	.string "ribbon. Come back another day!$"

SunyshoreCity_House2_Text_Egg:
	.string "Julia: An EGG? I can’t wait to hear\n"
	.string "stories about it once it hatches!$"
