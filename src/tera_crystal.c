// Pokémon World: a Terastallized Pokémon looks like a gem in battle. An overlay sprite lies over its own: a
// copy of its picture, redrawn every frame from what's on screen, in seven shades of its Tera Type's colour
// (its own light and dark kept, its outline darkest), cut into triangular facets (some lighter, some with a
// glinting seam), with a thin glint sweeping across it and a few sparkles twinkling on its seams. A Stellar
// Tera is a rainbow gem instead: diagonal bands of six colours drifting across it.
// UpdateTeraCrystal runs every frame in battle (BattleMainCB2). Nothing's tracked: each overlay follows its
// Pokémon's sprite and goes when it isn't Terastallized (or isn't shown).
#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_gimmick.h"
#include "battle_terastal.h"
#include "main.h"
#include "palette.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"

#define TAG_TERA_CRYSTAL   0x5A90   // + the battler (its tiles and its palette)

#define FACET_W      16   // the facets: a lattice of triangles this wide and tall
#define FACET_H      12
#define GLINT_SPEED  3    // the glint (a diagonal line) moves this many pixels a frame
#define GLINT_REST   92   // and travels this much further off the picture before it comes round again
#define SPARKLES     6

// its palette: 0 clear, 1-7 the gem's shades from dark (its outline) to light (seams and the glint), 8 white
#define PAL_RAMP     1
#define SHADES       7
#define PAL_WHITE    (PAL_RAMP + SHADES)

// a Stellar Tera's palette: 1 its outline, then six colours (each a shade and a lighter one), a near-white
// for seams and the glint, and white
#define STELLAR_HUES       6
#define PAL_STELLAR_HUES   2
#define PAL_STELLAR_SHINE  (PAL_STELLAR_HUES + STELLAR_HUES * 2)
#define PAL_STELLAR_WHITE  (PAL_STELLAR_SHINE + 1)
#define STELLAR_BAND       8   // each colour's band this wide (diagonally)
#define STELLAR_DRIFT      5   // and they drift a pixel every this many frames

static const u16 sStellarHues[STELLAR_HUES] =
{
    RGB(31, 9, 11), RGB(31, 24, 5), RGB(9, 27, 9), RGB(7, 26, 30), RGB(10, 13, 31), RGB(26, 9, 30),
};

static const u8 sZeroTiles[96 * 96 / 2];   // (to allocate the overlay's tiles; drawn into VRAM after)

static void SpriteCB_TeraCrystal(struct Sprite *sprite);

#define sOwner data[0]

static u16 sCrystalTimer;

static bool32 ShouldShowCrystal(u32 battler)
{
    u32 spriteId = gBattlerSpriteIds[battler];

    return gBattleSpritesDataPtr != NULL
        && battler < gBattlersCount
        && spriteId < MAX_SPRITES
        && IsBattlerAlive(battler)
        && GetActiveGimmick(battler) == GIMMICK_TERA
        && gSprites[spriteId].inUse
        && !gBattleSpritesDataPtr->battlerData[battler].invisible
        // its own Pokémon's sprite, not one that's taken over a sprite slot it no longer uses
        && gSprites[spriteId].template == &gMultiuseSpriteTemplate
        && gSprites[spriteId].oam.paletteNum == battler;
}

static u32 Blend(u32 c, u32 to, u32 n)   // c moved n/16 of the way to `to`
{
    s32 r = GET_R(c) + (GET_R(to) - GET_R(c)) * (s32)n / 16;
    s32 g = GET_G(c) + (GET_G(to) - GET_G(c)) * (s32)n / 16;
    s32 b = GET_B(c) + (GET_B(to) - GET_B(c)) * (s32)n / 16;
    return RGB(r, g, b);
}

