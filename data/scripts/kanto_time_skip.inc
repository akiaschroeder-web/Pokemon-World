@ Pokémon World: Kanto's time skip. Becoming Johto's Champion (Heart & Soul's first Hall of Fame,
@ PokemonLeague_HallOfFame_Hns) ends FireRed's Kanto: from now on there is only the Gold/Silver-era
@ ("3 years later") Kanto, whether or not FireRed's Kanto story was played. Warps into FireRed's
@ Kanto are redirected by src/kanto_time_skip.c; Heart & Soul's later-Kanto set-up runs here.
@ Also run by the debug menu (Flags & Vars: Kanto time skip).
EventScript_PwKantoTimeSkip::
	setflag FLAG_PW_KANTO_TIME_SKIP
	callnative KantoTimeSkip_Native_FixSavedWarps
	call SSAqua_1F_Hns_EventScript_KantoFlagHeap
	return

@ Pokémon World: at Johto's Hall of Fame the player chooses whether to go on to the Kanto of three
@ years later (the "Region Entry Story Map" doc, Q6). No keeps FireRed's Kanto as it is; the question
@ comes again at the next Johto Hall of Fame.
EventScript_PwAskKantoTimeSkip::
	goto_if_set FLAG_PW_KANTO_TIME_SKIP, EventScript_PwAskKantoTimeSkip_Done
	msgbox EventScript_PwAskKantoTimeSkip_Text_Ask, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, EventScript_PwAskKantoTimeSkip_No
	msgbox EventScript_PwAskKantoTimeSkip_Text_Yes, MSGBOX_DEFAULT
	closemessage
	call EventScript_PwKantoTimeSkip
	return

EventScript_PwAskKantoTimeSkip_No::
	msgbox EventScript_PwAskKantoTimeSkip_Text_No, MSGBOX_DEFAULT
	closemessage
EventScript_PwAskKantoTimeSkip_Done::
	return

EventScript_PwAskKantoTimeSkip_Text_Ask:
	.string "Beyond JOHTO lies KANTO.\p"
	.string "Will you go on to the KANTO of\n"
	.string "three years from now?\p"
	.string "The KANTO of today, and anything\n"
	.string "still unfinished there, will be left\l"
	.string "behind for good.$"

EventScript_PwAskKantoTimeSkip_Text_Yes:
	.string "Time moves on…\p"
	.string "Three years later, KANTO awaits.$"

EventScript_PwAskKantoTimeSkip_Text_No:
	.string "KANTO stays as it is today.\p"
	.string "You can choose again the next time\n"
	.string "you enter JOHTO's HALL OF FAME.$"

Debug_EventScript_PwKantoTimeSkip::
	call EventScript_PwKantoTimeSkip
	end

@ Pokémon World: the Sevii Islands for a player who never played FireRed's Sevii story (e.g. one
@ who started in Johto). FireRed's Bill takes you from Cinnabar to One Island, where you get the
@ Tri-Pass and his Meteorite to deliver (VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F 0 -> 1). After
@ the time skip that scene can't happen, so Heart & Soul's Bill (Goldenrod) starts it here, at
@ state 1; FireRed's Sevii story then goes on as usual (Meteorite, Celio's Ruby and Sapphire,
@ Rainbow Pass). Called at the start of Bill's talk script (import_hns.py pw_script_patches).
EventScript_PwBillSeviiOffer::
	goto_if_unset FLAG_PW_KANTO_TIME_SKIP, EventScript_PwBillSeviiOffer_No
	goto_if_ne VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F, 0, EventScript_PwBillSeviiOffer_No
	msgbox EventScript_PwBillSeviiOffer_Text_Celio, MSGBOX_DEFAULT
	giveitem ITEM_TRI_PASS
	giveitem ITEM_METEORITE
	setflag FLAG_SYS_SEVII_MAP_123
	setvar VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F, 1
	msgbox EventScript_PwBillSeviiOffer_Text_Ferry, MSGBOX_DEFAULT
	closemessage
	release
	end

EventScript_PwBillSeviiOffer_No::
	return

EventScript_PwBillSeviiOffer_Text_Celio:
	.string "BILL: Oh, hey, {PLAYER}!\n"
	.string "Got a minute? I've got a favor to ask.\p"
	.string "My pal CELIO runs the POKéMON CENTER\n"
	.string "on ONE ISLAND, in the SEVII ISLANDS.\p"
	.string "We're linking his PC network up with\n"
	.string "mine, and he needs this METEORITE.\l"
	.string "Could you take it to him for me?\p"
	.string "Here, this TRI-PASS gets you on the\n"
	.string "SEAGALLOP ferries.$"

EventScript_PwBillSeviiOffer_Text_Ferry:
	.string "The SEAGALLOP leaves from VERMILION's\n"
	.string "harbor. I'll meet you on ONE ISLAND!$"
