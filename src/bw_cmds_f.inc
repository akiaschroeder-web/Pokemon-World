// Black 2's side features, part f (see bw_cmds_parts.inc): its own commands for the Hidden Grottoes
// (bw_script.c's B2OwnOp -> B2SideOp). What each does was read in Black 2's handlers (USA/Europe,
// overlay 36 unless said). Data: src/data/b2_side.h (bw/b2_side.py).

#ifdef BW_CMDS_HELPERS
#include "data/b2_side.h"
#include "ow_abilities.h"
#include "unova2_save.h"

// ---- Hidden Grottoes. Black 2 keeps them in save block 0x42 (+0xCC: a u16 per grotto, bit 0 something
// there, bits 1-4 its slot, bits 5-7 its variant; the female roll beside it, 0x0200f8b4); ours in
// gUnova2Save.grotto. Every grotto is zone 518: the routes' grotto spots run global scripts 10795-10814
// (file 1283), which enter it with 0x293; its on-load script places what's there with 0x2E6.
#define B2_GROTTO_ZONE 518
#define B2_GROTTO_ACTOR 224        // the grotto's Pokémon or item ball (0x021c9114: actor 0xE0, at 15,12)
#define B2_GROTTO_NO_HIDDEN 2431   // Black 2's flag 0x97F: set, no hidden item to find (0x021c9038)
#define GROTTO (gUnova2Save.grotto)

static u32 B2GrottoSlot(u32 g)
{
    return (GROTTO.state[g] >> 1) & 0xF;
}

static u32 B2GrottoVariant(u32 g)
{
    return (GROTTO.state[g] >> 5) & 3;
}

// 0x0200f810 with the table at 0x0208f984: 0 nothing, 1 a Pokémon (slots 0-2), 2 an item (3-6), 3 a hidden item (7-10)
static u32 B2GrottoKind(u32 g)
{
    u32 slot;
    if (g >= B2_GROTTO_COUNT || !(GROTTO.state[g] & 1))
        return 0;
    slot = B2GrottoSlot(g);
    return slot <= 2 ? 1 : slot <= 6 ? 2 : slot <= 10 ? 3 : 0;
}

static void B2GrottoSet(u32 g, u32 slot, u32 variant, u32 femaleRoll)
{
    GROTTO.state[g] = 1 | (slot << 1) | (variant << 5);
    GROTTO.femaleRoll[g] = femaleRoll;
}

// 0x021c8c34: something new - the variant rand(4), the slot by the weights (rand(100) + 1 against their
// running sum; past them slot 10), the female roll rand(100). Black 2's Grotto Pass Powers reroll an item
// up to twice for a Pokémon; ours has no Pass Powers.
static void B2GrottoFill(u32 g)
{
    u32 variant = Random() % 4, roll = Random() % 100 + 1, sum = 0, slot = 10, i;
    for (i = 0; i < ARRAY_COUNT(sB2GrottoWeights); i++)
    {
        sum += sB2GrottoWeights[i];
        if (roll <= sum)
        {
            slot = i;
            break;
        }
    }
    B2GrottoSet(g, slot, variant, Random() % 100);
}

// Ours starts later Unova with every grotto stocked (a save from before them has them all empty)
static void B2GrottoReady(void)
{
    u32 g;
    if (GROTTO.ready)
        return;
    GROTTO.ready = TRUE;
    for (g = 0; g < B2_GROTTO_COUNT; g++)
        B2GrottoFill(g);
}

// a step (ov36 0x021824e0): every 256th, each empty grotto fills with a 5% chance (0x020138a0(5) is 5
// without a Pass Power)
static void B2GrottoStep(void)
{
    u32 g;
    B2GrottoReady();
    if (++GROTTO.steps != 0)
        return;
    for (g = 0; g < B2_GROTTO_COUNT; g++)
        if (!(GROTTO.state[g] & 1) && Random() % 100 < 5)
            B2GrottoFill(g);
}

