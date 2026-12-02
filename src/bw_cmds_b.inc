// Black's script commands, part b (see bw_cmds_parts.inc): the gyms' gimmicks, Royal Unova, the field
// effects, the Entralink, apps Black opens, and the Battle Subway (0x157-0x159, 0x15A).

#ifdef BW_CMDS_ENUM
    BW_WAIT_GYM,          // a gym gimmick's animation (sVm.waitFrames), then maybe a script (sBwGym.next)

    BW_WAIT_GIMMICK,     // a zone gimmick's event (lifts, bridges, the dragon): sBwGim's steps

    BW_WAIT_CUTIN,       // 0x1A0: our field-move cut-in (FLDEFF_FIELD_MOVE_SHOW_MON) until it has gone
    BW_WAIT_ENTREE,      // 0x173: "Checked your Entree." printed, then a key, then the window closes
    BW_WAIT_G3D,         // a zone gimmick model's event (sBwG3dWait: an animation's end or frame, a move...)
#endif

#ifdef BW_CMDS_HELPERS

// Black's gimmick work, per gym (in Black one union; kept apart here). unverified: our copy is
// not saved, Black's is (Castelia's doors are the only part no init command rebuilds from vars).
static EWRAM_DATA struct {
    u8 striatonCurtain[3];   // ov42 work +0..2: curtain i open (186 sets, 188 opens)
    u8 nacreneOn;            // ov40 work +0 (u32) and +4: the bookshelf has moved (182, 185)
    u8 nimbasaSwitch[4];     // ov39 work +16..19: track switch n's position (180 flips it)
    u8 nimbasaPass[2];       // ov39 work +20 / +22 (u16): 17F / 181
    u8 casteliaDoor[8];      // ov38 work +0 (u32 each): door n opened (18C)
    u8 casteliaSwitch[10];   // ov38 work +32: switch n pressed (18D)
    u8 casteliaWall[6];      // ov38 work +72: wall w gone (18D)
    u8 casteliaDoorSaved[8]; // the second area +132 (u16 each): door n opened, what 18F reads
} sBwGym;
static EWRAM_DATA u16 sBwGymNext = 0;      // BW_WAIT_GYM: zone script to run when the wait ends (0 none)
static EWRAM_DATA u8 sBwGymCocoon = 0;     // 18E's step (0 = not running)
static EWRAM_DATA u32 sBwGymStart = 0;     // 18E: the frame its animation started

// ov37 0x021f3840: Castelia door n -> the switches it presses (-1 none); 0x021f3834: wall w's two switches
static const s8 sBwCasteliaDoorSwitch[8][2] = {{0, -1}, {1, -1}, {2, -1}, {3, 4}, {5, -1}, {6, -1}, {7, 8}, {9, -1}};
static const u8 sBwCasteliaWallSwitch[6][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 6}, {7, 7}, {8, 9}};
// ov38 0x021f4628: switch n's partner (-1 none); 0x021f4632: the wall switch n belongs to
static const s8 sBwCasteliaPartner[10] = {1, 0, 3, 2, 5, 4, -1, -1, 9, 8};
static const u8 sBwCasteliaWallOf[10] = {0, 0, 1, 1, 2, 2, 3, 4, 5, 5};

static void BwGymWait(u32 ticks)
{
    sVm.waitFrames = ticks * 2;          // 1 Black tick = 2 of our frames
    sVm.wait = BW_WAIT_GYM;
}

// Black's gimmick work (save block 48: id + 32 words; the zone's gimmick gets it cleared when you
// enter a zone that has one: overlay 20 0x02185bdc -> 0x0200b394, id = -1, all 0, then the id).
// Ours: EWRAM, cleared when the zone changes. unverified: Black keeps it in the save, so after a
// reload in the same zone Black still has it and ours is 0.
static EWRAM_DATA u32 sBwGimmick[32];
static EWRAM_DATA u16 sBwGimmickZone;     // zone + 1 it belongs to (0: none)

static u32 *BwGimmickWork(void)
{
    u16 z = BwScript_CurrentZone() + 1;
    if (z != sBwGimmickZone)
    {
        memset(sBwGimmick, 0, sizeof(sBwGimmick));
        sBwGimmickZone = z;
    }
    return sBwGimmick;
}

// A gimmick event as a list of steps: each plays a sound (Black's id, or BW_GIM_SE_STOP: SEStop)
// when it starts, then lasts `ticks` field ticks (2 of our frames each), or until the player's held
// movement is over (BW_GIM_PLAYER).
#define BW_GIM_STEPS   10
#define BW_GIM_SE_STOP 0xFFFF
#define BW_GIM_PLAYER  0xFFFF
// unverified: the gimmick models' clip lengths (the zone gimmick's NSBCA files) were not read; the
// steps that wait for a model's animation in Black take this long here
#define BW_GIM_CLIP_UNKNOWN 0

static EWRAM_DATA struct
{
    u16 ticks[BW_GIM_STEPS];
    u16 se[BW_GIM_STEPS];
    u16 fallback[BW_GIM_STEPS];
    u8 n, i;
    bool8 started;
    u16 left;
} sBwGim;

static EWRAM_DATA void (*sBwGimEnd)(u32 arg) = NULL;   // called when the steps are over (the models' new state)
static EWRAM_DATA u32 sBwGimEndArg = 0;

static void BwGimBegin(void)
{
    sBwGim.n = 0;
    sBwGimEnd = NULL;
}

static void BwGimStep(u16 ticks, u16 se, u16 fallback)
{
    if (sBwGim.n >= BW_GIM_STEPS)
        return;
    sBwGim.ticks[sBwGim.n] = ticks;
    sBwGim.se[sBwGim.n] = se;
    sBwGim.fallback[sBwGim.n] = fallback;
    sBwGim.n++;
}

static void BwGimRun(void)
{
    sBwGim.i = 0;
    sBwGim.started = FALSE;
    sVm.wait = BW_WAIT_GIMMICK;
}

// Black's sound, if bw/music.py converted it (what SEPlay plays, and the gimmicks' own sounds: music.py
// FIELD_SES), else `fallback` (0: none)
static void BwGimSE(u16 id, u16 fallback)
{
    u16 song;
    if (id == BW_GIM_SE_STOP)
    {
        m4aMPlayStop(&gMPlayInfo_SE1);       // 0x02006210
        m4aMPlayStop(&gMPlayInfo_SE2);
        return;
    }
    song = id ? BwSong(id) : 0;
    if (!song)
        song = fallback;
    if (song)
        PlaySE(song);
}

// Driftveil Gym's lifts (overlay 43 0x021f4480, 24 bytes each: x, z, w, d in tiles, then the two
// heights A and B in tiles, fx 1 << 16). State 0: the lift is at A.
static const s8 sBwDriftveilLifts[6][2] = {{50, 40}, {40, 50}, {40, 30}, {30, 40}, {30, 50}, {50, -59}};

// Icirrus Gym: 0x195's triggers (overlay 45 0x021f3b60): which bridge, and the state it must be in
static const u8 sBwIcirrusTriggers[8][2] = {{0, 0}, {0, 1}, {1, 0}, {1, 1}, {2, 0}, {2, 0}, {2, 1}, {2, 1}};

// --- The zone gimmicks' 3D models: Black's FLD_EXP_OBJ (overlay 21 0x021be310-0x021be760) over GFL's
// G3D utility. A zone gimmick's overlay sets up its unit (a GFL_G3D_UTIL_SETUP, bw/gimmicks.py exports
// them: src/data/bw_gimmicks.h, graphics/unova/gimmicks/) and drives it; the page draws it from this state
// (Web3D_SetGimmicks). Per object (status, 68 bytes): +4 hidden (0x021be4b4), +8 the position (fx32,
// world: 16 units a tile; 0x021be480), scale 1, no rotation. Per animation (16 bytes, 0x021be630): +0
// stopped (0x021be6b0), +1 looping (0x021be6b8; 1 when made), +2 valid (bound, 0x021be700), +8 the last
// update's result (0x021be6bc: 0 = the end was reached). Every field tick the gimmick's update calls
// 0x021be580: each valid, running animation goes one frame on (GFL's IncAnimeFrame: frame + 1 while
// it is below the count - else it stays and the result is 0; looping: round to 0).
#include "data/bw_gimmicks.h"

struct BwG3dObj
{
    s32 hidden;
    s32 pos[3];
    s32 yaw;                              // (unused: Black's gimmicks keep their objects unrotated)
    s32 anim[BW_GIM_MAX_ANIMS][2];        // valid, frame (fx32)
};
static EWRAM_DATA struct
{
    u32 set, objs, maxAnims;              // the layout platform/web/pokeworld.js reads
    struct BwG3dObj o[BW_GIM_MAX_OBJS];
} sBwG3d = {0};
static EWRAM_DATA struct { u8 stop, loop, result; } sBwG3dAnm[BW_GIM_MAX_OBJS][BW_GIM_MAX_ANIMS] = {0};
static EWRAM_DATA u16 sBwG3dZone = 0;    // zone + 1 the models are set up for (0: set them up again)
static EWRAM_DATA u32 sBwG3dTickFrame = 0;   // the frame of the last field tick (vblank counter + 1)

static bool32 BwG3dHas(u32 obj, u32 anim)
{
    return sBwG3d.set && obj < sBwG3d.objs && anim < BW_GIM_MAX_ANIMS && sBwGimFrames[sBwG3d.set][obj][anim];
}

static void BwG3dShow(u32 obj, bool32 shown)          // 0x021be4b4(cnt, 0, obj, !shown)
{
    if (sBwG3d.set && obj < sBwG3d.objs)
        sBwG3d.o[obj].hidden = !shown;
}

static void BwG3dSetPos(u32 obj, const s32 *pos)      // *0x021be480(cnt, 0, obj) = pos
{
    if (sBwG3d.set && obj < sBwG3d.objs)
        memcpy(sBwG3d.o[obj].pos, pos, sizeof(sBwG3d.o[obj].pos));
}

static void BwG3dValid(u32 obj, u32 anim, bool32 valid)     // 0x021be700
{
    if (BwG3dHas(obj, anim))
        sBwG3d.o[obj].anim[anim][0] = valid;
}

static void BwG3dStop(u32 obj, u32 anim, bool32 stop)       // 0x021be6b0
{
    if (BwG3dHas(obj, anim))
        sBwG3dAnm[obj][anim].stop = stop;
}

static void BwG3dLoop(u32 obj, u32 anim, bool32 loop)       // 0x021be6b8
{
    if (BwG3dHas(obj, anim))
        sBwG3dAnm[obj][anim].loop = loop;
}

static void BwG3dSetFrame(u32 obj, u32 anim, s32 frame)     // 0x021be6cc
{
    if (BwG3dHas(obj, anim))
        sBwG3d.o[obj].anim[anim][1] = frame;
}

static s32 BwG3dFrame(u32 obj, u32 anim)                    // 0x021be6e8
{
    return BwG3dHas(obj, anim) ? sBwG3d.o[obj].anim[anim][1] : 0;
}

static s32 BwG3dLastFrame(u32 obj, u32 anim)                // 0x021be748: (count << 12) - 0x1000
{
    return BwG3dHas(obj, anim) ? ((s32)sBwGimFrames[sBwG3d.set][obj][anim] << 12) - 0x1000 : 0;
}

static bool32 BwG3dEnded(u32 obj, u32 anim)                 // 0x021be6bc
{
    return !BwG3dHas(obj, anim) || sBwG3dAnm[obj][anim].result == 0;
}

// the common pattern of the gimmicks' code: valid, running or not, looping or not, from a frame
static void BwG3dPlay(u32 obj, u32 anim, bool32 stop, s32 frame)
{
    BwG3dValid(obj, anim, TRUE);
    BwG3dStop(obj, anim, stop);
    BwG3dSetFrame(obj, anim, frame);
}

static void BwG3dSetup(u32 set)     // 0x021be760: the unit's objects at 0, shown; animations unbound, looping
{
    u32 i, j;
    memset(&sBwG3d, 0, sizeof(sBwG3d));
    memset(sBwG3dAnm, 0, sizeof(sBwG3dAnm));
    if (set == 0 || set > BW_GIM_SETS)
        return;
    sBwG3d.set = set;
    sBwG3d.objs = sBwGimObjCount[set];
    sBwG3d.maxAnims = BW_GIM_MAX_ANIMS;
    for (i = 0; i < BW_GIM_MAX_OBJS; i++)
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
            sBwG3dAnm[i][j].loop = 1;
}

static void BwG3dTick(void)         // 0x021be580
{
    u32 i, j;
    for (i = 0; i < sBwG3d.objs; i++)
    {
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
        {
            s32 n = (s32)sBwGimFrames[sBwG3d.set][i][j] << 12, *f = &sBwG3d.o[i].anim[j][1];
            if (!n || !sBwG3d.o[i].anim[j][0] || sBwG3dAnm[i][j].stop)
                continue;
            if (sBwG3dAnm[i][j].loop)                // 0x02047910
            {
                *f += 0x1000;
                if (*f >= n)
                    *f -= n;
                sBwG3dAnm[i][j].result = 1;
            }
            else if (*f + 0x1000 < n)                // 0x020478b8
            {
                *f += 0x1000;
                sBwG3dAnm[i][j].result = 1;
            }
            else
            {
                sBwG3dAnm[i][j].result = 0;
            }
        }
    }
}

