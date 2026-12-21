#include "global.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "item.h"
#include "constants/items.h"
#include "pokemon_world.h"
#include "constants/event_objects.h"
#include "constants/vars.h"
#include "constants/field_move.h"
#include "constants/flags.h"
#include "string_util.h"
#include "regions.h"
#include "bw_script.h"
#include "field_player_avatar.h"
#include "list_menu.h"
#include "malloc.h"
#include "script_menu.h"
#include "constants/trainers.h"
#include "constants/opponents.h"
#include "battle_setup.h"
#include "constants/characters.h"

// Pokémon World: starting region and character designs.

static const u8 sText_Brendan[] = _("BRENDAN");
static const u8 sText_May[] = _("MAY");
static const u8 sText_Lucas[] = _("LUCAS");
static const u8 sText_Dawn[] = _("DAWN");
static const u8 sText_Barry[] = _("BARRY");
static const u8 sText_Ethan[] = _("ETHAN");
static const u8 sText_Kris[] = _("KRIS");
static const u8 sText_Hilbert[] = _("HILBERT");
static const u8 sText_Hilda[] = _("HILDA");
static const u8 sText_Lyra[] = _("LYRA");
static const u8 sText_Nate[] = _("NATE");
static const u8 sText_Rosa[] = _("ROSA");
static const u8 sText_Red[] = _("RED");
static const u8 sText_Leaf[] = _("LEAF");
static const u8 sText_Victor[] = _("VICTOR");
static const u8 sText_Gloria[] = _("GLORIA");
static const u8 sText_Calem[] = _("CALEM");
static const u8 sText_Serena[] = _("SERENA");
static const u8 sText_Paxton[] = _("PAXTON");
static const u8 sText_Harmony[] = _("HARMONY");
static const u8 sText_Elio[] = _("ELIO");
static const u8 sText_Selene[] = _("SELENE");
static const u8 sText_Wes[] = _("WES");
static const u8 sText_Michael[] = _("MICHAEL");
static const u8 sText_Florian[] = _("FLORIAN");
static const u8 sText_Juliana[] = _("JULIANA");

const struct PwDesignInfo gPwDesigns[PW_DESIGN_COUNT] =
{
    [PW_DESIGN_BRENDAN] = { sText_Brendan, MALE,   TRUE,  TRAINER_PIC_BRENDAN },
    [PW_DESIGN_MAY]     = { sText_May,     FEMALE, TRUE,  TRAINER_PIC_MAY },
    [PW_DESIGN_LUCAS]   = { sText_Lucas,   MALE,   TRUE,  TRAINER_PIC_SINNOH_LUCAS },
    [PW_DESIGN_DAWN]    = { sText_Dawn,    FEMALE, TRUE,  TRAINER_PIC_SINNOH_DAWN },
    [PW_DESIGN_BARRY]   = { sText_Barry,   MALE,   FALSE, TRAINER_PIC_SINNOH_BARRY },
    // Heart & Soul's player characters (its Brendan/May redrawn as Ethan and Kris)
    [PW_DESIGN_ETHAN]   = { sText_Ethan,   MALE,   TRUE,  TRAINER_PIC_PW_ETHAN },
    [PW_DESIGN_KRIS]    = { sText_Kris,    FEMALE, TRUE,  TRAINER_PIC_PW_KRIS },
    // Unova's and Johto's other heroes, as Gen 3 style sprites
    [PW_DESIGN_HILBERT] = { sText_Hilbert, MALE,   TRUE,  TRAINER_PIC_PW_HILBERT },
    [PW_DESIGN_HILDA]   = { sText_Hilda,   FEMALE, TRUE,  TRAINER_PIC_PW_HILDA },
    [PW_DESIGN_LYRA]    = { sText_Lyra,    FEMALE, TRUE,  TRAINER_PIC_PW_LYRA },
    [PW_DESIGN_NATE]    = { sText_Nate,    MALE,   TRUE,  TRAINER_PIC_PW_NATE },
    [PW_DESIGN_ROSA]    = { sText_Rosa,    FEMALE, TRUE,  TRAINER_PIC_PW_ROSA },
    // FireRed / LeafGreen's players
    [PW_DESIGN_RED]     = { sText_Red,     MALE,   TRUE,  TRAINER_PIC_RED },
    [PW_DESIGN_LEAF]    = { sText_Leaf,    FEMALE, TRUE,  TRAINER_PIC_LEAF },
    // Galar's players
    [PW_DESIGN_VICTOR]  = { sText_Victor,  MALE,   TRUE,  TRAINER_PIC_PW_VICTOR },
    [PW_DESIGN_GLORIA]  = { sText_Gloria,  FEMALE, TRUE,  TRAINER_PIC_PW_GLORIA },
    // the owner's later heroes: Kalos, Lumiose (Z-A), Alola, Orre, Paldea
    [PW_DESIGN_CALEM]    = { sText_Calem,   MALE,   TRUE,  TRAINER_PIC_PW_CALEM },
    [PW_DESIGN_SERENA]   = { sText_Serena,  FEMALE, TRUE,  TRAINER_PIC_PW_SERENA },
    [PW_DESIGN_PAXTON]   = { sText_Paxton,  MALE,   TRUE,  TRAINER_PIC_PW_PAXTON },
    [PW_DESIGN_HARMONY]  = { sText_Harmony, FEMALE, TRUE,  TRAINER_PIC_PW_HARMONY },
    [PW_DESIGN_ELIO]     = { sText_Elio,    MALE,   TRUE,  TRAINER_PIC_PW_ELIO },
    [PW_DESIGN_SELENE]   = { sText_Selene,  FEMALE, TRUE,  TRAINER_PIC_PW_SELENE },
    [PW_DESIGN_WES]      = { sText_Wes,     MALE,   TRUE,  TRAINER_PIC_PW_WES },
    [PW_DESIGN_MICHAEL]  = { sText_Michael, MALE,   TRUE,  TRAINER_PIC_PW_MICHAEL },
    [PW_DESIGN_FLORIAN]  = { sText_Florian, MALE,   TRUE,  TRAINER_PIC_PW_FLORIAN },
    [PW_DESIGN_JULIANA]  = { sText_Juliana, FEMALE, TRUE,  TRAINER_PIC_PW_JULIANA },
};

