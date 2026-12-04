// Black's script commands, part e (see bw_cmds_parts.inc): the last commands Black's scripts use that
// had no case. Each case names Black's handler (USA/Europe; overlay 10 unless said) and does what it does
// that a script can see: its parameter reads (VALUE = a u16 that may name a work var, BwFlex; VARREF = a
// work var written to; READ16 = a raw u16), the values it writes back, its waits (1 Black tick = 2 of our
// frames) and its effects. Commands that drive a feature our game doesn't have do what Black's code does
// with that feature's data empty or unavailable, as said at each one. "Not done" marks a command whose
// result or effect we couldn't establish or have no counterpart for: its parameters are read (so the
// script stays in step) and a work var it would write is left as it was.

#ifdef BW_CMDS_ENUM
    BW_WAIT_E_PIC,          // 0x227: the Pokémon picture, until A or B
    BW_WAIT_E_PIC_HIDE,     // 0x227: until the picture's window has closed
    BW_WAIT_E_FLOAT,        // 0x225 / 0x226: an actor rising, sinking or circling
#endif

#ifdef BW_CMDS_HELPERS
#include "script_menu.h"
#include "trig.h"

// --- 0x1B9 (Black 0x021b5701 -> 0x021b57cc / 0x021b5824): a regulation's banned species (archive 105 =
// a/1/0/5, 29 entries of 188 bytes; a bit per species from byte 10, 0x28B of them). Read from Black's
// file: entries 10-22 and 24-28 ban the 25 below, 15-19 also Chatot (441); 0-9 and 23 ban none
static const u16 sBwRegBanned[] =
{
    150, 151, 249, 250, 251, 382, 383, 384, 385, 386, 441, 483, 484, 487, 489, 490, 491, 492, 493, 494,
    643, 644, 646, 647, 648, 649,
};

static bool32 BwRegBans(u16 reg, u16 species)
{
    if (reg < 10 || reg == 23 || reg > 28)
        return FALSE;
    return species != 441 || (reg >= 15 && reg <= 19);
}

// --- 0x225 / 0x226 (Black 0x0216a7a1 / 0x0216a885): an actor's height and circling, as offsets of its
// sprite (Black moves the actor's 3D position; fx32 units of 16 to a tile, so 1 unit = 1 of our pixels).
// unverified: how our 3D view shows sprite offsets
static u8 sBwFloatLocalId;          // our local id of the actor
static u8 sBwFloatKind;             // 0 rising / sinking (0x225), 1 circling (0x226)
static u16 sBwFloatTick, sBwFloatTicks;
static s16 sBwFloatFrom, sBwFloatTo, sBwFloatHeight;   // height in pixels (up = positive)
static s16 sBwFloatX, sBwFloatZ;    // 0x226's circle offset

static struct Sprite *BwFloatSprite(void)
{
    u8 id;
    if (TryGetObjectEventIdByLocalIdAndMap(sBwFloatLocalId, gSaveBlock1Ptr->location.mapNum,
                                           gSaveBlock1Ptr->location.mapGroup, &id))
        return NULL;
    return &gSprites[gObjectEvents[id].spriteId];
}

static void BwFloatApply(void)
{
    struct Sprite *s = BwFloatSprite();
    if (s)
    {
        s->x2 = sBwFloatX;
        s->y2 = sBwFloatZ - sBwFloatHeight;
    }
}

// 0x226's event (0x0216a8f1): state 0 (110 ticks) two turns (angle (n << 17) / 110) while the radius
// grows to 3 << 16 (48 units); state 1 (80 ticks) a turn at that radius; state 2 (80 ticks) the radius
// shrinks back to 0. x = cos * r, z = sin * r (the sine table 0x020a1b38). unverified: state 2's angle
// (taken as one more turn)
static void BwCircleAt(u16 n)
{
    u32 angle;
    s32 r;
    if (n < 110)
    {
        angle = (n << 17) / 110;
        r = 48 * n / 110;
    }
    else if (n < 190)
    {
        angle = ((n - 110) << 16) / 80;
        r = 48;
    }
    else
    {
        angle = ((n - 190) << 16) / 80;
        r = 48 * (270 - n) / 80;
    }
    sBwFloatX = Cos((angle >> 8) & 0xFF, r);
    sBwFloatZ = Sin((angle >> 8) & 0xFF, r);
}

