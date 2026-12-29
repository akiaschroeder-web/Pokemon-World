#ifndef GUARD_BW_SCRIPT_H
#define GUARD_BW_SCRIPT_H

// Pokémon World: Pokémon Black's own event scripts, run in Unova (src/bw_script.c).
struct ScriptContext;
struct BgEvent;

void Script_BwScript(struct ScriptContext *ctx);   // bwscript <zone>, <script id>
void Script_BwScriptInit(struct ScriptContext *ctx);
void Script_BwFieldScript(struct ScriptContext *ctx);   // bwscript_field <script id>: in the zone you are in
void Script_BwScriptReload(struct ScriptContext *ctx);   // bwscript_reload: a zone's init tag 3 (not on entering it)
void BwScript_OnEnterMap(void);
void BwScript_ObjectsPending(void);               // overworld.c: map scripts before the characters are made
void BwScript_OnFieldReady(void);                 // overworld.c: the characters are made
void BwScript_OnResumeMap(void);                   // after the map's on-resume script (Script_BwScriptReload)
void BwScript_OnLoadMap(void);                    // the map grid is loaded: moved warps (0x1EB) take their tiles
extern bool8 gBwCameraTransition;  // walking over a map connection (the objects stay), not a warp
extern bool8 gBwIntroDemoPending;   // a new Unova game: fly over Nuvema Town first
extern bool8 gBwRefTrace;           // the harness: log every command for comparison with real Black
u16 BwSeasonMusic(u16 song);                       // a Unova song -> this season's version                    // before a map's transition scripts
bool32 BwFlagGet(u16 flag);
// for Black's rails (src/bw_rail.c)
u8 BwScript_DayPart(void);                         // Black's day part: 0 morning .. 4 late night
void BwScript_SetRoamerStatus(u8 idx, u8 status);   // Black's roamer status byte (0x0200d470)
u16 BwScript_CurrentZone(void);                    // 0xFFFF: not a Unova map
void BwScript_VisitorOpeningDone(void);            // a visitor has no catching lesson, no mom on Route 2
void BwScript_ZoneOrigin(s16 *x, s16 *y);          // the map's tile (0, 0) in Black's matrix tiles
u8 BwScript_LocalIdOfActor(u16 actor);             // our local id of Black's actor (0: none)
s32 BwScript_WarpEventOf(u16 bwWarp);              // our first warp event for Black's warp (-1: none)
s32 BwScript_BwWarpOfEvent(s32 warpEvent);         // Black's warp an event of ours belongs to (-1)
u16 BwScript_Song(u16 bwSound);                    // our song for Black's sound id (0: none)
u16 BwScript_VarGet(u16 id);
bool32 BwScript_DirTrigger(u8 dir);                 // Black's trigger types 1-4 for a direction (DIR_*); TRUE: one started
u16 BwScript_VarLook(u8 n);                         // OBJ_EVENT_GFX_VAR_n in Unova: our look; 0xFFFF: not Unova
u32 BwMapReplaceBits(void);                        // MapReplace ids that are on (bit n = id n)
s32 BwScript_ZoneAllowsFly(void);                  // Black's fly-from flag here (Fly, Teleport); -1: not Unova
s32 BwScript_ZoneWeather(void);                    // Black's weather here today (WEATHER_*); -1: the map's own
struct ObjectEvent;
struct Sprite;
void BwScript_MovementHook(struct ObjectEvent *obj, struct Sprite *sprite);   // MOVEMENT_ACTION_BW_HOOK
void BwScript_GimmickFrame(void);                  // every overworld frame: the zone gimmicks' 3D models (src/bw_cmds_b.inc)
void BwScript_Stadium(u32 what, u32 value, u32 side);  // Black 2's World Tournament stadium: B2_STADIUM_* (constants/pw_worlds.h)
bool32 BwScript_GimmickEvent(void);               // the field's input: a zone gimmick's event waiting (Black 2's Mistralton wind); TRUE: started
bool32 BwScript_GimmickPush(u8 dir);               // holding the way faced: a zone gimmick's event (Black 2's Castelia pods); TRUE: started
bool32 BwScript_GimmickTalk(void);                 // A on the field: a zone gimmick's event (Nimbasa's carts); TRUE: started
const struct BgEvent *BwScript_GimmickBgEvent(const struct BgEvent *bg);   // the event at the player's height (Driftveil Gym)
bool32 BwScript_GimmickPlayerPos(s32 *pos);        // a gimmick carries the player (Nimbasa's ride): where (fx32 world)
bool32 BwScript_GimmickSpriteWorldY(const struct Sprite *sprite, s32 *y);   // a gimmick lifts a sprite (Driftveil): its height
// Black's global trainer scripts (src/bw_cmds_a.inc)
const u8 *BwScript_TrainerTalkScript(u8 objectEventId, const u8 *script);   // talking to a Unova trainer
s32 BwScript_TrainerEye(void);                     // Black's trainer sight; -1: not Unova
bool32 BwScript_IsB2(void);                        // is the map we're on one of Black 2's?
void BwScript_B2Step(void);                         // a step in Unova: later Unova's Hidden Grottoes refill
const u8 *BwScript_ActorTalkScript(u8 localId);    // event_object_movement.c: an actor Black 2 made talkable
bool32 BwScript_InScene(void);                     // event_object_movement.c: nobody is dropped off screen
void BwScript_DebugCheckActors(bool32 on);
bool32 BwScript_IsDynActor(u8 localId);            // event_object_movement.c: kept off screen
bool32 BwScript_RuinsStep(void);                   // a step in Unova: the Abyssal Ruins' step scripts; TRUE: one started
bool32 BwScript_PlayerLiftY(s32 *dy);              // PlayerMoveToYAsync / the dive: the player's height offset now (fx32; not drawn yet)
void Script_BwTrainerTalk(struct ScriptContext *ctx);
void Script_BwTrainerEye(struct ScriptContext *ctx);

