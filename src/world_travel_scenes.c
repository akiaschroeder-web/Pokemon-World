// Pokémon World: World Travel's ride scenes (src/world_travel.c). Built like the Seagallop's (src/seagallop.c):
//  the flight: Skyla's plane, side on, through the sky (far clouds slow, near clouds fast, in front of it);
//  the tunnel: the Undersea Line's train through its glass tube under the sea.
// Art: graphics/world_travel (made by tools/pokemon_world/world_travel_art.py).
#include "global.h"
#include "bg.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "overworld.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "trainer_pokemon_sprites.h"
#include "trig.h"
#include "window.h"
#include "world_travel.h"
#include "constants/rgb.h"
#include "constants/songs.h"

enum
{
    SCENE_FLIGHT,
    SCENE_TUNNEL,
};

#define TAG_RIDE_PLANE  0x5A60
#define TAG_RIDE_TRAIN  0x5A61

#define SCENE_FRAMES    230     // then the fade out

static EWRAM_DATA u8 sScene = 0;
static EWRAM_DATA u8 sStop = 0;
static EWRAM_DATA void *sTilemaps[3] = {NULL};

static const u32 sSkyTiles[] = INCGFX_U32("graphics/world_travel/sky.png", ".4bpp");
static const u16 sSkyPal[] = INCGFX_U16("graphics/world_travel/sky.png", ".gbapal");
static const u16 sSkyMap[] = INCBIN_U16("graphics/world_travel/sky.bin");
static const u32 sCloudsFarTiles[] = INCGFX_U32("graphics/world_travel/clouds_far.png", ".4bpp");
static const u16 sCloudsFarPal[] = INCGFX_U16("graphics/world_travel/clouds_far.png", ".gbapal");
static const u16 sCloudsFarMap[] = INCBIN_U16("graphics/world_travel/clouds_far.bin");
static const u32 sCloudsNearTiles[] = INCGFX_U32("graphics/world_travel/clouds_near.png", ".4bpp");
static const u16 sCloudsNearPal[] = INCGFX_U16("graphics/world_travel/clouds_near.png", ".gbapal");
static const u16 sCloudsNearMap[] = INCBIN_U16("graphics/world_travel/clouds_near.bin");
static const u32 sSeaTiles[] = INCGFX_U32("graphics/world_travel/sea.png", ".4bpp");
static const u16 sSeaPal[] = INCGFX_U16("graphics/world_travel/sea.png", ".gbapal");
static const u16 sSeaMap[] = INCBIN_U16("graphics/world_travel/sea.bin");
static const u32 sTubeTiles[] = INCGFX_U32("graphics/world_travel/tube.png", ".4bpp");
static const u16 sTubePal[] = INCGFX_U16("graphics/world_travel/tube.png", ".gbapal");
static const u16 sTubeMap[] = INCBIN_U16("graphics/world_travel/tube.bin");
static const u32 sPlaneGfx[] = INCGFX_U32("graphics/world_travel/plane.png", ".4bpp");
static const u16 sPlanePal[] = INCGFX_U16("graphics/world_travel/plane.png", ".gbapal");
static const u32 sTrainGfx[] = INCGFX_U32("graphics/world_travel/train.png", ".4bpp");
static const u16 sTrainPal[] = INCGFX_U16("graphics/world_travel/train.png", ".gbapal");

// BG1: near clouds, BG2: far clouds / the tube, BG3: the sky / the sea
static const struct BgTemplate sBgTemplates[] =
{
    {.bg = 1, .charBaseIndex = 0, .mapBaseIndex = 29, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0},
    {.bg = 2, .charBaseIndex = 1, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 2, .baseTile = 0},
    {.bg = 3, .charBaseIndex = 2, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 3, .baseTile = 0},
};

static const struct SpriteSheet sPlaneSheet = {sPlaneGfx, 64 * 32 / 2, TAG_RIDE_PLANE};
static const struct SpritePalette sPlaneSpritePal = {sPlanePal, TAG_RIDE_PLANE};
static const struct SpriteSheet sTrainSheet = {sTrainGfx, 64 * 64 / 2, TAG_RIDE_TRAIN};
static const struct SpritePalette sTrainSpritePal = {sTrainPal, TAG_RIDE_TRAIN};

