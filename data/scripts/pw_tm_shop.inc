@ Pokémon World: the TM salesman (src/pw_tm_shop.c), placed in every Poké Mart and Pokémon Center shop by
@ tools/pokemon_world/story_world.py. He sells every TM the player has had, but the coin and BP prizes.
PW_TmShop_EventScript_Salesman::
	lock
	faceplayer
	callnative PW_TmShopCount
	goto_if_eq VAR_RESULT, 0, PW_TmShop_EventScript_None
	message PW_TmShop_Text_Welcome
	waitmessage
	special PW_TmShopOpen
	waitstate
	msgbox PW_TmShop_Text_Bye, MSGBOX_DEFAULT
	release
	end

PW_TmShop_EventScript_None:
	msgbox PW_TmShop_Text_None, MSGBOX_DEFAULT
	release
	end

@ Johto's Rock Climb (Heart & Soul's Safari Zone Gate has no Baoba: the gate's worker gives it, once)
PW_TmShop_EventScript_SafariRockClimb::
	goto_if_set FLAG_PW_JOHTO_ROCK_CLIMB, SafariZoneGate_Hns_EventScript_WorkerM
	lock
	faceplayer
	msgbox PW_TmShop_Text_RockClimbGive, MSGBOX_DEFAULT
	giveitem ITEM_TM_ROCK_CLIMB
	goto_if_eq VAR_RESULT, FALSE, PW_TmShop_EventScript_RockClimbFull
	setflag FLAG_PW_JOHTO_ROCK_CLIMB
	msgbox PW_TmShop_Text_RockClimbAfter, MSGBOX_DEFAULT
	release
	end

PW_TmShop_EventScript_RockClimbFull:
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
	release
	end

PW_TmShop_Text_Welcome:
	.string "Welcome! I sell TMs.\p"
	.string "Any TM you've ever had, I can get you\n"
	.string "another one. Which would you like?$"

PW_TmShop_Text_Bye:
	.string "Come again! Each new TM you find,\n"
	.string "I'll stock it too.$"

PW_TmShop_Text_None:
	.string "Welcome! I sell TMs.\p"
	.string "Any TM you've had, I can get you\n"
	.string "another one. But you haven't had any\l"
	.string "yet! Come back once you have.$"

PW_TmShop_Text_RockClimbGive:
	.string "The Safari Zone's out past the gate,\n"
	.string "all crags and cliffs.\p"
	.string "You'll want this to get around in\n"
	.string "there. Go on, take it!$"

PW_TmShop_Text_RockClimbAfter:
	.string "That's Rock Climb. Teach it to\n"
	.string "a Pokémon and it can scale rocky\l"
	.string "walls outside of battle.$"
