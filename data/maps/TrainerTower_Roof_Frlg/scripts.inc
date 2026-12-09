TrainerTower_Roof_Frlg_MapScripts::
	map_script MAP_SCRIPT_ON_RESUME, TrainerTower_OnResume
	map_script MAP_SCRIPT_ON_TRANSITION, TrainerTower_Roof_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, TrainerTower_OnFrame
	.byte 0

@ Pokémon World: during the Alola festival Kukui waits on the roof (the owner is away)
TrainerTower_Roof_OnTransition::
	specialvar VAR_RESULT, PW_AlolaTowerMode
	goto_if_eq VAR_RESULT, TRUE, PW_Alola_EventScript_TowerFloor
	end

@ Below script is unused, the identical version in the 1F script is used instead

TrainerTower_Roof_EventScript_Owner::
	call TrainerTower_EventScript_SpeakToOwner
	end
