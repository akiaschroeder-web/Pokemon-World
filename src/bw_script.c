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
// up in BW's range table (BW_TAB(GlobalRanges)): each range has its own script and text file.
//
// Story state: BW's flags are FLAG_UNOVA_START + n, its saved work variables 0x4000+n are
// VAR_UNOVA_START + n (both in SaveBlock1's Unova block); its temporary work variables
// (0x8000+) live here.

#include "global.h"
#include "bw_script.h"
#include "bw_rail.h"   // piece "Black's rail system"
#include "battle.h"
#include "battle_setup.h"
#include "battle_controllers.h"
#include "recorded_battle.h"
#include "unova2_save.h"
#include "load_save.h"
#include "daycare.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "event_object_movement.h"
#include "field_camera.h"
#include "field_effect.h"
#include "constants/field_effects.h"
#include "event_scripts.h"
#include "egg_hatch.h"
#include "field_message_box.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "field_weather.h"
#include "item.h"
#include "item_menu.h"
#include "main.h"
#include "m4a.h"
#include "menu.h"
#include "overworld.h"
#include "trig.h"
#include "palette.h"
#include "constants/party_menu.h"
#include "constants/script_menu.h"
#include "constants/rtc.h"
#include "strings.h"
#include "platform/web3d.h"
#include "platform/nds_music.h"
#include "pokeball.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "ribbons_unova.h"
#include "pokerus.h"
#include "pokedex.h"
#include "map_name_popup.h"
#include "list_menu.h"
#include "move_relearner.h"
#include "party_menu.h"
#include "malloc.h"
#include "fieldmap.h"
#include "field_move.h"
#include "roamer.h"
#include "follower_npc.h"
#include "money.h"
#include "pokemon_world.h"
#include "pw_calls.h"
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
#include "constants/battle_ai.h"
#include "constants/battle_frontier.h"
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
#include "data/b2_vm_tables.h"   // Black 2's (later Unova): the same tables as sB2* (bw/vmdata.py, game b2)
#include "data/b2_ops.h"         // Black 2's commands as Black's (bw/b2_opmap.py)

// Which game's scripts run: Black 2's on its maps (later Unova, Unova2_*), Black's everywhere else.
// Black 2's tables, flags (FLAG_UNOVA2_START) and variables (VAR_UNOVA2_START) are its own.
static u8 sGame;                 // 0: Black, 1: Black 2
static u16 sGameMap = 0xFFFF;    // the map sGame was worked out for

static void SyncGame(void)
{
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    u32 i;
    if (map == sGameMap)
        return;
    sGameMap = map;
    sGame = 0;
    for (i = 0; i < ARRAY_COUNT(sB2ZoneMaps); i++)
    {
        if (sB2ZoneMaps[i].map == map)
        {
            sGame = 1;
            break;
        }
    }
}

#define BW_B2 (SyncGame(), sGame)

// is the map we're on one of Black 2's? (src/bw_rail.c picks its tables by it)
bool32 BwScript_IsB2(void)
{
    return BW_B2;
}
#define BW_TAB(n) (BW_B2 ? sB2##n : sBw##n)
#define BW_COUNT(n) (BW_B2 ? ARRAY_COUNT(sB2##n) : ARRAY_COUNT(sBw##n))
// Our own helper flags (map replace, National Dex, roamers...) sit past each game's own: Black's
// end at 2764, Black 2's at 2793, so Black 2's helpers are moved up by 0x400.
#define BW_HELPER_FLAG(n) ((BW_B2 ? FLAG_UNOVA2_START + 0x400 : FLAG_UNOVA_START) + (n))
// the game's trainers (Black's from UNOVA_TRAINERS_START, Black 2's from UNOVA2_TRAINERS_START) and
// its trainer tables (data/unova_trainer_*.s, data/unova2_trainer_*.s)
#define BW_TR_START (BW_B2 ? UNOVA2_TRAINERS_START : UNOVA_TRAINERS_START)
#define BW_TR_COUNT (BW_B2 ? UNOVA2_TRAINERS_COUNT : UNOVA_TRAINERS_COUNT)
#define BW_G(n) (BW_B2 ? gB2##n : gBw##n)
#include "easy_chat.h"
#include "constants/pw_worlds.h"
#include "data/bw_easy_chat.h"   // gBwEasyChatWords: Black's easy chat words as ours (bw/easychat.py)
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
    BW_WAIT_CAMERA,      // event camera piece: EVCameraInit / Wait / Shake (Web3D_CameraBusy(cameraWhat))
    BW_WAIT_GATE_VIEW,   // event camera piece: the gates' binoculars (0x17E), cameraPhase 0..2
    BW_WAIT_MUSICAL_PARTY, // the Musical's party screen (0x16E)
#define BW_CMDS_ENUM
#include "bw_cmds_parts.inc"
#undef BW_CMDS_ENUM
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
    u16 cameraFrames;    // 0x17E: how many ticks its camera moves take
    u8 cameraWhat;       // BW_WAIT_CAMERA: WEB3D_CAM_* it waits for
    u8 cameraPhase;      // BW_WAIT_GATE_VIEW: 0 looking out, 1 until a key, 2 coming back
    u16 menuDest, menuDefault;
    u8 menuX, menuY, menuCount;
    bool8 menuCancel;
    u16 partyDest;
    u8 gift;                  // the Pokémon this script gave: party slot + 1, 0xFF in the PC (BW_GIFT_PC)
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
// Actors a Black 2 command made talkable (the grotto's Pokémon or item ball, 0x2E6): {actor + 1, script id}.
// Reset with the map, like sDynActors.
static u16 sActorTalk[4][2];
static u16 sActorTalkScript;

static void ActorTalkSet(u16 actor, u16 scrid)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sActorTalk); i++)
    {
        if (sActorTalk[i][0] == 0 || sActorTalk[i][0] == actor + 1)
        {
            sActorTalk[i][0] = actor + 1;
            sActorTalk[i][1] = scrid;
            return;
        }
    }
}

// event_object_movement.c: an actor a script added (ActorNew, NewActorGfx), kept when off screen
// one of the scripts is running (the player stands still for it): its people stay, however far off they
// walk (Black's field never drops its characters; ours made them vanish for the rest of the scene)
bool32 BwScript_InScene(void)
{
    return sVm.depth != 0 && ArePlayerFieldControlsLocked();
}

bool32 BwScript_IsDynActor(u8 localId)
{
    return localId >= BW_DYN_LOCALID_FIRST && localId < BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS
        && sDynActors[localId - BW_DYN_LOCALID_FIRST] != 0;
}

// event_object_movement.c: talking to one of them runs its script; NULL for any other object
extern const u8 PW_Unova_EventScript_ActorTalk[];
const u8 *BwScript_ActorTalkScript(u8 localId)
{
    u32 i, actor;
    if (localId < BW_DYN_LOCALID_FIRST || localId >= BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS)
        return NULL;
    actor = sDynActors[localId - BW_DYN_LOCALID_FIRST];
    for (i = 0; actor && i < ARRAY_COUNT(sActorTalk); i++)
    {
        if (sActorTalk[i][0] == actor)
        {
            sActorTalkScript = sActorTalk[i][1];
            return PW_Unova_EventScript_ActorTalk;
        }
    }
    return NULL;
}

#include "data/bw_obj_gfx.h"   // BW_TAB(ObjGfx): BW objCode -> our graphics id (bw/sprites.py)
#include "data/b2_obj_gfx.h"   // Black 2's

// --- variables and flags

static u16 *BwVarPtr(u16 id)
{
    if (BW_B2)
    {
        if (id >= 0x4000 && id < 0x4000 + UNOVA2_VARS_COUNT)
            return GetVarPointer(VAR_UNOVA2_START + (id - 0x4000));
    }
    else if (id >= 0x4000 && id < 0x4000 + UNOVA_VARS_COUNT)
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

// Black's "Strength is on" (its field's push test, 0x02189cb8, reads it): the expansion's own, so its
// Strength (the party menu's, FLDEFF_USE_STRENGTH) and Black's boulder script (global 10000) are one
#define BW_FLAG_STRENGTH 0x964

static u16 BwFlagId(u16 flag)
{
    flag = BwFlex(flag);
    if (BW_B2)   // Black 2's Strength flag not checked yet: all its flags are its own
        return (flag == 0 || flag >= UNOVA2_FLAGS_COUNT) ? 0 : FLAG_UNOVA2_START + flag;
    if (flag == BW_FLAG_STRENGTH)
        return FLAG_SYS_USE_STRENGTH;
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
    if (file >= BW_COUNT(ScriptFiles) || !BW_TAB(ScriptFiles)[file].data)
        return NULL;
    d = BW_TAB(ScriptFiles)[file].data;
    size = BW_TAB(ScriptFiles)[file].size;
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
        for (i = 0; i < BW_COUNT(GlobalRanges); i++)
        {
            if (scrid >= BW_TAB(GlobalRanges)[i].first && scrid <= BW_TAB(GlobalRanges)[i].last)
                break;
        }
        if (i == BW_COUNT(GlobalRanges))
            return FALSE;
        file = BW_TAB(GlobalRanges)[i].file;
        text = BW_TAB(GlobalRanges)[i].text;
        index = scrid - BW_TAB(GlobalRanges)[i].first;
        global = TRUE;
    }
    d = ScriptFileEntry(file, index, &pc);
    if (!d)
        return FALSE;
    sVm.frames[sVm.depth].code = d;
    sVm.frames[sVm.depth].size = BW_TAB(ScriptFiles)[file].size;
    sVm.frames[sVm.depth].pc = pc;
    sVm.frames[sVm.depth].text = text;
    sVm.frames[sVm.depth].global = global;
    sVm.depth++;
    return TRUE;
}

// Pokémon World: Black 2 commands our visitor skips - (script file, from, to): reaching `from`, the
// script goes on at `to`. Aspertia (zone 427, file 854): Mom's Running Shoes (script 4) and the
// Pokédex fanfare (script 7, after its flag) - the visitor has both already.
static const struct { u16 file; u16 from, to; } sB2Skips[] =
{
    {854, 0x0f2c, 0x0f6d},
    {854, 0x0676, 0x06ae},
};

// Pokémon World: N's dragon at the top of Dragonspiral Tower (zone 213, script file 426, script 3).
// Black 2 has the player battle it (a wild battle, Lv. 70) to catch it. Talking to it first asks
// (PW_Unova2_EventScript_NDragon): battle it, or let it stay N's. Staying, the script skips the battle
// as if it had ended with a catch (the dragon's flag 667 set, so it's gone for good) but with a result
// that's none of Black 2's (3): N comes in, his "recognized you" lines are skipped for our own (line 16's
// rewrite, b2_rewrites.py), and the dragon leaves when he does.
#define B2_N_DRAGON_FILE 426
enum { N_DRAGON_ASK, N_DRAGON_BATTLE, N_DRAGON_KEEP };
static u8 sNDragonChoice;
static void SetActorVisible(u16 actor, bool32 visible);
static void NoteSentOff(u8 localId, bool32 off);

void PW_NDragonBattle(struct ScriptContext *ctx) { sNDragonChoice = N_DRAGON_BATTLE; }
void PW_NDragonKeep(struct ScriptContext *ctx)   { sNDragonChoice = N_DRAGON_KEEP; }

static void B2NDragon(struct BwFrame *f)
{
    if (sNDragonChoice != N_DRAGON_KEEP || f->code != BW_TAB(ScriptFiles)[B2_N_DRAGON_FILE].data)
        return;
    switch (f->pc)
    {
    case 0x037a: case 0x0399: f->pc = 0x03bc; break;                       // the wild battle (Zekrom, Reshiram): to the catch's flag
    case 0x03de: BwVarSet(0x8010, 3); f->pc = 0x03e2; break;               // WildBattleGetResult: ours, "kept"
    case 0x05f8: SetActorVisible(0, FALSE); break;                         // N leaves: his dragon with him
    case 0x046f: SetActorVisible(0, FALSE); sNDragonChoice = N_DRAGON_ASK; break;   // the end
    }
}

static void B2Skip(struct BwFrame *f)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sB2Skips); i++)
        if (f->pc == sB2Skips[i].from && f->code == BW_TAB(ScriptFiles)[sB2Skips[i].file].data)
            f->pc = sB2Skips[i].to;
    B2NDragon(f);
}

// --- text