// ---------------------------------------------------------------- choices

EWRAM_DATA bool8 gPwSubwayBattle = FALSE;

static EWRAM_DATA struct
{
    u8 region;
    u8 player;
    u8 rival;
    u8 birthMonth;
    u8 birthDay;
} sPending = {0};

void PW_SetPendingChoices(enum Region region, enum PwDesign player, enum PwDesign rival)
{
    sPending.region = region;
    sPending.player = player;
    sPending.rival = rival;
    // The save loaded at the main menu may hold an older game's choice in these vars, and they
    // win over the pending one: clear them (NewGameInitData stores the new choice).
    VarSet(VAR_PW_START_REGION, 0);
    VarSet(VAR_PW_PLAYER_DESIGN, 0);
    VarSet(VAR_PW_RIVAL_DESIGN, 0);
    VarSet(VAR_PW_PLAYER_OUTFIT, 0);
    VarSet(VAR_PW_BIRTHDAY, 0);
}

void PW_SetPendingBirthday(u8 month, u8 day)
{
    sPending.birthMonth = month;
    sPending.birthDay = day;
}

// The player's birthday (Black's Routes 14 and 15 are clear on it, as on the DS owner's birthday there)
bool32 PW_GetBirthday(u8 *month, u8 *day)
{
    u16 v = VarGet(VAR_PW_BIRTHDAY);
    if (v == 0 && sPending.birthMonth != 0)          // still in the intro
        v = sPending.birthMonth * 32 + sPending.birthDay;
    *month = v / 32;
    *day = v % 32;
    return *month >= 1 && *month <= 12 && *day >= 1;
}

// Called at the end of NewGameInitData(), after the save (and its vars) were cleared.
void PW_ApplyPendingChoices(void)
{
    VarSet(VAR_PW_START_REGION, sPending.region);
    VarSet(VAR_PW_PLAYER_DESIGN, sPending.player);
    VarSet(VAR_PW_RIVAL_DESIGN, sPending.rival);
    if (sPending.birthMonth != 0)
        VarSet(VAR_PW_BIRTHDAY, sPending.birthMonth * 32 + sPending.birthDay);
    AddBagItem(ITEM_BADGE_CASE, 1); // every journey starts with the Badge Case
    AddBagItem(ITEM_OUTFIT_CASE, 1);
}

// The vars hold the choice once the game has started; before that (during the
// professor's intro) the pending choice is used.
static u32 GetChoice(u16 var, u8 pending)
{
    u32 value = VarGet(var);
    return value != 0 ? value : pending;
}

// Each region's Hall of Fame sets its own game-clear flag (they had all set Hoenn's, and their own were never set)
u16 PW_GetGameClearFlag(void)
{
    switch (GetCurrentRegion())
    {
    case REGION_SINNOH:
        return FLAG_SN_GAME_CLEAR;
    case REGION_GALAR:
        return FLAG_SWSH_082C;              // FireRed's FLAG_SYS_GAME_CLEAR in SwSh Ultimate Plus's scripts
    case REGION_UNOVA:                      // Black's League, or Black 2's (the map's game)
        return BwScript_IsB2() ? FLAG_PW_UNOVA2_CLEAR : FLAG_PW_UNOVA_CLEAR;
    case REGION_JOHTO:
        return FLAG_HNS_SYS_GAME_CLEAR;
    case REGION_KANTO:                      // Mt. Silver (Heart & Soul's) is Johto's story; FireRed's League is Kanto's
        return IsHnsMapGroup(gSaveBlock1Ptr->location.mapGroup) ? FLAG_HNS_SYS_GAME_CLEAR : FLAG_KT_SYS_GAME_CLEAR;
    default:
        return FLAG_SYS_GAME_CLEAR;
    }
}

// A region's Hall of Fame (Kanto: FireRed's)
bool32 PW_IsRegionClear(enum Region region)
{
    switch (region)
    {
    case REGION_KANTO:  return FlagGet(FLAG_KT_SYS_GAME_CLEAR);
    case REGION_JOHTO:  return FlagGet(FLAG_HNS_SYS_GAME_CLEAR);
    case REGION_HOENN:  return FlagGet(FLAG_SYS_GAME_CLEAR);
    case REGION_SINNOH: return FlagGet(FLAG_SN_GAME_CLEAR);
    case REGION_UNOVA:  return FlagGet(FLAG_PW_UNOVA_CLEAR) || FlagGet(FLAG_PW_UNOVA2_CLEAR);
    case REGION_KALOS:  return FlagGet(FLAG_KALOS_LEAGUE_DONE);
    case REGION_GALAR:  return FlagGet(FLAG_SWSH_082C);
    default:            return FALSE;
    }
}

