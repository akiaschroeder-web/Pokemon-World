// Pokémon World: the bigger Bag and PC in the save (include/pw_bag_save.h). A save slot's own layout didn't change:
// it holds the PC's first 14 Boxes and, in SaveBlock1, the first slots of the Bag. The rest is in sectors after it.
// A save from before has none of those: its Bag and Boxes are taken from the slot.
#include "global.h"
#include "item.h"
#include "load_save.h"
#include "pokemon_storage_system.h"
#include "pw_bag_save.h"

#define PW_BAG_MAGIC    0x47414250   // "PBAG"
#define PW_BOXES_MAGIC  0x584F4250   // "PBOX"

EWRAM_DATA struct PwBagSave gPwBag = {0};
EWRAM_DATA struct SavedPokemonStorage gSavedStorage = {0};
EWRAM_DATA struct PwBagSave gSavedBag = {0};
EWRAM_DATA struct PwBoxesSave gSavedBoxes = {0};

#define BAG_SLOTS ((s32)(sizeof(struct Bag) / sizeof(struct ItemSlot)))

static void CryptBag(struct Bag *bag)
{
    struct ItemSlot *slots = (struct ItemSlot *)bag;
    for (s32 i = 0; i < BAG_SLOTS; i++)
        slots[i].quantity ^= gSaveBlock2Ptr->encryptionKey;
}

void PwBagSave_Pack(void)
{
    struct OldBag *old = &gSaveBlock1Ptr->oldBag;

    gSavedBag = gPwBag;
    gSavedBag.magic = PW_BAG_MAGIC;
    CryptBag(&gSavedBag.bag);

    memcpy(old->items, gPwBag.bag.items, sizeof(old->items));
    memcpy(old->keyItems, gPwBag.bag.keyItems, sizeof(old->keyItems));
    memcpy(old->pokeBalls, gPwBag.bag.pokeBalls, sizeof(old->pokeBalls));
    memcpy(old->TMsHMs, gPwBag.bag.TMsHMs, sizeof(old->TMsHMs));
    memcpy(old->berries, gPwBag.bag.berries, sizeof(old->berries));
    memcpy(gSaveBlock1Ptr->oldPcItems, gPwBag.pcItems, sizeof(gSaveBlock1Ptr->oldPcItems));
}

void PwBagSave_Loaded(bool32 ok)
{
    const struct OldBag *old = &gSaveBlock1Ptr->oldBag;

    if (ok && gSavedBag.magic == PW_BAG_MAGIC)
    {
        gPwBag = gSavedBag;
        CryptBag(&gPwBag.bag);
        return;
    }
    // a save from before the bigger Bag. Empty slots are encrypted zeros, so all of them start as that.
    memset(&gPwBag, 0, sizeof(gPwBag));
    CryptBag(&gPwBag.bag);
    memcpy(gPwBag.bag.items, old->items, sizeof(old->items));
    memcpy(gPwBag.bag.keyItems, old->keyItems, sizeof(old->keyItems));
    memcpy(gPwBag.bag.pokeBalls, old->pokeBalls, sizeof(old->pokeBalls));
    memcpy(gPwBag.bag.TMsHMs, old->TMsHMs, sizeof(old->TMsHMs));
    memcpy(gPwBag.bag.berries, old->berries, sizeof(old->berries));
    memcpy(gPwBag.pcItems, gSaveBlock1Ptr->oldPcItems, sizeof(gSaveBlock1Ptr->oldPcItems));
}

void PwBoxesSave_Pack(void)
{
    const struct PokemonStorage *pc = gPokemonStoragePtr;

    gSavedStorage.currentBox = pc->currentBox;
    memcpy(gSavedStorage.boxes, pc->boxes, sizeof(gSavedStorage.boxes));
    memcpy(gSavedStorage.boxNames, pc->boxNames, sizeof(gSavedStorage.boxNames));
    memcpy(gSavedStorage.boxWallpapers, pc->boxWallpapers, sizeof(gSavedStorage.boxWallpapers));
    memcpy(gSavedStorage.fusions, pc->fusions, sizeof(gSavedStorage.fusions));
    gSavedStorage.unova = pc->unova;

    gSavedBoxes.magic = PW_BOXES_MAGIC;
    memcpy(gSavedBoxes.boxes, pc->boxes[SAVED_BOXES_COUNT], sizeof(gSavedBoxes.boxes));
    memcpy(gSavedBoxes.names, pc->boxNames[SAVED_BOXES_COUNT], sizeof(gSavedBoxes.names));
    memcpy(gSavedBoxes.wallpapers, &pc->boxWallpapers[SAVED_BOXES_COUNT], sizeof(gSavedBoxes.wallpapers));
}

void PwBoxesSave_Loaded(bool32 ok)
{
    struct PokemonStorage *pc = gPokemonStoragePtr;

    pc->currentBox = gSavedStorage.currentBox;
    memcpy(pc->boxes, gSavedStorage.boxes, sizeof(gSavedStorage.boxes));
    memcpy(pc->boxNames, gSavedStorage.boxNames, sizeof(gSavedStorage.boxNames));
    memcpy(pc->boxWallpapers, gSavedStorage.boxWallpapers, sizeof(gSavedStorage.boxWallpapers));
    memcpy(pc->fusions, gSavedStorage.fusions, sizeof(gSavedStorage.fusions));
    pc->unova = gSavedStorage.unova;

    if (ok && gSavedBoxes.magic == PW_BOXES_MAGIC)
    {
        memcpy(pc->boxes[SAVED_BOXES_COUNT], gSavedBoxes.boxes, sizeof(gSavedBoxes.boxes));
        memcpy(pc->boxNames[SAVED_BOXES_COUNT], gSavedBoxes.names, sizeof(gSavedBoxes.names));
        memcpy(&pc->boxWallpapers[SAVED_BOXES_COUNT], gSavedBoxes.wallpapers, sizeof(gSavedBoxes.wallpapers));
    }
    else   // a save from before the new Boxes: they start empty
    {
        ResetPokemonStorageBoxes(SAVED_BOXES_COUNT);
    }
}
