// Pokémon World: the Purify Chamber, like Pokémon XD's. See include/purify_chamber.h.
#include "global.h"
#include "bg.h"
#include "battle_main.h"
#include "decompress.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "gpu_regs.h"
#include "item.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "pokemon_storage_system.h"
#include "purify_chamber.h"
#include "scanline_effect.h"
#include "script.h"
#include "script_menu.h"
#include "shadow_pokemon.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trig.h"
#include "window.h"
#include "constants/items.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/species.h"

struct PurifyChamberSave gPurifyChamber;

STATIC_ASSERT(sizeof(struct PurifyChamberSave) <= 3968, PurifyChamberFitsInASector);

void ClearPurifyChamber(void)
{
    memset(&gPurifyChamber, 0, sizeof(gPurifyChamber));
    gPurifyChamber.magic = PURIFY_CHAMBER_MAGIC;
}

void PurifyChamber_Loaded(bool32 ok)
{
    if (!ok || gPurifyChamber.magic != PURIFY_CHAMBER_MAGIC)
        ClearPurifyChamber();
}

bool32 PlayerHasPurifyChamber(void)
{
    return CheckBagHasItem(ITEM_SNAG_ARM, 1);
}

// --- its rules

static bool32 HasMon(const struct BoxPokemon *boxMon)
{
    return GetBoxMonData((struct BoxPokemon *)boxMon, MON_DATA_SPECIES) != SPECIES_NONE;
}

static void GetBoxMonTypes(const struct BoxPokemon *boxMon, enum Type types[2])
{
    u32 species = GetBoxMonData((struct BoxPokemon *)boxMon, MON_DATA_SPECIES);

    types[0] = gSpeciesInfo[species].types[0];
    types[1] = gSpeciesInfo[species].types[1];
}

enum { MATCHUP_NOT_VERY = -1, MATCHUP_NEUTRAL = 0, MATCHUP_SUPER = 1 };

// how the first's types do against the second's, the way XD's chamber counts it: a weakness wins over a
// resistance, an immunity counts as a resistance, and Normal is "super effective" against Normal
static s32 GetMatchup(const struct BoxPokemon *attacker, const struct BoxPokemon *defender)
{
    enum Type atk[2], def[2];
    s32 best = MATCHUP_NOT_VERY;
    u32 i, j;

    GetBoxMonTypes(attacker, atk);
    GetBoxMonTypes(defender, def);
    for (i = 0; i < 2; i++)
    {
        bool32 weak = FALSE, resists = FALSE;
        s32 result;

        if (i == 1 && atk[1] == atk[0])
            break;
        for (j = 0; j < 2; j++)
        {
            uq4_12_t mod;
            if (j == 1 && def[1] == def[0])
                break;
            mod = gTypeEffectivenessTable[atk[i]][def[j]];
            if (mod > UQ_4_12(1.0) || (atk[i] == TYPE_NORMAL && def[j] == TYPE_NORMAL))
                weak = TRUE;
            else if (mod < UQ_4_12(1.0))
                resists = TRUE;
        }
        result = weak ? MATCHUP_SUPER : resists ? MATCHUP_NOT_VERY : MATCHUP_NEUTRAL;
        best = max(best, result);
    }
    return best;
}

static u32 GetRing(u32 setId, const struct BoxPokemon *ring[PURIFY_CHAMBER_RING])
{
    u32 i, n = 0;

    for (i = 0; i < PURIFY_CHAMBER_RING; i++)
    {
        if (HasMon(&gPurifyChamber.sets[setId].ring[i]))
            ring[n++] = &gPurifyChamber.sets[setId].ring[i];
    }
    return n;
}

// Maximum tempo: four in the ring, each super effective against the next clockwise (sharing types is fine,
// unlike perfect flow; no Shadow Pokémon needed in it). All nine sets at it purify XD's Shadow Lugia.
static bool32 IsSetAtMaxTempo(u32 setId)
{
    const struct BoxPokemon *ring[PURIFY_CHAMBER_RING];
    u32 i;

    if (GetRing(setId, ring) != PURIFY_CHAMBER_RING)
        return FALSE;
    for (i = 0; i < PURIFY_CHAMBER_RING; i++)
    {
        if (GetMatchup(ring[i], ring[(i + 1) % PURIFY_CHAMBER_RING]) != MATCHUP_SUPER)
            return FALSE;
    }
    return TRUE;
}

static u32 CountSetsAtMaxTempo(void)
{
    u32 i, n = 0;

    for (i = 0; i < PURIFY_CHAMBER_SETS; i++)
        n += IsSetAtMaxTempo(i);
    return n;
}

