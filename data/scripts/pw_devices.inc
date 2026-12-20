@ Pokémon World: the START menu's DEVICES (src/pw_devices.c), the contacts (src/pw_calls.c, src/data/pw_contacts.h)

	.set DEVICE_POKEGEAR, 0
	.set DEVICE_POKENAV, 1
	.set DEVICE_POKETCH, 2
	.set DEVICE_XTRANSCEIVER, 3
	.set DEVICE_HOLO_CASTER, 4
	.set DEVICE_ROTOM_PHONE, 5
	.set DEVICE_COUNT, 6
	.set DEVICES_CALLS, 20
	.set DEVICES_CLOSE, 99

	.macro pushdevice device:req, text:req
	setvar VAR_0x8004, \device
	specialvar VAR_RESULT, PW_HasDevice
	goto_if_eq VAR_RESULT, FALSE, PwDevices_Lacks\@
	dynmultipush \text, \device
PwDevices_Lacks\@:
	.endm

EventScript_PwDevices::
	lockall
PwDevices_Menu:
	pushdevice DEVICE_POKEGEAR, PwDevices_Text_Pokegear
	pushdevice DEVICE_POKENAV, PwDevices_Text_Pokenav
	pushdevice DEVICE_POKETCH, PwDevices_Text_Poketch
	pushdevice DEVICE_XTRANSCEIVER, PwDevices_Text_Xtransceiver
	pushdevice DEVICE_HOLO_CASTER, PwDevices_Text_HoloCaster
	pushdevice DEVICE_ROTOM_PHONE, PwDevices_Text_RotomPhone
	dynmultipush PwDevices_Text_Calls, DEVICES_CALLS
	dynmultipush PwDevices_Text_Close, DEVICES_CLOSE
	dynmultistack 16, 0, FALSE, 8, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case DEVICE_POKEGEAR, PwDevices_Pokegear
	case DEVICE_POKENAV, PwDevices_Pokenav
	case DEVICE_POKETCH, PwDevices_Poketch
	case DEVICE_XTRANSCEIVER, PwDevices_Xtransceiver
	case DEVICE_HOLO_CASTER, PwDevices_HoloCaster
	case DEVICE_ROTOM_PHONE, PwDevices_RotomPhone
	case DEVICES_CALLS, PwDevices_Calls
	releaseall
	end

@ ---- which device calls come through on
PwDevices_Calls:
	specialvar VAR_0x8005, PW_GetCallDevice
	call PwDevices_BufferDevice
	message PwDevices_Text_CallsComeOn
	waitmessage
	dynmultipush PwDevices_Text_ByRegion, DEVICE_COUNT
	pushdevice DEVICE_POKEGEAR, PwDevices_Text_Pokegear
	pushdevice DEVICE_POKENAV, PwDevices_Text_Pokenav
	pushdevice DEVICE_POKETCH, PwDevices_Text_Poketch
	pushdevice DEVICE_XTRANSCEIVER, PwDevices_Text_Xtransceiver
	pushdevice DEVICE_HOLO_CASTER, PwDevices_Text_HoloCaster
	pushdevice DEVICE_ROTOM_PHONE, PwDevices_Text_RotomPhone
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_gt VAR_RESULT, DEVICE_COUNT, PwDevices_CallsKept
	copyvar VAR_0x8004, VAR_RESULT
	copyvar VAR_0x8005, VAR_RESULT
	special PW_SetCallDevice
	call PwDevices_BufferDevice
	msgbox PwDevices_Text_CallsSet, MSGBOX_DEFAULT
PwDevices_CallsKept:
	closemessage
	goto PwDevices_Menu

PwDevices_BufferDevice:
	switch VAR_0x8005
	case DEVICE_POKEGEAR, PwDevices_BufferPokegear
	case DEVICE_POKENAV, PwDevices_BufferPokenav
	case DEVICE_POKETCH, PwDevices_BufferPoketch
	case DEVICE_XTRANSCEIVER, PwDevices_BufferXtransceiver
	case DEVICE_HOLO_CASTER, PwDevices_BufferHoloCaster
	case DEVICE_ROTOM_PHONE, PwDevices_BufferRotomPhone
	bufferstring STR_VAR_1, PwDevices_Text_EachRegions
	return
