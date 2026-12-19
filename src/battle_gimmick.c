#include "global.h"
#include "pw_frontier.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "battle_gimmick.h"
#include "pw_worlds.h"
#include "battle_z_move.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "item.h"
#include "palette.h"
#include "pokemon.h"
#include "sprite.h"
#include "util.h"
#include "test_runner.h"

#include "data/gimmicks.h"

// Populates gBattleStruct->gimmick.usableGimmick for each battler.
void AssignUsableGimmicks(void)
{
    for (enum BattlerId battler = 0; battler < gBattlersCount; ++battler)
    {
        gBattleStruct->gimmick.usableGimmick[battler] = GIMMICK_NONE;
        for (enum Gimmick gimmick = 0; gimmick < GIMMICKS_COUNT; ++gimmick)
        {
            if (CanActivateGimmick(battler, gimmick))
            {
                gBattleStruct->gimmick.usableGimmick[battler] = gimmick;
                break;
            }
        }
    }
}

// Returns whether a battler is able to use a gimmick. Checks consumption and gimmick specific functions.
bool32 CanActivateGimmick(enum BattlerId battler, enum Gimmick gimmick)
{
    if (PW_WorldsGimmickBarred(battler, gimmick))   // Pokémon World: the World Championships (src/pw_worlds.c)
        return FALSE;
    return gGimmicksInfo[gimmick].CanActivate != NULL && gGimmicksInfo[gimmick].CanActivate(battler);
}

// Returns whether the player has a gimmick selected while in the move selection menu.
bool32 IsGimmickSelected(enum BattlerId battler, enum Gimmick gimmick)
{
    // There's no player select in tests, but some gimmicks need to test choice before they are fully activated.
    #if TESTING
    return (gBattleStruct->gimmick.toActivate & (1u << battler)) && gBattleStruct->gimmick.usableGimmick[battler] == gimmick;
    #else
    return gBattleStruct->gimmick.usableGimmick[battler] == gimmick && gBattleStruct->gimmick.playerSelect;
    #endif
}

// Sets a battler as having a gimmick active using their party index.
// Pokémon World: gimmicks add up (Armored Mewtwo can be Mega, Dynamaxed and Terastallized at once);
// GIMMICK_NONE clears them all.
void SetActiveGimmick(enum BattlerId battler, enum Gimmick gimmick)
{
    u16 *gimmicks = &gBattleStruct->gimmick.activeGimmicks[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
    if (gimmick == GIMMICK_NONE)
        *gimmicks = 0;
    else
        *gimmicks |= 1u << gimmick;
}

void ClearActiveGimmick(enum BattlerId battler, enum Gimmick gimmick)
{
    gBattleStruct->gimmick.activeGimmicks[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]] &= ~(1u << gimmick);
}

u32 GetActiveGimmicks(enum BattlerId battler)
{
    return gBattleStruct->gimmick.activeGimmicks[GetBattlerTrainer(battler)][gBattlerPartyIndexes[battler]];
}

bool32 IsGimmickActive(enum BattlerId battler, enum Gimmick gimmick)
{
    if (gimmick == GIMMICK_NONE)
        return GetActiveGimmicks(battler) == 0;
    return (GetActiveGimmicks(battler) >> gimmick) & 1;
}

bool32 HasActiveGimmick(enum BattlerId battler)
{
    return GetActiveGimmicks(battler) != 0;
}

// Returns a battler's active gimmick, if any (Pokémon World: with several, the one shown on its healthbox)
enum Gimmick GetActiveGimmick(enum BattlerId battler)
{
    static const u8 sOrder[] = {GIMMICK_DYNAMAX, GIMMICK_TERA, GIMMICK_Z_MOVE, GIMMICK_ULTRA_BURST, GIMMICK_MEGA};
    u32 gimmicks = GetActiveGimmicks(battler);
    for (u32 i = 0; i < ARRAY_COUNT(sOrder); i++)
        if (gimmicks & (1u << sOrder[i]))
            return sOrder[i];
    return GIMMICK_NONE;
}

