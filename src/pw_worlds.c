// Pokémon World: the Pokémon World Championships, at the Pokémon World Tournament in Driftveil City (Black 2's zones 192, 193).
//
// Once every slot of the Badge Case is filled, Clay calls; in the PWT's lobby he, Iris, Blue and Leon explain, and the right
// attendant has the World Championships from then on. Everyone there is in src/data/pw_worlds.h (tools/pokemon_world/worlds.py).
//
// The draw: those past 127 play a qualifying round; with the player that's 128, in sixteen brackets of eight. Their winners
// make two more brackets of eight, and those two winners play the final: seven battles. Nothing of it is saved but its seed
// and the round: the others' matches follow from them (the better the Trainer's rank, the likelier the win).
//
// The battles: six on six at level 100, everyone with one Battle Gimmick; in the final, with all of them.
#include "global.h"
#include "badge_case.h"
#include "battle.h"
#include "battle_ai_main.h"
#include "battle_dynamax.h"
#include "battle_main.h"
#include "battle_setup.h"
#include "bg.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "gpu_regs.h"
#include "item.h"
#include "load_save.h"
#include "m4a.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_extra_save.h"
#include "pw_worlds.h"
#include "random.h"
#include "ribbons_unova.h"
#include "save.h"
#include "scanline_effect.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "trainer_util.h"
#include "unova_time_skip.h"
#include "bw_script.h"
#include "window.h"
#include "constants/battle_ai.h"
#include "constants/battle_partner.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/map_types.h"
#include "constants/opponents.h"
#include "constants/pw_worlds.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "constants/trainers.h"
#include "constants/vars.h"
#include "platform/web3d.h"

#define PWC_SLOTS      128
#define PWC_PLAYER     0xFF      // the player, in a bracket
#define PWC_ROUNDS     7
#define PWC_FINAL      (PWC_ROUNDS - 1)
#define PWC_LEVEL      100
#define PWC_NO_LINES   0xFF      // not one of Black 2's PWT people
#define PWC_BP         15
#define PWC_FINAL_SONG 0         // the final's own theme (0: the finalist's, until it has one)

enum { PWC_GIMMICK_NONE, PWC_GIMMICK_MEGA, PWC_GIMMICK_Z, PWC_GIMMICK_DMAX, PWC_GIMMICK_TERA };
enum { PWC_IF_ALWAYS, PWC_IF_RED, PWC_IF_LEAF, PWC_IF_CALEM, PWC_IF_SERENA, PWC_IF_HILBERT, PWC_IF_HILDA };
// where the player comes back to the lobby from
enum { BACK_NONE, BACK_WON, BACK_LOST, BACK_CROWNED, BACK_WON_AGAIN };

struct PwWorldsMon
{
    u16 species;
    u16 item;
    u16 moves[MAX_MON_MOVES];
    u16 ability;
    u8 nature;
    u8 evs[NUM_STATS];      // HP Atk Def Spe SpA SpD
};

struct PwWorldsEntrant
{
    u8 name[TRAINER_NAME_LENGTH + 1];
    u16 trainerClass;
    u16 pic;
    u16 gfx;
    u16 song;
    bool8 woman;
    u8 only;                // PWC_IF_*
    u8 rank;                // 1 Leaders, 2 Elite Four and Brains, 3 Champions
    u8 person;              // Black 2's PWT person whose lines are used, or PWC_NO_LINES
    const struct PwWorldsMon *team;
    u8 gimmick;
    u8 megaSlot;            // (0xFF: none of the six can)
    u16 megaItem;
    u8 zSlot;
    u16 zItem;
    u8 dmaxSlot;
    u8 teraSlot;
    u8 teraType;
    const u8 *before;
    const u8 *beaten;
};

#include "data/pw_worlds.h"

extern const u8 PW_Worlds_EventScript_Call[];
extern const u8 PW_Worlds_EventScript_LobbyScene[];
extern const u8 PW_Worlds_EventScript_Match[];
extern const u8 PW_Worlds_EventScript_BackWon[];
extern const u8 PW_Worlds_EventScript_BackLost[];
extern const u8 PW_Worlds_EventScript_BackCrowned[];
extern const u8 PW_Worlds_EventScript_BackWonAgain[];

