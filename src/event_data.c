#include "global.h"
#include "pw_extra_save.h"
#include "pw_frontier.h"
#include "unova2_save.h"
#include "bw_script.h"
#include "event_data.h"
#include "pw_miror_b.h"
#include "pw_worlds.h"
#include "pokemon_world.h"
#include "pw_story.h"
#include "pokedex.h"

#define SPECIAL_FLAGS_SIZE  (NUM_SPECIAL_FLAGS / 8)  // 8 flags per byte
#define TEMP_FLAGS_SIZE     (NUM_TEMP_FLAGS / 8)
#define DAILY_FLAGS_SIZE    (NUM_DAILY_FLAGS / 8)
#define TEMP_VARS_SIZE      (NUM_TEMP_VARS * 2)      // 1/2 var per byte

EWRAM_DATA u16 gSpecialVar_0x8000 = 0;
EWRAM_DATA u16 gSpecialVar_0x8001 = 0;
EWRAM_DATA u16 gSpecialVar_0x8002 = 0;
EWRAM_DATA u16 gSpecialVar_0x8003 = 0;
EWRAM_DATA u16 gSpecialVar_0x8004 = 0;
EWRAM_DATA u16 gSpecialVar_0x8005 = 0;
EWRAM_DATA u16 gSpecialVar_0x8006 = 0;
EWRAM_DATA u16 gSpecialVar_0x8007 = 0;
EWRAM_DATA u16 gSpecialVar_0x8008 = 0;
EWRAM_DATA u16 gSpecialVar_0x8009 = 0;
EWRAM_DATA u16 gSpecialVar_0x800A = 0;
EWRAM_DATA u16 gSpecialVar_0x800B = 0;
EWRAM_DATA u16 gSpecialVar_Result = 0;
EWRAM_DATA u16 gSpecialVar_LastTalked = 0;
EWRAM_DATA u16 gSpecialVar_Facing = 0;
EWRAM_DATA u16 gSpecialVar_MonBoxId = 0;
EWRAM_DATA u16 gSpecialVar_MonBoxPos = 0;
EWRAM_DATA u16 gSpecialVar_Unused_0x8014 = 0;
EWRAM_DATA static u8 sSpecialFlags[SPECIAL_FLAGS_SIZE] = {0};

#if TESTING
#define TEST_FLAGS_SIZE     1
#define TEST_VARS_SIZE      8
EWRAM_DATA static u8 sTestFlags[TEST_FLAGS_SIZE] = {0};
EWRAM_DATA static u16 sTestVars[TEST_VARS_SIZE] = {0};
#endif // TESTING

extern u16 *const gSpecialVars[];

const u16 gBadgeFlags[NUM_BADGES] =
{
    FLAG_BADGE01_GET,
    FLAG_BADGE02_GET,
    FLAG_BADGE03_GET,
    FLAG_BADGE04_GET,
    FLAG_BADGE05_GET,
    FLAG_BADGE06_GET,
    FLAG_BADGE07_GET,
    FLAG_BADGE08_GET,
};

void InitEventData(void)
{
    memset(gSaveBlock1Ptr->flags, 0, sizeof(gSaveBlock1Ptr->flags));
    memset(gSaveBlock1Ptr->vars, 0, sizeof(gSaveBlock1Ptr->vars));
    memset(sSpecialFlags, 0, sizeof(sSpecialFlags));
}

void ClearTempFieldEventData(void)
{
    extern void PW_StaticGoneReset(void);
    PW_StaticGoneReset();   // Pokémon World (src/pw_story.c)
    memset(&gSaveBlock1Ptr->flags[TEMP_FLAGS_START / 8], 0, TEMP_FLAGS_SIZE);
    memset(&gSaveBlock1Ptr->vars[TEMP_VARS_START - VARS_START], 0, TEMP_VARS_SIZE);
    FlagClear(FLAG_SYS_ENC_UP_ITEM);
    FlagClear(FLAG_SYS_ENC_DOWN_ITEM);
    FlagClear(FLAG_SYS_USE_STRENGTH);
    FlagClear(FLAG_SYS_CTRL_OBJ_DELETE);
    FlagClear(FLAG_NURSE_UNION_ROOM_REMINDER);
}