bool32 ShouldTrainerBattlerUseGimmick(enum BattlerId battler, enum Gimmick gimmick)
{
    // There are no trainer party settings in battles, but the AI needs to know which gimmick to use.
    #if TESTING
    return gimmick == TestRunner_Battle_GetChosenGimmick(GetBattlerTrainer(battler), gBattlerPartyIndexes[battler]);
    #else

    // The player can bypass these checks because they can choose through the controller.
    if (IsOnPlayerSide(battler) && !((gBattleTypeFlags & BATTLE_TYPE_MULTI) && GetBattlerPosition(battler) == B_POSITION_PLAYER_RIGHT))
        return TRUE;

    // When reading trainer party data, we load invalid values in struct Pokemon to indicate the gimmick should not be used
    struct Pokemon *mon = GetBattlerMon(battler);
    if (gimmick == GIMMICK_TERA && GetMonData(mon, MON_DATA_TERA_TYPE) != TYPE_MYSTERY)
        return TRUE;
    if (gimmick == GIMMICK_DYNAMAX && GetMonData(mon, MON_DATA_DYNAMAX_LEVEL) != BLOCK_AI_DYNAMAX)
        return TRUE;
    #endif

    return FALSE;
}

// Returns whether a trainer has used a gimmick during a battle.
bool32 HasTrainerUsedGimmick(enum BattlerId battler, enum Gimmick gimmick)
{
    // Pokémon World: the Pokémon Vesper stole has its own, whatever Giovanni has used
    if (PW_FrontierOwnGimmick(battler) && gimmick != GIMMICK_Z_MOVE)
        return HasActiveGimmick(battler);

    // Pokémon World: Armored Mewtwo's Mega Evolution comes from the Psycho Armor, apart from the trainer's own
    if (gimmick == GIMMICK_MEGA && (gBattleMons[battler].species == SPECIES_MEWTWO_ARMORED
                                 || gBattleMons[battler].species == SPECIES_MEWTWO_ARMORED_SHADOW))
        return gBattleStruct->gimmick.activated[battler][gimmick] && IsGimmickActive(battler, GIMMICK_MEGA);

    if (IsDoubleBattle() && (IsPartnerMonFromSameTrainer(battler) || (gimmick == GIMMICK_DYNAMAX)))
    {
        enum BattlerId partner = GetPartnerBattler(battler);
        if (gBattleStruct->gimmick.activated[partner][gimmick]
         || ((gBattleStruct->gimmick.toActivate & (1u << partner)) && gBattleStruct->gimmick.usableGimmick[partner] == gimmick))
            return TRUE;
    }

    return gBattleStruct->gimmick.activated[battler][gimmick];
}

// Sets a gimmick as used by a trainer with checks for Multi Battles.
void SetGimmickAsActivated(enum BattlerId battler, enum Gimmick gimmick)
{
    if (gimmick == GIMMICK_MEGA && (gBattleMons[battler].species == SPECIES_MEWTWO_ARMORED
                                 || gBattleMons[battler].species == SPECIES_MEWTWO_ARMORED_SHADOW))
        return;   // Pokémon World: the Psycho Armor's own Mega Evolution (see HasTrainerUsedGimmick)

    gBattleStruct->gimmick.activated[battler][gimmick] = TRUE;
    if (IsDoubleBattle() && (IsPartnerMonFromSameTrainer(battler) || (gimmick == GIMMICK_DYNAMAX)))
        gBattleStruct->gimmick.activated[GetPartnerBattler(battler)][gimmick] = TRUE;
}

// Pokémon World: a battler that can use more than one gimmick (Armored Mewtwo: Mega, Z-Move, Dynamax and
// Tera; or any Pokémon that can Dynamax and Terastallize) cycles off -> each in turn -> off with Start.
// usableGimmick[battler] holds the one shown on the trigger; playerSelect says whether it's on. The Z-Move
// is in the cycle only while the cursor's move has one.

