// Pokémon World: the challenges of Sinnoh's Battle Frontier: the Battle Castle, Factory, Hall, Arcade and Tower, with
// Platinum's rules, Trainers and Pokémon (src/data/pt_frontier.h). Scripts: data/scripts/pw_sinnoh_frontier.inc; maps:
// tools/pokemon_world/platinum_frontier_maps.py. A whole round is one script, so nothing can be opened or saved in it.
// Only streaks, records and ranks are saved (gPwExtraSave.snf); a round that was left by switching off is a lost one.
#include "global.h"
#include "battle.h"
#include "battle_factory_screen.h"
#include "battle_frontier.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "battle_tower.h"
#include "battle_transition.h"
#include "data.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "frontier_util.h"
#include "item.h"
#include "line_break.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "party_menu.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_extra_save.h"
#include "pw_sinnoh_frontier.h"
#include "random.h"
#include "script.h"
#include "script_menu.h"
#include "script_pokemon_util.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "unova_time_skip.h"
#include "constants/battle_ai.h"
#include "constants/battle_frontier.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/opponents.h"
#include "constants/party_menu.h"
#include "constants/trainers.h"
#include "constants/vars.h"

struct PtClass
{
    const u8 *name;
    u16 trainerClass;
    u16 pic;
    u16 gfx;
    bool8 woman;
    const u8 *intro[2];
    const u8 *win;
    const u8 *lose;
};

struct PtTrainer
{
    u8 name[12];
    u8 class;
    const u16 *sets;
};

#include "data/pt_frontier.h"

#define SAVE        gPwExtraSave.snf
#define ME          gParties[B_TRAINER_PLAYER]
#define FOE         gParties[B_TRAINER_OPPONENT_A]
#define MAX_TEAM    4
#define HALL_TYPES  18
#define TYPE_ANY    0xFF

struct SnfState
{
    bool8 active;
    bool8 choosing;
    bool8 back;             // to the counter, with the result still to be told
    u8 facility;
    u8 battle;              // of this round, from 0
    u8 brain;               // 0 no, 1 silver, 2 gold
    u8 team;                // how many Pokémon a side
    bool8 won;              // the round
    u8 bp;                  // to be given
    u8 bpExtra;             // from the Arcade's board
    u8 print;               // just won: 1 silver, 2 gold
    u16 count;              // battles won in a row, for the counter
    u16 met[10];
    u16 foe;
    u16 foeMon[MAX_TEAM];
    u16 beaten[MAX_TEAM];
    u8 known[MAX_TEAM];     // the Castle: looked at
    s8 level[MAX_TEAM];
    u16 points;             // the Castle: just earned
    u8 pp[MAX_TEAM];
    u8 menu;
    u8 slot;
    u16 item;
    u8 type;                // the Hall's
    u8 event;               // the Arcade's
    u8 speed;
    u8 score;
    bool8 swapped;
    u16 rent[6];
    u16 mine[3];
};

static EWRAM_DATA struct SnfState s = {0};
static EWRAM_DATA struct Pokemon sMine[MAX_TEAM] = {0};         // the team as it was before the battle
static EWRAM_DATA struct RentalMon sHoennRentals[6] = {0};      // the Hoenn Factory's, while its screens show ours

EWRAM_DATA struct PwSnfBoard gPwSnfBoard = {0};
EWRAM_DATA struct PwSnfHallBoard gPwSnfHallBoard = {0};

const u8 gPwSnfHallTypes[HALL_TYPES] =
{
    TYPE_NORMAL, TYPE_FIRE, TYPE_WATER, TYPE_ELECTRIC, TYPE_GRASS, TYPE_ICE, TYPE_FIGHTING, TYPE_POISON, TYPE_GROUND,
    TYPE_FLYING, TYPE_PSYCHIC, TYPE_BUG, TYPE_ROCK, TYPE_GHOST, TYPE_DRAGON, TYPE_DARK, TYPE_STEEL, TYPE_FAIRY,
};

struct Facility
{
    const u8 *name;
    u8 battles;             // a round
    u8 team;
    u8 silver, gold;        // the Brain's battles
    const u8 *brainClass;
    const u8 *brainName;
    u16 pic;
    u16 gfx;
    bool8 woman;
    const u8 *intro[2];
    const u8 *win;
    const u8 *lose;
    const u8 *after[2];     // beaten for a Silver Print, a Gold Print
    const u8 *info;
};

#define DARACH  COMPOUND_STRING("Castle Valet"), COMPOUND_STRING("Darach"), TRAINER_PIC_SINNOH_CASTLE_VALET_DARACH, OBJ_EVENT_GFX_SINNOH_DARACH, FALSE, \
    {COMPOUND_STRING("I am Darach, valet of this Castle. You have looked after your team splendidly to come this far.\pAllow me to serve you a battle worthy of it."), \
     COMPOUND_STRING("Welcome back. I have polished more than the silver since we last met.\pThis time I shall hold nothing back.")}, \
    COMPOUND_STRING("I thank you for a fine battle."), COMPOUND_STRING("Superb. I concede."), \
    {COMPOUND_STRING("Your judgment was faultless from the first battle to the last. Please accept this Print."), \
     COMPOUND_STRING("I have never been beaten so completely. The Castle’s highest honor is yours.")}
#define THORTON COMPOUND_STRING("Factory Head"), COMPOUND_STRING("Thorton"), TRAINER_PIC_SINNOH_FACTORY_HEAD_THORTON, OBJ_EVENT_GFX_SINNOH_THORTON, FALSE, \
    {COMPOUND_STRING("So you’re the one with the odd numbers. Twenty wins with rented Pokémon.\pMy machine says you’ll lose. Let’s check its math."), \
     COMPOUND_STRING("I put all the data from last time into my machine.\pIt still can’t explain you. So I’ll have to do this myself.")}, \
    COMPOUND_STRING("Just as I calculated."), COMPOUND_STRING("What? Run that again!"), \
    {COMPOUND_STRING("You can read a Pokémon in one look, can’t you? There’s no formula for that. Here, you earned this."), \
     COMPOUND_STRING("Fine. I’m throwing my calculations out and starting over. You should have this.")}
#define ARGENTA COMPOUND_STRING("Hall Matron"), COMPOUND_STRING("Argenta"), TRAINER_PIC_SINNOH_HALL_MATRON_ARGENTA, OBJ_EVENT_GFX_SINNOH_ARGENTA, TRUE, \
    {COMPOUND_STRING("Hello there, dear! I’m Argenta. I’ve been watching you and your partner from the front row.\pNow let the crowd see what the two of you can really do!"), \
     COMPOUND_STRING("A hundred and seventy battles, and always the same partner. Oh, I do love to see it!\pLet’s give everyone a show they’ll remember!")}, \
    COMPOUND_STRING("That was lovely, dear. Come again!"), COMPOUND_STRING("Oh, marvelous! Just marvelous!"), \
    {COMPOUND_STRING("What a bond you two have. I could see it all the way through. This is for you both."), \
     COMPOUND_STRING("You’re the pride of this Hall, the pair of you! Take this, and take a bow!")}
#define DAHLIA  COMPOUND_STRING("Arcade Star"), COMPOUND_STRING("Dahlia"), TRAINER_PIC_SINNOH_ARCADE_STAR_DAHLIA, OBJ_EVENT_GFX_SINNOH_DAHLIA, TRUE, \
    {COMPOUND_STRING("Hey! I’m Dahlia! You’ve got luck on your side, and I like that!\pBut Lady Luck and me go way back. Let’s see who she picks today!"), \
     COMPOUND_STRING("You’re back! I was hoping the board would send you to me!\pNo holding back, OK? Let’s spin!")}, \
    COMPOUND_STRING("Yes! Luck loves me today!"), COMPOUND_STRING("Wow! You beat me AND my luck!"), \
    {COMPOUND_STRING("That wasn’t just luck. You used everything the board gave you! Here, this is yours!"), \
     COMPOUND_STRING("Ha! I had so much fun I don’t even mind losing! Take this, you’re a real star!")}
#define PALMER  COMPOUND_STRING("Tower Tycoon"), COMPOUND_STRING("Palmer"), TRAINER_PIC_SINNOH_TOWER_TYCOON_PALMER, OBJ_EVENT_GFX_SINNOH_PALMER, FALSE, \
    {COMPOUND_STRING("So here you are! I’m Palmer, the Tower Tycoon. It’s been a while since anyone climbed this far.\pShow me the power that brought you here!"), \
     COMPOUND_STRING("You came back, and stronger than ever! That’s what I was waiting for!\pHold nothing back. I certainly won’t!")}, \
    COMPOUND_STRING("That’s the Battle Tower for you!"), COMPOUND_STRING("Ha ha! Beaten, fair and square!"), \
    {COMPOUND_STRING("A battle like that makes me glad I came home. You’ve earned this Print."), \
     COMPOUND_STRING("Magnificent! There’s nobody in this Tower above you now. Wear it with pride!")}

static const struct Facility sFacilities[SNF_COUNT] =
{
    [SNF_CASTLE] = {COMPOUND_STRING("Battle Castle"), 7, 3, 21, 49, DARACH,
        COMPOUND_STRING("Bring three Pokémon, and win seven battles in a row. Nobody heals them between battles!\pEvery win earns Castle Points. Spend them on healing, on items to hold, or to learn about your next opponent.\pYour Pokémon’s own items are kept at the counter.")},
    [SNF_FACTORY] = {COMPOUND_STRING("Battle Factory"), 7, 3, 21, 49, THORTON,
        COMPOUND_STRING("You battle with our Pokémon here! Choose three of the six we lend you, and win seven battles in a row.\pAfter each win you may swap one of yours for one of your opponent’s.")},
    [SNF_FACTORY_OPEN] = {COMPOUND_STRING("Battle Factory"), 7, 3, 21, 49, THORTON,
        COMPOUND_STRING("You battle with our Pokémon here! Choose three of the six we lend you, and win seven battles in a row.\pAfter each win you may swap one of yours for one of your opponent’s.")},
    [SNF_HALL] = {COMPOUND_STRING("Battle Hall"), 10, 1, 50, 170, ARGENTA,
        COMPOUND_STRING("You battle with just one Pokémon here, ten battles at a time.\pBefore each battle you choose the type you’ll face. Every time you win, that type’s rank goes up, and so does the challenge.\pKeep the same kind of Pokémon to keep your streak!")},
    [SNF_ARCADE] = {COMPOUND_STRING("Battle Arcade"), 7, 3, 21, 49, DAHLIA,
        COMPOUND_STRING("Bring three Pokémon, and win seven battles in a row.\pBefore each battle the Game Board decides what happens, to you or to your opponent. Press the button to stop it!\pYour Pokémon’s own items are kept at the counter.")},
    [SNF_TOWER] = {COMPOUND_STRING("Battle Tower"), 7, 3, 21, 49, PALMER,
        COMPOUND_STRING("Bring three Pokémon, and win seven Single Battles in a row. They’re healed after every battle.\pPokémon above Lv. 50 battle at Lv. 50.")},
    [SNF_TOWER_DOUBLE] = {COMPOUND_STRING("Battle Tower"), 7, 4, 0, 0, PALMER,
        COMPOUND_STRING("Bring four Pokémon, and win seven Double Battles in a row. They’re healed after every battle.\pPokémon above Lv. 50 battle at Lv. 50.")},
};

