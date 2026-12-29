"""Pokémon World: Black's story in order, for a visitor (src/pw_visitor.c, "Visitor story structure").

A visitor lands in the middle of Unova (Mistralton's runway, Anville's station). Black's scenes each wait
on their own work value, and their people stand on the map from the start, so a visitor walked into
scenes from much later in the story (Skyla and Cedric across Mistralton's runway path). Here the story
is a list of chapters, in Black's order; each names the flags that hide its scene's people when the
scene is over (Black's own: the scene sets them). For a visitor, a chapter whose previous chapter isn't
done is dormant: its people aren't there and its scene scripts (walk-on triggers, on-frame scenes)
don't start. When a chapter is done is in its 'done' entry.

The scene scripts of a chapter are found from Black's scripts: every script that sets one of its flags
(the scene ending itself); a script setting flags of several chapters belongs to the latest one. One
that sets none but brings on, moves or lets a chapter's people talk is that chapter's too: left out, it played without them (Cheren in Driftveil, Bianca in the Dreamyard).
People a scene brings on by clearing their flag are away until then in Black as well (its new game sets
the flag), so the lock doesn't hide them: it would take them off the map again whenever the map is loaded
inside the scene (after its battle).

Gym Leaders' own scenes are left out on purpose: a visitor takes the Gyms in any order.

Run: PW_BLACK_ROM=path/to/Black.nds PYTHONPATH=~/pylib python3 tools/pokemon_world/bw/visitor_chapters.py
"""
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
os.environ['GAME'] = 'black'
import import_bw as I  # noqa: E402
from bw import scripts as S  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
OUT = os.path.join(ROOT, 'src', 'data', 'bw_visitor_chapters.h')

# (name, done, Black flags of the scene's people). done: ('flag', f) - a flag only the chapter's last scene
# sets (Black's new game sets many of the people flags up front, hiding them until their scene, so those
# can't say a scene is over), or ('var', v, n) - Black's story value v has reached n.
# Gym Leaders keep their Gyms: a visitor takes the Gyms in any order (the owner's call), so no flag of
# a leader standing in their own Gym is here. The people who block a Gym's door during a scene are.
CHAPTERS = [
    ('Accumula: Team Plasma\'s speech', ('flag', 0x206), [0x20B, 0x20A, 0x20C, 0x20D, 0x210, 0x206, 0x27D]),
    ('the Dreamyard: Team Plasma and Munna', ('var', 0x4094, 4), [0x215, 0x214, 0x2F5]),
    ('Route 3 and Wellspring Cave: the stolen Pokémon', ('flag', 0x23E), [0x23E, 0x23C, 0x205, 0x27B, 0x23D]),
    ('Nacrene and Pinwheel Forest: the Dragon Skull', ('flag', 0x225),
     [0x225, 0x223, 0x232, 0x233, 0x239, 0x288, 0x224, 0x228, 0x227, 0x226, 0x27C]),
    ('Castelia: Team Plasma\'s hideout', ('var', 0x40D9, 2), [0x31F, 0x31C, 0x31D, 0x31E, 0x320, 0x281]),
    ('Route 4 and Nimbasa: N at the Ferris wheel', ('flag', 0x229), [0x229, 0x280, 0x21F, 0x2BB]),
    ('Route 5: Cheren and Alder', ('var', 0x4093, 3), [0x236, 0x237, 0x238]),
    ('Driftveil: the Cold Storage and the Seven Sages', ('var', 0x408F, 3),
     [0x22D, 0x22A, 0x22B, 0x22E, 0x22F, 0x220, 0x221, 0x272, 0x2CC, 0x325, 0x222, 0x230]),
    ('Chargestone Cave: N and the Shadow Triad', ('flag', 0x249), [0x2C2, 0x247, 0x246, 0x248, 0x249, 0x28F, 0x347]),
    ('Mistralton: Skyla, Cedric and Celestial Tower', ('flag', 0x2A4), [0x2A4, 0x245, 0x30C, 0x2AE, 0x324]),
    ('Twist Mountain and Icirrus: Brycen and Cheren', ('flag', 0x2A6),
     [0x292, 0x2AF, 0x23F, 0x240, 0x241, 0x243, 0x242, 0x2A6, 0x2A5]),   # not 0x244: Brycen in his Gym
    ('Dragonspiral Tower: N and Zekrom', ('flag', 0x261),
     [0x265, 0x25A, 0x25B, 0x25D, 0x25E, 0x270, 0x293, 0x261, 0x263, 0x264, 0x2FE]),
    ('Relic Castle: the Light Stone', ('flag', 0x24E), [0x24E, 0x24B, 0x24C, 0x24D, 0x2B0, 0x25C, 0x25F]),
    ('Nacrene: Professor Juniper and the Light Stone', ('flag', 0x2E3), [0x266, 0x2EF, 0x26F, 0x2E3]),
    ('Opelucid: Drayden and Iris', ('flag', 0x26D), [0x26D, 0x26B, 0x26C, 0x26E, 0x2E1]),
]