// four in the ring, no type shared, each super effective against the next
static bool32 HasPerfectFlow(u32 setId)
{
    const struct BoxPokemon *ring[PURIFY_CHAMBER_RING];
    enum Type seen[PURIFY_CHAMBER_RING * 2];
    u32 i, j, nSeen = 0;

    if (!HasMon(&gPurifyChamber.sets[setId].shadow) || GetRing(setId, ring) != PURIFY_CHAMBER_RING)
        return FALSE;
    for (i = 0; i < PURIFY_CHAMBER_RING; i++)
    {
        enum Type types[2];
        if (GetMatchup(ring[i], ring[(i + 1) % PURIFY_CHAMBER_RING]) != MATCHUP_SUPER)
            return FALSE;
        GetBoxMonTypes(ring[i], types);
        for (j = 0; j < 2; j++)
        {
            u32 k;
            if (j == 1 && types[1] == types[0])
                break;
            for (k = 0; k < nSeen; k++)
            {
                if (seen[k] == types[j])
                    return FALSE;
            }
            seen[nSeen++] = types[j];
        }
    }
    return TRUE;
}

static const u8 sRingBase[PURIFY_CHAMBER_RING + 1] = {0, 10, 27, 49, 96};
static const u8 sPerfectFlowBonus[PURIFY_CHAMBER_SETS + 1] = {0, 0, 1, 5, 10, 15, 25, 35, 50, 100};

u32 GetPurifyChamberSetPower(u32 setId)
{
    const struct BoxPokemon *ring[PURIFY_CHAMBER_RING];
    const struct BoxPokemon *shadow = &gPurifyChamber.sets[setId].shadow;
    u32 n = GetRing(setId, ring), i;
    s32 power;

    if (!HasMon(shadow) || n == 0)
        return 0;
    power = sRingBase[n];
    if (n >= 2)
    {
        s32 chain = 0;
        for (i = 0; i < n; i++)
        {
            s32 m = GetMatchup(ring[i], ring[(i + 1) % n]);
            chain += (m == MATCHUP_SUPER) ? 6 : (m == MATCHUP_NOT_VERY) ? -3 : 0;
        }
        power += (n == PURIFY_CHAMBER_RING) ? chain * 2 : chain;
    }
    // the Shadow Pokémon against the one it faces (the first clockwise from the top)
    switch (GetMatchup(shadow, ring[0]))
    {
    case MATCHUP_SUPER:
        power = (power * 4 + 2) / 3;
        break;
    case MATCHUP_NOT_VERY:
        power = (power * 2 + 2) / 3;
        break;
    }
    if (HasPerfectFlow(setId))
    {
        u32 perfect = 0;
        for (i = 0; i < PURIFY_CHAMBER_SETS; i++)
            perfect += HasPerfectFlow(i);
        power += sPerfectFlowBonus[perfect];
    }
    return max(power, 1);
}

static bool32 IsXDLugia(const struct BoxPokemon *boxMon)
{
    struct ShadowState *state = GetBoxMonShadowState((struct BoxPokemon *)boxMon);
    return state != NULL && state->preset == SHADOW_XD_LUGIA;
}

bool32 CanPurifyInChamber(u32 setId)
{
    struct BoxPokemon *shadow = &gPurifyChamber.sets[setId].shadow;
    struct ShadowState *state;

    if (!HasMon(shadow) || !IsBoxMonShadow(shadow))
        return FALSE;
    state = GetBoxMonShadowState(shadow);
    if (state == NULL)
        return FALSE;
    if (IsXDLugia(shadow))   // its gauge doesn't matter: it's purified at once with all nine at maximum tempo
        return CountSetsAtMaxTempo() == PURIFY_CHAMBER_SETS;
    return state->heart == 0;
}

void PurifyChamber_OnStep(void)
{
    u32 i;

    if (++gPurifyChamber.steps < PURIFY_CHAMBER_STEPS)
        return;
    gPurifyChamber.steps = 0;
    for (i = 0; i < PURIFY_CHAMBER_SETS; i++)
    {
        struct BoxPokemon *shadow = &gPurifyChamber.sets[i].shadow;
        struct ShadowState *state = HasMon(shadow) ? GetBoxMonShadowState(shadow) : NULL;
        u32 power = GetPurifyChamberSetPower(i);

        if (state == NULL || power == 0 || IsXDLugia(shadow))   // (Lugia: only maximum tempo everywhere)
            continue;
        state->heart = state->heart > power ? state->heart - power : 0;
    }
}

// --- the screen

#define BG_COLOR        RGB(3, 2, 7)
#define PAL_MAIN        13          // the main window's text and gauges
#define PAL_STD         15          // menus
#define FRAME_TILE      0x380

#define TAG_CURSOR      0x5A40

