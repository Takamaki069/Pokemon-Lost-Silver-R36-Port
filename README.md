<img src="Lost Silver R36 Horror Banner.png" width="1672" height="941">

# Pokémon: Re:Lost Silver — R36S / ArkOS (aarch64) port

A from-scratch GameMaker Studio 2.3 bytecode runner for `data.win` (no extraction step, no SDL_mixer; SDL2 + libbz2 only).

## Install
1. `./build-arm64-docker.sh` (or `make` on the device with `libsdl2-dev libbz2-dev`).
2. Copy `ports/*` to `/roms/ports/` (or `/roms2/ports/`).
3. Copy **data.win** and **songUnownRadio.ogg** from `ReLostSilver_1_3_3.zip` into `ports/lostsilver/gamedata/`.

## Controls (raw joystick buttons, edit `lostsilver.cfg` to change)
D-pad = buttons 8/9/10/11 · A = 0 (Z) · B = 1 (X) · Start = 13 (Enter) · Select = 12 (Backspace)
**Start + Select (held ~1/3 s): quit** · **X (button 2): reset the game**
Desktop testing: arrows, Z, X, Enter, Backspace, R = reset, F10 = quit.

## Headless testing
`make test` builds `lostsilver_test <gamedir> <frames> [-k vk:from-to] [-s frame:out.ppm] [-g frame:room] [-t]`.
