#ifndef GUARD_PLATFORM_NDS_MUSIC_H
#define GUARD_PLATFORM_NDS_MUSIC_H

// Unova's music as the DS plays it (src/platform/nds_music.c)
struct MusicPlayerTrack;
#ifdef PLATFORM_WEB
void NdsMusic_Update(void);
bool32 NdsMusic_Muted(const struct MusicPlayerTrack *track);
void NdsMusic_SetLayer(u32 layer, bool32 on);
bool32 NdsMusic_LayerOn(u32 layer);
#else
static inline void NdsMusic_SetLayer(u32 layer, bool32 on) {}
static inline bool32 NdsMusic_LayerOn(u32 layer) { return FALSE; }
#endif

#endif
