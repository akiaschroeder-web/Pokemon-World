// Pokémon World: Pokémon Black's Day Care (Route 3, global script 2200), the Eggs it makes and
// their hatching, for Unova - written from Black's own code (addresses in the comments).
//
// Black's Day Care object (fieldmap + 0x128, 0x02188d50) is {heap, field, save data, u16 step
// counter at +12}; its save data (0x0200bc20-0x0200bd48) is two slots of {u32 occupied, the
// 220-byte Pokémon, u32 steps} and an Egg-waiting word at +456. Here the two Pokémon live in our
// Day Care's storage (gSaveBlock1Ptr->daycare: a BoxPokemon and its steps each) and the Egg-waiting
// word is FLAG_PENDING_DAYCARE_EGG; Black's egg-cycle accumulator (save block 28 +120) is
// gPokemonStoragePtr->unova.eggStepAcc. Everything else follows Black.
//
// Species data (abilities, egg groups, egg cycles, gender ratios, growth rates, level-up learnsets)
// is our engine's, as everywhere else in the game; the Egg-only tables - the species an Egg hatches
// as, Egg moves, the TM list and who learns which TM - are Black's (src/data/bw_daycare.h).

#include "global.h"
#include "bw_daycare.h"
#include "daycare.h"
#include "event_data.h"
#include "mail.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "rtc.h"
#include "string_util.h"
#include "constants/abilities.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/vars.h"

#include "data/bw_daycare.h"

#define DC (&gSaveBlock1Ptr->daycare)
#define BW_VAR_DAYCARE_MAN (VAR_UNOVA_START + 0x139)   // Black's work variable 0x4139 (0x021c33a4 / 0x021c33e0)

// Black's species numbers (national dex)
#define BW_NIDORAN_F  29
#define BW_NIDORAN_M  32
#define BW_DITTO      132
#define BW_PICHU      172
#define BW_VOLBEAT    313
#define BW_ILLUMISE   314
#define BW_BURMY      412
#define BW_WORMADAM   413
#define BW_SHELLOS    422
#define BW_GASTRODON  423
#define BW_SHAYMIN    492
#define BW_PHIONE     489
#define BW_MANAPHY    490
#define BW_BASCULIN   550
#define BW_DEERLING   585
#define BW_SAWSBUCK   586
#define BW_SPECIES_MAX 649   // 0x021c4504 / 0x021c447c: species < 0x289

// Black's random(n) (0x02005728): the high word of its generator times n, >> 32
static u32 BwRandom(u32 n)
{
    return ((u64)Random32() * n) >> 32;
}

static bool32 Occupied(u8 slot)
{
    return slot < DAYCARE_MON_COUNT && GetBoxMonData(&DC->mons[slot].mon, MON_DATA_SPECIES) != SPECIES_NONE;
}

static u16 Dex(struct BoxPokemon *mon)
{
    return SpeciesToNationalPokedexNum(GetBoxMonData(mon, MON_DATA_SPECIES));
}

static u8 Form(struct BoxPokemon *mon)
{
    return GetFormIdFromFormSpeciesId(GetBoxMonData(mon, MON_DATA_SPECIES));
}

static u8 BwGenderOf(struct BoxPokemon *mon)   // Black's param 110: 0 male, 1 female, 2 none
{
    u8 g = GetBoxMonGender(mon);
    return g == MON_MALE ? 0 : g == MON_FEMALE ? 1 : 2;
}

u8 BwDaycare_Count(void)
{
    return Occupied(0) + Occupied(1);
}

bool8 BwDaycare_EggWaiting(void)
{
    return FlagGet(FLAG_PENDING_DAYCARE_EGG);
}

struct BoxPokemon *BwDaycare_Mon(u8 slot)
{
    return &DC->mons[Occupied(slot) ? slot : 0].mon;   // 0x0200bc2c
}

// --- compatibility

// 0x021c37f8: same species (Black's number, whatever the forms): 70 from different trainers, 50
// from the same one; different species: 50 / 20
static u8 CompatScore(struct BoxPokemon *a, struct BoxPokemon *b)
{
    bool32 sameOt = GetBoxMonData(a, MON_DATA_OT_ID) == GetBoxMonData(b, MON_DATA_OT_ID);
    if (Dex(a) == Dex(b))
        return sameOt ? 50 : 70;
    return sameOt ? 20 : 50;
}

