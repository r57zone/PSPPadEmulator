#!/bin/sh
# Needs the pspdev toolchain (psp-config in PATH). Output: release/PSP/GAME/PSPPadEmulator
set -e
cd "$(dirname "$0")"
make -C src/prx clean
make -C src/prx
make -C src/app clean
make -C src/app
out=release/PSP/GAME/PSPPadEmulator
rm -rf release
mkdir -p "$out"
cp src/app/EBOOT.PBP src/prx/padusb.prx "$out/"
cp -r profiles Setup.ini README.md THIRD_PARTY.txt "$out/"
make -C src/prx clean
make -C src/app clean