// the main window's palette (PAL_MAIN)
enum
{
    COL_CLEAR,
    COL_WHITE,
    COL_SHADE,
    COL_GRAY,
    COL_PURPLE,
    COL_LIGHT_PURPLE,
    COL_DIM,
    COL_FLOW,
    COL_FLOW_DIM,
    COL_RED,
};
static const u16 sMainPal[16] =
{
    [COL_CLEAR] = RGB(0, 0, 0),
    [COL_WHITE] = RGB(31, 31, 31),
    [COL_SHADE] = RGB(6, 4, 10),
    [COL_GRAY] = RGB(18, 17, 21),
    [COL_PURPLE] = RGB(18, 8, 26),
    [COL_LIGHT_PURPLE] = RGB(26, 18, 31),
    [COL_DIM] = RGB(8, 6, 12),
    [COL_FLOW] = RGB(10, 26, 31),
    [COL_FLOW_DIM] = RGB(5, 9, 13),
    [COL_RED] = RGB(31, 10, 12),
};

static const u8 sTextColors[3] = {COL_CLEAR, COL_WHITE, COL_SHADE};
static const u8 sTextColorsGray[3] = {COL_CLEAR, COL_GRAY, COL_SHADE};
static const u8 sTextColorsPurple[3] = {COL_CLEAR, COL_LIGHT_PURPLE, COL_SHADE};

enum { WIN_MAIN, WIN_COUNT };

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_MAIN] = { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 20, .paletteNum = PAL_MAIN, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

// slots: 0 the Shadow Pokémon in the middle, 1-4 the ring (top, right, bottom, left)
#define SLOT_SHADOW 0
#define SLOT_COUNT  (1 + PURIFY_CHAMBER_RING)
#define STAGE_X     68
#define STAGE_Y     86
#define RING_RADIUS 36
static const s16 sSlotPos[SLOT_COUNT][2] =
{
    {STAGE_X, STAGE_Y},
    {STAGE_X, STAGE_Y - RING_RADIUS},
    {STAGE_X + RING_RADIUS, STAGE_Y},
    {STAGE_X, STAGE_Y + RING_RADIUS},
    {STAGE_X - RING_RADIUS, STAGE_Y},
};
// moving the cursor: [slot][up, down, left, right]
static const u8 sSlotMoves[SLOT_COUNT][4] =
{
    {1, 3, 4, 2},
    {1, 0, 4, 2},
    {1, 3, 0, 2},
    {0, 3, 4, 2},
    {1, 3, 4, 0},
};

enum
{
    STATE_FADE_IN,
    STATE_INPUT,
    STATE_ACTION_MENU,
    STATE_PICK_MENU,
    STATE_MESSAGE,
    STATE_PURIFY_FLASH_OUT,
    STATE_PURIFY_FLASH_IN,
    STATE_FADE_OUT,
};

enum { ACTION_DEPOSIT, ACTION_WITHDRAW, ACTION_PURIFY, ACTION_CANCEL };

struct ChamberScreen
{
    u8 state;
    u8 set;
    u8 slot;
    u8 iconSpriteIds[SLOT_COUNT];
    u8 cursorSpriteId;
    u8 listTaskId;
    u8 listWindowId;
    u8 afterMessage;
    u8 purifySet;
    struct Pokemon centerMon;   // (for its aura)
    struct ListMenuItem items[PARTY_SIZE + 1];
    u8 itemNames[PARTY_SIZE][POKEMON_NAME_LENGTH + 1];
    u8 itemPartyIds[PARTY_SIZE];
    u8 message[160];
};

static EWRAM_DATA struct ChamberScreen *sChamber = NULL;

static void CB2_PurifyChamber(void);
static void MainCB2(void);
static void VBlankCB(void);
static void Task_Chamber(u8 taskId);
static void DrawScreen(void);
static void RefreshIcons(void);
static void TryPurifyLugia(void);

// the cursor: four corner brackets around a 32x32 slot, drawn here
static u32 sCursorTiles[16 * 8];
static const u16 sCursorPal[16] = {RGB(0, 0, 0), RGB(31, 31, 31), RGB(26, 18, 31)};
static const struct OamData sCursorOam = {.shape = SPRITE_SHAPE(32x32), .size = SPRITE_SIZE(32x32), .priority = 0};
static const struct SpriteTemplate sCursorTemplate =
{
    .tileTag = TAG_CURSOR, .paletteTag = TAG_CURSOR, .oam = &sCursorOam, .anims = gDummySpriteAnimTable,
    .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

static void SetCursorPixel(u32 x, u32 y, u32 color)
{
    u32 tile = (y / 8) * 4 + x / 8;
    u32 *row = &sCursorTiles[tile * 8 + (y % 8)];
    *row = (*row & ~(0xFu << ((x % 8) * 4))) | (color << ((x % 8) * 4));
}

static void BuildCursorTiles(void)
{
    u32 i;

    memset(sCursorTiles, 0, sizeof(sCursorTiles));
    for (i = 0; i < 7; i++)
    {
        SetCursorPixel(i, 0, 1);  SetCursorPixel(0, i, 1);
        SetCursorPixel(31 - i, 0, 1); SetCursorPixel(31, i, 1);
        SetCursorPixel(i, 31, 1); SetCursorPixel(0, 31 - i, 1);
        SetCursorPixel(31 - i, 31, 1); SetCursorPixel(31, 31 - i, 1);
        SetCursorPixel(i + 1, 1, 2);  SetCursorPixel(1, i + 1, 2);
        SetCursorPixel(30 - i, 1, 2); SetCursorPixel(30, i + 1, 2);
        SetCursorPixel(i + 1, 30, 2); SetCursorPixel(1, 30 - i, 2);
        SetCursorPixel(30 - i, 30, 2); SetCursorPixel(30, 30 - i, 2);
    }
}

static struct BoxPokemon *GetSlotMon(u32 set, u32 slot)
{
    return slot == SLOT_SHADOW ? &gPurifyChamber.sets[set].shadow : &gPurifyChamber.sets[set].ring[slot - 1];
}

// from the PC (data/scripts/pc.inc)
static void Task_FadeToChamber(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        CleanupOverworldWindowsAndTilemaps();
        SetMainCallback2(CB2_PurifyChamber);
        DestroyTask(taskId);
    }
}

void ShowPurifyChamber(void)
{
    LockPlayerFieldControls();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_FadeToChamber, 0);
}

