#!/usr/bin/env python3
"""Pokémon World: the Alola story's art, converted from the owner's sheets in graphics/alola_wip/.

Writes trainer front pics (64x64, 16 colours), Hau/Lillie/Gladion back pics (5 frames of 64x64),
overworld sprites (9 frames, 16x32 or 32x32, own palette each) and the Ultra Wormhole objects,
then the C glue between "BEGIN PW_ALOLA_GFX" / "END PW_ALOLA_GFX" markers.

Run from the repo root:  python3 tools/pokemon_world/alola_gfx.py
"""
import os, re
import numpy as np
from PIL import Image
from scipy import ndimage

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SRC = os.path.join(ROOT, 'graphics/alola_wip/source')
CONV = os.path.join(ROOT, 'graphics/alola_wip/converted')
FRONT_DIR = 'graphics/trainers/front_pics'
BACK_DIR = 'graphics/trainers/back_pics'
OW_DIR = 'graphics/object_events/pics/people/pw_alola'
PAL_DIR = 'graphics/object_events/palettes'

# ---------------------------------------------------------------- helpers

def load(name, frame=0):
    im = Image.open(os.path.join(SRC, name))
    if getattr(im, 'n_frames', 1) > 1:
        im.seek(frame)
    return np.array(im.convert('RGBA'))


def key_out(a, color=None):
    """Make the background transparent: exact `color` (default: the corner) flood-filled from the edges."""
    a = a.copy()
    if color is None:
        color = a[0, 0, :3]
    same = (np.abs(a[..., :3].astype(int) - np.array(color)).sum(2) <= 6) & (a[..., 3] > 0)
    lab, _ = ndimage.label(same)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    a[np.isin(lab, list(edge)), 3] = 0
    return a


