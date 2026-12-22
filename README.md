<img src="Git Banner Art.png" width="1024" height="384">

# Pokémon: ReLost Silver — R36 Port

A from-scratch GameMaker Studio 2.3 bytecode runner for **Pokémon: ReLost Silver v1.3.3**, built for ARM64 Linux handhelds.

The port runs the original `data.win` directly using a custom bytecode interpreter with SDL2 rendering and audio support. It does not require the original GameMaker runtime.

## Features

- Custom GameMaker Studio 2.3 bytecode interpreter.
- Native ARM64 Linux implementation.
- SDL2-based rendering and audio.
- CPU, OpenGL and Vulkan (Vulkan not currently implemented) rendering options.
- Configurable game scaling and border support.
- Custom save/load system with three save slots.
- Controller-based controls and reset functionality.
- Rumble support.
- Crash & Performance logs for reporting and diagnostic logging.

## Compatibility

| Hardware | Operating System | Status |
|---|---|---|
| R36S | (d)Ark4Clone / dArkOSen | ✅ Tested |
| R36H Pro Max | (d)Ark4Clone / dArkOSen | ✅ Tested |
| Other RK3326-based handhelds | Compatible ArkOS / dArkOS variants | Untested |

Compatibility with other RK3326-based handhelds may vary depending on their hardware and operating system.

## Installation

### Required Original Game

This port requires the original **Pokémon: ReLost Silver v1.3.3**, created by **Reidd Maxwell**.

You must download the original game and extract the required files before using this port.

