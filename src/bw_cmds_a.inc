// Black's script commands, part a (see bw_cmds_parts.inc).
//
// Most of this part is Black's global trainer scripts (script file 863): 3000 + trainer id is the
// script of a trainer NPC you talk to (5000 + id for a pair's second NPC, 0x0215a460), 3616 (Black 2: 3816) the one
// the field starts when trainers see you (0x021ae930). Both run here: a Unova trainer NPC's talk
// (BwScript_TrainerTalkScript, from field_control_avatar.c) and Black's sight check
// (BwScript_TrainerEye, from trainer_see.c) start them on our VM. Their data (lines, battle type,
// heal flag, prize item, pairs' second NPCs) is data/unova_trainer_eye.s (bw/trainers.py
// write_eye_data).

#ifdef BW_CMDS_ENUM
    BW_WAIT_TRAINER_EYE,   // TrainerEyeEventStart: the trainers who saw you walk up (Black 0x021ae754)
    BW_WAIT_MOVE_REPLACE,  // CallPokeMoveReplace: our summary screen's move choice, until we're back
    BW_WAIT_HM,            // HMCallSurf / HMCallWaterfall: until the field effect is done
    BW_WAIT_DIVE,          // HMCallDiving: Black's dive / surfacing events (0x021d2279 / 0x021d2359)
    BW_WAIT_MACHINE,       // the healing / Hall of Fame machine's balls (BwMachineStep)
#endif

#ifdef BW_CMDS_HELPERS
#include "constants/script_commands.h"
#include "field_effect.h"
#include "constants/field_effects.h"
#include "constants/trainer_types.h"
#include "pokemon_summary_screen.h"
#include "new_game.h"

// The Pokémon Center's healing machine (PokecenPlayHealingSequence: Black 0x021b2adc -> event 0x021c0844)
// and the Hall of Fame's (PlayHOFMachineSeq: 0x021b2ab0 -> 0x021c0ac0). The machine is the building of
// kind 3 / 8 within 5 tiles of the player (0x0218c584); a ball (building 98 of its pack, 0x0218c7f0) is
// set on it per party Pokémon (at most 6), one every 15 / 20 ticks with SE 0x568, at the table's offset
// from the machine (0x021da098 / 0x021da0e0: the page's BALL_AT). 10 ticks after the last, the balls and
// the machine play clip 0; the healing machine plays SEQ_ME_ASA (0x514) with it and, once the balls have
// played, removes them (0x021c0988). The Hall of Fame's waits for the machine and leaves its balls there.
// The page (unova3d.js propCommand ops 6-8) places and plays the balls. unverified: which party count the
// Hall of Fame's takes (0x0201aa1c; ours counts eggs too) and what clip mode 3 / 0x02029620(0, 6) do
#define BW_MACHINE_HEAL 3
#define BW_MACHINE_HOF 8
static EWRAM_DATA struct { u8 kind, count, placed, step; u16 t; } sBwMachine = {0};

static void BwMachineProp(u32 op, u32 anim)
{
    s16 x = gSaveBlock1Ptr->pos.x, z = gSaveBlock1Ptr->pos.y;
    const struct BwZoneMap *m = CurrentZoneMap();
    if (m)
    {
        x += m->x;
        z += m->y;
    }
    Web3D_PropCommand(op, sBwMachine.kind, x, z, anim);
}

// --- Castelia's rush (0x134, Black's overlay 55; src/data/bw_rush.h): the people hurrying along the
// streets of zones 32-34 and the bridge (254). Black: 32 records, each an actor it makes and walks
// (0x021f3c2c, 0x021f3d0c, step 0x021f4174): a spawner (up to 2 a zone, 0x021f3f30) puts someone at its
// lane's start every `wait` ticks of the day part (0 when nobody's there yet; at start the lanes are
// filled as if they'd been running, 0x021f405c); each walks `steps` tiles along the lane, one every
// `speed` ticks, and goes. Someone on the lane 0-2 tiles ahead (a walker, a person, the player) makes
// them step aside (0x021f3dd4): across the lane, away from where the other is going (or either way when
// the other walks the lane too), turned back at the lane's edge, and the same way from then on.
// Ours: the walkers are kept as Black keeps them, by zone tiles; only the ones near the player are
// object events (BW_RUSH_LIVE of them, local ids 0xC8 up - our maps have 16 object events, not 32
// actors). Not done: the chatter bubbles (0x021f43d8: a/1/5/9's sprites over the crowd, +0x16/+0x17), the
// one-in-ten walkers' other animations (mode 1: a/1/8/6 file 6's, until 0x7D0), Black's 12-frame walk for
// 6-tick steps (ours walks them at our normal 16).
#include "data/bw_rush.h"
#define BW_RUSH_COUNT 32
#define BW_RUSH_LIVE 8
#define BW_RUSH_LOCALID 0xC8
struct BwRushWalker
{
    bool8 on;
    u8 dir, side, look;     // side: the step-aside direction once chosen (0xFF: none yet)
    u8 sp, t, live;         // its spawner; frames to its next step; live: our object's slot + 1
    s16 x, z;               // Black's zone tile
    u16 left;               // steps to go
};
static EWRAM_DATA struct
{
    u16 zone;               // the zone + 1 that ran 0x134
    u16 map;                // the map our live objects are on (group << 8 | num)
    s16 timer[2];
    const struct BwRushZone *cfg;
    struct BwRushWalker w[BW_RUSH_COUNT];
} sBwRush = {0};

static const s8 sBwRushDelta[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};   // Black's directions

static u32 BwRushStepFrames(void)       // our walk for Black's ticks a step (0x021f40f4)
{
    u32 s = sBwRush.cfg->speed;
    return s <= 2 ? 4 : s <= 4 ? 8 : s <= 8 ? 16 : 32;
}

static u8 BwRushWalkAction(u32 dir)
{
    u32 s = sBwRush.cfg->speed, d = OurDir(dir);
    return s <= 2 ? GetWalkFasterMovementAction(d) : s <= 4 ? GetWalkFastMovementAction(d)
         : s <= 8 ? GetWalkNormalMovementAction(d) : GetWalkSlowMovementAction(d);
}

static struct ObjectEvent *BwRushObject(const struct BwRushWalker *w)
{
    u8 id;
    if (!w->live || TryGetObjectEventIdByLocalIdAndMap(BW_RUSH_LOCALID + w->live - 1,
            gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, &id))
        return NULL;
    return &gObjectEvents[id];
}

static void BwRushUnlive(struct BwRushWalker *w)
{
    struct ObjectEvent *o = BwRushObject(w);
    if (o)
        RemoveObjectEvent(o);
    w->live = 0;
}

static void BwRushLive(struct BwRushWalker *w)     // near the player: an object event; far: none
{
    s16 lx, ly, px = gSaveBlock1Ptr->pos.x, py = gSaveBlock1Ptr->pos.y;
    bool32 near;
    ToLocal(w->x, w->z, &lx, &ly);
    near = lx >= 0 && ly >= 0 && lx < gMapHeader.mapLayout->width && ly < gMapHeader.mapLayout->height
        && lx >= px - 10 && lx <= px + 10 && ly >= py - 10 && ly <= py + 8;   // past the 3D view's edges
    if (!near)
    {
        if (w->live)
            BwRushUnlive(w);
        return;
    }
    if (!w->live)
    {
        u32 k, i, used = 0;
        u8 id;
        for (i = 0; i < BW_RUSH_COUNT; i++)
            if (sBwRush.w[i].live)
                used |= 1 << (sBwRush.w[i].live - 1);
        for (k = 0; k < BW_RUSH_LIVE && (used & (1 << k)); k++)
            ;
        if (k == BW_RUSH_LIVE)
            return;
        id = SpawnSpecialObjectEventParameterized(BwObjCodeGfx(w->look), MOVEMENT_TYPE_NONE, BW_RUSH_LOCALID + k,
                                                  lx + MAP_OFFSET, ly + MAP_OFFSET, 3);
        if (id >= OBJECT_EVENTS_COUNT)
            return;
        w->live = k + 1;
        ObjectEventTurn(&gObjectEvents[id], OurDir(w->dir));
    }
}

static bool32 BwRushTaken(s16 x, s16 z, const struct BwRushWalker *self)   // someone on this zone tile
{
    u32 i;
    s16 lx, ly;
    struct ObjectEvent *p = &gObjectEvents[gPlayerAvatar.objectEventId];
    for (i = 0; i < BW_RUSH_COUNT; i++)
        if (sBwRush.w[i].on && &sBwRush.w[i] != self && sBwRush.w[i].x == x && sBwRush.w[i].z == z)
            return TRUE;
    ToLocal(x, z, &lx, &ly);
    lx += MAP_OFFSET;
    ly += MAP_OFFSET;
    if ((p->currentCoords.x == lx && p->currentCoords.y == ly) || (p->previousCoords.x == lx && p->previousCoords.y == ly))
        return TRUE;
    i = GetObjectEventIdByXY(lx, ly);
    return i < OBJECT_EVENTS_COUNT && (!self || BwRushObject(self) != &gObjectEvents[i]);
}

