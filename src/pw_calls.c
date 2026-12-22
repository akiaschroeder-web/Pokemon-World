// Pokémon World: phone calls. Every call in the game - the scripts' (pokenavcall), the Trainers' random ones, Unova's
// own scenes and the ones the player makes - starts here and comes through on one device: the ringing window of
// src/match_call.c (PokéNav, Pokégear, Pokétch, Rotom Phone), the Xtransceiver's screen (src/pw_xtrans.c), or the Holo
// Caster's hologram, which is below. The player chooses the device in the START menu's DEVICES.
#include "global.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "item.h"
#include "list_menu.h"
#include "main.h"
#include "match_call.h"
#include "malloc.h"
#include "menu.h"
#include "palette.h"
#include "pokemon_world.h"
#include "pw_calls.h"
#include "random.h"
#include "regions.h"
#include "script.h"
#include "script_menu.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trig.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/pw_kalos.h"
#include "constants/pw_met.h"
#include "constants/pw_story.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/vars.h"

#include "data/pw_match_call_gfx.h"

#define TEXT_SIZE   2400
#define NAME_SIZE   24

void PW_KalosBufferNames(void);     // src/pw_kalos.c
void PW_XtransceiverCall(void);     // src/pw_devices.c
extern const u8 PW_EventScript_TrainerCall[];   // data/scripts/pw_devices.inc

static EWRAM_DATA struct
{
    bool8 on;
    u8 force;           // device + 1
    u8 device;          // the ringing window's
    u8 facing;          // Holo Caster: where the player looked before
    u16 trainer;
    u8 *text;           // the hologram's call, and room for a part of it
    const u8 *at;
} sCall = {0};

// ---------------------------------------------------------------- who is calling, by the name their lines start with

