// Black's script commands, part b (see bw_cmds_parts.inc): the gyms' gimmicks, Royal Unova, the field
// effects, the Entralink, apps Black opens, and the Battle Subway (0x157-0x159, 0x15A).

#ifdef BW_CMDS_ENUM
    BW_WAIT_GYM,          // a gym gimmick's animation (sVm.waitFrames), then maybe a script (sBwGym.next)

    BW_WAIT_GIMMICK,     // a zone gimmick's event (lifts, bridges, the dragon): sBwGim's steps

    BW_WAIT_CUTIN,       // 0x1A0: our field-move cut-in (FLDEFF_FIELD_MOVE_SHOW_MON) until it has gone
    BW_WAIT_ENTREE,      // 0x173: "Checked your Entree." printed, then a key, then the window closes
    BW_WAIT_G3D,         // a zone gimmick model's event (sBwG3dWait: an animation's end or frame, a move...)
    BW_WAIT_SUBWAY_PARTY, // 0x15A sub 0x12C: the Battle Subway's members chosen (Emerald's frontier choice)
    BW_WAIT_SUBWAY_TALK,  // 0x15A sub 0x135: the subway trainer's line, then its battle
    BW_WAIT_ACTOR_PATH,  // 0x15E: until the actor's flight path has played (BwActorPathStep)
    BW_WAIT_LIFT_RIDE,   // 0x1BB: until the League lift's ride has played (BwLiftRideStep)
#endif

#ifdef BW_CMDS_HELPERS
static EWRAM_DATA u8 sBwFlyPhase = 0;         // 0x1A1: Alder's flight, before / after he goes

