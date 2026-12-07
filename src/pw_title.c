// Pokémon World: the title screen.
// The "Pokémon World" logo, the Earth turning slowly half below the bottom of the screen, and a
// field of twinkling stars, in Emerald's title sequence (src/title_screen.c): the logo appears
// alone and shines, then slides up as the Earth rises into view, then the stars, "PRESS START"
// and the copyright appear. FireRed's title music. Graphics: tools/pokemon_world/title_gfx.py.
//
//   BG0  stars        4bpp, palette 0 (entries 1-8 twinkle)
//   BG1  logo         4bpp, palettes 1-6
//   BG2  the Earth    affine 8bpp, palette entries 128-255 (pixel art, scaled up 2x and turning)
//   OBJ  "PRESS START", the copyright and the logo's shine (Emerald's own sprites)
#include "global.h"
#include "berry_fix_program.h"
#include "clear_save_data_menu.h"
#include "config/quickstart.h"
#include "decompress.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "intro.h"
#include "m4a.h"
#include "main.h"
#include "main_menu.h"
#include "palette.h"
#include "pw_title.h"
#include "quickstart.h"
#include "reset_rtc_screen.h"
#include "scanline_effect.h"
#include "sinnoh_opening.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "title_screen.h"
#include "trig.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define CLEAR_SAVE_BUTTON_COMBO   (B_BUTTON | SELECT_BUTTON | DPAD_UP)
#define RESET_RTC_BUTTON_COMBO    (B_BUTTON | SELECT_BUTTON | DPAD_LEFT)
#define BERRY_UPDATE_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON)
#define A_B_START_SELECT          (A_BUTTON | B_BUTTON | START_BUTTON | SELECT_BUTTON)

// Back to the opening after this long without a button (as the Platinum title did)
#define TITLE_TIMEOUT (60 * 45)

#include "data/pw_title_dims.h"     // LOGO_W, LOGO_H, EARTH_D

// The logo: 2 pixels from the top once in place; it starts 30 pixels lower (Emerald's logo
// slides up 32)
#define LOGO_X       ((DISPLAY_WIDTH - LOGO_W) / 2)
#define LOGO_Y       10
#define LOGO_START_Y (LOGO_Y + 30)

// The Earth: EARTH_D pixels across in its tiles, shown 2x; its centre on the bottom edge once risen
#define EARTH_SCALE    Q_8_8(1.0 / 2)       // texture pixels per screen pixel (pixel art, shown 2x)
#define EARTH_Y        DISPLAY_HEIGHT
#define EARTH_START_Y  (DISPLAY_HEIGHT + 104)
#define EARTH_TURN     28                   // angle per frame (65536 = a full turn, ~39 seconds)

#define STAR_SHADES 8
#define START_BANNER_X 128

enum {
    TAG_PRESS_START_COPYRIGHT = 1100,
    TAG_LOGO_SHINE,
};

static const u32 sLogoTiles[] = INCGFX_U32("graphics/pw_title/logo.png", ".4bpp");
static const u16 sLogoPal[] = INCGFX_U16("graphics/pw_title/logo.pal", ".gbapal");
static const u16 sLogoMap[] = INCBIN_U16("graphics/pw_title/logo.bin");
static const u32 sEarthTiles[] = INCGFX_U32("graphics/pw_title/earth.png", ".8bpp");
static const u16 sEarthPal[] = INCGFX_U16("graphics/pw_title/earth.pal", ".gbapal");
static const u16 sEarthMap[] = INCBIN_U16("graphics/pw_title/earth.bin");   // a byte per cell
static const u32 sStarTiles[] = INCGFX_U32("graphics/pw_title/stars.png", ".4bpp");
static const u16 sStarMap[] = INCBIN_U16("graphics/pw_title/stars.bin");
static const u32 sLogoShineGfx[] = INCGFX_U32("graphics/title_screen/logo_shine.png", ".4bpp.smol");

// VRAM: the Earth's tiles fill char block 0; the logo's are in 1, the stars' in 2; the maps are
// in char block 3
#define EARTH_CHAR 0
#define LOGO_CHAR  1
#define STARS_CHAR 2
#define EARTH_MAP  28   // 1 KB (32x32 bytes)
#define LOGO_MAP   29
#define STARS_MAP  30

