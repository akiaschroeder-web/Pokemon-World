@ Pokémon World: the partner Pikachu and Eevee in Oak's and Elm's labs (src/pw_partner_starters.c).
@ Talking to the professor while the three balls are on the table: they admit to two more and set them on
@ the floor beside them (FLAG_TEMP_1D: Pikachu's ball hidden, FLAG_TEMP_1E: Eevee's).
@ VAR_TEMP_5 = the partner looked at (1 Pikachu, 2 Eevee), VAR_TEMP_6 = its species.

@ ---- Oak's lab (FireRed) ----

PW_Partner_EventScript_OakLabBalls::
	setflag FLAG_TEMP_1D
	setflag FLAG_TEMP_1E
	goto_if_unset FLAG_PW_PARTNERS_SHOWN_KANTO, PW_Partner_EventScript_Return
	goto_if_ne VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, 2, PW_Partner_EventScript_Return
	clearflag FLAG_TEMP_1D
	clearflag FLAG_TEMP_1E
PW_Partner_EventScript_Return::
	return

@ (Oak, while the player is choosing)
PW_Partner_EventScript_OakAdmits::
	goto_if_set FLAG_PW_PARTNERS_SHOWN_KANTO, PW_Partner_EventScript_OakPartnersShown
	msgbox PW_Partner_Text_OakAdmits
	closemessage
	applymovement LOCALID_OAKS_LAB_PROF_OAK, Common_Movement_FaceLeft
	waitmovement 0
	clearflag FLAG_TEMP_1D
	addobject LOCALID_PW_PARTNER_PIKACHU_BALL_FR
	playse SE_BALL_BOUNCE_1
	waitse
	delay 12
	applymovement LOCALID_OAKS_LAB_PROF_OAK, Common_Movement_FaceRight
	waitmovement 0
	clearflag FLAG_TEMP_1E
	addobject LOCALID_PW_PARTNER_EEVEE_BALL_FR
	playse SE_BALL_BOUNCE_1
	waitse
	delay 12
	faceplayer
	setflag FLAG_PW_PARTNERS_SHOWN_KANTO
	msgbox PW_Partner_Text_OakPartners
	release
	end

PW_Partner_EventScript_OakPartnersShown::
	msgbox PW_Partner_Text_OakPartnersShown
	release
	end

PW_Partner_EventScript_PikachuBallFr::
	lock
	setvar VAR_TEMP_5, 1
	setvar VAR_TEMP_6, SPECIES_PIKACHU_STARTER
	goto PW_Partner_EventScript_ConfirmFr

PW_Partner_EventScript_EeveeBallFr::
	lock
	setvar VAR_TEMP_5, 2
	setvar VAR_TEMP_6, SPECIES_EEVEE_STARTER
	goto PW_Partner_EventScript_ConfirmFr

PW_Partner_EventScript_ConfirmFr::
	showmonpic VAR_TEMP_6, 10, 3
	playmoncry VAR_TEMP_6, CRY_MODE_NORMAL
	textcolor NPC_TEXT_COLOR_MALE
	bufferspeciesname STR_VAR_1, VAR_TEMP_6
	msgbox PW_Partner_Text_OakChoosing, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Partner_EventScript_DeclinedFr
	hidemonpic
	removeobject VAR_LAST_TALKED
	msgbox PalletTown_ProfessorOaksLab_Text_OakThisMonIsEnergetic
	call EventScript_RestorePrevTextColor
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_PALLET_LADY_NOT_BLOCKING_SIGN
	givemon VAR_TEMP_6, 5
	copyvar VAR_0x8004, VAR_TEMP_5
	special PW_PartnerStarterChosen
	bufferspeciesname STR_VAR_1, VAR_TEMP_6
	message PalletTown_ProfessorOaksLab_Text_ReceivedMonFromOak
	waitmessage
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	waitfanfare
	msgbox gText_NicknameThisPokemon, MSGBOX_YESNO
	call_if_eq VAR_RESULT, YES, PW_Partner_EventScript_NicknameLast
	closemessage
	@ Oak hands Blue the other one
	textcolor NPC_TEXT_COLOR_MALE
	call_if_eq VAR_TEMP_5, 1, PW_Partner_EventScript_OakFaceEeveeBall
	call_if_eq VAR_TEMP_5, 2, PW_Partner_EventScript_OakFacePikachuBall
	msgbox PW_Partner_Text_OakOtherForRival
	closemessage
	call_if_eq VAR_TEMP_5, 1, PW_Partner_EventScript_RemoveEeveeBall
	call_if_eq VAR_TEMP_5, 2, PW_Partner_EventScript_RemovePikachuBall
	playse SE_BALL
	waitse
	msgbox PW_Partner_Text_RivalTakesOther
	textcolor NPC_TEXT_COLOR_NEUTRAL
	bufferspeciesname STR_VAR_1, VAR_TEMP_7
	message PalletTown_ProfessorOaksLab_Text_RivalReceivedMonFromOak
	waitmessage
	playfanfare MUS_RG_OBTAIN_KEY_ITEM
	waitfanfare
	closemessage
	@ Blue goes over to the table, where FireRed's battle walks start from (beside the Squirtle ball)
	applymovement LOCALID_OAKS_LAB_RIVAL, PW_Partner_Movement_RivalToTable
	waitmovement 0
	applymovement LOCALID_OAKS_LAB_PROF_OAK, Common_Movement_FaceDown
	waitmovement 0
	call EventScript_RestorePrevTextColor
	setvar VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, 3
	call_if_set FLAG_OPENED_START_MENU, PalletTown_ProfessorOaksLab_EventScript_ReadyEndSignLadyScene
	release
	end

