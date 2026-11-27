// Pokémon World: runs Pokémon Black's own event scripts in Unova.
//
// BW's scripts (converted from the owner's ROM by tools/pokemon_world/import_bw.py, see
// bw/vmdata.py) are bytecode for Game Freak's Gen 5 script engine. This interpreter executes
// that bytecode with our engine: messages and yes/no boxes, NPC movement, story flags and
// variables, items, Pokémon, battles, warps, fades and sound. Commands we don't do anything with
// yet (camera moves, special effects, link/online features) are read and skipped, so a script
// always gets to its end.
//
// Our scripts start it with `bwscript <zone>, <script id>` (asm/macros/event.inc): the NPC, sign and
// trigger scripts the converter writes do just that. The interpreter then runs as the script
// context's native function until BW's script ends.
//
// BW's script format (bw/scripts.py): a table of s32 offsets ended by 0xFD13; script id n is entry
// n-1. An instruction is a u16 opcode then its parameters, unpadded (parameter sizes from
// PokeScriptSDK5's BW command list, here as sBwParamSizes). Global script ids (2000+) are looked
// up in BW's range table (sBwGlobalRanges): each range has its own script and text file.
//
// Story state: BW's flags are FLAG_UNOVA_START + n, its saved work variables 0x4000+n are
// VAR_UNOVA_START + n (both in SaveBlock1's Unova block); its temporary work variables
// (0x8000+) live here.

#include "global.h"
#include "bw_script.h"
#include "battle.h"
#include "battle_setup.h"
#include "load_save.h"
#include "daycare.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "egg_hatch.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "item.h"
#include "main.h"
#include "m4a.h"
#include "menu.h"
#include "overworld.h"
#include "palette.h"
#include "constants/party_menu.h"
#include "constants/script_menu.h"
#include "constants/rtc.h"
#include "strings.h"
#include "platform/web3d.h"
#include "pokeball.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "pokerus.h"
#include "pokedex.h"
#include "map_name_popup.h"
#include "list_menu.h"
#include "move_relearner.h"
#include "party_menu.h"
#include "malloc.h"
#include "fieldmap.h"
#include "follower_npc.h"
#include "money.h"
#include "pokemon_world.h"
#include "shop.h"
#include "starter_choose.h"
#include "random.h"
#include "rtc.h"
#include "regions.h"
#include "save.h"
#include "script.h"
#include "script_menu.h"
#include "script_movement.h"
#include "script_pokemon_util.h"
#include "sound.h"
#include "string_util.h"
#include "line_break.h"
#include "text.h"
#include "trainer_see.h"
#include "tv.h"
void ChangePokemonNickname(void);   // src/tv.c (a special, not in tv.h)
#include "constants/battle.h"
#include "constants/event_objects.h"
#include "constants/opponents.h"
#include "constants/flags.h"
#include "constants/rgb.h"
#include "constants/items.h"
#include "constants/map_groups.h"
#include "constants/songs.h"
#include "constants/vars.h"

#ifndef BW_TRACE_ON
#define BW_TRACE_ON 0   // 1: log BW scripts to the browser console
#endif
// BW_TRACE: script starts/ends and skipped commands to the browser console (debugging cutscenes)
#if defined(PLATFORM_WEB) && BW_TRACE_ON
extern void emscripten_log(int flags, const char *format, ...);   // <emscripten.h> clashes with our headers
#define BW_TRACE(...) emscripten_log(1, __VA_ARGS__)
#else
#define BW_TRACE(...)
#endif

// The harness's reference comparison: with gBwRefTrace set (Web_BwRefTrace), every command is logged
// as "[ref] <frame> <op> <next 10 script bytes>", the same form as the trace of real Pokémon Black.
bool8 gBwRefTrace = FALSE;   // not EWRAM_DATA: it must survive battles (which reuse EWRAM)
#ifdef PLATFORM_WEB
extern void emscripten_log(int flags, const char *format, ...);
static void RefTrace(u16 op, const u8 *p, u32 left)
{
    u8 b[10] = {0};
    u32 i;
    for (i = 0; i < 10 && i < left; i++)
        b[i] = p[i];
    emscripten_log(1, "[ref] %u %03x %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x", gMain.vblankCounter1, op,
        b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9]);
}
#endif

struct BwScriptFile { const u8 *data; u32 size; };
struct BwTextFile { const u8 *const *strings; const u32 *count; };
struct BwGlobalRange { u16 first, last, file, text; };
struct BwZone { u16 scripts, text; };
struct BwZoneMap { u16 zone, map, x, y, w, h; };
struct BwMapActors { u16 map; const u8 (*ids)[2]; u8 count; };

#include "data/bw_vm_tables.h"
#include "data/bw_param_sizes.h"     // sBwParamSizes[opcode]: parameter sizes (1, 2, 4), 0-terminated

#define BW_ZONE_TEXT 1024            // a message command's "text file" meaning the running script's own
#define BW_PLAYER_ACTOR 255
#define BW_MAX_FRAMES 12
#define BW_STACK_SIZE 16
#define BW_TEMP_VARS 0x100
#define BW_MAX_STEPS 2000            // instructions per frame before yielding (a safety net)

enum BwWait
{
    BW_WAIT_NONE,
    BW_WAIT_FRAMES,
    BW_WAIT_MESSAGE,     // the message is printing
    BW_WAIT_INPUT,       // A or B
    BW_WAIT_INPUT_ANY,   // A, B or the D-pad (InputWaitLast, Black 0x02159984)
    BW_WAIT_MOVEMENT,
    BW_WAIT_YESNO,
    BW_WAIT_YESNO_DELAY, // YesNoWin's 8 ticks before the menu opens (Black 0x021b0084)
    BW_WAIT_FADE,
    BW_WAIT_FANFARE,
    BW_WAIT_CRY,
    BW_WAIT_BATTLE,
    BW_WAIT_FREEZE,
    BW_WAIT_STARTER,     // the starter choice screen
    BW_WAIT_MENU,        // a list menu (ListMenu*)
    BW_WAIT_PARTY,       // choosing a party Pokémon (CallPokeSelect)
    BW_WAIT_SE,          // a sound effect (SEWait)
    BW_WAIT_DEMO,        // a BW 3D cutscene playing (Call3DDemo)
    BW_WAIT_PROP,        // a building's animation (StaticProp.HndWaitAnm)
    BW_WAIT_CALL,        // an Xtransceiver call, line by line (CallXTransceiver)
    BW_WAIT_FIELD,       // an app (the naming screen...) until we're back on the map
};

struct BwFrame
{
    const u8 *code;
    u32 size;
    u32 pc;
    u16 text;        // the text file its messages come from
    bool8 global;    // a global script (returns with RTEndGlobal)
};

static struct
{
    struct BwFrame frames[BW_MAX_FRAMES];
    u8 depth;
    s32 stack[BW_STACK_SIZE];
    u8 sp;
    u8 cmp;              // last comparison: 0 less, 1 equal, 2 greater
    u8 wait;
    u16 waitFrames;
    u16 yesNoDest;
    u16 battleDest;
    u16 zone;
    u16 talkedActor;
    bool8 messageOpen;
    bool8 locked;
    bool8 immediate;     // a map's on-load script: nothing waits, nothing is shown
    u16 temps[BW_TEMP_VARS];
    u8 movementActor;    // our local id (the last one moved)
    u16 reserved;        // RTReserveScript: run after this one ends
    bool8 captureDemo;   // CallCaptureDemo's battle: put the player's party back after it
    u16 cameraFrames;    // frames left of the event camera's move (EVCameraWait)
    u16 menuDest, menuDefault;
    u8 menuX, menuY, menuCount;
    bool8 menuCancel;
    u16 partyDest;
    u16 demoFrames;
    u8 callId, callLine;
    u32 demoWaited;
    struct ListMenuItem *menuItems;
    const u8 *destList, *destListEnd;   // 0x1CB: the running script's destination table (in its script file)
} sVm;

// Our movement actions, one list per moving actor: BW often starts several actors' movements
// before waiting, and a movement script reads its list while it runs.
#define BW_MOVE_SLOTS 16
static u8 sMoveLists[BW_MOVE_SLOTS][64];
static u16 sMoveOwner[BW_MOVE_SLOTS];  // local id + 1 (the player is 0xFF), 0 = free
static u8 sMoveNext;

// Each actor keeps its own list: the engine's movement script for an actor keeps pointing at it
// even after it's done, so another actor's list must never be written there.
static u8 *MoveListFor(u8 localId)
{
    u32 i;
    for (i = 0; i < BW_MOVE_SLOTS; i++)
        if (sMoveOwner[i] == localId + 1)
            return sMoveLists[i];
    for (i = 0; i < BW_MOVE_SLOTS; i++)
        if (sMoveOwner[i] == 0)
            break;
    if (i == BW_MOVE_SLOTS)
    {
        i = sMoveNext;
        sMoveNext = (sMoveNext + 1) % BW_MOVE_SLOTS;
    }
    sMoveOwner[i] = localId + 1;
    return sMoveLists[i];
}

// Actors BW's scripts add with ActorNew: BW actor id -> our local id, for this map.
#define BW_DYN_ACTORS 8
#define BW_DYN_LOCALID_FIRST 0xE0
static u16 sDynActors[BW_DYN_ACTORS];   // BW actor id + 1 (0 = free)

#include "data/bw_obj_gfx.h"   // sBwObjGfx: BW objCode -> our graphics id (bw/sprites.py)

// --- variables and flags

static u16 *BwVarPtr(u16 id)
{
    if (id >= 0x4000 && id < 0x4000 + UNOVA_VARS_COUNT)
        return GetVarPointer(VAR_UNOVA_START + (id - 0x4000));
    if (id >= 0x8000 && id < 0x8000 + BW_TEMP_VARS)
        return &sVm.temps[id - 0x8000];
    return NULL;
}

static u16 BwVarGet(u16 id)
{
    u16 *p = BwVarPtr(id);
    return p ? *p : 0;
}

static void BwVarSet(u16 id, u16 value)
{
    u16 *p = BwVarPtr(id);
    if (p)
        *p = value;
}

// A "flex" parameter: a variable's value if it names one, else itself.
static u16 BwFlex(u16 v)
{
    if (v >= 0x4000 && v < 0xC000)
        return BwVarGet(v);
    return v;
}

static u16 BwFlagId(u16 flag)
{
    flag = BwFlex(flag);
    if (flag == 0 || flag >= UNOVA_FLAGS_COUNT)   // Black 0x02014388: flag 0 has no storage
        return 0;
    return FLAG_UNOVA_START + flag;
}

bool32 BwFlagGet(u16 flag)
{
    u16 id = BwFlagId(flag);
    return id ? FlagGet(id) : FALSE;
}

// --- reading the bytecode

static struct BwFrame *Top(void)
{
    return &sVm.frames[sVm.depth - 1];
}

static u8 Read8(void)
{
    struct BwFrame *f = Top();
    return f->pc < f->size ? f->code[f->pc++] : 0;
}

static u16 Read16(void)
{
    u16 lo = Read8();
    return lo | (Read8() << 8);
}

static s32 Read32(void)
{
    u32 lo = Read16();
    return (s32)(lo | ((u32)Read16() << 16));
}

static const u8 *ScriptFileEntry(u16 file, u16 index, u32 *pcOut)
{
    const u8 *d;
    u32 size, n = 0, pos = 0;
    if (file >= ARRAY_COUNT(sBwScriptFiles) || !sBwScriptFiles[file].data)
        return NULL;
    d = sBwScriptFiles[file].data;
    size = sBwScriptFiles[file].size;
    while (pos + 2 <= size && (d[pos] | (d[pos + 1] << 8)) != 0xFD13)
    {
        if (n == index)
        {
            s32 rel = d[pos] | (d[pos + 1] << 8) | (d[pos + 2] << 16) | ((u32)d[pos + 3] << 24);
            *pcOut = pos + 4 + rel;
            return d;
        }
        n++;
        pos += 4;
    }
    return NULL;
}

// Pushes the frame for script id scrid: the zone's own (1..1999) or a global one.
static bool32 PushScript(u16 scrid, u16 zoneScripts, u16 zoneText, bool8 global)
{
    u32 i, pc;
    u16 file = zoneScripts, text = zoneText, index;
    const u8 *d;
    if (sVm.depth >= BW_MAX_FRAMES || scrid == 0)
        return FALSE;
    index = scrid - 1;
    if (scrid >= 2000)
    {
        for (i = 0; i < ARRAY_COUNT(sBwGlobalRanges); i++)
        {
            if (scrid >= sBwGlobalRanges[i].first && scrid <= sBwGlobalRanges[i].last)
                break;
        }
        if (i == ARRAY_COUNT(sBwGlobalRanges))
            return FALSE;
        file = sBwGlobalRanges[i].file;
        text = sBwGlobalRanges[i].text;
        index = scrid - sBwGlobalRanges[i].first;
        global = TRUE;
    }
    d = ScriptFileEntry(file, index, &pc);
    if (!d)
        return FALSE;
    sVm.frames[sVm.depth].code = d;
    sVm.frames[sVm.depth].size = sBwScriptFiles[file].size;
    sVm.frames[sVm.depth].pc = pc;
    sVm.frames[sVm.depth].text = text;
    sVm.frames[sVm.depth].global = global;
    sVm.depth++;
    return TRUE;
}

// --- text

static const u8 *Message(u16 textFile, u16 msgId)
{
    u16 file = (textFile == BW_ZONE_TEXT) ? Top()->text : textFile;
    msgId = BwFlex(msgId);
    if (file >= ARRAY_COUNT(sBwTextFiles) || !sBwTextFiles[file].strings || msgId >= *sBwTextFiles[file].count)
        return NULL;
    return sBwTextFiles[file].strings[msgId];
}

// BW's lines are laid out for the DS's wider text box: a page with a line too wide for ours is
// wrapped again to fit (two lines, scrolling like ours). Pages with control codes (colours...)
// keep BW's breaks, since the line breaker can't step over them.
#define BW_TEXT_WIDTH 208   // our field message box (27 tiles), less room for the "more" arrow

static bool32 PageTooWide(u8 *page)
{
    u8 *p = page, *line = page;
    for (;; p++)
    {
        u8 c = *p;
        if (c == EXT_CTRL_CODE_BEGIN || c == PLACEHOLDER_BEGIN)
            return FALSE;
        if (c == EOS || c == CHAR_NEWLINE || c == CHAR_PROMPT_SCROLL)
        {
            s32 w;
            *p = EOS;
            w = GetStringWidth(FONT_NORMAL, line, 0);
            *p = c;
            if (w > BW_TEXT_WIDTH)
                return TRUE;
            if (c == EOS)
                return FALSE;
            line = p + 1;
        }
    }
}

static void FitPage(u8 *page)
{
    u8 *r, *w;
    bool32 space = TRUE;
    if (!PageTooWide(page))
        return;
    StripLineBreaks(page);
    // one space between words, none at the ends (the line breaker counts one per gap)
    for (r = w = page; *r != EOS; r++)
    {
        if (*r == CHAR_SPACE)
        {
            if (space)
                continue;
            space = TRUE;
        }
        else
        {
            space = FALSE;
        }
        *w++ = *r;
    }
    if (w > page && w[-1] == CHAR_SPACE)
        w--;
    *w = EOS;
    BreakSubStringAutomatic(page, BW_TEXT_WIDTH, 2, FONT_NORMAL, SHOW_SCROLL_PROMPT);
}

static EWRAM_DATA u8 sBwExpanded[1000] = {0};

static void FitMessageToBox(u8 *dst, const u8 *src)
{
    for (;;)
    {
        u8 *page = dst;
        while (*src != EOS && *src != CHAR_PROMPT_CLEAR)
            *dst++ = *src++;
        *dst = EOS;
        FitPage(page);
        dst = page + StringLength(page);
        if (*src == EOS)
            break;
        *dst++ = *src++;   // the page break
    }
    *dst = EOS;
}

static void ShowMessage(const u8 *str)
{
    if (!str || sVm.immediate)
        return;
    StringExpandPlaceholders(sBwExpanded, str);
    FitMessageToBox(gStringVar4, sBwExpanded);
    ShowFieldMessage(gStringVar4);
    sVm.messageOpen = TRUE;
    sVm.wait = BW_WAIT_MESSAGE;
}

static u8 *Buffer(u8 index)
{
    static u8 *const sBuffers[] = {gStringVar1, gStringVar2, gStringVar3};
    return sBuffers[index < 3 ? index : 2];
}

// --- actors

static u8 LocalIdOf(u16 actor)
{
    u32 i, j;
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    actor = BwFlex(actor);
    if (actor == BW_PLAYER_ACTOR)
        return LOCALID_PLAYER;
    for (i = 0; i < BW_DYN_ACTORS; i++)
        if (sDynActors[i] == actor + 1)
            return BW_DYN_LOCALID_FIRST + i;
    for (i = 0; i < ARRAY_COUNT(sBwMapActors); i++)
    {
        if (sBwMapActors[i].map != map)
            continue;
        for (j = 0; j < sBwMapActors[i].count; j++)
            if (sBwMapActors[i].ids[j][0] == actor)
                return sBwMapActors[i].ids[j][1];
    }
    return 0;
}

#include "data/bw_movement.h"   // sBwMoveCodes: BW movement code -> ours (bw/movement.py)

// The map an actor's object belongs to. Black's field is one world: a scene that walks from Nuvema
// Town onto Route 1 keeps its characters (Cheren and Bianca) through the zone change. Ours keeps
// their objects too, but they stay Nuvema's - so a character the scene brought in (a dynamic actor)
// is looked up on whichever map holds it, not only the current one.
static void ActorMap(u8 localId, u8 *mapNum, u8 *mapGroup)
{
    u32 i;
    *mapNum = gSaveBlock1Ptr->location.mapNum;
    *mapGroup = gSaveBlock1Ptr->location.mapGroup;
    if (localId < BW_DYN_LOCALID_FIRST || localId >= BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS)
        return;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        if (gObjectEvents[i].active && !gObjectEvents[i].isPlayer && gObjectEvents[i].localId == localId)
        {
            *mapNum = gObjectEvents[i].mapNum;
            *mapGroup = gObjectEvents[i].mapGroup;
            return;
        }
    }
}

