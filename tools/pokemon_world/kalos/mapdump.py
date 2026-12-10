"""Print maps as text grids: '#' blocked, '.' walkable, '~' water-ish elevation 1/ walkable other
elevation, letters = object events (legend below), W = warp, S = sign/bg event, T = coord trigger.
Usage (from the repo): python3 mapdump.py MapName [MapName ...]"""
import json
import struct
import sys

layouts = {l['id']: l for l in json.load(open('data/layouts/layouts.json'))['layouts'] if 'id' in l}
LET = 'ABCDEFGHIJKLMNOPQRSUVXYZabcdefghijklmnopqrstuvwxyz0123456789'


def dump(name):
    m = json.load(open('data/maps/%s/map.json' % name))
    lay = layouts[m['layout']]
    w, h = lay['width'], lay['height']
    raw = open(lay['blockdata_filepath'], 'rb').read()
    cells = struct.unpack('<%dH' % (w * h), raw[:w * h * 2])
    grid = [['#' if (c >> 10) & 3 else ('.' if (c >> 12) in (0, 3, 4) else ',') for c in cells[y * w:(y + 1) * w]]
            for y in range(h)]
    legend = []
    for i, o in enumerate(m.get('object_events') or []):
        if o.get('type') == 'clone':
            continue
        ch = LET[i % len(LET)]
        x, y = o['x'], o['y']
        if 0 <= x < w and 0 <= y < h:
            grid[y][x] = ch
        legend.append('%s (%d,%d) %s %s flag=%s' % (ch, x, y, o['graphics_id'].replace('OBJ_EVENT_GFX_', ''),
                                                 o.get('script', ''), o.get('flag', '0')))
    for e in m.get('warp_events') or []:
        grid[e['y']][e['x']] = 'W'
        legend.append('W (%d,%d) -> %s #%s' % (e['x'], e['y'], e['dest_map'], e['dest_warp_id']))
    for e in m.get('bg_events') or []:
        if 0 <= e['y'] < h and 0 <= e['x'] < w:
            grid[e['y']][e['x']] = 'S'
    for e in m.get('coord_events') or []:
        if 0 <= e['y'] < h and 0 <= e['x'] < w:
            grid[e['y']][e['x']] = 'T'
    print('== %s  %dx%d  layout %s' % (name, w, h, m['layout']))
    print('    ' + ''.join(str(x // 10) for x in range(w)))
    print('    ' + ''.join(str(x % 10) for x in range(w)))
    for y, row in enumerate(grid):
        print('%3d %s' % (y, ''.join(row)))
    for l in legend:
        print('  ' + l)
    print()


for n in sys.argv[1:]:
    dump(n)
