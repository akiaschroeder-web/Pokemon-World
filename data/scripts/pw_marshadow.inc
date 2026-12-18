@ Pokémon World: Marshadow (the owner's design). Once a Unova League is beaten, Marshal and Shauntal stand across from
@ each other at the top of Celestial Tower, in Black's Unova or later Unova, with Marshadow between them: each wants it
@ to choose them. It takes an interest in the player instead, they team up in a double battle, and then see that they
@ weren't being fair to it; it joins the player. Placed by tools/pokemon_world/story_world.py; who is there is
@ src/pw_story.c's computed flags. PW_MarshadowIds gives this tower's people: VAR_0x8008 Shauntal, VAR_0x8009 Marshal,
@ VAR_0x800A Marshadow.

@ fires at (16, 16), the top of the stairs
PW_Story_EventScript_MarshadowMeet::
	lockall
	hidefollower
	callnative PW_MarshadowIds
	msgbox PW_Marshadow_Text_Argue, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x8008, PW_Marshadow_Movement_HopRight
	waitmovement 0
	msgbox PW_Marshadow_Text_ShauntalClaim, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x8009, PW_Marshadow_Movement_HopLeft
	waitmovement 0
	msgbox PW_Marshadow_Text_MarshalClaim, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x800A, PW_Marshadow_Movement_LookAround
	waitmovement 0
	applymovement VAR_0x800A, Common_Movement_ExclamationMark
	waitmovement 0
	playmoncry SPECIES_MARSHADOW, CRY_MODE_NORMAL
	applymovement VAR_0x800A, PW_Marshadow_Movement_ToPlayer
	waitmovement 0
	waitmoncry
	applymovement VAR_0x8008, PW_Marshadow_Movement_FaceDown
	applymovement VAR_0x8009, PW_Marshadow_Movement_FaceDown
	waitmovement 0
	msgbox PW_Marshadow_Text_Interest, MSGBOX_DEFAULT
	closemessage
	special HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, PW_Marshadow_EventScript_NeedTwo
	msgbox PW_Marshadow_Text_Challenge, MSGBOX_DEFAULT
	closemessage
	callnative PW_MarshadowIds
	applymovement VAR_0x800A, PW_Marshadow_Movement_Aside
	applymovement VAR_0x8008, PW_Marshadow_Movement_ShauntalComes
	applymovement VAR_0x8009, PW_Marshadow_Movement_MarshalComes
	waitmovement 0
	trainerbattle_two_trainers_sn TRAINER_PW_MARSHADOW_SHAUNTAL, PW_Marshadow_Text_ShauntalDefeat, TRAINER_PW_MARSHADOW_MARSHAL, PW_Marshadow_Text_MarshalDefeat
	setflag FLAG_PW_MARSHADOW_WON
	callnative PW_MarshadowIds
	applymovement VAR_0x8008, PW_Marshadow_Movement_FaceRight
	applymovement VAR_0x8009, PW_Marshadow_Movement_FaceLeft
	waitmovement 0
	msgbox PW_Marshadow_Text_Realize, MSGBOX_DEFAULT
	closemessage
	applymovement VAR_0x8008, PW_Marshadow_Movement_FaceUp
	applymovement VAR_0x8009, PW_Marshadow_Movement_FaceUp
	waitmovement 0
	msgbox PW_Marshadow_Text_Sorry, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_MARSHADOW, CRY_MODE_NORMAL
	applymovement VAR_0x800A, PW_Marshadow_Movement_Forgives
	waitmovement 0
	waitmoncry
	applymovement VAR_0x8008, PW_Marshadow_Movement_FaceDown
	applymovement VAR_0x8009, PW_Marshadow_Movement_FaceDown
	waitmovement 0
	msgbox PW_Marshadow_Text_Choose, MSGBOX_DEFAULT
	closemessage
	fadescreenswapbuffers FADE_TO_BLACK
	callnative PW_MarshadowIds
	removeobject VAR_0x8008
	removeobject VAR_0x8009
	fadescreenswapbuffers FADE_FROM_BLACK
	delay 20
	callnative PW_MarshadowIds
	applymovement VAR_0x800A, PW_Marshadow_Movement_BackToPlayer
	waitmovement 0
	goto PW_Marshadow_EventScript_Join

@ only one Pokémon that can fight: they put it off, and the player goes back down a step
PW_Marshadow_EventScript_NeedTwo:
	msgbox PW_Marshadow_Text_NeedTwo, MSGBOX_DEFAULT
	closemessage
	callnative PW_MarshadowIds
	applymovement VAR_0x800A, PW_Marshadow_Movement_BackToMiddle
	applymovement VAR_0x8008, PW_Marshadow_Movement_FaceRight
	applymovement VAR_0x8009, PW_Marshadow_Movement_FaceLeft
	applymovement LOCALID_PLAYER, PW_Marshadow_Movement_PlayerDown
	waitmovement 0
	releaseall
	end

@ there was no room for it: it waits here
PW_Story_EventScript_MarshadowWaits::
	lockall
	callnative PW_MarshadowIds
	applymovement VAR_0x800A, Common_Movement_FacePlayer
	waitmovement 0
PW_Marshadow_EventScript_Join:
	playmoncry SPECIES_MARSHADOW, CRY_MODE_NORMAL
	waitmoncry
	givemon SPECIES_MARSHADOW, 60, move1=MOVE_SPECTRAL_THIEF, move2=MOVE_CLOSE_COMBAT, move3=MOVE_FORCE_PALM, move4=MOVE_SHADOW_BALL
	goto_if_eq VAR_RESULT, MON_CANT_GIVE, PW_Marshadow_EventScript_NoRoom
	setflag FLAG_PW_MARSHADOW_JOINED
	copyvar VAR_0x800B, VAR_RESULT
	callnative PW_MarshadowIds
	applymovement VAR_0x800A, PW_Marshadow_Movement_Hop
	waitmovement 0
	playse SE_BALL
	removeobject VAR_0x800A
	playfanfare MUS_OBTAIN_ITEM
	message PW_Marshadow_Text_Joined
	waitmessage
	waitfanfare
	call_if_eq VAR_0x800B, MON_GIVEN_TO_PC, PW_Marshadow_EventScript_SentToPC
	closemessage
	releaseall
	end

PW_Marshadow_EventScript_SentToPC:
	msgbox PW_Marshadow_Text_SentToPC, MSGBOX_DEFAULT
	return

PW_Marshadow_EventScript_NoRoom:
	msgbox PW_Marshadow_Text_NoRoom, MSGBOX_DEFAULT
	closemessage
	releaseall
	end

@ ---------------------------------------------------------------- movements
PW_Marshadow_Movement_HopRight:
	jump_in_place_right
	step_end

PW_Marshadow_Movement_HopLeft:
	jump_in_place_left
	step_end

PW_Marshadow_Movement_FaceRight:
	walk_in_place_faster_right
	step_end

PW_Marshadow_Movement_FaceLeft:
	walk_in_place_faster_left
	step_end

PW_Marshadow_Movement_FaceUp:
	walk_in_place_faster_up
	step_end

PW_Marshadow_Movement_FaceDown:
	walk_in_place_faster_down
	step_end

PW_Marshadow_Movement_LookAround:
	walk_in_place_faster_left
	delay_16
	walk_in_place_faster_right
	delay_16
	walk_in_place_faster_down
	step_end

PW_Marshadow_Movement_ToPlayer:
	walk_down
	walk_down
	step_end

PW_Marshadow_Movement_Aside:
	walk_up
	walk_up
	walk_in_place_faster_down
	step_end

PW_Marshadow_Movement_BackToMiddle:
	walk_up
	walk_up
	walk_in_place_faster_down
	step_end

PW_Marshadow_Movement_BackToPlayer:
	walk_down
	walk_down
	step_end

PW_Marshadow_Movement_Forgives:
	jump_in_place_down
	emote_heart
	step_end

PW_Marshadow_Movement_Hop:
	jump_in_place_down
	step_end

PW_Marshadow_Movement_ShauntalComes:
	walk_right
	walk_down
	walk_down
	step_end

PW_Marshadow_Movement_MarshalComes:
	walk_left
	walk_down
	walk_down
	step_end

PW_Marshadow_Movement_PlayerDown:
	walk_down
	step_end

@ ---------------------------------------------------------------- text
PW_Marshadow_Text_Argue:
	.string "Marshal: You have read too many of\n"
	.string "your own stories, Shauntal!\p"
	.string "Shauntal: And you have taken too many\n"
	.string "blows to the head, Marshal!$"

PW_Marshadow_Text_ShauntalClaim:
	.string "Shauntal: Marshadow lives in the\n"
	.string "shadows. It is a Ghost-type Pokémon!\p"
	.string "With it at my side, I would finally be\n"
	.string "strong enough to become Champion.\l"
	.string "What an ending that would be!$"

PW_Marshadow_Text_MarshalClaim:
	.string "Marshal: It learns its opponent's\n"
	.string "every move, and masters it. That is\l"
	.string "the way of a Fighting-type Pokémon!\p"
	.string "One partner like that is all I need to\n"
	.string "stand as Champion, like my master!$"

PW_Marshadow_Text_Interest:
	.string "Marshadow is looking at you\n"
	.string "with great interest…\p"
	.string "Shauntal: Oh? It has never walked up\n"
	.string "to either of us…\p"
	.string "Marshal: {PLAYER}! So you wish to have\n"
	.string "Marshadow, too?$"

PW_Marshadow_Text_Challenge:
	.string "Shauntal: A rival appears in the final\n"
	.string "chapter! I can't let it end like this.\p"
	.string "Marshal: Agreed. We will settle our\n"
	.string "own quarrel afterward.\p"
	.string "Prepare yourself, {PLAYER}! You will\n"
	.string "face us both at once!$"

PW_Marshadow_Text_NeedTwo:
	.string "Marshal: …You have only one Pokémon\n"
	.string "able to battle. That won't do.\p"
	.string "Shauntal: Come back with two or more.\n"
	.string "We'll both be your opponents!$"

PW_Marshadow_Text_ShauntalDefeat:
	.string "I never saw that twist coming…$"

PW_Marshadow_Text_MarshalDefeat:
	.string "Hrgh! You are as strong as ever!$"

PW_Marshadow_Text_Realize:
	.string "Marshal: …We lost, even side by side.\p"
	.string "Shauntal: Marshal… All this time,\n"
	.string "we argued over what Marshadow could\l"
	.string "do for us.\p"
	.string "Neither of us ever asked what\n"
	.string "Marshadow wanted.\p"
	.string "Marshal: …You're right. A title won\n"
	.string "like that would mean nothing.\l"
	.string "I am ashamed.$"

PW_Marshadow_Text_Sorry:
	.string "Shauntal: We weren't being fair to\n"
	.string "you, Marshadow. I'm sorry.\p"
	.string "Marshal: Forgive me.$"

PW_Marshadow_Text_Choose:
	.string "Shauntal: It seems Marshadow made its\n"
	.string "choice the moment you climbed up here.\p"
	.string "Marshal: Take good care of it, {PLAYER}.\n"
	.string "We will become stronger the right way,\l"
	.string "with the partners we already have.\p"
	.string "Shauntal: And I have a new story to\n"
	.string "write! Farewell for now!$"

PW_Marshadow_Text_Joined:
	.string "Marshadow slipped into your shadow\n"
	.string "and joined your team!$"

PW_Marshadow_Text_SentToPC:
	.string "Your party is full, so Marshadow was\n"
	.string "sent to a Box.$"

PW_Marshadow_Text_NoRoom:
	.string "Marshadow wants to come with you, but\n"
	.string "your party and Boxes are full.\p"
	.string "It will wait for you here.$"
