#ifndef GUARD_PW_UNOVA_ENTRANCE_H
#define GUARD_PW_UNOVA_ENTRANCE_H

bool32 PwUnovaEntrance_Pick(void);          // src/battle_setup.c: a battle is about to start
void Task_PwUnovaEntrance(u8 taskId);       // B_TRANSITION_UNOVA (src/battle_transition.c)

#endif // GUARD_PW_UNOVA_ENTRANCE_H