static EWRAM_DATA struct
{
    u8 foe;
    u8 gimmick;             // the player's this battle
    bool8 stadium;          // on the way to a match
    bool8 here;             // in the stadium for one
    bool8 battling;
    bool8 won;
    bool8 crowning;         // the credits are this title's
    bool8 aceFirst; // (testing)
    u8 left;                // how many Pokémon the player had left in the last match (0: not known)
} sWorlds = {0};
static EWRAM_DATA struct Trainer sFoe = {0};
static EWRAM_DATA struct TrainerMon sFoeMons[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sFoeSlot[PARTY_SIZE] = {0};    // each party slot's place in the entrant's table

#define SAVE (&gPwExtraSave.worlds)

static u32 HereMap(void)
{
    return gSaveBlock1Ptr->location.mapNum | (gSaveBlock1Ptr->location.mapGroup << 8);
}

// ---------------------------------------------------------------- the draw

static u32 Roll(u32 *state, u32 n)
{
    u32 x = *state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return (x >> 8) % n;
}

static bool32 Enters(const struct PwWorldsEntrant *who)
{
    enum PwDesign design = PW_GetPlayerDesign();

    switch (who->only)
    {
    case PWC_IF_RED:     return design != PW_DESIGN_RED;
    case PWC_IF_LEAF:    return design == PW_DESIGN_RED;
    case PWC_IF_CALEM:   return design != PW_DESIGN_CALEM;
    case PWC_IF_SERENA:  return design == PW_DESIGN_CALEM;
    // the hero of Black's time, if the player wasn't
    case PWC_IF_HILBERT: return !FlagGet(FLAG_PW_UNOVA_CLEAR) && design != PW_DESIGN_HILBERT;
    case PWC_IF_HILDA:   return !FlagGet(FLAG_PW_UNOVA_CLEAR) && design == PW_DESIGN_HILBERT;
    }
    return TRUE;
}

static u32 PlayMatch(u32 *state, u32 a, u32 b)
{
    static const u8 sOdds[] = {1, 2, 3, 5};
    u32 wa = a == PWC_PLAYER ? 0 : sOdds[sEntrants[a].rank], wb = b == PWC_PLAYER ? 0 : sOdds[sEntrants[b].rank];
    u32 roll = Roll(state, wa + wb ? wa + wb : 1);

    if (a == PWC_PLAYER || b == PWC_PLAYER)     // (they're past it)
        return PWC_PLAYER;
    return roll < wa ? a : b;
}

static void ShuffleField(u32 *state, u8 *list, u32 n)
{
    u32 i, j, t;

    for (i = n - 1; i > 0; i--)
    {
        j = Roll(state, i + 1);
        SWAP(list[i], list[j], t);
    }
}

// The whole tournament up to a round: slots[] those left in it, in their brackets' order. If columns isn't NULL, it gets the
// player's bracket from the round base on, as it has gone so far: eight names, the four left of them, the two, the one
static u32 Draw(u8 *slots, u32 round, u32 base, u8 columns[4][8], u32 *bracket)
{
    u8 *all = Alloc(PWC_ENTRANTS + 1);
    u32 state = SAVE->seed | 1, n = 0, i, r, left, me = 0;

    for (i = 0; i < PWC_ENTRANTS; i++)
        if (Enters(&sEntrants[i]))
            all[n++] = i;
    ShuffleField(&state, all, n);
    for (i = 0; n > PWC_SLOTS - 1; i++, n--)    // the qualifying round
    {
        all[i] = PlayMatch(&state, all[i], all[n - 1]);
    }
    ShuffleField(&state, all, n);
    i = Roll(&state, n + 1);
    all[n] = all[i];
    all[i] = PWC_PLAYER;
    for (i = 0; i < PWC_SLOTS; i++)
        slots[i] = all[i];
    Free(all);

    left = PWC_SLOTS;
    for (r = 0; ; r++)
    {
        for (me = 0; me < left && slots[me] != PWC_PLAYER; me++)
            ;
        if (columns != NULL && r >= base && r - base < 4)
        {
            u32 size = 8 >> (r - base);

            if (r == base)
                *bracket = me / 8;
            for (i = 0; i < size; i++)
                columns[r - base][i] = slots[me / size * size + i];
        }
        if (r == round)
            break;
        for (i = 0; i < left / 2; i++)
            slots[i] = PlayMatch(&state, slots[i * 2], slots[i * 2 + 1]);
        left /= 2;
    }
    return slots[me ^ 1];
}

static void FindFoe(void)
{
    u8 *slots = Alloc(PWC_SLOTS);

    sWorlds.foe = Draw(slots, SAVE->round, 0, NULL, NULL);
    Free(slots);
}

// ---------------------------------------------------------------- the story

// computed: TRUE where they aren't (src/event_data.c)
bool8 PW_WorldsHidden(u32 flag)
{
    if (flag == FLAG_PW_WORLDS_FOE)
        return !sWorlds.stadium && !sWorlds.here;
    return !SAVE->called || (SAVE->explained && SAVE->back != BACK_CROWNED);
}

const u8 *PW_WorldsFrameScript(void)
{
    if (!SAVE->called)
    {
        if (gMapHeader.mapType != MAP_TYPE_TOWN && gMapHeader.mapType != MAP_TYPE_CITY && gMapHeader.mapType != MAP_TYPE_ROUTE)
            return NULL;
        if (!UnovaTimeSkip_IsActive() || !IsBadgeCaseFull())
            return NULL;
        return PW_Worlds_EventScript_Call;
    }
    if (HereMap() == MAP_UNOVA2_PWT_Z193)
    {
        if (!sWorlds.stadium)
            return NULL;
        sWorlds.stadium = FALSE;
        sWorlds.here = TRUE;
        return PW_Worlds_EventScript_Match;
    }
    sWorlds.here = FALSE;
    if (HereMap() != MAP_UNOVA2_PWT_Z192)
        return NULL;
    if (!SAVE->explained)
        return PW_Worlds_EventScript_LobbyScene;
    switch (SAVE->back)
    {
    case BACK_WON:       return PW_Worlds_EventScript_BackWon;
    case BACK_LOST:      return PW_Worlds_EventScript_BackLost;
    case BACK_CROWNED:   return PW_Worlds_EventScript_BackCrowned;
    case BACK_WON_AGAIN: return PW_Worlds_EventScript_BackWonAgain;
    }
    return NULL;
}

void PW_WorldsCalled(struct ScriptContext *ctx)
{
    SAVE->called = TRUE;
}

void PW_WorldsExplained(struct ScriptContext *ctx)
{
    SAVE->explained = TRUE;
}

void PW_WorldsIsBack(struct ScriptContext *ctx)
{
    SAVE->back = BACK_NONE;
}

// ---------------------------------------------------------------- the desk

// VAR_RESULT: 0 not held yet, 1 open, 2 the player is in the middle of one
void PW_WorldsDesk(struct ScriptContext *ctx)
{
    gSpecialVar_Result = !SAVE->explained ? 0 : SAVE->active ? 2 : 1;
}

void PW_WorldsBegin(struct ScriptContext *ctx)
{
    SAVE->seed = Random32() | 1;
    SAVE->round = 0;
    SAVE->active = TRUE;
}

// their class's name, in small letters ("LEADER" and "Leader" are both in the table)
static void CopyTitle(u8 *dest, const u8 *src)
{
    bool32 first = TRUE;

    for (; *src != EOS; src++)
    {
        bool32 capital = *src >= CHAR_A && *src <= CHAR_Z;

        *dest++ = capital && !first ? *src - CHAR_A + CHAR_a : *src;
        first = !capital && !(*src >= CHAR_a && *src <= CHAR_z);
    }
    *dest = EOS;
}

// the next match: {STR_VAR_1} the opponent, {STR_VAR_2} which match it is, {STR_VAR_3} their title. VAR_RESULT: the final
void PW_WorldsNext(struct ScriptContext *ctx)
{
    static const u8 sOrdinal[3][7] = {_("first"), _("second"), _("final")};
    u32 round = SAVE->round;

    FindFoe();
    StringCopy(gStringVar1, sOrdinal[round % 3]);
    if (round == PWC_FINAL)
        StringCopy(gStringVar2, COMPOUND_STRING("the World Championships’ final"));
    else if (round < 3)
        StringExpandPlaceholders(gStringVar2, COMPOUND_STRING("the {STR_VAR_1} round of your first bracket"));
    else
        StringExpandPlaceholders(gStringVar2, COMPOUND_STRING("the {STR_VAR_1} round of the second bracket"));
    StringCopy(gStringVar1, sEntrants[sWorlds.foe].name);
    CopyTitle(gStringVar3, gTrainerClasses[sEntrants[sWorlds.foe].trainerClass].name);
    gSpecialVar_Result = round == PWC_FINAL;
}

// VAR_0x8004 a gimmick (PWC_GIMMICK_*) -> VAR_RESULT: the player can use it
void PW_WorldsGimmick(struct ScriptContext *ctx)
{
    static const u16 sItems[] = {ITEM_NONE, ITEM_MEGA_RING, ITEM_Z_POWER_RING, ITEM_DYNAMAX_BAND, ITEM_TERA_ORB};

    gSpecialVar_Result = CheckBagHasItem(sItems[gSpecialVar_0x8004 % ARRAY_COUNT(sItems)], 1);
}

static void GoTo(u32 map, u32 x, u32 y)
{
    SetWarpDestination(map >> 8, map & 0xFF, WARP_ID_NONE, x, y);
}

// VAR_0x8004: the gimmick chosen (0 none; the final doesn't ask)
void PW_WorldsToStadium(struct ScriptContext *ctx)
{
    FindFoe();
    sWorlds.gimmick = gSpecialVar_0x8004;
    sWorlds.stadium = TRUE;
    VarSet(VAR_OBJ_GFX_ID_D, sEntrants[sWorlds.foe].gfx);
    // who crowns the Champion: Leon, unless he's the one just beaten
    VarSet(VAR_OBJ_GFX_ID_C, sEntrants[sWorlds.foe].gfx == OBJ_EVENT_GFX_SWSH_PROF_OAK ? OBJ_EVENT_GFX_UNOVA2_OBJ227 : OBJ_EVENT_GFX_SWSH_PROF_OAK);
    GoTo(MAP_UNOVA2_PWT_Z193, SAVE->round % 3 == 1 ? 31 : 42, 15);     // (Black 2's second round starts in the ring)
    DoWarp();
    ResetInitialPlayerAvatarState();
}

void PW_WorldsToLobby(struct ScriptContext *ctx)
{
    sWorlds.here = FALSE;
    GoTo(MAP_UNOVA2_PWT_Z192, 16, 7);
    DoWarp();
    ResetInitialPlayerAvatarState();
}

// the stadium's two OBJ_EVENT_GFX_VAR_ people (src/event_data.c): D the opponent, C whoever crowns the Champion:
// Leon, unless he's the one just beaten. 0: not ours
u16 PW_WorldsLook(u32 id)
{
    u32 foe = sEntrants[sWorlds.foe].gfx;

    if (!sWorlds.stadium && !sWorlds.here)
        return 0;
    if (id == 0xD)
        return foe;
    if (id == 0xC)
        return foe == OBJ_EVENT_GFX_SWSH_PROF_OAK ? OBJ_EVENT_GFX_UNOVA2_OBJ227 : OBJ_EVENT_GFX_SWSH_PROF_OAK;
    return 0;
}

// ---------------------------------------------------------------- the battle

const struct Trainer *PW_WorldsTrainer(void)
{
    return sWorlds.battling ? &sFoe : NULL;
}

bool32 PW_WorldsBattle(void)
{
    return sWorlds.battling;
}

u16 PW_WorldsSong(void)
{
    if (!sWorlds.battling)
        return 0;
    if (SAVE->round == PWC_FINAL && PWC_FINAL_SONG != 0)
        return PWC_FINAL_SONG;
    return sEntrants[sWorlds.foe].song;
}

// Everyone has the one gimmick they chose; in the final, all of them (src/battle_gimmick.c)
bool32 PW_WorldsGimmickBarred(enum BattlerId battler, enum Gimmick gimmick)
{
    static const u8 sGimmicks[GIMMICKS_COUNT] =
    {
        [GIMMICK_MEGA]        = PWC_GIMMICK_MEGA,
        [GIMMICK_ULTRA_BURST] = PWC_GIMMICK_Z,
        [GIMMICK_Z_MOVE]      = PWC_GIMMICK_Z,
        [GIMMICK_DYNAMAX]     = PWC_GIMMICK_DMAX,
        [GIMMICK_TERA]        = PWC_GIMMICK_TERA,
    };

    if (!sWorlds.battling || SAVE->round == PWC_FINAL)
        return FALSE;
    return sGimmicks[gimmick] != (IsOnPlayerSide(battler) ? sWorlds.gimmick : sEntrants[sWorlds.foe].gimmick);
}

static bool32 FoeUses(u32 gimmick)
{
    return SAVE->round == PWC_FINAL || sEntrants[sWorlds.foe].gimmick == gimmick;
}

static void BuildFoe(void)
{
    const struct PwWorldsEntrant *who = &sEntrants[sWorlds.foe];
    u32 i, j, ace = who->gimmick == PWC_GIMMICK_MEGA ? who->megaSlot : who->gimmick == PWC_GIMMICK_Z ? who->zSlot
                  : who->gimmick == PWC_GIMMICK_DMAX ? who->dmaxSlot : who->teraSlot;

    memset(&sFoe, 0, sizeof(sFoe));
    memset(sFoeMons, 0, sizeof(sFoeMons));
    // the one its gimmick is for comes last
#ifdef PLATFORM_WEB
    if (sWorlds.aceFirst)   // (testing)
    {
        sFoeSlot[0] = ace;
        for (i = 0, j = 1; i < PARTY_SIZE; i++)
            if (i != ace)
                sFoeSlot[j++] = i;
    }
    else
#endif
    {
        for (i = j = 0; i < PARTY_SIZE; i++)
            if (i != ace)
                sFoeSlot[j++] = i;
        sFoeSlot[PARTY_SIZE - 1] = ace;
    }
    for (i = 0; i < PARTY_SIZE; i++)
    {
        u32 slot = sFoeSlot[i];
        const struct PwWorldsMon *set = &who->team[slot];
        struct TrainerMon *mon = &sFoeMons[i];

        mon->species = set->species;
        mon->heldItem = set->item;
        if (slot == who->megaSlot && FoeUses(PWC_GIMMICK_MEGA))
            mon->heldItem = who->megaItem;
        if (slot == who->zSlot && FoeUses(PWC_GIMMICK_Z))
            mon->heldItem = who->zItem;
        for (j = 0; j < MAX_MON_MOVES; j++)
            mon->moves[j] = set->moves[j];
        mon->ability = set->ability;
        mon->nature = set->nature;
        mon->ev = set->evs;
        mon->iv = TRAINER_PARTY_IVS(31, 31, 31, 31, 31, 31);
        mon->lvl = PWC_LEVEL;
        mon->friendship = MAX_FRIENDSHIP;
        mon->gender = TRAINER_MON_RANDOM_GENDER;
        mon->ball = POKEBALL_COUNT;
    }
    sFoe.party = sFoeMons;
    sFoe.partySize = PARTY_SIZE;
    sFoe.trainerClass = who->trainerClass;
    sFoe.trainerPic = who->pic;
    sFoe.gender = who->woman ? TRAINER_GENDER_FEMALE : TRAINER_GENDER_MALE;
    sFoe.battleType = TRAINER_BATTLE_TYPE_SINGLES;
    sFoe.aiFlags = AI_FLAG_SMART_TRAINER | AI_FLAG_ACE_POKEMON;
    sFoe.encounterMusic = who->woman ? TRAINER_ENCOUNTER_MUSIC_FEMALE : TRAINER_ENCOUNTER_MUSIC_MALE;
    StringCopy(sFoe.trainerName, who->name);
}

// once the party is made (src/battle_setup.c): who may Dynamax and Terastallize. FALSE: not one of these battles
bool32 PW_WorldsTeam(u16 trainer, struct Pokemon *party, u32 count)
{
    const struct PwWorldsEntrant *who = &sEntrants[sWorlds.foe];
    u32 i, data;

    if (!sWorlds.battling || trainer != TRAINER_BW_SUBWAY_A)
        return FALSE;
    for (i = 0; i < count && i < PARTY_SIZE; i++)
    {
        bool32 dmax = sFoeSlot[i] == who->dmaxSlot && FoeUses(PWC_GIMMICK_DMAX);

        data = sFoeSlot[i] == who->teraSlot && FoeUses(PWC_GIMMICK_TERA) ? who->teraType : TYPE_MYSTERY;
        SetMonData(&party[i], MON_DATA_TERA_TYPE, &data);
        data = dmax ? MAX_DYNAMAX_LEVEL : BLOCK_AI_DYNAMAX;
        SetMonData(&party[i], MON_DATA_DYNAMAX_LEVEL, &data);
        data = dmax;
        SetMonData(&party[i], MON_DATA_GIGANTAMAX_FACTOR, &data);
        CalculateMonStats(&party[i]);
        HealPokemon(&party[i]);
    }
    return TRUE;
}

// the player's six (no Eggs) at level 100, for the battle only
static void PlayerTeam(void)
{
    u32 i, n = 0, level = PWC_LEVEL;

    SavePlayerParty();
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        u32 species = GetMonData(mon, MON_DATA_SPECIES), exp;

        if (species == SPECIES_NONE || GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        if (n != i)
            gParties[B_TRAINER_PLAYER][n] = *mon;
        mon = &gParties[B_TRAINER_PLAYER][n++];
        exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
        SetMonData(mon, MON_DATA_EXP, &exp);
        SetMonData(mon, MON_DATA_LEVEL, &level);
        CalculateMonStats(mon);
    }
    for (; n < PARTY_SIZE; n++)
        ZeroMonData(&gParties[B_TRAINER_PLAYER][n]);
    CalculatePlayerPartyCount();
    HealPlayerParty();
}

static const u8 *Line(u32 k)
{
    const struct PwWorldsEntrant *who = &sEntrants[sWorlds.foe];

    return who->person == PWC_NO_LINES ? NULL : B2Pwt_PersonLine(who->person, k);
}

// VAR_0x8004: 0 before the battle, 1 after winning it. Their words to gStringVar4; VAR_RESULT FALSE if none
void PW_WorldsLine(struct ScriptContext *ctx)
{
    const u8 *line = NULL;

    if (gSpecialVar_0x8004 == 0)
    {
        line = sEntrants[sWorlds.foe].before;
        if (line == NULL)
            line = Line(SAVE->round == PWC_FINAL ? 2 : SAVE->round % 3);
        if (line == NULL)
            line = Line(0);
    }
    else
    {
        line = Line(4);
    }
    gSpecialVar_Result = line != NULL;
    if (line != NULL)
        StringExpandPlaceholders(gStringVar4, line);
}

// ---------------------------------------------------------------- the stadium, as Black 2's script 1278 runs it

// the kind of entrance an entrant gets: Black 2's are one for a Champion, one for each type and three for the rest
// (overlay 134 0x021eedfc's numbers)
static u32 EntranceOf(u32 who)
{
    static const u8 sByType[NUMBER_OF_MON_TYPES] =
    {
        [TYPE_FIRE] = 1, [TYPE_WATER] = 2, [TYPE_ELECTRIC] = 3, [TYPE_GRASS] = 4, [TYPE_PSYCHIC] = 5, [TYPE_FIGHTING] = 6,
        [TYPE_POISON] = 7, [TYPE_GROUND] = 8, [TYPE_FLYING] = 9, [TYPE_DRAGON] = 10, [TYPE_BUG] = 11, [TYPE_ROCK] = 12,
        [TYPE_GHOST] = 13, [TYPE_ICE] = 14, [TYPE_STEEL] = 15, [TYPE_DARK] = 16,
    };
    u32 i, type, best = TYPE_NONE, most = 0;

    if (sEntrants[who].rank == 3)
        return B2_ENTRANCE_CHAMPION;
    for (type = TYPE_NORMAL; type < NUMBER_OF_MON_TYPES; type++)
    {
        u32 n = 0;

        for (i = 0; i < PARTY_SIZE; i++)
        {
            u32 species = sEntrants[who].team[i].species;

            n += gSpeciesInfo[species].types[0] == type || gSpeciesInfo[species].types[1] == type;
        }
        if (n > most)
            most = n, best = type;
    }
    if (most < 4 || (best != TYPE_NORMAL && sByType[best] == 0))     // (Black 2 has no Fairy type)
        return B2_ENTRANCE_WORLD;
    return sByType[best];
}

// VAR_0x8004: what the stadium does (B2_STADIUM_* in constants/pw_worlds.h), VAR_0x8005 its value
void PW_WorldsStadium(struct ScriptContext *ctx)
{
    u32 what = gSpecialVar_0x8004, value = gSpecialVar_0x8005;
    const struct PwWorldsEntrant *foe = &sEntrants[sWorlds.foe];
    u32 player = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender);

    switch (what)
    {
    case B2_STADIUM_CARD:       // the two on the VS card: the opponent on the left, the player on the right, as they stand
        PW_WorldsStadiumFace("stadium_m0_wbt_v_kao1", foe->pic);
        PW_WorldsStadiumFace("stadium_m0_wbt_v_kao2", player);
        PW_WorldsStadiumName("stadium_m1_wbt_name01", foe->name, 31, FALSE);
        PW_WorldsStadiumName("stadium_m1_wbt_name02", gSaveBlock2Ptr->playerName, 31, FALSE);
        break;
    case B2_STADIUM_WINNER:     // value: the player won
        PW_WorldsStadiumFace("stadium_m2_wbt_v_kao1", value ? player : foe->pic);
        PW_WorldsStadiumName("stadium_m3_wbt_name03", value ? gSaveBlock2Ptr->playerName : foe->name, 38, TRUE);
        break;
    case B2_STADIUM_ENTRANCE:   // value: the side (0 the opponent's, 1 the player's)
        BwScript_Stadium(what, value ? (SAVE->titles ? B2_ENTRANCE_CHAMPION : B2_ENTRANCE_WORLD) : EntranceOf(sWorlds.foe), value);
        return;
    }
    BwScript_Stadium(what, value, 0);
}

