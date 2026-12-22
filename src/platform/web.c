// Pokémon World web build: runs the game in the browser.
//
// The game runs its normal main loop (AgbMain). Once per frame it calls
// VBlankIntrWait(); here that draws the frame, runs the V-blank interrupt, saves if
// needed and then hands control back to the browser until the next frame is due
// (Emscripten's Asyncify turns the wait into a pause instead of a busy loop).
//
// Video: src/platform/gba_fast_draw.c renders the GBA picture into a buffer that the
// page copies onto a canvas (in Unova on top of the 3D map, src/platform/web3d.c). Sound: the V-blank interrupt runs the sound driver, which mixes
// one frame of sound (src/platform/sound_mixer.c); that goes to the page, which plays it
// through Web Audio. Input comes from the keyboard or on-screen buttons
// (platform/web/pokeworld.js). Saves are kept in the browser (localStorage).

#ifdef PLATFORM_WEB

#include <emscripten.h>
#include <string.h>
#include "global.h"
#include "pokemon_storage_system.h"
#include "shadow_pokemon.h"
#include "coins.h"
#include "money.h"
#include "main.h"
#include "siirtc.h"
#include "platform/dma.h"
#include "platform/framedraw.h"
#include "platform/sound.h"
#include "platform/web3d.h"
#include "platform/nds_music.h"

extern IntrFunc gIntrTable[];
extern unsigned char gPlatformFlash[];
void AgbMain(void);

#include "save.h"
#include "save_upgrade.h"
#define FLASH_SIZE 0x4D000   // 77 save sectors (include/save.h); saves of 0x20000 are the old layout,
                             // of 0x22000-0x26000 from before the Shadow/Purify Chamber/extra/Black 2/Pokéstar sectors (read as they are),
                             // and anything under 0x2A000 has 64 object templates (converted: UpgradeSaveObjectTemplates);
                             // 0x2A000 is from before the bigger Bag and PC (src/pw_bag_save.c)
#define TEMPLATES_FLASH_SIZE 0x2A000
STATIC_ASSERT(FLASH_SIZE == SECTORS_COUNT * 0x1000, FlashSizeMatchesSectors);


static u16 sGbaFrame[DISPLAY_WIDTH * DISPLAY_HEIGHT];
static u32 sRgbaFrame[DISPLAY_WIDTH * DISPLAY_HEIGHT];
static u16 sKeys;
static bool32 sSaveDirty;
static u32 sFramesSinceSaveWrite;

// --- JavaScript side (platform/web/pokeworld.js)

EM_ASYNC_JS(void, Web_WaitForNextFrame, (void), {
    await Module.pwWaitForNextFrame();
});

EM_JS(void, Web_PresentFrame, (const void *rgba), {
    Module.pwPresentFrame(rgba);
});

// returns how many bytes the stored save had (0: none)
EM_JS(int, Web_LoadSave, (void *dest, int size), {
    return Module.pwLoadSave(dest, size) | 0;
});

EM_JS(void, Web_StoreSave, (const void *src, int size), {
    Module.pwStoreSave(src, size);
});

// One V-blank's worth of sound (stereo float samples, interleaved).
EM_JS(void, Web_QueueAudio, (const float *samples, int count, int rate), {
    Module.pwQueueAudio && Module.pwQueueAudio(samples, count, rate);
});

// Recorded music: which track the BGM player is on (1-based, 0: none) and its volume (0-64; -1: paused
// under a fanfare, to go on from where it was)
EM_JS(void, Web_MusicStream, (int track, int volume), {
    Module.pwMusicStream && Module.pwMusicStream(track, volume);
});

EM_JS(void, Web_Reload, (void), {
    Module.pwReload();
});

EM_JS(void, Web_GetDate, (int *out), {
    var d = new Date();
    HEAP32[(out >> 2) + 0] = d.getFullYear();
    HEAP32[(out >> 2) + 1] = d.getMonth() + 1;
    HEAP32[(out >> 2) + 2] = d.getDate();
    HEAP32[(out >> 2) + 3] = d.getDay();
    HEAP32[(out >> 2) + 4] = d.getHours();
    HEAP32[(out >> 2) + 5] = d.getMinutes();
    HEAP32[(out >> 2) + 6] = d.getSeconds();
});

// Called by the page.
EMSCRIPTEN_KEEPALIVE void Web_SetKeys(int keys)
{
    sKeys = keys & KEYS_MASK;
}

EMSCRIPTEN_KEEPALIVE void *Web_GetFramebuffer(void)
{
    return sRgbaFrame;
}

// Debugging: print what the game is doing (main callbacks and running tasks).
// Function pointers print as table indices; tools/web/wasm_where.py --table names them.
#include "task.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugDump(void)
{
    u32 i;
    printf("callback1=%u callback2=%u vblank=%u state=%u\n", (u32)(uintptr_t)gMain.callback1,
           (u32)(uintptr_t)gMain.callback2, (u32)(uintptr_t)gMain.vblankCallback, gMain.state);
    for (i = 0; i < NUM_TASKS; i++)
        if (gTasks[i].isActive)
            printf("task %u: func=%u data0=%d data1=%d\n", i, (u32)(uintptr_t)gTasks[i].func, gTasks[i].data[0], gTasks[i].data[1]);
}

// Debugging: where the hardware memory is, so the page's console can look at it
// (Module.HEAPU8 at these addresses): IO registers, palette, VRAM, OAM, gMain, gTasks.
EMSCRIPTEN_KEEPALIVE const u32 *Web_DebugAddresses(void)
{
    extern unsigned char gPlatformIoRegs[], gPlatformPltt[], gPlatformVram[], gPlatformOam[];
    static u32 sAddrs[6];
    sAddrs[0] = (uintptr_t)gPlatformIoRegs;
    sAddrs[1] = (uintptr_t)gPlatformPltt;
    sAddrs[2] = (uintptr_t)gPlatformVram;
    sAddrs[3] = (uintptr_t)gPlatformOam;
    sAddrs[4] = (uintptr_t)&gMain;
    sAddrs[5] = (uintptr_t)gTasks;
    return sAddrs;
}

// Debugging (the test harness): log every Unova script command in the same form as the reference
// trace of Pokémon Black (see bw_script.c, gBwRefTrace).
#include "bw_script.h"
void BwScript_DebugPwtAuto(int on);
EMSCRIPTEN_KEEPALIVE void Web_DebugPwtAuto(int on)   // the PWT's party choice takes the first members (bw_cmds_g.inc)
{
    BwScript_DebugPwtAuto(on);
}
EMSCRIPTEN_KEEPALIVE void Web_DebugJoin(int v)   // Join Avenue: 1 open + a new day, 2 + rank * 16 (bw_cmds_h.inc)
{
    BwScript_DebugJoin(v);
}

void BwScript_DebugStar(int v);
EMSCRIPTEN_KEEPALIVE void Web_DebugStar(int v)   // Pokéstar Studios: 1 every movie unlocked, 2 + n star points (bw_cmds_i.inc)
{
    BwScript_DebugStar(v);
}

void BwScript_DebugGrotto(int v);
EMSCRIPTEN_KEEPALIVE void Web_DebugGrotto(int v)
{
    BwScript_DebugGrotto(v);
}

EMSCRIPTEN_KEEPALIVE void Web_BwRefTrace(void)
{
    gBwRefTrace = TRUE;
}

// Debugging (the test harness): where the player is and what blocks each direction.
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "script.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugPlayer(void)
{
    struct ObjectEvent *p = &gObjectEvents[gPlayerAvatar.objectEventId];
    emscripten_log(1, "[player] map %d.%d at %d,%d elev %d/%d facing %d locked %d frozen %d script %d coll S%d N%d W%d E%d",
        gSaveBlock1Ptr->location.mapGroup, gSaveBlock1Ptr->location.mapNum,
        p->currentCoords.x - 7, p->currentCoords.y - 7, p->currentElevation, p->previousElevation, p->facingDirection,
        ArePlayerFieldControlsLocked(), p->frozen, ScriptContext_IsEnabled(),
        GetCollisionInDirection(p, DIR_SOUTH), GetCollisionInDirection(p, DIR_NORTH),
        GetCollisionInDirection(p, DIR_WEST), GetCollisionInDirection(p, DIR_EAST));
}

#include "pokemon.h"
#include "rtc.h"
// the player's and the opponent's parties: count, then species / level / HP each
EMSCRIPTEN_KEEPALIVE void Web_DebugParty(void)
{
    u32 side, i;
    for (side = 0; side < 2; side++)
    {
        struct Pokemon *party = side ? gEnemyParty : gParties[B_TRAINER_PLAYER];
        emscripten_log(1, "[party] %s count %d: %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d", side ? "enemy" : "player",
            side ? CalculateEnemyPartyCount() : CalculatePlayerPartyCount(),
#define PW_MON(k) GetMonData(&party[k], MON_DATA_SPECIES), GetMonData(&party[k], MON_DATA_LEVEL), GetMonData(&party[k], MON_DATA_HP)
            PW_MON(0), PW_MON(1), PW_MON(2), PW_MON(3), PW_MON(4), PW_MON(5));
#undef PW_MON
    }
}

// The harness: set a variable / flag (testing story scenes without replaying the story). Only memory
// writes: calling game code that starts tasks or warps from the page, mid-frame, crashes the web build.
#include "event_data.h"

// the game's date (its clock, not the computer's) and Black's weather for the zone here
EMSCRIPTEN_KEEPALIVE void Web_DebugDate(void)
{
    extern enum Month GetMonth(void);
    extern u8 GetDay(void);
    emscripten_log(1, "[date] month %d day %d, zone weather %d", GetMonth() - MONTH_JAN + 1, GetDay(), (int)BwScript_ZoneWeather());
}

EMSCRIPTEN_KEEPALIVE void Web_DebugSetVar(int var, int value)
{
    VarSet(var, value);
}

// The harness: the Frontier story: a chapter at a step (src/pw_frontier.c)
#include "pw_extra_save.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugFrontier(int chapter, int step)
{
    if (step >= 0)
        gPwExtraSave.frontierSteps[chapter] = step;
    printf("[frontier] %d: %d\n", chapter, gPwExtraSave.frontierSteps[chapter]);
}

// The harness: Miror B.: 0: print; 1: a new day's place and team; 2: today's place; 3: called; 4: who he can have
#include "pw_miror_b.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugMirorB(int what, int value)
{
    struct PwMirorSave *save = &gPwExtraSave.miror;
    u32 i;

    if (what == 1)
        FlagClear(FLAG_DAILY_PW_MIROR_B_HERE), FlagClear(FLAG_DAILY_PW_MIROR_B_DONE), FlagGet(FLAG_PW_MIROR_B_HIDDEN);
    if (what == 2)
        save->place = value;
    if (what == 3)
        save->called = value;
    if (what == 5)   // the first Pokémon in the PC's first box (value: marked as a trainer's, then as on loading)
    {
        struct BoxPokemon *mon = &gPokemonStoragePtr->boxes[0][0];
        u32 tera = TYPE_MYSTERY, dmax = BLOCK_AI_DYNAMAX;
        if (value)
        {
            SetBoxMonData(mon, MON_DATA_TERA_TYPE, &tera);
            SetBoxMonData(mon, MON_DATA_DYNAMAX_LEVEL, &dmax);
            printf("[miror box] marked: tera %d dmax %d\n", GetBoxMonData(mon, MON_DATA_TERA_TYPE), GetBoxMonData(mon, MON_DATA_DYNAMAX_LEVEL));
            ClearTrainerMonMarksInSave();
        }
        printf("[miror box] species %d tera %d dmax %d\n", GetBoxMonData(mon, MON_DATA_SPECIES), GetBoxMonData(mon, MON_DATA_TERA_TYPE), GetBoxMonData(mon, MON_DATA_DYNAMAX_LEVEL));
    }
    if (what == 4)
        for (i = 1; i < NUM_SPECIES; i++)
            if (PW_MirorBCanHave(i))
                printf("[miror can] %d\n", i);
    printf("[miror] called %d met %d place %d species %d %d %d %d done %d\n", save->called, save->met, save->place,
        save->species[0], save->species[1], save->species[2], save->species[3], FlagGet(FLAG_DAILY_PW_MIROR_B_DONE));
}

