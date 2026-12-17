// Black 2's side features, part h (see bw_cmds_parts.inc): Join Avenue (zones 490 / 491), reworked for one
// player. Black 2 fills its avenue from other players (passersby, the Union Room, the GTS); ours from its
// own fans (Bulbapedia's "Join Avenue": the NPC fans who visit without communication), who come each day.
// Black 2 runs the avenue with its area commands (set 8, overlays 58/59). Ours keeps its text, its fans,
// their phrases and dreams, and the shops' services (src/data/b2_join.h, bw/b2_join.py) and runs them from
// our own scripts (data/scripts/unova_time_skip.inc PW_Unova2_EventScript_Join*):
//  - The avenue's people are extra object templates on the avenue's map (BwScript_AddObjectTemplates, run
//    when the map's templates load), so they come and go with the camera like its own: visitors (local
//    ids 0xC8+) along the road, a clerk (0xC0 + lot) at each built shop's lot.
//  - Talking to a visitor: Invite (they open their shop in the next free lot: 8 lots) or Recommend one of
//    the shops. A shop that suits the visitor's phrase gives the phrase's points to it and the avenue;
//    the visitor may leave a souvenir. Points raise the shop's rank (more services) and the avenue's
//    (1% off per rank, up to 40%; the office's heal from rank 4; the Nursery from rank 15 after the Hall
//    of Fame: then six of the fans open Nurseries instead).
//  - Talking to a clerk: the shop's services for its type, rank and variant (A-D), each once a day.
//  - The office (zone 491): the assistants give the avenue's standing, heal and tips.
// unverified (ours): how many fans visit a day (2 + rank / 3, up to 8); a shop name's rank bands (1-3,
// 4-6, 7-10); a recommendation that doesn't suit (ours 10 points); the makeups' friendship (ours +10);
// the Nursery's warmth (ours 2 Egg cycles per level); the Antique Shop's finds (ours: Black 2's kinds of
// treasure per group, evenly); the training's new level learns no moves. Not here: the Gym Leaders' visits
// after the Hall of Fame, the avenue's own name (ours is the player's), the greeting phrases.

#ifdef BW_CMDS_HELPERS
#include "data/b2_join.h"

#define B2JOIN_LOTS 8
#define B2JOIN_VISITORS 8
#define B2JOIN_CLERK_LOCALID 0xC0
#define B2JOIN_VISITOR_LOCALID 0xC8
#define B2JOIN_LOCALID_END 0xD0
#define B2JOIN (gUnova2Save.join)

extern const u8 PW_Unova2_EventScript_JoinPerson[];

// the lots' shop places and where the clerk stands (the lot's sign, zone 490 signs 0-7), facing the road
static const u8 sB2JoinLots[B2JOIN_LOTS][3] = {
    {19, 62, DIR_WEST}, {11, 55, DIR_EAST}, {19, 48, DIR_WEST}, {11, 41, DIR_EAST},
    {19, 34, DIR_WEST}, {11, 27, DIR_EAST}, {19, 20, DIR_WEST}, {11, 13, DIR_EAST},
};
static const u8 sB2JoinVisitorSpots[B2JOIN_VISITORS][2] = {
    {15, 64}, {13, 58}, {17, 51}, {14, 44}, {16, 37}, {13, 30}, {17, 23}, {15, 16},
};

static bool32 B2JoinOnAvenue(void)
{
    return gSaveBlock1Ptr->location.mapGroup == MAP_GROUP(MAP_UNOVA2_JOIN_AVENUE_Z490)
        && gSaveBlock1Ptr->location.mapNum == MAP_NUM(MAP_UNOVA2_JOIN_AVENUE_Z490);
}

static u32 B2JoinRank(void)
{
    return B2JOIN.rank + 1;
}

static bool32 B2JoinNurseryOpen(void)
{
    return B2JoinRank() >= 15 && FlagGet(FLAG_SYS_GAME_CLEAR);
}

