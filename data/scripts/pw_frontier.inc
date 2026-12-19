@ Pokémon World: the Shadow Pokémon story's finale at the Battle Frontier: what its scenes have in common. The scenes
@ themselves are pw_frontier_gen.inc, written by tools/pokemon_world/frontier_story/build.py; the C side is
@ src/pw_frontier.c.

@ the chapter goes on to that step. go: if it's reached by a warp, warp there (VAR_RESULT TRUE: then waitstate)
	.macro pw_fr_next chapter:req, step:req, go:req
	callnative PW_Frontier_Next
	.byte \chapter
	.byte \step
	.byte \go
	.endm

@ VAR_RESULT: is the chapter at that step?
	.macro pw_fr_at chapter:req, step:req
	callnative PW_Frontier_At
	.byte \chapter
	.byte \step
	.endm

@ VAR_RESULT: one of the scenes' conditions (FrontierCond)
	.macro pw_fr_cond id:req
	callnative PW_Frontier_Cond
	.byte \id
	.endm

@ VAR_RESULT: is it the other of the two (Michael, not Wes)?
	.macro pw_fr_is name:req
	callnative PW_Frontier_Is
	.byte \name
	.endm

@ STR_VAR_<slot + 1> = their name
	.macro pw_fr_name slot:req, name:req
	callnative PW_Frontier_Name
	.byte \slot
	.byte \name
	.endm

	.macro pw_fr_rules rules:req
	callnative PW_Frontier_Rules
	.byte \rules
	.endm

@ both: then waitstate; VAR_RESULT: won?
	.macro pw_fr_battle trainer:req, lose_text:req
	callnative PW_Frontier_Battle
	.2byte \trainer
	.4byte \lose_text
	.endm

@ the player alone against two Trainers
	.macro pw_fr_two trainer_a:req, text_a:req, trainer_b:req, text_b:req
	callnative PW_Frontier_Two
	.2byte \trainer_a
	.4byte \text_a
	.2byte \trainer_b
	.4byte \text_b
	.endm

	.macro pw_fr_multi trainer_a:req, text_a:req, trainer_b:req, text_b:req, partner:req
	callnative PW_Frontier_Multi
	.2byte \trainer_a
	.4byte \text_a
	.2byte \trainer_b
	.4byte \text_b
	.2byte \partner
	.endm

PW_Frontier_EventScript_Phone::
	playse SE_POKENAV_CALL
	waitse
	delay 20
	playse SE_POKENAV_CALL
	waitse
	return

@ to where a chapter's step is (VAR_0x8004 = the chapter)
@ (a game that the story had begun in too early: src/pw_frontier.c, RepairEarlyStart)
PW_Frontier_EventScript_ToRealIsland::
	lockall
	warp MAP_BATTLE_FRONTIER_OUTSIDE_WEST, 19, 67
	waitstate
	releaseall
	end

PW_Frontier_EventScript_GoToStep::
	lockall
	special PW_FrontierGoToStep
	goto_if_eq VAR_RESULT, FALSE, PW_Frontier_EventScript_GoNowhere
	waitstate
	end
PW_Frontier_EventScript_GoNowhere:
	releaseall
	end

@ three of the party for a battle at someone's side
PW_Frontier_EventScript_ChooseThree::
	special PW_FrontierThreeOnly
	goto_if_eq VAR_RESULT, TRUE, PW_Frontier_EventScript_ThreeOnly
	msgbox PW_Frontier_Text_ChooseThree, MSGBOX_DEFAULT
	closemessage
PW_Frontier_EventScript_ChooseThreeAgain:
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	waitstate
	goto_if_eq VAR_RESULT, FALSE, PW_Frontier_EventScript_ChooseThreeAgain
	special PW_FrontierTakeChosen
	return

PW_Frontier_EventScript_ThreeOnly:
	fadescreen FADE_TO_BLACK
	special PW_FrontierTakeChosen
	return