// The harness: a Sinnoh Frontier facility's streak (SNF_*); 9: whether Unova's Caitlin has been battled; 10: the Hall's Pokémon
#include "pw_sinnoh_frontier.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugSnf(int facility, int streak)
{
    struct PwSnfSave *save = &gPwExtraSave.snf;
    u32 i;
    if (facility < SNF_COUNT)
        save->streak[facility] = streak;
    else if (facility == 10)
        save->hallSpecies = streak;
    else
        save->metCaitlin = streak;
    if (facility == SNF_HALL)
        for (i = 0; i < ARRAY_COUNT(save->hallRank); i++)
            save->hallRank[i] = min(10, streak / 18 + (i < streak % 18));
    for (i = 0; i < SNF_COUNT; i++)
        emscripten_log(1, "[snf] %d: streak %d, best %d; prints %d/%d, castle points %d, in %d, met %d", i, save->streak[i], save->best[i],
            save->silver, save->gold, save->castlePoints, save->inChallenge, save->metCaitlin);
}

// a save, made by the game itself at its next frame on the map (see the frame loop)
#include "save.h"
#include "overworld.h"
static bool8 sSaveRequested;
EMSCRIPTEN_KEEPALIVE void Web_DebugRequestSave(void)
{
    sSaveRequested = TRUE;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugSetFlag(int flag, int on)
{
    if (on)
        FlagSet(flag);
    else
        FlagClear(flag);
}

// The harness's "call" passes one number: set a flag
EMSCRIPTEN_KEEPALIVE void Web_DebugFlagOn(int flag)
{
    FlagSet(flag);
}

// The harness's "call": print a flag's or a var's value ("[flag] n = v"), e.g. to check one survives a save
// The harness's "jscall": clear a flag (e.g. take badges away to see another version of a scene)
EMSCRIPTEN_KEEPALIVE void Web_DebugFlagOff(int flag)
{
    FlagClear(flag);
}

EMSCRIPTEN_KEEPALIVE void Web_DebugFlagGet(int flag)
{
    printf("[flag] 0x%X = %d\n", flag, FlagGet(flag) ? 1 : 0);
}

EMSCRIPTEN_KEEPALIVE void Web_DebugVarGet(int var)
{
    printf("[var] 0x%X = %d\n", var, VarGet(var));
}

// The harness's "call": empty the player's party (the PC with no Pokémon in the party); 1: into the boxes
#include "pokemon.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugEmptyParty(int toBoxes)
{
    if (toBoxes)
        for (u32 i = 0; i < PARTY_SIZE; i++)
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) != SPECIES_NONE)
                CopyMonToPC(&gPlayerParty[i]);
    ZeroPlayerPartyMons();
    gPlayerPartyCount = 0;
}

// The harness's "call": give the party a Pokémon, (level << 16) | species (the scenes that ask for an
// event Pokémon: Black's PokePartyFindEx, bit 24: met in a fateful encounter)
#include "script_pokemon_util.h"
#include "constants/moves.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugGiveMon(int packed)
{
    u8 n = gPlayerPartyCount;
    ScriptGiveMon(packed & 0xFFFF, (packed >> 16) & 0xFF ? (packed >> 16) & 0xFF : 50, ITEM_NONE);
    if ((packed >> 24) & 1 && gPlayerPartyCount > n)
    {
        bool8 on = TRUE;
        u32 i;
        struct Pokemon *mon = &gPlayerParty[gPlayerPartyCount - 1];
        SetMonData(mon, MON_DATA_MODERN_FATEFUL_ENCOUNTER, &on);
        for (i = 0; i < MAX_MON_MOVES; i++)   // the event moves the scenes teach (Relic Song, Secret Sword): not yet
        {
            u16 move = GetMonData(mon, MON_DATA_MOVE1 + i);
            if (move == MOVE_RELIC_SONG || move == MOVE_SECRET_SWORD)
            {
                move = MOVE_POUND;
                SetMonData(mon, MON_DATA_MOVE1 + i, &move);
            }
        }
        emscripten_log(1, "[gim] gave species %d (party %d)", packed & 0xFFFF, gPlayerPartyCount);
    }
    else
    {
        emscripten_log(1, "[gim] gave species %d: not to the party (%d)", packed & 0xFFFF, gPlayerPartyCount);
    }
}

// The harness: raise the party's first Pokémon to a level (so a story's scripted battles are won), healed
#include "pokemon.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugLevelLead(int level)
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 species = GetMonData(mon, MON_DATA_SPECIES);
    u32 exp;
    if (!species || level < 1 || level > MAX_LEVEL)
        return;
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
    HealPlayerParty();
    emscripten_log(1, "[gim] lead (species %d) now level %d", species, level);
}

// The harness: a Z-Move for the lead, (move << 16) | held item (a Z-Crystal): the lead holds the item,
// knows the move in its first slot, and the bag gets the Z-Power Ring
#include "item.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugZSetup(int packed)
{
    struct Pokemon *mon = &gPlayerParty[0];
    u16 item = packed & 0xFFFF, move = (packed >> 16) & 0xFFFF;
    SetMonData(mon, MON_DATA_HELD_ITEM, &item);
    if (move)
        SetMonMoveSlot(mon, move, 0);
    if (!CheckBagHasItem(ITEM_Z_POWER_RING, 1))
        AddBagItem(ITEM_Z_POWER_RING, 1);
    emscripten_log(1, "[gim] lead holds item %d, move %d, ring %d", item, move, CheckBagHasItem(ITEM_Z_POWER_RING, 1));
}

// The harness: warp to a map's tile, (group << 24) | (num << 16) | (x << 8) | y, done between frames
// on the map like the save
#include "field_screen_effect.h"
static bool8 sWarpRequested;
#include "badge_case.h"
static bool8 sBadgeCaseRequested;   // Web_DebugShowBadgeCase
static s8 sWarpRequest[4];
EMSCRIPTEN_KEEPALIVE void Web_DebugWarp(int packed)
{
    sWarpRequest[0] = (packed >> 24) & 0xFF;
    sWarpRequest[1] = (packed >> 16) & 0xFF;
    sWarpRequest[2] = (packed >> 8) & 0xFF;
    sWarpRequest[3] = packed & 0xFF;
    sWarpRequested = TRUE;
}

// The harness: play song BW_SONGS_START + n (Pokémon Black's songs, include/constants/songs_bw.h) as a
// sound effect at the next frame, to check that a converted sound plays (its "audio" capture)
#include "sound.h"
#include "constants/songs.h"
#include "constants/pw_kalos.h"
#include "constants/flags.h"
#include "palette.h"
#include "sprite.h"
#include "gba/m4a_internal.h"
#include "m4a.h"
static u16 sSongRequest, sSongPlayed;
EMSCRIPTEN_KEEPALIVE void Web_DebugPlaySong(int n)
{
    sSongRequest = BW_SONGS_START + n;
}

// The harness: is the song Web_DebugPlaySong started still playing on its player (tracks still active)?
EMSCRIPTEN_KEEPALIVE void Web_DebugSongStatus(void)
{
    const struct Song *song = &gSongTable[sSongPlayed];
    struct MusicPlayerInfo *mp = gMPlayTable[song->ms].info;
    emscripten_log(1, "[song] %d: player %d, %s, status %08x, tracks %d", sSongPlayed - BW_SONGS_START, song->ms,
        mp->songHeader == song->header ? "its song" : "another song", mp->status, song->header->trackCount);
    {
        u32 i, bgm = 0xFFFF;
        for (i = 0; i <= BW_SONGS_END; i++)
            if (gSongTable[i].header == gMPlayInfo_BGM.songHeader) { bgm = i; break; }
        emscripten_log(1, "[song] BGM song %u, map music %u", bgm, GetCurrentMapMusic());
    }
}

// The harness: 1 while a script or message has the player (it presses A until this is 0).
EMSCRIPTEN_KEEPALIVE int Web_PlayerBusy(void)
{
    return ArePlayerFieldControlsLocked() || ScriptContext_IsEnabled();
}

unsigned int gWebTrace;
EMSCRIPTEN_KEEPALIVE void Web_SetTrace(int on)
{
    gWebTrace = on;
}

// Debugging: windows, BG tilemap buffers and the heap's blocks.
#include "window.h"
#include "bg.h"
#include "malloc.h"
#include "gpu_regs.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugWindows(void)
{
    struct MemBlock *b = (struct MemBlock *)gHeap;
    u32 i, n = 0;
    for (i = 0; i < NUM_BACKGROUNDS; i++)
        printf("bg%u: tilemapBuf=%#x winBuf=%#x metric=%#x type=%u mode=%u cnt=%#x\n", i, (u32)(uintptr_t)GetBgTilemapBuffer(i),
               (u32)(uintptr_t)gWindowBgTilemapBuffers[i], GetBgAttribute(i, BG_ATTR_METRIC), GetBgAttribute(i, BG_ATTR_TYPE), GetBgMode(),
               GetGpuReg(REG_OFFSET_BG0CNT + 2 * i));
    for (i = 0; i < WINDOWS_MAX; i++)
        if (gWindows[i].window.bg != 0xFF)
            printf("win%u: bg=%u x=%u y=%u w=%u h=%u base=%u tileData=%#x\n", i, gWindows[i].window.bg, gWindows[i].window.tilemapLeft,
                   gWindows[i].window.tilemapTop, gWindows[i].window.width, gWindows[i].window.height, gWindows[i].window.baseBlock,
                   (u32)(uintptr_t)gWindows[i].tileData);
    printf("heap at %#x\n", (u32)(uintptr_t)gHeap);
    do
    {
        printf("block %#x alloc=%u size=%#x magic=%#x\n", (u32)(uintptr_t)b->data, b->allocated, b->size, b->magic);
        b = b->next;
    } while (b != (struct MemBlock *)gHeap && ++n < 64);
}

// Sound, for debugging and tests: what the sound driver mixed during the last V-blank.
// Returns {samples pointer (stereo float), number of stereo samples, sample rate, frames mixed,
// frames with a cry playing, the cry's loudness × 1000000, Direct Sound channels on, Game Boy channels on}.
static u32 sAudioInfo[8];
EMSCRIPTEN_KEEPALIVE const u32 *Web_GetAudio(void)
{
    sAudioInfo[3] = gPlatformSoundDebug.frames;
    sAudioInfo[4] = gPlatformSoundDebug.cryFrames;
    sAudioInfo[5] = (u32)(gPlatformSoundDebug.cryRms * 1000000.0f);
    sAudioInfo[6] = gPlatformSoundDebug.activeChannels;
    sAudioInfo[7] = gPlatformSoundDebug.activeCgbChannels;
    return sAudioInfo;
}

// Recorded music (tools/pokemon_world/streamed_music.py): the MUS_STREAM_* songs are silent songs on the
// BGM player, so they start, stop, fade and duck like any other; the page plays the recording for
// whichever one is on, at the player's volume.
static void SendMusicStream(void)
{
    struct MusicPlayerInfo *mp = &gMPlayInfo_BGM;
    u32 i;

    if ((mp->status & MUSICPLAYER_STATUS_TRACK) && (mp->tracks[0].flags & MPT_FLG_EXIST))
    {
        for (i = 0; i < STREAMED_SONGS_COUNT; i++)
        {
            if (gSongTable[STREAMED_SONGS_START + i].header == mp->songHeader)
            {
                // a fanfare (level up, an item) pauses the song: the recording waits where it is
                Web_MusicStream(i + 1, (mp->status & MUSICPLAYER_STATUS_PAUSE) ? -1 : mp->tracks[0].volX);
                return;
            }
        }
    }
    Web_MusicStream(0, 0);
}

