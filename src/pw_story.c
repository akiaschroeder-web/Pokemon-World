// Pokémon World: the Paldea story (tools/pokemon_world/paldea_script) and the side stories
// (tools/pokemon_world/side_script): who is where (computed flags), the Paldea story's level bands, and the
// specials its scripts (data/scripts/pw_story_*.inc) call.

#include "global.h"
#include "field_effect.h"
#include "task.h"
#include "util.h"
#include "sprite.h"
#include "constants/field_effects.h"
#include "event_data.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "pw_story.h"
#include "pw_balls.h"
#include "string_util.h"
#include "wild_encounter.h"
#include "script_pokemon_util.h"
#include "palette.h"
#include "constants/rgb.h"
#include "item.h"
#include "random.h"
#include "regions.h"
#include "pokemon_world.h"
#include "field_player_avatar.h"
#include "constants/map_types.h"
#include "constants/map_groups.h"
#include "constants/map_event_ids.h"
#include "battle.h"
#include "battle_gimmick.h"
#include "battle_setup.h"
#include "sound.h"
#include "constants/songs.h"
#include "constants/items.h"
#include "constants/battle_partner.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/vars.h"
#include "constants/pw_shadow.h"
#include "constants/event_objects.h"
#include "event_object_movement.h"
#include "follower_npc.h"
#include "fieldmap.h"
#include "daycare.h"
#include "constants/region_map_sections.h"
#include "overworld.h"
#include "script.h"
#include "constants/battle.h"

// ---------------------------------------------------------------- level bands (the Paldea story, Parts 1-2)
// By later Unova's badges: 0-1 badges Lv 14-17, 2 Lv 20-23, 3 Lv 26-29 ... 8 (or the League) Lv 56-60.
// The battles are written at the lowest band and raised by the same number of levels.
static const u8 sBandLow[] = {14, 14, 20, 26, 32, 38, 44, 50, 56};

static u32 CountUnova2Badges(void)
{
    u32 i, n = 0;
    for (i = 0; i < 8; i++)
        n += FlagGet(FLAG_UNOVA2_BADGE01_GET + i);
    return n;
}

static u32 BandLow(void)
{
    if (FlagGet(FLAG_PW_UNOVA2_CLEAR))
        return sBandLow[8];
    return sBandLow[CountUnova2Badges()];
}

static const u16 sBandTrainers[] =
{
    TRAINER_PW_PALDEA_PLASMA_DOCKS_A,
    TRAINER_PW_PALDEA_PLASMA_DOCKS_B,
    TRAINER_PARTNER(PARTNER_PW_PALDEA_NEMONA_DOCKS_1),
    TRAINER_PARTNER(PARTNER_PW_PALDEA_NEMONA_DOCKS_2),
    TRAINER_PARTNER(PARTNER_PW_PALDEA_NEMONA_DOCKS_3),
    TRAINER_PW_PALDEA_NEMONA_1A,
    TRAINER_PW_PALDEA_NEMONA_1B,
    TRAINER_PW_PALDEA_NEMONA_1C,
    TRAINER_PW_PALDEA_PENNY_1,
    TRAINER_PW_PALDEA_ARVEN_1,
};

void PW_StoryScaleParty(u16 trainerId, struct Pokemon *party, u32 count)
{
    u32 i, delta;
    for (i = 0; i < ARRAY_COUNT(sBandTrainers); i++)
        if (sBandTrainers[i] == trainerId)
            break;
    if (i == ARRAY_COUNT(sBandTrainers))
        return;
    delta = BandLow() - sBandLow[0];
    if (delta == 0)
        return;
    for (i = 0; i < count; i++)
        if (GetMonData(&party[i], MON_DATA_SPECIES) != SPECIES_NONE)
            PW_RaiseMonToLevel(&party[i], GetMonData(&party[i], MON_DATA_LEVEL) + delta);
}

// special: VAR_RESULT = the band's lowest level (the starter's level)
void PW_StoryBandLevel(void)
{
    gSpecialVar_Result = BandLow();
}

// ---------------------------------------------------------------- wild Tera Pokémon (Part 2's trail)
// The next wild battle's Pokémon (setwildbattle first) has VAR_0x8004's Tera Type and Terastallizes on its
// first turn (src/battle_controller_opponent.c). special PW_StoryWildTera before dowildbattle,
// PW_StoryWildTeraEnd after it.
EWRAM_DATA bool8 gPwStoryWildTera = FALSE;

void PW_StoryWildTera(void)
{
    u8 type = gSpecialVar_0x8004;
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_TERA_TYPE, &type);
    gPwStoryWildTera = TRUE;
}

void PW_StoryWildTeraEnd(void)
{
    gPwStoryWildTera = FALSE;
}

// Part 2's stops (VAR_0x8004 = the stop): the wild Tera Pokémon at the band's top (plus a little more for the
// last), set up for dowildbattle
static const struct { u16 species; u8 tera; u8 extra; } sTeraStops[] =
{
    {SPECIES_WOOPER_PALDEA, TYPE_ELECTRIC, 3},   // Virbank Complex
    {SPECIES_PAWMOT,        TYPE_FLYING,   3},   // Nimbasa
    {SPECIES_GARGANACL,     TYPE_ICE,      3},   // Driftveil
    {SPECIES_BOMBIRDIER,    TYPE_STEEL,    3},   // Mistralton
    {SPECIES_TINKATON,      TYPE_DRAGON,   3},   // Opelucid
    {SPECIES_DONDOZO,       TYPE_ICE,      3},   // Humilau
    {SPECIES_KINGAMBIT,     TYPE_GHOST,    6},   // Lacunosa
};

void PW_PaldeaTeraStop(void)
{
    u32 k = gSpecialVar_0x8004;
    u8 type;
    if (k >= ARRAY_COUNT(sTeraStops))
        k = 0;
    CreateScriptedWildMon(sTeraStops[k].species, BandLow() + sTeraStops[k].extra, ITEM_NONE);
    type = sTeraStops[k].tera;
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_TERA_TYPE, &type);
    gPwStoryWildTera = TRUE;
}

// special: VAR_RESULT = Nemona's Part 2 trainer (by the player's starter)
void PW_PaldeaNemonaTrainer(void)
{
    static const u16 sNemona[] = {TRAINER_PW_PALDEA_NEMONA_1A, TRAINER_PW_PALDEA_NEMONA_1B, TRAINER_PW_PALDEA_NEMONA_1C};
    u32 k = VarGet(VAR_PW_PALDEA_STARTER);
    gSpecialVar_Result = sNemona[(k >= 1 && k <= 3) ? k - 1 : 0];
}

// special: the screen tinted for a scene: VAR_0x8004 = 0 back to normal, 1 the Tera crystal's glow, 2 the Violet
// Book's violet, 3 static (AI Sada's glitch, brief), 4 Celebi's green (the time portal), 5 sepia (Hisui, the past),
// 6 Giratina's dark purple. A fade in between keeps the tint (fadescreen saves palettes).
static EWRAM_DATA u16 sTintSaved[PLTT_BUFFER_SIZE] = {0};
static EWRAM_DATA bool8 sTintOn = FALSE;
static EWRAM_DATA u16 sTintColour = 0;
void PW_StoryTint(void)
{
    static const u16 sColours[] = {0, RGB(31, 20, 26), RGB(20, 8, 28), RGB(16, 16, 18), RGB(14, 31, 14),
                                   RGB(26, 20, 11), RGB(10, 2, 14), RGB(20, 2, 4), RGB(12, 26, 31)};   // 7 the blood moon's red, 8 Tera crystal
    u32 k = gSpecialVar_0x8004;
    if (k != 0 && k < ARRAY_COUNT(sColours))
    {
        if (!sTintOn)
            CpuCopy16(gPlttBufferUnfaded, sTintSaved, sizeof(sTintSaved));
        sTintOn = TRUE;
        sTintColour = sColours[k];
        BeginNormalPaletteFade(PALETTES_ALL, 1, 0, 8, sTintColour);
    }
    else
    {
        if (sTintOn)
            CpuCopy16(sTintSaved, gPlttBufferUnfaded, sizeof(sTintSaved));
        sTintOn = FALSE;
        BeginNormalPaletteFade(PALETTES_ALL, 1, 8, 0, sTintColour);
    }
}

// special: the legendary Paradox Pokémon just talked to (VAR_0x8004 = 0-5): VAR_0x8005 its species, set up
// for dowildbattle at Lv 75
static const u16 sParadoxStatics[] =
{
    SPECIES_WALKING_WAKE, SPECIES_GOUGING_FIRE, SPECIES_RAGING_BOLT, SPECIES_IRON_LEAVES, SPECIES_IRON_BOULDER,
    SPECIES_IRON_CROWN,
};

static EWRAM_DATA u8 sParadoxStatic = 0;   // which one (kept through the battle)

void PW_ParadoxStatic(void)
{
    u32 k = gSpecialVar_0x8004 < ARRAY_COUNT(sParadoxStatics) ? gSpecialVar_0x8004 : 0;
    sParadoxStatic = k;
    gSpecialVar_0x8005 = sParadoxStatics[k];
    CreateScriptedWildMon(sParadoxStatics[k], 75, ITEM_NONE);
}

