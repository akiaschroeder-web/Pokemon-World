"""Pokémon World: Pokémon Black's movement codes (the lists ActorCmdExec runs) -> our movement actions.

Read from Black's ARM9/overlay code, not guessed (scratchpad audit/movement_result.md has every
address). ActorCmdExec (op 0x64, 0x021b1698) hands the list to a task (0x02197d3c / 0x02197dcc) that
sets each code on the actor (0x0216d410: actor+38 = code); every field tick the actor runs
table[code][step] (0x02197f20; table 0x021d5f58, 189 codes). A list entry is u16 code, u16 count:
the code runs count times (count 0 = once, 0x02197e44); 0xFE ends the list.

Black's durations are field ticks. TICK_FRAMES is how many of our 60 Hz frames one tick lasts. It is
NOT established from Black's code: 2 assumes a 30 Hz field (the player's walk, code 0x0C, is 8 ticks
a tile against our 16 frames). Check it in a BW emulator and change it here if wrong.

Directions are Black's 0..3 (north, south, west, east).

write_c() makes src/data/bw_movement.h for src/bw_script.c; step() is what tools/pokemon_world's
scene checker (bw/scenes.py) simulates with, so the game and the check can't disagree.
"""

TICK_FRAMES = 2       # our frames per Black field tick - UNVERIFIED, see the docstring
NEW_ACTIONS = False   # True once the MOVEMENT_ACTION_BW_* actions exist in the engine

DIR_OURS = [1, 0, 2, 3]          # Black N, S, W, E -> our action order (down, up, left, right)
DELTA = [(0, -1), (0, 1), (-1, 0), (1, 0)]


def frames(ticks):
    """Our frames for a Black code that moves/animates for `ticks` ticks (done on tick ticks-1)."""
    return ticks * TICK_FRAMES


def wait_frames(done_tick):
    """Our frames for a Black code that is done on tick `done_tick` (start = tick 0)."""
    return (done_tick + 1) * TICK_FRAMES


# --- Black's facts -------------------------------------------------------------------------------
# 4-direction groups: first code -> (kind, tiles, ticks, extra). Black's direction = code - first.
#   'face': 0x02197f6c, 1 tick.  'walk': 0x02197fc0/0x0219800c (ticks per tile, anim).
#   'inplace': 0x02198318/0x0219834c.  'jump': 0x0219852c/0x02198550 (tiles, ticks, arc).
#   'twalk': 0x02198c08/0x02198c4c, table-speed walk (ticks per tile, anim).
GROUPS = {
    0x00: ('face', 0, 1, None),          # 02197f90..
    0x04: ('walk', 1, 32, 1),            # 02198060.. speed 0x800
    0x08: ('walk', 1, 16, 2),            # 021980b0.. 0x1000
    0x0C: ('walk', 1, 8, 3),             # 02198104.. 0x2000 (the player's own walk)
    0x10: ('walk', 1, 4, 4),             # 0219815c.. 0x4000
    0x14: ('walk', 1, 2, 5),             # 021981ac.. 0x8000
    0x18: ('inplace', 0, 32, 1),         # 02198380..
    0x1C: ('inplace', 0, 16, 2),         # 021983c0..
    0x20: ('inplace', 0, 8, 3),          # 02198400..
    0x24: ('inplace', 0, 4, 4),          # 02198440..
    0x28: ('inplace', 0, 2, 5),          # 02198480..
    0x2C: ('jump', 0, 16, 'low'),        # 0219862c.. arc 0x021d4c44 (6 px), SE 0x55E / 0x67B
    0x30: ('jump', 0, 8, 'low'),         # 021986b8..
    0x34: ('jump', 1, 8, 'high'),        # 02198738.. arc 0x021d4cc4 (12 px)
    0x38: ('jump', 2, 16, 'high'),       # 021987c0..
    0x4C: ('twalk', 1, 6, 6),            # 02198ca4.. table 0x021d4a68 = 2,3,3,2,3,3
    0x54: ('walk', 1, 1, 0),             # 02198208.. (unused by scripts)
    0xA3: ('twalk', 1, 6, 11),           # 02198ce4.. same table, anim 11
    0xA7: ('twalk', 1, 12, 9),           # 02198dec.. table 0x021d4a9c = 1,1,2 x4
}
DELAYS = {0x3C: 1, 0x3D: 2, 0x3E: 4, 0x3F: 8, 0x40: 15, 0x41: 16, 0x42: 32}   # 02198960, ticks
# waits with no movement: code -> tick on which Black's code is done
WAITS = {0x66: 41, 0x68: 41, 0xAB: 23, 0xA2: 13, 0x9A: 20}   # 02199070/088, 02199cc8, 021990a0, 021990b8
EMOTES = {0x4B: 0, 0x67: 0, 0x99: 0, 0x9F: 1, 0xA0: 2, 0xA1: 3}  # 02198b4c(id); icon gone after 37 ticks
EMOTE_DONE_TICK = 37                                            # 7 bounce + 30 hold (0x021bb808)