// an actor's position as Black's MMDL keeps it (+68: the middle of its tile, at the ground's height)
static bool32 BwG3dActorPos(u16 actor, s32 *pos)
{
    struct ObjectEvent *o = ActorObject(actor);
    s16 ox, oy;
    if (!o)
        return FALSE;
    BwScript_ZoneOrigin(&ox, &oy);
    pos[0] = ((o->currentCoords.x - MAP_OFFSET + ox) << 16) + 0x8000;
    pos[2] = ((o->currentCoords.y - MAP_OFFSET + oy) << 16) + 0x8000;
    pos[1] = Web3D_GroundHeight(pos[0], pos[2]);
    return TRUE;
}

static void BwG3dCell(s32 *pos, u16 x, u16 y, u16 z)   // the commands' cells: x << 16 + 0x8000, y << 15
{
    pos[0] = (x << 16) + 0x8000;
    pos[1] = y << 15;
    pos[2] = (z << 16) + 0x8000;
}

// A script waiting for a gimmick model's event (BW_WAIT_G3D): the event's work
enum
{
    BW_G3D_ENDED,        // until the object's animation has ended (0x021be6bc)
    BW_G3D_FRAME,        // until its frame is at least `frame`
    BW_G3D_MOVE,         // the object moves from `from` to `to` in `ticks`, up and down by `height` (an arc)
    BW_G3D_STONE,        // N's Castle 0x23F's event (bw_cmds_d.inc)
    BW_G3D_SMOKE,        // Castelia 0x23E's event (bw_cmds_d.inc)
    BW_G3D_NUVEMA,       // 0x250: until Nuvema's birds are done
    BW_G3D_TICKS,        // `ticks` field ticks (an event that ends on its own tick count)
};
static EWRAM_DATA struct
{
    u8 kind, obj, anim, state;
    u8 hideAtEnd;
    u16 count, ticks, hold, actors[2];
    bool8 se[4];
    s32 frame, height, from[3], to[3];
    u8 *done;            // BW_G3D_ENDED: set to 1 at the end (a gym's work byte)
    bool32 (*onEnd)(void);   // BW_G3D_ENDED: the event's next step at the end (TRUE: it waits again)
    u8 arg;
} sBwG3dWait = {0};

static void BwG3dWaitFor(u8 kind, u8 obj, u8 anim, s32 frame)
{
    memset(&sBwG3dWait, 0, sizeof(sBwG3dWait));
    sBwG3dWait.kind = kind;
    sBwG3dWait.obj = obj;
    sBwG3dWait.anim = anim;
    sBwG3dWait.frame = frame;
    sVm.wait = BW_WAIT_G3D;
}

// the zones' gimmicks (Black's zone -> gimmick table; which of overlay 59's three setups a zone has is
// taken from the commands its scripts use: zone 47's scenes use 0x23E, the only one with Zorua's smoke)
static const u16 sBwG3dZones[][2] =
{
    {7, BW_GIM_STRIATON}, {18, BW_GIM_NACRENE}, {29, BW_GIM_CASTELIA_GYM}, {63, BW_GIM_NIMBASA},
    {97, BW_GIM_DRIFTVEIL}, {98, BW_GIM_DRIFTVEIL_ENTRANCE}, {114, BW_GIM_ICIRRUS}, {121, BW_GIM_OPELUCID},
    {278, BW_GIM_NCASTLE}, {47, BW_GIM_BALL_ZORUA}, {53, BW_GIM_BALL}, {346, BW_GIM_BALL}, {389, BW_GIM_NUVEMA_DAY},
};

// overlay 42's tables: the switches (0x021f3ad4) and curtains (0x021f3a68), fx32 world positions
static const s32 sBwStriatonSwitchPos[9][3] =
{
    {0xc8000, 0, 0x108000}, {0xf8000, 0, 0x248000}, {0x98000, 0, 0x1a8000}, {0xc8000, 0, 0x248000},
    {0xf8000, 0, 0x1a8000}, {0x98000, 0, 0x248000}, {0xc8000, 0, 0x1a8000}, {0xf8000, 0, 0x108000},
    {0x98000, 0, 0x108000},
};
static const s32 sBwStriatonCurtainPos[3][3] = {{0xc8000, 0, 0x228000}, {0xc8000, 0, 0x188000}, {0xc8000, 0, 0xe8000}};
// the curtains' blockers: actors 4-6 (Black's OBJ code 185, which draws nothing; params 7 x 1) on row
// 34 / 24 / 14, x 9-15 - the corridor the curtain closes. Ours: those tiles are walls while the curtain
// is closed (186 / 188's state), and the actors aren't drawn.
static const u8 sBwStriatonCurtainRow[3] = {34, 24, 14};

// overlay 38's tables: objects 0-7 (c03_switch1, 0x021f46e8), 8-17 (the poles, 0x021f4748), the seven
// walls (0x021f4694: objects 18 + w and 25 + w)
static const s32 sBwCasteliaPos0[8][3] =
{
    {0x1a8000, 0, 0x118000}, {0x268000, 0, 0x118000}, {0x148000, 0, 0x158000}, {0x208000, 0, 0x158000},
    {0x2c8000, 0, 0x158000}, {0x1a8000, 0, 0x198000}, {0x208000, 0, 0x1d8000}, {0x2c8000, 0, 0x1d8000},
};
static const s32 sBwCasteliaPos8[10][3] =
{
    {0x1e8000, 0, 0x118000}, {0x228000, 0, 0x118000}, {0x188000, 0, 0x158000}, {0x1c8000, 0, 0x158000},
    {0x248000, 0, 0x158000}, {0x288000, 0, 0x158000}, {0x168000, 0, 0x198000}, {0x1c8000, 0, 0x1d8000},
    {0x248000, 0, 0x1d8000}, {0x288000, 0, 0x1d8000},
};
static const s32 sBwCasteliaWallPos[7][3] =
{
    {0x208000, 0, 0x118000}, {0x1a8000, 0, 0x158000}, {0x268000, 0, 0x158000}, {0x148000, 0, 0x198000},
    {0x1a8000, 0, 0x1d8000}, {0x268000, 0, 0x1d8000}, {0x208000, 0, 0x218000},
};

// overlay 39: the carts (0-3), the switches (4-7) and their rails (8-11) - 0x021f4d60, 4d0c, 4d6c, 4d18,
// 4d24, 4d3c, 4d00, 4cd0, 4cdc, 4d30, 4d48, 4ce8 (the init's order)
static const s32 sBwNimbasaPos[12][3] =
{
    {0x168000, 0x20000, 0x258000}, {0x298000, 0x20000, 0x268000}, {0x228000, 0x20000, 0x068000}, {0x058000, 0x20000, 0x258000},
    {0x1d8000, 0x20000, 0x218000}, {0x0d8000, 0x20000, 0x108000}, {0x2e8000, 0x20000, 0x298000}, {0x198000, 0x20000, 0x098000},
    {0x168000, 0x20000, 0x258000}, {0x298000, 0x20000, 0x268000}, {0x228000, 0x20000, 0x068000}, {0x058000, 0x20000, 0x258000},
};
static EWRAM_DATA s32 sBwNimbasaCart[4] = {0};   // ov39 save words 0-3: where each cart is on its rail clip

// overlay 43: the lifts (0x021f4358, their heights A / B at 0x021f4480 + 16), which clip a lift's state
// shows (0x021f4328), the partition (0x021f4340), the elevator (0x021f434c)
static const s32 sBwDriftveilLiftPos[6][3] =
{
    {0x148000, 0x320000, 0x198000}, {0x148000, 0x280000, 0x158000}, {0x0a8000, 0x280000, 0x198000},
    {0x0f8000, 0x1e0000, 0x198000}, {0x0a8000, 0x1e0000, 0x158000}, {0x0f8000, 0x320000, 0x158000},
};
static const s32 sBwDriftveilLiftY[6][2] =
{
    {0x320000, 0x280000}, {0x280000, 0x320000}, {0x280000, 0x1e0000}, {0x1e0000, 0x280000}, {0x1e0000, 0x320000}, {0x320000, -0x3b0000},
};
static const u8 sBwDriftveilLiftClip[6] = {1, 0, 1, 0, 0, 1};

static void BwG3dDriftveilLift(u32 i);
static void BwG3dDriftveilLiftEnd(u32 i)
{
    if (sBwG3d.set == BW_GIM_DRIFTVEIL)
        BwG3dDriftveilLift(i);
}

// a Driftveil lift at rest for its state (the save work's word i): its height (0x021f4480 + 16 / + 20) and
// clip (0x021f3f38: bound, frame 0, stopped)
static void BwG3dDriftveilLift(u32 i)
{
    const u32 *w = BwGimmickWork();
    s32 pos[3];
    bool32 clip = (w[i] != 0) != sBwDriftveilLiftClip[i];
    memcpy(pos, sBwDriftveilLiftPos[i], sizeof(pos));
    pos[1] = sBwDriftveilLiftY[i][w[i] ? 1 : 0];
    BwG3dSetPos(i, pos);
    BwG3dValid(i, clip, TRUE);
    BwG3dValid(i, !clip, FALSE);
    BwG3dSetFrame(i, clip, 0);
    BwG3dStop(i, clip, TRUE);
}

// overlay 45: the bridges (0x021f3b80) and their switches (0x021f3ba4)
static const s32 sBwIcirrusPos[6][3] =
{
    {0x128000, 0, 0x368000}, {0x378000, 0x30000, 0x2b8000}, {0x118000, 0x60000, 0x218000},
    {0x178000, 0, 0x358000}, {0x3b8000, 0x30000, 0x298000}, {0x0f8000, 0x60000, 0x1d8000},
};

// 0x021f3938: an Icirrus bridge (or switch: + 3) at rest for its state: that state's clip bound, at frame
// 0, stopped; the other clip unbound
static void BwG3dIcirrusPose(u32 obj, bool32 state)
{
    BwG3dValid(obj, state ? 1 : 0, TRUE);
    BwG3dValid(obj, state ? 0 : 1, FALSE);
    BwG3dSetFrame(obj, state ? 1 : 0, 0);
    BwG3dStop(obj, state ? 1 : 0, TRUE);
}

// overlay 46: per part the dragon (0x021f4194, turned by 0x021f4108's angle), its arms (0x021f4170), its
// two buttons (0x021f4204); the floor (0x021f41b8)
static const s32 sBwOpelucidDragon[3][3] = {{0xc8000, 0, 0x1f0000}, {0x2a8000, 0, 0x150000}, {0x1b8000, 0x60000, 0x1a0000}};
static const s32 sBwOpelucidArms[3][3] = {{0xc8000, 0, 0x1d0000}, {0x2a8000, 0, 0x170000}, {0x1b8000, 0x60000, 0x1c0000}};
static const s32 sBwOpelucidButton[6][3] =
{
    {0x118000, 0, 0x1d8000}, {0x078000, 0, 0x1d8000}, {0x258000, 0, 0x168000},
    {0x2f8000, 0, 0x168000}, {0x168000, 0x60000, 0x1b8000}, {0x208000, 0x60000, 0x1b8000},
};
static const u16 sBwOpelucidYaw[3] = {0x8000, 0, 0};

// 0x021f38d4: part p's statue at rest: the dragon's clip for its stance (0 -> 1, 1 -> 5, 2 -> 2, 3 -> 0)
// and each arm's clip for its slot (up / down), all bound at their last frame
static void BwG3dOpelucidPose(u32 p)
{
    static const u8 sStanceClip[4] = {1, 5, 2, 0};
    const u32 *w = &BwGimmickWork()[p * 3];
    u32 obj = p * 5, j;
    for (j = 0; j < 8; j++)
        BwG3dValid(obj, j, FALSE);
    for (j = 0; j < 2; j++)
    {
        BwG3dValid(obj + 1, j, FALSE);
        BwG3dValid(obj + 2, j, FALSE);
    }
    j = sStanceClip[w[0] & 3];
    BwG3dPlay(obj, j, FALSE, BwG3dLastFrame(obj, j));
    BwG3dPlay(obj + 1, w[1] != 0, FALSE, BwG3dLastFrame(obj + 1, w[1] != 0));
    BwG3dPlay(obj + 2, w[2] != 0, FALSE, BwG3dLastFrame(obj + 2, w[2] != 0));
}

// Castelia's events' later steps (overlay 38 0x021f4200 / 0x021f42bc, state 1 and 2)
static bool32 BwG3dCasteliaDoorEnd(void)        // the door's animation 0 has ended: door n opened
{
    sBwGym.casteliaDoor[sBwG3dWait.arg] = 1;
    sBwGym.casteliaDoorSaved[sBwG3dWait.arg] = 1;
    return FALSE;
}

static bool32 BwG3dCasteliaWallEnd(void)        // the breaking wall (object 33) has ended: wall w gone
{
    u8 w = sBwG3dWait.arg;
    u32 j;
    for (j = 4; j < 8; j++)
        BwG3dValid(33, j, FALSE);
    sBwGym.casteliaWall[w] = 1;
    BwG3dShow(18 + w, FALSE);
    BwG3dShow(25 + w, TRUE);
    BwG3dShow(33, FALSE);
    PlayBwSE(0x6DC, 0);
    return FALSE;
}

