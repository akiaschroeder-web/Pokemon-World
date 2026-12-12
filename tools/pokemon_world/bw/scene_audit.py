"""Pokémon World: checks where Black's / Black 2's scenes put the player and people on our maps.

Replays every zone script on every branch it can take (bw/scripts.py decoding; branches on the
player's spot or facing are worked out, others are both followed, up to MAX_PATHS per script), with
the player starting where the scene starts (a step trigger's tiles, or beside the person talked to),
people where the zone's entities put them, and the moves of bw/movement.py (the table the game uses).
It reports what our engine (src/bw_script.c) would do differently from Black:

  actor missing      a person the scene moves isn't among our map's actors (LocalIdOf finds nothing,
                     so they don't move): not converted (rail, map's limit) or made by another scene
  start tile         a person's tile in our map.json isn't the one Black's entities give
  blocked / outside  a step, placement or walk ends on a blocked tile or off our maps of the zone
                     (a hint, not proof: Black lets scenes walk through furniture now and then)
  camera             a scene camera move (EVCamera MoveTo) aiming off our maps of the zone, or more
                     than 12 tiles from the player
  move table         a movement code whose action of ours moves a different number of tiles

PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/scene_audit.py [b2|black] [out.txt]
(Black 2's ROM from ~/roms/b2; Black's from PW_BLACK_ROM.)
"""

import collections
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
os.chdir(REPO)

import import_bw as I        # noqa: E402
from bw import scripts       # noqa: E402
import movement              # noqa: E402

PLAYER, COMPANION = 0xFF, 0xFE
NPCS = {}             # the zone being replayed: its people (entities)
MAX_PATHS = 24
DELTA = {0: (0, -1), 1: (0, 1), 2: (-1, 0), 3: (1, 0)}     # Black: up, down, left, right
# metatiles of ours that a scene may walk onto though they're marked blocked (import_bw METATILES)
WALK_ON = {7, 8, 9, 10, 11, 22, 23, 24, 25}                  # doors, arrow warps, stairs
u16 = lambda b, o: b[o] | b[o + 1] << 8


# --- our side: maps, their tiles and actors

def c_rows(text, name):
    k = text.index(name)
    return text[text.index('{', k) + 1:text.index('\n};', k)]


def load_ours(b2):
    t = open('src/data/%s_vm_tables.h' % ('b2' if b2 else 'bw')).read()
    p = 'sB2' if b2 else 'sBw'
    zone_maps = collections.defaultdict(list)
    for m in re.finditer(r'\{\s*(\d+),\s*(MAP_\w+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}', c_rows(t, p + 'ZoneMaps[] =')):
        zone_maps[int(m.group(1))].append((m.group(2),) + tuple(int(m.group(i)) for i in range(3, 7)))
    lists = {m.group(1): {int(a): int(b) for a, b in re.findall(r'\{(\d+), (\d+)\}', m.group(2))}
             for m in re.finditer(r'static const u8 (\w+)\[\]\[2\] = \{(.*?)\};', t)}
    actors = {}
    for m in re.finditer(r'\{\s*(MAP_\w+),\s*(\w+),\s*\d+\s*\}', c_rows(t, p + 'MapActors[] =')):
        actors[m.group(1)] = lists.get(m.group(2), {})
    layouts = {l['id']: l for l in json.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}
    maps = {}
    for f in glob.glob('data/maps/Unova%s_*/map.json' % ('2' if b2 else '')):
        m = json.load(open(f))
        lay = layouts.get(m['layout'])
        if not lay:
            continue
        raw = open(lay['blockdata_filepath'], 'rb').read()
        w, h = lay['width'], lay['height']
        grid = [[u16(raw, 2 * (y * w + x)) for x in range(w)] for y in range(h)]
        maps[m['id']] = {'grid': grid, 'w': w, 'h': h, 'objects': m.get('object_events', []), 'name': m['name']}
    return zone_maps, actors, maps


class Zone:
    """One of Black's zones as our maps cut it."""
    def __init__(self, zid, rects, maps):
        self.id, self.rects, self.maps = zid, rects, maps

    def map_at(self, x, z):
        for r in self.rects:
            if r[1] <= x < r[1] + r[3] and r[2] <= z < r[2] + r[4]:
                return r
        return None

    def tile(self, x, z):
        """'ok', 'blocked', 'water' or None (off our maps of the zone)."""
        r = self.map_at(x, z)
        if not r or r[0] not in self.maps:
            return None
        v = self.maps[r[0]]['grid'][z - r[2]][x - r[1]]
        if (v >> 10) & 3 and (v & 0x3FF) not in WALK_ON:
            return 'blocked'
        if (v >> 12) == 1:
            return 'water'
        return 'ok'