static const s32 sCameras[][6] =    // script 1278's: pitch, distance, x, y, z, ticks
{
    {3544, 970752, 2801664, 131103, 1081344, 1},    // the right entrance
    {2008, 1036288, 1515520, 131103, 946176, 146},  // the ring and the screen, as someone walks in
    {3544, 970752, 208896, 131103, 1081344, 60},    // the left entrance
    {2008, 1036288, 1515520, 304575, 946176, 1},    // the screen, from higher
    {2008, 1036288, 1515520, 131103, 946176, 48},
    {2008, 1036288, 1515520, 131103, 946176, 1},
    {2008, 1036288, 1515520, 131103, 946176, 78},
};

static bool8 CameraGo(void)
{
    const s32 *c = sCameras[min(gSpecialVar_0x8004, ARRAY_COUNT(sCameras) - 1)];

    if (Web3D_CameraBusy(WEB3D_CAM_INIT))
        return FALSE;
    Web3D_CameraBind(FALSE);
    Web3D_CameraMoveTo(c[0], 0, c[1], c[2], c[3], c[4], c[5]);
    return TRUE;
}

// VAR_0x8004: one of them; 0xFF: the field's camera again
void PW_WorldsCamera(struct ScriptContext *ctx)
{

    if (gSpecialVar_0x8004 == 0xFF)
    {
        Web3D_CameraEnd();
        return;
    }
    Web3D_CameraInit();
    SetupNativeScript(ctx, CameraGo);
    ctx->waitAfterCallNative = TRUE;
}