// a fan's shop: Janus's follows the player's trainer id; six fans open a Nursery once it's unlocked
static u32 B2JoinFanType(u32 fan, u8 *variant)
{
    const struct B2JoinFan *f = &sB2JoinFans[fan];
    if (fan == B2_JOIN_JANUS)
    {
        u32 tid = gSaveBlock2Ptr->playerTrainerId[0] | (gSaveBlock2Ptr->playerTrainerId[1] << 8);
        static const u8 sJanus[7] = {B2JOIN_RAFFLE, B2JOIN_SALON, B2JOIN_MARKET, B2JOIN_FLORIST, B2JOIN_DOJO, B2JOIN_ANTIQUE, B2JOIN_CAFE};
        *variant = 0;
        return sJanus[tid % 7];
    }
    if (f->nursery && B2JoinNurseryOpen())
    {
        *variant = 0;
        return B2JOIN_NURSERY;
    }
    *variant = f->variant;
    return f->type;
}

static u32 B2JoinShopType(u32 lot)
{
    u8 v;
    return B2JoinFanType(B2JOIN.shopFan[lot] - 1, &v);
}

static u32 B2JoinShopVariant(u32 lot)
{
    u8 v;
    B2JoinFanType(B2JOIN.shopFan[lot] - 1, &v);
    return v;
}

static bool32 B2JoinFanBusy(u32 fan)
{
    u32 i;
    for (i = 0; i < B2JOIN_LOTS; i++)
        if (B2JOIN.shopFan[i] == fan + 1)
            return TRUE;
    for (i = 0; i < B2JOIN_VISITORS; i++)
        if (B2JOIN.visitorFan[i] == fan + 1)
            return TRUE;
    return FALSE;
}

// a phrase for a visitor: half the time one that a built shop suits
static u32 B2JoinPickPhrase(void)
{
    u32 tries, p, lot;
    if (Random() % 2)
    {
        for (tries = 0; tries < 20; tries++)
        {
            p = Random() % ARRAY_COUNT(sB2JoinPhrases);
            for (lot = 0; lot < B2JOIN_LOTS; lot++)
                if (B2JOIN.shopFan[lot] && (sB2JoinPhrases[p].shops & (1 << B2JoinShopType(lot))) && !sB2JoinPhrases[p].clerk)
                    return p;
        }
    }
    return Random() % ARRAY_COUNT(sB2JoinPhrases);
}

// a new day: the shops' services again, and new visitors (the first day: Janus, the tutorial's)
static void B2JoinNewDay(void)
{
    u32 i, n, fan, tries;
    RtcCalcLocalTime();
    if (B2JOIN.day == (u16)gLocalTime.days && B2JOIN.dayStarted)
        return;
    B2JOIN.day = gLocalTime.days;
    B2JOIN.dayStarted = TRUE;
    memset(B2JOIN.used, 0, sizeof(B2JOIN.used));
    memset(B2JOIN.visitorFan, 0, sizeof(B2JOIN.visitorFan));
    n = 2 + B2JoinRank() / 3;
    if (n > B2JOIN_VISITORS)
        n = B2JOIN_VISITORS;
    for (i = 0; i < n; i++)
    {
        if (i == 0 && !B2JoinFanBusy(B2_JOIN_JANUS) && B2JOIN.invited == 0)
            fan = B2_JOIN_JANUS;
        else
        {
            for (tries = 0; tries < 40; tries++)
            {
                fan = Random() % (B2_JOIN_FANS - 1);
                if (!B2JoinFanBusy(fan))
                    break;
            }
            if (tries == 40)
                break;
        }
        B2JOIN.visitorFan[i] = fan + 1;
        B2JOIN.visitorPhrase[i] = B2JoinPickPhrase();
    }
}