bool8 PW_IsAnyGameClear(void)
{
    return FlagGet(FLAG_SYS_GAME_CLEAR) || FlagGet(FLAG_SN_GAME_CLEAR) || FlagGet(FLAG_HNS_SYS_GAME_CLEAR)
        || FlagGet(FLAG_KT_SYS_GAME_CLEAR) || FlagGet(FLAG_SWSH_082C)
        || FlagGet(FLAG_PW_UNOVA_CLEAR) || FlagGet(FLAG_PW_UNOVA2_CLEAR) || FlagGet(FLAG_KALOS_LEAGUE_DONE);
}

enum Region PW_GetStartRegion(void)
{
    u32 region = GetChoice(VAR_PW_START_REGION, sPending.region);
    return region != REGION_NONE ? region : REGION_HOENN;
}

enum PwDesign PW_GetPlayerDesign(void)
{
    u32 design = GetChoice(VAR_PW_PLAYER_DESIGN, sPending.player);
    return design < PW_DESIGN_COUNT && gPwDesigns[design].playable ? design : PW_DESIGN_NONE;
}

enum PwDesign PW_GetRivalDesign(void)
{
    u32 design = GetChoice(VAR_PW_RIVAL_DESIGN, sPending.rival);
    return design < PW_DESIGN_COUNT ? design : PW_DESIGN_NONE;
}

// ---------------------------------------------------------------- overworld sprites

enum
{
    PW_STATE_NORMAL,
    PW_STATE_MACH_BIKE,
    PW_STATE_ACRO_BIKE,
    PW_STATE_SURFING,
    PW_STATE_FIELD_MOVE,
    PW_STATE_UNDERWATER,
    PW_STATE_FISHING,
    PW_STATE_WATERING,
    PW_STATE_DECORATING,
    PW_STATE_COUNT
};

#define PW_GFX_SET(prefix)                                   \
    extern const struct ObjectEventGraphicsInfo prefix##Normal;     \
    extern const struct ObjectEventGraphicsInfo prefix##MachBike;   \
    extern const struct ObjectEventGraphicsInfo prefix##AcroBike;   \
    extern const struct ObjectEventGraphicsInfo prefix##Surfing;    \
    extern const struct ObjectEventGraphicsInfo prefix##FieldMove;

#define PW_GFX_SET_PLAYER_EXTRA(prefix)                      \
    extern const struct ObjectEventGraphicsInfo prefix##Underwater; \
    extern const struct ObjectEventGraphicsInfo prefix##Fishing;    \
    extern const struct ObjectEventGraphicsInfo prefix##Watering;   \
    extern const struct ObjectEventGraphicsInfo prefix##Decorating;

PW_GFX_SET(gObjectEventGraphicsInfo_Brendan)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_Brendan)
PW_GFX_SET(gObjectEventGraphicsInfo_May)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_May)
PW_GFX_SET(gObjectEventGraphicsInfo_PwLucas)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwLucas)
PW_GFX_SET(gObjectEventGraphicsInfo_PwDawn)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwDawn)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalBrendan)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalMay)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwLucas)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwDawn)
PW_GFX_SET(gObjectEventGraphicsInfo_PwEthan)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwEthan)
PW_GFX_SET(gObjectEventGraphicsInfo_PwKris)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwKris)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwEthan)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwKris)
PW_GFX_SET(gObjectEventGraphicsInfo_PwHilbert)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwHilbert)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwHilbert)
PW_GFX_SET(gObjectEventGraphicsInfo_PwHilda)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwHilda)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwHilda)
PW_GFX_SET(gObjectEventGraphicsInfo_PwLyra)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwLyra)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwLyra)
PW_GFX_SET(gObjectEventGraphicsInfo_PwNate)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwNate)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwNate)
PW_GFX_SET(gObjectEventGraphicsInfo_PwRosa)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwRosa)
PW_GFX_SET(gObjectEventGraphicsInfo_RivalPwRosa)
PW_GFX_SET(gObjectEventGraphicsInfo_PwRsBrendan)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwRsBrendan)
PW_GFX_SET(gObjectEventGraphicsInfo_PwRsMay)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwRsMay)
PW_GFX_SET(gObjectEventGraphicsInfo_PwOrasBrendan)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwOrasBrendan)
PW_GFX_SET(gObjectEventGraphicsInfo_PwOrasMay)
PW_GFX_SET_PLAYER_EXTRA(gObjectEventGraphicsInfo_PwOrasMay)
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_SinnohBarry;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_RedNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_RedBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_RedSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_RedFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_RedFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwRedAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwRedUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwRedWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwRedDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_GreenNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_GreenBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_GreenSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_GreenFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_GreenFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_Red;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_Leaf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlolaRedDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwClassicRedDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwVictorNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwGloriaNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwCalemNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSerenaNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwPaxtonNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonySurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwHarmonyNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwElioNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwSeleneNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwWesNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwMichaelNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwFlorianNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaDecorating;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwJulianaNpc;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgNormal;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgSurf;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgFieldMove;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgFish;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgAcroBike;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgUnderwater;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgWatering;
extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwLeafLgDecorating;

#define PLAYER_SET(prefix)                               \
    {                                                    \
        [PW_STATE_NORMAL]     = &prefix##Normal,         \
        [PW_STATE_MACH_BIKE]  = &prefix##MachBike,       \
        [PW_STATE_ACRO_BIKE]  = &prefix##AcroBike,       \
        [PW_STATE_SURFING]    = &prefix##Surfing,        \
        [PW_STATE_FIELD_MOVE] = &prefix##FieldMove,      \
        [PW_STATE_UNDERWATER] = &prefix##Underwater,     \
        [PW_STATE_FISHING]    = &prefix##Fishing,        \
        [PW_STATE_WATERING]   = &prefix##Watering,       \
        [PW_STATE_DECORATING] = &prefix##Decorating,     \
    }