# --- our actions ---------------------------------------------------------------------------------
WALK = {64: 'MOVEMENT_ACTION_BW_WALK_SLOWER_DOWN', 32: 'MOVEMENT_ACTION_WALK_SLOW_DOWN',
        24: 'MOVEMENT_ACTION_BW_WALK_24_DOWN', 16: 'MOVEMENT_ACTION_WALK_NORMAL_DOWN',
        12: 'MOVEMENT_ACTION_BW_WALK_12_DOWN', 8: 'MOVEMENT_ACTION_WALK_FAST_DOWN',
        4: 'MOVEMENT_ACTION_WALK_FASTER_DOWN', 2: 'MOVEMENT_ACTION_SLIDE_DOWN'}
INPLACE = {64: 'MOVEMENT_ACTION_BW_WALK_IN_PLACE_SLOWER_DOWN', 32: 'MOVEMENT_ACTION_WALK_IN_PLACE_SLOW_DOWN',
           16: 'MOVEMENT_ACTION_WALK_IN_PLACE_NORMAL_DOWN', 8: 'MOVEMENT_ACTION_WALK_IN_PLACE_FAST_DOWN',
           4: 'MOVEMENT_ACTION_WALK_IN_PLACE_FASTER_DOWN'}
# (tiles, frames, arc) -> action; emerald: JUMP_IN_PLACE = high 16 f, JUMP = normal arc 16 f, JUMP_2 = high 32 f
JUMP = {(0, 32, 'low'): 'MOVEMENT_ACTION_BW_JUMP_IN_PLACE_LOW_SLOW_DOWN',
        (0, 16, 'low'): 'MOVEMENT_ACTION_BW_JUMP_IN_PLACE_LOW_DOWN',
        (1, 16, 'high'): 'MOVEMENT_ACTION_BW_JUMP_HIGH_DOWN',
        (2, 32, 'high'): 'MOVEMENT_ACTION_JUMP_2_DOWN'}
# what to use until the BW actions exist: (existing action, its length in frames); the difference is
# padded with a delay so the code still takes Black's time
FALLBACK = {'MOVEMENT_ACTION_BW_WALK_SLOWER_DOWN': ('MOVEMENT_ACTION_WALK_SLOW_DOWN', 32),
            'MOVEMENT_ACTION_BW_WALK_24_DOWN': ('MOVEMENT_ACTION_WALK_NORMAL_DOWN', 16),
            'MOVEMENT_ACTION_BW_WALK_12_DOWN': ('MOVEMENT_ACTION_WALK_FAST_DOWN', 8),
            'MOVEMENT_ACTION_BW_WALK_IN_PLACE_SLOWER_DOWN': ('MOVEMENT_ACTION_WALK_IN_PLACE_SLOW_DOWN', 31),
            'MOVEMENT_ACTION_BW_JUMP_IN_PLACE_LOW_SLOW_DOWN': ('MOVEMENT_ACTION_JUMP_IN_PLACE_DOWN', 16),
            'MOVEMENT_ACTION_BW_JUMP_IN_PLACE_LOW_DOWN': ('MOVEMENT_ACTION_JUMP_IN_PLACE_DOWN', 16),
            'MOVEMENT_ACTION_BW_JUMP_HIGH_DOWN': ('MOVEMENT_ACTION_JUMP_DOWN', 16)}
FIXED_FRAMES = {'MOVEMENT_ACTION_WALK_IN_PLACE_SLOW_DOWN': 31}   # emerald's own length where not 2^n
SINGLE = {0x45: 'MOVEMENT_ACTION_SET_INVISIBLE', 0x46: 'MOVEMENT_ACTION_SET_VISIBLE',    # bit 0x04
          0x47: 'MOVEMENT_ACTION_LOCK_FACING_DIRECTION',                                 # bit 0x08
          0x48: 'MOVEMENT_ACTION_UNLOCK_FACING_DIRECTION'}
# codes with no equivalent yet (sprite-specific animations etc.; see the audit); 49's meaning is unverified
UNMAPPED = {0x49, 0x64, 0xAC, 0xAE, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB8, 0xB9, 0xBB, 0xBC}