static struct ObjectEventTemplate *B2JoinAddTemplate(u32 *n, u8 localId, u16 gfx, s16 x, s16 y, u8 movement)
{
    struct ObjectEventTemplate *t;
    if (*n >= OBJECT_EVENT_TEMPLATES_COUNT)
        return NULL;
    t = &gSaveBlock1Ptr->objectEventTemplates[(*n)++];
    memset(t, 0, sizeof(*t));
    t->localId = localId;
    t->graphicsId = gfx;
    t->kind = OBJ_KIND_NORMAL;
    t->x = x;
    t->y = y;
    t->elevation = 3;
    t->movementType = movement;
    t->trainerType = TRAINER_TYPE_NONE;
    t->script = PW_Unova2_EventScript_JoinPerson;
    return t;
}

static void B2JoinBuildTemplates(void)
{
    static const u8 sFace[] = {[DIR_WEST] = MOVEMENT_TYPE_FACE_LEFT, [DIR_EAST] = MOVEMENT_TYPE_FACE_RIGHT};
    u32 n = min(gMapHeader.events->objectEventCount, OBJECT_EVENT_TEMPLATES_COUNT), i;
    memset(&gSaveBlock1Ptr->objectEventTemplates[n], 0, sizeof(gSaveBlock1Ptr->objectEventTemplates[0]) * (OBJECT_EVENT_TEMPLATES_COUNT - n));
    if (!B2JOIN.open)
        return;
    for (i = 0; i < n; i++)   // the intro's crowd (its own people 1-5) has gone
        if (gSaveBlock1Ptr->objectEventTemplates[i].localId >= 1 && gSaveBlock1Ptr->objectEventTemplates[i].localId <= 5)
            gSaveBlock1Ptr->objectEventTemplates[i].x = gSaveBlock1Ptr->objectEventTemplates[i].y = -100;
    B2JoinNewDay();
    for (i = 0; i < B2JOIN_LOTS; i++)
        if (B2JOIN.shopFan[i])
            B2JoinAddTemplate(&n, B2JOIN_CLERK_LOCALID + i, BwObjCodeGfx(sB2JoinFans[B2JOIN.shopFan[i] - 1].obj),
                              sB2JoinLots[i][0], sB2JoinLots[i][1], sFace[sB2JoinLots[i][2]]);
    for (i = 0; i < B2JOIN_VISITORS; i++)
        if (B2JOIN.visitorFan[i])
            B2JoinAddTemplate(&n, B2JOIN_VISITOR_LOCALID + i, BwObjCodeGfx(sB2JoinFans[B2JOIN.visitorFan[i] - 1].obj),
                              sB2JoinVisitorSpots[i][0], sB2JoinVisitorSpots[i][1], MOVEMENT_TYPE_LOOK_AROUND);
}

// the avenue changed while you're on it: its people again (gone ones removed, new ones in view)
static void B2JoinRefresh(void)
{
    u32 i;
    B2JoinBuildTemplates();
    for (i = B2JOIN_CLERK_LOCALID; i < B2JOIN_LOCALID_END; i++)
    {
        if (!FindObjectEventTemplateByLocalId(i, gSaveBlock1Ptr->objectEventTemplates, BwScript_ObjectTemplateCount()))
            RemoveObjectEventByLocalIdAndMap(i, gSaveBlock1Ptr->location.mapNum, gSaveBlock1Ptr->location.mapGroup);
    }
    TrySpawnObjectEvents(0, 0);
}

// a shop's name in gStringVar1 (Black 2's prefix / suffix around its owner's name, by the shop's rank)
static void B2JoinShopName(u32 lot, u8 *dst)
{
    u32 type = B2JoinShopType(lot), r = B2JOIN.shopRank[lot], band = r < 3 ? 0 : r < 6 ? 1 : 2;
    u8 *p = StringCopy(dst, sB2JoinShopNames[type][band].pre);
    p = StringCopy(p, sB2JoinFans[B2JOIN.shopFan[lot] - 1].name);
    StringCopy(p, sB2JoinShopNames[type][band].suf);
}