static bool32 BwG3dCasteliaSwitchEnd(void)      // the pole's animation 0 has ended: switch n pressed; with its
{                                               // partner pressed (or none) and its wall standing, the wall breaks
    u8 n = sBwG3dWait.arg, w = sBwCasteliaWallOf[n];
    s8 p = sBwCasteliaPartner[n];
    u32 j;
    sBwGym.casteliaSwitch[n] = 1;
    if ((p >= 0 && !sBwGym.casteliaSwitch[p]) || sBwGym.casteliaWall[w])
        return FALSE;
    BwG3dShow(18 + w, FALSE);
    BwG3dShow(33, TRUE);
    BwG3dSetPos(33, sBwG3d.o[18 + w].pos);
    for (j = 4; j < 8; j++)
        BwG3dPlay(33, j, FALSE, 0);
    PlayBwSE(0x6C8, 0);
    BwG3dWaitFor(BW_G3D_ENDED, 33, 4, 0);
    sBwG3dWait.onEnd = BwG3dCasteliaWallEnd;
    sBwG3dWait.arg = w;
    return TRUE;
}

static bool32 BwG3dNimbasaSwitchEnd(void)       // overlay 39 0x021f3e70 state 1: the switch's new position
{
    sBwGym.nimbasaSwitch[sBwG3dWait.arg] ^= 1;
    return FALSE;
}

static bool32 BwG3dIcirrusSwitchEnd(void)       // overlay 45 0x021f39b8 state 1: the switch rests the other way
{
    u8 n = sBwG3dWait.arg;
    BwG3dIcirrusPose(n + 3, BwGimmickWork()[n] == 0);
    return FALSE;
}

static bool32 BwG3dIcirrusBridgeEnd(void)       // overlay 45 0x021f3a68 state 1: SEStop, SE 0x6F0, the bridge
{                                               // rests the other way and its state flips
    u8 n = sBwG3dWait.arg;
    u32 *w = BwGimmickWork();
    BwGimSE(BW_GIM_SE_STOP, 0);
    PlayBwSE(0x6F0, 0);
    BwG3dIcirrusPose(n, w[n] == 0);
    w[n] = !w[n];
    return FALSE;
}

static void BwG3dGymInit(u32 set)
{
    u32 i, j;
    const u32 *w;
    switch (set)
    {
    case BW_GIM_NIMBASA:             // overlay 39 0x021f36fc (its own update, the ride, isn't converted)
        for (i = 0; i < 12; i++)
            BwG3dSetPos(i, sBwNimbasaPos[i]);
        for (i = 0; i < 4; i++)
        {
            u32 clip = sBwGym.nimbasaSwitch[i] ? 2 * i + 2 : 2 * i + 1, sw = sBwGym.nimbasaSwitch[i] != 0;
            BwG3dValid(i, clip, TRUE);          // the cart: its rail's clip for the switch, at its saved frame
            BwG3dValid(i, 0, TRUE);
            BwG3dStop(i, 0, TRUE);
            BwG3dLoop(i, 0, FALSE);
            BwG3dSetFrame(i, clip, sBwNimbasaCart[i]);
            BwG3dStop(i, clip, TRUE);           // ours: the carts stand (Black's ride moves them, not converted)
            for (j = 4; j <= 8; j += 4)         // the switch and the rail: the switch's clip, at its end
            {
                BwG3dValid(i + j, sw, TRUE);
                BwG3dLoop(i + j, 0, FALSE);
                BwG3dLoop(i + j, 1, FALSE);
                BwG3dSetFrame(i + j, sw, BwG3dLastFrame(i + j, sw));
            }
        }
        break;
    case BW_GIM_DRIFTVEIL:           // overlay 43 0x021f36c0 (the save work: block 48's words)
        w = BwGimmickWork();
        for (i = 0; i < 6; i++)
        {
            for (j = 0; j < 2; j++)
            {
                BwG3dLoop(i, j, FALSE);
                BwG3dStop(i, j, TRUE);
            }
            BwG3dDriftveilLift(i);
        }
        {
            static const s32 sElevator[3] = {0xf8000, 0x320000, 0x198000}, sPartition[3] = {0xf8000, -0x280000, 0x188000};
            BwG3dSetPos(7, sElevator);
            for (j = 0; j < 2; j++)
            {
                BwG3dLoop(7, j, FALSE);
                BwG3dStop(7, j, TRUE);
            }
            BwG3dValid(7, 0, TRUE);             // 0x021f4174
            BwG3dValid(7, 1, FALSE);
            BwG3dSetFrame(7, 0, 0);
            BwG3dSetPos(6, sPartition);
            BwG3dValid(6, 0, TRUE);
            BwG3dLoop(6, 0, FALSE);
            BwG3dStop(6, 0, TRUE);
            if (w[6])
                BwG3dSetFrame(6, 0, BwG3dLastFrame(6, 0));
        }
        break;
    case BW_GIM_DRIFTVEIL_ENTRANCE:  // overlay 44: the entrance's elevator (not read: it stands at 0, at rest)
        break;
    case BW_GIM_ICIRRUS:             // overlay 45 0x021f36c0
        w = BwGimmickWork();
        for (i = 0; i < 3; i++)
        {
            BwG3dSetPos(i, sBwIcirrusPos[i]);
            BwG3dSetPos(i + 3, sBwIcirrusPos[i + 3]);
            for (j = 0; j < 2; j++)
            {
                BwG3dLoop(i, j, FALSE);
                BwG3dStop(i, j, TRUE);
                BwG3dLoop(i + 3, j, FALSE);
                BwG3dStop(i + 3, j, TRUE);
            }
            BwG3dIcirrusPose(i, w[i] != 0);
            BwG3dIcirrusPose(i + 3, w[i] != 0);
        }
        break;
    case BW_GIM_OPELUCID:            // overlay 46 0x021f36c0
        for (i = 0; i < 3; i++)
        {
            const s32 *pos[5] = {sBwOpelucidDragon[i], sBwOpelucidArms[i], sBwOpelucidArms[i],
                                 sBwOpelucidButton[2 * i], sBwOpelucidButton[2 * i + 1]};
            for (j = 0; j < 5; j++)
            {
                u32 k;
                BwG3dSetPos(i * 5 + j, pos[j]);
                if (j < 3)
                    sBwG3d.o[i * 5 + j].yaw = sBwOpelucidYaw[i];
                for (k = 0; k < BW_GIM_MAX_ANIMS; k++)   // 0x021f3838: looping off, stopped, unbound
                {
                    BwG3dLoop(i * 5 + j, k, FALSE);
                    BwG3dStop(i * 5 + j, k, TRUE);
                    BwG3dValid(i * 5 + j, k, FALSE);
                }
            }
            BwG3dOpelucidPose(i);
        }
        {
            static const s32 sFloor[3] = {0x200000, 0, 0x200000};
            BwG3dSetPos(15, sFloor);
            BwG3dValid(15, 0, TRUE);
        }
        break;
    case BW_GIM_CASTELIA_GYM:        // overlay 38 0x021f36c0 (the work: save block 48's, words)
        for (i = 0; i < 18; i++)
        {
            bool32 done = i < 8 ? sBwGym.casteliaDoor[i] : sBwGym.casteliaSwitch[i - 8];
            BwG3dSetPos(i, i < 8 ? sBwCasteliaPos0[i] : sBwCasteliaPos8[i - 8]);
            for (j = 0; j < 2; j++)  // both bound, stopped; done: at their last frame
            {
                BwG3dLoop(i, j, FALSE);
                BwG3dValid(i, j, TRUE);
                BwG3dStop(i, j, TRUE);
                if (done)
                    BwG3dSetFrame(i, j, BwG3dLastFrame(i, j));
            }
        }
        for (i = 0; i < 7; i++)      // wall w: object 18 + w while it stands (work +72 + 4w = 0), 25 + w after
        {
            bool32 gone = i < ARRAY_COUNT(sBwGym.casteliaWall) && sBwGym.casteliaWall[i];
            BwG3dSetPos(18 + i, sBwCasteliaWallPos[i]);
            BwG3dSetPos(25 + i, sBwCasteliaWallPos[i]);
            BwG3dShow(gone ? 18 + i : 25 + i, FALSE);
        }
        for (j = 0; j < 2; j++)      // the cocoon
        {
            BwG3dLoop(32, j, FALSE);
            BwG3dStop(32, j, TRUE);
        }
        for (j = 0; j < 8; j++)      // the breaking walls
        {
            BwG3dLoop(33, j, FALSE);
            BwG3dValid(33, j, FALSE);
        }
        for (j = 0; j < 4; j++)
            BwG3dLoop(34, j, FALSE);
        BwG3dShow(33, FALSE);
        BwG3dShow(34, FALSE);
        break;
    }
}

static void BwG3dZoneInit(u32 set)   // the zone gimmicks' setup functions (each overlay's 0x021f36c0)
{
    u32 i, j;
    switch (set)
    {
    case BW_GIM_STRIATON:            // overlay 42 0x021f36c0
        for (i = 0; i < 9; i++)
            BwG3dSetPos(i, sBwStriatonSwitchPos[i]);
        for (i = 0; i < 3; i++)
        {
            BwG3dSetPos(9 + i, sBwStriatonCurtainPos[i]);
            if (sBwGym.striatonCurtain[i])          // open: its opening's last frame
            {
                BwG3dPlay(9 + i, 0, FALSE, BwG3dLastFrame(9 + i, 0));
                BwG3dLoop(9 + i, 0, FALSE);
            }
        }
        break;
    case BW_GIM_NACRENE:             // overlay 40 0x021f36c0
    {
        static const s32 sPos[3] = {0xd0000, 0, 0x98000};
        BwG3dSetPos(0, sPos);
        BwG3dStop(0, 0, TRUE);
        BwG3dLoop(0, 0, FALSE);
        if (sBwGym.nacreneOn)
        {
            BwG3dValid(0, 0, TRUE);
            BwG3dSetFrame(0, 0, BwG3dLastFrame(0, 0));
        }
        break;
    }
    case BW_GIM_NCASTLE:             // overlay 64 0x021f36c0: both hidden, their animations off
    case BW_GIM_BALL_ZORUA:          // overlay 59 0x021f3868 / 0x021f3794 / 0x021f36c0
    case BW_GIM_BALL:
        for (i = 0; i < sBwG3d.objs; i++)
        {
            BwG3dShow(i, FALSE);
            for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
            {
                BwG3dLoop(i, j, FALSE);
                BwG3dStop(i, j, TRUE);
                BwG3dValid(i, j, FALSE);
            }
        }
        break;
    case BW_GIM_NUVEMA_DAY:          // overlay 65 0x021f36c0: the birds at (784, 752) tiles, shown (their
    case BW_GIM_NUVEMA_NIGHT:        // animations bound, stopped) once 0x24E has set the gimmick work's word
    {
        static const s32 sPos[3] = {0x3100000, 0, 0x2f00000};
        bool32 on = BwGimmickWork()[0] != 0;
        BwG3dSetPos(0, sPos);
        BwG3dShow(0, on);
        for (j = 0; j < 2; j++)
        {
            BwG3dLoop(0, j, FALSE);
            BwG3dStop(0, j, TRUE);
            BwG3dValid(0, j, on);
        }
        break;
    }
    default:
        BwG3dGymInit(set);
        break;
    }
}

static EWRAM_DATA bool8 sBwNuvemaBirds = FALSE;   // overlay 65's work +0: the birds are flying (0x24F)

static void BwG3dZoneTick(u32 set)   // the zone gimmicks' updates (besides 0x021be580)
{
    if ((set == BW_GIM_NUVEMA_DAY || set == BW_GIM_NUVEMA_NIGHT) && sBwNuvemaBirds)   // overlay 65 0x021f37dc
    {
        if (set == BW_GIM_NUVEMA_DAY && BwG3dFrame(0, 0) == 60 << 12)
            PlayBwSE(0x7F9, 0);
        if (BwG3dEnded(0, 0))
        {
            BwG3dShow(0, FALSE);
            sBwNuvemaBirds = FALSE;
            BwGimmickWork()[0] = 0;
        }
    }
}

// Striaton: the closed curtains' rows are walls; the curtains' actors aren't drawn
static void BwG3dCollision(u32 set)
{
    u32 i, x;
    if (set != BW_GIM_STRIATON)
        return;
    for (i = 0; i < 3; i++)
    {
        struct ObjectEvent *o = ActorObject(4 + i);
        if (o)
            o->invisible = TRUE;
        for (x = 9; x <= 15; x++)
        {
            s16 lx, ly;
            ToLocal(x, sBwStriatonCurtainRow[i], &lx, &ly);
            MapGridSetMetatileImpassabilityAt(lx + MAP_OFFSET, ly + MAP_OFFSET, !sBwGym.striatonCurtain[i]);
        }
    }
}

// every overworld frame (src/overworld.c): the zone's models set up when it changes (as Black's field
// makes its gimmick when it starts in a zone - after the zone's init script), one field tick of them
// every second frame, and what the page draws
void BwScript_GimmickFrame(void)
{
    u16 zone = BwScript_CurrentZone();
    u32 set = 0, i;
    for (i = 0; i < ARRAY_COUNT(sBwG3dZones); i++)
        if (sBwG3dZones[i][0] == zone)
            set = sBwG3dZones[i][1];
    // overlay 65 0x021f36c0: Black's time zones 3 and 4 (night, late night) have the other birds
    if (set == BW_GIM_NUVEMA_DAY && GetTimeOfDay() == TIME_NIGHT)
        set = BW_GIM_NUVEMA_NIGHT;
    if (zone + 1 != sBwG3dZone || set != sBwG3d.set)
    {
        if (zone + 1 != sBwG3dZone)
            sBwNuvemaBirds = FALSE;
        sBwG3dZone = zone + 1;
        BwG3dSetup(set);
        BwG3dZoneInit(set);
    }
    if (set && !(gMain.vblankCounter1 & 1))
    {
        BwG3dTick();
        BwG3dZoneTick(set);
        sBwG3dTickFrame = gMain.vblankCounter1 + 1;
    }
    BwG3dCollision(set);
    Web3D_SetGimmicks(set ? &sBwG3d : NULL);
}