static void BwRushSpawn(u32 sp, u32 off)     // 0x021f3f9c: someone at spawner sp's start, `off` tiles in
{
    const u16 *s = sBwRush.cfg->sp[sp];
    struct BwRushWalker *w = NULL;
    s16 x, z;
    u32 i;
    for (i = 0; i < BW_RUSH_COUNT && !w; i++)       // 0x021f3b20: the first free record
        if (!sBwRush.w[i].on)
            w = &sBwRush.w[i];
    if (!w || off >= s[5])
        return;
    if (s[4] <= 1)
    {
        x = s[2] + Random() % (s[3] - s[2] + 1);
        z = s[4] == 0 ? s[0] - off : s[0] + off;
    }
    else
    {
        x = s[4] == 2 ? s[2] - off : s[2] + off;
        z = s[0] + Random() % (s[1] - s[0] + 1);
    }
    if (BwRushTaken(x, z, NULL))                     // 0x021f3b48: someone's there already
        return;
    memset(w, 0, sizeof(*w));
    w->on = TRUE;
    w->dir = s[4] & 3;
    w->side = 0xFF;
    w->sp = sp;
    w->look = sBwRush.cfg->looks[Random() % max(1, sBwRush.cfg->lookCount)];
    w->x = x;
    w->z = z;
    w->left = s[5] - off;
    w->t = 1;
}

static void BwRushGo(struct BwRushWalker *w)     // 0x021f3dbc: the record free, its actor gone
{
    BwRushUnlive(w);
    w->on = FALSE;
}

static void BwRushStep(struct BwRushWalker *w)   // 0x021f4174 state 1: one step, or aside, or gone
{
    const u16 *s = sBwRush.cfg->sp[w->sp];
    s16 nx, nz;
    u32 d, k;
    bool32 blocked = FALSE;
    struct ObjectEvent *o;
    if (w->left == 0)
    {
        BwRushGo(w);
        return;
    }
    for (k = 1; k <= 2 && !blocked; k++)         // 0x021f42ac / 0x021f4318: 0-2 tiles ahead, on the lane
        blocked = BwRushTaken(w->x + sBwRushDelta[w->dir][0] * k, w->z + sBwRushDelta[w->dir][1] * k, w);
    d = w->dir;
    if (blocked)                                 // 0x021f3dd4: aside
    {
        if (w->side == 0xFF)
            w->side = (w->dir <= 1 ? 2 : 0) + (Random() & 1);
        d = w->side;
        nx = w->x + sBwRushDelta[d][0];
        nz = w->z + sBwRushDelta[d][1];
        if (d <= 1 ? (nz < s[0] || nz > s[1]) : (nx < s[2] || nx > s[3]))
        {
            d ^= 1;                              // 0x021642a4: the other way
            w->side = d;
        }
    }
    nx = w->x + sBwRushDelta[d][0];
    nz = w->z + sBwRushDelta[d][1];
    if (BwRushTaken(nx, nz, w))                  // ours: someone on the very tile - wait a step
    {
        w->t = BwRushStepFrames();
        return;
    }
    w->x = nx;
    w->z = nz;
    if (!blocked)
        w->left--;
    w->t = BwRushStepFrames();
    o = BwRushObject(w);
    if (o)
    {
        ObjectEventClearHeldMovement(o);
        ObjectEventSetHeldMovement(o, BwRushWalkAction(d));
    }
}

static void BwRushStop(void)
{
    u32 i;
    for (i = 0; i < BW_RUSH_COUNT; i++)
        if (sBwRush.w[i].on)
            BwRushGo(&sBwRush.w[i]);
    sBwRush.zone = 0;
}

static void BwRushInit(void)                     // 0x134 (0x021f39c1)
{
    u32 i, k, n;
    u16 zone = BwScript_CurrentZone();
    const struct BwRushZone *cfg = NULL;
    if (BW_B2)
        return;
    for (i = 0; i < ARRAY_COUNT(sBwRushZones); i++)
        if (sBwRushZones[i].zone == zone)
            cfg = &sBwRushZones[i];
    if (!cfg)
        return;
    if (sBwRush.zone == zone + 1)                // already running (the zone's script again)
        return;
    BwRushStop();
    for (i = 0; i < BW_RUSH_LIVE; i++)           // a saved game's: our walkers aren't kept in the save
        RemoveObjectEventByLocalIdAndMap(BW_RUSH_LOCALID + i, gSaveBlock1Ptr->location.mapNum,
                                         gSaveBlock1Ptr->location.mapGroup);
    memset(&sBwRush, 0, sizeof(sBwRush));
    sBwRush.zone = zone + 1;
    sBwRush.cfg = cfg;
    sBwRush.map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    for (k = 0; k < cfg->spawners && k < 2; k++)   // 0x021f405c: the lanes as if running: one every
    {                                              // wait/6 tiles (Black's 6 ticks a step)
        s16 wait = cfg->wait[BwScript_DayPart() % 5];
        if (wait <= 0)
            continue;
        n = cfg->sp[k][5] * 6 / wait;
        for (i = 0; i < n; i++)
            BwRushSpawn(k, i * wait / 6);
    }
}

static void BwRushFrame(void)                    // every overworld frame (0x021f3aa5)
{
    u32 i, k;
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    if (!sBwRush.zone)
        return;
    if (BwScript_CurrentZone() + 1 != sBwRush.zone)
    {
        BwRushStop();
        return;
    }
    if (map != sBwRush.map)                      // a new map: its objects are new ones
    {
        sBwRush.map = map;
        for (i = 0; i < BW_RUSH_COUNT; i++)
            sBwRush.w[i].live = 0;
    }
    if (!(gMain.vblankCounter1 & 1))             // a Black tick: the spawners (0x021f3f30)
    {
        s16 wait = sBwRush.cfg->wait[BwScript_DayPart() % 5];
        for (k = 0; k < sBwRush.cfg->spawners && k < 2; k++)
            if (wait > 0 && ++sBwRush.timer[k] >= wait)
            {
                sBwRush.timer[k] = 0;
                BwRushSpawn(k, 0);
            }
    }
    for (i = 0; i < BW_RUSH_COUNT; i++)
    {
        struct BwRushWalker *w = &sBwRush.w[i];
        if (!w->on)
            continue;
        if (w->t && --w->t == 0)
            BwRushStep(w);
        if (w->on)
            BwRushLive(w);
    }
}

static void BwMachineStart(u32 kind, u32 count)
{
    sBwMachine.kind = kind;
    sBwMachine.count = count > PARTY_SIZE ? PARTY_SIZE : count;
    sBwMachine.placed = sBwMachine.step = 0;
    sBwMachine.t = 0;
}

static bool32 BwMachineStep(void)      // TRUE while it runs; ours ticks twice per Black tick
{
    u32 period = sBwMachine.kind == BW_MACHINE_HEAL ? 15 : 20, t = sBwMachine.t++;
    switch (sBwMachine.step)
    {
    case 0:     // the balls, one by one
        if (t % (2 * period) == 0 && sBwMachine.placed < sBwMachine.count)
        {
            BwMachineProp(6, sBwMachine.placed++);
            PlayBwSE(0x568, SE_BALL);
        }
        if (sBwMachine.placed >= sBwMachine.count)
            sBwMachine.step = 1, sBwMachine.t = 0;
        return TRUE;
    case 1:
        if (t <= 2 * 10)
            return TRUE;
        BwMachineProp(8, 0);
        if (sBwMachine.kind == BW_MACHINE_HEAL && !PlayBwFanfare(MUS_BW_ME_ASA))
            PlayFanfare(MUS_HEAL);
        sBwMachine.step = 2, sBwMachine.t = 0;
        return TRUE;
    case 2:     // until they've played (the page counts the balls and the machine)
        if (t < 4 || Web3D_PropBusy() || (sBwMachine.kind == BW_MACHINE_HEAL && !IsFanfareTaskInactive()))
            return TRUE;
        if (sBwMachine.kind == BW_MACHINE_HEAL)
            BwMachineProp(7, 0);
        sBwMachine.step = 3;
        return FALSE;
    }
    return FALSE;
}

struct BwTrainerMsg { u16 tid, type; const u8 *text; };
struct BwTrainerEyeInfo { u8 btype, heal; u16 prize; };
extern const struct BwTrainerMsg gBwTrainerMsgs[];
extern const struct BwTrainerMsg gB2TrainerMsgs[];
extern const u32 gBwTrainerMsgCount;
extern const u32 gB2TrainerMsgCount;
extern const struct BwTrainerEyeInfo gBwTrainerEyeInfo[];
extern const struct BwTrainerEyeInfo gB2TrainerEyeInfo[];
extern const u32 gBwTrainerEyeInfoCount;
extern const u32 gB2TrainerEyeInfoCount;
extern const u16 gBwSecondTrainerNpcs[][2];
extern const u16 gB2SecondTrainerNpcs[][2];   // (zone, NPC id): script 5000 + trainer
extern const u32 gBwSecondTrainerNpcCount;
extern const u32 gB2SecondTrainerNpcCount;

u8 BwNpc_MoveCode(struct ObjectEvent *obj);              // src/bw_npc.c
void BwNpc_SetMoveCode(struct ObjectEvent *obj, u8 code);
void BwNpc_Reveal(struct ObjectEvent *obj);                  // a hidden NPC (51-54) jumps out of its cover

// Black 0x021ae930: 0xE2 << 4 - the script after the trainers' (3000 + trainer); Black 2's is after
// its 815 (its trainer script file 1239: 0-814 the trainers', 815 the talk, 816 the sight script)
#define BW_TRAINER_EYE_SCRIPT (BW_B2 ? 3816 : 3616)