static void Task_WaitForPaletteFade(u8 taskId)
{
    if (!gPaletteFade.active)
        DestroyTask(taskId);
}

static void ReshowPCMenu(void)
{
    LockPlayerFieldControls();
    ScriptMenu_CreatePCMultichoice();
    ScriptMenu_DisplayPCStartupPrompt();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    CreateTask(Task_WaitForPaletteFade, 10);
}

static void CB2_PurifyChamber(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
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

    sChamber = AllocZeroed(sizeof(*sChamber));
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();

    LoadPalette(sMainPal, BG_PLTT_ID(PAL_MAIN), PLTT_SIZE_4BPP);
    LoadPalette(gStandardMenuPalette, BG_PLTT_ID(PAL_STD), PLTT_SIZE_4BPP);
    LoadUserWindowBorderGfx(WIN_MAIN, FRAME_TILE, BG_PLTT_ID(14));
    {
        u16 backdrop = BG_COLOR;
        LoadPalette(&backdrop, BG_PLTT_ID(0), PLTT_SIZEOF(1));
    }

    LoadMonIconPalettes();
    BuildCursorTiles();
    {
        struct SpriteSheet sheet = {sCursorTiles, sizeof(sCursorTiles), TAG_CURSOR};
        struct SpritePalette pal = {sCursorPal, TAG_CURSOR};
        LoadSpriteSheet(&sheet);
        LoadSpritePalette(&pal);
    }
    sChamber->cursorSpriteId = CreateSprite(&sCursorTemplate, sSlotPos[0][0], sSlotPos[0][1], 0);
    {
        u32 i;
        for (i = 0; i < SLOT_COUNT; i++)
            sChamber->iconSpriteIds[i] = SPRITE_NONE;
    }
    sChamber->listTaskId = TASK_NONE;
    sChamber->listWindowId = WINDOW_NONE;
    RefreshIcons();
    DrawScreen();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ShowBg(0);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB);
    SetMainCallback2(MainCB2);
    CreateTask(Task_Chamber, 0);
}

static void MainCB2(void)
{
    RunTasks();
    AnimateSprites();
    if (sChamber != NULL)
    {
        // the Shadow Pokémon's aura, as on the summary screen
        if (HasMon(&gPurifyChamber.sets[sChamber->set].shadow))
            UpdateSummaryShadowAura(sChamber->iconSpriteIds[SLOT_SHADOW], &sChamber->centerMon);
        else
            UpdateSummaryShadowAura(SPRITE_NONE, &sChamber->centerMon);
    }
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

// --- drawing

static void RefreshIcons(void)
{
    u32 slot;

    for (slot = 0; slot < SLOT_COUNT; slot++)
    {
        struct BoxPokemon *boxMon = GetSlotMon(sChamber->set, slot);
        if (sChamber->iconSpriteIds[slot] != SPRITE_NONE)
        {
            FreeAndDestroyMonIconSprite(&gSprites[sChamber->iconSpriteIds[slot]]);
            sChamber->iconSpriteIds[slot] = SPRITE_NONE;
        }
        if (HasMon(boxMon))
        {
            sChamber->iconSpriteIds[slot] = CreateMonIcon(GetBoxMonData(boxMon, MON_DATA_SPECIES), SpriteCB_MonIcon,
                                                          sSlotPos[slot][0], sSlotPos[slot][1] - 4, 2,
                                                          GetBoxMonData(boxMon, MON_DATA_PERSONALITY));
        }
    }
    if (HasMon(&gPurifyChamber.sets[sChamber->set].shadow))
        BoxMonToMon(&gPurifyChamber.sets[sChamber->set].shadow, &sChamber->centerMon);
    else
        ZeroMonData(&sChamber->centerMon);
}

static void FillRect(s32 x, s32 y, s32 w, s32 h, u32 color)
{
    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x, y, w, h);
}

