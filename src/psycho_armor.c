// Pokémon World: the Psycho Armor's five slots and its screen. See include/psycho_armor.h.
#include "global.h"
#include "pw_frontier.h"
#include "battle.h"
#include "bg.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "item.h"
#include "item_icon.h"
#include "item_menu.h"
#include "item_use.h"
#include "list_menu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "psycho_armor.h"
#include "scanline_effect.h"
#include "shadow_pokemon.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "constants/items.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/species.h"

// --- the slots (kept with the Shadow Pokémon data: gShadowSaveData.psychoArmor)

void PsychoArmor_Loaded(void)
{
    if (gShadowSaveData.psychoArmor.magic != PSYCHO_ARMOR_MAGIC)
    {
        memset(&gShadowSaveData.psychoArmor, 0, sizeof(gShadowSaveData.psychoArmor));
        gShadowSaveData.psychoArmor.magic = PSYCHO_ARMOR_MAGIC;
    }
}

u32 GetPsychoArmorSlot(u32 slot)
{
    if (slot >= PSYCHO_ARMOR_SLOTS || gShadowSaveData.psychoArmor.magic != PSYCHO_ARMOR_MAGIC)
        return ITEM_NONE;
    return gShadowSaveData.psychoArmor.slots[slot];
}

bool32 IsArmoredMewtwo(u32 species)
{
    switch (species)
    {
    case SPECIES_MEWTWO_ARMORED:
    case SPECIES_MEWTWO_ARMORED_MEGA_X:
    case SPECIES_MEWTWO_ARMORED_MEGA_Y:
    case SPECIES_MEWTWO_ARMORED_SHADOW:
    case SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_X:
    case SPECIES_MEWTWO_ARMORED_SHADOW_MEGA_Y:
        return TRUE;
    }
    return FALSE;
}

u32 GetPsychoArmorWearerSpecies(u32 species)
{
    bool32 heart = GetPsychoArmorSlot(PSYCHO_ARMOR_CHEST) != ITEM_NONE;

    if (species == SPECIES_MEWTWO_ARMORED && heart)
        return SPECIES_MEWTWO_ARMORED_SHADOW;
    if (species == SPECIES_MEWTWO_ARMORED_SHADOW && !heart)
        return SPECIES_MEWTWO_ARMORED;
    return species;
}

bool32 IsBattlerWearingPsychoArmor(u32 battler)
{
    return (GetBattlerSide(battler) == B_SIDE_PLAYER || PW_FrontierArmorItem(battler, PSYCHO_ARMOR_CHEST) != ITEM_NONE)   // (or Giovanni's)
        && gBattleMons[battler].item == ITEM_PSYCHO_ARMOR
        && IsArmoredMewtwo(gBattleMons[battler].species);
}

u32 GetBattlerPsychoArmorItem(u32 battler, u32 slot)
{
    if (!IsBattlerWearingPsychoArmor(battler))
        return ITEM_NONE;
    if (GetBattlerSide(battler) != B_SIDE_PLAYER)
        return PW_FrontierArmorItem(battler, slot);
    return GetPsychoArmorSlot(slot);
}

// The Mewtwo wearing the armour (Armored, holding it), in the party and the PC, take the form its heart slot gives
static void UpdateWearers(void)
{
    u32 i, j, species, newSpecies;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        species = GetMonData(mon, MON_DATA_SPECIES);
        newSpecies = GetPsychoArmorWearerSpecies(species);
        if (newSpecies != species && GetMonData(mon, MON_DATA_HELD_ITEM) == ITEM_PSYCHO_ARMOR)
        {
            SetMonData(mon, MON_DATA_SPECIES, &newSpecies);
            SyncShadowFormMoves(&mon->box);   // (Shadow Psystrike)
            CalculateMonStats(mon);
        }
    }
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(i, j);
            species = GetBoxMonData(boxMon, MON_DATA_SPECIES);
            newSpecies = GetPsychoArmorWearerSpecies(species);
            if (newSpecies != species && GetBoxMonData(boxMon, MON_DATA_HELD_ITEM) == ITEM_PSYCHO_ARMOR)
            {
                SetBoxMonData(boxMon, MON_DATA_SPECIES, &newSpecies);
                SyncShadowFormMoves(boxMon);
            }
        }
    }
}