#define FAC     (&sFacilities[s.facility])

// ---------------------------------------------------------------------------------------------
// Small things

static void Say(const u8 *text)
{
    StringExpandPlaceholders(gStringVar4, text);
    BreakStringAutomatic(gStringVar4, 206, 2, FONT_NORMAL, SHOW_SCROLL_PROMPT);
}

static void Num(u8 *dst, u32 n)
{
    ConvertIntToDecimalStringN(dst, n, STR_CONV_MODE_LEFT_ALIGN, 4);
}

static bool32 InCastle(void)  { return s.facility == SNF_CASTLE; }
static bool32 InFactory(void) { return s.facility == SNF_FACTORY || s.facility == SNF_FACTORY_OPEN; }
static bool32 InHall(void)    { return s.facility == SNF_HALL; }
static bool32 InArcade(void)  { return s.facility == SNF_ARCADE; }

static u32 Streak(void)       { return SAVE.streak[s.facility]; }
static u32 Round(void)        { return Streak() / FAC->battles + 1; }          // from 1

bool32 PW_SnfActive(void)     { return s.active; }
bool32 PW_SnfChoosing(void)   { return s.choosing; }
bool32 PW_SnfNoItems(void)    { return s.choosing && (InCastle() || InArcade()); }

static u32 SquareRoot100(u32 n)     // x 100
{
    u32 r = 0;
    while ((r + 1) * (r + 1) <= n * 10000)
        r++;
    return r;
}

static void SetLevel(struct Pokemon *mon, u32 level)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), exp;

    level = min(level, MAX_LEVEL);
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
}

static void FillHp(struct Pokemon *mon)
{
    u32 hp = GetMonData(mon, MON_DATA_MAX_HP);
    SetMonData(mon, MON_DATA_HP, &hp);
}

static void Give(struct Pokemon *mon, u32 item)
{
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
}

static const struct TrainerMon *Sets(void)
{
    return InHall() ? sPtHallMons : sPtMons;
}

const struct TrainerMon *PW_SnfMons(void)
{
    return Sets();
}

// which of Platinum's eight rows a Trainer belongs to: their Pokémon's IVs, and the Factory's sets
static u32 RowOf(u32 trainer)
{
    return trainer < 100 ? 0 : min(7, (trainer - 100) / 20 + 1);
}

static const u8 sRowIvs[8] = {3, 6, 9, 12, 15, 18, 21, 31};
static const u8 sFactoryIvs[8] = {0, 4, 8, 12, 16, 20, 24, 31};
static const u16 sFactoryRows[2][8][2] =
{
    {{1, 150}, {151, 250}, {251, 350}, {351, 486}, {487, 622}, {623, 758}, {759, 894}, {351, 950}},
    {{351, 486}, {487, 622}, {623, 758}, {759, 894}, {351, 950}, {351, 950}, {351, 950}, {351, 950}},
};

static u32 BattleLevel(void)
{
    return s.facility == SNF_FACTORY_OPEN ? 100 : 50;
}

// ---------------------------------------------------------------------------------------------
// The opponent

static u32 PickTrainer(void)
{
    static const u16 sFirst[8][2] = {{0, 99}, {80, 119}, {100, 139}, {120, 159}, {140, 179}, {160, 199}, {180, 219}, {200, 299}};
    static const u16 sLast[8][2] = {{100, 119}, {120, 139}, {140, 159}, {160, 179}, {180, 199}, {200, 219}, {220, 239}, {200, 299}};
    u32 row = min(Round(), 8) - 1, i, id, tries = 0;
    const u16 *range = s.battle == FAC->battles - 1 ? sLast[row] : sFirst[row];

    do
    {
        id = range[0] + Random() % (range[1] - range[0] + 1);
        for (i = 0; i < s.battle && s.met[i] != id; i++)
            ;
    } while (i < s.battle && ++tries < 100);
    s.met[s.battle] = id;
    return id;
}

static bool32 HasType(u32 species, u32 type)
{
    return type == TYPE_ANY || GetSpeciesType(species, 0) == type || GetSpeciesType(species, 1) == type;
}

// can this set join the n already chosen? Nobody brings two of a kind, or two of an item
static bool32 Joins(u32 set, u32 n)
{
    const struct TrainerMon *sets = Sets();
    u32 i;

    for (i = 0; i < n; i++)
    {
        const struct TrainerMon *o = &sets[s.foeMon[i]];
        if (o->species == sets[set].species || (o->heldItem != ITEM_NONE && o->heldItem == sets[set].heldItem))
            return FALSE;
    }
    if (InFactory())
        for (i = 0; i < 3; i++)
            if (sets[s.mine[i]].species == sets[set].species || sets[s.mine[i]].heldItem == sets[set].heldItem
             || sets[s.beaten[i]].species == sets[set].species)
                return FALSE;
    return TRUE;
}

static void PickFromList(const u16 *list)
{
    u32 count, n, set, tries;

    for (count = 0; list[count] != 0xFFFF; count++)
        ;
    for (n = 0; n < s.team; n++)
    {
        tries = 0;
        do
            set = list[Random() % count];
        while (!Joins(set, n) && ++tries < 300);
        s.foeMon[n] = set;
    }
}

static void PickFromRange(u32 from, u32 to)
{
    u32 n, set, tries;

    for (n = 0; n < s.team; n++)
    {
        tries = 0;
        do
            set = from + Random() % (to - from + 1);
        while (!Joins(set, n) && ++tries < 600);
        s.foeMon[n] = set;
    }
}

static u32 HallOthersBeaten(void)
{
    u32 i, n = 0;
    for (i = 0; i < HALL_TYPES; i++)
        if (i != s.type && SAVE.hallRank[i] > 0)
            n++;
    return n;
}

// L - 3 x its root + what the type's rank adds + half a level for each other type beaten
static u32 HallLevel(void)
{
    u32 level = GetMonData(&ME[0], MON_DATA_LEVEL), root = SquareRoot100(level), r = min(SAVE.hallRank[s.type], 9), value;

    if (s.brain)
        return level;
    r = level < 25 ? r * 100 : r * root / 5;
    value = level * 100 + r + 50 * HallOthersBeaten();
    value = value > 3 * root ? (value - 3 * root + 99) / 100 : 1;
    return max(1, min(value, level));
}

static void PickHall(void)
{
    static const u16 sPools[4][2] = {{1, 154}, {1, 270}, {155, 375}, {271, 477}};
    static const u16 sGroups[4][2] = {{1, 154}, {155, 270}, {271, 375}, {376, 477}};
    u32 i, r = SAVE.hallRank[s.type], mine = GetMonData(&ME[0], MON_DATA_SPECIES), type = gPwSnfHallTypes[s.type], set, tries = 0;
    const u16 *pool = sPools[r < 2 ? 0 : r < 5 ? 1 : r < 8 ? 2 : 3];

    if (s.brain)
    {
        // Argenta's is as strong a kind as yours the first time, the strongest the second
        type = TYPE_ANY;
        pool = sGroups[3];
        for (i = 0; i < 4 && s.brain == 1; i++)
        {
            u32 k;
            for (k = sGroups[i][0]; k <= sGroups[i][1]; k++)
                if (sPtHallMons[k].species == mine)
                    break;
            if (k <= sGroups[i][1])
            {
                pool = sGroups[i];
                break;
            }
        }
    }
    do
    {
        // (a type that's rare in these sets: look at all of them, then at ones met before)
        u32 from = tries < 2000 ? pool[0] : 1, to = tries < 2000 ? pool[1] : 477;
        set = from + Random() % (to - from + 1);
        for (i = 0; i < s.battle && s.met[i] != sPtHallMons[set].species; i++)
            ;
    } while (++tries < 8000 && (sPtHallMons[set].species == mine || (tries < 4000 && i < s.battle)
             || !HasType(sPtHallMons[set].species, type)));
    s.met[s.battle] = sPtHallMons[set].species;
    s.foeMon[0] = set;
}

static void MakeFoes(void)
{
    u32 i, iv, level = BattleLevel();

    ZeroEnemyPartyMons();
    if (InHall())
    {
        iv = s.brain ? MAX_PER_STAT_IVS : 8 + 2 * min(SAVE.hallRank[s.type], 9);
        level = HallLevel();
    }
    else if (InFactory())
        iv = s.brain == 1 ? 12 : s.brain ? MAX_PER_STAT_IVS : sFactoryIvs[RowOf(s.foe)];
    else
        iv = s.brain ? MAX_PER_STAT_IVS : sRowIvs[RowOf(s.foe)];
    for (i = 0; i < s.team; i++)
    {
        CreateFacilityMon(&Sets()[s.foeMon[i]], level + s.level[i], iv, Random32(), 0, &FOE[i]);
        if (InArcade())
            Give(&FOE[i], ITEM_NONE);
        CalculateMonStats(&FOE[i]);
        FillHp(&FOE[i]);
    }
    CalculateEnemyPartyCount();
}

