# Kalos update: source art

The owner's sheets that `tools/pokemon_world/kalos_gfx.py` converts. Re-run the tool rather than
editing its output.

| File | What it is |
|---|---|
| `taunie_urbain_fronts.png` | Taunie (left) and Urbain (right) battle sprites, 10x |
| `lida_naveen_fronts.webp` | Lida (left) and Naveen (right) battle sprites, 4x, gradient background |
| `korrina_gym_front.png` | Korrina (Gym outfit) battle sprite, 1x |
| `korrina_modern_front.png`, `korrina_modern_front_v2.png` | Korrina (modern outfit) battle sprite, smooth upscales |
| `taunie_overworld_gen5.png`, `urbain_overworld_gen5.png`, `naveen_overworld_gen5.png` | Gen 5 style overworlds, 2x, 4x4 grid of 32x32 frames (rows down/left/right/up) |
| `lida_overworld_gen4_and_art.png` | Lida's Gen 4 style overworld (left column, 2x) and a large throw-pose drawing |
| `korrina_gym_overworld.png` | Korrina (Gym outfit) Gen 3 style overworld, 2x, 4x4 grid of 16x24 frames |
| `diantha_front.png` | Diantha battle sprite, 10x on white |
| `viola_front.jpg` | Viola battle sprite, about 5.2x on white, JPEG |
| `valerie_credit_sheet.jpg` | Valerie: her Gen 3 style overworld (left) and battle sprite (right), 1x, JPEG |
| `clemont_front.png`, `wulfric_front.png`, `drasna_front.png` | Clemont, Wulfric and Drasna battle sprites, 1x |
| `clemont_overworld_gen5.png` | Clemont's Gen 5 style overworld, 2x, 4x4 grid of 32x32 frames |
| `diantha_overworld.png`, `viola_overworld.png`, `valerie_overworld.png`, `wulfric_overworld.png`, `grant_overworld.png`, `ramos_overworld.png`, `olympia_overworld.png` | Gen 3 style overworlds, 2x, 4x4 grid of 16x24 frames |
| `pws_public_sprites.png` | Pokémon World Summit Overworlds (`PublicSprites.png`, from https://eeveeexpo.com/resources/996/): one front-facing FRLG-style pose per character; row 4 is the Kalos Elite Four (Malva, Siebold, Wikstrom, Drasna) |
| `tebited15_kalos_leaders.png` | tebited15's "Kalos Gym Leaders Battle Sprites" (https://www.deviantart.com/tebited15/art/Kalos-Gym-Leaders-Battle-Sprites-414237427), Black/White style, 1x on orange: Viola, Grant, Korrina, Ramos, Clemont and Bonnie, Valerie, Olympia, Wulfric |
| `gnomowladny_malva.png`, `gnomowladny_siebold.png`, `gnomowladny_wikstrom.png` | Gnomowladny's "Malva Sprite", "Siebold Sprite" and "Wikstrom Sprite" (https://www.deviantart.com/gnomowladny), battle sprites on 100x100 transparent canvases |
| `emma_mable_fronts.jpg` | Emma (left) and Mable (right) battle sprites, about 4x, JPEG with a white outline |
| `emma_back.png` | Emma's back sprite: 5 throw frames on 2172x724 (frame 2's ball is moved to her near hand in conversion, as with Harmony and Calem) |
| `mable_overworld_gen5.png` | Mable's Gen 5 style overworld, 2x, 4x4 grid of 32x32 frames |

## Credits

Supplied by the project owner as free-use art. The original artists aren't known yet; add them here if found.

Known so far:
- Valerie's overworld: PokemonTrainerFermin (named on `valerie_credit_sheet.jpg`, which also says
  her battle sprite there is not theirs).- Malva's, Siebold's, Wikstrom's and Drasna's overworlds are built from `pws_public_sprites.png`,
  whose terms require this credit: **Horo** (https://twitter.com/Miguel_Horo/) and the
  **Pokémon World Summit Team** (made for Relic Castle Game Jam #8).- Grant's, Ramos's and Olympia's battle sprites: **tebited15** ("Give credit please.").
- The Elite Four's back and side overworld views are the base cooltrainers', recoloured and edited
  in `tools/pokemon_world/kalos_gfx.py` (E4_BODY, E4_EDITS) to match Horo's front poses.
- Malva's, Siebold's and Wikstrom's battle sprites: **Gnomowladny** ("Feel free to use it if you like, but don't forget to give me credit").
- Emma's and Mable's battle sprites, Emma's back sprite and Mable's Gen 5 overworld: supplied by the owner.
  Mable's Gen 3 overworld is her Gen 5 hair, shrunk, on the Sinnoh project's female scientist body
  (`tools/pokemon_world/kalos_gfx.py`, DESIGNS['mable']).
