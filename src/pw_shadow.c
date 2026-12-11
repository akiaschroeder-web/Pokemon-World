// Pokémon World: the Shadow Pokémon story (data/scripts/pw_shadow.inc; its text is pw_shadow_text.inc, made by
// tools/pokemon_world/shadow_script). Emma and Mable at One Island's Pokémon Center, Mable's board of
// Investigation Hot Spots (ten per region, the 10th the Boss Encounter), and each mission's people and battles.
#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "battle_util.h"
#include "event_data.h"
#include "follower_npc.h"
#include "item.h"
#include "list_menu.h"
#include "malloc.h"
#include "menu.h"
#include "pokemon_world.h"
#include "script_menu.h"
#include "shadow_pokemon.h"
#include "string_util.h"
#include "text.h"
#include "window.h"
#include "constants/battle_frontier.h"
#include "constants/items.h"
#include "constants/opponents.h"
#include "constants/pw_shadow.h"
#include "constants/vars.h"

// the text (data/scripts/pw_shadow_text.inc)
extern const u8 PW_Text_ShadowK1_WesSpot[];
extern const u8 PW_Text_ShadowK1_MichaelSpot[];
extern const u8 PW_Text_ShadowK1_WesCatch[];
extern const u8 PW_Text_ShadowK1_MichaelCatch[];
extern const u8 PW_Text_ShadowK1_GotSnagArm[];
extern const u8 PW_Text_ShadowK1_WesExplain[];
extern const u8 PW_Text_ShadowK1_MichaelExplain[];
extern const u8 PW_Text_ShadowK1_WesHave[];
extern const u8 PW_Text_ShadowK1_MichaelHave[];
extern const u8 PW_Text_ShadowK1_WesGood[];
extern const u8 PW_Text_ShadowK1_MichaelGood[];

// ---------------------------------------------------------------------------------------------
// The missions

struct ShadowMission
{
    const u8 *place;
    const u8 *what;     // the case, for the board's panel (lines of at most ~22 characters)
    const u8 *meet;     // where Emma waits
    u16 bp;
    u16 item;
    u8 count;
    bool8 built;        // in the game yet (the rest show "No leads yet")
};

static const struct ShadowMission sMissions[SHADOW_REGIONS][SHADOW_MISSIONS] =
{
    [SHADOW_REGION_KANTO] =
    {
        {COMPOUND_STRING("Three Island"), COMPOUND_STRING("Strange Pokémon near\nthe island. Probably\nnothing."),
         COMPOUND_STRING("North of town"), 5, ITEM_SHADOW_BALL, 3, TRUE},
        {COMPOUND_STRING("Two Island"), COMPOUND_STRING("Kids were given free\nPokémon, and they've\nturned mean."),
         COMPOUND_STRING("Lostelle's house"), 8, ITEM_SOOTHE_BELL, 1, FALSE},
        {COMPOUND_STRING("Four Island"), COMPOUND_STRING("Shadow Pokémon among\nIcefall Cave's wild\nPokémon."),
         COMPOUND_STRING("Lorelei's house"), 10, ITEM_NEVER_MELT_ICE, 1, FALSE},
        {COMPOUND_STRING("Five Island"), COMPOUND_STRING("The old Rocket\nWarehouse has its\nlights on again."),
         COMPOUND_STRING("Five Isle Meadow"), 12, ITEM_MAX_REVIVE, 2, FALSE},
        {COMPOUND_STRING("Celadon City"), COMPOUND_STRING("The Game Corner's\nhideout has been\nreopened."),
         COMPOUND_STRING("The Game Corner"), 15, ITEM_AMULET_COIN, 1, FALSE},
        {COMPOUND_STRING("Lavender Town"), COMPOUND_STRING("Something dark is\nstirring around\nLavender."),
         COMPOUND_STRING("Lavender Town"), 15, ITEM_CLEANSE_TAG, 1, FALSE},
        {COMPOUND_STRING("Fuchsia City"), COMPOUND_STRING("Pokémon are vanishing\nfrom the Safari Zone."),
         COMPOUND_STRING("Safari Zone gate"), 18, ITEM_ABILITY_CAPSULE, 1, FALSE},
        {COMPOUND_STRING("Saffron City"), COMPOUND_STRING("Someone is moving\nShadow Pokémon\nthrough Saffron."),
         COMPOUND_STRING("Saffron City"), 20, ITEM_ABILITY_PATCH, 1, FALSE},
        {COMPOUND_STRING("Cinnabar Island"), COMPOUND_STRING("Revived fossils are\nbeing made into\nShadow Pokémon."),
         COMPOUND_STRING("Cinnabar Island"), 25, ITEM_GOLD_BOTTLE_CAP, 1, FALSE},
        {COMPOUND_STRING("Pallet Town"), COMPOUND_STRING("Cipher is going\nafter Professor Oak."),
         COMPOUND_STRING("Route 1"), 50, ITEM_MASTER_BALL, 1, FALSE},
    },
};