K_NONE, K_REPEAT, K_ONCE, K_DELAY, K_ACT_DELAY, K_FACING = 0, 1, 2, 3, 4, 5


def _pick(action, want_frames):
    """(action, padding frames) honouring NEW_ACTIONS."""
    if NEW_ACTIONS or action not in FALLBACK:
        return action, max(0, want_frames - FIXED_FRAMES.get(action, want_frames))
    old, n = FALLBACK[action]
    return old, max(0, want_frames - n)


def describe(code):
    """(kind, action expression or None, Black direction or None, tiles, frames).
    kind: 'none', 'move' (action, then `frames` of delay), 'single', 'delay' (frames), 'facing'
    (action + the actor's current facing, then `frames` of delay)."""
    for first, (kind, tiles, ticks, extra) in GROUPS.items():
        if first <= code < first + 4:
            d = code - first
            if kind == 'face':
                return 'move', 'MOVEMENT_ACTION_FACE_DOWN + %d' % DIR_OURS[d], d, 0, 0
            f = frames(ticks)
            table = {'walk': WALK, 'twalk': WALK, 'inplace': INPLACE}.get(kind)
            action = table[f] if table else JUMP[(tiles, f, extra)]
            action, pad = _pick(action, f)
            return 'move', '%s + %d' % (action, DIR_OURS[d]), d, tiles, pad
    if code == 0xAD:   # 02199d14: 1 tile west in 2 ticks, anim 12, facing unchanged
        return 'move', ('MOVEMENT_ACTION_BW_SLIDE_WEST_KEEP_FACING' if NEW_ACTIONS
                        else 'MOVEMENT_ACTION_WALK_FASTER_LEFT'), 2, 1, 0
    if code == 0x65:   # 02198f68: high hop in place, done on tick 8, keeps facing
        return 'facing', 'MOVEMENT_ACTION_JUMP_IN_PLACE_DOWN', None, 0, wait_frames(8) - 16
    if code in DELAYS:
        return 'delay', None, None, 0, wait_frames(DELAYS[code])
    if code in WAITS:  # exact length; the in-place animation itself needs a new action
        return 'delay', None, None, 0, wait_frames(WAITS[code])
    if code in EMOTES:
        n = wait_frames(EMOTE_DONE_TICK)
        if NEW_ACTIONS:
            return 'move', 'MOVEMENT_ACTION_BW_EMOTE_0 + %d' % EMOTES[code], None, 0, 0
        if EMOTES[code] == 0:   # icon id0's picture is unverified; "!" is the working assumption
            return 'move', 'MOVEMENT_ACTION_EMOTE_EXCLAMATION_MARK', None, 0, n
        return 'delay', None, None, 0, n
    if code in SINGLE:
        return 'single', SINGLE[code], None, 0, 0
    return 'none', None, None, 0, 0


def step(code, count, pos, facing):
    """Simulates one list entry: (tiles visited, new position, new facing)."""
    kind, _, d, tiles, _ = describe(code)
    visited = []
    if kind == 'move' and d is not None:
        if code != 0xAD:           # AD keeps the actor's facing
            facing = d
        for _ in range(max(1, count)):
            for _ in range(tiles):
                pos = (pos[0] + DELTA[d][0], pos[1] + DELTA[d][1])
                visited.append(pos)
    return visited, pos, facing


def write_c(path='src/data/bw_movement.h'):
    rows = []
    for code in range(0x100):
        kind, action, d, _, fr = describe(code)
        k = {'none': K_NONE, 'single': K_ONCE, 'delay': K_DELAY, 'facing': K_FACING,
             'move': K_ACT_DELAY if fr else K_REPEAT}[kind]
        dirv = 0xFF if d is None or code == 0xAD else d
        rows.append('    [0x%02X] = { %d, %s, %d, 0x%02X },\n' % (code, k, action or '0', fr, dirv))
    with open(path, 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/movement.py - edit that script, not this file.\n'
                '// Black movement code -> kind (0 none, 1 action count times, 2 action once, 3 delay of\n'
                '// frames x count, 4 action then delay of frames, count times, 5 action + current facing\n'
                '// then delay of frames), our action, frames, Black direction it faces (0xFF none).\n'
                'struct BwMoveCode { u8 kind; u8 action; u8 frames; u8 dir; };\n'
                'static const struct BwMoveCode sBwMoveCodes[0x100] =\n{\n' + ''.join(rows) + '};\n')
