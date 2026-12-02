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
          0x48: 'MOVEMENT_ACTION_UNLOCK_FACING_DIRECTION',
          # 0x49 / 0x4A (02198b25 / 02198b39) set / clear actor flag 0x10, which stops the actor's model
          # animation (021a000c passes "animate" = 0 to 020507f0 while it is set): our inanimate
          0x49: 'MOVEMENT_ACTION_DISABLE_ANIMATION', 0x4A: 'MOVEMENT_ACTION_RESTORE_ANIMATION'}
# done at once, nothing of ours to show: 0xB4 (02199f31) zeroes the actor's draw offset (+80; ours draws
# none); 0xAC (02199d01) switches the actor to its model's special animation 10 (+42) and goes on - our
# sprites have only the walking frames (bw/sprites.py), so the pose isn't drawn
INSTANT = {0xAC, 0xB4}
WAITS[0xBC] = 95   # 02199f51/02199f95: animation 10 for 95 counts of 0219fcc0 (one a tick, assumed);
                   # for object 221 also SE 0x7E5 / 0x7E6 on its frames 0 / 3 - neither drawn nor played
# --- the actor's special animations 10/11/12 (actor +42, 0x0216d674) ----------------------------------
# Codes that set one, wait until the sprite says it has finished, then (some) go back to 0:
#   0x64 = 10 then 0 (02198e45, 02198ec9); 0xB5 = 10, kept (02198e45, 02198f21); 0xB6 = 11 then 0
#   (02198e61); 0xB8 / 0xB9 = SE 0x7B7 and 10 / 11 then 0 (02198e99 / 02198eb1, the Shadow Triad);
#   0xBB = 12, kept (02198e7d, 02198f21). The wait (02198ec9 / 02198f21) asks the sprite's billboard
#   animation (ARM 0x020508ec, tools: scratchpad arm.py) whether its current command (entry +28) is a
#   control code (0x3FFC end, 0x3FFD goto, 0x3FFE loop, 0x3FFF jump).
# Which animation: the people's draw procs (0x021d770c[registry byte 3]: procs 9 and 19, updates
# 0x0219f355 / 0x0219f3f1) play animation 30 + code (40 / 41 / 42) of the object's set (registry byte
# 9 -> 0x021d7f68[set] = {table, count}, 0x0219d3e4); proc 18 (object 123, 0x0219fd95) plays 1 / 2 / 3.
# An animation is (u16 code, u16 arg) pairs: a frame (code & 0x3FFF) for max(arg, 1) updates
# (0x02050550, one a tick: 0x02189004 after the actors in 0x021885e8), then a control code. So the code
# is done on tick U = the frames' updates + 1 (the update that runs the control code is tick U - 1;
# the wait sees it on tick U). U for every object whose animations 40-42 aren't the default (f0 for one
# update, then jump: U = 2), read from the ROM with scratchpad bbdanim.py / bbdall.py:
SPECIAL_ANIM_TICKS = {     # object -> U for codes 10, 11, 12
    7: (25, 2, 2),         # f12/16 f13/8 end
    78: (19, 2, 2), 85: (19, 2, 2),                   # f2/2 f7/4 f8/6 f7/4 f2/2 jump
    97: (21, 2, 2),        # f3/2 f12/4 f13/4 f12/2 f3/2 f13/4 f3/2
    100: (45, 2, 2),       # f3/10 f12/5 f13/2 f15/10 f14/5 f13/2 f3/10
    103: (49, 37, 28),     # 40: f3/10 f12/5 f13/2 f15/10 f14/10 f13/1 f3/10; 41: f3/4 f16-18/4 x8; 42: f3/10 f21/5 f19/2 f20/10
    123: (41, 41, 33),     # proc 18: its animations 1 / 2 / 3
    134: (57, 2, 2),       # f3/10 f12/8 f13/25 f14/3 f3/10
    182: (7, 7, 2),        # the Shadow Triad: 40 = f14 f13 f12, 41 = f12 f13 f14, 2 updates each
}
SPECIAL_DEFAULT_TICKS = 2
SPECIAL = {0x64: 10, 0xB5: 10, 0xB6: 11, 0xB8: 10, 0xB9: 11, 0xBB: 12}   # code -> animation
# 0xB1 = 10 then 0, 0xB2 = 11 kept, 0xB3 = 12 kept (0219a015/029/03d, then 0219a059 / 0219a07d): their
# wait (0219fe20) only waits for object 123's animation; any other object is done on tick 1
SPECIAL_123 = {0xB1: 10, 0xB2: 11, 0xB3: 12}
# 0xAE (02199d8d, 02199db5): animation 11, then a count of one a tick (0219fc68 returns 1 every tick) to
# 95, then the actor rises 0x2000 a tick until 16 << 15 (64 ticks; on the tick the count reaches 95 it
# already rises): done on tick 94 + 63 = 157. SEs on the way (not played here): 0x7E7 at 95 for any
# object but 211; object 211's animation frames 7/12/17 -> 0x7E5, 10/15/20 -> 0x7E6
AE_DONE_TICK = 157
# The poses: bw/sprites.py puts the three animations in each such object's anim table (anims 20-22) with
# Black's frames and per-frame lengths; src/bw_script.c starts one when the code starts and, for the
# codes that go back to 0, the standing frame when it's over. Code -> (animation slot 0-2, back to 0):
SPECIAL_POSE = {0x64: (0, 1), 0xB5: (0, 0), 0xB6: (1, 1), 0xB8: (0, 1), 0xB9: (1, 1), 0xBB: (2, 0),
                0xB1: (0, 1), 0xB2: (1, 0), 0xB3: (2, 0), 0xAE: (1, 1)}
