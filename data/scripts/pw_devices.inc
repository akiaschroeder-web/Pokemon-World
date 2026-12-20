@ Pokémon World: the START menu's DEVICES (src/pw_devices.c)

	.set DEVICE_POKEGEAR, 0
	.set DEVICE_POKENAV, 1
	.set DEVICE_POKETCH, 2
	.set DEVICE_XTRANSCEIVER, 3

EventScript_PwDevices::
	lockall
PwDevices_Menu:
	setvar VAR_0x8004, DEVICE_POKEGEAR
	specialvar VAR_RESULT, PW_HasDevice
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushPokegear
	setvar VAR_0x8004, DEVICE_POKENAV
	specialvar VAR_RESULT, PW_HasDevice
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushPokenav
	setvar VAR_0x8004, DEVICE_POKETCH
	specialvar VAR_RESULT, PW_HasDevice
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushPoketch
	setvar VAR_0x8004, DEVICE_XTRANSCEIVER
	specialvar VAR_RESULT, PW_HasDevice
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushXtransceiver
	dynmultipush PwDevices_Text_Close, 9
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case DEVICE_POKEGEAR, PwDevices_Pokegear
	case DEVICE_POKENAV, PwDevices_Pokenav
	case DEVICE_POKETCH, PwDevices_Poketch
	case DEVICE_XTRANSCEIVER, PwDevices_Xtransceiver
	releaseall
	end

PwDevices_PushPokegear:
	dynmultipush PwDevices_Text_Pokegear, DEVICE_POKEGEAR
	return

PwDevices_PushPokenav:
	dynmultipush PwDevices_Text_Pokenav, DEVICE_POKENAV
	return

PwDevices_PushPoketch:
	dynmultipush PwDevices_Text_Poketch, DEVICE_POKETCH
	return

PwDevices_PushXtransceiver:
	dynmultipush PwDevices_Text_Xtransceiver, DEVICE_XTRANSCEIVER
	return

@ ---- the PokéNav
PwDevices_Pokenav:
	setvar VAR_0x8004, 0
	fadescreen FADE_TO_BLACK
	special PW_OpenNav
	releaseall
	end

@ ---- the Pokégear: its map, its phone (the numbers registered), and the radio with Goldenrod's Radio Card
PwDevices_Pokegear:
	dynmultipush PwDevices_Text_Map, 0
	dynmultipush PwDevices_Text_Phone, 1
	call_if_set FLAG_ENABLE_RADIO, PwDevices_PushRadio
	dynmultipush PwDevices_Text_Close, 9
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 0, PwDevices_Map
	case 1, PwDevices_Phone
	case 2, PwDevices_Radio
	goto PwDevices_Menu

PwDevices_PushRadio:
	dynmultipush PwDevices_Text_Radio, 2
	return

PwDevices_Map:
	special PW_ShowHereOnMap
	fadescreen FADE_TO_BLACK
	special FieldShowRegionMap
	releaseall
	end

PwDevices_Phone:
	setvar VAR_0x8004, 1
	fadescreen FADE_TO_BLACK
	special PW_OpenNav
	releaseall
	end

PwDevices_Radio:
	dynmultichoice 13, 0, FALSE, 4, 0, DYN_MULTICHOICE_CB_NONE, PwDevices_Text_RadioOak, PwDevices_Text_RadioFlute, PwDevices_Text_RadioUnown, PwDevices_Text_RadioOff
	switch VAR_RESULT
	case 0, PwDevices_RadioOak
	case 1, PwDevices_RadioFlute
	case 2, PwDevices_RadioUnown
	case 3, PwDevices_RadioOff
	goto PwDevices_Menu

PwDevices_RadioOak:
	playbgm MUS_HG_RADIO_OAK, FALSE
	msgbox PwDevices_Text_OnRadioOak, MSGBOX_DEFAULT
	releaseall
	end

PwDevices_RadioFlute:
	playbgm MUS_HG_RADIO_POKE_FLUTE, FALSE
	msgbox PwDevices_Text_OnRadioFlute, MSGBOX_DEFAULT
	releaseall
	end

PwDevices_RadioUnown:
	playbgm MUS_HG_RADIO_UNOWN, FALSE
	msgbox PwDevices_Text_OnRadioUnown, MSGBOX_DEFAULT
	releaseall
	end

PwDevices_RadioOff:
	fadedefaultbgm
	releaseall
	end

