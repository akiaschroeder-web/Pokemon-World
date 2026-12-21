// Pokémon World: the Shadow Pokémon story's finale. Cipher Rocket holds the Battle Frontier
// (tools/pokemon_world/frontier_story: the script, the staging and the compiler that writes the scenes;
// data/scripts/pw_frontier.inc, pw_frontier_gen.inc; src/data/pw_frontier_gen.h).
//
// While it's under way, every warp to the island goes to the story's own copy of that map (PwFrontier_*), so the
// normal Battle Frontier, its people and its records stay as they are. The story is in chapters, several under way at
// once, each with its own step counter (gPwExtraSave.frontierSteps): 0 not begun, 1.. the step it's at, past the
// last: done.
#include "global.h"
#include "battle.h"
#include "battle_main.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "battle_message.h"
#include "battle_gimmick.h"
#include "battle_scripts.h"
#include "battle_z_move.h"
#include "battle_ai_main.h"
#include "psycho_armor.h"
#include "battle_setup.h"
#include "battle_transition.h"
#include "battle_util.h"
#include "data.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "fieldmap.h"
#include "follower_npc.h"
#include "item.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "pokemon_world.h"
#include "pw_extra_save.h"
#include "pw_miror_b.h"
#include "pw_frontier.h"
#include "pw_story.h"
#include "random.h"
#include "script.h"
#include "script_menu.h"
#include "safari_zone.h"
#include "script_pokemon_util.h"
#include "shadow_pokemon.h"
#include "string_util.h"
#include "constants/battle_frontier.h"
#include "constants/battle_partner.h"
#include "constants/battle_special.h"
#include "constants/frontier_util.h"
#include "frontier_util.h"
#include "constants/event_objects.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/opponents.h"
#include "constants/pw_frontier.h"
#include "constants/pw_story.h"
#include "constants/pw_shadow.h"
#include "constants/species.h"
#include "constants/vars.h"

STATIC_ASSERT(sizeof(struct BoxPokemon) == sizeof(((struct PwFrontierParty *)0)->mons[0]), FrontierPartyHoldsBoxMons);
STATIC_ASSERT(PWFR_CHAPTERS <= 64, FrontierStepsHoldEveryChapter);

void BattleSetup_StartMultiBattle(void);   // src/battle_setup.c

#define FR_AUTO     (1 << 0)    // the step before warps here
#define FR_ENTER    (1 << 1)    // plays when the player comes onto its map
#define FR_TALK     (1 << 2)
#define FR_TILES    (1 << 3)
#define FR_REWARP   (1 << 4)    // warps even when it's on the same map (everyone back in place)
#define FR_ANYMAP   (1 << 5)    // any of the island's maps will do (it warps to its own)
#define FR_OUTDOORS (1 << 6)    // any town, city or route
#define FR_HOME     (1 << 7)    // the player's own room, wherever they set out from
#define FR_WARP     (1 << 8)    // the step before warps here, but nothing plays by itself
#define FR_EXACT    (1 << 9)    // plays from its own square: the player's put there first

enum { FR_TALK_FIRST, FR_TALK_FOE_FAINT, FR_TALK_FOE_LAST, FR_TALK_FOE_LOW, FR_TALK_ALLY_FAINT, FR_TALK_ALLY_LAST,
       FR_TALK_TURN2, FR_TALK_TURN3, FR_TALK_MINE_FAINT, FR_TALK_OUT, FR_TALK_STEAL, FR_TALK_STOLEN };

struct FrStep { u16 map; u8 x, y, dir; u16 flags; u8 cond; const u8 *script; };
struct FrChapter { const struct FrStep *steps; u8 count, open, close, late; };   // late: also once the story's over
struct FrVis { u8 chapter, lo, hi, cond; bool8 trigger; };
#define FR_VIS_EVER 250     // FrVis hi: "..ever" (frontier_story/build.py)
struct FrTalk { u16 trainer; u8 when, name, variant; u16 species; const u8 *text; };   // species: FR_TALK_OUT's
struct FrMap { u16 from, map, entry; u8 x, y; };     // entry: where a lost battle on it leads

static bool32 IsDone(u32 chapter);
static u32 CountAlive(struct Pokemon *party, u32 *total);
static u32 StepOf(u32 chapter);
static u32 CountKeys(void);

// ---------------------------------------------------------------------------------------------
// What the scenes' conditions ask (tools/pokemon_world/frontier_story/stage/*.txt: open=, when=, if)

#define STARTED     (FlagGet(FLAG_PWFR_STARTED))
#define FINISHED    (FlagGet(FLAG_PWFR_FINISHED))
#define ALOLA       (FlagGet(FLAG_PW_ALOLA_DARK_DONE))          // the Alola story is over
#define KALOS       (FlagGet(FLAG_KALOS_LEAGUE_DONE))           // the Kalos update's
#define HOENN       (PW_GetStartRegion() == REGION_HOENN)       // the player set out from Hoenn
#define SINNOH0     (PW_GetStartRegion() == REGION_SINNOH)      // from Sinnoh: Barry is the rival
#define GALAR0      (PW_GetStartRegion() == REGION_GALAR)       // from Galar: Hop
#define B2FIRST     (!FlagGet(FLAG_PW_UNOVA_CLEAR))             // Black's story never finished: Hugh, not Cheren
#define IS_RED      (IsOther(PWFR_NAME_RED))
#define HISUI       (FlagGet(FLAG_PW_HISUI_DONE))               // Dawn of Hisui
#define KITAKAMI    (FlagGet(FLAG_PW_TERAPAGOS_DONE))           // Ogerpon and Terapagos
#define PALDEA      (FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE))       // the Paldea League in Unova

static bool32 AllRegions(void)
{
    return FlagGet(FLAG_SHADOW_DONE_START + SHADOW_K10) && FlagGet(FLAG_PW_SHADOW_JOHTO_DONE)
        && FlagGet(FLAG_PW_SHADOW_HOENN_DONE) && FlagGet(FLAG_PW_SHADOW_SINNOH_DONE)
        && FlagGet(FLAG_PW_SHADOW_UNOVA_DONE) && FlagGet(FLAG_PW_SHADOW_GALAR_DONE);
}

static bool32 IsPlayer(u32 a, u32 b)
{
    return PW_GetPlayerDesign() == a || PW_GetPlayerDesign() == b;
}

// TRUE: the second of the two (Michael, if the player is Wes)
static bool32 IsOther(u32 name)
{
    switch (name)
    {
    case PWFR_NAME_WES:    return PW_GetPlayerDesign() == PW_DESIGN_WES;
    case PWFR_NAME_RED:    return PW_GetPlayerDesign() == PW_DESIGN_RED;
    case PWFR_NAME_TAUNIE: return gSaveBlock2Ptr->playerGender == FEMALE;
    case PWFR_NAME_PAXTON: return PW_GetPlayerDesign() == PW_DESIGN_PAXTON;
    case PWFR_NAME_LUCAS:  return PW_GetPlayerDesign() == PW_DESIGN_LUCAS
                               || (PW_GetPlayerDesign() != PW_DESIGN_DAWN && gSaveBlock2Ptr->playerGender == MALE);
    case PWFR_NAME_RIVAL:  return gSaveBlock2Ptr->playerGender == FEMALE;
    }
    return FALSE;
}

static EWRAM_DATA bool8 sSnagged = FALSE;   // something was snagged in the last battle
#define PARTY_N     (CalculatePlayerPartyCount())
#define SNAGGED     (sSnagged)
// the lead Pokémon is fond of the player (the Battle Palace)
#define FOND        (GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_FRIENDSHIP) >= 150)
static bool32 UNUSED WES(void) { return IsOther(PWFR_NAME_WES); }