@ two of them, for the Battle Dome
PW_Frontier_EventScript_ChooseTwo::
	msgbox PW_Frontier_Text_ChooseTwo, MSGBOX_DEFAULT
	closemessage
	special PW_FrontierChooseTwo
	goto PW_Frontier_EventScript_ChooseThreeAgain

@ the lights go out, but for a circle round the player; and come on again
PW_Frontier_EventScript_Dark::
	playse SE_PC_OFF
	setvar VAR_0x8004, 5
	special PW_FrontierLight
	waitstate
	return
PW_Frontier_EventScript_StageDark::
	resetweather
	doweather
	playse SE_PC_OFF
	setvar VAR_0x8004, 3
	special PW_FrontierLight
	waitstate
	return
PW_Frontier_EventScript_Lit::
PW_Frontier_EventScript_StageLit::
	playse SE_PC_ON
	setvar VAR_0x8004, 0
	special PW_FrontierLight
	waitstate
	return

@ Wallace's board (VAR_RESULT): 0 lights, 1 water, 2 fog
PW_Frontier_EventScript_StageEffect::
	closemessage
	goto_if_eq VAR_RESULT, 1, PW_Frontier_EventScript_StageWater
	goto_if_eq VAR_RESULT, 2, PW_Frontier_EventScript_StageFog
	call PW_Shadow_EventScript_Flash
	call PW_Shadow_EventScript_Flash
	playse SE_APPLAUSE
	waitse
	return
PW_Frontier_EventScript_StageWater:
	setweather WEATHER_RAIN
	doweather
	playse SE_APPLAUSE
	delay 120
	return
PW_Frontier_EventScript_StageFog:
	setweather WEATHER_FOG_HORIZONTAL
	doweather
	playse SE_APPLAUSE
	delay 120
	return

@ what Adaman says of Ingo (VAR_RESULT: the question)
PW_Frontier_EventScript_AdamanAnswer::
	goto_if_eq VAR_RESULT, 0, PW_Frontier_EventScript_AdamanAte
	goto_if_eq VAR_RESULT, 1, PW_Frontier_EventScript_AdamanLaughed
	goto_if_eq VAR_RESULT, 2, PW_Frontier_EventScript_AdamanFriends
	delay 90
	msgbox PW_Frontier_Text_AdamanQuiet, MSGBOX_DEFAULT
	closemessage
	return
PW_Frontier_EventScript_AdamanAte:
	msgbox PW_Frontier_Text_AdamanAte, MSGBOX_DEFAULT
	closemessage
	return
PW_Frontier_EventScript_AdamanLaughed:
	msgbox PW_Frontier_Text_AdamanLaughed, MSGBOX_DEFAULT
	closemessage
	return
PW_Frontier_EventScript_AdamanFriends:
	msgbox PW_Frontier_Text_AdamanFriends, MSGBOX_DEFAULT
	closemessage
	return

@ after every battle: the whole party again; lost: back to the facility's door
PW_Frontier_EventScript_AfterBattle::
	special PW_FrontierRestoreParty
	lockall
	goto_if_eq VAR_RESULT, FALSE, PW_Frontier_EventScript_Lost
	return
@ a battle the story goes on from either way
PW_Frontier_EventScript_AfterAnyBattle::
	special PW_FrontierRestoreParty
	special HealPlayerParty
	lockall
	return
PW_Frontier_EventScript_Lost::
	fadescreen FADE_TO_BLACK
	special SetCB2WhiteOut
	waitstate
	end

@ the Battle Factory: three of six rentals, every one of them a Shadow Pokémon; the player's own team waits
PW_Frontier_EventScript_Rentals::
	special PW_FrontierRent
	msgbox PW_Frontier_Text_Rent, MSGBOX_DEFAULT
	closemessage
PW_Frontier_EventScript_RentalsAgain:
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	waitstate
	goto_if_eq VAR_RESULT, FALSE, PW_Frontier_EventScript_RentalsAgain
	special PW_FrontierKeepRentals
	return