@ ---- the Pokétch's apps
PwDevices_Poketch:
	dynmultichoice 13, 0, FALSE, 6, 0, DYN_MULTICHOICE_CB_NONE, PwDevices_Text_AppWatch, PwDevices_Text_AppPedometer, PwDevices_Text_AppMap, PwDevices_Text_AppFriendship, PwDevices_Text_AppCoin, PwDevices_Text_Close
	switch VAR_RESULT
	case 0, PwDevices_Watch
	case 1, PwDevices_Pedometer
	case 2, PwDevices_Map
	case 3, PwDevices_Friendship
	case 4, PwDevices_Coin
	goto PwDevices_Menu

PwDevices_Watch:
	setvar VAR_0x8004, 0
	special PW_PoketchApp
	msgbox PwDevices_Text_Watch, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Pedometer:
	setvar VAR_0x8004, 1
	special PW_PoketchApp
	msgbox PwDevices_Text_Pedometer, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Coin:
	setvar VAR_0x8004, 2
	special PW_PoketchApp
	call_if_eq VAR_RESULT, 0, PwDevices_CoinHeads
	call_if_eq VAR_RESULT, 1, PwDevices_CoinTails
	closemessage
	goto PwDevices_Poketch

PwDevices_CoinHeads:
	msgbox PwDevices_Text_CoinHeads, MSGBOX_DEFAULT
	setvar VAR_RESULT, 9
	return

PwDevices_CoinTails:
	msgbox PwDevices_Text_CoinTails, MSGBOX_DEFAULT
	return

PwDevices_Friendship:
	getpartysize
	goto_if_eq VAR_RESULT, 0, PwDevices_Poketch
	setvar VAR_0x8004, 3
	special PW_PoketchApp
	switch VAR_RESULT
	case 0, PwDevices_Friendship0
	case 1, PwDevices_Friendship1
	case 2, PwDevices_Friendship2
	msgbox PwDevices_Text_Friendship3, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Friendship0:
	msgbox PwDevices_Text_Friendship0, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Friendship1:
	msgbox PwDevices_Text_Friendship1, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Friendship2:
	msgbox PwDevices_Text_Friendship2, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

@ ---- the Xtransceiver: Unova's friends, once met
PwDevices_Xtransceiver:
	checkmet CHAR_CHEREN
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushCheren
	checkmet CHAR_BIANCA
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushBianca
	checkmet CHAR_JUNIPER
	call_if_eq VAR_RESULT, TRUE, PwDevices_PushJuniper
	dynmultipush PwDevices_Text_Close, 9
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	copyvar VAR_0x8005, VAR_RESULT
	special PW_XtransceiverCall
	switch VAR_0x8005
	case 0, PwDevices_CallCheren
	case 1, PwDevices_CallBianca
	case 2, PwDevices_CallJuniper
	goto PwDevices_Menu

PwDevices_PushCheren:
	dynmultipush PwDevices_Text_Cheren, 0
	return

PwDevices_PushBianca:
	dynmultipush PwDevices_Text_Bianca, 1
	return

PwDevices_PushJuniper:
	dynmultipush PwDevices_Text_Juniper, 2
	return

PwDevices_CallCheren:
	playse SE_POKENAV_CALL
	waitse
	switch VAR_RESULT
	case 1, PwDevices_CallCheren1
	case 2, PwDevices_CallCheren2
	msgbox PwDevices_Text_CherenCall0, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallCheren1:
	msgbox PwDevices_Text_CherenCall1, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallCheren2:
	msgbox PwDevices_Text_CherenCall2, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallBianca:
	playse SE_POKENAV_CALL
	waitse
	switch VAR_RESULT
	case 1, PwDevices_CallBianca1
	case 2, PwDevices_CallBianca2
	msgbox PwDevices_Text_BiancaCall0, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallBianca1:
	msgbox PwDevices_Text_BiancaCall1, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallBianca2:
	msgbox PwDevices_Text_BiancaCall2, MSGBOX_DEFAULT
	goto PwDevices_HangUp

PwDevices_CallJuniper:
	playse SE_POKENAV_CALL
	waitse
	msgbox PwDevices_Text_JuniperCall, MSGBOX_DEFAULT
PwDevices_HangUp:
	closemessage
	playse SE_POKENAV_HANG_UP
	waitse
	releaseall
	end

PwDevices_Text_Pokegear:
	.string "POKéGEAR$"
