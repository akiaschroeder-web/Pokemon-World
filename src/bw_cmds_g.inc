// Black 2's side features, part g (see bw_cmds_parts.inc): the Pokémon World Tournament (PWT, zones 191-193).
// Black 2 runs its tournaments with the lobby's own commands (zone 192's area set 6, overlays 55/56: a
// tournament work it builds, brackets, its bracket and stadium apps). Ours keeps its people, their teams,
// lines and rules (src/data/b2_pwt.h, bw/b2_pwt.py) and runs them from our own desk scripts
// (data/scripts/unova_time_skip.inc PW_Unova2_EventScript_PwtLeft / Right, which talking to its two
// receptionists runs instead of their scripts 10655 / 10657: bw_script.c Script_BwScript), with the Battle
// Subway's battle setup (bw_cmds_b.inc: the opponent built in sBwSubwayFoe, a copy of the chosen members as
// the party, no EXP, money or bag). The bracket is drawn, not played out: the player meets three opponents.
// Rules from Bulbapedia's "Pokémon World Tournament" and "Driftveil Tournament" pages:
//  - Driftveil (left desk): level 25 for everyone. The first visit (Black 2's var 0x4135 = 1: the PWT's
//    outside scene reserves the lobby's arrival scene, script 8, whose people the lobby's on-load script 9
//    places while it's 1) is Hugh, Cheren and Colress, and only that time the player's levels stay. After
//    it the lobby's script 12 (Clay, Roxie) sets the var to 2.
//    Later: one of its own people (X to Destiny) in round 1, two of Cheren, Roxie, Burgh, Elesa and Clay
//    in round 2 and the final.
//  - Leaders tournaments (right desk, after Black 2's Hall of Fame, flag 0x960): Unova (the Unova Gym
//    Leaders with Cilan, Chili, Cress, Lenora and Brycen), then Kanto, Johto, Hoenn and Sinnoh after
//    Unova's is won, World after all five, Champions after World is won 10 times. Level 50.
//  - In Singles the opponent uses its team's first two and one of the other four; in Doubles its first four.
//    Gym Leaders' IVs are 20, the Champions' 25, Red's 30.
//  - BP: Driftveil, Unova 1; Kanto, Johto, Hoenn, Sinnoh 2; World and Champions 1-9 (Singles) / 1-12
//    (Doubles). A loss gives a Shard.
// unverified: the first visit's order (ours: Hugh, Cheren, then Colress in the final); the Driftveil people's
// IVs (ours 20); World / Champions' BP within its range (ours one more per win of it before); Black 2's own
// level rule beyond "set to" (ours sets every member to the level, up or down, like the Battle Subway);
// that the first visit must be won to go on (ours: a loss can be retried). Not here yet: Rental, Mix, Type
// Expert, Rental Master, Mix Master and Download tournaments; Triple and Rotation battles (the expansion
// engine has no such battles); the PWT's music. The stadium (zone 193), its screen and effects and the bracket screen are
// the World Championships' for now (src/pw_worlds.c, src/pw_worlds_screen.c, bw_cmds_b.inc B2Stadium*).

#ifdef BW_CMDS_HELPERS
#include "data/b2_pwt.h"

enum
{
    B2PWT_DRIFTVEIL,
    B2PWT_UNOVA,
    B2PWT_KANTO,
    B2PWT_JOHTO,
    B2PWT_HOENN,
    B2PWT_SINNOH,
    B2PWT_WORLD,
    B2PWT_CHAMPIONS,
    B2PWT_COUNT
};

#define B2PWT_STORY_VAR 0x4135     // Black 2's: 1 the first tournament ahead, 2 after it (3 once outside again)
#define B2PWT_UNLOCK_FLAG 0x960    // Black 2's Hall of Fame (script 10657 checks it before the right desk's list)
#define B2PWT_HUGH 55
#define B2PWT_RED 125
#define B2PWT_PWT (gUnova2Save.pwt)

