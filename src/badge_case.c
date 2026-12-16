#include "global.h"
#include "badge_case.h"
#include "bg.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon_world.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "event_data.h"
#include "battle_setup.h"
#include "constants/opponents.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// Pokémon World: the Badge Case. One row per region with its badges; badges you haven't earned yet
// show as dark outlines. Two pages (Left/Right or L/R): Kanto to Unova, then Kalos, Alola's Trial Symbols,
// Galar, Paldea (Geeta's challenge) and Team MZ's badge.
//
// Badge art: Hoenn from Emerald, Kanto from FireRed, Sinnoh from the Sinnoh
// project, Johto from Pokémon Heart & Soul (see PROJECT_CREDITS.md), Unova from
// Pokémon Black's Trainer Card (a/0/4/0: cells 0-7 of file 45, graphics 27, palette 2),
// shrunk from up to 32x64 to fit 14x14 with a 1px outline. Kalos, Alola, Galar and Team MZ:
// tools/pokemon_world/badge_art/make.py.

enum
{
    BADGE_ROW_KANTO, BADGE_ROW_JOHTO, BADGE_ROW_HOENN, BADGE_ROW_SINNOH, BADGE_ROW_UNOVA,
    BADGE_ROW_KALOS, BADGE_ROW_ALOLA, BADGE_ROW_GALAR, BADGE_ROW_PALDEA, BADGE_ROW_MZ,
    BADGE_ROW_COUNT
};

#define ROWS_PER_PAGE   5
#define PAGE_COUNT      2
#define PAGE_OF(row)    ((row) / ROWS_PER_PAGE)

// (Team MZ's row is no region: its one badge is the membership)
static const u8 sRowRegions[BADGE_ROW_COUNT] =
{
    REGION_KANTO, REGION_JOHTO, REGION_HOENN, REGION_SINNOH, REGION_UNOVA, REGION_KALOS, REGION_ALOLA, REGION_GALAR,
    REGION_PALDEA, REGION_NONE
};

static const u8 *const sRowNames[BADGE_ROW_COUNT] =
{
    COMPOUND_STRING("KANTO"),
    COMPOUND_STRING("JOHTO"),
    COMPOUND_STRING("HOENN"),
    COMPOUND_STRING("SINNOH"),
    COMPOUND_STRING("UNOVA"),
    COMPOUND_STRING("KALOS"),
    COMPOUND_STRING("ALOLA"),
    COMPOUND_STRING("GALAR"),
    COMPOUND_STRING("PALDEA"),
    COMPOUND_STRING("TEAM MZ"),
};

// Each sheet is 128x16: eight 16x16 badges side by side.
static const u32 sBadgeTiles_Kanto[]  = INCGFX_U32("graphics/badge_case/kanto.png", ".4bpp");
static const u32 sBadgeTiles_Johto[]  = INCGFX_U32("graphics/badge_case/johto.png", ".4bpp");
static const u32 sBadgeTiles_Hoenn[]  = INCGFX_U32("graphics/badge_case/hoenn.png", ".4bpp");
static const u32 sBadgeTiles_Sinnoh[] = INCGFX_U32("graphics/badge_case/sinnoh.png", ".4bpp");
static const u32 sBadgeTiles_Unova[]  = INCGFX_U32("graphics/badge_case/unova.png", ".4bpp");
static const u32 sBadgeTiles_Kalos[]  = INCGFX_U32("graphics/badge_case/kalos.png", ".4bpp");
static const u32 sBadgeTiles_Alola[]  = INCGFX_U32("graphics/badge_case/alola.png", ".4bpp");
static const u32 sBadgeTiles_Galar[]  = INCGFX_U32("graphics/badge_case/galar.png", ".4bpp");
static const u32 sBadgeTiles_Paldea[] = INCGFX_U32("graphics/badge_case/paldea.png", ".4bpp");   // Geeta's challenge (the Paldea story, Part 4)
static const u32 sBadgeTiles_MZ[]     = INCGFX_U32("graphics/badge_case/mz.png", ".4bpp");
// Galar's 4th and 6th Gyms have a leader per version: galar.png has Bea's Fighting and Gordie's Rock Badges,
// galar_alt.png (same palette) Allister's Ghost and Melony's Ice in the same places
static const u32 sBadgeTiles_GalarAlt[] = INCGFX_U32("graphics/badge_case/galar_alt.png", ".4bpp");
static const u16 sBadgePal_Kanto[]  = INCGFX_U16("graphics/badge_case/kanto.png", ".gbapal");
static const u16 sBadgePal_Johto[]  = INCGFX_U16("graphics/badge_case/johto.png", ".gbapal");
static const u16 sBadgePal_Hoenn[]  = INCGFX_U16("graphics/badge_case/hoenn.png", ".gbapal");
static const u16 sBadgePal_Sinnoh[] = INCGFX_U16("graphics/badge_case/sinnoh.png", ".gbapal");
static const u16 sBadgePal_Unova[]  = INCGFX_U16("graphics/badge_case/unova.png", ".gbapal");
static const u16 sBadgePal_Kalos[]  = INCGFX_U16("graphics/badge_case/kalos.png", ".gbapal");
static const u16 sBadgePal_Alola[]  = INCGFX_U16("graphics/badge_case/alola.png", ".gbapal");
static const u16 sBadgePal_Galar[]  = INCGFX_U16("graphics/badge_case/galar.png", ".gbapal");
static const u16 sBadgePal_Paldea[] = INCGFX_U16("graphics/badge_case/paldea.png", ".gbapal");
static const u16 sBadgePal_MZ[]     = INCGFX_U16("graphics/badge_case/mz.png", ".gbapal");

