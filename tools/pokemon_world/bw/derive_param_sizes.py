"""Pokémon World: derive the parameters of every Pokémon Black script command from Black's own code.

Black's script command table (overlay 10, 0x0217062C; its length, 0x261, is the word at 0x021705D8)
holds one Thumb handler per opcode, called as handler(VM *vm /*r0*/, ScriptCtx *ctx /*r1*/). A
handler takes its parameters from the script through vm->pc (vm+20) with:
  READ16 0x02011330 (u16, 2 bytes)     READ32 0x0201134C (s32, 4 bytes)
  VALUE  0x02159B10 (u16, 2 bytes)     VARREF 0x02159AE8 (u16, 2 bytes)
  inline reads: ldr rX,[vm,#20] ... add rX,#n ... str rX,[vm,#20] (n bytes, normally 1)
This walks every path of every handler (and of every function it hands the VM pointer to, and of
the wait callback it installs with 0x020113D0) with a small abstract interpreter that tracks which
registers and stack slots hold the VM pointer, and records the reads in order. Where paths read
different amounts, all of them are reported; anything the walk can't follow (the VM pointer passed
to ARM code or through an unknown pointer, an unresolved callee, a write of vm->pc that isn't a
read) is reported as a note.

Writes tools/pokemon_world/bw/bw_param_reads.json (used by param_sizes.py):
  {"0x3": {"handler": "0x02159261", "reads": [["READ16", ...], ...], "notes": [...]}, ...}
  where "reads" lists each distinct read sequence (one per group of paths).

python3 tools/pokemon_world/bw/derive_param_sizes.py [--rom ROM] [--op 0x1A8 ...] [--quiet]
python3 tools/pokemon_world/bw/derive_param_sizes.py --validate   (decode every zone and global script
    with src/data/bw_param_sizes.h as it is, with the command list alone, and with param_sizes.py;
    counts instructions, stops on an opcode outside Black's table and runs off a script's end)
The code image is cached in /tmp/bw_derive_code.pkl.
"""

import argparse
import json
import os
import pickle
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.expanduser('~/pylib'))
ROM = '/mnt/d/Games/DS Files/roms/nds/Pokemon - Black Version (USA, Europe) (NDSi Enhanced).nds'
OUT = os.path.join(HERE, 'bw_param_reads.json')

CMD_TABLE = 0x0217062C
CMD_COUNT = 0x021705D8
READERS = {0x02011330: ('READ16', 2), 0x0201134C: ('READ32', 4), 0x02159B10: ('VALUE', 2),
           0x02159AE8: ('VARREF', 2)}
SET_WAIT = 0x020113D0          # VM set wait callback (vm, callback)
# VM control helpers that set vm->pc themselves (jump, call, return, end): they read nothing
VM_CONTROL = {0x020113B0: 'jump', 0x020113B4: 'call', 0x020113C4: 'return', 0x02011290: 'end'}
SIZE = {'READ16': 2, 'READ32': 4, 'VALUE': 2, 'VARREF': 2, 'BYTE': 1}
FIELD_OVS = (10, 21)           # loaded with the script VM; a handler outside them names its own overlay
PC_OFF = 20                    # vm->pc's offset in the VM

# Black 2 (--game b2): the same VM code with a bigger VM struct (vm->pc at +32). Its table is in overlay 12
# (755 entries; the count is the word 0x54 before it, as in Black) and overlay 36 is its field overlay
# (Black's 21). The helpers were found by matching Black's handlers to Black 2's (bw_b2_match.json)
# and comparing the functions they call.
B2 = {
    'CMD_TABLE': 0x0216B538, 'CMD_COUNT': 0x0216B4E4,
    'READERS': {0x020159E8: ('READ16', 2), 0x02015A04: ('READ32', 4), 0x02154910: ('VALUE', 2),
                0x021548E8: ('VARREF', 2)},
    'SET_WAIT': 0x02015A88,
    'VM_CONTROL': {0x02015A68: 'jump', 0x02015A6C: 'call', 0x02015A7C: 'return', 0x02015924: 'end'},
    'FIELD_OVS': (12, 36), 'PC_OFF': 32,
    'OUT': os.path.join(HERE, 'b2_param_reads.json'),
}
# Black 2's area commands: opcodes from 1000 come from one of these sets, picked by zone (overlay 12,
# 0x02154948: the set whose zone list has the zone; the VM keeps the set's table at vm+0xC, its count at
# +0x10 and 1000 at +0x14, 0x0202592C's dispatch). 20-byte records: table, zone list (u16), zone count,
# overlay, second overlay (-1 none). Set 0 is "none". A set's table ends at 0xFFFFFFFF (its count,
# 0x02154a24); a 0 inside it is a command with no handler (the PWT's 1021).
B2_EXT_SETS = 0x0216C1AC
B2_EXT_OUT = os.path.join(HERE, 'b2_ext_param_reads.json')


