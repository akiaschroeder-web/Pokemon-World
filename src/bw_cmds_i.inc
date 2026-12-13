// Black 2's side features, part i (see bw_cmds_parts.inc): Pokéstar Studios (zones 566-568, 574, 586).
// Black 2's movies (src/data/b2_pokestar.h, bw/b2_pokestar.py: its 41 scripts, casts and lines), filmed
// as battles on our (pokeemerald-expansion's) engine and run from our own scripts
// (data/scripts/unova_time_skip.inc PW_Unova2_EventScript_Star*):
//  - The soundstage desk (zone 568, script 10817): pick an unlocked script, rental Pokémon (the movie's
//    cast) or, after a good ending with the rentals, your own; then the shoot: a battle against the
//    co-star's props. Black 2's rules (Bulbapedia, "Pokéstar Studios"): no damage spread (every hit the
//    highest roll); the co-star's Pokémon use the move slot the player's last line called for (before any,
//    their own pick); the scenes are turns, and the movie ends when its mission is done, fails or the scenes
//    run out. Each scene opens with its lines (the co-star's, then the player's) and the scene's event:
//    more lines and up to four lines for the player to say (a 2x2 choice in the battle's text box), each
//    with its reply. The ending (the mission done, or which way it failed, and the last line chosen) plays
//    its lines in the battle; its score makes it bad, good or strange.
//  - Then the film can be released on one of the theater's eight screens (zone 574's reception, script
//    10865): watching it replays its lines; the first time, Stu Deeoh's review and the star points (good +3,
//    bad +1, strange +15; star levels at 20 / 40 / 70 / 95 points).
//  - Unlocks (Bulbapedia): Brycen-Man from the start; Invaders, Timegate Traveler, Mystery Doors, Red Fog
//    once Brycen-Man's first is filmed; Brycen-Man's 2nd, Big Monster, Love and Battles, Ghost Eraser after
//    the Hall of Fame; The Giant Woman! at star level 3, Everlasting Memories at 4; Full Metal Cop once a film
//    makes 500 billion; Strikes Back Harder after good endings on all the others; a series' next movie after
//    a good ending on the one before.
// Ours (unverified): the box office (50 billion + 5 per point of the ending's score and the lines' points, +
// 20 per star level); the opponents' AI before a line is chosen (no flags: their moves at random); a
// non-damaging first move (Black 2's condition 8) is judged by the foe's HP after the first scene; the
// players' "any time" lines (condition 1) when the move was chosen; the desk's new-script announcements
// and the fans' gifts aren't here.

#ifdef BW_CMDS_HELPERS
struct B2StarMon
{
    u16 species, item, moves[MAX_MON_MOVES];
    u8 level, nature, gender, ability;
    u8 iv[6], ev[6];   // HP Atk Def Spe SpA SpD
};
struct B2StarChoice { u16 line, reply; u8 slot; s8 points; };
struct B2StarEvent { s16 type; u8 need, cond; u16 arg; s16 score; u16 seq, seqCount, choice; u8 choiceCount; };
enum
{
    B2STAR_UNLOCK_START, B2STAR_UNLOCK_GROSS, B2STAR_UNLOCK_BRYCEN1, B2STAR_UNLOCK_HOF, B2STAR_UNLOCK_STAR3,
    B2STAR_UNLOCK_STAR4, B2STAR_UNLOCK_ALL, B2STAR_UNLOCK_NEVER, B2STAR_UNLOCK_PREV, B2STAR_UNLOCK_HOF_PREV,
};
struct B2StarMovie
{
    const u8 *title, *plot, *mission, *subtitle[2], *actor[2], *role;
    u16 foePic[2], rolePic[2];
    u16 roleSpecies, target, targetMove;
    u8 series, number, scenes, missionType, nPlayer, nFoe, unlock;
    u16 firstMon, firstEvent, eventCount;
    u16 turnA[20], turnB[20];
};
#include "data/b2_pokestar.h"

#define B2STAR (gUnova2Save.star)
#define B2STAR_HOF_FLAG 0x960      // Black 2's Hall of Fame (as the PWT's)
#define B2STAR_STORY_VAR 0x4001    // Black 2's var: 1 after the first shoot (zone 568's scene 10823), 2 after it
#define B2STAR_QUEUE 40
enum { B2STAR_BAD, B2STAR_GOOD, B2STAR_STRANGE };

extern const u8 gB2StarDesk_30[], gB2StarDesk_31[], gB2StarDesk_32[], gB2StarDesk_33[], gB2StarDesk_34[];
extern const u8 gB2StarDesk_36[], gB2StarDesk_37[], gB2StarDesk_38[], gB2StarDesk_39[], gB2StarDesk_40[];
extern const u8 gB2StarTheater_11[], gB2StarTheater_12[], gB2StarTheater_13[];
extern const u8 BattleScript_PwStarTalkRet[], BattleScript_PwStarTalkDone[], BattleScript_PwStarWrap[];

// the shoot in progress
static EWRAM_DATA struct
{
    u8 movie, male, active, turns;
    u8 lastChoice;          // the last line chosen: its place (1-based) in its list; 0 none yet
    u8 slot;                // the co-star's move slot from the last line; 0xFF their own pick
    u8 koTotal, koTurn, targetKO, targetRightMove, otherKO, noDamage, decided, own;
    u8 qLen, qPos;
    s16 choiceEvent;        // a choice to make after the queued lines (-1 none)
    u8 choiceState, cursor;
    s16 points;
    u16 foeHp;
    u16 queue[B2STAR_QUEUE];
    u8 anyFired[16];        // the "any time" events done (bit per event of the movie)
    struct B2StarFilm film; // what's recorded for the theater
    u8 playback;            // the theater's showing it (a recorded battle); the choices come from the reel
    u8 nChoices, timer;
    u8 choices[B2STAR_REEL_CHOICES];   // the lines chosen (filming: as made; playback: to make)
    u8 buf[1000];
} sB2Star = {0};

// the shoot's recording, taken as it ends (then the film waiting for release, gB2StarReels[8])
static EWRAM_DATA struct B2StarReel sB2StarTake = {0};

