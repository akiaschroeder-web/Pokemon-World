#include "global.h"
#include "pokenav.h"
#include "bg.h"
#include "event_data.h"
#include "item.h"
#include "menu.h"
#include "palette.h"
#include "region_map.h"
#include "sound.h"
#include "string_util.h"
#include "international_string_util.h"
#include "window.h"
#include "constants/items.h"
#include "constants/songs.h"

// Pokémon World: the Pokénav's MAP lists the Town Maps the player has (each region has its own
// key item); choosing one shows that region's map. With only one map it opens straight away.

enum
{
    MAP_LIST_FUNC_NONE,
    MAP_LIST_FUNC_MOVE_UP,
    MAP_LIST_FUNC_MOVE_DOWN,
    MAP_LIST_FUNC_PAGE_UP,
    MAP_LIST_FUNC_PAGE_DOWN,
    MAP_LIST_FUNC_EXIT,
    MAP_LIST_FUNC_OPEN_MAP,
};

struct Pokenav_RegionMapList
{
    u32 (*callback)(struct Pokenav_RegionMapList *);
    u16 count;
    struct PokenavMonListItem items[REGION_MAP_COUNT];  // .data is the map's RegionMapType
};

struct Pokenav_RegionMapListMenu
{
    bool32 (*callback)(void);
    u32 loopedTaskId;
    u16 winid;
    u8 moveFunc;
    u8 buff[BG_SCREEN_SIZE];
};

// Where the list's cursor was, and whether the map being shown was chosen from the list
static EWRAM_DATA u8 sMapListIndex = 0;
static EWRAM_DATA bool8 sMapOpenedFromList = FALSE;

static u32 HandleRegionMapListInput(struct Pokenav_RegionMapList *);
static u32 RegionMapList_ReturnToMainMenu(struct Pokenav_RegionMapList *);
static u32 RegionMapList_OpenMap(struct Pokenav_RegionMapList *);
static bool32 GetRegionMapListLoopedTaskActive(void);
static u32 LoopedTask_OpenRegionMapList(s32);
static u32 LoopedTask_RegionMapListMove(s32);
static u32 LoopedTask_RegionMapListReturnToMainMenu(s32);
static u32 LoopedTask_RegionMapListOpenMap(s32);
static void AddRegionMapListWindow(struct Pokenav_RegionMapListMenu *);
static void UpdateIndexNumberDisplay(struct Pokenav_RegionMapListMenu *);
static void CreateRegionMapList(void);
static void BufferRegionMapListItemText(struct PokenavListItem *, u8 *);

static const u16 sMapListFramePal[] = INCGFX_U16("graphics/pokenav/ribbons/list_bg.png", ".gbapal");
static const u32 sMapListFrameTiles[] = INCGFX_U32("graphics/pokenav/ribbons/list_bg.png", ".4bpp.smol");
static const u32 sMapListFrameTilemap[] = INCGFX_U32("graphics/pokenav/ribbons/list_bg.bin", ".smolTM");
static const u16 sMapListUi_Pal[] = INCGFX_U16("graphics/pokenav/ribbons/list_ui.pal", ".gbapal");

static const struct BgTemplate sMapListBgTemplates[] =
{
    {
        .bg = 1,
        .charBaseIndex = 1,
        .mapBaseIndex = 0x06,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0
    }, {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 0x07,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0
    }
};

static const LoopedTask sMapListLoopTaskFuncs[] =
{
    [MAP_LIST_FUNC_NONE]      = NULL,
    [MAP_LIST_FUNC_MOVE_UP]   = LoopedTask_RegionMapListMove,
    [MAP_LIST_FUNC_MOVE_DOWN] = LoopedTask_RegionMapListMove,
    [MAP_LIST_FUNC_PAGE_UP]   = LoopedTask_RegionMapListMove,
    [MAP_LIST_FUNC_PAGE_DOWN] = LoopedTask_RegionMapListMove,
    [MAP_LIST_FUNC_EXIT]      = LoopedTask_RegionMapListReturnToMainMenu,
    [MAP_LIST_FUNC_OPEN_MAP]  = LoopedTask_RegionMapListOpenMap,
};