static const struct { const u8 *name; u16 gfx; } sCallers[] =
{
    // Hoenn
    {COMPOUND_STRING("DAD"), OBJ_EVENT_GFX_NORMAN}, {COMPOUND_STRING("NORMAN"), OBJ_EVENT_GFX_NORMAN},
    {COMPOUND_STRING("WALLY"), OBJ_EVENT_GFX_WALLY}, {COMPOUND_STRING("SCOTT"), OBJ_EVENT_GFX_SCOTT},
    {COMPOUND_STRING("STEVEN"), OBJ_EVENT_GFX_STEVEN}, {COMPOUND_STRING("BIRCH"), OBJ_EVENT_GFX_PROF_BIRCH},
    {COMPOUND_STRING("BRENDAN"), OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL}, {COMPOUND_STRING("MAY"), OBJ_EVENT_GFX_RIVAL_MAY_NORMAL},
    {COMPOUND_STRING("ROXANNE"), OBJ_EVENT_GFX_ROXANNE}, {COMPOUND_STRING("DEVON EMPLOYEE"), OBJ_EVENT_GFX_DEVON_EMPLOYEE},
    {COMPOUND_STRING("WALLACE"), OBJ_EVENT_GFX_WALLACE}, {COMPOUND_STRING("ZINNIA"), OBJ_EVENT_GFX_PW_ZINNIA},
    // Johto and Kanto
    {COMPOUND_STRING("ELM"), OBJ_EVENT_GFX_HNS_PROF_ELM}, {COMPOUND_STRING("OAK"), OBJ_EVENT_GFX_PROF_OAK},
    {COMPOUND_STRING("WARDEN BAOBA"), OBJ_EVENT_GFX_GENTLEMAN}, {COMPOUND_STRING("BAOBA"), OBJ_EVENT_GFX_GENTLEMAN},
    {COMPOUND_STRING("BILL"), OBJ_EVENT_GFX_BILL}, {COMPOUND_STRING("KURT"), OBJ_EVENT_GFX_HNS_KURT},
    {COMPOUND_STRING("FALKNER"), OBJ_EVENT_GFX_HNS_FALKNER}, {COMPOUND_STRING("BUGSY"), OBJ_EVENT_GFX_HNS_BUGSY},
    {COMPOUND_STRING("WHITNEY"), OBJ_EVENT_GFX_HNS_WHITNEY}, {COMPOUND_STRING("MORTY"), OBJ_EVENT_GFX_HNS_MORTY},
    {COMPOUND_STRING("CHUCK"), OBJ_EVENT_GFX_HNS_CHUCK}, {COMPOUND_STRING("JASMINE"), OBJ_EVENT_GFX_HNS_JASMINE},
    {COMPOUND_STRING("PRYCE"), OBJ_EVENT_GFX_HNS_PRYCE}, {COMPOUND_STRING("CLAIR"), OBJ_EVENT_GFX_HNS_CLAIR},
    {COMPOUND_STRING("BLUE"), OBJ_EVENT_GFX_BLUE}, {COMPOUND_STRING("LANCE"), OBJ_EVENT_GFX_LANCE},
    // Sinnoh
    {COMPOUND_STRING("ROWAN"), OBJ_EVENT_GFX_SINNOH_ROWAN}, {COMPOUND_STRING("BARRY"), OBJ_EVENT_GFX_SINNOH_BARRY},
    {COMPOUND_STRING("LOOKER"), OBJ_EVENT_GFX_SINNOH_LOOKER}, {COMPOUND_STRING("CYNTHIA"), OBJ_EVENT_GFX_SINNOH_CYNTHIA},
    // Unova
    {COMPOUND_STRING("JUNIPER"), OBJ_EVENT_GFX_PW_SIDE_JUNIPER}, {COMPOUND_STRING("CHEREN"), OBJ_EVENT_GFX_PW_SIDE_CHEREN},
    {COMPOUND_STRING("BIANCA"), OBJ_EVENT_GFX_PW_SIDE_BIANCA}, {COMPOUND_STRING("HUGH"), OBJ_EVENT_GFX_PW_FR_HUGH},
    {COMPOUND_STRING("CLAY"), OBJ_EVENT_GFX_UNOVA2_OBJ227},
    {COMPOUND_STRING("SADA"), OBJ_EVENT_GFX_PW_SIDE_SADA}, {COMPOUND_STRING("COLRESS"), OBJ_EVENT_GFX_PW_SIDE_COLRESS},
    // Alola
    {COMPOUND_STRING("GLADION"), OBJ_EVENT_GFX_PW_ALOLA_GLADION}, {COMPOUND_STRING("KUKUI"), OBJ_EVENT_GFX_PW_ALOLA_KUKUI},
    {COMPOUND_STRING("LILLIE"), OBJ_EVENT_GFX_PW_ALOLA_LILLIE}, {COMPOUND_STRING("HAU"), OBJ_EVENT_GFX_PW_ALOLA_HAU},
    // Kalos
    {COMPOUND_STRING("LIDA"), OBJ_EVENT_GFX_PW_KALOS_LIDA}, {COMPOUND_STRING("NAVEEN"), OBJ_EVENT_GFX_PW_KALOS_NAVEEN},
    {COMPOUND_STRING("TAUNIE"), OBJ_EVENT_GFX_PW_KALOS_TAUNIE}, {COMPOUND_STRING("URBAIN"), OBJ_EVENT_GFX_PW_KALOS_URBAIN},
    {COMPOUND_STRING("PAXTON"), OBJ_EVENT_GFX_PW_KALOS_PAXTON_NPC}, {COMPOUND_STRING("HARMONY"), OBJ_EVENT_GFX_PW_KALOS_HARMONY_NPC},
    {COMPOUND_STRING("KORRINA"), OBJ_EVENT_GFX_PW_KALOS_KORRINA}, {COMPOUND_STRING("VIOLA"), OBJ_EVENT_GFX_PW_KALOS_VIOLA},
    {COMPOUND_STRING("GRANT"), OBJ_EVENT_GFX_PW_KALOS_GRANT}, {COMPOUND_STRING("RAMOS"), OBJ_EVENT_GFX_PW_KALOS_RAMOS},
    {COMPOUND_STRING("CLEMONT"), OBJ_EVENT_GFX_PW_KALOS_CLEMONT}, {COMPOUND_STRING("VALERIE"), OBJ_EVENT_GFX_PW_KALOS_VALERIE},
    {COMPOUND_STRING("OLYMPIA"), OBJ_EVENT_GFX_PW_KALOS_OLYMPIA}, {COMPOUND_STRING("WULFRIC"), OBJ_EVENT_GFX_PW_KALOS_WULFRIC},
    {COMPOUND_STRING("DIANTHA"), OBJ_EVENT_GFX_PW_KALOS_DIANTHA},
    // Galar (the Sword and Shield hack's people stand on FireRed's slots)
    {COMPOUND_STRING("HOP"), OBJ_EVENT_GFX_SWSH_BLUE}, {COMPOUND_STRING("LEON"), OBJ_EVENT_GFX_SWSH_PROF_OAK},
    {COMPOUND_STRING("SONIA"), OBJ_EVENT_GFX_SWSH_LORELEI}, {COMPOUND_STRING("MAGNOLIA"), OBJ_EVENT_GFX_SWSH_BILL},
    {COMPOUND_STRING("MARNIE"), OBJ_EVENT_GFX_SWSH_RS_MAY}, {COMPOUND_STRING("BEDE"), OBJ_EVENT_GFX_SWSH_RS_BRENDAN},
    {COMPOUND_STRING("RAIHAN"), OBJ_EVENT_GFX_SWSH_BLAINE},
    // Paldea
    {COMPOUND_STRING("GEETA"), OBJ_EVENT_GFX_PW_PALDEA_GEETA}, {COMPOUND_STRING("NEMONA"), OBJ_EVENT_GFX_PW_PALDEA_NEMONA},
    {COMPOUND_STRING("ARVEN"), OBJ_EVENT_GFX_PW_PALDEA_ARVEN}, {COMPOUND_STRING("PENNY"), OBJ_EVENT_GFX_PW_PALDEA_PENNY},
    // the Shadow story
    {COMPOUND_STRING("EMMA"), OBJ_EVENT_GFX_PW_SHADOW_EMMA}, {COMPOUND_STRING("MABLE"), OBJ_EVENT_GFX_PW_KALOS_MABLE},
    {COMPOUND_STRING("MIROR B."), OBJ_EVENT_GFX_PW_MIROR_B},
};

static u32 Upper(u32 c)
{
    return c >= CHAR_a && c <= CHAR_z ? c - CHAR_a + CHAR_A : c;
}

static const u8 *SkipTitle(const u8 *name)
{
    static const u8 *const sTitles[] = {COMPOUND_STRING("PROFESSOR "), COMPOUND_STRING("PROF. "), COMPOUND_STRING("PROF.")};
    u32 i, k;

    for (i = 0; i < ARRAY_COUNT(sTitles); i++)
    {
        for (k = 0; sTitles[i][k] != EOS && Upper(name[k]) == sTitles[i][k]; k++)
            ;
        if (sTitles[i][k] == EOS)
            return name + k;
    }
    return name;
}

bool32 PW_CallNameIs(const u8 *name, const u8 *what)
{
    for (name = SkipTitle(name); *name != EOS && Upper(*name) == Upper(*what); name++, what++)
        ;
    return *name == EOS && *what == EOS;
}

static const u8 *SkipCode(const u8 *p)      // a character, or a control code and what goes with it
{
    return p + (*p == EXT_CTRL_CODE_BEGIN ? 1 + GetExtCtrlCodeLength(p[1]) : 1);
}