static const struct B2StarMovie *B2StarMovie(void)
{
    return &sB2StarMovies[sB2Star.movie < B2STAR_MOVIES ? sB2Star.movie : 0];
}

static bool32 B2StarBit(const u8 *bits, u32 m)
{
    return (bits[m / 8] >> (m % 8)) & 1;
}

static void B2StarSetBit(u8 *bits, u32 m)
{
    bits[m / 8] |= 1 << (m % 8);
}

static u32 B2StarLevel(void)
{
    u32 p = B2STAR.points;
    return p >= 95 ? 4 : p >= 70 ? 3 : p >= 40 ? 2 : p >= 20 ? 1 : 0;
}

static bool32 B2StarUnlocked(u32 m)
{
    const struct B2StarMovie *mv = &sB2StarMovies[m];
    u32 i;
    switch (mv->unlock)
    {
    case B2STAR_UNLOCK_START:   return TRUE;
    case B2STAR_UNLOCK_GROSS:   return B2STAR.bestGross >= 500;
    case B2STAR_UNLOCK_BRYCEN1: return B2StarBit(B2STAR.filmed, 0);
    case B2STAR_UNLOCK_HOF:     return BwFlagGet(B2STAR_HOF_FLAG);
    case B2STAR_UNLOCK_STAR3:   return B2StarLevel() >= 3;
    case B2STAR_UNLOCK_STAR4:   return B2StarLevel() >= 4;
    case B2STAR_UNLOCK_ALL:
        for (i = 0; i < B2STAR_MOVIES; i++)
            if (i != m && sB2StarMovies[i].unlock != B2STAR_UNLOCK_NEVER && !B2StarBit(B2STAR.good, i))
                return FALSE;
        return TRUE;
    case B2STAR_UNLOCK_PREV:     return m > 0 && B2StarBit(B2STAR.good, m - 1);
    case B2STAR_UNLOCK_HOF_PREV: return m > 0 && B2StarBit(B2STAR.good, m - 1) && BwFlagGet(B2STAR_HOF_FLAG);
    }
    return FALSE;
}

// sB2StarText line i for this film, expanded into dest (gStringVar1 the starring Pokémon's name)
static void B2StarExpand(u8 *dest, u32 i, bool32 male, u16 species)
{
    const u8 *s = i && i < ARRAY_COUNT(sB2StarText) ? sB2StarText[i][male ? 1 : 0] : NULL;
    StringCopy(gStringVar1, GetSpeciesName(species ? species : SPECIES_RIOLU));
    if (!s)
        s = gText_EmptyString2;
    StringExpandPlaceholders(dest, s);
}

static void B2StarRecord(u32 line)
{
    struct B2StarFilm *f = &sB2Star.film;
    if (line && f->count < ARRAY_COUNT(f->lines))
        f->lines[f->count++] = line;
}

static void B2StarQueue(u32 line)
{
    if (line && sB2Star.qLen < B2STAR_QUEUE)
        sB2Star.queue[sB2Star.qLen++] = line;
}

static void B2StarQueueEvent(u32 e)
{
    const struct B2StarEvent *ev = &sB2StarEvents[e];
    u32 i;
    for (i = 0; i < ev->seqCount; i++)
        B2StarQueue(sB2StarSeq[ev->seq + i]);
    if (ev->choiceCount)
        sB2Star.choiceEvent = e;
}

// the movie's event of this type for the last line chosen and the condition (the most specific)
static int B2StarFindEvent(int type, u32 cond)
{
    const struct B2StarMovie *mv = B2StarMovie();
    int best = -1, bestScore = -1;
    u32 i;
    for (i = mv->firstEvent; i < mv->firstEvent + mv->eventCount; i++)
    {
        const struct B2StarEvent *ev = &sB2StarEvents[i];
        int score;
        if (ev->type != type || (ev->cond && ev->cond != cond) || (ev->need && ev->need != sB2Star.lastChoice))
            continue;
        score = (ev->cond ? 2 : 0) + (ev->need ? 1 : 0);
        if (score > bestScore)
            best = i, bestScore = score;
    }
    return best;
}

static enum BattlerId B2StarFoe(void)
{
    return GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
}

static enum BattlerId B2StarPlayer(void)
{
    return GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
}

static bool32 B2StarAllFoesOut(bool32 butTarget)
{
    const struct B2StarMovie *mv = B2StarMovie();
    u32 i;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_OPPONENT_A][i];
        u32 sp = GetMonData(mon, MON_DATA_SPECIES);
        if (!sp || GetMonData(mon, MON_DATA_HP) == 0)
            continue;
        if (butTarget && sp == mv->target)
            continue;
        return FALSE;
    }
    return TRUE;
}

// the mission's state: 0 going on, 1 done, else 0x100 | the failure's condition (Black 2's codes)
#define B2STAR_FAIL(c) (0x100 | (c))
static u32 B2StarJudge(bool32 endOfTurn, bool32 lost)
{
    const struct B2StarMovie *mv = B2StarMovie();
    u32 type = mv->missionType;
    if (lost)
        return type == 8 ? 1 : B2STAR_FAIL(3);
    if (endOfTurn && sB2Star.turns == 1 && sB2Star.noDamage && B2StarFindEvent(101, 8) >= 0)
        return B2STAR_FAIL(8);
    switch (type)
    {
    case 0:
        if (B2StarAllFoesOut(FALSE))
            return 1;
        if (endOfTurn && !sB2Star.koTurn)
            return B2STAR_FAIL(0);
        break;
    case 1:
        if (B2StarAllFoesOut(FALSE))
            return 1;
        break;
    case 2:
        if (sB2Star.targetKO)
            return sB2Star.targetRightMove ? 1 : B2STAR_FAIL(9);
        break;
    case 3:
        if (sB2Star.targetKO)
            return 1;
        break;
    case 4:
        if (sB2Star.otherKO)
            return B2StarFindEvent(101, 6) >= 0 ? B2STAR_FAIL(6) : B2STAR_FAIL(4);
        if (sB2Star.targetKO)
            return 1;
        break;
    case 5:
        if (sB2Star.targetKO)
            return B2STAR_FAIL(4);
        if (B2StarAllFoesOut(TRUE))
            return 1;
        break;
    case 7:
        if (sB2Star.koTotal)
            return B2STAR_FAIL(4);
        break;
    case 8:
        if (sB2Star.koTotal)
            return B2STAR_FAIL(5);
        break;
    }
    if (endOfTurn && sB2Star.turns >= mv->scenes)
        return type == 7 ? 1 : B2STAR_FAIL(2);
    if (!endOfTurn && B2StarAllFoesOut(FALSE))
        return B2STAR_FAIL(0);   // the battle's over some other way
    return 0;
}

