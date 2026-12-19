#!/usr/bin/env python3
"""Pokémon World: Miror B.'s walking sprite and battle picture.

    python3 tools/pokemon_world/miror_b_sprites.py

From the owner's pictures in graphics/side_story_wip/source/: gen3_ow_miror_b.png (2x, 16x24 cells) and
miror_b_front.png (a clean 3x enlargement), both read back to their own pixels.
"""
import os
from PIL import Image
import big_pics
import frontier_art as fa

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'graphics/side_story_wip/source')

frames = fa.gen3_sheet('gen3_ow_miror_b.png')
fa.save_overworld(fa.merge_twins(frames)[:12], 'miror_b.png', 'miror_b.pal')

im = Image.open(os.path.join(SRC, 'miror_b_front.png')).convert('RGBA')
small = Image.new('RGBA', (80, 80))
for y in range(80):
    for x in range(80):
        cell = {im.getpixel((x * 3 + i, y * 3 + j)) for i in range(3) for j in range(3)}
        assert len(cell) == 1, (x, y, cell)
        small.putpixel((x, y), cell.pop())
fig = small.crop(small.getbbox())
pic = Image.new('RGBA', (96, 96))
pic.alpha_composite(fig, ((96 - fig.width) // 2, 96 - fig.height))
out = os.path.join(ROOT, 'graphics/trainers/front_pics/pw_miror_b.png')
print(fig.size, 'joined:', big_pics.save_layered(pic, out))
print(big_pics.front_entry(out, 'gTrainerFrontPic_PwMirorB', 'gTrainerPalette_PwMirorB'))