// appends a wait of the given number of frames to a movement list
static u32 AddDelay(u8 *moves, u32 n, u32 frames)
{
    static const u8 sSteps[] = {16, 8, 4, 2, 1};
    static const u8 sActs[] = {MOVEMENT_ACTION_DELAY_16, MOVEMENT_ACTION_DELAY_8, MOVEMENT_ACTION_DELAY_4,
                               MOVEMENT_ACTION_DELAY_2, MOVEMENT_ACTION_DELAY_1};
    u32 k;
    for (k = 0; k < ARRAY_COUNT(sSteps) && n < 63; k++)
        while (frames >= sSteps[k] && n < 63)
        {
            moves[n++] = sActs[k];
            frames -= sSteps[k];
        }
    return n;
}

static u8 OurDir(u16 bwDir);
static struct ObjectEvent *ActorObject(u16 actor);

// A movement list (bw/movement.py's table): each code takes Black's time - where we have no action
// as slow or as long as Black's, ours is padded with a delay (kinds 4 and 5).
static void StartMovement(u16 actor, const u8 *list, u32 limit)
{
    u32 n = 0, i;
    u8 localId = LocalIdOf(actor);
    u8 *moves = localId ? MoveListFor(localId) : sMoveLists[BW_MOVE_SLOTS - 1];
    u8 facing = DIR_SOUTH;               // tracked through the list: 0x65 hops the way the actor faces then
    struct ObjectEvent *obj = ActorObject(actor);
    if (obj && obj->facingDirection >= DIR_SOUTH && obj->facingDirection <= DIR_EAST)
        facing = obj->facingDirection;
    while (limit >= 4 && n < 63)
    {
        u16 code = list[0] | (list[1] << 8);
        u16 count = list[2] | (list[3] << 8);
        const struct BwMoveCode *c;
        if (code == 0xFE)
            break;
        list += 4;
        limit -= 4;
        if (code > 0xFF)
            continue;
        c = &sBwMoveCodes[code];
        if (c->dir != 0xFF)
            facing = OurDir(c->dir);
        switch (c->kind)
        {
        case 1: // a step, turn or jump: count times
            for (i = 0; i < (count ? count : 1) && n < 63; i++)
                moves[n++] = c->action;
            break;
        case 2:
            moves[n++] = c->action;
            break;
        case 3: // wait: frames x count
            n = AddDelay(moves, n, c->frames * (count ? count : 1));
            break;
        case 4: // action padded to Black's length: count times
            for (i = 0; i < (count ? count : 1) && n < 63; i++)
            {
                moves[n++] = c->action;
                n = AddDelay(moves, n, c->frames);
            }
            break;
        case 5: // action in the actor's current facing (our actions go down, up, left, right)
            for (i = 0; i < (count ? count : 1) && n < 63; i++)
            {
                moves[n++] = c->action + (facing - DIR_SOUTH);
                n = AddDelay(moves, n, c->frames);
            }
            break;
        }
    }
    moves[n] = MOVEMENT_ACTION_STEP_END;
    if (localId == 0 || n == 0)
        return;
    sVm.movementActor = localId;
    BW_TRACE("[bw] move %d: %d actions: %d %d %d %d %d %d", localId, n, moves[0], moves[1], moves[2], moves[3], moves[4], moves[5]);
#if BW_TRACE_ON
    {
        u32 k;
        for (k = 0; k < OBJECT_EVENTS_COUNT; k++)
            if (gObjectEvents[k].active && gObjectEvents[k].localId < 3)
                BW_TRACE("[bw]   obj %d at %d,%d", gObjectEvents[k].localId, gObjectEvents[k].currentCoords.x - MAP_OFFSET, gObjectEvents[k].currentCoords.y - MAP_OFFSET);
    }
#endif
    {
        u8 mapNum, mapGroup;
        ActorMap(localId, &mapNum, &mapGroup);
        ScriptMovement_StartObjectMovementScript(localId, mapNum, mapGroup, moves);
    }
}

static void SetActorVisible(u16 actor, bool32 visible)
{
    u8 localId = LocalIdOf(actor), mapNum, mapGroup, id;
    if (!localId || localId == LOCALID_PLAYER)
        return;
    ActorMap(localId, &mapNum, &mapGroup);
    if (visible)
        TrySpawnObjectEvent(localId, mapNum, mapGroup);
    else if (!TryGetObjectEventIdByLocalIdAndMap(localId, mapNum, mapGroup, &id))
        RemoveObjectEvent(&gObjectEvents[id]);   // Black 0x0216cf2c: removes it, leaves its flag alone
}

// --- positions: BW matrix tiles <-> this map's tiles

static const struct BwZoneMap *CurrentZoneMap(void)
{
    u32 i;
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    for (i = 0; i < ARRAY_COUNT(sBwZoneMaps); i++)
        if (sBwZoneMaps[i].map == map)
            return &sBwZoneMaps[i];
    return NULL;
}

static void ToLocal(u16 x, u16 z, s16 *lx, s16 *ly)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    *lx = (s16)x - (m ? m->x : 0);
    *ly = (s16)z - (m ? m->y : 0);
}

static u8 OurDir(u16 bwDir)
{
    static const u8 sDirs[4] = {DIR_NORTH, DIR_SOUTH, DIR_WEST, DIR_EAST};
    return sDirs[bwDir & 3];
}

static struct ObjectEvent *ActorObject(u16 actor)
{
    u8 id, localId = LocalIdOf(actor), mapNum, mapGroup;
    if (!localId)
        return NULL;
    if (localId == LOCALID_PLAYER)
        return &gObjectEvents[gPlayerAvatar.objectEventId];
    ActorMap(localId, &mapNum, &mapGroup);
    if (TryGetObjectEventIdByLocalIdAndMap(localId, mapNum, mapGroup, &id))
        return NULL;
    return &gObjectEvents[id];
}

// Companions: BW's command 0x241 makes Cheren (actor 250) and Bianca (actor 240) walk with you
// out of Nuvema Town and into Route 1's first scene, across the map change; ActorDelete ends it.
#define BW_COMPANION_CHEREN 250
#define BW_COMPANION_BIANCA 240
static const u16 sCompanionObj[][2] = {{BW_COMPANION_CHEREN, 7}, {BW_COMPANION_BIANCA, 134}};
static EWRAM_DATA u16 sCompanions[2] = {0};   // actor id + 1 of each one walking with you
static EWRAM_DATA bool8 sCompanionsSpawned = FALSE;

static void NewActor(u16 x, u16 z, u16 dir, u16 actor, u16 objCode);

// where a companion stands next to the player: Cheren a step ahead on the left, Bianca on the
// right (from the Nuvema scene's choreography: they face each other across the player, and
// Bianca steps up beside the player while Cheren is already a row ahead)
static void SpawnCompanion(u32 k)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    s16 px = gSaveBlock1Ptr->pos.x + (m ? m->x : 0), py = gSaveBlock1Ptr->pos.y + (m ? m->y : 0);
    u16 actor = sCompanionObj[k][0];
    if (sVm.zone == 389)      // Nuvema's exit scene first walks the player to (788, 737), x = 786 + 2
    {
        px = 788;
        py = 737;
    }
    if (actor == BW_COMPANION_CHEREN)
        NewActor(px - 1, py - 1, 1, actor, sCompanionObj[k][1]);
    else
        NewActor(px + 1, py, 1, actor, sCompanionObj[k][1]);
}

static void AddCompanion(u16 actor)
{
    u32 k;
    for (k = 0; k < ARRAY_COUNT(sCompanionObj); k++)
        if (sCompanionObj[k][0] == actor)
        {
            sCompanions[k] = actor + 1;
            SpawnCompanion(k);
        }
}

// a script starting on a new map: bring the companions along
static void SpawnCompanionsHere(void)
{
    u32 k;
    if (sCompanionsSpawned)
        return;
    sCompanionsSpawned = TRUE;
    for (k = 0; k < ARRAY_COUNT(sCompanionObj); k++)
        if (sCompanions[k])
            SpawnCompanion(k);
}

static void DropCompanion(u16 actor)
{
    u32 k;
    for (k = 0; k < ARRAY_COUNT(sCompanionObj); k++)
        if (sCompanions[k] == actor + 1)
            sCompanions[k] = 0;
}

// ActorNew: a character a cutscene brings in
static void NewActor(u16 x, u16 z, u16 dir, u16 actor, u16 objCode)
{
    u32 i, gfx = OBJ_EVENT_GFX_BOY_1;
    s16 lx, ly;
    for (i = 0; i < ARRAY_COUNT(sBwObjGfx); i++)
        if (sBwObjGfx[i][0] == objCode)
            gfx = sBwObjGfx[i][1];
    for (i = 0; i < BW_DYN_ACTORS; i++)
        if (sDynActors[i] == 0 || sDynActors[i] == actor + 1)
            break;
    if (i == BW_DYN_ACTORS)
        return;
    if (sDynActors[i])
    {
        u8 mapNum, mapGroup;
        ActorMap(BW_DYN_LOCALID_FIRST + i, &mapNum, &mapGroup);
        RemoveObjectEventByLocalIdAndMap(BW_DYN_LOCALID_FIRST + i, mapNum, mapGroup);
    }
    sDynActors[i] = actor + 1;
    ToLocal(x, z, &lx, &ly);
    SpawnSpecialObjectEventParameterized(gfx, MOVEMENT_TYPE_FACE_DOWN, BW_DYN_LOCALID_FIRST + i,
                                         lx + MAP_OFFSET, ly + MAP_OFFSET, 3);
    {
        struct ObjectEvent *o = ActorObject(actor);
        if (o)
            ObjectEventTurn(o, OurDir(dir));
    }
}

static void SetActorPos(u16 actor, u16 x, u16 z, u16 dir, bool32 turn)
{
    struct ObjectEvent *o = ActorObject(actor);
    s16 lx, ly;
    if (!o || LocalIdOf(actor) == LOCALID_PLAYER)
        return;            // the player stays where they are (moving them would leave the camera behind)
    ToLocal(x, z, &lx, &ly);
    MoveObjectEventToMapCoords(o, lx + MAP_OFFSET, ly + MAP_OFFSET);
    if (turn)
        ObjectEventTurn(o, OurDir(dir));
}

// a list menu option: BW's text, in our box
static void MenuAdd(u16 msg, u16 uid)
{
    const u8 *str = Message(BW_ZONE_TEXT, msg);
    u8 *name;
    if (!sVm.menuItems)
        sVm.menuItems = AllocZeroed(sizeof(struct ListMenuItem) * 16);
    if (!sVm.menuItems || sVm.menuCount >= 16)
        return;
    if (!str)
        return;
    name = Alloc(100);
    StringExpandPlaceholders(name, str);
    sVm.menuItems[sVm.menuCount].name = name;
    sVm.menuItems[sVm.menuCount].id = uid;
    sVm.menuCount++;
}

static bool32 MenuShow(void)
{
    u32 i, row = 0;
    if (!sVm.menuCount || !sVm.menuItems)
        return FALSE;
    for (i = 0; i < sVm.menuCount; i++)
        if (sVm.menuItems[i].id == sVm.menuDefault)
            row = i;
    if (!ScriptMenu_MultichoiceDynamic(sVm.menuX, sVm.menuY, sVm.menuCount, sVm.menuItems, !sVm.menuCancel, 6, row, 0))
        return FALSE;
    sVm.menuItems = NULL;      // the menu frees them
    sVm.menuCount = 0;
    ScriptContext_Stop();
    sVm.wait = BW_WAIT_MENU;
    return TRUE;
}

// --- warps: a BW zone and tile -> our map and its local tile

static bool32 BwSetZoneWarp(u16 zone, u16 x, u16 z)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBwZoneMaps); i++)
    {
        const struct BwZoneMap *m = &sBwZoneMaps[i];
        if (m->zone == zone && x >= m->x && x < m->x + m->w && z >= m->y && z < m->y + m->h)
        {
            SetWarpDestination(m->map >> 8, m->map & 0xFF, WARP_ID_NONE, x - m->x, z - m->y);
            return TRUE;
        }
    }
    for (i = 0; i < ARRAY_COUNT(sBwZoneMaps); i++)
    {
        if (sBwZoneMaps[i].zone == zone)
        {
            SetWarpDestination(sBwZoneMaps[i].map >> 8, sBwZoneMaps[i].map & 0xFF, WARP_ID_NONE, x % 32, z % 32);
            return TRUE;
        }
    }
    return FALSE;
}

// Black's MapChange* commands push a map-change event (0x02012374) and return 1: the script is
// suspended, not ended, and carries on on the new map. Our warp reloads the field, which resets the
// script context (CB2_LoadMap -> ScriptContext_Init); sVm keeps the script's frames, and the warp's
// field callback starts the interpreter again in the global context once the new map is up (the new
// map's on-load BW scripts leave the suspended VM alone: Script_BwScriptInit).
extern ScrCmdFunc gScriptCmdTable[], gScriptCmdTableEnd[];
static bool8 BwScript_Native(void);

static void FieldCB_BwWarpExit(void)
{
    struct ScriptContext ctx;
    InitScriptContext(&ctx, gScriptCmdTable, gScriptCmdTableEnd);
    SetupNativeScript(&ctx, BwScript_Native);
    ScriptContext_ContinueScript(&ctx);
    ScriptContext_Stop();                   // until the fade-in is over: the task below enables it
    FollowerNPC_WarpSetEnd();
    FieldCB_ContinueScriptHandleMusic();    // the map's music, fade in, then ScriptContext_Enable
}

// FALSE (nothing done: the script goes on here) for a zone we have no map of, or in an on-load script
static bool32 BwMapChange(u16 zone, u16 x, u16 z)
{
    if (sVm.immediate || !BwSetZoneWarp(zone, x, z))
        return FALSE;
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
    if (sVm.locked)                         // the old map's objects go; the new map's start unfrozen
    {
        ScriptMovement_UnfreezeObjectEvents();
        UnfreezeObjectEvents();
        sVm.locked = FALSE;
    }
    sVm.zone = zone;                        // FieldGetZoneID, RTCallGlobal and RTReserveScript see the new zone
    DoWarp();
    gFieldCallback = FieldCB_BwWarpExit;    // DoWarp's own callback would leave the script stopped
    ResetInitialPlayerAvatarState();
    ScriptContext_Stop();
    return TRUE;
}

// --- comparisons

// Black 0x0215932c: unsigned; 0 a < b, 1 equal, 2 a > b
static void Compare(u32 a, u32 b)
{
    sVm.cmp = (a < b) ? 0 : (a == b) ? 1 : 2;
}

static void Push(s32 v)
{
    if (sVm.sp < BW_STACK_SIZE)
        sVm.stack[sVm.sp++] = v;
}

static s32 Pop(void)
{
    return sVm.sp ? sVm.stack[--sVm.sp] : 0;
}

