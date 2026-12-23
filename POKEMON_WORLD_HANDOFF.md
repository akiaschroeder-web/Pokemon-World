# Pokémon World: project handoff

Repo: https://github.com/akiaschroeder-web/Pokemon-World (branch `master`). Base: pokeemerald-expansion, with FireRed (pokefirered) content brought in for Kanto.

## What the game is

Pokémon World is a fan game that puts the main-series regions into one game you can play from start to finish. It is meant to feel like an official Gen 3 game, with every region's own story, gyms, trainers, wild Pokémon and music intact. You pick where to begin and can then travel between regions. It's a side project spun off from the owner's custom-region hack ("Sedgwick County", a separate repo: akiaschroeder-web/sedgwick-pokemon) and shares some of its assets and ideas. It is simpler than that project: mostly the existing regions, put together.

### Regions and sources
| Region | Source | Status |
|---|---|---|
| Hoenn | pokeemerald-expansion (Emerald) | In the game |
| Sinnoh | LiderMorti00's Sinnoh port on pokeemerald-expansion | In the game; its flags are split from Hoenn's (see "Sinnoh's own flags") |
| Kanto | FireRed (pokefirered), merged in; after the time skip, Heart & Soul's Gold/Silver-era Kanto | In the game: FireRed's Kanto first, then the Gold/Silver-era one after Johto's Champion |
| Johto | The Heart & Soul pokeemerald-expansion project | In the game (maps, story, trainers, wild Pokémon, HGSS music); can be the starting region |
| Unova | Pokémon Black (the owner's ROM), drawn in 3D | All zones, BW's scripts, trainers, items, music; startable; see “Unova” below |
| Kalos, Galar | To be looked at | Future |
| Alola | The owner is worried about it | Maybe |
| Orre (Colosseum/XD) | Looks tough | Maybe; Shadow Pokémon might come later, but first decide how Shadow Lugia would affect Johto's story |

The Heart & Soul and Sinnoh developers gave permission to use their work as long as they're credited. **Credits are required:** keep PROJECT_CREDITS.md and in-game credits up to date. That includes pokeemerald-multiplatform (MIT), which the web port draws on.

### How it plays (design decisions already made)
- **One engine everywhere.** pokeemerald-expansion's species, moves, items, battle engine and overworld systems (e.g. following Pokémon, Poké Balls, Berries) are used in every region. Where expansion already has a feature or item, imported content is pointed at expansion's rather than porting a second copy.
- **Character select before anything else.** Before the professor's speech, the player chooses (`src/main_menu.c`, `Task_PwSetup_*`; designs in `src/pokemon_world.c`, `gPwDesigns`):
  1. the **starting region**: Hoenn (Birch's speech, then the truck), Sinnoh (Rowan's intro, Twinleaf) or Johto (Heart & Soul's Prof. Oak speech on Birch's stage, then the player's room in New Bark Town). `WarpToTruck()` in `src/new_game.c` picks the start map;
  2. their **player character**, from any region's player designs (Brendan, May, Lucas, Dawn, Ethan, Kris), not just the region they start in, and carried through the whole game;
  3. their **rival's design**: any design but the player's own (Barry is rival-only for now).
  - Stretch goal: let the player be any normal rival character (e.g. Barry) and the other way round.
  - Hoenn's (and Sinnoh's) rival uses the chosen rival and their name.
  - **Johto's rival is Silver**, plays his own story, and is named by the player in Elm's lab (`{JOHTO_RIVAL}`, `SaveBlock3.johtoRivalName`); the rival chosen at the start stays the Hoenn/Sinnoh rival.
- **Only one Kanto, and it changes over time.** FireRed's Kanto comes first, then switches to its "3 years later" state (Heart & Soul's Gold/Silver-era maps) when the player first becomes **Johto's Champion** (`FLAG_PW_KANTO_TIME_SKIP`, `src/kanto_time_skip.c`): from then on every warp into FireRed's mainland Kanto lands in the matching later-Kanto map.
- **Kanto's badges stay the same whatever order you play in.** Whether Kanto or Johto is done first, there are no redone gyms for Mt. Silver: a later-Kanto gym leader gives the Kanto badge only if the player doesn't have it yet; otherwise the battle is a rematch (no badge, fanfare or TM).
- **The Sevii Islands stay reachable** after the time skip (the Seagallop from the later Vermilion port), and are planned to become the **hub between regions**.
- **Badge Case** key item that shows the badges collected in every region, with badge artwork.
- **Region-specific items:** items that would clash stay separate per region, e.g. a Hoenn Town Map, a Sinnoh Town Map and a Kanto Town Map, each showing its own region.
- **Battles and wild encounters** run on pokeemerald-expansion's battle engine everywhere. Battle music follows the current region and the kind of battle or encounter.
- **Region data:** each region keeps its own story flags, vars and trainer flags in separate ranges (see Region IDs below), so stories don't step on each other.

### Platform
- The owner no longer cares about it being a real GBA ROM: it has outgrown the 32 MB limit. It's now **its own program**: a PC build, and for iPhone a **web app version of the PC build** played in Safari. No native iPhone app is needed.
- The web build is published on GitHub Pages from `master`.
- The owner mostly tests on a phone, through the web build.
- Only build at major milestones; builds are slow, so don't trigger one for every small change.

## How the web build works
- `make PLATFORM=web web` (see `web.mk`). Output goes to `build/web/site/`. Needs emsdk 3.1.74, host `cpp`/`as` (binutils), python3, libpng-dev.
- `PORTABLE` define: the GBA hardware (IO regs, palette, VRAM, OAM, flash) becomes arrays in `src/platform/bios.c`. DMA goes through `PlatformDmaSet` (`src/platform/dma.c`). The renderer is `src/platform/gba_fast_draw.c`. Browser glue is `src/platform/web.c`. Page side: `platform/web/shell.html`, `platform/web/pokeworld.js`, with touch buttons, keyboard, localStorage saves and save export/import that also takes emulator .sav files.
- Data `.s` files are assembled with host `as --32` and converted by `tools/web/elf2wasm.py`. Function signatures come from `tools/web/wasm_functypes.py`, and cross-file constants from `--abs data_constants.txt`.
- Asyncify: `VBlankIntrWait` draws the frame, runs the V-blank interrupt, then yields to the browser.
- Sound: `src/m4a_1.s` is replaced by C. `src/platform/m4a_engine.c` is the sequencer and `SoundMain`; `sound_mixer.c` mixes the PCM channels (envelopes, reverb, reversed and compressed cries) in float at 42048 Hz, 704 samples per frame; `cgb_audio.c` plays the Game Boy channels from the `REG_NRxx` registers that `CgbSound` (in `src/m4a.c`, unchanged) writes. `VBlankIntrWait` hands each frame's samples to `Module.pwQueueAudio` in `platform/web/pokeworld.js`, which queues about 70 ms and plays it through an AudioWorklet (or a ScriptProcessorNode). The AudioContext starts on the first touch or key press. In turbo mode sound is dropped.
  - **Recorded music** (`tools/pokemon_world/streamed_music.py DIR_WITH_BRSTMS`, needs ffmpeg): BRSTM rips with their loop points become 8-second AAC pieces (`platform/web/music/<track>/<n>.m4a`, copied to the site; each runs 50 ms on into the next, the last into the loop start) and `MUS_STREAM_*` song ids (after Galar's). On the web build each is a silent looping song (`sound/songs/mus_stream.s`), so it starts/stops/fades/ducks like any song; every V-blank `SendMusicStream` (`src/platform/web.c`) tells `Module.pwMusicStream` which one the BGM player is on and its volume, and the page plays the pieces back to back on the audio clock, crossfading over the overlap and loading ~6 s ahead. Every track's first piece is fetched when the page opens, so music starts with the battle (`MUSIC_VOLUME` sets its level next to the GBA sound; `Module.pwMusicInfo()` shows the state, `late` counts pieces that weren't ready in time). Whole tracks were tried first: they took several seconds to load and decode on a phone and ~35-65 MB decoded. On the GBA ROM each id is a stand-in GBA song (`STANDIN` in the script). The BRSTMs aren't in the repo: to add tracks, run the script on a folder with them (tracks already converted are kept); add new ones to `TRACKS`.
    - Adding tracks (how the Zinnia, Alola and Giovanni tracks went in, Dec 2026):
      1. Put the user's files in one folder (any names). `.brstm` and 3DS `.bcstm` carry their own loop points
         (`brstm_info` / `bcstm_info`). Other audio (`.mp3/.ogg/.wav/.flac`) needs its loop in `AUDIO_LOOPS`
         (samples at `AUDIO_RATE`), found by matching the track against itself (Zame's Zinnia remix).
      2. Add a `TRACKS` row: (`NAME`, the end of the file name in lower-case letters/digits only, e.g.
         "battleelitefour" for "Pokémon Sun & Moon - Battle! Elite Four.bcstm", a GBA stand-in song, a note).
         If two different files match one key, it stops; make the key longer (e.g. "sunmoonultraspace").
         Files that match nothing are listed as "not used".
      3. A short tune that plays once: add it to `JINGLES` (it gets 2 s of silence it then loops on).
      4. Run `python3 tools/pokemon_world/streamed_music.py FOLDER`. Tracks whose files aren't in the folder are
         kept from the earlier run (`platform/web/music/streamed.json` + their piece folders), so you only need
         the new files. Commit the new `platform/web/music/<track>/` pieces and the generated headers.
      5. Hook the `MUS_STREAM_<NAME>` id up where it plays: a battle's music in `GetBattleBGM` (src/pokemon.c,
         e.g. Giovanni by trainer pic; the Alola story through `PW_AlolaBattleMusic` in src/pw_alola.c), a map's
         music in its map.json "music" (Ultra worlds, set by alola_maps.py), a scene with `playbgm`/`fadenewbgm`,
         a jingle with `playbgm` then the map music back (alola_scripts.py `ObtainZ`).
      6. Credit the source when asked (Zame: PROJECT_CREDITS.md + the video link in the TRACKS comment).
    - In use: Galar's battle music (`GetGalarBattleBGM` in `src/pokemon.c`: wild, trainers, rivals, Gym Leaders/Elite Four, Team Yell, Macro Cosmos, Leon, Mustard's last battle, the first Slumbering Weald encounter (TRAINER_SWSH_9/10), Max Raids; trainers by id in the generated `src/data/streamed_music_galar.h`) and `GetPwLegendaryBGM` (any region: the legendary birds incl. Galarian, Zacian/Zamazenta, Eternatus, Calyrex and its riders, Glastrier/Spectrier; Regieleki/Regidrago get the Regi theme).
    - Converted but not used yet: Battle Tower boss, Eternatus phases 2/3. The Gym Leader showdown is one file with both parts, played straight through (no switch at the last Pokémon yet).
  - Testing: `AUDIOLOG=1` makes the page log loudness, active channels and cries once a second; the drive.js step `["audio", "name", frames]` writes `name.wav`.
- CI: `.github/workflows/build-web.yml` runs when the commit message contains `[web]` or from manual dispatch. It builds (with a build cache), runs a smoke test, publishes to Pages, and force-pushes screenshots, `build-errors.txt` and the built site to the `web-screenshots` branch.
- `.github/workflows/build-rom.yml` still builds the GBA ROM and reports its size.

## Debugging tools (tools/web/)
- `drive.js`: plays the game in headless Chromium using steps such as until, press, pressUntil, hold, wait, shot, vram, call, trace and state.
  - Use `TURBO=1` to run as fast as possible with exact-frame key presses.
  - `["call","Web_SetTrace",1]` prints every task, callback and sprite callback before it runs, with names.
  - `["call","Web_DebugWindows"]` dumps windows, BG tilemap buffers and heap blocks.
  - `DEBUG=pw:browser*` shows Chromium's crash output.
  - It needs a table built with `python3 tools/web/wasm_where.py index.wasm --table --json > table.json`.
- `wasm_where.py`: maps a crash offset or function pointer to a name. The build links with `--profiling-funcs`.
- `render_bg.py`: draws a BG from a `vram` dump.
- `smoke_test.js`: the CI check.

## In-game debug menu (R+Start; keyboard S+Enter in the web build)
- **Warp to town…** → Kanto… (FireRed's), Kanto (3 yrs later)… (Heart & Soul's Gold/Silver-era towns), Johto…, Hoenn…, Sinnoh… (`src/debug.c`, `sDebugMenu_Actions_WarpRegion`). With the time skip on, a warp into FireRed's Kanto lands in the later one anyway.
- **Flags & Vars… → Toggle Kanto time skip**: on does what becoming Johto's Champion does (`Debug_EventScript_PwKantoTimeSkip`, which also runs Heart & Soul's later-Kanto set-up); it applies from the next warp. Off goes back to FireRed's Kanto.