static void PrintAt(const u8 *text, u32 font, s32 x, s32 y, const u8 *colors)
{
    AddTextPrinterParameterized4(WIN_MAIN, font, x, y, 0, 0, colors, TEXT_SKIP_DRAW, text);
}

static void DrawBars(s32 x, s32 y, u32 count, u32 filled, u32 width, u32 on, u32 off)
{
    u32 i;

    for (i = 0; i < count; i++)
        FillRect(x + i * (width + 2), y, width, 5, i < filled ? on : off);
}

static void DrawScreen(void)
{
    u32 set = sChamber->set, i;
    struct BoxPokemon *shadow = &gPurifyChamber.sets[set].shadow;
    struct BoxPokemon *cursorMon = GetSlotMon(set, sChamber->slot);
    u32 power = GetPurifyChamberSetPower(set);
    u8 *end;

    FillWindowPixelBuffer(WIN_MAIN, PIXEL_FILL(COL_CLEAR));

    // title, and which sets have a Shadow Pokémon
    PrintAt(COMPOUND_STRING("PURIFY CHAMBER"), FONT_NORMAL, 8, 2, sTextColors);
    end = StringCopy(gStringVar1, COMPOUND_STRING("SET "));
    end = ConvertIntToDecimalStringN(end, set + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
    PrintAt(gStringVar1, FONT_SMALL, 136, 4, sTextColorsPurple);
    for (i = 0; i < PURIFY_CHAMBER_SETS; i++)
    {
        s32 x = 168 + i * 7;
        FillRect(x, 6, 5, 7, i == set ? COL_WHITE : COL_DIM);
        FillRect(x + 1, 7, 3, 5, HasMon(&gPurifyChamber.sets[i].shadow) ? (CanPurifyInChamber(i) ? COL_WHITE : COL_PURPLE) : COL_SHADE);
    }
    FillRect(8, 18, 224, 1, COL_PURPLE);

    // the ring: dots around it, and the flow's direction (clockwise) as brighter dots ahead of each slot
    for (i = 0; i < 64; i++)
    {
        s32 x = STAGE_X + Cos(i * 4, RING_RADIUS);
        s32 y = STAGE_Y + Sin(i * 4, RING_RADIUS);
        if (i % 2 == 0)
            FillRect(x - 1, y - 1, 2, 2, (power != 0 && (i % 16) >= 4 && (i % 16) <= 10) ? COL_FLOW : COL_DIM);
    }
    for (i = 1; i < SLOT_COUNT; i++)
    {
        if (!HasMon(GetSlotMon(set, i)))
            FillRect(sSlotPos[i][0] - 6, sSlotPos[i][1] - 6, 12, 12, COL_SHADE);
    }
    if (!HasMon(shadow))
        FillRect(STAGE_X - 8, STAGE_Y - 8, 16, 16, COL_SHADE);

    // the Shadow Pokémon's heart, and the set's flow
    if (HasMon(shadow))
    {
        struct ShadowState *state = GetBoxMonShadowState(shadow);
        u32 bars = GetShadowHeartBars(state);

        GetBoxMonData(shadow, MON_DATA_NICKNAME, gStringVar1);
        PrintAt(gStringVar1, FONT_NORMAL, 136, 22, sTextColors);
        PrintAt(COMPOUND_STRING("HEART"), FONT_SMALL, 136, 38, sTextColorsGray);
        DrawBars(170, 42, 5, bars, 10, COL_PURPLE, COL_SHADE);
    }
    else
    {
        PrintAt(COMPOUND_STRING("No Shadow Pokémon"), FONT_SMALL, 136, 24, sTextColorsGray);
    }
    PrintAt(COMPOUND_STRING("FLOW"), FONT_SMALL, 136, 52, sTextColorsGray);
    if (IsSetAtMaxTempo(set))
    {
        DrawBars(170, 56, 8, 8, 6, COL_WHITE, COL_FLOW_DIM);
        PrintAt(COMPOUND_STRING("MAX"), FONT_SMALL, 136, 60, sTextColorsPurple);
    }
    else
    {
        DrawBars(170, 56, 8, power == 0 ? 0 : min(7, (power * 8 + 191) / 192), 6, COL_FLOW, COL_FLOW_DIM);
    }
    if (power != 0)
    {
        end = StringCopy(gStringVar1, COMPOUND_STRING("-"));
        end = ConvertIntToDecimalStringN(end, power, STR_CONV_MODE_LEFT_ALIGN, 4);
        StringCopy(end, COMPOUND_STRING(" / 161 steps"));
        PrintAt(gStringVar1, FONT_SMALL, 136, 66, sTextColorsGray);
    }
    if (CanPurifyInChamber(set))
        PrintAt(COMPOUND_STRING("Ready to purify!"), FONT_NORMAL, 136, 80, sTextColorsPurple);
    else if (HasMon(shadow) && IsXDLugia(shadow))
    {
        end = StringCopy(gStringVar1, COMPOUND_STRING("Max tempo: "));
        end = ConvertIntToDecimalStringN(end, CountSetsAtMaxTempo(), STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(end, COMPOUND_STRING(" / 9 sets"));
        PrintAt(gStringVar1, FONT_SMALL, 136, 82, sTextColorsGray);
    }

    // the Pokémon under the cursor
    FillRect(136, 100, 96, 1, COL_DIM);
    if (HasMon(cursorMon))
    {
        GetBoxMonData(cursorMon, MON_DATA_NICKNAME, gStringVar1);
        PrintAt(gStringVar1, FONT_NORMAL, 136, 104, sTextColors);
        end = StringCopy(gStringVar1, COMPOUND_STRING("Lv. "));
        ConvertIntToDecimalStringN(end, GetLevelFromBoxMonExp(cursorMon), STR_CONV_MODE_LEFT_ALIGN, 3);
        PrintAt(gStringVar1, FONT_SMALL, 136, 118, sTextColorsGray);
    }
    else
    {
        PrintAt(sChamber->slot == SLOT_SHADOW ? COMPOUND_STRING("(Shadow Pokémon)") : COMPOUND_STRING("(empty)"),
                FONT_SMALL, 136, 106, sTextColorsGray);
    }

    // help
    FillRect(0, 140, 240, 20, COL_SHADE);
    PrintAt(COMPOUND_STRING("{A_BUTTON} Choose  {L_BUTTON}{R_BUTTON} Set  {B_BUTTON} Exit"), FONT_SMALL, 8, 144, sTextColors);

    PutWindowTilemap(WIN_MAIN);
    CopyWindowToVram(WIN_MAIN, COPYWIN_FULL);

    gSprites[sChamber->cursorSpriteId].x = sSlotPos[sChamber->slot][0];
    gSprites[sChamber->cursorSpriteId].y = sSlotPos[sChamber->slot][1];
}

// --- menus and messages (in a window with a frame, over the bottom of the screen)

static void ShowMessage(const u8 *text, u32 nextState)
{
    struct WindowTemplate template = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 15, .width = 28, .height = 4, .paletteNum = PAL_STD, .baseBlock = 0x260};

    StringExpandPlaceholders(sChamber->message, text);
    sChamber->listWindowId = AddWindow(&template);
    DrawStdFrameWithCustomTileAndPalette(sChamber->listWindowId, FALSE, FRAME_TILE, 14);
    FillWindowPixelBuffer(sChamber->listWindowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(sChamber->listWindowId, FONT_NORMAL, sChamber->message, 0, 1, 0, NULL);
    PutWindowTilemap(sChamber->listWindowId);
    CopyWindowToVram(sChamber->listWindowId, COPYWIN_FULL);
    sChamber->afterMessage = nextState;
    sChamber->state = STATE_MESSAGE;
}

static void CloseWindowOnTop(void)
{
    if (sChamber->listTaskId != TASK_NONE)
    {
        DestroyListMenuTask(sChamber->listTaskId, NULL, NULL);
        sChamber->listTaskId = TASK_NONE;
    }
    if (sChamber->listWindowId != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sChamber->listWindowId, FALSE);
        ClearWindowTilemap(sChamber->listWindowId);
        RemoveWindow(sChamber->listWindowId);
        sChamber->listWindowId = WINDOW_NONE;
    }
    DrawScreen();
}

static void OpenList(u32 count, u32 left, u32 width)
{
    struct WindowTemplate template = {.bg = 0, .tilemapLeft = left, .tilemapTop = 19 - count * 2, .width = width, .height = count * 2, .paletteNum = PAL_STD, .baseBlock = 0x260};
    struct ListMenuTemplate list =
    {
        .items = sChamber->items,
        .moveCursorFunc = ListMenuDefaultCursorMoveFunc,
        .itemPrintFunc = NULL,
        .totalItems = count,
        .maxShowed = count,
        .header_X = 0,
        .item_X = 8,
        .cursor_X = 0,
        .upText_Y = 1,
        .cursorPal = 2,
        .fillValue = 1,
        .cursorShadowPal = 3,
        .lettersSpacing = 1,
        .itemVerticalPadding = 0,
        .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
        .fontId = FONT_NORMAL,
        .cursorKind = CURSOR_BLACK_ARROW,
    };

    if (template.tilemapTop < 1)
        template.tilemapTop = 1;
    sChamber->listWindowId = AddWindow(&template);
    DrawStdFrameWithCustomTileAndPalette(sChamber->listWindowId, FALSE, FRAME_TILE, 14);
    list.windowId = sChamber->listWindowId;
    sChamber->listTaskId = ListMenuInit(&list, 0, 0);
    PutWindowTilemap(sChamber->listWindowId);
    CopyWindowToVram(sChamber->listWindowId, COPYWIN_FULL);
}

static void OpenActionMenu(void)
{
    struct BoxPokemon *boxMon = GetSlotMon(sChamber->set, sChamber->slot);
    u32 n = 0;

    if (HasMon(boxMon))
    {
        if (sChamber->slot == SLOT_SHADOW && CanPurifyInChamber(sChamber->set))
            sChamber->items[n++] = (struct ListMenuItem){COMPOUND_STRING("PURIFY"), ACTION_PURIFY};
        sChamber->items[n++] = (struct ListMenuItem){COMPOUND_STRING("WITHDRAW"), ACTION_WITHDRAW};
    }
    else
    {
        sChamber->items[n++] = (struct ListMenuItem){COMPOUND_STRING("DEPOSIT"), ACTION_DEPOSIT};
    }
    sChamber->items[n++] = (struct ListMenuItem){gText_Cancel2, ACTION_CANCEL};
    OpenList(n, 19, 10);
    sChamber->state = STATE_ACTION_MENU;
}

static bool32 CanDeposit(struct Pokemon *mon, bool32 shadowSlot)
{
    if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
        return FALSE;
    return shadowSlot ? IsMonShadow(mon) : !IsMonShadow(mon);
}

static u32 CountOtherUsableMons(u32 partyId)
{
    u32 i, n = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (i != partyId && GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) != SPECIES_NONE
         && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && GetMonData(&gPlayerParty[i], MON_DATA_HP) != 0)
            n++;
    }
    return n;
}