// Black's gimmick work, per gym (in Black one union; kept apart here). unverified: our copy is
// not saved, Black's is (Castelia's doors are the only part no init command rebuilds from vars).
static EWRAM_DATA struct {
    u8 striatonCurtain[3];   // ov42 work +0..2: curtain i open (186 sets, 188 opens)
    u8 nacreneOn;            // ov40 work +0 (u32) and +4: the bookshelf has moved (182, 185)
    u8 nimbasaSwitch[4];     // ov39 work +16..19: track switch n's position (180 flips it)
    u8 nimbasaPass[2];       // ov39 work +20 / +22 (u16): 17F / 181
    u8 casteliaDoor[8];      // ov38 work +0 (u32 each): door n opened (18C)
    u8 casteliaSwitch[10];   // ov38 work +32: switch n pressed (18D)
    u8 casteliaWall[7];      // ov38 work +72: wall w gone (18D; wall 6, the entrance's, 18F)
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
    song = id ? BwEngineSong(id) : 0;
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
#include "data/b2_gimmicks.h"   // Black 2's sets: keyed BW_GIM_SETS + n here, the page gets n (its own sets.json)
#define B2_GIM(x) (BW_GIM_SETS + B2_GIM_##x)
#if B2_GIM_MAX_ANIMS != BW_GIM_MAX_ANIMS
#error "the games' gimmick sets differ in animations per object"
#endif
#if B2_GIM_MAX_OBJS > BW_GIM_MAX_OBJS
#define BW_G3D_MAX_OBJS B2_GIM_MAX_OBJS
#else
#define BW_G3D_MAX_OBJS BW_GIM_MAX_OBJS
#endif

static u16 BwGimFrames(u32 key, u32 obj, u32 anim)   // a set's animation's frame count (0: none)
{
    if (key > BW_GIM_SETS)
        return sB2GimFrames[key - BW_GIM_SETS][obj][anim];
    return sBwGimFrames[key][obj][anim];
}

struct BwG3dObj
{
    s32 hidden;
    s32 pos[3];
    s32 yaw;                              // 0x10000 a turn (only Mistralton's cannons are turned)
    s32 anim[BW_GIM_MAX_ANIMS][2];        // valid, frame (fx32)
};
static EWRAM_DATA struct
{
    u32 set, objs, maxAnims;              // the layout platform/web/pokeworld.js reads
    struct BwG3dObj o[BW_G3D_MAX_OBJS];
} sBwG3d = {0};
static EWRAM_DATA u32 sBwG3dKey = 0;     // the set's key (Black 2's: BW_GIM_SETS + its id); sBwG3d.set is the page's id
static EWRAM_DATA bool8 sBwAbyssalOn = FALSE;   // 0x135 has run (BwAbyssalScenery)
static void BwAbyssalScenery(void);
static void B2SkylaWindStop(void);
// the Battle Subway platform's train (0x15A subs 0x12-0x14, overlay 21 0x021d0218): kept here so the
// zone's load script, which runs before the setup, still has it shown (BwSubwayTrainShow)
static EWRAM_DATA struct { bool8 on, hidden; u8 obj, pos, anim; } sBwSubwayTrain = {0};
static void BwSubwayTrainShow(void);
static EWRAM_DATA struct { u8 stop, loop, result; s32 speed; } sBwG3dAnm[BW_G3D_MAX_OBJS][BW_GIM_MAX_ANIMS] = {0};   // speed: frames a tick (fx32)
static EWRAM_DATA u16 sBwG3dZone = 0;    // zone + 1 the models are set up for (0: set them up again)
static EWRAM_DATA u32 sBwG3dTickFrame = 0;   // the frame of the last field tick (vblank counter + 1)

static bool32 BwG3dHas(u32 obj, u32 anim)
{
    return sBwG3dKey && obj < sBwG3d.objs && anim < BW_GIM_MAX_ANIMS && BwGimFrames(sBwG3dKey, obj, anim);
}

static void BwG3dShow(u32 obj, bool32 shown)          // 0x021be4b4(cnt, 0, obj, !shown)
{
    if (sBwG3dKey && obj < sBwG3d.objs)
        sBwG3d.o[obj].hidden = !shown;
}

static void BwG3dSetPos(u32 obj, const s32 *pos)      // *0x021be480(cnt, 0, obj) = pos
{
    if (sBwG3dKey && obj < sBwG3d.objs)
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
    return BwG3dHas(obj, anim) ? ((s32)BwGimFrames(sBwG3dKey, obj, anim) << 12) - 0x1000 : 0;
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
    if (sBwG3dKey == B2_GIM(SKYLA) && set != sBwG3dKey)
        B2SkylaWindStop();
    sBwG3dKey = 0;
    if (set != BW_GIM_ABYSSAL)
        sBwAbyssalOn = FALSE;
    if (set != BW_GIM_SUBWAY)
        sBwSubwayTrain.on = sBwSubwayTrain.hidden = FALSE;
    if (set == 0 || set > BW_GIM_SETS + B2_GIM_SETS)
        return;
    sBwG3dKey = set;
    sBwG3d.set = set > BW_GIM_SETS ? set - BW_GIM_SETS : set;
    sBwG3d.objs = set > BW_GIM_SETS ? sB2GimObjCount[set - BW_GIM_SETS] : sBwGimObjCount[set];
    sBwG3d.maxAnims = BW_GIM_MAX_ANIMS;
    for (i = 0; i < BW_G3D_MAX_OBJS; i++)
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
            sBwG3dAnm[i][j].loop = 1, sBwG3dAnm[i][j].speed = 0x1000;
}

static void BwG3dSpeed(u32 obj, u32 anim, s32 speed)       // Black 2's 0x021b84e4
{
    if (BwG3dHas(obj, anim))
        sBwG3dAnm[obj][anim].speed = speed;
}

static void BwG3dTick(void)         // 0x021be580
{
    u32 i, j;
    for (i = 0; i < sBwG3d.objs; i++)
    {
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
        {
            s32 n = (s32)BwGimFrames(sBwG3dKey, i, j) << 12, *f = &sBwG3d.o[i].anim[j][1], step = sBwG3dAnm[i][j].speed;
            if (!n || !sBwG3d.o[i].anim[j][0] || sBwG3dAnm[i][j].stop)
                continue;
            if (sBwG3dAnm[i][j].loop && sBwG3dKey > BW_GIM_SETS)   // Black 2's 0x02049a64: past the end it
            {                                                     // starts again at 0, and that tick it ended
                *f += step;
                sBwG3dAnm[i][j].result = *f < n && *f >= 0;
                if (*f >= n)
                    *f = 0;
                else if (*f < 0)                // running backwards (Driftveil's belts)
                    *f = n - 0x1000;
            }
            else if (sBwG3dAnm[i][j].loop)           // 0x02047910
            {
                *f += step;
                while (*f >= n)
                    *f -= n;
                sBwG3dAnm[i][j].result = 1;
            }
            else if (*f + step < n)                  // 0x020478b8
            {
                *f += step;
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
    BW_G3D_LIFT,         // Driftveil's lifts and elevators (sBwLift)
    BW_G3D_ELESA,        // Black 2's 0x25D: until Elesa's runway has lit up (sB2Elesa.runStep)
    BW_G3D_DRAGON,       // Black 2's 0x2A5 / 0x2A7: Opelucid's dragon moves or roars (sB2Dr)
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
    {241, BW_GIM_ABYSSAL}, {242, BW_GIM_ABYSSAL}, {243, BW_GIM_ABYSSAL}, {244, BW_GIM_ABYSSAL},
    {76, BW_GIM_SUBWAY}, {137, BW_GIM_LEAGUE}, {138, BW_GIM_LEAGUE_TOP}, {108, BW_GIM_MISTRALTON},
};

// Black 2's (its zone -> gimmick id table, a/1/0/2: Nimbasa Gym's zone 63 has id 2, whose overlay is 92 -
// its models are Elesa's runway). Only the sets whose code is here are listed: the other gyms' models
// are converted (graphics/unova2/gimmicks) but not placed or driven yet.
static const u16 sB2G3dZones[][2] =
{
    {63, B2_GIM(ELESA)},
    {29, B2_GIM(BURGH)},
    {108, B2_GIM(SKYLA)},
    {98, B2_GIM(CLAY_ENTRANCE)},
    {97, B2_GIM(CLAY)},
    {121, B2_GIM(DRAYDEN)},
    {473, B2_GIM(MARLON)},
    {488, B2_GIM(BURGH)},
    {455, B2_GIM(ROXIE)},
    {502, B2_GIM(ROXIE)},
    {193, B2_GIM(STADIUM)},
};

// --- Black 2: Virbank Gym, Roxie's stage (overlay 100; a/2/6/4). Three speakers, shown in the gym
// (zone 502; the overlay loads in zone 455 too, hidden there), throbbing until 0x291 stops one.
static const s32 sB2RoxieSpeaker[3][3] = {{118784, 0, 319488}, {995328, 0, 319488}, {929792, 73728, 102400}};

static void B2RoxieStop(u32 n)               // 0x021eed10: both clips off, stopped, not looping
{
    u32 a;
    for (a = 0; a < 2; a++)
    {
        BwG3dValid(n, a, FALSE);
        BwG3dStop(n, a, TRUE);
        BwG3dLoop(n, a, FALSE);
    }
}

static void B2RoxieInit(void)                // 0x021eec80 -> 0x021eed80, 0x021eee4c
{
    u32 n, a;
    for (n = 0; n < 3; n++)
    {
        BwG3dSetPos(n, sB2RoxieSpeaker[n]);
        BwG3dShow(n, BwScript_CurrentZone() == 502);
        for (a = 0; a < 2; a++)
            BwG3dPlay(n, a, FALSE, 0);
    }
    if (BwVarGet(0x4002) == 1)               // the show is over: all three still
        for (n = 0; n < 3; n++)
            B2RoxieStop(n);
}

// --- Black 2: Nimbasa Gym, Elesa's runway (overlay 92; its models a/1/0/8, B2_GIM_ELESA). Objects: 0-3
// the spotlights (0x021effc8), 4-6 the stage lights, 7-9 the displays (Elesa, the boy, the girl), 10-15
// the cameras' flashes, 16-18 the window lights, 19-20 the fans (the crowd), 21 a light it never shows.
// The scripts drive it with Black 2's own commands 0x25B-0x25F (B2GimmickOp). Not done: the fog that
// darkens the runway ahead (0x021ef470: DS fog by the player's z), the field lights' sets
// (0x020324f8 / 0x02032540), the lights' alpha fade-in (0x021ef7f4: ours just plays them), the cameras'
// flashes in the crowd (0x021efaa8: their sound is played, B2ElesaTick) and 0x25F 7/8's master brightness.
static const u8 sB2ElesaLight[7] = {4, 5, 6, 16, 17, 18, 21};      // 0x021f00a8: the lights' objects
static const s32 sB2ElesaFar[3] = {0x100000, 0, 0x300000};         // the tables' two places (fx32)
static const s32 sB2ElesaNear[3] = {0x100000, 0, 0x100000};
static EWRAM_DATA u8 sB2ElesaProgress = 0;   // the gym's save work (0x021eeef8, u16): the last 0x25D. unverified:
                                             // ours lives until the game is reloaded, Black 2's is saved
static EWRAM_DATA struct
{
    u16 spot[4];          // spotlight n's actor + 1 (0: off; 0x021ef6dc's records)
    u8 runKind, runStep;  // 0x25D's task (0x021efeb8): its kind (0-2), step (0: none running)
    u16 runTimer;
    u8 cheer, flashTimer; // the crowd's cheering (B2ElesaFans' mode) and the next camera flash's wait
} sB2Elesa = {0};

static void B2ElesaLightStatic(u32 i)        // 0x021ef7c4 -> 0x021ef3d8: shown, at its animations' ends
{
    u32 o = sB2ElesaLight[i], a;
    BwG3dShow(o, TRUE);
    for (a = 0; a < BW_GIM_MAX_ANIMS; a++)
        if (BwG3dHas(o, a))
            BwG3dPlay(o, a, TRUE, BwG3dLastFrame(o, a));
}

static void B2ElesaLightPlay(u32 i)          // 0x021ef7dc -> 0x021ef29c: shown, its animations from the start
{
    u32 o = sB2ElesaLight[i], a;
    BwG3dShow(o, TRUE);
    for (a = 0; a < BW_GIM_MAX_ANIMS; a++)
        if (BwG3dHas(o, a))
            BwG3dPlay(o, a, FALSE, 0);
}

static void B2ElesaDisplay(u32 k)            // 0x021ef928: display k alone, playing
{
    u32 i, a;
    for (i = 0; i < 3; i++)
        BwG3dShow(7 + i, FALSE);
    BwG3dShow(7 + k, TRUE);
    for (a = 0; a < BW_GIM_MAX_ANIMS; a++)
        if (BwG3dHas(7 + k, a))
            BwG3dPlay(7 + k, a, FALSE, 0);
}

static void B2ElesaFans(u32 mode)            // 0x021efa5c: the crowd's clip (0 idle, 1 cheering, 2 wild)
{
    u32 i, a;
    for (i = 19; i <= 20; i++)
    {
        for (a = 0; a < 3; a++)
            BwG3dValid(i, a, FALSE);
        BwG3dPlay(i, mode, FALSE, 0);
    }
    if (mode == 1)
        PlayBwSE(0x80E, 0);
    else if (mode == 2)
        PlayBwSE(0x811, 0);
    sB2Elesa.cheer = mode;
    sB2Elesa.flashTimer = 0;
}

static void B2ElesaRestore(u32 p)            // 0x021eef10: the runway lit as far as the progress says
{
    u32 i;
    if (p == 0 || p > 4)
        return;
    for (i = 0; i < 3 && i < p; i++)        // the stage lights of the parts done, the window lights
        B2ElesaLightStatic(i);
    for (i = 3; i < 5 && i - 3 < p; i++)
        B2ElesaLightPlay(i);
    if (p == 3)
        B2ElesaDisplay(0);
    if (p == 4)
    {
        B2ElesaLightPlay(5);
        B2ElesaDisplay(gSaveBlock2Ptr->playerGender == MALE ? 1 : 2);   // 0x021eee64(1): the player
    }
}

static void B2ElesaInit(void)
{
    u32 i, a;
    memset(&sB2Elesa, 0, sizeof(sB2Elesa));
    for (i = 0; i < 22; i++)                                   // 0x021ef08c: all hidden
        BwG3dShow(i, FALSE);
    for (i = 0; i < 7; i++)                                     // 0x021ef738: the lights placed; the stage
    {                                                           // lights play once, the others loop
        BwG3dSetPos(sB2ElesaLight[i], i == 0 ? sB2ElesaFar : sB2ElesaNear);
        for (a = 0; a < BW_GIM_MAX_ANIMS; a++)
            BwG3dLoop(sB2ElesaLight[i], a, i >= 3);
    }
    for (i = 7; i < 10; i++)                                    // 0x021ef8c0: the displays; Elesa's shown,
        BwG3dSetPos(i, sB2ElesaNear);                           // still
    BwG3dShow(7, TRUE);
    BwG3dSetPos(19, sB2ElesaFar);                               // 0x021ef954: the fans, idle
    BwG3dSetPos(20, sB2ElesaNear);
    BwG3dShow(19, TRUE);
    BwG3dShow(20, TRUE);
    for (i = 19; i <= 20; i++)
    {
        for (a = 0; a < 3; a++)
            BwG3dValid(i, a, FALSE);
        BwG3dPlay(i, 0, FALSE, 0);
    }
    B2ElesaRestore(sB2ElesaProgress);
}

static void B2ElesaTick(void)
{
    u32 n;
    s32 pos[3];
    for (n = 0; n < 4; n++)                                     // 0x021ef6f0: on its actor
        if (sB2Elesa.spot[n] && BwG3dActorPos(sB2Elesa.spot[n] - 1, pos))
            BwG3dSetPos(n, pos);
    // the cheering crowd's cameras (0x021efc3c / 0x021efcb8 states 1-2): a flash every 5-8 ticks (4-7 when
    // wild), 0x021efaa8 -> 0x021efd5c's SE 0x80F. Not done: the flashes themselves (objects 10-15, 1-3 at
    // random places in front of Black 2's camera, 0x021efafe-0x021efbde)
    if (sB2Elesa.cheer && sB2Elesa.flashTimer-- == 0)
    {
        PlayBwSE(0x80F, 0);
        sB2Elesa.flashTimer = 2 * ((Random() % 4) + (sB2Elesa.cheer == 1 ? 5 : 4)) - 1;
    }
    switch (sB2Elesa.runStep)                                  // 0x021efeb8
    {
    case 1:     // a window light fades in (kinds 0, 1), the fog moves on (60 ticks)
        if (sB2Elesa.runKind < 2)
            B2ElesaLightPlay(3 + sB2Elesa.runKind);
        sB2Elesa.runTimer = 60;
        sB2Elesa.runStep++;
        break;
    case 2:
        if (--sB2Elesa.runTimer == 0)
            sB2Elesa.runStep++;
        break;
    case 3:     // the part's stage light
        B2ElesaLightPlay(sB2Elesa.runKind);
        sB2Elesa.runStep = 0;
        break;
    }
}

// Black 2's own commands for its gyms' gimmicks (bw_script.c's B2OwnOp); FALSE: not one of them
static void B2BurghVacuum(void);

static void B2ClayLiftHold(u32 obj);
static void B2ClayLiftRide(u16 n);
static void B2ClayGymHold(void);
static void B2ClayLookout(u16 k, u16 down);
static void B2ClayElevator(u16 n);
static void B2DraydenArrowsSet(void);
static void B2DraydenRide(u16 way);
static void B2DraydenRoar(u16 n);
static void B2MarlonSplash(u32 obj);
static bool32 B2GimmickOp(u16 op)
{
    bool32 elesa = sBwG3dKey == B2_GIM(ELESA);
    switch (op)
    {
    case 0x25B: // () 0x021aad44 -> ov92 0x021eeed4: the runway lit as the progress says (Nimbasa's enter script)
        if (elesa)
            B2ElesaRestore(sB2ElesaProgress);
        return TRUE;
    case 0x25C: // (on, spotlight, actor) 0x021aad58 -> 0x021eee1c: a spotlight on an actor, or off
    {
        u16 on = BwFlex(Read16()), n = BwFlex(Read16()), actor = BwFlex(Read16());
        if (!elesa || n >= 4)
            return TRUE;
        if (on && !sB2Elesa.spot[n])                            // 0x021ef68c: unless it's on already
        {
            PlayBwSE(0x810, 0);
            sB2Elesa.spot[n] = actor + 1;
            BwG3dShow(n, TRUE);
        }
        else if (!on)                                           // 0x021ef6b4 -> 0x021ef720
        {
            sB2Elesa.spot[n] = 0;
            BwG3dShow(n, FALSE);
        }
        return TRUE;
    }
    case 0x25D: // (n) 0x021aad90 -> 0x021eed9c: the progress = n; 1-3 light that part of the runway (waits)
    {
        u16 n = BwFlex(Read16());
        sB2ElesaProgress = n;
        if (elesa && n >= 1 && n <= 3)
        {
            sB2Elesa.runKind = n - 1;
            sB2Elesa.runStep = 1;
            BwG3dWaitFor(BW_G3D_ELESA, 0, 0, 0);
        }
        return TRUE;
    }
    case 0x268: // (cocoon) 0x021aae48 -> ov91 0x021eeedc: Castelia's cocoon n opens (its three clips run)
    {
        u32 n = Read8(), a;
        if (sBwG3dKey == B2_GIM(BURGH) && n < 2)
            for (a = 0; a < 3; a++)
                BwG3dStop(n, a, FALSE);
        return TRUE;
    }
    case 0x269: // () 0x021aae74 -> ov91 0x021ef3e4: the vacuum two tiles ahead of the player, SE 0x812
        if (sBwG3dKey == B2_GIM(BURGH))
            B2BurghVacuum();
        return TRUE;
    case 0x291: // (speaker) 0x021ab134 -> ov100 0x021eed10: Roxie's speaker stops
    {
        u16 n = BwFlex(Read16());
        if (sBwG3dKey == B2_GIM(ROXIE) && n < 3)
            B2RoxieStop(n);
        return TRUE;
    }
    case 0x187: // (n) 0x021aaf88 -> ov97 0x021eefe4: Driftveil Gym's entrance, arriving from below: the camera
    {           // lets go, lift n (1: the second, shown in the first's place) and the player at height -5;
        u16 n = BwFlex(Read16());       // with the second the actor at (7, 4) too (0x02167914). No wait
        B2ClayLiftHold(n == 1);
        return TRUE;
    }
    case 0x18E: // (n) 0x021aaf1c -> ov97 0x021eede4 (event 0x021eee81): a lift rides - n 0: the first up from
    {           // -5 to 0 (arriving), 1: the first down from 0 to -5 (leaving: the player stays down there,
                // the script warps), 2: the second up, with the actor at (7, 4). 1/8 tile a tick; arriving
                // its clip plays once at the top. Waits
        B2ClayLiftRide(BwFlex(Read16()));
        return TRUE;
    }
    case 0x186: // () 0x021aaf78 -> ov96 0x021eee04: Driftveil Gym, coming down from the entrance: the camera
                // lets go, the elevator (object 82) and the player at height 5. No wait
        B2ClayGymHold();
        return TRUE;
    case 0x18C: // (k, down) 0x021aae88 -> ov96 0x021eeddc (event 0x021ef599): lookout k's lift (objects 77-80)
    {           // takes the player up 5 tiles (down 0) or back down, 3/16 tile a tick; its clip runs up there
        u16 k = BwFlex(Read16());
        B2ClayLookout(k, BwFlex(Read16()));
        return TRUE;
    }
    case 0x2A2: // () 0x021ab178 -> ov101 0x021eee48: Marlon's splash where the player is (object 21, SE 0x8D7)
        if (sBwG3dKey == B2_GIM(MARLON))
            B2MarlonSplash(21);
        return TRUE;
    case 0x2A3: // () 0x021ab190 -> ov101 0x021eeee0: the spray after it (object 22)
        if (sBwG3dKey == B2_GIM(MARLON))
            B2MarlonSplash(22);
        return TRUE;
    case 0x2A4: // () 0x02157bb4 -> ov99 0x021eec98: Opelucid Gym's dragon made (ours: with the zone) - its
    case 0x2A8: // Opelucid Gym's ambient effect off / on (ov99 0x021efb70 / 0x021efb8c: a9 0x0203a1d0 /
                // 0x0203a15c(0x15, ...); the scripts stop it for the badge's fanfare). Not done
    case 0x2A9:
        return TRUE;
    case 0x2A6: // () 0x021ab104 -> ov99 0x021ef168: the dragon's arrows for its place (vars 0x4000-0x4003)
        if (sBwG3dKey == B2_GIM(DRAYDEN))
            B2DraydenArrowsSet();
        return TRUE;
    case 0x2A5: // (way) 0x021ab094 -> ov99 0x021ef144 (event 0x021ef259): the dragon carries the player
    {           // (and the trainers on its hands) the way of the arrow stepped on. Waits
        u16 w = BwFlex(Read16());
        if (sBwG3dKey == B2_GIM(DRAYDEN) && w < 4)
            B2DraydenRide(w);
        return TRUE;
    }
    case 0x2A7: // (n) 0x021ab0cc -> ov99 0x021ef210 (event 0x021efa7d): the dragon roars - the next level opens
    {           // (var 0x40CF + n to 2). Waits
        u16 n = BwFlex(Read16());
        if (sBwG3dKey == B2_GIM(DRAYDEN) && n < 3)
            B2DraydenRoar(n);
        return TRUE;
    }
    case 0x18D: // (n) 0x021aaec8 -> ov96 0x021eedf0 (event 0x021ef831): an elevator - n 0: the entrance's
                // (object 82) down from 5 to 0 (arriving), 1: it up again (leaving: the script warps), 2:
                // Clay's (object 81) up with him and the player. 1/8 tile a tick. Waits
        B2ClayElevator(BwFlex(Read16()));
        return TRUE;
    case 0x28E: // (actor) 0x021aafa8 -> ov94 0x021efa94: Mistralton's wind blows the actor back (south):
    {           // 10 tiles in 30 ticks, then one more (states 4-8); ours walks it fast, facing the fans
        struct ObjectEvent *o = ActorObject(BwFlex(Read16()));
        if (o)
        {
            u8 *moves = MoveListFor(o->localId);
            u32 n = 0, i;
            moves[n++] = MOVEMENT_ACTION_FACE_UP;
            moves[n++] = MOVEMENT_ACTION_LOCK_FACING_DIRECTION;
            for (i = 0; i < 11; i++)
                moves[n++] = MOVEMENT_ACTION_WALK_FAST_DOWN;
            moves[n++] = MOVEMENT_ACTION_UNLOCK_FACING_DIRECTION;
            moves[n] = MOVEMENT_ACTION_STEP_END;
            PlayBwSE(0x81E, SE_M_GUST);  // 0x021efb34: the rush, then the blast and the push (0x818)
            PlayBwSE(0x818, 0);
            ScriptMovement_StartObjectMovementScript(o->localId, o->mapNum, o->mapGroup, moves);
            sVm.wait = BW_WAIT_MOVEMENT;
        }
        return TRUE;
    }
    case 0x292: // (actor) 0x021ab158 -> ov100 0x021eed64: the actor's animation code 0x10 (0x02166fc8;
        BwFlex(Read16());   // not done: ours has no such animation)
        return TRUE;
    case 0x25F: // (k) 0x021aadc8: 0-2 the crowd's clip, 3 Elesa's display, 4 the player's, 5 / 6 the last
    {           // window light (fading in / at once), 7 / 8 the screen dimmed / back (not done)
        u16 k = BwFlex(Read16());
        if (!elesa)
            return TRUE;
        if (k <= 2)
            B2ElesaFans(k);
        else if (k == 3)
            B2ElesaDisplay(0);
        else if (k == 4)
            B2ElesaDisplay(gSaveBlock2Ptr->playerGender == MALE ? 1 : 2);
        else if (k == 5 || k == 6)
            B2ElesaLightPlay(5);
        return TRUE;
    }
    }
    return FALSE;
}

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

// overlay 39's ride tables: the stations (0x021f4c58: the tile you board from - the cart stops two
// tiles north of it), each station's cart (0x021f4c0c), per route (cart * 2 + its switch) the two
// frames its cart stops at (0x021f4d78, checked in this order) and the station there (0x021f4c28, -1:
// none), per cart the frame of its switch's branch (0x021f4be4)
static const u8 sBwNimbasaStation[9][2] = {{14, 39}, {22, 39}, {16, 27}, {16, 15}, {41, 40}, {49, 40}, {34, 8}, {22, 8}, {5, 39}};
static const u8 sBwNimbasaStationCart[9] = {0, 0, 0, 1, 1, 2, 2, 3, 3};
static const u16 sBwNimbasaStop[8][2] = {{0, 40}, {0, 65}, {0, 0}, {0, 124}, {0, 0}, {0, 126}, {0, 0}, {0, 138}};
static const s8 sBwNimbasaStopStation[8][2] = {{1, 0}, {1, 2}, {4, -1}, {4, 3}, {6, -1}, {6, 5}, {8, -1}, {8, 7}};
static const u8 sBwNimbasaBranch[4] = {13, 105, 93, 70};

// overlay 39's work (0x21f4 bytes, made with the gimmick, 0x021f36fc)
static EWRAM_DATA struct
{
    u8 route[4];          // +0x21ec: the route each cart runs (its clip - 1)
    s8 station[4];        // +0x21f0: the station a cart stands at (-1: running)
    bool8 pending[4];     // +0x21e8: a switch thrown after the branch: the cart changes route at frame 0
    u16 timer[4];         // +8: ticks a stopped cart still stands (it waits 90)
    u8 rideRoute;         // +4: the route of the cart the player is in (0xFF: none)
    s8 boarding;          // +7: the cart the player gets in or out of: its wait stands still (-1: none)
    bool8 riding;         // +0x21e4: the update puts the player at the cart's place
    // ours: the event (0x021f41a8 the ride, 0x021f4610 a trainer stops it), its state, its zone scripts
    u8 kind, state;
    bool8 script, endInScript;
    s32 pos[3];           // the rider's position (Black's world, fx32)
    s32 camX, camY;       // the 2D camera's tile while it follows the rider
} sBwNimbasa;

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
    if (sBwG3dKey == BW_GIM_DRIFTVEIL)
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

// overlay 46's model event 0x021f3de9: state 0: the object's first `n` clips stopped and unbound, then
// clip `clip` bound, running from frame 0 (no loop: 0x021f3838), SE `se`; state 1: when the clip has
// ended (0x021be6bc), SEStop and SE `seEnd` (0xFFFF: none). The clip stays at its last frame.
static EWRAM_DATA u16 sBwOpelucidSeEnd = 0;

static bool32 BwG3dOpelucidClipEnd(void)
{
    BwGimSE(BW_GIM_SE_STOP, 0);
    if (sBwOpelucidSeEnd != 0xFFFF)
        PlayBwSE(sBwOpelucidSeEnd, 0);
    return FALSE;
}

static void BwG3dOpelucidClip(u32 obj, u32 n, u32 clip, u16 se, u16 seEnd)
{
    u32 j;
    for (j = 0; j < n; j++)
    {
        BwG3dStop(obj, j, TRUE);
        BwG3dValid(obj, j, FALSE);
    }
    BwG3dPlay(obj, clip, FALSE, 0);
    PlayBwSE(se, 0);
    sBwOpelucidSeEnd = seEnd;
    BwG3dWaitFor(BW_G3D_ENDED, obj, clip, 0);
    sBwG3dWait.onEnd = BwG3dOpelucidClipEnd;
}

// 0x021f41c4 [old stance][new stance] - 5 (0x021f3be8): the dragon's clip between two stances (-1: none;
// a stance only changes between 0/1 and 2/3)
static const s8 sBwOpelucidStanceClip[4][4] = {{-1, -1, 2, 0}, {-1, -1, 6, 4}, {3, 7, -1, -1}, {1, 5, -1, -1}};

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

// 0x021f47d8: cart i leaves the route of switch position `old` for the other one, where it is on it
// (frame and stopped carried over)
static void BwNimbasaReroute(u32 old, u32 i)
{
    u32 from = 2 * i + 1 + old, to = 2 * i + 2 - old;
    s32 frame = BwG3dFrame(i, from);
    BwG3dValid(i, from, FALSE);
    BwG3dValid(i, to, TRUE);
    BwG3dSetFrame(i, to, frame);
    BwG3dStop(i, to, sBwG3dAnm[i][from].stop);
}

static bool32 BwG3dNimbasaSwitchEnd(void)       // overlay 39 0x021f3e70 state 1 -> 0x021f4740: the switch's
{                                               // new position; a cart not yet at its branch takes the
    u8 n = sBwG3dWait.arg, old = sBwGym.nimbasaSwitch[n] != 0;   // new route now, else at frame 0
    sBwGym.nimbasaSwitch[n] = !old;
    if (BwG3dFrame(n, sBwNimbasa.route[n] + 1) <= (s32)sBwNimbasaBranch[n] << 12)    // 0x021f4894
    {
        BwNimbasaReroute(old, n);
        sBwNimbasa.route[n] = 2 * n + !old;
    }
    else
    {
        sBwNimbasa.pending[n] = !sBwNimbasa.pending[n];
    }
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

static void BwLiftHeldModel(u32 obj);
static void BwNimbasaLoopStart(void);
static void BwNimbasaLoopStop(void);
static void BwNimbasaLoopVolume(u32 vol);

static void BwG3dGymInit(u32 set)
{
    u32 i, j;
    const u32 *w;
    switch (set)
    {
    case BW_GIM_NIMBASA:             // overlay 39 0x021f36fc (its update, the ride: BwNimbasaTick)
        for (i = 0; i < 12; i++)
            BwG3dSetPos(i, sBwNimbasaPos[i]);
        memset(&sBwNimbasa, 0, sizeof(sBwNimbasa));
        sBwNimbasa.rideRoute = 0xFF;
        sBwNimbasa.boarding = -1;
        BwNimbasaLoopStart();                   // 0x021f39d6: the rolling loop, volume 0
        BwNimbasaLoopVolume(0);
        for (i = 0; i < 4; i++)
        {
            u32 clip = sBwGym.nimbasaSwitch[i] ? 2 * i + 2 : 2 * i + 1, sw = sBwGym.nimbasaSwitch[i] != 0;
            BwG3dValid(i, clip, TRUE);          // the cart: its route's clip, running (looping), from its
            BwG3dValid(i, 0, TRUE);             // saved frame; its clip 0 (the safety bar) stopped
            BwG3dStop(i, 0, TRUE);
            BwG3dLoop(i, 0, FALSE);
            BwG3dSetFrame(i, clip, sBwNimbasaCart[i]);
            sBwNimbasa.route[i] = 2 * i + sw;
            sBwNimbasa.station[i] = -1;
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
            BwLiftHeldModel(7);
        }
        break;
    case BW_GIM_DRIFTVEIL_ENTRANCE:  // overlay 44 0x021f36c0: the elevator at (7.5, 0, 4.5) tiles (0x021f3a1c), its
    {                                // clips not looping, stopped; at rest (0x021f392c: clip 1 bound, frame 0)
        static const s32 sPos[3] = {0x78000, 0, 0x48000};
        BwG3dSetPos(0, sPos);
        for (j = 0; j < 2; j++)
        {
            BwG3dLoop(0, j, FALSE);
            BwG3dStop(0, j, TRUE);
        }
        BwG3dValid(0, 1, TRUE);
        BwG3dValid(0, 0, FALSE);
        BwG3dSetFrame(0, 1, 0);
        BwLiftHeldModel(0);
        break;
    }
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

static void B2ElesaInit(void);
static void B2ElesaTick(void);
static void B2RoxieInit(void);
static void B2BurghInit(void);
static void B2BurghTick(void);
static void B2SkylaInit(void);
static void B2SkylaTick(void);
static void B2ClayEntranceInit(void);
static void B2ClayInit(void);
static void B2DraydenInit(void);
static void B2MarlonInit(void);
static void BwMistraltonInit(void);

// --- Black 2: the World Tournament's stadium (zone 193; overlay 134, a/2/6/3): the big screen, the lights and the
// effects, run by the script commands 1052-1060. The same objects, textures and order; a one-shot is hidden once over.
// For now only the World Championships use it (src/pw_worlds.c); else the screen shows the tournament's emblem.
enum { STAD_VS, STAD_VS_NAMES, STAD_WIN, STAD_WIN_NAME, STAD_IDLE, STAD_CONFETTI, STAD_CONFETTI_LOOP, STAD_LIGHT_ON, STAD_LIGHT_OFF = 9,
       STAD_BURST_L = 11, STAD_BURST_R, STAD_BURST_MID, STAD_BURST_BIG, STAD_EFFECT, STAD_CHAMPION = 55, STAD_OBJS = 59 };
static EWRAM_DATA struct { u8 card; bool8 once[STAD_OBJS]; u32 ticked; } sB2Stadium = {0};     // card: the card coming up (STAD_VS / STAD_WIN), or STAD_IDLE

static void B2StadiumPlay(u32 obj, bool32 loop)
{
    u32 i;

    BwG3dShow(obj, TRUE);
    for (i = 0; i < BW_GIM_MAX_ANIMS; i++)
    {
        BwG3dLoop(obj, i, loop);
        BwG3dPlay(obj, i, FALSE, 0);
    }
    sB2Stadium.once[obj] = !loop;
}

static void B2StadiumHide(u32 obj)
{
    u32 i;

    BwG3dShow(obj, FALSE);
    for (i = 0; i < BW_GIM_MAX_ANIMS; i++)
        BwG3dValid(obj, i, FALSE);
    sB2Stadium.once[obj] = FALSE;
}

static void B2StadiumInit(void)
{
    static const s32 sPos[3][3] = {{0x170000, 0, 0x0A0000}, {0x100000, 0, 0x100000}, {0x300000, 0, 0x100000}};
    u32 i;

    memset(&sB2Stadium, 0, sizeof(sB2Stadium));
    sB2Stadium.card = STAD_IDLE;
    for (i = 0; i < STAD_OBJS; i++)
    {
        s32 pos[3] = {0x100000 + (i - STAD_EFFECT) % 2 * 0x200000, 0, 0x100000};

        BwG3dSetPos(i, i >= STAD_EFFECT ? pos : sPos[i <= STAD_IDLE ? 0 : i == STAD_LIGHT_ON + 1 || i == STAD_LIGHT_OFF + 1 ? 2 : 1]);
        B2StadiumHide(i);
    }
    B2StadiumPlay(STAD_IDLE, TRUE);
}

static bool32 B2StadiumOver(u32 obj)
{
    u32 i;

    for (i = 0; i < BW_GIM_MAX_ANIMS; i++)
        if (!BwG3dEnded(obj, i))
            return FALSE;
    return TRUE;
}

static void B2StadiumTick(void)
{
    u32 i;

    if (sB2Stadium.card == STAD_VS && gMain.vblankCounter1 - sB2Stadium.ticked > 60)      // back from the battle: the emblem again
        BwScript_Stadium(B2_STADIUM_IDLE, 0, 0);
    sB2Stadium.ticked = gMain.vblankCounter1;
    for (i = 0; i < STAD_OBJS; i++)
    {
        if (!sB2Stadium.once[i] || !B2StadiumOver(i))
            continue;
        if (i < STAD_IDLE)                  // a card has come up: the names on it
        {
            sB2Stadium.once[i] = FALSE;
            if (i == sB2Stadium.card)
            {
                BwG3dShow(STAD_IDLE, FALSE);
                BwG3dShow(i + 1, TRUE);
            }
            continue;
        }
        B2StadiumHide(i);
        if (i == STAD_CONFETTI)
            B2StadiumPlay(STAD_CONFETTI_LOOP, TRUE);
        else if (i >= STAD_CHAMPION && i < STAD_CHAMPION + 4 && (i - STAD_CHAMPION) % 2 == 0)
            B2StadiumPlay(i + 1, FALSE);
    }
}

void BwScript_Stadium(u32 what, u32 value, u32 side)    // B2_STADIUM_*
{
    u32 i;

    if (sBwG3dKey != B2_GIM(STADIUM))
        return;
    switch (what)
    {
    case B2_STADIUM_IDLE:
    case B2_STADIUM_VS:
    case B2_STADIUM_WINNER:
        for (i = STAD_VS; i < STAD_IDLE; i++)
            B2StadiumHide(i);
        sB2Stadium.card = what == B2_STADIUM_VS ? STAD_VS : what == B2_STADIUM_WINNER ? STAD_WIN : STAD_IDLE;
        B2StadiumPlay(sB2Stadium.card, what == B2_STADIUM_IDLE);
        break;
    case B2_STADIUM_CONFETTI:
        B2StadiumPlay(STAD_CONFETTI, FALSE);
        break;
    case B2_STADIUM_LIGHTS:
        BwG3dShow(STAD_LIGHT_ON + (value & 1), value < 2);
        BwG3dShow(STAD_LIGHT_OFF + (value & 1), value >= 2);
        break;
    case B2_STADIUM_BURST:
        if (value == 0 || value == 2)
            B2StadiumPlay(STAD_BURST_L, FALSE);
        if (value == 1 || value == 2)
            B2StadiumPlay(STAD_BURST_R, FALSE);
        if (value >= 2)
            B2StadiumPlay(value == 2 ? STAD_BURST_MID : STAD_BURST_BIG, FALSE);
        break;
    case B2_STADIUM_ENTRANCE:
        B2StadiumPlay(value >= B2_ENTRANCE_CHAMPION ? STAD_CHAMPION + side * 2 : STAD_EFFECT + value * 2 + side, FALSE);
        break;
    }
}

static void BwG3dZoneInit(u32 set)   // the zone gimmicks' setup functions (each overlay's 0x021f36c0)
{
    u32 i, j;
    switch (set)
    {
    case B2_GIM(ELESA):              // Black 2's overlay 92 0x021ef060 / 0x021eec80
        B2ElesaInit();
        break;
    case B2_GIM(ROXIE):              // Black 2's overlay 100 0x021eec80
        B2RoxieInit();
        break;
    case B2_GIM(BURGH):              // Black 2's overlay 91 0x021eec80 -> 0x021ef5d0
        B2BurghInit();
        break;
    case B2_GIM(SKYLA):              // Black 2's overlay 94 0x021eec80
        B2SkylaInit();
        break;
    case B2_GIM(CLAY_ENTRANCE):      // Black 2's overlay 97 0x021eec80
        B2ClayEntranceInit();
        break;
    case B2_GIM(CLAY):               // Black 2's overlay 96 0x021eec80 -> 0x021eee64
        B2ClayInit();
        break;
    case B2_GIM(DRAYDEN):            // Black 2's overlay 99 0x021eec98 (0x2A4)
        B2DraydenInit();
        break;
    case B2_GIM(MARLON):             // Black 2's overlay 101 0x021eec80 -> 0x021eef6c
        B2MarlonInit();
        break;
    case BW_GIM_MISTRALTON:          // overlay 41 0x021f36c0
        BwMistraltonInit();
        break;
    case B2_GIM(STADIUM):
        B2StadiumInit();
        break;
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
    case BW_GIM_ABYSSAL:             // shown once the zone's script has run 0x135 (its load / resume script,
        BwAbyssalScenery();          // which runs before this setup)
        break;
    case BW_GIM_SUBWAY:
        BwSubwayTrainShow();
        break;
    case BW_GIM_LEAGUE:              // overlay 49 0x021f3714: the lift (0), its glow (1), the lights of the
    {                                // Elite Four's rooms (2-5); each light's clip 1 once its one is beaten,
        static const s32 sPos[6][3] = {   // the lift's and the glow's clip 0 once all four are (0x021be700)
            {0x200000, 0, 0x2A0000}, {0x200000, 0, 0x2A0000}, {0x220000, 0, 0x2C0000},
            {0x1C0000, 0, 0x270000}, {0x1C0000, 0, 0x2C0000}, {0x220000, 0, 0x270000}};
        static const u16 sFlag[4] = {0x96B, 0x96A, 0x969, 0x96C};
        bool32 all = TRUE;
        for (i = 0; i < 6 && i < sBwG3d.objs; i++)
            BwG3dSetPos(i, sPos[i]);
        for (i = 0; i < 4; i++)
        {
            bool32 beaten = BwFlagGet(sFlag[i]);
            all = all && beaten;
            BwG3dValid(2 + i, beaten ? 1 : 0, TRUE);
        }
        BwG3dValid(0, 0, all);
        BwG3dValid(1, 0, all);
        break;
    }
    case BW_GIM_LEAGUE_TOP:          // overlay 50 0x021f383c: the lift at the top (0), its glow (1) hidden,
    {                                // no clip bound on either
        static const s32 sPos[3] = {0x1E0000, 0x2000, 0x510000};
        for (i = 0; i < 2 && i < sBwG3d.objs; i++)
        {
            BwG3dSetPos(i, sPos);
            for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
                BwG3dValid(i, j, FALSE);
        }
        BwG3dShow(1, FALSE);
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

// --- Nimbasa Gym's roller coaster (overlay 39). The four carts run their routes (looping clips of
// a/1/0/7) all the time; at a route's stop frames a cart stands 90 ticks (at a station, or not). You
// board a cart standing at your station with A (0x0218af90 -> 0x021f404c), ride it - hidden, the
// field (camera) following where the route's path puts you - and get off with Down at a station.
#include "field_camera.h"
#include "constants/script_commands.h"
#ifdef PLATFORM_WEB
#define BW_GIM_LOG(...) do { if (gBwRefTrace) emscripten_log(1, __VA_ARGS__); } while (0)   // the harness
#else
#define BW_GIM_LOG(...) do { } while (0)
#endif
static bool32 Run(void);
static void BwNimbasaStep(void);
static bool32 BwG3dTickNow(void);

static bool32 BwNimbasaRiderOn(u32 cart)
{
    return sBwNimbasa.rideRoute != 0xFF && (sBwNimbasa.rideRoute >> 1) == cart;
}

// cart c's place on route r at clip frame f (fx): the cart's place (0x021f4ca0) + the route's path there
static void BwNimbasaPathPos(u32 c, u32 r, s32 f, s32 *pos)
{
    u32 i;
    r &= 7;
    f = (f < 0 ? -((-f) >> 12) : f >> 12) % sBwNimbasaPathFrames[r];   // 0x02011688: frame % count
    for (i = 0; i < 3; i++)
        pos[i] = sBwNimbasaPos[c][i] + sBwNimbasaPath[sBwNimbasaPathStart[r] + f][i];
}

// the rider's place (0x021f3a34): the cart's place on its route at the clip's frame
static void BwNimbasaRiderPos(s32 *pos)
{
    u32 r = sBwNimbasa.rideRoute & 7, c = r >> 1;
    BwNimbasaPathPos(c, r, BwG3dFrame(c, r + 1), pos);
}

// ours: the 2D camera (the people near it are spawned and drawn) to the tile of Black's world point, a
// tile at a time (the 3D camera takes the exact point, BwScript_GimmickPlayerPos). Whole tiles: objects
// spawned while our camera is between tiles would be put a few pixels off (GetMapCoordsFromSpritePos)
static void BwFieldCameraTo(const s32 *pos, s32 *camX, s32 *camY)
{
    s16 ox, oy;
    s32 x, y;
    BwScript_ZoneOrigin(&ox, &oy);
    x = (pos[0] >> 16) - ox;
    y = (pos[2] >> 16) - oy;
    while (x != *camX || y != *camY)
    {
        s32 sx = x > *camX ? 1 : x < *camX ? -1 : 0, sy = y > *camY ? 1 : y < *camY ? -1 : 0;
        MoveFieldCameraByPixels(sx * 16, sy * 16);
        *camX += sx;
        *camY += sy;
    }
}

static void BwNimbasaCameraTo(const s32 *pos)
{
    BwFieldCameraTo(pos, &sBwNimbasa.camX, &sBwNimbasa.camY);
}

static void BwNimbasaDebug(const char *what)   // the harness: where the camera and the people are
{
#ifdef PLATFORM_WEB
    u32 i;
    if (!gBwRefTrace)
        return;
    emscripten_log(1, "[gim] %s: cam pos %d,%d fc %d,%d total %d,%d spriteoff %d,%d", what, gSaveBlock1Ptr->pos.x, gSaveBlock1Ptr->pos.y,
        gFieldCamera.x, gFieldCamera.y, gTotalCameraPixelOffsetX, gTotalCameraPixelOffsetY, gSpriteCoordOffsetX, gSpriteCoordOffsetY);
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active)
            emscripten_log(1, "[gim]   obj %d (local %d) at %d,%d sprite %d,%d", i, gObjectEvents[i].localId, gObjectEvents[i].currentCoords.x,
                gObjectEvents[i].currentCoords.y, gSprites[gObjectEvents[i].spriteId].x, gSprites[gObjectEvents[i].spriteId].y);
#endif
}

// The carts' rolling sound: Black keeps SE 0x68A looping on its own handle the whole time you are in
// the Gym (0x02028a7c starts it, 0x02028b18 sets its volume 0-127, 0x02028b50 stops it), apart from the
// other sounds. Ours: on music player SE3 (only the weather's rain uses it, never indoors), volume by
// m4aMPlayVolumeControl. A battle stops every player (PlayBattleBGM: m4aMPlayAllStop); Black's field is
// made again after it, with the loop started at volume 0 (0x021f39d6) - ours starts it again on the
// next tick it should be on and isn't.
static EWRAM_DATA bool8 sBwNimbasaLoopOn = FALSE;

static const struct SongHeader *BwNimbasaLoopHeader(void)
{
    u16 song = BwEngineSong(0x68A);
    return song ? gSongTable[song].header : NULL;
}

static void BwNimbasaLoopVolume(u32 vol)       // 0x02028b18
{
    if (BwNimbasaLoopHeader() && gMPlayInfo_SE3.songHeader == BwNimbasaLoopHeader())
        m4aMPlayVolumeControl(&gMPlayInfo_SE3, TRACKS_ALL, vol * 256 / 127);
}

static void BwNimbasaLoopStart(void)            // 0x02028a7c
{
    const struct SongHeader *h = BwNimbasaLoopHeader();
    if (h)
        MPlayStart(&gMPlayInfo_SE3, (struct SongHeader *)h);
    sBwNimbasaLoopOn = TRUE;
}

static void BwNimbasaLoopStop(void)             // 0x02028b50
{
    if (sBwNimbasaLoopOn && BwNimbasaLoopHeader() && gMPlayInfo_SE3.songHeader == BwNimbasaLoopHeader())
        m4aMPlayStop(&gMPlayInfo_SE3);
    sBwNimbasaLoopOn = FALSE;
}

static void BwNimbasaPathPos(u32 c, u32 r, s32 frame, s32 *pos);

// 0x021f4a18 (the update while you aren't riding): the loop's volume by the nearest cart - none within
// 6 tiles: 0; else by how far that cart's route goes from its frame to the next (0x021f48c0: the path
// at a frame): 2 tiles or more 127, 1.5 120, 1 90, 0.5 60, less 0. Stopped carts count too (Black
// doesn't look at whether a cart runs).
static void BwNimbasaLoopNearest(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s32 me[3], p[3], q[3];
    s64 best = 0;
    u32 i, near = 0, vol = 0;
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    me[0] = ((pl->currentCoords.x - MAP_OFFSET + ox) << 16) + 0x8000;   // 0x021a3038: the player's place
    me[1] = 0x20000;
    me[2] = ((pl->currentCoords.y - MAP_OFFSET + oy) << 16) + 0x8000;
    for (i = 0; i < 4; i++)
    {
        s64 d = 0;
        u32 k;
        BwNimbasaPathPos(i, sBwNimbasa.route[i], BwG3dFrame(i, sBwNimbasa.route[i] + 1), p);
        for (k = 0; k < 3; k++)
            d += (s64)(p[k] - me[k]) * (p[k] - me[k]);
        if (i == 0 || d < best)
        {
            best = d;
            near = i;
        }
    }
    if (best < (s64)(6 << 16) * (6 << 16))
    {
        u32 clip = sBwNimbasa.route[near] + 1;
        s32 f = BwG3dFrame(near, clip), g = f + (1 << 12);
        s64 d = 0;
        u32 k;
        if (g >= BwG3dLastFrame(near, clip))
            g = 0;
        BwNimbasaPathPos(near, sBwNimbasa.route[near], f, p);
        BwNimbasaPathPos(near, sBwNimbasa.route[near], g, q);
        for (k = 0; k < 3; k++)
            d += (s64)(q[k] - p[k]) * (q[k] - p[k]);
        vol = d >= (s64)0x20000 * 0x20000 ? 127 : d >= (s64)0x18000 * 0x18000 ? 120
            : d >= (s64)0x10000 * 0x10000 ? 90 : d >= (s64)0x8000 * 0x8000 ? 60 : 0;
    }
    BwNimbasaLoopVolume(vol);
}

// overlay 39 0x021f3d1c (after the models' tick) and the update task 0x021f3a34, one field tick
static void BwNimbasaTick(void)
{
    u32 i;
    for (i = 0; i < 4; i++)                       // 0x021f3d1c: each cart's frame into the save work
        sBwNimbasaCart[i] = BwG3dFrame(i, sBwNimbasa.route[i] + 1);
    for (i = 0; i < 4; i++)                       // a pending switch: the cart changes route at its frame 0
    {
        u32 sw = sBwGym.nimbasaSwitch[i] != 0;
        if (!sBwNimbasa.pending[i] || BwG3dFrame(i, 2 * i + 1 + !sw) != 0)
            continue;
        BwNimbasaReroute(!sw, i);
        sBwNimbasa.route[i] = 2 * i + sw;
        if (BwNimbasaRiderOn(i) && sBwNimbasa.rideRoute != sBwNimbasa.route[i])
            sBwNimbasa.rideRoute = sBwNimbasa.route[i];      // and the rider's path (0x02011428)
        sBwNimbasa.pending[i] = FALSE;
    }
    for (i = 0; i < 4; i++)
    {
        u32 r = sBwNimbasa.route[i], clip = r + 1, k;
        if (sBwNimbasa.timer[i])
        {
            // standing: the wait goes on, but not while the player gets in or out
            if (sBwNimbasa.boarding == (s8)i || --sBwNimbasa.timer[i])
                continue;
            BwG3dStop(i, clip, FALSE);
            if (BwNimbasaRiderOn(i))             // 0x021f3ba2: the rolling loop again, SE 0x6DB, the
            {                                    // loop at full volume
                BwNimbasaLoopStart();
                PlayBwSE(0x6DB, 0);
                BwNimbasaLoopVolume(127);
            }
            sBwNimbasa.station[i] = -1;
            continue;
        }
        for (k = 0; k < 2; k++)                   // 0x021f4864: at one of its route's stop frames
            if (BwG3dFrame(i, clip) == (s32)sBwNimbasaStop[r][k] << 12)
                break;
        if (k == 2)
            continue;
        BwG3dStop(i, clip, TRUE);
        if (BwNimbasaRiderOn(i))
        {
            BwNimbasaLoopStop();                 // the rolling loop off (0x02028b50), SEStop
            BwGimSE(BW_GIM_SE_STOP, 0);
        }
        sBwNimbasa.timer[i] = 90;
        sBwNimbasa.station[i] = sBwNimbasaStopStation[r][k];
        BW_GIM_LOG("[gim] nimbasa: cart %d (route %d) stops at frame %d, station %d", i, r, sBwNimbasaStop[r][k], sBwNimbasa.station[i]);
    }
    if (sBwNimbasaLoopOn && !(gMPlayInfo_SE3.songHeader == BwNimbasaLoopHeader()
        && (gMPlayInfo_SE3.status & MUSICPLAYER_STATUS_TRACK) && !(gMPlayInfo_SE3.status & MUSICPLAYER_STATUS_PAUSE)))
    {
        BwNimbasaLoopStart();                    // back from a battle: the field's init (0x021f39d6)
        BwNimbasaLoopVolume(0);
    }
    if (sBwNimbasa.riding)
    {
        BwNimbasaRiderPos(sBwNimbasa.pos);       // 0x021a3044: the player there
        BwNimbasaCameraTo(sBwNimbasa.pos);
    }
    else
    {
        BwNimbasaLoopNearest();                  // 0x021f4a18
    }
}

// the event's zone scripts (Black's 0x02158780 calls one, 0x021587b0 ends the event in one)
static void BwNimbasaScript(u16 id, bool32 last)
{
    memset(&sVm, 0, offsetof(typeof(sVm), temps));
    sVm.zone = BwScript_CurrentZone();
    BW_GIM_LOG("[gim] nimbasa: zone script %d", id);
    sBwNimbasa.script = sVm.zone < BW_COUNT(Zones)
                     && PushScript(id, BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, FALSE);
    sBwNimbasa.endInScript = last;
}

static bool8 BwNimbasaEventNative(void)
{
    if (sBwNimbasa.script)
    {
        if (Run())
            return FALSE;
        sBwNimbasa.script = FALSE;
        if (sBwNimbasa.endInScript)
            return TRUE;
    }
    if (!BwG3dTickNow())                          // the event: a step a field tick
        return FALSE;
    BwNimbasaStep();
    return sBwNimbasa.state == 0xFF && !sBwNimbasa.script;
}

static void Script_BwGimmickEvent(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, BwNimbasaEventNative);
    ctx->waitAfterCallNative = TRUE;
}

// one step of the event (0x021f41a8: the ride; 0x021f4610: the trainer who stops it)
static void BwNimbasaStep(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 r = sBwNimbasa.rideRoute & 7, c = r >> 1, clip = r + 1;
    s32 f0 = BwG3dFrame(c, 0);
    if (sBwNimbasa.kind == 1)
    {
        switch (sBwNimbasa.state)
        {
        case 0:                                   // zone script 15: the trainer appears
            BwNimbasaScript(15, FALSE);
            sBwNimbasa.state++;
            break;
        case 1:                                   // the safety bar opens (clip 0 from 0, SE 0x687)
        case 3:
            if (sBwNimbasa.state == 1)
                BwG3dSetFrame(c, 0, 0);
            BwG3dStop(c, 0, FALSE);
            PlayBwSE(0x687, 0);
            sBwNimbasa.state++;
            break;
        case 2:                                   // ... to frame 15; zone script 7 (the trainer comes)
            if (f0 < 15 << 12)
                break;
            BwG3dStop(c, 0, TRUE);
            BwNimbasaScript(7, FALSE);
            sBwNimbasa.state++;
            break;
        case 4:                                   // the bar's end: the cart goes without you; the event
            if (!BwG3dEnded(c, 0))                // becomes zone script 8 (the battle)
                break;
            BwG3dStop(c, 0, TRUE);
            BwG3dStop(c, clip, FALSE);
            sBwNimbasa.timer[c] = 0;
            sBwNimbasa.station[c] = -1;
            sBwNimbasa.rideRoute = 0xFF;          // (Black leaves +7, the boarding cart, as it is)
            BwNimbasaScript(8, TRUE);
            sBwNimbasa.state = 0xFF;
            break;
        }
        return;
    }
    switch (sBwNimbasa.state)
    {
    case 0:                                       // the bar opens (clip 0 from 0, SE 0x687)
        BwG3dSetFrame(c, 0, 0);
        BwG3dStop(c, 0, FALSE);
        PlayBwSE(0x687, 0);
        sBwNimbasa.state++;
        break;
    case 1:                                       // at frame 15: zone script 13 (you jump in)
        if (f0 < 15 << 12)
            break;
        BwG3dStop(c, 0, TRUE);
        BwNimbasaScript(13, FALSE);
        sBwNimbasa.state++;
        break;
    case 2:                                       // the bar closes
    case 8:
        BwG3dStop(c, 0, FALSE);
        PlayBwSE(0x687, 0);
        sBwNimbasa.state++;
        break;
    case 3:                                       // closed: you're hidden, the cart goes (SE 0x6DB, the
        if (!BwG3dEnded(c, 0))                    // rolling loop 0x68A), the update carries you
            break;
        pl->invisible = TRUE;                     // 0x0216dac8(player, 1)
        BwNimbasaDebug("ride starts");
        BwG3dStop(c, 0, TRUE);
        BwG3dStop(c, clip, FALSE);
        sBwNimbasa.timer[c] = 0;
        sBwNimbasa.station[c] = -1;
        sBwNimbasa.boarding = -1;
        BwNimbasaLoopStart();                     // 0x021f4304: the loop, SE 0x6DB, the loop at 127
        PlayBwSE(0x6DB, 0);
        BwNimbasaLoopVolume(127);
        sBwNimbasa.camX = gSaveBlock1Ptr->pos.x;
        sBwNimbasa.camY = gSaveBlock1Ptr->pos.y;
        sBwNimbasa.riding = TRUE;
        sBwNimbasa.state++;
        break;
    case 4:                                       // at a station, Down gets you off (0x0203630c & 0x80;
        if (sBwNimbasa.station[c] < 0 || !JOY_HELD(DPAD_DOWN))   // unverified: held or newly pressed)
            break;
        sBwNimbasa.state++;
        break;
    case 5:                                       // the cart stands; the bar opens; you face down, shown
        BwG3dStop(c, clip, TRUE);
        sBwNimbasa.boarding = c;
        BwG3dSetFrame(c, 0, 0);
        BwG3dStop(c, 0, FALSE);
        PlayBwSE(0x687, 0);
        ObjectEventTurn(pl, DIR_SOUTH);           // 0x0216d5e0(player, 1)
        pl->invisible = FALSE;
        sBwNimbasa.state++;
        break;
    case 6:                                       // at frame 15: you're in the cart's place by the
    {                                             // station (two tiles north of it)
        const u8 *st;
        s32 pos[3];
        s16 ox, oy;
        if (f0 < 15 << 12 || sBwNimbasa.station[c] < 0)
            break;
        BwG3dStop(c, 0, TRUE);
        st = sBwNimbasaStation[sBwNimbasa.station[c]];
        pos[0] = (st[0] << 16) + 0x8000;
        pos[1] = 0x20000;
        pos[2] = ((st[1] - 2) << 16) + 0x8000;
        sBwNimbasa.riding = FALSE;
        BwNimbasaCameraTo(pos);
        BwScript_ZoneOrigin(&ox, &oy);
        MoveObjectEventToMapCoords(pl, st[0] - ox + MAP_OFFSET, st[1] - 2 - oy + MAP_OFFSET);
        BwNimbasaDebug("off");
        sBwNimbasa.state++;
        break;
    }
    case 7:                                       // zone script 14: you jump out
        BwNimbasaScript(14, FALSE);
        sBwNimbasa.state++;
        break;
    case 9:                                       // the bar's end: the cart goes on without you
        if (!BwG3dEnded(c, 0))
            break;
        BwG3dStop(c, 0, TRUE);
        BwG3dStop(c, clip, FALSE);
        sBwNimbasa.timer[c] = 0;
        sBwNimbasa.station[c] = -1;
        sBwNimbasa.boarding = -1;
        sBwNimbasa.rideRoute = 0xFF;
        BwNimbasaLoopStart();                     // 0x021f4454: the loop again at volume 0 (the update
        BwNimbasaLoopVolume(0);                   // sets it by the nearest cart from now), SE 0x6DB off
        BwGimSE(BW_GIM_SE_STOP, 0);               // (0x020061f8)
        BwNimbasaDebug("ride over");
        sBwNimbasa.state = 0xFF;
        return;
    }
    // the ride's sounds at points of routes 2-5 (0x021f4472)
    if (sBwNimbasa.state != 0xFF && r >= 2 && r <= 5)
    {
        s32 f = BwG3dFrame(c, clip) >> 12;
        static const s16 sAt[4][3] = {{191, 235, 255}, {264, 305, 328}, {177, -1, -1}, {182, -1, -1}};
        const s16 *at = sAt[r - 2];
        if (f == at[0])                           // the loop off, SEStop, the drop's sound
        {
            BwNimbasaLoopStop();
            BwGimSE(BW_GIM_SE_STOP, 0);
            PlayBwSE(r <= 3 ? 0x68B : 0x6D2, 0);
        }
        else if (f == at[1])
        {
            BwNimbasaLoopStop();
            BwGimSE(BW_GIM_SE_STOP, 0);
        }
        else if (f == at[2])
        {
            PlayBwSE(0x68C, 0);
        }
    }
}

// --- Mistralton Gym's cannons (overlay 41; zone 108's gimmick 5). A on the field (0x0218b0b6, after
// people and BG events) -> 0x021f37e0: the tile two ahead (by Black's direction) is a cannon's
// (0x021f40f0: x, height, z of ten) -> its event 0x021f3884, which ends at once if the cannon has no
// flight that way (0x021f4320: per cannon per direction (up, down, right, left: 0x021f3f44) its
// flight's a/1/2/1 file (-1: none), where you land (x, height, z in tiles) and its camera). The cannon's
// clip (2 x its own direction: the player's turned by its turn, 0x021f4660 / 0x021f3f70) runs: frame 15
// SE 0x698 (0x021f4084), frame 30 (0x021f408c) it stops and zone script 2 runs (you hop in), you're
// hidden, it runs on (SE 0x699), at frame 30 / 45 (0x021f409c) you're fired (SE 0x6A0): the flight is
// the file's path a field tick a frame (80-120 frames), you're shown at frame 69 / 84 (0x021f4094, SE
// 0x696), and at its end you stand where you land. The camera is on you all the way. Not done: each
// flight's own camera angle (0x021f4198) and the two small bounces as you're shown (0x021f4000).
static const u8 sBwMistraltonCannon[10][2] = {{15, 28}, {10, 19}, {20, 29}, {10, 25}, {15, 13}, {5, 8}, {7, 36}, {26, 34}, {24, 6}, {15, 3}};
static const u8 sBwMistraltonTurn[10] = {0, 0, 1, 3, 1, 2, 3, 0, 1, 2};
// per cannon per direction: the flight's file (0: none), x, z where you land, the file's frame count
static const u8 sBwMistraltonFlight[10][4][4] =
{
    {{9, 15, 19, 80}, {10, 15, 35, 80}, {0}, {0}},
    {{0}, {0}, {11, 21, 19, 83}, {12, 3, 19, 95}},
    {{0}, {0}, {0}, {13, 10, 29, 80}},
    {{14, 10, 13, 80}, {0}, {15, 20, 25, 80}, {0}},
    {{0}, {0}, {16, 25, 13, 80}, {17, 5, 13, 80}},
    {{0}, {18, 5, 34, 88}, {0}, {0}},
    {{0}, {0}, {19, 26, 36, 92}, {0}},
    {{20, 26, 4, 120}, {0}, {0}, {0}},
    {{0}, {0}, {0}, {21, 15, 6, 80}},
    {{0}, {22, 15, 32, 102}, {0}, {0}},
};
static const u8 sBwMistraltonHeight[10] = {0, 2, 4, 4, 4, 6, 6, 6, 6, 10};         // the cannons' (0x021f4208), tiles
static const u8 sBwMistraltonLandSE[14] = {12, 11, 14, 24, 10, 13, 13, 12, 11, 10, 15, 0, 12, 16};   // 0x021f40b4: SE 0x697 so long before the end
static EWRAM_DATA struct
{
    u8 state, cannon, dir, local, script;
    bool8 on;               // the event runs: the player is at `pos`'s height
    u16 tick;
    s16 x0, y0;             // the sprite's place for Black's tile (0, 0)
    bool8 flying;           // `pos` is all of the player's place
    s32 camX, camY;         // the 2D camera's tile
    s32 pos[3];             // where the player is (fx32 world)
} sBwCannon = {0};

static void BwMistraltonInit(void)              // 0x021f36c0: each in its place, turned, its clips unbound
{
    u32 i, j;
    memset(&sBwCannon, 0, sizeof(sBwCannon));
    for (i = 0; i < ARRAY_COUNT(sBwMistraltonCannon); i++)
    {
        s32 pos[3];
        pos[0] = (sBwMistraltonCannon[i][0] << 16) + 0x8000;
        pos[1] = sBwMistraltonHeight[i] << 16;
        pos[2] = (sBwMistraltonCannon[i][1] << 16) + 0x8000;
        BwG3dSetPos(i, pos);
        sBwG3d.o[i].yaw = sBwMistraltonTurn[i] << 14;
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
            BwG3dLoop(i, j, FALSE);
    }
}

static void BwCannonFly(void)                   // the player at the flight's frame `tick` (the 2D camera a tile at a time)
{
    const u8 *at = sBwMistraltonCannon[sBwCannon.cannon];
    u32 n = sBwMistraltonFlight[sBwCannon.cannon][sBwCannon.dir][0] - 9;
    const s32 *p = sBwMistraltonPath[sBwMistraltonPathStart[n] + sBwCannon.tick];
    struct Sprite *sp = &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId];
    sBwCannon.pos[0] = (at[0] << 16) + 0x8000 + p[0];
    sBwCannon.pos[1] = (sBwMistraltonHeight[sBwCannon.cannon] << 16) + p[1];
    sBwCannon.pos[2] = (at[1] << 16) + 0x8000 + p[2];
    BwFieldCameraTo(sBwCannon.pos, &sBwCannon.camX, &sBwCannon.camY);
    sp->x = sBwCannon.x0 + ((sBwCannon.pos[0] - 0x8000) >> 12);
    sp->y = sBwCannon.y0 + ((sBwCannon.pos[2] - 0x8000) >> 12);
}

static bool8 BwCannonEventNative(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    struct Sprite *sp = &gSprites[pl->spriteId];
    const u8 *f = sBwMistraltonFlight[sBwCannon.cannon][sBwCannon.dir];
    u32 c = sBwCannon.cannon, clip = 2 * sBwCannon.local, frame, j;
    s16 ox, oy;
    if (sBwCannon.script)
    {
        if (Run())
            return FALSE;
        sBwCannon.script = FALSE;
    }
    if (!BwG3dTickNow())                          // the event: a step a field tick
        return FALSE;
    frame = BwG3dFrame(c, clip) >> 12;
    BwScript_ZoneOrigin(&ox, &oy);
    switch (sBwCannon.state)
    {
    case 0:                                       // its two clips from the start
        for (j = 0; j < 2; j++)
            BwG3dPlay(c, clip + j, FALSE, 0);
        sBwCannon.state++;
        break;
    case 1:                                       // to frame 30 (SE 0x698 at 15): it stops, zone script 2: you hop in
        if (frame == 15)
            PlayBwSE(0x698, 0);
        if (frame < 30)
            break;
        for (j = 0; j < 2; j++)
            BwG3dStop(c, clip + j, TRUE);
        memset(&sVm, 0, offsetof(typeof(sVm), temps));
        sVm.zone = BwScript_CurrentZone();
        sBwCannon.script = sVm.zone < BW_COUNT(Zones) && PushScript(2, BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, FALSE);
        sBwCannon.state++;
        break;
    case 2:                                       // hidden; the clips on (SE 0x699)
        pl->invisible = TRUE;
        for (j = 0; j < 2; j++)
            BwG3dStop(c, clip + j, FALSE);
        PlayBwSE(0x699, 0);
        sBwCannon.state++;
        break;
    case 3:                                       // fired at frame 30 / 45 (SE 0x6A0)
        if (frame < (sBwCannon.local < 2 ? 30 : 45))
            break;
        PlayBwSE(0x6A0, 0);
        sBwCannon.x0 = sp->x - (pl->currentCoords.x - MAP_OFFSET + ox) * 16;
        sBwCannon.y0 = sp->y - (pl->currentCoords.y - MAP_OFFSET + oy) * 16;
        sBwCannon.camX = gSaveBlock1Ptr->pos.x;
        sBwCannon.camY = gSaveBlock1Ptr->pos.y;
        sBwCannon.tick = 0;
        sBwCannon.flying = TRUE;
        CameraObjectFreeze();                     // it counts whole steps only: BwCannonFly moves the camera
        BwCannonFly();
        sBwCannon.state++;
        break;
    case 4:                                       // the flight, a frame a tick
        if (frame == (sBwCannon.local < 2 ? 69 : 84) && pl->invisible)
        {
            PlayBwSE(0x696, 0);
            pl->invisible = FALSE;
        }
        if (f[0] != 20 && sBwCannon.tick == f[3] - 1 - sBwMistraltonLandSE[f[0] - 9])   // 0x021f3e48
            PlayBwSE(0x697, 0);
        else if (f[0] == 20 && sBwCannon.tick == 70)
            PlayBwSE(0x6A1, 0);
        if (++sBwCannon.tick < f[3])
        {
            BwCannonFly();
            break;
        }
        sBwCannon.pos[0] = (f[1] << 16) + 0x8000;
        sBwCannon.pos[2] = (f[2] << 16) + 0x8000;
        BwFieldCameraTo(sBwCannon.pos, &sBwCannon.camX, &sBwCannon.camY);
        MoveObjectEventToMapCoords(pl, f[1] - ox + MAP_OFFSET, f[2] - oy + MAP_OFFSET);
        CameraObjectReset();
        sBwCannon.on = sBwCannon.flying = FALSE;
        pl->invisible = FALSE;
        for (j = 0; j < 2; j++)
            BwG3dValid(c, clip + j, FALSE);
        BW_GIM_LOG("[gim] mistralton: landed at %d,%d", f[1], f[2]);
        return TRUE;
    }
    return FALSE;
}

static void Script_BwCannonEvent(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, BwCannonEventNative);
    ctx->waitAfterCallNative = TRUE;
}

static bool32 BwMistraltonTalk(void)
{
    static const u8 sDirIndex[4] = {1, 0, 3, 2};           // ours (S, N, W, E) -> 0x021f3f44's index
    static const u8 sOrder[4] = {0, 2, 1, 3};              // 0x021f4080
    static u8 sBuf[6];
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy, x, z;
    u32 c, i, fn;
    const u8 *f;
    BwScript_ZoneOrigin(&ox, &oy);
    x = pl->currentCoords.x - MAP_OFFSET + ox;
    z = pl->currentCoords.y - MAP_OFFSET + oy;
    switch (pl->facingDirection)
    {
    case DIR_NORTH: z -= 2; break;
    case DIR_SOUTH: z += 2; break;
    case DIR_WEST:  x -= 2; break;
    case DIR_EAST:  x += 2; break;
    default: return FALSE;
    }
    for (c = 0; c < ARRAY_COUNT(sBwMistraltonCannon); c++)
        if (sBwMistraltonCannon[c][0] == x && sBwMistraltonCannon[c][1] == z)
            break;
    if (c == ARRAY_COUNT(sBwMistraltonCannon))
        return FALSE;
    memset(&sBwCannon, 0, sizeof(sBwCannon));
    sBwCannon.cannon = c;
    sBwCannon.pos[1] = sBwMistraltonHeight[c] << 16;
    sBwCannon.dir = sDirIndex[pl->facingDirection - 1];
    f = sBwMistraltonFlight[c][sBwCannon.dir];
    BW_GIM_LOG("[gim] mistralton: cannon %d dir %d file %d", c, sBwCannon.dir, f[0]);
    if (!f[0])                                    // 0x021f392e: no flight that way
        return FALSE;
    for (i = 0; i < 4 && sOrder[i] != sBwCannon.dir; i++)
        ;
    sBwCannon.local = sOrder[(i + sBwMistraltonTurn[c]) % 4];
    sBwCannon.on = TRUE;
    fn = (u32)(uintptr_t)Script_BwCannonEvent;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
    return TRUE;
}

// A on the field (0x0218af90: after people and BG events, Nimbasa's gimmick 0x021f404c): on a station
// whose cart stands there, you board it
bool32 BwScript_GimmickTalk(void)
{
    static u8 sBuf[6];
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 s, c, fn;
    s16 ox, oy;
    if (sBwG3dKey == BW_GIM_MISTRALTON)
        return BwMistraltonTalk();
    if (sBwG3dKey != BW_GIM_NIMBASA || sBwNimbasa.riding)
        return FALSE;
    BwScript_ZoneOrigin(&ox, &oy);
    for (s = 0; s < ARRAY_COUNT(sBwNimbasaStation); s++)
        if (pl->currentCoords.x - MAP_OFFSET + ox == sBwNimbasaStation[s][0] && pl->currentCoords.y - MAP_OFFSET + oy == sBwNimbasaStation[s][1])
            break;
    BW_GIM_LOG("[gim] nimbasa: A at %d,%d station %d", pl->currentCoords.x - MAP_OFFSET + ox, pl->currentCoords.y - MAP_OFFSET + oy, s);
    if (s == ARRAY_COUNT(sBwNimbasaStation))
        return FALSE;
    c = sBwNimbasaStationCart[s];
    if (sBwNimbasa.station[c] != (s8)s)           // 0x021f3db8: its cart stands there
        return FALSE;
    sBwNimbasa.rideRoute = sBwNimbasa.route[c];
    BwG3dStop(c, sBwNimbasa.rideRoute + 1, TRUE);
    sBwNimbasa.boarding = c;
    // 0x021f4158: carts 1 and 2 go only once their trainer (work +20 / +22, 0x181) is beaten
    sBwNimbasa.kind = (c == 1 || c == 2) && !sBwGym.nimbasaPass[c - 1];
    sBwNimbasa.state = 0;
    sBwNimbasa.script = FALSE;
    BW_GIM_LOG("[gim] nimbasa: board cart %d at station %d (route %d, %s)", c, s, sBwNimbasa.rideRoute, sBwNimbasa.kind ? "blocked" : "ride");
    fn = (u32)(uintptr_t)Script_BwGimmickEvent;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
    return TRUE;
}

// the riding player's place for the 3D camera (src/platform/web3d.c)
// --- Black 2: Castelia Gym, Burgh's honey pods (overlay 91; models a/1/3/5 8.., paths a/1/3/5 0-7).
// The hall (zone 29) has three floors: the ground, the floor above it (10 tiles up: the map chunk's
// second tile layer) and the walkways at 20 (height regions 0x021ef8b0). Walking at a pod - facing it,
// its middle two tiles ahead on your floor (0x021eedb4) - fires you along the pod's path in the honey
// ball (object 2; the vacuum, object 3, at the pod) to another pod, out of which you walk two tiles
// (0x2153fa8: the way the pod's entry names). Two pods lead up into Burgh's room (zone 488: the change
// at the path's frame 20, 0x021b9494), and in the room you walk into a pod to go back down (the map
// changes first, 0x021ef06c, then the ride). Black's field tick is two of our frames: a path frame a tick.
// The camera stays where it is for the flight (0x0216740c lets it go, 0x02167450 binds it to you again).
// Ours: the player's floor (sB2Burgh.h) picks the walls every frame, as Driftveil's lifts do; the people
// on a floor stand at its height and are in the way on it only; the ball and the player in it are drawn
// without the path's rotation and scale (shown while the scale isn't 0); where you come out in Burgh's
// room (a tile north of its pod, facing north) is ours - unverified.
#define B2_BURGH_HALL 29
#define B2_BURGH_ROOM 488
static const s8 sB2BurghStep[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};   // Black's ways: up, down, left, right
static EWRAM_DATA struct
{
    u16 zone;            // zone + 1 h belongs to
    s8 h;                // the player's floor (tiles)
    u8 pod;              // the launch running (its pod + 1), or waiting for the hall to load
    u8 state;
    s16 frame;
    s32 camX, camY;      // the 2D camera's tile (it moves to where you come out)
} sB2Burgh = {0};

static bool32 B2BurghGround(s32 x, s32 z, s32 h)
{
    u32 f = h >= 20 ? 2 : h >= 10 ? 1 : 0;
    return x >= 0 && x < 32 && z >= 0 && z < (s32)ARRAY_COUNT(sB2BurghFloor[0]) && ((sB2BurghFloor[f][z] >> x) & 1);
}

static s32 B2BurghPlayerH(void)
{
    u16 zone = BwScript_CurrentZone();
    if (sB2Burgh.zone != zone + 1)       // coming in (from the city, the room, a reload): the ground
    {
        sB2Burgh.zone = zone + 1;
        sB2Burgh.h = 0;
    }
    return sB2Burgh.h;
}

static void B2BurghInit(void)           // 0x021ef5d0 (the hall only: the room has no models)
{
    u32 k, a;
    for (k = 0; k < 4; k++)
        BwG3dShow(k, FALSE);
    if (BwScript_CurrentZone() != B2_BURGH_HALL)
        return;
    for (k = 0; k < 2; k++)             // the cocoons, open (their clips' last frames) with flags 0x109 / 0x10A
    {
        s32 pos[3];
        pos[0] = (sB2BurghCocoon[k][0] << 16) + 0x8000;
        pos[1] = sB2BurghCocoon[k][1] << 16;
        pos[2] = (sB2BurghCocoon[k][2] << 16) + 0x8000;
        BwG3dSetPos(k, pos);
        BwG3dShow(k, TRUE);
        for (a = 0; a < 3; a++)
        {
            BwG3dValid(k, a, TRUE);
            BwG3dLoop(k, a, FALSE);
            BwG3dStop(k, a, TRUE);
            BwG3dSetFrame(k, a, BwFlagGet(0x109 + k) ? BwG3dLastFrame(k, a) : 0);
        }
    }
    BwG3dValid(3, 0, TRUE);             // the vacuum: its clip once, then hidden (0x021ef524)
    BwG3dLoop(3, 0, FALSE);
    BwG3dStop(3, 0, TRUE);
}

static void B2BurghTick(void)
{
    if (!sBwG3d.o[3].hidden && BwG3dEnded(3, 0))
        BwG3dShow(3, FALSE);
}

static void B2BurghCollision(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s32 h, x, z;
    s16 ox, oy;
    u32 i;
    if (BwScript_CurrentZone() != B2_BURGH_HALL)
        return;
    h = B2BurghPlayerH();
    BwScript_ZoneOrigin(&ox, &oy);
    for (z = 0; z < 32; z++)
        for (x = 0; x < 32; x++)
            MapGridSetMetatileImpassabilityAt(x - ox + MAP_OFFSET, z - oy + MAP_OFFSET, !B2BurghGround(x, z, h));
    for (i = 0; i < ARRAY_COUNT(sB2BurghActor); i++)
    {
        struct ObjectEvent *o = ActorObject(sB2BurghActor[i][0]);
        if (o && o != pl)
            o->currentElevation = o->previousElevation = sB2BurghActor[i][1] == h ? 3 : 14;
    }
}

// the height a sprite stands at in the hall: the player's floor, a person's own
static bool32 B2BurghSpriteY(const struct Sprite *sprite, s32 *y)
{
    u32 i;
    if (BwScript_CurrentZone() != B2_BURGH_HALL)
        return FALSE;
    if (sprite == &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId])
    {
        *y = B2BurghPlayerH() << 16;
        return TRUE;
    }
    for (i = 0; i < ARRAY_COUNT(sB2BurghActor); i++)
    {
        struct ObjectEvent *o = ActorObject(sB2BurghActor[i][0]);
        if (o && &gSprites[o->spriteId] == sprite)
        {
            *y = sB2BurghActor[i][1] << 16;
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldCB_B2BurghRoom(void)   // in Burgh's room: facing north
{
    ObjectEventTurn(&gObjectEvents[gPlayerAvatar.objectEventId], DIR_NORTH);
    FieldCB_DefaultWarpExit();
}

static void B2BurghStartScript(void);

static void FieldCB_B2BurghHall(void)   // down in the hall from the room: the ride goes on, hidden
{
    gObjectEvents[gPlayerAvatar.objectEventId].invisible = TRUE;
    B2BurghStartScript();
    ScriptContext_Stop();               // until the fade-in is over
    FieldCB_ContinueScriptHandleMusic();
}

// where a launch leaves you: two tiles out of the pod the way its entry names (from the room: back
// where the way in stood), facing that way
static void B2BurghExit(const u8 *p, u32 pod, s32 *x, s32 *z, u8 *way)
{
    if (p[2] & 1)
    {
        const u8 *q = sB2BurghPod[pod ^ 1];
        u32 w = q[1] & 15;
        *x = p[6] - 2 * sB2BurghStep[w][0];
        *z = p[8] - 2 * sB2BurghStep[w][1];
        *way = w ^ 1;
    }
    else
    {
        *way = (p[1] >> 4) & 3;
        *x = p[6] + 2 * sB2BurghStep[*way][0];
        *z = p[8] + 2 * sB2BurghStep[*way][1];
    }
}

static void B2BurghVacuumAt(s32 x, s32 h, s32 z)   // 0x021ef3e4 (without its turn to the player's way)
{
    s32 pos[3];
    pos[0] = (x << 16) + 0x8000;
    pos[1] = h << 16;
    pos[2] = (z << 16) + 0x8000;
    BwG3dSetPos(3, pos);
    BwG3dShow(3, TRUE);
    BwG3dPlay(3, 0, FALSE, 0);
    PlayBwSE(0x812, 0);
}

static void B2BurghVacuum(void)
{
    static const s8 sAhead[5][2] = {{0, 0}, {0, 2}, {0, -2}, {-2, 0}, {2, 0}};   // ours: S, N, W, E
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy;
    u32 d = pl->facingDirection <= DIR_EAST ? pl->facingDirection : 0;
    BwScript_ZoneOrigin(&ox, &oy);
    B2BurghVacuumAt(pl->currentCoords.x - MAP_OFFSET + ox + sAhead[d][0], B2BurghPlayerH(), pl->currentCoords.y - MAP_OFFSET + oy + sAhead[d][1]);
}

static bool8 B2BurghRideNative(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 pod = sB2Burgh.pod - 1;
    const u8 *p = sB2BurghPod[pod];
    s32 first = sB2BurghPathStart[p[0]], count = sB2BurghPathStart[p[0] + 1] - first;
    bool32 back = (p[2] >> 1) & 1, from = p[2] & 1, cross = p[2] >> 2;
    s32 x, z;
    u8 way;
    if (sB2Burgh.state == 3)            // warping: the map's load ends the script (ScriptContext_Init)
        return FALSE;
    if (!sB2Burgh.pod)
        return TRUE;
    switch (sB2Burgh.state)
    {
    case 0:
        if (from && BwScript_CurrentZone() != B2_BURGH_HALL)
        {
            // the room's pods: down to the hall first (0x021ef0d4 0x021b9494), where you will come out
            B2BurghExit(p, pod, &x, &z, &way);
            sB2Burgh.zone = B2_BURGH_HALL + 1;
            sB2Burgh.h = p[7];
            if (!BwSetZoneWarp(B2_BURGH_HALL, x, z))
            {
                sB2Burgh.pod = 0;
                return TRUE;
            }
            DoWarp();
            gFieldCallback = FieldCB_B2BurghHall;
            ResetInitialPlayerAvatarState();
            sB2Burgh.state = 3;         // the script waits: the new map starts it again
            break;
        }
        pl->invisible = TRUE;
        if (!from)                      // the vacuum at the pod (the pod's zone script 1 does 0x269: not run here)
            B2BurghVacuumAt(p[3], p[4], p[5]);
        PlayBwSE(0x813, 0);             // 0x021ef1fa: the flight's SE
        sB2Burgh.frame = back ? count - 1 : 0;
        sB2Burgh.camX = gSaveBlock1Ptr->pos.x;
        sB2Burgh.camY = gSaveBlock1Ptr->pos.y;
        sB2Burgh.state = 1;
        break;
    case 1:                             // 0x021ef3b4: a path frame a tick
    {
        const s32 *pt;
        if (gMain.vblankCounter1 & 1)
            break;
        pt = sB2BurghPath[first + sB2Burgh.frame];
        BwG3dSetPos(2, pt);
        BwG3dShow(2, pt[3]);
        sB2Burgh.frame += back ? -1 : 1;
        if (cross && !from && sB2Burgh.frame == 20)
        {
            // up into Burgh's room (0x021eefba: at frame 20): out by the room's pod for the way back
            const u8 *q = sB2BurghPod[pod ^ 1];
            sB2Burgh.pod = 0;
            BwG3dShow(2, FALSE);
            if (!BwSetZoneWarp(B2_BURGH_ROOM, q[3], q[5] - 1))
                return TRUE;
            DoWarp();
            gFieldCallback = FieldCB_B2BurghRoom;
            ResetInitialPlayerAvatarState();
            sB2Burgh.state = 3;
            break;
        }
        if (sB2Burgh.frame < 0 || sB2Burgh.frame >= count)
            sB2Burgh.state = 2;
        break;
    }
    case 2:                             // 0x021ef22c: landed - the ball goes, you walk out of the pod
    {
        s32 pos[3];
        BwG3dShow(2, FALSE);
        B2BurghExit(p, pod, &x, &z, &way);
        pos[0] = x << 16;
        pos[1] = 0;
        pos[2] = z << 16;
        BwFieldCameraTo(pos, &sB2Burgh.camX, &sB2Burgh.camY);
        {
            s16 ox, oy;
            BwScript_ZoneOrigin(&ox, &oy);
            MoveObjectEventToMapCoords(pl, x - ox + MAP_OFFSET, z - oy + MAP_OFFSET);
        }
        sB2Burgh.zone = BwScript_CurrentZone() + 1;
        sB2Burgh.h = p[7];
        ObjectEventTurn(pl, OurDir(way));
        pl->invisible = FALSE;
        BW_GIM_LOG("[gim] castelia: pod %d landed, out at %d,%d height %d", pod, x, z, p[7]);
        sB2Burgh.pod = 0;
        return TRUE;
    }
    }
    return FALSE;
}

static void Script_B2BurghRide(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, B2BurghRideNative);
    ctx->waitAfterCallNative = TRUE;
}

static void B2BurghStartScript(void)
{
    static u8 sBuf[6];
    u32 fn = (u32)(uintptr_t)Script_B2BurghRide;
    sB2Burgh.state = 0;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
}

// Walking at a pod (field_control_avatar.c: holding the way you face): 0x021eedb4's test - in the
// hall the pod's middle two tiles ahead that way, on your floor; in the room the pod a tile ahead
static bool32 B2ClayBeltPush(u32 w);
static bool32 B2MarlonPush(u32 w);

bool32 BwScript_GimmickPush(u8 dir)
{
    static const u8 sWay[5] = {0xFF, 1, 0, 2, 3};   // ours (DIR_SOUTH, NORTH, WEST, EAST) -> Black's
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 i, w, zone, from, n;
    s32 x, z, h;
    s16 ox, oy;
    if (sBwG3dKey == B2_GIM(CLAY) && dir <= DIR_EAST && sWay[dir] != 0xFF)
        return B2ClayBeltPush(sWay[dir]);
    if (sBwG3dKey == B2_GIM(MARLON) && dir <= DIR_EAST && sWay[dir] != 0xFF)
        return B2MarlonPush(sWay[dir]);
    if (sBwG3dKey != B2_GIM(BURGH) || dir > DIR_EAST || sWay[dir] == 0xFF || sB2Burgh.pod)
        return FALSE;
    zone = BwScript_CurrentZone();
    if (zone != B2_BURGH_HALL && zone != B2_BURGH_ROOM)
        return FALSE;
    from = zone == B2_BURGH_ROOM;
    w = sWay[dir];
    n = from ? 1 : 2;
    h = from ? 0 : B2BurghPlayerH();
    BwScript_ZoneOrigin(&ox, &oy);
    x = pl->currentCoords.x - MAP_OFFSET + ox + n * sB2BurghStep[w][0];
    z = pl->currentCoords.y - MAP_OFFSET + oy + n * sB2BurghStep[w][1];
    for (i = 0; i < ARRAY_COUNT(sB2BurghPod); i++)
    {
        const u8 *p = sB2BurghPod[i];
        if ((p[2] & 1) != from || p[3] != x || p[4] != h || p[5] != z)
            continue;
        if (!from && (p[1] & 15) != w)
            continue;
        if (i == 8 && !BwFlagGet(0x109))    // 0x021eee0a: the cocoon's pod opens with flag 0x109
            continue;
        BW_GIM_LOG("[gim] castelia: pod %d from %d,%d height %d way %d", i, x, z, h, w);
        sB2Burgh.pod = i + 1;
        B2BurghStartScript();
        return TRUE;
    }
    return FALSE;
}

// --- Black 2: Mistralton Gym, Skyla's wind (overlay 94; a/1/2/2, B2_GIM_SKYLA). Objects: 0 the wind,
// 1-17 the fans, 18-19 the chute's gates, 20-22 the gusts' layers (20 calm, 21 rising, 22 the gust).
// Past the start line (wind tile 2) a clock counts the ticks the player is free and off Skyla's floor
// (0x021eee2c): 60 the wind rises (level 1), 120 a gust (level 2, the clock back to 0) - standing on an
// open tile it blows the player south until a barrier (wind tile not 0) or a wall (0x021efcf0); with
// one just south the player only braces (0x021ef294). The chute below Skyla's floor (tile 3) blows the
// player out of the gym (0x021ef754). The clock and the start are kept (Black 2: a gamedata record).
// The sounds (0x021ef358, 0x021ef798, 0x021efaf0): the gust's rush (0x81E) as the player braces, its
// blast (0x81C), and if it blows the player away the camera shakes (0x021c19f4) with 0x818, ending in
// 0x81F / 0x81A; the chute's gates each 0x81D. The wind's loop 0x819 is the zone's ambient sound (the
// field's sound work, released at 0x021eed1c): each tick 0x021f01c0 eases its pitch 16 (a quarter
// semitone) toward the level's (0x021f0284: -256, 128, 256, 768 in 1/64 semitones) - B2SkylaWindSound;
// ours restarts it when its player is free again (other sounds share it). Not done: the layers' fades
// are drawn as shown / hidden (their timing is the ROM's), the brace's actor animation (0x4B; ours faces
// the fans and struggles), the shake's exact values.
#define B2_SKYLA_ZONE 108
static EWRAM_DATA struct
{
    u8 started, level, event, state, fade[2], fadeOut, stop, blow;
    s8 alpha[2];
    u16 count;
    s32 wind, windTo, fan, fanTo;
    s16 bumpX, bumpZ;
    s16 pitch;                          // the wind loop's (0x021f01c0's work +0, 1/64 semitones)
} sB2Skyla = {0};

static struct MusicPlayerInfo *B2SkylaWindPlayer(u16 *song)
{
    *song = BwEngineSong(0x819);
    return *song ? gMPlayTable[gSongTable[*song].ms].info : NULL;
}

static void B2SkylaWindSound(void)      // 0x021f01c0: the loop on, its pitch eased to the level's
{
    static const s16 sPitch[4] = {-256, 128, 256, 768};
    u16 song;
    struct MusicPlayerInfo *mp = B2SkylaWindPlayer(&song);
    s16 to = sPitch[sB2Skyla.level & 3];
    if (!mp)
        return;
    if (sB2Skyla.pitch < to)
        sB2Skyla.pitch = sB2Skyla.pitch + 8 > to ? to : sB2Skyla.pitch + 8;     // 16 a Black tick: 8 a frame
    else if (sB2Skyla.pitch > to)
        sB2Skyla.pitch = sB2Skyla.pitch - 8 < to ? to : sB2Skyla.pitch - 8;
    if (!(mp->status & MUSICPLAYER_STATUS_TRACK))
        PlaySE(song);
    if (mp->songHeader == gSongTable[song].header)
        m4aMPlayPitchControl(mp, TRACKS_ALL, sB2Skyla.pitch * 4);   // ours: 1/256 semitones
}

static void B2SkylaWindStop(void)       // 0x021eed1c: the zone's sound let go
{
    u16 song;
    struct MusicPlayerInfo *mp = B2SkylaWindPlayer(&song);
    if (mp && mp->songHeader == gSongTable[song].header)
        m4aMPlayStop(mp);
}

static u32 B2SkylaWindAt(s32 x, s32 z)
{
    if (x < 0 || z < 0 || x >= 23 || z >= 51)
        return 1;
    return sB2SkylaWind[z][x];
}

static void B2SkylaPlayerTile(s32 *x, s32 *z)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    *x = pl->currentCoords.x - MAP_OFFSET + ox;
    *z = pl->currentCoords.y - MAP_OFFSET + oy;
}

static void B2SkylaLevel(u32 level)     // 0x021ef198: the speeds' targets, the layers
{
    u32 first = 0, n = 0, i;
    sB2Skyla.level = level;
    sB2Skyla.windTo = sB2SkylaWindSpeed[level];
    sB2Skyla.fanTo = sB2SkylaFanSpeed[level];
    switch (level)
    {
    case 0: sB2Skyla.fadeOut = TRUE; break;
    case 1: first = 21, n = 1; break;
    case 2: sB2Skyla.count = 0; BwG3dShow(20, FALSE); first = 22, n = 1; break;
    case 3: first = 21, n = 2; break;
    }
    for (i = 0; i < n; i++)
    {
        BwG3dShow(first + i, TRUE);
        if (sBwG3dAnm[first + i][0].stop)
        {
            BwG3dSetFrame(first + i, 0, 0);
            BwG3dStop(first + i, 0, FALSE);
        }
        sB2Skyla.fade[first + i - 21] = TRUE;
    }
}

static void B2SkylaInit(void)          // 0x021eec80 -> 0x021ef124, 0x021efdb8
{
    static const s32 zero[3] = {0};
    u32 i, c = sB2Skyla.count;
    sB2Skyla.level = c >= 120 ? 2 : c >= 60 ? 1 : 0;
    sB2Skyla.wind = sB2Skyla.windTo = sB2SkylaWindSpeed[sB2Skyla.level];
    sB2Skyla.fan = sB2Skyla.fanTo = sB2SkylaFanSpeed[sB2Skyla.level];
    sB2Skyla.event = sB2Skyla.state = 0;
    sB2Skyla.pitch = 0;
    sB2Skyla.fade[0] = sB2Skyla.fade[1] = sB2Skyla.fadeOut = 0;
    sB2Skyla.alpha[0] = sB2Skyla.alpha[1] = 0;
    BwG3dSetPos(0, zero);
    BwG3dShow(0, TRUE);
    BwG3dPlay(0, 0, FALSE, 0);
    BwG3dSpeed(0, 0, sB2Skyla.wind);
    for (i = 0; i < 17; i++)
    {
        s32 pos[3] = {sB2SkylaFan[i][0] << 16, 0, sB2SkylaFan[i][1] << 16};
        BwG3dSetPos(1 + i, pos);
        BwG3dShow(1 + i, TRUE);
        BwG3dPlay(1 + i, 0, FALSE, 0);
        BwG3dSpeed(1 + i, 0, sB2Skyla.fan);
    }
    for (i = 0; i < 2; i++)
    {
        s32 pos[3] = {sB2SkylaGate[i][0] << 16, 0, sB2SkylaGate[i][1] << 16};
        BwG3dSetPos(18 + i, pos);
        BwG3dShow(18 + i, TRUE);
        BwG3dPlay(18 + i, 0, TRUE, 0);
        BwG3dLoop(18 + i, 0, FALSE);
    }
    for (i = 20; i <= 22; i++)
    {
        BwG3dSetPos(i, zero);
        BwG3dShow(i, i == 20 || (i == 21 && sB2Skyla.level == 1));
        BwG3dPlay(i, 0, FALSE, 0);
    }
}

static s32 B2SkylaEase(s32 v, s32 to, s32 step)   // 0x021f010c / 0x021f015c
{
    if (v < to)
        return v + step > to ? to : v + step;
    return v - step < to ? to : v - step;
}

static void B2SkylaTick(void)          // 0x021eed34: the layers fade, the speeds ease
{
    u32 k, i;
    s32 x, z;
    for (k = 0; k < 2; k++)
    {
        if (sB2Skyla.fade[k])
        {
            sB2Skyla.alpha[k] += 2;
            if (sB2Skyla.alpha[k] > 31)
                sB2Skyla.alpha[k] = 31, sB2Skyla.fade[k] = FALSE;
        }
        if (!sB2Skyla.fadeOut)
            continue;
        if (k == 1)
        {
            if (sB2Skyla.alpha[1] > 0)
                sB2Skyla.alpha[1] -= 2;
            if (sB2Skyla.alpha[1] < 0)
                BwG3dShow(20, TRUE);
        }
        if (k == 0 && sB2Skyla.alpha[1] == 0 && sB2Skyla.alpha[0] > 0)
            sB2Skyla.alpha[0] -= 4;
        if (sB2Skyla.alpha[k] < 0)
        {
            sB2Skyla.alpha[k] = 0;
            BwG3dShow(21 + k, FALSE);
            BwG3dStop(21 + k, 0, TRUE);
            if (k == 0)
                sB2Skyla.fadeOut = FALSE;
        }
    }
    B2SkylaWindSound();
    sB2Skyla.wind = B2SkylaEase(sB2Skyla.wind, sB2Skyla.windTo, 0x260);
    sB2Skyla.fan = B2SkylaEase(sB2Skyla.fan, sB2Skyla.fanTo, 0x300);
    BwG3dSpeed(0, 0, sB2Skyla.wind);
    for (i = 1; i <= 17; i++)
        BwG3dSpeed(i, 0, sB2Skyla.fan);

    // 0x021eee2c, the field's event check: only while the player is free
    if (BwScript_CurrentZone() != B2_SKYLA_ZONE || sB2Skyla.event || ArePlayerFieldControlsLocked() || ScriptContext_IsEnabled())
        return;
    B2SkylaPlayerTile(&x, &z);
    k = B2SkylaWindAt(x, z);
    if (!sB2Skyla.started)
    {
        if (k == 2)
        {
            BW_GIM_LOG("[gim] mistralton: the wind starts (%d,%d)", x, z);
            sB2Skyla.started = TRUE;
        }
        return;
    }
    if (k == 4)
        return;
    if (k == 3)
    {
        sB2Skyla.event = 2;
        return;
    }
    sB2Skyla.count++;
    k = sB2Skyla.count >= 120 ? 2 : sB2Skyla.count >= 60 ? 1 : 0;
    if (k != sB2Skyla.level)
    {
        BW_GIM_LOG("[gim] mistralton: wind level %d at %d,%d", k, x, z);
        B2SkylaLevel(k);
        if (k == 2)
            sB2Skyla.event = 1;
    }
}

// how far the wind blows the player from (x, z) (0x021efcf0): south until a barrier or a wall
static u32 B2SkylaBlowTiles(s32 x, s32 z, bool32 *bump)
{
    s16 ox, oy;
    u32 n = 0;
    BwScript_ZoneOrigin(&ox, &oy);
    *bump = FALSE;
    while (z < 50)
    {
        s32 mx = x - ox + MAP_OFFSET, my = z + 1 - oy + MAP_OFFSET;
        z++;
        if (B2SkylaWindAt(x, z))
            break;
        if (MapGridGetCollisionAt(mx, my) || GetObjectEventIdByXY(mx, my) != OBJECT_EVENTS_COUNT)
        {
            *bump = TRUE;
            break;
        }
        n++;
    }
    return n;
}

static bool8 B2SkylaNative(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    static u8 sMoves[64];
    s32 x, z;
    switch (sB2Skyla.state)
    {
    case 0:
    {
        u32 n = 0, i, blow = 0;
        bool32 bump = FALSE;
        B2SkylaPlayerTile(&x, &z);
        if (sB2Skyla.event == 1 && !B2SkylaWindAt(x, z))
            blow = B2SkylaBlowTiles(x, z, &bump);
        sB2Skyla.bumpX = bump ? x : -1;
        sB2Skyla.bumpZ = z + blow + 1;
        sB2Skyla.blow = blow;
        sMoves[n++] = MOVEMENT_ACTION_FACE_UP;  // the brace (0x021ef394: SE 0x81E with it)
        for (i = 0; i < 4; i++)
            sMoves[n++] = MOVEMENT_ACTION_WALK_IN_PLACE_FAST_UP;
        sMoves[n] = MOVEMENT_ACTION_STEP_END;
        BW_GIM_LOG("[gim] mistralton: %s at %d,%d, blown %d", sB2Skyla.event == 2 ? "chute" : "gust", x, z, blow);
        PlayBwSE(0x81E, SE_M_GUST);
        ScriptMovement_StartObjectMovementScript(LOCALID_PLAYER, pl->mapNum, pl->mapGroup, sMoves);
        sB2Skyla.state = 3;
        return FALSE;
    }
    case 3:                             // the blast (0x81C); blown away: the camera shakes, SE 0x818
    {
        u32 n = 0, i;
        if (!ScriptMovement_IsObjectMovementFinished(LOCALID_PLAYER, pl->mapNum, pl->mapGroup))
            return FALSE;
        PlayBwSE(0x81C, 0);
        if (sB2Skyla.blow)
        {
            static const u16 sShake[8] = {2, 1, 2, 6, 0, 0, 0, 0};   // unverified: Black 2's 0x021c19f4 values
            Web3D_CameraShake(sShake);
            PlayBwSE(0x818, 0);
            sMoves[n++] = MOVEMENT_ACTION_LOCK_FACING_DIRECTION;
            for (i = 0; i < sB2Skyla.blow && n < 60; i++)
                sMoves[n++] = MOVEMENT_ACTION_WALK_FAST_DOWN;
            sMoves[n++] = MOVEMENT_ACTION_UNLOCK_FACING_DIRECTION;
        }
        sMoves[n] = MOVEMENT_ACTION_STEP_END;
        ScriptMovement_StartObjectMovementScript(LOCALID_PLAYER, pl->mapNum, pl->mapGroup, sMoves);
        sB2Skyla.state = 1;
        return FALSE;
    }
    case 1:
        if (!ScriptMovement_IsObjectMovementFinished(LOCALID_PLAYER, pl->mapNum, pl->mapGroup))
            return FALSE;
        if (sB2Skyla.event == 2)
        {
            // the chute: the gates open as the wind carries the player down it, out of the gym
            // (0x021ef799 states 4-9); ours fades out to the gym's door
            const struct WarpEvent *w = &gMapHeader.events->warps[0];
            BwG3dPlay(18, 0, FALSE, 0);
            BwG3dPlay(19, 0, FALSE, 0);
            PlayBwSE(0x81D, SE_M_GUST2);   // 0x021ef9b0 / 0x021ef9ee: each gate as it opens
            SetWarpDestination(w->mapGroup, w->mapNum, w->warpId, -1, -1);
            DoWarp();
            ResetInitialPlayerAvatarState();
            sB2Skyla.event = 0;
            sB2Skyla.state = 2;
            return FALSE;
        }
        if (sB2Skyla.blow)              // 0x021ef51a: where it drops the player (0x81F against something)
            PlayBwSE(sB2Skyla.bumpX >= 0 ? 0x81F : 0x81A, 0);
        if (sB2Skyla.bumpX >= 0)        // 0x021efd4c: blown into a trainer, it turns to the player
        {
            s16 ox, oy;
            u8 id;
            BwScript_ZoneOrigin(&ox, &oy);
            id = GetObjectEventIdByXY(sB2Skyla.bumpX - ox + MAP_OFFSET, sB2Skyla.bumpZ - oy + MAP_OFFSET);
            if (id != OBJECT_EVENTS_COUNT && gObjectEvents[id].trainerType != TRAINER_TYPE_NONE)
                ObjectEventTurn(&gObjectEvents[id], DIR_NORTH);
        }
        sB2Skyla.event = 0;
        return TRUE;
    }
    return FALSE;   // 2: the warp's map load ends the script
}

static void Script_B2Skyla(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, B2SkylaNative);
    ctx->waitAfterCallNative = TRUE;
}

// the field's input (field_control_avatar.c): a gust or the chute waiting, the player at a tile
bool32 BwScript_GimmickEvent(void)
{
    static u8 sBuf[6];
    u32 fn = (u32)(uintptr_t)Script_B2Skyla;
    if (FlagGet(FLAG_PW_DEBUG_NO_CLIP))     // Pokémon World: No Clip: the wind doesn't push you
        return FALSE;
    if (sBwG3dKey != B2_GIM(SKYLA) || !sB2Skyla.event || sB2Skyla.state == 1 || sB2Skyla.state == 3
     || gPlayerAvatar.tileTransitionState == T_TILE_TRANSITION)
        return FALSE;
    sB2Skyla.state = 0;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
    return TRUE;
}

static bool32 B2DraydenPlayerPos(s32 *pos);

bool32 BwScript_GimmickPlayerPos(s32 *pos)
{
    if (sBwG3dKey == B2_GIM(DRAYDEN))
        return B2DraydenPlayerPos(pos);
    if (sBwG3dKey == BW_GIM_MISTRALTON && sBwCannon.flying)
    {
        memcpy(pos, sBwCannon.pos, sizeof(sBwCannon.pos));
        return TRUE;
    }
    if (sBwG3dKey != BW_GIM_NIMBASA || !sBwNimbasa.riding)
        return FALSE;
    memcpy(pos, sBwNimbasa.pos, sizeof(sBwNimbasa.pos));
    return TRUE;
}

// --- Driftveil Gym's lifts (overlay 43) and elevators (overlay 43: the Gym's, model 7; overlay 44: the
// entrance's, zone 98, model 0). A lift's event (0x190) moves it and whoever stands on it a step a
// field tick, with a camera jolt as it starts and stops; the elevators (0x191 / 0x192) carry the player.
// Ours: the heights are drawn (the models', and the people's on them: web3d.c asks for a sprite's height,
// BwScript_GimmickSpriteWorldY); our collision has no heights (Black's 0x021c06c0 gives a lift's area its
// new height), so the tiles stay as the map has them.
// overlay 43 0x021f4480: per lift its area, x, z, width, depth in tiles (its heights A / B: sBwDriftveilLiftY)
static const u8 sBwDriftveilLiftRect[6][4] = {{18, 24, 5, 3}, {18, 20, 5, 3}, {8, 24, 5, 3}, {13, 24, 5, 3}, {8, 20, 5, 3}, {14, 20, 3, 3}};

enum { BW_LIFT_NONE, BW_LIFT_LIFT, BW_LIFT_ELEVATOR, BW_LIFT_ENTRANCE, BW_LIFT_LOOKOUT };

static EWRAM_DATA struct
{
    u8 kind, n, state;
    s32 cur, to, speed;      // the event's work +4, +8, +12
    bool8 paused;            // +24: lift 5 stands (its first way down, 0x021f3fe8)
    bool8 up;                // 0x191 / 0x192: leaving
    bool8 camBound;          // +16 (ov44 +12): the camera followed before 0x18A / 0x18B let it go
    bool8 held;              // the player stands on the elevator, at `cur` (0x021a3044 every tick)
    u16 zone;                // ... in this zone + 1
    u8 riders[5], nRiders;   // +68: who stands on the lift (object event ids)
    u16 pauseTicks;          // +28
    u8 pauseState;           // +30
    u8 partition;            // +64
    // the camera jolt (0x021f41b8 / 0x021f4210, work +32)
    u8 jState, jCount, jMax, jTick;
    s32 jAmp, jAdded;
    bool8 jBound;
} sBwLift;

// The Gym's ground (overlay 43 0x021f36c0): Black's map marks the lifts' and walkways' tiles blocked and
// gives them ground through height regions (0x021c0628): ids 0-7 the walkways at 0x021f4510 (x, z, w,
// d, height in tiles: three levels of the same rows), ids 8-13 the lifts' areas at their state's
// height (0x021c06c0 moves one when its lift has moved). Black walks where a region is at the player's
// height, and its blockers (OBJ 185, sBwBlockers' height) stand at one height only. Ours: the player's
// height (sBwDv.h, tiles), and every frame the tiles of the Gym's floor are walls or not for it.
static const s8 sBwDriftveilFloor[8][5] =
{
    {7, 19, 17, 1, 50}, {7, 23, 17, 1, 50}, {13, 24, 5, 3, 50}, {7, 19, 17, 1, 40},
    {7, 20, 1, 3, 40}, {7, 23, 17, 1, 40}, {7, 19, 6, 1, 30}, {7, 23, 11, 1, 30},
};
static EWRAM_DATA struct
{
    u16 zone;            // zone + 1 h belongs to
    s16 h;
} sBwDv = {0};

static bool32 BwDvIn(const u8 *r, s32 x, s32 z)
{
    return x >= r[0] && x < r[0] + r[2] && z >= r[1] && z < r[1] + r[3];
}

static s16 BwDvLiftH(u32 k)      // a lift's height in tiles (moving: where it is now)
{
    s32 y = sBwLift.kind == BW_LIFT_LIFT && sBwLift.n == k ? sBwLift.cur : sBwDriftveilLiftY[k][BwGimmickWork()[k] ? 1 : 0];
    return (y + 0x8000) >> 16;
}

// is Black tile (x, z) ground at height h (a walkway's or a lift's region)?
static bool32 BwDvGround(s32 x, s32 z, s16 h)
{
    u32 k;
    for (k = 0; k < ARRAY_COUNT(sBwDriftveilFloor); k++)
        if (sBwDriftveilFloor[k][4] == h && BwDvIn((const u8 *)sBwDriftveilFloor[k], x, z))
            return TRUE;
    for (k = 0; k < 6; k++)
        if (BwDvIn(sBwDriftveilLiftRect[k], x, z) && BwDvLiftH(k) == h)
            return TRUE;
    return FALSE;
}

// the bottom's own floor (Clay's room, height -59): Black's map has it open, no region
#define BW_DV_BOTTOM (-59)
static bool32 BwDvOwn(s32 x, s32 z)
{
    const struct MapLayout *l = gMapHeader.mapLayout;
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    x -= ox;
    z -= oy;
    return l != NULL && x >= 0 && z >= 0 && x < l->width && z < l->height && !(l->map[z * l->width + x] & MAPGRID_COLLISION_MASK);
}

// a stopper's height: the lifts' lever posts (at their lift's height A) ride with it (Black: 0x021f3ac0's
// riders); the others stay
static s16 BwDvStopperH(const s16 *a)
{
    u32 k;
    for (k = 0; k < 6; k++)
        if (BwDvIn(sBwDriftveilLiftRect[k], a[3], a[4]) && a[5] == sBwDriftveilLiftY[k][0] >> 16)
            return BwDvLiftH(k);
    return a[5];
}

static s16 BwDvPlayerH(void)
{
    u16 zone = BwScript_CurrentZone();
    if (sBwDv.zone != zone + 1)
    {
        // coming in (the entrance's elevator, a reload): the highest ground under the player
        struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
        s16 ox, oy, h;
        BwScript_ZoneOrigin(&ox, &oy);
        sBwDv.zone = zone + 1;
        sBwDv.h = 50;
        if (pl->currentCoords.y - MAP_OFFSET + oy < 19)      // in Clay's room: lift 5 is down there too
        {
            sBwDv.h = BW_DV_BOTTOM;
            BwGimmickWork()[5] = BwGimmickWork()[6] = 1;
            BwG3dDriftveilLiftEnd(5);
            return sBwDv.h;
        }
        for (h = 60; h >= -60; h--)
            if (BwDvGround(pl->currentCoords.x - MAP_OFFSET + ox, pl->currentCoords.y - MAP_OFFSET + oy, h))
            {
                sBwDv.h = h;
                break;
            }
    }
    return sBwDv.h;
}

static void BwDriftveilCollision(void)
{
    s16 ox, oy, h = BwDvPlayerH();
    s32 x, z;
    u32 i, k;
    BwScript_ZoneOrigin(&ox, &oy);
    if (sBwLift.kind == BW_LIFT_LIFT)            // riding: the lift's height
        for (k = 0; k < sBwLift.nRiders; k++)
            if (sBwLift.riders[k] == gPlayerAvatar.objectEventId)
                sBwDv.h = h = BwDvLiftH(sBwLift.n);
    // the stoppers (OBJ 185, and OBJ 0 with no script: unverified that Black draws nothing for those
    // three) are walls below: their objects (23, converted as people) would take the map's object slots
    // (16) from the Gym's trainers - they never come into view (their templates off the map) and the
    // ones in view go. The others are in the player's way at the player's height only (an elevation
    // the player is never at, else ours)
    for (i = 0; i < ARRAY_COUNT(sBwDriftveilActors); i++)
    {
        const s16 *a = sBwDriftveilActors[i];
        u8 lid = LocalIdOf(a[0]);
        if (!lid)
            continue;
        if (a[1] == 185 || (a[1] == 0 && a[2] == 2000))
        {
            for (k = 0; k < OBJECT_EVENT_TEMPLATES_COUNT; k++)
                if (gSaveBlock1Ptr->objectEventTemplates[k].localId == lid)
                    gSaveBlock1Ptr->objectEventTemplates[k].x = -0x400;
            RemoveObjectEventByLocalIdAndMap(lid, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
        }
        else if (a[3] >= 7 && a[3] <= 23 && a[4] >= 19 && a[4] <= 26)   // on the lifts' floor (not Clay)
        {
            struct ObjectEvent *o = ActorObject(a[0]);
            if (o && o != &gObjectEvents[gPlayerAvatar.objectEventId])
                o->currentElevation = o->previousElevation = a[5] == h ? 3 : 14;
        }
    }
    for (z = 19; z <= 26; z++)
        for (x = 7; x <= 23; x++)
        {
            bool32 wall = !BwDvGround(x, z, h) && !(h == BW_DV_BOTTOM && BwDvOwn(x, z));
            for (i = 0; i < ARRAY_COUNT(sBwDriftveilActors) && !wall; i++)
            {
                const s16 *a = sBwDriftveilActors[i];      // a stopper (the scripts never remove them)
                if ((a[1] == 185 || (a[1] == 0 && a[2] == 2000)) && a[3] == x && a[4] == z && BwDvStopperH(a) == h)
                    wall = TRUE;
            }
            MapGridSetMetatileImpassabilityAt(x - ox + MAP_OFFSET, z - oy + MAP_OFFSET, wall);
        }
    {
        static EWRAM_DATA s16 sLast[3] = {0};
        struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
        if (sLast[0] != pl->currentCoords.x || sLast[1] != pl->currentCoords.y || sLast[2] != h)
        {
            sLast[0] = pl->currentCoords.x;
            sLast[1] = pl->currentCoords.y;
            sLast[2] = h;
            BW_GIM_LOG("[gim] driftveil: player at %d,%d (origin %d,%d) height %d", pl->currentCoords.x - MAP_OFFSET,
                       pl->currentCoords.y - MAP_OFFSET, ox, oy, h);
        }
    }
}

// two of the Gym's controls share a tile: lift 3's levers (13 / 17, 24, heights 30 / 40) and the entrance
// elevator's (height 50, listed after them)
const struct BgEvent *BwScript_GimmickBgEvent(const struct BgEvent *bg)
{
    const struct MapEvents *ev = gMapHeader.events;
    s32 i;
    if (bg == NULL || BW_B2 || sBwG3dKey != BW_GIM_DRIFTVEIL || BwDvPlayerH() != 50)
        return bg;
    for (i = ev->bgEventCount - 1; i >= 0; i--)
        if (ev->bgEvents[i].x == bg->x && ev->bgEvents[i].y == bg->y)
            return &ev->bgEvents[i];
    return bg;
}

static void BwLiftHold(u32 obj, s32 y)   // 0x18A / 0x18B
{
    s32 pos[3];
    if (!BW_B2 && obj == 7)              // coming into the Gym: Black clears the lifts' states; the player's height
    {
        u32 i;
        memset(BwGimmickWork(), 0, 7 * sizeof(u32));
        for (i = 0; i < 6; i++)
            BwG3dDriftveilLiftEnd(i);
        sBwDv.zone = BwScript_CurrentZone() + 1;
        sBwDv.h = 50;
    }
    memset(&sBwLift, 0, sizeof(sBwLift));
    sBwLift.camBound = Web3D_CameraFollows();
    Web3D_CameraBind(FALSE);
    if (obj < sBwG3d.objs)
    {
        memcpy(pos, sBwG3d.o[obj].pos, sizeof(pos));
        pos[1] = y;
        BwG3dSetPos(obj, pos);
    }
    sBwLift.cur = y;
    sBwLift.held = TRUE;
    sBwLift.zone = BwScript_CurrentZone() + 1;
}

// Black 2's Driftveil entrance (overlay 97): lift obj held at the bottom (-5), the player on it; the
// second lift carries the actor standing at (7, 4) (0x021eee0c / 0x021ef064)
static void B2ClayLiftHold(u32 obj)
{
    s16 ox, oy;
    u8 id;
    BwLiftHold(obj, -5 << 16);
    sBwLift.n = obj;
    if (sBwG3dKey == B2_GIM(CLAY_ENTRANCE))
    {
        BwG3dShow(0, obj == 0);
        BwG3dShow(1, obj == 1);
    }
    if (obj != 1)
        return;
    BwScript_ZoneOrigin(&ox, &oy);
    id = GetObjectEventIdByXY(7 - ox + MAP_OFFSET, 4 - oy + MAP_OFFSET);
    if (id != OBJECT_EVENTS_COUNT)
        sBwLift.riders[sBwLift.nRiders++] = id;
}

// Black 2's Driftveil entrance (overlay 97 0x021eec80): two lifts at (7.5, 0, 4.5) tiles (0x021ef178,
// 0x021ef184), the second hidden; their clip looping, stopped at frame 0 (0x021ef0cc). Var 0x4000 1: the
// second shown, its clip running
static void B2ClayEntranceInit(void)
{
    static const s32 sPos[3] = {0x78000, 0, 0x48000};
    u32 j, held = sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1 ? sBwLift.n : 0;
    for (j = 0; j < 2; j++)
    {
        BwG3dSetPos(j, sPos);
        BwG3dPlay(j, 0, TRUE, 0);
    }
    BwG3dShow(1, FALSE);
    if (BwVarGet(0x4000) == 1)
    {
        BwG3dShow(0, FALSE);
        BwG3dShow(1, TRUE);
        BwG3dStop(1, 0, FALSE);
    }
    if (held == 1)                    // 0x187(1) before the models were made
    {
        BwG3dShow(0, FALSE);
        BwG3dShow(1, TRUE);
    }
    BwLiftHeldModel(held);
}

static void B2ClayLiftRide(u16 n)   // 0x18E
{
    bool32 leave = n == 1;
    u32 obj = n == 2;
    if (!leave && !(sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1 && sBwLift.n == obj))
        B2ClayLiftHold(obj);          // (0x187 normally held it already)
    {
        bool8 bound = sBwLift.camBound;
        u8 riders[5], nRiders = sBwLift.nRiders;
        memcpy(riders, sBwLift.riders, sizeof(riders));
        memset(&sBwLift, 0, sizeof(sBwLift));
        sBwLift.kind = BW_LIFT_ENTRANCE;
        sBwLift.n = obj;
        sBwLift.up = leave;
        sBwLift.camBound = bound;
        if (!leave)
        {
            memcpy(sBwLift.riders, riders, sizeof(riders));
            sBwLift.nRiders = nRiders;
        }
        sBwLift.cur = leave ? 0 : -5 << 16;
        sBwLift.to = leave ? -5 << 16 : 0;
        sBwLift.speed = leave ? -0x2000 : 0x2000;
        sBwLift.held = TRUE;
        sBwLift.zone = BwScript_CurrentZone() + 1;
        BwG3dWaitFor(BW_G3D_LIFT, obj, 0, 0);
    }
}

// --- Black 2: Opelucid Gym, Drayden's dragon (overlay 99; a/1/6/0, B2_GIM_DRAYDEN). Objects: 0 the dragon
// (clips 0-3 its body, 4 / 5 its arrows' textures: 4 none lit, 5 a set by frame), 1-4 the parts the
// trainers ride (2 the lower hands, 3 the upper, 4 Drayden's perch). The dragon's head stops at eight
// places: level 0 by the rail (15, 28), levels 1 and 2 middle, left, right, level 3 by Drayden; its
// record (Black 2: gamedata record 10; ours: vars 0x41F0-0x41F5, which Black 2 never uses) keeps the
// level, the place (0 left, 1 right, 2 middle) and each object's frame. Stepping on an arrow (the
// zone's triggers, vars 0x4000-0x4003 open them) runs 0x2A5 (way): the dragon's clips run from frame
// to frame (sB2DraydenRun) and the player rides along its path (a/1/6/0 files 21-26: the rider's place
// per frame), the trainers on the hands along theirs. Each level up opens once its trainer is beaten
// and the dragon has roared (0x2A7: var 0x40CF + level to 2).
// Ours: the player and the riders go tile by tile with their sprites offset between; the stops' ground
// (the map's for levels 0-1, Black 2's added regions for 2-3, 0x021eeee4) is walkable only at the stop
// the head is at (Black 2's collision has heights). The ride's sounds and the camera's jolt follow
// Black 2's timing (B2DraydenRideSounds). Not done: the camera held still on the climb from the middle
// (0x021ef758 sets the camera's mode 0x2A for a while), and what 0x2A8 / 0x2A9 stop and restart (a9
// 0x0203a15c(0x15, ...): started with the Gym, stopped for the badge's fanfare - an ambient effect).
#define B2_DR_VAR 0x41F0        // level | place << 8 | 0x8000 once set; 0x41F1 + n: object n's frame
static EWRAM_DATA struct
{
    u8 state, way, lv, pl, roar;
    bool8 riding, placed;
    u16 tick;
    s32 frame[3], to[3];         // the channels: 0 the dragon and the player, 1 / 2 the riders
    s32 ppos[3];                 // the riding player's place (fx32 world)
    s32 riderY[7];               // actors 2-6: their height (fx32)
    u16 lastStop;
} sB2Dr = {0};

// the stops: level, place -> the head's place (tiles) and height; their ground as rects (x, z, w, d)
static const u8 sB2DraydenStop[8][2] = {{0, 2}, {1, 0}, {1, 1}, {1, 2}, {2, 0}, {2, 1}, {2, 2}, {3, 2}};
static const u8 sB2DraydenStopRect[8][3][4] =
{
    {{14, 26, 3, 5}},                                   // level 0: the map's
    {{3, 14, 3, 5}, {4, 13, 1, 1}},                     // level 1 left
    {{17, 13, 3, 6}, {18, 13, 1, 1}},                   // level 1 right
    {{10, 18, 3, 5}, {11, 17, 1, 1}},                   // level 1 middle
};
static const u8 sB2DraydenStopRegion[8] = {0, 0, 0, 0, 6, 3, 0, 9};   // levels 2-3: their regions (3 each)

static s32 B2DraydenStopOf(u32 lv, u32 pl)
{
    u32 i;
    for (i = 0; i < 8; i++)
        if (sB2DraydenStop[i][0] == lv && sB2DraydenStop[i][1] == pl)
            return i;
    return 0;
}

static bool32 B2DraydenInStop(u32 stop, s32 x, s32 z)
{
    u32 k;
    if (stop >= 4)
    {
        for (k = 0; k < 3; k++)
        {
            const u8 *r = sB2DraydenRegion[sB2DraydenStopRegion[stop] + k];
            if (x >= r[0] && x < r[0] + r[2] && z >= r[1] && z < r[1] + r[3])
                return TRUE;
        }
        return FALSE;
    }
    for (k = 0; k < 3; k++)
    {
        const u8 *r = sB2DraydenStopRect[stop][k];
        if (r[2] && x >= r[0] && x < r[0] + r[2] && z >= r[1] && z < r[1] + r[3])
            return TRUE;
    }
    return FALSE;
}

static u16 B2DraydenRecord(void)
{
    u16 v = BwVarGet(B2_DR_VAR);
    if (!(v & 0x8000))                // a new record: level 0, the middle (the arrows' table has none else)
    {
        u32 i;
        v = 0x8000 | 2 << 8;
        BwVarSet(B2_DR_VAR, v);
        for (i = 0; i < 5; i++)
            BwVarSet(B2_DR_VAR + 1 + i, 0);
    }
    return v;
}

// the rider's place on path p at frame f, from object obj's (fx32 world)
static void B2DraydenAt(u32 p, s32 f, u32 obj, s32 *pos)
{
    u32 i;
    if (f < 0)
        f = 0;
    if (f >= sB2DraydenPathLen[p])
        f = sB2DraydenPathLen[p] - 1;
    for (i = 0; i < 3; i++)
        pos[i] = (sB2DraydenPath[p][f][i] << 9) + sB2DraydenPos[obj][i];
}

static void B2DraydenSetFrame(u32 obj, s32 f)   // all the object's clips (the dragon: its body's)
{
    u32 j, n = obj == 0 ? 4 : BW_GIM_MAX_ANIMS;
    for (j = 0; j < n; j++)
        if (BwG3dHas(obj, j))
            BwG3dPlay(obj, j, TRUE, f << 12);
}

static bool32 B2DraydenBeaten(u16 t)   // 0x02155038: a trainer beaten (Black 2's trainer flags)
{
    return t < BW_TR_COUNT && FlagGet(GetTrainerFlagId(BW_TR_START + t));
}

static u32 B2DraydenArrowSet(void)     // 0x021eef64
{
    u16 v = B2DraydenRecord();
    u32 lv = v & 0xFF, pl = (v >> 8) & 0x7F, open = 0;
    if (lv > 3 || pl > 2)
        return 0;
    if (lv == 0)                       // 0x021eef98 / 0x021eefc4 / 0x021ef000: roared and its trainer beaten
        open = BwVarGet(0x40CF) == 2 && B2DraydenBeaten(0x17D);
    else if (lv == 1)
        open = BwVarGet(0x40D0) == 2 && (B2DraydenBeaten(0x17E) || B2DraydenBeaten(0x17F));
    else if (lv == 2)
        open = BwVarGet(0x40D1) == 2 && (B2DraydenBeaten(0x180) || B2DraydenBeaten(0x181));
    return sB2DraydenArrows[lv][pl][open];
}

static void B2DraydenArrowsSet(void)   // 0x021ef04c (and 0x021eee6c: the arrows' texture)
{
    static const u8 sOpen[9] = {0, 15, 14, 3, 12, 4, 8, 2, 1};   // bits: up, down, left, right
    u32 a = B2DraydenArrowSet(), i;
    for (i = 0; i < 4; i++)
        BwVarSet(0x4000 + i, (sOpen[a] >> i) & 1);
    BwG3dValid(0, 4, FALSE);
    BwG3dPlay(0, 5, TRUE, a << 12);
}

static void B2DraydenRiderPlace(u32 actor, u32 p, s32 f, u32 obj, bool32 snap)
{
    struct ObjectEvent *o = ActorObject(actor);
    s32 pos[3];
    s16 ox, oy;
    if (actor < 2 || actor > 6)
        return;
    B2DraydenAt(p, f, obj, pos);
    sB2Dr.riderY[actor] = pos[1];
    BwScript_ZoneOrigin(&ox, &oy);
    if (snap)                          // off screen too: where it's made again (Black 2 keeps its people)
        SetObjEventTemplateCoords(LocalIdOf(actor), (pos[0] >> 16) - ox, (pos[2] >> 16) - oy);
    if (!o)
        return;
    if (o->currentCoords.x != (pos[0] >> 16) - ox + MAP_OFFSET || o->currentCoords.y != (pos[2] >> 16) - oy + MAP_OFFSET)
        MoveObjectEventToMapCoords(o, (pos[0] >> 16) - ox + MAP_OFFSET, (pos[2] >> 16) - oy + MAP_OFFSET);
    gSprites[o->spriteId].x2 = snap ? 0 : ((pos[0] & 0xFFFF) - 0x8000) >> 12;
    gSprites[o->spriteId].y2 = snap ? 0 : ((pos[2] & 0xFFFF) - 0x8000) >> 12;
}

// the riders where their objects' frames have them (Black 2 keeps its people's places in the save)
static void B2DraydenPlaceRiders(void)
{
    static const u8 sRider[5][3] = {{2, 1, 2}, {3, 2, 2}, {5, 3, 3}, {4, 4, 3}, {6, 5, 4}};   // actor, path, object
    u32 i;
    for (i = 0; i < 5; i++)
        B2DraydenRiderPlace(sRider[i][0], sRider[i][1], BwVarGet(B2_DR_VAR + 1 + sRider[i][2]), sRider[i][2], TRUE);
}

static void B2DraydenCollision(void)   // the stops' ground: the rail's (level 0) and the head's
{
    u16 v = B2DraydenRecord();
    u32 stop = B2DraydenStopOf(v & 0xFF, (v >> 8) & 0x7F), s;
    s16 ox, oy;
    s32 x, z;
    BwScript_ZoneOrigin(&ox, &oy);
    for (s = 1; s < 8; s++)
        for (z = 10; z < 32; z++)
            for (x = 0; x < 32; x++)
                if (B2DraydenInStop(s, x, z) && !B2DraydenInStop(0, x, z))
                    MapGridSetMetatileImpassabilityAt(x - ox + MAP_OFFSET, z - oy + MAP_OFFSET, !B2DraydenInStop(stop, x, z));
    sB2Dr.lastStop = stop + 1;
}

// the head's ground as the map has it now (a warp loads the map again after the zone's first tick)
static bool32 B2DraydenGroundSet(u32 stop)
{
    s16 ox, oy;
    const u8 *r = stop >= 4 ? sB2DraydenRegion[sB2DraydenStopRegion[stop]] : sB2DraydenStopRect[stop][0];
    if (stop == 0)
        return TRUE;
    BwScript_ZoneOrigin(&ox, &oy);
    return !MapGridGetCollisionAt(r[0] + 1 - ox + MAP_OFFSET, r[1] + 1 - oy + MAP_OFFSET);
}

static void B2DraydenInit(void)        // 0x021eec98 -> 0x021eed44, 0x021eee6c
{
    u32 i;
    B2DraydenRecord();
    for (i = 0; i < 5; i++)
    {
        BwG3dSetPos(i, sB2DraydenPos[i]);
        B2DraydenSetFrame(i, BwVarGet(B2_DR_VAR + 1 + i));
    }
    B2DraydenArrowsSet();
    sB2Dr.riding = FALSE;
    sB2Dr.placed = FALSE;
    sB2Dr.lastStop = 0;
}

static void B2DraydenTick(void)
{
    if (BwScript_CurrentZone() != 121)
        return;
    if (!sB2Dr.placed)                 // once the people are made
    {
        sB2Dr.placed = TRUE;
        B2DraydenPlaceRiders();
    }
    if (!sB2Dr.riding)
    {
        u16 v = B2DraydenRecord();
        u32 stop = B2DraydenStopOf(v & 0xFF, (v >> 8) & 0x7F);
        if (sB2Dr.lastStop != stop + 1 || !B2DraydenGroundSet(stop))
            B2DraydenCollision();
    }
}

static void B2DraydenRide(u16 way)     // 0x021ef194
{
    u16 v = B2DraydenRecord();
    memset(&sB2Dr.frame, 0, sizeof(sB2Dr.frame));
    sB2Dr.lv = v & 0xFF;
    sB2Dr.pl = (v >> 8) & 0x7F;
    sB2Dr.way = way;
    sB2Dr.state = 0;
    sB2Dr.roar = 0;
    sB2Dr.tick = 0;
    BW_GIM_LOG("[gim] opelucid: the dragon at level %d place %d goes way %d", sB2Dr.lv, sB2Dr.pl, way);
    BwG3dWaitFor(BW_G3D_DRAGON, 0, 0, 0);
}

static void B2DraydenRoar(u16 n)       // 0x021ef210
{
    sB2Dr.state = 10;
    sB2Dr.roar = n;
    sB2Dr.tick = 0;
    BwG3dWaitFor(BW_G3D_DRAGON, 0, 0, 0);
}

static void B2DraydenPlayerAt(const s32 *pos)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy;
    s32 x, z;
    BwScript_ZoneOrigin(&ox, &oy);
    x = (pos[0] >> 16) - ox + MAP_OFFSET;
    z = (pos[2] >> 16) - oy + MAP_OFFSET;
    if (pl->currentCoords.x != x || pl->currentCoords.y != z)
    {
        s32 cx = gSaveBlock1Ptr->pos.x, cy = gSaveBlock1Ptr->pos.y;
        BwFieldCameraTo(pos, &cx, &cy);
        MoveObjectEventToMapCoords(pl, x, z);
    }
    memcpy(sB2Dr.ppos, pos, sizeof(sB2Dr.ppos));
    gSprites[pl->spriteId].x2 = ((pos[0] & 0xFFFF) - 0x8000) >> 12;
    gSprites[pl->spriteId].y2 = ((pos[2] & 0xFFFF) - 0x8000) >> 12;
}

// the ride's sounds and jolt, counted back from the dragon's run's end (L ticks: its frames)
static void B2DraydenRideSounds(const u8 *st)
{
    const s16 *r = sB2DraydenRun[st[0]];
    s32 len = r[2] >= r[1] ? r[2] - r[1] : r[1] - r[2], t = sB2Dr.tick;
    bool32 upMiddle = sB2Dr.way == 0 && sB2Dr.pl == 2;
    if (upMiddle)                      // 0x021ef758: up from the middle, the long climb
    {
        if (t == len - 90)
            BwGimSE(BW_GIM_SE_STOP, 0), PlayBwSE(0x888, 0);
        if (t == len - 70)
            PlayBwSE(0x889, 0);
    }
    if (!st[8])                        // 0x021ef860: a ride without the jolt: it sets down
    {
        if (t == len - 5)
            BwGimSE(BW_GIM_SE_STOP, 0), PlayBwSE(0x888, 0);
        return;
    }
    if (t == len - 12)                 // with it: the thud, then the camera shakes (0x021ef81c)
        BwGimSE(BW_GIM_SE_STOP, 0), PlayBwSE(0x88A, 0);
    if (t == len - 15 && !upMiddle)
    {
        // Black 2's field camera shake (0x021c19f4: 1, 2, 4 swings, 3 ticks each); ours: EVCameraShake's
        static const u16 sJolt[8] = {1, 2, 3, 4, 0, 0, 0, 0};
        Web3D_CameraShake(sJolt);
    }
}

// a field tick of the ride (0x021ef258) or the roar (0x021efa7c); TRUE while it runs
static bool32 B2DraydenStep(void)
{
    const u8 *st = sB2DraydenStep[sB2Dr.lv & 3][sB2Dr.pl % 3][sB2Dr.way & 3];
    u32 c;
    if (sB2Dr.state >= 10)             // the roar: arrows' clip from frame 9 (29 for the upper levels)
    {
        if (sB2Dr.state == 10)
        {
            PlayBwSE(0x88C, 0);
            BwG3dValid(0, 4, FALSE);
            BwG3dPlay(0, 5, FALSE, (9 << 12) + (sB2Dr.roar ? 5 << 14 : 0));
            sB2Dr.state = 11;
            return TRUE;
        }
        if (++sB2Dr.tick < (sB2Dr.roar ? 20 : 16))
            return TRUE;
        BwG3dStop(0, 5, TRUE);
        BwVarSet(0x40CF + sB2Dr.roar, 2);
        B2DraydenArrowsSet();
        if (sB2Dr.state == 12)         // after a ride: its end
        {
            sB2Dr.state = 3;
            return TRUE;
        }
        return FALSE;
    }
    switch (sB2Dr.state)
    {
    case 0:                            // 0x021ef340: the arrows go dark, the clips at their first frames
        BwG3dValid(0, 4, TRUE);
        BwG3dValid(0, 5, FALSE);
        for (c = 0; c < 3; c++)
        {
            const s16 *r = sB2DraydenRun[c == 0 ? st[0] : c == 1 ? st[2] : st[4]];
            if (c && !st[5 + c])
                continue;
            sB2Dr.frame[c] = r[1];
            sB2Dr.to[c] = r[2];
        }
        sB2Dr.riding = TRUE;
        sB2Dr.state = 1;
        // fall through
    case 1:
    {
        bool32 more = FALSE;
        sB2Dr.tick++;
        if (sB2Dr.tick == 5)           // 0x021ef730
            PlayBwSE(0x886, 0);
        if (sB2Dr.tick == 10)
            PlayBwSE(0x887, 0);
        B2DraydenRideSounds(st);
        for (c = 0; c < 3; c++)
        {
            u32 run = c == 0 ? st[0] : c == 1 ? st[2] : st[4], obj = c == 0 ? 0 : st[1];
            const s16 *r = sB2DraydenRun[run];
            s32 pos[3], d = r[2] >= r[1] ? 1 : -1;
            if (c && !st[5 + c])
                continue;
            if (sB2Dr.frame[c] == sB2Dr.to[c] + d)
                continue;
            B2DraydenSetFrame(obj, sB2Dr.frame[c]);
            if (c == 0)
            {
                B2DraydenAt(r[0], sB2Dr.frame[c] + d, 0, pos);
                B2DraydenPlayerAt(pos);
            }
            else
            {
                B2DraydenRiderPlace(c == 1 ? st[3] : st[5], r[0], sB2Dr.frame[c] + d, obj, FALSE);
            }
            sB2Dr.frame[c] += d;
            more = TRUE;
        }
        if (more)
            break;
        sB2Dr.state = 2;
        break;
    }
    case 2:                            // there: the riders on their tiles; a roar if a hand's trainer is beaten
    {
        struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
        gSprites[pl->spriteId].x2 = gSprites[pl->spriteId].y2 = 0;
        sB2Dr.riding = FALSE;
        // the record first (0x021efa20 runs at state 3; the roar's arrows need the new place)
        {
            u16 v = B2DraydenRecord();
            u32 lv = v & 0xFF, plc = (v >> 8) & 0x7F;
            if (sB2Dr.way == 0)
                lv++;
            else if (sB2Dr.way == 1)
                lv--;
            else if (sB2Dr.way == 2)
                plc = plc == 2 ? 0 : 2;
            else
                plc = plc == 2 ? 1 : 2;
            BwVarSet(B2_DR_VAR, 0x8000 | (lv & 0xFF) | plc << 8);
            BwVarSet(B2_DR_VAR + 1, sB2Dr.to[0]);   // 0x021ef614: the objects' frames kept
            if (st[6] || st[7])
                BwVarSet(B2_DR_VAR + 1 + st[1], sB2Dr.to[st[6] ? 1 : 2]);
            BW_GIM_LOG("[gim] opelucid: the dragon now at level %d place %d", lv, plc);
        }
        B2DraydenPlaceRiders();
        B2DraydenCollision();
        if (BwVarGet(0x40D0) == 1 || BwVarGet(0x40D1) == 1)
        {
            sB2Dr.roar = BwVarGet(0x40D0) == 1 ? 1 : 2;
            sB2Dr.state = 10;
            sB2Dr.tick = 0;
            B2DraydenStep();
            sB2Dr.state = 12;
            break;
        }
        PlayBwSE(0x88C, 0);
        sB2Dr.state = 3;
        break;
    }
    case 3:
        B2DraydenArrowsSet();
        return FALSE;
    }
    return TRUE;
}

static bool32 B2DraydenPlayerPos(s32 *pos)
{
    if (!sB2Dr.riding)
        return FALSE;
    memcpy(pos, sB2Dr.ppos, sizeof(sB2Dr.ppos));
    return TRUE;
}

static bool32 B2DraydenSpriteY(const struct Sprite *sprite, s32 *y)
{
    static const u8 sStopH[8] = {6, 22, 22, 22, 46, 46, 46, 57};
    u32 i;
    s16 ox, oy;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && &gSprites[gObjectEvents[i].spriteId] == sprite)
            break;
    if (i == OBJECT_EVENTS_COUNT)
        return FALSE;
    if (i == gPlayerAvatar.objectEventId)
    {
        u16 v;
        s32 x, z;
        if (sB2Dr.riding)
        {
            *y = sB2Dr.ppos[1];
            return TRUE;
        }
        v = B2DraydenRecord();
        BwScript_ZoneOrigin(&ox, &oy);
        x = gObjectEvents[i].currentCoords.x - MAP_OFFSET + ox;
        z = gObjectEvents[i].currentCoords.y - MAP_OFFSET + oy;
        {
            u32 stop = B2DraydenStopOf(v & 0xFF, (v >> 8) & 0x7F);
            if (B2DraydenInStop(stop, x, z))
            {
                *y = sStopH[stop] << 16;
                return TRUE;
            }
            if (B2DraydenInStop(0, x, z))
            {
                *y = sStopH[0] << 16;
                return TRUE;
            }
        }
        return FALSE;
    }
    for (i = 2; i <= 6; i++)
    {
        struct ObjectEvent *o = ActorObject(i);
        if (o && &gSprites[o->spriteId] == sprite && sB2Dr.placed)
        {
            *y = sB2Dr.riderY[i];
            return TRUE;
        }
    }
    return FALSE;
}

// --- Black 2: Humilau Gym, Marlon's lily pads (overlay 101; a/2/7/6, B2_GIM_MARLON). Objects 0-10 the pads
// (3 by 3 tiles, floating a quarter tile down), 11-20 the water, 21 / 22 Marlon's splash (0x2A2 / 0x2A3).
// Walking from a pad's boarding place (sB2MarlonEntry: a dock tile beside a pad's edge) the way it floats,
// you step on and it floats on until its reach (0x021ef7bc: the middle goes reach - 3 tiles) or a pad in the
// way, which it bumps and pushes on to where it would have stopped (0x021efa04). Only the pad you're on can
// be walked on (Black 2 adds its ground as a plus, 0x021f01d4 / 0x021f0254, and takes it away once you're
// off, 0x021eed00 -> 0x021f0194). The pads' places are the Gym's work (Black 2's gimmick work 0x26; ours
// BwGimmickWork(), both kept until you leave); once you've ridden back from Marlon's pad (entry 3) the Gym
// starts with the second set (save 0x26 -> ours B2 var 0x41EF, which Black 2 never uses).
// Each step on, across or off a pad sways it (its clip 1, 0x021efcb4) with SE 0x87D; floating, it sinks
// as it sets off and bobs on (0x021ef8ac: half a tile down over 9 ticks, then 3/16 of a tile every 12).
#define B2_MARLON_RODE_BACK 0x41EF
static EWRAM_DATA struct
{
    u8 state, entry, pad, other, way;
    u8 left, otherLeft, sub;
    s8 dx, dz;
    s32 from[3], ofrom[3];
    u16 t;                  // ticks afloat (the bob)
    u8 swaying;             // the pad + 1 playing its sway
    s16 lastX, lastZ;       // the player's tile, for the steps on the pad
} sB2Mar = {0};

static u32 *B2MarlonWork(void)       // [0-10] the pads' middles (x | z << 8 | set), [11] the pad you're on + 1
{
    u32 *w = BwGimmickWork();
    if (!w[0])
    {
        u32 i, set = BwVarGet(B2_MARLON_RODE_BACK) == 1;
        for (i = 0; i < 11; i++)
            w[i] = sB2MarlonPad[set][i][0] | sB2MarlonPad[set][i][1] << 8 | 0x10000;
        w[11] = 0;
    }
    return w;
}

static void B2MarlonPadPos(u32 pad, s32 *pos)
{
    u32 v = B2MarlonWork()[pad];
    pos[0] = ((v & 0xFF) << 16) + 0x8000;
    pos[1] = -0x4000;
    pos[2] = (((v >> 8) & 0xFF) << 16) + 0x8000;
}

static s32 B2MarlonPadAt(s32 x, s32 z)   // 0x021ef630: the pad whose middle is there, or -1
{
    u32 i, *w = B2MarlonWork();
    for (i = 0; i < 11; i++)
        if ((s32)(w[i] & 0xFF) == x && (s32)((w[i] >> 8) & 0xFF) == z)
            return i;
    return -1;
}

static bool32 B2MarlonOnPad(u32 pad, s32 x, s32 z)   // its plus
{
    u32 v = B2MarlonWork()[pad];
    s32 cx = v & 0xFF, cz = (v >> 8) & 0xFF;
    return (x == cx && abs(z - cz) <= 1) || (z == cz && abs(x - cx) <= 1);
}

static void B2MarlonGround(u32 pad, bool32 on)   // 0x021f0254 / 0x021f0194
{
    u32 v = B2MarlonWork()[pad];
    s32 cx = v & 0xFF, cz = (v >> 8) & 0xFF, k;
    s16 ox, oy;
    static const s8 sPlus[5][2] = {{0, 0}, {0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    BwScript_ZoneOrigin(&ox, &oy);
    for (k = 0; k < 5; k++)
        MapGridSetMetatileImpassabilityAt(cx + sPlus[k][0] - ox + MAP_OFFSET, cz + sPlus[k][1] - oy + MAP_OFFSET, !on);
}

static void B2MarlonPlayerTile(s32 *x, s32 *z)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    *x = pl->currentCoords.x - MAP_OFFSET + ox;
    *z = pl->currentCoords.y - MAP_OFFSET + oy;
}

static void B2MarlonInit(void)       // 0x021eef6c
{
    u32 i;
    s32 pos[3] = {0, -0x4000, 0};
    for (i = 0; i < 11; i++)
    {
        s32 p[3];
        B2MarlonPadPos(i, p);
        BwG3dSetPos(i, p);
        BwG3dPlay(i, 0, FALSE, 0);   // swaying, looped
        BwG3dLoop(i, 0, TRUE);
        if (BwG3dHas(i, 1))
            BwG3dValid(i, 1, FALSE);
    }
    for (i = 11; i < 21; i++)        // the water, at the pads' height
    {
        u32 j;
        BwG3dSetPos(i, pos);
        for (j = 0; j < 2; j++)
            if (BwG3dHas(i, j))
            {
                BwG3dPlay(i, j, FALSE, 0);
                BwG3dLoop(i, j, TRUE);
            }
    }
    BwG3dShow(21, FALSE);
    BwG3dShow(22, FALSE);
    if (B2MarlonWork()[11])          // back from a battle on a pad: its ground again
        B2MarlonGround(B2MarlonWork()[11] - 1, TRUE);
}

static void B2MarlonSway(u32 pad)    // 0x021efcb4: the pad's clip 1 from its start, and its creak
{
    if (sB2Mar.swaying && sB2Mar.swaying - 1 != pad)
        BwG3dValid(sB2Mar.swaying - 1, 1, FALSE);
    if (BwG3dHas(pad, 1))
    {
        BwG3dValid(pad, 1, TRUE);
        BwG3dPlay(pad, 1, FALSE, 0);
        BwG3dLoop(pad, 1, FALSE);
        sB2Mar.swaying = pad + 1;
    }
    PlayBwSE(0x87D, 0);
}

static void B2MarlonTick(void)       // 0x021eed00: a step on the pad sways it; off it, its ground goes
{
    u32 *w;
    s32 x, z;
    if (BwScript_CurrentZone() != 473)
        return;
    if (sB2Mar.swaying && BwG3dEnded(sB2Mar.swaying - 1, 1))   // 0x021efd7c / 0x021efda0
    {
        BwG3dValid(sB2Mar.swaying - 1, 1, FALSE);
        sB2Mar.swaying = 0;
    }
    if (sB2Mar.state)
        return;
    w = B2MarlonWork();
    B2MarlonPlayerTile(&x, &z);
    if (!w[11] || (x == sB2Mar.lastX && z == sB2Mar.lastZ))
    {
        sB2Mar.lastX = x, sB2Mar.lastZ = z;
        return;
    }
    sB2Mar.lastX = x, sB2Mar.lastZ = z;
    B2MarlonSway(w[11] - 1);
    if (!B2MarlonOnPad(w[11] - 1, x, z))
    {
        B2MarlonGround(w[11] - 1, FALSE);
        w[11] = 0;
    }
}

// the pad's bob afloat (0x021ef8ac), in 1/65536 tiles (down is minus)
static s32 B2MarlonBob(u32 t)
{
    if (t < 9)                       // the first half wave, 8 units deep
        return -(0x8000 * gSineTable[(t * 128 / 9) & 0xFF]) / 256;
    return -(0x3000 * gSineTable[((t - 9) * 256 / 12) & 0xFF]) / 256;
}

static void B2MarlonSplash(u32 obj)  // 0x021eee48 / 0x021eeee0
{
    s32 pos[3], x, z;
    u32 j;
    B2MarlonPlayerTile(&x, &z);
    pos[0] = (x << 16) + 0x8000;
    pos[1] = 0;
    pos[2] = (z << 16) + 0x8000;
    BwG3dSetPos(obj, pos);
    BwG3dShow(obj, TRUE);
    for (j = 0; j < 3; j++)
        if (BwG3dHas(obj, j))
        {
            BwG3dPlay(obj, j, FALSE, 0);
            BwG3dLoop(obj, j, FALSE);
        }
    if (obj == 21)
        PlayBwSE(0x8D7, 0);
}

static bool8 B2MarlonRideNative(void)   // 0x021ef300
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 *w = B2MarlonWork();
    s32 pos[3];
    switch (sB2Mar.state)
    {
    case 1:                          // 0x021f01d4: its ground; you step on
        B2MarlonGround(sB2Mar.pad, TRUE);
        w[11] = sB2Mar.pad + 1;
        if (pl->heldMovementActive && !ObjectEventClearHeldMovementIfFinished(pl))
            break;                   // (a turn first)
        if (ObjectEventSetHeldMovement(pl, GetWalkNormalMovementAction(OurDir(sB2Mar.way))))
            break;
        B2MarlonSway(sB2Mar.pad);
        sB2Mar.sub = 0;
        sB2Mar.state = 2;
        break;
    case 2:
        if (pl->heldMovementActive && !ObjectEventClearHeldMovementIfFinished(pl))
            break;
        if (++sB2Mar.sub < 15)       // 0x021ef398: 15 frames
            break;
        PlayBwSE(0x87C, 0);
        B2MarlonGround(sB2Mar.pad, FALSE);
        B2MarlonPadPos(sB2Mar.pad, sB2Mar.from);
        sB2Mar.sub = 0;
        sB2Mar.t = 0;
        pl->disableAnim = TRUE;
        sB2Mar.state = 3;
        // fall through
    case 3:                          // it floats, carrying you (Black 2: 6 frames a tile; ours a fast step's 8)
        if (sB2Mar.sub == 0)
        {
            if (pl->heldMovementActive && !ObjectEventClearHeldMovementIfFinished(pl))
                break;
            if (!sB2Mar.left)
            {
                s32 x, z;
                s16 ox, oy;
                BwScript_ZoneOrigin(&ox, &oy);     // where the pad has you: a tile in from its edge
                x = (sB2Mar.from[0] >> 16) - sB2Mar.dx;
                z = (sB2Mar.from[2] >> 16) - sB2Mar.dz;
                if (pl->currentCoords.x != x - ox + MAP_OFFSET || pl->currentCoords.y != z - oy + MAP_OFFSET)
                    MoveObjectEventToMapCoords(pl, x - ox + MAP_OFFSET, z - oy + MAP_OFFSET);
                pl->disableAnim = FALSE;
                pl->enableAnim = TRUE;
                gSprites[pl->spriteId].y2 = 0;
                sB2Mar.state = 4;
                break;
            }
            if (ObjectEventSetHeldMovement(pl, GetWalkFastMovementAction(OurDir(sB2Mar.way))))
                break;
            sB2Mar.left--;
        }
        sB2Mar.sub = (sB2Mar.sub + 1) & 7;
        memcpy(pos, sB2Mar.from, sizeof(pos));
        pos[0] += sB2Mar.dx * 0x2000;
        pos[2] += sB2Mar.dz * 0x2000;
        memcpy(sB2Mar.from, pos, sizeof(pos));
        {
            s32 bob = B2MarlonBob(sB2Mar.t++);
            pos[1] += bob;
            gSprites[pl->spriteId].y2 = -bob * 16 / 0x10000;   // you ride it
        }
        BwG3dSetPos(sB2Mar.pad, pos);
        break;
    case 4:                          // there: the pad's new place; a pad bumped floats on (0x021efa04)
    {
        u32 v = w[sB2Mar.pad];
        s32 cx = (sB2Mar.from[0] >> 16), cz = (sB2Mar.from[2] >> 16);
        w[sB2Mar.pad] = (v & ~0xFFFF) | cx | cz << 8;
        BwG3dSetPos(sB2Mar.pad, sB2Mar.from);
        B2MarlonGround(sB2Mar.pad, TRUE);
        BW_GIM_LOG("[gim] humilau: pad %d now at %d,%d", sB2Mar.pad, cx, cz);
        PlayBwSE(0x55A, 0);          // 0x021ef518: it comes to rest (or bumps the next)
        if (sB2Mar.other != 0xFF && sB2Mar.otherLeft)
        {
            B2MarlonPadPos(sB2Mar.other, sB2Mar.ofrom);
            sB2Mar.sub = 0;
            sB2Mar.state = 5;
            break;
        }
        sB2Mar.state = 6;
        break;
    }
    case 5:
        sB2Mar.ofrom[0] += sB2Mar.dx * 0x2000;
        sB2Mar.ofrom[2] += sB2Mar.dz * 0x2000;
        BwG3dSetPos(sB2Mar.other, sB2Mar.ofrom);
        if (++sB2Mar.sub < 8)
            break;
        sB2Mar.sub = 0;
        if (--sB2Mar.otherLeft)
            break;
        {
            u32 v = w[sB2Mar.other];
            w[sB2Mar.other] = (v & ~0xFFFF) | (sB2Mar.ofrom[0] >> 16) | (sB2Mar.ofrom[2] >> 16) << 8;
            BW_GIM_LOG("[gim] humilau: pad %d pushed to %d,%d", sB2Mar.other, sB2Mar.ofrom[0] >> 16, sB2Mar.ofrom[2] >> 16);
        }
        PlayBwSE(0x55A, 0);
        sB2Mar.state = 6;
        break;
    case 6:                          // 0x021ef594: the end (from Marlon's pad: the Gym's second set from now on)
        if (sB2Mar.entry == 3)
            BwVarSet(B2_MARLON_RODE_BACK, 1);
        sB2Mar.state = 0;
        return TRUE;
    }
    return FALSE;
}

static void Script_B2MarlonRide(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, B2MarlonRideNative);
    ctx->waitAfterCallNative = TRUE;
}

static bool32 B2MarlonPush(u32 way)  // 0x021eedb0: on a boarding place, walking the way its pad floats
{
    static const s8 sStep[4][2] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    static u8 sBuf[6];
    u32 i, fn = (u32)(uintptr_t)Script_B2MarlonRide, reach, d;
    s32 x, z, cx, cz, pad;
    if (BwScript_CurrentZone() != 473 || sB2Mar.state)
        return FALSE;
    B2MarlonPlayerTile(&x, &z);
    for (i = 0; i < ARRAY_COUNT(sB2MarlonEntry); i++)
        if (sB2MarlonEntry[i][0] == x && sB2MarlonEntry[i][1] == z && sB2MarlonEntry[i][2] == way)
            break;
    if (i == ARRAY_COUNT(sB2MarlonEntry))
        return FALSE;
    cx = x + 2 * sStep[way][0];      // 0x021ef668: its middle two tiles on
    cz = z + 2 * sStep[way][1];
    pad = B2MarlonPadAt(cx, cz);
    if (pad < 0)
        return FALSE;
    reach = sB2MarlonEntry[i][3];
    sB2Mar.other = 0xFF;
    sB2Mar.otherLeft = 0;
    for (d = 1; d < reach; d++)      // 0x021ef7bc: a pad in the way stops it
    {
        s32 o = B2MarlonPadAt(cx + d * sStep[way][0], cz + d * sStep[way][1]);
        if (o >= 0)
        {
            sB2Mar.other = o;
            sB2Mar.otherLeft = reach > d + 3 ? reach - d - 3 : 0;
            reach = d;
            break;
        }
    }
    sB2Mar.entry = i;
    sB2Mar.pad = pad;
    sB2Mar.way = way;
    sB2Mar.dx = sStep[way][0];
    sB2Mar.dz = sStep[way][1];
    sB2Mar.left = reach > 3 ? reach - 3 : 0;
    sB2Mar.state = 1;
    BW_GIM_LOG("[gim] humilau: entry %d, pad %d floats %d (bumps %d, which goes %d)", i, pad, sB2Mar.left, sB2Mar.other, sB2Mar.otherLeft);
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
    return TRUE;
}

static bool32 B2MarlonSpriteY(const struct Sprite *sprite, s32 *y)   // on a pad: a quarter tile down
{
    u32 *w;
    s32 x, z;
    if (sprite != &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId])
        return FALSE;
    w = B2MarlonWork();
    if (sB2Mar.state >= 3 && sB2Mar.state <= 5)
    {
        *y = -0x4000;
        return TRUE;
    }
    if (!w[11])
        return FALSE;
    B2MarlonPlayerTile(&x, &z);
    if (!B2MarlonOnPad(w[11] - 1, x, z))
        return FALSE;
    *y = -0x4000;
    return TRUE;
}

// --- Black 2: Driftveil Gym, Clay's belts (overlay 96; a/1/3/8, B2_GIM_CLAY). Objects: 0-40 the belts,
// 41-76 the platforms' lights (a 6 x 6 grid: x 6.5 + 10 c, z 7.5 + 11 r), 77-80 the lookouts' lifts,
// 81 Clay's elevator, 82 the entrance's elevator, 83-87 Black 2's stand-ins for the riders (the player's
// two models, Clay's): ours raise the sprites instead, so those stay hidden.
// Walking at a belt's end (0x021eed64: the tile, the way faced; not while var 0x40B7 is 1) the belt runs
// and carries the player to its other end (0x021ef1b0), lighting the platform there (0x021ef4a4, SE
// 0x876). The lights are the gimmick's work (Black 2: its gamedata record 7; ours: BwGimmickWork, two
// words of bits), the first platform's (light 30) lit when the player first stands at (6, 63).
// Not done: Black 2 moves the camera ahead of the player on the longer belts (0x021c1180); its riders'
// 3D models (ours: the sprites raised).
#define B2_CLAY_LIGHT 41
#define B2_CLAY_LOOKOUT 77
#define B2_CLAY_ELEVATOR 81
#define B2_CLAY_ENTRANCE_ELEVATOR 82
#define B2_CLAY_DECK 0x2000      // ours: the lifts' decks above the floor (B2ClayOnDeck)
static EWRAM_DATA struct
{
    u8 belt, state, left;
} sB2Clay = {0};

static bool32 B2ClayLit(u32 l)
{
    return (BwGimmickWork()[l >> 5] >> (l & 31)) & 1;
}

static void B2ClayLightShow(u32 l)
{
    BwG3dShow(B2_CLAY_LIGHT + l, TRUE);
    BwG3dPlay(B2_CLAY_LIGHT + l, 0, FALSE, 0);
}

static void B2ClayLight(u32 l)       // 0x021ef4a4
{
    if (l >= 36 || B2ClayLit(l))
        return;
    BwGimmickWork()[l >> 5] |= 1u << (l & 31);
    B2ClayLightShow(l);
    PlayBwSE(0x876, 0);
    BW_GIM_LOG("[gim] driftveil (b2): platform %d lit", l);
}

static void B2ClayInit(void)         // 0x021eee64 (and 0x021ef43c: the lights already on)
{
    u32 i;
    s32 pos[3];
    for (i = 0; i < 41; i++)         // the belts: stopped, their clip looping at 0x6500 a tick
    {
        BwG3dSetPos(i, sB2ClayBeltPos[i]);
        BwG3dPlay(i, 0, TRUE, 0);
        BwG3dSpeed(i, 0, 0x6500);
    }
    for (i = 0; i < 36; i++)
    {
        pos[0] = ((i % 6) * 10 + 6) * 0x10000 + 0x8000;
        pos[1] = 0;
        pos[2] = ((i / 6) * 11 + 7) * 0x10000 + 0x8000;
        BwG3dSetPos(B2_CLAY_LIGHT + i, pos);
        BwG3dShow(B2_CLAY_LIGHT + i, FALSE);
        BwG3dPlay(B2_CLAY_LIGHT + i, 0, TRUE, 0);
        if (B2ClayLit(i))
            B2ClayLightShow(i);
    }
    for (i = 0; i < 4; i++)
    {
        BwG3dSetPos(B2_CLAY_LOOKOUT + i, sB2ClayLookoutPos[i]);
        BwG3dPlay(B2_CLAY_LOOKOUT + i, 0, TRUE, 0);
    }
    pos[0] = 0xba << 14, pos[1] = 0, pos[2] = 0x4a << 14;   // Clay's elevator, its clip running
    BwG3dSetPos(B2_CLAY_ELEVATOR, pos);
    BwG3dPlay(B2_CLAY_ELEVATOR, 0, FALSE, 0);
    pos[0] = 0x2e << 14, pos[1] = 0, pos[2] = 0x578000;     // the entrance's
    BwG3dSetPos(B2_CLAY_ENTRANCE_ELEVATOR, pos);
    BwG3dPlay(B2_CLAY_ENTRANCE_ELEVATOR, 0, TRUE, 0);
    for (i = 83; i < 88; i++)
        BwG3dShow(i, FALSE);
    if (sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1)
        BwLiftHeldModel(sBwLift.n);  // 0x186 / a lookout before the models were made
}

static void B2ClayPlayerTile(s32 *x, s32 *z)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    *x = pl->currentCoords.x - MAP_OFFSET + ox;
    *z = pl->currentCoords.y - MAP_OFFSET + oy;
}

static void B2ClayTick(void)         // 0x021eed0c: the first platform lights up as the player reaches it
{
    s32 x, z;
    u32 *w = BwGimmickWork();
    if (w[2] || BwScript_CurrentZone() != 97)
        return;
    B2ClayPlayerTile(&x, &z);
    if (x == 6 && z == 63)
    {
        w[2] = 1;
        B2ClayLight(30);
    }
}

static bool8 B2ClayBeltNative(void)  // 0x021ef1b0
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    const u8 *b = sB2ClayBelt[sB2Clay.belt], *to = sB2ClayBelt[sB2Clay.belt ^ 1];
    u32 obj = sB2Clay.belt >> 1;
    switch (sB2Clay.state)
    {
    case 0:
    {
        s32 x, z;
        B2ClayPlayerTile(&x, &z);
        sB2Clay.left = abs(to[0] - x) + abs(to[1] - z);
        BwG3dSpeed(obj, 0, b[2] == 0 || b[2] == 3 ? 0x6500 : -0x6500);   // 0x021ef3ac
        BwG3dStop(obj, 0, FALSE);
        PlayBwSE(0x875, 0);
        pl->disableAnim = TRUE;      // carried, not walking (as on ice)
        sB2Clay.state = 1;
        BW_GIM_LOG("[gim] driftveil (b2): belt %d from %d,%d to %d,%d", obj, x, z, to[0], to[1]);
        // fall through
    }
    case 1:
        if (pl->heldMovementActive && !ObjectEventClearHeldMovementIfFinished(pl))
            break;
        if (sB2Clay.left)
        {
            sB2Clay.left--;
            ObjectEventSetHeldMovement(pl, GetWalkFastMovementAction(OurDir(b[2])));
            break;
        }
        B2ClayLight(b[3]);
        BwG3dStop(obj, 0, TRUE);     // 0x021ef408
        BwGimSE(BW_GIM_SE_STOP, 0);  // SE 0x875 stopped
        pl->disableAnim = FALSE;
        pl->enableAnim = TRUE;
        sB2Clay.state = 2;
        return TRUE;
    }
    return FALSE;
}