// the ending: its lines queued, the film's rating and score
static void B2StarEnding(u32 judged)
{
    int e = judged == 1 ? B2StarFindEvent(100, 0) : B2StarFindEvent(101, judged & 0xFF);
    s32 score;
    if (e < 0 && judged != 1)
        e = B2StarFindEvent(101, 0);
    sB2Star.decided = TRUE;
    sB2Star.qLen = sB2Star.qPos = 0;
    sB2Star.choiceEvent = -1;
    score = e >= 0 ? sB2StarEvents[e].score : (judged == 1 ? 10 : -30);
    sB2Star.film.rating = score >= 75 ? B2STAR_STRANGE : score > 0 ? B2STAR_GOOD : B2STAR_BAD;
    sB2Star.film.score = score + sB2Star.points;
    if (e >= 0)
        B2StarQueueEvent(e);
    sB2Star.choiceEvent = -1;
}

// ---- the battle's hooks (pokemon_world.h)

bool32 PW_StarBattleActive(void)
{
    return sB2Star.active && (gBattleTypeFlags & BATTLE_TYPE_TRAINER);
}

// before a scene (the first turn, then each turn's end): the scene's lines and event; TRUE: talk to show
// (BattleScript_PwStarTalkRet)
bool32 PW_StarBattlePreTurn(void)
{
    const struct B2StarMovie *mv;
    u32 k;
    int e;
    if (!PW_StarBattleActive() || sB2Star.decided)
        return FALSE;
    mv = B2StarMovie();
    k = sB2Star.turns;
    sB2Star.qLen = sB2Star.qPos = 0;
    sB2Star.choiceEvent = -1;
    sB2Star.koTurn = 0;
    if (k < 20)
    {
        B2StarQueue(mv->turnB[k]);
        B2StarQueue(mv->turnA[k]);
    }
    e = B2StarFindEvent(k, sB2Star.koTotal ? 4 : 0);
    if (e >= 0)
        B2StarQueueEvent(e);
    sB2Star.foeHp = gBattleMons[B2StarFoe()].hp;
    return sB2Star.qLen || sB2Star.choiceEvent >= 0;
}

// in EndTurnEvents (before its outcome check): the scene's over; TRUE when the movie ends here (the battle
// ends as won; PW_StarBattleOver plays the ending)
bool32 PW_StarBattleCheckEnd(void)
{
    const struct B2StarMovie *mv;
    u32 judged, i, move;
    if (!PW_StarBattleActive() || sB2Star.decided)
        return FALSE;
    mv = B2StarMovie();
    sB2Star.turns++;
    if (sB2Star.turns == 1)
        sB2Star.noDamage = !sB2Star.koTotal && gBattleMons[B2StarFoe()].hp >= sB2Star.foeHp;
    // the player's "any time" lines (a move: condition 1)
    move = gChosenMoveByBattler[B2StarPlayer()];
    for (i = 0; i < mv->eventCount && i < 128; i++)
    {
        const struct B2StarEvent *ev = &sB2StarEvents[mv->firstEvent + i];
        if (ev->type == -1 && ev->cond == 1 && ev->arg && ev->arg == move && !B2StarBit(sB2Star.anyFired, i))
        {
            B2StarSetBit(sB2Star.anyFired, i);
            sB2Star.film.bonus = TRUE;
        }
    }
    judged = B2StarJudge(TRUE, FALSE);
    if (!judged)
        return FALSE;
    B2StarEnding(judged);
    return TRUE;
}

// HandleEndTurn_BattleWon / Lost: TRUE: play the ending (BattleScript_PwStarWrap) instead of the usual
static void B2StarTakeReel(void)
{
    struct B2StarReel *r = &sB2StarTake;
    const struct B2StarMovie *mv = B2StarMovie();
    const struct Pokemon *pl = RecordedBattle_GetSavedParty(B_TRAINER_PLAYER);
    const struct Pokemon *op = RecordedBattle_GetSavedParty(B_TRAINER_OPPONENT_A);
    u32 i, n = 0, size[2];
    memset(r, 0, sizeof(*r));
    if (!pl || !op)
        return;
    for (i = 0; i < 2; i++)
    {
        size[i] = RecordedBattle_GetRecord(i, r->rec[i], B2STAR_REEL_BYTES + 1);
        if (size[i] > B2STAR_REEL_BYTES)
            return;   // too long a film to keep (the theater shows its lines instead)
        r->size[i] = size[i];
        r->aiFlags[i] = RecordedBattle_GetAiFlags(i);
    }
    for (i = 0; i < PARTY_SIZE && i < mv->nPlayer && n < B2STAR_REEL_MONS; i++)
        if (GetMonData(&pl[i], MON_DATA_SPECIES))
            r->mons[n++] = pl[i].box, r->nPlayer++;
    for (i = 0; i < PARTY_SIZE && i < mv->nFoe && n < B2STAR_REEL_MONS; i++)
        if (GetMonData(&op[i], MON_DATA_SPECIES))
            r->mons[n++] = op[i].box, r->nFoe++;
    memcpy(r->seed, &gRecordedBattleRngSeed, sizeof(r->seed));
    r->battleFlags = RecordedBattle_GetBattleFlags();
    r->nChoices = sB2Star.nChoices;
    memcpy(r->choices, sB2Star.choices, sizeof(r->choices));
    r->magic = B2STAR_REEL_MAGIC;
}

