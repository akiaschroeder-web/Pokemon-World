#ifndef GUARD_BW_NPC_H
#define GUARD_BW_NPC_H

// Pokémon World: Pokémon Black's own NPC move codes for Unova's people (src/bw_npc.c).
struct Sprite;
struct ObjectEvent;

void MovementType_BwNpc(struct Sprite *sprite);          // MOVEMENT_TYPE_BW_NPC
void BwNpc_InitFacing(struct ObjectEvent *objectEvent);   // its entity's faceDir when it spawns

#endif // GUARD_BW_NPC_H