static void B2JoinAddAvenuePoints(u32 pts)
{
    u32 next;
    B2JOIN.popularity += pts;
    for (;;)
    {
        u32 r = B2JoinRank();
        if (r >= 100)
            break;
        next = r < 10 ? sB2JoinAvenueNext[r] : r <= 20 ? 1000 : r <= 41 ? 1500 : 2000;
        if (B2JOIN.popularity < next)
            break;
        B2JOIN.popularity -= next;
        B2JOIN.rank++;
        B2JOIN.rankedUp = TRUE;
    }
}

static void B2JoinAddShopPoints(u32 lot, u32 pts)
{
    B2JOIN.shopPoints[lot] += pts;
    while (B2JOIN.shopRank[lot] < 9 && B2JOIN.shopPoints[lot] >= sB2JoinShopNext[B2JOIN.shopRank[lot]])
    {
        B2JOIN.shopPoints[lot] -= sB2JoinShopNext[B2JOIN.shopRank[lot]];
        B2JOIN.shopRank[lot]++;
    }
}

static u32 B2JoinPrice(u32 price)
{
    u32 off = B2JoinRank() > 40 ? 40 : B2JoinRank();
    return price - price * off / 100;
}

static int B2JoinTalkedVisitor(void)
{
    u32 id = gSpecialVar_LastTalked;
    return id >= B2JOIN_VISITOR_LOCALID && id < B2JOIN_LOCALID_END && B2JOIN.visitorFan[id - B2JOIN_VISITOR_LOCALID]
         ? (int)(id - B2JOIN_VISITOR_LOCALID) : -1;
}

static int B2JoinTalkedClerk(void)
{
    u32 id = gSpecialVar_LastTalked;
    return id >= B2JOIN_CLERK_LOCALID && id < B2JOIN_VISITOR_LOCALID && B2JOIN.shopFan[id - B2JOIN_CLERK_LOCALID]
         ? (int)(id - B2JOIN_CLERK_LOCALID) : -1;
}

// the shop's services today (its type, variant and rank): their indexes in sB2JoinServices
static u32 B2JoinServices(u32 lot, u16 *out)
{
    u32 type = B2JoinShopType(lot), v = B2JoinShopVariant(lot), rank = B2JOIN.shopRank[lot] + 1, i, n = 0;
    for (i = sB2JoinServiceIndex[type][0]; i < sB2JoinServiceIndex[type][0] + sB2JoinServiceIndex[type][1]; i++)
    {
        const struct B2JoinService *s = &sB2JoinServices[i];
        if (rank >= s->rankMin && rank <= s->rankMax && (s->variants & (1 << v)))
            out[n++] = i;
    }
    return n;
}

static EWRAM_DATA u16 sB2JoinService = 0;
static EWRAM_DATA u8 sB2JoinLot = 0;

// --- natives (data/scripts/unova_time_skip.inc)

// overworld.c: the avenue's people as extra object templates, after the map's own
void BwScript_AddObjectTemplates(void)
{
    if (BW_B2 && B2JoinOnAvenue())
        B2JoinBuildTemplates();
}

// event_object_movement.c...: the current map's object templates, with the extra ones
u32 BwScript_ObjectTemplateCount(void)
{
    u32 n = gMapHeader.events ? min(gMapHeader.events->objectEventCount, OBJECT_EVENT_TEMPLATES_COUNT) : 0;
    while (n < OBJECT_EVENT_TEMPLATES_COUNT && gSaveBlock1Ptr->objectEventTemplates[n].localId >= B2JOIN_CLERK_LOCALID
           && gSaveBlock1Ptr->objectEventTemplates[n].localId < B2JOIN_LOCALID_END)
        n++;
    return n;
}

// the intro's end: the avenue opens (its crowd goes: Black 2's on-load script 1 removes them at 6)
void B2Join_Open(struct ScriptContext *ctx)
{
    B2JOIN.open = TRUE;
    if (B2JOIN.rank == 0 && B2JOIN.popularity == 0)
        B2JOIN.dayStarted = FALSE;
    BwVarSet(0x4110, 6);
    BwVarSet(0x410B, 1);
    B2JoinRefresh();
}