// The Mewtwo wearing it, for the screen (NULL: no one)
static struct BoxPokemon *FindWearer(void)
{
    u32 i, j;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (IsArmoredMewtwo(GetMonData(&gPlayerParty[i], MON_DATA_SPECIES))
         && GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM) == ITEM_PSYCHO_ARMOR)
            return &gPlayerParty[i].box;
    }
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
    {
        for (j = 0; j < IN_BOX_COUNT; j++)
        {
            struct BoxPokemon *boxMon = GetBoxedMonPtr(i, j);
            if (IsArmoredMewtwo(GetBoxMonData(boxMon, MON_DATA_SPECIES))
             && GetBoxMonData(boxMon, MON_DATA_HELD_ITEM) == ITEM_PSYCHO_ARMOR)
                return boxMon;
        }
    }
    return NULL;
}

// --- what each slot takes

static const u16 sTeraShards[] =
{
    ITEM_NORMAL_TERA_SHARD, ITEM_FIRE_TERA_SHARD, ITEM_WATER_TERA_SHARD, ITEM_GRASS_TERA_SHARD,
    ITEM_ELECTRIC_TERA_SHARD, ITEM_ICE_TERA_SHARD, ITEM_FIGHTING_TERA_SHARD, ITEM_POISON_TERA_SHARD,
    ITEM_GROUND_TERA_SHARD, ITEM_FLYING_TERA_SHARD, ITEM_PSYCHIC_TERA_SHARD, ITEM_BUG_TERA_SHARD,
    ITEM_ROCK_TERA_SHARD, ITEM_GHOST_TERA_SHARD, ITEM_DRAGON_TERA_SHARD, ITEM_DARK_TERA_SHARD,
    ITEM_STEEL_TERA_SHARD, ITEM_FAIRY_TERA_SHARD, ITEM_STELLAR_TERA_SHARD,
};

static u32 GetSlotItemCount(u32 slot)
{
    return slot == PSYCHO_ARMOR_HEAD ? PSYCHO_ARMOR_TERA_SHARDS : 1;
}

static bool32 SlotTakesItem(u32 slot, u32 item)
{
    u32 i;

    switch (slot)
    {
    case PSYCHO_ARMOR_CHEST:
        return item == ITEM_SHADOW_HEART;
    case PSYCHO_ARMOR_LEFT_HAND:
        return GetItemHoldEffect(item) == HOLD_EFFECT_Z_CRYSTAL;
    case PSYCHO_ARMOR_RIGHT_HAND:
        return item == ITEM_WISHING_STAR;
    case PSYCHO_ARMOR_HEAD:
        for (i = 0; i < ARRAY_COUNT(sTeraShards); i++)
        {
            if (sTeraShards[i] == item)
                return TRUE;
        }
        return FALSE;
    case PSYCHO_ARMOR_STOMACH:
        return item == ITEM_MEWTWONITE_X || item == ITEM_MEWTWONITE_Y;
    }
    return FALSE;
}

static u32 ShardsTeraType(u32 item)
{
    static const u8 sTypes[] =
    {
        TYPE_NORMAL, TYPE_FIRE, TYPE_WATER, TYPE_GRASS, TYPE_ELECTRIC, TYPE_ICE, TYPE_FIGHTING, TYPE_POISON,
        TYPE_GROUND, TYPE_FLYING, TYPE_PSYCHIC, TYPE_BUG, TYPE_ROCK, TYPE_GHOST, TYPE_DRAGON, TYPE_DARK,
        TYPE_STEEL, TYPE_FAIRY, TYPE_STELLAR,
    };
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sTeraShards); i++)
    {
        if (sTeraShards[i] == item)
            return sTypes[i];
    }
    return TYPE_NONE;
}

// The Tera Type the head slot's shards give (TYPE_NONE: none)
u32 GetPsychoArmorTeraType(void)
{
    return ShardsTeraType(GetPsychoArmorSlot(PSYCHO_ARMOR_HEAD));
}

u32 GetBattlerPsychoArmorTeraType(u32 battler)
{
    return ShardsTeraType(GetBattlerPsychoArmorItem(battler, PSYCHO_ARMOR_HEAD));
}