static const u8 *const sRegionNames[SHADOW_REGIONS] =
{
    COMPOUND_STRING("Kanto"), COMPOUND_STRING("Johto"), COMPOUND_STRING("Hoenn"), COMPOUND_STRING("Sinnoh"),
    COMPOUND_STRING("Unova"), COMPOUND_STRING("Kalos"), COMPOUND_STRING("Alola"), COMPOUND_STRING("Galar"),
};

// Champion of the region (Kanto: FireRed's League or Johto's, which is at Indigo Plateau too)
static bool32 IsRegionOpen(u32 region)
{
    switch (region)
    {
    case SHADOW_REGION_KANTO:  return PW_IsRegionClear(REGION_KANTO) || PW_IsRegionClear(REGION_JOHTO);
    case SHADOW_REGION_JOHTO:  return PW_IsRegionClear(REGION_JOHTO);
    case SHADOW_REGION_HOENN:  return PW_IsRegionClear(REGION_HOENN);
    case SHADOW_REGION_SINNOH: return PW_IsRegionClear(REGION_SINNOH);
    case SHADOW_REGION_KALOS:  return FlagGet(FLAG_KALOS_LEAGUE_DONE);
    case SHADOW_REGION_ALOLA:  return VarGet(VAR_PW_ALOLA) >= ALOLA_CHAMPION;
    case SHADOW_REGION_GALAR:  return PW_IsRegionClear(REGION_GALAR);
    default:                   return FALSE;   // Unova: no missions yet
    }
}

static bool32 IsClosed(u32 mission)
{
    return FlagGet(FLAG_SHADOW_REWARD_START + mission);
}

// Its own prerequisites (the region being open aside)
static bool32 PrerequisitesDone(u32 mission)
{
    u32 region = mission / 16, n = mission % 16 + 1, i;

    if (!FlagGet(FLAG_SHADOW_INTRO_DONE))
        return FALSE;
    if (n == SHADOW_MISSIONS)   // the Boss Encounter: after the other nine
    {
        for (i = 0; i < SHADOW_MISSIONS - 1; i++)
            if (!IsClosed(region * 16 + i))
                return FALSE;
        return TRUE;
    }
    switch (mission)
    {
    case SHADOW_K1:
        return VarGet(VAR_MAP_SCENE_THREE_ISLAND) >= 4;     // the bikers driven out
    }
    return TRUE;
}

static u32 GetMissionState(u32 mission)
{
    u32 region = mission / 16, n = mission % 16;
    u32 active = VarGet(VAR_PW_SHADOW_MISSION);

    if (region >= SHADOW_REGIONS || n >= SHADOW_MISSIONS)
        return SHADOW_STATE_NO_LEADS;
    if (FlagGet(FLAG_SHADOW_DONE_START + mission))
        return IsClosed(mission) ? SHADOW_STATE_CLOSED : SHADOW_STATE_DONE;
    if (active == mission + 1)
        return SHADOW_STATE_ACTIVE;
    // Kanto's first mission is open before Kanto is (a Kanto start meets Emma before the League)
    if (!IsRegionOpen(region) && mission != SHADOW_K1)
        return SHADOW_STATE_LOCKED;
    if (!sMissions[region][n].built || !PrerequisitesDone(mission))
        return SHADOW_STATE_NO_LEADS;
    if (active != 0)
        return SHADOW_STATE_BUSY;
    return SHADOW_STATE_OPEN;
}