static bool32 BwG3dTickNow(void)
{
    return sBwG3dTickFrame == gMain.vblankCounter1 + 1;
}

#include "field_effect.h"
#include "constants/field_effects.h"

// --- Royal Unova (zone 52). Black keeps a 0x1B8-byte heap work (gamedata + 0x680 points at it;
// 0x1A5 allocates it with 0x021c8608, 0x1A6 frees it). It is not saved: a reload mid-cruise leaves
// no work, and 0x1A9 kind 4 then gives 10 for every trainer's OBJ code.
// Layout (as Black's accessors read it): +4 s16 the cruise clock, +6 u16 the trainer count n, +8 the
// clock's hour count, 15 records at +12 + 28 * slot (+0 index, +4 trainer id, +8 OBJ code, +12 kind
// 0 battle / 1 talk / 2 special, +16 / +20 two message ids, +24 beaten), bytes +0x1B0..0x1B3 counts.
#define BW_ROYAL_SIZE 0x1B8
static EWRAM_DATA u32 sBwRoyal[BW_ROYAL_SIZE / 4] = {0};
static EWRAM_DATA bool8 sBwRoyalOn = FALSE;
#define ROYAL_B(off)   (((u8 *)sBwRoyal)[off])
#define ROYAL_U16(off) (*(u16 *)((u8 *)sBwRoyal + (off)))
#define ROYAL_S16(off) (*(s16 *)((u8 *)sBwRoyal + (off)))
#define ROYAL_U32(off) (*(u32 *)((u8 *)sBwRoyal + (off)))
#define ROYAL_REC(slot, field) ROYAL_U32(12 + 28 * (slot) + (field))

// Black's tables (overlay with 0x021f36c0)
static const u8 sBwRoyalByWeekday[7] = {7, 4, 3, 4, 5, 4, 6};                 // 0x021f36d2 switch (RTC weekday 0 = Sunday)
static const u8 sBwRoyalFirst[6] = {9, 10, 11, 12, 13, 14};                   // 0x021f3a7c
static const u8 sBwRoyalSecondA[7] = {4, 5, 6, 7, 8, 13, 14};                 // 0x021f3a82
static const u8 sBwRoyalSecondB[8] = {0, 1, 2, 3, 9, 10, 11, 12};             // 0x021f3a90
static const u8 sBwRoyalSex[15][2] = {                                        // 0x021f3ad4 (two words each)
    {0, 0}, {0, 0}, {0, 0}, {0, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 0}, {1, 0},
    {0, 1}, {0, 1}, {0, 1}, {0, 1}, {1, 1}, {1, 1}};
static const u16 sBwRoyalTrainers[10][4] = {                                  // 0x021f3b4c: OBJ, trainer, msg, msg
    {0x34, 0xA9, 0x11, 0x12}, {0x1E, 0xCE, 0x15, 0x16}, {0x1F, 0xCD, 0x19, 0x1A}, {0x0B, 0x92, 0x1D, 0x1E},
    {0x0F, 0xCF, 0x22, 0x23}, {0x0D, 0xD0, 0x26, 0x27}, {0x11, 0xD1, 0x2A, 0x2B}, {0x2C, 0xD3, 0x2F, 0x30},
    {0x2D, 0xD2, 0x34, 0x35}, {0x41, 0x21F, 0x39, 0x3A}};
static const u8 sBwRoyalSpecial[5][3] = {                                     // 0x021f3a98: OBJ, msg, msg
    {0x34, 0x0F, 0x10}, {0x0F, 0x20, 0x21}, {0x2C, 0x2D, 0x2E}, {0x2D, 0x32, 0x33}, {0x14, 0x37, 0x38}};
static const u8 sBwRoyalTalkers[15][3] = {                                    // 0x021f3bec: OBJ, msg, msg
    {0x34, 0x0E, 0x0E}, {0x1E, 0x13, 0x13}, {0x1E, 0x14, 0x14}, {0x1F, 0x17, 0x17}, {0x1F, 0x18, 0x18},
    {0x0B, 0x1B, 0x1B}, {0x0B, 0x1C, 0x1C}, {0x0F, 0x1F, 0x1F}, {0x0D, 0x24, 0x24}, {0x0D, 0x25, 0x25},
    {0x11, 0x28, 0x28}, {0x11, 0x29, 0x29}, {0x2C, 0x2C, 0x2C}, {0x2D, 0x31, 0x31}, {0x14, 0x36, 0x36}};

static u32 BwRoyalRand(u32 n)   // Black 0x020056ec: rand * n >> 32
{
    return ((u32)Random() * n) >> 16;
}

// 0x021f38f4: the pool X[0..14] = 0..14 (X[31] its last index), the order X[15..29] (X[30] its
// length), X[32..38] = 0..6, X[39..40] = 0..1, X[41..50] = 0..9
static void BwRoyalPoolInit(u8 *x)
{
    u32 i;
    x[31] = 14;
    x[30] = 0;
    for (i = 0; i < 15; i++)
    {
        x[i] = i;
        x[15 + i] = 0;
    }
    for (i = 0; i < 7; i++)
        x[32 + i] = i;
    for (i = 0; i < 2; i++)
        x[39 + i] = i;
    for (i = 0; i < 10; i++)
        x[41 + i] = i;
}

static s32 BwRoyalFind(const u8 *x, u8 v)   // 0x021f3934
{
    s32 i;
    for (i = 0; i < 15; i++)
        if (x[i] == v)
            return i;
    return -1;
}

static s32 BwRoyalAt(const u8 *x, s32 i)    // 0x021f394c
{
    return i > x[31] ? -1 : x[i];
}

static bool32 BwRoyalTake(u8 *x, s32 i)     // 0x021f395c
{
    if (i > x[31] || i < 0)
        return FALSE;
    x[i] = x[x[31]];
    if (x[31] != 0)
        x[31]--;
    return TRUE;
}

// 0x021f3980: the 15 slots in a random order: first one of sBwRoyalFirst, then (0x021f3ad4 is read
// with the FIRST pick's index, all of which have word 0 = 0) one of sBwRoyalSecondA, then the rest
static bool32 BwRoyalOrder(u8 *x)
{
    u32 r = BwRoyalRand(6), left, i;
    u8 k = sBwRoyalFirst[r];
    if (!BwRoyalTake(x, BwRoyalFind(x, k)))
        return FALSE;
    x[15 + x[30]++] = k;
    left = 14;
    if (sBwRoyalSex[r][0] == 0)
        k = sBwRoyalSecondA[BwRoyalRand(7)];
    else
        k = sBwRoyalSecondB[BwRoyalRand(8)];
    if (!BwRoyalTake(x, BwRoyalFind(x, k)))
        return FALSE;
    x[15 + x[30]++] = k;
    left--;
    for (i = 0; i < left; i++)
    {
        u32 j = BwRoyalRand(left - i);
        s32 v = BwRoyalAt(x, j);
        if (v < 0 || !BwRoyalTake(x, j))
            return FALSE;
        x[15 + x[30]++] = v;
    }
    return TRUE;
}

// 0x021f38ac: pick `pick` of 0..count-1 without repeats into out
static void BwRoyalDraw(u32 count, u32 pick, u8 *tmp, u8 *out)
{
    u32 i;
    for (i = 0; i < count; i++)
        tmp[i] = i;
    for (i = 0; i < pick; i++)
    {
        u32 r = BwRoyalRand(count);
        out[i] = tmp[r];
        tmp[r] = tmp[count - 1];
        count--;
    }
}

// 0x021f36c0: today's trainers. n (by weekday) battle trainers, 2 special passengers, 13 - n talkers,
// each put on a slot in the random order. A failed order (the second pick already taken) leaves
// Black's order all zeros: every record lands on slot 0.
static void BwRoyalInit(void)
{
    u8 x[51], tmp[15];
    u32 n = sBwRoyalByWeekday[GetDayOfWeek() % 7], i, r = 0, slot;

    ROYAL_U16(6) = n;
    BwRoyalPoolInit(x);
    if (!BwRoyalOrder(x))
        BwRoyalPoolInit(x);
    BwRoyalDraw(10, n, tmp, &x[32]);
    BwRoyalDraw(5, 2, tmp, &x[39]);
    BwRoyalDraw(15, 15 - (n + 2), tmp, &x[41]);
    for (i = 0; i < n; i++)
    {
        u8 kind = x[15 + i];
        ROYAL_B(sBwRoyalSex[kind][0] == 0 ? 0x1B0 : 0x1B1)++;
        ROYAL_B(sBwRoyalSex[kind][1] == 0 ? 0x1B2 : 0x1B3)++;
    }
    for (i = 0; i < n; i++, r++)
    {
        const u16 *e = sBwRoyalTrainers[x[32 + i]];
        slot = x[15 + r];
        ROYAL_REC(slot, 0) = x[32 + i];
        ROYAL_REC(slot, 4) = e[1];
        ROYAL_REC(slot, 8) = e[0];
        ROYAL_REC(slot, 12) = 0;
        ROYAL_REC(slot, 16) = e[2];
        ROYAL_REC(slot, 20) = e[3];
    }
    for (i = 0; i < 2; i++, r++)
    {
        const u8 *e = sBwRoyalSpecial[x[39 + i]];
        slot = x[15 + r];
        ROYAL_REC(slot, 0) = i;
        ROYAL_REC(slot, 4) = 0;
        ROYAL_REC(slot, 8) = e[0];
        ROYAL_REC(slot, 12) = 2;
        ROYAL_REC(slot, 16) = e[1];
        ROYAL_REC(slot, 20) = e[2];
    }
    for (i = 0; i < 15 - (n + 2); i++, r++)
    {
        const u8 *e = sBwRoyalTalkers[x[41 + i]];
        slot = x[15 + r];
        ROYAL_REC(slot, 0) = i;
        ROYAL_REC(slot, 4) = 0;
        ROYAL_REC(slot, 8) = e[0];
        ROYAL_REC(slot, 12) = 1;
        ROYAL_REC(slot, 16) = e[1];
        ROYAL_REC(slot, 20) = e[2];
    }
}

// a/0/0/2 file 45 #73, shown by 0x173's event (0x0217f6a1 -> 0x02190740) when there's no link
static const u8 sBwEntreeChecked[] = _("Checked your Entree.");
static EWRAM_DATA u8 sBwEntreePhase = 0;

// --- the Battle Subway (Gear Station z66-z74, the trains z75 / z76, global scripts 10330-10349).
// Black keeps it in three save blocks and a heap work (0x7EC bytes, gamedata + 0x688):
// block 57, the challenge in play (60 bytes; fields 0x0200d884 / 0x0200d914): u16 +0 bits: 0 field 7,
//   1 (0x0200d87c), 2-5 the play mode (field 0), 6-8 field 9, 9 field 10, 10 field 11; +2 field 1 the
//   battles won this ride; +3, +4, +6, +8 (4), +12 (28), +40 (20) fields 2-6, 8
// block 58, the records: +3 the Wi-Fi rank, u32 +4 flag bits (0x0200dba0: 4-9 a train beaten,
//   1 a challenge saved half-way, 10 ...), u16 +8 + 2m the streak per mode, u16 +44 + 2m a count per
//   mode (0x0200db44: != 0)
// block 59, the Wi-Fi Train's downloaded data: bytes +254, +255, +257, +258, +259 and 30 records.
// Play modes (0x021cbcc4 from the platform's zone 67-73): 0 Single, 1 Double, 2 Multi, 3 Multi with
// a friend, 4 Wi-Fi, 5 Super Single, 6 Super Double, 7 Super Multi, 8 Super Multi with a friend.
// unverified: ours are EWRAM, not saved (Black saves them; nothing here wins a battle that would
// write a record, so they stay as a new game's)
static EWRAM_DATA struct
{
    u16 flags;       // block 57 +0
    u8 won;          // +2 field 1
    u8 f2;           // +3
} sBwSubwayPlay = {0};
static EWRAM_DATA struct
{
    u8 rank;         // block 58 +3
    u32 bits;        // +4
    u16 streak[9];   // +8
    u16 count[9];    // +44
} sBwSubwayRec = {0};
// the work (0x021c9934 allocates it): +8 the members to choose (0x021ca270), +9 the play mode,
// u16 +12 bits (1-2, 5-7, 8, 9, 10-11, 12: what 0x137-0x163 set), u16 +14 the streak this ride,
// u16 +16, +30.. the members' party slots, u16 +50.. the trainers of the ride
static EWRAM_DATA struct
{
    u8 type, mode;
    u16 bits, streak, f16;
    u8 slot[4];
    u16 trainer[14];
} sBwSubway = {0};
static EWRAM_DATA bool8 sBwSubwayOn = FALSE;

#define SUBWAY_SUB(x) (x)   // 0x15A's sub-ids (not script ops: kept apart from audit.py's "case 0x" count)
#define BW_SUB_MODE()  ((sBwSubwayPlay.flags >> 2) & 15)      // block 57 field 0