#include "data/pw_frontier_trainers.h"
#include "data/pw_frontier_gen.h"

static bool32 Cond(u32 id)
{
    return id == 0 || FrontierCond(id);
}

bool32 PW_FrontierActive(void)
{
    return STARTED && !FINISHED;
}

static u32 CountKeys(void)
{
    u32 i, n = 0;

    for (i = 0; i < 6; i++)
        n += FlagGet(FLAG_PWFR_KEY_START + i);
    return n;
}

static u32 StepOf(u32 chapter)
{
    const struct FrChapter *c = &sChapters[chapter];
    u32 step = gPwExtraSave.frontierSteps[chapter];

    if (FINISHED && !c->late && step <= c->count)
        return 0;

    if (step == 0)
    {
        if (!Cond(c->open))
            return 0;
        step = 1;
    }
    if (step <= c->count && c->close != 0 && Cond(c->close))
        return 0;
    while (step <= c->count && !Cond(c->steps[step - 1].cond))
        step++;
    return step;
}

static bool32 IsDone(u32 chapter)
{
    return StepOf(chapter) > sChapters[chapter].count;
}

static const struct FrMap *StoryMap(u32 map)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(sMaps); i++)
        if (sMaps[i].map == map)
            return &sMaps[i];
    return NULL;
}

static u32 HereMap(void)
{
    return ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
}

bool32 PW_FrontierOnStoryMap(void)
{
    return StoryMap(HereMap()) != NULL;
}

// once the story's over: a Lounge whose scene the player hasn't seen is still the story's
static bool32 SceneLeft(u32 map)
{
    u32 i, step;

    if (!FINISHED)
        return FALSE;
    for (i = 0; i < PWFR_CHAPTERS; i++)
    {
        step = StepOf(i);
        if (step >= 1 && step <= sChapters[i].count && sChapters[i].steps[step - 1].map == map)
            return TRUE;
    }
    return FALSE;
}

// KantoTimeSkip_RedirectWarp: to the island -> to the story's copy of it (and back, once it's over)
bool32 PW_FrontierRedirectWarp(struct WarpData *warp)
{
    u32 i, to = ((u8)warp->mapGroup << 8) | (u8)warp->mapNum;
    bool32 under = PW_FrontierActive();

    for (i = 0; i < ARRAY_COUNT(sMaps); i++)
    {
        bool32 active = under || SceneLeft(sMaps[i].map);
        u32 from = active ? sMaps[i].from : sMaps[i].map, dest = active ? sMaps[i].map : sMaps[i].from;
        if (from != to || sMaps[i].from == 0xFFFF)
            continue;
        warp->mapGroup = dest >> 8;
        warp->mapNum = dest & 0xFF;
        return TRUE;
    }
    return FALSE;
}

// a battle lost on the story's maps: back to the facility's door (src/overworld.c)
bool32 PW_FrontierWhiteoutWarp(struct WarpData *warp)
{
    const struct FrMap *m = StoryMap(HereMap());

    if (m == NULL || !PW_FrontierActive())
        return FALSE;
    if (warp != NULL)
    {
        warp->mapGroup = m->entry >> 8;
        warp->mapNum = m->entry & 0xFF;
        warp->warpId = WARP_ID_NONE;
        warp->x = m->x;
        warp->y = m->y;
    }
    return TRUE;
}

static void SetVariantGraphics(void)
{
    static const u16 sSilvers[] = {SPECIES_TYPHLOSION, SPECIES_FERALIGATR, SPECIES_MEGANIUM};
    u32 species = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES);

    // Silver's partner, and the player's own lead
    VarSet(VAR_OBJ_GFX_ID_6, OBJ_EVENT_GFX_SPECIES(NONE) + sSilvers[PW_ShadowSilverStarter()]);
    VarSet(VAR_OBJ_GFX_ID_7, OBJ_EVENT_GFX_SPECIES(NONE) + (species == SPECIES_NONE ? SPECIES_PIKACHU : species));
    VarSet(VAR_OBJ_GFX_ID_0, IsOther(PWFR_NAME_WES) ? OBJ_EVENT_GFX_PW_SHADOW_MICHAEL_NPC : OBJ_EVENT_GFX_PW_SHADOW_WES_NPC);
    VarSet(VAR_OBJ_GFX_ID_1, IsOther(PWFR_NAME_RED) ? OBJ_EVENT_GFX_LEAF : OBJ_EVENT_GFX_RED);
    VarSet(VAR_OBJ_GFX_ID_2, IsOther(PWFR_NAME_TAUNIE) ? OBJ_EVENT_GFX_PW_KALOS_URBAIN : OBJ_EVENT_GFX_PW_KALOS_TAUNIE);
    VarSet(VAR_OBJ_GFX_ID_3, IsOther(PWFR_NAME_PAXTON) ? OBJ_EVENT_GFX_PW_KALOS_HARMONY_NPC : OBJ_EVENT_GFX_PW_KALOS_PAXTON_NPC);
    VarSet(VAR_OBJ_GFX_ID_4, IsOther(PWFR_NAME_LUCAS) ? OBJ_EVENT_GFX_SINNOH_DAWN : OBJ_EVENT_GFX_SINNOH_LUCAS);
    VarSet(VAR_OBJ_GFX_ID_5, IsOther(PWFR_NAME_RIVAL) ? OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL : OBJ_EVENT_GFX_RIVAL_MAY_NORMAL);
}

// a person ("hidden" unless...) or a trigger ("fires" if...)
bool8 PW_FrontierVisFlag(u16 id)
{
    const struct FrVis *v;
    u32 step;
    bool32 shown;

    if (id - FLAG_PWFR_VIS_START >= ARRAY_COUNT(sVis))
        return TRUE;
    v = &sVis[id - FLAG_PWFR_VIS_START];
    SetVariantGraphics();
    step = StepOf(v->chapter);
    shown = step >= v->lo && step < v->hi && Cond(v->cond);
    if (shown && v->hi == FR_VIS_EVER && sChapters[v->chapter].late)
    {
        // a pair stays in its Lounge until the next pair comes to it (they use the same spots)
        u32 i, map = sChapters[v->chapter].steps[0].map;

        for (i = v->chapter + 1; i < PWFR_CHAPTERS; i++)
            if (sChapters[i].late && sChapters[i].steps[0].map == map && StepOf(i) != 0)
                shown = FALSE;
    }
    return v->trigger ? shown : !shown;
}

// ---------------------------------------------------------------------------------------------
// Steps

static void SetHomeWarp(bool32 set, u32 *map)
{
    u32 id, warp = 0;
    s32 x = -1, y = -1;

    switch (PW_GetStartRegion())
    {
    case REGION_KANTO:  id = MAP_PALLET_TOWN_PLAYERS_HOUSE_2F; warp = WARP_ID_NONE; x = y = 6; break;
    case REGION_JOHTO:  id = MAP_NEW_BARK_TOWN_PLAYERS_HOUSE_2F_HNS; break;
    case REGION_SINNOH: id = MAP_TWINLEAF_TOWN_MAIN_HOUSE_2F; break;
    case REGION_UNOVA:  id = MAP_UNOVA_NUVEMA_TOWN_PLAYERS_HOUSE_2F; warp = WARP_ID_NONE; x = 7; y = 3; break;
    case REGION_GALAR:  id = MAP_POSTWICK_22_SWSH; warp = WARP_ID_NONE; x = y = 6; break;
    default:
        id = gSaveBlock2Ptr->playerGender == MALE ? MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F : MAP_LITTLEROOT_TOWN_MAYS_HOUSE_2F;
        break;
    }
    *map = id;
    if (set)
        SetWarpDestination(id >> 8, id & 0xFF, warp, x, y);
}

