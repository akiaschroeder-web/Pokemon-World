"""Pokémon World: Black's easy chat words that Emerald's easy chat doesn't have, added to Emerald's.

The owner chose Emerald's easy chat, with Black's extra words in it. Black's words are its 13 word
files (arm9 0x0209f7ac: a/0/0/2 files; their counts 0x0209f792; a word id is the running index across
them, & 0x7FF - 0x020248d8). Each word Emerald lacks goes into Emerald's group that matches Black's
category, after Emerald's own words (so saved words keep their ids), and into the alphabetical lists:
  include/constants/easy_chat_unova.h          the new words' EC_WORD_ constants, EC_MAX_WORDS_UNOVA
  src/data/easy_chat/easy_chat_group_*.h       the new words (and every word's alphabetical place)
  src/data/easy_chat/easy_chat_words_by_letter.h
  src/data/bw_easy_chat.h                      Black's word id -> ours (WordSetTrendName, op 0x5A)
Gen 4/5 Pokémon join the POKéMON2 group and Gen 4/5 moves the MOVE 2 group; their ids pass 511, so
EC_MASK_BITS is 10 (include/constants/easy_chat.h). Rerunning gives the same files: what this script
added (the constants in easy_chat_unova.h, lines marked "// Black") is taken out before it adds again.
"""

import os
import re
import struct

GROUP_DIR = 'src/data/easy_chat'
CONSTS = 'include/constants/easy_chat.h'
OUR_CONSTS = 'include/constants/easy_chat_unova.h'
BY_LETTER = GROUP_DIR + '/easy_chat_words_by_letter.h'
TABLE = 'src/data/bw_easy_chat.h'
MARK = ' // Black'

# Black's word files, in word id order (arm9 0x0209f7ac), and the Emerald group their new words join
FILES = [(284, 'species'), (286, 'moves'), (287, 'STATUS'), (285, 'STATUS'), (149, 'BATTLE'),
         (150, 'PEOPLE'), (151, 'GREETINGS'), (152, 'LIFESTYLE'), (153, 'FEELINGS'), (154, 'HOBBIES'),
         (155, 'EVENTS'), (148, 'GREETINGS'), (156, 'VOICES')]
FILE_TABLE, COUNT_TABLE = 0x0209f7ac, 0x0209f792
# words in other scripts: their English word
FOREIGN = {'こんにちは': 'HELLO', '안녕하세요': 'HELLO'}
LAST_SPECIES, LAST_MOVE = 649, 559


def _text(t):
    """Black's word as Emerald's easy chat writes it (charmap.txt)."""
    t = t.strip()
    if t.startswith('絵_'):            # Black's picture words: the word they show
        t = t[2:]
    t = t.replace('⒆⒇', '{PKMN}').replace('É', 'é').replace('...', '…').replace('♪', '').strip()
    return FOREIGN.get(t, t)


def _key(t):
    """Sort / match key."""
    return t.replace('{PKMN}', 'PKMN').replace('é', 'E').replace('É', 'E').upper()


def _const_name(t, taken):
    s = _key(t).replace('…', ' ELLIPSIS ').replace('!', ' EXCL ').replace('?', ' QUES ').replace("'", '')
    s = 'EC_WORD_' + re.sub(r'[^A-Z0-9]+', '_', s).strip('_')
    name, n = s, 2
    while name in taken:
        name, n = '%s_%d' % (s, n), n + 1
    taken.add(name)
    return name


ENTRY = re.compile(r'    \[EC_INDEX\((EC_WORD_\w+)\)\] =\n    \{\n        \.text = COMPOUND_STRING\("((?:[^"\\]|\\.)*)"\),\n'
                   r'        \.alphabeticalOrder = EC_INDEX\((EC_WORD_\w+)\),\n        \.enabled = (TRUE|FALSE),\n    \},\n')