static void Script_B2ClayBelt(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, B2ClayBeltNative);
    ctx->waitAfterCallNative = TRUE;
}

static bool32 B2ClayBeltPush(u32 w)  // 0x021eed64: at a belt's end, facing along it
{
    static u8 sBuf[6];
    u32 i, fn = (u32)(uintptr_t)Script_B2ClayBelt;
    s32 x, z;
    if (BwScript_CurrentZone() != 97 || BwVarGet(0x40B7) == 1)
        return FALSE;
    B2ClayPlayerTile(&x, &z);
    for (i = 0; i < ARRAY_COUNT(sB2ClayBelt); i++)
        if (sB2ClayBelt[i][0] == x && sB2ClayBelt[i][1] == z && sB2ClayBelt[i][2] == w)
            break;
    if (i == ARRAY_COUNT(sB2ClayBelt))
        return FALSE;
    sB2Clay.belt = i;
    sB2Clay.state = 0;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
    return TRUE;
}

static void B2ClayGymHold(void)      // 0x186
{
    BwLiftHold(B2_CLAY_ENTRANCE_ELEVATOR, 5 << 16);
    sBwLift.n = B2_CLAY_ENTRANCE_ELEVATOR;
}

static void B2ClayLookout(u16 k, u16 down)   // 0x18C
{
    bool8 bound;
    if (k >= 4)
        return;
    bound = sBwLift.camBound;
    memset(&sBwLift, 0, sizeof(sBwLift));
    sBwLift.kind = BW_LIFT_LOOKOUT;
    sBwLift.n = B2_CLAY_LOOKOUT + k;
    sBwLift.up = !down;
    sBwLift.camBound = bound;
    sBwLift.cur = down ? 5 << 16 : 0;
    sBwLift.to = down ? 0 : 5 << 16;
    sBwLift.speed = down ? -0x3000 : 0x3000;
    sBwLift.held = TRUE;
    sBwLift.zone = BwScript_CurrentZone() + 1;
    BwG3dWaitFor(BW_G3D_LIFT, sBwLift.n, 0, 0);
}

