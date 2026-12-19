// Pokémon World: a Dynamaxed Pokémon's clouds in battle. Three big red wisps, each trailing smaller puffs,
// circle above its head, passing in front of its sprite on the near side of the circle and behind it on
// the far side. The art is drawn by tools/pokemon_world/dynamax_clouds_gfx.py (src/data/dynamax_clouds_gfx.h),
// facing right; a wisp is flipped while it travels left. UpdateDynamaxClouds runs every frame in battle
// (BattleMainCB2). Each piece places itself every frame from its Pokémon's sprite, so nothing is tracked:
// they're counted, made when there are none and destroyed when it isn't Dynamaxed (or isn't shown).
// They wait for the Dynamax itself (its Pokémon goes back into its ball, comes out and grows) and then fade
// in: each Dynamaxed Pokémon's clouds have their own copy of the sheet, dithered to a quarter, a half, three
// quarters and then all of its pixels as they come.
#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_dynamax.h"
#include "battle_gimmick.h"
#include "main.h"
#include "malloc.h"
#include "palette.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"
#include "data/dynamax_clouds_gfx.h"

#define TAG_DYNAMAX_CLOUD        0x5A70   // (the palette; each battler's tiles are TAG_DYNAMAX_CLOUD_TILES + it)
#define TAG_DYNAMAX_CLOUD_TILES  0x5A72   // 0x5A72-0x5A75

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
    DYNAMAX_CLOUD_COLORS,   // (the art's colours 1 to 4: DrawCloudTiles)
};

#define CLOUD_FADE_STEPS  4    // a quarter, a half, three quarters, all
#define CLOUD_FADE_FRAMES 7    // frames a step
#define CLOUD_SETTLE      20   // frames after the Dynamax animation before they come
#define CLOUD_GIVE_UP     900  // frames to wait for its growth animation before coming anyway
static const u8 sPieceTile[CLOUD_PIECES] = {DYNAMAX_CLOUD_TILE_HEAD, DYNAMAX_CLOUD_TILE_TRAIL1, DYNAMAX_CLOUD_TILE_TRAIL2,
                                            DYNAMAX_CLOUD_TILE_TRAIL3, DYNAMAX_CLOUD_TILE_TAIL};
static const u8 sBayer4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static const struct SpritePalette sCloudPalette = {sCloudPal, TAG_DYNAMAX_CLOUD};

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

// (each sets its own tiles every frame, for the fade: see SpriteCB_DynamaxCloud)

static void SpriteCB_DynamaxCloud(struct Sprite *sprite);
static void DrawCloudTiles(u32 battler, u32 step);

static const struct SpriteTemplate sCloudTemplate_Head =
{
    .tileTag = TAG_DYNAMAX_CLOUD_TILES,
    .paletteTag = TAG_DYNAMAX_CLOUD,
    .oam = &sCloudOam_Head,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_DynamaxCloud,
};
static const struct SpriteTemplate sCloudTemplate_Trail =
{
    .tileTag = TAG_DYNAMAX_CLOUD_TILES,
    .paletteTag = TAG_DYNAMAX_CLOUD,
    .oam = &sCloudOam_Trail,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_DynamaxCloud,
};

#define sOwner  data[0]   // its battler
#define sWisp   data[1]   // which of the three
#define sPiece  data[2]   // 0 the head, then the trail back to the tail end
#define sAge    data[3]   // frames since it was made (the fade)

static u16 sCloudTimer;

// Waiting for the Dynamax: it's marked before its message, and its Pokémon goes back into its ball and grows.
// The growth animation tells us when it grows (NoteDynamaxGrowth); after it, a moment to settle.
enum
{
    CLOUDS_WAIT_GROWTH,  // for its growth animation (or CLOUD_GIVE_UP frames)
    CLOUDS_SETTLE,       // for its growing to end
    CLOUDS_READY,
};
static u8 sCloudState[MAX_BATTLERS_COUNT];
static u16 sCloudWait[MAX_BATTLERS_COUNT];
static u8 sCloudLevel[MAX_BATTLERS_COUNT];   // the fade step its tiles are drawn at
static struct SpriteTemplate sCloudTemplates[MAX_BATTLERS_COUNT][2];   // (its own tiles' tag)
static u16 sCloudWait[MAX_BATTLERS_COUNT];