static bool32 StepPlaysHere(const struct FrStep *s)
{
    u32 here = HereMap();

    if (s->flags & FR_HOME)
    {
        u32 home;
        SetHomeWarp(FALSE, &home);
        return here == home;
    }

    if (s->flags & FR_OUTDOORS)
        return (gMapHeader.mapType == MAP_TYPE_TOWN || gMapHeader.mapType == MAP_TYPE_CITY || gMapHeader.mapType == MAP_TYPE_ROUTE)
            && !PlayerHasFollowerNPC() && !GetSafariZoneFlag();
    if (s->flags & FR_ANYMAP)
        return StoryMap(here) != NULL;
    return s->map == here;
}

static bool32 IsRentalRoom(u32 map)
{
    return map == MAP_PW_FRONTIER_BATTLE_FACTORY_PRE_BATTLE_ROOM || map == MAP_PW_FRONTIER_BATTLE_FACTORY_BATTLE_ROOM
        || map == MAP_PW_FRONTIER_FACTORY_BACK_ROOM || map == MAP_PW_FRONTIER_FACTORY_MACHINE;
}

// The story used to begin in every game, and its calls came all at once (the chapters' conditions were left out of
// FrontierCond). A save that it touched too early: the story hasn't begun; calls that came too early come again.
static const u8 *RepairEarlyStart(void)
{
    u32 i;

    if (FINISHED)
        return NULL;
    if (STARTED && !AllRegions())
    {
        bool32 there = StoryMap(HereMap()) != NULL;

        PW_FrontierReturnParty();
        memset(gPwExtraSave.frontierFlags, 0, sizeof(gPwExtraSave.frontierFlags));
        memset(gPwExtraSave.frontierSteps, 0, sizeof(gPwExtraSave.frontierSteps));
        gPwExtraSave.frontierWalk = 0;
        if (there)
            return PW_Frontier_EventScript_ToRealIsland;
    }
    for (i = 0; i < PWFR_CHAPTERS; i++)
        if ((sChapters[i].steps[0].flags & FR_OUTDOORS) && i != PWFR_CH_CALL && gPwExtraSave.frontierSteps[i] == 2 && !Cond(sChapters[i].open))
            gPwExtraSave.frontierSteps[i] = 0;
    return NULL;
}

// TryRunOnFrameMapScript: a scene waiting for the player on this map
// the whole Shadow story, its epilogue too (for Miror B.: src/pw_miror_b.c)
bool32 PW_FrontierStoryOver(void)
{
    return FINISHED && IsDone(PWFR_CH_TOP);
}

const u8 *PW_FrontierFrameScript(void)
{
    u32 i;
    const u8 *repair = RepairEarlyStart();

    if (repair != NULL)
        return repair;
    if (gPwExtraSave.frontierParty.count != 0 && !IsRentalRoom(HereMap()))
        PW_FrontierReturnParty();       // out of the Factory (a lost battle): their own team back
    for (i = 0; i < PWFR_CHAPTERS; i++)
    {
        const struct FrChapter *c = &sChapters[i];
        u32 step = StepOf(i);
        if (step == 0 || step > c->count || !(c->steps[step - 1].flags & (FR_AUTO | FR_ENTER)))
            continue;
        if (StepPlaysHere(&c->steps[step - 1]))
        {
            if (((c->steps[step - 1].flags & FR_ANYMAP) && c->steps[step - 1].map != HereMap())
             || ((c->steps[step - 1].flags & FR_EXACT) && (gSaveBlock1Ptr->pos.x != c->steps[step - 1].x || gSaveBlock1Ptr->pos.y != c->steps[step - 1].y)))
            {
                gSpecialVar_0x8004 = i;
                return PW_Frontier_EventScript_GoToStep;
            }
            return c->steps[step - 1].script;
        }
    }
    return NULL;
}

static void WarpToStep(const struct FrStep *s)
{
    u32 home;

    if (s->flags & FR_HOME)
        SetHomeWarp(TRUE, &home);
    else
        SetWarpDestination(s->map >> 8, s->map & 0xFF, WARP_ID_NONE, s->x, s->y);
    DoWarp();
    ResetInitialPlayerAvatarState();
}

// people whose steps are over go, and those whose steps have come appear
static void RefreshPeople(void)
{
    u32 i;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *o = &gObjectEvents[i];
        const struct ObjectEventTemplate *t;
        if (!o->active || o->isPlayer || o->localId >= OBJ_EVENT_ID_FOLLOWER)
            continue;
        t = GetObjectEventTemplateByLocalIdAndMap(o->localId, o->mapNum, o->mapGroup);
        if (t != NULL && t->flagId >= FLAG_PWFR_VIS_START && t->flagId < FLAG_PWFR_VIS_START + FLAG_PWFR_VIS_COUNT && FlagGet(t->flagId))
            RemoveObjectEvent(o);
    }
    TrySpawnObjectEvents(0, 0);
}

// pw_fr_next chapter, step, go: that step's turn now. go: if it's reached by a warp, warp there (VAR_RESULT TRUE)
void PW_Frontier_Next(struct ScriptContext *ctx)
{
    u32 chapter = ScriptReadByte(ctx), step = ScriptReadByte(ctx), go = ScriptReadByte(ctx);
    const struct FrChapter *c = &sChapters[chapter];

    gPwExtraSave.frontierSteps[chapter] = step;
    gSpecialVar_Result = FALSE;
    step = StepOf(chapter);
    if (go && step >= 1 && step <= c->count)
    {
        const struct FrStep *s = &c->steps[step - 1];
        if ((s->flags & (FR_AUTO | FR_WARP)) && s->x != 255 && (s->map != HereMap() || (s->flags & FR_REWARP)))
        {
            WarpToStep(s);
            gSpecialVar_Result = TRUE;
            return;
        }
    }
    if (go)
        RefreshPeople();
}

// special: VAR_0x8004 = chapter: to where its step is (a facility's door, after a lost battle or a break)
void PW_FrontierGoToStep(void)
{
    const struct FrChapter *c = &sChapters[gSpecialVar_0x8004];
    u32 step = StepOf(gSpecialVar_0x8004);

    gSpecialVar_Result = FALSE;
    if (step >= 1 && step <= c->count && c->steps[step - 1].x != 255)
    {
        WarpToStep(&c->steps[step - 1]);
        gSpecialVar_Result = TRUE;
    }
}

// pw_fr_at chapter, step: VAR_RESULT = is it at that step?
void PW_Frontier_At(struct ScriptContext *ctx)
{
    u32 chapter = ScriptReadByte(ctx), step = ScriptReadByte(ctx);
    gSpecialVar_Result = StepOf(chapter) == step;
}

void PW_Frontier_Cond(struct ScriptContext *ctx)
{
    gSpecialVar_Result = Cond(ScriptReadByte(ctx)) ? TRUE : FALSE;
}