// ------------------------------------------------------------------------------------------
// Emerald's sprites: "PRESS START" and the copyright (5 32x8 pieces each), the logo's shine

static const struct OamData sOam_Banner =
{
    .y = DISPLAY_HEIGHT,
    .shape = SPRITE_SHAPE(32x8),
    .size = SPRITE_SIZE(32x8),
    .priority = 0,
};

#define BANNER_ANIM(n) static const union AnimCmd sAnim_Banner##n[] = { ANIMCMD_FRAME(1 + 4 * n, 4), ANIMCMD_END };
BANNER_ANIM(0) BANNER_ANIM(1) BANNER_ANIM(2) BANNER_ANIM(3) BANNER_ANIM(4)
BANNER_ANIM(5) BANNER_ANIM(6) BANNER_ANIM(7) BANNER_ANIM(8) BANNER_ANIM(9)
#undef BANNER_ANIM

#define NUM_BANNER_PIECES 5

static const union AnimCmd *const sAnims_Banner[] =
{
    sAnim_Banner0, sAnim_Banner1, sAnim_Banner2, sAnim_Banner3, sAnim_Banner4,     // PRESS START
    sAnim_Banner5, sAnim_Banner6, sAnim_Banner7, sAnim_Banner8, sAnim_Banner9,     // copyright
};

static void SpriteCB_Banner(struct Sprite *sprite);

static const struct SpriteTemplate sSpriteTemplate_Banner =
{
    .tileTag = TAG_PRESS_START_COPYRIGHT,
    .paletteTag = TAG_PRESS_START_COPYRIGHT,
    .oam = &sOam_Banner,
    .anims = sAnims_Banner,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Banner,
};

static const struct CompressedSpriteSheet sSpriteSheet_Banner = {gTitleScreenPressStartGfx, 0x520, TAG_PRESS_START_COPYRIGHT};
static const struct SpritePalette sSpritePalette_Banner = {gTitleScreenPressStartPal, TAG_PRESS_START_COPYRIGHT};

static const struct OamData sOam_Shine =
{
    .y = DISPLAY_HEIGHT,
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
    .priority = 0,
};

static const union AnimCmd sAnim_Shine[] = { ANIMCMD_FRAME(0, 4), ANIMCMD_END };
static const union AnimCmd *const sAnims_Shine[] = { sAnim_Shine };

static void SpriteCB_Shine(struct Sprite *sprite);

static const struct SpriteTemplate sSpriteTemplate_Shine =
{
    .tileTag = TAG_LOGO_SHINE,
    .paletteTag = TAG_PRESS_START_COPYRIGHT,
    .oam = &sOam_Shine,
    .anims = sAnims_Shine,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Shine,
};

static const struct CompressedSpriteSheet sSpriteSheet_Shine = {sLogoShineGfx, 0x800, TAG_LOGO_SHINE};

// ------------------------------------------------------------------------------------------

#define tCounter    data[0]
#define tSkipToNext data[1]
#define tLogoY      data[2]
#define tEarthY     data[3]
#define tStarLevel  data[4]     // 0-16: the stars fading in
#define tAlphaIdx   data[5]     // gTitleScreenAlphaBlend index: the Earth fading in
#define tIdle       data[6]

static u16 sEarthAngle;

static void Task_Phase1(u8 taskId);
static void Task_Phase2(u8 taskId);
static void Task_Phase3(u8 taskId);
static void CB2_GoToMainMenu(void);
static void CB2_GoToCopyright(void);
static void CB2_GoToClearSave(void);
static void CB2_GoToResetRtc(void);
static void CB2_GoToBerryFix(void);

// "PRESS START" blinks (every 16 frames, as Emerald's); the copyright stays
#define sBlink data[0]
#define sTimer data[1]

static void SpriteCB_Banner(struct Sprite *sprite)
{
    if (sprite->sBlink)
        sprite->invisible = (++sprite->sTimer & 16) ? FALSE : TRUE;
}

static void CreateBanner(s16 x, s16 y, u8 firstAnim, bool8 blink)
{
    u32 i;

    x -= 64;
    for (i = 0; i < NUM_BANNER_PIECES; i++, x += 32)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_Banner, x, y, 0);
        StartSpriteAnim(&gSprites[spriteId], firstAnim + i);
        gSprites[spriteId].sBlink = blink;
    }
}

