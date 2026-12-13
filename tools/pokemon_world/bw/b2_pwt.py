"""Pokémon World: Black 2's Pokémon World Tournament people and teams, for src/bw_cmds_f.inc.

Black 2's data (the PWT's overlays 55-57 read it through the tournament it runs):
  a/2/5/4  file e = Leaders-tournament trainer e (6 bytes); a/2/5/5 file e: u16 ?, u16 count, u16 set ids;
  a/2/5/6  file s = set s, 16 bytes like the Battle Subway's: u16 species, u16 moves[4], u8 EV flags (HP Atk
           Def Spe SpA SpD), u8 nature, u16 item, u16 form. Files 1-53 are the people 0-52 below (Cheren to
           Volkner), 54 is Red, 59-68 the Type Expert people 58-67 (not used yet).
  a/2/4/8, a/2/4/9, a/2/5/0: the same for the Driftveil Tournament: files 1-5 Cheren, Roxie, Burgh, Elesa and
           Clay, 57 / 58 the first visit's Cheren and Colress, 69-78 its own people 68-77 (X to Destiny).
           File 56 (Hugh) is a placeholder: his first-visit team follows the player's partner (bw_cmds_f.inc).
  a/0/0/2  file 407: 8 lines per person p (8p...): before rounds 1, 2 and the final, the person lost, the
           person won, two after the tournament, the announcer's introduction. a/0/0/3 file 669: names 65-118.
  The people's battle pictures are their trainer classes' (trainers.py B2_PWT_CLASSES); X to Destiny's
  classes aren't known here: ours are Ace Trainers by name.

Writes src/data/b2_pwt.h and data/unova2_pwt.s.
Run: GAME=b2 python3 tools/pokemon_world/bw/b2_pwt.py (reads the Black 2 ROM in ~/roms/b2).
"""
import glob
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
os.environ['GAME'] = 'b2'
import import_bw as I  # noqa: E402
import encounters  # noqa: E402
import scripts  # noqa: E402
import trainers as T  # noqa: E402
import vmdata  # noqa: E402

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
PEOPLE = 126

# person -> Black 2 trainer class (text a/0/0/2 file 485 / the class -> picture table)
CLASS = {0: 115, 1: 116, 2: 113, 3: 112, 4: 117, 5: 114, 6: 118, 7: 119, 8: 38, 9: 10, 10: 12, 11: 11,
         12: 19, 13: 54, 14: 175, 15: 176, 16: 177, 17: 178, 18: 100, 19: 89, 55: 145, 56: 115, 57: 186, 125: 234}
CLASS.update({20 + i: 120 + i for i in range(7)})      # Brock .. Giovanni
CLASS.update({27 + i: 127 + i for i in range(9)})      # Falkner .. Janine
CLASS.update({36 + i: 136 + i for i in range(9)})      # Roxanne .. Juan
CLASS.update({45 + i: 167 + i for i in range(8)})      # Roark .. Volkner
EXTRA_NAMES = {55: 'Hugh', 56: 'Cheren', 57: 'Colress', 68: 'X', 69: 'Makina', 70: 'Fidel', 71: 'Theodora',
               72: 'Allan', 73: 'Jocelyn', 74: 'Dmitri', 75: 'Levina', 76: 'Rylan', 77: 'Destiny'}
GENERIC_FEMALE = {69, 71, 73, 75, 77}
LEADER_TEAMS = {e - 1: e for e in range(1, 54)} | {125: 54}
DRIFT_TEAMS = {0: 1, 1: 2, 2: 3, 3: 4, 4: 5, 56: 57, 57: 58} | {p: p + 1 for p in range(68, 78)}


def u16(b, o):
    return struct.unpack_from('<H', b, o)[0]