bool32 PW_StarBattleOver(void)
{
    if (!PW_StarBattleActive())
        return FALSE;
    if (!sB2Star.playback)
        B2StarTakeReel();
    if (!sB2Star.decided)
    {
        u32 judged = B2StarJudge(FALSE, (gBattleOutcome & 0x7F) != B_OUTCOME_WON);
        B2StarEnding(judged ? judged : B2STAR_FAIL(0));
    }
    gBattleOutcome = B_OUTCOME_WON;
    return TRUE;
}

// SetValuesOnFaint: a knockout
void PW_StarBattleFaint(u32 battler)
{
    const struct B2StarMovie *mv;
    if (!PW_StarBattleActive() || IsOnPlayerSide(battler))
        return;
    mv = B2StarMovie();
    sB2Star.koTotal++;
    sB2Star.koTurn++;
    if (mv->target && gBattleMons[battler].species == mv->target)
    {
        sB2Star.targetKO = TRUE;
        sB2Star.targetRightMove = !mv->targetMove || gCurrentMove == mv->targetMove;
    }
    else
    {
        sB2Star.otherKO++;
    }
}

// OpponentHandleChooseMove: the slot the last line called for
void PW_StarBattleForceMove(u32 battler)
{
    struct ChooseMoveStruct *moveInfo = (struct ChooseMoveStruct *)(&gBattleResources->bufferA[battler][4]);
    u32 slot = sB2Star.slot;
    if (!PW_StarBattleActive() || slot >= MAX_MON_MOVES)
        return;
    if (moveInfo->moves[slot] == MOVE_NONE || moveInfo->currentPP[slot] == 0)
        return;
    gAiBattleData->chosenMoveIndex[battler] = slot;
    gAiBattleData->chosenTarget[battler] = B2StarPlayer();
}

static void B2StarSetMessage(u32 line)
{
    B2StarExpand(sB2Star.buf, line, sB2Star.male, sB2Star.film.species);
    gBattleStruct->trainerSlideMsg = sB2Star.buf;
    B2StarRecord(line);
}

// the choice's text (the line's words after its speaker's name)
static const u8 *B2StarChoiceText(u32 c)
{
    static EWRAM_DATA u8 sChoice[4][100] = {0};
    u8 *s = sChoice[c & 3], *p;
    B2StarExpand(s, sB2StarChoices[c].line, sB2Star.male, sB2Star.film.species);
    for (p = s; *p != EOS; p++)
        if (p[0] == CHAR_COLON && p[1] == CHAR_SPACE)
            return p + 2;
    return s;
}

static void B2StarDrawChoices(void)
{
    static const u8 sColors[3] = {15, 1, 6};
    static const u8 sCursor[] = _("▶");
    const struct B2StarEvent *ev = &sB2StarEvents[sB2Star.choiceEvent];
    u32 i;
    FillWindowPixelBuffer(B_WIN_MSG, PIXEL_FILL(0xF));
    for (i = 0; i < ev->choiceCount && i < 4; i++)
    {
        u32 x = (i % 2) * 104, y = (i / 2) * 16 + 1;
        const u8 *text = B2StarChoiceText(ev->choice + i);
        u32 font = GetStringWidth(FONT_NORMAL, text, 0) <= 92 ? FONT_NORMAL : FONT_NARROW;
        if (i == sB2Star.cursor)
            AddTextPrinterParameterized3(B_WIN_MSG, FONT_NORMAL, x, y, sColors, 0, sCursor);
        AddTextPrinterParameterized3(B_WIN_MSG, font, x + 9, y, sColors, 0, text);
    }
    PutWindowTilemap(B_WIN_MSG);
    CopyWindowToVram(B_WIN_MSG, COPYWIN_FULL);
}

// the talk's next step (BattleScript_PwStarTalkRet): a line to print; a choice to make (this command waits,
// run each frame, until it's made); or the end
void PW_StarBattleTalkStep(const u8 *next)
{
    if (sB2Star.qPos < sB2Star.qLen)
    {
        B2StarSetMessage(sB2Star.queue[sB2Star.qPos++]);
        gBattlescriptCurrInstr = next;
        return;
    }
    if (sB2Star.choiceEvent >= 0)
    {
        const struct B2StarEvent *ev = &sB2StarEvents[sB2Star.choiceEvent];
        u32 n = min(ev->choiceCount, 4);
        bool32 pick;
        if (sB2Star.choiceState == 0)
        {
            sB2Star.cursor = 0;
            sB2Star.choiceState = 1;
            sB2Star.timer = 0;
            B2StarDrawChoices();
            return;
        }
        if (sB2Star.playback)
        {
            // the film: the line chosen at the shoot, the cursor moving to it as the player did
            u32 want = sB2Star.nChoices < B2STAR_REEL_CHOICES ? sB2Star.choices[sB2Star.nChoices] : 0;
            want = want < n ? want : 0;
            sB2Star.timer++;
            if (sB2Star.timer == 40 && sB2Star.cursor != want)
                sB2Star.cursor = want, PlaySE(SE_SELECT), B2StarDrawChoices();
            pick = sB2Star.timer >= 70;
        }
        else
        {
            pick = JOY_NEW(A_BUTTON);
        }
        if (pick)
        {
            const struct B2StarChoice *c = &sB2StarChoices[ev->choice + sB2Star.cursor];
            if (sB2Star.nChoices < B2STAR_REEL_CHOICES)
                sB2Star.choices[sB2Star.nChoices] = sB2Star.cursor;
            sB2Star.nChoices++;
            PlaySE(SE_SELECT);
            sB2Star.choiceState = 0;
            sB2Star.choiceEvent = -1;
            sB2Star.lastChoice = sB2Star.cursor + 1;
            sB2Star.slot = c->slot;
            sB2Star.points += c->points;
            sB2Star.qLen = sB2Star.qPos = 0;
            B2StarQueue(c->line);
            B2StarQueue(c->reply);
            B2StarSetMessage(sB2Star.queue[sB2Star.qPos++]);
            gBattlescriptCurrInstr = next;
            return;
        }
        if (sB2Star.playback)
            return;
        if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT) && n > 1)
        {
            u32 to = sB2Star.cursor ^ 1;
            if (to < n)
                sB2Star.cursor = to, PlaySE(SE_SELECT), B2StarDrawChoices();
        }
        else if (JOY_NEW(DPAD_UP | DPAD_DOWN) && n > 2)
        {
            u32 to = sB2Star.cursor ^ 2;
            if (to < n)
                sB2Star.cursor = to, PlaySE(SE_SELECT), B2StarDrawChoices();
        }
        return;
    }
    gBattlescriptCurrInstr = BattleScript_PwStarTalkDone;
}

