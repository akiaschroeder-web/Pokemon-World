// Pokémon World: the Battle Arcade's Game Board and the Battle Hall's board of types, full screen, with Platinum's own
// pictures (tools/pokemon_world/platinum_frontier_boards.py). What they mean: src/pw_sinnoh_frontier.c
#include "global.h"
#include "battle_main.h"
#include "bg.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pw_sinnoh_frontier.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/pokemon.h"
#include "constants/rgb.h"
#include "constants/songs.h"

static const u8 sPanelTiles[] = INCGFX_U8("graphics/pw_snf/arcade_panels.png", ".8bpp");
static const u16 sPanelPal[] = INCGFX_U16("graphics/pw_snf/arcade_panels.png", ".gbapal");
static const u8 sHallTiles[] = INCGFX_U8("graphics/pw_snf/hall_tiles.png", ".8bpp");
static const u16 sHallPal[] = INCGFX_U16("graphics/pw_snf/hall_tiles.png", ".gbapal");
static const u16 sHallMap[] = INCBIN_U16("graphics/pw_snf/hall_map.bin");

#define PANEL_TILES     16                      // 32x32
#define PANEL_BYTES     (PANEL_TILES * 64)
#define PAL_TEXT        15

enum { WIN_MAIN };
enum { COLOR_CLEAR, COLOR_WHITE = 1, COLOR_DARK = 2, COLOR_RED = 4 };

// (the Arcade's panels reach past the first two blocks: its text is in the last one; the Hall's text needs two)
static const struct BgTemplate sBgTemplates[2][2] =
{
    {
    { .bg = 0, .charBaseIndex = 3, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 0, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 1, .priority = 1, .baseTile = 0 },
    },
    {
    { .bg = 0, .charBaseIndex = 2, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 0, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 1, .priority = 1, .baseTile = 0 },
    },
};

static const struct WindowTemplate sArcadeWindows[] =
{
    [WIN_MAIN] = { .bg = 0, .tilemapLeft = 21, .tilemapTop = 1, .width = 9, .height = 18, .paletteNum = PAL_TEXT, .baseBlock = 8 },
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sHallWindows[] =
{
    [WIN_MAIN] = { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 20, .paletteNum = PAL_TEXT, .baseBlock = 8 },
    DUMMY_WIN_TEMPLATE,
};

static EWRAM_DATA u16 *sTilemap = NULL;
static EWRAM_DATA bool8 sIsHall = FALSE;
static EWRAM_DATA u8 sCursor = 0;
static EWRAM_DATA u16 sTimer = 0;
static EWRAM_DATA u8 sWait = 0;

static const u8 sTextColor[3] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY};
static const u8 sInkColor[3] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};

static void MainCB2(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    RunTextPrinters();
    UpdatePaletteFade();
}

static void VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void Print(u32 font, u32 x, u32 y, const u8 *color, const u8 *text)
{
    AddTextPrinterParameterized4(WIN_MAIN, font, x, y, 0, 0, color, TEXT_SKIP_DRAW, text);
}

// ---------------------------------------------------------------------------------------------
// The Arcade: sixteen panels; a light runs over them until A is pressed (or ten seconds have passed)

static void SetPanel(u32 i, bool32 lit)
{
    u32 x, y, left = 1 + (i % 4) * 5, top = (i / 4) * 5, tile = 1 + (i * 2 + lit) * PANEL_TILES;

    for (y = 0; y < 4; y++)
        for (x = 0; x < 4; x++)
            sTilemap[(top + y) * 32 + left + x] = tile + y * 4 + x;
}

