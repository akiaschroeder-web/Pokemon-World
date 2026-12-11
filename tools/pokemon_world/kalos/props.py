# Pokémon World: the Kalos update's Hyperspace props (drawn): the ring, the Zygarde Cube, a Zygarde Cell.
# 9 frames each in the overworld layout; frames 3 and 4 are what "walk in place, facing down" shows, so
# a prop with that movement type twinkles (0, 3, 0, 4).
import math, os
from PIL import Image, ImageDraw
R = '/home/akias/Pokemon-World/'
OW = R + 'graphics/object_events/pics/people/pw_kalos/'
PAL = R + 'graphics/object_events/palettes/'
T = (115, 197, 164)   # transparent

def save(name, frames, w, pal):
    pal = [T] + pal
    pal += [(0, 0, 0)] * (16 - len(pal))
    im = Image.new('P', (w * 9, 32), 0)
    flat = []
    for c in pal: flat += list(c)
    im.putpalette(flat + [0] * (768 - len(flat)))
    for k, f in enumerate(frames):
        im.paste(f, (k * w, 0))
    im.save(OW + name + '.png')
    with open(PAL + f'pw_kalos_{name}.pal', 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join(f'{r} {g} {b}\n' for r, g, b in pal))

def frame(w):
    f = Image.new('P', (w, 32), 0)
    return f, ImageDraw.Draw(f)

# ring: the user's Hyperspace ring (kalos/ring_source.png, supplied by the project's owner), made round, 30 px,
# turned 45 degrees a frame (frames 0-7; its graphics info loops them: kalos_world.py)
def ring_frames():
    src = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ring_source.png')).convert('RGBA')
    w, h = src.size
    px = src.load()
    # its white background (flooded in from the corners) is transparent
    todo = [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        r, g, b, _ = px[x, y]
        if min(r, g, b) < 225:
            continue
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in seen:
                seen.add((nx, ny))
                todo.append((nx, ny))
    src = src.crop(src.getbbox()).resize((240, 240), Image.LANCZOS)
    rgb = []
    for k in range(8):
        f = src.rotate(-45 * k, Image.BICUBIC).resize((30, 30), Image.LANCZOS)
        rgb.append(f)
    # one palette for all: 15 colours from the frames' opaque pixels
    strip = Image.new('RGB', (30 * 8, 30), (0, 0, 0))
    for k, f in enumerate(rgb):
        strip.paste(f.convert('RGB'), (30 * k, 0))
    q = strip.quantize(15, method=Image.MEDIANCUT)
    qp = q.getpalette()[:45]
    pal = [tuple(qp[i:i + 3]) for i in range(0, 45, 3)]
    out = []
    for k, f in enumerate(rgb):
        fr = Image.new('P', (32, 32), 0)
        a = f.split()[3]
        qi = q.crop((30 * k, 0, 30 * k + 30, 30))
        for y in range(30):
            for x in range(30):
                if a.getpixel((x, y)) >= 128:
                    fr.putpixel((x + 1, y + 1), qi.getpixel((x, y)) + 1)
        out.append(fr)
    return out + [out[0]], pal
rf, rpal = ring_frames()
save('ring', rf, 32, rpal)


# the Hyperspace Ring's bag icon: the same picture, 22 px in a 24x24 icon (graphics/items/)
def ring_icon():
    src = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ring_source.png')).convert('RGBA')
    w, h = src.size
    px = src.load()
    todo = [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        r, g, b, _ = px[x, y]
        if min(r, g, b) < 225:
            continue
        px[x, y] = (0, 0, 0, 0)
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in seen:
                seen.add((nx, ny))
                todo.append((nx, ny))
    f = src.crop(src.getbbox()).resize((22, 22), Image.LANCZOS)
    q = f.convert('RGB').quantize(15, method=Image.MEDIANCUT)
    qp = q.getpalette()[:45]
    pal = [T] + [tuple(qp[i:i + 3]) for i in range(0, 45, 3)]
    icon = Image.new('P', (24, 24), 0)
    flat = []
    for c in pal:
        flat += list(c)
    icon.putpalette(flat + [0] * (768 - len(flat)))
    a = f.split()[3]
    for y in range(22):
        for x in range(22):
            if a.getpixel((x, y)) >= 128:
                icon.putpixel((x + 1, y + 1), q.getpixel((x, y)) + 1)
    icon.save(R + 'graphics/items/icons/hyperspace_ring.png')
    with open(R + 'graphics/items/icon_palettes/hyperspace_ring.pal', 'w', newline='\r\n') as fh:
        fh.write('JASC-PAL\n0100\n16\n' + ''.join(f'{r} {g} {b}\n' for r, g, b in pal))
ring_icon()

# cube: 1 near-black, 2 dark green, 3 green, 4 light green, 5 white
def hexagon(d, cx, cy, r, col):
    pts = [(cx + r * math.cos(math.pi / 3 * i + math.pi / 6), cy + r * math.sin(math.pi / 3 * i + math.pi / 6)) for i in range(6)]
    d.polygon(pts, fill=col)
def cube(glow):
    f, d = frame(16)
    d.rectangle((2, 18, 13, 29), fill=1)
    d.line((2, 18, 13, 18), fill=2); d.line((2, 29, 13, 29), fill=2)
    d.line((2, 18, 2, 29), fill=2); d.line((13, 18, 13, 29), fill=2)
    hexagon(d, 7.5, 23.5, 4, 3 if glow else 2)
    hexagon(d, 7.5, 23.5, 2, 4 if glow else 3)
    if glow == 2: f.putpixel((7, 23), 5)
    return f
c0, c3, c4 = cube(0), cube(1), cube(2)
save('cube', [c0, c0, c0, c3, c4, c0, c0, c0, c0], 16,
     [(16, 24, 16), (24, 88, 40), (56, 184, 72), (160, 248, 136), (255, 255, 255)])

# cell: 1 dark green, 2 green, 3 light green, 4 white; a twinkle on the ground
def cell(size):
    f, d = frame(16)
    cx, cy = 8, 26
    for i in range(-size, size + 1):
        f.putpixel((cx + i, cy), 2 if abs(i) < size else 1)
        f.putpixel((cx, cy + i), 2 if abs(i) < size else 1)
    if size >= 2:
        for dx, dy in ((1, 1), (-1, 1), (1, -1), (-1, -1)): f.putpixel((cx + dx, cy + dy), 3)
    f.putpixel((cx, cy), 4 if size >= 3 else 3)
    f.putpixel((cx - 1, cy + 4), 1); f.putpixel((cx + 1, cy + 4), 1)   # its little shadow
    return f
e0, e3, e4 = cell(2), cell(3), cell(1)
save('cell', [e0, e0, e0, e3, e4, e0, e0, e0, e0], 16,
     [(16, 96, 40), (64, 200, 88), (168, 255, 160), (255, 255, 255)])
print('ok')