// --- the screen

#define BG_COLOR    RGB(2, 3, 7)
#define PAL_MAIN    13
#define PAL_STD     15
#define FRAME_TILE  0x380

#define TAG_CURSOR  0x5A60
#define TAG_ITEM    0x5A62   // + slot
#define TAG_SOCKET  0x5A68

enum
{
    COL_CLEAR,
    COL_WHITE,
    COL_SHADE,
    COL_GRAY,
    COL_STEEL,
    COL_STEEL_DARK,
    COL_BLUE,
    COL_PURPLE,
};
static const u16 sMainPal[16] =
{
    [COL_CLEAR] = RGB(0, 0, 0),
    [COL_WHITE] = RGB(31, 31, 31),
    [COL_SHADE] = RGB(4, 5, 9),
    [COL_GRAY] = RGB(18, 19, 22),
    [COL_STEEL] = RGB(12, 13, 17),
    [COL_STEEL_DARK] = RGB(6, 7, 11),
    [COL_BLUE] = RGB(14, 24, 31),
    [COL_PURPLE] = RGB(24, 16, 31),
};
static const u8 sTextColors[3] = {COL_CLEAR, COL_WHITE, COL_SHADE};
static const u8 sTextColorsGray[3] = {COL_CLEAR, COL_GRAY, COL_SHADE};
static const u8 sTextColorsBlue[3] = {COL_CLEAR, COL_BLUE, COL_SHADE};

enum { WIN_MAIN };

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 1, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_MAIN] = { .bg = 0, .tilemapLeft = 0, .tilemapTop = 0, .width = 30, .height = 20, .paletteNum = PAL_MAIN, .baseBlock = 1 },
    DUMMY_WIN_TEMPLATE,
};

// Armored Mewtwo's picture, shown at twice its size (128x128) around MON_X, MON_Y, and where each slot is on it:
// SLOT_AT(x, y) is a point of the 64x64 picture. Its hands are on its sides, the left one on the screen's right.
#define MON_X 72
#define MON_Y 84
#define SLOT_AT(x, y) {MON_X + ((x) - 32) * 2, MON_Y + ((y) - 32) * 2}
static const s16 sSlotPos[PSYCHO_ARMOR_SLOTS][2] =
{
    [PSYCHO_ARMOR_HEAD]       = SLOT_AT(42, 8),    // the helmet
    [PSYCHO_ARMOR_CHEST]      = SLOT_AT(40, 27),   // the chest plate
    [PSYCHO_ARMOR_STOMACH]    = SLOT_AT(40, 41),   // the waist
    [PSYCHO_ARMOR_RIGHT_HAND] = SLOT_AT(24, 43),
    [PSYCHO_ARMOR_LEFT_HAND]  = SLOT_AT(54, 43),
};
// moving the cursor: [slot][up, down, left, right]
static const u8 sSlotMoves[PSYCHO_ARMOR_SLOTS][4] =
{
    [PSYCHO_ARMOR_HEAD]       = {PSYCHO_ARMOR_HEAD, PSYCHO_ARMOR_CHEST, PSYCHO_ARMOR_RIGHT_HAND, PSYCHO_ARMOR_LEFT_HAND},
    [PSYCHO_ARMOR_CHEST]      = {PSYCHO_ARMOR_HEAD, PSYCHO_ARMOR_STOMACH, PSYCHO_ARMOR_RIGHT_HAND, PSYCHO_ARMOR_LEFT_HAND},
    [PSYCHO_ARMOR_STOMACH]    = {PSYCHO_ARMOR_CHEST, PSYCHO_ARMOR_STOMACH, PSYCHO_ARMOR_RIGHT_HAND, PSYCHO_ARMOR_LEFT_HAND},
    [PSYCHO_ARMOR_RIGHT_HAND] = {PSYCHO_ARMOR_CHEST, PSYCHO_ARMOR_RIGHT_HAND, PSYCHO_ARMOR_RIGHT_HAND, PSYCHO_ARMOR_STOMACH},
    [PSYCHO_ARMOR_LEFT_HAND]  = {PSYCHO_ARMOR_CHEST, PSYCHO_ARMOR_LEFT_HAND, PSYCHO_ARMOR_STOMACH, PSYCHO_ARMOR_LEFT_HAND},
};