static void DrawArcade(void)
{
    u32 i;

    for (i = 0; i < 16; i++)
        LoadBgTiles(1, &sPanelTiles[gPwSnfBoard.events[i] * 2 * PANEL_BYTES], PANEL_BYTES * 2, 1 + i * 2 * PANEL_TILES);
    LoadPalette(sPanelPal, 0, 64);
    for (i = 0; i < 16; i++)
        SetPanel(i, i == sCursor);
    CopyBgTilemapBufferToVram(1);
    FillWindowPixelBuffer(WIN_MAIN, PIXEL_FILL(0));
    ConvertIntToDecimalStringN(gStringVar1, gPwSnfBoard.battle, STR_CONV_MODE_LEFT_ALIGN, 2);
    StringExpandPlaceholders(gStringVar4, COMPOUND_STRING("Battle {STR_VAR_1}"));
    Print(FONT_NORMAL, 0, 4, sTextColor, gStringVar4);
    Print(FONT_SMALL, 0, 30, sTextColor, COMPOUND_STRING("Red: for your\nopponent"));
    Print(FONT_SMALL, 0, 60, sTextColor, COMPOUND_STRING("Blue: for you"));
    Print(FONT_SMALL, 0, 78, sTextColor, COMPOUND_STRING("Gray: for both"));
    Print(FONT_NORMAL, 0, 110, sTextColor, COMPOUND_STRING("{A_BUTTON} Stop"));
    PutWindowTilemap(WIN_MAIN);
    CopyWindowToVram(WIN_MAIN, COPYWIN_FULL);
}

static void Leave(u8 taskId);

static void Task_Stopped(u8 taskId)
{
    // the one it stopped on blinks
    if (++sTimer % 8 == 0)
    {
        SetPanel(sCursor, (sTimer / 8) & 1);
        CopyBgTilemapBufferToVram(1);
    }
    if (sTimer >= 64)
        Leave(taskId);
}

static void Task_Arcade(u8 taskId)
{
    if (gPaletteFade.active)
        return;
    if (JOY_NEW(A_BUTTON) || ++sTimer >= 600)
    {
        PlaySE(SE_SUCCESS);
        gPwSnfBoard.stopped = sCursor;
        sTimer = 0;
        gTasks[taskId].func = Task_Stopped;
        return;
    }
    if (++sWait >= gPwSnfBoard.speed)
    {
        sWait = 0;
        SetPanel(sCursor, FALSE);
        sCursor = (sCursor + 1) % 16;
        SetPanel(sCursor, TRUE);
        CopyBgTilemapBufferToVram(1);
        if (sTimer % 4 == 0 || gPwSnfBoard.speed >= 4)
            PlaySE(SE_BALL_TRAY_BALL);
    }
}

// ---------------------------------------------------------------------------------------------
// The Hall: eighteen types (each with its rank), "???", and the way out

#define CELL_W 60
#define CELL_H 32

static bool32 HallOpen(u32 i)
{
    if (i == SNF_HALL_QUIT)
        return TRUE;
    if (i == SNF_HALL_BRAIN)
        return gPwSnfHallBoard.brain;
    return !gPwSnfHallBoard.brain && gPwSnfHallBoard.rank[i] != 0;
}

static void Frame(u32 i, u32 color)
{
    u32 x = (i % 4) * CELL_W, y = (i / 4) * CELL_H;

    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x, y, CELL_W, 2);
    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x, y + CELL_H - 2, CELL_W, 2);
    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x, y, 2, CELL_H);
    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x + CELL_W - 2, y, 2, CELL_H);
}

static void DrawHall(void)
{
    u32 i, x, y;

    LoadBgTiles(1, sHallTiles, sizeof(sHallTiles), 0);
    LoadPalette(sHallPal, 0, 64);
    for (y = 0; y < 20; y++)
        for (x = 0; x < 30; x++)
            sTilemap[y * 32 + x] = sHallMap[y * 30 + x];
    CopyBgTilemapBufferToVram(1);
    FillWindowPixelBuffer(WIN_MAIN, PIXEL_FILL(0));
    for (i = 0; i < ARRAY_COUNT(gPwSnfHallTypes); i++)
    {
        x = (i % 4) * CELL_W;
        y = (i / 4) * CELL_H;
        Print(FONT_SMALL, x + 9, y + 14, sInkColor, gTypesInfo[gPwSnfHallTypes[i]].name);
        if (!HallOpen(i))
            continue;
        ConvertIntToDecimalStringN(gStringVar1, gPwSnfHallBoard.rank[i], STR_CONV_MODE_LEFT_ALIGN, 2);
        Print(FONT_SMALL, x + 26, y + 3, sInkColor, gStringVar1);
    }
    for (i = 0; i < SNF_HALL_QUIT; i++)
        if (!HallOpen(i))
        {
            // crossed out
            x = (i % 4) * CELL_W;
            y = (i / 4) * CELL_H;
            FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(COLOR_DARK), x + 6, y + 21, CELL_W - 14, 1);
        }
    Print(FONT_NORMAL, 2 * CELL_W + 22, 4 * CELL_H + 8, sInkColor, COMPOUND_STRING("???"));
    Print(FONT_SMALL, 3 * CELL_W + 9, 4 * CELL_H + 14, sInkColor, COMPOUND_STRING("Give up"));
    Frame(sCursor, COLOR_RED);
    PutWindowTilemap(WIN_MAIN);
    CopyWindowToVram(WIN_MAIN, COPYWIN_FULL);
}