static void OpenDepositMenu(void)
{
    bool32 shadowSlot = sChamber->slot == SLOT_SHADOW;
    u32 i, n = 0;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (!CanDeposit(&gPlayerParty[i], shadowSlot))
            continue;
        GetMonData(&gPlayerParty[i], MON_DATA_NICKNAME, sChamber->itemNames[n]);
        sChamber->items[n].name = sChamber->itemNames[n];
        sChamber->items[n].id = i;
        n++;
    }
    if (n == 0)
    {
        ShowMessage(shadowSlot ? COMPOUND_STRING("There's no Shadow Pokémon in your\nparty to place here.")
                               : COMPOUND_STRING("There's no Pokémon in your party\nthat can go in the ring."), STATE_INPUT);
        return;
    }
    sChamber->items[n++] = (struct ListMenuItem){gText_Cancel2, LIST_CANCEL};
    OpenList(n, 17, 12);
    sChamber->state = STATE_PICK_MENU;
}

static void Deposit(u32 partyId)
{
    struct BoxPokemon *slot = GetSlotMon(sChamber->set, sChamber->slot);

    if (CountOtherUsableMons(partyId) == 0)
    {
        ShowMessage(COMPOUND_STRING("That's your last Pokémon that\ncan battle!"), STATE_INPUT);
        return;
    }
    *slot = gPlayerParty[partyId].box;
    ZeroMonData(&gPlayerParty[partyId]);
    CompactPartySlots();
    CalculatePlayerPartyCount();
    PlaySE(SE_PC_LOGIN);
    RefreshIcons();
    DrawScreen();
    sChamber->state = STATE_INPUT;
    TryPurifyLugia();
}