void ClearDailyFlags(void)
{
    memset(&gSaveBlock1Ptr->flags[DAILY_FLAGS_START / 8], 0, DAILY_FLAGS_SIZE);
    FlagClear(FLAG_PW_PALDEA_NEMONA_DAILY);   // Pokémon World: the stories' daily battles
    FlagClear(FLAG_PW_HISUI_PAST_DAILY);
    FlagClear(FLAG_PW_CARMINE_DAILY);
    FlagClear(FLAG_PW_KIERAN_DAILY);
}

void DisableNationalPokedex(void)
{
    u16 *nationalDexVar = GetVarPointer(VAR_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0;
    *nationalDexVar = 0;
    FlagClear(FLAG_SYS_NATIONAL_DEX);
}

void EnableNationalPokedex(void)
{
    u16 *nationalDexVar = GetVarPointer(VAR_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.nationalMagic = 0xDA;
    *nationalDexVar = 0x302;
    FlagSet(FLAG_SYS_NATIONAL_DEX);
    gSaveBlock2Ptr->pokedex.mode = DEX_MODE_NATIONAL;
    gSaveBlock2Ptr->pokedex.order = 0;
    ResetPokedexScrollPositions();
}

bool32 IsNationalPokedexEnabled(void)
{
    // Proyecto Sinnoh: no hay Pokédex de Hoenn, la Nacional está siempre activa.
    return TRUE;
    if (gSaveBlock2Ptr->pokedex.nationalMagic == 0xDA && VarGet(VAR_NATIONAL_DEX) == 0x302 && FlagGet(FLAG_SYS_NATIONAL_DEX))
        return TRUE;
    else
        return FALSE;
}

bool32 IsMysteryEventEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_EVENT_ENABLE);
}

bool32 IsMysteryGiftEnabled(void)
{
    return FlagGet(FLAG_SYS_MYSTERY_GIFT_ENABLE);
}

void ClearMysteryGiftFlags(void)
{
    FlagClear(FLAG_MYSTERY_GIFT_DONE);
    FlagClear(FLAG_MYSTERY_GIFT_1);
    FlagClear(FLAG_MYSTERY_GIFT_2);
    FlagClear(FLAG_MYSTERY_GIFT_3);
    FlagClear(FLAG_MYSTERY_GIFT_4);
    FlagClear(FLAG_MYSTERY_GIFT_5);
    FlagClear(FLAG_MYSTERY_GIFT_6);
    FlagClear(FLAG_MYSTERY_GIFT_7);
    FlagClear(FLAG_MYSTERY_GIFT_8);
    FlagClear(FLAG_MYSTERY_GIFT_9);
    FlagClear(FLAG_MYSTERY_GIFT_10);
    FlagClear(FLAG_MYSTERY_GIFT_11);
    FlagClear(FLAG_MYSTERY_GIFT_12);
    FlagClear(FLAG_MYSTERY_GIFT_13);
    FlagClear(FLAG_MYSTERY_GIFT_14);
    FlagClear(FLAG_MYSTERY_GIFT_15);
}

void ClearMysteryGiftVars(void)
{
    VarSet(VAR_GIFT_PICHU_SLOT, 0);
    VarSet(VAR_GIFT_UNUSED_1, 0);
    VarSet(VAR_GIFT_UNUSED_2, 0);
    VarSet(VAR_GIFT_UNUSED_3, 0);
    VarSet(VAR_GIFT_UNUSED_4, 0);
    VarSet(VAR_GIFT_UNUSED_5, 0);
    VarSet(VAR_GIFT_UNUSED_6, 0);
    VarSet(VAR_GIFT_UNUSED_7, 0);
}

void DisableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0);
    FlagClear(FLAG_SYS_RESET_RTC_ENABLE);
}

void EnableResetRTC(void)
{
    VarSet(VAR_RESET_RTC_ENABLE, 0x920);
    FlagSet(FLAG_SYS_RESET_RTC_ENABLE);
}

bool32 CanResetRTC(void)
{
    if (FlagGet(FLAG_SYS_RESET_RTC_ENABLE) && VarGet(VAR_RESET_RTC_ENABLE) == 0x920)
        return TRUE;
    else
        return FALSE;
}

