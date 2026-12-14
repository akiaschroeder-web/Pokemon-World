#ifndef GUARD_PW_BIG_MON_PICS_H
#define GUARD_PW_BIG_MON_PICS_H

// Pokémon World: Pokémon pictures bigger than 64x64 (src/pw_big_mon_pics.c)
#define MON_BIG_PIC_WIDTH 96
#define MON_BIG_PIC_SIZE (MON_BIG_PIC_WIDTH * MON_BIG_PIC_WIDTH / 2)

const u32 *GetBigMonFrontPic(u32 species);   // NULL: none
void SetBigMonPicAt(const void *data, bool32 big);
bool32 IsBigMonPicAt(const void *data);
bool32 IsBigMonPicDestination(const void *dest);   // a battler's or a sprite manager's picture buffer (src/pokemon.c)
struct SpriteTemplate;
void UseBigMonPicTemplate(struct SpriteTemplate *template);

#endif // GUARD_PW_BIG_MON_PICS_H