static const struct WindowTemplate sMapListIndexWindowTemplate =
{
    .bg = 1,
    .tilemapLeft = 1,
    .tilemapTop = 6,
    .width = 7,
    .height = 2,
    .paletteNum = 1,
    .baseBlock = 20
};

static const u8 *const sRegionMapListNames[REGION_MAP_COUNT] =
{
    [REGION_MAP_HOENN]    = COMPOUND_STRING("HOENN"),
    [REGION_MAP_KANTO]    = COMPOUND_STRING("KANTO"),
    [REGION_MAP_SEVII123] = COMPOUND_STRING("SEVII ISLANDS 1-3"),
    [REGION_MAP_SEVII45]  = COMPOUND_STRING("SEVII ISLANDS 4-5"),
    [REGION_MAP_SEVII67]  = COMPOUND_STRING("SEVII ISLANDS 6-7"),
    [REGION_MAP_JOHTO]    = COMPOUND_STRING("JOHTO"),
    [REGION_MAP_SINNOH]   = COMPOUND_STRING("SINNOH"),
    [REGION_MAP_UNOVA]    = COMPOUND_STRING("UNOVA"),
};

// The maps the player has, in the order they're listed. Returns how many.
u32 GetOwnedRegionMapTypes(u8 *types)
{
    u32 count = 0;

    if (CheckBagHasItem(ITEM_HOENN_TOWN_MAP, 1))
        types[count++] = REGION_MAP_HOENN;
    if (CheckBagHasItem(ITEM_TOWN_MAP, 1))
    {
        types[count++] = REGION_MAP_KANTO;
        if (FlagGet(FLAG_WORLD_MAP_ONE_ISLAND))
            types[count++] = REGION_MAP_SEVII123;
        if (FlagGet(FLAG_WORLD_MAP_FOUR_ISLAND))
            types[count++] = REGION_MAP_SEVII45;
        if (FlagGet(FLAG_WORLD_MAP_SIX_ISLAND) || FlagGet(FLAG_WORLD_MAP_SEVEN_ISLAND))
            types[count++] = REGION_MAP_SEVII67;
    }
    if (CheckBagHasItem(ITEM_JOHTO_TOWN_MAP, 1))
        types[count++] = REGION_MAP_JOHTO;
    if (CheckBagHasItem(ITEM_SINNOH_TOWN_MAP, 1))
        types[count++] = REGION_MAP_SINNOH;
    if (CheckBagHasItem(ITEM_UNOVA_TOWN_MAP, 1))
        types[count++] = REGION_MAP_UNOVA;
    return count;
}

// Called by the main menu's MAP. Returns the Pokénav menu to open, or 0 if the player has no map.
u32 ChoosePokenavRegionMapMenu(void)
{
    u8 types[REGION_MAP_COUNT];
    u32 count = GetOwnedRegionMapTypes(types);

    sMapListIndex = 0;
    if (count == 0)
        return 0;
    if (count == 1)
    {
        sMapOpenedFromList = FALSE;
        SetRegionMapTypeToShow(types[0]);
        return POKENAV_REGION_MAP;
    }
    return POKENAV_REGION_MAP_LIST;
}

// Where B on a map leads: back to the list if the map was chosen from it
u32 GetPokenavRegionMapExitMenuId(void)
{
    if (sMapOpenedFromList)
        return POKENAV_REGION_MAP_LIST;
    SetRegionMapTypeToShow(REGION_MAP_COUNT);
    return POKENAV_MAIN_MENU_CURSOR_ON_MAP;
}

bool32 PokenavRegionMapReturnsToList(void)
{
    return sMapOpenedFromList;
}