static u32 GetUsableGimmickList(enum BattlerId battler, enum Gimmick *list)
{
    u32 n = 0;
    for (enum Gimmick gimmick = GIMMICK_NONE + 1; gimmick < GIMMICKS_COUNT; gimmick++)
    {
        if (gimmick == GIMMICK_Z_MOVE && !gBattleStruct->zmove.viable)
            continue;
        if (CanActivateGimmick(battler, gimmick))
            list[n++] = gimmick;
    }
    return n;
}

// Whether a gimmick other than the Z-Move can be used (so the trigger stays when the cursor leaves a Z move)
bool32 HasNonZGimmick(enum BattlerId battler)
{
    for (enum Gimmick gimmick = GIMMICK_NONE + 1; gimmick < GIMMICKS_COUNT; gimmick++)
    {
        if (gimmick != GIMMICK_Z_MOVE && CanActivateGimmick(battler, gimmick))
            return TRUE;
    }
    return FALSE;
}

// Called when the move menu opens or (gimmick off) the cursor moves: show the first gimmick usable with
// this move (in doubles the partner may have just taken one). Returns TRUE if it changed, so a trigger
// already on screen shows the wrong icon.
bool32 ResetGimmickChoice(enum BattlerId battler)
{
    enum Gimmick list[GIMMICKS_COUNT];
    enum Gimmick current = gBattleStruct->gimmick.usableGimmick[battler];

    if (GetUsableGimmickList(battler, list) == 0)
        return FALSE;
    gBattleStruct->gimmick.usableGimmick[battler] = list[0];
    return list[0] != current;
}

void SwapGimmickTriggerGfx(enum BattlerId battler)
{
    s16 x = 0;
    u8 priority = 1;
    bool32 hadSprite = (gBattleStruct->gimmick.triggerSpriteId != 0xFF);

    if (hadSprite)
    {
        x = gSprites[gBattleStruct->gimmick.triggerSpriteId].x;
        priority = gSprites[gBattleStruct->gimmick.triggerSpriteId].oam.priority;
    }
    DestroyGimmickTriggerSprite();
    CreateGimmickTriggerSprite(battler);
    if (hadSprite && gBattleStruct->gimmick.triggerSpriteId != 0xFF)
    {
        // Keep it where it was instead of sliding in again.
        gSprites[gBattleStruct->gimmick.triggerSpriteId].x = x;
        gSprites[gBattleStruct->gimmick.triggerSpriteId].oam.priority = priority;
    }
}

// Handles Start in the move menu when two or more are usable. Returns FALSE to leave it to the normal toggle.
bool32 TryCycleGimmicks(enum BattlerId battler)
{
    enum Gimmick list[GIMMICKS_COUNT];
    enum Gimmick current = gBattleStruct->gimmick.usableGimmick[battler], next;
    u32 n = GetUsableGimmickList(battler, list), i;

    if (n < 2)
        return FALSE;

    if (!gBattleStruct->gimmick.playerSelect)
    {
        gBattleStruct->gimmick.playerSelect = TRUE;          // off -> the first
        next = list[0];
    }
    else
    {
        for (i = 0; i < n && list[i] != current; i++)
            ;
        if (i + 1 < n)
        {
            next = list[i + 1];                              // -> the next one
        }
        else
        {
            gBattleStruct->gimmick.playerSelect = FALSE;     // the last -> off
            next = list[0];
        }
    }
    gBattleStruct->gimmick.usableGimmick[battler] = next;
    if (next != current || gBattleStruct->gimmick.triggerSpriteId == 0xFF)
        SwapGimmickTriggerGfx(battler);

    if (gBattleStruct->gimmick.triggerSpriteId != 0xFF)
        ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, gBattleStruct->gimmick.playerSelect);
    return TRUE;
}

#define SINGLES_GIMMICK_TRIGGER_POS_X_OPTIMAL (30)
#define SINGLES_GIMMICK_TRIGGER_POS_X_PRIORITY (31)
#define SINGLES_GIMMICK_TRIGGER_POS_X_SLIDE (15)
#define SINGLES_GIMMICK_TRIGGER_POS_Y_DIFF (-5)