static void B2ClayElevator(u16 n)    // 0x18D
{
    bool32 up = n != 0;
    u32 obj = n == 2 ? B2_CLAY_ELEVATOR : B2_CLAY_ENTRANCE_ELEVATOR;
    bool8 bound = sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1 ? sBwLift.camBound : Web3D_CameraFollows();
    memset(&sBwLift, 0, sizeof(sBwLift));
    sBwLift.kind = BW_LIFT_ELEVATOR;
    sBwLift.n = obj;
    sBwLift.up = up;
    sBwLift.camBound = bound;
    if (n == 2)                      // Clay rides with the player (0x02167914): whoever stands on it
    {
        s32 x, z;
        s16 ox, oy;
        BwScript_ZoneOrigin(&ox, &oy);
        for (z = 17; z <= 19; z++)
            for (x = 45; x <= 47; x++)
            {
                u8 id = GetObjectEventIdByXY(x - ox + MAP_OFFSET, z - oy + MAP_OFFSET);
                if (id != OBJECT_EVENTS_COUNT && id != gPlayerAvatar.objectEventId && sBwLift.nRiders < 5)
                    sBwLift.riders[sBwLift.nRiders++] = id;
            }
    }
    sBwLift.cur = up ? 0 : 5 << 16;
    sBwLift.to = up ? 5 << 16 : 0;
    sBwLift.speed = up ? 0x2000 : -0x2000;
    sBwLift.held = TRUE;
    sBwLift.zone = BwScript_CurrentZone() + 1;
    BwG3dStop(obj, 0, FALSE);        // its clip runs as it rides
    BwG3dWaitFor(BW_G3D_LIFT, obj, 0, 0);
}