@ after a win there: one of the rentals for one the losers used
PW_Frontier_EventScript_Swap::
	msgbox PW_Frontier_Text_Swap, MSGBOX_YESNO
	closemessage
	goto_if_eq VAR_RESULT, NO, PW_Frontier_EventScript_SwapNo
	special PW_FrontierSwapMenu
	dynmultistack 0, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_eq VAR_RESULT, 0, PW_Frontier_EventScript_SwapNo
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, PW_Frontier_EventScript_SwapNo
	copyvar VAR_0x8005, VAR_RESULT
	msgbox PW_Frontier_Text_SwapWhich, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	special ChoosePartyMon
	waitstate
	goto_if_ge VAR_0x8004, PARTY_SIZE, PW_Frontier_EventScript_SwapNo
	special PW_FrontierSwap
	playfanfare MUS_OBTAIN_ITEM
	msgbox PW_Frontier_Text_Swapped, MSGBOX_DEFAULT
	waitfanfare
	closemessage
PW_Frontier_EventScript_SwapNo:
	return

PW_Frontier_Text_ChooseThree:
	.string "Choose three Pokémon for this battle.$"
PW_Frontier_Text_ChooseTwo:
	.string "Choose two Pokémon for this battle.$"
PW_Frontier_Text_AdamanAte:
	.string "Adaman: Potato mochi. Every day.\n"
	.string "He said it was sufficient.$"
PW_Frontier_Text_AdamanLaughed:
	.string "Adaman: Not at first. Then Irida fell\n"
	.string "in a bog.\p"
	.string "He turned his back, but his shoulders\n"
	.string "were going.$"
PW_Frontier_Text_AdamanFriends:
	.string "Adaman: He looked after our Pokémon\n"
	.string "for us.\p"
	.string "Sneasler carried him up mountains.\n"
	.string "She wouldn’t do that for me.$"
PW_Frontier_Text_AdamanQuiet:
	.string "Adaman didn’t answer.$"
PW_Frontier_Text_Rent:
	.string "Your Pokémon went into the machine.\p"
	.string "Choose three of the six Shadow Pokémon\n"
	.string "it gave you.$"
PW_Frontier_Text_Swap:
	.string "Swap one of your rentals for one they\n"
	.string "used?$"
PW_Frontier_Text_SwapWhich:
	.string "Which rental will you give up?$"
PW_Frontier_Text_Swapped:
	.string "{STR_VAR_1} was swapped for {STR_VAR_2}!$"

@ ---- after the story
@ Emma, Looker, Mable and Anabel at their table on One Island: a battle each, every day. Nobody blacks out.
PW_Frontier_EventScript_PlayEmma::
	lock
	faceplayer
	goto_if_set FLAG_PWFR_DAILY_EMMA, PW_Frontier_EventScript_PlayEmmaAfter
	msgbox PW_Frontier_Text_EmmaAsk, MSGBOX_YESNO
	closemessage
	goto_if_eq VAR_RESULT, NO, PW_Frontier_EventScript_PlayEnd
	msgbox PW_Frontier_Text_EmmaYes, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PWFR_DAILY_EMMA
	pw_fr_battle TRAINER_PWFR_EMMA, PW_Frontier_Text_EmmaLose
	waitstate
	call PW_Frontier_EventScript_AfterAnyBattle
PW_Frontier_EventScript_PlayEmmaAfter:
	msgbox PW_Frontier_Text_EmmaAfter, MSGBOX_DEFAULT
	goto PW_Frontier_EventScript_PlayEnd

PW_Frontier_EventScript_PlayLooker::
	lock
	faceplayer
	goto_if_set FLAG_PWFR_DAILY_LOOKER, PW_Frontier_EventScript_PlayLookerAfter
	msgbox PW_Frontier_Text_LookerAsk, MSGBOX_YESNO
	closemessage
	goto_if_eq VAR_RESULT, NO, PW_Frontier_EventScript_PlayEnd
	msgbox PW_Frontier_Text_LookerYes, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PWFR_DAILY_LOOKER
	pw_fr_battle TRAINER_PWFR_LOOKER, PW_Frontier_Text_LookerLose
	waitstate
	call PW_Frontier_EventScript_AfterAnyBattle