static const u32 *const sBadgeTiles[BADGE_ROW_COUNT] =
{
    sBadgeTiles_Kanto, sBadgeTiles_Johto, sBadgeTiles_Hoenn, sBadgeTiles_Sinnoh, sBadgeTiles_Unova,
    sBadgeTiles_Kalos, sBadgeTiles_Alola, sBadgeTiles_Galar, sBadgeTiles_Paldea, sBadgeTiles_MZ,
};
static const u16 *const sBadgePals[BADGE_ROW_COUNT] =
{
    sBadgePal_Kanto, sBadgePal_Johto, sBadgePal_Hoenn, sBadgePal_Sinnoh, sBadgePal_Unova,
    sBadgePal_Kalos, sBadgePal_Alola, sBadgePal_Galar, sBadgePal_Paldea, sBadgePal_MZ,
};

#define TILES_PER_SHEET   32        // 16 tiles wide x 2 tiles tall
#define SHEET_SIZE        (TILES_PER_SHEET * TILE_SIZE_4BPP)
// Tile 0 stays blank: every empty spot of the tilemap is tile 0, so a badge there
// would repeat over the whole background.
#define SHEET_TILE(row)   (1 + (row) * TILES_PER_SHEET)
#define GALAR_ALT_TILE    SHEET_TILE(BADGE_ROW_COUNT)   // galar_alt.png, after the last row's sheet
#define PAL_EARNED(row)   (1 + (row))
#define PAL_MISSING       (1 + BADGE_ROW_COUNT)   // one flat color for every badge not yet earned
#define PAL_TEXT          15

// Layout, in 8x8 tiles.
#define BADGE_X           6         // first badge column
#define BADGE_STEP_X      3         // 16px badge + 8px gap
#define ROW_Y(row)        (4 + ((row) % ROWS_PER_PAGE) * 3)   // five rows a page: 4, 7, 10, 13, 16

#define BG_COLOR          RGB(4, 6, 12)
#define MISSING_COLOR     RGB(9, 11, 17)