u8 BwDaycare_Compatibility(void)
{
    struct BoxPokemon *m[2];
    const struct SpeciesInfo *info[2];
    u32 i, j;
    bool32 shared = FALSE;
    if (BwDaycare_Count() < 2)       // 0x021c34c4
        return 0;
    for (i = 0; i < 2; i++)          // 0x021c36ec
    {
        m[i] = BwDaycare_Mon(i);
        info[i] = &gSpeciesInfo[GetBoxMonData(m[i], MON_DATA_SPECIES)];
    }
    for (i = 0; i < 2; i++)
        for (j = 0; j < EGG_GROUPS_PER_MON; j++)
            if (info[i]->eggGroups[j] == EGG_GROUP_NO_EGGS_DISCOVERED)   // Black's egg group 15
                return 0;
    if (Dex(m[0]) == BW_DITTO && Dex(m[1]) == BW_DITTO)
        return 0;
    if (Dex(m[0]) == BW_DITTO || Dex(m[1]) == BW_DITTO)
        return CompatScore(m[0], m[1]);
    if (BwGenderOf(m[0]) == BwGenderOf(m[1]) || BwGenderOf(m[0]) == 2 || BwGenderOf(m[1]) == 2)
        return 0;
    for (i = 0; i < EGG_GROUPS_PER_MON; i++)
        for (j = 0; j < EGG_GROUPS_PER_MON; j++)
            if (info[0]->eggGroups[i] == info[1]->eggGroups[j])
                shared = TRUE;
    if (!shared)
        return 0;
    return CompatScore(m[0], m[1]);
}

// --- levels and the fee

// The level `exp` experience points make for a species (0x0201850c)
static u8 LevelForExp(u16 species, u32 exp)
{
    u8 growth = gSpeciesInfo[species].growthRate;
    s32 level = 1;
    while (level <= MAX_LEVEL && gExperienceTables[growth][level] <= exp)
        level++;
    return level - 1;
}

// 0x021c3510: exp + steps, saturated at 0xFFFFFFFF
static u32 AddSteps(u32 exp, u32 steps)
{
    return exp + steps < exp ? 0xFFFFFFFF : exp + steps;
}

u16 BwDaycare_NewLevel(u8 slot)
{
    struct BoxPokemon *mon;
    if (!Occupied(slot))             // 0x021c341c: an empty slot gives 1
        return 1;
    mon = &DC->mons[slot].mon;
    return LevelForExp(GetBoxMonData(mon, MON_DATA_SPECIES), AddSteps(GetBoxMonData(mon, MON_DATA_EXP), DC->mons[slot].steps));
}

u16 BwDaycare_LevelGain(u8 slot)
{
    return BwDaycare_NewLevel(slot) - GetLevelFromBoxMonExp(BwDaycare_Mon(slot));   // 0x021c3490
}

u16 BwDaycare_Cost(u8 slot)
{
    return 100 * (BwDaycare_LevelGain(slot) + 1);   // 0x021c34b4
}

// 0x0215d14c (0x251, mode 0): which list label the withdraw menu uses - 0 no gender sign (a
// Nidoran without a nickname already has one in its name), 1 male, 2 female; any other mode 0
u16 BwDaycare_GenderClass(u16 mode, u8 slot)
{
    struct BoxPokemon *mon = BwDaycare_Mon(slot);
    u8 name[POKEMON_NAME_BUFFER_SIZE];
    u16 dex = Dex(mon);
    if (mode != 0)
        return 0;
    if (dex == BW_NIDORAN_M || dex == BW_NIDORAN_F)
    {
        GetBoxMonData(mon, MON_DATA_NICKNAME, name);   // Black's param 117: has a nickname
        if (StringCompare(name, GetSpeciesName(GetBoxMonData(mon, MON_DATA_SPECIES))) == 0)
            return 0;
    }
    switch (BwGenderOf(mon))
    {
    case 0:  return 1;
    case 1:  return 2;
    default: return 0;
    }
}

// --- deposit and withdraw

void BwDaycare_Deposit(u8 partySlot)
{
    struct Pokemon *mon;
    struct DaycareMon *dm;
    u8 n = BwDaycare_Count();
    if (n >= DAYCARE_MON_COUNT || partySlot >= gPlayerPartyCount)   // 0x021c3204
        return;
    mon = &gPlayerParty[partySlot];
    HealPokemon(mon);                                   // 0x0201b9f0: HP, status, PP
    if (SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)) == BW_SHAYMIN)   // 0x021c3250: form 0
    {
        u16 sp = GetFormSpeciesId(GetMonData(mon, MON_DATA_SPECIES), 0);
        SetMonData(mon, MON_DATA_SPECIES, &sp);
        CalculateMonStats(mon);
    }
    dm = &DC->mons[Occupied(n) ? 0 : n];                // 0x0200bc4c: the slot after the ones in use
    memset(&dm->mail, 0, sizeof(dm->mail));
    if (MonHasMail(mon))                                // Black keeps the whole Pokémon; ours keeps its mail here
    {
        u8 mailId = GetMonData(mon, MON_DATA_MAIL);
        StringCopy(dm->mail.otName, gSaveBlock2Ptr->playerName);
        GetMonNicknameVanilla(mon, dm->mail.monName);
        StripExtCtrlCodes(dm->mail.monName);
        dm->mail.gameLanguage = GAME_LANGUAGE;
        dm->mail.monLanguage = GetMonData(mon, MON_DATA_LANGUAGE);
        dm->mail.message = gSaveBlock1Ptr->mail[mailId];
        TakeMailFromMon(mon);
    }
    dm->mon = mon->box;
    dm->steps = 0;
    ZeroMonData(mon);                                   // 0x0201a9c8: out of the party
    CompactPartySlots();
    CalculatePlayerPartyCount();
    // 0x021c38dc: with no Chatot left in the party Black drops its recorded Chatter (ours has none)
}