static void SendAudio(void)
{
    const float *samples;
    u32 n = PlatformSound_TakeQueued(&samples);

    SendMusicStream();
    NdsMusic_Update();

    sAudioInfo[0] = (uintptr_t)samples;
    sAudioInfo[1] = n;
    sAudioInfo[2] = (u32)PLATFORM_SOUND_RATE;
    if (n == 0)
        return; // the sound driver didn't run (not set up yet, or switched off)
    Web_QueueAudio(samples, n, (int)PLATFORM_SOUND_RATE);
}

// --- frame loop

extern u8 gWebSeeThrough[DISPLAY_WIDTH * DISPLAY_HEIGHT];   // gba_fast_draw.c
static void ConvertFrame(void)
{
    u32 i;
    bool32 see3D = Web3D_IsActive();
    for (i = 0; i < DISPLAY_WIDTH * DISPLAY_HEIGHT; i++)
    {
        u16 c = sGbaFrame[i];
        if (see3D && !(c & 0x8000))
        {
            sRgbaFrame[i] = 0; // nothing drawn here: the 3D map shows through (src/platform/web3d.c)
            continue;
        }
        u32 r = (c & 0x1F) * 255 / 31;
        u32 g = ((c >> 5) & 0x1F) * 255 / 31;
        u32 b = ((c >> 10) & 0x1F) * 255 / 31;
        if (see3D && gWebSeeThrough[i])
        {
            // fog and the like over the 3D map (gba_fast_draw.c): the page blends it (its colour isn't premultiplied)
            u32 cover = 16 - gWebSeeThrough[i];
            if (cover == 0)
            {
                sRgbaFrame[i] = 0;
                continue;
            }
            r = min(r * 16 / cover, 255);
            g = min(g * 16 / cover, 255);
            b = min(b * 16 / cover, 255);
            sRgbaFrame[i] = ((cover * 255 / 16) << 24) | (b << 16) | (g << 8) | r;
            continue;
        }
        sRgbaFrame[i] = 0xFF000000 | (b << 16) | (g << 8) | r; // RGBA bytes in memory order
    }
}

void VBlankIntrWait(void)
{
    // Draw the picture (this runs the H-blank and V-count interrupts line by line).
    memset(sGbaFrame, 0, sizeof(sGbaFrame));
    Web3D_EndFrame(); // Unova: what the 3D view shows, and which sprites it takes from the 2D picture
    DrawFrame(sGbaFrame);
    ConvertFrame();
    Web_PresentFrame(sRgbaFrame);

    // V-blank
    REG_VCOUNT = DISPLAY_HEIGHT + 1;
    REG_DISPSTAT |= INTR_FLAG_VBLANK;
    RunDMAs(DMA_VBLANK);
    if (REG_DISPSTAT & DISPSTAT_VBLANK_INTR)
        gIntrTable[4]();
    REG_DISPSTAT &= ~INTR_FLAG_VBLANK;

    // The V-blank interrupt ran the sound driver (m4aSoundMain): pass the frame's sound on.
    SendAudio();

    // Saving: write to the browser a moment after the game stops writing.
    if (sSaveDirty && ++sFramesSinceSaveWrite > 10)
    {
        Web_StoreSave(gPlatformFlash, FLASH_SIZE);
        sSaveDirty = FALSE;
    }

    Web_WaitForNextFrame();
    REG_KEYINPUT = ~sKeys & KEYS_MASK;

    // the test harness asked for a save (Web_DebugRequestSave): here, between frames, on the map
    if (sSaveRequested && gMain.callback2 == CB2_Overworld && !ScriptContext_IsEnabled())
    {
        sSaveRequested = FALSE;
        TrySavingData(SAVE_NORMAL);
    }
    if (sWarpRequested && gMain.callback2 == CB2_Overworld && !ScriptContext_IsEnabled())
    {
        sWarpRequested = FALSE;
        SetWarpDestination(sWarpRequest[0], sWarpRequest[1], WARP_ID_NONE, sWarpRequest[2], sWarpRequest[3]);
        DoWarp();
    }
    if (sBadgeCaseRequested && gMain.callback2 == CB2_Overworld && !ScriptContext_IsEnabled())
    {
        sBadgeCaseRequested = FALSE;
        ShowBadgeCase(CB2_ReturnToField);
    }
    if (sSongRequest)   // the harness: play a song as a sound effect (Web_DebugPlaySong), between frames
    {
        PlaySE(sSongRequest);
        sSongPlayed = sSongRequest;
        sSongRequest = 0;
    }

    // Timers: the game reads them to seed its random numbers (e.g. the trainer ID),
    // so give them values that differ from run to run.
    REG_TM1CNT_L = (u16)(emscripten_random() * 0x10000);
    REG_TM2CNT_L = (u16)(emscripten_random() * 0x10000);
    REG_TM3CNT_L = (u16)(emscripten_random() * 0x10000);
}

void Web_MarkSaveDirty(void)
{
    sSaveDirty = TRUE;
    sFramesSinceSaveWrite = 0;
}

int main(void)
{
    int loaded;

    memset(gPlatformFlash, 0xFF, FLASH_SIZE);
    loaded = Web_LoadSave(gPlatformFlash, FLASH_SIZE);
    if (loaded > 0 && loaded <= OLD_SAVE_FLASH_SIZE && UpgradeOldSaveLayout(gPlatformFlash))
        Web_MarkSaveDirty();   // store it back in the new layout
    if (loaded > 0 && loaded < TEMPLATES_FLASH_SIZE && UpgradeSaveObjectTemplates(gPlatformFlash))
        Web_MarkSaveDirty();
    REG_KEYINPUT = KEYS_MASK;
    REG_VCOUNT = DISPLAY_HEIGHT + 1;
    AgbMain();
    return 0;
}

// --- BIOS calls that have to do with the system rather than with data

void SoftReset(u32 resetFlags)
{
    if (sSaveDirty)
        Web_StoreSave(gPlatformFlash, FLASH_SIZE);
    Web_Reload();
    for (;;)
        Web_WaitForNextFrame();
}

void RegisterRamReset(u32 resetFlags)
{
}

u32 IntrMain[1]; // the GBA's interrupt dispatcher (src/crt0.s); interrupts are called directly here

int MultiBoot(struct MultiBootParam *mp)
{
    return 1; // no link cable
}

s32 Div(s32 num, s32 denom)
{
    return denom ? num / denom : 0;
}

// --- real-time clock: the browser's local time

#define TO_BCD(n) ((((n) / 10) << 4) | ((n) % 10))

static u8 sRtcStatus = SIIRTCINFO_24HOUR;

void SiiRtcUnprotect(void) {}
void SiiRtcProtect(void) {}

u8 SiiRtcProbe(void)
{
    return 1;
}

bool8 SiiRtcReset(void)
{
    sRtcStatus = SIIRTCINFO_24HOUR;
    return TRUE;
}

bool8 SiiRtcGetStatus(struct SiiRtcInfo *rtc)
{
    rtc->status = sRtcStatus;
    return TRUE;
}

bool8 SiiRtcSetStatus(struct SiiRtcInfo *rtc)
{
    sRtcStatus = rtc->status | SIIRTCINFO_24HOUR;
    return TRUE;
}

bool8 SiiRtcGetDateTime(struct SiiRtcInfo *rtc)
{
    int d[7];
    Web_GetDate(d);
    rtc->year = TO_BCD(d[0] % 100);
    rtc->month = TO_BCD(d[1]);
    rtc->day = TO_BCD(d[2]);
    rtc->dayOfWeek = TO_BCD(d[3]);
    rtc->hour = TO_BCD(d[4]);
    rtc->minute = TO_BCD(d[5]);
    rtc->second = TO_BCD(d[6]);
    return TRUE;
}

bool8 SiiRtcGetTime(struct SiiRtcInfo *rtc)
{
    struct SiiRtcInfo full;
    SiiRtcGetDateTime(&full);
    rtc->hour = full.hour;
    rtc->minute = full.minute;
    rtc->second = full.second;
    return TRUE;
}

bool8 SiiRtcSetDateTime(struct SiiRtcInfo *rtc) { return TRUE; }
bool8 SiiRtcSetTime(struct SiiRtcInfo *rtc) { return TRUE; }
bool8 SiiRtcSetAlarm(struct SiiRtcInfo *rtc) { return TRUE; }

#endif // PLATFORM_WEB

// assertf / fatal_assertf in the browser (include/assertf.h): the message goes to the console
#include <stdarg.h>
#include <stdio.h>

void Web_AssertLog(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    emscripten_log(EM_LOG_CONSOLE | EM_LOG_ERROR, "[assert] %s", buf);
}

_Noreturn void Web_FatalLog(const char *fmt, ...)
{
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    emscripten_log(EM_LOG_CONSOLE | EM_LOG_ERROR, "[fatal] %s", buf);
    __builtin_trap();
}

// The harness: put an item in the bag (item id | how many << 16; 0: one), e.g. the Dynamax Band (705) or Tera Orb (772)
EMSCRIPTEN_KEEPALIVE void Web_DebugGiveItem(int item)
{
    u32 count = (item >> 16) ? (item >> 16) : 1;

    item &= 0xFFFF;
    if (!CheckBagHasItem(item, count))
        AddBagItem(item, count);
    emscripten_log(1, "[gim] bag has item %d: %d", item, CheckBagHasItem(item, 1));
}

EMSCRIPTEN_KEEPALIVE void Web_DebugRich(int coins)   // the harness: money, Game Coins and Battle Points
{
    AddMoney(&gSaveBlock1Ptr->money, 500000);
    SetCoins(coins);
    gSaveBlock2Ptr->frontier.battlePoints = 500;
}

// The harness: take an item out of the bag (all of it)
EMSCRIPTEN_KEEPALIVE void Web_DebugRemoveItem(int item)
{
    u16 n = CountTotalItemQuantityInBag(item);
    if (n)
        RemoveBagItem(item, n);
    emscripten_log(1, "[gim] bag has item %d: %d", item, CheckBagHasItem(item, 1));
}

// The harness: open the Badge Case from the field; mask = the Unova badges to set first (bit n: badge n + 1)
EMSCRIPTEN_KEEPALIVE void Web_DebugShowBadgeCase(int mask)
{
    for (int i = 0; i < 8; i++)
        if (mask & (1 << i))
            FlagSet(FLAG_UNOVA_BADGE01_GET + i);
    sBadgeCaseRequested = TRUE;
}

