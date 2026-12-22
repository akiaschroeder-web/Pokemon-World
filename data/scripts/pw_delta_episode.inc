@ Pokémon World: Hoenn's Delta Episode (Omega Ruby / Alpha Sapphire's post-game story, retold in
@ Emerald's Hoenn with both Team Magma and Team Aqua). After Hoenn's Hall of Fame, Dad's visit home
@ gives the Star Show tickets instead of the S.S. Ticket (which comes at the end, as in ORAS).
@ VAR_PW_DELTA_EPISODE says which part the story is at (DELTA_* in constants/vars.h); its people are in
@ the maps behind FLAG_TEMP_1F/1E, shown by src/pw_delta.c for their part. The trainers are
@ TRAINER_DELTA_* (src/data/trainers.party, no defeat flags). Zinnia's battles play Zame's GBA remix.
@ The ending differs from ORAS: after the meteor the player crash-lands on Birth Island and meets
@ Deoxys (Normal Forme); and at the Sky Pillar a player who already caught Rayquaza calls their own.

@ ---------------------------------------------------------------------------------------------
@ Littleroot: Dad's tickets (from PlayersHouse_1F_EventScript_GetSSTicketAndSeeLatiTV)
PW_Delta_EventScript_DadTickets::
	call_if_eq VAR_0x8008, MALE, PlayersHouse_1F_EventScript_DadApproachPlayerMale
	call_if_eq VAR_0x8008, FEMALE, PlayersHouse_1F_EventScript_DadApproachPlayerFemale
	msgbox PW_Delta_Text_DadTickets, MSGBOX_DEFAULT
	closemessage
	delay 20
	call_if_eq VAR_0x8008, MALE, PlayersHouse_1F_EventScript_DadExitsMale
	call_if_eq VAR_0x8008, FEMALE, PlayersHouse_1F_EventScript_DadExitsFemale
	playse SE_DOOR
	removeobject VAR_0x8009
	setflag FLAG_HIDE_PLAYERS_HOUSE_DAD
	setvar VAR_LITTLEROOT_HOUSES_STATE_MAY, 6
	setvar VAR_TEMP_F, 0
	setvar VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 6
	setvar VAR_PW_DELTA_EPISODE, DELTA_LITTLEROOT
	releaseall
	end

@ Littleroot Town (LittlerootTown_OnFrame): Zinnia, then the rival
PW_Delta_EventScript_LittlerootZinnia::
	lockall
	getplayerxy VAR_0x8004, VAR_0x8005
	addvar VAR_0x8005, 3
	addobject LOCALID_LITTLEROOT_ZINNIA
	setobjectxy LOCALID_LITTLEROOT_ZINNIA, VAR_0x8004, VAR_0x8005
	applymovement LOCALID_LITTLEROOT_ZINNIA, PW_Delta_Movement_WalkUp2
	waitmovement 0
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceDown
	waitmovement 0
	msgbox PW_Delta_Text_ZinniaLittleroot, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_LITTLEROOT_ZINNIA, PW_Delta_Movement_WalkDown3
	waitmovement 0
	removeobject LOCALID_LITTLEROOT_ZINNIA
	delay 30
	addobject LOCALID_LITTLEROOT_RIVAL
	setobjectxy LOCALID_LITTLEROOT_RIVAL, VAR_0x8004, VAR_0x8005
	applymovement LOCALID_LITTLEROOT_RIVAL, PW_Delta_Movement_RunUp2
	waitmovement 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, PW_Delta_EventScript_MayRunsUp
	call_if_eq VAR_RESULT, FEMALE, PW_Delta_EventScript_BrendanRunsUp
	closemessage
	applymovement LOCALID_LITTLEROOT_RIVAL, PW_Delta_Movement_RunDown3
	waitmovement 0
	removeobject LOCALID_LITTLEROOT_RIVAL
	setvar VAR_PW_DELTA_EPISODE, DELTA_PETALBURG
	releaseall
	end

PW_Delta_EventScript_MayRunsUp::
	msgbox PW_Delta_Text_MayKeyStone, MSGBOX_DEFAULT
	return

PW_Delta_EventScript_BrendanRunsUp::
	msgbox PW_Delta_Text_BrendanKeyStone, MSGBOX_DEFAULT
	return

@ ---------------------------------------------------------------------------------------------
@ Petalburg: Tabitha at Wally's door
PW_Delta_EventScript_PetalburgTabitha::
	lockall
	goto_if_ne VAR_PW_DELTA_EPISODE, DELTA_PETALBURG, PW_Delta_EventScript_WallyAfterTabitha
	msgbox PW_Delta_Text_TabithaWally, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_DELTA_TABITHA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Delta_Text_TabithaIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_DELTA_TABITHA_PETALBURG, PW_Delta_Text_TabithaDefeat
	msgbox PW_Delta_Text_TabithaFlees, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_PETALBURG_DELTA_TABITHA
	fadescreen FADE_FROM_BLACK
	applymovement LOCALID_PETALBURG_DELTA_WALLY, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Delta_Text_WallyThanks, MSGBOX_DEFAULT
	closemessage
	delay 20
	pokenavcall PW_Delta_Text_StevenCallDevon
	waitmessage
	delay 30
	closemessage
	setvar VAR_PW_DELTA_EPISODE, DELTA_DEVON
	releaseall
	end

@ Wally, after Tabitha has gone (he stays outside his house until the player leaves)
PW_Delta_EventScript_WallyAfterTabitha::
	faceplayer
	msgbox PW_Delta_Text_WallyAfter, MSGBOX_DEFAULT
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Devon: Steven and Mr. Stone
PW_Delta_EventScript_DevonSteven::
	lockall
	faceplayer
	msgbox PW_Delta_Text_DevonMeteor, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_DELTA_EPISODE, DELTA_GRANITE_CAVE
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_DEVON_3F_DELTA_STEVEN
	fadescreen FADE_FROM_BLACK
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Granite Cave: Zinnia and the Meteorite
PW_Delta_EventScript_GraniteZinnia::
	lockall
	faceplayer
	msgbox PW_Delta_Text_ZinniaGranite, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_DELTA_ZINNIA_GRANITE_CAVE, PW_Delta_Text_ZinniaGraniteDefeat
	msgbox PW_Delta_Text_ZinniaShard, MSGBOX_DEFAULT
	checkitem ITEM_METEORITE
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_GraniteMeteoriteGlows
	giveitem ITEM_METEORITE
	goto PW_Delta_EventScript_GraniteZinniaLeaves
	end