static const u8 *Message(u16 textFile, u16 msgId)
{
    u16 file = (textFile == BW_ZONE_TEXT) ? Top()->text : textFile;
    msgId = BwFlex(msgId);
    if (file >= BW_COUNT(TextFiles) || !BW_TAB(TextFiles)[file].strings || msgId >= *BW_TAB(TextFiles)[file].count)
        return NULL;
    {
        // Pokémon World: a visitor's first meetings in Black, later Unova's rewrites in Black 2 (src/pw_met.c)
        const u8 *visitorLine = BW_B2 ? PW_B2TextOverride(file, msgId) : PW_BwTextOverride(file, msgId);
        if (visitorLine)
            return visitorLine;
    }
    return BW_B2 ? BW_TAB(TextFiles)[file].strings[msgId]
                 : PW_BwTextVisitorTown(file, BW_TAB(TextFiles)[file].strings[msgId]);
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

// The script's own words (WordSet*), as Black keeps them: not gStringVar1-3 themselves, which a battle, an
// item or a window writes over between the WordSet and the line ("480" where the player's name belongs).
// A new script starts with the player's name in each: our visitors' scenes skip some WordSetPlayerName.
#define BW_WORDS 3
#define BW_WORD_SIZE 100
static u8 sBwWords[BW_WORDS][BW_WORD_SIZE];    // not EWRAM_DATA: they must survive battles

static u8 *Buffer(u8 index)
{
    return sBwWords[index < BW_WORDS ? index : BW_WORDS - 1];
}

static void BwWordsToStringVars(void)
{
    StringCopyN(gStringVar1, sBwWords[0], BW_WORD_SIZE);
    StringCopyN(gStringVar2, sBwWords[1], BW_WORD_SIZE);
    StringCopyN(gStringVar3, sBwWords[2], BW_WORD_SIZE);
}

// a script starts on our VM
static void BwVmClear(void)
{
    u32 i;
    memset(&sVm, 0, offsetof(typeof(sVm), temps));
    for (i = 0; i < BW_WORDS; i++)
        StringCopy(sBwWords[i], gSaveBlock2Ptr->playerName);
}

static void ShowMessage(const u8 *str)
{
    if (!str || sVm.immediate)
        return;
    BwWordsToStringVars();
    StringExpandPlaceholders(sBwExpanded, str);
    FitMessageToBox(gStringVar4, sBwExpanded);
    ShowFieldMessage(gStringVar4);
    sVm.messageOpen = TRUE;
    sVm.wait = BW_WAIT_MESSAGE;
}


// --- actors

// Black 2's companion, the one walking with you (Hugh around Aspertia): its actor id. Ours is the NPC
// follower (follower_npc.c), made by command 0x250.
#define B2_COMPANION_ACTOR 0xFE
extern const u8 PW_Unova2_EventScript_FollowerTalk[];
extern const u8 PW_Unova2_EventScript_PwtLeft[], PW_Unova2_EventScript_PwtRight[];   // the PWT's desks (bw_cmds_g.inc)
extern const u8 PW_Unova2_EventScript_JoinIntro[], PW_Unova2_EventScript_JoinLot[], PW_Unova2_EventScript_JoinOffice[];   // Join Avenue (bw_cmds_h.inc)
extern const u8 PW_Unova2_EventScript_StarDesk[], PW_Unova2_EventScript_StarTheater[];   // Pokéstar Studios (bw_cmds_i.inc)
extern const u8 PW_Unova2_EventScript_NDragon[];   // N's dragon at Dragonspiral Tower (unova_time_skip.inc)

static u8 BorrowActor(u16 actor);

static u8 LocalIdOf(u16 actor)
{
    u32 i, j;
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    actor = BwFlex(actor);
    if (actor == BW_PLAYER_ACTOR)
        return LOCALID_PLAYER;
    if (BW_B2 && actor == B2_COMPANION_ACTOR && PlayerHasFollowerNPC())
        return OBJ_EVENT_ID_NPC_FOLLOWER;
    for (i = 0; i < BW_DYN_ACTORS; i++)
        if (sDynActors[i] == actor + 1)
            return BW_DYN_LOCALID_FIRST + i;
    for (i = 0; i < BW_COUNT(MapActors); i++)
    {
        if (BW_TAB(MapActors)[i].map != map)
            continue;
        for (j = 0; j < BW_TAB(MapActors)[i].count; j++)
            if (BW_TAB(MapActors)[i].ids[j][0] == actor)
                return BW_TAB(MapActors)[i].ids[j][1];
    }
    return BorrowActor(actor);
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
static void PlayBwSE(u16 id, u16 fallback);
static u16 BwEngineSong(u16 id);

#include "data/bw_obj_poses.h"   // BW_TAB(PoseObjs): objects whose anim tables carry the poses (bw/sprites.py)
#include "data/b2_obj_poses.h"   // Black 2's

// Black's object code of one of our object events (our graphics id back through BW_TAB(ObjGfx)); 0xFFFF: none
static u16 BwObjCodeOf(const struct ObjectEvent *obj)
{
    u32 i;
    if (obj)
        for (i = 0; i < BW_COUNT(ObjGfx); i++)
            if (BW_TAB(ObjGfx)[i][1] == obj->graphicsId)
                return BW_TAB(ObjGfx)[i][0];
    return 0xFFFF;
}

static bool32 BwHasPoses(u16 objCode)
{
    u32 i;
    for (i = 0; i < BW_COUNT(PoseObjs); i++)
        if (BW_TAB(PoseObjs)[i] == objCode)
            return TRUE;
    return FALSE;
}

// MOVEMENT_ACTION_BW_HOOK: what a movement list does between its movements, in list order per object
#define BW_POSE_ANIM 20   // bw/sprites.py POSE_ANIM: anims 20-22 = special animations 10-12
enum { BW_HOOK_SE, BW_HOOK_POSE, BW_HOOK_STAND };
#define BW_HOOKS 48
static EWRAM_DATA struct { u8 localId, kind; u16 arg; } sBwHooks[BW_HOOKS] = {0};
static EWRAM_DATA u8 sBwHookCount = 0;

static void ClearHooks(u8 localId)
{
    u32 i, k = 0;
    for (i = 0; i < sBwHookCount; i++)
        if (sBwHooks[i].localId != localId)
            sBwHooks[k++] = sBwHooks[i];
    sBwHookCount = k;
}

// appends a hook step (it takes one frame, like any movement action)
static u32 AddHook(u8 *moves, u32 n, u8 localId, u8 kind, u16 arg)
{
    if (!localId || n >= 63 || sBwHookCount >= BW_HOOKS)
        return n;
    sBwHooks[sBwHookCount].localId = localId;
    sBwHooks[sBwHookCount].kind = kind;
    sBwHooks[sBwHookCount].arg = arg;
    sBwHookCount++;
    moves[n++] = MOVEMENT_ACTION_BW_HOOK;
    return n;
}

void BwScript_MovementHook(struct ObjectEvent *obj, struct Sprite *sprite)
{
    u32 i;
    for (i = 0; i < sBwHookCount; i++)
    {
        if (sBwHooks[i].localId != obj->localId)
            continue;
#ifdef PLATFORM_WEB
        if (gBwRefTrace)     // the harness: when each pose / sound starts
            emscripten_log(1, "[ref] hook %u obj %d kind %d arg %d", gMain.vblankCounter1, obj->localId,
                           sBwHooks[i].kind, sBwHooks[i].arg);
#endif
        switch (sBwHooks[i].kind)
        {
        case BW_HOOK_SE:
            PlayBwSE(sBwHooks[i].arg, 0);
            break;
        case BW_HOOK_POSE:    // Black's draw proc switches to the animation (0x0205082c) and plays it
            StartSpriteAnim(sprite, BW_POSE_ANIM + sBwHooks[i].arg);
            sprite->animPaused = FALSE;
            break;
        case BW_HOOK_STAND:   // the code set +42 back to 0: the standing frame for its facing
            StartSpriteAnim(sprite, GetFaceDirectionAnimNum(obj->facingDirection));
            sprite->animPaused = TRUE;
            break;
        }
        for (; i + 1 < sBwHookCount; i++)
            sBwHooks[i] = sBwHooks[i + 1];
        sBwHookCount--;
        return;
    }
}

// Movement kind 6 (codes 0x64, 0xAE, 0xB1-0xB3, 0xB5, 0xB6, 0xB8, 0xB9, 0xBB): how long the actor's
// special animation takes in Black for the actor's object (bw/movement.py SPECIAL_*)
static u32 BwSpecialAnimFrames(u16 code, u16 objCode)
{
    u32 i;
    u16 frames = 0;
    for (i = 0; i < ARRAY_COUNT(sBwSpecialAnims); i++)
    {
        if (sBwSpecialAnims[i][0] != code)
            continue;
        if (sBwSpecialAnims[i][1] == objCode)
            return sBwSpecialAnims[i][2];
        if (sBwSpecialAnims[i][1] == 0xFFFF)
            frames = sBwSpecialAnims[i][2];
    }
    return frames;
}

// One run of a kind-6 code: its pose (if the object's sheet has it), the sounds its steps play on
// their ticks (sBwMoveSEs: the object's own rows, else the 0xFFFF ones), Black's length, and back to
// standing for the codes that set +42 to 0 at the end. Hook steps count as one frame each.
static u32 AddSpecialCode(u8 *moves, u32 n, u8 localId, u16 code, const struct ObjectEvent *obj)
{
    u16 objCode = BwObjCodeOf(obj);
    u32 total = BwSpecialAnimFrames(code, objCode), t = 0, i;
    bool32 own = FALSE, pose = FALSE, back = FALSE;
    for (i = 0; i < ARRAY_COUNT(sBwSpecialPoses); i++)
        if (sBwSpecialPoses[i][0] == code && obj && !obj->isPlayer && BwHasPoses(objCode))
        {
            pose = TRUE;
            back = sBwSpecialPoses[i][2];
            n = AddHook(moves, n, localId, BW_HOOK_POSE, sBwSpecialPoses[i][1]);
            t++;
        }
    for (i = 0; i < ARRAY_COUNT(sBwMoveSEs); i++)
        if (sBwMoveSEs[i][0] == code && sBwMoveSEs[i][1] == objCode)
            own = TRUE;
    for (i = 0; i < ARRAY_COUNT(sBwMoveSEs); i++)
    {
        if (sBwMoveSEs[i][0] != code || sBwMoveSEs[i][1] != (own ? objCode : 0xFFFF))
            continue;
        if (sBwMoveSEs[i][2] > t)
        {
            n = AddDelay(moves, n, sBwMoveSEs[i][2] - t);
            t = sBwMoveSEs[i][2];
        }
        n = AddHook(moves, n, localId, BW_HOOK_SE, sBwMoveSEs[i][3]);
        t++;
    }
    if (pose && back && total > 0)
        total--;
    if (total > t)
        n = AddDelay(moves, n, total - t);
    if (pose && back)
        n = AddHook(moves, n, localId, BW_HOOK_STAND, 0);
    return n;
}

// A movement list (bw/movement.py's table): each code takes Black's time - where we have no action
// as slow or as long as Black's, ours is padded with a delay (kinds 4 and 5).
static void StartMovement(u16 actor, const u8 *list, u32 limit)
{
    u32 n = 0, i;
    u8 localId = LocalIdOf(actor);
    u8 *moves = localId ? MoveListFor(localId) : sMoveLists[BW_MOVE_SLOTS - 1];
    u8 facing = DIR_SOUTH;               // tracked through the list: 0x65 hops the way the actor faces then
    struct ObjectEvent *obj = ActorObject(actor);
    if (obj && BwRail_StartMoveList(obj, list, limit))   // on a rail: Black's rail code table (src/bw_rail.c)
        return;
    ClearHooks(localId);                 // a new list replaces the old one's steps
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
        case 6: // the actor's special animation (pose, sounds, Black's length for its object), count times
            for (i = 0; i < (count ? count : 1) && n < 63; i++)
                n = AddSpecialCode(moves, n, localId, code, obj);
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
    NoteSentOff(localId, !visible);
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
    for (i = 0; i < BW_COUNT(ZoneMaps); i++)
        if (BW_TAB(ZoneMaps)[i].map == map)
            return &BW_TAB(ZoneMaps)[i];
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

// Black's characters are all there from the moment their map loads; our field only makes the ones near the
// screen. A scene's person who is still out of view is made when the scene first turns to them (a walk, a
// line, a place to stand) - their walk over was skipped otherwise, and the scene went on without them.
// Not the ones who are away: their flag hides them, a visitor's later chapter does, or the scene took them off.
static EWRAM_DATA bool8 sBwObjectsPending;
#define BW_SENT_OFF_MAX 16
static EWRAM_DATA u8 sBwSentOff[BW_SENT_OFF_MAX] = {0};     // local ids ActorDelete took off in this scene
static EWRAM_DATA u8 sBwWalked[BW_SENT_OFF_MAX] = {0};      // local ids a scene walked (the map's own people)
static void KeepWalkedActors(void);

static void NoteWalked(u8 localId)
{
    u32 i;
    if (localId == LOCALID_PLAYER || (localId >= BW_DYN_LOCALID_FIRST && localId < BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS))
        return;
    for (i = 0; i < BW_SENT_OFF_MAX && sBwWalked[i] != localId; i++)
        if (sBwWalked[i] == 0)
        {
            sBwWalked[i] = localId;
            return;
        }
}

static void NoteSentOff(u8 localId, bool32 off)
{
    u32 i, slot = BW_SENT_OFF_MAX;
    for (i = 0; i < BW_SENT_OFF_MAX; i++)
    {
        if (sBwSentOff[i] == localId)
        {
            if (!off)
                sBwSentOff[i] = 0;
            return;
        }
        if (sBwSentOff[i] == 0 && slot == BW_SENT_OFF_MAX)
            slot = i;
    }
    if (off && slot < BW_SENT_OFF_MAX)
        sBwSentOff[slot] = localId;
}

static bool32 MakeActorOutOfView(u8 localId, u8 mapNum, u8 mapGroup)
{
    const struct ObjectEventTemplate *template;
    u32 i;

    if (sBwObjectsPending || sVm.depth == 0 || (localId >= BW_DYN_LOCALID_FIRST && localId < BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS))
        return FALSE;
    for (i = 0; i < BW_SENT_OFF_MAX; i++)
        if (sBwSentOff[i] == localId)
            return FALSE;
    template = GetObjectEventTemplateByLocalIdAndMap(localId, mapNum, mapGroup);
    if (template == NULL || (template->flagId && FlagGet(template->flagId)) || PW_VisitorHidesObject(template))
        return FALSE;
    return TrySpawnObjectEvent(localId, mapNum, mapGroup) < OBJECT_EVENTS_COUNT;
}

static struct ObjectEvent *ActorObject(u16 actor)
{
    u8 id, localId = LocalIdOf(actor), mapNum, mapGroup;
    if (localId == OBJ_EVENT_ID_NPC_FOLLOWER)
        return PlayerHasFollowerNPC() ? &gObjectEvents[GetFollowerNPCObjectId()] : NULL;
    if (!localId)
        return NULL;
    if (localId == LOCALID_PLAYER)
        return &gObjectEvents[gPlayerAvatar.objectEventId];
    ActorMap(localId, &mapNum, &mapGroup);
    if (TryGetObjectEventIdByLocalIdAndMap(localId, mapNum, mapGroup, &id)
     && (!MakeActorOutOfView(localId, mapNum, mapGroup) || TryGetObjectEventIdByLocalIdAndMap(localId, mapNum, mapGroup, &id)))
        return NULL;
    return &gObjectEvents[id];
}

// Testing (web console, Web_DebugBwCheckActors(1)): a line or a walk of somebody who isn't there to be seen
static EWRAM_DATA bool8 sCheckActors = FALSE;

void BwScript_DebugCheckActors(bool32 on)
{
    sCheckActors = on;
    if (on)
        gSaveBlock2Ptr->optionsTextSpeed = OPTIONS_TEXT_SPEED_INSTANT;
}

static void CheckActor(u16 op, u16 actor)
{
#ifdef PLATFORM_WEB
    const struct ObjectEvent *o, *pl = &gObjectEvents[gPlayerAvatar.objectEventId];
    const struct Sprite *s;
    if (!sCheckActors || actor == BW_PLAYER_ACTOR)
        return;
    o = ActorObject(actor);
    if (o == NULL)
    {
        printf("[actor] op %02X actor %u MISSING at map %u.%u\n", op, actor, gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum);
        return;
    }
    s = &gSprites[o->spriteId];
    printf("[actor] op %02X actor %u gfx %u %s at %d,%d player %d,%d sprite %d,%d\n", op, actor, o->graphicsId,
           o->spriteId >= MAX_SPRITES || !s->inUse ? "NOSPRITE" : (o->invisible || s->invisible) ? (o->offScreen ? "OFFSCREEN" : "INVISIBLE") : "ok",
           o->currentCoords.x - MAP_OFFSET, o->currentCoords.y - MAP_OFFSET, pl->currentCoords.x - MAP_OFFSET, pl->currentCoords.y - MAP_OFFSET,
           s->x + s->x2 + gSpriteCoordOffsetX, s->y + s->y2 + gSpriteCoordOffsetY);
#endif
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
    if (!BW_B2 && sVm.zone == 389)      // Nuvema's exit scene first walks the player to (788, 737), x = 786 + 2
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

// Turn an actor; one added while its map loads (a map's on-transition script) has no sprite yet - its
// sprite comes later, made facing the object's direction - so only its direction is set (turning the
// placeholder sprite would read past its one-animation table: harmless on the GBA, a crash on the web)
static void ActorTurn(struct ObjectEvent *o, u16 dir)
{
    if (o->spriteId < MAX_SPRITES && gSprites[o->spriteId].inUse)
        ObjectEventTurn(o, OurDir(dir));
    else
        SetObjectEventDirection(o, OurDir(dir));
}

// ActorNew: a character a cutscene brings in. BW_OBJ_PW_*: codes outside Black's for our own sprites
#define BW_OBJ_PW_PLAYER  0xFF00   // the player's own look (Emerald's player ids take the chosen design)
#define BW_OBJ_PW_HILBERT 0xFF01
#define BW_OBJ_PW_HILDA   0xFF04

static u16 BwPwObjGfx(u16 code)   // BW_OBJ_PW_*: our graphics id; 0xFFFF: none
{
    switch (code)
    {
    case BW_OBJ_PW_PLAYER:  return gSaveBlock2Ptr->playerGender == MALE ? OBJ_EVENT_GFX_BRENDAN_NORMAL : OBJ_EVENT_GFX_MAY_NORMAL;
    case BW_OBJ_PW_HILBERT: return OBJ_EVENT_GFX_PW_HILBERT_NPC;
    case BW_OBJ_PW_HILDA:   return OBJ_EVENT_GFX_PW_HILDA_NPC;
    }
    return 0xFFFF;
}
// A map's on-load scripts (bwscript_init / reload) run before our field makes the map's characters
// (overworld.c: the on-transition and on-resume scripts, then InitObjectEventsLocal / ReturnToField,
// which start the objects afresh). Black's run with its characters there: what they do to them - add
// one (ActorNew), stand one somewhere (ObjInit.SetNPCGPos, ActorSetGPos), hide the player - waits here
// and is done in order once the characters are made (BwScript_OnFieldReady)
enum { BW_PENDING_NEW, BW_PENDING_POS, BW_PENDING_HIDE_PLAYER };
#define BW_PENDING_MAX 24
static EWRAM_DATA bool8 sBwObjectsPending = FALSE;
static EWRAM_DATA u8 sBwPendingCount = 0;
static EWRAM_DATA struct { u8 kind; u8 flag; u16 a, x, z, dir, obj; } sBwPending[BW_PENDING_MAX] = {0};

static bool32 BwPend(u8 kind, u16 a, u16 x, u16 z, u16 dir, u16 obj, u8 flag)
{
    if (!sBwObjectsPending)
        return FALSE;
    if (sBwPendingCount < BW_PENDING_MAX)
    {
        sBwPending[sBwPendingCount].kind = kind;
        sBwPending[sBwPendingCount].flag = flag;
        sBwPending[sBwPendingCount].a = a;
        sBwPending[sBwPendingCount].x = x;
        sBwPending[sBwPendingCount].z = z;
        sBwPending[sBwPendingCount].dir = dir;
        sBwPending[sBwPendingCount].obj = obj;
        sBwPendingCount++;
    }
    return TRUE;
}

// overworld.c, before a warp's / a return to the field's map scripts: the characters come after them
void BwScript_ObjectsPending(void)
{
    sBwObjectsPending = TRUE;
    sBwPendingCount = 0;
}

// our graphics for one of Black's OBJ codes
static u32 BwObjCodeGfx(u16 objCode)
{
    u32 i, gfx = OBJ_EVENT_GFX_BOY_1;
    if (objCode & 0x8000)                   // NewActorGfx: our graphics id itself
        return objCode & 0x7FFF;
    for (i = 0; i < BW_COUNT(ObjGfx); i++)
        if (BW_TAB(ObjGfx)[i][0] == objCode)
            gfx = BW_TAB(ObjGfx)[i][1];
    if (BwPwObjGfx(objCode) != 0xFFFF)      // the Battle Subway's stand-in for the player, its Multi partner
        gfx = BwPwObjGfx(objCode);
    else if (objCode >= 0xA2 && objCode <= 0xB1 && BwScript_VarLook(objCode - 0xA2) != 0xFFFF)
        gfx = BwScript_VarLook(objCode - 0xA2);   // Black 0x0216e3d8: the look in work 0x4020 + n (the car's partner)
    return gfx;
}

static void NewActor(u16 x, u16 z, u16 dir, u16 actor, u16 objCode)
{
    u32 i, gfx = BwObjCodeGfx(objCode);
    s16 lx, ly;
    if (BwPend(BW_PENDING_NEW, actor, x, z, dir, objCode, 0))
        return;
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
            ActorTurn(o, dir);
    }
}

// an actor with our graphics id (a Pokémon's look: OBJ_EVENT_MON + species), not one of Black's OBJ codes
static void NewActorGfx(u16 x, u16 z, u16 dir, u16 actor, u16 gfx)
{
    NewActor(x, z, dir, actor, 0x8000 | gfx);
}

// A zone we split over several maps (Driftveil, Mistralton...): a scene on one of them naming one of
// the zone's people who stands on another is given a copy of them here, at the same zone position and
// looking the same (a dynamic actor: the scene can walk them, turn them, remove them). Not while a map
// loads, and not someone their flag hides.
static u8 BorrowActor(u16 actor)
{
    const struct BwZoneMap *cur = CurrentZoneMap();
    u32 i, j, k, n;
    if (!cur || sVm.immediate)
        return 0;
    for (i = 0; i < BW_COUNT(ZoneMaps); i++)
    {
        const struct BwZoneMap *zm = &BW_TAB(ZoneMaps)[i];
        const struct MapHeader *h;
        if (zm->zone != cur->zone || zm->map == cur->map)
            continue;
        for (j = 0; j < BW_COUNT(MapActors); j++)
        {
            if (BW_TAB(MapActors)[j].map != zm->map)
                continue;
            for (k = 0; k < BW_TAB(MapActors)[j].count; k++)
            {
                u8 localId;
                if (BW_TAB(MapActors)[j].ids[k][0] != actor)
                    continue;
                localId = BW_TAB(MapActors)[j].ids[k][1];
                h = Overworld_GetMapHeaderByGroupAndId(zm->map >> 8, zm->map & 0xFF);
                if (!h || !h->events)
                    return 0;
                for (n = 0; n < h->events->objectEventCount; n++)
                {
                    const struct ObjectEventTemplate *t = &h->events->objectEvents[n];
                    u32 d;
                    if (t->localId != localId)
                        continue;
                    if (t->flagId && FlagGet(t->flagId))
                        return 0;
                    for (d = 0; d < BW_DYN_ACTORS; d++)
                        if (sDynActors[d] == 0)
                            break;
                    if (d == BW_DYN_ACTORS)
                        return 0;
                    sDynActors[d] = actor + 1;
                    SpawnSpecialObjectEventParameterized(t->graphicsId, t->movementType, BW_DYN_LOCALID_FIRST + d,
                                                         t->x + zm->x - cur->x + MAP_OFFSET,
                                                         t->y + zm->y - cur->y + MAP_OFFSET, t->elevation);
                    BW_TRACE("[bw] actor %d borrowed from map %d.%d", actor, zm->map >> 8, zm->map & 0xFF);
                    return BW_DYN_LOCALID_FIRST + d;
                }
                return 0;
            }
        }
    }
    return 0;
}

// On loading a map Black edits the zone's list of people before it makes them (ObjInit.SetNPCGPos): the map's
// own entry moves too, so somebody still out of view is made there and not where they usually stand
static void MoveActorTemplate(u16 actor, s16 lx, s16 ly, u16 dir, bool32 turn)
{
    static const u8 sFace[] = {[DIR_SOUTH] = MOVEMENT_TYPE_FACE_DOWN, [DIR_NORTH] = MOVEMENT_TYPE_FACE_UP, [DIR_WEST] = MOVEMENT_TYPE_FACE_LEFT, [DIR_EAST] = MOVEMENT_TYPE_FACE_RIGHT};
    const struct ObjectEventTemplate *template;
    u8 localId = LocalIdOf(actor);

    if (!localId || localId == LOCALID_PLAYER || (localId >= BW_DYN_LOCALID_FIRST && localId < BW_DYN_LOCALID_FIRST + BW_DYN_ACTORS))
        return;
    template = GetObjectEventTemplateByLocalIdAndMap(localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    if (template == NULL)
        return;
    SetObjEventTemplateCoords(localId, lx, ly);
    if (turn && (template->movementType == MOVEMENT_TYPE_NONE || (template->movementType >= MOVEMENT_TYPE_FACE_UP && template->movementType <= MOVEMENT_TYPE_FACE_RIGHT)))
        SetObjEventTemplateMovementType(localId, sFace[OurDir(dir)]);
}

// a scene's end: whoever it walked somewhere stays there, also after going out of view
static void KeepWalkedActors(void)
{
    u32 i, j;
    for (i = 0; i < BW_SENT_OFF_MAX; i++)
    {
        for (j = 0; sBwWalked[i] != 0 && j < OBJECT_EVENTS_COUNT; j++)
        {
            struct ObjectEvent *o = &gObjectEvents[j];
            if (o->active && !o->isPlayer && o->localId == sBwWalked[i]
             && o->mapNum == gSaveBlock1Ptr->location.mapNum && o->mapGroup == gSaveBlock1Ptr->location.mapGroup)
                SetObjEventTemplateCoords(o->localId, o->currentCoords.x - MAP_OFFSET, o->currentCoords.y - MAP_OFFSET);
        }
        sBwWalked[i] = 0;
    }
}

static void SetActorPos(u16 actor, u16 x, u16 z, u16 dir, bool32 turn)
{
    struct ObjectEvent *o;
    s16 lx, ly;
    if (BwPend(BW_PENDING_POS, actor, x, z, dir, 0, turn))
    {
        ToLocal(x, z, &lx, &ly);
        MoveActorTemplate(actor, lx, ly, dir, turn);
        return;
    }
    o = ActorObject(actor);
    if (!o)
        return;
    ToLocal(x, z, &lx, &ly);
    if (LocalIdOf(actor) == LOCALID_PLAYER)
    {
        // the player (warp pads, a scene putting them somewhere): the field camera jumps along
        // with them, then the camera object starts over on their sprite (no glide back)
        s32 dx = lx + MAP_OFFSET - o->currentCoords.x, dy = ly + MAP_OFFSET - o->currentCoords.y;
        if (dx || dy)
        {
            MoveFieldCameraByPixels(dx * 16, dy * 16);
            MoveObjectEventToMapCoords(o, lx + MAP_OFFSET, ly + MAP_OFFSET);
            CameraObjectReset();
        }
        if (turn)
            ActorTurn(o, dir);
        return;
    }
    MoveObjectEventToMapCoords(o, lx + MAP_OFFSET, ly + MAP_OFFSET);
    if (turn)
        ActorTurn(o, dir);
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
    BwWordsToStringVars();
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
    for (i = 0; i < BW_COUNT(ZoneMaps); i++)
    {
        const struct BwZoneMap *m = &BW_TAB(ZoneMaps)[i];
        if (m->zone == zone && x >= m->x && x < m->x + m->w && z >= m->y && z < m->y + m->h)
        {
            SetWarpDestination(m->map >> 8, m->map & 0xFF, WARP_ID_NONE, x - m->x, z - m->y);
            return TRUE;
        }
    }
    for (i = 0; i < BW_COUNT(ZoneMaps); i++)
    {
        if (BW_TAB(ZoneMaps)[i].zone == zone)
        {
            SetWarpDestination(BW_TAB(ZoneMaps)[i].map >> 8, BW_TAB(ZoneMaps)[i].map & 0xFF, WARP_ID_NONE, x % 32, z % 32);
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

// MapChangeFake / WarpPad / Warp / Core's last param: the way the player faces on the new map (Black
// 0x021afd44 .. 0x021afefc hand it to the map-change event with the place). Ours: our warp faces the
// player south (overworld.c GetAdjustedInitialDirection), so the field callback turns it. 0xFFFF: none
static EWRAM_DATA u16 sBwWarpDir = 0xFFFF;

static void FieldCB_BwWarpExit(void)
{
    struct ScriptContext ctx;
    if (sBwWarpDir < 4)
        ObjectEventTurn(&gObjectEvents[gPlayerAvatar.objectEventId], OurDir(sBwWarpDir));
    sBwWarpDir = 0xFFFF;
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
    return bw < BW_COUNT(Items) ? BW_TAB(Items)[bw] : ITEM_NONE;
}

static u16 Species(u16 dex)
{
    dex = BwFlex(dex);
    return dex < BW_COUNT(Species) ? BW_TAB(Species)[dex] : SPECIES_NONE;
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


// Black 2's command -> Black's (same handler, same parameters). Black 2's own commands and its
// area commands (1000 on, per zone's command set) have no handler yet: their parameters are
// skipped and 0xFFFF returned.
static void SkipSizes(const u8 *p)
{
    while (*p)
    {
        u8 n = *p++;
        while (n--)
            Read8();
    }
}

// Black 2's companion (0x250): the object becomes our NPC follower, where it stood, with its look;
// talking to it runs Black 2's script `script` (0: none)
static void B2MakeCompanion(struct ObjectEvent *obj, u16 script)
{
    s16 x, y;
    u16 gfx;
    u8 dir;
    if (!obj || PlayerHasFollowerNPC())
        return;
    VarSet(VAR_PW_UNOVA2_FOLLOWER, script ? script : 0xFFFF);
    x = obj->currentCoords.x;
    y = obj->currentCoords.y;
    gfx = obj->graphicsId;
    dir = obj->facingDirection;
    RemoveObjectEvent(obj);
    CreateFollowerNPC(gfx, FNPC_ALL_LAND, PW_Unova2_EventScript_FollowerTalk);
    if (PlayerHasFollowerNPC())
    {
        struct ObjectEvent *f = &gObjectEvents[GetFollowerNPCObjectId()];
        MoveObjectEventToMapCoords(f, x - MAP_OFFSET, y - MAP_OFFSET);
        SetObjectEventDirection(f, dir);
    }
}

// callnative Script_B2Companion, localId, script: the same from one of our scripts (Hugh at Aspertia's gate)
void Script_B2Companion(struct ScriptContext *ctx)
{
    u8 localId = ScriptReadByte(ctx), id;
    u16 script = ScriptReadHalfword(ctx);
    if (!TryGetObjectEventIdByLocalIdAndMap(localId, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup, &id))
        B2MakeCompanion(&gObjectEvents[id], script);
}

// The game-clear event (CallGameClear): once the screen is black, the Hall of Fame (then the credits)
bool8 EnterHallOfFame(void);
static void Task_BwGameClear(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyTask(taskId);
        EnterHallOfFame();
    }
}

// The harness: the game-clear event as CallGameClear starts it (src/platform/web.c)
void BwScript_DebugGameClear(void)
{
    LockPlayerFieldControls();
    FadeScreen(FADE_TO_BLACK, 0);
    CreateTask(Task_BwGameClear, 80);
}

// Black 2's own commands we do handle (worked out from how its scripts use them): TRUE when done
// Black's hero, as Black 2 names them ("Two years ago, {hero}, a Trainer from Nuvema..."): the player when
// they cleared Black's League themselves; otherwise the other Unova hero - Hilbert, or Hilda when the
// player is Hilbert
static const u8 *B2HeroName(void)
{
    if (FlagGet(FLAG_PW_UNOVA_CLEAR))
        return gSaveBlock2Ptr->playerName;
    if (VarGet(VAR_PW_PLAYER_DESIGN) == PW_DESIGN_HILBERT)
        return COMPOUND_STRING("Hilda");
    return COMPOUND_STRING("Hilbert");
}

// A Pokémon a script gave (ScriptGiveMon's result): where it went, for the nickname screen (0x105)
#define BW_GIFT_PC 0xFF
static bool32 NoteGift(u32 result)
{
    if (result == MON_GIVEN_TO_PARTY)
        sVm.gift = gPlayerPartyCount;
    else if (result == MON_GIVEN_TO_PC)
        sVm.gift = BW_GIFT_PC;
    else
        return FALSE;
    return TRUE;
}

// walks an actor to zone tile (tx, tz): along x then z (order 0) or z then x, steps of Black's move
// code base + direction (0x04 slowest .. 0x14 fastest); for Black 2's 0x24F and 0x2BE
static void B2WalkTo(u16 actor, s32 tx, s32 tz, u32 base, u16 order)
{
    u8 list[3 * 4];
    u32 n = 0, pass;
    s32 cx, cz;
    struct ObjectEvent *obj = ActorObject(actor);
    if (!obj)
        return;
    cx = obj->currentCoords.x - MAP_OFFSET;
    cz = obj->currentCoords.y - MAP_OFFSET;
    {
        u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
        u32 i;
        for (i = 0; i < BW_COUNT(ZoneMaps); i++)
            if (BW_TAB(ZoneMaps)[i].map == map)
            {
                cx += BW_TAB(ZoneMaps)[i].x;
                cz += BW_TAB(ZoneMaps)[i].y;
                break;
            }
    }
    for (pass = 0; pass < 2; pass++)
    {
        bool32 alongX = (pass == 0) == (order == 0);
        s32 d = alongX ? tx - cx : tz - cz;
        u8 dir = alongX ? (d > 0 ? 3 : 2) : (d > 0 ? 1 : 0);   // BW: 0 up, 1 down, 2 left, 3 right
        if (d == 0)
            continue;
        if (d < 0)
            d = -d;
        list[n++] = base + dir;
        list[n++] = 0;
        list[n++] = d;
        list[n++] = d >> 8;
    }
    list[n++] = 0xFE;
    list[n++] = 0;
    list[n++] = 0;
    list[n++] = 0;
    StartMovement(actor, list, n);
}

// Black 2's badges (its numbers, as its Gyms' TrainerCardAddBadge give them: 0 Basic (Cheren), 1 Toxic, 2 Insect,
// 3 Bolt, 4 Quake, 5 Jet, 6 Legend (Drayden), 7 Wave (Marlon)) and the Black badge each is the same as (Black's
// 1 Basic, 2 Insect, 3 Bolt, 4 Quake, 5 Jet, 7 Legend; Toxic and Wave are new). An equivalent skips a Gym's
// requirement (the routes', the League's checks), but not in the Gym itself, whose leader (and Gym guide) are
// still there to battle and talk to as before: its zones, by badge (where TrainerCardAddBadge is, and Castelia's
// Gym guide's zone 29 for Burgh's)
static const s8 sB2BadgeEquiv[8] = {1, -1, 2, 3, 4, 5, 7, -1};
static const u16 sB2GymZones[8][2] = {{489}, {502}, {488, 29}, {63}, {97}, {108}, {121}, {473}};

static bool32 B2InGymOf(u32 b, u16 zone)
{
    return zone && (sB2GymZones[b][0] == zone || sB2GymZones[b][1] == zone);
}

static bool32 B2HasBadge(u32 b, bool32 inItsGym)
{
    if (FlagGet(FLAG_UNOVA2_BADGE01_GET + b))
        return TRUE;
    return !inItsGym && sB2BadgeEquiv[b] >= 0 && FlagGet(FLAG_UNOVA_BADGE01_GET + sB2BadgeEquiv[b]);
}

static void CloseForCall(void)
{
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
}

static bool32 B2GimmickOp(u16 op);    // the gyms' gimmicks (bw_cmds_b.inc)
static bool32 B2SideOp(u16 op);       // the grottoes... (bw_cmds_f.inc)
// a Black 2 command of ours has started a map change or a battle: the script stops for now (as Black's
// commands' `return TRUE` in Run)
static bool8 sB2Yield;

static bool32 B2OwnOp(u16 op)
{
    if (B2GimmickOp(op) || B2SideOp(op))
        return TRUE;
    switch (op)
    {
    case 0x155: // CallXTransceiver(call, ?): Black 2's own calls (its lines: a/0/0/2 file 384 + call; src/pw_xtrans.c)
    {
        u32 count;
        u16 call = BwFlex(Read16());
        const u8 *const *lines = PW_B2CallLines(call, &count);
        (void)Read16();
        if (sVm.immediate)
            return TRUE;
        CloseForCall();
        if (PW_StartUnovaCall(TRUE, call, lines, count))
            sVm.wait = BW_WAIT_CALL;
        return TRUE;
    }
    case 0x2B5: // (record, buffer) (Black 2 0x0216aa1c): a name from Black 2's Memory Link record (save
                // 0x020074d8 -> 0x02010be4) into a word buffer: 0 Black's hero (Bianca on Route 1, Cheren
                // on Route 5, N in Chargestone Cave, Drayden), 1 the Musical's superstar (also Black's
                // hero), 2 Nuvema. Ours: Black's hero for all of them (B2HeroName).
    {
        u16 record = BwFlex(Read16()), buf = BwFlex(Read16());
        (void)record;
        StringCopy(Buffer(buf), B2HeroName());
        return TRUE;
    }
    case 0x29A: // (buffer, party slot): that Pokémon's Nature into a word buffer (Aspertia's Nature reader:
    {           // "Its Nature is {buffer}!")
        u16 b = BwFlex(Read16()), slot = BwFlex(Read16());
        if (slot < gPlayerPartyCount)
            StringCopy(Buffer(b), gNaturesInfo[GetNature(&gPlayerParty[slot])].name);
        return TRUE;
    }
    case 0x2AF: // (-> var) (0x0216a85c): the difficulty (save 0x020104a4 -> 0x02010528); Gym Leaders battle
                // their Challenge Mode team when it's 2. Ours has no difficulty modes: 0, the usual team.
        BwVarSet(Read16(), 0);
        return TRUE;
    case 0x230: // (msg, arg): the Abyssal Ruins' inscriptions, as Black's 0x243: a message from the zone's own text
    {
        u16 msg = BwFlex(Read16());
        BwFlex(Read16());
        ShowMessage(Message(BW_ZONE_TEXT, msg));
        sB2Yield = sVm.wait != BW_WAIT_NONE;
        return TRUE;
    }
    // Read and skipped on purpose (Black 2's own systems, nothing in its story reads them back):
    //   0x262 (index, value), 0x263 (index), 0x264, 0x266, 0x2D3: a progress record (save 0x0200ff40);
    //     only a global script reads it (0x2D3)
    //   0x275 (byte, mission, ?): a Funfest Mission added to the Entralink (0x02024868)
    //   0x29F (id): a Medal Rally entry, set once (save 0x0200fb40: 0x0200f978 / 0x0200f9ac)
    case 0x290: // (byte buffer): the rival's name into a word buffer; every one of Hugh's lines comes
                // just after it ("{buffer}: ..."). Black 2's rival is always Hugh here.
        StringCopy(Buffer(Read8()), COMPOUND_STRING("Hugh"));
        return TRUE;
    case 0x250: // (actor, ?, ?, ?, script) (Black 2 0x0216a53c): the actor becomes the companion walking
    {           // with you (its id becomes 0xFE: 0x02167d4c), talking to it runs the script (0: its own).
                // Ours: the NPC follower with the actor's look, where the actor stood; the actor goes.
                // unverified: the three middle values (bytes passed to 0x0216a288; a movement setting?)
        u16 actor = BwFlex(Read16()), script;
        struct ObjectEvent *obj;
        BwFlex(Read16());
        BwFlex(Read16());
        BwFlex(Read16());
        script = BwFlex(Read16());
        obj = ActorObject(actor);
        B2MakeCompanion(obj, script);
        return TRUE;
    }
    case 0x253: // (byte) (Black 2 0x0216a670): pause (1) or resume (0) the companion's following
                // (0x021675f4 / 0x021675e8 on actor 0xFE) while a scene moves it. Ours follows only
                // as the player walks, so a scene's movements already have it to themselves.
        Read8();
        return TRUE;
    case 0x24F: // (actor, x, z, flags, speed, order) (Black 2 0x021a9edc): the actor walks to tile (x, z)
    {           // (BW matrix tiles, as PlayerGetGPos gives them): along x then z (order 0) or z then x
                // (0x021a9e70 -> 0x021a9d90 twice), steps of Black's move code for the speed
                // (0x021a9938: 8 -> 0x0C, 4 -> 0x10, 2 -> 0x14, 32 -> 0x04, others 0x08) plus the
                // direction; ActorCmdWait (0x65) waits for it as for ActorCmdExec's lists.
                // unverified: flags (bits 1, 2, 4: 0x021a9a18's collision checks, which can cut the
                // walk short) - the walk here doesn't stop for what's in the way
        u16 actor = BwFlex(Read16());
        s32 tx = BwFlex(Read16()), tz = BwFlex(Read16());
        u16 speed, order;
        BwFlex(Read16());
        speed = BwFlex(Read16());
        order = BwFlex(Read16());
        B2WalkTo(actor, tx, tz, speed == 8 ? 0x0C : speed == 4 ? 0x10 : speed == 2 ? 0x14 : speed == 32 ? 0x04 : 0x08, order);
        return TRUE;
    }
    case 0x2BE: // (actor, x, y, z, frames): the actor goes to (x, z) over that many frames, the script
    {           // carrying on (Dreamyard, Celestial Tower, Nacrene...). Ours: a walk at the pace nearest
                // the frames per tile (Black's move codes: 32 frames a tile 0x04 .. 2 frames 0x14)
                // unverified: whether Black 2 walks it or glides it (no walking animation)
        u16 actor = BwFlex(Read16());
        s32 tx = BwFlex(Read16()), tz, tiles, fpt;
        struct ObjectEvent *obj;
        BwFlex(Read16());
        tz = BwFlex(Read16());
        fpt = BwFlex(Read16());
        obj = ActorObject(actor);
        if (!obj)
            return TRUE;
        {
            const struct BwZoneMap *m = CurrentZoneMap();
            s32 cx = obj->currentCoords.x - MAP_OFFSET + (m ? m->x : 0), cz = obj->currentCoords.y - MAP_OFFSET + (m ? m->y : 0);
            tiles = (tx > cx ? tx - cx : cx - tx) + (tz > cz ? tz - cz : cz - tz);
        }
        if (tiles)
            fpt /= tiles;
        B2WalkTo(actor, tx, tz, fpt >= 24 ? 0x04 : fpt >= 12 ? 0x08 : fpt >= 6 ? 0x0C : fpt >= 3 ? 0x10 : 0x14, 0);
        return TRUE;
    }
    case 0x2EA: // (-> given, species, level, nature, ?, ?) (Black 2 0x02156a30): a set Pokémon - N's Zorua
    {           // in Driftveil. Black 2 fills an 8-byte setting (+2 species, +4 level, +5 the 4th value,
                // +6/+7 the last two) for 0x021a0f70 and writes the owner from message 0x3BD (N's).
                // Ours: species, level and the 4th value as the nature (unverified: that it is the
                // nature; the last two, 0 in its one use, and N as owner not kept); a full party: the PC
        struct PokemonTemplate t = {0};
        u32 i;
        u16 dest = Read16();
        t.species = Species(BwFlex(Read16()));
        t.level = BwFlex(Read16());
        t.nature = BwFlex(Read16());
        BwFlex(Read16());
        BwFlex(Read16());
        if (t.nature >= NUM_NATURES)
            t.nature = NATURE_RANDOM;
        t.gender = MON_GENDER_RANDOM;
        for (i = 0; i < NUM_STATS; i++)
            t.ivs[i] = USE_RANDOM_IVS;
        for (i = 0; i < MAX_MON_MOVES; i++)
            t.moves[i] = MOVE_DEFAULT;
        t.origin = GIFTMON_ORIGIN;
        BwVarSet(dest, t.species && NoteGift(ScriptGiveMonParameterized(B_SIDE_PLAYER, PARTY_SIZE, &t)));
        if (gPlayerPartyCount)
            FlagSet(FLAG_SYS_POKEMON_GET);
        return TRUE;
    }
    case 0x107: // (?, -> chose one, -> slot, ?): Black's CallPokeSelect with a value before ("Please show
    {           // me a Pokémon that's ... type!"); the first and last read and kept out (unverified)
        BwFlex(Read16());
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
    }
    }
    return FALSE;
}

static u16 B2Op(u16 op)
{
    if (op < ARRAY_COUNT(sB2OpMap))
    {
        u16 m = sB2OpMap[op];
        if (!(m & 0x8000))
            return m;
        if (B2OwnOp(op))
            return 0xFFFF;
        BW_TRACE("[b2] skip own %x at %u", op, Top()->pc - 2);
        SkipSizes(sB2ParamSizes[op]);
        return 0xFFFF;
    }
    if (op == 0x3E9 && sVm.zone == 245)   // (-> n): the steps taken in the Abyssal Ruins, as Black's 0xE9
    {
        BwVarSet(Read16(), gPokemonStoragePtr->unova.ruinsSteps);
        return 0xFFFF;
    }
    if (op >= 1000 && op - 1000 < ARRAY_COUNT(sB2AreaParamSizes[0]) && sVm.zone < ARRAY_COUNT(sB2ZoneCmdSet))
    {
        BW_TRACE("[b2] skip area %u at %u", op, Top()->pc - 2);
        SkipSizes(sB2AreaParamSizes[sB2ZoneCmdSet[sVm.zone]][op - 1000]);
    }
    else
    {
        BW_TRACE("[b2] unknown op %x at %u", op, Top()->pc - 2);
    }
    return 0xFFFF;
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
        if (FlagGet(BW_HELPER_FLAG(BW_MAP_REPLACE_FLAG) + i))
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
#define BW_POKEDEX_FLAG       2402   // set just before "obtained the Pokédex!" in both games (zones 396 / 427)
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

extern const u8 *const gBwTrainerDefeatTexts[];
extern const u8 *const gB2TrainerDefeatTexts[];   // data/unova_trainer_text.s (bw/trainers.py)
extern const u32 gBwTrainerDefeatTextCount;
extern const u32 gB2TrainerDefeatTextCount;
static const u8 sBwDefeatFallback[] = _("…$");

static u8 *DefeatText(u16 tr)
{
    if (tr < BW_G(TrainerDefeatTextCount) && BW_G(TrainerDefeatTexts)[tr])
        return (u8 *)BW_G(TrainerDefeatTexts)[tr];
    return (u8 *)sBwDefeatFallback;
}

// BW's Poké Mart: the counter's list grows with your badges (BW's "primary" lists), the other
// clerks have fixed lists. BW_TAB(Shops) / BW_TAB(ShopOffsets) come from overlay 21 (bw/vmdata.py).
static u16 sBwShopItems[40];
static u16 sBwShopPrices[40];

static bool32 OpenShopMenu(u32 n, bool32 priced, bool32 bp);

// Black City's resident in slot i (0-9): its type (a/1/5/4 file), or 0xFF for none. Black keeps 10
// records of 24 bytes (byte 0 low nibble: in use, byte 9: type) filled by Entralink visitors moving in;
// ours has no Entralink, so no residents
static u32 BwCityResident(u32 i)
{
    (void)i;
    return 0xFF;
}

static bool32 OpenShop(u16 shop)
{
    u32 i, n, start;
    // field-data piece: Black's shop app 0x021b325c / 0x021b38e0 (ids from global script 10110's 0x8000).
    // BW_TAB(Shops) is in Black's table order (0x021de1a8): lists 0-5 the Poke Mart counter's, n + 6 shop n.
    if (shop == 255)
    {
        // 0x021d946c: badge count (0x0200c258, the badge bits counted) -> list 0..5
        static const u8 sByBadges[] = {0, 1, 1, 2, 2, 3, 3, 4, 5};
        shop = sByBadges[min(PW_CountBadges(REGION_UNOVA), 8)];
    }
    else if (shop < BW_COUNT(ShopOffsets) - 1 - 6)
    {
        shop += 6;
    }
    else if (shop == 253 || shop == 254)
    {
        // the Battle Subway's BP exchange (0x021de164 lists): priced in the Battle Frontier's BP
        shop -= 253;
        start = BW_TAB(BpShopOffsets)[shop];
        n = min(BW_TAB(BpShopOffsets)[shop + 1] - start, ARRAY_COUNT(sBwShopItems) - 1);
        for (i = 0; i < n; i++)
        {
            sBwShopItems[i] = BW_TAB(BpShops)[start + i];
            sBwShopPrices[i] = BW_TAB(BpPrices)[start + i];
        }
        // Pokémon World: Emboarite too (it's otherwise only Tepig's starter gift)
        if (n < ARRAY_COUNT(sBwShopItems) - 1)
        {
            sBwShopItems[n] = ITEM_EMBOARITE;
            sBwShopPrices[n++] = 64;
        }
        // and Booster Energy, once the past Paradox Pokémon are in Giant Chasm
        if (n < ARRAY_COUNT(sBwShopItems) - 1 && FlagGet(FLAG_PW_PALDEA_PARADOX))
        {
            sBwShopItems[n] = ITEM_BOOSTER_ENERGY;
            sBwShopPrices[n++] = 32;
        }
        sBwShopItems[n] = ITEM_NONE;
        return OpenShopMenu(n, TRUE, TRUE);
    }
    else if (shop >= 247 && shop <= 251)
    {
        // Black City's market (overlay 20 0x02186670): stall k (shop 247 + k) sells what residents 2k and
        // 2k + 1 brought, each one item at its own price (a/1/5/4 file = the resident's type: u16 +40
        // item, +42 price; BW_TAB(ResidentGoods), bw/vmdata.py). Black's residents are Entralink visitors who
        // moved in (overlay 20 0x0218739c -> 0x02161f90); ours has no Entralink yet, so BwCityResident
        // finds none and the stall has nothing (Black: an empty stall).
        shop -= 247;
        n = 0;
        for (i = shop * 2; i < shop * 2 + 2; i++)
        {
            u32 type = BwCityResident(i);
            if (type < BW_COUNT(ResidentGoods) && BW_TAB(ResidentGoods)[type][0] != ITEM_NONE)
            {
                sBwShopItems[n] = BW_TAB(ResidentGoods)[type][0];
                sBwShopPrices[n++] = BW_TAB(ResidentGoods)[type][1];
            }
        }
        sBwShopItems[n] = ITEM_NONE;
        return OpenShopMenu(n, TRUE, FALSE);
    }
    else
    {
        return FALSE;
    }
    start = BW_TAB(ShopOffsets)[shop];
    n = min(BW_TAB(ShopOffsets)[shop + 1] - start, ARRAY_COUNT(sBwShopItems) - 1);
    for (i = 0; i < n; i++)
        sBwShopItems[i] = BW_TAB(Shops)[start + i];
    if (shop >= 2 && shop < 6)   // Pokémon World: from 3 Badges the counter has the region stones and the like too
    {
        static const u16 sRegionGoods[] = {ITEM_HISUI_STONE, ITEM_ALOLA_STONE, ITEM_GALAR_STONE, ITEM_PEAT_BLOCK, ITEM_BLACK_AUGURITE};
        for (i = 0; i < ARRAY_COUNT(sRegionGoods) && n < ARRAY_COUNT(sBwShopItems) - 1; i++)
            sBwShopItems[n++] = sRegionGoods[i];
    }
    sBwShopItems[n] = ITEM_NONE;
    return OpenShopMenu(n, FALSE, FALSE);
}

static bool32 OpenShopMenu(u32 n, bool32 priced, bool32 bp)
{
    if (n == 0)
        return FALSE;
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
    // only the buy screen: Black's clerk script (global 10110) has already shown its own
    // Buy / Sell / No thanks menu
    if (priced)
        CreatePricedMartBuyMenu(sBwShopItems, sBwShopPrices, bp, ScriptContext_Enable);
    else
        CreatePokemartBuyMenu(sBwShopItems, ScriptContext_Enable);
    ScriptContext_Stop();               // the buy screen re-enables the script when it closes
    return TRUE;
}

#include "data/bw_songs.h"
#include "data/b2_songs.h"   // sB2Songs: Black 2's sound id -> MUS_B2_* or Black's MUS_BW_*
#include "data/bw_item_pockets.h"   // sBwItemPocket: BW item -> its pocket (bw/items.py)
#include "data/b2_demos.h"   // sB2DemoFrames: Black 2's
#include "data/bw_demos.h"   // sBwDemoFrames: cutscene id -> its length (bw/demos.py)   // sBwSongs: BW sound id -> MUS_BW_* (import_bw.py)

static u16 BwSong(u16 id)
{
    u32 i;
    for (i = 0; i < BW_COUNT(Songs); i++)
    {
        if (BW_TAB(Songs)[i][0] == id)
            return BW_TAB(Songs)[i][1];
    }
    return 0;
}

// A battle BW's own script starts (rivals, gym leaders, Team Plasma): BW trainer ids are
// BW_TR_START + n. Like our trainerbattle with "continue script": the field comes back
// to this script afterwards. canLose: a story battle BW lets you lose (you're healed and it goes on).
static bool32 StartTrainerBattle(u16 tr1, u16 tr2, bool32 canLose)
{
    if (!tr1 || tr1 >= BW_TR_COUNT)
        return FALSE;
    // Black's CallTrainerBattle (0x021aeabd) passes a double trainer as its own second trainer (the
    // sight script's pair does too): ours is one trainer with a double battle
    if (tr2 >= BW_TR_COUNT || tr2 == tr1)
        tr2 = 0;
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = BW_TR_START + tr1;
    TRAINER_BATTLE_PARAM.defeatTextA = DefeatText(tr1);
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    if (tr2)
    {
        TRAINER_BATTLE_PARAM.opponentB = BW_TR_START + tr2;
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

// ==== Black's data tables and zone event lists (the converter-data piece: 0x1BF, 0x1EA-0x1EC,
// 0x1F3-0x1F8, 0x20C, 0x20E, 0x20F, 0x249, 0x24A). Data: src/data/bw_zone_events.h (import_bw.py),
// bw_data_tables.h and bw_trades.h (bw/tables.py), data/scripts/unova_bw_table_trainers.inc.
#include "data/bw_zone_events.h"
#include "data/b2_zone_events.h"   // Black 2's
#include "data/bw_data_tables.h"
#include "data/bw_trades.h"

struct BwTableTrainerScript { u16 trainer, pad; const u8 *script; };
extern const struct BwTableTrainerScript gBwTableTrainerScripts[];   // our trainerbattle script per table trainer
extern const u32 gBwTableTrainerScriptCount;

static u16 BwCurrentMap(void)
{
    return ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
}

// entry `index` of this zone's NPC list (Black's file order): its uid | BW_NPC_ON_RAIL, 0xFFFF past
// the end (Black's 0x02162748 / 0x02162774 / 0x02162788 check index < the list's count)
static u16 BwNpcAt(u16 index)
{
    u32 i;
    for (i = 0; i < BW_COUNT(ZoneNpcs); i++)
        if (BW_TAB(ZoneNpcs)[i].zone == sVm.zone)
            return index < BW_TAB(ZoneNpcs)[i].count ? BW_TAB(ZoneNpcs)[i].uid[index] : 0xFFFF;
    return 0xFFFF;
}

// Black edits the zone's NPC records (fieldsys+0x158) before the NPCs are made; ours are this map's
// object templates (gSaveBlock1Ptr->objectEventTemplates: what spawning and talking read)
static struct ObjectEventTemplate *BwNpcTemplate(u16 index)
{
    u16 uid = BwNpcAt(index);
    u8 localId;
    u32 i;
    if (uid == 0xFFFF)
        return NULL;
    localId = LocalIdOf(uid & ~BW_NPC_ON_RAIL);
    if (!localId || localId == LOCALID_PLAYER)
        return NULL;
    for (i = 0; i < gMapHeader.events->objectEventCount && i < OBJECT_EVENT_TEMPLATES_COUNT; i++)
        if (gSaveBlock1Ptr->objectEventTemplates[i].localId == localId)
            return &gSaveBlock1Ptr->objectEventTemplates[i];
    return NULL;
}

// Black 0x02162788: NPC `index`'s script id. Black's commands only give trainer scripts this way
// (3000 + id, or 5000 + id for a pair's second NPC: the same battle, 0x0215a460); ours are the
// trainerbattle scripts the converter made for the trainer table's trainers.
// NPCs given a pair's second trainer script (5000 + id) at run time (0x1F3): (zone, NPC id), so
// talking to them / their sight runs 5000 + id as Black's does (bw_cmds_a.inc BwTrainerScriptOfObject)
static EWRAM_DATA u16 sBwSecondNpcsSet[8][2] = {0};
static EWRAM_DATA u8 sBwSecondNpcsSetNext = 0;

static void BwSetNpcScript(u16 index, u16 script)
{
    struct ObjectEventTemplate *t = BwNpcTemplate(index);
    u16 tr;
    u32 i;
    if (!t || script < 3000 || script >= 7000)
        return;
    tr = script < 5000 ? script - 3000 : script - 5000;
    if (CurrentZoneMap())
    {
        u16 zone = CurrentZoneMap()->zone;
        for (i = 0; i < ARRAY_COUNT(sBwSecondNpcsSet); i++)
            if (sBwSecondNpcsSet[i][0] == zone + 1 && sBwSecondNpcsSet[i][1] == index)
                sBwSecondNpcsSet[i][0] = 0;   // its old entry: replaced below if it's a second NPC again
        if (script >= 5000)
        {
            sBwSecondNpcsSet[sBwSecondNpcsSetNext][0] = zone + 1;   // 0 = empty
            sBwSecondNpcsSet[sBwSecondNpcsSetNext][1] = index;
            sBwSecondNpcsSetNext = (sBwSecondNpcsSetNext + 1) % ARRAY_COUNT(sBwSecondNpcsSet);
        }
    }
    for (i = 0; i < gBwTableTrainerScriptCount; i++)
    {
        if (gBwTableTrainerScripts[i].trainer == tr)
        {
            t->script = gBwTableTrainerScripts[i].script;
            return;
        }
    }
}

// Black 0x0216e3d8: an actor with object code 0xA2 + n looks like the code in work 0x4020 + n (with no
// script system: 10). Ours: the converter gives those NPCs OBJ_EVENT_GFX_VAR_n. A code with no look of
// ours (0: a blank registry entry, Black draws nothing) is the blank look.
u16 BwScript_VarLook(u8 n)
{
    u32 i;
    u16 code;
    if (BwScript_CurrentZone() == 0xFFFF)
        return 0xFFFF;
    code = BwVarGet(0x4020 + n);
    if (BwPwObjGfx(code) != 0xFFFF)   // the Battle Subway's stand-in for the player (sub 0x0C), Multi partner (0x1F)
        return BwPwObjGfx(code);
    for (i = 0; i < BW_COUNT(ObjGfx); i++)
        if (BW_TAB(ObjGfx)[i][0] == code)
            return BW_TAB(ObjGfx)[i][1];
    return OBJ_EVENT_GFX_UNOVA_NONE;
}

// Black 0x02162774: NPC `index`'s object code (its look when it's made)
static void BwSetNpcGfx(u16 index, u16 objCode)
{
    struct ObjectEventTemplate *t = BwNpcTemplate(index);
    u32 i;
    if (!t)
        return;
    for (i = 0; i < BW_COUNT(ObjGfx); i++)
    {
        if (BW_TAB(ObjGfx)[i][0] == objCode)
        {
            t->graphicsId = BW_TAB(ObjGfx)[i][1];
            return;
        }
    }
}

// Black 0x0215F608: the first trainer table row with keys (a, c), else row 0
static u32 BwTrainerRow(u16 a, u16 c)
{
    u32 i;
    for (i = 0; i < BW_TRAINER_TABLE_COUNT; i++)
        if (sBwTrainerTable[i][0] == a && sBwTrainerTable[i][1] == c)
            return i;
    return 0;
}

// Moved warps and BGs (0x1EB 0x02162708, 0x1EA 0x02162a74): Black edits the loaded map's warp / BG
// records. Ours are const map data, so gMapHeader.events points at a RAM copy that has the moves;
// a map header load (a new map, or the field coming back after a battle) puts the const ones back,
// so the moves are kept here (not in EWRAM) per map and applied again on every load of that map,
// until a warp to another map (Black reloads the zone's records then).
#define BW_MOVED_EVENTS 16
#define BW_EVENT_COPY_MAX 96
static struct { u16 map; bool8 bg; u8 index; s16 x, y; } sBwMoved[BW_MOVED_EVENTS];
static u8 sBwMovedCount;
static EWRAM_DATA struct WarpEvent sBwWarpCopy[BW_EVENT_COPY_MAX] = {0};
static EWRAM_DATA struct BgEvent sBwBgCopy[BW_EVENT_COPY_MAX] = {0};
static EWRAM_DATA struct MapEvents sBwEventCopy = {0};

static const struct BwMapEvents *BwMapEventsHere(void)
{
    u32 i;
    u16 map = BwCurrentMap();
    for (i = 0; i < BW_COUNT(MapEvents); i++)
        if (BW_TAB(MapEvents)[i].map == map)
            return &BW_TAB(MapEvents)[i];
    return NULL;
}

static bool32 BwEventCopy(void)
{
    const struct MapEvents *ev = gMapHeader.events;
    if (ev == &sBwEventCopy)
        return TRUE;
    if (!ev || ev->warpCount > BW_EVENT_COPY_MAX || ev->bgEventCount > BW_EVENT_COPY_MAX)
        return FALSE;
    sBwEventCopy = *ev;
    memcpy(sBwWarpCopy, ev->warps, sizeof(*sBwWarpCopy) * ev->warpCount);
    memcpy(sBwBgCopy, ev->bgEvents, sizeof(*sBwBgCopy) * ev->bgEventCount);
    sBwEventCopy.warps = sBwWarpCopy;
    sBwEventCopy.bgEvents = sBwBgCopy;
    gMapHeader.events = &sBwEventCopy;
    return TRUE;
}

// Our warps also need a warp behaviour on their tile (field_control_avatar.c); Black's fire on the
// position. A moved warp takes its own tile's metatile along (in Unova's tileset the metatile is the
// behaviour), keeping the new tile's collision and elevation. From the layout: doing it again is harmless.
static void BwCarryWarpTile(s16 fromX, s16 fromY, s16 toX, s16 toY)
{
    const struct MapLayout *l = gMapHeader.mapLayout;
    s32 x = toX + MAP_OFFSET, y = toY + MAP_OFFSET;
    if (!l || fromX < 0 || fromY < 0 || fromX >= l->width || fromY >= l->height
     || toX < 0 || toY < 0 || toX >= l->width || toY >= l->height)
        return;
    MapGridSetMetatileEntryAt(x, y, (l->map[fromX + fromY * l->width] & MAPGRID_METATILE_ID_MASK)
                                    | (MapGridGetCollisionAt(x, y) << MAPGRID_COLLISION_SHIFT)
                                    | (MapGridGetElevationAt(x, y) << MAPGRID_ELEVATION_SHIFT));
}

// tiles: the map grid is loaded (not during a map's on-transition scripts)
static void BwApplyMovedEvents(bool32 tiles)
{
    const struct MapEvents *orig;
    u16 map = BwCurrentMap();
    u32 i;
    for (i = 0; i < sBwMovedCount; i++)
    {
        if (sBwMoved[i].map != map || !BwEventCopy())
            continue;
        orig = Overworld_GetMapHeaderByGroupAndId(map >> 8, map & 0xFF)->events;
        if (sBwMoved[i].bg && sBwMoved[i].index < sBwEventCopy.bgEventCount)
        {
            sBwBgCopy[sBwMoved[i].index].x = sBwMoved[i].x;
            sBwBgCopy[sBwMoved[i].index].y = sBwMoved[i].y;
        }
        else if (!sBwMoved[i].bg && sBwMoved[i].index < sBwEventCopy.warpCount)
        {
            sBwWarpCopy[sBwMoved[i].index].x = sBwMoved[i].x;
            sBwWarpCopy[sBwMoved[i].index].y = sBwMoved[i].y;
            if (tiles)
                BwCarryWarpTile(orig->warps[sBwMoved[i].index].x, orig->warps[sBwMoved[i].index].y,
                                sBwMoved[i].x, sBwMoved[i].y);
        }
    }
}

static void BwRecordMove(bool8 bg, u8 index, s16 x, s16 y)
{
    u16 map = BwCurrentMap();
    u32 i;
    for (i = 0; i < sBwMovedCount; i++)
        if (sBwMoved[i].map == map && sBwMoved[i].bg == bg && sBwMoved[i].index == index)
            break;
    if (i == sBwMovedCount)
    {
        if (i == BW_MOVED_EVENTS)
            return;
        sBwMovedCount++;
    }
    sBwMoved[i].map = map;
    sBwMoved[i].bg = bg;
    sBwMoved[i].index = index;
    sBwMoved[i].x = x;
    sBwMoved[i].y = y;
}

// Black's warp `index` of this map stands at (x, z) (its first tile; ours has an event per tile).
// Black also lets index == count through (writing past its list); ours ignores that.
static void BwMoveWarp(u16 index, u16 x, u16 z)
{
    const struct BwMapEvents *m = BwMapEventsHere();
    s16 lx, ly, dx, dy;
    u32 k, first, n;
    if (!m || !m->warp || index >= m->warpCount || m->warp[index][0] == 0xFF || !BwEventCopy())
        return;
    first = m->warp[index][0];
    n = m->warp[index][1];
    if (first + n > sBwEventCopy.warpCount)
        return;
    ToLocal(x, z, &lx, &ly);
    dx = lx + (s8)m->warp[index][2] - sBwWarpCopy[first].x;
    dy = ly + (s8)m->warp[index][3] - sBwWarpCopy[first].y;
    for (k = first; k < first + n; k++)
        BwRecordMove(FALSE, k, sBwWarpCopy[k].x + dx, sBwWarpCopy[k].y + dy);
    BwApplyMovedEvents(!sVm.immediate);
}

static void BwMoveBg(u16 index, u16 x, u16 z)
{
    const struct BwMapEvents *m = BwMapEventsHere();
    s16 lx, ly;
    if (!m || !m->bg || index >= m->bgCount || m->bg[index] == 0xFF)
        return;
    ToLocal(x, z, &lx, &ly);
    BwRecordMove(TRUE, m->bg[index], lx, ly);
    BwApplyMovedEvents(FALSE);
}

// The map's grid is loaded (RunOnLoadMapScript): moved warps take their tiles along.
#include "data/bw_season_grid.h"   // sBwSeasonGridMaps / sBwSeasonGrid (import_bw.py season_tiles)

// Black draws other chunks in summer, autumn or winter (Icirrus City's frozen ponds...) and walks on
// their grid: ours has spring's, so the season's tiles go in when the map loads. BW's season: the
// month's (Jan/May/Sep spring, as BwSeasonMusic)
static void BwApplySeasonGrid(void)
{
    u32 i, k;
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    u8 season = (GetMonth() - MONTH_JAN) % 4;
    for (i = 0; i < ARRAY_COUNT(sBwSeasonGridMaps); i++)
    {
        if (sBwSeasonGridMaps[i].map != map || sBwSeasonGridMaps[i].season != season)
            continue;
        for (k = 0; k < sBwSeasonGridMaps[i].count; k++)
        {
            const u16 *r = sBwSeasonGrid[sBwSeasonGridMaps[i].first + k];
            MapGridSetMetatileEntryAt(r[0] + MAP_OFFSET, r[1] + MAP_OFFSET, r[2]);
        }
    }
}

#include "data/bw_dir_triggers.h"   // BW_TAB(DirTriggers) (import_bw.py write_dir_triggers)
#include "data/b2_dir_triggers.h"   // Black 2's

// Black's triggers of types 1-4 (0x0218a784 -> 0x021627c8, the direction -> type at 0x0216279c: up 1,
// down 2, left 3, right 4): the first one, in Black's order, on the player's tile with that type whose
// condition holds (its work equals the value; work 0 none). The field checks it after a step with the
// way just walked, then the way held if another (0x0218a7f0), and standing with a held way other than
// the one faced (0x0218a824) - src/field_control_avatar.c
bool32 BwScript_DirTrigger(u8 dir)
{
    u32 i, type;
    s16 x, y;
    u16 map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    switch (dir)
    {
    case DIR_NORTH: type = 1; break;
    case DIR_SOUTH: type = 2; break;
    case DIR_WEST:  type = 3; break;
    case DIR_EAST:  type = 4; break;
    default: return FALSE;
    }
    PlayerGetDestCoords(&x, &y);
    x -= MAP_OFFSET;
    y -= MAP_OFFSET;
    for (i = 0; i < BW_COUNT(DirTriggers); i++)
    {
        const struct BwDirTrigger *t = &BW_TAB(DirTriggers)[i];
        if (t->map != map || t->type != type || t->x != x || t->y != y)
            continue;
        if (t->var && VarGet(t->var) != t->value)
            continue;
        ScriptContext_SetupScript(t->script);
        return TRUE;
    }
    return FALSE;
}

void BwScript_OnLoadMap(void)
{
    BwApplySeasonGrid();
    BwApplyMovedEvents(TRUE);
}

// Black's archive 208 (an item -> price list per table; table t is file 0x021D99D0[t]): the first
// row for `item`. Black has no bound on t (its scripts use 0..3).
static bool32 BwArc208Lookup(u16 table, u16 item, u32 *value)
{
    u32 i, f;
    if (table >= ARRAY_COUNT(sBwArc208File))
        return FALSE;
    f = sBwArc208File[table];
    for (i = 0; i < sBwArc208[f][1]; i++)
    {
        if (sBwArc208Rows[sBwArc208[f][0] + i][0] == item)
        {
            *value = sBwArc208Rows[sBwArc208[f][0] + i][1];
            return TRUE;
        }
    }
    return FALSE;
}

// Black 0x020249B0: two easy-chat words are the same, or listed in the same group (0x0209F7C8);
// Black stops at the first group that lists a
static bool32 BwSameWord(u16 a, u16 b)
{
    u32 g, i, j;
    if (a == b)
        return TRUE;
    for (g = 0; g < ARRAY_COUNT(sBwWordGroups); g++)
    {
        for (i = 0; i < sBwWordGroups[g].count; i++)
        {
            if (sBwWordGroups[g].words[i] != a)
                continue;
            for (j = 0; j < sBwWordGroups[g].count; j++)
                if (sBwWordGroups[g].words[j] == b)
                    return TRUE;
            return FALSE;
        }
    }
    return FALSE;
}

// Black's gender numbers (0 male, 1 female, 2 none) -> ours
static u8 BwGender(u8 g)
{
    return g == 0 ? MON_MALE : g == 1 ? MON_FEMALE : MON_GENDERLESS;
}
// ==== end of the converter-data piece's helpers

// ==== piece: the Pokémon Musical and the C-Gear
// Black keeps the Musical in save block 42 (gSaveBlock2Ptr->unovaMusical, its fans in SaveBlock3; its
// accessors are ARM9 0x0200a544-0x0200a838) and the C-Gear in save block 32 byte +39 (0x020090d8 / 0x020090e0). The
// Musical's own screens (Dress Up: proc 0x02172724, overlay 133; the show: event 0x02155a98) and the
// C-Gear's bottom screen are not drawn here (see 0x167, 0x168, 0x19B).
#include "data/bw_musical.h"

#define BW_MUSICAL_NO_PROP 10      // an empty Dress Up slot (0x0200a604)
#define BW_FAN_NONE 4              // a fan slot with nobody (0x0200a560)

static EWRAM_DATA u8 sBwCGearWindow = 0;           // 0x19E's warning window + 1 (0: none)
static EWRAM_DATA u16 sBwMusicalPickDest[2] = {0};  // 0x16E's two results

static bool32 BwPropHas(u16 prop)       // 0x0200a644
{
    if (prop >= BW_PROP_COUNT)
        return FALSE;
    return (gSaveBlock2Ptr->unovaMusical.props[prop / 8] >> (prop % 8)) & 1;
}

static void BwPropGive(u16 prop)        // 0x0200a6bc: owned and not looked at yet
{
    if (prop >= BW_PROP_COUNT)
        return;
    gSaveBlock2Ptr->unovaMusical.props[prop / 8] |= 1 << (prop % 8);
    gSaveBlock2Ptr->unovaMusical.propsNew[prop / 8] |= 1 << (prop % 8);
}

// Black's new-game set-up of the block (0x0200a544): all clear, the Dress Up slots empty, no fans,
// then these 15 Props in this order
static void BwMusicalInit(void)
{
    static const u8 sFirstProps[] = {48, 70, 83, 75, 0, 1, 10, 28, 8, 59, 63, 66, 16, 89, 76};
    struct UnovaMusical *m = &gSaveBlock2Ptr->unovaMusical;
    u32 i;
    if (m->initialised)
        return;
    memset(m, 0, sizeof(*m));
    for (i = 0; i < ARRAY_COUNT(m->equip); i++)
        m->equip[i][0] = BW_MUSICAL_NO_PROP;
    memset(gSaveBlock3Ptr->unovaMusicalFans, 0, sizeof(gSaveBlock3Ptr->unovaMusicalFans));
    for (i = 0; i < ARRAY_COUNT(gSaveBlock3Ptr->unovaMusicalFans); i++)
        gSaveBlock3Ptr->unovaMusicalFans[i][0] = BW_FAN_NONE;
    for (i = 0; i < ARRAY_COUNT(sFirstProps); i++)
        BwPropGive(sFirstProps[i]);
    m->initialised = TRUE;
}

// A party Pokémon that can play Dress Up (0x021f6744: its parameter 170 isn't 1). unverified: that
// parameter 170 is the egg flag; every Pokémon but an egg can, as far as Black's data shows.
static bool32 BwMusicalCanDressUp(u8 slot)
{
    return slot < gPlayerPartyCount && !GetMonData(&gPlayerParty[slot], MON_DATA_IS_EGG);
}

// CMD_169's kinds 0-15 (Black 0x0215d504, jump table 0x0215d56c): the save block's values. Returns
// FALSE where Black leaves the result as it was.
static bool32 BwMusicalQuery(u8 kind, u16 arg, u16 *result)
{
    struct UnovaMusical *m = &gSaveBlock2Ptr->unovaMusical;
    u32 i, best, idx, prev, prevIdx;
    switch (kind)
    {
    case 0: *result = m->count; return TRUE;                    // 0x0200a75c: +0x252
    case 1: *result = m->shows; return TRUE;                    // 0x0200a780: +0x254
    case 2: *result = m->b29C; return TRUE;                     // 0x0200a7b8
    case 3: // 0x0215d5d4: the image with the most points; 4 when two share it (or all are 0)
        best = 0, idx = 4;
        for (i = 0; i < 4; i++)
        {
            if (m->scores[i] > best)
                best = m->scores[i], idx = i;
            else if (m->scores[i] == best)
                idx = 4;
        }
        *result = idx;
        return TRUE;
    case 4: *result = m->show; return TRUE;                     // 0x0200a7c8: +0x29D
    case 5: m->show = arg; return FALSE;                        // 0x0200a7d4 (no result written)
    case 6: // 0x0215d618: 1 if any image has points
        *result = 0;
        for (i = 0; i < 4; i++)
            if (m->scores[i])
                *result = 1;
        return TRUE;
    case 7: *result = m->photo != 0; return TRUE;               // 0x0215d638: word +0 bits 16-20
    case 8: // 0x0215d64a: the image with the fewest points (the last of equals)
        best = 255, idx = 4;
        for (i = 0; i < 4; i++)
            if (m->scores[i] <= best)
                best = m->scores[i], idx = i;
        *result = idx;
        return TRUE;
    case 9: // 0x0215d670: the first image with the most points; 4 if all are 0
        best = 0, idx = 4;
        for (i = 0; i < 4; i++)
            if (m->scores[i] > best)
                best = m->scores[i], idx = i;
        *result = idx;
        return TRUE;
    case 10: // 0x0215d696, as Black's loop: at each new best, the result is the previous best's
             // image, or 4 when the previous best tied with the one before it
        best = 0, prev = 0, idx = 4, prevIdx = 4;
        for (i = 0; i < 4; i++)
        {
            if (m->scores[i] <= best)
                continue;
            if (prev == best)
                prevIdx = 4;
            else
                prev = best, prevIdx = idx;
            best = m->scores[i];
            idx = i;
        }
        *result = prevIdx;
        return TRUE;
    case 11: // 0x0215d6d4: how many party Pokémon can play Dress Up
        *result = 0;
        for (i = 0; i < gPlayerPartyCount; i++)
            if (BwMusicalCanDressUp(i))
                (*result)++;
        return TRUE;
    case 12: *result = BwMusicalCanDressUp(arg); return TRUE;  // 0x0215d710
    case 13: // 0x0215d728: 1 if the Dress Up put on any Prop
        *result = 0;
        for (i = 0; i < ARRAY_COUNT(m->equip); i++)
            if (m->equip[i][0] != BW_MUSICAL_NO_PROP)
                *result = 1;
        return TRUE;
    case 14: *result = m->b29E == 1; return TRUE;               // 0x0200a7e0
    case 15: *result = BwPropHas(arg); return TRUE;             // 0x0200a644
    }
    return FALSE;                                               // 16-29: nothing (0x0215d7ce)
}

// The words kind 7 of WordSetMusicalInfo buffers (0x0215d9dc): the images sorted by points (Black's
// bubble sort, highest first, equals keep their order), then three words of a/0/0/2 file 75
static void BwMusicalImageWords(void)
{
    struct UnovaMusical *m = &gSaveBlock2Ptr->unovaMusical;
    u8 v[4], ix[4], t;
    u16 w[3];
    u32 i, j;
    for (i = 0; i < 4; i++)
        v[i] = m->scores[i], ix[i] = i;
    for (i = 1; i < 4; i++)
        for (j = 0; j < 4 - i; j++)
            if (v[j] < v[j + 1])
            {
                t = v[j], v[j] = v[j + 1], v[j + 1] = t;
                t = ix[j], ix[j] = ix[j + 1], ix[j + 1] = t;
            }
    if (v[0] == v[1] && v[0] == v[2])
        w[0] = 9, w[1] = 8;                         // "balanced"
    else
    {
        w[0] = ix[0] + 4;
        w[1] = (v[1] == v[2]) ? 8 : ix[1] + 4;
    }
    if (v[1] == v[3])
        w[2] = ix[1] + 4;
    else if (v[2] == v[3])
        w[2] = ix[2] + 4;
    else
        w[2] = ix[3] + 4;
    for (i = 0; i < 3; i++)
        StringCopy(Buffer(i), w[i] < ARRAY_COUNT(sBwMusicalWords) ? sBwMusicalWords[w[i]] : gText_EmptyString2);
}

// 0x19E (Black 0x021d29f0): Black's top-screen warning window, 30x10 tiles at (1, 1) on BG 2, a/0/0/2
// file 22 message 3. Ours is one screen 30 tiles wide: the window is at (1, 1), 28x10 inside its frame.
static void BwCGearWarning(bool32 on)
{
    if (sBwCGearWindow)
    {
        ClearStdWindowAndFrameToTransparent(sBwCGearWindow - 1, TRUE);
        RemoveWindow(sBwCGearWindow - 1);
        sBwCGearWindow = 0;
    }
    if (on)
    {
        struct WindowTemplate t;
        u8 id;
        SetWindowTemplateFields(&t, 0, 1, 1, 28, 10, 15, 0x220);   // clear of the message box and menus
        id = AddWindow(&t);
        if (id == WINDOW_NONE)
            return;
        sBwCGearWindow = id + 1;
        FillWindowPixelBuffer(id, PIXEL_FILL(1));
        PutWindowTilemap(id);
        DrawStdWindowFrame(id, FALSE);
        AddTextPrinterParameterized(id, FONT_NORMAL, sBwCGearWarning, 0, 1, TEXT_SKIP_DRAW, NULL);
        CopyWindowToVram(id, COPYWIN_FULL);
    }
}
// ==== end of the Musical / C-Gear piece's helpers

// ==== piece: the Day Care, in-game trades and Black's trainer-info extras (0x5B, 0xEB-0xF8, 0x24D,
// 0x251; 0x120, 0x1BE; 0xE6-0xE8, 0x11E, 0x11F). The Day Care's rules are in src/bw_daycare.c; what
// Black keeps outside its flags is gPokemonStoragePtr->unova (include/pokemon_storage_system.h).
#include "bw_daycare.h"
#include "trade.h"
#include "wild_encounter.h"   // piece "Black's encounters": BwWild_PhenomenonItem (0xBC)

// Black's trainer info byte +69: a 2-bit state per id (0x0200c308 reads, 0x0200c2f0 sets bits)
static u8 BwTrainerState(u16 id)
{
    return id < 4 ? (gPokemonStoragePtr->unova.trainerStates >> (2 * id)) & 3 : 0;
}

// Black's trainer info +88: 12 bytes a gym (0x0200c2b0 / 0x0200c2d0 don't check the gym)
static u16 *BwGymParty(u16 gym)
{
    return gym < UNOVA_GYM_COUNT ? gPokemonStoragePtr->unova.gymVictoryParty[gym] : NULL;
}

// Black's save block 67, a record per id (0x0200e7bc writes, 0x0200e740.. read). Also for 0x094's
// third parameter (0x0216eab0 battles you with the Pokémon you traded) and 0x242 (its nickname).
static struct UnovaTradeRecord *BwTradeRecord(u16 id)
{
    return id < UNOVA_TRADE_RECORDS ? &gPokemonStoragePtr->unova.trades[id] : NULL;
}

// The Pokémon an in-game trade gives, as Black's 0x021cc098 builds it from the trade's record
static void BwMakeTradeMon(const struct BwTrade *t, struct Pokemon *mon)
{
    u32 pid, ratio = gSpeciesInfo[t->species].genderRatio, v;
    u8 b;
    // 0x0201862c (its last argument 0): the high half 0xFF00 ^ (the trainer id's halves xored, top
    // byte) - never shiny; the low byte the gender ratio for a male, one below it for a female
    pid = (u32)(0xFF00 ^ (((t->otId >> 16) ^ t->otId) & 0xFF00)) << 16;
    if (ratio != MON_MALE && ratio != MON_FEMALE && ratio != MON_GENDERLESS)   // 0x0201af6c
    {
        pid |= ratio;
        if (t->personalityArg == 1)
            pid -= 1;
    }
    CreateMon(mon, t->species, t->level, pid, OTID_STRUCT_PRESET(t->otId));   // 0x02017588: its level-up moves
    GiveMonInitialMoveset(mon);
    SetMonData(mon, MON_DATA_NICKNAME, t->nickname);                         // param 115
    v = t->ivs[0]; SetMonData(mon, MON_DATA_HP_IV, &v);                       // params 70-75
    v = t->ivs[1]; SetMonData(mon, MON_DATA_ATK_IV, &v);
    v = t->ivs[2]; SetMonData(mon, MON_DATA_DEF_IV, &v);
    v = t->ivs[3]; SetMonData(mon, MON_DATA_SPEED_IV, &v);
    v = t->ivs[4]; SetMonData(mon, MON_DATA_SPATK_IV, &v);
    v = t->ivs[5]; SetMonData(mon, MON_DATA_SPDEF_IV, &v);
    b = t->abilitySlot <= 2 ? t->abilitySlot : 0;                            // +40 -> personal 26/27/28 (else 26)
    SetMonData(mon, MON_DATA_ABILITY_NUM, &b);
    b = t->nature;                                                           // param 112
    SetMonData(mon, MON_DATA_HIDDEN_NATURE, &b);
    SetMonData(mon, MON_DATA_COOL, &t->contest[0]);                          // params 19-23
    SetMonData(mon, MON_DATA_BEAUTY, &t->contest[1]);
    SetMonData(mon, MON_DATA_CUTE, &t->contest[2]);
    SetMonData(mon, MON_DATA_SMART, &t->contest[3]);
    SetMonData(mon, MON_DATA_TOUGH, &t->contest[4]);
    v = t->heldItem;                                                         // param 6
    SetMonData(mon, MON_DATA_HELD_ITEM, &v);
    SetMonData(mon, MON_DATA_OT_NAME, t->otName);                            // param 141
    SetMonData(mon, MON_DATA_OT_GENDER, &t->otGender);                       // param 154
    b = t->language == 8 ? LANGUAGE_KOREAN : t->language;                    // param 12 (Black's 8 = Korean)
    SetMonData(mon, MON_DATA_LANGUAGE, &b);
    v = METLOC_IN_GAME_TRADE;                                                // 0x0202f190: Black's 30002
    SetMonData(mon, MON_DATA_MET_LOCATION, &v);
    b = FALSE;
    SetMonData(mon, MON_DATA_IS_SHINY, &b);                                  // Black's personality is never shiny
    CalculateMonStats(mon);                                                  // 0x020185c4
}
// ==== end of the Day Care / trade piece's helpers

#define BW_CMDS_HELPERS
#include "bw_cmds_parts.inc"
#undef BW_CMDS_HELPERS

// The A press that turned the text to its last page is still "new" in the frame that page finishes: the wait
// starts with the next frame, or the box would close at once
static void WaitForInput(u32 kind)
{
    sVm.wait = kind;
    sVm.waitFrames = 1;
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
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        if (!JOY_NEW(A_BUTTON | B_BUTTON))
            return TRUE;
        break;
    case BW_WAIT_INPUT_ANY:
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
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
        if (!ScriptMovement_IsAllObjectMovementFinished() || BwRail_MovesBusy())   // rail actors: src/bw_rail.c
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
        BwSubwayAfterBattle();      // a Battle Subway battle: the party back (bw_cmds_b.inc)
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
        if (gMain.callback2 != CB2_Overworld || !IsFieldMessageBoxHidden())
            return TRUE;
        break;
    case BW_WAIT_FIELD:
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        BwVarSet(sVm.partyDest, 1);
        break;
    case BW_WAIT_CAMERA:     // event camera piece: Black's waiting events look once per field tick (2 frames)
        if (sVm.waitFrames)
        {
            sVm.waitFrames--;
            return TRUE;
        }
        if (Web3D_CameraBusy(sVm.cameraWhat))
        {
            sVm.waitFrames = (sVm.cameraWhat & WEB3D_CAM_INIT) ? 0 : 1;
            return TRUE;
        }
        break;
    case BW_WAIT_GATE_VIEW:  // event camera piece: 0x17E (Black 0x021f4c20's steps 2-5)
        if (sVm.cameraPhase != 1)
        {
            if (Web3D_CameraBusy(WEB3D_CAM_GATE))
                return TRUE;
            if (sVm.cameraPhase == 2)
                break;
            sVm.cameraPhase = 1;
            return TRUE;
        }
        if (!JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_DOWN | B_BUTTON))   // 0x021f4d20: Left, Right, Down or B
            return TRUE;
        Web3D_CameraGateView(FALSE, sVm.cameraFrames);
        sVm.cameraPhase = 2;
        return TRUE;
    case BW_WAIT_MUSICAL_PARTY:    // 0x16E: Black's 0x0215a2ac - a slot (<= 5): (1, slot); else (0, 0)
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        BwVarSet(sBwMusicalPickDest[0], gSpecialVar_0x8004 < PARTY_SIZE);
        BwVarSet(sBwMusicalPickDest[1], gSpecialVar_0x8004 < PARTY_SIZE ? gSpecialVar_0x8004 : 0);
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
#define BW_CMDS_WAITS
#include "bw_cmds_parts.inc"
#undef BW_CMDS_WAITS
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
    memset(sBwSentOff, 0, sizeof(sBwSentOff));
    KeepWalkedActors();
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

// ---- App screens and communication (the "app screens / link" piece): Black's Pokémon Center PC
// (global script 10090, which Black's field starts for the PC tile: table 0x021d3ce0 pairs the tile test
// 0x021ab1a0, attribute 0xD6, with script 0x276A), its box app, the bag, and the link commands.

// A sound our code plays (not a script's): Black's numbers (music.py FIELD_SES) or, from 0x800, Black 2's
// own (B2_FIELD_SES). Black 2 numbers Black's sounds past 0x6FD differently: in later Unova they're found
// by name (sB2BlackSes); up to 0x6FD both games' numbers are the same sounds
static u16 BwEngineSong(u16 id)
{
    u32 i;
    u16 song;
    if (!BW_B2)
        return BwSong(id);
    for (i = 0; i < ARRAY_COUNT(sB2BlackSes); i++)
        if (sB2BlackSes[i][0] == id)
            return sB2BlackSes[i][1];
    if (id >= 0x700 && id < 0x800)
        return 0;
    song = BwSong(id);
    if (!song && id < 0x700)
        for (i = 0; i < ARRAY_COUNT(sBwSongs); i++)
            if (sBwSongs[i][0] == id)
                return sBwSongs[i][1];
    return song;
}

// Black's sound effect `id` (our code's: BwEngineSong). bw/music.py converts what the scripts play with
// SEPlay and what Black's own code plays in what we converted (music.py FIELD_SES); one it couldn't
// convert falls back on ours (`fallback`, 0: silent)
static void PlayBwSE(u16 id, u16 fallback)
{
    u16 song = BwEngineSong(id);
    if (!song)
        song = fallback;
    if (song)
        PlaySE(song);
}

// for src/pw_unova_entrance.c
void BwPlayEngineSE(u16 id)
{
    PlayBwSE(id, 0);
}

// MsgActorEx / MsgActor / MsgActorGendered / MsgActorVersioned's last param (Black 0x021b0bac ->
// 0x021b0adc -> 0x0219129c -> 0x021911b8): 1 plays SE 0x72C when the balloon opens (0x0219128e). Black
// skips the opening while its balloon is up (0x02159190(2)); ours: while a message is open (unverified
// for other kinds of window)
static void BalloonOpenSE(u16 kind)
{
    if (kind == 1 && !sVm.messageOpen)
        PlayBwSE(0x72C, 0);
}

// The PC's screen: Black's sub-events find the building of resource type 7 (0x0218bcb0 maps it to the
// PC kind 4 they ask 0x0218c638 for) within a tile of the player, and play one of its clips (the page
// takes the kind, as the scripts' BM commands give it)
#define BW_BUILDING_PC 4
static void PokecenPCAnim(u32 op, u32 clip)
{
    s16 x = gSaveBlock1Ptr->pos.x, z = gSaveBlock1Ptr->pos.y;
    const struct BwZoneMap *m = CurrentZoneMap();
    if (m)
    {
        x += m->x;
        z += m->y;
    }
    Web3D_PropCommand(op, BW_BUILDING_PC, x, z, clip);
}
static EWRAM_DATA u8 sBwPcStage = 0;   // PokecenPCOpen: 1 while its first sound plays

// An app screen run from a script: what its callback writes back when it closes
enum { BW_APP_NONE, BW_APP_PC, BW_APP_BAG_SELL, BW_APP_BAG_CHOOSE };
static EWRAM_DATA u8 sBwApp = BW_APP_NONE;
static EWRAM_DATA u16 sBwAppDest[2] = {0};

static u16 BwItemId(u16 ours)
{
    u32 i;
    for (i = 1; i < BW_COUNT(Items); i++)
        if (BW_TAB(Items)[i] == ours)
            return i;
    return 0;
}

static void BwAppResults(void)
{
    switch (sBwApp)
    {
    case BW_APP_PC:
        // 0x021b4d15: 1 if the box app was left with its close button (SEQ_SE_CLOSE1, 0x021e2866),
        // 0 with its return (SEQ_SE_CANCEL1, 0x021e2882) - ours has only the return
        BwVarSet(sBwAppDest[0], 0);
        break;
    case BW_APP_BAG_SELL:
    case BW_APP_BAG_CHOOSE:
        // 0x0215c701: a = the bag's work +52 != 0 (left with its close button), b = +56 (the item chosen)
        BwVarSet(sBwAppDest[0], 0);
        BwVarSet(sBwAppDest[1], sBwApp == BW_APP_BAG_CHOOSE && gSpecialVar_Result ? BwItemId(gSpecialVar_ItemId) : 0);
        break;
    }
    sBwApp = BW_APP_NONE;
}

// Black's scripts fade out and close the field before an app (0x1AE, 0x14B) and open it and fade in
// after (0x14A, 0x1AD): the field comes back still black, for the script's own fade-in
static void FieldCB_BwAppReturn(void)
{
    LockPlayerFieldControls();
    CpuFastFill16(RGB_BLACK, gPlttBufferFaded, PLTT_SIZE);   // black, and the weather knows it (as FadeInFromBlack starts)
    SetWeatherScreenFadeOut();
    BwAppResults();
    ScriptContext_Enable();
}

static void CB2_BwAppReturn(void)
{
    gFieldCallback = FieldCB_BwAppReturn;
    CB2_ReturnToField();
}

// The bag, opened the frame after (as our start menu's bag is): the field's frame is over by then
static void CB2_BwOpenBag(void)
{
    CleanupOverworldWindowsAndTilemaps();
    GoToBagMenu(sBwApp == BW_APP_BAG_SELL ? ITEMMENULOCATION_SHOP : ITEMMENULOCATION_FAVOR_LADY, POCKETS_COUNT, CB2_BwAppReturn);
}

// The script waits (BW_WAIT_FIELD, writing no variable) until the app has handed back to the field
static void WaitForBwApp(u8 app)
{
    sBwApp = app;
    if (sVm.messageOpen)
    {
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
    }
    ScriptContext_Stop();
    sVm.partyDest = 0xFFFF;
    sVm.wait = BW_WAIT_FIELD;
}

// The Mystery Gift deliveryman's object code: 0x021b6e24 looks for an actor of it on the field
// (0x0216d598 = 70), 0x021b6e68 for an entry of it in the zone's NPC list (+2 = 70; its uid at +0)
#define BW_OBJ_DELIVERYMAN 70
static bool32 BwFindObjCode(u16 objCode, bool32 onField, u16 *uid)
{
    u32 i, j, k;
    u16 gfx = 0xFFFF, map = ((u8)gSaveBlock1Ptr->location.mapGroup << 8) | (u8)gSaveBlock1Ptr->location.mapNum;
    for (i = 0; i < BW_COUNT(ObjGfx); i++)
        if (BW_TAB(ObjGfx)[i][0] == objCode)
            gfx = BW_TAB(ObjGfx)[i][1];
    for (i = 0; i < BW_COUNT(MapActors) && gfx != 0xFFFF; i++)
    {
        if (BW_TAB(MapActors)[i].map != map)
            continue;
        for (j = 0; j < BW_TAB(MapActors)[i].count; j++)
        {
            u8 localId = BW_TAB(MapActors)[i].ids[j][1];
            if (onField)
            {
                for (k = 0; k < OBJECT_EVENTS_COUNT; k++)
                    if (gObjectEvents[k].active && gObjectEvents[k].localId == localId
                     && gObjectEvents[k].mapNum == gSaveBlock1Ptr->location.mapNum
                     && gObjectEvents[k].mapGroup == gSaveBlock1Ptr->location.mapGroup
                     && gObjectEvents[k].graphicsId == gfx)
                        break;
                if (k == OBJECT_EVENTS_COUNT)
                    continue;
            }
            else
            {
                for (k = 0; k < gMapHeader.events->objectEventCount; k++)
                    if (gMapHeader.events->objectEvents[k].localId == localId && gMapHeader.events->objectEvents[k].graphicsId == gfx)
                        break;
                if (k == gMapHeader.events->objectEventCount)
                    continue;
            }
            *uid = BW_TAB(MapActors)[i].ids[j][0];
            return TRUE;
        }
    }
    return FALSE;
}

// bwscript_field <script id>: a script the field starts by itself (the PC tile's 10090), run in the
// zone the player is in
void Script_BwFieldScript(struct ScriptContext *ctx)
{
    u16 scrid = ScriptReadHalfword(ctx);
    const struct BwZoneMap *m = CurrentZoneMap();
    if (!m || m->zone >= BW_COUNT(Zones))
        return;
    BwVmClear();
    sVm.zone = m->zone;
    BW_TRACE("[bw] start zone %d script %d (field)", sVm.zone, scrid);
    SpawnCompanionsHere();
    if (!PushScript(scrid, BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, FALSE))
        return;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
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
        if (BW_B2)
            B2Skip(f);
        op = Read16();
        if (BW_B2 && (op = B2Op(op)) == 0xFFFF)
        {
            if (sB2Yield)
            {
                sB2Yield = FALSE;
                return TRUE;
            }
            continue;   // done by B2OwnOp, or a Black 2 command with no handler here yet: its parameters skipped
        }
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
            PushScript(Read16(), BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, TRUE);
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
        case 0x23: // FlagSet
        {
            u16 fl = Read16(), id = BwFlagId(fl);
            if (id)
                FlagSet(id);
            if (fl == BW_POKEDEX_FLAG)   // the Pokédex given (Black: Juniper; Black 2: Bianca): ours, the
                FlagSet(FLAG_SYS_POKEDEX_GET);   // expansion's, the one every region shares
            break;
        }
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
            WaitForInput(BW_WAIT_INPUT);
            break;
        case 0x32: // InputWaitLast (Black 0x02159984: A, B or the D-pad)
            WaitForInput(BW_WAIT_INPUT_ANY);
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
            u16 file = BwFlex(Read16()), msg = Read16(), actor = BwFlex(Read16()), kind;
            Read16();
            kind = BwFlex(Read16());
            CheckActor(op, actor);
            if (actor == BW_PLAYER_ACTOR || ActorObject(actor))
            {
                BalloonOpenSE(kind);
                ShowMessage(Message(file, msg));
            }
            break;
        }
        case 0x3D: // MsgActor(file, msg, pos, ?): Black 0x021b0d74, all VALUEs (the file too)
        {
            // unverified here: Black shows nothing with no talked-to actor; ours keeps no talked-to actor
            u16 file = BwFlex(Read16()), msg = Read16(), kind;
            Read16();
            kind = BwFlex(Read16());
            BalloonOpenSE(kind);
            ShowMessage(Message(file, msg));
            break;
        }
        case 0x43: { u16 msg = Read16(); Read16(); ShowMessage(Message(BW_ZONE_TEXT, msg)); break; }  // MsgPlaceSign
        case 0x48: // MsgActorGendered (Black 0x021b0df0): file, male, female, actor, pos, ?
        case 0x49: // MsgActorVersioned (0x021b0e74): Black's is the second; then as 0x3C
        {
            u16 file = BwFlex(Read16()), a = Read16(), b = Read16(), actor = BwFlex(Read16()), kind;
            Read16();
            kind = BwFlex(Read16());
            CheckActor(op, actor);
            if (actor == BW_PLAYER_ACTOR || ActorObject(actor))
            {
                BalloonOpenSE(kind);
                ShowMessage(Message(file, op == 0x49 ? b : (gSaveBlock2Ptr->playerGender == MALE ? a : b)));
            }
            break;
        }
        case 0x4A: { u16 msg = Read16(); Read8(); ShowMessage(Message(BW_ZONE_TEXT, msg)); break; }   // MsgScream
        case 0x36: case 0x39: case 0x3E: case 0x3F: case 0x44: // the message closes
            HideFieldMessageBox();
            sVm.messageOpen = FALSE;
            break;
        case 0x4B: // MsgWaitAdvance (Black 0x021b1550): wait for A/B, the box stays open
            if (sVm.messageOpen)
                WaitForInput(BW_WAIT_INPUT);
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
        case 0x5B: // WordSetDaycarePokeName(byte buffer, slot) (Black 0x021afa38): the nickname (0x0201eef4) of
        {          // the Day Care's Pokémon there (0x021c34f8: slot 0's for an empty or bad slot; Day Care piece)
            u8 b = Read8();
            u16 slot = BwFlex(Read16());
            GetBoxMonNickname(BwDaycare_Mon(slot), Buffer(b));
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
            CheckActor(op, actor);
            if (at < f->size && ActorObject(actor))
                NoteWalked(LocalIdOf(actor));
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
            for (i = 0; i < BW_COUNT(ZoneMaps); i++)
                if (BW_TAB(ZoneMaps)[i].map == map)
                {
                    x += BW_TAB(ZoneMaps)[i].x;
                    y += BW_TAB(ZoneMaps)[i].y;
                    break;
                }
            BwVarSet(vx, x);
            BwVarSet(vz, y);
            break;
        }
        case 0x6B: SetActorVisible(Read16(), TRUE); break;      // ActorAdd
        case 0x6C: // ActorDelete
        {
            u16 a = BwFlex(Read16());
            if (BW_B2 && a == B2_COMPANION_ACTOR && PlayerHasFollowerNPC())
            {
                DestroyFollowerNPC();
                VarSet(VAR_PW_UNOVA2_FOLLOWER, 0);
                break;
            }
            SetActorVisible(a, FALSE);
            DropCompanion(a);
            break;
        }
        // unverified: Black's 0x241 (0x021b1a20) only sets status bit 0x20 on the actor (0x0216db80 ->
        // 0x0216d548); what that bit does was not traced. Ours: the friends walk with you (AddCompanion)
        case 0x241: AddCompanion(BwFlex(Read16())); break;
        case 0x66: // ActorGetMoveCode(-> dest, actor) (Black 0x021b1700): the actor's move code (0x0216de94 -> 0x0216d5a0)
        {
            u16 dest = Read16();
            struct ObjectEvent *obj = ActorObject(BwFlex(Read16()));
            BwVarSet(dest, obj ? BwNpc_MoveCode(obj) : 0);
            break;
        }
        case 0x6A: // ActorGetSpawnFlag (Black 0x021b19b0)
        {
            u16 actor = BwFlex(Read16()), dest = Read16();
            u8 localId = LocalIdOf(actor), mapNum, mapGroup;
            if (localId && localId != LOCALID_PLAYER && ActorObject(actor))
            {
                u16 flag;
                ActorMap(localId, &mapNum, &mapGroup);
                flag = GetObjectEventFlagIdByLocalIdAndMap(localId, mapNum, mapGroup);
                u16 base = BW_B2 ? FLAG_UNOVA2_START : FLAG_UNOVA_START;
                if (flag >= base && flag < base + (BW_B2 ? UNOVA2_FLAGS_COUNT : UNOVA_FLAGS_COUNT))
                    BwVarSet(dest, flag - base);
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
            if (t && t < BW_TR_COUNT)
                PlayNewMapMusic(GetUnovaTrainerEyeMusic(BW_TR_START + t));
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
        case 0x95: { u16 t = BwFlex(Read16()); if (t && t < BW_TR_COUNT) FlagSet(GetTrainerFlagId(BW_TR_START + t)); break; }
        case 0x96: { u16 t = BwFlex(Read16()); if (t && t < BW_TR_COUNT) FlagClear(GetTrainerFlagId(BW_TR_START + t)); break; }
        case 0x97: // TrainerFlagGet
        {
            u16 t = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, t && t < BW_TR_COUNT && FlagGet(GetTrainerFlagId(BW_TR_START + t)));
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
            for (i = 0; i < BW_COUNT(DemoFrames); i++)
                if (BW_TAB(DemoFrames)[i][0] == id)
                    break;
            if (i == BW_COUNT(DemoFrames))
                break;
            sVm.demoFrames = BW_TAB(DemoFrames)[i][1];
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
            u16 mode = Read16(), from = Read16(), to = Read16(), slow = Read16();
            bool32 white = (mode & 0xC) != 0;
            // the field's own fade, as the other fades (a raw palette fade isn't followed by the weather's
            // palettes or the 3D view: the people went black on a lit map after Hugh's battle)
            if (!from && to)
                FadeScreen(white ? FADE_TO_WHITE : FADE_TO_BLACK, slow > 2 ? 2 : 0);
            else if (from && !to)
                FadeScreen(white ? FADE_FROM_WHITE : FADE_FROM_BLACK, slow > 2 ? 2 : 0);
            else
                BeginNormalPaletteFade(PALETTES_ALL, 0, from ? 16 : 0, to ? 16 : 0, white ? RGB_WHITE : RGB_BLACK);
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
        case 0xD5: // TrainerCardHasBadge(-> has, badge): Black 2's with its own badges, or Black's equivalent
        {          // except in that badge's own Gym (B2HasBadge), whose leader can still be battled
            u16 dest = Read16(), b = BwFlex(Read16());
            if (BW_B2)
                BwVarSet(dest, b < 8 && B2HasBadge(b, B2InGymOf(b, sVm.zone)));
            else
                BwVarSet(dest, b < 8 && PW_HasBadge(REGION_UNOVA, b));
            break;
        }
        case 0xD6: // TrainerCardAddBadge(badge)
        {
            u16 b = BwFlex(Read16());
            if (b < 8)
                FlagSet((BW_B2 ? FLAG_UNOVA2_BADGE01_GET : FLAG_UNOVA_BADGE01_GET) + b);
            break;
        }
        case 0xD7: // TrainerCardGetBadgeCount: Black 2's counts equivalents too (the League's gates)
        {
            u16 dest = Read16(), n = 0, b;
            if (BW_B2)
                for (b = 0; b < 8; b++)
                    n += B2HasBadge(b, FALSE);
            else
                n = PW_CountBadges(REGION_UNOVA);
            BwVarSet(dest, n);
            break;
        }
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
        case 0x149: // CallFriendlyShopBuy(shop, -> result): BW's shop list n (bw/vmdata.py), or the Poké Mart's for your badges
        {
            // result: global 10110 sets it to 1 before the call, then goes back to "Is there anything
            // else?" unless it is 0 (0x8020 = 0xFF: "Please come again!"). unverified: Black's 0 is the
            // shop left with its close button (as the PC's 0x14F); ours has only the return, so 1
            u16 shop = BwFlex(Read16());
            BwVarSet(Read16(), 1);
            if (OpenShop(shop))
                return TRUE;
            break;
        }
        case 0xE0: BwVarSet(Read16(), BW_B2 ? 23 : 21); break; // GameGetVersion (Black 0x0215aa50 writes 21; White is 20). Black 2's
                                                                // scripts compare with their own id, 23 (White 2 is 22): it picks
                                                                // Black 2's side of a version branch (Dragonspiral's Zekrom)
        case 0xE1: BwVarSet(Read16(), gSaveBlock2Ptr->playerGender); break;
        case 0x104: HealPlayerParty(); PW_MegaAideOnHeal(TRUE); break;   // Pokémon World: the Mega Ring aide (pw_mega_gifts.c)
        case 0x10C: // PokePartyAdd(-> given, species, form, level) (Black 0x0215bb50 -> 0x0215c510): Black gives
        {           // nothing when the party is full - its story gifts (the starters) count on an empty party.
                    // Ours arrives with a team, so a full party sends it to the PC, as the expansion's givemon.
            u16 dest = Read16(), sp = Species(Read16()), level;
            BwFlex(Read16());               // unverified: Black's form numbers vs our form species (not applied)
            level = BwFlex(Read16());
            BwVarSet(dest, sp && NoteGift(ScriptGiveMon(sp, level, ITEM_NONE)));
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
            if (sp && NoteGift(ScriptGiveMon(sp, level, item)))   // a full party: the PC (as 0x10C)
            {
                if (ball && GetItemPocket(ball) == POCKET_POKE_BALLS)   // Black: when the ball item's class (field 15) is 4
                {
                    u32 b = ItemIdToBallId(ball);
                    if (sVm.gift == BW_GIFT_PC)
                        SetBoxMonData(GetBoxedMonPtr(gSpecialVar_MonBoxId, gSpecialVar_MonBoxPos), MON_DATA_POKEBALL, &b);
                    else
                        SetMonData(&gPlayerParty[sVm.gift - 1], MON_DATA_POKEBALL, &b);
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

        // --- cutscenes: BW's event camera (event camera piece). A model of Black's field camera in
        // src/platform/web3d.c moves the 3D view; frames are Black's field ticks (2 of our frames).
        case 0x13F: // EVCameraInit (Black 0x021b52fc): the scene takes the camera; waits while its height lag drains
            Web3D_CameraInit();
            sVm.cameraWhat = WEB3D_CAM_INIT;
            sVm.waitFrames = 1;              // the handler yields (returns 1)
            sVm.wait = BW_WAIT_CAMERA;
            break;
        case 0x140: Web3D_CameraEnd(); break;                  // EVCameraEnd (0x021b536c): the camera stays where it is
        case 0x141: Web3D_CameraBind(FALSE); break;            // EVCameraUnbind (0x021b538c): stops following the player
        case 0x142: Web3D_CameraBind(TRUE); break;             // EVCameraRebind (0x021b53a4): follows the player again
        case 0x143: // EVCameraMoveTo (Black 0x021b53bc): pitch, yaw (BW angles), distance, point x, y, z (fx32), ticks (a constant)
        {
            u16 pitch = Read16(), yaw = Read16();
            s32 dist = Read32(), x = Read32(), y = Read32(), z = Read32();
            u16 frames = Read16();
            Web3D_CameraMoveTo(pitch, yaw, dist, x, y, z, frames);
            break;
        }
        case 0x144: Web3D_CameraReturn(Read16()); break;       // EVCameraReturn (0x021b5498): back to EVCameraInit's camera
        case 0x147: Web3D_CameraMoveToDefault(Read16()); break; // EVCameraMoveToDefault (0x021b54d4): to the zone's camera
        case 0x146: // EVCameraMoveToCommon (0x021b542c): preset, ticks - archive 163's camera
        {
            u16 id = Read16(), frames = Read16();
            Web3D_CameraMovePreset(id, frames);
            break;
        }
        case 0x145: // EVCameraWait (0x021b54fc): until the move is done; its event looks first a tick later
            sVm.cameraWhat = WEB3D_CAM_MOVE;
            sVm.waitFrames = 2;
            sVm.wait = BW_WAIT_CAMERA;
            break;
        case 0x148: // EVCameraShake (0x021b5528): 8 values; the script waits until it's over
        {
            u16 v[8], i;
            for (i = 0; i < 8; i++)
                v[i] = BwFlex(Read16());
            Web3D_CameraShake(v);
            sVm.cameraWhat = WEB3D_CAM_SHAKE;
            sVm.waitFrames = 1;
            sVm.wait = BW_WAIT_CAMERA;
            break;
        }
        case 0x17E: // the gates' binoculars (Black 0x021f4650): ticks; looks out until Left, Right, Down or B, then back
            sVm.cameraFrames = BwFlex(Read16());
            if (BwSong(1351))
                PlaySE(BwSong(1351));           // 0x020061e4(0x547)
            Web3D_CameraGateView(TRUE, sVm.cameraFrames);
            sVm.cameraPhase = 0;
            sVm.wait = BW_WAIT_GATE_VIEW;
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
        case 0x71: // PlayerGetRailPos (Black 0x021b2070 -> 0x021b83fc): -> line, -> front, -> side from the left edge
        case 0x72: // ActorGetRailPos (Black 0x021b20b0): actor, the same
        {
            struct ObjectEvent *o = (op == 0x72) ? ActorObject(Read16()) : &gObjectEvents[gPlayerAvatar.objectEventId];
            u16 vl = Read16(), vf = Read16(), vx = Read16(), l, fr, x;
            if (o && BwRail_GetObjectRailPos(o, &l, &fr, &x))
            {
                BwVarSet(vl, l);
                BwVarSet(vf, fr);
                BwVarSet(vx, x);
            }
            break;
        }
        case 0x7A: // ActorPlayRailSlipdown (Black 0x021b2104 -> 0x021c474c, overlay 63 0x021f36c0): actor; waits
        {
            struct ObjectEvent *o = ActorObject(BwFlex(Read16()));
            if (o)
            {
                BwRail_StartSlipdown(o);
                sVm.wait = BW_WAIT_MOVEMENT;
            }
            break;
        }
        case 0x7C: // PlayerSetRailPos (Black 0x021b2154 -> 0x021b8484): line, front, side from the left edge
        case 0x7D: // ActorSetRailPos (Black 0x021b21ac): actor, the same
        {
            struct ObjectEvent *o = (op == 0x7D) ? ActorObject(Read16()) : &gObjectEvents[gPlayerAvatar.objectEventId];
            u16 l = BwFlex(Read16()), fr = BwFlex(Read16()), x = BwFlex(Read16());
            if (o)
                BwRail_SetObjectRailPos(o, l, fr, x);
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
            if (sBwObjectsPending && LocalIdOf(actor) == LOCALID_PLAYER)
            {
                // a map's on-load script: the player isn't made yet (the object is still the last map's) -
                // where the warp puts them (the platform's attendant then stands beside the player)
                BwVarSet(vx, gSaveBlock1Ptr->pos.x + (m ? m->x : 0));
                BwVarSet(vz, gSaveBlock1Ptr->pos.y + (m ? m->y : 0));
            }
            else if (o)
            {
                BwVarSet(vx, o->currentCoords.x - MAP_OFFSET + (m ? m->x : 0));
                BwVarSet(vz, o->currentCoords.y - MAP_OFFSET + (m ? m->y : 0));
            }
            break;
        }

        // --- list menus
        case 0xB2: // ListMenuInitTR: x, y, default, cancellable, -> result
            sVm.menuX = Read8();               // (min() is a macro: Read8() must not go inside it)
            sVm.menuY = Read8();
            sVm.menuX = min(sVm.menuX, 20);
            sVm.menuY = min(sVm.menuY, 10);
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
            // Strength (Black's boulders, global script 10000): only when the expansion lets it be used
            if (mv == MOVE_STRENGTH && !IsFieldMoveUnlocked(FIELD_MOVE_STRENGTH))
                i = gPlayerPartyCount;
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
        case 0xCF:   // RTCGetWeekDay (Black: Sunday 0 .. Saturday 6)
        {
            u16 dest = Read16();
            // Pokémon World: Castelia's Casteliacone vendor (zone 33, Tuesdays in Black) sells every other day
            if (BwScript_CurrentZone() == 33)
            {
                RtcCalcLocalTime();
                BwVarSet(dest, (gLocalTime.days % 2) == 0 ? 2 : 3);
            }
            else
            {
                BwVarSet(dest, GetDayOfWeek());
            }
            break;
        }
        case 0xD2: BwVarSet(Read16(), (GetMonth() - MONTH_JAN) % 4); break;
        case 0xCD: // RTCGetDayPart (Black 0x0215ab18 -> 0x021690b4): BwScript_DayPart
            BwVarSet(Read16(), BwScript_DayPart());
            break;
        case 0xCE: // CMD_CE (Black 0x0215aaf4 -> 0x0216f830): a count of 5 tests, +1 if flag 0x960 is set
            // unverified: the other 4 tests (0x0200d298, records 7/8, 0x0200a73c, two counters >= 30) not read
            BwVarSet(Read16(), BwFlagGet(0x960) ? 1 : 0);
            break;
        case 0xD4: // TrainerCardGetBirthDate (Black 0x0215abec): the DS owner's birthday - ours is the
        {          // player's, given after choosing the character (0, 0: none given)
            u16 m = Read16(), d = Read16();
            u8 month, day;
            if (!PW_GetBirthday(&month, &day))
                month = day = 0;
            BwVarSet(m, month);
            BwVarSet(d, day);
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
        // 0x02184e40, 0x02184d38, 0x021854b0 not read; ours is the warp's fade). dir: the player's facing on
        // arrival (Juniper's MapChangeFake into Accumula's Pokémon Center, dir 0: Black's player faces up)
        case 0xBE: // MapChangeFake (Black 0x021afd44): zone, x, z, dir
        case 0xBF: // MapChangeWarpPad (Black 0x021afe64): zone, x, z, dir
        case 0xC1: // MapChangeQuicksand (Black 0x021afdac): zone, x, z (unverified: the sinking effect 0x021bb578)
        case 0xC2: // MapChangeWarp (Black 0x021afcd8): zone, x, z, dir
        case 0xC4: // MapChangeCore (Black 0x021afefc): zone, x, y, z, dir
        {
            u16 zone = Read16(), x = Read16(), z, dir = 0xFFFF;
            if (op == 0xC4)
                Read16();                                       // y
            z = Read16();
            if (op != 0xC1)
                dir = Read16();                                 // the facing on arrival (sBwWarpDir)
            if (op == 0xC1)                // its effect 0x021bb578(.., 0, 1) -> 0x021bb778(0): SE 0x678
                PlayBwSE(0x678, 0);
            sBwWarpDir = dir;
            if (BwMapChange(zone, x, z))
                return TRUE;
            sBwWarpDir = 0xFFFF;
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
        case 0xA3: NdsMusic_SetLayer(BwFlex(Read16()), TRUE); break;    // ISSSwitchEnable: a musician joins in (src/platform/nds_music.c)
        case 0xA4: NdsMusic_SetLayer(BwFlex(Read16()), FALSE); break;   // ISSSwitchDisable
        case 0xA5: { u16 dest = Read16(); BwVarSet(dest, NdsMusic_LayerOn(BwFlex(Read16()))); break; }   // ISSSwitchQuery(-> on, switch)
        case 0x23A: Read16(); Read16(); break;                    // Records.Add
        case 0x25F: break;                                        // BGMAmbienceResume
        case 0x13B: BwVarSet(Read16(), 1); break;                 // CMD_13b (Black 0x0215f214 -> ARM 0x02087dc4): not in DSi mode (0x02085d3c: SCFG_ROM & 3 != 1) -> 1, wireless usable
        case 0x13C: case 0x13D: case 0x13E: break;                // a sound state on / off (Black's handlers), comm housekeeping
        case 0x8E: case 0x179: break;                             // EndTrainerBattle, EndWildBattle (ours end themselves)
        case 0x17A: // CallWildLose (Black 0x0215b408): its white-out event replaces the script, which ends here
            sVm.depth = 0;                                        // (our battle end performs the white-out itself)
            break;
        case 0x156: // CallGameClear(v) (Black 0x021b4ee0): the game-clear event replaces the script, which ends here
            // Pokémon World: the Hall of Fame and the credits, as in the other regions (EnterHallOfFame sets
            // Unova's clear flag, FLAG_PW_UNOVA_CLEAR or FLAG_PW_UNOVA2_CLEAR, and the place to go on from).
            // Black's own sequence (event 0x0215f735; v: 0 after Ghetsis, 1 after Alder) isn't rebuilt.
            BwFlex(Read16());
            LockPlayerFieldControls();
            FadeScreen(FADE_TO_BLACK, 0);
            CreateTask(Task_BwGameClear, 80);
            sVm.depth = 0;
            break;
        case 0x167: // CMD_167(slot, byte b) (Black 0x0215d34c): b <= 1 hands over to event 0x02155a98 and ends the script
        {
            // the Musical: b 0 the show (global 10440: "Great! Please walk this way!"), 1 the show with
            // friends over the link (10441), 2 the Musical Photo viewer (zone 77 script 12: app process
            // 0x70, 0x021f8360; not here, the script goes on). The show isn't here: the script ends as
            // in Black, and since no show takes over, the screen (faded out just before) fades back in
            BwFlex(Read16());
            if (Read8() <= 1)
            {
                sVm.depth = 0;
                FadeScreen(FADE_FROM_BLACK, 0);
            }
            break;
        }
        case 0x139: BwVarSet(Read16(), 0); break;                 // GameCommGetStatus (Black 0x0215f1c8): 0 first; idle comms end the wait at once
        case 0x160: BwVarSet(Read16(), 0); break;                 // NetConnectWiFiBattle (Black 0x021b4c34): used slots of 32 (0x02009a34): none here
        case 0x175: case 0x176: BwVarSet(Read16(), 0); break;     // CMD_175 / 176 (Black 0x0217f8a0 / 0x0217f8d0): no link work -> 0
        case 0x169: // CMD_169(byte kind, arg, -> result): the Musical's values (Black 0x0215d504)
        {
            u8 kind = Read8();
            u16 arg = BwFlex(Read16()), dest = Read16(), v = BwVarGet(dest);
            if (kind >= 30)
                BwVarSet(dest, 0);   // 30-39 read a show's work (0x02012f80): there is none (no show runs here) -> 0
            else if (BwMusicalQuery(kind, arg, &v))
                BwVarSet(dest, v);
            break;
        }
        // --- the Day Care (piece: the Day Care and in-game trades; global 2200-2224, the Route 3 Day
        // Care). Black's Day Care object is fieldmap+0x128 (0x02188d50); the rules: src/bw_daycare.c.
        case 0xEB: BwVarSet(Read16(), BwDaycare_EggWaiting()); break;          // DayCareCheckSpawnFlag (0x0215ce98 -> 0x021c3400)
        case 0xEC: BwDaycare_GiveEgg(); break;                                  // DayCareBreed (0x0215cebc -> 0x021c32f4)
        case 0xED: BwDaycare_RejectEgg(); break;                                // DayCareResetSeed (0x0215cee8 -> 0x021c335c)
        case 0xEE: BwVarSet(Read16(), BwDaycare_Count()); break;               // DayCareGetPkmCount (0x0215cfb4 -> 0x021c340c)
        case 0xEF: BwVarSet(Read16(), BwDaycare_Compatibility()); break;       // DayCareCalcEggSpawnChance (0x0215cfd8 -> 0x021c34c4)
        case 0xF0: BwDaycare_Deposit(BwFlex(Read16())); break;                  // DayCareDeposit(party slot) (0x0215cf54 -> 0x021c3204)
        case 0xF1: BwDaycare_Withdraw(BwFlex(Read16())); break;                 // DayCareWithdraw(slot) (0x0215cf84 -> 0x021c3270)
        case 0xF2: case 0xF3: case 0xF8: case 0xF4: case 0xF5: case 0xF6:
        {   // (-> value, slot): 0xF2 species (0x0215cffc, param 5), 0xF3 form (0x0215d034, 111), 0xF8 gender
            // 0/1/2 (0x0215d06c, 110) of 0x021c34f8's Pokémon; 0xF4 its level after its steps (0x0215d0a4),
            // 0xF5 the levels gained (0x0215d0d4), 0xF6 the fee, 100 x (levels + 1) (0x0215d110)
            u16 dest = Read16(), slot = BwFlex(Read16()), v;
            struct BoxPokemon *m = BwDaycare_Mon(slot);
            u16 sp = GetBoxMonData(m, MON_DATA_SPECIES);
            u8 g;
            switch (op)
            {
            case 0xF2: v = SpeciesToNationalPokedexNum(sp); break;
            case 0xF3: v = GetFormIdFromFormSpeciesId(sp); break;
            case 0xF8: g = GetBoxMonGender(m); v = g == MON_MALE ? 0 : g == MON_FEMALE ? 1 : 2; break;
            case 0xF4: v = BwDaycare_NewLevel(slot); break;
            case 0xF5: v = BwDaycare_LevelGain(slot); break;
            default:   v = BwDaycare_Cost(slot); break;
            }
            BwVarSet(dest, v);
            break;
        }
        case 0xF7: // DayCareCallPokeSelect(-> party slot) (0x0215cf00): the party app (0x0215d2a4, mode 18) as
                   // a sub-event; the script takes a result >= the party count as cancelled (ours 0xFF)
            sVm.partyDest = Read16();
            sVm.battleDest = 0;
            if (sVm.immediate)
                break;
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            ChoosePartyMon();
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_PARTY;
            return TRUE;
        case 0x24D: // (species, form) (0x021af3d8, task 0x021af4e9): the Pokémon's cry once no cry is
        {           // playing (0x02006984); the script doesn't wait for the cry itself
            u16 sp = Species(Read16()), form = BwFlex(Read16());
            if (sp && !sVm.immediate)
                PlayCry_Normal(GetFormSpeciesId(sp, form), 0);
            break;
        }
        case 0x251: // (-> label, mode, slot) (0x0215d14c): the withdraw list's gender sign (BwDaycare_GenderClass)
        {
            u16 dest = Read16(), mode = BwFlex(Read16()), slot = BwFlex(Read16());
            BwVarSet(dest, BwDaycare_GenderClass(mode, slot));
            break;
        }

        // --- in-game trades (piece: the Day Care and in-game trades). Black's trade table: sBwTrades.
        case 0x120: // FieldTradeSavePokemon(slot, record) (0x021b65d8 -> 0x0200e7bc, save block 67): the Pokémon you give
        {
            u16 slot = BwFlex(Read16()), id = BwFlex(Read16());
            struct UnovaTradeRecord *r = BwTradeRecord(id);
            struct Pokemon *mon = &gPlayerParty[slot < PARTY_SIZE ? slot : 0];   // Black: no bound (0x0201ab28)
            if (!r)
                break;
            r->level = GetMonData(mon, MON_DATA_LEVEL);
            // unverified: Black keeps the ability only when param 113 is set (by its use, the hidden-ability flag)
            r->abilityNum = GetMonData(mon, MON_DATA_ABILITY_NUM) == 2 ? 2 : 0xFF;
            r->personality = GetMonData(mon, MON_DATA_PERSONALITY);
            r->otId = GetMonData(mon, MON_DATA_OT_ID);
            GetMonData(mon, MON_DATA_NICKNAME, r->nickname);   // Black: the nickname, or the species name
            r->saved = TRUE;
            break;
        }
        case 0x1BE: // FieldTrade.Start(trade, slot) (0x021b654c -> event 0x021cc390): builds the trade's Pokémon
        {           // (0x021cc098), runs the trade app (overlay 119; ours: our in-game trade scene), puts it in
                    // the slot (0x0201ab48) and registers it (0x0200cfa0 / 0x0200cde0). No evolution step.
            u16 trade = BwFlex(Read16()) & 0xFF, slot = BwFlex(Read16()) & 0xFF;
            if (sVm.immediate || trade >= ARRAY_COUNT(sBwTrades) || slot >= gPlayerPartyCount)
                break;
            BwMakeTradeMon(&sBwTrades[trade], &gEnemyParty[0]);
            gSpecialVar_0x8004 = slot;
            gInGameTradeFromPartnerMon = TRUE;
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            DoInGameTradeScene();
            ScriptContext_Stop();      // FieldCB_ContinueScriptHandleMusic starts it again
            sVm.partyDest = 0xFFFF;
            sVm.wait = BW_WAIT_FIELD;
            return TRUE;
        }

        // --- Black's trainer info extras (piece: the Day Care and in-game trades)
        case 0xE6: { u16 id = BwFlex(Read16()), dest = Read16(); BwVarSet(dest, BwTrainerState(id) & 1); break; }   // (0x0215b104)
        case 0xE7: // ActivateRelocator(id) (0x0215b138 -> 0x0200c2f0): state bit 0 (bit 1 is never set by Black's scripts)
        {
            u16 id = BwFlex(Read16());
            if (id < 4)
                gPokemonStoragePtr->unova.trainerStates |= 1 << (2 * id);
            break;
        }
        case 0xE8: { u16 id = BwFlex(Read16()), dest = Read16(); BwVarSet(dest, BwTrainerState(id) == 3); break; }  // (0x0215b158)
        case 0x11E: // TrainerCardSaveGymVictoryParty(gym) (0x021b5bfc -> 0x0200c2b0): the non-Egg party's species
        {
            u16 gym = BwFlex(Read16()), k, n = 0;
            u16 *list = BwGymParty(gym);
            if (!list)
                break;
            for (k = 0; k < PARTY_SIZE; k++)
                list[k] = 0;
            for (k = 0; k < gPlayerPartyCount; k++)
                if (!GetMonData(&gPlayerParty[k], MON_DATA_IS_EGG))
                    list[n++] = SpeciesToNationalPokedexNum(GetMonData(&gPlayerParty[k], MON_DATA_SPECIES));
            break;
        }
        case 0x11F: // WordSetGymVictoryParty(gym, -> count) (0x021b5c80): buffers 0.. = that gym's winning party
        {
            u16 gym = BwFlex(Read16()), dest = Read16(), k, n = 0;
            u16 *list = BwGymParty(gym);
            for (k = 0; list && k < PARTY_SIZE; k++)
                if (list[k])
                    StringCopy(Buffer(n++), GetSpeciesName(Species(list[k])));
            BwVarSet(dest, n);
            break;
        }

        // --- the Musical (piece: the Pokémon Musical and the C-Gear; Black's save block 42)
        case 0x5D: // WordSetMusicalInfo(byte kind, byte buffer, value) (Black 0x0215d884, kinds 0-8)
        {
            u8 kind = Read8(), b = Read8();
            u16 v = BwFlex(Read16());
            switch (kind)
            {
            case 0: StringCopy(Buffer(b), gText_EmptyString2); break;   // the downloaded show's name (+0x208, 38 chars): none here
            case 1: if (v < BW_PROP_COUNT) StringCopy(Buffer(b), sBwPropNames[v]); break;          // a/0/0/2 file 79, v + 3
            case 8: if (v < BW_PROP_COUNT) StringCopy(Buffer(b), sBwPropNamesArticle[v]); break;   // file 282, v + 3
            case 3: if (v < ARRAY_COUNT(sBwMusicalWords)) StringCopy(Buffer(b), sBwMusicalWords[v]); break;          // file 75, v
            case 4: if (v + 4 < ARRAY_COUNT(sBwMusicalWords)) StringCopy(Buffer(b), sBwMusicalWords[v + 4]); break;  // file 75, v + 4
            case 7: BwMusicalImageWords(); break;                       // buffers 0-2 (b unused)
            default: break;   // 2, 5, 6: names from a show's work (0x02156914, 0x02156a3c, 0x02156ad4): no show runs here
            }
            break;
        }
        case 0x16A: // CMD_16A(fan, byte kind, -> result): a fan's record (Black 0x0215d7d4; entries 0x0200a750)
        {
            static const u8 sFanObj[] = {24, 15, 45, 12, 0};   // kind 0: the fan's object code by its byte 0
            u16 fan = BwFlex(Read16()) & 0xFF;
            u8 kind = Read8();
            u16 dest = Read16();
            u8 *e = gSaveBlock3Ptr->unovaMusicalFans[fan < 10 ? fan : 9];   // unverified: Black doesn't bound it
            switch (kind)
            {
            case 0: if (e[0] <= 4) BwVarSet(dest, sFanObj[e[0]]); break;
            case 1: BwVarSet(dest, fan + 5); break;            // the fan's message
            case 2: BwVarSet(dest, fan + 15); break;
            case 3: BwVarSet(dest, e[1]); break;               // what the fan does: 1 gives a Prop
            case 4: BwVarSet(dest, e[2] | (e[3] << 8)); break;   // that Prop
            }
            break;
        }
        case 0x16B: // CMD_16B(kind, a, b, -> result) (Black 0x0215db38): the show's work and its link
        {
            u16 kind = BwFlex(Read16()), dest;
            BwFlex(Read16());
            BwFlex(Read16());
            dest = Read16();
            // 0 / 1 make and free the Musical's work (0x0215ddc8 / 0x0215de0c: overlays 132 and 112):
            // nothing to keep here. 10-18 set up or wait on a show's work and its wireless link (Black's
            // show, and the link, aren't here: 14, 15, 17 find no work and do nothing; 11's wait ends at
            // once; unverified: 10, 12, 13, 16, 18 - the link's set-up, only on the wireless paths).
            // 19 / 20: is there a show's work (with a link)? 21: 0x0200fb24 (a net state, idle) is 0.
            if (kind == 19 || kind == 20 || kind == 21)
                BwVarSet(dest, 0);
            break;
        }
        case 0x16C: BwPropGive(BwFlex(Read16())); break;           // CMD_16C(prop) (Black 0x0215d864 -> 0x0200a6bc): give a Prop
        case 0x16D: // CMD_16D(fan) (Black 0x0215dadc): the fan's byte 1 := 0 (its gift is given)
        {
            u16 fan = BwFlex(Read16()) & 0xFF;
            if (fan < 10)
                gSaveBlock3Ptr->unovaMusicalFans[fan][1] = 0;
            break;
        }
        case 0x16E: // CMD_16E(-> picked, -> slot) (Black 0x0215db00): the party screen in its Musical mode (25, 0x0215a168)
            // unverified: what mode 25 shows for an egg (ours lets it be picked; Black's scripts then
            // ask 0x169 kind 12 / 11 only before opening it)
            sBwMusicalPickDest[0] = Read16();
            sBwMusicalPickDest[1] = Read16();
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            ChoosePartyMon();
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_MUSICAL_PARTY;
            return TRUE;
        case 0x168: // CMD_168(slot) (Black 0x0215d468): Dress Up (event 0x0215def1 -> proc 0x02172724, overlay 133)
            // not here: Black's Dress Up screen (a/0/4/6, its Props on the slot's Pokémon). It ends as
            // when the player touches OK at once: the save's Dress Up slots stay as they are.
            BwFlex(Read16());
            break;
        // --- the C-Gear (Black's save block 32 byte +39; its bottom screen isn't drawn here)
        case 0x19B: // CMD_19B(on) (Black 0x021b4f1c): the C-Gear is obtained, its power on / off (event 0x02168bbc)
            gSaveBlock3Ptr->unovaCGear = 1;                       // 0x020090d8(save block 32, 1)
            gSaveBlock3Ptr->unovaCGearPower = BwFlex(Read16()) != 0;   // 0x02012158; no wireless to stop or start here
            break;
        case 0x19E: BwCGearWarning(Read16()); break;               // CMD_19E(on): the warning window (Black 0x021d29f0; READ16, not a variable)
        case 0x37: Read16(); break;                               // MsgSetLoadingSpinner
        case 0xA0: break;                                         // BGMWait

        // --- fades: Black's handlers all call one fade with (mode, colour): modes 0/2 in, 1/3 out (0/1 at
        // speed -1, 2/3 at speed 4 - their exact timing is our estimate), colour 0 black, 1 white
        // The field's own fade (FadeScreen, as our fadescreen command): it keeps the weather's palette
        // state in step, so the weather starts after a fade-in and sprite palettes loaded while the
        // screen is dark fade with it (a raw palette fade left the people black after the PC)
        case 0x1AD: case 0x1B2: FadeScreen(FADE_FROM_BLACK, 0); break;  // InBlackQ
        case 0x1AE: FadeScreen(FADE_TO_BLACK, 0); break;                // OutBlackQ
        case 0x1AF: FadeScreen(FADE_FROM_WHITE, 0); break;              // InWhiteQ
        case 0x1B0: FadeScreen(FADE_TO_WHITE, 0); break;                // OutWhiteQ
        case 0x1B5: FadeScreen(FADE_FROM_BLACK, 2); break;              // InBlack
        case 0x1B6: FadeScreen(FADE_TO_BLACK, 2); break;                // OutBlack
        case 0x1B7: FadeScreen(FADE_FROM_WHITE, 2); break;              // InWhite
        case 0x1B8: FadeScreen(FADE_TO_WHITE, 2); break;                // OutWhite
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
            BwVarSet(dest, id < BW_MAP_REPLACE_COUNT && FlagGet(BW_HELPER_FLAG(BW_MAP_REPLACE_FLAG) + id));
            break;
        }
        case 0xDA: // MapReplaceSetEvent(id, on, reload): the room after the battle, and so on
        {
            u16 id = BwFlex(Read16()), on = BwFlex(Read16());
            Read16();
            if (id < BW_MAP_REPLACE_COUNT)
            {
                if (on)
                    FlagSet(BW_HELPER_FLAG(BW_MAP_REPLACE_FLAG) + id);
                else
                    FlagClear(BW_HELPER_FLAG(BW_MAP_REPLACE_FLAG) + id);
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
        // piece "Black's encounters": PhenomenonGetItemID (Black 0x021b5128: VARREF <- 0x021aab48, the
        // item a dust cloud / bridge shadow gave, Black's id; src/wild_encounter.c)
        case 0xBC: BwVarSet(Read16(), BwWild_PhenomenonItem()); break;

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
        case 0x12D: // BMSetVisible(type, x, z, shown): the building on that tile shown or hidden (the page
        {           // keeps it until told otherwise; Driftveil's, Castelia's, the Plasma Frigate's...)
            u16 type = BwFlex(Read16()), x = BwFlex(Read16()), z = BwFlex(Read16()), on = BwFlex(Read16());
            Web3D_PropCommand(5, type, x, z, on != 0);
            break;
        }
        case 0x126: Read16(); Read16(); Read16(); Read16(); break;                       // ChangeMdlID (not yet)
        case 0x125: // PlayHOFMachineSeq (Black 0x021b2ab0): the Hall of Fame machine's balls (BwMachineStep)
            if (!sVm.immediate)
            {
                BwMachineStart(BW_MACHINE_HOF, gPlayerPartyCount);
                sVm.wait = BW_WAIT_MACHINE;
            }
            break;

        case 0xCC: BwVarSet(Read16(), Top()->text); break;      // RTGetTextFile: the running script's text file
        case 0x1EC: // ObjInit.SetNPCGPos(index, dir, x, y, z) (Black 0x0215b2c4 -> 0x02162748): entry `index` of
        {           // the zone's NPC list stands here, unless it's on a rail; y (height): ours are flat
            // (the index -> uid list is Black's own, src/data/bw_zone_events.h; ours moves the object,
            // Black edits the record before the NPCs are made - these run from map-init scripts)
            u16 index = BwFlex(Read16()), dir = BwFlex(Read16()), x = BwFlex(Read16()), z, uid;
            Read16();
            z = BwFlex(Read16());
            uid = BwNpcAt(index);
            if (uid != 0xFFFF && !(uid & BW_NPC_ON_RAIL))
                SetActorPos(uid, x, z, dir, TRUE);
            break;
        }
        case 0x1EB: // ObjInit.SetWarpGPos(index, x, y, z) (Black 0x0215b26c -> 0x02162708): this map's warp `index` moves
        case 0x1EA: // ObjInit.SetBGGPos(index, x, y, z) (Black 0x0215b214 -> 0x02162a74): BG / sign `index` moves
        {           // y (height): ours are flat
            u16 index = BwFlex(Read16()), x = BwFlex(Read16()), z;
            Read16();
            z = BwFlex(Read16());
            if (op == 0x1EB)
                BwMoveWarp(index, x, z);
            else
                BwMoveBg(index, x, z);
            break;
        }

        // --- Black's trainer table (archive 209 file 0): Big Stadium / Small Court trainers by day
        case 0x1F4: break;   // (Black 0x0215F2F0) loads the table: ours is always there
        case 0x1F5: break;   // (Black 0x0215F318) frees it
        case 0x1F3: // (a, npc1, npc2, c) (Black 0x0215F3A4): NPCs npc1 / npc2 get the (a, c) row's trainer, 3000 / 5000 + id
        {
            u16 a = BwFlex(Read16()), npc1 = BwFlex(Read16()), npc2 = BwFlex(Read16()), c = BwFlex(Read16());
            u16 tr = sBwTrainerTable[BwTrainerRow(a, c)][3];
            BwSetNpcScript(npc1, tr + 3000);
            BwSetNpcScript(npc2, tr + 5000);
            break;
        }
        case 0x1F6: // (a, npc, c) (Black 0x0215F33C): NPC npc gets the (a, c) row's trainer (script 3000 + id)
        {
            u16 a = BwFlex(Read16()), npc = BwFlex(Read16()), c = BwFlex(Read16());
            BwSetNpcScript(npc, sBwTrainerTable[BwTrainerRow(a, c)][3] + 3000);
            break;
        }
        case 0x1F7: // (n1, n2, n3, row1, row2, row3) (Black 0x0215F424): three NPCs take those rows' look and trainer
        {
            u16 npc[3], row[3], k;
            for (k = 0; k < 3; k++)
                npc[k] = BwFlex(Read16());
            for (k = 0; k < 3; k++)
                row[k] = BwFlex(Read16());
            for (k = 0; k < 3; k++)            // Black: no bound on the rows
                if (row[k] < BW_TRAINER_TABLE_COUNT)
                    BwSetNpcGfx(npc[k], sBwTrainerTable[row[k]][2]);
            for (k = 0; k < 3; k++)
                if (row[k] < BW_TRAINER_TABLE_COUNT)
                    BwSetNpcScript(npc[k], sBwTrainerTable[row[k]][3] + 3000);
            break;
        }
        case 0x1F8: // (Black 0x0215F4F4): every table trainer can be battled again (clears flag 0x58C + id)
        {
            u32 k;
            for (k = 0; k < BW_TRAINER_TABLE_COUNT; k++)
            {
                u16 id = sBwTrainerTable[k][3], f = BwFlagId(0x58C + id);
                if (f)
                    FlagClear(f);
                if (id < BW_TR_COUNT)          // ours: the trainerbattle scripts' own flag
                    ClearTrainerFlag(BW_TR_START + id);
            }
            break;
        }

        // --- FieldTrade.Check(-> result, trade, slot) (Black 0x021b647c): 0 can trade, 1 an egg,
        // 2 not the species asked for (Black compares species numbers: forms count as the species),
        // 3 not the gender asked for. Trade data: sBwTrades (archive 165).
        case 0x1BF:
        {
            u16 dest = Read16(), trade = BwFlex(Read16()) & 0xFF, slot = BwFlex(Read16()) & 0xFF, r = 0;
            struct Pokemon *mon = &gPlayerParty[slot < PARTY_SIZE ? slot : 0];   // Black: no bound
            if (trade < ARRAY_COUNT(sBwTrades))
            {
                const struct BwTrade *t = &sBwTrades[trade];
                if (GetMonData(mon, MON_DATA_IS_EGG))
                    r = 1;
                else if (SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)) != t->requestedSpecies)
                    r = 2;
                else if (t->requestedGender != 2 && GetMonGender(mon) != BwGender(t->requestedGender))
                    r = 3;
            }
            BwVarSet(dest, r);
            break;
        }

        // --- Black's archive 208: per table, items and the price paid for them (global 10470-10479)
        case 0x20E: // (table, -> any) (Black 0x021B716C): 1 if the bag has one of the table's items
        {
            u16 table = BwFlex(Read16()), dest = Read16(), r = 0;
            u32 i, f;
            if (table < ARRAY_COUNT(sBwArc208File))
            {
                f = sBwArc208File[table];
                for (i = 0; i < sBwArc208[f][1] && !r; i++)
                {
                    u16 it = Item(sBwArc208Rows[sBwArc208[f][0] + i][0] & 0xFFFF);
                    r = it && CheckBagHasItem(it, 1);   // Black 0x02007F68(bag, item, 1)
                }
            }
            BwVarSet(dest, r);
            break;
        }
        case 0x20F: // (item, table, -> price) (Black 0x021B70D8): the item's price, 0 if not listed
        {
            u16 item = BwFlex(Read16()), table = BwFlex(Read16()), dest = Read16();
            u32 v = 0;
            BwArc208Lookup(table, item, &v);
            BwVarSet(dest, v);
            break;
        }
        case 0x249: // (item, table, buffer, digits) (Black 0x021b721c): the item's price -> word buffer
        {
            u16 item = BwFlex(Read16()), table = BwFlex(Read16()), buf = BwFlex(Read16()), digits = BwFlex(Read16());
            u32 v;
            if (BwArc208Lookup(table, item, &v))   // Black 0x0201efa4(.., 0, 1): left-aligned, like WordSetNumber
                ConvertIntToDecimalStringN(Buffer(buf), v, STR_CONV_MODE_LEFT_ALIGN, digits);
            break;
        }
        case 0x24A: // (item, table) (Black 0x021b72cc): you're paid the item's price (Black caps at 9,999,999, ours at MAX_MONEY)
        {
            u16 item = BwFlex(Read16()), table = BwFlex(Read16());
            u32 v;
            if (BwArc208Lookup(table, item, &v))
                AddMoney(&gSaveBlock1Ptr->money, v);
            break;
        }

        // --- (mode, word1, word2, -> same) (Black 0x021D213C): did the player say the set two-word phrase
        // (easy-chat word ids, synonyms allowed: 0x020249B0). Mode 1: 1472 + 1659, mode 2: 1636 + 1719.
        case 0x20C:
        {
            u16 mode = BwFlex(Read16()), w1 = BwFlex(Read16()) & 0x7FF, w2 = BwFlex(Read16()) & 0x7FF;
            u16 dest = Read16();
            if (mode == 1)
                BwVarSet(dest, BwSameWord(1472, w1) && BwSameWord(1659, w2));
            else if (mode == 2)
                BwVarSet(dest, BwSameWord(1636, w1) && BwSameWord(1719, w2));
            else
                BwVarSet(dest, 0);
            break;
        }

        // --- (-> species) (Black 0x021b51bc): one of the species that bite this season in the fishing
        // slots of six zones (sBwFishingPicks, a/1/2/6), picked like Black's 0x02005728 (rand * n >> 32)
        case 0x231:
        {
            u16 dest = Read16();
            u32 s = (GetMonth() - MONTH_JAN) % 4, n = sBwFishingPicks[s].count;   // Black's season: fieldsys+0x1C4
            BwVarSet(dest, n ? sBwFishingPicks[s].species[(u32)(((u64)Random32() * n) >> 32)] : 0);
            break;
        }

        // --- CallPokeNameInput(-> done, party slot, transition): the nickname screen for that Pokémon
        // (Black's handler reads them in that order)
        case 0x105:
        {           // The slot is Black's party with only the gift in it (its starters: slot 0); ours has a team, so
                    // a Pokémon this script just gave is the one named - in the party or the PC
            u16 dest = Read16(), slot = BwFlex(Read16());
            Read16();
            if (sVm.gift)
                slot = sVm.gift == BW_GIFT_PC ? PC_MON_CHOSEN : sVm.gift - 1;
            if ((slot >= gPlayerPartyCount && slot != PC_MON_CHOSEN) || sVm.immediate)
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
        // the screen is src/pw_xtrans.c
        case 0x155:
        {
            u16 id = BwFlex(Read16());
            if (id < BW_COUNT(Calls) && BW_TAB(Calls)[id].strings && *BW_TAB(Calls)[id].count && !sVm.immediate)
            {
                CloseForCall();
                if (PW_StartUnovaCall(FALSE, id, BW_TAB(Calls)[id].strings, *BW_TAB(Calls)[id].count))
                    sVm.wait = BW_WAIT_CALL;
            }
            break;
        }

        // --- the Pokémon Center: BW's healing jingle (SEQ_ME_ASA, our heal fanfare), and wait for it
        case 0x12F: // PokecenPlayHealingSequence(count) (Black 0x021b2adc): the machine's balls (BwMachineStep)
        {
            u16 count = BwFlex(Read16());
            if (sVm.immediate)
            {
                if (!PlayBwFanfare(MUS_BW_ME_ASA))
                    PlayFanfare(MUS_HEAL);
                sVm.wait = BW_WAIT_FANFARE;
                break;
            }
            BwMachineStart(BW_MACHINE_HEAL, count);
            sVm.wait = BW_WAIT_MACHINE;
            break;
        }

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
                count = BwDexCountEx(FlagGet(BW_HELPER_FLAG(BW_NATIONAL_DEX_FLAG)) ? BW_DEX_NATIONAL_CAUGHT : BW_DEX_UNOVA_CAUGHT, FALSE);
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
        case 0x1D0: // PokeDex.GiveNational (Black 0x0215afe0): Unova's own record, and ours goes National
            FlagSet(BW_HELPER_FLAG(BW_NATIONAL_DEX_FLAG));
            FlagSet(FLAG_SYS_POKEDEX_GET);
            EnableNationalPokedex();
            break;
        case 0x1D1: BwVarSet(Read16(), FlagGet(BW_HELPER_FLAG(BW_NATIONAL_DEX_FLAG))); break;   // PokeDex.HasNational (0x0215aff4)
        // PokeDex.SetMode (Black 0x0215b014): Black's dex bits 1..10 := 1; unverified: what they switch in its Pokédex app
        case 0x1D2: FlagSet(BW_HELPER_FLAG(BW_DEX_MODE1_FLAG)); break;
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

        // ---- App screens and communication (the "app screens / link" piece; helpers above Run)
        // --- the Pokémon Center PC (global script 10090)
        case 0x130: // PokecenPCOpen (Black 0x021b2b24 -> sub-event 0x021c96cc): SEQ_SE_PC_ON and the PC's clip 0;
            // once that sound has ended, SEQ_SE_PC_LOGIN and clip 1 (0x0218c69c mode 2: unverified that it loops)
            if (sVm.immediate)
                break;
            if (!sBwPcStage)
            {
                PlayBwSE(1371, 0);
                PokecenPCAnim(1, 0);
                sBwPcStage = 1;
                f->pc -= 2;                   // this command again when the sound has ended
                sVm.wait = BW_WAIT_SE;
            }
            else
            {
                sBwPcStage = 0;
                PlayBwSE(1372, 0);
                PokecenPCAnim(4, 1);
            }
            break;
        case 0x131: // PokecenPCIdle (Black 0x021b2b5c -> 0x021c97b8): the PC's clip 1 again, as Open leaves it
            if (!sVm.immediate)
                PokecenPCAnim(4, 1);
            break;
        case 0x132: // PokecenPCClose(mode) (Black 0x021b2b94 -> 0x021c9854): clip 2; mode 0 also plays
        {           // SEQ_SE_PC_LOGOFF and waits for it (mode 1: the player left an app with its close button)
            u16 mode = BwFlex(Read16());
            if (sVm.immediate)
                break;
            if (mode == 0)
            {
                PlayBwSE(1373, 0);
                sVm.wait = BW_WAIT_SE;
            }
            PokecenPCAnim(1, 2);
            break;
        }
        case 0x14F: // CallPC(-> result, mode) (Black 0x021b4d60): the box app (overlay 0xAA, 0x021ef78c) in mode
        {           // 0 deposit, 1 withdraw, 2 move Pokémon, 3 move items, 4 Battle Box; ours: our boxes in that mode
            u16 dest = Read16(), mode = BwFlex(Read16());
            BwVarSet(dest, 0);
            if (mode > 3 || sVm.immediate)    // the Battle Box (save block of its own): ours has none, no screen
                break;
            sBwAppDest[0] = dest;
            WaitForBwApp(BW_APP_PC);
            OpenPokeStorageFromScript(mode, CB2_BwAppReturn);
            return TRUE;
        }
        case 0x150: // CallMailbox(-> result) (Black 0x0215c7e0): the mailbox app (overlay 0x88); 0x0215c7c5 writes 1
            // if it was left for good, 0 if back. Ours has no mailbox screen of its own (our mailbox is the
            // player's PC's field menu): not shown, and 0 - the app's back path - so the PC's menu comes back
            BwVarSet(Read16(), 0);
            break;
        case 0x14D: // CallRecordSystem(mode, -> result) (Black 0x021b4fb0 -> event 0x021c5c09): the Hall of Fame
        {           // records app (overlay 0xAB), mode 0 first clear, 1 Hall of Fame; 1 if left for good (SEQ_SE_CLOSE1,
            // 0x021dd080), 0 back (0x021dd09a). Ours keeps no Unova records (0x156 isn't played): not shown, 0
            u16 dest;
            BwFlex(Read16());
            dest = Read16();
            BwVarSet(dest, 0);
            break;
        }
        case 0x244: // (-> result) (Black 0x021b5008 -> task 0x021d310d): the Help app (overlay 0xE1); result = its exit
            // value != 0, which it sets to 1 (back to the PC's menu) when it opens (0x021b95d0). Ours has no
            // Help screen: not shown, and that 1
            BwVarSet(Read16(), 1);
            break;

        // --- the bag
        case 0x14E: // CallBag(mode, -> a, -> b) (Black 0x0215c72c): mode 0 the bag to sell (bag mode 4, the shop's
        {           // Sell), 1 to choose an item to hand over (bag mode 5); 0x0215c701 writes a (left for good) and b
            // (the item). Ours: our bag selling, or choosing an item (the Favor Lady's "give"), then a = 0
            u16 mode = BwFlex(Read16()), a = Read16(), b = Read16();
            if (mode > 1 || sVm.immediate)    // unverified: bag mode 0 (Black's other modes): no script uses it
                break;
            sBwAppDest[0] = a;
            sBwAppDest[1] = b;
            gSpecialVar_Result = FALSE;
            gSpecialVar_ItemId = ITEM_NONE;
            WaitForBwApp(mode == 0 ? BW_APP_BAG_SELL : BW_APP_BAG_CHOOSE);
            SetMainCallback2(CB2_BwOpenBag);
            return TRUE;
        }

        // --- passwords (distribution events)
        case 0x1ED: // (mode, -> a, -> b, -> c) (Black 0x02166d30, event 0x02166e51): the word-entry app for a secret
        {           // password (Castelia, the Gear Station, Icirrus); c = 0 before it opens. Ours has no such app:
            // not shown, so c stays 0 - Black's "didn't enter one" (the scripts then say you don't remember it)
            u16 c;
            BwFlex(Read16());
            Read16();
            Read16();
            c = Read16();
            BwVarSet(c, 0);
            break;
        }

        // --- distributions: the Mystery Gift deliveryman (global 10395-10399) and the Dream Remnants of the
        // Pokémon Global Link (10390-10394). This game receives neither, so their records are empty.
        case 0x1EE: // (mode, -> out) (Black 0x021b6bdc): the deliveryman's 12 gift records (0x0200a300); with none,
        {           // the first gift's kind is 0 (0x021b7864), equal to entry 0 of 0x021d9970 (0), so the handler goes on
            u16 mode = BwFlex(Read16()), dest = Read16(), uid = 0;
            if (mode == 0)
                BwVarSet(dest, 0);                                   // a gift waiting: kind != 0
            else if (mode == 5)
                BwVarSet(dest, BwFindObjCode(BW_OBJ_DELIVERYMAN, FALSE, &uid) ? uid : 0);   // 0x021b6de4
            else if (mode == 6)
                BwVarSet(dest, BwFindObjCode(BW_OBJ_DELIVERYMAN, TRUE, &uid));           // 0x021b6e0c: he's on the field
            // modes 1-4 and 7 hand over the gift found: the scripts only reach them when mode 0 said there is one
            break;
        }
        case 0x1EF: // (mode, -> out) (Black 0x0215e1c0): the Dream Remnants, save block 35's 20 slots, n = those in use;
        {           // ours has none (n = 0)
            u16 mode = BwFlex(Read16()), dest = Read16();
            if (mode == 0 || mode == 1)
                BwVarSet(dest, 0);   // 0: n > 0; 1: 0x021b76f8(...) < n (unverified: that it can't be negative)
            // modes 2-5 give the remnants out: only reached when mode 0 said there are some
            break;
        }

        // --- Nintendo Wi-Fi Connection and the wireless: this game has no connection, so these behave as
        // Black does with its comms idle and no Wi-Fi data. Black's online apps (they connect inside the app
        // and fail there with its own error screens) are not run; the scripts carry on as when they close.
        case 0x13A: BwVarSet(Read16(), 0); break;       // (Black 0x021b4bec -> 0x021896f4): the comm state; idle, no network (0x0200fb24 = 0) -> 0
        case 0x15F: BwVarSet(Read16(), 0); break;       // (Black 0x021b4c14 -> 0x02009ce4): Wi-Fi connection data present: none -> 0
        case 0x161: case 0x162: case 0x166: break;      // Wi-Fi Club / GTS / GTS Negotiations apps (Black 0x021b4c54, 0x021b4c98, 0x021b4cdc -> 0x020124ac)
        case 0x164: BwFlex(Read16()); BwFlex(Read16()); break;   // Random Matchup app (Black 0x0215cc4c)
        case 0x165: BwFlex(Read16()); break;                     // Battle Videos / Musical Photos app (Black 0x0215cce8)
        case 0xC3: break;                               // MapChangeUnionRoom (Black 0x021afecc -> event 0x021850a8): no Union Room here

#define BW_CMDS_CASES
#include "bw_cmds_parts.inc"
#undef BW_CMDS_CASES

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
    if (sVm.reserved && BW_TAB(Zones)[sVm.zone].scripts)
    {
        u16 r = sVm.reserved;
        sVm.reserved = 0;
        sVm.sp = 0;
        BW_TRACE("[bw] reserved: zone %d script %d", sVm.zone, r);
        if (PushScript(r, BW_TAB(Zones)[sVm.zone].scripts, BW_TAB(Zones)[sVm.zone].text, FALSE))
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
EWRAM_DATA u16 gBwDebugDemo = 0;    // the test harness: a 3D cutscene to play before the next scene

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

static bool32 StartScript(u16 zone, u16 scrid, bool32 immediate)
{
    BwVmClear();
    sVm.gift = 0;
    if (zone >= BW_COUNT(Zones))
        return FALSE;
    sVm.zone = zone;
    sVm.immediate = immediate;
    // BW's trainer-name text code shows word buffer 0; a scene whose filling command we skip (Black 2's
    // area commands: Aspertia's "Hi, {name}!") would show nothing - so it starts as the player's name
    if (!immediate)
        StringCopy(gStringVar1, gSaveBlock2Ptr->playerName);
    BW_TRACE("[bw] start zone %d script %d%s", zone, scrid, immediate ? " (load)" : "");
    if (!immediate)
        SpawnCompanionsHere();
    if (!PushScript(scrid, BW_TAB(Zones)[zone].scripts, BW_TAB(Zones)[zone].text, FALSE))
        return FALSE;
    if (!immediate && gBwIntroDemoPending)
        StartIntroDemo();
    else if (!immediate && gBwDebugDemo)
    {
        u32 i;
        for (i = 0; i < BW_COUNT(DemoFrames); i++)
        {
            if (BW_TAB(DemoFrames)[i][0] == gBwDebugDemo)
            {
                sVm.demoFrames = BW_TAB(DemoFrames)[i][1];
                sVm.demoWaited = 0;
                Web3D_PlayDemo(gBwDebugDemo);
                sVm.wait = BW_WAIT_DEMO;
            }
        }
        gBwDebugDemo = 0;
    }
    return TRUE;
}

static bool32 Start(struct ScriptContext *ctx, bool32 immediate)
{
    u16 zone = ScriptReadHalfword(ctx);
    return StartScript(zone, ScriptReadHalfword(ctx), immediate);
}

// Talking to Black 2's companion (command 0x250): its talk script, run in the zone you're in
void Script_BwFollowerTalk(struct ScriptContext *ctx)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    u16 scrid = VarGet(VAR_PW_UNOVA2_FOLLOWER);
    if (!m || scrid == 0 || scrid == 0xFFFF || !StartScript(m->zone, scrid, FALSE))
        return;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
}

// Talking to an actor a Black 2 command made talkable (BwScript_ActorTalkScript): its script, in the zone you're in
void Script_BwActorTalk(struct ScriptContext *ctx)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    if (!m || !sActorTalkScript || !StartScript(m->zone, sActorTalkScript, FALSE))
        return;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
}

// field_control_avatar.c: a step in Unova - later Unova's grottoes (bw_cmds_f.inc)
void BwScript_B2Step(void)
{
    if (BW_B2)
        B2GrottoStep();
}

// bwscript <zone>, <script id>: runs BW script `id` of BW zone `zone` (asm/macros/event.inc). The PWT
// lobby's two receptionists (zone 192, scripts 10655 / 10657) run our desk scripts instead (bw_cmds_g.inc)
void Script_BwScript(struct ScriptContext *ctx)
{
    const u8 *pc = ctx->scriptPtr;
    u16 zone = T1_READ_16(pc), scrid = T1_READ_16(pc + 2);
    if (BW_B2 && zone == 192 && (scrid == 10655 || scrid == 10657))
    {
        ScriptJump(ctx, scrid == 10655 ? PW_Unova2_EventScript_PwtLeft : PW_Unova2_EventScript_PwtRight);
        return;
    }
    // Join Avenue (bw_cmds_h.inc): its intro (the trigger, 3), its empty lots (10696), the office's people
    if (BW_B2 && zone == 490 && (scrid == 3 || scrid == 10696))
    {
        ScriptJump(ctx, scrid == 3 ? PW_Unova2_EventScript_JoinIntro : PW_Unova2_EventScript_JoinLot);
        return;
    }
    // Pokéstar Studios (bw_cmds_i.inc): the soundstage desk, the theater's reception
    if (BW_B2 && ((zone == 568 && scrid == 10817) || (zone == 574 && scrid == 10865)))
    {
        ScriptJump(ctx, zone == 568 ? PW_Unova2_EventScript_StarDesk : PW_Unova2_EventScript_StarTheater);
        return;
    }
    if (BW_B2 && zone == 491 && (scrid == 2 || scrid == 2000))
    {
        ScriptJump(ctx, PW_Unova2_EventScript_JoinOffice);
        return;
    }
    // N's dragon (B2NDragon): ask first; the choice comes back here with sNDragonChoice set
    if (BW_B2 && zone == 213 && scrid == 3 && sNDragonChoice == N_DRAGON_ASK)
    {
        ScriptJump(ctx, PW_Unova2_EventScript_NDragon);
        return;
    }
    if (BW_B2 && zone == 213 && scrid == 3 && sNDragonChoice == N_DRAGON_BATTLE)
        sNDragonChoice = N_DRAGON_ASK;
    if (!Start(ctx, FALSE))
        return;
    SetupNativeScript(ctx, BwScript_Native);
    ctx->waitAfterCallNative = TRUE;
}

// A script suspended while its map change loads the new map (BwMapChange): the new map's on-load
// scripts run with a VM of their own and the suspended one is put back afterwards (Black runs them
// in their own script work; its temporary variables 0x8000+ are the suspended script's too).
static EWRAM_DATA typeof(sVm) sBwSuspendedVm = {0};
static EWRAM_DATA u8 sBwSuspendedWords[BW_WORDS][BW_WORD_SIZE] = {0};

// bwscript_init: the same, run to its end right away (a map's on-load scripts).
void Script_BwScriptInit(struct ScriptContext *ctx)
{
    u32 rounds = 0;
    bool32 suspended = sVm.depth != 0;
    if (suspended)
        memcpy(&sBwSuspendedVm, &sVm, sizeof(sVm));
        memcpy(sBwSuspendedWords, sBwWords, sizeof(sBwWords));
    // Black's on-load scripts always finish in their frame. One that keeps going here (waiting on
    // something that can't change while no frame passes) would hang the game: report and stop it.
    if (Start(ctx, TRUE))
    {
        while (Run())
        {
            if (++rounds > 1000)
            {
#ifdef PLATFORM_WEB
                emscripten_log(1, "[ref] runaway on-load script: zone %d depth %d pc %u wait %d", sVm.zone, sVm.depth,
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
        memcpy(sBwWords, sBwSuspendedWords, sizeof(sBwWords));
}

// Black's zone init scripts of tag 3 run when the field is made again on the zone it is in - back from
// a battle or an app, a continued game - and not when the zone is entered (tags 2 and 4: Black's
// traces through the Pokémon Centers' doors and MapChangeFake; tools/pokemon_world/import_bw.py).
// Ours: the map's on-resume script, which our field also runs right after the transition of a warp or
// a walk over a connection (overworld.c): those it skips.
static EWRAM_DATA bool8 sBwJustEntered = FALSE;

// bwscript_reload: as bwscript_init, for a tag 3 script
void Script_BwScriptReload(struct ScriptContext *ctx)
{
    if (sBwJustEntered)
    {
        ScriptReadHalfword(ctx);
        ScriptReadHalfword(ctx);
        return;
    }
    Script_BwScriptInit(ctx);
}

// overworld.c: the map's characters and the player are made - what the on-load scripts did to them now
void BwScript_OnFieldReady(void)
{
    u32 i;
    if (!sBwObjectsPending)
        return;
    sBwObjectsPending = FALSE;
    for (i = 0; i < sBwPendingCount; i++)
    {
        switch (sBwPending[i].kind)
        {
        case BW_PENDING_NEW:
            NewActor(sBwPending[i].x, sBwPending[i].z, sBwPending[i].dir, sBwPending[i].a, sBwPending[i].obj);
            break;
        case BW_PENDING_POS:
            SetActorPos(sBwPending[i].a, sBwPending[i].x, sBwPending[i].z, sBwPending[i].dir, sBwPending[i].flag);
            break;
        case BW_PENDING_HIDE_PLAYER:
            gObjectEvents[gPlayerAvatar.objectEventId].invisible = sBwPending[i].flag;
            break;
        }
    }
    sBwPendingCount = 0;
}

// script.c RunOnResumeMapScript, after the map's on-resume script
void BwScript_OnResumeMap(void)
{
    sBwJustEntered = FALSE;
}

#include "data/bw_start_flags.h"
#include "data/bw_season_music.h"   // sBwSeasonMusic: spring, summer, autumn, winter (bw/music.py)
#include "data/b2_season_music.h"   // sB2SeasonMusic: Black 2's

// A Unova song with seasonal versions -> this month's (BW's seasons: Jan/May/Sep spring, and so on).
u16 BwSeasonMusic(u16 song)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sBwSeasonMusic); i++)
    {
        if (sBwSeasonMusic[i][0] == song)
            return sBwSeasonMusic[i][(GetMonth() - MONTH_JAN) % 4];
    }
    for (i = 0; i < ARRAY_COUNT(sB2SeasonMusic); i++)
    {
        if (sB2SeasonMusic[i][0] == song)
            return sB2SeasonMusic[i][(GetMonth() - MONTH_JAN) % 4];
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
    sBwJustEntered = TRUE;      // the on-resume that follows skips the tag 3 scripts (Script_BwScriptReload)
    // walking over a map connection keeps the objects (a scene's characters stay with you, as in
    // Black's seamless field); a warp starts the map afresh
    if (!gBwCameraTransition)
    {
        memset(sDynActors, 0, sizeof(sDynActors));
        memset(sActorTalk, 0, sizeof(sActorTalk));
        memset(sMoveOwner, 0, sizeof(sMoveOwner));
        sCompanionsSpawned = FALSE;
        sBwMovedCount = 0;          // 0x1EA / 0x1EB's moves: Black reloads the zone's records
    }
    if (GetRegionForSectionId(gMapHeader.regionMapSectionId) != REGION_UNOVA)
        memset(sCompanions, 0, sizeof(sCompanions));   // ActorNew's actors belong to the map they were added on
    if (GetRegionForSectionId(gMapHeader.regionMapSectionId) != REGION_UNOVA)
        return;
    BwMusicalInit();   // Black sets up its Musical save block with a new game (0x0200a544); older saves here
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
    BwScript_InitUnovaStory();
}

// Black's new game, the first time the player is in Unova (also run first by a visitor's arrival,
// src/pw_visitor.c, which then counts Black's opening as done)
void BwScript_InitUnovaStory(void)
{
    u32 i;
    if (FlagGet(FLAG_UNOVA_INITIALIZED))
        return;
    FlagSet(FLAG_UNOVA_START + BW_START_FLAGS_FIXED_FLAG);
    for (i = 0; i < ARRAY_COUNT(sBwStartFlags); i++)
        FlagSet(FLAG_UNOVA_START + sBwStartFlags[i]);
    for (i = 0; i < ARRAY_COUNT(sBwStartVars); i++)
        BwVarSet(sBwStartVars[i][0], sBwStartVars[i][1]);
    memset(&gPokemonStoragePtr->unova, 0, sizeof(gPokemonStoragePtr->unova));   // Day Care / trade piece: a new game's
    FlagSet(FLAG_UNOVA_INITIALIZED);
}

// On every map load for a visitor (src/pw_visitor.c PW_UpdateVisitor): Juniper's catching lesson on Route 1
// (Black flag 508) and the hero's mom running after them on Route 2 with Running Shoes (0x407D) are for a
// new Trainer from Nuvema. 0x407C = 1 leaves the end of Route 1 to Juniper's call (PW_EventScript_VisitorJuniperCall).
void BwScript_VisitorOpeningDone(void)
{
    if (!FlagGet(FLAG_UNOVA_START + 508))
    {
        FlagSet(FLAG_UNOVA_START + 508);
        FlagSet(FLAG_UNOVA_START + 515);   // Cheren and Bianca, waiting at the end of Route 1
        BwVarSet(0x407C, BwVarGet(0x407A) < 3 ? 1 : 2);
    }
    // 333 is the hero's mom's line right after Looker's visit; an earlier version set it on arrival
    if (BwVarGet(0x400F) == 333 && !FlagGet(FLAG_PW_UNOVA_CLEAR))
        BwVarSet(0x400F, 0);
    if (BwVarGet(0x407D) == 0)
    {
        BwVarSet(0x407D, 1);
        FlagSet(FLAG_UNOVA_START + 0x963);
        FlagSet(FLAG_SYS_B_DASH);
    }
}

// A visitor's Unova: Black's opening in Nuvema (the player's house, Bianca's house, Juniper's lab and
// her Route 1 lesson) counted as done, with the flags and work values those scenes leave (traced from
// Black's scripts: zones 389-392, 396, 317). Juniper stays in her lab for the visitor scene.
void BwScript_SkipUnovaOpening(void)
{
    static const u16 sSet[] = {505, 506, 507, 513, 514, 515, 535, 679, 736, 2402, 2434};
    static const u16 sClear[] = {501, 512, 2430};
    static const u16 sVars[][2] = {{0x4081, 2}, {0x4085, 3}, {0x407F, 2}, {0x4080, 5}, {0x4078, 1},
                                   {0x4079, 1}, {0x407C, 1}};
    u32 i;
    BwScript_InitUnovaStory();
    for (i = 0; i < ARRAY_COUNT(sSet); i++)
        FlagSet(FLAG_UNOVA_START + sSet[i]);
    for (i = 0; i < ARRAY_COUNT(sClear); i++)
        FlagClear(FLAG_UNOVA_START + sClear[i]);
    for (i = 0; i < ARRAY_COUNT(sVars); i++)
        if (BwVarGet(sVars[i][0]) < sVars[i][1])
            BwVarSet(sVars[i][0], sVars[i][1]);
    // and Juniper's tour of Accumula's Pokémon Center (scripts 397:8, 398:1, 398:7): she's back in her lab,
    // and Team Plasma gathers for its speech as the visitor next steps into Accumula (397:13, 397:14)
    if (BwVarGet(0x407A) == 0)
    {
        static const u16 sTourSet[] = {0x1FF, 0x208, 0x209, 0x27E};
        static const u16 sTourClear[] = {0x1F9, 0x20A, 0x20B, 0x20C, 0x20D, 0x210, 0x27D, 0x2A3};
        for (i = 0; i < ARRAY_COUNT(sTourSet); i++)
            FlagSet(FLAG_UNOVA_START + sTourSet[i]);
        for (i = 0; i < ARRAY_COUNT(sTourClear); i++)
            FlagClear(FLAG_UNOVA_START + sTourClear[i]);
        BwVarSet(0x407A, 1);
        BwVarSet(0x407B, 3);
    }
}

// ---- piece "Black's rail system": what src/bw_rail.c needs from the interpreter ----------------

u16 BwScript_CurrentZone(void)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    return m ? m->zone : 0xFFFF;
}

// field-data piece: Black's fly-from flag (zone header +0x1E bit 13, accessor 0x02013c40). Its only
// reader, 0x0215e908, sets the field-move context bits 4 (Fly) and 6 (Teleport); the field moves' checks
// (table 0x021711fc, 0x0215f104) allow those moves only with their bit set. -1: not a Unova map.
s32 BwScript_ZoneAllowsFly(void)
{
    u16 zone = BwScript_CurrentZone();
    if (zone == 0xFFFF || zone / 8 >= BW_COUNT(ZoneFlyFrom))
        return -1;
    return (BW_TAB(ZoneFlyFrom)[zone / 8] >> (zone % 8)) & 1;
}

// field-data piece: Black's weather ids -> ours. Black has 15 (0x021d8868: effect, overlay per id). Their
// kinds follow from the overlay each shares and the calendar: 2 (overlay 26, the year's wet days) rain;
// 6 / 7 (overlay 26) the roaming Tornadus/Thundurus storm; 1, 4, 5, 8 (overlay 25, only in winter months)
// snow; 3, 12 (overlay 27, Route 4 and the Desert Resort all year) sandstorm; 9 (overlay 28, Giant Chasm,
// Routes 14-15, P2 Laboratory) fog. Which snow / sand strength each is is not read from their overlays.
static const u8 sBwWeatherToOurs[] =
{
    [0] = WEATHER_NONE,
    [1] = WEATHER_SNOW,
    [2] = WEATHER_RAIN,
    [3] = WEATHER_SANDSTORM,
    [4] = WEATHER_SNOW_HEAVY,
    [5] = WEATHER_SNOW_LIGHT,
    [6] = WEATHER_RAIN_THUNDERSTORM,
    [7] = WEATHER_RAIN_THUNDERSTORM,
    [8] = WEATHER_BLIZZARD,
    [9] = WEATHER_FOG_HORIZONTAL,
    [12] = WEATHER_SANDSTORM,
    // 10, 11, 13, 14: the Entralink copies of the towns (0x0202c8b8), not converted
};

// Black's day part now (0 morning, 1 day, 2 evening, 3 night, 4 late night): the byte table 0x0209df24
// [season][hour] (0x021690b4)
u8 BwScript_DayPart(void)
{
    static const u8 sBwDayParts[4][24] = {
        {4,4,4,4,4,0,0,0,0,0,1,1,1,1,1,1,1,2,2,2,3,3,3,3},
        {4,4,4,4,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,2,2,3,3,3},
        {4,4,4,4,4,4,0,0,0,0,1,1,1,1,1,1,1,2,2,2,3,3,3,3},
        {4,4,4,4,4,4,4,0,0,0,0,1,1,1,1,1,1,2,2,3,3,3,3,3},
    };
    RtcCalcLocalTime();
    return sBwDayParts[(GetMonth() - MONTH_JAN) % 4][gLocalTime.hours % 24];
}

// Black's field weather for the zone you are in (0x0202c794), as far as it is converted:
// 0x0202c934: Route 7 (zone 337) with flag 0x96F set: 7 in Black;
// 0x021647e8: the zone's day in the calendar (a/0/9/7) when it has one (Black uses it while the saved
// season, 0x02012984, is the current one, 0x0202e888 - ours is always the current one);
// else the zone header's weather (the map's own, in map.json). -1: not a Unova map or no calendar.
// First (Black's order): the roamers' storms (0x0215e6a8: src/roamer.c UnovaRoamerWeather). Not converted:
// the Entralink towns (0x0202c8b8). After Route 7: Routes 14 / 15 (zones 374 / 378, 0x02014044) are
// clear (weather 0) on the DS owner's birthday (0x0202c970: today against OS_GetOwnerInfo's, 0x0202eb60);
// ours is the player's birthday, given after choosing the character (PW_GetBirthday).
s32 BwScript_ZoneWeather(void)
{
    static const u8 sMonthDays[] = {0, 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};   // 0x02171c20
    u16 zone = BwScript_CurrentZone();
    u32 i, day, month;
    if (zone == 0xFFFF)
        return -1;
    i = UnovaRoamerWeather(zone);
    if (i != (u32)-1)
        return sBwWeatherToOurs[i];
    if (!BW_B2 && zone == 337 && BwFlagGet(0x96F))
        return sBwWeatherToOurs[7];
    if (!BW_B2 && (zone == 374 || zone == 378))
    {
        u8 bm, bd;
        if (PW_GetBirthday(&bm, &bd) && bm == GetMonth() - MONTH_JAN + 1 && bd == GetDay())
            return sBwWeatherToOurs[0];
    }
    for (i = 0; i < BW_COUNT(WeatherZones); i++)
    {
        if (BW_TAB(WeatherZones)[i][0] != zone)
            continue;
        month = GetMonth() - MONTH_JAN + 1;     // 1..12
        day = GetDay();
        if (month < 1 || month > 12 || day < 1)
            return -1;
        {
            u32 k, index = day - 1, w;
            for (k = 0; k < month; k++)
                index += sMonthDays[k];
            if (index >= 366 || BW_TAB(WeatherZones)[i][1] + index >= BW_COUNT(WeatherDays))
                return -1;
            w = BW_TAB(WeatherDays)[BW_TAB(WeatherZones)[i][1] + index];
            return w < ARRAY_COUNT(sBwWeatherToOurs) ? sBwWeatherToOurs[w] : WEATHER_NONE;
        }
    }
    return -1;
}

void BwScript_ZoneOrigin(s16 *x, s16 *y)
{
    const struct BwZoneMap *m = CurrentZoneMap();
    *x = m ? m->x : 0;
    *y = m ? m->y : 0;
}

u8 BwScript_LocalIdOfActor(u16 actor)
{
    return LocalIdOf(actor);
}

s32 BwScript_WarpEventOf(u16 bwWarp)
{
    const struct BwMapEvents *ev = BwMapEventsHere();
    if (!ev || !ev->warp || bwWarp >= ev->warpCount || ev->warp[bwWarp][0] == 0xFF)
        return -1;
    return ev->warp[bwWarp][0];
}

s32 BwScript_BwWarpOfEvent(s32 warpEvent)
{
    const struct BwMapEvents *ev = BwMapEventsHere();
    u32 i;
    if (!ev || !ev->warp || warpEvent < 0)
        return -1;
    for (i = 0; i < ev->warpCount; i++)
        if (ev->warp[i][0] != 0xFF && warpEvent >= ev->warp[i][0] && warpEvent < ev->warp[i][0] + ev->warp[i][1])
            return i;
    return -1;
}

u16 BwScript_Song(u16 bwSound)
{
    return BwEngineSong(bwSound);
}

u16 BwScript_VarGet(u16 id)
{
    return BwVarGet(id);
}

// tests (src/pw_calls.c): one of Unova's calls
bool32 PW_DebugUnovaCall(bool32 black2, u32 id)
{
    u32 count;
    const u8 *const *lines;

    if (black2)
    {
        lines = PW_B2CallLines(id, &count);
        return PW_StartUnovaCall(TRUE, id, lines, count);
    }
    if (id >= BW_COUNT(Calls))
        return FALSE;
    return PW_StartUnovaCall(FALSE, id, BW_TAB(Calls)[id].strings, *BW_TAB(Calls)[id].count);
}