static void SetFoe(void)
{
    u32 total = Streak() + s.battle + 1, i;

    s.brain = FAC->silver == 0 ? 0 : total == FAC->silver ? 1 : total == FAC->gold ? 2 : 0;
    for (i = 0; i < MAX_TEAM; i++)
    {
        s.beaten[i] = s.foeMon[i];
        s.level[i] = 0;
        s.known[i] = 0;
    }
    if (InHall())
    {
        u32 keep = s.met[s.battle];
        s.foe = PickTrainer();
        s.met[s.battle] = keep;
        PickHall();
    }
    else
    {
        if (!s.brain)
            s.foe = PickTrainer();
        if (InFactory())
        {
            u32 open = s.facility == SNF_FACTORY_OPEN;
            const u16 *range = sFactoryRows[open][RowOf(s.foe)];
            if (s.brain)
                PickFromRange(open ? 759 : 351, open ? 950 : 486);
            else
                PickFromRange(range[0], range[1]);
        }
        else if (!s.brain)
            PickFromList(sPtTrainers[s.foe].sets);
        else if (InCastle())
        {
            // each of Darach's three is one of two sets
            const u16 *list = s.brain == 1 ? sPtSet_DARACH_1 : sPtSet_DARACH_2;
            for (i = 0; i < 3; i++)
                s.foeMon[i] = list[i + (Random() & 1 ? 3 : 0)];
        }
        else if (InArcade())
            PickFromList(s.brain == 1 ? sPtSet_DAHLIA_1 : sPtSet_DAHLIA_2);
        else
            PickFromList(s.brain == 1 ? sPtSet_PALMER_1 : sPtSet_PALMER_2);
    }
    VarSet(VAR_OBJ_GFX_ID_0, s.brain ? FAC->gfx : sPtClasses[sPtTrainers[s.foe].class].gfx);
}

// ---------------------------------------------------------------------------------------------
// What the battle asks (frontier_util.c, battle_message.c, battle_ai_main.c)

static const struct PtClass *FoeClass(void)
{
    return &sPtClasses[sPtTrainers[s.foe].class];
}

const u8 *PW_SnfClassName(void)            { return s.brain ? FAC->brainClass : FoeClass()->name; }
enum TrainerClassID PW_SnfClass(void)      { return s.brain ? GetTrainerClassFromId(TRAINER_ANABEL) : FoeClass()->trainerClass; }
enum TrainerPicID PW_SnfPic(void)          { return s.brain ? FAC->pic : FoeClass()->pic; }
const u8 *PW_SnfName(void)                 { return s.brain ? FAC->brainName : sPtTrainers[s.foe].name; }
bool32 PW_SnfFemale(void)                  { return s.brain ? FAC->woman : FoeClass()->woman; }

void PW_SnfSpeech(bool32 playerWon)
{
    if (s.brain)
        StringCopy(gStringVar4, playerWon ? FAC->lose : FAC->win);
    else
        StringCopy(gStringVar4, playerWon ? FoeClass()->lose : FoeClass()->win);
}

u64 PW_SnfAiFlags(void)
{
    u32 level;      // 0 anything goes, 1 no useless moves, 2 its best

    if (s.brain || s.facility == SNF_TOWER || s.facility == SNF_TOWER_DOUBLE)
        level = 2;
    else if (InHall())
        level = SAVE.hallRank[s.type] < 3 ? 0 : SAVE.hallRank[s.type] < 7 ? 1 : 2;
    else
        level = Round() <= 2 ? 0 : Round() <= 4 ? 1 : 2;
    if (level == 0)
        return 0;
    if (level == 1)
        return AI_FLAG_CHECK_BAD_MOVE;
    return AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_CHECK_VIABILITY | AI_FLAG_TRY_TO_FAINT;
}

// ---------------------------------------------------------------------------------------------
// Lady Caitlin: with Darach until she's been battled at Unova's League, or three Leagues are won

void PW_SnfNoteBattle(void)
{
    static const u16 sCaitlins[] = {TRAINER_BW_CAITLIN_231, TRAINER_BW_CAITLIN_566, TRAINER_B2_CAITLIN_41, TRAINER_B2_CAITLIN_146,
                                    TRAINER_B2_CAITLIN_775, TRAINER_B2_CAITLIN_780};
    u32 i;

    if (s.active || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER) || (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED)))
        return;
    for (i = 0; i < ARRAY_COUNT(sCaitlins); i++)
        if (TRAINER_BATTLE_PARAM.opponentA == sCaitlins[i]
         || ((gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) && TRAINER_BATTLE_PARAM.opponentB == sCaitlins[i]))
            SAVE.metCaitlin = TRUE;
}

// special: VAR_RESULT = she's here (having won Unova's League means she's been battled, from before this was noted)
void PW_SnfCaitlin(void)
{
    gSpecialVar_Result = !SAVE.metCaitlin && !PW_IsRegionClear(REGION_UNOVA) && UnovaTimeSkip_ClearedLeagues() < 3;
}

// ---------------------------------------------------------------------------------------------
// At the counter

// special, on each lobby, corridor and room as it's entered: VAR_TEMP_1
void PW_SnfPhase(void)
{
    VarSet(VAR_TEMP_1, s.active ? SNF_PHASE_IN : s.back ? SNF_PHASE_BACK : SNF_PHASE_NONE);
}

static void EndStreak(u32 facility)
{
    SAVE.streak[facility] = 0;
    if (facility == SNF_CASTLE)
    {
        SAVE.castlePoints = 0;
        memset(SAVE.castleRank, 0, sizeof(SAVE.castleRank));
    }
    if (facility == SNF_HALL)
    {
        memset(SAVE.hallRank, 0, sizeof(SAVE.hallRank));
        SAVE.hallSpecies = SPECIES_NONE;
    }
    if (facility == SNF_FACTORY || facility == SNF_FACTORY_OPEN)
        SAVE.factoryTrades[facility - SNF_FACTORY] = 0;
}

// special: VAR_0x8004 = the facility. VAR_RESULT = the last round anywhere was left by switching off
void PW_SnfDesk(void)
{
    s.facility = gSpecialVar_0x8004;
    s.active = s.back = FALSE;
    gSpecialVar_Result = FALSE;
    if (SAVE.inChallenge != 0)
    {
        EndStreak(SAVE.inChallenge - 1);
        SAVE.inChallenge = 0;
        gSpecialVar_Result = TRUE;
    }
}