PW_Delta_EventScript_GraniteMeteoriteGlows::
	closemessage
	playse SE_SHINY
	setvar VAR_0x8004, LOCALID_PLAYER
	setvar VAR_0x8005, 14
	setvar VAR_0x8006, 3
	setvar VAR_0x8007, 0
	special PW_SceneSparkles
	delay 40
	fadescreenspeed FADE_TO_WHITE, 2
	playse SE_M_MORNING_SUN
	fadescreenspeed FADE_FROM_WHITE, 2
	special PW_SceneRetint
	delay 30
	msgbox PW_Delta_Text_MeteoriteGlows, MSGBOX_DEFAULT
PW_Delta_EventScript_GraniteZinniaLeaves::
	msgbox PW_Delta_Text_ZinniaGraniteBye, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_GRANITE_DELTA_ZINNIA
	fadescreen FADE_FROM_BLACK
	setvar VAR_PW_DELTA_EPISODE, DELTA_SPACE_CENTER
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Mossdeep Space Center: the plan
PW_Delta_EventScript_SpaceCenterPlan::
	lockall
	msgbox PW_Delta_Text_CozmoPlan, MSGBOX_DEFAULT
	applymovement LOCALID_SPACE_CENTER_2F_DELTA_ZINNIA, Common_Movement_FacePlayer
	waitmovement 0
	msgbox PW_Delta_Text_ZinniaObjects, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_ZINNIA
	fadescreen FADE_FROM_BLACK
	msgbox PW_Delta_Text_StevenMeteorFalls, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_STEVEN
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_COZMO
	fadescreen FADE_FROM_BLACK
	setvar VAR_PW_DELTA_EPISODE, DELTA_METEOR_FALLS
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Meteor Falls: two Draconids test the player, then the legend
PW_Delta_EventScript_MeteorFallsTamer::
	lockall
	faceplayer
	msgbox PW_Delta_Text_TamerIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_DELTA_DRAGON_TAMER_METEOR_FALLS, PW_Delta_Text_TamerDefeat
	msgbox PW_Delta_Text_TamerAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_METEOR_FALLS_DELTA_TAMER
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Delta_EventScript_MeteorFallsCouple::
	lockall
	faceplayer
	trainerbattle_double TRAINER_DELTA_OLD_COUPLE_METEOR_FALLS, PW_Delta_Text_CoupleIntro, PW_Delta_Text_CoupleDefeat, PW_Delta_Text_CoupleNotEnough, PW_Delta_EventScript_MeteorFallsCoupleWon
	end

PW_Delta_EventScript_MeteorFallsCoupleWon::
	msgbox PW_Delta_Text_CoupleAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_METEOR_FALLS_DELTA_COUPLE
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Delta_EventScript_MeteorFallsSteven::
	lockall
	faceplayer
	msgbox PW_Delta_Text_DraconidLegend, MSGBOX_DEFAULT
	closemessage
	delay 20
	pokenavcall PW_Delta_Text_DevonRaidCall
	waitmessage
	delay 30
	closemessage
	msgbox PW_Delta_Text_StevenGoDevon, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_METEOR_FALLS_DELTA_STEVEN
	removeobject LOCALID_METEOR_FALLS_DELTA_ELDER
	removeobject LOCALID_METEOR_FALLS_DELTA_TAMER
	removeobject LOCALID_METEOR_FALLS_DELTA_COUPLE
	fadescreen FADE_FROM_BLACK
	setvar VAR_PW_DELTA_STEP, 0
	setvar VAR_PW_DELTA_EPISODE, DELTA_DEVON_RAID
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Devon: the raid (a grunt on each floor; they battle on sight). Each beaten grunt adds its bit to
@ VAR_PW_DELTA_STEP (1, 2, 4), which keeps it gone (src/pw_delta.c); all three: the raid is over
PW_Delta_EventScript_DevonGrunt1::
	trainerbattle_single TRAINER_DELTA_GRUNT_DEVON_1, PW_Delta_Text_DevonGrunt1, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_DevonGrunt1Beaten
	end

PW_Delta_EventScript_DevonGrunt1Beaten::
	setvar VAR_0x8004, LOCALID_DEVON_1F_DELTA_GRUNT_1
	addvar VAR_PW_DELTA_STEP, 1
	goto PW_Delta_EventScript_DevonGruntBeaten
	end

PW_Delta_EventScript_DevonGrunt2::
	trainerbattle_single TRAINER_DELTA_GRUNT_DEVON_2, PW_Delta_Text_DevonGrunt2, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_DevonGrunt2Beaten
	end

PW_Delta_EventScript_DevonGrunt2Beaten::
	setvar VAR_0x8004, LOCALID_DEVON_2F_DELTA_GRUNT
	addvar VAR_PW_DELTA_STEP, 2
	goto PW_Delta_EventScript_DevonGruntBeaten
	end

PW_Delta_EventScript_DevonGrunt3::
	trainerbattle_single TRAINER_DELTA_GRUNT_DEVON_3, PW_Delta_Text_DevonGrunt3, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_DevonGrunt3Beaten
	end

PW_Delta_EventScript_DevonGrunt3Beaten::
	setvar VAR_0x8004, LOCALID_DEVON_3F_DELTA_GRUNT
	addvar VAR_PW_DELTA_STEP, 4
	goto PW_Delta_EventScript_DevonGruntBeaten
	end

PW_Delta_EventScript_DevonGruntBeaten::
	lockall
	msgbox PW_Delta_Text_GruntFlees, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_0x8004
	fadescreen FADE_FROM_BLACK
	goto_if_ne VAR_PW_DELTA_STEP, 7, PW_Delta_EventScript_Release
	msgbox PW_Delta_Text_DevonLinkCableStolen, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_DELTA_STEP, 0
	setvar VAR_PW_DELTA_EPISODE, DELTA_SPACE_CENTER_ATTACK
	releaseall
	end

PW_Delta_EventScript_Release::
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Mossdeep Space Center: the attack
@ the two grunts guard the stairs and battle on sight; once beaten (bit 1 of VAR_PW_DELTA_STEP) they
@ stay gone (src/pw_delta.c)
PW_Delta_EventScript_SpaceCenterGrunts::
	trainerbattle_double TRAINER_DELTA_GRUNTS_SPACE_CENTER, PW_Delta_Text_HordeIntro, PW_Delta_Text_HordeDefeat, PW_Delta_Text_HordeNotEnough, PW_Delta_EventScript_SpaceCenterGruntsWon
	end