static void SetCrystalPalette(u32 battler, u32 paletteNum)
{
    u32 tera = GetTeraTypeRGB(GetBattlerTeraType(battler)), i, pal[16] = {0};
    static const u8 sDark[SHADES]  = {12, 8, 4, 0, 0, 0, 0};    // towards black, /16
    static const u8 sLight[SHADES] = {0, 0, 0, 0, 4, 8, 12};    // towards white

    if (GetBattlerTeraType(battler) == TYPE_STELLAR)
    {
        pal[PAL_RAMP] = RGB(5, 4, 10);
        for (i = 0; i < STELLAR_HUES; i++)
        {
            pal[PAL_STELLAR_HUES + i * 2] = sStellarHues[i];
            pal[PAL_STELLAR_HUES + i * 2 + 1] = Blend(sStellarHues[i], RGB_WHITE, 8);
        }
        pal[PAL_STELLAR_SHINE] = RGB(28, 30, 31);
        pal[PAL_STELLAR_WHITE] = RGB_WHITE;
    }
    else
    {
        for (i = 0; i < SHADES; i++)
            pal[PAL_RAMP + i] = Blend(Blend(tera, RGB_BLACK, sDark[i]), RGB_WHITE, sLight[i]);
        pal[PAL_WHITE] = RGB_WHITE;
    }
    for (i = 0; i < 16; i++)
    {
        gPlttBufferUnfaded[OBJ_PLTT_ID(paletteNum) + i] = pal[i];
        if (!gPaletteFade.active)
            gPlttBufferFaded[OBJ_PLTT_ID(paletteNum) + i] = pal[i];
    }
}

// the facet a pixel's in: whether it's a lighter one, and whether the pixel's on a glinting seam
static void GetFacet(s32 x, s32 y, bool32 *lighter, bool32 *seam)
{
    s32 row = y / FACET_H, shift = (row & 1) * (FACET_W / 2);
    s32 col = (x + shift) / FACET_W, lx = (x + shift) % FACET_W, ly = y % FACET_H;
    bool32 flip = (col + row) & 1;
    s32 d = flip ? (FACET_W - lx) * FACET_H - ly * FACET_W : lx * FACET_H - ly * FACET_W;   // which side of its diagonal
    u32 id = (row * 32 + col) * 2 + (d > 0), hash = (id * 2654435761u) >> 24;

    *lighter = (hash % 3 == 0);
    *seam = (hash & 8) && d > -FACET_H / 2 && d < FACET_H / 2;   // along half their diagonals
}

// (a 4bpp picture's pixel, its tiles in rows of tilesW)
static inline u8 *PixelByte(u8 *tiles, u32 tilesW, u32 x, u32 y)
{
    return &tiles[((y / 8) * tilesW + x / 8) * TILE_SIZE_4BPP + (y % 8) * 4 + (x % 8) / 2];
}

static u32 GetPixel(const u8 *tiles, u32 tilesW, u32 x, u32 y)
{
    return (*PixelByte((u8 *)tiles, tilesW, x, y) >> ((x & 1) * 4)) & 0xF;
}

static void SetPixel(u8 *tiles, u32 tilesW, u32 x, u32 y, u32 c)
{
    u8 *b = PixelByte(tiles, tilesW, x, y);
    *b = (*b & ~(0xF << ((x & 1) * 4))) | (c << ((x & 1) * 4));
}