static void Withdraw(void)
{
    struct BoxPokemon *slot = GetSlotMon(sChamber->set, sChamber->slot);
    u32 partyCount = CalculatePlayerPartyCount();

    if (partyCount >= PARTY_SIZE)
    {
        ShowMessage(COMPOUND_STRING("Your party is full!"), STATE_INPUT);
        return;
    }
    // XD: Shadow Lugia's gauge closes again if it's taken out before it's purified
    if (sChamber->slot == SLOT_SHADOW && IsXDLugia(slot))
    {
        struct ShadowState *state = GetBoxMonShadowState(slot);
        state->heart = state->heartMax;
    }
    BoxMonToMon(slot, &gPlayerParty[partyCount]);
    memset(slot, 0, sizeof(*slot));
    CalculatePlayerPartyCount();
    PlaySE(SE_PC_LOGIN);
    RefreshIcons();
    DrawScreen();
    sChamber->state = STATE_INPUT;
    TryPurifyLugia();
}

// XD: Shadow Lugia in a set, all nine at maximum tempo: it's purified the moment the chamber's opened
static void TryPurifyLugia(void)
{
    u32 i;

    for (i = 0; i < PURIFY_CHAMBER_SETS; i++)
    {
        struct BoxPokemon *shadow = &gPurifyChamber.sets[i].shadow;
        if (HasMon(shadow) && IsXDLugia(shadow) && CanPurifyInChamber(i))
        {
            sChamber->set = i;
            sChamber->slot = SLOT_SHADOW;
            RefreshIcons();
            DrawScreen();
            GetBoxMonData(shadow, MON_DATA_NICKNAME, gStringVar1);
            sChamber->purifySet = i;
            ShowMessage(COMPOUND_STRING("All nine sets are at maximum tempo!\n{STR_VAR_1}'s heart is opening!"), STATE_PURIFY_FLASH_OUT);
            return;
        }
    }
}

