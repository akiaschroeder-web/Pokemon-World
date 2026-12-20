// Pokémon World: Pokémon Black's rails (piece: "Black's rail system").
//
// In some of Black's areas (Castelia's streets and plaza, Skyarrow and Village Bridge, Victory
// Road, Dragonspiral and Celestial Tower, Gear Station, the Abyssal Ruins, the League) the player
// and people don't walk the tile grid but rails: lines between points, straight or curved, with a
// width, on which a spot is (line, front, side) - `front` tiles along the line from its first
// point, `side` tiles across it. The camera follows the rail's own camera entries.
//
// Everything here is ported from Black's own code (overlay 21 = the field; addresses are Black's):
// - data, location -> world (0x021b7ee4, 0x021b9280, curve functions 0x021b9b7c / 0x021b9c28 /
//   0x021b9d60 with the NitroSDK fixed-point helpers exactly as Black's ARM9 has them),
// - stepping (0x021b80e0, 0x021b810c, 0x021b88dc, 0x021b854c), blocking (0x021b7cd8, 0x021b7de0,
//   0x0219e398, 0x0219e498), the player's rail controller (0x021a596c), the rail actors' movement
//   codes (table 0x021d624c), rail NPC move types (0x45-0x54, 0x021d5e04),
// - rail events (0x0218a278: triggers, step warps, talking, BG events, doors; 0x02162bcc /
//   0x02162aa4 / 0x02162d90 entry offsets and arrival), the grid <-> rail switch (0x021a6f5c /
//   0x021a7010), the slip-down (overlay 63, 0x021f36c0), the rail camera (0x021b79f0, the 20
//   functions at 0x021dddb8) and the camera areas (0x021ab660).
// Black's field runs at 30 ticks a second: the rail logic runs every second frame here.
// Data: src/data/bw_rails.h (tools/pokemon_world/bw/rails.py).

#ifdef PLATFORM_WEB
#include <emscripten.h>
#endif
#include <math.h>
#include "global.h"
#include "event_data.h"
#include "bw_rail.h"
#include "debug.h"
#include "bw_script.h"
#include "event_object_movement.h"
#include "field_camera.h"
#include "field_control_avatar.h"
#include "field_effect_helpers.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "item_menu.h"
#include "overworld.h"
#include "palette.h"
#include "random.h"
#include "script.h"
#include "sound.h"
#include "sprite.h"
#include "start_menu.h"
#include "constants/event_objects.h"
#include "constants/metatile_behaviors.h"
#include "constants/script_commands.h"
#include "constants/songs.h"
#include "platform/web3d.h"

#ifdef PLATFORM_WEB
// (emscripten.h is included at the top, before global.h)
#define RAIL_LOG(...) do { if (sRailTrace) emscripten_log(1, __VA_ARGS__); } while (0)
#else
#define RAIL_LOG(...) do { } while (0)
#endif

u8 GetRunningDirectionAnimNum(enum Direction direction);   // event_object_movement.c

// ---- the data (src/data/bw_rails.h) ---------------------------------------------------------

struct BwRailPoint { s32 line[4], dir[4], width[4], pos[3], cam; };
struct BwRailLine { s32 p1, p2, key, curve, cam, len; };
struct BwRailCam { s32 type; s32 p[8]; };
struct BwRailCurve { s32 type; s32 c[3]; };
struct BwRailBlock { u16 w, h; const u32 *tiles; };
struct BwRail
{
    u16 file, nPoints, nLines, nCams, nCurves, nBlocks;
    const struct BwRailPoint *points;
    const struct BwRailLine *lines;
    const struct BwRailCam *cams;
    const struct BwRailCurve *curves;
    const struct BwRailBlock *blocks;
    s32 tile;                                  // info: tile size (fx32, 0x1000 in every file)
};
struct BwCamAreaEntry { s32 w[18]; };
struct BwRailWarp { u8 index; u16 line, front; s16 side; u16 frontLen, sideWidth, flip; u8 facing, trans; u16 destZone, destWarp; };
struct BwRailBg { u8 index; u16 line, front; s16 side; u16 script, type, cond; };
struct BwRailTrigger { u8 index; u16 line, front; s16 side; u16 frontLen, sideWidth, script, value, work; };
struct BwRailNpc { u8 index; u16 uid, line, front; s16 side; u16 face, move; s16 areaW, areaH; };
struct BwRailZone
{
    u16 zone;
    u8 rail;
    u8 hasDefault;
    u16 defLine, defFront;
    s16 defSide;
    u8 nWarps, nBgs, nTrigs, nNpcs;
    s16 camArea;
    u8 nCamArea;
    u8 nSwitch;
    const struct BwRailWarp *warps;
    const struct BwRailBg *bgs;
    const struct BwRailTrigger *trigs;
    const struct BwRailNpc *npcs;
    const struct BwCamAreaEntry *camAreas;
    const u16 (*switchTiles)[2];
};
struct BwGridToRailWarp { u16 zone; u8 index, facing; u16 w, h; };

#include "data/bw_rails.h"
#include "data/b2_rails.h"   // Black 2's (the same format; its sin/cos table is Black's)

bool32 BwScript_IsB2(void);
#define RAIL_TAB(n) (BwScript_IsB2() ? sB2##n : sBw##n)
#define RAIL_COUNT(n) (BwScript_IsB2() ? ARRAY_COUNT(sB2##n) : ARRAY_COUNT(sBw##n))

// ---- Black's fixed-point helpers (NitroSDK in Black's ARM9, as disassembled) ----------------

static inline s32 FxMul(s32 a, s32 b)        // _ll_mul 0x0209c054, +0x800 >> 12
{
    return (s32)(((s64)a * b + 0x800) >> 12);
}

static s32 FxDiv(s32 a, s32 b)                // 0x0207c768: (a << 32) / b, (q + 0x80000) >> 20
{
    s64 q;
    if (b == 0)
        return 0;
    q = ((s64)a * 0x100000000LL) / b;
    return (s32)((q + 0x80000) >> 20);
}