def derive_b2_ext(rom_path):
    """{set: {'zones': [...], 'overlays': [...], 'ops': {op: entry}}} for Black 2's area command sets."""
    code = Code(rom_path)
    out = {}
    i = 1
    while True:
        rec = [code.u32(B2_EXT_SETS + 20 * i + 4 * j) for j in range(5)]
        if rec[0] is None or not 0x02000000 <= rec[0] < 0x02400000:
            break
        ovs = [rec[3]] + ([rec[4]] if rec[4] != 0xFFFFFFFF else [])
        zones = [code.u16(rec[1] + 2 * j) for j in range(rec[2])]
        code.use(None, ovs[::-1])   # the second overlay first: it may cover part of the first
        ops = {}
        a = rec[0]
        while True:
            h = code.u32(a)
            if h is None or h == 0xFFFFFFFF:
                break
            if h == 0:
                ops[1000 + len(ops)] = {'handler': '0x00000000', 'notes': ['no handler'], 'reads': [[]]}
                a += 4
                continue
            if not (h & 1) or not code.mapped(h & ~1):
                # in another overlay than the set's (set 6 shares set 7's table, whose last commands
                # are overlay 57's): not this set's to run
                ops[1000 + len(ops)] = {'handler': '0x%08X' % h, 'notes': ['not in its overlays'], 'reads': [[]]}
                a += 4
                if len(ops) > 200:
                    break
                continue
            w = Walker(code)
            notes = set()
            seqs = w.summarize(h & ~1, (0,), notes)
            ops[1000 + len(ops)] = {'handler': '0x%08X' % h, 'notes': sorted(notes),
                                    'reads': sorted([list(x) for x in seqs], key=lambda x: (sum(size(y) for y in x), x))}
            a += 4
        out[i] = {'table': '0x%08X' % rec[0], 'zones': zones, 'overlays': ovs, 'ops': ops}
        i += 1
    return out
GAME = 'bw'
MAX_READS = 24
MAX_STATES = 100000


# ---------------------------------------------------------------- code image

class Code:
    def __init__(self, rom_path):
        cache = '/tmp/%s_derive_code.pkl' % GAME
        if os.path.exists(cache):
            c = pickle.load(open(cache, 'rb'))
        else:
            import ndspy.rom
            import ndspy.codeCompression
            rom = ndspy.rom.NintendoDSRom.fromFile(rom_path)
            a9 = bytes(rom.arm9)
            try:
                a9 = ndspy.codeCompression.decompress(a9)
            except Exception:
                pass
            c = {'arm9': (rom.arm9RamAddress, a9),
                 'ovs': {k: (ov.ramAddress, bytes(ov.data)) for k, ov in rom.loadArm9Overlays().items()}}
            pickle.dump(c, open(cache, 'wb'))
        self.arm9 = c['arm9']
        self.ovs = c['ovs']
        self.base = [self.arm9] + [self.ovs[k] for k in FIELD_OVS]
        self.segs = list(self.base)

    def use(self, extra_ov, more=()):
        self.segs = ([self.ovs[extra_ov]] if extra_ov is not None else []) + [self.ovs[k] for k in more] + self.base

    def mapped(self, a, n=2):
        return any(b <= a and a + n <= b + len(d) for b, d in self.segs)

    def mem(self, a, n):
        for b, d in self.segs:
            if b <= a and a + n <= b + len(d):
                return d[a - b:a - b + n]
        return None

    def u16(self, a):
        m = self.mem(a, 2)
        return None if m is None else struct.unpack('<H', m)[0]

    def u32(self, a):
        m = self.mem(a, 4)
        return None if m is None else struct.unpack('<I', m)[0]

    def handler_overlay(self, a):
        """None if a is in ARM9 or the field overlays, else the one overlay with a function (push) at a."""
        if any(b <= a < b + len(d) for b, d in self.base):
            return None
        hits = []
        for k, (b, d) in sorted(self.ovs.items()):
            if b <= a < b + len(d) - 1 and struct.unpack_from('<H', d, a - b)[0] >> 9 == 0x5A:
                hits.append(k)
        return hits[0] if len(hits) == 1 else ('ambiguous', tuple(hits))


