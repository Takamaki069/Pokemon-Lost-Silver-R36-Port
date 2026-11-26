#!/bin/bash
# Build the aarch64 binary on a PC using an Ubuntu 20.04 arm64 container (glibc matches ArkOS).
set -e
cd "$(dirname "$0")"
docker run --rm --platform linux/arm64 -v "$PWD":/work -w /work ubuntu:20.04 bash -c '
  export DEBIAN_FRONTEND=noninteractive
  apt-get update -qq && apt-get install -y -qq build-essential libsdl2-dev libbz2-dev >/dev/null
  make clean && make CFLAGS="-O2 -w"'
cp lostsilver ports/lostsilver/
echo "Built. Copy ports/* to /roms/ports/ (or /roms2/ports/), then put data.win + songUnownRadio.ogg in ports/lostsilver/gamedata/."