PW_Partner_EventScript_DeclinedFr::
	hidemonpic
	call EventScript_RestorePrevTextColor
	release
	end

PW_Partner_EventScript_OakFaceEeveeBall::
	setvar VAR_TEMP_7, SPECIES_EEVEE_STARTER
	applymovement LOCALID_OAKS_LAB_PROF_OAK, Common_Movement_FaceRight
	waitmovement 0
	return

PW_Partner_EventScript_OakFacePikachuBall::
	setvar VAR_TEMP_7, SPECIES_PIKACHU_STARTER
	applymovement LOCALID_OAKS_LAB_PROF_OAK, Common_Movement_FaceLeft
	waitmovement 0
	return

PW_Partner_EventScript_RemoveEeveeBall::
	removeobject LOCALID_PW_PARTNER_EEVEE_BALL_FR
	setflag FLAG_TEMP_1E
	return

PW_Partner_EventScript_RemovePikachuBall::
	removeobject LOCALID_PW_PARTNER_PIKACHU_BALL_FR
	setflag FLAG_TEMP_1D
	return

@ (after a starter from the table: Oak puts the partners away)
PW_Partner_EventScript_PutAwayFr::
	removeobject LOCALID_PW_PARTNER_PIKACHU_BALL_FR
	removeobject LOCALID_PW_PARTNER_EEVEE_BALL_FR
	setflag FLAG_TEMP_1D
	setflag FLAG_TEMP_1E
	return

PW_Partner_EventScript_NicknameLast::
	getpartysize
	subvar VAR_RESULT, 1
	copyvar VAR_0x8004, VAR_RESULT
	call Common_EventScript_NameReceivedPartyMon
	return

@ from 5,4 to 9,5, facing the table
PW_Partner_Movement_RivalToTable:
	walk_down
	walk_right
	walk_right
	walk_right
	walk_right
	walk_in_place_faster_up
	step_end

@ ---- Elm's lab (Heart & Soul) ----

PW_Partner_EventScript_ElmLabBalls::
	setflag FLAG_TEMP_1D
	setflag FLAG_TEMP_1E
	goto_if_unset FLAG_PW_PARTNERS_SHOWN_JOHTO, PW_Partner_EventScript_Return
	goto_if_ne VAR_NEWBARKTOWN_LABSTATE, 1, PW_Partner_EventScript_Return
	goto_if_set FLAG_JOHTO_GOT_STARTER, PW_Partner_EventScript_Return
	clearflag FLAG_TEMP_1D
	clearflag FLAG_TEMP_1E
	return

@ (Elm, while the player is choosing)
PW_Partner_EventScript_ElmAdmits::
	goto_if_set FLAG_PW_PARTNERS_SHOWN_JOHTO, PW_Partner_EventScript_ElmPartnersShown
	msgbox PW_Partner_Text_ElmAdmits
	closemessage
	applymovement 2, Common_Movement_FaceLeft
	waitmovement 0
	clearflag FLAG_TEMP_1D
	addobject LOCALID_PW_PARTNER_PIKACHU_BALL_HG
	playse SE_BALL_BOUNCE_1
	waitse
	delay 12
	applymovement 2, Common_Movement_FaceRight
	waitmovement 0
	clearflag FLAG_TEMP_1E
	addobject LOCALID_PW_PARTNER_EEVEE_BALL_HG
	playse SE_BALL_BOUNCE_1
	waitse
	delay 12
	faceplayer
	setflag FLAG_PW_PARTNERS_SHOWN_JOHTO
	msgbox PW_Partner_Text_ElmPartners
	release
	end