// who was talked to: RESULT 0 a visitor (gStringVar1 the name, gStringVar2 their phrase), 1 a clerk
// (gStringVar1 the shop's name, gStringVar2 its rank, gStringVar3 its owner), 2 nobody
void B2Join_Who(struct ScriptContext *ctx)
{
    int v = B2JoinTalkedVisitor(), c = B2JoinTalkedClerk();
    if (v >= 0)
    {
        StringCopy(gStringVar1, sB2JoinFans[B2JOIN.visitorFan[v] - 1].name);
        StringExpandPlaceholders(gStringVar2, sB2JoinPhrases[B2JOIN.visitorPhrase[v]].text);
        gSpecialVar_Result = 0;
    }
    else if (c >= 0)
    {
        B2JoinShopName(c, gStringVar1);
        ConvertIntToDecimalStringN(gStringVar2, B2JOIN.shopRank[c] + 1, STR_CONV_MODE_LEFT_ALIGN, 2);
        StringCopy(gStringVar3, sB2JoinFans[B2JOIN.shopFan[c] - 1].name);
        sB2JoinLot = c;
        gSpecialVar_Result = 1;
    }
    else
        gSpecialVar_Result = 2;
}

// Invite: RESULT 0 no free lot, 1 the dream (gStringVar4), the shop type in gStringVar2
void B2Join_Dream(struct ScriptContext *ctx)
{
    int v = B2JoinTalkedVisitor();
    u32 lot;
    u8 variant;
    gSpecialVar_Result = 0;
    if (v < 0)
        return;
    for (lot = 0; lot < B2JOIN_LOTS && B2JOIN.shopFan[lot]; lot++)
        ;
    if (lot == B2JOIN_LOTS)
        return;
    {
        u32 type = B2JoinFanType(B2JOIN.visitorFan[v] - 1, &variant);
        StringExpandPlaceholders(gStringVar4, sB2JoinDreams[type]);
        StringCopy(gStringVar2, sB2JoinTypeNames[type]);
    }
    gSpecialVar_Result = 1;
}

// they open their shop in the first free lot and leave the road
void B2Join_Invite(struct ScriptContext *ctx)
{
    int v = B2JoinTalkedVisitor();
    u32 lot;
    if (v < 0)
        return;
    for (lot = 0; lot < B2JOIN_LOTS && B2JOIN.shopFan[lot]; lot++)
        ;
    if (lot == B2JOIN_LOTS)
        return;
    B2JOIN.shopFan[lot] = B2JOIN.visitorFan[v];
    B2JOIN.shopRank[lot] = 0;
    B2JOIN.shopPoints[lot] = 0;
    B2JOIN.visitorFan[v] = 0;
    if (B2JOIN.invited < 0xFFFF)
        B2JOIN.invited++;
    B2JoinShopName(lot, gStringVar1);
    B2JoinRefresh();
}

// Recommend: the built shops in a menu (id = lot), RESULT how many
void B2Join_PushShops(struct ScriptContext *ctx)
{
    u32 lot, n = 0;
    for (lot = 0; lot < B2JOIN_LOTS; lot++)
    {
        struct ListMenuItem item;
        u8 *name;
        if (!B2JOIN.shopFan[lot])
            continue;
        name = Alloc(100);
        B2JoinShopName(lot, name);
        item.name = name;
        item.id = lot;
        MultichoiceDynamic_PushElement(item);
        n++;
    }
    gSpecialVar_Result = n;
}

