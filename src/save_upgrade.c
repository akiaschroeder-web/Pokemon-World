// Pokémon World: converts a save from the old 32-sector layout (the GBA's) to the current one.
//
// The Gen IV ribbons (src/ribbons_gen4.c) made a stored Pokémon 4 bytes bigger (80 -> 84; a
// party Pokémon 100 -> 104), which moved everything after each Pokémon in SaveBlock1 and the
// PC, and the PC needed a 10th sector, which moved save slot 2, the Hall of Fame and the
// special sectors. The newer save slot is rebuilt here with every Pokémon widened (the new
// ribbon bytes are 0) and written to the new places; the Hall of Fame and Trainer Hill sectors
// are moved as they are. The recorded battle (battle video) is dropped: it holds whole
// Pokémon too, and is only a replay.
#include "global.h"
#include "save.h"
#include "save_upgrade.h"
#include "pokemon_storage_system.h"
#include "constants/global.h"

#ifdef PORTABLE

#ifdef PLATFORM_WEB
void emscripten_log(int flags, const char *format, ...);   // emscripten.h clashes with global.h
#define LOG(...) emscripten_log(1, __VA_ARGS__)
#else
#define LOG(...)
#endif

#define OLD_SECTORS_PER_SLOT     14
#define OLD_SECTOR_HOF_1         28
#define OLD_SECTOR_HOF_2         29
#define OLD_SECTOR_TRAINER_HILL  30

#define GROWTH        4                                       // bytes added to each Pokémon
#define BOX_NEW       sizeof(struct BoxPokemon)
#define BOX_OLD       (BOX_NEW - GROWTH)
#define MON_TAIL      (sizeof(struct Pokemon) - sizeof(struct BoxPokemon))   // status, level, stats...

// SaveBlock1 as it was before the 120 object templates (the layout this conversion writes; then
// UpgradeSaveObjectTemplates widens it): 64 templates, everything after them TEMPLATE_GROWTH earlier
#define TEMPLATE_SIZE    sizeof(struct ObjectEventTemplate)
#define TEMPLATE_GROWTH  ((OBJECT_EVENT_TEMPLATES_COUNT - OLD_OBJECT_EVENT_TEMPLATES_COUNT) * TEMPLATE_SIZE)
#define TEMPLATES_AT     offsetof(struct SaveBlock1, objectEventTemplates)
#define TEMPLATES_END_V2 (TEMPLATES_AT + OLD_OBJECT_EVENT_TEMPLATES_COUNT * TEMPLATE_SIZE)
#define V2_SB1_SIZE      (sizeof(struct SaveBlock1) - TEMPLATE_GROWTH)
#define V2_OFFSET(o)     ((o) > TEMPLATES_AT ? (o) - TEMPLATE_GROWTH : (o))

#define SB1_MONS      (PARTY_SIZE + DAYCARE_MON_COUNT + IS_FRLG)   // party, Day Care (and FRLG's Route 5 one)
#define PC_MONS       (SAVED_BOXES_COUNT * IN_BOX_COUNT + MAX_FUSION_STORAGE)
#define OLD_SB1_SIZE  (V2_SB1_SIZE - SB1_MONS * GROWTH)
#define OLD_PC_SIZE   (sizeof(struct SavedPokemonStorage) - PC_MONS * GROWTH)

STATIC_ASSERT(offsetof(struct Pokemon, box) == 0, PokemonBoxFirst);
STATIC_ASSERT(offsetof(struct BoxPokemon, secure) + sizeof(((struct BoxPokemon *)0)->secure) == BOX_OLD, RibbonsAtTheEnd);

enum { FIELD_BOX, FIELD_MON };
struct MonField
{
    u32 offset;   // in the new struct
    u16 count;
    u8 kind;
};

// in order of offset
static const struct MonField sSaveBlock1Mons[] =
{
    { V2_OFFSET(offsetof(struct SaveBlock1, playerParty)),          PARTY_SIZE, FIELD_MON },
    { V2_OFFSET(offsetof(struct SaveBlock1, daycare.mons[0].mon)),  1,          FIELD_BOX },
    { V2_OFFSET(offsetof(struct SaveBlock1, daycare.mons[1].mon)),  1,          FIELD_BOX },
#if IS_FRLG
    { V2_OFFSET(offsetof(struct SaveBlock1, route5DayCareMon.mon)), 1,          FIELD_BOX },
#endif
};
STATIC_ASSERT(DAYCARE_MON_COUNT == 2, DaycareMonsListed);
STATIC_ASSERT(offsetof(struct SaveBlock1, daycare) > offsetof(struct SaveBlock1, playerParty), Sb1Order1);
#if IS_FRLG
STATIC_ASSERT(offsetof(struct SaveBlock1, route5DayCareMon) > offsetof(struct SaveBlock1, daycare), Sb1Order2);
#endif

