#ifndef GUARD_PW_STORY_H
#define GUARD_PW_STORY_H

// Pokémon World: the Paldea story and the side stories (src/pw_story.c)
extern bool8 gPwStoryWildTera;
bool8 PW_StoryVisFlag(u16 id);
const u8 *PW_StoryFrameScript(void);   // a story scene waiting on this map (TryRunOnFrameMapScript)
void PW_StoryScaleParty(u16 trainerId, struct Pokemon *party, u32 count);

// Pecharunt's hold on Violet City (all three of the Loyal Three dealt with, Pecharunt not yet)
bool32 PW_PecharuntTownAt(u8 mapGroup, u8 mapNum);   // Mochi Mayhem plays on this map
bool32 PW_PecharuntHere(void);                       // the player's on one of its maps
void PW_PecharuntTintPalette(u16 paletteTag, u8 paletteNum);   // an object palette just loaded: purple, but not the player's
void PW_PecharuntSpawnTemplate(struct ObjectEventTemplate *template, u8 mapGroup, u8 mapNum);   // its people stand still
void PW_ReloadObjectEventPalettes(void);   // src/event_object_movement.c: every object palette as it was loaded
void PW_PecharuntFrame(void);                        // they spin back and forth in place
const u8 *PW_PecharuntTalkScript(u8 objectEventId, const u8 *script);   // and only talk about mochi

#endif // GUARD_PW_STORY_H
