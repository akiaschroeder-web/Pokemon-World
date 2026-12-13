// Black's script commands, part c (see bw_cmds_parts.inc): ops 0x1B4-0x1FF of the audit's missing list.
// Each case names Black's handler (USA/Europe; overlay 10 unless said) and what it does. Commands that
// drive a feature our game doesn't have (Black City's residents, Unity Tower's visitors, the Battle
// Subway / Battle Test, Poké Transfer, Pass Powers, the wireless beacon) do what Black's handler does
// with that feature's data empty or unavailable, as its code shows; the ones whose result depends on
// data we can't have are left to the default case (they're listed in the audit as missing).

#ifdef BW_CMDS_ENUM
    BW_WAIT_RELEARNER,   // 0x1E9: the Move Relearner's screen, until we're back on the map
#endif

#ifdef BW_CMDS_HELPERS
// Story state Black keeps in save blocks we don't have, in BW flags past Black's own (2768-2775 unused
// by Black; 2776/2777 are the Pokédex's, 2779/2780+ the map swaps').
#define BW_ROAMER_FLAG        2768   // 2 bits per roamer (0x1BC / 0x1BD): 2768-2769 roamer 0, 2770-2771 roamer 1
#define BW_UNITY_HOBBY_FLAG   2772   // 4 bits (0x1E2 / 0x1E3): Black's block 29 byte 0x346, 0..8

static EWRAM_DATA u16 sBwRelearnerDest = 0;   // 0x1E9's result variable
static EWRAM_DATA u8 sBwLiftPhase = 0;        // 0x1BB: which part of the League lift is running

static u32 BwFlagBits(u32 first, u32 n)
{
    u32 i, v = 0;
    for (i = 0; i < n; i++)
        if (FlagGet(BW_HELPER_FLAG(first + i)))
            v |= 1 << i;
    return v;
}

static void BwSetFlagBits(u32 first, u32 n, u32 v)
{
    u32 i;
    for (i = 0; i < n; i++)
    {
        if (v & (1 << i))
            FlagSet(BW_HELPER_FLAG(first + i));
        else
            FlagClear(BW_HELPER_FLAG(first + i));
    }
}

// Black's roamers (save block 56, 0x0200d418): a 20-byte record each at +4 and a status byte each at
// +46 (0x0200d468 reads it, 0x0200d470 writes it). 0x0215e440 starts roamer 0 (Thundurus, 0x282) or 1
// (Tornadus, 0x281) at Lv. 40 and sets its status to 1. Ours keeps the status in BW flags and the roamer
// in the expansion's roamer records (src/roamer.c UnovaRoamerStart: where it roams is Black's).
static u8 BwRoamerStatus(u8 idx)
{
    return idx < 2 ? BwFlagBits(BW_ROAMER_FLAG + 2 * idx, 2) : 0;
}

// src/roamer.c: 2 its HP reached 0, 3 caught (Black's 0x0215e5b0)
void BwScript_SetRoamerStatus(u8 idx, u8 status)
{
    if (idx < 2)
        BwSetFlagBits(BW_ROAMER_FLAG + 2 * idx, 2, status);
}
#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_RELEARNER:   // 0x1E9: Black's callback 0x0215c871 writes 1 if the app's byte 26 is 1, else 0
        if (gMain.callback2 != CB2_Overworld)
            return TRUE;
        // the script (global 2260) takes the Heart Scale on 0: a move was remembered; ours: gSpecialVar_Result
        // TRUE when a move was taught (move_relearner.c)
        BwVarSet(sBwRelearnerDest, gSpecialVar_Result == TRUE ? 0 : 1);
        break;
#endif