// VMJumpIf / VMCallIf's condition (Black 0x02159670). Pairs with StackCompare: both are Black's own
// sense (1 = true), so they must change together.
static bool32 CondTrue(u8 cond)
{
    static const u8 sCondTable[6][3] = {   // Black 0x021705dc: result for less, equal, greater
        {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {0, 1, 1}, {1, 0, 1},
    };
    if (cond == 0xFF)                      // 0x02159682: pop, jump unless it is 1
        return Pop() != 1;
    if (cond < ARRAY_COUNT(sCondTable) && sVm.cmp < 3)
        return sCondTable[cond][sVm.cmp] == 1;
    return FALSE;                          // Black would read past the table; never used
}

// Black's StackCmp (0x021594e0): unsigned, 1 = true; 6 is OR and 7 is AND of "== 1"
static s32 StackCompare(u16 op, u32 a, u32 b)
{
    switch (op)
    {
    case 0: return a < b;
    case 1: return a == b;
    case 2: return a > b;
    case 3: return a <= b;
    case 4: return a >= b;
    case 5: return a != b;
    case 6: return a == 1 || b == 1;
    case 7: return a == 1 && b == 1;
    }
    return 0;
}

static u16 Item(u16 bw)
{
    bw = BwFlex(bw);
    return bw < ARRAY_COUNT(sBwItems) ? sBwItems[bw] : ITEM_NONE;
}

static u16 Species(u16 dex)
{
    dex = BwFlex(dex);
    return dex < ARRAY_COUNT(sBwSpecies) ? sBwSpecies[dex] : SPECIES_NONE;
}

// --- running

static void SkipParams(u16 op)
{
    const u8 *p = op < ARRAY_COUNT(sBwParamSizes) ? sBwParamSizes[op] : NULL;
    while (p && *p)
    {
        u8 n = *p++;
        while (n--)
            Read8();
    }
}


// --- support for the commands checked against Black's handlers (below)

// MapReplace: BW swaps parts of a map for other versions (the player's room after the first
// battle...). Its on/off states are kept in BW flags past BW's own (2765 on are unused).
#define BW_MAP_REPLACE_FLAG  2780
#define BW_START_FLAGS_FIXED_FLAG 2779   // set once the start flags are Black's own (BwScript_OnEnterMap)
#define BW_MAP_REPLACE_COUNT 32

static EWRAM_DATA u16 sBwPushedSong = 0;
static EWRAM_DATA struct { bool8 used; u16 type, x, z; } sBwProps[8] = {0};   // StaticProp handles

u32 BwMapReplaceBits(void)
{
    u32 i, bits = 0;
    for (i = 0; i < BW_MAP_REPLACE_COUNT; i++)
        if (FlagGet(FLAG_UNOVA_START + BW_MAP_REPLACE_FLAG + i))
            bits |= 1u << i;
    return bits;
}   // BGMPush / BGMPop

static bool32 PartyHasPokerus(void)
{
    u32 k;
    for (k = 0; k < gPlayerPartyCount; k++)
        if (CheckMonPokerus(&gPlayerParty[k]))
            return TRUE;
    return FALSE;
}

// our type -> BW's numbering (Normal 0 ... Dark 16; BW has no Fairy, and no ??? type)
static u16 BwType(u32 type)
{
    static const u8 sTypes[] = {
        [TYPE_NORMAL] = 0, [TYPE_FIGHTING] = 1, [TYPE_FLYING] = 2, [TYPE_POISON] = 3, [TYPE_GROUND] = 4,
        [TYPE_ROCK] = 5, [TYPE_BUG] = 6, [TYPE_GHOST] = 7, [TYPE_STEEL] = 8, [TYPE_FIRE] = 9, [TYPE_WATER] = 10,
        [TYPE_GRASS] = 11, [TYPE_ELECTRIC] = 12, [TYPE_PSYCHIC] = 13, [TYPE_ICE] = 14, [TYPE_DRAGON] = 15,
        [TYPE_DARK] = 16, [TYPE_FAIRY] = 0,
    };
    return type < ARRAY_COUNT(sTypes) ? sTypes[type] : 0;
}

static bool32 PlayerWon(void)
{
    return gBattleOutcome != B_OUTCOME_LOST && gBattleOutcome != B_OUTCOME_DREW && gBattleOutcome != B_OUTCOME_FORFEITED;
}

// Black's last battle result code (0x02012a44(fieldsys), 0..6) and what the wild-battle commands make of
// it: WildBattleIsVictory = column 0 of the table at 0x021725d8 (5 bytes per code) == 0 ? 1 : 0 (via
// 0x0216efa8), WildBattleGetResult = the byte table at 0x021725b8 (0xFF -> 1, via 0x0216efcc).
static const u8 sBwBattleVictory[7] = {0, 1, 0, 1, 1, 1, 0};
static const u8 sBwBattleResult[7]  = {1, 2, 1, 1, 1, 0, 0};

// unverified: which of Black's codes our outcomes are - Black's battle engine sets the code and was not
// traced. This mapping only follows the two tables' shape (code 1 the one 2-result win, 5 the one
// 0-result one, 0 and 2 the not-won ones); it keeps 0x17B as our PlayerWon().
static u8 BwBattleCode(void)
{
    switch (gBattleOutcome & ~B_OUTCOME_LINK_BATTLE_RAN)
    {
    case B_OUTCOME_WON:             return 1;
    case B_OUTCOME_CAUGHT:          return 5;
    case B_OUTCOME_DREW:            return 2;
    case B_OUTCOME_LOST:
    case B_OUTCOME_FORFEITED:       return 0;
    case B_OUTCOME_MON_FLED:
    case B_OUTCOME_MON_TELEPORTED:  return 4;
    default:                        return 3;   // ran, teleported, out of Safari Balls
    }
}

// --- Black's Pokédex state (0x1CE-0x1D2): its save keeps a National Dex bit ([dex+4] bit 0, 0x0200ca28 /
// 0x0200ca38) and a field at bits 1..10 (0x0200ca40). Ours: BW flags past Black's own (2765-2778 unused).
#define BW_NATIONAL_DEX_FLAG  2777
#define BW_DEX_MODE1_FLAG     2776

enum { BW_DEX_NATIONAL_CAUGHT, BW_DEX_UNOVA_SEEN, BW_DEX_UNOVA_CAUGHT };

// species Black leaves out of its completion counts (0x0209de2c national, 0x0209de20 Unova)
static const u16 sBwDexSkipNational[] = {151, 251, 385, 386, 489, 490, 491, 492, 493, 645, 646, 647, 648, 649, 494};
static const u16 sBwDexSkipUnova[] = {645, 646, 647, 648, 649, 494};

static bool32 BwDexSkips(u16 dex, const u16 *list, u32 n)
{
    u32 i;
    for (i = 0; i < n; i++)
        if (list[i] == dex)
            return TRUE;
    return FALSE;
}

// Black's counts (Unova 0x0200cf54 caught / 0x0200d0f8 seen: the species with a Unova number, 494..649;
// national caught 0x0200cf28); `complete` applies the skip lists (0x0200d298 / 0x0200d310 / 0x0200d368).
// unverified: whether 0x0200cf28 skips any species (not read). Our Pokédex is shared with the other
// regions, so "caught" includes Pokémon caught before Unova.
static u16 BwDexCountEx(u32 kind, bool32 complete)
{
    u16 dex, n = 0, first = kind == BW_DEX_NATIONAL_CAUGHT ? 1 : NATIONAL_DEX_VICTINI;
    for (dex = first; dex <= NATIONAL_DEX_GENESECT; dex++)
    {
        if (!GetSetPokedexFlag(dex, kind == BW_DEX_UNOVA_SEEN ? FLAG_GET_SEEN : FLAG_GET_CAUGHT))
            continue;
        if (complete && (kind == BW_DEX_NATIONAL_CAUGHT
                         ? BwDexSkips(dex, sBwDexSkipNational, ARRAY_COUNT(sBwDexSkipNational))
                         : BwDexSkips(dex, sBwDexSkipUnova, ARRAY_COUNT(sBwDexSkipUnova))))
            continue;
        n++;
    }
    return n;
}

// 0x1CE's modes: 1 national caught >= 634 (0x0200d298), 2 Unova seen >= 150 (0x0200d2c4), 3 Unova caught >= 150 (0x0200d2b0)
static bool32 BwDexComplete(u16 mode)
{
    switch (mode)
    {
    case 1: return BwDexCountEx(BW_DEX_NATIONAL_CAUGHT, TRUE) >= 634;
    case 2: return BwDexCountEx(BW_DEX_UNOVA_SEEN, TRUE) >= 150;
    case 3: return BwDexCountEx(BW_DEX_UNOVA_CAUGHT, TRUE) >= 150;
    }
    return FALSE;
}

// --- 0x1CB's destination table (an elevator-style menu): inline script data, entries {msg, zone, x, y, z},
// ended by msg 0xFFFF or after 8 (0x021b6ab0); NULL past the end
static const u8 *BwDestEntry(u32 i)
{
    const u8 *e = sVm.destList ? sVm.destList + 10 * i : NULL;
    if (!e || i >= 8 || e + 10 > sVm.destListEnd || (e[0] | (e[1] << 8)) == 0xFFFF)
        return NULL;
    return e;
}

static u16 BwDestField(u32 i, u32 field)
{
    const u8 *e = BwDestEntry(i);
    return e ? e[2 * field] | (e[2 * field + 1] << 8) : 0;
}

// --- the move tutors (0x1E4, 0x1E5, 0x1E7): 0x021b5f24, the move mode `mode` teaches this mon (MOVE_NONE:
// it can't learn it). unverified: Black's compatibility is its own per-species tutor bits (0x0201891c);
// ours is our learnsets' (CanLearnTeachableMove)
static u16 BwTutorMove(struct Pokemon *mon, u16 mode)
{
    static const u16 sModes[3][3] = {
        {MOVE_DRACO_METEOR},
        {MOVE_FRENZY_PLANT, MOVE_BLAST_BURN, MOVE_HYDRO_CANNON},   // bits 3, 4, 5
        {MOVE_GRASS_PLEDGE, MOVE_FIRE_PLEDGE, MOVE_WATER_PLEDGE},  // bits 0, 1, 2
    };
    u16 species = GetMonData(mon, MON_DATA_SPECIES), i;
    if (mode > 2)
        return MOVE_NONE;
    for (i = 0; i < 3 && sModes[mode][i]; i++)
        if (CanLearnTeachableMove(species, sModes[mode][i]))
            return sModes[mode][i];
    return MOVE_NONE;
}

// 0x021b6048: 1 nobody can learn it, 2 nobody friendly enough (if needed: friendship 255), 0 someone can
static u16 BwTutorScan(u16 mode, bool32 needFriendship)
{
    u32 i;
    bool32 any = FALSE, ok = FALSE;
    for (i = 0; i < gPlayerPartyCount; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        if (GetMonData(mon, MON_DATA_IS_EGG) || BwTutorMove(mon, mode) == MOVE_NONE)
            continue;
        any = TRUE;
        if (needFriendship && GetMonData(mon, MON_DATA_FRIENDSHIP) < 255)
            continue;
        ok = TRUE;
    }
    return !any ? 1 : !ok ? 2 : 0;
}

// --- event Pokémon (0x220, 0x228): Black 0x0216BD54's species switch -> the event kind (-1: not an event
// species) and the move its test looks at
static s32 BwEventKind(u16 dex, u16 *move)
{
    *move = MOVE_NONE;
    switch (dex)
    {
    case 243: case 244: case 245: return 2;
    case 251: return 0;
    case 492: return 7;
    case 647: *move = MOVE_SECRET_SWORD; return 4;   // Black move 548
    case 648: *move = MOVE_RELIC_SONG; return 5;     // Black move 547
    case 649: return 6;
    }
    return -1;
}

// Black 0x0202F498: is mon the event Pokémon of this kind? Black needs mon data 109 == 1 (the fateful-
// encounter bit, ours MODERN_FATEFUL_ENCOUNTER) and data 143, 144, 145, 149 all 0 (unverified what they are:
// not checked here); kinds 0-3 also need a met location 30010-30013 (data 150), which no Pokémon of ours
// can have: those never match (Black's answer for a game without Black's event Pokémon). Species: Black
// compares the national number, any form.
static bool32 BwEventMonKind(struct Pokemon *mon, s32 kind)
{
    u16 dex = SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES));
    if (!GetMonData(mon, MON_DATA_MODERN_FATEFUL_ENCOUNTER))
        return FALSE;
    switch (kind)
    {
    case 0: case 1: case 2: return FALSE;           // met 30010-30012
    case 3:                                         // met 30013, else Black falls into kind 4's test
    case 4: return dex == 647;
    case 5: return dex == 648;
    case 6: return dex == 649;
    case 7: return dex == 492;
    }
    return FALSE;
}

// --- 0x236: the Hidden Power type as Black's 0x02018790 works it out (bit 0 of each IV, weights 1, 2, 4,
// 8, 16, 32 in Black's field order HP, Atk, Def, Speed, SpAtk, SpDef, then x 15 / 63): a Black type id,
// 1 Fighting .. 16 Dark. unverified: the dump of 0x02018790 stops after field 74 (the SpDef weight)
static u16 BwHiddenPowerType(struct Pokemon *mon)
{
    u32 bits = (GetMonData(mon, MON_DATA_HP_IV) & 1)
             | ((GetMonData(mon, MON_DATA_ATK_IV) & 1) << 1)
             | ((GetMonData(mon, MON_DATA_DEF_IV) & 1) << 2)
             | ((GetMonData(mon, MON_DATA_SPEED_IV) & 1) << 3)
             | ((GetMonData(mon, MON_DATA_SPATK_IV) & 1) << 4)
             | ((GetMonData(mon, MON_DATA_SPDEF_IV) & 1) << 5);
    return 1 + (bits * 15) / 63;
}

// --- 0x25D / 0x25E: a game-data value (gamedata+28: 0x02012bb1 get, 0x02012bc9 set). unverified: what
// sets it non-zero in Black; nothing does here, so it stays 0
static EWRAM_DATA u16 sBwGameData28 = 0;

extern const u8 *const gBwTrainerDefeatTexts[];   // data/unova_trainer_text.s (bw/trainers.py)
extern const u32 gBwTrainerDefeatTextCount;
static const u8 sBwDefeatFallback[] = _("…$");

static u8 *DefeatText(u16 tr)
{
    if (tr < gBwTrainerDefeatTextCount && gBwTrainerDefeatTexts[tr])
        return (u8 *)gBwTrainerDefeatTexts[tr];
    return (u8 *)sBwDefeatFallback;
}

// BW's Poké Mart: the counter's list grows with your badges (BW's "primary" lists), the other
// clerks have fixed lists. sBwShops / sBwShopOffsets come from overlay 21 (bw/vmdata.py).
static u16 sBwShopItems[24];

static bool32 OpenShop(u16 shop)
{
    u32 i, n, start;
    if (shop >= ARRAY_COUNT(sBwShopOffsets) - 1)
    {
        static const u8 sByBadges[] = {0, 16, 16, 20, 20, 23, 23, 24, 25};   // badges -> BW's primary list
        shop = sByBadges[min(PW_CountBadges(REGION_UNOVA), 8)];
    }
    start = sBwShopOffsets[shop];
    n = min(sBwShopOffsets[shop + 1] - start, ARRAY_COUNT(sBwShopItems) - 1);
    for (i = 0; i < n; i++)
        sBwShopItems[i] = sBwShops[start + i];
    sBwShopItems[n] = ITEM_NONE;
    if (n == 0)
        return FALSE;
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
    CreatePokemartMenu(sBwShopItems);
    ScriptContext_Stop();               // the mart re-enables the script when it closes
    return TRUE;
}

#include "data/bw_songs.h"
#include "data/bw_item_pockets.h"   // sBwItemPocket: BW item -> its pocket (bw/items.py)
#include "data/bw_demos.h"   // sBwDemoFrames: cutscene id -> its length (bw/demos.py)   // sBwSongs: BW sound id -> MUS_BW_* (import_bw.py)

static u16 BwSong(u16 id)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBwSongs); i++)
    {
        if (sBwSongs[i][0] == id)
            return sBwSongs[i][1];
    }
    return 0;
}

// A battle BW's own script starts (rivals, gym leaders, Team Plasma): BW trainer ids are
// UNOVA_TRAINERS_START + n. Like our trainerbattle with "continue script": the field comes back
// to this script afterwards. canLose: a story battle BW lets you lose (you're healed and it goes on).
static bool32 StartTrainerBattle(u16 tr1, u16 tr2, bool32 canLose)
{
    if (!tr1 || tr1 >= UNOVA_TRAINERS_COUNT)
        return FALSE;
    if (tr2 >= UNOVA_TRAINERS_COUNT)
        tr2 = 0;
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = UNOVA_TRAINERS_START + tr1;
    TRAINER_BATTLE_PARAM.defeatTextA = DefeatText(tr1);
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    if (tr2)
    {
        TRAINER_BATTLE_PARAM.opponentB = UNOVA_TRAINERS_START + tr2;
        TRAINER_BATTLE_PARAM.defeatTextB = DefeatText(tr2);
        gNoOfApproachingTrainers = 2;
    }
    else
    {
        gNoOfApproachingTrainers = 1;
    }
    if (canLose)
    {
        TRAINER_BATTLE_PARAM.earlyRival = TRUE;
        TRAINER_BATTLE_PARAM.rivalBattleFlags = RIVAL_BATTLE_HEAL_AFTER;
    }
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
    BattleSetup_StartTrainerBattle();   // stops the script context; the battle's end brings it back
    return TRUE;
}

static bool32 Waiting(void)
{
    if (sVm.immediate)
    {
        sVm.wait = BW_WAIT_NONE;
        return FALSE;
    }
    switch (sVm.wait)
    {
    case BW_WAIT_FRAMES:
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        break;
    case BW_WAIT_MESSAGE:          // like waitmessage: until the text has printed
        if (!IsFieldMessageBoxHidden())
            return TRUE;
        break;
    case BW_WAIT_INPUT:
        if (!JOY_NEW(A_BUTTON | B_BUTTON))
            return TRUE;
        break;
    case BW_WAIT_INPUT_ANY:
        if (!JOY_NEW(A_BUTTON | B_BUTTON | DPAD_ANY))
            return TRUE;
        break;
    case BW_WAIT_YESNO_DELAY:
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        if (ScriptMenu_YesNo(20, 8))
        {
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_YESNO;
            return TRUE;
        }
        break;
    case BW_WAIT_MOVEMENT:
        if (!ScriptMovement_IsAllObjectMovementFinished())
            return TRUE;
        break;
    case BW_WAIT_YESNO:
        if (ScriptContext_IsEnabled() == FALSE)
            return TRUE;
        BwVarSet(sVm.yesNoDest, gSpecialVar_Result == 1 ? 0 : 1);   // ours: 1 = yes; BW: 0 = yes
        break;
    case BW_WAIT_FADE:
        if (gPaletteFade.active)
            return TRUE;
        break;
    case BW_WAIT_FANFARE:
        if (!IsFanfareTaskInactive())
            return TRUE;
        break;
    case BW_WAIT_CRY:
        if (!IsCryFinished())
            return TRUE;
        break;
    case BW_WAIT_BATTLE:
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        if (sVm.captureDemo)
        {
            LoadPlayerParty();      // the demonstration's Minccino goes, the player's party comes back
            sVm.captureDemo = FALSE;
        }
        BwVarSet(sVm.battleDest, PlayerWon() ? 1 : 0);
        break;
    case BW_WAIT_FREEZE:
        if (!IsFreezePlayerFinished())
            return TRUE;
        break;
    case BW_WAIT_MENU:
        if (ScriptContext_IsEnabled() == FALSE)
            return TRUE;
        BwVarSet(sVm.menuDest, gSpecialVar_Result == MULTI_B_PRESSED ? 0xFFFE : gSpecialVar_Result);
        break;
    case BW_WAIT_PARTY:
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        BwVarSet(sVm.partyDest, gSpecialVar_0x8004 < PARTY_SIZE ? gSpecialVar_0x8004 : 0xFF);
        BwVarSet(sVm.battleDest, gSpecialVar_0x8004 < PARTY_SIZE);
        break;
    case BW_WAIT_SE:
        if (IsSEPlaying())
            return TRUE;
        break;
    case BW_WAIT_DEMO:
        if (Web3D_StepDemo(sVm.demoFrames, &sVm.demoWaited))
            return TRUE;
        break;
    case BW_WAIT_CALL:
        if (RunTextPrintersAndIsPrinter0Active() || !JOY_NEW(A_BUTTON | B_BUTTON))
            return TRUE;
        if (++sVm.callLine < *sBwCalls[sVm.callId].count)
        {
            ShowMessage(sBwCalls[sVm.callId].strings[sVm.callLine]);
            sVm.wait = BW_WAIT_CALL;
            return TRUE;
        }
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
        break;
    case BW_WAIT_FIELD:
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        BwVarSet(sVm.partyDest, 1);
        break;
    case BW_WAIT_PROP:
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        if (Web3D_PropBusy())
            return TRUE;
        break;
    case BW_WAIT_STARTER:
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        BwVarSet(sVm.battleDest, gSpecialVar_Result);
        FlagSet(FLAG_SYS_POKEMON_GET);   // BW gives the menu its POKéMON entry with the starter
        break;
    }
    sVm.wait = BW_WAIT_NONE;
    return FALSE;
}

static void EndScript(void)
{
    BW_TRACE("[bw] end");
#if BW_TRACE_ON
    {
        u32 i;
        for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
            if (gObjectEvents[i].active)
                BW_TRACE("[bw] obj %d at %d,%d facing %d", gObjectEvents[i].localId, gObjectEvents[i].currentCoords.x - MAP_OFFSET, gObjectEvents[i].currentCoords.y - MAP_OFFSET, gObjectEvents[i].facingDirection);
    }
#endif
    if (sVm.messageOpen)
        HideFieldMessageBox();
    if (sVm.locked)
    {
        ScriptMovement_UnfreezeObjectEvents();
        UnfreezeObjectEvents();
    }
    sVm.messageOpen = FALSE;
    sVm.locked = FALSE;
    sVm.depth = 0;
    sVm.destList = NULL;
}