const u8 *PW_CallSpeaker(const u8 *page, u8 *name)
{
    const u8 *p = page;
    u32 n = 0;

    while (*p == EXT_CTRL_CODE_BEGIN)       // (a colour before the name)
        p = SkipCode(p);
    while (n < NAME_SIZE - 1 && p[n] != EOS && p[n] != CHAR_COLON && p[n] != CHAR_NEWLINE && p[n] != CHAR_PROMPT_CLEAR
        && p[n] != CHAR_PROMPT_SCROLL && p[n] != EXT_CTRL_CODE_BEGIN)
    {
        name[n] = p[n];
        n++;
    }
    if (n == 0 || p[n] != CHAR_COLON)
    {
        name[0] = EOS;
        return page;
    }
    name[n] = EOS;
    for (p += n + 1; *p == CHAR_SPACE || *p == CHAR_NEWLINE; p++)
        ;
    return p;
}

static const u8 *NextPage(const u8 *p)
{
    while (*p != EOS && *p != CHAR_PROMPT_CLEAR)
        p = SkipCode(p);
    return *p == EOS ? p : p + 1;
}

// the scripts' calls begin with the ringing in words: "… … Beep!", "Beep beep beep... The PokéNav is ringing!"
const u8 *PW_CallBody(const u8 *text)
{
    static const u8 sBeep[] = _("BEEP"), sRing[] = _("INCOMING CALL");
    const u8 *const words[] = {sBeep, sRing};
    u8 name[NAME_SIZE];
    const u8 *p = text, *q, *next;
    u32 k, w;
    bool32 ring;

    for (;;)
    {
        next = NextPage(p);
        if (*next == EOS)
            return p;
        PW_CallSpeaker(p, name);
        for (ring = TRUE, q = p; q < next - 1 && ring; q++)
            ring = *q == CHAR_ELLIPSIS || *q == CHAR_PERIOD || *q == CHAR_SPACE || *q == CHAR_NEWLINE;
        for (w = 0; w < ARRAY_COUNT(words); w++)
        {
            for (q = p; q < next && !ring; q++)
            {
                for (k = 0; words[w][k] != EOS && Upper(q[k]) == words[w][k]; k++)
                    ;
                ring = words[w][k] == EOS;
            }
        }
        if (!ring)
            return p;
        p = next;
    }
}

static u32 CallerGfx(const u8 *name)        // 0: nobody we have a picture of
{
    u32 i;

    if (name[0] == EOS)
        return 0;
    if (PW_CallNameIs(name, COMPOUND_STRING("MOM")))
        return PW_GetStartRegion() == REGION_KANTO ? OBJ_EVENT_GFX_MOM_FRLG : OBJ_EVENT_GFX_MOM;
    for (i = 0; i < ARRAY_COUNT(sCallers); i++)
        if (PW_CallNameIs(name, sCallers[i].name))
            return sCallers[i].gfx;
    return 0;
}

static u32 TrainerGfx(u32 trainer)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sMatchCallGfx); i++)
        if (sMatchCallGfx[i][0] == trainer)
            return sMatchCallGfx[i][1];
    return OBJ_EVENT_GFX_MAN_1;
}

// ---------------------------------------------------------------- which device

// the player's choice; else the region's own device, or whichever the player has
static u32 ChosenDevice(void)
{
    static const u8 sOf[] = {[REGION_KANTO] = DEVICE_POKEGEAR + 1, [REGION_JOHTO] = DEVICE_POKEGEAR + 1, [REGION_HOENN] = DEVICE_POKENAV + 1,
        [REGION_SINNOH] = DEVICE_POKETCH + 1, [REGION_UNOVA] = DEVICE_XTRANSCEIVER + 1, [REGION_GALAR] = DEVICE_ROTOM_PHONE + 1};
    static const u8 sElse[] = {DEVICE_POKENAV, DEVICE_POKEGEAR, DEVICE_ROTOM_PHONE, DEVICE_HOLO_CASTER, DEVICE_XTRANSCEIVER, DEVICE_POKETCH};
    u32 device = CALLS_DEVICE(VarGet(VAR_PW_CALLS)), region = GetCurrentRegion(), i;

    if (sCall.force)
        return sCall.force - 1;
    if (device && device <= DEVICE_COUNT && PW_OwnsDevice(device - 1))
        return device - 1;
    if (FlagGet(FLAG_KALOS_IN_HYPER) && PW_OwnsDevice(DEVICE_HOLO_CASTER))
        return DEVICE_HOLO_CASTER;
    if (region < ARRAY_COUNT(sOf) && sOf[region] && PW_OwnsDevice(sOf[region] - 1))
        return sOf[region] - 1;
    for (i = 0; i < ARRAY_COUNT(sElse); i++)
        if (PW_OwnsDevice(sElse[i]))
            return sElse[i];
    return DEVICE_POKENAV;
}

void PW_CallOnDevice(u32 device)
{
    sCall.force = device + 1;
}

bool32 PW_IsCallOn(void)
{
    return sCall.on;
}

void PW_EndCall(void)
{
    sCall.on = FALSE;
}

// ---------------------------------------------------------------- the text, made to fit a narrower box

static void FitPage(u8 *dst, const u8 *src, u32 width)
{
    static EWRAM_DATA u8 sLine[300] = {0};
    const u8 *p;
    u8 *line = dst;         // the line being filled
    u32 n, lines = 0;
    bool32 fits = TRUE;

    for (p = src, n = 0; fits; p++)         // as it is, if its lines are narrow enough
    {
        if (*p != EOS && *p != CHAR_NEWLINE && *p != CHAR_PROMPT_SCROLL && n < sizeof(sLine) - 1)
        {
            sLine[n++] = *p;
            continue;
        }
        sLine[n] = EOS;
        fits = GetStringWidth(FONT_NORMAL, sLine, 0) <= width;
        n = 0;
        if (*p == EOS)
            break;
    }
    if (fits)
    {
        StringCopy(dst, src);
        return;
    }
    for (p = src; *p != EOS;)
    {
        const u8 *end = p;
        u8 *word = dst;

        while (*end != EOS && *end != CHAR_SPACE && *end != CHAR_NEWLINE && *end != CHAR_PROMPT_SCROLL)
            end = SkipCode(end);
        if (dst != line)
            *dst++ = CHAR_SPACE;
        memcpy(dst, p, end - p);
        dst += end - p;
        *dst = EOS;
        if (word != line && GetStringWidth(FONT_NORMAL, line, 0) > width)
        {
            *word = lines++ ? CHAR_PROMPT_SCROLL : CHAR_NEWLINE;
            line = word + 1;
        }
        for (p = end; *p == CHAR_SPACE || *p == CHAR_NEWLINE || *p == CHAR_PROMPT_SCROLL; p++)
            ;
    }
    *dst = EOS;
}