void PW_ParadoxStaticCaught(void)
{
    FlagSet(FLAG_PW_PARADOX_STATIC_START + sParadoxStatic);
}

// ---------------------------------------------------------------- the side statics
// The Loyal Three in Johto once Ogerpon's joined, each holding one of its masks (caught or knocked out, they're
// gone); Pecharunt atop Sprout Tower once all three are (the same); the Treasures of Ruin in later Unova (back on
// re-entry until caught). data/scripts/pw_story_ogerpon.inc and pw_story_paldea.inc
static const struct { u16 species; u8 level; u16 item; } sSideStatics[PW_SIDE_STATIC_COUNT] =
{
    [PW_SIDE_STATIC_OKIDOGI]      = {SPECIES_OKIDOGI,     60, ITEM_CORNERSTONE_MASK},
    [PW_SIDE_STATIC_MUNKIDORI]    = {SPECIES_MUNKIDORI,   60, ITEM_HEARTHFLAME_MASK},
    [PW_SIDE_STATIC_FEZANDIPITI]  = {SPECIES_FEZANDIPITI, 60, ITEM_WELLSPRING_MASK},
    [PW_SIDE_STATIC_PECHARUNT]    = {SPECIES_PECHARUNT,   63, ITEM_NONE},
    [PW_SIDE_STATIC_WO_CHIEN]     = {SPECIES_WO_CHIEN,    70, ITEM_NONE},
    [PW_SIDE_STATIC_WO_CHIEN + 1] = {SPECIES_CHIEN_PAO,   70, ITEM_NONE},
    [PW_SIDE_STATIC_WO_CHIEN + 2] = {SPECIES_TING_LU,     70, ITEM_NONE},
    [PW_SIDE_STATIC_WO_CHIEN + 3] = {SPECIES_CHI_YU,      70, ITEM_NONE},
};

static EWRAM_DATA u8 sSideStatic = 0;   // which one (kept through the battle)

static bool32 LoyalThreeDone(void)
{
    return FlagGet(FLAG_PW_SIDE_STATIC_START + PW_SIDE_STATIC_OKIDOGI)
        && FlagGet(FLAG_PW_SIDE_STATIC_START + PW_SIDE_STATIC_MUNKIDORI)
        && FlagGet(FLAG_PW_SIDE_STATIC_START + PW_SIDE_STATIC_FEZANDIPITI);
}

static bool32 PecharuntHoldsViolet(void)
{
    return LoyalThreeDone() && !FlagGet(FLAG_PW_SIDE_STATIC_START + PW_SIDE_STATIC_PECHARUNT);
}

// special: the side static just talked to (VAR_0x8004): VAR_0x8005 its species, set up for the battle
void PW_SideStatic(void)
{
    u32 k = gSpecialVar_0x8004 < PW_SIDE_STATIC_COUNT ? gSpecialVar_0x8004 : 0;
    sSideStatic = k;
    gSpecialVar_0x8005 = sSideStatics[k].species;
    CreateScriptedWildMon(sSideStatics[k].species, sSideStatics[k].level, sSideStatics[k].item);
}

// special, after its battle: VAR_RESULT 0 still there (got away, or a Treasure of Ruin knocked out), 1 dealt with,
// 2 dealt with and the last of the Loyal Three (Pecharunt's waiting in Violet City)
void PW_SideStaticAfter(void)
{
    u32 k = sSideStatic;
    gSpecialVar_Result = 0;
    if (!(gBattleOutcome == B_OUTCOME_CAUGHT || (k <= PW_SIDE_STATIC_PECHARUNT && gBattleOutcome == B_OUTCOME_WON)))
        return;
    FlagSet(FLAG_PW_SIDE_STATIC_START + k);
    gSpecialVar_Result = (k < PW_SIDE_STATIC_PECHARUNT && LoyalThreeDone()) ? 2 : 1;
}

// ---------------------------------------------------------------- Pecharunt's hold on Violet City
// From the Loyal Three's end until Pecharunt's dealt with: Mochi Mayhem on every Violet City map and Sprout
// Tower, the people there tinted purple, spinning back and forth in place and only talking about mochi (the
// nurse and the clerk too: no healing, no shop), the tower's trainers blind, and four possessed blocking the
// way up (they battle; beaten, they come to and leave)
static const u16 sPecharuntMaps[] =
{
    MAP_VIOLET_CITY_HNS, MAP_VIOLET_CITY_POKEMON_CENTER_HNS, MAP_VIOLET_CITY_MART_HNS, MAP_VIOLET_CITY_TRAINER_SCHOOL_HNS,
    MAP_VIOLET_CITY_HOUSE1_HNS, MAP_VIOLET_CITY_HOUSE2_HNS, MAP_VIOLET_CITY_GYM_HNS,
    MAP_SPROUT_TOWER_1F_HNS, MAP_SPROUT_TOWER_2F_HNS, MAP_SPROUT_TOWER_3F_HNS,
};

static const u16 sSproutBlockers[] =
{
    TRAINER_PW_POSSESSED_LASS, TRAINER_PW_POSSESSED_SAGE, TRAINER_PW_POSSESSED_GENTLEMAN, TRAINER_PW_POSSESSED_BEAUTY,
};

extern const u8 PW_Story_EventScript_Possessed[];
extern const u8 PW_Story_EventScript_SproutBlocker0[];
extern const u8 PW_Story_EventScript_SproutBlocker1[];
extern const u8 PW_Story_EventScript_SproutBlocker2[];
extern const u8 PW_Story_EventScript_SproutBlocker3[];
static const u8 *const sSproutBlockerScripts[] =
{
    PW_Story_EventScript_SproutBlocker0, PW_Story_EventScript_SproutBlocker1, PW_Story_EventScript_SproutBlocker2,
    PW_Story_EventScript_SproutBlocker3,
};

bool32 PW_PecharuntTownAt(u8 mapGroup, u8 mapNum)
{
    u32 i, map = mapNum | (mapGroup << 8);
    for (i = 0; i < ARRAY_COUNT(sPecharuntMaps); i++)
        if (sPecharuntMaps[i] == map)
            return PecharuntHoldsViolet();
    return FALSE;
}

bool32 PW_PecharuntHere(void)
{
    return PW_PecharuntTownAt(gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum);
}

// a person of this map's (not the player, a follower, a Pokémon, an item or a person with nothing to say)
static bool32 IsTownPerson(u32 localId, u16 graphicsId, const u8 *script)
{
    return localId < 0xF0 && graphicsId < OBJ_EVENT_MON && script != NULL
        && !GetObjectEventGraphicsInfo(graphicsId)->inanimate;
}

static bool32 IsPossessed(u32 objectEventId)
{
    struct ObjectEvent *o = &gObjectEvents[objectEventId];
    if (!o->active || o->isPlayer || o->mapNum != gSaveBlock1Ptr->location.mapNum
     || o->mapGroup != gSaveBlock1Ptr->location.mapGroup)
        return FALSE;
    if (PlayerHasFollowerNPC() && objectEventId == GetFollowerNPCObjectId())
        return FALSE;
    return IsTownPerson(o->localId, o->graphicsId, GetObjectEventScriptPointerByObjectEventId(objectEventId));
}

#define PECHARUNT_R 22
#define PECHARUNT_G 6
#define PECHARUNT_B 26
#define PECHARUNT_COEFF 5   // of 16

void PW_PecharuntTintPalette(u16 paletteTag, u8 paletteNum)
{
    u32 i;
    u16 *pal;

    if (paletteNum >= 16 || !PW_PecharuntHere()
     || paletteTag == GetObjectEventGraphicsInfo(GetPlayerAvatarGraphicsIdByCurrentState())->paletteTag)
        return;
    pal = &gPlttBufferUnfaded[OBJ_PLTT_ID(paletteNum)];
    for (i = 1; i < 16; i++)
    {
        s32 r = pal[i] & 31, g = (pal[i] >> 5) & 31, b = (pal[i] >> 10) & 31;
        r += ((PECHARUNT_R - r) * PECHARUNT_COEFF) / 16;
        g += ((PECHARUNT_G - g) * PECHARUNT_COEFF) / 16;
        b += ((PECHARUNT_B - b) * PECHARUNT_COEFF) / 16;
        pal[i] = RGB(r, g, b);
    }
}

void PW_PecharuntSpawnTemplate(struct ObjectEventTemplate *template, u8 mapGroup, u8 mapNum)
{
    if (template->kind == OBJ_KIND_NORMAL && PW_PecharuntTownAt(mapGroup, mapNum)
     && IsTownPerson(template->localId, template->graphicsId, template->script))
        template->movementType = MOVEMENT_TYPE_FACE_DOWN;
}

static EWRAM_DATA u8 sSpinTimer = 0;
static EWRAM_DATA u8 sSpinStep = 0;