static const struct MonField sStorageMons[] =
{
    { offsetof(struct SavedPokemonStorage, boxes),   SAVED_BOXES_COUNT * IN_BOX_COUNT, FIELD_BOX },
    { offsetof(struct SavedPokemonStorage, fusions), MAX_FUSION_STORAGE,               FIELD_MON },
};

// Copies an old struct into the new one, widening the listed Pokémon. FALSE if the sizes don't add up.
static bool32 Widen(const u8 *old, u32 oldSize, u8 *new, u32 newSize, const struct MonField *fields, u32 numFields)
{
    u32 oldPos = 0, newPos = 0, i, j;

    for (i = 0; i < numFields; i++)
    {
        u32 gap = fields[i].offset - newPos;
        memcpy(new + newPos, old + oldPos, gap);
        oldPos += gap;
        newPos += gap;
        for (j = 0; j < fields[i].count; j++)
        {
            memcpy(new + newPos, old + oldPos, BOX_OLD);
            memset(new + newPos + BOX_OLD, 0, GROWTH);
            oldPos += BOX_OLD;
            newPos += BOX_NEW;
            if (fields[i].kind == FIELD_MON)
            {
                memcpy(new + newPos, old + oldPos, MON_TAIL);
                oldPos += MON_TAIL;
                newPos += MON_TAIL;
            }
        }
    }
    if (newSize - newPos != oldSize - oldPos)
        return FALSE;
    memcpy(new + newPos, old + oldPos, newSize - newPos);
    return TRUE;
}

static u16 Checksum(const void *data, u32 size)
{
    const u32 *p = data;
    u32 i, sum = 0;

    for (i = 0; i < size / 4; i++)
        sum += p[i];
    return (sum >> 16) + sum;
}

static u32 ChunkSize(u32 total, u32 chunk)
{
    if (total <= chunk * SECTOR_DATA_SIZE)
        return 0;
    return min(SECTOR_DATA_SIZE, total - chunk * SECTOR_DATA_SIZE);
}

// The old layout's size of what sector id holds
static u32 OldSectorSize(u32 id)
{
    if (id == SECTOR_ID_SAVEBLOCK2)
        return sizeof(struct SaveBlock2);
    if (id <= SECTOR_ID_SAVEBLOCK1_END)
        return ChunkSize(OLD_SB1_SIZE, id - SECTOR_ID_SAVEBLOCK1_START);
    return ChunkSize(OLD_PC_SIZE, id - SECTOR_ID_PKMN_STORAGE_START);
}

static u32 NewSectorSize(u32 id)
{
    if (id == SECTOR_ID_SAVEBLOCK2)
        return sizeof(struct SaveBlock2);
    if (id <= SECTOR_ID_SAVEBLOCK1_END)
        return ChunkSize(V2_SB1_SIZE, id - SECTOR_ID_SAVEBLOCK1_START);
    return ChunkSize(sizeof(struct SavedPokemonStorage), id - SECTOR_ID_PKMN_STORAGE_START);
}

// The sectors of old save slot `slot`, by id, if all 14 are there and valid
static bool32 FindOldSlot(const u8 *flash, u32 slot, const struct SaveSector **byId, u32 *counter)
{
    u32 i, found = 0;

    for (i = 0; i < OLD_SECTORS_PER_SLOT; i++)
    {
        const struct SaveSector *s = (const void *)(flash + (slot * OLD_SECTORS_PER_SLOT + i) * SECTOR_SIZE);
        if (s->signature != SECTOR_SIGNATURE || s->id >= OLD_SECTORS_PER_SLOT)
            continue;
        if (s->checksum != Checksum(s->data, OldSectorSize(s->id)))
            continue;
        byId[s->id] = s;
        *counter = s->counter;
        found |= 1 << s->id;
    }
    return found == (1 << OLD_SECTORS_PER_SLOT) - 1;
}

