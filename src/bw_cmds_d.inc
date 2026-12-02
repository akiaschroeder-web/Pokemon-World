// Black's script commands, part d (see bw_cmds_parts.inc).

#ifdef BW_CMDS_ENUM
    BW_WAIT_SURVEY_CARD,    // 0x21D: the statistician's card, until it has printed and A, B or the D-pad
#endif

#ifdef BW_CMDS_HELPERS
#include "mail.h"

// --- Passerby Analytics (Castelia, zone 42; the player's answers also from Nuvema 391 and global 9600).
// Black keeps the statistician's state in save block 52 (+68 rank, +70 request, +71 its 3 values, +74 its
// 3 counters, +80 the start time) and the answers in block 63 (+210 the player's own, bit-packed; +60 /
// +220 / +340 the passers-by's counts). Ours is in gPokemonStoragePtr->unova.survey*. The counts and
// counters only grow from passers-by over the wireless (the C-Gear), which this game has none of: they
// stay 0, as in Black with nobody passing by.

// 0x021723bc: per request: kind (0 a head count, 1 timed), questions, the 3 questions, people, hours
static const u8 sBwSurveyRequests[][7] =
{
    {0x01, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00},
    {0x01, 0x01, 0x00, 0xff, 0xff, 0x01, 0x02},
    {0x01, 0x01, 0x08, 0xff, 0xff, 0x01, 0x02},
    {0x01, 0x01, 0x1d, 0xff, 0xff, 0x01, 0x04},
    {0x01, 0x01, 0x01, 0xff, 0xff, 0x01, 0x04},
    {0x01, 0x01, 0x1a, 0xff, 0xff, 0x01, 0x04},
    {0x01, 0x01, 0x19, 0xff, 0xff, 0x01, 0x04},
    {0x01, 0x01, 0x02, 0xff, 0xff, 0x01, 0x08},
    {0x01, 0x01, 0x07, 0xff, 0xff, 0x01, 0x08},
    {0x01, 0x01, 0x1c, 0xff, 0xff, 0x01, 0x08},
    {0x01, 0x01, 0x03, 0xff, 0xff, 0x01, 0x08},
    {0x01, 0x01, 0x05, 0x0b, 0xff, 0x01, 0x0c},
    {0x01, 0x03, 0x04, 0x06, 0x0e, 0x01, 0x0c},
    {0x01, 0x02, 0x0c, 0x0d, 0xff, 0x01, 0x0c},
    {0x01, 0x02, 0x18, 0x14, 0xff, 0x01, 0x0c},
    {0x01, 0x01, 0x14, 0xff, 0xff, 0x01, 0x10},
    {0x01, 0x02, 0x15, 0x16, 0xff, 0x01, 0x10},
    {0x01, 0x01, 0x0a, 0xff, 0xff, 0x01, 0x10},
    {0x01, 0x02, 0x10, 0x11, 0xff, 0x01, 0x10},
    {0x01, 0x01, 0x17, 0xff, 0xff, 0x01, 0x14},
    {0x01, 0x02, 0x13, 0x09, 0xff, 0x01, 0x14},
    {0x01, 0x01, 0x12, 0xff, 0xff, 0x01, 0x14},
    {0x01, 0x01, 0x1b, 0xff, 0xff, 0x01, 0x18},
    {0x01, 0x01, 0x0f, 0xff, 0xff, 0x01, 0x18},
    {0x00, 0x01, 0x00, 0xff, 0xff, 0x05, 0x00},
    {0x00, 0x01, 0x08, 0xff, 0xff, 0x05, 0x00},
    {0x00, 0x01, 0x1d, 0xff, 0xff, 0x0a, 0x00},
    {0x00, 0x01, 0x01, 0xff, 0xff, 0x0a, 0x00},
    {0x00, 0x01, 0x1a, 0xff, 0xff, 0x0a, 0x00},
    {0x00, 0x01, 0x19, 0xff, 0xff, 0x0a, 0x00},
    {0x00, 0x01, 0x02, 0xff, 0xff, 0x14, 0x00},
    {0x00, 0x01, 0x07, 0xff, 0xff, 0x14, 0x00},
    {0x00, 0x01, 0x1c, 0xff, 0xff, 0x14, 0x00},
    {0x00, 0x01, 0x03, 0xff, 0xff, 0x14, 0x00},
    {0x00, 0x02, 0x05, 0x0b, 0xff, 0x1e, 0x00},
    {0x00, 0x03, 0x04, 0x06, 0x0e, 0x1e, 0x00},
    {0x00, 0x02, 0x0c, 0x0d, 0xff, 0x1e, 0x00},
    {0x00, 0x02, 0x18, 0x14, 0xff, 0x1e, 0x00},
    {0x00, 0x01, 0x14, 0xff, 0xff, 0x28, 0x00},
    {0x00, 0x02, 0x15, 0x16, 0xff, 0x28, 0x00},
    {0x00, 0x01, 0x0a, 0xff, 0xff, 0x28, 0x00},
    {0x00, 0x02, 0x10, 0x11, 0xff, 0x28, 0x00},
    {0x00, 0x01, 0x17, 0xff, 0xff, 0x32, 0x00},
    {0x00, 0x02, 0x13, 0x09, 0xff, 0x32, 0x00},
    {0x00, 0x01, 0x12, 0xff, 0xff, 0x32, 0x00},
    {0x00, 0x01, 0x1b, 0xff, 0xff, 0x64, 0x00},
    {0x00, 0x01, 0x0f, 0xff, 0xff, 0x64, 0x00},
};