bool32 PokenavCallback_Init_RegionMapList(void)
{
    u8 types[REGION_MAP_COUNT];
    u32 i;
    struct Pokenav_RegionMapList *list = AllocSubstruct(POKENAV_SUBSTRUCT_REGION_MAP_LIST, sizeof(struct Pokenav_RegionMapList));
    if (list == NULL)
        return FALSE;

    list->count = GetOwnedRegionMapTypes(types);
    for (i = 0; i < list->count; i++)
    {
        list->items[i].boxId = 0;
        list->items[i].monId = i;
        list->items[i].data = types[i];
    }
    if (sMapListIndex >= list->count)
        sMapListIndex = 0;
    sMapOpenedFromList = FALSE;
    SetRegionMapTypeToShow(REGION_MAP_COUNT);
    list->callback = HandleRegionMapListInput;
    return TRUE;
}

u32 GetRegionMapListCallback(void)
{
    struct Pokenav_RegionMapList *list = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST);
    return list->callback(list);
}

void FreeRegionMapList(void)
{
    FreePokenavSubstruct(POKENAV_SUBSTRUCT_REGION_MAP_LIST);
}

static u32 HandleRegionMapListInput(struct Pokenav_RegionMapList *list)
{
    if (JOY_REPEAT(DPAD_UP))
        return MAP_LIST_FUNC_MOVE_UP;
    if (JOY_REPEAT(DPAD_DOWN))
        return MAP_LIST_FUNC_MOVE_DOWN;
    if (JOY_NEW(DPAD_LEFT))
        return MAP_LIST_FUNC_PAGE_UP;
    if (JOY_NEW(DPAD_RIGHT))
        return MAP_LIST_FUNC_PAGE_DOWN;
    if (JOY_NEW(B_BUTTON))
    {
        sMapListIndex = 0;
        list->callback = RegionMapList_ReturnToMainMenu;
        return MAP_LIST_FUNC_EXIT;
    }
    if (JOY_NEW(A_BUTTON))
    {
        sMapListIndex = PokenavList_GetSelectedIndex();
        sMapOpenedFromList = TRUE;
        SetRegionMapTypeToShow(list->items[sMapListIndex].data);
        list->callback = RegionMapList_OpenMap;
        return MAP_LIST_FUNC_OPEN_MAP;
    }
    return MAP_LIST_FUNC_NONE;
}

static u32 RegionMapList_ReturnToMainMenu(struct Pokenav_RegionMapList *list)
{
    return POKENAV_MAIN_MENU_CURSOR_ON_MAP;
}

static u32 RegionMapList_OpenMap(struct Pokenav_RegionMapList *list)
{
    return POKENAV_REGION_MAP;
}

static struct PokenavMonListItem *GetRegionMapListData(void)
{
    struct Pokenav_RegionMapList *list = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST);
    return list->items;
}

static s32 GetRegionMapListCount(void)
{
    struct Pokenav_RegionMapList *list = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST);
    return list->count;
}

bool32 OpenRegionMapList(void)
{
    struct Pokenav_RegionMapListMenu *menu = AllocSubstruct(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU, sizeof(struct Pokenav_RegionMapListMenu));
    if (menu == NULL)
        return FALSE;
    menu->loopedTaskId = CreateLoopedTask(LoopedTask_OpenRegionMapList, 1);
    menu->callback = GetRegionMapListLoopedTaskActive;
    return TRUE;
}

void CreateRegionMapListLoopedTask(s32 idx)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    menu->moveFunc = idx;
    menu->loopedTaskId = CreateLoopedTask(sMapListLoopTaskFuncs[idx], 1);
    menu->callback = GetRegionMapListLoopedTaskActive;

}

bool32 IsRegionMapListLoopedTaskActive(void)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    return menu->callback();
}

static bool32 GetRegionMapListLoopedTaskActive(void)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    return IsLoopedTaskActive(menu->loopedTaskId);
}

