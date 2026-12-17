// Pokémon World: the Kalos update in Johto (Team MZ, the Royale, Hyperspace Johto).
// The story and its battles are written in tools/pokemon_world/kalos_script; its trainers are made by
// tools/pokemon_world/kalos_trainers.py, its people and the Royale's spots placed by
// tools/pokemon_world/kalos_world.py. Scripts: data/scripts/pw_kalos.inc (the story) and pw_kalos_world.inc
// (generated: the Royale's Trainers).
#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "pokemon_world.h"
#include "string_util.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/pw_kalos.h"
#include "constants/songs.h"
#include "constants/vars.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "metatile_behavior.h"
#include "wild_encounter.h"
#include "field_effect.h"
#include "fieldmap.h"
#include "overworld.h"
#include "palette.h"
#include "random.h"
#include "regions.h"
#include "script.h"
#include "sound.h"
#include "constants/field_effects.h"
#include "constants/map_types.h"
#include "constants/species.h"

// ---------------------------------------------------------------------------------------------
// Who's who: {FRIEND} is Taunie, or Urbain if the player is Paxton; {HERO} is Paxton, or Harmony if the
// player is Paxton; {CHAMP} is Calem, or Serena if the player is Calem.

static bool32 PlayerIsPaxton(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_PAXTON;
}

static bool32 PlayerIsCalem(void)
{
    return PW_GetPlayerDesign() == PW_DESIGN_CALEM;
}

// Part 5: after {HERO}'s talk, until the battle on the roof, Team MZ is up there
static bool32 OnTheRoof(void)
{
    return FlagGet(FLAG_KALOS_TALK_DONE) && !FlagGet(FLAG_KALOS_ROOF_DONE);
}

u16 PW_KalosGfxId(u16 graphicsId)
{
    switch (graphicsId)
    {
    case OBJ_EVENT_GFX_PW_KALOS_FRIEND:
        return PlayerIsPaxton() ? OBJ_EVENT_GFX_PW_KALOS_URBAIN : OBJ_EVENT_GFX_PW_KALOS_TAUNIE;
    case OBJ_EVENT_GFX_PW_KALOS_HERO:
        return PlayerIsPaxton() ? OBJ_EVENT_GFX_PW_KALOS_HARMONY_NPC : OBJ_EVENT_GFX_PW_KALOS_PAXTON_NPC;
    case OBJ_EVENT_GFX_PW_KALOS_CHAMP:
        return PlayerIsCalem() ? OBJ_EVENT_GFX_PW_KALOS_SERENA_NPC : OBJ_EVENT_GFX_PW_KALOS_CALEM_NPC;
    }
    return graphicsId;
}

// special: STR_VAR_1 {FRIEND}, STR_VAR_2 {HERO}, STR_VAR_3 {CHAMP}
void PW_KalosBufferNames(void)
{
    StringCopy(gStringVar1, PlayerIsPaxton() ? COMPOUND_STRING("URBAIN") : COMPOUND_STRING("TAUNIE"));
    StringCopy(gStringVar2, PlayerIsPaxton() ? COMPOUND_STRING("HARMONY") : COMPOUND_STRING("PAXTON"));
    StringCopy(gStringVar3, PlayerIsCalem() ? COMPOUND_STRING("SERENA") : COMPOUND_STRING("CALEM"));
}

// ---------------------------------------------------------------------------------------------
// The Royale: 50 Trainers, two per rank from Z; the rank is how many pairs, in order, are both beaten
// (0 = Z ... 25 = A). Their defeat flags are the first 50 Kalos trainer flags.

static const u8 sRankLetters[] = _("ZYXWVUTSRQPONMLKJIHGFEDCBA");

static bool32 RoyaleBeaten(u32 i)
{
    return FlagGet(FLAG_KALOS_TRAINERS_START + i);
}

static u32 Rank(void)
{
    u32 r = 0;

    while (r < ROYALE_RANKS && RoyaleBeaten(2 * r) && RoyaleBeaten(2 * r + 1))
        r++;
    return r;
}

static void BufferRank(u32 rank)
{
    gStringVar3[0] = sRankLetters[rank];
    gStringVar3[1] = EOS;
}

// specialvar: the player's rank (0 = Z ... 25 = A)
u16 PW_KalosRank(void)
{
    return Rank();
}

// The Royale Card's item icon: its rank's letter, or a crown at Rank A (tools/pokemon_world/badge_art/make.py)
#include "data/pw_royale_card_icons.h"