def _word_groups():
    """{group: (path, head, [(const, text, enabled)], display order [const])} for Emerald's word groups."""
    out = {}
    for name in sorted(os.listdir(GROUP_DIR)):
        m = re.match(r'easy_chat_group_(\w+)\.h$', name)
        if not m:
            continue
        path = os.path.join(GROUP_DIR, name)
        s = open(path, encoding='utf-8').read()
        entries = list(ENTRY.finditer(s))
        if not entries:
            continue                               # a value list (Pokémon, moves)
        assert len(entries) == s.count('COMPOUND_STRING'), path
        out[m.group(1).upper()] = (path, s[:entries[0].start()], s[entries[-1].end():],
                                   [(e.group(1), e.group(2), e.group(4)) for e in entries],
                                   [e.group(3) for e in entries])
    return out


def _defines():
    return {m.group(1): (m.group(2), int(m.group(3))) for m in re.finditer(
        r'#define (EC_WORD_\w+)\s+\(\(EC_GROUP_(\w+) << EC_MASK_BITS\) \| (\d+)\)', open(CONSTS, encoding='utf-8').read())}


def _value_list(path):
    """(lines with this script's lines taken out, [constant])"""
    lines = [ln for ln in open(path, encoding='utf-8').read().split('\n') if not ln.endswith(MARK)]
    return lines, [m.group(1) for ln in lines for m in [re.match(r'    ((?:SPECIES|MOVE)_\w+),$', ln)] if m]


def _ids(path, prefix, last):
    out = {}
    for m in re.finditer(r'^\s+(%s\w+)\s*=\s*(\d+),' % prefix, open(path, encoding='utf-8').read(), re.M):
        n = int(m.group(2))
        if 0 < n <= last and n not in out:
            out[n] = m.group(1)
    return out


def _insert_sorted(lines, new, const_of_line):
    """Insert the lines `new` (sorted by name) into a value list's lines, keeping its alphabetical order."""
    for ln in new:
        k = _key(const_of_line(ln))
        at = None
        for i, old in enumerate(lines):
            c = re.match(r'    ((?:SPECIES|MOVE)_\w+),$', old)
            if c and _key(const_of_line(old)) > k:
                at = i
                break
        if at is None:
            at = max(i for i, old in enumerate(lines) if re.match(r'    ((?:SPECIES|MOVE)_\w+),$', old)) + 1
        lines.insert(at, ln)


