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

// ---- Unova: Black's own lines for a visitor (bw_script.c's Message() asks here first) ----------
// Black's scenes run Black's scripts and text, so a first meeting is a different line of text rather
// than a different script: (text file, message) -> the visitor's line. NOT_MET lines are the
// character's introduction (showing one counts as meeting them); VISITOR lines are for any visitor
// (they leave out a past only Black's own hero had).
enum { OV_NOT_MET, OV_VISITOR };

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
    {56, 0, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: Heeey, {STR_VAR_1}!\pIt's me, Bianca! From Castelia,\nremember?\pSo, let's have a Pokémon battle!\p")},
    {56, 1, CHAR_BIANCA, OV_VISITOR, COMPOUND_STRING("Bianca: Hello, {STR_VAR_1}!\pIt's me, Bianca! From Castelia,\nremember?\pSo, let's have a Pokémon battle!\p")},
};

const u8 *PW_BwTextOverride(u16 file, u16 msg)
{
    // the line last given out, so asking again for the same one (a re-layout) still gets it after
    // the first ask marked the character met
    static u16 sLastFile = 0xFFFF, sLastMsg;
    static const u8 *sLastText;
    u32 i;

    if (!PW_IsVisitor(REGION_UNOVA))
        return NULL;
    if (file == sLastFile && msg == sLastMsg)
        return sLastText;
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

// ---- Galar: lines that recall a past only the SwSh hack's own hero had ----------------------------
// A Galar visitor meets Hop on arrival (data/scripts/pw_visitor.inc), so the scenes that treat the
// player as his rival fit; these lines, though, remember Postwick and the Slumbering Weald together.
// ScrCmd_message asks here: the hack's line -> the visitor's line.
extern const u8 Swsh_Text_8818A9C[], Swsh_Text_8ADA2D9[], Swsh_Text_882D13C[], Swsh_Text_8A77393[];

static const u8 sText_HopWealdVisitor[] = _(
    "Hop: Back home, before I set out, I\n"
    "got lost in the Slumbering Weald.\p"
    "There was this mad Pokémon in the\n"
    "fog! Do you think…it could've been\l"
    "one of them? The sword or shield\l"
    "Pokémon?\p"
    "Sonia: Oh, that's right! You were\n"
    "in the Slumbering Weald, Hop.\p"
    "I only started this journey\n"
    "because my gran told me to, but\l"
    "this is turning out to be too\l"
    "much fun! You've got to tell me\l"
    "more.\p"
    "How about we discuss this over\n"
    "a meal? Go on, what do you want\l"
    "to eat? Let's get our orders in!");

static const struct
{
    const u8 *original;
    const u8 *visitor;
} sGalarVisitorLines[] =
{
    {Swsh_Text_8818A9C, sText_HopWealdVisitor},
    {Swsh_Text_8ADA2D9, sText_HopWealdVisitor},
    {Swsh_Text_882D13C, COMPOUND_STRING(
        "Sonia: Hi! It looks like you two\n"
        "registered.\p"
        "Hop: Oh, hi Sonia! What are you\n"
        "doing here at the hotel?\p"
        "Sonia: I'm researching the\n"
        "mysterious Pokémon Hop saw in the\l"
        "Slumbering Weald. I think if I\l"
        "look at some Galar legends, I might\l"
        "discover something. Wanna join me?\l"
        "You are already here.")},
    {Swsh_Text_8A77393, COMPOUND_STRING(
        "Hop: Remember? Back when you'd only\n"
        "just stepped off into Galar.\p"
        "When I made you my rival that day,\n"
        "I never would've dreamed that I'd\l"
        "end up standing here… facing you,\l"
        "of all people.\p"
        "But it's time I finish what I\n"
        "started… Got it?\l"
        "The one who'll become Champion is\l"
        "me!")},
};

const u8 *PW_FieldTextOverride(const u8 *text)
{
    u32 i;
    if (!PW_IsVisitor(REGION_GALAR))
        return text;
    for (i = 0; i < ARRAY_COUNT(sGalarVisitorLines); i++)
        if (sGalarVisitorLines[i].original == text)
            return sGalarVisitorLines[i].visitor;
    return text;
}