static const u8 sB2PwtUnova[] = {0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13};
static const u8 sB2PwtKanto[] = {20, 21, 22, 23, 24, 25, 26};
static const u8 sB2PwtJohto[] = {27, 28, 29, 30, 31, 32, 33, 34, 35};
static const u8 sB2PwtHoenn[] = {36, 37, 38, 39, 40, 41, 42, 43, 44};
static const u8 sB2PwtSinnoh[] = {45, 46, 47, 48, 49, 50, 51, 52};
static const u8 sB2PwtChampions[] = {14, 15, 16, 17, 18, 19, B2PWT_RED};
static const u8 sB2PwtDriftLeaders[] = {0, 1, 2, 3, 4};
static const u8 sB2PwtDriftPeople[] = {68, 69, 70, 71, 72, 73, 74, 75, 76, 77};

static const u8 sB2PwtBpSingles[B2PWT_COUNT] = {1, 1, 2, 2, 2, 2, 9, 9};    // World / Champions: the most
static const u8 sB2PwtBpDoubles[B2PWT_COUNT] = {1, 1, 2, 2, 2, 2, 12, 12};

static EWRAM_DATA struct
{
    u8 tour, doubles, round, first;
    u8 opp[3];
    u8 slot[4];
    bool8 battling, won;
} sB2Pwt = {0};

static bool32 B2PwtFirstVisit(void)
{
    return BwVarGet(B2PWT_STORY_VAR) == 1;
}

static bool32 B2PwtUnlocked(u32 t)
{
    u32 i;
    if (t == B2PWT_DRIFTVEIL)
        return TRUE;
    if (B2PwtFirstVisit() || !BwFlagGet(B2PWT_UNLOCK_FLAG))
        return FALSE;
    switch (t)
    {
    case B2PWT_UNOVA:
        return TRUE;
    case B2PWT_KANTO: case B2PWT_JOHTO: case B2PWT_HOENN: case B2PWT_SINNOH:
        return B2PWT_PWT.wins[B2PWT_UNOVA] > 0;
    case B2PWT_WORLD:
        for (i = B2PWT_UNOVA; i <= B2PWT_SINNOH; i++)
            if (!B2PWT_PWT.wins[i])
                return FALSE;
        return TRUE;
    case B2PWT_CHAMPIONS:
        return B2PWT_PWT.wins[B2PWT_WORLD] >= 10;
    }
    return FALSE;
}

// three different people of a roster (the World tournament: all five regions' Leaders)
static void B2PwtDraw(const u8 *a, u32 na, const u8 *b, u32 nb, u32 from, u32 to)
{
    u32 i, j, tries = 0;
    for (i = from; i < to; i++)
    {
        u8 p;
        bool32 again;
        do
        {
            u32 r = Random() % (na + nb);
            p = r < na ? a[r] : b[r - na];
            again = FALSE;
            for (j = 0; j < i; j++)
                if (sB2Pwt.opp[j] == p)
                    again = TRUE;
        } while (again && tries++ < 200);
        sB2Pwt.opp[i] = p;
    }
}

static void B2PwtDrawBracket(void)
{
    static const u8 *const sRosters[] = {NULL, sB2PwtUnova, sB2PwtKanto, sB2PwtJohto, sB2PwtHoenn, sB2PwtSinnoh};
    static const u8 sCounts[] = {0, ARRAY_COUNT(sB2PwtUnova), ARRAY_COUNT(sB2PwtKanto), ARRAY_COUNT(sB2PwtJohto),
                                 ARRAY_COUNT(sB2PwtHoenn), ARRAY_COUNT(sB2PwtSinnoh)};
    u32 t = sB2Pwt.tour;
    if (t == B2PWT_DRIFTVEIL && sB2Pwt.first)
    {
        sB2Pwt.opp[0] = B2PWT_HUGH;
        sB2Pwt.opp[1] = 56;   // the first visit's Cheren
        sB2Pwt.opp[2] = 57;   // Colress
    }
    else if (t == B2PWT_DRIFTVEIL)
    {
        B2PwtDraw(sB2PwtDriftPeople, ARRAY_COUNT(sB2PwtDriftPeople), NULL, 0, 0, 1);
        B2PwtDraw(sB2PwtDriftLeaders, ARRAY_COUNT(sB2PwtDriftLeaders), NULL, 0, 1, 3);
    }
    else if (t == B2PWT_CHAMPIONS)
    {
        B2PwtDraw(sB2PwtChampions, ARRAY_COUNT(sB2PwtChampions), NULL, 0, 0, 3);
    }
    else if (t == B2PWT_WORLD)
    {
        // the rosters one after another as one list
        u8 all[64];
        u32 n = 0, r, i;
        for (r = 1; r < ARRAY_COUNT(sRosters); r++)
            for (i = 0; i < sCounts[r]; i++)
                all[n++] = sRosters[r][i];
        B2PwtDraw(all, n, NULL, 0, 0, 3);
    }
    else
    {
        B2PwtDraw(sRosters[t], sCounts[t], NULL, 0, 0, 3);
    }
}