static const u8 *const sNames[PWFR_NAMES][2] =
{
    [PWFR_NAME_WES]    = {COMPOUND_STRING("Wes"), COMPOUND_STRING("Michael")},
    [PWFR_NAME_RED]    = {COMPOUND_STRING("Red"), COMPOUND_STRING("Leaf")},
    [PWFR_NAME_TAUNIE] = {COMPOUND_STRING("Taunie"), COMPOUND_STRING("Urbain")},
    [PWFR_NAME_PAXTON] = {COMPOUND_STRING("Paxton"), COMPOUND_STRING("Harmony")},
    [PWFR_NAME_LUCAS]  = {COMPOUND_STRING("Lucas"), COMPOUND_STRING("Dawn")},
    [PWFR_NAME_RIVAL]  = {COMPOUND_STRING("May"), COMPOUND_STRING("Brendan")},
};

// pw_fr_name n, who: STR_VAR_<n+1> = their name
void PW_Frontier_Name(struct ScriptContext *ctx)
{
    u32 n = ScriptReadByte(ctx), who = ScriptReadByte(ctx);
    StringCopy(n == 0 ? gStringVar1 : n == 1 ? gStringVar2 : gStringVar3, sNames[who][IsOther(who)]);
}

void PW_Frontier_Is(struct ScriptContext *ctx)
{
    gSpecialVar_Result = IsOther(ScriptReadByte(ctx));
}

// each step: the call comes 100 steps after the last region's Mission 10
void PW_FrontierCountStep(void)
{
    if (!STARTED && gPwExtraSave.frontierWalk < 100 && AllRegions())
        gPwExtraSave.frontierWalk++;
}

// ---------------------------------------------------------------------------------------------
// Battles

static EWRAM_DATA u8 sRules = 0;            // pw_fr_rules: for the next battle (PWFR_RULE_*)
static EWRAM_DATA u8 sBattleRules = 0;      // the battle under way's
static EWRAM_DATA u32 sSaid = 0;            // the FR_TALK_* said in it
static EWRAM_DATA u8 sChosen = 0;           // the party is three chosen Pokémon (the rest wait in the save block)

void PW_Frontier_Rules(struct ScriptContext *ctx)
{
    sRules = ScriptReadByte(ctx);
}

bool32 PW_FrontierRule(u32 rule)
{
    if (rule == PWFR_RULE_DOME_FREE && (sBattleRules & PWFR_RULE_DOME))
        return FALSE;       // (the Tower's twelfth floor: both sides may Dynamax)
    return (sBattleRules & rule) != 0;
}

// the Dome's cables work for one side only; both rules together (the Tower's twelfth floor): for both
bool32 PW_FrontierDynamaxBarred(u32 battler)
{
    bool32 theirs = (sBattleRules & PWFR_RULE_DOME) != 0, ours = (sBattleRules & PWFR_RULE_DOME_FREE) != 0;

    if (theirs && ours)
        return FALSE;
    return GetBattlerSide(battler) == B_SIDE_PLAYER ? theirs : ours;
}

// the Battle Dome's cables: their last Pokémon Dynamaxes as it comes out
bool32 PW_FrontierForcedDynamax(u32 battler)
{
    u32 total;

    if (!PW_FrontierRule(PWFR_RULE_DOME) || GetBattlerSide(battler) != B_SIDE_OPPONENT)
        return FALSE;
    return CountAlive(gParties[(gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) && GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT
                               ? B_TRAINER_OPPONENT_B : B_TRAINER_OPPONENT_A], &total) == 1;
}

// the Battle Palace's machine: a Shadow Pokémon of theirs Mega Evolves as it comes out (src/pw_shadow.c, PW_ShadowForcesMega)
bool32 PW_FrontierForcedMega(void)
{
    return PW_FrontierRule(PWFR_RULE_MEGA);
}

static EWRAM_DATA u8 sEntries = 0;      // how many may be chosen for the next battle (0: three)

// special: before choosing: two of the party (the Dome)
void PW_FrontierChooseTwo(void)
{
    sEntries = 2;
}

// src/party_menu.c, GetMaxBattleEntries
u32 PW_FrontierEntries(void)
{
    return sEntries != 0 ? sEntries : MULTI_PARTY_SIZE;
}

// a Trainer or partner who is one of several (sAlts, trainers.py): which
static u32 Variant(u32 id, bool32 partner)
{
    u32 i;

    for (i = 0; i < ARRAY_COUNT(gPwFrontierAlts); i++)
    {
        if (gPwFrontierAlts[i].id != id || gPwFrontierAlts[i].partner != partner)
            continue;
        switch (gPwFrontierAlts[i].kind)
        {
        case PWFR_ALT_SILVER: return id + PW_ShadowSilverStarter();
        case PWFR_ALT_BARRY:  return id + PW_ShadowSinnohBarry();
        case PWFR_ALT_HOP:    return id + PW_ShadowGalarHop();
        case PWFR_ALT_BLUE:   return id + PW_BluePartnerTrainer() - PARTNER_PW_SHADOW_BLUE_VENUSAUR;
        case PWFR_ALT_RIVAL:  return id + PW_ShadowHoennRival();
        default:              return id + IsOther(gPwFrontierAlts[i].kind);
        }
    }
    return id;
}

// the top of the Tower (below)
static EWRAM_DATA u32 sOutSaid = 0;         // FR_TALK_OUT lines said (the trainer's first, second...)
static EWRAM_DATA u32 sStolenPid = 0;       // the Pokémon Vesper took
static EWRAM_DATA bool8 sAura = FALSE;      // Mewtwo's aura flared
static EWRAM_DATA u8 sPowers = 0;           // its four powers: 0 not yet, 1 under way, 2 done

static void CB2_EndFrontierBattle(void)
{
    sBattleRules = 0;
    sSnagged = gBattleResults.caughtMonSpecies != SPECIES_NONE;
    gSpecialVar_Result = (gBattleOutcome == B_OUTCOME_WON || gBattleOutcome == B_OUTCOME_CAUGHT);
    SetMainCallback2(CB2_ReturnToFieldContinueScriptPlayMapMusic);
}

static void BeginBattle(void)
{
    gMain.savedCallback = CB2_EndFrontierBattle;
    sSaid = 0;
    sBattleRules = sRules;
    sRules = 0;
    sOutSaid = sStolenPid = 0;
    sAura = sPowers = FALSE;
    if (sBattleRules & PWFR_RULE_ARENA)
        gBattleTypeFlags |= BATTLE_TYPE_ARENA;
    if (sBattleRules & PWFR_RULE_PALACE)
        gBattleTypeFlags |= BATTLE_TYPE_PALACE;
}

// pw_fr_battle trainer, what they say when they lose
void PW_Frontier_Battle(struct ScriptContext *ctx)
{
    u32 trainer = ScriptReadHalfword(ctx);
    const u8 *lose = (const u8 *)ScriptReadWord(ctx);

    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = Variant(trainer, FALSE);
    TRAINER_BATTLE_PARAM.defeatTextA = (u8 *)lose;
    BattleSetup_StartTrainerBattle();
    BeginBattle();
}

// pw_fr_two trainer A, text, trainer B, text: the player alone against both
void PW_Frontier_Two(struct ScriptContext *ctx)
{
    u32 a = ScriptReadHalfword(ctx);
    const u8 *loseA = (const u8 *)ScriptReadWord(ctx);
    u32 b = ScriptReadHalfword(ctx);
    const u8 *loseB = (const u8 *)ScriptReadWord(ctx);

    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = Variant(a, FALSE);
    TRAINER_BATTLE_PARAM.defeatTextA = (u8 *)loseA;
    TRAINER_BATTLE_PARAM.opponentB = Variant(b, FALSE);
    TRAINER_BATTLE_PARAM.defeatTextB = (u8 *)loseB;
    gNoOfApproachingTrainers = 2;
    BattleSetup_StartTrainerBattle();
    BeginBattle();
}