// the elevator where 0x18A / 0x18B put it, if they did in this zone (our models are made after the init)
static void BwLiftHeldModel(u32 obj)
{
    s32 pos[3];
    if (!sBwLift.held || sBwLift.zone != BwScript_CurrentZone() + 1 || obj >= sBwG3d.objs)
        return;
    memcpy(pos, sBwG3d.o[obj].pos, sizeof(pos));
    pos[1] = sBwLift.cur;
    BwG3dSetPos(obj, pos);
}

static void BwLiftJoltStart(u32 n, s32 speed, bool32 first)   // 0x021f41b8
{
    sBwLift.jState = sBwLift.jCount = 0;
    sBwLift.jBound = Web3D_CameraFollows();
    sBwLift.jAdded = 0;
    sBwLift.jAmp = first ? 0x1000 : n == 5 ? 0x4000 : 0x2000;
    sBwLift.jMax = first ? 2 : 4;
    if (speed < 0)
        sBwLift.jAmp = -sBwLift.jAmp;
}

// 0x021f4210: the camera let go, its look-at height up and back every other tick, jMax times; TRUE
// once done (then the camera follows again if it did, its offset as it was)
static bool32 BwLiftJoltStep(void)
{
    if (sBwLift.jState == 0)
    {
        Web3D_CameraBind(FALSE);
        sBwLift.jState = 1;
    }
    if (!(sBwLift.jTick & 1))
    {
        Web3D_CameraOffsetAddY(sBwLift.jAmp);
        sBwLift.jAdded += sBwLift.jAmp;
        sBwLift.jAmp = -sBwLift.jAmp;
        if (++sBwLift.jCount >= sBwLift.jMax * 2)
        {
            if (sBwLift.jBound)
                Web3D_CameraBind(TRUE);
            Web3D_CameraOffsetAddY(-sBwLift.jAdded);
            sBwLift.jAdded = 0;
            return TRUE;
        }
    }
    sBwLift.jTick++;
    return FALSE;
}