// 0x227: the picture window's closing (ScriptMenu_HidePokemonPic's wait)
static bool8 (*sBwPicHide)(void);

// 0x25A: the rail position to put the player on once the new map is up
static u16 sBwRailWarpZone = 0xFFFF;
#endif

#ifdef BW_CMDS_WAITS
    case BW_WAIT_E_PIC:        // 0x227 (0x021d2525): the picture stays until A or B (0x020362dc & 3)
        if (!JOY_NEW(A_BUTTON | B_BUTTON))
            return TRUE;
        sVm.wait = BW_WAIT_E_PIC_HIDE;
        sBwPicHide = ScriptMenu_HidePokemonPic();
        return TRUE;
    case BW_WAIT_E_PIC_HIDE:
        if (sBwPicHide && !sBwPicHide())
            return TRUE;
        sBwPicHide = NULL;
        break;
    case BW_WAIT_E_FLOAT:      // 0x225 / 0x226: one step a Black tick (2 frames)
        if (++sVm.waitFrames & 1)
            return TRUE;
        sBwFloatTick++;
        if (sBwFloatKind == 0)
        {
            sBwFloatHeight = sBwFloatFrom + (sBwFloatTo - sBwFloatFrom) * sBwFloatTick / sBwFloatTicks;
            BwFloatApply();
            if (sBwFloatTick < sBwFloatTicks)
                return TRUE;
        }
        else
        {
            if (sBwFloatTick < 270)
            {
                BwCircleAt(sBwFloatTick);
                BwFloatApply();
                return TRUE;
            }
            sBwFloatX = sBwFloatZ = 0;
            BwFloatApply();
        }
        sVm.waitFrames = 0;
        break;
#endif

