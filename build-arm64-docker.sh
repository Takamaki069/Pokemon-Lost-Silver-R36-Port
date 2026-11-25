#!/bin/bash
# Build the aarch64 binary on a PC using an Ubuntu 20.04 arm64 container (glibc matches ArkOS).
# Needs docker + qemu-user-static (e.g. `sudo apt install qemu-user-static docker.io`).
set -e
cd "$(dirname "$0")"
docker run --rm --platform linux/arm64 -v "$PWD":/work -w /work ubuntu:20.04 bash -c '
  export DEBIAN_FRONTEND=noninteractive
  apt-get update -qq && apt-get install -y -qq build-essential libsdl2-dev libbz2-dev >/dev/null
  make clean && make'
cp lostsilver ports/lostsilver/
echo "Built. Copy the contents of ports/ to /roms/ports/ (or /roms2/ports/) on the device,"
echo "then put data.win and songUnownRadio.ogg into ports/lostsilver/gamedata/."
