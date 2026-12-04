# Known bugs

Open bugs across the whole game (any region). Add new ones at the top of "Open"; move fixed ones to
"Fixed" with the commit that fixed them.

## Open

## Fixed

### Using a Z-Move crashed the game (web build)
- Damaging electric Z-Moves (Gigavolt Havoc): the spark flash's remainder by zero, fixed in ee6b229791.
- Status-move Z-Moves (e.g. Z-Light Screen) froze on the Z-Move view: the "+ <stat>" text read past
  gStatNamesTable (an upstream pokeemerald-expansion bug). Fixed in the commit after 89cbf4fa2b.
- Tested 2026-12-04: Dragon, Electric, Fairy, Fighting, Fire, Ghost, Ground, Normal, Steel, Water,
  Pikachu's Catastropika and Z-Light Screen all run.

### Hilbert's, Hilda's (and Lyra's, Nate's, Rosa's) overworld sprites garbled on the web build
- Cause: the web build's CI cache kept walking/running .4bpp sheets made with the generic rule before
  b708eb2d35 gave them 16x32 rules; their PNGs never changed, so they were never rebuilt there.
- Fix: eb8d1a9185 (the sheets also depend on spritesheet_rules.mk). Deployed 2026-12-04.

### The game crashed when accessing the PC (not a bug in the current code)
- Reported 2026-12-03; the owner confirmed the same day it was a symptom of playing an old web build
  (GitHub Pages was still on the 27 Nov build). The current build plays correctly.

### Web build crashes ("remainder by zero") when some electric moves animate
- Found: 2026-12-03, in Nimbasa Gym (Elesa's battle), but affects any battle in any region on the web build.
- Cause: `AnimSparkElectricityFlashing_Step` (src/battle_anim_electric.c) does `data[7] % data[4]` with
  `data[4] = args[7] & 0x7FFF`; Bolt Beak, CreateSparks, Gigavolt Havoc and Havoc Spear pass 0 (or
  0x8000). The GBA returns 0 for x % 0; WebAssembly traps.
- Fix: treat an interval of 0 as the GBA does (flash every frame) without dividing. Confirmed: Elesa's
  battle now plays to the end. Fixed in the working tree, not yet committed.
- Other battle animations divide by script arguments too (battle_anim_dragon.c, _effects_1.c, _effects_3.c,
  _ghost.c, _electric.c:1575); not checked for zero arguments yet.
