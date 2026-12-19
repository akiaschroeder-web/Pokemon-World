// Pokémon World: Miror B. Once the whole Shadow story is over, he's on one of thirty routes each day
// (tools/pokemon_world/miror_b.py), with two Ludicolo and four Shadow Pokémon of Gens 1-9, picked anew each day.
#include "global.h"
#include "event_data.h"
#include "main.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_extra_save.h"
#include "pw_miror_b.h"
#include "random.h"
#include "script.h"
#include "shadow_pokemon.h"
#include "string_util.h"
#include "battle_setup.h"
#include "constants/battle.h"
#include "constants/form_change_types.h"
#include "constants/map_types.h"
#include "constants/opponents.h"
#include "constants/species.h"

struct MirorPlace
{
    u16 maps[2];        // (one map twice, unless the region has two times)
    const u8 *route;
    const u8 *region;
};

#include "data/pw_miror_b_gen.h"

#define MIROR_LUDICOLO  2
#define MIROR_LEVEL     80

extern const u8 PW_MirorB_EventScript_FirstCall[];
extern const u8 PW_MirorB_Text_Call[];
extern const u8 PW_MirorB_Text_CallDone[];

static EWRAM_DATA u8 sSlotPick[PARTY_SIZE] = {0};   // which of today's Shadow Pokémon (+ 1) each of his party slots holds

static u32 HereMap(void)
{
    return (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
}

// ---------------------------------------------------------------- today's team

// a form that only a battle turns a Pokémon into (Zen Mode, Blade Forme, ...), which no one can have outside of one
static bool32 IsBattleOnlyForm(enum Species species)
{
    const struct FormChange *changes = GetSpeciesFormChanges(species);
    bool32 into = FALSE;
    u32 i;

    // (the Hero Form's change is upon switching out, which is how other forms change back)
    if (species == SPECIES_PALAFIN_HERO || species == SPECIES_CHERRIM_SUNSHINE || species == SPECIES_GRENINJA_ASH
     || species == SPECIES_MIMIKYU_BUSTED || species == SPECIES_CRAMORANT_GULPING || species == SPECIES_CRAMORANT_GORGING)
        return TRUE;
    for (i = 0; changes != NULL && changes[i].method != FORM_CHANGE_TERMINATOR; i++)
    {
        if (changes[i].targetSpecies != species)
            continue;
        switch (changes[i].method)
        {
        case FORM_CHANGE_BATTLE_SWITCH_OUT:
        case FORM_CHANGE_FAINT:
        case FORM_CHANGE_END_BATTLE:
            return FALSE;       // what it changes back to
        case FORM_CHANGE_BATTLE_HP_PERCENT_TURN_END:
        case FORM_CHANGE_BATTLE_HP_PERCENT_SEND_OUT:
        case FORM_CHANGE_BATTLE_HP_PERCENT_DURING_MOVE:
        case FORM_CHANGE_BATTLE_WEATHER:
        case FORM_CHANGE_BATTLE_TURN_END:
        case FORM_CHANGE_BATTLE_BEFORE_MOVE:
        case FORM_CHANGE_BATTLE_BEFORE_MOVE_CATEGORY:
        case FORM_CHANGE_BATTLE_AFTER_MOVE:
        case FORM_CHANGE_BATTLE_BOND:
        case FORM_CHANGE_BATTLE_HIT_BY_CONFUSION_SELF_DMG:
        case FORM_CHANGE_BATTLE_HIT_BY_MOVE_CATEGORY:
        case FORM_CHANGE_BATTLE_TERASTALLIZATION:
        case FORM_CHANGE_BATTLE_SWITCH_IN:
            into = TRUE;
            break;
        default:
            break;
        }
    }
    return into;
}

bool32 PW_MirorBCanHave(enum Species species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];

    switch (species)    // the Paradox Pokémon of Legendary ones
    {
    case SPECIES_WALKING_WAKE:
    case SPECIES_GOUGING_FIRE:
    case SPECIES_RAGING_BOLT:
    case SPECIES_IRON_LEAVES:
    case SPECIES_IRON_BOULDER:
    case SPECIES_IRON_CROWN:
        return FALSE;
    default:
        break;
    }
    return species != SPECIES_NONE && species <= SPECIES_GLIMMORA_MEGA   // (past it are this game's own)
        && IsSpeciesEnabled(species)
        && !info->isRestrictedLegendary && !info->isSubLegendary && !info->isMythical
        && !info->isMegaEvolution && !info->isPrimalReversion && !info->isUltraBurst && !info->isGigantamax
        && !info->isTeraForm && !info->isTotem
        && !IsBattleOnlyForm(species);
}

// any Pokémon, each as likely; then any of its forms
static enum Species PickSpecies(void)
{
    while (TRUE)
    {
        u32 dexNum = 1 + Random() % NATIONAL_DEX_COUNT;
        enum Species base = GET_BASE_SPECIES_ID(NationalPokedexNumToSpecies(dexNum));
        const u16 *forms = GetSpeciesFormTable(base);
        u32 i, count = 0, pick;

        if (forms == NULL)
        {
            if (PW_MirorBCanHave(base))
                return base;
            continue;
        }
        for (i = 0; forms[i] != FORM_SPECIES_END; i++)
            if (PW_MirorBCanHave(forms[i]))
                count++;
        if (count == 0)
            continue;
        pick = Random() % count;
        for (i = 0; forms[i] != FORM_SPECIES_END; i++)
            if (PW_MirorBCanHave(forms[i]) && pick-- == 0)
                return forms[i];
    }
}

// ---------------------------------------------------------------- today's place

static bool32 IsHisMap(u32 place, u32 map)
{
    return sPlaces[place].maps[0] == map || sPlaces[place].maps[1] == map;
}