// 0x0217219c: each question's answers; 0x021721bc (17 a question): the answers' ids
#define BW_SURVEY_QUESTIONS 30
static const u8 sBwSurveyAnswerCount[BW_SURVEY_QUESTIONS] =
    {2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 6, 6, 6, 8, 8, 11, 17, 11};
static const u8 sBwSurveyFirstAnswer[BW_SURVEY_QUESTIONS] =
    {1, 3, 5, 7, 9, 11, 13, 15, 18, 21, 24, 27, 30, 34, 38, 42, 46, 50, 54, 58, 63, 68, 73, 79, 85, 91, 99, 107, 118, 135};
// 0x02171f5c (4 bytes a question): +1 the answer's bits, +3 where they start in block 63 +210
static const u8 sBwSurveyBits[BW_SURVEY_QUESTIONS][2] =
{
    {2, 0}, {2, 2}, {2, 4}, {2, 6}, {2, 8}, {2, 10}, {2, 12}, {2, 14}, {2, 16}, {2, 18}, {2, 20}, {2, 22},
    {3, 24}, {3, 27}, {3, 30}, {3, 33}, {3, 36}, {3, 39}, {3, 42}, {3, 45}, {3, 48}, {3, 51}, {3, 54},
    {3, 57}, {3, 60}, {4, 63}, {4, 67}, {4, 71}, {5, 75}, {0, 80},
};

static u32 BwRtcSeconds(void)   // 0x0203f524 (Black's RTC in seconds; ours from the game clock)
{
    RtcCalcLocalTime();
    return (u32)gLocalTime.days * 86400 + gLocalTime.hours * 3600 + gLocalTime.minutes * 60 + gLocalTime.seconds;
}

static const u8 *BwSurveyRequest(u8 r)
{
    return sBwSurveyRequests[r < ARRAY_COUNT(sBwSurveyRequests) ? r : 0];
}

// 0x0216bb18: hours since the request was taken; 24 once a day has gone by; 0 with no request
static u16 BwSurveyHours(void)
{
    struct UnovaPlayerExtra *u = &gPokemonStoragePtr->unova;
    u32 s;
    if (u->surveyRequest == 0)
        return 0;
    s = BwRtcSeconds() - u->surveyStart;
    return s >= 86400 ? 24 : s / 3600;
}

// 0x0216b994: every question of the request has `people` answers (the passers-by's counts, 0 here)
static bool32 BwSurveyHeadCountDone(const u8 *req)
{
    return req[1] == 0 || req[5] == 0;
}

// --- 0x253 / 0x254: the BGM's volume (Black 0x02028794: 0..127, now or over `frames` steps)
static void Task_BwBgmVolume(u8 taskId)
{
    s16 *d = gTasks[taskId].data;   // 0 from, 1 to, 2 steps, 3 done
    s32 v;
    d[3]++;
    v = d[0] + (d[1] - d[0]) * d[3] / (d[2] ? d[2] : 1);
    m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, v * 256 / 127);
    if (d[3] >= d[2])
        DestroyTask(taskId);
}

static EWRAM_DATA u8 sBwBgmVolume = 127;

// Black 0x020287cc: from the volume as it is now (0x0202880c: from + (to - from) * step / steps) to `to`;
// a step per sound-system update (taken here as one frame: unverified)
static void BwBgmVolume(u8 to, u16 frames)
{
    u8 t = FindTaskIdByFunc(Task_BwBgmVolume);
    if (t != TASK_NONE)
    {
        s16 *d = gTasks[t].data;
        sBwBgmVolume = d[0] + (d[1] - d[0]) * d[3] / (d[2] ? d[2] : 1);
        DestroyTask(t);
    }
    if (frames == 0)
    {
        m4aMPlayVolumeControl(&gMPlayInfo_BGM, TRACKS_ALL, to * 256 / 127);
    }
    else
    {
        t = CreateTask(Task_BwBgmVolume, 80);
        gTasks[t].data[0] = sBwBgmVolume;
        gTasks[t].data[1] = to;
        gTasks[t].data[2] = frames;
        gTasks[t].data[3] = 0;
    }
    sBwBgmVolume = to;
}