static bool8 CameraStill(void)
{
    return !Web3D_CameraBusy(WEB3D_CAM_MOVE | WEB3D_CAM_INIT);
}

void PW_WorldsCameraWait(struct ScriptContext *ctx)
{
    SetupNativeScript(ctx, CameraStill);
    ctx->waitAfterCallNative = TRUE;
}

// VAR_0x8004: one of Black 2's sounds
void PW_WorldsSound(struct ScriptContext *ctx)
{
    u32 song = BwScript_Song(gSpecialVar_0x8004);

    if (song)
        PlaySE(song);
}

// the sound of the entrance VAR_0x8005 gets (script 1278 0x17ee)
void PW_WorldsEntranceSound(struct ScriptContext *ctx)
{
    u32 entrance = gSpecialVar_0x8005 ? (SAVE->titles ? B2_ENTRANCE_CHAMPION : B2_ENTRANCE_WORLD) : EntranceOf(sWorlds.foe);
    u32 song = BwScript_Song(entrance == B2_ENTRANCE_CHAMPION ? 2106 : entrance == B2_ENTRANCE_WORLD ? 2105 : 2098);

    if (song)
        PlaySE(song);
}

// VAR_RESULT: the player hasn't won the Championships yet
void PW_WorldsFirstTitle(struct ScriptContext *ctx)
{
    gSpecialVar_Result = SAVE->titles == 0;
}