# ---------------------------------------------------------------- abstract interpreter
# values: None (unknown), ('VM',), ('PC', k) = vm->pc + k, ('C', v) constant, ('SP', off) = stack address

VM = ('VM',)


def keep(v):
    """The part of a value worth telling paths apart by: the VM pointer, vm->pc offsets, stack
    addresses, code/data addresses (callbacks) and the constants 0 and 1 (wait callbacks' results)."""
    if v is None or v[0] != 'C':
        return v
    x = v[1]
    if x in (0, 1) or (x is not None and 0x02000000 <= x < 0x02400000):
        return v
    return None


def widen(v):
    return v if v == VM or v == ('LR',) or (v and v[0] == 'PC') else None


def s_ext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


class Walker:
    def __init__(self, code):
        self.code = code
        self.memo = {}
        self.active = set()

    def summarize(self, fn, vmregs, notes, depth=0):
        """Distinct read sequences (tuples of reader names) over all paths of the function at fn when
        the registers in vmregs hold the VM pointer."""
        return set(r for r, _ in self.outcomes(fn, vmregs, notes, depth))

    def outcomes(self, fn, vmregs, notes, depth=0):
        """{(read sequence, r0 at return)} over all paths of fn."""
        key = (fn, vmregs)
        if key in self.memo:
            seqs, n = self.memo[key]
            notes.update(n)
            return seqs
        if key in self.active or depth > 12:
            notes.add('recursion at %08x: assumed no reads' % fn)
            return {((), None)}
        if not self.code.mapped(fn):
            notes.add('VM passed to unmapped function %08x' % fn)
            return {((), None)}
        self.active.add(key)
        mine = set()
        seqs = self._walk(fn, vmregs, mine, depth)
        self.active.discard(key)
        self.memo[key] = (seqs, frozenset(mine))
        notes.update(mine)
        return seqs

    def _walk(self, fn, vmregs, notes, depth):
        c = self.code
        regs = [None] * 16
        for r in vmregs:
            regs[r] = VM
        start = (fn, tuple(regs), 0, (), ())
        todo, seen, results, visits = [start], set(), set(), {}
        while todo:
            st = todo.pop()
            visits[st[0]] = visits.get(st[0], 0) + 1
            if visits[st[0]] > 48:
                # a loop that keeps changing pointers or counters: forget everything but the VM
                # pointer, vm->pc offsets and the return address so its states converge
                st = (st[0], tuple(widen(v) for v in st[1]), st[2],
                      tuple((k, v) for k, v in st[3] if widen(v) is not None), st[4])
            if st in seen:
                continue
            seen.add(st)
            if len(seen) > MAX_STATES:
                notes.add('%08x: too many paths, walk cut short' % fn)
                break
            pc, regs, sp, stack, reads = st
            regs = list(regs)
            stack = dict(stack)
            if len(reads) > MAX_READS:
                notes.add('%08x: unbounded reads (loop?)' % fn)
                continue
            for nxt in self._step(pc, regs, sp, stack, reads, notes, depth, fn):
                if nxt[0] == 'ret':
                    results.add((nxt[1], nxt[2]))
                else:
                    todo.append(nxt)
        return results or {((), None)}

    def _state(self, pc, regs, sp, stack, reads):
        # only VM-ish values matter for slots; keep the key small
        regs = [keep(v) for v in regs]
        stack = {k: keep(v) for k, v in stack.items()}
        return (pc, tuple(regs), sp, tuple(sorted((k, v) for k, v in stack.items() if v is not None)), reads)

    def _call(self, tgt, regs, sp, stack, reads, notes, depth, where):
        """Outcomes [(reads)] of calling tgt with the current registers."""
        if tgt in VM_CONTROL:
            return [reads]
        if tgt in READERS:
            name, _ = READERS[tgt]
            if regs[0] != VM:
                if VM in regs[:4]:
                    notes.add('%08x: %s called with the VM pointer not in r0' % (where, name))
                return [reads]
            return [reads + (name,)]
        vmregs = tuple(i for i in range(4) if regs[i] == VM)
        if tgt == SET_WAIT and regs[0] == VM:
            cb = regs[1]
            if cb and cb[0] == 'C':
                # the VM calls the callback every frame until it returns nonzero: reads on a path
                # that returns 0 would repeat, the reads on the finishing paths are the parameters
                outs = self.outcomes(cb[1] & ~1, (0,), notes, depth + 1)
                done = set(r for r, ret in outs if ret != ('C', 0))
                for r, ret in outs:
                    if ret == ('C', 0) and r:
                        notes.add('wait callback %08x reads %s on a path that keeps waiting' % (cb[1], r))
                if not done:
                    done = {()}
                if done != {()}:
                    notes.add('wait callback %08x reads %s when it finishes' % (cb[1], sorted(done)))
                return [reads + s for s in done]
            notes.add('%08x: wait callback not a constant' % where)
            return [reads]
        sp_ptrs = [regs[i] for i in range(4) if regs[i] and regs[i][0] == 'SP']
        if sp_ptrs and any(v == VM for v in stack.values()):
            lo = min(p[1] for p in sp_ptrs)
            if any(v == VM and k >= lo for k, v in stack.items()):
                notes.add('%08x: stack struct holding the VM pointer passed to %08x' % (where, tgt))
        if not vmregs:
            return [reads]
        sub = self.summarize(tgt, vmregs, notes, depth + 1)
        return [reads + s for s in sub]

    def _step(self, pc, regs, sp, stack, reads, notes, depth, fn):
        """Run straight-line code from pc until a branch/return; yield next states or ('ret', reads)."""
        c = self.code
        steps = 0
        while True:
            steps += 1
            if steps > 4000:
                notes.add('%08x: runaway block at %08x' % (fn, pc))
                return
            h = c.u16(pc)
            if h is None:
                notes.add('%08x: ran into unmapped code at %08x' % (fn, pc))
                return
            top = h >> 13
            # BL / BLX
            if h >> 11 == 0x1E:
                h2 = c.u16(pc + 2)
                off = s_ext((h & 0x7FF) << 12, 23)
                tgt = pc + 4 + off + ((h2 & 0x7FF) << 1)
                if h2 >> 11 == 0x1F:
                    outs = self._call(tgt, regs, sp, stack, reads, notes, depth, pc)
                elif h2 >> 11 == 0x1D:
                    tgt &= ~3
                    if VM in regs[:4]:
                        notes.add('%08x: VM pointer passed to ARM code %08x (not followed)' % (pc, tgt))
                    outs = [reads]
                else:
                    notes.add('%08x: odd BL pair' % pc)
                    return
                for i in (0, 1, 2, 3, 12, 14):
                    regs[i] = None
                pc += 4
                if len(outs) == 1:
                    reads = outs[0]
                    continue
                for o in outs:
                    yield self._state(pc, regs, sp, stack, o)
                return
            if h >> 11 < 3:                     # lsl/lsr/asr imm
                rd, rs, imm, op = h & 7, h >> 3 & 7, h >> 6 & 31, h >> 11
                regs[rd] = regs[rs] if op == 0 and imm == 0 else None
            elif h >> 11 == 3:                  # add/sub reg/imm3
                rd, rs, v = h & 7, h >> 3 & 7, h >> 6 & 7
                imm, sub = h >> 10 & 1, h >> 9 & 1
                x = regs[rs]
                if imm and x and x[0] in ('PC', 'C', 'SP'):
                    regs[rd] = (x[0], x[1] - v if sub else x[1] + v)
                elif imm and v == 0:
                    regs[rd] = x
                else:
                    regs[rd] = None
            elif top == 1:                      # mov/cmp/add/sub imm8
                op, rd, v = h >> 11 & 3, h >> 8 & 7, h & 0xFF
                x = regs[rd]
                if op == 0:
                    regs[rd] = ('C', v)
                elif op == 1:
                    pass
                elif x and x[0] in ('PC', 'C', 'SP'):
                    regs[rd] = (x[0], x[1] + v if op == 2 else x[1] - v)
                else:
                    regs[rd] = None
            elif h >> 10 == 0x10:               # ALU
                op, rd = h >> 6 & 15, h & 7
                if op not in (8, 10, 11):
                    regs[rd] = None
            elif h >> 10 == 0x11:               # hi-reg ops / bx
                op = h >> 8 & 3
                rd = (h & 7) | (h >> 4 & 8)
                rs = h >> 3 & 15
                if op == 3:
                    if h >> 7 & 1:              # blx reg
                        x = regs[rs]
                        if x and x[0] == 'C':
                            outs = self._call(x[1] & ~1, regs, sp, stack, reads, notes, depth, pc)
                        else:
                            if VM in regs[:4]:
                                notes.add('%08x: VM pointer passed to an indirect call (not followed)' % pc)
                            outs = [reads]
                        for i in (0, 1, 2, 3, 12, 14):
                            regs[i] = None
                        pc += 2
                        if len(outs) == 1:
                            reads = outs[0]
                            continue
                        for o in outs:
                            yield self._state(pc, regs, sp, stack, o)
                        return
                    if rs == 14 or regs[rs] == ('LR',):
                        yield ('ret', reads, keep(regs[0]))
                        return
                    x = regs[rs]
                    if x and x[0] == 'C':       # tail call through a register
                        for o in self._call(x[1] & ~1, regs, sp, stack, reads, notes, depth, pc):
                            yield ('ret', o, None)
                        return
                    if VM in regs[:4]:
                        notes.add('%08x: bx to unknown register with the VM pointer live' % pc)
                    yield ('ret', reads, keep(regs[0]))
                    return
                if op == 0:                     # add
                    if rd == 15:                # switch: add pc, rX
                        for t in self._switch(pc, notes):
                            yield self._state(t, regs, sp, stack, reads)
                        return
                    if rd == 13:
                        notes.add('%08x: add sp, reg' % pc)
                    regs[rd] = None
                elif op == 2:                   # mov
                    if rd == 15:
                        if regs[rs] == ('LR',) or rs == 14:
                            yield ('ret', reads, keep(regs[0]))
                        else:
                            notes.add('%08x: mov pc, reg' % pc)
                            yield ('ret', reads, keep(regs[0]))
                        return
                    regs[rd] = regs[rs] if rs != 15 else ('C', pc + 4)
            elif h >> 11 == 9:                  # ldr rd, =lit
                regs[h >> 8 & 7] = ('C', c.u32((pc + 4 & ~3) + (h & 0xFF) * 4))
            elif h >> 12 == 5:                  # ld/st register offset
                rd = h & 7
                op = h >> 10 & 3
                l = op != 0 if h >> 9 & 1 else op >= 2   # strh | ldsb ldrh ldsh ; str strb | ldr ldrb
                if l:
                    regs[rd] = None
                elif regs[rd] == VM:
                    notes.add('%08x: VM pointer stored to memory (reg offset)' % pc)
            elif top == 3 or h >> 12 == 8:      # ld/st immediate offset
                if top == 3:
                    b, l = h >> 12 & 1, h >> 11 & 1
                    off = (h >> 6 & 31) * (1 if b else 4)
                    word = not b
                else:
                    l, off, word = h >> 11 & 1, (h >> 6 & 31) * 2, False
                rd, rb = h & 7, h >> 3 & 7
                base = regs[rb]
                if l:
                    if base == VM and off == PC_OFF and word:
                        regs[rd] = ('PC', 0)
                    elif base and base[0] == 'SP' and word:
                        regs[rd] = stack.get(base[1] + off)
                    else:
                        regs[rd] = None
                else:
                    val = regs[rd]
                    if base == VM and off == PC_OFF and word:
                        if val and val[0] == 'PC':
                            if val[1] > 0:
                                reads = reads + (('BYTE',) * val[1] if val[1] == 1 else ('INLINE%d' % val[1],))
                            elif val[1] < 0:
                                notes.add('%08x: vm->pc moved back %d' % (pc, -val[1]))
                            # vm->pc has moved: every copy of it is now relative to the new pc
                            k = val[1]
                            for i in range(16):
                                if regs[i] and regs[i][0] == 'PC':
                                    regs[i] = ('PC', regs[i][1] - k)
                            for a in list(stack):
                                if stack[a] and stack[a][0] == 'PC':
                                    stack[a] = ('PC', stack[a][1] - k)
                        else:
                            notes.add('%08x: vm->pc set (jump)' % pc)
                    elif base and base[0] == 'SP' and word:
                        stack[base[1] + off] = val
                    elif val == VM:
                        notes.add('%08x: VM pointer stored to memory' % pc)
            elif h >> 12 == 9:                  # ldr/str [sp,#imm]
                rd, off = h >> 8 & 7, (h & 0xFF) * 4
                if h >> 11 & 1:
                    regs[rd] = stack.get(sp + off)
                else:
                    stack[sp + off] = regs[rd]
            elif h >> 12 == 10:                 # add rd, sp/pc, #imm
                rd, v = h >> 8 & 7, (h & 0xFF) * 4
                regs[rd] = ('SP', sp + v) if h >> 11 & 1 else ('C', (pc + 4 & ~3) + v)
            elif h >> 8 == 0xB0:                # add/sub sp
                v = (h & 0x7F) * 4
                sp += -v if h >> 7 & 1 else v
            elif h >> 12 == 11 and h >> 9 & 3 == 2:   # push/pop
                lst = [i for i in range(8) if h >> i & 1]
                if h >> 11 & 1:                 # pop
                    for i in lst:
                        regs[i] = stack.get(sp)
                        sp += 4
                    if h >> 8 & 1:
                        yield ('ret', reads, keep(regs[0]))
                        return
                else:
                    if h >> 8 & 1:
                        lst = lst + [14]
                    sp -= 4 * len(lst)
                    for k, i in enumerate(lst):
                        stack[sp + 4 * k] = regs[i] if i != 14 else ('LR',)
            elif h >> 12 == 12:                 # ldmia / stmia
                rb = h >> 8 & 7
                lst = [i for i in range(8) if h >> i & 1]
                if h >> 11 & 1:
                    for i in lst:
                        regs[i] = None
                else:
                    if any(regs[i] == VM for i in lst):
                        notes.add('%08x: VM pointer stored to memory (stmia)' % pc)
                regs[rb] = None
            elif h >> 12 == 13:                 # conditional branch / swi
                cnd = h >> 8 & 15
                if cnd != 15:
                    tgt = pc + 4 + s_ext(h & 0xFF, 8) * 2
                    yield self._state(tgt, regs, sp, stack, reads)
            elif h >> 11 == 0x1C:               # b
                pc = pc + 4 + s_ext(h & 0x7FF, 11) * 2
                yield self._state(pc, regs, sp, stack, reads)
                return
            else:
                notes.add('%08x: unknown instruction %04x' % (pc, h))
                return
            if regs[15] is not None:
                regs[15] = None
            pc += 2
            if steps % 64 == 0:                 # long straight runs: hand back as a state (loop guard)
                yield self._state(pc, regs, sp, stack, reads)
                return

    def _switch(self, pc, notes):
        """Targets of MWCC's Thumb switch: [cmp rX,#n; bhi;] add rY,rX,rX; add rY,pc; ldrh rY,[rY,#6];
        lsl/asr #16; add pc,rY; then a table of s16 offsets from pc+4. The entry count comes from the
        cmp/bhi bound when it is right there; otherwise (range checks done with other compares) the
        table is read until an entry can't be an offset or the table runs into the first case."""
        c = self.code
        tab, base = pc + 2, pc + 4
        h = c.u16(pc - 10)
        n = None
        if h is not None and h >> 9 == 0x0C and (h >> 3 & 7) == (h >> 6 & 7):
            idx = h >> 3 & 7
            hb, hc = c.u16(pc - 12), c.u16(pc - 14)
            if hb is not None and hb >> 8 == 0xD8 and hc is not None and hc >> 11 == 5 and (hc >> 8 & 7) == idx:
                n = (hc & 0xFF) + 1
        if n is not None:
            return [base + s_ext(c.u16(tab + 2 * i), 16) for i in range(n)]
        out, lim = [], None
        while len(out) < 256:
            e = c.u16(tab + 2 * len(out))
            if e is None:
                break
            e = s_ext(e, 16)
            if e & 1 or e <= 0 or e > 0x2000:
                break
            out.append(base + e)
            lim = min(lim, base + e) if lim else base + e
            if tab + 2 * len(out) >= lim:
                break
        notes.add('%08x: switch bound not a plain cmp; read %d table entries' % (pc, len(out)))
        return out