static const struct OamData sOam_64x32 =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 2,      // the flight: behind the near clouds (BG1)
};

static const struct OamData sOam_64x32_Front =
{
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 1,      // the train: in front of the tube (BG2)
};

static const union AnimCmd sAnim_Nose[] = {ANIMCMD_FRAME(0, 1), ANIMCMD_END};
static const union AnimCmd sAnim_Car[] = {ANIMCMD_FRAME(32, 1), ANIMCMD_END};
static const union AnimCmd *const sAnims_Train[] = {sAnim_Nose, sAnim_Car};

static void SpriteCB_Plane(struct Sprite *sprite);
static void SpriteCB_Train(struct Sprite *sprite);

static const struct SpriteTemplate sPlaneTemplate =
{
    .tileTag = TAG_RIDE_PLANE,
    .paletteTag = TAG_RIDE_PLANE,
    .oam = &sOam_64x32,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Plane,
};

static const struct SpriteTemplate sTrainTemplate =
{
    .tileTag = TAG_RIDE_TRAIN,
    .paletteTag = TAG_RIDE_TRAIN,
    .oam = &sOam_64x32_Front,
    .anims = sAnims_Train,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Train,
};

static void CB2_SetUpRide(void);
static void VBlankCB_Ride(void);
static void CB2_Ride(void);
static void Task_Ride(u8 taskId);
static void Task_RideFadeOut(u8 taskId);

static void StartRide(u32 scene, u32 stop)
{
    sScene = scene;
    sStop = stop;
    SetVBlankCallback(NULL);
    gMain.state = 0;
    SetMainCallback2(CB2_SetUpRide);
}

void WorldTravel_StartTunnelScene(u32 stop)
{
    StartRide(SCENE_TUNNEL, stop);
}

void WorldTravel_StartFlightScene(u32 stop)
{
    StartRide(SCENE_FLIGHT, stop);
}

static void ResetGpu(void)
{
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
}

static void LoadLayer(u32 bg, const u32 *tiles, u32 tilesSize, const u16 *map, const u16 *pal, u32 palSlot)
{
    LoadBgTiles(bg, tiles, tilesSize, 0);
    CopyToBgTilemapBufferRect(bg, map, 0, 0, 32, 32);
    LoadPalette(pal, BG_PLTT_ID(palSlot), PLTT_SIZE_4BPP);
    CopyBgTilemapBufferToVram(bg);
    ShowBg(bg);
}