#undef sBlink
#undef sTimer

// The shine (Emerald's): an OBJ-window stripe sweeping across the logo, which brightens what it
// covers; as in Emerald, a SHINE_MODE_DOUBLE or SHINE_MODE_SINGLE sweep also flashes the backdrop.
// Our logo is taller than one 64x64 shine, so each sweep is two, the lower one set back along
// the stripe's slant.
enum {
    SHINE_MODE_SINGLE_NO_BG_COLOR,
    SHINE_MODE_DOUBLE,
    SHINE_MODE_SINGLE,
};

#define SHINE_SPEED 4
#define sMode    data[0]
#define sBgColor data[1]
#define sFast    data[2]

static void SpriteCB_Shine(struct Sprite *sprite)
{
    if (sprite->x >= DISPLAY_WIDTH + 64)
    {
        if (sprite->sMode != SHINE_MODE_SINGLE_NO_BG_COLOR)
            gPlttBufferFaded[0] = RGB_BLACK;
        DestroySprite(sprite);
        return;
    }
    if (sprite->sMode != SHINE_MODE_SINGLE_NO_BG_COLOR)
    {
        if (sprite->x < DISPLAY_WIDTH / 2)
        {
            if (sprite->sBgColor < 31)
                sprite->sBgColor++;
            if (sprite->sBgColor < 31)
                sprite->sBgColor++;
        }
        else
        {
            if (sprite->sBgColor != 0)
                sprite->sBgColor--;
            if (sprite->sBgColor != 0)
                sprite->sBgColor--;
        }
        // Emerald flashes green; ours flashes the sky blue of "WORLD"
        if (sprite->x >= DISPLAY_WIDTH / 2 + 3 * SHINE_SPEED && sprite->x <= DISPLAY_WIDTH / 2 + 6 * SHINE_SPEED)
            gPlttBufferFaded[0] = RGB(12, 24, 31);
        else
            gPlttBufferFaded[0] = RGB(sprite->sBgColor, sprite->sBgColor, sprite->sBgColor);
    }
    sprite->x += sprite->sFast ? SHINE_SPEED * 2 : SHINE_SPEED;
}

static void CreateShine(s16 x, u8 mode, bool8 fast, bool8 invisible)
{
    u32 i;
    s16 y = gTasks[FindTaskIdByFunc(Task_Phase1)].tLogoY + 32;

    for (i = 0; i < 2; i++)
    {
        u8 spriteId = CreateSprite(&sSpriteTemplate_Shine, x - 32 * i, y + 64 * i, 0);
        gSprites[spriteId].oam.objMode = ST_OAM_OBJ_WINDOW;
        gSprites[spriteId].sMode = (i == 0) ? mode : SHINE_MODE_SINGLE_NO_BG_COLOR;
        gSprites[spriteId].sFast = fast;
        gSprites[spriteId].invisible = invisible;
    }
}

static void StartLogoShine(u8 mode)
{
    switch (mode)
    {
    case SHINE_MODE_SINGLE_NO_BG_COLOR:
    case SHINE_MODE_SINGLE:
        CreateShine(0, mode, FALSE, FALSE);
        break;
    case SHINE_MODE_DOUBLE:
        CreateShine(0, mode, FALSE, TRUE);     // only changes the backdrop
        CreateShine(0, SHINE_MODE_SINGLE_NO_BG_COLOR, TRUE, FALSE);
        CreateShine(-80, SHINE_MODE_SINGLE_NO_BG_COLOR, TRUE, FALSE);
        break;
    }
}

#undef sMode
#undef sBgColor
#undef sFast

// ------------------------------------------------------------------------------------------

// sin of a 16-bit angle, 8.8 fixed point, interpolated between gSineTable's 256 steps
static s32 FineSin(u16 angle)
{
    s32 i = angle >> 8, frac = angle & 0xFF;
    s32 a = gSineTable[i], b = gSineTable[(i + 1) & 0xFF];
    return a + (((b - a) * frac) >> 8);
}

