#ifndef GUARD_SAVE_UPGRADE_H
#define GUARD_SAVE_UPGRADE_H

// Pokémon World: saves from before the Gen IV ribbons (2026-12-04) are 32 sectors (0x20000
// bytes) with 80-byte Pokémon. This rewrites one, in place, into the current 34-sector layout.
#define OLD_SAVE_FLASH_SIZE 0x20000

bool32 UpgradeOldSaveLayout(u8 *flash);

#endif // GUARD_SAVE_UPGRADE_H