void FreeRegionMapListMenu(void)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    DestroyPokenavList();
    RemoveWindow(menu->winid);
    FreePokenavSubstruct(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
}

static u32 LoopedTask_OpenRegionMapList(s32 state)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    switch (state)
    {
    case 0:
        InitBgTemplates(sMapListBgTemplates, ARRAY_COUNT(sMapListBgTemplates));
        DecompressAndCopyTileDataToVram(1, sMapListFrameTiles, 0, 0, 0);
        SetBgTilemapBuffer(1, menu->buff);
        CopyToBgTilemapBuffer(1, sMapListFrameTilemap, 0, 0);
        CopyPaletteIntoBufferUnfaded(sMapListFramePal, BG_PLTT_ID(1), sizeof(sMapListFramePal));
        CopyBgTilemapBufferToVram(1);
        return LT_INC_AND_PAUSE;
    case 1:
        if (FreeTempTileDataBuffersIfPossible())
            return LT_PAUSE;
        ChangeBgX(1, 0, BG_COORD_SET);
        ChangeBgY(1, 0, BG_COORD_SET);
        ShowBg(1);
        return LT_INC_AND_PAUSE;
    case 2:
        if (FreeTempTileDataBuffersIfPossible())
            return LT_PAUSE;
        CopyPaletteIntoBufferUnfaded(sMapListUi_Pal, BG_PLTT_ID(2), sizeof(sMapListUi_Pal));
        CreateRegionMapList();
        return LT_INC_AND_PAUSE;
    case 3:
        if (IsCreatePokenavListTaskActive())
            return LT_PAUSE;
        AddRegionMapListWindow(menu);
        return LT_INC_AND_PAUSE;
    case 4:
        if (FreeTempTileDataBuffersIfPossible())
            return LT_PAUSE;
        ShowBg(2);
        HideBg(3);
        PrintHelpBarText(HELPBAR_MAP_LIST);
        PokenavFadeScreen(POKENAV_FADE_FROM_BLACK);
        LoadLeftHeaderGfxForIndex(POKENAV_GFX_MAP_MENU_ZOOMED_OUT);
        ShowLeftHeaderGfx(POKENAV_GFX_MAP_MENU_ZOOMED_OUT, TRUE, FALSE);
        HideLeftHeaderSubtitle();
        return LT_INC_AND_PAUSE;
    case 5:
        if (IsPaletteFadeActive())
            return LT_PAUSE;
        if (AreLeftHeaderSpritesMoving())
            return LT_PAUSE;
        break;
    }
    return LT_FINISH;
}


static u32 LoopedTask_RegionMapListMove(s32 state)
{
    struct Pokenav_RegionMapListMenu *menu = GetSubstructPtr(POKENAV_SUBSTRUCT_REGION_MAP_LIST_MENU);
    switch (state)
    {
    case 0:
    {
        int moved;
        switch (menu->moveFunc)
        {
        case MAP_LIST_FUNC_MOVE_UP:
            moved = PokenavList_MoveCursorUp();
            break;
        case MAP_LIST_FUNC_MOVE_DOWN:
            moved = PokenavList_MoveCursorDown();
            break;
        case MAP_LIST_FUNC_PAGE_UP:
            moved = PokenavList_PageUp();
            break;
        default:
            moved = PokenavList_PageDown();
            break;
        }
        switch (moved)
        {
        case 0:
            return LT_FINISH;
        case 1:
            PlaySE(SE_SELECT);
            return LT_SET_STATE(2);
        case 2:
            PlaySE(SE_SELECT);
            break;
        }
        return LT_INC_AND_PAUSE;
    }
    case 1:
        if (PokenavList_IsMoveWindowTaskActive())
            return LT_PAUSE;
        // fallthrough
    case 2:
        UpdateIndexNumberDisplay(menu);
        return LT_INC_AND_PAUSE;
    case 3:
        if (IsDma3ManagerBusyWithBgCopy())
            return LT_PAUSE;
        break;
    }
    return LT_FINISH;
}