// specialvar: VAR_0x8004 = the mission
u16 PW_ShadowMissionState(void)
{
    return GetMissionState(gSpecialVar_0x8004);
}

static bool32 IsIntroAvailable(void)
{
    return VarGet(VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F) >= 1;   // after meeting Celio
}

bool8 PW_ShadowVisFlag(u16 id)
{
    switch (id)
    {
    case FLAG_SHADOW_VIS_PC_EMMA:
        return !(IsIntroAvailable() && !FlagGet(FLAG_SHADOW_INTRO_DONE));
    case FLAG_SHADOW_VIS_PC_MABLE:
        return !IsIntroAvailable();
    case FLAG_SHADOW_VIS_K1_EMMA:
    {
        u32 state = GetMissionState(SHADOW_K1);
        return !((state == SHADOW_STATE_OPEN || state == SHADOW_STATE_BUSY || state == SHADOW_STATE_ACTIVE)
                 && !FlagGet(FLAG_SHADOW_K1_AMBUSH) && !PlayerHasFollowerNPC());
    }
    case FLAG_SHADOW_TRIG_K1_AMBUSH:
        return VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_K1 + 1 && !FlagGet(FLAG_SHADOW_K1_AMBUSH)
            && PlayerHasFollowerNPC();
    }
    return TRUE;    // FLAG_SHADOW_VIS_SCENE and the rest: hidden
}

// ---------------------------------------------------------------------------------------------
// Strings and branches

static bool32 IsPlayerWes(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_WES;
}

// STR_VAR_1 = the region the player is Champion of ({HOME}): the start region if Champion there, else the first;
// STR_VAR_2 = Wes, or Michael if the player is Wes ({WES}). VAR_RESULT = TRUE if Champion anywhere.
void PW_ShadowBufferStrings(void)
{
    static const u8 sRegions[] = {REGION_KANTO, REGION_JOHTO, REGION_HOENN, REGION_SINNOH, REGION_UNOVA,
                                  REGION_KALOS, REGION_ALOLA, REGION_GALAR};
    u32 i, home = SHADOW_REGIONS, start = PW_GetStartRegion();

    for (i = 0; i < SHADOW_REGIONS; i++)
    {
        bool32 champion = (sRegions[i] == REGION_KANTO) ? PW_IsRegionClear(REGION_KANTO) : IsRegionOpen(i);
        if (!champion)
            continue;
        if (home == SHADOW_REGIONS || sRegions[i] == start)
            home = i;
    }
    StringCopy(gStringVar1, home < SHADOW_REGIONS ? sRegionNames[home] : sRegionNames[SHADOW_REGION_KANTO]);
    StringCopy(gStringVar2, IsPlayerWes() ? COMPOUND_STRING("Michael") : COMPOUND_STRING("Wes"));
    gSpecialVar_Result = (home < SHADOW_REGIONS);
}

// specialvar: has the player met Looker (Sinnoh's Eterna City)?
u16 PW_ShadowMetLooker(void)
{
    return FlagGet(FLAG_SN_ETERNA_LOOKER_MET);
}

// specialvar: is the player Wes (Michael comes instead)?
u16 PW_ShadowIsPlayerWes(void)
{
    return IsPlayerWes();
}

// special: VAR_0x8004 = the mission, finished (Emma has said goodbye)
void PW_ShadowFinishMission(void)
{
    FlagSet(FLAG_SHADOW_DONE_START + gSpecialVar_0x8004);
    VarSet(VAR_PW_SHADOW_MISSION, 0);
    VarSet(VAR_PW_SHADOW_STEP, SHADOW_STEP_NONE);
}

// ---------------------------------------------------------------------------------------------
// Mable's board: a list of regions (collapsible) and their missions, with a panel on the right

#define BOARD_EXPANDED  gSpecialVar_0x8004   // bit per region

static void PushRow(const u8 *text, s32 id)
{
    struct ListMenuItem item;
    u8 *name = Alloc(32);

    StringCopy(name, text);
    item.name = name;
    item.id = id;
    MultichoiceDynamic_PushElement(item);
}

