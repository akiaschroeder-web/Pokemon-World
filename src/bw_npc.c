// Pokémon World: Pokémon Black's NPC move codes, for Unova's people (MOVEMENT_TYPE_BW_NPC).
//
// Each Unova NPC whose Black move code isn't a plain "stand facing" (codes 0, 1, 14-17: our FACE_*
// types do that exactly) gets this movement type; src/data/bw_npc_moves.h (tools/pokemon_world/
// bw/movecodes.py) gives it Black's entity fields: move code (+4), event type (+6), faceDir (+12),
// param0 (+0x0E, the sight range), param1 (+0x10), areaW/areaH (+0x14/+0x16). Rail NPCs (move codes
// 0x45-0x54) belong to src/bw_rail.c and never come here.
//
// Read from Black's own code (USA/Europe, overlay 21 unless noted). Black's actor runs its code's
// update once per field tick; every duration below is in ticks, BW_TICK_FRAMES of our frames each
// (2: the 30 Hz field assumed by bw/movement.py's TICK_FRAMES - the same unverified premise).
//   move-code table 0x021d5e04 -> {kind, init, update, delete}; actor +14 code, +16 event type,
//   +22 faceDir, +24 drawn direction, +26 move direction, +32/+34 param0/1, +44/+46 area,
//   +48/+52 home (entity) tile, +60/+64 current tile, +62 height.
//   look (codes 2, 6-13, 45, 46): init 0x0219a098, update 0x0219a151. A delay picked from
//     0x021d4fa4 {16, 32, 48, 64} (0x0219b0f0); each tick it counts down, at 0 a new delay and a
//     random direction of the code's set (0x0219b104 over the sets at 0x021d50f8) - it turns there
//     (it may pick the way it already faces).
//   wander (3, 4, 5, 67): init 0x0219a290, update 0x0219a2b9: face (code 0x00), a delay from the same
//     list, a random direction of its set, turn there; if that step is blocked it only stays turned
//     (code 67: only its range stops it), else it walks (code 0x0C). An axis with area 0 is always
//     blocked by the range check 0x02163c9c, so it turns that way and never steps there.
//   spin (18 counterclockwise {up, left, down, right} 0x021d5024, 19 clockwise 0x021d5038):
//     update 0x0219a5e1, states 0x021d4de8: face, 24 ticks, turn to the next direction.
//   back and forth (20): init 0x0219a87d, update 0x0219a89d, states 0x021d4d60: walks its faceDir;
//     where its range stops it, it walks the other way until it is home again.
//   routes (21-36): init 0x0219aa38, update 0x0219ab69, states 0x021d4d04: four legs of a direction
//     set (0x021d50f8 sets 14-29): leg 0 and 1 until the range stops it, leg 2 until it is back on
//     its home column (x) or row (z), leg 3 until it is home. Whatever else blocks a step, it walks in
//     place (code 0x20).
//   routes that turn back (37-44): init 0x0219ad18, update 0x0219adc9, states 0x021d4d78: as 21-36
//     (sets 30-37); with event type 10, seeing the player straight ahead within param0 tiles
//     (0x021ae198) it hops (code 0x30) and swaps to its mirror code (pairs 0x021d4f90: 37-43,
//     38-44, 39-42, 40-41) with its leg mirrored (3 - leg): it walks the loop the other way.
//   follow (50): update 0x0219bb09, states 0x021d538c: the actor of the same trainer (0x021ae884:
//     the trainer of its script; 0x0219bc48) is its leader; while the leader moves it walks
//     towards the tile the leader left (0x0219bd30), never onto the leader.
//   along a wall (63-66): init 0x0219c0d4, update 0x0219c119, steps 0x0219c338: keeps a wall on its
//     left (63, 65) or right (64, 66) hand (side cells 0x021d53b4/0x021d53d4, corner cells
//     0x021d5414/0x021d5434: a cell is a wall when it is solid, 0x021ab11c), turning round corners
//     (0x021d53f4) and away from people (0x021d5454); with no wall at all it walks in place (0x1C).
//   hidden (51-54): init 0x0219bdc5 - an effect object (0x021d046c, kind 0 for 51/54, 1 for 52/53)
//     drawn over the NPC, which itself is lowered 2 units (0x021d5474) and never moves.
// Event types (0x0216d5a8 readers): 11 - look/spin turn only when the player is near (0x02164168:
//   within x-18..x+17, z-18..z+17) and B is pressed (0x0219b0c4: GFL key trigger +0x1c, bit 2);
//   12 - a walker only walks (param1 steps) after the player, near, presses B (0x0219b2e8);
//   13, 15-19 - a walker runs (code 0x10) while the player, near, holds B (0x0219b334, 0x0219b060:
//   key cont +0x18); 7, 8, 17, 18 - it turns each step while walking (0x0219b390) [no Unova NPC];
//   1, 2 (look, spin) - when the player runs (codes 0x58-0x5B / 0xA3-0xA6, 0x0219b074) within
//   param0 tiles both ways at its height, it turns to face him (0x0219b13c / 0x0219b200).
#include "global.h"
#include "bw_npc.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "main.h"
#include "random.h"
#include "sprite.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/map_groups.h"

