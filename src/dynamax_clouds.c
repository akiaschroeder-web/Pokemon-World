// Pokémon World: a Dynamaxed Pokémon's clouds in battle. Three big red wisps, each trailing smaller puffs,
// circle above its head, passing in front of its sprite on the near side of the circle and behind it on
// the far side. The art is drawn by tools/pokemon_world/dynamax_clouds_gfx.py (src/data/dynamax_clouds_gfx.h),
// facing right; a wisp is flipped while it travels left. UpdateDynamaxClouds runs every frame in battle
// (BattleMainCB2). Each piece places itself every frame from its Pokémon's sprite, so nothing is tracked:
// they're counted, made when there are none and destroyed when it isn't Dynamaxed (or isn't shown).
#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_dynamax.h"
#include "battle_gimmick.h"
#include "main.h"
#include "palette.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"
#include "data/dynamax_clouds_gfx.h"

#define TAG_DYNAMAX_CLOUD        0x5A70
#define TAG_DYNAMAX_CLOUD_FAR    0x5A71   // (a palette only: a little darker, for the far side)

#define CLOUD_WISPS      3
#define CLOUD_PIECES     5     // a head, three trail lumps and the tail end
#define CLOUD_SPARE_SPRITES 12 // sprites always left free for the battle's own
#define CLOUD_RADIUS_X   34    // the circle they travel, around its head
#define CLOUD_RADIUS_Y   8
#define CLOUD_BELOW_TOP  12    // the circle's middle, this far below the top of the sprite (around the head)
#define CLOUD_SPEED      3     // its angle steps (1/256 of a turn) every two frames
// how far (pixels, along the circle) each piece's middle is behind the head's: close enough that each
// lump tucks under the one ahead of it, so a wisp reads as one cloud and its trail
static const u8 sPieceBehind[CLOUD_PIECES] = {0, 15, 23, 30, 36};
#define PX_TO_ANGLE(px)  ((px) * 41 / CLOUD_RADIUS_X)   // 256 / 2pi = 40.7 units a radius

static const u16 sCloudPal[16] =
{
    RGB(0, 0, 0), RGB(29, 18, 26), RGB(16, 2, 5), RGB(27, 4, 9), RGB(28, 14, 17),
};
static const u16 sCloudPal_Far[16] =
{
    RGB(0, 0, 0), RGB(23, 13, 21), RGB(12, 1, 4), RGB(21, 3, 7), RGB(23, 10, 13),
};

static const struct SpriteSheet sCloudSheet = {sDynamaxCloudGfx, sizeof(sDynamaxCloudGfx), TAG_DYNAMAX_CLOUD};
static const struct SpritePalette sCloudPalette = {sCloudPal, TAG_DYNAMAX_CLOUD};
static const struct SpritePalette sCloudPalette_Far = {sCloudPal_Far, TAG_DYNAMAX_CLOUD_FAR};

static const struct OamData sCloudOam_Head =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
};
static const struct OamData sCloudOam_Trail =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
};

static const union AnimCmd sCloudAnim_Head[]   = {ANIMCMD_FRAME(DYNAMAX_CLOUD_TILE_HEAD, 1), ANIMCMD_END};
static const union AnimCmd sCloudAnim_Trail1[] = {ANIMCMD_FRAME(DYNAMAX_CLOUD_TILE_TRAIL1, 1), ANIMCMD_END};
static const union AnimCmd sCloudAnim_Trail2[] = {ANIMCMD_FRAME(DYNAMAX_CLOUD_TILE_TRAIL2, 1), ANIMCMD_END};
static const union AnimCmd sCloudAnim_Trail3[] = {ANIMCMD_FRAME(DYNAMAX_CLOUD_TILE_TRAIL3, 1), ANIMCMD_END};
static const union AnimCmd sCloudAnim_Tail[]   = {ANIMCMD_FRAME(DYNAMAX_CLOUD_TILE_TAIL, 1), ANIMCMD_END};
static const union AnimCmd *const sCloudAnims[CLOUD_PIECES] = {sCloudAnim_Head, sCloudAnim_Trail1, sCloudAnim_Trail2, sCloudAnim_Trail3, sCloudAnim_Tail};

static void SpriteCB_DynamaxCloud(struct Sprite *sprite);

static const struct SpriteTemplate sCloudTemplate_Head =
{
    .tileTag = TAG_DYNAMAX_CLOUD,
    .paletteTag = TAG_DYNAMAX_CLOUD,
    .oam = &sCloudOam_Head,
    .anims = sCloudAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_DynamaxCloud,
};
static const struct SpriteTemplate sCloudTemplate_Trail =
{
    .tileTag = TAG_DYNAMAX_CLOUD,
    .paletteTag = TAG_DYNAMAX_CLOUD,
    .oam = &sCloudOam_Trail,
    .anims = sCloudAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_DynamaxCloud,
};

#define sOwner  data[0]   // its battler
#define sWisp   data[1]   // which of the three
#define sPiece  data[2]   // 0 the head, then the trail back to the tail end