// Black's trainer data a/0/9/2 through 0x0202a230: field 2 (byte 2) the battle type (0 single,
// 1 double, 2 triple, 3 rotation), field 9 (byte 16 bit 0) "heals you", field 11 (u16 at 18) the
// item it gives
static const struct BwTrainerEyeInfo *BwTrainerInfo(u16 tid)
{
    static const struct BwTrainerEyeInfo sNone = {0};
    return tid < BW_G(TrainerEyeInfoCount) ? &BW_G(TrainerEyeInfo)[tid] : &sNone;
}

// TrainerGetFieldAction (0x021aecc1): 1 heals you, 2 gives an item, else 0
static u16 BwTrainerFieldAction(u16 tid)
{
    if (BwTrainerInfo(tid)->heal)
        return 1;
    return BwTrainerInfo(tid)->prize ? 2 : 0;
}

// 0x0202a310: the first line of the index with this trainer and type; none: an empty buffer
static const u8 *BwTrainerMsg(u16 tid, u16 type)
{
    static const u8 sEmpty[] = _("");
    u32 i;
    for (i = 0; i < BW_G(TrainerMsgCount); i++)
        if (BW_G(TrainerMsgs)[i].tid == tid && BW_G(TrainerMsgs)[i].type == type)
            return BW_G(TrainerMsgs)[i].text;
    return sEmpty;
}

// 0x0215a460: a trainer script's id -> its trainer
static u16 BwTrainerOfScript(u16 scrid)
{
    return scrid < 5000 ? scrid - 3000 : scrid - 5000;
}

// Black's actor id (the NPC's id, actor +8) of one of our objects (the reverse of LocalIdOf)
static u16 BwActorOfLocalId(u8 localId)
{
    u32 i, j;
    u16 map = BwCurrentMap();
    if (localId == LOCALID_PLAYER)
        return BW_PLAYER_ACTOR;
    if (localId >= BW_DYN_LOCALID_FIRST && localId < BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS)
        return sDynActors[localId - BW_DYN_LOCALID_FIRST] ? sDynActors[localId - BW_DYN_LOCALID_FIRST] - 1 : 0;
    for (i = 0; i < BW_COUNT(MapActors); i++)
    {
        if (BW_TAB(MapActors)[i].map != map)
            continue;
        for (j = 0; j < BW_TAB(MapActors)[i].count; j++)
            if (BW_TAB(MapActors)[i].ids[j][1] == localId)
                return BW_TAB(MapActors)[i].ids[j][0];
    }
    return 0;
}

// Black's trainer of an NPC: ours have the converter's trainerbattle script (import_bw.py
// trainer_script) or a table trainer's (0x1F3 / 0x1F6 / 0x1F7); 0: not a Unova trainer
static u16 BwTrainerOfScriptPtr(const u8 *script)
{
    u16 opp;
    if (!script || script[0] != SCR_OP_TRAINERBATTLE)
        return 0;
    opp = ((const TrainerBattleParameter *)(script + TRAINERBATTLE_OPCODE_OFFSET))->params.opponentA;
    if (opp <= BW_TR_START || opp >= BW_TR_START + BW_TR_COUNT)
        return 0;
    return opp - BW_TR_START;
}

static u16 BwTrainerOfObject(u8 objId)
{
    return BwTrainerOfScriptPtr(GetObjectEventScriptPointerByObjectEventId(objId));
}

// the NPC's Black script id: 5000 + trainer for a pair's second NPC, else 3000 + trainer.
// A table trainer's second NPC (0x1F3 gives it 5000 + id) is in bw_script.c's sBwSecondNpcsSet.
static u16 BwTrainerScriptOfObject(u8 objId, u16 tid, u16 zone)
{
    u16 actor = BwActorOfLocalId(gObjectEvents[objId].localId);
    u32 i;
    for (i = 0; i < BW_G(SecondTrainerNpcCount); i++)
        if (BW_G(SecondTrainerNpcs)[i][0] == zone && BW_G(SecondTrainerNpcs)[i][1] == actor)
            return 5000 + tid;
    for (i = 0; i < ARRAY_COUNT(sBwSecondNpcsSet); i++)
        if (sBwSecondNpcsSet[i][0] == zone + 1 && sBwSecondNpcsSet[i][1] == actor)
            return 5000 + tid;
    return 3000 + tid;
}

// --- the trainers who saw you (Black's script work +68: two 28-byte records, 0x02159124)
enum
{
    BW_EYE_TURN, BW_EYE_TURN_WAIT, BW_EYE_MARK, BW_EYE_MARK_WAIT, BW_EYE_PAUSE, BW_EYE_WALK,
    BW_EYE_WALK_WAIT, BW_EYE_SETTLE, BW_EYE_PLAYER, BW_EYE_PLAYER_WAIT, BW_EYE_END, BW_EYE_DONE,
};

struct BwEye
{
    u8 objId;       // +0 the actor (ours); 0xFF none
    u8 dist;        // +4 tiles to the player (0x021ae348)
    u8 dir;         // +8 the way it looks at the player (ours)
    u16 scrid;      // +12 its script id
    u16 tid;        // +16 its trainer
    u16 btype;      // +20 0 one trainer, 1 a pair (one double trainer), 2 two trainers
    bool8 task;     // +24 TrainerEyeEventInit made its walk
    bool8 hop;      // a hidden trainer: it jumps out, no "!"
    u8 state;
    u8 timer;
};
// plain static like sVm: the sight script reads them again after the battle
static struct BwEye sBwEye[2];
static u16 sBwTrainerScrid;          // the running trainer script's own id (script +4, 0x02158f8c)
static u8 sBwTalkObj;
static u16 sBwTalkScrid;

static struct BwEye *BwEyeAt(u16 index)
{
    return index < 2 ? &sBwEye[index] : NULL;
}

static struct ObjectEvent *BwEyeObject(const struct BwEye *e)
{
    if (e->objId >= OBJECT_EVENTS_COUNT || !gObjectEvents[e->objId].active)
        return NULL;
    return &gObjectEvents[e->objId];
}

static void BwEyeMove(struct ObjectEvent *obj, u8 action, u32 count)
{
    u8 *moves = MoveListFor(obj->localId);
    u32 n;
    for (n = 0; n < count && n < 63; n++)
        moves[n] = action;
    moves[n] = MOVEMENT_ACTION_STEP_END;
    ScriptMovement_StartObjectMovementScript(obj->localId, obj->mapNum, obj->mapGroup, moves);
}

static bool32 BwEyeMoveDone(struct ObjectEvent *obj)
{
    return ScriptMovement_IsObjectMovementFinished(obj->localId, obj->mapNum, obj->mapGroup);
}

// One trainer's walk (Black's task 0x021ae754 runs both; states 0x021d9348). Ticks are 2 frames.
//  0-4: it turns the way it saw you (code 51-54, a hidden one: it jumps out instead, 7-8, no "!")
//  5-6: the "!" balloon (0x021bb528); 9: 30 ticks; 10-12: walks until it is next to you;
//  13: 8 ticks; 14-15: you turn to it (only for the first, or for each of two trainers);
//  16: its move code becomes 0 (0x0216e0e8): it stands there
static bool32 BwEyeStep(struct BwEye *e, u32 index)
{
    struct ObjectEvent *obj = BwEyeObject(e);
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!e->task || e->state == BW_EYE_DONE)
        return FALSE;
    if (!obj)
    {
        e->state = BW_EYE_DONE;
        return FALSE;
    }
    switch (e->state)
    {
    case BW_EYE_TURN:
        if (BwNpc_MoveCode(obj) >= 51 && BwNpc_MoveCode(obj) <= 54)
        {
            // state 7: actor command 101 (0x65, a hop in place)
            static const u8 sHop[] = {0x65, 0, 1, 0, 0xFE, 0, 0, 0};
            BwNpc_Reveal(obj);
            SetObjectEventDirection(obj, e->dir);
            StartMovement(BwActorOfLocalId(obj->localId), sHop, sizeof(sHop));
            e->hop = TRUE;
            e->state = BW_EYE_TURN_WAIT;
            break;
        }
        BwEyeMove(obj, GetFaceDirectionMovementAction(e->dir), 1);
        e->state = BW_EYE_TURN_WAIT;
        break;
    case BW_EYE_TURN_WAIT:
        if (BwEyeMoveDone(obj))
        {
            e->timer = 0;
            e->state = e->hop ? BW_EYE_PAUSE : BW_EYE_MARK;
        }
        break;
    case BW_EYE_MARK:
        ObjectEventGetLocalIdAndMap(obj, &gFieldEffectArguments[0], &gFieldEffectArguments[1], &gFieldEffectArguments[2]);
        FieldEffectStart(FLDEFF_EXCLAMATION_MARK_ICON);
        e->state = BW_EYE_MARK_WAIT;
        break;
    case BW_EYE_MARK_WAIT:
        if (!FieldEffectActiveListContains(FLDEFF_EXCLAMATION_MARK_ICON))
        {
            e->timer = 0;
            e->state = BW_EYE_PAUSE;
        }
        break;
    case BW_EYE_PAUSE:      // state 9: 30 ticks
        if (++e->timer >= 30 * 2)
            e->state = BW_EYE_WALK;
        break;
    case BW_EYE_WALK:       // states 10-12: a step while it is more than one tile away
        if (e->dist <= 1)
        {
            e->timer = 0;
            e->state = BW_EYE_SETTLE;
            break;
        }
        BwEyeMove(obj, GetWalkNormalMovementAction(e->dir), e->dist - 1);
        e->state = BW_EYE_WALK_WAIT;
        break;
    case BW_EYE_WALK_WAIT:
        if (BwEyeMoveDone(obj))
        {
            e->timer = 0;
            e->state = BW_EYE_SETTLE;
        }
        break;
    case BW_EYE_SETTLE:     // state 13: 8 ticks
        if (++e->timer >= 8 * 2)
            e->state = BW_EYE_PLAYER;
        break;
    case BW_EYE_PLAYER:     // state 14: the player turns to the trainer (+36 index 0, or two trainers)
    {
        u8 dir = GetDirectionToFace(player->currentCoords.x, player->currentCoords.y,
                                    obj->currentCoords.x, obj->currentCoords.y);
        if (dir != player->facingDirection && (index == 0 || e->btype == 2))
        {
            BwEyeMove(player, GetFaceDirectionMovementAction(dir), 1);
            e->state = BW_EYE_PLAYER_WAIT;
        }
        else
        {
            e->state = BW_EYE_END;
        }
        break;
    }
    case BW_EYE_PLAYER_WAIT:
        if (BwEyeMoveDone(player))
            e->state = BW_EYE_END;
        break;
    case BW_EYE_END:        // state 16: move code 0, it stands (and keeps its place after the battle)
        SetTrainerMovementType(obj, GetTrainerFacingDirectionMovementType(obj->facingDirection));
        TryOverrideTemplateCoordsForObjectEvent(obj, GetTrainerFacingDirectionMovementType(obj->facingDirection));
        OverrideTemplateCoordsForObjectEvent(obj);
        e->state = BW_EYE_DONE;
        break;
    }
    return e->state != BW_EYE_DONE;
}