// FRLG's own sheets where FRLG draws the pose; tools/pokemon_world/frlg_designs.py's for the rest.
#define FRLG_SET(frlg, pw)                               \
    {                                                    \
        [PW_STATE_NORMAL]     = &frlg##Normal,           \
        [PW_STATE_MACH_BIKE]  = &frlg##Bike,             \
        [PW_STATE_ACRO_BIKE]  = &pw##AcroBike,           \
        [PW_STATE_SURFING]    = &frlg##Surf,             \
        [PW_STATE_FIELD_MOVE] = &frlg##FieldMove,        \
        [PW_STATE_UNDERWATER] = &pw##Underwater,         \
        [PW_STATE_FISHING]    = &frlg##Fish,             \
        [PW_STATE_WATERING]   = &pw##Watering,           \
        [PW_STATE_DECORATING] = &pw##Decorating,         \
    }

// The rival only ever walks, bikes, surfs or uses a field move.
#define RIVAL_SET(prefix)                                \
    {                                                    \
        [PW_STATE_NORMAL]     = &prefix##Normal,         \
        [PW_STATE_MACH_BIKE]  = &prefix##MachBike,       \
        [PW_STATE_ACRO_BIKE]  = &prefix##AcroBike,       \
        [PW_STATE_SURFING]    = &prefix##Surfing,        \
        [PW_STATE_FIELD_MOVE] = &prefix##FieldMove,      \
    }

#define SINGLE_SET(info)                                                         \
    {                                                                            \
        [PW_STATE_NORMAL] = &info, [PW_STATE_MACH_BIKE] = &info,                 \
        [PW_STATE_ACRO_BIKE] = &info, [PW_STATE_SURFING] = &info,                \
        [PW_STATE_FIELD_MOVE] = &info,                                           \
    }

static const struct ObjectEventGraphicsInfo *const sPlayerGfx[PW_DESIGN_COUNT][PW_STATE_COUNT] =
{
    [PW_DESIGN_BRENDAN] = PLAYER_SET(gObjectEventGraphicsInfo_Brendan),
    [PW_DESIGN_MAY]     = PLAYER_SET(gObjectEventGraphicsInfo_May),
    [PW_DESIGN_LUCAS]   = PLAYER_SET(gObjectEventGraphicsInfo_PwLucas),
    [PW_DESIGN_DAWN]    = PLAYER_SET(gObjectEventGraphicsInfo_PwDawn),
    [PW_DESIGN_ETHAN]   = PLAYER_SET(gObjectEventGraphicsInfo_PwEthan),
    [PW_DESIGN_KRIS]    = PLAYER_SET(gObjectEventGraphicsInfo_PwKris),
    [PW_DESIGN_HILBERT] = PLAYER_SET(gObjectEventGraphicsInfo_PwHilbert),
    [PW_DESIGN_HILDA]   = PLAYER_SET(gObjectEventGraphicsInfo_PwHilda),
    [PW_DESIGN_LYRA]    = PLAYER_SET(gObjectEventGraphicsInfo_PwLyra),
    [PW_DESIGN_NATE]    = PLAYER_SET(gObjectEventGraphicsInfo_PwNate),
    [PW_DESIGN_ROSA]    = PLAYER_SET(gObjectEventGraphicsInfo_PwRosa),
    [PW_DESIGN_RED]     = FRLG_SET(gObjectEventGraphicsInfo_Red, gObjectEventGraphicsInfo_PwRed),
    [PW_DESIGN_LEAF]    = FRLG_SET(gObjectEventGraphicsInfo_Green, gObjectEventGraphicsInfo_PwLeaf),
    [PW_DESIGN_VICTOR]  = FRLG_SET(gObjectEventGraphicsInfo_PwVictor, gObjectEventGraphicsInfo_PwVictor),
    [PW_DESIGN_GLORIA]  = FRLG_SET(gObjectEventGraphicsInfo_PwGloria, gObjectEventGraphicsInfo_PwGloria),
    [PW_DESIGN_CALEM]    = FRLG_SET(gObjectEventGraphicsInfo_PwCalem, gObjectEventGraphicsInfo_PwCalem),
    [PW_DESIGN_SERENA]   = FRLG_SET(gObjectEventGraphicsInfo_PwSerena, gObjectEventGraphicsInfo_PwSerena),
    [PW_DESIGN_PAXTON]   = FRLG_SET(gObjectEventGraphicsInfo_PwPaxton, gObjectEventGraphicsInfo_PwPaxton),
    [PW_DESIGN_HARMONY]  = FRLG_SET(gObjectEventGraphicsInfo_PwHarmony, gObjectEventGraphicsInfo_PwHarmony),
    [PW_DESIGN_ELIO]     = FRLG_SET(gObjectEventGraphicsInfo_PwElio, gObjectEventGraphicsInfo_PwElio),
    [PW_DESIGN_SELENE]   = FRLG_SET(gObjectEventGraphicsInfo_PwSelene, gObjectEventGraphicsInfo_PwSelene),
    [PW_DESIGN_WES]      = FRLG_SET(gObjectEventGraphicsInfo_PwWes, gObjectEventGraphicsInfo_PwWes),
    [PW_DESIGN_MICHAEL]  = FRLG_SET(gObjectEventGraphicsInfo_PwMichael, gObjectEventGraphicsInfo_PwMichael),
    [PW_DESIGN_FLORIAN]  = FRLG_SET(gObjectEventGraphicsInfo_PwFlorian, gObjectEventGraphicsInfo_PwFlorian),
    [PW_DESIGN_JULIANA]  = FRLG_SET(gObjectEventGraphicsInfo_PwJuliana, gObjectEventGraphicsInfo_PwJuliana),
};

