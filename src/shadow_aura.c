// Pokémon World: Shadow Pokémon's look in battle: dark purple wisps rising all over and around the
// Pokémon's sprite, almost engulfing it (include/shadow_pokemon.h). The ones in front of it are drawn as a
// checkerboard so the Pokémon shows through (the GBA can't blend one sprite over another); the ones behind
// are solid. Drawn in code, so there are no Shadow sprites to make. UpdateShadowAura runs every frame in
// battle (BattleMainCB2).
#include "global.h"
#include "battle_dynamax.h"
#include "battle.h"
#include "battle_anim.h"
#include "event_object_movement.h"
#include "main.h"
#include "palette.h"
#include "random.h"
#include "shadow_pokemon.h"
#include "sprite.h"
#include "trig.h"
#include "constants/rgb.h"

#define TAG_SHADOW_AURA       0x5A0D
#define TAG_SHADOW_AURA_SMALL 0x5A0E
#define TAG_SHADOW_AURA_REVERSE 0x5A0F   // (palettes only)
#define TAG_SHADOW_AURA_READY   0x5A10

// Their colours tell its state: dark purple, a violent pinkish red in Reverse Mode, and fading between
// the purple and white when the door to its heart is ready to open (its gauge is empty)
enum AuraMode
{
    AURA_NORMAL,
    AURA_REVERSE,
    AURA_READY,
    AURA_MODE_COUNT,
};

#define AURA_MAX_WISPS    30   // sprites at once, per Pokémon (one new one a frame up to this); each is a
                               // cluster of three or four wisps
#define AURA_SPARE_SPRITES 32  // sprites always left free for the battle's own (healthboxes, animations)
#define AURA_RADIUS_X     24   // the area they start in, around the middle of the sprite
#define AURA_RADIUS_Y     24

