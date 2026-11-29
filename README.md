# Pokémon: Re:Lost Silver — R36S / ArkOS (aarch64) port, v6

A from-scratch GameMaker Studio 2.3 bytecode runner for `data.win` (SDL2 + libbz2 only).

## Install
1. `./build-arm64-docker.sh` (or `make` on the device with `libsdl2-dev libbz2-dev`).
2. Copy `ports/*` to `/roms/ports/` (or `/roms2/ports/`).
3. Put **data.win** and **songUnownRadio.ogg** into `ports/lostsilver/gamedata/`.

## Controls (raw joystick buttons; edit `lostsilver.cfg`)
D-pad 8/9/10/11 · raw 1 = confirm · raw 0 = cancel · Start 13 · Select 12
**Start+Select held ~1/3 s = quit · button 2 (X) = reset (asks YES/NO; default NO; raw 1 = confirm, raw 0 or X again = cancel)**

## Config (`lostsilver.cfg`)
`render=cpu|opengl|vulkan` · `border=1|0` · `border_file=` · `game_scale=2|3` (0 = auto-fill when border=0) · `fps_log=1` (writes perf lines to log.txt)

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