u16 *GetVarPointer(u16 id)
{
    if (id < VARS_START)
        return NULL;
    else if (id <= VARS_END)
        return &gSaveBlock1Ptr->vars[id - VARS_START];
    else if (id >= REGION_VARS_START && id <= REGION_VARS_END) // Pokémon World
        return &gSaveBlock3Ptr->regionVars[id - REGION_VARS_START];
    else if (id >= VAR_UNOVA_START && id <= VAR_UNOVA_END) // Pokémon World: Unova
        return &gSaveBlock1Ptr->unovaVars[id - VAR_UNOVA_START];
    else if (id >= VAR_UNOVA2_START && id <= VAR_UNOVA2_END) // Pokémon World: later Unova
        return GetUnova2VarPointer(id);
    else if (id >= VAR_PW_STORY_START && id < VAR_PW_STORY_START + PW_STORY_VARS_COUNT)
        return GetPwStoryVarPointer(id);   // Pokémon World: the Paldea and side stories (include/pw_extra_save.h)
    else if (id < SPECIAL_VARS_START)
        return NULL;
#if TESTING
    else if (id >= TESTING_VARS_START)
        return &sTestVars[id - TESTING_VARS_START];
#endif // TESTING
    else if (id > SPECIAL_VARS_END)
        return NULL;   // Pokémon World: a warp command without coordinates asks for -1 (it read past the table: a crash, or not, by build)
    else
        return gSpecialVars[id - SPECIAL_VARS_START];
}

u16 VarGet(u16 id)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return id;
    return *ptr;
}

u16 VarGetIfExist(u16 id)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return 65535;
    return *ptr;
}

bool8 VarSet(u16 id, u16 value)
{
    u16 *ptr = GetVarPointer(id);
    if (!ptr)
        return FALSE;
    *ptr = value;
    return TRUE;
}

u16 VarGetObjectEventGraphicsId(u8 id)
{
    // Pokémon World: in Unova the look is Black's (work 0x4020 + id holds an object code, src/bw_script.c)
    u16 gfx = PW_WorldsLook(id);     // the World Championships' stadium (src/pw_worlds.c)
    if (gfx != 0)
        return gfx;
    gfx = BwScript_VarLook(id);
    if (gfx != 0xFFFF)
        return gfx;
    return VarGet(VAR_OBJ_GFX_ID_0 + id);
}