static u32 Isqrt64(u64 v)
{
    u64 r = 0, bit = (u64)1 << 62;
    while (bit > v)
        bit >>= 2;
    while (bit)
    {
        if (v >= r + bit)
        {
            v -= r + bit;
            r = (r >> 1) + bit;
        }
        else
        {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (u32)r;
}

static void VecMultAdd(s32 fx, const s32 *a, const s32 *b, s32 *out)    // 0x0207cee4 (floor)
{
    u32 i;
    s32 t[3];
    for (i = 0; i < 3; i++)
        t[i] = (s32)(((s64)fx * a[i]) >> 12) + b[i];
    memcpy(out, t, sizeof(t));
}

static void VecScale(const s32 *v, s32 fx, s32 *out)                    // 0x020520a4
{
    u32 i;
    for (i = 0; i < 3; i++)
        out[i] = (s32)(((s64)v[i] * fx + 0x800) >> 12);
}

static s32 VecDot(const s32 *a, const s32 *b)                           // 0x0207ca68
{
    return (s32)(((s64)a[0] * b[0] + (s64)a[1] * b[1] + (s64)a[2] * b[2] + 0x800) >> 12);
}

static void VecCross(const s32 *a, const s32 *b, s32 *out)              // 0x0207cae8
{
    s32 t[3];
    t[0] = (s32)(((s64)a[1] * b[2] - (s64)a[2] * b[1] + 0x800) >> 12);
    t[1] = (s32)(((s64)a[2] * b[0] - (s64)a[0] * b[2] + 0x800) >> 12);
    t[2] = (s32)(((s64)a[0] * b[1] - (s64)a[1] * b[0] + 0x800) >> 12);
    memcpy(out, t, sizeof(t));
}

static s32 VecMag(const s32 *v)                                          // 0x0207cbd0
{
    u64 s = (u64)((s64)v[0] * v[0]) + (u64)((s64)v[1] * v[1]) + (u64)((s64)v[2] * v[2]);
    return (s32)(Isqrt64(s << 2) + 1) >> 1;
}

static void VecNormalize(const s32 *v, s32 *out)                         // 0x0207cca4
{
    s64 s = (s64)v[0] * v[0] + (s64)v[1] * v[1] + (s64)v[2] * v[2];
    u64 q, t;
    u32 r, i;
    s32 o[3];
    if (s <= 0)
    {
        memset(out, 0, 3 * sizeof(s32));
        return;
    }
    q = ((u64)1 << 56) / (u64)s;
    r = Isqrt64((u64)s << 2);
    t = q * r;
    for (i = 0; i < 3; i++)
    {
        u64 p = t * (u64)(s64)v[i];
        s32 hi = (s32)(p >> 32);
        o[i] = (s32)((u32)hi + 0x1000) >> 13;
    }
    memcpy(out, o, sizeof(o));
}

static u16 SinU16(u32 idx)       // ldrh of the sin column of 0x020a1b38
{
    return (u16)sBwSinCos[idx & 0xFFF][0];
}

static s32 BwSinFx(u16 a)
{
    return sBwSinCos[a >> 4][0];
}

static s32 BwCosFx(u16 a)
{
    return sBwSinCos[a >> 4][1];
}

static u16 FxAcosIdx(s32 x)      // 0x0207d184: binary search in the cos column
{
    s32 lo, hi, mid = 0;
    s16 key = (s16)x;
    u32 r1, r0;
    if (x >= 0)
        lo = 0, hi = 0x400;
    else
        lo = 0x400, hi = 0x800;
    while (lo <= hi)
    {
        s16 c;
        mid = (lo + hi) / 2;
        c = sBwSinCos[mid][1];
        if (key == c)
            break;
        if (c < key)
            hi = mid - 1;
        else
            lo = mid + 1;
    }
    r1 = (u32)(2 * mid + 1) << 16;
    r0 = (u32)((s32)r1 >> 12);
    r0 = r1 + (r0 >> 19);
    r0 <<= 3;
    return (u16)(r0 >> 16);
}

static u16 Atan2Idx(s32 y, s32 x)  // FX_Atan2Idx (0x0207cfb8, ARM code: unverified rounding)
{
    double a = atan2((double)y, (double)x);
    s32 v = (s32)(a * (65536.0 / 6.283185307179586) + (a >= 0 ? 0.5 : -0.5));
    return (u16)v;
}

// ---- rail geometry (0x021b9280, 0x021b91f8 and the curve functions) --------------------------

static const struct BwRail *sRail;          // the rail of the zone we are in (NULL: none)
static const struct BwRailZone *sRailZone;

static s32 RailWidth(const struct BwRail *R, s32 li, s32 front16, s32 len16)   // 0x021b9280
{
    const struct BwRailLine *L = &R->lines[li];
    const struct BwRailPoint *P1 = &R->points[L->p1], *P2 = &R->points[L->p2];
    s32 w1 = -1, w2 = -1, den;
    u32 i, f;
    for (i = 0; i < 4; i++)
    {
        if (P1->line[i] != 0xFFFF && P1->line[i] == li)
            w1 = P1->width[i];
        if (P2->line[i] != 0xFFFF && P2->line[i] == li)
            w2 = P2->width[i];
    }
    if (w1 < 0)
        w1 = w2;
    if (w2 < 0)
        w2 = w1;
    den = len16 - 16;
    f = (u32)front16;
    if (f > (u32)den)
        f = (u32)den;
    if (den == 0)
        return w2;
    return (s32)((s32)f * (w2 - w1)) / den + w1;
}

static void Slerp(const s32 *a, const s32 *b, s32 t, s32 *out)    // 0x021b9a50
{
    s32 na[3], nb[3], sum[3];
    u16 ang, sT;
    s32 A, k1, k2;
    u32 i;
    VecNormalize(a, na);
    VecNormalize(b, nb);
    ang = FxAcosIdx(VecDot(na, nb));
    sT = SinU16(ang >> 4);
    if (sT == 0)
    {
        memcpy(out, nb, sizeof(nb));
        return;
    }
    A = (s32)((u32)ang << 12);
    k1 = FxMul(A, 0x1000 - t) >> 16;
    VecScale(na, FxDiv(SinU16(k1), sT), na);
    k2 = FxMul(A, t) >> 16;
    VecScale(nb, FxDiv(SinU16(k2), sT), nb);
    for (i = 0; i < 3; i++)
        sum[i] = na[i] + nb[i];
    VecNormalize(sum, out);
}

static void RadSlerp(const s32 *a, const s32 *b, s32 t, s32 *out)  // 0x021b9b24
{
    static const s32 sZero[3] = {0, 0, 0};
    s32 d[3], ma, mb;
    Slerp(a, b, t, d);
    ma = VecMag(a);
    mb = VecMag(b);
    VecMultAdd(ma + FxMul(mb - ma, t), d, sZero, out);
}

// the world position (fx32) of a spot on line li; FALSE when the line has no curve function
static bool32 CurvePos(const struct BwRail *R, s32 li, s32 front16, s32 len16, s32 side16, s32 *out)
{
    static const s32 sUp[3] = {0, 0x1000, 0};
    const struct BwRailLine *L = &R->lines[li];
    const s32 *P1 = R->points[L->p1].pos, *P2 = R->points[L->p2].pos;
    s32 type, t, s, d[3], n[3], c[3], a[3], b[3], ch[3], r[3], cr[3], v[3], pos[3];
    u32 i;
    if (L->curve == 0xFFFF)
        return FALSE;                                      // 0x021b8848 -> NULL
    type = (L->curve >= 0 && L->curve < R->nCurves) ? R->curves[L->curve].type : 0xFFFF;
    if (type == 0xFFFF)
        return FALSE;                                      // the default curve 0x021d9a30
    if (type < 0 || type >= 3)
        type = 0;                                          // 0x021b8894
    t = FxDiv(front16 << 12, len16 << 12);
    s = FxMul(side16 << 12, R->tile);
    if (type == 0)                                         // 0x021b9b7c
    {
        for (i = 0; i < 3; i++)
            d[i] = P2[i] - P1[i];
        VecMultAdd(t, d, P1, pos);
        VecCross(d, sUp, n);
        VecNormalize(n, n);
        VecMultAdd(s, n, pos, out);
        return TRUE;
    }
    if (type == 1)                                         // 0x021b9c28
    {
        const s32 *C = R->curves[L->curve].c;
        c[0] = C[0];
        c[1] = FxDiv(FxMul(P2[1] - P1[1], front16 << 12), len16 << 12) + P1[1];
        c[2] = C[2];
        for (i = 0; i < 3; i++)
        {
            a[i] = P1[i] - c[i];
            b[i] = P2[i] - c[i];
        }
        a[1] = b[1] = 0;
        for (i = 0; i < 3; i++)
            ch[i] = b[i] - a[i];
        ch[1] = 0;
        VecNormalize(ch, ch);
        RadSlerp(a, b, t, r);
        for (i = 0; i < 3; i++)
            pos[i] = c[i] + r[i];
        VecNormalize(r, n);
        VecCross(n, ch, cr);
        VecMultAdd(cr[1] < 0 ? -s : s, n, pos, out);
        return TRUE;
    }
    {                                                       // 0x021b9d60
        const s32 *C = R->curves[L->curve].c;
        for (i = 0; i < 3; i++)
        {
            a[i] = P1[i] - C[i];
            b[i] = P2[i] - C[i];
            ch[i] = b[i] - a[i];
        }
        VecNormalize(ch, ch);
        RadSlerp(a, b, t, r);
        for (i = 0; i < 3; i++)
            pos[i] = C[i] + r[i];
        if (r[0] != 0 && r[2] != 0)
        {
            v[0] = r[0];
            v[1] = 0;
            v[2] = r[2];
        }
        else
        {
            for (i = 0; i < 3; i++)
                d[i] = P2[i] - P1[i];
            VecCross(d, sUp, v);
        }
        VecNormalize(v, n);
        VecCross(n, ch, cr);
        VecMultAdd(cr[1] < 0 ? -s : s, n, pos, out);
        return TRUE;
    }
}

// ---- rail work: a spot on the rail and a step in progress (Black's 0x7C-byte rail work) -------

struct RailLoc { u16 index; u8 kind; u8 key; s16 side; u16 front; s16 over; };   // over: ours, No Clip: tiles past an end of the line (< 0: before its start)

struct RailWork
{
    s32 line;
    s32 front, len, side, width;    // units (16 a tile): +12, +16, +20, +24
    u8 key;                         // +32
    bool8 moving;                   // +44
    s8 progress;                    // +45
    u8 stepKey;                     // +46
    u8 speed;                       // +48
    u8 lastKey;                     // +50
    bool8 moved;                    // +52
    s32 pos[3];                     // +56
    s32 pos0[3];                    // +68
    struct RailLoc loc, prevLoc;    // +92, +100
    // Pokémon World, the debug menu's No Clip: a step off the rail's width or past its end
    bool8 freeStep;
    s32 over;                       // units past an end (RailLoc.over * 16)
    s32 freePos[3];
    struct RailLoc freeTo;
};

static const u8 sSpeedUnits[5] = {1, 2, 4, 8, 16};   // 0x021de298

static u8 KeyOpp(u8 k) { return k > 2 ? k - 2 : k + 2; }     // 0x021b93d4
static u8 KeyCw(u8 k)  { return k % 4 + 1; }                 // 0x021b9404
static u8 KeyCcw(u8 k) { return (k + 2) % 4 + 1; }           // 0x021b9434

// BW directions 0 up, 1 down, 2 left, 3 right <-> keys 1 up, 3 down, 4 left, 2 right (0x0209e050)
static const u8 sDirKey[4] = {1, 3, 4, 2};
static const u8 sOurDir[4] = {DIR_NORTH, DIR_SOUTH, DIR_WEST, DIR_EAST};

static u8 BwDirOf(u8 ourDir)
{
    switch (ourDir)
    {
    case DIR_NORTH: return 0;
    case DIR_WEST:  return 2;
    case DIR_EAST:  return 3;
    default:        return 1;
    }
}

static s32 Abs32(s32 v) { return v < 0 ? -v : v; }

static void RailCalcPos(struct RailWork *W)            // 0x021b91f8
{
    s32 p[3];
    if (CurvePos(sRail, W->line, W->front, W->len, W->side, p))
    {
        if (W->over && W->len >= 16)                   // Pokémon World, No Clip: straight on past the end
        {
            s32 q[3], i;
            CurvePos(sRail, W->line, W->over > 0 ? W->front - 16 : W->front + 16, W->len, W->side, q);
            for (i = 0; i < 3; i++)
                p[i] += (p[i] - q[i]) / 16 * Abs32(W->over);
        }
        memcpy(W->pos, p, sizeof(p));
    }
}

static void RailSetLine(struct RailWork *W, s32 li, u8 key, s32 front, s32 side, s32 len, s32 width)   // 0x021b8658
{
    W->line = li;
    W->key = key;
    W->front = front;
    W->side = side;
    W->len = len;
    W->width = width;
}

static bool32 RailSetLocation(struct RailWork *W, const struct RailLoc *loc)   // 0x021b7ee4
{
    const struct BwRail *R = sRail;
    s32 li = -1, front16 = 0, side16 = 0, len16;
    u8 key = loc->key;
    const struct BwRailLine *L;
    if (!R)
        return FALSE;
    W->moving = FALSE;                                 // 0x021b9164: the work starts afresh
    W->progress = 0;
    W->moved = FALSE;
    W->freeStep = FALSE;
    W->over = 0;
    if (loc->kind == 0)
    {
        const struct BwRailPoint *P;
        u32 i;
        if (loc->index >= R->nPoints)
            return FALSE;
        P = &R->points[loc->index];
        for (i = 0; i < 4; i++)
        {
            if (P->line[i] != 0xFFFF && li < 0 && P->line[i] < R->nLines)
            {
                li = P->line[i];
                L = &R->lines[li];
                if (L->p1 == loc->index)
                    front16 = 0, side16 = 0, key = P->dir[i];
                else if (L->p2 == loc->index)
                    front16 = L->len << 4, side16 = 0, key = P->dir[i];
            }
        }
        if (li < 0)
            return FALSE;
    }
    else
    {
        s32 f = loc->front;
        if (loc->index >= R->nLines)
            return FALSE;
        li = loc->index;
        L = &R->lines[li];
        if (f >= L->len)
            f -= 1;
        front16 = f << 4;
        side16 = loc->side << 4;
    }
    L = &R->lines[li];
    len16 = L->len << 4;
    RailSetLine(W, li, key, front16, side16, len16, RailWidth(R, li, front16, len16));
    W->lastKey = key;
    RailCalcPos(W);
    W->loc = W->prevLoc = *loc;
    memcpy(W->pos0, W->pos, sizeof(W->pos));
    return TRUE;
}

static void RailLocFromWork(const struct RailWork *W, struct RailLoc *out)    // 0x021b9238
{
    out->index = W->line;
    out->kind = 1;
    out->key = W->key;
    out->side = W->side / 16;
    out->front = W->front / 16;
    out->over = W->over / 16;
}

static bool32 RailLocValid(const struct RailLoc *loc)     // 0x021b7de0
{
    const struct BwRail *R = sRail;
    s32 w, f16, s16v, l16;
    if (!R)
        return FALSE;
    if (loc->kind == 0)
        return loc->index < R->nPoints;
    if (loc->index >= R->nLines)
        return FALSE;
    f16 = loc->front << 4;
    s16v = loc->side << 4;
    l16 = R->lines[loc->index].len << 4;
    w = RailWidth(R, loc->index, f16, l16);
    if (-w > s16v || s16v > w)
        return FALSE;
    return f16 >= 0 && f16 <= l16;
}

static u32 RailTileAt(const struct RailLoc *loc)          // 0x021bb13c
{
    const struct BwRailBlock *B;
    s32 x, y;
    if (!sRail || loc->kind != 1 || loc->index >= sRail->nBlocks)
        return 0xFFFFFFFF;
    B = &sRail->blocks[loc->index];
    x = loc->side + (B->w >> 1);
    y = loc->front;
    if (x < B->w && y < B->h && x >= 0 && y >= 0)
        return B->tiles[y * B->w + x];
    return 0xFFFFFFFF;
}

#define TILE_BEHAVIOUR(t) ((t) & 0xFFFF)                  // 0x021ab0f0
#define TILE_FLAGS(t)     ((t) >> 16)                     // 0x021ab0f8

static bool32 RailTileNotWalkable(u32 t)                  // 0x021ab11c
{
    return t == 0xFFFFFFFF || TILE_BEHAVIOUR(t) == 0xFF || (TILE_FLAGS(t) & 1);
}

static s32 LineAt(const struct BwRailPoint *P, u8 key)    // 0x021b8514: the line leaving P by key
{
    u32 i;
    for (i = 0; i < 4; i++)
        if (P->dir[i] == key)
            return (P->line[i] == 0xFFFF) ? -1 : P->line[i];
    return -1;
}

static u8 RailEnter(struct RailWork *W, s32 n, u8 key, s32 f, s32 s)    // 0x021b854c
{
    const struct BwRail *R = sRail;
    s32 lenN = R->lines[n].len << 4, wN = RailWidth(R, n, f, lenN);
    if (Abs32(s) > wN)
        return 0;
    if (f < 0 || f >= lenN)
    {
        const struct BwRailLine *N = &R->lines[n];
        const struct BwRailPoint *P = (f >= lenN) ? &R->points[N->p2] : &R->points[N->p1];
        u8 k = (f >= lenN) ? N->key : KeyOpp(N->key);
        s32 m = LineAt(P, k);
        if (m < 0)
        {
            if (f > lenN)
                return 0;
            goto set;                                    // f == lenN: standing on N's end point
        }
        if (f >= lenN)
            f -= lenN;
        else
            f += R->lines[m].len << 4;
        lenN = R->lines[m].len << 4;
        wN = RailWidth(R, m, f, lenN);
        n = m;
        if (f >= lenN || Abs32(s) > wN)
            return 0;
    }
set:
    RailSetLine(W, n, key, f, s, lenN, wN);
    return key;
}

static u8 RailClampSide(struct RailWork *W, u8 key)        // 0x021b9338
{
    W->width = RailWidth(sRail, W->line, W->front, W->len);
    if (W->side >= W->width)
        W->side = W->width;
    else if (W->side <= -W->width)
        W->side = -W->width;
    return key;
}

// one sub-step of d units by key on the current line, crossing points onto the next lines
static u8 RailStepOnLine(struct RailWork *W, u8 key, s32 d)      // 0x021b88dc
{
    const struct BwRail *R = sRail;
    const struct BwRailLine *L = &R->lines[W->line];
    const struct BwRailPoint *P1 = &R->points[L->p1], *P2 = &R->points[L->p2];
    u8 F = L->key, r;
    s32 len = W->len, A, Lc, Rc, N;
    bool32 out;

    if (key == F)                                          // forward (0x021b88f4)
    {
        A = LineAt(P2, key);
        Lc = LineAt(P2, KeyCcw(key));
        Rc = LineAt(P2, KeyCw(key));
        W->front += d;                                     // 0x021b9530
        out = FALSE;
        if (W->front < len)
        {
            if (RailWidth(R, W->line, W->front, len) >= Abs32(W->side))
                return key;
            out = TRUE;
        }
        if (A >= 0 && !out && (r = RailEnter(W, A, key, W->front - len, W->side)))
            return r;
        if (Lc >= 0 && W->side <= 0)
        {
            r = 0;
            if (R->lines[Lc].p1 == L->p2)
                r = RailEnter(W, Lc, key, -W->side, W->front - len);
            else if (R->lines[Lc].p2 == L->p2)
                r = RailEnter(W, Lc, key, (R->lines[Lc].len << 4) + W->side, -(W->front - len));
            if (r)
                return r;
        }
        if (Rc >= 0 && W->side >= 0)
        {
            r = 0;
            if (R->lines[Rc].p1 == L->p2)
                r = RailEnter(W, Rc, key, W->side, -(W->front - len));
            else if (R->lines[Rc].p2 == L->p2)
                r = RailEnter(W, Rc, key, (R->lines[Rc].len << 4) - W->side, W->front - len);
            if (r)
                return r;
        }
        if (out)
            return RailClampSide(W, key);
        if (W->front <= len)
            return key;
        W->front -= d;
        return 0;
    }
    if (key == KeyOpp(F))                                  // backward (0x021b8b52)
    {
        A = LineAt(P1, key);
        Rc = LineAt(P1, KeyCw(key));
        Lc = LineAt(P1, KeyCcw(key));
        W->front -= d;
        out = FALSE;
        if (W->front >= 0)
        {
            if (RailWidth(R, W->line, W->front, len) >= Abs32(W->side))
                return key;
            out = TRUE;
        }
        if (A >= 0 && !out && (r = RailEnter(W, A, key, (R->lines[A].len << 4) - Abs32(W->front), W->side)))
            return r;
        if (Rc >= 0 && W->side <= 0)
        {
            r = 0;
            if (R->lines[Rc].p1 == L->p1)
                r = RailEnter(W, Rc, key, -W->side, W->front);
            else if (R->lines[Rc].p2 == L->p1)
                r = RailEnter(W, Rc, key, (R->lines[Rc].len << 4) + W->side, -W->front);
            if (r)
                return r;
        }
        if (Lc >= 0 && W->side >= 0)
        {
            r = 0;
            if (R->lines[Lc].p1 == L->p1)
                r = RailEnter(W, Lc, key, W->side, -W->front);
            else if (R->lines[Lc].p2 == L->p1)
                r = RailEnter(W, Lc, key, (R->lines[Lc].len << 4) - W->side, W->front);
            if (r)
                return r;
        }
        if (out)
            return RailClampSide(W, key);
        W->front += d;
        return 0;
    }
    if (key == KeyCw(F))                                   // to the right (0x021b8da6)
    {
        W->side += d;
        if (W->side > 0 && W->side % 16 == 0)
        {
            if ((N = LineAt(P1, key)) >= 0)
            {
                r = 0;
                if (R->lines[N].p1 == L->p1)
                    r = RailEnter(W, N, key, W->side, -W->front);
                else if (R->lines[N].p2 == L->p1)
                    r = RailEnter(W, N, key, (R->lines[N].len << 4) - W->side, W->front);
                if (r)
                    return r;
            }
            if ((N = LineAt(P2, key)) >= 0)
            {
                r = 0;
                if (R->lines[N].p1 == L->p2)
                    r = RailEnter(W, N, key, W->side, len - W->front);
                else if (R->lines[N].p2 == L->p2)
                    r = RailEnter(W, N, key, (R->lines[N].len << 4) - W->side, W->front - len);
                if (r)
                    return r;
            }
        }
        if (W->side > 0 && W->side <= W->width)
            RailClampSide(W, key);
        return key;
    }
    if (key == KeyCcw(F))                                  // to the left (0x021b8f70)
    {
        W->side -= d;
        if (W->side < 0 && Abs32(W->side) % 16 == 0)
        {
            s32 as = Abs32(W->side);
            if ((N = LineAt(P1, key)) >= 0)
            {
                r = 0;
                if (R->lines[N].p1 == L->p1)
                    r = RailEnter(W, N, key, as, W->front);
                else if (R->lines[N].p2 == L->p1)
                    r = RailEnter(W, N, key, (R->lines[N].len << 4) - as, -W->front);
                if (r)
                    return r;
            }
            if ((N = LineAt(P2, key)) >= 0)
            {
                r = 0;
                if (R->lines[N].p1 == L->p2)
                    r = RailEnter(W, N, key, as, W->front - len);
                else if (R->lines[N].p2 == L->p2)
                    r = RailEnter(W, N, key, (R->lines[N].len << 4) - as, len - W->front);
                if (r)
                    return r;
            }
        }
        if (W->side < 0 && Abs32(W->side) <= W->width)
            RailClampSide(W, key);
        return key;
    }
    return 0;
}

static bool32 RailStartStep(struct RailWork *W, u8 speed, u8 key)    // 0x021b80e0
{
    if (W->moving)
        return FALSE;
    W->moving = TRUE;
    W->stepKey = key;
    W->speed = speed;
    W->progress = 0;
    return TRUE;
}

// Pokémon World, No Clip: a step off the rail goes straight to its spot (FreeNext)
static void FreeStepTick(struct RailWork *W)
{
    const struct RailLoc to = W->freeTo;
    s32 i, k = W->progress < 16 ? W->progress : 16;
    for (i = 0; i < 3; i++)
        W->pos[i] = W->pos0[i] + (W->freePos[i] - W->pos0[i]) / 16 * k;
    W->moved = TRUE;
    if (to.index == W->line)                               // the camera goes by these
    {
        W->front = (W->loc.front << 4) + (to.front - W->loc.front) * k;
        W->side = (W->loc.side << 4) + (to.side - W->loc.side) * k;
    }
    if (k < 16)
        return;
    W->moving = FALSE;
    W->freeStep = FALSE;
    RailSetLine(W, to.index, to.key, to.front << 4, to.side << 4, sRail->lines[to.index].len << 4,
                RailWidth(sRail, to.index, to.front << 4, sRail->lines[to.index].len << 4));
    W->over = to.over << 4;
    W->lastKey = to.key;
    RailCalcPos(W);
    W->prevLoc = W->loc;
    W->loc = to;
    memcpy(W->pos0, W->pos, sizeof(W->pos));
}

static void RailTick(struct RailWork *W)                  // 0x021b810c
{
    s32 step, m;
    u8 r = 0;
    W->moved = FALSE;
    if (!W->moving)
        return;
    step = sSpeedUnits[W->speed];
    W->progress += step;
    if (W->freeStep)
    {
        FreeStepTick(W);
        return;
    }
    r = RailStepOnLine(W, W->stepKey, step);
    if (r)
    {
        W->lastKey = r;
        W->moved = TRUE;
        RailCalcPos(W);
    }
    if (W->progress < 16 && r)
        return;
    W->moving = FALSE;
    W->prevLoc = W->loc;
    RailLocFromWork(W, &W->loc);
    memcpy(W->pos0, W->pos, sizeof(W->pos));
    m = W->front % 16;
    if (m)
        W->front += (m > 8) ? 16 - m : -m;
}

static u8 SpeedOfTicks(s32 ticks)                         // 0x0219e940
{
    switch (ticks)
    {
    case 16: return 0;
    case 8:  return 1;
    case 4:  return 2;
    case 2:  return 3;
    default: return 1;
    }
}

// where one whole step by key from loc lands (0x021b7cd8): FALSE if nowhere (or not valid)
static bool32 RailSimulate(const struct RailLoc *loc, u8 key, struct RailLoc *out)
{
    static struct RailWork sScratch;      // Black's sys+28
    if (!RailSetLocation(&sScratch, loc))
        return FALSE;
    RailStartStep(&sScratch, 4, key);
    RailTick(&sScratch);
    *out = sScratch.loc;
    if (out->index == loc->index && out->kind == loc->kind && out->side == loc->side && out->front == loc->front)
        return FALSE;
    return RailLocValid(out);
}

static bool32 RailWorldOf(const struct RailLoc *loc, s32 *pos)    // 0x021b7d38
{
    static struct RailWork sScratch2;
    if (!RailSetLocation(&sScratch2, loc))
        return FALSE;
    memcpy(pos, sScratch2.pos, sizeof(sScratch2.pos));
    return TRUE;
}

static s32 RailWidthTiles(const struct RailLoc *loc)        // 0x021b7d50
{
    struct RailWork w;
    if (!RailSetLocation(&w, loc))
        return 0;
    return w.width / 16;
}

// ---- rail actors (the player and the people on rails) ----------------------------------------

#define RAIL_ACTORS 24
#define RAIL_LIST_MAX 32

enum
{
    CODE_NONE,
    CODE_FACE,      // 1 tick
    CODE_WALK,      // a rail step
    CODE_INPLACE,   // walk in place
    CODE_JUMP,      // rail jump over 1 or 2 tiles
    CODE_DELAY,
    CODE_HELD,      // one of our own movement actions (emotes, the hop), until it ends
};

enum { ANIM_STAND, ANIM_WALK, ANIM_FAST, ANIM_FASTER, ANIM_RUN, ANIM_SLOW };

struct RailActor
{
    bool8 used;
    u8 localId, mapNum, mapGroup;   // LOCALID_PLAYER for the player
    u8 npc;                         // index into the zone's rail NPC list (0xFF: player / none)
    struct RailWork w;
    u8 facing;                      // BW direction 0-3
    u8 spriteDir;                   // BW direction drawn
    // the movement code under way (0x02197edc's executor)
    u8 code, codeDir, anim, codeAnim;
    s16 ticks, total;
    u8 tilesLeft;
    bool8 stepDone;                 // a rail step just ended (the player: Black's flag bit 2)
    // a script's movement list (ActorCmdExec)
    u8 list[RAIL_LIST_MAX][2];
    u8 listLen, listPos;
    u16 repeat;
    // its move type (rail NPCs)
    u8 moveType, mtState;
    s16 mtTimer;
    struct RailLoc home;
    s16 rangeSide, rangeFront;
    u8 mtDir;
    s8 jumpY;
    bool8 invisible;
};

static EWRAM_DATA struct RailActor sActors[RAIL_ACTORS] = {0};
static EWRAM_DATA bool8 sPlayerOnRail = FALSE;
static EWRAM_DATA u8 sTickPhase = 0;
static EWRAM_DATA u16 sKeysNew = 0;        // A, B, Start... pressed since the last tick
static EWRAM_DATA u8 sPlayerState = 0;     // the rail controller's state: 0 stood, 1 walked, 2 turned, 3 bumped
static EWRAM_DATA bool8 sCameraDirty = FALSE, sCameraSuspended = FALSE, sCameraPending = FALSE;
static EWRAM_DATA s16 sCamAreaCur = -1;
static EWRAM_DATA u8 sCameraSettle = 0;
static EWRAM_DATA u16 sEntryCode = 0;      // Black's warp entry code (0x02162bcc / 0x02162b68) for the next arrival
static EWRAM_DATA u16 sRailMap = 0xFFFF;   // map the rail actors belong to
static EWRAM_DATA bool8 sStepOutPending = FALSE;
static EWRAM_DATA u8 sStepOutDir = 0;
static EWRAM_DATA u8 sPadDirLast = 9;
static EWRAM_DATA u8 sForcedType = 0;
// the slip-down (overlay 63)
static EWRAM_DATA struct
{
    u8 state, actor;
    s32 start[3], end[3], dir[3];
    s32 t, frames;
    struct RailLoc loc;
} sSlip = {0};
#ifdef PLATFORM_WEB
static bool8 sRailTrace;
EMSCRIPTEN_KEEPALIVE void Web_BwRailTrace(int on) { sRailTrace = on; }
#endif

#define RAIL_PLAYER 0

static u16 CurrentMapKey(void)
{
    return ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
}

static const struct BwRailZone *RailZoneOf(u16 zone)
{
    u32 i;
    for (i = 0; i < RAIL_COUNT(RailZones); i++)
        if (RAIL_TAB(RailZones)[i].zone == zone)
            return &RAIL_TAB(RailZones)[i];
    return NULL;
}

static bool32 SelectRailHere(void)
{
    u16 zone = BwScript_CurrentZone();
    sRailZone = RailZoneOf(zone);
    sRail = (sRailZone && sRailZone->rail < RAIL_COUNT(Rails)) ? &RAIL_TAB(Rails)[sRailZone->rail] : NULL;
    if (!sRail)
        sRailZone = NULL;
    return sRail != NULL;
}

static struct ObjectEvent *ActorObj(const struct RailActor *a)
{
    u8 id;
    if (a->localId == LOCALID_PLAYER)
        return &gObjectEvents[gPlayerAvatar.objectEventId];
    if (TryGetObjectEventIdByLocalIdAndMap(a->localId, a->mapNum, a->mapGroup, &id))
        return NULL;
    return &gObjectEvents[id];
}

static struct RailActor *ActorOfObj(const struct ObjectEvent *obj)
{
    u32 i;
    if (!obj || !sRail)
        return NULL;
    for (i = 0; i < RAIL_ACTORS; i++)
    {
        struct RailActor *a = &sActors[i];
        if (!a->used)
            continue;
        if (obj->isPlayer ? (a->localId == LOCALID_PLAYER)
                          : (a->localId == obj->localId && a->mapNum == obj->mapNum && a->mapGroup == obj->mapGroup))
            return (a->localId == LOCALID_PLAYER && !sPlayerOnRail) ? NULL : a;
    }
    return NULL;
}

// Black's world (units) -> this map's pixel position
static bool32 FindRailLocNear(const s32 *pos, u8 dir, s32 dyMax, struct RailLoc *out);

static void WorldToMapPx(const s32 *pos, s32 *mx, s32 *mz)
{
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    *mx = (pos[0] >> 12) - ox * 16;
    *mz = (pos[2] >> 12) - oy * 16;
}

// the sprite stands at the rail position: its tile is the object's map position, the rest is
// the sprite's offset from that tile's centre
static void PlaceSprite(struct RailActor *a, struct ObjectEvent *obj)
{
    struct Sprite *sprite = &gSprites[obj->spriteId];
    s32 mx, mz, tx, ty;
    s16 x, y;
    WorldToMapPx(a->w.pos, &mx, &mz);
    tx = mx >> 4;
    ty = mz >> 4;
    obj->currentCoords.x = obj->previousCoords.x = tx + MAP_OFFSET;
    obj->currentCoords.y = obj->previousCoords.y = ty + MAP_OFFSET;
    SetSpritePosToMapCoords(tx + MAP_OFFSET, ty + MAP_OFFSET, &x, &y);
    sprite->x = x + (mx - tx * 16);
    sprite->y = y + 16 + sprite->centerToCornerVecY + (mz - ty * 16 - 8);
    sprite->y2 = -a->jumpY;
}

// the direction a sprite is drawn with on a rail (0x0219d738 / 0x0219e784): the facing turned
// along the rail's tangent, against the camera's yaw
static u8 RailSpriteDir(const struct RailActor *a)
{
    static const u8 sIdx[5][4] = {{0, 1, 2, 3}, {0, 1, 2, 3}, {2, 3, 1, 0}, {1, 0, 3, 2}, {3, 2, 0, 1}};   // 0x021d84d4
    static const u16 sAng[4] = {0, 0x8000, 0x4000, 0xC000};                                              // 0x021d841c
    static const u8 sDirTab[16] = {1, 3, 3, 3, 3, 3, 3, 0, 0, 2, 2, 2, 2, 2, 2, 1};                      // 0x021d80e4
    const struct RailWork *W = &a->w;
    s32 p0[3], p1[3], t[3], v[3], c, s, ang;
    u8 key;
    u16 yaw = 0, rot;
    if (!sRail)
        return a->facing;
    // the tangent: from the spot at side 0 to 16 units further along the line (0x021b8050)
    if (!CurvePos(sRail, W->line, W->front, W->len, 0, p0))
        return a->facing;
    if (W->front + 16 <= W->len)
    {
        CurvePos(sRail, W->line, W->front + 16, W->len, 0, p1);
    }
    else
    {
        memcpy(p1, p0, sizeof(p1));
        CurvePos(sRail, W->line, W->front - 16 < 0 ? 0 : W->front - 16, W->len, 0, p0);
    }
    t[0] = p1[0] - p0[0];
    t[1] = 0;
    t[2] = p1[2] - p0[2];
    if (!t[0] && !t[2])
        return a->facing;
    VecNormalize(t, t);
    key = sRail->lines[W->line].key;
    rot = sAng[sIdx[key <= 4 ? key : 0][a->facing & 3]];
    s = BwSinFx(rot);
    c = BwCosFx(rot);
    v[0] = (s32)(((s64)t[0] * c + (s64)t[2] * s + 0x800) >> 12);
    v[2] = (s32)((-(s64)t[0] * s + (s64)t[2] * c + 0x800) >> 12);
#ifdef PLATFORM_WEB
    yaw = Web3D_CameraYaw();
#endif
    ang = (s32)Atan2Idx(v[0], v[2]) - yaw;
    if (ang < 0)
        ang += 0x10000;
    return sDirTab[(ang >> 12) & 15];
}

static void ActorAnim(struct RailActor *a, struct ObjectEvent *obj)
{
    struct Sprite *sprite = &gSprites[obj->spriteId];
    u8 d = sOurDir[a->spriteDir & 3], anim;
    switch (a->anim)
    {
    case ANIM_WALK:   anim = GetMoveDirectionAnimNum(d); break;
    case ANIM_SLOW:   anim = GetMoveDirectionAnimNum(d); break;
    case ANIM_FAST:   anim = GetMoveDirectionFastAnimNum(d); break;
    case ANIM_FASTER: anim = GetMoveDirectionFasterAnimNum(d); break;
    case ANIM_RUN:    anim = GetRunningDirectionAnimNum(d); break;
    default:          anim = GetFaceDirectionAnimNum(d); break;
    }
    if (GetObjectEventGraphicsInfo(obj->graphicsId)->inanimate)   // an item ball: one picture, no directions
        anim = 0;
    StartSpriteAnimIfDifferent(sprite, anim);
    sprite->animPaused = FALSE;
    obj->facingDirection = sOurDir[a->facing & 3];
    obj->movementDirection = obj->facingDirection;
    if (a->invisible != obj->invisible)
        obj->invisible = a->invisible;
}

// ---- movement codes on a rail (table 0x021d624c; walks start at 0x0219dc88) -------------------

// Black's own sound when it was converted (bw/music.py), else ours
static void RailPlaySE(u16 bwSound, u16 fallback)
{
    u16 song = BwScript_Song(bwSound);
    PlaySE(song ? song : fallback);
}

static bool32 NoClip(const struct RailActor *a)      // Pokémon World: the debug menu's No Clip
{
    return a->localId == LOCALID_PLAYER && FlagGet(FLAG_PW_DEBUG_NO_CLIP);
}

static bool32 RailLocFree(const struct RailLoc *loc)
{
    return loc->over != 0 || !RailLocValid(loc);
}

// No Clip's next spot where the rail itself has none: a tile on across the line's side or past its end,
// or the rail spot there if another line passes. FALSE at the edge of the map
static bool32 FreeNext(const struct RailActor *a, u8 dir, struct RailLoc *out, s32 *pos)
{
    const struct RailLoc *cur = &a->w.loc;
    const struct BwRailLine *L;
    struct RailLoc n = *cur, on;
    struct RailWork w;
    u8 key = sDirKey[dir & 3];
    s32 mx, mz;
    if (cur->kind != 1 || cur->index >= sRail->nLines)
        return FALSE;
    L = &sRail->lines[cur->index];
    n.key = key;
    if (key == L->key)
    {
        if (n.over < 0 || n.front >= L->len)
            n.over++;
        else
            n.front++;
    }
    else if (key == KeyOpp(L->key))
    {
        if (n.over > 0 || n.front == 0)
            n.over--;
        else
            n.front--;
    }
    else if (key == KeyCw(L->key))
        n.side++;
    else
        n.side--;
    memset(&w, 0, sizeof(w));
    RailSetLine(&w, n.index, key, n.front << 4, n.side << 4, L->len << 4, 0);
    w.over = n.over << 4;
    memcpy(w.pos, a->w.pos, sizeof(w.pos));
    RailCalcPos(&w);
    if (RailLocFree(&n) && FindRailLocNear(w.pos, dir, 24, &on) && RailWorldOf(&on, pos))
    {
        // only a spot that takes us on that way
        s32 ax = (w.pos[0] - a->w.pos[0]) >> 12, az = (w.pos[2] - a->w.pos[2]) >> 12;
        s32 bx = (pos[0] - a->w.pos[0]) >> 12, bz = (pos[2] - a->w.pos[2]) >> 12;
        if (ax * bx + az * bz >= 64)
        {
            *out = on;
            return TRUE;
        }
    }
    WorldToMapPx(w.pos, &mx, &mz);
    if (mx < 0 || mz < 0 || mx >= gMapHeader.mapLayout->width * 16 || mz >= gMapHeader.mapLayout->height * 16)
        return FALSE;
    memcpy(pos, w.pos, sizeof(w.pos));
    *out = n;
    return TRUE;
}

static void StartWalk(struct RailActor *a, u8 dir, s32 ticks, u8 anim)
{
    struct RailLoc n;
    a->code = CODE_WALK;
    a->codeDir = dir;
    a->facing = dir;
    a->ticks = a->total = ticks;
    a->anim = anim;
    RailStartStep(&a->w, SpeedOfTicks(ticks), sDirKey[dir & 3]);
    if (NoClip(a) && !a->listLen && (RailLocFree(&a->w.loc) || !RailSimulate(&a->w.loc, sDirKey[dir & 3], &n))
     && FreeNext(a, dir, &a->w.freeTo, a->w.freePos))
        a->w.freeStep = TRUE;
}

static void StartCode(struct RailActor *a, u16 code)
{
    u8 dir = code & 3;
    struct ObjectEvent *obj = ActorObj(a);
    a->code = CODE_NONE;
    if (code <= 0x03)                                   // face (0x0219dc34): 1 tick
    {
        a->code = CODE_FACE;
        a->facing = dir;
        a->ticks = 1;
        a->anim = ANIM_STAND;
    }
    else if (code >= 0x08 && code <= 0x0B)
        StartWalk(a, dir, 16, ANIM_SLOW);
    else if (code >= 0x0C && code <= 0x0F)
        StartWalk(a, dir, 8, ANIM_WALK);
    else if (code >= 0x10 && code <= 0x13)
        StartWalk(a, dir, 4, ANIM_FAST);
    else if (code >= 0x14 && code <= 0x17)
        StartWalk(a, dir, 2, ANIM_FASTER);
    else if (code >= 0x58 && code <= 0x5B)
        StartWalk(a, dir, 4, ANIM_RUN);
    else if (code >= 0x18 && code <= 0x2B)              // in place (0x0219de64): 32/16/8/4/2 ticks
    {
        static const s16 sTicks[5] = {32, 16, 8, 4, 2};
        static const u8 sAnims[5] = {ANIM_SLOW, ANIM_SLOW, ANIM_WALK, ANIM_FAST, ANIM_FASTER};
        u32 k = (code - 0x18) / 4;
        a->code = CODE_INPLACE;
        a->facing = dir;
        a->ticks = sTicks[k];
        a->anim = sAnims[k];
    }
    else if (code >= 0x34 && code <= 0x3B)              // rail jumps (0x0219e00c / 0x0219e0a8)
    {
        a->code = CODE_JUMP;
        a->codeDir = a->facing = dir;
        a->tilesLeft = code >= 0x38 ? 2 : 1;
        a->ticks = a->total = code >= 0x38 ? 16 : 8;
        a->anim = ANIM_WALK;
        RailStartStep(&a->w, 1, sDirKey[dir]);
        RailPlaySE(0x55E, SE_LEDGE);       // Black: SE 0x55E (0x0219e00c)
    }
    else if (code >= 0x3C && code <= 0x42)              // delays
    {
        static const s16 sDelay[7] = {1, 2, 4, 8, 15, 16, 32};
        a->code = CODE_DELAY;
        a->ticks = sDelay[code - 0x3C];
    }
    else if (code == 0x45 || code == 0x46)              // the actor flag 4: hidden / shown
    {
        a->invisible = (code == 0x45);
    }
    else if (code == 0x4B && obj)                       // the "!" emote (as the main table)
    {
        ObjectEventSetHeldMovement(obj, MOVEMENT_ACTION_EMOTE_EXCLAMATION_MARK);
        a->code = CODE_HELD;
    }
    else if (code == 0xA2)                              // stand 12 ticks
    {
        a->code = CODE_DELAY;
        a->ticks = 12;
    }
    // everything else does nothing on a rail and is done at once (0x021d8114)
}

// one tick of an actor's code; TRUE while it is still under way
static bool32 TickCode(struct RailActor *a)
{
    struct ObjectEvent *obj;
    switch (a->code)
    {
    case CODE_FACE:
    case CODE_DELAY:
    case CODE_INPLACE:
        if (--a->ticks > 0)
            return TRUE;
        break;
    case CODE_WALK:
        RailTick(&a->w);
        a->ticks--;
        if (a->w.moving)
            return TRUE;
        a->stepDone = TRUE;
        if (a->localId == LOCALID_PLAYER)
            RAIL_LOG("[rail] step: line %d front %d side %d", a->w.loc.index, a->w.loc.front, a->w.loc.side);
        break;
    case CODE_JUMP:
    {
        static const u8 sArc[16] = {4, 6, 8, 10, 11, 12, 12, 12, 11, 10, 9, 8, 6, 4, 0, 0};   // 0x021d835c
        s32 done = a->total - a->ticks;
        RailTick(&a->w);
        a->ticks--;
        a->jumpY = sArc[(done * 16 / a->total) & 15];
        if (!a->w.moving && a->tilesLeft > 1 && a->ticks > 0)
        {
            a->tilesLeft--;
            RailStartStep(&a->w, 1, sDirKey[a->codeDir]);
        }
        if (a->ticks > 0 || a->w.moving)
            return TRUE;
        a->jumpY = 0;
        a->stepDone = TRUE;
        break;
    }
    case CODE_HELD:
        obj = ActorObj(a);
        if (obj && ObjectEventIsHeldMovementActive(obj) && !ObjectEventClearHeldMovementIfFinished(obj))
            return TRUE;
        break;
    default:
        return FALSE;
    }
    a->code = CODE_NONE;
    // Black's walk ends with anim 0 (0x0219dcc4); the player's next step starts in the next
    // tick, so it keeps its walking picture until the controller decides (no flicker between tiles)
    if (a->localId != LOCALID_PLAYER)
        a->anim = ANIM_STAND;
    return FALSE;
}

// ---- rail NPCs (move types 0x45-0x54, 0x021d5e04) ---------------------------------------------

static const u8 sDirLists[11][5] = {                // 0x021d84e8 (BW directions; 0xFF ends)
    {0, 1, 2, 3, 0xFF}, {0, 2, 0xFF}, {0, 3, 0xFF}, {1, 2, 0xFF}, {1, 3, 0xFF}, {0, 1, 2, 0xFF},
    {0, 1, 3, 0xFF}, {0, 2, 3, 0xFF}, {1, 2, 3, 0xFF}, {0, 1, 0xFF}, {2, 3, 0xFF}};
static const s16 sLookTimes[4] = {16, 32, 48, 64};   // 0x021d84ac

static u8 RandomOf(const u8 *list)
{
    u32 n = 0;
    while (n < 4 && list[n] != 0xFF)
        n++;
    return list[Random() % (n ? n : 1)];
}

static u32 RailMoveTest(struct RailActor *a, u8 dir, struct RailLoc *next);

static void MoveTypeTick(struct RailActor *a)
{
    u8 t = a->moveType;
    if (t >= 0x46 && t <= 0x50)                          // look around (0x0219eb4c)
    {
        if (--a->mtTimer <= 0)
        {
            a->mtTimer = sLookTimes[Random() % 4];
            a->facing = RandomOf(sDirLists[t - 0x46]);
        }
    }
    else if (t >= 0x51 && t <= 0x53)                     // wander on its own line (0x0219ebf4)
    {
        struct RailLoc next;
        switch (a->mtState)
        {
        case 0:
            a->mtTimer = sLookTimes[Random() % 4];
            a->mtState = 1;
            break;
        case 1:
            if (--a->mtTimer > 0)
                break;
            a->mtDir = RandomOf(sDirLists[t == 0x51 ? 0 : 9]);
            a->facing = a->mtDir;
            if (RailMoveTest(a, a->mtDir, &next) != 0 || next.index != a->w.loc.index
             || (a->rangeSide >= 0 && Abs32(next.side - a->home.side) > a->rangeSide)
             || (a->rangeFront >= 0 && Abs32(next.front - a->home.front) > a->rangeFront))
            {
                a->mtState = 0;
                break;
            }
            StartWalk(a, a->mtDir, 8, ANIM_WALK);
            a->mtState = 2;
            break;
        case 2:
            if (a->code == CODE_NONE)
                a->mtState = 0;
            break;
        }
    }
    else if (t == 0x54)                                  // back and forth (0x0219edc4)
    {
        struct RailLoc next;
        if (a->code != CODE_NONE)
            return;
        if (RailMoveTest(a, a->mtDir, &next) != 0 || next.index != a->w.loc.index
         || (a->rangeSide >= 0 && Abs32(next.side - a->home.side) > a->rangeSide)
         || (a->rangeFront >= 0 && Abs32(next.front - a->home.front) > a->rangeFront))
        {
            static const u8 sOpp[4] = {1, 0, 3, 2};    // 0x021714b0
            a->mtDir = sOpp[a->mtDir & 3];
            a->facing = a->mtDir;
            if (RailMoveTest(a, a->mtDir, &next) != 0)
            {
                StartCode(a, 0x20 + a->mtDir);          // in place, 8 ticks
                return;
            }
        }
        StartWalk(a, a->mtDir, 8, ANIM_WALK);
    }
}

// ---- blocking (0x0219e424 -> 0x0219e398, 0x0219e498) ------------------------------------------

static bool32 Near(const s32 *a, const s32 *b)       // 0x021b83b0 with r = 4.0
{
    s32 dx = (a[0] >> 12) - (b[0] >> 12), dz = (a[2] >> 12) - (b[2] >> 12), dy = a[1] - b[1];
    if (dy < 0)
        dy = -dy;
    return dy < 0x8000 && dx * dx + dz * dz < 64;
}

static bool32 RailActorInTheWay(const struct RailActor *self, const struct RailLoc *next)
{
    s32 p[3], q[3];
    u32 i;
    if (!RailWorldOf(next, p))
        return FALSE;
    for (i = 0; i < RAIL_ACTORS; i++)
    {
        const struct RailActor *o = &sActors[i];
        struct ObjectEvent *obj;
        if (!o->used || o == self || (i == RAIL_PLAYER && !sPlayerOnRail))
            continue;
        obj = ActorObj(o);
        if (!obj || !obj->active || o->invisible)
            continue;
        if (o->w.moving)
        {
            struct RailLoc on;
            if (RailSimulate(&o->w.loc, o->w.stepKey, &on) && RailWorldOf(&on, q) && Near(p, q))
                return TRUE;
        }
        if (Near(p, o->w.pos0))
            return TRUE;
    }
    return FALSE;
}

// 1: no step that way (rail end, width), 2: the tile is blocked, 4: someone is in the way
static u32 RailMoveTestRaw(struct RailActor *a, u8 dir, struct RailLoc *next)
{
    struct RailLoc n;
    u32 r = 0;
    if (!RailSimulate(&a->w.loc, sDirKey[dir & 3], &n))
    {
        if (next)
            *next = a->w.loc;
        return 1;
    }
    if (next)
        *next = n;
    if (!RailLocValid(&a->w.loc) || !RailLocValid(&n))
        r |= 1;
    if (TILE_FLAGS(RailTileAt(&n)) & 1)
        r |= 2;
    if (RailActorInTheWay(a, &n))
        r |= 4;
    return r;
}

static u32 RailMoveTest(struct RailActor *a, u8 dir, struct RailLoc *next)
{
    u32 r = RailMoveTestRaw(a, dir, next);
    return NoClip(a) ? 0 : r;             // Pokémon World: nothing stops No Clip (StartWalk leaves the rail)
}

// ---- placing actors ----------------------------------------------------------------------

static void SaveRailState(void);

static void SetActorLoc(struct RailActor *a, const struct RailLoc *loc)    // 0x0219e2c0
{
    RailSetLocation(&a->w, loc);
    a->code = CODE_NONE;
    a->ticks = 0;
}

static struct RailActor *NewActor(u8 slot, u8 localId, u8 mapNum, u8 mapGroup)
{
    struct RailActor *a = &sActors[slot];
    memset(a, 0, sizeof(*a));
    a->used = TRUE;
    a->localId = localId;
    a->mapNum = mapNum;
    a->mapGroup = mapGroup;
    a->npc = 0xFF;
    return a;
}

static void ClearActors(void)
{
    memset(sActors, 0, sizeof(sActors));
    sPlayerOnRail = FALSE;
    memset(&sSlip, 0, sizeof(sSlip));
}

// the rail NPCs of this map as objects come and go
static void SyncNpcs(void)
{
    u32 i, k;
    if (!sRailZone)
        return;
    for (i = 0; i < sRailZone->nNpcs; i++)
    {
        const struct BwRailNpc *n = &sRailZone->npcs[i];
        u8 localId = BwScript_LocalIdOfActor(n->uid), id;
        struct RailActor *a = NULL;
        if (!localId || localId == LOCALID_PLAYER)
            continue;
        if (TryGetObjectEventIdByLocalIdAndMap(localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, &id))
            continue;
        for (k = 1; k < RAIL_ACTORS; k++)
            if (sActors[k].used && sActors[k].localId == localId)
                a = &sActors[k];
        if (!a)
        {
            struct RailLoc l;
            for (k = 1; k < RAIL_ACTORS && sActors[k].used; k++)
                ;
            if (k >= RAIL_ACTORS)
                return;
            a = NewActor(k, localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
            a->npc = i;
            l.index = n->line;
            l.kind = 1;
            l.key = sDirKey[n->face & 3];
            l.side = n->side;
            l.front = n->front;
            SetActorLoc(a, &l);                          // 0x02164304
            a->facing = n->face & 3;
            a->spriteDir = a->facing;
            a->moveType = n->move;
            a->home = l;
            a->rangeSide = n->areaW;
            a->rangeFront = n->areaH;
            a->mtDir = n->face & 3;
            a->mtTimer = sLookTimes[Random() % 4];
            RAIL_LOG("[rail] npc %d (uid %d, local %d) line %d front %d side %d move 0x%x", i, n->uid, localId,
                     n->line, n->front, n->side, n->move);
        }
        PlaceSprite(a, &gObjectEvents[id]);
    }
}

// ---- the player ---------------------------------------------------------------------------

static struct RailActor *Player(void)
{
    return (sPlayerOnRail && sActors[RAIL_PLAYER].used) ? &sActors[RAIL_PLAYER] : NULL;
}

static void AttachCamera(void)
{
    sCameraDirty = TRUE;                   // 0x021bb3ac: sys+20 = the player's work, dirty
    sCameraSuspended = FALSE;
    sCamAreaCur = -1;
#ifdef PLATFORM_WEB
    Web3D_RailCameraTraceReset();          // 0x0218f05c
#endif
}

static void PutPlayerOnRail(const struct RailLoc *loc, u8 facing)
{
    struct RailActor *a = NewActor(RAIL_PLAYER, LOCALID_PLAYER, 0, 0);
    struct ObjectEvent *obj = &gObjectEvents[gPlayerAvatar.objectEventId];
    SetActorLoc(a, loc);
    a->facing = a->spriteDir = facing & 3;
    a->anim = ANIM_STAND;
    sPlayerOnRail = TRUE;
    sPlayerState = 0;
    sPadDirLast = 9;
    sForcedType = 0;
    ObjectEventClearHeldMovementIfActive(obj);
    gPlayerAvatar.tileTransitionState = T_NOT_MOVING;
    gPlayerAvatar.runningState = NOT_MOVING;
    PlaceSprite(a, obj);
    ActorAnim(a, obj);
    AttachCamera();
    SaveRailState();
    RAIL_LOG("[rail] player on rail: line %d front %d side %d facing %d -> world %d %d %d", loc->index, loc->front,
             loc->side, facing, a->w.pos[0] >> 12, a->w.pos[1] >> 12, a->w.pos[2] >> 12);
}

static void TakePlayerOffRail(void)
{
    struct RailActor *a = Player();
    struct ObjectEvent *obj = &gObjectEvents[gPlayerAvatar.objectEventId];
    if (!a)
        return;
    // 0x021a7258 (mode 0): grid position = trunc(world / 16), the zone camera again (0x0218e160)
    {
        struct Sprite *sprite = &gSprites[obj->spriteId];
        s32 mx, mz;
        s16 x, y;
        WorldToMapPx(a->w.pos, &mx, &mz);
        SetSpritePosToMapCoords((mx >> 4) + MAP_OFFSET, (mz >> 4) + MAP_OFFSET, &x, &y);
        obj->currentCoords.x = obj->previousCoords.x = (mx >> 4) + MAP_OFFSET;
        obj->currentCoords.y = obj->previousCoords.y = (mz >> 4) + MAP_OFFSET;
        sprite->x = x + 8;
        sprite->y = y + 16 + sprite->centerToCornerVecY;
        sprite->y2 = 0;
    }
    sPlayerOnRail = FALSE;
    a->used = FALSE;
    sCameraSettle = 2;
#ifdef PLATFORM_WEB
    Web3D_RailCameraLeave();
#endif
    SaveRailState();
}

#ifdef PLATFORM_WEB
// the harness: put the player on this zone's rail: (line << 16) | (front << 8) | (s8 side)
EMSCRIPTEN_KEEPALIVE void Web_DebugRail(int packed)
{
    struct RailLoc l;
    if (!SelectRailHere())
        return;
    l.index = (packed >> 16) & 0xFF;
    l.kind = 1;
    l.key = 1;
    l.side = (s8)(packed & 0xFF);
    l.front = (packed >> 8) & 0xFF;
    sRailMap = CurrentMapKey();
    PutPlayerOnRail(&l, 1);
}
#endif

bool32 BwRail_PlayerOnRail(void)
{
    return sPlayerOnRail && sRail != NULL;
}

bool32 BwRail_PlayerMoving(void)
{
    struct RailActor *a = Player();
    return a != NULL && (a->w.moving || a->ticks > 0);
}

bool32 BwRail_CameraFree(void)
{
    return BwRail_PlayerOnRail() || sCameraSettle;
}

bool32 BwRail_IsRailObject(const struct ObjectEvent *obj)
{
    return ActorOfObj(obj) != NULL;
}

bool32 BwRail_PlayerWorldPos(s32 *pos)
{
    struct RailActor *a = Player();
    if (!a)
        return FALSE;
    memcpy(pos, a->w.pos, sizeof(a->w.pos));
    return TRUE;
}

// the rail actor a sprite belongs to (a shadow: its owner's), or NULL
static struct RailActor *SpriteRailActor(const struct Sprite *sprite)
{
    u32 i;
    const struct Sprite *owner = sprite;
    if (!sRail)
        return NULL;
    if (sprite->callback == UpdateShadowFieldEffect)
    {
        // a shadow stands where its owner stands (its data: local id, map num, map group)
        u8 id;
        if (TryGetObjectEventIdByLocalIdAndMap(sprite->data[0], sprite->data[1], sprite->data[2], &id))
            return NULL;
        owner = &gSprites[gObjectEvents[id].spriteId];
    }
    for (i = 0; i < RAIL_ACTORS; i++)
    {
        struct RailActor *a = &sActors[i];
        struct ObjectEvent *obj;
        if (!a->used || (i == RAIL_PLAYER && !sPlayerOnRail))
            continue;
        obj = ActorObj(a);
        if (obj && obj->active && &gSprites[obj->spriteId] == owner)
            return a;
    }
    return NULL;
}

bool32 BwRail_SpriteWorldY(const struct Sprite *sprite, s32 *y)
{
    struct RailActor *a = SpriteRailActor(sprite);
    if (!a)
        return FALSE;
    *y = a->w.pos[1];
    return TRUE;
}

// where a sprite on a rail stands in the world (fx32 x, y, z): the rail's own position, which the
// camera follows too - the 3D view draws it there rather than where its 2D screen position (whole
// pixels, scrolled by the 2D camera) puts it, which wobbles against the camera as both move
// (*owner: the actor's own sprite - a shadow's owner)
bool32 BwRail_SpriteWorldPos(const struct Sprite *sprite, s32 *pos, const struct Sprite **owner)
{
    struct RailActor *a = SpriteRailActor(sprite);
    struct ObjectEvent *obj;
    if (!a || !(obj = ActorObj(a)))
        return FALSE;
    memcpy(pos, a->w.pos, sizeof(a->w.pos));
    *owner = &gSprites[obj->spriteId];
    return TRUE;
}

// ---- persistence (a save made on a rail, battles and menus) -------------------------------

static void SaveRailState(void)
{
    struct RailActor *a = Player();
    struct UnovaRailSave *s = &gSaveBlock3Ptr->unovaRail;
    if (!a)
    {
        s->active = FALSE;
        return;
    }
    s->active = TRUE;
    s->map = CurrentMapKey();
    s->index = a->w.loc.index;
    s->kind = a->w.loc.kind;
    s->key = a->w.loc.key;
    s->side = a->w.loc.side;
    s->front = a->w.loc.front;
    s->facing = a->facing;
}

// ---- events (0x0218a278) -----------------------------------------------------------------

static u8 sScriptBuf[16];

static void RunBwScript(u16 zone, u16 script)
{
    u32 fn = (u32)(uintptr_t)Script_BwScript;
    sScriptBuf[0] = SCR_OP_CALLNATIVE;
    sScriptBuf[1] = fn;
    sScriptBuf[2] = fn >> 8;
    sScriptBuf[3] = fn >> 16;
    sScriptBuf[4] = fn >> 24;
    sScriptBuf[5] = zone;
    sScriptBuf[6] = zone >> 8;
    sScriptBuf[7] = script;
    sScriptBuf[8] = script >> 8;
    sScriptBuf[9] = SCR_OP_END;
    ScriptContext_SetupScript(sScriptBuf);
}

static bool32 InRange(u16 v, u16 from, u16 n)
{
    return from <= v && v < from + n;
}

static s32 RailWarpAt(const struct RailLoc *loc)          // 0x02162598 / 0x02162e00
{
    u32 i;
    for (i = 0; i < sRailZone->nWarps; i++)
    {
        const struct BwRailWarp *w = &sRailZone->warps[i];
        if (w->line == loc->index && InRange(loc->front, w->front, w->frontLen)
         && w->side <= loc->side && loc->side < w->side + (s16)w->sideWidth)
            return i;
    }
    return -1;
}

static bool32 WarpNoDest(const struct BwRailWarp *w)      // 0x021626ec
{
    return w->destZone == 0xFFFF && w->destWarp == 0xFFFF;
}

static bool32 WarpFacingOk(const struct BwRailWarp *w, u8 dir)   // 0x021626b8
{
    static const u8 sNeed[4] = {2, 1, 4, 3};
    return w->facing == sNeed[dir & 3];
}

static u8 WarpDir(u8 facing)                              // 0x02162c54: face byte -> direction
{
    switch (facing)
    {
    case 1: return 0;
    case 3: return 2;
    case 4: return 3;
    default: return 1;
    }
}

// where across a wide rail warp the player entered (0x02162bcc)
static u16 RailEntryCode(const struct BwRailWarp *w, const struct RailLoc *loc)
{
    static const u8 sFlipFront[4] = {1, 0, 1, 0}, sFlipSide[4] = {0, 1, 1, 0};   // 0x02162bdc
    u16 d = WarpDir(w->facing), k;
    u8 flip = w->flip & 3;
    if (w->sideWidth > 1)
    {
        k = loc->side - w->side;
        if (sFlipSide[flip])
            k = w->sideWidth - 1 - k;
        return d << 8 | (w->sideWidth & 15) << 4 | (k & 15);
    }
    if (w->frontLen > 1)
    {
        k = loc->front - w->front;
        if (sFlipFront[flip])
            k = w->frontLen - 1 - k;
        return d << 8 | (w->frontLen & 15) << 4 | (k & 15);
    }
    return d << 8 | 16;
}

static s32 DecodeEntry(u16 code, u8 dstDir, bool32 flag, u8 mode, s32 n)   // 0x02162aa4
{
    s32 k, cnt, d;
    if (!code)
        return 0;
    k = code & 15;
    cnt = code >> 4 & 15;
    d = code >> 8 & 15;
    if ((d == 0 && dstDir == 3) || (d == 1 && dstDir == 2) || (d == 3 && dstDir == 0) || (d == 2 && dstDir == 1))
        k = cnt - 1 - k;
    if (flag && (mode == 0 ? d >= 2 : mode == 1 ? d <= 1 : mode == 2))
        k = cnt - 1 - k;
    if (n != cnt)
    {
        s32 hs = cnt >> 1, hd = n >> 1;
        if (((n - cnt) & 1) == 0)
            k = hd + (k - hs);
        else if (n & 1)
            k = hd + (k - (k < hs ? hs - 1 : hs));
        else
            k = (k <= hs) ? hd - 1 + (k - hs) : hd + (k - hs);
    }
    if (k < 0)
        k = 0;
    if (k > n - 1)
        k = n - 1;
    return k;
}

static void TakeRailWarp(s32 i, bool32 door, const struct RailLoc *here)
{
    const struct BwRailWarp *w = &sRailZone->warps[i];
    struct ObjectEvent *obj = &gObjectEvents[gPlayerAvatar.objectEventId];
    s32 ev = BwScript_WarpEventOf(w->index);
    if (ev < 0 || !gMapHeader.events || ev >= gMapHeader.events->warpCount)
        return;
    sEntryCode = RailEntryCode(w, here);
    RAIL_LOG("[rail] warp %d (event %d) code 0x%x door %d", w->index, ev, sEntryCode, door);
    BwRail_SetupWarp(ev, obj->currentCoords.x, obj->currentCoords.y);
    if (door)
    {
        Web3D_OpenDoorAt(obj->currentCoords.x, obj->currentCoords.y);
        PlaySE(SE_DOOR);
    }
    DoWarp();
}

static bool32 TryStepWarp(const struct RailLoc *here)      // 0x0218b0cc
{
    s32 i = RailWarpAt(here);
    const struct BwRailWarp *w;
    if (i < 0)
        return FALSE;
    w = &sRailZone->warps[i];
    if (WarpNoDest(w) || !(w->trans <= 6 && ((0x61 >> w->trans) & 1)))
        return FALSE;
    TakeRailWarp(i, FALSE, here);
    return TRUE;
}

static bool32 TryDoorWarp(struct RailActor *a, const struct RailLoc *front)   // 0x0218b13c
{
    s32 i = RailWarpAt(&a->w.loc);
    if (i >= 0)
    {
        const struct BwRailWarp *w = &sRailZone->warps[i];
        if (!WarpNoDest(w) && WarpFacingOk(w, a->facing) && w->trans == 1)
        {
            TakeRailWarp(i, FALSE, &a->w.loc);
            return TRUE;
        }
    }
    if (!front)
        return FALSE;
    i = RailWarpAt(front);
    if (i < 0 || WarpNoDest(&sRailZone->warps[i]) || !WarpFacingOk(&sRailZone->warps[i], a->facing))
        return FALSE;
    TakeRailWarp(i, sRailZone->warps[i].trans >= 36, &a->w.loc);
    return TRUE;
}

static bool32 TryTrigger(const struct RailLoc *here)       // 0x021628e4
{
    u32 i;
    for (i = 0; i < sRailZone->nTrigs; i++)
    {
        const struct BwRailTrigger *t = &sRailZone->trigs[i];
        if (t->line == here->index && InRange(here->front, t->front, t->frontLen)
         && t->side <= here->side && here->side < t->side + (s16)t->sideWidth
         && BwScript_VarGet(t->work) == t->value)
        {
            RAIL_LOG("[rail] trigger %d script %d", t->index, t->script);
            RunBwScript(sRailZone->zone, t->script);
            return TRUE;
        }
    }
    return FALSE;
}

static bool32 FacingCondOk(u16 cond, u8 dir)               // 0x021629d2
{
    switch (cond)
    {
    case 0: return dir == 0;
    case 1: return dir == 3;
    case 2: return dir == 2;
    case 3: return dir == 1;
    case 4: return TRUE;
    case 5: return dir == 2 || dir == 3;
    case 6: return dir == 0 || dir == 1;
    default: return FALSE;
    }
}

static bool32 TryBg(const struct RailLoc *front, u8 dir)   // 0x02162970
{
    u32 i;
    for (i = 0; i < sRailZone->nBgs; i++)
    {
        const struct BwRailBg *b = &sRailZone->bgs[i];
        if (b->line != front->index || b->front != front->front || b->side != front->side)
            continue;
        // type 2 (hidden items, only while their flag is clear) has no rail entry in Black's data
        if (b->type != 2 && !FacingCondOk(b->cond, dir))
            continue;
        RAIL_LOG("[rail] bg %d script %d", b->index, b->script);
        gSpecialVar_Facing = sOurDir[dir];
        RunBwScript(sRailZone->zone, b->script);
        return TRUE;
    }
    return FALSE;
}

static bool32 TryTalk(struct RailActor *p, const struct RailLoc *front)   // 0x0218b53c
{
    s32 pos[3];
    u32 i;
    if (!RailWorldOf(front, pos))
        return FALSE;
    for (i = 1; i < RAIL_ACTORS; i++)
    {
        struct RailActor *a = &sActors[i];
        struct ObjectEvent *obj;
        const u8 *script;
        u8 id;
        if (!a->used || a->localId == LOCALID_PLAYER)
            continue;
        if (TryGetObjectEventIdByLocalIdAndMap(a->localId, a->mapNum, a->mapGroup, &id))
            continue;
        obj = &gObjectEvents[id];
        if (!obj->active || a->invisible)
            continue;
        {
            // where it is - while it walks, where it is going (0x0219e2f4)
            s32 q[3];
            struct RailLoc on;
            memcpy(q, a->w.pos, sizeof(q));
            if (a->w.moving && RailSimulate(&a->w.loc, a->w.stepKey, &on))
                RailWorldOf(&on, q);
            if (!Near(pos, q))
                continue;
        }
        script = GetObjectEventScriptPointerByObjectEventId(id);
        if (!script)
            continue;
        gSelectedObjectEvent = id;
        gSpecialVar_LastTalked = obj->localId;
        gSpecialVar_Facing = sOurDir[p->facing];
        RAIL_LOG("[rail] talk to local %d", obj->localId);
        PlaySE(SE_SELECT);
        ScriptContext_SetupScript(script);
        return TRUE;
    }
    return FALSE;
}

// ---- the player's rail controller (0x021a596c) ------------------------------------------

static u8 PadDir(u16 held)        // 0x021a3ab8 / 0x021a3bb4: 9 = none
{
    u8 h = 9, v = 9;
    struct RailActor *a = Player();
    if (held & DPAD_LEFT)
        h = 2;
    else if (held & DPAD_RIGHT)
        h = 3;
    if (held & DPAD_UP)
        v = 0;
    else if (held & DPAD_DOWN)
        v = 1;
    if (h != 9 && v != 9)
    {
        // both: keep the axis we are moving along, else the vertical one
        if (a && a->codeDir >= 2 && a->code == CODE_WALK)
            return h;
        return (sPadDirLast >= 2 && sPadDirLast != 9) ? h : v;
    }
    return h != 9 ? h : v;
}

static bool32 LedgeMatches(const struct RailLoc *next, u8 dir)   // behaviours 0x72-0x75 (0x021ab158..)
{
    u16 b = TILE_BEHAVIOUR(RailTileAt(next));
    return (b == 0x74 && dir == 0) || (b == 0x75 && dir == 1) || (b == 0x73 && dir == 2) || (b == 0x72 && dir == 3);
}

static u8 ForcedTypeOf(u32 tile)   // 0x021a67a4
{
    switch (TILE_BEHAVIOUR(tile))
    {
    case 16: case 24: return 1;
    case 165: return 2;
    case 164: return 3;
    case 167: return 4;
    case 166: return 5;
    case 168: return 6;
    case 176: return 7;
    default: return 0;
    }
}

static void PlayerDecide(struct RailActor *a, u8 dir, u16 held)
{
    u32 m;
    struct RailLoc next;
    bool32 bike = (gPlayerAvatar.flags & (PLAYER_AVATAR_FLAG_MACH_BIKE | PLAYER_AVATAR_FLAG_ACRO_BIKE)) != 0;
    // forced tiles (0x021a682c): keep moving the way we are going
    if (sForcedType && a->code == CODE_NONE)
    {
        if (RailMoveTest(a, a->codeDir, &next) & 3)
        {
            sForcedType = 0;                              // 0x021a6870
        }
        else
        {
            StartWalk(a, a->codeDir, sForcedType == 7 ? 16 : 4, ANIM_FAST);
            return;
        }
    }
    if (a->code != CODE_NONE)
        return;                                           // 0x0216d3cc: not taking a code yet
    if (dir == 9)
    {
        StartCode(a, 0x00 + a->facing);                   // idle: face (1 tick)
        sPlayerState = 0;
        return;
    }
    if (sPlayerState == 0 && dir != a->facing)
    {
        StartCode(a, 0x28 + dir);                         // turn: in place 2 ticks
        sPlayerState = 2;
        return;
    }
    m = RailMoveTest(a, dir, &next);
    if (m == 0)
    {
        if (bike)
            StartWalk(a, dir, 2, ANIM_FASTER);            // form 1's walk 0x14 (unverified: the bicycle)
        else if ((held & B_BUTTON) && FlagGet(FLAG_SYS_B_DASH) && gMapHeader.allowRunning)
            StartWalk(a, dir, 4, ANIM_RUN);               // 0x58 while B is held
        else
            StartWalk(a, dir, 8, ANIM_WALK);              // 0x0C
        sPlayerState = 1;
        return;
    }
    if ((m & 2) && LedgeMatches(&next, dir))
    {
        StartCode(a, 0x38 + dir);                         // jump over the ledge: 2 tiles, 16 ticks
        sPlayerState = 1;
        return;
    }
    // bump (0x1C: in place 16 ticks); the sound unless a door warp is in front (0x021a6c6c)
    a->facing = dir;
    StartCode(a, 0x1C + dir);
    if (RailWarpAt(&next) < 0)
        RailPlaySE(0x55A, SE_WALL_HIT);
    sPlayerState = 3;
}

static bool32 PlayerEvents(struct RailActor *a, u16 newKeys, u16 heldKeys, u8 dir)
{
    struct RailLoc front, here;
    bool32 frontOk;
    if (sStepOutPending || sSlip.state)
        return FALSE;
    frontOk = RailSimulate(&a->w.loc, sDirKey[a->facing], &front);   // 0x0219e634
    if (a->stepDone)
    {
        u32 tile;
        a->stepDone = FALSE;
        here = a->w.loc;
        IncrementGameStat(GAME_STAT_STEPS);
        if (!here.over && (TryTrigger(&here) || TryStepWarp(&here)))
            return TRUE;
        if (BwRail_StepCounters())
            return TRUE;
        tile = RailTileAt(&here);
        sForcedType = NoClip(a) ? 0 : ForcedTypeOf(tile);
        if (tile != 0xFFFFFFFF && (TILE_FLAGS(tile) & 4) && BwRail_CheckWildEncounter(MB_TALL_GRASS))
            return TRUE;
    }
    if (a->code != CODE_NONE && a->code != CODE_FACE)
        return FALSE;
    if ((newKeys & A_BUTTON) && frontOk && (TryTalk(a, &front) || TryBg(&front, a->facing)))
        return TRUE;
    if (dir != 9 && dir == a->facing && !a->w.loc.over && (RailMoveTestRaw(a, a->facing, NULL) & 3) && TryDoorWarp(a, frontOk ? &front : NULL))
        return TRUE;
    // the slip-down slopes (0x0218b24c): pushing down on behaviour 0xA0 / 0xA1
    if (dir == 1 && (sPlayerState == 0 || sPlayerState == 3))
    {
        u16 b = TILE_BEHAVIOUR(RailTileAt(&a->w.loc));
        if ((b == 0xA0 || b == 0xA1) && (RailMoveTest(a, 1, NULL) & 3))
        {
            BwRail_StartSlipdown(&gObjectEvents[gPlayerAvatar.objectEventId]);
            return FALSE;
        }
    }
    return FALSE;
}

// rail -> grid (0x021a7010): on a 0xA3 rail tile, pushing toward a rail tile we can't enter but a
// grid tile we can
static bool32 TrySwitchToGrid(struct RailActor *a, u8 dir)
{
    struct RailLoc next;
    s32 mx, mz, gx, gy;
    static const s8 sDx[4] = {0, 0, -1, 1}, sDy[4] = {-1, 1, 0, 0};
    u32 t;
    if (dir == 9 || TILE_BEHAVIOUR(RailTileAt(&a->w.loc)) != 0xA3)
        return FALSE;
    if (RailSimulate(&a->w.loc, sDirKey[dir], &next) && !RailTileNotWalkable(RailTileAt(&next)))
        return FALSE;
    WorldToMapPx(a->w.pos, &mx, &mz);
    gx = ((mx + sDx[dir] * 16) >> 4) + MAP_OFFSET;
    gy = ((mz + sDy[dir] * 16) >> 4) + MAP_OFFSET;
    t = MapGridGetCollisionAt(gx, gy);
    if (t)
        return FALSE;
    RAIL_LOG("[rail] rail -> grid at %d %d", gx - MAP_OFFSET, gy - MAP_OFFSET);
    a->facing = dir;
    TakePlayerOffRail();
    ObjectEventTurn(&gObjectEvents[gPlayerAvatar.objectEventId], sOurDir[dir]);
    return TRUE;
}

// Pokémon World, No Clip: off the rail and over walkable grid (a zone with both): onto the grid
static bool32 TryStrayToGrid(struct RailActor *a, u8 dir)
{
    s32 mx, mz;
    if (dir == 9 || !sRailZone->nSwitch || !NoClip(a) || !RailLocFree(&a->w.loc))
        return FALSE;
    WorldToMapPx(a->w.pos, &mx, &mz);
    if (MapGridGetCollisionAt((mx >> 4) + MAP_OFFSET, (mz >> 4) + MAP_OFFSET))
        return FALSE;
    a->facing = dir;
    TakePlayerOffRail();
    ObjectEventTurn(&gObjectEvents[gPlayerAvatar.objectEventId], sOurDir[dir]);
    return TRUE;
}

bool32 BwRail_PlayerInput(struct FieldInput *input, u16 newKeys, u16 heldKeys)
{
    struct RailActor *a = Player();
    u8 dir;
    if (!a)
        return FALSE;
    sKeysNew |= newKeys;
    if (sTickPhase)
        return FALSE;                    // Black's field runs every second frame
    newKeys = sKeysNew;
    sKeysNew = 0;
    if (TryRunOnFrameMapScript() == TRUE)
        return TRUE;
    dir = PadDir(heldKeys);
    if (PlayerEvents(a, newKeys, heldKeys, dir))
        return TRUE;
    if (sSlip.state || sStepOutPending)
        return FALSE;
    if (a->code == CODE_NONE || a->code == CODE_FACE)
    {
        if (newKeys & START_BUTTON)
        {
            FlagSet(FLAG_OPENED_START_MENU);
            PlaySE(SE_WIN_OPEN);
            ShowStartMenu();
            return TRUE;
        }
        if ((newKeys & SELECT_BUTTON) && UseRegisteredKeyItemOnField() == TRUE)
            return TRUE;
        if (input->input_field_1_2 && DEBUG_OVERWORLD_MENU && !DEBUG_OVERWORLD_IN_MENU)
        {
            PlaySE(SE_WIN_OPEN);
            FreezeObjectEvents();
            Debug_ShowMainMenu();
            return TRUE;
        }
        if (a->code == CODE_NONE && (TrySwitchToGrid(a, dir) || TryStrayToGrid(a, dir)))
            return FALSE;
    }
    PlayerDecide(a, dir, heldKeys);
    if (dir != 9)
        sPadDirLast = dir;
    return FALSE;
}

// grid -> rail (0x021a6f5c): standing on a 0xA3 grid tile, pushing toward a grid tile we can't enter
// and a rail step that way from here is possible
static bool32 FindRailLocNear(const s32 *pos, u8 dir, s32 dyMax, struct RailLoc *out)
{
    // Black finds the rail location at the player's position by casting a short vertical segment
    // against the rail (0x021a71e4 -> 0x021b7a84); here: the nearest whole-tile rail spot within a
    // tile (unverified: 0x021b7a84 not decoded)
    u32 li;
    s32 best = 0x7FFFFFFF;
    bool32 found = FALSE;
    for (li = 0; li < sRail->nLines; li++)
    {
        const struct BwRailLine *L = &sRail->lines[li];
        s32 f, s, wmax = 0, k;
        for (k = 0; k < 4; k++)
        {
            if (sRail->points[L->p1].width[k] > wmax)
                wmax = sRail->points[L->p1].width[k];
            if (sRail->points[L->p2].width[k] > wmax)
                wmax = sRail->points[L->p2].width[k];
        }
        {
            // too far away to pass here
            s32 px = Abs32(sRail->points[L->p1].pos[0] - pos[0]) >> 12, pz = Abs32(sRail->points[L->p1].pos[2] - pos[2]) >> 12;
            s32 reach = L->len * 24 + wmax * 2 + 32;
            if (px > reach || pz > reach)
                continue;
        }
        for (f = 0; f <= L->len; f++)
        {
            for (s = -wmax / 16; s <= wmax / 16; s++)
            {
                struct RailLoc l = {li, 1, sDirKey[dir & 3], s, f};
                s32 p[3], dx, dz, dy, d;
                if (!RailLocValid(&l) || !RailWorldOf(&l, p))
                    continue;
                dx = (p[0] - pos[0]) >> 12;
                dz = (p[2] - pos[2]) >> 12;
                dy = (p[1] - pos[1]) >> 12;
                if (dy < -dyMax || dy > dyMax)
                    continue;
                d = dx * dx + dz * dz;
                if (d < best && d <= 8 * 8)
                {
                    best = d;
                    *out = l;
                    found = TRUE;
                }
            }
        }
    }
    return found;
}

static bool32 FindRailLocAt(const s32 *pos, u8 dir, struct RailLoc *out)
{
    return FindRailLocNear(pos, dir, 4, out);
}

static bool32 OnSwitchTile(s16 x, s16 y)
{
    u32 i;
    s16 ox, oy;
    BwScript_ZoneOrigin(&ox, &oy);
    for (i = 0; i < sRailZone->nSwitch; i++)
        if (sRailZone->switchTiles[i][0] == x - MAP_OFFSET + ox && sRailZone->switchTiles[i][1] == y - MAP_OFFSET + oy)
            return TRUE;
    return FALSE;
}

bool32 BwRail_GridInput(struct FieldInput *input)
{
    struct ObjectEvent *obj = &gObjectEvents[gPlayerAvatar.objectEventId];
    struct RailLoc loc, next;
    s16 x, y, ox, oy;
    s32 pos[3];
    u8 dir;
    bool32 stray;
    if (!sRail || sPlayerOnRail || !input->dpadDirection || gPlayerAvatar.tileTransitionState != T_NOT_MOVING)
        return FALSE;
    // Pokémon World, No Clip: off the walkable grid, back onto a rail that passes
    stray = FlagGet(FLAG_PW_DEBUG_NO_CLIP) && MapGridGetCollisionAt(obj->currentCoords.x, obj->currentCoords.y);
    if (!stray && (!sRailZone->nSwitch || !OnSwitchTile(obj->currentCoords.x, obj->currentCoords.y)))
        return FALSE;
    dir = BwDirOf(input->dpadDirection);
    x = obj->currentCoords.x + (dir == 2 ? -1 : dir == 3 ? 1 : 0);
    y = obj->currentCoords.y + (dir == 0 ? -1 : dir == 1 ? 1 : 0);
    if (!MapGridGetCollisionAt(x, y))
        return FALSE;                                    // the grid step is possible: stay on the grid
    BwScript_ZoneOrigin(&ox, &oy);
    pos[0] = ((obj->currentCoords.x - MAP_OFFSET + ox) * 16 + 8) << 12;
    pos[2] = ((obj->currentCoords.y - MAP_OFFSET + oy) * 16 + 8) << 12;
    pos[1] = 0;
    {
        // the grid has no height of its own here: take the rail's at the nearest spot
        u32 li;
        s32 best = 0x7FFFFFFF;
        for (li = 0; li < sRail->nPoints; li++)
        {
            const s32 *p = sRail->points[li].pos;
            s32 dx = (p[0] - pos[0]) >> 12, dz = (p[2] - pos[2]) >> 12;
            if (dx * dx + dz * dz < best)
            {
                best = dx * dx + dz * dz;
                pos[1] = p[1];
            }
        }
    }
    if (!FindRailLocNear(pos, dir, stray ? 64 : 4, &loc) || !RailSimulate(&loc, sDirKey[dir], &next))
        return FALSE;
    RAIL_LOG("[rail] grid -> rail: line %d front %d side %d", loc.index, loc.front, loc.side);
    PutPlayerOnRail(&loc, dir);
    return TRUE;
}

// 0x021a6dc4 (script command 0x195, Icirrus Gym's bridge ends): the player off the rail onto the
// grid, or from the grid onto the rail where it stands, facing as it faces
bool32 BwRail_SwitchGridRail(void)
{
    struct ObjectEvent *obj = &gObjectEvents[gPlayerAvatar.objectEventId];
    struct RailLoc loc;
    s16 ox, oy;
    s32 pos[3];
    u32 li;
    s32 best = 0x7FFFFFFF;
    u8 dir;
    if (!sRail || !sRailZone || !sRailZone->nSwitch)
        return FALSE;
    if (sPlayerOnRail)
    {
        struct RailActor *a = Player();
        if (!a)
            return FALSE;
        TakePlayerOffRail();
        ObjectEventTurn(obj, sOurDir[a->facing & 3]);
        return TRUE;
    }
    dir = BwDirOf(obj->facingDirection);
    BwScript_ZoneOrigin(&ox, &oy);
    pos[0] = ((obj->currentCoords.x - MAP_OFFSET + ox) * 16 + 8) << 12;
    pos[2] = ((obj->currentCoords.y - MAP_OFFSET + oy) * 16 + 8) << 12;
    pos[1] = 0;
    for (li = 0; li < sRail->nPoints; li++)   // as BwRail_GridInput: the nearest rail point's height
    {
        const s32 *p = sRail->points[li].pos;
        s32 dx = (p[0] - pos[0]) >> 12, dz = (p[2] - pos[2]) >> 12;
        if (dx * dx + dz * dz < best)
        {
            best = dx * dx + dz * dz;
            pos[1] = p[1];
        }
    }
    if (!FindRailLocAt(pos, dir, &loc))
        return FALSE;
    PutPlayerOnRail(&loc, dir);
    return TRUE;
}

// ---- the camera (0x021b79f0; the camera functions 0x021dddb8; camera areas 0x021ab660) --------

bool32 BwRail_CameraAttached(void)
{
    return Player() != NULL;
}

void BwRail_SuspendCamera(bool32 suspend)       // 0x021bb260
{
    sCameraSuspended = suspend;
}

// the field camera went back to the zone's (a new zone id reached the page): the rail camera again
// on the next tick, as when the player moves
void BwRail_CameraRefresh(void)
{
    sCameraDirty = TRUE;
    sCameraPending = TRUE;
}

#ifdef PLATFORM_WEB
static s32 LerpFD(s32 v1, s32 v2, s32 front, s32 len)
{
    return v1 + FxDiv(FxMul(v2 - v1, front << 12), len << 12);
}

static u16 AngLerp(u16 a1, u16 a2, s32 t)
{
    s32 d = (s32)a2 - (s32)a1;
    if (d >= 0x8000)
        d -= 0x10000;
    else if (d <= -0x8000)
        d += 0x10000;
    return (u16)(a1 + (FxMul(d << 12, t) >> 12));
}

static void Orbit(u16 ang, s32 dist, const s32 *c, const s32 *workPos)    // 0x021ba7e0
{
    s32 p[3], n[3], eye[3], h, r;
    Web3D_RailCamMode(2);
    Web3D_CameraBind(FALSE);
    p[0] = workPos[0] - c[0];
    p[1] = 0;
    p[2] = workPos[2] - c[2];
    VecNormalize(p, n);
    h = FxMul(BwSinFx(ang), dist);
    r = FxMul(BwCosFx(ang), dist);
    eye[0] = c[0] + FxMul(n[0], r);
    eye[1] = c[1] + h;
    eye[2] = c[2] + FxMul(n[2], r);
    Web3D_RailCamSetEye(eye);
    Web3D_RailCamSetPoint(c);
}

static void RailDirOf(const struct RailWork *W, s32 *d)    // 0x021b8050
{
    s32 p0[3], p1[3];
    CurvePos(sRail, W->line, W->front, W->len, 0, p0);
    if (W->front + 16 <= W->len)
        CurvePos(sRail, W->line, W->front + 16, W->len, 0, p1);
    else
    {
        memcpy(p1, p0, sizeof(p1));
        CurvePos(sRail, W->line, W->front - 16 < 0 ? 0 : W->front - 16, W->len, 0, p0);
    }
    d[0] = p1[0] - p0[0];
    d[1] = p1[1] - p0[1];
    d[2] = p1[2] - p0[2];
    VecNormalize(d, d);
}

static void RunCameraType(const struct RailWork *W)
{
    const struct BwRailLine *L = &sRail->lines[W->line];
    const struct BwRailCam *cam, *c1, *c2;
    static const struct BwRailCam sNone = {0xFFFF};
    s32 t, centre[3], d[3], v[3];
    u32 i;
    if (L->cam == 0xFFFF)
        return;
    cam = (L->cam < sRail->nCams) ? &sRail->cams[L->cam] : &sNone;
    c1 = (sRail->points[L->p1].cam >= 0 && sRail->points[L->p1].cam < sRail->nCams) ? &sRail->cams[sRail->points[L->p1].cam] : &sNone;
    c2 = (sRail->points[L->p2].cam >= 0 && sRail->points[L->p2].cam < sRail->nCams) ? &sRail->cams[sRail->points[L->p2].cam] : &sNone;
    t = FxDiv(W->front << 12, W->len << 12);
    switch (cam->type == 0xFFFF ? 0xFFFF : (cam->type < 20 ? cam->type : 0))
    {
    case 0:   // 0x021ba25c: absolute eye = position + p, follows
        Web3D_RailCamMode(2);
        Web3D_CameraBind(TRUE);
        for (i = 0; i < 3; i++)
            v[i] = W->pos[i] + cam->p[i];
        Web3D_RailCamSetEye(v);
        break;
    case 1:   // 0x021ba2b4
    case 15:  // 0x021ba310
        Web3D_RailCamMode(0);
        Web3D_CameraBind(cam->type == 1);
        Web3D_RailCamSetAngles((u16)cam->p[0], (u16)cam->p[1], cam->p[2]);
        if (cam->type == 15)
        {
            CurvePos(sRail, W->line, W->front, W->len, 0, centre);
            Web3D_RailCamSetPoint(centre);
        }
        break;
    case 2:   // 0x021ba348: blend the end points' cameras
    case 14:  // 0x021ba494
    case 16:  // 0x021ba4c4
        Web3D_RailCamMode(0);
        Web3D_CameraBind(cam->type == 2);
        Web3D_RailCamSetAngles(AngLerp((u16)c1->p[0], (u16)c2->p[0], t), AngLerp((u16)c1->p[1], (u16)c2->p[1], t),
                               c1->p[2] + FxMul(c2->p[2] - c1->p[2], t));
        if (cam->type == 14)
            Web3D_RailCamSetPoint(W->pos);
        else if (cam->type == 16)
        {
            CurvePos(sRail, W->line, W->front, W->len, 0, centre);
            Web3D_RailCamSetPoint(centre);
        }
        break;
    case 3:   // 0x021ba4fc: fixed camera
        Web3D_RailCamMode(2);
        Web3D_CameraBind(FALSE);
        Web3D_RailCamSetEye(&cam->p[0]);
        Web3D_RailCamSetPoint(&cam->p[3]);
        break;
    case 4:   // 0x021ba550: fixed cameras blended along the line
        Web3D_RailCamMode(2);
        Web3D_CameraBind(FALSE);
        for (i = 0; i < 3; i++)
        {
            v[i] = LerpFD(c1->p[i], c2->p[i], W->front, W->len);
            centre[i] = LerpFD(c1->p[3 + i], c2->p[3 + i], W->front, W->len);
        }
        Web3D_RailCamSetEye(v);
        Web3D_RailCamSetPoint(centre);
        break;
    case 5:   // 0x021ba6e8: orbit, angle blended linearly, centre from point 1's camera
    {
        u16 ang = (u16)(c1->p[0] + ((c2->p[0] - c1->p[0]) * W->front) / (W->len ? W->len : 1));
        s32 dist = LerpFD(c1->p[1], c2->p[1], W->front, W->len ? W->len : 1);
        Orbit(ang, dist, &c1->p[2], W->pos);
        break;
    }
    case 6:   // 0x021ba7b0
        Orbit((u16)cam->p[0], cam->p[1], &cam->p[2], W->pos);
        break;
    case 7:   // 0x021ba8e0
        for (i = 0; i < 3; i++)
            centre[i] = LerpFD(cam->p[2 + i], cam->p[5 + i], W->front, W->len);
        Orbit((u16)cam->p[0], cam->p[1], centre, W->pos);
        break;
    case 8:   // 0x021ba9b4: away from a centre
        Web3D_RailCamMode(0);
        Web3D_CameraBind(TRUE);
        v[0] = W->pos[0] - cam->p[2];
        v[1] = 0;
        v[2] = W->pos[2] - cam->p[3];
        VecNormalize(v, v);
        Web3D_RailCamSetAngles((u16)cam->p[0], Atan2Idx(v[0], v[2]), cam->p[1]);
        break;
    case 9:   // 0x021baa30: along the rail's direction
    case 10:  // 0x021baa9c
    case 11:  // 0x021bab30
    {
        u16 yaw, pitch;
        RailDirOf(W, d);
        yaw = (u16)(Atan2Idx(-d[0], -d[2]) + cam->p[0]);
        pitch = (u16)cam->p[1];
        if (cam->type == 10)
        {
            s32 h[3] = {d[0], 0, d[2]};
            pitch = (u16)(Atan2Idx(-d[1], VecMag(h)) + cam->p[1]);
        }
        Web3D_RailCamMode(0);
        Web3D_CameraBind(cam->type != 11);
        Web3D_RailCamSetAngles(pitch, yaw, cam->p[2]);
        if (cam->type == 11)
        {
            CurvePos(sRail, W->line, W->front, W->len, 0, centre);
            Web3D_RailCamSetPoint(centre);
        }
        break;
    }
    case 12:  // 0x021babb4 / 0x021bb014: the camera at an end of the line
    case 13:  // 0x021babdc
    {
        const struct BwRailCam *ce = (cam->type == 12) ? c1 : c2;
        s32 f = (cam->type == 12) ? 0 : W->len;
        CurvePos(sRail, W->line, f, W->len, W->side, centre);
        Web3D_RailCamMode(0);
        Web3D_CameraBind(FALSE);
        Web3D_RailCamSetPoint(centre);
        Web3D_RailCamSetAngles((u16)ce->p[0], (u16)ce->p[1], ce->p[2]);
        break;
    }
    case 17:  // 0x021bac04
    case 19:  // 0x021bac74
        Web3D_RailCamMode(0);
        Web3D_CameraBind(cam->type == 17);
        Web3D_RailCamSetAngles((u16)cam->p[0], (u16)cam->p[1], cam->p[2]);
        Web3D_RailCamSetOffset(&cam->p[3]);
        if (cam->type == 19)
        {
            Web3D_RailCamSetPoint(W->pos);
            Web3D_RailCameraTraceReset();
        }
        break;
    case 18:  // 0x021baca8
        Web3D_RailCamMode(0);
        Web3D_CameraBind(TRUE);
        Web3D_RailCamSetAngles(AngLerp((u16)c1->p[0], (u16)c2->p[0], t), AngLerp((u16)c1->p[1], (u16)c2->p[1], t),
                               c1->p[2] + FxMul(c2->p[2] - c1->p[2], t));
        for (i = 0; i < 3; i++)
            v[i] = c1->p[3 + i] + FxMul(c2->p[3 + i] - c1->p[3 + i], t);
        Web3D_RailCamSetOffset(v);
        break;
    }
}

// the camera areas (a/0/8/0): check 0 = a sector around a centre, action 0 = orbit (0x021ab890 / 0x021ab908)
static bool32 CamAreaCheck(const struct BwCamAreaEntry *e, const s32 *pos)
{
    s32 v[3], d;
    u16 a, a0 = (u16)e->w[0], a1 = (u16)e->w[1];
    if ((e->w[16] & 0xFFFF) != 0)
        return FALSE;                                      // check 1 (grid rectangle): not on rails
    v[0] = pos[0] - e->w[4];
    v[1] = 0;
    v[2] = pos[2] - e->w[6];
    d = VecMag(v);
    a = Atan2Idx(v[0], v[2]);
    if (d < e->w[2] || d >= e->w[3])
        return FALSE;
    return (a1 < a0) ? (a >= a0 || a < a1) : (a >= a0 && a < a1);
}

static void CamAreaAction(const struct BwCamAreaEntry *e, u16 action, const s32 *pos)
{
    s32 p[3], n[3], eye[3], c[3], h, r;
    if (action != 0)
        return;                                            // actions 1-7: grid cameras (unused on rails)
    c[0] = e->w[4];
    c[1] = e->w[5];
    c[2] = e->w[6];
    Web3D_RailCamMode(2);
    p[0] = pos[0] - c[0];
    p[1] = 0;
    p[2] = pos[2] - c[2];
    VecNormalize(p, n);
    h = FxMul(BwSinFx((u16)e->w[7]), e->w[8]);
    r = FxMul(BwCosFx((u16)e->w[7]), e->w[8]);
    eye[0] = c[0] + FxMul(n[0], r);
    eye[1] = c[1] + h;
    eye[2] = c[2] + FxMul(n[2], r);
    Web3D_RailCamSetEye(eye);
    Web3D_RailCamSetPoint(c);
}
#endif

void BwRail_UpdateCamera(void)
{
#ifdef PLATFORM_WEB
    struct RailActor *a = Player();
    if (!a || !sRail)
        return;
    if (!sCameraPending)
        return;
    sCameraPending = FALSE;
    if (sCameraSuspended)
        return;
    if (a->w.moved || sCameraDirty)
    {
        RunCameraType(&a->w);
        sCameraDirty = FALSE;
    }
    if (sRailZone->camAreas && sRailZone->nCamArea)       // 0x021ab660, right after the rail camera
    {
        s32 in = -1;
        u32 i;
        for (i = 0; i < sRailZone->nCamArea; i++)
            if (CamAreaCheck(&sRailZone->camAreas[i], a->w.pos))
                in = i;
        if (in != sCamAreaCur)
        {
            if (sCamAreaCur >= 0)
                CamAreaAction(&sRailZone->camAreas[sCamAreaCur], sRailZone->camAreas[sCamAreaCur].w[17] >> 16, a->w.pos);
            if (in >= 0)
                CamAreaAction(&sRailZone->camAreas[in], sRailZone->camAreas[in].w[17] & 0xFFFF, a->w.pos);
            sCamAreaCur = in;
        }
        else if (in >= 0)
        {
            CamAreaAction(&sRailZone->camAreas[in], sRailZone->camAreas[in].w[16] >> 16, a->w.pos);
        }
    }
#endif
}

// ---- the slip-down (script command 0x7A, the 0xA0 / 0xA1 slopes; overlay 63 0x021f36c0) -------

void BwRail_StartSlipdown(struct ObjectEvent *obj)
{
    struct RailActor *a = ActorOfObj(obj);
    s32 v[3], seg[3], p[3], w, i;
    struct RailLoc l;
    bool32 ok;
    if (!a)
        return;
    // state 0 (0x021f37aa): one tile ahead, then down along the facing until the rail
    {
        u8 dir = a->facing;
        s32 dx = (dir == 2) ? -0x1000 : (dir == 3) ? 0x1000 : 0, dz = (dir == 0) ? -0x1000 : (dir == 1) ? 0x1000 : 0;
        // the facing in the world (0x0219e784): along the rail's tangent
        {
            s32 p0[3], p1[3];
            const struct RailWork *W = &a->w;
            CurvePos(sRail, W->line, W->front, W->len, 0, p0);
            if (W->front + 16 <= W->len)
                CurvePos(sRail, W->line, W->front + 16, W->len, 0, p1);
            else
            {
                memcpy(p1, p0, sizeof(p1));
                CurvePos(sRail, W->line, W->front - 16 < 0 ? 0 : W->front - 16, W->len, 0, p0);
            }
            v[0] = p1[0] - p0[0];
            v[1] = 0;
            v[2] = p1[2] - p0[2];
            if (v[0] || v[2])
            {
                static const u8 sIdx[5][4] = {{0, 1, 2, 3}, {0, 1, 2, 3}, {2, 3, 1, 0}, {1, 0, 3, 2}, {3, 2, 0, 1}};
                static const u16 sAng[4] = {0, 0x8000, 0x4000, 0xC000};
                u8 key = sRail->lines[W->line].key;
                u16 rot = sAng[sIdx[key <= 4 ? key : 0][dir & 3]];
                s32 s = BwSinFx(rot), c = BwCosFx(rot), t[3];
                VecNormalize(v, t);
                v[0] = (s32)(((s64)t[0] * c + (s64)t[2] * s + 0x800) >> 12);
                v[2] = (s32)((-(s64)t[0] * s + (s64)t[2] * c + 0x800) >> 12);
                v[1] = 0;
                VecNormalize(v, v);
            }
            else
            {
                v[0] = dx;
                v[1] = 0;
                v[2] = dz;
            }
        }
        for (i = 0; i < 3; i++)
            sSlip.start[i] = a->w.pos[i] + (i == 1 ? 0 : v[i] * 16);
    }
    // the landing spot: the nearest rail spot below the line from there (0x021b7a84, unverified),
    // then as far to the low side as unblocked tiles go
    seg[1] = -0xA000;
    {
        s32 dd = FxMul(sSlip.start[1] + 0xA000, 0x127B);
        seg[0] = sSlip.start[0] + FxMul(v[0], dd);
        seg[2] = sSlip.start[2] + FxMul(v[2], dd);
    }
    ok = FALSE;
    {
        // search the rail spots along the segment start -> seg for the first one under it
        s32 k;
        for (k = 1; k <= 32 && !ok; k++)
        {
            for (i = 0; i < 3; i++)
                p[i] = sSlip.start[i] + (s32)(((s64)(seg[i] - sSlip.start[i]) * k) / 32);
            ok = FindRailLocAt(p, a->facing, &l);
        }
    }
    if (!ok)
        return;
    w = RailWidthTiles(&l);
    ok = !(TILE_FLAGS(RailTileAt(&l)) & 1);
    sSlip.loc = l;
    l.side = (l.side + 2 < w) ? l.side + 2 : w;
    for (i = 0; i < w + l.side; i++)
    {
        l.side--;
        if (TILE_FLAGS(RailTileAt(&l)) & 1)
            break;
        sSlip.loc = l;
        ok = TRUE;
    }
    if (!ok || !RailWorldOf(&sSlip.loc, sSlip.end))
        return;
    for (i = 0; i < 3; i++)
        sSlip.dir[i] = sSlip.end[i] - sSlip.start[i];
    {
        s32 len = VecMag(sSlip.dir);
        VecNormalize(sSlip.dir, sSlip.dir);
        sSlip.frames = (len + 0x7FFF) / 0x8000;          // ceil(len / 8.0)
        if (sSlip.frames < 1)
            sSlip.frames = 1;
    }
    sSlip.t = 0;
    sSlip.actor = a - sActors;
    sSlip.state = 4;
    {
        u16 song = BwScript_Song(0x6ED);
        if (song)
            PlaySE(song);
    }
}

static void SlipTick(void)
{
    struct RailActor *a;
    u32 i;
    if (!sSlip.state)
        return;
    a = &sActors[sSlip.actor];
    if (sSlip.state == 4 || sSlip.state == 5)            // 0x021f3ace: 8 units a run, linearly
    {
        sSlip.state = 5;
        sSlip.t++;
        if (sSlip.t >= sSlip.frames)
        {
            memcpy(a->w.pos, sSlip.end, sizeof(a->w.pos));
            sSlip.state = 8;
        }
        else
        {
            for (i = 0; i < 3; i++)
                a->w.pos[i] = sSlip.start[i] + FxMul(sSlip.dir[i], 0x8000 * sSlip.t);
        }
        a->w.moved = TRUE;
        sCameraPending = TRUE;
        return;
    }
    if (sSlip.state == 8)                               // 0x021f3cfa
    {
        SetActorLoc(a, &sSlip.loc);
        a->w.moved = TRUE;
        sCameraDirty = TRUE;
        sSlip.state = 0;
        if (a == Player())
            SaveRailState();
    }
}

// ---- script movement (ActorCmdExec on a rail actor) ---------------------------------------

bool32 BwRail_StartMoveList(struct ObjectEvent *obj, const u8 *list, u32 limit)
{
    struct RailActor *a = ActorOfObj(obj);
    u32 n = 0;
    if (!a)
        return FALSE;
    while (limit >= 4 && n < RAIL_LIST_MAX)
    {
        u16 code = list[0] | (list[1] << 8), count = list[2] | (list[3] << 8);
        if (code == 0xFE)
            break;
        list += 4;
        limit -= 4;
        if (code > 0xFF)
            continue;
        a->list[n][0] = code;
        a->list[n][1] = count ? (count > 255 ? 255 : count) : 1;
        n++;
    }
    a->listLen = n;
    a->listPos = 0;
    a->repeat = 0;
    RAIL_LOG("[rail] move list for local %d: %d codes (first 0x%x)", a->localId, n, n ? a->list[0][0] : 0);
    return TRUE;
}

bool32 BwRail_MovesBusy(void)
{
    u32 i;
    if (sSlip.state)
        return TRUE;
    for (i = 0; i < RAIL_ACTORS; i++)
        if (sActors[i].used && (sActors[i].listPos < sActors[i].listLen || (sActors[i].listLen && sActors[i].code != CODE_NONE)))
            return TRUE;
    return FALSE;
}

static void ListTick(struct RailActor *a)
{
    // Black runs the next step at once when one finishes in the same tick (0x02197edc)
    u32 guard = 0;
    while (a->code == CODE_NONE && a->listPos < a->listLen && guard++ < 8)
    {
        StartCode(a, a->list[a->listPos][0]);
        if (++a->repeat >= a->list[a->listPos][1])
        {
            a->repeat = 0;
            a->listPos++;
        }
        if (a->code != CODE_NONE)
            break;
    }
    if (a->listPos >= a->listLen && a->code == CODE_NONE)
        a->listLen = a->listPos = 0;
}

// ---- script commands 0x71 / 0x72 / 0x7C / 0x7D ------------------------------------------

bool32 BwRail_SetObjectRailPos(struct ObjectEvent *obj, u16 line, u16 front, u16 x)   // 0x021b8484
{
    struct RailActor *a;
    struct RailLoc l;
    if (!sRail || line >= sRail->nLines)
        return FALSE;
    if (obj->isPlayer && !sPlayerOnRail)
    {
        struct RailLoc l0 = {line, 1, 1, 0, front};
        PutPlayerOnRail(&l0, BwDirOf(obj->facingDirection));
    }
    a = ActorOfObj(obj);
    if (!a)
        return FALSE;
    l = a->w.loc;                         // kind and key are kept
    l.index = line;
    l.side = 0;
    l.front = front;
    RailSetLocation(&a->w, &l);
    l.side = (s16)x - a->w.width / 16;    // x counts from the line's left edge
    a->w.loc = a->w.prevLoc = l;
    SetActorLoc(a, &l);                   // 0x0219e2c0: the actor stands there
    if (a == Player())
    {
        sCameraDirty = TRUE;
        SaveRailState();
    }
    return TRUE;
}

bool32 BwRail_GetObjectRailPos(struct ObjectEvent *obj, u16 *line, u16 *front, u16 *x)   // 0x021b83fc
{
    struct RailActor *a = ActorOfObj(obj);
    s32 w0, w1;
    if (!a)
        return FALSE;
    *line = a->w.line;
    *front = a->w.front / 16;
    w0 = RailWidth(sRail, a->w.line, 0, a->w.len);
    w1 = RailWidth(sRail, a->w.line, a->w.len, a->w.len);
    *x = a->w.side / 16 + (w0 > w1 ? w0 : w1) / 16;
    return TRUE;
}

// ---- arrival and the field coming back -----------------------------------------------------

void BwRail_NoteWarp(s8 warpEventId, s16 x, s16 y)
{
    // a grid warp into a rail warp: Black's entry code from where in the warp the player is (0x02162b68)
    u16 zone = BwScript_CurrentZone();
    s32 bw;
    u32 i;
    if (BwRail_PlayerOnRail())
        return;                            // a rail warp: TakeRailWarp made the code already
    bw = BwScript_BwWarpOfEvent(warpEventId);
    sEntryCode = 0;
    if (bw < 0)
        return;
    for (i = 0; i < RAIL_COUNT(GridToRailWarps); i++)
    {
        const struct BwGridToRailWarp *g = &RAIL_TAB(GridToRailWarps)[i];
        if (g->zone == zone && g->index == bw)
        {
            s32 k = warpEventId - BwScript_WarpEventOf(bw);
            u16 d = WarpDir(g->facing);
            if (g->w > 1 || g->h > 1)
                sEntryCode = d << 8 | ((g->w > 1 ? g->w : g->h) & 15) << 4 | (k & 15);
            else
                sEntryCode = d << 8 | 16;
            return;
        }
    }
}

static u8 ArrivalFacing(u8 face)   // 0x02185758: face byte 1 up, 2 down, 3 left, 4 right
{
    switch (face)
    {
    case 2: return 1;
    case 3: return 2;
    case 4: return 3;
    default: return 0;
    }
}

// back from a battle or a menu: our field camera is made anew at whole tiles (ResetCameraUpdateInfo),
// but on a rail it stood between them: put its offset back before the objects are placed
static EWRAM_DATA s16 sSavedCamX = 0, sSavedCamY = 0;
static EWRAM_DATA bool8 sCameraRestored = FALSE;

void BwRail_RestoreCamera(void)
{
    sCameraRestored = FALSE;
    if (sPlayerOnRail && sRailMap == CurrentMapKey())
    {
        gFieldCamera.x = sSavedCamX;
        gFieldCamera.y = sSavedCamY;
        sCameraRestored = TRUE;
    }
}

void BwRail_OnFieldReady(bool32 newMap)
{
    struct UnovaRailSave *s = &gSaveBlock3Ptr->unovaRail;
    u16 map = CurrentMapKey();
    s8 warpId = gSaveBlock1Ptr->location.warpId;
    bool32 restored = sCameraRestored && !newMap;
    sCameraRestored = FALSE;
    sCameraSettle = 0;
    sTickPhase = 0;
    sKeysNew = 0;
    if (!SelectRailHere())
    {
        ClearActors();
        sRailMap = map;
        s->active = FALSE;
        return;
    }
    if (newMap || sRailMap != map)
    {
        ClearActors();
        sRailMap = map;
    }
    sStepOutPending = FALSE;
    if (newMap)
    {
        // the arrival (0x021857c0): a rail warp puts the player on the rail, a position (Fly,
        // Teleport) the zone's default location when it is a rail one, a grid warp the grid
        s32 bw = warpId >= 0 ? BwScript_BwWarpOfEvent(warpId) : -1;
        u32 i;
        for (i = 0; bw >= 0 && i < sRailZone->nWarps; i++)
        {
            const struct BwRailWarp *w = &sRailZone->warps[i];
            if (w->index == bw)
            {
                struct RailLoc l;
                u8 dir = WarpDir(w->facing);
                l.index = w->line;
                l.kind = 1;
                l.key = sDirKey[dir];
                l.side = w->side;
                l.front = w->front;
                if (w->sideWidth > 1)
                    l.side += DecodeEntry(sEntryCode, dir, TRUE, w->flip, w->sideWidth);
                else if (w->frontLen > 1)
                    l.front += DecodeEntry(sEntryCode, dir, TRUE, w->flip, w->frontLen);
                PutPlayerOnRail(&l, ArrivalFacing(w->facing));
                // the step out of the door: transitions 2, 3, 4 and above 6 (0x021618e0)
                if (w->trans == 2 || w->trans == 3 || w->trans == 4 || w->trans > 6)
                {
                    sStepOutPending = TRUE;
                    sStepOutDir = ArrivalFacing(w->facing);
                }
                break;
            }
        }
        if (!sPlayerOnRail && warpId < 0 && sRailZone->hasDefault)
        {
            struct RailLoc l = {sRailZone->defLine, 1, 0, sRailZone->defSide, sRailZone->defFront};
            PutPlayerOnRail(&l, 1);            // the default location faces down (0x02014204)
        }
        sEntryCode = 0;
    }
    else if (!sPlayerOnRail && s->active && s->map == map)
    {
        // a saved game continued on a rail
        struct RailLoc l = {s->index, s->kind, s->key, s->side, s->front};
        PutPlayerOnRail(&l, s->facing);
    }
    else if (sPlayerOnRail)
    {
        // back from a battle or a menu: the objects were made anew
        struct RailActor *a = Player();
        PlaceSprite(a, &gObjectEvents[gPlayerAvatar.objectEventId]);
        ActorAnim(a, &gObjectEvents[gPlayerAvatar.objectEventId]);
        AttachCamera();
    }
    if (!sPlayerOnRail)
        s->active = FALSE;
    else if (!restored)
    {
        // the camera was set up on the player's tile: centre it on the rail position
        s32 mx, mz;
        WorldToMapPx(Player()->w.pos, &mx, &mz);
        MoveFieldCameraByPixels(mx - (gSaveBlock1Ptr->pos.x * 16 + 8), mz - (gSaveBlock1Ptr->pos.y * 16 + 8));
    }
    SyncNpcs();
}

// ---- every frame ----------------------------------------------------------------------------

void BwRail_Frame(void)
{
    u32 i;
    if (sCameraSettle)
        sCameraSettle--;
    if (!sRail || sRailMap != CurrentMapKey())
        return;
    sSavedCamX = gFieldCamera.x;
    sSavedCamY = gFieldCamera.y;
    SyncNpcs();
    if (!sTickPhase)
    {
        // one field tick: the step out of a door, codes, lists, move types, the slip-down
        // (once our warp's fade-in is over: the exit task gives the controls back)
        if (sStepOutPending && Player() && !ArePlayerFieldControlsLocked())
        {
            struct RailActor *p = Player();
            u32 m = RailMoveTest(p, sStepOutDir, NULL);
            sStepOutPending = FALSE;
            RAIL_LOG("[rail] step out %d: test %d", sStepOutDir, m);
            if (m == 0)
                StartWalk(p, sStepOutDir, 8, ANIM_WALK);
        }
        SlipTick();
        for (i = 0; i < RAIL_ACTORS; i++)
        {
            struct RailActor *a = &sActors[i];
            struct ObjectEvent *obj;
            if (!a->used || (i == RAIL_PLAYER && !sPlayerOnRail) || (sSlip.state && sSlip.actor == i))
                continue;
            obj = ActorObj(a);
            if (!obj || !obj->active)
                continue;
            if (a->code != CODE_NONE)
                TickCode(a);
            if (a->listLen)
                ListTick(a);
            else if (i != RAIL_PLAYER && a->code == CODE_NONE && !obj->frozen && !ArePlayerFieldControlsLocked())
                MoveTypeTick(a);
            if (i == RAIL_PLAYER && a->w.moved)
                SaveRailState();
        }
        if (Player())
            sCameraPending = TRUE;
    }
    sTickPhase ^= 1;
    // draw: every rail actor where its rail position is, turned along the rail
    for (i = 0; i < RAIL_ACTORS; i++)
    {
        struct RailActor *a = &sActors[i];
        struct ObjectEvent *obj;
        if (!a->used || (i == RAIL_PLAYER && !sPlayerOnRail))
            continue;
        obj = ActorObj(a);
        if (!obj || !obj->active || obj->spriteId >= MAX_SPRITES)
            continue;
        // our own commands turn people too (ObjectEventTurn: faceplayer...): take their facing
        if ((a->code == CODE_NONE || a->code == CODE_FACE) && !a->listLen && sOurDir[a->facing & 3] != obj->facingDirection
         && obj->facingDirection >= DIR_SOUTH && obj->facingDirection <= DIR_EAST)
            a->facing = BwDirOf(obj->facingDirection);
        if (i == RAIL_PLAYER && a->code == CODE_NONE && ArePlayerFieldControlsLocked())
            a->anim = ANIM_STAND;
        a->spriteDir = RailSpriteDir(a);
        PlaceSprite(a, obj);
        if (a->code != CODE_HELD)
            ActorAnim(a, obj);
    }
}