# --- Black's side: entities

def entities(rom, z):
    e = rom.narc('a/1/2/5')[z.entities]
    nf, nn, nw, nt = e[4], e[5], e[6], e[7]
    npcs = {}
    for i in range(nn):
        r = e[8 + 0x14 * nf + 0x24 * i:8 + 0x14 * nf + 0x24 * (i + 1)]
        uid, obj, move, evtype, flag, scrid, face = struct.unpack_from('<7H', r, 0)
        rail = struct.unpack_from('<I', r, 0x18)[0]
        npcs[uid] = {'x': u16(r, 0x1C), 'z': u16(r, 0x1E), 'script': scrid, 'rail': bool(rail), 'face': face}
    trig = []
    o = 8 + 0x14 * nf + 0x24 * nn + 0x14 * nw
    for i in range(nt):
        r = e[o + 0x16 * i:o + 0x16 * (i + 1)]
        scrid, ref, work, typ, rail = struct.unpack_from('<4Hh', r, 0)
        x, zz, w, h = struct.unpack_from('<hhHH', r, 10)
        if not rail:
            trig.append({'script': scrid, 'x': x, 'z': zz, 'w': w, 'h': h, 'type': typ})
    return npcs, trig


# --- replaying a script

class State:
    __slots__ = ('pc', 'calls', 'stack', 'cmp', 'vars', 'pos', 'face', 'made', 'steps', 'skipped')

    def copy(self):
        s = State()
        s.pc, s.calls, s.stack, s.cmp = self.pc, list(self.calls), list(self.stack), self.cmp
        s.vars, s.pos, s.face, s.made, s.steps = dict(self.vars), dict(self.pos), self.face, set(self.made), self.steps
        s.skipped = dict(self.skipped)
        return s


def is_var(v):
    return 0x4000 <= v < 0x8000 or 0x8000 <= v < 0x8100


def val(s, v):
    """A VALUE parameter: a variable's content (None: unknown) or the constant."""
    return s.vars.get(v) if is_var(v) else v


