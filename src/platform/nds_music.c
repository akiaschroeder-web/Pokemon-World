// Pokémon World, web port: Unova's music as the DS plays it.
//
// Songs of Pokémon Black and Black 2 (MUS_BW_*, MUS_B2_*) are played by the page with the DS's own rules
// (platform/web/nds_music.js; the songs are made by tools/pokemon_world/bw/nds_music.py). Here the m4a version of
// the song keeps running on the BGM player, silent: starting, stopping, fades, ducking and the pause under a
// fanfare work as for any song. It is heard only where the page can't play the other.
//
// This also does what Black's field does with a song's tracks (its "interactive sound", arm9 0x0202aaf4-0x0202c72a):
// the drums that come in while you walk, the songs that change near a Gym or on the way to the League, the house
// musicians who join in when you ask them to, and the slower, lower music deeper in a cave.
#include <emscripten.h>
#include "global.h"
#include "bw_rail.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "m4a.h"
#include "main.h"
#include "overworld.h"
#include "gba/m4a_internal.h"
#include "constants/songs.h"
#include "platform/nds_music.h"
#include "platform/web3d.h"

struct NdsSong { u16 song; u8 kind; u16 id; };
struct NdsPlace { u16 zone; s16 pos[3]; u8 volume[6]; u8 distance[3][6]; };
struct NdsRoom { u16 zone, on, off, frames; };
struct NdsCave { u16 zone; s16 pitch; u16 tempo; };
struct NdsLayers { u16 song; u16 masks[9]; u8 count; u16 zones[10]; };
#include "../data/nds_music.h"

enum { KIND_WALK = 2, KIND_PLACE, KIND_BRIDGE, KIND_CAVE, KIND_LAYERS = 7, KIND_ROOM };
#define TRACKS_WALK 0x0300
#define TRACKS_DRUMS 0x0300
#define NUM_TRACKS 16

static u8 sVolume[NUM_TRACKS];      // each track's volume now (0-127)
static u8 sTarget[NUM_TRACKS];
static u8 sSpeed;                   // how much it may change in a frame
static s16 sPitch[NUM_TRACKS];
static u16 sTempo;
static u16 sLayersOn;               // a house's musicians who are playing (bit per layer)
static u16 sLayersSong;
static bool8 sMuted;

EM_JS(int, Web_NdsMusic, (int song, int restart, int volume, const u8 *layers, const s16 *pitches, int tempo), {
    return Module.pwNdsMusic ? Module.pwNdsMusic(song, restart, volume, HEAPU8.subarray(layers, layers + 16),
                                                 HEAP16.subarray(pitches >> 1, (pitches >> 1) + 16), tempo) : 0;
});

// The sound mixer asks: this player's song is being played by the page
bool32 NdsMusic_Muted(const struct MusicPlayerTrack *track)
{
    return sMuted && track >= gMPlayInfo_BGM.tracks && track < gMPlayInfo_BGM.tracks + gMPlayInfo_BGM.trackCount;
}

static void SetTracks(u8 *volumes, u16 mask, u8 volume)
{
    u32 i;
    for (i = 0; i < NUM_TRACKS; i++)
        if (mask & (1 << i))
            volumes[i] = volume;
}

// The volume at a distance: the table's steps, with a straight line between them
static u32 AtDistance(const u8 *distance, const u8 *volume, u32 d)
{
    u32 i;
    if (d >= distance[0])
        return volume[0];
    for (i = 1; i < 6; i++)
    {
        if (d >= distance[i])
        {
            u32 span = distance[i - 1] - distance[i];
            return span == 0 ? volume[i] : (volume[i - 1] * (d - distance[i]) + volume[i] * (distance[i - 1] - d)) / span;
        }
    }
    return volume[5];
}

static const struct NdsLayers *LayersOf(u32 game, u32 id)
{
    u32 i;
    const struct NdsLayers *table = game == 2 ? sNdsLayers2 : sNdsLayers1;
    u32 count = game == 2 ? ARRAY_COUNT(sNdsLayers2) : ARRAY_COUNT(sNdsLayers1);
    for (i = 0; i < count; i++)
        if (table[i].song == id)
            return &table[i];
    return NULL;
}

// Black's ISSSwitchEnable / Disable / Query (src/bw_script.c): a musician of the house joins in or stops
void NdsMusic_SetLayer(u32 layer, bool32 on)
{
    if (layer < 9)
        sLayersOn = on ? sLayersOn | (1 << layer) : sLayersOn & ~(1 << layer);
}

bool32 NdsMusic_LayerOn(u32 layer)
{
    return layer < 9 && (sLayersOn & (1 << layer)) != 0;
}