static const u8 *const sSlotNames[PSYCHO_ARMOR_SLOTS] =
{
    [PSYCHO_ARMOR_CHEST]      = COMPOUND_STRING("CHEST"),
    [PSYCHO_ARMOR_LEFT_HAND]  = COMPOUND_STRING("LEFT HAND"),
    [PSYCHO_ARMOR_RIGHT_HAND] = COMPOUND_STRING("RIGHT HAND"),
    [PSYCHO_ARMOR_HEAD]       = COMPOUND_STRING("HEAD"),
    [PSYCHO_ARMOR_STOMACH]    = COMPOUND_STRING("STOMACH"),
};
static const u8 *const sSlotTakes[PSYCHO_ARMOR_SLOTS] =
{
    [PSYCHO_ARMOR_CHEST]      = COMPOUND_STRING("Takes the Shadow\nHeart. Armored\nMewtwo becomes\nShadow Armored."),
    [PSYCHO_ARMOR_LEFT_HAND]  = COMPOUND_STRING("Takes a Z-Crystal\nfor Armored\nMewtwo's Z-Move."),
    [PSYCHO_ARMOR_RIGHT_HAND] = COMPOUND_STRING("Takes the Wishing\nStar. Armored\nMewtwo can Dynamax\nafter its Mega or\nZ-Move, too."),
    [PSYCHO_ARMOR_HEAD]       = COMPOUND_STRING("Takes 50 Tera\nShards of one type:\nArmored Mewtwo's\nTera Type."),
    [PSYCHO_ARMOR_STOMACH]    = COMPOUND_STRING("Takes Mewtwonite\nX or Y. Armored\nMewtwo can Mega\nEvolve with it."),
};

enum
{
    STATE_FADE_IN,
    STATE_INPUT,
    STATE_LIST,
    STATE_MESSAGE,
    STATE_FADE_OUT,
};

#define LIST_REMOVE (ITEMS_COUNT + 1)
#define MAX_LIST    24

struct ArmorScreen
{
    u8 state;
    u8 slot;
    u8 cursorSpriteId;
    u8 listTaskId;
    u8 listWindowId;
    u16 monSpriteId;
    u8 itemSpriteIds[PSYCHO_ARMOR_SLOTS];
    u8 socketSpriteIds[PSYCHO_ARMOR_SLOTS];
    void (*exitCallback)(void);
    struct ListMenuItem items[MAX_LIST + 2];
    u8 itemNames[MAX_LIST + 1][ITEM_NAME_LENGTH + 8];
    u8 message[128];
};

static EWRAM_DATA struct ArmorScreen *sArmor = NULL;

static void CB2_PsychoArmor(void);
static void MainCB2(void);
static void VBlankCB(void);
static void Task_Armor(u8 taskId);
static void DrawScreen(void);
static void RefreshSprites(void);

// the cursor: four corner brackets around a 32x32 slot
static u32 sCursorTiles[16 * 8];
static const u16 sCursorPal[16] = {RGB(0, 0, 0), RGB(31, 31, 31), RGB(14, 24, 31)};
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