// clusters of three or four soft dots (16x16, three layouts) shrinking away in four frames, solid (behind
// the Pokémon) then as a checkerboard (in front). 4bpp: 1 dark edge, 2 purple, 3 light core.
// Frame n is at tile n * 4.
static const u32 sAuraGfx[] =
{
    0x00111100, 0x01222210, 0x12233221, 0x12333321, 0x12333321, 0x12233221, 0x01222210, 0x00111100,
    0x00000000, 0x00000000, 0x00000000, 0x00011110, 0x00122221, 0x00123321, 0x00123321, 0x00122221,
    0x00000000, 0x01100000, 0x12210000, 0x12210000, 0x01100000, 0x00000000, 0x00000000, 0x00000000,
    0x00011110, 0x00111100, 0x01222210, 0x01233210, 0x01233210, 0x01222210, 0x00111100, 0x00000000,
    0x00000000, 0x00111100, 0x01222210, 0x01233210, 0x01233210, 0x01222210, 0x00111100, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00001100, 0x00012210, 0x00012210, 0x00001100,
    0x00000000, 0x00000000, 0x01100000, 0x01100000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00011000, 0x00122100, 0x00122100, 0x00011000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00011000, 0x00122100, 0x00122100, 0x00011000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00001100, 0x00001100, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00011000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00011000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x10000000, 0x10000000, 0x10111100, 0x11222210, 0x12233221, 0x12333321,
    0x00000000, 0x00001111, 0x00012222, 0x00012332, 0x00012332, 0x00012222, 0x00001111, 0x00011110,
    0x12333321, 0x12233221, 0x11222210, 0x10111100, 0x11221000, 0x01221000, 0x00110000, 0x00000000,
    0x00122221, 0x01223322, 0x01233332, 0x01233332, 0x01223322, 0x00122221, 0x00011110, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00111100, 0x01222210, 0x01233210,
    0x00000000, 0x00000000, 0x00000110, 0x00001221, 0x00001221, 0x00000110, 0x00000000, 0x00000000,
    0x01233210, 0x01222210, 0x00111100, 0x00000000, 0x00110000, 0x00110000, 0x00000000, 0x00000000,
    0x00011110, 0x00122221, 0x00123321, 0x00123321, 0x00122221, 0x00011110, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00122100,
    0x00000000, 0x00000000, 0x00000000, 0x00000110, 0x00000110, 0x00000000, 0x00000000, 0x00000000,
    0x00122100, 0x00011000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00001100, 0x00012210, 0x00012210, 0x00001100, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00011000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00011000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00001100, 0x00001100, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x11000000, 0x22100000, 0x22100000, 0x11000000, 0x00000000, 0x00000000, 0x00011110,
    0x00000000, 0x00000000, 0x00000001, 0x00111101, 0x01222210, 0x12233221, 0x12333321, 0x12333321,
    0x00122221, 0x10123321, 0x21123321, 0x21122221, 0x21011110, 0x21000000, 0x10000000, 0x00000000,
    0x12233221, 0x01222211, 0x00111222, 0x00001233, 0x00001233, 0x00001222, 0x00000111, 0x00000000,
    0x00000000, 0x00000000, 0x11000000, 0x11000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00111100, 0x01222210, 0x01233210, 0x01233210,
    0x00001100, 0x00012210, 0x00012210, 0x10001100, 0x10000000, 0x00000000, 0x00000000, 0x00000000,
    0x01222210, 0x00111100, 0x00000011, 0x00000122, 0x00000122, 0x00000011, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00122100, 0x00122100,
    0x00000000, 0x00001100, 0x00001100, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00011000, 0x00000000, 0x00000000, 0x00000011, 0x00000011, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00011000, 0x00011000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00010100, 0x00202010, 0x02030201, 0x10303020, 0x02030301, 0x10203020, 0x01020200, 0x00101000,
    0x00000000, 0x00000000, 0x00000000, 0x00001010, 0x00020201, 0x00103020, 0x00020301, 0x00102020,
    0x00000000, 0x00100000, 0x02010000, 0x10200000, 0x01000000, 0x00000000, 0x00000000, 0x00000000,
    0x00010100, 0x00101000, 0x01020200, 0x00203010, 0x01030200, 0x00202010, 0x00010100, 0x00000000,
    0x00000000, 0x00101000, 0x01020200, 0x00203010, 0x01030200, 0x00202010, 0x00010100, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000100, 0x00002010, 0x00010200, 0x00001000,
    0x00000000, 0x00000000, 0x01000000, 0x00100000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00010000, 0x00102000, 0x00020100, 0x00001000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00010000, 0x00102000, 0x00020100, 0x00001000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00001000, 0x00000100, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00001000, 0x00010000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00001000, 0x00010000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x10000000, 0x00010100, 0x10202010, 0x02030201, 0x10303020,
    0x00000000, 0x00001010, 0x00010202, 0x00002030, 0x00010302, 0x00002020, 0x00000101, 0x00001010,
    0x02030301, 0x10203020, 0x01020200, 0x10101000, 0x01020000, 0x00201000, 0x00010000, 0x00000000,
    0x00020201, 0x00203020, 0x01030302, 0x00203030, 0x01020302, 0x00102020, 0x00010100, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00101000, 0x01020200, 0x00203010,
    0x00000000, 0x00000000, 0x00000100, 0x00001020, 0x00000201, 0x00000010, 0x00000000, 0x00000000,
    0x01030200, 0x00202010, 0x00010100, 0x00000000, 0x00010000, 0x00100000, 0x00000000, 0x00000000,
    0x00010100, 0x00102020, 0x00020301, 0x00103020, 0x00020201, 0x00001010, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00010000, 0x00102000,
    0x00000000, 0x00000000, 0x00000000, 0x00000010, 0x00000100, 0x00000000, 0x00000000, 0x00000000,
    0x00020100, 0x00001000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00001000, 0x00010200, 0x00002010, 0x00000100, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00001000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00010000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000100, 0x00001000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x10000000, 0x02000000, 0x20100000, 0x01000000, 0x00000000, 0x00000000, 0x00001010,
    0x00000000, 0x00000000, 0x00000001, 0x00101000, 0x01020200, 0x10203020, 0x02030301, 0x10303020,
    0x00020201, 0x10103020, 0x01020301, 0x20102020, 0x01010100, 0x20000000, 0x00000000, 0x00000000,
    0x02030201, 0x00202010, 0x00010202, 0x00001030, 0x00000203, 0x00001020, 0x00000101, 0x00000000,
    0x00000000, 0x00000000, 0x01000000, 0x10000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00010100, 0x00202010, 0x01030200, 0x00203010,
    0x00000100, 0x00002010, 0x00010200, 0x10001000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x01020200, 0x00101000, 0x00000001, 0x00000020, 0x00000102, 0x00000010, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00001000, 0x00020100, 0x00102000,
    0x00000000, 0x00001000, 0x00000100, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00010000, 0x00000000, 0x00000000, 0x00000010, 0x00000001, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00010000, 0x00001000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
};