#ifdef BW_CMDS_CASES
        case 0x1B4: // (Black 0x021b2891): the map-change fade-in of kind 3 (0x021be92c -> event 0x021bebd8) with
                    // the season (fieldsys+0x1C4) as both its arguments; returns 0, Fade.Wait (0x1B1) waits for it.
            // Used by the Pokémon Center's global 2107 in place of InBlackQ (0x1B2). Ours: a fade-in from black
            // (kind 3's event 0x021bf0a5 starts 0x0218774c, the season-change scene, with the season as both
            // the old and the new one - its drawing (event 0x021876e1) not read; unverified)
            FadeScreen(FADE_FROM_BLACK, 0);
            break;

        case 0x1BB: // (Black 0x021cc545 -> 0x0216c204, event 0x0216c0e9): the Pokémon League's lift to the
        {           // Champion's stairs, from the statue in zone 137 once the four are beaten (zone 137 script 1).
            // Black: SE 0x7A1 (0x0216c14a), the platform (building 294) and the player ride for the 61 ticks of
            // a/1/5/7 file 24 (0x0216c16c), the map-change fade-out (0x021be8d4), then 0x021854b0: zone 138
            // facing north (020142a4(1) = 2). There event 0x0216c2fd fades in (0x021be92c kind 0), rides
            // the 181 ticks of a/1/5/7 file 25, stops 0x7A1 and plays SE 0x6EF (0x0216c382..0x0216c3b2).
            // Black moves the lift and the player each tick to the path's height (0x0216c16c: 0x02011610's
            // y, a/1/5/7's 3-float frames, bw/liftpaths.py): down 179 units in zone 137, from 360 down to its
            // floor in zone 138. Ours: the same sounds, times and heights - the platform through the page's
            // prop op 9 (zone 138 has no platform to move, as said below), the player through
            // BwScript_GimmickSpriteWorldY (sBwLiftRide). Where Black puts the player: 0x0216c2a4 takes the lift model's x and its z + 2 tiles,
            // but zone 138's chunks place no building (its lift isn't in the map data we read), so the
            // tile is from the map: zone 138's own statue (bg event at 30,82, "you can't go back until you
            // win") stands where zone 137's does (31,44, read from 31,45 on the lift), so the player
            // arrives on the tile under it, 30,83 - unverified against real Black.
            // The command runs again for each part (pc stays on it), as Black's event steps do.
            f->pc -= 2;
            switch (sBwLiftPhase)
            {
            case 0:
                PlayBwSE(0x7A1, 0);
                sBwLiftPhase = 1;
                BwLiftRideStart(0);
                sVm.wait = BW_WAIT_LIFT_RIDE;
                break;
            case 1:
                sBwLiftPhase = 2;
                BwLiftRideStart(2);         // stays at the bottom through the fade (ours: until zone 138's ride)
                if (BwMapChange(138, 30, 83))
                    return TRUE;
                sBwLiftPhase = 0;          // no map (or an on-load script): nothing more
                f->pc += 2;
                break;
            case 2:
                sBwLiftPhase = 3;
                BwLiftRideStart(1);
                sVm.wait = BW_WAIT_LIFT_RIDE;
                break;
            default:
                sBwLiftPhase = 0;
                BwLiftRideStop();
                f->pc += 2;
                if (BwEngineSong(0x7A1))
                    m4aSongNumStop(BwEngineSong(0x7A1));
                PlayBwSE(0x6EF, 0);
                break;
            }
            break;
        }

        case 0x1BC: // (idx) (Black 0x021b5155): roamer idx's record unused (block 56 +22+20*idx == 0) -> start it
        {           // (0x0215e440, only for 0 and 1: status 1). Route 7's storm scene starts Thundurus/Tornadus.
            u8 idx = BwFlex(Read16());
            if (idx < 2 && BwRoamerStatus(idx) == 0)    // ours: status 0 = never started
            {
                BwSetFlagBits(BW_ROAMER_FLAG + 2 * idx, 2, 1);
                UnovaRoamerStart(idx);
            }
            break;
        }
        case 0x1BD: // (idx, -> status) (Black 0x0216bf39): roamer idx's status byte (block 56 +46+idx);
        {           // Route 7 and the Abundant Shrine look at it. idx > 1 reads other bytes of the block: 0 here
            u8 idx = BwFlex(Read16());
            BwVarSet(Read16(), BwRoamerStatus(idx));
            break;
        }

        case 0x1C1: // (byte mode, -> value) (Black 0x021cc5d9): Poké Transfer's save block 52 word +20: mode 0 its
        {           // top 4 bits, 1 its low 28; other modes leave value alone. Ours never ran the transfer
            // (its app, 0x1C0, needs a second DS): the block is as a new save has it, 0
            u8 mode = Read8();
            u16 dest = Read16();
            if (mode <= 1)
                BwVarSet(dest, 0);
            break;
        }
        case 0x1C7: // (Black 0x02186e95, overlay 20): Black City's counter (its save block +2) += 10, up to 10000.
            // Ours has no Black City data (0x1C4 reads 0): nothing is kept
            break;
        case 0x1C8: // (Black 0x02187099 -> overlay 20 0x021870c4): an event only while a wireless session runs
            // (0x02158344); without one Black's handler sets no event and returns 1: the script carries on
            // next frame. Ours has no wireless
            return TRUE;

        case 0x1D3: // (a, b, c) (Black 0x02164911): loads overlay 82 and starts its message effect for the
                    // MsgInfo lines that follow (0x021f5260: a task, an H-blank callback, the text speed)
            // unverified: the effect itself (N's speeches in Nimbasa and N's Castle); ours shows the lines in
            // the normal box. b is read and unused by Black too
            Read16();
            Read16();
            Read16();
            break;
        case 0x1D5: // (Black 0x02164979): restarts the effect for the next line (work +28 = 0, +116 = 1): not drawn
        case 0x1D4: // (Black 0x02164995): the effect's ending event (0x021649e9): not drawn
            break;

        case 0x1D6: // (-> count) (Black 0x021b6a79): the Feeling Check records in use (save block 44, 30 of 28
            // bytes, bit 31 of +16), counted up to the first free one. Ours has no C-Gear Feeling Checks: 0
            BwVarSet(Read16(), 0);
            break;

        // --- Unity Tower's visitors: save block 29 (0x02009470: 20 records of 40 bytes, bytes 0x345-0x347)
        // and the zone's visitor list (gamedata x1c +0x694: count at +1, entries at +8). Black fills them from
        // other players met over wireless / infrared; ours has none, so both are as a new save has them.
        case 0x1D8: // (mode, -> n) (Black 0x021cfea1 -> 0x02009590): block 29 byte 0x345 (0 with no visitors);
        {           // mode 0 also takes one off if the player's own country is set and counted
            Read16();
            BwVarSet(Read16(), 0);
            break;
        }
        case 0x1D9: // (i) (Black 0x021cff29): visitor i of the list (0x021cfcf4: 255 when i >= the count) gets
            BwFlex(Read16());   // a field set; with no visitors there's none: nothing happens
            break;
        case 0x1DB: // (v) (Black 0x021cffdd): block 29 byte 0x347 = v (v < 5). Nothing of ours reads it
            BwFlex(Read16());
            break;
        case 0x1DD: // (i (raw), -> v) (Black 0x02166981 -> 0x02166824): byte 3+i of the visitor list, 11 when
        {           // i >= its count: with no visitors, 11
            Read16();
            BwVarSet(Read16(), 11);
            break;
        }
        case 0x1DE: // (mode, -> v) (Black 0x021669c1 -> 0x02166834): mode 0 the list's count (+1), 1 its byte 0,
        {           // 2 its byte 2, else 0. With no visitors the count is 0; unverified: bytes 0 and 2 of the
            // empty list (0 here)
            BwFlex(Read16());
            BwVarSet(Read16(), 0);
            break;
        }
        case 0x1E1: // (-> n) (Black 0x021cfef1 -> 0x020095c8): block 29's records in use (bit 4 of byte 38),
            BwVarSet(Read16(), 0);   // up to the first free one: 0 with no visitors
            break;
        case 0x1E2: // (v) (Black 0x021d0015 -> 0x02009618): block 29 byte 0x346 = v when v < 9
        {
            u8 v = BwFlex(Read16());
            if (v < 9)
                BwSetFlagBits(BW_UNITY_HOBBY_FLAG, 4, v);
            break;
        }
        case 0x1E3: // (-> v) (Black 0x021d004d -> 0x02009628): block 29 byte 0x346 (0x1E2's), a hobby for
            BwVarSet(Read16(), BwFlagBits(BW_UNITY_HOBBY_FLAG, 4));   // WordSetHobbyName
            break;

        case 0x1E6: // MoveTutor.GetMove(mode, slot, -> move) (Black 0x021b6125): the move tutor `mode` teaches
        {           // party slot `slot` (0x021b5f24, see BwTutorMove; 0 = none); a slot past the party: 0
            u16 mode = BwFlex(Read16()), slot = BwFlex(Read16()), dest = Read16();
            BwVarSet(dest, slot < gPlayerPartyCount ? BwTutorMove(&gPlayerParty[slot], mode) : 0);
            break;
        }
        case 0x1E9: // MoveRelearner.Open(-> result, slot) (Black 0x0215c89d): the relearn app for party slot
        {           // `slot` (its list 0x0216f948, mode 4), event 0x021b81d0; result from callback 0x0215c871
            u16 dest = Read16(), slot = BwFlex(Read16());
            if (slot >= gPlayerPartyCount)   // Black: no bound (0x0201ab28 indexes the party)
                slot = 0;
            sBwRelearnerDest = dest;
            gSpecialVar_0x8004 = slot;
            gMoveRelearnerState = MOVE_RELEARNER_LEVEL_UP_MOVES;
            if (sVm.messageOpen)
            {
                HideFieldMessageBox();
                sVm.messageOpen = FALSE;
            }
            TeachMoveRelearnerMove();        // fades out, returns to the field and re-enables the script
            ScriptContext_Stop();
            sVm.wait = BW_WAIT_RELEARNER;
            return TRUE;
        }

        case 0x1F0: // (kind, arg) (Black 0x021cc615): records kind 0..8 (0x0216530c ...) with arg in Black's
            // wireless beacon (0x02146940, what nearby players' C-Gears see; 0x02026fb8 stamps it with the
            // zone and time) if it outranks the one there. Nothing a script reads back; ours has no beacon
            BwFlex(Read16());
            BwFlex(Read16());
            break;
        case 0x1F1: // (-> power, -> more) (Black 0x021cc6a9): the Pass Power in effect (0x02010f18: the first of
        {           // 13 slots that is on, else 48 = none); with one, whether another applies (archive 38).
            // Ours has no Pass Powers: none in effect (48, 0)
            u16 power = Read16(), more = Read16();
            BwVarSet(power, 48);
            BwVarSet(more, 0);
            break;
        }

        // the Battle Test's work area (gamedata x1c +0x6A4): made (0x021d096c), freed (0x021d0a48) and given
        // its mode (0x021d0a74); nothing visible. The Battle Test itself (0x1FC-0x1FF) isn't in our game
        case 0x1F9: break;                     // (Black 0x0216a3f9)
        case 0x1FA: break;                     // (Black 0x0216a421)
        case 0x1FB: BwFlex(Read16()); break;   // (mode) (Black 0x0216a441)
#endif