static u16 BwSubwayMembers(u16 mode)   // 0x021ca270: Pokémon to enter (3 singles, 4 doubles, 2 multi)
{
    static const u8 sMembers[9] = {3, 4, 2, 2, 3, 3, 4, 2, 2};
    return mode < 9 ? sMembers[mode] : 0;
}

static bool32 BwSubwayBit(u32 bit, u32 op)   // 0x0200dba0 on block 58: 0 get, 1 set, 2 clear
{
    if (bit >= 11)
        return FALSE;
    if (op == 0)
        return (sBwSubwayRec.bits >> bit) & 1;
    if (op == 1)
        sBwSubwayRec.bits |= 1u << bit;
    else if (op == 2)
        sBwSubwayRec.bits &= ~(1u << bit);
    return FALSE;
}
#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_GYM:
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        break;

    case BW_WAIT_GIMMICK:
        while (sBwGim.i < sBwGim.n)
        {
            u32 i = sBwGim.i;
            if (!sBwGim.started)
            {
                BwGimSE(sBwGim.se[i], sBwGim.fallback[i]);
                sBwGim.left = sBwGim.ticks[i] == BW_GIM_PLAYER ? 0 : sBwGim.ticks[i] * 2;
                sBwGim.started = TRUE;
            }
            if (sBwGim.ticks[i] == BW_GIM_PLAYER)
            {
                if (!ObjectEventClearHeldMovementIfFinished(&gObjectEvents[gPlayerAvatar.objectEventId]))
                    return TRUE;
            }
            else if (sBwGim.left)
            {
                sBwGim.left--;
                return TRUE;
            }
            sBwGim.i++;
            sBwGim.started = FALSE;
        }
        if (sBwGimEnd)             // the models' state once the event is over
        {
            sBwGimEnd(sBwGimEndArg);
            sBwGimEnd = NULL;
        }
        break;

    case BW_WAIT_G3D:          // a gimmick model's event: one step per field tick (after the models' update)
        if (!BwG3dTickNow())
            return TRUE;
        switch (sBwG3dWait.kind)
        {
        case BW_G3D_ENDED:
            if (!BwG3dEnded(sBwG3dWait.obj, sBwG3dWait.anim))
                return TRUE;
            if (sBwG3dWait.done)
                *sBwG3dWait.done = 1;
            if (sBwG3dWait.onEnd && sBwG3dWait.onEnd())
                return TRUE;
            break;
        case BW_G3D_FRAME:
            if (BwG3dFrame(sBwG3dWait.obj, sBwG3dWait.anim) < sBwG3dWait.frame)
                return TRUE;
            break;
        case BW_G3D_MOVE:          // overlay 64 0x021f3af8, overlay 59 0x021f3b90
        {
            s32 pos[3], k;
            u32 i;
            u16 n = ++sBwG3dWait.count, t = sBwG3dWait.ticks ? sBwG3dWait.ticks : 1;
            for (i = 0; i < 3; i++)
                pos[i] = sBwG3dWait.from[i] + (sBwG3dWait.to[i] - sBwG3dWait.from[i]) * n / t;
            k = n >= (t + 1) / 2 ? t - n : n;   // up to half way, then down again
            pos[1] += sBwG3dWait.height * k / t;
            BwG3dSetPos(sBwG3dWait.obj, pos);
            if (n < t)
                return TRUE;
            if (sBwG3dWait.hideAtEnd)
                BwG3dShow(sBwG3dWait.obj, FALSE);
            break;
        }
        case BW_G3D_TICKS:
            if (++sBwG3dWait.count < sBwG3dWait.ticks)
                return TRUE;
            break;
        default:                   // N's Castle, Castelia, Nuvema (src/bw_cmds_d.inc)
            if (BwG3dWaitOther())
                return TRUE;
            break;
        }
        break;

    case BW_WAIT_CUTIN:
        if (FieldEffectActiveListContains(FLDEFF_FIELD_MOVE_SHOW_MON_INIT)
         || FieldEffectActiveListContains(FLDEFF_FIELD_MOVE_SHOW_MON))
            return TRUE;
        break;
    case BW_WAIT_ENTREE:   // 0x0217f6a1 states 5 (printed), 6 (pad & 0xF3: A, B or the D-pad), 7 (closed)
        if (sBwEntreePhase == 0)
        {
            if (!IsFieldMessageBoxHidden())
                return TRUE;
            sBwEntreePhase = 1;
            return TRUE;
        }
        if (!JOY_NEW(A_BUTTON | B_BUTTON | DPAD_ANY))
            return TRUE;
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
        break;
#endif