void PW_PecharuntFrame(void)
{
    static const u8 sSpin[] = {DIR_SOUTH, DIR_WEST, DIR_NORTH, DIR_EAST, DIR_NORTH, DIR_WEST};
    u32 i;

    if (++sSpinTimer < 10)
        return;
    sSpinTimer = 0;
    if (!PW_PecharuntHere() || ArePlayerFieldControlsLocked())
        return;
    sSpinStep++;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *o = &gObjectEvents[i];
        if (IsPossessed(i) && !o->heldMovementActive)
            ObjectEventTurn(o, sSpin[(sSpinStep + o->localId) % ARRAY_COUNT(sSpin)]);
    }
}

const u8 *PW_PecharuntTalkScript(u8 objectEventId, const u8 *script)
{
    u32 i;
    if (objectEventId >= OBJECT_EVENTS_COUNT || !PW_PecharuntHere() || !IsPossessed(objectEventId))
        return script;
    for (i = 0; i < ARRAY_COUNT(sSproutBlockerScripts); i++)
        if (script == sSproutBlockerScripts[i])
            return script;
    return PW_Story_EventScript_Possessed;
}

// special: Pecharunt dealt with, the town's itself again (the people's colours here and now)
void PW_PecharuntCleared(void)
{
    PW_ReloadObjectEventPalettes();
}

// ---------------------------------------------------------------- Part 4: Geeta's challenge
// special: a Paldean badge won (VAR_0x8004 = the leader, FLAG_PW_PALDEA_BADGE_* order): the badge, the last leader
// (for Rika's interview), and VAR_RESULT = TRUE with all eight
void PW_PaldeaBadgeWon(void)
{
    u32 i, n = 0;
    FlagSet(FLAG_PW_PALDEA_BADGE_KATY + gSpecialVar_0x8004);
    VarSet(VAR_PW_PALDEA_LAST_GYM, gSpecialVar_0x8004);
    for (i = 0; i < 8; i++)
        n += FlagGet(FLAG_PW_PALDEA_BADGE_KATY + i) != 0;
    gSpecialVar_Result = (n == 8);
}

// ---------------------------------------------------------------- side story 3: Hisui
// Unlocked once Celebi's caught and the Sinnoh and Unova Leagues are both beaten
static bool32 HisuiUnlocked(void)
{
    return FlagGet(FLAG_CAUGHT_CELEBI) && FlagGet(FLAG_SN_GAME_CLEAR) && FlagGet(FLAG_PW_UNOVA_CLEAR);
}

// special: VAR_RESULT = the story can start (the news on the TV)
void PW_HisuiUnlocked(void)
{
    gSpecialVar_Result = HisuiUnlocked() && VarGet(VAR_PW_HISUI) == 0;
}

// special: VAR_RESULT = Celebi is in the party
void PW_HisuiCelebiInParty(void)
{
    u32 i;
    gSpecialVar_Result = FALSE;
    for (i = 0; i < PARTY_SIZE; i++)
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == SPECIES_CELEBI
         && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            gSpecialVar_Result = TRUE;
}

// special: the clan leaders beside the player for a scene (VAR_0x8004 Adaman's local id, to the left; VAR_0x8005
// Irida's, to the right); a blocked side puts them a step behind instead
void PW_HisuiPlaceClans(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 x = player->currentCoords.x, y = player->currentCoords.y;
    s16 ax = x - 1, ay = y, ix = x + 1, iy = y;
    if (MapGridGetCollisionAt(ax, ay))
    {
        ay = y + 1;
        if (MapGridGetCollisionAt(ax, ay))
            ax = x;
    }
    if (MapGridGetCollisionAt(ix, iy))
    {
        iy = y + 1;
        if (MapGridGetCollisionAt(ix, iy))
            ix = x;
    }
    if (ax == ix && ay == iy)
        iy++;
    SetObjEventTemplateCoords(gSpecialVar_0x8004, ax - MAP_OFFSET, ay - MAP_OFFSET);
    SetObjEventTemplateCoords(gSpecialVar_0x8005, ix - MAP_OFFSET, iy - MAP_OFFSET);
}

// special: VAR_RESULT = the following NPC is Irida (she walks with the player between the story's scenes)
void PW_HisuiFollowerIsIrida(void)
{
    gSpecialVar_Result = PlayerHasFollowerNPC()
                      && gObjectEvents[GetFollowerNPCObjectId()].graphicsId == OBJ_EVENT_GFX_PW_SIDE_IRIDA;
}

extern const u8 PW_Story_EventScript_HisuiPortal[];
extern const u8 PW_Story_EventScript_HisuiGoingHome[];
extern const u8 PW_Story_EventScript_HisuiShout[];
extern const u8 PW_Story_EventScript_HisuiElder[];

// special: VAR_RESULT = the following NPC is Perrin (side story 4)
void PW_HisuiFollowerIsPerrin(void)
{
    gSpecialVar_Result = PlayerHasFollowerNPC()
                      && gObjectEvents[GetFollowerNPCObjectId()].graphicsId == OBJ_EVENT_GFX_PW_SIDE_PERRIN;
}

// The scenes that start on arrival (once per visit: they set VAR_TEMP_9): the portal in the Ruins of Alph's Ho-Oh
// chamber (the chambers map's top left room), the shout in Celestic Town, Volo in the elder's house
extern const u8 PW_Story_EventScript_OgerponCornered[];
extern const u8 PW_Story_EventScript_TerapagosGym[];
extern const u8 PW_Story_EventScript_TerapagosCrystal[];
static bool32 TerapagosUnlocked(void)
{
    return FlagGet(FLAG_PW_OGERPON_DONE) && FlagGet(FLAG_PW_UNOVA2_CLEAR) && FlagGet(FLAG_PW_PALDEA_DONE);
}

static const u8 *PW_HisuiFrameScript(u16 map)
{
    s16 x = gSaveBlock1Ptr->pos.x, y = gSaveBlock1Ptr->pos.y;
    u32 state = VarGet(VAR_PW_HISUI);
    if (VarGet(VAR_TEMP_9) != 0)
        return NULL;
    if (map == MAP_RUINS_OF_ALPH_PUZZLE_AND_REWARD_CHAMBERS_HNS && x < 10 && y < 11)
    {
        if (state <= 1 && HisuiUnlocked())
            return PW_Story_EventScript_HisuiPortal;
        if (state == 4)
            return PW_Story_EventScript_HisuiGoingHome;
    }
    if (map == MAP_BURNED_TOWER_B1F_HNS && x == 26 && y == 7 && VarGet(VAR_PW_OGERPON) == 1)   // Ogerpon: down the ladder
        return PW_Story_EventScript_OgerponCornered;
    if (map == MAP_UNOVA2_OPELUCID_CITY_Z123 && VarGet(VAR_PW_TERAPAGOS) == 0 && TerapagosUnlocked())   // Terapagos
        return PW_Story_EventScript_TerapagosGym;
    if ((map == MAP_UNOVA2_GIANT_CHASM_Z234 || map == MAP_UNOVA2_GIANT_CHASM_Z604) && VarGet(VAR_PW_TERAPAGOS) >= 2)
        return PW_Story_EventScript_TerapagosCrystal;    // the cave crystallized: its tint on every visit
    if (map == MAP_CELESTIC_TOWN && state == 2)
        return PW_Story_EventScript_HisuiShout;
    if (map == MAP_CELESTIC_TOWN_HOUSE2 && state == 2)
        return PW_Story_EventScript_HisuiElder;
    return NULL;
}

// TryRunOnFrameMapScript: Part 4's scenes that wait for the player: Juniper's call (anywhere outdoors in later Unova,
// once the Paldea story's done and the player is Unova's Champion) and Geeta in Juniper's lab
extern const u8 PW_Story_EventScript_JuniperCall[];
extern const u8 PW_Story_EventScript_LabGeeta[];
extern const u8 PW_Story_EventScript_GateIris[];
extern const u8 PW_Story_EventScript_PaldeaExam[];
const u8 *PW_StoryFrameScript(void)
{
    u8 group = gSaveBlock1Ptr->location.mapGroup;
    u16 map = (group << 8) | gSaveBlock1Ptr->location.mapNum;
    const u8 *hisui = PW_HisuiFrameScript(map);
    if (hisui != NULL)
        return hisui;
    hisui = PW_BallsFrameScript(map);   // the Safari Zone's and Bug-Catching Contest's balls (src/pw_balls.c)
    if (hisui != NULL)
        return hisui;
    if (group < 128 || group > 133)
        return NULL;
    if (VarGet(VAR_PW_PALDEA_LEAGUE) == 0 && FlagGet(FLAG_PW_PALDEA_DONE) && FlagGet(FLAG_PW_UNOVA2_CLEAR)
     && (gMapHeader.mapType == MAP_TYPE_CITY || gMapHeader.mapType == MAP_TYPE_TOWN || gMapHeader.mapType == MAP_TYPE_ROUTE))
        return PW_Story_EventScript_JuniperCall;
    if (VarGet(VAR_PW_PALDEA_LEAGUE) == 1 && map == MAP_UNOVA2_NUVEMA_TOWN_Z396)
        return PW_Story_EventScript_LabGeeta;
    if (map == MAP_UNOVA2_POKEMON_LEAGUE_Z136)
    {
        u32 i;
        for (i = 0; i < 4; i++)   // outside the League: a Paldea run starts over
            FlagClear(FLAG_PW_PALDEA_E4_RUN_START + i);
        if (VarGet(VAR_PW_PALDEA_LEAGUE) == 3 && !FlagGet(FLAG_PW_PALDEA_IRIS_GATE))
            return PW_Story_EventScript_GateIris;
        if (FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE) && !FlagGet(FLAG_PW_PALDEA_IRIS_AFTER))
            return PW_Story_EventScript_GateIris;
    }
    if (map == MAP_UNOVA2_POKEMON_LEAGUE_Z137 && VarGet(VAR_PW_PALDEA_LEAGUE) == 3)
        return PW_Story_EventScript_PaldeaExam;
    return NULL;
}

