#include "global.h"
#include "pokemon.h"
#include "battle.h"
#include "event_data.h"
#include "ribbons_unova.h"
#include "constants/battle.h"
#include "constants/opponents.h"

// Pokémon World: our own Unova ribbons (constants/ribbons_unova.h). The descriptions are two lines
// of at most 24 characters, for the Pokénav's ribbon description box.
//
// Storage: a bit each in MON_DATA_UNOVA_RIBBONS, made of spare bits (BoxPokemon.unovaRibbons,
// substruct 0's unovaRibbons2, substruct 1's unovaRibbons3), so the save didn't grow.
//
// Given out: the Champion Ribbon after beating N's final team (trainers 586 / 587, N's Castle)
// or Alder (407); the Subway ribbons when Black's scripts mark a Super Train (or the Wi-Fi
// Train's top rank) beaten (src/bw_cmds_b.inc, the Battle Subway's 0x15A sub-ops 0x0F / 0x1C).
// The Black Ribbon is for the Black Tower and the White Ribbon for the White Treehollow,
// neither of which this game has yet; nothing gives them out.
//
// The icons are the owner's art shrunk to 32x32 and 16 colours, outlined like the game's own
// (graphics/pokenav/ribbons/icons_big.png); nothing shows them yet.

static const u32 sIcon_champion[] = INCBIN_U32("graphics/ribbons/unova/champion.4bpp");
static const u16 sPal_champion[] = INCBIN_U16("graphics/ribbons/unova/champion.gbapal");
static const u32 sIcon_subway_single[] = INCBIN_U32("graphics/ribbons/unova/subway_single.4bpp");
static const u16 sPal_subway_single[] = INCBIN_U16("graphics/ribbons/unova/subway_single.gbapal");
static const u32 sIcon_subway_double[] = INCBIN_U32("graphics/ribbons/unova/subway_double.4bpp");
static const u16 sPal_subway_double[] = INCBIN_U16("graphics/ribbons/unova/subway_double.gbapal");
static const u32 sIcon_subway_multi[] = INCBIN_U32("graphics/ribbons/unova/subway_multi.4bpp");
static const u16 sPal_subway_multi[] = INCBIN_U16("graphics/ribbons/unova/subway_multi.gbapal");
static const u32 sIcon_subway_wifi[] = INCBIN_U32("graphics/ribbons/unova/subway_wifi.4bpp");
static const u16 sPal_subway_wifi[] = INCBIN_U16("graphics/ribbons/unova/subway_wifi.gbapal");
static const u32 sIcon_black[] = INCBIN_U32("graphics/ribbons/unova/black.4bpp");
static const u16 sPal_black[] = INCBIN_U16("graphics/ribbons/unova/black.gbapal");
static const u32 sIcon_white[] = INCBIN_U32("graphics/ribbons/unova/white.4bpp");
static const u16 sPal_white[] = INCBIN_U16("graphics/ribbons/unova/white.gbapal");
static const u32 sIcon_paldea_champion[] = INCBIN_U32("graphics/ribbons/unova/paldea_champion.4bpp");
static const u16 sPal_paldea_champion[] = INCBIN_U16("graphics/ribbons/unova/paldea_champion.gbapal");
static const u32 sIcon_world_champion[] = INCGFX_U32("graphics/ribbons/unova/world_champion.png", ".4bpp");
static const u16 sPal_world_champion[] = INCGFX_U16("graphics/ribbons/unova/world_champion.pal", ".gbapal");

#define RIBBON(_n, _name, _line1, _line2)                                   \
{                                                                           \
    .name = COMPOUND_STRING(_name),                                         \
    .description = {COMPOUND_STRING(_line1), COMPOUND_STRING(_line2)},      \
    .iconGfx = sIcon_##_n,                                                  \
    .iconPal = sPal_##_n,                                                   \
}