#ifdef BW_CMDS_CASES
        // --- Striaton Gym (z7): 9 floor switches (models 0-8) and 3 curtains (models 9-11, ov42)
        case 0x186: // (VALUE bits) (Black 0x0215cdb8 -> ov37 0x021f3724): zone init, curtain i open = bit i
        {           // (the script passes 0/0/1/3/7/7/7 for its progress var 0x4082)
            u16 v = BwFlex(Read16());
            u32 i;
            for (i = 0; i < 3; i++)
                sBwGym.striatonCurtain[i] = (v >> i) & 1;
            sBwG3dZone = 0;                // the gimmick's models are set up from it (ov42 0x021f36c0)
            break;
        }
        case 0x187: // (READ16 switch) (Black 0x021b247c -> ov42 0x021f3834(n, 1)): switch n (< 9) pressed:
        case 0x189: // event 0x021f38d4 binds its animation 0 (the 2-frame press), running and at its last
        {           // frame / 0x189 (0x021b24b8, (n, 0)): stopped at frame 0 - back up; not looping. The event
                    // ends on its second tick; n >= 9: no event, the command still yields
            u16 n = Read16();
            if (n < 9)
            {
                if (op == 0x187)
                    BwG3dPlay(n, 0, FALSE, BwG3dLastFrame(n, 0));
                else
                    BwG3dPlay(n, 0, TRUE, 0);
                BwG3dLoop(n, 0, FALSE);
                BwG3dWaitFor(BW_G3D_TICKS, n, 0, 0);
                sBwG3dWait.ticks = 2;
            }
            else
            {
                BwGymWait(1);
            }
            break;
        }
        case 0x188: // (READ16 curtain) (Black 0x021b24f4 -> ov42 0x021f3888 / event 0x021f3980): curtain n
        {           // (object 9 + n; n <= 3, though there are 3) plays its opening (a/1/2/2 10/12/14, 81 frames)
                    // from frame 0 until it ends; then work byte n = 1. Script: SE 0x69C, the curtain's actor
                    // walks out of the way. Ours: its row stops being a wall then (BwG3dCollision)
            u16 n = Read16();
            if (n < 3)
            {
                BwG3dPlay(9 + n, 0, FALSE, 0);
                BwG3dLoop(9 + n, 0, FALSE);
                BwG3dWaitFor(BW_G3D_ENDED, 9 + n, 0, 0);
                sBwG3dWait.done = &sBwGym.striatonCurtain[n];
            }
            else
            {
                BwGymWait(1);              // n == 3: Black's event works on an object the unit doesn't have
            }
            break;
        }

        // --- Nacrene Gym (z18): the bookshelf to Lenora's room (ov40, model 0)
        case 0x182: // (VALUE on) (Black 0x0215cd80 -> ov37 0x021f36e8): zone init, the shelf has moved
        {           // (the script passes 1 once its var 0x408A is 7)
            sBwGym.nacreneOn = BwFlex(Read16()) != 0;
            sBwG3dZone = 0;                // the gimmick's model is set up from it (ov40 0x021f36c0)
            break;
        }
        case 0x185: // (READ16 n) (Black 0x021b2444 -> ov40 0x021f37ec / event 0x021f381c): n must be 0: the
        {           // shelf (object 0) plays its move (a/1/1/0 file 1, 360 frames) from frame 0 until it
            u16 n = Read16();              // ends, then work +4 = 1
            if (n < 1)
            {
                BwG3dPlay(0, 0, FALSE, 0);
                BwG3dWaitFor(BW_G3D_ENDED, 0, 0, 0);
                sBwG3dWait.done = &sBwGym.nacreneOn;
            }
            else
            {
                BwGymWait(1);
            }
            break;
        }

        // --- Castelia Gym (z29): honey doors (models 0-7), switches (8-17), walls (18-24, 25-31 broken),
        // the trainers' cocoon (32), the breaking wall (33) (ov38)
        case 0x18F: // (8 x VARREF) (Black 0x0215cdf0 -> ov37 0x021f3768): zone init from the saved doors: door i
        {           // opened -> its var = 1 (never cleared), door and its switches set; a wall whose two
            u16 vars[8];                   // switches are set is gone
            u32 i, j;
            for (i = 0; i < 8; i++)
                vars[i] = Read16();
            for (i = 0; i < 8; i++)
            {
                if (!sBwGym.casteliaDoorSaved[i])
                    continue;
                sBwGym.casteliaDoor[i] = 1;
                BwVarSet(vars[i], 1);
                for (j = 0; j < 2; j++)
                    if (sBwCasteliaDoorSwitch[i][j] >= 0)
                        sBwGym.casteliaSwitch[sBwCasteliaDoorSwitch[i][j]] = 1;
            }
            for (i = 0; i < 6; i++)
                if (sBwGym.casteliaSwitch[sBwCasteliaWallSwitch[i][0]] && sBwGym.casteliaSwitch[sBwCasteliaWallSwitch[i][1]])
                    sBwGym.casteliaWall[i] = 1;
            sBwG3dZone = 0;                // the gimmick's models are set up from it (ov38 0x021f36c0)
            break;
        }
        case 0x18C: // (VARREF door) (Black 0x021b252c -> ov38 0x021f4184 / event 0x021f4200): door n (< 8) plays
        {           // its two animations (bound, running on from where they are) until the first ends (a/1/3/5
            u16 n = BwVarGet(Read16());    // 12 / 13: 2 frames); then door n opened (work and saved)
            if (n < 8)
            {
                BwG3dValid(n, 0, TRUE);
                BwG3dStop(n, 0, FALSE);
                BwG3dValid(n, 1, TRUE);
                BwG3dStop(n, 1, FALSE);
                BwG3dWaitFor(BW_G3D_ENDED, n, 0, 0);
                sBwG3dWait.onEnd = BwG3dCasteliaDoorEnd;
                sBwG3dWait.arg = n;
            }
            else
            {
                BwGymWait(1);
            }
            break;
        }
        case 0x18D: // (VARREF switch) (Black 0x021b2568 -> ov38 0x021f41b0 / event 0x021f42bc): switch n (< 10,
        {           // object 8 + n) runs its two animations until the first ends (33 frames); then pressed. If
            u16 n = BwVarGet(Read16());    // its partner is pressed too (or it has none) and its wall stands:
            if (n < 10)                    // the wall (18 + w) gives way to object 33 at its place, which runs
            {                              // its animations 4-7 (121 frames) with SE 0x6C8; then the wall is
                BwG3dValid(8 + n, 0, TRUE);    // gone (object 25 + w, SE 0x6DC)
                BwG3dStop(8 + n, 0, FALSE);
                BwG3dValid(8 + n, 1, TRUE);
                BwG3dStop(8 + n, 1, FALSE);
                BwG3dWaitFor(BW_G3D_ENDED, 8 + n, 0, 0);
                sBwG3dWait.onEnd = BwG3dCasteliaSwitchEnd;
                sBwG3dWait.arg = n;
            }
            else
            {
                BwGymWait(1);
            }
            break;
        }
        case 0x18E: // (READ16 trainer) (Black 0x021b25a4 -> ov38 0x021f41dc / event 0x021f44c0): the cocoon
        {           // (object 32) at trainer n's place (0x021f465c) plays (a/1/3/5 10/11, 31 frames); meanwhile zone
            u16 n = Read16();              // script 3 + n runs (the trainer appears) and is waited for; when the
            switch (sBwGymCocoon)          // animation ends, the event becomes zone script 5 + n (the battle).
            {                              // Re-enters itself (pc back over the command) between the steps.
            case 0:
            {
                static const s32 sCocoon[2][3] = {{0x268000, 0, 0x198000}, {0x148000, 0, 0x1d8000}};
                BwG3dPlay(32, 0, FALSE, 0);
                BwG3dPlay(32, 1, FALSE, 0);
                BwG3dSetPos(32, sCocoon[n != 0]);
                sBwGymStart = gMain.vblankCounter1;
                sBwGymCocoon = 1;
                Top()->pc -= 4;
                BwGymWait(1);
                break;
            }
            case 1:
                sBwGymCocoon = 2;
                Top()->pc -= 4;
                PushScript(3 + (n != 0), sBwZones[sVm.zone].scripts, sBwZones[sVm.zone].text, TRUE);
                break;
            case 2:                        // until the cocoon's animation 0 has ended
                sBwGymCocoon = 3;
                Top()->pc -= 4;
                if (!BwG3dEnded(32, 0))
                    BwG3dWaitFor(BW_G3D_ENDED, 32, 0, 0);
                break;
            default:
                sBwGymCocoon = 0;
                PushScript(5 + (n != 0), sBwZones[sVm.zone].scripts, sBwZones[sVm.zone].text, TRUE);
                break;
            }
            break;
        }

        // --- Nimbasa Gym (z63): the coaster's 4 track switches (models 4-7 and 8-11, ov39)
        case 0x17F: // (VARREF a, VARREF b) (Black 0x0215cd3c -> ov37 0x021f36c0): zone init, a != 0 -> work +20 = 1,
        {           // b != 0 -> work +22 = 1 (the script passes flags 0x74 / 0x75: the two trainers beaten)
            u16 a = BwVarGet(Read16()), b = BwVarGet(Read16());
            if (a)
                sBwGym.nimbasaPass[0] = 1;
            if (b)
                sBwGym.nimbasaPass[1] = 1;
            break;
        }
        case 0x180: // (READ16 switch) (Black 0x021b2380 -> ov39 0x021f3e24 / event 0x021f3e70): switch n (< 4):
        {           // objects 4 + n and 8 + n change to the other position's animation (from frame 0, 2 frames;
            u16 n = Read16();              // SE 0x689) and play it until both end; then its position flips
            if (n < 4)                     // (0x021f4740 also re-routes that track: Black's ride, not converted)
            {
                u32 to = !sBwGym.nimbasaSwitch[n], k;
                for (k = 4; k <= 8; k += 4)
                {
                    BwG3dValid(n + k, !to, FALSE);
                    BwG3dPlay(n + k, to, FALSE, 0);
                }
                PlayBwSE(0x689, 0);
                BwG3dWaitFor(BW_G3D_ENDED, 4 + n, to, 0);
                sBwG3dWait.onEnd = BwG3dNimbasaSwitchEnd;
                sBwG3dWait.arg = n;
            }
            else
            {
                BwGymWait(1);
            }
            break;
        }
        case 0x181: // (READ16 n) (Black 0x021b23b8 -> ov39 0x021f4134 -> 0x021f4184): n 1 -> work +20 = 1,
        {           // n 2 -> work +22 = 1 (a trainer beaten: that part of the ride opens); no wait
            u16 n = Read16();
            if (n == 1 || n == 2)
                sBwGym.nimbasaPass[n - 1] = 1;
            break;
        }

        // --- Driftveil Gym (zone 97 the Gym floor, gimmick 7, overlay 43; zone 98 the entrance, overlay 44)
        case 0x18A: // (Black 0x021b268c -> 0x021f42a8): arriving on the Gym floor from above: the elevator
                    // (gimmick model 7) and the player put at height 55 and the camera unbound, for
                    // 0x191(0)'s ride down. Ours: no elevator model and no player height in the 3D view
            break;
        case 0x18B: // (Black 0x021b269c -> overlay 44 0x021f3970): the same at the entrance (zone 98): model 0
                    // and the player at height -5, the camera unbound, for 0x192(0)'s ride up. Ours: as 0x18A
            break;
        case 0x190: // (lift) (Black 0x021b25dc -> 0x021f398c, event 0x021f3ac1): one of the Gym's six lifts
        {           // goes to its other height, with the people standing on it; waits
            u16 n = Read16();
            u32 *w = BwGimmickWork();
            s32 from, to, d;
            if (n >= 6)
            {
                sVm.wait = BW_WAIT_FRAMES;    // no event: the handler only yields
                sVm.waitFrames = 1;
                break;
            }
            from = sBwDriftveilLifts[n][w[n] ? 1 : 0];
            to = sBwDriftveilLifts[n][w[n] ? 0 : 1];
            d = to > from ? to - from : from - to;
            BwGimBegin();
            // tick 1 gathers who stands on it; a small camera jolt (0x021f41b8: 2 bounces of 1 unit,
            // every other tick, 7 ticks); the camera's height lag drained (0x0218f0a8 / 0x0218f0e8)
            BwGimStep(9, 0, 0);
            if (n == 5 && from == 50 && !w[6])
            {
                // the last lift, the first time down (0x021f3fe8, save word 6): at 0.5 units a tick to
                // -35, a stop (SE 0x6CD, a camera bounce of 4 every other tick, 15 ticks, then 100 ticks),
                // then on at 1/8 unit a tick to -59
                BwGimStep((50 + 35) * 2, 0x6CA, 0);
                BwGimStep(15 + 100, 0x6CD, 0);
                BwGimStep((59 - 35) * 8, 0x6CA, 0);
                w[6] = 1;
            }
            else
            {
                BwGimStep(d * (n == 5 ? 2 : 4), 0x6CA, 0);     // 0x4000 a tick (lift 5: 0x8000), fx 1 << 16
            }
            // at the top / bottom: SE 0x6CB and a camera bounce (4, every other tick: 15 ticks), then the
            // lift's own clip (0x021f3fbc) and its new collision height (0x021c06c0, 0x021f3f38)
            BwGimStep(15 + 1, 0x6CB, 0);
            BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);
            w[n] = !w[n];                                  // 0x021f3cf6: the state flips once it's there
            BwGimRun();
            sBwGimEnd = BwG3dDriftveilLiftEnd;             // ours: the lift's model at its new height then
            sBwGimEndArg = n;
            // not here: the lift models (unova3d.js has no gimmick models), the riders' heights and
            // the camera bounce (web3d.c), the lift's collision height (our collision has no heights);
            // lift 5's last state (0x021f3d4c, waits for 0x021a0244) not read
            break;
        }
        case 0x191: // (up) (Black 0x021b2614 -> 0x021f3a28, event 0x021f3d79): the elevator between the Gym
        {           // floor and the entrance: up != 0 from 50 up to 55 (leaving), 0 from 55 down to 50
                    // (arriving, after 0x18A); waits
            bool32 up = Read16() != 0;
            BwGimBegin();
            BwGimStep(1, up ? 0x6CA : 0x6DA, 0);    // tick 1: up keeps the camera where it is (0x0218ec54)
            BwGimStep(40, 0, 0);                    // 5 units at 0x2000 a tick, the player riding along
            if (!up)
            {
                BwGimStep(15 + 1, 0x6CB, 0);        // the landing: camera bounce (0x021f41b8: 4, every other tick)
                BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);   // model 7's clip 1 (the doors), the camera rebound
            }
            else
            {
                BwGimStep(1, 0, 0);
            }
            BwGimRun();
            break;
        }
        case 0x192: // (down) (Black 0x021b2650 -> overlay 44 0x021f3770, event 0x021f37f1): the entrance's
        {           // elevator (zone 98, model 0): down != 0 from 0 to -5 (leaving), 0 from -5 up to 0 (arriving)
            bool32 down = Read16() != 0;
            BwGimBegin();
            BwGimStep(1, down ? 0x6CA : 0x6DA, 0);
            BwGimStep(40, 0, 0);                    // 5 units at 0x2000 a tick
            if (!down)
            {
                BwGimStep(1, 0x6CB, 0);
                BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);   // model 0's clip 0, the camera rebound (0x0218ec30)
            }
            else
            {
                BwGimStep(1, 0, 0);
            }
            BwGimRun();
            break;
        }

        // --- Icirrus Gym (zone 114, gimmick 9, overlay 45): three rotating bridges (models 0-2) and
        // their switches (models 3-5); the work's words 0-2 are the bridges' states
        case 0x193: // (switch) (Black 0x021b26ac -> 0x021f384c, event 0x021f39b9): the switch (object n + 3) runs
        {           // its clip for the bridge's state (10 frames) until it ends, then rests in the other pose
                    // (0x021f3938); waits
            u16 n = Read16();
            if (n >= 3)
            {
                sVm.wait = BW_WAIT_FRAMES;
                sVm.waitFrames = 1;
                break;
            }
            {
                u32 st = BwGimmickWork()[n] != 0;
                BwG3dStop(n + 3, st, FALSE);
                BwG3dWaitFor(BW_G3D_ENDED, n + 3, st, 0);
                sBwG3dWait.onEnd = BwG3dIcirrusSwitchEnd;
                sBwG3dWait.arg = n;
            }
            break;
        }
        case 0x194: // (bridge) (Black 0x021b26e4 -> 0x021f3888, event 0x021f3a69): bridge n (object n) runs its clip
        {           // for the state (60 frames) with SE 0x6D0 until it ends; then SEStop, SE 0x6F0, it rests the
            u16 n = Read16();              // other way and the state flips; waits. Not here: which rail lines
            if (n >= 3)                    // the bridge joins (its rails, a/0/7/9)
            {
                sVm.wait = BW_WAIT_FRAMES;
                sVm.waitFrames = 1;
                break;
            }
            {
                u32 st = BwGimmickWork()[n] != 0;
                BwG3dStop(n, st, FALSE);
                PlayBwSE(0x6D0, 0);
                BwG3dWaitFor(BW_G3D_ENDED, n, st, 0);
                sBwG3dWait.onEnd = BwG3dIcirrusBridgeEnd;
                sBwG3dWait.arg = n;
            }
            break;
        }
        case 0x195: // (trigger) (Black 0x021b271c -> 0x021f38c4): a bridge end's trigger: n < 8, the zone
        {           // mixes grid and rails (fieldsys +0x108's word == 2) and the bridge n names
                    // (0x021f3b60) is in the state it names: the player goes from the grid onto the rail
                    // or back (0x021a6dc4); doesn't wait
            u16 n = Read16();
            u32 *w = BwGimmickWork();
            if (n < 8 && (w[sBwIcirrusTriggers[n][0]] != 0) == sBwIcirrusTriggers[n][1])
                BwRail_SwitchGridRail();   // needs src/bw_rail.c's new BwRail_SwitchGridRail (see the report)
            break;
        }

        // --- Opelucid Gym (zone 121, gimmick 10, overlay 46): the dragon statue's three parts; per part
        // three words of the work: its stance 0..3 and two switch slots; models part * 5 + 0 (the
        // part), + 1 / + 2 (the slots), + 3 / + 4 (the floor levers)
        case 0x196: // (Black 0x0215ce70 -> overlay 37 0x021f3800): the statue as the Gym starts it
        {
            static const u32 sInit[9] = {3, 0, 1, 1, 1, 1, 2, 1, 0};
            u32 *w = BwGimmickWork();
            memcpy(w, sInit, sizeof(sInit));
            sBwG3dZone = 0;                // the gimmick's models are set up from it (ov46 0x021f36c0)
            break;
        }
        case 0x197: // (part, side) (Black 0x021b273c -> 0x021f3a88, event 0x021f3bfd): the lever (model
        {           // part * 5 + 3, side: + 4) plays clip 0 with SE 0x6D3 (sub-event 0x021f3de9); waits
            u16 part = Read16();
            Read16();
            (void)part;
            BwGimBegin();
            BwGimStep(1, 0x6D3, 0);
            BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);
            BwGimRun();
            break;
        }
        case 0x198: // (way) (Black 0x021b277c -> 0x021f3b5c, event 0x021f3efd): the player hops one tile
        {           // sideways onto the lever: SE 0x55E, 8 ticks of 0x2000 sideways (way 2: west, else east)
                    // on an arc (0x021f4130), SE 0x6D3; waits
            u16 way = Read16();
            struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
            BwGimBegin();
            BwGimStep(1, 0x55E, 0);
            if (!BwRail_PlayerOnRail() && ObjectEventSetHeldMovement(pl, way == 2 ? MOVEMENT_ACTION_JUMP_LEFT : MOVEMENT_ACTION_JUMP_RIGHT) == 0)
                BwGimStep(BW_GIM_PLAYER, 0, 0);     // our one-tile jump: 16 frames, Black's 8 ticks
            else
                BwGimStep(8, 0, 0);
            BwGimStep(1, 0x6D3, 0);
            BwGimRun();
            break;
        }
        case 0x199: // (part) (Black 0x021b27f8 -> 0x021f3b18, event 0x021f3d41): the part takes the stance
        {           // its two slots make (0x021f3bc8: 0 0 -> 0, 0 x -> 3, x 0 -> 2, x x -> 1), its clip
                    // from the old stance to the new (0x021f41c4) with SE 0x6D4 then 0x6D9; waits
            u16 part = BwFlex(Read16());
            u32 *w = BwGimmickWork();
            if (part < 3)
            {
                u32 *p = &w[part * 3];
                p[0] = !p[1] ? (!p[2] ? 0 : 3) : (!p[2] ? 2 : 1);
            }
            BwGimBegin();
            BwGimStep(1, 0x6D4, 0);
            BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);
            BwGimStep(0, BW_GIM_SE_STOP, 0);
            BwGimStep(1, 0x6D9, 0);
            BwGimRun();
            if (part < 3)                  // the statue in its new stance's rest pose (0x021f38d4); not here:
                BwG3dOpelucidPose(part);   // the clip between the stances (0x021f41c4) and 0x021f4078's new
            break;                         // rail lines for the stance (which arms you can walk on)
        }
        case 0x19A: // (part, slot) (Black 0x021b27b4 -> 0x021f3ad0, event 0x021f3c8d): the slot (model part *
        {           // 5 + 1, slot 1: + 2) flips (its word: 0 <-> 1) with SE 0x6FC then 0x6FD; waits
            u16 part = BwFlex(Read16());
            u16 slot = BwFlex(Read16());
            u32 *w = BwGimmickWork();
            if (part < 3 && slot < 2)
                w[part * 3 + 1 + slot] = !w[part * 3 + 1 + slot];
            BwGimBegin();
            BwGimStep(1, 0x6FC, 0);
            BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);
            BwGimStep(0, BW_GIM_SE_STOP, 0);
            BwGimStep(1, 0x6FD, 0);
            BwGimRun();
            if (part < 3)                  // the arm's new rest pose (0x021f38d4; its clip not read)
                BwG3dOpelucidPose(part);
            break;
        }

        // --- the Elite Four's rooms (zones 140-143, overlay 56)
        case 0x1A2: // (room 1-4) (Black 0x021b5610 -> 0x021f36f0, event 0x021f3735): the room after its
        {           // Elite Four member is beaten: a camera animation (a resource, 0x02011510), the room's
                    // models and a 3D effect (0x021f42c0); at the end the camera takes the room's other
                    // zone camera (0x021f42b0: 28 + room - 1, as 0x1A3); waits
            u16 room = BwFlex(Read16());
            if (room >= 1 && room <= 4)
                Web3D_CameraSetZoneCamera(28 + room - 1);
            BwGimBegin();
            BwGimStep(4, 0, 0);                       // states 0-2: set up, the camera's height lag drained
            BwGimStep(BW_GIM_CLIP_UNKNOWN, 0, 0);     // unverified: the camera animation's length not read
            BwGimRun();
            break;
        }
        case 0x1A3: // (room 1-4) (Black 0x021b5650): the field camera takes the room's other zone camera
        {           // (0x021f36c8: 28 + room - 1, 0x0218e17c); the room's init script, once the room is beaten
            u16 room = BwFlex(Read16());
            if (room >= 1 && room <= 4)
                Web3D_CameraSetZoneCamera(28 + room - 1);
            break;
        }
        case 0x1A4: // (room) (Black 0x021b568c): rooms 1-4 start their 3D effect (0x021bb990, overlay 56,
                    // descriptors 0x021f4344 / 0x021f4374 / 0x021f438c / 0x021f435c); 0 and others nothing.
                    // Ours: the page has no such effects
            BwFlex(Read16());
            break;

        // --- Royal Unova (zone 52, script file 104): Black's cruise work (see sBwRoyal)
        case 0x1A5: // (Black 0x021c881c): allocate the work and draw today's trainers (0x021c8608 -> 0x021f36c0),
            if (!sBwRoyalOn)  // only if there is none yet. 0x021c8608 zeroes +0, +4, +8, +0x1B0..0x1B7 only;
            {                 // unverified: the rest of Black's heap block (the records' beaten words) - zero here
                memset(sBwRoyal, 0, sizeof(sBwRoyal));
                sBwRoyalOn = TRUE;
                BwRoyalInit();
            }
            break;
        case 0x1A6: sBwRoyalOn = FALSE; break;   // (Black 0x021c8848 -> 0x021666a4): free the work
        case 0x1A7: // (kind, -> v) (Black 0x021c8868 -> 0x021c8738): 0..3 the trainer counts +0x1B0..0x1B3
        {           // (by 0x021f3ad4's two words), 4 the battle trainers n, 5 the beaten records of 15, else 0
            u16 kind = Read16(), dest = Read16(), v = 0, i;
            if (sBwRoyalOn)
            {
                if (kind <= 3)
                    v = ROYAL_B(0x1B0 + kind);
                else if (kind == 4)
                    v = ROYAL_U16(6);
                else if (kind == 5)
                    for (i = 0; i < 15; i++)
                        v += ROYAL_REC(i, 24) != 0;
            }
            BwVarSet(dest, v);
            break;
        }
        case 0x1A8: // (a, b) (Black 0x021c88ac -> 0x021c86e8): the cruise clock +4 goes on 30 * a; reaching the
        {           // next 0x546, b = 0 sets it there and counts the hour (+8), b = 1 stops one short of it
            u16 a = Read16(), b = Read16();
            if (sBwRoyalOn)
            {
                s32 t = ROYAL_S16(4);
                if (t % 0x546 + 30 * a >= 0x546)
                {
                    u32 h = ROYAL_U32(8) + 1;
                    if (b)
                        ROYAL_S16(4) = h * 0x546 - 1;
                    else
                    {
                        ROYAL_S16(4) = h * 0x546;
                        ROYAL_U32(8) = h;
                    }
                }
                else
                {
                    ROYAL_S16(4) = t + 30 * a;
                }
            }
            break;
        }
        case 0x1A9: // (slot, kind, p, -> v) (Black 0x02166734): a record's field: 4 OBJ code (no work: 10,
        {           // 0x02166658), 5 kind, 6 trainer id, 7 message p (+16 + 4p), 8 beaten; 0..3 and others 0
            u16 slot = BwFlex(Read16()), kind = Read16(), p = BwFlex(Read16()), dest = Read16(), v = 0;
            if (kind == 4 && !sBwRoyalOn)
                v = 10;
            else if (sBwRoyalOn && slot < 15)
            {
                switch (kind)
                {
                case 4: v = ROYAL_REC(slot, 8); break;
                case 5: v = ROYAL_REC(slot, 12); break;
                case 6: v = ROYAL_REC(slot, 4); break;
                case 7: v = ROYAL_U32(12 + 28 * slot + 16 + 4 * p); break;
                case 8: v = ROYAL_REC(slot, 24) != 0; break;
                }
            }
            BwVarSet(dest, v);
            break;
        }
        case 0x1AA: // (slot, kind, -, v) (Black 0x021c88ec): kind 8 sets the record's beaten word to v == 1
        {           // (0x021c87d4); other kinds nothing. The third parameter is read and not used
            u16 slot = BwFlex(Read16()), kind = Read16(), v;
            Read16();
            v = BwFlex(Read16());
            if (kind == 8 && sBwRoyalOn && slot < 15)
                ROYAL_REC(slot, 24) = (v == 1);
            break;
        }
        case 0x1AB: // (-> v) (Black 0x021667e0 -> event 0x021666b9): app 0xCB (proc 0x021bfb3c) with the clock;
        {           // after it, v = (its result word +20 == 2: the cruise is over) and the clock = its word +16,
            // the hour count +8 raised to clock / 0x546 (0x02166714). Ours has no such app: Black's request
            // block as 0x02161c84 leaves it (zeroed) -> v = 0, clock 0.
            // unverified: what the app itself shows and returns
            u16 dest = Read16();
            BwVarSet(dest, 0);
            if (sBwRoyalOn)
                ROYAL_S16(4) = 0;   // 0x02166714: +8 = max(+8, 0 / 0x546): unchanged
            break;
        }
        case 0x1AC: // (Black 0x021c8960 -> 0x021c8810): the work's first 36 bytes zeroed (the clock, n, the hour
            if (sBwRoyalOn)   // count and slot 0's record up to its beaten word), then +2's low byte
                memset(sBwRoyal, 0, 36);
            break;

        // --- field effects (Black's field effect events, 0x021c1cb0 -> event 0x021c1e7d)
        case 0x19F: // PlayFieldEffect(id) (Black 0x021c812c): effect id's 3D cut-in, the script waiting for it.
            // Scripts: 2..10 / 0x2A..0x31 a Gym badge (player male / female), 0x14 the Relic Song (Castelia),
            // 0x29 (global 10395), 0x32 / 0x33 the Pokédex (zone 396). Each plays beside an ME the script waits
            // for itself (MEPlay ... MEWait). unverified: the effect's own length and pictures - ours has none,
            // nothing is shown and the script goes on
            Read16();
            break;
        case 0x1A0: // PlayHMCutInEffect(slot) (Black 0x021c8170 -> 0x021c1d68 / 0x021c1d18, effect 3): the party
        {           // Pokémon's cut-in with its cry (0x021c2855: 0x02006984 5 ticks in), the script waiting for
            // the end. Ours: our field-move cut-in of that Pokémon (FLDEFF_FIELD_MOVE_SHOW_MON, its cry too)
            u16 slot = BwFlex(Read16());
            if (sVm.immediate || slot >= PARTY_SIZE || GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_SPECIES) == SPECIES_NONE)
                break;
            gFieldEffectArguments[0] = slot;
            FieldEffectStart(FLDEFF_FIELD_MOVE_SHOW_MON_INIT);
            sVm.wait = BW_WAIT_CUTIN;
            break;
        }
        case 0x1A1: // PlayAlderFlyEffect(actor) (Black 0x021c81b4 -> 0x021c30b8, effect 17): Alder flies off; the
        {           // effect deletes the actor (0x021c1f26: 0x0216de94 -> 0x0216cf2c). unverified: the flight itself
            u16 a = BwFlex(Read16());   // (a 3D model, its length) - not shown here
            SetActorVisible(a, FALSE);
            DropCompanion(a);
            break;
        }

        // --- apps and online services Black opens (ours has none of these screens)
        case 0x151: // CallPokedexDiploma(mode, v) (Black 0x0215cb08): mode 0 / 1 app 0xDD / 0xDE (the Unova /
            BwFlex(Read16());  // National Pokédex diploma) with v, 2 app 0xE0 (the Battle Subway's map); no
            BwFlex(Read16());  // result. Not shown here
            break;
        case 0x152: break;   // CallGeonet (Black 0x021b4f68): the Geonet app (0xDB), no result. Not shown here
        case 0x19C: // (i) (Black 0x021d1b2c): the bottom screen's mode 0x021dd608[i] (event 0x021d1aed) and script
            BwFlex(Read16());   // status bit 8; ours has no bottom screen
            break;
        case 0x19D: break;   // (Black 0x021d1b8c): the bottom screen back to mode 0, status bit 8 cleared

        // --- an actor's 3D model animation (Route 7's storm Pokémon zone 337, the Abundant Shrine zone 376)
        case 0x15B: // (actor) (Black 0x021d1a04 -> 0x021d182c): a model (0x021dd5f0) on the actor, kept by the script
            BwFlex(Read16());
            break;
        case 0x15D: // NetConnectWiFiClub(anim) (Black 0x021d1a74 -> 0x021d1894): the model plays anim (arc 203)
            BwFlex(Read16());   // and the actor gets flag 0x8000 (0x0216d568)
            break;
        case 0x15E: break;   // NetConnectGTS (Black 0x021d1ab0, event 0x021d1a9d): until the animation ends
        case 0x15C: break;   // (Black 0x021d1a54 -> 0x021d1884): the model deleted
        // unverified: the models and their length - not shown here; the scripts wait for their own SE

        // --- the Entralink (zone 279), alone: Black's link work is idle (0x0200fb24 = 0, no comm work)
        case 0x16F: break;   // (Black 0x0217cf68 -> 0x0217bf84): the Entralink's graphics (0x02182b54), not drawn here
        case 0x171: break;   // (Black 0x0217cf88): its forest (0x0217bc94(fm, 1)) and 0x0217c194's three OBJ 15 actors
                             // at (3, 29), (11, 29), (19, 29). unverified: what they are - not placed here
        case 0x170: // (-> v) (Black 0x0217fae0): the world you're in (+0x1CD) against your own (+0x1CB): the same
            BwVarSet(Read16(), 0);   // -> 0 (else (in - own) mod 3); alone it's always yours
            break;
        case 0x173: // (-> v) (Black 0x0217f648, event 0x0217f6a1): alone (no comm work) "Checked your Entree."
        {           // (a/0/0/2 file 45 #73), a key (A, B, D-pad), then v = 1
            u16 dest = Read16();
            BwVarSet(dest, 1);
            if (sVm.immediate)
                break;
            ShowMessage(sBwEntreeChecked);
            sBwEntreePhase = 0;
            sVm.wait = BW_WAIT_ENTREE;
            break;
        }
        case 0x172: break;   // (Black 0x0215c95c): the Entree app (0x47); its script runs only when 0x173 isn't 1
        case 0x174: BwVarSet(Read16(), 0); break;   // (Black 0x0217fb2c): save block 53 byte +0x1A0 != 48 -> 1.
            // unverified: that block isn't kept here (0); scripts reach it only after a link mission (0x176 = 1)
        case 0x177: break;   // (Black 0x0217f914, event 0x0217f95d): no comm work -> straight to its end

        // --- the Battle Subway's work (owner of 0x15A: these three only allocate / drop / free it)
        // 0x157 (Black 0x021ca57c -> 0x021c9924): gamedata's subway work pointer set to NULL (not freed)
        // 0x158 (mode, v) (Black 0x021ca544 -> 0x021c9934): a new 0x7EC work registered (0x02012ee4);
        //   mode 0: play mode v (+9), +8 = 0x021ca270(v), +30..33 = 0xFF, +50..77 = 0xFFFF, save block 57 reset
        //   (0x0200d85c, 0x0200da14), block 58's streak for v if set (0x0200db44 / 0x0200dac4 -> 0x021ca238),
        //   block 57 field 0 = v (0x0200d914); mode != 0: everything from block 57 (0x0200d884 fields 0, 10, 5, 8,
        //   9, 6, 7) and, for play modes 2 / 7, the partner (0x021cbf38)
        // 0x159 (Black 0x021ca598 -> 0x021c9b24): the work's +0x7C8 / +0x7CC freed, the work freed, pointer NULL

        case 0x157: // (Black 0x021ca57c -> 0x021c9924): gamedata's subway work pointer to NULL (not freed)
            sBwSubwayOn = FALSE;
            break;
        case 0x158: // (READ16 mode, VALUE v) (Black 0x021ca544 -> 0x021c9934): a new work. Mode 0: play mode v,
        {           // its members (0x021ca270), slots 0xFF, trainers 0xFFFF; block 57 cleared (0x0200d85c,
            u16 mode = Read16(), v = BwFlex(Read16());   // 0x0200da14), its field 0 = v; the streak from
            memset(&sBwSubway, 0, sizeof(sBwSubway));    // block 58 if its count for v is set. Others:
            memset(sBwSubway.slot, 0xFF, sizeof(sBwSubway.slot));      // from block 57 (fields 0, 10, 5,
            memset(sBwSubway.trainer, 0xFF, sizeof(sBwSubway.trainer)); // 8, 9, 6, 7). unverified: block
            if (mode == 0)                                // 57's other fields and the Multi partner (0x021cbf38)
            {                                             // aren't kept here
                sBwSubway.mode = v;
                memset(&sBwSubwayPlay, 0, sizeof(sBwSubwayPlay));
                sBwSubwayPlay.flags = (v & 15) << 2;
                if (v < 9 && sBwSubwayRec.count[v])
                    sBwSubway.streak = sBwSubwayRec.streak[v];
            }
            else
            {
                sBwSubway.mode = BW_SUB_MODE();
            }
            sBwSubway.type = BwSubwayMembers(sBwSubway.mode);
            sBwSubwayOn = TRUE;
            break;
        }
        case 0x159: // (Black 0x021ca598 -> 0x021c9b24): the work freed, the pointer NULL
            sBwSubwayOn = FALSE;
            break;
        case 0x15A: // (READ16 sub, VALUE a, VALUE b, VARREF dest) (Black 0x021ca5c4): the Battle Subway's tool.
        {           // Sub-ids >= 300 need the work; without it Black returns at once, nothing written
            u16 sub = Read16(), a = BwFlex(Read16()), b = BwFlex(Read16()), dest = Read16();
            s32 r = -1;                 // what goes to dest (-1: nothing)
            if (!sBwSubwayOn && sub >= 300)
                break;
            switch (sub)
            {
            case SUBWAY_SUB(0x00):  // 0x021cbcc4: the platform's train from its zone (67-73); elsewhere 0
            {
                static const u8 sLine[7] = {0, 5, 1, 6, 2, 7, 4};
                u16 z = sVm.zone;
                r = (z >= 67 && z <= 73) ? sLine[z - 67] : 0;
                break;
            }
            case SUBWAY_SUB(0x01):  // ARM 0x02087bcc(0): the reset after "save and interrupt your challenge" (to the title)
                if (!sVm.immediate)
                    DoSoftReset();
                break;
            case SUBWAY_SUB(0x03): r = (sBwSubwayPlay.flags >> 1) & 1; break;    // block 57 bit 1 (0x0200d87c)
            case SUBWAY_SUB(0x04):  // the special location (gamedata +0x168, 0x0201289c) = here, facing; flag 0x966 set.
            case SUBWAY_SUB(0x2D):  // 0x2D: the platform of the play mode (0x021dadac zone, 0x021dae50 its spot); flag 0x966
                // unverified: our continue doesn't use Black's special location; only the flag is kept
                if (BwFlagId(0x966))
                    FlagSet(BwFlagId(0x966));
                break;
            case SUBWAY_SUB(0x05):
                if (BwFlagId(0x966))
                    FlagClear(BwFlagId(0x966));
                break;
            case SUBWAY_SUB(0x06): r = a < 9 ? min(sBwSubwayRec.streak[a], 9999) : 0; break;   // block 58 streak[a] (0x0200dac4)
            case SUBWAY_SUB(0x07):  // 0x021c9d30: the play mode; its won count and block 58's count for it cleared
                r = BW_SUB_MODE();
                sBwSubwayPlay.won = 0;
                if (r < 9)
                    sBwSubwayRec.count[r] = 0;
                break;
            case SUBWAY_SUB(0x08): r = sBwSubwayPlay.won + 1; break;              // the next battle (block 57 field 1 + 1)
            case SUBWAY_SUB(0x0B): r = sBwSubwayPlay.won + 1; break;              // the same through the work's block 57 pointer
            case SUBWAY_SUB(0x0C): r = gSaveBlock2Ptr->playerGender == MALE ? 1 : 4; break;   // the player's OBJ (0x021d890c [gender][0])
            case SUBWAY_SUB(0x1F): r = gSaveBlock2Ptr->playerGender == MALE ? 4 : 1; break;   // the other gender's (0x021a31a4)
            case SUBWAY_SUB(0x0D):  // actor a's flag 4 set (b == 1) or cleared (0x0216dac8). unverified: what flag 4 does
            case SUBWAY_SUB(0x17):  // actor a's height set to b, flag 0x200 set (0x0216e014, 0x0216db4c): ours has no heights
            case SUBWAY_SUB(0x18):  // actor a's flag 0x200 cleared
            case SUBWAY_SUB(0x23):  // actor a: 0x0216d5e0(b)
            case SUBWAY_SUB(0x24):  // actor a: 0x0216daf8
            case SUBWAY_SUB(0x12):  // the zone overlay's platform models (0x021f37c0): not drawn here
            case SUBWAY_SUB(0x13):  // the trains' doors (0x021f380c -> 0x021d024c / 0x021d028c): not drawn here
            case SUBWAY_SUB(0x14):
                break;
            case SUBWAY_SUB(0x0E):  // the train beaten (block 58 bit 0x021dad36[mode]: 4 5 6 6 - 7 8 9 9; Wi-Fi: 1)
            case SUBWAY_SUB(0x0F):  // set it
            {
                static const u8 sBeatBit[9] = {4, 5, 6, 6, 11, 7, 8, 9, 9};
                u8 bit = a < 9 ? sBeatBit[a] : 11;
                if (sub == 0x0E)
                    r = bit == 11 ? 1 : BwSubwayBit(bit, 0);
                else if (bit != 11)
                    BwSubwayBit(bit, 1);
                break;
            }
            case SUBWAY_SUB(0x10): r = BwSubwayBit(10, 0); break;
            case SUBWAY_SUB(0x11): BwSubwayBit(10, 1); break;
            case SUBWAY_SUB(0x15): r = BW_SUB_MODE(); break;                     // block 57 field 0
            case SUBWAY_SUB(0x16): r = (a == 2 || a == 3 || a == 7 || a == 8); break;   // a Multi mode
            case SUBWAY_SUB(0x19): r = ActorObject(a) != NULL; break;            // actor a is there
            case SUBWAY_SUB(0x1A):  // actor a's OBJ code (0x0216d63c(actor, 1)), 0 without it
            {
                struct ObjectEvent *o = ActorObject(a);
                r = 0;
                if (o)
                {
                    u32 i;
                    for (i = 0; i < ARRAY_COUNT(sBwObjGfx); i++)
                        if (sBwObjGfx[i][1] == o->graphicsId)
                        {
                            r = sBwObjGfx[i][0];
                            break;
                        }
                }
                break;
            }
            case SUBWAY_SUB(0x1B): r = max(sBwSubwayRec.rank, 1); break;         // the Wi-Fi rank (block 58 +3), at least 1
            case SUBWAY_SUB(0x1C):  // 0x021ca164(3): rank up unless 10 (+3 += 1, bit 0 cleared) -> 1
                BwSubwayBit(0, 2);
                if (sBwSubwayRec.rank == 10)
                    r = 0;
                else
                {
                    sBwSubwayRec.rank++;
                    r = 1;
                }
                break;
            case SUBWAY_SUB(0x1D): r = 0; break;   // 0x021ca164(4): rank down after enough losses (+2 count, table 0x021dacd0):
                                       // unverified - the loss counter isn't kept here: 0, no change
            case SUBWAY_SUB(0x1E): r = a < 9 && sBwSubwayRec.count[a] ? sBwSubwayRec.count[a] - 1 : 0; break;   // 0x0200db80
            case SUBWAY_SUB(0x22): r = 0; break;   // a Battle Box with Pokémon in it (save block 49, 0x0200bba8): ours has none
            case SUBWAY_SUB(0x26): r = a < 9 && sBwSubwayRec.count[a] != 0; break;   // 0x0200db44
            case SUBWAY_SUB(0x2B): r = 0; break;   // block 59's records in use (of 30, 0x0200df94): none downloaded here
            case SUBWAY_SUB(0x64): BwSubwayBit(1, a ? 1 : 2); break;             // block 58 bit 1: a challenge saved half-way
            case SUBWAY_SUB(0x65): r = BwSubwayBit(1, 0); break;
            case SUBWAY_SUB(0x6B): case SUBWAY_SUB(0x70): case SUBWAY_SUB(0x71): r = 0; break;           // block 59 bytes +254 / +259 / +258: none here
            case SUBWAY_SUB(0x6C):  // block 57 field 11 (bit 10) = a
                sBwSubwayPlay.flags = (sBwSubwayPlay.flags & ~0x400) | ((a & 1) << 10);
                break;
            case SUBWAY_SUB(0x6D): r = (sBwSubwayPlay.flags >> 10) & 1; break;
            case SUBWAY_SUB(0xC8): case SUBWAY_SUB(0xCB): r = 0; break;                      // (0x021cb638) always 0
            case SUBWAY_SUB(0xC9): case SUBWAY_SUB(0xCA): case SUBWAY_SUB(0x1F5): break;                 // nothing in Black's retail build

            // --- with the work
            case SUBWAY_SUB(0x136): r = sBwSubway.mode; break;                   // +9
            case SUBWAY_SUB(0x137): sBwSubway.bits = (sBwSubway.bits & ~6) | ((a & 3) << 1); break;
            case SUBWAY_SUB(0x138): r = (sBwSubway.bits >> 1) & 3; break;
            case SUBWAY_SUB(0x13A): sBwSubway.bits = (sBwSubway.bits & ~0xE0) | ((a & 7) << 5); break;
            case SUBWAY_SUB(0x146): r = (u32)(BW_SUB_MODE() - 5) <= 3; break;          // a Super train (modes 5-8)
            case SUBWAY_SUB(0x14A): sBwSubway.bits = (sBwSubway.bits & ~0x100) | ((a & 1) << 8); break;
            case SUBWAY_SUB(0x14B): r = (sBwSubway.bits >> 8) & 1; break;
            case SUBWAY_SUB(0x150): r = a < 4 ? sBwSubway.slot[a] : 0; break;    // +34: unverified - Black's u16 there is the
                                                                     // member's species (0x021c9f44), not kept
            case SUBWAY_SUB(0x151): sBwSubway.bits = (sBwSubway.bits & ~0x200) | ((a & 1) << 9); break;
            case SUBWAY_SUB(0x152): r = (sBwSubway.bits >> 9) & 1; break;
            case SUBWAY_SUB(0x155):  // 0x021cbc94: the play mode's battle regulation (a/0/... 20 singles, 21 doubles, 22 multi)
            {
                static const u8 sRule[9] = {20, 21, 22, 22, 20, 20, 21, 22, 22};
                u16 m = BW_SUB_MODE();
                r = m < 9 ? sRule[m] : 20;
                break;
            }
            case SUBWAY_SUB(0x158): r = ((sBwSubway.bits >> 10) & 3) == 1 ? 0 : 1; break;
            case SUBWAY_SUB(0x15D):  // block 57's won count and block 58's count for the mode cleared
                sBwSubwayPlay.won = 0;
                if (BW_SUB_MODE() < 9)
                    sBwSubwayRec.count[BW_SUB_MODE()] = 0;
                break;
            case SUBWAY_SUB(0x15F):  // the ride's next trainer (+50: index won, Multi modes won * 2 + a)
            {
                u16 m = BW_SUB_MODE(), i = sBwSubwayPlay.won;
                if (m == 2 || m == 3 || m == 7 || m == 8)
                    i = i * 2 + a;
                r = i < ARRAY_COUNT(sBwSubway.trainer) ? sBwSubway.trainer[i] : 0;
                break;
            }
            case SUBWAY_SUB(0x162): sBwSubway.bits = (sBwSubway.bits & ~0x1000) | ((a & 1) << 12); break;
            case SUBWAY_SUB(0x163): r = (sBwSubway.bits >> 12) & 1; break;
            case SUBWAY_SUB(0x164): r = (sBwSubwayPlay.flags >> 9) & 1; break;   // block 57 field 10
            case SUBWAY_SUB(0x165):  // a battle won: block 57 field 1 and the streak + 1 -> the streak (at most 9999)
                if (sBwSubwayPlay.won < 255)
                    sBwSubwayPlay.won++;
                if (sBwSubway.streak < 0xFFFF)
                    sBwSubway.streak++;
                r = min(sBwSubway.streak, 9999);
                break;
            case SUBWAY_SUB(0x166): r = min(sBwSubway.streak, 9999); break;
            case SUBWAY_SUB(0x167):  // a new streak: unless block 58 counts one for the mode, count = 1, won = 0, streak 0
            {
                u16 m = BW_SUB_MODE();
                if (m < 9 && !sBwSubwayRec.count[m])
                {
                    sBwSubwayRec.count[m] = 1;
                    sBwSubwayPlay.won = 0;
                    sBwSubway.streak = 0;
                }
                break;
            }
            case SUBWAY_SUB(0x19F): r = 0; break;   // a link running (0x0200fb24): none here
            case SUBWAY_SUB(0x1A0): r = 0; break;   // the link's partner state (+0x7CC): no link here
            default:
                // not done here: the subs that start the subway's battles, trainer draws, apps and
                // links (0x2C, 0x67-0x69, 0x6F, 0x12C-0x135, 0x139, 0x13C, 0x13F-0x145, 0x149, 0x14C-0x14F,
                // 0x154, 0x157, 0x159-0x15E, 0x160, 0x161, 0x190-0x19E): ours has no subway battles
                // (Black's subway trainer and Pokémon data aren't converted); nothing is written
                BW_TRACE("[bw] 15a sub %x not done", sub);
                break;
            }
            if (r >= 0)
                BwVarSet(dest, r);
            break;
        }
#endif