static bool32 PaldeaFourBeaten(void);

// special: Rika's interview, question VAR_0x8004 (1-4): the choices in STR_VAR_1-3 and VAR_0x8005 the right one
static const u8 *const sRegionNames[] =
{
    [REGION_KANTO] = COMPOUND_STRING("KANTO"), [REGION_JOHTO] = COMPOUND_STRING("JOHTO"),
    [REGION_HOENN] = COMPOUND_STRING("HOENN"), [REGION_SINNOH] = COMPOUND_STRING("SINNOH"),
    [REGION_UNOVA] = COMPOUND_STRING("UNOVA"), [REGION_KALOS] = COMPOUND_STRING("KALOS"),
    [REGION_ALOLA] = COMPOUND_STRING("ALOLA"), [REGION_GALAR] = COMPOUND_STRING("GALAR"),
};
static const u8 *const sLeaderNames[] =   // FLAG_PW_PALDEA_BADGE_* order
{
    COMPOUND_STRING("KATY"), COMPOUND_STRING("BRASSIUS"), COMPOUND_STRING("LARRY"), COMPOUND_STRING("IONO"),
    COMPOUND_STRING("KOFU"), COMPOUND_STRING("RYME"), COMPOUND_STRING("GRUSHA"), COMPOUND_STRING("TULIP"),
};

static void ExamChoices(const u8 *right, const u8 *wrongA, const u8 *wrongB)
{
    u8 *vars[] = {gStringVar1, gStringVar2, gStringVar3};
    u32 k = Random() % 3;
    StringCopy(vars[k], right);
    StringCopy(vars[(k + 1) % 3], wrongA);
    StringCopy(vars[(k + 2) % 3], wrongB);
    gSpecialVar_0x8005 = k;
}

void PW_PaldeaExamSetup(void)
{
    u32 a, b, right;
    switch (gSpecialVar_0x8004)
    {
    case 1:   // your name
        ExamChoices(gSaveBlock2Ptr->playerName, COMPOUND_STRING("FLORIAN"), COMPOUND_STRING("JULIANA"));
        break;
    case 2:   // where you're from: your start region and two others
        right = PW_GetStartRegion();
        if (right >= ARRAY_COUNT(sRegionNames) || sRegionNames[right] == NULL)
            right = REGION_KANTO;
        do a = Random() % ARRAY_COUNT(sRegionNames); while (a == right || sRegionNames[a] == NULL);
        do b = Random() % ARRAY_COUNT(sRegionNames); while (b == right || b == a || sRegionNames[b] == NULL);
        ExamChoices(sRegionNames[right], sRegionNames[a], sRegionNames[b]);
        break;
    case 3:   // the last Gym Leader beaten
        right = VarGet(VAR_PW_PALDEA_LAST_GYM) % 8;
        do a = Random() % 8; while (a == right);
        do b = Random() % 8; while (b == right || b == a);
        ExamChoices(sLeaderNames[right], sLeaderNames[a], sLeaderNames[b]);
        break;
    default:  // Nemona's gift: the menu is in starter order
        gSpecialVar_0x8005 = (VarGet(VAR_PW_PALDEA_STARTER) + 2) % 3;
        break;
    }
}

// special: a Paldean Elite Four member beaten in this run (VAR_0x8004 = 0-3); VAR_RESULT = all four
void PW_PaldeaE4Won(void)
{
    FlagSet(FLAG_PW_PALDEA_E4_RUN_START + gSpecialVar_0x8004);
    gSpecialVar_Result = PaldeaFourBeaten();
}

// ---------------------------------------------------------------- wild Pokémon
// After the docks (FLAG_PW_PALDEA_WILD), the ship's Paldean Pokémon (not legendaries or Paradox Pokémon) turn up in
// a fifth of later Unova's wild encounters, by where the player is; after the vortex (FLAG_PW_PALDEA_PARADOX) the
// past Paradox Pokémon live in Giant Chasm's crater forest, and after the future rift (FLAG_PW_PALDEA_FUTURE) the
// future ones too: a third of its encounters, Lv 60-65. Called from CreateWildMon (not for scripted battles).
static const u16 sPaldeaLand[] =
{
    SPECIES_LECHONK, SPECIES_TAROUNTULA, SPECIES_NYMBLE, SPECIES_PAWMI, SPECIES_TANDEMAUS, SPECIES_FIDOUGH,
    SPECIES_SMOLIV, SPECIES_SQUAWKABILLY_GREEN, SPECIES_CHARCADET, SPECIES_TADBULB, SPECIES_WATTREL, SPECIES_MASCHIFF,
    SPECIES_SHROODLE, SPECIES_BRAMBLIN, SPECIES_TOEDSCOOL, SPECIES_CAPSAKID, SPECIES_RELLOR, SPECIES_FLITTLE,
    SPECIES_BOMBIRDIER, SPECIES_CYCLIZAR, SPECIES_GREAVARD, SPECIES_FLAMIGO, SPECIES_CETODDLE, SPECIES_WOOPER_PALDEA,
};
static const u16 sPaldeaCave[] =
{
    SPECIES_NACLI, SPECIES_GLIMMET, SPECIES_TINKATINK, SPECIES_ORTHWORM, SPECIES_KLAWF, SPECIES_GREAVARD,
    SPECIES_VAROOM, SPECIES_FRIGIBAX, SPECIES_RELLOR,
};
static const u16 sPaldeaWater[] =
{
    SPECIES_FINIZEN, SPECIES_VELUZA, SPECIES_TATSUGIRI_CURLY, SPECIES_TATSUGIRI_DROOPY, SPECIES_TATSUGIRI_STRETCHY,
    SPECIES_DONDOZO, SPECIES_WIGLETT, SPECIES_WOOPER_PALDEA,
};
static const u16 sParadoxPast[] =
{
    SPECIES_GREAT_TUSK, SPECIES_SCREAM_TAIL, SPECIES_BRUTE_BONNET, SPECIES_FLUTTER_MANE, SPECIES_SLITHER_WING,
    SPECIES_SANDY_SHOCKS, SPECIES_ROARING_MOON,
};
static const u16 sParadoxFuture[] =
{
    SPECIES_IRON_TREADS, SPECIES_IRON_BUNDLE, SPECIES_IRON_HANDS, SPECIES_IRON_JUGULIS, SPECIES_IRON_MOTH,
    SPECIES_IRON_THORNS, SPECIES_IRON_VALIANT,
};

// Hisui (side story 3): after the portal (FLAG_PW_HISUI_WILD) the Hisuian Pokémon that ran out of it live in Sinnoh:
// a fifth of its wild encounters, at the encounter's level
static const u16 sHisuiLand[] =
{
    SPECIES_GROWLITHE_HISUI, SPECIES_VOLTORB_HISUI, SPECIES_WYRDEER, SPECIES_KLEAVOR, SPECIES_SNEASEL_HISUI,
    SPECIES_ZORUA_HISUI,
};
static const u16 sHisuiCave[] = {SPECIES_SNEASEL_HISUI, SPECIES_SLIGGOO_HISUI, SPECIES_VOLTORB_HISUI};
static const u16 sHisuiWater[] = {SPECIES_QWILFISH_HISUI, SPECIES_BASCULIN_WHITE_STRIPED, SPECIES_BASCULEGION_M};

