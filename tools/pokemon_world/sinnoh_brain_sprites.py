#!/usr/bin/env python3
"""Pokémon World: the walking sprites of Sinnoh's Frontier Brains and Lady Caitlin.

    python3 tools/pokemon_world/sinnoh_brain_sprites.py

From the owner's Gen 3 style sheets in graphics/side_story_wip/source/gen3_ow_<name>.png (2x, 16x24 cells), at their own
size, into graphics/object_events/pics/people/sinnoh/<name>.png.
"""
import frontier_art as fa

for name in ('palmer', 'argenta', 'thorton', 'dahlia', 'darach', 'caitlin'):
    frames = fa.gen3_sheet('gen3_ow_%s.png' % name)
    fa.save_overworld(fa.merge_twins(frames)[:12], 'sinnoh/%s.png' % name, 'sinnoh/%s.pal' % name)
    print(name)
