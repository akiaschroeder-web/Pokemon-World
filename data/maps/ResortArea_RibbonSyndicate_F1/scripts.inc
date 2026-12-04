ResortArea_RibbonSyndicate_F1_MapScripts::
	.byte 0

ResortArea_RibbonSyndicate_F1_Text_PtNpc1_0:
	.string "Welcome! We’ve looked forward to\n"
	.string "seeing you, {PLAYER}.\p"
	.string "I do hope you will enjoy the luxurious\n"
	.string "atmosphere and services that only\p"
	.string "we can provide.$"

ResortArea_RibbonSyndicate_F1_EventScript_PtNpc1::
	lock
	faceplayer
	msgbox ResortArea_RibbonSyndicate_F1_Text_PtNpc1_0, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_Text_PtNpc2_0:
	.string "Just being in here is a sign of status,\n"
	.string "just so you know.$"

@ Pokémon World: as in Gen IV, the Ribbon Syndicate sells the Gorgeous, Royal and Gorgeous Royal
@ Ribbons for the lead Pokémon (SinnohRibbonSyndicateSell, ribbons_gen4.c).
ResortArea_RibbonSyndicate_F1_EventScript_PtNpc2::
	lock
	faceplayer
	msgbox ResortArea_RibbonSyndicate_F1_Text_PtNpc2_0, MSGBOX_DEFAULT
	showmoneybox 0, 0
	message ResortArea_RibbonSyndicate_F1_Text_SellAsk
	waitmessage
	dynmultichoice 15, 0, FALSE, 4, 0, DYN_MULTICHOICE_CB_NONE, ResortArea_RibbonSyndicate_F1_Text_Gorgeous, ResortArea_RibbonSyndicate_F1_Text_Royal, ResortArea_RibbonSyndicate_F1_Text_GorgeousRoyal, ResortArea_RibbonSyndicate_F1_Text_NoThanks
	goto_if_ge VAR_RESULT, 3, ResortArea_RibbonSyndicate_F1_EventScript_SellNo
	copyvar VAR_0x8004, VAR_RESULT
	special SinnohRibbonSyndicateSell
	switch VAR_RESULT
	case 1, ResortArea_RibbonSyndicate_F1_EventScript_SellHas
	case 2, ResortArea_RibbonSyndicate_F1_EventScript_SellNoMoney
	case 3, ResortArea_RibbonSyndicate_F1_EventScript_SellEgg
	updatemoneybox
	playse SE_SHOP
	msgbox ResortArea_RibbonSyndicate_F1_Text_SellThanks, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message ResortArea_RibbonSyndicate_F1_Text_SellGot
	waitfanfare
	waitmessage
	hidemoneybox
	release
	end

ResortArea_RibbonSyndicate_F1_EventScript_SellNo::
	hidemoneybox
	msgbox ResortArea_RibbonSyndicate_F1_Text_SellNo, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_EventScript_SellHas::
	hidemoneybox
	msgbox ResortArea_RibbonSyndicate_F1_Text_SellHas, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_EventScript_SellNoMoney::
	hidemoneybox
	msgbox ResortArea_RibbonSyndicate_F1_Text_SellNoMoney, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_EventScript_SellEgg::
	hidemoneybox
	msgbox ResortArea_RibbonSyndicate_F1_Text_SellEgg, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_Text_SellAsk:
	.string "Would you like a ribbon worthy of\n"
	.string "our members for your lead POKéMON?$"

ResortArea_RibbonSyndicate_F1_Text_Gorgeous:
	.string "GORGEOUS ¥10,000$"

ResortArea_RibbonSyndicate_F1_Text_Royal:
	.string "ROYAL ¥100,000$"

ResortArea_RibbonSyndicate_F1_Text_GorgeousRoyal:
	.string "G. ROYAL ¥999,999$"

ResortArea_RibbonSyndicate_F1_Text_NoThanks:
	.string "NO THANKS$"

ResortArea_RibbonSyndicate_F1_Text_SellThanks:
	.string "Thank you very much. Here is your\n"
	.string "{STR_VAR_2}.$"

ResortArea_RibbonSyndicate_F1_Text_SellGot:
	.string "{STR_VAR_1} received the\n"
	.string "{STR_VAR_2}!$"

ResortArea_RibbonSyndicate_F1_Text_SellNo:
	.string "Very well. Do come again.$"

ResortArea_RibbonSyndicate_F1_Text_SellHas:
	.string "Oh, but {STR_VAR_1} already has the\n"
	.string "{STR_VAR_2}.$"

ResortArea_RibbonSyndicate_F1_Text_SellNoMoney:
	.string "I’m terribly sorry, but you don’t\n"
	.string "have enough money.$"

ResortArea_RibbonSyndicate_F1_Text_SellEgg:
	.string "Oh, an EGG? Ribbons are for\n"
	.string "POKéMON, I’m afraid.$"

ResortArea_RibbonSyndicate_F1_Text_PtNpc3:
	.string "I wish men would pay more attention to\n"
	.string "the way they dress themselves...$"

ResortArea_RibbonSyndicate_F1_EventScript_PtNpc3::
	msgbox ResortArea_RibbonSyndicate_F1_Text_PtNpc3, MSGBOX_NPC
	end

ResortArea_RibbonSyndicate_F1_Text_PtNpc4_0:
	.string "SKITTY: Skiii!$"

ResortArea_RibbonSyndicate_F1_EventScript_PtNpc4::
	lock
	faceplayer
	playmoncry SPECIES_SKITTY, CRY_MODE_NORMAL
	msgbox ResortArea_RibbonSyndicate_F1_Text_PtNpc4_0, MSGBOX_DEFAULT
	release
	end

ResortArea_RibbonSyndicate_F1_Text_PtNpc5_0:
	.string "PSYDUCK: Gyaugyau!$"

ResortArea_RibbonSyndicate_F1_EventScript_PtNpc5::
	lock
	faceplayer
	playmoncry SPECIES_PSYDUCK, CRY_MODE_NORMAL
	msgbox ResortArea_RibbonSyndicate_F1_Text_PtNpc5_0, MSGBOX_DEFAULT
	release
	end