#define DOUBLES_GIMMICK_TRIGGER_POS_X_OPTIMAL (30)
#define DOUBLES_GIMMICK_TRIGGER_POS_X_PRIORITY (31)
#define DOUBLES_GIMMICK_TRIGGER_POS_X_SLIDE (15)
#define DOUBLES_GIMMICK_TRIGGER_POS_Y_DIFF (-2)

#define tBattler    data[0]
#define tHide       data[1]

void ChangeGimmickTriggerSprite(u32 spriteId, u32 animId)
{
    StartSpriteAnim(&gSprites[spriteId], animId);
}

void CreateGimmickTriggerSprite(enum BattlerId battler)
{
    const struct GimmickInfo * gimmick = &gGimmicksInfo[gBattleStruct->gimmick.usableGimmick[battler]];

    // Exit if there shouldn't be a sprite produced.
    if (!IsOnPlayerSide(battler)
     || gBattleStruct->gimmick.usableGimmick[battler] == GIMMICK_NONE
     || gimmick->triggerSheet == NULL
     || HasTrainerUsedGimmick(battler, gBattleStruct->gimmick.usableGimmick[battler]))
    {
        return;
    }

    LoadSpritePalette(gimmick->triggerPal);
    if (GetSpriteTileStartByTag(TAG_GIMMICK_TRIGGER_TILE) == 0xFFFF)
        LoadSpriteSheet(gimmick->triggerSheet);

    if (gBattleStruct->gimmick.triggerSpriteId == 0xFF)
    {
        if (GetBattlerCoordsIndex(battler) == BATTLE_COORDS_DOUBLES)
            gBattleStruct->gimmick.triggerSpriteId = CreateSprite(gimmick->triggerTemplate,
                                                                  gSprites[gHealthboxSpriteIds[battler]].x - DOUBLES_GIMMICK_TRIGGER_POS_X_SLIDE,
                                                                  gSprites[gHealthboxSpriteIds[battler]].y - DOUBLES_GIMMICK_TRIGGER_POS_Y_DIFF, 0);
        else
            gBattleStruct->gimmick.triggerSpriteId = CreateSprite(gimmick->triggerTemplate,
                                                                  gSprites[gHealthboxSpriteIds[battler]].x - SINGLES_GIMMICK_TRIGGER_POS_X_SLIDE,
                                                                  gSprites[gHealthboxSpriteIds[battler]].y - SINGLES_GIMMICK_TRIGGER_POS_Y_DIFF, 0);
    }

    gSprites[gBattleStruct->gimmick.triggerSpriteId].tBattler = battler;
    gSprites[gBattleStruct->gimmick.triggerSpriteId].tHide = FALSE;

    ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, 0);
}

bool32 IsGimmickTriggerSpriteActive(void)
{
    if (GetSpriteTileStartByTag(TAG_GIMMICK_TRIGGER_TILE) == 0xFFFF)
        return FALSE;

    if (IndexOfSpritePaletteTag(TAG_GIMMICK_TRIGGER_PAL) != 0xFF)
        return TRUE;

    return FALSE;
}

bool32 IsGimmickTriggerSpriteMatchingBattler(enum BattlerId battler)
{
    if (battler == gSprites[gBattleStruct->gimmick.triggerSpriteId].tBattler)
        return TRUE;

    return FALSE;
}

void HideGimmickTriggerSprite(void)
{
    if (gBattleStruct->gimmick.triggerSpriteId != 0xFF)
    {
        ChangeGimmickTriggerSprite(gBattleStruct->gimmick.triggerSpriteId, 0);
        gSprites[gBattleStruct->gimmick.triggerSpriteId].tHide = TRUE;
    }
}

void DestroyGimmickTriggerSprite(void)
{
    FreeSpritePaletteByTag(TAG_GIMMICK_TRIGGER_PAL);
    FreeSpriteTilesByTag(TAG_GIMMICK_TRIGGER_TILE);
    if (gBattleStruct->gimmick.triggerSpriteId != 0xFF)
        DestroySprite(&gSprites[gBattleStruct->gimmick.triggerSpriteId]);
    gBattleStruct->gimmick.triggerSpriteId = 0xFF;
}