static void CB2_Chosen(void)
{
    s.choosing = FALSE;
    gSpecialVar_Result = gSelectedOrderFromParty[0] != 0;
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

// special (waits): the team
void PW_SnfChoose(void)
{
    gMain.savedCallback = CB2_Chosen;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    gSpecialVar_0x8004 = FRONTIER_LVL_OPEN;
    gSpecialVar_0x8005 = FAC->team;
    s.choosing = TRUE;
    InitChooseHalfPartyForBattle(0);
}

// special: VAR_RESULT = the Hall's streak was made with another kind of Pokémon
void PW_SnfOtherMon(void)
{
    u32 species;

    gSpecialVar_Result = FALSE;
    if (!InHall() || Streak() == 0)
        return;
    species = GetMonData(&ME[gSelectedOrderFromParty[0] - 1], MON_DATA_SPECIES);
    gSpecialVar_Result = GET_BASE_SPECIES_ID(species) != SAVE.hallSpecies;
}

// special: VAR_0x8004 = the round is about to start (saved like that), or not after all
void PW_SnfMark(void)
{
    SAVE.inChallenge = gSpecialVar_0x8004 ? s.facility + 1 : 0;
}

static void KeepTeam(void)
{
    u32 i;
    for (i = 0; i < s.team; i++)
        sMine[i] = ME[i];
}

// special: the round starts. The whole party waits in the save block (SavePlayerParty)
void PW_SnfBegin(void)
{
    u32 i, facility = s.facility;

    SavePlayerParty();
    memset(&s, 0, sizeof(s));
    s.facility = facility;
    s.active = TRUE;
    s.team = FAC->team;
    if (!InFactory())
    {
        ReducePlayerPartyToSelectedMons();
        for (i = 0; i < s.team; i++)
        {
            if (InCastle() || InArcade())
                Give(&ME[i], ITEM_NONE);
            if (!InHall() && GetMonData(&ME[i], MON_DATA_LEVEL) > 50)
                SetLevel(&ME[i], 50);
            HealPokemon(&ME[i]);
        }
        CalculatePlayerPartyCount();
    }
    if (InCastle())
        SAVE.castlePoints = min(9999, SAVE.castlePoints + 10);
    if (InHall())
    {
        u32 species = GET_BASE_SPECIES_ID(GetMonData(&ME[0], MON_DATA_SPECIES));
        if (species != SAVE.hallSpecies)
            EndStreak(SNF_HALL);
        SAVE.hallSpecies = species;
    }
    if (InArcade())
    {
        u32 r = Round();
        s.speed = r < 5 ? 3 : r < 8 ? 4 : 5;
        s.score = 24;
    }
}

// special: the round's over, won or lost. The player's own Pokémon are back as they were
void PW_SnfEnd(void)
{
    static const u8 sTower[8] = {3, 3, 4, 4, 5, 5, 7, 7};
    static const u8 sFactory[8] = {5, 5, 5, 5, 7, 7, 8, 9};
    static const u8 sArcade[8] = {2, 2, 2, 2, 4, 4, 5, 6};
    static const u8 sHall[18] = {1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 6, 6, 8, 8, 10, 10, 12};
    u32 round = Round() - 1;

    LoadPlayerParty();
    CalculatePlayerPartyCount();
    s.count = Streak() + s.battle;
    if (SAVE.best[s.facility] < s.count)
        SAVE.best[s.facility] = s.count;
    if (s.won)
    {
        SAVE.streak[s.facility] = min(9999, s.count);
        if (s.print)
            s.bp = 20;
        else if (InHall())
            s.bp = sHall[min(round, 17)];
        else if (InFactory())
            s.bp = sFactory[min(round, 7)];
        else if (InArcade())
            s.bp = sArcade[min(round, 7)];
        else
            s.bp = sTower[min(round, 7)];
    }
    else
        EndStreak(s.facility);
    s.bp += s.bpExtra;
    if (s.print)
    {
        // (only the first time is worth telling)
        u32 bit = 1u << s.facility;
        u8 *prints = s.print == 1 ? &SAVE.silver : &SAVE.gold;
        if (*prints & bit)
            s.print = 0;
        *prints |= bit;
    }
    SAVE.inChallenge = 0;
    s.active = FALSE;
    s.back = TRUE;
}

// special, at the counter again: the Battle Points (gStringVar1). VAR_RESULT = there are some
void PW_SnfPay(void)
{
    u32 points = gSaveBlock2Ptr->frontier.battlePoints + s.bp;

    gSaveBlock2Ptr->frontier.battlePoints = min(points, MAX_BATTLE_FRONTIER_POINTS);
    Num(gStringVar1, s.bp);
    gSpecialVar_Result = s.bp != 0;
    s.back = FALSE;
}

// special: VAR_RESULT = there's a Print to tell of
void PW_SnfNewPrint(void)
{
    gSpecialVar_Result = s.print;
}

// special: VAR_RESULT = the round was won
void PW_SnfRoundWon(void)
{
    gSpecialVar_Result = s.won;
}

// ---------------------------------------------------------------------------------------------
// Battle by battle

// special: who's next (the Hall: once its type is chosen, PW_SnfHallChosen). VAR_RESULT = it's the Brain
void PW_SnfPrepare(void)
{
    SetFoe();
    MakeFoes();
    KeepTeam();
    gSpecialVar_Result = s.brain;
}

static void CB2_BattleOver(void)
{
    gSpecialVar_Result = gBattleOutcome;
    memset(&gStartingStatuses, 0, sizeof(gStartingStatuses));
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

static void Task_StartBattle(u8 taskId)
{
    if (IsBattleTransitionDone() == TRUE)
    {
        gMain.savedCallback = CB2_BattleOver;
        SetMainCallback2(CB2_InitBattle);
        DestroyTask(taskId);
    }
}

static u32 PpLeft(struct Pokemon *mon)
{
    u32 i, n = 0;
    for (i = 0; i < MAX_MON_MOVES; i++)
        n += GetMonData(mon, MON_DATA_PP1 + i);
    return n;
}

// special (waits)
void PW_SnfBattle(void)
{
    u32 i;

    for (i = 0; i < s.team; i++)
        s.pp[i] = PpLeft(&ME[i]);
    memset(&gStartingStatuses, 0, sizeof(gStartingStatuses));
    if (InArcade())
    {
        switch (s.event)
        {
        case PT_PANEL_SUN:   gStartingStatuses.weatherSun = TRUE; break;
        case PT_PANEL_RAIN:  gStartingStatuses.weatherRain = TRUE; break;
        case PT_PANEL_SAND:  gStartingStatuses.weatherSandstorm = TRUE; break;
        case PT_PANEL_FOG:   gStartingStatuses.weatherFog = TRUE; break;
        case PT_PANEL_HAIL:  gStartingStatuses.weatherHail = TRUE; break;
        case PT_PANEL_TRICK: gStartingStatuses.trickRoomTemporary = TRUE; break;
        }
    }
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = s.brain ? TRAINER_FRONTIER_BRAIN : s.foe;
    TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;
    gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_BATTLE_TOWER;
    if (s.facility == SNF_TOWER_DOUBLE)
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    CreateTask(Task_StartBattle, 1);
    PlayMapChosenOrBattleBGM(0);
    BattleTransition_StartOnField(GetSpecialBattleTransition(B_TRANSITION_GROUP_B_TOWER));
}

static u32 CastlePointsEarned(void)
{
    u32 i, used = 0, points = 0;

    for (i = 0; i < s.team; i++)
    {
        u32 hp = GetMonData(&ME[i], MON_DATA_HP), full = GetMonData(&ME[i], MON_DATA_MAX_HP), left = PpLeft(&ME[i]);
        used += s.pp[i] > left ? s.pp[i] - left : 0;
        if (s.level[i] > 0)
            points += 7;
        if (hp == 0)
            continue;
        points += 3 + (hp == full ? 3 : hp * 2 >= full ? 2 : 1);
        if (GetMonData(&ME[i], MON_DATA_STATUS) == 0)
            points++;
    }
    points += used <= 5 ? 8 : used <= 10 ? 6 : used <= 15 ? 4 : 0;
    return max(1, points);
}

static void ArcadeScore(void)
{
    static const u8 sStatus[4] = {8, 6, 4, 0}, sDown[4] = {6, 4, 2, 0};
    u32 i, statused = 0, down = 0, turns = gBattleResults.battleTurnCounter;

    for (i = 0; i < 3; i++)
    {
        if (GetMonData(&ME[i], MON_DATA_HP) == 0)
            down++;
        else if (GetMonData(&ME[i], MON_DATA_STATUS) != 0)
            statused++;
    }
    s.score = sStatus[statused] + sDown[down] + (turns < 3 ? 10 : turns < 5 ? 6 : turns < 7 ? 4 : turns < 9 ? 2 : 0);
}

// special: after the battle (VAR_RESULT its outcome; VAR_0x8004: there was none, and it counts as won).
// VAR_RESULT = SNF_LOST, SNF_WON, SNF_ROUND_DONE
void PW_SnfAfter(void)
{
    u32 i, zero = 0, one = 1, skipped = gSpecialVar_0x8004;
    bool32 won = skipped || gSpecialVar_Result == B_OUTCOME_WON;

    s.points = 0;
    if (InCastle() && !skipped)
    {
        s.points = won ? CastlePointsEarned() : 0;
        SAVE.castlePoints = min(9999, SAVE.castlePoints + s.points);
        for (i = 0; i < s.team; i++)
        {
            if (GetMonData(&ME[i], MON_DATA_HP) == 0)
                SetMonData(&ME[i], MON_DATA_HP, &one);
            SetMonData(&ME[i], MON_DATA_STATUS, &zero);
        }
    }
    else if (!InCastle())
    {
        if (InArcade() && !skipped)
            ArcadeScore();
        for (i = 0; i < s.team; i++)
        {
            u32 held = GetMonData(&ME[i], MON_DATA_HELD_ITEM);
            ME[i] = sMine[i];
            HealPokemon(&ME[i]);
            if (InArcade() && !s.swapped)
                Give(&ME[i], held);
        }
        s.swapped = FALSE;
    }
    if (!won)
    {
        gSpecialVar_Result = SNF_LOST;
        return;
    }
    if (InHall() && !s.brain && SAVE.hallRank[s.type] < 10)
        SAVE.hallRank[s.type]++;
    if (s.brain)
        s.print = s.brain;
    s.battle++;
    s.won = s.battle == FAC->battles;
    gSpecialVar_Result = s.won ? SNF_ROUND_DONE : SNF_WON;
}

// special: VAR_RESULT = that was the Brain
void PW_SnfWasBrain(void)
{
    gSpecialVar_Result = s.brain;
}

// ---------------------------------------------------------------------------------------------
// The Battle Factory's rentals. Its screens are the Hoenn Factory's, which keep their Pokémon in the save block

static void LendScreens(void)
{
    memcpy(sHoennRentals, gSaveBlock2Ptr->frontier.rentalMons, sizeof(sHoennRentals));
}

static void ScreensDone(void)
{
    u32 i;
    for (i = 0; i < 3; i++)
        s.mine[i] = gSaveBlock2Ptr->frontier.rentalMons[i].monId;
    memcpy(gSaveBlock2Ptr->frontier.rentalMons, sHoennRentals, sizeof(sHoennRentals));
}

// the more you've swapped, the more of the six come from the next row
static u32 BetterRentals(void)
{
    u32 row = min(Round(), 8) - 1;
    return row == 7 ? 0 : min(5, SAVE.factoryTrades[s.facility - SNF_FACTORY] / 7);
}

// src/battle_factory_screen.c, making the six
bool32 PW_SnfRental(u32 i, u16 *monId, u8 *level, u8 *ivs)
{
    u32 row = min(Round(), 8) - 1;

    if (!s.active || !InFactory())
        return FALSE;
    *monId = s.rent[i];
    *level = BattleLevel();
    *ivs = sFactoryIvs[row + (i < BetterRentals() ? 1 : 0)];
    return TRUE;
}

// special (waits): six to choose three from
void PW_SnfRent(void)
{
    u32 i, k, row = min(Round(), 8) - 1, better = BetterRentals(), set, tries;

    for (i = 0; i < 6; i++)
    {
        const u16 *range = sFactoryRows[s.facility == SNF_FACTORY_OPEN][row + (i < better ? 1 : 0)];
        tries = 0;
        do
        {
            set = range[0] + Random() % (range[1] - range[0] + 1);
            for (k = 0; k < i; k++)
                if (sPtMons[s.rent[k]].species == sPtMons[set].species || sPtMons[s.rent[k]].heldItem == sPtMons[set].heldItem)
                    break;
        } while (k < i && ++tries < 500);
        s.rent[i] = set;
    }
    LendScreens();
    DoBattleFactorySelectScreen();
}

// special: the three chosen are the party
void PW_SnfRented(void)
{
    u32 i;

    ScreensDone();
    for (i = 3; i < PARTY_SIZE; i++)
        ZeroMonData(&ME[i]);
    CalculatePlayerPartyCount();
}

// special (waits): one of the beaten Trainer's for one of yours (before PW_SnfPrepare makes the next team)
void PW_SnfSwap(void)
{
    u32 i;

    LendScreens();
    for (i = 0; i < 3; i++)
    {
        gSaveBlock2Ptr->frontier.rentalMons[i].monId = s.mine[i];
        gSaveBlock2Ptr->frontier.rentalMons[i + 3].monId = s.beaten[i];
    }
    DoBattleFactorySwapScreen();
}

// special, after it
void PW_SnfSwapped(void)
{
    u32 i;
    u16 before[3];

    memcpy(before, s.mine, sizeof(before));
    ScreensDone();
    for (i = 0; i < 3; i++)
        if (before[i] != s.mine[i])
        {
            if (SAVE.factoryTrades[s.facility - SNF_FACTORY] < 255)
                SAVE.factoryTrades[s.facility - SNF_FACTORY]++;
            HealPokemon(&ME[i]);
        }
}

// special: the next opponent's team is made
void PW_SnfReady(void)
{
    MakeFoes();
    KeepTeam();
}

// special: the next opponent is chosen (for the hint), while the beaten team stays to be swapped from
void PW_SnfFactoryNext(void)
{
    u32 i;

    SetFoe();
    for (i = 0; i < 3; i++)
    {
        HealPokemon(&FOE[i]);
        Give(&FOE[i], sPtMons[s.beaten[i]].heldItem);
    }
    gSpecialVar_Result = s.brain;
}

static void SayHint(void)
{
    u32 i, j, round = Round(), best = 0, bestType = TYPE_NORMAL;
    u8 count[NUMBER_OF_MON_TYPES] = {0};
    const struct TrainerMon *a = &sPtMons[s.foeMon[0]], *b = &sPtMons[s.foeMon[1]], *c = &sPtMons[s.foeMon[2]];

    StringCopy(gStringVar1, GetSpeciesName(a->species));
    if (round == 1)
    {
        StringCopy(gStringVar2, GetSpeciesName(b->species));
        StringCopy(gStringVar3, GetSpeciesName(c->species));
        Say(COMPOUND_STRING("Your next opponent has {STR_VAR_1}, {STR_VAR_2} and {STR_VAR_3}."));
    }
    else if (round == 2)
    {
        StringCopy(gStringVar2, GetSpeciesName(b->species));
        Say(COMPOUND_STRING("Your next opponent has {STR_VAR_1} and {STR_VAR_2}, among others."));
    }
    else if (round <= 4)
    {
        StringCopy(gStringVar2, GetMoveName(a->moves[0]));
        if (round == 3)
            Say(COMPOUND_STRING("Your next opponent has {STR_VAR_1}, and it knows {STR_VAR_2}."));
        else
            Say(COMPOUND_STRING("One of your next opponent’s Pokémon knows {STR_VAR_2}."));
    }
    else
    {
        for (i = 0; i < 3; i++)
            for (j = 0; j < 2; j++)
            {
                u32 species = sPtMons[s.foeMon[i]].species, type = GetSpeciesType(species, j);
                if (j == 1 && type == GetSpeciesType(species, 0))
                    continue;
                if (++count[type] > best)
                {
                    best = count[type];
                    bestType = type;
                }
            }
        StringCopy(gStringVar1, gTypesInfo[bestType].name);
        if (best > 1)
            Say(COMPOUND_STRING("Your next opponent favors the {STR_VAR_1} type."));
        else
            Say(COMPOUND_STRING("Your next opponent doesn’t seem to favor any type."));
    }
}

// ---------------------------------------------------------------------------------------------
// The Battle Hall's board of types

// special (waits)
void PW_SnfHallBoard(void)
{
    u32 i, total = Streak() + s.battle + 1, open = 0;

    for (i = 0; i < HALL_TYPES; i++)
    {
        gPwSnfHallBoard.rank[i] = SAVE.hallRank[i] >= 10 ? 0 : SAVE.hallRank[i] + 1;
        open += gPwSnfHallBoard.rank[i] != 0;
    }
    if (open == 0)      // (every type is done, and the streak goes on)
        memset(gPwSnfHallBoard.rank, 10, sizeof(gPwSnfHallBoard.rank));
    gPwSnfHallBoard.brain = total == FAC->silver || total == FAC->gold;
    gPwSnfHallBoard.total = min(999, total);
    PW_SnfOpenHallBoard();
}

// special, after it: VAR_RESULT = SNF_DO_QUIT, or who's next: SNF_DO_GO, SNF_DO_SAY (the Brain)
void PW_SnfHallChosen(void)
{
    if (gPwSnfHallBoard.chosen == SNF_HALL_QUIT)
    {
        gSpecialVar_Result = SNF_DO_QUIT;
        return;
    }
    s.type = gPwSnfHallBoard.chosen == SNF_HALL_BRAIN ? 0 : gPwSnfHallBoard.chosen;
    PW_SnfPrepare();
    gSpecialVar_Result = s.brain ? SNF_DO_SAY : SNF_DO_GO;
}

// special: VAR_RESULT = SNF_*
void PW_SnfFacility(void)
{
    gSpecialVar_Result = s.facility;
}

// ---------------------------------------------------------------------------------------------
// The Battle Arcade's Game Board

static bool32 PanelAllowed(u32 p)
{
    u32 r = Round(), b = s.battle + 1;
    bool32 simple = r <= 3 || r >= 7, odd = b == 1 || b == 3 || b == 5, even = b == 2 || b == 4 || b == 6;

    if (p < PT_PANEL_SUN)
    {
        switch (p % 9)
        {
        case PT_HP_DOWN:
        case PT_LEVEL_UP: return r >= 2;
        case PT_POISON:
        case PT_PARALYZE:
        case PT_BURN:     return r == 1 || r == 3 || r >= 7;
        case PT_SLEEP:
        case PT_FREEZE:   return r >= 5;
        case PT_BERRY:    return simple;
        default:          return r >= 4;
        }
    }
    switch (p)
    {
    case PT_PANEL_SUN:
    case PT_PANEL_RAIN:
    case PT_PANEL_SAND:
    case PT_PANEL_HAIL:    return r == 2 || r == 3 || r >= 7;
    case PT_PANEL_FOG:
    case PT_PANEL_TRICK:   return r == 4 || r >= 6;
    case PT_PANEL_FASTER:
    case PT_PANEL_RANDOM:  return b != 7;
    case PT_PANEL_SLOWER:  return simple && b != 7;
    case PT_PANEL_SWAP:    return r >= 5 && b != 7;
    case PT_PANEL_BP1:     return r >= 4 && odd;
    case PT_PANEL_SKIP:    return r >= 5 && even;
    case PT_PANEL_BP3:     return r >= 7 && even;
    default:               return TRUE;
    }
}

// the better the last battle went, the kinder the board
static u32 RandomPanel(void)
{
    static const u8 sOdds[5][3] = {{10, 85, 90}, {25, 65, 95}, {30, 60, 95}, {35, 55, 85}, {15, 30, 70}};
    static const u8 sFirst[4] = {PT_PANEL_FOE, PT_PANEL_ALLY, PT_PANEL_SUN, PT_PANEL_SWAP};
    static const u8 sCount[4] = {9, 9, 9, 5};
    const u8 *odds = sOdds[s.score >= 21 ? 4 : s.score >= 16 ? 3 : s.score >= 10 ? 2 : s.score >= 5 ? 1 : 0];
    u32 p, kind, roll, tries = 0;

    do
    {
        if (++tries > 200)
            return PT_PANEL_NOTHING;
        roll = Random() % 100;
        kind = roll < odds[0] ? 0 : roll < odds[1] ? 1 : roll < odds[2] ? 2 : 3;
        p = sFirst[kind] + Random() % sCount[kind];
    } while (!PanelAllowed(p));
    return p;
}

// special (waits)
void PW_SnfArcadeBoard(void)
{
    static const u8 sFrames[8] = {20, 16, 8, 4, 3, 2, 1, 1};
    u32 i;

    for (i = 0; i < ARRAY_COUNT(gPwSnfBoard.events); i++)
        gPwSnfBoard.events[i] = RandomPanel();
    gPwSnfBoard.speed = sFrames[s.speed];
    gPwSnfBoard.battle = s.battle + 1;
    PW_SnfOpenArcadeBoard();
}

static const u16 sBerries1[] = {ITEM_CHERI_BERRY, ITEM_CHESTO_BERRY, ITEM_PECHA_BERRY, ITEM_RAWST_BERRY, ITEM_ASPEAR_BERRY,
    ITEM_PERSIM_BERRY, ITEM_SITRUS_BERRY, ITEM_LUM_BERRY};
static const u16 sBerries4[] = {ITEM_CHILAN_BERRY, ITEM_OCCA_BERRY, ITEM_PASSHO_BERRY, ITEM_WACAN_BERRY, ITEM_RINDO_BERRY,
    ITEM_YACHE_BERRY, ITEM_CHOPLE_BERRY, ITEM_KEBIA_BERRY, ITEM_SHUCA_BERRY, ITEM_COBA_BERRY, ITEM_PAYAPA_BERRY, ITEM_TANGA_BERRY,
    ITEM_CHARTI_BERRY, ITEM_KASIB_BERRY, ITEM_HABAN_BERRY, ITEM_COLBUR_BERRY, ITEM_BABIRI_BERRY, ITEM_PERSIM_BERRY,
    ITEM_SITRUS_BERRY, ITEM_LUM_BERRY};
static const u16 sBerries7[] = {ITEM_PERSIM_BERRY, ITEM_SITRUS_BERRY, ITEM_LUM_BERRY, ITEM_LIECHI_BERRY, ITEM_GANLON_BERRY,
    ITEM_SALAC_BERRY, ITEM_PETAYA_BERRY, ITEM_APICOT_BERRY, ITEM_LANSAT_BERRY, ITEM_STARF_BERRY};
static const u16 sItems1[] = {ITEM_KINGS_ROCK, ITEM_QUICK_CLAW, ITEM_BRIGHT_POWDER, ITEM_METRONOME, ITEM_BIG_ROOT, ITEM_FOCUS_BAND,
    ITEM_FOCUS_SASH, ITEM_LEFTOVERS, ITEM_IRON_BALL, ITEM_LAGGING_TAIL, ITEM_BLACK_SLUDGE};
static const u16 sItems4[] = {ITEM_WHITE_HERB, ITEM_POWER_HERB, ITEM_MUSCLE_BAND, ITEM_WISE_GLASSES, ITEM_SHELL_BELL, ITEM_SCOPE_LENS,
    ITEM_WIDE_LENS, ITEM_ZOOM_LENS, ITEM_EXPERT_BELT, ITEM_LIFE_ORB, ITEM_IRON_BALL, ITEM_LAGGING_TAIL, ITEM_BLACK_SLUDGE};
static const u16 sItems7[] = {ITEM_FOCUS_BAND, ITEM_FOCUS_SASH, ITEM_LEFTOVERS, ITEM_SCOPE_LENS, ITEM_WIDE_LENS, ITEM_ZOOM_LENS,
    ITEM_EXPERT_BELT, ITEM_LIFE_ORB, ITEM_CHOICE_BAND, ITEM_CHOICE_SPECS, ITEM_CHOICE_SCARF};

#define ONE_OF(list) (list)[Random() % ARRAY_COUNT(list)]

static void Afflict(struct Pokemon *mon, u32 status, u32 immune, u32 immune2)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES);
    if (!HasType(species, immune) && !HasType(species, immune2))
        SetMonData(mon, MON_DATA_STATUS, &status);
}