// starts a script the field starts (Black 0x02158920) on our VM in the zone you're in
static bool32 BwStartFieldScript(struct ScriptContext *ctx, u16 scrid)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    if (!m || m->zone >= BW_COUNT(Zones))
        return FALSE;
    memset(&sVm, 0, offsetof(typeof(sVm), temps));
    sVm.zone = m->zone;
    BW_TRACE("[bw] start zone %d script %d (field)", sVm.zone, scrid);
    SpawnCompanionsHere();
    if (!PushScript(scrid, BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, FALSE))
        return FALSE;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
    return TRUE;
}

// a trainer script, as Black's 0x02158920: work 0x8011 is the actor it starts with (0x02158f94)
static bool32 BwStartTrainerScript(struct ScriptContext *ctx, u16 scrid, u8 objId)
{
    if (!BwStartFieldScript(ctx, scrid))
        return FALSE;
    sBwTrainerScrid = scrid;
    if (objId < OBJECT_EVENTS_COUNT)
        BwVarSet(0x8011, BwActorOfLocalId(gObjectEvents[objId].localId));
    return TRUE;
}

void Script_BwTrainerTalk(struct ScriptContext *ctx)
{
    BwStartTrainerScript(ctx, sBwTalkScrid, sBwTalkObj);
}

void Script_BwTrainerEye(struct ScriptContext *ctx)
{
    BwStartTrainerScript(ctx, BW_TRAINER_EYE_SCRIPT, sBwEye[0].objId);
}

// one-command scripts (callnative, end) for the field to start
struct PACKED BwNativeScript { u8 op; void (*func)(struct ScriptContext *); u8 end; };
static const struct BwNativeScript sBwTrainerTalkScript = {SCR_OP_CALLNATIVE, Script_BwTrainerTalk, SCR_OP_END};
static const struct BwNativeScript sBwTrainerEyeScript = {SCR_OP_CALLNATIVE, Script_BwTrainerEye, SCR_OP_END};

// field_control_avatar.c: talking to a Unova trainer NPC runs Black's script 3000 / 5000 + trainer
const u8 *BwScript_TrainerTalkScript(u8 objectEventId, const u8 *script)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    u16 tid = BwTrainerOfScriptPtr(script);
    if (!m || !tid || objectEventId >= OBJECT_EVENTS_COUNT)
        return script;
    sBwTalkObj = objectEventId;
    sBwTalkScrid = BwTrainerScriptOfObject(objectEventId, tid, m->zone);
    return (const u8 *)&sBwTrainerTalkScript;
}

// Black 0x0218b6ac: party Pokémon that can battle (not an Egg, HP left)
static u32 BwBattlersCount(void)
{
    u32 i, n = 0;
    for (i = 0; i < gPlayerPartyCount; i++)
        if (!GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && GetMonData(&gPlayerParty[i], MON_DATA_HP))
            n++;
    return n;
}

// 0x021ae1fc: the first trainer (other than `skip`) who sees you and hasn't been beaten
// (0x021ae288 its sight, 0x021ae890 its flag) -> e (0x021ae8b4)
static bool32 BwFindEye(u8 skip, struct BwEye *e, u16 zone)
{
    s16 px, py;
    u32 i;
    PlayerGetDestCoords(&px, &py);
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *obj = &gObjectEvents[i];
        u16 tid;
        u8 dist;
        if (!obj->active || obj->isPlayer || i == skip)
            continue;
        if (obj->trainerType != TRAINER_TYPE_NORMAL && obj->trainerType != TRAINER_TYPE_SEE_ALL_DIRECTIONS)
            continue;
        if (!BW_B2 && zone == 97 && obj->currentElevation == 14)   // Driftveil Gym: on a walkway of another height
            continue;
        tid = BwTrainerOfObject(i);
        if (!tid || FlagGet(GetTrainerFlagId(BW_TR_START + tid)))
            continue;
        dist = TrainerSee_ApproachDistance(obj);
        if (!dist)
            continue;
        memset(e, 0, sizeof(*e));
        e->objId = i;
        e->dist = dist;
        e->dir = GetDirectionToFace(obj->currentCoords.x, obj->currentCoords.y, px, py);
        e->tid = tid;
        e->scrid = BwTrainerScriptOfObject(i, tid, zone);
        return TRUE;
    }
    return FALSE;
}

// trainer_see.c: Black's sight check (0x021ae0cc). -1: not Unova (ours runs); 0: nobody;
// 1: the sight script runs. A single trainer with two Pokémon able to battle: a second one who
// sees you too makes it a battle with both (type 2); a double trainer needs two (and brings its
// pair's other NPC, 0x021ae8d4, the same way and distance: type 1); triple / rotation need three.
s32 BwScript_TrainerEye(void)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    struct BwEye e0, e1;
    u32 count, btype;
    if (!m || m->zone >= BW_COUNT(Zones))
        return -1;
    if (!BwFindEye(0xFF, &e0, m->zone))
        return 0;
    memset(&e1, 0, sizeof(e1));
    e1.objId = 0xFF;
    btype = BwTrainerInfo(e0.tid)->btype;
    count = BwBattlersCount();
    if (btype == 0)
    {
        if (count >= 2 && BwFindEye(e0.objId, &e1, m->zone))
            e0.btype = e1.btype = 2;
    }
    else if (btype == 1)
    {
        u32 i;
        if (count < 2)
            return 0;
        // unverified: Black takes only an actor with a sight kind (event type); ours: any NPC with
        // the same trainer (a pair's NPC with no sight range has no trainer type here)
        for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        {
            if (i != e0.objId && gObjectEvents[i].active && !gObjectEvents[i].isPlayer && BwTrainerOfObject(i) == e0.tid)
            {
                e1.objId = i;
                e1.dist = e0.dist;
                e1.dir = e0.dir;
                e1.tid = e0.tid;
                e1.scrid = BwTrainerScriptOfObject(i, e0.tid, m->zone);
                break;
            }
        }
        e0.btype = e1.btype = 1;
    }
    else if (count < 3)
    {
        return 0;
    }
    sBwEye[0] = e0;
    sBwEye[1] = e1;
    gSelectedObjectEvent = e0.objId;
    gSpecialVar_LastTalked = gObjectEvents[e0.objId].localId;
    gTrainerApproachedPlayer = FALSE;
    ScriptContext_SetupScript((const u8 *)&sBwTrainerEyeScript);
    return 1;
}

// ==== the rest of part a

// --- WordSet*: a/0/0/2 text files into a word buffer (Black 0x0201edd0: a line past the file's end
// leaves the buffer empty, 0x0201ed64)
extern const u8 *const gBwWordFile0[], *const gBwWordFile43[], *const gBwWordFile160[],
    *const gBwWordFile191[], *const gBwWordFile231[];
extern const u8 *const gB2WordFile0[], *const gB2WordFile43[], *const gB2WordFile160[],
    *const gB2WordFile191[], *const gB2WordFile231[];
extern const u32 gBwWordFile0Count, gBwWordFile43Count, gBwWordFile160Count, gBwWordFile191Count,
    gBwWordFile231Count;
extern const u32 gB2WordFile0Count, gB2WordFile43Count, gB2WordFile160Count, gB2WordFile191Count,
    gB2WordFile231Count;

static void BwWordSet(u8 buf, const u8 *const *file, u32 count, u32 line)
{
    if (line < count)
        StringCopy(Buffer(buf), file[line]);
    else
        Buffer(buf)[0] = EOS;
}