def main():
    rom = I.Rom(os.environ['PW_BLACK_ROM'])
    narc = rom.narc('a/0/5/7')
    nz = len(rom.narc('a/0/1/2')[0]) // 0x30
    chapter_of = {}
    for c, (_, _, flags) in enumerate(CHAPTERS):
        for f in flags:
            assert f not in chapter_of, hex(f)
            chapter_of[f] = c
    scripts, brought_on = {}, set()
    start = {int(x, 0) for x in re.findall(r'(?<![\w])(0x[0-9A-Fa-f]+|\d+)(?=[,\s])', open(os.path.join(ROOT, 'src', 'data', 'bw_start_flags.h')).read().split('{', 1)[1])}
    entities = rom.narc('a/1/2/5')
    # the commands' parameter that names a person: moved, added, placed, talking
    actor_param = {0x64: 0, 0x6B: 0, 0x6D: 0, 0x3C: 2, 0x48: 3, 0x49: 3}
    for z in range(nz):
        zone = I.Zone(rom, z)
        if zone.scripts >= len(narc):
            continue
        d = narc[zone.scripts]
        try:
            es = S.entries(d)
        except Exception:
            continue
        for n, e in enumerate(es, 1):
            ins = list(S.every_instruction(d, [e]))
            cs = [chapter_of[a[0]] for op, a in ins if op == 0x23 and a[0] in chapter_of]
            brought_on |= {a[0] for op, a in ins if op == 0x24 and a[0] in chapter_of}
            if not cs and zone.chunks:
                flag_of = {}
                ent = entities[zone.entities]
                for i in range(ent[5]):
                    uid, _, _, _, flag = struct.unpack_from('<5H', ent, 8 + 0x14 * ent[4] + 0x24 * i)
                    flag_of[uid] = flag
                used = {flag_of.get(a[actor_param[op]]) for op, a in ins if op in actor_param and len(a) > actor_param[op]}
                cs = [chapter_of[f] for f in used if f in chapter_of]
            if cs:
                scripts[(z, n)] = max(cs)
    with open(OUT, 'w') as f:
        f.write('// Generated by tools/pokemon_world/bw/visitor_chapters.py - edit that script, not this file.\n')
        f.write('// Black\'s story in order, for a visitor: each chapter\'s flags (Black\'s, the first marks it done)\n')
        f.write('// and the scene scripts (zone << 16 | script id) that belong to it.\n\n')
        f.write('#define BW_VISITOR_CHAPTERS %d\n\n' % len(CHAPTERS))
        f.write('static const u16 sBwVisitorChapterFlags[][2] =   // Black flag, chapter\n{\n')
        for fl in sorted(set(chapter_of) - (brought_on & start)):
            f.write('    {0x%03X, %d},\n' % (fl, chapter_of[fl]))
        f.write('};\n\n// done: a Black flag set (value 0), or Black story value at least value\n')
        f.write('static const struct { u16 id, value; } sBwVisitorChapterDone[BW_VISITOR_CHAPTERS] =\n{\n')
        for name, done, _ in CHAPTERS:
            f.write('    {0x%03X, %d},   // %s\n' % (done[1], done[2] if done[0] == 'var' else 0, name))
        f.write('};\n\nstatic const u32 sBwVisitorChapterScripts[][2] =   // zone << 16 | script, chapter\n{\n')
        for (z, n), c in sorted(scripts.items()):
            f.write('    {(%d << 16) | %d, %d},\n' % (z, n, c))
        f.write('};\n')
    print(len(chapter_of), 'flags,', len(scripts), 'scripts ->', OUT)


if __name__ == '__main__':
    main()