const u32 *PW_KalosRoyaleCardIcon(void)
{
    u32 rank = FlagGet(FLAG_KALOS_RANK_A) ? ROYALE_RANKS : min(Rank(), ROYALE_RANKS);
    return sRoyaleCardIcons[rank];
}

// special: STR_VAR_3 the player's rank (the Royale Card)
void PW_KalosBufferRank(void)
{
    BufferRank(Rank());
}

// specialvar (VAR_0x8004 = the Trainer): ROYALE_NOT_YET (STR_VAR_3 their rank), _READY or _BEATEN
u16 PW_KalosRoyaleState(void)
{
    u32 i = gSpecialVar_0x8004;

    if (RoyaleBeaten(i))
        return ROYALE_BEATEN;
    if (i / 2 > Rank())
    {
        BufferRank(i / 2);
        return ROYALE_NOT_YET;
    }
    return ROYALE_READY;
}

// special, after beating Trainer VAR_0x8004: VAR_0x8005 the rank-up to show (STR_VAR_3 the new rank),
// VAR_0x8006 the call that comes after it
void PW_KalosRoyaleAfterWin(void)
{
    u32 i = gSpecialVar_0x8004, r = Rank(), n;

    gSpecialVar_0x8005 = ROYALE_RANKUP_NONE;
    gSpecialVar_0x8006 = ROYALE_CALL_NONE;
    if (r > 0 && !FlagGet(FLAG_KALOS_RANK_SHOWN + r))
    {
        for (n = 1; n <= r; n++)
            FlagSet(FLAG_KALOS_RANK_SHOWN + n);
        BufferRank(r);
        if (r == ROYALE_RANKS)
            gSpecialVar_0x8005 = ROYALE_RANKUP_A;
        else if (r == ROYALE_RANK_J)
            gSpecialVar_0x8005 = ROYALE_RANKUP_MEGA;
        else
            gSpecialVar_0x8005 = ROYALE_RANKUP;
    }
    if (i / 2 == ROYALE_RANK_P && !FlagGet(FLAG_KALOS_CALL_LIDA))
    {
        FlagSet(FLAG_KALOS_CALL_LIDA);
        gSpecialVar_0x8006 = ROYALE_CALL_LIDA;
    }
    else if (i / 2 == ROYALE_RANK_H && !FlagGet(FLAG_KALOS_CALL_NAVEEN))
    {
        FlagSet(FLAG_KALOS_CALL_NAVEEN);
        gSpecialVar_0x8006 = ROYALE_CALL_NAVEEN;
    }
}

// ---------------------------------------------------------------------------------------------
// People and triggers (computed flags: "hidden" for a person, "fires" for a trigger)