## Johto and the later Kanto: the Heart & Soul import
Heart & Soul (a pokeemerald-expansion project; read-only copy at `~/ref/pokemonHnS`, never built or run) is converted by generators. **Generated files are changed in the generator, never by hand**, so the import stays re-runnable.
- `tools/pokemon_world/import_hns.py` (its docstring lists every file it writes): maps, layouts, tilesets, door animations, map sections, heal locations, Johto's flags/vars/trainer IDs (in Johto's region ranges), map scripts and the shared scripts they need, trainers and trainer classes/pics, wild encounters, multichoice menus, Heart & Soul's new-game set-up (`data/scripts/hns_new_game.inc`), and the Ethan/Kris/Prof. Oak pictures. Everything from Heart & Soul gets `_Hns`/`_HNS` names. Our own changes to its scripts are `pw_script_patches()` near the end (time skip at the Hall of Fame, later-Kanto set-up moved off the S.S. Aqua, gym rematches, Seagallop at Vermilion, Kurt's berry-to-ball bag check). Tables it uses are near the end too (`SHARED_FLAGS`, `HNS_SPECIALS`, `CLASS_MAP`, `MUSIC_STANDIN`, ...).
- `tools/pokemon_world/hns_sprites.py` (overworld sprites we lacked) and `hns_music.py` (HGSS songs, voicegroups, samples) are called by the importer.
- `tools/pokemon_world/gen_kanto_time_skip.py`: the FireRed → later-Kanto map table; re-run it after the importer.
- `tools/pokemon_world/gen_kanto_ids.py`: Kanto's (FireRed's) region ID headers.
- Hand-written companions: `asm/macros/hns_compat.inc` (Heart & Soul's script commands), `src/hns_specials.c`, `src/hns_bug_contest.c`, `src/hns_sliding_puzzle.c`, `src/data/tilesets/tileset_anims_hns.h`, `src/kanto_time_skip.c`, `data/scripts/kanto_time_skip.inc`.
- **Re-running:** from the repo root, `python3 tools/pokemon_world/import_hns.py` (optional `--hns <path>`; needs a host gcc to read our constants), then `python3 tools/pokemon_world/gen_kanto_time_skip.py`. It takes out what it added before (`tools/pokemon_world/hns_import_state.json`) and prints a report of what was stubbed or mapped at the end. Then build.
- Every new game runs Johto's starting flags (`EventScript_ResetAllMapFlags_Hns`) next to Hoenn's/Sinnoh's and Kanto's, whatever the starting region; a Johto start also gets Heart & Soul's starting items (`EventScript_NewGameItems_Hns`).
- Kurt (Azalea) makes Poké Balls from Berries, as in Heart & Soul: 5 Pecha → Love, 5 Rawst → Lure, 5 Cheri → Friend, 5 Oran → Heavy, 5 Chesto → Moon, 5 Aspear → Fast, 5 Persim → Level Ball, straight away (no daily wait). These are expansion's balls and Berries.
- **Following Pokémon** are expansion's (`OW_FOLLOWERS_ENABLED` in `include/config/overworld.h`, on in every region). Heart & Soul uses the same system, so its scripts' `UpdateFollowingPokemon` / follower field moves are expansion's own. Species without an overworld sprite show expansion's placeholder (`OW_SUBSTITUTE_PLACEHOLDER`).

## Unova: Pokémon Black's real 3D maps
Unova isn't drawn by the GBA layers. The page draws Pokémon Black's own map models with WebGL
(`platform/web/unova3d.js`), using BW's field camera, and the game's picture goes on top with its empty parts
transparent. Our engine still runs everything: walking, collision, doors, scripts, battles, and the player
sprite chosen at setup.
- **Converter:** `PYTHONPATH=~/pylib python3 tools/pokemon_world/import_bw.py "<Pokemon Black .nds>"` (needs ndspy:
  `pip install --target ~/pylib ndspy`). It writes `graphics/unova/` (meshes `.pwm` + `.json` with cameras,
  textures for all four seasons, and tile heights), a GBA map per zone (`data/maps/Unova_*`, the
  `gMapGroup_Unova` group, layouts on the invisible `gTileset_Unova3D` tilesets that only carry behaviours),
  the warps, `src/data/unova_zones.h` and the `MAPSEC_NUVEMA_TOWN` place name. NITRO model/texture reader:
  `tools/pokemon_world/bw/nitro.py`.
- **Game side:** `src/platform/web3d.c`. Map sprites (the ones with `coordOffsetEnabled`) leave the 2D picture
  and go to the page with their pixels and positions, and stand in the 3D scene as upright billboards.
  Hooks: `sprite.c` (BuildOamBuffer, LoadOam), `overworld.c` (camera start), `gba_fast_draw.c` (skip those
  sprites; empty backdrop keeps bit 15 clear), `web.c` (transparent pixels). Palette fades are applied to
  the 3D picture too. Seasons follow the real month like BW (January = spring).
- **Converted so far:** all of Unova's 426 zones as 450 maps (zones that aren't rectangles are split; the
  pieces are joined with map connections, and the 3D view draws the neighbouring chunks, so walking is
  seamless), with BW's doors and stairs, wild Pokémon (grass, surfing, fishing; one table per season,
  picked by the month in `src/wild_encounter.c`), BW's people with their own sprites
  (`bw/sprites.py` → `graphics/object_events/pics/unova`, `OBJ_EVENT_GFX_UNOVA_OBJ<n>`) and signs, with
  what they say taken from BW's scripts and text (`bw/scripts.py`). Debug menu → Warp to town →
  Unova… → Nuvema Town.
- **BW's own scripts run** (`src/bw_script.c`, a Gen 5 script interpreter; data from `bw/vmdata.py`): NPCs,
  signs, step triggers and map load/frame scripts call `bwscript <zone>, <id>`. Messages, yes/no, movement,
  flags/variables (BW flag n = `FLAG_UNOVA_START + n`, work var 0x4000+n = `VAR_UNOVA_START + n`, in
  SaveBlock1), items, gifts, wild and trainer battles (BW trainer n = `UNOVA_TRAINERS_START + n`), the
  starter gift box (our starter screen: Snivy/Tepig/Oshawott), badges (`FLAG_UNOVA_BADGE01_GET`…), shops
  (BW's lists, the counter's by badge count), BGM commands, warps. Unknown commands are skipped by size.
  Characters BW shows later start hidden (`src/data/bw_start_flags.h`, set on first entry).
- **Trainers** (`bw/trainers.py`): all 615 into `src/data/trainers_unova.party` with BW's pictures
  (`TRAINER_PIC_BW_*`, 80×80 scaled to 64×64), classes (ours when we have it, else `TRAINER_CLASS_*_BW`),
  and their lines (a/0/0/2 file 189). Trainer NPCs (BW scripts 3000+) get our `trainerbattle`; their flags
  are `FLAG_UNOVA_TRAINERS_START + n` (`GetTrainerFlagId`).
- **Items:** item balls (scripts 7000+ → `finditem`), hidden items (8000+; BW's flags 900+ through
  `UNOVA_HIDDEN_ITEM_ID_BASE` / `HIDDEN_ITEM_FLAG()`), and BW's key items we lacked (`bw/items.py`: Light/Dark
  Stone, Gram 1–3, Liberty Pass, Pass Orb, Prop Case, Dragon Skull, Xtransceiver, with BW's icons).
- **Music** (`bw/music.py`): 90 of BW's songs (zones, battles, victories, fanfares) as `MUS_BW_*`: each SSEQ
  becomes a MIDI file for mid2agb (all tracks on; loops marked), its bank a voicegroup, its samples .wav files
  (8-bit, exact pitch in an `agbp` chunk). Routes change with the season (`BwSeasonMusic`), battles use
  BW's themes in Unova (`MUSIC_STYLE_UNOVA`), BGM players have 16 tracks now. Two songs ndspy can't read
  (`SEQ_BGM_H_01`, `SEQ_BGM_D_06`, command 0x82) keep a placeholder.