// pw_fr_multi trainer A, text, trainer B (or 0), text, partner. VAR_0x8006: 0 three were chosen, 1 the party as it is
void PW_Frontier_Multi(struct ScriptContext *ctx)
{
    u32 a = ScriptReadHalfword(ctx);
    const u8 *loseA = (const u8 *)ScriptReadWord(ctx);
    u32 b = ScriptReadHalfword(ctx);
    const u8 *loseB = (const u8 *)ScriptReadWord(ctx);
    u32 partner = ScriptReadHalfword(ctx);

    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = Variant(a, FALSE);
    TRAINER_BATTLE_PARAM.defeatTextA = (u8 *)loseA;
    TRAINER_BATTLE_PARAM.opponentB = b ? Variant(b, FALSE) : 0;
    TRAINER_BATTLE_PARAM.defeatTextB = (u8 *)loseB;
    gPartnerTrainerId = TRAINER_PARTNER(Variant(partner, TRUE));
    gSpecialVar_0x8005 = (b ? MULTI_BATTLE_2_VS_2 : MULTI_BATTLE_2_VS_1) | MULTI_BATTLE_CHOOSE_MONS;
    BattleSetup_StartMultiBattle();
    BeginBattle();
}

// special: three or fewer that can battle (none: healed first): they're the team, and there's nothing to choose
void PW_FrontierThreeOnly(void)
{
    u32 i, n = 0, pass;

    for (pass = 0; pass < 2 && n == 0; pass++)
    {
        if (pass)
            HealPlayerParty();
        ClearSelectedPartyOrder();
        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
            u32 species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
            if (species == SPECIES_NONE || species == SPECIES_EGG || GetMonData(mon, MON_DATA_HP) == 0)
                continue;
            if (n < MULTI_PARTY_SIZE)
                gSelectedOrderFromParty[n] = i + 1;
            n++;
        }
    }
    gSpecialVar_Result = n <= MULTI_PARTY_SIZE;
}

// multi_do (asm/macros/battle_frontier/battle_tower.inc), VAR_0x8005 the battle's MULTI_BATTLE_* type:
// VAR_RESULT TRUE if it's fought with full teams. A choice of three Pokémon (gSelectedOrderFromParty)
// makes it a half-team battle (gPwMultiHalfTeams, until PW_MultiRestoreParty); otherwise it's
// AreMultiPartiesFullTeams with this battle's own type flags, not the last battle's
extern bool8 gPwMultiHalfTeams;
static bool8 sMultiChosen;
void PW_MultiCheckFullTeams(void)
{
    u32 saved = gBattleTypeFlags;

    gPwMultiHalfTeams = FALSE;
    sMultiChosen = gSelectedOrderFromParty[0] != 0;
    if (sMultiChosen)
    {
        gPwMultiHalfTeams = TRUE;
        gSpecialVar_Result = FALSE;
        return;
    }
    if (gSpecialVar_0x8005 & MULTI_BATTLE_2_VS_WILD)
        gBattleTypeFlags = BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
    else
        gBattleTypeFlags = BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER;
    AreMultiPartiesFullTeams();
    gBattleTypeFlags = saved;
    if (!gSpecialVar_Result)        // half teams with no choice: the first three that can fight
    {
        u32 i, n = 0;
        for (i = 0; i < PARTY_SIZE && n < MULTI_PARTY_SIZE; i++)
        {
            struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
            u32 species = GetMonData(mon, MON_DATA_SPECIES_OR_EGG);
            if (species != SPECIES_NONE && species != SPECIES_EGG && GetMonData(mon, MON_DATA_HP) != 0)
                gSelectedOrderFromParty[n++] = i + 1;
        }
        sMultiChosen = TRUE;
    }
}

// multi_do, after the battle: the Pokémon that fought go back to their own slots and the rest of the
// party comes back (a full-team battle fought with the whole party, which stays as it is)
void PW_MultiRestoreParty(void)
{
    u32 result = gSpecialVar_Result;

    if (sMultiChosen)
    {
        VarSet(VAR_0x8004, FRONTIER_UTIL_FUNC_SAVE_PARTY);
        CallFrontierUtilFunc();
        LoadPlayerParty();
    }
    sMultiChosen = FALSE;
    gPwMultiHalfTeams = FALSE;
    ClearSelectedPartyOrder();
    gSpecialVar_Result = result;
}

// special, after choosing (ChooseHalfPartyForBattle): the party is those three, until PW_FrontierRestoreParty
void PW_FrontierTakeChosen(void)
{
    u32 i;

    SavePlayerParty();
    ReducePlayerPartyToSelectedMons();
    sEntries = 0;
    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
        gSaveBlock2Ptr->frontier.selectedPartyMons[i] = gSelectedOrderFromParty[i];
    sChosen = gPartiesCount[B_TRAINER_PLAYER];
}

// special: the whole party again, the three as the battle left them; a Pokémon snagged in it joins (or goes to the PC)
void PW_FrontierRestoreParty(void)
{
    struct Pokemon *snagged;
    u32 i, n = 0, result = gSpecialVar_Result;

    if (sChosen == 0)
        return;
    snagged = Alloc(sizeof(struct Pokemon) * PARTY_SIZE);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        if (i < sChosen)
            SavePlayerPartyMon(gSaveBlock2Ptr->frontier.selectedPartyMons[i] - 1, mon);
        else
            snagged[n++] = *mon;
    }
    LoadPlayerParty();
    for (i = 0; i < n; i++)
        GiveCapturedMonToPlayer(&snagged[i]);
    Free(snagged);
    sChosen = 0;
    gSpecialVar_Result = result;
}

static u32 CountAlive(struct Pokemon *party, u32 *total)
{
    u32 i, alive = 0;

    *total = 0;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        u32 species = GetMonData(&party[i], MON_DATA_SPECIES_OR_EGG);
        if (species == SPECIES_NONE || species == SPECIES_EGG)
            continue;
        (*total)++;
        if (GetMonData(&party[i], MON_DATA_HP) != 0)
            alive++;
    }
    return alive;
}

static bool32 TalkNow(u32 when, u32 trainer)
{
    bool32 isB = trainer == TRAINER_BATTLE_PARAM.opponentB && (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS);
    u32 total, alive = CountAlive(gParties[isB ? B_TRAINER_OPPONENT_B : B_TRAINER_OPPONENT_A], &total), allyTotal, ally;
    enum BattlerId battler = GetBattlerAtPosition(isB ? B_POSITION_OPPONENT_RIGHT : B_POSITION_OPPONENT_LEFT);

    switch (when)
    {
    case FR_TALK_FIRST:     return gBattleResults.battleTurnCounter == 0;
    case FR_TALK_TURN2:     return gBattleResults.battleTurnCounter >= 1;
    case FR_TALK_TURN3:     return gBattleResults.battleTurnCounter >= 2;
    case FR_TALK_FOE_FAINT: return alive < total;
    case FR_TALK_FOE_LAST:  return alive == 1 && total > 1;
    case FR_TALK_FOE_LOW:   return alive == 1 && IsBattlerAlive(battler) && gBattleMons[battler].hp * 3 <= gBattleMons[battler].maxHP;
    case FR_TALK_MINE_FAINT:
        ally = CountAlive(gParties[B_TRAINER_PLAYER], &allyTotal);
        return ally < allyTotal;
    case FR_TALK_ALLY_FAINT:
    case FR_TALK_ALLY_LAST:
        if (!(gBattleTypeFlags & BATTLE_TYPE_INGAME_PARTNER))
            return FALSE;
        ally = CountAlive(gParties[B_TRAINER_PARTNER], &allyTotal);
        return when == FR_TALK_ALLY_FAINT ? ally < allyTotal : (ally == 1 && allyTotal > 1);
    }
    return FALSE;
}