static const u16 sAuraPal[16] =
{
    RGB(0, 0, 0), RGB(7, 0, 11), RGB(13, 2, 20), RGB(20, 9, 28), DYNAMAX_CLOUD_COLORS,
};

static const u16 sAuraPal_Reverse[16] =
{
    RGB(0, 0, 0), RGB(14, 0, 5), RGB(24, 2, 10), RGB(31, 9, 16), DYNAMAX_CLOUD_COLORS,
};
static const u16 sAuraPal_White[16] =   // where the heart-ready fade turns to
{
    RGB(0, 0, 0), RGB(22, 20, 26), RGB(28, 27, 31), RGB(31, 31, 31),
};

static const struct SpriteSheet sAuraSheet = {sAuraGfx, sizeof(sAuraGfx), TAG_SHADOW_AURA};
static const struct SpritePalette sAuraPalettes[AURA_MODE_COUNT] =
{
    [AURA_NORMAL]  = {sAuraPal, TAG_SHADOW_AURA},
    [AURA_REVERSE] = {sAuraPal_Reverse, TAG_SHADOW_AURA_REVERSE},
    [AURA_READY]   = {sAuraPal, TAG_SHADOW_AURA_READY},
};

static const struct OamData sAuraOam =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
};

static const union AnimCmd sAuraAnim_Solid0[] =
{
    ANIMCMD_FRAME(0, 16),
    ANIMCMD_FRAME(4, 12),
    ANIMCMD_FRAME(8, 9),
    ANIMCMD_FRAME(12, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnim_Solid1[] =
{
    ANIMCMD_FRAME(16, 16),
    ANIMCMD_FRAME(20, 12),
    ANIMCMD_FRAME(24, 9),
    ANIMCMD_FRAME(28, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnim_Solid2[] =
{
    ANIMCMD_FRAME(32, 16),
    ANIMCMD_FRAME(36, 12),
    ANIMCMD_FRAME(40, 9),
    ANIMCMD_FRAME(44, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnim_Dithered0[] =
{
    ANIMCMD_FRAME(48, 16),
    ANIMCMD_FRAME(52, 12),
    ANIMCMD_FRAME(56, 9),
    ANIMCMD_FRAME(60, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnim_Dithered1[] =
{
    ANIMCMD_FRAME(64, 16),
    ANIMCMD_FRAME(68, 12),
    ANIMCMD_FRAME(72, 9),
    ANIMCMD_FRAME(76, 7),
    ANIMCMD_END,
};
static const union AnimCmd sAuraAnim_Dithered2[] =
{
    ANIMCMD_FRAME(80, 16),
    ANIMCMD_FRAME(84, 12),
    ANIMCMD_FRAME(88, 9),
    ANIMCMD_FRAME(92, 7),
    ANIMCMD_END,
};
// solid ones (behind the Pokémon) first, then the checkerboard ones (in front)
static const union AnimCmd *const sAuraAnims[] = {sAuraAnim_Solid0, sAuraAnim_Solid1, sAuraAnim_Solid2, sAuraAnim_Dithered0, sAuraAnim_Dithered1, sAuraAnim_Dithered2};

// single wisps (8x8), for the overworld's smaller sprites: four shrinking frames, solid then checkerboard
static const u32 sAuraSmallGfx[] =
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

static const struct SpriteSheet sAuraSmallSheet = {sAuraSmallGfx, sizeof(sAuraSmallGfx), TAG_SHADOW_AURA_SMALL};

static const struct OamData sAuraSmallOam =
{
    .affineMode = ST_OAM_AFFINE_OFF,
    .objMode = ST_OAM_OBJ_NORMAL,
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8),
};

static const union AnimCmd sAuraSmallAnim_Solid[] =
{
    ANIMCMD_FRAME(0, 14),
    ANIMCMD_FRAME(1, 10),
    ANIMCMD_FRAME(2, 8),
    ANIMCMD_FRAME(3, 6),
    ANIMCMD_END,
};
static const union AnimCmd sAuraSmallAnim_Dithered[] =
{
    ANIMCMD_FRAME(4, 14),
    ANIMCMD_FRAME(5, 10),
    ANIMCMD_FRAME(6, 8),
    ANIMCMD_FRAME(7, 6),
    ANIMCMD_END,
};
static const union AnimCmd *const sAuraSmallAnims[] = {sAuraSmallAnim_Solid, sAuraSmallAnim_Dithered};

static void SpriteCB_AuraWisp(struct Sprite *sprite);

static const struct SpriteTemplate sAuraSmallTemplate =
{
    .tileTag = TAG_SHADOW_AURA_SMALL,
    .paletteTag = TAG_NONE,   // (set by its mode)
    .oam = &sAuraSmallOam,
    .anims = sAuraSmallAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_AuraWisp,
};

static const struct SpriteTemplate sAuraTemplate =
{
    .tileTag = TAG_SHADOW_AURA,
    .paletteTag = TAG_NONE,   // (set by its mode)
    .oam = &sAuraOam,
    .anims = sAuraAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_AuraWisp,
};

#define sTimer   data[0]
#define sPhase   data[1]
#define sOwner   data[2]   // whose wisps: a battler (0-3), the summary screen or the follower

#define OWNER_SUMMARY   8
#define OWNER_FOLLOWER  9

struct AuraStyle
{
    s16 radiusX, radiusY, yOffset;   // the area they start in, around the sprite's middle
    u8 maxWisps;
    bool8 small;                     // single 8x8 wisps (else 16x16 clusters)
};

static const struct AuraStyle sBattleAura   = {AURA_RADIUS_X, AURA_RADIUS_Y, 8, AURA_MAX_WISPS, FALSE};
static const struct AuraStyle sSummaryAura  = {AURA_RADIUS_X, AURA_RADIUS_Y, 4, AURA_MAX_WISPS, FALSE};
static const struct AuraStyle sFollowerAura = {9, 9, 4, 14, TRUE};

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

static enum AuraMode GetAuraMode(struct Pokemon *mon)
{
    if (IsMonInReverseMode(mon))
        return AURA_REVERSE;
    if (IsMonHeartReadyToOpen(mon))
        return AURA_READY;
    return AURA_NORMAL;
}

// the heart-ready palette fades between the purple and white, about once a second each way
static void UpdateReadyPalette(void)
{
    u32 slot = IndexOfSpritePaletteTag(TAG_SHADOW_AURA_READY), i;
    s32 t;

    if (slot == 0xFF)
        return;
    t = (Sin((gMain.vblankCounter1 * 2) & 0xFF, 16) + 16) / 2;   // 0-16
    for (i = 1; i < 4; i++)
    {
        s32 r = GET_R(sAuraPal[i]) + (GET_R(sAuraPal_White[i]) - GET_R(sAuraPal[i])) * t / 16;
        s32 g = GET_G(sAuraPal[i]) + (GET_G(sAuraPal_White[i]) - GET_G(sAuraPal[i])) * t / 16;
        s32 b = GET_B(sAuraPal[i]) + (GET_B(sAuraPal_White[i]) - GET_B(sAuraPal[i])) * t / 16;
        gPlttBufferUnfaded[OBJ_PLTT_ID(slot) + i] = RGB(r, g, b);
        if (!gPaletteFade.active)
            gPlttBufferFaded[OBJ_PLTT_ID(slot) + i] = RGB(r, g, b);
    }
}

u32 GetBattleShadowAuraPaletteSlot(void)
{
    u32 mode, slot;

    for (mode = 0; mode < AURA_MODE_COUNT; mode++)
    {
        slot = IndexOfSpritePaletteTag(sAuraPalettes[mode].tag);
        if (slot != 0xFF)
            return slot;
    }
    return 0xFF;
}

static u32 LoadAuraGfx(bool32 small, enum AuraMode mode)   // its palette slot, or 0xFF
{
    const struct SpriteSheet *sheet = small ? &sAuraSmallSheet : &sAuraSheet;
    u32 slot;

    if (IndexOfSpriteTileTag(sheet->tag) == 0xFF && LoadSpriteSheet(sheet) == 0)
        return 0xFF;
    slot = IndexOfSpritePaletteTag(sAuraPalettes[mode].tag);
    if (slot == 0xFF)
        slot = LoadSpritePalette(&sAuraPalettes[mode]);   // (0xFF: no palette slot free just now)
    return slot;
}

static void SpawnWisp(struct Sprite *mon, u32 owner, const struct AuraStyle *style, enum AuraMode mode)
{
    u32 angle = Random() & 0xFF, spriteId;
    u32 reach = 40 + Random() % 61;   // percent of the way out: all over the Pokémon, not just around it
    bool32 inFront = Random() & 1;
    s32 x = mon->x + mon->x2 + Cos(angle, style->radiusX * reach / 100);
    s32 y = mon->y + mon->y2 + style->yOffset + Sin(angle, style->radiusY * reach / 100);

    u32 paletteSlot = LoadAuraGfx(style->small, mode);

    if (paletteSlot == 0xFF)
        return;

    // half in front of the Pokémon (checkerboard, so it shows through), half behind it (solid)
    spriteId = CreateSprite(style->small ? &sAuraSmallTemplate : &sAuraTemplate, x, y,
                            inFront ? max(mon->subpriority, 1) - 1 : min(mon->subpriority, 254) + 1);
    if (spriteId == MAX_SPRITES)
        return;
    if (style->small)
        StartSpriteAnim(&gSprites[spriteId], inFront ? 1 : 0);
    else
        StartSpriteAnim(&gSprites[spriteId], (inFront ? 3 : 0) + Random() % 3);
    gSprites[spriteId].oam.priority = mon->oam.priority;
    gSprites[spriteId].oam.paletteNum = paletteSlot;
    gSprites[spriteId].coordOffsetEnabled = mon->coordOffsetEnabled;   // (the overworld's scroll with the map)
    gSprites[spriteId].sOwner = owner;
    gSprites[spriteId].sPhase = Random() & 0xFF;
}

// (counted, not tracked: the bag and party screens clear every sprite)
static u32 CountWisps(u32 owner, u32 *inUse)
{
    u32 i, n = 0;

    *inUse = 0;
    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (!gSprites[i].inUse)
            continue;
        (*inUse)++;
        if (gSprites[i].callback == SpriteCB_AuraWisp && gSprites[i].sOwner == owner)
            n++;
    }
    return n;
}

// CreateSprite found every slot taken: one wisp gives its slot up (a multi battle's send-out, with two Shadow Pokémon out)
bool32 FreeShadowAuraSprite(void)
{
    u32 i;

    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (gSprites[i].inUse && gSprites[i].callback == SpriteCB_AuraWisp)
        {
            DestroySprite(&gSprites[i]);
            return TRUE;
        }
    }
    return FALSE;
}

static void DestroyWisps(u32 owner)
{
    u32 i;

    for (i = 0; i < MAX_SPRITES; i++)
    {
        if (gSprites[i].inUse && gSprites[i].callback == SpriteCB_AuraWisp && gSprites[i].sOwner == owner)
            DestroySprite(&gSprites[i]);
    }
}

static void UpdateAura(struct Sprite *monSprite, struct Pokemon *mon, u32 owner, const struct AuraStyle *style)
{
    u32 inUse;

    if (CountWisps(owner, &inUse) < style->maxWisps && inUse + GetDynamaxCloudSpritesNeeded() < MAX_SPRITES - AURA_SPARE_SPRITES)   // (room for Dynamax clouds)
        SpawnWisp(monSprite, owner, style, GetAuraMode(mon));
    UpdateReadyPalette();
}

// --- battle

static bool32 ShouldShowAura(u32 battler)
{
    u32 spriteId = gBattlerSpriteIds[battler];

    return gBattleSpritesDataPtr != NULL
        && spriteId < MAX_SPRITES
        && IsBattlerAlive(battler)
        && (IsMonShadow(GetBattlerMon(battler)) || IsShadowFormSpecies(gBattleMons[battler].species))   // (Shadow Mewtwo's forms too)
        && !IsShadowBurstPending(battler)   // a Shadow Burst: once its animation is over
        && gSprites[spriteId].inUse
        && !gSprites[spriteId].invisible
        && !gBattleSpritesDataPtr->battlerData[battler].invisible
        // its own Pokémon's sprite (each has the battler's palette), not one that's taken over a sprite
        // slot it no longer uses (while the next Pokémon comes out, or the trainer's still there)
        && gSprites[spriteId].template == &gMultiuseSpriteTemplate
        && gSprites[spriteId].oam.paletteNum == battler;
}

void UpdateShadowAura(void)
{
    u32 battler;

    UpdateShadowHealthboxes();

    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (ShouldShowAura(battler))
            UpdateAura(&gSprites[gBattlerSpriteIds[battler]], GetBattlerMon(battler), battler, &sBattleAura);
    }
}

// --- the summary screen (its Pokémon's picture), every frame there
void UpdateSummaryShadowAura(u32 spriteId, struct Pokemon *mon)
{
    if (spriteId < MAX_SPRITES && gSprites[spriteId].inUse && !gSprites[spriteId].invisible
     && (IsMonShadow(mon) || IsShadowFormSpecies(GetMonData(mon, MON_DATA_SPECIES))))
        UpdateAura(&gSprites[spriteId], mon, OWNER_SUMMARY, &sSummaryAura);
    else
        DestroyWisps(OWNER_SUMMARY);   // another Pokémon now, or none
}

// --- the overworld: the Pokémon following the player, every frame there
void UpdateFollowerShadowAura(void)
{
    struct ObjectEvent *follower = GetFollowerObject();
    struct Pokemon *mon = GetFirstLiveMon();

    if (follower != NULL && mon != NULL && !follower->invisible && follower->spriteId < MAX_SPRITES
     && gSprites[follower->spriteId].inUse && !gSprites[follower->spriteId].invisible
     && (IsMonShadow(mon) || IsShadowFormSpecies(GetMonData(mon, MON_DATA_SPECIES))))
        UpdateAura(&gSprites[follower->spriteId], mon, OWNER_FOLLOWER, &sFollowerAura);
    else
        DestroyWisps(OWNER_FOLLOWER);
}