bool32 UpgradeOldSaveLayout(u8 *flash)
{
    const struct SaveSector *slots[2][OLD_SECTORS_PER_SLOT];
    u32 counters[2] = {0}, slot, i;
    bool32 valid[2];
    // runs once, before the game starts: plain static buffers
    static u8 old[OLD_SAVE_FLASH_SIZE] __attribute__((aligned(4)));
    static u8 sb1[sizeof(struct SaveBlock1)] __attribute__((aligned(4)));
    static u8 pc[sizeof(struct SavedPokemonStorage)] __attribute__((aligned(4)));
    static u8 sb3[SAVE_BLOCK_3_CHUNK_SIZE * NUM_SECTORS_PER_SLOT] __attribute__((aligned(4)));
    static u8 oldSb1[SECTOR_DATA_SIZE * 4] __attribute__((aligned(4)));
    static u8 oldPc[SECTOR_DATA_SIZE * OLD_SECTORS_PER_SLOT] __attribute__((aligned(4)));

    memcpy(old, flash, OLD_SAVE_FLASH_SIZE);

    valid[0] = FindOldSlot(old, 0, slots[0], &counters[0]);
    valid[1] = FindOldSlot(old, 1, slots[1], &counters[1]);
    if (!valid[0] && !valid[1])
    {
        // nothing to convert (a new game, or no slot that reads back whole): leave it as it is
        LOG("[save] old-layout save with no whole save slot; not converted");
        return FALSE;
    }
    slot = (valid[0] && (!valid[1] || counters[0] >= counters[1])) ? 0 : 1;

    // gather the old data
    for (i = SECTOR_ID_SAVEBLOCK1_START; i <= SECTOR_ID_SAVEBLOCK1_END; i++)
        memcpy(oldSb1 + (i - SECTOR_ID_SAVEBLOCK1_START) * SECTOR_DATA_SIZE, slots[slot][i]->data, SECTOR_DATA_SIZE);
    for (i = SECTOR_ID_PKMN_STORAGE_START; i < OLD_SECTORS_PER_SLOT; i++)
        memcpy(oldPc + (i - SECTOR_ID_PKMN_STORAGE_START) * SECTOR_DATA_SIZE, slots[slot][i]->data, SECTOR_DATA_SIZE);
    for (i = 0; i < OLD_SECTORS_PER_SLOT; i++)
        memcpy(sb3 + i * SAVE_BLOCK_3_CHUNK_SIZE, slots[slot][i]->saveBlock3Chunk, SAVE_BLOCK_3_CHUNK_SIZE);

    if (!Widen(oldSb1, OLD_SB1_SIZE, sb1, V2_SB1_SIZE, sSaveBlock1Mons, ARRAY_COUNT(sSaveBlock1Mons))
     || !Widen(oldPc, OLD_PC_SIZE, pc, sizeof(struct SavedPokemonStorage), sStorageMons, ARRAY_COUNT(sStorageMons)))
    {
        LOG("[save] old-layout save: sizes don't add up; not converted");
        return FALSE;
    }

    // write the new layout: the save into the slot its counter picks (as save.c does), unrotated
    memset(flash, 0xFF, SECTORS_COUNT * SECTOR_SIZE);
    for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
    {
        struct SaveSector *s = (void *)(flash + ((counters[slot] % NUM_SAVE_SLOTS) * NUM_SECTORS_PER_SLOT + i) * SECTOR_SIZE);
        const u8 *src;
        u32 size = NewSectorSize(i);

        memset(s, 0, SECTOR_SIZE);
        if (i == SECTOR_ID_SAVEBLOCK2)
            src = slots[slot][i]->data;
        else if (i <= SECTOR_ID_SAVEBLOCK1_END)
            src = sb1 + (i - SECTOR_ID_SAVEBLOCK1_START) * SECTOR_DATA_SIZE;
        else
            src = pc + (i - SECTOR_ID_PKMN_STORAGE_START) * SECTOR_DATA_SIZE;
        memcpy(s->data, src, size);
        memcpy(s->saveBlock3Chunk, sb3 + i * SAVE_BLOCK_3_CHUNK_SIZE, SAVE_BLOCK_3_CHUNK_SIZE);
        s->id = i;
        s->checksum = Checksum(s->data, size);
        s->signature = SECTOR_SIGNATURE;
        s->counter = counters[slot];
    }
    memcpy(flash + SECTOR_ID_HOF_1 * SECTOR_SIZE, old + OLD_SECTOR_HOF_1 * SECTOR_SIZE, SECTOR_SIZE);
    memcpy(flash + SECTOR_ID_HOF_2 * SECTOR_SIZE, old + OLD_SECTOR_HOF_2 * SECTOR_SIZE, SECTOR_SIZE);
    memcpy(flash + SECTOR_ID_TRAINER_HILL * SECTOR_SIZE, old + OLD_SECTOR_TRAINER_HILL * SECTOR_SIZE, SECTOR_SIZE);
    LOG("[save] converted an old-layout save (slot %d, save count %d)", slot, counters[slot]);
    return TRUE;
}

