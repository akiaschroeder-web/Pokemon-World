@ Pokémon World: the Manaphy Egg hidden in the last room of Unova's Abyssal Ruins (the owner's idea). It lies there in
@ both Black's Unova and later Unova, but there is only one: taking it in either clears both (FLAG_PW_MANAPHY_EGG).
@ Phione comes from breeding Manaphy with Ditto, as usual.

PW_Story_EventScript_ManaphyEgg::
	lockall
	msgbox PW_Manaphy_Text_Found, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, PW_Manaphy_EventScript_Leave
	callnative PW_GiveManaphyEgg
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, PW_Manaphy_EventScript_NoRoom
	copyvar VAR_0x800B, VAR_RESULT
	setflag FLAG_PW_MANAPHY_EGG
	removeobject VAR_LAST_TALKED
	playfanfare MUS_OBTAIN_ITEM
	message PW_Manaphy_Text_Got
	waitmessage
	waitfanfare
	waitbuttonpress
	call_if_eq VAR_0x800B, MON_GIVEN_TO_PC, PW_Manaphy_EventScript_SentToPC
	closemessage
	releaseall
	end

PW_Manaphy_EventScript_SentToPC:
	msgbox PW_Manaphy_Text_SentToPC, MSGBOX_DEFAULT
	return

PW_Manaphy_EventScript_NoRoom:
	msgbox PW_Manaphy_Text_NoRoom, MSGBOX_DEFAULT
PW_Manaphy_EventScript_Leave:
	closemessage
	releaseall
	end

PW_Manaphy_Text_Found:
	.string "A strange blue Egg lies hidden here,\n"
	.string "swaying gently with the water.\p"
	.string "Will you take it with you?$"

PW_Manaphy_Text_Got:
	.string "{PLAYER} obtained a mysterious Egg!$"

PW_Manaphy_Text_SentToPC:
	.string "Your party is full, so the Egg was\n"
	.string "sent to a Box.$"

PW_Manaphy_Text_NoRoom:
	.string "Your party and Boxes are full.\n"
	.string "You left the Egg where it was.$"
