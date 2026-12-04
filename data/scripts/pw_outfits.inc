@ Pokémon World: the Outfit Case (src/pokemon_world.c lists each character's outfits)
EventScript_PwOutfitCase::
	lockall
	special PW_CountOutfits
	goto_if_lt VAR_RESULT, 2, EventScript_PwOutfitCase_NoOthers
	message EventScript_PwOutfitCase_Text_Which
	waitmessage
	special PW_PushOutfitChoices
	dynmultistack 0, 0, FALSE, 6, FALSE, VAR_0x8004, DYN_MULTICHOICE_CB_NONE
	closemessage
	goto_if_eq VAR_RESULT, MULTI_B_PRESSED, EventScript_PwOutfitCase_End
	goto_if_eq VAR_RESULT, VAR_0x8004, EventScript_PwOutfitCase_End
	playse SE_BIKE_BELL
	special PW_SetOutfit
	waitse
EventScript_PwOutfitCase_End:
	releaseall
	end

EventScript_PwOutfitCase_NoOthers:
	msgbox EventScript_PwOutfitCase_Text_NoOthers, MSGBOX_DEFAULT
	releaseall
	end

EventScript_PwOutfitCase_Text_Which:
	.string "Which outfit will you wear?$"

EventScript_PwOutfitCase_Text_NoOthers:
	.string "There are no other outfits yet.$"
