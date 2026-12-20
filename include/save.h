#ifndef GUARD_SAVE_H
#define GUARD_SAVE_H

#include "main.h"

// Each 4 KiB flash sector contains 3968 bytes of actual data followed by 116 bytes of SaveBlock3 and then 12 bytes of footer.
#define SECTOR_DATA_SIZE 3968
#define SAVE_BLOCK_3_CHUNK_SIZE 116
#define SECTOR_FOOTER_SIZE 12
#define SECTOR_SIZE (SECTOR_DATA_SIZE + SAVE_BLOCK_3_CHUNK_SIZE + SECTOR_FOOTER_SIZE)

#define NUM_SAVE_SLOTS 2

// If the sector's signature field is not this value then the sector is either invalid or empty.
#define SECTOR_SIGNATURE 0x8012025

#define SPECIAL_SECTOR_SENTINEL 0xB39D

#define SECTOR_ID_SAVEBLOCK2          0
#define SECTOR_ID_SAVEBLOCK1_START    1
#define SECTOR_ID_SAVEBLOCK1_END      4
// Pokémon World: the PC has 10 sectors, not 9 (the Gen IV ribbons made every Pokémon 4 bytes
// bigger), so the save is 34 sectors (136 KiB) instead of the GBA's 32. This build doesn't run
// on a GBA cartridge. Saves in the old 32-sector layout are converted when loaded
// (src/save_upgrade.c).
#define SECTOR_ID_PKMN_STORAGE_START  5
#define SECTOR_ID_PKMN_STORAGE_END   14
#define NUM_SECTORS_PER_SLOT         15
// Save Slot 1: 0-14;  Save Slot 2: 15-29
#define SECTOR_ID_HOF_1              30
#define SECTOR_ID_HOF_2              31
#define SECTOR_ID_TRAINER_HILL       32
#define SECTOR_ID_RECORDED_BATTLE    33
// Pokémon World: Shadow Pokémon's heart gauges and state (include/shadow_pokemon.h), written with
// every full save and read with it. The web/PC versions keep the whole save file at once, so it
// doesn't need a copy in each save slot. A save from before it has none: no Shadow data yet.
#define SECTOR_ID_SHADOW             34
#define SECTOR_ID_PURIFY_CHAMBER     35   // Pokémon World: the Purify Chamber's Pokémon (include/purify_chamber.h)
#define SECTOR_ID_PW_EXTRA           36   // Pokémon World: Sinnoh's own flags and more (include/pw_extra_save.h)
#define SECTOR_ID_UNOVA2             37   // Pokémon World: later Unova's (Black 2's) flags and variables (include/unova2_save.h)
// Pokémon World: Pokéstar Studios' films, as recorded battles (struct B2StarReel), three to a sector
#define SECTOR_ID_B2STAR_REELS       38   // 38-40
#define NUM_B2STAR_REEL_SECTORS      3
// Pokémon World: SaveBlock1 outgrew its 4 sectors (120 object templates); the rest of it, written with every
// full save. Saves from before (41 sectors) are converted when loaded (src/save_upgrade.c).
#define SECTOR_ID_SAVEBLOCK1_EXTRA   41
// Pokémon World: the Bag and the PC's items, and the Boxes after the first 14 (include/pw_bag_save.h). A save
// from before (42 sectors) has none: they are filled from its save slot.
#define SECTOR_ID_PW_BAG             42   // 42-44
#define NUM_PW_BAG_SECTORS           3
#define SECTOR_ID_PW_BOXES           45   // 45-76
#define NUM_PW_BOXES_SECTORS         32
#define SECTORS_COUNT                77
#define SAVEBLOCK1_MAIN_SIZE         (SECTOR_DATA_SIZE * (SECTOR_ID_SAVEBLOCK1_END - SECTOR_ID_SAVEBLOCK1_START + 1))
#define SAVEBLOCK1_EXTRA_SIZE        (sizeof(struct SaveBlock1) > SAVEBLOCK1_MAIN_SIZE ? sizeof(struct SaveBlock1) - SAVEBLOCK1_MAIN_SIZE : 0)

#define NUM_HOF_SECTORS 2

#define SAVE_STATUS_EMPTY    0
#define SAVE_STATUS_OK       1
#define SAVE_STATUS_CORRUPT  2
#define SAVE_STATUS_NO_FLASH 4
#define SAVE_STATUS_ERROR    0xFF

// Special sector id value for certain save functions to
// indicate that no specific sector should be used.
#define FULL_SAVE_SLOT 0xFFFF

// SetDamagedSectorBits states
enum
{
    ENABLE,
    DISABLE,
    CHECK // unused
};

// Do save types
enum
{
    SAVE_NORMAL,
    SAVE_LINK, // Link / Battle Frontier
    SAVE_EREADER, // deprecated in Emerald
    SAVE_HALL_OF_FAME,
    SAVE_OVERWRITE_DIFFERENT_FILE,
    SAVE_HALL_OF_FAME_ERASE_BEFORE // unused
};

// A save sector location holds a pointer to the data for a particular sector
// and the size of that data. Size cannot be greater than SECTOR_DATA_SIZE.
struct SaveSectorLocation
{
    void *data;
    u16 size;
};

struct SaveSector
{
    u8 data[SECTOR_DATA_SIZE];
    u8 saveBlock3Chunk[SAVE_BLOCK_3_CHUNK_SIZE];
    u16 id;
    u16 checksum;
    u32 signature;
    u32 counter;
}; // size is SECTOR_SIZE (0x1000)

#define SECTOR_SIGNATURE_OFFSET offsetof(struct SaveSector, signature)
#define SECTOR_COUNTER_OFFSET   offsetof(struct SaveSector, counter)

extern u16 gLastWrittenSector;
extern u32 gLastSaveCounter;
extern u16 gLastKnownGoodSector;
extern u32 gDamagedSaveSectors;
extern u32 gSaveCounter;
extern struct SaveSector *gFastSaveSector;
extern u16 gIncrementalSectorId;
extern u16 gSaveFileStatus;
extern MainCallback gGameContinueCallback;
extern struct SaveSectorLocation gRamSaveSectorLocations[];

extern struct SaveSector gSaveDataBuffer;

void ClearSaveData(void);
void Save_ResetSaveCounters(void);
u8 HandleSavingData(u8 saveType);
u8 TrySavingData(u8 saveType);
bool8 LinkFullSave_Init(void);
bool8 LinkFullSave_WriteSector(void);
bool8 LinkFullSave_ReplaceLastSector(void);
bool8 LinkFullSave_SetLastSectorSignature(void);
bool8 WriteSaveBlock2(void);
bool8 WriteSaveBlock1Sector(void);
u8 LoadGameSave(u8 saveType);
u16 GetSaveBlocksPointersBaseOffset(void);
u32 TryReadSpecialSaveSector(u8 sector, u8 *dst);
u32 TryWriteSpecialSaveSector(u8 sector, u8 *src);
void Task_LinkFullSave(u8 taskId);

// save_failed_screen.c
void DoSaveFailedScreen(u8 saveType);

#endif // GUARD_SAVE_H
