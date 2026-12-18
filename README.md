# Pokémon: Re:Lost Silver — R36S / ArkOS (aarch64) port, v10

A from-scratch GameMaker Studio 2.3 bytecode runner for `data.win` (SDL2 + libbz2 only).

## Install
1. `./build-arm64-docker.sh` (or `make` on the device with `libsdl2-dev libbz2-dev`).
2. Copy `ports/*` to `/roms/ports/` (or `/roms2/ports/`).
3. Put **data.win** and **songUnownRadio.ogg** into `ports/lostsilver/gamedata/`.

## Controls (raw joystick buttons; edit `lostsilver.cfg`)
D-pad 8/9/10/11 · raw 1 = confirm · raw 0 = cancel · Start 13 · Select 12
**Y (raw 3) = Save/Load menu** · **Start+Select held ~1/3 s = quit · button 2 (X) = reset (asks YES/NO; default NO; raw 1 = confirm, raw 0 or X again = cancel)**

## Config (`lostsilver.cfg`)
`render=cpu|opengl|vulkan` · `border=1|0` · `border_file=` · `game_scale=2|3` (0 = auto-fill when border=0) · `fps_log=1` (writes perf lines to log.txt)

## Changes in v10
- **rmIlexForest (and any room with >2048 instances):** only the first 2048 instances got their Create event / creation code, so the forest's
  warps had no destination (sent you to rmStart, where you were then locked) and its scripts had no text. All instances are now set up.
- **Speed:** per-frame work no longer loops every instance over every key code or does parent-chain lookups; event/"is-a" tables are precomputed,
  off-screen wall debug draws are skipped, and room loading is linear. Forest steady-state went from ~0.6 to ~0.33 ms/frame on a PC.
- The trainer-card label `plAYER` (a lowercase typo in the game's own text) now reads `PLAYER`.

## Changes in v9
Fixed the cave exit lock (rmSilverCave3): solid warps are entered by bumping into them. Running into a solid instance now stops it (speed 0) as in
GameMaker, and collision events see both instances' pre-bump positions. Save files from v7+ remain compatible.

## Changes in v8
Crash reporter: if the game crashes, `log.txt` gets a `[CRASH]` line with the room, frame, engine phase, game script + bytecode position and last function
called, plus a native backtrace. Please send that line if the game ever exits unexpectedly.

## Changes in v7
- **Save/Load (Y button, raw 3):** opens a menu with SAVE / LOAD / CANCEL, 3 slots (date/time + thumbnail), and a YES/NO confirmation.
  This is separate from the game's own SAVE option (which still says it cannot save). Files are `saves/slotN.sav` next to the binary.
  Each file is a full snapshot of the running game (rooms, instances, party, variables, music), so loading puts you exactly where you saved.
  Save files are tied to the game data/engine version; an incompatible file is reported as "LOAD FAILED".
- **Fixed "stuck" player:** built-in movement into a *solid* instance (ledges, NPCs) is now undone like GameMaker does, instead of leaving the
  player overlapping it off the 16px grid. `log.txt` also gets a `[stuck?]` line if the player stays locked >10 s with nothing to release it.
- **Rumble** when one of your Pokemon loses HP in a battle (`rumble=1`, `rumble_strength=0..100` in the cfg).

## Changes in v6
Fixed: local variables accessed through the "instance on the stack" form (instance -7) read as empty / dropped writes. This emptied the
party in `partyResort` (cave egg-hatch event) and could affect any script using local arrays.

## Changes in v5
Removed the Tin Tower roof music fallback (game's own behaviour restored). `log.txt` now records every room change (`[room]`),
party change (`[party]`) and a party summary on each room start (`[party-now]`) to help diagnose the hidden-route party loss.

## Changes in v4
Reset now stops all audio and asks for YES/NO confirmation (game is paused while the prompt is open).

## Changes in v3
Fixed: local-variable slots collided in large scripts (this broke Pokémon names/HP/stats/moves, party icons, Celebi's name and the
endless textbox); alpha blending sped up.

## Changes in v2
Fixed: write-access array pushes (party/pack/dex data was silently dropped), `argument0` via builtin refs (broke room-keyed logic,
textboxes, save message), `keyboard_key` never clearing (wall-bump spam), UTF-8 text (POKéGEAR), A/B swap, Tin Tower music fallback,
3× faster sprite blitter. Added border image + render option + perf logging.