#define BW_TICK_FRAMES 2
#define sObjEventId data[0]   // as in src/event_object_movement.c
#define sTypeFuncId data[1]

#include "data/bw_movement.h"   // sBwMoveCodes: Black move code -> our action and its padding

struct BwNpcMove
{
    u16 map;
    u8 localId;
    u8 code;        // Black's move code (+4)
    u8 evtype;      // event type (+6)
    u8 face;        // faceDir (+12): 0 up, 1 down, 2 left, 3 right
    u8 param0;      // +0x0E: sight range
    u8 param1;      // +0x10
    s8 areaW;       // +0x14: -1 no limit
    s8 areaH;       // +0x16
    u8 leader;      // code 50: the local id of the actor with its trainer (0: none)
};

#include "data/bw_npc_moves.h"   // sBwNpcMoves (tools/pokemon_world/bw/movecodes.py)
#include "data/b2_npc_moves.h"   // sB2NpcMoves: Black 2's (later Unova)

void BwNpc_SetSingleMovement(struct ObjectEvent *objectEvent, struct Sprite *sprite, u8 action);   // event_object_movement.c
bool8 BwNpc_ExecSingleMovement(struct ObjectEvent *objectEvent, struct Sprite *sprite);

enum { KIND_STAND, KIND_LOOK, KIND_WANDER, KIND_SPIN, KIND_BACKFORTH, KIND_ROUTE, KIND_ROUTE_TURN,
       KIND_FOLLOW, KIND_WALL, KIND_HIDDEN };

struct BwNpcState
{
    const struct BwNpcMove *m;
    u8 localId, mapNum, mapGroup;
    u8 kind;
    u8 code;        // current code (37-44 swap to their mirror)
    u8 state;
    u8 leg;         // routes: the leg; back and forth: 1 = walking back
    u8 phase;       // frames into the current tick
    u8 busy;        // an action is running
    u8 pad;         // frames of padding after it (Black's longer codes)
    u8 moveDir;     // Black's move direction (+26)
    u8 gate;        // event type 12's steps left (0x0219b2e8)
    u8 linked;      // follow: has a leader
    s16 delay;      // look / wander delay, spin count (ticks)
    u16 gfx;        // hidden: its own look, while it shows the cover's
};

static EWRAM_DATA struct BwNpcState sBwNpc[OBJECT_EVENTS_COUNT] = {0};

// Black's directions (0 up, 1 down, 2 left, 3 right) <-> ours
static const u8 sOurDir[4] = {DIR_NORTH, DIR_SOUTH, DIR_WEST, DIR_EAST};
static const s8 sDx[4] = {0, 0, -1, 1};
static const s8 sDy[4] = {-1, 1, 0, 0};
static const u8 sOpposite[4] = {1, 0, 3, 2};             // 0x021714b0

static u8 BwDir(u8 ourDir)
{
    switch (ourDir)
    {
    case DIR_NORTH: return 0;
    case DIR_WEST:  return 2;
    case DIR_EAST:  return 3;
    default:        return 1;
    }
}

// direction sets 0x021d50f8 (9 ends a list); 14-37 are the routes' four legs
static const u8 sDirSets[][5] =
{
    {0, 1, 2, 3, 9}, {0, 2, 9}, {0, 3, 9}, {1, 2, 9}, {1, 3, 9}, {0, 1, 2, 9}, {0, 1, 3, 9},
    {0, 2, 3, 9}, {1, 2, 3, 9}, {0, 1, 9}, {2, 3, 9}, {0, 1, 2, 3, 9}, {0, 1, 9}, {2, 3, 9},
    {0, 3, 2, 1}, {3, 2, 1, 0}, {1, 0, 3, 2}, {2, 1, 0, 3}, {2, 3, 1, 0}, {2, 3, 1, 0}, {1, 0, 2, 3},
    {3, 1, 0, 2}, {2, 0, 1, 3}, {0, 1, 3, 2}, {3, 2, 0, 1}, {1, 3, 2, 0}, {3, 0, 1, 2}, {0, 1, 2, 3},
    {2, 3, 0, 1}, {1, 2, 3, 0}, {0, 2, 1, 3}, {1, 3, 0, 2}, {2, 1, 3, 0}, {3, 0, 2, 1}, {0, 3, 1, 2},
    {1, 2, 0, 3}, {2, 0, 3, 1}, {3, 1, 2, 0}, {0, 1, 2, 3, 9},
};