// --- ActorGetUserParam: an NPC's entity params (data/unova_trainer_eye.s)
struct BwNpcUserParams { u16 zone, uid, param[3]; };
extern const struct BwNpcUserParams gBwNpcUserParams[];
extern const struct BwNpcUserParams gB2NpcUserParams[];
extern const u32 gBwNpcUserParamCount;
extern const u32 gB2NpcUserParamCount;

// --- FieldSetTeleportZone / FieldSetNextZone(Here): Black's game data +0x15C (+112: the teleport
// point, 1..17) and +0x168 (a location: zone, dir, x, y, z), here for this session only
static u16 sBwTeleportZone;
static struct { bool8 set; u16 zone, dir, x, y, z; } sBwNextZone;
static bool8 sBwE5Told;   // CMD_E5's flag (Black's save block 33 +0x602), this session only

static u16 sBwMoveDest[2];

// a move goes and the ones after it move up (as field_specials.c's move deleter)
static void BwDeleteMove(struct Pokemon *mon, u32 slot)
{
    u32 i;
    u16 none = MOVE_NONE;
    u8 zero = 0;
    RemoveMonPPBonus(mon, slot);
    for (i = slot; i < MAX_MON_MOVES - 1; i++)
    {
        u16 mv = GetMonData(mon, MON_DATA_MOVE1 + i + 1);
        u8 pp = GetMonData(mon, MON_DATA_PP1 + i + 1);
        u8 bonuses = GetMonData(mon, MON_DATA_PP_BONUSES);
        u8 b = (bonuses >> (2 * (i + 1))) & 3;
        bonuses = (bonuses & ~(3 << (2 * i)) & ~(3 << (2 * (i + 1)))) | (b << (2 * i));
        SetMonData(mon, MON_DATA_MOVE1 + i, &mv);
        SetMonData(mon, MON_DATA_PP1 + i, &pp);
        SetMonData(mon, MON_DATA_PP_BONUSES, &bonuses);
    }
    SetMonData(mon, MON_DATA_MOVE1 + MAX_MON_MOVES - 1, &none);
    SetMonData(mon, MON_DATA_PP1 + MAX_MON_MOVES - 1, &zero);
}

// --- the player's height moving: PlayerMoveToYAsync (0x76) and the dive's sink. Black's actor-move
// task (0x021c78dc, tick 0x021c7a7c; the dive's 0x021c7858 -> 0x021c7878 likewise): from the actor's
// position when it starts (+28), each field tick count (+12) goes up by one to ticks (+14), and the
// actor stands at start + offset * t (0x021c7940: t = count / ticks as fx32, rounded, then
// (offset * t + 2048) >> 12); mode 1 (+8: ticks given negative) runs t from ticks back to 0. It
// stays there afterwards, until a map change makes the actor anew.
// Not drawn: our 3D scene stands the player on the ground (platform/web3d.c's sprites and camera
// point); BwScript_PlayerLiftY gives the offset for web3d.c / the gimmick lift hook to add.
static struct
{
    bool8 on;
    bool8 back;     // mode 1
    u16 ticks;
    u16 map;        // the map it started on
    s32 dy;         // the offset (fx32 world units, only y: x and z are 0 in every caller)
    u32 start;      // gMain.vblankCounter1 when it started
} sBwPlayerLift;

static u16 BwMapId(void)
{
    return ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
}

static void BwPlayerLiftStart(s32 ticks, s32 dy)
{
    sBwPlayerLift.on = TRUE;
    sBwPlayerLift.back = ticks < 0;
    sBwPlayerLift.ticks = ticks < 0 ? -ticks : ticks;
    sBwPlayerLift.dy = dy;
    sBwPlayerLift.map = BwMapId();
    sBwPlayerLift.start = gMain.vblankCounter1;
}

bool32 BwScript_PlayerLiftY(s32 *dy)
{
    u32 count, n;
    s32 t;
    if (!sBwPlayerLift.on || sBwPlayerLift.map != BwMapId())
        return FALSE;
    count = (gMain.vblankCounter1 - sBwPlayerLift.start) / 2 + 1;   // one step a Black tick (2 frames)
    if (count > sBwPlayerLift.ticks)
        count = sBwPlayerLift.ticks;
    n = sBwPlayerLift.back ? sBwPlayerLift.ticks - count : count;
    t = sBwPlayerLift.ticks ? (s32)((n * 8192 + sBwPlayerLift.ticks) / (2 * sBwPlayerLift.ticks)) : 4096;   // round(n / ticks * 4096)
    *dy = (s32)(((s64)sBwPlayerLift.dy * t + 2048) >> 12);
    return TRUE;
}

// --- the Abyssal Ruins' steps (CMD_E9 reads them): Black's step check 0x0218ac08 (from the field's
// step events 0x0218a9b0, before the Day Care's 0x0218ab50): in the zones of 0x0209dfb8 (0x02013ffc)
// 0x021d220c starts a global script when the count (save block 28 +126) is one of table 0x021dd6bc's,
// or is past 500; then the count goes up by one. A map change into any other zone sets it back to 0
// (0x02164434); ours does that on the next step there (the ruins are only reached through other zones).
static const u16 sBwRuinsZones[] = {245, 246, 247, 248};
static const u16 sBwRuinsSteps[][2] = {{0, 10461}, {100, 10462}, {300, 10463}, {450, 10464}, {500, 10465}};
#define BW_RUINS_STEPS_MAX    500     // 0x021d224a
#define BW_RUINS_SCRIPT_PAST  10465   // 0x021d225a: 0x28E1
#define B2_RUINS_SCRIPTS      10      // Black 2's same five are 10471-10475 (its overlay 33's table at +0x5a20)

static u16 sBwStepScrid;
static void Script_BwRuinsStep(struct ScriptContext *ctx)
{
    BwStartFieldScript(ctx, sBwStepScrid);
}
static const struct BwNativeScript sBwRuinsStepScript = {SCR_OP_CALLNATIVE, Script_BwRuinsStep, SCR_OP_END};

// field_control_avatar.c: every step in Unova. TRUE: a script started
bool32 BwScript_RuinsStep(void)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    u16 *steps = &gPokemonStoragePtr->unova.ruinsSteps;
    u16 scrid = 0;
    u32 i;
    for (i = 0; m && i < ARRAY_COUNT(sBwRuinsZones) && sBwRuinsZones[i] != m->zone; i++)
        ;
    if (!m || i == ARRAY_COUNT(sBwRuinsZones))
    {
        *steps = 0;
        return FALSE;
    }
    for (i = 0; i < ARRAY_COUNT(sBwRuinsSteps); i++)
        if (*steps == sBwRuinsSteps[i][0])
            scrid = sBwRuinsSteps[i][1];
    if (!scrid && *steps > BW_RUINS_STEPS_MAX)
        scrid = BW_RUINS_SCRIPT_PAST;
    (*steps)++;
    if (!scrid)
        return FALSE;
    sBwStepScrid = scrid + (BwScript_IsB2() ? B2_RUINS_SCRIPTS : 0);
    ScriptContext_SetupScript((const u8 *)&sBwRuinsStepScript);
    return TRUE;
}

// --- HMCallDiving: Black's dive spots (src/data/bw_dive.h, bw/dive.py) and its two events
#include "data/bw_dive.h"
static struct { u16 zone, x, z; u8 phase; } sBwDive;   // phase: 0 surfacing, 1 / 2 diving (before / during the SE)

// --- 0x136 (SaveDataWrite): Black's weather ids -> ours (as bw_script.c's sBwWeatherToOurs, which
// comes after this part in the file)
static const u8 sBwWeatherIds[] =
{
    [0] = WEATHER_NONE, [1] = WEATHER_SNOW, [2] = WEATHER_RAIN, [3] = WEATHER_SANDSTORM,
    [4] = WEATHER_SNOW_HEAVY, [5] = WEATHER_SNOW_LIGHT, [6] = WEATHER_RAIN_THUNDERSTORM,
    [7] = WEATHER_RAIN_THUNDERSTORM, [8] = WEATHER_BLIZZARD, [9] = WEATHER_FOG_HORIZONTAL,
    [10] = WEATHER_NONE, [11] = WEATHER_NONE, [12] = WEATHER_SANDSTORM,
};
#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_MACHINE:
        if (BwMachineStep())
            return TRUE;
        break;
    case BW_WAIT_TRAINER_EYE:   // 0x0215897c on 0x021ae430's task: until both walks are done
    {
        bool32 busy = BwEyeStep(&sBwEye[0], 0);
        if (BwEyeStep(&sBwEye[1], 1))
            busy = TRUE;
        if (busy)
            return TRUE;
        break;
    }
    case BW_WAIT_MOVE_REPLACE:  // CallPokeMoveReplace: 1 and the move slot when one was picked, else 0
    {
        u8 slot;
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        slot = GetMoveSlotToReplace();
        BwVarSet(sBwMoveDest[0], slot < MAX_MON_MOVES);
        if (slot < MAX_MON_MOVES)
            BwVarSet(sBwMoveDest[1], slot);
        break;
    }
    case BW_WAIT_HM:
        if (FieldEffectActiveListContains(FLDEFF_USE_SURF) || FieldEffectActiveListContains(FLDEFF_USE_WATERFALL))
            return TRUE;
        break;
    case BW_WAIT_DIVE:   // the event's ticks, then (diving) SE 0x63C and its end, then the map change
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        if (sBwDive.phase == 1)          // diving, 0x021d22da: SE 0x63C at the end of its 8 ticks
        {
            PlayBwSE(0x63C, 0);
            sBwDive.phase = 2;
            return TRUE;
        }
        if (sBwDive.phase == 2 && IsSEPlaying())   // 0x021d22e2: 0x02006224 while it plays
            return TRUE;
        sVm.wait = BW_WAIT_NONE;
        if (BwMapChange(sBwDive.zone, sBwDive.x, sBwDive.z))
            return TRUE;
        break;