// what someone says at this point of the battle (src/pw_shadow.c, PW_ShadowBattleFirstTurn / EndTurn): the lines into
// talk[], TRUE if there are any
bool32 PW_FrontierBattleTalk(const u8 **talk, u32 max, bool32 start)
{
    u32 i, n = 0;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER) || TRAINER_BATTLE_PARAM.opponentA < FRONTIER_TRAINERS_START
     || TRAINER_BATTLE_PARAM.opponentA > FRONTIER_TRAINERS_END)
        return FALSE;
    if (start)
        sSaid = 0;
    for (i = 0; i < ARRAY_COUNT(sTalks) && n < max; i++)
    {
        const struct FrTalk *t = &sTalks[i];
        u32 trainer = Variant(t->trainer, FALSE);
        if (trainer != TRAINER_BATTLE_PARAM.opponentA
         && !(trainer == TRAINER_BATTLE_PARAM.opponentB && (gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS)))
            continue;
        if (t->when >= FR_TALK_OUT)
            continue;
        if (start != (t->when == FR_TALK_FIRST) || (sSaid & (1u << t->when)) || !TalkNow(t->when, trainer))
            continue;
        if (t->name != PWFR_NAMES && IsOther(t->name) != t->variant)
            continue;
        talk[n++] = t->text;
        if (i + 1 >= ARRAY_COUNT(sTalks) || sTalks[i + 1].trainer != t->trainer || sTalks[i + 1].when != t->when)
        {
            sSaid |= 1u << t->when;
            break;      // one moment at a time
        }
    }
    // (a moment whose last line was the other person's)
    if (n != 0)
        for (i = 0; i < ARRAY_COUNT(sTalks); i++)
            if (sTalks[i].text == talk[n - 1])
                sSaid |= 1u << sTalks[i].when;
    return n != 0;
}

// special: VAR_0x8004 = a person the Pyramid's machine imagined: their colours turned grey. Their palette goes grey
// where it is, unless someone else here wears it: then they get one of their own
void PW_FrontierGrey(void)
{
    u32 i, slot, id = GetObjectEventIdByLocalIdAndMap(gSpecialVar_0x8004, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    struct Sprite *sprite;
    bool32 shared = FALSE;

    if (id >= OBJECT_EVENTS_COUNT)
        return;
    sprite = &gSprites[gObjectEvents[id].spriteId];
    slot = sprite->oam.paletteNum;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
        if (i != id && gObjectEvents[i].active && gSprites[gObjectEvents[i].spriteId].oam.paletteNum == slot)
            shared = TRUE;
    if (shared)
    {
        u32 own = AllocSpritePalette(0x7F00 + id);
        if (own == 0xFF)
            return;
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(slot)], &gPlttBufferUnfaded[OBJ_PLTT_ID(own)], PLTT_SIZE_4BPP);
        CpuCopy16(&gPlttBufferFaded[OBJ_PLTT_ID(slot)], &gPlttBufferFaded[OBJ_PLTT_ID(own)], PLTT_SIZE_4BPP);
        sprite->oam.paletteNum = slot = own;
    }
    TintPalette_GrayScale(&gPlttBufferUnfaded[OBJ_PLTT_ID(slot)], 16);
    TintPalette_GrayScale(&gPlttBufferFaded[OBJ_PLTT_ID(slot)], 16);
}

// ---------------------------------------------------------------------------------------------
// The top of the Tower: Vesper's battle (PWFR_RULE_VESPER) and Giovanni's (PWFR_RULE_GIOVANNI)

#define STOLEN_SLOT     4       // where the Pokémon she took stands in his team
#define MEWTWO_SLOT     5

// nothing can be snagged in the Tower (Penny: the signal); src/shadow_pokemon.c, CanSnagInBattle
bool32 PW_FrontierNoSnag(void)
{
    return (gBattleTypeFlags & BATTLE_TYPE_TRAINER) && TRAINER_BATTLE_PARAM.opponentA >= TRAINER_PWFR_T1AA
        && TRAINER_BATTLE_PARAM.opponentA <= FRONTIER_TRAINERS_END;
}

// no saving from Vesper's battle until the Pokémon is back (src/start_menu.c)
bool32 PW_FrontierNoSave(void)
{
    return FlagGet(FLAG_PWFR_NO_SAVE);
}

static u32 LinesAt(const u8 **talk, u32 max, u32 trainer, u32 when, u32 species, bool32 once)
{
    u32 i, k = 0, n = 0;

    for (i = 0; i < ARRAY_COUNT(sTalks) && n < max; i++)
    {
        if (Variant(sTalks[i].trainer, FALSE) != trainer || sTalks[i].when != when)
            continue;
        k++;
        if (sTalks[i].species != species || (once && (sOutSaid & (1u << (k - 1)))))
            continue;
        if (sTalks[i].name != PWFR_NAMES && IsOther(sTalks[i].name) != sTalks[i].variant)
            continue;
        talk[n++] = sTalks[i].text;
        if (once)
            sOutSaid |= 1u << (k - 1);
    }
    return n;
}

static bool32 IsTheirMewtwo(u32 battler)
{
    return PW_FrontierRule(PWFR_RULE_GIOVANNI) && GetBattlerSide(battler) == B_SIDE_OPPONENT
        && gBattlerPartyIndexes[battler] == MEWTWO_SLOT;
}

// as each Pokémon comes out (src/battle_switch_in.c; asked again until there's nothing left): what's said about it, and
// Mewtwo's aura: two stages of everything
bool32 PW_FrontierSwitchIn(u32 battler)
{
    static const u8 sAuraText[] = _("Mewtwo’s aura flared up!\nAll of its stats rose sharply!");
    const u8 *talk[4];
    u32 n, trainer, species, stat;

    if (sBattleRules == 0 || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER) || GetBattlerSide(battler) != B_SIDE_OPPONENT)
        return FALSE;
    trainer = TRAINER_BATTLE_PARAM.opponentA;
    if ((gBattleTypeFlags & BATTLE_TYPE_TWO_OPPONENTS) && GetBattlerPosition(battler) == B_POSITION_OPPONENT_RIGHT)
        trainer = TRAINER_BATTLE_PARAM.opponentB;
    species = gBattleMons[battler].species;
    if (PW_FrontierRule(PWFR_RULE_GIOVANNI) && gBattlerPartyIndexes[battler] == STOLEN_SLOT)
        species = SPECIES_EGG;          // (out:EGG: whichever it is)
    gBattleScripting.battler = battler;
    n = LinesAt(talk, ARRAY_COUNT(talk), trainer, FR_TALK_OUT, species, TRUE);
    if (n != 0 && PW_ShadowSay(talk, n))
    {
        BattleScriptCall(BattleScript_PwShadowTalkRet);
        return TRUE;
    }
    if (IsTheirMewtwo(battler) && !sAura)
    {
        sAura = TRUE;
        for (stat = STAT_ATK; stat < NUM_BATTLE_STATS; stat++)
            gBattleMons[battler].statStages[stat] = min(MAX_STAT_STAGE, gBattleMons[battler].statStages[stat] + 2);
        gBattleStruct->trainerSlideMsg = sAuraText;
        BattleScriptCall(BattleScript_PwFrontierAura);
        return TRUE;
    }
    return FALSE;
}