u8 *GetFlagPointer(u16 id)
{
    if (id == 0)
        return NULL;
    else if (id < FLAGS_COUNT)
        return &gSaveBlock1Ptr->flags[id / 8];
    else if (id >= REGION_FLAGS_START && id <= REGION_FLAGS_END) // Pokémon World
        return &gSaveBlock3Ptr->regionFlags[(id - REGION_FLAGS_START) / 8];
    else if (id >= FLAG_UNOVA_START && id < FLAG_UNOVA_TRAINERS_START) // Pokémon World: Unova
        return &gSaveBlock1Ptr->unovaFlags[(id - FLAG_UNOVA_START) / 8];
    else if (id >= FLAG_UNOVA_TRAINERS_START && id <= FLAG_UNOVA_END)
        return &gSaveBlock1Ptr->unovaTrainerFlags[(id - FLAG_UNOVA_TRAINERS_START) / 8];
    else if (id >= FLAG_UNOVA2_START && id <= FLAG_UNOVA2_END)   // Pokémon World: later Unova (include/unova2_save.h)
        return GetUnova2FlagPointer(id);
    else if (id >= FLAG_SINNOH_START && id < FLAG_SINNOH_START + FLAG_SINNOH_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: Sinnoh's own flags (include/pw_extra_save.h)
    else if (id >= FLAG_ALOLA_START && id < FLAG_ALOLA_START + FLAG_ALOLA_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: the Alola story's flags
    else if (id >= FLAG_PW_ITEMS_START && id < FLAG_PW_ITEMS_START + FLAG_PW_ITEMS_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: items placed around the world
    else if (id >= FLAG_KALOS_START && id < FLAG_KALOS_START + FLAG_KALOS_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: the Kalos update's flags
    else if (id >= FLAG_SHADOW_START && id < FLAG_SHADOW_START + FLAG_SHADOW_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: the Shadow Pokémon story's flags
    else if (id >= FLAG_STORY_START && id < FLAG_STORY_START + FLAG_STORY_COUNT)
        return GetPwExtraFlagPointer(id);   // Pokémon World: the Paldea and side stories' flags
    else if (id >= FLAG_GALAR_EXTRA_START && id < FLAG_GALAR_EXTRA_START + GALAR_EXTRA_FLAGS_COUNT)
        // Pokémon World: Galar's flags that didn't fit the spare flag ids live in its last spare
        // Johto vars (constants/flags_swsh.h)
        return (u8 *)GetVarPointer(GALAR_EXTRA_FLAGS_VAR) + (id - FLAG_GALAR_EXTRA_START) / 8;
    else if (id < SPECIAL_FLAGS_START)
        return NULL;
    else if (id >= FLAG_PWFR_START && id < FLAG_PWFR_START + FLAG_PWFR_COUNT)
        return &gPwExtraSave.frontierFlags[(id - FLAG_PWFR_START) / 8];   // Pokémon World: the Frontier story
    else if (id >= FLAG_PWFR_VIS_START && id < FLAG_PWFR_VIS_START + FLAG_PWFR_VIS_COUNT)
        return NULL;   // (computed: FlagGet)
#if TESTING
    else if (id >= TESTING_FLAGS_START)
        return &sTestFlags[(id - TESTING_FLAGS_START) / 8];
#endif // TESTING
    else
        return &sSpecialFlags[(id - SPECIAL_FLAGS_START) / 8];
}

u8 FlagSet(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr |= 1 << (id & 7);
    return 0;
}

u8 FlagToggle(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr ^= 1 << (id & 7);
    return 0;
}

u8 FlagClear(u16 id)
{
    u8 *ptr = GetFlagPointer(id);
    if (ptr)
        *ptr &= ~(1 << (id & 7));
    return 0;
}

bool8 FlagGet(u16 id)
{
    u8 *ptr;

    if (id >= FLAG_ALOLA_VIS_START && id < FLAG_ALOLA_VIS_START + FLAG_ALOLA_VIS_COUNT)
        return PW_AlolaVisFlag(id);   // Pokémon World: computed (the Alola story's people and triggers)
    if (id >= FLAG_KALOS_VIS_START && id < FLAG_KALOS_VIS_START + FLAG_KALOS_VIS_COUNT)
        return PW_KalosVisFlag(id);   // Pokémon World: computed (the Kalos update's people and triggers)
    if (id >= FLAG_SHADOW_VIS_START && id < FLAG_SHADOW_VIS_START + FLAG_SHADOW_VIS_COUNT)
        return PW_ShadowVisFlag(id);  // Pokémon World: computed (the Shadow Pokémon story's people and triggers)
    if (id >= FLAG_SHADOW_GEN_VIS_START && id < FLAG_SHADOW_GEN_VIS_START + FLAG_SHADOW_GEN_VIS_COUNT)
        return PW_ShadowGenVisFlag(id);  // (and its generated missions')
    if (id == FLAG_PW_WORLDS_LOBBY || id == FLAG_PW_WORLDS_FOE)
        return PW_WorldsHidden(id);  // Pokémon World: computed (src/pw_worlds.c)
    if (id == FLAG_PW_MIROR_B_HIDDEN)
        return PW_MirorBHidden();    // Pokémon World: computed (src/pw_miror_b.c)
    if (id >= FLAG_STORY_VIS_START && id < FLAG_STORY_VIS_START + FLAG_STORY_VIS_COUNT)
        return PW_StoryVisFlag(id);   // Pokémon World: computed (the Paldea and side stories' people and triggers)
    if (id >= FLAG_PWFR_VIS_START && id < FLAG_PWFR_VIS_START + FLAG_PWFR_VIS_COUNT)
        return PW_FrontierVisFlag(id);   // Pokémon World: computed (the Frontier story's)
    ptr = GetFlagPointer(id);

    if (!ptr)
        return FALSE;

    if (!(((*ptr) >> (id & 7)) & 1))
        return FALSE;

    return TRUE;
}
