// Pokémon World: Black's and Black 2's battle entrances: what the screen does between Unova's field and a
// battle. The page plays them (PW3D.drawEntrance, platform/web/unova3d.js) from what
// tools/pokemon_world/bw/enceff.py converts; here one is picked as the games pick theirs (Black: wild
// battles and trainers' classes in overlay 21; Black 2: its class table), its frames are counted and its
// sounds are played. On any other map, or where there is no page, the usual transitions stay.
// Not done: the cut-ins' particles, and the sounds only Black 2's Iris, Ghetsis, N and Benga have.

#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_transition.h"
#include "bw_script.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "malloc.h"
#include "metatile_behavior.h"
#include "palette.h"
#include "platform/web3d.h"
#include "pokemon_world.h"
#include "pw_unova_entrance.h"
#include "pw_worlds.h"
#include "string_util.h"
#include "task.h"
#include "trainer_util.h"
#include "constants/map_types.h"
#include "constants/opponents.h"
#include "constants/rgb.h"
#include "constants/vars.h"

#ifdef PLATFORM_WEB

#include "data/bw_entrances.h"   // sBwEntrances, sB2Entrances: {trainer, effect} (enceff.py)

enum { SHEET = 1, TILES, RIPPLE, CUTIN };                  // word 36's kinds
enum { YASEI1, YASEI2, TRNOR, TRMIZU, SYMBOL, ZOROARK };   // the page's SHEETS

struct Entrance
{
    u8 kind, id;      // a sheet's, the tiles' / ripple's effect, or the cut-in's setup
    bool8 white;      // fades to white (black otherwise)
    u8 face;          // Black's portrait + 1 (Black 2's come with the setup)
};

// The effects the two games share, by Black's numbers (Black 2's symbol, legends and Zoroark are one further)
static const struct Entrance sShared[] =
{
    [0] = {SHEET, YASEI1, TRUE}, [1] = {SHEET, YASEI2, TRUE}, [2] = {RIPPLE, 2, TRUE},
    [3] = {CUTIN, 21, FALSE}, [4] = {CUTIN, 22, TRUE},                       // caves, sand
    [5] = {SHEET, TRNOR, TRUE}, [6] = {SHEET, TRMIZU, TRUE}, [7] = {TILES, 7, FALSE}, [8] = {TILES, 8, TRUE},
    [31] = {SHEET, SYMBOL, TRUE}, [32] = {CUTIN, 25, TRUE}, [33] = {CUTIN, 23, TRUE}, [34] = {CUTIN, 24, TRUE},
    [35] = {SHEET, ZOROARK, TRUE},
};
// Black 2's setups for effects 10-31 (overlay 147): Hugh, the Leaders, the Elite Four, Iris, Colress, N,
// Team Plasma, Ghetsis, two more, Benga, Colress
static const u8 sB2Setups[22] = {13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 28, 66, 27, 29, 67, 68, 106, 116};

static const u16 sSoundsVs[][2] = {{1402, 10}, {2015, 38}, {1927, 91}};
static const u16 sSoundsLeague[][2] = {{1522, 1}, {1998, 22}, {2015, 46}, {1895, 117}};
static const u16 sSoundsPlasma[][2] = {{1998, 9}, {1998, 15}, {1930, 30}, {1522, 49}};
static const u16 sSoundsBoss[][2] = {{2006, 1}, {1941, 38}};
static const u16 sSoundsKami[][2] = {{1998, 2}, {1943, 12}, {1976, 21}};
static const u16 sSoundsSan[][2] = {{1423, 10}, {1423, 27}, {1423, 41}, {1449, 52}, {1941, 75}};
static const u16 sSoundsSmr[][2] = {{1975, 16}, {1976, 32}};
static const u16 sSoundsZoroark[][2] = {{0x7F3, 1}};

static EWRAM_DATA struct Entrance sEntrance = {0};
static EWRAM_DATA const u16 (*sSounds)[2] = NULL;
static EWRAM_DATA u8 sSoundCount = 0;

#define SOUNDS(list) (sSounds = list, sSoundCount = ARRAY_COUNT(list))

static void PickSounds(u32 effect, bool32 b2)
{
    sSounds = NULL;
    sSoundCount = 0;
    if (effect == 32) SOUNDS(sSoundsSmr);
    else if (effect == 33) SOUNDS(sSoundsKami);
    else if (effect == 34) SOUNDS(sSoundsSan);
    else if (effect == 35) SOUNDS(sSoundsZoroark);
    else if (effect < 10 || effect > 31 || (effect == 31 && !b2)) return;
    else if (effect == (b2 ? 26 : 30)) SOUNDS(sSoundsPlasma);
    else if (b2 ? (effect == 24 || effect == 25 || effect == 27) : effect >= 28) SOUNDS(sSoundsBoss);
    else if (b2 ? (effect >= 19 && effect <= 23) : effect >= 23) SOUNDS(sSoundsLeague);
    else SOUNDS(sSoundsVs);
}