PW_Delta_EventScript_SpaceCenterGruntsWon::
	lockall
	addvar VAR_PW_DELTA_STEP, 1
	msgbox PW_Delta_Text_HordeAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SPACE_CENTER_1F_DELTA_GRUNT_1
	removeobject LOCALID_SPACE_CENTER_1F_DELTA_GRUNT_2
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Delta_EventScript_SpaceCenterAdmins::
	lockall
	msgbox PW_Delta_Text_AdminsStandoff, MSGBOX_DEFAULT
	closemessage
PW_Delta_EventScript_SpaceCenterChooseTeam::
	special SavePlayerParty
	fadescreen FADE_TO_BLACK
	special ChooseHalfPartyForBattle
	goto_if_ne VAR_RESULT, 0, PW_Delta_EventScript_SpaceCenterMulti
	special LoadPlayerParty
	msgbox PW_Delta_Text_StevenReady, MSGBOX_DEFAULT
	closemessage
	goto PW_Delta_EventScript_SpaceCenterChooseTeam
	end

PW_Delta_EventScript_SpaceCenterMulti::
	multi_2_vs_2 TRAINER_DELTA_MATT_SPACE_CENTER, PW_Delta_Text_MattDefeat, TRAINER_DELTA_TABITHA_SPACE_CENTER, PW_Delta_Text_TabithaDefeat2, PARTNER_STEVEN_DELTA
	switch VAR_RESULT
	case 1, PW_Delta_EventScript_SpaceCenterWon
	fadescreen FADE_TO_BLACK
	special SetCB2WhiteOut
	waitstate
	end

PW_Delta_EventScript_SpaceCenterWon::
	msgbox PW_Delta_Text_AdminsBeaten, MSGBOX_DEFAULT
	closemessage
	addobject LOCALID_SPACE_CENTER_2F_DELTA_ZINNIA
	setobjectxy LOCALID_SPACE_CENTER_2F_DELTA_ZINNIA, 6, 8
	playse SE_PIN
	msgbox PW_Delta_Text_ZinniaStealsKeyStones, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_ZINNIA
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_MATT
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_TABITHA
	fadescreen FADE_FROM_BLACK
	msgbox PW_Delta_Text_StevenHideouts, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SPACE_CENTER_2F_DELTA_STEVEN_2
	fadescreen FADE_FROM_BLACK
	setvar VAR_PW_DELTA_STEP, 0
	setvar VAR_PW_DELTA_EPISODE, DELTA_HIDEOUTS
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ The hideouts: Zinnia got there first
PW_Delta_EventScript_MagmaGrunt1::
	trainerbattle_single TRAINER_DELTA_GRUNT_MAGMA_HIDEOUT_1, PW_Delta_Text_HideoutGrunt, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_MagmaGrunt1Beaten
	end

PW_Delta_EventScript_MagmaGrunt1Beaten::
	setvar VAR_0x8004, LOCALID_MAGMA_HIDEOUT_4F_DELTA_GRUNT_1
	addvar VAR_PW_DELTA_STEP, 1
	goto PW_Delta_EventScript_HideoutGruntBeaten
	end

PW_Delta_EventScript_MagmaGrunt2::
	trainerbattle_single TRAINER_DELTA_GRUNT_MAGMA_HIDEOUT_2, PW_Delta_Text_HideoutGrunt, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_MagmaGrunt2Beaten
	end

PW_Delta_EventScript_MagmaGrunt2Beaten::
	setvar VAR_0x8004, LOCALID_MAGMA_HIDEOUT_4F_DELTA_GRUNT_2
	addvar VAR_PW_DELTA_STEP, 2
	goto PW_Delta_EventScript_HideoutGruntBeaten
	end

PW_Delta_EventScript_AquaGrunt1::
	trainerbattle_single TRAINER_DELTA_GRUNT_AQUA_HIDEOUT_1, PW_Delta_Text_HideoutGrunt, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_AquaGrunt1Beaten
	end

PW_Delta_EventScript_AquaGrunt1Beaten::
	setvar VAR_0x8004, LOCALID_AQUA_HIDEOUT_B2F_DELTA_GRUNT_1
	addvar VAR_PW_DELTA_STEP, 4
	goto PW_Delta_EventScript_HideoutGruntBeaten
	end

PW_Delta_EventScript_AquaGrunt2::
	trainerbattle_single TRAINER_DELTA_GRUNT_AQUA_HIDEOUT_2, PW_Delta_Text_HideoutGrunt, PW_Delta_Text_GruntDefeat, PW_Delta_EventScript_AquaGrunt2Beaten
	end

PW_Delta_EventScript_AquaGrunt2Beaten::
	setvar VAR_0x8004, LOCALID_AQUA_HIDEOUT_B2F_DELTA_GRUNT_2
	addvar VAR_PW_DELTA_STEP, 8
	goto PW_Delta_EventScript_HideoutGruntBeaten
	end

PW_Delta_EventScript_HideoutGruntBeaten::
	lockall
	msgbox PW_Delta_Text_GruntFlees, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject VAR_0x8004
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Delta_EventScript_Maxie::
	lockall
	faceplayer
	msgbox PW_Delta_Text_Maxie, MSGBOX_DEFAULT
	giveitem ITEM_CAMERUPTITE
	msgbox PW_Delta_Text_MaxieBye, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_DELTA_MAGMA_DONE
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_MAGMA_HIDEOUT_4F_DELTA_MAXIE
	fadescreen FADE_FROM_BLACK
	goto PW_Delta_EventScript_TryHideoutsDone
	end

PW_Delta_EventScript_Archie::
	lockall
	faceplayer
	msgbox PW_Delta_Text_Archie, MSGBOX_DEFAULT
	giveitem ITEM_SHARPEDONITE
	msgbox PW_Delta_Text_ArchieBye, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_PW_DELTA_AQUA_DONE
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_AQUA_HIDEOUT_B2F_DELTA_ARCHIE
	fadescreen FADE_FROM_BLACK
	goto PW_Delta_EventScript_TryHideoutsDone
	end

PW_Delta_EventScript_TryHideoutsDone::
	goto_if_unset FLAG_PW_DELTA_MAGMA_DONE, PW_Delta_EventScript_Release
	goto_if_unset FLAG_PW_DELTA_AQUA_DONE, PW_Delta_EventScript_Release
	delay 20
	pokenavcall PW_Delta_Text_StevenCallRoute131
	waitmessage
	delay 30
	closemessage
	setvar VAR_PW_DELTA_EPISODE, DELTA_ROUTE_131
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ The Sky Pillar: Wallace, then Zinnia floor by floor
PW_Delta_EventScript_Wallace::
	lockall
	faceplayer
	msgbox PW_Delta_Text_WallaceIntro, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_DELTA_WALLACE_ROUTE131, PW_Delta_Text_WallaceDefeat
	msgbox PW_Delta_Text_WallaceAfter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SKY_PILLAR_DELTA_WALLACE
	fadescreen FADE_FROM_BLACK
	setvar VAR_PW_DELTA_STEP, 0
	setvar VAR_PW_DELTA_EPISODE, DELTA_SKY_PILLAR
	releaseall
	end

