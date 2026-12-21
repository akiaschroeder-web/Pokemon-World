@ Pokémon World: the Game Corners' coin press and the Battle Frontier's extra clerk (src/pw_extras.c)
PW_Extras_EventScript_CoinPress::
	lockall
	checkitem ITEM_COIN_CASE
	goto_if_eq VAR_RESULT, FALSE, PW_Extras_EventScript_CoinPressNoCase
	showcoinsbox 1, 1
	message PW_Extras_Text_CoinPress
	waitmessage
	waitbuttonpress
PW_Extras_EventScript_CoinPressAsk:
	message PW_Extras_Text_CoinPressAsk
	waitmessage
	dynmultipush PW_Extras_Text_Coins10, 10
	dynmultipush PW_Extras_Text_Coins100, 100
	dynmultipush PW_Extras_Text_Coins500, 500
	dynmultipush PW_Extras_Text_Coins999, 999
	dynmultipush gText_Exit, 0
	dynmultistack 20, 1, FALSE, 5, FALSE, 10, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, PW_Extras_EventScript_CoinPressBye
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PW_Extras_EventScript_CoinPressBye
	copyvar VAR_0x8004, VAR_RESULT
	callnative PW_CoinPress
	goto_if_eq VAR_RESULT, 1, PW_Extras_EventScript_CoinPressFew
	goto_if_eq VAR_RESULT, 2, PW_Extras_EventScript_CoinPressFull
	updatecoinsbox
	playse SE_VEND
	waitse
	buffernumberstring STR_VAR_1, VAR_0x8004
	msgbox PW_Extras_Text_CoinPressDone, MSGBOX_DEFAULT
	goto PW_Extras_EventScript_CoinPressAsk

PW_Extras_EventScript_CoinPressFew:
	msgbox PW_Extras_Text_CoinPressFew, MSGBOX_DEFAULT
	goto PW_Extras_EventScript_CoinPressAsk

PW_Extras_EventScript_CoinPressFull:
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
PW_Extras_EventScript_CoinPressBye:
	hidecoinsbox
	closemessage
	releaseall
	end

PW_Extras_EventScript_CoinPressNoCase:
	msgbox PW_Extras_Text_CoinPressNoCase, MSGBOX_DEFAULT
	releaseall
	end

PW_Extras_EventScript_BpClerk::
	lock
	faceplayer
	message PW_Extras_Text_BpClerk
	waitmessage
	waitbuttonpress
	special PW_BpClerkShop
	waitstate
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

PW_Extras_Text_Coins10:
	.string "10 Coins$"
PW_Extras_Text_Coins100:
	.string "100 Coins$"
PW_Extras_Text_Coins500:
	.string "500 Coins$"
PW_Extras_Text_Coins999:
	.string "999 Coins$"

PW_Extras_Text_CoinPress:
	.string "It's a coin press! It stamps Game Coins\n"
	.string "into Gimmighoul Coins, one for one.$"

PW_Extras_Text_CoinPressAsk:
	.string "How many Game Coins will you put in?$"

PW_Extras_Text_CoinPressDone:
	.string "Clunk! Out came {STR_VAR_1}\n"
	.string "Gimmighoul Coins.$"

PW_Extras_Text_CoinPressFew:
	.string "You don't have that many Game Coins.$"

PW_Extras_Text_CoinPressNoCase:
	.string "It's a coin press for Game Coins.\n"
	.string "You need a Coin Case to use it.$"

PW_Extras_Text_BpClerk:
	.string "Welcome! I trade rarer things for\n"
	.string "your Battle Points.$"

@ Celio's machine, from when it holds both the Ruby and the Sapphire (One Island Pokémon Center, scene 7):
@ a pseudo trade evolves a Pokémon that would evolve by trading (src/pw_extras.c)
PW_Extras_EventScript_CelioMachine::
	goto_if_set FLAG_PW_CELIO_TRADE_MACHINE, PW_Extras_EventScript_CelioMachineOffer
	msgbox PW_Extras_Text_CelioMachineFound, MSGBOX_DEFAULT
	setflag FLAG_PW_CELIO_TRADE_MACHINE
PW_Extras_EventScript_CelioMachineOffer:
	msgbox PW_Extras_Text_CelioMachineOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, OneIsland_PokemonCenter_1F_EventScript_CelioGiveBillFact
	msgbox PW_Extras_Text_CelioMachineWhich, MSGBOX_DEFAULT
	special ChoosePartyMon
	waitstate
	goto_if_eq VAR_0x8004, PARTY_NOTHING_CHOSEN, PW_Extras_EventScript_CelioMachineNo
	callnative PW_CelioTradeEvoCheck
	goto_if_eq VAR_RESULT, SPECIES_NONE, PW_Extras_EventScript_CelioMachineCant
	msgbox PW_Extras_Text_CelioMachineGo, MSGBOX_DEFAULT
	closemessage
	playse SE_PC_LOGIN
	waitse
	fadescreen FADE_TO_BLACK
	callnative PW_CelioTradeEvolve
	msgbox PW_Extras_Text_CelioMachineDone, MSGBOX_DEFAULT
	release
	end
PW_Extras_EventScript_CelioMachineCant:
	msgbox PW_Extras_Text_CelioMachineCant, MSGBOX_DEFAULT
	release
	end
PW_Extras_EventScript_CelioMachineNo:
	msgbox PW_Extras_Text_CelioMachineNo, MSGBOX_DEFAULT
	release
	end

PW_Extras_Text_CelioMachineFound:
	.string "CELIO: {PLAYER}, I found something odd\n"
	.string "while testing the machine.\p"
	.string "With both the Ruby and the Sapphire\n"
	.string "in it, a Pokémon sent through comes\l"
	.string "back as if it had been traded.\p"
	.string "An accident, really. But it means a\n"
	.string "Pokémon that evolves by trading can\l"
	.string "evolve right here, no partner needed.\p"
	.string "If it needs to hold an item for that,\n"
	.string "it still has to hold it.$"

PW_Extras_Text_CelioMachineOffer:
	.string "CELIO: Want me to send one of your\n"
	.string "Pokémon through the machine?$"

PW_Extras_Text_CelioMachineWhich:
	.string "CELIO: Which one?$"

PW_Extras_Text_CelioMachineGo:
	.string "CELIO: All right, here it goes!$"

PW_Extras_Text_CelioMachineDone:
	.string "CELIO: The machine still surprises me.\n"
	.string "Come back any time.$"

PW_Extras_Text_CelioMachineCant:
	.string "CELIO: Hm... The machine didn't react\n"
	.string "to {STR_VAR_1}.\p"
	.string "It only works on a Pokémon that would\n"
	.string "evolve from a trade. Some of them\l"
	.string "need to hold a certain item first.$"

PW_Extras_Text_CelioMachineNo:
	.string "CELIO: Come back any time.$"