// 0x021c360c: teach a move the way the Day Care does - nothing if known, else the first empty slot,
// else the first move goes and the others move up (0x020180f4)
static void LearnMove(struct Pokemon *mon, u16 move)
{
    u32 i;
    if (move == MOVE_NONE || MonKnowsMove(mon, move))
        return;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (GetMonData(mon, MON_DATA_MOVE1 + i) == MOVE_NONE)
        {
            SetMonMoveSlot(mon, move, i);
            return;
        }
    }
    DeleteFirstMoveAndGiveMoveToMon(mon, move);
}

void BwDaycare_Withdraw(u8 slot)
{
    struct Pokemon mon;
    struct DaycareMon *dm;
    const struct LevelUpMove *lv;
    u16 species;
    u32 exp, maxExp, i;
    u8 oldLevel, newLevel;
    if (!Occupied(slot))                                // 0x021c3270
        return;
    dm = &DC->mons[slot];
    BoxMonToMon(&dm->mon, &mon);
    species = GetMonData(&mon, MON_DATA_SPECIES);
    // 0x021c3530: the steps as experience, up to level 100's; stats again; the moves of each level passed
    maxExp = gExperienceTables[gSpeciesInfo[species].growthRate][MAX_LEVEL];
    oldLevel = GetMonData(&mon, MON_DATA_LEVEL);
    exp = AddSteps(GetMonData(&mon, MON_DATA_EXP), dm->steps);
    if (exp > maxExp)
        exp = maxExp;
    SetMonData(&mon, MON_DATA_EXP, &exp);
    CalculateMonStats(&mon);
    newLevel = GetMonData(&mon, MON_DATA_LEVEL);
    lv = GetSpeciesLevelUpLearnset(species);
    for (i = 0; lv[i].move != LEVEL_UP_MOVE_END && lv[i].level <= newLevel; i++)
        if (lv[i].level > oldLevel)
            LearnMove(&mon, lv[i].move);
    // 0x021c32bc: into the Pokédex as caught if it isn't yet
    if (!GetSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_GET_CAUGHT))
    {
        HandleSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_SEEN, GetMonData(&mon, MON_DATA_PERSONALITY));
        HandleSetPokedexFlag(SpeciesToNationalPokedexNum(species), FLAG_SET_CAUGHT, GetMonData(&mon, MON_DATA_PERSONALITY));
    }
    if (gPlayerPartyCount < PARTY_SIZE)                 // 0x0201a98c
    {
        gPlayerParty[gPlayerPartyCount] = mon;
        if (dm->mail.message.itemId)
            GiveMailToMon(&gPlayerParty[gPlayerPartyCount], &dm->mail.message);
        CalculatePlayerPartyCount();
    }
    ZeroBoxMonData(&dm->mon);                           // 0x0200bc88
    memset(&dm->mail, 0, sizeof(dm->mail));
    dm->steps = 0;
    if (!Occupied(0) && Occupied(1))                    // 0x021c36b0: the second moves up
    {
        DC->mons[0] = DC->mons[1];
        ZeroBoxMonData(&DC->mons[1].mon);
        memset(&DC->mons[1].mail, 0, sizeof(DC->mons[1].mail));
        DC->mons[1].steps = 0;
    }
}

// --- the Egg (0x021c38f4 and the steps it calls, in order)

struct BwEgg
{
    struct BoxPokemon *parent[2];   // [0] the male (or Ditto), [1] the female (or Ditto)
    u16 dex;                        // +0: Black's species number
    u8 form;                        // +4
    u8 nature;                      // +12
    u8 abilityNum;                  // +76: 0, 1, or 2 (hidden)
    u8 ivFrom[NUM_STATS];           // +88 / +112: 0 random, 1 from parent 0, 2 from parent 1
    u8 ivCount;                     // +136
    u32 personality;                // +52
    u16 moves[MAX_MON_MOVES];       // +60
    u8 moveCount;                   // +56
};

