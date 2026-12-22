// Pokémon World: has the player met an important character? (the "Region Entry Story Map" doc, Met flags)
// One flag per character for the whole game (FLAG_PW_MET_START + CHAR_x, include/constants/pw_met.h),
// set by the scenes that introduce them (setmet). PW_HasMet() also counts what the story already shows,
// so saves from before the flags, and characters met in an ordinary battle, need no flag:
//   - a Gym Leader once their badge is won, the Elite Four and Champion once that region is cleared;
//   - the opening's characters (professor, rival, neighbour) of the region the player started in;
//   - a professor whose visitor scene has played (src/pw_visitor.c).

#include "global.h"
#include "constants/characters.h"
#include "event_data.h"
#include "pokemon_world.h"
#include "regions.h"
#include "string_util.h"
#include "constants/flags.h"
#include "constants/pw_met.h"
#include "constants/vars.h"

enum MetEvidence
{
    MET_FLAG_ONLY,
    MET_BADGE,          // region, badge index
    MET_CLEAR,          // region: its Hall of Fame
    MET_OPENING,        // region: started there (its opening's characters)
    MET_STEVEN,         // his scenes: Granite Cave (the Letter), the later Kanto's Safari Zone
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
    [CHAR_STEVEN]    = {MET_STEVEN, 0, 0},
    [CHAR_BILL]      = STORY(FLAG_GOT_SS_TICKET),   // FireRed: the S.S. Ticket from his cottage
    [CHAR_BROCK]     = BADGE(REGION_KANTO, 0),
    [CHAR_MISTY]     = BADGE(REGION_KANTO, 1),
    [CHAR_SURGE]     = BADGE(REGION_KANTO, 2),
    [CHAR_ERIKA]     = BADGE(REGION_KANTO, 3),
    [CHAR_KOGA]      = BADGE(REGION_KANTO, 4),
    [CHAR_SABRINA]   = BADGE(REGION_KANTO, 5),
    [CHAR_BLAINE]    = BADGE(REGION_KANTO, 6),
    [CHAR_GIOVANNI]  = BADGE(REGION_KANTO, 7),
    [CHAR_FUJI]      = STORY(FLAG_RESCUED_MR_FUJI),   // FireRed: rescued from the Pokémon Tower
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
    case MET_STEVEN:
        return FlagGet(FLAG_DELIVERED_STEVEN_LETTER) || VarGet(VAR_KANTO_SAFARI_ZONE_PROGRESS) != 0;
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

// ---- Whose PC the Pokémon storage is: each region's own keeper, named once the player has met them there ----
static const u8 *PcOwner(void)
{
    switch (GetCurrentRegion())
    {
    case REGION_KANTO:
    case REGION_JOHTO:      // Bill in both: his cottage, or Ecruteak's Pokémon Center
        return PW_HasMet(CHAR_BILL) || FlagGet(FLAG_SYS_PC_BILL) ? COMPOUND_STRING("BILL'S") : NULL;
    case REGION_HOENN:      // (a save from before her own flag: her Lotad Doll)
        return FlagGet(FLAG_PW_MET_LANETTE) || FlagGet(FLAG_RECEIVED_DOLL_LANETTE) ? COMPOUND_STRING("LANETTE'S") : NULL;
    case REGION_SINNOH:     // (before: her Eevee)
        return FlagGet(FLAG_PW_MET_BEBE) || FlagGet(FLAG_SN_RECEIVED_EEVEE) ? COMPOUND_STRING("BEBE'S") : NULL;
    case REGION_UNOVA:      // the flags Black's (2413) and Black 2's (2411) own PC script asks for her name
        return FlagGet(FLAG_UNOVA_START + 2413) || FlagGet(FLAG_UNOVA2_START + 2411) ? COMPOUND_STRING("AMANITA'S") : NULL;
    default:
        return NULL;
    }
}

bool32 PW_PcOwnerMet(void)
{
    return PcOwner() != NULL;
}

const u8 *PW_PcOwnerName(void)
{
    const u8 *name = PcOwner();
    return name ? name : COMPOUND_STRING("SOMEONE'S");
}

// specialvar (checkmet): VAR_0x8004 = CHAR_x
bool8 PW_CheckMet(void)
{
    return PW_HasMet(gSpecialVar_0x8004);
}

// ---- Characters met in more than one region (docs/pw_cross_region_rewrites.md) --------------------
// tools/pokemon_world/cross_region_lines.py writes the lines; each replaces one original line when its
// condition holds, the first that holds winning. An INTRO entry marks the character met (with no text it
// keeps the original line).
enum CrossRegionCond
{
    PWX_ALWAYS,
    PWX_INTRO,              // not met yet
    PWX_MET,
    PWX_MET_JOHTO,          // met, and has Johto badges
    PWX_MET_NO_JOHTO,       // met, no Johto badges
    PWX_NO_JOHTO,           // no Johto badges: didn't come to the later Kanto through Johto
    PWX_NOT_JOHTO_START,
    PWX_FR_CHAMP,           // FireRed's League beaten
    PWX_MET_FR_CHAMP,
    PWX_FLAG,               // the entry's flag is set
    PWX_SINNOH_CLEAR,       // Sinnoh's League beaten (Cynthia's Giratina Trainer)
};

struct CrossRegionLine
{
    const u8 *original;
    const u8 *text;         // NULL: the original line
    u16 flag;
    u8 character;
    u8 cond;
};

struct CrossRegionBwLine
{
    u16 file, msg;
    const u8 *text;
    u8 character;
    u8 cond;
};

#define CHAR_NONE 0xFF
#include "data/pw_cross_region_lines.h"
#undef CHAR_NONE

static bool32 CrossRegionApplies(u32 cond, u32 character, u32 flag)
{
    bool32 met = PW_HasMet(character);
    bool32 johto = PW_CountBadges(REGION_JOHTO) != 0;
    switch (cond)
    {
    case PWX_INTRO:           return !met;
    case PWX_MET:             return met;
    case PWX_MET_JOHTO:       return met && johto;
    case PWX_MET_NO_JOHTO:    return met && !johto;
    case PWX_NO_JOHTO:        return !johto;
    case PWX_NOT_JOHTO_START: return PW_GetStartRegion() != REGION_JOHTO;
    case PWX_FR_CHAMP:        return PW_IsRegionClear(REGION_KANTO);
    case PWX_MET_FR_CHAMP:    return met && PW_IsRegionClear(REGION_KANTO);
    case PWX_FLAG:            return FlagGet(flag);
    case PWX_SINNOH_CLEAR:    return PW_IsRegionClear(REGION_SINNOH);
    }
    return TRUE;
}

// a field line: the version for this player, or NULL if none applies
static const u8 *CrossRegionFieldLine(const u8 *text)
{
    // the line last given out: asking again for the same line (a trainer's intro is fetched more than once)
    // gets the same version, even though the first ask marked the character met
    static const u8 *sLastOriginal, *sLastText;
    u32 i;

    if (text == sLastOriginal)
        return sLastText;
    for (i = 0; i < ARRAY_COUNT(sCrossRegionLines); i++)
    {
        const struct CrossRegionLine *l = &sCrossRegionLines[i];
        if (l->original != text || !CrossRegionApplies(l->cond, l->character, l->flag))
            continue;
        if (l->cond == PWX_INTRO)
            PW_SetMet(l->character);
        if (l->text == NULL)
            continue;
        sLastOriginal = text;
        sLastText = l->text;
        return l->text;
    }
    return NULL;
}

// ---- Unova: Black's own lines for a visitor (bw_script.c's Message() asks here first) ----------
// Black's scenes run Black's scripts and text, so a first meeting is a different line of text rather
// than a different script: (text file, message) -> the visitor's line. NOT_MET lines are the
// character's introduction (showing one counts as meeting them); VISITOR lines are for any visitor
// (they leave out a past only Black's own hero had).
enum { OV_NOT_MET, OV_VISITOR };
#define OV_ANYONE 0xFF   // a VISITOR line that is no character's introduction

struct BwTextOverride
{
    u16 file, msg;
    u8 character, when;
    const u8 *text;
};

static const struct BwTextOverride sBwTextOverrides[] =
{
    // Castelia: Cheren outside the Gym, Burgh, then Bianca at Prime Pier (text file 36)
    {36, 0, CHAR_CHEREN, OV_NOT_MET, COMPOUND_STRING("Cheren: Hey. You're a Trainer,\naren't you?\pI'm Cheren. I'm from Nuvema Town,\nall the way down south.\pI just challenged the Gym Leader Burgh.\p")},
    {36, 3, CHAR_BURGH, OV_NOT_MET, COMPOUND_STRING("Burgh: Ah hah!\pA Trainer I haven't seen around\nCastelia before!\pI'm Burgh, the Gym Leader here.\nAnd you are...? {STR_VAR_1}, is it?\pCome to challenge the Gym, I suppose?\p")},
    {36, 4, CHAR_BURGH, OV_NOT_MET, COMPOUND_STRING("Burgh: Ah hah!\pA Trainer I haven't seen around\nCastelia before!\pI'm Burgh, the Gym Leader here.\nAnd you are...? {STR_VAR_1}, is it?\pCome to challenge the Gym, I suppose?\p")},
    {36, 19, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: W-wait!\pUm, {STR_VAR_1}, right? I'm Bianca!\nYou come, too! Please!\p")},
    // Castelia Gate: Bianca's battle (text file 56), promised over the Xtransceiver in Black
    {56, 0, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: Heeey! You're a Trainer, right?\pI'm Bianca, from Nuvema Town!\pI've been dying to battle someone\nnew! So, let's have a Pokémon battle!\p")},
    {56, 1, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: Hello! You're a Trainer, right?\pI'm Bianca, from Nuvema Town!\pI've been dying to battle someone\nnew! So, let's have a Pokémon battle!\p")},
    // Nimbasa (Anville and Castelia visitors) and Chargestone Cave (Mistralton visitors): N
    {69, 0, CHAR_N, OV_NOT_MET, COMPOUND_STRING("N: You're looking for Team Plasma,\nright?\pMy name is N.\pThey ran into the amusement park.\nCome with me.\p")},
    {203, 2, CHAR_N, OV_NOT_MET, COMPOUND_STRING("N: Ah, yes. We haven't met.\nMy name is N.\pThat was the Shadow Triad, just now.\nGhetsis enlisted them in Team Plasma.\pApparently, they were the ones who\nprepared the Galvantula nest\lat the cave entrance.\p")},
    // A visitor plays Black's story in order from Accumula (src/pw_visitor.c), so they meet Cheren
    // after Plasma's speech and Bianca on Route 2, and nobody grew up with them in Nuvema.
    // Accumula: Cheren calls the visitor over to meet N (text file 436)
    // Route 2: Bianca's first battle (351)
    {351, 7, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: Ohhhhh! Hi!\pYou're {STR_VAR_1}, right? The Trainer\nfrom far away! I'm Bianca!\pCheren told me all about you!\p")},
    {351, 8, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: Hey! You're {STR_VAR_1}, right?\nThe Trainer from far away!\pI'm Bianca! Cheren told me all\nabout you!\p")},
    // Wellspring Cave: Cheren's double battle (356)
    {356, 8, CHAR_CHEREN, OV_VISITOR, COMPOUND_STRING("{STR_VAR_1}!\pWe haven't known each other long,\nbut I've got your back when it counts.\pLet's show them how it's done!\p")},
    // Route 5 / Nimbasa: Juniper's freebies and Cheren on the Pokédex (95)
    {95, 6, CHAR_JUNIPER, OV_VISITOR, COMPOUND_STRING("I know you came to Unova to see the\nworld, not just to fill in Pokédex\lpages.\pSo please, remember to enjoy your\njourney!\p")},
    {95, 8, CHAR_CHEREN, OV_VISITOR, COMPOUND_STRING("Cheren: It seems the Professor\ngave us the Pokédex as a reason\lto send us on a journey.\pAt least, that's what my mom told me.\pThey wanted us to go out and see the\nworld, so my mom and Bianca's mom\lmade a request to Professor Juniper.\pI suppose that's why you came to\nUnova, too. To see the world.\p")},
    // Castelia Gate: Bianca after her battle (56)
    {56, 4, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: I'll never be a strong Trainer\nlike you or Cheren or Iris, but...\pYou know, since Cheren and I left\nNuvema Town, I've met a lot of people\land I've been thinking about what I\lwant to do in life!\pWhen you look at it that way, Pokémon\nhave given me a lot of new experiences.\p")},
    // Nimbasa: where are you from? (65)
    {65, 8, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Where are you from?\pReally? Another region?\nYou've come a long way!")},
    // Mistralton: Cedric Juniper, Skyla (112)
    {112, 4, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Excuse me! I was a little excited\nand forgot my manners.\pMy name is Juniper, too! Cedric Juniper.\pHeh! The professor who welcomed you\nto Unova is my daughter!\pThat girl has told me a lot about you.\pIt really makes my day to meet you!\p")},
    {112, 9, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Cedric: Oh! I forgot my introductions!\nSkyla, this is a friend of my\ldaughter's.\p{STR_VAR_1} came all the way from\nanother region to see Unova.\p")},
    {112, 23, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("OK, OK, got it.\pSo {STR_VAR_2} came from another\nregion on a journey to see the world,\land Unova's the latest stop.\p")},
    // Icirrus: Cheren (118)
    {118, 10, CHAR_CHEREN, OV_VISITOR, COMPOUND_STRING("Cheren: {STR_VAR_1}, I've been talking\nwith Bianca, and I'm wondering...\pSince I left Nuvema Town, has\nsomething about me...changed?\pThinking about what I want to do...\nThinking about what I should do...\pIt felt like there was nothing...\pHave I really become stronger?\nOr is it just my Pokémon that have?\pI don't know anymore!\p")},
    // Opelucid: Juniper after the eighth Badge (125)
    {125, 66, CHAR_JUNIPER, OV_VISITOR, COMPOUND_STRING("More importantly, aren't you amazing!\pYou have all eight of Unova's Gym\nBadges now, right?\pYou've become so strong!\pYou probably don't even know it, but\nyou've changed a lot since you came\lto Unova.\pWell then, I'll show you where such a\nstrong Trainer should head next!\p")},
    // Dragonspiral Tower: Cedric meets Bianca (213)
    {213, 3, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Cedric: Oh, {STR_VAR_1}!\pAnd you must be Bianca.\pI'm the other Professor Juniper.\pThe Professor Juniper who gave you\nboth your first Unova Pokémon is my\ldaughter.\p")},
    // Nuvema: Cheren's mom (433)
    {433, 3, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Cheren's Mom: Why, {STR_VAR_1}.\pCheren's told me about you. A Trainer\nfrom another region!\pDon't worry! You'll always have\nPokémon by your side.")},
    // Whole scenes for a visitor: Accumula, Route 2, Striaton, Driftveil, Opelucid, and the hero's house in
    // Nuvema, which is a guest house for them (its Mom isn't theirs)
    {436, 26, CHAR_CHEREN, OV_VISITOR, COMPOUND_STRING("Cheren: My name is Cheren.\pAnd this is {STR_VAR_1}, who's traveled\nhere from another region.\pI was asked to complete the Pokédex,\nand I just left on my journey.\pMy main goal is to become the\nChampion, though.\p")},
    {436, 30, CHAR_CHEREN, OV_VISITOR, COMPOUND_STRING("Cheren: Huh... Strange guy.\pBut I'm not going to worry about it.\nTrainers and Pokémon help each other\lout! You must know that even better\lthan I do.\pListen, I'm going on ahead. I want\nto battle the Gym Leader in the next\ltown--Striaton City.\pIt'll be my first Gym. I've got a\nlot of catching up to do if I want\lto battle someone like you!\p")},
    {351, 9, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: Hey, listen! Let's have a\nPokémon battle! Pleeeease?\pI've never, ever battled a Trainer\nfrom another region before!\pI bet I'll learn tons! Ready or not,\nhere I come!\p")},
    {351, 10, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: Woo-hoo! You really are\nstrong, {STR_VAR_1}! So that's what it's\llike!\pI'm gonna work hard on training my\nPokémon, so one day I can give you a\lreal battle! OK, bye-bye!\p")},
    {437, 12, CHAR_BIANCA, OV_NOT_MET, COMPOUND_STRING("Bianca: Ooh! What should I buy?\nPotions and Poké Balls are\ldefinitely important.\pOh! Sorry! Are you a Trainer, too?\nI'm Bianca! I only just got my first\lPokémon!\p")},
    {14, 0, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Fennel: So you're the Trainer from\nanother region Juniper told me\labout!\pOh, the stairs are right here!\p")},
    {15, 7, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Fennel: You've traveled a long way\nto see Unova's Pokémon. Even\lTrainers from far away can help my\lresearch!\pOops! I got distracted! Please bring\nme some of the Dream Mist that Munna\lgives off in the Dreamyard!\p")},
    {101, 23, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: Wow! You're still so strong,\n{STR_VAR_1}!\pI'm not that strong, so I don't know\nhow to say it, but I think you're\lway tuned in to how your Pokémon\lfeel!\pOh, you know what! I want to share\nthis HM with you, {STR_VAR_1}!\p")},
    {125, 68, CHAR_JUNIPER, OV_VISITOR, COMPOUND_STRING("Oh, that just made me think of when\nyou first came to Unova.\p{STR_VAR_1}? Are you glad you set out on\na journey here?\p")},
    {125, 69, CHAR_JUNIPER, OV_VISITOR, COMPOUND_STRING("Professor Juniper: Oh! That's OK,\ndon't worry! You don't have to tell\lme everything.\pBut I'm very happy that you came to\nUnova, and that you met Cheren and\lBianca!\pBecause Pokémon create chances to\nmeet more wonderful people and\lPokémon!\p")},
    {125, 70, CHAR_JUNIPER, OV_VISITOR, COMPOUND_STRING("Professor Juniper: Thanks! That's\nthe greatest answer you could give!\pI was really happy to be able to\nwelcome you to Unova!\pBecause Pokémon create chances to\nmeet more wonderful people and\lPokémon!\p")},
    {428, 32, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Nuvema Town Guest House Trainers\nWelcome!")},
    {429, 12, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: Oh, hello! You must be the\nTrainer from far away! Professor\lJuniper said you might stop by.\pThis is Nuvema's guest house. You\nand your Pokémon should take a\lbreak. Good Trainers don't push\ltheir Pokémon too hard.\p")},
    {429, 13, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: You and your Pokémon should\nall be filled with energy again!\lNow, you can go anywhere!\p")},
    {429, 14, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: I wonder where in Unova you'll\ngo next and what kind of Pokémon\lyou'll meet.\p")},
    {429, 15, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: Hello, {STR_VAR_1}! Welcome to\nNuvema Town's guest house!\pProfessor Juniper sends all her\nvisitors here.\pYou and your Pokémon should rest a\nlittle! Good Trainers don't push their\lPokémon too hard.\p")},
    {429, 16, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: Great! You and your Pokémon\nlook raring to go, {STR_VAR_1}.\pBest get back to your journey!\p")},
    {429, 17, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: {STR_VAR_1}, are you being kind to\nyour Pokémon?\pPokémon work so hard to help you\nout! I can tell yours are very fond\lof you.\p")},
    {429, 18, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: You know, my husband went on a\njourney with Pokémon, just as you\lare!\pWe met during his trip... He was a\nvisitor here, too!\p")},
    {429, 19, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: How are things going? Have you\ncaught many of Unova's Pokémon?\pThe professor always loves to hear\nabout them!\p")},
    {429, 20, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: I wonder what Cheren and\nBianca will find during their\ltravels. What they really want from\llife...\pIf they figure that out for\nthemselves, I think their journeys\lwill prove to be all they could hope\lfor!\p")},
    {429, 21, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: {STR_VAR_1}! Welcome back!\pSounds like you've been through a\nlot! You should rest a little bit!\p")},
    {429, 22, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: Oh, my! You and your Pokémon\nlook full of bounce!\pYour own mother must be so proud of\nyou. Do call home once in a while,\lwon't you?\pPlease be careful! There's always a\nroom for you here!\p")},
    {429, 23, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("“Host”: Welcome back, {STR_VAR_1}.\pSeems like you've been through many\namazing things, is it not so?\p")},
    {429, 24, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("“Host”: Incredible, really.\nAmazing, absolutely, meeting these\ltwo Pokémon of legend!\p")},
    {429, 25, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("“Host”: Ah, ah, this is...\p")},
    {429, 26, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("“Host”: Oh! I still wear my\ndisguise! Pardon! Or, rather, let me\lintroduce myself.\p")},
    {429, 34, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: ...That's a Super Rod, right?\p")},
    {429, 36, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: Weren't we talking about Team\nPlasma's Seven Sages? What does this\lhave to do with looking for those\lpeople?\p")},
    {429, 37, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Looker: I see. It is truly the good\ninnkeeper to ask so! What a\lmagnificent question! I admire it.\pIt is my pleasure to answer.\nAbsolutely nothing!\p")},
    {429, 40, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: I see...\p")},
    {429, 42, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("Host: People from the International\nPolice are kind of...unique, aren't\lthey?\pWell, no worries. You've come this\nfar on your own. I think you should\ljust do what you want to do!\p")},
    {430, 60, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("It's a flat-screen television for\nthe guests!")},
    {430, 61, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("It's a guest bed. The sheets are\nfreshly washed and smell great!")},
    {430, 62, OV_ANYONE, OV_VISITOR, COMPOUND_STRING("It's a guest bed. It hasn't been\nmade yet!")},
};

const u8 *PW_BwTextOverride(u16 file, u16 msg)
{
    // the line last given out, so asking again for the same one (a re-layout) still gets it after
    // the first ask marked the character met
    static u16 sLastFile = 0xFFFF, sLastMsg;
    static const u8 *sLastText;
    u32 i;

    if (file == sLastFile && msg == sLastMsg)
        return sLastText;
    // characters met in other regions (anyone, not only visitors)
    for (i = 0; i < ARRAY_COUNT(sCrossRegionBwLines); i++)
    {
        const struct CrossRegionBwLine *o = &sCrossRegionBwLines[i];
        if (o->file != file || o->msg != msg || !CrossRegionApplies(o->cond, o->character, 0))
            continue;
        if (o->cond == PWX_INTRO)
            PW_SetMet(o->character);
        if (o->text == NULL)
            continue;
        sLastFile = file;
        sLastMsg = msg;
        sLastText = o->text;
        return o->text;
    }
    if (!PW_IsVisitor(REGION_UNOVA))
        return NULL;
    for (i = 0; i < ARRAY_COUNT(sBwTextOverrides); i++)
    {
        const struct BwTextOverride *o = &sBwTextOverrides[i];
        if (o->file != file || o->msg != msg)
            continue;
        if (o->when == OV_NOT_MET)
        {
            if (PW_HasMet(o->character))
                continue;
            PW_SetMet(o->character);
        }
        sLastFile = file;
        sLastMsg = msg;
        sLastText = o->text;
        return o->text;
    }
    sLastFile = 0xFFFF;
    return NULL;
}

// Black's TV (text file 462) ranks "Nuvema Town's {player}": a visitor isn't from Nuvema, so the
// town is left out (bw_script.c Message() asks here after the overrides above)
const u8 *PW_BwTextVisitorTown(u16 file, const u8 *text)
{
    static const u8 sNuvemas[] = _("Nuvema Town's ");
    static EWRAM_DATA u8 sBuf[600] = {0};
    const u8 *p;
    u32 n = 0, k;

    if (file != 462 || text == NULL || !PW_IsVisitor(REGION_UNOVA))
        return text;
    for (p = text; *p != EOS; p++)
    {
        for (k = 0; sNuvemas[k] != EOS && p[k] == sNuvemas[k]; k++)
            ;
        if (sNuvemas[k] == EOS)
            break;
    }
    if (*p == EOS)
        return text;
    for (p = text; *p != EOS && n < sizeof(sBuf) - 1; )
    {
        for (k = 0; sNuvemas[k] != EOS && p[k] == sNuvemas[k]; k++)
            ;
        if (sNuvemas[k] == EOS)
        {
            p += k;
            continue;
        }
        sBuf[n++] = *p++;
    }
    sBuf[n] = EOS;
    return sBuf;
}

// ---- Black 2 (later Unova): its lines for a visitor (bw_script.c's Message() asks here first) -----
// docs/unova/later_unova_rewrites.md, generated by tools/pokemon_world/bw/b2_rewrites.py. Black 2's
// lines are for a new Trainer from Aspertia; ours may know the cast, or be Black's own hero
// (FLAG_PW_UNOVA_CLEAR). For each line the first entry whose condition holds wins; a line with a
// character marks them met.
enum
{
    B2RW_ALL,
    B2RW_STRANGER,     // the character hasn't been met
    B2RW_KNOWN,        // met (in Black, another region) or Black's hero
    B2RW_HERO,         // Black's hero
    B2RW_HERO_HOME,    // Black's hero who started in Unova (Nuvema is home)
    B2RW_HERO_AWAY,    // Black's hero from another region
    B2RW_NOT_HERO,
    B2RW_ALL_REGION,   // anyone; the start region's name in gStringVar3
    B2RW_N_KEPT,       // the player let N keep his dragon (FLAG_PW_N_KEPT_DRAGON)
};
#define CHAR_NONE 0xFF

struct B2Rewrite
{
    u16 file, msg;
    u8 when, character;
    const u8 *text;
};

#include "data/b2_rewrites.h"

static const u8 *const sRegionNames[REGIONS_COUNT] =
{
    [REGION_NONE] = COMPOUND_STRING("far away"),
    [REGION_KANTO] = COMPOUND_STRING("Kanto"),
    [REGION_JOHTO] = COMPOUND_STRING("Johto"),
    [REGION_HOENN] = COMPOUND_STRING("Hoenn"),
    [REGION_SINNOH] = COMPOUND_STRING("Sinnoh"),
    [REGION_UNOVA] = COMPOUND_STRING("Nuvema Town"),
    [REGION_KALOS] = COMPOUND_STRING("Kalos"),
    [REGION_ALOLA] = COMPOUND_STRING("Alola"),
    [REGION_GALAR] = COMPOUND_STRING("Galar"),
    [REGION_HISUI] = COMPOUND_STRING("Hisui"),
    [REGION_PALDEA] = COMPOUND_STRING("Paldea"),
};

static bool32 B2RewriteApplies(const struct B2Rewrite *r)
{
    bool32 hero = FlagGet(FLAG_PW_UNOVA_CLEAR);
    switch (r->when)
    {
    case B2RW_STRANGER:  return !hero && !PW_HasMet(r->character);
    case B2RW_KNOWN:     return hero || PW_HasMet(r->character);
    case B2RW_HERO:      return hero;
    case B2RW_HERO_HOME: return hero && PW_GetStartRegion() == REGION_UNOVA;
    case B2RW_HERO_AWAY: return hero && PW_GetStartRegion() != REGION_UNOVA;
    case B2RW_NOT_HERO:  return !hero;
    case B2RW_N_KEPT:    return FlagGet(FLAG_PW_N_KEPT_DRAGON);
    }
    return TRUE;
}

const u8 *PW_B2TextOverride(u16 file, u16 msg)
{
    // the line last given out: asking again for the same one (a re-layout) gets the same version, even
    // though the first ask marked its character met
    static u16 sLastFile = 0xFFFF, sLastMsg;
    static const u8 *sLastText;
    u32 i;

    if (file == sLastFile && msg == sLastMsg)
        return sLastText;
    sLastFile = 0xFFFF;
    for (i = 0; i < ARRAY_COUNT(sB2Rewrites); i++)
    {
        const struct B2Rewrite *r = &sB2Rewrites[i];
        if (r->file != file || r->msg != msg || !B2RewriteApplies(r))
            continue;
        if (r->character != CHAR_NONE)
            PW_SetMet(r->character);
        if (r->when == B2RW_ALL_REGION)
        {
            enum Region region = PW_GetStartRegion();
            StringCopy(gStringVar3, sRegionNames[region < REGIONS_COUNT ? region : REGION_NONE]);
        }
        sLastFile = file;
        sLastMsg = msg;
        sLastText = r->text;
        return r->text;
    }
    return NULL;
}
#undef CHAR_NONE

// ---- Script lines a visitor sees differently ----------------------------------------------------
// ScrCmd_message and a trainer's defeat text ask here: a script's line -> the visitor's version
// (src/data/pw_visitor_lines.h). A line applies to a visitor of its region when its character hasn't
// been met (CHAR_NONE: always) and its flag isn't set (0: no flag); showing it marks the character met.
#define CHAR_NONE 0xFF

struct VisitorLine
{
    const u8 *original;
    const u8 *visitor;
    u8 region;          // a visitor of this region (REGION_NONE: anyone)
    u8 character;
    u16 unlessFlag;
    bool8 reunion;      // TRUE: only if the character HAS been met (somewhere else): the "met in another region" version
    u8 who;             // LINE_*: only for a visitor who is...
};

enum
{
    LINE_ANYONE,
    LINE_INDIGO_CHAMPION,   // Kanto's Champion
    LINE_CHAMPION,          // their home region's Champion
    LINE_KNOWS_KANTO,       // started there, or has been
};

static bool32 LineIsFor(u32 who)
{
    switch (who)
    {
    case LINE_INDIGO_CHAMPION: return PW_IsRegionClear(REGION_KANTO);
    case LINE_CHAMPION:        return PW_IsRegionClear(PW_GetStartRegion());
    case LINE_KNOWS_KANTO:     return PW_GetStartRegion() == REGION_KANTO || PW_IsVisitor(REGION_KANTO);
    default:                   return TRUE;
    }
}

#include "data/pw_visitor_lines.h"

const u8 *PW_FieldTextOverride(const u8 *text)
{
    u32 i;
    const u8 *cross = CrossRegionFieldLine(text);
    if (cross != NULL)
        return cross;
    for (i = 0; i < ARRAY_COUNT(sVisitorLines); i++)
    {
        const struct VisitorLine *l = &sVisitorLines[i];
        if (l->original != text || (l->region != REGION_NONE && !PW_IsVisitor(l->region)))
            continue;
        if (l->unlessFlag != 0 && FlagGet(l->unlessFlag))
            continue;
        if (!LineIsFor(l->who))
            continue;
        if (l->reunion)
        {
            if (!PW_HasMet(l->character))
                continue;
        }
        else if (l->character != CHAR_NONE)
        {
            if (PW_HasMet(l->character))
                continue;
            PW_SetMet(l->character);
        }
        return l->visitor;
    }
    return text;
}