@ On each floor Zinnia speaks as the player passes (her object, or the floor's trigger tiles around
@ where the player arrives), then goes on ahead and stays gone: bits 1..16 of VAR_PW_DELTA_STEP
PW_Delta_EventScript_SkyPillar1F::
	setvar VAR_0x8004, 1
	specialvar VAR_RESULT, PW_DeltaCheckStepBit
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_Nothing
	call PW_Delta_EventScript_ZinniaNotices
	msgbox PW_Delta_Text_Lore1F, MSGBOX_DEFAULT
	addvar VAR_PW_DELTA_STEP, 1
	goto PW_Delta_EventScript_ZinniaLeavesFloor
	end

PW_Delta_EventScript_SkyPillar2F::
	setvar VAR_0x8004, 2
	specialvar VAR_RESULT, PW_DeltaCheckStepBit
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_Nothing
	call PW_Delta_EventScript_ZinniaNotices
	msgbox PW_Delta_Text_Lore2F, MSGBOX_DEFAULT
	addvar VAR_PW_DELTA_STEP, 2
	goto PW_Delta_EventScript_ZinniaLeavesFloor
	end

PW_Delta_EventScript_SkyPillar3F::
	setvar VAR_0x8004, 4
	specialvar VAR_RESULT, PW_DeltaCheckStepBit
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_Nothing
	call PW_Delta_EventScript_ZinniaNotices
	msgbox PW_Delta_Text_Lore3F, MSGBOX_DEFAULT
	addvar VAR_PW_DELTA_STEP, 4
	goto PW_Delta_EventScript_ZinniaLeavesFloor
	end

PW_Delta_EventScript_SkyPillar4F::
	setvar VAR_0x8004, 8
	specialvar VAR_RESULT, PW_DeltaCheckStepBit
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_Nothing
	call PW_Delta_EventScript_ZinniaNotices
	msgbox PW_Delta_Text_Lore4F, MSGBOX_DEFAULT
	addvar VAR_PW_DELTA_STEP, 8
	goto PW_Delta_EventScript_ZinniaLeavesFloor
	end

PW_Delta_EventScript_SkyPillar5F::
	setvar VAR_0x8004, 16
	specialvar VAR_RESULT, PW_DeltaCheckStepBit
	goto_if_eq VAR_RESULT, TRUE, PW_Delta_EventScript_Nothing
	call PW_Delta_EventScript_ZinniaNotices
	msgbox PW_Delta_Text_Lore5F, MSGBOX_DEFAULT
	addvar VAR_PW_DELTA_STEP, 16
	goto PW_Delta_EventScript_ZinniaLeavesFloor
	end

PW_Delta_EventScript_ZinniaNotices::
	lockall
	applymovement LOCALID_SKY_PILLAR_DELTA_ZINNIA, Common_Movement_FacePlayer
	waitmovement 0
	playse SE_PIN
	applymovement LOCALID_SKY_PILLAR_DELTA_ZINNIA, Common_Movement_ExclamationMark
	waitmovement 0
	return

PW_Delta_EventScript_ZinniaLeavesFloor::
	closemessage
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_SKY_PILLAR_DELTA_ZINNIA
	fadescreen FADE_FROM_BLACK
	releaseall
	end

PW_Delta_EventScript_Nothing::
	end