#endif

#ifdef BW_CMDS_CASES
        // --- Black's global trainer scripts (file 863)
        case 0x7F: // TrainerEyeGetTrainerID(index, -> trainer) (Black 0x021ae9f1): index 0 / 1, else 0
        {
            struct BwEye *e = BwEyeAt(BwFlex(Read16()));
            BwVarSet(Read16(), e ? e->tid : 0);
            break;
        }
        case 0x80: // TrainerEyeEventInit(index) (Black 0x021ae949 -> 0x021ae454): that trainer's walk
        {
            struct BwEye *e = BwEyeAt(BwFlex(Read16()));
            if (e && e->objId < OBJECT_EVENTS_COUNT)
            {
                e->task = TRUE;
                e->state = BW_EYE_TURN;
                e->timer = 0;
            }
            break;
        }
        case 0x81: // TrainerEyeEventStart (Black 0x021ae995): both walks at once, wait for them
            if (!sVm.immediate)
                sVm.wait = BW_WAIT_TRAINER_EYE;
            break;
        case 0x82: // TrainerEyeGetActorID(index, -> actor) (Black 0x021aea3d): its actor id (+8), else 0
        {
            struct BwEye *e = BwEyeAt(BwFlex(Read16()));
            u16 dest = Read16();
            BwVarSet(dest, e && BwEyeObject(e) ? BwActorOfLocalId(gObjectEvents[e->objId].localId) : 0);
            break;
        }
        case 0x83: BwVarSet(Read16(), sBwEye[0].btype); break;    // TrainerEyeGetBattleType (Black 0x021ae9cd): record 0's +20
        case 0x84: BwVarSet(Read16(), BwTrainerOfScript(sBwTrainerScrid)); break;   // ActorGetTrainerID (0x021aea8d): of the script's id
        case 0x87: // TrainerEyeSayMessage(trainer, type, actor) (Black 0x021b0ef5): the trainer's line
        {          // (a/0/0/2 file 189 by 0x0202a310) in a balloon at the actor, which the wait callback
                   // 0x021b0ced keeps over it (0x021b0b08) until the text has printed. Unlike MsgActorEx
                   // it shows with no such actor too (0x0216de94 none: 255, a balloon that stays put),
                   // and with no opening sound (0x021b0adc's kind 0: no BalloonOpenSE). The tail points
                   // up or down by where the actor stands from the player (0x021b0a40). Ours: the line in
                   // our talk window (as MsgActorEx and the other balloon commands), which can't point
            u16 tid = BwFlex(Read16()), type = BwFlex(Read16());
            BwFlex(Read16());   // the actor: only where Black's balloon stands
            ShowMessage(BwTrainerMsg(tid, type));
            break;
        }
        case 0x88: // TrainerEyeGetMessageTypes(-> before, -> after, -> can't battle) (Black 0x021aebb1):
        {          // a double trainer's (0x0215a4b4) first NPC 3, 5, 6, second (script >= 5000) 7, 9, 10; else 0, 2, 24
            u16 a = Read16(), b = Read16(), c = Read16();
            u16 tid = BwTrainerOfScript(sBwTrainerScrid);
            static const u8 sTypes[3][3] = {{0, 2, 24}, {3, 5, 6}, {7, 9, 10}};
            u32 k = BwTrainerInfo(tid)->btype != 1 ? 0 : sBwTrainerScrid < 5000 ? 1 : 2;
            BwVarSet(a, sTypes[k][0]);
            BwVarSet(b, sTypes[k][1]);
            BwVarSet(c, sTypes[k][2]);
            break;
        }
        case 0x8A: { u16 tid = BwFlex(Read16()); BwVarSet(Read16(), BwTrainerInfo(tid)->btype); break; }       // TrainerGetBattleType (0x021aec1d)
        case 0x92: { u16 tid = BwFlex(Read16()); BwVarSet(Read16(), BwTrainerFieldAction(tid)); break; }       // TrainerGetFieldAction (0x021aecc1)
        case 0x93: { u16 tid = BwFlex(Read16()); BwVarSet(Read16(), BwTrainerInfo(tid)->prize); break; }       // TrainerGetPrizeItem (0x021aed01): Black's item id
        case 0x73: // ActorSetMoveCode(actor, code) (Black 0x021b1739 -> 0x0216e0e8)
        {
            u16 actor = BwFlex(Read16()), code = BwFlex(Read16());
            struct ObjectEvent *obj = ActorObject(actor);
            if (!obj || obj->isPlayer)
                break;
            if (code == 0 || code == 1)        // stands as it faces (bw/movecodes.py)
                SetTrainerMovementType(obj, GetTrainerFacingDirectionMovementType(obj->facingDirection));
            else if (code >= 14 && code <= 17) // turns up / down / left / right once (0x0219a528)
            {
                ObjectEventTurn(obj, OurDir(code - 14));
                SetTrainerMovementType(obj, GetTrainerFacingDirectionMovementType(OurDir(code - 14)));
            }
            else
                BwNpc_SetMoveCode(obj, code);
            break;
        }

        // --- WordSet*(buffer u8, value): Black 0x021afafd .. 0x021afc19
        case 0x5A: // WordSetTrendName (0x0201efc8 -> 0x02024838): Black's easy chat word (id & 0x7FF,
        {          // 0x020248d8) as ours (src/data/bw_easy_chat.h); 0xFFFF or past Black's words: empty
            u8 b = Read8();
            u16 w = BwFlex(Read16());
            Buffer(b)[0] = EOS;
            if (w != 0xFFFF && (w & 0x7FF) < ARRAY_COUNT(gBwEasyChatWords) && gBwEasyChatWords[w & 0x7FF] != EC_EMPTY_WORD)
                CopyEasyChatWord(Buffer(b), gBwEasyChatWords[w & 0x7FF]);
            break;
        }
        case 0x5E: { u8 b = Read8(); BwWordSet(b, BW_G(WordFile231), BW_G(WordFile231Count), BwFlex(Read16())); break; }   // WordSetCountry (0x0201f048: file 231)
        case 0x5F: // WordSetHobbyName (0x0201f198): file 43, lines 0-8; else empty
        {
            u8 b = Read8();
            u8 v = BwFlex(Read16());
            BwWordSet(b, BW_G(WordFile43), v <= 8 ? BW_G(WordFile43Count) : 0, v);
            break;
        }
        case 0x60: // WordSetPassPowerName (0x0201f184): file 160; 48 and up: line 0
        {
            u8 b = Read8();
            u16 v = BwFlex(Read16());
            BwWordSet(b, BW_G(WordFile160), BW_G(WordFile160Count), (s16)v < 48 ? v : 0);
            break;
        }
        case 0x61: { u8 b = Read8(); BwWordSet(b, BW_G(WordFile191), BW_G(WordFile191Count), (u8)BwFlex(Read16())); break; }   // WordSetTrainerClassName (0x0201f0f8: file 191)
        case 0x63: // WordSetSurveyAnswer (0x0201f1b0): file 0, lines 0-145; else empty
        {
            u8 b = Read8();
            u8 v = BwFlex(Read16());
            BwWordSet(b, BW_G(WordFile0), v <= 145 ? BW_G(WordFile0Count) : 0, v);
            break;
        }

        // --- actors
        case 0x76: // PlayerMoveToYAsync(back, ticks, units, up) (Black 0x021b1d65 -> 0x021c78dc): starts
        {          // the player's height moving by units (up 0: down) over ticks (back != 0: ticks
                   // negated, mode 1) and goes on, not waited for. Only the Abyssal Ruins' stairs (zones
                   // 245-248: 0, 60, 64, 1 / 0, then VMSleep 40 and MapChangeCore). Not drawn: see BwPlayerLiftStart
            u16 back = BwFlex(Read16()), ticks = BwFlex(Read16()), units = BwFlex(Read16()), up = BwFlex(Read16());
            if (!sVm.immediate)
                BwPlayerLiftStart(back ? -(s32)ticks : ticks, up ? units << 12 : -(units << 12));
            break;
        }
        case 0x79: // ActorGetUserParam(actor, n, -> value) (Black 0x021b19e1 -> 0x0216d63c): the entity's
        {          // param 0x0E / 0x10 / 0x12 (n 0-2); no actor or n > 2: the variable stays
            u16 actor = BwFlex(Read16()), n = BwFlex(Read16()), dest = Read16();
            u32 i;
            if (n > 2 || !ActorObject(actor))
                break;
            BwVarSet(dest, 0);
            for (i = 0; i < BW_G(NpcUserParamCount); i++)
                if (BW_G(NpcUserParams)[i].zone == sVm.zone && BW_G(NpcUserParams)[i].uid == actor)
                    BwVarSet(dest, BW_G(NpcUserParams)[i].param[n]);
            break;
        }
        case 0x7E: // ActorPlayTeleportSeq(actor) (Black 0x021b2219): SE 1654 (0x676) and the actor rises
        {          // 150 units in 24 ticks, spinning (0x021c7878 / 0x021c7220), not waited for. Ours: it flies up
            u16 actor = BwFlex(Read16());
            struct ObjectEvent *obj = ActorObject(actor);
            PlayBwSE(0x676, 0);
            if (obj && !obj->isPlayer)
            {
                u8 *moves = MoveListFor(obj->localId);
                moves[0] = MOVEMENT_ACTION_FLY_UP;
                moves[1] = MOVEMENT_ACTION_SET_INVISIBLE;
                moves[2] = MOVEMENT_ACTION_STEP_END;
                ScriptMovement_StartObjectMovementScript(obj->localId, obj->mapNum, obj->mapGroup, moves);
            }
            break;
        }

        // --- field moves (Black's global scripts 10000-10089): the scripts show the Pokémon's cut-in
        // themselves (PlayHMCutInEffect, 0x1A0) before HMCallSurf / HMCallWaterfall, whose own tasks
        // (0x021c10b5, 0x021c1989) show none - only 0x1A0 starts the cut-in effect (0x021c1d68). Ours
        // use pokeemerald's field effects without their cut-in (FIELD_MOVE_NO_SHOW_MON)
        case 0xC5: // HMCallSurf (Black 0x021c459d -> 0x021c1024): onto the water, waits
            if (!sVm.immediate)
            {
                gFieldEffectArguments[0] = FIELD_MOVE_NO_SHOW_MON;
                FieldEffectStart(FLDEFF_USE_SURF);
                sVm.wait = BW_WAIT_HM;
            }
            break;
        case 0xC6: // HMCallWaterfall(party slot) (Black 0x021c4629 -> 0x021c1228): up the waterfall, waits.
        {          // unverified: 0 from global script 10015 (Black's way down); ours only goes up
            u16 slot = BwFlex(Read16());
            if (!sVm.immediate)
            {
                gFieldEffectArguments[0] = (slot < PARTY_SIZE ? slot : 0) | FIELD_MOVE_NO_SHOW_MON;
                FieldEffectStart(FLDEFF_USE_WATERFALL);
                sVm.wait = BW_WAIT_HM;
            }
            break;
        }
        case 0xC7: // HMCallCut (Black 0x021c4679 -> 0x021c9550): no pose - an effect object (kind 0x021dac80:
            break; // model resource 12, its 3 animations played once at 1.0 a tick, then removed, 0x021c9660)
                   // on the tile in front of the player (0x0216d5f8's direction: z -1 / +1, x -1 / +1 tile),
                   // not waited for; the scripts then sleep 3 ticks and delete the tree's actor. Not drawn:
                   // the model isn't converted and our 3D scene has no effect objects (platform/web3d.c)
        case 0xC8: // HMCallDiving(kind) (Black 0x021c46a5): 0 dives (event 0x021d2279), 1 / 2 surface
        {          // (0x021d2359, 2 also starts two actor tasks, 0x021c7260 / 0x021c71d4, and a palette
                   // effect 0x021a01fc - unverified, not done). Diving: at a dive spot (0x021cd440, bw/dive.py)
                   // the place you are at becomes the special location (+0x168, 0x0201289c) and the player
                   // sinks 64 units in 40 ticks (BwPlayerLiftStart); 8 ticks, SE 0x63C, until it ends, then to the
                   // spot's zone at its default location. No spot: Black would change to this zone's own
                   // default location; its field and menu only offer Dive on a spot, so ours does nothing.
                   // Surfacing: SE 0x63C, 24 ticks, then to the special location (FieldSetNextZone's place)
            u16 kind = BwFlex(Read16());
            if (sVm.immediate)
                break;
            if (kind == 0)
            {
                const struct BwZoneMap *m = CurrentZoneMap();
                u32 i;
                s16 x, z;
                if (!m)
                    break;
                x = gSaveBlock1Ptr->pos.x + m->x;
                z = gSaveBlock1Ptr->pos.y + m->y;
                for (i = 0; i < ARRAY_COUNT(sBwDiveSpots); i++)
                {
                    const struct BwDiveSpot *s = &sBwDiveSpots[i];
                    if (s->zone == m->zone && x >= s->x && x < s->x + BW_DIVE_SPOT_SIZE
                     && z >= s->z && z < s->z + BW_DIVE_SPOT_SIZE)
                        break;
                }
                if (i == ARRAY_COUNT(sBwDiveSpots))
                    break;
                sBwNextZone.set = TRUE;
                sBwNextZone.zone = m->zone;
                sBwNextZone.dir = 0xFFFF;   // unverified: Black keeps the facing (0x02012ae4); ours doesn't use it
                sBwNextZone.x = x;
                sBwNextZone.y = 0;
                sBwNextZone.z = z;
                sBwDive.zone = sBwDiveSpots[i].destZone;
                sBwDive.x = sBwDiveSpots[i].destX;
                sBwDive.z = sBwDiveSpots[i].destZ;
                sBwDive.phase = 1;
                BwPlayerLiftStart(40, -0x40000);   // 0x021d22a8: y -0x40000 over 40 ticks
                sVm.waitFrames = 8 * 2;      // 0x021d22c4
            }
            else
            {
                if (!sBwNextZone.set)
                    break;
                sBwDive.zone = sBwNextZone.zone;
                sBwDive.x = sBwNextZone.x;
                sBwDive.z = sBwNextZone.z;
                sBwDive.phase = 0;
                PlayBwSE(0x63C, 0);          // 0x021d2382
                sVm.waitFrames = 24 * 2;     // 0x021d2388, counted down by 0x021d23ee
            }
            sVm.wait = BW_WAIT_DIVE;
            break;
        }

        // --- Black's game data
        case 0xD9: // FieldSetTeleportZone(id) (Black 0x0215ad51): ids 1-17 (0x02159f84) set the point
        {          // Teleport and a whiteout take you to (gamedata +0x15C +112). unverified: Black's table of
                   // those points is not converted, so our whiteout doesn't use it
            u16 id = BwFlex(Read16());
            if (id >= 1 && id <= 17)
                sBwTeleportZone = id;
            break;
        }
        case 0xDB: // FieldSetNextZoneHere (Black 0x0215ad7d): the place you're at (zone, x, z) -> +0x168
        {
            s16 x = gSaveBlock1Ptr->pos.x, y = gSaveBlock1Ptr->pos.y;
            const struct BwZoneMap *m = CurrentZoneMap();
            if (m)
            {
                sBwNextZone.set = TRUE;
                sBwNextZone.zone = m->zone;
                sBwNextZone.dir = 0xFFFF;
                sBwNextZone.x = x + m->x;
                sBwNextZone.y = 0;
                sBwNextZone.z = y + m->y;
            }
            break;
        }
        case 0xDC: // FieldSetNextZone(zone, dir, x, y, z) (Black 0x0215adcd -> 0x02014184): -> +0x168
            sBwNextZone.zone = BwFlex(Read16());
            sBwNextZone.dir = BwFlex(Read16());
            sBwNextZone.x = BwFlex(Read16());
            sBwNextZone.y = BwFlex(Read16());
            sBwNextZone.z = BwFlex(Read16());
            sBwNextZone.set = TRUE;
            break;
        case 0xE2: // SaveDataCheckRequired(-> 0 / 1) (Black 0x0215b029): bit 9 of save block 27's first
        {          // halfword (0x02008428) - the Options' SAVE BEFORE IR (a/0/0/2 file 29 line 7; 1 SAVE,
                   // 0 NO SAVE). A new game sets it (0x02008320: 1 << 9); only the Options screen
                   // (overlay 68, 0x021bafa8 -> 0x02008430) changes it. Global 2002 then runs the save
                   // questions when it is 1. Ours has no such option: Black's default, 1
            BwVarSet(Read16(), 1);
            break;
        }
        case 0xE4: BwFlex(Read16()); break;   // CMD_E4(n) (Black 0x0215b085): n 1 / 2 or'd into a save byte (block 0 +988, 0x02007a68). unverified: its reader; not kept
        case 0xE5: // CMD_E5(-> told before, -> class) (Black 0x0215b0b5): save block 33 +0x602 (then set),
        {          // and the trainer class of your Union Room look (MyStatus +28 -> table 0x0209fb1b).
                   // unverified: ours has no Union Room look: look 0 (class 2)
            static const u8 sLookClass[16] = {0x02, 0x32, 0x18, 0x11, 0x34, 0x4a, 0x39, 0x0f,
                                              0x03, 0x31, 0x19, 0x12, 0x2e, 0x41, 0x3e, 0x0e};
            u16 told = Read16(), cls = Read16();
            BwVarSet(cls, sLookClass[0]);
            BwVarSet(told, sBwE5Told);
            sBwE5Told = TRUE;
            break;
        }
        case 0xE9: // CMD_E9(-> n) (Black 0x021cfa89): save block 28's u16 at +126 (0x02008990), the steps
                   // taken in the Abyssal Ruins (BwScript_RuinsStep); zone 245 opens its last room only
                   // within 190 (0xBE) of them
            BwVarSet(Read16(), gPokemonStoragePtr->unova.ruinsSteps);
            break;

        // --- party
        case 0x109: // CallPokeMoveReplace(-> picked, -> move slot, slot, new move) (Black 0x021b636d ->
        {           // 0x0215a2e4: the move app). Ours: the summary screen's move choice. 1 and the slot when
                    // a move was picked, 0 when not (as Black's scripts read them: 2260 / 2280 / 10315)
            u16 picked = Read16(), moveSlot = Read16(), slot = BwFlex(Read16()), move = BwFlex(Read16());
            if (slot >= gPlayerPartyCount || sVm.immediate)
            {
                BwVarSet(picked, 0);
                break;
            }
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            sBwMoveDest[0] = picked;
            sBwMoveDest[1] = moveSlot;
            ShowSelectMovePokemonSummaryScreen(gPlayerParty, slot, CB2_ReturnToFieldContinueScript, move);
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_MOVE_REPLACE;
            return TRUE;
        }
        case 0x110: // PokePartyGetParam(-> value, slot, param) (Black 0x0215c139): only the params of table
        {           // 0x02171182; other params, or no Pokémon there: 0 (0x0215b4dc). Black's param ids:
            u16 dest = Read16(), slot = BwFlex(Read16()), param = BwFlex(Read16());
            struct Pokemon *mon = slot < gPlayerPartyCount ? &gPlayerParty[slot] : NULL;
            u32 v = 0;
            if (mon)
            {
                switch (param)
                {
                case 5:    v = SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)); break;   // species (Black's dex)
                case 6:                                                                               // held item (Black's id)
                {
                    u16 it = GetMonData(mon, MON_DATA_HELD_ITEM), k;
                    for (k = 1; it && k < BW_COUNT(Items); k++)
                        if (BW_TAB(Items)[k] == it)
                        {
                            v = k;
                            break;
                        }
                    break;
                }
                case 12:   v = GetMonData(mon, MON_DATA_LANGUAGE); break;                              // block A +15
                case 109:  v = GetMonData(mon, MON_DATA_MODERN_FATEFUL_ENCOUNTER); break;              // block B +24 bit 0
                case 110:  v = GetMonGender(mon) == MON_MALE ? 0 : GetMonGender(mon) == MON_FEMALE ? 1 : 2; break;
                case 111:  v = GetFormIdFromFormSpeciesId(GetMonData(mon, MON_DATA_SPECIES)); break;   // +24 >> 3
                case 112:  v = GetNature(mon); break;                                                 // +25
                case 117:  v = 0; break;      // 0x02019146: shifts a pointer down by 31: always 0
                case 119:  // block C +23: the game it comes from. Black is 21 (0x15): ours count as Black's
                    v = GetMonData(mon, MON_DATA_MET_GAME) == GAME_VERSION ? 21 : GetMonData(mon, MON_DATA_MET_GAME);
                    break;
                case 153:  v = GetMonData(mon, MON_DATA_MET_LEVEL); break;                             // block D +28 & 0x7F
                case 154:  v = GetMonData(mon, MON_DATA_OT_GENDER); break;                             // block D +28 bit 7
                case 158:  v = GetMonData(mon, MON_DATA_LEVEL); break;                                 // party +140
                }
            }
            BwVarSet(dest, v);
            break;
        }
        case 0x117: // PokePartySetForme(slot, form) (Black 0x0215bf31 -> 0x02017988): the form, its stats,
        {           // and the Pokédex sees it (0x0200cfa0)
            u16 slot = BwFlex(Read16()), form = BwFlex(Read16());
            if (slot < gPlayerPartyCount)
            {
                struct Pokemon *mon = &gPlayerParty[slot];
                u16 species = GetFormSpeciesId(GetFormSpeciesId(GetMonData(mon, MON_DATA_SPECIES), 0), form);
                SetMonData(mon, MON_DATA_SPECIES, &species);
                CalculateMonStats(mon);
                GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN);
            }
            break;
        }
        case 0x11C: // PokePartyChangeRotomForme(slot, move slot, form) (Black 0x0215bf7d -> 0x02017a20):
        {           // only Rotom (0x1DF). Its form's move (table 0x0209e298) takes the old form move's place,
                    // or the first empty slot, or the given slot; a Rotom left with no move gets Thunder Shock
            static const u16 sRotomMoves[6] = {MOVE_NONE, MOVE_OVERHEAT, MOVE_HYDRO_PUMP, MOVE_BLIZZARD,
                                               MOVE_AIR_SLASH, MOVE_LEAF_STORM};
            u16 slot = BwFlex(Read16()), moveSlot = BwFlex(Read16()), form = BwFlex(Read16());
            struct Pokemon *mon;
            u16 newMove, species;
            s32 i, k;
            if (slot >= gPlayerPartyCount || form >= ARRAY_COUNT(sRotomMoves))
                break;
            mon = &gPlayerParty[slot];
            if (GetFormSpeciesId(GetMonData(mon, MON_DATA_SPECIES), 0) != SPECIES_ROTOM)
                break;
            newMove = sRotomMoves[form];
            for (i = 0; i < MAX_MON_MOVES; i++)
            {
                u16 mv = GetMonData(mon, MON_DATA_MOVE1 + i);
                if (!mv)
                    continue;
                for (k = 1; k < 6; k++)
                {
                    if (mv != sRotomMoves[k])
                        continue;
                    if (newMove)
                    {
                        SetMonMoveSlot(mon, newMove, i);   // 0x020181f4
                        newMove = MOVE_NONE;
                    }
                    else
                    {
                        BwDeleteMove(mon, i);              // 0x02017bc8: the rest move up
                        i--;
                    }
                    break;
                }
            }
            if (newMove)
            {
                for (i = 0; i < MAX_MON_MOVES && GetMonData(mon, MON_DATA_MOVE1 + i); i++)
                    ;
                SetMonMoveSlot(mon, newMove, i < MAX_MON_MOVES ? i : (moveSlot < MAX_MON_MOVES ? moveSlot : 0));
            }
            if (!GetMonData(mon, MON_DATA_MOVE1))
                SetMonMoveSlot(mon, MOVE_THUNDER_SHOCK, 0);   // move 84
            species = GetFormSpeciesId(SPECIES_ROTOM, form);
            SetMonData(mon, MON_DATA_SPECIES, &species);
            CalculateMonStats(mon);
            GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN);
            break;
        }

        // --- field effects and the rest
        // 0x134 / 0x135 make a zone effect object (0x021bb990: loads the overlay of its kind, runs the
        // descriptor's init; the field updates and draws it until the zone ends). Neither is drawn here:
        // our 3D scene has no effect objects (platform/web3d.c, unova3d.js) and their models aren't converted
        case 0x134: BwRushInit(); break;   // CasteliaRushInit (Black 0x021b69b1, kind 0x37: overlay 55, descriptor 0x021f45f0,
                             // init 0x021f39c1, 0x3D8 bytes): Castelia's rush (zones 32-34, 254), 32 records of
                             // 24 bytes tied to actors (0x021f3c2c), registered with the field (0x02189a68)
                             // and stepped each tick (0x021f3aa5); 0x021f3b48 finds one next to a tile.
                             // Ours: BwRush (its walkers by Black's code; what isn't done is listed there)
        case 0x135:          // FieldSetWeather (Black 0x021cfa59, kind 0x39: overlay 57, descriptor 0x021f3900,
            sBwAbyssalOn = TRUE; // init 0x021f36c1): the sea floor's scenery (zones 241-244): 7 resources of
            BwAbyssalScenery();
            break;           // archive 190, 3 models, 4 animations looping at 1.0 a tick (0x021f381d)
        case 0x136: // SaveDataWrite(weather, now) (Black 0x02166f1d) - the field weather: 0xFFFF the zone's
        {           // own (0x0202c794, our BwScript_ZoneWeather); kept at game data +0x1C5 (0x020129a0) and
                    // handed to the weather (0x021a1c34: current +12, next +14). now != 0 also clears its
                    // +16 (0x021a1be4). Giant Chasm (232): 4; Route 7 (337): 7 / 6, then 0xFFFF.
                    // unverified: what +16 does; ours: now -> at once, else our gradual change
            u16 w = BwFlex(Read16()), now = BwFlex(Read16());
            s32 ours = w == 0xFFFF ? BwScript_ZoneWeather() : w < ARRAY_COUNT(sBwWeatherIds) ? sBwWeatherIds[w] : WEATHER_NONE;
            if (sVm.immediate)
                break;
            if (ours < 0)
                ours = gMapHeader.weather;   // a zone with no calendar: the map's own (its header's)
            if (now)
                SetCurrentAndNextWeather(ours);
            else
                SetNextWeather(ours);
            break;
        }
        case 0x138: // GameCommDisconnect(-> a, -> b, -> c) (Black 0x0215acc9): the save control's +1 and +0
        {           // and whether saving is a lot of data. +0: the game isn't on the card yet (1 at boot,
                    // 0 once a save loads or a save is written, 1 with a new game: 0x02006f20, 0x02007168,
                    // 0x02007220); +1: the card has a save (after loading or writing one). Global 2003 says
                    // "There is already a saved game file... impossible to save" when both are 1. Ours:
                    // pokeemerald's - a save at boot (gSaveFileStatus) and a new game not saved yet
                    // (gDifferentSaveFile). c: 1 when the blocks to write are a third of the save or more
                    // (0x020329ac: their bytes x 3 >= all), the "Saving a lot of data" line. unverified:
                    // ours doesn't count changed blocks: 1 for a game not on the card yet (all of it), else 0
            u16 a = Read16(), b = Read16(), c = Read16();
            BwVarSet(a, gSaveFileStatus == SAVE_STATUS_OK || !gDifferentSaveFile);
            BwVarSet(b, gDifferentSaveFile);
            BwVarSet(c, gDifferentSaveFile);
            break;
        }
#endif