// Executes instructions until the script waits or ends. Returns FALSE when it has ended.
// Black's capture demonstration (0x17D; 0x0216E95C builds its two Pokémon: species, level, moves)
static void SetDemoMon(struct Pokemon *mon, u16 species, u8 level, u16 move1, u16 move2)
{
    u32 i;
    CreateRandomMon(mon, species, level);
    for (i = 0; i < MAX_MON_MOVES; i++)
        SetMonMoveSlot(mon, MOVE_NONE, i);
    SetMonMoveSlot(mon, move1, 0);
    SetMonMoveSlot(mon, move2, 1);
}

static void StartCaptureDemo(void)
{
    SavePlayerParty();
    SetDemoMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_MINCCINO, 7, MOVE_POUND, MOVE_GROWL);
    SetDemoMon(&gParties[B_TRAINER_OPPONENT_A][0], SPECIES_PATRAT, 2, MOVE_TACKLE, MOVE_LEER);
    sVm.captureDemo = TRUE;
    StartCatchTutorialWithParties();
}

static bool32 Run(void)
{
    u32 steps = 0;
again:
    while (sVm.depth)
    {
        struct BwFrame *f;
        u16 op;
        if (sVm.wait != BW_WAIT_NONE && Waiting())
            return TRUE;
        if (++steps > BW_MAX_STEPS)
            return TRUE;
        f = Top();
        if (f->pc + 2 > f->size)
        {
            sVm.depth--;
            continue;
        }
        op = Read16();
#ifdef PLATFORM_WEB
        if (gBwRefTrace)
            RefTrace(op, f->code + f->pc, f->size - f->pc);
#endif
        switch (op)
        {
        case 0x00: case 0x01: break;                             // VMNop, VMNop2 (Black 0x02159240/44: return 0)
        case 0x02: // VMHalt: ends the VM it runs in (Black 0x02159248); a global script's own VM is
        case 0x1D: // RTEndGlobal (0x02159644): the same call. The caller of a global script carries on.
            while (sVm.depth && !Top()->global)
                sVm.depth--;
            if (sVm.depth)
                sVm.depth--;
            break;
        case 0x03: // VMSleep (Black 0x02159260: n ticks)
            // unverified: 2 of our frames per Black tick (Black's field tick rate not read)
            sVm.waitFrames = Read16() * 2;   // BW's field runs at 30 fps
            sVm.wait = BW_WAIT_FRAMES;
            break;
        case 0x04: // VMCall
        {
            s32 rel = Read32();
            if (sVm.depth < BW_MAX_FRAMES)
            {
                sVm.frames[sVm.depth] = *f;
                sVm.frames[sVm.depth].global = FALSE;
                sVm.frames[sVm.depth].pc = f->pc + rel;
                sVm.depth++;
            }
            break;
        }
        case 0x05: // VMReturn
            sVm.depth--;
            break;
        case 0x08: Push(Read16()); break;                       // StackPushConst
        case 0x09: Push(BwFlex(Read16())); break;                // StackPush
        case 0x0A: BwVarSet(Read16(), Pop()); break;             // StackPop
        case 0x0B: Pop(); break;                                 // StackDiscard
        case 0x0C: { s32 b = Pop(), a = Pop(); Push(a + b); break; }
        case 0x0D: { s32 b = Pop(), a = Pop(); Push(a - b); break; }
        case 0x0E: { s32 b = Pop(), a = Pop(); Push(a * b); break; }
        case 0x0F: { s32 b = Pop(), a = Pop(); Push(b ? a / b : 0); break; }
        case 0x10: Push(BwFlagGet(Read16())); break;             // StackPushFlag
        case 0x11: { u16 c = Read16(); s32 b = Pop(), a = Pop(); Push(StackCompare(c, a, b)); break; }
        case 0x12: { u16 v = Read16(); BwVarSet(v, BwVarGet(v) & BwFlex(Read16())); break; }
        case 0x13: { u16 v = Read16(); BwVarSet(v, BwVarGet(v) | BwFlex(Read16())); break; }
        case 0x19: { u16 v = Read16(); Compare(BwVarGet(v), Read16()); break; }      // WorkCmpConst
        case 0x1A: { u16 a = Read16(); Compare(BwVarGet(a), BwVarGet(Read16())); break; }
        case 0x1B: // RTCallGlobalAsync
        case 0x1C: // RTCallGlobal
            PushScript(Read16(), sBwZones[sVm.zone].scripts, sBwZones[sVm.zone].text, TRUE);
            break;
        case 0x1E: // VMJump
        {
            s32 rel = Read32();
            f->pc += rel;
            break;
        }
        case 0x1F: // VMJumpIf
        {
            u8 cond = Read8();
            s32 rel = Read32();
            if (CondTrue(cond))
                f->pc += rel;
            break;
        }
        case 0x20: // VMCallIf
        {
            u8 cond = Read8();
            s32 rel = Read32();
            if (CondTrue(cond) && sVm.depth < BW_MAX_FRAMES)
            {
                sVm.frames[sVm.depth] = *f;
                sVm.frames[sVm.depth].global = FALSE;
                sVm.frames[sVm.depth].pc = f->pc + rel;
                sVm.depth++;
            }
            break;
        }
        case 0x23: { u16 id = BwFlagId(Read16()); if (id) FlagSet(id); break; }
        case 0x24: { u16 id = BwFlagId(Read16()); if (id) FlagClear(id); break; }
        case 0x25: { u16 fl = Read16(); BwVarSet(Read16(), BwFlagGet(fl)); break; }
        case 0x26: { u16 v = Read16(); BwVarSet(v, BwVarGet(v) + BwFlex(Read16())); break; }
        case 0x27: { u16 v = Read16(); BwVarSet(v, BwVarGet(v) - BwFlex(Read16())); break; }
        case 0x28: { u16 v = Read16(); BwVarSet(v, Read16()); break; }               // WorkSetConst
        case 0x29: { u16 v = Read16(); BwVarSet(v, BwVarGet(Read16())); break; }     // WorkGet
        case 0x2A: { u16 v = Read16(); BwVarSet(v, BwFlex(Read16())); break; }       // WorkSet
        case 0x2B: { u16 v = Read16(); BwVarSet(v, BwVarGet(v) * BwFlex(Read16())); break; }
        case 0x2C: { u16 v = Read16(), d = BwFlex(Read16()); BwVarSet(v, d ? BwVarGet(v) / d : 0); break; }
        case 0x2D: { u16 v = Read16(), d = BwFlex(Read16()); BwVarSet(v, d ? BwVarGet(v) % d : 0); break; }
        case 0x2E: // ActorPauseAll
            if (!sVm.locked)
            {
                FreezeObjects_WaitForPlayer();
                sVm.locked = TRUE;
                sVm.wait = BW_WAIT_FREEZE;
            }
            break;
        case 0x2F: // ActorUnlockAll
            ScriptMovement_UnfreezeObjectEvents();
            UnfreezeObjectEvents();
            sVm.locked = FALSE;
            break;
        case 0x31: // InputWaitAB (Black 0x02159960: A or B)
            sVm.wait = BW_WAIT_INPUT;
            break;
        case 0x32: // InputWaitLast (Black 0x02159984: A, B or the D-pad)
            sVm.wait = BW_WAIT_INPUT_ANY;
            break;
        case 0x33: Read16(); break;   // MsgSetAutoscrolls (Black 0x021b15c8); unverified: what 0x021904dc does to the printer
        case 0x34: case 0x35: // MsgSystem (Black 0x021b04d8) / MsgSystemAsync (0x021b0530)
        {
            u16 msg = Read16();
            Read16();
            ShowMessage(Message(BW_ZONE_TEXT, msg));
            if (op == 0x35)
                sVm.wait = BW_WAIT_NONE;   // Black 0x021b0530 returns 0: the script runs on while it prints
            break;
        }
        case 0x38: { u16 msg = Read16(); Read8(); ShowMessage(Message(BW_ZONE_TEXT, msg)); break; }   // MsgInfo
        case 0x3C: // MsgActorEx(file, msg, actor, pos, ?): Black 0x021b0bac shows nothing for an absent actor
        {
            u16 file = BwFlex(Read16()), msg = Read16(), actor = BwFlex(Read16());
            Read16(); Read16();
            if (actor == BW_PLAYER_ACTOR || ActorObject(actor))
                ShowMessage(Message(file, msg));
            break;
        }
        case 0x3D: // MsgActor(file, msg, pos, ?): Black 0x021b0d74, all VALUEs (the file too)
        {
            // unverified here: Black shows nothing with no talked-to actor; ours keeps no talked-to actor
            u16 file = BwFlex(Read16()), msg = Read16();
            Read16(); Read16();
            ShowMessage(Message(file, msg));
            break;
        }
        case 0x43: { u16 msg = Read16(); Read16(); ShowMessage(Message(BW_ZONE_TEXT, msg)); break; }  // MsgPlaceSign
        case 0x48: // MsgActorGendered (Black 0x021b0df0): file, male, female, actor, pos, ?
        case 0x49: // MsgActorVersioned (0x021b0e74): Black's is the second; then as 0x3C
        {
            u16 file = BwFlex(Read16()), a = Read16(), b = Read16(), actor = BwFlex(Read16());
            Read16(); Read16();
            if (actor == BW_PLAYER_ACTOR || ActorObject(actor))
                ShowMessage(Message(file, op == 0x49 ? b : (gSaveBlock2Ptr->playerGender == MALE ? a : b)));
            break;
        }
        case 0x4A: { u16 msg = Read16(); Read8(); ShowMessage(Message(BW_ZONE_TEXT, msg)); break; }   // MsgScream
        case 0x36: case 0x39: case 0x3E: case 0x3F: case 0x44: // the message closes
            HideFieldMessageBox();
            sVm.messageOpen = FALSE;
            break;
        case 0x4B: // MsgWaitAdvance (Black 0x021b1550): wait for A/B, the box stays open
            if (sVm.messageOpen)
                sVm.wait = BW_WAIT_INPUT;
            break;
        case 0x47: // YesNoWin (Black 0x021b0084: 8 ticks, then the menu; 0 yes, 1 no)
            sVm.yesNoDest = Read16();
            if (!sVm.immediate)
            {
                sVm.waitFrames = 8 * 2;    // unverified: 2 frames per tick, as VMSleep
                sVm.wait = BW_WAIT_YESNO_DELAY;
            }
            break;
        case 0x4C: StringCopy(Buffer(Read8()), gSaveBlock2Ptr->playerName); break;     // WordSetPlayerName
        case 0x4D: case 0x4F: // item names (Black 0x021af7c4 / 0x021af7d4); unverified: 0x4F's article form
        {
            u8 b = Read8();
            CopyItemName(Item(Read16()), Buffer(b));
            break;
        }
        case 0x50: // WordSetTMMoveName (Black 0x021af844): the move the TM teaches
        {
            u8 b = Read8();
            u16 it = Item(Read16());
            StringCopy(Buffer(b), GetMoveName(ItemIdToBattleMoveId(it)));
            break;
        }
        case 0x52: // WordSetItemPocketName (Black 0x021af928): the pocket's name
        {
            // unverified: Black's pocket order inside 0x0201f14c (taken from 0xBB's); ours has no
            // Medicine pocket: BW's 1 (Medicine) shows our Items pocket's name
            static const u8 sPockets[] = {POCKET_ITEMS, POCKET_ITEMS, POCKET_TM_HM, POCKET_BERRIES, POCKET_KEY_ITEMS};
            u8 b = Read8();
            u16 p = BwFlex(Read16());
            if (p < ARRAY_COUNT(sPockets))
                StringCopy(Buffer(b), gPocketNamesStringsTable[sPockets[p]]);
            break;
        }
        case 0x5B: // WordSetDaycarePokeName (Black 0x021afa38); unverified: Black's slot numbering = ours
        {
            u8 b = Read8();
            u16 slot = BwFlex(Read16());
            if (slot < DAYCARE_MON_COUNT)
                GetBoxMonNickname(&gSaveBlock1Ptr->daycare.mons[slot].mon, Buffer(b));
            break;
        }
        case 0x4E: { u8 b = Read8(); CopyItemName(Item(Read16()), Buffer(b)); Read16(); Read8(); break; }
        case 0x57: case 0x58: // WordSetPokeSpecies(WithArticle)
        {
            u8 b = Read8();
            StringCopy(Buffer(b), GetSpeciesName(Species(Read16())));
            break;
        }
        case 0x5C: // WordSetNumber (Black 0x021afa80); unverified: 0x0201efa4's last two arguments (0, 1)
        {
            u8 b = Read8();
            u16 v = BwFlex(Read16());
            u16 digits = BwFlex(Read16());
            ConvertIntToDecimalStringN(Buffer(b), v, STR_CONV_MODE_LEFT_ALIGN, digits ? digits : 5);
            break;
        }
        case 0x64: // ActorCmdExec (Black 0x021b1698: VALUE actor, s32 offset to the list)
        {
            u16 actor = BwFlex(Read16());
            s32 rel = Read32();
            u32 at = f->pc + rel;
            if (at < f->size)
                StartMovement(actor, f->code + at, f->size - at);
            break;
        }
        case 0x65: // ActorCmdWait
            sVm.wait = BW_WAIT_MOVEMENT;
            break;
        case 0x68: // PlayerGetGPos: in BW matrix tiles
        {
            u16 vx = Read16(), vz = Read16();
            s16 x = gSaveBlock1Ptr->pos.x, y = gSaveBlock1Ptr->pos.y;
            u32 i;
            u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
            for (i = 0; i < ARRAY_COUNT(sBwZoneMaps); i++)
                if (sBwZoneMaps[i].map == map)
                {
                    x += sBwZoneMaps[i].x;
                    y += sBwZoneMaps[i].y;
                    break;
                }
            BwVarSet(vx, x);
            BwVarSet(vz, y);
            break;
        }
        case 0x6B: SetActorVisible(Read16(), TRUE); break;      // ActorAdd
        case 0x6C: { u16 a = BwFlex(Read16()); SetActorVisible(a, FALSE); DropCompanion(a); break; }  // ActorDelete
        // unverified: Black's 0x241 (0x021b1a20) only sets status bit 0x20 on the actor (0x0216db80 ->
        // 0x0216d548); what that bit does was not traced. Ours: the friends walk with you (AddCompanion)
        case 0x241: AddCompanion(BwFlex(Read16())); break;
        case 0x66: { u16 dest = Read16(); Read16(); BwVarSet(dest, 0); break; }   // ActorGetMoveCode (Black 0x021b1700): BW move codes not kept; 0 is Black's first store
        case 0x6A: // ActorGetSpawnFlag (Black 0x021b19b0)
        {
            u16 actor = BwFlex(Read16()), dest = Read16();
            u8 localId = LocalIdOf(actor), mapNum, mapGroup;
            if (localId && localId != LOCALID_PLAYER && ActorObject(actor))
            {
                u16 flag;
                ActorMap(localId, &mapNum, &mapGroup);
                flag = GetObjectEventFlagIdByLocalIdAndMap(localId, mapNum, mapGroup);
                if (flag >= FLAG_UNOVA_START && flag < FLAG_UNOVA_START + UNOVA_FLAGS_COUNT)
                    BwVarSet(dest, flag - FLAG_UNOVA_START);
            }
            break;
        }
        case 0x6F: // PlayerGetActorInFront (Black 0x021b1cb0): -> id, -> found
        case 0x70: // ActorFindByGPos (Black 0x021b1c2c): -> id, -> found, x, y, z
        {
            u16 vid = Read16(), vfound = Read16();
            s16 x, y;
            u8 obj;
            u32 i;
            if (op == 0x6F)
            {
                GetXYCoordsOneStepInFrontOfPlayer(&x, &y);
            }
            else
            {
                u16 gx = BwFlex(Read16()), gz;
                Read16();
                gz = BwFlex(Read16());
                ToLocal(gx, gz, &x, &y);
                x += MAP_OFFSET;
                y += MAP_OFFSET;
            }
            obj = GetObjectEventIdByXY(x, y);
            BwVarSet(vfound, 0);
            if (obj < OBJECT_EVENTS_COUNT && !gObjectEvents[obj].isPlayer)
            {
                u8 lid = gObjectEvents[obj].localId;
                for (i = 0; i < 256; i++)        // our local id -> BW actor id
                    if (i != BW_PLAYER_ACTOR && LocalIdOf(i) == lid)
                    {
                        BwVarSet(vfound, 1);
                        BwVarSet(vid, i);
                        break;
                    }
            }
            break;
        }
        case 0x6E: // PlayerGetDir: BW 0 up, 1 down, 2 left, 3 right
        {
            static const u8 sToBw[] = {[DIR_NORTH] = 0, [DIR_SOUTH] = 1, [DIR_WEST] = 2, [DIR_EAST] = 3};
            u8 d = GetPlayerFacingDirection();
            BwVarSet(Read16(), d < ARRAY_COUNT(sToBw) ? sToBw[d] : 1);
            break;
        }
        case 0x74: // ActorSetEyeToEye
            if (gObjectEvents[gSelectedObjectEvent].active)
                ObjectEventFaceOppositeDirection(&gObjectEvents[gSelectedObjectEvent], GetPlayerFacingDirection());
            break;
        case 0x85: // CallTrainerBattle: trainer 1, trainer 2 (0: none), flags (1: losing is allowed)
        case 0x86: // CallTrainerMultiBattle: ally, trainer 1, trainer 2, flags (the ally isn't ours: as 0x85)
        {
            u16 tr1, tr2, flags;
            if (op == 0x86)
                Read16();
            tr1 = BwFlex(Read16());
            tr2 = BwFlex(Read16());
            flags = BwFlex(Read16());
            if (StartTrainerBattle(tr1, tr2, flags & 1))
            {
                sVm.battleDest = 0;
                sVm.wait = BW_WAIT_BATTLE;
                return TRUE;
            }
            break;
        }
        case 0x8B: // TrainerBGMPlayPush: the trainer's eye-contact theme
        {
            u16 t = BwFlex(Read16());
            if (t && t < UNOVA_TRAINERS_COUNT)
                PlayNewMapMusic(GetUnovaTrainerEyeMusic(UNOVA_TRAINERS_START + t));
            break;
        }
        case 0x8C: // CallTrainerLose (Black 0x0215b3ac): white out and end the script
            sVm.depth = 0;                 // (our battle end performs the white-out itself)
            break;
        case 0x8D: { u16 dest = Read16(); BwVarSet(dest, PlayerWon()); break; }   // TrainerBattleIsVictory (Black 0x0215b3dc); unverified: Black's result numbering (draw?)
        case 0x94: // CallTradedPokemonBattle (Black 0x021aed24): run as a normal trainer battle
        {
            u16 tr1 = BwFlex(Read16()), tr2 = BwFlex(Read16()), flags;
            Read16();                      // unverified: what the 3rd parameter selects
            flags = BwFlex(Read16());
            if (StartTrainerBattle(tr1, tr2, flags & 1))
            {
                sVm.battleDest = 0;
                sVm.wait = BW_WAIT_BATTLE;
                return TRUE;
            }
            break;
        }
        case 0x95: { u16 t = BwFlex(Read16()); if (t && t < UNOVA_TRAINERS_COUNT) FlagSet(GetTrainerFlagId(UNOVA_TRAINERS_START + t)); break; }
        case 0x96: { u16 t = BwFlex(Read16()); if (t && t < UNOVA_TRAINERS_COUNT) FlagClear(GetTrainerFlagId(UNOVA_TRAINERS_START + t)); break; }
        case 0x97: // TrainerFlagGet
        {
            u16 t = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, t && t < UNOVA_TRAINERS_COUNT && FlagGet(GetTrainerFlagId(UNOVA_TRAINERS_START + t)));
            break;
        }
        case 0xA9: // MEPlay: BW's own fanfare where we converted it (bw/music.py), else ours
        {
            u16 song = BwSong(BwFlex(Read16()));
            if (!song || !PlayBwFanfare(song))
                PlayFanfare(MUS_OBTAIN_ITEM);
            break;
        }
        case 0xA6: // SEPlay: BW's sound effects, on the SE player
        {
            u16 id = BwFlex(Read16()), song = BwSong(id);
            if (song && id != 1351)          // SEQ_SE_MESSAGE: our own talk sound already plays
                PlaySE(song);
            break;
        }
        case 0xA7: m4aMPlayStop(&gMPlayInfo_SE1); m4aMPlayStop(&gMPlayInfo_SE2); break;   // SEStop
        case 0xA8: sVm.wait = BW_WAIT_SE; break;               // SEWait
        case 0x154: // Call3DDemo: BW's 3D cutscenes, played by the page (bw/demos.py, unova3d.js)
        {
            u16 id = BwFlex(Read16()), i;
            Read16();
            for (i = 0; i < ARRAY_COUNT(sBwDemoFrames); i++)
                if (sBwDemoFrames[i][0] == id)
                    break;
            if (i == ARRAY_COUNT(sBwDemoFrames))
                break;
            sVm.demoFrames = sBwDemoFrames[i][1];
            sVm.demoWaited = 0;
            Web3D_PlayDemo(id);
            sVm.wait = BW_WAIT_DEMO;
            break;
        }
        case 0xAA: sVm.wait = BW_WAIT_FANFARE; break;          // MEWait
        case 0xAB: { u16 sp = Species(Read16()); Read16(); if (sp) PlayCry_Normal(sp, 0); break; }
        case 0xAC: sVm.wait = BW_WAIT_CRY; break;              // PVWait
        case 0xB3: // FadeEx: mode (1/2 black, 4/8 white), start, end, slowness
        {   // unverified: Black 0x021b2830 passes all four to ARM code 0x0204e720 (not disassembled); the mapping is ours
            u16 mode = Read16(), from = Read16(), to = Read16();
            Read16();
            BeginNormalPaletteFade(PALETTES_ALL, 0, from ? 16 : 0, to ? 16 : 0, (mode & 0xC) ? RGB_WHITE : RGB_BLACK);
            break;
        }
        case 0xB4: sVm.wait = BW_WAIT_FADE; break;             // FadeExWait
        case 0xB5: // ItemAdd
        {
            u16 it = Item(Read16()), n = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, it && AddBagItem(it, n));
            break;
        }
        case 0xB6: { u16 it = Item(Read16()), n = BwFlex(Read16()), dest = Read16(); BwVarSet(dest, it && RemoveBagItem(it, n)); break; }
        case 0xB7: { u16 it = Item(Read16()), n = BwFlex(Read16()), dest = Read16(); BwVarSet(dest, it && CheckBagHasSpace(it, n)); break; }
        case 0xB8: { u16 it = Item(Read16()), n = BwFlex(Read16()), dest = Read16(); BwVarSet(dest, it && CheckBagHasItem(it, n)); break; }
        case 0xB9: { u16 it = Item(Read16()), dest = Read16(); BwVarSet(dest, it ? CountTotalItemQuantityInBag(it) : 0); break; }
        case 0xCB: { u16 v = Read16(); u16 b = BwFlex(Read16()); BwVarSet(v, b ? Random() % b : 0); break; }
        case 0xD5: { u16 dest = Read16(), b = BwFlex(Read16()); BwVarSet(dest, b < 8 && PW_HasBadge(REGION_UNOVA, b)); break; } // TrainerCardHasBadge
        case 0xD6: { u16 b = BwFlex(Read16()); if (b < 8) FlagSet(FLAG_UNOVA_BADGE01_GET + b); break; }     // TrainerCardAddBadge
        case 0xD7: BwVarSet(Read16(), PW_CountBadges(REGION_UNOVA)); break;                                 // TrainerCardGetBadgeCount
        case 0x153: // CallPoke3Select: the starters' gift box -> 0, 1, 2 (Snivy, Tepig, Oshawott)
            sVm.battleDest = Read16();
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            gMain.savedCallback = CB2_ReturnToFieldContinueScript;
            SetMainCallback2(CB2_ChooseStarter);
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_STARTER;
            return TRUE;
        case 0x98: // BGMPlay (Black 0x021aede0, a constant): BW song id -> ours, if it was converted
        {
            u16 song = BwSong(Read16());
            if (song)
                PlayNewMapMusic(song);
            break;
        }
        case 0x9F: { u16 song = BwSong(BwFlex(Read16())); if (song) PlayNewMapMusic(song); break; }   // BGMPlayPush (Black 0x021af0bc: VALUE)
        case 0x9E: // BGMChangeMap: back to the map's music
            PlayNewMapMusic(GetCurrLocationDefaultMusic());
            break;
        case 0x149: // CallFriendlyShopBuy: BW's shop list n (bw/vmdata.py), or the Poké Mart's for your badges
        {
            u16 shop = BwFlex(Read16());
            Read16();
            if (OpenShop(shop))
                return TRUE;
            break;
        }
        case 0xE0: BwVarSet(Read16(), 21); break;              // GameGetVersion (Black 0x0215aa50 writes 21; White is 20)
        case 0xE1: BwVarSet(Read16(), gSaveBlock2Ptr->playerGender); break;
        case 0x104: HealPlayerParty(); break;
        case 0x10C: // PokePartyAdd(-> given, species, form, level) (Black 0x0215bb50 -> 0x0215c510): nothing if the party is full
        {
            u16 dest = Read16(), sp = Species(Read16()), level;
            BwFlex(Read16());               // unverified: Black's form numbers vs our form species (not applied)
            level = BwFlex(Read16());
            BwVarSet(dest, sp && gPlayerPartyCount < PARTY_SIZE && ScriptGiveMon(sp, level, ITEM_NONE) != MON_CANT_GIVE);
            if (gPlayerPartyCount)
                FlagSet(FLAG_SYS_POKEMON_GET);
            break;
        }
        case 0x10E: // PokePartyAddEx(-> given, species, form, level, 3 options, item, ball) (Black 0x0215bbd0)
        {
            u16 dest = Read16(), sp = Species(Read16()), level, item, ball;
            BwFlex(Read16());               // unverified: form, as 0x10C
            level = BwFlex(Read16());
            BwFlex(Read16()); BwFlex(Read16()); BwFlex(Read16());   // unverified: the personality options (0x020186c8 not read)
            item = Item(Read16());
            ball = Item(Read16());
            if (sp && gPlayerPartyCount < PARTY_SIZE && ScriptGiveMon(sp, level, item) != MON_CANT_GIVE)
            {
                if (ball && GetItemPocket(ball) == POCKET_POKE_BALLS)   // Black: when the ball item's class (field 15) is 4
                {
                    u32 b = ItemIdToBallId(ball);
                    SetMonData(&gPlayerParty[gPlayerPartyCount - 1], MON_DATA_POKEBALL, &b);
                }
                BwVarSet(dest, 1);
            }
            else
            {
                BwVarSet(dest, 0);
            }
            if (gPlayerPartyCount)
                FlagSet(FLAG_SYS_POKEMON_GET);
            break;
        }
        case 0x10F: // PokePartyAddEgg(-> given, species, form) (Black 0x0215c2d0): nothing if the party is full
        {
            u16 dest = Read16(), sp = Species(Read16());
            BwFlex(Read16());               // unverified: form, as 0x10C; and Black's met value 60003
            BwVarSet(dest, sp && gPlayerPartyCount < PARTY_SIZE && ScriptGiveEgg(sp) != MON_CANT_GIVE);
            break;
        }
        case 0x178: // CallWildBattle
        {
            u16 sp = Species(Read16()), level = BwFlex(Read16());
            BwFlex(Read16());   // unverified: Black's flags (0x021aa0a0: 9 bits into the battle setup) not traced; ignored
            if (sp)
            {
                // like dowildbattle: the field goes away; the script carries on when it's back
                CreateScriptedWildMon(sp, level, ITEM_NONE);
                BattleSetup_StartScriptedWildBattle();
                sVm.battleDest = 0;
                sVm.wait = BW_WAIT_BATTLE;
                ScriptContext_Stop();
                return TRUE;
            }
            break;
        }
        case 0x17D: // CallCaptureDemo (no parameters)
            // Black's handler (0x021B50F8) sets up battle type 4 (0x0216E95C): Juniper's Minccino,
            // Lv. 7, Pound and Growl, against a wild Patrat, Lv. 2, Tackle and Leer; she lowers its HP
            // and catches it. Ours: the catching tutorial battle with Juniper's back sprite
            // (sinnoh_specials.c), the player's party put back afterwards.
            StartCaptureDemo();
            sVm.battleDest = 0;
            sVm.wait = BW_WAIT_BATTLE;
            ScriptContext_Stop();
            return TRUE;
        case 0x17B: { u16 dest = Read16(); BwVarSet(dest, sBwBattleVictory[BwBattleCode()]); break; }   // WildBattleIsVictory (Black 0x0215b438)
        case 0x17C: { u16 dest = Read16(); BwVarSet(dest, sBwBattleResult[BwBattleCode()]); break; }    // WildBattleGetResult (Black 0x021b50d0)

        // --- cutscenes: BW's event camera (the 3D view eases to it; src/platform/web3d.c)
        // EVCameraUnbind / Rebind (Black 0x021b538c / 0x021b53a4: the camera's target pointer cleared /
        // restored, its position left alone): unverified here - ours can't do it exactly, as our field
        // camera is the player's map position (gSaveBlock1Ptr->pos, which the scripts' positions use too);
        // so the camera keeps following the player
        case 0x13F: case 0x141: case 0x142: break;             // EVCameraInit, Unbind, Rebind
        case 0x140: // EVCameraEnd: back to the field camera at once
            Web3D_EventCamera(2, 0, 0, 0, 0, 0, 0, 1);
            sVm.cameraFrames = 0;
            break;
        case 0x143: // EVCameraMoveTo (Black 0x021b53bc): pitch, yaw (fx16 angles), distance, target x, y, z (fx32), frames (a constant)
        {
            u16 pitch = Read16(), yaw = Read16();
            s32 dist = Read32(), x = Read32(), y = Read32(), z = Read32();
            u16 frames = Read16();
            Web3D_EventCamera(1, pitch, yaw, dist, x, y, z, frames);
            sVm.cameraFrames = frames;
            break;
        }
        // EVCameraReturn (Black 0x021b5498) / EVCameraMoveToDefault (0x021b54d4): back to the field camera
        // over frames (a constant); unverified: whether their end points differ (0x0218f9c4 / 0x0218fa40 not read)
        case 0x144: case 0x147:
        {
            u16 frames = Read16();
            Web3D_EventCamera(2, 0, 0, 0, 0, 0, 0, frames);
            sVm.cameraFrames = frames;
            break;
        }
        case 0x146: Read16(); Read16(); break;                 // EVCameraMoveToCommon: preset views (not known)
        case 0x145: // EVCameraWait
            if (sVm.cameraFrames)
            {
                sVm.waitFrames = sVm.cameraFrames;
                sVm.cameraFrames = 0;
                sVm.wait = BW_WAIT_FRAMES;
            }
            break;

        // --- actors
        case 0x69: // ActorNew: x, z, dir, actor id, objCode, moveCode
        {
            u16 x = BwFlex(Read16()), z = BwFlex(Read16()), dir = BwFlex(Read16()), actor = BwFlex(Read16());
            u16 obj = BwFlex(Read16());
            Read16();
            NewActor(x, z, dir, actor, obj);
            break;
        }
        case 0x6D: // ActorSetGPos: actor, x, y, z, dir
        {
            u16 actor = Read16(), x = BwFlex(Read16()), dir;
            Read16();
            {
                u16 z = BwFlex(Read16());
                dir = BwFlex(Read16());
                SetActorPos(actor, x, z, dir, TRUE);
            }
            break;
        }
        case 0x7B: // ActorJumpToGPos: actor, x, y, z
        {
            u16 actor = Read16(), x = BwFlex(Read16()), z;
            Read16();
            z = BwFlex(Read16());
            SetActorPos(actor, x, z, 0, FALSE);
            break;
        }
        case 0x67: // ActorGetGPos: actor, -> x, z
        {
            u16 actor = Read16(), vx = Read16(), vz = Read16();
            struct ObjectEvent *o = ActorObject(actor);
            const struct BwZoneMap *m = CurrentZoneMap();
            if (o)
            {
                BwVarSet(vx, o->currentCoords.x - MAP_OFFSET + (m ? m->x : 0));
                BwVarSet(vz, o->currentCoords.y - MAP_OFFSET + (m ? m->y : 0));
            }
            break;
        }

        // --- list menus
        case 0xB2: // ListMenuInitTR: x, y, default, cancellable, -> result
            sVm.menuX = min(Read8(), 20);
            sVm.menuY = min(Read8(), 10);
            sVm.menuDefault = BwFlex(Read16());
            sVm.menuCancel = Read8();
            sVm.menuDest = Read16();
            sVm.menuCount = 0;
            break;
        case 0xAF: { u16 msg = Read16(); Read16(); MenuAdd(msg, BwFlex(Read16())); break; }   // ListMenuAdd: text, hint, uid
        case 0xB0: case 0xB1: // ListMenuShow
            if (MenuShow())
                return TRUE;
            break;

        // --- more messages and words
        case 0x3A: // MsgMulti (Black 0x021b1100): an extra window, printed whole, no wait (ours: the one box)
        {
            u16 msg = Read16();
            Read16(); Read16(); Read16();
            ShowMessage(Message(BW_ZONE_TEXT, msg));
            sVm.wait = BW_WAIT_NONE;
            break;
        }
        case 0x3B: Read16(); if (sVm.messageOpen) { HideFieldMessageBox(); sVm.messageOpen = FALSE; } break;          // MsgWinCloseNo
        case 0x51: { u8 b = Read8(); u16 m = BwFlex(Read16()); if (m < MOVES_COUNT) StringCopy(Buffer(b), GetMoveName(m)); break; }
        case 0x53: case 0x54: // WordSetPartyPokeSpecies / Name
        {
            u8 b = Read8();
            u16 idx = BwFlex(Read16());
            if (idx < PARTY_SIZE)
            {
                if (op == 0x53)
                    StringCopy(Buffer(b), GetSpeciesName(GetMonData(&gPlayerParty[idx], MON_DATA_SPECIES)));
                else
                {
                    GetMonData(&gPlayerParty[idx], MON_DATA_NICKNAME, Buffer(b));
                    StringGet_Nickname(Buffer(b));
                }
            }
            break;
        }
        case 0x56: { u8 b = Read8(); u16 t = BwFlex(Read16()); if (t + 1 < NUMBER_OF_MON_TYPES) StringCopy(Buffer(b), gTypesInfo[t + 1].name); break; }

        // --- the party
        case 0x103: // PokePartyGetCount(-> n, mode) (Black 0x0215b888, jump table 0x0215b8ba):
        {           // 0 all, 1 not eggs, 2 able to battle, 3 eggs (not bad), 4 bad eggs, 5 free slots, else 0
            u16 dest = Read16(), mode = BwFlex(Read16()), n = 0, i;
            for (i = 0; i < gPlayerPartyCount; i++)
            {
                struct Pokemon *mon = &gPlayerParty[i];
                bool32 egg = GetMonData(mon, MON_DATA_IS_EGG), bad = GetMonData(mon, MON_DATA_SANITY_IS_BAD_EGG);
                if (mode == 0 || (mode == 1 && !egg) || (mode == 2 && !egg && GetMonData(mon, MON_DATA_HP))
                 || (mode == 3 && egg && !bad) || (mode == 4 && bad))
                    n++;
            }
            if (mode == 5)
                n = PARTY_SIZE - gPlayerPartyCount;
            BwVarSet(dest, mode <= 5 ? n : 0);
            break;
        }
        case 0xFE: // PokePartyGetSpecies(-> species, slot) (Black 0x0215b7e8): national dex number, 650 for an egg
        {
            u16 dest = Read16(), idx = BwFlex(Read16()), v = 0;
            if (idx < gPlayerPartyCount)
                v = GetMonData(&gPlayerParty[idx], MON_DATA_IS_EGG) ? 650
                  : SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[idx], MON_DATA_SPECIES));
            BwVarSet(dest, v);
            break;
        }
        case 0x220: // PokePartyFindEx(species, need move, -> slot, -> found) (Black 0x0216BD54): an *event* Pokémon
        {           // of that species (BwEventMonKind); with the move check, one that doesn't know the move yet
            u16 dex = BwFlex(Read16()), needMove = BwFlex(Read16()), vs = Read16(), vf = Read16(), move, i, found = 0;
            s32 kind = BwEventKind(dex, &move);
            if (kind < 0)
            {
                BwVarSet(vf, 0);           // not an event species: Black leaves the slot var alone
                break;
            }
            if (!needMove)
                move = MOVE_NONE;
            BwVarSet(vs, 0);
            for (i = 0; i < gPlayerPartyCount; i++)
            {
                struct Pokemon *mon = &gPlayerParty[i];
                if (!BwEventMonKind(mon, kind) || SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)) != dex)
                    continue;
                if (move != MOVE_NONE && MonKnowsMove(mon, move))
                    continue;
                BwVarSet(vs, i);
                found = 1;
                break;
            }
            BwVarSet(vf, found);
            break;
        }
        case 0x228: // (species, slot) (Black 0x0216BEC0): marks an event Celebi (kind 0) / beast (kind 2) used
            // (its met location 30010 -> 30011, 30012 -> 30013) if BwEventMonKind says it is one - which no
            // Pokémon of ours can be for kinds 0 and 2, so Black's handler does nothing here
            BwFlex(Read16());
            BwFlex(Read16());
            break;
        case 0x116: // PokePartyHasMoveAny(-> slot, move) (Black 0x0215baf4): the first non-egg that knows it, 6 = none
        {
            u16 dest = Read16(), mv = BwFlex(Read16()), i;
            for (i = 0; i < gPlayerPartyCount; i++)
                if (!GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && MonKnowsMove(&gPlayerParty[i], mv))
                    break;
            BwVarSet(dest, i < gPlayerPartyCount ? i : 6);
            break;
        }
        case 0x107: // CallPokeSelect(-> chose one, -> slot, eggs allowed): the order of Black's handler's reads
            sVm.battleDest = Read16();
            sVm.partyDest = Read16();
            Read16();
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            ChoosePartyMon();
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_PARTY;
            return TRUE;

        // --- money
        case 0xF9: AddMoney(&gSaveBlock1Ptr->money, BwFlex(Read16())); break;
        case 0xFA: RemoveMoney(&gSaveBlock1Ptr->money, BwFlex(Read16())); break;
        case 0xFB: { u16 dest = Read16(); BwVarSet(dest, IsEnoughMoney(&gSaveBlock1Ptr->money, BwFlex(Read16()))); break; }
        case 0x40: Read16(); Read16(); DrawMoneyBox(GetMoney(&gSaveBlock1Ptr->money), 0, 0); break;   // MoneyWinDisp (Black 0x021b063c; its x/y placement not kept)
        case 0x41: HideMoneyBox(); break;                                                          // MoneyWinClose (0x021b07e0)
        case 0x42: ChangeAmountInMoneyBox(GetMoney(&gSaveBlock1Ptr->money)); break;                // MoneyWinUpdate (0x021b0730)

        // --- clock (BW: day parts 0 morning, 1 day, 2 evening, 3 night, 4 late night)
        case 0xCF: BwVarSet(Read16(), GetDayOfWeek()); break;
        case 0xD2: BwVarSet(Read16(), (GetMonth() - MONTH_JAN) % 4); break;
        case 0xCD: // RTCGetDayPart (Black 0x0215ab18 -> 0x021690b4): the byte table 0x0209df24 [season][hour]
        {
            static const u8 sBwDayParts[4][24] = {
                {4,4,4,4,4,0,0,0,0,0,1,1,1,1,1,1,1,2,2,2,3,3,3,3},
                {4,4,4,4,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,2,2,3,3,3},
                {4,4,4,4,4,4,0,0,0,0,1,1,1,1,1,1,1,2,2,2,3,3,3,3},
                {4,4,4,4,4,4,4,0,0,0,0,1,1,1,1,1,1,2,2,3,3,3,3,3},
            };
            RtcCalcLocalTime();
            BwVarSet(Read16(), sBwDayParts[(GetMonth() - MONTH_JAN) % 4][gLocalTime.hours % 24]);
            break;
        }
        case 0xCE: // CMD_CE (Black 0x0215aaf4 -> 0x0216f830): a count of 5 tests, +1 if flag 0x960 is set
            // unverified: the other 4 tests (0x0200d298, records 7/8, 0x0200a73c, two counters >= 30) not read
            BwVarSet(Read16(), BwFlagGet(0x960) ? 1 : 0);
            break;
        case 0xD4: // TrainerCardGetBirthDate (Black 0x0215abec): the DS owner's birthday; ours has none
        {
            u16 m = Read16(), d = Read16();
            BwVarSet(m, 0);
            BwVarSet(d, 0);
            break;
        }
        case 0xEA: // HOFCheckIntegrity (Black 0x0215b190): 1 = flag 0x97B set and the Hall of Fame data valid
            // unverified: Black's 2 (save block 8 unreadable) can't happen here
            BwVarSet(Read16(), BwFlagGet(0x97B) ? 1 : 0);
            break;
        case 0x137: // SaveDataGetStatus (Black 0x02159a64): saves the game; its wait callback 0x021599a8 writes 1 saved / 0 failed
        {
            u16 dest = Read16();
            BwVarSet(dest, sVm.immediate ? 0 : TrySavingData(SAVE_NORMAL) == SAVE_STATUS_OK);
            break;
        }
        case 0x1C4: // BlackCity.GetValue(mode, -> value) (Black 0x02186d48): Black City's residents/areas
            // unverified: the value per mode (Black City's population data; ours has none): 0 as before
            BwFlex(Read16());
            BwVarSet(Read16(), 0);
            break;

        // --- scripts
        case 0x21: sVm.reserved = Read16(); break;              // RTReserveScript: next, once this one ends

        // --- map changes: the script waits through the warp and carries on on the new map (BwMapChange).
        // All read raw u16s. unverified: each one's own transition (events 0x02185534, 0x02185050,
        // 0x02184e40, 0x02184d38, 0x021854b0 not read; ours is the warp's fade), and what Black does with dir
        case 0xBE: // MapChangeFake (Black 0x021afd44): zone, x, z, dir
        case 0xBF: // MapChangeWarpPad (Black 0x021afe64): zone, x, z, dir
        case 0xC1: // MapChangeQuicksand (Black 0x021afdac): zone, x, z (unverified: the sinking effect 0x021bb578)
        case 0xC2: // MapChangeWarp (Black 0x021afcd8): zone, x, z, dir
        case 0xC4: // MapChangeCore (Black 0x021afefc): zone, x, y, z, dir
        {
            u16 zone = Read16(), x = Read16(), z;
            if (op == 0xC4)
                Read16();                                       // y
            z = Read16();
            if (op != 0xC1)
                Read16();                                       // dir
            if (BwMapChange(zone, x, z))
                return TRUE;
            break;
        }

        // ---- Commands BW's list leaves unnamed or undocumented. What each does was checked in Pokémon
        // Black's own handler code (its parameter reads, in order, and what it calls; 2026-11-26); the
        // names are only labels (some borrowed from the B2W2 SDK, whose matching handlers share them).
        // Parameter sizes: bw/param_sizes.py.

        // --- nothing for us to do: sub-event bookkeeping, debug output, the field closing for an
        // app (ours draw over it), wireless, records, interactive-music switches
        case 0x30: break;                                           // RTFinishSubEvents
        case 0x06: Read16(); break;                               // DebugPrint
        case 0x14A: case 0x14B: break;                            // FieldOpen, FieldClose
        case 0xA3: case 0xA4: Read16(); break;                    // ISSSwitchEnable / Disable
        case 0xA5: { u16 dest = Read16(); Read16(); BwVarSet(dest, 0); break; }   // ISSSwitchQuery(-> on, switch)
        case 0x23A: Read16(); Read16(); break;                    // Records.Add
        case 0x25F: break;                                        // BGMAmbienceResume
        case 0x13B: BwVarSet(Read16(), 0); break;                 // CMD_13b (Black 0x0215f214): 0x02087dc4 (ARM; unverified: likely the DSi-mode check): 0
        case 0x13C: case 0x13D: case 0x13E: break;                // a sound state on / off (Black's handlers), comm housekeeping
        case 0x8E: case 0x179: break;                             // EndTrainerBattle, EndWildBattle (ours end themselves)
        case 0x17A: // CallWildLose (Black 0x0215b408): its white-out event replaces the script, which ends here
            sVm.depth = 0;                                        // (our battle end performs the white-out itself)
            break;
        case 0x156: // CallGameClear(v) (Black 0x021b4ee0): the game-clear event replaces the script, which ends here
            // unverified: the game-clear sequence itself (event 0x0215f735) and what v selects: not played here
            BwFlex(Read16());
            sVm.depth = 0;
            break;
        case 0x167: // CMD_167(a, byte b) (Black 0x0215d34c): b <= 1 hands over to event 0x02155a98 and ends the script
        {
            // unverified: which feature; b > 1 runs app process 0x70 (not done here: the script goes on)
            BwFlex(Read16());
            if (Read8() <= 1)
                sVm.depth = 0;
            break;
        }
        case 0x139: BwVarSet(Read16(), 0); break;                 // GameCommGetStatus (Black 0x0215f1c8): 0 first; idle comms end the wait at once
        case 0x160: BwVarSet(Read16(), 0); break;                 // NetConnectWiFiBattle (Black 0x021b4c34): used slots of 32 (0x02009a34): none here
        case 0x175: case 0x176: BwVarSet(Read16(), 0); break;     // CMD_175 / 176 (Black 0x0217f8a0 / 0x0217f8d0): no link work -> 0
        case 0x169: // CMD_169(byte kind, arg, -> result) (Black 0x0215d504)
        {
            u8 kind = Read8();
            u16 dest;
            BwFlex(Read16());
            dest = Read16();
            if (kind >= 30 && kind <= 39)
                BwVarSet(dest, 0);   // no partner work (0x02012f80) in ours: Black writes 0
            // unverified: kinds 0..29 (jump table at 0x0215d56c not traced): result left as it was
            break;
        }
        case 0x37: Read16(); break;                               // MsgSetLoadingSpinner
        case 0xA0: break;                                         // BGMWait

        // --- fades: Black's handlers all call one fade with (mode, colour): modes 0/2 in, 1/3 out (0/1 at
        // speed -1, 2/3 at speed 4 - their exact timing is our estimate), colour 0 black, 1 white
        case 0x1AD: case 0x1B2:                                   // InBlackQ
            BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
            break;
        case 0x1AE: BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK); break;   // OutBlackQ
        case 0x1AF: BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_WHITE); break;   // InWhiteQ
        case 0x1B0: BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_WHITE); break;   // OutWhiteQ
        case 0x1B5: BeginNormalPaletteFade(PALETTES_ALL, 2, 16, 0, RGB_BLACK); break;   // InBlack
        case 0x1B6: BeginNormalPaletteFade(PALETTES_ALL, 2, 0, 16, RGB_BLACK); break;   // OutBlack
        case 0x1B7: BeginNormalPaletteFade(PALETTES_ALL, 2, 16, 0, RGB_WHITE); break;   // InWhite
        case 0x1B8: BeginNormalPaletteFade(PALETTES_ALL, 2, 0, 16, RGB_WHITE); break;   // OutWhite
        case 0x1B1: sVm.wait = BW_WAIT_FADE; break;               // Fade.Wait

        // --- music
        // unverified: Black's BGMPlayEx (0x021aee28) / PlayMapBGMEx (0x021af044) wait for their song-change task
        // (0x02029a04 / 0x020298a0, not read: its length) and pause / resume the ambient channels; ours change
        // the song at once and don't wait
        case 0x248: // BGMPlayEx: a song, faded in over `interval` frames
        {
            u16 song = BwSong(Read16());
            Read16();
            if (song)
                PlayNewMapMusic(song);
            break;
        }
        case 0x24B: // PlayMapBGMEx: back to the map's music
            Read16();
            PlayNewMapMusic(GetCurrLocationDefaultMusic());
            break;
        case 0xA1: // BGMPush: remember the song (BGMPop brings it back)
            Read16();
            sBwPushedSong = GetCurrentMapMusic();
            break;
        case 0xA2: // BGMPop
            Read16(); Read16();
            PlayNewMapMusic(sBwPushedSong ? sBwPushedSong : GetCurrLocationDefaultMusic());
            sBwPushedSong = 0;
            break;

        // --- the field
        case 0x252: ShowMapNamePopup(); break;                    // Field.CallPlaceNameDisp
        case 0xE3: // PlayerEnableRunningShoes (Black 0x0215b068 sets flag 0x963); ours reads FLAG_SYS_B_DASH
        {
            u16 id = BwFlagId(0x963);
            FlagSet(FLAG_SYS_B_DASH);
            if (id)
                FlagSet(id);
            break;
        }
        case 0xD3: BwVarSet(Read16(), sVm.zone); break;           // FieldGetZoneID
        case 0x22: BwVarSet(Read16(), 0); break;                  // FieldGetContinueFlag (Black 0x02159708); unverified: what sets Black's byte
        case 0xD8: // MapReplaceIsEventSet(id, -> set)
        {
            u16 id = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, id < BW_MAP_REPLACE_COUNT && FlagGet(FLAG_UNOVA_START + BW_MAP_REPLACE_FLAG + id));
            break;
        }
        case 0xDA: // MapReplaceSetEvent(id, on, reload): the room after the battle, and so on
        {
            u16 id = BwFlex(Read16()), on = BwFlex(Read16());
            Read16();
            if (id < BW_MAP_REPLACE_COUNT)
            {
                if (on)
                    FlagSet(FLAG_UNOVA_START + BW_MAP_REPLACE_FLAG + id);
                else
                    FlagClear(FLAG_UNOVA_START + BW_MAP_REPLACE_FLAG + id);
                Web3D_MapReplace(id, on);
            }
            break;
        }
        case 0x78: // PlayerGetExState: 0 walking, 1 cycling, 2 surfing
            BwVarSet(Read16(), TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING) ? 2
                             : TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_BIKE) ? 1 : 0);
            break;
        case 0x75: Read16(); break;                               // PlayerSetSpecialSequence (poses)
        case 0x77: break;                                         // PlayerTurnByTrigger

        // --- the clock
        case 0xD0: // RTCGetDate(-> month, -> day)
        {
            u16 m = Read16(), d = Read16();
            BwVarSet(m, GetMonth() - MONTH_JAN + 1);
            BwVarSet(d, GetDay());
            break;
        }
        case 0xD1: // RTCGetTime(-> hour, -> minute)
        {
            u16 h = Read16(), mi = Read16();
            RtcCalcLocalTime();
            BwVarSet(h, gLocalTime.hours);
            BwVarSet(mi, gLocalTime.minutes);
            break;
        }

        // --- the party
        case 0x102: { u16 dest = Read16(), i = BwFlex(Read16()); BwVarSet(dest, i < PARTY_SIZE && GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG)); break; }  // IsEgg
        case 0xFC: // PokePartyGetHappiness(-> friendship, slot) (Black 0x0215b704): 0 for an egg or an empty slot
        {
            u16 dest = Read16(), i = BwFlex(Read16());
            BwVarSet(dest, i < gPlayerPartyCount && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG)
                         ? GetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP) : 0);
            break;
        }
        case 0xFD: // PokePartyAdjustHappiness(slot, amount, mode: 0 set / 1 add / 2 subtract, a raw u16) (Black 0x0215b74c)
        {
            u16 i = BwFlex(Read16()), n = BwFlex(Read16()), mode = Read16();
            if (i < gPlayerPartyCount && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
            {
                u32 f = GetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP);
                if (mode == 0)
                    f = min(n, 255);
                else if (mode == 1)
                    f = min(f + n, 255);
                else if (mode == 2)
                    f = f < n ? 0 : f - n;
                SetMonData(&gPlayerParty[i], MON_DATA_FRIENDSHIP, &f);   // other modes: written back unchanged
            }
            break;
        }
        // unverified: Black's 0x0215b824 writes param 111 (the form); whether our form order matches
        // Black's form numbers per species was not checked, so 0 as before
        case 0xFF: { u16 dest = Read16(); Read16(); BwVarSet(dest, 0); break; }   // GetForme
        case 0x10A: // GetMove(-> move, slot, move slot)
        {
            u16 dest = Read16(), i = BwFlex(Read16()), m = BwFlex(Read16());
            BwVarSet(dest, i < PARTY_SIZE && m < MAX_MON_MOVES ? GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + m) : 0);
            break;
        }
        case 0x115: // PokePartyHasMove(-> knows it, move, slot) (Black 0x0215bab0 -> 0x0215b500): never for an egg
        {
            u16 dest = Read16(), mv = BwFlex(Read16()), i = BwFlex(Read16()), k;
            bool32 has = FALSE;
            for (k = 0; i < gPlayerPartyCount && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG) && k < MAX_MON_MOVES; k++)
                if (GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + k) == mv)
                    has = TRUE;
            BwVarSet(dest, has);
            break;
        }
        case 0x10B: // PokePartyLearnMove(slot, move slot, move) (Black 0x0215bd2c): move 0 = forget that move
        {
            u16 i = BwFlex(Read16()), m = BwFlex(Read16()), move = BwFlex(Read16()), k;
            struct Pokemon *mon = &gPlayerParty[i];
            if (i >= gPlayerPartyCount)
                break;
            if (m > MAX_MON_MOVES)
            {
                GiveMoveToMon(mon, move);   // 0x020180f4; unverified: what it does with four moves already
            }
            else if (move == MOVE_NONE)
            {
                // the later moves, their PP and PP-ups move up one slot; the last slot is cleared
                u8 bonuses = GetMonData(mon, MON_DATA_PP_BONUSES), newBonuses = 0;
                u16 moves[MAX_MON_MOVES];
                u8 pp[MAX_MON_MOVES];
                if (m >= MAX_MON_MOVES)
                    break;                  // unverified: Black's move slot 4 (no use)
                for (k = 0; k < MAX_MON_MOVES; k++)
                {
                    u32 from = k < m ? k : k + 1;
                    moves[k] = from < MAX_MON_MOVES ? GetMonData(mon, MON_DATA_MOVE1 + from) : MOVE_NONE;
                    pp[k] = from < MAX_MON_MOVES ? GetMonData(mon, MON_DATA_PP1 + from) : 0;
                    if (from < MAX_MON_MOVES)
                        newBonuses |= ((bonuses >> (2 * from)) & 3) << (2 * k);
                }
                for (k = 0; k < MAX_MON_MOVES; k++)
                {
                    SetMonData(mon, MON_DATA_MOVE1 + k, &moves[k]);
                    SetMonData(mon, MON_DATA_PP1 + k, &pp[k]);
                }
                SetMonData(mon, MON_DATA_PP_BONUSES, &newBonuses);
            }
            else if (m < MAX_MON_MOVES)
            {
                RemoveMonPPBonus(mon, m);   // 0x020181f4(mon, move, slot); unverified: its PP / PP-up handling
                SetMonMoveSlot(mon, move, m);
            }
            break;
        }
        case 0x111: // PokePartySetIV(slot, param 70-75 = HP, Atk, Def, Speed, SpAtk, SpDef, value <= 31) (Black 0x0215c0d0)
        {
            u16 i = BwFlex(Read16()), id = BwFlex(Read16()), v = BwFlex(Read16());
            if (id >= 70 && id <= 75 && v <= MAX_PER_STAT_IVS && i < gPlayerPartyCount)
            {
                u32 iv = v;
                SetMonData(&gPlayerParty[i], MON_DATA_HP_IV + (id - 70), &iv);
                CalculateMonStats(&gPlayerParty[i]);
            }
            break;
        }
        case 0x11A: // PokePartyGetMetDate(-> a, -> b, -> c, slot) (Black 0x0215c064: params 146-148); ours keep no met date
        {
            u16 a = Read16(), b = Read16(), c = Read16();
            BwFlex(Read16());
            BwVarSet(a, 0);
            BwVarSet(b, 0);
            BwVarSet(c, 0);
            break;
        }
        case 0x106: // CallEggHatch(-> slot) (Black 0x021b63d4): the first egg (not bad) with its counter at 0
        {
            u16 dest = Read16(), k;
            for (k = 0; k < gPlayerPartyCount; k++)
                if (GetMonData(&gPlayerParty[k], MON_DATA_IS_EGG) && !GetMonData(&gPlayerParty[k], MON_DATA_SANITY_IS_BAD_EGG)
                 && GetMonData(&gPlayerParty[k], MON_DATA_FRIENDSHIP) == 0)
                    break;
            if (k == gPlayerPartyCount || sVm.immediate)
                break;                      // Black: no egg ready -> returns 0, dest untouched
            BwVarSet(dest, k);
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            gSpecialVar_0x8004 = k;
            EggHatch();                     // our hatching scene; its return re-enables the script
            ScriptContext_Stop();
            return TRUE;
        }
        case 0x108: // GetLearnedMoveCount
        {
            u16 dest = Read16(), i = BwFlex(Read16()), k, n = 0;
            for (k = 0; i < PARTY_SIZE && k < MAX_MON_MOVES; k++)
                if (GetMonData(&gPlayerParty[i], MON_DATA_MOVE1 + k))
                    n++;
            BwVarSet(dest, n);
            break;
        }
        case 0x101: // PokePartyIsFullHP(-> full, slot) (Black 0x0215b660): an egg counts as full
        {
            u16 dest = Read16(), i = BwFlex(Read16());
            BwVarSet(dest, i < gPlayerPartyCount && (GetMonData(&gPlayerParty[i], MON_DATA_HP) == GetMonData(&gPlayerParty[i], MON_DATA_MAX_HP)
                                                    || GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG)));
            break;
        }
        case 0x100: BwVarSet(Read16(), PartyHasPokerus()); break;            // IsPokerusAny
        case 0x113: // PokePartyIsOriginGame(-> yes, slot) (Black 0x0215be24): OT id, OT name, OT sex and game are the player's
        {
            u16 dest = Read16(), i = BwFlex(Read16());
            bool32 yes = FALSE;
            if (i < gPlayerPartyCount)
            {
                struct Pokemon *mon = &gPlayerParty[i];
                u8 name[PLAYER_NAME_LENGTH + 1];
                const u8 *id = gSaveBlock2Ptr->playerTrainerId;
                GetMonData(mon, MON_DATA_OT_NAME, name);
                yes = GetMonData(mon, MON_DATA_OT_ID) == (id[0] | (id[1] << 8) | (id[2] << 16) | ((u32)id[3] << 24))
                   && StringCompare(name, gSaveBlock2Ptr->playerName) == 0
                   && GetMonData(mon, MON_DATA_OT_GENDER) == gSaveBlock2Ptr->playerGender
                   && GetMonData(mon, MON_DATA_MET_GAME) == GAME_VERSION;
            }
            BwVarSet(dest, yes);
            break;
        }
        case 0x112: // GetEVTotal
        {
            u16 dest = Read16(), i = BwFlex(Read16()), k, n = 0;
            for (k = 0; i < PARTY_SIZE && k < NUM_STATS; k++)
                n += GetMonData(&gPlayerParty[i], MON_DATA_HP_EV + k);
            BwVarSet(dest, n);
            break;
        }
        case 0x114: // PokePartyGetCountBySpecies(species, -> count) (Black 0x0215b904): its dex number, any form, not eggs
        {
            u16 dex = BwFlex(Read16()), dest = Read16(), k, n = 0;
            for (k = 0; dex && dex <= NATIONAL_DEX_GENESECT && k < gPlayerPartyCount; k++)
                if (!GetMonData(&gPlayerParty[k], MON_DATA_IS_EGG) && SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[k], MON_DATA_SPECIES)) == dex)
                    n++;
            BwVarSet(dest, n);
            break;
        }
        case 0x118: // PokePartyFind(species, -> found, -> slot) (Black 0x0215ba18): as 0x114, the first one
        {
            u16 dex = BwFlex(Read16()), ok = Read16(), slot = Read16(), k;
            BwVarSet(ok, 0);
            for (k = 0; dex && dex <= NATIONAL_DEX_GENESECT && k < gPlayerPartyCount; k++)
            {
                if (!GetMonData(&gPlayerParty[k], MON_DATA_IS_EGG) && SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[k], MON_DATA_SPECIES)) == dex)
                {
                    BwVarSet(ok, 1);
                    BwVarSet(slot, k);
                    break;
                }
            }
            break;
        }
        case 0x10D: // PokePartyGetMemberByType(-> slot, mode) (Black 0x0215b848): 1 the first non-egg, 2 the first
        {           // able to battle; none: the party count; other modes 0
            u16 dest = Read16(), mode = BwFlex(Read16()), k = 0;
            if (mode == 1 || mode == 2)
                for (k = 0; k < gPlayerPartyCount; k++)
                    if (!GetMonData(&gPlayerParty[k], MON_DATA_IS_EGG) && (mode == 1 || GetMonData(&gPlayerParty[k], MON_DATA_HP)))
                        break;
            BwVarSet(dest, k);
            break;
        }
        case 0x11B: // GetTypes(-> type 1, -> type 2, slot): BW's type numbers are the games' usual order
        {
            u16 t1 = Read16(), t2 = Read16(), i = BwFlex(Read16());
            u16 sp = i < PARTY_SIZE ? GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) : SPECIES_NONE;
            BwVarSet(t1, BwType(GetSpeciesType(sp, 0)));
            BwVarSet(t2, BwType(GetSpeciesType(sp, 1)));
            break;
        }
        case 0x11D: Read16(); break;                              // TrainerCard.SetFavePokemon
        case 0x11E: Read16(); break;                              // TrainerCard.SaveGymVictoryParty
        case 0x121: // BoxGetCount(-> n, mode) (Black 0x0215b994, jump table 0x0215b9ce):
        {           // 0 stored, 1/2 stored non-eggs, 3 eggs, 4 none, 5 free slots (Black 720 - stored; ours our PC's size)
            u16 dest = Read16(), mode = BwFlex(Read16());
            u32 b, s, used = 0, eggs = 0;
            for (b = 0; b < TOTAL_BOXES_COUNT; b++)
                for (s = 0; s < IN_BOX_COUNT; s++)
                    if (GetBoxMonDataAt(b, s, MON_DATA_SPECIES))
                    {
                        used++;
                        if (GetBoxMonDataAt(b, s, MON_DATA_IS_EGG))
                            eggs++;
                    }
            switch (mode)
            {
            case 0:  BwVarSet(dest, used); break;
            case 1: case 2: BwVarSet(dest, used - eggs); break;
            case 3:  BwVarSet(dest, eggs); break;
            case 5:  BwVarSet(dest, TOTAL_BOXES_COUNT * IN_BOX_COUNT - used); break;
            default: BwVarSet(dest, 0); break;
            }
            break;
        }

        // --- items
        case 0xBB: // ItemGetPocket(item, -> pocket): Black's own (0 items, 1 medicine, 2 TMs, 3 berries, 4 key items)
        {
            u16 bwItem = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, bwItem < ARRAY_COUNT(sBwItemPocket) ? sBwItemPocket[bwItem] : 0);
            break;
        }
        case 0xBA: { u16 it = Item(Read16()), dest = Read16(); BwVarSet(dest, it && GetItemPocket(it) == POCKET_TM_HM); break; }   // IsTMHM (Black 0x021af6c4)
        // unverified: Black's 0x021af71c writes item data field 15 (4 = Poké Ball, see 0x0215c40c); which
        // byte of a/0/2/4 that is (0x02020fe4's switch) was not read, so no table yet: 0 as before
        case 0xBD: { Read16(); BwVarSet(Read16(), 0); break; }    // GetClass

        // --- the Pokédex (Black counts national 1..649: 0x0200c720 only rejects 0 and > 649)
        case 0xDD: // PokeDexGetCount(mode 0 seen / 1 caught, -> count) (Black 0x0215af98); other modes 0
        {
            u16 mode = BwFlex(Read16()), dest = Read16(), sp, n = 0;
            if (mode <= 1)
                for (sp = 1; sp <= NATIONAL_DEX_GENESECT; sp++)
                    if (GetSetPokedexFlag(sp, mode ? FLAG_GET_CAUGHT : FLAG_GET_SEEN))
                        n++;
            BwVarSet(dest, n);
            break;
        }
        case 0xDF: // PokeDexIsRegist(mode 0 seen / 1 caught, species, -> registered) (Black 0x0215af40); other modes 0
        {
            u16 mode = BwFlex(Read16()), dex = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, mode <= 1 && dex && dex <= NATIONAL_DEX_GENESECT && GetSetPokedexFlag(dex, mode ? FLAG_GET_CAUGHT : FLAG_GET_SEEN));
            break;
        }
        case 0xDE: // PokeDexRegist(mode, species) (Black 0x0215aee8): mode 0 = seen and caught; other modes do nothing
        {
            u16 mode = BwFlex(Read16()), dex = BwFlex(Read16());
            if (mode == 0 && dex && dex <= NATIONAL_DEX_GENESECT)
            {
                GetSetPokedexFlag(dex, FLAG_SET_SEEN);
                GetSetPokedexFlag(dex, FLAG_SET_CAUGHT);
            }
            break;
        }

        // --- BW's animated buildings (Black's BM* commands, "static props"): the page plays them
        case 0x127: // CreateHandle(-> handle, type, x, z): a handle is a slot remembering the building
        {
            u16 dest = Read16(), type = BwFlex(Read16()), x = BwFlex(Read16()), z = BwFlex(Read16()), i;
            for (i = 0; i < ARRAY_COUNT(sBwProps) - 1 && sBwProps[i].used; i++)
                ;
            sBwProps[i].used = TRUE;
            sBwProps[i].type = type;
            sBwProps[i].x = x;
            sBwProps[i].z = z;
            BwVarSet(dest, i);
            break;
        }
        case 0x128: { u16 h = BwFlex(Read16()); if (h < ARRAY_COUNT(sBwProps)) sBwProps[h].used = FALSE; break; }   // ReleaseHandle
        case 0x129: case 0x124: // HndPlayAudioVisualAnm / HndPlayAnm(handle, clip)
        {
            u16 h = BwFlex(Read16()), anim = BwFlex(Read16());
            if (h < ARRAY_COUNT(sBwProps))
                Web3D_PropCommand(1, sBwProps[h].type, sBwProps[h].x, sBwProps[h].z, anim);
            break;
        }
        case 0x12C: { u16 h = BwFlex(Read16()); if (h < ARRAY_COUNT(sBwProps)) Web3D_PropCommand(3, sBwProps[h].type, sBwProps[h].x, sBwProps[h].z, 0); break; }  // HndPauseAnm
        case 0x12A: Read16(); sVm.wait = BW_WAIT_PROP; sVm.waitFrames = 2; break;      // HndWaitAnm
        case 0x12E: case 0x12B: // PlayAnm / PlayAnmInv(type, x, z): its first clip, forwards or backwards
        {
            u16 type = BwFlex(Read16()), x = BwFlex(Read16()), z = BwFlex(Read16());
            Web3D_PropCommand(op == 0x12B ? 2 : 1, type, x, z, 0);
            break;
        }
        case 0x12D: Read16(); Read16(); Read16(); Read16(); break;                       // SetVisible (not yet)
        case 0x126: Read16(); Read16(); Read16(); Read16(); break;                       // ChangeMdlID (not yet)
        case 0x125: break;                                                               // PlayHOFMachineSeq

        case 0xCC: BwVarSet(Read16(), Top()->text); break;      // RTGetTextFile: the running script's text file
        case 0x1EC: // ObjInit.SetNPCGPos(index, dir, x, y, z) (Black 0x0215b2c4 -> 0x02162748): entry `index` of
        {           // the zone's NPC list stands here, unless it's on a rail; y (height): ours are flat
            // The first parameter is an index into the zone's NPC list, not an actor id. For every use in
            // Black's scripts (zones 16, 136, 191, 205, 321, 326) the NPC at that index has uid == index and
            // is not on a rail (checked in the ROM's zone entities, a/1/2/5), so the index is used as the uid.
            u16 index = BwFlex(Read16()), dir = BwFlex(Read16()), x = BwFlex(Read16()), z;
            Read16();
            z = BwFlex(Read16());
            SetActorPos(index, x, z, dir, TRUE);
            break;
        }
        case 0x1EB: case 0x1EA: Read16(); Read16(); Read16(); Read16(); break;   // ObjInit warp / sign positions (not yet)

        // --- CallPokeNameInput(-> done, party slot, transition): the nickname screen for that Pokémon
        // (Black's handler reads them in that order)
        case 0x105:
        {
            u16 dest = Read16(), slot = BwFlex(Read16());
            Read16();
            if (slot >= gPlayerPartyCount || sVm.immediate)
            {
                BwVarSet(dest, 0);
                break;
            }
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            sVm.partyDest = dest;
            gSpecialVar_0x8004 = slot;
            ChangePokemonNickname();
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_FIELD;
            return TRUE;
        }

        // --- CallXTransceiver(call): Black's app plays the call (its lines: a/0/0/2 file 191 + call); here
        // they're said in the message box, one after another
        case 0x155:
        {
            u16 id = BwFlex(Read16());
            if (id < ARRAY_COUNT(sBwCalls) && sBwCalls[id].strings && *sBwCalls[id].count && !sVm.immediate)
            {
                sVm.callId = id;
                sVm.callLine = 0;
                PlaySE(SE_POKENAV_CALL);
                ShowMessage(sBwCalls[id].strings[0]);
                sVm.wait = BW_WAIT_CALL;
            }
            break;
        }

        // --- the Pokémon Center: BW's healing jingle (SEQ_ME_ASA, our heal fanfare), and wait for it
        case 0x12F:
            Read16();
            if (!PlayBwFanfare(MUS_BW_ME_ASA))
                PlayFanfare(MUS_HEAL);
            sVm.wait = BW_WAIT_FANFARE;
            break;

        // --- audit batches 4-6 (ops 0x1AD-0x260), checked against Black's handlers (2026-11-27)

        // the elevator-style destination menus (global 10405-10424)
        case 0x1CB: // DestList.Set(offset) (Black 0x021b6ae0): the table is inline script data at pc + offset
        {
            s32 off = Read32();
            sVm.destList = f->code + f->pc + off;
            sVm.destListEnd = f->code + f->size;
            break;
        }
        case 0x1CC: // DestList.AddMenu (Black 0x021b6afc): a list item per destination outside this zone, value = its index
        {
            u32 i;
            for (i = 0; i < 8 && BwDestEntry(i); i++)
                if (BwDestField(i, 1) != sVm.zone)
                    MenuAdd(BwDestField(i, 0), i);
            break;
        }
        case 0x1CD: // DestList.Warp(index) (Black 0x021b6b6c): to that entry's zone and tile; yields either way
        {
            u16 index = BwFlex(Read16());
            if (BwDestEntry(index) && BwMapChange(BwDestField(index, 1), BwDestField(index, 2), BwDestField(index, 4)))
                return TRUE;
            return TRUE;                   // Black returns 1 without an event too: on next frame
        }

        // the Pokédex (Black's own counts, see BwDexCountEx)
        case 0x1CE: // PokeDex.IsComplete(-> result, mode) (Black 0x021b5eb8): 1 national, 2 Unova seen, 3 Unova caught
        {
            u16 dest = Read16(), mode = BwFlex(Read16());
            if (mode >= 1 && mode <= 3)    // other modes: dest untouched
                BwVarSet(dest, BwDexComplete(mode));
            break;
        }
        case 0x1CF: // PokeDex.GetEvaluation(mode, -> message, -> count) (Black 0x021b5df8): Juniper's rating
        {           // tables 0x021d992c / 0x021d9904 / 0x021d98dc: {max count, message}, a 0 max ends the list
            static const u16 sNational[][2] = {{39, 34}, {79, 35}, {119, 36}, {159, 37}, {199, 38}, {249, 39}, {299, 40},
                {349, 41}, {399, 42}, {449, 43}, {499, 44}, {549, 45}, {599, 46}, {614, 47}, {629, 48}, {633, 49}, {0, 49}};
            static const u16 sUnovaSeen[][2] = {{14, 4}, {24, 5}, {39, 6}, {59, 7}, {89, 8}, {114, 9}, {134, 10}, {144, 11}, {149, 12}, {0, 12}};
            static const u16 sUnovaCaught[][2] = {{29, 21}, {49, 22}, {69, 23}, {89, 24}, {104, 25}, {119, 26}, {134, 27}, {144, 28}, {149, 29}, {0, 29}};
            u16 mode = BwFlex(Read16()), msgDest = Read16(), countDest = Read16(), count, msg;
            const u16 (*t)[2];
            BwVarSet(msgDest, 5);
            BwVarSet(countDest, 0);
            if (mode == 1)
            {
                count = BwDexCountEx(FlagGet(FLAG_UNOVA_START + BW_NATIONAL_DEX_FLAG) ? BW_DEX_NATIONAL_CAUGHT : BW_DEX_UNOVA_CAUGHT, FALSE);
                t = sNational;
                msg = BwDexComplete(1) ? 50 : 0xFFFF;
            }
            else if (mode == 2)
            {
                count = BwDexCountEx(BW_DEX_UNOVA_SEEN, FALSE);
                t = sUnovaSeen;
                msg = BwDexComplete(2) ? 13 : 0xFFFF;
            }
            else if (mode == 3)
            {
                count = BwDexCountEx(BW_DEX_UNOVA_CAUGHT, FALSE);
                t = sUnovaCaught;
                msg = BwDexComplete(3) ? 30 : 0xFFFF;
            }
            else
            {
                break;
            }
            if (msg == 0xFFFF)
                for (;; t++)
                    if ((*t)[0] == 0 || count <= (*t)[0])
                    {
                        msg = (*t)[1];
                        break;
                    }
            BwVarSet(msgDest, msg);
            BwVarSet(countDest, count);
            break;
        }
        case 0x1D0: FlagSet(FLAG_UNOVA_START + BW_NATIONAL_DEX_FLAG); break;     // PokeDex.GiveNational (Black 0x0215afe0)
        case 0x1D1: BwVarSet(Read16(), FlagGet(FLAG_UNOVA_START + BW_NATIONAL_DEX_FLAG)); break;   // PokeDex.HasNational (0x0215aff4)
        // PokeDex.SetMode (Black 0x0215b014): Black's dex bits 1..10 := 1; unverified: what they switch in its Pokédex app
        case 0x1D2: FlagSet(FLAG_UNOVA_START + BW_DEX_MODE1_FLAG); break;
        case 0x1DA: // Block29.SlotHas(slot, -> result) (Black 0x021cff78): 0 first, 1 only for a slot record ours never has
            BwFlex(Read16());
            BwVarSet(Read16(), 0);
            break;

        // the move tutors (global 2280-2299) and the Move Relearner
        case 0x1E4: { u16 mode = BwFlex(Read16()); BwVarSet(Read16(), BwTutorScan(mode, TRUE)); break; }   // MoveTutor.CheckParty (Black 0x021b60f4)
        case 0x1E5: // MoveTutor.CheckMon(mode, slot, -> result) (Black 0x021b6164): 0 ok, 1 can't learn, 2 not friendly, 3 knows it
        {
            u16 mode = BwFlex(Read16()), slot = BwFlex(Read16()), dest = Read16(), r = 1, move;
            if (slot < gPlayerPartyCount && (move = BwTutorMove(&gPlayerParty[slot], mode)) != MOVE_NONE)
            {
                struct Pokemon *mon = &gPlayerParty[slot];
                if (!GetMonData(mon, MON_DATA_IS_EGG) && MonKnowsMove(mon, move))
                    r = 3;
                else if (GetMonData(mon, MON_DATA_FRIENDSHIP) < 255)
                    r = 2;
                else
                    r = 0;
            }
            BwVarSet(dest, r);
            break;
        }
        case 0x1E7: // MoveTutor.Teach(mode, -> result, -> slot) (Black 0x021b61e8)
        {
            u16 mode = BwFlex(Read16()), result = Read16();
            Read16();
            if (BwTutorScan(mode, FALSE) != 0)
            {
                BwVarSet(result, 0);       // nobody can learn it: result 0, on next frame (Black returns 1, no event)
                return TRUE;
            }
            // unverified: Black's party-select-and-teach app (0x0215a0e8) and what it writes: not done here,
            // result and slot are left as they were
            break;
        }
        case 0x1E8: // MoveRelearner.HasMoves(-> result, slot) (Black 0x0215bfd4); invalid slot: result untouched
        {           // unverified: that Black's list 0x0216f948 is the level-up moves (not dumped)
            u16 dest = Read16(), slot = BwFlex(Read16());
            if (slot < gPlayerPartyCount)
                BwVarSet(dest, CanBoxMonRelearnMoves(&gPlayerParty[slot].box, MOVE_RELEARNER_LEVEL_UP_MOVES) != 0);
            break;
        }

        // the party
        case 0x236: // (-> type, slot) (Black 0x021b62c8): the Hidden Power type, 0xFFFF if it can't learn TM10
        {
            u16 dest = Read16(), slot = BwFlex(Read16()), type = 0xFFFF;
            if (slot < gPlayerPartyCount && CanLearnTeachableMove(GetMonData(&gPlayerParty[slot], MON_DATA_SPECIES), MOVE_HIDDEN_POWER))
                type = BwHiddenPowerType(&gPlayerParty[slot]);
            BwVarSet(dest, type);
            break;
        }
        case 0x237: // (slot, mode, -> result) (Black 0x021b5ce8): the IV judge; mode 0 the total, no such slot 0
        {
            u16 slot = BwFlex(Read16()), mode = BwFlex(Read16()), dest = Read16();
            u32 i, sum = 0;
            if (slot >= gPlayerPartyCount)
            {
                BwVarSet(dest, 0);
                break;
            }
            for (i = 0; i < NUM_STATS; i++)
                sum += GetMonData(&gPlayerParty[slot], MON_DATA_HP_IV + i);
            if (mode == 0)
                BwVarSet(dest, sum);
            // unverified: modes 1-7 (jump table 0x021b5d98, not dumped; Black's scripts use mode 0 only): not written
            break;
        }
        case 0x238: // (-> move) (Black 0x021b6590): the move of a random TM/HM in the bag, 0 if there's none
        {           // (Black picks among its pocket's slots in its order; ours are in our pocket's order)
            u16 dest = Read16(), n = 0, i, k, move = 0;
            for (i = 0; i < gBagPockets[POCKET_TM_HM].capacity; i++)
                if (GetBagItemId(POCKET_TM_HM, i) != ITEM_NONE)
                    n++;
            if (n)
            {
                k = ((u32)Random() * n) >> 16;
                for (i = 0; i < gBagPockets[POCKET_TM_HM].capacity; i++)
                    if (GetBagItemId(POCKET_TM_HM, i) != ITEM_NONE && k-- == 0)
                    {
                        move = ItemIdToBattleMoveId(GetBagItemId(POCKET_TM_HM, i));
                        break;
                    }
            }
            BwVarSet(dest, move);
            break;
        }

        // tables in Black's code
        case 0x232: case 0x233: // (index, -> value) (Black 0x0215b464 / 0x0215b488): u16 tables 0x02171160 / 0x02171170
        {
            static const u16 sTable232[] = {0xF, 0x37, 0x40, 0x1E, 0x35, 0x2B, 0x9A, 0xD};
            static const u16 sTable233[] = {0x11D, 0x219, 0x217, 0x119, 0x60, 0x21A, 0x218, 0x11C};
            u16 i = BwFlex(Read16()), dest = Read16();
            if (i < 8)                     // unverified: past the 8 entries dumped (Black has no bounds check): left as it was
                BwVarSet(dest, op == 0x232 ? sTable232[i] : sTable233[i]);
            break;
        }
        case 0x234: // (index, -> value) (Black 0x021b7364): table 0x021d99e8, index >= 11 reads entry 0
        {
            static const u16 sTable[] = {0x75, 0x75, 0x76, 0x85, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE};
            u16 i = BwFlex(Read16());
            BwVarSet(Read16(), sTable[i < ARRAY_COUNT(sTable) ? i : 0]);
            break;
        }
        case 0x20D: // (wide, -> a, -> b, -> c) (Black 0x021d2468): a random pick n < 22 (30 if wide): n + 22, n + 53, table[n]
        {
            // unverified: Black's special date (save block 37 bytes 14/15 against today's date: n = 30, a = 52,
            // b = 83) - ours keeps no such date, so it's always the random pick
            static const u16 sTable[] = {0x06A1, 0x05D6, 0x0699, 0x05FE, 0x0687, 0x05A3, 0x0624, 0x06A3, 0x061A, 0x06B5,
                0x060B, 0x0602, 0x06A0, 0x057D, 0x0249, 0x020A, 0x0257, 0x024B, 0x0253, 0x0208, 0x01FF, 0x0213, 0x0233,
                0x0210, 0x022B, 0x0252, 0x0206, 0x0245, 0x026A, 0x02C5, 0x062B};   // 0x021DD6D0
            u16 wide = BwFlex(Read16()), a = Read16(), b = Read16(), c = Read16();
            u16 n = ((u32)Random() * (wide ? 30 : 22)) >> 16;   // Black 0x020056EC: rand * n >> 32
            BwVarSet(a, n + 22);
            BwVarSet(b, n + 53);
            BwVarSet(c, sTable[n]);
            break;
        }
        case 0x25C: // six -> vars (Black 0x0215f52c): six different random numbers 0..51, each + 55
        {
            u16 dest[6], got[6];
            u32 i, j, k;
            for (i = 0; i < 6; i++)
                dest[i] = Read16();
            for (i = 0; i < 6; i++)
            {
                u32 r = ((u32)Random() * (52 - i)) >> 16;   // Black 0x020056ec: random below 52 - i
                for (k = 0; k < 52; k++)                     // the r-th number not drawn yet
                {
                    for (j = 0; j < i && got[j] != k; j++)
                        ;
                    if (j == i && r-- == 0)
                        break;
                }
                got[i] = k;
            }
            for (i = 0; i < 6; i++)
                BwVarSet(dest[i], got[i] + 55);
            break;
        }
        case 0x25D: BwVarSet(Read16(), sBwGameData28); break;   // (-> value) (Black 0x0215f2b8): gamedata+28 (see sBwGameData28)
        case 0x25E: sBwGameData28 = 0; break;                   // (Black 0x0215f2dc): gamedata+28 := 0

        // messages and actors
        case 0x243: // (msg, arg) (Black 0x021b1334): a message from the zone's own text, shown with font 4 of
        {           // Black's font archive (a/0/2/3, archive id 23 - the plaques of zones 245-248)
            // unverified: the window 0x02191a10 makes with `arg` and its wait 0x021b1241 (not read): ours is the
            // ordinary message box in our font, waiting like MsgSystem
            u16 msg = Read16();
            Read16();
            ShowMessage(Message(BW_ZONE_TEXT, msg));
            break;
        }
        case 0x247: // (actor, x, z, dir) (Black 0x021b229c): the actor stands on that cell, facing dir
        {           // unverified: the effect Black then adds to it (0x021c7684(map, actor, 40, 250)): not done
            u16 actor = BwFlex(Read16()), x = BwFlex(Read16()), z = BwFlex(Read16()), dir = BwFlex(Read16());
            SetActorPos(actor, x, z, dir, TRUE);
            break;
        }

        // sound: Black starts ambient sound 0x68A (Black 0x021b23e0 -> 0x021f3d74); ours has no ambient channels
        case 0x260: break;

        default:
            BW_TRACE("[bw] skip %x at %u", op, f->pc - 2);
            SkipParams(op);
            break;
        }
        if (sVm.wait != BW_WAIT_NONE)
            BW_TRACE("[bw] op %x waits %d", op, sVm.wait);
    }
    // RTReserveScript only stores the id; Black's field event check (0x0218A738) starts it once this
    // script has ended, as a script of the zone the player is in by then - Nuvema's exit scene walks
    // you onto Route 1 and reserves script 1: Route 1's, Juniper's catching lesson
    if (sVm.reserved && CurrentZoneMap())
        sVm.zone = CurrentZoneMap()->zone;
    if (sVm.reserved && sBwZones[sVm.zone].scripts)
    {
        u16 r = sVm.reserved;
        sVm.reserved = 0;
        sVm.sp = 0;
        BW_TRACE("[bw] reserved: zone %d script %d", sVm.zone, r);
        if (PushScript(r, sBwZones[sVm.zone].scripts, sBwZones[sVm.zone].text, FALSE))
            goto again;
    }
    EndScript();
    return FALSE;
}