static void Task_Hall(u8 taskId)
{
    u32 to = sCursor;

    if (gPaletteFade.active)
        return;
    if (JOY_NEW(A_BUTTON))
    {
        if (!HallOpen(sCursor))
        {
            PlaySE(SE_FAILURE);
            return;
        }
        PlaySE(SE_SELECT);
        gPwSnfHallBoard.chosen = sCursor;
        Leave(taskId);
        return;
    }
    if (JOY_REPEAT(DPAD_LEFT))
        to = to % 4 ? to - 1 : to + 3;
    else if (JOY_REPEAT(DPAD_RIGHT))
        to = to % 4 != 3 ? to + 1 : to - 3;
    else if (JOY_REPEAT(DPAD_UP))
        to = to >= 4 ? to - 4 : to + 16;
    else if (JOY_REPEAT(DPAD_DOWN))
        to = to < 16 ? to + 4 : to - 16;
    else if (JOY_NEW(B_BUTTON))
        to = SNF_HALL_QUIT;
    if (to != sCursor)
    {
        PlaySE(SE_SELECT);
        Frame(sCursor, COLOR_CLEAR);
        sCursor = to;
        Frame(sCursor, COLOR_RED);
        CopyWindowToVram(WIN_MAIN, COPYWIN_GFX);
    }
}

// ---------------------------------------------------------------------------------------------

static void Task_WaitFadeOut(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        Free(sTilemap);
        sTilemap = NULL;
        FreeAllWindowBuffers();
        DestroyTask(taskId);
        SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
    }
}

static void Leave(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_WaitFadeOut;
}

static void CB2_OpenBoard(void)
{
    static const u16 sBackdrop = RGB(4, 5, 11);

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();

    sTilemap = AllocZeroed(BG_SCREEN_SIZE);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates[sIsHall], ARRAY_COUNT(sBgTemplates[0]));
    SetBgTilemapBuffer(1, sTilemap);
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, sIsHall ? 0 : -4 * 256, BG_COORD_SET);
    InitWindows(sIsHall ? sHallWindows : sArcadeWindows);
    DeactivateAllTextPrinters();

    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(PAL_TEXT), PLTT_SIZE_4BPP);
    if (sIsHall)
        DrawHall();
    else
        DrawArcade();
    LoadPalette(&sBackdrop, 0, PLTT_SIZEOF(1));

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ShowBg(0);
    ShowBg(1);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB);
    SetMainCallback2(MainCB2);
    CreateTask(sIsHall ? Task_Hall : Task_Arcade, 0);
}

static void Open(bool32 hall)
{
    sIsHall = hall;
    sTimer = sWait = 0;
    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_OpenBoard);
}

void PW_SnfOpenArcadeBoard(void)
{
    sCursor = 0;
    Open(FALSE);
}

void PW_SnfOpenHallBoard(void)
{
    for (sCursor = 0; sCursor < SNF_HALL_QUIT && !HallOpen(sCursor); sCursor++)
        ;
    if (gPwSnfHallBoard.brain)
        sCursor = SNF_HALL_BRAIN;
    Open(TRUE);
}