// What Black's field does with the tracks of this kind of song
static void FieldRules(const struct NdsSong *song, bool32 start)
{
    u32 i, game = 0, zone = 0;
    s32 x = 0, z = 0;

    if (start)
    {
        memset(sVolume, 127, sizeof(sVolume));
        memset(sTarget, 127, sizeof(sTarget));
        memset(sPitch, 0, sizeof(sPitch));
        sTempo = 256;
        sSpeed = 2;
        if (song->kind == KIND_WALK || song->kind == KIND_PLACE)
        {
            SetTracks(sVolume, TRACKS_WALK, 0);
            SetTracks(sTarget, TRACKS_WALK, 0);
        }
        // the lorries and trains of the bridges: no tracks of theirs until one is near
        else if (song->kind == KIND_BRIDGE)
        {
            u16 mask = song->id == 1055 ? 0x3C0 : 0x380;
            SetTracks(sVolume, mask, 0);
            SetTracks(sTarget, mask, 0);
        }
    }
    if (!Web3D_PlayerPlace(&game, &zone, &x, &z) || game > 2)
        return;

    switch (song->kind)
    {
    case KIND_WALK:
        if (gMain.callback2 != CB2_Overworld)
            break;
        sSpeed = 8;
        SetTracks(sTarget, TRACKS_WALK, gPlayerAvatar.runningState == MOVING || BwRail_PlayerMoving() ? 127 : 0);
        break;
    case KIND_PLACE:
    {
        const struct NdsPlace *table = game == 2 ? sNdsPlaces2 : sNdsPlaces1;
        u32 count = game == 2 ? ARRAY_COUNT(sNdsPlaces2) : ARRAY_COUNT(sNdsPlaces1);
        for (i = 0; i < count && table[i].zone != zone; i++)
            ;
        sSpeed = 2;
        SetTracks(sTarget, TRACKS_WALK, i == count ? 0 :
                  AtDistance(table[i].distance[0], table[i].volume, abs(x - table[i].pos[0]))
                  * AtDistance(table[i].distance[2], table[i].volume, abs(z - table[i].pos[2])) / 127);
        break;
    }
    case KIND_CAVE:
    {
        const struct NdsCave *table = game == 2 ? sNdsCaves2 : sNdsCaves1;
        u32 count = game == 2 ? ARRAY_COUNT(sNdsCaves2) : ARRAY_COUNT(sNdsCaves1);
        for (i = 0; i < count && table[i].zone != zone; i++)
            ;
        if (i < count)
        {
            u32 t;
            sTempo = table[i].tempo;
            for (t = 0; t < NUM_TRACKS; t++)
                sPitch[t] = TRACKS_DRUMS & (1 << t) ? 0 : table[i].pitch;
        }
        break;
    }
    case KIND_LAYERS:
    {
        const struct NdsLayers *l = LayersOf(game, song->id);
        if (l == NULL)
            break;
        // (the musicians stop when the song does)
        if (start || sLayersSong != song->id)
        {
            sLayersSong = song->id;
            sLayersOn = 1;
            SetTracks(sVolume, 0xFFFF & ~l->masks[0], 0);
        }
        sSpeed = 2;
        for (i = 0; i < 9; i++)
            SetTracks(sTarget, l->masks[i], sLayersOn & (1 << i) ? 127 : 0);
        break;
    }
    case KIND_ROOM:
    {
        const struct NdsRoom *table = game == 2 ? sNdsRooms2 : sNdsRooms1;
        u32 count = game == 2 ? ARRAY_COUNT(sNdsRooms2) : ARRAY_COUNT(sNdsRooms1);
        for (i = 0; i < count && table[i].zone != zone; i++)
            ;
        if (i == count)
            break;
        sSpeed = table[i].frames ? DIV_ROUND_UP(127, table[i].frames) : 127;
        SetTracks(sTarget, table[i].on, 127);
        SetTracks(sTarget, table[i].off, 0);
        if (start)
            memcpy(sVolume, sTarget, sizeof(sVolume));
        break;
    }
    }
}

// Every V-blank (web.c)
void NdsMusic_Update(void)
{
    static const struct SongHeader *sHeader;
    static s32 sSong = -1;
    static u32 sClock;
    struct MusicPlayerInfo *mp = &gMPlayInfo_BGM;
    bool32 start;
    u32 i;

    if (!(mp->status & MUSICPLAYER_STATUS_TRACK) || !(mp->tracks[0].flags & MPT_FLG_EXIST))
    {
        // (a song that has ended, or none: what it has left to play of itself is heard to the end)
        if (mp->songHeader != sHeader || mp->status == 0 || !(mp->status & MUSICPLAYER_STATUS_TRACK))
            sSong = -1;
    }
    start = mp->songHeader != sHeader || mp->clock < sClock || sSong < 0;
    if (mp->songHeader != sHeader || (sSong < 0 && (mp->status & MUSICPLAYER_STATUS_TRACK)))
    {
        sHeader = mp->songHeader;
        sSong = -1;
        for (i = 0; i < ARRAY_COUNT(sNdsSongs); i++)
        {
            if (gSongTable[sNdsSongs[i].song].header == sHeader)
            {
                sSong = i;
                break;
            }
        }
    }
    sClock = mp->clock;
    if (sSong < 0 || !(mp->status & MUSICPLAYER_STATUS_TRACK))
    {
        sMuted = FALSE;
        Web_NdsMusic(0, 0, 0, sVolume, sPitch, 256);
        return;
    }
    FieldRules(&sNdsSongs[sSong], start);
    for (i = 0; i < NUM_TRACKS; i++)
    {
        if (sVolume[i] < sTarget[i])
            sVolume[i] = min(sVolume[i] + sSpeed, sTarget[i]);
        else if (sVolume[i] > sTarget[i])
            sVolume[i] = max(sVolume[i] - sSpeed, sTarget[i]);
    }
    sMuted = Web_NdsMusic(sSong + 1, start, mp->status & MUSICPLAYER_STATUS_PAUSE ? 0 : mp->tracks[0].volX, sVolume, sPitch, sTempo) != 0;
}