static const struct B2GrottoMon *B2GrottoMonOf(u32 g)
{
    u32 slot = B2GrottoSlot(g);
    return &sB2GrottoMons[g][slot <= 2 ? slot : 2];
}

// 0x294 (what, -> var) 0x021c8cd0: about the grotto the player is in
static u16 B2GrottoGet(u16 what)
{
    u32 g = GROTTO.current < B2_GROTTO_COUNT ? GROTTO.current : 0, v = B2GrottoVariant(g), slot = B2GrottoSlot(g);
    const struct B2GrottoMon *m = B2GrottoMonOf(g);
    switch (what)
    {
    case 0: return m->species[v];                                   // the Pokémon (national dex number)
    case 1: return m->minLevel[v] + (m->maxLevel[v] > m->minLevel[v] ? Random() % (m->maxLevel[v] - m->minLevel[v]) : 0);
    case 2: return m->form[v];
    case 3: return GROTTO.femaleRoll[g] < m->female[v];             // female
    case 4: case 5: return slot >= 3 && slot <= 10 ? sB2GrottoItems[g][slot - 3][v] : 0;   // the item, the hidden item
    case 6: return B2GrottoKind(g) == 3;                            // a hidden item is there
    case 7: return g;
    }
    return 0;
}

// 0x2E6 (0x021c93e8 -> 0x021c9038), the grotto's on-load script: what's there appears
static void B2GrottoPlace(void)
{
    u32 g = GROTTO.current < B2_GROTTO_COUNT ? GROTTO.current : 0, kind = B2GrottoKind(g), v = B2GrottoVariant(g);
    u16 gfx = OBJ_EVENT_GFX_ITEM_BALL;
    if (kind == 1)
    {
        // 0x021c90b0 -> 0x021c9114: its own look, Foongus and Amoonguss an item ball (0x021c918c)
        const struct B2GrottoMon *m = B2GrottoMonOf(g);
        u16 dex = m->species[v], sp = Species(dex);
        if (sp && dex != 590 && dex != 591)
        {
            if (m->form[v])
                sp = GetFormSpeciesId(sp, m->form[v]);
            gfx = sp + OBJ_EVENT_MON + (GROTTO.femaleRoll[g] < m->female[v] ? OBJ_EVENT_MON_FEMALE : 0);
        }
    }
    if (kind == 1 || kind == 2)
    {
        NewActorGfx(15, 12, 1, B2_GROTTO_ACTOR, gfx);
        ActorTalkSet(B2_GROTTO_ACTOR, kind);     // its script: 1 the Pokémon's, 2 the item's
    }
    if (kind == 3)
        FlagClear(BwFlagId(B2_GROTTO_NO_HIDDEN));
    else
        FlagSet(BwFlagId(B2_GROTTO_NO_HIDDEN));
}

// 0x297 (species, level, form, flags) 0x021ae3f0 -> 0x021a18d4: a wild battle. Flags as Black 2's scripts
// use them: 2 shiny (the Nature Preserve's Haxorus), 8 its hidden ability (the grottoes), 16 never shiny
// (the grottoes, Kyurem), 32 male, 64 female. Unverified: 1, 128, 512, 1024 and 2048 (no effect here).
static void B2WildBattle(u16 dex, u16 level, u16 form, u16 flags)
{
    u16 sp = Species(dex);
    u8 gender, abilityNum = 2;
    u32 personality;
    bool8 shiny;
    if (!sp)
        return;
    if (form)
        sp = GetFormSpeciesId(sp, form);
    gender = (flags & 64) ? MON_FEMALE : (flags & 32) ? MON_MALE : GetSynchronizedGender(STATIC_WILDMON_ORIGIN, sp);
    ZeroEnemyPartyMons();
    personality = GetMonPersonality(sp, gender, GetSynchronizedNature(STATIC_WILDMON_ORIGIN, sp), RANDOM_UNOWN_LETTER);
    CreateMonWithIVs(&gEnemyParty[0], sp, level, personality, OTID_STRUCT_PLAYER_ID, USE_RANDOM_IVS);
    GiveMonInitialMoveset(&gEnemyParty[0]);
    if ((flags & 8) && GetSpeciesAbility(sp, 2) != ABILITY_NONE)
        SetMonData(&gEnemyParty[0], MON_DATA_ABILITY_NUM, &abilityNum);
    if (flags & (2 | 16))
    {
        shiny = (flags & 2) != 0;
        SetMonData(&gEnemyParty[0], MON_DATA_IS_SHINY, &shiny);
    }
    BattleSetup_StartScriptedWildBattle();
    sVm.battleDest = 0;
    sVm.wait = BW_WAIT_BATTLE;
    ScriptContext_Stop();
    sB2Yield = TRUE;
}

