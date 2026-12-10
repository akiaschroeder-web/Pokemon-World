"""Render a map (its layout's metatiles) to a PNG with a coordinate grid and optional marks.

python3 maprender.py MapName out.png [scale] [marks.json]
marks.json: [{"x":..,"y":..,"label":"A1","colour":[r,g,b]}, ...]   (tile coordinates)
Existing object events are shown as small grey dots, warps as cyan squares.
"""
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.expanduser('~/pylib'))
from PIL import Image, ImageDraw, ImageFont  # noqa: E402

ROOT = '.'
layouts = {l['id']: l for l in json.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}

_src = ''
for fn in os.listdir('src/data/tilesets'):
    if fn.endswith('.h'):
        _src += open(os.path.join('src/data/tilesets', fn)).read()


def tileset_dir(sym):
    m = re.search(r'const struct Tileset %s\s*=\s*\{(.*?)\};' % re.escape(sym), _src, re.S)
    tiles_sym = re.search(r'\.tiles\s*=\s*(\w+)', m.group(1)).group(1)
    p = re.search(r'%s\[\]\s*=\s*INC\w+\("([^"]+)/tiles\.png"' % re.escape(tiles_sym), _src).group(1)
    return p


def read_pal(path):
    lines = open(path).read().split()
    n = int(lines[2])
    vals = list(map(int, lines[3:3 + n * 3]))
    return [tuple(vals[i:i + 3]) for i in range(0, n * 3, 3)]


