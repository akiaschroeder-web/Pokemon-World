#ifndef GUARD_BW_RAIL_H
#define GUARD_BW_RAIL_H

// Pokémon World: Pokémon Black's rails (src/bw_rail.c): the free-movement paths of Castelia,
// Skyarrow and Village Bridge, Victory Road, Dragonspiral and Celestial Tower, Gear Station, the
// Abyssal Ruins and the League, where the player and people walk along (curved) lines instead of
// the tile grid and the camera follows the rail's own settings.

struct ObjectEvent;
struct Sprite;
struct FieldInput;

bool32 BwRail_PlayerOnRail(void);
bool32 BwRail_PlayerMoving(void);                   // ... and is on the way along it
bool32 BwRail_CameraFree(void);                     // the 2D camera follows the player pixel by pixel
void BwRail_RestoreCamera(void);                    // back to the field: before its objects are placed
void BwRail_OnFieldReady(bool32 newMap);            // the map's objects and the player are set up
bool32 BwRail_PlayerInput(struct FieldInput *input, u16 newKeys, u16 heldKeys);  // TRUE: a script started
bool32 BwRail_GridInput(struct FieldInput *input);  // mixed zones: a grid -> rail switch (0xA3 tiles)
bool32 BwRail_SwitchGridRail(void);                 // script 0x195: onto the rail here, or off it
void BwRail_Frame(void);                            // every overworld frame: rail actors, sprites
void BwRail_NoteWarp(s8 warpEventId, s16 x, s16 y); // a grid warp is taken (Black's entry code)
bool32 BwRail_IsRailObject(const struct ObjectEvent *obj);
bool32 BwRail_StartMoveList(struct ObjectEvent *obj, const u8 *list, u32 limit);
bool32 BwRail_MovesBusy(void);
bool32 BwRail_SpriteWorldY(const struct Sprite *sprite, s32 *y);
bool32 BwRail_SpriteWorldPos(const struct Sprite *sprite, s32 *pos, const struct Sprite **owner);   // fx32 x, y, z
void BwRail_UpdateCamera(void);                     // from the 3D camera's frame (src/platform/web3d.c)
bool32 BwRail_CameraAttached(void);
void BwRail_SuspendCamera(bool32 suspend);
void BwRail_CameraRefresh(void);
bool32 BwRail_PlayerWorldPos(s32 *pos);             // fx32 x, y, z in Black's world
// script commands (src/bw_script.c)
bool32 BwRail_SetObjectRailPos(struct ObjectEvent *obj, u16 line, u16 front, u16 x);   // 0x7C / 0x7D
bool32 BwRail_GetObjectRailPos(struct ObjectEvent *obj, u16 *line, u16 *front, u16 *x); // 0x71 / 0x72
void BwRail_StartSlipdown(struct ObjectEvent *obj);                                   // 0x7A

#endif // GUARD_BW_RAIL_H
