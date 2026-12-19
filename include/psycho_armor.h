#ifndef GUARD_PSYCHO_ARMOR_H
#define GUARD_PSYCHO_ARMOR_H

// Pokémon World: the Psycho Armor (the Shadow story, Johto). Mewtwo holding it is Armored Mewtwo; it has five slots,
// filled from the Bag on its screen (src/psycho_armor.c):
//   chest      the Shadow Heart       it's Shadow Armored Mewtwo
//   left hand  a Z-Crystal            its Z-Move
//   right hand the Wishing Star       it can Dynamax too, even after Mega Evolving or using its Z-Move
//   head       50 Tera Shards of one type: its Tera Type
//   stomach    Mewtwonite X or Y      Armored Mewtwo Mega Evolves with it
enum
{
    PSYCHO_ARMOR_CHEST,
    PSYCHO_ARMOR_LEFT_HAND,
    PSYCHO_ARMOR_RIGHT_HAND,
    PSYCHO_ARMOR_HEAD,
    PSYCHO_ARMOR_STOMACH,
    PSYCHO_ARMOR_SLOTS,
};

#define PSYCHO_ARMOR_TERA_SHARDS 50   // the head slot takes this many of one kind

#define PSYCHO_ARMOR_MAGIC 0x5041   // "PA"
struct PsychoArmor
{
    u16 magic;
    u16 slots[PSYCHO_ARMOR_SLOTS];   // the item in each (ITEM_NONE: empty)
};

void PsychoArmor_Loaded(void);   // after the save's Shadow data was loaded (or cleared)
u32 GetPsychoArmorSlot(u32 slot);
// The species a Mewtwo putting on the armour becomes: Armored, or Shadow Armored with the Shadow Heart in it
u32 GetPsychoArmorWearerSpecies(u32 species);
// The item a battler's Psycho Armor gives it for `slot`, if it's the player's Armored Mewtwo wearing it (else NONE)
u32 GetBattlerPsychoArmorItem(u32 battler, u32 slot);
bool32 IsBattlerWearingPsychoArmor(u32 battler);
bool32 IsArmoredMewtwo(u32 species);   // any of its six forms
u32 GetBattlerPsychoArmorTeraType(u32 battler);
u32 GetPsychoArmorTeraType(void);   // the head slot's shards' type (TYPE_NONE: empty)

void ItemUseOutOfBattle_PsychoArmor(u8 taskId);
void OpenPsychoArmorMenu(void (*exitCallback)(void));

#endif // GUARD_PSYCHO_ARMOR_H