@ The summit. Rayquaza: 0 never caught (summoned, eats the Meteorite, caught here), 1 caught but not in
@ the party (Zinnia asks for it), 2 in the party (it answers its Trainer's call)
PW_Delta_EventScript_SkyPillarTop::
	lockall
	faceplayer
	specialvar VAR_RESULT, PW_DeltaRayquazaState
	goto_if_eq VAR_RESULT, 1, PW_Delta_EventScript_RayquazaInPC
	msgbox PW_Delta_Text_ZinniaSummit, MSGBOX_DEFAULT
	closemessage
	specialvar VAR_RESULT, PW_DeltaRayquazaState
	goto_if_eq VAR_RESULT, 2, PW_Delta_EventScript_OwnRayquaza
	@ summoned: Zinnia's Key Stone fails, the Meteorite answers
	msgbox PW_Delta_Text_ZinniaSummons, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_RAYQUAZA, CRY_MODE_ENCOUNTER
	waitmoncry
	msgbox PW_Delta_Text_MeteoriteEaten, MSGBOX_DEFAULT
	closemessage
	removeitem ITEM_METEORITE
	setwildbattle SPECIES_RAYQUAZA, 70
	special BattleSetup_StartLegendaryBattle
	waitstate
	specialvar VAR_RESULT, GetBattleOutcome
	goto_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Delta_EventScript_RayquazaNotCaught
	setflag FLAG_DEFEATED_RAYQUAZA
	setflag FLAG_HIDE_SKY_PILLAR_TOP_RAYQUAZA_STILL
	specialvar VAR_RESULT, PW_DeltaRayquazaState
	goto_if_ne VAR_RESULT, 2, PW_Delta_EventScript_RayquazaSentToPC
	goto PW_Delta_EventScript_DragonAscent
	end

PW_Delta_EventScript_RayquazaNotCaught::
	msgbox PW_Delta_Text_RayquazaAgain, MSGBOX_DEFAULT
	releaseall
	end

PW_Delta_EventScript_RayquazaSentToPC::
	msgbox PW_Delta_Text_RayquazaToParty, MSGBOX_DEFAULT
	releaseall
	end

PW_Delta_EventScript_RayquazaInPC::
	msgbox PW_Delta_Text_ZinniaWantsYourRayquaza, MSGBOX_DEFAULT
	releaseall
	end

PW_Delta_EventScript_OwnRayquaza::
	msgbox PW_Delta_Text_ZinniaYourRayquaza, MSGBOX_DEFAULT
	closemessage
	playmoncry SPECIES_RAYQUAZA, CRY_MODE_ENCOUNTER
	waitmoncry
	checkitem ITEM_METEORITE
	goto_if_eq VAR_RESULT, FALSE, PW_Delta_EventScript_DragonAscent
	msgbox PW_Delta_Text_OwnRayquazaEatsMeteorite, MSGBOX_DEFAULT
	removeitem ITEM_METEORITE
PW_Delta_EventScript_DragonAscent::
	special PW_DeltaTeachDragonAscent
	msgbox PW_Delta_Text_DragonAscent, MSGBOX_DEFAULT
	playfanfare MUS_LEVEL_UP
	waitfanfare
	msgbox PW_Delta_Text_ZinniaChallenge, MSGBOX_DEFAULT
	trainerbattle_no_intro TRAINER_DELTA_ZINNIA_SKY_PILLAR, PW_Delta_Text_ZinniaFinalDefeat
	msgbox PW_Delta_Text_ZinniaGoNow, MSGBOX_DEFAULT
	closemessage
	@ up to the meteor
	special HealPlayerParty
	fadescreen FADE_TO_WHITE
	special PW_DeltaDoRayquazaFlight
	waitstate
	fadescreen FADE_TO_BLACK
	msgbox PW_Delta_Text_Space, MSGBOX_DEFAULT
	closemessage
	playse SE_THUNDER
	fadescreen FADE_TO_WHITE
	delay 30
	playse SE_M_EXPLOSION
	delay 60
	msgbox PW_Delta_Text_MeteorDestroyed, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_DELTA_EPISODE, DELTA_BIRTH_ISLAND
	warpsilent MAP_BIRTH_ISLAND_EXTERIOR, 15, 10
	waitstate
	releaseall
	end

@ ---------------------------------------------------------------------------------------------
@ Birth Island (BirthIsland_Exterior_OnFrame): the crash landing and Deoxys, then home
PW_Delta_EventScript_BirthIsland::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	delay 30
	msgbox PW_Delta_Text_CrashLanded, MSGBOX_DEFAULT
	closemessage
	setvar VAR_PW_DELTA_EPISODE, DELTA_BIRTH_ISLAND_LANDED
	@ a Deoxys already caught: nothing waits here
	goto_if_set FLAG_BATTLED_DEOXYS, PW_Delta_EventScript_Ending
	releaseall
	end

@ After the island's Deoxys (BirthIsland_Exterior_EventScript_Deoxys) in the Delta Episode
PW_Delta_EventScript_DeoxysDone::
	specialvar VAR_RESULT, GetBattleOutcome
	call_if_eq VAR_RESULT, B_OUTCOME_CAUGHT, PW_Delta_EventScript_DeoxysCaught
	call_if_ne VAR_RESULT, B_OUTCOME_CAUGHT, PW_Delta_EventScript_DeoxysFlewAway
	delay 30
PW_Delta_EventScript_Ending::
	lockall
	fadescreen FADE_TO_BLACK
	msgbox PW_Delta_Text_Ending1, MSGBOX_DEFAULT
	msgbox PW_Delta_Text_Ending2, MSGBOX_DEFAULT
	msgbox PW_Delta_Text_ZinniaLetter, MSGBOX_DEFAULT
	closemessage
	special HealPlayerParty
	@ as ORAS ends: the meteor shower at Mossdeep with the rival (MossdeepCity_OnFrame)
	setvar VAR_PW_DELTA_EPISODE, DELTA_METEOR_SHOWER
	call Common_EventScript_SetupRivalGfxId
	warp MAP_MOSSDEEP_CITY, 64, 17
	waitstate
	releaseall
	end

@ Mossdeep, outside the Space Center: the meteor shower, then home
PW_Delta_EventScript_MeteorShower::
	lockall
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	delay 30
	msgbox PW_Delta_Text_Ending3, MSGBOX_DEFAULT
	closemessage
	playse SE_SHINY
	delay 40
	playse SE_SHINY
	delay 20
	playse SE_SHINY
	delay 40
	applymovement LOCALID_MOSSDEEP_DELTA_RIVAL, Common_Movement_FaceLeft
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	checkplayergender
	call_if_eq VAR_RESULT, MALE, PW_Delta_EventScript_MayMeteorShower
	call_if_eq VAR_RESULT, FEMALE, PW_Delta_EventScript_BrendanMeteorShower
	closemessage
	applymovement LOCALID_MOSSDEEP_DELTA_RIVAL, Common_Movement_FaceUp
	applymovement OBJ_EVENT_ID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playse SE_SHINY
	delay 60
	fadescreen FADE_TO_BLACK
	setvar VAR_PW_DELTA_EPISODE, DELTA_DONE
	@ Dad's S.S. Ticket comes now (Emerald's scene, as ORAS ends)
	setvar VAR_LITTLEROOT_HOUSES_STATE_MAY, 3
	setvar VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 3
	clearflag FLAG_HIDE_PLAYERS_HOUSE_DAD
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, PW_Delta_EventScript_HomeFemale
	warp MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F, 4, 2
	waitstate
	releaseall
	end

PW_Delta_EventScript_HomeFemale::
	warp MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F, 4, 2
	waitstate
	releaseall
	end

PW_Delta_EventScript_MayMeteorShower::
	msgbox PW_Delta_Text_MayMeteorShower, MSGBOX_DEFAULT
	return

PW_Delta_EventScript_BrendanMeteorShower::
	msgbox PW_Delta_Text_BrendanMeteorShower, MSGBOX_DEFAULT
	return

PW_Delta_EventScript_DeoxysCaught::
	setflag FLAG_BATTLED_DEOXYS
	return

PW_Delta_EventScript_DeoxysFlewAway::
	fadescreen FADE_TO_BLACK
	removeobject LOCALID_BIRTH_ISLAND_DEOXYS
	fadescreen FADE_FROM_BLACK
	bufferspeciesname STR_VAR_1, SPECIES_DEOXYS_NORMAL
	msgbox gText_LegendaryFlewAway, MSGBOX_DEFAULT
	closemessage
	return

PW_Delta_Movement_WalkUp2:
	walk_up
	walk_up
	step_end

PW_Delta_Movement_WalkDown3:
	walk_down
	walk_down
	walk_down
	step_end

PW_Delta_Movement_RunUp2:
	walk_fast_up
	walk_fast_up
	step_end

PW_Delta_Movement_RunDown3:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

@ =============================================================================================
@ Text

PW_Delta_Text_DadTickets::
	.string "DAD: {PLAYER}! Congratulations,\n"
	.string "CHAMPION of HOENN!\p"
	.string "I came home to celebrate, and look\n"
	.string "what came in the mail.\p"
	.string "Tickets to the star show at the\n"
	.string "MOSSDEEP SPACE CENTER!\p"
	.string "There's one for you and one for your\n"
	.string "friend next door. Why don't you go and\l"
	.string "invite them?\p"
	.string "Well, I'd better get back to the GYM.\n"
	.string "Have fun, {PLAYER}!$"