PW_Frontier_EventScript_PlayLookerAfter:
	msgbox PW_Frontier_Text_LookerAfter, MSGBOX_DEFAULT
	goto PW_Frontier_EventScript_PlayEnd

PW_Frontier_EventScript_PlayMable::
	lock
	faceplayer
	goto_if_set FLAG_PWFR_DAILY_MABLE, PW_Frontier_EventScript_PlayMableAfter
	msgbox PW_Frontier_Text_MableAsk, MSGBOX_YESNO
	closemessage
	goto_if_eq VAR_RESULT, NO, PW_Frontier_EventScript_PlayEnd
	msgbox PW_Frontier_Text_MableYes, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PWFR_DAILY_MABLE
	pw_fr_battle TRAINER_PWFR_MABLE, PW_Frontier_Text_MableLose
	waitstate
	call PW_Frontier_EventScript_AfterAnyBattle
PW_Frontier_EventScript_PlayMableAfter:
	msgbox PW_Frontier_Text_MableAfter, MSGBOX_DEFAULT
	goto PW_Frontier_EventScript_PlayEnd

PW_Frontier_EventScript_PlayAnabel::
	lock
	faceplayer
	goto_if_set FLAG_PWFR_DAILY_ANABEL, PW_Frontier_EventScript_PlayAnabelAfter
	msgbox PW_Frontier_Text_AnabelAsk, MSGBOX_YESNO
	closemessage
	goto_if_eq VAR_RESULT, NO, PW_Frontier_EventScript_PlayEnd
	msgbox PW_Frontier_Text_AnabelYes, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PWFR_DAILY_ANABEL
	pw_fr_battle TRAINER_PWFR_ANABEL, PW_Frontier_Text_AnabelLose
	waitstate
	call PW_Frontier_EventScript_AfterAnyBattle
PW_Frontier_EventScript_PlayAnabelAfter:
	msgbox PW_Frontier_Text_AnabelAfter, MSGBOX_DEFAULT
	goto PW_Frontier_EventScript_PlayEnd

PW_Frontier_EventScript_PlayEnd:
	closemessage
	releaseall
	end

PW_Frontier_EventScript_BlueAfter::
	msgbox PW_Frontier_Text_BlueAfter, MSGBOX_DEFAULT
	return

PW_Frontier_EventScript_OakHome::
	goto_if_set FLAG_PWFR_SAID_OAK, PW_Frontier_EventScript_Said
	setflag FLAG_PWFR_SAID_OAK
	lock
	faceplayer
	msgbox PW_Frontier_Text_OakHome, MSGBOX_DEFAULT
	closemessage
	return

PW_Frontier_EventScript_DaisyHome::
	goto_if_set FLAG_PWFR_SAID_DAISY, PW_Frontier_EventScript_Said
	setflag FLAG_PWFR_SAID_DAISY
	msgbox PW_Frontier_Text_DaisyHome, MSGBOX_DEFAULT
	closemessage
	return

PW_Frontier_EventScript_SilverVisits::
	goto_if_set FLAG_PWFR_SAID_SILVER, PW_Frontier_EventScript_Said
	setflag FLAG_PWFR_SAID_SILVER
	msgbox PW_Frontier_Text_SilverVisits, MSGBOX_DEFAULT
	closemessage
	return

PW_Frontier_EventScript_ScottPlaque::
	goto_if_set FLAG_PWFR_SAID_SCOTT, PW_Frontier_EventScript_Said
	setflag FLAG_PWFR_SAID_SCOTT
	msgbox PW_Frontier_Text_ScottPlaque, MSGBOX_DEFAULT
	closemessage
	return

PW_Frontier_EventScript_CampAgain::
	goto_if_set FLAG_PWFR_SAID_CAMP, PW_Frontier_EventScript_Said
	setflag FLAG_PWFR_SAID_CAMP
	msgbox PW_Frontier_Text_CampSada, MSGBOX_DEFAULT
	msgbox PW_Frontier_Text_CampPenny, MSGBOX_DEFAULT
	closemessage
	return

PW_Frontier_EventScript_Said:
	return