u16 PW_StoryWild(u16 species, u8 *level)
{
    bool32 water = TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) || gIsFishingEncounter;
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;

    if (GetCurrentRegion() == REGION_SINNOH && FlagGet(FLAG_PW_HISUI_WILD) && Random() % 5 == 0)
    {
        if (water)
            return sHisuiWater[Random() % ARRAY_COUNT(sHisuiWater)];
        if (gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
            return sHisuiCave[Random() % ARRAY_COUNT(sHisuiCave)];
        return sHisuiLand[Random() % ARRAY_COUNT(sHisuiLand)];
    }
    if (gSaveBlock1Ptr->location.mapGroup < 128 || gSaveBlock1Ptr->location.mapGroup > 133)   // later Unova only
        return species;
    if (map == MAP_UNOVA2_GIANT_CHASM_Z232 && !water && FlagGet(FLAG_PW_PALDEA_PARADOX) && Random() % 3 == 0)
    {
        bool32 future = FlagGet(FLAG_PW_PALDEA_FUTURE) && (Random() & 1);
        *level = 60 + Random() % 6;
        return future ? sParadoxFuture[Random() % ARRAY_COUNT(sParadoxFuture)]
                      : sParadoxPast[Random() % ARRAY_COUNT(sParadoxPast)];
    }
    if (!FlagGet(FLAG_PW_PALDEA_WILD) || Random() % 5 != 0)
        return species;
    if (water)
        return sPaldeaWater[Random() % ARRAY_COUNT(sPaldeaWater)];
    if (gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return sPaldeaCave[Random() % ARRAY_COUNT(sPaldeaCave)];
    return sPaldeaLand[Random() % ARRAY_COUNT(sPaldeaLand)];
}

// ---------------------------------------------------------------- the Paldean starters (the docks)
static const u16 sPaldeaStarters[] = {SPECIES_SPRIGATITO, SPECIES_FUECOCO, SPECIES_QUAXLY};

// special: VAR_0x8004 = the choice (0-2). VAR_PW_PALDEA_STARTER = 1-3, VAR_0x8005 = the species,
// STR_VAR_1 = its name, STR_VAR_2 = Nemona's (the one strong against it)
void PW_PaldeaPickStarter(void)
{
    u32 k = gSpecialVar_0x8004 % 3;
    VarSet(VAR_PW_PALDEA_STARTER, k + 1);
    gSpecialVar_0x8005 = sPaldeaStarters[k];
    StringCopy(gStringVar1, GetSpeciesName(sPaldeaStarters[k]));
    StringCopy(gStringVar2, GetSpeciesName(sPaldeaStarters[(k + 1) % 3]));
}

// special: VAR_RESULT = Nemona's partner id at the docks (by the player's starter)
void PW_PaldeaNemonaDocks(void)
{
    static const u16 sPartners[] = {PARTNER_PW_PALDEA_NEMONA_DOCKS_1, PARTNER_PW_PALDEA_NEMONA_DOCKS_2,
                                    PARTNER_PW_PALDEA_NEMONA_DOCKS_3};
    u32 k = VarGet(VAR_PW_PALDEA_STARTER);
    gSpecialVar_Result = sPartners[(k >= 1 && k <= 3) ? k - 1 : 0];
}

// ---------------------------------------------------------------- who is where
// "hidden" for a person, "fires" for a trigger (triggers run while their flag reads FALSE)
// Part 4: a Paldea run at the League: the first (after the interview) or, after Geeta, with Paldea's League chosen
static bool32 PaldeaRun(void)
{
    if (FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE))
        return VarGet(VAR_PW_LEAGUE_MODE) == 1;
    return VarGet(VAR_PW_PALDEA_LEAGUE) == 4;
}

static bool32 PaldeaFourBeaten(void)
{
    u32 i;
    for (i = 0; i < 4; i++)
        if (!FlagGet(FLAG_PW_PALDEA_E4_RUN_START + i))
            return FALSE;
    return TRUE;
}

// A static Pokémon that wasn't caught slips away: hidden until the map's next loaded (its own flag is computed, so
// removeobject alone would let it back in at the player's next step). Not saved
static EWRAM_DATA u16 sStoryGoneVis = 0;