static void PanelOnTeam(struct Pokemon *team, u32 what)
{
    u32 i, r = Round(), one = Random() % s.team, item = ITEM_NONE;

    if (what == PT_BERRY)
        item = r <= 3 ? ONE_OF(sBerries1) : r <= 6 ? ONE_OF(sBerries4) : ONE_OF(sBerries7);
    if (what == PT_ITEM)
        item = r <= 3 ? ONE_OF(sItems1) : r <= 6 ? ONE_OF(sItems4) : ONE_OF(sItems7);
    if (item != ITEM_NONE)
        StringCopy(gStringVar1, GetItemName(item));
    for (i = 0; i < s.team; i++)
    {
        struct Pokemon *mon = &team[i];
        u32 value = GetMonData(mon, MON_DATA_MAX_HP);
        switch (what)
        {
        case PT_HP_DOWN:
            value -= value / 5;
            SetMonData(mon, MON_DATA_HP, &value);
            break;
        case PT_POISON:   Afflict(mon, STATUS1_POISON, TYPE_POISON, TYPE_STEEL); break;
        case PT_PARALYZE: Afflict(mon, STATUS1_PARALYSIS, TYPE_ELECTRIC, TYPE_ELECTRIC); break;
        case PT_BURN:     Afflict(mon, STATUS1_BURN, TYPE_FIRE, TYPE_FIRE); break;
        case PT_SLEEP:
            value = STATUS1_SLEEP_TURN(2 + Random() % 2);
            if (i == one)
                SetMonData(mon, MON_DATA_STATUS, &value);
            break;
        case PT_FREEZE:
            if (i == one)
                Afflict(mon, STATUS1_FREEZE, TYPE_ICE, TYPE_ICE);
            break;
        case PT_BERRY:
        case PT_ITEM:
            Give(mon, item);
            break;
        case PT_LEVEL_UP:
            SetLevel(mon, GetMonData(mon, MON_DATA_LEVEL) + 3);
            FillHp(mon);
            break;
        }
    }
}

