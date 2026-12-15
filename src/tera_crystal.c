// Pokémon World: a Terastallized Pokémon looks made of crystal in battle. An overlay sprite lies over its
// own: a copy of its picture, redrawn every frame from what's on screen, keeping its light and dark but in
// its Tera Type's colours, cut into triangular facets, some with a bright seam, and a glint that sweeps across the
// facets band by band. UpdateTeraCrystal runs every frame in battle (BattleMainCB2). Nothing's tracked:
// each overlay follows its Pokémon's sprite and goes when it isn't Terastallized (or isn't shown).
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
#define GLINT_SPEED  3    // the glint's sweep (1/256 of a turn a frame)
#define GLINT_GAP    40   // how far behind each band of facets lights up after the one before it

// its palette: 0 clear, 1 outline, then three bands of facets (for the glint) of four shades each
#define PAL_OUTLINE  1
#define PAL_FACETS   2
#define SHADES       4
#define BANDS        3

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
    u32 tera = GetTeraTypeRGB(GetBattlerTeraType(battler)), band, shade, pal[16] = {0};
    static const u8 sShadeDark[SHADES] = {7, 3, 0, 0};    // towards black, /16
    static const u8 sShadeLight[SHADES] = {0, 0, 4, 10};  // then towards white

    pal[PAL_OUTLINE] = Blend(tera, RGB_BLACK, 12);
    for (band = 0; band < BANDS; band++)
    {
        s32 glint = Sin((sCrystalTimer * GLINT_SPEED - band * GLINT_GAP) & 0xFF, 16);   // -16..16; lit when > 0
        for (shade = 0; shade < SHADES; shade++)
        {
            u32 c = Blend(Blend(tera, RGB_BLACK, sShadeDark[shade]), RGB_WHITE, sShadeLight[shade]);
            if (glint > 8)
                c = Blend(c, RGB_WHITE, (glint - 8) * 3 / 2);   // up to 12/16 white at the glint's peak
            pal[PAL_FACETS + band * SHADES + shade] = c;
        }
    }
    for (shade = 0; shade < 16; shade++)
    {
        gPlttBufferUnfaded[OBJ_PLTT_ID(paletteNum) + shade] = pal[shade];
        if (!gPaletteFade.active)
            gPlttBufferFaded[OBJ_PLTT_ID(paletteNum) + shade] = pal[shade];
    }
}

// the facet a pixel's in: its shade (0 or 1 on the picture's own), its band, and whether it's on an edge
static void GetFacet(s32 x, s32 y, s32 *shade, u32 *band, bool32 *edge)
{
    s32 row = y / FACET_H, shift = (row & 1) * (FACET_W / 2);
    s32 col = (x + shift) / FACET_W, lx = (x + shift) % FACET_W, ly = y % FACET_H;
    bool32 flip = (col + row) & 1;
    s32 d = flip ? (FACET_W - lx) * FACET_H - ly * FACET_W : lx * FACET_H - ly * FACET_W;   // which side of its diagonal
    u32 id = (row * 32 + col) * 2 + (d > 0), hash = (id * 2654435761u) >> 24;

    *shade = (hash % 3 == 0);   // a third of them a little lighter: the rest keep the picture's own shading
    *band = ((col + row) / 2) % BANDS;
    *edge = (hash & 8) && d > -FACET_H / 2 && d < FACET_H / 2;   // a glinting seam along half their diagonals
}

// redraw the overlay's tiles from its Pokémon's picture as it is in VRAM now
static void DrawCrystal(struct Sprite *sprite, struct Sprite *mon)
{
    u32 w = gOamDimensions[mon->oam.shape][mon->oam.size].width;
    u32 h = gOamDimensions[mon->oam.shape][mon->oam.size].height;
    const u8 *src = (const u8 *)(OBJ_VRAM0 + mon->oam.tileNum * TILE_SIZE_4BPP);
    u8 *dst = (u8 *)(OBJ_VRAM0 + sprite->oam.tileNum * TILE_SIZE_4BPP);
    u8 map[16];
    u32 i, t, tilesW = w / 8;
    const u16 *monPal = &gPlttBufferUnfaded[OBJ_PLTT_ID(mon->oam.paletteNum)];

    // each of its colours' brightness: 0..3, or its outline
    for (i = 1; i < 16; i++)
    {
        u32 lum = (GET_R(monPal[i]) * 3 + GET_G(monPal[i]) * 6 + GET_B(monPal[i])) / 10;   // 0..31
        map[i] = lum < 5 ? 0xFF : min(lum * SHADES / 26, SHADES - 1);
    }
    for (t = 0; t < tilesW * (h / 8); t++)
    {
        u32 tx = (t % tilesW) * 8, ty = (t / tilesW) * 8;
        for (i = 0; i < TILE_SIZE_4BPP; i++)
        {
            u32 b = src[t * TILE_SIZE_4BPP + i], out = 0, half;
            for (half = 0; half < 2; half++)
            {
                u32 p = (b >> (half * 4)) & 0xF, q;
                if (p == 0)
                    q = 0;
                else if (map[p] == 0xFF)
                    q = PAL_OUTLINE;
                else
                {
                    s32 shade;
                    u32 band;
                    bool32 edge;
                    GetFacet(tx + (i % 4) * 2 + half, ty + i / 4, &shade, &band, &edge);
                    shade = edge ? SHADES - 1 : min(max((s32)map[p] + shade, 0), SHADES - 2);
                    q = PAL_FACETS + band * SHADES + shade;
                }
                out |= q << (half * 4);
            }
            dst[t * TILE_SIZE_4BPP + i] = out;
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
    DrawCrystal(sprite, mon);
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