static u32 B2PwtLevel(void)
{
    return sB2Pwt.tour == B2PWT_DRIFTVEIL ? 25 : 50;
}

// Hugh's first-visit team (b2_pwt.h has only a placeholder for him): his partner beats the player's (ours:
// the player's lead Pokémon's type), then the Striaton monkey that beats it, and Tranquill. Level-up moves.
static const u16 sB2PwtHughTeams[3][3] = {
    {SPECIES_PIGNITE, SPECIES_SIMIPOUR, SPECIES_TRANQUILL},    // against Snivy
    {SPECIES_DEWOTT, SPECIES_SIMISAGE, SPECIES_TRANQUILL},     // against Tepig
    {SPECIES_SERVINE, SPECIES_SIMISEAR, SPECIES_TRANQUILL},    // against Oshawott
};

static u32 B2PwtHughTeam(void)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        u32 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        if (species && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
        {
            u32 type1 = gSpeciesInfo[species].types[0], type2 = gSpeciesInfo[species].types[1];
            if (type1 == TYPE_FIRE || type2 == TYPE_FIRE)
                return 1;
            if (type1 == TYPE_WATER || type2 == TYPE_WATER)
                return 2;
            return 0;
        }
    }
    return 0;
}

// sBwSubwayFoe[0] as PWT person p: its team's sets at the tournament's level (see the rules above)
static void B2PwtBuildFoe(u32 p)
{
    const struct B2PwtPerson *who = &sB2PwtPeople[p < B2_PWT_PEOPLE ? p : 0];
    struct Trainer *foe = &sBwSubwayFoe[0];
    struct TrainerMon *mons = sBwSubwayFoeMons[0];
    bool32 drift = sB2Pwt.tour == B2PWT_DRIFTVEIL;
    u32 first = drift ? who->dFirst : who->lFirst, count = drift ? who->dCount : who->lCount;
    u32 want = sB2Pwt.doubles ? 4 : 3, iv = p == B2PWT_RED ? 30 : sB2Pwt.tour == B2PWT_CHAMPIONS ? 25 : 20;
    u8 pick[4];
    u32 n = 0, i, j;
    memset(foe, 0, sizeof(*foe));
    memset(mons, 0, sizeof(sBwSubwayFoeMons[0]));
    if (p == B2PWT_HUGH)
    {
        u32 team = B2PwtHughTeam();
        for (n = 0; n < 3; n++)
        {
            mons[n].species = sB2PwtHughTeams[team][n];
            mons[n].lvl = B2PwtLevel();
            mons[n].iv = TRAINER_PARTY_IVS(iv, iv, iv, iv, iv, iv);
            mons[n].gender = TRAINER_MON_RANDOM_GENDER;
            mons[n].ball = POKEBALL_COUNT;
        }
    }
    else
    {
        // Singles: the first two and one of the others; Doubles: the first four
        if (count <= want || sB2Pwt.doubles)
        {
            for (i = 0; i < count && n < want; i++)
                pick[n++] = i;
        }
        else
        {
            pick[n++] = 0;
            pick[n++] = 1;
            pick[n++] = 2 + Random() % (count - 2);
        }
        for (i = 0; i < n; i++)
        {
            const struct B2PwtSet *set = &sB2PwtSets[first + pick[i]];
            struct TrainerMon *mon = &mons[i];
            u32 flags = 0, ev;
            static const u8 sBit[6] = {0, 1, 2, 4, 5, 3};   // Black 2's HP Atk Def Spe SpA SpD -> ours
            mon->species = set->species;
            mon->heldItem = set->item;
            mon->lvl = B2PwtLevel();
            mon->iv = TRAINER_PARTY_IVS(iv, iv, iv, iv, iv, iv);
            mon->nature = set->nature;
            mon->gender = TRAINER_MON_RANDOM_GENDER;
            mon->ball = POKEBALL_COUNT;
            mon->friendship = 255;
            for (j = 0; j < MAX_MON_MOVES; j++)
            {
                mon->moves[j] = set->moves[j];
                if (set->moves[j] == MOVE_FRUSTRATION)
                    mon->friendship = 0;
            }
            for (j = 0; j < 6; j++)
                if (set->evs & (1 << j))
                    flags++;
            ev = flags ? min(510 / flags, 255) : 0;
            for (j = 0; j < 6; j++)
                sBwSubwayFoeEvs[0][i][j] = (set->evs & (1 << sBit[j])) ? ev : 0;
            mon->ev = sBwSubwayFoeEvs[0][i];
        }
        if (!n)
        {
            mons[0].species = SPECIES_PATRAT;
            mons[0].lvl = B2PwtLevel();
            mons[0].gender = TRAINER_MON_RANDOM_GENDER;
            mons[0].ball = POKEBALL_COUNT;
            n = 1;
        }
    }
    foe->party = mons;
    foe->partySize = n;
    foe->trainerClass = TRAINER_CLASS_PKMN_TRAINER_1;   // Black 2's PWT calls everyone a Pokémon Trainer
    foe->trainerPic = who->pic;
    foe->battleType = sB2Pwt.doubles ? TRAINER_BATTLE_TYPE_DOUBLES : TRAINER_BATTLE_TYPE_SINGLES;
    foe->aiFlags = AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_TRY_TO_FAINT | AI_FLAG_CHECK_VIABILITY;
    foe->encounterMusic = who->female ? TRAINER_ENCOUNTER_MUSIC_FEMALE : TRAINER_ENCOUNTER_MUSIC_MALE;
    StringCopyN(foe->trainerName, who->name ? who->name : gText_EmptyString2, TRAINER_NAME_LENGTH);
    foe->trainerName[TRAINER_NAME_LENGTH] = EOS;
}