static bool32 BwLiftOnRect(const struct ObjectEvent *o, u32 n)   // 0x021f3eec
{
    s16 ox, oy;
    s32 x, z;
    const u8 *r = sBwDriftveilLiftRect[n];
    BwScript_ZoneOrigin(&ox, &oy);
    x = o->currentCoords.x - MAP_OFFSET + ox;
    z = o->currentCoords.y - MAP_OFFSET + oy;
    return x >= r[0] && x <= r[0] + r[2] - 1 && z >= r[1] && z <= r[1] + r[3] - 1;
}

// Black's clip a lift's state shows (0x021f3fbc)
static u32 BwLiftClip(u32 n)
{
    return (BwGimmickWork()[n] != 0) != sBwDriftveilLiftClip[n];
}

// overlay 43 0x021f3fe8, every tick of a lift's event: lift 5's first way down stops at -35 (the
// partition, model 6, breaks: SE 0x6CD), jolts, stands 100 ticks and goes on slower. Not here: its
// light (0x021a01fc to colour 0x7fdf below -49, back above -42; state 8 waits for it)
static void BwLiftFive(void)
{
    u32 *w = BwGimmickWork();
    if (sBwLift.n != 5)
        return;
    if (!w[6] && sBwLift.cur <= -35 << 16)
    {
        w[6] = 1;
        BwG3dStop(6, 0, FALSE);
        PlayBwSE(0x6CD, 0);
        sBwLift.cur = -35 << 16;
        sBwLift.paused = TRUE;
        sBwLift.pauseTicks = sBwLift.pauseState = 0;
        sBwLift.partition = 1;
    }
    if (sBwLift.paused)
    {
        if (sBwLift.pauseState == 0)
        {
            BwLiftJoltStart(5, sBwLift.speed, FALSE);
            PlayBwSE(0x6CB, 0);
            sBwLift.pauseState++;
        }
        else if (BwLiftJoltStep() && ++sBwLift.pauseTicks >= 100)
        {
            sBwLift.speed = -0x2000;
            sBwLift.paused = FALSE;
            PlayBwSE(0x6CA, 0);
        }
    }
    if (sBwLift.partition == 1)
        sBwLift.partition = 2;
    else if (sBwLift.partition == 2 && BwG3dEnded(6, 0))
    {
        BwGimSE(BW_GIM_SE_STOP, 0);      // SE 0x6CD stopped
        sBwLift.partition = 0;
    }
}

static void BwLiftMoveModel(void)
{
    s32 pos[3];
    if (sBwLift.n >= sBwG3d.objs)
        return;
    memcpy(pos, sBwG3d.o[sBwLift.n].pos, sizeof(pos));
    pos[1] = sBwLift.cur;
    BwG3dSetPos(sBwLift.n, pos);
}

static bool32 BwLiftReached(void)   // 0x021f3ecc / overlay 44 0x021f390c
{
    return sBwLift.speed < 0 ? sBwLift.to >= sBwLift.cur : sBwLift.to <= sBwLift.cur;
}

// a field tick of the event (BW_WAIT_G3D); TRUE while it runs
static bool32 BwLiftStep(void)
{
    u32 i;
    if (sBwLift.kind == BW_LIFT_LIFT)            // overlay 43 0x021f3ac0
    {
        bool32 more = TRUE;
        u32 n = sBwLift.n;
        switch (sBwLift.state)
        {
        case 0:                                   // who stands on it (Black: within a tile of the player's
            for (i = 0; i < OBJECT_EVENTS_COUNT && sBwLift.nRiders < 5; i++)   // height; ours: its area)
                if (gObjectEvents[i].active && BwLiftOnRect(&gObjectEvents[i], n)
                 && (i != gPlayerAvatar.objectEventId || BwDvPlayerH() == BwDvLiftH(n)))
                    sBwLift.riders[sBwLift.nRiders++] = i;
            BwLiftJoltStart(n, sBwLift.speed, TRUE);
            sBwLift.state++;
            break;
        case 1:
            if (BwLiftJoltStep())
                sBwLift.state++;
            break;
        case 2:                                   // the camera's height lag drained (0x0218f0a8)
            Web3D_CameraTraceStop();
            sBwLift.state++;
            break;
        case 3:
            if (Web3D_CameraTraceOn())
                break;
            PlayBwSE(0x6CA, 0);
            sBwLift.state++;
            // fall through: the same tick moves it
        case 4:
            if (!sBwLift.paused)
                sBwLift.cur += sBwLift.speed;
            if (BwLiftReached())
            {
                sBwLift.cur = sBwLift.to;
                BwLiftJoltStart(n, sBwLift.speed, FALSE);
                PlayBwSE(0x6CB, 0);
                sBwLift.state++;
            }
            BwLiftMoveModel();
            break;
        case 5:
            if (BwLiftJoltStep())
                sBwLift.state++;
            break;
        case 6:                                   // the height lag again; the lift's clip for its state
            Web3D_RailCameraTraceReset();
            BwG3dStop(n, BwLiftClip(n), FALSE);
            sBwLift.state++;
            break;
        case 7:                                   // its end: the state flips, the lift at rest in it
            if (!BwG3dEnded(n, BwLiftClip(n)))
                break;
            BwGimmickWork()[n] ^= 1;
            BwG3dDriftveilLift(n);
            sBwLift.kind = BW_LIFT_NONE;
            more = FALSE;
            break;
        }
        if (more)
            BwLiftFive();
        return more;
    }
    if (sBwLift.kind == BW_LIFT_ELEVATOR || sBwLift.kind == BW_LIFT_ENTRANCE)   // 0x021f3d78 / ov44 0x021f37f0
    {
        bool32 gym = sBwLift.kind == BW_LIFT_ELEVATOR;
        u32 obj = sBwLift.n;
        switch (sBwLift.state)
        {
        case 0:
            if (sBwLift.up)
            {
                sBwLift.camBound = Web3D_CameraFollows();
                Web3D_CameraBind(FALSE);
            }
            PlayBwSE(sBwLift.up ? 0x6CA : 0x6DA, 0);
            sBwLift.state++;
            break;
        case 1:
            sBwLift.cur += sBwLift.speed;
            if (BwLiftReached())
            {
                sBwLift.cur = sBwLift.to;
                if (!sBwLift.up)
                {
                    if (gym)
                        BwLiftJoltStart(255, sBwLift.speed, FALSE);
                    PlayBwSE(0x6CB, 0);
                }
                sBwLift.state++;
            }
            BwLiftMoveModel();
            break;
        case 2:
            if (sBwLift.up)
                return FALSE;                     // the player stays up there (the script warps)
            if (gym && !BwLiftJoltStep())
                break;
            if (sBwLift.camBound)
                Web3D_CameraBind(TRUE);
            BwG3dStop(obj, gym && !BW_B2 ? 1 : 0, FALSE);   // the doors (Black 2's: its one clip)
            sBwLift.state++;
            break;
        case 3:
            if (!BwG3dEnded(obj, gym && !BW_B2 ? 1 : 0))
                break;
            if (BW_B2)                            // Black 2's ov97 0x021ef0cc: frame 0, stopped
            {
                BwG3dPlay(obj, 0, TRUE, 0);
                sBwLift.held = FALSE;
                sBwLift.nRiders = 0;
                sBwLift.kind = BW_LIFT_NONE;
                return FALSE;
            }
            BwG3dValid(obj, gym ? 0 : 1, TRUE);   // at rest (0x021f4174 / ov44 0x021f392c)
            BwG3dValid(obj, gym ? 1 : 0, FALSE);
            BwG3dSetFrame(obj, gym ? 0 : 1, 0);
            BwG3dStop(obj, gym ? 0 : 1, TRUE);
            sBwLift.held = FALSE;
            sBwLift.kind = BW_LIFT_NONE;
            return FALSE;
        }
        return TRUE;
    }
    if (sBwLift.kind == BW_LIFT_LOOKOUT)          // Black 2's ov96 0x021ef598
    {
        switch (sBwLift.state)
        {
        case 0:
            if (sBwLift.up)                       // its clip runs while it goes up and stays up
                BwG3dStop(sBwLift.n, 0, FALSE);
            PlayBwSE(0x6CA, 0);
            sBwLift.state++;
            break;
        case 1:
            sBwLift.cur += sBwLift.speed;
            if (BwLiftReached())
            {
                sBwLift.cur = sBwLift.to;
                sBwLift.state++;
            }
            BwLiftMoveModel();
            break;
        case 2:
            if (!sBwLift.up)                      // down: the clip back at frame 0, stopped
            {
                BwG3dPlay(sBwLift.n, 0, TRUE, 0);
                sBwLift.held = FALSE;
            }
            BwGimSE(BW_GIM_SE_STOP, 0);           // SE 0x6CA stopped
            sBwLift.kind = BW_LIFT_NONE;
            return FALSE;
        }
        return TRUE;
    }
    return FALSE;
}

// Driftveil (Black 2): the lookouts' lifts are whole platforms (5 x 3 tiles) and the elevators' floors
// models too, their decks a little above the floor's height: a sprite there stands on the deck (ours
// draw sprites into the models otherwise; Black 2 draws its riders as 3D models while they ride)
static bool32 B2ClayOnDeck(const struct ObjectEvent *o, s32 *y)
{
    static const s32 sElevator[2][2] = {{0xba << 14, 0x4a << 14}, {0x2e << 14, 0x578000}};
    s16 ox, oy;
    s32 x, z;
    u32 k;
    BwScript_ZoneOrigin(&ox, &oy);
    x = ((o->currentCoords.x - MAP_OFFSET + ox) << 16) + 0x8000;
    z = ((o->currentCoords.y - MAP_OFFSET + oy) << 16) + 0x8000;
    for (k = 0; k < 4; k++)
        if (abs(x - sB2ClayLookoutPos[k][0]) < 0x28000 && abs(z - sB2ClayLookoutPos[k][2]) < 0x18000)
        {
            *y = B2_CLAY_DECK + (sBwLift.kind == BW_LIFT_LOOKOUT && sBwLift.n == B2_CLAY_LOOKOUT + k ? sBwLift.cur : 0);
            return TRUE;
        }
    for (k = 0; k < 2; k++)
        if (abs(x - sElevator[k][0]) < 0x18000 && abs(z - sElevator[k][1]) < 0x18000)
        {
            *y = B2_CLAY_DECK;
            return TRUE;
        }
    return FALSE;
}

// the height a sprite stands at on a lift or the elevator (0x021f3ac0 state 4 puts the riders at the
// lift's height; at rest the lift's area has its state's height)
static bool32 BwG3dLiftSpriteY(const struct Sprite *sprite, s32 *y)
{
    u32 i, k;
    const struct ObjectEvent *o = NULL;
    if (sBwG3dKey == B2_GIM(BURGH))
        return B2BurghSpriteY(sprite, y);
    if (sBwG3dKey == B2_GIM(DRAYDEN))
        return B2DraydenSpriteY(sprite, y);
    if (sBwG3dKey == B2_GIM(MARLON))
        return B2MarlonSpriteY(sprite, y);
    if (sBwG3dKey != BW_GIM_DRIFTVEIL && sBwG3dKey != BW_GIM_DRIFTVEIL_ENTRANCE && sBwG3dKey != B2_GIM(CLAY_ENTRANCE)
     && sBwG3dKey != B2_GIM(CLAY))
        return FALSE;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (gObjectEvents[i].active && &gSprites[gObjectEvents[i].spriteId] == sprite)
            break;
    if (i == OBJECT_EVENTS_COUNT)
        return FALSE;
    o = &gObjectEvents[i];
    if (sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1 && i == gPlayerAvatar.objectEventId)
    {
        *y = sBwLift.cur + (sBwG3dKey == B2_GIM(CLAY) ? B2_CLAY_DECK : 0);
        return TRUE;
    }
    if (sBwG3dKey == B2_GIM(CLAY_ENTRANCE) || sBwG3dKey == B2_GIM(CLAY))   // Black 2's lifts carry an actor too
    {
        for (k = 0; k < sBwLift.nRiders && sBwLift.held && sBwLift.zone == BwScript_CurrentZone() + 1; k++)
            if (sBwLift.riders[k] == i)
            {
                *y = sBwLift.cur + (sBwG3dKey == B2_GIM(CLAY) ? B2_CLAY_DECK : 0);
                return TRUE;
            }
        return sBwG3dKey == B2_GIM(CLAY) && B2ClayOnDeck(o, y);
    }
    if (sBwG3dKey != BW_GIM_DRIFTVEIL)
        return FALSE;
    if (sBwLift.kind == BW_LIFT_LIFT)
        for (k = 0; k < sBwLift.nRiders; k++)
            if (sBwLift.riders[k] == i)
            {
                *y = sBwLift.cur;
                return TRUE;
            }
    if (i == gPlayerAvatar.objectEventId)    // the player: the height it walks at (sBwDv)
    {
        *y = BwDvPlayerH() << 16;
        return TRUE;
    }
    for (k = 0; k < 6; k++)
    {
        if (!BwLiftOnRect(o, k))
            continue;
        *y = sBwLift.kind == BW_LIFT_LIFT && sBwLift.n == k ? sBwLift.cur : sBwDriftveilLiftY[k][BwGimmickWork()[k] ? 1 : 0];
        return TRUE;
    }
    return FALSE;
}

// --- an actor's flight path: Route 7's storm Pokémon (zone 337, paths 0-1) and the Abundant Shrine's
// (zone 376, paths 2-3). 0x15B (Black 0x021d182c) puts a transform on the actor, 0x15D (0x021d1894 ->
// 0x021d1988) plays a path of a/2/0/3 on it a frame a tick (bw/actorpaths.py), 0x15E waits for its end
// (the last frame stays), 0x15C (0x021d1884) takes the transform away. Ours moves the actor's sprite by
// the path's offset: across and along the ground (x2, y2), up through its height (web3d.c's
// WEB3D_SPRITE_HEIGHT), and turns it as Black does when the path's turn about y is a whole quarter
// (0x021d19b4). Not done: the rest of the turn (our actors are sprites); 0x15D's actor flag 0x8000
#include "data/bw_actor_paths.h"
static EWRAM_DATA struct { u16 actor, t; u8 on, path, playing; s16 off[3]; } sBwActorPath = {0};

// the League lift's ride (0x1BB, src/bw_cmds_c.inc): ride 0 or 1 of sBwLiftRides, one height a Black
// tick (2 frames); ride 2 holds the lift at ride 0's end. The platform is the League sets' object 0
// (0x0216c16c: *0x021be480(cnt, 0, 0) y), the player's sprite rides through BwScript_GimmickSpriteWorldY
static EWRAM_DATA struct { bool8 on; u8 ride; u16 t; s16 y; } sBwLiftRide = {0};

static void BwLiftRideSet(s16 y)
{
    sBwLiftRide.y = y;
    if (sBwG3dKey == BW_GIM_LEAGUE || sBwG3dKey == BW_GIM_LEAGUE_TOP)
        sBwG3d.o[0].pos[1] = y << 12;
}

static void BwLiftRideStart(u32 ride)
{
    sBwLiftRide.on = TRUE;
    sBwLiftRide.ride = ride;
    sBwLiftRide.t = 0;
    BwLiftRideSet(ride == 2 ? sBwLiftRides[0].y[sBwLiftRides[0].count - 1] : sBwLiftRides[ride].y[0]);
}

static bool32 BwLiftRideStep(void)      // TRUE while it rides
{
    u32 i;
    if (!sBwLiftRide.on || sBwLiftRide.ride > 1)
        return FALSE;
    i = ++sBwLiftRide.t / 2;
    if (i >= sBwLiftRides[sBwLiftRide.ride].count)
        return FALSE;
    BwLiftRideSet(sBwLiftRides[sBwLiftRide.ride].y[i]);
    return TRUE;
}

static void BwLiftRideStop(void)
{
    sBwLiftRide.on = FALSE;
}

static void BwActorPathSet(const s16 *off)
{
    struct ObjectEvent *o = ActorObject(sBwActorPath.actor);
    sBwActorPath.off[0] = off[0];
    sBwActorPath.off[1] = off[1];
    sBwActorPath.off[2] = off[2];
    if (o && o->spriteId < MAX_SPRITES)
    {
        gSprites[o->spriteId].x2 = off[0];
        gSprites[o->spriteId].y2 = off[2];
        if (off[3] >= 0)
            ObjectEventTurn(o, OurDir(off[3]));
    }
}