// --- 0x245: the Legendary dragon (Black's own: Reshiram, 0x283) the player caught (their OT id), not an egg
static u32 BwPlayerOtId(void)
{
    const u8 *id = gSaveBlock2Ptr->playerTrainerId;
    return id[0] | (id[1] << 8) | (id[2] << 16) | ((u32)id[3] << 24);
}

static bool32 BwIsOwnReshiram(struct BoxPokemon *b)
{
    return GetBoxMonData(b, MON_DATA_SANITY_HAS_SPECIES)
        && GetBoxMonData(b, MON_DATA_OT_ID) == BwPlayerOtId()
        && GetBoxMonData(b, MON_DATA_SPECIES) == SPECIES_RESHIRAM
        && !GetBoxMonData(b, MON_DATA_IS_EGG);
}

static s32 BwPartyReshiram(void)   // 0x021b6934: its party slot, -1 if none
{
    s32 i;
    for (i = 0; i < gPlayerPartyCount; i++)
        if (BwIsOwnReshiram(&gPlayerParty[i].box))
            return i;
    return -1;
}

// --- the zone gimmicks' models (src/bw_cmds_b.inc's BwG3d): overlay 64 (N's Castle), 59 (zones 47, 53 and
// the Moor of Icirrus: the Poke Ball thrown, opening, coming back) and 65 (Nuvema's birds)

// a thrown or returning ball: object `obj` from `from` to `to` in `ticks`, on an arc `height` high at
// its peak (x2: the event adds height * k / ticks, k up to half way), its animations off (overlay 64
// 0x021f3970, overlay 59 0x021f39b8)
static void BwG3dThrow(u8 obj, const s32 *from, const s32 *to, s32 height, u16 ticks, bool32 hideAtEnd)
{
    u32 j;
    BwG3dSetPos(obj, from);
    BwG3dShow(obj, TRUE);
    for (j = 0; j < 3; j++)
    {
        BwG3dStop(obj, j, TRUE);
        BwG3dValid(obj, j, FALSE);
        BwG3dSetFrame(obj, j, 0);
    }
    BwG3dWaitFor(BW_G3D_MOVE, obj, 0, 0);
    memcpy(sBwG3dWait.from, from, sizeof(sBwG3dWait.from));
    memcpy(sBwG3dWait.to, to, sizeof(sBwG3dWait.to));
    sBwG3dWait.height = height;
    sBwG3dWait.ticks = ticks;
    sBwG3dWait.hideAtEnd = hideAtEnd;
}

// a ball opening (or the smoke): object `obj` at `pos`, shown, its first `n` animations bound and
// running from frame 0 (overlay 64 0x021f3a44, overlay 59 0x021f3aa0 / 0x021f3cfc)
static void BwG3dOpen(u8 obj, const s32 *pos, u32 n)
{
    u32 j;
    BwG3dSetPos(obj, pos);
    BwG3dShow(obj, TRUE);
    for (j = 0; j < n; j++)
        BwG3dPlay(obj, j, FALSE, 0);
}