static const struct ObjectEventGraphicsInfo *const sRivalGfx[PW_DESIGN_COUNT][PW_STATE_COUNT] =
{
    [PW_DESIGN_BRENDAN] = RIVAL_SET(gObjectEventGraphicsInfo_RivalBrendan),
    [PW_DESIGN_MAY]     = RIVAL_SET(gObjectEventGraphicsInfo_RivalMay),
    [PW_DESIGN_LUCAS]   = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwLucas),
    [PW_DESIGN_DAWN]    = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwDawn),
    [PW_DESIGN_BARRY]   = SINGLE_SET(gObjectEventGraphicsInfo_SinnohBarry),
    [PW_DESIGN_ETHAN]   = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwEthan),
    [PW_DESIGN_KRIS]    = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwKris),
    [PW_DESIGN_HILBERT] = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwHilbert),
    [PW_DESIGN_HILDA]   = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwHilda),
    [PW_DESIGN_LYRA]    = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwLyra),
    [PW_DESIGN_NATE]    = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwNate),
    [PW_DESIGN_ROSA]    = RIVAL_SET(gObjectEventGraphicsInfo_RivalPwRosa),
    // as rivals, FRLG's own Red and Leaf (they have their own palettes, apart from the player's)
    [PW_DESIGN_RED]     = SINGLE_SET(gObjectEventGraphicsInfo_Red),
    [PW_DESIGN_LEAF]    = SINGLE_SET(gObjectEventGraphicsInfo_Leaf),
    [PW_DESIGN_VICTOR]  = SINGLE_SET(gObjectEventGraphicsInfo_PwVictorNpc),
    [PW_DESIGN_GLORIA]  = SINGLE_SET(gObjectEventGraphicsInfo_PwGloriaNpc),
    [PW_DESIGN_CALEM]    = SINGLE_SET(gObjectEventGraphicsInfo_PwCalemNpc),
    [PW_DESIGN_SERENA]   = SINGLE_SET(gObjectEventGraphicsInfo_PwSerenaNpc),
    [PW_DESIGN_PAXTON]   = SINGLE_SET(gObjectEventGraphicsInfo_PwPaxtonNpc),
    [PW_DESIGN_HARMONY]  = SINGLE_SET(gObjectEventGraphicsInfo_PwHarmonyNpc),
    [PW_DESIGN_ELIO]     = SINGLE_SET(gObjectEventGraphicsInfo_PwElioNpc),
    [PW_DESIGN_SELENE]   = SINGLE_SET(gObjectEventGraphicsInfo_PwSeleneNpc),
    [PW_DESIGN_WES]      = SINGLE_SET(gObjectEventGraphicsInfo_PwWesNpc),
    [PW_DESIGN_MICHAEL]  = SINGLE_SET(gObjectEventGraphicsInfo_PwMichaelNpc),
    [PW_DESIGN_FLORIAN]  = SINGLE_SET(gObjectEventGraphicsInfo_PwFlorianNpc),
    [PW_DESIGN_JULIANA]  = SINGLE_SET(gObjectEventGraphicsInfo_PwJulianaNpc),
};

// ---------------------------------------------------------------- outfits

struct PwOutfit
{
    enum PwDesign design;
    const u8 *name;
    const struct ObjectEventGraphicsInfo *gfx[PW_STATE_COUNT];
    enum TrainerPicID trainerPic;
};

// VAR_PW_PLAYER_OUTFIT holds an index into this table + 1 (0 = the character's usual look).
// Add to the end only: saves keep the number.
static const struct PwOutfit sPwOutfits[] =
{
    // Ruby and Sapphire's own Brendan and May (from pret/pokeruby)
    {PW_DESIGN_BRENDAN, COMPOUND_STRING("Ruby & Sapphire"), PLAYER_SET(gObjectEventGraphicsInfo_PwRsBrendan), TRAINER_PIC_RS_BRENDAN},
    {PW_DESIGN_MAY,     COMPOUND_STRING("Ruby & Sapphire"), PLAYER_SET(gObjectEventGraphicsInfo_PwRsMay),     TRAINER_PIC_RS_MAY},
    // Omega Ruby and Alpha Sapphire's (the owner's sprite sheets; tools/pokemon_world/oras_outfits.py)
    {PW_DESIGN_BRENDAN, COMPOUND_STRING("ORAS"),            PLAYER_SET(gObjectEventGraphicsInfo_PwOrasBrendan), TRAINER_PIC_PW_ORAS_BRENDAN},
    {PW_DESIGN_MAY,     COMPOUND_STRING("ORAS"),            PLAYER_SET(gObjectEventGraphicsInfo_PwOrasMay),     TRAINER_PIC_PW_ORAS_MAY},
    // Red in Alola (the owner's walking sheet, on Red's own sheets; tools/pokemon_world/frlg_designs.py).
    // Battle pictures hand-drawn on FireRed Red's (graphics/trainers/{front,back}_pics/red_alola.png).
    {PW_DESIGN_RED,     COMPOUND_STRING("Alola"),           FRLG_SET(gObjectEventGraphicsInfo_PwAlolaRed, gObjectEventGraphicsInfo_PwAlolaRed), TRAINER_PIC_PW_ALOLA_RED},
    // Classic Red (the owner's sheet, cut into Red's own sheets; tools/pokemon_world/frlg_designs.py).
    // Front picture: Kensuyjin33's remake sprite; back picture from the owner's sheet.
    {PW_DESIGN_RED,     COMPOUND_STRING("Classic"),         FRLG_SET(gObjectEventGraphicsInfo_PwClassicRed, gObjectEventGraphicsInfo_PwClassicRed), TRAINER_PIC_PW_CLASSIC_RED},
    // Green, Leaf's look in Let's Go (on Leaf's own sheets; tools/pokemon_world/frlg_designs.py)
    {PW_DESIGN_LEAF,    COMPOUND_STRING("Let's Go"),        FRLG_SET(gObjectEventGraphicsInfo_PwLeafLg, gObjectEventGraphicsInfo_PwLeafLg), TRAINER_PIC_PW_LEAF_LG},
};