PwDevices_BufferPokegear:
	bufferstring STR_VAR_1, PwDevices_Text_Pokegear
	return
PwDevices_BufferPokenav:
	bufferstring STR_VAR_1, PwDevices_Text_Pokenav
	return
PwDevices_BufferPoketch:
	bufferstring STR_VAR_1, PwDevices_Text_Poketch
	return
PwDevices_BufferXtransceiver:
	bufferstring STR_VAR_1, PwDevices_Text_Xtransceiver
	return
PwDevices_BufferHoloCaster:
	bufferstring STR_VAR_1, PwDevices_Text_HoloCaster
	return
PwDevices_BufferRotomPhone:
	bufferstring STR_VAR_1, PwDevices_Text_RotomPhone
	return

@ ---- a device's contacts (VAR_0x8004)
PwDevices_Contacts:
	copyvar VAR_0x8006, VAR_0x8004
	specialvar VAR_RESULT, PW_CountContacts
	goto_if_eq VAR_RESULT, 0, PwDevices_NoContacts
	special PW_PushContacts
	dynmultipush PwDevices_Text_Close, DEVICES_CLOSE
	dynmultistack 14, 0, FALSE, 7, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	goto_if_ge VAR_RESULT, DEVICES_CLOSE, PwDevices_Menu
	copyvar VAR_0x8005, VAR_RESULT
	special PW_CallContact
	waitmessage
	releaseall
	end

PwDevices_NoContacts:
	msgbox PwDevices_Text_NoContacts, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Menu

@ ---- a Trainer's random call, on the Xtransceiver or the Holo Caster (PW_StartTrainerCall)
PW_EventScript_TrainerCall::
	lockall
	callnative PW_TrainerCall
	waitmessage
	releaseall
	end

@ ---- the PokéNav
PwDevices_Pokenav:
	setvar VAR_0x8004, 0
	fadescreen FADE_TO_BLACK
	special PW_OpenNav
	releaseall
	end

@ ---- the Pokégear: its map, its phone, and the radio with Goldenrod's Radio Card
PwDevices_Pokegear:
	dynmultipush PwDevices_Text_Map, 0
	dynmultipush PwDevices_Text_Phone, 1
	call_if_set FLAG_ENABLE_RADIO, PwDevices_PushRadio
	dynmultipush PwDevices_Text_Clock, 3
	dynmultipush PwDevices_Text_Close, DEVICES_CLOSE
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 0, PwDevices_Map
	case 1, PwDevices_PokegearPhone
	case 2, PwDevices_Radio
	case 3, PwDevices_PokegearClock
	goto PwDevices_Menu

PwDevices_PushRadio:
	dynmultipush PwDevices_Text_Radio, 2
	return

PwDevices_PokegearPhone:
	setvar VAR_0x8004, DEVICE_POKEGEAR
	goto PwDevices_Contacts

PwDevices_PokegearClock:
	setvar VAR_0x8004, 0
	special PW_PoketchApp
	msgbox PwDevices_Text_Watch, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Pokegear

PwDevices_Map:
	special PW_ShowHereOnMap
	fadescreen FADE_TO_BLACK
	special FieldShowRegionMap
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
	dynmultichoice 13, 0, FALSE, 7, 0, DYN_MULTICHOICE_CB_NONE, PwDevices_Text_AppWatch, PwDevices_Text_AppPedometer, PwDevices_Text_AppParty, PwDevices_Text_AppMap, PwDevices_Text_AppFriendship, PwDevices_Text_AppDaycare, PwDevices_Text_AppCoin, PwDevices_Text_Close
	switch VAR_RESULT
	case 0, PwDevices_Watch
	case 1, PwDevices_Pedometer
	case 2, PwDevices_Party
	case 3, PwDevices_Map
	case 4, PwDevices_Friendship
	case 5, PwDevices_Daycare
	case 6, PwDevices_Coin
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