void BwScript_InitUnovaStory(void);   // Black's new-game flags, once
void BwScript_SkipUnovaOpening(void);  // a visitor: Black's Nuvema opening counted as done

// the PWT's desk scripts (bw_cmds_g.inc)
void B2Pwt_Unlocked(struct ScriptContext *ctx);
void B2Pwt_FirstVisit(struct ScriptContext *ctx);
void PW_NDragonBattle(struct ScriptContext *ctx);
void PW_NDragonKeep(struct ScriptContext *ctx);
void B2Pwt_Choose(struct ScriptContext *ctx);
void B2Pwt_Begin(struct ScriptContext *ctx);
void B2Pwt_Round(struct ScriptContext *ctx);
void B2Pwt_Line(struct ScriptContext *ctx);
void B2Pwt_Battle(struct ScriptContext *ctx);
void B2Pwt_AfterBattle(struct ScriptContext *ctx);
void B2Pwt_Won(struct ScriptContext *ctx);
void B2Pwt_Lost(struct ScriptContext *ctx);
// Join Avenue (src/bw_cmds_h.inc)
void BwScript_AddObjectTemplates(void);
u32 BwScript_ObjectTemplateCount(void);
void BwScript_DebugJoin(int v);
void B2Join_Open(struct ScriptContext *ctx);
void B2Join_Who(struct ScriptContext *ctx);
void B2Join_Dream(struct ScriptContext *ctx);
void B2Join_Invite(struct ScriptContext *ctx);
void B2Join_PushShops(struct ScriptContext *ctx);
void B2Join_Recommend(struct ScriptContext *ctx);
void B2Join_PushServices(struct ScriptContext *ctx);
void B2Join_Pick(struct ScriptContext *ctx);
void B2Join_Do(struct ScriptContext *ctx);
void B2Join_Status(struct ScriptContext *ctx);
void B2Pwt_SceneWarp(struct ScriptContext *ctx);
// Pokéstar Studios (src/bw_cmds_i.inc)
void BwScript_DebugStar(int v);
void B2Star_PushMovies(struct ScriptContext *ctx);
void B2Star_MovieText(struct ScriptContext *ctx);
void B2Star_ChooseOwn(struct ScriptContext *ctx);
void B2Star_CheckOwn(struct ScriptContext *ctx);
void B2Star_Film(struct ScriptContext *ctx);
void B2Star_AfterFilm(struct ScriptContext *ctx);
void B2Star_PushScreens(struct ScriptContext *ctx);
void B2Star_Release(struct ScriptContext *ctx);
void B2Star_Pending(struct ScriptContext *ctx);
void B2Star_ReplayLine(struct ScriptContext *ctx);
void B2Star_PlayFilm(struct ScriptContext *ctx);
void B2Star_FilmDone(struct ScriptContext *ctx);
void B2Star_Review(struct ScriptContext *ctx);
void B2Star_DebutDue(struct ScriptContext *ctx);

u16 B2Pwt_Song(void);               // the World Tournament's battle theme against this opponent (0: not in one)
bool32 BwWild_WasPhenomenon(void);  // the wild battle came from shaking grass, a dust cloud...

void BwPlayEngineSE(u16 id);    // one of Black's sound effects, by its number

#endif // GUARD_BW_SCRIPT_H