// Old saves have no design: they play as Emerald's Brendan or May.
static enum PwDesign GetOutfitDesign(void)
{
    enum PwDesign design = PW_GetPlayerDesign();
    if (design == PW_DESIGN_NONE)
        design = gSaveBlock2Ptr->playerGender == MALE ? PW_DESIGN_BRENDAN : PW_DESIGN_MAY;
    return design;
}

static const struct PwOutfit *GetWornOutfit(void)
{
    u32 outfit = VarGet(VAR_PW_PLAYER_OUTFIT);
    if (outfit == 0 || outfit > ARRAY_COUNT(sPwOutfits) || sPwOutfits[outfit - 1].design != GetOutfitDesign())
        return NULL;
    return &sPwOutfits[outfit - 1];
}

static u32 CountOutfits(void)
{
    u32 i, count = 1;
    enum PwDesign design = GetOutfitDesign();
    for (i = 0; i < ARRAY_COUNT(sPwOutfits); i++)
    {
        if (sPwOutfits[i].design == design)
            count++;
    }
    return count;
}

void PW_CountOutfits(void)
{
    gSpecialVar_Result = CountOutfits();
}

static void PushOutfitChoice(const u8 *name, u32 id)
{
    struct ListMenuItem item;
    u8 *buffer = Alloc(StringLength(name) + 1); // the menu frees it
    StringCopy(buffer, name);
    item.name = buffer;
    item.id = id;
    MultichoiceDynamic_PushElement(item);
}

void PW_PushOutfitChoices(void)
{
    u32 i;
    enum PwDesign design = GetOutfitDesign();

    PushOutfitChoice(COMPOUND_STRING("Usual"), 0);
    for (i = 0; i < ARRAY_COUNT(sPwOutfits); i++)
    {
        if (sPwOutfits[i].design == design)
            PushOutfitChoice(sPwOutfits[i].name, i + 1);
    }
    gSpecialVar_0x8004 = GetWornOutfit() != NULL ? VarGet(VAR_PW_PLAYER_OUTFIT) : 0;
}

void PW_SetOutfit(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    VarSet(VAR_PW_PLAYER_OUTFIT, gSpecialVar_Result);
    ObjectEventSetGraphicsId(player, player->graphicsId);
    ObjectEventTurn(player, player->facingDirection);
}

enum { ROLE_NONE, ROLE_PLAYER };

static u32 GetRoleAndState(u16 graphicsId, u32 *state)
{
    switch (graphicsId)
    {
    // The player's own sprites (Brendan's for boys, May's for girls).
    case OBJ_EVENT_GFX_BRENDAN_NORMAL:     case OBJ_EVENT_GFX_MAY_NORMAL:     *state = PW_STATE_NORMAL;     return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_MACH_BIKE:  case OBJ_EVENT_GFX_MAY_MACH_BIKE:  *state = PW_STATE_MACH_BIKE;  return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_ACRO_BIKE:  case OBJ_EVENT_GFX_MAY_ACRO_BIKE:  *state = PW_STATE_ACRO_BIKE;  return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_SURFING:    case OBJ_EVENT_GFX_MAY_SURFING:    *state = PW_STATE_SURFING;    return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_FIELD_MOVE: case OBJ_EVENT_GFX_MAY_FIELD_MOVE: *state = PW_STATE_FIELD_MOVE; return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_UNDERWATER: case OBJ_EVENT_GFX_MAY_UNDERWATER: *state = PW_STATE_UNDERWATER; return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_FISHING:    case OBJ_EVENT_GFX_MAY_FISHING:    *state = PW_STATE_FISHING;    return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_WATERING:   case OBJ_EVENT_GFX_MAY_WATERING:   *state = PW_STATE_WATERING;   return ROLE_PLAYER;
    case OBJ_EVENT_GFX_BRENDAN_DECORATING: case OBJ_EVENT_GFX_MAY_DECORATING: *state = PW_STATE_DECORATING; return ROLE_PLAYER;
    // Each region's own rival (Hoenn's May/Brendan, Sinnoh's Barry, ...) keeps its own sprites:
    // the rival chosen at the start is kept for a rival who travels the world (PW_GetWorldRival*).
    default:
        return ROLE_NONE;
    }
}

const struct ObjectEventGraphicsInfo *PW_SubstituteGraphicsInfo(u16 graphicsId, const struct ObjectEventGraphicsInfo *info)
{
    u32 state = PW_STATE_NORMAL;
    const struct ObjectEventGraphicsInfo *swapped = NULL;

    switch (GetRoleAndState(graphicsId, &state))
    {
    case ROLE_PLAYER:
    {
        const struct PwOutfit *outfit = GetWornOutfit();
        swapped = outfit != NULL ? outfit->gfx[state] : NULL;
        if (swapped == NULL)
            swapped = sPlayerGfx[PW_GetPlayerDesign()][state];
        break;
    }
    }
    return swapped != NULL ? swapped : info;
}

// ---------------------------------------------------------------- trainer pictures