static const u8 *const sTeamText[9][2] =
{
    [PT_HP_DOWN]  = {COMPOUND_STRING("The opponent’s Pokémon lost some of their HP!"), COMPOUND_STRING("Your Pokémon lost some of their HP!")},
    [PT_POISON]   = {COMPOUND_STRING("The opponent’s Pokémon were poisoned!"), COMPOUND_STRING("Your Pokémon were poisoned!")},
    [PT_PARALYZE] = {COMPOUND_STRING("The opponent’s Pokémon were paralyzed!"), COMPOUND_STRING("Your Pokémon were paralyzed!")},
    [PT_BURN]     = {COMPOUND_STRING("The opponent’s Pokémon were burned!"), COMPOUND_STRING("Your Pokémon were burned!")},
    [PT_SLEEP]    = {COMPOUND_STRING("One of the opponent’s Pokémon fell asleep!"), COMPOUND_STRING("One of your Pokémon fell asleep!")},
    [PT_FREEZE]   = {COMPOUND_STRING("One of the opponent’s Pokémon was frozen!"), COMPOUND_STRING("One of your Pokémon was frozen!")},
    [PT_BERRY]    = {COMPOUND_STRING("The opponent’s Pokémon were each given a Berry: {STR_VAR_1}!"), COMPOUND_STRING("Your Pokémon were each given a Berry: {STR_VAR_1}!")},
    [PT_ITEM]     = {COMPOUND_STRING("The opponent’s Pokémon were each given an item: {STR_VAR_1}!"), COMPOUND_STRING("Your Pokémon were each given an item: {STR_VAR_1}!")},
    [PT_LEVEL_UP] = {COMPOUND_STRING("The opponent’s Pokémon went up three levels for this battle!"), COMPOUND_STRING("Your Pokémon went up three levels for this battle!")},
};

static const u8 *const sFieldText[] =
{
    [PT_PANEL_SUN - PT_PANEL_SUN]     = COMPOUND_STRING("The battlefield will be in harsh sunlight!"),
    [PT_PANEL_RAIN - PT_PANEL_SUN]    = COMPOUND_STRING("It will rain on the battlefield!"),
    [PT_PANEL_SAND - PT_PANEL_SUN]    = COMPOUND_STRING("A sandstorm will blow on the battlefield!"),
    [PT_PANEL_FOG - PT_PANEL_SUN]     = COMPOUND_STRING("The battlefield will be deep in fog!"),
    [PT_PANEL_HAIL - PT_PANEL_SUN]    = COMPOUND_STRING("It will hail on the battlefield!"),
    [PT_PANEL_TRICK - PT_PANEL_SUN]   = COMPOUND_STRING("The battle will start in a Trick Room!"),
    [PT_PANEL_FASTER - PT_PANEL_SUN]  = COMPOUND_STRING("The Game Board will move faster from now on!"),
    [PT_PANEL_SLOWER - PT_PANEL_SUN]  = COMPOUND_STRING("The Game Board will move slower from now on!"),
    [PT_PANEL_RANDOM - PT_PANEL_SUN]  = COMPOUND_STRING("The Game Board will choose by itself!"),
    [PT_PANEL_SWAP - PT_PANEL_SUN]    = COMPOUND_STRING("You and your opponent trade teams for this battle!"),
    [PT_PANEL_BP1 - PT_PANEL_SUN]     = COMPOUND_STRING("You’ll get 1 Battle Point!"),
    [PT_PANEL_SKIP - PT_PANEL_SUN]    = COMPOUND_STRING("There will be no battle this time! On to the next one!"),
    [PT_PANEL_NOTHING - PT_PANEL_SUN] = COMPOUND_STRING("Nothing happened!"),
    [PT_PANEL_BP3 - PT_PANEL_SUN]     = COMPOUND_STRING("You’ll get 3 Battle Points!"),
};

// special: what the board stopped on happens, and is told (gStringVar4). VAR_RESULT = SNF_DO_GO, SNF_DO_SKIP, or
// SNF_DO_LOOP (the board chose another panel: again)
void PW_SnfArcadeEvent(void)
{
    u32 i, p = gPwSnfBoard.events[gPwSnfBoard.stopped % 16];

    gSpecialVar_Result = SNF_DO_GO;
    s.event = p;
    if (p < PT_PANEL_SUN)
    {
        bool32 ally = p >= PT_PANEL_ALLY;
        PanelOnTeam(ally ? ME : FOE, p % 9);
        Say(sTeamText[p % 9][ally]);
        return;
    }
    switch (p)
    {
    case PT_PANEL_FASTER:
        s.speed = min(7, s.speed + 1);
        break;
    case PT_PANEL_SLOWER:
        s.speed = s.speed ? s.speed - 1 : 0;
        break;
    case PT_PANEL_RANDOM:
        for (i = 0; i < 64 && gPwSnfBoard.events[gPwSnfBoard.stopped % 16] == PT_PANEL_RANDOM; i++)
            gPwSnfBoard.stopped = Random() % 16;
        if (i < 64)
            gSpecialVar_Result = SNF_DO_LOOP;
        break;
    case PT_PANEL_SWAP:
        for (i = 0; i < s.team; i++)
        {
            struct Pokemon mon = ME[i];
            ME[i] = FOE[i];
            FOE[i] = mon;
        }
        s.swapped = TRUE;
        break;
    case PT_PANEL_BP1:
        s.bpExtra += 1;
        break;
    case PT_PANEL_BP3:
        s.bpExtra += 3;
        break;
    case PT_PANEL_SKIP:
        gSpecialVar_Result = SNF_DO_SKIP;
        break;
    }
    Say(sFieldText[p - PT_PANEL_SUN]);
}

// ---------------------------------------------------------------------------------------------
// Menus: each is built here, shown by the script, and answered by PW_SnfPick

enum
{
    MENU_DESK,
    MENU_NEXT,
    MENU_CASTLE,
    MENU_HEAL,
    MENU_ITEMS,
    MENU_BERRIES,
    MENU_HOLD,
    MENU_FOES,
    MENU_FOE,
};

enum
{
    PICK_BACK = 1,
    PICK_GO,
    PICK_INFO,
    PICK_RECORDS,
    PICK_QUIT,
    PICK_HEAL,
    PICK_ITEMS,
    PICK_FOES,
    PICK_PASS,
    PICK_RANK,
    PICK_HP,
    PICK_PP,
    PICK_BOTH,
    PICK_BERRIES,
    PICK_HOLD,
    PICK_FOE,               // + 0-2
    PICK_WHO = PICK_FOE + 4,
    PICK_STATS,
    PICK_MOVES,
    PICK_UP,
    PICK_DOWN,
    PICK_ITEM = 64,         // + an item's place in sShop
};

enum { RANK_HEAL, RANK_ITEMS, RANK_INFO };

#define SHOP_BERRIES 32

static const u16 sShop[][3] =       // item, points, rank; the first SHOP_BERRIES are Berries
{
    {ITEM_CHERI_BERRY, 2, 0}, {ITEM_CHESTO_BERRY, 2, 0}, {ITEM_PECHA_BERRY, 2, 0}, {ITEM_RAWST_BERRY, 2, 0},
    {ITEM_ASPEAR_BERRY, 2, 0}, {ITEM_PERSIM_BERRY, 2, 0}, {ITEM_LUM_BERRY, 5, 0}, {ITEM_SITRUS_BERRY, 5, 0},
    {ITEM_LIECHI_BERRY, 5, 2}, {ITEM_GANLON_BERRY, 5, 2}, {ITEM_SALAC_BERRY, 5, 2}, {ITEM_PETAYA_BERRY, 5, 2},
    {ITEM_APICOT_BERRY, 5, 2}, {ITEM_LANSAT_BERRY, 5, 2}, {ITEM_STARF_BERRY, 5, 2}, {ITEM_OCCA_BERRY, 5, 2},
    {ITEM_PASSHO_BERRY, 5, 2}, {ITEM_WACAN_BERRY, 5, 2}, {ITEM_RINDO_BERRY, 5, 2}, {ITEM_YACHE_BERRY, 5, 2},
    {ITEM_CHOPLE_BERRY, 5, 2}, {ITEM_KEBIA_BERRY, 5, 2}, {ITEM_SHUCA_BERRY, 5, 2}, {ITEM_COBA_BERRY, 5, 2},
    {ITEM_PAYAPA_BERRY, 5, 2}, {ITEM_TANGA_BERRY, 5, 2}, {ITEM_CHARTI_BERRY, 5, 2}, {ITEM_KASIB_BERRY, 5, 2},
    {ITEM_HABAN_BERRY, 5, 2}, {ITEM_COLBUR_BERRY, 5, 2}, {ITEM_BABIRI_BERRY, 5, 2}, {ITEM_CHILAN_BERRY, 5, 2},

    {ITEM_POWER_HERB, 5, 1}, {ITEM_KINGS_ROCK, 10, 1}, {ITEM_METRONOME, 10, 1}, {ITEM_LIGHT_CLAY, 10, 1}, {ITEM_GRIP_CLAW, 10, 1},
    {ITEM_BIG_ROOT, 10, 1}, {ITEM_TOXIC_ORB, 10, 1}, {ITEM_FLAME_ORB, 10, 1}, {ITEM_QUICK_CLAW, 15, 1}, {ITEM_SHELL_BELL, 15, 1},
    {ITEM_LIGHT_BALL, 15, 1}, {ITEM_THICK_CLUB, 15, 1},
    {ITEM_WHITE_HERB, 5, 2}, {ITEM_FOCUS_SASH, 10, 2}, {ITEM_FOCUS_BAND, 15, 2}, {ITEM_LEFTOVERS, 20, 2}, {ITEM_BRIGHT_POWDER, 20, 2},
    {ITEM_SCOPE_LENS, 20, 2}, {ITEM_WIDE_LENS, 20, 2}, {ITEM_ZOOM_LENS, 20, 2}, {ITEM_CHOICE_BAND, 20, 2}, {ITEM_CHOICE_SPECS, 20, 2},
    {ITEM_CHOICE_SCARF, 20, 2}, {ITEM_MUSCLE_BAND, 20, 2}, {ITEM_WISE_GLASSES, 20, 2}, {ITEM_EXPERT_BELT, 20, 2}, {ITEM_LIFE_ORB, 20, 2},
};

