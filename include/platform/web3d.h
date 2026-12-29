#ifndef GUARD_PLATFORM_WEB3D_H
#define GUARD_PLATFORM_WEB3D_H

// Pokémon World (web build): Unova's 3D maps (src/platform/web3d.c).
#ifdef PLATFORM_WEB

struct Sprite;

extern bool8 gWeb3DWorldOam[OAM_ENTRIES];   // OAM slots the 3D view draws (the 2D picture skips them)

void Web3D_ResetCamera(void);
void Web3D_ShiftCamera(s32 dx, s32 dy);
void Web3D_BeginOamBuffer(void);
void Web3D_MarkOam(const struct Sprite *sprite, u32 firstOam, u32 endOam);
void Web3D_LatchOam(void);
void Web3D_EndFrame(void);
bool32 Web3D_IsActive(void);
bool32 Web3D_InBattle(void);   // a battle over one of Unova's 3D backgrounds
bool32 Web3D_SceneReady(void);   // a Unova map's 3D surroundings have loaded (the map load waits)
bool32 Web3D_PlayerPlace(u32 *game, u32 *zone, s32 *x, s32 *z);   // the zone and the tile of its world the player is on
bool32 Web3D_OnUnovaMap(void);   // on a Unova map (3D): people are spawned and drawn further out
#define WEB3D_VIEW_SIDE  4   // that far, in tiles: Black's camera sees more than the GBA screen, most of all
#define WEB3D_VIEW_NORTH 6   // northwards (and round the corners of Castelia's rail streets)
#define WEB3D_VIEW_SOUTH 2
// Black's event camera (the scripts' EVCamera commands, src/bw_script.c): a model of Black's field
// camera (0x0218e000-0x0218fe80) in src/platform/web3d.c
#define WEB3D_CAM_MOVE   1   // a move (EVCameraMoveTo...) is under way (what EVCameraWait waits for)
#define WEB3D_CAM_INIT   2   // EVCameraInit is waiting for the camera's height lag to catch up
#define WEB3D_CAM_SHAKE  4   // EVCameraShake
#define WEB3D_CAM_GATE   8   // the gates' binocular view (command 0x17E) is moving
void Web3D_CameraInit(void);
void Web3D_CameraEnd(void);
void Web3D_CameraBind(bool32 follow);
void Web3D_CameraMoveTo(u16 pitch, u16 yaw, s32 distance, s32 x, s32 y, s32 z, u16 frames);
void Web3D_CameraMovePreset(u16 id, u16 frames);
void Web3D_CameraReturn(u16 frames);
void Web3D_CameraMoveToDefault(u16 frames);
void Web3D_CameraShake(const u16 *values);
void Web3D_CameraGateView(bool32 out, u16 frames);
bool32 Web3D_CameraBusy(u32 what);
void Web3D_CameraSetZoneCamera(u32 id);   // the zone's other camera (a/0/6/0 id) until the zone changes
void Web3D_PlayDemo(u32 id);
void Web3D_MapReplace(u32 id, bool32 on);
void Web3D_PropCommand(u32 op, u32 type, s32 x, s32 z, u32 anim);
bool32 Web3D_PropBusy(void);
void Web3D_OpenDoorAt(s16 mapX, s16 mapY);
bool32 Web3D_StepDemo(u32 frames, u32 *waited);
// a battle's entrance (src/pw_unova_entrance.c)
bool32 Web3D_CanPlayEntrance(void);
void Web3D_PlayEntrance(u32 which, u32 pics);
u32 Web3D_StepEntrance(u32 frame);      // 0 loading, 1 running, 2 over, 3 can't be shown
void Web3D_EndEntrance(bool32 hold);
// Black's rails (src/bw_rail.c): the field camera's modes and setters its rail camera uses
void Web3D_RailCamMode(u8 mode);
void Web3D_RailCamSetEye(const s32 *eye);
void Web3D_RailCamSetPoint(const s32 *point);
void Web3D_RailCamSetAngles(u16 pitch, u16 yaw, s32 distance);
void Web3D_RailCamSetOffset(const s32 *offset);
void Web3D_RailCameraTraceReset(void);
void Web3D_RailCameraLeave(void);
u16 Web3D_CameraYaw(void);
// battles piece: a battle on a Unova map, whose background the 3D view draws (Black's, src/platform/web3d.c)
bool32 Web3D_BattleBackground(void);
// Black's zone gimmick models (src/bw_cmds_b.inc keeps their state, the page draws it)
void Web3D_SetGimmicks(const void *scene);
void Web3D_GimmickTexture(const char *name, u32 w, u32 h, const u8 *tiles, const u16 *palette, bool32 clear);
s32 Web3D_GroundHeight(s32 x, s32 z);   // fx32 world units
void Web3D_CameraTraceStop(void);       // the zone gimmicks: the camera's height lag drained (0x0218f0a8)
bool32 Web3D_CameraTraceOn(void);       // ... still running (0x0218f0e8)
void Web3D_CameraOffsetAddY(s32 dy);    // the look-at offset's height moved (Driftveil's jolts)
bool32 Web3D_CameraFollows(void);       // the camera follows the player (0x0218ec5c)

#else
static inline void Web3D_SetGimmicks(const void *scene) {}
static inline void Web3D_GimmickTexture(const char *name, u32 w, u32 h, const u8 *tiles, const u16 *palette, bool32 clear) {}
static inline s32 Web3D_GroundHeight(s32 x, s32 z) { return 0; }
static inline void Web3D_PlayDemo(u32 id) {}
static inline void Web3D_MapReplace(u32 id, bool32 on) {}
static inline void Web3D_PropCommand(u32 op, u32 type, s32 x, s32 z, u32 anim) {}
static inline bool32 Web3D_PropBusy(void) { return FALSE; }
static inline void Web3D_OpenDoorAt(s16 mapX, s16 mapY) {}
static inline bool32 Web3D_StepDemo(u32 frames, u32 *waited) { return FALSE; }
static inline bool32 Web3D_BattleBackground(void) { return FALSE; }
#define WEB3D_CAM_MOVE   1
#define WEB3D_CAM_INIT   2
#define WEB3D_CAM_SHAKE  4
#define WEB3D_CAM_GATE   8
static inline void Web3D_CameraInit(void) {}
static inline void Web3D_CameraEnd(void) {}
static inline void Web3D_CameraBind(bool32 follow) {}
static inline void Web3D_CameraMoveTo(u16 pitch, u16 yaw, s32 distance, s32 x, s32 y, s32 z, u16 frames) {}
static inline void Web3D_CameraMovePreset(u16 id, u16 frames) {}
static inline void Web3D_CameraReturn(u16 frames) {}
static inline void Web3D_CameraMoveToDefault(u16 frames) {}
static inline void Web3D_CameraShake(const u16 *values) {}
static inline void Web3D_CameraGateView(bool32 out, u16 frames) {}
static inline bool32 Web3D_CameraBusy(u32 what) { return FALSE; }
static inline void Web3D_CameraSetZoneCamera(u32 id) {}
static inline void Web3D_CameraTraceStop(void) {}
static inline bool32 Web3D_CameraTraceOn(void) { return FALSE; }
static inline void Web3D_CameraOffsetAddY(s32 dy) {}
static inline bool32 Web3D_CameraFollows(void) { return FALSE; }
#endif // PLATFORM_WEB
bool32 Web3D_InLaterUnova(void);    // Black 2's later Unova is on screen

#endif // GUARD_PLATFORM_WEB3D_H