def load_ts(sym):
    d = tileset_dir(sym)
    tiles = Image.open(os.path.join(d, 'tiles.png'))
    tiles.load()
    meta = open(os.path.join(d, 'metatiles.bin'), 'rb').read()
    attrs = open(os.path.join(d, 'metatile_attributes.bin'), 'rb').read()
    pals = []
    for i in range(16):
        p = os.path.join(d, 'palettes', '%02d.pal' % i)
        pals.append(read_pal(p) if os.path.exists(p) else [(0, 0, 0)] * 16)
    meta = struct.unpack('<%dH' % (len(meta) // 2), meta)
    return {'tiles': tiles, 'meta': meta, 'nattr': max(1, len(attrs) // 2), 'pals': pals}


def tile_img(ts, idx, pal, hflip, vflip, cache):
    key = (id(ts), idx, tuple(pal), hflip, vflip)
    if key in cache:
        return cache[key]
    t = ts['tiles']
    tw = t.width // 8
    x, y = (idx % tw) * 8, (idx // tw) * 8
    if y + 8 > t.height:
        im = Image.new('RGBA', (8, 8), (0, 0, 0, 0))
    else:
        src = t.crop((x, y, x + 8, y + 8))
        im = Image.new('RGBA', (8, 8))
        px = src.load()
        out = im.load()
        for yy in range(8):
            for xx in range(8):
                v = px[xx, yy] & 15
                out[xx, yy] = (0, 0, 0, 0) if v == 0 else pal[v] + (255,)
        if hflip:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        if vflip:
            im = im.transpose(Image.FLIP_TOP_BOTTOM)
    cache[key] = im
    return im


def render(name, out, scale=2, marks=None):
    m = json.load(open('data/maps/%s/map.json' % name))
    lay = layouts[m['layout']]
    w, h = lay['width'], lay['height']
    big = lay.get('layout_version') in ('frlg', 'hns')
    NT, NM, NP = (640, 640, 7) if big else (512, 512, 6)
    pri, sec = load_ts(lay['primary_tileset']), load_ts(lay['secondary_tileset'])
    pals = pri['pals'][:NP] + sec['pals'][NP:13] + [[(0, 0, 0)] * 16] * 3
    raw = open(lay['blockdata_filepath'], 'rb').read()
    cells = struct.unpack('<%dH' % (w * h), raw[:w * h * 2])
    img = Image.new('RGBA', (w * 16, h * 16), (0, 0, 0, 255))
    cache, mcache = {}, {}
    for i, c in enumerate(cells):
        mid = c & 0x3FF
        if mid not in mcache:
            ts, local = (pri, mid) if mid < NM else (sec, mid - NM)
            per = len(ts['meta']) // ts['nattr'] if ts['nattr'] else 8
            ents = ts['meta'][local * per:(local + 1) * per] if (local + 1) * per <= len(ts['meta']) else [0] * 8
            mt = Image.new('RGBA', (16, 16), (0, 0, 0, 255))
            for layer in range(per // 4):
                for k in range(4):
                    e = ents[layer * 4 + k]
                    ti, hf, vf, pal = e & 0x3FF, (e >> 10) & 1, (e >> 11) & 1, e >> 12
                    tsx, tl = (pri, ti) if ti < NT else (sec, ti - NT)
                    timg = tile_img(tsx, tl, pals[pal], hf, vf, cache)
                    mt.alpha_composite(timg, ((k % 2) * 8, (k // 2) * 8))
            mcache[mid] = mt
        img.alpha_composite(mcache[mid], ((i % w) * 16, (i // w) * 16))
    img = img.resize((w * 16 * scale // 2, h * 16 * scale // 2), Image.NEAREST) if scale != 2 else img
    s = img.width // w          # pixels per tile
    d = ImageDraw.Draw(img)
    for o in m.get('object_events') or []:
        if o.get('type') == 'clone':
            continue
        cx, cy = o['x'] * s + s // 2, o['y'] * s + s // 2
        d.ellipse((cx - s // 5, cy - s // 5, cx + s // 5, cy + s // 5), fill=(160, 160, 160, 255), outline=(0, 0, 0, 255))
    for e in m.get('warp_events') or []:
        d.rectangle((e['x'] * s + 2, e['y'] * s + 2, e['x'] * s + s - 3, e['y'] * s + s - 3), outline=(0, 255, 255, 255), width=2)
    # grid every tile (faint) and labels every 5
    pad = 18
    canvas = Image.new('RGBA', (img.width + pad, img.height + pad), (24, 24, 24, 255))
    canvas.alpha_composite(img, (pad, pad))
    d = ImageDraw.Draw(canvas)
    try:
        font = ImageFont.load_default(size=11)
    except TypeError:
        font = ImageFont.load_default()
    for x in range(w + 1):
        col = (255, 255, 255, 90) if x % 5 else (255, 255, 0, 160)
        d.line((pad + x * s, pad, pad + x * s, pad + h * s), fill=col, width=1)
        if x < w and x % 5 == 0:
            d.text((pad + x * s + 1, 2), str(x), fill=(255, 255, 0, 255), font=font)
    for y in range(h + 1):
        col = (255, 255, 255, 90) if y % 5 else (255, 255, 0, 160)
        d.line((pad, pad + y * s, pad + w * s, pad + y * s), fill=col, width=1)
        if y < h and y % 5 == 0:
            d.text((1, pad + y * s + 1), str(y), fill=(255, 255, 0, 255), font=font)
    for mk in marks or []:
        x0, y0 = pad + mk['x'] * s, pad + mk['y'] * s
        colour = tuple(mk.get('colour', (255, 60, 60))) + (255,)
        d.rectangle((x0 + 1, y0 + 1, x0 + s - 2, y0 + s - 2), outline=colour, width=3)
        if mk.get('label'):
            tw = d.textlength(mk['label'], font=font)
            d.rectangle((x0 + s // 2 - tw / 2 - 2, y0 - 13, x0 + s // 2 + tw / 2 + 2, y0 - 1), fill=(0, 0, 0, 200))
            d.text((x0 + s // 2 - tw / 2, y0 - 13), mk['label'], fill=colour, font=font)
    canvas.convert('RGB').save(out)
    return canvas.size


if __name__ == '__main__':
    marks = json.load(open(sys.argv[4])) if len(sys.argv) > 4 else None
    print(render(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 2, marks))