static bool32 BwActorPathStep(void)    // TRUE while the path plays; ours ticks twice per Black tick
{
    u32 n = sBwActorPaths[sBwActorPath.path].count, f;
    if (!sBwActorPath.playing)
        return FALSE;
    f = ++sBwActorPath.t / 2;
    if (f >= n)
    {
        sBwActorPath.playing = FALSE;
        return FALSE;
    }
    BwActorPathSet(sBwActorPaths[sBwActorPath.path].f[f]);
    return TRUE;
}

// the Abyssal Ruins' sea floor (0x135, overlay 57: 0x021f36c1 sets it up, 0x021f3859 draws its three
// models at (256, 0, 256) unturned, 0x021f381d steps its four animations 1.0 a tick, looping). The zones'
// load scripts run 0x135 before the field (and our model set) is up: sBwAbyssalOn keeps it for the setup
static void BwAbyssalScenery(void)
{
    static const s32 sPos[3] = {256 << 12, 0, 256 << 12};
    u32 i, j;
    if (sBwG3dKey != BW_GIM_ABYSSAL)
        return;
    for (i = 0; i < sBwG3d.objs; i++)
    {
        BwG3dSetPos(i, sPos);
        BwG3dShow(i, sBwAbyssalOn);
        for (j = 0; j < BW_GIM_MAX_ANIMS; j++)
            if (BwG3dHas(i, j))
            {
                BwG3dPlay(i, j, FALSE, 0);
                BwG3dLoop(i, j, TRUE);
            }
    }
}

// the train's place (overlay 21 0x021dad70: two, fx32) and which model a play mode's line uses (0x021dad88)
static void BwSubwayTrainShow(void)
{
    static const s32 sPos[2][3] = {{0x2D0000, -0x20000, 0xB6000}, {0x2F0000, -0x30000, 0x97000}};
    u32 i, j;
    if (sBwG3dKey != BW_GIM_SUBWAY)
        return;
    if (!sBwSubwayTrain.on)
    {
        // unverified: the platform with no train placed yet (the zone's entry script places one only when
        // a ride is resumed) - ours shows the chosen line's train waiting at place 1, doors closed, as
        // the boarding scene expects (it opens its doors with 0x13 without placing it first)
        static const u8 sModel[9] = {0, 2, 4, 4, 6, 1, 3, 5, 5};   // as BwSubwayTrain's
        u32 mode = (gSaveBlock3Ptr->unovaSubway.play.flags >> 2) & 15;
        sBwSubwayTrain.on = TRUE;   // (hidden kept: the entry script may have hidden it, 0x14)
        sBwSubwayTrain.obj = sModel[mode < 9 ? mode : 0];
        sBwSubwayTrain.pos = 1;
        sBwSubwayTrain.anim = 4;
    }
    for (i = 0; i < sBwG3d.objs; i++)
    {
        BwG3dShow(i, sBwSubwayTrain.on && !sBwSubwayTrain.hidden && i == sBwSubwayTrain.obj);
        if (i != sBwSubwayTrain.obj)
            continue;
        BwG3dSetPos(i, sPos[sBwSubwayTrain.pos & 1]);
        for (j = 0; j < 4; j++)              // 0x021d024c: the one animation from its start, the rest off
        {                                    // (4, as 0x021d029c leaves it: none - the closed pose)
            BwG3dValid(i, j, j == sBwSubwayTrain.anim);
            BwG3dLoop(i, j, FALSE);
            if (j == sBwSubwayTrain.anim)
                BwG3dPlay(i, j, FALSE, 0);
        }
    }
}

static void BwSubwayTrain(u32 sub, u32 a, u32 b)   // 0x15A's subs 0x12 (line a, place b), 0x13 (animation a),
{                                                  // 0x14 (hidden a)
    static const u8 sModel[9] = {0, 2, 4, 4, 6, 1, 3, 5, 5};
    if (sub == 0x12)
    {
        sBwSubwayTrain.on = TRUE;
        sBwSubwayTrain.hidden = FALSE;
        sBwSubwayTrain.obj = sModel[a < 9 ? a : 0];
        sBwSubwayTrain.pos = b;
        sBwSubwayTrain.anim = 4;
    }
    else if (sub == 0x13)
        sBwSubwayTrain.anim = a < 4 ? a : 4;
    else
    {
        sBwSubwayTrain.hidden = (a != 0);   // 0x021d034c draws it while +1 is 0
        if (sBwG3dKey == BW_GIM_SUBWAY)
            BwG3dShow(sBwSubwayTrain.obj, sBwSubwayTrain.on && !sBwSubwayTrain.hidden);
        return;
    }
    BwSubwayTrainShow();
}

// a sprite a gimmick lifts (Driftveil's lifts and elevators), or an actor on its flight path: the
// height it stands at (web3d.c)
bool32 BwScript_GimmickSpriteWorldY(const struct Sprite *sprite, s32 *y)
{
    if (sBwG3dKey == BW_GIM_MISTRALTON && sBwCannon.on && sprite == &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId])
    {
        *y = sBwCannon.pos[1];          // at a cannon, then shot out of it: the flight's height
        return TRUE;
    }
    if (sBwLiftRide.on && sprite == &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId])
    {
        *y = sBwLiftRide.y << 12;       // Black's: the path's height itself (0x0216c196), as the lift's
        return TRUE;
    }
    if ((sBwG3dKey == BW_GIM_LEAGUE || sBwG3dKey == BW_GIM_LEAGUE_TOP) && sBwG3d.objs
     && sprite == &gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId])
    {                                   // standing on the lift: its top (Black's map heights have it; ours
        s16 ox, oy;                     // is the floor under it)
        s32 dx, dz;
        BwScript_ZoneOrigin(&ox, &oy);
        dx = ((gSaveBlock1Ptr->pos.x + ox) << 16) + 0x8000 - sBwG3d.o[0].pos[0];
        dz = ((gSaveBlock1Ptr->pos.y + oy) << 16) + 0x8000 - sBwG3d.o[0].pos[2];
        if (dx >= -0x28000 && dx <= 0x28000 && dz >= -0x40000 && dz <= 0x40000)
        {
            *y = sBwG3d.o[0].pos[1];
            return TRUE;
        }
    }
    if (sBwActorPath.on)
    {
        struct ObjectEvent *o = ActorObject(sBwActorPath.actor);
        s32 pos[3];
        if (o && o->spriteId < MAX_SPRITES && sprite == &gSprites[o->spriteId] && BwG3dActorPos(sBwActorPath.actor, pos))
        {
            *y = pos[1] + (sBwActorPath.off[1] << 12);
            return TRUE;
        }
    }
    return BwG3dLiftSpriteY(sprite, y);
}

static EWRAM_DATA bool8 sBwNuvemaBirds = FALSE;   // overlay 65's work +0: the birds are flying (0x24F)

static void BwG3dZoneTick(u32 set)   // the zone gimmicks' updates (besides 0x021be580)
{
    if (set == B2_GIM(ELESA))
        B2ElesaTick();
    if (set == B2_GIM(BURGH))
        B2BurghTick();
    if (set == B2_GIM(SKYLA))
        B2SkylaTick();
    if (set == B2_GIM(CLAY))
        B2ClayTick();
    if (set == B2_GIM(DRAYDEN))
        B2DraydenTick();
    if (set == B2_GIM(MARLON))
        B2MarlonTick();
    if (set == B2_GIM(STADIUM))
        B2StadiumTick();
    if (set == BW_GIM_NIMBASA)
        BwNimbasaTick();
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
    if (set == BW_GIM_DRIFTVEIL)
        BwDriftveilCollision();
    if (set == B2_GIM(BURGH))
        B2BurghCollision();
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

// Black's invisible blockers (OBJ code 185, bw/gimmicks.py: sBwBlockers): an actor that draws nothing
// and stands for a wall of w x d tiles from its tile (Striaton's curtains, Nacrene's bookshelf, Driftveil's
// lift edges, the caves' and routes' event walls). Ours: the object is not drawn (it is converted as an
// unknown code's sprite) and, while it exists, the tiles of its area are walls; where it was (moved by a
// script, removed) they get the map's own collision back. Striaton's are BwG3dCollision's.
#define BW_BLOCKERS_MAX 16
static const u8 sBwInvisibleActors[][3] = {{29, 0, 6}, {114, 2, 10}, {97, 23, 25}};   // zone, actors a-b (code 0)
static EWRAM_DATA struct
{
    u16 zone;            // zone + 1 the applied areas belong to
    s16 x[BW_BLOCKERS_MAX], y[BW_BLOCKERS_MAX];   // the applied area's corner (map grid), x 0x7FFF: none
} sBwBlock = {0};

static void BwBlockerArea(s16 x, s16 y, u16 w, u16 d, bool32 wall)
{
    const struct MapLayout *l = gMapHeader.mapLayout;
    s32 i, j;
    for (j = 0; j < d; j++)
        for (i = 0; i < w; i++)
        {
            s32 mx = x + i - MAP_OFFSET, my = y - j - MAP_OFFSET;   // back from the actor's tile, as Nacrene's
                                                                  // bookshelf (actor 3 at 11,10: rows 7-10)
            bool32 own = TRUE;
            if (!wall)
            {
                if (l == NULL || mx < 0 || my < 0 || mx >= l->width || my >= l->height)
                    continue;
                own = (l->map[my * l->width + mx] & MAPGRID_COLLISION_MASK) != 0;
            }
            MapGridSetMetatileImpassabilityAt(x + i, y - j, own);
        }
}

static void BwBlockerCollision(void)
{
    u16 zone = BwScript_CurrentZone();
    u32 i, k = 0;
    if (sBwBlock.zone != zone + 1)
    {
        sBwBlock.zone = zone + 1;
        for (i = 0; i < BW_BLOCKERS_MAX; i++)
            sBwBlock.x[i] = 0x7FFF;
    }
    // the Gyms' OBJ code 0 actors (Castelia's walls, Icirrus's bridge ends, Driftveil's 23-25): Black's
    // registry gives code 0 the same entry as 185 - drawn as nothing; in the way as themselves
    for (i = 0; i < ARRAY_COUNT(sBwInvisibleActors); i++)
    {
        u32 a;
        if (sBwInvisibleActors[i][0] != zone)
            continue;
        for (a = sBwInvisibleActors[i][1]; a <= sBwInvisibleActors[i][2]; a++)
        {
            struct ObjectEvent *o = ActorObject(a);
            if (o && o->active && o != &gObjectEvents[gPlayerAvatar.objectEventId])
                o->invisible = TRUE;
        }
    }
    if (!BW_B2 && zone == 7)
        return;
    for (i = 0; i < ARRAY_COUNT(sBwBlockers); i++)
    {
        const s16 *b = sBwBlockers[i];
        struct ObjectEvent *o;
        s16 x = 0x7FFF, y = 0;
        if (b[0] != zone)
            continue;
        o = ActorObject(b[1]);
        if (o && o->active && o != &gObjectEvents[gPlayerAvatar.objectEventId])
        {
            o->invisible = TRUE;
            x = o->currentCoords.x;
            y = o->currentCoords.y;
            if (!BW_B2 && zone == 97)      // Driftveil Gym's stand at one height: BwDriftveilCollision's walls, so
            {                    // not in the way as objects (an elevation the player is never at)
                o->currentElevation = o->previousElevation = 14;
                continue;
            }
        }
        if (b[4] * b[5] <= 1 || k >= BW_BLOCKERS_MAX)   // one tile: the object itself is in the way
            continue;
        if (sBwBlock.x[k] != 0x7FFF && (sBwBlock.x[k] != x || sBwBlock.y[k] != y))
            BwBlockerArea(sBwBlock.x[k], sBwBlock.y[k], b[4], b[5], FALSE);
        if (x != 0x7FFF)
            BwBlockerArea(x, y, b[4], b[5], TRUE);
        sBwBlock.x[k] = x;
        sBwBlock.y[k] = y;
        k++;
    }
}

// --- Castelia Gym's honey walls (overlay 38). Black's hook on a step's way (0x021f3a88: the tile ahead,
// only facing up or down) looks it up in the seven walls (0x021f4694 via 0x021f3a08): a wall's own tile
// while it stands (work +72 + 4w = 0): it wobbles (0x021f407c: object 33 in its place, clip 0 / 1 by the
// direction, SE 0x6C5); beside it (x - 1 / x + 1): 0x021f3f40, the same with clip 2 / 3 (object 34 once
// it's gone); its tile once it's gone: you push through (0x021f3b3c): object 34 (clip 0 / 1, stopped) in
// its place; while the direction is held (0x0203630c & 0x40 / 0x80), every second field tick a unit on
// (fx 1 << 12; the clip's frame = units / 2; SE 0x6C2 at the first frame); at 32 units (two tiles) a walk
// step on (0x021f4608 / 0x021f4600: Black's walk up / down), SE 0x6C3, the clip plays out; let go and
// you're pushed back to where you started, a unit more each tick (0x021f3dfc: SE stop, SE 0x6C4).
// Ours: a unit is a pixel of the player's sprite (the camera follows it as on a walk).
static EWRAM_DATA struct
{
    u8 kind;             // 0 a wobble, 1 pushing through
    u8 state, dir, obj, wallObj, clip, step, hold, se;
} sBwHoney = {0};

static bool8 BwHoneyEventNative(void)
{
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    struct Sprite *sp = &gSprites[pl->spriteId];
    s32 sign = sBwHoney.dir ? 1 : -1;
    if (sBwHoney.state == 2 && !ObjectEventClearHeldMovementIfFinished(pl))
        return FALSE;
    if (!BwG3dTickNow())
        return FALSE;
    if (sBwHoney.kind == 1 && sBwHoney.state == 0)          // 0x021f3c56
    {
        if (JOY_HELD(sBwHoney.dir ? DPAD_DOWN : DPAD_UP))
        {
            if (++sBwHoney.hold < 2)
                return FALSE;
            sBwHoney.hold = 0;
            sBwHoney.step++;
            sp->y += sign;
            if (!sBwHoney.se && sBwHoney.step / 2)
            {
                PlayBwSE(0x6C2, 0);
                sBwHoney.se = 1;
            }
            BwG3dSetFrame(34, sBwHoney.clip, (sBwHoney.step / 2) << 12);
            if (sBwHoney.step < 32)
                return FALSE;
            // 0x021f3cfe: through - two tiles on, a walk step more, the clip on to its end
            MoveObjectEventToMapCoords(pl, pl->currentCoords.x, pl->currentCoords.y + 2 * sign);
            ObjectEventSetHeldMovement(pl, sign > 0 ? MOVEMENT_ACTION_WALK_NORMAL_DOWN : MOVEMENT_ACTION_WALK_NORMAL_UP);
            BwG3dStop(34, sBwHoney.clip, FALSE);
            PlayBwSE(0x6C3, 0);
            sBwHoney.state = 2;
            return FALSE;
        }
        BwGimSE(BW_GIM_SE_STOP, 0);                         // 0x021f3dfc: pushed back
        sBwHoney.state = 1;
        sBwHoney.hold = 0;
        sBwHoney.se = 0;
    }
    if (sBwHoney.kind == 1 && sBwHoney.state == 1)
    {
        u32 d = ++sBwHoney.hold;
        if (d > sBwHoney.step)
            d = sBwHoney.step;
        sBwHoney.step -= d;
        sp->y -= sign * (s32)d;
        if (!sBwHoney.se && sBwHoney.step / 2)
        {
            PlayBwSE(0x6C4, 0);
            sBwHoney.se = 1;
        }
        BwG3dSetFrame(34, sBwHoney.clip, (sBwHoney.step / 2) << 12);
        if (sBwHoney.step)
            return FALSE;
    }
    else if (!BwG3dEnded(sBwHoney.obj, sBwHoney.clip))     // a wobble's / the way through's clip
    {
        return FALSE;
    }
    BwG3dValid(sBwHoney.obj, sBwHoney.clip, FALSE);
    BwG3dShow(sBwHoney.obj, FALSE);
    BwG3dShow(sBwHoney.wallObj, TRUE);
    return TRUE;
}

static void Script_BwHoneyEvent(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, BwHoneyEventNative);
    ctx->waitAfterCallNative = TRUE;
}

static void BwHoneyCheck(u32 set)
{
    static u8 sBuf[6];
    struct ObjectEvent *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 w, fn;
    s16 ox, oy, x, z;
    u8 dir;
    if (set != BW_GIM_CASTELIA_GYM || ScriptContext_IsEnabled() || ArePlayerFieldControlsLocked() || !IsPlayerStandingStill())
        return;
    if (pl->facingDirection == DIR_NORTH && JOY_HELD(DPAD_UP))
        dir = 0;
    else if (pl->facingDirection == DIR_SOUTH && JOY_HELD(DPAD_DOWN))
        dir = 1;
    else
        return;
    BwScript_ZoneOrigin(&ox, &oy);
    x = pl->currentCoords.x - MAP_OFFSET + ox;
    z = pl->currentCoords.y - MAP_OFFSET + oy + (dir ? 1 : -1);
    for (w = 0; w < 7; w++)
        if (z == sBwCasteliaWallPos[w][2] >> 16 && x >= (sBwCasteliaWallPos[w][0] >> 16) - 1 && x <= (sBwCasteliaWallPos[w][0] >> 16) + 1)
            break;
    if (w == 7)
        return;
    memset(&sBwHoney, 0, sizeof(sBwHoney));
    sBwHoney.dir = dir;
    if (x != sBwCasteliaWallPos[w][0] >> 16)                // 0x021f3f40: beside it
    {
        sBwHoney.obj = sBwGym.casteliaWall[w] ? 34 : 33;
        sBwHoney.wallObj = (sBwGym.casteliaWall[w] ? 25 : 18) + w;
        sBwHoney.clip = 2 + dir;
    }
    else
    {
        sBwHoney.kind = sBwGym.casteliaWall[w];              // 0x021f3b3c / 0x021f407c
        sBwHoney.obj = sBwHoney.kind ? 34 : 33;
        sBwHoney.wallObj = (sBwHoney.kind ? 25 : 18) + w;
        sBwHoney.clip = dir;
    }
    BwG3dShow(sBwHoney.wallObj, FALSE);
    BwG3dShow(sBwHoney.obj, TRUE);
    BwG3dSetPos(sBwHoney.obj, sBwCasteliaWallPos[w]);
    BwG3dPlay(sBwHoney.obj, sBwHoney.clip, sBwHoney.kind == 1, 0);
    if (sBwHoney.kind == 0)
        PlayBwSE(0x6C5, 0);
    BW_GIM_LOG("[gim] castelia: wall %d %s (dir %d)", w, sBwHoney.kind ? "push" : "wobble", dir);
    fn = (u32)(uintptr_t)Script_BwHoneyEvent;
    sBuf[0] = SCR_OP_CALLNATIVE;
    sBuf[1] = fn;
    sBuf[2] = fn >> 8;
    sBuf[3] = fn >> 16;
    sBuf[4] = fn >> 24;
    sBuf[5] = SCR_OP_END;
    ScriptContext_SetupScript(sBuf);
}

// every overworld frame (src/overworld.c): the zone's models set up when it changes (as Black's field
// makes its gimmick when it starts in a zone - after the zone's init script), one field tick of them
// every second frame, and what the page draws
void BwScript_GimmickFrame(void)
{
    u16 zone = BwScript_CurrentZone();
    u32 set = 0, i;
    BwRushFrame();
    // Black's sets are Black's zones: Black 2 numbers its zones differently (its zone 63 is Elesa's runway,
    // not Black's coaster) and has its own gimmick overlays
    for (i = 0; i < ARRAY_COUNT(sBwG3dZones) && !BW_B2; i++)
        if (sBwG3dZones[i][0] == zone)
            set = sBwG3dZones[i][1];
    for (i = 0; i < ARRAY_COUNT(sB2G3dZones) && BW_B2; i++)
        if (sB2G3dZones[i][0] == zone)
            set = sB2G3dZones[i][1];
    // overlay 65 0x021f36c0: Black's time zones 3 and 4 (night, late night) have the other birds
    if (set == BW_GIM_NUVEMA_DAY && GetTimeOfDay() == TIME_NIGHT)
        set = BW_GIM_NUVEMA_NIGHT;
    if (zone + 1 != sBwG3dZone || set != sBwG3dKey)
    {
        if (zone + 1 != sBwG3dZone)
            sBwNuvemaBirds = FALSE;
        if (sBwG3dKey == BW_GIM_NIMBASA)       // the Gym's gimmick ends (overlay 39 0x021f3cd8): the
            BwNimbasaLoopStop();                // rolling loop off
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
    BwBlockerCollision();
    BwHoneyCheck(set);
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
// Ours are kept in the save as Black's are: SaveBlock3's unovaSubway (play = block 57's fields above,
// rec = block 58's, with its best streaks)
#define sBwSubwayPlay (gSaveBlock3Ptr->unovaSubway.play)
#define sBwSubwayRec  (gSaveBlock3Ptr->unovaSubway.rec)
// the work (0x021c9934 allocates it): +8 the members to choose (0x021ca270), +9 the play mode,
// u16 +12 bits (1-2, 5-7, 8, 9, 10-11, 12: what 0x137-0x163 set), u16 +14 the streak this ride,
// u16 +16, +30.. the members' party slots, u16 +50.. the trainers of the ride. Black copies what a
// rest needs into block 57 (0x132 / 0x141) and back (0x143, 0x158 mode != 0); ours keeps the work
// itself in the save (SaveBlock3's unovaSubway.work), so a rested ride goes on from it
#define sBwSubway (gSaveBlock3Ptr->unovaSubway.work)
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

// 0x132 / 0x141 (0x021c9bcc / 0x021c9cac): the challenge kept for a rest - block 57 bit 1 (sub 0x03: the
// platform's entry script, global 882 entry 1, resumes the ride when it's set with work 0x4130 == 1) and
// the special location: the play mode's platform (zones 0x021dadac: 67 69 71 71 73 68 70 72 72) at its spot
// (0x021dae50: 11.5, 15.5 on each, beside the attendant). Ours: the continue-game warp the Frontier uses
static void BwSubwayKeepForRest(void)
{
    static const u8 sZone[9] = {67, 69, 71, 71, 73, 68, 70, 72, 72};
    u16 mode = BW_SUB_MODE();
    u32 i;
    sBwSubwayPlay.flags |= 2;
    for (i = 0; mode < 9 && i < BW_COUNT(ZoneMaps); i++)
    {
        if (BW_TAB(ZoneMaps)[i].zone == sZone[mode])
        {
            struct WarpData *w = &gSaveBlock1Ptr->continueGameWarp;
            w->mapGroup = BW_TAB(ZoneMaps)[i].map >> 8;
            w->mapNum = BW_TAB(ZoneMaps)[i].map & 0xFF;
            w->warpId = WARP_ID_NONE;
            w->x = 11 - BW_TAB(ZoneMaps)[i].x;
            w->y = 15 - BW_TAB(ZoneMaps)[i].y;
            SetContinueGameWarpStatus();
            break;
        }
    }
}

// --- the Battle Subway's battles (Black ov21 0x021c9e8c / 0x021cbd90 the ride's trainers, ov10 0x021681c8 the
// battle setup, 0x021684e8 / 0x02168924 the foes' Pokémon, 0x021c9db0 the BP). Black's trainers and Pokémon:
// src/data/bw_subway.h (bw/subway.py). Our battle is the expansion's, with Black's trainer and Pokémon.
#include "data/bw_subway.h"

void ChoosePartyForBattleFrontier(void);

// the battle's trainers: 0 trainer a, 1 trainer b (Multi), 2 the Multi partner
static EWRAM_DATA struct Trainer sBwSubwayFoe[3] = {0};
static EWRAM_DATA struct TrainerMon sBwSubwayFoeMons[3][4] = {0};
static EWRAM_DATA u8 sBwSubwayFoeEvs[3][4][6] = {0};
static EWRAM_DATA struct
{
    bool8 picked;    // 0x12D: members chosen
    bool8 battling;  // a subway battle is on: our party is the level-50 copy
    bool8 won;       // 0x14C: the last battle's result
    bool8 talkB;     // Multi: trainer b's line shown
} sBwSubwayRide = {0};

const struct Trainer *PW_WorldsTrainer(void);   // the World Championships (src/pw_worlds.c)

const struct Trainer *BwSubway_Trainer(u32 which)
{
    if (PW_WorldsTrainer() != NULL)
        return PW_WorldsTrainer();
    return &sBwSubwayFoe[which < ARRAY_COUNT(sBwSubwayFoe) ? which : 0];
}

static bool32 BwSubwayMulti(u16 mode)
{
    return mode == 2 || mode == 3 || mode == 7 || mode == 8;
}

// this battle's trainer a (0x15F's index: won, Multi modes won * 2 + a)
static u16 BwSubwayFoeId(u16 a)
{
    u16 i = sBwSubwayPlay.won;
    if (BwSubwayMulti(BW_SUB_MODE()))
        i = i * 2 + a;
    return i < ARRAY_COUNT(sBwSubway.trainer) ? sBwSubway.trainer[i] : 0;
}

// 0x021cbd90: the trainer for battle `battle` (0-6) of round `round` (the streak / 7). Normal trains (modes
// 0-4): rounds 0-2 from 0..49 / 30..69 / 50..109, battle 7 of rounds 0-1 from 50..69 / 70..89, round 2's
// battle 7 the boss; past round 2: trainer 0. Super trains (5-8): rounds 0-3 from 110..159 / 140..179 /
// 160..199 / 180..219, battle 7 from 160..179 / 180..199 / 200..219 / 220..239; later 200..299, round 6's
// battle 7 the boss. Bosses (0x132-0x139): singles 306 / 307 (Super), doubles 308 / 309, Multi 311 (310
// for the second trainer) / 313 (312). Wi-Fi (4): 0
static u16 BwSubwayDraw(u16 round, u16 battle, u16 mode, u8 second)
{
    static const u16 sNormal[3][2] = {{0, 49}, {30, 69}, {50, 109}};
    static const u16 sNormal7[2][2] = {{50, 69}, {70, 89}};
    static const u16 sSuper[4][2] = {{110, 159}, {140, 179}, {160, 199}, {180, 219}};
    static const u16 sSuper7[4][2] = {{160, 179}, {180, 199}, {200, 219}, {220, 239}};
    bool32 super = mode >= 5 && mode <= 8;
    const u16 *range;
    if (mode > 8 || mode == 4)
        return 0;
    if (battle == 6 && round == (super ? 6 : 2))
    {
        switch (mode)
        {
        case 0: case 5: return super ? 307 : 306;
        case 1: case 6: return super ? 309 : 308;
        default:        return super ? (second ? 312 : 313) : (second ? 310 : 311);
        }
    }
    if (!super)
    {
        if (round >= 3 || (battle >= 6 && round >= 2))
            return 0;
        range = battle < 6 ? sNormal[round] : sNormal7[round];
    }
    else
    {
        if (round >= 4)
            return 200 + Random() % 100;
        range = battle < 6 ? sSuper[round] : sSuper7[round];
    }
    return range[0] + Random() % (range[1] - range[0] + 1);
}

// 0x13C (0x021c9e8c): the ride's 7 trainers (Multi: 14, two per battle), none twice
static void BwSubwayDrawRide(void)
{
    u16 mode = BW_SUB_MODE(), round = sBwSubway.streak / 7;
    u32 i, j, n = BwSubwayMulti(mode) ? 14 : 7, tries;
    memset(sBwSubway.trainer, 0xFF, sizeof(sBwSubway.trainer));
    for (i = 0; i < n; i++)
    {
        for (tries = 0; tries < 100; tries++)
        {
            u16 t = BwSubwayMulti(mode) ? BwSubwayDraw(round, i / 2, mode, i & 1) : BwSubwayDraw(round, i, mode, 0);
            for (j = 0; j < i; j++)
                if (sBwSubway.trainer[j] == t)
                    break;
            sBwSubway.trainer[i] = t;
            if (j == i)
                break;
        }
    }
}

// 0x0216883c: the foes' IVs by trainer id
static u8 BwSubwayIv(u16 t)
{
    if (t < 100) return 3;
    if (t < 120) return 6;
    if (t < 140) return 9;
    if (t < 160) return 12;
    if (t < 180) return 15;
    if (t < 200) return 18;
    if (t < 220) return 21;
    return 31;
}

// 0x02168924 / 0x021684e8: trainer t's Pokémon - `count` sets drawn from its list, no species twice and no
// held item twice (after 50 clashes items may repeat); level 50, all IVs BwSubwayIv(t), EVs 510 / the
// number of stats its set flags (at most 255 each), the set's nature, friendship 255 (0 with Frustration).
// unverified: after 50 item clashes Black swaps the item from its table 0x02172084; ours keeps it
// trainer `which` (sBwSubwayFoe) as subway trainer t with `count` of its sets; trainer b and the partner take no
// species already on the trainers before them. unverified: Black's own clash rule between a Multi's trainers
static void BwSubwayBuildFoe(u32 which, u16 t, u32 count, bool32 doubles)
{
    const struct BwSubwayTrainer *tr;
    struct Trainer *foe = &sBwSubwayFoe[which];
    struct TrainerMon *mons = sBwSubwayFoeMons[which];
    u32 n = 0, clashes = 0, tries = 0, k, j, w;
    if (t >= ARRAY_COUNT(sBwSubwayTrainers))
        t = 0;
    tr = &sBwSubwayTrainers[t];
    memset(foe, 0, sizeof(*foe));
    memset(mons, 0, sizeof(sBwSubwayFoeMons[0]));
    if (count > ARRAY_COUNT(sBwSubwayFoeMons[0]))
        count = ARRAY_COUNT(sBwSubwayFoeMons[0]);
    while (n < count && tr->count && tries++ < 500)
    {
        const struct BwSubwaySet *set = &sBwSubwaySets[sBwSubwaySetIds[tr->first + Random() % tr->count]];
        struct TrainerMon *mon = &mons[n];
        u32 flags = 0, ev;
        bool32 ok = set->species != SPECIES_NONE;
        for (w = 0; w < which && ok; w++)
            for (k = 0; k < sBwSubwayFoe[w].partySize; k++)
                if (sBwSubwayFoeMons[w][k].species == set->species)
                    ok = FALSE;
        for (k = 0; k < n && ok; k++)
        {
            if (mons[k].species == set->species)
                ok = FALSE;
            else if (set->item != ITEM_NONE && mons[k].heldItem == set->item && clashes < 50)
            {
                clashes++;
                ok = FALSE;
            }
        }
        if (!ok)
            continue;
        mon->species = set->species;
        mon->heldItem = set->item;
        mon->lvl = 50;
        mon->iv = TRAINER_PARTY_IVS(BwSubwayIv(t), BwSubwayIv(t), BwSubwayIv(t), BwSubwayIv(t), BwSubwayIv(t), BwSubwayIv(t));
        mon->nature = set->nature;
        mon->gender = TRAINER_MON_RANDOM_GENDER;
        mon->ball = POKEBALL_COUNT;
        mon->friendship = 255;
        for (k = 0; k < MAX_MON_MOVES; k++)
        {
            mon->moves[k] = set->moves[k];
            if (set->moves[k] == MOVE_FRUSTRATION)
                mon->friendship = 0;
        }
        for (k = 0; k < 6; k++)
            if (set->evs & (1 << k))
                flags++;
        ev = flags ? min(510 / flags, 255) : 0;
        // Black's bits: HP Atk Def Spe SpA SpD; TrainerMon.ev: HP Atk Def SpA SpD Spe
        {
            static const u8 sBit[6] = {0, 1, 2, 4, 5, 3};
            for (j = 0; j < 6; j++)
                sBwSubwayFoeEvs[which][n][j] = (set->evs & (1 << sBit[j])) ? ev : 0;
        }
        mon->ev = sBwSubwayFoeEvs[which][n];
        n++;
    }
    if (!n)   // (no set fitted: not in Black's data)
    {
        mons[0].species = SPECIES_PATRAT;
        mons[0].lvl = 50;
        mons[0].gender = TRAINER_MON_RANDOM_GENDER;
        mons[0].ball = POKEBALL_COUNT;
        n = 1;
    }
    foe->party = mons;
    foe->partySize = n;
    foe->trainerClass = tr->trainerClass;
    foe->trainerPic = tr->pic;
    foe->battleType = doubles ? TRAINER_BATTLE_TYPE_DOUBLES : TRAINER_BATTLE_TYPE_SINGLES;
    foe->aiFlags = AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_TRY_TO_FAINT | AI_FLAG_CHECK_VIABILITY;
    foe->encounterMusic = TRAINER_ENCOUNTER_MUSIC_MALE;
    StringCopyN(foe->trainerName, tr->name, TRAINER_NAME_LENGTH);
    foe->trainerName[TRAINER_NAME_LENGTH] = EOS;
}

// ov10 0x021681c8: the chosen members (sBwSubway.slot) at level 50 - Black copies them into the battle; ours
// battles with a copy as the party (healed: Black's subway restores them after each battle) and puts the
// real party back afterwards (BwSubwayAfterBattle), so nothing the battle does to them stays
static void BwSubwayBattleParty(void)
{
    struct Pokemon *copy = Alloc(sizeof(struct Pokemon) * 4);
    u32 i, n = 0, count = sBwSubway.type ? sBwSubway.type : 3;
    if (!copy)
        return;
    SavePlayerParty();
    for (i = 0; i < count && i < 4; i++)
    {
        u8 slot = sBwSubway.slot[i];
        if (slot >= PARTY_SIZE || !GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_SPECIES)
         || GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_IS_EGG))
            continue;
        copy[n++] = gParties[B_TRAINER_PLAYER][slot];
    }
    if (!n)   // none chosen (unverified: Black's party select doesn't let this happen): the party's first ones
        for (i = 0; i < PARTY_SIZE && n < count; i++)
            if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) && !GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_IS_EGG))
                copy[n++] = gParties[B_TRAINER_PLAYER][i];
    ZeroPlayerPartyMons();
    for (i = 0; i < n; i++)
    {
        u32 level = 50, exp = gExperienceTables[gSpeciesInfo[GetMonData(&copy[i], MON_DATA_SPECIES)].growthRate][50];
        gParties[B_TRAINER_PLAYER][i] = copy[i];
        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_EXP, &exp);
        SetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL, &level);
        CalculateMonStats(&gParties[B_TRAINER_PLAYER][i]);
    }
    Free(copy);
    CalculatePlayerPartyCount();
    HealPlayerParty();
}

