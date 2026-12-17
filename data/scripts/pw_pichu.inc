@ Pokémon World: the Pichu events at Ilex Forest's shrine (the shrine's sign runs this first: story_world.py
@ BG_WRAPS). A Pichu leading the party draws the white Pichu out of the shrine (the owner's design: SPECIES_PICHU_WHITE,
@ tools/pokemon_world/white_pikachu.py); then, as with HeartGold and SoulSilver's special Pichu, the white Pichu leading
@ the party draws out a Spiky-eared Pichu (Lv 30, its moves from the original event). The player keeps both. C: PW_PichuShrineLead, PW_PichuShrineMoves (src/pw_forms.c). Anything else: the shrine's own script.

PW_Story_EventScript_IlexShrine::
	callnative PW_PichuShrineLead
	goto_if_eq VAR_RESULT, 1, PW_Story_EventScript_IlexWhite
	goto_if_eq VAR_RESULT, 2, PW_Story_EventScript_IlexSpiky
	goto IlexForest_Hns_EventScript_Shrine

PW_Story_EventScript_IlexSpiky::
	lock
	msgbox PW_Pichu_Text_SpikyReacts, MSGBOX_DEFAULT
	closemessage
	playse SE_M_PETAL_DANCE
	fadescreenspeed FADE_TO_WHITE, 2
	delay 20
	fadescreenspeed FADE_FROM_WHITE, 2
	playmoncry SPECIES_PICHU_SPIKY_EARED, CRY_MODE_ENCOUNTER
	waitmoncry
	msgbox PW_Pichu_Text_SpikyAppears, MSGBOX_DEFAULT
	closemessage
	setwildbattle SPECIES_PICHU_SPIKY_EARED, 30
	callnative PW_PichuShrineMoves
	dowildbattle
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_IlexSpikyCaught
	msgbox PW_Pichu_Text_SpikyGone, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_IlexSpikyCaught::
	setflag FLAG_PW_PICHU_SPIKY_CAUGHT
	msgbox PW_Pichu_Text_SpikyCaught, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_IlexWhite::
	lock
	msgbox PW_Pichu_Text_WhiteReacts, MSGBOX_DEFAULT
	closemessage
	playse SE_M_PETAL_DANCE
	fadescreenspeed FADE_TO_WHITE, 4
	delay 40
	fadescreenspeed FADE_FROM_WHITE, 4
	playmoncry SPECIES_PICHU_WHITE, CRY_MODE_ENCOUNTER
	waitmoncry
	msgbox PW_Pichu_Text_WhiteAppears, MSGBOX_DEFAULT
	closemessage
	setwildbattle SPECIES_PICHU_WHITE, 30
	callnative PW_PichuShrineMoves
	dowildbattle
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_IlexWhiteCaught
	msgbox PW_Pichu_Text_WhiteGone, MSGBOX_DEFAULT
	release
	end

PW_Story_EventScript_IlexWhiteCaught::
	setflag FLAG_PW_PICHU_WHITE_CAUGHT
	msgbox PW_Pichu_Text_WhiteCaught, MSGBOX_DEFAULT
	release
	end

PW_Pichu_Text_SpikyReacts:
	.string "The white Pichu is staring at the\n"
	.string "shrine…\p"
	.string "It's calling out to something!$"

PW_Pichu_Text_SpikyAppears:
	.string "A Pichu with a spiky ear jumped out\n"
	.string "from behind the shrine!$"

PW_Pichu_Text_SpikyGone:
	.string "The Spiky-eared Pichu slipped back\n"
	.string "behind the shrine…$"

PW_Pichu_Text_SpikyCaught:
	.string "The white Pichu and the Spiky-eared\n"
	.string "Pichu are chattering happily.$"

PW_Pichu_Text_WhiteReacts:
	.string "Pichu is staring at the shrine…\p"
	.string "The air around the shrine is turning\n"
	.string "cold and pale…$"

PW_Pichu_Text_WhiteAppears:
	.string "A ghostly white Pichu drifted out\n"
	.string "from the shrine!$"

PW_Pichu_Text_WhiteGone:
	.string "The white Pichu faded back into\n"
	.string "the shrine…$"

PW_Pichu_Text_WhiteCaught:
	.string "Pichu and the white Pichu are\n"
	.string "touching noses.$"