bool8 PW_KalosVisFlag(u16 id)
{
    switch (id)
    {
    case FLAG_KALOS_VIS_ROYALE:
        return !FlagGet(FLAG_KALOS_JOINED);
    case FLAG_KALOS_VIS_STREET_FRIEND:
        return !FlagGet(FLAG_KALOS_STREET_SCENE);
    case FLAG_KALOS_TRIG_MEET:
        // after Johto's Indigo League, with the Radio Tower freed
        return FlagGet(FLAG_HNS_IS_CHAMPION) && VarGet(VAR_GOLDENROD_CITY_STATE) >= 10
            && !FlagGet(FLAG_KALOS_MET_FRIEND);
    case FLAG_KALOS_VIS_ROOM_KORRINA:
        // (away in Hyperspace with the player, and on the roof)
        return !FlagGet(FLAG_KALOS_ROOM_INTRO) || OnTheRoof()
            || (FlagGet(FLAG_KALOS_HYPER_ARRIVED) && !FlagGet(FLAG_KALOS_BACK_DONE));
    case FLAG_KALOS_VIS_ROOM_HERO:
        // (from Rank A away to the ring and Hyperspace, back after the League; on the roof)
        return (FlagGet(FLAG_KALOS_RANK_A_ROOM) && !FlagGet(FLAG_KALOS_BACK_DONE)) || OnTheRoof();
    case FLAG_KALOS_VIS_ROOM_TEAM:
        return OnTheRoof();
    case FLAG_KALOS_VIS_ROOF_TEAM:
        return !OnTheRoof();
    case FLAG_KALOS_VIS_ROOM_FLOETTE:
        return (FlagGet(FLAG_KALOS_RANK_A_ROOM) && !FlagGet(FLAG_KALOS_BACK_DONE)) || FlagGet(FLAG_KALOS_TALK_DONE);
    case FLAG_KALOS_VIS_ROOM_FLORGES:
        return !FlagGet(FLAG_KALOS_ROOF_DONE);
    case FLAG_KALOS_VIS_RING:
        return !FlagGet(FLAG_KALOS_RING_OPEN);
    case FLAG_KALOS_VIS_RING_SCENE:
        // (the ring scene; Hyperspace's arrival; back home after the League)
        return !FlagGet(FLAG_KALOS_RING_SCENE) && !(PW_KalosHyperActive() && !FlagGet(FLAG_KALOS_HYPER_ARRIVED))
            && !(!PW_KalosHyperActive() && FlagGet(FLAG_KALOS_BACK_SCENE));
    case FLAG_KALOS_TRIG_RING:
        // on the way to {HERO}'s battle on the roof
        return FlagGet(FLAG_KALOS_RANK_A_ROOM) && !FlagGet(FLAG_KALOS_RING_OPEN) && !PW_KalosHyperActive()
            && !FlagGet(FLAG_KALOS_LEAGUE_DONE);
    }
    if (id >= FLAG_KALOS_VIS_HS_START)
    {
        if (!PW_KalosHyperActive())
            return TRUE;
        switch (id)
        {
        case FLAG_KALOS_VIS_HS_CUBE:
            return FlagGet(FLAG_KALOS_CUBE);
        case FLAG_KALOS_VIS_HS_GYM:
        case FLAG_KALOS_VIS_HS_LOBBY:
            return FlagGet(FLAG_KALOS_LEAGUE_DONE);
        case FLAG_KALOS_VIS_HS_SUMMIT:
            return !FlagGet(FLAG_KALOS_LEAGUE_DONE) || FlagGet(FLAG_KALOS_LEGEND + KALOS_LEGEND_HOOPA);
        case FLAG_KALOS_VIS_HS_LEAGUE_RING:
            return TRUE;
        case FLAG_KALOS_VIS_HS_BOTTLE:
            return FlagGet(FLAG_KALOS_PRISON_BOTTLE);
        case FLAG_KALOS_VIS_HS_LEGEND + KALOS_LEGEND_HOOPA:
            return !FlagGet(FLAG_KALOS_LEAGUE_DONE) || FlagGet(FLAG_KALOS_LEGEND + KALOS_LEGEND_HOOPA);
        }
        if (id >= FLAG_KALOS_VIS_HS_LEGEND && id < FLAG_KALOS_VIS_HS_LEGEND + KALOS_LEGENDS)
            return FlagGet(FLAG_KALOS_LEGEND + id - FLAG_KALOS_VIS_HS_LEGEND);
        return FALSE;
    }
    return FALSE;
}

// ---------------------------------------------------------------------------------------------
// Hyperspace Johto (Part 3): through the ring, every Johto map is itself in "hyperspace mode": colours
// inverted, the Ultra Space ripple (src/pw_alola.c), Hyperspace's music, Kalos Pokémon, and nobody
// there but Hyperspace's own (the Nurses stay, so the Pokémon Centers still heal). Johto's own triggers
// and scenes are off. Landing anywhere outside Johto ends it.

// Hyperspace Johto is Johto, plus (Heart & Soul's maps of) the way to the League and Mt. Silver
static bool32 IsHyperPlace(u32 mapsec, u32 mapGroup)
{
    if (GetRegionForSectionId(mapsec) == REGION_JOHTO)
        return TRUE;
    return IsHnsMapGroup(mapGroup) && (mapsec == MAPSEC_INDIGO_PLATEAU || mapsec == MAPSEC_KANTO_VICTORY_ROAD
                                    || mapsec == MAPSEC_ROUTE_23 || mapsec == MAPSEC_MT_SILVER
                                    || mapsec == MAPSEC_ROUTE_28);
}

bool32 PW_KalosHyperActive(void)
{
    return FlagGet(FLAG_KALOS_IN_HYPER) && IsHyperPlace(gMapHeader.regionMapSectionId, gSaveBlock1Ptr->location.mapGroup);
}

bool32 PW_KalosHyperAt(u8 mapGroup, u8 mapNum)
{
    return FlagGet(FLAG_KALOS_IN_HYPER)
        && IsHyperPlace(Overworld_GetMapHeaderByGroupAndId(mapGroup, mapNum)->regionMapSectionId, mapGroup);
}

static bool32 IsCellFlag(u16 flag)
{
    return flag >= FLAG_KALOS_CELLS_START && flag < FLAG_KALOS_CELLS_START + KALOS_CELLS;
}

