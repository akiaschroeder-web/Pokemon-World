"""Pokémon World: rewrite only the strings of Black's script text in the converted output, without
re-running the whole import (tools/pokemon_world/import_bw.py writes the same strings):
  data/unova_bw.s            gBwText_<file>_<n> (a/0/0/3), gBwCallText_<file>_<n> (a/0/0/2)
                             - bw/vmdata.py, scripts.to_vm_string
  data/unova_trainer_eye.s   BwTrainerMsg_<n> (a/0/0/2 file 189) - bw/trainers.py write_eye_data
Every other line of those files stays as it is. Prints how many strings changed.

PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/regen_text.py [ROM]
"""

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, os.path.expanduser('~/pylib'))
import import_bw as I    # noqa: E402
import scripts           # noqa: E402
import trainers          # noqa: E402

ROM = '/mnt/d/Games/DS Files/roms/nds/Pokemon - Black Version (USA, Europe) (NDSi Enhanced).nds'


def rewrite(path, make):
    src = open(path, encoding='utf-8').read().split('\n')
    changed = 0
    for i in range(len(src) - 1):
        m = re.match(r'^(gBwText|gBwCallText|BwTrainerMsg)_(\d+)(?:_(\d+))?:$', src[i])
        if not m or not src[i + 1].startswith('\t.string "'):
            continue
        new = '\t.string "%s$"' % make(m.group(1), int(m.group(2)), m.group(3) and int(m.group(3)))
        if new != src[i + 1]:
            src[i + 1] = new
            changed += 1
    open(path, 'w', encoding='utf-8').write('\n'.join(src))
    print('%s: %d strings changed' % (path, changed))


def main():
    os.chdir(os.path.join(HERE, '..', '..', '..'))
    rom = I.Rom(sys.argv[1] if len(sys.argv) > 1 else ROM)
    texts, sys_texts, cache = rom.narc('a/0/0/3'), rom.narc('a/0/0/2'), {}

    def lines(narc, n):
        key = (id(narc), n)
        if key not in cache:
            cache[key] = I.decode_text(narc[n])
        return cache[key]

    def vm(kind, n, k):
        return scripts.to_vm_string(lines(texts if kind == 'gBwText' else sys_texts, n)[k])

    def eye(kind, k, _):
        return scripts.to_script_string(trainers.unpack9(lines(sys_texts, 189)[k]), end_wait=True)

    rewrite('data/unova_bw.s', vm)
    rewrite('data/unova_trainer_eye.s', eye)


if __name__ == '__main__':
    main()
