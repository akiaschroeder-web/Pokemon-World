@ Pokémon World: Miror B. (src/pw_miror_b.c, tools/pokemon_world/miror_b.py)

@ once, outdoors, when the whole Shadow story is over
PW_MirorB_EventScript_FirstCall::
	lockall
	callnative PW_MirorBFirstCall
	call PW_Frontier_EventScript_Phone
	msgbox PW_MirorB_Text_UnknownNumber, MSGBOX_DEFAULT
	msgbox PW_MirorB_Text_FirstCall, MSGBOX_DEFAULT
	msgbox PW_MirorB_Text_CallEnded, MSGBOX_DEFAULT
	closemessage
	delay 30
	playfanfare MUS_REGISTER_MATCH_CALL
	msgbox PW_MirorB_Text_Registered, MSGBOX_DEFAULT
	waitfanfare
	closemessage
	releaseall
	end

PW_MirorB_EventScript_MirorB::
	lock
	faceplayer
	special HasEnoughMonsForDoubleBattle
	goto_if_ne VAR_RESULT, PLAYER_HAS_TWO_USABLE_MONS, PW_MirorB_EventScript_NeedTwo
	callnative PW_MirorBTalk
	call_if_eq VAR_RESULT, FALSE, PW_MirorB_EventScript_FirstMeeting
	call_if_ne VAR_RESULT, FALSE, PW_MirorB_EventScript_MeetAgain
	closemessage
	trainerbattle_no_intro TRAINER_PW_MIROR_B, PW_MirorB_Text_Defeat
	callnative PW_MirorBBeaten
	msgbox PW_MirorB_Text_After, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_LAST_TALKED
	delay 20
	fadescreen FADE_FROM_BLACK
	release
	end

PW_MirorB_EventScript_FirstMeeting:
	msgbox PW_MirorB_Text_First, MSGBOX_DEFAULT
	setvar VAR_RESULT, FALSE
	return

PW_MirorB_EventScript_MeetAgain:
	msgbox PW_MirorB_Text_Again, MSGBOX_DEFAULT
	return

PW_MirorB_EventScript_NeedTwo:
	msgbox PW_MirorB_Text_NeedTwo, MSGBOX_DEFAULT
	release
	end

PW_MirorB_Text_UnknownNumber:
	.string "It's a call from an unknown number.$"

PW_MirorB_Text_FirstCall:
	.string "Unknown Number: Fuhohoho!\n"
	.string "Is this {PLAYER}? It is, isn't it?\p"
	.string "I am Miror B.! I danced for Cipher\n"
	.string "once, long ago in Orre.\p"
	.string "Now I hear Cipher Rocket is done for,\n"
	.string "and you are the one who did it!\p"
	.string "That left Shadow Pokémon with nobody\n"
	.string "to look after them… until me!\p"
	.string "You have a Snag Arm, don't you?\n"
	.string "Then come and dance with us!\p"
	.string "Today I'm on {STR_VAR_1} in {STR_VAR_2}.\n"
	.string "Don't keep the music waiting!\p"
	.string "I won't call twice, so call me when\n"
	.string "you want to know where I am!$"

PW_MirorB_Text_CallEnded:
	.string "… … … …\n"
	.string "The call ended.$"

PW_MirorB_Text_Registered:
	.string "Registered Miror B.\n"
	.string "in the PokéNav.$"

PW_MirorB_Text_First:
	.string "Miror B.: Fuhohoho! You came,\n"
	.string "{PLAYER}!\p"
	.string "My Ludicolo are warmed up, and my\n"
	.string "Shadow Pokémon are right behind them.\p"
	.string "Now, let the music play!$"

PW_MirorB_Text_Again:
	.string "Miror B.: Fuhohoho! {PLAYER}!\n"
	.string "You've found me again!\p"
	.string "I have Shadow Pokémon with me that\n"
	.string "I'm sure you'd love to snag.\p"
	.string "Come, let the music play!$"

PW_MirorB_Text_NeedTwo:
	.string "Miror B.: Oh, no, no. My dance is for\n"
	.string "two Pokémon on each side!\p"
	.string "Come back with a partner for your\n"
	.string "Pokémon.$"

PW_MirorB_Text_Defeat:
	.string "No! You threw off\n"
	.string "my rhythm!$"

PW_MirorB_Text_After:
	.string "Miror B.: That's all the dancing\n"
	.string "I have in me today.\p"
	.string "Tomorrow I'll be somewhere else, with\n"
	.string "new Shadow Pokémon. Fuhohoho!$"

PW_MirorB_Text_Call::
	.string "MIROR B.: Fuhohoho! {PLAYER}!\n"
	.string "So you want another dance?\p"
	.string "Today I'm on {STR_VAR_1} in {STR_VAR_2}.\n"
	.string "Don't keep the music waiting!$"

PW_MirorB_Text_CallDone::
	.string "MIROR B.: Oh, {PLAYER}… You beat me\n"
	.string "once today. My feet are sore!\p"
	.string "Call me tomorrow, when I'm somewhere\n"
	.string "new. Fuhohoho!$"