// src/event_object_movement.c TrySpawnObjectEvents: TRUE keeps a map's person from appearing
bool32 PW_KalosHyperHides(const struct ObjectEventTemplate *template)
{
    u16 flag = template->flagId;
    bool32 hyperOwn = IsCellFlag(flag) || flag == FLAG_KALOS_VIS_RING || flag == FLAG_KALOS_VIS_RING_SCENE
                   || (flag >= FLAG_KALOS_VIS_HS_START && flag < FLAG_KALOS_VIS_START + FLAG_KALOS_VIS_COUNT);

    if (!PW_KalosHyperActive())
        return IsCellFlag(flag);   // (the computed ones hide themselves)
    if (hyperOwn)
        return FALSE;
    return template->graphicsId != OBJ_EVENT_GFX_NURSE && template->graphicsId != OBJ_EVENT_GFX_HNS_NURSE_CHANSEY;
}

// src/field_control_avatar.c: a map's own trigger tiles don't fire in Hyperspace, only the Kalos update's
bool32 PW_KalosHyperSkipsTrigger(u16 var)
{
    return PW_KalosHyperActive() && !(var >= FLAG_KALOS_VIS_START && var < FLAG_KALOS_VIS_START + FLAG_KALOS_VIS_COUNT);
}

// src/script.c: the frame scripts. Hyperspace's own first (the arrival in Goldenrod); a Johto map's own
// frame and warp-in scripts don't run there. *skip: don't look at the map's own.
extern const u8 PW_Kalos_EventScript_HyperArrive[];
extern const u8 PW_Kalos_EventScript_LobbyScene[];
extern const u8 PW_Kalos_EventScript_BackScene[];
extern const u8 PW_Kalos_EventScript_TalkScene[];
static bool32 AtMap(u16 map)
{
    return gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(map) && gSaveBlock1Ptr->location.mapNum == MAP_NUM(map);
}

const u8 *PW_KalosFrameScript(bool8 *skip)
{
    *skip = FALSE;
    if (!PW_KalosHyperActive())
    {
        if (AtMap(MAP_GOLDENROD_CITY_HNS) && FlagGet(FLAG_KALOS_BACK_SCENE))
            return PW_Kalos_EventScript_BackScene;   // home from the League
        if (AtMap(MAP_PW_KALOS_TEAM_MZ_ROOM) && FlagGet(FLAG_KALOS_BACK_DONE) && !FlagGet(FLAG_KALOS_TALK_DONE))
            return PW_Kalos_EventScript_TalkScene;   // Part 5: {HERO}'s talk
        return NULL;
    }
    if (AtMap(MAP_GOLDENROD_CITY_HNS) && !FlagGet(FLAG_KALOS_HYPER_ARRIVED))
        return PW_Kalos_EventScript_HyperArrive;
    if (AtMap(MAP_INDIGO_PLATEAU_POKEMON_CENTER_HNS) && !FlagGet(FLAG_KALOS_LOBBY_SCENE) && !FlagGet(FLAG_KALOS_LEAGUE_DONE))
        return PW_Kalos_EventScript_LobbyScene;
    *skip = !PW_KalosIsOwnMap();
    return NULL;
}

// Part 5 -----------------------------------------------------------------------------------------
// specialvar: the player is Paxton ({FRIEND} is Urbain, {HERO} Harmony: their _ALT trainers)
bool8 PW_KalosPlayerIsPaxton(void)
{
    return PlayerIsPaxton();
}

// specialvar: {HERO}'s rematch: one of the three starters holds its Mega Stone, at random
u16 PW_KalosHeroRematchTrainer(void)
{
    static const u16 sTrainers[2][3] = {
        {TRAINER_PW_KALOS_HERO_REMATCH_MEGANIUM, TRAINER_PW_KALOS_HERO_REMATCH_EMBOAR, TRAINER_PW_KALOS_HERO_REMATCH_FERALIGATR},
        {TRAINER_PW_KALOS_HERO_ALT_REMATCH_MEGANIUM, TRAINER_PW_KALOS_HERO_ALT_REMATCH_EMBOAR,
         TRAINER_PW_KALOS_HERO_ALT_REMATCH_FERALIGATR},
    };
    return sTrainers[PlayerIsPaxton() ? 1 : 0][Random() % 3];
}