// the chosen members as the party for the battle (the real party comes back after it): the Driftveil
// Tournament's first visit as they are, else at the tournament's level
static void B2PwtBattleParty(void)
{
    struct Pokemon *copy = Alloc(sizeof(struct Pokemon) * 4);
    u32 i, n = 0, want = sB2Pwt.doubles ? 4 : 3;
    if (!copy)
        return;
    SavePlayerParty();
    for (i = 0; i < want; i++)
    {
        u8 slot = sB2Pwt.slot[i];
        if (slot < PARTY_SIZE && GetMonData(&gPlayerParty[slot], MON_DATA_SPECIES)
         && !GetMonData(&gPlayerParty[slot], MON_DATA_IS_EGG))
            copy[n++] = gPlayerParty[slot];
    }
    for (i = 0; i < PARTY_SIZE && !n; i++)
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            copy[n++] = gPlayerParty[i];
    ZeroPlayerPartyMons();
    for (i = 0; i < n; i++)
    {
        gPlayerParty[i] = copy[i];
        if (!sB2Pwt.first)
        {
            u32 level = B2PwtLevel();
            u32 exp = gExperienceTables[gSpeciesInfo[GetMonData(&copy[i], MON_DATA_SPECIES)].growthRate][level];
            SetMonData(&gPlayerParty[i], MON_DATA_EXP, &exp);
            SetMonData(&gPlayerParty[i], MON_DATA_LEVEL, &level);
            CalculateMonStats(&gPlayerParty[i]);
        }
    }
    Free(copy);
    CalculatePlayerPartyCount();
    HealPlayerParty();
}