// Saves from before the 120 object templates: each save slot's SaveBlock1 (4 sectors, 64 templates) gets the
// new templates (empty: the map refills them) inserted after the old 64, its 4 sectors rewritten in place, and
// the newest slot's last part written to SECTOR_ID_SAVEBLOCK1_EXTRA. FALSE if there was nothing to convert.
STATIC_ASSERT(V2_SB1_SIZE <= SAVEBLOCK1_MAIN_SIZE, OldSaveBlock1InFourSectors);
bool32 UpgradeSaveObjectTemplates(u8 *flash)
{
    static u8 v2[SAVEBLOCK1_MAIN_SIZE] __attribute__((aligned(4)));
    static u8 sb1[SAVEBLOCK1_MAIN_SIZE + SECTOR_DATA_SIZE] __attribute__((aligned(4)));
    static u8 tail[SECTOR_DATA_SIZE] __attribute__((aligned(4)));
    u32 slot, i, newest = 0, converted = 0;

    for (slot = 0; slot < NUM_SAVE_SLOTS; slot++)
    {
        struct SaveSector *byId[SECTOR_ID_SAVEBLOCK1_END + 1] = {0};
        u32 counter = 0;

        for (i = 0; i < NUM_SECTORS_PER_SLOT; i++)
        {
            struct SaveSector *s = (void *)(flash + (slot * NUM_SECTORS_PER_SLOT + i) * SECTOR_SIZE);
            if (s->signature != SECTOR_SIGNATURE || s->id < SECTOR_ID_SAVEBLOCK1_START || s->id > SECTOR_ID_SAVEBLOCK1_END)
                continue;
            if (s->checksum != Checksum(s->data, ChunkSize(V2_SB1_SIZE, s->id - SECTOR_ID_SAVEBLOCK1_START)))
                continue;
            byId[s->id] = s;
            counter = s->counter;
        }
        for (i = SECTOR_ID_SAVEBLOCK1_START; i <= SECTOR_ID_SAVEBLOCK1_END && byId[i]; i++)
            ;
        if (i <= SECTOR_ID_SAVEBLOCK1_END)
            continue;   // no whole SaveBlock1 in the old layout here

        for (i = SECTOR_ID_SAVEBLOCK1_START; i <= SECTOR_ID_SAVEBLOCK1_END; i++)
            memcpy(v2 + (i - SECTOR_ID_SAVEBLOCK1_START) * SECTOR_DATA_SIZE, byId[i]->data, SECTOR_DATA_SIZE);
        memset(sb1, 0, sizeof(sb1));
        memcpy(sb1, v2, TEMPLATES_END_V2);
        memcpy(sb1 + TEMPLATES_END_V2 + TEMPLATE_GROWTH, v2 + TEMPLATES_END_V2, V2_SB1_SIZE - TEMPLATES_END_V2);
        for (i = SECTOR_ID_SAVEBLOCK1_START; i <= SECTOR_ID_SAVEBLOCK1_END; i++)
        {
            u32 size = ChunkSize(sizeof(struct SaveBlock1), i - SECTOR_ID_SAVEBLOCK1_START);
            memset(byId[i]->data, 0, SECTOR_DATA_SIZE);
            memcpy(byId[i]->data, sb1 + (i - SECTOR_ID_SAVEBLOCK1_START) * SECTOR_DATA_SIZE, size);
            byId[i]->checksum = Checksum(byId[i]->data, size);
        }
        if (!converted || counter >= newest)
        {
            newest = counter;
            memcpy(tail, sb1 + SAVEBLOCK1_MAIN_SIZE, SECTOR_DATA_SIZE);
        }
        converted++;
    }
    if (!converted)
        return FALSE;
    if (SAVEBLOCK1_EXTRA_SIZE)
    {
        struct SaveSector *x = (void *)(flash + SECTOR_ID_SAVEBLOCK1_EXTRA * SECTOR_SIZE);
        memset(x, 0, SECTOR_SIZE);
        memcpy(x->data, tail, SAVEBLOCK1_EXTRA_SIZE);
        x->signature = SECTOR_SIGNATURE;
        x->id = Checksum(x->data, SAVEBLOCK1_EXTRA_SIZE);   // (the special sectors keep their checksum in id)
    }
    LOG("[save] widened the object templates (%d save slots, save count %d)", converted, newest);
    return TRUE;
}

#else

bool32 UpgradeOldSaveLayout(u8 *flash)
{
    return FALSE;
}

bool32 UpgradeSaveObjectTemplates(u8 *flash)
{
    return FALSE;
}

#endif // PORTABLE