// VAR_0x8004 the shop recommended. RESULT 0 not what they wanted, 1 delighted (points), 2 and a
// souvenir (gStringVar2 the item); VAR_0x8005 1 when the avenue's rank went up (gStringVar3 the new rank)
void B2Join_Recommend(struct ScriptContext *ctx)
{
    int v = B2JoinTalkedVisitor();
    u32 lot = gSpecialVar_0x8004, type, pts, ok, res;
    const struct B2JoinPhrase *ph;
    gSpecialVar_Result = 0;
    if (v < 0 || lot >= B2JOIN_LOTS || !B2JOIN.shopFan[lot])
        return;
    ph = &sB2JoinPhrases[B2JOIN.visitorPhrase[v]];
    type = B2JoinShopType(lot);
    ok = (ph->shops & (1 << type)) != 0;
    if (ph->clerk)
        ok = (ph->clerk == 1) == (sB2JoinFans[B2JOIN.shopFan[lot] - 1].female != 0);
    pts = ok ? ph->points : 10;
    B2JOIN.rankedUp = FALSE;
    B2JoinAddShopPoints(lot, pts);
    B2JoinAddAvenuePoints(pts);
    if (B2JOIN.recommended < 0xFFFF)
        B2JOIN.recommended++;
    res = ok;
    if (ok)
    {
        u32 r = B2JoinRank(), chance = r <= 18 ? sB2JoinSouvenirChance[r - 1] : r <= 20 ? 30 : r <= 59 ? 35 + (r - 21) / 10 * 5 : 55;
        if (Random() % 100 < chance)
        {
            u32 band = r < 20 ? 0 : r >= 100 ? 9 : r / 10 - 1, roll = Random() % 100, i, acc = 0;
            for (i = 0; i < ARRAY_COUNT(sB2JoinSouvenirs); i++)
            {
                acc += sB2JoinSouvenirs[i].chance[band];
                if (roll < acc)
                    break;
            }
            if (i < ARRAY_COUNT(sB2JoinSouvenirs) && AddBagItem(sB2JoinSouvenirs[i].item, 1))
            {
                CopyItemName(sB2JoinSouvenirs[i].item, gStringVar2);
                res = 2;
            }
        }
    }
    B2JOIN.visitorFan[v] = 0;   // they go to the shop
    gSpecialVar_0x8005 = B2JOIN.rankedUp;
    if (B2JOIN.rankedUp)
        ConvertIntToDecimalStringN(gStringVar3, B2JoinRank(), STR_CONV_MODE_LEFT_ALIGN, 3);
    gSpecialVar_Result = res;
    B2JoinRefresh();
}

// the clerk's menu: today's services (id = index; "name  price"), RESULT how many
void B2Join_PushServices(struct ScriptContext *ctx)
{
    u16 list[64];
    u32 n = B2JoinServices(sB2JoinLot, list), i;
    for (i = 0; i < n; i++)
    {
        const struct B2JoinService *s = &sB2JoinServices[list[i]];
        struct ListMenuItem item;
        u8 *name = Alloc(100), *p;
        p = StringCopy(name, s->name);
        if (s->price)
        {
            *p++ = CHAR_SPACE;
            *p++ = CHAR_CURRENCY;
            p = ConvertIntToDecimalStringN(p, B2JoinPrice(s->price), STR_CONV_MODE_LEFT_ALIGN, 6);
        }
        item.name = name;
        item.id = list[i];
        MultichoiceDynamic_PushElement(item);
    }
    gSpecialVar_Result = n;
}

// VAR_0x8004 the service chosen. RESULT 0 bought / ready, 1 used today already, 2 not enough money,
// 3 no room in the bag. Also VAR_0x8005: 1 it needs a Pokémon chosen, 2 an Egg. gStringVar2 its name
void B2Join_Pick(struct ScriptContext *ctx)
{
    u32 idx = gSpecialVar_0x8004, slot;
    const struct B2JoinService *s;
    gSpecialVar_0x8005 = 0;
    gSpecialVar_Result = 1;
    if (idx >= ARRAY_COUNT(sB2JoinServices))
        return;
    s = &sB2JoinServices[idx];
    slot = idx - sB2JoinServiceIndex[B2JoinShopType(sB2JoinLot)][0];
    StringCopy(gStringVar2, s->name);
    sB2JoinService = idx;
    if (slot < 64 && (B2JOIN.used[sB2JoinLot] & (1ull << slot)))
        return;
    if (!IsEnoughMoney(&gSaveBlock1Ptr->money, B2JoinPrice(s->price)))
    {
        gSpecialVar_Result = 2;
        return;
    }
    if (s->kind == B2JOIN_ITEM && !CheckBagHasSpace(s->item, s->qty))
    {
        gSpecialVar_Result = 3;
        return;
    }
    if (s->kind == B2JOIN_FRIEND || s->kind == B2JOIN_LEVEL || s->kind == B2JOIN_EV)
        gSpecialVar_0x8005 = 1;
    else if (s->kind == B2JOIN_WARM)
        gSpecialVar_0x8005 = 2;
    gSpecialVar_Result = 0;
}