// the person's line k (b2_pwt.h: 0-2 before rounds 1, 2 and the final, 3 lost, 4 won, 5-6 after, 7 the
// announcer's) in gStringVar4; FALSE when Black 2 has none
static bool32 B2PwtLine(u32 p, u32 k)
{
    const u8 *s = p < B2_PWT_PEOPLE && k < 8 ? sB2PwtPeople[p].lines[k] : NULL;
    if (!s || *s == EOS)
        return FALSE;
    StringExpandPlaceholders(gStringVar4, s);
    return TRUE;
}

// the same for the World Championships (src/pw_worlds.c); NULL when there is none
const u8 *B2Pwt_PersonLine(u32 person, u32 k)
{
    const u8 *s = person < B2_PWT_PEOPLE && k < 8 ? sB2PwtPeople[person].lines[k] : NULL;
    return s && *s != EOS ? s : NULL;
}

#ifdef PLATFORM_WEB
// testing (tools/web): Web_DebugPwtAuto(1) - the party choice takes the first members without its screen
static EWRAM_DATA bool8 sB2PwtAutoPick = FALSE;
void BwScript_DebugPwtAuto(int on)
{
    sB2PwtAutoPick = on;
}

static void Task_B2PwtAutoResume(u8 taskId)
{
    DestroyTask(taskId);
    ScriptContext_Enable();
}
#endif

// ---- the desk scripts' natives (data/scripts/unova_time_skip.inc)

// VAR_0x8004 tournament -> VAR_RESULT: open to the player
void B2Pwt_Unlocked(struct ScriptContext *ctx)
{
    gSpecialVar_Result = B2PwtUnlocked(gSpecialVar_0x8004);
}

// VAR_RESULT: the Driftveil Tournament's first visit is due (the lobby's arrival scene done)
void B2Pwt_FirstVisit(struct ScriptContext *ctx)
{
    gSpecialVar_Result = B2PwtFirstVisit();
}

// VAR_0x8004 tournament, VAR_0x8005 1 for Doubles: a tournament starts; the party choice (Emerald's
// frontier choice: 3 members, 4 in Doubles, no species or item twice). The script waits (waitstate)
void B2Pwt_Choose(struct ScriptContext *ctx)
{
    memset(&sB2Pwt, 0, sizeof(sB2Pwt));
    sB2Pwt.tour = gSpecialVar_0x8004 < B2PWT_COUNT ? gSpecialVar_0x8004 : B2PWT_DRIFTVEIL;
    sB2Pwt.doubles = sB2Pwt.tour == B2PWT_DRIFTVEIL && B2PwtFirstVisit() ? FALSE : gSpecialVar_0x8005 != 0;
    sB2Pwt.first = sB2Pwt.tour == B2PWT_DRIFTVEIL && B2PwtFirstVisit();
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    gSpecialVar_0x8004 = FRONTIER_LVL_OPEN;
    gSpecialVar_0x8005 = sB2Pwt.doubles ? 4 : 3;
#ifdef PLATFORM_WEB
    if (sB2PwtAutoPick)
    {
        u32 i;
        memset(gSelectedOrderFromParty, 0, sizeof(gSelectedOrderFromParty));
        for (i = 0; i < gSpecialVar_0x8005; i++)
            gSelectedOrderFromParty[i] = i + 1;
        CreateTask(Task_B2PwtAutoResume, 80);
        return;
    }
#endif
    ChoosePartyForBattleFrontier();
}

// after the choice: VAR_RESULT 0 when it was left; else the bracket is drawn
void B2Pwt_Begin(struct ScriptContext *ctx)
{
    u32 i;
    gSpecialVar_Result = gSelectedOrderFromParty[0] != 0;
    if (!gSpecialVar_Result)
        return;
    for (i = 0; i < ARRAY_COUNT(sB2Pwt.slot); i++)
        sB2Pwt.slot[i] = (i < MAX_FRONTIER_PARTY_SIZE && gSelectedOrderFromParty[i]) ? gSelectedOrderFromParty[i] - 1 : 0xFF;
    sB2Pwt.round = 0;
    B2PwtDrawBracket();
}

