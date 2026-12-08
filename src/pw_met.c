// Pokémon World: has the player met an important character? (the "Region Entry Story Map" doc, Met flags)
// One flag per character for the whole game (FLAG_PW_MET_START + CHAR_x, include/constants/pw_met.h),
// set by the scenes that introduce them (setmet). PW_HasMet() also counts what the story already shows,
// so saves from before the flags, and characters met in an ordinary battle, need no flag:
//   - a Gym Leader once their badge is won, the Elite Four and Champion once that region is cleared;
//   - the opening's characters (professor, rival, neighbour) of the region the player started in;
//   - a professor whose visitor scene has played (src/pw_visitor.c).

#include "global.h"
#include "event_data.h"
#include "pokemon_world.h"
#include "constants/flags.h"
#include "constants/pw_met.h"
#include "constants/vars.h"

enum MetEvidence
{
    MET_FLAG_ONLY,
    MET_BADGE,          // region, badge index
    MET_CLEAR,          // region: its Hall of Fame
    MET_OPENING,        // region: started there (its opening's characters)
    MET_STORY_FLAG,     // a flag the story sets on meeting them
};

struct MetRule
{
    u8 kind;
    u8 region;
    u16 arg;
};

#define BADGE(r, i)  {MET_BADGE, r, i}
#define CLEAR(r)     {MET_CLEAR, r, 0}
#define OPENING(r)   {MET_OPENING, r, 0}
#define STORY(f)     {MET_STORY_FLAG, 0, f}

static const struct MetRule sMetRules[CHAR_COUNT] =
{
    [CHAR_OAK]       = OPENING(REGION_KANTO),
    [CHAR_BLUE]      = OPENING(REGION_KANTO),
    [CHAR_BROCK]     = BADGE(REGION_KANTO, 0),
    [CHAR_MISTY]     = BADGE(REGION_KANTO, 1),
    [CHAR_SURGE]     = BADGE(REGION_KANTO, 2),
    [CHAR_ERIKA]     = BADGE(REGION_KANTO, 3),
    [CHAR_KOGA]      = BADGE(REGION_KANTO, 4),
    [CHAR_SABRINA]   = BADGE(REGION_KANTO, 5),
    [CHAR_BLAINE]    = BADGE(REGION_KANTO, 6),
    [CHAR_GIOVANNI]  = BADGE(REGION_KANTO, 7),
    [CHAR_LORELEI]   = CLEAR(REGION_KANTO),
    [CHAR_BRUNO]     = CLEAR(REGION_KANTO),
    [CHAR_AGATHA]    = CLEAR(REGION_KANTO),
    [CHAR_LANCE]     = CLEAR(REGION_KANTO),

    [CHAR_ELM]       = OPENING(REGION_JOHTO),
    [CHAR_SILVER]    = OPENING(REGION_JOHTO),
    [CHAR_LYRA]      = OPENING(REGION_JOHTO),
    [CHAR_FALKNER]   = BADGE(REGION_JOHTO, 0),
    [CHAR_BUGSY]     = BADGE(REGION_JOHTO, 1),
    [CHAR_WHITNEY]   = BADGE(REGION_JOHTO, 2),
    [CHAR_MORTY]     = BADGE(REGION_JOHTO, 3),
    [CHAR_CHUCK]     = BADGE(REGION_JOHTO, 4),
    [CHAR_JASMINE]   = BADGE(REGION_JOHTO, 5),
    [CHAR_PRYCE]     = BADGE(REGION_JOHTO, 6),
    [CHAR_CLAIR]     = BADGE(REGION_JOHTO, 7),
    [CHAR_WILL]      = CLEAR(REGION_JOHTO),
    [CHAR_KAREN]     = CLEAR(REGION_JOHTO),

    [CHAR_BIRCH]       = OPENING(REGION_HOENN),
    [CHAR_HOENN_RIVAL] = OPENING(REGION_HOENN),
    [CHAR_ROXANNE]   = BADGE(REGION_HOENN, 0),
    [CHAR_BRAWLY]    = BADGE(REGION_HOENN, 1),
    [CHAR_WATTSON]   = BADGE(REGION_HOENN, 2),
    [CHAR_FLANNERY]  = BADGE(REGION_HOENN, 3),
    [CHAR_NORMAN]    = BADGE(REGION_HOENN, 4),
    [CHAR_WINONA]    = BADGE(REGION_HOENN, 5),
    [CHAR_TATE_LIZA] = BADGE(REGION_HOENN, 6),
    [CHAR_JUAN]      = BADGE(REGION_HOENN, 7),
    [CHAR_SIDNEY]    = CLEAR(REGION_HOENN),
    [CHAR_PHOEBE]    = CLEAR(REGION_HOENN),
    [CHAR_GLACIA]    = CLEAR(REGION_HOENN),
    [CHAR_DRAKE]     = CLEAR(REGION_HOENN),
    [CHAR_WALLACE]   = CLEAR(REGION_HOENN),

    [CHAR_ROWAN]            = OPENING(REGION_SINNOH),
    [CHAR_SINNOH_RIVAL]     = OPENING(REGION_SINNOH),
    [CHAR_SINNOH_ASSISTANT] = OPENING(REGION_SINNOH),
    [CHAR_ROARK]     = BADGE(REGION_SINNOH, 0),
    [CHAR_GARDENIA]  = BADGE(REGION_SINNOH, 1),
    [CHAR_MAYLENE]   = BADGE(REGION_SINNOH, 2),
    [CHAR_WAKE]      = BADGE(REGION_SINNOH, 3),
    [CHAR_FANTINA]   = BADGE(REGION_SINNOH, 4),
    [CHAR_BYRON]     = BADGE(REGION_SINNOH, 5),
    [CHAR_CANDICE]   = BADGE(REGION_SINNOH, 6),
    [CHAR_VOLKNER]   = BADGE(REGION_SINNOH, 7),
    [CHAR_AARON]     = CLEAR(REGION_SINNOH),
    [CHAR_BERTHA]    = CLEAR(REGION_SINNOH),
    [CHAR_FLINT]     = CLEAR(REGION_SINNOH),
    [CHAR_LUCIAN]    = CLEAR(REGION_SINNOH),
    [CHAR_CYNTHIA]   = CLEAR(REGION_SINNOH),

    [CHAR_CHEREN]    = OPENING(REGION_UNOVA),
    [CHAR_BIANCA]    = OPENING(REGION_UNOVA),
    [CHAR_JUNIPER]   = OPENING(REGION_UNOVA),
    [CHAR_CILAN_TRIO] = BADGE(REGION_UNOVA, 0),
    [CHAR_LENORA]    = BADGE(REGION_UNOVA, 1),
    [CHAR_BURGH]     = BADGE(REGION_UNOVA, 2),
    [CHAR_ELESA]     = BADGE(REGION_UNOVA, 3),
    [CHAR_CLAY]      = BADGE(REGION_UNOVA, 4),
    [CHAR_SKYLA]     = BADGE(REGION_UNOVA, 5),
    [CHAR_BRYCEN]    = BADGE(REGION_UNOVA, 6),
    [CHAR_DRAYDEN]   = BADGE(REGION_UNOVA, 7),
    [CHAR_SHAUNTAL]  = CLEAR(REGION_UNOVA),
    [CHAR_GRIMSLEY]  = CLEAR(REGION_UNOVA),
    [CHAR_CAITLIN]   = CLEAR(REGION_UNOVA),
    [CHAR_MARSHAL]   = CLEAR(REGION_UNOVA),

    [CHAR_HOP]       = OPENING(REGION_GALAR),
    [CHAR_LEON]      = OPENING(REGION_GALAR),
    [CHAR_MAGNOLIA]  = OPENING(REGION_GALAR),
    [CHAR_SONIA]     = OPENING(REGION_GALAR),
    // Galar's badges are the SwSh hack's (FireRed's badge flags)
    [CHAR_MILO]      = STORY(FLAG_SWSH_0820),
    [CHAR_NESSA]     = STORY(FLAG_SWSH_0821),
    [CHAR_KABU]      = STORY(FLAG_SWSH_0822),
    [CHAR_BEA_ALLISTER] = STORY(FLAG_SWSH_0823),
    [CHAR_OPAL]      = STORY(FLAG_SWSH_0824),
    [CHAR_GORDIE_MELONY] = STORY(FLAG_SWSH_0825),
    [CHAR_PIERS]     = STORY(FLAG_SWSH_0826),
    [CHAR_RAIHAN]    = STORY(FLAG_SWSH_0827),
};