void PW_StaticGone(struct ScriptContext *ctx)   // the object just talked to
{
    sStoryGoneVis = GetObjectEventFlagIdByLocalIdAndMap(gSpecialVar_LastTalked, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
}

void PW_StaticGoneReset(void)   // a map's being loaded (src/event_data.c, ClearTempFieldEventData)
{
    sStoryGoneVis = 0;
}

bool8 PW_StoryVisFlag(u16 id)
{
    if (id == sStoryGoneVis)
        return TRUE;
    switch (id)
    {
    // later Kanto's Silph Co.: the officer leaves the stairs once Team Rocket's out of the Radio Tower
    case FLAG_STORY_VIS_SILPH_GUARD:
        return FlagGet(FLAG_HIDE_GOLDENROD_ROCKETS);
    case FLAG_STORY_VIS_SILPH_GUARD_ASIDE:
        return !FlagGet(FLAG_HIDE_GOLDENROD_ROCKETS);
    // Ogerpon (side story 5)
    case FLAG_STORY_VIS_OGERPON_DOOR:       // at the Burned Tower once the player's Johto's Champion
        return !(FlagGet(FLAG_HNS_IS_CHAMPION) && VarGet(VAR_PW_OGERPON) == 0);
    case FLAG_STORY_VIS_OGERPON_THEATER:    // the theater rematch, but not while Kieran's away in Unova
        return !(FlagGet(FLAG_PW_OGERPON_DONE) && (VarGet(VAR_PW_TERAPAGOS) == 0 || FlagGet(FLAG_PW_TERAPAGOS_DONE)));
    // Terapagos (side story 6)
    case FLAG_STORY_VIS_TERAPAGOS_GYM:
        return !(TerapagosUnlocked() && VarGet(VAR_PW_TERAPAGOS) == 0);
    case FLAG_STORY_VIS_TERAPAGOS_CAMP:
        return VarGet(VAR_PW_TERAPAGOS) != 1;
    case FLAG_STORY_VIS_TERAPAGOS_ARVEN:
        return VarGet(VAR_PW_TERAPAGOS) != 1 || (FlagGet(FLAG_PW_SHADOW_UNOVA_DONE) && !FlagGet(FLAG_PWFR_FINISHED));
    case FLAG_STORY_VIS_TERAPAGOS_CHAMBER:
        return VarGet(VAR_PW_TERAPAGOS) != 2;
    case FLAG_STORY_VIS_TERAPAGOS_THEATER:
        return !FlagGet(FLAG_PW_TERAPAGOS_DONE);
    // Blood Moon Ursaluna (side story 4)
    case FLAG_STORY_VIS_URSALUNA_PERRIN:    // in Ilex Forest after the Hisui story, until she joins the player
        return !(FlagGet(FLAG_PW_HISUI_DONE) && VarGet(VAR_PW_URSALUNA) == 0);
    case FLAG_STORY_VIS_URSALUNA:           // in the clearing from Perrin's search on, until caught
        return !(VarGet(VAR_PW_URSALUNA) >= 1 && !FlagGet(FLAG_PW_URSALUNA_CAUGHT));
    case FLAG_STORY_VIS_URSALUNA_CLEARING:
        return VarGet(VAR_PW_URSALUNA) != 1;
    case FLAG_STORY_VIS_PALDEA_DOCKS:   // the trio on Castelia's pier: later Unova, until they've met the player
        return !(FlagGet(FLAG_PW_UNOVA_TIME_SKIP) && VarGet(VAR_PW_PALDEA_STATE) == 0);
    case FLAG_STORY_VIS_PALDEA_VIRBANK:     // Part 2's stops: the trail open, the stop not done
    case FLAG_STORY_VIS_PALDEA_NIMBASA:
    case FLAG_STORY_VIS_PALDEA_DRIFTVEIL:
    case FLAG_STORY_VIS_PALDEA_MISTRALTON:
    case FLAG_STORY_VIS_PALDEA_OPELUCID:
    case FLAG_STORY_VIS_PALDEA_HUMILAU:
        return !(VarGet(VAR_PW_PALDEA_STATE) == 1
                 && !FlagGet(FLAG_PW_PALDEA_STOP_VIRBANK + id - FLAG_STORY_VIS_PALDEA_VIRBANK));
    case FLAG_STORY_VIS_PARADOX_START ... FLAG_STORY_VIS_PARADOX_START + 5:   // the legendary Paradox Pokémon:
        // the past three once the vortex opened, the future three once the rift did, until caught
        return !(FlagGet(id - FLAG_STORY_VIS_PARADOX_START < 3 ? FLAG_PW_PALDEA_PARADOX : FLAG_PW_PALDEA_FUTURE)
                 && !FlagGet(FLAG_PW_PARADOX_STATIC_START + id - FLAG_STORY_VIS_PARADOX_START));
    case FLAG_STORY_VIS_PALDEA_LEADER_KATY ... FLAG_STORY_VIS_PALDEA_LEADER_TULIP:   // Part 4's Gym Leaders
        return !(VarGet(VAR_PW_PALDEA_LEAGUE) == 2
                 && !FlagGet(FLAG_PW_PALDEA_BADGE_KATY + id - FLAG_STORY_VIS_PALDEA_LEADER_KATY));
    case FLAG_STORY_VIS_LAB_GEETA:
        return VarGet(VAR_PW_PALDEA_LEAGUE) != 1;
    case FLAG_STORY_VIS_PALDEA_E4 ... FLAG_STORY_VIS_PALDEA_E4 + 3:   // Part 4: in a Paldea run, until beaten in it
        return !(PaldeaRun() && !FlagGet(FLAG_PW_PALDEA_E4_RUN_START + id - FLAG_STORY_VIS_PALDEA_E4));
    case FLAG_STORY_VIS_EXAM_RIKA:
        return VarGet(VAR_PW_PALDEA_LEAGUE) != 3;
    case FLAG_STORY_VIS_CHAMP_GEETA:
        return !(PaldeaRun() && PaldeaFourBeaten());
    case FLAG_STORY_VIS_GATE_IRIS:
        return !((VarGet(VAR_PW_PALDEA_LEAGUE) == 3 && !FlagGet(FLAG_PW_PALDEA_IRIS_GATE))
                 || (FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE) && !FlagGet(FLAG_PW_PALDEA_IRIS_AFTER)));
    case FLAG_STORY_VIS_LEAGUE_ATTENDANT:
        return !FlagGet(FLAG_PW_PALDEA_LEAGUE_DONE);
    case FLAG_STORY_VIS_CHASM_WAIT:         // Part 3: the camp while the chasm sleeps
        return VarGet(VAR_PW_PALDEA_STATE) != 2;
    // the camp steps aside while the Unova Shadow chapter's last mission plays in the crater; afterwards AI Sada is
    // gone (Vesper took her) and so is Arven (he followed)
    case FLAG_STORY_VIS_CHASM_CAMP:
        return VarGet(VAR_PW_PALDEA_STATE) < 2 || VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_U10 + 1;
    case FLAG_STORY_VIS_CHASM_ARVEN:
        return VarGet(VAR_PW_PALDEA_STATE) < 2 || VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_U10 + 1
            || (FlagGet(FLAG_PW_SHADOW_UNOVA_DONE) && !FlagGet(FLAG_PWFR_FINISHED));
    case FLAG_STORY_VIS_CHASM_SADA:
        return VarGet(VAR_PW_PALDEA_STATE) < 3 || VarGet(VAR_PW_SHADOW_MISSION) == SHADOW_U10 + 1
            || (FlagGet(FLAG_PW_SHADOW_UNOVA_DONE) && !FlagGet(FLAG_PWFR_FINISHED));
    case FLAG_STORY_VIS_KORAIDON:
        return !(FlagGet(FLAG_PW_PALDEA_PARADOX) && !FlagGet(FLAG_PW_PALDEA_KORAIDON));
    case FLAG_STORY_VIS_MIRAIDON:
        return !(FlagGet(FLAG_PW_PALDEA_FUTURE) && !FlagGet(FLAG_PW_PALDEA_MIRAIDON));
    case FLAG_STORY_VIS_KORAIDON_ROAR:
        return !(FlagGet(FLAG_PW_PALDEA_PARADOX) && !FlagGet(FLAG_PW_PALDEA_KORAIDON) && !FlagGet(FLAG_PW_PALDEA_KORAIDON_ROAR));
    case FLAG_STORY_VIS_MIRAIDON_ROAR:
        return !(FlagGet(FLAG_PW_PALDEA_FUTURE) && !FlagGet(FLAG_PW_PALDEA_MIRAIDON) && !FlagGet(FLAG_PW_PALDEA_MIRAIDON_ROAR));
    case FLAG_STORY_VIS_RIFT:
        return !(VarGet(VAR_PW_PALDEA_STATE) >= 3 && !FlagGet(FLAG_PW_PALDEA_FUTURE) && CheckBagHasItem(ITEM_VIOLET_BOOK, 1));
    // Hisui (side story 3)
    case FLAG_STORY_VIS_HISUI_PORTAL:       // once a day after the clan leaders went home
        return !(FlagGet(FLAG_PW_HISUI_DONE) && !FlagGet(FLAG_PW_HISUI_PAST_DAILY));
    case FLAG_STORY_VIS_HISUI_HOUSE_VOLO:
        return VarGet(VAR_PW_HISUI) != 2;
    case FLAG_STORY_VIS_HISUI_SPEAR_VOLO:
    case FLAG_STORY_VIS_HISUI_SPEAR:
        return VarGet(VAR_PW_HISUI) != 3;
    case FLAG_STORY_VIS_HISUI_EMMET:        // waiting from the news until Ingo's home
        return !(VarGet(VAR_PW_HISUI) >= 1 && !FlagGet(FLAG_PW_INGO_HOME));
    case FLAG_STORY_VIS_HISUI_WARDEN:
        return !(FlagGet(FLAG_PW_HISUI_DONE) && !FlagGet(FLAG_PW_INGO_HOME));
    case FLAG_STORY_VIS_HISUI_INGO_HOME:
        return !FlagGet(FLAG_PW_INGO_HOME) || FlagGet(0x62FC);
    case FLAG_STORY_VIS_NIMBASA_INGO:       // Nimbasa's own Ingo: gone from the news on (the story's Ingo takes over)
        return FlagGet(0x62FC) || VarGet(VAR_PW_HISUI) >= 1;
    case FLAG_STORY_VIS_NIMBASA_EMMET:      // Nimbasa's own Emmet: back once Ingo's home
        return FlagGet(0x62FC) || (VarGet(VAR_PW_HISUI) >= 1 && !FlagGet(FLAG_PW_INGO_HOME));
    // the side statics: the Loyal Three after Ogerpon, Pecharunt after them, the Treasures of Ruin in later Unova
    case FLAG_STORY_VIS_SIDE_STATIC_START ... FLAG_STORY_VIS_SIDE_STATIC_START + PW_SIDE_STATIC_COUNT - 1:
    {
        u32 k = id - FLAG_STORY_VIS_SIDE_STATIC_START;
        if (FlagGet(FLAG_PW_SIDE_STATIC_START + k))
            return TRUE;
        if (k < PW_SIDE_STATIC_PECHARUNT)
            return !FlagGet(FLAG_PW_OGERPON_DONE);
        if (k == PW_SIDE_STATIC_PECHARUNT)
            return !LoyalThreeDone();
        return !FlagGet(FLAG_PW_UNOVA_TIME_SKIP);
    }
    case FLAG_STORY_VIS_SPROUT_BLOCKER ... FLAG_STORY_VIS_SPROUT_BLOCKER + 3:   // Pecharunt's possessed, until beaten
        return !(PecharuntHoldsViolet() && !HasTrainerBeenFought(sSproutBlockers[id - FLAG_STORY_VIS_SPROUT_BLOCKER]));
    // Zarude and Dada Zarude (data/scripts/pw_zarude.inc)
    case FLAG_STORY_VIS_ZARUDE:
        return FlagGet(FLAG_PW_ZARUDE_CAUGHT);
    case FLAG_STORY_VIS_DADA_ATTACK:
        return FlagGet(FLAG_PW_DADA_SAVED);
    case FLAG_STORY_VIS_DADA_BOY:
        return FlagGet(FLAG_PW_DADA_CAUGHT);
    case FLAG_STORY_VIS_DADA_ZARUDE:
        return !FlagGet(FLAG_PW_DADA_SAVED) || FlagGet(FLAG_PW_DADA_CAUGHT);
    // Marshadow, once a Unova League is beaten (data/scripts/pw_marshadow.inc). In Black's Unova not before Alder's
    // own scene up there is over (Black's flag 0x30C: he's gone)
    case FLAG_STORY_VIS_MARSHADOW_DUO:
    case FLAG_STORY_VIS_MARSHADOW:
        if (!FlagGet(FLAG_PW_UNOVA_CLEAR) && !FlagGet(FLAG_PW_UNOVA2_CLEAR))
            return TRUE;
        if (gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_UNOVA_CELESTIAL_TOWER_Z342)
         && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_UNOVA_CELESTIAL_TOWER_Z342)
         && !FlagGet(FLAG_UNOVA_START + 0x30C))
            return TRUE;
        return FlagGet(id == FLAG_STORY_VIS_MARSHADOW ? FLAG_PW_MARSHADOW_JOINED : FLAG_PW_MARSHADOW_WON);
    case FLAG_STORY_VIS_MAGEARNA:       // Original Color Magearna in N's old playroom (data/scripts/pw_magearna.inc)
        return FlagGet(FLAG_PW_MAGEARNA_CAUGHT);
    case FLAG_STORY_VIS_MANAPHY_EGG:    // one only, whichever Unova it's found in (data/scripts/pw_manaphy.inc)
        return FlagGet(FLAG_PW_MANAPHY_EGG);
    case FLAG_STORY_VIS_PALDEA_LACUNOSA:    // the last stop: after the other six
    {
        u32 i;
        if (VarGet(VAR_PW_PALDEA_STATE) != 1 || FlagGet(FLAG_PW_PALDEA_STOP_LACUNOSA))
            return TRUE;
        for (i = 0; i < 6; i++)
            if (!FlagGet(FLAG_PW_PALDEA_STOP_VIRBANK + i))
                return TRUE;
        return FALSE;
    }
    }
    return TRUE;   // FLAG_STORY_VIS_SCENE and the rest: hidden
}

// The Abyssal Ruins' Manaphy Egg: into the party, or a Box. VAR_RESULT: MON_GIVEN_TO_PARTY / _PC, or MON_CANT_GIVE
void PW_GiveManaphyEgg(struct ScriptContext *ctx)
{
    struct Pokemon mon;
    metloc_u8_t met = METLOC_FATEFUL_ENCOUNTER;   // ("a peculiar Egg", not the hot springs' or the Day Care's)
    bool32 fateful = TRUE;

    CreateEgg(&mon, SPECIES_MANAPHY, FALSE);
    SetMonData(&mon, MON_DATA_MET_LOCATION, &met);
    SetMonData(&mon, MON_DATA_MODERN_FATEFUL_ENCOUNTER, &fateful);
    gSpecialVar_Result = GiveCapturedMonToPlayer(&mon);
}