// this round: gStringVar1 the opponent's name; VAR_RESULT the round (0-2)
void B2Pwt_Round(struct ScriptContext *ctx)
{
    u32 p = sB2Pwt.opp[sB2Pwt.round < 3 ? sB2Pwt.round : 2];
    StringCopy(gStringVar1, sB2PwtPeople[p].name ? sB2PwtPeople[p].name : gText_EmptyString2);
    gSpecialVar_Result = sB2Pwt.round;
}

// VAR_0x8004: 0 the announcer's introduction, 1 the opponent's line before this round. VAR_RESULT: a line
// is in gStringVar4
void B2Pwt_Line(struct ScriptContext *ctx)
{
    u32 p = sB2Pwt.opp[sB2Pwt.round < 3 ? sB2Pwt.round : 2], k;
    if (gSpecialVar_0x8004 == 0)
    {
        gSpecialVar_Result = B2PwtLine(p, 7);
        return;
    }
    gSpecialVar_Result = B2PwtLine(p, sB2Pwt.round);
    for (k = 0; k < 3 && !gSpecialVar_Result; k++)
        gSpecialVar_Result = B2PwtLine(p, k);
}

// The theme Black 2 plays against this opponent (arm9 -> 1245-1254): the Leaders and Champions of each region
// have theirs, the others the tournament's own
u16 B2Pwt_Song(void)
{
    static const struct { const u8 *names; u16 song; } sSongs[] =
    {
        {COMPOUND_STRING("Brock/Misty/Lt. Surge/Erika/Janine/Sabrina/Blaine/Giovanni/"), MUS_B2_VS_RG_LEADER},
        {COMPOUND_STRING("Blue/Red/"), MUS_B2_VS_RG_CHAMP},
        {COMPOUND_STRING("Falkner/Bugsy/Whitney/Morty/Chuck/Jasmine/Pryce/Clair/"), MUS_B2_VS_GS_LEADER},
        {COMPOUND_STRING("Lance/"), MUS_HG_VS_CHAMPION},
        {COMPOUND_STRING("Roxanne/Brawly/Wattson/Flannery/Norman/Winona/Tate/Liza/Juan/"), MUS_B2_VS_RS_LEADER},
        {COMPOUND_STRING("Steven/Wallace/"), MUS_B2_VS_RS_CHAMP},
        {COMPOUND_STRING("Roark/Gardenia/Maylene/Crasher Wake/Wake/Fantina/Byron/Candice/Volkner/"), MUS_B2_VS_DP_LEADER},
        {COMPOUND_STRING("Cynthia/"), MUS_BW_VS_SHIRONA},
        {COMPOUND_STRING("Alder/"), MUS_B2_VS_BW_CHAMP},
        {COMPOUND_STRING("Cilan/Chili/Cress/Lenora/Burgh/Elesa/Clay/Skyla/Brycen/Drayden/Iris/Cheren/Roxie/Marlon/"), MUS_B2_VS_GYMLEADER},
    };
    const u8 *name;
    u32 i;

    if (!sB2Pwt.battling)
        return 0;
    name = sB2PwtPeople[sB2Pwt.opp[sB2Pwt.round < 3 ? sB2Pwt.round : 2]].name;
    for (i = 0; name != NULL && i < ARRAY_COUNT(sSongs); i++)
    {
        const u8 *p = sSongs[i].names;
        while (*p != EOS)
        {
            u32 k = 0;
            while (name[k] != EOS && p[k] == name[k])
                k++;
            if (name[k] == EOS && p[k] == CHAR_SLASH)
                return sSongs[i].song;
            while (*p != CHAR_SLASH)
                p++;
            p++;
        }
    }
    return MUS_B2_VS_WBT;
}