static const u8 sRankCost[3][2] = {{100, 100}, {100, 150}, {50, 0}};

static void Add(const u8 *text, u32 id)
{
    struct ListMenuItem item;
    u8 *name = Alloc(48);

    StringExpandPlaceholders(name, text);
    item.name = name;
    item.id = id;
    MultichoiceDynamic_PushElement(item);
}

static void AddPriced(const u8 *text, u32 points, u32 id)
{
    Num(gStringVar1, points);
    StringCopy(gStringVar2, text);
    Add(COMPOUND_STRING("{STR_VAR_2} ({STR_VAR_1} CP)"), id);
}

static void AddRank(u32 kind)
{
    u32 rank = SAVE.castleRank[kind];
    if (rank < 2 && sRankCost[kind][rank])
        AddPriced(COMPOUND_STRING("Rank up"), sRankCost[kind][rank], PICK_RANK);
}

static const u8 *const sPlace[MAX_TEAM] = {COMPOUND_STRING("First Pokémon"), COMPOUND_STRING("Second Pokémon"),
                                           COMPOUND_STRING("Third Pokémon"), COMPOUND_STRING("Fourth Pokémon")};

// special: VAR_0x8004 = SNF_MENU_*; VAR_0x8005: the menu that was open. The question is in gStringVar4
void PW_SnfMenu(void)
{
    u32 i;

    if (!gSpecialVar_0x8005)
        s.menu = gSpecialVar_0x8004 == SNF_MENU_DESK ? MENU_DESK : InCastle() ? MENU_CASTLE : MENU_NEXT;
    switch (s.menu)
    {
    case MENU_DESK:
        Add(COMPOUND_STRING("Challenge"), PICK_GO);
        Add(COMPOUND_STRING("Info"), PICK_INFO);
        Add(COMPOUND_STRING("Records"), PICK_RECORDS);
        Add(COMPOUND_STRING("Cancel"), PICK_QUIT);
        break;
    case MENU_NEXT:
        Add(COMPOUND_STRING("Go on"), PICK_GO);
        Add(COMPOUND_STRING("Give up"), PICK_QUIT);
        break;
    case MENU_CASTLE:
        Add(COMPOUND_STRING("Battle"), PICK_GO);
        Add(COMPOUND_STRING("Heal"), PICK_HEAL);
        Add(COMPOUND_STRING("Items"), PICK_ITEMS);
        Add(COMPOUND_STRING("Opponent"), PICK_FOES);
        if (Round() >= 4 && !s.brain)
            AddPriced(COMPOUND_STRING("Pass"), 50, PICK_PASS);
        Add(COMPOUND_STRING("Give up"), PICK_QUIT);
        break;
    case MENU_HEAL:
        AddPriced(COMPOUND_STRING("Restore HP"), 10, PICK_HP);
        if (SAVE.castleRank[RANK_HEAL] >= 1)
            AddPriced(COMPOUND_STRING("Restore PP"), 8, PICK_PP);
        if (SAVE.castleRank[RANK_HEAL] >= 2)
            AddPriced(COMPOUND_STRING("Restore both"), 12, PICK_BOTH);
        AddRank(RANK_HEAL);
        Add(COMPOUND_STRING("Back"), PICK_BACK);
        break;
    case MENU_ITEMS:
        Add(COMPOUND_STRING("Berries"), PICK_BERRIES);
        if (SAVE.castleRank[RANK_ITEMS] >= 1)
            Add(COMPOUND_STRING("Hold items"), PICK_HOLD);
        AddRank(RANK_ITEMS);
        Add(COMPOUND_STRING("Back"), PICK_BACK);
        break;
    case MENU_BERRIES:
    case MENU_HOLD:
        for (i = s.menu == MENU_HOLD ? SHOP_BERRIES : 0; i < (s.menu == MENU_HOLD ? ARRAY_COUNT(sShop) : SHOP_BERRIES); i++)
            if (sShop[i][2] <= SAVE.castleRank[RANK_ITEMS])
                AddPriced(GetItemName(sShop[i][0]), sShop[i][1], PICK_ITEM + i);
        Add(COMPOUND_STRING("Back"), PICK_BACK);
        break;
    case MENU_FOES:
        for (i = 0; i < s.team; i++)
            Add(s.known[i] ? GetSpeciesName(GetMonData(&FOE[i], MON_DATA_SPECIES)) : sPlace[i], PICK_FOE + i);
        AddRank(RANK_INFO);
        Add(COMPOUND_STRING("Back"), PICK_BACK);
        break;
    case MENU_FOE:
        AddPriced(COMPOUND_STRING("Who is it?"), 1, PICK_WHO);
        AddPriced(COMPOUND_STRING("Its stats"), 2, PICK_STATS);
        if (SAVE.castleRank[RANK_INFO] >= 1)
            AddPriced(COMPOUND_STRING("Its moves"), 5, PICK_MOVES);
        if (s.level[s.slot] == 0)
        {
            AddPriced(COMPOUND_STRING("Raise 5 levels"), 1, PICK_UP);
            AddPriced(COMPOUND_STRING("Lower 5 levels"), 15, PICK_DOWN);
        }
        Add(COMPOUND_STRING("Back"), PICK_BACK);
        break;
    }
    Num(gStringVar1, SAVE.castlePoints);
    Num(gStringVar2, s.battle + 1);
    if (s.menu == MENU_DESK)
        Say(COMPOUND_STRING("What would you like to do?"));
    else if (s.menu == MENU_NEXT)
        Say(COMPOUND_STRING("Battle number {STR_VAR_2} is next. Are you ready?"));
    else if (s.menu == MENU_CASTLE)
        Say(COMPOUND_STRING("Battle number {STR_VAR_2} is next. You have {STR_VAR_1} Castle Points."));
    else
        Say(COMPOUND_STRING("You have {STR_VAR_1} Castle Points."));
}

static bool32 Spend(u32 points)
{
    if (SAVE.castlePoints < points)
    {
        Say(COMPOUND_STRING("I’m sorry. You don’t have enough Castle Points."));
        return FALSE;
    }
    SAVE.castlePoints -= points;
    return TRUE;
}

static void FoeInfo(u32 what)
{
    static const u8 *const sNames[] = {COMPOUND_STRING("HP "), COMPOUND_STRING(", Attack "), COMPOUND_STRING(", Defense "),
                                       COMPOUND_STRING(", Sp. Atk "), COMPOUND_STRING(", Sp. Def "), COMPOUND_STRING(", Speed ")};
    static const u8 sData[] = {MON_DATA_MAX_HP, MON_DATA_ATK, MON_DATA_DEF, MON_DATA_SPATK, MON_DATA_SPDEF, MON_DATA_SPEED};
    struct Pokemon *mon = &FOE[s.slot];
    u32 i;
    u8 text[200];

    StringCopy(gStringVar1, GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)));
    Num(gStringVar2, GetMonData(mon, MON_DATA_LEVEL));
    s.known[s.slot] = 1;
    if (what == PICK_WHO)
    {
        StringCopy(gStringVar3, GetItemName(GetMonData(mon, MON_DATA_HELD_ITEM)));
        Say(COMPOUND_STRING("It’s a Lv. {STR_VAR_2} {STR_VAR_1}, and it’s holding this: {STR_VAR_3}."));
        return;
    }
    if (what == PICK_STATS)
    {
        StringCopy(text, COMPOUND_STRING("{STR_VAR_1} has these stats: "));
        for (i = 0; i < ARRAY_COUNT(sData); i++)
        {
            u8 num[6];
            StringAppend(text, sNames[i]);
            Num(num, GetMonData(mon, sData[i]));
            StringAppend(text, num);
        }
    }
    else
    {
        StringCopy(text, COMPOUND_STRING("{STR_VAR_1} knows "));
        for (i = 0; i < MAX_MON_MOVES; i++)
        {
            u32 move = GetMonData(mon, MON_DATA_MOVE1 + i);
            if (move == MOVE_NONE)
                break;
            if (i)
                StringAppend(text, COMPOUND_STRING(", "));
            StringAppend(text, GetMoveName(move));
        }
    }
    StringAppend(text, COMPOUND_STRING("."));
    Say(text);
}

static void SayRecords(void)
{
    Num(gStringVar1, Streak());
    Num(gStringVar2, SAVE.best[s.facility]);
    StringCopy(gStringVar3, gText_EmptyString3);
    if (SAVE.gold & (1u << s.facility))
        StringCopy(gStringVar3, COMPOUND_STRING("\pYou hold the Silver and Gold Prints."));
    else if (SAVE.silver & (1u << s.facility))
        StringCopy(gStringVar3, COMPOUND_STRING("\pYou hold the Silver Print."));
    Say(COMPOUND_STRING("Your streak here is now {STR_VAR_1}. Your best is {STR_VAR_2} in a row.{STR_VAR_3}"));
}