// Vesper's first turn (src/battle_main.c, before the first choice): TRUE once
bool32 PW_FrontierStealStart(void)
{
    if (!PW_FrontierRule(PWFR_RULE_VESPER) || sStolenPid != 0)
        return FALSE;
    sStolenPid = GetMonData(GetBattlerMon(B_BATTLER_0), MON_DATA_PERSONALITY);
    return TRUE;
}

bool32 PW_FrontierIsStolen(struct Pokemon *mon)
{
    return sStolenPid != 0 && PW_FrontierRule(PWFR_RULE_VESPER) && GetMonData(mon, MON_DATA_PERSONALITY) == sStolenPid;
}

// the theft's lines in turn (0 hers, 1 her Snag Arm, 2 it's caught, 3 hers)
void PW_FrontierStealTalk(u32 k)
{
    static const u8 sArm[] = _("Vesper raised her own Snag Arm!");
    static const u8 sCaught[] = _("{STR_VAR_1} was caught!\nIt was taken from {STR_VAR_2}!");
    static EWRAM_DATA u8 sText[80] = {0};
    const u8 *talk[1] = {gText_EmptyString3};

    switch (k)
    {
    case 1:
        gBattleStruct->trainerSlideMsg = sArm;
        return;
    case 2:
        GetMonData(GetBattlerMon(B_BATTLER_0), MON_DATA_NICKNAME, gStringVar1);
        StringGet_Nickname(gStringVar1);
        StringCopy(gStringVar2, gSaveBlock2Ptr->playerName);
        StringExpandPlaceholders(sText, sCaught);
        gBattleStruct->trainerSlideMsg = sText;
        return;
    }
    LinesAt(talk, 1, TRAINER_BATTLE_PARAM.opponentA, k ? FR_TALK_STOLEN : FR_TALK_STEAL, 0, FALSE);
    gBattleStruct->trainerSlideMsg = talk[0];
}

// her Master Ball
void PW_FrontierStealThrow(void)
{
    gLastUsedItem = ITEM_MASTER_BALL;
    gBattlerAttacker = gBattlerTarget = B_BATTLER_0;
    BtlController_EmitBallThrowAnim(B_BATTLER_0, B_COMM_TO_CONTROLLER, BALL_3_SHAKES_SUCCESS);
    MarkBattlerForControllerExec(B_BATTLER_0);
}

// it's out of the battle, as if it had fainted; the next one comes out (HandleFaintedMonActions)
void PW_FrontierStealTake(void)
{
    u32 zero = 0;

    gBattleMons[B_BATTLER_0].hp = 0;
    SetMonData(GetBattlerMon(B_BATTLER_0), MON_DATA_HP, &zero);
    SetHealthboxSpriteInvisible(gHealthboxSpriteIds[B_BATTLER_0]);
    gHitMarker |= HITMARKER_FAINTED(B_BATTLER_0) | HITMARKER_PLAYER_FAINTED;
}

static void DropFromParty(u32 slot)
{
    ZeroMonData(&gParties[B_TRAINER_PLAYER][slot]);
    CompactPartySlots();
    CalculatePlayerPartyCount();
}

// special, once Vesper is beaten: the stolen Pokémon leaves the party (gPwExtraSave.frontierParty keeps it)
void PW_FrontierMonTaken(void)
{
    u32 i, slot = 0;
    struct BoxPokemon box;

    if (FlagGet(FLAG_PWFR_MON_TAKEN))
        return;
    for (i = 0; i < PARTY_SIZE; i++)
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) != SPECIES_NONE
         && GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_PERSONALITY) == sStolenPid)
            slot = i;
    box = gParties[B_TRAINER_PLAYER][slot].box;
    memcpy(gPwExtraSave.frontierParty.mons[0], &box, sizeof(box));
    DropFromParty(slot);
    FlagSet(FLAG_PWFR_MON_TAKEN);
    HealPlayerParty();
}

// special: Giovanni gives it back: a Shadow Pokémon now (a purified or ordinary one's heart closes; it can be opened)
void PW_FrontierMonBack(void)
{
    struct BoxPokemon box;
    struct Pokemon *mon;

    if (!FlagGet(FLAG_PWFR_MON_TAKEN))
        return;
    mon = Alloc(sizeof(*mon));
    memcpy(&box, gPwExtraSave.frontierParty.mons[0], sizeof(box));
    BoxMonToMon(&box, mon);
    if (!IsMonShadow(mon))
        RegisterPlayerShadowMon(mon, MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    CalculateMonStats(mon);
    HealPokemon(mon);
    CalculatePlayerPartyCount();
    if (gPartiesCount[B_TRAINER_PLAYER] < PARTY_SIZE)
        gParties[B_TRAINER_PLAYER][gPartiesCount[B_TRAINER_PLAYER]] = *mon;
    else
        CopyMonToPC(mon);
    CalculatePlayerPartyCount();
    GetMonData(mon, MON_DATA_NICKNAME, gStringVar1);
    StringGet_Nickname(gStringVar1);
    Free(mon);
    memset(&gPwExtraSave.frontierParty, 0, sizeof(gPwExtraSave.frontierParty));
    FlagClear(FLAG_PWFR_MON_TAKEN);
    FlagClear(FLAG_PWFR_NO_SAVE);
}

// a Trainer's team as it's made (src/battle_setup.c): Giovanni has the stolen Pokémon, a Shadow Pokémon at Level 100,
// with what it holds: it may Gigantamax, Mega Evolve or use its Z-Move on its own account
void PW_FrontierTeam(u32 trainer, struct Pokemon *party, u32 count)
{
    struct BoxPokemon box;
    struct Pokemon *mon = &party[STOLEN_SLOT];
    u32 exp, data;

    if (trainer != TRAINER_PWFR_GIOVANNI || !FlagGet(FLAG_PWFR_MON_TAKEN) || count <= STOLEN_SLOT)
        return;
    memcpy(&box, gPwExtraSave.frontierParty.mons[0], sizeof(box));
    BoxMonToMon(&box, mon);
    exp = gExperienceTables[gSpeciesInfo[GetMonData(mon, MON_DATA_SPECIES)].growthRate][MAX_LEVEL];
    SetMonData(mon, MON_DATA_EXP, &exp);
    SetBattleShadowInfo(GetMonData(mon, MON_DATA_PERSONALITY), MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    data = TYPE_MYSTERY;
    SetMonData(mon, MON_DATA_TERA_TYPE, &data);
    if (!GetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR))
    {
        data = BLOCK_AI_DYNAMAX;
        SetMonData(mon, MON_DATA_DYNAMAX_LEVEL, &data);
    }
    CalculateMonStats(mon);
    HealPokemon(mon);
}

// its own gimmick, whatever Giovanni has used (src/battle_gimmick.c, HasTrainerUsedGimmick): one
bool32 PW_FrontierOwnGimmick(u32 battler)
{
    return PW_FrontierRule(PWFR_RULE_GIOVANNI) && GetBattlerSide(battler) == B_SIDE_OPPONENT
        && gBattlerPartyIndexes[battler] == STOLEN_SLOT;
}

// what's in their Psycho Armor (src/psycho_armor.c; ITEM_NONE: not theirs)
u32 PW_FrontierArmorItem(u32 battler, u32 slot)
{
    static const u16 sSlots[PSYCHO_ARMOR_SLOTS] =
    {
        [PSYCHO_ARMOR_CHEST] = ITEM_SHADOW_HEART,
        [PSYCHO_ARMOR_LEFT_HAND] = ITEM_SHADOWIUM_Z,
        [PSYCHO_ARMOR_RIGHT_HAND] = ITEM_WISHING_STAR,
        [PSYCHO_ARMOR_STOMACH] = ITEM_MEWTWONITE_Y,
        [PSYCHO_ARMOR_HEAD] = ITEM_STELLAR_TERA_SHARD,
    };
    return IsTheirMewtwo(battler) && slot < PSYCHO_ARMOR_SLOTS ? sSlots[slot] : ITEM_NONE;
}

// "Become everything": its first turn, a Shadow move that its Z-Crystal takes, and all four at once
// (src/battle_controller_opponent.c, before the move is given)
void PW_FrontierForceMove(u32 battler)
{
    u32 i;

    if (!IsTheirMewtwo(battler) || sPowers != 0)
        return;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        if (gBattleMons[battler].moves[i] == MOVE_NONE || gBattleMons[battler].pp[i] == 0
         || GetUsableZMove(battler, gBattleMons[battler].moves[i]) == MOVE_NONE)
            continue;
        sPowers = 1;
        gAiBattleData->chosenMoveIndex[battler] = i;
        gAiBattleData->chosenTarget[battler] = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        gAiBattleData->aiUsingGimmick |= 1u << battler;
        gBattleStruct->gimmick.usableGimmick[battler] = GIMMICK_MEGA;
        return;
    }
}

