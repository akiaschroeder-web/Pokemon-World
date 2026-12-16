#ifndef GUARD_PW_STORY_H
#define GUARD_PW_STORY_H

// Pokémon World: the Paldea story and the side stories (src/pw_story.c)
extern bool8 gPwStoryWildTera;
bool8 PW_StoryVisFlag(u16 id);
const u8 *PW_StoryFrameScript(void);   // a story scene waiting on this map (TryRunOnFrameMapScript)
void PW_StoryScaleParty(u16 trainerId, struct Pokemon *party, u32 count);

#endif // GUARD_PW_STORY_H