enum { WIN_TEXT };

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 0, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_TEXT] = { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 20, .paletteNum = PAL_TEXT, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

static EWRAM_DATA MainCallback sExitCallback = NULL;
static EWRAM_DATA u16 *sTilemap = NULL;
static EWRAM_DATA u8 sPage = 0;

static void MainCB2(void);
static void VBlankCB(void);
static void Task_WaitFadeIn(u8 taskId);
static void Task_WaitForInput(u8 taskId);
static void Task_WaitFadeOut(u8 taskId);

void ShowBadgeCase(MainCallback exitCallback)
{
    sExitCallback = exitCallback;
    sPage = 0;
    SetMainCallback2(CB2_ShowBadgeCase);
}

static u32 RowBadges(u32 row)
{
    return row == BADGE_ROW_MZ ? 1 : PW_BadgesInRegion(sRowRegions[row]);
}

static bool32 RowHasBadge(u32 row, u32 badge)
{
    return row == BADGE_ROW_MZ ? FlagGet(FLAG_KALOS_JOINED) : PW_HasBadge(sRowRegions[row], badge);
}

// Galar's Stow-on-Side and Circhester: Shield's badge when that leader (Allister, Melony) is the one you beat
static bool32 GalarAltBadge(u32 row, u32 badge)
{
    if (row != BADGE_ROW_GALAR)
        return FALSE;
    if (badge == 3)
        return HasTrainerBeenFought(TRAINER_SWSH_417) && !HasTrainerBeenFought(TRAINER_SWSH_27);   // Allister, Bea
    if (badge == 5)
        return HasTrainerBeenFought(TRAINER_SWSH_420) && !HasTrainerBeenFought(TRAINER_SWSH_49);   // Melony, Gordie
    return FALSE;
}

static void LoadBadgeGraphics(void)
{
    u32 row, i;
    u16 missing[16];

    for (row = 0; row < BADGE_ROW_COUNT; row++)
    {
        LoadBgTiles(1, sBadgeTiles[row], SHEET_SIZE, SHEET_TILE(row));
        LoadPalette(sBadgePals[row], BG_PLTT_ID(PAL_EARNED(row)), PLTT_SIZE_4BPP);
    }
    LoadBgTiles(1, sBadgeTiles_GalarAlt, SHEET_SIZE, GALAR_ALT_TILE);
    // Badges not yet earned: the same shape in one flat color.
    missing[0] = 0;
    for (i = 1; i < 16; i++)
        missing[i] = MISSING_COLOR;
    LoadPalette(missing, BG_PLTT_ID(PAL_MISSING), PLTT_SIZE_4BPP);
}

static void DrawBadges(void)
{
    u32 row, badge;

    memset(sTilemap, 0, BG_SCREEN_SIZE);
    for (row = 0; row < BADGE_ROW_COUNT; row++)
    {
        if (PAGE_OF(row) != sPage)
            continue;
        for (badge = 0; badge < RowBadges(row); badge++)
        {
            u32 x = BADGE_X + badge * BADGE_STEP_X;
            u32 y = ROW_Y(row);
            u32 firstTile = (GalarAltBadge(row, badge) ? GALAR_ALT_TILE : SHEET_TILE(row)) + badge * 2;
            u32 pal = RowHasBadge(row, badge) ? PAL_EARNED(row) : PAL_MISSING;

            sTilemap[y * 32 + x]           = (firstTile)      | (pal << 12);
            sTilemap[y * 32 + x + 1]       = (firstTile + 1)  | (pal << 12);
            sTilemap[(y + 1) * 32 + x]     = (firstTile + 16) | (pal << 12);
            sTilemap[(y + 1) * 32 + x + 1] = (firstTile + 17) | (pal << 12);
        }
    }
    CopyBgTilemapBufferToVram(1);
}

static void DrawText(void)
{
    static const u8 sColor[3] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY};
    u32 row;
    u8 *end;

    FillWindowPixelBuffer(WIN_TEXT, PIXEL_FILL(0));
    AddTextPrinterParameterized4(WIN_TEXT, FONT_NORMAL, 8, 4, 0, 0, sColor, TEXT_SKIP_DRAW, COMPOUND_STRING("BADGE CASE"));
    // the page, and which way the other one is
    end = StringCopy(gStringVar1, sPage > 0 ? COMPOUND_STRING("{LEFT_ARROW} ") : COMPOUND_STRING("  "));
    end = ConvertIntToDecimalStringN(end, sPage + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
    end = StringCopy(end, COMPOUND_STRING("/"));
    end = ConvertIntToDecimalStringN(end, PAGE_COUNT, STR_CONV_MODE_LEFT_ALIGN, 1);
    if (sPage + 1 < PAGE_COUNT)
        StringCopy(end, COMPOUND_STRING(" {RIGHT_ARROW}"));
    AddTextPrinterParameterized4(WIN_TEXT, FONT_NORMAL, 184, 4, 0, 0, sColor, TEXT_SKIP_DRAW, gStringVar1);
    for (row = 0; row < BADGE_ROW_COUNT; row++)
    {
        u32 y = ROW_Y(row) * 8 - 3, i, count = 0;

        if (PAGE_OF(row) != sPage)
            continue;
        for (i = 0; i < RowBadges(row); i++)
            count += RowHasBadge(row, i);
        AddTextPrinterParameterized4(WIN_TEXT, FONT_NORMAL, 4, y, 0, 0, sColor, TEXT_SKIP_DRAW, sRowNames[row]);
        end = ConvertIntToDecimalStringN(gStringVar1, count, STR_CONV_MODE_LEFT_ALIGN, 1);
        end = StringCopy(end, COMPOUND_STRING("/"));
        ConvertIntToDecimalStringN(end, RowBadges(row), STR_CONV_MODE_LEFT_ALIGN, 1);
        AddTextPrinterParameterized4(WIN_TEXT, FONT_SMALL, 4, y + 11, 0, 0, sColor, TEXT_SKIP_DRAW, gStringVar1);
    }
    PutWindowTilemap(WIN_TEXT);
    CopyWindowToVram(WIN_TEXT, COPYWIN_FULL);
}

void CB2_ShowBadgeCase(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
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
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetBgTilemapBuffer(1, sTilemap);
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();

    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(PAL_TEXT), PLTT_SIZE_4BPP);
    {
        u16 backdrop = BG_COLOR;
        LoadPalette(&backdrop, BG_PLTT_ID(0), PLTT_SIZEOF(1));
    }
    LoadBadgeGraphics();
    DrawBadges();
    DrawText();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ShowBg(0);
    ShowBg(1);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB);
    SetMainCallback2(MainCB2);
    CreateTask(Task_WaitFadeIn, 0);
}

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

static void Task_WaitFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = Task_WaitForInput;
}

static void Task_WaitForInput(u8 taskId)
{
    if ((JOY_NEW(DPAD_RIGHT | R_BUTTON) && sPage + 1 < PAGE_COUNT) || (JOY_NEW(DPAD_LEFT | L_BUTTON) && sPage > 0))
    {
        PlaySE(SE_SELECT);
        sPage += JOY_NEW(DPAD_RIGHT | R_BUTTON) ? 1 : -1;
        DrawBadges();
        DrawText();
        return;
    }
    if (JOY_NEW(A_BUTTON | B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].func = Task_WaitFadeOut;
    }
}

static void Task_WaitFadeOut(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        Free(sTilemap);
        sTilemap = NULL;
        FreeAllWindowBuffers();
        DestroyTask(taskId);
        SetMainCallback2(sExitCallback != NULL ? sExitCallback : CB2_ReturnToFieldFadeFromBlack);
    }
}