// Black's stat order for IVs and Power items: HP, Attack, Defense, Sp. Atk, Sp. Def, Speed
// (params 70, 71, 72, 74, 75, 73 at 0x021da918; items 294, 289-293 at 0x021da930)
static const u8 sIvData[NUM_STATS] = {MON_DATA_HP_IV, MON_DATA_ATK_IV, MON_DATA_DEF_IV, MON_DATA_SPATK_IV, MON_DATA_SPDEF_IV, MON_DATA_SPEED_IV};
static const u16 sPowerItems[NUM_STATS] = {ITEM_POWER_WEIGHT, ITEM_POWER_BRACER, ITEM_POWER_BELT, ITEM_POWER_LENS, ITEM_POWER_BAND, ITEM_POWER_ANKLET};

// 0x021da960: {baby, incense, species without the incense}
static const u16 sIncense[][3] =
{
    {298, ITEM_SEA_INCENSE, 183}, {360, ITEM_LAX_INCENSE, 202}, {439, ITEM_ODD_INCENSE, 122},
    {438, ITEM_ROCK_INCENSE, 185}, {446, ITEM_FULL_INCENSE, 143}, {458, ITEM_WAVE_INCENSE, 226},
    {406, ITEM_ROSE_INCENSE, 315}, {440, ITEM_LUCK_INCENSE, 113}, {433, ITEM_PURE_INCENSE, 358},
};

// 0x021c42f4: add a move to the Egg's list - known ones once; a full list drops its first
static void PushMove(struct BwEgg *e, u16 move)
{
    u32 i;
    if (move == MOVE_NONE)
        return;
    for (i = 0; i < e->moveCount; i++)
        if (e->moves[i] == move)
            return;
    if (e->moveCount < MAX_MON_MOVES)
    {
        e->moves[e->moveCount++] = move;
        return;
    }
    for (i = 0; i < MAX_MON_MOVES - 1; i++)
        e->moves[i] = e->moves[i + 1];
    e->moves[MAX_MON_MOVES - 1] = move;
}

static bool32 KnowsMove(struct BoxPokemon *mon, u16 move)
{
    u32 i;
    for (i = 0; i < MAX_MON_MOVES; i++)
        if (GetBoxMonData(mon, MON_DATA_MOVE1 + i) == move)
            return TRUE;
    return FALSE;
}

// 0x021c3bb0 / 0x021c3c5c: the parent whose species the Egg takes - the female, or the other one if she's Ditto
static struct BoxPokemon *SpeciesParent(struct BwEgg *e)
{
    return Dex(e->parent[1]) == BW_DITTO ? e->parent[0] : e->parent[1];
}

static void EggSpecies(struct BwEgg *e)
{
    struct BoxPokemon *p = SpeciesParent(e);
    u16 pd = Dex(p);
    u32 i;
    e->dex = pd < BW_SPECIES_MAX ? sBwEggBase[pd] : pd;                // 0x021c3a90 -> 0x021c4504
    if (pd == BW_NIDORAN_F || (pd >= BW_NIDORAN_M && pd <= BW_NIDORAN_M + 2))   // 0x021c3aac
        e->dex = BwRandom(2) == 0 ? BW_NIDORAN_F : BW_NIDORAN_M;
    if (pd == BW_VOLBEAT || pd == BW_ILLUMISE)                         // 0x021c3adc
        e->dex = BwRandom(2) == 0 ? BW_VOLBEAT : BW_ILLUMISE;
    if (pd == BW_MANAPHY)                                              // 0x021c3b0c
        e->dex = BW_PHIONE;
    for (i = 0; i < ARRAY_COUNT(sIncense); i++)                        // 0x021c3b2c
    {
        if (e->dex == sIncense[i][0] && GetBoxMonData(e->parent[0], MON_DATA_HELD_ITEM) != sIncense[i][1]
         && GetBoxMonData(e->parent[1], MON_DATA_HELD_ITEM) != sIncense[i][1])
        {
            e->dex = sIncense[i][2];
            break;
        }
    }
    e->form = 0;                                                       // 0x021c3bcc
    if (pd == BW_SHELLOS || pd == BW_GASTRODON || pd == BW_BURMY || pd == BW_WORMADAM || pd == BW_BASCULIN)
        e->form = Form(p);                                             // 0x021c3bd4 / 0x021c3c04 / 0x021c3c30
}

static u16 EggSpeciesId(struct BwEgg *e)
{
    return GetFormSpeciesId(NationalPokedexNumToSpecies(e->dex), e->form);
}