// The Earth turns about its centre, which sits at (DISPLAY_WIDTH / 2, centreY) on screen
static void SetEarth(s32 centreY)
{
    s32 s = (FineSin(sEarthAngle) * EARTH_SCALE) >> 8;
    s32 c = (FineSin(sEarthAngle + 0x4000) * EARTH_SCALE) >> 8;
    s32 cx = (EARTH_D / 2) << 8, cy = (EARTH_D / 2) << 8;
    s32 x = cx - (c * (DISPLAY_WIDTH / 2) - s * centreY);
    s32 y = cy - (s * (DISPLAY_WIDTH / 2) + c * centreY);

    SetGpuReg(REG_OFFSET_BG2PA, c);
    SetGpuReg(REG_OFFSET_BG2PB, -s);
    SetGpuReg(REG_OFFSET_BG2PC, s);
    SetGpuReg(REG_OFFSET_BG2PD, c);
    SetGpuReg(REG_OFFSET_BG2X_L, x);
    SetGpuReg(REG_OFFSET_BG2X_H, x >> 16);
    SetGpuReg(REG_OFFSET_BG2Y_L, y);
    SetGpuReg(REG_OFFSET_BG2Y_H, y >> 16);
}

// Each star shade brightens and dims in turn: palette 0 entries 1-8, at `level` / 16 brightness
static void TwinkleStars(u16 frame, u8 level)
{
    u32 i;

    for (i = 0; i < STAR_SHADES; i++)
    {
        s32 glow = 20 + ((Sin((frame * 2 + i * 32) & 0xFF, 11) + 11) >> 1);     // 20-31
        u16 colour;

        glow = glow * level / 16;
        colour = RGB(glow * 27 / 31, glow * 28 / 31, glow);
        gPlttBufferUnfaded[i + 1] = colour;
        if (!gPaletteFade.active)
            gPlttBufferFaded[i + 1] = colour;
    }
}