// ---- the party for the shoot

// party member p's ban (Black 2's: Transform, Torment, Metronome, Imposter); TRUE: usable
static bool32 B2StarMonOk(struct Pokemon *mon)
{
    u32 i;
    if (!GetMonData(mon, MON_DATA_SPECIES) || GetMonData(mon, MON_DATA_IS_EGG))
        return FALSE;
    if (GetMonAbility(mon) == ABILITY_IMPOSTER)
        return FALSE;
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u32 mv = GetMonData(mon, MON_DATA_MOVE1 + i);
        if (mv == MOVE_TRANSFORM || mv == MOVE_TORMENT || mv == MOVE_METRONOME)
            return FALSE;
    }
    return TRUE;
}

static void B2StarFillMons(struct TrainerMon *mons, u8 (*evs)[6], u32 first, u32 count)
{
    static const u8 sEvOrder[6] = {0, 1, 2, 4, 5, 3};   // ours (HP Atk Def SpA SpD Spe) from Black 2's
    u32 i, j;
    for (i = 0; i < count && i < PARTY_SIZE; i++)
    {
        const struct B2StarMon *src = &sB2StarMons[first + i];
        struct TrainerMon *m = &mons[i];
        memset(m, 0, sizeof(*m));
        m->species = src->species;
        m->heldItem = src->item;
        m->lvl = src->level ? src->level : 5;
        m->nature = src->nature % NUM_NATURES;
        switch (gSpeciesInfo[src->species].genderRatio)
        {
        case MON_GENDERLESS: case MON_MALE: case MON_FEMALE:
            m->gender = TRAINER_MON_RANDOM_GENDER;   // its only one
            break;
        default:
            m->gender = src->gender == 1 ? TRAINER_MON_FEMALE : TRAINER_MON_MALE;
            break;
        }
        m->ability = gSpeciesInfo[src->species].abilities[src->ability < NUM_ABILITY_SLOTS ? src->ability : 0];
        if (m->ability == ABILITY_NONE)
            m->ability = gSpeciesInfo[src->species].abilities[0];
        m->iv = TRAINER_PARTY_IVS(src->iv[0], src->iv[1], src->iv[2], src->iv[3], src->iv[4], src->iv[5]);
        for (j = 0; j < 6; j++)
            evs[i][j] = src->ev[sEvOrder[j]];
        m->ev = evs[i];
        m->ball = POKEBALL_COUNT;
        m->friendship = 255;
        for (j = 0; j < MAX_MON_MOVES; j++)
            m->moves[j] = src->moves[j];
    }
}

static EWRAM_DATA struct TrainerMon sB2StarFoeMons[PARTY_SIZE] = {0};
static EWRAM_DATA u8 sB2StarFoeEvs[PARTY_SIZE][6] = {0};

static void B2StarBuildFoe(void)
{
    const struct B2StarMovie *mv = B2StarMovie();
    struct Trainer *foe = &sBwSubwayFoe[0];
    u32 n = min(mv->nFoe, PARTY_SIZE);
    memset(foe, 0, sizeof(*foe));
    B2StarFillMons(sB2StarFoeMons, sB2StarFoeEvs, mv->firstMon + mv->nPlayer, n);
    foe->party = sB2StarFoeMons;
    foe->partySize = n ? n : 1;
    foe->trainerClass = TRAINER_CLASS_PKMN_TRAINER_1;
    foe->trainerPic = mv->foePic[sB2Star.male];
    foe->battleType = TRAINER_BATTLE_TYPE_SINGLES;
    foe->aiFlags = 0;
    foe->encounterMusic = TRAINER_ENCOUNTER_MUSIC_MALE;
    StringCopyN(foe->trainerName, mv->actor[sB2Star.male], TRAINER_NAME_LENGTH);
    foe->trainerName[TRAINER_NAME_LENGTH] = EOS;
}

// the shoot's party: the rentals (the movie's cast) or the chosen members (gSelectedOrderFromParty)
static void B2StarBuildParty(void)
{
    const struct B2StarMovie *mv = B2StarMovie();
    SavePlayerParty();
    if (!sB2Star.own)
    {
        struct Trainer t;
        static EWRAM_DATA struct TrainerMon sMons[PARTY_SIZE] = {0};
        static EWRAM_DATA u8 sEvs[PARTY_SIZE][6] = {0};
        u32 n = min(max(mv->nPlayer, 1), PARTY_SIZE);
        memset(&t, 0, sizeof(t));
        B2StarFillMons(sMons, sEvs, mv->firstMon, n);
        t.party = sMons;
        t.partySize = n;
        t.battleType = TRAINER_BATTLE_TYPE_SINGLES;
        CreateNPCTrainerPartyFromTrainer(gPlayerParty, &t);
    }
    else
    {
        struct Pokemon *copy = Alloc(sizeof(struct Pokemon) * PARTY_SIZE);
        u32 i, n = 0;
        if (copy)
        {
            for (i = 0; i < MAX_FRONTIER_PARTY_SIZE; i++)
            {
                u32 s = gSelectedOrderFromParty[i];
                if (s && s <= PARTY_SIZE && B2StarMonOk(&gPlayerParty[s - 1]))
                    copy[n++] = gPlayerParty[s - 1];
            }
            if (n)
            {
                ZeroPlayerPartyMons();
                for (i = 0; i < n; i++)
                    gPlayerParty[i] = copy[i];
            }
            Free(copy);
        }
    }
    CalculatePlayerPartyCount();
    HealPlayerParty();
}

// ---- the desk's and the theater's natives (data/scripts/unova_time_skip.inc)

