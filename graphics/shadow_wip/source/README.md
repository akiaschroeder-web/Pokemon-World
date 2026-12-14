# Shadow Pokémon story: source art

The owner's art that `tools/pokemon_world/shadow_gfx.py` converts. Re-run the tool rather than
editing its output.

| File | What it is |
|---|---|
| `cipher_grunt_fronts.png` | Team Rocket Cipher grunts' battle sprites, female (left) and male (right, facing left; mirrored in conversion with his R turned back), 160x104 pixel art stretched to 1536x1024 on a glowing black background |
| `emma_overworld_gen3.png`, `emma_overworld_gen5.png` | Emma's old Gen 3-style walk sheet and her Gen 5 overworld; `tools/pokemon_world/emma_overworld.py` puts the Gen 5 bob on the Gen 3 body (`pw_shadow/emma.png`) |
| `backs/` | Back sprites for the Shadow story's battle partners, from the owner: Lorelei, Blue (with Red's, not used), Erika and Lt. Surge (Surge kept for later), Blaine, Janine, Koga; converted by `shadow_gfx.py` (`partner_backs`) to `graphics/trainers/back_pics/pw_shadow_<name>.png`, not wired to partners yet |
| `cipher_magma_grunts.png`, `cipher_aqua_grunts.png`, `cipher_galactic_grunts.png` | The Hoenn (Cipher Magma, Cipher Aqua) and Sinnoh (Cipher Galactic) grunts, male (left) and female (right), pixel art about 113 pixels tall on no clean grid, 1312x1199 on black; converted by `shadow_gfx.py` (`hoenn_sinnoh_grunts`) to `pw_cipher_<team>_grunt_<m/f>.png`, the heads drawn 1.45 times the body scale, the Aqua girl mirrored with her eyes turned to the front |
| `vesper.png` | Vesper, the Kanto Cipher Admin: her front-facing design (left, converted as her second battle sprite, `pw_cipher_admin_vesper_alt.png`) and her battle sprite (right, `pw_cipher_admin_vesper.png`), 159x106 pixel art stretched to 1536x1024 on a glowing black background |

Their overworlds (`graphics/object_events/pics/people/pw_shadow/cipher_grunt_m.png`, `_f.png`) have no source art: the tool redraws Emerald's Team Rocket grunt walk sheets in the uniform.
Vesper's overworld (`pw_shadow/vesper.png`) has no source art either: the tool redraws Heart & Soul's Ariana (`hns/ariana.png`) from her design.

## Credits

Supplied by the project owner as free-use art. The original artists aren't known yet; add them here if found.