static void VBlankCB_PwTitle(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_PwTitle(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

void CB2_InitPwTitleScreen(void)
{
    u8 taskId;
    u32 i;
    u16 *map;

    switch (gMain.state)
    {
    default:
    case 0:
        SetVBlankCallback(NULL);
        SetHBlankCallback(NULL);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        DmaFill16(3, 0, (void *)VRAM, VRAM_SIZE);
        DmaFill32(3, 0, (void *)OAM, OAM_SIZE);
        // the backdrop (palette entry 0) is black space: drop the last screen's colours
        CpuFill16(RGB_BLACK, gPlttBufferUnfaded, PLTT_SIZE);
        CpuFill16(RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);
        DmaFill16(3, 0, (void *)PLTT, PLTT_SIZE);
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        FreeAllSpritePalettes();
        gMain.state = 1;
        break;
    case 1:
        CpuCopy32(sEarthTiles, (void *)BG_CHAR_ADDR(EARTH_CHAR), sizeof(sEarthTiles));
        CpuCopy16(sEarthMap, (void *)BG_SCREEN_ADDR(EARTH_MAP), 32 * 32);
        CpuCopy32(sLogoTiles, (void *)BG_CHAR_ADDR(LOGO_CHAR), sizeof(sLogoTiles));
        map = (u16 *)BG_SCREEN_ADDR(LOGO_MAP);
        for (i = 0; i < (LOGO_W / 8) * (LOGO_H / 8); i++)
            map[(i / (LOGO_W / 8)) * 32 + i % (LOGO_W / 8)] = sLogoMap[i];
        CpuCopy32(sStarTiles, (void *)BG_CHAR_ADDR(STARS_CHAR), sizeof(sStarTiles));
        CpuCopy16(sStarMap, (void *)BG_SCREEN_ADDR(STARS_MAP), 32 * 32 * 2);
        LoadPalette(sLogoPal, BG_PLTT_ID(1), 6 * PLTT_SIZE_4BPP);
        LoadPalette(sEarthPal, BG_PLTT_ID(8), 8 * PLTT_SIZE_4BPP);
        LoadCompressedSpriteSheet(&sSpriteSheet_Banner);
        LoadCompressedSpriteSheet(&sSpriteSheet_Shine);
        LoadSpritePalette(&sSpritePalette_Banner);
        gMain.state = 2;
        break;
    case 2:
        taskId = CreateTask(Task_Phase1, 0);
        gTasks[taskId].tCounter = 256;
        gTasks[taskId].tSkipToNext = FALSE;
        gTasks[taskId].tLogoY = LOGO_START_Y;
        gTasks[taskId].tEarthY = EARTH_START_Y;
        gTasks[taskId].tStarLevel = 0;
        gTasks[taskId].tAlphaIdx = ARRAY_COUNT(gTitleScreenAlphaBlend) - 1;
        sEarthAngle = 0;
        gMain.state = 3;
        break;
    case 3:
        BlendPalettes(PALETTES_ALL, 16, RGB_WHITE);
        BeginNormalPaletteFade(PALETTES_ALL, 1, 16, 0, RGB_WHITEALPHA);
        SetVBlankCallback(VBlankCB_PwTitle);
        gMain.state = 4;
        break;
    case 4:
        SetGpuReg(REG_OFFSET_BG0CNT, BGCNT_PRIORITY(3) | BGCNT_CHARBASE(STARS_CHAR) | BGCNT_SCREENBASE(STARS_MAP) | BGCNT_16COLOR | BGCNT_TXT256x256);
        SetGpuReg(REG_OFFSET_BG1CNT, BGCNT_PRIORITY(1) | BGCNT_CHARBASE(LOGO_CHAR) | BGCNT_SCREENBASE(LOGO_MAP) | BGCNT_16COLOR | BGCNT_TXT256x256);
        SetGpuReg(REG_OFFSET_BG2CNT, BGCNT_PRIORITY(2) | BGCNT_CHARBASE(EARTH_CHAR) | BGCNT_SCREENBASE(EARTH_MAP) | BGCNT_256COLOR | BGCNT_AFF256x256);
        SetGpuReg(REG_OFFSET_BG0HOFS, 0);
        SetGpuReg(REG_OFFSET_BG0VOFS, 0);
        SetGpuReg(REG_OFFSET_BG1HOFS, (u16)-LOGO_X);
        SetGpuReg(REG_OFFSET_BG1VOFS, (u16)-LOGO_START_Y);
        SetEarth(EARTH_START_Y);
        // The shine: the OBJ window brightens the logo; nothing else is touched
        SetGpuReg(REG_OFFSET_WIN0H, 0);
        SetGpuReg(REG_OFFSET_WIN0V, 0);
        SetGpuReg(REG_OFFSET_WIN1H, 0);
        SetGpuReg(REG_OFFSET_WIN1V, 0);
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG_ALL | WININ_WIN0_OBJ | WININ_WIN1_BG_ALL | WININ_WIN1_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG_ALL | WINOUT_WIN01_OBJ | WINOUT_WINOBJ_ALL);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG1 | BLDCNT_EFFECT_LIGHTEN);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 12);
        EnableInterrupts(INTR_FLAG_VBLANK);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_1 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_OBJ_ON
                                    | DISPCNT_WIN0_ON | DISPCNT_OBJWIN_ON);
        // the Platinum opening, if it played to its end, no longer carries on into the title
        gSinnohOpeningFinished = FALSE;
        m4aSongNumStart(MUS_RG_TITLE);
        gMain.state = 5;
        break;
    case 5:
        if (!UpdatePaletteFade())
        {
            StartLogoShine(SHINE_MODE_SINGLE_NO_BG_COLOR);
            SetMainCallback2(CB2_PwTitle);
        }
        break;
    }
}

// The logo shines twice more (as Emerald's)
static void Task_Phase1(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(A_B_START_SELECT) || tSkipToNext)
    {
        tSkipToNext = TRUE;
        tCounter = 0;
    }

    if (tCounter != 0)
    {
        if (tCounter == 176)
            StartLogoShine(SHINE_MODE_DOUBLE);
        else if (tCounter == 64)
            StartLogoShine(SHINE_MODE_SINGLE);
        tCounter--;
    }
    else
    {
        // The Earth fades in over the backdrop as it rises
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_1 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
        SetGpuReg(REG_OFFSET_WININ, 0);
        SetGpuReg(REG_OFFSET_WINOUT, 0);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT1_BG2 | BLDCNT_EFFECT_BLEND | BLDCNT_TGT2_BD);
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(0, 16));
        SetGpuReg(REG_OFFSET_BLDY, 0);
        gPlttBufferFaded[0] = RGB_BLACK;
        tCounter = 144;
        gTasks[taskId].func = Task_Phase2;
    }
}