// a dynamic list's entry (the list frees its names: a copy)
static void B2StarPush(const u8 *name, u32 id)
{
    struct ListMenuItem item;
    u8 *copy = Alloc(StringLength(name) + 1);
    if (!copy)
        return;
    StringCopy(copy, name);
    item.name = copy;
    item.id = id;
    MultichoiceDynamic_PushElement(item);
}

#ifdef PLATFORM_WEB
static EWRAM_DATA u8 sB2StarDebugOnly = 0;   // testing: the list holds only this movie + 1
#endif

// the unlocked movies as the dynamic list (id: the movie); VAR_RESULT how many
void B2Star_PushMovies(struct ScriptContext *ctx)
{
    u32 m, n = 0;
#ifdef PLATFORM_WEB
    if (sB2StarDebugOnly)
    {
        B2StarPush(sB2StarMovies[sB2StarDebugOnly - 1].title, sB2StarDebugOnly - 1);
        gSpecialVar_Result = 1;
        return;
    }
#endif
    for (m = 0; m < B2STAR_MOVIES; m++)
    {
        if (sB2StarMovies[m].unlock == B2STAR_UNLOCK_NEVER || !B2StarUnlocked(m))
            continue;
        B2StarPush(sB2StarMovies[m].title, m);
        n++;
    }
    gSpecialVar_Result = n;
}

// VAR_0x8004 movie, VAR_0x8005: 0 its title (gStringVar1), its plot (gStringVar4); 1 its mission in
// gStringVar4. VAR_RESULT: the player's own Pokémon may be used (a good ending with the rentals before)
void B2Star_MovieText(struct ScriptContext *ctx)
{
    u32 m = gSpecialVar_0x8004 < B2STAR_MOVIES ? gSpecialVar_0x8004 : 0;
    const struct B2StarMovie *mv = &sB2StarMovies[m];
    StringCopy(gStringVar1, mv->title);
    StringExpandPlaceholders(gStringVar4, gSpecialVar_0x8005 ? mv->mission : mv->plot);
    gSpecialVar_Result = B2StarBit(B2STAR.ownOk, m);
}

// VAR_0x8004 movie: own Pokémon's choice (Emerald's frontier choice, the movie's count); the script waits
void B2Star_ChooseOwn(struct ScriptContext *ctx)
{
    u32 m = gSpecialVar_0x8004 < B2STAR_MOVIES ? gSpecialVar_0x8004 : 0;
    VarSet(VAR_FRONTIER_FACILITY, FRONTIER_FACILITY_TOWER);
    gSpecialVar_0x8004 = FRONTIER_LVL_OPEN;
    gSpecialVar_0x8005 = max(1, min(sB2StarMovies[m].nPlayer, MAX_FRONTIER_PARTY_SIZE));
    sB2Star.movie = m;
#ifdef PLATFORM_WEB
    if (sB2PwtAutoPick)
    {
        u32 i;
        memset(gSelectedOrderFromParty, 0, sizeof(gSelectedOrderFromParty));
        for (i = 0; i < gSpecialVar_0x8005; i++)
            gSelectedOrderFromParty[i] = i + 1;
        CreateTask(Task_B2PwtAutoResume, 80);
        return;
    }
#endif
    ChoosePartyForBattleFrontier();
}

// after the choice: VAR_RESULT 0 left, 1 chosen, 2 a chosen member can't perform (Black 2's ban)
void B2Star_CheckOwn(struct ScriptContext *ctx)
{
    u32 i;
    gSpecialVar_Result = gSelectedOrderFromParty[0] != 0;
    for (i = 0; i < MAX_FRONTIER_PARTY_SIZE && gSpecialVar_Result; i++)
    {
        u32 s = gSelectedOrderFromParty[i];
        if (s && s <= PARTY_SIZE && !B2StarMonOk(&gPlayerParty[s - 1]))
            gSpecialVar_Result = 2;
    }
}

// VAR_0x8004 movie, VAR_0x8005 1 with the player's own Pokémon: the shoot (a battle; the script goes on
// after it). gStringVar4 first holds the director's "Action!" (the script shows it before calling this
// with VAR_0x8006 1)
void B2Star_Film(struct ScriptContext *ctx)
{
    const struct B2StarMovie *mv;
    if (!gSpecialVar_0x8006)
    {
        u32 m = gSpecialVar_0x8004 < B2STAR_MOVIES ? gSpecialVar_0x8004 : 0;
        static const u8 *const sAction[] = {gB2StarDesk_30, gB2StarDesk_31, gB2StarDesk_32, gB2StarDesk_33, gB2StarDesk_34};
        StringExpandPlaceholders(gStringVar4, sAction[sB2StarMovies[m].series % ARRAY_COUNT(sAction)]);
        return;
    }
    memset(&sB2Star, 0, sizeof(sB2Star));
    sB2Star.movie = gSpecialVar_0x8004 < B2STAR_MOVIES ? gSpecialVar_0x8004 : 0;
    sB2Star.own = gSpecialVar_0x8005 != 0;
    sB2Star.male = gSaveBlock2Ptr->playerGender == MALE;
    sB2Star.slot = 0xFF;
    sB2Star.choiceEvent = -1;
    mv = B2StarMovie();
    B2StarBuildFoe();
    B2StarBuildParty();
    sB2Star.film.movie = sB2Star.movie + 1;
    sB2Star.film.male = sB2Star.male;
    sB2Star.film.own = sB2Star.own;
    sB2Star.film.species = GetMonData(&gPlayerParty[0], MON_DATA_SPECIES);
    sB2Star.active = TRUE;
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_BW_SUBWAY_A;
    TRAINER_BATTLE_PARAM.defeatTextA = gText_EmptyString2;
    TRAINER_BATTLE_PARAM.continueScript = TRUE;
    gNoOfApproachingTrainers = 1;
    FlagSet(B_FLAG_NO_WHITEOUT);
    gPwSubwayBattle = TRUE;
    (void)mv;
    BattleSetup_StartTrainerBattle();
}