// specialvar: the roof's gift: AZ's Floette (Eternal Flower, its original trainer AZ), to the party or the
// PC; the result is givemon's (MON_GIVEN_TO_PARTY, MON_GIVEN_TO_PC, MON_CANT_GIVE)
u16 PW_KalosGiveFloette(void)
{
    static const u8 sAZ[] = _("AZ");
    struct Pokemon mon;
    u32 otId = 0x0B1A3000;   // (no one's: not the player's)
    u16 move = MOVE_LIGHT_OF_RUIN;
    u8 slot = 0;

    CreateMon(&mon, SPECIES_FLOETTE_ETERNAL, 72, Random32(), OTID_STRUCT_PRESET(otId));
    SetMonData(&mon, MON_DATA_OT_NAME, sAZ);
    SetMonData(&mon, MON_DATA_OT_GENDER, &slot);   // (male)
    SetMonMoveSlot(&mon, move, 0);
    return GiveScriptedMonToPlayer(&mon, PARTY_SIZE);
}

// specialvar: a Floette (Eternal Flower) in the party (the window: it lays a flower on the sill)
bool8 PW_KalosHasFloette(void)
{
    u32 i;

    for (i = 0; i < gPlayerPartyCount; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) == SPECIES_FLOETTE_ETERNAL && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            return TRUE;
    }
    return FALSE;
}

// special: {CHAMP} is Serena (the player is Calem)
bool8 PW_KalosChampIsSerena(void)
{
    return PlayerIsCalem();
}

// special: the Hyperspace Ring opens at Goldenrod's crossroads (outside Hyperspace)
bool8 PW_KalosRingPlaceOk(void)
{
    s16 x, y;

    if (PW_KalosHyperActive() || !AtMap(MAP_GOLDENROD_CITY_HNS) || FlagGet(FLAG_KALOS_RING_OPEN))
        return FALSE;
    PlayerGetDestCoords(&x, &y);
    x -= MAP_OFFSET;
    y -= MAP_OFFSET;
    return x >= 30 && x <= 36 && y >= 24 && y <= 29;
}

// The Kalos update's own maps (Team MZ's room, the Hyperspace Gym rooms): their scripts always run
bool32 PW_KalosIsOwnMap(void)
{
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;
    return (map >> 8) == MAP_GROUP(MAP_PW_KALOS_TEAM_MZ_ROOM) && (map & 0xFF) >= MAP_NUM(MAP_PW_KALOS_TEAM_MZ_ROOM);
}

// src/overworld.c (a map is entered): Hyperspace ends outside Johto
void PW_KalosOnEnterMap(void)
{
    if (FlagGet(FLAG_KALOS_IN_HYPER) && !IsHyperPlace(gMapHeader.regionMapSectionId, gSaveBlock1Ptr->location.mapGroup))
        FlagClear(FLAG_KALOS_IN_HYPER);
    // the membership's Royale Card and Team MZ Badge became key items later: saves that joined before get them
    if (FlagGet(FLAG_KALOS_JOINED))
    {
        if (!CheckBagHasItem(ITEM_ROYALE_CARD, 1))
            AddBagItem(ITEM_ROYALE_CARD, 1);
        // the Team MZ Badge is in the Badge Case, not the Bag (saves from before kept it as a key item)
        if (CheckBagHasItem(ITEM_TEAM_MZ_BADGE, 1))
            RemoveBagItem(ITEM_TEAM_MZ_BADGE, 1);
    }
}

// The Gym rooms (tools/pokemon_world/kalos_world.py)
#include "data/pw_kalos_gyms.h"

// A Gym room's or League room's tint (FALSE: not one)
static bool32 CurrentRoomTint(u16 *tint)
{
    u32 i;
    u16 map = (gSaveBlock1Ptr->location.mapGroup << 8) | gSaveBlock1Ptr->location.mapNum;

    for (i = 0; i < KALOS_GYMS; i++)
    {
        if (sKalosGyms[i].room == map)
        {
            *tint = sKalosGyms[i].tint;
            return TRUE;
        }
    }
    for (i = 0; i < ARRAY_COUNT(sKalosLeague); i++)
    {
        if (sKalosLeague[i].room == map)
        {
            *tint = sKalosLeague[i].tint;
            return TRUE;
        }
    }
    return FALSE;
}