// The harness: Gen IV ribbons on the lead. mode 1 gives Sinnoh Champ, Footprint, Premier,
// Cool Ultra, then Cool Great (which must not lower Ultra), Tough Master; any mode logs them.
#include "ribbons_gen4.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugGen4Ribbons(int mode)
{
    struct BoxPokemon *box = &gPlayerParty[0].box;
    if (mode == 1)
    {
        GiveGen4Ribbon(box, RIBBON_G4_SINNOH_CHAMPION);
        GiveGen4Ribbon(box, RIBBON_G4_FOOTPRINT);
        GiveGen4Ribbon(box, RIBBON_G4_PREMIER);
        GiveGen4Ribbon(box, RIBBON_G4_COOL_ULTRA);
        GiveGen4Ribbon(box, RIBBON_G4_COOL_GREAT);
        GiveGen4Ribbon(box, RIBBON_G4_TOUGH_MASTER);
    }
    emscripten_log(1, "[rib] boxmon %d bytes, mon %d; bits %x cool %d beauty %d tough %d count %d; champ %d footprint %d premier %d legend %d coolUltra %d coolMaster %d toughGreat %d; species %d checksumOK %d",
        (int)sizeof(struct BoxPokemon), (int)sizeof(struct Pokemon),
        GetBoxMonData(box, MON_DATA_SINNOH_RIBBONS), GetBoxMonData(box, MON_DATA_SUPER_COOL_RIBBON),
        GetBoxMonData(box, MON_DATA_SUPER_BEAUTY_RIBBON), GetBoxMonData(box, MON_DATA_SUPER_TOUGH_RIBBON),
        CountGen4Ribbons(box),
        HasGen4Ribbon(box, RIBBON_G4_SINNOH_CHAMPION), HasGen4Ribbon(box, RIBBON_G4_FOOTPRINT),
        HasGen4Ribbon(box, RIBBON_G4_PREMIER), HasGen4Ribbon(box, RIBBON_G4_LEGEND),
        HasGen4Ribbon(box, RIBBON_G4_COOL_ULTRA), HasGen4Ribbon(box, RIBBON_G4_COOL_MASTER),
        HasGen4Ribbon(box, RIBBON_G4_TOUGH_GREAT),
        GetBoxMonData(box, MON_DATA_SPECIES), !GetBoxMonData(box, MON_DATA_SANITY_IS_BAD_EGG));
}

#include "pokemon_storage_system.h"
#include "money.h"
// The harness: data that sits after the widened Pokémon in the save (checks src/save_upgrade.c)
EMSCRIPTEN_KEEPALIVE void Web_DebugSaveTail(void)
{
    u32 i, flags = 0, vars = 0;
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->unovaFlags); i++)
        flags += __builtin_popcount(gSaveBlock1Ptr->unovaFlags[i]);
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->unovaVars); i++)
        vars += gSaveBlock1Ptr->unovaVars[i] != 0;
    emscripten_log(1, "[tail] box1 name %02x %02x %02x %02x wallpaper %d currentBox %d; unova flags set %d vars set %d; party %d; money %d",
        gPokemonStoragePtr->boxNames[0][0], gPokemonStoragePtr->boxNames[0][1], gPokemonStoragePtr->boxNames[0][2],
        gPokemonStoragePtr->boxNames[0][3], gPokemonStoragePtr->boxWallpapers[1], gPokemonStoragePtr->currentBox,
        flags, vars, gPlayerPartyCount, GetMoney(&gSaveBlock1Ptr->money));
}

#include "battle.h"
#include "ribbons_unova.h"
#include "pokenav.h"
#include "constants/opponents.h"
// The harness: the custom Unova ribbons on the party. mode 1 gives the lead each one but the
// Champion Ribbon by hand; mode 2 acts as if N's final battle (trainer 586) was just won; any mode
// logs them.
EMSCRIPTEN_KEEPALIVE void Web_DebugUnovaRibbons(int mode)
{
    struct BoxPokemon *box = &gPlayerParty[0].box;
    u32 i;
    if (mode == 1)
        for (i = RIBBON_UNOVA_SUBWAY_SINGLE; i < RIBBON_UNOVA_COUNT; i++)
            GiveUnovaRibbon(box, i);
    if (mode == 2)
    {
        gBattleOutcome = B_OUTCOME_WON;
        TryGiveUnovaChampionRibbon(TRAINER_BW_N_586);
    }
    if (mode == 4)   // max friendship, for Dr. Footstep
    {
        u32 f = MAX_FRIENDSHIP;
        SetBoxMonData(box, MON_DATA_FRIENDSHIP, &f);
        f = GetBoxMonData(box, MON_DATA_SINNOH_RIBBONS) & ~(1u << RIBBON_G4_FOOTPRINT);
        SetBoxMonData(box, MON_DATA_SINNOH_RIBBONS, &f);
    }
    if (mode == 3)   // Super Contest ranks for the ribbon screen's Sinnoh page, then open the Pokénav
    {
        GiveGen4Ribbon(box, RIBBON_G4_COOL_MASTER);
        GiveGen4Ribbon(box, RIBBON_G4_CUTE_GREAT);
        GiveGen4Ribbon(box, RIBBON_G4_TOUGH);
        GiveGen4Ribbon(box, RIBBON_G4_ABILITY);
        GiveGen4Ribbon(box, RIBBON_G4_RED);
        GiveGen4Ribbon(box, RIBBON_G4_ALERT);
        GiveGen4Ribbon(box, RIBBON_G4_GORGEOUS);
        emscripten_log(1, "[urib] ribbon count %d (gen4 %d unova %d)", GetBoxMonData(box, MON_DATA_RIBBON_COUNT),
            CountGen4Ribbons(box), CountUnovaRibbons(box));
        SetMainCallback2(CB2_InitPokeNav);
    }
    emscripten_log(1, "[urib] lead bits %x count %d champ %d single %d white %d; party %d; gen4 bits %x count %d; species %d checksumOK %d",
        GetBoxMonData(box, MON_DATA_UNOVA_RIBBONS), CountUnovaRibbons(box),
        HasUnovaRibbon(box, RIBBON_UNOVA_CHAMPION), HasUnovaRibbon(box, RIBBON_UNOVA_SUBWAY_SINGLE),
        HasUnovaRibbon(box, RIBBON_UNOVA_WHITE), gPlayerPartyCount,
        GetBoxMonData(box, MON_DATA_SINNOH_RIBBONS), CountGen4Ribbons(box),
        GetBoxMonData(box, MON_DATA_SPECIES), !GetBoxMonData(box, MON_DATA_SANITY_IS_BAD_EGG));
}

#include "item.h"
#include "region_map.h"
#include "fieldmap.h"
#include "item_menu.h"
// The harness: the Town Maps. Bits 0-4 give the Hoenn / Kanto / Johto / Sinnoh / Unova map,
// 0x20 marks the Sevii Islands visited, 0x40 opens the Pokénav, 0x80 opens the field Town Map of
// the item number in the upper 16 bits.
EMSCRIPTEN_KEEPALIVE void Web_DebugTownMaps(int mode)
{
    static const u16 items[] = {ITEM_HOENN_TOWN_MAP, ITEM_TOWN_MAP, ITEM_JOHTO_TOWN_MAP, ITEM_SINNOH_TOWN_MAP, ITEM_UNOVA_TOWN_MAP};
    u8 types[REGION_MAP_COUNT];
    u32 i, count;

    for (i = 0; i < ARRAY_COUNT(items); i++)
        if ((mode & (1 << i)) && !CheckBagHasItem(items[i], 1))
            AddBagItem(items[i], 1);
    if (mode & 0x20)
    {
        FlagSet(FLAG_WORLD_MAP_ONE_ISLAND);
        FlagSet(FLAG_WORLD_MAP_FOUR_ISLAND);
        FlagSet(FLAG_WORLD_MAP_SIX_ISLAND);
    }
    count = GetOwnedRegionMapTypes(types);
    emscripten_log(1, "[tmap] owned %d first %d player type %d mapsec %d", count, count ? types[0] : -1,
        GetPlayerRegionMapType(), gMapHeader.regionMapSectionId);
    if (mode & 0x40)
        SetMainCallback2(CB2_InitPokeNav);
    if (mode & 0x80)
    {
        gSpecialVar_ItemId = (u32)mode >> 16;
        SetRegionMapTypeToShow(GetTownMapItemRegionMapType(gSpecialVar_ItemId));
        FieldInitRegionMap(CB2_ReturnToField);
    }
}

// Each region's own rival: logs what {RIVAL}, the rival sprites and the rival trainers become in
// each region, with the start-of-game rival set to `design` (and its name left in rivalName, as
// saves from before kept it).
#include "pokemon_world.h"
#include "event_scripts.h"
#include "regions.h"
#include "string_util.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/characters.h"
#include "data.h"
static const char *Web_AsciiOf(const u8 *str)
{
    static char out[4][32];
    static u32 which;
    char *o = out[which++ & 3];
    u32 i;
    for (i = 0; i < 31 && str[i] != EOS; i++)
    {
        u8 c = str[i];
        o[i] = (c >= CHAR_A && c <= CHAR_Z) ? 'A' + c - CHAR_A : (c >= CHAR_a && c <= CHAR_z) ? 'a' + c - CHAR_a : (c >= CHAR_0 && c <= CHAR_9) ? '0' + c - CHAR_0 : '?';
    }
    o[i] = 0;
    return o;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugRival(int design)
{
    static const u16 mapsecs[] = {MAPSEC_LITTLEROOT_TOWN, KANTO_MAPSEC_START, JOHTO_MAPSEC_START, MAPSEC_TWINLEAF_TOWN, UNOVA_MAPSEC_START};
    static const u8 sRival[] = _("{RIVAL}");
    u16 saved = gMapHeader.regionMapSectionId;
    u8 buf[64];
    u32 i;
    const void *may, *barry;

    VarSet(VAR_PW_RIVAL_DESIGN, 0);
    may = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_RIVAL_MAY_NORMAL);
    barry = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_SINNOH_BARRY);
    VarSet(VAR_PW_RIVAL_DESIGN, design);
    if (design != 0)
        StringCopy_PlayerName(gSaveBlock1Ptr->rivalName, gPwDesigns[design].name);
    for (i = 0; i < ARRAY_COUNT(mapsecs); i++)
    {
        gMapHeader.regionMapSectionId = mapsecs[i];
        StringExpandPlaceholders(buf, sRival);
        emscripten_log(1, "[rival] region %d: {RIVAL} = %s", GetCurrentRegion(), Web_AsciiOf(buf));
    }
    gMapHeader.regionMapSectionId = saved;
    emscripten_log(1, "[rival] May sprite kept %d, Barry sprite kept %d",
        GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_RIVAL_MAY_NORMAL) == may,
        GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_SINNOH_BARRY) == barry);
    emscripten_log(1, "[rival] Hoenn May trainer: name %s pic %d (May %d)",
        Web_AsciiOf(GetTrainerNameFromId(TRAINER_MAY_ROUTE_103_MUDKIP)), GetTrainerPicFromId(TRAINER_MAY_ROUTE_103_MUDKIP), TRAINER_PIC_MAY);
    emscripten_log(1, "[rival] world rival: name %s pic %d", PW_GetWorldRivalName() ? Web_AsciiOf(PW_GetWorldRivalName()) : "-", PW_GetWorldRivalTrainerPic(0));
}

// Elm's starters after a starter from another region: puts the player in front of Cyndaquil's
// ball in Elm's lab, at the choice (VAR_NEWBARKTOWN_LABSTATE 1), with FLAG_SYS_POKEMON_GET set
// as Oak's (or any professor's) starter leaves it.
EMSCRIPTEN_KEEPALIVE void Web_DebugElmStarters(int unused)
{
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagClear(FLAG_JOHTO_GOT_STARTER);
    FlagClear(FLAG_HIDE_CHIKORITABALL);
    FlagClear(FLAG_HIDE_CYNDAQUILBALL);
    FlagClear(FLAG_HIDE_TOTODILEBALL);
    VarSet(VAR_NEWBARKTOWN_LABSTATE, 1);
    Web_DebugWarp((MAP_GROUP(MAP_NEW_BARK_TOWN_LAB_HNS) << 24) | (MAP_NUM(MAP_NEW_BARK_TOWN_LAB_HNS) << 16) | (9 << 8) | 5);
}

// Unova's Fly: marks the towns in `mask` (bit n = FLAG_UNOVA_VISITED_NUVEMA_TOWN + n, BW's story
// order) visited and opens the Fly map, flying with the first Pokémon in the party.
#include "party_menu.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugUnovaFly(int mask)
{
    u32 i;
    for (i = 0; i <= FLAG_UNOVA_VISITED_ANVILLE_TOWN - FLAG_UNOVA_VISITED_NUVEMA_TOWN; i++)
        if (mask & (1 << i))
            FlagSet(FLAG_UNOVA_VISITED_NUVEMA_TOWN + i);
    gPartyMenu.slotId = 0;
    SetMainCallback2(CB2_OpenFlyMap);
}

