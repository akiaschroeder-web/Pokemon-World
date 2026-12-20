#ifndef GUARD_POKEMON_STORAGE_SYSTEM_H
#define GUARD_POKEMON_STORAGE_SYSTEM_H

#define TOTAL_BOXES_COUNT       64 // Pokémon World: (was 14)
#define SAVED_BOXES_COUNT       14 // in a save slot; the rest have sectors of their own (include/pw_bag_save.h)
#define IN_BOX_ROWS             5 // Number of rows, 6 Pokémon per row
#define IN_BOX_COLUMNS          6 // Number of columns, 5 Pokémon per column
#define IN_BOX_COUNT            (IN_BOX_ROWS * IN_BOX_COLUMNS)
#define BOX_NAME_LENGTH         8
#define MAX_FUSION_STORAGE      4

/*
            COLUMNS
ROWS        0   1   2   3   4   5
            6   7   8   9   10  11
            12  13  14  15  16  17
            18  19  20  21  22  23
            24  25  26  27  28  29
*/

// Pokémon World: what Pokémon Black keeps about the player outside its flags and variables, for
// Unova (src/bw_script.c, src/bw_daycare.c). Here because SaveBlock1 has no room left; at the end of
// the struct, so older saves load it as zeros. Cleared when Unova starts (BwScript_OnEnterMap).
#define UNOVA_GYM_COUNT      8
#define UNOVA_TRADE_RECORDS  2
struct UnovaTradeRecord         // Black's save block 67, 32 bytes a record (written by 0x0200e7bc)
{
    u32 personality;            // +0: the Pokémon you gave
    u32 otId;                   // +28
    u8 level;                   // +26 bits 1-7
    u8 abilityNum;              // +27: Black keeps the ability if param 113 is set, else 255 (here 0xFF)
    bool8 saved;                // +26 bit 0
    u8 nickname[POKEMON_NAME_LENGTH + 1];   // +4: its nickname, or its species name
};
struct UnovaPlayerExtra
{
    u16 gymVictoryParty[UNOVA_GYM_COUNT][PARTY_SIZE];   // trainer info +88 (0x11E / 0x11F): national dex numbers
    struct UnovaTradeRecord trades[UNOVA_TRADE_RECORDS]; // 0x120 (read back by 0x094's battle, 0x242)
    u32 eggStepAcc;                                     // save block 28 +120: the egg-cycle accumulator (0x0218aad0)
    u8 trainerStates;                                   // trainer info +69: four 2-bit states (0xE6-0xE8)
    // Passerby Analytics (src/bw_cmds_d.inc, commands 0x210-0x21F)
    u32 surveyStart;                                    // save block 52 +80: when the request was taken (RTC seconds)
    u8 surveyRank;                                      // block 52 +68: requests done (0-5)
    u8 surveyRequest;                                   // block 52 +70: the request taken (0: none)
    u8 surveyParams[3];                                 // block 52 +71
    u8 surveyAnswers[10];                               // block 63 +210: the player's own answers, bit-packed
    u16 ruinsSteps;                                     // save block 28 +126: steps in the Abyssal Ruins (src/bw_cmds_a.inc)
};

// the PC as a save slot holds it: the same with the first 14 Boxes (don't change: older saves have this layout)
struct SavedPokemonStorage
{
    u8 currentBox;
    struct BoxPokemon boxes[SAVED_BOXES_COUNT][IN_BOX_COUNT];
    u8 boxNames[SAVED_BOXES_COUNT][BOX_NAME_LENGTH + 1];
    u8 boxWallpapers[SAVED_BOXES_COUNT];
    struct Pokemon fusions[MAX_FUSION_STORAGE];
    struct UnovaPlayerExtra unova;
};

struct PokemonStorage
{
    /*0x0000*/ u8 currentBox;
    /*0x0001*/ struct BoxPokemon boxes[TOTAL_BOXES_COUNT][IN_BOX_COUNT];
    /*0x8344*/ u8 boxNames[TOTAL_BOXES_COUNT][BOX_NAME_LENGTH + 1];
    /*0x83C2*/ u8 boxWallpapers[TOTAL_BOXES_COUNT];
    /*0x8432*/ struct Pokemon fusions[MAX_FUSION_STORAGE];
    struct UnovaPlayerExtra unova;  // Pokémon World (see above)
};

extern struct PokemonStorage *gPokemonStoragePtr;

void DrawTextWindowAndBufferTiles(const u8 *string, void *dst, u8 zero1, u8 zero2, s32 bytesToBuffer);
u8 CountMonsInBox(u8 boxId);
s16 GetFirstFreeBoxSpot(u8 boxId);
u8 CountPartyAliveNonEggMonsExcept(u8 slotToIgnore);
u16 CountPartyAliveNonEggMons_IgnoreVar0x8004Slot(void);
u8 CountPartyMons(void);
u8 *StringCopyAndFillWithSpaces(u8 *dst, const u8 *src, u16 n);
void ShowPokemonStorageSystemPC(void);
// Pokémon World: the boxes opened straight in one mode from a script (Black's CallPC, src/bw_script.c)
enum { PSS_SCRIPT_DEPOSIT, PSS_SCRIPT_WITHDRAW, PSS_SCRIPT_MOVE_MONS, PSS_SCRIPT_MOVE_ITEMS };
void OpenPokeStorageFromScript(u32 mode, void (*exitCallback)(void));
void ResetPokemonStorageSystem(void);
void ResetPokemonStorageBoxes(u32 first);   // Pokémon World: empties the Boxes from `first` on
s16 CompactPartySlots(void);
u8 StorageGetCurrentBox(void);
u32 GetBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request);
void SetBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request, const void *value);
u32 GetCurrentBoxMonData(u8 boxPosition, s32 request);
void SetCurrentBoxMonData(u8 boxPosition, s32 request, const void *value);
u32 GetAndCopyBoxMonDataAt(u8 boxId, u8 boxPosition, s32 request, void *dst);
void SetBoxMonAt(u8 boxId, u8 boxPosition, struct BoxPokemon *src);
void ZeroBoxMonAt(u8 boxId, u8 boxPosition);
void BoxMonAtToMon(u8 boxId, u8 boxPosition, struct Pokemon *dst);
struct BoxPokemon *GetBoxedMonPtr(u8 boxId, u8 boxPosition);
u8 *GetBoxNamePtr(u8 boxId);
s16 AdvanceStorageMonIndex(struct BoxPokemon *boxMons, u8 currIndex, u8 maxIndex, u8 mode);
bool8 CheckFreePokemonStorageSpace(void);
bool32 CheckBoxMonSanityAt(u32 boxId, u32 boxPosition);
u32 CountStorageNonEggMons(void);
bool32 AnyStorageMonWithMove(enum Move move);

void ResetWaldaWallpaper(void);
void SetWaldaWallpaperLockedOrUnlocked(bool32 unlocked);
bool32 IsWaldaWallpaperUnlocked(void);
u32 GetWaldaWallpaperPatternId(void);
void SetWaldaWallpaperPatternId(u8 id);
u32 GetWaldaWallpaperIconId(void);
void SetWaldaWallpaperIconId(u8 id);
u16 *GetWaldaWallpaperColorsPtr(void);
void SetWaldaWallpaperColors(u16 color1, u16 color2);
u8 *GetWaldaPhrasePtr(void);
void SetWaldaPhrase(const u8 *src);
bool32 IsWaldaPhraseEmpty(void);

void ChooseMonFromStorage();
u32 CountPartyNonEggMons(void);
void RemoveSelectedPcMon(struct Pokemon *mon);

#endif // GUARD_POKEMON_STORAGE_SYSTEM_H
