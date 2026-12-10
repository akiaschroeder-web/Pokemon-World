@ Pokémon World: the Mega Ring in Kanto, Johto, Sinnoh and Unova (src/pw_mega_gifts.c). After the region's
@ 4th badge, the first Pokémon Center heal: a professor's aide walks in with the Mega Ring and the
@ player's starter's Mega Stone. Oak's aide, Elm's aide, Rowan's aide, and Bianca for Professor Juniper.
.set LOCALID_PW_MEGA_AIDE, 0x70

PW_Mega_EventScript_Aide::
	lockall
	special PW_MegaAideSpawn
	copyvar VAR_TEMP_3, VAR_RESULT
	playse SE_DOOR
	delay 16
	sn_walktoplayer LOCALID_PW_MEGA_AIDE
	waitmovement 0
	sn_playerface LOCALID_PW_MEGA_AIDE
	waitmovement 0
	call_if_eq VAR_TEMP_3, 1, PW_Mega_EventScript_AideKanto
	call_if_eq VAR_TEMP_3, 2, PW_Mega_EventScript_AideJohto
	call_if_eq VAR_TEMP_3, 4, PW_Mega_EventScript_AideSinnoh
	call_if_eq VAR_TEMP_3, 5, PW_Mega_EventScript_AideUnova
	giveitem ITEM_MEGA_RING
	setvar VAR_0x8004, 0
	special PW_MegaStarterStones
	copyvar VAR_TEMP_4, VAR_0x8005
	copyvar VAR_TEMP_5, VAR_0x8006
	goto_if_eq VAR_TEMP_4, ITEM_NONE, PW_Mega_EventScript_AideExplain
	msgbox PW_Mega_Text_AideStone, MSGBOX_DEFAULT
	giveitem VAR_TEMP_4
	goto_if_eq VAR_TEMP_5, ITEM_NONE, PW_Mega_EventScript_AideExplain
	giveitem VAR_TEMP_5
PW_Mega_EventScript_AideExplain:
	msgbox PW_Mega_Text_AideExplain, MSGBOX_DEFAULT
	call_if_eq VAR_TEMP_3, 5, PW_Mega_EventScript_AideByeUnova
	call_if_ne VAR_TEMP_3, 5, PW_Mega_EventScript_AideBye
	closemessage
	special PW_MegaAideDoor
	setvar VAR_0x8004, LOCALID_PW_MEGA_AIDE
	setvar VAR_0x8005, 0
	setvar VAR_0x8006, SN_SPEED_NORMAL
	setvar VAR_0x8007, 0
	setvar VAR_0x800A, 0
	special SinnohPathTo
	applymovement LOCALID_PW_MEGA_AIDE, gSinnohMoveBuf0
	waitmovement 0
	playse SE_EXIT
	removeobject LOCALID_PW_MEGA_AIDE
	releaseall
	end

PW_Mega_EventScript_AideKanto:
	msgbox PW_Mega_Text_AideKanto, MSGBOX_DEFAULT
	return
PW_Mega_EventScript_AideJohto:
	msgbox PW_Mega_Text_AideJohto, MSGBOX_DEFAULT
	return
PW_Mega_EventScript_AideSinnoh:
	msgbox PW_Mega_Text_AideSinnoh, MSGBOX_DEFAULT
	return
PW_Mega_EventScript_AideUnova:
	msgbox PW_Mega_Text_AideUnova, MSGBOX_DEFAULT
	return
PW_Mega_EventScript_AideBye:
	msgbox PW_Mega_Text_AideBye, MSGBOX_DEFAULT
	return
PW_Mega_EventScript_AideByeUnova:
	msgbox PW_Mega_Text_AideByeUnova, MSGBOX_DEFAULT
	return

PW_Mega_Text_AideKanto:
	.string "Oh, there you are, {PLAYER}!\n"
	.string "I'm one of PROF. OAK's AIDES.\p"
	.string "The PROFESSOR had a gift sent in\n"
	.string "from another region, and he asked\l"
	.string "me to bring it to you.\p"
	.string "He said four BADGES proves you're\n"
	.string "ready for it. Here you go!$"

PW_Mega_Text_AideJohto:
	.string "Phew, I caught you, {PLAYER}!\n"
	.string "I'm one of PROF. ELM's AIDES.\p"
	.string "A package came to the lab from\n"
	.string "another region, addressed to you!\p"
	.string "The PROFESSOR said four BADGES\n"
	.string "means you're ready. Here!$"

PW_Mega_Text_AideSinnoh:
	.string "{PLAYER}, a moment, please.\n"
	.string "I'm one of PROF. ROWAN's AIDES.\p"
	.string "The PROFESSOR received this from a\n"
	.string "colleague in another region.\p"
	.string "He says a TRAINER with four BADGES\n"
	.string "has earned it. Please, take it.$"

PW_Mega_Text_AideUnova:
	.string "BIANCA: {PLAYER}! Hiii!\n"
	.string "Phew, I ran all the way here!\p"
	.string "Professor JUNIPER got a package\n"
	.string "from another region, and it's for\l"
	.string "YOU! She asked me to bring it.\p"
	.string "Four BADGES already? Wow!\n"
	.string "Here, here!$"

PW_Mega_Text_AideStone:
	.string "Oh, and this came with it.\n"
	.string "It's for your first partner!$"

PW_Mega_Text_AideExplain:
	.string "A POKéMON holding its MEGA STONE can\n"
	.string "MEGA EVOLVE in battle, if its TRAINER\l"
	.string "wears that MEGA RING.\p"
	.string "Only once per battle, though!$"

PW_Mega_Text_AideBye:
	.string "Well, I'd better get back to the lab.\n"
	.string "Good luck out there!$"

PW_Mega_Text_AideByeUnova:
	.string "BIANCA: Okay, mission complete!\n"
	.string "See you later, {PLAYER}!$"