// after the shoot: the real party back; gStringVar4 the director's wrap; VAR_RESULT the rating (0 bad,
// 1 good, 2 strange); the film waits at the desk (release it or not)
void B2Star_AfterFilm(struct ScriptContext *ctx)
{
    static const u8 *const sWrap[] = {gB2StarDesk_36, gB2StarDesk_37, gB2StarDesk_38, gB2StarDesk_39, gB2StarDesk_40};
    const struct B2StarMovie *mv = B2StarMovie();
    u32 m = sB2Star.movie;
    s32 gross;
    if (sB2Star.active)
    {
        sB2Star.active = FALSE;
        gPwSubwayBattle = FALSE;
        FlagClear(B_FLAG_NO_WHITEOUT);
        LoadPlayerParty();
        if (!sB2Star.decided)
            B2StarEnding(B2STAR_FAIL(0));
        gross = 50 + sB2Star.film.score * 5 + B2StarLevel() * 20;
        sB2Star.film.gross = gross < 1 ? 1 : gross > 9999 ? 9999 : gross;
        B2STAR.pending = sB2Star.film;
        gB2StarReels[B2STAR_REELS - 1] = sB2StarTake;
        B2StarSetBit(B2STAR.filmed, m);
        if (sB2Star.film.rating == B2STAR_GOOD)
        {
            B2StarSetBit(B2STAR.good, m);
            if (!sB2Star.own)
                B2StarSetBit(B2STAR.ownOk, m);
        }
        if (B2STAR.bestGross < sB2Star.film.gross)
            B2STAR.bestGross = sB2Star.film.gross;
        if (BwVarGet(B2STAR_STORY_VAR) == 0)
            BwVarSet(B2STAR_STORY_VAR, 1);   // zone 568's scene: the boss sends the player to the theater
    }
    StringExpandPlaceholders(gStringVar4, sWrap[mv->series % ARRAY_COUNT(sWrap)]);
    gSpecialVar_Result = B2STAR.pending.rating;
}

// VAR_RESULT: the screens in use; with VAR_0x8004 1 they're pushed as the dynamic list (id: the screen;
// name: the film's title)
void B2Star_PushScreens(struct ScriptContext *ctx)
{
    u32 i, n = 0;
    for (i = 0; i < ARRAY_COUNT(B2STAR.screens); i++)
    {
        u32 m = B2STAR.screens[i].movie;
        if (!m || m > B2STAR_MOVIES)
            continue;
        n++;
        if (gSpecialVar_0x8004)
            B2StarPush(sB2StarMovies[m - 1].title, i);
    }
    gSpecialVar_Result = n;
}

// VAR_0x8004: the screen to release the waiting film on (0xFF the first free one), or 0xFE to drop it
void B2Star_Release(struct ScriptContext *ctx)
{
    u32 i, s = gSpecialVar_0x8004;
    if (s == 0xFE || !B2STAR.pending.movie)
    {
        memset(&B2STAR.pending, 0, sizeof(B2STAR.pending));
        memset(&gB2StarReels[B2STAR_REELS - 1], 0, sizeof(gB2StarReels[0]));
        return;
    }
    if (s >= ARRAY_COUNT(B2STAR.screens))
    {
        for (i = 0; i < ARRAY_COUNT(B2STAR.screens) && B2STAR.screens[i].movie; i++)
            ;
        s = i < ARRAY_COUNT(B2STAR.screens) ? i : 0;
    }
    B2STAR.screens[s] = B2STAR.pending;
    B2STAR.screens[s].reviewed = FALSE;
    memset(&B2STAR.pending, 0, sizeof(B2STAR.pending));
    gB2StarReels[s] = gB2StarReels[B2STAR_REELS - 1];
    memset(&gB2StarReels[B2STAR_REELS - 1], 0, sizeof(gB2StarReels[0]));
}

// VAR_RESULT: a film waits for release
void B2Star_Pending(struct ScriptContext *ctx)
{
    gSpecialVar_Result = B2STAR.pending.movie != 0;
}

// ---- the theater: the film played back (src/recorded_battle.c's VS Replay), the co-star as in the
// finished film

static EWRAM_DATA u8 sB2StarShowing = 0;

// the film's cast, put in once the battle's begun (the real parties are kept aside first)
static void B2StarFilmParties(void)
{
    const struct B2StarReel *r = &gB2StarReels[sB2StarShowing % B2STAR_REELS];
    u32 i;
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    for (i = 0; i < r->nPlayer && i < PARTY_SIZE; i++)
        BoxMonToMon(&r->mons[i], &gPlayerParty[i]);
    for (i = 0; i < r->nFoe && i < PARTY_SIZE && r->nPlayer + i < B2STAR_REEL_MONS; i++)
        BoxMonToMon(&r->mons[r->nPlayer + i], &gEnemyParty[i]);
    CalculatePlayerPartyCount();
    CalculateEnemyPartyCount();
}

// VAR_0x8004 screen (the screen fades out first): VAR_RESULT TRUE: the film's playing (waitstate, then
// B2Star_FilmDone); FALSE it has no recording (older films: the theater tells its lines)
void B2Star_PlayFilm(struct ScriptContext *ctx)
{
    u32 s = gSpecialVar_0x8004 % ARRAY_COUNT(B2STAR.screens);
    const struct B2StarFilm *f = &B2STAR.screens[s];
    const struct B2StarReel *r = &gB2StarReels[s];
    rng_value_t seed;
    gSpecialVar_Result = FALSE;
    if (!f->movie || f->movie > B2STAR_MOVIES || r->magic != B2STAR_REEL_MAGIC || !r->nPlayer || !r->nFoe)
        return;
    memset(&sB2Star, 0, sizeof(sB2Star));
    sB2Star.movie = f->movie - 1;
    sB2Star.own = f->own;
    sB2Star.male = f->male;
    sB2Star.slot = 0xFF;
    sB2Star.choiceEvent = -1;
    sB2Star.playback = TRUE;
    memcpy(sB2Star.choices, r->choices, sizeof(sB2Star.choices));
    sB2Star.film.species = f->species;
    B2StarBuildFoe();
    sBwSubwayFoe[0].trainerPic = B2StarMovie()->rolePic[sB2Star.male];   // in costume, as in the finished film
    sB2Star.active = TRUE;
    InitTrainerBattleParameter();
    TRAINER_BATTLE_PARAM.opponentA = TRAINER_BW_SUBWAY_A;
    TRAINER_BATTLE_PARAM.defeatTextA = gText_EmptyString2;
    FlagSet(B_FLAG_NO_WHITEOUT);
    gPwSubwayBattle = TRUE;
    RecordedBattle_ClearRecords();
    RecordedBattle_SetRecord(0, r->rec[0], r->size[0], r->aiFlags[0]);
    RecordedBattle_SetRecord(1, r->rec[1], r->size[1], r->aiFlags[1]);
    memcpy(&seed, r->seed, sizeof(seed));
    sB2StarShowing = s;
    PlayMapChosenOrBattleBGM(0);
    PlayPokestarFilm(seed, r->battleFlags, B2StarFilmParties, CB2_ReturnToFieldContinueScriptPlayMapMusic);
    gSpecialVar_Result = TRUE;
}