// src/overworld.c SetWarpDestination: in Hyperspace, a Johto Gym's door leads to its room instead, and
// (until it's cleared) the Plateau's door to the Elite Four to the Kalos League's first room
void PW_KalosRedirectWarp(s8 *mapGroup, s8 *mapNum, s8 *warpId, s8 *x, s8 *y)
{
    u32 i;
    u16 map = ((u8)*mapGroup << 8) | (u8)*mapNum;

    if (!PW_KalosHyperActive())
        return;
    if (map == MAP_POKEMON_LEAGUE_WILLS_ROOM_HNS && !FlagGet(FLAG_KALOS_LEAGUE_DONE))
    {
        *mapGroup = sKalosLeague[0].room >> 8;
        *mapNum = sKalosLeague[0].room & 0xFF;
        *warpId = WARP_ID_NONE;
        *x = 6;
        *y = 12;
        return;
    }
    for (i = 0; i < KALOS_GYMS; i++)
    {
        if (sKalosGyms[i].gym == map)
        {
            *mapGroup = sKalosGyms[i].room >> 8;
            *mapNum = sKalosGyms[i].room & 0xFF;
            *warpId = 0;
            *x = -1;
            *y = -1;
            return;
        }
    }
}

// src/fieldmap.c, after the map's palettes are loaded: Hyperspace's colours are inverted (a Gym room's
// then tinted halfway to its leader's type)
void PW_KalosTintMapPalettes(void)
{
    u32 i, r, g, b;
    u16 c, t = 0;
    bool32 gym;

    if (!PW_KalosHyperActive())
        return;
    gym = CurrentRoomTint(&t);
    for (i = 0; i < BG_PLTT_SIZE / 2 - 3 * 16; i++)
    {
        if (i % 16 == 0)
            continue;   // (the backdrop/transparent colour)
        c = gPlttBufferUnfaded[i];
        c = (c & 0x8000) | (~c & 0x7FFF);   // (each of R, G, B: 31 - it)
        if (gym)
        {
            r = ((c & 0x1F) + (t & 0x1F)) / 2;
            g = (((c >> 5) & 0x1F) + ((t >> 5) & 0x1F)) / 2;
            b = (((c >> 10) & 0x1F) + ((t >> 10) & 0x1F)) / 2;
            c = RGB(r, g, b);
        }
        gPlttBufferUnfaded[i] = c;
    }
    CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, BG_PLTT_SIZE - 3 * 16 * 2);
}

// src/wild_encounter.c CreateWildMon: Hyperspace's wild Pokémon are Kalos's (by where: on the water, in caves,
// else)
static const u16 sHyperLand[] = {
    SPECIES_DIGGERSBY, SPECIES_FLETCHINDER, SPECIES_TALONFLAME, SPECIES_VIVILLON, SPECIES_PYROAR, SPECIES_GOGOAT,
    SPECIES_PANGORO, SPECIES_FURFROU, SPECIES_MEOWSTIC_M, SPECIES_AROMATISSE, SPECIES_SLURPUFF, SPECIES_HELIOLISK,
    SPECIES_HAWLUCHA, SPECIES_DEDENNE, SPECIES_TREVENANT, SPECIES_FLOETTE, SPECIES_SWIRLIX, SPECIES_SPRITZEE,
};
static const u16 sHyperCave[] = {
    SPECIES_CARBINK, SPECIES_NOIBAT, SPECIES_NOIVERN, SPECIES_HONEDGE, SPECIES_DOUBLADE, SPECIES_KLEFKI,
    SPECIES_SLIGGOO, SPECIES_BERGMITE, SPECIES_AVALUGG, SPECIES_MALAMAR, SPECIES_DEDENNE,
};
static const u16 sHyperWater[] = {
    SPECIES_SKRELP, SPECIES_DRAGALGE, SPECIES_CLAUNCHER, SPECIES_CLAWITZER, SPECIES_BINACLE, SPECIES_BARBARACLE,
};

u16 PW_KalosHyperWild(u16 species, u8 *level)
{
    if (!PW_KalosHyperActive())
        return species;
    *level = 48 + Random() % 9;
    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) || gIsFishingEncounter)
        return sHyperWater[Random() % ARRAY_COUNT(sHyperWater)];
    if (gMapHeader.mapType == MAP_TYPE_UNDERGROUND)
        return sHyperCave[Random() % ARRAY_COUNT(sHyperCave)];
    return sHyperLand[Random() % ARRAY_COUNT(sHyperLand)];
}

// ---------------------------------------------------------------------------------------------
// Walking into the ring goes through it; walking into a Zygarde Cell takes it (no text: a chime; the
// Cube's milestones come with the next step). src/field_player_avatar.c CheckForObjectEventCollision:
// TRUE if the way is now clear.

extern const u8 PW_Kalos_EventScript_RingEnter[];
extern const u8 PW_Kalos_EventScript_CellMilestone[];
static EWRAM_DATA u8 sCellMilestone = 0;