// 0x021c3c78 / 0x021c3c88: a random nature; an Everstone (either parent's) passes one half the time,
// with both holding one either parent's
static void EggNature(struct BwEgg *e)
{
    bool32 s0 = GetBoxMonData(e->parent[0], MON_DATA_HELD_ITEM) == ITEM_EVERSTONE;
    bool32 s1 = GetBoxMonData(e->parent[1], MON_DATA_HELD_ITEM) == ITEM_EVERSTONE;
    e->nature = BwRandom(NUM_NATURES);
    if ((s0 || s1) && BwRandom(2) == 0)
        return;
    if (s0 && s1)
        e->nature = GetBoxMonData(e->parent[BwRandom(2) == 0 ? 0 : 1], MON_DATA_HIDDEN_NATURE);
    else if (s0)
        e->nature = GetBoxMonData(e->parent[0], MON_DATA_HIDDEN_NATURE);
    else if (s1)
        e->nature = GetBoxMonData(e->parent[1], MON_DATA_HIDDEN_NATURE);
}

// 0x021c3d1c / 0x021c3da8: the ability slot from the female's (0x021c452c finds which of her
// species' three abilities she has): first 80% first / 20% second; second 20% / 80%; hidden 20% first,
// 20% second, 60% hidden. With Ditto in the pair, first or second half each.
static void EggAbility(struct BwEgg *e)
{
    struct BoxPokemon *f = e->parent[1];
    u16 fs = GetBoxMonData(f, MON_DATA_SPECIES);
    u16 ability = GetAbilityBySpecies(fs, GetBoxMonData(f, MON_DATA_ABILITY_NUM));
    u32 slot, r;
    for (slot = 0; slot < NUM_ABILITY_SLOTS; slot++)
        if (gSpeciesInfo[fs].abilities[slot] == ability)
            break;
    if (slot == NUM_ABILITY_SLOTS)
        slot = 0;
    r = BwRandom(100);
    if (slot == 1)
        e->abilityNum = r < 20 ? 0 : 1;
    else if (slot == 2)
        e->abilityNum = r < 20 ? 0 : r < 40 ? 1 : 2;
    else
        e->abilityNum = r < 80 ? 0 : 1;
    if (Dex(e->parent[0]) == BW_DITTO || Dex(e->parent[1]) == BW_DITTO)
        e->abilityNum = BwRandom(2) == 0 ? 0 : 1;
    // 0x021c3de4: slots 0/1 take the Egg species' ability there (the first if it has none); our
    // engine keeps the slot (GetAbilityBySpecies does the same fallback)
}

// 0x021c3e64 / 0x021c3f60: a Power item passes its stat (with both parents holding one, either's);
// then random stats from random parents until three are passed
static void EggIvs(struct BwEgg *e)
{
    s32 a = -1, b = -1, i;
    for (i = 0; i < NUM_STATS; i++)
    {
        if (GetBoxMonData(e->parent[0], MON_DATA_HELD_ITEM) == sPowerItems[i] && a < 0)
            a = i;
        if (GetBoxMonData(e->parent[1], MON_DATA_HELD_ITEM) == sPowerItems[i] && b < 0)
            b = i;
    }
    if (a >= 0 && b >= 0)
    {
        if (BwRandom(2) == 0)
            e->ivFrom[a] = 1;
        else
            e->ivFrom[b] = 2;
        e->ivCount++;
    }
    else if (a >= 0)
    {
        e->ivFrom[a] = 1;
        e->ivCount++;
    }
    else if (b >= 0)
    {
        e->ivFrom[b] = 2;
        e->ivCount++;
    }
    while (e->ivCount < 3)
    {
        u32 stat = BwRandom(NUM_STATS), parent = BwRandom(2);
        if (e->ivFrom[stat] == 0)
        {
            e->ivFrom[stat] = parent + 1;
            e->ivCount++;
        }
    }
}

// Black's shiny test (0x02017ed8): the trainer id's halves and the personality's, xored, below 8
static bool32 BwShiny(u32 otId, u32 pid)
{
    return ((otId >> 16) ^ (otId & 0xFFFF) ^ (pid >> 16) ^ (pid & 0xFFFF)) < 8;
}

static u32 PlayerOtId(void)
{
    const u8 *t = gSaveBlock2Ptr->playerTrainerId;
    return t[0] | (t[1] << 8) | (t[2] << 16) | ((u32)t[3] << 24);
}

// 0x021c4024 / 0x021c4030: a random personality; parents of different languages get up to five
// more tries at a shiny one (the Masuda method)
static void EggPersonality(struct BwEgg *e)
{
    u32 otId = PlayerOtId(), i;
    e->personality = BwRandom(0xFFFFFFFF);
    if (GetBoxMonData(e->parent[0], MON_DATA_LANGUAGE) == GetBoxMonData(e->parent[1], MON_DATA_LANGUAGE)
     || BwShiny(otId, e->personality))
        return;
    for (i = 0; i < 5; i++)
    {
        e->personality = BwRandom(0xFFFFFFFF);
        if (BwShiny(otId, e->personality))
            break;
    }
}