// the events bw_cmds_b.inc's BW_WAIT_G3D leaves to this part; TRUE while still running
static bool32 BwG3dWaitOther(void)
{
    switch (sBwG3dWait.kind)
    {
    case BW_G3D_STONE:          // overlay 64 0x021f384c: the Light Stone's sounds and flash, by its frame
    {
        s32 f = BwG3dFrame(0, 0), last = BwG3dLastFrame(0, 0);
        if (f >= 0 && !sBwG3dWait.se[0])
        {
            sBwG3dWait.se[0] = TRUE;
            BwGimSE(BW_GIM_SE_STOP, 0);
            PlayBwSE(0x7D0, 0);
        }
        else if (f >= 131 << 12 && !sBwG3dWait.se[1])
        {
            sBwG3dWait.se[1] = TRUE;
            BwGimSE(BW_GIM_SE_STOP, 0);
            PlayBwSE(0x7CB, 0);
        }
        else if (f >= 108 << 12 && !sBwG3dWait.se[2])
        {
            sBwG3dWait.se[2] = TRUE;
            BwGimSE(BW_GIM_SE_STOP, 0);
            PlayBwSE(0x7CC, 0);
        }
        else if (f >= 250 << 12 && !sBwG3dWait.se[3])
        {
            sBwG3dWait.se[3] = TRUE;
            BwGimSE(BW_GIM_SE_STOP, 0);
            PlayBwSE(0x7F2, 0);
        }
        // at frame 101 the main screen whitens (GFL's master brightness 0 -> 16, mode 4: white, main),
        // stays white 15 ticks and comes back. Ours: a palette fade to white, 16 steps in 16 ticks
        // (unverified: GFL's speed-0 fade taken as a step a tick)
        switch (sBwG3dWait.state)
        {
        case 0:
            if (f == 101 << 12)
            {
                BeginNormalPaletteFade(PALETTES_ALL, 3, 0, 16, RGB_WHITE);
                sBwG3dWait.hold = 15;
                sBwG3dWait.state++;
            }
            break;
        case 1:
            if (gPaletteFade.active)
                break;
            if (sBwG3dWait.hold > 0)
            {
                sBwG3dWait.hold--;
                break;
            }
            BeginNormalPaletteFade(PALETTES_ALL, 3, 16, 0, RGB_WHITE);
            sBwG3dWait.state++;
            break;
        case 2:
            if (!gPaletteFade.active)
                sBwG3dWait.state++;
            break;
        }
        return f < last;        // done once its animation 0 is at its last frame
    }
    case BW_G3D_SMOKE:          // overlay 59 0x021f3d9c: at the smoke's frame 15 actor a goes and actor b
    {                           // comes (from the zone's actor list); done when the smoke has ended
        if (BwG3dFrame(2, 0) == 15 << 12 && !sBwG3dWait.se[0])
        {
            sBwG3dWait.se[0] = TRUE;
            SetActorVisible(sBwG3dWait.actors[0], FALSE);   // 0x0216cf2c
            SetActorVisible(sBwG3dWait.actors[1], TRUE);    // 0x0216cee4 (the actor's header by id)
        }
        return !BwG3dEnded(2, 0);
    }
    case BW_G3D_NUVEMA:         // overlay 65 0x021f38d0: until the birds' work +0 is 0
        return sBwNuvemaBirds;
    }
    return FALSE;
}

static void BwReshiramToLead(void)  // 0x021b6904 -> 0x0201ab8c: it swaps places with the first Pokémon
{
    s32 i = BwPartyReshiram();
    if (i > 0)
    {
        struct Pokemon tmp = gPlayerParty[0];
        gPlayerParty[0] = gPlayerParty[i];
        gPlayerParty[i] = tmp;
    }
}

#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_SURVEY_CARD:  // 0x21D (event 0x02167080): its window opens (state 1), then A, B or the D-pad
        if (sVm.waitFrames == 0)   // (key mask 0xF3, state 2), then it closes (state 3)
        {
            if (!IsFieldMessageBoxHidden())
                return TRUE;
            sVm.waitFrames = 1;
            return TRUE;
        }
        if (!JOY_NEW(A_BUTTON | B_BUTTON | DPAD_ANY))
            return TRUE;
        HideFieldMessageBox();
        sVm.messageOpen = FALSE;
        break;
#endif