enum TrainerPicID PW_GetPlayerTrainerPic(enum TrainerPicID fallback)
{
    enum PwDesign design = PW_GetPlayerDesign();
    const struct PwOutfit *outfit = GetWornOutfit();
    if (outfit != NULL)
        return outfit->trainerPic;
    return design != PW_DESIGN_NONE ? gPwDesigns[design].trainerPic : fallback;
}

// The rival chosen at the start of a new game, for the world-travelling rival to come.
// Each region's story uses its own rival; nothing uses these yet.
const struct ObjectEventGraphicsInfo *PW_GetWorldRivalGraphicsInfo(void)
{
    return sRivalGfx[PW_GetRivalDesign()][PW_STATE_NORMAL];
}

enum TrainerPicID PW_GetWorldRivalTrainerPic(enum TrainerPicID fallback)
{
    enum PwDesign design = PW_GetRivalDesign();
    return design != PW_DESIGN_NONE ? gPwDesigns[design].trainerPic : fallback;
}

const u8 *PW_GetWorldRivalName(void)
{
    enum PwDesign design = PW_GetRivalDesign();
    return design != PW_DESIGN_NONE ? gPwDesigns[design].name : NULL;
}

// ---------------------------------------------------------------- badges

// Regions in the order the Badge Case lists them.
static const u8 sBadgeRegions[] = {REGION_KANTO, REGION_JOHTO, REGION_HOENN, REGION_SINNOH, REGION_UNOVA};

static const u16 sBadgeFlags[][PW_BADGES_PER_REGION] =
{
    [REGION_KANTO] = {FLAG_KANTO_BADGE01_GET, FLAG_KANTO_BADGE02_GET, FLAG_KANTO_BADGE03_GET, FLAG_KANTO_BADGE04_GET,
                      FLAG_KANTO_BADGE05_GET, FLAG_KANTO_BADGE06_GET, FLAG_KANTO_BADGE07_GET, FLAG_KANTO_BADGE08_GET},
    [REGION_JOHTO] = {FLAG_JOHTO_BADGE01_GET, FLAG_JOHTO_BADGE02_GET, FLAG_JOHTO_BADGE03_GET, FLAG_JOHTO_BADGE04_GET,
                      FLAG_JOHTO_BADGE05_GET, FLAG_JOHTO_BADGE06_GET, FLAG_JOHTO_BADGE07_GET, FLAG_JOHTO_BADGE08_GET},
    [REGION_HOENN] = {FLAG_BADGE01_GET, FLAG_BADGE02_GET, FLAG_BADGE03_GET, FLAG_BADGE04_GET,
                      FLAG_BADGE05_GET, FLAG_BADGE06_GET, FLAG_BADGE07_GET, FLAG_BADGE08_GET},
    [REGION_SINNOH] = {FLAG_SINNOH_BADGE01_GET, FLAG_SINNOH_BADGE02_GET, FLAG_SINNOH_BADGE03_GET, FLAG_SINNOH_BADGE04_GET,
                       FLAG_SINNOH_BADGE05_GET, FLAG_SINNOH_BADGE06_GET, FLAG_SINNOH_BADGE07_GET, FLAG_SINNOH_BADGE08_GET},
    [REGION_UNOVA] = {FLAG_UNOVA_BADGE01_GET, FLAG_UNOVA_BADGE02_GET, FLAG_UNOVA_BADGE03_GET, FLAG_UNOVA_BADGE04_GET,
                      FLAG_UNOVA_BADGE05_GET, FLAG_UNOVA_BADGE06_GET, FLAG_UNOVA_BADGE07_GET, FLAG_UNOVA_BADGE08_GET},
};

// Which badge (1-8, 0 = none) in each region lets a field move be used outside battle.
// A move works once you have its badge from any region, so nothing has to be redone.
static const u8 sFieldMoveBadges[][REGION_UNOVA + 1] =
{
    //                          Kanto Johto Hoenn Sinnoh
    [FIELD_MOVE_CUT]       = { [REGION_KANTO] = 2, [REGION_JOHTO] = 2, [REGION_HOENN] = 1, [REGION_SINNOH] = 2 },
    [FIELD_MOVE_FLASH]     = { [REGION_KANTO] = 1, [REGION_JOHTO] = 1, [REGION_HOENN] = 2, [REGION_SINNOH] = 2 },
    [FIELD_MOVE_ROCK_SMASH]= { [REGION_KANTO] = 6, [REGION_JOHTO] = 0, [REGION_HOENN] = 3, [REGION_SINNOH] = 1 },
    [FIELD_MOVE_STRENGTH]  = { [REGION_KANTO] = 4, [REGION_JOHTO] = 3, [REGION_HOENN] = 4, [REGION_SINNOH] = 6 },
    [FIELD_MOVE_SURF]      = { [REGION_KANTO] = 5, [REGION_JOHTO] = 4, [REGION_HOENN] = 5, [REGION_SINNOH] = 5 },
    [FIELD_MOVE_FLY]       = { [REGION_KANTO] = 3, [REGION_JOHTO] = 5, [REGION_HOENN] = 6, [REGION_SINNOH] = 3 },
    [FIELD_MOVE_DIVE]      = { [REGION_KANTO] = 0, [REGION_JOHTO] = 0, [REGION_HOENN] = 7, [REGION_SINNOH] = 0 },
    [FIELD_MOVE_WATERFALL] = { [REGION_KANTO] = 7, [REGION_JOHTO] = 8, [REGION_HOENN] = 8, [REGION_SINNOH] = 8 },
};