// an empty slot: a small socket on the armour (16x16, drawn here)
static u32 sSocketTiles[4 * 8];
static const u16 sSocketPal[16] = {RGB(0, 0, 0), RGB(4, 5, 9), RGB(14, 24, 31), RGB(8, 12, 20)};
static const struct OamData sSocketOam = {.shape = SPRITE_SHAPE(16x16), .size = SPRITE_SIZE(16x16), .priority = 1};
static const struct SpriteTemplate sSocketTemplate =
{
    .tileTag = TAG_SOCKET, .paletteTag = TAG_SOCKET, .oam = &sSocketOam, .anims = gDummySpriteAnimTable,
    .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

static void BuildSocketTiles(void)
{
    s32 x, y;

    memset(sSocketTiles, 0, sizeof(sSocketTiles));
    for (y = 0; y < 16; y++)
    {
        for (x = 0; x < 16; x++)
        {
            s32 dx = 2 * x - 15, dy = 2 * y - 15, d = dx * dx + dy * dy;   // (twice the distance from the middle)^2
            u32 color = d <= 49 ? 3 : d <= 100 ? 2 : d <= 169 ? 1 : 0;
            u32 tile = (y / 8) * 2 + x / 8;
            sSocketTiles[tile * 8 + (y % 8)] |= color << ((x % 8) * 4);
        }
    }
}

// --- opening it

static void CB2_OpenPsychoArmorFromBag(void)
{
    OpenPsychoArmorMenu(CB2_ReturnToBagMenuPocket);
}

void ItemUseOutOfBattle_PsychoArmor(u8 taskId)
{
    gBagMenu->newScreenCallback = CB2_OpenPsychoArmorFromBag;
    Task_FadeAndCloseBagMenu(taskId);
}

void OpenPsychoArmorMenu(void (*exitCallback)(void))
{
    sArmor = AllocZeroed(sizeof(*sArmor));
    sArmor->exitCallback = exitCallback;
    SetMainCallback2(CB2_PsychoArmor);
}

static void CB2_PsychoArmor(void)
{
    u32 i;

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

    BuildCursorTiles();
    BuildSocketTiles();
    {
        struct SpriteSheet sheet = {sSocketTiles, sizeof(sSocketTiles), TAG_SOCKET};
        struct SpritePalette pal = {sSocketPal, TAG_SOCKET};
        LoadSpriteSheet(&sheet);
        LoadSpritePalette(&pal);
    }
    {
        struct SpriteSheet sheet = {sCursorTiles, sizeof(sCursorTiles), TAG_CURSOR};
        struct SpritePalette pal = {sCursorPal, TAG_CURSOR};
        LoadSpriteSheet(&sheet);
        LoadSpritePalette(&pal);
    }
    sArmor->cursorSpriteId = CreateSprite(&sCursorTemplate, sSlotPos[0][0], sSlotPos[0][1], 0);
    sArmor->monSpriteId = 0xFFFF;
    for (i = 0; i < PSYCHO_ARMOR_SLOTS; i++)
    {
        sArmor->itemSpriteIds[i] = MAX_SPRITES;
        sArmor->socketSpriteIds[i] = CreateSprite(&sSocketTemplate, sSlotPos[i][0], sSlotPos[i][1], 1);
    }
    sArmor->listTaskId = TASK_NONE;
    sArmor->listWindowId = WINDOW_NONE;
    RefreshSprites();
    DrawScreen();

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    ShowBg(0);
    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB);
    SetMainCallback2(MainCB2);
    CreateTask(Task_Armor, 0);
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

// --- drawing

static void RefreshSprites(void)
{
    struct BoxPokemon *wearer = FindWearer();
    u32 i, species, personality = 0;
    bool32 shiny = FALSE;

    if (sArmor->monSpriteId != 0xFFFF)
    {
        FreeOamMatrix(gSprites[sArmor->monSpriteId].oam.matrixNum);
        FreeAndDestroyMonPicSprite(sArmor->monSpriteId);
    }
    if (wearer != NULL)
    {
        species = GetBoxMonData(wearer, MON_DATA_SPECIES);
        personality = GetBoxMonData(wearer, MON_DATA_PERSONALITY);
        shiny = GetBoxMonData(wearer, MON_DATA_IS_SHINY);
    }
    else
    {
        species = GetPsychoArmorWearerSpecies(SPECIES_MEWTWO_ARMORED);
    }
    sArmor->monSpriteId = CreateMonPicSprite(species, shiny, personality, TRUE, MON_X, MON_Y, 0, species);   // (its palette's tag: the species)
    if (sArmor->monSpriteId != 0xFFFF)
    {
        struct Sprite *sprite = &gSprites[sArmor->monSpriteId];
        sprite->oam.priority = 2;
        sprite->oam.affineMode = ST_OAM_AFFINE_DOUBLE;   // twice its size
        sprite->oam.matrixNum = AllocOamMatrix();
        sprite->affineAnimPaused = TRUE;
        SetOamMatrix(sprite->oam.matrixNum, Q_8_8(0.5), 0, 0, Q_8_8(0.5));
        CalcCenterToCornerVec(sprite, SPRITE_SHAPE(64x64), SPRITE_SIZE(64x64), ST_OAM_AFFINE_DOUBLE);
    }

    for (i = 0; i < PSYCHO_ARMOR_SLOTS; i++)
    {
        if (sArmor->itemSpriteIds[i] != MAX_SPRITES)
        {
            FreeSpriteTilesByTag(TAG_ITEM + i);
            FreeSpritePaletteByTag(TAG_ITEM + i);
            DestroySprite(&gSprites[sArmor->itemSpriteIds[i]]);
            sArmor->itemSpriteIds[i] = MAX_SPRITES;
        }
        if (sArmor->socketSpriteIds[i] != MAX_SPRITES)
            gSprites[sArmor->socketSpriteIds[i]].invisible = (GetPsychoArmorSlot(i) != ITEM_NONE);
        if (GetPsychoArmorSlot(i) != ITEM_NONE)
        {
            sArmor->itemSpriteIds[i] = AddItemIconSprite(TAG_ITEM + i, TAG_ITEM + i, GetPsychoArmorSlot(i));
            if (sArmor->itemSpriteIds[i] != MAX_SPRITES)
            {
                gSprites[sArmor->itemSpriteIds[i]].x = sSlotPos[i][0];
                gSprites[sArmor->itemSpriteIds[i]].y = sSlotPos[i][1];
                gSprites[sArmor->itemSpriteIds[i]].oam.priority = 1;
            }
        }
    }
}

static void FillRect(s32 x, s32 y, s32 w, s32 h, u32 color)
{
    FillWindowPixelRect(WIN_MAIN, PIXEL_FILL(color), x, y, w, h);
}

static void PrintAt(const u8 *text, u32 font, s32 x, s32 y, const u8 *colors)
{
    AddTextPrinterParameterized4(WIN_MAIN, font, x, y, 0, 0, colors, TEXT_SKIP_DRAW, text);
}

static void DrawScreen(void)
{
    struct BoxPokemon *wearer = FindWearer();
    u32 slot = sArmor->slot, item = GetPsychoArmorSlot(slot), i;

    FillWindowPixelBuffer(WIN_MAIN, PIXEL_FILL(COL_CLEAR));
    PrintAt(COMPOUND_STRING("PSYCHO ARMOR"), FONT_NORMAL, 8, 2, sTextColors);

    // the panel: who wears it, the slot, what's in it
    FillRect(140, 16, 1, 128, COL_STEEL_DARK);
    if (wearer != NULL)
    {
        GetBoxMonData(wearer, MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        PrintAt(COMPOUND_STRING("Worn by"), FONT_SMALL, 148, 18, sTextColorsGray);
        PrintAt(gStringVar1, FONT_NORMAL, 148, 28, sTextColors);
    }
    else
    {
        PrintAt(COMPOUND_STRING("Not worn"), FONT_SMALL, 148, 18, sTextColorsGray);
        PrintAt(COMPOUND_STRING("(give it to\nMewtwo to hold)"), FONT_SMALL, 148, 28, sTextColorsGray);
    }
    PrintAt(sSlotNames[slot], FONT_NORMAL, 148, 50, sTextColorsBlue);
    if (item != ITEM_NONE)
    {
        u8 *end = CopyItemName(item, gStringVar2);
        if (slot == PSYCHO_ARMOR_HEAD)
        {
            end = StringCopy(end, COMPOUND_STRING(" x"));
            ConvertIntToDecimalStringN(end, PSYCHO_ARMOR_TERA_SHARDS, STR_CONV_MODE_LEFT_ALIGN, 2);
        }
        PrintAt(gStringVar2, FONT_SMALL, 148, 66, sTextColors);
    }
    else
    {
        PrintAt(COMPOUND_STRING("Empty"), FONT_SMALL, 148, 66, sTextColorsGray);
    }
    PrintAt(sSlotTakes[slot], FONT_SMALL, 148, 82, sTextColorsGray);
    PrintAt(COMPOUND_STRING("{A_BUTTON} Equip/Remove  {B_BUTTON} Exit"), FONT_SMALL, 8, 146, sTextColorsGray);

    PutWindowTilemap(WIN_MAIN);
    CopyWindowToVram(WIN_MAIN, COPYWIN_FULL);
    gSprites[sArmor->cursorSpriteId].x = sSlotPos[slot][0];
    gSprites[sArmor->cursorSpriteId].y = sSlotPos[slot][1];
}

static void ShowMessage(const u8 *text)
{
    struct WindowTemplate template = {.bg = 0, .tilemapLeft = 1, .tilemapTop = 15, .width = 28, .height = 4, .paletteNum = PAL_STD, .baseBlock = 0x260};

    StringExpandPlaceholders(sArmor->message, text);
    sArmor->listWindowId = AddWindow(&template);
    DrawStdFrameWithCustomTileAndPalette(sArmor->listWindowId, FALSE, FRAME_TILE, 14);
    FillWindowPixelBuffer(sArmor->listWindowId, PIXEL_FILL(1));
    AddTextPrinterParameterized(sArmor->listWindowId, FONT_NORMAL, sArmor->message, 0, 1, 0, NULL);
    PutWindowTilemap(sArmor->listWindowId);
    CopyWindowToVram(sArmor->listWindowId, COPYWIN_FULL);
    sArmor->state = STATE_MESSAGE;
}

static void CloseWindowOnTop(void)
{
    if (sArmor->listTaskId != TASK_NONE)
    {
        DestroyListMenuTask(sArmor->listTaskId, NULL, NULL);
        sArmor->listTaskId = TASK_NONE;
    }
    if (sArmor->listWindowId != WINDOW_NONE)
    {
        ClearStdWindowAndFrameToTransparent(sArmor->listWindowId, FALSE);
        ClearWindowTilemap(sArmor->listWindowId);
        RemoveWindow(sArmor->listWindowId);
        sArmor->listWindowId = WINDOW_NONE;
    }
    DrawScreen();
}

// The list for the slot: Remove (if it's full), the Bag's items it takes, Cancel
static void OpenSlotList(void)
{
    u32 slot = sArmor->slot, n = 0, names = 0, item;
    struct WindowTemplate template = {.bg = 0, .tilemapLeft = 14, .tilemapTop = 1, .width = 15, .height = 12, .paletteNum = PAL_STD, .baseBlock = 0x260};
    struct ListMenuTemplate list =
    {
        .items = sArmor->items,
        .moveCursorFunc = ListMenuDefaultCursorMoveFunc,
        .itemPrintFunc = NULL,
        .header_X = 0,
        .item_X = 8,
        .cursor_X = 0,
        .upText_Y = 1,
        .cursorPal = 2,
        .fillValue = 1,
        .cursorShadowPal = 3,
        .lettersSpacing = 0,
        .itemVerticalPadding = 0,
        .scrollMultiple = LIST_NO_MULTIPLE_SCROLL,
        .fontId = FONT_NORMAL,
        .cursorKind = CURSOR_BLACK_ARROW,
    };

    if (GetPsychoArmorSlot(slot) != ITEM_NONE)
        sArmor->items[n++] = (struct ListMenuItem){COMPOUND_STRING("Remove"), LIST_REMOVE};
    for (item = 1; item < ITEMS_COUNT && names < MAX_LIST; item++)
    {
        if (!SlotTakesItem(slot, item) || !CheckBagHasItem(item, GetSlotItemCount(slot)))
            continue;
        CopyItemName(item, sArmor->itemNames[names]);
        sArmor->items[n++] = (struct ListMenuItem){sArmor->itemNames[names++], item};
    }
    if (n == 0)
    {
        ShowMessage(slot == PSYCHO_ARMOR_HEAD ? COMPOUND_STRING("You need 50 Tera Shards of one\ntype for the head.")
                                              : COMPOUND_STRING("There's nothing in the Bag\nthat fits here."));
        return;
    }
    sArmor->items[n++] = (struct ListMenuItem){gText_Cancel2, LIST_CANCEL};
    list.totalItems = n;
    list.maxShowed = min(n, 6);
    template.height = list.maxShowed * 2;
    sArmor->listWindowId = AddWindow(&template);
    DrawStdFrameWithCustomTileAndPalette(sArmor->listWindowId, FALSE, FRAME_TILE, 14);
    list.windowId = sArmor->listWindowId;
    sArmor->listTaskId = ListMenuInit(&list, 0, 0);
    PutWindowTilemap(sArmor->listWindowId);
    CopyWindowToVram(sArmor->listWindowId, COPYWIN_FULL);
    sArmor->state = STATE_LIST;
}

static void Unequip(void)
{
    u32 slot = sArmor->slot, item = GetPsychoArmorSlot(slot);

    if (!AddBagItem(item, GetSlotItemCount(slot)))
    {
        ShowMessage(COMPOUND_STRING("There's no room in the Bag."));
        return;
    }
    gShadowSaveData.psychoArmor.slots[slot] = ITEM_NONE;
    UpdateWearers();
    RefreshSprites();
    CopyItemName(item, gStringVar1);
    ShowMessage(COMPOUND_STRING("You took out the {STR_VAR_1}."));
}

static void Equip(u32 item)
{
    u32 slot = sArmor->slot, old = GetPsychoArmorSlot(slot), count = GetSlotItemCount(slot);

    if (old != ITEM_NONE && !CheckBagHasSpace(old, count))
    {
        ShowMessage(COMPOUND_STRING("There's no room in the Bag."));
        return;
    }
    RemoveBagItem(item, count);
    if (old != ITEM_NONE)
        AddBagItem(old, count);
    gShadowSaveData.psychoArmor.slots[slot] = item;
    UpdateWearers();
    RefreshSprites();
    PlaySE(SE_EXP_MAX);
    CopyItemName(item, gStringVar1);
    if (slot == PSYCHO_ARMOR_CHEST && FindWearer() != NULL)
        ShowMessage(COMPOUND_STRING("The {STR_VAR_1} went into the armor.\nIt's Shadow Armored Mewtwo now!"));
    else
        ShowMessage(COMPOUND_STRING("You put the {STR_VAR_1}\ninto the armor."));
}

static void Task_Armor(u8 taskId)
{
    s32 input;

    switch (sArmor->state)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active)
            sArmor->state = STATE_INPUT;
        break;
    case STATE_INPUT:
        gSprites[sArmor->cursorSpriteId].invisible = (gMain.vblankCounter1 & 0x18) == 0x18;
        if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sArmor->state = STATE_FADE_OUT;
        }
        else if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            gSprites[sArmor->cursorSpriteId].invisible = FALSE;
            OpenSlotList();
        }
        else
        {
            u32 dir = JOY_NEW(DPAD_UP) ? 0 : JOY_NEW(DPAD_DOWN) ? 1 : JOY_NEW(DPAD_LEFT) ? 2 : JOY_NEW(DPAD_RIGHT) ? 3 : 4;
            if (dir < 4 && sSlotMoves[sArmor->slot][dir] != sArmor->slot)
            {
                sArmor->slot = sSlotMoves[sArmor->slot][dir];
                PlaySE(SE_SELECT);
                DrawScreen();
            }
        }
        break;
    case STATE_LIST:
        input = ListMenu_ProcessInput(sArmor->listTaskId);
        if (input == LIST_NOTHING_CHOSEN)
            break;
        PlaySE(SE_SELECT);
        CloseWindowOnTop();
        sArmor->state = STATE_INPUT;
        if (input == LIST_REMOVE)
            Unequip();
        else if (input != LIST_CANCEL)
            Equip(input);
        break;
    case STATE_MESSAGE:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            CloseWindowOnTop();
            sArmor->state = STATE_INPUT;
        }
        break;
    case STATE_FADE_OUT:
        if (!gPaletteFade.active)
        {
            void (*exitCallback)(void) = sArmor->exitCallback;
            CloseWindowOnTop();
            if (sArmor->monSpriteId != 0xFFFF)
            {
                FreeOamMatrix(gSprites[sArmor->monSpriteId].oam.matrixNum);
                FreeAndDestroyMonPicSprite(sArmor->monSpriteId);
            }
            Free(sArmor);
            sArmor = NULL;
            FreeAllWindowBuffers();
            DestroyTask(taskId);
            SetMainCallback2(exitCallback);
        }
        break;
    }
}