# ---------------------------------------------------------------- driver

def derive(rom_path=ROM, ops=None):
    code = Code(rom_path)
    count = code.u32(CMD_COUNT)
    out = {}
    votes = {}
    for op in range(count):
        h = code.u32(CMD_TABLE + 4 * op)
        ov = code.handler_overlay(h & ~1) if h else None
        if isinstance(ov, int):
            votes[ov] = votes.get(ov, 0) + 1
    for op in (ops if ops is not None else range(count)):
        h = code.u32(CMD_TABLE + 4 * op)
        ent = {'handler': '0x%08X' % h, 'reads': [], 'notes': []}
        if not h:
            ent['notes'].append('no handler (null table entry)')
            out[op] = ent
            continue
        ov = code.handler_overlay(h & ~1)
        if isinstance(ov, tuple):
            # several overlays have a function there: take the one the other handlers use most
            best = max(ov[1], key=lambda k: votes.get(k, 0))
            ent['notes'].append('handler overlay ambiguous %s: took %d, which has %d other handlers'
                                % (ov[1], best, votes.get(best, 0)))
            ov = best
        if ov is not None:
            ent['overlay'] = ov
        code.use(ov)
        w = Walker(code)
        notes = set()
        seqs = w.summarize(h & ~1, (0,), notes)
        ent['reads'] = sorted([list(s) for s in seqs], key=lambda s: (sum(size(x) for x in s), s))
        ent['notes'] = sorted(set(ent['notes']) | notes)
        out[op] = ent
    return out