// routes 21-44: {axis leg 2 waits for (0 x, 1 z), direction set} (0x0219aa69.. / 0x0219ad49..)
static const u8 sRoutes[24][2] =
{
    {0, 14}, {0, 15}, {1, 16}, {1, 17}, {0, 18}, {0, 19}, {1, 20}, {1, 21}, {1, 22}, {1, 23}, {0, 24}, {0, 25},
    {1, 26}, {1, 27}, {0, 28}, {0, 29}, {1, 30}, {1, 31}, {0, 32}, {0, 33}, {1, 34}, {1, 35}, {0, 36}, {0, 37},
};

// event type 11's turn order by move code (0x021d5074)
static const u8 sLookNext[][4] =
{
    [4] = {0, 1, 9}, [5] = {2, 3, 9}, [6] = {0, 2, 9}, [7] = {0, 3, 9}, [8] = {1, 2, 9},
    [9] = {1, 3, 9}, [10] = {0, 1, 2, 9}, [11] = {0, 3, 1, 9}, [12] = {0, 3, 2, 9}, [13] = {1, 2, 3, 9},
};

static const u8 sSpinOrder[2][4] = {{0, 2, 1, 3}, {0, 3, 1, 2}};   // 0x021d5024 (18), 0x021d5038 (19)
static const u8 sDelays[4] = {16, 32, 48, 64};                      // 0x021d4fa4

static u32 SetCount(u8 set)
{
    u32 n = 0;
    while (n < 5 && sDirSets[set][n] != 9)
        n++;
    return n;
}

static u8 RandomDirOf(u8 set)   // 0x0219b104
{
    return sDirSets[set][Random() % SetCount(set)];
}

static s16 RandomDelay(void)    // 0x0219b0f0
{
    return sDelays[Random() % 4];
}

static u8 LookSet(u8 code)
{
    if (code == 2)
        return 0;
    if (code >= 6 && code <= 13)
        return code - 5;
    return code == 45 ? 9 : 10;
}

static struct ObjectEvent *Player(void)
{
    return &gObjectEvents[gPlayerAvatar.objectEventId];
}

// 0x02164168: the player within x-18..x+17 and z-18..z+17 of it
static bool32 PlayerNear(struct ObjectEvent *obj)
{
    struct ObjectEvent *p = Player();
    s16 x = obj->currentCoords.x, y = obj->currentCoords.y;
    return p->currentCoords.x >= x - 18 && p->currentCoords.x <= x + 17
        && p->currentCoords.y >= y - 18 && p->currentCoords.y <= y + 17;
}

static bool32 BPressed(void) { return JOY_NEW(B_BUTTON) != 0; }   // 0x0219b0c4: key trigger, bit 2
static bool32 BHeld(void)    { return JOY_HELD(B_BUTTON) != 0; }  // 0x0219b060: key cont, bit 2

// 0x0219b074: the player is mid-way through a running step (Black's codes 0x58-0x5B, 0xA3-0xA6)
static bool32 PlayerRunning(void)
{
    struct ObjectEvent *p = Player();
    return TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_DASH) && p->heldMovementActive && !p->heldMovementFinished;
}

// Black's step check (0x021639c0 -> 0x021638cc) as its result bits: 1 out of its range
// (0x02163c9c), 2 another actor (0x02163d04), 4 the map or the height (0x02163bac, the height test)
static u32 Blocked(struct ObjectEvent *obj, const struct BwNpcMove *m, u8 dir)
{
    s16 x = obj->currentCoords.x + sDx[dir], y = obj->currentCoords.y + sDy[dir];
    u32 bits = 0;
    u8 f;
    if (m->areaW >= 0 && (x < obj->initialCoords.x - m->areaW || x > obj->initialCoords.x + m->areaW))
        bits |= 1;
    if (m->areaH >= 0 && (y < obj->initialCoords.y - m->areaH || y > obj->initialCoords.y + m->areaH))
        bits |= 1;
    f = GetCollisionFlagsAtCoords(obj, x, y, sOurDir[dir]);
    if (f & (1 << (COLLISION_OBJECT_EVENT - 1)))
        bits |= 2;
    if (f & ((1 << (COLLISION_IMPASSABLE - 1)) | (1 << (COLLISION_ELEVATION_MISMATCH - 1))))
        bits |= 4;
    return bits;
}