static void SpriteCb_GimmickTrigger(struct Sprite *sprite)
{
    s32 xSlide, xPriority, xOptimal;
    s32 yDiff;
    s32 xHealthbox = gSprites[gHealthboxSpriteIds[sprite->tBattler]].x;

    if (GetBattlerCoordsIndex(sprite->tBattler) == BATTLE_COORDS_DOUBLES)
    {
        xSlide = DOUBLES_GIMMICK_TRIGGER_POS_X_SLIDE;
        xPriority = DOUBLES_GIMMICK_TRIGGER_POS_X_PRIORITY;
        xOptimal = DOUBLES_GIMMICK_TRIGGER_POS_X_OPTIMAL;
        yDiff = DOUBLES_GIMMICK_TRIGGER_POS_Y_DIFF;
    }
    else
    {
        xSlide = SINGLES_GIMMICK_TRIGGER_POS_X_SLIDE;
        xPriority = SINGLES_GIMMICK_TRIGGER_POS_X_PRIORITY;
        xOptimal = SINGLES_GIMMICK_TRIGGER_POS_X_OPTIMAL;
        yDiff = SINGLES_GIMMICK_TRIGGER_POS_Y_DIFF;
    }

    if (sprite->tHide)
    {
        if (sprite->x < xHealthbox - xSlide)
            sprite->x++;

        if (sprite->x >= xHealthbox - xPriority)
            sprite->oam.priority = 2;
        else
            sprite->oam.priority = 1;

        sprite->y = gSprites[gHealthboxSpriteIds[sprite->tBattler]].y - yDiff;
        sprite->y2 = gSprites[gHealthboxSpriteIds[sprite->tBattler]].y2 - yDiff;
        if (sprite->x == xHealthbox - xSlide)
            DestroyGimmickTriggerSprite();
    }
    else
    {
        // Edge case: in doubles, if selecting move and next mon's action too fast, the second battler's gimmick icon uses the x from the first battler's gimmick icon
        if (sprite->y != gSprites[gHealthboxSpriteIds[sprite->tBattler]].y - yDiff)
            sprite->x = xHealthbox - xSlide;

        if (sprite->x > xHealthbox - xOptimal)
            sprite->x--;

        if (sprite->x >= xHealthbox - xPriority)
            sprite->oam.priority = 2;
        else
            sprite->oam.priority = 1;

        sprite->y = gSprites[gHealthboxSpriteIds[sprite->tBattler]].y - yDiff;
        sprite->y2 = gSprites[gHealthboxSpriteIds[sprite->tBattler]].y2 - yDiff;
    }
}

#undef tBattler
#undef tHide

// for sprite data fields
#define tBattler        data[0]
#define tPosX           data[2]
#define tLevelXDelta    data[3] // X position depends whether level has 3, 2 or 1 digit

// data fields for healthboxMain
// oam.affineParam holds healthboxRight spriteId
#define hMain_Battler               data[6]

void LoadIndicatorSpritesGfx(void)
{
    LoadSpritePalette(&sSpritePalette_MiscIndicator);
    LoadSpritePalette(&sSpritePalette_MegaIndicator);
    LoadSpritePalette(&sSpritePalette_TeraIndicator);
}

static void SpriteCb_GimmickIndicator(struct Sprite *sprite)
{
    enum BattlerId battler = sprite->tBattler;

    sprite->x = gSprites[gHealthboxSpriteIds[battler]].x + sprite->tPosX + sprite->tLevelXDelta;
    sprite->x2 = gSprites[gHealthboxSpriteIds[battler]].x2;
    sprite->y2 = gSprites[gHealthboxSpriteIds[battler]].y2;
}

static inline u32 GetIndicatorSpriteId(u32 healthboxId)
{
    return gBattleStruct->gimmick.indicatorSpriteId[gSprites[healthboxId].hMain_Battler];
}