// Pokémon World: gives the Outfit Case. packed = design << 8 | outfit: sets the design if not 0, then
// wears the outfit (0 = usual) as PW_SetOutfit does; outfit 0xFF opens the Outfit Case's menu instead.
EMSCRIPTEN_KEEPALIVE void Web_DebugOutfit(int packed)
{
    if (!CheckBagHasItem(ITEM_OUTFIT_CASE, 1))
        AddBagItem(ITEM_OUTFIT_CASE, 1);
    if (packed >> 8)
        VarSet(VAR_PW_PLAYER_DESIGN, packed >> 8);
    if ((packed & 0xFF) == 0xFF)
    {
        ScriptContext_SetupScript(EventScript_PwOutfitCase);
        return;
    }
    gSpecialVar_Result = packed & 0xFF;
    PW_SetOutfit();
}

// Pokémon World: a wild battle with `species` at level 5 (to see the player's battle pictures).
#include "battle_setup.h"
// species | 0x10000: a Max Raid (Galar's, Swsh_StartRaidBattle); level in bits 17-23 (5 if none)
#include "pokedex.h"
#include "money.h"
// the cutscene effects (src/pw_story.c), straight from the test driver: packed & 0xFF the effect (1 sparkles,
// 2 the scent, 3 pop out, 4 float to the player, 5 un-invert), >> 8 the local id (or on/off), >> 16 the colour,
// >> 20 the pattern; 9 sets the white Pichu caught
EMSCRIPTEN_KEEPALIVE void Web_DebugFx(int packed)
{
    extern void PW_SceneSparkles(void), PW_SceneScent(void), PW_ScenePopOut(void), PW_SceneFloatToPlayer(void),
                PW_SceneUninvert(void);
    gSpecialVar_0x8004 = (packed >> 8) & 0xFF;
    gSpecialVar_0x8005 = 14;
    gSpecialVar_0x8006 = (packed >> 16) & 0xF;
    gSpecialVar_0x8007 = (packed >> 20) & 0xF;
    switch (packed & 0xFF)
    {
    case 1: PW_SceneSparkles(); break;
    case 2: gSpecialVar_0x8005 = 4; PW_SceneScent(); break;
    case 3: PW_ScenePopOut(); break;
    case 4: PW_SceneFloatToPlayer(); break;
    case 5: PW_SceneUninvert(); break;
    case 9: FlagSet(FLAG_PW_PICHU_WHITE_CAUGHT); break;
    }
}

// The harness: each party slot's species, level and personality (telling copies apart)
EMSCRIPTEN_KEEPALIVE void Web_DebugPartyIds(void)
{
    for (u32 i = 0; i < PARTY_SIZE; i++)
        printf("[partyid] %u: %u lv%u %08x\n", i, GetMonData(&gPlayerParty[i], MON_DATA_SPECIES),
               GetMonData(&gPlayerParty[i], MON_DATA_LEVEL), GetMonData(&gPlayerParty[i], MON_DATA_PERSONALITY));
}

// The harness: party slot `from` copied over slot `to` (the multi-battle bug's damage)
EMSCRIPTEN_KEEPALIVE void Web_DebugCopyPartyMon(int from, int to)
{
    gPlayerParty[to] = gPlayerParty[from];
}

// The harness: a story multi battle (Lorelei beside the player) with the player's picks a, b, c (party
// slots from 1), as a Shadow mission's ChooseHalfPartyForBattle leaves them
EMSCRIPTEN_KEEPALIVE void Web_DebugMultiPick(int a, int b, int c)
{
    extern const u8 PW_Debug_EventScript_MultiTest[];
    gSelectedOrderFromParty[0] = a;
    gSelectedOrderFromParty[1] = b;
    gSelectedOrderFromParty[2] = c;
    ScriptContext_SetupScript(PW_Debug_EventScript_MultiTest);
}

// The harness: the visitor state ("[visitor] start S unova-visitor V chapter C")
EMSCRIPTEN_KEEPALIVE void Web_DebugVisitor(void)
{
    printf("[visitor] start %d here %d unova-visitor %d chapter %u pokemon-get %d timeskip %d\n", (int)PW_GetStartRegion(),
           (int)GetCurrentRegion(), (int)PW_IsVisitor(REGION_UNOVA), PW_VisitorUnovaChapter(),
           FlagGet(FLAG_SYS_POKEMON_GET), FlagGet(FLAG_PW_UNOVA_TIME_SKIP));
    printf("[visitor] johto chapter %u kind %u lab %u azalea %u goldenrod %u ecruteak %u mahogany %u\n", PW_VisitorJohtoChapter(), PW_VisitorJohtoKind(),
           VarGet(VAR_NEWBARKTOWN_LABSTATE), VarGet(VAR_AZALEA_TOWN_STATE), VarGet(VAR_GOLDENROD_CITY_STATE), VarGet(VAR_ECRUTEAK_CITY_STATE), VarGet(VAR_MAHOGANY_TOWN_STATE));
}

// The harness: Vesper's lab battle (K10) with the player's picks a, b, c (party slots from 1)
EMSCRIPTEN_KEEPALIVE void Web_DebugVesperPick(int a, int b, int c)
{
    extern const u8 PW_Debug_EventScript_VesperTest[];
    gSelectedOrderFromParty[0] = a;
    gSelectedOrderFromParty[1] = b;
    gSelectedOrderFromParty[2] = c;
    ScriptContext_SetupScript(PW_Debug_EventScript_VesperTest);
}

// the save's flags and vars, as sums (for checking a save conversion): mode 1 saves and loads back first
EMSCRIPTEN_KEEPALIVE void Web_DebugSaveCheck(int mode)
{
    u32 i, f = 0, v = 0;
    if (mode == 1)
    {
        printf("[savecheck] save %d\n", TrySavingData(SAVE_NORMAL));
        printf("[savecheck] load %d\n", LoadGameSave(SAVE_NORMAL));
    }
    for (i = 0; i < sizeof(gSaveBlock1Ptr->flags); i++)
        f = f * 31 + gSaveBlock1Ptr->flags[i];
    for (i = 0; i < ARRAY_COUNT(gSaveBlock1Ptr->vars); i++)
        v = v * 31 + gSaveBlock1Ptr->vars[i];
    printf("[savecheck] sb1 %u flags@%u %08x vars@%u %08x money %u\n", (u32)sizeof(struct SaveBlock1),
           (u32)offsetof(struct SaveBlock1, flags), f, (u32)offsetof(struct SaveBlock1, vars), v,
           GetMoney(&gSaveBlock1Ptr->money));
}

// the first n National Dex entries seen and caught
EMSCRIPTEN_KEEPALIVE void Web_DebugDexFill(int n)
{
    for (int i = 1; i <= n && i < NATIONAL_DEX_COUNT; i++)
    {
        GetSetPokedexFlag(i, FLAG_SET_SEEN);
        GetSetPokedexFlag(i, FLAG_SET_CAUGHT);
    }
    printf("[dex] caught %d\n", GetNationalPokedexCount(FLAG_GET_CAUGHT));
}

EMSCRIPTEN_KEEPALIVE void Web_DebugWildBattle(int species)
{
    u32 level = (species >> 17) & 0x7F;

    CreateScriptedWildMon(species & 0xFFFF, level ? level : 5, ITEM_NONE);
    if (species & 0x10000)
        BattleSetup_SetNextWildBattleRaid();
    BattleSetup_StartScriptedWildBattle();
}

// Pokémon World: a battle against `trainerId`: type 0 = the trainer's own battle type, 1 = single,
// 2 = double, 3 = triple (to test triple battles). Returns to the field afterwards.
#include "data.h"
#include "battle_controllers.h"
#include "constants/battle_script_commands.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugBattleSprites(void)
{
    printf("main %u exec %#x comm %u,%u,%u,%u turnAct %u/%u cb2 %u\n", (u32)(uintptr_t)gBattleMainFunc, gBattleControllerExecFlags,
           gBattleCommunication[0], gBattleCommunication[1], gBattleCommunication[2], gBattleCommunication[3],
           gCurrentTurnActionNumber, gBattlersCount, (u32)(uintptr_t)gMain.callback2);
    printf("script %#x cmd %u %u %u %u action %u atk %u def %u fainted %u eff %u state %u moveend %u\n", (u32)(uintptr_t)gBattlescriptCurrInstr,
           gBattlescriptCurrInstr ? gBattlescriptCurrInstr[0] : 0, gBattlescriptCurrInstr ? gBattlescriptCurrInstr[1] : 0,
           gBattlescriptCurrInstr ? gBattlescriptCurrInstr[2] : 0, gBattlescriptCurrInstr ? gBattlescriptCurrInstr[3] : 0,
           gCurrentActionFuncId, gBattlerAttacker, gBattlerTarget, gBattlerFainted, gBattlerAbility, gBattleCommunication[MULTIUSE_STATE], gBattleScripting.moveendState);
    printf("opponent %u %u flags %#x\n", gTrainerBattleParameter.params.opponentA, gTrainerBattleParameter.params.opponentB, gBattleTypeFlags);
    printf("exp %u %u %u %u | sent %#x %#x %#x\n", GetMonData(&gPlayerParty[0], MON_DATA_EXP), GetMonData(&gPlayerParty[1], MON_DATA_EXP),
           GetMonData(&gPlayerParty[2], MON_DATA_EXP), GetMonData(&gPlayerParty[3], MON_DATA_EXP),
           gSentPokesToOpponent[0], gSentPokesToOpponent[1], gSentPokesToOpponent[2]);
    for (u32 b = 0; b < gBattlersCount; b++)
        printf("ctrl %u func %u action %u target %u buffA0 %u\n", b, (u32)(uintptr_t)gBattlerControllerFuncs[b],
               gChosenActionByBattler[b], gBattleStruct->moveTarget[b], gBattleResources->bufferA[b][0]);
    for (u32 b = 0; b < gBattlersCount; b++)
    {
        struct Sprite *h = &gSprites[gHealthboxSpriteIds[b]];
        struct Sprite *m = &gSprites[gBattlerSpriteIds[b]];
        printf("battler %u pos %u party %u species %u | hbox %u use %u inv %u xy %d,%d+%d,%d tile %u | mon %u use %u inv %u xy %d,%d+%d,%d\n",
               b, gBattlerPositions[b], gBattlerPartyIndexes[b], gBattleMons[b].species,
               gHealthboxSpriteIds[b], h->inUse, h->invisible, h->x, h->y, h->x2, h->y2, h->oam.tileNum,
               gBattlerSpriteIds[b], m->inUse, m->invisible, m->x, m->y, m->x2, m->y2);
    }
}

// The harness: set a battler's HP in battle (to make a Pokémon faint on the next hit)
EMSCRIPTEN_KEEPALIVE void Web_DebugEnemyPartyHp(int slot, int hp)   // an opposing Pokémon that isn't out
{
    u32 v = hp;
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][slot], MON_DATA_HP, &v);
}