// VAR_RESULT: which of Black 2's three matches this one is run as: 0 and 1 its first and second round, 2 its final (with
// the lights and the entrances) - a bracket's final; 3 the Championships' own
void PW_WorldsMatchKind(struct ScriptContext *ctx)
{
    gSpecialVar_Result = SAVE->round == PWC_FINAL ? 3 : SAVE->round % 3;
}

// the opponent walks in from the left entrance, further off than a map's objects are kept (event_object_movement.c)
bool32 PW_WorldsKeepsActors(void)
{
    return (sWorlds.stadium || sWorlds.here) && HereMap() == MAP_UNOVA2_PWT_Z193;
}

void PW_WorldsFight(struct ScriptContext *ctx)
{
    const u8 *beaten = sEntrants[sWorlds.foe].beaten;

    if (beaten == NULL)
        beaten = Line(3);
    BuildFoe();
    PlayerTeam();
    if (CheckBagHasItem(ITEM_TERA_ORB, 1))
        FlagSet(B_FLAG_TERA_ORB_CHARGED);
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_BW_SUBWAY_A;
    TRAINER_BATTLE_PARAM.defeatTextA = (u8 *)(beaten ? beaten : gText_EmptyString2);
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    gNoOfApproachingTrainers = 1;
    FlagSet(B_FLAG_NO_WHITEOUT);
    gPwSubwayBattle = TRUE;     // (obedience, no Bag, Set style, no Exp. or money)
    sWorlds.battling = TRUE;
    sWorlds.won = FALSE;
    BattleSetup_StartTrainerBattle();
}

