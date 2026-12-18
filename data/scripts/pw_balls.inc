@ Pokémon World: Poké Ball gifts (src/pw_balls.c).
PW_Balls_EventScript_SafariReward::
	lockall
	callnative PW_BallsTakeReward
	buffernumberstring STR_VAR_1, VAR_0x8005
	msgbox PW_Balls_Text_SafariReward, MSGBOX_DEFAULT
	giveitem ITEM_SAFARI_BALL, VAR_0x8004
	releaseall
	end

PW_Balls_EventScript_SportReward::
	lockall
	callnative PW_BallsTakeReward
	msgbox PW_Balls_Text_SportReward, MSGBOX_DEFAULT
	giveitem ITEM_SPORT_BALL, VAR_0x8004
	releaseall
	end

@ the Ball Blueprint's item ball (Ruins of Alph B1F; tools/pokemon_world/story_world.py)
PW_Balls_EventScript_Blueprint::
	finditem ITEM_STRANGE_BALL_BLUEPRINT
	end

@ Silph Co.'s president (FireRed's 11F): the blueprint, once the Master Ball's been given
PW_Balls_EventScript_SilphPresident::
	goto_if_eq VAR_PW_SHADOW_MISSION, SHADOW_K8 + 1, SilphCo_11F_EventScript_President
	goto_if_unset FLAG_GOT_MASTER_BALL_FROM_SILPH, SilphCo_11F_EventScript_President
	goto_if_set FLAG_PW_STRANGE_BALLS_MADE, SilphCo_11F_EventScript_President
	checkitem ITEM_STRANGE_BALL_BLUEPRINT
	goto_if_eq VAR_RESULT, FALSE, SilphCo_11F_EventScript_President
	lock
	faceplayer
	goto PW_Balls_EventScript_TakeBlueprint

@ (locked, facing the player) the president takes the blueprint
PW_Balls_EventScript_TakeBlueprint::
	msgbox PW_Balls_Text_PresidentBlueprint, MSGBOX_DEFAULT
	removeitem ITEM_STRANGE_BALL_BLUEPRINT
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	message PW_Balls_Text_HandedOver
	waitmessage
	waitfanfare
	setflag FLAG_PW_STRANGE_BALLS_MADE
	msgbox PW_Balls_Text_PresidentAfter, MSGBOX_DEFAULT
	release
	end

PW_Balls_Text_SafariReward:
	.string "Welcome back! You caught\n"
	.string "{STR_VAR_1} Pokémon in there!\p"
	.string "Here are some Safari Balls to\n"
	.string "remember your trip by!$"

PW_Balls_Text_SportReward:
	.string "Congratulations on winning the\n"
	.string "Bug-Catching Contest!\p"
	.string "The winner gets some Sport Balls\n"
	.string "to keep, too!$"

PW_Balls_Text_PresidentBlueprint:
	.string "Hm? That blueprint… May I?\p"
	.string "Why, this is an ancient Poké Ball!\n"
	.string "Not one of ours, but well made.\p"
	.string "From the Ruins of Alph, you say?\n"
	.string "Silph Co. could make these!\p"
	.string "Would you let us have it?\n"
	.string "We'll put it into production!$"

PW_Balls_Text_HandedOver:
	.string "{PLAYER} handed over the\n"
	.string "Ball Blueprint.$"

PW_Balls_Text_PresidentAfter:
	.string "Thank you! Silph Co.'s Strange Balls\n"
	.string "will be in every shop that sells\l"
	.string "Poké Balls before long.$"

@ the Origin Ball's item ball (Turnback Cave's Giratina room; tools/pokemon_world/story_world.py)
PW_Balls_EventScript_OriginBall::
	finditem ITEM_ORIGIN_BALL
	end

@ Kurt (Azalea Town): once you've found the Origin Ball, he'll make more for 100,000 and a Dusk Stone
PW_Balls_EventScript_KurtOrigin::
	goto_if_unset FLAG_PW_ORIGIN_BALL_FOUND, AzaleaTown_KurtsHouse_Hns_EventScript_Kurt
	goto_if_eq VAR_AZALEA_TOWN_STATE, 8, AzaleaTown_KurtsHouse_Hns_EventScript_Kurt
	goto_if_eq VAR_AZALEA_TOWN_STATE, 9, AzaleaTown_KurtsHouse_Hns_EventScript_Kurt
	lock
	faceplayer
	msgbox PW_Balls_Text_KurtOriginAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Balls_EventScript_KurtOriginNo
	checkitem ITEM_DUSK_STONE
	goto_if_eq VAR_RESULT, FALSE, PW_Balls_EventScript_KurtOriginNoStone
	checkmoney 100000
	goto_if_eq VAR_RESULT, FALSE, PW_Balls_EventScript_KurtOriginNoMoney
	checkitemspace ITEM_ORIGIN_BALL
	goto_if_eq VAR_RESULT, FALSE, PW_Balls_EventScript_KurtOriginFull
	removemoney 100000
	removeitem ITEM_DUSK_STONE
	msgbox PW_Balls_Text_KurtOriginMaking, MSGBOX_DEFAULT
	closemessage
	playse SE_BANG
	delay 40
	playse SE_BANG
	delay 40
	giveitem ITEM_ORIGIN_BALL
	msgbox PW_Balls_Text_KurtOriginDone, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtOriginNo:
	release
	goto AzaleaTown_KurtsHouse_Hns_EventScript_Kurt

