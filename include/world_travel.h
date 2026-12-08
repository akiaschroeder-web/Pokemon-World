#ifndef GUARD_WORLD_TRAVEL_H
#define GUARD_WORLD_TRAVEL_H

bool32 WorldTravel_IsOpen(u32 mode);
void WorldTravel_SetStopWarp(u32 stop);
u32 WorldTravel_GetStopMode(u32 stop);
void WorldTravel_StartTunnelScene(u32 stop);
void WorldTravel_StartFlightScene(u32 stop);

#endif // GUARD_WORLD_TRAVEL_H