// Marshadow's scene: the local ids of this Celestial Tower's Shauntal, Marshal and Marshadow
void PW_MarshadowIds(struct ScriptContext *ctx)
{
    bool32 black = gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_UNOVA_CELESTIAL_TOWER_Z342)
                && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_UNOVA_CELESTIAL_TOWER_Z342);

    gSpecialVar_0x8008 = black ? LOCALID_PW_STORY_MARSH_SHAUNTAL : LOCALID_PW_STORY_MARSH2_SHAUNTAL;
    gSpecialVar_0x8009 = black ? LOCALID_PW_STORY_MARSH_MARSHAL : LOCALID_PW_STORY_MARSH2_MARSHAL;
    gSpecialVar_0x800A = black ? LOCALID_PW_STORY_MARSH_MARSHADOW : LOCALID_PW_STORY_MARSH2_MARSHADOW;
}

// ---------------------------------------------------------------- battle music
// The stories' trainers -> their recorded themes (tools/pokemon_world/streamed_music.py). Called from GetBattleBGM.
static const struct { u16 trainerId; u16 song; } sStoryTrainerMusic[] = {
    {TRAINER_PW_MIROR_B, MUS_STREAM_XD_VS_MIROR_B},   // src/pw_miror_b.c
    {TRAINER_PW_PALDEA_NEMONA_1A, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_NEMONA_1B, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_NEMONA_1C, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_NEMONA_2A, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_NEMONA_2B, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_NEMONA_2C, MUS_STREAM_PALDEA_VS_NEMONA},
    {TRAINER_PW_PALDEA_ARVEN_1, MUS_STREAM_PALDEA_VS_ARVEN},
    {TRAINER_PW_PALDEA_PENNY_1, MUS_STREAM_PALDEA_VS_CASSIOPEIA},
    {TRAINER_PW_PALDEA_AI_SADA, MUS_STREAM_PALDEA_VS_AI_PROFESSOR},
    {TRAINER_PW_PALDEA_KATY, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_BRASSIUS, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_LARRY_GYM, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_IONO, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_KOFU, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_RYME, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_GRUSHA, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_TULIP, MUS_STREAM_PALDEA_VS_GYM_LEADER},
    {TRAINER_PW_PALDEA_POPPY, MUS_STREAM_PALDEA_VS_ELITE_FOUR},
    {TRAINER_PW_PALDEA_LARRY_E4, MUS_STREAM_PALDEA_VS_ELITE_FOUR},
    {TRAINER_PW_PALDEA_RIKA, MUS_STREAM_PALDEA_VS_ELITE_FOUR},
    {TRAINER_PW_PALDEA_HASSEL, MUS_STREAM_PALDEA_VS_ELITE_FOUR},
    {TRAINER_PW_PALDEA_GEETA, MUS_STREAM_PALDEA_VS_GEETA},
    {TRAINER_PW_VOLO_1, MUS_STREAM_HISUI_VS_VOLO},
    {TRAINER_PW_VOLO_2, MUS_STREAM_HISUI_VS_VOLO},
    {TRAINER_PW_VOLO_GIRATINA, MUS_STREAM_HISUI_VS_VOLO},
    {TRAINER_PW_VOLO_GIRATINA_ORIGIN, MUS_STREAM_HISUI_VS_VOLO},
    {TRAINER_PW_ADAMAN, MUS_STREAM_HISUI_VS_WIELDER},
    {TRAINER_PW_IRIDA, MUS_STREAM_HISUI_VS_WIELDER},
    {TRAINER_PW_KIERAN_1, MUS_STREAM_PALDEA_VS_KIERAN},
    {TRAINER_PW_KIERAN_2, MUS_STREAM_PALDEA_VS_KIERAN_CHAMPION},   // "This is what I've become!"
    {TRAINER_PW_KIERAN_3, MUS_STREAM_PALDEA_VS_KIERAN_CHAMPION},   // with Terapagos
    {TRAINER_PW_KIERAN_4, MUS_STREAM_PALDEA_VS_KIERAN},            // the daily rematch
};

static EWRAM_DATA u16 sCutInSong = 0;   // the song cut in this battle (0: none yet)

static bool32 IsPaldeaGymLeader(u16 trainerId)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sStoryTrainerMusic); i++)
        if (sStoryTrainerMusic[i].trainerId == trainerId)
            return sStoryTrainerMusic[i].song == MUS_STREAM_PALDEA_VS_GYM_LEADER;
    return FALSE;
}

u16 PW_StoryBattleMusic(void)
{
    u32 i;

    sCutInSong = 0;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     || (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_TRAINER_HILL)))
        return 0;
    for (i = 0; i < ARRAY_COUNT(sStoryTrainerMusic); i++)
        if (sStoryTrainerMusic[i].trainerId == TRAINER_BATTLE_PARAM.opponentA)
            return sStoryTrainerMusic[i].song;
    return 0;
}

// Every battle frame: a Paldean Gym Leader's Pokémon Terastallizes -> the Terastal arrangement; Vesper sends out
// Shadow Lugia in Johto (Mission 10) -> XD's Shadow Lugia battle. Each cuts in once.
void PW_StoryBattleMusicUpdate(void)
{
    u32 battler;
    u16 song = 0;

    if (sCutInSong != 0 || gBattleOutcome != 0 || !(gBattleTypeFlags & BATTLE_TYPE_TRAINER)
     || (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK)))
        return;
    for (battler = 0; battler < gBattlersCount; battler++)
    {
        if (IsOnPlayerSide(battler) || gBattleMons[battler].hp == 0)
            continue;
        if (TRAINER_BATTLE_PARAM.opponentA == TRAINER_PW_SHADOW_J10_VESPER && gBattleMons[battler].species == SPECIES_LUGIA)
            song = MUS_STREAM_XD_VS_SHADOW_LUGIA;
        else if (IsPaldeaGymLeader(TRAINER_BATTLE_PARAM.opponentA) && GetActiveGimmick(battler) == GIMMICK_TERA)
            song = MUS_STREAM_PALDEA_VS_GYM_LEADER_TERA;
    }
    if (song != 0)
    {
        sCutInSong = song;
        PlayBGM(song);
    }
}

// ---------------------------------------------------------------- cutscene effects
// Little field effects the story scenes use in place of describing things in text (see each special's note).

// special: sparkles off an object (VAR_0x8004 its local id, LOCALID_PLAYER the player; on the tile, so on the
// lower half of a person), VAR_0x8005 how many (one every few frames, so the script waits ~5 frames each),
// VAR_0x8006 the colour (0 as is, 1 light blue: steam, 2 green, 3 warm white), VAR_0x8007 the pattern: 0 on it,
// 1 scattered round it, 2 a jet from it past the player's head (3 frames apart)
extern const struct SpritePalette gSpritePalette_SmallSparkle;
static const u16 sSceneSparkleColours[] = {0, RGB(16, 27, 31), RGB(8, 31, 8), RGB(31, 30, 20)};

#define tObj    data[0]
#define tLeft   data[1]
#define tColour data[2]
#define tMode   data[3]
#define tTimer  data[4]
#define tStep   data[5]
#define tCount  data[6]

static void SceneSparkleAt(s32 x, s32 y, u32 colour, s32 jitter)
{
    u32 spriteId, slot;

    gFieldEffectArguments[0] = x - MAP_OFFSET;
    gFieldEffectArguments[1] = y - MAP_OFFSET;
    gFieldEffectArguments[2] = 1;
    spriteId = FieldEffectStart(FLDEFF_SPARKLE);
    if (spriteId >= MAX_SPRITES)
        return;
    if (jitter)
    {
        gSprites[spriteId].x += (s32)(Random() % (jitter * 2 + 1)) - jitter;
        gSprites[spriteId].y += (s32)(Random() % (jitter * 2 + 1)) - jitter;
    }
    slot = IndexOfSpritePaletteTag(FLDEFF_PAL_TAG_SMALL_SPARKLE);
    if (slot != 0xFF && colour < ARRAY_COUNT(sSceneSparkleColours))
    {
        // recoloured from the sparkle's own palette, in the unfaded buffer too (the weather redraws from it)
        const u16 *src = gSpritePalette_SmallSparkle.data;
        u16 *dst = &gPlttBufferUnfaded[OBJ_PLTT_ID(slot)];
        u32 i, t = sSceneSparkleColours[colour];
        for (i = 0; i < 16; i++)
        {
            u32 c = src[i];
            if (colour && i)
                c = RGB((c & 0x1F) + ((s32)((t & 0x1F) - (c & 0x1F)) * 12) / 16,
                        ((c >> 5) & 0x1F) + ((s32)(((t >> 5) & 0x1F) - ((c >> 5) & 0x1F)) * 12) / 16,
                        ((c >> 10) & 0x1F) + ((s32)(((t >> 10) & 0x1F) - ((c >> 10) & 0x1F)) * 12) / 16);
            dst[i] = c;
        }
        CpuCopy16(dst, &gPlttBufferFaded[OBJ_PLTT_ID(slot)], PLTT_SIZE_4BPP);
        UpdateSpritePaletteWithTime(slot);
    }
}

