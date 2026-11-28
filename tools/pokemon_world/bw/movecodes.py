"""Pokémon World: Pokémon Black's NPC movement codes (zone entities' moveCode) -> our movement types.

Read from Black's own code (USA/Europe ARM9 + overlays):
  0x0216e400  moveCode -> its handler record, table of pointers at 0x021d5e04 (85 codes); a record is
              {u32 kind, init, update, delete, ...}; 0x0216e0e8 (ActorSetMoveCode) swaps them.
  codes 0, 1  init/update 0x0216e465/0x0216e469 do nothing: the NPC stands facing its entity's
              faceDir (0 up, 1 down, 2 left, 3 right).
  look around (update 0x0219a151): init 0x0219a098(obj, set) with set 0 (code 2), 1..8 (codes 6..13),
              9 (code 45), 10 (code 46). The sets are the direction lists at 0x021d50f8 (id, list ->
              directions ending in 9): 0 {up,down,left,right}, 1 {up,left}, 2 {up,right}, 3 {down,left},
              4 {down,right}, 5 {up,down,left}, 6 {up,down,right}, 7 {up,left,right},
              8 {down,left,right}, 9 {up,down}, 10 {left,right}. Each turn waits 16/32/48/64 frames,
              chosen at random (0x021d4fa4).
  wander (update 0x0219a2b9): init 0x0219a290(obj, 12, set, mode): code 3 set 11 {all four},
              code 4 set 12 {up,down}, code 5 set 13 {left,right}, code 67 set 13 mode 2 (walks
              through everything but its range). Each step is checked by 0x021639c0 -> 0x02163c9c: the
              NPC may not end more than areaW (x) / areaH (z) squares from where it started
              (actor +44/+46, the entity's s16 areaW/areaH); -1 means no limit, 0 means it can't move
              on that axis at all (it then only turns).
  face (update 0x0219a54d): init 0x0219a528(obj, dir) with dir 0..3 for codes 14..17: it turns to
              up/down/left/right once and stays.
  spin (update 0x0219a5e1): init 0x0219a5a4(obj, 2 / 3) for codes 18 / 19; the turn order is
              0x021d5024 {up, left, down, right} (code 18: counterclockwise) or 0x021d5038
              {up, right, down, left} (code 19: clockwise).
Codes 20 and up (route walks 0x0219a89d, 0x0219ab69, 0x0219adc9, and the special ones from 48 on)
haven't been read yet: those NPCs stand facing their faceDir, and coverage.py lists them.

Our engine's range is the other way round: 0 means no limit. So a Black range N >= 1 is ours N;
a Black range of 0 on both axes means the NPC never steps (only turns).
"""

FACE = {0: 'MOVEMENT_TYPE_FACE_UP', 1: 'MOVEMENT_TYPE_FACE_DOWN', 2: 'MOVEMENT_TYPE_FACE_LEFT',
        3: 'MOVEMENT_TYPE_FACE_RIGHT'}
LOOK = {2: 'MOVEMENT_TYPE_LOOK_AROUND', 6: 'MOVEMENT_TYPE_FACE_UP_AND_LEFT', 7: 'MOVEMENT_TYPE_FACE_UP_AND_RIGHT',
        8: 'MOVEMENT_TYPE_FACE_DOWN_AND_LEFT', 9: 'MOVEMENT_TYPE_FACE_DOWN_AND_RIGHT',
        10: 'MOVEMENT_TYPE_FACE_DOWN_UP_AND_LEFT', 11: 'MOVEMENT_TYPE_FACE_DOWN_UP_AND_RIGHT',
        12: 'MOVEMENT_TYPE_FACE_UP_LEFT_AND_RIGHT', 13: 'MOVEMENT_TYPE_FACE_DOWN_LEFT_AND_RIGHT',
        45: 'MOVEMENT_TYPE_FACE_DOWN_AND_UP', 46: 'MOVEMENT_TYPE_FACE_LEFT_AND_RIGHT'}
FIXED_FACE = {14: 0, 15: 1, 16: 2, 17: 3}
SPIN = {18: 'MOVEMENT_TYPE_ROTATE_COUNTERCLOCKWISE', 19: 'MOVEMENT_TYPE_ROTATE_CLOCKWISE'}


def convert(code, face, area_w, area_h):
    """-> (movement type, range x, range y, note). note is '' when the conversion is exact as far
    as our engine can show it, else what differs."""
    if code in (0, 1):
        return FACE.get(face, 'MOVEMENT_TYPE_FACE_DOWN'), 0, 0, ''
    if code in LOOK:
        return LOOK[code], 0, 0, 'turn delays: Black 16/32/48/64 frames, ours its own'
    if code in FIXED_FACE:
        return FACE[FIXED_FACE[code]], 0, 0, ''
    if code in SPIN:
        return SPIN[code], 0, 0, 'turn delays not compared'
    if code in (3, 4, 5):
        rx = None if area_w < 0 else area_w
        ry = None if area_h < 0 else area_h
        # an axis it can't move on (range 0): it only turns that way
        can_x = rx != 0 and code in (3, 5)
        can_y = ry != 0 and code in (3, 4)
        ourx = 0 if rx is None else rx
        oury = 0 if ry is None else ry
        if can_x and can_y:
            return 'MOVEMENT_TYPE_WANDER_AROUND', ourx, oury, ''
        if can_x:
            note = '' if code == 5 else 'Black also turns up/down (it may not step that way); ours only left/right'
            return 'MOVEMENT_TYPE_WANDER_LEFT_AND_RIGHT', ourx, 0, note
        if can_y:
            note = '' if code == 4 else 'Black also turns left/right (it may not step that way); ours only up/down'
            return 'MOVEMENT_TYPE_WANDER_UP_AND_DOWN', 0, oury, note
        # range 0 both ways: it never steps, only turns through its directions
        look = {3: 'MOVEMENT_TYPE_LOOK_AROUND', 4: 'MOVEMENT_TYPE_FACE_DOWN_AND_UP',
                5: 'MOVEMENT_TYPE_FACE_LEFT_AND_RIGHT'}[code]
        return look, 0, 0, 'never steps (range 0): turn timing is Black\'s wander timing, ours look-around\'s'
    return FACE.get(face, 'MOVEMENT_TYPE_FACE_DOWN'), 0, 0, 'Black move code %d not read yet: stands facing its direction' % code