// 0x021c447c: the Egg species learns that TM (Black's personal TM bits)
static bool32 LearnsTm(u16 dex, u32 tm)
{
    u32 bit = tm < 92 ? tm : tm < 98 ? tm + 3 : tm - 6;   // table index -> bit (0x0202130c)
    return dex < BW_SPECIES_MAX && (sBwTmBits[dex][bit / 32] >> (bit % 32)) & 1;
}

static void EggMoves(struct BwEgg *e)
{
    const struct LevelUpMove *lv = GetSpeciesLevelUpLearnset(EggSpeciesId(e));
    u32 i, j;
    for (i = 0; lv[i].move != LEVEL_UP_MOVE_END && lv[i].level <= 1; i++)   // 0x021c4084: its level-1 moves
        PushMove(e, lv[i].move);
    if (e->dex < BW_SPECIES_MAX)                                            // 0x021c40f8: the male's Egg moves
        for (i = 0; i < MAX_MON_MOVES; i++)
            for (j = sBwEggMoveStart[e->dex]; j < sBwEggMoveStart[e->dex + 1]; j++)
                if (GetBoxMonData(e->parent[0], MON_DATA_MOVE1 + i) == sBwEggMoves[j])
                {
                    PushMove(e, sBwEggMoves[j]);
                    break;
                }
    for (i = 0; lv[i].move != LEVEL_UP_MOVE_END; i++)                       // 0x021c4160: moves both know
        if (KnowsMove(e->parent[0], lv[i].move) && KnowsMove(e->parent[1], lv[i].move))
            PushMove(e, lv[i].move);
    for (i = 0; i < MAX_MON_MOVES; i++)                                     // 0x021c4238: the male's TM moves
    {
        u16 m = GetBoxMonData(e->parent[0], MON_DATA_MOVE1 + i);
        for (j = 0; m && j < ARRAY_COUNT(sBwTmMoves); j++)    // items 328-626: TM01-92, HM01-06, TM93-95 = the table's order
        {
            if (sBwTmMoves[j] == m && LearnsTm(e->dex, j))
            {
                PushMove(e, m);
                break;
            }
        }
    }
    if (e->dex == BW_PICHU && (GetBoxMonData(e->parent[0], MON_DATA_HELD_ITEM) == ITEM_LIGHT_BALL
                            || GetBoxMonData(e->parent[1], MON_DATA_HELD_ITEM) == ITEM_LIGHT_BALL))
        PushMove(e, MOVE_VOLT_TACKLE);                                      // 0x021c42bc
}

static const u8 sEggName[] = _("タマゴ");   // our engine's Egg nickname (Black: message 0x28A)

static void MakeEgg(struct Pokemon *egg)
{
    struct BwEgg e = {0};
    u16 species, v;
    u32 i;
    u8 b;
    struct BoxPokemon *t;
    e.parent[0] = &DC->mons[0].mon;
    e.parent[1] = &DC->mons[1].mon;
    if (BwGenderOf(e.parent[0]) == 1)        // 0x021c3a00: the female second, the male first
        SWAP(e.parent[0], e.parent[1], t);
    if (BwGenderOf(e.parent[1]) == 0)
        SWAP(e.parent[0], e.parent[1], t);
    if (Dex(e.parent[0]) == BW_DITTO && BwGenderOf(e.parent[1]) == 2)   // 0x021c3a44: Ditto with a genderless one
        SWAP(e.parent[0], e.parent[1], t);
    EggSpecies(&e);
    EggNature(&e);
    EggAbility(&e);
    EggIvs(&e);
    EggPersonality(&e);
    EggMoves(&e);
    species = EggSpeciesId(&e);
    // 0x021c4340: level 1, the player's trainer id, random IVs, then everything above
    CreateMonWithIVs(egg, species, 1, e.personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    b = BwShiny(PlayerOtId(), e.personality);
    SetMonData(egg, MON_DATA_IS_SHINY, &b);          // Black's shiny rule, whatever our odds
    SetMonData(egg, MON_DATA_HIDDEN_NATURE, &e.nature);
    SetMonData(egg, MON_DATA_ABILITY_NUM, &e.abilityNum);
    v = gSpeciesInfo[species].eggCycles;             // personal param 21 -> param 9
    SetMonData(egg, MON_DATA_FRIENDSHIP, &v);
    for (i = 0; i < NUM_STATS; i++)
    {
        if (e.ivFrom[i])
        {
            v = GetBoxMonData(e.parent[e.ivFrom[i] - 1], sIvData[i]);
            SetMonData(egg, sIvData[i], &v);
        }
    }
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (e.moves[i])
        {
            SetMonMoveSlot(egg, e.moves[i], i);
        }
        else
        {
            v = 0;
            SetMonData(egg, MON_DATA_MOVE1 + i, &v);
            SetMonData(egg, MON_DATA_PP1 + i, &v);
        }
    }
    SetMonData(egg, MON_DATA_NICKNAME, sEggName);    // our engine's Egg conventions (daycare.c's SetInitialEggData)
    b = LANGUAGE_JAPANESE;
    SetMonData(egg, MON_DATA_LANGUAGE, &b);
    b = 0;
    SetMonData(egg, MON_DATA_MET_LEVEL, &b);
    b = TRUE;
    SetMonData(egg, MON_DATA_IS_EGG, &b);
    CalculateMonStats(egg);                          // 0x020185c4, then 0x0201b9f0 (full HP and PP)
    HealPokemon(egg);
}

