#include "global.h"
#include "apricorn_tree.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_scripts.h"
#include "item.h"
#include "pw_extra_save.h"
#include "random.h"
#include "string_util.h"
#include "data/apricorns.h"

void DailyResetApricornTrees(void)
{
    memset(gPwExtraSave.apricornPicked, 0, sizeof(gPwExtraSave.apricornPicked));
}

void ObjectEventInteractionGetApricornTreeData(void)
{
    u32 id = GetObjectEventApricornTreeId(gSelectedObjectEvent);
    gSpecialVar_0x8004 = GetApricornTypeByApricornTreeId(id);
    gSpecialVar_0x8005 = GetApricornCountByApricornTreeId(id);

    CopyItemNameHandlePlural(gSpecialVar_0x8004, gStringVar1, gSpecialVar_0x8005);
}

void ObjectEventInteractionPickApricornTree(void)
{
    u32 id = GetObjectEventApricornTreeId(gSelectedObjectEvent);
    enum ApricornType apricorn = GetApricornTypeByApricornTreeId(id);
    gSpecialVar_0x8006 = CheckBagHasSpace((enum Item)apricorn, GetApricornCountByApricornTreeId(id));

    if (gSpecialVar_0x8006)
    {
        AddBagItem((enum Item)apricorn, GetApricornCountByApricornTreeId(id));
        SetApricornTreePicked(id);
    }
    gSpecialVar_Result = GetItemPocket((enum Item)apricorn);
}

enum ApricornType GetApricornTypeByApricornTreeId(u32 id)
{
    if (APRICORN_TREE_COUNT > 0)
        return gApricornTrees[id].apricornType;
    else
        return 0;
}

u8 GetApricornCountByApricornTreeId(u32 id)
{
    if (IsApricornTreePicked(id))
        return 0;

    if (APRICORN_TREE_COUNT > 0)
    {
        if (gApricornTrees[id].maximum > gApricornTrees[id].minimum)
            return gApricornTrees[id].minimum + Random() % (gApricornTrees[id].maximum - gApricornTrees[id].minimum);
        else
            return gApricornTrees[id].minimum;
    }
    else
        return 0;
}

bool8 IsApricornTreePicked(u32 id)
{
    // Pokémon World: the bits are in gPwExtraSave (cleared each day)
    if (id == APRICORN_TREE_NONE || id > APRICORN_TREE_COUNT || id >= 8 * sizeof(gPwExtraSave.apricornPicked))
        return TRUE;
    return (gPwExtraSave.apricornPicked[id / 8] >> (id % 8)) & 1;
}

void SetApricornTreePicked(u32 id)
{
    if (id == APRICORN_TREE_NONE || id > APRICORN_TREE_COUNT || id >= 8 * sizeof(gPwExtraSave.apricornPicked))
        return;
    gPwExtraSave.apricornPicked[id / 8] |= 1 << (id % 8);
}