- **Game download:** [Pokémon: ReLost Silver v1.3.3](https://www.mediafire.com/file/6eaygo0wqet0af5/ReLostSilver_1.3.3.zip/file)
- **Original creator:** [Reidd Maxwell – YouTube](https://www.youtube.com/@ReiddMaxwell)

The original game files are not included with this port and must be supplied separately.

### 1. Build the port

Build the ARM64 version using the supplied Docker build script:

```bash
./build-arm64-docker.sh
```

Alternatively, build directly on a compatible device with the required development packages installed:

```bash
make
```

Required development dependencies:

- `libsdl2-dev`
- `libbz2-dev`

### 2. Install the port

Copy the contents of the supplied `ports` directory into your device's Ports directory:

```text
/roms/ports/
```

Alternatively:

```text
/roms2/ports/
```

### 3. Add the game files

Place the original game files inside:

```text
ports/
└── lostsilver/
    └── gamedata/
        ├── data.win
        └── songUnownRadio.ogg
```

The port requires both `data.win` and `songUnownRadio.ogg` to be present in the `gamedata` directory.

**Note:** Original game assets are not included with the port. You must supply your own game files.

## Controls

The following controls use raw joystick button numbers.

| Input | Function |
|---|---|
| D-pad | Movement |
| A | Confirm |
| B | Cancel |
| Y | Open custom Save/Load menu |
| X | Reset game |
| Start | Start |
| Select | Select |
| Start & Select (Hold) | Exit |


### Additional Controls

- **Save/Load:** Press Y to open the custom Save/Load menu.
- **Reset:** Press X to open a YES/NO confirmation prompt. The default selection is NO. Confirm with raw button 1; cancel with raw button 0 or X again.
- **Quit:** Hold Start + Select for approximately one-third of a second.

## Configuration

The `lostsilver.cfg` file contains the port's configurable options.

| Option | Values | Description |
|---|---|---|
| `render` | `cpu`, `opengl`, `vulkan` | Selects the rendering backend. |
| `border` | `1`, `0` | Enables or disables the border. |
| `border_file` | File path | Specifies the border image. |
| `game_scale` | `2`, `3` | Sets the game scaling factor. |
| `game_scale` | `0` | Automatically fills the available screen area when `border=0`. |
| `fps_log` | `0` | Enables performance logging in `log.txt`. |
| `rumble` | `1` | Enables controller rumble. |
| `rumble_strength` | `0–100` | Adjusts rumble intensity. |
| `rumble_drop` | `1` | Toggle rumble when falling into an area |
| `rumble_hop` | `1` | Toggle rumble when hopping over a fence |

## Save System

The port includes a custom Save/Load system, separate from the original game's own save functionality.

Press **Y (raw button 3)** to open the menu.

The menu provides three options:

- **SAVE** — Save your current game.
- **LOAD** — Load an existing save.
- **CANCEL** — Close the menu.

There are three save slots, each displaying its date/time and a thumbnail.

Save files are stored in:

```text
saves/
├── slot1.sav
├── slot2.sav
└── slot3.sav
```

Each save contains a snapshot of the running game, including rooms, instances, party, variables and music. Loading restores the game to the saved state.

Save files are tied to the game data and engine version. Incompatible saves will be rejected with a `LOAD FAILED` message.

## Logging and Troubleshooting

The port generates a `log.txt` file containing diagnostic information.

Depending on the enabled options and encountered events, the log can include:

- Performance information when `fps_log=1` is enabled.
- Room changes.
- Pokémon party changes and party summaries.
- Player movement and potential stuck-state warnings.
- Crash reports.

### Crash Reporting

If the game crashes unexpectedly, the log will contain a `[CRASH]` entry.

This includes diagnostic information such as:

- Current room and frame.
- Engine phase.
- Game script and bytecode position.
- Last function called.
- Native backtrace.

If you encounter a crash, please include the `[CRASH]` entry from `log.txt` when reporting the issue.

## Changelog

### v11
- Rumble: strong buzz on the landing sound when you drop into an area (`rumble_drop`), light pulse when you hop a ledge (`rumble_hop`).

### v10
- Fixed an instance limit bug affecting `rmIlexForest` and rooms with over 2048 instances. Previously, excess instances missed their creation code, breaking warp destinations and script text. All instances are now properly initialized.
- The trainer-card label `plAYER` (a lowercase typo in the game's own text) now reads `PLAYER`.
- Performance: per-frame work no longer loops every instance over every key code or does parent-chain lookups; event/"is-a" tables are precomputed,
off-screen wall debug draws are skipped, and room loading is linear.

### v9
- Fixed the cave exit lock in `rmSilverCave3`.
- Solid warps can now be entered by bumping into them.
- Running into a solid instance now stops the player (speed 0), matching GameMaker behaviour.
- Collision events now see both instances' pre-bump positions.
- Save files from v7 and later remain compatible.

### v8
- Added crash reporting.
- Unexpected crashes now generate a `[CRASH]` entry in `log.txt`.
- Reports include room, frame, engine phase, script and bytecode position, last function called and native backtrace.

### v7
- Added a custom Save/Load menu, accessible with Y (raw button 3).
- Added three save slots with date/time information and thumbnails.
- Save files store a full snapshot of the running game.
- Fixed player movement into solid instances, preventing the player from becoming stuck or leaving the 16-pixel grid.
- Added `[stuck?]` diagnostic logging when the player remains locked for more than 10 seconds.
- Added rumble support when a Pokémon loses HP during battle.
- Added `rumble` and `rumble_strength` configuration options.

### v6
- Fixed local variables accessed through the instance-on-the-stack form (instance -7).
- Resolved an issue that caused the party to become empty during the `partyResort` cave egg-hatch event.
- Prevented local array reads and writes from being incorrectly dropped.

### v5
- Removed the Tin Tower roof music fallback, restoring the game's original behaviour.
- Added room-change logging (`[room]`).
- Added party-change logging (`[party]`).
- Added party summaries when entering a room (`[party-now]`).

### v4
- Improved the reset functionality.
- Reset now stops all audio.
- Added a YES/NO confirmation prompt.
- The game pauses while the confirmation prompt is open.

### v3
- Fixed local-variable slot collisions in large scripts.
- Resolved issues affecting Pokémon names, HP, stats, moves, party icons, Celebi's name and the endless textbox.
- Improved alpha-blending performance.

### v2
- Fixed write-access array pushes affecting party, pack and Pokédex data.
- Fixed `argument0` access through built-in references.
- Fixed `keyboard_key` not clearing correctly.
- Improved UTF-8 text handling, including POKéGEAR.
- Fixed A/B button swapping.
- Restored Tin Tower music behaviour.
- Improved sprite blitting performance.
- Added border image support.
- Added rendering backend selection.
- Added performance logging.

## Project Status

**Version:** v11  
**Status:** 🟡 Final Testing

The port is currently in beta testing. The core engine and gameplay are functional, but some known issues involving room transitions and warp points are still being investigated and addressed.

Further fixes and compatibility improvements are planned as testing continues.

## Credits

- **AnubisWithCoffee** — ARM64 port development and custom GameMaker Studio 2.3 bytecode runner.
- **Reidd Maxwell** — Original creator of *Pokémon: ReLost Silver v1.3.3*.
  - [Original Game Download](https://www.mediafire.com/file/6eaygo0wqet0af5/ReLostSilver_1.3.3.zip/file)
  - [YouTube Channel](https://www.youtube.com/@ReiddMaxwell)
- **GameMaker Studio 2.3** — Original game engine and bytecode format.
- **AI Assistance** — Coding Assist (Claude) Art Assistance (ChatGPT).

## Disclaimer

Pokémon and all related characters, names and assets belong to their respective copyright holders.

This project is an unofficial fan-made port and is not affiliated with or endorsed by Nintendo, Game Freak or The Pokémon Company.

Original game assets are not distributed with this project.