def native(a, f, off=(0, 0)):
    """Undo an f-times upscale (sampling each block's centre)."""
    if f == 1:
        return a
    return a[off[1] + f // 2::f, off[0] + f // 2::f]


def trim(a):
    ys, xs = np.nonzero(a[..., 3] > 127)
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def biggest_blob(a):
    m = a[..., 3] > 127
    lab, n = ndimage.label(ndimage.binary_dilation(m, iterations=2))
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    keep = lab == (int(np.argmax(sizes)) + 1)
    a = a.copy()
    a[~keep, 3] = 0
    return trim(a)


def palette_for(pixels, n):
    """n colours for an (N,3) pixel list: median cut, then a few k-means passes."""
    px = pixels.reshape(-1, 3).astype(float)
    uniq = np.unique(px, axis=0)
    if len(uniq) <= n:
        return uniq
    strip = Image.fromarray(px.astype('uint8').reshape(1, -1, 3), 'RGB')
    q = strip.quantize(colors=n, method=Image.Quantize.MEDIANCUT)
    C = np.array(q.getpalette()[:n * 3], float).reshape(-1, 3)
    for _ in range(6):
        L = ((px[:, None] - C[None]) ** 2).sum(2).argmin(1)
        for j in range(len(C)):
            if (L == j).any():
                C[j] = px[L == j].mean(0)
    return C


def nearest(rgb, C):
    return ((rgb[..., None, :].astype(float) - C[None, None]) ** 2).sum(-1).argmin(-1)


def save_indexed(path, idx, C, bg=(115, 197, 164)):
    pal = [tuple(bg)] + [tuple(int(round(v)) for v in c) for c in C]
    pal += [(0, 0, 0)] * (16 - len(pal))
    flat = [v for t in pal for v in t]
    im = Image.fromarray(idx.astype(np.uint8), 'P')
    im.putpalette(flat + [0] * (768 - len(flat)))
    os.makedirs(os.path.dirname(os.path.join(ROOT, path)), exist_ok=True)
    im.save(os.path.join(ROOT, path))
    return pal


def quantize_frames(frames, n=15, reserve_dark=False):
    """frames: list of RGBA arrays (same size). Returns indexed frames + palette (index 0 transparent)."""
    opaque = np.concatenate([f[..., :3][f[..., 3] > 127] for f in frames])
    C = palette_for(opaque, n)
    out = []
    for f in frames:
        idx = nearest(f[..., :3], C) + 1
        idx[f[..., 3] <= 127] = 0
        out.append(idx)
    return out, C


def shrink(a, s):
    """Downscale RGBA pixel art by s (<1) keeping its dark line art and outline."""
    h, w = a.shape[:2]
    W, H = max(1, round(w * s)), max(1, round(h * s))
    fig = a[..., 3] > 127
    rgb = a[..., :3].astype(float)
    lum = rgb.mean(2) * fig + 255 * ~fig
    line = fig & (lum < 90) & (ndimage.maximum_filter(lum, size=3) - lum > 35)
    fm = fig & ~line

    def box(x):
        return np.array(Image.fromarray(x).resize((W, H), Image.BOX)).astype(float)
    Fr = np.dstack([box((rgb[..., k] * fm).astype('uint8')) for k in range(3)])
    Fm = box((fm * 255).astype('uint8')) / 255
    Ar = np.dstack([box((rgb[..., k] * fig).astype('uint8')) for k in range(3)])
    Al = box((fig * 255).astype('uint8')) / 255
    Lf = box((line * 255).astype('uint8')) / 255
    col = np.where(Fm[..., None] > 0.08, Fr / np.maximum(Fm, 1e-3)[..., None],
                   Ar / np.maximum(Al, 1e-3)[..., None]).clip(0, 255)
    m = Al > 0.45
    dark = rgb[line].mean(0) if line.any() else np.array([24, 20, 28.])
    col[m & (Lf >= 0.3)] = dark
    edge = m & ~ndimage.binary_erosion(m, border_value=0)
    col[edge] = dark
    out = np.zeros((H, W, 4), np.uint8)
    out[..., :3] = col.astype(np.uint8)
    out[..., 3] = m * 255
    # drop specks
    lab, n = ndimage.label(m, structure=np.ones((3, 3)))
    for i, sz in enumerate(ndimage.sum(m, lab, range(1, n + 1))):
        if sz <= 2:
            out[lab == i + 1, 3] = 0
    return out


def place(a, W, H, bottom=None, cx=None):
    """Put a trimmed RGBA sprite in a WxH canvas, centred, feet on row `bottom`."""
    bottom = H - 1 if bottom is None else bottom
    h, w = a.shape[:2]
    out = np.zeros((H, W, 4), np.uint8)
    x0 = (W - w) // 2 if cx is None else int(round(cx - w / 2))
    y0 = bottom + 1 - h
    sy0, sx0 = max(0, -y0), max(0, -x0)
    y0, x0 = max(0, y0), max(0, x0)
    hh, ww = min(h - sy0, H - y0), min(w - sx0, W - x0)
    out[y0:y0 + hh, x0:x0 + ww] = a[sy0:sy0 + hh, sx0:sx0 + ww]
    return out


# ---------------------------------------------------------------- trainer front pics

def lineup(i):
    boxes = [(9, 21, 40, 101), (50, 11, 110, 101), (112, 25, 179, 101), (182, 18, 239, 101), (239, 21, 281, 101),
             (280, 15, 326, 101), (325, 34, 388, 101), (392, 24, 436, 101), (440, 19, 474, 101), (480, 11, 517, 101),
             (520, 27, 566, 101), (573, 6, 614, 101), (622, 29, 664, 101), (669, 15, 721, 101)]
    x0, y0, x1, y1 = boxes[i]
    return biggest_blob(load('alola_lineup_trainers.png')[y0:y1, x0:x1])


def crop(name, box, f=1, bg=None, frame=0):
    a = load(name, frame)
    if bg is not False:
        a = key_out(a, bg)
    x0, y0, x1, y1 = box
    return biggest_blob(native(a[y0:y1, x0:x1], f))


def skull_grunt(i):
    a = np.array(Image.open(os.path.join(SRC, 'skull_grunts_trainer.jpg')).convert('RGB').resize((80, 80), Image.BOX))
    rgba = np.dstack([a, np.full(a.shape[:2], 255, np.uint8)])
    white = a.astype(int).min(2) > 228
    lab, _ = ndimage.label(white)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    rgba[np.isin(lab, list(edge)), 3] = 0
    half = rgba[:, :38] if i == 0 else rgba[:, 36:]
    return biggest_blob(half)


FRONTS = {
    # name: callable returning the native RGBA sprite
    'ilima': lambda: lineup(0), 'hala': lambda: lineup(1), 'lana': lambda: lineup(2), 'kiawe': lambda: lineup(3),
    'mallow': lambda: lineup(4), 'olivia': lambda: lineup(5), 'sophocles': lambda: lineup(6),
    'acerola': lambda: lineup(7), 'nanu': lambda: lineup(8), 'mina': lambda: lineup(9), 'hapu': lambda: lineup(10),
    'molayne': lambda: lineup(11), 'kahili': lambda: lineup(12), 'kukui': lambda: lineup(13),
    'hau': lambda: crop('hau_trainer.png', (0, 0, 320, 320), 4),
    'lillie': lambda: crop('lillie_trainer.png', (0, 0, 320, 320), 4),
    'plumeria': lambda: crop('plumeria_trainer.png', (0, 0, 320, 320), 4),
    'faba': lambda: crop('faba_trainer.png', (0, 0, 320, 320), 4),
    'gladion': lambda: crop('gladion_sheet.png', (261, 276, 311, 390), 2, bg=False),
    'guzma': lambda: crop('guzma_trainer.png', (9, 74, 59, 156), 1, bg=False),
    'lusamine': lambda: crop('lusamine_trainer_Mid117.png', (2, 2, 39, 66), 1, bg=False),
    'aether_m': lambda: crop('aether_grunts_trainer_Mid117.png', (2, 4, 44, 69), 1, bg=False),
    'aether_f': lambda: crop('aether_grunts_trainer_Mid117.png', (47, 2, 97, 69), 1, bg=False),
    'skull_grunt_f': lambda: skull_grunt(0),
    'skull_grunt_m': lambda: skull_grunt(1),
}


def make_front(name):
    a = FRONTS[name]()
    h, w = a.shape[:2]
    s = min(1.0, 63 / h, 64 / w)
    if s < 0.999:
        a = shrink(a, s)
        a = trim(a)
    canvas = place(a, 64, 64, bottom=63)
    (idx,), C = quantize_frames([canvas])
    save_indexed(f'{FRONT_DIR}/pw_alola_{name}.png', idx, C)


# ---------------------------------------------------------------- back pics

def make_backs():
    for n in ('hau', 'lillie'):
        im = Image.open(os.path.join(CONV, f'{n}_back.png'))
        os.makedirs(os.path.join(ROOT, BACK_DIR), exist_ok=True)
        im.save(os.path.join(ROOT, BACK_DIR, f'pw_alola_{n}.png'))
    a = load('gladion_sheet.png')
    boxes = [(3, 392, 43, 446), (65, 392, 128, 446), (134, 392, 189, 446), (196, 392, 258, 446)]
    frames = []
    for (x0, y0, x1, y1) in boxes:
        f = biggest_blob(a[y0:y1, x0:x1])
        frames.append(f)
    # anchor each pose on its head (the topmost rows), so the body does not jump between frames
    def head_cx(f):
        ys, xs = np.nonzero(f[:10, :, 3] > 127)
        return xs.mean()
    out = []
    for f in [frames[0], frames[1], frames[2], frames[3], frames[3]]:
        out.append(place(f, 64, 64, bottom=63, cx=f.shape[1] / 2 + 32 - head_cx(f) + head_cx(f)))
    # centre by head: shift so each head sits at x=30
    outs = []
    for f in [frames[0], frames[1], frames[2], frames[3], frames[3]]:
        cx = 30 + f.shape[1] / 2 - head_cx(f)
        outs.append(place(f, 64, 64, bottom=63, cx=cx))
    idx, C = quantize_frames(outs)
    save_indexed(f'{BACK_DIR}/pw_alola_gladion.png', np.concatenate(idx, 0), C)


# ---------------------------------------------------------------- overworlds
# GBA order: 0 S, 1 N, 2 W, 3 S-walk1, 4 S-walk2, 5 N-walk1, 6 N-walk2, 7 W-walk1, 8 W-walk2

def rpg4x4(name, f):
    """RPG Maker sheet: rows down/left/right/up, columns stand/step/stand/step."""
    a = load(name)
    a = native(a, f)
    h, w = a.shape[:2]
    fw, fh = w // 4, h // 4
    cell = lambda r, c: a[r * fh:(r + 1) * fh, c * fw:(c + 1) * fw]
    return [cell(0, 0), cell(3, 0), cell(1, 0), cell(0, 1), cell(0, 3), cell(3, 1), cell(3, 3), cell(1, 1), cell(1, 3)]


def strip7(name, row_y, xs, w=16, crop_h=30):
    """HGSS-style 7-frame rows: down, up, left, down-walk, up-walk, left-walk1, left-walk2."""
    a = load(name)
    y0 = row_y[1] + 1 - crop_h
    fr = [a[y0:row_y[1] + 1, x:x + w] for x in xs]
    flip = lambda f: f[:, ::-1]
    return [fr[0], fr[1], fr[2], fr[3], flip(fr[3]), fr[4], flip(fr[4]), fr[5], fr[6]]


def cells(a, xs, y1, w, crop_h=30):
    y0 = y1 + 1 - crop_h
    return [a[y0:y1 + 1, x:x + w] for x in xs]


def native_auto(a, f):
    """Undo an f-times upscale whose grid may not start at 0: pick the offset with the most uniform blocks."""
    best = None
    for oy in range(f):
        for ox in range(f):
            b = a[oy:, ox:]
            h, w = (b.shape[0] // f) * f, (b.shape[1] // f) * f
            blk = b[:h, :w].reshape(h // f, f, w // f, f, 4).astype(int)
            err = np.abs(blk - blk[:, :1, :, :1]).sum()
            if best is None or err < best[0]:
                best = (err, ox, oy)
    _, ox, oy = best
    return a[oy + f // 2::f, ox + f // 2::f]


def kahuna(col):
    """The animated GIF (3x): each GIF frame shows every character facing down, sideways (right) and up."""
    regions = {'acerola': (15, 15, 200, 100), 'hala': (222, 12, 412, 100), 'nanu': (15, 115, 200, 192),
               'olivia': (222, 115, 412, 192), 'hapu': (115, 208, 315, 290)}
    x0, y0, x1, y1 = regions[col]
    out = {}
    for gf in (0, 1, 3):
        a = load('kahunas_acerola_overworld.gif', gf)[y0:y1, x0:x1]
        a = native_auto(a, 3)
        m = a[..., 3] > 127
        lab, n = ndimage.label(ndimage.binary_dilation(m, iterations=1))
        objs = sorted([s for s in ndimage.find_objects(lab) if (s[0].stop - s[0].start) > 8],
                      key=lambda s: s[1].start)[:3]
        out[gf] = [biggest_blob(a[s]) for s in objs]
    d0, s0, u0 = out[0]
    d1, s1, u1 = out[1]
    d3, s3, u3 = out[3]
    # the GIF's sideways figures already face left, which is what the game wants for its side frames (it mirrors
    # them for right); mirroring them here made Hala, Olivia, Nanu, Hapu and Acerola walk backwards
    return [d0, u0, s0, d1, d3, u1, u3, s1, s3]


def gladion_ow():
    a = native(load('gladion_sheet.png'), 2)
    g = lambda row_y1, c: biggest_blob(a[row_y1 - 24:row_y1, c * 16 + 0:(c + 1) * 16 + 1])
    # rows end at y 31, 64, 96 (native); columns on a 16.5-pixel grid
    def col(row_y1, c):
        x0 = int(round(c * 16.5))
        return biggest_blob(a[row_y1 - 25:row_y1, x0:x0 + 17])
    F, B, S = 31, 64, 96
    return [col(F, 0), col(B, 0), col(S, 0), col(F, 1), col(F, 2), col(B, 1), col(B, 2), col(S, 1), col(S, 2)]


SKULL = 'skull_overworld_sheet_Silentninja_ShiningStar5022.png'
AETHER = 'aether_faba_wicke_overworld_Silentninja_ShiningStar5022.png'


def strip_auto(name, y_range, n=7, maxw=40, pitch=None):
    """Split one row of a native sheet into its first n sprites (left to right)."""
    a = load(name)
    y0, y1 = y_range
    blk = a[y0:y1]
    m = blk[..., 3] > 127
    colhas = m.any(0)
    # split into runs of occupied columns; split overly wide runs in two
    runs, x = [], 0
    while x < len(colhas):
        if colhas[x]:
            s = x
            while x < len(colhas) and colhas[x]:
                x += 1
            runs.append((s, x))
        x += 1
    spr = []
    for s, e in runs:
        k = max(1, round((e - s) / pitch)) if pitch else (2 if e - s > maxw else 1)
        edges = [round(s + (e - s) * i / k) for i in range(k + 1)]
        spr += list(zip(edges[:-1], edges[1:]))
    fr = [trim(blk[:, s:e]) for s, e in spr][:n]
    flip = lambda f: f[:, ::-1]
    return [fr[0], fr[1], fr[2], fr[3], flip(fr[3]), fr[4], flip(fr[4]), fr[5], fr[6]]


OVERWORLDS = {
    'kukui': lambda: rpg4x4('kukui_overworld.png', 2), 'kiawe': lambda: rpg4x4('kiawe_overworld.png', 4),
    'lillie': lambda: rpg4x4('lillie_overworld.png', 2), 'ilima': lambda: rpg4x4('ilima_overworld.png', 4),
    'kahili': lambda: rpg4x4('kahili_overworld.png', 4), 'molayne': lambda: rpg4x4('molayne_overworld.png', 4),
    'lana': lambda: rpg4x4('lana_overworld.png', 2), 'lusamine': lambda: rpg4x4('lusamine_overworld.png', 2),
    'mallow': lambda: rpg4x4('mallow_overworld.png', 2), 'mina': lambda: rpg4x4('mina_overworld.png', 2),
    'skull_grunt_m': lambda: strip_auto(SKULL, (8, 34), pitch=18.5),
    'skull_grunt_f': lambda: strip_auto(SKULL, (34, 57), pitch=18.5),
    'plumeria': lambda: strip_auto(SKULL, (58, 85)),
    'guzma': lambda: strip_auto(SKULL, (163, 188), pitch=18.5),   # the white-haired row (88-118 is a blond extra)
    'aether_m': lambda: strip_auto(AETHER, (2, 28), pitch=18.5),
    'aether_f': lambda: strip_auto(AETHER, (29, 56), pitch=18.5),
    'faba': lambda: strip_auto(AETHER, (56, 81), pitch=18.5),
    'wicke': lambda: strip_auto(AETHER, (82, 107), pitch=18.5),
    'acerola': lambda: kahuna('acerola'), 'hala': lambda: kahuna('hala'), 'nanu': lambda: kahuna('nanu'),
    'olivia': lambda: kahuna('olivia'), 'hapu': lambda: kahuna('hapu'),
    'gladion': gladion_ow,
}
PREMADE_OW = {'hau': ('hau_overworld_32x32.png', 32), 'sophocles': ('sophocles_overworld.png', 16)}


def make_overworld(name):
    if name in PREMADE_OW:
        f, w = PREMADE_OW[name]
        im = Image.open(os.path.join(CONV, f))
        a = np.array(im)
        pal = np.array(im.getpalette()[:48]).reshape(16, 3)
        frames = [a[:, k * w:(k + 1) * w] for k in range(9)]
        idx = np.concatenate(frames, 1)
        save_indexed(f'{OW_DIR}/{name}.png', idx, pal[1:16])
        write_pal(name, [tuple(pal[0])] + [tuple(c) for c in pal[1:16]])
        return w
    frames = [trim(f) if (f[..., 3] > 127).any() else f for f in OVERWORLDS[name]()]
    w = 16 if max(f.shape[1] for f in frames) <= 16 else 32
    placed = [place(f, w, 32, bottom=30) for f in frames]
    idx, C = quantize_frames(placed)
    pal = save_indexed(f'{OW_DIR}/{name}.png', np.concatenate(idx, 1), C)
    write_pal(name, pal)
    return w


def write_pal(name, pal):
    pal = list(pal) + [(0, 0, 0)] * (16 - len(pal))
    with open(os.path.join(ROOT, PAL_DIR, f'pw_alola_{name}.pal'), 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join(f'{int(r)} {int(g)} {int(b)}\n' for r, g, b in pal[:16]))


def make_wormholes():
    im = np.array(Image.open(os.path.join(CONV, 'ultra_wormhole_32x32_9frames.png')).convert('RGBA'))
    frames = [im[:, k * 32:(k + 1) * 32] for k in range(9)]
    idx, C = quantize_frames(frames)
    pal = save_indexed(f'{OW_DIR}/ultra_wormhole.png', np.concatenate(idx, 1), C)
    write_pal('ultra_wormhole', pal)
    # the way back out of an Ultra Space world: the same portal, upside down
    pal = save_indexed(f'{OW_DIR}/ultra_wormhole_out.png', np.concatenate([np.flipud(f) for f in idx], 1), C)
    write_pal('ultra_wormhole_out', pal)
    # the giant wormhole: the source's 9 frames on a 4-wide grid of 132-pixel cells (2x), each shrunk to 64x64
    src = load('ultra_wormhole.png')
    big = []
    for k in range(9):
        x, y = (k % 4) * 132, (k // 4) * 132
        f = native(src[y:y + 132, x:x + 132], 2)
        f = np.array(Image.fromarray(f).resize((64, 64), Image.BOX))
        f[..., 3] = (f[..., 3] > 110) * 255
        big.append(f)
    idx, C = quantize_frames(big)
    pal = save_indexed(f'{OW_DIR}/giant_wormhole.png', np.concatenate(idx, 1), C)
    write_pal('giant_wormhole', pal)


# ---------------------------------------------------------------- C glue

OW_NAMES = ['kukui', 'hau', 'lillie', 'gladion', 'lusamine', 'guzma', 'plumeria', 'skull_grunt_m', 'skull_grunt_f',
            'aether_m', 'aether_f', 'faba', 'wicke', 'ilima', 'kiawe', 'lana', 'mallow', 'sophocles', 'acerola',
            'mina', 'hala', 'olivia', 'nanu', 'hapu', 'molayne', 'kahili']
FRONT_NAMES = ['kukui', 'hau', 'lillie', 'gladion', 'lusamine', 'guzma', 'plumeria', 'skull_grunt_m', 'skull_grunt_f',
               'aether_m', 'aether_f', 'faba', 'ilima', 'kiawe', 'lana', 'mallow', 'sophocles', 'acerola', 'mina',
               'hala', 'olivia', 'nanu', 'hapu', 'molayne', 'kahili']
BACK_NAMES = ['hau', 'lillie', 'gladion']
PAL_TAG_BASE = 0x1F80


def camel(n):
    return ''.join(p.capitalize() for p in n.split('_'))


def replace_block(path, text, start_pat, before=None, tag=''):
    """Put `text` between "BEGIN PW_ALOLA_GFX <tag>" / "END PW_ALOLA_GFX <tag>" markers (each block in a file has
    its own tag), replacing an earlier run's block, else inserting it at `start_pat`."""
    p = os.path.join(ROOT, path)
    s = open(p, encoding='utf-8').read()
    begin, end = f'// BEGIN PW_ALOLA_GFX {tag}', f'// END PW_ALOLA_GFX {tag}'
    block = f'{begin} (generated by tools/pokemon_world/alola_gfx.py)\n{text}{end}\n'
    if begin + ' (' in s:
        s = re.sub(re.escape(begin) + r' \(.*?' + re.escape(end) + r'\n', lambda m: block, s, flags=re.S)
    else:
        i = s.index(start_pat)
        if not before:
            i += len(start_pat)
        s = s[:i] + block + s[i:]
    open(p, 'w', encoding='utf-8').write(s)


def glue(widths):
    objs = OW_NAMES + ['ultra_wormhole', 'giant_wormhole', 'ultra_wormhole_out']
    enum = ''.join(f'    OBJ_EVENT_GFX_PW_ALOLA_{n.upper()},\n' for n in objs)
    replace_block('include/constants/event_objects.h', enum, '    NUM_OBJ_EVENT_GFX,', before=True, tag='GFX_IDS')
    tags = ''.join(f'#define OBJ_EVENT_PAL_TAG_PW_ALOLA_{n.upper():<20} 0x{PAL_TAG_BASE + i:04X}\n'
                   for i, n in enumerate(objs))
    replace_block('include/constants/event_objects.h', tags, '#define OBJ_EVENT_PAL_TAG_PW_LEAF_LG_REFLECTION           0x1F6D\n', tag='PAL_TAGS')
    pics = ''
    for n in objs:
        w = widths[n]
        pics += (f'const u32 gObjectEventPic_PwAlola{camel(n)}[] = INCGFX_U32("{OW_DIR}/{n}.png", ".4bpp", '
                 f'"-mwidth {w // 8} -mheight {4 if n != "giant_wormhole" else 8}");\n'
                 f'const u16 gObjectEventPal_PwAlola{camel(n)}[] = INCGFX_U16("{PAL_DIR}/pw_alola_{n}.pal", ".gbapal");\n')
    replace_block('src/data/object_events/object_event_graphics.h', pics,
                  'const u16 gObjectEventPal_PwZinnia[] = INCGFX_U16("graphics/object_events/palettes/pw_zinnia.pal", ".gbapal");\n')
    tables = ''
    for n in objs:
        w = widths[n]
        h = 32 if n != 'giant_wormhole' else 64
        tables += f'static const struct SpriteFrameImage sPicTable_PwAlola{camel(n)}[] = {{\n'
        tables += ''.join(f'    overworld_frame(gObjectEventPic_PwAlola{camel(n)}, {w // 8}, {h // 8}, {k}),\n'
                          for k in range(9))
        tables += '};\n\n'
    replace_block('src/data/object_events/object_event_anims.h',
                  'static const union AnimCmd sAnim_PwAlolaWormhole[] =\n{\n'
                  + ''.join(f'    ANIMCMD_FRAME({k}, 6),\n' for k in range(9))
                  + '    ANIMCMD_JUMP(0),\n};\n\nstatic const union AnimCmd *const sAnimTable_PwAlolaWormhole[] = {\n'
                  + '    [0 ... 20] = sAnim_PwAlolaWormhole,\n};\n',
                  'static const union AnimCmd *const sAnimTable_Inanimate[] = {', before=True)
    replace_block('src/data/object_events/object_event_pic_tables.h', tables,
                  'static const struct SpriteFrameImage sPicTable_PwZinnia[] = {', before=True)
    infos = ''
    for n in objs:
        w = widths[n]
        h = 32 if n != 'giant_wormhole' else 64
        wormhole = 'wormhole' in n
        infos += (f'const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlola{camel(n)} = {{\n'
                  f'    .tileTag = TAG_NONE,\n    .paletteTag = OBJ_EVENT_PAL_TAG_PW_ALOLA_{n.upper()},\n'
                  f'    .reflectionPaletteTag = OBJ_EVENT_PAL_TAG_NONE,\n    .size = {w * h // 2},\n'
                  f'    .width = {w},\n    .height = {h},\n    .paletteSlot = PALSLOT_NPC_SPECIAL,\n'
                  f'    .shadowSize = {"SHADOW_SIZE_M" if not wormhole else "SHADOW_SIZE_S"},\n'
                  f'    .inanimate = {"TRUE" if wormhole else "FALSE"},\n    .compressed = FALSE,\n'
                  f'    .tracks = {"TRACKS_NONE" if wormhole else "TRACKS_FOOT"},\n'
                  f'    .oam = &gObjectEventBaseOam_{w}x{h},\n    .subspriteTables = sOamTables_{w}x{h},\n'
                  f'    .anims = {"sAnimTable_PwAlolaWormhole" if wormhole else "sAnimTable_Standard"},\n'
                  f'    .images = sPicTable_PwAlola{camel(n)},\n}};\n\n')
    replace_block('src/data/object_events/object_event_graphics_info.h', infos,
                  '// Pokémon World: Zinnia (the user\'s 32x48 sprite', before=True)
    ext = ''.join(f'extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwAlola{camel(n)};\n'
                  for n in objs)
    replace_block('src/data/object_events/object_event_graphics_info_pointers.h', ext,
                  'extern const struct ObjectEventGraphicsInfo gObjectEventGraphicsInfo_PwZinnia;\n', tag='EXTERNS')
    ptrs = ''.join(f'    [OBJ_EVENT_GFX_PW_ALOLA_{n.upper()}] = &gObjectEventGraphicsInfo_PwAlola{camel(n)},\n'
                   for n in objs)
    replace_block('src/data/object_events/object_event_graphics_info_pointers.h', ptrs,
                  '    [OBJ_EVENT_GFX_PW_ZINNIA] = &gObjectEventGraphicsInfo_PwZinnia,\n', tag='POINTERS')
    pals = ''.join(f'    {{gObjectEventPal_PwAlola{camel(n)}, OBJ_EVENT_PAL_TAG_PW_ALOLA_{n.upper()}}},\n'
                   for n in objs)
    replace_block('src/event_object_movement.c', pals,
                  '{gObjectEventPal_PwZinnia,              OBJ_EVENT_PAL_TAG_PW_ZINNIA},\n')
    # trainer pics
    tp = ''.join(f'    TRAINER_PIC_PW_ALOLA_{n.upper()},\n' for n in FRONT_NAMES)
    replace_block('include/constants/trainers.h', tp, '    TRAINER_PIC_COUNT,', before=True)
    gfx = ''
    for n in FRONT_NAMES:
        gfx += (f'const u32 gTrainerFrontPic_PwAlola{camel(n)}[] = INCGFX_U32("{FRONT_DIR}/pw_alola_{n}.png", ".4bpp.smol");\n'
                f'const u16 gTrainerPalette_PwAlola{camel(n)}[] = INCGFX_U16("{FRONT_DIR}/pw_alola_{n}.png", ".gbapal");\n')
    for n in BACK_NAMES:
        gfx += (f'const u8 gTrainerBackPic_PwAlola{camel(n)}[] = INCGFX_U8("{BACK_DIR}/pw_alola_{n}.png", ".4bpp");\n'
                f'const u16 gTrainerBackPicPalette_PwAlola{camel(n)}[] = INCGFX_U16("{BACK_DIR}/pw_alola_{n}.png", ".gbapal");\n')
    replace_block('src/data/graphics/trainers.h', gfx,
                  'const u16 gTrainerPalette_Zinnia[] = INCGFX_U16("graphics/trainers/front_pics/zinnia.png", ".gbapal");\n',
                  tag='PICS')
    ent = ''
    for n in FRONT_NAMES:
        ent += f'    [TRAINER_PIC_PW_ALOLA_{n.upper()}] =\n    {{\n'
        ent += f'        .frontPic = TRAINER_FRONT_PIC(gTrainerFrontPic_PwAlola{camel(n)}, gTrainerPalette_PwAlola{camel(n)}),\n'
        if n in BACK_NAMES:
            ent += (f'        .backPic = TRAINER_BACK_PIC(5, gTrainerBackPic_PwAlola{camel(n)}, '
                    f'gTrainerBackPicPalette_PwAlola{camel(n)}, sBackAnims_Kanto),\n')
        ent += '    },\n'
    replace_block('src/data/graphics/trainers.h', ent, '    [TRAINER_PIC_ZINNIA] =', before=True, tag='TABLE')


def main():
    os.makedirs(os.path.join(ROOT, OW_DIR), exist_ok=True)
    for n in FRONT_NAMES:
        make_front(n)
    make_backs()
    widths = {n: make_overworld(n) for n in OW_NAMES}
    make_wormholes()
    widths['ultra_wormhole'] = 32
    widths['giant_wormhole'] = 64
    widths['ultra_wormhole_out'] = 32
    glue(widths)
    print('fronts', len(FRONT_NAMES), 'backs', len(BACK_NAMES), 'overworlds', widths)


if __name__ == '__main__':
    main()