PwDevices_Party:
	setvar VAR_0x8004, 4
	special PW_PoketchApp
	goto_if_eq VAR_RESULT, 0, PwDevices_Poketch
	msgbox gStringVar4, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_Poketch

PwDevices_Daycare:
	setvar VAR_0x8004, 5
	special PW_PoketchApp
	msgbox gStringVar4, MSGBOX_DEFAULT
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

@ ---- the Xtransceiver and the Holo Caster: their contacts
PwDevices_Xtransceiver:
	setvar VAR_0x8004, DEVICE_XTRANSCEIVER
	specialvar VAR_RESULT, PW_CountContacts
	goto_if_eq VAR_RESULT, 0, PwDevices_NoContacts
	special PW_OpenXtransContacts
	waitmessage
	goto_if_eq VAR_RESULT, FALSE, PwDevices_Menu
	releaseall
	end

PwDevices_HoloCaster:
	setvar VAR_0x8004, DEVICE_HOLO_CASTER
	goto PwDevices_Contacts

@ ---- the Rotom Phone: the map, the phone, the Pokédex and the PC's Boxes
PwDevices_RotomPhone:
	dynmultipush PwDevices_Text_Map, 0
	dynmultipush PwDevices_Text_Phone, 1
	call_if_set FLAG_SYS_POKEDEX_GET, PwDevices_PushPokedex
	dynmultipush PwDevices_Text_Clock, 3
	dynmultipush PwDevices_Text_Close, DEVICES_CLOSE
	dynmultistack 16, 0, FALSE, 6, FALSE, 0, DYN_MULTICHOICE_CB_NONE
	switch VAR_RESULT
	case 0, PwDevices_Map
	case 1, PwDevices_RotomPhoneCall
	case 2, PwDevices_Pokedex
	case 3, PwDevices_RotomPhoneClock
	goto PwDevices_Menu

PwDevices_PushPokedex:
	dynmultipush PwDevices_Text_Pokedex, 2
	return

PwDevices_RotomPhoneCall:
	setvar VAR_0x8004, DEVICE_ROTOM_PHONE
	goto PwDevices_Contacts

PwDevices_Pokedex:
	fadescreen FADE_TO_BLACK
	special PW_OpenDex
	releaseall
	end

PwDevices_RotomPhoneClock:
	setvar VAR_0x8004, 0
	special PW_PoketchApp
	msgbox PwDevices_Text_Watch, MSGBOX_DEFAULT
	closemessage
	goto PwDevices_RotomPhone

PwDevices_Text_Pokegear:
	.string "POKéGEAR$"
PwDevices_Text_Pokenav:
	.string "POKéNAV$"
PwDevices_Text_Poketch:
	.string "POKéTCH$"
PwDevices_Text_Xtransceiver:
	.string "XTRANSCEIVER$"
PwDevices_Text_HoloCaster:
	.string "HOLO CASTER$"
PwDevices_Text_RotomPhone:
	.string "ROTOM PHONE$"
PwDevices_Text_Calls:
	.string "CALLS$"
PwDevices_Text_Close:
	.string "CLOSE$"
PwDevices_Text_ByRegion:
	.string "BY REGION$"
PwDevices_Text_EachRegions:
	.string "each region's own device$"
PwDevices_Text_CallsComeOn:
	.string "Which device should calls ring on?\n"
	.string "Now: {STR_VAR_1}.$"
PwDevices_Text_CallsSet:
	.string "Calls will now ring on\n"
	.string "{STR_VAR_1}.$"
PwDevices_Text_NoContacts:
	.string "There's nobody to call yet.$"
PwDevices_Text_Map:
	.string "MAP$"
PwDevices_Text_Phone:
	.string "PHONE$"
PwDevices_Text_Radio:
	.string "RADIO$"
PwDevices_Text_Clock:
	.string "CLOCK$"
PwDevices_Text_Pokedex:
	.string "POKéDEX$"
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
PwDevices_Text_AppParty:
	.string "PARTY STATUS$"
PwDevices_Text_AppMap:
	.string "MARKING MAP$"
PwDevices_Text_AppFriendship:
	.string "FRIENDSHIP$"
PwDevices_Text_AppDaycare:
	.string "DAY CARE$"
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
