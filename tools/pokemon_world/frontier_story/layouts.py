"""the Frontier story's own map layouts (data/layouts): python3 -m tools.pokemon_world.frontier_story.layouts

The Battle Pyramid's floor: the Pyramid's own squares, with an open middle. The Battle Tower's roof."""
import json
import os
import struct

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
W, H = 15, 24


def square(n):
    return struct.unpack('<64H', open(os.path.join(ROOT, f'data/layouts/BattlePyramidSquare{n:02}/map.bin'), 'rb').read()[:128])


def pyramid():
    tiles = [[1, 13, 6], [11, 9, 2], [7, 14, 5]]
    plain = square(16)[0]
    blue = square(16)[4 * 8 + 3]
    out = []
    for y in range(H):
        for x in range(W):
            b = square(tiles[(y // 8) % 3][(x // 8) % 3])[(y % 8) * 8 + x % 8]
            if b & 0x3FF == blue & 0x3FF or 1 <= x <= 13 and 12 <= y <= 18:
                b = plain
            out.append(b)
    return out


def roof():
    """the Battle Tower's roof (Trainer Tower's tiles), as wide as the room below it, so everyone can stand where they stood"""
    SKY, OUT = 0x071A, 0x0745
    rows = [[SKY] * 21 for _ in range(2)]
    rows.append([SKY, 0x0770] + [0x0772] * 17 + [0x076D, OUT])
    for y in range(3, 13):
        rows.append([SKY, 0x0770] + [0x3313] * 17 + [0x0774, OUT])
    for y, r in enumerate([(0x0760, 0x0761, 0x0762), (0x0763, 0x0764, 0x3365), (0x0766, 0x0767, 0x335F), (0x3314, 0x3314, 0x3318)], 4):
        rows[y][2:5] = r
    rows.append([0x071C, 0x0778, 0x0771] + [0x3313] * 15 + [0x0773, 0x077C, 0x0743])
    rows.append([0x071E, 0x071F, 0x0779] + [0x0772] * 15 + [0x077B, 0x0740, 0x0741])
    rows.append([0x073B, 0x0721, 0x0722] + [0x0728] * 15 + [0x0725, 0x0726, 0x073C])
    rows.append([0x073B, 0x0729, 0x072A] + [0x0730, 0x0738] * 7 + [0x0730, 0x072D, 0x072E, 0x073C])
    rows.append([0x073B, 0x0731, 0x0732] + [0x0723, 0x0724] * 7 + [0x0723, 0x0735, 0x0736, 0x073C])
    return [b for r in rows for b in r]


def add(d, id, name, base, w, h, blocks):
    dr = 'data/layouts/' + name
    os.makedirs(os.path.join(ROOT, dr), exist_ok=True)
    base = next(x for x in d['layouts'] if x.get('id') == base)
    open(os.path.join(ROOT, dr, 'map.bin'), 'wb').write(struct.pack(f'<{w * h}H', *blocks))
    open(os.path.join(ROOT, dr, 'border.bin'), 'wb').write(open(os.path.join(ROOT, base['border_filepath']), 'rb').read())
    if any(x.get('id') == id for x in d['layouts']):
        return False
    d['layouts'].append(dict(base, id=id, name=name + '_Layout', width=w, height=h,
                             border_filepath=dr + '/border.bin', blockdata_filepath=dr + '/map.bin'))
    return True


def main():
    p = os.path.join(ROOT, 'data/layouts/layouts.json')
    text = open(p, encoding='utf-8').read()
    d = json.loads(text)
    new = [add(d, 'LAYOUT_PW_FRONTIER_PYRAMID_FLOOR', 'PwFrontier_PyramidFloor', 'LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR', W, H, pyramid()),
           add(d, 'LAYOUT_PW_FRONTIER_TOWER_ROOF', 'PwFrontier_TowerRoof', 'LAYOUT_TRAINER_TOWER_ROOF', 21, 18, roof())]
    if any(new):
        open(p, 'w', encoding='utf-8', newline='\n').write(json.dumps(d, indent=2, ensure_ascii=False) + ('\n' if text.endswith('\n') else ''))


if __name__ == '__main__':
    main()