static void StartPurify(void)
{
    GetBoxMonData(&gPurifyChamber.sets[sChamber->set].shadow, MON_DATA_NICKNAME, gStringVar1);
    sChamber->purifySet = sChamber->set;
    ShowMessage(COMPOUND_STRING("The door to {STR_VAR_1}'s heart\nis open!"), STATE_PURIFY_FLASH_OUT);
}

static void FinishPurify(void)
{
    struct Pokemon *mon = &sChamber->centerMon;
    struct BoxPokemon *slot = &gPurifyChamber.sets[sChamber->purifySet].shadow;

    BoxMonToMon(slot, mon);
    PurifyShadowMon(mon);
    *slot = mon->box;
    RefreshIcons();
    DrawScreen();
    GetBoxMonData(slot, MON_DATA_NICKNAME, gStringVar1);
    PlayFanfare(MUS_LEVEL_UP);
    ShowMessage(COMPOUND_STRING("{STR_VAR_1} was purified!\nIt's no longer a Shadow Pokémon."), STATE_INPUT);
}

static void Task_Chamber(u8 taskId)
{
    s32 input;

    switch (sChamber->state)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
        {
            sChamber->state = STATE_INPUT;
            TryPurifyLugia();
        }
        break;
    case STATE_INPUT:
        gSprites[sChamber->cursorSpriteId].invisible = (gMain.vblankCounter1 & 0x18) == 0x18;
        if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_PC_OFF);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sChamber->state = STATE_FADE_OUT;
        }
        else if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            gSprites[sChamber->cursorSpriteId].invisible = FALSE;
            OpenActionMenu();
        }
        else if (JOY_NEW(L_BUTTON | R_BUTTON))
        {
            sChamber->set = (sChamber->set + (JOY_NEW(R_BUTTON) ? 1 : PURIFY_CHAMBER_SETS - 1)) % PURIFY_CHAMBER_SETS;
            PlaySE(SE_SELECT);
            RefreshIcons();
            DrawScreen();
        }
        else
        {
            u32 dir = JOY_NEW(DPAD_UP) ? 0 : JOY_NEW(DPAD_DOWN) ? 1 : JOY_NEW(DPAD_LEFT) ? 2 : JOY_NEW(DPAD_RIGHT) ? 3 : 4;
            if (dir < 4 && sSlotMoves[sChamber->slot][dir] != sChamber->slot)
            {
                sChamber->slot = sSlotMoves[sChamber->slot][dir];
                PlaySE(SE_SELECT);
                DrawScreen();
            }
        }
        break;
    case STATE_ACTION_MENU:
        input = ListMenu_ProcessInput(sChamber->listTaskId);
        if (input == LIST_NOTHING_CHOSEN)
            break;
        PlaySE(SE_SELECT);
        CloseWindowOnTop();
        sChamber->state = STATE_INPUT;
        if (input == ACTION_DEPOSIT)
            OpenDepositMenu();
        else if (input == ACTION_WITHDRAW)
            Withdraw();
        else if (input == ACTION_PURIFY)
            StartPurify();
        break;
    case STATE_PICK_MENU:
        input = ListMenu_ProcessInput(sChamber->listTaskId);
        if (input == LIST_NOTHING_CHOSEN)
            break;
        PlaySE(SE_SELECT);
        CloseWindowOnTop();
        sChamber->state = STATE_INPUT;
        if (input != LIST_CANCEL)
            Deposit(input);
        break;
    case STATE_MESSAGE:
        if (IsFanfareTaskInactive() && JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            CloseWindowOnTop();
            sChamber->state = sChamber->afterMessage;
            if (sChamber->state == STATE_PURIFY_FLASH_OUT)
            {
                PlaySE(SE_M_HEAL_BELL);
                BeginNormalPaletteFade(PALETTES_ALL, 4, 0, 16, RGB_WHITE);
            }
        }
        break;
    case STATE_PURIFY_FLASH_OUT:
        if (!gPaletteFade.active)
        {
            BeginNormalPaletteFade(PALETTES_ALL, 4, 16, 0, RGB_WHITE);
            sChamber->state = STATE_PURIFY_FLASH_IN;
        }
        break;
    case STATE_PURIFY_FLASH_IN:
        if (!gPaletteFade.active)
            FinishPurify();
        break;
    case STATE_FADE_OUT:
        if (!gPaletteFade.active)
        {
            CloseWindowOnTop();
            Free(sChamber);
            sChamber = NULL;
            FreeAllWindowBuffers();
            DestroyTask(taskId);
            gFieldCallback = ReshowPCMenu;
            SetMainCallback2(CB2_ReturnToField);
        }
        break;
    }
}