const struct UnovaRibbonInfo gUnovaRibbonsInfo[RIBBON_UNOVA_COUNT] =
{
    [RIBBON_UNOVA_CHAMPION]      = RIBBON(champion,      "Unova Champion Ribbon",   "For beating N or Alder", "and saving Unova."),
    [RIBBON_UNOVA_SUBWAY_SINGLE] = RIBBON(subway_single, "Subway Master Ribbon",    "For beating the Battle", "Subway's Super Single."),
    [RIBBON_UNOVA_SUBWAY_DOUBLE] = RIBBON(subway_double, "Double Master Ribbon",    "For beating the Battle", "Subway's Super Double."),
    [RIBBON_UNOVA_SUBWAY_MULTI]  = RIBBON(subway_multi,  "Multi Master Ribbon",     "For beating the Battle", "Subway's Super Multi."),
    [RIBBON_UNOVA_SUBWAY_WIFI]   = RIBBON(subway_wifi,   "Wi-Fi Master Ribbon",     "For the top rank on the", "Battle Subway's Wi-Fi."),
    [RIBBON_UNOVA_BLACK]         = RIBBON(black,         "Black Ribbon",            "For conquering the", "Black Tower's heights."),
    [RIBBON_UNOVA_WHITE]         = RIBBON(white,         "White Ribbon",            "For conquering the", "White Treehollow."),
    [RIBBON_UNOVA_PALDEA_CHAMPION] = RIBBON(paldea_champion, "Paldea Champion Ribbon", "For beating Geeta's", "Paldean League."),
    [RIBBON_UNOVA_WORLD_CHAMPION] = RIBBON(world_champion, "World Champion Ribbon", "For winning the Pokémon", "World Championships."),
};

bool32 HasUnovaRibbon(struct BoxPokemon *boxMon, enum UnovaRibbon ribbon)
{
    if (ribbon >= RIBBON_UNOVA_COUNT)
        return FALSE;
    return (GetBoxMonData(boxMon, MON_DATA_UNOVA_RIBBONS) >> ribbon) & 1;
}

void GiveUnovaRibbon(struct BoxPokemon *boxMon, enum UnovaRibbon ribbon)
{
    u32 bits;

    if (ribbon >= RIBBON_UNOVA_COUNT)
        return;
    bits = GetBoxMonData(boxMon, MON_DATA_UNOVA_RIBBONS) | (1u << ribbon);
    SetBoxMonData(boxMon, MON_DATA_UNOVA_RIBBONS, &bits);
    FlagSet(FLAG_SYS_RIBBON_GET);   // shows the Pokénav's Ribbons menu
}

u32 CountUnovaRibbons(struct BoxPokemon *boxMon)
{
    u32 i, count = 0, bits = GetBoxMonData(boxMon, MON_DATA_UNOVA_RIBBONS);

    for (i = 0; i < RIBBON_UNOVA_COUNT; i++)
        count += (bits >> i) & 1;
    return count;
}

bool32 GiveUnovaRibbonToParty(enum UnovaRibbon ribbon)
{
    u32 i;
    bool32 any = FALSE;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct BoxPokemon *box = &gParties[B_TRAINER_PLAYER][i].box;
        if (!GetBoxMonData(box, MON_DATA_SANITY_HAS_SPECIES) || GetBoxMonData(box, MON_DATA_SANITY_IS_EGG))
            continue;
        if (!HasUnovaRibbon(box, ribbon))
        {
            GiveUnovaRibbon(box, ribbon);
            any = TRUE;
        }
    }
    return any;
}

// special: Geeta's Paldea Champion Ribbon for the party (the Paldea story, Part 4)
void PW_PaldeaGiveChampionRibbon(void)
{
    GiveUnovaRibbonToParty(RIBBON_UNOVA_PALDEA_CHAMPION);
}

void TryGiveUnovaChampionRibbon(u16 trainerId)
{
    if ((gBattleOutcome & ~B_OUTCOME_LINK_BATTLE_RAN) != B_OUTCOME_WON)
        return;
    if (trainerId == TRAINER_BW_N_586 || trainerId == TRAINER_BW_N_587 || trainerId == TRAINER_BW_ALDER_407)
        GiveUnovaRibbonToParty(RIBBON_UNOVA_CHAMPION);
}