void PW_FitCallText(u8 *dst, const u8 *src, u32 width)
{
    u8 *page = Alloc(TEXT_SIZE);

    for (;;)
    {
        const u8 *next = NextPage(src);
        bool32 more = next > src && next[-1] == CHAR_PROMPT_CLEAR;
        u32 n = next - src - more;

        memcpy(page, src, n);
        page[n] = EOS;
        FitPage(dst, page, width);
        dst += StringLength(dst);
        if (!more)
            break;
        *dst++ = CHAR_PROMPT_CLEAR;
        src = next;
    }
    *dst = EOS;
    Free(page);
}

// ---------------------------------------------------------------- the Holo Caster: whoever calls stands beside the player

#define TAG_HOLO        0x7F31
#define HOLO_W          32
#define HOLO_H          32
#define HOLO_RISE       28      // frames to appear, and to go

static EWRAM_DATA struct
{
    u8 pixels[HOLO_W * HOLO_H]; // shades 1-15
    u8 tiles[HOLO_W * HOLO_H / 2];
    u8 sprite;
    u8 shown;                   // 0 .. HOLO_RISE
    bool8 going;
    bool8 noise;                // no picture of them: only a shape
    u16 gfx;
    u16 frame;
} *sHolo = NULL;

static const u16 sHoloPalette[16] =
{
    0, RGB(2, 4, 13), RGB(2, 6, 16), RGB(3, 8, 18), RGB(3, 10, 21), RGB(4, 12, 23), RGB(5, 14, 25), RGB(6, 17, 27),
    RGB(8, 19, 28), RGB(10, 21, 29), RGB(13, 23, 30), RGB(16, 25, 31), RGB(19, 27, 31), RGB(23, 29, 31), RGB(27, 30, 31), RGB(31, 31, 31),
};

// their overworld picture, its colours turned to shades
static void HoloPicture(u32 gfx, enum Direction facing)
{
    const struct ObjectEventGraphicsInfo *info = GetObjectEventGraphicsInfo(gfx);
    const union AnimCmd *anim = info->anims[GetFaceDirectionAnimNum(facing)];
    const u8 *tiles;
    u8 *whole = NULL;
    u32 x, y, w = info->width, h = info->height, slot = IndexOfSpritePaletteTag(info->paletteTag), lum[16];
    s32 left = (HOLO_W - (s32)w) / 2, top = HOLO_H - (s32)h;
    bool32 loaded = slot < 16;

    if (!loaded)
        slot = LoadObjectEventPalette(info->paletteTag);
    for (x = 0; x < 16; x++)
    {
        u32 c = slot < 16 ? gPlttBufferUnfaded[OBJ_PLTT_ID(slot) + x] : x * 2 * 0x421;

        lum[x] = 1 + (GET_R(c) * 5 + GET_G(c) * 8 + GET_B(c) * 3) * 14 / (31 * 16);
    }
    if (!loaded && slot < 16)
        FreeSpritePaletteByTag(info->paletteTag);
    if (info->compressed)
    {
        whole = Alloc(GetDecompressedDataSize(info->images[0].data));
        DecompressDataWithHeaderWram(info->images[0].data, whole);
        tiles = whole + anim->frame.imageValue * info->size;
    }
    else
    {
        tiles = info->images[anim->frame.imageValue].data;
    }
    memset(sHolo->pixels, 0, sizeof(sHolo->pixels));
    for (y = 0; y < h; y++)
    {
        for (x = 0; x < w; x++)
        {
            u32 sx = anim->frame.hFlip ? w - 1 - x : x;
            u32 v = tiles[(y / 8 * (w / 8) + sx / 8) * 32 + y % 8 * 4 + sx % 8 / 2];
            s32 px = left + (s32)x, py = top + (s32)y;

            v = sx & 1 ? v >> 4 : v & 15;
            if (v && px >= 0 && px < HOLO_W && py >= 0 && py < HOLO_H)
                sHolo->pixels[py * HOLO_W + px] = lum[v];
        }
    }
    TRY_FREE_AND_SET_NULL(whole);
}

static void DrawHologram(void)
{
    u32 x, y, t = sHolo->frame, rows = sHolo->shown * HOLO_H / HOLO_RISE;
    u32 band = t % 220 < 10 ? t % 220 * 3 : HOLO_H;

    memset(sHolo->tiles, 0, sizeof(sHolo->tiles));
    for (y = HOLO_H - rows; y < HOLO_H; y++)
    {
        // the picture sways, a slow wave down it and a small quick one; now and then a band of it slips
        s32 shift = (gSineTable[(y * 12 + t * 4) & 255] + gSineTable[(y * 33 - t * 8) & 255] / 2) / 180;
        bool32 dim = (y + t / 5) % 4 == 0, edge = rows < HOLO_H && y < HOLO_H - rows + 3;

        if (y >= band && y < band + 5)
            shift += 3;
        if (sHolo->noise)
            shift += (s32)(Random() % 5) - 2;
        for (x = 0; x < HOLO_W; x++)
        {
            s32 from = (s32)x - shift;
            u32 v = from >= 0 && from < HOLO_W ? sHolo->pixels[y * HOLO_W + from] : 0;

            if (v == 0)
                continue;
            if (sHolo->noise)
                v = 3 + Random() % 9;
            if (edge)
                v = 15;
            else if (dim)
                v = v > 4 ? v - 4 : 1;
            sHolo->tiles[(y / 8 * (HOLO_W / 8) + x / 8) * 32 + y % 8 * 4 + x % 8 / 2] |= v << (x & 1) * 4;
        }
    }
    memcpy((u8 *)OBJ_VRAM0 + GetSpriteTileStartByTag(TAG_HOLO) * TILE_SIZE_4BPP, sHolo->tiles, sizeof(sHolo->tiles));
}