void BwDaycare_GiveEgg(void)
{
    struct Pokemon egg;
    if (!BwDaycare_EggWaiting())                     // 0x021c32f4
        return;
    // 0x0216556c: a record kept for feature 37 (not traced; ours keeps none)
    VarSet(BW_VAR_DAYCARE_MAN, 0);                   // 0x021c33e0
    MakeEgg(&egg);                                   // 0x021c3898 (Black's Egg location 60002, the Day-Care Couple)
    if (gPlayerPartyCount < PARTY_SIZE)              // 0x0201a98c
    {
        gPlayerParty[gPlayerPartyCount] = egg;
        CalculatePlayerPartyCount();
    }
    FlagClear(FLAG_PENDING_DAYCARE_EGG);             // 0x0200bc20
    BwSeasonForms();                                 // 0x0216aae4
}

void BwDaycare_RejectEgg(void)
{
    if (!BwDaycare_EggWaiting())                     // 0x021c335c
        return;
    FlagClear(FLAG_PENDING_DAYCARE_EGG);
    VarSet(BW_VAR_DAYCARE_MAN, 0);
}

// 0x0216aae4 (season = Black's game data +0x1C4: spring 0 .. winter 3, as 0xD2 reads it)
void BwSeasonForms(void)
{
    u8 season = (GetMonth() - MONTH_JAN) % 4;
    u32 i;
    for (i = 0; i < gPlayerPartyCount; i++)
    {
        u16 sp = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        u16 dex = SpeciesToNationalPokedexNum(sp);
        if ((dex == BW_DEERLING || dex == BW_SAWSBUCK) && GetFormIdFromFormSpeciesId(sp) != season)
        {
            sp = GetFormSpeciesId(sp, season);
            SetMonData(&gPlayerParty[i], MON_DATA_SPECIES, &sp);
            CalculateMonStats(&gPlayerParty[i]);
        }
    }
}

// --- steps

// The Day Care object's step counter (+12): kept while the game runs, not saved
static u16 sBwEggCheckCounter;

void BwDaycare_OnStep(void)
{
    u32 i, before;
    for (i = 0; i < DAYCARE_MON_COUNT; i++)              // 0x0200bd48: a step each, saturating
        if (Occupied(i) && DC->mons[i].steps != 0xFFFFFFFF)
            DC->mons[i].steps++;
    before = sBwEggCheckCounter;                         // 0x021c385c: +16 a step; past 255 (every 17th step)
    sBwEggCheckCounter += 16;                            // the Egg is tried: random(1600) < compatibility
    if (before <= 255)
        return;
    sBwEggCheckCounter = 0;
    if (BwDaycare_Count() < 2 || BwRandom(1600) >= BwDaycare_Compatibility())
        return;
    FlagSet(FLAG_PENDING_DAYCARE_EGG);                   // 0x0200bc10
    if (gPlayerPartyCount < PARTY_SIZE)                  // 0x021c33a4: the Day-Care Man comes out
        VarSet(BW_VAR_DAYCARE_MAN, 1);
}

bool8 BwDaycare_EggCycleStep(void)
{
    u32 i, dec = 1;
    gPokemonStoragePtr->unova.eggStepAcc += 256;         // 0x0218aad0: 256 a step (0x02010ff4, no Pass Power)
    if (gPokemonStoragePtr->unova.eggStepAcc > 0x10000)  // an egg cycle every 257 steps
    {
        gPokemonStoragePtr->unova.eggStepAcc = 0;
        for (i = 0; i < gPlayerPartyCount; i++)           // 0x0218aa2c: Flame Body / Magma Armor on a non-Egg
        {
            u16 ab = GetMonAbility(&gPlayerParty[i]);
            if (!GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && (ab == ABILITY_FLAME_BODY || ab == ABILITY_MAGMA_ARMOR))
            {
                dec = 2;
                break;
            }
        }
        for (i = 0; i < gPlayerPartyCount; i++)           // 0x0218aa74
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            {
                u32 c = GetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP);
                c = c >= dec ? c - dec : 0;
                SetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP, &c);
            }
        }
    }
    for (i = 0; i < gPlayerPartyCount; i++)               // 0x0218ab0c: an Egg at 0 hatches
        if (GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && GetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP) == 0)
            return TRUE;
    return FALSE;
}