PW_Delta_Text_ZinniaLittleroot:
	.string "???: Hello there!\n"
	.string "So you're the new CHAMPION.\p"
	.string "The name's ZINNIA. I wanted to see\n"
	.string "your face for myself.\p"
	.string "…Hmm. Yes. You'll do.\n"
	.string "You'll do just fine.\p"
	.string "Something big is coming for HOENN.\n"
	.string "Bigger than anything you've faced.\p"
	.string "See you around, CHAMPION!$"

PW_Delta_Text_MayKeyStone:
	.string "MAY: {PLAYER}{KUN}! There you are!\p"
	.string "Dad just got a call. TEAM MAGMA was\n"
	.string "seen heading for PETALBURG… to\l"
	.string "WALLY's house!\p"
	.string "They say they're after his KEY STONE,\n"
	.string "the one for MEGA EVOLUTION!\p"
	.string "Please, go and help him!$"

PW_Delta_Text_BrendanKeyStone:
	.string "BRENDAN: {PLAYER}! Hey!\p"
	.string "My dad just got a call. TEAM MAGMA\n"
	.string "was seen heading for PETALBURG,\l"
	.string "to WALLY's house.\p"
	.string "They're after his KEY STONE, the one\n"
	.string "for MEGA EVOLUTION. Go help him!$"

PW_Delta_Text_TabithaWally:
	.string "TABITHA: Hand over that KEY STONE,\n"
	.string "kid. Our team needs every one we\l"
	.string "can get our hands on!\p"
	.string "WALLY: N-no! It's mine…!$"

PW_Delta_Text_TabithaIntro:
	.string "TABITHA: Hehe… The CHAMPION, huh?\n"
	.string "Fine. I'll take yours too!$"

PW_Delta_Text_TabithaDefeat:
	.string "TABITHA: Hehe… Not bad at all.$"

PW_Delta_Text_TabithaFlees:
	.string "TABITHA: Keep your stones, then.\n"
	.string "There's one waiting for us at\l"
	.string "METEOR FALLS anyway. Hehe!$"

PW_Delta_Text_WallyThanks:
	.string "WALLY: {PLAYER}! Thank you…\p"
	.string "Why would TEAM MAGMA want KEY STONES\n"
	.string "again, after everything that\l"
	.string "happened?$"

PW_Delta_Text_WallyAfter:
	.string "WALLY: Thanks again, {PLAYER}.\n"
	.string "STEVEN needs you at DEVON, right?\p"
	.string "I'll be fine. Go!$"

PW_Delta_Text_StevenCallDevon:
	.string "… … … … … …\n"
	.string "… … … … … Beep!\p"
	.string "STEVEN: {PLAYER}{KUN}, it's STEVEN.\p"
	.string "Something serious has happened.\n"
	.string "Please come to DEVON in RUSTBORO\l"
	.string "as soon as you can.\p"
	.string "… … … … … …\n"
	.string "… … … … … Click!$"

PW_Delta_Text_DevonMeteor:
	.string "STEVEN: Thank you for coming,\n"
	.string "{PLAYER}{KUN}.\p"
	.string "MR. STONE: A meteoroid six miles across\n"
	.string "is on its way to our planet.\p"
	.string "If it strikes, HOENN… no, the whole\n"
	.string "world will be in danger.\p"
	.string "DEVON and the MOSSDEEP SPACE CENTER\n"
	.string "have a plan to move it out of the way,\l"
	.string "but we need METEORITE SHARDS.\p"
	.string "STEVEN: There are shards in GRANITE\n"
	.string "CAVE, near DEWFORD, in the room where\l"
	.string "we first met.\p"
	.string "Please bring one back.$"

PW_Delta_Text_ZinniaGranite:
	.string "ZINNIA: Well, well!\n"
	.string "We meet again, CHAMPION.\p"
	.string "You're here for a METEORITE SHARD,\n"
	.string "right? This cave is full of them.\p"
	.string "Tell you what. Show me how strong\n"
	.string "you really are, and I'll give you\l"
	.string "the best one I found!$"

PW_Delta_Text_ZinniaGraniteDefeat:
	.string "ZINNIA: Ahaha! Just what I hoped!$"

PW_Delta_Text_ZinniaShard:
	.string "ZINNIA: As promised. A shard of the\n"
	.string "meteorite that fell long ago.$"

PW_Delta_Text_MeteoriteGlows:
	.string "Your METEORITE is glowing as\n"
	.string "the shard draws near…\p"
	.string "The shard seemed to melt into it!$"

PW_Delta_Text_ZinniaGraniteBye:
	.string "ZINNIA: That glow… Interesting.\n"
	.string "Keep that stone close, CHAMPION.\p"
	.string "You're going to need it. Bye now!$"

PW_Delta_Text_CozmoPlan:
	.string "PROF. COZMO: Ah, you brought the shard!\p"
	.string "With it and the KEY STONES' energy,\n"
	.string "we can power a device to warp the\l"
	.string "meteoroid away, somewhere far off.\p"
	.string "We'll need one more shard, and the\n"
	.string "LINK CABLE that DEVON is building.$"

PW_Delta_Text_ZinniaObjects:
	.string "ZINNIA: A device? To send it away?\p"
	.string "That won't work, and you'll only\n"
	.string "throw it somewhere else's way.\p"
	.string "There's only one being that can save\n"
	.string "this world. And I'll call on it, my\l"
	.string "own way.$"

PW_Delta_Text_StevenMeteorFalls:
	.string "STEVEN: …She seems to know more than\n"
	.string "she lets on.\p"
	.string "There are people at METEOR FALLS who\n"
	.string "know the old legends. I'll meet you\l"
	.string "there, {PLAYER}{KUN}.$"

PW_Delta_Text_TamerIntro:
	.string "We are the DRACONIDS. We guard the\n"
	.string "legend of this land.\p"
	.string "Prove you are worthy to hear it!$"

PW_Delta_Text_TamerDefeat:
	.string "Your bond with your POKéMON is real.$"

PW_Delta_Text_TamerAfter:
	.string "Go on. The elder is waiting.$"

PW_Delta_Text_CoupleIntro:
	.string "We've watched over these falls for\n"
	.string "many years. Show us your strength!$"

PW_Delta_Text_CoupleDefeat:
	.string "Oh my! Wonderful!$"

PW_Delta_Text_CoupleNotEnough:
	.string "We fight two at a time, dear.\n"
	.string "Come back with two POKéMON.$"

PW_Delta_Text_CoupleAfter:
	.string "You may pass, young one.$"