PW_Partner_EventScript_ElmPartnersShown::
	msgbox PW_Partner_Text_ElmPartnersShown
	release
	end

PW_Partner_EventScript_PikachuBallHg::
	lock
	setvar VAR_TEMP_5, 1
	setvar VAR_TEMP_6, SPECIES_PIKACHU_STARTER
	goto PW_Partner_EventScript_ConfirmHg

PW_Partner_EventScript_EeveeBallHg::
	lock
	setvar VAR_TEMP_5, 2
	setvar VAR_TEMP_6, SPECIES_EEVEE_STARTER
	goto PW_Partner_EventScript_ConfirmHg

PW_Partner_EventScript_ConfirmHg::
	copyvar VAR_TEMP_2, VAR_TEMP_6   @ (Elm's script's PLAYER_STARTER_SPECIES)
	showmonpic VAR_TEMP_6, 10, 3
	playmoncry VAR_TEMP_6, CRY_MODE_NORMAL
	bufferspeciesname STR_VAR_1, VAR_TEMP_6
	msgbox PW_Partner_Text_ElmChoosing, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, NewBarkTown_Lab_Hns_EventScript_DeclinedStarter
	copyvar VAR_0x8004, VAR_TEMP_5
	special PW_PartnerStarterChosen
	goto NewBarkTown_Lab_Hns_EventScript_ChoseStarter

@ (after any starter in Elm's lab: the partners are put away)
PW_Partner_EventScript_PutAwayHg::
	removeobject LOCALID_PW_PARTNER_PIKACHU_BALL_HG
	removeobject LOCALID_PW_PARTNER_EEVEE_BALL_HG
	setflag FLAG_TEMP_1D
	setflag FLAG_TEMP_1E
	return

@ ---- text ----

PW_Partner_Text_OakAdmits:
	.string "OAK: Hm? What is it, {PLAYER}?\p"
	.string "You want to know if those three\n"
	.string "are really all I have?\p"
	.string "…Hahaha! You've caught me out.\p"
	.string "I do have two more POKéMON.\n"
	.string "They're not quite like the others.$"

PW_Partner_Text_OakPartners:
	.string "OAK: A PIKACHU and an EEVEE!\p"
	.string "These two are so fond of people,\n"
	.string "they'd rather stay just as they are,\l"
	.string "by their TRAINER's side, than evolve.\p"
	.string "If one of them suits you better,\n"
	.string "you may take it instead!$"

PW_Partner_Text_OakPartnersShown:
	.string "OAK: One of the three on the table,\n"
	.string "or the PIKACHU or EEVEE on the floor.\p"
	.string "Take whichever you like!$"

PW_Partner_Text_OakChoosing:
	.string "OAK: So, {PLAYER}, you'd like to go\n"
	.string "with this {STR_VAR_1}?$"

PW_Partner_Text_OakOtherForRival:
	.string "OAK: {RIVAL}, then this one is yours.$"

PW_Partner_Text_RivalTakesOther:
	.string "{RIVAL}: Heh, fine by me!\n"
	.string "Mine's way cuter than yours anyway!$"

PW_Partner_Text_ElmAdmits:
	.string "ELM: Hm? Is something wrong?\p"
	.string "…Oh! You want to know if there are\n"
	.string "any others?\p"
	.string "Well, I wasn't going to mention it,\n"
	.string "but I do have two more POKéMON.$"

PW_Partner_Text_ElmPartners:
	.string "ELM: A PIKACHU and an EEVEE!\p"
	.string "They love people so much, they'd\n"
	.string "rather stay by their TRAINER's side\l"
	.string "than evolve.\p"
	.string "You can take one of them instead,\n"
	.string "if you'd like!$"

PW_Partner_Text_ElmPartnersShown:
	.string "ELM: Pick any one you like!\p"
	.string "The three on the table, or the\n"
	.string "PIKACHU or EEVEE!$"

PW_Partner_Text_ElmChoosing:
	.string "ELM: You'll take {STR_VAR_1}?$"
