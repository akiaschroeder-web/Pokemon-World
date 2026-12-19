FightArea_FrontierGate_MapScripts::
	.byte 0

FightArea_FrontierGate_Text_PtNpc1_0:
	.string "The Vs. Recorder is sure nifty!\p"
	.string "Touching the screen shows you how\n"
	.string "much BP you have.$"

FightArea_FrontierGate_EventScript_PtNpc1::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PtNpc1_0, MSGBOX_DEFAULT
	release
	end

FightArea_FrontierGate_Text_PtNpc2_0:
	.string "The five facilities of the Battle\n"
	.string "Frontier are...\p"
	.string "Tower.\p"
	.string "Hall.\p"
	.string "Castle.\p"
	.string "Factory.\p"
	.string "And Arcade.\p"
	.string "How do you make an acronym out of\n"
	.string "that? THCFA?\p"
	.string "Rearrange those letters, maybe?\n"
	.string "FATCH! CHAFT!\p"
	.string "...Nope! Nothing works! Didn’t anyone\n"
	.string "think of this?!$"

FightArea_FrontierGate_EventScript_PtNpc2::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PtNpc2_0, MSGBOX_DEFAULT
	release
	end

FightArea_FrontierGate_Text_PtNpc3_0:
	.string "The Battle Frontier is up ahead!\p"
	.string "What kinds of Trainers will I see? What\n"
	.string "battles will I experience?\p"
	.string "It’s a whole new adventure for me!$"

FightArea_FrontierGate_EventScript_PtNpc3::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PtNpc3_0, MSGBOX_DEFAULT
	release
	end

FightArea_FrontierGate_Text_PtNpc4_0:
	.string "Welcome to the Battle Frontier!\p"
	.string "Should I explain how the Battle Castle\n"
	.string "works?$"

FightArea_FrontierGate_Text_PtNpc4_1:
	.string "The Battle Castle is at the lower-left\n"
	.string "corner of the Battle Frontier.\p"
	.string "Here, you are provided with Castle\n"
	.string "Points, CP, that you must manage.\p"
	.string "The CP are used for healing POKéMON,\n"
	.string "renting items or Berries, and so on.\p"
	.string "The objective is to keep a winning\n"
	.string "streak alive while managing your CP.$"

FightArea_FrontierGate_Text_PtNpc4_2:
	.string "We hope you enjoy your visit!$"

FightArea_FrontierGate_EventScript_PtNpc4::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PtNpc4_0, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, FightArea_FrontierGate_EventScript_PtNpc4_ExplainBattleCastle
	goto_if_eq VAR_RESULT, NO, FightArea_FrontierGate_EventScript_PtNpc4_EnjoyVisitBattleCastle
	release
	end

FightArea_FrontierGate_EventScript_PtNpc4_ExplainBattleCastle:
	msgbox FightArea_FrontierGate_Text_PtNpc4_1, MSGBOX_DEFAULT
	goto FightArea_FrontierGate_EventScript_PtNpc4_EnjoyVisitBattleCastle
	release
	end

FightArea_FrontierGate_EventScript_PtNpc4_EnjoyVisitBattleCastle:
	msgbox FightArea_FrontierGate_Text_PtNpc4_2, MSGBOX_DEFAULT
	goto FightArea_FrontierGate_EventScript_PtNpc4_AttendantBattleCastleEnd
	release
	end

FightArea_FrontierGate_EventScript_PtNpc4_AttendantBattleCastleEnd:
	release
	end

FightArea_FrontierGate_Text_PtNpc6_0:
	.string "My dream is to battle Palmer of the\n"
	.string "Battle Tower.\p"
	.string "I want to record it for posterity on my\n"
	.string "Vs. Recorder.\p"
	.string "But I’m not good enough to battle my\n"
	.string "way to see Palmer... I’m heartbroken!$"

FightArea_FrontierGate_EventScript_PtNpc6::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PtNpc6_0, MSGBOX_DEFAULT
	release
	end

FightArea_FrontierGate_Text_PwFerryAsk:
	.string "The ferry to Hoenn’s Battle Frontier\n"
	.string "leaves from the dock behind us.\p"
	.string "Would you like to board?$"

FightArea_FrontierGate_Text_PwFerryBoard:
	.string "Please watch your step!$"

@ Pokémon World: the Battle Frontier is through the north door (data/maps/SinnohFrontier_*). One counter is the ferry to
@ Hoenn's, whose S.S. Tidal attendant takes the player back here (data/maps/BattleFrontier_OutsideWest).
FightArea_FrontierGate_EventScript_PwFerry::
	lock
	faceplayer
	msgbox FightArea_FrontierGate_Text_PwFerryAsk, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, FightArea_FrontierGate_EventScript_PwFerryNo
	msgbox FightArea_FrontierGate_Text_PwFerryBoard, MSGBOX_DEFAULT
	closemessage
	playse SE_EXIT
	fadescreen FADE_TO_BLACK
	warp MAP_BATTLE_FRONTIER_OUTSIDE_WEST, 19, 67
	waitstate
	release
	end

FightArea_FrontierGate_EventScript_PwFerryNo::
	closemessage
	release
	end

FightArea_FrontierGate_EventScript_PtNpc5::
	msgbox FightArea_FrontierGate_Text_PtNpc5, MSGBOX_NPC
	end

FightArea_FrontierGate_Text_PtNpc5:
	.string "Welcome to the Battle Frontier! The\n"
	.string "north door leads straight to it.\p"
	.string "The Battle Tower is at the north\n"
	.string "end.\p"
	.string "The Battle Hall is to the west, and\n"
	.string "the Battle Factory to the east.\p"
	.string "The Battle Castle and the Battle\n"
	.string "Arcade are in the south.$"

FightArea_FrontierGate_EventScript_Tower::
	msgbox FightArea_FrontierGate_Text_Tower, MSGBOX_NPC
	end

FightArea_FrontierGate_Text_Tower:
	.string "The Battle Tower is at the far end,\n"
	.string "up the great staircase.\p"
	.string "You battle seven Trainers in a row.\p"
	.string "The higher you go, the better they\n"
	.string "are.\p"
	.string "Palmer, the Tower Tycoon, waits for\n"
	.string "the very best.$"

FightArea_FrontierGate_EventScript_FactoryHall::
	msgbox FightArea_FrontierGate_Text_FactoryHall, MSGBOX_NPC
	end

FightArea_FrontierGate_Text_FactoryHall:
	.string "The Battle Factory is on the east\n"
	.string "side.\p"
	.string "You battle with rented Pokémon.\p"
	.string "The Battle Hall is on the west side.\p"
	.string "You face one type at a time, with\n"
	.string "one Pokémon.$"

FightArea_FrontierGate_EventScript_Arcade::
	msgbox FightArea_FrontierGate_Text_Arcade, MSGBOX_NPC
	end

FightArea_FrontierGate_Text_Arcade:
	.string "The Battle Arcade is in the\n"
	.string "southeast.\p"
	.string "A game board decides what happens\n"
	.string "before every battle.\p"
	.string "It may favor you, or your opponent!$"