- **Battle backgrounds** (`bw/battlebg.py` -> `graphics/unova/battle/`, `src/data/bw_battle_bg.h`): Black's
  3D battle background and platforms (a/0/1/1), chosen as Black does (zone header bits 5-9 x the battle
  attribute of the player's square -> a/1/5/2 file 0; seasons; outdoor ones lit by the field's
  time-of-day light), drawn by the page under the battle (`PW3D.drawBattle`) with Black's default battle
  camera; `src/battle_bg.c` leaves BG3 (and BG1's intro picture) empty in Unova (`Web3D_BattleBackground`).
  Not Black's: the camera's moves (intro, attacks), triple/rotation stages (expansion has no such battles).
- **Start:** "UNOVA" at the new-game region choice: the player's room in Nuvema Town (the intro speech is still Birch's).
- **Cutscenes:** BW's event camera (EVCamera*) moves the 3D view (scene block words 11-19, eased in
  `unova3d.js`); cutscene characters (ActorNew, `sBwObjGfx`), teleports (ActorSetGPos), list menus, reserved
  follow-up scripts, the other warp kinds, money, party queries/selection and clock commands are handled.
  Set `BW_TRACE_ON` to 1 in `src/bw_script.c` to log scripts and skipped commands to the browser console.
  Checked: the opening (room scene with the camera pan, gift box -> starter screen -> Bianca's battle).
- **Movement and the scene check:** BW's movement codes come from one table, `bw/movement.py` (Gen 4's
  codes, which BW's own scripts match), generating `src/data/bw_movement.h`. Each import simulates every BW
  scene's walks on our maps (`bw/scenes.py`) and writes `tools/pokemon_world/bw_scene_report.txt`; rerun it
  alone with `PYTHONPATH=~/pylib:tools/pokemon_world/bw python3 tools/pokemon_world/bw/scenes.py <rom>`.
  Now: 5.7% of 4394 steps land on blocked tiles (mostly by design: exits, counters); wrong direction
  orders give 18-43%, so the rules are right. BW's 0x241 makes Cheren (actor 250) and Bianca (240)
  companions that walk with you out of Nuvema into Route 1's first scene (`AddCompanion`).
- **Rails** (`src/bw_rail.c`, data `src/data/bw_rails.h` from `bw/rails.py`): Black's free-movement paths
  (Castelia, Skyarrow/Village Bridge, Victory Road, Dragonspiral/Celestial Tower, Gear Station, Abyssal
  Ruins, League, Icirrus, Opelucid) ported from Black's own code: location -> world in Black's fixed point
  (curves, side offsets, the rail's own height), tile-by-tile steps along lines and across points, the
  rail tilemaps' collision, ledges, forced tiles and encounters, the player's rail controller (walk 8
  ticks, run 4, turn 2, bump 16), the rail movement-code table for script moves, rail NPC move types,
  rail warps (doors, step warps, Black's entry offsets across wide warps, the step out on arrival),
  rail BG events and triggers, the grid <-> rail switch on behaviour 0xA3 tiles, the slip-down (0x7A),
  0x71/0x72/0x7C/0x7D, the rail camera's 20 types and Castelia's camera area (`web3d.c` has the camera's
  mode 2, an absolute eye). The 2D camera follows the player pixel by pixel there
  (`MoveFieldCameraByPixels`); sprites on a rail stand at the rail's height (Web3DSprite.worldY). Rail
  warps are ordinary warp events at the rail spot's tile (no warp behaviour); the rail position is the
  table's. Where the player stands on a rail is saved in SaveBlock3 (`unovaRail`).
- **Sounds:** BW's sound effects and fanfares that its scripts play are converted with the music
  (`SEQ_SE_*` on the SE2 player); SEPlay/SEWait/SEStop/MEPlay use them.
- **Jingles** (`SEQ_ME_*`) share the SE2 player with the sound effects: `bw/music.py` gives them `-P5`
  so the A-button beep (priority 5) can't block or cut them. Re-run `music.py` rather than editing its output.
- **Mistralton Gym's cannons** (overlay 41; `gimmicks.py` `mistralton_paths`, `sBwCannon` in
  `bw_cmds_b.inc`): the models, and each flight's path as Black has it. The camera object is frozen during a
  flight (`BwCannonFly` moves the 2D camera). Not done: each flight's own camera angle, the landing's bounces.
- **Driftveil Gym's lifts** (overlay 43): three walkway levels and Clay's room share the same tiles, so walls,
  trainers' sight and the levers all depend on the player's height (`sBwDv.h`, `BwDriftveilCollision`,
  `BwScript_GimmickBgEvent`). Nothing of ours may be placed on zone 97's floor. The lifts' states and the
  height are not saved: reloading there starts from the highest floor under the player (Clay's room: the bottom).
- **3D cutscenes** (Call3DDemo, `bw/demos.py`): BW's demo models and animations from a/1/6/0 - joints
  (BCA), visibility (BVA), texture patterns (BTP) and scrolling (BTA), per-frame camera (pitch, yaw, roll,
  position) - baked to `graphics/unova/demos` and played by `PW3D.drawDemo` (unova3d.js) at 30 fps;
  the game waits on it (scene block words 20-22). Ids by where BW calls them: cruise ship, Ferris wheel
  (by season), harbour boats, N's castle rising, Reshiram awakening and meeting N, Zekrom at
  Dragonspiral, Driftveil Drawbridge. Not converted: material colour animations (BMA), lighting.
- 3D maps: `drawSprites` (unova3d.js) packs everyone's pictures into one texture (`packSprites`), uploads it only when something changed, and draws them in one call. Never go back to an upload per sprite: it is what weak graphics chips choke on. `fitCanvas` lowers the 3D picture's size when frames are late and raises it again after `holdOff` good spells (2 s each).
- **Trainer eye music:** a Unova trainer's `encounterMusic` is the index of BW's eye theme (from BW's class
  table), played by `GetUnovaTrainerEyeMusic`.
- **Not yet:** building/door and map texture animations, the
  Badge Case's Unova row and a Unova Town Map (BW's art not located yet), Juniper's intro, two songs ndspy
  misreads (`SEQ_BGM_H_01`, `SEQ_BGM_D_06`). Note: the map group count is at its limit (128).
- BW zone ids, area/texture sets and formats: see the converter's comments.

## Shadow Pokémon (XD's rules; in progress)
- Any Pokémon can be a Shadow Pokémon: it is one while its `isShadow` bit is set (`MON_DATA_IS_SHADOW`). `include/shadow_pokemon.h` has the API.
- XD's own 83 are presets: `tools/pokemon_world/shadow/xd_shadow_pokemon.csv` (level, heart gauge, moves and what each Shadow move becomes on purification) -> `make_shadow_data.py` -> `include/constants/shadow_pokemon.h` (`SHADOW_XD_*`) and `src/data/shadow_pokemon.h` (`gShadowPokemonInfo`). Any other Pokémon (`SHADOW_GENERIC`) gets a heart gauge from its level and base stats (`GetDefaultShadowHeartMax`, 1500-12000 like XD's) and XD-style Shadow moves (an attacking one for its level, physical or special, and a status one) unless its trainer gives it moves.
- Trainers' parties (trainerproc): `Shadow: Yes`, or `Shadow: XD Teddiursa`, and optionally `Heart Gauge: 5000`.
- The player's Shadow Pokémon are kept in the save's Shadow sector (`SECTOR_ID_SHADOW`, the 35th; `gShadowSaveData`, up to 320, found by personality: heart gauge left and size, purified/Reverse Mode flags, XD preset), written with every full save. The flash is 0x23000 now; older saves load with no Shadow data.
- Moves: XD's 18 Shadow moves are `MOVE_SHADOW_BLITZ`..`MOVE_SHADOW_DOWN`, ???-type: x2 against everything but Shadow Pokémon, x0.5 against those (`CalcTypeEffectivenessMultiplier`). Shadow End costs half the HP the user has left; Shadow Shed clears screens like Defog; Shadow Sky is a weather (`BATTLE_WEATHER_SHADOW_SKY`, 5 turns): 1/16 damage a turn to all but Shadow Pokémon, Shadow moves x1.5, Weather Ball ???-type.
- Shadow Sky's look: `gBattleAnimGeneral_ShadowSky` (`B_ANIM_SHADOW_SKY`): Haze's fog tinted purple (`AnimTask_ShadowSkyFog`) with purple rain, on use and each turn. Shadow Half: `EFFECT_SHADOW_HALF` (`BattleScript_EffectShadowHalf`, `BS_ShadowHalfDamage`): every Pokémon loses half the HP it has left, the user recharges.
- Reverse Mode (XD; the player's Shadow Pokémon only, `SHADOW_FLAG_REVERSE`, lasts after battle): `MOVEEND_REVERSE_MODE` may start it after the Pokémon uses a move (`GetReverseModeChance`: 0 with the gauge full, rising as it opens to 30%, 50% for legendaries, Zangoose and Salamence; XD's per-species rates weren't found), `ENDTURN_REVERSE_MODE` hurts it by 1/16 of its HP (+-1) a turn; fainting ends it. Call and Scents ending it are still to do.
- The Shadow look in battle (`src/shadow_aura.c`, `UpdateShadowAura` from `BattleMainCB2`): dark purple wisps (drawn in code, 8x8, four shrinking frames) rise and sway all over and around a Shadow Pokémon's sprite while it's out and visible, each sprite a 16x16 cluster of three or four wisps, a new one a frame, up to 30 a Pokémon (never when fewer than 12 sprites are free). Half are in front of it as a checkerboard so it shows through (the GBA can't blend a sprite over another), half behind it, solid.
- The same aura on the summary screen (`UpdateSummaryShadowAura` from its `MainCB2`, clusters around the Pokémon's picture) and on the Pokémon following the player (`UpdateFollowerShadowAura` from `OverworldBasic`: single 8x8 wisps, up to 14, scrolling with the map). Each sprite carries its owner in `data[2]` (battler 0-3, summary 8, follower 9); an owner's wisps are cleared when its Pokémon isn't Shadow or isn't shown.
- Aura colours tell its state (`GetAuraMode`): dark purple; a violent pinkish red in Reverse Mode; fading between the purple and white when its heart is ready to open (gauge empty; a palette of its own, `UpdateReadyPalette`).
- Shadow healthboxes (end of `src/battle_interface.c`, `UpdateShadowHealthboxes` every frame from `UpdateShadowAura`): a palette of their own per battler (dark purple, light text; dark red in Reverse Mode). The heart gauge (notched in fifths like XD's bars, a heart for the "EXP" label) is drawn into the player's singles Exp. strip, and is a sprite of its own along an opponent's singles healthbox's shadow. Doubles' healthboxes only change colour. `UpdateHealthboxAttribute(HEALTHBOX_ALL)` marks it to be redone.
- Exp.: a Shadow Pokémon gains none in battle (`Cmd_getexp` case 3); it's banked in its `ShadowState.bankedExp` and given by `PurifyShadowMon`, which also turns its Shadow moves into its purified moves (XD's) or the newest level-up moves it doesn't know. (The save's Shadow sector is now "SHD3", 240 entries of 16 bytes; "SHD2" saves are converted.) Rare Candies etc. aren't blocked yet.
- Snagging: `ITEM_SNAG_ARM` (key item, icon from the user's reference). With it, in a trainer battle, Poké Balls can be thrown at the opponents' Shadow Pokémon (`CanSnagInBattle`; `GetCatchingBattler` picks the Shadow one, even with two out). Success runs `BattleScript_SuccessSnag`: "Gotcha! X was snagged!", the dex, the Pokémon given (its heart gauge registered in `givecaughtmon`), then `BS_FinishSnag` takes it out of the trainer's party (HP 0, no Exp.) so they send out the next one. The ball is used up, and the battle music keeps playing.
- Debug: Shadow Pokémon… also has Reverse Mode on/off, Purify lead and Give Snag Arm.
- The Shadow Ball (`ITEM_SHADOW_BALL`, `BALL_SHADOW` = 29): the Poké Ball's sprites and icon recoloured after the user's design (dark top with a red mark, purple band, glowing button, translucent purple bottom). Like the Beast Ball: x5 on Shadow Pokémon, x0.1 on anything else (`ComputeBallData`).
- The Purify Chamber (`src/purify_chamber.c`, `include/purify_chamber.h`; its own save sector, 35, so the web save is now 0x24000): XD's, opened from a Pokémon Center PC ("PURIFY CHAMBER", once the player has the Snag Arm; the PC menu's rows are remapped by `RemapPCMultichoiceResult`). Nine sets of a Shadow Pokémon and a ring of up to four; every 161 steps (`PurifyChamber_OnStep`) each set lowers its Shadow Pokémon's gauge by its power (XD's numbers: ring base 10/27/49/96, +6/-3 per matchup clockwise, doubled with four, x4/3 or x2/3 for the Shadow Pokémon against the one at the top, perfect-flow bonuses). With its gauge empty, PURIFY on the middle slot purifies it (`PurifyShadowMon`: white flash, fanfare). XD's Shadow Lugia only opens up, and is only purified, with all nine sets full. Screen: L/R sets, D-pad slots, A deposit/withdraw/purify, B back to the PC menu.
- Heart gauges open by XD's per-nature table (`sHeartOpening`, `OpenShadowHeart`): once per battle a Shadow Pokémon took part in (`ShadowPokemon_AfterBattle` from `HandleEndTurn_FinishBattle`, by `partyState[].sentOut`), every 256 steps in the party (`ShadowPokemon_OnStep`, each its own count). Call and Scents are in the table, not hooked up yet. XD's Shadow Lugia never opens that way, only in the chamber, and its gauge closes again if it's taken out. Purified Pokémon get the National Ribbon.
- XD's Shadow Lugia has its own sprites while it's a Shadow Pokémon (`graphics/pokemon/lugia/shadow/`: DestvoL's GBA-style sprites, credited; our shiny palette is crimson with gold eyes; the icon is Lugia's recoloured in icon palette 0). `IsShadowLugiaLook(species, personality)` (a player's Shadow Lugia by its `ShadowState`, an opponent's by the battle's Shadow info) is checked in `LoadSpecialPokePicIsEgg`, `GetMonSpritePalFromSpeciesAndPersonality(IsEgg)` and `GetMonIconTilesIsEgg`; once purified it's ordinary Lugia again. Following the player it keeps Lugia's overworld sprite in Shadow Lugia's colours (`graphics/pokemon/lugia/shadow/overworld_*.pal`, a palette swap picked in `LoadDynamicFollowerPalette` when the first live party Pokémon is Shadow Lugia; shiny crimson). For maps later: `OBJ_EVENT_GFX_PW_SHADOW_LUGIA`, Emerald's Navel Rock Lugia recoloured with red eyes (`pics/pokemon_old/pw_shadow_lugia.png`, its own palette `OBJ_EVENT_PAL_TAG_PW_SHADOW_LUGIA`).
- Shadow Lugia (XD's rules): purified only in the Purify Chamber, at once, when it's in a set and all nine sets are at maximum tempo (four in the ring, each super effective against the next; shared types are fine; no Shadow Pokémon needed in the other sets). `TryPurifyLugia` runs when the chamber's opened and after any deposit or withdrawal; its gauge never drains. Its ability is Gale of Darkness (`ABILITY_GALE_OF_DARKNESS`: Shadow Sky on entry), by `IsShadowLugiaLook` in `GetMonAbility`, the battle's switch-in ability setup and the summary.
- XD's Scents (`ITEM_JOY/EXCITE/VIVID_SCENT`, secondaryId = their `HEART_EVENT_*`; our bottle icons) and the Shadow Candy (`ITEM_SHADOW_CANDY`, a recoloured Dynamax Candy: +1 level for a Shadow Pokémon, no moves or evolution): `ItemUseCB_ShadowScent` / `ItemUseCB_ShadowCandy` in `src/party_menu.c`.
- The Shadowium Z (`ITEM_SHADOWIUM_Z`, a recoloured Ultranecrozium Z): with it, a Pokémon that isn't a Shadow Pokémon can Shadow Burst (the Ultra Burst gimmick: `CanUltraBurst`/`ActivateUltraBurst` → `CanShadowBurst`/`ShadowBurstBattler`, `BattleScript_ShadowBurst`, `B_ANIM_SHADOW_BURST`): a Shadow Pokémon for the rest of the battle with the generic Shadow moves (attack by level and stats, a Shadow status move, its last two moves), put back by `EndShadowBursts` after the battle. It still gains Exp. and can't be snagged. A Lugia that bursts becomes Shadow Lugia (sprite and Gale of Darkness). A Shadow Pokémon holding it turns a damaging Shadow move into Heartless Cataclysm (`MOVE_HEARTLESS_CATACLYSM`: 200, Shadow, physical or special by the higher stat, its own long animation built from Never-Ending Nightmare's and Black Hole Eclipse's pieces). Debug: Shadow Pokémon… → Give Shadow items.
  - With the burst selected in the move menu, the menu shows the moves it'll have (`GetShadowBurstMoves`, `GetDisplayedMove` in `battle_controller_player.c`). `EndShadowBursts` also runs at the start of every battle, finds a burst Pokémon by personality if it moved, and as a safety net un-Shadows any of the player's party that's Shadow without a heart gauge on record (a real one always has one).
- Shadow Shed has its own effect (`EFFECT_SHADOW_SHED`, `BS_ShadowShed`: Reflect, Light Screen, Aurora Veil, Safeguard and Mist end on both sides); it used Defog's, which crashed (Defog's code expects its evasion drop).
- The battle aura only follows a battler's own Pokémon sprite (`gMultiuseSpriteTemplate` with the battler's palette), not a sprite that took over a slot it no longer uses.
- Debug menu `Shadow Pokémon…`: make the party's first Pokémon a Shadow Pokémon, open its heart a bar, battle Shadow copies of your party, give/battle XD's.
- Still to do: Call, snagging (Snag Machine/Ball), the heart gauge opening and its limits (no level-up, evolving, move changes...), purification, the Purify Chamber and Shadow Lugia; the Shadow look outside battle (summary screen, party).

## Sinnoh's own flags (the split from Hoenn)

The Sinnoh port reused Emerald's flag numbers. `tools/pokemon_world/sinnoh_flag_split.py` moved every one a
Sinnoh map shared with anything outside Sinnoh (or with another Sinnoh flag) to Sinnoh's own range:
- `FLAG_SINNOH_START` (0x3000) to 0x33FF, kept in their own save sector (`SECTOR_ID_PW_EXTRA`, `include/pw_extra_save.h`;
  the save is now 37 sectors, 0x25000 bytes). Hidden items use ids from `SINNOH_HIDDEN_ITEM_ID_BASE` (0x1F00), like Unova's.
- Names only Sinnoh used keep their name (new value in `include/constants/flags_sinnoh.h`, generated); Hoenn names a
  Sinnoh map used got a Sinnoh copy, `FLAG_SN_<name>` (items, hidden items, hide flags, gym and Elite Four flags).
- Vars: `VAR_SN_ELITE_4_STATE`, `VAR_SN_MAUVILLE_GYM_STATE` (Sunyshore Gym), `VAR_SN_SLATEPORT_FAN_CLUB_STATE`,
  `VAR_SN_STARTER_MON` (ChooseStarter writes it in Sinnoh).
- Sinnoh's Hall of Fame sets `FLAG_SN_GAME_CLEAR` (GameClear in Sinnoh), resets its own Elite Four (also on a whiteout),
  continues in Twinleaf, and no longer runs Hoenn's game-clear script.
- Old saves: with Sinnoh progress (`VAR_SINNOH_STORY` > 0), Sinnoh's flags are copied from their old numbers once
  (`src/pw_extra_save.c`, table `src/data/sinnoh_flag_moves.h`). Hoenn flags Sinnoh had already changed stay changed.
- Check after adding Sinnoh content: `python3 tools/pokemon_world/sinnoh_flag_split.py --check` (lists any number
  Sinnoh shares again). Shared on purpose: system flags (Pokédex, Pokémon, running shoes…), FLAG_IS_CHAMPION, days.
- Not done: Galar's Hall of Fame (`EnterHallOfFame`) still sets Hoenn's FLAG_SYS_GAME_CLEAR.

## Shared flags and each region's game clear
- `tools/pokemon_world/flag_audit.py` lists every flag/var number that maps of two regions both use. It must report 0. A share that is meant (Kanto badges in both eras, Day Care egg, Union Room, ship tickets, Town Map landmarks, One Island's Pokémon Center scene, engine state such as the cable-club and Safari vars) goes in its allow-list with a reason.
- Each region has its own game-clear flag: Hoenn `FLAG_SYS_GAME_CLEAR`, Sinnoh `FLAG_SN_GAME_CLEAR`, Johto (and HnS's Kanto) `FLAG_HNS_SYS_GAME_CLEAR`, FireRed's Kanto `FLAG_KT_SYS_GAME_CLEAR`, Galar `FLAG_SWSH_082C`. `PW_GetGameClearFlag()` returns the one for where the player is. `GameClear` and `EnterHallOfFame` set it (Kanto also gets `FLAG_KT_IS_CHAMPION`). Before this, every Hall of Fame set Hoenn's.
- `PW_IsAnyGameClear()` (also a special) is what the PC's Hall of Fame option checks.
- Old saves: a Johto champion (`FLAG_HNS_IS_CHAMPION`) gets `FLAG_HNS_SYS_GAME_CLEAR` once on load (`gPwExtraSave.conversions`). Others can't be told apart, so Hoenn's flag stays as it was.
- Debug menu → Utilities → "This region game clear on/off".

## Visitors (arriving mid-story; src/pw_visitor.c, data/scripts/pw_visitor.inc)
Decisions in the "Region Entry Story Map" doc (Q1-Q9).
- `FLAG_PW_VISITOR_<REGION>`: set by `PW_UpdateVisitor()` (every map load, overworld.c) the first time the player is in a region they didn't start in (and has a Pokémon). Never cleared.
- Setting it counts the early gates as done (`CountEarlyGatesAsDone`): Kanto - Viridian old man up, Oak's Route 1 stop past, no parcel at Viridian's Mart, Oak in his lab and Blue not; Cerulean's exits open (its OnTransition). Hoenn - Littleroot/Route 101 past, Oldale open. Sinnoh - Route 201's grass, `VAR_SINNOH_STORY` raised to 8 (its story plays in order from Rowan's lab, below).
- Lab scene: Birch's, Oak's (FireRed), Elm's and Rowan's labs check `PW_VisitorStarterSceneReady` on transition (VAR_TEMP_E), and on frame the professor walks down, greets the visitor and `PW_EventScript_VisitorStarter` offers the starter bag with that region's three (starter_choose.c). `PW_StoreStarterChoice` keeps the choice in the region's own starter var, in its own numbering. `FLAG_PW_VISITOR_STARTER_<REGION>` marks it done. Elm's lab is hand-edited after import_hns.py (re-running the importer loses it, as with the World Travel edits).
- Region devices come from the professor, not from the visitor's mom: Juniper's Xtransceiver, Elm's Pokégear (in the lab, or on arrival if they'd rather look around first).
- Jubilife's Pokétch campaign checks `FLAG_SN_RECEIVED_POKENAV` (it checked the shared system PokéNav flag).
- Unova: `BwScript_SkipUnovaOpening` (bw_script.c) runs Black's new-game set-up, then sets what Black's Nuvema opening leaves (player's house, Bianca's house, the lab, Juniper's Route 1 lesson: flags and work values traced from Black's scripts, zones 389-392, 396, 317). Other towns keep their own scenes (each waits on its own work value, like Johto). Juniper's lab (hand-edited after import_bw.py) shows Juniper (flag 505) for the visitor scene; the choice goes in Black's 0x4030 with flag 0x961.
- Unova in order (the owner's design, 2026-12): a visitor's Black story plays chapter by chapter, gyms in any order. tools/pokemon_world/bw/visitor_chapters.py (run with the Black ROM) writes src/data/bw_visitor_chapters.h: 15 chapters (Accumula's speech ... Opelucid), each with the flags of its scene people and what marks it done (a flag only its last scene sets, or a Black work value). `PW_VisitorHidesObject` (event_object_movement.c) hides a later chapter's people, `PW_VisitorScriptDormant` (script.c on-frame tables, field_control_avatar.c coord triggers) keeps a later chapter's scenes from starting. Gym Leaders in their own Gyms are never in a chapter (Brycen's 0x244 is left out); the people blocking Gym doors are. `BwScript_SkipUnovaOpening` also counts Juniper's Accumula Pokémon Center tour as done, so Plasma's speech plays. Not during Black 2's time skip.
- The welcome (`PW_TryVisitorWelcome`, on a step; table `sWelcomes`, Unova and Johto): a visitor's first outdoor step in a region they haven't had a starter in, away from the lab's town, the professor walks up ("heard a Champion was coming"); YES warps to the lab, NO marks the town for Fly. `FLAG_PW_VISITOR_WELCOME_<REGION>`. The lab's greeting knows they met (`PW_VisitorWasWelcomed`) and the farewell points to the story's start.
- The League excuse: Opelucid Gate's north exit (coord events in its map.json, `PW_EventScript_VisitorLeagueGate`) turns a visitor back until every chapter is done (`PW_VisitorLeagueClosed`).
- Unova's opening for a visitor (hand-edited after import_bw.py: Juniper's lab, Unova_Route1_1 Trigger0, Unova_AccumulaTown Trigger1/2). Juniper gives the Xtransceiver (`PW_EventScript_VisitorXtransceiver`: lab, or the welcome's NO). `BwScript_VisitorOpeningDone` (every Unova map load, repairs old saves) skips her Route 1 lesson (Black flag 508) and the hero's mom on Route 2 (0x407D). The end of Route 1 is Juniper's own call (`PW_EventScript_VisitorJuniperCall`, 0x4A7C = 1). Cheren and Bianca meet the visitor in `PW_EventScript_VisitorMeetsFriends` before Black's scene. The hero's house is a guest house and its Mom the Host (text files 428-430 in pw_met.c `sBwTextOverrides`).
- Johto in order (data/scripts/pw_visitor_johto.inc, src/data/pw_visitor_johto.h; Johto's map scripts are hand-edited after import_hns.py, never re-run it): nine chapters (`PW_VisitorJohtoChapter`: Elm's errand, Sprout Tower, Slowpoke Well, Silver in Azalea, Dance Theater, Burned Tower, Lake of Rage, Radio Tower, the legend). Later chapters' people and scenes wait (`JohtoHidesObject`, `JohtoScriptWaits`); `JOHTO_NEVER` is for the original's roadblocks (gym-door Rocket and sage, Mahogany's candy seller...). Gyms are open in any order: a victory doesn't set a visitor's story vars, `UpdateJohtoVisitor` (every map load) catches them up. It also runs the six towns' road-trigger setups at once (split into `*_Setup`).
- Elm calls as each Johto chapter opens (`PW_TryVisitorCall`, on a step outdoors; the last one called about is in FLAG_PW_JOHTO_HINT_START's 4 bits) and says the same in his lab. A visitor plays the real errand: Mr. Pokémon, the theft, Silver in Cherrygrove (the officer waits in the lab until then).
- Johto's versions (`PW_VisitorJohtoKind`): 1 the Indigo League's Champion, 2 has been to Kanto, 3 never. Single lines use `VisitorLine.who` (LINE_*). New Bark's mom is a host to visitors. Reception Gate: closed until the story is through, then all eight Johto Badges.
- Hoenn in order (data/scripts/pw_visitor_hoenn.inc, src/data/pw_visitor_hoenn.h): thirteen chapters (`PW_VisitorHoennChapter`: Route 103's rival, Petalburg Woods, Devon Goods, Steven's Letter, Meteor Falls, Mt. Chimney, Weather Institute, Mt. Pyre, Magma Hideout, the submarine, Space Center, Seafloor Cavern, the sky). `sHoennScripts` and `sHoennFlags` hold a later chapter's scenes and people back; `UpdateHoennVisitor` (every map load) keeps the houses, Norman's Gym and Sootopolis in step. `VAR_BIRCH_LAB_STATE` 3 = sent to Route 103, 4 = Pokédex scene waiting, 5 = begun.
- Hoenn for a visitor: Birch gives the PokéNav and calls as chapters open; Norman is a stranger, open from the start (first talk plays Wally's scene, then walk back in); the woman in the player's Littleroot house is a host; Ever Grande's guards turn a visitor back until chapter 13, then ask for all eight Badges. Match Call texts go through `PW_FieldTextOverride` too. Norman's ticket visit works from the front door as well as from the bedroom (players_house.inc).
- Sinnoh in order (data/scripts/pw_visitor_sinnoh.inc, src/data/pw_visitor_sinnoh.h): sixteen chapters (`PW_VisitorSinnohChapter`: Rowan's lab, Barry's parcel, Trainers' School, Barry on Route 203, Jubilife's grunts, Valley Windworks, Eterna Forest, Eterna's statue, Eterna's Galactic building, Veilstone's warehouse, Pastoria, Celestic Town, Canalave's library, the lakes, Galactic HQ, Spear Pillar). Scenes wait through `sSinnohScripts` and `sSinnohFlags`, or in the map script with `sn_visitor_waits chapter, dest` (asm/macros/event.inc). `UpdateSinnohVisitor` (every map load) keeps people and old saves in step (a save raised to 28 by the old rule goes back to 8 if Eterna's Galactic building isn't done).
- Galar for a visitor (`src/data/pw_visitor_galar.h`, `data/scripts/pw_visitor_galar.inc`): 22 chapters by VAR_SWSH_/FLAG_SWSH_; `badge` in the chapter table is the Badge its scenes wait for. The hack's scenes checked that a LATER Badge wasn't won; visitors skip that check (`call_if_set FLAG_PW_VISITOR_GALAR` above it). Roadblocks are `GALAR_NEVER`. Galar has no Fly, so a NO to Magnolia points to the Flying Taxi (its guards are gone for a visitor). `FLAG_PW_GALAR_HINT_START` +0-4: her last call. `PW_VisitorGalarCup`: Wyndon Stadium's desk. Coord triggers may be a FLAG (Route 6, the Hero's Bath, Peony, the fossil fight), which is how shared vars were split.
- Sinnoh for a visitor: Rowan gives the Pokétch and calls as chapters open; Barry is a stranger who runs into the player in Sandgem (`PW_EventScript_SinnohMeetBarry`); his mother hands over the parcel; the player's Twinleaf house has a host; Roark is in his Gym from the start; the League's guard waits for chapter 16, then all eight Badges.
- Galar: `VAR_SWSH_4055` (the hack's opening, FireRed's Oak's-lab var) raised to 9; Magnolia's house (Route2_1_Swsh, hand-edited after import_swsh.py) has the visitor scene; the choice goes in `VAR_SWSH_4031`. Gyms in the hack check only the previous badge flags at the leader (Nessa battles anyone), so no endorsement gate stops a visitor; Leon's Route 2 endorsement scene and the Motostoke registration still play as written.
- Kanto for a visitor (`src/data/pw_visitor_kanto.h`, `data/scripts/pw_visitor_kanto.inc`): 13 chapters by VAR_MAP_SCENE_/flags, FireRed's Kanto only (`IsKantoVisitor` is off after the time skip; the welcome is also off on the Sevii Islands and while `FLAG_PW_OAK_KIDNAPPED`). No S.S. Anne chapter (`WorldTravel_SkipsSSAnne`). Oak has no device to give: `TryKantoCall` rings the first one they own, and without one there are no calls.
- Kanto: `UpdateKantoVisitor` raises the tutorial vars on every map load. Viridian Gym's door waits for chapter 11 (Silph Co. done), not for seven Badges; that Badge is what keeps the League shut until the story is through. Test numbers and starts: LD save with VAR_PW_START_REGION 2 and FLAG_PW_VISITOR_KANTO.
- Done since: Met flags, scaled rival battles (Q5), the time-skip choice (Q6: a YES/NO at Johto's Hall of Fame, asked again at rematches; the S.S. Aqua's Kanto run waits for it; data/scripts/kanto_time_skip.inc), Celio without a league (Q7: One Island's Celio asks for the Ruby with no National Dex check), Pokédex pages (Q8, below).

## Met flags (src/pw_met.c, include/constants/pw_met.h)
- 118 characters (`CHAR_x`), one flag each for the whole game (`FLAG_PW_MET_START` + n, PW flags 0x5C-0xD1). Scripts: `checkmet CHAR_x` (VAR_RESULT) and `setmet CHAR_x` (asm/macros/event.inc).
- `PW_HasMet` = the flag, or the story's evidence: a Gym Leader's badge, the region's Hall of Fame for its Elite Four/Champion, the start region's opening characters, a visitor's professor (their visitor scene).
- Done: Oak's reunion (Kanto lab); Hoenn: Norman as a stranger Gym Leader for non-Hoenn players (all his lines), Steven (Route 120), Wally (Mauville, Victory Road), May/Brendan (Lilycove); Johto: Silver (Burned Tower); Sinnoh: Barry (Canalave), Rowan and the assistant (library), Cynthia (Lake Valor); Unova: Cheren, Burgh, Bianca (Castelia), N (Nimbasa, Chargestone); Galar: Hop on arrival (Hulbury harbour, Wyndon station), Leon (Route 2 endorsement), lines recalling Postwick/the Weald; FireRed reunions with Lance (Lake of Rage), Koga and Bruno (Johto's Elite Four), Bill (Ecruteak), Blue (later Viridian Gym).
- Visitor and reunion lines: src/data/pw_visitor_lines.h (one table, every region: {original, visitor line, region, character, unless flag, reunion}), asked by ScrCmd_message and the trainer defeat text; the original labels are made global (::) in their scripts. Unova's Black text lines: `sBwTextOverrides` in pw_met.c (asked by bw_script.c's Message()).
- Galar's arrival scene: Hop objects added to Hulbury_5_Swsh and Postwick_69_Swsh (FLAG_PW_HIDE_ARRIVAL_HOP), hand-edited after import_swsh.py.
- Galar's League ending (PokemonLeague_5_Swsh): the hack left FireRed's Oak lines on Leon (the object whose gfx is named SWSH_PROF_OAK is Leon). Rewritten as Leon congratulating the player and comforting Hop; hand-edited after import_swsh.py.

## Scaled rival battles (src/pw_rival_scaling.c)
- For a visitor of the rival's region, `PW_ScaleRivalParty` (end of CreateNPCTrainerPartyFromTrainer) raises the rival's team so its strongest Pokémon matches the player's strongest: every member up by the same number of levels, evolved by level, level-up moves relearned unless the battle sets them, a new species name unless nicknamed. Never lowered; starters fight the originals.
- The rival battles: src/data/pw_rival_trainers.h, generated by tools/pokemon_world/rival_trainers.py (Blue, Silver, May/Brendan, Barry, Cheren/Bianca, Hop; 164). Other important battles can be added to that list later.

- The Options menu's VISITOR BATTLES (`optionsVisitorOriginal` in SaveBlock2, a spare option bit; 0 = SCALED): ORIGINAL turns off both this and the Gym Leaders' rematch teams for visitors (`PW_GetVisitorGymTeam`). The Options list scrolls (src/option_menu.c `sTopItem`).

## Hoenn: the rival before Victory Road (data/maps/EverGrandeCity/scripts.inc)
- May/Brendan wait by Victory Road's entrance in Ever Grande City (an object hidden by FLAG_PW_EVER_GRANDE_RIVAL); walking up the stairs below it (or talking to them) starts one last battle with a fully evolved team: Tropius, Swellow, two of Pelipper/Ludicolo/Camerupt as at Lilycove plus the third, and their starter (Sceptile/Blaziken/Swampert, level 48). It's their final battle, so the starter Mega Evolves.
- Trainers TRAINER_MAY/BRENDAN_VICTORY_ROAD_<player's starter> reuse six unused Emerald trainer ids (TRAINER_RED, LEAF, BRENDAN/MAY_PLACEHOLDER, GRUNT_UNUSED, DUDLEY), so no other trainer's id (or defeat flag) moved. A visitor who never met them gets a first-meeting introduction (checkmet CHAR_HOENN_RIVAL).

## Mega Evolution, Z-Moves, Gigantamax/Dynamax and Terastallization (src/pw_ace_gimmicks.c)
- Battles: every battle of the Gym Leaders, rivals, evil team admins/bosses, Elite Four and Champions (src/data/pw_ace_trainers.h, generated by tools/pokemon_world/ace_gimmicks.py), plus Emerald's Frontier Brains (frontier_util.c).
- Applied in the game when the team is built, after a visitor's scaling: in the player's start region nothing until 4 of its badges; otherwise the ace (highest level, last of a tie) gets one mechanic: Galar's own characters Gigantamax first, everyone else (other regions' characters appearing in Galar too) Mega first, then a signature Z-Move; anyone can use any of the three (it's taught the move the Z-Move needs). Final battles (a rival's or evil boss's last, all Elite Four/Champion battles, Gold Symbol brains) give the mechanics the ace didn't use to other members that fit them, one each. Champions use all four even where no Pokémon has its own: a type Z-Crystal for its strongest damaging move, a plain Dynamax, a Tera Type of its own first type (a Mega still needs a Pokémon that can). Terastallization counts as a Pokémon's own only for Ogerpon (its mask's type) and Terapagos (Stellar).
- Choices (the CHOICES table): Leon's Charizard G-Max; Red's and Alan's Mega X; FireRed Blue's and Tucker's Mega Y; Lt. Surge's Raichu Mega X, Wattson's Mega Y; Cynthia's Garchomp Mega Z. Sidney's Absol and Maylene's Lucario take their classic Megas (the default: the first Mega in the form-change table).
- Every trainer's team is tidied: a Pokémon listed in a G-Max/Mega form (Galar's import) goes back to its usual form, and a Mega Stone that isn't its own is taken away (Galar's stray Venusaurites).
- Per-trainer assignments (DIRECTIVES in ace_gimmicks.py, the user's list) come first: a named Pokémon (its strongest of that species) or the ace gets a Mega, a Z-Crystal (its own type's if none is named; it's taught a move of that type if it has none), a (G-Max) Dynamax or a Tera Type; NONE means no mechanics (Piers, Shelly, Ariana). The automatic rules then fill in what's left. Galar's Gym Leaders are exempt from the 4-badge rule.
- Party changes made for this: Matt has Sharpedo (ORAS's Hideout moves: Ice Fang, Scary Face, Slash, Poison Fang; src/data/trainers.party); Phoebe's last Dusclops is a Dusknoir; Ghetsis's Bisharp is a Kingambit with Kowtow Cleave for Night Slash (pw_party_patches in tools/pokemon_world/bw/trainers.py).
- A Gym Leader with rematch teams gives a player from another region the strongest rematch team whose ace isn't above the player's top level (`PW_GetVisitorGymTeam`, sVisitorGymTeams).
- Evil team admins and bosses are raised for a visitor like the rivals (`PW_GetScaledVillainRegion`, used by pw_rival_scaling.c), and every region's Gym Leaders too, whichever team they bring (the user, 2026-12-22: SCALED covers every region).

## Hoenn's Mega Ring (data/scripts/pw_mega_ring.inc)
- As in ORAS: after Steven's questions on Route 118 a Lati flies in and takes the player to Southern Island, where Steven and the player win a multi battle against a Magma and an Aqua grunt (PARTNER_STEVEN_SOUTHERN_ISLAND) and Steven gives the Mega Ring. No free Latias/Latios. A loss resets the scene to Route 118. Flags FLAG_PW_SOUTHERN_ISLAND_SCENE, FLAG_PW_RECEIVED_HOENN_MEGA_RING.

## Hoenn's Delta Episode (data/scripts/pw_delta_episode.inc, src/pw_delta.c)
- ORAS's post-game, with both teams. VAR_PW_DELTA_EPISODE (DELTA_* in constants/vars.h) is the part; each map's Delta people are behind FLAG_TEMP_1F/1E and shown by PW_DeltaUpdateObjects (table in pw_delta.c). Trainers TRAINER_DELTA_* (after Galar, no defeat flags); Zinnia is TRAINER_CLASS_LOREKEEPER and plays Zame's GBA remix (MUS_STREAM_HOENN_VS_ZINNIA, credited).
- Order: Hall of Fame -> Dad brings star show tickets (houses state 6, not the S.S. Ticket) -> Littleroot (Zinnia, rival) -> Petalburg (Tabitha at Wally's) -> Devon 3F -> Granite Cave (Zinnia, Meteorite) -> Space Center 2F (plan) -> Meteor Falls (Draconids, elder) -> Devon raid (3 grunts) -> Space Center (5-Mightyena double, then Matt+Tabitha multi with Steven, PARTNER_STEVEN_DELTA; Zinnia takes the Key Stones) -> Magma and Aqua hideouts (Maxie: Cameruptite, Archie: Sharpedonite) -> Route 131 Wallace -> Sky Pillar floors (lore) -> summit.
- Summit: PW_DeltaRayquazaState 0 = summoned and caught here, 1 = caught but not in party (bring it), 2 = in party (alternate lines). Rayquaza learns Dragon Ascent, Zinnia battle, Rayquaza flight, meteor, then a crash landing on Birth Island: wild Deoxys Normal Forme L80. Ending narration and Zinnia's letter, warp to the bedroom; houses state back to 3 so Dad's S.S. Ticket scene plays.
- Tested: Littleroot, summit with Rayquaza in party, battle win, flight and meteor, Birth Island Deoxys and the ending text. Not played: Petalburg through Route 131, the summit's other two Rayquaza states, the Mega Ring battle's end.
- Harness: Web_DebugWinBattle ends the current battle as a win after the next choice.

## Alola on the Sevii Islands (src/pw_alola.c, data/scripts/pw_alola*.inc)
- Script: Claude Docs "Alola on the Sevii Islands — Script". Generators in tools/pokemon_world/: alola_script/ (text,
  run `python3 -m alola_script.build` from tools/pokemon_world), alola_scripts.py (event scripts), alola_world.py
  (objects/triggers/hidden items + computed visibility flags), alola_maps.py (Ultra worlds, clearing, arena),
  alola_trainers.py, alola_gfx.py, alola_galar_swaps.py. Re-run them after editing; never hand-edit their output.
- State: VAR_PW_ALOLA, _STARTER, _HOLES, _FINALE, _STEPS, _LEGEND, _EGG, _HOLE (vars.h); real flags at
  FLAG_ALOLA_START (saved in gPwExtraSave.alolaFlags); FLAG_ALOLA_VIS_* are computed (src/data/pw_alola_vis.h).
- Parts: 1 Island Challenge, 2 Ultra Wormholes, 3 Darkness over One Island (Necrozma roams Sevii after), 4 Cosmog Egg
  at Mr. Pokémon's house. Z-Crystals play Sun/Moon's jingle (MUS_STREAM_ALOLA_Z_CRYSTAL).
- Played on the web build (Dec 9): the festival opening through the starter choice; the Egg scene (met-neither
  opening) through the Egg and Lunalium Z. Not played yet: the challenge battles, wormholes, the finale.

## Items around the world (Dec 10, 2026)
- tools/pokemon_world/pw_items.py (Alola-era items, BP shops, restaurants' waiters, Liberty Pass scene, Azure Flute
  at Spear Pillar) and tools/pokemon_world/pw_megas.py (Mega Stones, orbs, Origin items, gifts, Stone Salesmen).
  Both idempotent; each keeps the other's spots (run pw_items.py first). Spots: *_spots.txt next to them.
  pw_megas inserts calls into existing scripts marked "@ pw_megas" (stripped and re-added on each run).
- Flags: Alola range spare slots 0x16-0x1D (Ice Stones, Liberty grunt/pass, Azure Flute: PW_FLAG_* in flags.h);
  new saved range FLAG_PW_ITEMS_START 0x3600 (gPwExtraSave.pwItemFlags): 0x00-0x7F balls/gifts, 0x80+ hidden items
  (ids PW_HIDDEN_ITEM_ID_BASE_2 0x1C00). Two Island's Ball Merchant lists balls seen (gPwExtraSave.ballsSeen).
- Mega Ring aides (src/pw_mega_gifts.c, data/scripts/pw_mega_gifts.inc): after a region's 4th badge (Kanto, Johto,
  Sinnoh, Unova) the first Pokémon Center heal brings Oak's/Elm's/Rowan's aide or Bianca with the ring + starter's
  stone. Hooked in HealPlayerParty (nurse = last talked object) and Black's heal command; runs from
  ProcessPlayerFieldInput. Steven's Route 118 scene skips if the player has a ring.
- New item ITEM_AZURE_FLUTE (989): Cynthia's grandmother (Celestic House 2) after Sinnoh's E4; Spear Pillar summit
  trigger -> Hall of Origin (Arceus). Lock Capsule from the Castelia rich man (Liberty Pass scene, Z57).
- Mega Stones cost 10,000. Bug-Catching Contest uses Sport Balls. Casteliacone vendor sells every other day.
- Played on the web build: Kanto aide scene, Erika's gift, the Azure Flute to the Hall of Origin. Not played: the
  rest (other aides, gifts, salesmen, hidden stones, Liberty Pass scene).
- Harness additions: Web_DebugRemoveItem, Web_DebugSetFlag (call2), Web_DebugGiveItem.

## The last missing species (Dec 16, 2026)
- Enamorus flies out of the Hisui portal at the end of its first-opening scene (seen in the Pokédex), then roams
  Sinnoh at Lv 70 until caught (src/roamer.c, PW_EnamorusKeepRoaming on every map change: knocked out or no free
  slot, she's added back later; FLAG_PW_ENAMORUS_OUT).
- Poltchageist (Counterfeit and Artisan) in the Burned Tower B1F's grass (import_hns.py PW_WILD_SLOTS); its
  evolutions need the teacups. Unremarkable Teacup sold by every restaurant waiter; the Masterpiece Teacup is a
  hidden item on Burned Tower B1F (9,3), and once found the waiters sell it too (pw_items.py).
- Side statics (src/pw_story.c, sSideStatics; FLAG_PW_SIDE_STATIC_START): the Loyal Three in Johto once Ogerpon's
  joined, holding its three masks (Ogerpon no longer brings them); caught or knocked out, gone. Pecharunt on
  Sprout Tower 3F once all three are done: until it's dealt with, Violet City's maps play Mochi Mayhem, the people
  there are tinted purple, spin in place, only talk about mochi (nurse and clerk too) and trainers don't see the
  player; four possessed trainers block the tower (hooks: overworld.c, event_object_movement.c,
  field_control_avatar.c, trainer_see.c). The Treasures of Ruin in later Unova after the time skip, back until
  caught. Spots: story_world.py SIDE_STATICS.
- Played headless: a Loyal Three battle and the last one's hint, Violet's tint/spin/music, the mart clerk, a
  blocker, Pecharunt and the town's recovery, Chi-Yu. Not played: the Enamorus scene itself and her roaming.
- Careful: a whole pw_items.py run also rewrites maps later generators touched, and a story_world.py run can
  reorder story objects after the Shadow story's; restore the unintended maps (git show HEAD:...) after either.

## Forms (Dec 16, 2026; src/pw_forms.c)
- Wild forms in code, not in the generated tables: every wild Pokémon (CreateWildMon) and scripted wild battle
  (CreateScriptedWildMon) passes through it. Vivillon gets a random pattern (Fancy and Poké Ball rare), Flabébé's
  line a random colour, Pumpkaboo/Gourgeist a random size, Squawkabilly a random colour, Sinistea/Polteageist
  Antique 1 in 10. Shellos/Gastrodon are East Sea east of Mt. Coronet (Routes 212, 213, 222, 224, 230, Pastoria;
  from Platinum/DP) and everywhere in Galar (Sword/Shield have only East). Spewpa evolves into a pattern picked
  from its personality (GetEvolutionTargetSpecies -> PW_EvoForm).
- sWildFormAdds: extra land encounters on fitting maps: more Flabébé colours (Route 117, Floaroma Meadow,
  Route 212 North's Floette, Johto's National Park), Paldean Tauros in Unova (Combat: Route 10 / later Route 23,
  Blaze: Desert Resort, Aqua: Route 14).
- Web_DebugFormRolls(species) prints 40 rolls (harness).

## Galar's legendaries (Dec 16, 2026)
- The hack's own legendaries are gone; Sword/Shield's stay (Zacian/Zamazenta, Eternatus, Type: Null, Kubfu, the
  Crown Tundra's, the Galarian birds, the Regis, Melmetal Gmax, Dynamax Adventures). Removed events became the
  importer's off-map filler objects (x/y -100, so later local ids keep their numbers) or lost their coord
  triggers: Groudon, Kyogre, Rayquaza, Zygarde, Xerneas, Yveltal, Shaymin, Marshadow, Zarude, Victini, Celebi,
  Dialga/Palkia/Giratina/Mewtwo, Zeraora, Diancie, Tapu Fini/Lele, Jirachi, Cresselia/Darkrai, the Seafoam
  Articuno, Navel Rock's Ho-Oh/Lugia, Birth Island's Deoxys, Manaphy/Phione, Meloetta (Circhester), Meltan
  (Ballonlea), the random-legendary dens (Postwick_3/114/115/116) and Wyndon's password NPC (codes for gifts).
  Naganadel left the Max Raid dens' roll (random 9). Magearna's Motostoke gift stays.
- The Flying Taxi birds were the hack's Ho-Oh sprite slot (it became Lugia): now OBJ_EVENT_GFX_SPECIES(CORVIKNIGHT),
  also in swsh_gen.py.


## Mega Stones, Colress's devices, the prize room, Gen 3 Unova sprites (Dec 16, 2026)
- The 21 Legends: Z-A Mega Stones not yet in the world are hidden items (pw_megas.py HIDDEN_ITEMS 21-41): Kalos's in
  Johto (where the Kalos update happens), Alola's on the Sevii Islands, Falinks's on Galar's Route 8, Paldea's in
  later Unova, Absolite Z on Route 120. pw_megas.py also reorders/moves things on maps it didn't mean to change:
  restore those from HEAD after running it.
- Colress at One Island's Center (after the Shadow story's Unova chapter) gives the N-Solarizer with Solgaleo in the
  party, the N-Lunarizer with Lunala (PW_Shadow_EventScript_PcColressAgain; text ShadowU11_07-10), else the old
  Unity Splicers talk.
- The SwSh Ultimate Plus "Tower of Members" prize room (WildArea_7_Swsh, reached by beating the Channeler in
  Postwick_152): one pick per tower win, now rare Galar items (Exp. Candy XL x3, Dynamax Candy x3, Wishing Piece,
  Armorite/Dynite Ore x5, Max Mushrooms, Max Honey, Ability Patch, Gold Bottle Cap, Galarica Wreath) instead of form
  items; its Greninja and Zarude battles are gone. Every old prize has another source.
- The Corviknight taxi birds (38 objects on *_Swsh maps) use Corviknight's sprite; the hack's Ho-Oh slot fell back
  to Lugia. swsh_gen.py maps HO_OH to Corviknight.
- Gen 3 overworlds the owner supplied for Cheren, Bianca, Ghetsis, Colress, Juniper and Plasma Grunts:
  OBJ_EVENT_GFX_PW_SIDE_<NAME> (side_story_gfx.py SUPPLIED). Use them outside Unova (the owner's rule); Colress at
  One Island uses his. Still Gen V outside Unova: Looker at One Island, the plane/train attendants on roofs.
- Kagero's Greninja challenge (Ever Grande City, beside the path to the League door; data/scripts/pw_greninja.inc,
  trainer + person in story_world.py): carry one Greninja and nothing else, beat his six Lv 50 Greninja, and it
  becomes SPECIES_GRENINJA_BATTLE_BOND (PW_GreninjaBattleBond in src/pw_forms.c). Repeatable for another Greninja.
  story_world.py's mon() now writes moves after the IVs (the party format needs that).
- Meloetta (the owner's design; src/pw_meloetta.c, data/scripts/pw_meloetta.inc): once Master Rank contests of three
  different categories are won, in Lilycove or Hearthome (gPwExtraSave.contestMasterWins; Master Rank ribbons on any
  party or Box Pokémon count too), it is Entry No. 3 of every Master Rank contest, with no Trainer ("???"). Win one it's
  in: it sings on the stage and turns into its Pirouette Forme (FLAG_PW_MELOETTA_BEATEN), then follows the player out
  into the lobby and joins at Lv 50 with Relic Song (FLAG_PW_MELOETTA_JOINED). Lose and it slips away until the next
  one. With no room it waits in either lobby. Harness: Web_DebugContest(category | won mask << 8 | Hearthome << 16 |
  after-results only << 18), then Web_DebugContestAfter(winner).
- Zarude and Dada Zarude (the owner's design; data/scripts/pw_zarude.inc, placed by story_world.py, computed flags in
  src/pw_story.c). Zarude: Lv 60, behind the hut on the Isle of Armor (IsleOfArmor_14_Swsh 72,12), back on the next
  visit until caught (FLAG_PW_ZARUDE_CAUGHT). Dada Zarude: the Survival Area's southwest grove; the triggers at (10,28)
  and (10,29) start the rescue (two wild Rhydon, then a Rhyperior that Dada Zarude leaves at half HP; neither can be run
  from), FLAG_PW_DADA_SAVED; then it battles the player at Lv 60, again whenever asked, until caught
  (FLAG_PW_DADA_CAUGHT). The town's cameraman stands aside until then: he used to wander into the one-wide path.
- A scene that fades out and back in on the same map uses fadescreenswapbuffers: a plain fadescreen pair applies the
  time-of-day tint twice, and the map stays too dark.
- Marshadow (the owner's design; data/scripts/pw_marshadow.inc, placed by story_world.py): once a Unova League is beaten,
  Shauntal and Marshal argue over it on Celestial Tower's roof, in Black's Unova (after Alder's own scene there: Black's
  flag 0x30C) or later Unova. The trigger at the top of the stairs (16,16) starts the scene and their double battle
  (Lv 66-68; two Pokémon able to fight are needed), FLAG_PW_MARSHADOW_WON; then Marshadow joins at Lv 60,
  FLAG_PW_MARSHADOW_JOINED, which ends it in both Unovas. With no room it waits on the roof.
- Unova's ground heights (graphics/unova*/chunks/*.json 'heights') are the highest surface of the map model under each
  tile, without its cloud layers (import_bw.py ground_mesh): with them, everyone on Celestial Tower's roof and in Black
  City was drawn at the height of the clouds.
- The one Manaphy Egg (data/scripts/pw_manaphy.inc, PW_GiveManaphyEgg in src/pw_story.c): in the Abyssal Ruins' last
  room (Z248, the alcove at 7,22) of both Unovas, placed by story_world.py; FLAG_PW_MANAPHY_EGG clears both. Its
  object, OBJ_EVENT_GFX_PW_MANAPHY_EGG, is Manaphy's own Egg icon (graphics/pokemon/manaphy/icon_egg.png).
- Later Unova's Abyssal Ruins: the inscriptions (type 6 triggers, A pressed) open each floor. import_bw.py now places
  them for Black 2 as well; Black 2's 0x230 is Black's 0x243 (the plaque's text), its 0x3E9 in zone 245 is Black's
  0xE9 (steps taken), and its step scripts are 10471-10475 (Black's are 10461-10465).
- Meltan: slots 2 and 7 (25%, Lv 25) of the seven Tanoby chambers' tables in `src/data/wild_encounters.json` (Unown's letters are random, not by slot). Half hold a Metal Candy (`ITEM_METAL_CANDY`, the Rare Candy's icon in steel colours). Each one used on it (`ItemUseCB_MetalCandy`, `src/party_menu.c`) raises its evolution tracker, never shown; `IF_PW_ITEM_FED` evolves it into Melmetal at the next level-up from ten.
- Original Color Magearna: a static Lv 65 in later Unova's N's Castle playroom (`Unova2_NSCastle_Z274`, behind the half-pipe; `data/scripts/pw_magearna.inc`), back on the next visit until it's caught.
- A story static that slips away uncaught: `callnative PW_StaticGone` before `removeobject` (hidden until the next map load; without it the computed flag lets it back in at the next step).
- Debug: `Web_DebugGiveItem(item | count << 16)`.
- The owner's Mythical list is all placed. Zeraora is
  saved for the next Shadow story.
- The white Pikachu family (the owner's design: a ghostly-white separate form, not a shiny):
  SPECIES_<FORM>_WHITE for Pichu, Pikachu and every Pikachu form (cosplay, caps, Partner, Gigantamax), Raichu,
  Alolan Raichu and Mega Raichu X/Y. tools/pokemon_world/white_pikachu.py makes the white palettes (normal, shiny,
  overworld) and icons in graphics/pokemon/<form>/white/ and registers everything: species.h, the graphics,
  species_info/pw_white.h (the originals' entries on the white graphics), the form tables, white form-change
  tables (Gigantamax/Mega go white -> white) and the Z-Crystal rows. Re-run it after changing an original entry.
  Mega Raichu Y keeps its yellow mane (the owner likes it). `--preview out.png` draws a check sheet.
- Ilex Forest's shrine (data/scripts/pw_pichu.inc; the sign wrapped by story_world.py BG_WRAPS): a Pichu leading
  the party draws out the white Pichu (Lv 30); with the white Pichu leading, the Spiky-eared Pichu comes (Lv 30,
  Helping Hand/Volt Tackle/Swagger/Pain Split). The player keeps both; FLAG_PW_PICHU_WHITE_CAUGHT,
  FLAG_PW_PICHU_SPIKY_CAUGHT. Spiky-eared Pichu now has stats near Raichu's (55/85/50/85/75/105) and uses the
  Light Ball and Pikanium Z. story_world.py also reorders Ilex Forest's objects: restore the map from HEAD and keep
  only the shrine sign's script change.
- The shrine scene is a real cutscene: the lead comes out beside the player, a pale flash (FLDEFF_PHOTO_FLASH), the
  white Pichu flickers in at the shrine and walks down; the Spiky-eared one jumps out from behind the shrine and runs
  round to face the white Pichu. Both say hello (hops, a heart) after the catch. Scene actors: PEOPLE['IlexForest_Hns']
  (PICHU_LEAD, PICHU_LEAD_WHITE, PICHU_WHITE, PICHU_SPIKY).
- Test helpers: Web_DebugWinBattle(7) catches the wild Pokémon; Web_DebugSwapLead(slot); Web_DebugFx(packed) fires a
  cutscene effect (see web.c); Web_DebugDexFill(n) marks the first n National Dex entries caught.

## Key items and the professors' rewards (Dec 16, 2026; data/scripts/pw_keyitems.inc)
- Professors (story_world.py WRAPS: Oak in both labs, Elm, Birch, Rowan, Juniper in Black and in Black 2, Magnolia
  and Sonia) check the Pokédex before their own script (PW_ProfessorReward, src/pw_forms.c): the Exp. Charm at 50
  caught, the Catching Charm at 100 (any professor), the Pokémon Box Link once their own regional page is complete,
  the Glimmering Charm from Juniper once Terapagos is caught. Galar: Magnolia (Bill's sprite in her house,
  Route2_1_Swsh) until Galar's cleared, then Sonia (Lorelei's sprite, Wedgehurst's lab).
- Rotom Catalog: a bored clerk sells it for ¥100,000 by Rotom's appliances (Eterna's Galactic building, Unova's and
  later Unova's Shopping Mall Nine).
- Prison Bottle: an item ball on Hyperspace's Tin Tower roof (kalos_world.py hoopa(); FLAG_KALOS_VIS_HS_BOTTLE).
  Hoopa caught Unbound reverts to Confined (PW_HoopaConfined).
- Reveal Glass: Black 2's own event at the Abundant Shrine.

## Partner Pikachu and Eevee starters (Dec 17, 2026; src/pw_partner_starters.c, data/scripts/pw_partner_starters.inc)
- In Oak's (FireRed) and Elm's (Heart & Soul) labs, talking to the professor while the three balls are on the table
  makes them admit to two more: Let's Go's partner Pikachu and Eevee (SPECIES_PIKACHU_STARTER, SPECIES_EEVEE_STARTER),
  set on the floor at 5,2 and 7,2 (FLAG_TEMP_1D/1E hide them; FLAG_PW_PARTNERS_SHOWN_KANTO/JOHTO keep them shown
  while the choice is open). Both labs' map.json and scripts.inc are hand-edited for this.
- VAR_PW_PARTNER_STARTERS: bits 0-1 the player's partner from Oak, 2-3 from Elm, 4-5 Blue's (1 Pikachu, 2 Eevee).
- Kanto: Oak hands Blue the other partner. VAR_KT_STARTER_MON = 2, so every Blue battle uses FireRed's Squirtle
  teams; PW_SwapBlueStarter (CreateNPCTrainerPartyFromTrainer, FillPartnerParty) swaps his starter line for his
  partner, which never evolves (as Let's Go's rival's), with its own level-up moves.
- Johto: VAR_HNS_STARTER_MON = 1, so Silver steals Totodile and has his Feraligatr teams. Blue gets the partner
  Eevee if he has no starter yet (the player hadn't chosen in Kanto).
- Blue's starter (PW_BlueStarterLine): his partner; else Kanto's choice; else Squirtle (the player never chose in
  Kanto). The swap also turns his other-starter teams into that line, and picks the Shadow story's Blue partner
  (PW_BluePartnerTrainer). A partner starter gets no Mega Stones from the starter gifts.
- Not offered in the visitor scenes (the starter bag).


## Pikachu Glamor Case (Dec 17, 2026; src/pw_glamor.c, data/scripts/pw_glamor.inc, ItemUseCB_GlamorCase in src/party_menu.c)
- ITEM_PIKACHU_GLAMOR_CASE (1005, a key item; Black and White's Prop Case icon). Use it on a Pikachu (or white
  Pikachu, or one already dressed): Costumes / Caps / Take off, then the outfits owned. The form change runs like
  the Rotom Catalog's (Task_TryItemUseFormChange); a costume's move (ORAS: Meteor Mash, Icicle Crash, Draining
  Kiss, Electric Terrain, Flying Press) replaces the old costume's. The partner Pikachu and Gigantamax can't dress.
- VAR_PW_GLAMOR (PW_VARS_START + 0xE): a bit per outfit owned, GLAMOR_* in include/pw_glamor.h.
- The costume and cap forms (and their white twins) now have Pikachu's 50/50 gender ratio, so a dressed Pikachu
  keeps its gender (gen_1_families.h; pw_white.h by re-running white_pikachu.py).
- Costumes: data/scripts/contest_hall.inc calls PW_Glamor_EventScript_ContestPrize after the prize (Lilycove's and
  Hearthome's halls). A win gives the category's costume (Cool Rock Star, Beauty Belle, Cute Pop Star, Smart Ph. D.,
  Tough Libre); the first also gives the plain Cosplay outfit. Link contests give nothing.
- Caps: a cap collector (Youngster, LOCALID_PW_STORY_CAP_COLLECTOR, story_world.py) in each League's lobby
  (LobbyCap): Indigo Plateau, both FireRed's and Heart & Soul's, Original Cap (Kalos Cap there while in Hyperspace);
  Ever Grande Hoenn; Sinnoh's north Pokemon Center Sinnoh; Unova's League Pokemon Center (both Unovas) Unova;
  Wyndon's League lobby World; Trainer Tower lobby (Alola's festival League) Alola once VAR_PW_ALOLA >=
  ALOLA_CHALLENGE, then the Partner Cap once Kukui's beaten (ALOLA_CHAMPION). The first outfit comes with the case.
- Harness: Web_DebugGlamorContest(category) runs the contest prize as after a win.

## TM salesmen and Rock Climb (Dec 17, 2026; src/pw_tm_shop.c, data/scripts/pw_tm_shop.inc)
- A TM salesman beside a clerk, behind the same counter, in every Poke Mart and every Pokemon Center shop counter
  (104: Kanto both versions, Sevii, Johto incl. Mahogany's shop, Hoenn, Sinnoh, both Unovas, Galar). They're
  TM_SALESMEN in tools/pokemon_world/story_world.py (spots found from the clerk's counter by collision; the
  clerk's own graphics). The department stores' TM floors, Slateport's market and the special shops keep theirs.
- He sells every TM the player has had: gPwExtraSave.tmsSeen (PW_TMS_SEEN_BYTES, taken from reserved), set by
  AddBagItem, or the TM in the bag now; at its usual price. Not sold: the coin prizes (FireRed's Celadon TM13,
  23, 24, 30, 35; Mauville's and Veilstone's Double Team and Psychic) and Black's Battle Subway BP counter (TM64,
  77, 87, 88, 97, 98, 101, 103, 106, 107; Psych Up TM77 and Ally Switch TM103 are only there, as in Black).
- TM128 Rock Climb (never obtainable before): Sinnoh, Route 217's ball (Platinum's spot; it held HM08, Dive
  here); Johto, the Safari Zone Gate's worker gives it once (FLAG_PW_JOHTO_ROCK_CLIMB; Heart & Soul has no
  Baoba). Old HM moves (Flash, Rock Climb, ...) stay TMs: the salesmen sell a used one again.
## 120 people per map (Dec 16, 2026; the save grew a sector)
- OBJECT_EVENT_TEMPLATES_COUNT is 120 (it was the GBA's 64; local ids 127+ are special, so it stays under that).
  Goldenrod (74), Route 41 (66) and Galar's Route 9 (68) were over 64, and loading them wrote the extra object
  templates over the start of SaveBlock1's flags (story flags lost every visit). The loader now also stops at the
  array's end.
- SaveBlock1 grew past its 4 sectors: the rest is SECTOR_ID_SAVEBLOCK1_EXTRA (41; 42 sectors, 0x2A000 bytes),
  written with every full save like the Shadow/Unova sectors. Saves under 0x2A000 are converted when loaded
  (src/save_upgrade.c UpgradeSaveObjectTemplates: the new templates go in after the old 64, everything after
  moves along, both slots rewritten in place); the 32-sector conversion now writes the 64-template layout first.
  Flags already overwritten in a save made before the fix can't be recovered.
- Postwick_52/53_Swsh had bad object tables in the hack (246/288 script-less copies of the player): cut to their
  first 64 (swsh_gen.py does the same on a re-import, for any list over 120).
- Web_DebugSaveCheck(mode) prints sums of the flags and vars (1: save and load back first).

## Cutscene effects (Dec 16, 2026; src/pw_story.c "cutscene effects")
- PW_SceneSparkles (FLDEFF_SPARKLE, recoloured: on an object, scattered round it, or a jet past the player),
  PW_SceneFloatToPlayer (an object rises and drifts into the player's hands), PW_ScenePopOut (an object bursts out
  of the ground in an ash puff, like Route 113's Trainers), PW_SceneScent (a Sweet Scent-style colour over all but
  the player), PW_SceneUninvert (Hyperspace's inverted colours ease back to the real ones).
- Used by: Necrozma's arena (shaking, then flashes: no Ultra Necrozma overworld sprite), the Delta Episode's
  Meteorite (sparkles off the player and a glow), Xerneas (green sparkles, the forest turns green), Volcanion (a
  light-blue jet), the Zygarde Cube at 50 cells (green sparkles and tint) and taking it (it floats over), the
  Shadow story's K9 guard (bursts out of the floor), Giratina at Spear Pillar (on the field, dark flashes,
  then Origin Forme; PEOPLE['SpearPillar'] HISUI_GIRATINA/_O), Pecharunt (its scent, then it clearing).
## Kalos update (Parts 1-2 built: the meeting, Team MZ's room, the Royale to Rank A; Part 3, Hyperspace, next)
- After Johto's Indigo League: Taunie (Urbain if the player is Paxton) in a Goldenrod street, Team MZ's room
  (Paxton/Harmony if player is Paxton, Naveen, Lida, Korrina), honorary membership, a moment for AZ.
- Goldenrod Royale: ~50 one-time trainers (streets, buildings, Underground, Radio Tower basement), Johto+Kalos
  mons, levels 45->60 by rank; BP + rank points, Z->A (25 rank-ups, 2 trainers per rank). Team MZ calls: Lida
  ~rank P, Naveen ~H, Taunie at A when no trainers are left.
- Before Paxton's battle a Hyperspace ring opens: Hyperspace Johto = a copy of all Johto maps in a "hyperspace mode"
  (inverted colors, Ultra Space ripple, Kalos encounters, no people), each Gym a small room with a Kalos leader
  (55-65), Paxton + Korrina follow and react (a memory-copy Korrina leads the Ecruteak/Shalour gym), Indigo
  Plateau = Kalos E4 (~70) + Diantha (75, Kalos Champion Ribbon), Hall of Fame: Calem (Serena if player is Calem)
  in the 80s. Then back to Goldenrod; Hyperspace Ring key item. Portal stays open until then.
- Hyperspace: Zygarde Cube on the ground where you arrive; 100 Zygarde Cells (green twinkles, collected by
  stepping, no text box); Xerneas Ilex Forest, Yveltal Burned Tower top, Volcanion Mt. Mortar, Diancie Union
  Cave, Magearna Radio Tower top, Hoopa Mt. Silver summit.
- After: Paxton's talk, battle on the Department Store roof (3 Z-A starters, 2 Lumiose mons, Mega Floette
  Eternal), gives Floette. Team MZ daily rematches in their room (Florges replaces Floette; a random starter
  gets the Mega).
- Music is in (converted Dec 10, `MUS_STREAM_*`, see streamed_music.py's TRACKS notes); hook them up when the story
  is built: ZA_VS_TEAM_MZ (Lida, Naveen, Korrina, rematches), ZA_VS_TAUNIE_FINAL (Taunie/Urbain at rank A and
  Paxton/Harmony on the roof), ZA_VS_WILD (Hyperspace wild battles), ZA_HYPERSPACE (Hyperspace maps), ZA_LUMIOSE_CITY
  (Team MZ's room), ZA_RANK_UP (jingle, plays once), KALOS_VS_GYM_LEADER, KALOS_VS_ELITE_FOUR, KALOS_VS_CHAMPION
  (Diantha and Calem/Serena), KALOS_VS_XERNEAS_YVELTAL, KALOS_VS_MYTHICAL (Volcanion, Diancie, Magearna, Hoopa),
  KALOS_AZ (the AZ moment). The Royale's ordinary trainers keep Johto's normal trainer music. Battle music: `PW_KalosBattleMusic`
  (src/pw_kalos.c, called from GetBattleBGM) lists the story's trainers, one row per `TRAINER_PW_KALOS_*` that turns on
  once that trainer exists; Xerneas, Yveltal and the mythicals play from `GetPwLegendaryBGM` already (scripted
  legendary battles skip GetBattleBGM).
  The music is handled in the cloud chat (the user sends the rips there); the PC chat pulls the converted pieces.
- More recorded tracks (Dec 16, hooked up: story trainers in PW_StoryBattleMusic and the mid-battle cut-ins in
  PW_StoryBattleMusicUpdate, src/pw_story.c; species in GetPwLegendaryBGM; Vesper keeps the Cipher Admin music: the owner chose that over an XD boss track): PALDEA_VS_GYM_LEADER, PALDEA_VS_GYM_LEADER_TERA (a Leader's
  Terastallized last Pokémon), PALDEA_VS_ELITE_FOUR, PALDEA_VS_GEETA, PALDEA_VS_NEMONA, PALDEA_VS_ARVEN,
  PALDEA_VS_CASSIOPEIA, PALDEA_VS_AI_PROFESSOR (AI Sada/Turo), PALDEA_VS_AREA_ZERO (wild, Area Zero),
  PALDEA_VS_INLET_GROTTO, PALDEA_VS_KIERAN, PALDEA_VS_KIERAN_CHAMPION, PALDEA_VS_LEGENDARY, PALDEA_VS_TERAPAGOS,
  PALDEA_VS_LOYAL_THREE, PALDEA_VS_PECHARUNT, PALDEA_MOCHI_MAYHEM, HISUI_VS_WIELDER, HISUI_VS_VOLO, XD_VS_SHADOW_LUGIA, XD_VS_MIROR_B, KALOS_VS_MEWTWO
  (all MUS_STREAM_*; notes in streamed_music.py's TRACKS).
- Art: tools/pokemon_world/kalos_gfx.py (graphics/kalos_wip/source, credits in its README). Paxton, Harmony,
  Calem and Serena use their player-design pics (TRAINER_PIC_PW_PAXTON etc.).
- **Trainers: tools/pokemon_world/kalos_trainers.py** (78): the 50 Royale trainers (names and classes read from
  kalos_script/part2.py; Z-S 3 Pokémon, R-K 4, J-B 5 with a Mega; Lv. 45->60), the 8 Hyperspace leaders, the
  Kalos E4, Diantha, {CHAMP} (CHAMP Calem / CHAMP_ALT Serena), the roof battle (HERO Paxton / HERO_ALT Harmony),
  and Team MZ's rematches ({HERO}'s has one team per starter that Mega Evolves: HERO[_ALT]_REMATCH_MEGANIUM /
  _EMBOAR / _FERALIGATR; {FRIEND}'s FRIEND / FRIEND_ALT). Ids from KALOS_TRAINERS_START (after
  TRAINER_PW_PLASMA_LIBERTY); TRAINER_PIC_PW_KALOS_*; story trainers' battle music in src/data/pw_kalos_trainers.h.
  Flags: FLAG_KALOS_START 0x3700 (0x200, PwExtraSave.kalosFlags): story 0x00-0x7F, trainers 0x80-0xFF
  (GetTrainerFlagId), Zygarde Cells 0x100-0x163. Daily rematches must clear their trainer flags themselves.
- **Tile layout: approved Dec 10, 2026.** Source of truth: tools/pokemon_world/kalos/plan.py (ROYALE, SPECIAL)
  and cells.json; `python3 tools/pokemon_world/kalos/page.py` re-checks every spot and writes the review page
  with marked maps to build/kalos_plan/ (also published as the "Kalos update: tile plan" artifact).
  maprender.py draws any map with a tile grid; mapdump.py prints one as text.
  - Royale: 50 trainers, 2 per rank Z..B, levels 45->60 (45 + 15*i/24): 16 Goldenrod streets (Z-S), Underground
    entrances + tunnel (R-O), Dept. Store 1F/B1F/6F/roof (N-L), Game Corner (K), Underground switch room +
    warehouse (J-F), Radio Tower 2F-5F (F-B). 15 of them reuse Team Rocket's takeover spots
    (FLAG_HIDE_GOLDENROD_ROCKETS objects); the Royale must require VAR_GOLDENROD_CITY_STATE >= 10 (Radio Tower
    freed) so they never meet. The takeover only shows the Rockets once (Mahogany state 15 trigger).
  - Taunie (33,33) Goldenrod; portal (33,24), arrive in Hyperspace Goldenrod at (33,25), Zygarde Cube (34,25);
    Paxton on the Dept. Store roof (16,9), player at (16,11).
  - Team MZ's room: new stairs at (10,2) in GoldenrodCity_House2_Hns lead up to a new room (11x7 floor):
    Taunie (3,3), Naveen (5,3), Lida (7,3), Korrina (9,4), Urbain (4,5) (Paxton/Harmony if the player is Paxton);
    AZ's moment by the window (9,2).
  - Hyperspace Gyms: each door leads to a copy of the E4's 13x13 room; leader (6,6), player in at (6,12),
    Paxton (5,11) and Korrina (7,11). Violet Viola 55, Azalea Ramos 56, Goldenrod Clemont 57, Ecruteak Korrina
    (memory copy) 58, Olivine Grant 60, Cianwood Olympia 61, Mahogany Wulfric 63, Blackthorn Valerie 65.
  - League: Malva/Siebold/Wikstrom/Drasna in Will's/Koga's/Bruno's/Karen's rooms at (6,6); Diantha (6,8);
    Calem (Serena if the player is Calem) in the Hall of Fame at (5,4).
  - Legendaries: Xerneas Ilex Forest (32,37); Yveltal Burned Tower 1F (12,7); Volcanion Mt. Mortar B1F (34,26);
    Diancie Union Cave B2F (35,24); Magearna Radio Tower 5F (27,7); Hoopa Mt. Silver summit (10,6).
  - 100 Zygarde Cells over 84 Hyperspace Johto maps (cells.json; picked by cells.py: plain reachable ground,
    6+ tiles apart, not by doors/people/signs; night/low-tide/contest copies and the summit skipped).

- **Built (Parts 1-2, Dec 10, 2026).** `tools/pokemon_world/kalos_world.py` (re-run it; it rewrites its own objects,
  prefix `PW_Kalos_`, in the 14 Goldenrod maps) generates: the overworld glue (OBJ_EVENT_GFX_PW_KALOS_*, plus the
  stand-ins FRIEND / HERO / CHAMP that `PW_KalosGfxId` swaps by the player's character), the room
  (LAYOUT/MAP_PW_KALOS_TEAM_MZ_ROOM, made from Copycat's 2F, in gMapGroup_IndoorGoldenrod_Hns), the House2 stairs
  (`PW_Kalos_EventScript_House2Stairs`, drawn ON_LOAD once {FRIEND} is met), the 50 Royale trainers (talk-to,
  TRAINER_TYPE_NONE, so a higher rank can say "not yet"), the street meeting's triggers (x 32-35, y 33), and
  data/scripts/pw_kalos_world.inc. The story is hand-written in data/scripts/pw_kalos.inc; C in src/pw_kalos.c;
  constants in include/constants/pw_kalos.h.
  - Deviation: the stairs warp is at (8,2) in House2 (the back wall ends at x=10), an east-arrow warp like Red's
    house: stand on it and press Right. The room's stairs come in at (13,2).
  - Story flags FLAG_KALOS_START + 0x00-0x09 (MET_FRIEND, ROOM_INTRO, JOINED, AZ_HEARD, CALL_LIDA, CALL_NAVEEN,
    RANK_A, RANK_A_ROOM, ROOF_DONE, STREET_SCENE), RANK_SHOWN + rank at 0x20. Computed flags
    FLAG_KALOS_VIS_START 0x3900 (`PW_KalosVisFlag`): Royale shown once joined, the street {FRIEND} only during the
    scene, the meeting trigger (Champion, Goldenrod state >= 10, not met), Korrina/Lucario after the introductions,
    {HERO}/Floette gone between the Rank A scene and the roof battle.
  - Rank = consecutive beaten pairs (trainer flags); `PW_KalosRoyaleAfterWin` picks the rank-up and the calls
    (Lida at P, Naveen at H, {FRIEND} at A); its results are copied to VAR_0x8008/9 because ShakeCamera uses 0x8004-7.
  - A save made before a map gained objects keeps that map's old object list until the player leaves it (the
    engine stores templates in the save); test saves are made by warping in (Web_DebugJohtoPostgame,
    Web_DebugKalosRankA: everything up to {FRIEND}'s Rank A call, in House2 below the stairs).
  - Harness: Web_DebugObjects (live objects and movement state), Web_DebugScript (the global script's position).

## Shadow Pokémon story (src/pw_shadow.c, data/scripts/pw_shadow*.inc; Kanto intro + Mission 1 built)
The full Kanto script (intro, Mable's board, missions 1-10, Oak's stand-ins while he's kidnapped) is the owner-approved
doc "Shadow Pokémon Story — Kanto Script". Built so far:
- Intro: Emma and Mable at the table in One Island's Pokémon Center once Celio's scene has played
  (VAR_MAP_SCENE_ONE_ISLAND_POKEMON_CENTER_1F >= 1). Then Mable's board: dynmultistack with
  DYN_MULTICHOICE_CB_SHADOW_BOARD (a details panel), regions collapsible, missions' state from PW_ShadowMissionState.
- Mission 1, Three Island (needs the bikers gone): Emma follows (createfollowernpc), the ambush on the clearing
  (coord triggers, FLAG_SHADOW_TRIG_K1_AMBUSH), two grunt battles, the ending. Wes's (Michael's, if the player is Wes)
  in-battle lines and the Snag Arm come from hooks in battle_main.c (first turn), BS_EndTurnEvents and the snag
  script (BattleScript_PwShadowTalkRet).
- Flags FLAG_SHADOW_* (0x3A00, extra save) and computed visibility flags FLAG_SHADOW_VIS_* (0x3C00);
  VAR_PW_SHADOW_MISSION (active mission + 1), VAR_PW_SHADOW_STEP. Mission id = region * 16 + (n - 1).
- Generators: shadow_script/build.py (text), shadow_trainers.py (grunts, pics), shadow_world.py (overworld glue,
  people, triggers), shadow_gfx.py (sprites). Their trainer class prints "CIPHER GRUNT" (12 letters max).
- Missions 2-10 aren't built (they show "No leads yet"). Partner battles need back sprites: the owner's (Lorelei, Blue, Erika, Blaine,
  Janine, Koga, Lt. Surge) are converted to graphics/trainers/back_pics/pw_shadow_<name>.png, not wired yet. Never write a multi battle for a partner without one.

## Pokédex pages (Q8; src/pw_pokedex.c)
- One Pokédex: National plus a page per region (`DEX_MODE_KANTO`…`DEX_MODE_GALAR`, include/constants/pokedex.h; `DEX_MODE_HOENN` is now Hoenn's page). Lists: src/data/pw_regional_dex.h, generated by tools/pokemon_world/regional_dex.py from tools/pokemon_world/data/regional_dex.csv (FireRed 151, HGSS 256, Emerald 202, Platinum 210, Black 156 from No. 000, Sword/Shield 400 incl. the DLC).
- A page is there for the start region, after a visitor's starter (FLAG_PW_VISITOR_STARTER_x), or after that region's league is cleared (`PW_IsDexModeUnlocked`).
- SELECT → search menu → Mode lists the unlocked pages (built when the menu opens). The list, the numbers on the page and the SEEN/OWN counts follow the page; the Pokédex reopens on the last page used.
- Not done: professors' ratings and diplomas still count the National Dex.

## World Travel (between the regions; src/world_travel.c, src/world_travel_scenes.c)

- **Ships go through One Island.** Each harbour's sailor first asks "sail to One Island?" and plays its own
  departure (Olivine/Vermilion: the S.S. Aqua; Lilycove: the ferry; Canalave: Eldritch's boat sails up the canal;
  Hulbury: a new sailor on the pier, the moored ship sails off), then `WorldTravel_SailToOneIsland`.
  One Island's sailor offers SEVII ISLANDS / OVERSEAS; overseas runs the Seagallop scene with
  `SEAGALLOP_WORLD` (VAR_0x8007 = the stop). Castelia (the Royal Unova) is not placed yet (`IsStopAvailable`).
- **The Undersea Line**: Goldenrod and Saffron's Magnet Train attendants show the line's menu (the Magnet Train's
  other station still needs the Pass), Anville (Z418) and Wyndon's station (Postwick_69_Swsh) have new attendants.
  Goldenrod/Saffron keep the Magnet Train departure, then the tunnel scene; arriving there uses VAR_TRAIN's exit.
- **Skyla's planes**: Mistralton's runway and the department store rooftops (Celadon FRLG + HnS, Goldenrod, Lilycove,
  Veilstone; Galar has none) have a pilot (UNOVA_OBJ71) and the plane model (OBJ_EVENT_GFX_PW_SKYLA_PLANE).
  Talk, fade, the flight scene, then the rooftop.
- **Kanto's Seagallop (FireRed's Vermilion)**: a player who started in Kanto gets it as in FireRed (Bill's Sevii
  trip). Anyone else skips the S.S. Anne (Vermilion's scene var goes straight to 3 on entering) and the Seagallop
  sails to One Island with no pass; the Sevii sailors always offer Vermilion back (`WorldTravel_SkipsSSAnne`).
- Menus list the mode's stops outside the region you're in (dynmultichoice from `WorldTravel_PushDestinations`).
- **Unlocks are not designed yet**: `WorldTravel_IsOpen` only checks FLAG_WORLD_TRAVEL_DEBUG (Debug > Utilities >
  "World Travel all open on/off"). The story's flags go there.
- Art: `tools/pokemon_world/world_travel_art.py` (drawn in code) -> graphics/world_travel/.

## Poké Balls and Silph Co. in the later Kanto (Dec 17, 2026)
- **Ball prices** (`src/data/items.h`): the Apricorn balls and the Sport Ball cost ₽300, Dream/Beast/Cherish ₽1000, Strange ₽200. Before this they were ₽0, so shops gave them away for free (Galar's Wild Area shop included).
- **Two Island ball merchant** (`src/pw_alola.c`): sells every ball except the Master, Safari and Park Balls, plus the Strange Ball once it's made.
- **Safari gift** (`src/pw_balls.c`, `data/scripts/pw_balls.inc`): after a Safari Zone visit (Kanto, Johto, Hoenn's Route 121, Sinnoh's Great Marsh), the gate clerk gives 2 Safari Balls per catch, up to 30 (`PW_SafariZoneDone`; saved in `pw_extra_save.h` `safariReward`).
- **Sport Balls**: winning the Bug-Catching Contest gives 5 Sport Balls at the National Park gate (`PW_BugContestWon`, `sportReward`).
- **Strange Ball**: the Ball Blueprint (`ITEM_STRANGE_BALL_BLUEPRINT`) is an item ball in Ruins of Alph B1F (26,29; `FLAG_PW_STRANGE_BLUEPRINT`). Giving it to Silph's President sets `FLAG_PW_STRANGE_BALLS_MADE`. This works with FireRed's President (a wrap on `SilphCo_11F_Frlg`, after the Master Ball and Shadow mission K8) or Heart & Soul's. From then on, every mart that sells Poké Balls also sells Strange Balls (`PW_MartWithPokeToy` in `src/shop.c`).
- **Cherish Ball bonus** (`src/shop.c`): buying 50 or more balls at once in a normal shop gives 1 Cherish Ball per 50, alongside the Premier Ball.
- **Catch rates** (`ComputeBallData`): the Sport Ball is 1.5x on Bug types only. The Strange Ball rolls each throw: 1x/1.5x/2x (27/26/27%), or 0.5x or 4x (10% each). The Cherish Ball catches like an Ultra Ball (2x). The Origin Ball is 5x on legendaries and Mythicals, 1x otherwise; it still uses the Safari Ball's sprite. Where the Origin Ball and the Park Ball go is the user's call.
- **Silph Co. in the later Kanto** (`tools/pokemon_world/silph_world.py`; run it after `import_hns.py`):
  - Heart & Soul's lobby officer blocks the stairs until Archer is beaten in the Radio Tower (`FLAG_HIDE_GOLDENROD_ROCKETS`). After that he moves beside the elevator (`FLAG_STORY_VIS_SILPH_GUARD(_ASIDE)`) and still has the Up-Grade.
  - The lobby's elevator door (metatile 0x2E2) is a working door again. Heart & Soul layouts split their metatiles FireRed's way (640 primary), so its attributes are entry 0x62 of `silph_co_hns`.
  - The new elevator `SilphCo_Elevator_Hns` goes to 1F and 11F (`data/scripts/pw_silph.inc`). `SilphCo_11F_Hns` is FireRed's 11F with the stairs and the warp panel removed, and has a President and a secretary.
  - The freed lobby stairs still lead nowhere (they have no warp).
- **Galar shops**: `swsh_scripts.py` leaves out items mapped to `ITEM_NONE`. Before this, those ended the Crown Tundra lists early, before the Protector and the items after it.
- Test helper: `Web_DebugBallRewards(safari, sport)`.
- **Debug menu, Flags & Vars**: "Toggle No Clip" (`FLAG_PW_DEBUG_NO_CLIP` = `OW_FLAG_NO_COLLISION`, the player only) and "Toggle No Encounters" (`FLAG_PW_DEBUG_NO_ENCOUNTERS` = `WE_FLAG_NO_ENCOUNTER`).
- **Pal Park** (`tools/pokemon_world/palpark_world.py`, `src/pw_palpark.c`, `data/scripts/pw_palpark.inc`):
  - Route 221's front building door (82,15) leads to `PalPark_Gate` (the Great Marsh gate's layout). Once a day (`FLAG_DAILY_PW_PAL_PARK`) the clerk asks which region's Pokémon you want: Kanto to Paldea.
  - It's a Safari Game: 30 Park Balls, 300 steps (the Safari Zones have 500). Park Balls catch at the Safari Ball's 1.5x there. No Safari Balls reward from the Pal Park.
  - The day's 12 species (9 for grass, 3 water ones for surfing and fishing) are picked at random from that region's National Dex range, plus its regional forms (Alola, Galar, Hisui, Paldea). No legendaries, Mythicals, Ultra Beasts or Paradox Pokémon. They're saved in `gPwExtraSave.palParkSpecies`.
  - Shiny odds are 16 tries (about 1 in 256) in the park.
  - `PalPark` (64x52) is Diamond and Pearl's map copied a tile at a time (`READ`, `RIDGES`, fixes in `plan()`), with no lobby building: you come in at the bottom stairs and leave off the bottom edge. Its cliff, shore, sand and dirt tiles are learned from Sinnoh's routes and lakes (`train()`).
  - Both maps are in `gMapGroup_IndoorPastoria`: Sinnoh's big groups are full to map 126, and map number 127 is `MAP_NUM(MAP_DYNAMIC)`, which a warp treats as a dynamic warp. The generator refuses 127.
  - `SafariZone_EventScript_Exit` and `..._OutOfBallsMidBattle` send the Pal Park back to its gate (`PW_PalParkCheck`).
  - Known (not new): the Safari battle box (balls left) prints blank, in the Great Marsh too.
- **Apricorn trees** (`tools/pokemon_world/apricorn_world.py`): 31 trees at HeartGold's places (23 Johto, 8 later Kanto), beside the berry trees, one pick a day each. It writes `include/constants/apricorn_trees_pw.h` and `src/data/apricorn_trees_pw.h`; picked trees are saved in `gPwExtraSave.apricornPicked` (not SaveBlock3, whose layout must not move). Run it after `import_hns.py` / `story_world.py`.
- **Kurt** takes every Apricorn of one colour and has HeartGold's Balls the next day (`PW_Balls_EventScript_KurtApricorn`): Red Level, Blue Lure, Yellow Moon, Green Friend, Pink Love, White Fast, Black Heavy. With none (or on No) he goes on to the Origin Ball offer (₽100,000 + Dusk Stone), then Heart & Soul's berry recipes.
- **Shops**: every mart with Poké Balls and Potions has EXP. Candies and the Lures (`PW_MartWithPokeToy`). Two Island's second merchant sells the evolution items of the Pokémon in the party (`PW_EvoMerchantList`). Hoenn's Berry Master sells all 8 Mulches, Cianwood's pharmacist the three Remedies (after the Secret Potion), the restaurants the Hisui and Kitakami food. The TM salesmen always have the TMs nothing else gives (`sAlwaysTms` in `src/pw_tm_shop.c`: TM51/58/67/78/82/83, TM118–127).
- **`tools/pokemon_world/extras_world.py`** (`src/pw_extras.c`, `data/scripts/pw_extras.inc`; run after `pw_megas.py` and `story_world.py`):
  - The coin press in the five Game Corners: Game Coins into Gimmighoul Coins, one for one.
  - Six hidden Booster Energies in later Unova's Giant Chasm (crater forest). They aren't there until the past Paradox Pokémon are (`FLAG_PW_PALDEA_PARADOX`, `PW_HiddenItemAway`).
  - A BP clerk in the Battle Frontier's Exchange Service Corner: Emboarite (64 BP), Booster Energy (32 BP, from the same flag). The Battle Subway's BP counters have both too (`OpenShop` in `src/bw_script.c`).
- **See-through sprites over Unova's 3D maps** (fog; `src/platform/gba_fast_draw.c` `BlendObjPixel`, `ConvertFrame` in `web.c`): with only the 3D map behind them they go to the page as real transparency. Before this they were solid, so fog hid later Unova's Giant Chasm.
- Script menus with values use `dynmultipush` + **`dynmultistack`**; `dynmultichoice` without a list shows nothing.
- HM09 is Whirlpool: Lance gives it in the Mahogany hideout (`RocketHideout_B2F_Hns`).
- **Still unobtainable**: Galarica Twig, Strange Souvenir, the SV held items (Ability Shield, Clear Amulet, Punching Glove, Covert Cloak, Loaded Dice, Mirror Herb), the Aux items and the Pokéshi Doll. Leader's Crest comes only as a wild held item.

## Known gaps / not yet played (Johto stages 1–7)
- ~~Wild battles turning into doubles~~ (fixed): a web-only compiler problem. Expansion's `if_comptime` (`include/metaprogram.h`) relies on a GCC trick that clang (Emscripten) folds the other way, so in the browser every `RandomPercentage()` was a coin flip (the 0% double-battle chance gave doubles half the time; battle effect chances too). It now has a clang version. The GBA build (GCC) was never affected.
- ~~The GS Ball can't be thrown~~ (fixed): it's a Poké Ball again, as in Heart & Soul (`BALL_GS`, a sure catch, Heart & Soul's ball sprite), in the Poké Balls pocket and still Kurt's Celebi item (can't be sold or tossed). A follower caught in it comes out of an ordinary Poké Ball (no overworld GS Ball sprite).
- ~~Tutor menus~~ (fixed): the Trainer Hill courtyard's third Frontier tutor (Frenzy Plant / Blast Burn / Hydro Cannon) has its own list and descriptions (`SCROLL_MULTI_BF_MOVE_TUTOR_3`), and the Ilex Forest tutor teaches Headbutt (it was set to no move).
- ~~Music stand-ins~~ (fixed): Platinum's Fight Area theme and Ruby/Sapphire's heavy-rain theme now come over with their own Heart & Soul instruments (`hns_music.py` OTHER_SETS, `sound/voicegroups/hns_other.inc`). The heavy-rain theme is an assembly song (`sound/songs/*.s`, new `SONG_OBJS` in Makefile/web.mk).
- ~~Garbled names in battle~~ (fixed): web-only. `src/text.c` shifted 32-bit values by 32 (undefined in C; the GBA gives 0, WebAssembly doesn't), which drew letters twice (ghost letters, doubled gender sign) and erased 8-pixel-wide ones ("Lv"). A sanitizer build (`-fsanitize=shift-exponent`) found no other bad shifts through a new game, save/load, a Johto start and a long battle.
- Town Map / Fly map per region (done, `src/region_map.c`): Hoenn's map is back; Sinnoh has the Sinnoh port's map, Johto Heart & Soul's Johto-only map, Kanto (both eras) and the Sevii Islands FireRed's maps. What's left / not checked:
  - Fly only goes to the places on the map shown (`sFlyLocations`), never to another region, and from the Sevii maps only to the islands on that map (One–Three, Four–Five, Six–Seven).
  - Sinnoh's towns set no visited flags in their scripts, so entering a Sinnoh fly place sets `FLAG_SINNOH_VISITED_*` (`SetSinnohVisitedFlag`, called from `src/overworld.c`). Saves from before this only get them on the next visit. Sinnoh's Pokémon League lands at the south Pokémon Center (so Fly can't skip Victory Road).
  - Kanto counts FireRed's `FLAG_WORLD_MAP_*` or Heart & Soul's `FLAG_VISITED_*`, and lands at FireRed's heal locations (the time skip moves them to the later Kanto). Route 28 (later Kanto only) sits west of Route 22 on FireRed's map; `MAPSEC_KANTO_ABANDONED_SHIP` (only Heart & Soul's unused test maps) has no place.
  - Heart & Soul's map sections have the coordinates of its combined Johto+Kanto map in `region_map_sections.json`; the region map reads their places from the layout of the map shown instead (`GetRegionMapSectionRect`). The S.S. Aqua shows at Olivine, Johto's Safari Zone at its gate. Fixing the json in `import_hns.py` would be cleaner.
  - Heart & Soul's Trainer Hill courtyard uses Hoenn's `MAPSEC_TRAINER_HILL`, so its Town Map shows Hoenn. The Sinnoh map also shows Hoenn's Battle Frontier section (named only, no Fly).
  - The PokéNav's city zoom maps are Hoenn's only. The player icon follows the chosen character (Brendan, May, Lucas, Dawn, Ethan, Kris).
  - Checked in the headless driver (new Hoenn game, debug warps + Toggle Fly Flags): the Fly map of Hoenn, Sinnoh, Kanto and Johto with the cursor and icon on the player's town, and a Fly from New Bark to Cherrygrove. Not checked: the Town Map item / wall maps, the Pokédex area screen outside Hoenn, the Sevii maps, Fly in the later Kanto.
- Sevii passes (done): after the time skip, a player who never started FireRed's Sevii story gets the Tri-Pass and Bill's Meteorite from Bill in Goldenrod (`EventScript_PwBillSeviiOffer`, data/scripts/kanto_time_skip.inc); FireRed's Sevii story then goes on from One Island as usual. Not played.
- The GBA ROM hasn't been built since the Johto import: WSL has no ARM toolchain yet (`sudo apt install gcc-arm-none-eabi binutils-arm-none-eabi libnewlib-arm-none-eabi`).
- Not played through: the Johto story beyond New Bark, Kurt's balls, the Hall of Fame time skip, later-Kanto gym rematches, the Seagallop, Ethan/Kris on bikes/surfing/fishing and in battle, the credits roll (it's longer now; Emerald's credits music may end before it does).
- Heart & Soul's female player is **Kris** (Crystal), not Lyra: it has no Lyra sprites. Lyra would need new overworld and battle sprites.

## Status (Nov 22, 2026)
Boot: Emerald's copyright screen and Game Freak logo (scene 1 of Emerald's opening, cut off once the logo fades), then straight to the Pokémon World title (`src/intro.c`). The RHH intro and Platinum's opening (`src/sinnoh_opening.c`) no longer play.

Working in the browser: boot, intro, title, main menu, the PW character select, Birch's speech with its text box, and the naming screen.

- **Fixed:** after character select, BG0's tilemap buffer was freed but BG0 still pointed at it, so the text box got drawn as tilemap. The fix is `UnsetBgTilemapBuffer(0)` after `FreeAllWindowBuffers` in `src/main_menu.c`. It's a real bug on hardware too.
- **Current bug:** the browser tab crashes (renderer SEGV) the moment OK is confirmed on the player naming screen (Hoenn path), while `Task_NamingScreen` is in its pressed-OK/fade-out states. No wasm exception is reported; the crash happens in V8 itself. Next step: run `drive.js` with `Web_SetTrace(1)` just before pressing OK to find the last callback, then narrow down.

## Next
1. Fix the naming-screen crash. Then reach the truck and Littleroot, test walking, and test saving and loading.
2. Test the Sinnoh start (Rowan's intro) the same way.
3. Sound: done (see above). Still to check by ear on an iPhone: levels, Game Boy channel accuracy, latency.
4. A PC (desktop) build of the same portable code.
5. Game work:
   - ~~the Johto port from Heart & Soul~~ (done, Johto stages 1–7; see the known gaps below)
   - ~~the Kanto time change~~ (done: at Johto's first Hall of Fame)
   - ~~region-based battle music~~ (done, Johto stage 4)
   - ~~the rest of the Sinnoh flag split~~ (done: see "Sinnoh's own flags")
   - ~~a Town Map per region~~ (done: each region's Town Map / Fly map; Fly stays within the region, see the known gaps)
   - Sinnoh's visited flags in its own map scripts, as part of the Sinnoh flag split (for now entering a place sets them)
   - the Badge Case
   - travel between regions (the Sevii Islands as the hub)

## Region IDs (from the Kanto groundwork)
- **Flags:** region flags are 0x1000–0x1EFF (Kanto from 0x1000, Johto from 0x1400). Region trainer flags start at 0x1900 (`REGION_TRAINER_FLAGS_START`).
- **Vars:** region vars are 0x4800–0x49EF.
- **Trainers:** Kanto trainer IDs are 1530–2152. `GetTrainerFlagId()` maps trainers to flags.
- **Save data:** SaveBlock3 holds `regionFlags[480]` and `regionVars[496]`.
- **Generator:** the ID headers are generated by `tools/pokemon_world/gen_kanto_ids.py`.
- `debug.c` has a WarpKanto menu for testing.
