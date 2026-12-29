POKÉMON: RELOST SILVER — R36 PORT (v11)

A native ARM64 port of Pokémon: ReLost Silver v1.3.3, featuring a custom-built GameMaker Studio 2.3 bytecode interpreter.

Designed for R36S and other RK3326-based handhelds running ArkOS / dArkOS variants.

FEATURES

- Custom GameMaker Studio 2.3 bytecode interpreter.
- Native ARM64 performance with SDL2 rendering and audio.
- CPU and OpenGL rendering backends.
- Configurable screen scaling and custom borders.
- Custom Save/Load system with 3 save slots, timestamps and thumbnails.
- Controller rumble support.
- In-game reset functionality.
- Crash reporting and diagnostic logs.
- Configurable rendering and rumble options.

INSTALLATION

1. DOWNLOAD THE ORIGINAL GAME

This port requires the original Pokémon: ReLost Silver v1.3.3 game files.

Game Download:
https://www.mediafire.com/file/6eaygo0wqet0af5/ReLostSilver_1.3.3.zip/file

Original Creator:
https://www.youtube.com/@ReiddMaxwell

2. INSTALL THE PORT

Extract the port and copy the contents of its ports folder to your device's Ports directory:

/roms/ports/

Alternatively:

/roms2/ports/

3. ADD THE GAME FILES

Extract the original game and place the following files inside:

ports/lostsilver/gamedata/

Required files:
- data.win
- songUnownRadio.ogg

Both files are required.

NOTE: Original game assets are not included with this port. You must supply your own copy of the game.

CONTROLS

D-Pad          - Movement
A              - Confirm
B              - Cancel
X              - Reset Game
Y              - Open Save/Load Menu
Start          - Start
Select         - Select
Hold Start + Select - Exit Game

RESET

Press X to open the reset confirmation prompt. Select YES with A to reset or cancel with B/X.

SAVE/LOAD SYSTEM

Press Y to open the custom Save/Load menu.

SAVE   - Save your current progress.
LOAD   - Load a previous save.
CANCEL - Close the menu.

Three save slots are available, each displaying its timestamp and thumbnail.

Saves contain a snapshot of the running game, allowing you to resume from where you left off.

CONFIGURATION

The lostsilver.cfg file allows you to customise various options:

render          - Select CPU or OpenGL rendering.
game_scale      - Adjust game scaling (2, 3 or automatic).
border          - Enable/disable screen borders.
border_file     - Set a custom border image.
rumble          - Enable/disable controller rumble.
rumble_strength - Adjust rumble intensity (0–100).
fps_log         - Enable performance logging.

Additional rumble options are available for specific game events.

COMPATIBILITY

R36S
Operating System: (d)Ark4Clone / dArkOSen / DavOS
Status: TESTED

R36H Pro Max
Operating System: (d)Ark4Clone / dArkOSen / DavOS
Status: TESTED

Other RK3326-based handhelds
Operating System: Compatible ArkOS / dArkOS variants
Status: UNTESTED

Compatibility with other devices may vary depending on hardware and operating system.

PROJECT STATUS

Version: v11
Status: Release 1!

This release includes numerous bug fixes, performance improvements, improved room/instance handling, custom save states and crash reporting.

If you encounter a crash, please include the generated log.txt file when reporting the issue.

CREDITS

AnubisWithCoffee - ARM64 port and custom GameMaker bytecode interpreter.
Reidd Maxwell - Original creator of Pokémon: ReLost Silver v1.3.3.
Claude - Coding assistance.
ChatGPT - Artwork assistance.

Original Game Download:
https://www.mediafire.com/file/6eaygo0wqet0af5/ReLostSilver_1.3.3.zip/file

Original Creator's YouTube:
https://www.youtube.com/@ReiddMaxwell

DISCLAIMER

Pokémon and all related characters, names and assets belong to their respective copyright holders.