static bool8 BwScript_Native(void)
{
    return Run() == FALSE;
}

// BW's intro ends by flying over Nuvema Town to the player's house (bw/demos.py's INTRO_DEMO):
// a new game in Unova plays it before the room's first scene (new_game.c sets this).
#define BW_INTRO_DEMO 100
EWRAM_DATA bool8 gBwIntroDemoPending = FALSE;

static void StartIntroDemo(void)
{
    u32 i;
    gBwIntroDemoPending = FALSE;
    for (i = 0; i < ARRAY_COUNT(sBwDemoFrames); i++)
    {
        if (sBwDemoFrames[i][0] == BW_INTRO_DEMO)
        {
            sVm.demoFrames = sBwDemoFrames[i][1];
            sVm.demoWaited = 0;
            Web3D_PlayDemo(BW_INTRO_DEMO);
            sVm.wait = BW_WAIT_DEMO;
            return;
        }
    }
}

static bool32 Start(struct ScriptContext *ctx, bool32 immediate)
{
    u16 zone = ScriptReadHalfword(ctx);
    u16 scrid = ScriptReadHalfword(ctx);
    memset(&sVm, 0, offsetof(typeof(sVm), temps));
    if (zone >= ARRAY_COUNT(sBwZones))
        return FALSE;
    sVm.zone = zone;
    sVm.immediate = immediate;
    BW_TRACE("[bw] start zone %d script %d%s", zone, scrid, immediate ? " (load)" : "");
    if (!immediate)
        SpawnCompanionsHere();
    if (!PushScript(scrid, sBwZones[zone].scripts, sBwZones[zone].text, FALSE))
        return FALSE;
    if (!immediate && gBwIntroDemoPending)
        StartIntroDemo();
    return TRUE;
}