// redraw the overlay's tiles from its Pokémon's picture as it is in VRAM now
static void DrawCrystal(struct Sprite *sprite, struct Sprite *mon, u32 battler)
{
    u32 w = gOamDimensions[mon->oam.shape][mon->oam.size].width;
    u32 h = gOamDimensions[mon->oam.shape][mon->oam.size].height;
    const u8 *src = (const u8 *)(OBJ_VRAM0 + mon->oam.tileNum * TILE_SIZE_4BPP);
    u8 *dst = (u8 *)(OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP);
    const u16 *monPal = &gPlttBufferUnfaded[OBJ_PLTT_ID(mon->oam.paletteNum)];
    u32 tera = GetTeraTypeRGB(GetBattlerTeraType(battler));
    s32 glint = (s32)((sCrystalTimer * GLINT_SPEED) % (w + h + GLINT_REST)) - 50;
    u32 i, x, y, tilesW = w / 8, nSparkles = 0;
    u8 shadeOf[16], sparkleX[SPARKLES], sparkleY[SPARKLES];
    bool32 stellar = (GetBattlerTeraType(battler) == TYPE_STELLAR);
    u32 white = stellar ? PAL_STELLAR_WHITE : PAL_WHITE;
    u32 drift = sCrystalTimer / STELLAR_DRIFT;

    // each of its colours' brightness, from its colour before the Tera tint (half its Tera colour) was put on it
    for (i = 1; i < 16; i++)
    {
        s32 r = min(max(2 * (s32)GET_R(monPal[i]) - (s32)GET_R(tera), 0), 31);
        s32 g = min(max(2 * (s32)GET_G(monPal[i]) - (s32)GET_G(tera), 0), 31);
        s32 b = min(max(2 * (s32)GET_B(monPal[i]) - (s32)GET_B(tera), 0), 31);
        u32 lum = (r * 3 + g * 6 + b) / 10;   // 0..31
        shadeOf[i] = lum < 5 ? 0 : 1 + min(lum * 5 / 28, 4);   // 0 its outline, 1-5 its shading
    }
    for (y = 0; y < h; y++)
    {
        for (x = 0; x < w; x++)
        {
            u32 p = GetPixel(src, tilesW, x, y), k;
            bool32 lighter, seam;
            s32 u;

            if (p == 0)
            {
                SetPixel(dst, tilesW, x, y, 0);
                continue;
            }
            GetFacet(x, y, &lighter, &seam);
            if (seam && nSparkles < SPARKLES && (x * 7 + y * 13) % 41 == 0)
            {
                sparkleX[nSparkles] = x;
                sparkleY[nSparkles++] = y;
            }
            k = shadeOf[p];
            if (k != 0)
            {
                k = min(k + lighter, 5);
                if (seam)
                    k = SHADES - 1;
                u = (s32)(x + y) - glint;
                if (u >= -1 && u <= 1)
                    k = SHADES - 1;
                else if (u >= -3 && u <= 3)
                    k = min(k + 2, SHADES - 1);
            }
            if (!stellar || k == 0)
                SetPixel(dst, tilesW, x, y, PAL_RAMP + k);
            else if (k == SHADES - 1)
                SetPixel(dst, tilesW, x, y, PAL_STELLAR_SHINE);
            else   // its colour band, lighter where it's light
                SetPixel(dst, tilesW, x, y, PAL_STELLAR_HUES + (((x + y + drift) / STELLAR_BAND) % STELLAR_HUES) * 2 + (k >= 4));
        }
    }
    // the sparkles: little crosses growing and shrinking, each in its own time
    for (i = 0; i < nSparkles; i++)
    {
        s32 size = Sin((sCrystalTimer * 4 + i * 43) & 0xFF, 3), d;
        for (d = -size + 1; d < size; d++)
        {
            if (sparkleX[i] + d >= 0 && sparkleX[i] + d < (s32)w && GetPixel(src, tilesW, sparkleX[i] + d, sparkleY[i]))
                SetPixel(dst, tilesW, sparkleX[i] + d, sparkleY[i], white);
            if (sparkleY[i] + d >= 0 && sparkleY[i] + d < (s32)h && GetPixel(src, tilesW, sparkleX[i], sparkleY[i] + d))
                SetPixel(dst, tilesW, sparkleX[i], sparkleY[i] + d, white);
        }
    }
}