// The logo slides up and the Earth rises into view (Emerald's version banner comes in here)
static void Task_Phase2(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(A_B_START_SELECT) || tSkipToNext)
    {
        tSkipToNext = TRUE;
        tCounter = 0;
    }

    sEarthAngle += EARTH_TURN;
    if (tCounter != 0)
    {
        tCounter--;
        if (!(tCounter & 1) && tLogoY > LOGO_Y)
            tLogoY--;
        // the Earth eases up: a quarter of the way left each 4 frames
        if (!(tCounter & 3))
            tEarthY -= (tEarthY - EARTH_Y + 3) / 4;
        if (tAlphaIdx > 0)
            tAlphaIdx--;
        // gTitleScreenAlphaBlend runs from the target hidden (index 63) to shown (0)
        SetGpuReg(REG_OFFSET_BLDALPHA, gTitleScreenAlphaBlend[tAlphaIdx]);
    }
    else
    {
        tLogoY = LOGO_Y;
        tEarthY = EARTH_Y;
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_1 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON
                                    | DISPCNT_BG2_ON | DISPCNT_OBJ_ON);
        CreateBanner(START_BANNER_X, 108, 0, TRUE);
        CreateBanner(START_BANNER_X, 148, NUM_BANNER_PIECES, FALSE);
        if (QUICKSTART && QUICKSTART_HUD)
            CreateQuickstartHud();
        tCounter = 0;
        tIdle = 0;
        gTasks[taskId].func = Task_Phase3;
    }
    SetGpuReg(REG_OFFSET_BG1VOFS, (u16)-tLogoY);
    SetEarth(tEarthY);
}

// The stars come out and twinkle, the Earth turns; the title's buttons
static void Task_Phase3(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    sEarthAngle += EARTH_TURN;
    SetEarth(EARTH_Y);
    tCounter++;
    if (tStarLevel < 16 && !(tCounter & 3))
        tStarLevel++;
    TwinkleStars(tCounter, tStarLevel);
    if ((gMPlayInfo_BGM.status & 0xFFFF) == 0)
        m4aSongNumStart(MUS_RG_TITLE);

    if (QUICKSTART && JOY_NEW(SELECT_BUTTON))
        Quickstart();

    if (JOY_NEW(A_BUTTON) || JOY_NEW(START_BUTTON))
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_WHITEALPHA);
        SetMainCallback2(CB2_GoToMainMenu);
    }
    else if (JOY_HELD(CLEAR_SAVE_BUTTON_COMBO) == CLEAR_SAVE_BUTTON_COMBO)
    {
        SetMainCallback2(CB2_GoToClearSave);
    }
    else if (JOY_HELD(RESET_RTC_BUTTON_COMBO) == RESET_RTC_BUTTON_COMBO && CanResetRTC() == TRUE)
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_GoToResetRtc);
    }
    else if (JOY_HELD(BERRY_UPDATE_BUTTON_COMBO) == BERRY_UPDATE_BUTTON_COMBO)
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_GoToBerryFix);
    }
    else if (++tIdle >= TITLE_TIMEOUT)
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 2, 0, 16, RGB_WHITEALPHA);
        SetMainCallback2(CB2_GoToCopyright);
    }
}

static void CB2_GoTo(MainCallback cb)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(cb);
}
static void CB2_GoToMainMenu(void) { CB2_GoTo(CB2_InitMainMenu); }
static void CB2_GoToCopyright(void) { CB2_GoTo(CB2_InitCopyrightScreenAfterTitleScreen); }
static void CB2_GoToClearSave(void) { CB2_GoTo(CB2_InitClearSaveDataScreen); }
static void CB2_GoToResetRtc(void) { CB2_GoTo(CB2_InitResetRtcScreen); }
static void CB2_GoToBerryFix(void)
{
    if (!UpdatePaletteFade())
    {
        m4aMPlayAllStop();
        SetMainCallback2(CB2_InitBerryFixProgram);
    }
}