const u32 *GetIndicatorSpriteSrc(enum BattlerId battler)
{
    enum Gimmick gimmick = GetActiveGimmick(battler);

    if (IsBattlerPrimalReverted(battler))
    {
        if (gBattleMons[battler].species == SPECIES_GROUDON_PRIMAL)
            return (u32 *)&sOmegaIndicatorGfx;
        else
            return (u32 *)&sAlphaIndicatorGfx;
    }

    if (gimmick == GIMMICK_TERA) // special case
        return (u32 *)sTeraIndicatorDataPtrs[GetBattlerTeraType(battler)];

    if (gGimmicksInfo[gimmick].indicatorData != NULL)
        return (u32 *)gGimmicksInfo[gimmick].indicatorData;

    return NULL;
}

u32 GetIndicatorPalTag(enum BattlerId battler)
{
    enum Gimmick gimmick = GetActiveGimmick(battler);
    if (IsBattlerPrimalReverted(battler))
        return TAG_MISC_INDICATOR_PAL;
    else if (gGimmicksInfo[gimmick].indicatorPalTag != 0)
        return gGimmicksInfo[gimmick].indicatorPalTag;
    else
        return TAG_NONE;
}

#define INDICATOR_SIZE (8 * 16 / 2)

void UpdateIndicatorVisibilityAndType(u32 healthboxId, bool32 invisible)
{
    enum BattlerId battler = gSprites[healthboxId].hMain_Battler;
    u32 palTag = GetIndicatorPalTag(battler);
    struct Sprite *sprite = &gSprites[GetIndicatorSpriteId(healthboxId)];

    if (GetIndicatorSpriteId(healthboxId) == 0) // safari zone means the player doesn't have an indicator sprite id
        return;

    if (palTag != TAG_NONE)
    {
        sprite->oam.paletteNum = IndexOfSpritePaletteTag(palTag);
        sprite->invisible = invisible;

        u32 *dst = (u32 *)(OBJ_VRAM0 + TILE_SIZE_4BPP * GetSpriteTileStartByTag(BATTLER_INDICATOR_TAG + battler));

        const u32 *src = GetIndicatorSpriteSrc(battler);

        for (u32 i = 0; i < INDICATOR_SIZE / 4; i++)
            dst[i] = src[i];
    }
    else // in case of error
    {
        sprite->invisible = TRUE;
    }
}

#undef INDICATOR_SIZE

void UpdateIndicatorOamPriority(u32 healthboxId, u32 oamPriority)
{
    gSprites[GetIndicatorSpriteId(healthboxId)].oam.priority = oamPriority;
}

void UpdateIndicatorLevelData(u32 healthboxId, u32 level)
{
    s32 xDelta = 0;

    if (level >= 100)
        xDelta -= 4;
    else if (level < 10)
        xDelta += 5;

    gSprites[GetIndicatorSpriteId(healthboxId)].tLevelXDelta = xDelta;
}

static const s8 sIndicatorPositions[][2] =
{
    [B_POSITION_PLAYER_LEFT] = {49, -9},
    [B_POSITION_OPPONENT_LEFT] = {40, -9},
    [B_POSITION_PLAYER_RIGHT] = {48, -9},
    [B_POSITION_OPPONENT_RIGHT] = {40, -9},
    [B_POSITION_PLAYER_CENTER] = {48, -9},
    [B_POSITION_OPPONENT_CENTER] = {40, -9},
};

void CreateIndicatorSprite(enum BattlerId battler)
{
    enum BattlerPosition position;
    u32 spriteId;
    s16 xHealthbox = 0, x = 0, y = 0;

    position = GetBattlerPosition(battler);
    GetBattlerHealthboxCoords(battler, &xHealthbox, &y);

    x = sIndicatorPositions[position][0];
    y += sIndicatorPositions[position][1];

    LoadSpriteSheet(&sBattler_GimmickSpritesheets[battler]);
    spriteId = CreateSprite(&(sSpriteTemplate_BattlerIndicators[battler]), 0, y, 0);
    gBattleStruct->gimmick.indicatorSpriteId[battler] = spriteId;
    gSprites[spriteId].tBattler = battler;
    gSprites[spriteId].tPosX = x;
    gSprites[spriteId].invisible = FALSE;
}

#undef tBattler
#undef tPosX
#undef tLevelXDelta

#undef hMain_Battler