PW_Frontier_EventScript_Sleeper::
	lock
	playmoncry SPECIES_SNORLAX, CRY_MODE_NORMAL
	msgbox PW_Frontier_Text_Sleeper, MSGBOX_DEFAULT
	waitmoncry
	release
	end

PW_Frontier_EventScript_Skuntank::
	lock
	faceplayer
	playmoncry SPECIES_SKUNTANK, CRY_MODE_NORMAL
	msgbox PW_Frontier_Text_Skuntank, MSGBOX_DEFAULT
	waitmoncry
	release
	end

PW_Frontier_Text_EmmaAsk:
	.string "Emma: Got time for one? Say you’ve got\n"
	.string "time!$"
PW_Frontier_Text_EmmaYes:
	.string "Emma: I’ve got a new page of notes!$"
PW_Frontier_Text_EmmaAfter:
	.string "Emma: That was the best one. I say\n"
	.string "that every time.$"
PW_Frontier_Text_EmmaLose:
	.string "Ha! One more line for the notebook!$"
PW_Frontier_Text_LookerAsk:
	.string "Looker: A friendly battle, to keep the\n"
	.string "mind sharp?$"
PW_Frontier_Text_LookerYes:
	.string "Looker: En garde! Wrong profession! En\n"
	.string "garde anyway!$"
PW_Frontier_Text_LookerAfter:
	.string "Looker: Magnificent! I shall say in\n"
	.string "the memoirs that I won!$"
PW_Frontier_Text_LookerLose:
	.string "A clue! I have missed a clue!$"
PW_Frontier_Text_MableAsk:
	.string "Mable: I’ve ten minutes. Make them\n"
	.string "count.$"
PW_Frontier_Text_MableYes:
	.string "Mable: No chatting.$"
PW_Frontier_Text_MableAfter:
	.string "Mable: Hm. Come back tomorrow. I’ll\n"
	.string "have twelve.$"
PW_Frontier_Text_MableLose:
	.string "Seven minutes. Noted.$"
PW_Frontier_Text_AnabelAsk:
	.string "Anabel: Would you like to play? No\n"
	.string "keys this time.$"
PW_Frontier_Text_AnabelYes:
	.string "Anabel: Let me feel what you’re\n"
	.string "feeling. Oh. You’re happy.$"
PW_Frontier_Text_AnabelAfter:
	.string "Anabel: It’s nice, isn’t it? When it’s\n"
	.string "only a game.$"
PW_Frontier_Text_AnabelLose:
	.string "That was lovely.$"
PW_Frontier_Text_BlueAfter:
	.string "Blue: Gramps asked me to dinner. He\n"
	.string "got my name right twice. I’m not\p"
	.string "making a thing of it.$"
PW_Frontier_Text_OakHome:
	.string "Oak: I’ve had a good rest! Not a nice\n"
	.string "one, but a good one. Now, let me see\p"
	.string "that Pokédex!$"
PW_Frontier_Text_DaisyHome:
	.string "Daisy: He’s back, he’s fine, and he’s\n"
	.string "lost my filing system already.$"
PW_Frontier_Text_SilverVisits:
	.string "Silver: It’s an hour each way, on\n"
	.string "visiting days. …He asks how I am. He’s\p"
	.string "bad at it. He’s getting better.$"
PW_Frontier_Text_ScottPlaque:
	.string "Scott: All open! All seven! And\n"
	.string "there’s a plaque. It’s got every one\p"
	.string "of your names on it. I had to buy a\n"
	.string "bigger wall.$"
PW_Frontier_Text_CampSada:
	.string "AI Sada: Arven brought sandwiches. I\n"
	.string "can’t eat. I’ve kept every one.$"
PW_Frontier_Text_CampPenny:
	.string "Penny: Dad’s visiting on Sunday. I\n"
	.string "said yes. I don’t know who I am any\p"
	.string "more.$"
PW_Frontier_Text_Sleeper:
	.string "Snorlax: Zzz…$"
PW_Frontier_Text_Skuntank:
	.string "Skuntank: Skuuun.$"