// this round's battle; the script goes on after it (BattleSetup_StartTrainerBattle stops it and the
// battle's end brings it back)
void B2Pwt_Battle(struct ScriptContext *ctx)
{
    u32 p = sB2Pwt.opp[sB2Pwt.round < 3 ? sB2Pwt.round : 2];
    B2PwtBuildFoe(p);
    B2PwtBattleParty();
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_BW_SUBWAY_A;
    TRAINER_BATTLE_PARAM.defeatTextA = sB2PwtPeople[p].lines[3] && *sB2PwtPeople[p].lines[3] != EOS
                                     ? sB2PwtPeople[p].lines[3] : gText_EmptyString2;
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    gNoOfApproachingTrainers = 1;
    FlagSet(B_FLAG_NO_WHITEOUT);
    gPwSubwayBattle = TRUE;
    sB2Pwt.battling = TRUE;
    sB2Pwt.won = FALSE;
    BattleSetup_StartTrainerBattle();
}

// after the battle: the real party back. VAR_RESULT: 0 lost, 1 won (more rounds), 2 the tournament won
void B2Pwt_AfterBattle(struct ScriptContext *ctx)
{
    if (sB2Pwt.battling)
    {
        sB2Pwt.battling = FALSE;
        sB2Pwt.won = PlayerWon();
        gPwSubwayBattle = FALSE;
        FlagClear(B_FLAG_NO_WHITEOUT);
        LoadPlayerParty();
    }
    if (!sB2Pwt.won)
        gSpecialVar_Result = 0;
    else if (++sB2Pwt.round >= 3)
        gSpecialVar_Result = 2;
    else
        gSpecialVar_Result = 1;
}

// the tournament won: its count, BP (gStringVar2: how many), the first visit's story step. VAR_RESULT: 1
// when it was the first visit (the script brings the player back to the lobby for its scene)
void B2Pwt_Won(struct ScriptContext *ctx)
{
    u32 t = sB2Pwt.tour, bp;
    if (t >= B2PWT_WORLD)
        bp = min(1 + B2PWT_PWT.wins[t], sB2Pwt.doubles ? sB2PwtBpDoubles[t] : sB2PwtBpSingles[t]);
    else
        bp = sB2Pwt.doubles ? sB2PwtBpDoubles[t] : sB2PwtBpSingles[t];
    if (B2PWT_PWT.wins[t] < 255)
        B2PWT_PWT.wins[t]++;
    gSaveBlock2Ptr->frontier.battlePoints = min(gSaveBlock2Ptr->frontier.battlePoints + bp, 9999);
    ConvertIntToDecimalStringN(gStringVar2, bp, STR_CONV_MODE_LEFT_ALIGN, 2);
    gSpecialVar_Result = sB2Pwt.first;   // the lobby's scene sets Black 2's var to 2
}

// the first visit won: back to the lobby's arrival spot, whose on-load script 9 (Black 2's var 0x4135 still
// 1) places Clay, Cheren and Hugh; then the lobby's scene after the tournament, script 12 (Black 2 runs it on
// the way back from the stadium). The warp resets the script context, so the scene starts from the warp's
// field callback
extern const u8 PW_Unova2_EventScript_PwtScene[];
static void FieldCB_B2PwtScene(void)
{
    ScriptContext_SetupScript(PW_Unova2_EventScript_PwtScene);
    ScriptContext_Stop();                   // until the fade-in is over
    FieldCB_ContinueScriptHandleMusic();
}

void B2Pwt_SceneWarp(struct ScriptContext *ctx)
{
    if (!BwSetZoneWarp(192, 14, 7))
        return;
    DoWarp();
    gFieldCallback = FieldCB_B2PwtScene;
    ResetInitialPlayerAvatarState();
    ScriptContext_Stop();
}

// a loss: VAR_0x8004 a Shard to give (Red, Blue, Yellow or Green)
void B2Pwt_Lost(struct ScriptContext *ctx)
{
    static const u16 sShards[] = {ITEM_RED_SHARD, ITEM_BLUE_SHARD, ITEM_YELLOW_SHARD, ITEM_GREEN_SHARD};
    gSpecialVar_0x8004 = sShards[Random() % ARRAY_COUNT(sShards)];
}
#endif