#ifdef PLATFORM_WEB
// The test harness (["call", "Web_DebugBwDaycare", n]): 1 three Patrat (male, female, male), money and flag 153,
// 2 log the Day Care and the party, 3 6000 Day Care steps, 4 the party's Eggs one cycle from hatching
#include "money.h"
#include "script_pokemon_util.h"
extern void emscripten_log(int flags, const char *format, ...);
__attribute__((used)) void Web_DebugBwDaycare(int what)
{
    u32 i, k;
    switch (what)
    {
    case 1:
        for (k = 0; k < 3; k++)   // a third, as global 2200 keeps two Pokémon able to battle with you
        {
            u8 g = k == 1 ? MON_FEMALE : MON_MALE;
            struct Pokemon *mon = &gPlayerParty[gPlayerPartyCount < PARTY_SIZE ? gPlayerPartyCount : PARTY_SIZE - 1];
            u32 pid;
            do
                pid = Random32();
            while (GetGenderFromSpeciesAndPersonality(SPECIES_PATRAT, pid) != g);
            CreateMonWithIVs(mon, SPECIES_PATRAT, 10, pid, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
            GiveMonInitialMoveset(mon);
            if (k == 0)
            {
                u16 it = ITEM_POWER_WEIGHT;   // the male passes his HP IV (0x021c3e64)
                SetMonData(mon, MON_DATA_HELD_ITEM, &it);
            }
            CalculatePlayerPartyCount();
        }
        AddMoney(&gSaveBlock1Ptr->money, 10000);
        FlagSet(FLAG_UNOVA_START + 153);   // global 2200: Black's flag 153 (zone 62's story) lets the Day Care take two
        break;
    case 2:
        emscripten_log(1, "[dc] count %d compat %d egg %d var4139 %d acc %u", BwDaycare_Count(), BwDaycare_Compatibility(),
            BwDaycare_EggWaiting(), VarGet(BW_VAR_DAYCARE_MAN), gPokemonStoragePtr->unova.eggStepAcc);
        for (i = 0; i < DAYCARE_MON_COUNT; i++)
            emscripten_log(1, "[dc] slot %d dex %d lv %d steps %u newlv %d gain %d cost %d", i, Dex(&DC->mons[i].mon),
                GetLevelFromBoxMonExp(&DC->mons[i].mon), DC->mons[i].steps, BwDaycare_NewLevel(i), (s16)BwDaycare_LevelGain(i), BwDaycare_Cost(i));
        for (i = 0; i < gPlayerPartyCount; i++)
        {
            struct Pokemon *m = &gPlayerParty[i];
            emscripten_log(1, "[dc] party %d sp %d egg %d lv %d fr %d g %d nat %d abil %d pid %08x iv %d/%d/%d/%d/%d/%d mv %d %d %d %d",
                i, GetMonData(m, MON_DATA_SPECIES), GetMonData(m, MON_DATA_IS_EGG), GetMonData(m, MON_DATA_LEVEL),
                GetMonData(m, MON_DATA_FRIENDSHIP), GetMonGender(m), GetMonData(m, MON_DATA_HIDDEN_NATURE), GetMonData(m, MON_DATA_ABILITY_NUM),
                GetMonData(m, MON_DATA_PERSONALITY), GetMonData(m, MON_DATA_HP_IV), GetMonData(m, MON_DATA_ATK_IV), GetMonData(m, MON_DATA_DEF_IV),
                GetMonData(m, MON_DATA_SPATK_IV), GetMonData(m, MON_DATA_SPDEF_IV), GetMonData(m, MON_DATA_SPEED_IV),
                GetMonData(m, MON_DATA_MOVE1), GetMonData(m, MON_DATA_MOVE2), GetMonData(m, MON_DATA_MOVE3), GetMonData(m, MON_DATA_MOVE4));
        }
        break;
    case 3:
        for (i = 0; i < 6000; i++)
            BwDaycare_OnStep();
        break;
    case 4:
        for (i = 0; i < gPlayerPartyCount; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            {
                k = 1;
                SetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP, &k);
            }
        }
        gPokemonStoragePtr->unova.eggStepAcc = 0x10000;
        break;
    case 6:   // what the Day-Care Man's DayCareBreed (0xEC) does
        BwDaycare_GiveEgg();
        break;
    case 5:   // a Cottonee and a Petilil (what Nacrene's trades 0 and 1 ask for)
        ScriptGiveMon(SPECIES_COTTONEE, 12, ITEM_NONE);
        ScriptGiveMon(SPECIES_PETILIL, 12, ITEM_NONE);
        break;
    }
}
#endif
