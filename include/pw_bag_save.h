#ifndef GUARD_PW_BAG_SAVE_H
#define GUARD_PW_BAG_SAVE_H

// Pokémon World: the Bag and the PC's items (far bigger than SaveBlock1 has room for), and the PC's Boxes after
// the first 14. Each has save sectors of its own at the end of the save (src/pw_bag_save.c, include/save.h).

#include "pokemon_storage_system.h"

struct PwBagSave
{
    u32 magic;
    struct Bag bag;                             // quantities encrypted in memory, plain in the save
    struct ItemSlot pcItems[PC_ITEMS_COUNT];
};
extern struct PwBagSave gPwBag;

struct PwBoxesSave   // only in the save: in memory they are in gPokemonStoragePtr with the others
{
    u32 magic;
    u8 names[TOTAL_BOXES_COUNT - SAVED_BOXES_COUNT][BOX_NAME_LENGTH + 1];
    u8 wallpapers[TOTAL_BOXES_COUNT - SAVED_BOXES_COUNT];
    struct BoxPokemon boxes[TOTAL_BOXES_COUNT - SAVED_BOXES_COUNT][IN_BOX_COUNT];
};

extern struct SavedPokemonStorage gSavedStorage;   // the PC as a save slot holds it
extern struct PwBagSave gSavedBag;
extern struct PwBoxesSave gSavedBoxes;

void PwBagSave_Pack(void);       // before writing
void PwBoxesSave_Pack(void);
void PwBagSave_Loaded(bool32 ok);    // after reading
void PwBoxesSave_Loaded(bool32 ok);

#endif // GUARD_PW_BAG_SAVE_H