static void CB2_SetUpRide(void)
{
    u32 i;

    switch (gMain.state)
    {
    case 0:
        ResetGpu();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        ResetAllPicSprites();
        ResetPaletteFade();
        FreeAllSpritePalettes();
        gMain.state++;
        break;
    case 1:
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        for (i = 0; i < 3; i++)
        {
            sTilemaps[i] = AllocZeroed(BG_SCREEN_SIZE);
            SetBgTilemapBuffer(i + 1, sTilemaps[i]);
            ChangeBgX(i + 1, 0, BG_COORD_SET);
            ChangeBgY(i + 1, 0, BG_COORD_SET);
        }
        gMain.state++;
        break;
    case 2:
        if (sScene == SCENE_FLIGHT)
        {
            LoadLayer(3, sSkyTiles, sizeof(sSkyTiles), sSkyMap, sSkyPal, 0);
            LoadLayer(2, sCloudsFarTiles, sizeof(sCloudsFarTiles), sCloudsFarMap, sCloudsFarPal, 1);
            LoadLayer(1, sCloudsNearTiles, sizeof(sCloudsNearTiles), sCloudsNearMap, sCloudsNearPal, 2);
        }
        else
        {
            LoadLayer(3, sSeaTiles, sizeof(sSeaTiles), sSeaMap, sSeaPal, 0);
            LoadLayer(2, sTubeTiles, sizeof(sTubeTiles), sTubeMap, sTubePal, 1);
        }
        gMain.state++;
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
            gMain.state++;
        break;
    case 4:
        if (sScene == SCENE_FLIGHT)
        {
            LoadSpriteSheet(&sPlaneSheet);
            LoadSpritePalette(&sPlaneSpritePal);
            CreateSprite(&sPlaneTemplate, 120, 76, 0);
        }
        else
        {
            u8 spriteId;
            LoadSpriteSheet(&sTrainSheet);
            LoadSpritePalette(&sTrainSpritePal);
            CreateSprite(&sTrainTemplate, 168, 102, 0);                 // the nose
            spriteId = CreateSprite(&sTrainTemplate, 104, 102, 0);
            StartSpriteAnim(&gSprites[spriteId], 1);
            spriteId = CreateSprite(&sTrainTemplate, 40, 102, 0);
            StartSpriteAnim(&gSprites[spriteId], 1);
        }
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        gMain.state++;
        break;
    case 5:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON
                  | DISPCNT_BG2_ON | DISPCNT_BG3_ON | (sScene == SCENE_FLIGHT ? DISPCNT_BG1_ON : 0));
        SetVBlankCallback(VBlankCB_Ride);
        PlaySE(sScene == SCENE_FLIGHT ? SE_M_FLY : SE_TRUCK_MOVE);
        CreateTask(Task_Ride, 8);
        SetMainCallback2(CB2_Ride);
        gMain.state = 0;
        break;
    }
}

static void VBlankCB_Ride(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_Ride(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void ScrollLayers(void)
{
    if (sScene == SCENE_FLIGHT)
    {
        ChangeBgX(2, 0x100, BG_COORD_ADD);  // far clouds: 1 pixel a frame
        ChangeBgX(1, 0x400, BG_COORD_ADD);  // near clouds: 4
    }
    else
    {
        ChangeBgX(3, 0x80, BG_COORD_ADD);   // the sea: half a pixel
        ChangeBgX(2, 0x800, BG_COORD_ADD);  // the tube: 8
    }
}

#define tTimer data[0]

static void Task_Ride(u8 taskId)
{
    ScrollLayers();
    if (++gTasks[taskId].tTimer == SCENE_FRAMES)
    {
        Overworld_FadeOutMapMusic();
        WarpFadeOutScreen();
        gTasks[taskId].func = Task_RideFadeOut;
    }
}

static void Task_RideFadeOut(u8 taskId)
{
    u32 i;

    ScrollLayers();
    if (!BGMusicStopped() || gPaletteFade.active)
        return;
    DestroyTask(taskId);
    WorldTravel_SetStopWarp(sStop);
    if (sScene == SCENE_TUNNEL)
        PlaySE(SE_TRUCK_STOP);
    gFieldCallback = FieldCB_DefaultWarpExit;
    WarpIntoMap();
    SetMainCallback2(CB2_LoadMap);
    ResetInitialPlayerAvatarState();
    FreeSpriteTilesByTag(TAG_RIDE_PLANE);
    FreeSpriteTilesByTag(TAG_RIDE_TRAIN);
    FreeSpritePaletteByTag(TAG_RIDE_PLANE);
    FreeSpritePaletteByTag(TAG_RIDE_TRAIN);
    for (i = 0; i < 3; i++)
    {
        Free(sTilemaps[i]);
        sTilemaps[i] = NULL;
    }
    FreeAllWindowBuffers();
}

// the plane rides the air: a slow bob, and a little pitch up and down
static void SpriteCB_Plane(struct Sprite *sprite)
{
    sprite->data[0] += 3;
    sprite->y2 = Sin(sprite->data[0] & 0xFF, 4);
    sprite->x2 = Cos((sprite->data[0] / 2) & 0xFF, 6);
}

// the train hums along the rail: a one-pixel shudder
static void SpriteCB_Train(struct Sprite *sprite)
{
    sprite->data[0]++;
    sprite->y2 = (sprite->data[0] & 8) ? 1 : 0;
}