// special: VAR_RESULT = what was picked -> SNF_DO_*
void PW_SnfPick(void)
{
    u32 pick = gSpecialVar_Result, kind;

    gSpecialVar_Result = SNF_DO_LOOP;
    if (pick == MULTI_B_PRESSED)
        pick = s.menu == MENU_DESK ? PICK_QUIT : (s.menu == MENU_NEXT || s.menu == MENU_CASTLE) ? 0 : PICK_BACK;
    if (pick >= PICK_ITEM && pick < PICK_ITEM + ARRAY_COUNT(sShop))
    {
        s.item = pick - PICK_ITEM;
        if (SAVE.castlePoints >= sShop[s.item][1])
        {
            gSpecialVar_Result = SNF_DO_MON;
            return;
        }
        Spend(sShop[s.item][1]);
        gSpecialVar_Result = SNF_DO_SAY;
        return;
    }
    switch (pick)
    {
    case PICK_GO:
        gSpecialVar_Result = SNF_DO_GO;
        break;
    case PICK_QUIT:
        gSpecialVar_Result = SNF_DO_QUIT;
        break;
    case PICK_INFO:
        Say(FAC->info);
        gSpecialVar_Result = SNF_DO_SAY;
        break;
    case PICK_RECORDS:
        SayRecords();
        gSpecialVar_Result = SNF_DO_SAY;
        break;
    case PICK_BACK:
        s.menu = s.menu == MENU_FOE ? MENU_FOES : (s.menu == MENU_BERRIES || s.menu == MENU_HOLD) ? MENU_ITEMS : MENU_CASTLE;
        break;
    case PICK_HEAL:     s.menu = MENU_HEAL; break;
    case PICK_ITEMS:    s.menu = MENU_ITEMS; break;
    case PICK_BERRIES:  s.menu = MENU_BERRIES; break;
    case PICK_HOLD:     s.menu = MENU_HOLD; break;
    case PICK_FOES:     s.menu = MENU_FOES; break;
    case PICK_FOE:
    case PICK_FOE + 1:
    case PICK_FOE + 2:
        s.slot = pick - PICK_FOE;
        s.menu = MENU_FOE;
        break;
    case PICK_PASS:
        gSpecialVar_Result = Spend(50) ? SNF_DO_SKIP : SNF_DO_SAY;
        break;
    case PICK_RANK:
        kind = s.menu == MENU_HEAL ? RANK_HEAL : s.menu == MENU_ITEMS ? RANK_ITEMS : RANK_INFO;
        gSpecialVar_Result = SNF_DO_SAY;
        if (Spend(sRankCost[kind][SAVE.castleRank[kind]]))
        {
            SAVE.castleRank[kind]++;
            Say(COMPOUND_STRING("Very good. More services are open to you now."));
        }
        break;
    case PICK_HP:
    case PICK_PP:
    case PICK_BOTH:
        s.item = pick;
        gSpecialVar_Result = SNF_DO_MON;
        if (SAVE.castlePoints < (pick == PICK_HP ? 10 : pick == PICK_PP ? 8 : 12))
        {
            Spend(9999);
            gSpecialVar_Result = SNF_DO_SAY;
        }
        break;
    case PICK_WHO:
    case PICK_STATS:
    case PICK_MOVES:
        if (Spend(pick == PICK_WHO ? 1 : pick == PICK_STATS ? 2 : 5))
            FoeInfo(pick);
        gSpecialVar_Result = SNF_DO_SAY;
        break;
    case PICK_UP:
    case PICK_DOWN:
        if (Spend(pick == PICK_UP ? 1 : 15))
        {
            s.level[s.slot] = pick == PICK_UP ? 5 : -5;
            SetLevel(&FOE[s.slot], BattleLevel() + s.level[s.slot]);
            FillHp(&FOE[s.slot]);
            if (pick == PICK_UP)
                Say(COMPOUND_STRING("It will battle five levels higher."));
            else
                Say(COMPOUND_STRING("It will battle five levels lower."));
        }
        gSpecialVar_Result = SNF_DO_SAY;
        break;
    }
}

// special: VAR_0x8004 = the Pokémon the Castle's service is for. VAR_RESULT = there's something to say (gStringVar4)
void PW_SnfMonPicked(void)
{
    struct Pokemon *mon = &ME[gSpecialVar_0x8004];

    gSpecialVar_Result = FALSE;
    if (gSpecialVar_0x8004 >= s.team)
        return;
    gSpecialVar_Result = TRUE;
    if (s.menu == MENU_HEAL)
    {
        if (!Spend(s.item == PICK_HP ? 10 : s.item == PICK_PP ? 8 : 12))
            return;
        if (s.item != PICK_PP)
            FillHp(mon);
        if (s.item != PICK_HP)
            MonRestorePP(mon);
        GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        Say(COMPOUND_STRING("{STR_VAR_1} has been looked after."));
        return;
    }
    if (!Spend(sShop[s.item][1]))
        return;
    Give(mon, sShop[s.item][0]);
    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    StringGet_Nickname(gStringVar1);
    StringCopy(gStringVar2, GetItemName(sShop[s.item][0]));
    Say(COMPOUND_STRING("{STR_VAR_1} is holding this now: {STR_VAR_2}."));
}

// ---------------------------------------------------------------------------------------------
// Lines

// special: VAR_0x8005 = SNF_LINE_*: into gStringVar4
void PW_SnfLine(void)
{
    static const u8 *const sBrainLine[SNF_COUNT] =
    {
        [SNF_CASTLE]       = COMPOUND_STRING("This battle is not like the others. Castle Valet Darach is on his way!"),
        [SNF_FACTORY]      = COMPOUND_STRING("Wait a moment, please... Factory Head Thorton wants to see your data himself!"),
        [SNF_FACTORY_OPEN] = COMPOUND_STRING("Wait a moment, please... Factory Head Thorton wants to see your data himself!"),
        [SNF_HALL]         = COMPOUND_STRING("And now, the one you’ve all been waiting for! Hall Matron Argenta!"),
        [SNF_ARCADE]       = COMPOUND_STRING("Listen to that crowd! Here comes our Arcade Star, Dahlia!"),
        [SNF_TOWER]        = COMPOUND_STRING("The Tower Tycoon himself is here! Please get ready for Palmer!"),
        [SNF_TOWER_DOUBLE] = COMPOUND_STRING("The Tower Tycoon himself is here! Please get ready for Palmer!"),
    };

    Num(gStringVar1, s.battle + 1);
    StringCopy(gStringVar2, FAC->name);
    switch (gSpecialVar_0x8005)
    {
    case SNF_LINE_WELCOME:
        if (s.facility == SNF_TOWER_DOUBLE)
            Say(COMPOUND_STRING("Welcome to the {STR_VAR_2}! This is the counter for Double Battles."));
        else if (s.facility == SNF_FACTORY_OPEN)
            Say(COMPOUND_STRING("Welcome to the {STR_VAR_2}! At this counter, every rental is Lv. 100."));
        else if (s.facility == SNF_FACTORY)
            Say(COMPOUND_STRING("Welcome to the {STR_VAR_2}! At this counter, every rental is Lv. 50."));
        else
            Say(COMPOUND_STRING("Welcome to the {STR_VAR_2}!"));
        break;
    case SNF_LINE_CHOOSE:
        Num(gStringVar1, FAC->team);
        if (InHall())
            Say(COMPOUND_STRING("Which Pokémon will you enter? Please choose one."));
        else
            Say(COMPOUND_STRING("Please choose the {STR_VAR_1} Pokémon you’ll enter. No two may be alike."));
        break;
    case SNF_LINE_LEFT:
        Say(COMPOUND_STRING("I’m sorry. You left in the middle of your last challenge, so that streak is over."));
        break;
    case SNF_LINE_SAVE:
        Say(COMPOUND_STRING("Your game has to be saved before you go in."));
        break;
    case SNF_LINE_THISWAY:
        Say(COMPOUND_STRING("Then this way, please! Good luck!"));
        break;
    case SNF_LINE_FOE:
        Say(s.brain ? FAC->intro[s.brain - 1] : FoeClass()->intro[s.foe & 1]);
        break;
    case SNF_LINE_BRAIN:
        Say(sBrainLine[s.facility]);
        break;
    case SNF_LINE_AFTER:
        Say(FAC->after[s.brain == 2]);
        break;
    case SNF_LINE_HINT:
        SayHint();
        break;
    case SNF_LINE_POINTS:
        Num(gStringVar1, s.points);
        Num(gStringVar2, SAVE.castlePoints);
        Say(COMPOUND_STRING("You earned {STR_VAR_1} Castle Points. You have {STR_VAR_2} now."));
        break;
    case SNF_LINE_HALL:
        StringCopy(gStringVar1, GetSpeciesName(SAVE.hallSpecies));
        Say(COMPOUND_STRING("Your streak here was made with {STR_VAR_1}. With another Pokémon you’ll start over. Is that all right?"));
        break;
    case SNF_LINE_HEALED:
        Say(COMPOUND_STRING("Your Pokémon have been healed."));
        break;
    case SNF_LINE_BYE:
        Say(COMPOUND_STRING("We hope to see you again!"));
        break;
    case SNF_LINE_QUIT:
        Say(COMPOUND_STRING("If you give up, your streak ends here. Are you sure?"));
        break;
    case SNF_LINE_PRINT:
        StringCopy(gStringVar1, gSaveBlock2Ptr->playerName);
        if (s.print == 2)
            Say(COMPOUND_STRING("{STR_VAR_1} received the {STR_VAR_2}’s Gold Print!"));
        else
            Say(COMPOUND_STRING("{STR_VAR_1} received the {STR_VAR_2}’s Silver Print!"));
        break;
    case SNF_LINE_RESULT:
        Num(gStringVar1, s.count);
        if (s.won)
            Say(COMPOUND_STRING("Congratulations! That makes {STR_VAR_1} wins in a row!"));
        else if (s.count == 0)
            Say(COMPOUND_STRING("What a pity. Do try again!"));
        else if (s.count == 1)
            Say(COMPOUND_STRING("What a pity. Your streak ends with one win."));
        else
            Say(COMPOUND_STRING("What a pity. Your streak ends with {STR_VAR_1} wins."));
        break;
    }
}