// bwscript <zone>, <script id>: runs BW script `id` of BW zone `zone` (asm/macros/event.inc).
void Script_BwScript(struct ScriptContext *ctx)
{
    if (!Start(ctx, FALSE))
        return;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
}

// A script suspended while its map change loads the new map (BwMapChange): the new map's on-load
// scripts run with a VM of their own and the suspended one is put back afterwards (Black runs them
// in their own script work; its temporary variables 0x8000+ are the suspended script's too).
static EWRAM_DATA typeof(sVm) sBwSuspendedVm = {0};

// bwscript_init: the same, run to its end right away (a map's on-load scripts).
void Script_BwScriptInit(struct ScriptContext *ctx)
{
    u32 rounds = 0;
    bool32 suspended = sVm.depth != 0;
    if (suspended)
        memcpy(&sBwSuspendedVm, &sVm, sizeof(sVm));
    // Black's on-load scripts always finish in their frame. One that keeps going here (waiting on
    // something that can't change while no frame passes) would hang the game: report and stop it.
    if (Start(ctx, TRUE))
    {
        while (Run())
        {
            if (++rounds > 1000)
            {
#ifdef PLATFORM_WEB
                emscripten_log(1, "[bw] on-load script runaway: zone %d depth %d pc %u wait %d", sVm.zone, sVm.depth,
                    sVm.depth ? Top()->pc : 0, sVm.wait);
#endif
                sVm.depth = 0;
                EndScript();
                break;
            }
        }
    }
    if (suspended)
        memcpy(&sVm, &sBwSuspendedVm, sizeof(sVm));
}