// 0x135 (0x0216c640): the battle with this battle's trainer
// The Multi trains (2, 7; 3 and 8 with a friend, which ours plays with the partner too): trainers a and b with
// two Pokémon each against the player's two and the partner's. Black's partner (sub 0x13A's style in the work's
// bits 5-7: 0 Attack, 1 Defense, 2 Balance) is the other gender's hero: subway trainer 303 + style (Hilda) for
// a male player, 300 + style (Hilbert) for a female one. Ours shows our own Hilbert / Hilda sprites
static u16 BwSubwayPartnerId(void)
{
    return (gSaveBlock2Ptr->playerGender == MALE ? 303 : 300) + min((sBwSubway.bits >> 5) & 7, 2);
}

static u16 BwSubwayFoeB(void)
{
    u16 b = BwSubwayFoeId(1);
    return b < ARRAY_COUNT(sBwSubwayTrainers) ? b : BwSubwayFoeId(0);
}

static bool32 BwSubwayStartBattle(void)
{
    u16 mode = BW_SUB_MODE(), t = BwSubwayFoeId(0);
    bool32 multi = BwSubwayMulti(mode);
    if (mode == 4 || t >= ARRAY_COUNT(sBwSubwayTrainers))
        return FALSE;   // unverified: the Wi-Fi Train has no downloaded data here
    if (multi)
    {
        u16 b = BwSubwayFoeB();
        bool32 male = gSaveBlock2Ptr->playerGender == MALE;
        BwSubwayBuildFoe(0, t, 2, TRUE);
        BwSubwayBuildFoe(1, b, 2, TRUE);
        BwSubwayBuildFoe(2, BwSubwayPartnerId(), 2, TRUE);
        sBwSubwayFoe[2].trainerPic = male ? TRAINER_PIC_PW_HILDA : TRAINER_PIC_PW_HILBERT;
        sBwSubwayFoe[2].encounterMusic = male ? TRAINER_ENCOUNTER_MUSIC_FEMALE : TRAINER_ENCOUNTER_MUSIC_MALE;
    }
    else
    {
        BwSubwayBuildFoe(0, t, sBwSubway.type ? sBwSubway.type : 3, mode == 1 || mode == 6);
    }
    BwSubwayBattleParty();
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_BW_SUBWAY_A;
    TRAINER_BATTLE_PARAM.defeatTextA = sBwSubwayTrainers[t].lost;
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    gNoOfApproachingTrainers = 1;
    if (multi)
    {
        TRAINER_BATTLE_PARAM.opponentB = TRAINER_BW_SUBWAY_B;
        TRAINER_BATTLE_PARAM.defeatTextB = sBwSubwayTrainers[BwSubwayFoeB()].lost;
        gPartnerTrainerId = TRAINER_PARTNER(PARTNER_BW_SUBWAY);
        gNoOfApproachingTrainers = 2;
    }
    FlagSet(B_FLAG_NO_WHITEOUT);    // a loss goes back to the train (the party is put back afterwards)
    gPwSubwayBattle = TRUE;
    sBwSubwayRide.battling = TRUE;
    sBwSubwayRide.won = FALSE;
    BattleSetup_StartTrainerBattle();
    return TRUE;
}

// the battle's end (BW_WAIT_BATTLE): the real party back, the result for 0x14C
static void BwSubwayAfterBattle(void)
{
    if (!sBwSubwayRide.battling)
        return;
    sBwSubwayRide.battling = FALSE;
    sBwSubwayRide.won = PlayerWon();
    gPwSubwayBattle = FALSE;
    if (gPartnerTrainerId == TRAINER_PARTNER(PARTNER_BW_SUBWAY))
        gPartnerTrainerId = TRAINER_NONE;
    FlagClear(B_FLAG_NO_WHITEOUT);
    LoadPlayerParty();
}

// 0x139 (0x021c9db0): BP for the ride just cleared, added to ours (the Battle Frontier's, at most 9999).
// Table 0x021dacdc by the mode's row and the ride count - 2 (0-9): normal trains 3, 3, 3, then 0; Super
// trains 5, 6, 7, 8, 9, then 10. A ride ending with a boss: 10 (normal) / 30 (Super). At least 1.
// unverified: Black marks the boss ride in the work's bits 14-15; ours looks at the ride's last trainer
static u16 BwSubwayAwardBp(void)
{
    static const u8 sNormal[10] = {3, 3, 3, 0, 0, 0, 0, 0, 0, 0};
    static const u8 sSuper[10] = {5, 6, 7, 8, 9, 10, 10, 10, 10, 10};
    u16 mode = BW_SUB_MODE(), last = sBwSubway.trainer[BwSubwayMulti(mode) ? 12 : 6];
    bool32 super = mode >= 5 && mode <= 8;
    s32 i = (mode < 9 ? sBwSubwayRec.count[mode] : 0) - 2;
    u16 bp;
    if (mode == 4)
        bp = 5;   // unverified: the Wi-Fi Train's table (0x021dad18 by rank) isn't read here
    else if (last >= 306 && last <= 313)
        bp = super ? 30 : 10;
    else
        bp = (super ? sSuper : sNormal)[i < 0 ? 0 : i > 9 ? 9 : i];
    if (!bp)
        bp = 1;
    gSaveBlock2Ptr->frontier.battlePoints = min(gSaveBlock2Ptr->frontier.battlePoints + bp, 9999);
    return bp;
}

// 0x130 (0x021c9d70, lost) / 0x131 (0x021c9ffc, a ride cleared): block 58's streak and best streak for the
// mode; a loss ends the count, a cleared ride adds one; block 57's won count back to 0
static void BwSubwayRecord(bool32 cleared)
{
    u16 m = BW_SUB_MODE();
    if (m < 9)
    {
        sBwSubwayRec.streak[m] = sBwSubway.streak;
        if (sBwSubwayRec.best[m] < sBwSubway.streak)   // block 58 +26 (0x0200daec keeps the larger)
            sBwSubwayRec.best[m] = sBwSubway.streak;
        if (!cleared)
            sBwSubwayRec.count[m] = 0;
        else if (sBwSubwayRec.count[m] < 0xFFFE)
            sBwSubwayRec.count[m]++;
    }
    sBwSubwayPlay.won = 0;
}

// 0x160 / 0x140 (0x0216c6e8 events 6 / 5): actor `actor` shows this battle's trainer a, then walks in. Black
// places it from the car's layout (0x021b09d8); ours three tiles right of the player, facing them (the
// ride script then walks each a step: player right, trainer left). unverified: Black's exact spot
static void BwSubwayTrainerActor(u16 a, u16 actor)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    u16 t = BwSubwayFoeId(a);
    u16 obj = t < ARRAY_COUNT(sBwSubwayTrainers) ? sBwSubwayTrainers[t].objCode : 10;
    struct ObjectEvent *o = ActorObject(actor);
    s16 x, z;
    if (o)   // the car's own script placed it ((9, 4); Multi (9, 5) / (9, 3)): it keeps its spot, our look
    {
        if (o->graphicsId != BwObjCodeGfx(obj))
            ObjectEventSetGraphicsId(o, BwObjCodeGfx(obj));
        return;
    }
    x = gSaveBlock1Ptr->pos.x + (m ? m->x : 0) + 3 + 2 * a;   // none yet: three tiles right of the player
    z = gSaveBlock1Ptr->pos.y + (m ? m->y : 0);
    NewActor(x, z, 2, actor, obj);
}
#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_ACTOR_PATH:
        if (BwActorPathStep())
            return TRUE;
        break;
    case BW_WAIT_LIFT_RIDE:
        if (BwLiftRideStep())
            return TRUE;
        break;
    case BW_WAIT_SUBWAY_PARTY:   // back on the field: the chosen slots (gSelectedOrderFromParty, 1-based)
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        {
            u32 i;
            for (i = 0; i < ARRAY_COUNT(sBwSubway.slot); i++)
                sBwSubway.slot[i] = (i < MAX_FRONTIER_PARTY_SIZE && gSelectedOrderFromParty[i]) ? gSelectedOrderFromParty[i] - 1 : 0xFF;
        }
        sBwSubwayRide.picked = gSelectedOrderFromParty[0] != 0;
        break;
    case BW_WAIT_SUBWAY_TALK:    // the trainer's line printed, then a button: the battle
        if (!IsFieldMessageBoxHidden() || !JOY_NEW(A_BUTTON | B_BUTTON))
            return TRUE;
        if (!sBwSubwayRide.talkB)
        {
            sBwSubwayRide.talkB = TRUE;
            ShowMessage(sBwSubwayTrainers[BwSubwayFoeB()].before);
            sVm.wait = BW_WAIT_SUBWAY_TALK;   // (ShowMessage's own wait would skip the battle)
            return TRUE;
        }
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
        if (BwSubwayStartBattle())
        {
            sVm.battleDest = 0;
            sVm.wait = BW_WAIT_BATTLE;
            return TRUE;
        }
        break;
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
        case BW_G3D_LIFT:
            if (BwLiftStep())
                return TRUE;
            break;
        case BW_G3D_DRAGON:
            if (B2DraydenStep())
                return TRUE;
            break;
        case BW_G3D_ELESA:
            if (sB2Elesa.runStep)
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
            sBwGym.casteliaWall[6] = 1;    // ov37 0x021f37f4: the entrance's wall (work +96) is always gone
            sBwG3dZone = 0;               // the gimmick's models are set up from it (ov38 0x021f36c0)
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
                PushScript(3 + (n != 0), BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, TRUE);
                break;
            case 2:                        // until the cocoon's animation 0 has ended
                sBwGymCocoon = 3;
                Top()->pc -= 4;
                if (!BwG3dEnded(32, 0))
                    BwG3dWaitFor(BW_G3D_ENDED, 32, 0, 0);
                break;
            default:
                sBwGymCocoon = 0;
                PushScript(5 + (n != 0), BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, TRUE);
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
        case 0x18A: // (Black 0x021b268c -> 0x021f42a8): arriving on the Gym floor from above: the camera lets go
                    // (whether it followed kept, +16), the elevator (model 7) and the player at height 55, for
                    // 0x191(0)'s ride down
            BwLiftHold(7, 55 << 16);
            break;
        case 0x18B: // (Black 0x021b269c -> overlay 44 0x021f3970): the same at the entrance (zone 98): model 0
                    // and the player at height -5, for 0x192(0)'s ride up
            BwLiftHold(0, -5 << 16);
            break;
        case 0x190: // (lift) (Black 0x021b25dc -> 0x021f398c, event 0x021f3ac1): one of the Gym's six lifts goes
        {           // to its other height (0x021f4480: A, B) with the people standing on it; waits
            u16 n = Read16();
            u32 *w = BwGimmickWork();
            if (n >= 6)
            {
                sVm.wait = BW_WAIT_FRAMES;    // no event: the handler only yields
                sVm.waitFrames = 1;
                break;
            }
            memset(&sBwLift, 0, sizeof(sBwLift));
            sBwLift.kind = BW_LIFT_LIFT;
            sBwLift.n = n;
            sBwLift.cur = sBwDriftveilLiftY[n][w[n] ? 1 : 0];
            sBwLift.to = sBwDriftveilLiftY[n][w[n] ? 0 : 1];
            sBwLift.speed = n == 5 ? 0x8000 : 0x4000;           // a field tick; lift 5 faster
            if (sBwLift.to < sBwLift.cur)
                sBwLift.speed = -sBwLift.speed;
            BwG3dWaitFor(BW_G3D_LIFT, n, 0, 0);
            break;
        }
        case 0x191: // (up) (Black 0x021b2614 -> 0x021f3a28, event 0x021f3d79): the elevator (model 7) between the
        case 0x192: // Gym floor and the entrance: up != 0 from 50 up to 55 (leaving), 0 from 55 down to 50 (after
        {           // 0x18A). 0x192 (down) (Black 0x021b2650 -> overlay 44 0x021f3770, event 0x021f37f1): the
                    // entrance's (zone 98, model 0): down != 0 from 0 to -5, 0 from -5 up to 0 (after 0x18B). Waits
            bool32 leave = Read16() != 0, gym = op == 0x191;
            u32 obj = gym ? 7 : 0;
            s32 at = gym ? 50 << 16 : 0, away = gym ? 55 << 16 : -5 << 16;
            bool8 bound = sBwLift.camBound;
            memset(&sBwLift, 0, sizeof(sBwLift));
            sBwLift.kind = gym ? BW_LIFT_ELEVATOR : BW_LIFT_ENTRANCE;
            sBwLift.n = obj;
            sBwLift.up = leave;
            sBwLift.camBound = bound;
            sBwLift.cur = leave ? at : away;
            sBwLift.to = leave ? away : at;
            sBwLift.speed = sBwLift.to > sBwLift.cur ? 0x2000 : -0x2000;
            sBwLift.held = TRUE;
            sBwLift.zone = BwScript_CurrentZone() + 1;
            if (!leave)                           // arriving: the doors' clip 0 bound (0x021be700)
            {
                BwG3dValid(obj, gym ? 1 : 0, TRUE);
                BwG3dValid(obj, gym ? 0 : 1, FALSE);
            }
            BwG3dWaitFor(BW_G3D_LIFT, obj, 0, 0);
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
            u16 part = BwFlex(Read16());
            u16 side = BwFlex(Read16());
            if (part < 3)
                BwG3dOpelucidClip(part * 5 + (side ? 4 : 3), 1, 0, 0x6D3, 0xFFFF);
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
        {           // its two slots make (0x021f3bc8: 0 0 -> 0, 0 x -> 3, x 0 -> 2, x x -> 1): the dragon
                    // (model part * 5) plays the clip from the old stance to the new (0x021f3be8) with SE
                    // 0x6D4, then SEStop, SE 0x6D9; waits. Not here: 0x021f4078's new rail lines for the
                    // stance (which arms you can walk on; src/bw_rail.c)
            u16 part = BwFlex(Read16());
            u32 *w = BwGimmickWork();
            if (part < 3)
            {
                u32 *p = &w[part * 3];
                u32 to = !p[1] ? (!p[2] ? 0 : 3) : (!p[2] ? 2 : 1);
                s8 clip = sBwOpelucidStanceClip[p[0] & 3][to];
                p[0] = to;
                if (clip >= 0)
                    BwG3dOpelucidClip(part * 5, 8, clip, 0x6D4, 0x6D9);
                else                       // the same stance: Black's table gives clip -6, unbound (nothing
                    BwG3dOpelucidPose(part);   // plays; unverified: whether its wait then ends at once)
            }
            break;
        }
        case 0x19A: // (part, slot) (Black 0x021b27b4 -> 0x021f3ad0, event 0x021f3c8d): the slot (model part *
        {           // 5 + 1, slot 1: + 2) flips (its word: 0 <-> 1) and plays clip <new word> of its 2 with
                    // SE 0x6FC, then SEStop, SE 0x6FD; waits
            u16 part = BwFlex(Read16());
            u16 slot = BwFlex(Read16());
            u32 *w = BwGimmickWork();
            if (part < 3 && slot < 2)
            {
                u32 *s = &w[part * 3 + 1 + slot];
                *s = !*s;
                BwG3dOpelucidClip(part * 5 + 1 + slot, 2, *s, 0x6FC, 0x6FD);
            }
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
        {           // effect deletes the actor (0x021c1f26: 0x0216de94 -> 0x0216cf2c). Black's flight is a 3D
                    // model; ours is the expansion's flying bird (FLDEFF_NPCFLY_OUT, as Lilycove's rival):
                    // the bird crosses, Alder goes 15 frames in, the script waits for the bird (32 frames).
                    // The command runs again for its second part (pc stays on it), as 0x1BB.
            u16 a = BwFlex(Read16());
            f->pc -= 4;
            if (!sBwFlyPhase)
            {
                gFieldEffectArguments[0] = 1;
                FieldEffectStart(FLDEFF_NPCFLY_OUT);
                sBwFlyPhase = 1;
                sVm.waitFrames = 15;
                sVm.wait = BW_WAIT_FRAMES;
                break;
            }
            sBwFlyPhase = 0;
            f->pc += 4;
            SetActorVisible(a, FALSE);
            DropCompanion(a);
            sVm.waitFrames = 20;
            sVm.wait = BW_WAIT_FRAMES;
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
        case 0x15B: // (actor) (Black 0x021d1a04 -> 0x021d182c): a transform on the actor (BwActorPathStep)
        {
            static const s16 zero[4] = {0, 0, 0, -1};
            sBwActorPath.actor = BwFlex(Read16());
            sBwActorPath.on = TRUE;
            sBwActorPath.playing = FALSE;
            BwActorPathSet(zero);
            break;
        }
        case 0x15D: // NetConnectWiFiClub(anim) (Black 0x021d1a74 -> 0x021d1894): the actor flies path anim
        {           // (a/2/0/3) from its first frame
            u16 path = BwFlex(Read16());
            if (sBwActorPath.on && path < ARRAY_COUNT(sBwActorPaths))
            {
                sBwActorPath.path = path;
                sBwActorPath.t = 0;
                sBwActorPath.playing = TRUE;
                BwActorPathSet(sBwActorPaths[path].f[0]);
            }
            break;
        }
        case 0x15E: // NetConnectGTS (Black 0x021d1ab0, event 0x021d1a9d): until the path has played
            if (sBwActorPath.playing)
                sVm.wait = BW_WAIT_ACTOR_PATH;
            break;
        case 0x15C: // (Black 0x021d1a54 -> 0x021d1884): the transform taken away
        {
            static const s16 zero[4] = {0, 0, 0, -1};
            BwActorPathSet(zero);
            sBwActorPath.on = sBwActorPath.playing = FALSE;
            break;
        }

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
            if (mode == 0)                                // block 58 if its count for v is set. Others:
            {                                             // from block 57 (fields 0, 10, 5, 8, 9, 6, 7):
                memset(&sBwSubway, 0, sizeof(sBwSubway)); // ours keeps the whole work in the save
                memset(sBwSubway.slot, 0xFF, sizeof(sBwSubway.slot));
                memset(sBwSubway.trainer, 0xFF, sizeof(sBwSubway.trainer));
                sBwSubway.mode = v;
                memset(&sBwSubwayPlay, 0, sizeof(sBwSubwayPlay));
                sBwSubwayPlay.flags = (v & 15) << 2;
                if (v < 9 && sBwSubwayRec.count[v])
                    sBwSubway.streak = sBwSubwayRec.streak[v];
            }
            else
            {
                sBwSubway.mode = BW_SUB_MODE();
                sBwSubwayPlay.flags &= ~2;   // the rested ride resumed. unverified: where Black clears bit 1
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
            case SUBWAY_SUB(0x2C):  // the subway's Yes / No (a: 1 the cursor on No) -> dest: 0 yes, 1 no. Each of the
                // train's three uses follows a question ("Cancel your challenge?" - Retire -, "Delete your existing
                // Battle Video...?"); read as a location before, it left dest alone and Retire never went through
                sVm.yesNoDest = dest;
                if (!sVm.immediate)
                {
                    sVm.waitFrames = 0;
                    sVm.wait = BW_WAIT_YESNO_DELAY;
                }
                break;
            case SUBWAY_SUB(0x04):  // the special location (gamedata +0x168, 0x0201289c) = here, facing; flag 0x966 set.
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
            case SUBWAY_SUB(0x0C): r = BW_OBJ_PW_PLAYER; break;   // the player's OBJ (0x021d890c [gender][0]: Black's 1 / 4).
                                                                  // Ours: our player's own look (NewActor)
            case SUBWAY_SUB(0x1F):  // the other gender's (0x021a31a4: Black's 4 / 1): the Multi partner. Ours: our
                                    // Hilbert / Hilda sprites (NewActor)
                r = gSaveBlock2Ptr->playerGender == MALE ? BW_OBJ_PW_HILDA : BW_OBJ_PW_HILBERT;
                break;
            case SUBWAY_SUB(0x0D):  // actor a's flag 4 set (b == 1) or cleared (0x0216dac8). Ours: the player hidden
                                    // (the car's script sets it on the player, warped to (7, 4), and shows its own
                                    // stand-in instead). unverified that flag 4 hides: others (the platform's partner) untouched
                if (a == 0xFF && BwScript_CurrentZone() == 75   // the car (zone 75) only
                 && !BwPend(BW_PENDING_HIDE_PLAYER, 0, 0, 0, 0, 0, b != 0))
                    gObjectEvents[gPlayerAvatar.objectEventId].invisible = (b != 0);
                break;
            case SUBWAY_SUB(0x17):  // actor a's height set to b, flag 0x200 set (0x0216e014, 0x0216db4c): ours has no heights
            case SUBWAY_SUB(0x18):  // actor a's flag 0x200 cleared
            case SUBWAY_SUB(0x23):  // actor a: 0x0216d5e0(b)
            case SUBWAY_SUB(0x24):  // actor a: 0x0216daf8
            case SUBWAY_SUB(0x12):  // the platform's train (overlay 52 0x021f37c0): line a's model at place b
            case SUBWAY_SUB(0x13):  // its doors' animation a (0x021f380c -> 0x021d024c)
            case SUBWAY_SUB(0x14):  // hidden a (0x021d028c) - BwSubwayTrain
                if (!BW_B2)
                    BwSubwayTrain(sub, a, b);
                break;
            case SUBWAY_SUB(0x0E):  // the train beaten (block 58 bit 0x021dad36[mode]: 4 5 6 6 - 7 8 9 9; Wi-Fi: 1)
            case SUBWAY_SUB(0x0F):  // set it
            {
                static const u8 sBeatBit[9] = {4, 5, 6, 6, 11, 7, 8, 9, 9};
                u8 bit = a < 9 ? sBeatBit[a] : 11;
                if (sub == 0x0E)
                    r = bit == 11 ? 1 : BwSubwayBit(bit, 0);
                else if (bit != 11)
                {
                    BwSubwayBit(bit, 1);
                    // Pokémon World: a Super Train beaten gives its Subway ribbon (ribbons_unova.c).
                    // unverified: the ride's members aren't kept here (sBwSubway.slot), so the party has it.
                    if (a == 5)
                        GiveUnovaRibbonToParty(RIBBON_UNOVA_SUBWAY_SINGLE);
                    else if (a == 6)
                        GiveUnovaRibbonToParty(RIBBON_UNOVA_SUBWAY_DOUBLE);
                    else if (a == 7 || a == 8)
                        GiveUnovaRibbonToParty(RIBBON_UNOVA_SUBWAY_MULTI);
                }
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
                    for (i = 0; i < BW_COUNT(ObjGfx); i++)
                        if (BW_TAB(ObjGfx)[i][1] == o->graphicsId)
                        {
                            r = BW_TAB(ObjGfx)[i][0];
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
                    if (sBwSubwayRec.rank == 10)   // Pokémon World: the Wi-Fi Train's top rank (ribbons_unova.c)
                        GiveUnovaRibbonToParty(RIBBON_UNOVA_SUBWAY_WIFI);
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

            // --- the battles (Black's subway trainers and Pokémon: src/data/bw_subway.h, bw/subway.py)
            case SUBWAY_SUB(0x12C):  // the members' choice (0x0216c538: Black's party select app with the regulation
                                     // of 0x155). Ours: Emerald's frontier choice - the mode's number of members,
                                     // no species or held item twice, no level cap (Black battles them at 50)
                VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
                gSpecialVar_0x8004 = FRONTIER_LVL_OPEN;
                gSpecialVar_0x8005 = sBwSubway.type ? sBwSubway.type : 3;
                if (sVm.messageOpen)
                {
                    HideFieldMessageBox();
                    sVm.messageOpen = FALSE;
                }
                sBwSubwayRide.picked = FALSE;
                ChoosePartyForBattleFrontier();
                ScriptContext_Stop();
                sVm.wait = BW_WAIT_SUBWAY_PARTY;
                return TRUE;
            case SUBWAY_SUB(0x12D): r = sBwSubwayRide.picked; break;   // 0x021c9f44: 1 with the members chosen
            case SUBWAY_SUB(0x12F): r = sBwSubwayPlay.won >= 7; break;  // 0x021c9fd0: the ride's 7 battles won
                                     // unverified: Black also keeps work bit 0 set; ours asks each time
            case SUBWAY_SUB(0x130): BwSubwayRecord(FALSE); break;        // lost: the streak recorded, the count ended
            case SUBWAY_SUB(0x131): BwSubwayRecord(TRUE); break;         // a ride cleared
            case SUBWAY_SUB(0x133): break;   // 0x021ca05c: this battle's trainer(s) loaded into the work (+136): ours builds
                                             // them at 0x135
            case SUBWAY_SUB(0x134):  // 0x021ca150 -> 0x02168aec: trainer a's OBJ code (class table 0x0217208c, else 10)
            {
                u16 t = BwSubwayFoeId(a);
                r = t < ARRAY_COUNT(sBwSubwayTrainers) ? sBwSubwayTrainers[t].objCode : 10;
                break;
            }
            case SUBWAY_SUB(0x135):  // 0x0216c640: the battle (the setup ov10 0x021681c8). The trainer's line before it
            {                        // (a/0/0/2 file 184, 3t): unverified where Black shows it; ours on the field
                u16 t = BwSubwayFoeId(0), m = BW_SUB_MODE();
                if (m == 4 || t >= ARRAY_COUNT(sBwSubwayTrainers))
                {
                    // unverified: the Wi-Fi Train's data isn't converted; no battle (0x14C: not won)
                    sBwSubwayRide.won = FALSE;
                    break;
                }
                sBwSubwayRide.talkB = !BwSubwayMulti(m);   // Multi: trainer b's line next
                ShowMessage(sBwSubwayTrainers[t].before);
                sVm.wait = BW_WAIT_SUBWAY_TALK;
                return TRUE;
            }
            case SUBWAY_SUB(0x139): r = BwSubwayAwardBp(); break;        // the BP for the ride, -> how many
            case SUBWAY_SUB(0x13C): BwSubwayDrawRide(); break;           // the ride's trainers drawn
            case SUBWAY_SUB(0x140):  // (a, actor): event 5 / 6 (0x0216c6e8): actor shows this battle's trainer a
            case SUBWAY_SUB(0x160):
                BwSubwayTrainerActor(a, b);
                break;
            case SUBWAY_SUB(0x144):  // block 57 field 10 (bit 9) = a (0x0200d914)
                sBwSubwayPlay.flags = (sBwSubwayPlay.flags & ~0x200) | ((a & 1) << 9);
                break;
            case SUBWAY_SUB(0x14C): r = sBwSubwayRide.won; break;        // the battle's result (+0x7CC's +140 == 1)
            case SUBWAY_SUB(0x132): case SUBWAY_SUB(0x141):  // the challenge saved to block 57 (0x021c9bcc / 0x021c9cac)
                BwSubwayKeepForRest();                      // for a rest
                break;
            case SUBWAY_SUB(0x143):  // and read back (0x021c9c54): ours keeps the work itself in the save
            case SUBWAY_SUB(0x13F):  // work +0x724 (70 bytes) cleared
            case SUBWAY_SUB(0x142):  // the play mode's platform spot (0x021dae50) as a location: not used here
            case SUBWAY_SUB(0x145):  // 0x021c9b78
            case SUBWAY_SUB(0x149):  // 0x021cb9e4 (field system)
            case SUBWAY_SUB(0x14E):  // won > 0: names to the records (0x0202b578)
            case SUBWAY_SUB(0x14F):  // 0x021ca338 (Wi-Fi)
            case SUBWAY_SUB(0x154):  // the battle party's buffer (+0x7C8) made again (0x021ca1e4)
            case SUBWAY_SUB(0x15E):  // 0x021f388c (the zone overlay)
            case SUBWAY_SUB(0x159): case SUBWAY_SUB(0x15B): case SUBWAY_SUB(0x161):   // links: none here
            case SUBWAY_SUB(0x2D):   // nothing in Black (0x021cb6ca)
                break;
            case SUBWAY_SUB(0x19F): r = 0; break;   // a link running (0x0200fb24): none here
            case SUBWAY_SUB(0x1A0): r = 0; break;   // the link's partner state (+0x7CC): no link here
            default:
                // not done here: apps, the Wi-Fi Train and links (0x67-0x69, 0x6F, 0x12E, 0x14D, 0x153,
                // 0x156, 0x157, 0x15A, 0x15C, 0x190-0x19E); nothing is written
                BW_TRACE("[bw] 15a sub %x not done", sub);
                break;
            }
            if (r >= 0)
                BwVarSet(dest, r);
            break;
        }
#endif