static bool32 ShouldShowClouds(u32 battler)
{
    u32 spriteId = gBattlerSpriteIds[battler];

    return gBattleSpritesDataPtr != NULL
        && battler < gBattlersCount
        && spriteId < MAX_SPRITES
        && IsBattlerAlive(battler)
        && IsGimmickActive(battler, GIMMICK_DYNAMAX)
        && gSprites[spriteId].inUse
        && !gSprites[spriteId].invisible
        && !gBattleSpritesDataPtr->battlerData[battler].invisible
        // its own Pokémon's sprite, not one that's taken over a sprite slot it no longer uses
        && gSprites[spriteId].template == &gMultiuseSpriteTemplate
        && gSprites[spriteId].oam.paletteNum == battler;
}

// The palette with the clouds' colours: the Shadow aura's when it's there, or else their own (loaded if need be)
static u32 CloudPaletteSlot(void)
{
    u32 slot = GetBattleShadowAuraPaletteSlot();

    if (slot == 0xFF)
        slot = IndexOfSpritePaletteTag(TAG_DYNAMAX_CLOUD);
    else if (IndexOfSpritePaletteTag(TAG_DYNAMAX_CLOUD) != 0xFF)
        FreeSpritePaletteByTag(TAG_DYNAMAX_CLOUD);   // (an aura came later)
    if (slot == 0xFF)
        slot = LoadSpritePalette(&sCloudPalette);
    return slot;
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
    sprite->hFlip = nearSide;
    if (sprite->sAge < CLOUD_FADE_STEPS * CLOUD_FADE_FRAMES)
    {
        sprite->sAge++;
        // the first wisp's head redraws their tiles as they fade in
        if (sprite->sWisp == 0 && sprite->sPiece == 0
         && sCloudLevel[battler] != min(sprite->sAge / CLOUD_FADE_FRAMES, CLOUD_FADE_STEPS - 1))
            DrawCloudTiles(battler, min(sprite->sAge / CLOUD_FADE_FRAMES, CLOUD_FADE_STEPS - 1));
    }
    sprite->oam.tileNum = sprite->sheetTileStart + sPieceTile[sprite->sPiece];                   // the near side travels left (the art faces right)

    // in front of the Pokémon on the near side, behind it on the far side; its head over its own trail
    if (nearSide)
        sprite->subpriority = max(mon->subpriority - CLOUD_PIECES + sprite->sPiece, 0);
    else
        sprite->subpriority = min(mon->subpriority + 1 + sprite->sPiece, 255);
    sprite->oam.priority = mon->oam.priority;
    slot = CloudPaletteSlot();   // (one palette for both sides: the battle has few to spare)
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

// Draws a battler's cloud tiles with (step+1)/4 of each 4x4 block of their pixels (an ordered dither)
static void DrawCloudTiles(u32 battler, u32 step)
{
    static ALIGNED(4) u8 gfx[sizeof(sDynamaxCloudGfx)];
    const u8 *src = (const u8 *)sDynamaxCloudGfx;
    u32 i, x, y, lo, hi, tileStart = GetSpriteTileStartByTag(TAG_DYNAMAX_CLOUD_TILES + battler);

    if (tileStart == 0xFFFF)
        return;
    for (i = 0; i < sizeof(sDynamaxCloudGfx); i++)
    {
        y = (i % TILE_SIZE_4BPP) / 4;          // the row in its tile; each byte is two pixels
        x = (i % 4) * 2;
        lo = src[i] & 0xF;
        hi = src[i] >> 4;
        if (sBayer4[y & 3][x & 3] >= (step + 1) * 4)
            lo = 0;
        if (sBayer4[y & 3][(x + 1) & 3] >= (step + 1) * 4)
            hi = 0;
        if (lo)
            lo += 4;   // (DYNAMAX_CLOUD_COLORS)
        if (hi)
            hi += 4;
        gfx[i] = lo | (hi << 4);
    }
    CpuCopy16(gfx, (void *)(OBJ_VRAM0 + tileStart * TILE_SIZE_4BPP), sizeof(gfx));
    sCloudLevel[battler] = step;
}

static void MakeClouds(u32 battler)
{
    u32 wisp, piece, spriteId;

    if (IndexOfSpriteTileTag(TAG_DYNAMAX_CLOUD_TILES + battler) == 0xFF)
    {
        struct SpriteSheet sheet = {sDynamaxCloudGfx, sizeof(sDynamaxCloudGfx), TAG_DYNAMAX_CLOUD_TILES + battler};
        if (LoadSpriteSheet(&sheet) == 0)
            return;
    }
    DrawCloudTiles(battler, 0);   // (they fade in)
    sCloudTemplates[battler][0] = sCloudTemplate_Head;
    sCloudTemplates[battler][1] = sCloudTemplate_Trail;
    sCloudTemplates[battler][0].tileTag = sCloudTemplates[battler][1].tileTag = TAG_DYNAMAX_CLOUD_TILES + battler;
    if (CloudPaletteSlot() == 0xFF)
        return;

    for (wisp = 0; wisp < CLOUD_WISPS; wisp++)
    {
        for (piece = 0; piece < CLOUD_PIECES; piece++)
        {
            spriteId = CreateSprite(&sCloudTemplates[battler][piece == 0 ? 0 : 1], 0, 0, 0);
            if (spriteId == MAX_SPRITES)
                return;
            gSprites[spriteId].sOwner = battler;
            gSprites[spriteId].sWisp = wisp;
            gSprites[spriteId].sPiece = piece;
            gSprites[spriteId].animBeginning = FALSE;   // (its tiles are its own: SpriteCB_DynamaxCloud)
            gSprites[spriteId].animEnded = TRUE;
            gSprites[spriteId].animPaused = TRUE;       // (or the dummy animation puts the sheet's first tile back)
            SpriteCB_DynamaxCloud(&gSprites[spriteId]);   // (in place before it's first drawn)
        }
    }
}

// Its Dynamax growth animation has started (AnimTask_DynamaxGrowth): the clouds come once it's over
void NoteDynamaxGrowth(u32 battler)
{
    if (battler < MAX_BATTLERS_COUNT && sCloudState[battler] == CLOUDS_WAIT_GROWTH)
        sCloudState[battler] = CLOUDS_SETTLE, sCloudWait[battler] = 0;
}

// Sprites the Dynamax clouds need kept free (the Shadow aura's wisps leave them room)
u32 GetDynamaxCloudSpritesNeeded(void)
{
    u32 battler, n = 0;

    if (gBattleSpritesDataPtr == NULL)
        return 0;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (IsBattlerAlive(battler) && IsGimmickActive(battler, GIMMICK_DYNAMAX))
            n += CLOUD_WISPS * CLOUD_PIECES;
    }
    return n;
}

