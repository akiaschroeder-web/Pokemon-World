// Pokémon World: Shadow Pokémon's look in battle: dark purple wisps rising all over and around the
// Pokémon's sprite, almost engulfing it (include/shadow_pokemon.h). The ones in front of it are drawn as a
// checkerboard so the Pokémon shows through (the GBA can't blend one sprite over another); the ones behind
// are solid. Drawn in code, so there are no Shadow sprites to make. UpdateShadowAura runs every frame in
// battle (BattleMainCB2).
#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "main.h"
#include "random.h"
#include "shadow_pokemon.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"

#define TAG_SHADOW_AURA 0x5A0D

#define AURA_MAX_WISPS    22   // at once, per Pokémon (one new one a frame up to this)
#define AURA_SPARE_SPRITES 20  // sprites always left free for the battle's own (healthboxes, animations)
#define AURA_RADIUS_X     24   // the area they start in, around the middle of the sprite
#define AURA_RADIUS_Y     24

// a soft dot shrinking away, in four frames, solid (behind the Pokémon) then as a checkerboard (in front)
// (8x8, 4bpp: 1 dark edge, 2 purple, 3 light core)
static const u32 sAuraGfx[] =
{
    0x00111100, 0x01222210, 0x12233221, 0x12333321, 0x12333321, 0x12233221, 0x01222210, 0x00111100,
    0x00000000, 0x00111100, 0x01222210, 0x01233210, 0x01233210, 0x01222210, 0x00111100, 0x00000000,
    0x00000000, 0x00000000, 0x00011000, 0x00122100, 0x00122100, 0x00011000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00011000, 0x00000000, 0x00000000, 0x00000000,
    0x00010100, 0x00202010, 0x02030201, 0x10303020, 0x02030301, 0x10203020, 0x01020200, 0x00101000,
    0x00000000, 0x00101000, 0x01020200, 0x00203010, 0x01030200, 0x00202010, 0x00010100, 0x00000000,
    0x00000000, 0x00000000, 0x00010000, 0x00102000, 0x00020100, 0x00001000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00001000, 0x00010000, 0x00000000, 0x00000000, 0x00000000,
};

static const u16 sAuraPal[16] =
{
    RGB(0, 0, 0), RGB(7, 0, 11), RGB(13, 2, 20), RGB(20, 9, 28),
};

static const struct SpriteSheet sAuraSheet = {sAuraGfx, sizeof(sAuraGfx), TAG_SHADOW_AURA};
static const struct SpritePalette sAuraPalette = {sAuraPal, TAG_SHADOW_AURA};

static const struct OamData sAuraOam =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8),
};

static const union AnimCmd sAuraAnimSolid[] =
{
    ANIMCMD_FRAME(0, 16),
    ANIMCMD_FRAME(1, 12),
    ANIMCMD_FRAME(2, 9),
    ANIMCMD_FRAME(3, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnimDithered[] =
{
    ANIMCMD_FRAME(4, 16),
    ANIMCMD_FRAME(5, 12),
    ANIMCMD_FRAME(6, 9),
    ANIMCMD_FRAME(7, 7),
    ANIMCMD_END,
};
static const union AnimCmd *const sAuraAnims[] = {sAuraAnimSolid, sAuraAnimDithered};

static void SpriteCB_AuraWisp(struct Sprite *sprite);

static const struct SpriteTemplate sAuraTemplate =
{
    .tileTag = TAG_SHADOW_AURA,
    .paletteTag = TAG_SHADOW_AURA,
    .oam = &sAuraOam,
    .anims = sAuraAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_AuraWisp,
};

#define sTimer   data[0]
#define sPhase   data[1]
#define sBattler data[2]


static void SpriteCB_AuraWisp(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        DestroySprite(sprite);
        return;
    }
    sprite->sTimer++;
    if (sprite->sTimer % 2 == 0)
        sprite->y2--;                                      // rises
    sprite->x2 = Sin((sprite->sPhase + sprite->sTimer * 8) & 0xFF, 2);   // and sways a little
}

static bool32 ShouldShowAura(u32 battler)
{
    u32 spriteId = gBattlerSpriteIds[battler];

    return gBattleSpritesDataPtr != NULL
        && spriteId < MAX_SPRITES
        && IsBattlerAlive(battler)
        && IsMonShadow(GetBattlerMon(battler))
        && gSprites[spriteId].inUse
        && !gSprites[spriteId].invisible
        && !gBattleSpritesDataPtr->battlerData[battler].invisible;
}

static void SpawnWisp(u32 battler)
{
    struct Sprite *mon = &gSprites[gBattlerSpriteIds[battler]];
    u32 angle = Random() & 0xFF, spriteId;
    u32 reach = 40 + Random() % 61;   // percent of the way out: all over the Pokémon, not just around it
    bool32 inFront = Random() & 1;
    s32 x = mon->x + mon->x2 + Cos(angle, AURA_RADIUS_X * reach / 100);
    s32 y = mon->y + mon->y2 + 8 + Sin(angle, AURA_RADIUS_Y * reach / 100);

    if (IndexOfSpriteTileTag(TAG_SHADOW_AURA) == 0xFF && LoadSpriteSheet(&sAuraSheet) == 0)
        return;
    if (IndexOfSpritePaletteTag(TAG_SHADOW_AURA) == 0xFF && LoadSpritePalette(&sAuraPalette) == 0xFF)
        return;   // no palette slot free just now

    // half in front of the Pokémon (checkerboard, so it shows through), half behind it (solid)
    spriteId = CreateSprite(&sAuraTemplate, x, y, inFront ? mon->subpriority - 1 : mon->subpriority + 1);
    if (spriteId == MAX_SPRITES)
        return;
    StartSpriteAnim(&gSprites[spriteId], inFront ? 1 : 0);
    gSprites[spriteId].oam.priority = mon->oam.priority;
    gSprites[spriteId].sBattler = battler;
    gSprites[spriteId].sPhase = Random() & 0xFF;
}

// (counted, not tracked: the bag and party screens clear every sprite)
static u32 CountWisps(u32 battler, u32 *inUse)
{
    u32 i, n = 0;

    *inUse = 0;
    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse)
            continue;
        (*inUse)++;
        if (gSprites[i].callback == SpriteCB_AuraWisp && gSprites[i].sBattler == battler)
            n++;
    }
    return n;
}

void UpdateShadowAura(void)
{
    u32 battler;

    for (battler = 0; battler < gBattlersCount; battler++)
    {
        u32 inUse;
        if (ShouldShowAura(battler) && CountWisps(battler, &inUse) < AURA_MAX_WISPS
         && inUse < MAX_SPRITES - AURA_SPARE_SPRITES)
            SpawnWisp(battler);
    }
}