static void B2JoinRaiseLevel(struct Pokemon *mon, u32 n)
{
    u32 species = GetMonData(mon, MON_DATA_SPECIES), level = GetMonData(mon, MON_DATA_LEVEL) + n, exp;
    if (level > MAX_LEVEL)
        level = MAX_LEVEL;
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
    SetMonData(mon, MON_DATA_EXP, &exp);
    CalculateMonStats(mon);
}

static void B2JoinAddEvs(struct Pokemon *mon, u32 stat, s32 amount)
{
    u32 i, total = 0;
    s32 ev = GetMonData(mon, MON_DATA_HP_EV + stat);
    for (i = 0; i < NUM_STATS; i++)
        total += GetMonData(mon, MON_DATA_HP_EV + i);
    if (amount > 0 && total + amount > MAX_TOTAL_EVS)
        amount = MAX_TOTAL_EVS - total;
    ev += amount;
    if (ev > MAX_PER_STAT_EVS)
        ev = MAX_PER_STAT_EVS;
    if (ev < 0)
        ev = 0;
    SetMonData(mon, MON_DATA_HP_EV + stat, &ev);
    CalculateMonStats(mon);
}

// the service is done (VAR_0x8004 the party member for the ones on a Pokémon, PARTY_SIZE+ cancelled).
// RESULT 0 done (gStringVar2 the item / prize, gStringVar1 the Pokémon), 1 cancelled, 2 not an Egg / an
// Egg (that service can't), 3 nothing to gain (full level / friendship)
void B2Join_Do(struct ScriptContext *ctx)
{
    const struct B2JoinService *s = &sB2JoinServices[sB2JoinService];
    u32 slot = sB2JoinService - sB2JoinServiceIndex[B2JoinShopType(sB2JoinLot)][0];
    u32 rank = B2JOIN.shopRank[sB2JoinLot], k;
    struct Pokemon *mon = NULL;
    gSpecialVar_Result = 1;
    if (s->kind == B2JOIN_FRIEND || s->kind == B2JOIN_LEVEL || s->kind == B2JOIN_EV || s->kind == B2JOIN_WARM)
    {
        if (gSpecialVar_0x8004 >= PARTY_SIZE)
            return;
        mon = &gPlayerParty[gSpecialVar_0x8004];
        gSpecialVar_Result = 2;
        if ((s->kind == B2JOIN_WARM) != (GetMonData(mon, MON_DATA_IS_EGG) != 0))
            return;
        GetMonNickname(mon, gStringVar1);
        gSpecialVar_Result = 3;
        if (s->kind == B2JOIN_LEVEL && GetMonData(mon, MON_DATA_LEVEL) >= MAX_LEVEL)
            return;
    }
    switch (s->kind)
    {
    case B2JOIN_ITEM:
        AddBagItem(s->item, s->qty);
        CopyItemNameHandlePlural(s->item, gStringVar2, s->qty);
        break;
    case B2JOIN_FRIEND:
    {
        u32 f = GetMonData(mon, MON_DATA_FRIENDSHIP) + s->amount;
        if (f > 255)
            f = 255;
        SetMonData(mon, MON_DATA_FRIENDSHIP, &f);
        if (s->qty)
            B2JoinAddEvs(mon, s->stat, -(s32)s->qty);
        break;
    }
    case B2JOIN_LEVEL:
        B2JoinRaiseLevel(mon, s->amount);
        break;
    case B2JOIN_EV:
        B2JoinAddEvs(mon, s->stat, s->amount);
        break;
    case B2JOIN_WARM:
    {
        s32 c = GetMonData(mon, MON_DATA_FRIENDSHIP) - 2 * s->amount;
        if (c < 0)
            c = 0;
        SetMonData(mon, MON_DATA_FRIENDSHIP, &c);
        break;
    }
    case B2JOIN_RAFFLE_DRAW:
    {
        u32 roll = Random() % 10000, acc = 0, i, item = ITEM_BERRY_JUICE;
        for (i = 0; i < ARRAY_COUNT(sB2JoinRafflePrizes); i++)
        {
            acc += sB2JoinRafflePrizes[i].chance[rank];
            if (roll < acc)
            {
                item = sB2JoinRafflePrizes[i].item;
                break;
            }
        }
        if (!AddBagItem(item, 1))
        {
            gSpecialVar_Result = 4;
            return;
        }
        CopyItemName(item, gStringVar2);
        break;
    }
    case B2JOIN_APPRAISE:
    {
        u32 g = s->amount < 4 ? s->amount : 0, item = sB2JoinAppraise[g][Random() % sB2JoinAppraiseCount[g]];
        if (!AddBagItem(item, 1))
        {
            gSpecialVar_Result = 4;
            return;
        }
        CopyItemName(item, gStringVar2);
        break;
    }
    }
    RemoveMoney(&gSaveBlock1Ptr->money, B2JoinPrice(s->price));
    if (slot < 64)
        B2JOIN.used[sB2JoinLot] |= 1ull << slot;
    k = s->kind;
    gSpecialVar_Result = 0;
    gSpecialVar_0x8005 = k;   // the script's line for it
}