// after each of them: the next (src/battle_main.c, TryActivateGimmick)
void PW_FrontierNextPower(u32 battler)
{
    static const u8 sNext[GIMMICKS_COUNT] =
    {
        [GIMMICK_MEGA] = GIMMICK_DYNAMAX, [GIMMICK_DYNAMAX] = GIMMICK_TERA, [GIMMICK_TERA] = GIMMICK_Z_MOVE,
    };
    u32 next;

    if (sPowers != 1 || !IsTheirMewtwo(battler))
        return;
    next = sNext[gBattleStruct->gimmick.usableGimmick[battler]];
    if (next == GIMMICK_NONE)
    {
        sPowers = 2;
        return;
    }
    gBattleStruct->gimmick.usableGimmick[battler] = next;
    gBattleStruct->gimmick.toActivate |= 1u << battler;
}

// ---------------------------------------------------------------------------------------------
// The Battle Factory's rentals: the player's own team waits in gPwExtraSave.frontierParty

static const struct { u16 species; u8 level; } sRentals[] =
{
    {SPECIES_STARMIE, 90}, {SPECIES_HERACROSS, 90}, {SPECIES_AGGRON, 90},
    {SPECIES_ARCANINE, 90}, {SPECIES_BRELOOM, 90}, {SPECIES_GENGAR, 90},
};

static void FreeShadowState(struct Pokemon *mon)
{
    struct ShadowState *state = GetBoxMonShadowState(&mon->box);
    if (state != NULL)
        memset(state, 0, sizeof(*state));
}

static void MakeRental(struct Pokemon *mon, u32 species, u32 level)
{
    CreateMon(mon, species, level, Random32(), OTID_STRUCT_PLAYER_ID);
    GiveMonInitialMoveset(mon);
    RegisterPlayerShadowMon(mon, MakeMonShadow(mon, SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    CalculateMonStats(mon);
}

bool32 PW_FrontierRenting(void)
{
    return gPwExtraSave.frontierParty.count != 0;
}

// special: the party goes into the machine, and the six rentals are the party (to choose three from)
void PW_FrontierRent(void)
{
    u32 i;
    struct PwFrontierParty *p = &gPwExtraSave.frontierParty;

    if (p->count == 0)
    {
        CalculatePlayerPartyCount();
        for (i = 0; i < PARTY_SIZE; i++)
        {
            struct BoxPokemon box = gParties[B_TRAINER_PLAYER][i].box;
            memcpy(p->mons[i], &box, sizeof(box));
            p->mail[i] = gParties[B_TRAINER_PLAYER][i].mail;
        }
        p->count = gPartiesCount[B_TRAINER_PLAYER];
    }
    else
    {
        for (i = 0; i < PARTY_SIZE; i++)
            FreeShadowState(&gParties[B_TRAINER_PLAYER][i]);
    }
    ZeroPartyMons(gParties[B_TRAINER_PLAYER]);
    for (i = 0; i < PARTY_SIZE; i++)
        MakeRental(&gParties[B_TRAINER_PLAYER][i], sRentals[i].species, sRentals[i].level);
    CalculatePlayerPartyCount();
}

// special, after choosing: only the three chosen are kept
void PW_FrontierKeepRentals(void)
{
    u32 i, j;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        for (j = 0; j < MULTI_PARTY_SIZE; j++)
            if (gSelectedOrderFromParty[j] == i + 1)
                break;
        if (j == MULTI_PARTY_SIZE)
            FreeShadowState(&gParties[B_TRAINER_PLAYER][i]);
    }
    ReducePlayerPartyToSelectedMons();
}

// special: the player's own team back, healed
void PW_FrontierReturnParty(void)
{
    u32 i;
    struct PwFrontierParty *p = &gPwExtraSave.frontierParty;

    if (p->count == 0)
        return;
    for (i = 0; i < PARTY_SIZE; i++)
        FreeShadowState(&gParties[B_TRAINER_PLAYER][i]);
    ZeroPartyMons(gParties[B_TRAINER_PLAYER]);
    for (i = 0; i < p->count; i++)
    {
        struct BoxPokemon box;
        memcpy(&box, p->mons[i], sizeof(box));
        BoxMonToMon(&box, &gParties[B_TRAINER_PLAYER][i]);
        gParties[B_TRAINER_PLAYER][i].mail = p->mail[i];
    }
    memset(p, 0, sizeof(*p));
    CalculatePlayerPartyCount();
    HealPlayerParty();
}

// special: the menu of the last opponents' Pokémon (dynmultistack's rows): one of them for one of the rentals
void PW_FrontierSwapMenu(void)
{
    u32 i, side;
    struct ListMenuItem item;

    for (side = 0; side < 2; side++)
    {
        const struct Trainer *trainer;
        u32 id = side ? TRAINER_BATTLE_PARAM.opponentB : TRAINER_BATTLE_PARAM.opponentA;
        if (id < FRONTIER_TRAINERS_START || id > FRONTIER_TRAINERS_END)
            continue;
        trainer = GetTrainerStructFromId(id);
        for (i = 0; i < trainer->partySize; i++)
        {
            u8 *name = Alloc(32);
            StringCopy(name, GetSpeciesName(trainer->party[i].species));
            item.name = name;
            item.id = trainer->party[i].species;
            MultichoiceDynamic_PushElement(item);
        }
    }
    {
        u8 *name = Alloc(32);
        StringCopy(name, COMPOUND_STRING("Keep mine"));
        item.name = name;
        item.id = 0;
        MultichoiceDynamic_PushElement(item);
    }
}

// special: VAR_0x8004 = the party slot given up, VAR_0x8005 = the species taken for it
void PW_FrontierSwap(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][gSpecialVar_0x8004];

    if (gSpecialVar_0x8004 >= gPartiesCount[B_TRAINER_PLAYER])
        return;
    StringCopy(gStringVar1, GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)));
    StringCopy(gStringVar2, GetSpeciesName(gSpecialVar_0x8005));
    FreeShadowState(mon);
    ZeroMonData(mon);
    MakeRental(mon, gSpecialVar_0x8005, 90);
}
