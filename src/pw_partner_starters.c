// Pokémon World: the partner Pikachu and Eevee (Let's Go's) as starters in Oak's and Elm's labs.
//
// Talking to the professor while the three balls are on the table makes them admit to two more, set
// on the floor beside them (data/scripts/pw_partner_starters.inc). Choosing one:
// - in Kanto, Blue takes the other partner. His battles are FireRed's Squirtle teams (VAR_KT_STARTER_MON
//   = 2, as if the player had taken Charmander), with his Squirtle line swapped for his partner when the
//   team is built (PW_SwapBlueStarter). Partners don't evolve, so his stays as it is all game, as Let's Go's
//   rival's does.
// - in Johto, Silver steals Totodile (VAR_HNS_STARTER_MON = 1, his Feraligatr teams), and Blue gets the
//   partner Eevee if he has no starter of his own yet.
// Blue's starter (PW_BlueStarterLine): his partner if he has one; else the one Kanto's choice gave him;
// else (the player never chose in Kanto) Squirtle.
#include "global.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "regions.h"
#include "string_util.h"
#include "constants/battle_partner.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/trainers.h"

// VAR_PW_PARTNER_STARTERS: bits 0-1 the player's partner from Oak, 2-3 from Elm, 4-5 Blue's (PARTNER_*)
#define PARTNER_NONE_    0
#define PARTNER_PIKACHU  1
#define PARTNER_EEVEE    2
#define KANTO_SHIFT      0
#define JOHTO_SHIFT      2
#define BLUE_SHIFT       4

static u32 PartnerBits(u32 shift)
{
    return (VarGet(VAR_PW_PARTNER_STARTERS) >> shift) & 3;
}

static void SetPartnerBits(u32 shift, u32 value)
{
    VarSet(VAR_PW_PARTNER_STARTERS, (VarGet(VAR_PW_PARTNER_STARTERS) & ~(3 << shift)) | (value << shift));
}

static u16 PartnerSpecies(u32 partner)
{
    return partner == PARTNER_PIKACHU ? SPECIES_PIKACHU_STARTER : SPECIES_EEVEE_STARTER;
}

// Has the player chosen a starter in Kanto (Oak's lab, or Oak's visitor scene)?
static bool32 KantoStarterChosen(void)
{
    return FlagGet(FLAG_PW_VISITOR_STARTER_KANTO)
        || (PW_GetStartRegion() == REGION_KANTO && FlagGet(FLAG_SYS_POKEMON_GET));
}

// special: VAR_0x8004 = the partner chosen (1 Pikachu, 2 Eevee), in the current region's lab
void PW_PartnerStarterChosen(void)
{
    u32 partner = gSpecialVar_0x8004 == PARTNER_PIKACHU ? PARTNER_PIKACHU : PARTNER_EEVEE;

    if (GetCurrentRegion() == REGION_JOHTO)
    {
        SetPartnerBits(JOHTO_SHIFT, partner);
        VarSet(VAR_HNS_STARTER_MON, 1);   // Silver's Feraligatr teams (he steals Totodile)
        if (PartnerBits(BLUE_SHIFT) == PARTNER_NONE_ && !KantoStarterChosen())
            SetPartnerBits(BLUE_SHIFT, PARTNER_EEVEE);
    }
    else
    {
        SetPartnerBits(KANTO_SHIFT, partner);
        SetPartnerBits(BLUE_SHIFT, partner == PARTNER_PIKACHU ? PARTNER_EEVEE : PARTNER_PIKACHU);
        VarSet(VAR_KT_STARTER_MON, 2);    // Blue's Squirtle teams, his partner swapped in
    }
}

// specialvar: the player's partner from this region's professor (0 none, 1 Pikachu, 2 Eevee)
u16 PW_GetPartnerStarter(void)
{
    return PartnerBits(GetCurrentRegion() == REGION_JOHTO ? JOHTO_SHIFT : KANTO_SHIFT);
}

// Blue's starter: BLUE_LINE_*
enum { BLUE_LINE_BULBASAUR, BLUE_LINE_CHARMANDER, BLUE_LINE_SQUIRTLE, BLUE_LINE_PIKACHU, BLUE_LINE_EEVEE };

static u32 BlueStarterLine(void)
{
    switch (PartnerBits(BLUE_SHIFT))
    {
    case PARTNER_PIKACHU: return BLUE_LINE_PIKACHU;
    case PARTNER_EEVEE:   return BLUE_LINE_EEVEE;
    }
    if (!KantoStarterChosen())
        return BLUE_LINE_SQUIRTLE;
    switch (VarGet(VAR_KT_STARTER_MON))   // FireRed: Blue takes the one strong against the player's
    {
    case 1:  return BLUE_LINE_BULBASAUR;   // the player took Squirtle
    case 2:  return BLUE_LINE_SQUIRTLE;    // Charmander
    default: return BLUE_LINE_CHARMANDER;  // Bulbasaur
    }
}

// The Shadow story's Blue partner: PARTNER_PW_SHADOW_BLUE_* (a partner Pokémon is swapped into the Blastoise one)
u32 PW_BluePartnerTrainer(void)
{
    switch (BlueStarterLine())
    {
    case BLUE_LINE_BULBASAUR:  return PARTNER_PW_SHADOW_BLUE_VENUSAUR;
    case BLUE_LINE_CHARMANDER: return PARTNER_PW_SHADOW_BLUE_CHARIZARD;
    default:                   return PARTNER_PW_SHADOW_BLUE_BLASTOISE;
    }
}