// Kalos: the Hyperspace Gyms (the Kalos update, src/pw_kalos.c), in the Kalos order (Bug, Cliff, Rumble, Plant,
// Voltage, Fairy, Psychic, Iceberg): each is the flag set when its leader is beaten (FLAG_KALOS_GYM_AFTER + the
// Gym's place in tools/pokemon_world/kalos_world.py GYMS: Viola, Ramos, Clemont, Korrina, Grant, Olympia,
// Wulfric, Valerie).
static const u8 sKalosBadgeGyms[PW_BADGES_PER_REGION] = {0, 4, 3, 1, 2, 7, 5, 6};

// Galar (the SwSh hack's Gyms set FireRed's badge flags, 0x820-0x827, which aren't in a row here): Milo, Nessa,
// Kabu, Bea or Allister, Opal, Gordie or Melony, Piers, Raihan
static const u16 sGalarBadgeFlags[PW_BADGES_PER_REGION] =
{
    FLAG_SWSH_0820, FLAG_SWSH_0821, FLAG_SWSH_0822, FLAG_SWSH_0823,
    FLAG_SWSH_0824, FLAG_SWSH_0825, FLAG_SWSH_0826, FLAG_SWSH_0827,
};

// Alola: the seven Trial Symbols, one per captain beaten (Normal, Water, Fire, Grass, Electric, Ghost, Fairy)
static const u16 sAlolaCaptains[] =
{
    TRAINER_PW_ALOLA_ILIMA, TRAINER_PW_ALOLA_LANA, TRAINER_PW_ALOLA_KIAWE, TRAINER_PW_ALOLA_MALLOW,
    TRAINER_PW_ALOLA_SOPHOCLES, TRAINER_PW_ALOLA_ACEROLA, TRAINER_PW_ALOLA_MINA,
};

bool32 PW_HasBadge(enum Region region, u32 badgeIndex)
{
    if (badgeIndex >= PW_BADGES_PER_REGION)
        return FALSE;
    if (region == REGION_KALOS)
        return FlagGet(FLAG_KALOS_GYM_AFTER + sKalosBadgeGyms[badgeIndex]);
    if (region == REGION_ALOLA)
        return badgeIndex < ARRAY_COUNT(sAlolaCaptains) && HasTrainerBeenFought(sAlolaCaptains[badgeIndex]);
    if (region == REGION_GALAR)
        return FlagGet(sGalarBadgeFlags[badgeIndex]);
    if (region == REGION_PALDEA)   // Geeta's challenge: graphics/badge_case/paldea.png's order (Bug, Grass, Electric,
    {                              // Water, Normal, Ghost, Psychic, Ice)
        static const u16 sPaldeaBadgeFlags[] = {
            FLAG_PW_PALDEA_BADGE_KATY, FLAG_PW_PALDEA_BADGE_BRASSIUS, FLAG_PW_PALDEA_BADGE_IONO, FLAG_PW_PALDEA_BADGE_KOFU,
            FLAG_PW_PALDEA_BADGE_LARRY, FLAG_PW_PALDEA_BADGE_RYME, FLAG_PW_PALDEA_BADGE_TULIP, FLAG_PW_PALDEA_BADGE_GRUSHA,
        };
        return FlagGet(sPaldeaBadgeFlags[badgeIndex]);
    }
    if (region >= ARRAY_COUNT(sBadgeFlags) || sBadgeFlags[region][0] == 0)
        return FALSE;
    // Unova: Black 2's badge of the same name counts as Black's (Basic, Insect, Bolt, Quake, Jet, Legend; by
    // Black 2's numbers 0, 2, 3, 4, 5, 6 - src/bw_script.c's B2HasBadge)
    if (region == REGION_UNOVA)
    {
        static const s8 sB2OfBlack[PW_BADGES_PER_REGION] = {-1, 0, 2, 3, 4, 5, -1, 6};
        if (sB2OfBlack[badgeIndex] >= 0 && FlagGet(FLAG_UNOVA2_BADGE01_GET + sB2OfBlack[badgeIndex]))
            return TRUE;
    }
    return FlagGet(sBadgeFlags[region][badgeIndex]);
}

// How many badges a region has: 8, but Alola's 7 Trial Symbols
u32 PW_BadgesInRegion(enum Region region)
{
    return region == REGION_ALOLA ? ARRAY_COUNT(sAlolaCaptains) : PW_BADGES_PER_REGION;
}

u32 PW_CountBadges(enum Region region)
{
    u32 i, count = 0;
    for (i = 0; i < PW_BADGES_PER_REGION; i++)
        count += PW_HasBadge(region, i);
    return count;
}

// Obedience follows your best region: 8 badges anywhere and every Pokémon obeys.
u32 PW_GetObedienceBadgeCount(void)
{
    u32 i, best = 0;
    for (i = 0; i < ARRAY_COUNT(sBadgeRegions); i++)
        best = max(best, PW_CountBadges(sBadgeRegions[i]));
    return best;
}

bool32 PW_HasFieldMoveBadge(u32 fieldMove)
{
    u32 i;
    if (fieldMove >= ARRAY_COUNT(sFieldMoveBadges))
        return FALSE;
    for (i = 0; i < ARRAY_COUNT(sBadgeRegions); i++)
    {
        u32 region = sBadgeRegions[i];
        u32 badge = sFieldMoveBadges[fieldMove][region];
        if (badge != 0 && PW_HasBadge(region, badge - 1))
            return TRUE;
    }
    return FALSE;
}

// specials: does the player play as Red / Ethan? (Mt. Silver's Red and Meteor Falls' Ethan step aside
// for Leaf and Kris)
u16 PW_IsPlayerRed(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_RED;
}

u16 PW_IsPlayerEthan(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_ETHAN;
}