static u32 TrainerEffect(u32 trainer, bool32 b2)
{
    const u16 (*list)[2] = b2 ? sB2Entrances : sBwEntrances;
    u32 i, n = b2 ? ARRAY_COUNT(sB2Entrances) : ARRAY_COUNT(sBwEntrances), start = b2 ? UNOVA2_TRAINERS_START : UNOVA_TRAINERS_START;

    for (i = 0; i < n; i++)
        if (trainer == start + list[i][0])
            return list[i][1];
    return 0xFF;
}

static u32 WildEffect(u32 tile)
{
    switch (GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES))
    {
    case SPECIES_ZOROARK:
        return 35;
    case SPECIES_COBALION: case SPECIES_TERRAKION: case SPECIES_VIRIZION: case SPECIES_KELDEO:
        return 34;
    case SPECIES_TORNADUS: case SPECIES_THUNDURUS: case SPECIES_LANDORUS:
        return 33;
    case SPECIES_RESHIRAM: case SPECIES_ZEKROM: case SPECIES_KYUREM:
        return 32;
    case SPECIES_VICTINI: case SPECIES_VOLCARONA:
        return 31;
    }
    if (gBattleTypeFlags & BATTLE_TYPE_LEGENDARY)
        return 31;
    if (MetatileBehavior_IsSurfableWaterOrUnderwater(tile))
        return 2;
    if (MetatileBehavior_IsLongGrass(tile))     // the dark grass
        return 1;
    if (MetatileBehavior_IsTallGrass(tile))
        return 0;
    if (MetatileBehavior_IsSandOrDeepSand(tile))
        return 4;
    return gMapHeader.mapType == MAP_TYPE_UNDERGROUND || gMapHeader.mapType == MAP_TYPE_INDOOR ? 3 : 0;
}

// The battle about to start on this map: TRUE if one of Unova's entrances shows it
bool32 PwUnovaEntrance_Pick(void)
{
    s16 x, y;
    u32 tile, effect;
    bool32 b2;

    if (!Web3D_CanPlayEntrance())
        return FALSE;
    b2 = Web3D_InLaterUnova();
    PlayerGetDestCoords(&x, &y);
    tile = MapGridGetMetatileBehaviorAt(x, y);
    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
    {
        effect = TrainerEffect(TRAINER_BATTLE_PARAM.opponentA, b2);
        if (effect == 0xFF)
        {
            if (MetatileBehavior_IsSurfableWaterOrUnderwater(tile))
                effect = 6;
            else if (MetatileBehavior_IsSandOrDeepSand(tile))
                effect = 8;
            else
                effect = gMapHeader.mapType == MAP_TYPE_INDOOR || gMapHeader.mapType == MAP_TYPE_UNDERGROUND ? 7 : 5;
        }
    }
    else
    {
        effect = WildEffect(tile);
    }
    PickSounds(effect, b2);
    if (b2 && effect >= 10 && effect < 10 + ARRAY_COUNT(sB2Setups))
    {
        sEntrance = (struct Entrance){CUTIN, sB2Setups[effect - 10], FALSE, 0};
        if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))      // 31: a legend's own
            sEntrance = sShared[31];
    }
    else if (effect >= 10 && effect <= 30)
    {
        u32 row = effect - 10;                              // overlay 74's
        sEntrance = (struct Entrance){CUTIN, row < 13 ? 13 : row < 18 ? 14 : row < 20 ? 16 : 15, FALSE, row < 20 ? row + 3 : 0};
    }
    else
    {
        sEntrance = sShared[effect];
        if (b2 && sEntrance.kind == CUTIN)                  // the same scenes, further on in Black 2's list
            sEntrance.id = sEntrance.id == 21 ? 34 : sEntrance.id == 22 ? 35 : sEntrance.id == 23 ? 36 : sEntrance.id == 24 ? 37 : 38;
    }
    return TRUE;
}

// The VS scenes show the player: Black's and Black 2's heroes have portraits, anyone else their battle picture
#define IRIS_SETUP 26   // Champion Iris's scene shows the whole player, in two pictures (upper, lower)

