"""Pokémon World: the trainer-picture table entry for a 96x96 ("big") front picture.

The port draws big pictures (TRAINER_FRONT_PIC_BIG in src/data/graphics/trainers.h) in a 96x96 sprite whose
centre sits where a 64x64 picture's would, raised by the entry's yOffset. A picture row r is then drawn on
screen row r - 8 - yOffset, and the battle screen has room down to row 74 above the opponents' platform:
the offset puts the feet on row 74 (as Gen 3's do, give or take a row), or, for a figure too tall for that,
the head on row 0 and the feet lower.
A picture with an overlay (<name>_overlay.png beside it, its colours past the first 15) uses
TRAINER_FRONT_PIC_BIG_LAYERED.
"""
import os
from PIL import Image

FEET_ROW = 74


def y_offset(png):
    im = Image.open(png)
    top = bottom = None
    for path in (png, png[:-4] + '_overlay.png'):
        if not os.path.exists(path):
            continue
        p = Image.open(path)
        px = p.load()
        for y in range(p.height):
            if any(px[x, y] != 0 for x in range(p.width)):
                top = y if top is None else min(top, y)
                bottom = y if bottom is None else max(bottom, y)
    assert im.size == (96, 96) and top is not None, png
    return min(bottom - 8 - FEET_ROW, top - 8)


def front_entry(png, pic, pal):
    """The .frontPic value for png (96x96, indexed) whose data symbols are pic and pal."""
    off = y_offset(png)
    if os.path.exists(png[:-4] + '_overlay.png'):
        return f'TRAINER_FRONT_PIC_BIG_LAYERED({pic}, {pal}, {off}, {pic}Overlay, {pal}Overlay)'
    return f'TRAINER_FRONT_PIC_BIG({pic}, {pal}, {off})'


NEAR = 24   # the most a joined colour may differ from its twin, per channel


def save_layered(fr, path, near=NEAR):
    """Saves fr (96x96 RGBA) as path: its 15 commonest colours, and the next 15 (if any) in an overlay,
    <name>_overlay.png, drawn over it. Past 30 colours, the rarest colour with a near twin (every channel
    within near) joins it. Returns the colours joined."""
    import new_design_pics as ndp
    from collections import Counter
    fr = fr.copy(); px = fr.load(); W, H = fr.size
    counts = Counter(px[x, y][:3] for y in range(H) for x in range(W) if px[x, y][3] >= 128)
    merged = {}
    while len(counts) > 30:
        for c in sorted(counts, key=lambda c: counts[c]):
            twin = min((d for d in counts if d != c), key=lambda d: max(abs(c[i] - d[i]) for i in range(3)))
            if max(abs(c[i] - twin[i]) for i in range(3)) <= near:
                counts[twin] += counts.pop(c); merged[c] = twin
                for k, v in merged.items():
                    if v == c:
                        merged[k] = twin
                break
        else:
            raise SystemExit('%s: %d colours and no near twins left' % (path, len(counts)))
    order = [c for c, _ in counts.most_common()]
    over = path[:-4] + '_overlay.png'
    for k, cols in enumerate((order[:15], order[15:30])):
        out = over if k else path
        if not cols:
            if os.path.exists(out):
                os.remove(out)
            continue
        keep = set(cols)
        im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); ip = im.load()
        for y in range(H):
            for x in range(W):
                p = px[x, y]
                if p[3] >= 128 and merged.get(p[:3], p[:3]) in keep:
                    ip[x, y] = merged.get(p[:3], p[:3]) + (255,)
        ndp.save_indexed(out, [im], W, H, list(cols))
    return merged
