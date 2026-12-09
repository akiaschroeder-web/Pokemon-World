#!/usr/bin/env python3
"""Pokémon World: takes the Alola story's legends out of Galar (they live on the Sevii Islands now).

Galar's Ultra Beasts, Tapus, Cosmog, Cosmoem, Solgaleo, Lunala and Necrozma (Crown Tundra, the Max Lair's
legend room, the Isle of Armor, and their shared copies) become strong Paldean Pokémon, at the same
levels (Cosmog and Cosmoem's spots at 80); a figure standing in for one is drawn as its replacement.
Crown Tundra's random figure (`random 3` over twelve cases) picks one of four now.

Run from the repo root:  python3 tools/pokemon_world/alola_galar_swaps.py
"""
import json, os, re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SWAP = {'TAPU_KOKO': 'PAWMOT', 'TAPU_LELE': 'ESPATHRA', 'TAPU_BULU': 'ARBOLIVA', 'TAPU_FINI': 'PALAFIN',
        'SOLGALEO': 'ARMAROUGE', 'LUNALA': 'CERULEDGE', 'NECROZMA': 'GLIMMORA',
        'NIHILEGO': 'GHOLDENGO', 'BUZZWOLE': 'ANNIHILAPE', 'PHEROMOSA': 'LOKIX', 'XURKITREE': 'KILOWATTREL',
        'CELESTEELA': 'REVAVROOM', 'KARTANA': 'KINGAMBIT', 'GUZZLORD': 'BAXCALIBUR', 'COSMOEM': 'FARIGIRAF',
        'POIPOLE': 'CLODSIRE', 'STAKATAKA': 'GARGANACL', 'BLACEPHALON': 'SCOVILLAIN', 'COSMOG': 'TINKATON'}
RAISE = {'COSMOG', 'COSMOEM'}       # their spots go to level 80
FILES = ['data/maps/CrownTundra_8_Swsh/scripts.inc', 'data/maps/CrownTundra_9_Swsh/scripts.inc',
         'data/maps/CrownTundra_10_Swsh/scripts.inc', 'data/maps/DynamaxAdventure_7_Swsh/scripts.inc',
         'data/maps/IsleOfArmor_10_Swsh/scripts.inc', 'data/scripts/swsh_shared.inc']
CT8_RANDOM = {'NIHILEGO': 'CETITAN', 'BUZZWOLE': 'HOUNDSTONE', 'PHEROMOSA': 'TINKATON', 'XURKITREE': 'DUDUNSPARCE'}
ALT = r'(' + '|'.join(sorted(SWAP, key=len, reverse=True)) + r')\b'


def swap_file(path):
    p = os.path.join(ROOT, path)
    s = open(p, encoding='utf-8').read()
    labels = {}   # script label -> new species
    blocks = re.split(r'(?m)^(?=\w+::)', s)
    out = []
    cosmog_seen = 0
    for b in blocks:
        m = re.match(r'(\w+)::', b)
        new = None
        if 'CrownTundra_8' in path:
            for old, rep in CT8_RANDOM.items():
                if f'setwildbattle SPECIES_{old},' in b:
                    b = b.replace(f'SPECIES_{old}', f'SPECIES_{rep}')
                    new = rep
        for mm in re.finditer(r'setwildbattle SPECIES_' + ALT + r', (\d+)', b):
            old = mm.group(1)
            rep = SWAP[old]
            if old == 'COSMOG' and 'CrownTundra_10' in path:
                cosmog_seen += 1
                rep = 'TINKATON' if cosmog_seen == 1 else 'CETITAN'
            lvl = '80' if old in RAISE else mm.group(2)
            b = b.replace(mm.group(0), f'setwildbattle SPECIES_{rep}, {lvl}', 1)
            b = re.sub(r'playmoncry SPECIES_' + old + r'\b', f'playmoncry SPECIES_{rep}', b)
            new = rep
        b = re.sub(r'(showmonpic|givemon|playmoncry) SPECIES_' + ALT, lambda q: f'{q.group(1)} SPECIES_{SWAP[q.group(2)]}', b)
        if m and new:
            labels[m.group(1)] = new
        out.append(b)
    s = ''.join(out)
    if 'CrownTundra_8' in path:
        s = s.replace('Swsh_EventScript_88EB280::\n\trandom 3\n', 'Swsh_EventScript_88EB280::\n\trandom 4   @ Pokémon World: four Paldean Pokémon now\n')
    open(p, 'w', encoding='utf-8').write(s)
    return labels


def main():
    all_labels = {}
    for f in FILES:
        all_labels.update(swap_file(f))
    changed = 0
    for f in FILES:
        if not f.startswith('data/maps/'):
            continue
        mj = os.path.join(ROOT, os.path.dirname(f), 'map.json')
        j = json.load(open(mj, encoding='utf-8'))
        for o in j['object_events']:
            if o.get('script') in all_labels:
                o['graphics_id'] = f'OBJ_EVENT_GFX_SPECIES({all_labels[o["script"]]})'
                changed += 1
        with open(mj, 'w', encoding='utf-8') as fh:
            json.dump(j, fh, indent=2, ensure_ascii=False)
            fh.write('\n')
    left = []
    for f in FILES:
        left += re.findall(r'SPECIES_' + ALT, open(os.path.join(ROOT, f), encoding='utf-8').read())
    print(len(all_labels), 'battles swapped,', changed, 'figures redrawn; left:', sorted(set(left)))


if __name__ == '__main__':
    main()
