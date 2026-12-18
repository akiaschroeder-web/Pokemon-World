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