static void SpriteCB_Hologram(struct Sprite *sprite)
{
    if (sHolo == NULL)
        return;
    sHolo->frame++;
    if (sHolo->going)
        sHolo->shown -= sHolo->shown != 0;
    else if (sHolo->shown < HOLO_RISE)
        sHolo->shown++;
    sprite->invisible = sHolo->shown == 0;
    DrawHologram();
}

static const struct OamData sOam_Hologram =
{
    .objMode = ST_OAM_OBJ_BLEND,
    .shape = SPRITE_SHAPE(32x32),
    .size = SPRITE_SIZE(32x32),
    .priority = 2,
};

static const struct SpriteTemplate sTemplate_Hologram =
{
    .tileTag = TAG_HOLO,
    .paletteTag = TAG_HOLO,
    .oam = &sOam_Hologram,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Hologram,
};

// the side of the player with room for them: beside them if there is any
static enum Direction HoloSide(const struct ObjectEvent *player)
{
    const enum Direction order[] = {DIR_EAST, DIR_WEST, player->facingDirection, DIR_SOUTH, DIR_NORTH};
    u32 i;

    for (i = 0; i < ARRAY_COUNT(order); i++)
    {
        s16 x = player->currentCoords.x, y = player->currentCoords.y;

        MoveCoords(order[i], &x, &y);
        if (order[i] != DIR_NONE && !MapGridGetCollisionAt(x, y) && GetObjectEventIdByXY(x, y) == OBJECT_EVENTS_COUNT)
            return order[i];
    }
    return DIR_EAST;
}

static void ShowHologram(u32 gfx, bool32 noise)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    const struct Sprite *ps = &gSprites[player->spriteId];

    if (sHolo == NULL)
    {
        struct SpriteSheet sheet = {NULL, HOLO_W * HOLO_H / 2, TAG_HOLO};
        struct SpritePalette palette = {sHoloPalette, TAG_HOLO};
        enum Direction side = HoloSide(player);
        s16 dx = 0, dy = 0;

        sHolo = AllocZeroed(sizeof(*sHolo));
        sheet.data = sHolo->tiles;
        LoadSpriteSheet(&sheet);
        LoadSpritePalette(&palette);
        sCall.facing = player->facingDirection;
        ObjectEventTurn(player, side);
        MoveCoords(side, &dx, &dy);
        sHolo->sprite = CreateSprite(&sTemplate_Hologram, ps->x + dx * 16, ps->y + dy * 16, ps->subpriority + (dy < 0) - (dy > 0));
        if (sHolo->sprite != MAX_SPRITES)
        {
            gSprites[sHolo->sprite].coordOffsetEnabled = ps->coordOffsetEnabled;
            gSprites[sHolo->sprite].oam.priority = ps->oam.priority;
            gSprites[sHolo->sprite].invisible = TRUE;
        }
    }
    sHolo->gfx = gfx;
    sHolo->noise = noise;
    sHolo->going = FALSE;
    HoloPicture(gfx, GetOppositeDirection(player->facingDirection));
    PlaySE(SE_WARP_IN);
}

static void EndHologram(void)
{
    if (sHolo == NULL)
        return;
    if (sHolo->sprite != MAX_SPRITES)
        DestroySprite(&gSprites[sHolo->sprite]);
    FreeSpriteTilesByTag(TAG_HOLO);
    FreeSpritePaletteByTag(TAG_HOLO);
    TRY_FREE_AND_SET_NULL(sHolo);
    ObjectEventTurn(&gObjectEvents[gPlayerAvatar.objectEventId], sCall.facing);
}

// whoever speaks on the next page
static u32 HoloCaller(bool32 *known)
{
    u8 name[NAME_SIZE];
    u32 gfx;

    *known = TRUE;
    if (sCall.trainer)
        return TrainerGfx(sCall.trainer);
    PW_CallSpeaker(sCall.at, name);
    gfx = CallerGfx(name);
    if (gfx)
        return gfx;
    *known = FALSE;
    return OBJ_EVENT_GFX_MAN_1;
}

// the pages until somebody else speaks
static void SayUntilNextCaller(void)
{
    u8 name[NAME_SIZE];
    u8 *part = sCall.text + TEXT_SIZE, *out = part;
    const u8 *p = sCall.at;
    u32 who;

    PW_CallSpeaker(p, name);
    who = CallerGfx(name);
    for (;;)
    {
        const u8 *next = NextPage(p);

        while (p < next)
            *out++ = *p++;
        if (*next == EOS)
            break;
        PW_CallSpeaker(next, name);
        if (name[0] != EOS && CallerGfx(name) != who)
            break;
    }
    if (out > part && out[-1] == CHAR_PROMPT_CLEAR)     // (the key to go on is ours)
        out--;
    *out = EOS;
    sCall.at = p;
    ShowFieldMessage(part);
}

enum { HOLO_RING, HOLO_WHO, HOLO_APPEAR, HOLO_SAYING, HOLO_READ, HOLO_LEAVE };

#define tState  data[0]
#define tTimer  data[1]