static void SpriteCB_TeraCrystal(struct Sprite *sprite)
{
    u32 battler = sprite->sOwner;
    struct Sprite *mon;

    if (!ShouldShowCrystal(battler))
    {
        FreeSpriteTilesByTag(TAG_TERA_CRYSTAL + battler);
        FreeSpritePaletteByTag(TAG_TERA_CRYSTAL + battler);
        DestroySprite(sprite);
        return;
    }
    mon = &gSprites[gBattlerSpriteIds[battler]];
    if (mon->oam.shape != sprite->oam.shape || mon->oam.size != sprite->oam.size)
    {
        // its picture changed size (a form change): start again with the right size
        FreeSpriteTilesByTag(TAG_TERA_CRYSTAL + battler);
        FreeSpritePaletteByTag(TAG_TERA_CRYSTAL + battler);
        DestroySprite(sprite);
        return;
    }
    sprite->x = mon->x;
    sprite->y = mon->y;
    sprite->x2 = mon->x2;
    sprite->y2 = mon->y2;
    sprite->centerToCornerVecX = mon->centerToCornerVecX;
    sprite->centerToCornerVecY = mon->centerToCornerVecY;
    sprite->invisible = mon->invisible;
    sprite->hFlip = mon->hFlip;
    sprite->vFlip = mon->vFlip;
    sprite->oam.affineMode = mon->oam.affineMode;   // sharing its matrix (its size and turns), not changing it
    sprite->oam.matrixNum = mon->oam.matrixNum;
    sprite->oam.priority = mon->oam.priority;
    sprite->subpriority = max(mon->subpriority, 1) - 1;
    sprite->coordOffsetEnabled = mon->coordOffsetEnabled;
    DrawCrystal(sprite, mon, battler);
    SetCrystalPalette(battler, sprite->oam.paletteNum);
}

static u32 CountCrystals(u32 battler)
{
    u32 i, n = 0;

    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (gSprites[i].inUse && gSprites[i].callback == SpriteCB_TeraCrystal && gSprites[i].sOwner == battler)
            n++;
    }
    return n;
}

static void MakeCrystal(u32 battler)
{
    struct Sprite *mon = &gSprites[gBattlerSpriteIds[battler]];
    u32 w = gOamDimensions[mon->oam.shape][mon->oam.size].width;
    u32 h = gOamDimensions[mon->oam.shape][mon->oam.size].height;
    struct SpriteSheet sheet = {sZeroTiles, w * h / 2, TAG_TERA_CRYSTAL + battler};
    struct SpritePalette palette = {NULL, TAG_TERA_CRYSTAL + battler};
    static const u16 sBlack[16] = {0};
    // (kept: a sprite keeps pointing at its template)
    static struct OamData sOams[MAX_BATTLERS_COUNT];
    static struct SpriteTemplate sTemplates[MAX_BATTLERS_COUNT];
    struct OamData *oam = &sOams[battler];
    struct SpriteTemplate *templ = &sTemplates[battler];
    const struct SpriteTemplate template =
    {
        .tileTag = TAG_TERA_CRYSTAL + battler,
        .paletteTag = TAG_TERA_CRYSTAL + battler,
        .oam = oam,
        .anims = gDummySpriteAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_TeraCrystal,
    };
    u32 spriteId;

    if (w * h / 2 > sizeof(sZeroTiles))
        return;
    *oam = mon->oam;
    oam->affineMode = ST_OAM_AFFINE_OFF;
    oam->objMode = ST_OAM_OBJ_NORMAL;
    oam->mosaic = FALSE;
    *templ = template;
    palette.data = sBlack;
    if (IndexOfSpriteTileTag(sheet.tag) == 0xFF && LoadSpriteSheet(&sheet) == 0)
        return;
    if (IndexOfSpritePaletteTag(palette.tag) == 0xFF && LoadSpritePalette(&palette) == 0xFF)
    {
        FreeSpriteTilesByTag(sheet.tag);
        return;
    }
    spriteId = CreateSprite(templ, mon->x, mon->y, 0);
    if (spriteId == MAX_SPRITES)
    {
        FreeSpriteTilesByTag(sheet.tag);
        FreeSpritePaletteByTag(palette.tag);
        return;
    }
    gSprites[spriteId].sOwner = battler;
    gSprites[spriteId].affineAnimPaused = TRUE;   // (it borrows its Pokémon's matrix: never animate it)
    SpriteCB_TeraCrystal(&gSprites[spriteId]);    // (in place before it's first drawn)
}

void UpdateTeraCrystal(void)
{
    u32 battler;

    sCrystalTimer++;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (ShouldShowCrystal(battler) && CountCrystals(battler) == 0)
            MakeCrystal(battler);
    }
}