def main():
    os.chdir(ROOT)
    rom = I.Rom(glob.glob(os.path.expanduser('~/roms/b2/*.nds'))[0])
    I.apply_game_names()
    vmdata.load_tm_remap(rom)
    item_names = [vmdata.scripts_plain(s) for s in I.decode_text(rom.narc('a/0/0/2')[64])]
    known_items = vmdata.const_names('include/constants/items.h', 'ITEM_')
    dex = encounters.species_names()
    moves = {int(n): m for m, n in re.findall(r'^\s*(MOVE_\w+)\s*=\s*(\d+)\s*,', open('include/constants/moves.h').read(), re.M)}
    moves.setdefault(468, 'MOVE_HONE_CLAWS')

    def item_of(n):
        return vmdata.item_const(item_names[n], known_items) if 0 < n < len(item_names) and item_names[n] else None

    def species_of(n, form):
        if n in encounters.FORMS and form < len(encounters.FORMS[n]):
            return encounters.FORMS[n][form]
        return dex.get(n)

    pics = T.class_pictures(rom)          # also fills T.B2_FEMALE_CLASSES
    female_classes = set(T.B2_FEMALE_CLASSES)
    ace_m, ace_f = (49, 50) if 50 in female_classes else (50, 49)
    for p in range(68, 78):
        CLASS[p] = ace_f if p in GENERIC_FEMALE else ace_m
    names669 = [T.plain(T.unpack9(n)) for n in I.decode_text(rom.narc('a/0/0/3')[669])]
    lines = I.decode_text(rom.narc('a/0/0/2')[407])

    sets_out, bad = [], 0

    def team(trs, ids, sets, e):
        nonlocal bad
        d = ids[e]
        n = u16(d, 2) if len(d) >= 4 else 0
        first = len(sets_out)
        for k in range(n):
            s = sets[u16(d, 4 + 2 * k)]
            sp = species_of(u16(s, 0), u16(s, 14)) if u16(s, 0) else None
            if not sp:
                bad += 1
                continue
            ms = [moves.get(u16(s, 2 + 2 * j), 'MOVE_NONE') if u16(s, 2 + 2 * j) else 'MOVE_NONE' for j in range(4)]
            it = item_of(u16(s, 12)) if u16(s, 12) else None
            sets_out.append('    { %s, { %s }, %s, 0x%02X, %d },\n' % (sp, ', '.join(ms), it or 'ITEM_NONE', s[10], s[11]))
        return first, len(sets_out) - first

    lt, lids, lsets = rom.narc('a/2/5/4'), rom.narc('a/2/5/5'), rom.narc('a/2/5/6')
    dt, dids, dsets = rom.narc('a/2/4/8'), rom.narc('a/2/4/9'), rom.narc('a/2/5/0')
    lteam = {p: team(lt, lids, lsets, e) for p, e in LEADER_TEAMS.items()}
    dteam = {p: team(dt, dids, dsets, e) for p, e in DRIFT_TEAMS.items()}

    asm = ['@ Generated by tools/pokemon_world/bw/b2_pwt.py: the PWT people\'s names and lines\n'
           '@ (Pokémon Black 2\'s a/0/0/2 file 407, a/0/0/3 file 669).\n\t.section .rodata\n']
    decl, rows = [], []
    for p in range(PEOPLE):
        if p not in CLASS:
            rows.append('    [%d] = {0},\n' % p)
            continue
        name = EXTRA_NAMES.get(p) or (names669[118] if p == 125 else names669[65 + p])
        cls = CLASS[p]
        pic = pics[cls] if cls < len(pics) else 0
        asm.append('\t.global gB2PwtName_%d\ngB2PwtName_%d:\n\t.string "%s$"\n' % (p, p, T.safe_name(name)))
        for k in range(8):
            j = 8 * p + k
            txt = scripts.to_script_string(T.unpack9(lines[j])) if j < len(lines) else ''
            if txt == 'UNUSED':   # Black 2's placeholder: no line (bw_cmds_f.inc skips empty ones)
                txt = ''
            asm.append('\t.global gB2PwtLine_%d_%d\ngB2PwtLine_%d_%d:\n\t.string "%s$"\n' % (p, k, p, k, txt))
        decl.append('extern const u8 gB2PwtName_%d[], %s;\n' % (p, ', '.join('gB2PwtLine_%d_%d[]' % (p, k) for k in range(8))))
        lf, lc = lteam.get(p, (0, 0))
        df, dc = dteam.get(p, (0, 0))
        rows.append('    [%d] = { gB2PwtName_%d, { %s }, TRAINER_PIC_B2_%d, %d, %d, %d, %d, %d },   // %s\n'
                    % (p, p, ', '.join('gB2PwtLine_%d_%d' % (p, k) for k in range(8)), pic,
                       cls in female_classes, lf, lc, df, dc, name))
    out = ['// Generated by tools/pokemon_world/bw/b2_pwt.py: Pokémon Black 2\'s Pokémon World Tournament people and\n'
           '// teams (a/2/5/4-6 the Leaders tournaments\', a/2/4/8-a/2/5/0 the Driftveil Tournament\'s), for\n'
           '// src/bw_cmds_f.inc. Do not edit; edit the script and re-run it.\n\n'
           'struct B2PwtSet { u16 species, moves[4], item; u8 evs, nature; };\n'
           'struct B2PwtPerson { const u8 *name, *lines[8]; u16 pic; u8 female; u16 lFirst; u8 lCount; u16 dFirst; u8 dCount; };\n\n'
           '#define B2_PWT_PEOPLE %d\n\n' % PEOPLE,
           'static const struct B2PwtSet sB2PwtSets[] = {\n'] + sets_out + ['};\n\n'] + decl + [
           '\nstatic const struct B2PwtPerson sB2PwtPeople[B2_PWT_PEOPLE] = {\n'] + rows + ['};\n']
    with open('src/data/b2_pwt.h', 'w', encoding='utf-8') as f:
        f.write(''.join(out))
    with open('data/unova2_pwt.s', 'w', encoding='utf-8') as f:
        f.write(''.join(asm))
    print('pwt: %d people, %d sets (%d species not ours)' % (len(CLASS), len(sets_out), bad))


if __name__ == '__main__':
    main()