static void Task_HoloCall(u8 taskId)
{
    struct Task *task = &gTasks[taskId];
    bool32 known;
    u32 gfx;

    switch (task->tState)
    {
    case HOLO_RING:
        if (task->tTimer == 0 || task->tTimer == 45)
            PlaySE(SE_POKENAV_CALL);
        if (++task->tTimer > 80)
            task->tState++;
        break;
    case HOLO_WHO:
        gfx = HoloCaller(&known);
        ShowHologram(gfx, !known);
        task->tState++;
        break;
    case HOLO_APPEAR:
        if (sHolo->shown < HOLO_RISE)
            break;
        SayUntilNextCaller();
        task->tState++;
        break;
    case HOLO_SAYING:
        if (GetFieldMessageBoxMode() == FIELD_MESSAGE_BOX_HIDDEN)
            task->tState++;
        break;
    case HOLO_READ:
        if (!JOY_NEW(A_BUTTON | B_BUTTON))
            break;
        HideFieldMessageBox();
        sHolo->going = TRUE;
        PlaySE(*sCall.at == EOS ? SE_POKENAV_HANG_UP : SE_WARP_OUT);
        task->tState++;
        break;
    case HOLO_LEAVE:
        if (sHolo->shown)
            break;
        if (*sCall.at != EOS)
        {
            task->tState = HOLO_WHO;
            break;
        }
        EndHologram();
        TRY_FREE_AND_SET_NULL(sCall.text);
        sCall.trainer = 0;
        PW_EndCall();
        DestroyTask(taskId);
        break;
    }
}

#undef tState
#undef tTimer

// ---------------------------------------------------------------- a call

// the words without the ringing at the start and without colours of their own (a message box's, wrong elsewhere)
static void CleanText(u8 *text)
{
    const u8 *p = PW_CallBody(text);
    u8 *out = text;

    while (*p != EOS)
    {
        const u8 *next = SkipCode(p);

        if (*p == EXT_CTRL_CODE_BEGIN && p[1] <= EXT_CTRL_CODE_FONT)
        {
            p = next;
            continue;
        }
        while (p < next)
            *out++ = *p++;
    }
    *out = EOS;
}

static void FitInPlace(u8 *text, u32 width)
{
    u8 *copy = Alloc(StringLength(text) + 1);

    StringCopy(copy, text);
    PW_FitCallText(text, copy, width);
    Free(copy);
}

bool32 PW_TakeCall(u8 *text)
{
    u32 device = ChosenDevice();

    sCall.force = 0;
    CleanText(text);
    if (device == DEVICE_XTRANSCEIVER)
    {
        sCall.on = TRUE;
        sCall.trainer = 0;
        PW_XtransCall(text);
        return TRUE;
    }
    if (device == DEVICE_HOLO_CASTER && !gSprites[gObjectEvents[gPlayerAvatar.objectEventId].spriteId].invisible)
    {
        sCall.on = TRUE;
        FitInPlace(text, 206);
        sCall.text = Alloc(TEXT_SIZE * 2);
        StringCopy(sCall.text, text);
        sCall.at = sCall.text;
        CreateTask(Task_HoloCall, 0);
        return TRUE;
    }
    sCall.trainer = 0;
    sCall.device = device;
    FitInPlace(text, 190);
    return FALSE;
}

// a Trainer's random call (src/match_call.c): its own window rings for most devices; the others take a script
bool32 PW_StartTrainerCall(u32 trainerId)
{
    u32 device = ChosenDevice();

    sCall.device = device;
    if (device != DEVICE_XTRANSCEIVER && device != DEVICE_HOLO_CASTER)
        return FALSE;
    sCall.trainer = trainerId;
    ScriptContext_SetupScript(PW_EventScript_TrainerCall);
    return TRUE;
}

// callnative: the call that has just come
void PW_TrainerCall(struct ScriptContext *ctx)
{
    u8 *text = Alloc(TEXT_SIZE);

    SelectMatchCallMessage(sCall.trainer, gStringVar4);
    StringCopy(StringCopy(StringCopy(text, GetTrainerNameFromId(sCall.trainer)), COMPOUND_STRING(": ")), gStringVar4);
    ShowPokenavFieldMessage(text);
    Free(text);
}

// The Rotom Phone's window shows it bobbing; the others ring with match_call.c's own picture
bool32 PW_LoadCallIcon(u8 *tiles, u16 *palette)
{
    static const s8 sBob[] = {0, -1, -2, -1, 0, 1, 2, 1};
    static const u8 sFree[] = {1, 2, 3, 5, 6, 7, 9, 11, 12, 13, 15};    // (the window's text has the others: 8 is its white)
    const u16 *colours = gItemsInfo[ITEM_ROTOM_PHONE].iconPalette;
    u8 slots[16] = {8}, *icon;
    u32 f, x, y, i, k, n = 0;

    if (sCall.device != DEVICE_ROTOM_PHONE)
        return FALSE;
    icon = Alloc(GetDecompressedDataSize(gItemsInfo[ITEM_ROTOM_PHONE].iconPic));
    DecompressDataWithHeaderWram(gItemsInfo[ITEM_ROTOM_PHONE].iconPic, icon);
    for (i = 0; i < 9 * 64; i++)
    {
        u32 v = i & 1 ? icon[i / 2] >> 4 : icon[i / 2] & 15;

        if (slots[v] != 0)
            continue;
        if (n < ARRAY_COUNT(sFree))
        {
            slots[v] = sFree[n++];
            palette[slots[v]] = colours[v];
        }
        else    // no room: the nearest
        {
            s32 best = 0x7FFFFFFF;

            for (k = 0; k < n; k++)
            {
                s32 r = GET_R(colours[v]) - GET_R(palette[sFree[k]]), g = GET_G(colours[v]) - GET_G(palette[sFree[k]]),
                    b = GET_B(colours[v]) - GET_B(palette[sFree[k]]);

                if (r * r + g * g + b * b < best)
                {
                    best = r * r + g * g + b * b;
                    slots[v] = sFree[k];
                }
            }
        }
    }
    memset(tiles, 0x88, 8 * 16 * 32);
    for (f = 0; f < 8; f++)
    {
        for (y = 0; y < 24; y++)
        {
            for (x = 0; x < 24; x++)
            {
                u32 v = icon[(y / 8 * 3 + x / 8) * 32 + y % 8 * 4 + x % 8 / 2], px = x + 4, py = y + 4 + sBob[f];
                u8 *to = &tiles[(f * 16 + py / 8 * 4 + px / 8) * 32 + py % 8 * 4 + px % 8 / 2];

                v = slots[x & 1 ? v >> 4 : v & 15];
                *to = px & 1 ? (*to & 15) | v << 4 : (*to & 0xF0) | v;
            }
        }
    }
    Free(icon);
    return TRUE;
}