def write(rom, decode_text, plain):
    import ndspy.codeCompression
    arm9 = ndspy.codeCompression.decompress(bytes(rom.rom.arm9))
    files = struct.unpack_from('<13H', arm9, FILE_TABLE - 0x02004000)
    counts = struct.unpack_from('<13H', arm9, COUNT_TABLE - 0x02004000)
    assert [f for f, _ in FILES] == list(files), files
    narc = rom.narc('a/0/0/2')
    bw = [[plain(s) for s in decode_text(narc[f])][:n] for f, n in zip(files, counts)]

    # what this script added last time
    ours = set()
    if os.path.exists(OUR_CONSTS):
        ours = set(re.findall(r'#define (EC_WORD_\w+) ', open(OUR_CONSTS, encoding='utf-8').read()))
    groups = _word_groups()
    defines = _defines()
    taken = set(defines) | set(re.findall(r'\bEC_WORD_\w+', open(CONSTS, encoding='utf-8').read()))
    word_of = {}                                   # Emerald text key -> EC_WORD_ constant
    for g, (path, head, tail, entries, order) in groups.items():
        for c, t, _ in entries:
            if c not in ours:
                word_of.setdefault(_key(t), c)

    # Black's words Emerald lacks, per group
    added = {}                                     # group -> [(const, text)]
    for (f, group), words in zip(FILES, bw):
        if group in ('species', 'moves'):
            continue
        for w in words:
            t = _text(w)
            if not t or not re.fullmatch(r"[A-Za-z0-9 .,'!?:&/{}é…-]+", t) or _key(t) in word_of:
                continue
            c = _const_name(t, taken)
            word_of[_key(t)] = c
            added.setdefault(group, []).append((c, t))

    # the word groups: Emerald's words (ids unchanged), then Black's; every word's alphabetical place
    our_defs = []
    max_words = 0
    for g, (path, head, tail, entries, order) in groups.items():
        base = [e for e in entries if e[0] not in ours]
        order = [c for c in order if c not in ours]
        new = added.get(g, [])
        text = {c: t for c, t, _ in base}
        for c, t in new:
            text[c] = t
            k = _key(t)
            at = next((i for i, o in enumerate(order) if _key(text[o]) > k), len(order))
            order.insert(at, c)
        rows = base + [(c, t, 'TRUE') for c, t in new]
        for i, (c, t) in enumerate(new):
            our_defs.append('#define %s ((EC_GROUP_%s << EC_MASK_BITS) | %d)\n' % (c, g, len(base) + i))
        max_words = max(max_words, len(rows))
        out = head + ''.join('    [EC_INDEX(%s)] =\n    {\n        .text = COMPOUND_STRING("%s"),\n'
                             '        .alphabeticalOrder = EC_INDEX(%s),\n        .enabled = %s,\n    },\n'
                             % (c, t, order[i], en) for i, (c, t, en) in enumerate(rows)) + tail
        if out != open(path, encoding='utf-8').read():
            open(path, 'w', encoding='utf-8').write(out)

    # Pokémon and moves (value lists): the Gen 4/5 ones
    species = _ids('include/constants/species.h', 'SPECIES_', LAST_SPECIES)
    moves = _ids('include/constants/moves.h', 'MOVE_', LAST_MOVE)
    p1, p2 = GROUP_DIR + '/easy_chat_group_pokemon.h', GROUP_DIR + '/easy_chat_group_pokemon2.h'
    m1, m2 = GROUP_DIR + '/easy_chat_group_move_1.h', GROUP_DIR + '/easy_chat_group_move_2.h'
    hoenn = set(_value_list(p1)[1])
    l2, nat = _value_list(p2)
    lm2, mv2 = _value_list(m2)
    mv1 = set(_value_list(m1)[1])
    new_species = [species[n] for n in sorted(species) if species[n] not in hoenn and species[n] not in nat]
    new_moves = [moves[n] for n in sorted(moves) if moves[n] not in mv1 and moves[n] not in mv2]
    strip = lambda ln: re.match(r'\s+((?:SPECIES|MOVE)_\w+),', ln).group(1).split('_', 1)[1]
    _insert_sorted(l2, sorted('    %s,%s' % (s, MARK) for s in new_species), strip)
    _insert_sorted(lm2, sorted('    %s,%s' % (m, MARK) for m in new_moves), strip)
    for path, lines in ((p2, l2), (m2, lm2)):
        out = '\n'.join(lines)
        if out != open(path, encoding='utf-8').read():
            open(path, 'w', encoding='utf-8').write(out)
    # (counted with this script's lines: _value_list leaves them out)
    count = lambda lines: sum(1 for ln in lines if re.match(r'    (?:SPECIES|MOVE)_\w+,', ln))
    max_words = max(max_words, count(l2), count(lm2), len(hoenn), len(mv1))

    # the alphabetical lists
    word_text = {}
    for g, (path, head, tail, entries, order) in _word_groups().items():
        word_text.update({c: t for c, t, _ in entries})

    def unit_key(ln):
        m = re.match(r'\s+(EC_WORD_\w+),', ln)
        if m:
            return _key(word_text[m.group(1)])
        m = re.match(r'\s+EC_(?:POKEMON|POKEMON_NATIONAL|MOVE|MOVE2)\((\w+)\),', ln)
        return m.group(1).replace('_', ' ')

    s = open(BY_LETTER, encoding='utf-8').read()
    lines = [ln for ln in s.split('\n') if not ln.endswith(MARK)]
    lists = {}                                     # letter -> (first line, end line) indexes
    cur = None
    for i, ln in enumerate(lines):
        m = re.match(r'const u16 gEasyChatWordsByLetter_(\w+)\[\] = \{$', ln)
        if m:
            cur = [m.group(1), i + 1]
        elif ln == '};' and cur:
            lists[cur[0]] = (cur[1], i)
            cur = None
    adds = {}
    for g, new in added.items():
        for c, t in new:
            adds.setdefault(_key(t), []).append('    %s,%s' % (c, MARK))
    for sp in new_species:
        adds.setdefault(sp.split('_', 1)[1].replace('_', ' '), []).append('    EC_POKEMON_NATIONAL(%s),%s' % (sp.split('_', 1)[1], MARK))
    for mv in new_moves:
        adds.setdefault(mv.split('_', 1)[1].replace('_', ' '), []).append('    EC_MOVE2(%s),%s' % (mv.split('_', 1)[1], MARK))
    per_letter = {}
    for k, new in adds.items():
        letter = k[0] if 'A' <= k[0] <= 'Z' else 'Others'
        per_letter.setdefault(letter, []).extend((k, ln) for ln in new)
    # insert from the last list up, so earlier indexes hold
    for letter in sorted(lists, key=lambda x: -lists[x][0]):
        a, b = lists[letter]
        body = lines[a:b]
        units, i = [], 0
        while i < len(body):                       # DOUBLE_SPECIES_NAME goes with its two lines
            n = 3 if body[i].strip() == 'DOUBLE_SPECIES_NAME' else 1
            units.append(body[i:i + n])
            i += n
        for k, ln in sorted(per_letter.get(letter, [])):
            at = next((j for j, u in enumerate(units) if unit_key(u[-1]) > k), len(units))
            units.insert(at, [ln])
        lines[a:b] = [ln for u in units for ln in u]
        max_words = max(max_words, len(units) + sum(len(u) == 3 for u in units))
    out = '\n'.join(lines)
    if out != s:
        open(BY_LETTER, 'w', encoding='utf-8').write(out)

    # constants
    hdr = '// Generated by tools/pokemon_world/bw/easychat.py - edit that script, not this file.\n'
    out = (hdr + "// Black's easy chat words that Emerald's doesn't have (included by constants/easy_chat.h)\n"
           '#ifndef GUARD_CONSTANTS_EASY_CHAT_UNOVA_H\n#define GUARD_CONSTANTS_EASY_CHAT_UNOVA_H\n\n'
           + ''.join(our_defs) +
           '\n// the most words a group or a letter has (sWordData->selectedGroupWords)\n'
           '#define EC_MAX_WORDS_UNOVA %d\n\n#endif\n' % max_words)
    open(OUR_CONSTS, 'w', encoding='utf-8').write(out)

    # Black's word id -> ours
    hoenn_set = hoenn
    rows = []
    for (f, group), words in zip(FILES, bw):
        for i, w in enumerate(words):
            if group == 'species':
                c = species.get(i)
                v = ('EC_WORD(EC_GROUP_POKEMON, %s)' if c in hoenn_set else 'EC_WORD(EC_GROUP_POKEMON_NATIONAL, %s)') % c if c else 'EC_EMPTY_WORD'
            elif group == 'moves':
                c = moves.get(i)
                v = ('EC_WORD(EC_GROUP_MOVE_1, %s)' if c in mv1 else 'EC_WORD(EC_GROUP_MOVE_2, %s)') % c if c else 'EC_EMPTY_WORD'
            else:
                v = word_of.get(_key(_text(w)), 'EC_EMPTY_WORD') if _text(w) else 'EC_EMPTY_WORD'
            rows.append('    %s, // %d %s\n' % (v, f, w.replace('\n', ' ').replace('*/', '')))
    with open(TABLE, 'w', encoding='utf-8') as fo:
        fo.write(hdr + "// Black's easy chat words as ours: Black's word id (0x020248d8: the running index across its word\n"
                 '// files, arm9 0x0209f7ac) -> our EC word. Used by WordSetTrendName (script op 0x5A).\n'
                 'static const u16 gBwEasyChatWords[] = {\n' + ''.join(rows) + '};\n')
    return {g: len(v) for g, v in added.items()}, len(new_species), len(new_moves)


if __name__ == '__main__':
    import sys
    here = os.path.dirname(os.path.abspath(__file__))
    sys.path.insert(0, here)
    sys.path.insert(0, os.path.dirname(here))
    import import_bw as I
    print(write(I.Rom(sys.argv[1]), I.decode_text, I.text_plain))