PW_Delta_Text_DraconidLegend:
	.string "ELDER: You've come, CHAMPION.\p"
	.string "Long ago, the people of HOENN called\n"
	.string "on RAYQUAZA when the land was in\l"
	.string "danger. It came down from the sky and\l"
	.string "brought peace.\p"
	.string "When the people's wish reached it,\n"
	.string "RAYQUAZA changed. That was the first\l"
	.string "MEGA EVOLUTION.\p"
	.string "Our LOREKEEPER, the one we call\n"
	.string "ZINNIA, means to call RAYQUAZA again,\l"
	.string "to stop the falling star.\p"
	.string "STEVEN: So that's her plan…$"

PW_Delta_Text_DevonRaidCall:
	.string "… … … … … …\n"
	.string "… … … … … Beep!\p"
	.string "DEVON EMPLOYEE: STEVEN! TEAM MAGMA\n"
	.string "and TEAM AQUA are in the building!\l"
	.string "They're after the LINK CABLE!\p"
	.string "… … … … … …\n"
	.string "… … … … … Click!$"

PW_Delta_Text_StevenGoDevon:
	.string "STEVEN: {PLAYER}{KUN}, hurry to\n"
	.string "DEVON! I'll go to the SPACE CENTER\l"
	.string "in case they head there.$"

PW_Delta_Text_DevonGrunt1:
	.string "Out of the way! The LINK CABLE is\n"
	.string "TEAM MAGMA's now!$"

PW_Delta_Text_DevonGrunt2:
	.string "TEAM AQUA gets that cable first!\n"
	.string "Move it!$"

PW_Delta_Text_DevonGrunt3:
	.string "You won't stop us this time!$"

PW_Delta_Text_GruntDefeat:
	.string "No way!$"

PW_Delta_Text_GruntFlees:
	.string "Tch! I'm out of here!$"

PW_Delta_Text_DevonLinkCableStolen:
	.string "DEVON EMPLOYEE: Thank you! But they\n"
	.string "already got away with the LINK CABLE…\p"
	.string "They were talking about the SPACE\n"
	.string "CENTER in MOSSDEEP!$"

PW_Delta_Text_HordeIntro:
	.string "GRUNTS: Nobody gets upstairs!\n"
	.string "MIGHTYENA, get 'em!$"

PW_Delta_Text_HordeDefeat:
	.string "GRUNTS: Our whole pack…$"

PW_Delta_Text_HordeNotEnough:
	.string "GRUNTS: Bring at least two POKéMON\n"
	.string "if you want to fight us!$"

PW_Delta_Text_HordeAfter:
	.string "GRUNTS: Our ADMINS are upstairs.\n"
	.string "Good luck with them!$"

PW_Delta_Text_AdminsStandoff:
	.string "MATT: Hahaha! The CHAMPION came!\n"
	.string "TEAM AQUA's taking that cable!\p"
	.string "TABITHA: Hehe. TEAM MAGMA, you mean.\n"
	.string "But first, these two.\p"
	.string "STEVEN: {PLAYER}{KUN}, together!$"

PW_Delta_Text_StevenReady:
	.string "STEVEN: Let me know when you're\n"
	.string "ready, {PLAYER}{KUN}.$"

PW_Delta_Text_MattDefeat:
	.string "MATT: Argh! Beaten again!$"

PW_Delta_Text_TabithaDefeat2:
	.string "TABITHA: Hehe… Again?!$"

PW_Delta_Text_AdminsBeaten:
	.string "MATT: Fine, fine! You win!\p"
	.string "TABITHA: We only wanted to help, you\n"
	.string "know. The LINK CABLE and the KEY\l"
	.string "STONES could stop the meteor…$"

PW_Delta_Text_ZinniaStealsKeyStones:
	.string "ZINNIA: Thanks, everyone! I'll be\n"
	.string "taking these.\p"
	.string "The LINK CABLE… and your KEY STONES,\n"
	.string "admins.\p"
	.string "Sending the meteor away just sends it\n"
	.string "to another world like this one. A\l"
	.string "HOENN that never knew MEGA EVOLUTION.\p"
	.string "I won't let that happen. Bye!$"

PW_Delta_Text_StevenHideouts:
	.string "STEVEN: She took everything…\p"
	.string "She'll want more KEY STONES. MAXIE\n"
	.string "and ARCHIE each have one at their\l"
	.string "hideouts.\p"
	.string "{PLAYER}{KUN}, check on them, please.\n"
	.string "The MAGMA HIDEOUT by JAGGED PASS and\l"
	.string "the AQUA HIDEOUT in LILYCOVE.$"

PW_Delta_Text_HideoutGrunt:
	.string "A woman in a cloak came through and\n"
	.string "beat everyone! And now you?!$"

PW_Delta_Text_Maxie:
	.string "MAXIE: {PLAYER}… You're too late.\p"
	.string "ZINNIA beat us and took my KEY STONE.\p"
	.string "Take this. My MEGA STONE is no use to\n"
	.string "me without the other half.$"

PW_Delta_Text_MaxieBye:
	.string "MAXIE: I was wrong before, about the\n"
	.string "land and the sea. Perhaps this time,\l"
	.string "I can help put something right.$"

PW_Delta_Text_Archie:
	.string "ARCHIE: Hey, CHAMPION…\n"
	.string "Took you long enough.\p"
	.string "That LOREKEEPER flattened us and made\n"
	.string "off with my KEY STONE.\p"
	.string "Here. You'll put this to better use\n"
	.string "than I can right now.$"

PW_Delta_Text_ArchieBye:
	.string "ARCHIE: Go get her, CHAMPION.\n"
	.string "Bwahahaha!$"

PW_Delta_Text_StevenCallRoute131:
	.string "… … … … … …\n"
	.string "… … … … … Beep!\p"
	.string "STEVEN: {PLAYER}{KUN}, it's STEVEN.\p"
	.string "ZINNIA is heading for the SKY PILLAR\n"
	.string "on ROUTE 131!\p"
	.string "WALLACE is there. Please go!\p"
	.string "… … … … … …\n"
	.string "… … … … … Click!$"

PW_Delta_Text_WallaceIntro:
	.string "WALLACE: {PLAYER}. ZINNIA went\n"
	.string "up the SKY PILLAR.\p"
	.string "SOOTOPOLIS has guarded this place for\n"
	.string "ages. Before I let anyone climb it,\l"
	.string "I must see their heart.\p"
	.string "Show me, CHAMPION!$"

PW_Delta_Text_WallaceDefeat:
	.string "WALLACE: Magnificent, as ever.$"