static void NewDay(u32 place)
{
    struct PwMirorSave *save = &gPwExtraSave.miror;
    u32 i, j;

    save->place = place + 1;
    for (i = 0; i < MIROR_SHADOWS; i++)
    {
        do
        {
            save->species[i] = PickSpecies();
            for (j = 0; j < i && save->species[j] != save->species[i]; j++)
                ;
        } while (j < i);
    }
    FlagSet(FLAG_DAILY_PW_MIROR_B_HERE);
}

// the day's first look for him puts him somewhere else than the last time
static const struct MirorPlace *Today(void)
{
    u32 last = gPwExtraSave.miror.place, place;

    if (!FlagGet(FLAG_DAILY_PW_MIROR_B_HERE) || last == 0 || last > ARRAY_COUNT(sPlaces))
    {
        do
            place = Random() % ARRAY_COUNT(sPlaces);
        while (place + 1 == last);
        NewDay(place);
    }
    return &sPlaces[gPwExtraSave.miror.place - 1];
}

// computed: TRUE where he isn't
bool8 PW_MirorBHidden(void)
{
    if (!gPwExtraSave.miror.called || !PW_FrontierStoryOver())
        return TRUE;
    Today();
    if (FlagGet(FLAG_DAILY_PW_MIROR_B_DONE))
        return TRUE;
    return !IsHisMap(gPwExtraSave.miror.place - 1, HereMap());
}

// ---------------------------------------------------------------- the phone

static void BufferPlace(void)
{
    const struct MirorPlace *place = Today();

    StringCopy(gStringVar1, place->route);
    StringCopy(gStringVar2, place->region);
}

// his only call, the first time the player is outdoors after the story
const u8 *PW_MirorBFrameScript(void)
{
    if (gPwExtraSave.miror.called || !PW_FrontierStoryOver())
        return NULL;
    if (gMapHeader.mapType != MAP_TYPE_TOWN && gMapHeader.mapType != MAP_TYPE_CITY && gMapHeader.mapType != MAP_TYPE_ROUTE)
        return NULL;
    return PW_MirorB_EventScript_FirstCall;
}

void PW_MirorBFirstCall(struct ScriptContext *ctx)
{
    do
    {
        gPwExtraSave.miror.place = 0;
        FlagClear(FLAG_DAILY_PW_MIROR_B_HERE);
        Today();
    } while (IsHisMap(gPwExtraSave.miror.place - 1, HereMap()));   // (not where the phone rings: he'd appear from nowhere)
    BufferPlace();
    gPwExtraSave.miror.called = TRUE;
    // his number (a game from another region may have had no calls yet)
    FlagSet(FLAG_PW_MIROR_B_NUMBER);
    FlagSet(FLAG_SYS_POKENAV_GET);
    FlagSet(FLAG_ADDED_MATCH_CALL_TO_POKENAV);
    FlagSet(FLAG_HAS_MATCH_CALL);
}

// calling him (src/pokenav_match_call_data.c)
void PW_MirorBCallText(u8 *dest)
{
    BufferPlace();
    StringExpandPlaceholders(dest, FlagGet(FLAG_DAILY_PW_MIROR_B_DONE) ? PW_MirorB_Text_CallDone : PW_MirorB_Text_Call);
}

// ---------------------------------------------------------------- the battle

// native: talking to him. He's here, so if midnight has just moved him, he stays for the new day
void PW_MirorBTalk(struct ScriptContext *ctx)
{
    u32 i;

    Today();
    for (i = 0; i < ARRAY_COUNT(sPlaces); i++)
        if (IsHisMap(i, HereMap()))
            gPwExtraSave.miror.place = i + 1;
    gSpecialVar_Result = gPwExtraSave.miror.met;
    gPwExtraSave.miror.met = TRUE;
}

// native: beaten: gone until tomorrow
void PW_MirorBBeaten(struct ScriptContext *ctx)
{
    FlagSet(FLAG_DAILY_PW_MIROR_B_DONE);
}

// after his party is made: the four behind the Ludicolo (without those snagged from him today, in a battle he won)
void PW_MirorBTeam(u32 trainer, struct Pokemon *party, u32 count)
{
    u32 i, slot = MIROR_LUDICOLO, data;

    if (trainer != TRAINER_PW_MIROR_B || count < MIROR_LUDICOLO + MIROR_SHADOWS)
        return;
    Today();
    memset(sSlotPick, 0, sizeof(sSlotPick));
    for (i = 0; i < MIROR_SHADOWS; i++)
    {
        struct Pokemon *mon = &party[slot];
        enum Species species = gPwExtraSave.miror.species[i];

        if (species == SPECIES_NONE)
            continue;
        ZeroMonData(mon);
        CreateMon(mon, species, MIROR_LEVEL, Random32(), OTID_STRUCT_RANDOM_NO_SHINY);
        GiveMonInitialMoveset(mon);
        SetBattleShadowInfo(GetMonData(mon, MON_DATA_PERSONALITY), MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
        data = TYPE_MYSTERY;    // (no Terastallizing, no Dynamax)
        SetMonData(mon, MON_DATA_TERA_TYPE, &data);
        data = BLOCK_AI_DYNAMAX;
        SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
        CalculateMonStats(mon);
        HealPokemon(mon);
        sSlotPick[slot++] = i + 1;
    }
    for (; slot < count; slot++)
        ZeroMonData(&party[slot]);
}

// a Pokémon of his was snagged: it isn't his any more if he's fought again today
void PW_MirorBSnagged(u32 partyIndex)
{
    if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_MIROR_B && partyIndex < PARTY_SIZE && sSlotPick[partyIndex] != 0)
        gPwExtraSave.miror.species[sSlotPick[partyIndex] - 1] = SPECIES_NONE;
}