// VAR_RESULT: 0 lost, 1 won, 2 the title, 3 won the Championships again
void PW_WorldsFought(struct ScriptContext *ctx)
{
    u32 i;

    if (sWorlds.battling)
    {
        sWorlds.battling = FALSE;
        sWorlds.won = (gBattleOutcome & ~B_OUTCOME_LINK_BATTLE_RAN) == B_OUTCOME_WON;
        gPwSubwayBattle = FALSE;
        FlagClear(B_FLAG_NO_WHITEOUT);
        for (i = sWorlds.left = 0; i < PARTY_SIZE; i++)
            if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_HP))
                sWorlds.left++;
        LoadPlayerParty();
    }
    if (!sWorlds.won)
    {
        SAVE->active = FALSE;
        SAVE->back = BACK_LOST;
        gSpecialVar_Result = 0;
    }
    else if (++SAVE->round < PWC_ROUNDS)
    {
        SAVE->back = BACK_WON;
        gSpecialVar_Result = 1;
    }
    else
    {
        SAVE->active = FALSE;
        gSpecialVar_Result = SAVE->titles == 0 ? 2 : 3;
        SAVE->back = SAVE->titles == 0 ? BACK_CROWNED : BACK_WON_AGAIN;
        if (SAVE->titles < 255)
            SAVE->titles++;
    }
}