PwDevices_Text_Pokenav:
	.string "POKéNAV$"
PwDevices_Text_Poketch:
	.string "POKéTCH$"
PwDevices_Text_Xtransceiver:
	.string "XTRANSCEIVER$"
PwDevices_Text_Close:
	.string "CLOSE$"
PwDevices_Text_Map:
	.string "MAP$"
PwDevices_Text_Phone:
	.string "PHONE$"
PwDevices_Text_Radio:
	.string "RADIO$"
PwDevices_Text_RadioOak:
	.string "POKéMON TALK$"
PwDevices_Text_RadioFlute:
	.string "POKé FLUTE$"
PwDevices_Text_RadioUnown:
	.string "?????$"
PwDevices_Text_RadioOff:
	.string "TURN OFF$"
PwDevices_Text_OnRadioOak:
	.string "It's tuned to PROF. OAK's\n"
	.string "POKéMON TALK.$"
PwDevices_Text_OnRadioFlute:
	.string "It's tuned to the POKé FLUTE\n"
	.string "channel.$"
PwDevices_Text_OnRadioUnown:
	.string "It's picking up a strange broadcast…$"
PwDevices_Text_AppWatch:
	.string "WATCH$"
PwDevices_Text_AppPedometer:
	.string "PEDOMETER$"
PwDevices_Text_AppMap:
	.string "MARKING MAP$"
PwDevices_Text_AppFriendship:
	.string "FRIENDSHIP$"
PwDevices_Text_AppCoin:
	.string "COIN TOSS$"
PwDevices_Text_Watch:
	.string "It's {STR_VAR_1}:{STR_VAR_2}.$"
PwDevices_Text_Pedometer:
	.string "You've walked {STR_VAR_1} steps.$"
PwDevices_Text_CoinHeads:
	.string "The coin landed heads up!$"
PwDevices_Text_CoinTails:
	.string "The coin landed tails up!$"
PwDevices_Text_Friendship0:
	.string "{STR_VAR_1} keeps its distance.$"
PwDevices_Text_Friendship1:
	.string "{STR_VAR_1} is getting used to you.$"
PwDevices_Text_Friendship2:
	.string "{STR_VAR_1} likes you a lot.$"
PwDevices_Text_Friendship3:
	.string "{STR_VAR_1} adores you!$"
PwDevices_Text_Cheren:
	.string "CHEREN$"
PwDevices_Text_Bianca:
	.string "BIANCA$"
PwDevices_Text_Juniper:
	.string "PROF. JUNIPER$"
PwDevices_Text_CherenCall0:
	.string "Cheren: {PLAYER}. What is it?\p"
	.string "Gym Badges from Unova: {STR_VAR_1}.\n"
	.string "I'm keeping count, you know.\p"
	.string "I won't be left behind.\n"
	.string "See you at the next Gym.$"
PwDevices_Text_CherenCall1:
	.string "Cheren: Even the one who beat the\n"
	.string "League still calls me?\p"
	.string "I'm training on Victory Road. I want\n"
	.string "to know what I'm getting strong for.$"
PwDevices_Text_CherenCall2:
	.string "Cheren: {PLAYER}, hello. I'm between\n"
	.string "lessons at the Trainers' School.\p"
	.string "Teaching suits me better than I\n"
	.string "expected. Come by Aspertia Gym.$"
PwDevices_Text_BiancaCall0:
	.string "Bianca: Heeey, {PLAYER}!\n"
	.string "I can see you! Can you see me?\p"
	.string "We should battle the next time\n"
	.string "we run into each other, okay?$"
PwDevices_Text_BiancaCall1:
	.string "Bianca: {PLAYER}! I'm helping out at\n"
	.string "Professor Juniper's lab now!\p"
	.string "There's so, so much to learn!$"
PwDevices_Text_BiancaCall2:
	.string "Bianca: Oh, {PLAYER}! I'm out doing\n"
	.string "fieldwork for the professor.\p"
	.string "If you find any rare Pokémon,\n"
	.string "you have to tell me, okay?$"
PwDevices_Text_JuniperCall:
	.string "Prof. Juniper: Hi, {PLAYER}!\n"
	.string "How's your Pokédex coming along?\p"
	.string "You've caught {STR_VAR_2} kinds of Pokémon\n"
	.string "so far. That's wonderful!\p"
	.string "Keep it up, okay?$"
