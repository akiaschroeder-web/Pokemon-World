// Pokémon World: Pokémon pictures bigger than Gen 3's 64x64 (the web port draws a 96x96 sprite, ST_OAM_SHAPE_BIG).
//
// A species with a big front keeps an ordinary 64x64 front (gSpeciesInfo's frontPic: the big picture's middle) for
// every screen; its 96x96 one (one frame, the figure's feet on the row a 64x64 front's are, so it sits in the same
// place) replaces it where the picture goes into a battler's or a sprite manager's buffer (battle, the summary
// screen), which have room for it (MON_PIC_SIZE * MAX_MON_PIC_FRAMES), and the sprite made from that buffer is a
// 96x96 one.
#include "global.h"
#include "decompress.h"
#include "pokemon.h"
#include "sprite.h"
#include "data.h"
#include "pw_big_mon_pics.h"
#include "constants/species.h"

static const u32 sBigFront_MewtwoShadow[] = INCGFX_U32("graphics/pokemon/mewtwo/shadow/front_big.png", ".4bpp.smol");
static const u32 sBigFront_MewtwoShadowMegaX[] = INCGFX_U32("graphics/pokemon/mewtwo/shadow_mega_x/front_big.png", ".4bpp.smol");
static const u32 sBigFront_MewtwoShadowMegaY[] = INCGFX_U32("graphics/pokemon/mewtwo/shadow_mega_y/front_big.png", ".4bpp.smol");

static const struct
{
    u16 species;
    const u32 *frontPic;
} sBigFronts[] =
{
    {SPECIES_MEWTWO_SHADOW,        sBigFront_MewtwoShadow},
    {SPECIES_MEWTWO_SHADOW_MEGA_X, sBigFront_MewtwoShadowMegaX},
    {SPECIES_MEWTWO_SHADOW_MEGA_Y, sBigFront_MewtwoShadowMegaY},
};

const u32 *GetBigMonFrontPic(u32 species)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBigFronts); i++)
    {
        if (sBigFronts[i].species == species)
            return sBigFronts[i].frontPic;
    }
    return NULL;
}

// The buffers holding a big picture now, and the sprite frames and OAM made for each
#define BIG_PIC_SLOTS 8
static struct
{
    const void *data;
    bool8 big;
    struct SpriteFrameImage frames[2];
    struct OamData oam;
} sBigPics[BIG_PIC_SLOTS];

static s32 FindBigPicSlot(const void *data)
{
    s32 i;
    for (i = 0; i < BIG_PIC_SLOTS; i++)
    {
        if (sBigPics[i].data == data)
            return i;
    }
    return -1;
}

void SetBigMonPicAt(const void *data, bool32 big)
{
    s32 i = FindBigPicSlot(data);
    if (!big)
    {
        if (i >= 0)
            sBigPics[i].big = FALSE;
        return;
    }
    if (i < 0)
        i = FindBigPicSlot(NULL);
    if (i < 0)
    {
        for (i = 0; i < BIG_PIC_SLOTS && sBigPics[i].big; i++)
            ;
        if (i == BIG_PIC_SLOTS)
            i = 0;
    }
    sBigPics[i].data = data;
    sBigPics[i].big = TRUE;
}

bool32 IsBigMonPicAt(const void *data)
{
    s32 i = FindBigPicSlot(data);
    return data != NULL && i >= 0 && sBigPics[i].big;
}

// A sprite template for the picture in `data`: if it's a big one, the 96x96 shape and one frame (twice, for the
// species' front animation's frame 1) of its size
void UseBigMonPicTemplate(struct SpriteTemplate *template)
{
    s32 i;
    if (template->images == NULL || !IsBigMonPicAt(template->images[0].data))
        return;
    i = FindBigPicSlot(template->images[0].data);
    sBigPics[i].oam = *template->oam;
    sBigPics[i].oam.shape = ST_OAM_SHAPE_BIG;
    sBigPics[i].oam.size = 0;
    sBigPics[i].frames[0].data = sBigPics[i].data;
    sBigPics[i].frames[0].size = MON_BIG_PIC_SIZE;
    sBigPics[i].frames[1] = sBigPics[i].frames[0];
    template->oam = &sBigPics[i].oam;
    template->images = sBigPics[i].frames;
}
