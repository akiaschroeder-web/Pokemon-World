"""Pokémon World: which Unova game the BW importer is converting - Pokémon Black (Unova) or Pokémon
Black 2 (later Unova, the time skip) - and what differs between them for the importer.

import_bw.py picks the game from the ROM's game code (IRB* Black, IRE* Black 2) and calls setup().
The rest of the importer is written against Black: its archive paths (a/x/y/z) go through path(),
which gives Black 2's archive with the same contents, and what it writes goes through the names here,
so Black 2's maps, graphics, flags and data sit next to Black's instead of replacing them.
"""

GAME = 'b1'

# Black's archive -> Black 2's with the same contents (matched by file count, sizes and format;
# found 2026-12-11 with the two ROMs side by side). Archives not listed are at the same path.
B2_PATHS = {
    'a/0/4/8': 'a/0/4/7',   # overworld model registry
    'a/0/4/9': 'a/0/4/8',   # overworld models (BMD0)
    'a/0/5/7': 'a/0/5/6',   # event scripts
    'a/0/6/0': 'a/0/5/9',   # zone cameras
    'a/0/6/1': 'a/0/6/0',   # area light tables
    'a/0/6/2': 'a/0/6/1',   # weather light tables
    'a/0/7/2': 'a/0/7/1',   # trainer pictures, 8 files each
    'a/0/7/3': 'a/0/7/2',   # trainer back pictures, 8 files each
    'a/0/7/9': 'a/0/7/8', 'a/1/0/9': 'a/1/1/0',   # rails
    'a/0/8/0': 'a/0/7/9',   # camera areas
    'a/0/9/0': 'a/0/8/9',   # trainer text index
    'a/0/9/2': 'a/0/9/1',   # trainer data
    'a/0/9/3': 'a/0/9/2',   # trainer parties
    'a/0/9/7': 'a/0/9/6',   # weather calendar
    'a/1/2/3': 'a/1/2/4',   # Egg moves
    'a/1/2/5': 'a/1/2/6',   # zone entities (people, warps, signs, triggers)
    'a/1/2/6': 'a/1/2/7',   # wild encounters
    'a/1/5/2': 'a/1/5/1',   # battle backgrounds
    'a/1/6/3': 'a/1/6/1',   # camera presets
    'a/1/6/5': 'a/1/6/3',   # in-game trades
    'a/1/7/0': 'a/1/6/8',   # the introduction's graphics
    'a/1/7/4': 'a/1/7/2',   # gates
    'a/1/7/6': 'a/1/7/4',   # outdoor building textures
    'a/1/7/7': 'a/1/7/5',   # indoor building textures
    'a/2/0/8': 'a/2/0/5',
    'a/2/0/9': 'a/2/0/6',
    'a/2/1/4': 'a/2/1/1',   # Battle Subway sets
    'a/2/1/5': 'a/2/1/2',   # Battle Subway trainers
    'a/2/2/9': 'a/2/2/5',   # outdoor building packs
    'a/2/3/0': 'a/2/2/6',   # indoor building packs
}

# what each game's output is called
NAMES = {
    'b1': dict(gfx='graphics/unova', map_prefix='Unova_', group='gMapGroup_Unova', group_indoor='gMapGroup_UnovaIndoor%d',
               flag_start=0x2000, var_start=0x4A00, vars_count=0x140, scripts_dir='data/unova/scripts',
               place_names=89),
    'b2': dict(gfx='graphics/unova2', map_prefix='Unova2_', group='gMapGroup_Unova2', group_indoor='gMapGroup_Unova2Indoor%d',
               flag_start=0x6000, var_start=0x4C00, vars_count=0x200, scripts_dir='data/unova2/scripts',
               place_names=109),
}


def setup(id_code):
    """Pick the game from the ROM's game code (bytes)."""
    global GAME
    code = bytes(id_code[:3])
    if code == b'IRB':
        GAME = 'b1'
    elif code == b'IRE':
        GAME = 'b2'
    else:
        raise SystemExit('expected Pokémon Black (IRB*) or Black 2 (IRE*), got %s' % bytes(id_code))
    return GAME


def is_b2():
    return GAME == 'b2'


def path(p):
    """Black's archive path -> this game's."""
    return B2_PATHS.get(p, p) if GAME == 'b2' else p


def name(key):
    return NAMES[GAME][key]


# --- output: Black 2's files sit next to Black's -------------------------------------------------
#
# Writers open their (Black) output with open_out(). For Black 2 the path is redirected (out_path) and
# a C header's symbols are renamed (sBw* -> sB2*, sUnovaZones -> sUnova2Zones, UNOVA_* macros -> UNOVA2_*),
# its struct types reused from Black's header (included first by the runtime): a named struct's definition
# is dropped, an anonymous one becomes __typeof__ of Black's table.

import io
import os
import re

_REDIRECTS = [
    ('graphics/unova/', 'graphics/unova2/'),
    ('src/data/bw_', 'src/data/b2_'),
    ('src/data/unova_zones.h', 'src/data/unova2_zones.h'),
    ('data/unova/', 'data/unova2/'),
    ('data/unova_bw.s', 'data/unova_b2.s'),
]


def out_path(p):
    if GAME != 'b2':
        return p
    for a, b in _REDIRECTS:
        if p.startswith(a):
            return b + p[len(a):]
    return p


def b1_symbol(sym):
    """Black 2's renamed symbol -> Black's (for __typeof__)."""
    return re.sub(r'^([sg])B2', r'\1Bw', sym).replace('sUnova2Zones', 'sUnovaZones')


def rename_symbols(text):
    text = re.sub(r'\b([sg])Bw(?=[A-Z_0-9])', r'\1B2', text)
    text = re.sub(r'\bsUnovaZones\b', 'sUnova2Zones', text)
    text = re.sub(r'#define UNOVA_', '#define UNOVA2_', text)
    # struct types are Black's (its header comes first)
    text = re.sub(r'^[ \t]*(?:typedef\s+)?struct\s+\w+\s*\{[^{}]*\}\s*;[^\n]*\n', '', text, flags=re.M)
    text = re.sub(r'struct\s+(\w+)\s*\{[^{}]*\}\s*(\**\s*\w+)', r'struct \1 \2', text)
    text = re.sub(r'struct\s*\{[^{}]*\}\s*(\w+)', lambda m: '__typeof__(%s[0]) %s' % (b1_symbol(m.group(1)), m.group(1)), text)
    return text


class _Out(io.StringIO):
    def __init__(self, path, encoding):
        super().__init__()
        self.path, self.enc = path, encoding

    def close(self):
        if not self.closed:
            text = self.getvalue()
            if self.path.endswith(('.h', '.c')):
                text = rename_symbols(text)
            os.makedirs(os.path.dirname(self.path) or '.', exist_ok=True)
            with open(self.path, "w", encoding=self.enc) as f:
                f.write(text)
        super().close()

    def __exit__(self, *a):
        self.close()


def open_out(path, mode='w', encoding='utf-8'):
    """open() for an output file: Black's path; Black 2's own (see above)."""
    if GAME != 'b2':
        return open(path, mode) if 'b' in mode else open(path, mode, encoding=encoding)
    path = out_path(path)
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    if 'b' in mode:
        return open(path, mode)
    return _Out(path, encoding)