PW_Balls_EventScript_KurtOriginNoStone:
	msgbox PW_Balls_Text_KurtOriginNoStone, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtOriginNoMoney:
	msgbox PW_Balls_Text_KurtOriginNoMoney, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtOriginFull:
	msgbox gText_TooBadBagIsFull, MSGBOX_DEFAULT
	release
	end

PW_Balls_Text_KurtOriginAsk:
	.string "Kurt: Hm? That Ball you found…\n"
	.string "it came from a place out of this world.\p"
	.string "I could make you another. It takes\n"
	.string "a Dusk Stone, and ¥100,000 for the\l"
	.string "work. Do you want an Origin Ball?$"

PW_Balls_Text_KurtOriginMaking:
	.string "Kurt: Right! Leave it to me.$"

PW_Balls_Text_KurtOriginDone:
	.string "Kurt: There! Bring me another Dusk\n"
	.string "Stone any time you want more.$"

PW_Balls_Text_KurtOriginNoStone:
	.string "Kurt: I need a Dusk Stone for it.\n"
	.string "Come back when you have one.$"

PW_Balls_Text_KurtOriginNoMoney:
	.string "Kurt: It's ¥100,000 for the work.\n"
	.string "You don't have enough yet.$"

@ Kurt (Azalea Town), as in HeartGold: he turns all your Apricorns of one colour into Balls, ready the next day
@ (src/pw_balls.c). Then the Origin Ball offer, then his own script (the berry recipes).
PW_Balls_EventScript_KurtApricorn::
	goto_if_eq VAR_AZALEA_TOWN_STATE, 8, PW_Balls_EventScript_KurtOrigin
	goto_if_eq VAR_AZALEA_TOWN_STATE, 9, PW_Balls_EventScript_KurtOrigin
	lock
	faceplayer
	callnative PW_KurtApricornState
	goto_if_eq VAR_RESULT, 1, PW_Balls_EventScript_KurtBusy
	goto_if_eq VAR_RESULT, 2, PW_Balls_EventScript_KurtReady
	goto_if_eq VAR_0x8007, FALSE, PW_Balls_EventScript_KurtNoApricorns
	msgbox PW_Balls_Text_KurtAskApricorns, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Balls_EventScript_KurtNoApricorns
PW_Balls_EventScript_KurtChoose:
	message PW_Balls_Text_KurtWhich
	waitmessage
	checkitem ITEM_RED_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushRed
	checkitem ITEM_BLUE_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushBlue
	checkitem ITEM_YELLOW_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushYellow
	checkitem ITEM_GREEN_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushGreen
	checkitem ITEM_PINK_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushPink
	checkitem ITEM_WHITE_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushWhite
	checkitem ITEM_BLACK_APRICORN
	call_if_eq VAR_RESULT, TRUE, PW_Balls_EventScript_KurtPushBlack
	dynmultipush gText_Cancel, 0
	dynmultistack 18, 0, FALSE, 8, FALSE, 1, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, PW_Balls_EventScript_KurtCancel
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PW_Balls_EventScript_KurtCancel
	copyvar VAR_0x8004, VAR_RESULT
	callnative PW_KurtTakeApricorns
	goto_if_eq VAR_RESULT, 0, PW_Balls_EventScript_KurtCancel
	buffernumberstring STR_VAR_1, VAR_RESULT
	bufferitemname STR_VAR_2, VAR_0x8005
	msgbox PW_Balls_Text_KurtTakes, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtPushRed:
	dynmultipush PW_Balls_Text_RedApricorn, ITEM_RED_APRICORN
	return
PW_Balls_EventScript_KurtPushBlue:
	dynmultipush PW_Balls_Text_BlueApricorn, ITEM_BLUE_APRICORN
	return
PW_Balls_EventScript_KurtPushYellow:
	dynmultipush PW_Balls_Text_YellowApricorn, ITEM_YELLOW_APRICORN
	return