#ifdef PLATFORM_WEB
// the test harness (Web_DebugGrotto): every grotto holds slot (v & 15), variant (v >> 4) & 3, female if v & 64
void BwScript_DebugGrotto(int v)
{
    u32 g;
    GROTTO.ready = TRUE;
    for (g = 0; g < B2_GROTTO_COUNT; g++)
        B2GrottoSet(g, v & 15, (v >> 4) & 3, (v & 64) ? 0 : 100);
}
#endif

// Black 2's own commands for its side features; FALSE: not one of them
static bool32 B2SideOp(u16 op)
{
    switch (op)
    {
    case 0x293: // (grotto) 0x021c8eec: into that grotto (its task 0x021c8f68: zone 518, tile 15,27)
    {
        u16 g = BwFlex(Read16());
        B2GrottoReady();
        GROTTO.current = g < B2_GROTTO_COUNT ? g : 0;
        sBwWarpDir = 0;
        if (BwMapChange(B2_GROTTO_ZONE, 15, 27))
            sB2Yield = TRUE;
        else
            sBwWarpDir = 0xFFFF;
        return TRUE;
    }
    case 0x294: // (what, -> var) 0x021c8cd0
    {
        u16 what = BwFlex(Read16()), dest = Read16();
        BwVarSet(dest, B2GrottoGet(what));
        return TRUE;
    }
    case 0x295: // () 0x021c8e84: the grotto's been emptied (caught, beaten or picked up)
        if (GROTTO.current < B2_GROTTO_COUNT)
            GROTTO.state[GROTTO.current] &= ~1;
        return TRUE;
    case 0x296: // () 0x021c91d0: out of the grotto, to its spot (overlay 12 0x0216ac28)
    {
        u32 g = GROTTO.current < B2_GROTTO_COUNT ? GROTTO.current : 0;
        sBwWarpDir = 1;
        if (BwMapChange(sB2GrottoExit[g].zone, sB2GrottoExit[g].x, sB2GrottoExit[g].z))
            sB2Yield = TRUE;
        else
            sBwWarpDir = 0xFFFF;
        return TRUE;
    }
    case 0x297: // (species, level, form, flags)
    {
        u16 dex = BwFlex(Read16()), level = BwFlex(Read16()), form = BwFlex(Read16()), flags = BwFlex(Read16());
        B2WildBattle(dex, level, form, flags);
        return TRUE;
    }
    case 0x2E5: // (grotto, slot, variant, female) 0x021c930c: Route 5's lesson stocks its grotto
    {
        u16 g = BwFlex(Read16()), slot = BwFlex(Read16()), v = BwFlex(Read16()), female = BwFlex(Read16());
        if (g < B2_GROTTO_COUNT)
            B2GrottoSet(g, slot, v & 3, female == 1 ? 0 : 100);
        return TRUE;
    }
    case 0x2E6: // () 0x021c93e8
        B2GrottoPlace();
        return TRUE;
    }
    return FALSE;
}
#endif