#include "data/bw_start_flags.h"
#include "data/bw_season_music.h"   // sBwSeasonMusic: spring, summer, autumn, winter (bw/music.py)

// A Unova song with seasonal versions -> this month's (BW's seasons: Jan/May/Sep spring, and so on).
u16 BwSeasonMusic(u16 song)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBwSeasonMusic); i++)
    {
        if (sBwSeasonMusic[i][0] == song)
            return sBwSeasonMusic[i][(GetMonth() - MONTH_JAN) % 4];
    }
    return song;
}

// The first time the player is in Unova: hide the characters who only appear later in BW's story.
// Saves made before the start flags came from Black's new-game script (2026-11-26) got a guessed
// list: these 105 were set though Black leaves them clear, these 6 clear though it sets them.
static const u16 sOldStartFlagsOnly[] = {1, 505, 512, 513, 514, 522, 563, 564, 565, 569, 570, 571, 580, 623, 627, 628, 629, 630, 631, 632, 633, 634, 635, 638, 642, 643, 644, 645, 646, 649, 650, 651, 670, 671, 672, 673, 674, 689, 690, 698, 709, 710, 711, 712, 713, 714, 715, 716, 720, 721, 722, 723, 724, 725, 726, 727, 728, 732, 733, 749, 752, 753, 754, 755, 756, 761, 764, 765, 777, 778, 779, 781, 782, 783, 784, 785, 786, 787, 788, 789, 790, 791, 792, 793, 794, 795, 801, 802, 810, 818, 819, 821, 822, 823, 824, 825, 826, 827, 828, 830, 831, 832, 833, 834, 840};
static const u16 sNewStartFlagsOnly[] = {519, 529, 616, 618, 2430, 2436};