static u32 CellCount(void)
{
    u32 i, n = 0;
    for (i = 0; i < KALOS_CELLS; i++)
        n += FlagGet(FLAG_KALOS_CELLS_START + i);
    return n;
}

// specialvar: how many Cells the Cube holds
u16 PW_KalosCellCount(void)
{
    return CellCount();
}

static bool32 ZygardeDue(void);
static bool32 FindZygardeSpot(void);

bool32 PW_KalosBump(s16 x, s16 y)
{
    u8 id = GetObjectEventIdByXY(x, y);
    struct ObjectEvent *obj;
    u16 flag, gfx;
    u32 n;

    if (id == OBJECT_EVENTS_COUNT || ArePlayerFieldControlsLocked())
        return FALSE;
    obj = &gObjectEvents[id];
    gfx = obj->graphicsId;
    if (gfx == OBJ_EVENT_GFX_PW_KALOS_RING)
    {
        ScriptContext_SetupScript(PW_Kalos_EventScript_RingEnter);
        return FALSE;
    }
    if (gfx != OBJ_EVENT_GFX_PW_KALOS_CELL)
        return FALSE;
    flag = GetObjectEventFlagIdByLocalIdAndMap(obj->localId, obj->mapNum, obj->mapGroup);
    if (!IsCellFlag(flag) || !FlagGet(FLAG_KALOS_CUBE))
        return FALSE;
    RemoveObjectEventByLocalIdAndMap(obj->localId, obj->mapNum, obj->mapGroup);   // (sets its flag)
    FlagSet(flag);
    PlaySE(SE_SHINY);
    n = CellCount();
    if ((n >= 10 && !FlagGet(FLAG_KALOS_CELLS_10) && FindZygardeSpot()) || (n >= 50 && !FlagGet(FLAG_KALOS_CELLS_50))
     || (n >= KALOS_CELLS && !FlagGet(FLAG_KALOS_CELLS_100)))
        sCellMilestone = TRUE;
    return TRUE;
}

// src/field_control_avatar.c, after each step: the Cube's milestones
bool32 PW_KalosOnStep(void)
{
    if (!sCellMilestone && ZygardeDue() && FindZygardeSpot())
        sCellMilestone = TRUE;   // (10 Cells, and now there's room for Zygarde to appear)
    if (!sCellMilestone)
        return FALSE;
    sCellMilestone = FALSE;
    ScriptContext_SetupScript(PW_Kalos_EventScript_CellMilestone);
    return TRUE;
}

// The 10-Cell scene: Zygarde 10% forms on a free tile next to the player (the one they face first). With
// none free (or surfing), it waits: every step looks again (PW_KalosOnStep).
#define LOCALID_PW_KALOS_ZYGARDE 224
static s16 sZygardeX, sZygardeY;
static u8 sZygardeDir;

static bool32 FindZygardeSpot(void)
{
    static const u8 sOrder[][4] = {
        [DIR_SOUTH] = {DIR_SOUTH, DIR_WEST, DIR_EAST, DIR_NORTH},
        [DIR_NORTH] = {DIR_NORTH, DIR_EAST, DIR_WEST, DIR_SOUTH},
        [DIR_WEST]  = {DIR_WEST, DIR_NORTH, DIR_SOUTH, DIR_EAST},
        [DIR_EAST]  = {DIR_EAST, DIR_SOUTH, DIR_NORTH, DIR_WEST},
    };
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 i, facing = player->facingDirection;
    s16 x, y;

    if (TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING | PLAYER_AVATAR_FLAG_UNDERWATER) || facing < DIR_SOUTH || facing > DIR_EAST)
        return FALSE;
    for (i = 0; i < 4; i++)
    {
        u8 dir = sOrder[facing][i];
        x = player->currentCoords.x;
        y = player->currentCoords.y;
        MoveCoords(dir, &x, &y);
        if (GetCollisionAtCoords(player, x, y, dir) == COLLISION_NONE
         && !MetatileBehavior_IsWarpDoor(MapGridGetMetatileBehaviorAt(x, y)))
        {
            sZygardeX = x;
            sZygardeY = y;
            sZygardeDir = dir;
            return TRUE;
        }
    }
    return FALSE;
}

static bool32 ZygardeDue(void)
{
    return FlagGet(FLAG_KALOS_CUBE) && !FlagGet(FLAG_KALOS_CELLS_10) && CellCount() >= 10;
}

