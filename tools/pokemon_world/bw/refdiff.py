"""Pokémon World: compare the script commands our Unova ran with those real Pokémon Black ran.

Black's trace comes from a local reference run of Black (one line per command its field-script VM
dispatches: "<frame> <vm> <op> <next 10 script bytes>"); ours from the web harness with
Web_BwRefTrace on ("[ref] <frame> <op> <next 10 bytes>" lines in the console log). Each command is
reduced to its opcode and its parameters (sizes from bw_param_sizes, as the VM reads them), the two
streams are aligned, and every place they differ is listed with context.

python3 tools/pokemon_world/bw/refdiff.py BLACK_TRACE OUR_LOG [--from OP:ARGS] [--context N]
"""

import difflib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, os.path.expanduser('~/pylib'))
import scripts as S      # noqa: E402

CMDS = S.commands()


def norm(op, hexargs):
    n = sum(S.SIZES[t] for t in CMDS.get(op, []))
    return '%03x %s' % (op, hexargs[:2 * n])


def read_black(path):
    out = []
    for line in open(path):
        p = line.split()
        if len(p) == 4:
            out.append((int(p[0]), norm(int(p[2], 16), p[3])))
    return out


def read_ours(path):
    out = []
    for line in open(path, errors='replace'):
        m = re.search(r'\[ref\] (\d+) ([0-9a-f]+) ([0-9a-f]+)', line)
        if m:
            out.append((int(m.group(1)), norm(int(m.group(2), 16), m.group(3))))
    return out


def main():
    a = sys.argv[1:]
    ctx = 3
    start = None
    if '--context' in a:
        i = a.index('--context'); ctx = int(a[i + 1]); del a[i:i + 2]
    if '--from' in a:
        i = a.index('--from'); start = a[i + 1].replace(':', ' '); del a[i:i + 2]
    black, ours = read_black(a[0]), read_ours(a[1])
    if start:
        black = black[next(i for i, x in enumerate(black) if x[1].startswith(start)):]
        ours = ours[next(i for i, x in enumerate(ours) if x[1].startswith(start)):]
    A, B = [x[1] for x in black], [x[1] for x in ours]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    same = sum(b.size for b in sm.get_matching_blocks())
    print('Black %d commands, ours %d, in step %d (%.1f%%)' % (len(A), len(B), same, 100.0 * same / max(1, len(A))))
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        print('\n--- %s: Black #%d-%d (frame %s), ours #%d-%d (frame %s)' % (
            tag, i1, i2, black[i1][0] if i1 < len(black) else '-', j1, j2, ours[j1][0] if j1 < len(ours) else '-'))
        for k in range(max(0, i1 - ctx), i1):
            print('    =  ' + A[k])
        for k in range(i1, i2):
            print('    B  ' + A[k])
        for k in range(j1, j2):
            print('    O  ' + B[k])


if __name__ == '__main__':
    main()
