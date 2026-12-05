"""Pokémon World: Pokémon Black's 3D field objects (registry entries whose resource is a BMD0 model,
a/0/4/9 files 0-5) -> one still 16-colour sprite each, drawn from the model as Black's field camera
sees it.

Black draws these as 3D models: the Strength boulders (8195 outdoors, 8197 in caves: both "bigrock",
the same rock texture, the cave one darker), Nacrene's fossil skull (8198), the grass and dirt mounds
(8199, 8200: one quad each, a billboard Black turns to face the camera, so drawn face-on), and the
Abyssal Ruins' slab (8201). The camera is a/0/6/0 camera 0 (pitch 0x25D8, about 53 degrees),
orthographic, 1 world unit = 1 pixel (a tile is 16 units in both). Textures are sampled nearest,
alpha-tested at half, times the vertex colour; 4x4 supersampled, then reduced to 15 colours + clear.
"""

import math
import struct

import nitro

FIELD_PITCH = 0x25D8 * 360.0 / 0x10000

# objCode -> (width, height, row of the tile's ground under the model's origin, camera pitch in degrees)
VIEWS = {
    8195: (32, 32, 24, FIELD_PITCH),
    8197: (32, 32, 24, FIELD_PITCH),
    8198: (32, 32, 80, 0.0),     # the skull hangs ~3 tiles up in Black; ours stands on its tile
    8199: (32, 32, 28, 0.0),     # billboards: face-on
    8200: (32, 32, 28, 0.0),
    8201: (64, 64, 40, FIELD_PITCH),
}


def render(bmd, width, height, ground, pitch, ss=4):
    """RGBA bytes (width x height) of the model; alpha 0 or 255."""
    md = nitro.load_bmd(bmd)[0]
    mesh = nitro.run_sbc(md, nitro.Mesh())
    textures, palettes, buf = nitro.load_btx(bmd)
    cache = {}
    a = math.radians(pitch)
    ca, sa = math.cos(a), math.sin(a)
    W, H = width * ss, height * ss
    col = [None] * (W * H)
    dep = [-1e9] * (W * H)

    def proj(p):
        x, y, z = p
        return ((x + width / 2) * ss, (ground + z * sa - y * ca) * ss, y * sa + z * ca)

    def wrap(c, n, mode):
        if mode == 'repeat':
            return int(math.floor(c * n)) % n
        if mode == 'mirror':
            k = int(math.floor(c * n)) % (2 * n)
            return k if k < n else 2 * n - 1 - k
        return min(n - 1, max(0, int(c * n)))

    for mi, tris in mesh.groups.items():
        m = md.materials[mi]
        img = None
        if m.texture and m.texture in textures:
            key = (m.texture, m.palette)
            if key not in cache:
                t = textures[m.texture]
                cache[key] = (t.width, t.height, nitro.decode_texture(buf, t, palettes.get(m.palette)))
            img = cache[key]
        wr = m.wrap
        for tri in tris:
            (x0, y0, z0), (x1, y1, z1), (x2, y2, z2) = [proj(v[0]) for v in tri]
            area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0)
            if abs(area) < 1e-9:
                continue
            for py in range(max(0, int(min(y0, y1, y2))), min(H - 1, int(max(y0, y1, y2)) + 1) + 1):
                for px in range(max(0, int(min(x0, x1, x2))), min(W - 1, int(max(x0, x1, x2)) + 1) + 1):
                    sx, sy = px + 0.5, py + 0.5
                    w0 = ((x1 - sx) * (y2 - sy) - (x2 - sx) * (y1 - sy)) / area
                    w1 = ((x2 - sx) * (y0 - sy) - (x0 - sx) * (y2 - sy)) / area
                    w2 = 1 - w0 - w1
                    if w0 < 0 or w1 < 0 or w2 < 0:
                        continue
                    z = w0 * z0 + w1 * z1 + w2 * z2
                    i = py * W + px
                    if z <= dep[i]:
                        continue
                    r, g, b = [w0 * tri[0][2][k] + w1 * tri[1][2][k] + w2 * tri[2][2][k] for k in range(3)]
                    if img:
                        tw, th, data = img
                        u = w0 * tri[0][1][0] + w1 * tri[1][1][0] + w2 * tri[2][1][0]
                        v = w0 * tri[0][1][1] + w1 * tri[1][1][1] + w2 * tri[2][1][1]
                        o = (wrap(v, th, wr[1]) * tw + wrap(u, tw, wr[0])) * 4
                        if data[o + 3] < 128:
                            continue
                        r, g, b = r * data[o], g * data[o + 1], b * data[o + 2]   # vertex colour 0-1
                    else:
                        r, g, b = r * 255, g * 255, b * 255
                    dep[i] = z
                    col[i] = (r, g, b)
    out = bytearray(width * height * 4)
    for y in range(height):
        for x in range(width):
            s = [col[(y * ss + j) * W + x * ss + k] for j in range(ss) for k in range(ss)]
            o = [c for c in s if c is not None]
            if len(o) * 2 < len(s):
                continue
            q = (y * width + x) * 4
            for k in range(3):
                out[q + k] = max(0, min(255, int(sum(c[k] for c in o) / len(o))))
            out[q + 3] = 255
    return out


def quantize(rgba, width, height, n=15):
    """(indices, palette of 16 RGB555 with 0 clear): median cut of the opaque pixels to n colours."""
    px = [tuple(c >> 3 for c in rgba[i * 4:i * 4 + 3]) for i in range(width * height)]
    opaque = [px[i] for i in range(width * height) if rgba[i * 4 + 3]]
    boxes = [sorted(set(opaque))] if opaque else []
    counts = {}
    for c in opaque:
        counts[c] = counts.get(c, 0) + 1
    while len(boxes) < n:
        best = None
        for bi, box in enumerate(boxes):
            if len(box) < 2:
                continue
            rng = max(max(c[k] for c in box) - min(c[k] for c in box) for k in range(3))
            if best is None or rng > best[0]:
                best = (rng, bi)
        if best is None:
            break
        box = boxes.pop(best[1])
        k = max(range(3), key=lambda k: max(c[k] for c in box) - min(c[k] for c in box))
        box.sort(key=lambda c: c[k])
        total, acc, cut = sum(counts[c] for c in box), 0, 1
        for j, c in enumerate(box):
            acc += counts[c]
            if acc * 2 >= total:
                cut = max(1, min(len(box) - 1, j + 1))
                break
        boxes += [box[:cut], box[cut:]]
    pal5 = []
    for box in boxes:
        t = sum(counts[c] for c in box)
        pal5.append(tuple(round(sum(c[k] * counts[c] for c in box) / t) for k in range(3)))
    idx = bytearray(width * height)
    for i in range(width * height):
        if rgba[i * 4 + 3]:
            c = px[i]
            idx[i] = 1 + min(range(len(pal5)), key=lambda j: sum((c[k] - pal5[j][k]) ** 2 for k in range(3)))
    pal = [0] + [r | g << 5 | b << 10 for r, g, b in pal5]
    return bytes(idx), pal + [0] * (16 - len(pal))


def model_sprite(rom, obj, res):
    """(frames, palette, (w, h)) for a 3D objCode in VIEWS, else None."""
    if obj not in VIEWS:
        return None
    w, h, ground, pitch = VIEWS[obj]
    rgba = render(rom.narc('a/0/4/9')[res], w, h, ground, pitch)
    idx, pal = quantize(rgba, w, h)
    return [idx], pal, (w, h)