// special: build the board's rows for dynmultistack (VAR_0x8004 = the expanded regions)
void PW_ShadowBoardBuild(void)
{
    u32 r, n;
    u8 text[32];

    MultichoiceDynamic_InitStack(SHADOW_REGIONS * (SHADOW_MISSIONS + 1));
    for (r = 0; r < SHADOW_REGIONS; r++)
    {
        bool32 open = IsRegionOpen(r) || r == SHADOW_REGION_KANTO;
        bool32 expanded = open && (BOARD_EXPANDED & (1 << r));
        u8 *end = StringCopy(text, !open ? COMPOUND_STRING("  ") : expanded ? COMPOUND_STRING("- ") : COMPOUND_STRING("+ "));
        end = StringCopy(end, sRegionNames[r]);
        if (!open)
            StringCopy(end, COMPOUND_STRING(" (locked)"));
        PushRow(text, SHADOW_BOARD_HEADER + r);
        if (!expanded)
            continue;
        for (n = 0; n < SHADOW_MISSIONS; n++)
        {
            u32 mission = r * 16 + n;
            // before Kanto is open, only its first mission; the Boss Encounter is ??? until the other nine
            if (!IsRegionOpen(r) && mission != SHADOW_K1)
                break;
            end = ConvertIntToDecimalStringN(StringCopy(text, COMPOUND_STRING("  ")), n + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
            end = StringCopy(end, COMPOUND_STRING(". "));
            if (n == SHADOW_MISSIONS - 1 && GetMissionState(mission) == SHADOW_STATE_NO_LEADS)
                StringCopy(end, COMPOUND_STRING("???"));
            else
                StringCopy(end, sMissions[r][n].place);
            PushRow(text, SHADOW_BOARD_MISSION + mission);
        }
    }
}

// special: VAR_RESULT = the row picked (dynmultistack) -> VAR_RESULT = SHADOW_BOARD_*, VAR_0x8005 = the row (to
// reopen on), VAR_0x8006 = the mission
void PW_ShadowBoardSelect(void)
{
    u32 row = gSpecialVar_Result;

    if (row == MULTI_B_PRESSED || row < SHADOW_BOARD_HEADER)
    {
        gSpecialVar_Result = SHADOW_BOARD_CLOSE;
        return;
    }
    gSpecialVar_0x8005 = row;
    if (row < SHADOW_BOARD_MISSION)
    {
        u32 r = row - SHADOW_BOARD_HEADER;
        if (!IsRegionOpen(r) && r != SHADOW_REGION_KANTO)
        {
            gSpecialVar_Result = SHADOW_BOARD_LOCKED;
            return;
        }
        BOARD_EXPANDED ^= 1 << r;
        gSpecialVar_Result = SHADOW_BOARD_TOGGLE;
        return;
    }
    gSpecialVar_0x8006 = row - SHADOW_BOARD_MISSION;
    switch (GetMissionState(gSpecialVar_0x8006))
    {
    case SHADOW_STATE_OPEN:
    case SHADOW_STATE_ACTIVE:  gSpecialVar_Result = SHADOW_BOARD_OPEN; break;
    case SHADOW_STATE_BUSY:    gSpecialVar_Result = SHADOW_BOARD_BUSY; break;
    case SHADOW_STATE_DONE:    gSpecialVar_Result = SHADOW_BOARD_COLLECT; break;
    case SHADOW_STATE_CLOSED:  gSpecialVar_Result = SHADOW_BOARD_CLOSED; break;
    case SHADOW_STATE_LOCKED:  gSpecialVar_Result = SHADOW_BOARD_LOCKED; break;
    default:                   gSpecialVar_Result = SHADOW_BOARD_NO_LEADS; break;
    }
}

// special: VAR_0x8006 = the mission -> VAR_0x8008 the mission, VAR_0x8006 its item, VAR_0x8007 how many
void PW_ShadowRewardInfo(void)
{
    const struct ShadowMission *m = &sMissions[gSpecialVar_0x8006 / 16][gSpecialVar_0x8006 % 16];

    gSpecialVar_0x8008 = gSpecialVar_0x8006;
    gSpecialVar_0x8006 = m->item;
    gSpecialVar_0x8007 = m->count;
}

// special: VAR_0x8008 = the mission, its item given: the BP (STR_VAR_3) and "collected"
void PW_ShadowRewardCollected(void)
{
    const struct ShadowMission *m = &sMissions[gSpecialVar_0x8008 / 16][gSpecialVar_0x8008 % 16];
    u32 bp = gSaveBlock2Ptr->frontier.battlePoints + m->bp;

    gSaveBlock2Ptr->frontier.battlePoints = min(bp, MAX_BATTLE_FRONTIER_POINTS);
    ConvertIntToDecimalStringN(gStringVar3, m->bp, STR_CONV_MODE_LEFT_ALIGN, 3);
    FlagSet(FLAG_SHADOW_REWARD_START + gSpecialVar_0x8008);
}

// the panel (dynmultistack's DYN_MULTICHOICE_CB_SHADOW_BOARD)
static EWRAM_DATA u8 sPanelWindowId = 0;

void PW_ShadowBoard_OnInit(struct DynamicListMenuEventArgs *eventArgs)
{
    struct WindowTemplate *list = &gWindows[eventArgs->windowId].window;
    u32 left = list->tilemapLeft + list->width + 2;
    struct WindowTemplate template = CreateWindowTemplate(0, left, list->tilemapTop, 28 - left, 12, 15,
                                                          list->baseBlock + list->width * list->height);

    sPanelWindowId = AddWindow(&template);
    SetStandardWindowBorderStyle(sPanelWindowId, FALSE);
    FillWindowPixelBuffer(sPanelWindowId, PIXEL_FILL(1));
    CopyWindowToVram(sPanelWindowId, COPYWIN_FULL);
}

static const u8 *const sStateNames[] =
{
    [SHADOW_STATE_NO_LEADS] = COMPOUND_STRING("No leads yet"),
    [SHADOW_STATE_OPEN]     = COMPOUND_STRING("Open"),
    [SHADOW_STATE_ACTIVE]   = COMPOUND_STRING("In progress"),
    [SHADOW_STATE_DONE]     = COMPOUND_STRING("Done - reward waiting"),
    [SHADOW_STATE_CLOSED]   = COMPOUND_STRING("Closed"),
    [SHADOW_STATE_LOCKED]   = COMPOUND_STRING("Locked"),
    [SHADOW_STATE_BUSY]     = COMPOUND_STRING("Open"),
};

void PW_ShadowBoard_OnSelectionChanged(struct DynamicListMenuEventArgs *eventArgs)
{
    u8 text[200];
    u8 *end = text;
    s32 row = eventArgs->selectedItem;

    FillWindowPixelBuffer(sPanelWindowId, PIXEL_FILL(1));
    if (row >= SHADOW_BOARD_MISSION)
    {
        u32 mission = row - SHADOW_BOARD_MISSION, state = GetMissionState(mission);
        const struct ShadowMission *m = &sMissions[mission / 16][mission % 16];

        if (mission % 16 == SHADOW_MISSIONS - 1 && state == SHADOW_STATE_NO_LEADS)
        {
            end = StringCopy(end, COMPOUND_STRING("Boss Encounter\nFinish the other\nnine first."));
        }
        else
        {
            end = StringCopy(end, m->place);
            end = StringCopy(end, COMPOUND_STRING("\n"));
            end = StringCopy(end, m->what);
            end = StringCopy(end, COMPOUND_STRING("\nMeet Emma: "));
            end = StringCopy(end, m->meet);
            end = StringCopy(end, COMPOUND_STRING("\nReward: "));
            end = ConvertIntToDecimalStringN(end, m->bp, STR_CONV_MODE_LEFT_ALIGN, 3);
            end = StringCopy(end, COMPOUND_STRING(" BP, "));
            end = CopyItemNameHandlePlural(m->item, end, m->count);
            if (m->count > 1)
            {
                end = StringCopy(end, COMPOUND_STRING(" x"));
                end = ConvertIntToDecimalStringN(end, m->count, STR_CONV_MODE_LEFT_ALIGN, 2);
            }
            end = StringCopy(end, COMPOUND_STRING("\n"));
            StringCopy(end, sStateNames[state]);
        }
    }
    else
    {
        u32 r = row - SHADOW_BOARD_HEADER;
        end = StringCopy(end, sRegionNames[r]);
        if (r == SHADOW_REGION_KANTO && !IsRegionOpen(r))
            StringCopy(end, COMPOUND_STRING("\nBecome Champion here\nfor more leads."));
        else if (!IsRegionOpen(r))
            StringCopy(end, COMPOUND_STRING("\nBecome Champion here\nto unlock."));
        else
            StringCopy(end, COMPOUND_STRING("\nPress A to show or\nhide its leads."));
    }
    AddTextPrinterParameterized(sPanelWindowId, FONT_SMALL, text, 2, 1, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(sPanelWindowId, COPYWIN_GFX);
}

void PW_ShadowBoard_OnDestroy(struct DynamicListMenuEventArgs *eventArgs)
{
    ClearStdWindowAndFrame(sPanelWindowId, TRUE);
    RemoveWindow(sPanelWindowId);
}

// ---------------------------------------------------------------------------------------------
// In battle: Wes's (or Michael's) lines in Mission 1's first battle, the Shadow tutorial

static EWRAM_DATA const u8 *sTalk[5] = {NULL};
static EWRAM_DATA u8 sTalkPos = 0;
static EWRAM_DATA bool8 sGaveArm = FALSE;

static bool32 IsTutorialBattle(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TRAINER) && TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_K1_R07;
}

static bool32 StartTalk(void)
{
    sTalkPos = 0;
    if (sTalk[0] == NULL)
        return FALSE;
    gBattleStruct->trainerSlideMsg = sTalk[0];
    return TRUE;
}

// before the first turn: "That Teddiursa... It's a Shadow Pokémon."
bool32 PW_ShadowBattleFirstTurn(void)
{
    sGaveArm = FALSE;
    memset(sTalk, 0, sizeof(sTalk));
    if (!IsTutorialBattle())
        return FALSE;
    sTalk[0] = IsPlayerWes() ? PW_Text_ShadowK1_MichaelSpot : PW_Text_ShadowK1_WesSpot;
    return StartTalk();
}

// at the end of a turn: once the Shadow Pokémon is under half its HP, or after three turns (or once it's gone),
// the Snag Arm
bool32 PW_ShadowBattleEndTurn(void)
{
    enum BattlerId battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
    bool32 michael = IsPlayerWes();

    memset(sTalk, 0, sizeof(sTalk));
    if (!IsTutorialBattle() || sGaveArm)
        return FALSE;
    // still fighting the Shadow Pokémon, above half its HP and before the third turn: not yet (if it fainted
    // first, the Snag Arm comes anyway)
    if (IsBattlerAlive(battler) && IsMonShadow(GetBattlerMon(battler))
     && gBattleMons[battler].hp * 2 >= gBattleMons[battler].maxHP && gBattleResults.battleTurnCounter < 3)
        return FALSE;
    sGaveArm = TRUE;
    if (CheckBagHasItem(ITEM_SNAG_ARM, 1))
    {
        sTalk[0] = michael ? PW_Text_ShadowK1_MichaelHave : PW_Text_ShadowK1_WesHave;
    }
    else
    {
        AddBagItem(ITEM_SNAG_ARM, 1);
        FlagSet(FLAG_SHADOW_GOT_SNAG_ARM);
        sTalk[0] = michael ? PW_Text_ShadowK1_MichaelCatch : PW_Text_ShadowK1_WesCatch;
        sTalk[1] = PW_Text_ShadowK1_GotSnagArm;
        sTalk[2] = michael ? PW_Text_ShadowK1_MichaelExplain : PW_Text_ShadowK1_WesExplain;
    }
    return StartTalk();
}

// after a snag: "...Good." / "Nice snag!"
bool32 PW_ShadowBattleAfterSnag(void)
{
    memset(sTalk, 0, sizeof(sTalk));
    if (!IsTutorialBattle())
        return FALSE;
    sTalk[0] = IsPlayerWes() ? PW_Text_ShadowK1_MichaelGood : PW_Text_ShadowK1_WesGood;
    return StartTalk();
}

// the talk's next message (BattleScript_PwShadowTalkRet), or the end
bool32 PW_ShadowBattleTalkNext(void)
{
    if (++sTalkPos >= ARRAY_COUNT(sTalk) || sTalk[sTalkPos] == NULL)
        return FALSE;
    gBattleStruct->trainerSlideMsg = sTalk[sTalkPos];
    return TRUE;
}