// ---------------------------------------------------------------- the contact books

enum { IF_ALWAYS, IF_MET, IF_FLAG, IF_NO_FLAG, IF_CLEAR, IF_BADGE, IF_BADGES, IF_VAR, IF_FROM, IF_EARLY_UNOVA, IF_LATER_UNOVA, IF_LATER_BADGES, IF_STRANGER };

struct PwIf { u8 what; u16 a, b; };

struct PwCallLine { struct PwIf when; const u8 *text; };

struct PwContact
{
    u8 device;
    u8 talk;                        // XT_TALK_*: a contact who answers questions on the Xtransceiver's screen
    struct PwIf when;
    const u8 *name;
    const struct PwCallLine *now;   // what they say first: the last of these whose time has come
    const u8 *const *chat;          // then these, one after another
};

#include "data/pw_contacts.h"

static EWRAM_DATA u8 sCalled[ARRAY_COUNT(sContacts)] = {0};

static bool32 IsTrue(const struct PwIf *c)
{
    u32 i, n;

    switch (c->what)
    {
    case IF_MET:            return PW_HasMet(c->a);
    case IF_FLAG:           return FlagGet(c->a);
    case IF_NO_FLAG:        return !FlagGet(c->a);
    case IF_CLEAR:          return PW_IsRegionClear(c->a);
    case IF_BADGE:          return PW_HasBadge(c->a, c->b);
    case IF_VAR:            return VarGet(c->a) >= c->b;
    case IF_FROM:           return PW_GetStartRegion() == c->a;
    case IF_EARLY_UNOVA:    return !FlagGet(FLAG_PW_UNOVA_TIME_SKIP) && PW_HasMet(c->a);
    case IF_LATER_UNOVA:    return FlagGet(FLAG_PW_UNOVA_TIME_SKIP) && PW_HasMet(c->a);
    case IF_LATER_BADGES:
        for (i = n = 0; i < 8; i++)
            n += FlagGet(FLAG_UNOVA2_BADGE01_GET + i) != 0;
        return n >= c->a;
    case IF_STRANGER:       return CALLS_STRANGER(VarGet(VAR_PW_CALLS)) && !(VarGet(VAR_PW_CALLS) & CALLS_YANCY) == !c->a;
    case IF_BADGES:
        for (i = n = 0; i < 8; i++)
            n += PW_HasBadge(c->a, i) != 0;
        return n >= c->b;
    }
    return TRUE;
}

static void BufferCallNames(const struct PwContact *c)
{
    if (c->device == DEVICE_HOLO_CASTER)
        PW_KalosBufferNames();
    else
        PW_XtransceiverCall();
}

u32 PW_ListContacts(u32 device, u8 *ids, u32 max)
{
    u32 i, n = 0;

    for (i = 0; i < ARRAY_COUNT(sContacts) && n < max; i++)
        if (sContacts[i].device == device && IsTrue(&sContacts[i].when))
            ids[n++] = i;
    return n;
}

void PW_GetContactName(u32 id, u8 *dst)
{
    BufferCallNames(&sContacts[id]);
    StringExpandPlaceholders(dst, sContacts[id].name);
}

u32 PW_GetContactTalk(u32 id)
{
    return sContacts[id].talk;
}

void PW_GetContactText(u32 id, u8 *dst)
{
    const struct PwContact *c = &sContacts[id];
    const u8 *text = NULL;
    u32 k, n;

    for (n = 0; c->chat[n] != NULL; n++)
        ;
    for (k = 0; c->now != NULL && c->now[k].text != NULL; k++)
        if (IsTrue(&c->now[k].when))
            text = c->now[k].text;
    k = sCalled[id]++ % (n + (text != NULL));
    if (text == NULL || k != 0)
        text = c->chat[k - (text != NULL)];
    BufferCallNames(c);
    StringExpandPlaceholders(dst, text);
    CleanText(dst);
}

// specialvar: how many contacts a device (VAR_0x8004) has
u16 PW_CountContacts(void)
{
    u8 ids[ARRAY_COUNT(sContacts)];

    return PW_ListContacts(gSpecialVar_0x8004, ids, ARRAY_COUNT(ids));
}

// special: puts a device's (VAR_0x8004) contacts in the menu
void PW_PushContacts(void)
{
    u8 ids[ARRAY_COUNT(sContacts)];
    u32 i, n = PW_ListContacts(gSpecialVar_0x8004, ids, ARRAY_COUNT(ids));

    for (i = 0; i < n; i++)
    {
        struct ListMenuItem item;
        u8 *name = Alloc(100);

        PW_GetContactName(ids[i], name);
        item.name = name;
        item.id = ids[i];
        MultichoiceDynamic_PushElement(item);
    }
}

// special: the Xtransceiver's own list (the script waits for the message)
void PW_OpenXtransContacts(void)
{
    sCall.on = TRUE;
    sCall.trainer = 0;
    PW_XtransList();
}