EMSCRIPTEN_KEEPALIVE void Web_DebugFirstMove(int battler, int move)   // its first move, in this battle
{
    gBattleMons[battler].moves[0] = move;
    gBattleMons[battler].pp[0] = 10;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugBattlerHp(int battler, int hp)
{
    if (battler < 0 || battler >= gBattlersCount)
        return;
    gBattleMons[battler].hp = hp;
    SetMonData(GetBattlerMon(battler), MON_DATA_HP, &hp);
}

// The harness: turn this game into one that has just finished Hoenn's Elite Four
// (data/scripts/pw_debug_postgame.inc), with a male player named BRENDAN
EMSCRIPTEN_KEEPALIVE void Web_DebugHoennPostgame(int unused)
{
    extern const u8 PW_Debug_EventScript_HoennPostgame[];
    static const u8 sName[] = _("BRENDAN");
    StringCopy(gSaveBlock2Ptr->playerName, sName);
    gSaveBlock2Ptr->playerGender = MALE;
    ScriptContext_SetupScript(PW_Debug_EventScript_HoennPostgame);
}

// The harness: turn a game that started in Johto into one whose player has just become Johto's Champion,
// before the Kalos update (data/scripts/pw_debug_johto_postgame.inc), with the player named ETHAN
EMSCRIPTEN_KEEPALIVE void Web_DebugJohtoPostgame(int unused)
{
    extern const u8 PW_Debug_EventScript_JohtoPostgame[];
    static const u8 sName[] = _("ETHAN");
    StringCopy(gSaveBlock2Ptr->playerName, sName);
    ScriptContext_SetupScript(PW_Debug_EventScript_JohtoPostgame);
}

// The harness: the Johto Champion above, then the Kalos update up to Rank A: Team MZ met and joined, AZ's story
// heard, all 50 Royale Trainers beaten, Lida's and Naveen's calls and {FRIEND}'s Rank A call done. The Rank A
// scene in Team MZ's room comes next (data/scripts/pw_debug_johto_postgame.inc).
EMSCRIPTEN_KEEPALIVE void Web_DebugKalosRankA(int unused)
{
    extern const u8 PW_Debug_EventScript_KalosRankA[];
    static const u8 sName[] = _("ETHAN");
    u32 i;

    StringCopy(gSaveBlock2Ptr->playerName, sName);
    FlagSet(FLAG_KALOS_MET_FRIEND);
    FlagSet(FLAG_KALOS_ROOM_INTRO);
    FlagSet(FLAG_KALOS_JOINED);
    FlagSet(FLAG_KALOS_AZ_HEARD);
    FlagSet(FLAG_KALOS_CALL_LIDA);
    FlagSet(FLAG_KALOS_CALL_NAVEEN);
    FlagSet(FLAG_KALOS_RANK_A);
    for (i = 0; i < ROYALE_TRAINERS; i++)
        FlagSet(FLAG_KALOS_TRAINERS_START + i);
    for (i = 1; i <= ROYALE_RANKS; i++)
        FlagSet(FLAG_KALOS_RANK_SHOWN + i);
    gSaveBlock2Ptr->frontier.battlePoints = 200;   // what the 50 wins pay (2 BP at Rank Z ... 6 at B)
    ScriptContext_SetupScript(PW_Debug_EventScript_KalosRankA);
}

// The Kalos update, Part 3 (Web_DebugKalosRankA's state first, then this): 0 = {HERO}'s invitation to the
// roof heard, just south of Goldenrod's crossroads (the ring scene is a step north); 1 = through the ring,
// in Hyperspace Goldenrod with the Zygarde Cube (no Cells yet), its Gyms next.
EMSCRIPTEN_KEEPALIVE void Web_DebugKalosHyper(int stage)
{
    extern const u8 PW_Debug_EventScript_KalosRing[], PW_Debug_EventScript_KalosHyper[];

    Web_DebugKalosRankA(0);
    FlagSet(FLAG_KALOS_RANK_A_ROOM);
    if (stage >= 1)
    {
        FlagSet(FLAG_KALOS_RING_OPEN);
        FlagSet(FLAG_KALOS_IN_HYPER);
    }
    if (stage == 5)   // (5: home after the League, the Ring in hand: Part 5's talk next)
    {
        FlagSet(FLAG_KALOS_LOBBY_SCENE);
        FlagSet(FLAG_KALOS_LEAGUE_DONE);
        FlagSet(FLAG_KALOS_BACK_DONE);
        FlagSet(FLAG_KALOS_HYPER_ARRIVED);
        FlagSet(FLAG_KALOS_CUBE);
        FlagClear(FLAG_KALOS_RING_OPEN);
        FlagClear(FLAG_KALOS_IN_HYPER);
    }
    if (stage == 4)   // (4: in Hyperspace after the League: Hoopa at Mt. Silver)
    {
        FlagSet(FLAG_KALOS_LOBBY_SCENE);
        FlagSet(FLAG_KALOS_LEAGUE_DONE);
        FlagSet(FLAG_KALOS_BACK_DONE);
    }
    if (stage == 1 || stage == 3 || stage == 4)   // (2: just through the ring, the arrival scene next)
    {
        FlagSet(FLAG_KALOS_HYPER_ARRIVED);
        FlagSet(FLAG_KALOS_CUBE);
    }
    if (stage == 3)   // (3: home from the League, Goldenrod's scene next)
    {
        FlagSet(FLAG_KALOS_LOBBY_SCENE);
        FlagSet(FLAG_KALOS_LEAGUE_DONE);
        FlagSet(FLAG_KALOS_BACK_SCENE);
        FlagClear(FLAG_KALOS_IN_HYPER);
    }
    ScriptContext_SetupScript(stage >= 1 ? PW_Debug_EventScript_KalosHyper : PW_Debug_EventScript_KalosRing);
}

// The harness: Unova's game-clear event (Black's CallGameClear): the Hall of Fame, the credits
EMSCRIPTEN_KEEPALIVE void Web_DebugUnovaGameClear(void)
{
    extern void BwScript_DebugGameClear(void);
    BwScript_DebugGameClear();
}

// The harness: where the global script is, as an offset into PW_Kalos_EventScript_Meet / RoomIntro
EMSCRIPTEN_KEEPALIVE void Web_DebugScript(int unused)
{
    extern void PW_DebugScriptContext(const u8 **ptr, u8 *mode, void **native);
    extern const u8 PW_Kalos_EventScript_Meet[], PW_Kalos_EventScript_RoomIntro[], PW_Kalos_EventScript_TalkScene[];
    const u8 *ptr; u8 mode; void *native;
    PW_DebugScriptContext(&ptr, &mode, &native);
    printf("[script] mode %u ptr %u native %u meet+%d room+%d talk+%d\n", mode, (u32)(uintptr_t)ptr, (u32)(uintptr_t)native,
           (int)(ptr - PW_Kalos_EventScript_Meet), (int)(ptr - PW_Kalos_EventScript_RoomIntro), (int)(ptr - PW_Kalos_EventScript_TalkScene));
}

// The harness: the player's Pokémon wins a contest of a category (0 Cool .. 4 Tough): the Contest Hall's
// The Safari Zone's and Bug-Catching Contest's ball gifts (src/pw_balls.c), owed without playing them
#include "pw_extra_save.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugBallRewards(int safari, int sport)
{
    gPwExtraSave.safariReward = safari;
    gPwExtraSave.sportReward = sport;
    printf("[balls] owed safari %d sport %d\n", safari, sport);
}

// Glamor Case prize runs (data/scripts/pw_glamor.inc), without playing the contest
#include "contest.h"
#include "constants/contest.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugGlamorContest(int category)
{
    extern const u8 PW_Debug_EventScript_GlamorContest[];
    gContestPlayerMonIndex = 3;
    gContestFinalStandings[3] = 0;
    gSpecialVar_ContestCategory = category;
    VarSet(VAR_CONTEST_TYPE, CONTEST_TYPE_NPC_NORMAL);
    ScriptContext_SetupScript(PW_Debug_EventScript_GlamorContest);
}

// The harness: start a Master Rank contest (category, bits 0-7) with the lead, as entered at the lobby's counter;
// bits 8-12 the categories already won, bit 16 Hearthome's lobby, bit 17 the player can't win,
// bit 18 only into the hall, for Web_DebugContestAfter
EMSCRIPTEN_KEEPALIVE void Web_DebugContest(int packed)
{
    extern const u8 PW_Debug_EventScript_Contest[];
    u32 i, best = 255;

    for (i = MON_DATA_COOL; i <= MON_DATA_TOUGH; i++)
        SetMonData(&gParties[B_TRAINER_PLAYER][0], i, &best);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SHEEN, &best);
    gPwExtraSave.contestMasterWins = (packed >> 8) & 0x1F;
    gLinkContestFlags = 0;
    gContestMonPartyIndex = 0;
    gSpecialVar_ContestCategory = packed & 0xFF;
    gSpecialVar_ContestRank = CONTEST_RANK_MASTER;
    SetContestants(gSpecialVar_ContestCategory, gSpecialVar_ContestRank);
    CalculateRound1Points(gSpecialVar_ContestCategory);
    gContestMonRound1Points[3] = (packed >> 17) & 1 ? 0 : 3000;
    VarSet(VAR_PW_CONTEST_LOBBY, (packed >> 16) & 1);
    VarSet(VAR_0x8004, (packed >> 18) & 1 ? 2 : 1);
    ScriptContext_SetupScript(PW_Debug_EventScript_Contest);
}

// The harness: in the hall, everything after the results screen, with contestant `winner` (0-3) the winner
EMSCRIPTEN_KEEPALIVE void Web_DebugContestAfter(int winner)
{
    extern const u8 PW_Debug_EventScript_ContestAfter[];
    u32 i;

    for (i = 0; i < CONTESTANT_COUNT; i++)
        gContestFinalStandings[i] = i == winner ? 0 : i < winner ? i + 1 : i;
    ScriptContext_SetupScript(PW_Debug_EventScript_ContestAfter);
}

// The harness: list the active object events (local id, graphics, position, hidden)
EMSCRIPTEN_KEEPALIVE void Web_DebugObjects(int unused)
{
    u32 i, n = 0;
    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *o = &gObjectEvents[i];
        if (!o->active)
            continue;
        n++;
        printf("[obj] %u: local %u gfx %u at %d,%d inv %u sprite %u act %u held %u/%u frozen %u single %u\n", i, o->localId, o->graphicsId,
               o->currentCoords.x - MAP_OFFSET, o->currentCoords.y - MAP_OFFSET, o->invisible, o->spriteId,
               o->movementActionId, o->heldMovementActive, o->heldMovementFinished, o->frozen, o->singleMovementActive);
        if (o->spriteId < MAX_SPRITES)
        {
            struct Sprite *s = &gSprites[o->spriteId];
            printf("[spr]   inUse %u inv %u at %d,%d off %d,%d pal %u tile %u prio %u anim %u/%u paused %u%s", s->inUse, s->invisible,
                   s->x, s->y, s->x2, s->y2, s->oam.paletteNum, s->oam.tileNum, s->oam.priority, s->animNum, s->animCmdIndex,
                   s->animPaused, "\n");
            printf("[pal]   tag %04X faded %04X %04X %04X %04X unfaded %04X %04X %04X %04X\n", GetSpritePaletteTagByPaletteNum(s->oam.paletteNum),
                   gPlttBufferFaded[OBJ_PLTT_ID(s->oam.paletteNum) + 1], gPlttBufferFaded[OBJ_PLTT_ID(s->oam.paletteNum) + 2],
                   gPlttBufferFaded[OBJ_PLTT_ID(s->oam.paletteNum) + 3], gPlttBufferFaded[OBJ_PLTT_ID(s->oam.paletteNum) + 4],
                   gPlttBufferUnfaded[OBJ_PLTT_ID(s->oam.paletteNum) + 1], gPlttBufferUnfaded[OBJ_PLTT_ID(s->oam.paletteNum) + 2],
                   gPlttBufferUnfaded[OBJ_PLTT_ID(s->oam.paletteNum) + 3], gPlttBufferUnfaded[OBJ_PLTT_ID(s->oam.paletteNum) + 4]);
        }
    }
    printf("[obj] %u active\n", n);
}

// The harness: win the current battle (it ends after the next action is chosen); 7 (B_OUTCOME_CAUGHT): catch
// the wild Pokémon instead (it joins the party)
EMSCRIPTEN_KEEPALIVE void Web_DebugWinBattle(int outcome)
{
    if (outcome == B_OUTCOME_CAUGHT)
        GiveCapturedMonToPlayer(&gEnemyParty[0]);
    gBattleOutcome = outcome == B_OUTCOME_CAUGHT || outcome == B_OUTCOME_LOST ? outcome : B_OUTCOME_WON;   // (2: lose it)
}