// a Black code (base + direction, bw/movement.py's table): our action, then its padding
static void StartCode(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st, u8 base, u8 dir)
{
    const struct BwMoveCode *c = &sBwMoveCodes[base + dir];
    BwNpc_SetSingleMovement(obj, sprite, c->action);
    obj->singleMovementActive = TRUE;
    st->busy = TRUE;
    st->pad = (c->kind == 4 || c->kind == 5) ? c->frames : 0;
}

static void Turn(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st, u8 dir)   // 0x0216d5e0
{
    StartCode(obj, sprite, st, 0x00, dir);
}

// 0x0219b13c / 0x0219b200: event types 1 and 2 face the player running within their sight
static u8 TrainerLook(struct ObjectEvent *obj, const struct BwNpcMove *m, u8 set)
{
    struct ObjectEvent *p = Player();
    s16 dx, dy;
    u8 toward, ax = 9, ay = 9;
    u32 i, n = SetCount(set);
    if (n == 1 || (m->evtype != 1 && m->evtype != 2) || !PlayerRunning())
        return 9;
    if (p->currentElevation != obj->currentElevation)
        return 9;
    dx = p->currentCoords.x - obj->currentCoords.x;
    dy = p->currentCoords.y - obj->currentCoords.y;
    if (dx < -m->param0 || dx > m->param0 || dy < -m->param0 || dy > m->param0)
        return 9;
    toward = dx < 0 ? 2 : dx > 0 ? 3 : (dy < 0 ? 0 : 1);                 // 0x021642b4
    for (i = 0; i < n; i++)
        if (sDirSets[set][i] == toward)
            return toward;
    if (dx < 0) ax = 2; else if (dx > 0) ax = 3;
    if (dy < 0) ay = 0; else if (dy > 0) ay = 1;
    for (i = 0; i < n; i++)
    {
        if (ax != 9 && sDirSets[set][i] == ax)
            return ax;
        if (ay != 9 && sDirSets[set][i] == ay)
            return ay;
    }
    return 9;
}

// 0x021ae198: the player straight ahead within `dist` tiles, at its height, nothing in between
static bool32 SeesPlayer(struct ObjectEvent *obj, const struct BwNpcMove *m, u8 dir, u8 dist)
{
    struct ObjectEvent *p = Player();
    s16 x = obj->currentCoords.x, y = obj->currentCoords.y;
    u32 i, d = 0;
    if (p->currentElevation != obj->currentElevation)
        return FALSE;
    for (i = 1; i <= dist; i++)
        if (p->currentCoords.x == x + sDx[dir] * i && p->currentCoords.y == y + sDy[dir] * i)
            d = i;
    if (d == 0)
        return FALSE;
    for (i = 1; i < d; i++)
    {
        u8 f = GetCollisionFlagsAtCoords(obj, x + sDx[dir] * i, y + sDy[dir] * i, sOurDir[dir]);
        if (f & ~(1 << (COLLISION_OUTSIDE_RANGE - 1)))
            return FALSE;
    }
    return TRUE;
}

static bool32 AtHome(struct ObjectEvent *obj)
{
    return obj->currentCoords.x == obj->initialCoords.x && obj->currentCoords.y == obj->initialCoords.y;
}

// 0x0219b2e8: event type 12 waits for the player to press B nearby, then takes param1 steps
static bool32 Gate(struct ObjectEvent *obj, struct BwNpcState *st)
{
    if (st->m->evtype != 12)
        return TRUE;
    if (st->gate == 0)
    {
        if (!PlayerNear(obj) || !BPressed())
            return FALSE;
        st->gate = st->m->param1;
    }
    if (st->gate)
        st->gate--;
    return TRUE;
}

// 0x0219b334 + 0x0219b060: event types 13 and 15-19 run while the player, near, holds B
static u8 WalkCode(struct ObjectEvent *obj, const struct BwNpcMove *m)
{
    if ((m->evtype == 13 || (m->evtype >= 15 && m->evtype <= 19)) && BHeld() && PlayerNear(obj))
        return 0x10;
    return 0x0C;
}

// --- per kind, one field tick ---