// special: calls contact VAR_0x8005 (the script waits for the message)
void PW_CallContact(void)
{
    u32 id = gSpecialVar_0x8005;

    if (id >= ARRAY_COUNT(sContacts))
        return;
    if (sContacts[id].talk)
    {
        sCall.on = TRUE;
        sCall.trainer = 0;
        PW_XtransTalk(sContacts[id].talk);
        return;
    }
    PW_GetContactText(id, gStringVar4);
    PW_CallOnDevice(sContacts[id].device);
    ShowPokenavFieldMessage(gStringVar4);
}

// ---------------------------------------------------------------- the choice of device

// special: VAR_0x8004 the device calls come through on, or DEVICE_COUNT: each region's own
void PW_SetCallDevice(void)
{
    u32 v = VarGet(VAR_PW_CALLS) & ~15;

    VarSet(VAR_PW_CALLS, v | (gSpecialVar_0x8004 < DEVICE_COUNT ? gSpecialVar_0x8004 + 1 : 0));
}

// specialvar: the same, as it is now
u16 PW_GetCallDevice(void)
{
    u32 v = CALLS_DEVICE(VarGet(VAR_PW_CALLS));

    return v && v <= DEVICE_COUNT && PW_OwnsDevice(v - 1) ? v - 1 : DEVICE_COUNT;
}

// ---------------------------------------------------------------- Unova's own calls (src/bw_script.c)

enum { W_NOBODY, W_JUNIPER, W_CHEREN, W_BIANCA, W_MOM, W_HUGH, W_STRANGER };

static const u8 *const sWhoNames[] = {NULL, COMPOUND_STRING("JUNIPER: "), COMPOUND_STRING("CHEREN: "), COMPOUND_STRING("BIANCA: "),
    COMPOUND_STRING("MOM: "), COMPOUND_STRING("HUGH: "), COMPOUND_STRING("???: ")};

// who says each line (Black's calls 1-6, Black 2's 1-8)
static const u8 sCallWho[2][9][7] =
{
    {
        [1] = {W_JUNIPER, W_BIANCA, W_JUNIPER, W_CHEREN, W_BIANCA}, [2] = {W_MOM}, [3] = {W_BIANCA},
        [4] = {W_JUNIPER, W_CHEREN, W_JUNIPER, W_BIANCA}, [5] = {W_BIANCA}, [6] = {W_MOM},
    },
    {
        [1] = {W_MOM}, [2] = {W_STRANGER, W_STRANGER}, [3] = {W_STRANGER, W_STRANGER}, [4] = {W_MOM},
        [5] = {W_BIANCA, W_CHEREN, W_BIANCA, W_CHEREN, W_BIANCA},
        [6] = {W_JUNIPER, W_BIANCA, W_JUNIPER, W_CHEREN, W_JUNIPER, W_BIANCA, W_JUNIPER}, [7] = {W_HUGH}, [8] = {W_HUGH},
    },
};

bool32 PW_StartUnovaCall(bool32 black2, u32 call, const u8 *const *lines, u32 count)
{
    u8 *text, *p;
    u32 i, who;

    if (call >= ARRAY_COUNT(sCallWho[0]) || (who = sCallWho[black2][call][0]) == W_NOBODY)
        return FALSE;
    if (who == W_STRANGER && CALLS_STRANGER(VarGet(VAR_PW_CALLS)) == 0)     // the Xtransceiver's owner: their number
        VarSet(VAR_PW_CALLS, VarGet(VAR_PW_CALLS) | 0x0100 | (call == 3 ? CALLS_YANCY : 0));
    StringCopy(gStringVar1, gSaveBlock2Ptr->playerName);
    p = text = Alloc(TEXT_SIZE * 2);
    for (i = 0; i < count && i < ARRAY_COUNT(sCallWho[0][0]) && sCallWho[black2][call][i]; i++)
    {
        p = StringCopy(p, sWhoNames[sCallWho[black2][call][i]]);
        p = StringExpandPlaceholders(p, lines[i]);
        if (p[-1] != CHAR_PROMPT_CLEAR)
            *p++ = CHAR_PROMPT_CLEAR;
    }
    if (p > text)
        p--;
    *p = EOS;
    // (her last words tell which Mom she is: Unova's)
    if (call == (black2 ? 4 : 6) && PW_GetStartRegion() != REGION_UNOVA)
    {
        while (p > text && *p != CHAR_PROMPT_CLEAR)
            p--;
        *p = EOS;
    }
    if (CALLS_DEVICE(VarGet(VAR_PW_CALLS)) == 0)
        PW_CallOnDevice(DEVICE_XTRANSCEIVER);
    ShowPokenavFieldMessage(text);
    Free(text);
    return TRUE;
}

#ifdef PLATFORM_WEB

extern const u8 PWFr_CALL_call[];
extern const u8 PW_MirorB_EventScript_FirstCall[];
extern const u8 PW_Worlds_EventScript_Call[];
extern const u8 PW_Unova2_EventScript_BiancaCall[];

static const u8 *const sTestScripts[] = {PWFr_CALL_call, PW_MirorB_EventScript_FirstCall, PW_Worlds_EventScript_Call, PW_Unova2_EventScript_BiancaCall};

// tests: 0 the device calls come on; 1 calls a contact; 2, 3 Black's and Black 2's call; 4 a Trainer's random call; 5 gives every device; 6 a story's call
__attribute__((used, visibility("default"))) int Web_DebugCall(int what, int value)
{
    switch (what)
    {
    case 0:
        gSpecialVar_0x8004 = value;
        PW_SetCallDevice();
        break;
    case 1:
        gSpecialVar_0x8005 = value;
        PW_CallContact();
        break;
    case 2:
    case 3:
        return PW_DebugUnovaCall(what == 3, value);
    case 4:
        if (PW_StartTrainerCall(value))
            return 2;
        break;
    case 5:
        for (u32 i = 0; i < DEVICE_COUNT; i++)
            if (!PW_OwnsDevice(i))
                PW_DebugToggleDevice(i);
        break;
    case 6:
        ScriptContext_SetupScript(sTestScripts[value]);
        break;
    }
    return 1;
}
#endif