// the office: RESULT the avenue's rank; gStringVar1 recommended, gStringVar2 invited, gStringVar3 its
// reputation, gStringVar4 the player's avenue and rank line
void B2Join_Status(struct ScriptContext *ctx)
{
    u32 r = B2JoinRank(), i;
    const u8 *rep = sB2JoinReputations[0].name;
    for (i = 0; i < ARRAY_COUNT(sB2JoinReputations); i++)
        if (r >= sB2JoinReputations[i].rank)
            rep = sB2JoinReputations[i].name;
    ConvertIntToDecimalStringN(gStringVar1, B2JOIN.recommended, STR_CONV_MODE_LEFT_ALIGN, 5);
    ConvertIntToDecimalStringN(gStringVar2, B2JOIN.invited, STR_CONV_MODE_LEFT_ALIGN, 5);
    StringCopy(gStringVar3, rep);
    {
        u8 *p = StringCopy(gStringVar4, gSaveBlock2Ptr->playerName);
        static const u8 sRank[] = _("'s Join Avenue: Rank ");
        p = StringCopy(p, sRank);
        ConvertIntToDecimalStringN(p, r, STR_CONV_MODE_LEFT_ALIGN, 3);
    }
    gSpecialVar_Result = r;
}

#ifdef PLATFORM_WEB
// testing (tools/web): Web_DebugJoin(n) - 1 the avenue open, a new day; 2 + rank r*16 sets the rank;
// 4 Janus's shop in lot 0 and Alpi's Dojo in lot 1
void BwScript_DebugJoin(int v)
{
    if (v & 1)
    {
        B2JOIN.open = TRUE;
        BwVarSet(0x4110, 6);
        BwVarSet(0x410B, 1);
    }
    if (v & 2)
        B2JOIN.rank = (v >> 4) ? (v >> 4) - 1 : 0;
    if (v & 4)
    {
        B2JOIN.shopFan[0] = B2_JOIN_JANUS + 1;
        B2JOIN.shopFan[1] = 12 + 1;   // Alpi: Dojo A
        B2JOIN.invited = 2;
    }
    B2JOIN.dayStarted = FALSE;
    if (B2JoinOnAvenue())
        B2JoinRefresh();
}
#endif
#endif