// after the showing
void B2Star_FilmDone(struct ScriptContext *ctx)
{
    sB2Star.active = FALSE;
    sB2Star.playback = FALSE;
    gPwSubwayBattle = FALSE;
    FlagClear(B_FLAG_NO_WHITEOUT);
}

// VAR_0x8004 screen, VAR_0x8005 line: gStringVar4 the film's line (gStringVar1 its title, gStringVar2 its
// box office); VAR_RESULT FALSE past its last. VAR_0x8006: its picture's species (the role), for showmonpic
void B2Star_ReplayLine(struct ScriptContext *ctx)
{
    const struct B2StarFilm *f = &B2STAR.screens[gSpecialVar_0x8004 % ARRAY_COUNT(B2STAR.screens)];
    u32 k = gSpecialVar_0x8005;
    const struct B2StarMovie *mv = f->movie ? &sB2StarMovies[f->movie - 1] : NULL;
    gSpecialVar_Result = FALSE;
    gSpecialVar_0x8006 = mv && mv->roleSpecies ? mv->roleSpecies : SPECIES_NONE;
    if (!mv)
        return;
    if (k < f->count)
    {
        B2StarExpand(gStringVar4, f->lines[k], f->male, f->species);
        gSpecialVar_Result = TRUE;
    }
    StringCopy(gStringVar1, mv->title);
    ConvertIntToDecimalStringN(gStringVar2, f->gross, STR_CONV_MODE_LEFT_ALIGN, 4);
}

// VAR_0x8004 screen: the first viewing's review. VAR_RESULT 0 seen before; else 1 + the rating (gStringVar4
// Stu Deeoh's verdict); star points added; VAR_0x8005 1 when the star level rose
void B2Star_Review(struct ScriptContext *ctx)
{
    static const u8 *const sVerdict[] = {gB2StarTheater_11, gB2StarTheater_13, gB2StarTheater_12};
    static const u8 sPoints[] = {1, 3, 15};
    struct B2StarFilm *f = &B2STAR.screens[gSpecialVar_0x8004 % ARRAY_COUNT(B2STAR.screens)];
    u32 before = B2StarLevel();
    gSpecialVar_Result = 0;
    gSpecialVar_0x8005 = 0;
    if (!f->movie || f->reviewed)
        return;
    f->reviewed = TRUE;
    B2STAR.points = min(B2STAR.points + sPoints[f->rating % 3], 9999);
    StringExpandPlaceholders(gStringVar4, sVerdict[f->rating % 3]);
    gSpecialVar_Result = 1 + f->rating % 3;
    gSpecialVar_0x8005 = B2StarLevel() > before;
    if (BwVarGet(B2STAR_STORY_VAR) < 3)
        BwVarSet(B2STAR_STORY_VAR, 3);
}

// VAR_RESULT: the boss sent the player to see the debut and it hasn't been seen
void B2Star_DebutDue(struct ScriptContext *ctx)
{
    u32 i;
    gSpecialVar_Result = FALSE;
    if (BwVarGet(B2STAR_STORY_VAR) != 2)
        return;
    for (i = 0; i < ARRAY_COUNT(B2STAR.screens); i++)
        if (B2STAR.screens[i].movie && !B2STAR.screens[i].reviewed)
            gSpecialVar_Result = TRUE;
}

#ifdef PLATFORM_WEB
// testing (tools/web): Web_DebugStar(v): 1 every movie unlocked (Hall of Fame, star level 4, all good
// endings bar Strikes Back Harder, a 500-billion film); 2 + n: n star points; 3000 + m: the desk lists only
// movie m; 4000 + m: screen 1 shows a short good film of movie m, not yet reviewed
void BwScript_DebugStar(int v)
{
    u32 i;
    if (v == 1)
    {
        FlagSet(BwFlagId(B2STAR_HOF_FLAG));
        B2STAR.points = 95;
        B2STAR.bestGross = 500;
        for (i = 0; i < B2STAR_MOVIES - 2; i++)
        {
            B2StarSetBit(B2STAR.good, i);
            B2StarSetBit(B2STAR.ownOk, i);
            B2StarSetBit(B2STAR.filmed, i);
        }
    }
    else if (v >= 4000)
    {
        struct B2StarFilm *f = &B2STAR.screens[0];
        const struct B2StarMovie *mv = &sB2StarMovies[(v - 4000) % B2STAR_MOVIES];
        const struct B2StarEvent *ev = &sB2StarEvents[mv->firstEvent];
        memset(f, 0, sizeof(*f));
        f->movie = (v - 4000) % B2STAR_MOVIES + 1;
        f->rating = B2STAR_GOOD;
        f->male = gSaveBlock2Ptr->playerGender == MALE;
        f->species = SPECIES_RIOLU;
        f->gross = 123;
        for (i = 0; i < ev->seqCount && i < 3; i++)
            f->lines[f->count++] = sB2StarSeq[ev->seq + i];
    }
    else if (v >= 3000)
    {
        sB2StarDebugOnly = (v - 3000) % B2STAR_MOVIES + 1;
    }
    else if (v >= 2)
    {
        B2STAR.points = v - 2;
    }
}
#endif
#endif // BW_CMDS_HELPERS