# Sound effects a code's own steps play on a tick of the code: code -> {object or None: [(tick, SE)]}
#   0xB8 / 0xB9: SE 0x7B7 in their first step (02198e99 / 02198eb1), tick 0
#   0xAE (02199db5): object 211 plays 0x7E5 when its animation 2 (proc 16, 0x0219fb5d: code 11 -> 2)
#   reaches command 7 / 12 / 17 and 0x7E6 at 10 / 15 / 20 (the step sees the index the previous tick's
#   update set, 0x0219fc68 -> 0x02050880 - 1); its animation 2 = f0-f3,f1 x7 ticks, f0 f13 x5, then
#   f8 f9 f10 f11 f7 x5 (a/0/4/8 set 18): command i starts on update 45, 60, 70, 85, 95, 110 -> ticks + 1.
#   Any other object: 0x7E7 on the tick the count reaches 95 (tick 94).
#   0xBC (02199f95): objects 221 / 222 only (0x0219fcc0); its one use (zone 278) is object 162: none.
MOVE_SES = {0xB8: {None: [(0, 0x7B7)]}, 0xB9: {None: [(0, 0x7B7)]},
            0xAE: {211: [(46, 0x7E5), (61, 0x7E6), (71, 0x7E5), (86, 0x7E6), (96, 0x7E5), (111, 0x7E6)],
                   None: [(94, 0x7E7)]}}

K_NONE, K_REPEAT, K_ONCE, K_DELAY, K_ACT_DELAY, K_FACING, K_SPECIAL = 0, 1, 2, 3, 4, 5, 6


def special_frames(code):
    """{object or None (any other): our frames} for a special-animation code."""
    if code in SPECIAL:
        k = SPECIAL[code] - 10
        out = {o: wait_frames(t[k]) for o, t in SPECIAL_ANIM_TICKS.items()}
        out[None] = wait_frames(SPECIAL_DEFAULT_TICKS)
        return out
    if code in SPECIAL_123:
        return {123: wait_frames(SPECIAL_ANIM_TICKS[123][SPECIAL_123[code] - 10]), None: wait_frames(1)}
    if code == 0xAE:
        return {None: wait_frames(AE_DONE_TICK)}
    return None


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
    if code in INSTANT:
        return 'delay', None, None, 0, 0
    sp = special_frames(code)
    if sp:             # Black's time for the actor's object (write_c's sBwSpecialAnims), no pose
        return 'special', None, None, 0, min(255, sp[None])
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
        k = {'none': K_NONE, 'single': K_ONCE, 'delay': K_DELAY, 'facing': K_FACING, 'special': K_SPECIAL,
             'move': K_ACT_DELAY if fr else K_REPEAT}[kind]
        dirv = 0xFF if d is None or code == 0xAD else d
        rows.append('    [0x%02X] = { %d, %s, %d, 0x%02X },\n' % (code, k, action or '0', fr, dirv))
    with open(path, 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/movement.py - edit that script, not this file.\n'
                '// Black movement code -> kind (0 none, 1 action count times, 2 action once, 3 delay of\n'
                '// frames x count, 4 action then delay of frames, count times, 5 action + current facing\n'
                '// then delay of frames, 6 the actor\'s special animation: a delay of sBwSpecialAnims\' frames\n'
                '// for its object), our action, frames, Black direction it faces (0xFF none).\n'
                'struct BwMoveCode { u8 kind; u8 action; u8 frames; u8 dir; };\n'
                'static const struct BwMoveCode sBwMoveCodes[0x100] =\n{\n' + ''.join(rows) + '};\n')
        # kind 6: code, BW object (0xFFFF: any other), frames - Black's time for that object's animation
        sp = []
        for code in range(0x100):
            fr = special_frames(code)
            if fr:
                sp += ['    {0x%02X, %d, %d},\n' % (code, o, n) for o, n in sorted(fr.items(), key=lambda kv: -1 if kv[0] is None else kv[0]) if o is not None and n != fr[None]]
                sp.append('    {0x%02X, 0xFFFF, %d},\n' % (code, fr[None]))
        f.write('\n// Movement codes of kind 6: code, BW object code (0xFFFF: any other), frames (bw/movement.py SPECIAL_*)\n'
                'static const u16 sBwSpecialAnims[][3] =\n{\n' + ''.join(sp) + '};\n')
        f.write('\n// Kind 6 poses: code, animation slot (anims 20 + slot of a sBwPoseObjs sheet), back to standing after\n'
                'static const u8 sBwSpecialPoses[][3] =\n{\n'
                + ''.join('    {0x%02X, %d, %d},\n' % (c, s, b) for c, (s, b) in sorted(SPECIAL_POSE.items())) + '};\n')
        rows = []
        for c, per in sorted(MOVE_SES.items()):
            for o, lst in sorted(per.items(), key=lambda kv: 0xFFFF if kv[0] is None else kv[0]):
                rows += ['    {0x%02X, %s, %d, 0x%03X},\n' % (c, '0xFFFF' if o is None else o, frames(t), se) for t, se in lst]
        f.write('\n// Sounds inside a movement code: code, BW object code (0xFFFF: any object without its own rows),\n'
                '// frame of the code (tick x %d), Black SE (bw/movement.py MOVE_SES)\n'
                'static const u16 sBwMoveSEs[][4] =\n{\n%s};\n' % (TICK_FRAMES, ''.join(rows)))