static const u16 sKantoLines[3][3] =
{
    [BLUE_LINE_BULBASAUR]  = {SPECIES_BULBASAUR,  SPECIES_IVYSAUR,    SPECIES_VENUSAUR},
    [BLUE_LINE_CHARMANDER] = {SPECIES_CHARMANDER, SPECIES_CHARMELEON, SPECIES_CHARIZARD},
    [BLUE_LINE_SQUIRTLE]   = {SPECIES_SQUIRTLE,   SPECIES_WARTORTLE,  SPECIES_BLASTOISE},
};

// Blue's battles: FireRed's rival and Champion teams (by his starter), and the Shadow story's partner
static bool32 IsBlueTrainer(u16 trainerId, const struct Trainer *trainer)
{
    static const u16 sBlue[] =
    {
        TRAINER_RIVAL_OAKS_LAB_BULBASAUR, TRAINER_RIVAL_OAKS_LAB_CHARMANDER, TRAINER_RIVAL_OAKS_LAB_SQUIRTLE,
        TRAINER_RIVAL_ROUTE22_EARLY_BULBASAUR, TRAINER_RIVAL_ROUTE22_EARLY_CHARMANDER, TRAINER_RIVAL_ROUTE22_EARLY_SQUIRTLE,
        TRAINER_RIVAL_CERULEAN_BULBASAUR, TRAINER_RIVAL_CERULEAN_CHARMANDER, TRAINER_RIVAL_CERULEAN_SQUIRTLE,
        TRAINER_RIVAL_SS_ANNE_BULBASAUR, TRAINER_RIVAL_SS_ANNE_CHARMANDER, TRAINER_RIVAL_SS_ANNE_SQUIRTLE,
        TRAINER_RIVAL_POKEMON_TOWER_BULBASAUR, TRAINER_RIVAL_POKEMON_TOWER_CHARMANDER, TRAINER_RIVAL_POKEMON_TOWER_SQUIRTLE,
        TRAINER_RIVAL_SILPH_BULBASAUR, TRAINER_RIVAL_SILPH_CHARMANDER, TRAINER_RIVAL_SILPH_SQUIRTLE,
        TRAINER_RIVAL_ROUTE22_LATE_BULBASAUR, TRAINER_RIVAL_ROUTE22_LATE_CHARMANDER, TRAINER_RIVAL_ROUTE22_LATE_SQUIRTLE,
        TRAINER_CHAMPION_FIRST_BULBASAUR, TRAINER_CHAMPION_FIRST_CHARMANDER, TRAINER_CHAMPION_FIRST_SQUIRTLE,
        TRAINER_CHAMPION_REMATCH_BULBASAUR, TRAINER_CHAMPION_REMATCH_CHARMANDER, TRAINER_CHAMPION_REMATCH_SQUIRTLE,
        TRAINER_PARTNER(PARTNER_PW_SHADOW_BLUE_VENUSAUR), TRAINER_PARTNER(PARTNER_PW_SHADOW_BLUE_CHARIZARD),
        TRAINER_PARTNER(PARTNER_PW_SHADOW_BLUE_BLASTOISE),
    };
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBlue); i++)
        if (sBlue[i] == trainerId || (trainer != NULL && GetTrainerStructFromId(sBlue[i]) == trainer))
            return TRUE;
    return FALSE;
}

static void SwapMon(struct Pokemon *mon, u16 species)
{
    u32 level = GetMonData(mon, MON_DATA_LEVEL), exp, hp, i;
    u8 name[POKEMON_NAME_LENGTH + 1];
    u16 none = MOVE_NONE;

    GetMonData(mon, MON_DATA_NICKNAME, name);
    if (StringCompare(name, GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES))) == 0)
        SetMonData(mon, MON_DATA_NICKNAME, GetSpeciesName(species));
    SetMonData(mon, MON_DATA_SPECIES, &species);
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
    for (i = 0; i < MAX_MON_MOVES; i++)   // its own moves (the starter's were set for that starter)
        SetMonData(mon, MON_DATA_MOVE1 + i, &none);
    GiveMonInitialMoveset(mon);
    hp = GetMonData(mon, MON_DATA_MAX_HP);
    SetMonData(mon, MON_DATA_HP, &hp);
}

// After a party is built (CreateNPCTrainerPartyFromTrainer, FillPartnerParty): Blue's starter line follows
// BlueStarterLine, whichever team the battle's script picked
void PW_SwapBlueStarter(u16 trainerId, const struct Trainer *trainer, struct Pokemon *party, u32 count)
{
    u32 line, i, l, stage;

    if (!IsBlueTrainer(trainerId, trainer))
        return;
    line = BlueStarterLine();
    for (i = 0; i < count; i++)
    {
        u16 species = GetMonData(&party[i], MON_DATA_SPECIES);
        for (l = 0; l < 3; l++)
            for (stage = 0; stage < 3; stage++)
                if (sKantoLines[l][stage] == species && l != line)
                {
                    if (line == BLUE_LINE_PIKACHU)
                        SwapMon(&party[i], SPECIES_PIKACHU_STARTER);
                    else if (line == BLUE_LINE_EEVEE)
                        SwapMon(&party[i], SPECIES_EEVEE_STARTER);
                    else
                        SwapMon(&party[i], sKantoLines[line][stage]);
                    l = 3;
                    break;
                }
    }
}