PW_Delta_Text_WallaceAfter:
	.string "WALLACE: Go. The future of HOENN\n"
	.string "rests with you now.$"

PW_Delta_Text_Lore1F:
	.string "ZINNIA: Long ago, GROUDON and KYOGRE\n"
	.string "fought, and the land and sea were\l"
	.string "torn apart.\p"
	.string "Then the sky itself broke open, and\n"
	.string "stars began to fall.$"

PW_Delta_Text_Lore2F:
	.string "ZINNIA: My people prayed to the sky.\n"
	.string "RAYQUAZA answered.\p"
	.string "It calmed the two giants, and the\n"
	.string "stars stopped falling.$"

PW_Delta_Text_Lore3F:
	.string "ZINNIA: Our ancestors built this\n"
	.string "tower so that RAYQUAZA would always\l"
	.string "have a place to rest.$"

PW_Delta_Text_Lore4F:
	.string "ZINNIA: Every LOREKEEPER learns the\n"
	.string "same prophecy: one day, a far greater\l"
	.string "star will fall.\p"
	.string "That day is now.$"

PW_Delta_Text_Lore5F:
	.string "ZINNIA: My people's wish, and the\n"
	.string "strength of a TRAINER… That's what\l"
	.string "RAYQUAZA needs. Come on up!$"

PW_Delta_Text_ZinniaSummit:
	.string "ZINNIA: This is it. The top.\p"
	.string "Thank you for coming all this way,\n"
	.string "CHAMPION.$"

PW_Delta_Text_ZinniaSummons:
	.string "ZINNIA: Lord of the sky…\n"
	.string "Hear the wish of your people!\p"
	.string "……… My KEY STONE…\n"
	.string "It isn't reacting…?$"

PW_Delta_Text_MeteoriteEaten:
	.string "RAYQUAZA came down from the sky!\p"
	.string "The METEORITE in the BAG shone…\n"
	.string "RAYQUAZA swallowed it whole!$"

PW_Delta_Text_RayquazaAgain:
	.string "ZINNIA: It flew back to the clouds…\p"
	.string "Talk to me again when you're ready.\n"
	.string "I'll call it once more.$"

PW_Delta_Text_RayquazaToParty:
	.string "ZINNIA: You caught it! But it isn't\n"
	.string "with you… Bring RAYQUAZA into your\l"
	.string "party, then talk to me.$"

PW_Delta_Text_ZinniaWantsYourRayquaza:
	.string "ZINNIA: Wait. You already have a\n"
	.string "RAYQUAZA, don't you? The one that\l"
	.string "slept at the top of this tower.\p"
	.string "It isn't with you, though.\n"
	.string "Bring it here, then talk to me!$"

PW_Delta_Text_ZinniaYourRayquaza:
	.string "ZINNIA: I see it now. RAYQUAZA\n"
	.string "already chose you, didn't it?\p"
	.string "Then my KEY STONE isn't needed.\n"
	.string "Call your partner out here!$"

PW_Delta_Text_OwnRayquazaEatsMeteorite:
	.string "Your RAYQUAZA roared!\p"
	.string "The METEORITE in the BAG shone…\n"
	.string "RAYQUAZA swallowed it whole!$"

PW_Delta_Text_DragonAscent:
	.string "ZINNIA: Now, the move of my people.\n"
	.string "DRAGON ASCENT!\p"
	.string "RAYQUAZA learned DRAGON ASCENT!$"

PW_Delta_Text_ZinniaChallenge:
	.string "ZINNIA: There's one thing left.\n"
	.string "I have to know it can win.\p"
	.string "Show me everything, CHAMPION!$"

PW_Delta_Text_ZinniaFinalDefeat:
	.string "ZINNIA: …Yes. That's the strength\n"
	.string "I was waiting for.$"

PW_Delta_Text_ZinniaGoNow:
	.string "ZINNIA: The meteor is almost here.\p"
	.string "Ride RAYQUAZA up into the sky,\n"
	.string "beyond the clouds!\p"
	.string "Go, CHAMPION! Save our world!$"

PW_Delta_Text_Space:
	.string "RAYQUAZA soared beyond the sky…\p"
	.string "The meteor filled the blackness\n"
	.string "ahead!$"

PW_Delta_Text_MeteorDestroyed:
	.string "RAYQUAZA shattered the meteor!\p"
	.string "… … …\n"
	.string "Something else was inside it…\p"
	.string "A burst of light!\n"
	.string "RAYQUAZA spun out of control…$"

PW_Delta_Text_CrashLanded:
	.string "… … …\p"
	.string "…This is… an island?\n"
	.string "RAYQUAZA must have come down here.$"

PW_Delta_Text_Ending1:
	.string "… … … … … …\p"
	.string "Lights in the sky were seen across\n"
	.string "all of HOENN that night.\p"
	.string "People said a shooting star had\n"
	.string "broken apart above the clouds.$"

PW_Delta_Text_Ending2:
	.string "STEVEN: So you made it…\n"
	.string "Thank you, {PLAYER}{KUN}.\p"
	.string "WALLY got his KEY STONE back, and\n"
	.string "MAXIE and ARCHIE are helping DEVON\l"
	.string "and the SPACE CENTER now.$"

PW_Delta_Text_ZinniaLetter:
	.string "A letter was left at home, signed\n"
	.string "ZINNIA.\p"
	.string "“CHAMPION, thank you. My people's\n"
	.string "story ends happily because of you.\p"
	.string "I gave the KEY STONES back to their\n"
	.string "owners. Maybe someday we'll meet\l"
	.string "again, in another sky. -Z”$"

PW_Delta_Text_Ending3:
	.string "That night, a meteor shower lit up\n"
	.string "the sky over MOSSDEEP CITY…$"

PW_Delta_Text_MayMeteorShower:
	.string "MAY: {PLAYER}{KUN}, look! There's\n"
	.string "another one! And another!\p"
	.string "To think one of those almost hit us…\n"
	.string "And you went all the way up there\l"
	.string "and stopped it.\p"
	.string "I made a wish, you know.\n"
	.string "That we keep going on adventures\l"
	.string "together, all over the world!\p"
	.string "…Hehe. Don't tell anyone!$"

PW_Delta_Text_BrendanMeteorShower:
	.string "BRENDAN: …Not bad, huh?\p"
	.string "Hard to believe one of those almost\n"
	.string "hit us. And you went up there and\l"
	.string "stopped it.\p"
	.string "I made a wish, by the way.\n"
	.string "…Not telling you what it was.\p"
	.string "Just… don't go running off without\n"
	.string "me next time, okay?$"