static u16 sCloudTimer;

static bool32 ShouldShowClouds(u32 battler)
{
    u32 spriteId = gBattlerSpriteIds[battler];

    return gBattleSpritesDataPtr != NULL
        && battler < gBattlersCount
        && spriteId < MAX_SPRITES
        && IsBattlerAlive(battler)
        && GetActiveGimmick(battler) == GIMMICK_DYNAMAX
        && gSprites[spriteId].inUse
        && !gSprites[spriteId].invisible
        && !gBattleSpritesDataPtr->battlerData[battler].invisible
        // its own Pokémon's sprite, not one that's taken over a sprite slot it no longer uses
        && gSprites[spriteId].template == &gMultiuseSpriteTemplate
        && gSprites[spriteId].oam.paletteNum == battler;
}

static void SpriteCB_DynamaxCloud(struct Sprite *sprite)
{
    u32 battler = sprite->sOwner;
    struct Sprite *mon;
    u32 angle;
    s32 depth, slot;
    bool32 nearSide;

    if (!ShouldShowClouds(battler))
    {
        DestroySprite(sprite);
        return;
    }
    mon = &gSprites[gBattlerSpriteIds[battler]];
    angle = (sCloudTimer / 2 * CLOUD_SPEED + sprite->sWisp * 256 / CLOUD_WISPS - PX_TO_ANGLE(sPieceBehind[sprite->sPiece])) & 0xFF;
    depth = Sin(angle, 64);                     // + the near side (lower on the screen), - the far side
    nearSide = depth > 0;

    sprite->x = mon->x + mon->x2 + Cos(angle, CLOUD_RADIUS_X);
    sprite->y = GetBattlerSpriteCoordAttr(battler, BATTLER_COORD_ATTR_TOP) + mon->y2 + CLOUD_BELOW_TOP
              + Sin(angle, CLOUD_RADIUS_Y)
              + (sprite->sPiece ? Sin((sCloudTimer * 4 + sprite->sPiece * 70) & 0xFF, 1) : 0);   // the trail ripples
    sprite->x2 = sprite->y2 = 0;
    sprite->hFlip = nearSide;                   // the near side travels left (the art faces right)

    // in front of the Pokémon on the near side, behind it on the far side; its head over its own trail
    if (nearSide)
        sprite->subpriority = max(mon->subpriority - CLOUD_PIECES + sprite->sPiece, 0);
    else
        sprite->subpriority = min(mon->subpriority + 1 + sprite->sPiece, 255);
    sprite->oam.priority = mon->oam.priority;
    slot = IndexOfSpritePaletteTag(nearSide ? TAG_DYNAMAX_CLOUD : TAG_DYNAMAX_CLOUD_FAR);
    if (slot != 0xFF)
        sprite->oam.paletteNum = slot;
}

static u32 CountClouds(u32 battler, u32 *inUse)
{
    u32 i, n = 0;

    *inUse = 0;
    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse)
            continue;
        (*inUse)++;
        if (gSprites[i].callback == SpriteCB_DynamaxCloud && gSprites[i].sOwner == battler)
            n++;
    }
    return n;
}

static void MakeClouds(u32 battler)
{
    u32 wisp, piece, spriteId;

    if (IndexOfSpriteTileTag(TAG_DYNAMAX_CLOUD) == 0xFF && LoadSpriteSheet(&sCloudSheet) == 0)
        return;
    if (IndexOfSpritePaletteTag(TAG_DYNAMAX_CLOUD) == 0xFF && LoadSpritePalette(&sCloudPalette) == 0xFF)
        return;
    if (IndexOfSpritePaletteTag(TAG_DYNAMAX_CLOUD_FAR) == 0xFF)
        LoadSpritePalette(&sCloudPalette_Far);   // (if there's no room, the far side just isn't darker)

    for (wisp = 0; wisp < CLOUD_WISPS; wisp++)
    {
        for (piece = 0; piece < CLOUD_PIECES; piece++)
        {
            spriteId = CreateSprite(piece == 0 ? &sCloudTemplate_Head : &sCloudTemplate_Trail, 0, 0, 0);
            if (spriteId == MAX_SPRITES)
                return;
            gSprites[spriteId].sOwner = battler;
            gSprites[spriteId].sWisp = wisp;
            gSprites[spriteId].sPiece = piece;
            StartSpriteAnim(&gSprites[spriteId], piece);
            SpriteCB_DynamaxCloud(&gSprites[spriteId]);   // (in place before it's first drawn)
        }
    }
}

void UpdateDynamaxClouds(void)
{
    u32 battler, inUse;

    sCloudTimer++;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (ShouldShowClouds(battler)
         && CountClouds(battler, &inUse) == 0
         && inUse + CLOUD_WISPS * CLOUD_PIECES <= MAX_SPRITES - CLOUD_SPARE_SPRITES)
            MakeClouds(battler);
    }
}
