// Pokémon World: Meloetta, the contestant with no Trainer (the owner's design). Once Master Rank contests of
// three different categories are won, it enters every Master Rank contest by itself; win one it's in and it
// dances on the stage, then joins in the lobby. Scripts: data/scripts/pw_meloetta.inc
#include "global.h"
#include "contest.h"
#include "event_data.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "pw_extra_save.h"
#include "pw_meloetta.h"
#include "ribbons_gen4.h"
#include "script.h"
#include "string_util.h"
#include "constants/contest.h"
#include "constants/moves.h"
#include "constants/ribbons_gen4.h"

#define MELOETTA_ENTRY      (CONTESTANT_COUNT - 2)   // Entry No. 3, beside the player
#define MELOETTA_WINS       3                        // different categories won at Master Rank

static const u8 sNoTrainer[] = _("???");
static const u8 sNickname[] = _("Meloetta");

// a song or a dance in every routine, the rest from the contest's own category
static const enum Move sMoves[CONTEST_CATEGORIES_COUNT][MAX_MON_MOVES] = {
    [CONTEST_CATEGORY_COOL]   = {MOVE_HYPER_VOICE, MOVE_ACROBATICS, MOVE_QUICK_ATTACK, MOVE_RELIC_SONG},
    [CONTEST_CATEGORY_BEAUTY] = {MOVE_SING, MOVE_PERISH_SONG, MOVE_RELIC_SONG, MOVE_ECHOED_VOICE},
    [CONTEST_CATEGORY_CUTE]   = {MOVE_SING, MOVE_TEETER_DANCE, MOVE_U_TURN, MOVE_ROLE_PLAY},
    [CONTEST_CATEGORY_SMART]  = {MOVE_CALM_MIND, MOVE_CONFUSION, MOVE_PSYCHIC, MOVE_SING},
    [CONTEST_CATEGORY_TOUGH]  = {MOVE_SING, MOVE_WAKE_UP_SLAP, MOVE_DRAIN_PUNCH, MOVE_CLOSE_COMBAT},
};

// Master Rank ribbons count too, so contests won before this was added aren't lost
static u32 MasterRibbons(struct BoxPokemon *mon)
{
    static const u8 sRibbons[CONTEST_CATEGORIES_COUNT] = {
        [CONTEST_CATEGORY_COOL]   = MON_DATA_COOL_RIBBON,
        [CONTEST_CATEGORY_BEAUTY] = MON_DATA_BEAUTY_RIBBON,
        [CONTEST_CATEGORY_CUTE]   = MON_DATA_CUTE_RIBBON,
        [CONTEST_CATEGORY_SMART]  = MON_DATA_SMART_RIBBON,
        [CONTEST_CATEGORY_TOUGH]  = MON_DATA_TOUGH_RIBBON,
    };
    u32 i, won = 0;

    if (GetBoxMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
        return 0;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
    {
        if (GetBoxMonData(mon, sRibbons[i]) > CONTEST_RANK_MASTER
         || HasGen4Ribbon(mon, RIBBON_G4_FIRST_CONTEST + i * RIBBON_G4_CONTEST_RANKS + CONTEST_RANK_MASTER))
            won |= 1 << i;
    }
    return won;
}

static u32 CountMasterWins(void)
{
    u32 i, j, count = 0, won = gPwExtraSave.contestMasterWins;

    for (i = 0; i < PARTY_SIZE; i++)
        won |= MasterRibbons(&gParties[B_TRAINER_PLAYER][i].box);
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
        for (j = 0; j < IN_BOX_COUNT; j++)
            won |= MasterRibbons(GetBoxedMonPtr(i, j));
    gPwExtraSave.contestMasterWins = won;
    for (i = 0; i < CONTEST_CATEGORIES_COUNT; i++)
        count += (won >> i) & 1;
    return count;
}

// SetContestants (contest.c): takes a drawn opponent's place in a Master Rank contest
void PW_MeloettaTryEnter(u32 category, u32 rank)
{
    struct ContestPokemon *mon = &gContestMons[MELOETTA_ENTRY];
    u32 i;

    if (rank != CONTEST_RANK_MASTER || category >= CONTEST_CATEGORIES_COUNT || FlagGet(FLAG_PW_MELOETTA_BEATEN)
     || CountMasterWins() < MELOETTA_WINS)
        return;

    memset(mon, 0, sizeof(*mon));
    mon->species = SPECIES_MELOETTA_ARIA;
    StringCopy(mon->nickname, sNickname);
    StringCopy(mon->trainerName, sNoTrainer);
    mon->aiFlags = CONTEST_AI_COMMON;
    mon->whichRank = CONTEST_RANK_MASTER;
    for (i = 0; i < MAX_MON_MOVES; i++)
        mon->moves[i] = sMoves[category][i];
    mon->cool = mon->beauty = mon->cute = mon->smart = mon->tough = 200;
    mon->sheen = 255;
    mon->otId = 0xFFFF;   // as the other opponents
}

bool32 PW_MeloettaIsContestant(u32 entry)
{
    return entry == MELOETTA_ENTRY && !(gLinkContestFlags & LINK_CONTEST_FLAG_IS_LINK)
        && gContestMons[entry].species == SPECIES_MELOETTA_ARIA
        && StringCompare(gContestMons[entry].trainerName, sNoTrainer) == 0;
}

// callnative: VAR_RESULT, whether contestant VAR_0x8006 is Meloetta
void PW_MeloettaIsEntry(struct ScriptContext *ctx)
{
    gSpecialVar_Result = PW_MeloettaIsContestant(gSpecialVar_0x8006);
}

// callnative: VAR_RESULT, whether the winner (VAR_0x8005) is Meloetta
void PW_MeloettaIsWinner(struct ScriptContext *ctx)
{
    gSpecialVar_Result = PW_MeloettaIsContestant(gSpecialVar_0x8005);
}

// callnative, after the prizes: VAR_RESULT is one of PW_MELOETTA_*
void PW_MeloettaAfterContest(struct ScriptContext *ctx)
{
    bool32 won = gContestFinalStandings[gContestPlayerMonIndex] == 0;

    gSpecialVar_Result = PW_MELOETTA_NONE;
    if ((gLinkContestFlags & LINK_CONTEST_FLAG_IS_LINK) || gSpecialVar_ContestRank != CONTEST_RANK_MASTER
     || gSpecialVar_ContestCategory >= CONTEST_CATEGORIES_COUNT)
        return;
    if (won)
        gPwExtraSave.contestMasterWins |= 1 << gSpecialVar_ContestCategory;

    if (PW_MeloettaIsContestant(MELOETTA_ENTRY))
    {
        if (won)
            FlagSet(FLAG_PW_MELOETTA_BEATEN);
        gSpecialVar_Result = won ? PW_MELOETTA_BEATEN : PW_MELOETTA_SLIPS_AWAY;
    }
    else if (won && !FlagGet(FLAG_PW_MELOETTA_HINT) && !FlagGet(FLAG_PW_MELOETTA_BEATEN)
          && CountMasterWins() >= MELOETTA_WINS)
    {
        FlagSet(FLAG_PW_MELOETTA_HINT);
        gSpecialVar_Result = PW_MELOETTA_RUMOR;
    }
}

// callnative: VAR_RESULT, whether the party and every Box are full
void PW_MeloettaNoRoom(struct ScriptContext *ctx)
{
    gSpecialVar_Result = CalculatePlayerPartyCount() == PARTY_SIZE && IsPokemonStorageFull();
}
