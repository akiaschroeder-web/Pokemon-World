@ Pokémon World: the Pichu events at Ilex Forest's shrine (the shrine's sign runs this first: story_world.py
@ BG_WRAPS). Read from the front with a Pichu leading the party, the Pichu comes out of its ball and calls at the
@ shrine, and the white Pichu (the owner's design: SPECIES_PICHU_WHITE, tools/pokemon_world/white_pikachu.py) fades
@ in beside it. With the white Pichu leading, the Spiky-eared Pichu (Lv 30, the original event's moves) jumps out
@ from behind the shrine, as in HeartGold and SoulSilver. The player keeps both. The actors are story_world.py's
@ PICHU_* scene people; C: PW_PichuShrineLead, PW_PichuShrineMoves (src/pw_forms.c). Anything else: the shrine's
@ own script.

PW_Story_EventScript_IlexShrine::
	callnative PW_PichuShrineLead
	goto_if_eq VAR_RESULT, 1, PW_Story_EventScript_IlexWhite
	goto_if_eq VAR_RESULT, 2, PW_Story_EventScript_IlexSpiky
	goto IlexForest_Hns_EventScript_Shrine

@ ---------------------------------------------------------------- the white Pichu
PW_Story_EventScript_IlexWhite::
	lockall
	hidefollower
	setvar VAR_0x8004, LOCALID_PW_STORY_PICHU_LEAD
	special PW_ShadowPlaceBeside
	addobject LOCALID_PW_STORY_PICHU_LEAD
	applymovement LOCALID_PW_STORY_PICHU_LEAD, PW_Pichu_Movement_OutOfBall
	waitmovement 0
	playmoncry SPECIES_PICHU, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_PICHU_LEAD, PW_Pichu_Movement_Calls
	waitmovement 0
	waitmoncry
	@ the shrine answers: the air turns cold and pale
	playse SE_M_CONFUSE_RAY
	call PW_Pichu_EventScript_PaleFlash
	waitse
	addobject LOCALID_PW_STORY_PICHU_WHITE
	playse SE_M_HAZE
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_FadeIn
	waitmovement 0
	waitse
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_PICHU_LEAD, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_WhiteComes
	waitmovement 0
	applymovement LOCALID_PW_STORY_PICHU_LEAD, Common_Movement_FaceUp
	waitmovement 0
	playmoncry SPECIES_PICHU_WHITE, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_Hop
	waitmovement 0
	waitmoncry
	msgbox PW_Pichu_Text_WhiteAppears, MSGBOX_DEFAULT
	closemessage
	setwildbattle SPECIES_PICHU_WHITE, 30
	callnative PW_PichuShrineMoves
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_IlexWhiteCaught
	playse SE_M_HAZE
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_FadeOut
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_WHITE
	msgbox PW_Pichu_Text_WhiteGone, MSGBOX_DEFAULT
	closemessage
	goto PW_Pichu_EventScript_LeadBack

PW_Story_EventScript_IlexWhiteCaught::
	setflag FLAG_PW_PICHU_WHITE_CAUGHT
	call PW_Pichu_EventScript_Greet
	msgbox PW_Pichu_Text_WhiteCaught, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_IntoBall
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_WHITE
	goto PW_Pichu_EventScript_LeadBack

@ ---------------------------------------------------------------- the Spiky-eared Pichu
PW_Story_EventScript_IlexSpiky::
	lockall
	hidefollower
	setvar VAR_0x8004, LOCALID_PW_STORY_PICHU_LEAD_WHITE
	special PW_ShadowPlaceBeside
	addobject LOCALID_PW_STORY_PICHU_LEAD_WHITE
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, PW_Pichu_Movement_OutOfBall
	waitmovement 0
	playmoncry SPECIES_PICHU_WHITE, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, PW_Pichu_Movement_Calls
	waitmovement 0
	waitmoncry
	@ something stirs behind the shrine, and out it jumps
	playse SE_M_CONFUSE_RAY
	call PW_Pichu_EventScript_PaleFlash
	waitse
	delay 20
	addobject LOCALID_PW_STORY_PICHU_SPIKY
	playse SE_LEDGE
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_SpikyJumpsOut
	waitmovement 0
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_ExclamationMark
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_SpikyComes
	waitmovement 0
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, Common_Movement_FaceUp
	waitmovement 0
	playmoncry SPECIES_PICHU_SPIKY_EARED, CRY_MODE_ENCOUNTER
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_HopHop
	waitmovement 0
	waitmoncry
	msgbox PW_Pichu_Text_SpikyAppears, MSGBOX_DEFAULT
	closemessage
	setwildbattle SPECIES_PICHU_SPIKY_EARED, 30
	callnative PW_PichuShrineMoves
	setflag FLAG_SYS_CTRL_OBJ_DELETE
	dowildbattle
	clearflag FLAG_SYS_CTRL_OBJ_DELETE
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Story_EventScript_IlexSpikyCaught
	playse SE_LEDGE
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_SpikyLeaves
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_SPIKY
	msgbox PW_Pichu_Text_SpikyGone, MSGBOX_DEFAULT
	closemessage
	goto PW_Pichu_EventScript_LeadWhiteBack

PW_Story_EventScript_IlexSpikyCaught::
	setflag FLAG_PW_PICHU_SPIKY_CAUGHT
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, Common_Movement_FaceDown
	waitmovement 0
	playmoncry SPECIES_PICHU_SPIKY_EARED, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_HopHop
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, PW_Pichu_Movement_Hop
	waitmovement 0
	waitmoncry
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_Heart
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, PW_Pichu_Movement_Heart
	waitmovement 0
	msgbox PW_Pichu_Text_SpikyCaught, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PW_STORY_PICHU_SPIKY, PW_Pichu_Movement_IntoBall
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_SPIKY
PW_Pichu_EventScript_LeadWhiteBack:
	applymovement LOCALID_PW_STORY_PICHU_LEAD_WHITE, PW_Pichu_Movement_IntoBall
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_LEAD_WHITE
	releaseall
	end

@ ---------------------------------------------------------------- shared
PW_Pichu_EventScript_Greet:
	applymovement LOCALID_PW_STORY_PICHU_LEAD, Common_Movement_FaceUp
	applymovement LOCALID_PW_STORY_PICHU_WHITE, Common_Movement_FaceDown
	waitmovement 0
	playmoncry SPECIES_PICHU_WHITE, CRY_MODE_NORMAL
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_Hop
	applymovement LOCALID_PW_STORY_PICHU_LEAD, PW_Pichu_Movement_Hop
	waitmovement 0
	waitmoncry
	applymovement LOCALID_PW_STORY_PICHU_WHITE, PW_Pichu_Movement_Heart
	applymovement LOCALID_PW_STORY_PICHU_LEAD, PW_Pichu_Movement_Heart
	waitmovement 0
	return

PW_Pichu_EventScript_LeadBack:
	applymovement LOCALID_PW_STORY_PICHU_LEAD, PW_Pichu_Movement_IntoBall
	waitmovement 0
	removeobject LOCALID_PW_STORY_PICHU_LEAD
	releaseall
	end

@ two quick pale flashes over the forest
PW_Pichu_EventScript_PaleFlash:
	setfieldeffectargument 0, 1
	dofieldeffect FLDEFF_PHOTO_FLASH
	delay 24
	setfieldeffectargument 0, 1
	dofieldeffect FLDEFF_PHOTO_FLASH
	delay 30
	special PW_SceneRetint
	return

PW_Pichu_Movement_OutOfBall:
	set_invisible
	delay_4
	set_visible
	face_up
	jump_in_place_up
	step_end

PW_Pichu_Movement_Calls:
	walk_in_place_faster_up
	walk_in_place_faster_up
	jump_in_place_up
	step_end

PW_Pichu_Movement_Hop:
	jump_in_place_down
	step_end

PW_Pichu_Movement_HopHop:
	jump_in_place_down
	jump_in_place_down
	step_end

@ the white Pichu: it flickers into being beside the shrine, then floats down to the lead
PW_Pichu_Movement_FadeIn:
	set_invisible
	delay_16
	set_visible
	delay_4
	set_invisible
	delay_8
	set_visible
	delay_4
	set_invisible
	delay_4
	set_visible
	delay_8
	set_invisible
	delay_2
	set_visible
	face_down
	step_end

PW_Pichu_Movement_WhiteComes:
	walk_slow_down
	face_down
	step_end

PW_Pichu_Movement_FadeOut:
	set_invisible
	delay_4
	set_visible
	delay_8
	set_invisible
	delay_8
	set_visible
	delay_4
	set_invisible
	step_end

@ the Spiky-eared Pichu: from behind the shrine, over to the right and down to the lead
PW_Pichu_Movement_SpikyJumpsOut:
	jump_in_place_down
	jump_right
	face_down
	step_end

PW_Pichu_Movement_SpikyComes:
	walk_fast_down
	walk_fast_down
	face_down
	step_end

PW_Pichu_Movement_SpikyLeaves:
	walk_fast_up
	walk_fast_up
	jump_left
	set_invisible
	step_end

PW_Pichu_Movement_Heart:
	emote_heart
	step_end

PW_Pichu_Movement_IntoBall:
	jump_in_place_down
	set_invisible
	step_end

PW_Pichu_Text_WhiteAppears:
	.string "A ghostly white Pichu came out\n"
	.string "of the shrine!$"

PW_Pichu_Text_WhiteGone:
	.string "The white Pichu faded back into\n"
	.string "the shrine…$"

PW_Pichu_Text_WhiteCaught:
	.string "Pichu and the white Pichu are\n"
	.string "touching noses.$"

PW_Pichu_Text_SpikyAppears:
	.string "A Pichu with a spiky ear jumped out\n"
	.string "from behind the shrine!$"

PW_Pichu_Text_SpikyGone:
	.string "The Spiky-eared Pichu ran back\n"
	.string "behind the shrine…$"

PW_Pichu_Text_SpikyCaught:
	.string "The white Pichu and the Spiky-eared\n"
	.string "Pichu are chattering happily.$"