PW_Balls_EventScript_KurtPushGreen:
	dynmultipush PW_Balls_Text_GreenApricorn, ITEM_GREEN_APRICORN
	return
PW_Balls_EventScript_KurtPushPink:
	dynmultipush PW_Balls_Text_PinkApricorn, ITEM_PINK_APRICORN
	return
PW_Balls_EventScript_KurtPushWhite:
	dynmultipush PW_Balls_Text_WhiteApricorn, ITEM_WHITE_APRICORN
	return
PW_Balls_EventScript_KurtPushBlack:
	dynmultipush PW_Balls_Text_BlackApricorn, ITEM_BLACK_APRICORN
	return

PW_Balls_EventScript_KurtCancel:
	msgbox PW_Balls_Text_KurtCancel, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtNoApricorns:
	release
	goto PW_Balls_EventScript_KurtOrigin

PW_Balls_EventScript_KurtBusy:
	msgbox PW_Balls_Text_KurtBusy, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtReady:
	buffernumberstring STR_VAR_1, VAR_0x8006
	bufferitemname STR_VAR_2, VAR_0x8005
	msgbox PW_Balls_Text_KurtReady, MSGBOX_DEFAULT
	callnative PW_KurtGiveBalls
	goto_if_eq VAR_RESULT, FALSE, PW_Balls_EventScript_KurtReadyFull
	playfanfare MUS_OBTAIN_ITEM
	message PW_Balls_Text_KurtReceived
	waitfanfare
	waitmessage
	waitbuttonpress
	msgbox PW_Balls_Text_KurtAgain, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_KurtReadyFull:
	msgbox PW_Balls_Text_KurtFull, MSGBOX_DEFAULT
	release
	end

PW_Balls_Text_RedApricorn:
	.string "Red Apricorn$"
PW_Balls_Text_BlueApricorn:
	.string "Blue Apricorn$"
PW_Balls_Text_YellowApricorn:
	.string "Yellow Apricorn$"
PW_Balls_Text_GreenApricorn:
	.string "Green Apricorn$"
PW_Balls_Text_PinkApricorn:
	.string "Pink Apricorn$"
PW_Balls_Text_WhiteApricorn:
	.string "White Apricorn$"
PW_Balls_Text_BlackApricorn:
	.string "Black Apricorn$"

PW_Balls_Text_KurtAskApricorns:
	.string "Kurt: Oh, you've got Apricorns!\n"
	.string "Want me to make some Balls?$"

PW_Balls_Text_KurtWhich:
	.string "Kurt: Which Apricorns?$"

PW_Balls_Text_KurtTakes:
	.string "Kurt: {STR_VAR_1} of them! I'll make\n"
	.string "{STR_VAR_2}s from every one.\p"
	.string "It takes a day. Come back tomorrow!$"

PW_Balls_Text_KurtCancel:
	.string "Kurt: Bring me Apricorns any time.$"

PW_Balls_Text_KurtBusy:
	.string "Kurt: I'm still working on your\n"
	.string "Balls. Come back tomorrow!$"

PW_Balls_Text_KurtReady:
	.string "Kurt: Ah, {PLAYER}! Your Balls are done.$"

PW_Balls_Text_KurtReceived:
	.string "{PLAYER} received {STR_VAR_1}\n"
	.string "{STR_VAR_2}(s).$"

PW_Balls_Text_KurtAgain:
	.string "Kurt: Bring me more Apricorns any\n"
	.string "time you want more Balls.$"

PW_Balls_Text_KurtFull:
	.string "Kurt: Your Bag's full! I'll hold on\n"
	.string "to them until you make room.$"

@ Two Island: the evolution-item merchant (beside the Ball merchant). Only what the party's Pokémon evolve with.
PW_Balls_EventScript_EvoMerchant::
	lock
	faceplayer
	callnative PW_EvoMerchantCheck
	goto_if_eq VAR_RESULT, FALSE, PW_Balls_EventScript_EvoMerchantNone
	message PW_Balls_Text_EvoMerchant
	waitmessage
	special PW_EvoMerchantShop
	waitstate
	msgbox gText_PleaseComeAgain, MSGBOX_DEFAULT
	release
	end

PW_Balls_EventScript_EvoMerchantNone:
	msgbox PW_Balls_Text_EvoMerchantNone, MSGBOX_DEFAULT
	release
	end

PW_Balls_Text_EvoMerchant:
	.string "I sell what makes Pokémon evolve!\n"
	.string "Here's what yours could use.$"

PW_Balls_Text_EvoMerchantNone:
	.string "I sell what makes Pokémon evolve…\p"
	.string "but none of the Pokémon with you\n"
	.string "evolve with an item. Come back with\l"
	.string "ones that do!$"