void UpdateDynamaxClouds(void)
{
    u32 battler, inUse;

    sCloudTimer++;
    for (battler = 0; battler < MAX_BATTLERS_COUNT; battler++)
    {
        bool32 shown;

        if (gBattleSpritesDataPtr == NULL || battler >= gBattlersCount || !IsBattlerAlive(battler)
         || !IsGimmickActive(battler, GIMMICK_DYNAMAX))
        {
            sCloudState[battler] = CLOUDS_WAIT_GROWTH;
            sCloudWait[battler] = 0;
            if (IndexOfSpriteTileTag(TAG_DYNAMAX_CLOUD_TILES + battler) != 0xFF && CountClouds(battler, &inUse) == 0)
            {
                FreeSpriteTilesByTag(TAG_DYNAMAX_CLOUD_TILES + battler);   // (its clouds are gone)
                if (GetDynamaxCloudSpritesNeeded() == 0)
                    FreeSpritePaletteByTag(TAG_DYNAMAX_CLOUD);
            }
            continue;
        }
        shown = ShouldShowClouds(battler);
        switch (sCloudState[battler])
        {
        case CLOUDS_WAIT_GROWTH:
            if (++sCloudWait[battler] > CLOUD_GIVE_UP)
                sCloudState[battler] = CLOUDS_SETTLE, sCloudWait[battler] = 0;   // (come anyway)
            break;
        case CLOUDS_SETTLE:
            // its growth animation is over
            if (shown && !gAnimScriptActive)
                sCloudWait[battler]++;
            else
                sCloudWait[battler] = 0;
            if (sCloudWait[battler] >= CLOUD_SETTLE)
                sCloudState[battler] = CLOUDS_READY;
            break;
        default:
            if (shown
             && CountClouds(battler, &inUse) == 0
             && inUse + CLOUD_WISPS * CLOUD_PIECES <= MAX_SPRITES - CLOUD_SPARE_SPRITES)
                MakeClouds(battler);
            break;
        }
    }
}