EWRAM_DATA bool8 gBwCameraTransition = FALSE;

void BwScript_OnEnterMap(void)
{
    u32 i;
    // walking over a map connection keeps the objects (a scene's characters stay with you, as in
    // Black's seamless field); a warp starts the map afresh
    if (!gBwCameraTransition)
    {
        memset(sDynActors, 0, sizeof(sDynActors));
        memset(sMoveOwner, 0, sizeof(sMoveOwner));
        sCompanionsSpawned = FALSE;
    }
    if (GetRegionForSectionId(gMapHeader.regionMapSectionId) != REGION_UNOVA)
        memset(sCompanions, 0, sizeof(sCompanions));   // ActorNew's actors belong to the map they were added on
    Web3D_EventCamera(0, 0, 0, 0, 0, 0, 0, 1);
    if (GetRegionForSectionId(gMapHeader.regionMapSectionId) != REGION_UNOVA)
        return;
    // saves from before the start flags came from Black's new-game script hid characters Black shows
    // (Cheren and Bianca at the lab - which stopped the story there - Juniper in her lab...): once,
    // if the story hasn't reached the lab yet, put the flags the way Black's new game has them
    if (FlagGet(FLAG_UNOVA_INITIALIZED) && !FlagGet(FLAG_UNOVA_START + BW_START_FLAGS_FIXED_FLAG))
    {
        FlagSet(FLAG_UNOVA_START + BW_START_FLAGS_FIXED_FLAG);
        if (BwVarGet(0x4080) == 0)    // before the lab: nothing yet has set these for the story
        {
            for (i = 0; i < ARRAY_COUNT(sOldStartFlagsOnly); i++)
                if (sOldStartFlagsOnly[i] != 512 && sOldStartFlagsOnly[i] != 514)
                    FlagClear(FLAG_UNOVA_START + sOldStartFlagsOnly[i]);
            for (i = 0; i < ARRAY_COUNT(sNewStartFlagsOnly); i++)
                FlagSet(FLAG_UNOVA_START + sNewStartFlagsOnly[i]);
            // Bianca at the lab (514): there from the start, home once you first leave your house
            // (0x407F), back at the lab after the scene in her house (0x4078)
            if (BwVarGet(0x4078) == 1 || BwVarGet(0x407F) < 1)
                FlagClear(FLAG_UNOVA_START + 514);
        }
    }
    if (FlagGet(FLAG_UNOVA_INITIALIZED))
        return;
    FlagSet(FLAG_UNOVA_START + BW_START_FLAGS_FIXED_FLAG);
    for (i = 0; i < ARRAY_COUNT(sBwStartFlags); i++)
        FlagSet(FLAG_UNOVA_START + sBwStartFlags[i]);
    for (i = 0; i < ARRAY_COUNT(sBwStartVars); i++)
        BwVarSet(sBwStartVars[i][0], sBwStartVars[i][1]);
    FlagSet(FLAG_UNOVA_INITIALIZED);
}