// the World Champion Ribbon for the team. VAR_RESULT: someone didn't have it yet
void PW_WorldsRibbons(struct ScriptContext *ctx)
{
    gSpecialVar_Result = GiveUnovaRibbonToParty(RIBBON_UNOVA_WORLD_CHAMPION);
}

void PW_WorldsPrize(struct ScriptContext *ctx)
{
    gSaveBlock2Ptr->frontier.battlePoints = min(gSaveBlock2Ptr->frontier.battlePoints + PWC_BP, 9999);
    ConvertIntToDecimalStringN(gStringVar2, PWC_BP, STR_CONV_MODE_LEFT_ALIGN, 2);
}

// ---------------------------------------------------------------- the title: saved in the lobby, then the credits

static void CB2_SaveAndRoll(void)
{
    TrySavingData(SAVE_NORMAL);
    SetMainCallback2(CB2_StartCreditsSequence);
}

void PW_WorldsCredits(struct ScriptContext *ctx)
{
    sWorlds.here = FALSE;
    sWorlds.crowning = TRUE;
    GoTo(MAP_UNOVA2_PWT_Z192, 15, 22);
    CleanupOverworldWindowsAndTilemaps();
    WarpIntoMap();
    ScriptContext_Stop();
    SetMainCallback1(NULL);
    SetVBlankCallback(NULL);
    SetMainCallback2(CB2_SaveAndRoll);
}