// The professor whose visitor scene introduces them (the visitor's starter flags)
static const u16 sVisitorProfessors[][2] =
{
    {CHAR_OAK,      FLAG_PW_VISITOR_STARTER_KANTO},
    {CHAR_ELM,      FLAG_PW_VISITOR_STARTER_JOHTO},
    {CHAR_BIRCH,    FLAG_PW_VISITOR_STARTER_HOENN},
    {CHAR_ROWAN,    FLAG_PW_VISITOR_STARTER_SINNOH},
    {CHAR_JUNIPER,  FLAG_PW_VISITOR_STARTER_UNOVA},
    {CHAR_MAGNOLIA, FLAG_PW_VISITOR_STARTER_GALAR},
};

bool32 PW_HasMet(u32 character)
{
    const struct MetRule *rule;
    u32 i;

    if (character >= CHAR_COUNT)
        return FALSE;
    if (FlagGet(FLAG_PW_MET_START + character))
        return TRUE;
    for (i = 0; i < ARRAY_COUNT(sVisitorProfessors); i++)
        if (sVisitorProfessors[i][0] == character && FlagGet(sVisitorProfessors[i][1]))
            return TRUE;
    rule = &sMetRules[character];
    switch (rule->kind)
    {
    case MET_BADGE:
        return PW_HasBadge(rule->region, rule->arg);
    case MET_CLEAR:
        return PW_IsRegionClear(rule->region);
    case MET_OPENING:
        return PW_GetStartRegion() == rule->region && FlagGet(FLAG_SYS_POKEMON_GET);
    case MET_STORY_FLAG:
        return FlagGet(rule->arg);
    }
    return FALSE;
}

void PW_SetMet(u32 character)
{
    if (character < CHAR_COUNT)
        FlagSet(FLAG_PW_MET_START + character);
}

// specialvar (checkmet): VAR_0x8004 = CHAR_x
bool8 PW_CheckMet(void)
{
    return PW_HasMet(gSpecialVar_0x8004);
}