#ifdef BW_CMDS_CASES

        // --- Battle Subway / Battle Test regulations
        case 0x1B9: // (reg, -> count) (Black 0x021b5701): the species regulation `reg` bans that the Pokédex has
        {           // caught (0x0200ced4: the bit at Pokédex +8), at most 32 in species order; word buffer i =
            // species i, count to `count` (global 10260 then shows message 0xD + count). Ours has 3 word
            // buffers: names past the third aren't kept (Black's message for 4+ shows them)
            u16 reg = BwFlex(Read16()), dest = Read16(), n = 0;
            u32 i;
            for (i = 0; i < ARRAY_COUNT(sBwRegBanned) && n < 32; i++)
            {
                u16 sp = sBwRegBanned[i];
                if (!BwRegBans(reg, sp) || !GetSetPokedexFlag(sp, FLAG_GET_CAUGHT))
                    continue;
                if (n < 3)
                    StringCopy(Buffer(n), GetSpeciesName(Species(sp)));
                n++;
            }
            BwVarSet(dest, n);
            break;
        }
        case 0x1BA: // (reg, -> result) (Black 0x021b574d -> 0x021b58b0): checks the party (regs 20-22) or the
            // party and Battle Box against regulation `reg`; when nothing can enter, result = 3 (or 0) at
            // once, else the team-select app (event 0x021b59b1) writes it. Not done: our game has neither the
            // check's rules nor that app; result is left as it was
            BwFlex(Read16());
            Read16();
            break;

        // --- Poké Transfer, Black City / White Forest, Feeling Check, Unity Tower, Pass Powers
        case 0x1C0: // (Black 0x021cc571, overlay 21): Poké Transfer's app (event 0x02014840(.., 0x6B, 0x021f6d78)).
            // It needs a second DS: ours has none, and the script goes on as when the app is left
            break;
        case 0x1C2: // (Black 0x02186be5, overlay 20): clears bit 4 of the talked-to resident's record (byte 3)
        case 0x1C3: // (Black 0x02186c45, overlay 20): marks the resident (0x02193bc4) and adds 1 to the city's u16 +0
            // Residents are actors 128+ (10 records of 80 bytes); our Black City / White Forest has none, so
            // there's no record: nothing to do
            break;
        case 0x1C5: // (buffer) (Black 0x02186cc5, overlay 20): word buffer = the resident's name (record +56).
            BwFlex(Read16());   // No residents in ours (see 0x1C2): nothing to copy
            break;
        case 0x1C6: // (-> any, -> today, -> slot) (Black 0x02186eb9, overlay 20): any = today = 0, slot = 0xFFFF; a
        {           // party Pokémon of the species the city asks for (its block +2), not an egg, met at
            // location 51 with no egg dates: any = 1 (slot its index if none yet), met today: today = 1, slot
            // its index. Ours has no city data (0x1C4 gives 0): no species is asked for, so none matches
            u16 any = Read16(), today = Read16(), slot = Read16();
            BwVarSet(any, 0);
            BwVarSet(today, 0);
            BwVarSet(slot, 0xFFFF);
            break;
        }
        case 0x1C9: // (-> msg, n) (Black 0x02187001, overlay 20): msg = (work byte 0 ? idx * 4 + 9 : idx * 4 + 1) + n - 1,
        {           // idx = talked-to actor - 128 (a resident). Not done: ours has no residents (and no city work
            // byte 0); msg is left as it was
            Read16();
            BwFlex(Read16());
            break;
        }
        case 0x1D7: // (buffer) (Black 0x021b69d9): the Feeling Check records to the word buffer. Ours has none
            BwFlex(Read16());   // (0x1D6 gives 0 records, so the scripts don't get here)
            break;
        case 0x1DC: // (a, b) (Black 0x021d0085 -> 0x021cfc4c): a < 233 a save write (0x021cfc80), else Unity Tower's
            BwFlex(Read16());   // visitor country (0x0200e878). Not done: ours has no Unity Tower visitors
            BwFlex(Read16());
            break;
        case 0x1DF: // (a, b (raw), -> v) (Black 0x021d00b9 -> 0x021cfd08): Unity Tower visitor data. Not done (no
            BwFlex(Read16());   // visitors): v is left as it was
            Read16();
            Read16();
            break;
        case 0x1E0: // (mode, -> a, -> b, -> result) (Black 0x02166a01): the country-select app (event 0x02166854)
            BwFlex(Read16());   // writes them. Not done: ours has no such app; they're left as they were
            Read16();
            Read16();
            Read16();
            break;
        case 0x1F2: // (Black 0x021cc6fd, overlay 21): a Pass Power's effect (event 0x021f5340). Ours has no Pass
            break;  // Powers (0x1F1: none), so the scripts don't get here

        // --- the Battle Test (global 10430; its work gamedata x1c +0x6A4, see 0x1F9). It needs a test
        // downloaded over Wi-Fi into extra save block 5, which ours never has
        case 0x1FC: // (a, b, -> result) (Black 0x0216a471): starts the test's battles (event 0x02168bf0; regs 20 / 21
            BwFlex(Read16());   // doubles). Not done: result is left as it was
            BwFlex(Read16());
            Read16();
            break;
        case 0x1FD: // (i, -> objcode) (Black 0x0216a4cd -> 0x021d0ac0): opponent i's look (work +0x130 set: 0x021d0b58,
            BwFlex(Read16());   // else a random trainer 0x021d0ae4). Not done: objcode is left as it was
            Read16();
            break;
        case 0x1FE: // (a, actor) (Black 0x0216a511): a test battle (event 0x021680c8). Not done
            BwFlex(Read16());
            BwFlex(Read16());
            break;
        case 0x1FF: // (Black 0x0216a561 -> 0x02168cf4): the test's next step (event from work +0x12C .. +0x130). Not done
            break;
        case 0x200: // (v) (Black 0x0216a595): work +0x130 = v. Nothing of ours reads it
            BwFlex(Read16());
            break;
        case 0x203: // (-> result) (Black 0x0216a635): downloads a test over Wi-Fi (event 0x021d0be4). Not done: ours
            Read16();   // has no Wi-Fi; result is left as it was
            break;
        case 0x204: // (-> a, -> b) (Black 0x0216a675 -> 0x021d0db0): the test's score and rank. Not done
            Read16();
            Read16();
            break;
        case 0x205: // (-> state) (Black 0x0216a6b5): work +0x150, which 0x1F9 (0x021d09d0) sets from extra save block
            BwVarSet(Read16(), 0);   // 5: 0 when it holds no valid test (0x0200e5a0), as ours never does
            break;
        case 0x206: // (mode) (Black 0x0216a6ed): saves / sends the result (event 0x021d0fe8). Not done
            BwFlex(Read16());
            break;
        case 0x207: // (a, b) (Black 0x0216a72d): the results app (event 0x02168e5c). Not done
            BwFlex(Read16());
            BwFlex(Read16());
            break;
        case 0x208: // (-> v) (Black 0x0216a775 -> 0x021d1028): save block 0x0200e8f8 bytes 0 and 20 (a test's records):
            BwVarSet(Read16(), 0);   // both 3, byte 0 only 1, byte 20 only 2, neither 0. Ours records none: 0
            break;

        // --- Castelia's text entry (zone 42)
        case 0x218: // (-> result) (Black 0x021b4e59): the text-entry app for save block 52's strings (event
        case 0x219: // (Black 0x021b4e9d) 0x021cd2a4, kind 5 / 6); 1 = entered. Not done: ours keeps no such strings;
            Read16();   // result is left as it was
            break;

        // --- Meloetta's scene (zone 53) and Zorua's picture (zone 47)
        case 0x225: // (actor, height, ticks) (Black 0x0216a7a1): the actor's y goes from where it is to height << 15
        {           // (height * 8 units) over `ticks` ticks, evenly; the script waits
            u16 actor = BwFlex(Read16()), h = BwFlex(Read16()), ticks = BwFlex(Read16());
            u8 id = LocalIdOf(actor);
            if (id != sBwFloatLocalId)
                sBwFloatHeight = 0;
            sBwFloatLocalId = id;
            sBwFloatKind = 0;
            sBwFloatFrom = sBwFloatHeight;
            sBwFloatTo = h * 8;
            sBwFloatTick = 0;
            sBwFloatTicks = ticks;
            if (ticks == 0 || sVm.immediate)
            {
                sBwFloatHeight = sBwFloatTo;
                BwFloatApply();
                break;
            }
            sVm.waitFrames = 0;
            sVm.wait = BW_WAIT_E_FLOAT;
            return TRUE;
        }
        case 0x226: // (actor) (Black 0x0216a885): circles the actor round where it is, 270 ticks (see BwCircleAt);
        {           // the script waits
            u8 id = LocalIdOf(BwFlex(Read16()));
            if (id != sBwFloatLocalId)
                sBwFloatHeight = 0;
            sBwFloatLocalId = id;
            sBwFloatKind = 1;
            sBwFloatTick = 0;
            if (sVm.immediate)
                break;
            sVm.waitFrames = 0;
            sVm.wait = BW_WAIT_E_FLOAT;
            return TRUE;
        }
        case 0x227: // (species, form, gender, shiny) (Black 0x021d2525): a window at tile (10, 3), 12 x 13, with the
        {           // Pokémon's picture, until A or B, then it closes. unverified: form / gender / shiny (ours shows
            // the plain picture)
            u16 species = BwFlex(Read16());
            BwFlex(Read16());
            BwFlex(Read16());
            BwFlex(Read16());
            if (sVm.immediate || !ScriptMenu_ShowPokemonPic(Species(species), 10, 3))
                break;
            sVm.wait = BW_WAIT_E_PIC;
            return TRUE;
        }

        // --- the Entralink's Pokémon (global 10480). Ours has no Entralink encounters: no actor has a Pokémon
        case 0x22A: // (mode) (Black 0x0216ae11): mode 1 with fieldsys byte 0x1CF == 4: a map change to zone 0x117;
            BwFlex(Read16());   // mode != 9: 0x021665f0; then event 0x0216b3a8. Not done
            break;
        case 0x22B: // (mode, -> v) (Black 0x0216ad71): 0 the wireless state (0x021767a0) == 4, 1 fieldsys byte 0x1CF
            BwFlex(Read16());   // == 0, 2 it == 4, 3 / 4 bits of var 0x8011's actor's Pokémon (0x0216aee8). Not
            Read16();           // done (ours has no wireless state or byte 0x1CF): v is left as it was
            break;
        case 0x22C: // (actor, -> v) (Black 0x0216accd): v = 0x0216628c(..) of the actor's Pokémon, 0 when it has none
            BwFlex(Read16());   // (0x0216aed0): ours never has one: 0
            BwVarSet(Read16(), 0);
            break;
        case 0x22D: // (actor, buffer) (Black 0x0216ad1d): word buffer = the actor's Pokémon's species. None in ours
            BwFlex(Read16());
            BwFlex(Read16());
            break;
        case 0x22E: // (Black 0x0216ac41): Entralink bookkeeping. Not done
            break;
        case 0x22F: // (actor, -> result) (Black 0x0216abd9): the battle with the actor's Pokémon (an event). Not done
            BwFlex(Read16());
            Read16();
            break;
        case 0x230: // (actor) (Black 0x0216ac91): takes the actor's Pokémon out of the save. None in ours
            BwFlex(Read16());
            break;

        // --- odds and ends
        case 0x235: // (-> v) (Black 0x021b73b9): from save block 0x02008b14 (+8, +12): 10 when 0x021b7390 says 1, else
            Read16();   // byte (+12 % 10) of 0x021d99de (9 1 3 5 4 2 6 8 0 7). Not done (0x021b7390 not read): v is
            break;      // left as it was
        case 0x23D: // (a, -> msg) (Black 0x021d2b55): a message id from the party's first Pokémon, the date, a
            BwFlex(Read16());   // random pick (table 0x021dd774) and records. Not done: msg is left as it was
            Read16();
            break;
        case 0x240: // (item) (Black 0x021c81f9): a field effect for some key items (table 0x021daae0, 17 of them),
            BwFlex(Read16());   // through 0x021c1cb0 as 0x19F. Like ours of 0x19F: nothing is shown
            break;
        case 0x259: // (frames) (Black 0x021aee79 -> event 0x02029a74): the music fades out over `frames` (sound
        {           // command 2) and the event ends at once: the script doesn't wait. N's Castle, before the ending
            u16 frames = Read16();
            FadeOutBGM(frames / 16 ? (frames / 16 > 255 ? 255 : frames / 16) : 1);   // 16 steps of `speed` frames
            break;
        }
        case 0x25A: // (zone, line, front, side, dir) (Black 0x021b0001): a map change (0x02184de8) to a rail place of
        {           // `zone` (0x021bb3e8 -> 0x021b7c58: line, kind 1, front, side less half the line's width, as
            // PlayerSetRailPos 0x7C). Liberty Garden's boat to Castelia. Ours warps to the zone, then this
            // command runs again on the new map and puts the player on the rail. unverified: the map of the
            // zone we warp to (BwSetZoneWarp with x = line, z = front)
            struct BwFrame *f = Top();
            u16 zone = Read16(), line = Read16(), front = Read16(), side = Read16(), dir = Read16();
            if (sBwRailWarpZone == zone && sVm.zone == zone)
            {
                sBwRailWarpZone = 0xFFFF;
                BwRail_SetObjectRailPos(&gObjectEvents[gPlayerAvatar.objectEventId], line, front, side);
                break;
            }
            sBwWarpDir = dir;
            if (BwMapChange(zone, line, front))
            {
                sBwRailWarpZone = zone;
                f->pc -= 10 + 2;    // this command again, on the new map
                return TRUE;
            }
            sBwWarpDir = 0xFFFF;
            break;
        }
        case 0x25B: // (back, a, b, c) (Black 0x021b1ded): moves the player's model by (a, b, c), negated when `back`
            BwFlex(Read16());   // (0x021c78dc / 0x021c6de0); the elevators (global 2100). Not done: ours has no
            BwFlex(Read16());   // such offset
            BwFlex(Read16());
            BwFlex(Read16());
            break;
#endif