static u32 Hero(void)
{
    u32 pic = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender), size = IsTrainerFrontPicBig(pic) ? 12 : 8, x, y;
    u8 *image, *tiles;
    static const u16 sPics[] = {TRAINER_PIC_PW_HILBERT, TRAINER_PIC_PW_HILDA, TRAINER_PIC_PW_NATE, TRAINER_PIC_PW_ROSA};

    for (x = 0; x < ARRAY_COUNT(sPics); x++)
        if (pic == sPics[x] && !(sEntrance.kind == CUTIN && sEntrance.id == IRIS_SETUP && x < 2))   // (Black's two have no lower half)
            return x + 1;
    image = AllocZeroed(size * size * 32 + 0x400);
    tiles = AllocZeroed(16 * 16 * 32);
    if (image && tiles && sEntrance.kind == CUTIN && sEntrance.id == IRIS_SETUP)
    {
        // as tall as Iris: a 64 x 64 picture twice its size, standing at row 200 of the two
        u32 k = size == 8 ? 2 : 1, half, px = size * 8 * k, top = 200 - px, left = 64 - px / 2;

        DecompressDataWithHeaderWram(GetTrainerFrontPicData(pic), image);
        for (half = 0; half < 2; half++)
        {
            memset(tiles, 0, 16 * 16 * 32);
            for (y = 0; y < 128; y++)
                for (x = 0; x < 128; x++)
                {
                    u32 sx = x - left, sy = y + half * 128 - top, c;    // (below 0: far too big)
                    if (sx >= px || sy >= px)
                        continue;
                    sx /= k, sy /= k;
                    c = image[(sy / 8 * size + sx / 8) * 32 + sy % 8 * 4 + sx % 8 / 2];
                    c = sx & 1 ? c >> 4 : c & 15;
                    tiles[(y / 8 * 16 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2] |= x & 1 ? c << 4 : c;
                }
            Web3D_GimmickTexture(half ? "ee_hero2" : "ee_hero", 128, 128, tiles, GetTrainerFrontPicPalette(pic), TRUE);
        }
    }
    else if (image && tiles)
    {
        DecompressDataWithHeaderWram(GetTrainerFrontPicData(pic), image);
        for (y = 0; y < 8; y++)             // the portraits are 128 x 128, their upper half shown
            for (x = 0; x < size; x++)
                memcpy(&tiles[(y * 16 + 8 - size / 2 + x) * 32], &image[(y * size + x) * 32], 32);
        Web3D_GimmickTexture("ee_hero", 128, 128, tiles, GetTrainerFrontPicPalette(pic), TRUE);
    }
    TRY_FREE_AND_SET_NULL(tiles);
    TRY_FREE_AND_SET_NULL(image);
    return 0;
}

#define tWaited data[1]
#define tFrame  data[2]
#define tSound  data[3]

void Task_PwUnovaEntrance(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    u32 state, tick;

    if (task->data[0] == 0)
    {
        u32 hero = 0;
        if (sEntrance.kind == CUTIN && (gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        {
            hero = Hero();
            PW_WorldsStadiumName("ee_name_up", GetTrainerNameFromId(TRAINER_BATTLE_PARAM.opponentA), 40, FALSE);
            PW_WorldsStadiumName("ee_name_down", gSaveBlock2Ptr->playerName, 40, FALSE);
        }
        Web3D_PlayEntrance(sEntrance.kind | sEntrance.id << 8 | sEntrance.white << 16, sEntrance.face | hero << 8);
        task->data[0] = 1;
        return;
    }
    state = Web3D_StepEntrance(task->tFrame);
    if (state == 0 && ++task->tWaited < 240)
        return;                             // its files are on their way
    if (state == 1 && task->tFrame < 1200)
    {
        task->tFrame++;
        tick = task->tFrame < 64 ? 0 : (task->tFrame - 64) / 2;
        while (task->tSound < sSoundCount && tick >= sSounds[task->tSound][1])
            BwPlayEngineSE(sSounds[task->tSound++][0]);
        return;
    }
    // over (or it can't be shown): the game's own picture ends in the same colour
    CpuFill16(sEntrance.white && state == 2 ? RGB_WHITE : RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);
    CpuFill16(sEntrance.white && state == 2 ? RGB_WHITE : RGB_BLACK, gPlttBufferUnfaded, PLTT_SIZE);
    Web3D_EndEntrance(state == 2);
    DestroyTask(taskId);
}

#else

bool32 PwUnovaEntrance_Pick(void)
{
    return FALSE;
}

void Task_PwUnovaEntrance(u8 taskId)
{
    DestroyTask(taskId);
}

#endif