def size(name):
    if name.startswith('INLINE'):
        return int(name[6:])
    return SIZE[name]


def total_sizes(ent):
    return sorted(set(sum(size(x) for x in s) for s in ent['reads']))


def script_files(rom_path=ROM):
    """{label: script file bytes} for every zone and global script file (as audit.py scans them)."""
    import re
    sys.path.insert(0, os.path.dirname(HERE))
    import import_bw as I
    repo = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
    rom = I.Rom(rom_path)
    files = rom.narc('a/0/5/7')
    src = open(os.path.join(repo, 'src/data/bw_vm_tables.h'), encoding='utf-8').read()
    body = src[src.index('sBwGlobalRanges[]'):]
    body = body[:body.index('};')]
    srcs = {}
    for zid in range(len(rom.narc('a/0/1/2')[0]) // 0x30):
        srcs.setdefault(I.Zone(rom, zid).scripts, 'zone %d' % zid)
    for first, last, f, _t in re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\}', body):
        srcs.setdefault(int(f), 'global %s-%s' % (first, last))
    return {label: files[f] for f, label in srcs.items() if f < len(files)}


def decode_check(files, sizes, count=0x261):
    """Decode every script on every branch with sizes {op: [param sizes]}. Returns (instructions,
    bad opcode stops [(label, pc, op)], ran off the end [(label, pc, op)])."""
    total, badop, overrun = 0, [], []
    for label, d in files.items():
        starts, pos = [], 0
        while pos + 4 <= len(d) and struct.unpack_from('<H', d, pos)[0] != 0xFD13:
            starts.append(pos + 4 + struct.unpack_from('<i', d, pos)[0])
            pos += 4
        todo, seen = list(starts), set()
        while todo:
            pc = todo.pop()
            while 0 <= pc < len(d) - 1 and pc not in seen:
                seen.add(pc)
                op = struct.unpack_from('<H', d, pc)[0]
                if op >= count or op not in sizes:
                    badop.append((label, pc, op))
                    break
                p = pc + 2 + sum(sizes[op])
                if p > len(d):
                    overrun.append((label, pc, op))
                    break
                total += 1
                if op in (0x02, 0x05, 0x1D):
                    break
                if op in (0x1E, 0x04, 0x1F, 0x20):
                    rel = struct.unpack_from('<i', d, p - 4)[0]
                    if op == 0x1E:
                        pc = p + rel
                        continue
                    todo.append(p + rel)
                pc = p
    return total, badop, overrun


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--rom', default=ROM)
    ap.add_argument('--game', default='bw', choices=('bw', 'b2'))
    ap.add_argument('--op', nargs='*')
    ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--ext', action='store_true', help="Black 2's area command sets (opcodes 1000 on)")
    ap.add_argument('--validate', action='store_true',
                    help='decode every Black script with the current table and with param_sizes.py')
    a = ap.parse_args()
    if a.game == 'b2':
        global GAME
        GAME = 'b2'
        globals().update(B2)
    if a.ext:
        res = derive_b2_ext(a.rom)
        for k, st in res.items():
            print('set %d table %s overlays %s zones %d ops %d' % (k, st['table'], st['overlays'], len(st['zones']), len(st['ops'])))
            for op, ent in st['ops'].items():
                ts = total_sizes(ent)
                if len(ts) != 1 or ent['notes']:
                    print('   %d %s sizes %s %s' % (op, ent['handler'], ts, ent['notes'][:2]))
        json.dump({str(k): v for k, v in res.items()}, open(B2_EXT_OUT, 'w'), indent=1)
        print('wrote', B2_EXT_OUT)
        return
    if a.validate:
        import param_sizes as P
        files = script_files(a.rom)
        import re
        repo = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
        hdr = open(os.path.join(repo, 'src/data/bw_param_sizes.h')).read()
        in_header = {int(o, 16): [int(x) for x in v.split(',')][:-1]
                     for o, v in re.findall(r'\[0x([0-9A-F]+)\] = \{([0-9, ]+)\}', hdr)}
        tables = [('src/data/bw_param_sizes.h as it is', in_header),
                  ('bw_script_commands.json alone', P.param_types(fixes=False, derived=False)),
                  ('param_sizes.py now', P.param_types())]
        for name, types in tables:
            sz = {op: [t if isinstance(t, int) else P.SIZES[t] for t in ts] for op, ts in types.items()}
            n, bad, over = decode_check(files, sz)
            print('%-42s instructions %6d  bad opcode %4d  off the end %3d' % (name, n, len(bad), len(over)))
        return
    ops = [int(x, 16) for x in a.op] if a.op else None
    res = derive(a.rom, ops)
    for op, ent in sorted(res.items()):
        ts = total_sizes(ent)
        flag = '' if len(ts) == 1 and not ent['notes'] else '  <--'
        if not a.quiet or flag:
            print('%03X %s sizes %s reads %s%s' % (op, ent['handler'], ts,
                                                   ' | '.join(','.join(s) or '-' for s in ent['reads']), flag))
            for n in ent['notes']:
                print('      note: ' + n)
    if ops is None:
        json.dump({'0x%X' % op: ent for op, ent in sorted(res.items())}, open(OUT, 'w'), indent=1)
        print('wrote', OUT)


if __name__ == '__main__':
    main()