// The harness: swap the party's lead with another slot
EMSCRIPTEN_KEEPALIVE void Web_DebugSwapLead(int slot)
{
    struct Pokemon tmp;
    if (slot <= 0 || slot >= PARTY_SIZE)
        return;
    tmp = gPlayerParty[0];
    gPlayerParty[0] = gPlayerParty[slot];
    gPlayerParty[slot] = tmp;
}

#include "battle_gimmick.h"
// The harness: change a battler's species on the field (the mid-battle music cut-ins, src/pw_story.c)
EMSCRIPTEN_KEEPALIVE void Web_DebugBattlerSpecies(int battler, int species)
{
    if (battler >= 0 && battler < MAX_BATTLERS_COUNT)
        gBattleMons[battler].species = species;
}

// The harness: mark a battler as Terastallized (no animation)
EMSCRIPTEN_KEEPALIVE void Web_DebugBattlerTera(int battler)
{
    if (battler >= 0 && battler < MAX_BATTLERS_COUNT)
        SetActiveGimmick(battler, GIMMICK_TERA);
}

// The harness: set a party Pokemon's HP (to leave a battle without replacements)
EMSCRIPTEN_KEEPALIVE void Web_DebugPartyHp(int slot, int hp)
{
    if (slot < 0 || slot >= PARTY_SIZE)
        return;
    SetMonData(&gPlayerParty[slot], MON_DATA_HP, &hp);
}

#include "battle_ai_switch.h"
#include "battle_ai_util.h"

// The harness: which party Pokemon the AI would send into each foe battler after a knockout
EMSCRIPTEN_KEEPALIVE void Web_DebugAiSwitchPick(void)
{
    for (u32 b = 0; b < gBattlersCount; b++)
    {
        enum BattlerId in1, in2;
        if (IsOnPlayerSide(b))
            continue;
        GetActiveBattlerIds(b, &in1, &in2);
        printf("aipick %u: best %u | on field:", b, GetMostSuitableMonToSwitchInto(b, SWITCH_AFTER_KO));
        for (u32 slot = 0; slot < PARTY_SIZE; slot++)
            printf(" %u", IsPartyMonOnFieldOrChosenToSwitch(b, slot, in1, in2));
        printf("\n");
    }
}

// The harness: the opponent's team as built (species, level, held item, Tera Type, Dynamax level,
// Gigantamax factor, moves), to check the important trainers' mechanics (src/pw_ace_gimmicks.c)
EMSCRIPTEN_KEEPALIVE void Web_DebugEnemyParty(int unused)
{
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][i];
        if (GetMonData(mon, MON_DATA_SPECIES) == SPECIES_NONE)
            continue;
        emscripten_log(1, "[enemy] %u: species %u lv %u item %u tera %u dmax %u gmax %u moves %u %u %u %u", i,
            GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_LEVEL), GetMonData(mon, MON_DATA_HELD_ITEM),
            GetMonData(mon, MON_DATA_TERA_TYPE), GetMonData(mon, MON_DATA_DYNAMAX_LEVEL), GetMonData(mon, MON_DATA_GIGANTAMAX_FACTOR),
            GetMonData(mon, MON_DATA_MOVE1), GetMonData(mon, MON_DATA_MOVE2), GetMonData(mon, MON_DATA_MOVE3), GetMonData(mon, MON_DATA_MOVE4));
    }
}

// The harness: 40 rolls of src/pw_forms.c's wild form for `species` (here), then the map's wild form/extras, then
// Spewpa's evolution pattern for 40 personalities
EMSCRIPTEN_KEEPALIVE void Web_DebugFormRolls(int species)
{
    extern u16 PW_WildForm(u16 species);
    extern u16 PW_WildForms(u16 species, u8 *level);
    extern u16 PW_EvoForm(u16 target, u32 personality);
    u32 i;
    u8 level;
    for (i = 0; i < 40; i++)
    {
        level = 5;
        emscripten_log(1, "[form] %u wild %u table %u lv %u evo %u", species, PW_WildForm(species), PW_WildForms(species, &level), level,
                       PW_EvoForm(SPECIES_VIVILLON_ICY_SNOW, Random32()));
    }
}

// The harness: show every trainer with this picture (-1: their own), to see pictures in battle
extern u16 gWebDebugTrainerPic;
EMSCRIPTEN_KEEPALIVE void Web_DebugTrainerPic(int pic)
{
    gWebDebugTrainerPic = pic < 0 ? 0xFFFF : pic;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugTrainerBattle(int trainerId, int type)
{
    if (type == 0)
        type = 1 + GetTrainerBattleType(trainerId);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    if (type >= 2)
        gBattleTypeFlags |= BATTLE_TYPE_DOUBLE;
    if (type == 3)
        gBattleTypeFlags |= BATTLE_TYPE_TRIPLE;
    TRAINER_BATTLE_PARAM.opponentA = trainerId;
    TRAINER_BATTLE_PARAM.opponentB = 0xFFFF;
    CreateNPCTrainerPartyFromTrainer(gParties[B_TRAINER_OPPONENT_A], GetTrainerStructFromId(trainerId));
    gBattleEnvironment = BattleSetup_GetEnvironmentId();
    CalculateEnemyPartyCount();
    BattleSetup_StartTrainerBattle_Debug();
}

// The harness: the debug menu's "Battle: Teddiursa+2" (three of XD's Shadow Pokémon), with the Snag Arm
// and Master Balls in the Bag, to snag one while the trainer has more
#include "shadow_pokemon.h"
#include "debug.h"
#include "constants/shadow_pokemon.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugShadowBattle(int count)
{
    static const u16 ids[] = {SHADOW_XD_TEDDIURSA, SHADOW_XD_SPHEAL, SHADOW_XD_MAKUHITA};
    int i;

    if (count < 1 || count > 3)
        count = 3;
    ZeroEnemyPartyMons();
    ClearBattleShadowInfo();
    for (i = 0; i < count; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][i];
        CreateXDShadowMon(mon, ids[i], OTID_STRUCT_RANDOM_NO_SHINY);
        SetBattleShadowInfo(GetMonData(mon, MON_DATA_PERSONALITY), gShadowPokemonInfo[ids[i]].heartMax, ids[i]);
    }
    if (!CheckBagHasItem(ITEM_SNAG_ARM, 1))
        AddBagItem(ITEM_SNAG_ARM, 1);
    AddBagItem(ITEM_MASTER_BALL, 5);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    gDebugAIFlags = 0;
    gIsDebugBattle = TRUE;
    gBattleEnvironment = BattleSetup_GetEnvironmentId();
    CalculateEnemyPartyCount();
    BattleSetup_StartTrainerBattle_Debug();
}

// The harness: the battle's state, to find where a battle stops ("[t]" lines name the functions)
#include "battle.h"
#include "battle_controllers.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugBattle(int unused)
{
    u32 i;
    printf("[battle] execFlags=%x instr=%u cmd=%u terrain=%u timer=%u turn=%u fieldStatuses=%x\n",
           (u32)gBattleControllerExecFlags, (u32)(uintptr_t)gBattlescriptCurrInstr, gBattlescriptCurrInstr ? gBattlescriptCurrInstr[0] : 0,
           gFieldTimers.terrain, gFieldTimers.terrainTimer, gBattleTurnCounter, (u32)gFieldStatuses);
    printf("[t] mainfunc %u\n", (unsigned)(uintptr_t)gBattleMainFunc);
    if (gBattlescriptCurrInstr)
        printf("[t] bscmd %u\n", (unsigned)(uintptr_t)gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]);
    {
        extern void Web_DebugTextPrinters(void);
        extern void Web_PrintHeap(void);
        Web_DebugTextPrinters();
        Web_PrintHeap();
    }
    for (i = 0; i < gBattlersCount; i++)
    {
        printf("[battle] battler %u species %u hp %u\n", i, gBattleMons[i].species, gBattleMons[i].hp);
        printf("[t] controller%u %u\n", i, (unsigned)(uintptr_t)gBattlerControllerFuncs[i]);
    }
}

// The harness: a Hoenn post-game save made ready for the Alola finale (Darkness over One Island): the
// Island Challenge won, the wormholes closed, Popplio's line as the Alola partner, the Z-Crystals, the
// party at level 68, and one step left before Gladion's call
#include "constants/vars.h"
#include "constants/opponents.h"
#include "constants/flags.h"
#include "event_data.h"
#include "pokemon_storage_system.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugAlolaPreFinale(int unused)
{
    static const u16 sItems[] = {
        ITEM_Z_POWER_RING, ITEM_NORMALIUM_Z, ITEM_FIRIUM_Z, ITEM_ELECTRIUM_Z, ITEM_WATERIUM_Z, ITEM_GRASSIUM_Z,
        ITEM_FAIRIUM_Z, ITEM_GHOSTIUM_Z, ITEM_FIGHTINIUM_Z, ITEM_ROCKIUM_Z, ITEM_DARKINIUM_Z, ITEM_GROUNDIUM_Z,
        ITEM_POISONIUM_Z, ITEM_BUGINIUM_Z, ITEM_STEELIUM_Z, ITEM_FLYINIUM_Z, ITEM_PSYCHIUM_Z, ITEM_ICIUM_Z,
        ITEM_DRAGONIUM_Z, ITEM_PRIMARIUM_Z, ITEM_ALORAICHIUM_Z, ITEM_TAPUNIUM_Z,
    };
    u32 i, t;

    VarSet(VAR_PW_ALOLA, ALOLA_CHAMPION);
    VarSet(VAR_PW_ALOLA_STARTER, SPECIES_POPPLIO);
    VarSet(VAR_PW_ALOLA_HOLES, (1 << ALOLA_HOLE_COUNT) - 1);
    VarSet(VAR_PW_ALOLA_HOLE, 0);
    VarSet(VAR_PW_ALOLA_FINALE, FINALE_COUNTING);
    VarSet(VAR_PW_ALOLA_STEPS, 499);
    VarSet(VAR_PW_ALOLA_LEGEND, 0);
    VarSet(VAR_PW_ALOLA_EGG, EGG_NONE);
    for (i = FLAG_PW_ALOLA_HAU_1_DONE; i <= FLAG_PW_ALOLA_GLADION_GIFT; i++)
        FlagSet(i);
    FlagSet(FLAG_PW_ALOLA_TAPUNIUM);
    for (t = ALOLA_TRAINERS_START; t <= ALOLA_TRAINERS_END; t++)
        FlagSet(GetTrainerFlagId(t));
    for (i = 0; i < ARRAY_COUNT(sItems); i++)
        if (!CheckBagHasItem(sItems[i], 1))
            AddBagItem(sItems[i], 1);

    // Popplio's line in Manectric's place, everyone at level 68
    ZeroMonData(&gPlayerParty[4]);
    CompactPartySlots();
    CalculatePlayerPartyCount();
    ScriptGiveMon(SPECIES_PRIMARINA, 68, ITEM_NONE);
    for (i = 0; i < gPlayerPartyCount; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        u16 species = GetMonData(mon, MON_DATA_SPECIES);
        u32 exp = gExperienceTables[gSpeciesInfo[species].growthRate][68];
        SetMonData(mon, MON_DATA_EXP, &exp);
        CalculateMonStats(mon);
    }
    HealPlayerParty();
    emscripten_log(1, "[alola] ready for the finale: party %d, steps %d", gPlayerPartyCount, VarGet(VAR_PW_ALOLA_STEPS));
}

// The harness: a scripted wild battle beside an Alola partner: species | (species2 << 16) (species2 0 = one
// wild Pokémon), level 72, Hau as the partner (as the fused Necrozma battle)
#include "constants/battle_partner.h"
static u16 sDebugPartner = PARTNER_PW_ALOLA_HAU;