// the credits are over (src/credits.c). FALSE: they weren't these
bool32 PW_WorldsCreditsOver(void)
{
    if (!sWorlds.crowning)
        return FALSE;
    sWorlds.crowning = FALSE;
    SetVBlankCallback(NULL);
    SetHBlankCallback(NULL);
    m4aMPlayAllStop();
    ResetTasks();
    ResetSpriteData();
    InitHeap(gHeap, HEAP_SIZE);
    gFieldCallback = NULL;
    ResetInitialPlayerAvatarState();
    SetMainCallback2(CB2_LoadMap);
    return TRUE;
}

// ---------------------------------------------------------------- the bracket's screen (src/pw_worlds_screen.c)

// The bracket to show. later FALSE: the one the last match was in (b->more: the player's next match is in another one,
// which later TRUE gives). The final's two come with the six they left behind: the second brackets' last four each
void PW_WorldsGetBracket(struct PwWorldsBracket *b, bool32 later)
{
    u8 *slots = Alloc(PWC_SLOTS);
    u8 columns[4][8];
    u32 round = SAVE->round, base, bracket, i, c, k;

    memset(b, 0, sizeof(*b));
    if (!later && round == 3)
    {
        base = 0;
        b->more = TRUE;
    }
    else
    {
        base = round == PWC_FINAL ? 4 : round / 3 * 3;
    }
    Draw(slots, round, base, columns, &bracket);
    Free(slots);
    b->decided = round - base;
    b->shown = round > base ? round - base - 1 : 0xFF;
    b->last = round == PWC_FINAL;
    b->seed = SAVE->seed;
    b->left = sWorlds.left;
    for (i = 0; i < 8; i++)
    {
        u32 who = columns[0][i];

        if (who == PWC_PLAYER)
            b->player = i;
        b->names[i] = who == PWC_PLAYER ? gSaveBlock2Ptr->playerName : sEntrants[who].name;
        b->pics[i] = who == PWC_PLAYER ? PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender) : sEntrants[who].pic;
    }
    for (c = 0; c < b->decided && c < 3; c++)
    {
        for (i = 0; i < 4 >> c; i++)
        {
            for (k = 0; k < 8 && columns[0][k] != columns[c + 1][i]; k++)
                ;
            b->winners[c][i] = k;
        }
    }
    ConvertIntToDecimalStringN(gStringVar1, bracket + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
    StringExpandPlaceholders(b->title, b->last ? COMPOUND_STRING("The last eight")
                           : base == 0 ? COMPOUND_STRING("First stage, bracket {STR_VAR_1} of 16")
                           : COMPOUND_STRING("Second stage, bracket {STR_VAR_1} of 2"));
}

// (the script has faded the screen out, and waits) VAR_0x8004: what has happened since, as it's shown; else as it stands
void PW_WorldsBracket(struct ScriptContext *ctx)
{
    PW_WorldsOpenScreen(gSpecialVar_0x8004);
}

void PW_WorldsItems(struct ScriptContext *ctx)
{
    CleanupOverworldWindowsAndTilemaps();
    SetMainCallback2(CB2_PwWorldsItems);    // src/party_menu.c
}

#ifdef PLATFORM_WEB
// testing (Web_DebugWorlds): 10 called and explained, 11 the round, 12 the seed, 13 the opponent is this entrant; returns the opponent
int PW_WorldsDebug(int what, int value)
{
    u32 i;

    switch (what)
    {
    case 10: SAVE->called = SAVE->explained = value; break;
    case 11: SAVE->round = value; SAVE->active = TRUE; break;
    case 12: SAVE->seed = value; break;
    case 13:
        for (i = 1; i < 60000; i++)
        {
            SAVE->seed = i;
            FindFoe();
            if (sWorlds.foe == value)
                break;
        }
        break;
    case 14: SAVE->titles = value; break;
    case 16: sWorlds.aceFirst = value; break;
    case 15: SAVE->called = value, SAVE->explained = FALSE; break;
    }
    FindFoe();
    return sWorlds.foe | (SAVE->round << 8) | (SAVE->active << 12) | (SAVE->titles << 16) | (SAVE->called << 24) | (SAVE->explained << 25) | (SAVE->back << 26);
}
#endif
