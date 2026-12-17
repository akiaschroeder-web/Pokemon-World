#ifndef GUARD_SAVE_UPGRADE_H
#define GUARD_SAVE_UPGRADE_H

// Pokémon World: saves from before the Gen IV ribbons (2026-12-04) are 32 sectors (0x20000
// bytes) with 80-byte Pokémon. This rewrites one, in place, into the current 34-sector layout.
#define OLD_SAVE_FLASH_SIZE 0x20000

bool32 UpgradeOldSaveLayout(u8 *flash);
// Saves from before the 120 object templates (2026-12-16): SaveBlock1 widened in place, its last part into
// SECTOR_ID_SAVEBLOCK1_EXTRA. Runs after UpgradeOldSaveLayout (which writes that older layout).
bool32 UpgradeSaveObjectTemplates(u8 *flash);

#endif // GUARD_SAVE_UPGRADE_H
