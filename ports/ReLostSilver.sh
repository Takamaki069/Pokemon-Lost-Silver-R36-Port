#!/bin/bash
# Pokemon: Re:Lost Silver - ArkOS "Ports" launcher
if   [ -d "/roms2/ports/lostsilver" ]; then GAMEDIR="/roms2/ports/lostsilver"
else GAMEDIR="/roms/ports/lostsilver"; fi
cd "$GAMEDIR" || exit 1
sudo chmod 666 /dev/tty1 2>/dev/null
printf "\033c" > /dev/tty1
if [ ! -s gamedata/data.win ]; then
  printf "Re:Lost Silver: gamedata/data.win not found.\nCopy data.win and songUnownRadio.ogg into:\n  $GAMEDIR/gamedata\n" > /dev/tty1
  sleep 8; exit 1
fi
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
export SDL_AUDIODRIVER=${SDL_AUDIODRIVER:-alsa}
./lostsilver "$GAMEDIR/gamedata" > log.txt 2>&1
printf "\033c" > /dev/tty1