// The harness: who fights beside the player in Web_DebugPartnerWild (a PARTNER_ id)
EMSCRIPTEN_KEEPALIVE void Web_DebugPartnerId(int partner)
{
    sDebugPartner = partner;
}

EMSCRIPTEN_KEEPALIVE void Web_DebugPartnerWild(int packed)
{
    u16 species = packed & 0xFFFF, species2 = (packed >> 16) & 0xFFFF;
    if (species2)
        CreateScriptedDoubleWildMon(species, 72, ITEM_NONE, species2, 72, ITEM_NONE);
    else
        CreateScriptedWildMon(species, 72, ITEM_NONE);
    if (species2 && species2 == species)   // the same species twice: the second one fainted (the fused Necrozma)
    {
        extern void PW_AlolaLoneWildMon(void);
        PW_AlolaLoneWildMon();
    }
    gSpecialVar_0x8008 = sDebugPartner;
    emscripten_log(1, "[alola] partner battle: %d and %d", species, species2);
    BattleSetup_StartPwPartnerWildBattle();
}

// The harness: mark a trainer beaten (trainer flags past the old range live elsewhere: GetTrainerFlagId)
EMSCRIPTEN_KEEPALIVE void Web_DebugBeatTrainer(int trainerId)
{
    extern void SetTrainerFlag(u16 trainerId);
    SetTrainerFlag(trainerId);
}

// The harness: the Shadow story's state (mission, step, follower)
EMSCRIPTEN_KEEPALIVE void Web_DebugShadowState(int unused)
{
    extern bool32 PlayerHasFollowerNPC(void);
    printf("[shadow] mission %u step %u follower %u blaine %u\n", VarGet(VAR_PW_SHADOW_MISSION), VarGet(VAR_PW_SHADOW_STEP),
           PlayerHasFollowerNPC(), FlagGet(FLAG_SHADOW_K9_BLAINE));
}

// The harness: party slot `slot` becomes a Shadow Pokémon (-1: none does); says what the party is
// The harness: the first Pokémon holds an item (-1: only print its species and item)
EMSCRIPTEN_KEEPALIVE void Web_DebugHold(int item)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][0];
    u16 held = item;

    if (item >= 0)
        SetMonData(mon, MON_DATA_HELD_ITEM, &held);
    printf("[hold] species %d level %d item %d\n", (int)GetMonData(mon, MON_DATA_SPECIES), (int)GetMonData(mon, MON_DATA_LEVEL), (int)GetMonData(mon, MON_DATA_HELD_ITEM));
}

// The harness: the Bag and the PC (src/pw_bag_save.c). 0: says what they hold; 1: fills them (every item there is,
// a Pokémon in every Box slot); 2: a save that skips the PC (the Battle Frontier's kind)
#include "pw_bag_save.h"
EMSCRIPTEN_KEEPALIVE void Web_DebugStore(int what)
{
    u32 i, p, failed = 0, sum = 0, mons = 0;

    if (what == 1)
    {
        for (i = 1; i < ITEMS_COUNT; i++)
        {
            bool32 one = GetItemPocket(i) == POCKET_KEY_ITEMS || GetItemPocket(i) == POCKET_TM_HM;
            if (GetItemPocket(i) >= POCKETS_COUNT || GetItemName(i)[0] == EOS || GetItemName(i)[0] == CHAR_QUESTION_MARK)
                continue;
            if (!AddBagItem(i, one ? 1 : 1 + i % 50))
                failed++, printf("[store] no room for item %d\n", (int)i);
            if (GetItemPocket(i) != POCKET_KEY_ITEMS && !AddPCItem(i, 1 + i % 50))
                failed++, printf("[store] no PC room for item %d\n", (int)i);
        }
        for (i = 0; i < TOTAL_BOXES_COUNT * IN_BOX_COUNT; i++)
        {
            struct Pokemon mon;
            CreateMon(&mon, 1 + i % 900, 5 + i / 30, i * 7919 + 1, OTID_STRUCT_PLAYER_ID);
            SetBoxMonAt(i / IN_BOX_COUNT, i % IN_BOX_COUNT, &mon.box);
        }
    }
    if (what == 2)
        TrySavingData(SAVE_LINK);
    for (p = 0; p < POCKETS_COUNT; p++)
    {
        u32 used = 0, total = 0;
        for (i = 0; i < gBagPockets[p].capacity; i++)
            if (GetBagItemId(p, i) != ITEM_NONE)
                used++, total += GetBagItemQuantity(p, i) * (i + 1) + GetBagItemId(p, i);
        printf("[store] pocket %d: %d of %d slots, sum %d\n", (int)p, (int)used, (int)gBagPockets[p].capacity, (int)total);
    }
    for (i = 0; i < PC_ITEMS_COUNT; i++)
        sum += gPwBag.pcItems[i].itemId * 3 + gPwBag.pcItems[i].quantity * (i + 1);
    printf("[store] PC items %d, sum %d; no room for %d\n", (int)CountUsedPCItemSlots(), (int)sum, (int)failed);
    for (sum = 0, i = 0; i < sizeof(gPokemonStoragePtr->boxes); i++)
        sum = sum * 31 + ((u8 *)gPokemonStoragePtr->boxes)[i];
    for (i = 0; i < TOTAL_BOXES_COUNT; i++)
        mons += CountMonsInBox(i);
    for (p = 0, i = 0; i < sizeof(gPokemonStoragePtr->boxNames); i++)
        p = p * 31 + ((u8 *)gPokemonStoragePtr->boxNames)[i];
    printf("[store] Pokemon in the PC %d, checksum %08x, names %08x, wallpaper of the last %d, the box on show %d\n",
           (int)mons, (unsigned)sum, (unsigned)p, gPokemonStoragePtr->boxWallpapers[TOTAL_BOXES_COUNT - 1], gPokemonStoragePtr->currentBox);
}

// The harness: the in-game hour (0-23), by the save's own offset from the real clock
EMSCRIPTEN_KEEPALIVE void Web_DebugHour(int hour)
{
    RtcCalcLocalTime();
    RtcCalcLocalTimeOffset(gLocalTime.days, hour, 30, 0);
}

EMSCRIPTEN_KEEPALIVE void Web_DebugMakeShadow(int slot)
{
    printf("[shadowmon] in-game hour %d, time of day %d\n", (int)(GetTimeOfDay(), gLocalTime.hours), GetTimeOfDay());
    u32 i;

    if (slot >= 100)        // (an Egg)
    {
        bool32 egg = TRUE;

        SetMonData(&gPlayerParty[slot - 100], MON_DATA_IS_EGG, &egg);
    }
    else if (slot >= 0)
        RegisterPlayerShadowMon(&gPlayerParty[slot], MakeMonShadow(&gPlayerParty[slot], SHADOW_GENERIC, 0, FALSE), SHADOW_GENERIC);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gPlayerParty[i];
        struct ShadowState *state = GetBoxMonShadowState(&mon->box);

        if (GetMonData(mon, MON_DATA_SPECIES) != SPECIES_NONE)
            printf("[shadowmon] %u species %u level %u (%u) shadow %u heart %d/%d banked %d nature %u\n", i, GetMonData(mon, MON_DATA_SPECIES), GetMonData(mon, MON_DATA_LEVEL),
                   GetMonEvolutionLevel(mon), IsMonShadow(mon), state ? state->heart : -1, state ? state->heartMax : -1, state ? (int)state->bankedExp : -1, GetNature(mon));
    }
}

// The harness: every species' and move's battle data, for tools/pokemon_world/worlds.py
EMSCRIPTEN_KEEPALIVE void Web_DebugDumpBattleData(int moves)
{
    u32 i;
    if (moves)
    {
        for (i = 1; i < MOVES_COUNT; i++)
            printf("[dm] %d %d %d %d %d %d %d %d\n", i, gMovesInfo[i].power, gMovesInfo[i].type, gMovesInfo[i].category,
                   gMovesInfo[i].accuracy, gMovesInfo[i].effect, gMovesInfo[i].priority, gMovesInfo[i].target);
        return;
    }
    for (i = 1; i < NUM_SPECIES; i++)
        printf("[ds] %d %d %d %d %d %d %d %d %d %d %d %d\n", i, gSpeciesInfo[i].baseHP, gSpeciesInfo[i].baseAttack,
               gSpeciesInfo[i].baseDefense, gSpeciesInfo[i].baseSpeed, gSpeciesInfo[i].baseSpAttack, gSpeciesInfo[i].baseSpDefense,
               gSpeciesInfo[i].types[0], gSpeciesInfo[i].types[1], gSpeciesInfo[i].abilities[0], gSpeciesInfo[i].abilities[1],
               gSpeciesInfo[i].abilities[2]);
}

// The harness, for the World Championships: 1 the Sinnoh Frontier's silver Prints (a bit each), 2 its gold ones
int PW_WorldsDebug(int what, int value);   // src/pw_worlds.c
EMSCRIPTEN_KEEPALIVE int Web_DebugWorlds(int what, int value)
{
    if (what == 18)     // every place in the Badge Case but Unova's Trio and Freeze (value: those too)
    {
        static const u16 sAlola[] = {
            TRAINER_PW_ALOLA_ILIMA, TRAINER_PW_ALOLA_LANA, TRAINER_PW_ALOLA_KIAWE, TRAINER_PW_ALOLA_MALLOW,
            TRAINER_PW_ALOLA_SOPHOCLES, TRAINER_PW_ALOLA_ACEROLA, TRAINER_PW_ALOLA_MINA,
        };
        static const u16 sPaldea[] = {
            FLAG_PW_PALDEA_BADGE_KATY, FLAG_PW_PALDEA_BADGE_BRASSIUS, FLAG_PW_PALDEA_BADGE_IONO, FLAG_PW_PALDEA_BADGE_KOFU,
            FLAG_PW_PALDEA_BADGE_LARRY, FLAG_PW_PALDEA_BADGE_RYME, FLAG_PW_PALDEA_BADGE_TULIP, FLAG_PW_PALDEA_BADGE_GRUSHA,
        };
        for (int i = 0; i < 8; i++)
        {
            FlagSet(FLAG_KANTO_BADGE01_GET + i);
            FlagSet(FLAG_JOHTO_BADGE01_GET + i);
            FlagSet(FLAG_BADGE01_GET + i);
            FlagSet(FLAG_SINNOH_BADGE01_GET + i);
            FlagSet(FLAG_UNOVA2_BADGE01_GET + i);
            if (value)      // and both of Galar's leaders where there are two
            {
                FlagSet(FLAG_UNOVA_BADGE01_GET + i);
                SetTrainerFlag(TRAINER_SWSH_27);
                SetTrainerFlag(TRAINER_SWSH_417);
                SetTrainerFlag(TRAINER_SWSH_49);
                SetTrainerFlag(TRAINER_SWSH_420);
            }
            FlagSet(FLAG_KALOS_GYM_AFTER + i);
            if (i < 6)
                FlagSet(FLAG_SWSH_0821 + i);
            FlagSet(sPaldea[i]);
            if (i < 7)
            {
                SetTrainerFlag(sAlola[i]);
                FlagSet(FLAG_SYS_TOWER_SILVER + i * 2);
            }
        }
        FlagSet(FLAG_SWSH_0820);
        FlagSet(FLAG_SWSH_0827);
        FlagSet(FLAG_PW_UNOVA_TIME_SKIP);
        FlagSet(FLAG_KALOS_JOINED);
        gPwExtraSave.snf.silver = 0xFF;
        return IsBadgeCaseFull();
    }
    if (what >= 10)
        return PW_WorldsDebug(what, value);
    if (what == 1)
        gPwExtraSave.snf.silver = value;
    if (what == 2)
        gPwExtraSave.snf.gold = value;
    return 0;
}