// special: Zygarde 10% appears on the tile found, facing the player, who turns to it
void PW_KalosZygardeAppear(void)
{
    static const u8 sFace[] = {
        [DIR_SOUTH] = MOVEMENT_TYPE_FACE_UP, [DIR_NORTH] = MOVEMENT_TYPE_FACE_DOWN,
        [DIR_WEST] = MOVEMENT_TYPE_FACE_RIGHT, [DIR_EAST] = MOVEMENT_TYPE_FACE_LEFT,
    };
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    ObjectEventTurn(player, sZygardeDir);
    gSpecialVar_0x8004 = GetOppositeDirection(sZygardeDir);   // (Zygarde's facing, for its movements)
    SpawnSpecialObjectEventParameterized(OBJ_EVENT_GFX_SPECIES(ZYGARDE_10_AURA_BREAK), sFace[sZygardeDir],
                                         LOCALID_PW_KALOS_ZYGARDE, sZygardeX, sZygardeY, player->currentElevation);
}

// special: ... and goes into the Cube
void PW_KalosZygardeHide(void)
{
    u8 id;

    if (!TryGetObjectEventIdByLocalIdAndMap(LOCALID_PW_KALOS_ZYGARDE, gSaveBlock1Ptr->location.mapNum,
                                            gSaveBlock1Ptr->location.mapGroup, &id))
        RemoveObjectEvent(&gObjectEvents[id]);
}

// specialvar: the Cube's next milestone (0 none, 10, 50, 100), its flag set (10: only with a free tile for
// Zygarde to appear on)
u16 PW_KalosCellMilestone(void)
{
    u32 n = CellCount();

    if (ZygardeDue() && FindZygardeSpot())
    {
        FlagSet(FLAG_KALOS_CELLS_10);
        return 10;
    }
    if (n >= 50 && !FlagGet(FLAG_KALOS_CELLS_50))
    {
        FlagSet(FLAG_KALOS_CELLS_50);
        return 50;
    }
    if (n >= KALOS_CELLS && !FlagGet(FLAG_KALOS_CELLS_100))
    {
        FlagSet(FLAG_KALOS_CELLS_100);
        return 100;
    }
    return 0;
}

// src/item_use.c: the Cube's Forme menu, from 50 Cells (the Kalos update's Cube; any other, always)
bool32 PW_KalosCubeReady(void)
{
    return !FlagGet(FLAG_KALOS_CUBE) || FlagGet(FLAG_KALOS_CELLS_50);
}

// special (100 Cells): every Zygarde the player has awakens Power Construct (its Complete Forme in battle)
void PW_KalosZygardePowerConstruct(void)
{
    u32 i, j;
    u16 species;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        if (species == SPECIES_ZYGARDE_10_AURA_BREAK)
            species = SPECIES_ZYGARDE_10_POWER_CONSTRUCT;
        else if (species == SPECIES_ZYGARDE_50 || species == SPECIES_ZYGARDE)
            species = SPECIES_ZYGARDE_50_POWER_CONSTRUCT;
        else
            continue;
        SetMonData(&gPlayerParty[i], MON_DATA_SPECIES, &species);
        CalculateMonStats(&gPlayerParty[i]);
    }
    (void)j;
}

// ---------------------------------------------------------------------------------------------
// Music (src/pokemon.c GetBattleBGM): 0 if not one of the Kalos update's battles.
// The recorded tracks are MUS_STREAM_KALOS_* (X/Y) and MUS_STREAM_ZA_* (Legends: Z-A), from
// tools/pokemon_world/streamed_music.py. Xerneas, Yveltal and the mythicals are in GetPwLegendaryBGM (src/pokemon.c),
// since they play wherever those Pokémon are met, scripted battles included.
// Each story trainer's song is in src/data/pw_kalos_trainers.h (tools/pokemon_world/kalos_trainers.py); the Royale's
// trainers keep Johto's trainer music.
#include "data/pw_kalos_trainers.h"

u16 PW_KalosBattleMusic(void)
{
    u32 i;

    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_TRAINER_HILL))
        return 0;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return PW_KalosHyperActive() ? MUS_STREAM_ZA_VS_WILD : 0;   // Hyperspace Johto's wild Pokémon
    for (i = 0; sKalosTrainerMusic[i].trainerId != TRAINER_NONE; i++)
    {
        if (sKalosTrainerMusic[i].trainerId == TRAINER_BATTLE_PARAM.opponentA)
            return sKalosTrainerMusic[i].song;
    }
    return 0;
}