static u32 LoopedTask_RegionMapListReturnToMainMenu(s32 state)
{
    switch (state)
    {
    case 0:
        PlaySE(SE_SELECT);
        PokenavFadeScreen(POKENAV_FADE_TO_BLACK);
        SlideMenuHeaderDown();
        return LT_INC_AND_PAUSE;
    case 1:
        if (IsPaletteFadeActive())
            return LT_PAUSE;
        if (MainMenuLoopedTaskIsBusy())
            return LT_PAUSE;
        SetLeftHeaderSpritesInvisibility();
        break;
    }
    return LT_FINISH;
}

static u32 LoopedTask_RegionMapListOpenMap(s32 state)
{
    switch (state)
    {
    case 0:
        PlaySE(SE_SELECT);
        PokenavFadeScreen(POKENAV_FADE_TO_BLACK);
        return LT_INC_AND_PAUSE;
    case 1:
        if (IsPaletteFadeActive())
            return LT_PAUSE;
        SetLeftHeaderSpritesInvisibility();
        HideBg(1);
        HideBg(2);
        break;
    }
    return LT_FINISH;
}

static void DrawListIndexNumber(s32 windowId, s32 index, s32 max)
{
    u8 strbuf[16];
    u32 x;
    u8 *ptr = strbuf;

    ptr = ConvertIntToDecimalStringN(ptr, index, STR_CONV_MODE_RIGHT_ALIGN, 3);
    *ptr++ = CHAR_SLASH;
    ConvertIntToDecimalStringN(ptr, max, STR_CONV_MODE_RIGHT_ALIGN, 3);
    x = GetStringCenterAlignXOffset(FONT_NORMAL, strbuf, 56);
    AddTextPrinterParameterized(windowId, FONT_NORMAL, strbuf, x, 1, TEXT_SKIP_DRAW, NULL);
}

static void AddRegionMapListWindow(struct Pokenav_RegionMapListMenu *menu)
{
    menu->winid = AddWindow(&sMapListIndexWindowTemplate);
    PutWindowTilemap(menu->winid);
    DrawListIndexNumber(menu->winid, 0, GetRegionMapListCount());
    CopyWindowToVram(menu->winid, COPYWIN_MAP);
    UpdateIndexNumberDisplay(menu);
}

static void UpdateIndexNumberDisplay(struct Pokenav_RegionMapListMenu *menu)
{
    DrawListIndexNumber(menu->winid, PokenavList_GetSelectedIndex() + 1, GetRegionMapListCount());
    CopyWindowToVram(menu->winid, COPYWIN_GFX);
}

static void CreateRegionMapList(void)
{
    struct PokenavListTemplate template;
    template.list = (struct PokenavListItem *)GetRegionMapListData();
    template.count = GetRegionMapListCount();
    template.itemSize = sizeof(struct PokenavMonListItem);
    template.startIndex = sMapListIndex;
    template.item_X = 13;
    template.windowWidth = 17;
    template.listTop = 1;
    template.maxShowed = 8;
    template.fillValue = 2;
    template.fontId = FONT_NORMAL;
    template.bufferItemFunc = BufferRegionMapListItemText;
    template.iconDrawFunc = NULL;
    CreatePokenavList(&sMapListBgTemplates[1], &template, 0);
}

static void BufferRegionMapListItemText(struct PokenavListItem *listItem, u8 *dest)
{
    struct PokenavMonListItem *item = (struct PokenavMonListItem *)listItem;
    const u8 *name = item->data < REGION_MAP_COUNT ? sRegionMapListNames[item->data] : NULL;

    if (name == NULL)
        name = sRegionMapListNames[REGION_MAP_HOENN];
    StringCopy(dest, name);
}