static void Look(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219a151
{
    const struct BwNpcMove *m = st->m;
    u8 set = LookSet(st->code), dir, cur, i;
    if (m->evtype == 11)
    {
        // 0x0219a1e8: the next direction after the one it faces in its code's row (codes 4-13 only)
        if (PlayerNear(obj) && BPressed() && st->code >= 4 && st->code < ARRAY_COUNT(sLookNext))
        {
            const u8 *row = sLookNext[st->code];
            cur = BwDir(obj->facingDirection);
            for (i = 0; i < 4 && row[i] != 9; i++)
            {
                if (row[i] == cur)
                {
                    dir = (i + 1 < 4 && row[i + 1] != 9) ? row[i + 1] : row[0];
                    Turn(obj, sprite, st, dir);
                    break;
                }
            }
        }
        return;
    }
    dir = TrainerLook(obj, m, set);
    if (dir != 9)
    {
        if (BwDir(obj->facingDirection) != dir)
            Turn(obj, sprite, st, dir);
        return;
    }
    if (--st->delay > 0)
        return;
    st->delay = RandomDelay();
    Turn(obj, sprite, st, RandomDirOf(set));
}

static void Wander(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219a2b9
{
    u8 set = st->code == 3 ? 11 : st->code == 4 ? 12 : 13, dir;
    u32 bits;
    switch (st->state)
    {
    case 0: // face (code 0x00)
        Turn(obj, sprite, st, BwDir(obj->facingDirection));
        st->state = 1;
        return;
    case 1: // done: a delay
        st->delay = RandomDelay();
        st->state = 2;
        // fallthrough
    case 2:
        if (--st->delay != 0)
            return;
        dir = RandomDirOf(set);
        st->moveDir = dir;
        bits = Blocked(obj, st->m, dir);
        if (bits && (st->code != 67 || (bits & 1)))
        {
            Turn(obj, sprite, st, dir);     // 0x0216d60c: it turns that way, no step
            st->state = 0;
            return;
        }
        StartCode(obj, sprite, st, 0x0C, dir);
        st->state = 0;
        return;
    }
}

static void Spin(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219a5e1
{
    const u8 *order = sSpinOrder[st->code == 19];
    u8 dir, cur, i;
    switch (st->state)
    {
    case 0: // 0x0219a604
        dir = TrainerLook(obj, st->m, 38);
        Turn(obj, sprite, st, dir != 9 ? dir : BwDir(obj->facingDirection));
        st->state = 1;
        return;
    case 1: // 0x0219a638
        if (st->m->evtype != 11)
            st->delay = 0;
        st->state = 2;
        // fallthrough
    case 2: // 0x0219a660
        if (st->m->evtype == 11)
        {
            if (st->delay != 0)
            {
                st->delay = 0;
                return;
            }
            if (!PlayerNear(obj) || !BPressed())
                return;
            st->delay++;
        }
        else
        {
            if (st->delay != 0 && TrainerLook(obj, st->m, 38) != 9)
            {
                st->state = 0;
                return;
            }
            if (++st->delay < 24)
                return;
        }
        st->state = 3;
        // fallthrough
    case 3: // 0x0219a6cc
        cur = BwDir(obj->facingDirection);
        for (i = 0; i < 4 && order[i] != cur; i++)
            ;
        Turn(obj, sprite, st, order[(i + 1) & 3]);
        st->state = 0;
        return;
    }
}

static void BackAndForth(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219a89d
{
    u8 dir;
    u32 bits;
    if (!Gate(obj, st))
        return;
    dir = st->leg ? sOpposite[st->m->face & 3] : (st->m->face & 3);   // state 0 (0x0219a8c0)
    if (st->leg && AtHome(obj))                                        // 0x0219a918
    {
        dir = sOpposite[dir];
        st->leg = 0;
    }
    bits = Blocked(obj, st->m, dir);
    if (bits & 1)
    {
        st->leg = 1;
        dir = sOpposite[dir];
        bits = Blocked(obj, st->m, dir);
    }
    st->moveDir = dir;
    StartCode(obj, sprite, st, bits ? 0x20 : WalkCode(obj, st->m), dir);
}

static u8 RouteDir(u8 set, u8 leg)
{
    return sDirSets[set][leg & 3];
}

static void RouteStep(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219ab8c / 0x0219aec8
{
    u8 axis = sRoutes[st->code - 21][0], set = sRoutes[st->code - 21][1], dir;
    u32 bits;
    if (!Gate(obj, st))
        return;
    if (st->leg == 2 && (axis == 0 ? obj->currentCoords.x == obj->initialCoords.x
                                   : obj->currentCoords.y == obj->initialCoords.y))
        st->leg++;
    if (st->leg == 3 && AtHome(obj))
        st->leg = 0;
    dir = RouteDir(set, st->leg);
    bits = Blocked(obj, st->m, dir);
    if (bits & 1)
    {
        st->leg = (st->leg + 1) & 3;
        dir = RouteDir(set, st->leg);
        bits = Blocked(obj, st->m, dir);
    }
    st->moveDir = dir;
    StartCode(obj, sprite, st, bits ? 0x20 : WalkCode(obj, st->m), dir);
}

static void RouteTurn(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219adc9
{
    static const u8 sMirror[][2] = {{37, 43}, {38, 44}, {39, 42}, {40, 41}};   // 0x021d4f90
    u32 i;
    switch (st->state)
    {
    case 0: // 0x0219ae10
        if (st->m->evtype == 10 && SeesPlayer(obj, st->m, BwDir(obj->facingDirection), st->m->param0))
        {
            StartCode(obj, sprite, st, 0x30, BwDir(obj->facingDirection));
            st->state = 1;
            return;
        }
        RouteStep(obj, sprite, st);   // state 2 at once (0x0219ae5e), 3 waits, back to 0
        return;
    case 1: // 0x0219ae68: done hopping - the mirror code, the mirrored leg
        for (i = 0; i < ARRAY_COUNT(sMirror); i++)
        {
            if (sMirror[i][0] == st->code || sMirror[i][1] == st->code)
            {
                st->code = sMirror[i][0] == st->code ? sMirror[i][1] : sMirror[i][0];
                st->leg = 3 - st->leg;
                break;
            }
        }
        st->state = 2;
        return;
    case 2: // 0x0219aec8, then 0x0219b030 waits and goes back to 0
        RouteStep(obj, sprite, st);
        st->state = 0;
        return;
    }
}

static struct ObjectEvent *Leader(struct ObjectEvent *obj, const struct BwNpcMove *m)   // 0x0219bc48
{
    u32 i;
    if (!m->leader)
        return NULL;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && &gObjectEvents[i] != obj && gObjectEvents[i].localId == m->leader
         && gObjectEvents[i].mapNum == obj->mapNum && gObjectEvents[i].mapGroup == obj->mapGroup)
            return &gObjectEvents[i];
    return NULL;
}

static void Follow(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219bb09
{
    struct ObjectEvent *l = Leader(obj, st->m);
    s16 x = obj->currentCoords.x, y = obj->currentCoords.y, tx, ty;
    u8 dir;
    if (!l)
        return;
    // 0x0219bce4: the leader has left a tile and is on its way (mid-step)
    if (l->currentCoords.x == l->previousCoords.x && l->currentCoords.y == l->previousCoords.y)
        return;
    if (!l->singleMovementActive && !(l->heldMovementActive && !l->heldMovementFinished))
        return;
    if (x == l->previousCoords.x && y == l->previousCoords.y)
        return;   // already on the tile it left
    // 0x0219bd30: towards the tile it left, never onto the leader
    if (x == l->currentCoords.x && y == l->currentCoords.y)
        return;
    tx = l->previousCoords.x;
    ty = l->previousCoords.y;
    dir = x > tx ? 2 : x < tx ? 3 : (y > ty ? 0 : 1);
    if (x + sDx[dir] == l->currentCoords.x && y + sDy[dir] == l->currentCoords.y)
        return;
    st->moveDir = dir;
    StartCode(obj, sprite, st, 0x0C, dir);
}

// 0x021ab11c via 0x02163e34: a cell is a wall when it is solid
static bool32 Wall(s16 x, s16 y)
{
    return MapGridGetCollisionAt(x, y) != 0;
}

static u8 WallDir(struct ObjectEvent *obj, u8 dir, u8 hand)   // 0x0219c2e0
{
    static const s8 sSideX[4][2] = {{-1, 1}, {1, -1}, {0, 0}, {0, 0}};     // 0x021d53b4
    static const s8 sSideY[4][2] = {{0, 0}, {0, 0}, {1, -1}, {-1, 1}};     // 0x021d53d4
    static const s8 sCornerX[4][2] = {{-1, 1}, {1, -1}, {1, 1}, {-1, -1}}; // 0x021d5414
    static const s8 sCornerY[4][2] = {{1, 1}, {-1, -1}, {1, -1}, {-1, 1}}; // 0x021d5434
    static const u8 sRound[4][2] = {{2, 3}, {3, 2}, {1, 0}, {0, 1}};       // 0x021d53f4
    s16 x = obj->currentCoords.x, y = obj->currentCoords.y;
    if (Wall(x + sSideX[dir][hand], y + sSideY[dir][hand]))
        return dir;
    if (Wall(x + sCornerX[dir][hand], y + sCornerY[dir][hand]))
        return sRound[dir][hand];
    return 9;
}

static void WallStep(struct ObjectEvent *obj, struct Sprite *sprite, struct BwNpcState *st)   // 0x0219c338
{
    static const u8 sAway[4][2] = {{3, 2}, {2, 3}, {0, 1}, {1, 0}};        // 0x021d5454
    u8 hand = st->leg, mode = st->code == 63 ? 0 : st->code == 64 ? 1 : 2;   // 0x0219c0e8.. {mode, hand}
    u8 dir = WallDir(obj, st->moveDir, hand);
    u32 bits;
    if (dir == 9)
        goto in_place;
    bits = Blocked(obj, st->m, dir);
    if (bits == 0)
        goto walk;
    if ((bits & 1) && mode == 2)          // its range: back the other way, the other hand
    {
        hand ^= 1;                        // 0x021d5384
        st->leg = hand;
        dir = WallDir(obj, sOpposite[st->moveDir], hand);
        if (dir == 9)
            goto in_place;
        bits = Blocked(obj, st->m, dir);
        if (bits == 0)
            goto walk;
    }
    if (bits & 2)                         // someone in the way: turn away from the wall
    {
        dir = WallDir(obj, sAway[dir][hand], hand);
        if (dir == 9)
            goto in_place;
        if (Blocked(obj, st->m, dir) == 0)
            goto walk;
    }
in_place:                                 // code 0x1C the way it was going (0x0219c482)
    StartCode(obj, sprite, st, 0x1C, st->moveDir);
    return;
walk:
    st->moveDir = dir;
    StartCode(obj, sprite, st, 0x0C, dir);
}

static u8 KindOf(u8 code)
{
    if (code == 2 || (code >= 6 && code <= 13) || code == 45 || code == 46)
        return KIND_LOOK;
    if ((code >= 3 && code <= 5) || code == 67)
        return KIND_WANDER;
    if (code == 18 || code == 19)
        return KIND_SPIN;
    if (code == 20)
        return KIND_BACKFORTH;
    if (code >= 21 && code <= 36)
        return KIND_ROUTE;
    if (code >= 37 && code <= 44)
        return KIND_ROUTE_TURN;
    if (code == 50)
        return KIND_FOLLOW;
    if (code >= 63 && code <= 66)
        return KIND_WALL;
    if (code >= 51 && code <= 54)
        return KIND_HIDDEN;
    return KIND_STAND;
}

static const struct BwNpcMove *FindMove(struct ObjectEvent *obj)
{
    u16 map = (obj->mapGroup << 8) | obj->mapNum;
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBwNpcMoves); i++)
        if (sBwNpcMoves[i].map == map && sBwNpcMoves[i].localId == obj->localId)
            return &sBwNpcMoves[i];
    for (i = 0; i < ARRAY_COUNT(sB2NpcMoves); i++)   // the maps are each game's own
        if (sB2NpcMoves[i].map == map && sB2NpcMoves[i].localId == obj->localId)
            return &sB2NpcMoves[i];
    return NULL;
}

void BwNpc_InitFacing(struct ObjectEvent *obj)
{
    const struct BwNpcMove *m = FindMove(obj);
    if (m)
    {
        SetObjectEventDirection(obj, sOurDir[m->face & 3]);
        obj->previousMovementDirection = obj->facingDirection;
    }
}

// Hidden (51-54): Black draws its effect object 0x021d046c over the NPC (field effect resource 15,
// kind 0 for 51/54, 1 for 52/53: Pinwheel Forest's grass, Twist Mountain's dirt) until it jumps out.
// Ours shows the NPC as that cover - the grass and dirt mound looks of the same places (8199, 8200;
// unverified that resource 15 is those models) - and gives it its own look back when it jumps out
// (src/bw_cmds_a.inc BwEyeStep) or its move code changes (BwNpc_SetMoveCode).
static void HideUnderCover(struct ObjectEvent *obj, struct BwNpcState *st)
{
    u16 cover = (st->code == 52 || st->code == 53) ? OBJ_EVENT_GFX_UNOVA_OBJ8200 : OBJ_EVENT_GFX_UNOVA_OBJ8199;
    if (obj->graphicsId != cover)
    {
        st->gfx = obj->graphicsId;
        ObjectEventSetGraphicsId(obj, cover);
        // the cover has one picture: no walking / facing animations (their numbers are past its table)
        obj->inanimate = TRUE;
        StartSpriteAnim(&gSprites[obj->spriteId], 0);
    }
}

void BwNpc_Reveal(struct ObjectEvent *obj)
{
    struct BwNpcState *st = &sBwNpc[obj - gObjectEvents];
    if (st->gfx != 0 && st->localId == obj->localId && st->mapNum == obj->mapNum && st->mapGroup == obj->mapGroup)
    {
        ObjectEventSetGraphicsId(obj, st->gfx);
        obj->inanimate = GetObjectEventGraphicsInfo(st->gfx)->inanimate;
        ObjectEventTurn(obj, obj->facingDirection);
        st->gfx = 0;
    }
}

static void Init(struct ObjectEvent *obj, struct BwNpcState *st)
{
    memset(st, 0, sizeof(*st));
    st->m = FindMove(obj);
    st->localId = obj->localId;
    st->mapNum = obj->mapNum;
    st->mapGroup = obj->mapGroup;
    st->code = st->m ? st->m->code : 0;
    st->kind = st->m ? KindOf(st->code) : KIND_STAND;
    st->moveDir = BwDir(obj->facingDirection);
    if (st->kind == KIND_LOOK)
        st->delay = RandomDelay();                      // 0x0219a098
    if (st->kind == KIND_WALL)
        st->leg = (st->code == 64 || st->code == 66);   // 0x0219c0e8..: the hand
    if (st->kind == KIND_HIDDEN)
        HideUnderCover(obj, st);
}

static bool8 BwNpc_Callback(struct ObjectEvent *obj, struct Sprite *sprite)
{
    struct BwNpcState *st = &sBwNpc[obj - gObjectEvents];
    if (sprite->sTypeFuncId == 0 || st->localId != obj->localId || st->mapNum != obj->mapNum
     || st->mapGroup != obj->mapGroup)
    {
        Init(obj, st);
        sprite->sTypeFuncId = 1;
    }
    st->phase++;
    if (st->busy)
    {
        if (obj->singleMovementActive && !BwNpc_ExecSingleMovement(obj, sprite))
            return FALSE;
        obj->singleMovementActive = FALSE;
        st->busy = FALSE;
    }
    if (st->pad)
    {
        st->pad--;
        return FALSE;
    }
    if (st->phase < BW_TICK_FRAMES)
        return FALSE;
    st->phase = 0;
    switch (st->kind)
    {
    case KIND_LOOK:       Look(obj, sprite, st); break;
    case KIND_WANDER:     Wander(obj, sprite, st); break;
    case KIND_SPIN:       Spin(obj, sprite, st); break;
    case KIND_BACKFORTH:  BackAndForth(obj, sprite, st); break;
    case KIND_ROUTE:      RouteStep(obj, sprite, st); break;
    case KIND_ROUTE_TURN: RouteTurn(obj, sprite, st); break;
    case KIND_FOLLOW:     Follow(obj, sprite, st); break;
    case KIND_WALL:       WallStep(obj, sprite, st); break;
    default:              break;   // stand; hidden (51-54): Black never moves it either
    }
    return FALSE;
}

void MovementType_BwNpc(struct Sprite *sprite)
{
    UpdateObjectEventCurrentMovement(&gObjectEvents[sprite->sObjEventId], sprite, BwNpc_Callback);
}

// for Black's trainer scripts (src/bw_cmds_a.inc): an actor's move code (Black 0x0216d5a0, +14;
// 0: not one of the codes run here) and ActorSetMoveCode's other codes (0x0216e0e8)
u8 BwNpc_MoveCode(struct ObjectEvent *obj)
{
    struct BwNpcState *st = &sBwNpc[obj - gObjectEvents];
    const struct BwNpcMove *m;
    if (obj->movementType != MOVEMENT_TYPE_BW_NPC)
        return 0;
    if (gSprites[obj->spriteId].sTypeFuncId != 0 && st->localId == obj->localId && st->mapNum == obj->mapNum
     && st->mapGroup == obj->mapGroup)
        return st->code;
    m = FindMove(obj);
    return m ? m->code : 0;
}

void BwNpc_SetMoveCode(struct ObjectEvent *obj, u8 code)
{
    struct BwNpcState *st = &sBwNpc[obj - gObjectEvents];
    BwNpc_Reveal(obj);                                  // a hidden one's cover goes with its code
    SetTrainerMovementType(obj, MOVEMENT_TYPE_BW_NPC);
    Init(obj, st);
    gSprites[obj->spriteId].sTypeFuncId = 1;
    st->code = code;
    st->kind = KindOf(code);
}

#ifdef PLATFORM_WEB
// (<emscripten.h> clashes with our headers' abs(): declared here, as bw_script.c does)
extern void emscripten_log(int flags, const char *format, ...);
// the harness: every object, its place and facing; ours: Black's code, kind, state, leg, delay
__attribute__((used)) void Web_DebugBwNpcs(int unused)
{
    u32 i;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *o = &gObjectEvents[i];
        struct BwNpcState *st = &sBwNpc[i];
        if (!o->active || o->isPlayer)
            continue;
        emscripten_log(1, "[bwnpc] id %d at %d,%d facing %d type %d code %d ev %d kind %d state %d leg %d delay %d busy %d",
            o->localId, o->currentCoords.x - MAP_OFFSET, o->currentCoords.y - MAP_OFFSET, o->facingDirection, o->movementType,
            o->movementType == MOVEMENT_TYPE_BW_NPC ? st->code : 0, st->m ? st->m->evtype : 0, st->kind, st->state,
            st->leg, st->delay, st->busy);
    }
}
#endif