def cond_true(cond, s):
    table = [(1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (0, 1, 1), (1, 0, 1)]
    if cond == 0xFF:
        v = s.stack.pop() if s.stack else None
        return None if v is None else v != 1
    if s.cmp is None or cond >= 6:
        return None
    return table[cond][s.cmp] == 1


def compare(a, b):
    if a is None or b is None:
        return None
    return 0 if a < b else 1 if a == b else 2


def stack_cmp(c, a, b):
    if a is None or b is None:
        return None
    return int({0: a < b, 1: a == b, 2: a > b, 3: a <= b, 4: a >= b, 5: a != b,
                6: a == 1 or b == 1, 7: a == 1 and b == 1}.get(c, False))


def decode_at(d, pc):
    dec = scripts.decode(d, pc)
    if dec is None:
        return None
    op, types = dec
    p, args = pc + 2, []
    for t in types:
        k = scripts.SIZES[t]
        if p + k > len(d):
            return None
        args.append(d[p] if k == 1 else struct.unpack_from('<H' if t != 'fx16' else '<h', d, p)[0] if k == 2
                    else struct.unpack_from('<i', d, p)[0])
        p += k
    return op, types, args, p


def move_list(d, at):
    out = []
    while 0 <= at <= len(d) - 4 and len(out) < 64:
        code, count = struct.unpack_from('<HH', d, at)
        at += 4
        if code == 0xFE:
            break
        out.append((code, count))
    return out


def replay(d, start, s0, report, zone, actors_here, b2):
    """Follows every branch from start with state s0; report(kind, detail, s) for each finding."""
    todo, paths = [s0], 0
    s0.pc = start
    while todo and paths < MAX_PATHS:
        s = todo.pop()
        paths += 1
        while s.steps < 1500:
            s.steps += 1
            dec = decode_at(d, s.pc)
            if dec is None:
                break
            op, types, a, nxt = dec
            s.pc = nxt
            if op in (0x02, 0x1D):
                break
            if op == 0x05:
                if not s.calls:
                    break
                s.pc = s.calls.pop()
                continue
            if op == 0x1E:
                s.pc = nxt + a[-1]
                continue
            if op == 0x04:
                s.calls.append(nxt)
                s.pc = nxt + a[-1]
                continue
            if op in (0x1F, 0x20):
                c = cond_true(a[0], s)
                tgt = nxt + a[-1]
                if c is None:
                    if len(todo) + paths < MAX_PATHS:
                        t = s.copy()
                        if op == 0x20:
                            t.calls.append(nxt)
                        t.pc = tgt
                        todo.append(t)
                    continue
                if c:
                    if op == 0x20:
                        s.calls.append(nxt)
                    s.pc = tgt
                continue
            if op == 0x08:
                s.stack.append(a[0])
            elif op == 0x09:
                s.stack.append(val(s, a[0]))
            elif op == 0x0A:
                s.vars[a[0]] = s.stack.pop() if s.stack else None
            elif op == 0x0B:
                s.stack and s.stack.pop()
            elif op in (0x0C, 0x0D, 0x0E, 0x0F):
                y = s.stack.pop() if s.stack else None
                x = s.stack.pop() if s.stack else None
                r = None if x is None or y is None else (x + y if op == 0x0C else x - y if op == 0x0D else x * y if op == 0x0E else (x // y if y else 0))
                s.stack.append(r)
            elif op == 0x10:
                s.stack.append(None)
            elif op == 0x11:
                y = s.stack.pop() if s.stack else None
                x = s.stack.pop() if s.stack else None
                s.stack.append(stack_cmp(a[0], x, y))
            elif op == 0x19:
                s.cmp = compare(s.vars.get(a[0]), a[1])
            elif op == 0x1A:
                s.cmp = compare(s.vars.get(a[0]), s.vars.get(a[1]))
            elif op == 0x28:
                s.vars[a[0]] = a[1]
            elif op == 0x29:
                s.vars[a[0]] = s.vars.get(a[1])
            elif op == 0x68:                               # PlayerGetGPos -> x, z
                p = s.pos.get(PLAYER)
                s.vars[a[0]], s.vars[a[1]] = (p if p else (None, None))
            elif op == 0x67:                               # ActorGetGPos actor -> x, z
                p = s.pos.get(val(s, a[0]))
                s.vars[a[1]], s.vars[a[2]] = (p if p else (None, None))
            elif op == 0x6E:                               # PlayerGetDir -> dir
                s.vars[a[0]] = s.face
            elif op == 0x69:                               # ActorNew x, z, dir, actor, obj, move
                x, z, act = val(s, a[0]), val(s, a[1]), val(s, a[3])
                if act is not None:
                    s.made.add(act)
                    if x is not None and z is not None:
                        s.pos[act] = (x, z)
                        check_tile(report, zone, 'placed', act, (x, z), s)
                    else:
                        s.pos.pop(act, None)
            elif op in (0x6D, 0x7B, 0x247):                # ActorSetGPos / JumpToGPos (actor, x, y, z) / (actor, x, z, dir)
                act = val(s, a[0])
                x, z = (val(s, a[1]), val(s, a[3])) if op != 0x247 else (val(s, a[1]), val(s, a[2]))
                if act is None:
                    continue
                need_actor(report, act, s, actors_here)
                if x is None or z is None:
                    s.pos.pop(act, None)
                else:
                    s.pos[act] = (x, z)
                    check_tile(report, zone, 'placed', act, (x, z), s)
            elif op == 0x64:                               # ActorCmdExec actor, list
                act = val(s, a[0])
                if act is None:
                    continue
                need_actor(report, act, s, actors_here)
                if act not in s.pos:
                    continue
                p, face = s.pos[act], (s.face if act == PLAYER else 1)
                for code, count in move_list(d, nxt + a[-1]):
                    visited, p, face = movement.step(code, count, p, face)
                    for t in visited:
                        check_tile(report, zone, 'walks', act, t, s)
                s.pos[act] = p
                if act == PLAYER:
                    s.face = face
            elif b2 and op == 0x10000 + 0x24F:             # Black 2: the actor walks to x, z
                act, x, z = val(s, a[0]), val(s, a[1]), val(s, a[2])
                if act is not None:
                    need_actor(report, act, s, actors_here)
                    if x is not None and z is not None:
                        s.pos[act] = (x, z)
                        check_tile(report, zone, 'walks to', act, (x, z), s)
            elif op == 0x143:                              # EVCamera MoveTo: pitch, yaw, distance, x, y, z (fx32), frames
                x, z = val(s, a[3]), val(s, a[5])
                if x is not None and z is not None:
                    t = (round(x / 65536.0), round(z / 65536.0))   # fx32 units, 16 to a tile
                    p = s.pos.get(PLAYER)
                    if zone.tile(*t) is None:
                        report('camera', 'looks at %s, off our maps of the zone' % (t,), s)
                    elif p and max(abs(t[0] - p[0]), abs(t[1] - p[1])) > 12:
                        report('camera', 'looks at %s, %d tiles from the player at %s' % (t, max(abs(t[0] - p[0]), abs(t[1] - p[1])), p), s)
            elif op == 0x241:                              # companions walk with you (Cheren 250, Bianca 240)
                s.made.add(val(s, a[0]))
            else:
                if op >= 0x10000:                          # Black 2's own / area commands: which actors they name
                    for v in a:
                        if isinstance(v, int) and 0 < v < 0x100:
                            s.skipped.setdefault(v, op - 0x10000)
                # anything else that writes a variable: unknown from here on
                for t, v in zip(types, a):
                    if t == 'ref ushort' or (op >= 0x10000 and isinstance(v, int) and 0x8000 <= v < 0x8100):
                        s.vars[v] = None
                if op == 0x47:                             # YesNoWin
                    s.vars[a[0]] = None
    return paths


def need_actor(report, act, s, actors_here):
    # (Black's Cheren 250 and Bianca 240 walk with you out of Nuvema: bw_script.c's companions)
    if act in (PLAYER, COMPANION, 240, 250) or act in s.made or actors_here is None:
        return
    if act not in actors_here:
        n = NPCS.get(act)
        why = (('made by Black 2\'s command 0x%X' % s.skipped[act]) if n is None and act in s.skipped else
               'not one of the zone\'s people, not made in this script (an earlier scene\'s?)' if n is None else
               'a rail person not converted' if n['rail'] else 'not converted')
        report('actor missing', 'actor %d (%s)' % (act, why), s)


def check_tile(report, zone, what, act, t, s):
    k = zone.tile(*t)
    if k is None:
        report('outside', '%s %s %s' % (who(act), what, t), s)
    elif k == 'blocked':
        report('blocked', '%s %s %s' % (who(act), what, t), s)


def who(act):
    return 'player' if act == PLAYER else 'actor %d' % act


# --- the move table

TILES_OF = [(r'JUMP_2_', 2), (r'JUMP_IN_PLACE|IN_PLACE|FACE_', 0), (r'JUMP_', 1), (r'WALK|SLIDE|RUN|BW_SLIDE', 1)]


def check_move_table():
    out = []
    for code in range(0x100):
        kind, action, d, tiles, _ = movement.describe(code)
        if kind != 'move' or not action:
            continue
        ours = next((n for pat, n in TILES_OF if re.search(pat, action)), None)
        if ours is not None and ours != tiles:
            out.append('code 0x%02X: Black %d tile(s), ours %s = %d' % (code, tiles, action, ours))
    return out


# --- main

def main():
    game = sys.argv[1] if len(sys.argv) > 1 else 'b2'
    b2 = game == 'b2'
    path = glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0] if b2 else os.environ['PW_BLACK_ROM']
    rom = I.Rom(path)
    I.apply_game_names()
    zone_maps, actors, maps = load_ours(b2)
    places = [I.text_plain(x) for x in I.decode_text(rom.narc('a/0/0/2')[I.PLACE_NAMES])]
    nz = len(rom.narc('a/0/1/2')[0]) // 0x30
    narc = rom.narc('a/0/5/7')
    found = collections.defaultdict(lambda: collections.defaultdict(set))   # kind -> (place, zone, sid) -> details
    starts = []
    stats = collections.Counter()
    for zid in range(nz):
        if zid not in zone_maps:
            continue
        Z = I.Zone(rom, zid)
        place = places[Z.place] if Z.place < len(places) else '?'
        zone = Zone(zid, zone_maps[zid], maps)
        npcs, trig = entities(rom, Z)
        NPCS.clear()
        NPCS.update(npcs)
        # people's start tiles in our maps
        for uid, n in npcs.items():
            if n['rail']:
                continue
            r = zone.map_at(n['x'], n['z'])
            if not r:
                continue
            ids = actors.get(r[0], {})
            if uid not in ids:
                starts.append('%s (zone %d): actor %d at %s isn\'t on our map %s' % (place, zid, uid, (n['x'], n['z']), r[0]))
                continue
            objs = maps.get(r[0], {}).get('objects', [])
            k = ids[uid] - 1
            if 0 <= k < len(objs):
                ox, oy = objs[k]['x'] + r[1], objs[k]['y'] + r[2]
                if (ox, oy) != (n['x'], n['z']):
                    starts.append('%s (zone %d): actor %d starts at %s, ours %s' % (place, zid, uid, (n['x'], n['z']), (ox, oy)))
        if len(zone.rects) > 1:
            stats['split zones'] += 1
        scripts.set_zone(zid)
        try:
            d = narc[Z.scripts]
            es = scripts.entries(d)
        except Exception:
            continue
        # people any of the zone's scripts makes (ActorNew): another scene may move them later (our
        # dynamic actors stay until the map is left: Aspertia's 251, made by script 29, walked by 30)
        zone_made = set()
        for e in es:
            try:
                for op, a in scripts.every_instruction(d, [e]):
                    if op == 0x69 and len(a) > 3 and not is_var(a[3]):
                        zone_made.add(a[3])
            except Exception:
                pass
        if len(es) > 3000:
            continue
        # where each script starts the player
        begin = collections.defaultdict(list)
        for t in trig:
            tiles = [(t['x'] + i, t['z'] + j) for j in range(max(t['h'], 0)) for i in range(max(t['w'], 0))]
            if len(tiles) > 4:
                tiles = [tiles[0], tiles[len(tiles) // 3], tiles[2 * len(tiles) // 3], tiles[-1]]
            begin[t['script']] += [(p, 1) for p in tiles]
        for uid, n in npcs.items():
            if n['rail'] or not n['script']:
                continue
            for dirn, (dx, dz) in DELTA.items():      # the player beside them, facing them
                p = (n['x'] - dx, n['z'] - dz)
                if zone.tile(*p) == 'ok':
                    begin[n['script']].append((p, dirn))
        for sid in range(1, len(es) + 1):
            starts_here = begin.get(sid) or [(None, 1)]
            for p, facing in starts_here:
                s = State()
                s.calls, s.stack, s.cmp, s.vars, s.made, s.steps, s.skipped = [], [], None, {}, set(zone_made), 0, {}
                s.pos = {uid: (n['x'], n['z']) for uid, n in npcs.items() if not n['rail']}
                s.face = facing
                # the zone's people on any of our maps of it: one on another map is brought over
                # (bw_script.c's BorrowActor)
                here = {}
                for r in zone.rects:
                    here.update(actors.get(r[0], {}))
                if p:
                    s.pos[PLAYER] = p

                def report(kind, detail, st, sid=sid):
                    found[kind][(place, zid, sid)].add(detail)
                try:
                    stats['paths'] += replay(d, es[sid - 1], s, report, zone, here, b2)
                except Exception as ex:
                    stats['errors'] += 1
            stats['scripts'] += 1
    lines = ['Scene audit (%s): %d scripts, %d paths replayed, %d zones split over several of our maps' %
             (game, stats['scripts'], stats['paths'], stats['split zones']), '']
    mt = check_move_table()
    lines.append('== move table: %d codes move a different distance' % len(mt))
    lines += ['  ' + l for l in mt]
    lines.append('== start tile: %d people start elsewhere on our maps, or aren\'t on them' % len(starts))
    lines += ['  ' + l for l in starts]
    for kind in ('actor missing', 'camera', 'outside', 'blocked'):
        d = found.get(kind, {})
        lines.append('== %s: %d scripts' % (kind, len(d)))
        for (place, zid, sid), det in sorted(d.items()):
            det = sorted(det)
            lines.append('  %s (zone %d) script %d: %s%s' % (place, zid, sid, '; '.join(det[:4]), ' +%d' % (len(det) - 4) if len(det) > 4 else ''))
    out = sys.argv[2] if len(sys.argv) > 2 else 'build/scene_audit_%s.txt' % game
    open(out, 'w').write('\n'.join(lines) + '\n')
    print('\n'.join(l for l in lines if not l.startswith('  ')))


if __name__ == '__main__':
    main()