#ifdef BW_CMDS_CASES

        // --- Passerby Analytics (see the helpers)
        case 0x21E: BwVarSet(Read16(), gPokemonStoragePtr->unova.surveyRank); break;   // (-> rank) (Black 0x0216b504): block 52 +68
        case 0x21F: // (Black 0x0216b538): rank + 1 up to 5 (Black also puts it in its wireless beacon, 0x02027138)
            if (gPokemonStoragePtr->unova.surveyRank < 5)
                gPokemonStoragePtr->unova.surveyRank++;
            break;
        case 0x212: BwVarSet(Read16(), gPokemonStoragePtr->unova.surveyRequest); break; // (-> request) (Black 0x0216b578): +70
        case 0x213: // (-> a, -> b, -> c) (Black 0x0216b5ac): the request's three values (+71..+73)
        {
            u16 a = Read16(), b = Read16(), c = Read16();
            BwVarSet(a, gPokemonStoragePtr->unova.surveyParams[0]);
            BwVarSet(b, gPokemonStoragePtr->unova.surveyParams[1]);
            BwVarSet(c, gPokemonStoragePtr->unova.surveyParams[2]);
            break;
        }
        case 0x210: // (request, a, b, c) (Black 0x0216b63c): takes the request (bytes), its counters to 0, the time now
        {
            struct UnovaPlayerExtra *u = &gPokemonStoragePtr->unova;
            u16 r = BwFlex(Read16()), i;
            u->surveyRequest = r;
            for (i = 0; i < 3; i++)
                u->surveyParams[i] = BwFlex(Read16());
            u->surveyStart = BwRtcSeconds();
            break;
        }
        case 0x211: // (Black 0x0216b6dc): no request; its values 255
            gPokemonStoragePtr->unova.surveyRequest = 0;
            memset(gPokemonStoragePtr->unova.surveyParams, 0xFF, 3);
            break;
        case 0x214: // (question, -> answer) (Black 0x0216b720): the answer most passers-by gave (counts today +
        {           // in all, the first of equals); with none counted, the question's first answer
            u16 q = BwFlex(Read16()), dest = Read16();
            if (q < BW_SURVEY_QUESTIONS)
                BwVarSet(dest, sBwSurveyFirstAnswer[q]);
            break;   // (a question with no answers: Black writes a stack word it never set)
        }
        case 0x215: // (request, -> state) (Black 0x0216b81c): the taken one (0x0216b8b8): 1 done; a head count
        {           // short of people 2; timed: still running 3, over without data 4. Another one (0x0216b91c):
            // 1 if it'd be done (head count: people; timed: 999999 each), else 2 / 3
            struct UnovaPlayerExtra *u = &gPokemonStoragePtr->unova;
            u8 r = BwFlex(Read16());
            u16 dest = Read16();
            const u8 *req = BwSurveyRequest(r);
            if (req[0] == 0)
                BwVarSet(dest, BwSurveyHeadCountDone(req) ? 1 : 2);
            else if (req[0] == 1 && r != u->surveyRequest)
                BwVarSet(dest, req[1] == 0 ? 1 : 3);
            else if (req[0] == 1)
                BwVarSet(dest, req[6] > BwSurveyHours() ? 3 : (req[1] == 0 ? 1 : 4));   // 0x0216b9d8, 0x0216ba08
            break;
        }
        case 0x216: // (-> left) (Black 0x0216b86c): the taken request's people still to find (0x0216ba88) or
        {           // hours still to go (0x0216bae8, not below 0)
            u16 dest = Read16();
            const u8 *req = BwSurveyRequest(gPokemonStoragePtr->unova.surveyRequest);
            if (req[0] == 0)
                BwVarSet(dest, req[5] - (req[1] ? 0 : 0xF694E));   // minus the fewest answers (0; none: 0xF694E)
            else if (req[0] == 1)
            {
                s32 left = req[6] - BwSurveyHours();
                BwVarSet(dest, left < 0 ? 0 : left);
            }
            break;
        }
        case 0x21C: // (question, answer) (Black 0x0216b7b0 -> 0x0200e3e8): the player's own answer, its bits from
        {           // the question's place in block 63 +210 (Black also copies the 10 bytes to its wireless beacon)
            u16 q = BwFlex(Read16()), v = BwFlex(Read16());
            if (q < BW_SURVEY_QUESTIONS)
            {
                u32 n = sBwSurveyBits[q][0], bit = sBwSurveyBits[q][1];
                for (; n; n--, bit++, v >>= 1)
                {
                    u8 *p = &gPokemonStoragePtr->unova.surveyAnswers[bit / 8];
                    *p = (*p & ~(1 << (bit % 8))) | ((v & 1) << (bit % 8));
                }
            }
            break;
        }

        case 0x21D: // (Black 0x0216b7f8 -> event 0x02167080): the statistician's card: message 372 + rank
        {           // (0x0216730c) of text 47, numbers block 52 +28 / +24 (ours keeps neither: 0) in buffers 1 / 2,
            // 5 digits; open until A, B or the D-pad, then closed. Writes nothing back.
            static const u16 sCardMsg[6] = {372, 373, 374, 375, 376, 377};
            u8 rank = gPokemonStoragePtr->unova.surveyRank;
            ConvertIntToDecimalStringN(Buffer(1), 0, STR_CONV_MODE_LEFT_ALIGN, 5);
            ConvertIntToDecimalStringN(Buffer(2), 0, STR_CONV_MODE_LEFT_ALIGN, 5);
            if (rank < 6)
            {
                ShowMessage(Message(47, sCardMsg[rank]));
                sVm.waitFrames = 0;
                sVm.wait = BW_WAIT_SURVEY_CARD;
            }
            break;
        }

        // --- the Pokémon Trades man (global 10325): how many people you've traded with (Black 0x021cf7dc ->
        // event 0x021cf844): distinct OT ids, not the player's, of the party's non-eggs, then every box's
        // Pokémon (2 boxes a tick), then the Battle Box's (ours has none); a list of at most 50 (0x021cfa1c)
        case 0x239:
        {
            u16 dest = Read16(), b, p, i;
            u32 ids[50], n = 0, me = BwPlayerOtId();
            for (i = 0; i < gPlayerPartyCount + TOTAL_BOXES_COUNT * IN_BOX_COUNT; i++)
            {
                struct BoxPokemon *m;
                u32 id, k;
                if (i < gPlayerPartyCount)
                    m = &gPlayerParty[i].box;
                else
                {
                    b = (i - gPlayerPartyCount) / IN_BOX_COUNT;
                    p = (i - gPlayerPartyCount) % IN_BOX_COUNT;
                    m = &gPokemonStoragePtr->boxes[b][p];
                    if (!GetBoxMonData(m, MON_DATA_SANITY_HAS_SPECIES))
                        continue;
                }
                if (GetBoxMonData(m, MON_DATA_IS_EGG))
                    continue;
                id = GetBoxMonData(m, MON_DATA_OT_ID);
                if (id == me || n >= 50)
                    continue;
                for (k = 0; k < n && ids[k] != id; k++)
                    ;
                if (k == n)
                    ids[n++] = id;
            }
            BwVarSet(dest, n);
            break;
        }

        // --- the item-get scripts (global 2800): whether the player can do the item pose (Black 0x021b2040 ->
        // 0x021a3a20): the player's objCode is in Black's 0x021d890c (the hero's walking, cycling, surfing and
        // special forms, both heroes) - every form ours has
        case 0x24C: BwVarSet(Read16(), 1); break;

        // --- (Black 0x0216cc30 / 0x0216f8b8): field state word gamedata +0x5f0 (0x02012ec4 + 0x0200b3a4,
        // which ignores its id) = 1: the zone gimmick's saved work, word 0 (bw_cmds_b.inc's BwGimmickWork).
        // 0x24E: Nuvema's init script, before the birds' scene; overlay 65's setup shows the birds with it
        case 0x23C: case 0x24E: BwGimmickWork()[0] = 1; break;

        // --- distribution passes (Liberty Pass, ...): block 52 +184 keeps (key ^ the player's id) per pass, set
        // when Mystery Gift delivers one. Ours receives none, so each key is 0.
        case 0x229: // (pass, -> valid) (Black 0x021d2710 -> 0x0216bf9c): (key ^ id) == 0x02172508[pass], pass < 8
        {
            static const u32 sKeys[8] = {0x0132b4e5, 0x0132b536};
            u16 pass = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, pass < 8 && (0 ^ BwPlayerOtId()) == sKeys[pass]);
            break;
        }

        // --- the player's country (trainer info +24, 0x0200856c), which Black sets only in its Wi-Fi set-up
        case 0x246: BwVarSet(Read16(), 0); break;   // (-> set) (Black 0x021d0114): country != 0

        // --- Game Sync (Pokémon Global Link). Save block 0x02009449's sync data (+0x1a4 / +0x1a5 set when the
        // game is synced, five 26-byte Décor records at +0x120, +0x1a6) is empty here: nothing is ever synced.
        case 0x209: // (mode, x, y, -> synced) (Black 0x021d1670): mode 0: both +0x1a5 and +0x1a4 are 1 -> 1, else 0
        {
            u16 mode = BwFlex(Read16()), dest;
            BwFlex(Read16());
            BwFlex(Read16());
            dest = Read16();
            if (mode == 0)
                BwVarSet(dest, 0);
            break;
        }
        case 0x20A: // (mode, value, x, -> result) (Black 0x021d16d8): 0: all five Décor records in use; 1: +0x1a6's
        {           // low 7 bits (< 5, else 127) aren't 127; 2: its bit 7; 3 / 4 write those bits (not kept)
            u16 mode = BwFlex(Read16()), dest;
            BwFlex(Read16());
            BwFlex(Read16());
            dest = Read16();
            if (mode == 0 || mode == 2)
                BwVarSet(dest, 0);
            else if (mode == 1)
                BwVarSet(dest, 1);   // an empty byte reads 0, which isn't 127 (unverified: Black's new-game value)
            break;
        }
        case 0x20B: // (record, buffer) (Black 0x021d179c): the record's name into a word buffer if it's in use;
            BwFlex(Read16());       // none is, so no buffer is set
            BwFlex(Read16());
            break;

        // --- game records (save block 38, 0x02008dfc): this game keeps none (Records.Add, 0x23A, is ignored),
        // so each reads 0
        case 0x202: BwVarSet(Read16(), 0); break;                  // (-> n) (Black 0x0216a5fc): record 123, as a byte
        case 0x23B: BwFlex(Read16()); BwVarSet(Read16(), 0); break; // (record, -> n) (Black 0x021d2b18): capped to its maximum

        // --- in-game trades: save block 67's record (0x120 writes it; ours BwTradeRecord)
        case 0x242: // (record, buffer) (Black 0x021b6628): the Pokémon you gave's name if the record is saved, else ""
        {
            u16 id = BwFlex(Read16()), b = BwFlex(Read16());
            struct UnovaTradeRecord *r = BwTradeRecord(id);
            if (r && r->saved)
                StringCopy(Buffer(b), r->nickname);
            else
                Buffer(b)[0] = EOS;
            break;
        }

        // --- N's Castle: the player's Reshiram (Black's own legend, 0x283)
        case 0x245: // (mode, -> var) (Black 0x021b66b8)
        {
            u16 mode = BwFlex(Read16()), dest = Read16();
            if (mode == 0)          // in the party? (0x021b6934)
                BwVarSet(dest, BwPartyReshiram() >= 0);
            else if (mode == 1)     // to the front (0x021b6904)
                BwReshiramToLead();
            else if (mode == 2)     // swap the boxed one with party slot `var` (0x021b6708), then to the front
            {
                u16 slot = BwVarGet(dest), box, pos;
                u16 start = StorageGetCurrentBox(), k;
                bool32 found = FALSE;
                for (k = 0; k < TOTAL_BOXES_COUNT && !found; k++)   // 0x021b6850: from the box on show
                {
                    box = (start + k) % TOTAL_BOXES_COUNT;
                    for (pos = 0; pos < IN_BOX_COUNT; pos++)
                        if (BwIsOwnReshiram(&gPokemonStoragePtr->boxes[box][pos]))
                        {
                            found = TRUE;
                            break;
                        }
                }
                if (found && slot < PARTY_SIZE)
                {
                    struct Pokemon old = gPlayerParty[slot];
                    if (ItemIsMail(GetMonData(&old, MON_DATA_HELD_ITEM)) && TakeMailFromMonAndSave(&old) == MAIL_NONE)
                    {   // Black: the mail goes to the PC's mailbox if it has room; the Pokémon loses it either way
                        u32 none = MAIL_NONE, item = ITEM_NONE;
                        SetMonData(&old, MON_DATA_MAIL, &none);
                        SetMonData(&old, MON_DATA_HELD_ITEM, &item);
                    }
                    TryFormChange(&old, FORM_CHANGE_DEPOSIT, B_TRAINER_PLAYER);   // Black: Shaymin back to Land Forme
                    BoxMonToMon(&gPokemonStoragePtr->boxes[box][pos], &gPlayerParty[slot]);
                    gPokemonStoragePtr->boxes[box][pos] = old.box;
                }
                BwReshiramToLead();
            }
            break;
        }

        // --- the BGM's volume (Black 0x02028a58; 0x02159144 / 0x02159168 also set / clear field state bit 12)
        case 0x253: // (volume, frames) (Black 0x021aef10): to `volume` (127 full) over `frames`
        {
            u16 v = BwFlex(Read16()) & 0xFF, n = BwFlex(Read16()) & 0xFF;
            BwBgmVolume(v, n);
            break;
        }
        case 0x254: BwBgmVolume(127, BwFlex(Read16()) & 0xFF); break;   // (frames) (Black 0x021aef60): back to full

        // --- N's Castle (zone 278, gimmick overlay 64: object 0 the Light Stone, 1 a Poke Ball; a/2/1/9)
        case 0x255: // (actor, x, y, z, height, ticks) (Black 0x021d2f6c -> 0x021f3970, event 0x021f3af8): SE 0x566;
        {           // the ball (object 1, its animations off) flies from the actor to the cell (x, y << 15, z)
                    // in `ticks`, on an arc (height << 15: up height / 2 at the middle); waits
            u16 a = BwFlex(Read16()), x = BwFlex(Read16()), y = BwFlex(Read16()), z = BwFlex(Read16());
            u16 h = BwFlex(Read16()), t = BwFlex(Read16());
            s32 from[3] = {0}, to[3];
            BwG3dActorPos(a, from);        // (Black: an actor not found leaves the stack's words)
            BwG3dCell(to, x, y, z);
            PlayBwSE(0x566, 0);
            BwG3dThrow(1, from, to, h << 15, t, FALSE);
            break;
        }
        case 0x256: // (x, y, z) (Black 0x021d3018 -> 0x021f3a44): SE 0x567; the ball (object 1) at the cell, shown,
        {           // its three animations (opening) from frame 0; doesn't wait
            u16 x = BwFlex(Read16()), y = BwFlex(Read16()), z = BwFlex(Read16());
            s32 pos[3];
            BwG3dCell(pos, x, y, z);
            PlayBwSE(0x567, 0);
            BwG3dOpen(1, pos, 3);
            break;
        }
        case 0x258: // (Black 0x021d3090 -> 0x021f3ac0, event 0x021f3bac): until the ball's animation 0 is at frame 5
            BwG3dWaitFor(BW_G3D_FRAME, 1, 0, 5 << 12);
            break;
        case 0x257: // (Black 0x021d3068 -> 0x021f3adc, event 0x021f3bd8): until the ball's animation 0 has ended
            BwG3dWaitFor(BW_G3D_ENDED, 1, 0, 0);
            break;
        case 0x23F: // (Black 0x021d2f44 -> 0x021f37b8, event 0x021f384c): the Light Stone (object 0) at the player,
        {           // shown, its four animations (a/2/1/9 1-4, 306 frames) from frame 0; the event plays its
                    // sounds (0x7D0 at once, 0x7CC at frame 108, 0x7CB at 131, 0x7F2 at 250) and the flash at
                    // frame 101; it ends with its animation 0 (frame 305); waits
            s32 pos[3] = {0};
            BwG3dActorPos(BW_PLAYER_ACTOR, pos);    // 0x021a3038: the field player's position
            BwG3dOpen(0, pos, 4);
            BwG3dWaitFor(BW_G3D_STONE, 0, 0, 0);
            break;
        }

        // --- the Poke Ball scenes (zones 47 and 53 in Castelia, the Moor of Icirrus; gimmick overlay 59: object 0
        // a ball thrown and opening, 1 a ball calling back, 2 in zone 47 Zorua's smoke; a/2/0/4, a/2/1/8)
        case 0x221: // (mode, x, y, z, height, ticks) (Black 0x0216bbd4 -> 0x021f39b8, event 0x021f3b90): mode 0
        {           // (SE 0x566): ball 0 from the player to the cell (x, y << 15, z); else ball 1 from the cell
                    // to the player, hidden when it's there; in `ticks` on an arc (height << 15); waits
            u16 mode = BwFlex(Read16()), x = BwFlex(Read16()), y = BwFlex(Read16()), z = BwFlex(Read16());
            u16 h = BwFlex(Read16()), t = BwFlex(Read16());
            s32 player[3] = {0}, cell[3];
            BwG3dActorPos(BW_PLAYER_ACTOR, player);
            BwG3dCell(cell, x, y, z);
            if (mode == 0)
                PlayBwSE(0x566, 0);
            BwG3dThrow(mode != 0, mode == 0 ? player : cell, mode == 0 ? cell : player, h << 15, t, mode == 1);
            break;
        }
        case 0x222: // (mode, x, y, z) (Black 0x0216bc88 -> 0x021f3aa0): ball (mode != 0) at the cell, shown, its three
        {           // animations from frame 0, with SE 0x567 (mode 0: out) or 0x793 (in); doesn't wait
            u16 mode = BwFlex(Read16()), x = BwFlex(Read16()), y = BwFlex(Read16()), z = BwFlex(Read16());
            s32 pos[3];
            BwG3dCell(pos, x, y, z);
            PlayBwSE(mode == 0 ? 0x567 : 0x793, 0);
            BwG3dOpen(mode != 0, pos, 3);
            break;
        }
        case 0x223: // (mode) (Black 0x0216bce4 -> 0x021f3b68, event 0x021f3cb8): until ball (mode != 0)'s animation 0 ends
            BwG3dWaitFor(BW_G3D_ENDED, BwFlex(Read16()) != 0, 0, 0);
            break;
        case 0x224: // (mode) (Black 0x0216bd1c -> 0x021f3b40, event 0x021f3c6c): until ball 0's animation 0 is at
        {           // frame 5 / ball 1's at frame 34
            u16 mode = BwFlex(Read16());
            BwG3dWaitFor(BW_G3D_FRAME, mode != 0, 0, (mode == 0 ? 5 : 34) << 12);
            break;
        }
        case 0x23E: // (actor a, actor b) (Black 0x021d2edc -> 0x021f3cfc, event 0x021f3d9c): Zorua's smoke (object
        {           // 2) at actor a, its three animations from frame 0; at its frame 15 actor a is removed and
                    // actor b added; waits until it has ended
            u16 a = BwFlex(Read16()), b = BwFlex(Read16());
            s32 pos[3] = {0};
            BwG3dActorPos(a, pos);
            BwG3dOpen(2, pos, 3);
            BwG3dWaitFor(BW_G3D_SMOKE, 2, 0, 0);
            sBwG3dWait.actors[0] = a;
            sBwG3dWait.actors[1] = b;
            break;
        }

        // --- Nuvema Town's birds (zone 389, gimmick overlay 65; a/2/2/8)
        case 0x24F: // (Black 0x0216f8c8 -> 0x021f385c): the birds fly (the gimmick's work +0 = 1): shown, both
        {           // animations running, SE 0x7F8 (0x7F7 with the night birds); the gimmick's update hides
                    // them when animation 0 ends (and plays 0x7F9 at the day birds' frame 60); doesn't wait
            u32 j;
            sBwNuvemaBirds = TRUE;
            BwG3dShow(0, TRUE);
            for (j = 0; j < 2; j++)
                BwG3dStop(0, j, FALSE);
            PlayBwSE(sBwG3d.set == BW_GIM_NUVEMA_NIGHT ? 0x7F7 : 0x7F8, 0);
            break;
        }
        case 0x250: // (Black 0x0216f8dc -> 0x021f38bc, event 0x021f38d0): until the birds are done
            BwG3dWaitFor(BW_G3D_NUVEMA, 0, 0, 0);
            break;

#endif