// special: the time of day's light back on the map after a flash or a fade (they leave the plain colours)
void PW_SceneRetint(void)
{
    UpdatePalettesWithTime(PALETTES_ALL);
}

static void Task_SceneSparkles(u8 taskId)
{
    struct Task *t = &gTasks[taskId];
    struct ObjectEvent *obj = &gObjectEvents[t->tObj];
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    s32 x = obj->currentCoords.x, y = obj->currentCoords.y, ex, ey, n;

    if (--t->tTimer > 0)
        return;
    t->tTimer = t->tMode == 2 ? 3 : 5;
    switch (t->tMode)
    {
    case 1:
        x += (s32)(Random() % 3) - 1;
        y += (s32)(Random() % 3) - 1;
        SceneSparkleAt(x, y, t->tColour, 5);
        break;
    case 2:
        ex = player->currentCoords.x + (player->currentCoords.x > x ? 2 : player->currentCoords.x < x ? -2 : 0);
        ey = player->currentCoords.y - 1;
        n = t->tCount > 1 ? t->tCount - 1 : 1;
        SceneSparkleAt(x + (ex - x) * t->tStep / n, y + (ey - y) * t->tStep / n, t->tColour, 6);
        break;
    default:
        SceneSparkleAt(x, y, t->tColour, 4);
        break;
    }
    t->tStep++;
    if (--t->tLeft <= 0)
        DestroyTask(taskId);
}

static bool32 SceneObject(u32 localId, u8 *objId)
{
    if (localId == LOCALID_PLAYER)
    {
        *objId = gPlayerAvatar.objectEventId;
        return TRUE;
    }
    return !TryGetObjectEventIdByLocalIdAndMap(localId, gSaveBlock1Ptr->location.mapNum,
                                               gSaveBlock1Ptr->location.mapGroup, objId);
}

void PW_SceneSparkles(void)
{
    u8 objId, taskId;

    if (!SceneObject(gSpecialVar_0x8004, &objId) || gSpecialVar_0x8005 == 0)
        return;
    taskId = CreateTask(Task_SceneSparkles, 80);
    gTasks[taskId].tObj = objId;
    gTasks[taskId].tLeft = gSpecialVar_0x8005;
    gTasks[taskId].tCount = gSpecialVar_0x8005;
    gTasks[taskId].tColour = gSpecialVar_0x8006;
    gTasks[taskId].tMode = gSpecialVar_0x8007;
    gTasks[taskId].tTimer = 1;
}

// special (then waitstate): an object (VAR_0x8004) lifts off the ground, hovers, and drifts into the player's
// hands, then is hidden (the script removes it). The Zygarde Cube.
static void Task_SceneFloat(u8 taskId)
{
    struct Task *t = &gTasks[taskId];
    struct ObjectEvent *obj;
    struct Sprite *s, *p;
    s32 k;

    if (t->tObj >= OBJECT_EVENTS_COUNT)
    {
        ScriptContext_Enable();
        DestroyTask(taskId);
        return;
    }
    obj = &gObjectEvents[t->tObj];
    s = &gSprites[obj->spriteId];
    p = &gSprites[gPlayerAvatar.spriteId];
    k = ++t->tTimer;
    obj->fixedPriority = TRUE;
    s->subpriority = 0;
    if (k <= 32)
        s->y2 = -(k * 14) / 32;                           // rising
    else if (k <= 64)
        s->y2 = -14 - ((k / 8) & 1);                       // hovering, humming
    else if (k <= 96)
    {
        k -= 64;                                           // into the player's hands
        s->x2 = (p->x - s->x) * k / 32;
        s->y2 = -14 + ((p->y + 2 - s->y) + 14) * k / 32;
    }
    else
    {
        obj->invisible = TRUE;
        s->x2 = s->y2 = 0;
        obj->fixedPriority = FALSE;
        ScriptContext_Enable();
        DestroyTask(taskId);
    }
}

void PW_SceneFloatToPlayer(void)
{
    u8 objId, taskId = CreateTask(Task_SceneFloat, 80);

    gTasks[taskId].tObj = SceneObject(gSpecialVar_0x8004, &objId) ? objId : OBJECT_EVENTS_COUNT;
    gTasks[taskId].tTimer = 0;
}

// special (then waitstate), right after addobject: the object bursts up out of the ground in a puff (like the
// Trainers hiding in the ash on Hoenn's Route 113) and lands facing the way it faces. VAR_0x8004 its local id.
static void Task_ScenePopOut(u8 taskId)
{
    struct Task *t = &gTasks[taskId];
    struct ObjectEvent *obj = &gObjectEvents[t->tObj];

    switch (t->tStep)
    {
    case 0:
        obj->invisible = TRUE;
        gFieldEffectArguments[0] = obj->currentCoords.x;
        gFieldEffectArguments[1] = obj->currentCoords.y;
        gFieldEffectArguments[2] = gSprites[obj->spriteId].subpriority - 1;
        gFieldEffectArguments[3] = 2;
        t->tColour = FieldEffectStart(FLDEFF_ASH_PUFF);
        PlaySE(SE_M_DIG);
        t->tStep++;
        break;
    case 1:
        if (t->tColour >= MAX_SPRITES || gSprites[t->tColour].animCmdIndex >= 2 || ++t->tTimer > 40)
        {
            obj->invisible = FALSE;
            ObjectEventClearHeldMovementIfFinished(obj);
            ObjectEventSetHeldMovement(obj, GetJumpInPlaceMovementAction(obj->facingDirection));
            PlaySE(SE_LEDGE);
            t->tTimer = 0;
            t->tStep++;
        }
        break;
    default:
        if ((!FieldEffectActiveListContains(FLDEFF_ASH_PUFF) && ObjectEventClearHeldMovementIfFinished(obj))
         || ++t->tTimer > 90)
        {
            ScriptContext_Enable();
            DestroyTask(taskId);
        }
        break;
    }
}

void PW_ScenePopOut(void)
{
    u8 objId, taskId;

    taskId = CreateTask(Task_ScenePopOut, 80);
    if (!SceneObject(gSpecialVar_0x8004, &objId))
    {
        gTasks[taskId].tObj = gPlayerAvatar.objectEventId;
        gTasks[taskId].tStep = 2;
        gTasks[taskId].tTimer = 1000;
        return;
    }
    gTasks[taskId].tObj = objId;
    gTasks[taskId].tStep = 0;
    gTasks[taskId].tTimer = 0;
}

// special: a scent over the scene like Sweet Scent's (everything but the player and the text boxes eased
// towards a colour): VAR_0x8004 1 on (Pecharunt's sickly sweet peach), 0 off; VAR_0x8005 the speed (0 fast)
static EWRAM_DATA bool8 sSceneScentOn = FALSE;
void PW_SceneScent(void)
{
    static const u16 sScent = RGB(28, 12, 22);
    u32 palettes = ~(1 << (gSprites[gPlayerAvatar.spriteId].oam.paletteNum + 16) | (1 << 13) | (1 << 14) | (1 << 15));

    if (gSpecialVar_0x8004)
    {
        sSceneScentOn = TRUE;
        BeginNormalPaletteFade(palettes, gSpecialVar_0x8005, 0, 9, sScent);
    }
    else if (sSceneScentOn)
    {
        sSceneScentOn = FALSE;
        BeginNormalPaletteFade(palettes, gSpecialVar_0x8005, 9, 0, sScent);
    }
}

// special: Hyperspace's inverted colours (src/pw_kalos.c) ease back to the real ones, for the rest of the visit
// to this map: where Xerneas stands, the forest is green again
static EWRAM_DATA u16 sSceneInverted[BG_PLTT_SIZE / 2] = {0};
static void Task_SceneUninvert(u8 taskId)
{
    struct Task *t = &gTasks[taskId];
    u32 i, k = ++t->tTimer, n = BG_PLTT_SIZE / 2 - 3 * 16;
    s32 r, g, b, c, o;

    for (i = 0; i < n; i++)
    {
        if (i % 16 == 0)
            continue;
        c = sSceneInverted[i];
        o = ~c & 0x7FFF;
        r = (c & 0x1F) + (((o & 0x1F) - (c & 0x1F)) * (s32)k) / 32;
        g = ((c >> 5) & 0x1F) + ((((o >> 5) & 0x1F) - ((c >> 5) & 0x1F)) * (s32)k) / 32;
        b = ((c >> 10) & 0x1F) + ((((o >> 10) & 0x1F) - ((c >> 10) & 0x1F)) * (s32)k) / 32;
        gPlttBufferUnfaded[i] = gPlttBufferFaded[i] = (c & 0x8000) | RGB(r, g, b);
    }
    if (k >= 32)
        DestroyTask(taskId);
}

void PW_SceneUninvert(void)
{
    u8 taskId;

    if (!PW_KalosHyperActive())
        return;
    CpuCopy16(gPlttBufferUnfaded, sSceneInverted, sizeof(sSceneInverted));
    taskId = CreateTask(Task_SceneUninvert, 80);
    gTasks[taskId].tTimer = 0;
}

#undef tObj
#undef tLeft
#undef tColour
#undef tMode
#undef tTimer
#undef tStep
#undef tCount
